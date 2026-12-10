/*
 * nmeai.c -- vram 0x80197360-0x8019A990, 22 functions, 13872 bytes.
 *
 * Object 6 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 42, ROM 0xB480..0xB830
 * (vram 0x8010A480..0x8010A830).  notes/TU_MAP.md's stamp oracle says a
 * file's literals begin at its "$Revision:" pair + 0x24, and
 * 0x8010A4A4 is referenced by NMEInitInstruction -- the first
 * rodata-referencing function of this text range.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.
 *
 * LOWER SEAM 0x80197360.  PAD -- two zero words below it; see nme.c.
 *
 * UPPER SEAM 0x8019A990.  FILL -- 8 bytes at 0x8019A988, the words 0000C800 00000000, i.e.
  "sll $t9, $zero, 0" and a zero. splat labelled them "func_8019A988"
  because spimdisasm could disassemble them, but there is no jr $ra in
  them and a compiled function always returns, so they are fill, not a
  function. find_boundaries misses this one too (see collect.c).
 *
 * WHY FOURTEEN.  Fourteen rcsid runs sit between light.c's (run 36) and
 * the first library rodata, and there are exactly fourteen object starts in
 * 0x8018A9D0-0x801BC710 -- twelve fill-proved, two forced by the runs.
 * Nothing is left over on either side.  A fifteenth game object hiding in
 * here would have to emit no stamp, and no stampless game object has ever
 * been demonstrated in this ROM.
 *
 * -O2, verified for the whole subsegment and not inferred from a neighbour:
 * there is not one "addu $fp, $sp, $zero" anywhere in main1f, so no function
 * builds an -O0 frame pointer; the 77 $fp mentions are ordinary callee-saved
 * uses.
 *
 * WHAT IT IS.  The enemy AI's instruction layer: the loader that reads an
 * enemy's three programs out of the level stream (NMEInitInstruction and the
 * NMEADD* wrappers), the per-frame interpreter (nmeRunAi: poll the
 * conditional program with nmeCheckConditionals / nmeConditionsMet, execute the
 * current instruction with nmeExecInstruction, then run the routine of the
 * enemy's kind), and twelve of those per-kind routines; the
 * rest are src/game/nmetype.c's.  All 22 functions are C.  What the object
 * added to the method is in notes/code_80197360_NOTES.md.
 */

#include "common.h"
#include "types.h"
#include "actor.h"
#include "anim.h"
#include "ball.h"
#include "bullet.h"
#include "camera.h"
#include "collide.h"
#include "debug.h"
#include "draw.h"
#include "jalloc.h"
#include "landload.h"
#include "main.h"
#include "maths.h"
#include "nme.h"
#include "nmeai.h"
#include "nmetype.h"
#include "objbank.h"
#include "particle.h"
#include "platform.h"
#include "player.h"
#include "screen.h"
#include "shadow.h"
#include "sound.h"
#include "texbank.h"
#include "text.h"
#include "wind.h"
#include "worldobj.h"

#define MIN(a, b) ((a) < (b) ? (a) : (b))

/* THIS OBJECT'S UNINITIALISED VARIABLE: its .bss, the word at 0x8029F100
 * (notes/DATA_HIGH_EXTENTS.md). A per-frame count nmeExecInstruction keeps and
 * nmeRunAi clears; only this object touches it. A four-byte variable aligns
 * to 4 as a global or a static (notes/BSS_ALIGNMENT.md), so `static` is
 * byte-neutral here. */
static s32 gNmeChainedSteps;
extern s32    sprintf(void *buf, void *fmt, ...);
static s32 nmeConditionsMet(Nme *o, Instr *in);
void pclRingScaled(Vec3f *arg0, s32 arg1, f32 arg2, f32 arg3);
void actorSquash(Actor *a, Vec3f *dir, f32 arg2, f32 arg3);
f32 atan2Table(f32 y, f32 x);
void quatTurnToward(Quat *a, Quat *b, f32 c, Quat *d);
void vec3RotateAxisAngle(Vec3f *dst, Vec3f *src, Quat *q);
void actorRoll(Actor *a, f32 b, f32 c);
f32 sqrtf(f32 x);

/* The per-kind enemy routines nmeRunAi dispatches to: the ones below it
 * in this file, then src/game/nmetype.c's. */
static void nmeUpdateMallet(Nme *o);
static void nmeUpdateYoofow(Nme *o);
static void nmeUpdateMike(Nme *o);
static void nmeUpdateChester(Actor *a);
static void nmeUpdateThrice(Nme *o);
static void nmeUpdateKeg(Nme *o);
static void nmeUpdateDennis(Nme *o);
static void nmeUpdateBugle(Nme *o);
static void nmeUpdateGeneralw(Nme *o);
static void nmeUpdateLionfish(Actor *a);
static void nmeUpdateWilly(Nme *o);

/* THIS OBJECT OWNS ITS .rodata RUN -- rcsid run 42, ROM 0xB480..0xB830,
 * declared as a ".rodata, nmeai.c" subsegment in glover.yaml.  So a
 * function here writes its floating constants as ORDINARY C LITERALS and
 * fixup_asm appends them to that function's pool in first-use order with no
 * alignment, which is what the period assembler did; never as an extern,
 * which would make the constant a MEM instead of a CONST_DOUBLE and move it
 * to a different callee-saved FP register.  notes/MAIN1F_CARVE.md, "Carving
 * the rodata runs", has the mechanism.  Strings, jump tables (with the
 * `.align 3` pad in front of each) and the pooled constants all come from
 * cc1 and fixup_asm now; the order of the functions in this file is the order
 * of the bytes.
 *
 * Two things in the run are nobody's literal: the unreferenced 0x24-byte
 * "$Revision:" pair at its head, which is the two `#ident` lines below (cc1
 * puts them at the head of .rdata, unlabelled and unaligned;
 * src/game/input.c has the measurement; it was a GLOBAL_ASM pragma for
 * D_8010A480 before), and one word of debris at its end, still a pragma (at
 * the foot of the file). */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* NMEInitInstruction -- read one AI instruction from the level stream into a
 * fresh "Instruct" record and store its address in *dest.  The opcode and the
 * operand come first (two s16); what follows them depends on the opcode (4 or
 * 12 bytes at +0x04, and for opcode 3 twelve more at +0x10); every
 * instruction ends with the same five fields.
 *
 * What the ROM decided:
 *  - The opcode tests are five if/else-if arms of || chains, in this order;
 *    cc1 pairs the terms off as written (0 with 0x16 as two sltiu and an or,
 *    1 with 2 as a range, ...).  The third and fourth arms, and the first and
 *    fifth, come out as the same code; they are separate tests in the ROM, so
 *    they were separate arms.
 *  - The five trailing reads are written in every arm.  The ROM has them
 *    once, directly behind the LAST arm's own read, with the error block
 *    after them at the very end of the function, and the other arms jump
 *    into the middle of the last one (0x801974F8, 0x801974FC): that is
 *    cross-jumping merging identical arm tails.  Written once behind the
 *    chain, with the error arm returning, the error block is laid out ahead
 *    of them and the arms are merged differently (135/146 LCS; with a flag
 *    instead of the return, 137).  A `goto` from the last else to an error
 *    block at the end of the function is byte-identical to this; the ROM
 *    cannot tell the two apart.
 *  - `name` is never written.  The ROM passes sp+0x10 to sprintf for the %s
 *    with nothing having stored there, and the frame holds 0x100 bytes for
 *    it below the two halfwords.  It is the original's bug, kept. */
