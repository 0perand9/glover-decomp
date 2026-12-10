/*
 * code_80197360 -- vram 0x80197360-0x8019A990, 22 functions, 13872 bytes.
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
 * LOWER SEAM 0x80197360.  PAD -- two zero words below it; see code_80191120.
 *
 * UPPER SEAM 0x8019A990.  FILL -- 8 bytes at 0x8019A988, the words 0000C800 00000000, i.e.
  "sll $t9, $zero, 0" and a zero. splat labelled them "func_8019A988"
  because spimdisasm could disassemble them, but there is no jr $ra in
  them and a compiled function always returns, so they are fill, not a
  function. find_boundaries misses this one too (see code_8018B310).
 *
 * WHY FOURTEEN.  Fourteen rcsid runs sit between code_80188F90's (run 36) and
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
 * rest are src/code_8019A990.c's.  All 22 functions are C.  What the object
 * added to the method is in notes/code_80197360_NOTES.md.
 */

#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

#define MIN(a, b) ((a) < (b) ? (a) : (b))

/* THIS OBJECT'S UNINITIALISED GLOBAL: its .bss, the word at 0x8029F100
 * (notes/DATA_HIGH_EXTENTS.md). A per-frame count nmeExecInstruction keeps and
 * nmeRunAi clears; only this object touches it. Not `static` for want
 * of evidence: a four-byte variable aligns to 4 under either rule
 * (notes/BSS_ALIGNMENT.md). */
s32 gNmeChainedSteps;
extern s32    sprintf(void *buf, void *fmt, ...);
s32 nmeConditionsMet(Nme *o, Instr *in);
void func_801B70F8(Vec3f *arg0, s32 arg1, f32 arg2, f32 arg3);
void func_801B10B8(Actor *a, Vec3f *dir, f32 arg2, f32 arg3);
f32 atan2Table(f32 y, f32 x);
void quatTurnToward(Quat *a, Quat *b, f32 c, Quat *d);
void vec3RotateAxisAngle(Vec3f *dst, Vec3f *src, Quat *q);
void func_801B2B58(Actor *a, f32 b, f32 c);
f32 sqrtf(f32 x);

/* The per-kind enemy routines nmeRunAi dispatches to: the ones below it
 * in this file, then src/code_8019A990.c's. */
void nmeUpdateMallet(Nme *o);
void nmeUpdateYoofow(Nme *o);
void nmeUpdateMike(Nme *o);
void nmeUpdateChester(Actor *a);
void nmeUpdateThrice(Nme *o);
void nmeUpdateKeg(Nme *o);
void nmeUpdateDennis(Nme *o);
void nmeUpdateBugle(Nme *o);
void nmeUpdateGeneralw(Nme *o);
void nmeUpdateLionfish(Actor *a);
void nmeUpdateWilly(Nme *o);

/* THIS OBJECT OWNS ITS .rodata RUN -- rcsid run 42, ROM 0xB480..0xB830,
 * declared as a ".rodata, code_80197360" subsegment in glover.yaml.  So a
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
 * src/code_80133E60.c has the measurement; it was a GLOBAL_ASM pragma for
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
void NMEInitInstruction(void *stream, Instr **dest) {
    char name[0x100];
    s16 op;
    s16 arg;

    func_801831FC(&op, stream, 2);
    func_801831FC(&arg, stream, 2);
    *dest = jalloc(0x48, 1, "Instruct");
    (*dest)->duration = arg;
    (*dest)->op = op;
    if (op == 0 || op == 0x16 || op == 1 || op == 2 || op == 9 || op == 0xD) {
        func_801831FC(&(*dest)->unk04, stream, 0xC);
        func_801831FC(&(*dest)->unk1C, stream, 4);
        func_801831FC(&(*dest)->condMin, stream, 4);
        func_801831FC(&(*dest)->condMax, stream, 4);
        func_801831FC(&(*dest)->flags, stream, 4);
        func_801831FC(&(*dest)->cond, stream, 2);
    } else if (op == 3) {
        func_801831FC(&(*dest)->unk04, stream, 0xC);
        func_801831FC(&(*dest)->unk04.box.size, stream, 0xC);
        func_801831FC(&(*dest)->unk1C, stream, 4);
        func_801831FC(&(*dest)->condMin, stream, 4);
        func_801831FC(&(*dest)->condMax, stream, 4);
        func_801831FC(&(*dest)->flags, stream, 4);
        func_801831FC(&(*dest)->cond, stream, 2);
    } else if (op == 4 || op == 5 || op == 6 || op == 7 || op == 0xC || op == 0xF || op == 0xE ||
               op == 0x10 || op == 0x12 || op == 0x13 || op == 0x14 || op == 0x15 || op == 0x18) {
        func_801831FC(&(*dest)->unk04, stream, 4);
        func_801831FC(&(*dest)->unk1C, stream, 4);
        func_801831FC(&(*dest)->condMin, stream, 4);
        func_801831FC(&(*dest)->condMax, stream, 4);
        func_801831FC(&(*dest)->flags, stream, 4);
        func_801831FC(&(*dest)->cond, stream, 2);
    } else if (op == 8 || op == 0x11) {
        func_801831FC(&(*dest)->unk04, stream, 4);
        func_801831FC(&(*dest)->unk1C, stream, 4);
        func_801831FC(&(*dest)->condMin, stream, 4);
        func_801831FC(&(*dest)->condMax, stream, 4);
        func_801831FC(&(*dest)->flags, stream, 4);
        func_801831FC(&(*dest)->cond, stream, 2);
    } else if (op == 0xA || op == 0xB || op == 0x17) {
        func_801831FC(&(*dest)->unk04, stream, 0xC);
        func_801831FC(&(*dest)->unk1C, stream, 4);
        func_801831FC(&(*dest)->condMin, stream, 4);
        func_801831FC(&(*dest)->condMax, stream, 4);
        func_801831FC(&(*dest)->flags, stream, 4);
        func_801831FC(&(*dest)->cond, stream, 2);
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
__inline void nmeSetStep(Nme *o, s16 i, s32 arg2) {
    NmeAi *c = &o->ai;
    if (o->ai.instr.op == 0xD) {
        o->actor.unk84.x = 0.0f;
    }
    if (arg2 == 0) {
        while (nmeConditionsMet(o, c->program[i]) == 0) {
            i++;
        }
    }
    c->step = i;
    c->instr = *c->program[i];
    c->stepTime = 0;
    c->stepLeft = c->instr.duration;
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
 *  - Opcode 7's flags reach func_80133998 as two arguments, bit 0 and bit 1
 *    (andi / srl / andi off one load in $a3).
 *  - nmeMoveToXZ takes the flags as a fourth argument: they are loaded into
 *    $a3 for the 0x80000 test at 0x80197BDC and left there for the call. */
