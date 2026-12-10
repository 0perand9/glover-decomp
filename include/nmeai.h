#ifndef NMEAI_H
#define NMEAI_H

/*
 * src/game/nmeai.c (enemies): NMEInitInstruction, nmeRunAi,
 * nmeExecInstruction: the AI programs ("Instruct")
 */

#include "types.h"
#include "maths.h"

/* ---- the enemy record ------------------------------------------------------ */

/* Instr.op: the opcodes nmeExecInstruction (nmeai.c) runs, with the handler
 * where there is one. 4, 5 and 6 are named for what the handlers visibly do
 * (an animation with dust; the type's own action, opec firing bullet 3). */
enum NmeOp {
    NME_OP_MOVE_TO,          /*  0: nmeMoveTo, to the operand point */
    NME_OP_MOVE_TO_XZ,       /*  1: nmeMoveToXZ, on the ground */
    NME_OP_TURN_TOWARD,      /*  2: nmeTurnToward */
    NME_OP_WANDER,           /*  3: nmeWander, random points in a box */
    NME_OP_ANIM_DUST,        /*  4: func_80193988 */
    NME_OP_ACTION,           /*  5: func_80194CC8, until the animation ends */
    NME_OP_ACTION_NOWAIT,    /*  6: func_80194CC8, one frame */
    NME_OP_PLAY_ANIM,        /*  7 */
    NME_OP_FACE_PLAYER,      /*  8: nmeFacePlayer */
    NME_OP_FOLLOW_PLAYER,    /*  9: nmeFollowPlayer */
    NME_OP_GRAB,             /* 10: nmeGrab, Glover or the ball */
    NME_OP_THROW,            /* 11: throws what it holds */
    NME_OP_FLEE_PLAYER,      /* 12: nmeFleePlayer */
    NME_OP_ORBIT,            /* 13: nmeOrbit */
    NME_OP_SET_COOLDOWN,     /* 14 */
    NME_OP_START_ATTACK,     /* 15: nmeStartAttack */
    NME_OP_END_ATTACK,       /* 16: waits for the animation, then nmeEndAttack */
    NME_OP_CHARGE,           /* 17: nmeCharge */
    NME_OP_GOTO,             /* 18 */
    NME_OP_NOP,              /* 19 */
    NME_OP_LOOP,             /* 20: back to the operand step loopCount times */
    NME_OP_SET_LOOP,         /* 21: sets loopCount */
    NME_OP_MOVE_DIR,         /* 22: along the operand direction */
    NME_OP_JUMP,             /* 23: nmeJump */
    NME_OP_KILL              /* 24: nmeKill */
};

/* NmeAi.flags, the enemy's state bits; gNmeTypes[type].aiFlags is what they
 * start as. Each is named for what its readers and writers do with it. */
#define NME_FLAG_KILLABLE       0x001   /* Glover's slam kills it (collide.c); set while it is down */
#define NME_FLAG_NO_BLOCK_CHECK 0x004   /* nmeCheckBlocked never stops it (stream op 0xBA sets it) */
#define NME_FLAG_HIT            0x008   /* hit this frame: nmeHit and collide.c set it, nmeUpdateAll clears it */
#define NME_FLAG_FROG           0x010   /* in frog form (nmeUpdateFrogged) */
#define NME_FLAG_NO_HIT         0x020   /* a slam does not call nmeHit (collide.c) */
#define NME_FLAG_HAS_GARIB      0x040   /* drops a garib when it dies (nmeKill; landload.c counts it) */
#define NME_FLAG_GARIB_DROPPED  0x080   /* ... and has dropped it */
#define NME_FLAG_HELD           0x100   /* not run: a cameo holds it (cameo.c sets and clears it) */
#define NME_FLAG_BALL_HITS      0x200   /* the moving ball touching it calls nmeHit (nmeUpdate) */
#define NME_FLAG_CAPTURED       0x400   /* drawn in by player.c and harmless to Glover (collide.c) */

/* NmeAi.effectTime[]: the three effects a bullet (Bullet.effect, bulletHit)
 * can put on an enemy, each a countdown nmeUpdate runs. */
enum NmeEffect {
    NME_EFFECT_STUN,    /* no AI, sparkles over it (nmeSpinParticles) */
    NME_EFFECT_SHRINK,  /* shrinks inside ribbons (nmeShrinkRibbons), dies at 0 */
    NME_EFFECT_FROG,    /* turned into NME_NMEFROG and back (nmeUpdateFrogged) */
    NME_EFFECT_COUNT
};