static void NMEInitInstruction(void *stream, Instr **dest) {
    char name[0x100];
    s16 op;
    s16 duration;

    landRead(&op, stream, 2);
    landRead(&duration, stream, 2);
    *dest = jalloc(0x48, 1, "Instruct");
    (*dest)->duration = duration;
    (*dest)->op = op;
    if (op == NME_OP_MOVE_TO || op == NME_OP_MOVE_DIR || op == NME_OP_MOVE_TO_XZ || op == NME_OP_TURN_TOWARD ||
        op == NME_OP_FOLLOW_PLAYER || op == NME_OP_ORBIT) {
        landRead(&(*dest)->unk04, stream, 0xC);
        landRead(&(*dest)->unk1C, stream, 4);
        landRead(&(*dest)->condMin, stream, 4);
        landRead(&(*dest)->condMax, stream, 4);
        landRead(&(*dest)->flags, stream, 4);
        landRead(&(*dest)->cond, stream, 2);
    } else if (op == NME_OP_WANDER) {
        landRead(&(*dest)->unk04, stream, 0xC);
        landRead(&(*dest)->unk04.box.size, stream, 0xC);
        landRead(&(*dest)->unk1C, stream, 4);
        landRead(&(*dest)->condMin, stream, 4);
        landRead(&(*dest)->condMax, stream, 4);
        landRead(&(*dest)->flags, stream, 4);
        landRead(&(*dest)->cond, stream, 2);
    } else if (op == NME_OP_ANIM_DUST || op == NME_OP_ACTION || op == NME_OP_ACTION_NOWAIT || op == NME_OP_PLAY_ANIM ||
               op == NME_OP_FLEE_PLAYER || op == NME_OP_START_ATTACK || op == NME_OP_SET_COOLDOWN ||
               op == NME_OP_END_ATTACK || op == NME_OP_GOTO || op == NME_OP_NOP || op == NME_OP_LOOP ||
               op == NME_OP_SET_LOOP || op == NME_OP_KILL) {
        landRead(&(*dest)->unk04, stream, 4);
        landRead(&(*dest)->unk1C, stream, 4);
        landRead(&(*dest)->condMin, stream, 4);
        landRead(&(*dest)->condMax, stream, 4);
        landRead(&(*dest)->flags, stream, 4);
        landRead(&(*dest)->cond, stream, 2);
    } else if (op == NME_OP_FACE_PLAYER || op == NME_OP_CHARGE) {
        landRead(&(*dest)->unk04, stream, 4);
        landRead(&(*dest)->unk1C, stream, 4);
        landRead(&(*dest)->condMin, stream, 4);
        landRead(&(*dest)->condMax, stream, 4);
        landRead(&(*dest)->flags, stream, 4);
        landRead(&(*dest)->cond, stream, 2);
    } else if (op == NME_OP_GRAB || op == NME_OP_THROW || op == NME_OP_JUMP) {
        landRead(&(*dest)->unk04, stream, 0xC);
        landRead(&(*dest)->unk1C, stream, 4);
        landRead(&(*dest)->condMin, stream, 4);
        landRead(&(*dest)->condMax, stream, 4);
        landRead(&(*dest)->flags, stream, 4);
        landRead(&(*dest)->cond, stream, 2);
    } else {
        debugPrint(sprintf(gDebugBuf, "NMEInitInstruction:error, unrecognised instruction %s\n", name));
    }
}


/* NMEADDNORMAL -- append one parsed instruction to the slot's "normal" table.
 * &slot->normal[n] is formed as s0 + (n*4 + 0x4C): the ROM scales the s16
 * count by 4 and adds the 0x4C array offset BEFORE adding the base, which is
 * exactly the fold of &base->normal[n] (p + (i*4 + K)).  ++numNormal reads the
 * s16 with lhu (only the low 16 bits reach the sh store), stores it back, then
 * sign-extends the same register (sll16/sra16) for the signed >= test.
 *
 * "Error: too many instructions\n" is written out in all three wrappers: cc1
 * merges identical string constants within a file and emits the one copy with
 * the first function that uses it, which is where the ROM has it (0x8010A4E8,
 * ahead of "NMEADDNORMAL"). */
void nmeAddNormal(void *stream) {
    NmeAi *slot = &gNmes[gNmeCount - 1].ai;
    NMEInitInstruction(stream, &slot->normal[slot->numNormal]);
    if (++slot->numNormal >= 0x1F) {
        debugPrint(sprintf(gDebugBuf, "Error: too many instructions\n"));
        debugCrash((s32)"NMEADDNORMAL");
    }
}

/* NMEADDCONDITIONAL -- identical shape, table at +0xC4, count at +0x168,
 * capacity 0xB. */
void nmeAddConditional(void *stream) {
    NmeAi *slot = &gNmes[gNmeCount - 1].ai;
    NMEInitInstruction(stream, &slot->conditional[slot->numConditional]);
    if (++slot->numConditional >= 0xB) {
        debugPrint(sprintf(gDebugBuf, "Error: too many instructions\n"));
        debugCrash((s32)"NMEADDCONDITIONAL");
    }
}

/* NMEADDATTACK -- table at +0xEC, count at +0x16A, capacity 0x1F. */
void nmeAddAttack(void *stream) {
    NmeAi *slot = &gNmes[gNmeCount - 1].ai;
    NMEInitInstruction(stream, &slot->attack[slot->numAttack]);
    if (++slot->numAttack >= 0x1F) {
        debugPrint(sprintf(gDebugBuf, "Error: too many instructions\n"));
        debugCrash((s32)"NMEADDATTACK");
    }
}

/* Select and load the enemy's current program step.  i is a starting step
 * index, arg2 a "force" flag.  When the mode halfword at +0xE4 is 0xD the
 * per-object counter at +0x84 is reset.  Unless forced (arg2 != 0) the index
 * walks forward over nmeConditionsMet until it reports a step that is now live
 * (returns nonzero), then the chosen index is cached at +0x170.  The step's
 * 0x48-byte instruction record is copied into ai.instr by value: both
 * sides are 4-aligned Instr, so cc1 emits the aligned lw/sw word-copy loop (no
 * (src|dst)&3 runtime check and no lwl/lwr path).  The step timer at +0x178 is
 * zeroed and the just-copied operand (instr.unk02) is mirrored to +0x196.
 *
 * The step index is an s16 PARAMETER, held as a halfword that is extended at
 * each use (sll16/sra16 ahead of the subscript) and not once on entry.  Out of
 * line that cannot be told from an s32 parameter copied to an s16 local; the
 * copy open-coded in nmeCheckConditionals can: it receives the caller's s16 counter
 * as it stands (addu $a0,$s3,$zero), where an s32 parameter is handed the
 * counter sign-extended, from a register of its own (109/114 LCS there).
 * The copy is written as a struct assignment, not memcpy, so the record's
 * alignment is carried from the Instr type and the compiler does not fall
 * back to the byte-wise unaligned helper.
 *
 * Non-static __inline: the function exists at its own address and open-coded
 * in nmeCheckConditionals.
 *
 * `c` is required: the ROM keeps o + 0xE4 in a register of its own ($s1) and
 * reaches the AI members off it (0x16C, 0x170, ...) while the opcode test and
 * the Actor member go through `o` (0xE4($s2), 0x84($s2)).  Written with
 * o->ai.x throughout there is one base register and the function is three
 * words shorter (40/58 LCS). */
__inline void nmeSetStep(Nme *o, s16 i, s32 noSkip) {
    NmeAi *ai = &o->ai;
    if (o->ai.instr.op == NME_OP_ORBIT) {
        o->actor.targetRot.x = 0.0f;
    }
    if (noSkip == 0) {
        while (nmeConditionsMet(o, ai->program[i]) == 0) {
            i++;
        }
    }
    ai->step = i;
    ai->instr = *ai->program[i];
    ai->stepTime = 0;
    ai->stepLeft = ai->instr.duration;
}

/* Execute the enemy's current instruction for one frame.
 *
 * Before the opcode: the reaction clock (unk174) runs once started, the bob
 * (unk19E / unk1A0) is added to the vertical speed, and flags 0x100000 /
 * 0x200000 / 0x400000 turn the enemy to face the player, the ball, or the
 * nearer of the two.  Then the opcode (unk00, 0..24): most arms call the
 * routine that does the moving and decide whether the instruction is over;
 * `done` says so and `next` is the step to run next -- the following one
 * (c->unk170 + 1), a jump target (opcodes 18, 20), the start (15) or the step
 * the "normal" program was left at (16).  After the switch the step timer
 * counts up, the pause (unk164) runs towards zero, and a positive operand
 * (unk196) counts down the instruction's life: when it runs out the
 * instruction ends, unless flag 0x8000 is set and its condition still holds,
 * in which case the count starts again.  A finished instruction hands over to
 * step `next` (nmeSetStep, open-coded here), dropping back out of the
 * conditional program first if one was running, and the new instruction is
 * executed at once, up to four deep per frame (gNmeChainedSteps).
 *
 * What the ROM decided:
 *  - Three pointers: `o` ($s2), `c` = &o->ai ($s1) and `in` = &c->instr
 *    ($s3, a copy of $s1 made in the first delay slot).  Which one each access
 *    goes through is the ROM's: the head reads everything through `o`
 *    (0x254, 0x258, 0x282, 0x10C($s2)), the opcodes read the instruction
 *    through `in`, and opcodes 7 and 8 read its flags and unk04 through `c`
 *    as well (0x28($s1), 0x4($s1) beside 0x4($s3), 0x1C($s3)).
 *  - The declarations are in this order.  sched1 keeps the first block's
 *    loads in source order, and the ROM has step, then unk174, then c, then
 *    in (lbu $fp / lw / addiu $s1 / addu $s3); with c and in declared first
 *    the block comes out c, unk174, in, step (666/669 LCS).
 *  - "The instruction is over" is written out in every arm that ends one.
 *    The ROM has one copy, at 0x80198008 behind opcode 23's code, which is
 *    where cross-jumping leaves the LAST of a set of identical tails; and it
 *    needs them to be many: done and next are in $s4/$s5, ahead of the
 *    address temporaries in $s6/$s7, which takes the two dozen references the
 *    copies give them (with one shared block reached by goto they have 13
 *    each and drop behind: 501/669 LCS).
 *  - Opcode 23's last test is `if (!(...)) call; else <over>`: the copy that
 *    survives has to be an else arm.  Only then does it start at a label
 *    that existed before cross-jumping, which is what lets opcodes 1, 2 and 9
 *    share their `== 1` test as well (0x80197C18); the other way round the
 *    function is ten words longer (679).
 *  - Opcode 20 sets done in each arm, first thing.  That is one more
 *    reference to done than next has, and it is what puts done in $s4 and
 *    next in $s5: the two are otherwise level (25 references each, done
 *    live a little longer) and come out the other way round, 640/669 with
 *    every difference a swapped $s4/$s5.  reorg then lifts the two identical
 *    `li $s4,1` into the delay slot of the test (0x801980D0).  Set once
 *    ahead of the test is the 640; set last in each arm, the arm is merged
 *    with opcode 18 (666 words); the same thing done to the countdown block
 *    instead gives the right registers and one word too many (670).
 *  - In the hand-over, c->unk170 is restored BEFORE the two word stores.
 *    The ROM reads it back from memory two instructions later (lbu
 *    0x170($s1) at 0x801981E4); with the byte store last cse forwards the
 *    stored value, the read is gone (668 words), and `in` then outlives `c`,
 *    which makes cse2 swap which of the two is the copy.
 *  - Opcode 7's flags reach animPlay as two arguments, bit 0 and bit 1
 *    (andi / srl / andi off one load in $a3).
 *  - nmeMoveToXZ takes the flags as a fourth argument: they are loaded into
 *    $a3 for the 0x80000 test at 0x80197BDC and left there for the call. */