void nmeExecInstruction(Nme *o) {
    s32 done = 0;
    u8 step = o->ai.step;
    u8 next;
    NmeAi *c = &o->ai;
    Instr *in = &c->instr;
    Vec3f d;

    if (o->ai.attackTime != 0) {
        o->ai.attackTime++;
    }
    if (o->ai.bobPeriod != 0) {
        o->actor.unk58.y += sineWave(o->ai.bobPeriod, 0.0f, gModeFrames) * o->ai.bobAmp;
    }
    if (o->ai.instr.flags & 0x100000) {
        d.x = gPlayerActor.unk34.x - o->actor.unk34.x;
        d.y = gPlayerActor.unk34.y - o->actor.unk34.y;
        d.z = gPlayerActor.unk34.z - o->actor.unk34.z;
        o->actor.unk84.y = angleWrap(atan2Table(d.x, d.z));
    }
    if (o->ai.instr.flags & 0x200000) {
        d.x = D_8029F978.unk34.x - o->actor.unk34.x;
        d.y = D_8029F978.unk34.y - o->actor.unk34.y;
        d.z = D_8029F978.unk34.z - o->actor.unk34.z;
        o->actor.unk84.y = angleWrap(atan2Table(d.x, d.z));
    }
    if (o->ai.instr.flags & 0x400000) {
        if (vec3DistSq(&gPlayerActor.unk34, &o->actor.unk34) <
            vec3DistSq(&D_8029F978.unk34, &o->actor.unk34)) {
            d.x = gPlayerActor.unk34.x - o->actor.unk34.x;
            d.y = gPlayerActor.unk34.y - o->actor.unk34.y;
            d.z = gPlayerActor.unk34.z - o->actor.unk34.z;
        } else {
            d.x = D_8029F978.unk34.x - o->actor.unk34.x;
            d.y = D_8029F978.unk34.y - o->actor.unk34.y;
            d.z = D_8029F978.unk34.z - o->actor.unk34.z;
        }
        o->actor.unk84.y = angleWrap(atan2Table(d.x, d.z));
    }
    switch (in->op) {
    case 22:
        vec3AddScaled(&d, &o->actor.unk34, &in->unk04.v, 10.0f);
        if (nmeTurnToward(o, &d) == 1 || (in->flags & 0x1000)) {
            nmeMoveTo(o, &d, 0.0f, in->flags);
        }
        break;
    case 0:
        if (nmeMoveTo(o, &in->unk04.v, in->unk1C.f, in->flags) == 1) {
            next = c->step + 1;
            done = 1;
            if (!(in->flags & 0x4000)) {
                func_80133998(&o->actor, 0xE, 0, 0, 0.0f);
            }
        }
        break;
    case 1:
        if (c->stepTime == 0) {
            if (in->flags & 0x40000) {
                func_80133998(&o->actor, 0xD, 0, 0, 0.0f);
                func_80133998(&o->actor, 9, 1, 1, 0.0f);
            } else if (!(in->flags & 0x4000)) {
                func_80133998(&o->actor, 0xD, 0, 0, 0.0f);
                func_80133998(&o->actor, 0xF, 1, 1, 0.0f);
            }
        }
        if ((in->flags & 0x80000) && o->actor.unkDC->unk02 == 0xD) {
            break;
        }
        if (nmeMoveToXZ(o, &in->unk04.v, in->unk1C.f, in->flags) == 1) {
            next = c->step + 1;
            done = 1;
        }
        break;
    case 2:
        if (nmeTurnToward(o, &in->unk04.v) == 1) {
            next = c->step + 1;
            done = 1;
        }
        break;
    case 3:
        nmeWander(o);
        break;
    case 4:
        func_80193988(o);
        if (c->stepLeft < 0 && o->actor.unkDC->unk04 != 0) {
            if (o->actor.unkDC->unk04 == 6 || !(in->unk04.i & 4)) {
                next = c->step + 1;
                done = 1;
            }
        }
        break;
    case 24:
        nmeKill(o);
        return;
    case 5:
        func_80194CC8(o);
        if (c->stepLeft == -1 && o->actor.unkDC->unk04 != 0) {
            next = c->step + 1;
            done = 1;
        }
        break;
    case 7:
        if (c->stepTime == 0) {
            if (c->instr.flags & 4) {
                func_80133B9C(&o->actor);
            }
            if (c->instr.unk04.i >= 0) {
                if (c->instr.flags & 2) {
                    o->actor.unkDC->unk08 = 0;
                }
                func_80133998(&o->actor, in->unk04.i + 10, c->instr.flags & 1, (c->instr.flags >> 1) & 1,
                              0.0f);
            } else {
                if (c->instr.flags & 2) {
                    o->actor.unkDC->unk08 = 0;
                }
                func_80133998(&o->actor, in->unk1C.i, c->instr.flags & 1, (c->instr.flags >> 1) & 1,
                              0.0f);
            }
        }
        if (c->stepLeft < 0 && o->actor.unkDC->unk04 != 0 &&
            o->actor.unkDC->unk04 == o->actor.unkDC->unk02 + 1) {
            if (in->unk04.i < 0) {
                if (o->actor.unkDC->unk02 == in->unk1C.i) {
                    next = c->step + 1;
                    done = 1;
                }
            } else if (o->actor.unkDC->unk02 == in->unk04.i + 10) {
                next = c->step + 1;
                done = 1;
            }
        }
        break;
    case 6:
        func_80194CC8(o);
        next = c->step + 1;
        done = 1;
        break;
    case 8:
        if (nmeFacePlayer(o, c->instr.flags) == 1 && c->stepLeft < 0) {
            next = c->step + 1;
            done = 1;
        }
        break;
    case 9:
        if (nmeFollowPlayer(o) == 1) {
            next = c->step + 1;
            done = 1;
        }
        break;
    case 10:
        nmeGrab(o, &in->unk04.v, in->unk1C.i, in->flags);
        next = c->step + 1;
        done = 1;
        break;
    case 11:
        if (c->stepTime == 0) {
            if (in->flags & 0x80) {
                if (D_8029F978.unk2C == &o->actor) {
                    func_801B1344(5);
                }
                vec3RotateY(&d, &in->unk04.v, o->actor.unk78.y);
                d.x *= 0.5;
                d.z *= 0.5;
                D_8029F978.unk58 = d;
            }
            if (in->flags & 0x40) {
                if (gPlayerActor.unk2C == &o->actor) {
                    func_80173F6C(5);
                }
                vec3RotateY(&d, &in->unk04.v, o->actor.unk78.y);
                gPlayerActor.unk58 = d;
                gPlayerActor.unk28 |= 0x1002000;
                gPlayerActor.unk84.x = 1.570796327f;
            }
        }
        if (c->stepLeft != -1 || o->actor.unkDC->unk04 != 0) {
            next = c->step + 1;
            done = 1;
        }
        break;
    case 12:
        nmeFleePlayer(o);
        break;
    case 13:
        nmeOrbit(o);
        break;
    case 23:
        nmeJump(o);
        if (c->stepTime >= 0xB) {
            if (o->actor.unkDC->unk02 == 8 && o->actor.unkDC->unk04 != 0) {
                next = c->step + 1;
                done = 1;
            } else if (o->actor.unkD4->unk09 != 0 || o->actor.unkD8->unk188 != 0) {
                if (!(in->unk1C.i & 0x4000)) {
                    func_80133998(&o->actor, 8, 0, 0, 0.0f);
                } else {
                    next = c->step + 1;
                    done = 1;
                }
            }
        }
        break;
    case 15:
        nmeStartAttack(o);
        done = 1;
        next = 0;
        break;
    case 16:
        if (c->stepTime == 0 && !(in->flags & 0x4000)) {
            func_80133998(&o->actor, 3, 0, in->unk1C.i & 0xFF, 0.0f);
        }
        if (c->stepLeft == 0 || (c->stepLeft < 0 && o->actor.unkDC->unk04 != 0)) {
            nmeEndAttack(o);
            next = c->step;
            done = 1;
        }
        break;
    case 14:
        next = c->step + 1;
        done = 1;
        c->cooldown = in->unk04.i;
        break;
    case 17:
        nmeCharge(o);
        break;
    case 18:
        next = in->unk04.i;
        done = 1;
        break;
    case 20:
        if (c->loopCount != 0) {
            done = 1;
            c->loopCount--;
            next = in->unk04.i;
        } else {
            done = 1;
            next = step + 1;
        }
        break;
    case 21:
        done = 1;
        next = step + 1;
        c->loopCount = in->unk04.i;
        break;
    case 19:
        break;
    }
    c->stepTime++;
    if (c->cooldown > 0) {
        c->cooldown--;
    } else if (c->cooldown < 0) {
        c->cooldown++;
    }
    if (c->stepLeft > 0 && !done) {
        c->stepLeft--;
        if (c->stepLeft == 0) {
            if (!(in->flags & 0x8000) || nmeConditionsMet(o, in) == 0) {
                done = 1;
                next = step + 1;
                if (in->op == 0x10) {
                    nmeEndAttack(o);
                    next = c->step;
                }
            } else {
                o->ai.stepLeft = c->instr.duration;
            }
        }
    }
    if (done == 1) {
        if (c->inConditional == 1) {
            c->step = c->returnStep;
            c->program = c->normal;
            c->inConditional = 0;
            if (in->op != 0x12) {
                next = c->step;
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
 * D_8029F468.unk1F is 6 or its unk104 is set; opcode 10 is refused for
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
 *    position, unk78[0] and func_80160E00's first argument go through it
 *    ($s6); the kind, the AI members, unkDC and case 19's position through
 *    `o` ($s1).
 *  - &D_8029F978.unk34 and &gPlayerActor.unk34 are written out at every use.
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
s32 nmeConditionsMet(Nme *o, Instr *in) {
    Actor *a = &o->actor;
    Actor *near;
    f32 dBall;
    f32 dPlayer;
    f32 dNear;
    f32 hBall;
    f32 hPlayer;
    f32 hNear;
    f32 t;

    if (o->actor.unk20 == 0x12 && in->op == 0xF &&
        (D_8029F468.unk1F == 6 || D_8029F468.unk104 != 0)) {
        return 0;
    }
    if (in->op == 0xA && D_8029F468.unk04 == o && (in->flags & 0x80)) {
        return 0;
    }
    if (in->op == 0xA && gPlayer.ridden == &o->actor && (in->flags & 0x40)) {
        return 0;
    }
    if (in->op == 0xF && o->ai.cooldown > 0) {
        return 0;
    }
    dBall = vec3Dist(&D_8029F978.unk34, &a->unk34);
    dPlayer = vec3Dist(&gPlayerActor.unk34, &a->unk34);
    near = (dBall < dPlayer) ? &D_8029F978 : &gPlayerActor;
    dNear = MIN(dBall, dPlayer);
    hBall = vecXZDist(&D_8029F978.unk34, &a->unk34);
    hPlayer = vecXZDist(&gPlayerActor.unk34, &a->unk34);
    hNear = MIN(hBall, hPlayer);
    if (in->op == 9 && o->ai.bounds.size.x > 0.0f) {
        if ((in->flags & 0x40) && !boxContains(&o->ai.bounds, &gPlayerActor.unk34)) {
            return 0;
        }
        if ((in->flags & 0x80) && !boxContains(&o->ai.bounds, &D_8029F978.unk34)) {
            return 0;
        }
        if ((in->flags & 0x100) && !boxContains(&o->ai.bounds, &near->unk34)) {
            return 0;
        }
    }
    if (in->flags & 0x10000) {
        if (o->actor.unkDC->unk48[o->actor.unkDC->unk02].unk00 + o->actor.unkDC->unk0C * 2 <
            o->actor.unkDC->unk4C) {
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
        if (D_8029F468.unk04 == NULL && D_8029F468.unk00 == 0 && in->condMin <= dBall && dBall < in->condMax) {
            return 1;
        }
        break;
    case 1:
        if (D_8029F468.unk04 == NULL && D_8029F468.unk00 == 0 && in->condMin <= hBall && hBall < in->condMax) {
            return 1;
        }
        break;
    case 4:
        if ((near == &gPlayerActor && gPlayer.ridden != &o->actor && gPlayer.deathTimer == 0) ||
            (near == &D_8029F978 && D_8029F468.unk04 != o && D_8029F468.unk00 == 0)) {
            if (in->condMin <= dNear && dNear < in->condMax) {
                return 1;
            }
        }
        break;
    case 5:
        if ((near == &gPlayerActor && gPlayer.ridden != &o->actor && gPlayer.deathTimer == 0) ||
            (near == &D_8029F978 && D_8029F468.unk04 != o && D_8029F468.unk00 == 0)) {
            if (in->condMin <= hNear && hNear < in->condMax) {
                return 1;
            }
        }
        break;
    case 6:
        if (func_80160E00(a, &D_8029F978, in->condMin) == 1) {
            return 1;
        }
        break;
    case 7:
        if (func_80160E00(a, &gPlayerActor, in->condMin) == 1) {
            return 1;
        }
        break;
    case 20:
        return 1;
    case 8:
        if (func_80160E00(a, near, in->condMin) == 1) {
            return 0;
        }
    case 9:
        t = gModeFrames % (s32)in->condMin;
        if (t < 0.01) {
            return 1;
        }
        break;
    case 10:
        if (a->unk78.x > in->condMin && a->unk78.x < in->condMax) {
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
        return &o->actor == D_8029F978.unk2C;
    case 14:
        return &o->actor != D_8029F978.unk2C;
    case 15:
        return &o->actor == gPlayerActor.unk2C;
    case 16:
        return &o->actor != gPlayerActor.unk2C;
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
        if (!boxContains(&o->ai.bounds, &o->actor.unk34)) {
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
 *    nmeFacePlayer (assembly, code_80191120) tests $a1 & 0x40 in its first
 *    instruction.  func_80194CC8 (C, same file) takes the enemy alone.
 *  - the tail is nmeSetStep(o, i, 1), open-coded. */
s32 nmeCheckConditionals(Nme *o) {
    NmeAi *c = &o->ai;
    s16 i;
    s32 r;

    for (i = 0; i < c->numConditional; i++) {
        if (c->program[c->step] != c->conditional[i]) {
            r = nmeConditionsMet(o, c->conditional[i]);
            if (r == 1) {
                if (c->conditional[i]->flags & 0x800) {
                    switch (c->conditional[i]->op) {
                    case 5:
                        func_80194CC8(o);
                        break;
                    case 6:
                        func_80194CC8(o);
                        break;
                    case 8:
                        nmeFacePlayer(o, c->conditional[i]->flags);
                        break;
                    }
                } else {
                    if (c->inConditional == 0) {
                        c->returnStep = c->step;
                    }
                    c->inConditional = r;
                    c->program = c->conditional;
                    c->step = i;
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
            if (o->actor.unkDC->unk04 != 0) {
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
            switch (o->actor.unk20) {
        case 31:
            nmeUpdateHubChicken(o);
            break;
        case 53:
            nmeUpdateBat(o);
            break;
        case 42:
            nmeUpdateEvilGlove(o);
            break;
        case 15:
            nmeUpdateReggie(o);
            break;
        case 40:
            nmeUpdateSpank(o);
            break;
        case 41:
            nmeUpdateBabySpk(o);
            break;
        case 34:
            nmeUpdateWilly(o);
            break;
        case 35:
            nmeUpdateJoff(o);
            break;
        case 36:
            nmeUpdateCancer(o);
            break;
        case 37:
            nmeUpdateKirk(o);
            break;
        case 38:
            nmeUpdateRobot(o);
            break;
        case 39:
            nmeUpdateEvilRobot(o);
            break;
        case 19:
            nmeUpdateFumble(o);
            break;
        case 23:
            nmeUpdateTracey(o);
            break;
        case 33:
            nmeUpdateKloset(o);
            break;
        case 7:
            nmeUpdateBovva(o);
            break;
        case 54:
            nmeUpdateFrog(o);
            break;
        case 30:
            nmeUpdateChuck(o);
            break;
        case 21:
            nmeUpdateRaptor(o);
            break;
        case 25:
            nmeUpdateOpec(o);
            break;
        case 27:
            nmeUpdateSucker(o);
            break;
        case 26:
            nmeUpdateCymon(o);
            break;
        case 24:
            nmeUpdateYoofow(o);
            break;
        case 12:
            nmeUpdateLionfish(&o->actor);
            break;
        case 18:
            nmeUpdateRobes(o);
            break;
        case 11:
            nmeUpdateGeneralw(o);
            break;
        case 28:
            nmeUpdateBugle(o);
            break;
        case 29:
            nmeUpdateDennis(o);
            break;
        case 14:
            nmeUpdateKeg(o);
            break;
        case 16:
            nmeUpdateSwish(o);
            break;
        case 22:
            nmeUpdateCrumpet(o);
            break;
        case 8:
            nmeUpdateCannon(o);
            break;
        case 9:
            nmeUpdateSamtex(o);
            break;
        case 17:
            nmeUpdateThrice(o);
            break;
        case 45:
            nmeUpdateMalcom(o);
            break;
        case 50:
            nmeUpdateChopstik(o);
            break;
        case 13:
            nmeUpdateChester(&o->actor);
            break;
        case 20:
            nmeUpdateMike(o);
            break;
        case 10:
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
void nmeUpdateMallet(Nme *o) {
    if (o->ai.instr.op == 1 && o->ai.stepTime == 8) {
        func_801785E0(&o->sfx[0], 6, 0x3C, &o->actor.unk34, 0x80);
    }
    if (o->ai.instr.op != 1 && o->sfx[0].handle != 0) {
        func_80178704(&o->sfx[0]);
    }
    if (nmeAnimPassed(88.0f, &o->actor)) {
        func_80178134(7, &o->actor.unk34, 0x64, 0x64);
    }
}


/* While the enemy's animation is clip 0 and its step timer has passed 25:
 * every tenth frame, a sound and a particle whose upward speed grows with the
 * time over.  The frame count is converted int -> f32 -> f64 for the divide
 * (cvt.s.w, cvt.d.s) and the quotient is narrowed again before the add
 * (add.s), which is the two casts. */
void nmeUpdateYoofow(Nme *o) {
    Bullet *p;

    if (o->actor.unkDC->unk02 == 0 && o->ai.stepTime >= 0x1A && gModeFrames % 10 == 0) {
        func_80178134(0x54, &o->actor.unk34, 0x3C, 0x80);
        p = bulletFire(&o->actor, 8, 0);
        p->act.unk58.y += (f32)((f32)(o->ai.stepTime - 0x19) / 2.5);
    }
}


/* A walking enemy, driven by its animation.  Clip 15 (once its unk08 is
 * clear) and clip 6 steer it, the second at twice the turn rate; clip 10
 * halves the horizontal velocity; clip 5 copies unk78[1] to unk84.y.  Touching
 * ground raises dust, a tremor (func_801B9974) and a thud.  Footsteps: clip 15
 * at frames 42 and 60, clip 5 at 25 and 35.
 *
 * `a` is a variable of its own: the ROM copies $s1 to $s0 at the top of the
 * function for the one statement that goes through it (0x7C($s0), 0x88($s0));
 * through `o` those are 0x7C($s1) and the copy is a nop (128/131).  $s0 is
 * free again after that statement and cse puts &o->actor.unk34 in it for the
 * three calls of the landing block. */
void nmeUpdateMike(Nme *o) {
    Actor *a = &o->actor;

    if (o->actor.unkDC->unk02 == 0xF && o->actor.unkDC->unk08 == 0) {
        func_8016049C(&o->actor, o->actor.unkD0->unk04, o->actor.unkD0->unk0C);
    }
    if (o->actor.unkDC->unk02 == 6) {
        func_8016049C(&o->actor, o->actor.unkD0->unk04 * 2, o->actor.unkD0->unk0C);
    }
    if (o->actor.unkDC->unk02 == 0xA) {
        o->actor.unk58.x *= 0.5;
        o->actor.unk58.z *= 0.5;
    } else if (o->actor.unkDC->unk02 == 5) {
        a->unk84.y = a->unk78.y;
    }
    if (o->actor.unkD8->unk188 == 1 && o->actor.unkD8->unk189 == 0) {
        func_801B70F8(&o->actor.unk34, 3, 0.0f, 2.0f);
        func_801B9974(&o->actor.unk34, 6, 2000.0f, 500.0f, 1, 2);
        func_80178134(0x36, &o->actor.unk34, 0x64, 0x80);
    }
    if (o->actor.unkDC->unk02 == 0xF) {
        if (func_80133E24(&o->actor, 42.0f)) {
            func_80178134(0x34, &o->actor.unk34, 0x64, 0x80);
        }
        if (func_80133E24(&o->actor, 60.0f)) {
            func_80178134(0x35, &o->actor.unk34, 0x64, 0x80);
        }
    }
    if (o->actor.unkDC->unk02 == 5) {
        if (func_80133E24(&o->actor, 25.0f)) {
            func_80178134(0x34, &o->actor.unk34, 0x32, 0x80);
        }
        if (func_80133E24(&o->actor, 35.0f)) {
            func_80178134(0x35, &o->actor.unk34, 0x32, 0x80);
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
void nmeUpdateChester(Actor *a) {
    Nme *o = (Nme *)a;

    a->unk28 &= 0x1FFFF;
    if (a->unkD8->unk188 == 0) {
        a->unk28 |= 0x60000;
    }
    if (a->unkDC->unk02 == 0xC) {
        a->unk28 |= 0x60000;
    } else if (a->unkDC->unk02 == 6 && o->ai.stepTime == 2) {
        func_80178134(0x4D, &o->actor.unk34, 0x64, 0x3C);
    } else if (a->unkDC->unk02 == 0xF) {
        if (nmeAnimPassed(127.0f, &o->actor) || nmeAnimPassed(133.0f, &o->actor) ||
            nmeAnimPassed(139.0f, &o->actor) || nmeAnimPassed(145.0f, &o->actor) ||
            nmeAnimPassed(151.0f, &o->actor) || nmeAnimPassed(157.0f, &o->actor)) {
            func_80178134(0x4C, &o->actor.unk34, 0x32, 0x80);
        }
    }
    if (o->ai.instr.op == 0x17) {
        if (o->ai.stepTime == 2) {
            func_80178134(0x76, &o->actor.unk34, 0x32, 0x80);
        }
        a->unk84.x += 0.08;
    }
    if (a->unkD8->unk188 != 0) {
        a->unk84.x = 0.0f;
        if (a->unkD8->unk189 == 0) {
            if (o->actor.unkDC->unk02 == 8) {
                func_80178134(0x4B, &o->actor.unk34, 0x64, 0x80);
            }
            func_801B70F8(&a->unk34, 3, 0.0f, 2.0f);
            a->unk78.x -= 1.0f;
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
 * does not unroll.  func_801B70F8's third parameter is an f32: the 0.0f that
 * goes into vel.z and into nmeSpawnRing lives in $f20, and the ROM passes
 * that register (mfc1 $a2,$f20) where an integer 0 would be $zero. */
void nmeUpdateThrice(Nme *o) {
    NmeAi *c = &o->ai;
    s32 fire = 0;
    Vec3f pos;
    Vec3f vel;

    if (o->ai.instr.op == 4 && (o->ai.stepTime == 0x12 || o->ai.stepTime == 0x1B)) {
        func_80178134(0x33, &o->actor.unk34, 0x64, 0x80);
    }
    if (c->instr.op == 7 && c->instr.unk04.i == 0 && c->stepTime == 0x36) {
        fire = 1;
    }
    if (c->instr.op == 7 && c->instr.unk04.i == 1 && c->stepTime == 9) {
        fire = 1;
    }
    if (fire) {
        pos = o->actor.unkD8->unk058[1].unk00;
        pos.y -= o->actor.unkD8->unk058[1].unk18 - 2.0f;
        func_801B70F8(&pos, 6, 0.0f, 0.5f);
        vel.x = 5.0f;
        vel.y = randInt(5) + 10;
        vel.z = 0.0f;
        vec3RotateY(&vel, &vel, randInt(6));
        func_801B66D4(2, &pos, &vel, 0, 0);
        vel.x = 5.0f;
        vel.y = randInt(5) + 10;
        vel.z = 0.0f;
        vec3RotateY(&vel, &vel, randInt(6));
        func_801B66D4(2, &pos, &vel, 0, 0);
        func_801B9974(&o->actor.unk34, 6, 800.0f, 600.0f, 1, 0xA);
        func_80178134(0x32, &o->actor.unk34, 0x64, 0x80);
        nmeSpawnRing(&pos, 0xA, 0.0f, 0.2f);
    }
}


/* Per-frame sounds and steering for one enemy kind.  One-shots as animation
 * clips 5 and 10 pass frames 157 and 191; a positional loop in unk2C8[0]
 * started with clip 11, and afterwards kept running only while the collision
 * record's unk188 is set.  Under opcode 7 with operand unk04 == 1 the enemy is
 * steered (func_8016049C) and its animation's unk0C follows its speed (0.3 of
 * the velocity's length); after 200 frames of that step nmeKill is
 * called. */
void nmeUpdateKeg(Nme *o) {
    if (o->actor.unkDC->unk02 == 5 && nmeAnimPassed(157.0f, &o->actor)) {
        func_80178134(0x49, &o->actor.unk34, 0x64, 0x80);
    }
    if (o->actor.unkDC->unk02 == 0xA && nmeAnimPassed(191.0f, &o->actor)) {
        func_80178134(0x49, &o->actor.unk34, 0x64, 0x80);
    }
    if (o->actor.unkDC->unk02 == 0xB && o->sfx[0].handle == 0) {
        func_801785E0(&o->sfx[0], 0x4A, 0x64, &o->actor.unk34, 0x80);
    }
    if (o->sfx[0].unk04 != 0) {
        if (o->sfx[0].handle != 0) {
            if (o->actor.unkD8->unk188 == 0) {
                func_80178704(&o->sfx[0]);
            }
        } else if (o->actor.unkD8->unk188 != 0) {
            func_801785E0(&o->sfx[0], 0x4A, 0x64, &o->actor.unk34, 0x80);
        }
    }
    if (o->ai.instr.op == 7 && o->ai.instr.unk04.i == 1) {
        func_8016049C(&o->actor, 0.85f, o->actor.unkD0->unk08);
        o->actor.unkDC->unk0C = sqrtf(o->actor.unk58.x * o->actor.unk58.x +
                                      o->actor.unk58.y * o->actor.unk58.y +
                                      o->actor.unk58.z * o->actor.unk58.z) * 0.3;
        if (o->ai.stepTime >= 0xC9) {
            nmeKill(o);
        }
    }
}


/* Landing.  When the enemy's collision record says it touched ground this
 * frame (unk188 == 1, unk189 == 0): a thud and dust if it was falling faster
 * than 5 units a frame, then a bounce off the ground along its own normalised
 * velocity, scaled by a tenth of the vertical speed.  Either way the 0x01000000
 * flag follows whether the player is standing on it (gPlayerActor.unk2C).
 *
 * The -5.0f of both tests is one load into $f20, kept across the calls. */
void nmeUpdateDennis(Nme *o) {
    Vec3f dir;
    f64 d;

    if (o->actor.unkD8->unk188 == 1 && o->actor.unkD8->unk189 == 0) {
        if (o->actor.unk64.y < -5.0f) {
            func_80178134(0x14, &o->actor.unk34, 0x64, 0x80);
        }
        func_80133998(&o->actor, 5, 1, 0, 0.0f);
        if (o->actor.unk64.y < -5.0f) {
            func_801B70F8(&o->actor.unk34, 4, 0.0f, 2.0f);
        }
        dir = o->actor.unk58;
        vec3Normalize(&dir);
        d = o->actor.unk58.y * 0.1;
        func_801B10B8(&o->actor, &dir, (d > 0.0) ? d : -d, o->actor.unkD0->unk30);
    }
    if (gPlayerActor.unk2C == &o->actor) {
        o->actor.unk28 |= 0x01000000;
    } else {
        o->actor.unk28 &= ~0x01000000;
    }
}


/* A hovering enemy that the ball (D_8029F978) can ride.  A voice at random
 * about once in four of every 64th frame; while the ball sits on it and
 * D_8029F468.unk1F is 1, it sinks by a third of D_801ED680 a frame.
 *
 * With a reaction latched (ai.unk174): steps 2 and 3 run a positional loop and
 * halve the ball's horizontal speed, the other steps fade the loop out; steps
 * 1 to 3 aim it at the ball (yaw, and pitch less 0.3) and turn it there, and
 * under opcode 7 also brake it to 0.6 and push the ball along the line between
 * them, harder as the step goes on (up to 3); step 4 levels it out again,
 * from frame 5, by turning towards its own heading about the vertical.
 * Otherwise the loop fades out, the spin axis (unkAC) wanders by a random
 * twentieth and is renormalised, and a ball resting on it slower than 0.3 is
 * carried round (func_801B2B58).
 *
 * The ball's members are spelled off D_8029F978, the Actor other files
 * declare: the ROM forms &D_8029F978 itself from them (addiu $a0,$s2,-0x34
 * off &unk34 at 0x80199D94, addiu $a0,$s2,-0x2C off &unk2C at 0x80199FF0).
 * The clamp is MIN(3.0f, t), in that operand order (c.lt.s $f6,$f4). */
void nmeUpdateBugle(Nme *o) {
    Vec3f d;
    Quat q;
    Quat axis;
    f32 t;

    if ((gModeFrames & 0x3F) == 0x3F && randInt(0x14) < 5) {
        func_80178134(0x19, &o->actor.unk34, 0x64, 0x80);
    }
    if (D_8029F978.unk2C == &o->actor && D_8029F468.unk1F == 1) {
        o->actor.unk58.y -= D_801ED680 / 3.0f;
    }
    if (o->ai.attackTime != 0) {
        if (o->ai.step >= 2 && o->ai.step <= 3) {
            if (o->sfx[0].handle == 0) {
                func_801785E0(&o->sfx[0], 0x1A, 0x64, &o->actor.unk34, 0x80);
            }
            D_8029F978.unk58.x *= 0.5;
            D_8029F978.unk58.z *= 0.5;
        } else if (o->sfx[0].handle != 0) {
            o->sfx[0].unk04 -= 5;
            if (o->sfx[0].unk04 <= 0) {
                func_80178704(&o->sfx[0]);
            }
        }
        if (o->ai.step >= 1 && o->ai.step <= 3) {
            d.x = D_8029F978.unk34.x - o->actor.unk34.x;
            d.y = D_8029F978.unk34.y - o->actor.unk34.y;
            d.z = D_8029F978.unk34.z - o->actor.unk34.z;
            o->actor.unk78.y = angleWrap(atan2Table(d.x, d.z));
            o->actor.unk78.x =
                angleWrap(-atan2Table(d.y, sqrtf(d.x * d.x + d.z * d.z)) - 0.3);
            o->actor.unk78.z = 0.0f;
            func_8015C350(&q, &o->actor.unk78.x);
            if (o->ai.instr.op == 7) {
                o->actor.unk58.x *= 0.6;
                o->actor.unk58.y *= 0.6;
                o->actor.unk58.z *= 0.6;
                vec3Normalize(&d);
                t = (f32)o->ai.stepTime * 2.0 / 19.0 + 1.0;
                t = MIN(3.0f, t);
                func_801B10B8(&D_8029F978, &d, -t, 1.0f - t / 6.0f);
                quatTurnToward(&o->actor.unk9C, &q, 0.3f, &o->actor.unk9C);
            } else {
                quatTurnToward(&o->actor.unk9C, &q, 0.1f, &o->actor.unk9C);
            }
            o->actor.unkAC.w = 0.0f;
        } else if (o->ai.step == 4) {
            o->actor.unkAC.w = 0.0f;
            if (o->ai.stepTime >= 5) {
                d.x = 0.0f;
                d.y = 0.0f;
                d.z = 1.0f;
                vec3RotateQuat(&d, &d, &o->actor.unk9C);
                axis.xyz.x = 0.0f;
                axis.xyz.y = 1.0f;
                axis.xyz.z = 0.0f;
                axis.w = atan2Table(d.x, d.z);
                axisAngleToQuat(&q, &axis);
                quatTurnToward(&o->actor.unk9C, &q, 0.5f, &o->actor.unk9C);
            }
        }
    } else {
        if (o->sfx[0].handle != 0) {
            o->sfx[0].unk04 -= 5;
            if (o->sfx[0].unk04 <= 0) {
                func_80178704(&o->sfx[0]);
            }
        }
        d.x = randInt(0x15) - 10;
        d.y = randInt(0x15) - 10;
        d.z = randInt(0x15) - 10;
        vec3Normalize(&d);
        d.x *= 0.05;
        d.y *= 0.05;
        d.z *= 0.05;
        o->actor.unkAC.xyz.x += d.x;
        o->actor.unkAC.xyz.y += d.y;
        o->actor.unkAC.xyz.z += d.z;
        vec3Normalize(&o->actor.unkAC.xyz);
        o->actor.unkAC.w = 0.035f;
        if (D_8029F978.unk2C == &o->actor) {
            if (sqrtf(D_8029F978.unk58.x * D_8029F978.unk58.x +
                      D_8029F978.unk58.z * D_8029F978.unk58.z) < 0.3) {
                d.x = 0.0f;
                d.y = o->actor.unk30;
                d.z = 0.0f;
                vec3RotateAxisAngle(&d, &d, &o->actor.unkAC);
                func_801B2B58(&D_8029F978, d.x, d.z);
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
 * src/code_80180A80.c declares it; src/code_8011C7F0.c reaches the same three
 * words as members 0xC..0x14 of the object at 0x802978E8, and nothing here
 * tells the two apart (three symbolic stores either way). */
void nmeUpdateGeneralw(Nme *o) {
    NmeAi *c = &o->ai;
    Vec3f pos;
    Vec3f vel;

    o->actor.unkD8->unk058[1].flags |= 8;
    if (o->actor.unkDC->unk02 == 0xF && gModeFrames % 3 == 0) {
        func_80178134(randInt(2) == 0 ? 9 : 8, &o->actor.unk34, 0x46, 0x80);
    }
    if (c->instr.op == 7 && c->instr.unk04.i == 0) {
        if (o->actor.unkDC->unk4C > 10.0f && o->actor.unkDC->unk4C < 30.0f) {
            D_802978E8.unk0C.x = D_802978E8.unk0C.y = D_802978E8.unk0C.z = 30.0f;
            o->actor.unkD8->unk058[1].flags &= ~8;
        }
        if (nmeAnimPassed(46.0f, &o->actor)) {
            func_80178134(0x7B, &o->actor.unk34, 0x64, 0x80);
        }
        if (o->actor.unkDC->unk4C >= 24.0f && o->actor.unkDC->unk4C < o->actor.unkDC->unk0C + 24.0f) {
            func_80178134(0xB, &o->actor.unk34, 0x64, 0x80);
            pos = o->actor.unkD8->unk058[1].unk00;
            pos.y -= o->actor.unkD8->unk058[1].unk18;
            func_801B70F8(&pos, 4, 2.0f, 2.0f);
            vel.x = 5.0f;
            vel.y = randInt(5) + 10;
            vel.z = 0.0f;
            vec3RotateY(&vel, &vel, randInt(6));
            func_801B66D4(2, &pos, &vel, 0, 0);
            vel.x = 5.0f;
            vel.y = randInt(5) + 10;
            vel.z = 0.0f;
            vec3RotateY(&vel, &vel, randInt(6));
            func_801B66D4(2, &pos, &vel, 0, 0);
        }
    }
}


/* Opcode 0x17, a timed hop, driven by the step timer.  Frame 1: velocity cut
 * to 0.3.  Frame 9: vertical speed from the instruction (unk08).  From frame
 * 9 on, flag 0x200000 is clear until frame 14 and set after; until frame 18
 * the enemy is lifted by a third of D_801ED680 a frame and steered
 * (func_8016049C) by the instruction's unk0C; on frame 35 an animation is
 * started; before 35 it brakes on the ground plane, from 35 on it sinks by 4
 * a frame.
 *
 * What the ROM decided about the spelling:
 *  - The parameter is not the variable the body uses.  It stays in $a0, is
 *    read twice (o + 0xE4 is formed from $a0, ahead of the copy to $s0) and
 *    is still there, never reloaded, as func_8016049C's first argument, while
 *    everything else goes through the copy in $s0.  func_8016049C takes an
 *    Actor *, so the parameter is the Actor and `o` the enemy it opens.
 *    With one variable the call reloads $a0 from $s0 (104/109 LCS).
 *  - `c` is assigned before `o` (addiu $s1,$a0,0xE4 precedes addu $s0,$a0).
 *  - `in` is a variable of its own: a copy of $s1 is made into $a1 at the top
 *    of the function and the one read through it is 0xC($a1).  Without it the
 *    read is 0xC($s1) and the copy is gone (105/109 LCS).
 *  - The timer is read through `o` in the first half (0x25C($s0)) and
 *    through `c` in the second (0x178($s1)). */
void nmeUpdateLionfish(Actor *a) {
    NmeAi *c = &((Nme *)a)->ai;
    Nme *o = (Nme *)a;
    Instr *in = &c->instr;

    if (o->ai.instr.op == 0x17) {
        if (o->ai.stepTime == 1) {
            o->actor.unk58.x *= 0.3;
            o->actor.unk58.y *= 0.3;
            o->actor.unk58.z *= 0.3;
        }
        if (o->ai.stepTime == 9) {
            o->actor.unk58.y = o->ai.instr.unk04.v.y;
        }
        if (o->ai.stepTime >= 9) {
            if (o->ai.stepTime < 0xE) {
                o->actor.unk28 &= ~0x200000;
            } else {
                o->actor.unk28 |= 0x200000;
            }
            if (c->stepTime < 0x12) {
                o->actor.unk58.y += D_801ED680 / 3.0f;
                func_8016049C(a, in->unk04.v.z, 20.0f);
            } else {
                if (c->stepTime == 0x23) {
                    func_80133998(&o->actor, 8, 0, 0, 0.0f);
                }
                if (c->stepTime < 0x23) {
                    o->actor.unk58.x *= 0.2;
                    o->actor.unk58.z *= 0.2;
                    o->actor.unk58.y = 0.0f;
                }
                if (c->stepTime >= 0x23) {
                    o->actor.unk58.y -= 4.0f;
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
    if (o->actor.unkDC->unk02 == 5 && nmeAnimPassed(35.0f, &o->actor)) {
        func_80178134(0xDA, &o->actor.unk34, 0x32, 0x76);
    }
    if (o->actor.unkD8->unk188 != 0) {
        o->actor.unk58.x *= 0.5;
        o->actor.unk58.z *= 0.5;
    }
    if (o->actor.unkDC->unk04 != 0) {
        switch (o->actor.unkDC->unk02) {
        case 5:
            if (o->ai.unk188 != 0) {
                o->ai.unk188--;
                func_80133998(&o->actor, 5, 0, 0, 0.0f);
            } else {
                func_80133998(&o->actor, 0xA, 0, 0, 0.0f);
            }
            break;
        case 10:
            func_80133998(&o->actor, 7, 0, 0, 0.0f);
            o->actor.unk58.y = 8.0f;
            func_80178134(0x68, &o->actor.unk34, 0x32, 0x6E);
            func_8016049C(&o->actor, 4.0f, 50.0f);
            break;
        case 7:
            if (o->actor.unkD8->unk188 != 0) {
                func_80133998(&o->actor, 8, 0, 0, 0.0f);
                func_80133998(&o->actor, 5, 0, 1, 0.0f);
                o->ai.unk188 = 3;
                o->actor.unk84.y = angleWrap(o->actor.unk84.y + 1.2);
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
void nmeUpdateWilly(Nme *o) {
    Vec3f pos;

    switch (o->actor.unkDC->unk02) {
    case 15:
        if (nmeAnimPassed(1.0f, &o->actor)) {
            func_80178134(0x2E, &o->actor.unk34, 0xA, 0x80);
        } else if (nmeAnimPassed(14.0f, &o->actor)) {
            func_80178134(0x2F, &o->actor.unk34, 0xA, 0x80);
        }
        break;
    case 9:
        if (nmeAnimPassed(28.0f, &o->actor) || nmeAnimPassed(36.0f, &o->actor)) {
            func_80178134(0x2E, &o->actor.unk34, 0xA, 0x80);
        } else if (nmeAnimPassed(32.0f, &o->actor) || nmeAnimPassed(40.0f, &o->actor)) {
            func_80178134(0x2F, &o->actor.unk34, 0xA, 0x80);
        }
        break;
    case 5:
        if (nmeAnimPassed(84.0f, &o->actor)) {
            func_80178134(0x2C, &o->actor.unk34, 0xFF, 0x80);
        }
        break;
    case 12:
        if (nmeAnimPassed(56.0f, &o->actor)) {
            func_80178134(0x2D, &o->actor.unk34, 0x64, 0x80);
        }
        break;
    }
    if (o->actor.unkDC->unk02 == 9) {
        o->actor.unkD0->unk08 = 160.0f;
        o->actor.unkD0->unk0C = 8.0f;
    } else {
        o->actor.unkD0->unk0C = 2.0f;
        o->actor.unkD0->unk08 = 40.0f;
    }
    if (o->actor.unkDC->unk02 == 0xC) {
        if (o->actor.unkDC->unk4C > 48.0f) {
            pos.x = o->actor.unk34.x + randInt(5) - 2.0f;
            pos.y = o->actor.unk34.y - o->actor.unk30 + 3.0f;
            pos.z = o->actor.unk34.z + randInt(5) - 2.0f;
            func_801B66D4(0, &pos, &D_801ED3C4, 0, 0);
        }
        o->actor.unk70 = 0.96f;
    } else {
        o->actor.unk70 = o->actor.unkD0->unk18;
    }
    if (o->actor.unkDC->unk02 == 5 && o->actor.unkDC->unk4C > 83.0f && o->actor.unkDC->unk4C < 90.0f &&
        D_802AA708.unk00 == 0) {
        func_801B9974(&gPlayerActor.unk34, 0x32, 700.0f, 350.0f, 1, 2);
    }
}