/* One instruction of an enemy's program, 0x48 bytes, allocated under the
 * name "Instruct" and filled from the level stream by NMEInitInstruction, which
 * is what gives the extents of the members (it reads +0x04 as 4 or 12 bytes
 * by opcode, +0x10 as 12, +0x1C, +0x28, +0x30 and +0x3C as 4 and +0x2C as
 * 2). An enemy's current one sits at +0xE4 of its record: nmeFollowPlayer and
 * its three siblings hold o + 0xE4 in a register (`addiu $s2,$s1,0xE4`) and
 * read +4/+8/+0xC, +0x1C and +0x28 off it.
 * nmeai.c interprets them and has the evidence for the two unions:
 *  - +0x04 is a vector for the opcodes that move (nmeExecInstruction hands its
 *    address to the Vec3f functions, e.g. vec3AddScaled at 0x80197AE0, and
 *    nmeUpdateLionfish reads +0x08 and +0x0C as floats), one integer for others
 *    (lw 0x4, tested, added to, taken modulo; lbu 0x7 for its low byte), and
 *    for one kind a whole Box, +0x04..+0x1B: nmePickWanderPoint (nme.c)
 *    copies those 24 bytes out as one aggregate and uses them as a base
 *    point and a per-axis random range;
 *  - +0x1C goes to nmeMoveTo and nmeMoveToXZ as their float argument
 *    (lw into $a2, and both callees open with mtc1 $a2) and is an integer in
 *    opcodes 7, 10, 16 and 23 (compared with an s16, andi 0x4000, lbu 0x1F).
 * Four files had it. Two of them had a `Vec3f unk10` behind a 12-byte union
 * at +4; it is unk04.box.size here (one use, NMEInitInstruction reading twelve
 * bytes of the stream into it: addiu 0x10 at 0x80197434). */
struct Instr {
    /* 0x00 */ s16 op;            /* the opcode. lh at 0x801977B0, 0x8019B0AC */
    /* 0x02 */ s16 duration;            /* its first operand. sh at 0x801973B4, lh at 0x80197BF4 */
    /* 0x04 */ union {
                   s32   i;          /* lw at 0x801982F0, 0x801939FC */
                   Vec3f v;
                   Box   box;
               } unk04;
    /* 0x1C */ union {
                   s32 i;            /* lw at 0x80193B60 */
                   f32 f;            /* lwc1 at 0x80193C74; lw into $a2 at 0x80197B24 */
               } unk1C;
    /* 0x20 */ u8  pad20[0x8];
    /* 0x28 */ u32 flags;            /* flag bits. CHOICE of sign (EXCEPTIONS.md): u32 in 80197360
                                      * and 8019A990, s32 in 80191120; only masked. lw at
                                      * 0x80197910, 0x8019317C */
    /* 0x2C */ s16 cond;            /* a condition (nmeConditionsMet's switch: lh at 0x801985A8) */
    /* 0x2E */ u8  pad2E[0x2];
    /* 0x30 */ f32 condMin;            /* 80197360: lwc1 at 0x801985EC */
    /* 0x34 */ u8  pad34[0x8];
    /* 0x3C */ f32 condMax;            /* 80197360: lwc1 at 0x80198600 */
    /* 0x40 */ u8  pad40[0x8];
}; /* 0x48 */

/* An enemy's own state: the 0x1E4 bytes behind the actor in each 0x300-byte
 * enemy record. That it is a struct of its own at +0xE4 is the ROM's, three
 * ways:
 *  - nmeUpdateOpec keeps o + 0xE4 in a register ($s2) and stores unk194
 *    through it (sh 0x194($s2)); nmeUpdateLionfish and nmeCheckConditionals read one
 *    member both ways (0x25C($s0) and 0x178($s1)); nmeCharge holds
 *    o + 0xE4 in $s3 and reads +0x178, +0x17C and +0x188 off it;
 *  - nmeUpdateBabySpk forms &gNmes[i].ai.normal as (gNmes + i*0x300)
 *    + 0x130 (addu / addiu at 0x801A23BC): fold leaves the two constants of
 *    a doubly nested member apart, where a direct member of the record
 *    gives (sym + 0x130) + i*0x300 (443/445);
 *  - the stream's NMEADDNORMAL / NMEADDCONDITIONAL / NMEADDATTACK handlers
 *    base everything on &record.ai (offsets 0x4C..0x16A off 0x802994CC), and
 *    freeLevel2 forms &gNmes[0].ai and reaches the three tables off
 *    it (0x8011D148..0x8011D150).
 * Those three words are in the ROM, and are where the three tables' names
 * come from. Each member's offset in the whole record is in brackets, since
 * that is what a `0x25C($s0)` in the ROM shows.
 *
 * `instr` is the current instruction, copied by value out of the running
 * program (nmeSetStep). Three programs follow as tables of pointers to
 * allocated instructions, with their fill counts as three adjacent s16;
 * `program` points at whichever table is running, `step` is the live step in
 * it, `stepTime` a per-step frame counter. Five files had a view (NmeAi in four,
 * NmeCfg in nmeai.c). */