void nmeExecInstruction(Nme *o) {
    s32 done = 0;
    u8 step = o->ai.step;
    u8 next;
    NmeAi *ai = &o->ai;
    Instr *in = &ai->instr;
    Vec3f d;

    if (o->ai.attackTime != 0) {
        o->ai.attackTime++;
    }
    if (o->ai.bobPeriod != 0) {
        o->actor.vel.y += sineWave(o->ai.bobPeriod, 0.0f, gModeFrames) * o->ai.bobAmp;
    }
    if (o->ai.instr.flags & 0x100000) {
        d.x = gPlayerActor.pos.x - o->actor.pos.x;
        d.y = gPlayerActor.pos.y - o->actor.pos.y;
        d.z = gPlayerActor.pos.z - o->actor.pos.z;
        o->actor.targetRot.y = angleWrap(atan2Table(d.x, d.z));
    }
    if (o->ai.instr.flags & 0x200000) {
        d.x = gBall.pos.x - o->actor.pos.x;
        d.y = gBall.pos.y - o->actor.pos.y;
        d.z = gBall.pos.z - o->actor.pos.z;
        o->actor.targetRot.y = angleWrap(atan2Table(d.x, d.z));
    }
    if (o->ai.instr.flags & 0x400000) {
        if (vec3DistSq(&gPlayerActor.pos, &o->actor.pos) <
            vec3DistSq(&gBall.pos, &o->actor.pos)) {
            d.x = gPlayerActor.pos.x - o->actor.pos.x;
            d.y = gPlayerActor.pos.y - o->actor.pos.y;
            d.z = gPlayerActor.pos.z - o->actor.pos.z;
        } else {
            d.x = gBall.pos.x - o->actor.pos.x;
            d.y = gBall.pos.y - o->actor.pos.y;
            d.z = gBall.pos.z - o->actor.pos.z;
        }
        o->actor.targetRot.y = angleWrap(atan2Table(d.x, d.z));
    }
    switch (in->op) {
    case NME_OP_MOVE_DIR:
        vec3AddScaled(&d, &o->actor.pos, &in->unk04.v, 10.0f);
        if (nmeTurnToward(o, &d) == 1 || (in->flags & 0x1000)) {
            nmeMoveTo(o, &d, 0.0f, in->flags);
        }
        break;
    case NME_OP_MOVE_TO:
        if (nmeMoveTo(o, &in->unk04.v, in->unk1C.f, in->flags) == 1) {
            next = ai->step + 1;
            done = 1;
            if (!(in->flags & 0x4000)) {
                animPlay(&o->actor, 0xE, 0, 0, 0.0f);
            }
        }
        break;
    case NME_OP_MOVE_TO_XZ:
        if (ai->stepTime == 0) {
            if (in->flags & 0x40000) {
                animPlay(&o->actor, 0xD, 0, 0, 0.0f);
                animPlay(&o->actor, 9, 1, 1, 0.0f);
            } else if (!(in->flags & 0x4000)) {
                animPlay(&o->actor, 0xD, 0, 0, 0.0f);
                animPlay(&o->actor, 0xF, 1, 1, 0.0f);
            }
        }
        if ((in->flags & 0x80000) && o->actor.anim->seg == 0xD) {
            break;
        }
        if (nmeMoveToXZ(o, &in->unk04.v, in->unk1C.f, in->flags) == 1) {
            next = ai->step + 1;
            done = 1;
        }
        break;
    case NME_OP_TURN_TOWARD:
        if (nmeTurnToward(o, &in->unk04.v) == 1) {
            next = ai->step + 1;
            done = 1;
        }
        break;
    case NME_OP_WANDER:
        nmeWander(o);
        break;
    case NME_OP_ANIM_DUST:
        func_80193988(o);
        if (ai->stepLeft < 0 && o->actor.anim->ended != 0) {
            if (o->actor.anim->ended == 6 || !(in->unk04.i & 4)) {
                next = ai->step + 1;
                done = 1;
            }
        }
        break;
    case NME_OP_KILL:
        nmeKill(o);
        return;
    case NME_OP_ACTION:
        func_80194CC8(o);
        if (ai->stepLeft == -1 && o->actor.anim->ended != 0) {
            next = ai->step + 1;
            done = 1;
        }
        break;
    case NME_OP_PLAY_ANIM:
        if (ai->stepTime == 0) {
            if (ai->instr.flags & 4) {
                animClearQueue(&o->actor);
            }
            if (ai->instr.unk04.i >= 0) {
                if (ai->instr.flags & 2) {
                    o->actor.anim->loop = 0;
                }
                animPlay(&o->actor, in->unk04.i + 10, ai->instr.flags & 1, (ai->instr.flags >> 1) & 1,
                              0.0f);
            } else {
                if (ai->instr.flags & 2) {
                    o->actor.anim->loop = 0;
                }
                animPlay(&o->actor, in->unk1C.i, ai->instr.flags & 1, (ai->instr.flags >> 1) & 1,
                              0.0f);
            }
        }
        if (ai->stepLeft < 0 && o->actor.anim->ended != 0 &&
            o->actor.anim->ended == o->actor.anim->seg + 1) {
            if (in->unk04.i < 0) {
                if (o->actor.anim->seg == in->unk1C.i) {
                    next = ai->step + 1;
                    done = 1;
                }
            } else if (o->actor.anim->seg == in->unk04.i + 10) {
                next = ai->step + 1;
                done = 1;
            }
        }
        break;
    case NME_OP_ACTION_NOWAIT:
        func_80194CC8(o);
        next = ai->step + 1;
        done = 1;
        break;
    case NME_OP_FACE_PLAYER:
        if (nmeFacePlayer(o, ai->instr.flags) == 1 && ai->stepLeft < 0) {
            next = ai->step + 1;
            done = 1;
        }
        break;
    case NME_OP_FOLLOW_PLAYER:
        if (nmeFollowPlayer(o) == 1) {
            next = ai->step + 1;
            done = 1;
        }
        break;
    case NME_OP_GRAB:
        nmeGrab(o, &in->unk04.v, in->unk1C.i, in->flags);
        next = ai->step + 1;
        done = 1;
        break;
    case NME_OP_THROW:
        if (ai->stepTime == 0) {
            if (in->flags & 0x80) {
                if (gBall.owner == &o->actor) {
                    ballRelease(5);
                }
                vec3RotateY(&d, &in->unk04.v, o->actor.rot.y);
                d.x *= 0.5;
                d.z *= 0.5;
                gBall.vel = d;
            }
            if (in->flags & 0x40) {
                if (gPlayerActor.owner == &o->actor) {
                    func_80173F6C(5);
                }
                vec3RotateY(&d, &in->unk04.v, o->actor.rot.y);
                gPlayerActor.vel = d;
                gPlayerActor.flags |= 0x1002000;
                gPlayerActor.targetRot.x = 1.570796327f;
            }
        }
        if (ai->stepLeft != -1 || o->actor.anim->ended != 0) {
            next = ai->step + 1;
            done = 1;
        }
        break;
    case NME_OP_FLEE_PLAYER:
        nmeFleePlayer(o);
        break;
    case NME_OP_ORBIT:
        nmeOrbit(o);
        break;
    case NME_OP_JUMP:
        nmeJump(o);
        if (ai->stepTime >= 0xB) {
            if (o->actor.anim->seg == 8 && o->actor.anim->ended != 0) {
                next = ai->step + 1;
                done = 1;
            } else if (o->actor.stats->unk09 != 0 || o->actor.col->unk188 != 0) {
                if (!(in->unk1C.i & 0x4000)) {
                    animPlay(&o->actor, 8, 0, 0, 0.0f);
                } else {
                    next = ai->step + 1;
                    done = 1;
                }
            }
        }
        break;
    case NME_OP_START_ATTACK:
        nmeStartAttack(o);
        done = 1;
        next = 0;
        break;
    case NME_OP_END_ATTACK:
        if (ai->stepTime == 0 && !(in->flags & 0x4000)) {
            animPlay(&o->actor, 3, 0, in->unk1C.i & 0xFF, 0.0f);
        }
        if (ai->stepLeft == 0 || (ai->stepLeft < 0 && o->actor.anim->ended != 0)) {
            nmeEndAttack(o);
            next = ai->step;
            done = 1;
        }
        break;
    case NME_OP_SET_COOLDOWN:
        next = ai->step + 1;
        done = 1;
        ai->cooldown = in->unk04.i;
        break;
    case NME_OP_CHARGE:
        nmeCharge(o);
        break;
    case NME_OP_GOTO:
        next = in->unk04.i;
        done = 1;
        break;
    case NME_OP_LOOP:
        if (ai->loopCount != 0) {
            done = 1;
            ai->loopCount--;
            next = in->unk04.i;
        } else {
            done = 1;
            next = step + 1;
        }
        break;
    case NME_OP_SET_LOOP:
        done = 1;
        next = step + 1;
        ai->loopCount = in->unk04.i;
        break;
    case NME_OP_NOP:
        break;
    }
    ai->stepTime++;
    if (ai->cooldown > 0) {
        ai->cooldown--;
    } else if (ai->cooldown < 0) {
        ai->cooldown++;
    }
    if (ai->stepLeft > 0 && !done) {
        ai->stepLeft--;
        if (ai->stepLeft == 0) {
            if (!(in->flags & 0x8000) || nmeConditionsMet(o, in) == 0) {
                done = 1;
                next = step + 1;
                if (in->op == NME_OP_END_ATTACK) {
                    nmeEndAttack(o);
                    next = ai->step;
                }
            } else {
                o->ai.stepLeft = ai->instr.duration;
            }
        }
    }
    if (done == 1) {
        if (ai->inConditional == 1) {
            ai->step = ai->returnStep;
            ai->program = ai->normal;
            ai->inConditional = 0;
            if (in->op != NME_OP_GOTO) {
                next = ai->step;
            }
        }
        nmeSetStep(o, next, 0);
        if (gNmeChainedSteps < 4) {
            gNmeChainedSteps++;
            nmeExecInstruction(o);
        }
    }
}


