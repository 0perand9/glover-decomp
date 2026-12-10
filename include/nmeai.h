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
    NME_OP_ANIM_DUST,        /*  4: nmeAnimDust */
    NME_OP_ACTION,           /*  5: nmeTypeAction, until the animation ends */
    NME_OP_ACTION_NOWAIT,    /*  6: nmeTypeAction, one frame */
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

/* Instr.cond: when an instruction may run, nmeConditionsMet's switch (cases
 * in the ROM's order there). Distances are within [condMin, condMax); "the
 * nearer" is the nearer of Glover and the ball (docs/enemies.md). */
enum NmeCond {
    NME_COND_BALL_NEAR,         /*  0: the ball free (no holder, not lost), at a 3D distance in range */
    NME_COND_BALL_NEAR_XZ,      /*  1: the same on the ground plane */
    NME_COND_GLOVER_NEAR,       /*  2: Glover not riding, not dying, in range */
    NME_COND_GLOVER_NEAR_XZ,    /*  3 */
    NME_COND_NEARER_NEAR,       /*  4: the nearer of the two, not held by this enemy, in range */
    NME_COND_NEARER_NEAR_XZ,    /*  5 */
    NME_COND_FACES_BALL,        /*  6: actorFacesActor within condMin */
    NME_COND_FACES_GLOVER,      /*  7 */
    NME_COND_NOT_FACING_EVERY,  /*  8: not facing the nearer, then as 9 (falls into it) */
    NME_COND_EVERY,             /*  9: every condMin frames (gModeFrames) */
    NME_COND_PITCH_EVERY,       /* 10: rot.x within (condMin, condMax), every unk04 frames */
    NME_COND_PLAYER_HAS_BALL,   /* 11: playerHoldsBall */
    NME_COND_PLAYER_NO_BALL,    /* 12 */
    NME_COND_HOLDS_BALL,        /* 13: this enemy is gBall.owner */
    NME_COND_NOT_HOLDS_BALL,    /* 14 */
    NME_COND_HOLDS_GLOVER,      /* 15: this enemy is gPlayerActor.owner */
    NME_COND_NOT_HOLDS_GLOVER,  /* 16 */
    NME_COND_BALL_AT_ZERO,      /* 17: the ball's distance is 0 */
    NME_COND_GLOVER_AT_ZERO,    /* 18 */
    NME_COND_OUT_OF_BOUNDS,     /* 19: outside NmeAi.bounds */
    NME_COND_ALWAYS,            /* 20 */
    NME_COND_NEVER,             /* 21 */
    NME_COND_CHANCE             /* 22: randInt(1000) <= condMin */
};

/* Instr.flags: the bits whose readers show what they do (docs/enemies.md
 * "AI programs"); the others stay numbers. */
#define INSTR_FLAG_AT_GLOVER   0x00000040 /* "the player" of the handlers is Glover (nmeGrab, nmeFollowPlayer,
                                           * nmeFacePlayer, nmeConditionsMet's refusals) */
#define INSTR_FLAG_AT_BALL     0x00000080 /* ... the ball */
#define INSTR_FLAG_AT_NEARER   0x00000100 /* ... the nearer of the two */
#define INSTR_FLAG_IN_PLACE    0x00000800 /* a conditional runs its action once without switching program
                                           * (nmeCheckConditionals) */
#define INSTR_FLAG_REPEAT      0x00008000 /* the step repeats while its condition holds (nmeExecInstruction) */
#define INSTR_FLAG_FACE_GLOVER 0x00100000 /* turned to face Glover before the opcode */
#define INSTR_FLAG_FACE_BALL   0x00200000 /* ... the ball */
#define INSTR_FLAG_FACE_NEARER 0x00400000 /* ... the nearer of the two */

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

/* One instruction of an enemy's program, 0x48 bytes ("Instruct"), read from
 * the level stream by NMEInitInstruction. +0x04 is the operand: a vector for
 * the moving opcodes, an integer for others, a Box for NME_OP_WANDER; +0x1C a
 * second operand, a float for nmeMoveTo/nmeMoveToXZ and an integer for
 * opcodes 7, 10, 16 and 23 (notes/matching/nmeai.md has the evidence). */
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

/* An enemy's AI state, Nme.ai at +0xE4 of the record: the current
 * instruction (a copy), the three programs (normal, conditional, attack: tables
 * of allocated instructions and their counts), the running program and step,
 * the timers, flags and targets. Each member's offset in the whole record is
 * in brackets, as the ROM shows it (notes/matching/nmeai.md has the
 * evidence). */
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