struct NmeAi {
    /* 0x000 [0x0E4] */ Instr  instr;        /* addiu 0xE4 at 0x8019E258, 0x801941C0 */
    /* 0x048 [0x12C] */ s32    inConditional;        /* sw at 0x8019194C; lw at 0x801981B4 */
    /* 0x04C [0x130] */ Instr *normal[0x1E]; /* lw at 0x8019C300; addiu 0x130 at 0x8019193C */
    /* 0x0C4 [0x1A8] */ Instr *conditional[0xA]; /* addiu 0xC4 at 0x80197680; lw at 0x80198AA4 */
    /* 0x0EC [0x1D0] */ Instr *attack[0x1E]; /* addiu 0xEC at 0x80197724; addiu 0x1D0 at 0x80193278 */
    /* 0x164 [0x248] */ s16    cooldown;       /* sh at 0x8019AFD0, 0x80176564; lh at 0x8019647C */
    /* 0x166 [0x24A] */ s16    numNormal;    /* lh at 0x80198C30; sh at 0x8019173C */
    /* 0x168 [0x24C] */ s16    numConditional; /* lh at 0x80198A74; sh at 0x80191740 */
    /* 0x16A [0x24E] */ s16    numAttack;    /* lh at 0x8019771C, 0x80193224 */
    /* 0x16C [0x250] */ Instr **program;      /* the running program. sw at 0x8019E7B4, 0x80191944 */
    /* 0x170 [0x254] */ u8     step;       /* its live step. lbu at 0x8019BEE8, 0x8019326C */
    /* 0x171 [0x255] */ u8     returnStep;       /* lbu at 0x801982F4; sb at 0x80193274 */
    /* 0x172 [0x256] */ u8     pad172;
    /* 0x173 [0x257] */ u8     loopCount;       /* a loop count: opcode 21 sets it, opcode 20 counts it
                                              * down. lbu at 0x801980C8 */
    /* 0x174 [0x258] */ s32    attackTime;       /* lw at 0x8019AE98, 0x80193258 */
    /* 0x178 [0x25C] */ s32    stepTime;       /* per-step timer, cleared on advance. lw at 0x8019B09C */
    /* 0x17C [0x260] */ Vec3f  target;       /* assigned whole (sw x3 from 0x801918DC); lwc1 at
                                              * 0x8019C334 */
    /* 0x188 [0x26C] */ s32    unk188;       /* a countdown. sw at 0x8019B20C; lw at 0x8019B214 */
    /* 0x18C [0x270] */ f32    unk18C;       /* swc1 at 0x801A0D4C, 0x8019494C */
    /* 0x190 [0x274] */ f32    unk190;       /* 80191120: swc1 at 0x80194940 */
    /* 0x194 [0x278] */ s16    pause;       /* a pause: counts down; negative waits for the
                                              * animation. sh at 0x8019AFCC; lh at 0x80192F9C */
    /* 0x196 [0x27A] */ s16    stepLeft;       /* a mirror of the current instruction's operand.
                                              * sh at 0x8019785C, 0x8019E6DC */
    /* 0x198 [0x27C] */ s32    flags;       /* flag bits. CHOICE of sign: s32 in 80191120, 8019A990
                                              * and 80182090, u32 in 80165340; only masked.
                                              * lw at 0x8019B428, 0x80191820 */
    /* 0x19C [0x280] */ s16    unk19C;       /* 80191120: sh at 0x801918EC */
    /* 0x19E [0x282] */ s16    bobPeriod;       /* bobbing: the period (lh, then to float, into
                                              * sineWave: 0x8019C290), and */
    /* 0x1A0 [0x284] */ f32    bobAmp;       /* the amplitude. lwc1 at 0x8019C2B8 */
    /* 0x1A4 [0x288] */ u8     shotMode;       /* sb at 0x801A5B80, 0x80191A2C. Stored only, as is */
    /* 0x1A5 [0x289] */ u8     shotIndex;       /* this one (sb at 0x801A5828): the sign is the files' */
    /* 0x1A6 [0x28A] */ u8     pad1A6[0x2];
    /* 0x1A8 [0x28C] */ f32    unk1A8;       /* 80191120: swc1 at 0x80191A34 */
    /* 0x1AC [0x290] */ Box    bounds;       /* handed to the box tests (addiu 0x290 at 0x8019DC44,
                                              * 0x801942A8); 80182090 fills it from the stream as
                                              * six floats */
    /* 0x1C4 [0x2A8] */ f32    unk1C4;       /* 80191120: swc1 at 0x80191B2C */
    /* 0x1C8 [0x2AC] */ f32    unk1C8;       /* 80191120: swc1 at 0x80191B00 */
    /* 0x1CC [0x2B0] */ f32    heading;       /* lwc1 at 0x8019C4A8; swc1 at 0x801918F4 */
    /* 0x1D0 [0x2B4] */ s16    effectTime[3];    /* indexed with a variable in three files (80191120,
                                              * 8019A990, 8012C5E0), so no fixed displacement to cite */
    /* 0x1D6 [0x2BA] */ u8     pad1D6[0x2];
    /* 0x1D8 [0x2BC] */ Vec3f  home;       /* 80191120: swc1 at 0x801918B8 */
}; /* 0x1E4 */

void nmeAddNormal(void *stream);
void nmeAddConditional(void *stream);
void nmeAddAttack(void *stream);
/* Makes step i of the running program current; unless noSkip, it skips
 * forward past steps whose condition fails first. */
void nmeSetStep(Nme *o, s16 i, s32 noSkip);
void nmeExecInstruction(Nme *o);
void nmeEndAttack(Nme *o);
void nmeRunAi(Nme *o);
void nmeUpdateNmefrog(Nme *o);

#endif /* NMEAI_H */