void nmeEndAttack(Nme *o) {
    o->ai.attackTime = 0;
    o->ai.program = o->ai.normal;
    o->ai.cooldown = o->ai.instr.unk04.i;
    o->ai.step = o->ai.returnStep;
}

/* NMECONDITIONSMET -- is this instruction's condition met?  Returns 1 or 0.
 *
 * Refusals first: a kind-0x12 enemy never takes opcode 15 while
 * gBallState.kind is 6 or its unk104 is set; opcode 10 is refused for
 * whichever of the ball (flag 0x80) and the player (flag 0x40) the enemy is
 * already attached to; opcode 15 while unk164 is positive; opcode 9 when the
 * target named by flags 0x40 / 0x80 / 0x100 (player, ball, the nearer) is
 * outside the enemy's box; and flag 0x10000 once the animation is two steps
 * past the first frame of its clip.  Then the condition itself, unk2C: the
 * distance (cases 0, 2, 4) or the second distance of vecXZDist (1, 3, 5)
 * to the ball, the player or the nearer of the two inside [unk30, unk3C); a
 * line-of-sight style test (6, 7, 8); a frame-count period (8 falling into
 * 9, 10); and so on.
 *
 * What the ROM decided:
 *  - `a` is a variable of its own (addu $s6,$s1,$zero at 0x80198378): the
 *    position, unk78[0] and actorFacesActor's first argument go through it
 *    ($s6); the kind, the AI members, unkDC and case 19's position through
 *    `o` ($s1).
 *  - &gBall.pos and &gPlayerActor.pos are written out at every use.
 *    $s4 and $s5 are cse's, not variables: the second box test (0x80198514)
 *    forms the ball's address afresh, being the first use behind a label.
 *    `near` is the Actor; cse writes it as $s5 - 0x34 / $s4 - 0x34.
 *  - `t` is one function-scope float shared by cases 9 and 22 ($f4 in both).
 *    With the conversions written into the comparisons they use $f0
 *    (458/466 LCS).
 *  - case 10 reads a->unk78[0] before in->unk30.
 *  - case 8 has no break: it falls into case 9 (0x8019883C -> 0x80198840).
 *  - the case blocks are in the ROM's order.  Case 20's `return 1` is merged
 *    into case 7's tail and case 21 into the final `return 0`, so their place
 *    in the source is not shown; they are put where their code is.
 *  - case 9's 0.01 is loaded directly behind the remainder's mfhi
 *    (0x80198880); see pass 2a in tools/fixup_asm.py. */
static s32 nmeConditionsMet(Nme *o, Instr *in) {
    Actor *a = &o->actor;
    Actor *near;
    f32 dBall;
    f32 dPlayer;
    f32 dNear;
    f32 hBall;
    f32 hPlayer;
    f32 hNear;
    f32 t;

    if (o->actor.kind == NME_ROBES && in->op == NME_OP_START_ATTACK &&
        (gBallState.kind == 6 || gBallState.unk104 != 0)) {
        return 0;
    }
    if (in->op == NME_OP_GRAB && gBallState.holder == o && (in->flags & 0x80)) {
        return 0;
    }
    if (in->op == NME_OP_GRAB && gPlayer.ridden == &o->actor && (in->flags & 0x40)) {
        return 0;
    }
    if (in->op == NME_OP_START_ATTACK && o->ai.cooldown > 0) {
        return 0;
    }
    dBall = vec3Dist(&gBall.pos, &a->pos);
    dPlayer = vec3Dist(&gPlayerActor.pos, &a->pos);
    near = (dBall < dPlayer) ? &gBall : &gPlayerActor;
    dNear = MIN(dBall, dPlayer);
    hBall = vecXZDist(&gBall.pos, &a->pos);
    hPlayer = vecXZDist(&gPlayerActor.pos, &a->pos);
    hNear = MIN(hBall, hPlayer);
    if (in->op == NME_OP_FOLLOW_PLAYER && o->ai.bounds.size.x > 0.0f) {
        if ((in->flags & 0x40) && !boxContains(&o->ai.bounds, &gPlayerActor.pos)) {
            return 0;
        }
        if ((in->flags & 0x80) && !boxContains(&o->ai.bounds, &gBall.pos)) {
            return 0;
        }
        if ((in->flags & 0x100) && !boxContains(&o->ai.bounds, &near->pos)) {
            return 0;
        }
    }
    if (in->flags & 0x10000) {
        if (o->actor.anim->segs[o->actor.anim->seg].first + o->actor.anim->speed * 2 <
            o->actor.anim->frame) {
            return 0;
        }
    }
    switch (in->cond) {
    case 2:
        if (gPlayer.ridden == NULL && gPlayer.deathTimer == 0 && in->condMin <= dPlayer && dPlayer < in->condMax) {
            return 1;
        }
        break;
    case 3:
        if (gPlayer.ridden == NULL && gPlayer.deathTimer == 0 && in->condMin <= hPlayer && hPlayer < in->condMax) {
            return 1;
        }
        break;
    case 0:
        if (gBallState.holder == NULL && gBallState.lostTimer == 0 && in->condMin <= dBall && dBall < in->condMax) {
            return 1;
        }
        break;
    case 1:
        if (gBallState.holder == NULL && gBallState.lostTimer == 0 && in->condMin <= hBall && hBall < in->condMax) {
            return 1;
        }
        break;
    case 4:
        if ((near == &gPlayerActor && gPlayer.ridden != &o->actor && gPlayer.deathTimer == 0) ||
            (near == &gBall && gBallState.holder != o && gBallState.lostTimer == 0)) {
            if (in->condMin <= dNear && dNear < in->condMax) {
                return 1;
            }
        }
        break;
    case 5:
        if ((near == &gPlayerActor && gPlayer.ridden != &o->actor && gPlayer.deathTimer == 0) ||
            (near == &gBall && gBallState.holder != o && gBallState.lostTimer == 0)) {
            if (in->condMin <= hNear && hNear < in->condMax) {
                return 1;
            }
        }
        break;
    case 6:
        if (actorFacesActor(a, &gBall, in->condMin) == 1) {
            return 1;
        }
        break;
    case 7:
        if (actorFacesActor(a, &gPlayerActor, in->condMin) == 1) {
            return 1;
        }
        break;
    case 20:
        return 1;
    case 8:
        if (actorFacesActor(a, near, in->condMin) == 1) {
            return 0;
        }
    case 9:
        t = gModeFrames % (s32)in->condMin;
        if (t < 0.01) {
            return 1;
        }
        break;
    case 10:
        if (a->rot.x > in->condMin && a->rot.x < in->condMax) {
            if (gModeFrames % in->unk04.i == 0) {
                return 1;
            }
        }
        break;
    case 11:
        return func_8015C4C8();
    case 12:
        return func_8015C4C8() == 0;
    case 13:
        return &o->actor == gBall.owner;
    case 14:
        return &o->actor != gBall.owner;
    case 15:
        return &o->actor == gPlayerActor.owner;
    case 16:
        return &o->actor != gPlayerActor.owner;
    case 17:
        if (dBall == 0.0f) {
            return 1;
        }
        break;
    case 18:
        if (dPlayer == 0.0f) {
            return 1;
        }
        break;
    case 19:
        if (!boxContains(&o->ai.bounds, &o->actor.pos)) {
            return 1;
        }
        break;
    case 22:
        t = randInt(1000);
        if (t <= in->condMin) {
            return 1;
        }
        break;
    default:
        debugCrash((s32)"NMECONDITIONSMET");
    case 21:
        break;
    }
    return 0;
}


/* Run the enemy's "conditional" program: the first entry that is not the
 * step already running and whose condition (nmeConditionsMet) reports 1 either
 * fires a one-off reaction (flag 0x800: by opcode) or takes over, in which
 * case the interrupted step is remembered in unk171 unless a conditional was
 * already running, the conditional table becomes the running program and the
 * step is loaded.  Returns 1 when a conditional took over.
 *
 * What the ROM decided:
 *  - cases 5 and 6 are two cases with the same body.  The ROM's decision tree
 *    has 6 at its root with 5 and 8 below it; `case 5: case 6:` is one range
 *    node (slti 5 / slti 7) and 99/114.
 *  - nmeFacePlayer is passed the instruction's flag word: the word is loaded
 *    into $a1 ahead of the 0x800 test and is still there at the call, and
 *    nmeFacePlayer (assembly, nme.c) tests $a1 & 0x40 in its first
 *    instruction.  func_80194CC8 (C, same file) takes the enemy alone.
 *  - the tail is nmeSetStep(o, i, 1), open-coded. */
static s32 nmeCheckConditionals(Nme *o) {
    NmeAi *ai = &o->ai;
    s16 i;
    s32 r;

    for (i = 0; i < ai->numConditional; i++) {
        if (ai->program[ai->step] != ai->conditional[i]) {
            r = nmeConditionsMet(o, ai->conditional[i]);
            if (r == 1) {
                if (ai->conditional[i]->flags & 0x800) {
                    switch (ai->conditional[i]->op) {
                    case NME_OP_ACTION:
                        func_80194CC8(o);
                        break;
                    case NME_OP_ACTION_NOWAIT:
                        func_80194CC8(o);
                        break;
                    case NME_OP_FACE_PLAYER:
                        nmeFacePlayer(o, ai->conditional[i]->flags);
                        break;
                    }
                } else {
                    if (ai->inConditional == 0) {
                        ai->returnStep = ai->step;
                    }
                    ai->inConditional = r;
                    ai->program = ai->conditional;
                    ai->step = i;
                    nmeSetStep(o, i, 1);
                    return 1;
                }
            }
        }
    }
    return 0;
}


/* One enemy's frame.  Nothing runs for an enemy with no program.  A pause
 * (ai.unk194) counts down when positive and, when negative, lasts until the
 * animation finishes; otherwise the conditional program is polled (unless a
 * reaction is latched in unk174 or unk164 is negative) and the current
 * instruction is executed (nmeExecInstruction).  Then, for a live enemy
 * (actor.unk22 == 1), the routine of its kind (actor.unk20, 7..54).
 *
 * The case blocks are in the ROM's block order, which is not the table's;
 * cc1 lays a switch out in source order.  Kinds that share a routine are
 * adjacent labels on one block.  The 0x8010A62C word ahead of the table is
 * the pad of cc1's own `.align 3`. */
void nmeRunAi(Nme *o) {
    if (o->ai.numNormal != 0) {
        if (o->ai.pause > 0) {
            o->ai.pause--;
        } else if (o->ai.pause < 0) {
            if (o->actor.anim->ended != 0) {
                o->ai.pause = 0;
            }
        } else {
            gNmeChainedSteps = 0;
            if (o->ai.attackTime == 0 && o->ai.cooldown >= 0) {
                nmeCheckConditionals(o);
            }
            nmeExecInstruction(o);
        }
        if (o->actor.unk22 == 1) {
            switch (o->actor.kind) {
        case NME_HUBCHICKEN:
            nmeUpdateHubChicken(o);
            break;
        case NME_BAT:
            nmeUpdateBat(o);
            break;
        case NME_EVILGLOVE:
            nmeUpdateEvilGlove(o);
            break;
        case NME_REGGIE:
            nmeUpdateReggie(o);
            break;
        case NME_SPANK:
            nmeUpdateSpank(o);
            break;
        case NME_BABYSPK:
            nmeUpdateBabySpk(o);
            break;
        case NME_WILLY:
            nmeUpdateWilly(o);
            break;
        case NME_JOFF:
            nmeUpdateJoff(o);
            break;
        case NME_CANCER:
            nmeUpdateCancer(o);
            break;
        case NME_KIRK:
            nmeUpdateKirk(o);
            break;
        case NME_ROBOT:
            nmeUpdateRobot(o);
            break;
        case NME_EVILROBOT:
            nmeUpdateEvilRobot(o);
            break;
        case NME_FUMBLE:
            nmeUpdateFumble(o);
            break;
        case NME_TRACEY:
            nmeUpdateTracey(o);
            break;
        case NME_KLOSET:
            nmeUpdateKloset(o);
            break;
        case NME_BOVVA:
            nmeUpdateBovva(o);
            break;
        case NME_FROG:
            nmeUpdateFrog(o);
            break;
        case NME_CHUCK:
            nmeUpdateChuck(o);
            break;
        case NME_RAPTOR:
            nmeUpdateRaptor(o);
            break;
        case NME_OPEC:
            nmeUpdateOpec(o);
            break;
        case NME_SUCKER:
            nmeUpdateSucker(o);
            break;
        case NME_CYMON:
            nmeUpdateCymon(o);
            break;
        case NME_YOOFOW:
            nmeUpdateYoofow(o);
            break;
        case NME_LIONFISH:
            nmeUpdateLionfish(&o->actor);
            break;
        case NME_ROBES:
            nmeUpdateRobes(o);
            break;
        case NME_GENERALW:
            nmeUpdateGeneralw(o);
            break;
        case NME_BUGLE:
            nmeUpdateBugle(o);
            break;
        case NME_DENNIS:
            nmeUpdateDennis(o);
            break;
        case NME_KEG:
            nmeUpdateKeg(o);
            break;
        case NME_SWISH:
            nmeUpdateSwish(o);
            break;
        case NME_CRUMPET:
            nmeUpdateCrumpet(o);
            break;
        case NME_CANNON:
            nmeUpdateCannon(o);
            break;
        case NME_SAMTEX:
            nmeUpdateSamtex(o);
            break;
        case NME_THRICE:
            nmeUpdateThrice(o);
            break;
        case NME_MALCOM:
            nmeUpdateMalcom(o);
            break;
        case NME_CHOPSTIK:
            nmeUpdateChopstik(o);
            break;
        case NME_CHESTER:
            nmeUpdateChester(&o->actor);
            break;
        case NME_MIKE:
            nmeUpdateMike(o);
            break;
        case NME_MALLET:
            nmeUpdateMallet(o);
            break;
            }
        }
    }
}


/* Per-frame sound for one enemy kind.  While its instruction is opcode 1 the
 * positional sound in unk2C8[0] is started on frame 8 of the step; under any
 * other opcode it is released; and a one-shot is played as the animation
 * passes frame 88.
 *
 * The second test re-reads the opcode from memory and compares it with the
 * register the first read left ($s1) instead of the literal: cse knows that
 * register holds 1 on the path through the call.  An if/else has no second
 * read at all (39 words, 32/42 LCS). */
static void nmeUpdateMallet(Nme *o) {
    if (o->ai.instr.op == NME_OP_MOVE_TO_XZ && o->ai.stepTime == 8) {
        sfxSlotStart(&o->sfx[0], 6, 0x3C, &o->actor.pos, 0x80);
    }
    if (o->ai.instr.op != NME_OP_MOVE_TO_XZ && o->sfx[0].handle != 0) {
        sfxSlotStop(&o->sfx[0]);
    }
    if (nmeAnimPassed(88.0f, &o->actor)) {
        sfxPlayAt(7, &o->actor.pos, 0x64, 0x64);
    }
}


/* While the enemy's animation is clip 0 and its step timer has passed 25:
 * every tenth frame, a sound and a particle whose upward speed grows with the
 * time over.  The frame count is converted int -> f32 -> f64 for the divide
 * (cvt.s.w, cvt.d.s) and the quotient is narrowed again before the add
 * (add.s), which is the two casts. */
static void nmeUpdateYoofow(Nme *o) {
    Bullet *b;

    if (o->actor.anim->seg == 0 && o->ai.stepTime >= 0x1A && gModeFrames % 10 == 0) {
        sfxPlayAt(0x54, &o->actor.pos, 0x3C, 0x80);
        b = bulletFire(&o->actor, 8, 0);
        b->act.vel.y += (f32)((f32)(o->ai.stepTime - 0x19) / 2.5);
    }
}


/* A walking enemy, driven by its animation.  Clip 15 (once its unk08 is
 * clear) and clip 6 steer it, the second at twice the turn rate; clip 10
 * halves the horizontal velocity; clip 5 copies unk78[1] to unk84.y.  Touching
 * ground raises dust, a tremor (quakeStartAt) and a thud.  Footsteps: clip 15
 * at frames 42 and 60, clip 5 at 25 and 35.
 *
 * `a` is a variable of its own: the ROM copies $s1 to $s0 at the top of the
 * function for the one statement that goes through it (0x7C($s0), 0x88($s0));
 * through `o` those are 0x7C($s1) and the copy is a nop (128/131).  $s0 is
 * free again after that statement and cse puts &o->actor.unk34 in it for the
 * three calls of the landing block. */
static void nmeUpdateMike(Nme *o) {
    Actor *a = &o->actor;

    if (o->actor.anim->seg == 0xF && o->actor.anim->loop == 0) {
        actorAccelForward(&o->actor, o->actor.beh->accel, o->actor.beh->moveSpeed);
    }
    if (o->actor.anim->seg == 6) {
        actorAccelForward(&o->actor, o->actor.beh->accel * 2, o->actor.beh->moveSpeed);
    }
    if (o->actor.anim->seg == 0xA) {
        o->actor.vel.x *= 0.5;
        o->actor.vel.z *= 0.5;
    } else if (o->actor.anim->seg == 5) {
        a->targetRot.y = a->rot.y;
    }
    if (o->actor.col->unk188 == 1 && o->actor.col->unk189 == 0) {
        pclRingScaled(&o->actor.pos, 3, 0.0f, 2.0f);
        quakeStartAt(&o->actor.pos, 6, 2000.0f, 500.0f, 1, 2);
        sfxPlayAt(0x36, &o->actor.pos, 0x64, 0x80);
    }
    if (o->actor.anim->seg == 0xF) {
        if (animAtFrame(&o->actor, 42.0f)) {
            sfxPlayAt(0x34, &o->actor.pos, 0x64, 0x80);
        }
        if (animAtFrame(&o->actor, 60.0f)) {
            sfxPlayAt(0x35, &o->actor.pos, 0x64, 0x80);
        }
    }
    if (o->actor.anim->seg == 5) {
        if (animAtFrame(&o->actor, 25.0f)) {
            sfxPlayAt(0x34, &o->actor.pos, 0x32, 0x80);
        }
        if (animAtFrame(&o->actor, 35.0f)) {
            sfxPlayAt(0x35, &o->actor.pos, 0x32, 0x80);
        }
    }
}


/* A jumping enemy.  Flags above bit 16 are rebuilt every frame: 0x60000 while
 * it is off the ground and throughout clip 12.  Sounds: the take-off on frame
 * 2 of clip 6's step, six footfalls of clip 15 (frames 127 to 157, every
 * six), frame 2 of an opcode-0x17 step, clip 8's landing.  Under opcode 0x17
 * unk84.x climbs by 0.08 a frame; on the ground it is zero, and on the frame
 * of landing there is dust and unk78[0] drops by one.
 *
 * Two variables hold the object, as in nmeUpdateLionfish: the parameter in $s0
 * and a copy in $s1.  cse turns every read through the copy inside the first
 * extended basic block back into the original, so what the ROM shows of the
 * split is the code behind the first label: the AI members, the sound
 * positions and nmeAnimPassed's argument go through $s1, the Actor's own
 * members (unk28, unkD8, unk78, unk84, the dust position, and unkDC in the
 * clip-15 test at 0x80199370) through $s0. */
static void nmeUpdateChester(Actor *a) {
    Nme *o = (Nme *)a;

    a->flags &= 0x1FFFF;
    if (a->col->unk188 == 0) {
        a->flags |= 0x60000;
    }
    if (a->anim->seg == 0xC) {
        a->flags |= 0x60000;
    } else if (a->anim->seg == 6 && o->ai.stepTime == 2) {
        sfxPlayAt(0x4D, &o->actor.pos, 0x64, 0x3C);
    } else if (a->anim->seg == 0xF) {
        if (nmeAnimPassed(127.0f, &o->actor) || nmeAnimPassed(133.0f, &o->actor) ||
            nmeAnimPassed(139.0f, &o->actor) || nmeAnimPassed(145.0f, &o->actor) ||
            nmeAnimPassed(151.0f, &o->actor) || nmeAnimPassed(157.0f, &o->actor)) {
            sfxPlayAt(0x4C, &o->actor.pos, 0x32, 0x80);
        }
    }
    if (o->ai.instr.op == NME_OP_JUMP) {
        if (o->ai.stepTime == 2) {
            sfxPlayAt(0x76, &o->actor.pos, 0x32, 0x80);
        }
        a->targetRot.x += 0.08;
    }
    if (a->col->unk188 != 0) {
        a->targetRot.x = 0.0f;
        if (a->col->unk189 == 0) {
            if (o->actor.anim->seg == 8) {
                sfxPlayAt(0x4B, &o->actor.pos, 0x64, 0x80);
            }
            pclRingScaled(&a->pos, 3, 0.0f, 2.0f);
            a->rot.x -= 1.0f;
        }
    }
}


/* A spitting enemy.  A one-shot on frames 18 and 27 of an opcode-4 step.
 * Under opcode 7 it fires on frame 54 (operand 0) or frame 9 (operand 1): from
 * a point under its collision record's unk7C, a puff, two particles thrown
 * at 5 units sideways and 10..14 up and turned to a random heading, a tremor,
 * a sound and nmeSpawnRing.
 *
 * `c` is a variable (o + 0xE4 in $s0, with the first test still through `o`:
 * 0xE4($s2), 0x25C($s2)).  The two throws are written out twice; this cc1
 * does not unroll.  pclRingScaled's third parameter is an f32: the 0.0f that
 * goes into vel.z and into nmeSpawnRing lives in $f20, and the ROM passes
 * that register (mfc1 $a2,$f20) where an integer 0 would be $zero. */
static void nmeUpdateThrice(Nme *o) {
    NmeAi *ai = &o->ai;
    s32 fire = 0;
    Vec3f pos;
    Vec3f vel;

    if (o->ai.instr.op == NME_OP_ANIM_DUST && (o->ai.stepTime == 0x12 || o->ai.stepTime == 0x1B)) {
        sfxPlayAt(0x33, &o->actor.pos, 0x64, 0x80);
    }
    if (ai->instr.op == NME_OP_PLAY_ANIM && ai->instr.unk04.i == 0 && ai->stepTime == 0x36) {
        fire = 1;
    }
    if (ai->instr.op == NME_OP_PLAY_ANIM && ai->instr.unk04.i == 1 && ai->stepTime == 9) {
        fire = 1;
    }
    if (fire) {
        pos = o->actor.col->spheres[1].unk00;
        pos.y -= o->actor.col->spheres[1].unk18 - 2.0f;
        pclRingScaled(&pos, 6, 0.0f, 0.5f);
        vel.x = 5.0f;
        vel.y = randInt(5) + 10;
        vel.z = 0.0f;
        vec3RotateY(&vel, &vel, randInt(6));
        pclSpawn(2, &pos, &vel, 0, 0);
        vel.x = 5.0f;
        vel.y = randInt(5) + 10;
        vel.z = 0.0f;
        vec3RotateY(&vel, &vel, randInt(6));
        pclSpawn(2, &pos, &vel, 0, 0);
        quakeStartAt(&o->actor.pos, 6, 800.0f, 600.0f, 1, 0xA);
        sfxPlayAt(0x32, &o->actor.pos, 0x64, 0x80);
        nmeSpawnRing(&pos, 0xA, 0.0f, 0.2f);
    }
}


/* Per-frame sounds and steering for one enemy kind.  One-shots as animation
 * clips 5 and 10 pass frames 157 and 191; a positional loop in unk2C8[0]
 * started with clip 11, and afterwards kept running only while the collision
 * record's unk188 is set.  Under opcode 7 with operand unk04 == 1 the enemy is
 * steered (actorAccelForward) and its animation's unk0C follows its speed (0.3 of
 * the velocity's length); after 200 frames of that step nmeKill is
 * called. */
static void nmeUpdateKeg(Nme *o) {
    if (o->actor.anim->seg == 5 && nmeAnimPassed(157.0f, &o->actor)) {
        sfxPlayAt(0x49, &o->actor.pos, 0x64, 0x80);
    }
    if (o->actor.anim->seg == 0xA && nmeAnimPassed(191.0f, &o->actor)) {
        sfxPlayAt(0x49, &o->actor.pos, 0x64, 0x80);
    }
    if (o->actor.anim->seg == 0xB && o->sfx[0].handle == 0) {
        sfxSlotStart(&o->sfx[0], 0x4A, 0x64, &o->actor.pos, 0x80);
    }
    if (o->sfx[0].level != 0) {
        if (o->sfx[0].handle != 0) {
            if (o->actor.col->unk188 == 0) {
                sfxSlotStop(&o->sfx[0]);
            }
        } else if (o->actor.col->unk188 != 0) {
            sfxSlotStart(&o->sfx[0], 0x4A, 0x64, &o->actor.pos, 0x80);
        }
    }
    if (o->ai.instr.op == NME_OP_PLAY_ANIM && o->ai.instr.unk04.i == 1) {
        actorAccelForward(&o->actor, 0.85f, o->actor.beh->maxSpeed);
        o->actor.anim->speed = sqrtf(o->actor.vel.x * o->actor.vel.x +
                                      o->actor.vel.y * o->actor.vel.y +
                                      o->actor.vel.z * o->actor.vel.z) * 0.3;
        if (o->ai.stepTime >= 0xC9) {
            nmeKill(o);
        }
    }
}


/* Landing.  When the enemy's collision record says it touched ground this
 * frame (unk188 == 1, unk189 == 0): a thud and dust if it was falling faster
 * than 5 units a frame, then a bounce off the ground along its own normalised
 * velocity, scaled by a tenth of the vertical speed.  Either way the 0x01000000
 * flag follows whether the player is standing on it (gPlayerActor.owner).
 *
 * The -5.0f of both tests is one load into $f20, kept across the calls. */
static void nmeUpdateDennis(Nme *o) {
    Vec3f dir;
    f64 speed;

    if (o->actor.col->unk188 == 1 && o->actor.col->unk189 == 0) {
        if (o->actor.prevVel.y < -5.0f) {
            sfxPlayAt(0x14, &o->actor.pos, 0x64, 0x80);
        }
        animPlay(&o->actor, 5, 1, 0, 0.0f);
        if (o->actor.prevVel.y < -5.0f) {
            pclRingScaled(&o->actor.pos, 4, 0.0f, 2.0f);
        }
        dir = o->actor.vel;
        vec3Normalize(&dir);
        speed = o->actor.vel.y * 0.1;
        actorSquash(&o->actor, &dir, (speed > 0.0) ? speed : -speed, o->actor.beh->squashMax);
    }
    if (gPlayerActor.owner == &o->actor) {
        o->actor.flags |= 0x01000000;
    } else {
        o->actor.flags &= ~0x01000000;
    }
}


/* A hovering enemy that the ball (gBall) can ride.  A voice at random
 * about once in four of every 64th frame; while the ball sits on it and
 * gBallState.kind is 1, it sinks by a third of gGravity a frame.
 *
 * With a reaction latched (ai.unk174): steps 2 and 3 run a positional loop and
 * halve the ball's horizontal speed, the other steps fade the loop out; steps
 * 1 to 3 aim it at the ball (yaw, and pitch less 0.3) and turn it there, and
 * under opcode 7 also brake it to 0.6 and push the ball along the line between
 * them, harder as the step goes on (up to 3); step 4 levels it out again,
 * from frame 5, by turning towards its own heading about the vertical.
 * Otherwise the loop fades out, the spin axis (unkAC) wanders by a random
 * twentieth and is renormalised, and a ball resting on it slower than 0.3 is
 * carried round (actorRoll).
 *
 * The ball's members are spelled off gBall, the Actor other files
 * declare: the ROM forms &gBall itself from them (addiu $a0,$s2,-0x34
 * off &unk34 at 0x80199D94, addiu $a0,$s2,-0x2C off &unk2C at 0x80199FF0).
 * The clamp is MIN(3.0f, t), in that operand order (c.lt.s $f6,$f4). */
static void nmeUpdateBugle(Nme *o) {
    Vec3f d;
    Quat q;
    Quat axis;
    f32 t;

    if ((gModeFrames & 0x3F) == 0x3F && randInt(0x14) < 5) {
        sfxPlayAt(0x19, &o->actor.pos, 0x64, 0x80);
    }
    if (gBall.owner == &o->actor && gBallState.kind == 1) {
        o->actor.vel.y -= gGravity / 3.0f;
    }
    if (o->ai.attackTime != 0) {
        if (o->ai.step >= 2 && o->ai.step <= 3) {
            if (o->sfx[0].handle == 0) {
                sfxSlotStart(&o->sfx[0], 0x1A, 0x64, &o->actor.pos, 0x80);
            }
            gBall.vel.x *= 0.5;
            gBall.vel.z *= 0.5;
        } else if (o->sfx[0].handle != 0) {
            o->sfx[0].level -= 5;
            if (o->sfx[0].level <= 0) {
                sfxSlotStop(&o->sfx[0]);
            }
        }
        if (o->ai.step >= 1 && o->ai.step <= 3) {
            d.x = gBall.pos.x - o->actor.pos.x;
            d.y = gBall.pos.y - o->actor.pos.y;
            d.z = gBall.pos.z - o->actor.pos.z;
            o->actor.rot.y = angleWrap(atan2Table(d.x, d.z));
            o->actor.rot.x =
                angleWrap(-atan2Table(d.y, sqrtf(d.x * d.x + d.z * d.z)) - 0.3);
            o->actor.rot.z = 0.0f;
            eulerToQuat(&q, &o->actor.rot.x);
            if (o->ai.instr.op == NME_OP_PLAY_ANIM) {
                o->actor.vel.x *= 0.6;
                o->actor.vel.y *= 0.6;
                o->actor.vel.z *= 0.6;
                vec3Normalize(&d);
                t = (f32)o->ai.stepTime * 2.0 / 19.0 + 1.0;
                t = MIN(3.0f, t);
                actorSquash(&gBall, &d, -t, 1.0f - t / 6.0f);
                quatTurnToward(&o->actor.orient, &q, 0.3f, &o->actor.orient);
            } else {
                quatTurnToward(&o->actor.orient, &q, 0.1f, &o->actor.orient);
            }
            o->actor.spin.w = 0.0f;
        } else if (o->ai.step == 4) {
            o->actor.spin.w = 0.0f;
            if (o->ai.stepTime >= 5) {
                d.x = 0.0f;
                d.y = 0.0f;
                d.z = 1.0f;
                vec3RotateQuat(&d, &d, &o->actor.orient);
                axis.xyz.x = 0.0f;
                axis.xyz.y = 1.0f;
                axis.xyz.z = 0.0f;
                axis.w = atan2Table(d.x, d.z);
                axisAngleToQuat(&q, &axis);
                quatTurnToward(&o->actor.orient, &q, 0.5f, &o->actor.orient);
            }
        }
    } else {
        if (o->sfx[0].handle != 0) {
            o->sfx[0].level -= 5;
            if (o->sfx[0].level <= 0) {
                sfxSlotStop(&o->sfx[0]);
            }
        }
        d.x = randInt(0x15) - 10;
        d.y = randInt(0x15) - 10;
        d.z = randInt(0x15) - 10;
        vec3Normalize(&d);
        d.x *= 0.05;
        d.y *= 0.05;
        d.z *= 0.05;
        o->actor.spin.xyz.x += d.x;
        o->actor.spin.xyz.y += d.y;
        o->actor.spin.xyz.z += d.z;
        vec3Normalize(&o->actor.spin.xyz);
        o->actor.spin.w = 0.035f;
        if (gBall.owner == &o->actor) {
            if (sqrtf(gBall.vel.x * gBall.vel.x +
                      gBall.vel.z * gBall.vel.z) < 0.3) {
                d.x = 0.0f;
                d.y = o->actor.radius;
                d.z = 0.0f;
                vec3RotateAxisAngle(&d, &d, &o->actor.spin);
                actorRoll(&gBall, d.x, d.z);
            }
        }
    }
}


/* A stomping enemy.  Bit 8 of its collision record's unk9E is set every frame
 * and cleared again while an opcode-7 (operand 0) step has its animation
 * between frames 10 and 30, when D_802978F4 is also forced to (30, 30, 30).
 * Sounds: one of two at random every third frame of clip 15, one as the
 * animation passes frame 46.  For one animation step starting at frame 24:
 * a sound, a puff under the collision point and two thrown particles, as in
 * nmeUpdateThrice.
 *
 * The three stores are one chained assignment: they come out z, y, x from the
 * register the 30.0f of the compare is already in.  D_802978F4 is declared as
 * src/game/debug.c declares it; src/game/game.c reaches the same three
 * words as members 0xC..0x14 of the object at 0x802978E8, and nothing here
 * tells the two apart (three symbolic stores either way). */
static void nmeUpdateGeneralw(Nme *o) {
    NmeAi *ai = &o->ai;
    Vec3f pos;
    Vec3f vel;

    o->actor.col->spheres[1].flags |= 8;
    if (o->actor.anim->seg == 0xF && gModeFrames % 3 == 0) {
        sfxPlayAt(randInt(2) == 0 ? 9 : 8, &o->actor.pos, 0x46, 0x80);
    }
    if (ai->instr.op == NME_OP_PLAY_ANIM && ai->instr.unk04.i == 0) {
        if (o->actor.anim->frame > 10.0f && o->actor.anim->frame < 30.0f) {
            D_802978E8.unk0C.x = D_802978E8.unk0C.y = D_802978E8.unk0C.z = 30.0f;
            o->actor.col->spheres[1].flags &= ~8;
        }
        if (nmeAnimPassed(46.0f, &o->actor)) {
            sfxPlayAt(0x7B, &o->actor.pos, 0x64, 0x80);
        }
        if (o->actor.anim->frame >= 24.0f && o->actor.anim->frame < o->actor.anim->speed + 24.0f) {
            sfxPlayAt(0xB, &o->actor.pos, 0x64, 0x80);
            pos = o->actor.col->spheres[1].unk00;
            pos.y -= o->actor.col->spheres[1].unk18;
            pclRingScaled(&pos, 4, 2.0f, 2.0f);
            vel.x = 5.0f;
            vel.y = randInt(5) + 10;
            vel.z = 0.0f;
            vec3RotateY(&vel, &vel, randInt(6));
            pclSpawn(2, &pos, &vel, 0, 0);
            vel.x = 5.0f;
            vel.y = randInt(5) + 10;
            vel.z = 0.0f;
            vec3RotateY(&vel, &vel, randInt(6));
            pclSpawn(2, &pos, &vel, 0, 0);
        }
    }
}


/* Opcode 0x17, a timed hop, driven by the step timer.  Frame 1: velocity cut
 * to 0.3.  Frame 9: vertical speed from the instruction (unk08).  From frame
 * 9 on, flag 0x200000 is clear until frame 14 and set after; until frame 18
 * the enemy is lifted by a third of gGravity a frame and steered
 * (actorAccelForward) by the instruction's unk0C; on frame 35 an animation is
 * started; before 35 it brakes on the ground plane, from 35 on it sinks by 4
 * a frame.
 *
 * What the ROM decided about the spelling:
 *  - The parameter is not the variable the body uses.  It stays in $a0, is
 *    read twice (o + 0xE4 is formed from $a0, ahead of the copy to $s0) and
 *    is still there, never reloaded, as actorAccelForward's first argument, while
 *    everything else goes through the copy in $s0.  actorAccelForward takes an
 *    Actor *, so the parameter is the Actor and `o` the enemy it opens.
 *    With one variable the call reloads $a0 from $s0 (104/109 LCS).
 *  - `c` is assigned before `o` (addiu $s1,$a0,0xE4 precedes addu $s0,$a0).
 *  - `in` is a variable of its own: a copy of $s1 is made into $a1 at the top
 *    of the function and the one read through it is 0xC($a1).  Without it the
 *    read is 0xC($s1) and the copy is gone (105/109 LCS).
 *  - The timer is read through `o` in the first half (0x25C($s0)) and
 *    through `c` in the second (0x178($s1)). */
static void nmeUpdateLionfish(Actor *a) {
    NmeAi *ai = &((Nme *)a)->ai;
    Nme *o = (Nme *)a;
    Instr *in = &ai->instr;

    if (o->ai.instr.op == NME_OP_JUMP) {
        if (o->ai.stepTime == 1) {
            o->actor.vel.x *= 0.3;
            o->actor.vel.y *= 0.3;
            o->actor.vel.z *= 0.3;
        }
        if (o->ai.stepTime == 9) {
            o->actor.vel.y = o->ai.instr.unk04.v.y;
        }
        if (o->ai.stepTime >= 9) {
            if (o->ai.stepTime < 0xE) {
                o->actor.flags &= ~0x200000;
            } else {
                o->actor.flags |= 0x200000;
            }
            if (ai->stepTime < 0x12) {
                o->actor.vel.y += gGravity / 3.0f;
                actorAccelForward(a, in->unk04.v.z, 20.0f);
            } else {
                if (ai->stepTime == 0x23) {
                    animPlay(&o->actor, 8, 0, 0, 0.0f);
                }
                if (ai->stepTime < 0x23) {
                    o->actor.vel.x *= 0.2;
                    o->actor.vel.z *= 0.2;
                    o->actor.vel.y = 0.0f;
                }
                if (ai->stepTime >= 0x23) {
                    o->actor.vel.y -= 4.0f;
                }
            }
        }
    }
}


/* A hopping enemy, driven by its animation.  A one-shot as clip 5 passes
 * frame 35; on the ground (collision unk188) the horizontal velocity is
 * halved every frame.  When the clip has finished (unk04): clip 5 repeats
 * while the hop counter ai.unk188 lasts and then gives way to clip 10; clip 10
 * launches the hop (clip 7, 8 units a frame upwards, a sound, a steer); and
 * clip 7 ends on landing with clip 8, clip 5 queued behind it, three more
 * hops on the counter and the heading advanced by 1.2 through angleWrap.
 * The case blocks are in the ROM's order, 5, 10, 7. */
void nmeUpdateNmefrog(Nme *o) {
    if (o->actor.anim->seg == 5 && nmeAnimPassed(35.0f, &o->actor)) {
        sfxPlayAt(0xDA, &o->actor.pos, 0x32, 0x76);
    }
    if (o->actor.col->unk188 != 0) {
        o->actor.vel.x *= 0.5;
        o->actor.vel.z *= 0.5;
    }
    if (o->actor.anim->ended != 0) {
        switch (o->actor.anim->seg) {
        case 5:
            if (o->ai.unk188 != 0) {
                o->ai.unk188--;
                animPlay(&o->actor, 5, 0, 0, 0.0f);
            } else {
                animPlay(&o->actor, 0xA, 0, 0, 0.0f);
            }
            break;
        case 10:
            animPlay(&o->actor, 7, 0, 0, 0.0f);
            o->actor.vel.y = 8.0f;
            sfxPlayAt(0x68, &o->actor.pos, 0x32, 0x6E);
            actorAccelForward(&o->actor, 4.0f, 50.0f);
            break;
        case 7:
            if (o->actor.col->unk188 != 0) {
                animPlay(&o->actor, 8, 0, 0, 0.0f);
                animPlay(&o->actor, 5, 0, 1, 0.0f);
                o->ai.unk188 = 3;
                o->actor.targetRot.y = angleWrap(o->actor.targetRot.y + 1.2);
            }
            break;
        }
    }
}


/* A burrowing enemy.  Footstep and voice one-shots by animation clip and
 * frame (the case blocks are in the ROM's order: 15, 9, 5, 12); clip 9 gets
 * its own pair of steering parameters in the behaviour record and every other
 * clip the defaults; clip 12 throws up a particle at a random spot under the
 * enemy from frame 48 on and sets unk70 to 0.96, where the other clips take
 * unk70 from the behaviour record; and clip 5 shakes the screen around the
 * player between frames 83 and 90 unless a shake is already running.
 *
 * The two arms of the steering if/else store the same two members in opposite
 * orders (0x8 then 0xC, 0xC then 0x8); that is the ROM's order in each. */
static void nmeUpdateWilly(Nme *o) {
    Vec3f pos;

    switch (o->actor.anim->seg) {
    case 15:
        if (nmeAnimPassed(1.0f, &o->actor)) {
            sfxPlayAt(0x2E, &o->actor.pos, 0xA, 0x80);
        } else if (nmeAnimPassed(14.0f, &o->actor)) {
            sfxPlayAt(0x2F, &o->actor.pos, 0xA, 0x80);
        }
        break;
    case 9:
        if (nmeAnimPassed(28.0f, &o->actor) || nmeAnimPassed(36.0f, &o->actor)) {
            sfxPlayAt(0x2E, &o->actor.pos, 0xA, 0x80);
        } else if (nmeAnimPassed(32.0f, &o->actor) || nmeAnimPassed(40.0f, &o->actor)) {
            sfxPlayAt(0x2F, &o->actor.pos, 0xA, 0x80);
        }
        break;
    case 5:
        if (nmeAnimPassed(84.0f, &o->actor)) {
            sfxPlayAt(0x2C, &o->actor.pos, 0xFF, 0x80);
        }
        break;
    case 12:
        if (nmeAnimPassed(56.0f, &o->actor)) {
            sfxPlayAt(0x2D, &o->actor.pos, 0x64, 0x80);
        }
        break;
    }
    if (o->actor.anim->seg == 9) {
        o->actor.beh->maxSpeed = 160.0f;
        o->actor.beh->moveSpeed = 8.0f;
    } else {
        o->actor.beh->moveSpeed = 2.0f;
        o->actor.beh->maxSpeed = 40.0f;
    }
    if (o->actor.anim->seg == 0xC) {
        if (o->actor.anim->frame > 48.0f) {
            pos.x = o->actor.pos.x + randInt(5) - 2.0f;
            pos.y = o->actor.pos.y - o->actor.radius + 3.0f;
            pos.z = o->actor.pos.z + randInt(5) - 2.0f;
            pclSpawn(0, &pos, &D_801ED3C4, 0, 0);
        }
        o->actor.damping = 0.96f;
    } else {
        o->actor.damping = o->actor.beh->damping;
    }
    if (o->actor.anim->seg == 5 && o->actor.anim->frame > 83.0f && o->actor.anim->frame < 90.0f &&
        gQuake.timer == 0) {
        quakeStartAt(&gPlayerActor.pos, 0x32, 700.0f, 350.0f, 1, 2);
    }
}
