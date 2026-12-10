/*
 * nmetype.c -- vram 0x8019A990-0x801A6820, 36 functions, 48784 bytes.
 *
 * Object 7 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 43, ROM 0xB830..0xC0E0
 * (vram 0x8010A830..0x8010B0E0), and since the carve it is a .rodata
 * subsegment of this file (glover.yaml): every float, double, string and
 * jump table below is written as a literal or a switch and comes out of cc1
 * and the pooling in tools/fixup_asm.py in the ROM's order.  The cuts that
 * needed are at the end of linker_scripts/symbol_addrs.txt.  notes/TU_MAP.md's stamp oracle says a
 * file's literals begin at its "$Revision:" pair + 0x24, and
 * 0x8010A854 is referenced by nmeUpdateSwish -- the first
 * rodata-referencing function of this text range.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.
 *
 * LOWER SEAM 0x8019A990.  FILL -- 8 bytes of 0000C800 00000000 at 0x8019A988; see nmeai.c.
  check_boundaries.py sees only the second of the two words and reports
  "PAD, 1 zero word", which on its own would be a bet, not a proof. The
  proof is the first word: cc1's nop is always 0x00000000 and it has no
  reason to shift $zero into $t9.
 *
 * UPPER SEAM 0x801A6820.  FILL -- 12 bytes at 0x801A6814, "  `.L....3.1".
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
 * State and findings: notes/code_8019A990_NOTES.md.
 */

#include "common.h"
#include "types.h"
#include "actor.h"
#include "anim.h"
#include "ball.h"
#include "bullet.h"
#include "cameo.h"
#include "camera.h"
#include "cheat.h"
#include "collect.h"
#include "collide.h"
#include "debug.h"
#include "draw.h"
#include "game.h"
#include "input.h"
#include "jalloc.h"
#include "landload.h"
#include "levelcode.h"
#include "light.h"
#include "maths.h"
#include "menu.h"
#include "nme.h"
#include "nmeai.h"
#include "nmetype.h"
#include "objbank.h"
#include "particle.h"
#include "platform.h"
#include "player.h"
#include "records.h"
#include "screen.h"
#include "shadow.h"
#include "sound.h"
#include "texbank.h"
#include "text.h"
#include "water.h"
#include "wind.h"
#include "worldobj.h"

/* The head of this object's .rodata run (rcsid run 43): the unreferenced "$Revision:"
 * pair every source file in this ROM emits, written as the two `#ident`
 * lines it came from. cc1 puts them at the head of .rdata, unlabelled and
 * unaligned: 0x24 bytes, the ROM's (src/game/input.c has the measurement,
 * notes/STITCH_FREE.md the recipe). They have to stay ahead of everything in
 * this file that emits rodata. Until this was done the pair was a GLOBAL_ASM
 * pragma for D_8010A830. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* The sub-objects an enemy's actor record points to are the shared ActShad
 * (0xCC), ActBeh (0xD0), ActStats (0xD4) and ActAnim (0xDC) of
 * include/anim.h.  The two whose tags the header leaves open are completed
 * here with the members this file's code touches. */

/* A surface an actor touches; its normal comes first (src/game/collide.c
 * has the rest). */
struct ObjPlane {
    /* 0x00 */ Vec3f n;
};

/* The 20-byte element behind SpanList.unk20; only offset 0x4 (an f32) is
 * touched, by nmeUpdateHubChicken's four decay/grow loops. */
typedef struct SpanElem {
    /* 0x00 */ u8  pad00[0x4];
    /* 0x04 */ f32 unk04;
    /* 0x08 */ u8  pad08[0xC];
} SpanElem;

/* The object sHubChickNode points at: a count at 0x10 and a pointer to an array
 * of 20-byte SpanElem at 0x20 (nmeUpdateHubChicken). */
typedef struct SpanList {
    /* 0x00 */ u8       pad00[0x10];
    /* 0x10 */ s16      unk10;
    /* 0x12 */ u8       pad12[0xE];
    /* 0x20 */ SpanElem *unk20;
} SpanList;

/* 4-byte element of gCheatNotes, indexed by the stage number for the
 * sfxSlotStart call (nmeUpdateHubChicken). */

typedef struct Row44 { u8 unk[44]; } Row44;

/* Local launch-parameter block built by nmeUpdateSwish: a position Vec3f at +0
   and a velocity Vec3f at +0x10, 4 bytes of gap between.  &dust.pos escapes
   into pclSpawn, which is what keeps the velocity stores alive. */
typedef struct LaunchParams {
    /* 0x00 */ Vec3f pos;
    /* 0x0C */ u8   pad0C[0x4];
    /* 0x10 */ Vec3f vel;
} LaunchParams;


/* The enemy types' table (src/game/nme.c's NmeType): flags, the model's
 * scale and a word, 12 bytes a type.  This file reads the scale of types 38,
 * 40 and 42 (0x801EFFB0, 0x801EFFC8, 0x801EFFE0); that they are elements of
 * the table and not floats of their own is nmeUpdateSpank's: it loads type
 * 40's twice round a store through the enemy (la / lwc1 0($a0) at
 * 0x801A1624 and 0x801A1674), where a float of its own is loaded once and
 * kept (773/792 aligned). */
extern NmeType gNmeTypes[];


/* arg1 is the object's own position, not a byte buffer: the ROM passes
 * &o->unk034, and vec3DistSq -- a Vec3f distance, per src/game/light.c --
 * is called on that same address here. */
extern f32  atan2Table(f32 y, f32 x);

/* nmeUpdateBovva's callees and data. */
extern f32  sqrtf(f32 x);



#define ABS(x) ((x) > 0.0f ? (x) : -(x))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

/* THIS OBJECT'S INITIALISED GLOBALS: its .data, vram [0x801F01B0,
 * 0x801F0228), DEFINED here in the ROM's order (glover.yaml carves the range
 * out of the old main_data_r18c; notes/DATA_HIGH_EXTENTS.md has the extent's
 * evidence, notes/STITCH_FREE.md the rules). The order of these lines is the
 * layout. Every one is read by this object only, each group by one function.
 *
 * nmeUpdateCannon. */
static f32 sCannonSpinRate = 0.96f;
static f32 D_801F01B4 = 0.1f;
/* nmeUpdateRobes. */
static s16 sRobesPclLife = 1;
static s16 sRobesPclPeriod = 1;
static s16 sRobesPclAlpha = 120;
static s16 sRobesPclAlphaAmp = 20;
static f32 sRobesMaxPull = 3.0f;
/* nmeUpdateRobot. */
static f32 sRobotCircleRadius = 1000.0f;
static s32 D_801F01C8 = 0;
static s32 D_801F01CC = 0;
/* nmeUpdateSpank. */
static f32 D_801F01D0 = 4.0f;
static f32 D_801F01D4 = 0.2f;
static f32 D_801F01D8 = 150.0f;
static f32 D_801F01DC = 65.0f;
static f32 D_801F01E0 = 6.0f;
static f32 D_801F01E4 = 8.0f;
static f32 D_801F01E8 = -10.0f;
/* nmeUpdateBabySpk. */
static f32 D_801F01EC = 130.0f;
/* nmeUpdateEvilGlove (D_801F0204, sEvilGlovePosIdx too, below). */
static f32 D_801F01F0 = 900.0f;
static f32 D_801F01F4 = 0.001f;
static s32 D_801F01F8 = 100;
/* nmeTrailParticles. */
static f32 sTrailOffsetX = 20.0f;
static f32 sTrailOffsetY = -4.0f;
static f32 D_801F0204 = 0.05f;
static s32 sEvilGlovePosIdx = 0;
/* nmeUpdateEvilRobot: five colours for its exhaust (the same five triples as
 * src/game/worldobj.c's weather, a copy of its own), then three words. */
static u8 sEvilRobotColours[5][3] = {
    { 0xFD, 0xAD, 0x29 }, { 0xFF, 0xD2, 0x05 }, { 0xFE, 0x8D, 0x1E },
    { 0xFB, 0xE3, 0x15 }, { 0xFF, 0x6A, 0x11 },
};
static s32 D_801F021C = 360;
static s32 D_801F0220 = 0;
static f32 sEvilRobotExhaustAngle = 0.0f;
/* The hub chickens' frame counts, one per chicken (1, 5, 15), indexed by
 * nmeHubChickIndex() in nmeUpdateHubChicken. NOT DEFINED HERE: the three halfwords
 * end at 0x801F022E and the two bytes behind them are fill ("ar"), so the
 * object's .data ends off a word boundary, where a `data` filler cannot
 * start; the array stays in main_data_r41z with the fill, as
 * src/game/landload.c's s16 at 0x801EFD44 does. */

/* Callees of the enemy routines further down, as the files that define them
 * have them. */
void ballDestroy(void);
extern f32 D_801F0DA0;

/* nmeUpdateTracey's callees. */
extern void pclRing5(Vec3f *p, f32 a);

/* ---- the objects these functions reach.  Each is declared whole, with the
 * members this file reads (reduced copies of src/game/nme.c's
 * declarations, which cite where src/game/player.c derives each base and
 * extent). ---- */

/* gPlayer.ridden is the enemy the player is riding, if any. */

/* The camera object (include/player.h); unk100 and unk108 are the position
 * and the velocity it follows. */
extern Camera gCamera;

/* gBallState.holder is the enemy the player is holding on to, if any. */

/* THIS OBJECT'S UNINITIALISED VARIABLES: its .bss, vram [0x8029F110,
 * 0x8029F164), in the order they are defined here (first declarations;
 * COMM_IN_ORDER keeps it; include/nmetype.h declares none of them).
 * All but one are static; alignment (notes/BSS_ALIGNMENT.md) decides three
 * things:
 *  - sEvilGlovePos MUST be static. A Vec3f[2] is 0x18 bytes; as a global it would be
 *    on 8 (gas's ladder) and sit at 0x8029F128, as a static on 4 (the
 *    largest power of two dividing 0x18, at most 4) and sit at 0x8029F124,
 *    where the ROM has it, right behind the 4-byte pointer.
 *  - gEvilRobotPartCooldown MUST be global: a three-byte global is on 2 and sits at
 *    0x8029F144; as a static (on 1) it sits at 0x8029F143 (measured).
 *  - one byte at 0x8029F147 that nothing references: the byte at 0x8029F148
 *    would otherwise land at 0x8029F147 (a one-byte variable has no
 *    alignment), directly behind gEvilRobotPartCooldown[3]. Defined as a byte of its own,
 *    the smaller claim; a gEvilRobotPartCooldown of four elements would place the same.
 * notes/DATA_HIGH_EXTENTS.md has the extent. */
/* nmeUpdateEvilGlove's own state.  Each is reached absolutely at every site, two
 * and three times in one block (lw / addiu / sw of 0x8029F13C at 0x801A2EC0),
 * which is a scalar global's addressing and not a member's; the two vectors
 * are indexed off their own symbol (0x801A2C94, 0x801A30B8). */
static s32    sEvilGloveDyingSfx;      /* the dying sound has been started */
static s32    sEvilGloveAnim4Sfx;      /* the animation-4 sound is running */
static s32    D_8029F118;
static s32    sEvilGloveAnim2Count;      /* effects spawned in animation 2 */
static Actor *sEvilGloveProp;      /* level 0x12: the actor of kind 0x3F */
static Vec3f sEvilGlovePos[2]; /* level 0x28: its last two positions, sEvilGlovePosIdx the newer */
static s32    sEvilGloveTimer;      /* level 0x28: a countdown from 0x4E */
/* nmeUpdateEvilRobot's own state.  The two byte arrays are indexed off their own
 * symbols (0x801A4C28, 0x801A4E94) and their elements reached through a
 * register where one is read and written (la at 0x801A4628, 0x801A4678); the
 * words are absolute everywhere.  Three elements each is the loop's bound
 * (slti 3 at 0x801A4D40); the byte behind each is not touched. */
static u8  sEvilRobotPartHealth[3];   /* what each of its three parts can still take (3 to start) */
u8  gEvilRobotPartCooldown[3];   /* frames before each can be hit again */
/* UNKNOWN: see the head of this block. */
static u8  D_8029F147;
static u8  sEvilRobotArm;      /* the counter of the loop over its two arms, a global */
static s32 sEvilRobotBobFrames;      /* frames, for the bob; zeroed at each descent */
static s32 sEvilRobotAnimRamp;
static s32 sEvilRobotLastShot;      /* the frame it last fired on */
static s32 D_8029F158;
static SpanList *sHubChickNode;
static s32 sHubChickTimer;
extern s16   D_801F0228[];
/* The controller state, one record a port (defined in src/game/input.c;
 * the header leaves it to each file, see include/nmetype.h on the .bss rule). */
extern Pad gPads[];
/* The HUD's meters (src/game/game.c's and src/game/screen.c's 0x18-byte
 * record).  nmeUpdateHubChicken sets the first word of the third; that the word is
 * an element of the array is that function's: its store stays behind the
 * controller record's (0x801A65C4), which a global of its own does not once
 * that record is a struct (409/413). */
extern Row44 D_801F21DC[];


extern s32  sprintf(void *buf, void *fmt, ...);
extern s32  crcString(u8 *name);
extern SpanList *mdlFindNode(void *arg0, s32 arg1);
static void nmeStartHelperAttacks(void);

/*
 * nmeUpdateSwish - FULL MATCH (423/423 words, modulo relocs), first function
 * of the object, the per-object launch/state dispatcher.
 *
 * The matching decisions worth documenting (all verified against the ROM
 * disassembly and the already-matched siblings in this file):
 *
 *  - The velocity-normalisation triple (unk064/068/06C) is read three times
 *    with the identical sqrtf expression: cc1 CSEs the inner products but NOT
 *    the sqrtf calls, matching the ROM's three independent sqrt.s.
 *
 *  - The 1.2f handed to both actorFacesActor calls is one pooled load into
 *    $f20 and an mfc1 to $a2 at each call: cse shares the CONST_DOUBLE, so a
 *    literal written twice is what the ROM has.
 *
 *  - Every global the tail touches is a member of the object that holds it
 *    (the player's actor, gPlayer, the camera); their stores come out in
 *    the ROM's order as written.
 */
void nmeUpdateSwish(Nme *o) {
    LaunchParams dust;

    o->actor.flags &= ~0x200;
    o->actor.col->spheres[1].flags |= 4;

    switch (o->actor.anim->seg) {
    case 9:
        if (nmeAnimPassed(52.0f, o)) {
            sfxPlayAt(0x46, &o->actor.pos, 0x64, 0x80);
        } else if (nmeAnimPassed(59.0f, o)) {
            sfxPlayAt(0x47, &o->actor.pos, 0x64, 0x80);
        }
        break;
    case 15:
        if (nmeAnimPassed(11.0f, o)) {
            sfxPlayAt(0x46, &o->actor.pos, 0x64, 0x80);
        } else if (nmeAnimPassed(24.0f, o)) {
            sfxPlayAt(0x47, &o->actor.pos, 0x64, 0x80);
        }
        break;
    case 0:
        o->actor.flags |= 0x200;
        o->actor.col->spheres[1].flags &= ~4;
        if (nmeAnimPassed(144.0f, o)) {
            sfxPlayAt(0x48, &o->actor.pos, 0x64, 0x80);
        } else if (nmeAnimPassed(156.0f, o)) {
            sfxPlayAt(0x48, &o->actor.pos, 0x64, 0x80);
        }
        break;
    }

    if (o->actor.anim->seg == 3 || o->actor.anim->qSeg[0] == 3) {
        o->actor.targetRot.y = angleWrap(atan2Table(o->actor.vel.x, o->actor.vel.z));

        if (((o->actor.anim->frame >= 75.0f) & (o->actor.anim->frame <= 80.0f)) ||
            ((o->actor.anim->frame >= 82.0f) & (o->actor.anim->frame <= 85.0f)) ||
            ((o->actor.anim->frame >= 88.0f) & (o->actor.anim->frame <= 91.0f))) {
            vecXZCopy(&dust.pos, &o->actor.pos);
            vecXZAccScaled(&dust.pos, &o->actor.vel, 0.9f);

            dust.pos.x += randInt(5) - 2;
            dust.pos.z += randInt(5) - 2;
            dust.pos.y = o->actor.pos.y - o->actor.col->spheres[0].unk18 + 3.0f;

            dust.vel = *&o->actor.vel;
            dust.vel.x = dust.vel.x * 0.8;
            dust.vel.z = dust.vel.z * 0.8;

            dust.pos.x += randInt(5) - 2;
            dust.pos.z += randInt(5) - 2;
            dust.pos.y += 4.0f;

            pclSpawn(0, &dust.pos, &o->actor.vel, 0, 0);
        }

        vec3Normalize(&o->actor.vel);
        o->actor.vel.x = o->actor.vel.x * sqrtf(o->actor.prevVel.x * o->actor.prevVel.x + o->actor.prevVel.y * o->actor.prevVel.y + o->actor.prevVel.z * o->actor.prevVel.z);
        o->actor.vel.y = o->actor.vel.y * sqrtf(o->actor.prevVel.x * o->actor.prevVel.x + o->actor.prevVel.y * o->actor.prevVel.y + o->actor.prevVel.z * o->actor.prevVel.z);
        o->actor.vel.z = o->actor.vel.z * sqrtf(o->actor.prevVel.x * o->actor.prevVel.x + o->actor.prevVel.y * o->actor.prevVel.y + o->actor.prevVel.z * o->actor.prevVel.z);
    }

    if (o->actor.anim->seg == 14) {
        if (o->actor.anim->frame >= 104.0f) {
            vecXZCopy(&o->actor.vel, &D_801ED3C4);
        }
    }

    if (o->actor.anim->seg == 9 || gPlayer.ridden == &o->actor) {
        o->actor.flags |= 0x01000000;
    } else {
        o->actor.flags &= ~0x01000000;
    }

    if (gBallState.state != 2 && o->ai.attackTime == 0 && func_8015C4C8() == 0 &&
        actorFacesActor(&gPlayerActor, &o->actor, 1.2f) != 0 &&
        actorFacesActor(&o->actor, &gPlayerActor, 1.2f) == 0 &&
        gPlayerActor.stats->state != 0x1C && gPlayerActor.stats->state != 9 &&
        gPlayer.ridden == NULL &&
        vec3Dist(&gPlayerActor.pos, &o->actor.pos) <=
            gPlayerActor.radius + o->actor.col->spheres[0].unk18 + 4.0f) {
        gPlayer.unk16 = 4;
        gPlayerActor.owner = &o->actor;
        gPlayer.unk502 = 0;
        gPlayer.unk23 = 0;
        gPlayer.ridden = &o->actor;
        gPlayer.rideSphere = 2;
        animPlay(&o->actor, 0xF, 1, 0, o->actor.anim->segs[15].speed * D_801EF444);
        o->ai.pause = 0x7530;
        o->ai.cooldown = 0x7530;
        gPlayerActor.flags &= ~1;
        playerSetState(0x28);
        gCamera.follow = &o->actor.pos;
        gCamera.lead = &o->actor.vel;
    }
}

/* Starts an enemy spinning about its vertical axis at `v` a frame, one way on
 * even frames and the other on odd ones, and clears its "upright" flag.
 *
 * Non-static __inline: the function is at its own address and open-coded
 * twice in nmeUpdateCannon (0x8019B500 and 0x8019B570, each with its own pooled
 * 1.0f). */
__inline void nmeSetSpinY(Nme *o, f32 v) {
    o->actor.spin.xyz.x = 0.0f;
    o->actor.spin.xyz.z = 0.0f;
    o->actor.spin.xyz.y = 1.0f;
    if (gModeFrames & 1) {
        o->actor.spin.w = v;
    } else {
        o->actor.spin.w = -v;
    }
    o->actor.flags &= ~0x20;
}

/* The frame of an enemy that spits at whichever of the player and the ball
 * is nearer.  Each step of its program starts an animation by opcode (0: 13
 * then 15, 2: 5, 4: sometimes a sound).  During the first half of animation
 * 13's clip it stands still.  In animation 12 it picks its target on the
 * step's first frame, turns and tips towards it, and 35 frames into the clip
 * starts its second sound slot and fires (bulletFire's effect 6).
 *
 * The clip table is read as entries (13's first and last frame at 0x9C and
 * 0x9E, 12's first at 0x90); the midpoint is a signed halving.  The ROM
 * stores the choice from the registers that happen to hold 1 and 2 ($s2, the
 * step timer just compared with 1, and $s3, the 2 of the earlier test). */
void nmeUpdateCrumpet(Nme *o) {
    Vec3f dir;

    if (o->ai.stepTime == 1) {
        if (o->ai.instr.op == NME_OP_MOVE_TO) {
            animPlay(&o->actor, 0xD, 0, 0, 0.0f);
            animPlay(&o->actor, 0xF, 1, 1, 0.0f);
        } else if (o->ai.instr.op == NME_OP_TURN_TOWARD) {
            animPlay(&o->actor, 5, 1, 0, 0.0f);
        } else if (o->ai.instr.op == NME_OP_ANIM_DUST) {
            if (randInt(10) < 5) {
                sfxPlayAt(0x25, &o->actor.pos, 0x64, 0x80);
            }
        }
    }

    if (o->actor.anim->seg == 0xD) {
        if (o->actor.anim->frame < (o->actor.anim->segs[13].first + o->actor.anim->segs[13].last) / 2) {
            o->actor.vel.x = o->actor.vel.y = o->actor.vel.z = 0.0f;
        }
    }

    if (o->ai.attackTime == 2) {
        sfxPlayAt(0x25, &o->actor.pos, 0x64, 0x80);
    }

    if (o->actor.anim->seg == 0xC) {
        if (o->ai.stepTime == 1) {
            if (vec3DistSq(&o->actor.pos, &gPlayerActor.pos) < vec3DistSq(&o->actor.pos, &gBall.pos)) {
                o->ai.unk188 = 1;
            } else {
                o->ai.unk188 = 2;
            }
        }
        if (o->ai.unk188 == 1) {
            dir.x = o->actor.pos.x - gPlayerActor.pos.x;
            dir.y = o->actor.pos.y - gPlayerActor.pos.y;
            dir.z = o->actor.pos.z - gPlayerActor.pos.z;
        } else {
            dir.x = o->actor.pos.x - gBall.pos.x;
            dir.y = o->actor.pos.y - gBall.pos.y;
            dir.z = o->actor.pos.z - gBall.pos.z;
        }
        o->actor.targetRot.y = angleWrap(atan2Table(dir.x, dir.z) + 3.141592654);
        o->actor.targetRot.x = angleWrap(atan2Table(dir.y, sqrtf(dir.x * dir.x + dir.z * dir.z)) - 0.4);
        if (o->actor.anim->segs[12].first + 0x23 < o->actor.anim->frame) {
            if (o->sfx[1].handle == 0) {
                sfxSlotStart(&o->sfx[1], 0x24, 0x50, &o->actor.pos, 0x80);
            }
            bulletFire(&o->actor, 6, 0);
        }
    } else {
        if (o->sfx[1].handle != 0) {
            o->sfx[1].level -= 5;
            if (o->sfx[1].level <= 0) {
                sfxSlotStop(&o->sfx[1]);
            }
        }
        o->actor.targetRot.x = 0.0f;
    }
}

/* Still assembly in src/game/maths.c.  From this call: two quaternions, a
 * weight passed in $a2 (0.8f as lui/ori) and a destination. */
void quatTurnTowardLong(Quat *a, Quat *b, f32 t, Quat *dst);

/* The frame of an enemy that can be knocked spinning.  Upright (flag 0x20)
 * and slow, it turns towards the player and now and then (1 in 70) starts a
 * spin; on opcode 9 the spin comes with a hop.  Spinning, it comes upright
 * again when it is moving fast enough or the spin has died away.  Flag 8 of
 * unk198 (hit) spins it at 3 for 500 frames.
 *
 * The two spins are nmeSetSpinY open-coded (see there); the speed is a
 * variable ($f20 across every call); ABS() of the spin compares as a double
 * against 0.01. */
void nmeUpdateCannon(Nme *o) {
    Quat upright;
    f32 speed;

    speed = sqrtf(o->actor.vel.x * o->actor.vel.x + o->actor.vel.z * o->actor.vel.z);
    if (o->ai.flags & NME_FLAG_HIT) {
        actorRandomSpinAxis(&o->actor);
        o->ai.effectTime[NME_EFFECT_STUN] = 500;
        o->actor.spin.w = 3.0f;
        o->actor.flags &= ~0x20;
    }
    if (o->actor.flags & 0x20) {
        if (o->ai.instr.op != NME_OP_FOLLOW_PLAYER) {
            o->actor.flags &= ~0x08000000;
            if (speed < D_801F01B4) {
                D_801ED3E0.w = atan2Table(gPlayerActor.pos.x - o->actor.pos.x, gPlayerActor.pos.z - o->actor.pos.z);
                axisAngleToQuat(&upright, &D_801ED3E0);
                quatTurnTowardLong(&o->actor.orient, &upright, 0.8f, &o->actor.orient);
                if (randInt(0x46) == 0) {
                    nmeSetSpinY(o, sCannonSpinRate);
                }
            }
        } else {
            o->actor.flags |= 0x08000000;
            if (o->ai.stepTime > 0x14) {
                if (randInt(0x46) == 0) {
                    nmeSetSpinY(o, sCannonSpinRate);
                    o->ai.effectTime[NME_EFFECT_STUN] = 0x32;
                    o->actor.vel.y += 9.0f;
                }
            }
        }
    } else {
        if (D_801F01B4 <= speed || ABS(o->actor.spin.w) <= 0.01) {
            o->actor.spin.w = 0.0f;
            o->actor.flags |= 0x20;
        } else {
            o->ai.pause = 2;
        }
    }
}

/* A real switch, unlike nmeTypeAction's next door.  Four single-valued cases
 * balance to a root of 6 with {5} on the left and {9,15} on the right, which
 * is where the ROM's "beq 6 / slti 7 + beqz / beq 5" tree comes from; 9 and
 * 15 are not contiguous so group_case_nodes leaves them two nodes sharing one
 * label.  The case bodies come out in source order, so the ROM's layout fixes
 * the order below as 9/15, then 5, then 6.
 *
 * $f20 holds the 0.0f in case 5 because it has to survive two calls, and
 * case 6 gets $f0 because it has none; $f21 is saved only because gcc saves
 * callee-saved FP registers in even/odd pairs. */
void nmeUpdateMalcom(Nme *o) {
    switch (o->actor.anim->seg) {
    case 9:
    case 15:
        if (vec3DistSq(&o->actor.pos, &gPlayerActor.pos) <= 3600.0f) {
            animPlay(&o->actor, 5, 0, 0, 1.3f);
        }
        break;
    case 5:
        o->actor.vel.x = o->actor.vel.z = 0.0f;
        o->actor.targetRot.y = o->actor.rot.y;
        if (o->actor.anim->ended != 0) {
            if (3700.0f < vec3DistSq(&o->actor.pos, &gPlayerActor.pos)) {
                animPlay(&o->actor, 6, 0, 0, 0.0f);
                animPlay(&o->actor, 15, 1, 1, 0.0f);
            }
        }
        break;
    case 6:
        o->actor.vel.x = o->actor.vel.z = 0.0f;
        o->actor.targetRot.y = o->actor.rot.y;
        break;
    }
}

void nmeUpdateSamtex(Nme *o) {
    if (o->ai.instr.op == NME_OP_JUMP && o->ai.stepTime == 1 && o->actor.anim->seg != 0xC) {
        sfxPlayAt(0x68, &o->actor.pos, 0x64, 0x80);
    }
    if (o->ai.attackTime != 0) {
        if (o->ai.attackTime == 2) {
            sfxSlotStart(&o->sfx[0], 0x69, 0x64, &o->actor.pos, 0x80);
        }
        o->actor.anim->speed = o->actor.anim->segs[o->actor.anim->seg].speed * 2.0f;
        if (o->ai.attackTime >= 0x64 && o->actor.anim->seg != 0xC) {
            animPlay(&o->actor, 0xC, 0, 0, 0.0f);
            o->ai.pause = 0x64;
        }
    }
    if (o->actor.unk22 != 2 && o->actor.anim->seg == 0xC && o->actor.anim->ended != 0) {
        screenFadeSet(0xFF, 0xC8, 0x32, 0xFF, -0x14);
        blastAt(&o->actor.pos, 60.0f, 180.0f, o, 30.0f, 0.5f);
        quakeStartAt(&o->actor.pos, 0xE, 2500.0f, 1250.0f, 1, 3);
        sfxPlayAt(0x6A, &o->actor.pos, 0xFF, 0x80);
        nmeKill(o);
    }
}

void actorSquash(Actor *arg0, Vec3f *arg1, f32 arg2, f32 arg3);
/* A guess from the one call at 0x8019BBF8 (two integers); its body is still
 * assembly. */
void powerUpStart(s32 arg0, s32 arg1);

/* The frame of an enemy that sucks the ball in and spits it out.  It puffs
 * smoke from its third sphere every third frame.  Holding the ball
 * (gBallState.holder) it plays animation 9; at the end of animation 10 it
 * fires the ball off (28 up, 2 back, turned to its heading).  In animation
 * 12 it faces the ball, drags it towards its second sphere harder the longer
 * the step has run (actorSquash), and from frame 10 of the clip pulls it
 * in 12 units a frame until it has it, then moves to its next step.
 *
 * What the ROM decided:
 *  - The ball's velocity is halved through $s0 (.x off the register, .z
 *    absolutely) and 150 instructions on the same register gives
 *    actorSquash its actor (addiu $a0,$s0,-0x58): cse's, carried over the
 *    three skipped blocks in between.  VEC_SCALE_XZ and the two members
 *    written out are byte-identical here; the macro is a CHOICE.
 *  - The direction is normalised with the reciprocal written into the
 *    scaling (VSCALE(&v, 1.0f / d), one div.s into $f2); held in the
 *    local that then takes the pull it is in $f6 and the three products
 *    move down a register each (366/383).
 *  - The pull is assigned and then clamped in a second statement: the sum is
 *    narrowed to float before the comparison (cvt.s.d / c.lt.s).  Clamped in
 *    the one expression the comparison is done in double (363).
 *  - The two tests on the animation are one flag computation behind the
 *    first branch (xori / sltu / and at 0x8019BA78).
 *  - unk164 is written ahead of the last sfxPlayAt, in its delay slot. */
void nmeUpdateSucker(Nme *o) {
    Vec3f v;
    Vec3f vel;
    f32 d;
    f32 t;

    if (randInt(500) < 5) {
        sfxPlayAt((s16)(randInt(3) + 0x5E), &o->actor.pos, 0x64, 0x80);
    }
    if (gModeFrames % 3 == 0) {
        v.x = o->actor.col->spheres[2].unk00.x;
        v.y = o->actor.col->spheres[2].unk00.y + 8.0f;
        v.z = o->actor.col->spheres[2].unk00.z;
        vel.x = vel.z = 0.0f;
        vel.y = 3.0f;
        vec3AccScaled(&vel, &o->actor.vel, 0.8f);
        pclSpawn(1, &v, &vel, 0, 0);
    }

    if (gBallState.holder == o && o->actor.anim->seg != 10 && o->actor.anim->seg != 3) {
        animPlay(&o->actor, 9, 1, 0, 0.0f);
        o->actor.flags |= 0x1000000;
        if (o->ai.flags & NME_FLAG_HIT) {
            o->actor.targetRot.y = o->actor.rot.y;
            animPlay(&o->actor, 10, 0, 0, 0.0f);
            o->ai.pause = 0x1E;
        }
    } else {
        o->actor.flags &= ~0x1000000;
        if (o->actor.anim->seg == 10 && o->actor.anim->ended != 0) {
            ballRelease(5);
            v.x = 0.0f;
            v.y = 28.0f;
            v.z = -2.0f;
            vec3RotateY(&gBall.vel, &v, o->actor.rot.y);
            gBall.flags |= 0x1000018;
            animPlay(&o->actor, 0xB, 0, 0, 0.0f);
            animPlay(&o->actor, 0xF, 1, 1, 0.0f);
            o->ai.cooldown = 0x96;
            sfxPlayAt(0x5D, &o->actor.pos, 0xC8, 0x80);
        }
    }

    if (gBallState.holder == o) {
        if (gBallState.kind != 6) {
            sfxPlayAt(0x61, &o->actor.pos, 0x64, 0x80);
            powerUpStart(0xC, -1);
            gBall.flags &= ~0x18;
        }
        gPlayerStats[17] = -1;
    }

    if (o->actor.anim->seg == 0xC) {
        if (o->sfx[0].handle == 0) {
            sfxSlotStart(&o->sfx[0], 0x5B, 0x64, &o->actor.pos, 0x80);
        }
        VEC_SCALE_XZ(&gBall.vel, 0.5);
        v.x = gBall.pos.x - o->actor.pos.x;
        v.y = gBall.pos.y - o->actor.pos.y;
        v.z = gBall.pos.z - o->actor.pos.z;
        o->actor.targetRot.y = angleWrap(atan2Table(v.x, v.z));
        actorSteerAngle(&o->actor, 1);
        actorSteerAngle(&o->actor, 1);
        v.x = gBall.pos.x - o->actor.col->spheres[1].unk00.x;
        v.y = gBall.pos.y - o->actor.col->spheres[1].unk00.y;
        v.z = gBall.pos.z - o->actor.col->spheres[1].unk00.z;
        d = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
        if (d != 0.0f) {
            VSCALE(&v, 1.0f / d);
        }
        t = (f32)o->ai.stepTime * 2.0 / 10.0 + 1.0;
        t = MIN(3.0f, t);
        actorSquash(&gBall, &v, -t, 1.0f - t / 6.0f);
        if (o->actor.anim->segs[12].first + 10 <= o->actor.anim->frame) {
            gBall.flags &= ~0x18;
            if (gBall.owner == &gPlayerActor && gPlayer.unk23 == 0) {
                playerSetState(9);
            }
            if (d <= 12.0f) {
                vec3AccScaled(&gBall.pos, &v, -d);
                nmeSetStep(o, o->ai.step + 1, 1);
            } else {
                vec3AccScaled(&gBall.pos, &v, -12.0f);
            }
        }
    } else {
        if (o->sfx[0].handle != 0) {
            o->sfx[0].level -= 10;
            if (o->sfx[0].level <= 0) {
                sfxSlotStop(&o->sfx[0]);
            }
        }
    }
}

/* The second comparison is spelled field-first ("start > K") and not
 * constant-first ("K < start"), and the ROM discriminates: cc1 generates the
 * two operand loads in source order, so the constant-first spelling loads K
 * into $f2 and the field into $f0 and emits "c.lt.s $f2,$f0".  The ROM loads
 * the field first and compares "c.lt.s $f0,$f2" -- 43/47 against 47/47, four
 * words, no length change.  The first comparison is already field-first.
 *
 * The "lw $v1,0xDC($a0)" at the end of the first if-body is not a second
 * source-level read: the three stores invalidate the cached load (both are
 * struct MEMs, so they alias in gcc 2.7), and the fall-through path keeps the
 * original. */
void nmeUpdateChopstik(Nme *o) {
    if (o->actor.anim->seg == 15) {
        if (o->actor.anim->frame < 20.0f) {
            o->actor.vel.x = o->actor.vel.y = o->actor.vel.z = 0.0f;
        }
        if (o->actor.anim->seg == 15) {
            if (o->actor.anim->frame > 36.0f) {
                o->actor.vel.x = o->actor.vel.x * 0.7;
                o->actor.vel.y = o->actor.vel.y * 0.7;
                o->actor.vel.z = o->actor.vel.z * 0.7;
            }
        }
    }
}

/*
 * nmeUpdateOpec - FULL MATCH (323/323 words, modulo relocs), NO_RODATA.
 *
 * Per-object update routine. The matching decisions worth documenting
 * (all verified against the ROM disassembly and the already-matched siblings
 * in this file):
 *
 *  - `c` is &o->ai, a pointer of its own.  The ROM sets $s2 = o+0xE4 in the
 *    delay slot of the first early-out and uses it ONLY for the final
 *    `sh ...,0x194($s2)`; the EARLIER write of the same member is spelled
 *    o->ai.unk194 (`sh 0x278($s1)`), since the ROM does not share a base
 *    there.  src/game/nmeai.c's nmeSetStep has the same pair.
 *
 *  - `(gPlayer.deathTimer == 0) & (dist < K)` uses BITWISE & on purpose: the ROM ANDs
 *    the two comparison results and takes a SINGLE branch (branchless AND via
 *    `and $v0,$v0,$v1`). `&&` would short-circuit into two branches and add two
 *    instructions. Operand order (FBF6 test first) matches the ROM's `and`
 *    source order.
 *
 *  - `m = (d1 < dist) ? d1 : dist; if (m <= K)` stores the min into a variable
 *    FIRST. Comparing the ternary inline ( (c?a:b) <= K ) lets gcc fold the
 *    compare into both arms; the explicit temporary keeps the single trailing
 *    `c.le.s`.
 *
 *  - `d1`/`dist` reuse the SAME `dist` variable for the ==5 branch's second
 *    distance and the else-branch distance so gcc allocates the callee-saved
 *    f22/f23 pair (frame 0x58, not 0x50).
 */
void nmeUpdateOpec(Nme *o) {
    f32 d1;
    f32 dist;
    f32 m;
    Vec3f pos;
    Vec3f vel;
    NmeAi *c = &o->ai;

    if (o->actor.flags & 0x4000000) {
        if (gBall.owner != &gPlayerActor || gPlayer.unk23 != 0) {
            animPlay(&o->actor, 4, 0, 0, 0.0f);
            o->ai.pause = -1;
        }
    }

    if (o->actor.anim->seg == 5) {
        d1 = vec3Dist(&gBall.pos, &o->actor.pos);
        dist = vec3Dist(&gPlayerActor.pos, &o->actor.pos);
        m = (d1 < dist) ? d1 : dist;                     /* min into temp: keeps one c.le.s */
        if (m <= 160.0f) {
            animPlay(&o->actor, 0xA, 0, 0, 0.0f);
        }
    } else if (o->actor.anim->seg == 10) {
        if (o->actor.anim->ended != 0) {
            animPlay(&o->actor, 6, 1, 0, 0.0f);
            nmeSetStep(o, 1, 1);
        }
    }

    if ((gModeFrames & 3) == 0) {
        /*
         * Build two stack vectors passed to pclSpawn.
         *
         * pos (position+velocity) and vel (a {0,K934,0} up-vector + velocity)
         * are each written as base-then-accumulate. The base stores are DEAD
         * (addressable stack locals => no DSE), so both the base store and the
         * accumulated store survive, exactly as the ROM emits two swc1s per lane.
         *
         * Operand ORDER is load-bearing and asymmetric by necessity:
         *   - pos uses `+=` (field + velocity): the ROM keeps the running value
         *     in the destination reg (add.s fX,fX,f0). Reversing any pos lane
         *     regresses the match.
         *   - vel uses `velocity + field`: the ROM emits add.s f0,f0,fBASE,
         *     reusing the freshly-LOADED velocity reg as the destination. This is
         *     only observable on vel.y, whose base reg (f4, recycled from pos.x
         *     and holding the -1.0f constant) is dying at the add; writing it
         *     field-first (`+=`) would wrongly reuse f4 as the dest. vel.x/vel.z
         *     read the still-live 0.0 reg (f2) and compile identically either way,
         *     so all three vel lanes use the one form that vel.y requires.
         *
         * vel.y is assigned before the `vel.x = vel.z = 0.0f` chain so its
         * store comes first (ROM store order y,z,x), and the chain's right-to-left
         * evaluation yields the single `mtc1 $zero` shared by the x and z stores.
         */
        pos.x = o->actor.prevPos.x;
        pos.y = o->actor.prevPos.y - 17.0f;
        pos.z = o->actor.prevPos.z;
        pos.x += o->actor.vel.x;
        pos.y += o->actor.vel.y;
        pos.z += o->actor.vel.z;
        vel.y = -1.0f;
        vel.x = vel.z = 0.0f;
        vel.x = o->actor.vel.x + vel.x;
        vel.y = o->actor.vel.y + vel.y;
        vel.z = o->actor.vel.z + vel.z;
        pclSpawn(1, &pos, &vel, 0, 0);
    }

    if (o->actor.anim->seg == 4) {
        if (o->actor.anim->ended != 0) {
            animPlay(&o->actor, 6, 1, 0, 0.0f);
        }
    } else {
        dist = vecXZDist(&gPlayerActor.pos, &o->actor.pos);
        /* Bitwise & => branchless AND, single branch (see header note). */
        if ((gPlayer.deathTimer == 0) & (dist < 100.0f)) {
            if (o->ai.bobPeriod != 0) {
                o->actor.vel.y = o->actor.vel.y - (sineWave((f32)o->ai.bobPeriod, 0.0f, gModeFrames) * o->ai.bobAmp) * 0.5;
            }
            pos.y = gPlayerActor.pos.y + 15.0f;
            if (o->ai.normal[0]->flags & 8) {
                pos.x = gPlayerActor.pos.x;
                pos.z = o->ai.target.z;
            } else {
                /* .z before .x: matches the ROM store order in this arm. */
                pos.z = gPlayerActor.pos.z;
                pos.x = o->ai.target.x;
            }
            nmeMoveTo(o, &pos, 10.0f, 0x1006);
            pos.x = gPlayerActor.pos.x - o->actor.pos.x;
            pos.y = gPlayerActor.pos.y - o->actor.pos.y;
            pos.z = gPlayerActor.pos.z - o->actor.pos.z;
            o->actor.targetRot.y = angleWrap(atan2Table(pos.x, pos.z));
            if (dist < 65.0f) {
                if (o->actor.anim->seg != 11 && o->actor.anim->seg != 12) {
                    animPlay(&o->actor, 0xC, 0, 0, 0.0f);
                    animPlay(&o->actor, 0xB, 1, 1, 0.0f);
                }
            } else {
                if (o->actor.anim->seg == 11) {
                    animPlay(&o->actor, 3, 0, 0, 0.0f);
                    animPlay(&o->actor, 6, 1, 1, 0.0f);
                    nmeSetStep(o, 1, 1);
                }
            }
            if (o->actor.anim->seg == 11) {
                if ((gModeFrames & 3) == 0) {
                    sfxPlayAt(0x57, &o->actor.pos, 0x64, 0x80);
                }
                bulletFire(&o->actor, 3, 0);
            }
            c->pause = 1;                               /* sh 0x194($s2), $s2 = &o->ai */
        } else {
            o->actor.targetRot.y = o->ai.heading;
            if (o->actor.anim->seg == 11) {
                animPlay(&o->actor, 3, 0, 0, 0.0f);
                animPlay(&o->actor, 6, 1, 1, 0.0f);
                nmeSetStep(o, 1, 1);
            }
        }
    }
}

/* Both still assembly in src/game/ball.c (func_801AEB0C is C there with a
 * pointer parameter and is called here with 500); guesses from these calls. */
void ballHit(void);

/* The frame of an enemy that catches thrown things and throws them back, and
 * swallows the ball.  It trails a particle every sRobesPclPeriod frames (the four
 * sRobesPclLife.. words are set per level on frame 0).  For the first effect
 * node that is its own and inside 250 it either turns to the node and steps
 * (`mode` 2), or plays animation 4 and, by frame, holds the node still (0),
 * swings (1) or lets it go at the player.  Opcode 7 with no operand is the
 * lunge at the ball: on frames 181..186 of its animation, if the ball is in
 * its mouth, it bursts into ten particles and the ball is taken away.
 *
 * What the ROM decided, in the particle block at 0x8019C69C:
 *  - The lifetime is stored first (it is the call and the float -> u8
 *    conversion that open the block), then the four sizes are tripled, then
 *    two bytes are cleared, then the three copies of sRobesPclLife, and LAST
 *    `unk108 = unk112`.  That order is forced by two things the ROM shows:
 *    the byte is read back straight behind its store and kept in $a1 to the
 *    end (lbu at 0x8019C7B0, sb 0x108 at 0x8019C7FC), and the load of
 *    sRobesPclLife stands in front of that last byte store (a byte store may
 *    alias anything, so sched cannot move a later load of a global above
 *    it).  About 200 orders with the copy ahead of the three were built
 *    (every place for it, for the byte clears and for the lifetime's store
 *    among the four sizes); the best of them is 850/858.
 *  - `k`, the size factor of a burst particle, is a local (read four times):
 *    written out at each use the first size is loaded ahead of the divide
 *    (857/858).
 *  - `found` is set ahead of `mode` (857/858 the other way).
 *  - The node's vector to the enemy and its dot product with the node's
 *    velocity are VSUB / VDOT; written out they are byte-identical (CHOICE).
 *  - Leaving the search with `break` after the three outcomes, not `return`:
 *    the tail runs either way (j 0x8019CBE8). */
void nmeUpdateRobes(Nme *o) {
    Vec3f v;
    Vec3f rel;
    Pcl *p;
    Bullet *n;
    s32 mode;
    s32 i;
    s32 found;
    f32 d;
    f32 dot;

    o->actor.alpha = sineWave(8.0f, 0.0f, gModeFrames) * 40.0f + 80.0f;
    found = 0;
    if (gModeFrames == 0) {
        if (gGameState[0].level == 0x1E) {
            sRobesPclLife = 0x28;
            sRobesPclPeriod = 3;
            sRobesPclAlpha = 0x3C;
            sRobesPclAlphaAmp = 10;
        } else {
            sRobesPclLife = 1;
            sRobesPclPeriod = 1;
            sRobesPclAlpha = 0x78;
            sRobesPclAlphaAmp = 0x1E;
        }
    }
    if (gModeFrames % sRobesPclPeriod == 0) {
        p = pclSpawn(0xC, &o->actor.pos, &D_801ED3C4, 0, 0);
        if (p != NULL) {
            p->spr.r = 0xB4;
            p->spr.g = 0xFF;
            p->spr.b = 0x14;
            p->spr.anim.desc.alphaStart = sRobesPclAlpha + sineWave(10.0f, 0.0f, gModeFrames) * sRobesPclAlphaAmp;
            p->spr.anim.desc.scaleStart *= 3;
            p->spr.anim.desc.scaleEnd *= 3;
            p->spr.scaleX *= 3;
            p->spr.scaleY *= 3;
            p->spr.anim.desc.alphaEnd = 0;
            p->spr.anim.desc.frameDelay = 0;
            p->spr.anim.desc.life = p->spr.anim.life = p->act.timer = sRobesPclLife;
            p->spr.a = p->spr.anim.desc.alphaStart;
        }
    }

    if (o->ai.stepTime == 1 && o->ai.instr.op == NME_OP_ANIM_DUST) {
        if (randInt(10) < 5) {
            sfxPlayAt(0x39, &o->actor.pos, 0x64, 0x80);
        }
    }

    for (n = gBullets.sentinel.prev; n != &gBullets.sentinel; n = n->prev) {
        if (n->target == &o->actor) {
            d = vec3Dist(&n->act.pos, &o->actor.pos);
            if (d <= 250.0f) {
                found = 1;
                mode = 2;
                VSUB(&v, &n->act.pos, &o->actor.pos);
                dot = VDOT(&v, &n->act.vel);
                if (d < 150.0f && dot < 0.0f) {
                    if (o->actor.anim->seg != 4) {
                        animPlay(&o->actor, 4, 0, 0, 0.0f);
                        animPlay(&o->actor, 5, 1, 1, 0.0f);
                    }
                }
                if (o->actor.anim->seg == 4) {
                    if (345.0f <= o->actor.anim->frame) {
                        if (0.0f < dot) {
                            mode = 1;
                        }
                        if (o->actor.anim->frame < 348.0f) {
                            if (d <= 26.0f) {
                                mode = 0;
                                n->act.vel.x = n->act.vel.y = n->act.vel.z = 0.0f;
                                n->age = -2;
                            } else {
                                o->actor.anim->speed = 0.0f;
                            }
                        } else if (o->actor.anim->frame < 351.0f) {
                            actorAccelQuat(&n->act, 1.5f, 100.0f, &o->actor.orient, 1);
                            mode = 1;
                        } else {
                            actorAccelQuat(&n->act, 8.0f, 100.0f, &o->actor.orient, 1);
                            n->target = &gPlayerActor;
                            n->act.timer = 100;
                            n->age = 0;
                            n->act.owner = &o->actor;
                            if (o->ai.attackTime != 0) {
                                nmeEndAttack(o);
                                o->ai.cooldown = 0x32;
                            }
                            nmeSetStep(o, 1, 1);
                            o->ai.stepTime = 2;
                        }
                    }
                }
                if (mode == 2) {
                    VSUB(&v, &n->act.pos, &o->actor.pos);
                    o->actor.targetRot.y = angleWrap(atan2Table(v.x, v.z));
                    o->actor.beh->turnSpeed *= 6.0f;
                    actorSteerAngle(&o->actor, 1);
                    o->actor.beh->turnSpeed /= 6.0f;
                    break;
                }
                VSUB(&v, &gPlayerActor.pos, &o->actor.pos);
                o->actor.targetRot.y = angleWrap(atan2Table(v.x, v.z));
                o->actor.beh->turnSpeed *= 6.0f;
                actorSteerAngle(&o->actor, 1);
                o->actor.beh->turnSpeed /= 6.0f;
                if (mode != 0) {
                    break;
                }
                vecXZCombine(&n->act.pos, &n->act.pos, 0.5f, &o->actor.pos, 0.5f);
                n->act.pos.y = n->act.pos.y + MIN(MAX(-6.0f, (o->actor.pos.y + 15.0f - n->act.pos.y) / 2.0f), 6.0f);
                if (actorFacesActor(&o->actor, &gPlayerActor, 0.3f)) {
                    o->actor.anim->speed = o->actor.anim->segs[4].speed;
                }
                break;
            }
        }
    }
    if (!found) {
        if (o->actor.anim->seg == 4) {
            o->actor.anim->speed = o->actor.anim->segs[4].speed;
        }
    }

    if (o->ai.instr.op == NME_OP_ANIM_DUST) {
        if (o->ai.stepTime == 1) {
            animPlay(&o->actor, 0xE, 0, 1, 0.0f);
            animPlay(&o->actor, 5, 1, 1, 0.0f);
            o->actor.anim->loop = 0;
        }
    } else if (o->ai.instr.op == NME_OP_WANDER) {
        if (o->actor.anim->seg != 15 && o->ai.stepTime == 1) {
            animPlay(&o->actor, 0xD, 0, 1, 0.0f);
            animPlay(&o->actor, 0xF, 1, 1, 0.0f);
            o->actor.anim->loop = 0;
        }
    } else if (o->ai.instr.op == NME_OP_PLAY_ANIM && o->ai.instr.unk1C.i == 0) {
        VSCALE(&o->actor.vel, 0.5);
        if (gBallState.hitGrace == 0 && gBallState.kind != 6 && gBallState.unk104 == 0) {
            if (181.0f <= o->actor.anim->frame && o->actor.anim->frame <= 186.0f) {
                v.x = 0.0f;
                v.y = 45.0f;
                v.z = -47.0f;
                vec3RotateY(&v, &v, o->actor.rot.y);
                VSUB(&rel, &o->actor.pos, &v);
                if (vec3Dist(&rel, &gBall.pos) <= gBall.radius + gBall.radius) {
                    for (i = 0; i < 10; i++) {
                        v = gBall.pos;
                        v.x += (randInt(11) - 5) * 3;
                        v.y += (randInt(11) - 5) * 3;
                        v.z += (randInt(11) - 5) * 3;
                        p = pclSpawn(0xB, &v, &D_801ED3C4, 0, 0);
                        if (p != NULL) {
                            s32 k = i % 3 + 3;
                            p->spr.scaleX *= k;
                            p->spr.scaleY *= k;
                            p->spr.anim.desc.scaleEnd *= k;
                            p->spr.anim.desc.scaleStart *= k;
                        }
                    }
                    sfxPlayAt(0x39, &o->actor.pos, 0x64, 0x80);
                    sfxPlayAt(0x3B, &o->actor.pos, 0x64, 0x80);
                    if (gGameState[0].level == 0x22) {
                        ballHit();
                    } else if (randInt(100) < 0x32) {
                        powerUpStart(0xC, -1);
                        screenFadeSet(0, 0xC8, 0, 0xF0, -0x1E);
                    } else {
                        func_801AEB0C(500);
                        screenFadeSet(0xC8, 0, 0, 0xF0, -0x1E);
                    }
                }
            }
        }
        if (o->actor.anim->frame <= 186.0f) {
            vecXZSub(&v, &o->actor.pos, &gBall.pos);
            vecXZNormalize(&v);
            VEC_SCALE_XZ(&v, 47.0f);
            vecXZAddTo(&v, &gBall.pos);
            v.y = gBall.pos.y + 45.0f;
            VSUB(&rel, &o->actor.pos, &v);
            d = sqrtf(rel.x * rel.x + rel.y * rel.y + rel.z * rel.z);
            if (sRobesMaxPull < d) {
                VSCALE(&rel, sRobesMaxPull / d);
                VSUB(&o->actor.pos, &o->actor.pos, &rel);
            } else {
                o->actor.pos = v;
            }
            VSUB(&v, &gBall.pos, &o->actor.pos);
            o->actor.targetRot.y = angleWrap(atan2Table(v.x, v.z));
        }
    } else if (o->actor.anim->seg == 1) {
        if (o->ai.stepTime == 1) {
            sfxPlayAt(0x3A, &o->actor.pos, 0x64, 0x80);
        }
        VSUB(&v, &gPlayerActor.pos, &o->actor.pos);
        o->actor.targetRot.y = angleWrap(atan2Table(v.x, v.z));
        if (o->ai.stepTime == 0x18) {
            bulletFire(&o->actor, 7, 0);
            sfxPlayAt(0x3B, &o->actor.pos, 0x64, 0x80);
        }
    }
}

/* Reaction handler keyed on the span type unkDC->unk02, in four blocks.
 *
 * A real switch (cases 15, 9, 5, 0xC) whose bodies come out in source order;
 * case 9 uses "||" short-circuit pairs, cases 15/5/0xC a single test.  Then
 * three independent re-reads of unkDC->unk02: ==9 toggles flag bit 0x1000000;
 * ==0xC spawns a jittered Vec3f via pclSpawn and sets unk070 to 0.96, else
 * copies unkD0->unk18 into unk070; ==5 gates a quakeStartAt on a start range.
 *
 * FP compares are spelled field-first ("start > K") per the nmeUpdateChopstik
 * idiom.  The 2.0f is one load into $f20, reused across both randInt
 * calls. */
void nmeUpdateRaptor(Nme *o) {
    Vec3f pos;

    switch (o->actor.anim->seg) {
    case 15:
        if (nmeAnimPassed(1.0f, o)) {
            sfxPlayAt(0x2E, &o->actor.pos, 0xA, 0x80);
        } else if (nmeAnimPassed(14.0f, o)) {
            sfxPlayAt(0x2F, &o->actor.pos, 0xA, 0x80);
        }
        break;
    case 9:
        if (nmeAnimPassed(28.0f, o) || nmeAnimPassed(36.0f, o)) {
            sfxPlayAt(0x2E, &o->actor.pos, 0xA, 0x80);
        } else if (nmeAnimPassed(32.0f, o) || nmeAnimPassed(40.0f, o)) {
            sfxPlayAt(0x2F, &o->actor.pos, 0xA, 0x80);
        }
        break;
    case 5:
        if (nmeAnimPassed(84.0f, o)) {
            sfxPlayAt(0x2C, &o->actor.pos, 0xFF, 0x80);
        }
        break;
    case 0xC:
        if (nmeAnimPassed(56.0f, o)) {
            sfxPlayAt(0x2D, &o->actor.pos, 0x64, 0x80);
        }
        break;
    }

    if (o->actor.anim->seg == 9) {
        o->actor.flags |= 0x1000000;
    } else {
        o->actor.flags &= ~0x1000000;
    }

    if (o->actor.anim->seg == 0xC) {
        if (o->actor.anim->frame > 48.0f) {
            pos.x = o->actor.pos.x + (f32)randInt(5) - 2.0f;
            pos.y = o->actor.pos.y - o->actor.radius + 3.0f;
            pos.z = o->actor.pos.z + (f32)randInt(5) - 2.0f;
            pclSpawn(0, &pos, &D_801ED3C4, 0, 0);
        }
        o->actor.damping = 0.96f;
    } else {
        o->actor.damping = o->actor.beh->damping;
    }

    if (o->actor.anim->seg == 5) {
        if (o->actor.anim->frame > 83.0f && o->actor.anim->frame < 90.0f) {
            if (gQuake.timer == 0) {
                quakeStartAt(&o->actor.pos, 0x32, 700.0f, 350.0f, 1, 2);
            }
        }
    }
}

/* The frame of an enemy that carries the ball off.  While it holds the ball
 * (gBallState.holder is this enemy) its looping sound plays; an animation-7
 * step with flag 0x80 flies it onto the ball -- 4 units a frame towards a
 * point above the ball's top, snapping when inside 4 -- and takes hold.
 * Otherwise it startles when the player comes inside 150.  It lets go (the
 * ball is thrown, actorAccelForward) when hit, when the player's flag 8 is up or
 * when the ball is 50 above its shadow.
 *
 * What the ROM decided:
 *  - `there` is a variable: $s1 is cleared before the first distance, set
 *    in both arms and tested after the join (beqz $s1 at 0x8019D81C).
 *  - The ball's velocity, position, flags and collision record are members
 *    of gBall, the held enemy and the offset vector members of
 *    gBallState.
 *  - The instruction's operands go to nmeGrab as the address of the
 *    vector view of unk04 and the integer view of unk1C (addiu $a1,$s0,0xE8
 *    / lw $a2,0x100($s0)). */
void nmeUpdateChuck(Nme *o) {
    Vec3f top;
    Vec3f dir;
    s32 there;
    f32 d;

    if (gBallState.holder == o) {
        if (o->sfx[0].handle == 0) {
            sfxSlotStart(&o->sfx[0], 0x17, 0x64, &o->actor.pos, 0x80);
        }
        o->actor.flags |= 0x1000000;
        if (gBallState.kind == 1) {
            o->actor.vel.x = o->actor.vel.x * 0.8;
            o->actor.vel.z = o->actor.vel.z * 0.8;
        }
    } else {
        if (o->sfx[0].handle != 0) {
            o->sfx[0].level = o->sfx[0].level - 5;
            if (o->sfx[0].level <= 0) {
                sfxSlotStop(&o->sfx[0]);
            }
        }
        o->actor.flags &= ~0x1000000;
    }

    if (o->actor.anim->seg == 7 && (o->ai.instr.flags & 0x80)) {
        if (func_8015C4C8() == 0) {
            gBall.vel.x = gBall.vel.x * 0.7;
            gBall.vel.z = gBall.vel.z * 0.7;
        }
        top = gBall.pos;
        top.y = top.y + (gBall.col->spheres[0].unk18 + o->actor.radius);
        dir.x = top.x - o->actor.pos.x;
        dir.y = top.y - o->actor.pos.y;
        dir.z = top.z - o->actor.pos.z;
        there = 0;
        d = sqrtf(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
        if (d <= 4.0f) {
            there = 1;
        } else {
            vec3AccScaled(&o->actor.pos, &dir, 4.0f / d);
            dir.x = top.x - o->actor.pos.x;
            dir.y = top.y - o->actor.pos.y;
            dir.z = top.z - o->actor.pos.z;
            d = sqrtf(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
            if (d <= 4.0f) {
                there = 1;
            }
        }
        if (there) {
            o->actor.pos = top;
            nmeGrab(o, &o->ai.instr.unk04.v, o->ai.instr.unk1C.i, o->ai.instr.flags);
            gBall.flags |= 1;
            animPlay(&o->actor, 9, 1, 1, 0.0f);
            o->actor.vel = gBall.vel;
            gBallState.holdOffset.x = gBall.pos.x - o->actor.pos.x;
            gBallState.holdOffset.y = gBall.pos.y - o->actor.pos.y;
            gBallState.holdOffset.z = gBall.pos.z - o->actor.pos.z;
            nmeSetStep(o, o->ai.step + 1, 1);
        }
    } else {
        if (o->ai.instr.op != NME_OP_JUMP && o->ai.instr.op != NME_OP_FOLLOW_PLAYER && o->actor.anim->seg != 0xA &&
            o->actor.anim->seg != 8 && o->ai.unk188 == 0 &&
            actorFacesActor(&o->actor, &gPlayerActor, 0.6f) != 0 &&
            vecXZDist(&o->actor.pos, &gPlayerActor.pos) <= 150.0f) {
            sfxPlayAt(0x15, &o->actor.pos, 0x64, 0x80);
            bulletFire(&o->actor, 9, 0);
            o->ai.unk188 = 0x32;
        } else if (o->ai.unk188 != 0) {
            o->ai.unk188 = o->ai.unk188 - 1;
        }
    }

    if (o->ai.instr.op == NME_OP_WANDER && gBall.owner == &o->actor) {
        o->actor.targetRot.y =
            angleWrap(atan2Table(o->actor.vel.x, o->actor.vel.z) + 3.141592654);
    }

    if ((o->ai.flags & NME_FLAG_HIT) || (gBallState.unk10C & 8) || gBall.shadow->groundDist == -1.0f ||
        gBall.radius + 50.0f < gBall.shadow->groundDist) {
        if (gBallState.holder == o) {
            sfxPlayAt(0x7C, &o->actor.pos, 0x64, 0x87);
            ballRelease(5);
            nmeEndAttack(o);
            animPlay(&o->actor, 0xF, 1, 1, 0.0f);
            nmeSetStep(o, o->ai.step, 0);
            o->actor.vel.y = o->actor.vel.y + 8.0f;
            actorAccelForward(&o->actor, -3.0f, 20.0f);
            o->ai.cooldown = 0x46;
            o->ai.unk188 = 0x46;
        } else {
            if (o->actor.col->unk188 != 0 && (o->ai.flags & NME_FLAG_HIT)) {
                sfxPlayAt(0x6D, &o->actor.pos, 0x64, 0x87);
                o->actor.vel.y = 5.0f;
            }
        }
    }
}

/* dir is declared before centre because the ROM puts it at frame-vars offset 0
 * (BLK locals get their slots in declaration order, 12 bytes each rounded to
 * 16, so 0x10 and 0x20 with a 16-byte argument area below).
 *
 * centre.y is deliberately never written -- the ROM writes only 0x20 and 0x28 of
 * that slot.  Nothing here READS it; vecXZSub receives the address, so
 * this reproduces the original's behaviour rather than relying on an
 * uninitialised value. */
void nmeUpdateFrog(Nme *o) {
    Vec3f dir;
    Vec3f centre;

    if (o->ai.instr.op == NME_OP_JUMP && o->ai.stepTime == 2) {
        sfxPlayAt(0x68, &o->actor.pos, 0x32, 0x8C);
    }
    if (o->actor.col->unk188 != 0) {
        if (o->actor.anim->seg != 7) {
            if (nmeAnimPassed(35.0f, o) != 0) {
                sfxPlayAt(0xDA, &o->actor.pos, 0x32, 0x80);
            }
            o->actor.vel.x = o->actor.vel.x * 0.6;
            o->actor.vel.z = o->actor.vel.z * 0.6;
        }
        if (o->ai.cooldown == 0) {
            if (boxContainsXZ(&o->ai.bounds.pos, &o->actor.pos) == 0) {
                centre.x = o->ai.bounds.pos.x + o->ai.bounds.size.x / 2.0f;
                centre.z = o->ai.bounds.pos.z + o->ai.bounds.size.z / 2.0f;
                vecXZSub(&dir, &centre, &o->actor.pos);
                o->actor.targetRot.y = angleWrap(atan2Table(dir.x, dir.z));
                nmeSetStep(o, 1, 0);
                o->ai.cooldown = 0x50;
            }
        }
    }
}

/* Per-frame update for a burrowing/charge behaviour.  Four independent blocks:
 *
 * 1. The unk26C timer.  "unk26C == 1 && unk278 == 0" then an else-if "unk26C
 *    >= 2" decrement: cc1 keeps $v1 (the loaded timer) live and hoists the
 *    else's "< 2" slti into both branch delay slots, which is why the ROM
 *    shows "slti $v0,$v1,0x2" twice with no separate reload.  "o->unk26C =
 *    0x14;" is a statement before the vec3AccScaled call -- reorg drops its
 *    "sw $v0" (v0 still holding 0x14) into the jal's delay slot.
 * 2. The acquire block: a distance test vec3Dist(&pos,&target) <= K, with
 *    the result-first operand order the ROM's "c.le.s $f0,$f2" demands.
 * 3. The unkDC->unk02 == 0xC facing block: subtract the global target Vec3f
 *    D_8029030C component-wise into a scratch Vec3f, then two atan2/asin-style
 *    angle computations.  The sqrt.s + NaN-path "jal func_801C4030" is cc1's
 *    own inline expansion of the declared sqrtf(); func_801C4030 is sqrtf's
 *    address, aliased in hardcoded_syms.txt, and is NOT a source-level call.
 * 4. The unkDC->unk02 == 3 && unk25C == 1 block.
 *
 * (Vec3f *)&o->unk058 is this object's own three scalar f32s 0x58/0x5C/0x60
 * (used as scalars in sibling nmeUpdateMalcom) handed to vec3AccScaled as a
 * Vec3f*. */
void nmeUpdateBovva(Nme *o) {
    Vec3f dir;

    if (o->ai.unk188 == 1 && o->ai.pause == 0) {
        if (o->actor.flags & 0x4000000) {
            o->ai.unk188 = 0x14;
            vec3AccScaled(&gBall.vel, &o->actor.vel, 3.0f);
        }
        if (o->ai.cooldown == 0) {
            o->ai.cooldown = 0x64;
            o->ai.unk188 = 0;
        }
        nmeMoveTo(o, &gBall.pos, 0.0f, 0x2001);
    } else if (o->ai.unk188 >= 2) {
        o->ai.unk188 = o->ai.unk188 - 1;
    }

    if (o->ai.attackTime == 0 && o->ai.cooldown == 0) {
        if (vec3Dist(&o->actor.pos, &gBall.pos) <= 130.0f) {
            o->ai.cooldown = 0x96;
            o->ai.unk188 = 1;
        }
    }

    if (o->actor.anim->seg == 0xC) {
        dir.x = o->actor.pos.x - gPlayerActor.pos.x;
        dir.y = o->actor.pos.y - gPlayerActor.pos.y;
        dir.z = o->actor.pos.z - gPlayerActor.pos.z;
        o->actor.targetRot.y = angleWrap(atan2Table(dir.x, dir.z));
        o->actor.targetRot.x = angleWrap(atan2Table(-dir.y, sqrtf(dir.x * dir.x + dir.z * dir.z)));
        o->actor.targetRot.z = 0.0f;
        actorSteerAngle(&o->actor, 1);
        actorSteerAngle(&o->actor, 0);
    }

    if (o->actor.anim->seg == 3 && o->ai.stepTime == 1) {
        sfxPlayAt(0x66, &o->actor.pos, 0x64, 0x80);
        bulletFire(&o->actor, BULLET_STING, 0);
        o->actor.targetRot.x = 0.0f;
    }
}

/* Larger reaction handler, four independent "if (unkDC->unk02 == K)" blocks
 * (K = 11, 5, 9, 10) each re-loading unkDC->unk02 -- NOT a switch -- plus a
 * final unkE4 == 0x17 block.
 *
 * unk2C8[0] is the enemy's first sound slot: its handle says whether the
 * effect is playing, and unk04 is counted down by 5 until <= 0, when
 * sfxSlotStop stops it.
 *
 * pos/vel field order is x, z, y: the .y assignment is last in source for
 * both (writing x,y,z scores 177/216).  flags
 * gets |= 0x80080000 in the unkE4 branch, &= ~0x80000 in its else.  The shared
 * literal 2 (unk25C == 2 and quakeStartAt's last arg) stays in one register. */
void nmeUpdateTracey(Nme *o) {
    Vec3f pos;
    Vec3f vel;

    if (o->actor.anim->seg == 11) {
        nmeMoveToXZ(o, &gPlayerActor.pos, 0.0f, 1);
    }
    if (o->actor.anim->seg == 5) {
        if (o->sfx[0].handle == 0) {
            sfxSlotStart(&o->sfx[0], 0x26, 0x64, &o->actor.pos, 0x80);
        }
        if (nmeAnimPassed(15.0f, o)) {
            sfxPlayAt(0x28, &o->actor.pos, 0x32, 0x80);
        } else if (nmeAnimPassed(47.0f, o)) {
            sfxPlayAt(0x28, &o->actor.pos, 0x32, 0x80);
        } else if (nmeAnimPassed(31.0f, o)) {
            sfxPlayAt(0x29, &o->actor.pos, 0x32, 0x80);
        } else if (nmeAnimPassed(63.0f, o)) {
            sfxPlayAt(0x29, &o->actor.pos, 0x32, 0x80);
        }
    } else {
        if (o->sfx[0].handle != 0) {
            o->sfx[0].level -= 5;
            if (o->sfx[0].level <= 0) {
                sfxSlotStop(&o->sfx[0]);
            }
        }
    }
    if (o->actor.anim->seg == 9) {
        if (nmeAnimPassed(122.0f, o)) {
            sfxPlayAt(0x28, &o->actor.pos, 0x64, 0x80);
        } else if (nmeAnimPassed(128.0f, o)) {
            sfxPlayAt(0x29, &o->actor.pos, 0x64, 0x80);
        }
    }
    if (o->actor.anim->seg == 10) {
        if (nmeAnimPassed(94.0f, o)) {
            sfxPlayAt(0x27, &o->actor.pos, 0x64, 0x80);
        } else if (nmeAnimPassed(105.0f, o)) {
            sfxPlayAt(0x27, &o->actor.pos, 0x64, 0x80);
        }
        if (gModeFrames & 1) {
            vecXZCopy(&pos, &o->actor.pos);
            pos.x = pos.x + (randInt(11) - 5);
            pos.z = pos.z + (randInt(11) - 5);
            pos.y = o->actor.pos.y + 25.0f;
            vel.x = randInt(5) - 2;
            vel.z = randInt(5) - 2;
            vel.y = 4.0f;
            pclSpawn(0x12, &pos, &vel, 0, 0);
        }
    }
    if (o->ai.instr.op == NME_OP_JUMP) {
        if (o->ai.stepTime == 2) {
            sfxPlayAt(0x7D, &o->actor.pos, 0x64, 0x80);
        }
        o->actor.flags |= 0x80080000;
        if (o->actor.col->unk188 != 0 && o->actor.col->unk189 == 0) {
            sfxPlayAt(0x2A, &o->actor.pos, 0xC8, 0x80);
            quakeStartAt(&o->actor.pos, 6, 2000.0f, 1000.0f, 1, 2);
            pclRing5(&o->actor.pos, -20.0f);
            nmeSpawnRing(&o->actor.pos, 0x14, -28.5f, 0.3f);
        }
    } else {
        o->actor.flags &= ~0x80000;
    }
}

/* The frame of a flying enemy with two looping sounds (its wings, slots 0 and
 * 1, played while animation 15, 13 or 9 runs and stopped otherwise).  On
 * opcode 9 it starts animation 9 when the step begins; on opcode 2 it turns,
 * starts animation 10 once its heading is within 0.4 of a quarter turn from
 * the target heading, and when that ends snaps to it and goes back to
 * animation 5.  Being hit (flag 0x04000000) tips it over for 70 frames.
 *
 * What the ROM decided:
 *  - Three pointers set in the prologue and used only by the opcode block
 *    (0x8019E334..0x8019E470): `c` is &o->ai ($s4, addiu), `p` a copy of the
 *    parameter ($s3, addu) and `in` the instruction at the head of `c` ($s5,
 *    addu from $s4).  The opcode is read as 0($s5), the step timer as
 *    0x178($s4), the actor's members as 0x88($s3); everything before and
 *    after goes through $s2.  They are src/game/nmeai.c's `c`, `in` and
 *    its parameter copy.  Through `o` alone the block is one base register
 *    (180/188 aligned); two views of one address in two registers are two
 *    variables.
 *  - Their declaration order is the prologue's order (c, p, in); with p
 *    first the two initialisers swap (186/188).
 *  - The first test is 0xE4($s2) whether it is spelled through `in` or
 *    through `o`: inside the first extended block cse rewrites a read through
 *    a copy back to the original.
 *  - ABS() of a double local: the comparison is distributed into both arms
 *    (two pooled 0.4, 0x8010AA60 and 0x8010AA68) and the call's first store
 *    is shared between them (bc1tl with `sw $zero,0x10($sp)` in the slot,
 *    bc1f / nop / the same store).  Written as if / else statements each arm
 *    keeps its own call (184 words).
 *  - 0x8010AA70 is 4.712389f, three quarters of a turn. */
void nmeUpdateCymon(Nme *o) {
    NmeAi *c = &o->ai;
    Nme *p = o;
    Instr *in = &c->instr;
    s32 fade;
    f64 d;

    if (in->op != NME_OP_FOLLOW_PLAYER) {
        o->actor.targetRot.z = 0.0f;
    }
    if (o->ai.attackTime == 2) {
        sfxPlayAt(0x58, &o->actor.pos, 0x64, 0x80);
    }
    if (o->actor.anim->seg == 15 || o->actor.anim->seg == 13 || o->actor.anim->seg == 9) {
        fade = (o->actor.anim->seg == 9) ? 0x96 : 0x78;
        if (o->sfx[0].handle == 0) {
            sfxSlotStart(&o->sfx[0], 0x59, 0x64, &o->actor.pos, fade);
            sfxSlotStart(&o->sfx[1], 0x5A, 0x64, &o->actor.pos, fade);
        }
    } else {
        sfxSlotStop(&o->sfx[0]);
        sfxSlotStop(&o->sfx[1]);
    }
    if (in->op == NME_OP_FOLLOW_PLAYER) {
        if (c->stepTime == 1) {
            animPlay(&p->actor, 9, 1, 0, 0.0f);
        }
    }
    if (in->op == NME_OP_TURN_TOWARD) {
        if (c->stepTime == 1) {
            d = angleDiff(p->actor.targetRot.y, p->actor.rot.y) - 1.570796327;
            if (ABS(d) < 0.4) {
                animPlay(&p->actor, 0xA, 0, 0, 0.0f);
            }
        }
        if (p->actor.anim->seg == 0xA) {
            if (p->actor.anim->ended == 0) {
                p->actor.targetRot.y = p->actor.rot.y;
            } else {
                p->actor.rot.y = p->actor.targetRot.y;
                eulerToQuat(&p->actor.orient, &p->actor.rot.x);
                animPlay(&p->actor, 5, 1, 0, 0.0f);
                animStep(&p->actor);
            }
        }
    }
    if ((o->actor.flags & 0x04000000) && o->ai.attackTime == 0) {
        o->ai.unk188 = 0x46;
        o->ai.pause = 0x46;
        o->actor.targetRot.x = 4.712389f;
        o->ai.flags |= NME_FLAG_KILLABLE;
        o->actor.anim->speed = 0.0f;
    }
    if (o->ai.unk188 > 0) {
        o->ai.unk188 = o->ai.unk188 - 1;
        if (o->ai.unk188 == 0xA) {
            o->actor.targetRot.x = 0.0f;
            o->ai.flags &= ~NME_FLAG_KILLABLE;
            o->actor.anim->speed = o->actor.anim->segs[o->actor.anim->seg].speed;
        }
    }
}

/* The frame of an enemy that grabs the ball: footstep and grunt sounds by
 * animation frame (a real switch: 15, 9, 10, 4 in the ROM's block order),
 * a wake-up when the player or the ball comes inside 100 while it idles
 * (animation 5), and, hit (flag 8) while it is not already down, a knock-back
 * that makes it drop the ball and restart its normal program at step 3.
 *
 * `if (unk174 != 0) unk174 = 0;` is the ROM's (lw / beqz / sw $zero at
 * 0x8019E754); the 100.0f is one load in $f20 for both distance tests. */
void nmeUpdateFumble(Nme *o) {
    if (o->actor.anim->seg == 6) {
        o->ai.flags |= NME_FLAG_KILLABLE;
    } else {
        o->ai.flags &= ~NME_FLAG_KILLABLE;
    }

    switch (o->actor.anim->seg) {
    case 15:
        if (nmeAnimPassed(69.0f, o)) {
            sfxPlayAt(0x38, &o->actor.pos, 0x64, 0x80);
        } else if (nmeAnimPassed(84.0f, o)) {
            sfxPlayAt(0x38, &o->actor.pos, 0x64, 0x80);
        }
        break;
    case 9:
        if (nmeAnimPassed(119.0f, o)) {
            sfxPlayAt(0x38, &o->actor.pos, 0x64, 0x80);
        } else if (nmeAnimPassed(123.0f, o)) {
            sfxPlayAt(0x38, &o->actor.pos, 0x64, 0x80);
        }
        break;
    case 10:
        if (nmeAnimPassed(87.0f, o)) {
            sfxPlayAt(0x7F, &o->actor.pos, 0x64, 0x80);
        }
        break;
    case 4:
        if (nmeAnimPassed(136.0f, o)) {
            sfxPlayAt(0x80, &o->actor.pos, 0x64, 0x80);
        }
        break;
    }

    if (o->actor.anim->seg == 5) {
        if (vec3Dist(&gPlayerActor.pos, &o->actor.pos) <= 100.0f ||
            vec3Dist(&gBall.pos, &o->actor.pos) <= 100.0f) {
            o->ai.stepLeft = 1;
        }
    } else if (o->actor.anim->seg == 15) {
        o->ai.unk188 = 0;
        o->ai.cooldown = 0;
    }

    if (o->actor.anim->seg == 9) {
        o->actor.flags |= 0x1000000;
    } else {
        o->actor.flags &= ~0x1000000;
    }

    if ((o->ai.flags & NME_FLAG_HIT) && o->ai.unk188 == 0) {
        o->actor.targetRot.y = o->actor.rot.y;
        actorAccelFacing(&o->actor, -3.0f, 20.0f);
        o->ai.unk188 = 1;
        o->ai.cooldown = 2000;
        if (o->ai.attackTime != 0) {
            o->ai.attackTime = 0;
        }
        if (gBallState.holder == o) {
            nmeReleaseBall();
            gBall.vel.y = 9.0f;
            actorPushAlongHeading(&o->actor, &gBall, 5.0f, 30.0f);
        }
        o->ai.program = o->ai.normal;
        nmeSetStep(o, 3, 1);
    }
}

/* The frame of the big enemy the pair of nmeUpdateBabySpk attends.  It leaves
 * footprints and dust while it is on the ground, throws something on frames
 * 135..146 of animation 12 (the thing is bulletFire's effect 13, given a
 * collision record and a size here), and lands from a jump (animation 8)
 * with a footprint, a shake and a ring of five puffs.  The ball hitting it
 * costs a hit point; at two left it knocks the ball away, sends records 1
 * and 2 off on step 1 and starts spinning (unk188 == 2) until it is 470 from
 * the middle, where it dies.
 *
 * What the ROM decided:
 *  - `step` is a local initialised at its declaration (see there).
 *  - `n`, the state read for the last block, is a variable of its own: the
 *    ROM keeps it in $s0 across sfxPlayAt for quakeStart's last
 *    argument.  Read twice from the record it is reloaded (one word long);
 *    with the loop counter reused it takes $s2, with `hp` 540/564.
 *  - The two stores written ahead of calls (unkD4->unk30 before
 *    sfxPlayAt, the flags before vecXZSub) are in those calls'
 *    delay slots.
 *  - The thrown thing's three sizes are one chained assignment (stores
 *    0x38, 0x74, 0x70 off one loaded pointer).
 *  - The particle's first two sizes are signed (lh), the other two unsigned.
 *  - The puff's velocity is scaled x then z; the ROM's loads come out z
 *    first. */
void nmeUpdateJoff(Nme *o) {
    Vec3f pos;
    Vec3f vel;
    s32 hp;
    s32 i;
    s32 n;
    f32 angle;
    /* A fifth of a turn, 2*pi/5 (0x3FA0D97C), added to `angle` once per puff
     * in the loop below.  That it is a local initialised here, and not a
     * literal at its one use, is where the ROM loads it: into $f24 in the
     * function's first block (0x8019E828), 300 instructions above the loop,
     * and as the FIRST entry of the function's pool (0x8010AA94, ahead of
     * the 4.0f the second statement uses).  loop.c hoists a constant to the
     * loop's own pre-header and no further.  Built:
     *   the literal in the loop      562 words, 504/564 aligned: loaded
     *                                inside the loop into $f2, $f24/$f25
     *                                not saved, frame 0x68
     *   the local assigned just      564 words, 548/564 aligned: $f24, but
     *   ahead of the loop            loaded in the pre-header, and the pool
     *                                entry is not the first
     * How the original wrote the initialiser (this literal, or an expression
     * the compiler folded to it) is not recoverable.  Landed on the driver's
     * reading of the contract: the variable is shown by the ROM, not by a
     * score. */
    f32 step = 1.2566371f;
    Pcl *pcl;
    Bullet *part;

    if (o->actor.stats->unk30 != 0) {
        o->actor.stats->unk30 = o->actor.stats->unk30 - 1;
    }

    if (o->actor.col->unk188 != 0 && o->actor.shadow->groundDist <= o->actor.radius + 4.0f) {
        o->actor.flags &= ~0x80000;
    } else {
        o->actor.flags |= 0x80000;
    }

    if (o->actor.anim->seg == 0xF) {
        if (nmeAnimPassed(33.0f, o) != 0) {
            sfxPlayAt(0xE, &o->actor.pos, 0x64, 0x80);
        } else if (nmeAnimPassed(43.0f, o) != 0) {
            sfxPlayAt(0xF, &o->actor.pos, 0x64, 0x80);
        }
    }

    if (o->actor.stats->unk09 != 0) {
        pos.x = 0.0f;
        pos.z = -55.0f;
        vec3RotateY(&pos, &pos, o->actor.rot.y);
        vecXZAddTo(&pos, &o->actor.pos);
        pos.y = o->actor.pos.y;
        waterWake(&pos, &o->actor.vel, 0, -7.5f, 5.0f, &D_801ED3E0);
        if ((o->actor.rotVel[1] != 0.0f && gModeFrames % 3 == 0) || gModeFrames % 10 == 0) {
            vel.x = randInt(5) - 2;
            vel.y = randInt(9) + 4;
            vel.z = randInt(5) - 2;
            pos.y = pos.y - 15.0f;
            pcl = pclSpawn(3, &pos, &vel, 0, 0);
            if (pcl != 0) {
                if (randInt(0xA) < 5) {
                    pcl->spr.flags |= 2;
                }
            }
        }
    }

    if (o->ai.unk188 != 2) {
        if (ABS(o->actor.rotVel[1]) < 0.05) {
            o->ai.pause = 0;
            o->actor.beh->steer[1] = 1;
            o->actor.rotVel[1] = 0.0f;
        }
    }

    if (o->actor.anim->seg == 0xC) {
        if (135.0f <= o->actor.anim->frame && o->actor.anim->frame <= 146.0f) {
            if (o->sfx[0].handle == 0) {
                sfxSlotStart(&o->sfx[0], 0xC, 0x64, &o->actor.pos, 0x80);
            }
            part = bulletFire(&o->actor, 0xD, 0);
            if (part != 0) {
                part->act.flags |= 8;
                part->sub[0].anim.life = 0xB;
                part->sub[0].anim.desc.life = 0xB;
                actorAllocParts(&part->act, 2);
                part->act.col->spheres[0].unk18 = part->act.col->spheres[0].unk1C = part->act.radius = D_801F0DA0;
            }
        }
    } else {
        if (o->sfx[0].handle != 0) {
            o->sfx[0].level = o->sfx[0].level - 5;
            if (o->sfx[0].level <= 0) {
                sfxSlotStop(&o->sfx[0]);
            }
        }
    }

    if (o->actor.anim->seg == 8 && o->actor.col->unk188 != 0 && o->actor.col->unk189 == 0) {
        sfxPlayAt(0xD, &o->actor.pos, 0xFF, 0x80);
        nmeSpawnRing(&o->actor.pos, 0x15, -o->actor.radius / 1.1, -0.7f);
        quakeStartAt(&o->actor.pos, 5, 5000.0f, 2500.0f, 1, 3);
        angle = (f32)randInt(6);
        for (i = 0; i < 5; i++) {
            pos.x = 25.0f;
            pos.z = 0.0f;
            vec3RotateY(&pos, &pos, angle);
            pos.y = -20.0f;
            vecXZCopy(&vel, &pos);
            vel.x *= 0.2;
            vel.z *= 0.2;
            vel.y = 0.0f;
            pos.x = pos.x + o->actor.pos.x;
            pos.y = pos.y + o->actor.pos.y;
            pos.z = pos.z + o->actor.pos.z;
            angle = angle + step;
            pcl = pclSpawn(0, &pos, &vel, 0, 0);
            if (pcl != 0) {
                if (i & 1) {
                    pcl->spr.flags |= 2;
                }
                pcl->spr.scaleX *= 2;
                pcl->spr.scaleY *= 2;
                pcl->spr.anim.desc.scaleEnd = pcl->spr.anim.desc.scaleEnd << 1;
                pcl->spr.anim.desc.scaleStart = pcl->spr.anim.desc.scaleStart << 1;
            }
        }
    }

    if ((o->actor.flags & 0x4000000) && o->ai.pause == 0 && gBall.col->unk188 == 0 &&
        gPlayer.deathTimer == 0 && (gBall.owner == NULL || gPlayer.unk23 != 0)) {
        o->actor.stats->unk30 = 0x14;
        sfxPlayAt(0x75, &o->actor.pos, 0x64, 0x46);
        hp = (s8)--o->actor.stats->health;
        if (hp == 2) {
            o->actor.flags &= ~0x19;
            vecXZSub(&pos, &gBall.pos, &o->actor.pos);
            vecXZNormalize(&pos);
            vecXZAccScaled(&gBall.pos, &pos, 2.0f);
            vecXZAccScaled(&gBall.vel, &pos, 2.0f);
            vecXZAccScaled(&o->actor.vel, &pos, -15.0f);
            o->actor.flags &= ~1;
            o->actor.beh->damping = 1.0f;
            o->actor.damping = 1.0f;
            o->ai.unk188 = hp;
            o->actor.beh->turnSpeed = 0.45f;
            o->ai.pause = 0x2710;
            o->ai.cooldown = 0x2710;
            nmeSetStep(&gNmes[1], 1, 1);
            gNmes[1].actor.flags |= 0x111;
            gNmes[1].ai.unk188 = 1;
            gNmes[1].actor.stats->unk08 = 0;
            nmeSetStep(&gNmes[2], 1, 1);
            gNmes[2].actor.flags |= 0x110;
            gNmes[2].ai.unk188 = 1;
            gNmes[2].ai.cooldown = 0x96;
        } else {
            o->ai.pause = 0x2710;
            if (gModeFrames & 1) {
                o->actor.rotVel[1] = 0.6f;
            } else {
                o->actor.rotVel[1] = -0.6f;
            }
            o->actor.beh->steer[1] = 0;
        }
    }

    n = o->ai.unk188;
    if (n == 2) {
        f32 len;
        o->actor.targetRot.y = o->actor.rot.y = angleWrap(o->actor.rot.y + 0.45);
        o->actor.vel.y = 0.0f;
        len = sqrtf(o->actor.pos.x * o->actor.pos.x + o->actor.pos.z * o->actor.pos.z);
        if (470.0f < len) {
            sfxPlayAt(0xD, &o->actor.pos, 0xFF, 0x80);
            quakeStart(6, 1000, 500, 1, n);
            o->actor.beh->damping = 0.9f;
            o->actor.beh->turnSpeed = 0.07f;
            nmeKill(o);
        }
    }
}

extern f32 D_8028FBCC;

/* The frame of the second rider on enemy record 0 (nmeUpdateKirk is the
 * first): until it is let go it sits on that record's second sphere.  It
 * first puts a point for the camera to look at, 70 above a spot pushed out
 * from the player towards itself, while that spot is inside 500 of the
 * middle.  Loose, it walks at the player or circles the ball, and jumps on
 * animation 7.  Hit by the ball going faster than 7 (or with flag 8) it
 * either gives up (playerSetState) or throws the player off and counts 250
 * frames down, at the end of which, hit again, it dies and sends record 2
 * off on step 0.
 *
 * What the ROM decided:
 *  - The look-at point is built x, z, y: with the y assignment last the
 *    ROM's schedule falls out (the x store ahead of the y load, the y
 *    difference `sub.s $f8,$f0,$f0`); x, y, z is 582/591 with the same
 *    words in another order.
 *  - Record 0's sphere, heading and animation, record 2's state, the
 *    camera's point and the player's velocity are members of the objects
 *    they lie in.
 *  - In the throw the player's velocity is doubled before unk70 and the
 *    flags are written: the first member of gPlayerActor the block names is
 *    the one cse keeps in a register (la 0x80290330 at 0x8019F5D8, the
 *    others absolute).  With unk70 first every access is absolute (582).
 *  - The heading is assigned in each of the four arms, angleWrap
 *    included; cross-jumping leaves one call (0x8019F7D0) and each arm
 *    computes straight into $f12.  With the angle in a local and one call
 *    behind the arms the two additions are merged as well (588 words).
 *  - `v.z = unkD0->unk04` is written ahead of `v.x = 0.0f`
 *    (0x8019F7E4); the other order is 590/591.
 *  - nmeSetStep's first argument at 0x8019F4D4 is &gNmes[2]. */
void nmeUpdateCancer(Nme *o) {
    Vec3f v;
    Vec3f dir;
    f32 dist;

    v.x = o->actor.pos.x;
    v.z = o->actor.pos.z;
    v.y = gPlayerActor.pos.y;
    dir.x = gPlayerActor.pos.x - v.x;
    dir.y = gPlayerActor.pos.y - v.y;
    dir.z = gPlayerActor.pos.z - v.z;
    vec3Normalize(&dir);
    dir.x = dir.x * gCamera.wantDist;
    dir.z = dir.z * gCamera.wantDist;
    vecXZAdd(&v, &gPlayerActor.pos, &dir);
    v.y = v.y + 70.0f;
    if (sqrtf(v.x * v.x + v.z * v.z) < 500.0f) {
        gCamera.mode = 1;
        gCamera.glideTo = v;
    }

    if (o->ai.unk188 == 0) {
        o->actor.anim->speed = gNmes[0].actor.anim->speed;
        if (nmeAnimPassed(14.0f, o) || nmeAnimPassed(31.0f, o) ||
            nmeAnimPassed(41.0f, o) || nmeAnimPassed(48.0f, o) ||
            nmeAnimPassed(58.0f, o) || nmeAnimPassed(68.0f, o) ||
            nmeAnimPassed(80.0f, o) || nmeAnimPassed(90.0f, o) ||
            nmeAnimPassed(100.0f, o)) {
            sfxPlayAt(0x10, &o->actor.pos, 0x64, 0x80);
        }
        o->actor.pos = gNmes[0].actor.col->spheres[1].unk00;
        o->actor.targetRot.y = o->actor.rot.y = gNmes[0].actor.rot.y;
        o->actor.anim->speed = 0.0f;
        o->actor.anim->frame = gNmes[0].actor.anim->frame;
        return;
    }

    if (o->actor.anim->seg == 15) {
        if (nmeAnimPassed(283.0f, o) || nmeAnimPassed(298.0f, o) ||
            nmeAnimPassed(311.0f, o) || nmeAnimPassed(326.0f, o)) {
            sfxPlayAt(0x10, &o->actor.pos, 0x64, 0x80);
        }
    }

    if (o->ai.unk188 >= 10) {
        o->actor.beh->turnSpeed = o->actor.beh->turnSpeed * 4.0f;
        actorSteerAngle(&o->actor, 2);
        o->actor.beh->turnSpeed = o->actor.beh->turnSpeed / 4.0f;
        o->ai.cooldown = 2;
        o->ai.unk188 = o->ai.unk188 - 1;
        if (o->ai.unk188 < 31) {
            o->actor.targetRot.z = 0.0f;
            o->actor.targetRot.x = 0.0f;
            if (o->ai.unk188 == 30) {
                o->actor.vel.y = 10.0f;
                o->actor.col->spheres[0].unk1C = o->actor.col->spheres[0].unk1C - 6.0f;
            }
            if (o->ai.unk188 == 9) {
                o->ai.unk188 = 1;
            }
            return;
        }
        if ((o->ai.flags & NME_FLAG_HIT) ||
            ((o->actor.flags & 0x04000000) && gBallState.kind == 1 && gBall.speed > 7.0f)) {
            nmeKill(o);
            gCamHeight = 300;
            nmeSetStep(&gNmes[2], 0, 1);
            gNmes[2].ai.unk188 = 2;
            gNmes[2].ai.attackTime = 0;
            gNmes[2].ai.cooldown = 0;
        }
        return;
    }

    o->actor.rot.x = 0.0f;
    if ((o->ai.flags & NME_FLAG_HIT) ||
        ((o->actor.flags & 0x04000000) && gBallState.kind == 1 && gBall.speed > 7.0f)) {
        if ((gPlayer.unk55C & 1) || o->actor.anim->seg != 15) {
            playerSetState(0x13);
        } else {
            o->ai.unk188 = 250;
            playerSetState(0x13);
            o->actor.targetRot.z = 3.141592654f;
            o->actor.targetRot.x = 0.4f;
            o->actor.vel.y = 10.0f;
            o->actor.col->spheres[0].unk1C = o->actor.col->spheres[0].unk1C + 6.0f;
            gPlayerActor.vel.x *= 2.0f;
            gPlayerActor.vel.z *= 2.0f;
            gPlayerActor.damping = D_8028FBCC;
            gPlayerActor.flags |= 0x01002000;
        }
    } else {
        if (o->ai.attackTime == 0) {
            if (o->actor.col->unk188 != 0 && o->actor.anim->seg == 15 && gBallState.state != 2) {
                if (vec3Dist(&o->actor.pos, &gPlayerActor.pos) < 100.0f &&
                    actorFacesActor(&o->actor, &gPlayerActor, 1.0f)) {
                    v.x = gPlayerActor.pos.x - o->actor.pos.x;
                    v.y = gPlayerActor.pos.y - o->actor.pos.y;
                    v.z = gPlayerActor.pos.z - o->actor.pos.z;
                    o->actor.targetRot.y = angleWrap(atan2Table(v.x, v.z));
                } else {
                    v.x = gBall.pos.x - o->actor.pos.x;
                    v.y = gBall.pos.y - o->actor.pos.y;
                    v.z = gBall.pos.z - o->actor.pos.z;
                    dist = vecXZDist(&gBall.pos, &o->actor.pos);
                    if (200.0f < dist) {
                        o->actor.targetRot.y = angleWrap(atan2Table(v.x, v.z) + 4.712388981);
                    } else if (dist < 100.0f) {
                        o->actor.targetRot.y = angleWrap(atan2Table(v.x, v.z) + 1.570796327);
                    } else {
                        o->actor.targetRot.y = angleWrap(atan2Table(v.x, v.z));
                    }
                }
                v.z = o->actor.beh->accel;
                v.x = 0.0f;
                vec3RotateY(&v, &v, o->actor.rot.y + 1.570796327);
                vecXZAddTo(&o->actor.vel, &v);
            }
        } else {
            o->actor.vel.x = o->actor.vel.x * 0.7;
            o->actor.vel.z = o->actor.vel.z * 0.7;
        }

        if (o->actor.anim->seg == 7) {
            if (o->actor.anim->frame < o->actor.anim->speed + 377.0f) {
                v.x = o->actor.pos.x - gBall.pos.x;
                v.y = o->actor.pos.y - gBall.pos.y;
                v.z = o->actor.pos.z - gBall.pos.z;
                o->actor.rot.x = angleWrap(atan2Table(v.y, sqrtf(v.x * v.x + v.z * v.z)) - 0.12);
                eulerToQuat(&o->actor.orient, &o->actor.rot.x);
            }
            if (358.0f <= o->actor.anim->frame) {
                if (o->actor.anim->frame <= 361.0f) {
                    o->actor.vel.y = 0.0f;
                }
            }
            if (o->ai.cooldown == 0) {
                if (358.0f <= o->actor.anim->frame && o->actor.anim->frame < o->actor.anim->speed + 358.0f) {
                    bulletFire(&o->actor, BULLET_CANCERCLAW, 0);
                    o->ai.cooldown = 0xA;
                }
            }
        }
    }

    actorCapGroundSpeed(&o->actor, o->actor.beh->moveSpeed);
}

/* The frame of an enemy that rides on enemy record 0 (gNmes[0]) until
 * it is let go: while unk188 is 0 it sits 8 below that record's third
 * collision sphere, faces the way it faces and plays its animation frame for
 * frame.  Loose (unk188 == 1) it waits to be picked up; otherwise it circles
 * 70 out from the player, climbing, until it is 250 above him, then drops,
 * and on landing leaves a footprint and shakes the camera.
 *
 * What the ROM decided:
 *  - Record 0's sphere, heading and animation are read as members of
 *    gNmes[0] (0x802997C0, 0x80299764, 0x802997C4).  As members each
 *    load stays behind the store before it and the animation pointer is
 *    loaded again for the second copy (lui/lw 0x802997C4 twice, 0x8019FA64
 *    and 0x8019FA78); declared as three globals of their own the loads float
 *    to the top of the block and one is shared (385/412 aligned, four words
 *    short).
 *  - The chained `unk84.y = unk78[1] = ...` stores 0x7C first.
 *  - The landing arm ends in its own `return`; so do the two braking arms. */
void nmeUpdateKirk(Nme *o) {
    Vec3f point;

    if (o->ai.unk188 == 0) {
        o->actor.pos = gNmes[0].actor.col->spheres[2].unk00;
        o->actor.pos.y -= 8.0f;
        o->actor.targetRot.y = o->actor.rot.y = gNmes[0].actor.rot.y;
        o->actor.anim->speed = gNmes[0].actor.anim->speed;
        o->actor.anim->frame = gNmes[0].actor.anim->frame;
        if (137.0f <= o->actor.anim->frame) {
            if (o->actor.anim->frame < gNmes[0].actor.anim->speed + 137.0f) {
                bulletFire(&o->actor, BULLET_BUBBLE1, 0);
            }
        }
        return;
    }

    if (450.0f < sqrtf(o->actor.pos.x * o->actor.pos.x + o->actor.pos.z * o->actor.pos.z)) {
        vecXZNormalize(&o->actor.pos);
        o->actor.pos.x = o->actor.pos.x * 450.0f;
        o->actor.pos.z = o->actor.pos.z * 450.0f;
    }

    if (o->actor.anim->seg == 15) {
        if (nmeAnimPassed(179.0f, o) != 0) {
            sfxPlayAt(0x11, &o->actor.pos, 0x64, 0x80);
        }
    }

    if (o->actor.anim->ended == 0xD) {
        if (D_801F19B8 != 0 && (D_801F19B8 >= 3 || randInt(0xA) < 7)) {
            if (D_801F19BC < 5) {
                bulletFire(&o->actor, BULLET_BUBBLE1, 0);
            }
        } else {
            bulletFire(&o->actor, BULLET_BUBBLE2, 0);
        }
        animPlay(&o->actor, 0xF, 1, 1, 0.0f);
    }

    if (o->ai.unk188 == 1) {
        o->actor.beh->accel = 0.05f;
        o->actor.beh->turnSpeed = 0.05f;
        if (o->ai.cooldown != 0) {
            return;
        }
        if (o->ai.unk188 != 0) {
            if (actorFacesActor(&o->actor, &gPlayerActor, 0.4f) == 0) {
                return;
            }
        }
        o->ai.pause = 0x1E;
        o->ai.cooldown = 0x96;
        o->actor.anim->loop = 0;
        animClearQueue(&o->actor);
        animPlay(&o->actor, 0xC, 0, 1, 0.0f);
        animPlay(&o->actor, 3, 0, 1, 0.0f);
        return;
    }

    o->actor.beh->accel = 1.0f;
    o->actor.beh->turnSpeed = 0.1f;
    if (o->ai.attackTime != 0) {
        if (o->actor.flags & 0x01000000) {
            if (o->actor.col->planes[0] != NULL) {
                sfxPlayAt(0xD, &o->actor.pos, 0xFF, 0x80);
                animPlay(&o->actor, 4, 0, 0, 0.0f);
                nmeSpawnRing(&o->actor.pos, 0x1E, -o->actor.radius / 1.1, -0.7f);
                quakeStartAt(&o->actor.pos, 5, 5000.0f, 2500.0f, 1, 3);
                o->ai.cooldown = 0x7D0;
                o->ai.attackTime = 0;
                o->ai.flags |= NME_FLAG_KILLABLE;
                o->actor.flags &= 0xFEF3FFFF;
                return;
            }
            if (o->ai.cooldown == 0) {
                o->actor.anim->loop = 0;
                animPlay(&o->actor, 0, 0, 1, 0.0f);
                if (o->actor.anim->seg == 0) {
                    o->actor.vel.y = o->actor.vel.y - 2.0f;
                }
                o->actor.vel.x = o->actor.vel.x * 0.8;
                o->actor.vel.z = o->actor.vel.z * 0.8;
                return;
            }
            o->actor.vel.x = o->actor.vel.x * 0.8;
            o->actor.vel.y = o->actor.vel.y * 0.8;
            o->actor.vel.z = o->actor.vel.z * 0.8;
            o->actor.targetRot.z = 0.0f;
            return;
        }
        point.x = 0.0f;
        point.z = 70.0f;
        vec3RotateY(&point, &point, (f32)o->ai.attackTime / 15.0f);
        vecXZAddTo(&point, &gPlayerActor.pos);
        nmeMoveToXZ(o, &point, 0.0f, 0x2001);
        o->actor.vel.y = o->actor.vel.y + 0.05;
        if (gPlayerActor.pos.y + 250.0f <= o->actor.pos.y) {
            if (100.0f < o->actor.shadow->groundDist) {
                o->ai.cooldown = 0x19;
                o->actor.flags |= 0x010C0000;
            }
        }
        return;
    }

    if (o->actor.anim->seg == 4) {
        o->actor.vel.x = o->actor.vel.y = o->actor.vel.z = 0.0f;
    } else if (o->actor.anim->seg == 0xA) {
        o->actor.vel.y = o->actor.vel.y * 0.7;
    }
    if (o->actor.anim->ended == 5) {
        animPlay(&o->actor, 0xA, 0, 0, 0.0f);
        animPlay(&o->actor, 0xF, 1, 1, 0.0f);
        o->actor.vel.y = 12.0f;
    }
    if (o->actor.anim->ended == 0xB) {
        o->ai.cooldown = 0;
    }
    if (o->ai.cooldown != 0) {
        return;
    }
    o->ai.attackTime = 1;
    o->ai.flags &= ~NME_FLAG_KILLABLE;
}


/* The frame of a shock-wave particle: once it has more than 20 frames behind
 * it, whoever stands on the ground inside its ring (between 7.5 and 10 times
 * its size out for the player, 7 and 10 for the ball) is thrown outwards and
 * up.  The player only when he can be (not riding, no cutscene).
 *
 * The distance is in $f22 across the calls, a variable.  The ball's 6.0f is
 * one load for the push and the lift (0x801A025C); the player's push is 8
 * over the distance, so his 6.0f has an entry of its own. */
void nmeRingPush(Footprint *p) {
    Vec3f dir;
    f32 d;

    if (p->alpha > 0x14) {
        if (gPlayerActor.col->unk188 != 0 && !(gPlayer.unk55C & 1) && gPlayerStats[21] == 0 && gPlayer.deathTimer == 0) {
            vecXZSub(&dir, &gPlayerActor.pos, &p->pos);
            d = sqrtf(dir.x * dir.x + dir.z * dir.z);
            if (d < p->size * 10.0f && p->size * 7.5 < d) {
                playerDamage(2, 1);
                vecXZAccScaled(&gPlayerActor.vel, &dir, 8.0f / d);
                gPlayerActor.flags |= 0x2000;
                gPlayerActor.vel.y = 6.0f;
            }
        }
        if (gBall.col->unk188 != 0) {
            vecXZSub(&dir, &gBall.pos, &p->pos);
            d = sqrtf(dir.x * dir.x + dir.z * dir.z);
            if (d < p->size * 10.0f && p->size * 7.0f < d) {
                vecXZAccScaled(&gBall.vel, &dir, 6.0f / d);
                gBall.vel.y = 6.0f;
            }
        }
    }
}

extern Texture *gTexBlastRing;

/* Leaves a footprint particle at `pos`: n frames long, raised by `a`, of size
 * `b`.  On level 13 it is kept at least 0.5 up.
 *
 * What the ROM decided:
 *  - The level is the member gGameState[0].level: its load stays behind the
 *    store of unk14.y (swc1 0x18 / lui / lb at 0x801A0350), which leaves the
 *    `li 0x96` for the branch's slot and the unk2F store to be annulled into
 *    the bc1fl.  A bare `s8` global floats above the store (99/105 aligned).
 *  - unk8A is a u8 and the quotient a float: the compare against
 *    2147483648.0f and the `or 0x80000000` are cc1's float -> unsigned
 *    conversion, not source.
 *  - n / 2 is a signed divide (srl 31 / addu / sra 1).
 *  - footprintInit returns a value (beqz $v0 at 0x801A0340);
 *    src/game/water.c declares it void and ignores it.
 *  - D_801ED3E0 is a Quat (an axis and an angle) of which the axis is copied
 *    as an aggregate, three words (0x801A03F4); src/game/water.c's
 *    waterWake takes the same three through its `Quat *` the same way. */
void nmeSpawnRing(Vec3f *pos, s32 n, f32 a, f32 b) {
    Footprint *p;

    p = jalloc(sizeof(Footprint), 1, "Footprnt");
    if (footprintInit(p, pos, NULL, n / 2 + 1, n, gTexBlastRing, 6, 0x800) != 0) {
        p->pos.y = p->pos.y + a;
        if (gGameState[0].level == 0xD) {
            if (p->pos.y < 0.5) {
                p->pos.y = 0.5f;
            }
        }
        p->alpha = 0x96;
        p->size = 0.0f;
        p->alphaTo = 0;
        p->alphaStep = p->alpha / (f32)n;
        p->normal = D_801ED3E0.xyz;
        p->sizeRate = b;
        footprintLink(p);
    }
}

/* Assembly in src/game/player.c; guesses from the calls here. */

/* Zeroes a vector through its address, as the header's vector macros do
 * theirs; this one is this file's.  Required at 0x801A0EDC: see
 * nmeUpdateRobot. */
#define VZERO(v) { (v)->x = (v)->y = (v)->z = 0.0f; }

/* The frame of the boss that carries three moving objects of the level: its
 * hands (objects 1 and 2, kept at its second and third spheres, offset
 * sideways by its scale) and a third (object 3).  It scales with its size as
 * nmeUpdateSpank's does (type 38's scale).  When the player has carried the
 * ball onto object 2 the fight ends: everything is stopped and the ball is
 * drawn to object 3, then the level's ending starts.  Otherwise it circles,
 * slams its hands (animations 11/12, `landed` when a hand meets its rest
 * height) and chases.  Anyone standing under a descending hand is squashed
 * (playerDie, ballDestroy).
 *
 * What the ROM decided:
 *  - platFind is called again for every member it is asked for: three
 *    calls for one chained zeroing of a velocity (0x801A057C..0x801A05B0),
 *    two for one comparison.  Only the three long blocks keep the result
 *    (`pl`, $s3).
 *  - VZERO(&gPlayerActor.vel) in the squash loop: the three stores are
 *    absolute (0x801A0EDC) while the flags beside them go through a hoisted
 *    register.  Written as members (x = y = z = 0.0f on the object) the
 *    velocity's address is formed off the flags' register and the stores go
 *    through it: 1091 words, 1074/1093 aligned.  This is the one site in the
 *    object where an address-taking macro is required.
 *  - VSUB / VADD / VEC_LEN, the header's, at the other eleven vector sites:
 *    written out as members all of them are byte-identical (CHOICE).
 *  - `landed = 1` is written behind quakeStartAt: the call's fifth argument
 *    is its own `li $v0,1` (0x801A0A3C).  Ahead of the call the argument is
 *    the variable's register.
 *  - The player's height is MAX(5.0f, y) and the hand's blend
 *    MAX(v.y, clip * t): v.y, just set to 0.0f, is what the ROM loads
 *    for the bound (lwc1 $f6,0x1C($sp) at 0x801A118C) and $f6 then serves
 *    the 0.0f of the next test and of nmeMoveToXZ's argument.
 *  - The camera's target is chosen by an if / else with a call in each arm,
 *    `count == 0` first: beqz with `addu $a0,$s0` in a plain slot
 *    (0x801A1014).  With the arms the other way round the slot is annulled
 *    (1092/1093); as a conditional expression the node pointer is loaded
 *    into $v0 (1090).
 *  - v's three stores at 0x801A116C are x, y, z in the source, then `t`.
 *  - gGameState[0].exitObj takes object 3 (see the member in include/game.h). */
void nmeUpdateRobot(Nme *o) {
    Vec3f v;
    Plat *pl;
    s32 i;
    s32 j;
    s32 landed;
    f32 d;
    f32 t;

    landed = 0;
    if (gModeFrames == 0) {
        D_801F01CC = 0;
    }
    if (D_801F01CC != 0 || (gBall.owner == &gPlayerActor && platFind(2)->act.pos.y < platFind(2)->halfExt.y + 10.0f)) {
        pl = platFind(3);
        VSUB(&v, &pl->act.pos, &gBall.pos);
        d = VEC_LEN(&v);
        if (D_801F01CC != 0) {
            platFind(1)->act.vel.x = platFind(1)->act.vel.y = platFind(1)->act.vel.z = 0.0f;
            platFind(2)->act.vel.x = platFind(2)->act.vel.y = platFind(2)->act.vel.z = 0.0f;
            platFind(3)->act.vel.x = platFind(3)->act.vel.y = platFind(3)->act.vel.z = 0.0f;
            o->actor.vel.x = o->actor.vel.y = o->actor.vel.z = 0.0f;
            vec3Normalize(&v);
            if (d < 5.0f || gExitWalkTimer != 0) {
                if (gExitWalkTimer == 0) {
                    gExitWalkTimer = 10000;
                    sfxPlayAt((s16)(randInt(4) + 0x10D), &gPlayerActor.pos, 0x64, 0x80);
                    gGameState[0].exitObj = pl;
                    playerLockInput(10000);
                    gPlayer.stateLock = 10000;
                    playerSetState(0x2B);
                    gPlayerActor.targetRot.y = angleWrap(gCamEye.rot.y + 3.141592654);
                    gGameState[0].exitReason = 2;
                    gBall.flags &= ~0x18;
                }
            } else {
                vec3AccScaled(&gBall.pos, &v, 5.0f);
            }
            return;
        }
        if (d < 50.0f) {
            D_801F01CC = 1;
            o->ai.cooldown = o->ai.pause = 0x7530;
            o->ai.unk188 = 1000;
            o->actor.anim->speed = 0.0f;
            platFind(1)->act.vel.x = platFind(1)->act.vel.y = platFind(1)->act.vel.z = 0.0f;
            platFind(2)->act.vel.x = platFind(2)->act.vel.y = platFind(2)->act.vel.z = 0.0f;
            platFind(3)->act.vel.x = platFind(3)->act.vel.y = platFind(3)->act.vel.z = 0.0f;
            o->actor.vel.x = o->actor.vel.y = o->actor.vel.z = 0.0f;
            playerLockInput(900);
            gPlayer.stateLock = 900;
        }
    }

    o->sfx[0].level = MAX(70.0, o->actor.scale.x * 100.0 / gNmeTypes[38].scale);
    o->sfx[0].pitch = (gNmeTypes[38].scale - o->actor.scale.x) * 200.0 + 128.0;

    pl = platFind(1);
    VSUB(&v, &o->actor.col->spheres[1].unk00, &o->actor.pos);
    vec3RotateY(&v, &v, -o->actor.rot.y);
    v.x += o->actor.scale.x * 170.0f / gNmeTypes[38].scale;
    v.z += o->actor.scale.x * -50.0f / gNmeTypes[38].scale;
    vec3RotateY(&v, &v, o->actor.rot.y);
    VADD(&pl->act.pos, &o->actor.pos, &v);
    pl->spin->angle = o->actor.rot;
    VSUB(&pl->act.vel, &pl->act.pos, &pl->act.prevPos);
    if (gModeFrames > 10 && o->actor.anim->speed != 0.0f) {
        if (pl->act.pos.y - pl->halfExt.y <= 0.0f && 0.0f < pl->act.prevPos.y - pl->halfExt.y) {
            sfxPlayAt(0x62, &pl->act.pos, 0xFF, 0x80);
            quakeStartAt(&pl->act.pos, 0xA, 1000.0f, 500.0f, 1, 0xE);
            landed = 1;
        } else if (0.0f <= pl->act.pos.y - pl->halfExt.y && pl->act.prevPos.y - pl->halfExt.y < 0.0f) {
            sfxPlayAt(0x79, &pl->act.pos, 0xFF, 0x3C);
        }
    }
    pl->act.scale = o->actor.scale;

    pl = platFind(2);
    VSUB(&v, &o->actor.col->spheres[2].unk00, &o->actor.pos);
    vec3RotateY(&v, &v, -o->actor.rot.y);
    v.x -= o->actor.scale.x * 170.0f / gNmeTypes[38].scale;
    v.z -= o->actor.scale.x * -50.0f / gNmeTypes[38].scale;
    vec3RotateY(&v, &v, o->actor.rot.y);
    VADD(&pl->act.pos, &o->actor.pos, &v);
    pl->spin->angle = o->actor.rot;
    VSUB(&pl->act.vel, &pl->act.pos, &pl->act.prevPos);
    if (gModeFrames > 10 && o->actor.anim->speed != 0.0f) {
        if (pl->act.pos.y - pl->halfExt.y <= 0.0f && 0.0f < pl->act.prevPos.y - pl->halfExt.y) {
            sfxPlayAt(0x62, &pl->act.pos, 0xFF, 0x80);
            quakeStartAt(&pl->act.pos, 0xA, 1000.0f, 500.0f, 1, 0xE);
            landed = 1;
        } else if (0.0f <= pl->act.pos.y - pl->halfExt.y && pl->act.prevPos.y - pl->halfExt.y < 0.0f) {
            sfxPlayAt(0x79, &pl->act.pos, 0xFF, 0x3C);
        }
    }
    pl->act.scale = o->actor.scale;

    if (gModeFrames == 0) {
        o->actor.col->spheres[0].unk18 = o->actor.col->spheres[0].unk1C = o->actor.beh->sphereRadius / 20.0f;
        D_801F01CC = 0;
        D_801F01C8 = 0;
        gCamEye.flags = 0;
        gCamEye.col->planes[0] = NULL;
        o->ai.unk18C = 3.0f;
        o->ai.unk188 = 0;
    }
    o->actor.scale.y = o->actor.scale.z = o->actor.scale.x = o->actor.col->spheres[0].unk18 / o->actor.beh->sphereRadius * gNmeTypes[38].scale;
    o->actor.shadow->size = o->actor.col->spheres[0].unk18 * 0.8;
    o->actor.beh->accel = o->actor.scale.x * 3.4 / gNmeTypes[38].scale;
    o->actor.beh->moveSpeed = o->actor.scale.x * 3.4 / gNmeTypes[38].scale;
    o->actor.pos.y = o->actor.scale.x * 250.0f / gNmeTypes[38].scale;
    o->actor.vel.y = 0.0f;
    o->actor.stats->unk08 = 0;

    if (gPlayerActor.col->unk188 != 0 && gPlayerActor.col->plats[2] != NULL && gPlayerActor.col->plats[2]->act.vel.y < 0.0f) {
        for (i = 0; i < 4; i++) {
            if (gPlayerActor.col->planes[i] != NULL && gPlayerActor.col->planes[i]->n.y < 0.0f) {
                playerDie(3);
                gPlayerActor.flags &= ~0x11;
                for (j = 0; j < 4; j++) {
                    gPlayerActor.col->planes[j] = NULL;
                }
                VZERO(&gPlayerActor.vel);
            }
        }
    }
    if (gPlayer.deathTimer != 0) {
        gPlayerActor.pos.y = MAX(5.0f, gPlayerActor.pos.y);
        gPlayerActor.vel.x = gPlayerActor.vel.y = gPlayerActor.vel.z = 0.0f;
        gPlayerActor.flags &= ~0x11;
    }
    if (gBall.col->unk188 != 0 && gBall.col->plats[2] != NULL && gBall.col->plats[2]->act.vel.y < 0.0f) {
        for (i = 0; i < 4; i++) {
            if (gBall.col->planes[i] != NULL && gBall.col->planes[i]->n.y < 0.0f) {
                ballDestroy();
            }
        }
    }

    if (200.0f < vecXZDist(&o->actor.pos, &gPlayerActor.pos)) {
        if (gBullets.count == 0) {
            camGlideFrom(&o->actor.pos);
        } else {
            camGlideFrom(&gBullets.sentinel.prev->act.pos);
        }
        gCamHeight = 20;
    } else {
        gCamHeight = 0;
    }

    pl = platFind(3);
    VSUB(&v, &o->actor.col->spheres[2].unk00, &o->actor.pos);
    vec3RotateY(&v, &v, -o->actor.rot.y);
    pl->act.alpha = 0;
    v.x -= 310.0f;
    v.y -= 180.0f;
    vec3RotateY(&v, &v, o->actor.rot.y);
    VADD(&pl->act.pos, &o->actor.pos, &v);

    if (o->ai.step == 0) {
        if (o->actor.anim->ended == 0) {
            v.x = 2000.0f;
            v.y = 0.0f;
            v.z = 2600.0f;
            t = (f32)(100 - gModeFrames) / 25.0;
            o->actor.anim->speed = MAX(v.y, o->actor.anim->segs[15].speed * t);
            o->actor.beh->accel *= t;
            o->actor.beh->moveSpeed *= t;
            if (0.0f < o->actor.beh->accel) {
                nmeMoveToXZ(o, &v, 0.0f, 2);
            }
        }
        if (o->ai.step == 0) {
            return;
        }
    }

    if (o->ai.unk188 == 0) {
        o->actor.anim->speed = o->actor.anim->segs[15].speed;
        o->actor.flags &= ~8;
        if (gModeFrames % 800 == 550) {
            o->actor.anim->loop = 0;
            animPlay(&o->actor, 10, 0, 1, 0.0f);
        }
        v.x = 0.0f;
        v.y = 0.0f;
        v.z = sRobotCircleRadius;
        vec3RotateY(&v, &v, o->ai.unk18C * o->actor.beh->moveSpeed / sRobotCircleRadius);
        v.z += 1600.0f;
        o->ai.unk18C += 1.0f;
        if (o->actor.anim->seg == 15) {
            nmeMoveToXZ(o, &v, 0.0f, 1);
        }
        if (nmeAnimPassed(43.0f, o)) {
            sfxPlayAt(0x77, &o->actor.pos, 0xFF, 0);
        }
        if (o->actor.anim->ended == 0xB) {
            animPlay(&o->actor, 0xB, 0, 0, 0.0f);
            bulletFire(&o->actor, BULLET_BOMB, 0);
            o->ai.target = o->actor.pos;
            sfxPlayAt(0x77, &o->actor.pos, 0xFF, 0);
        } else if (o->actor.anim->ended == 0xC) {
            o->ai.unk188 = 0x4B;
            animPlay(&o->actor, 0xF, 1, 0, 0.0f);
            o->actor.anim->speed = -o->actor.anim->speed * 2.0f;
        }
    } else if (o->ai.unk188 > 0) {
        if (D_801F01C8 != 0) {
            if (landed) {
                o->actor.anim->speed = 0.0f;
            }
            if (o->actor.anim->speed == 0.0f) {
                o->ai.unk188--;
                if (o->ai.unk188 == 0) {
                    D_801F01C8 = 0;
                    o->actor.anim->speed = o->actor.anim->segs[15].speed;
                    o->ai.unk188 = -1;
                }
                return;
            }
        }
        v.x = 0.0f;
        v.y = 0.0f;
        v.z = -sRobotCircleRadius;
        vec3RotateY(&v, &v, o->actor.rot.y);
        VADD(&v, &v, &o->actor.pos);
        nmeMoveToXZ(o, &v, 0.0f, 0x1002);
        o->actor.vel.x += o->actor.vel.x;
        o->actor.vel.y += o->actor.vel.y;
        o->actor.vel.z += o->actor.vel.z;
        o->ai.unk188--;
        if (o->ai.unk188 == 0) {
            D_801F01C8 = 1;
            o->ai.unk188 = 180;
        }
    } else {
        if (nmeMoveToXZ(o, &o->ai.target, 10.0f, 1)) {
            o->ai.unk188 = 0;
        }
    }
}


/* The frame of a boss that shrinks when it is hurt.  Its size (the last
 * sphere's radius) eases towards its target a step of at most 1 a frame and
 * drives its scale, its shadow and its height off the ground.  Then by
 * animation: 10 stops and braces; 5 sits buried until the ball hits it hard
 * enough (then it winds up, unk18C counting); 11 is the jump out and the
 * landing; 12 turns on the player and charges; 6 is the stunned state, in
 * which a hit costs a hit point and a quarter of its size and throws the
 * player off; 7 walks back to its hole; 9 chases the player until he is past
 * it or far enough away.
 *
 * What the ROM decided:
 *  - The scale is gNmeTypes[40].scale (see NmeType).
 *  - The easing step is MIN(MAX(-1.0f, d / 4.0f), 1.0f) added in one
 *    statement: three comparisons, the lower bound tested again in the arm
 *    where the upper one holds (0x801A15B0, 0x801A15C8, 0x801A15D8).
 *  - The two flag clears at 0x801A1768 and the two sets at 0x801A1C04 are two
 *    statements each (two `and`s, two `or`s with their own masks).
 *  - Three chained zeroings of the velocity (stores 0x60, 0x5C, 0x58).
 *  - The heading of the charge is stored ahead of vecXZAccScaled, in its
 *    delay slot; the angle is a variable ($f20 across three calls).
 *  - The animation is read again at each test of the second chain; a local
 *    holding it is byte-identical.  The registers that keep 1, 6 and 9
 *    across calls ($s3, $s2, $s0) are cse's: a value just compared equal to
 *    a constant stands in for it later (sw $s3,0x26C at 0x801A1E90).
 *  - v.y is not written before vecXZDist (a distance in x and z)
 *    reads the vector in the last arm; the ROM stores 0x18 and 0x20 only. */
void nmeUpdateSpank(Nme *o) {
    Vec3f v;
    f32 d;

    if (o->actor.col->spheres[7].unk1C != o->actor.col->spheres[7].unk18) {
        o->actor.col->spheres[7].unk18 = o->actor.col->spheres[7].unk18 + MIN(MAX(-1.0f, (o->actor.col->spheres[7].unk1C - o->actor.col->spheres[7].unk18) / 4.0f), 1.0f);
    }
    if (gModeFrames == 1) {
        o->actor.col->spheres[7].unk18 = o->actor.col->spheres[7].unk1C = o->actor.beh->sphereRadius / 2.0f;
    }
    o->ai.target.y = (gNmeTypes[40].scale - o->actor.scale.y) * 35.0f / 0.04;
    o->actor.scale.y = o->actor.scale.z = o->actor.scale.x = o->actor.col->spheres[7].unk18 / o->actor.beh->sphereRadius * gNmeTypes[40].scale;
    o->actor.shadow->size = o->actor.col->spheres[7].unk18 * 0.8;
    o->actor.col->spheres[1].unk1C = o->actor.col->spheres[7].unk1C * 20.0f / o->actor.beh->sphereRadius;
    if (o->actor.stats->unk30 != 0) {
        o->actor.stats->unk30 = o->actor.stats->unk30 - 1;
    }
    if (gModeFrames % 50 == 0) {
        if (randInt(20) < 5) {
            sfxPlayAt((s16)(randInt(2) + 0x73), &o->actor.pos, 0x64, 0x80);
        }
    }
    o->actor.flags &= ~0x1000000;
    o->actor.flags &= ~0x180000;
    if (o->actor.anim->seg == 8) {
        if (nmeAnimPassed(172.0f, o)) {
            sfxPlayAt(0x52, &o->actor.pos, 0x96, 0x80);
        }
    }

    if (o->actor.anim->seg == 10) {
        o->actor.vel.x = o->actor.vel.y = o->actor.vel.z = 0.0f;
        actorAccelForward(&o->actor, 2.0f, 20.0f);
    } else if (o->actor.anim->seg == 5) {
        o->actor.pos.y = (gNmeTypes[40].scale - o->actor.scale.y) * 35.0f / 0.04;
        if (nmeAnimPassed(67.0f, o) || nmeAnimPassed(79.0f, o)) {
            sfxPlayAt(0x50, &o->actor.pos, 0x32, 0x80);
        }
        o->actor.vel.y = 0.0f;
        o->actor.flags &= ~0x11;
        o->actor.col->unk188 = 0;
        o->actor.col->planes[0] = NULL;
        if (o->ai.unk18C == 0.0f && (o->actor.flags & 0x4000000)) {
            if (D_801F01E0 < sqrtf(gBall.vel.x * gBall.vel.x + gBall.vel.y * gBall.vel.y + gBall.vel.z * gBall.vel.z)) {
                if (gBall.owner == NULL || gPlayer.unk23 != 0) {
                    sfxPlayAt(0x75, &o->actor.pos, 0x64, 0x80);
                    o->ai.cooldown = -300;
                    o->actor.anim->loop = 0;
                    o->ai.unk18C = D_801F01DC;
                    animPlay(&o->actor, 0xB, 0, 0, 0.0f);
                    o->actor.anim->speed = 0.0f;
                    o->actor.anim->frame = 103.0f;
                }
            }
        }
    } else if (o->actor.anim->seg == 0xB) {
        if (o->ai.unk18C <= 15.0f) {
            o->actor.flags |= 0x1000000;
            if (o->ai.unk18C == 15.0f) {
                o->actor.vel.y = D_801F01E4;
                o->actor.vel.z = D_801F01E8;
                o->actor.anim->frame = 113.2f;
                o->ai.unk18C = 1.0f;
                o->actor.flags |= 1;
                o->actor.col->spheres[0].unk1C = o->actor.col->spheres[7].unk1C * 25.0f / o->actor.beh->sphereRadius;
            }
            if (o->actor.vel.y < 0.0f) {
                o->actor.flags |= 0x10;
            }
            if (nmeAnimPassed(116.0f, o)) {
                sfxPlayAt(0x52, &o->actor.pos, 0xFF, 0x80);
                quakeStartAt(&o->actor.pos, 0xA, 2000.0f, 1000.0f, 1, 2);
                pclRing5(&o->actor.pos, -25.0f);
            }
            if (o->actor.col->unk188 != 0 && (o->actor.flags & 0x10)) {
                o->actor.anim->speed = o->actor.anim->segs[11].speed;
                animPlay(&o->actor, 6, 1, 1, 0.0f);
                o->ai.unk18C = 0.0f;
            }
        } else {
            d = MIN(o->ai.unk18C / D_801F01D8, D_801F01D4);
            o->ai.unk18C = o->ai.unk18C - 1.0f;
            o->actor.anim->frame += d;
            if (106.0f < o->actor.anim->frame) {
                sfxPlayAt(0x50, &o->actor.pos, 0x32, 0x80);
                o->actor.anim->frame -= 3.0f;
            }
        }
    } else {
        o->actor.flags |= 0x11;
        if (o->actor.anim->seg == 1) {
            o->actor.col->spheres[0].unk1C = o->actor.col->spheres[7].unk1C * 32.0f / o->actor.beh->sphereRadius;
        } else if (o->actor.anim->seg == 0xC) {
            o->actor.flags |= 0x1000000;
            o->actor.flags |= 0x180000;
            vecXZSub(&v, &gPlayerActor.pos, &o->actor.col->spheres[1].unk00);
            d = angleWrap(atan2Table(v.x, v.z));
            if (angleDist(o->actor.rot.y, d) < 1.570796327) {
                vecXZNormalize(&v);
                o->actor.targetRot.y = d;
                vecXZAccScaled(&o->actor.vel, &v, 2.0f);
                vec3Normalize(&o->actor.vel);
                o->actor.vel.x = o->actor.vel.x * (o->actor.speed + o->actor.beh->accel * 1.1);
                o->actor.vel.y = o->actor.vel.y * (o->actor.speed + o->actor.beh->accel * 1.1);
                o->actor.vel.z = o->actor.vel.z * (o->actor.speed + o->actor.beh->accel * 1.1);
            } else {
                actorAccelForward(&o->actor, o->actor.beh->accel, 30.0f);
            }
            if (185.0f <= o->actor.anim->frame && o->actor.anim->frame < o->actor.anim->speed + 185.0f) {
                sfxPlayAt(0x52, &o->actor.pos, 0xFF, 0x80);
                quakeStartAt(&o->actor.pos, 0xA, 2000.0f, 1000.0f, 1, 2);
                pclRing5(&o->actor.pos, -25.0f);
            }
        } else if (o->actor.anim->seg == 6) {
            o->ai.unk188 = o->ai.unk188 + 1;
            if (o->ai.unk188 == 0x50) {
                o->ai.unk188 = 0;
                animClearQueue(&o->actor);
                o->ai.program = o->ai.normal;
                nmeSetStep(o, 1, 1);
                nmeStartHelperAttacks();
            }
            if (o->ai.flags & NME_FLAG_HIT) {
                sfxPlayAt(0x75, &o->actor.pos, 0x64, 0x80);
                o->actor.stats->health--;
                o->actor.col->spheres[7].unk1C -= o->actor.beh->sphereRadius / 4.0f;
                o->actor.stats->unk30 = 0x14;
                if ((s8)o->actor.stats->health == 0) {
                    nmeKill(o);
                    o->ai.unk188 = 1;
                } else {
                    o->ai.unk188 = 0;
                    o->ai.program = o->ai.normal;
                    animPlay(&o->actor, 4, 0, 0, 0.0f);
                    nmeSetStep(o, 1, 1);
                    gPlayerActor.vel.y = 7.0f;
                    gPlayerActor.vel.z = 6.0f;
                    gPlayerActor.flags |= 0x1002000;
                    gPlayerActor.damping = D_8028FBCC;
                    nmeStartHelperAttacks();
                }
            }
        } else if (o->actor.anim->seg == 7) {
            o->actor.flags &= ~0x10;
            o->actor.col->unk188 = 0;
            o->actor.col->planes[0] = NULL;
            o->actor.targetRot.y = 0.0f;
            v.x = o->ai.target.x - o->actor.pos.x;
            v.y = o->ai.target.y - o->actor.pos.y;
            v.z = o->ai.target.z - o->actor.pos.z;
            d = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
            D_801F01D0 = (gNmeTypes[40].scale - o->actor.scale.x) * 30.0f + 4.0f;
            if (d <= D_801F01D0) {
                o->actor.vel.x = o->actor.vel.y = o->actor.vel.z = 0.0f;
                o->actor.pos = o->ai.target;
                if (o->actor.anim->ended != 0) {
                    o->ai.stepLeft = 1;
                }
            } else {
                o->actor.vel.x = o->actor.vel.y = o->actor.vel.z = 0.0f;
                vec3AccScaled(&o->actor.pos, &v, D_801F01D0 / d);
            }
        } else if (o->actor.anim->seg == 9) {
            if (nmeAnimPassed(32.0f, o)) {
                sfxPlayAt(0x52, &o->actor.pos, 0x32, 0x80);
            }
            o->actor.flags |= 0x1000000;
            if (o->ai.instr.op != NME_OP_FOLLOW_PLAYER) {
                nmeMoveToXZ(o, &gPlayerActor.pos, 0.0f, 1);
            }
            v.x = 0.0f;
            v.z = 140.0f;
            if (gPlayerActor.pos.z < o->ai.target.z - 10.0f ||
                (o->ai.stepTime > 30 && -100.0f < o->actor.pos.z && o->ai.step != 6 && 180.0f < vecXZDist(&v, &o->actor.pos))) {
                o->actor.anim->loop = 0;
                animClearQueue(&o->actor);
                animPlay(&o->actor, 0xD, 0, 1, 0.0f);
                animPlay(&o->actor, 0xF, 1, 1, 0.0f);
                nmeSetStep(o, 6, 1);
            }
        }
    }
}

/* The frame of one of a pair of enemies (records 1 and 2 of gNmes; the
 * other of the pair is record 3 - unkD4->unk02).  Whichever of them the ball
 * (gBall.owner) is with runs its normal program from step 1 and hands
 * over after a while; the other chases the ball (nmeMoveToXZ), and when its
 * animation 10 ends it sends its partner off on step 4.  Flag 8 of unk198
 * knocks the holder down (the ball is thrown, actorPushAlongHeading) or stuns the
 * other; animation 6 is the stunned state with stars over the head
 * (nmeSpinParticles) and a countdown in unk18C.
 *
 * What the ROM decided:
 *  - &gNmes[i].ai.normal at 0x801A23BC is (gNmes + i*0x300) +
 *    0x130, which is what decided NmeAi's nesting (see the type): 443/445
 *    with the table a direct member of the record.
 *  - The partner's index is assigned in two statements in all three blocks:
 *    the byte is loaded into the variable's own register ($v1) and then
 *    subtracted from 3 (lb $v1 / li $v0,3 / subu $v1,$v0,$v1).  Written
 *    `i = 3 - o->actor.unkD4->unk02` the 3 takes $v1 and the byte $v0
 *    (429/445 aligned, one word short).
 *  - The partner is gNmes[i] at every use; the record's address goes
 *    into a register only for the comparison and the calls.
 *  - 0x801A2648 passes the ball as `&gBall`, formed from the member
 *    address cse already holds (addiu $a1,$s2,-0x2C). */
void nmeUpdateBabySpk(Nme *o) {
    Vec3f pos;

    if (gModeFrames == 1) {
        o->ai.effectTime[NME_EFFECT_FROG] = 10000;
        o->ai.unk188 = o->actor.stats->enemyIndex;
    }
    if (o->ai.effectTime[NME_EFFECT_FROG] != 0) {
        return;
    }
    if (gModeFrames < 500) {
        if (o->ai.instr.op == NME_OP_FOLLOW_PLAYER) {
            o->ai.stepLeft = 1;
        }
    }
    if (gModeFrames % 50 == 0) {
        if (randInt(20) < 5) {
            sfxPlayAt((s16)(randInt(2) + 0x4E), &o->actor.pos, 0x64, 0x80);
        }
    }
    if (o->ai.attackTime != 0 && o->ai.instr.op == NME_OP_PLAY_ANIM && o->ai.stepLeft == -1 && o->actor.anim->loop != 0) {
        o->actor.anim->loop = 0;
        if (o->actor.anim->qLen == 0) {
            animPlay(&o->actor, 9, 1, 1, 0.0f);
        }
    }
    if (o->ai.cooldown < 2) {
        if (func_8015C4C8()) {
            o->ai.cooldown = 2;
        }
    }
    if (o->actor.anim->seg == 10) {
        if (gBall.owner != &o->actor) {
            if ((o->actor.anim->speed + 75.0f) >= o->actor.anim->frame) {
                s32 i = o->actor.stats->enemyIndex;
                i = 3 - i;
                gNmes[i].ai.unk188 = 1;
                gNmes[i].ai.cooldown = 0x46;
                if (&gNmes[i].actor == gBall.owner) {
                    gNmes[i].ai.program = gNmes[i].ai.normal;
                    nmeSetStep(&gNmes[i], 4, 1);
                }
                nmeGrab(o, &D_801ED3C4, 2, 0x20080);
            }
        }
        actorAccelForward(&o->actor, o->actor.beh->accel, o->actor.beh->moveSpeed);
        o->actor.col->spheres[1].unk1C = 0.0f;
    } else {
        o->actor.col->spheres[1].unk1C = 15.0f;
    }
    if (gBall.owner == &o->actor) {
        if (o->ai.cooldown == 0x10) {
            o->ai.program = o->ai.normal;
            nmeSetStep(o, 1, 1);
        } else {
            if ((f32)o->ai.stepTime >= D_801F01EC) {
                if (randInt(5) == 0) {
                    o->actor.anim->loop = 0;
                    animClearQueue(&o->actor);
                    o->ai.pause = 0x50;
                    animPlay(&o->actor, 0xC, 0, 1, 0.0f);
                    animPlay(&o->actor, 0, 0, 1, 0.0f);
                    animPlay(&o->actor, 9, 1, 1, 0.0f);
                    {
                        s32 i = o->actor.stats->enemyIndex;
                        i = 3 - i;
                        o->ai.unk188 = 0;
                        gNmes[i].ai.unk188 = 0;
                    }
                    o->ai.program = o->ai.normal;
                    nmeSetStep(o, 1, 1);
                    o->ai.cooldown = 0x46;
                    o->ai.pause = 2;
                }
            }
        }
    } else {
        if (o->ai.unk188 == 1) {
            if (o->ai.pause == 0) {
                nmeMoveToXZ(o, &gBall.pos, 0, 1);
            }
        } else if (o->ai.instr.op == NME_OP_ANIM_DUST) {
            o->ai.program = o->ai.normal;
            nmeSetStep(o, 1, 1);
        }
    }
    if ((o->ai.flags & NME_FLAG_HIT) && o->actor.anim->seg != 6 && o->actor.anim->seg != 4) {
        if (gBall.owner == &o->actor) {
            s32 i = o->actor.stats->enemyIndex;
            i = 3 - i;
            o->ai.unk188 = 0;
            gNmes[i].ai.unk188 = 0;
            nmeReleaseBall();
            if (gNmes[i].ai.attackTime == 0) {
                nmeSetStep(&gNmes[i], 1, 1);
            }
            gBall.vel.y = 7.0f;
            actorPushAlongHeading(&o->actor, &gBall, -3.0f, 30.0f);
        } else {
            o->ai.cooldown = 0xAA;
            animClearQueue(&o->actor);
            o->actor.anim->loop = 0;
            animPlay(&o->actor, 0xB, 0, 0, 0.0f);
            animPlay(&o->actor, 6, 1, 1, 0.0f);
            animPlay(&o->actor, 1, 0, 1, 0.0f);
            o->ai.unk18C = 100.0f;
        }
    }
    if (o->actor.anim->seg == 0xB || o->actor.anim->seg == 1 || o->actor.anim->seg == 6) {
        if (o->actor.anim->ended == 2) {
            animPlay(&o->actor, 9, 1, 0, 0.0f);
        }
        o->ai.pause = 2;
    } else if (o->actor.anim->seg == 0xC) {
        if (o->actor.anim->frame > 88.0f) {
            if (gBallState.state != 2) {
                gBall.owner = 0;
                gBallState.holder = 0;
                sfxPlayAt(0x51, &o->actor.pos, 0x96, 0x80);
                ballDestroy();
            }
        }
    }
    if (o->actor.anim->seg == 6) {
        pos.x = 0.0f;
        pos.z = -12.0f;
        vec3RotateY(&pos, &pos, o->actor.rot.y);
        vecXZAddTo(&pos, &o->actor.pos);
        pos.y = o->actor.pos.y + 5.0f;
        nmeSpinParticles(&pos);
        if (o->ai.unk18C != 0.0f) {
            o->ai.unk18C = o->ai.unk18C - 1.0f;
            if (o->ai.unk18C == 0.0f) {
                o->actor.anim->loop = 0;
            }
        }
        if (o->ai.flags & NME_FLAG_HIT) {
            if (o->ai.attackTime != 0) {
                nmeEndAttack(o);
                nmeSetStep(o, o->ai.step, 0);
            }
            animPlay(&o->actor, 4, 0, 0, 0.0f);
            animPlay(&o->actor, 6, 1, 1, 0.0f);
            animPlay(&o->actor, 1, 0, 1, 0.0f);
            o->ai.unk18C = 200.0f;
        }
    }
}

/* Two givs, and they are what the source shape has to produce: the field
 * accesses go through the symbol indexed by i*0x300 ($s0), while &arr[i] gets
 * its own walking pointer ($s1).  That is the array-form/pointer-form split in
 * tools/MATCHING_GUIDE.md -- writing gNmes[i] for the fields and taking
 * &gNmes[i] for the calls gives exactly the ROM's pair. */
static void nmeStartHelperAttacks(void) {
    s32 i;

    for (i = 1; i < 3; i++) {
        if (gNmes[i].ai.attackTime == 0) {
            nmeStartAttack(&gNmes[i]);
            nmeSetStep(&gNmes[i], 2, 1);
            gNmes[i].ai.stepLeft = 300;
        }
    }
}

/* "does [x, x + len) contain start". The ROM's single nop after each FP
 * compare is the game assembler's hazard rule, not something the C controls.
 *
 * Non-static __inline: the function is at its own address (src/game/game.c
 * and src/game/levelcode.c call it, and nmeUpdateRobot above its definition)
 * and open-coded three times in nmeUpdateEvilGlove, at 0x801A32AC, 0x801A3BFC and
 * 0x801A3C4C (c.le.s / add.s / c.lt.s into a 0/1 in $v1). */
__inline s32 nmeAnimPassed(f32 x, Nme *o) {
    ActAnim *s = o->actor.anim;

    if ((x <= s->frame) && (s->frame < (x + s->speed))) {
        return 1;
    }
    return 0;
}

/* "gModeFrames % 10 == 0" and not "== gModeFrames / 10 * 10": the ROM's
 * "bne $a0, $v0" with no subtract is combine folding "(x - y) == 0" into
 * "x == y", which is what the remainder spelling gives.  The sibling
 * nmeUpdateBat below keeps its "subu" because the remainder is compared
 * against something other than zero -- the two together are what fix the
 * spelling. */
void nmeUpdateReggie(Nme *o) {
    if (o->actor.anim->seg == 15) {
        if (gModeFrames % 10 == 0) {
            sfxPlayAt(0x44, &o->actor.pos, 0x32, 0x80);
        }
    }
}

/* nmeUpdateEvilGlove reads three of the first step records of the first node of
 * the list at 0x801F9628 (CameoList, include/cameo.h), halfwords at +2 and
 * +8. */

/* The actor at 0x801FA840, as src/game/levelcode.c has it (its "spring.ndo";
 * here the bomb of level 0x12). */
extern f32 gGravity;
/* Assembly in src/game/collect.c; from the call at 0x801A2AE4, whose third
 * argument is the 0.2f also stored into the enemy (mfc1 $a2). */
void powerUpLoadModel(Actor *a, s32 kind, f32 scale);
/* Defined lower in this file; both take or return what default promotions
 * would change. */
static void nmeTrailParticles(Nme *o, Vec3f *vel);

/* The frame of the boss type that six levels share (0xD, 0xE, 0x12, 0x17,
 * 0x21, 0x26 in the switch at the end) and of the set pieces of three more:
 *  - level 0x26 carries a second model on gPlayer.unk3C0, started on
 *    frame 0 and dropped when the boss dies;
 *  - level 0x27 trails two particles a frame (nmeTrailParticles);
 *  - level 0x28 flies: it banks through actorAccelFacing with the axis table
 *    gEulerOrder turned for the call, keeps its last two positions for the
 *    smoke it leaves (bulletSpawnScaled), and when the tenth entry of the list
 *    at 0x801F9628 comes up and it is above 270 runs a 0x4E-frame countdown
 *    that shakes enemy 0 in three bursts and sounds 0x94/0x95, 0x152 and
 *    0x153;
 *  - level 0x12 has a bomb (D_801FA840) that goes off on frame D_801F01F8;
 *    from then on the boss grows to type 42's scale and bobs on it, the
 *    bomb's z scale a decaying sine.
 * Common to all: the sounds of animations 4, 6 and 2, death in animation 6
 * state 7, and what it fires in animation 0.
 *
 * What the ROM decided:
 *  - The bob's amplitude is MAX(D_801F01F8 + 0x82 - gModeFrames, 15): the
 *    ROM takes 0x82 from the frame and that from the start
 *    (addiu -0x82 / subu at 0x801A3794), which is what fold's `associate`
 *    makes of (a + c) - b.  Written a - (b - c) it is addiu a,0x82 / subu
 *    (1442 of 1458 in the scratch harness, where the function's last fifteen
 *    pool loads are 4 bytes off until it is linked).
 *  - MAX with the expression FIRST: it is then a MAX_EXPR (slti / beqz /
 *    li 15 at 0x801A379C) and the product behind it one multiply.
 *    MAX(15, expr) stays a conditional and the multiply is distributed over
 *    its arms (1500 words).
 *  - ABS() of the whole product: three calls of sineWave
 *    (0x801A377C, 0x801A37E0, 0x801A3838).
 *  - `v.x = v.z = 0.0f` chained ahead of the bob's second
 *    sineWave: the zero is in $f20 and serves D_801FA840.rot.y behind
 *    the call (0x801A38D0, 0x801A3910).  As two statements each is a
 *    `sw $zero` (1429).  The store to unk78.y follows the one to unk78.z in
 *    the source (1448 the other way round).
 *  - `o->actor.unk34.y > o->actor.unk40.y`, the new height first: $f4 and
 *    $f0 at 0x801A3944 (1455 as unk40.y < unk34.y).
 *  - In animation 0 the effect's flag is cleared AHEAD of its two byte
 *    stores: the ROM loads the flags again in case 0x17 (0x801A3D00), which
 *    it does because a byte store through a pointer empties cse's table;
 *    sched then moves the bytes up (1433 with them first).
 *  - The inner switch's cases are laid out 0x17, 0xE, 0x12/0x26
 *    (0x801A3D00, 0x801A3D58, 0x801A3D68) and the outer's 0xE.. ahead of
 *    0xD/0x21.
 *  - `sEvilGloveAnim2Count++ > 10` in the test (1455 with the increment a statement of
 *    its own); platFind(1) once per use, as in nmeUpdateRobot, with a
 *    local where the result is both tested and passed on (1442 with two
 *    calls).
 *  - Three scale stores to the bomb, not a chain (1456).
 *  - CHOICE, byte-identical alternatives: the two flag statements on the
 *    bomb as one expression; `unk84.y = unk78.y = 0.0f` as a chain; v's
 *    stores at 0x801A2BE4 are x, z, y in the ROM under either source order;
 *    an `else` round the particle behind the death block's return.
 *  - CHOICE: 11.0 / 70.0 is 0x3FC41D41D41D41D4 (0x8010AE44).  5.5 / 35.0
 *    and 0.15714285714285714 are the same double; 1.1 / 7.0 is one bit off.
 */
void nmeUpdateEvilGlove(Nme *o) {
    Vec3f v;
    Vec3f fromA;
    Vec3f fromB;
    Bullet *e;
    Pcl *p;
    Plat *pl;
    s32 i;
    f32 yaw;

    if (gModeFrames == 0) {
        D_8029F118 = 1;
        sEvilGloveAnim2Count = 0;
        sEvilGloveAnim4Sfx = 0;
        if (gGameState[0].level == 0x12) {
            for (sEvilGloveProp = gActors.sentinel.next; sEvilGloveProp != &gActors.sentinel; sEvilGloveProp = sEvilGloveProp->next) {
                if (sEvilGloveProp->kind == 0x3F) {
                    break;
                }
            }
        }
        if (gGameState[0].level == 0x26) {
            o->ai.bobPeriod = 5;
            o->ai.bobAmp = 0.2f;
            powerUpLoadModel(&gPlayer.unk3C0, 0, 0.2f);
            gPlayer.unk3C0.pos.x = gPlayer.unk3C0.pos.y = gPlayer.unk3C0.pos.z = 0.0f;
            sfxSlotStart(&o->sfx[1], 0x138, 0x3C, &gPlayer.unk3C0.pos, 0xCD);
            gPlayer.unk3C0.owner = &o->actor;
            gPlayer.unk3C0.scale.x = 0.15f;
            gPlayer.unk3C0.scale.y = 0.05f;
            gPlayer.unk3C0.scale.z = 0.15f;
            gPlayer.unk50C = gGravity;
        }
        if (gGameState[0].level == 0x28) {
            sEvilGloveTimer = 0;
            o->actor.rot.x = o->actor.targetRot.x = 1.5707964f;
            sfxSlotStart(&o->sfx[0], 0x156, 0x28, &o->actor.pos, 0x50);
        } else if (gGameState[0].level == 0x27) {
            sfxSlotStart(&o->sfx[1], 0x156, 0x28, &o->actor.pos, 0x50);
        }
    }
    if (gGameState[0].level == 0x27) {
        v.x = 0.0f;
        v.y = -7.0f;
        v.z = 0.0f;
        VADD(&v, &o->actor.vel, &v);
        nmeTrailParticles(o, &v);
        if (o->actor.anim->seg != 4 && o->ai.step == 5) {
            animPlay(&o->actor, 4, 0, 0, 1.5f);
        }
    }
    if (gGameState[0].level == 0x28) {
        sEvilGlovePos[sEvilGlovePosIdx] = o->actor.pos;
        gCamera.unk1B4 = 0;
        sEvilGlovePosIdx = 1 - sEvilGlovePosIdx;
        if (gCameos.head.next->insts[0]->done != 0) {
            D_8029F118 = 0;
        }
        if (gCameos.head.next->insts[4]->frame > 0) {
            D_8029F118 = 1;
        }
        if (D_8029F118 == 0) {
            gEulerOrder[0] = 2;
            gEulerOrder[1] = 0;
            gEulerOrder[2] = 1;
            o->actor.rot.x = angleWrap(o->actor.rot.x - D_801F0204 - 1.570796327);
            yaw = o->actor.rot.y;
            o->actor.vel.x = o->actor.vel.y = o->actor.vel.z = 0.0f;
            o->actor.rot.y = 0.0f;
            o->actor.targetRot.y = 0.0f;
            o->actor.flags &= ~0x4000;
            actorAccelFacing(&o->actor, 15.0f, 15.0f);
            o->actor.flags |= 0x4000;
            o->actor.rot.x = angleWrap(o->actor.rot.x + 1.570796327);
            o->actor.targetRot.y = o->actor.rot.y = angleWrap(yaw + D_801F0204 * 2.0f);
            eulerToQuat(&o->actor.orient, &o->actor.rot.x);
            gEulerOrder[0] = 1;
            gEulerOrder[1] = 2;
            gEulerOrder[2] = 0;
        } else if (gNmes[0].actor.stats->health == 0) {
            o->actor.flags |= 0x4000;
        } else {
            o->actor.flags &= ~0x4000;
        }
        if (gGameState[0].cameoActive != 0) {
            if (gCameos.head.next->insts[9]->frame != 0 && 270.0f < o->actor.pos.y && sEvilGloveTimer == 0) {
                sfxSlotStop(&o->sfx[0]);
                sEvilGloveTimer = 0x4E;
            }
            if (sEvilGloveTimer != 0) {
                sEvilGloveTimer--;
                if (sEvilGloveTimer > 0x32) {
                    if (gModeFrames % 4 == 0) {
                        sfxPlayAt(0x94, &gNmes[0].actor.pos, 0xC8, 0xDC - (sEvilGloveTimer - 0x39) * 5);
                    } else if (gModeFrames % 4 == 2) {
                        sfxPlayAt(0x95, &gNmes[0].actor.pos, 0xC8, 0xDC - (sEvilGloveTimer - 0x39) * 5);
                    }
                } else {
                    if (sEvilGloveTimer < 11 || sEvilGloveTimer > 40 || (sEvilGloveTimer > 20 && sEvilGloveTimer <= 30)) {
                        gNmes[0].actor.pos.x += randInt(0x15) - 10;
                        gNmes[0].actor.pos.y += randInt(0x15) - 10;
                        gNmes[0].actor.pos.z += randInt(0x15) - 10;
                    }
                    if (sEvilGloveTimer == 0x32 || sEvilGloveTimer == 0x1E) {
                        sfxPlayAt(0x152, &gNmes[0].actor.pos, 0xC8, 0x50);
                    } else if (sEvilGloveTimer == 10) {
                        sfxSlotStart(&gNmes[0].sfx[0], 0x153, 0xA0, &gNmes[0].actor.pos, 0x50);
                    }
                }
            }
            if (gNmes[0].actor.stats->health == 0) {
                if (o->sfx[0].handle == 0 && 4000.0f < o->actor.pos.y) {
                    sfxSlotStart(&o->sfx[0], 0x147, 0x64, &o->actor.pos, 0x64);
                }
                if (-5000.0f < o->actor.pos.y) {
                    VSUB(&v, &sEvilGlovePos[1 - sEvilGlovePosIdx], &sEvilGlovePos[sEvilGlovePosIdx]);
                    bulletSpawnScaled(&o->actor.pos, &v, 6, 3.0f, 2.0f);
                } else {
                    actorRandomSpinAxis(&o->actor);
                    axisAngleToQuat(&o->actor.orient, &o->actor.spin);
                    actorRandomSpinAxis(&o->actor);
                    o->actor.spin.w = 1.2f;
                    o->actor.pos = gNmes[0].actor.pos;
                    o->actor.pos.y += 100.0f;
                    gPlayerActor.alpha = 100;
                }
            } else if (-5000.0f < o->actor.pos.y) {
                nmeTrailParticles(o, &D_801ED3C4);
            }
        }
    }

    if (o->actor.anim->seg == 4 && o->sfx[0].handle == 0) {
        sfxSlotStart(&o->sfx[0], 0x1C, 0x64, &o->actor.pos, 0x14);
        sEvilGloveAnim4Sfx = 1;
    }
    if (sEvilGloveAnim4Sfx != 0 && o->sfx[0].level != 0) {
        if (150.0f < o->actor.anim->frame || o->actor.anim->seg != 4) {
            o->sfx[0].level -= 2;
        }
    }
    if (o->actor.anim->seg == 6) {
        if (sEvilGloveDyingSfx == 0) {
            sfxPlayAt(0xB0, &o->actor.pos, 0x64, 0x80);
            sEvilGloveDyingSfx = 1;
        }
        if (nmeAnimPassed(218.0f, o)) {
            sfxPlayAt(0xA5, &o->actor.pos, 0x64, 0x8C);
        }
        if (o->actor.anim->ended == 7) {
            screenFadeSet(0xFF, 0, 0, 0x12C, 0);
            nmeKill(o);
            if (gGameState[0].level == 0x12) {
                actorLoadModel(&D_801FA840, "bomb.ndo", 0.0f, 300.0f, 0.0f, 0);
                pclBurst(&sEvilGloveProp->pos, 5, 0x13);
                pclSpawn(0xF, &sEvilGloveProp->pos, &D_801ED3C4, 0, 0);
                actorFree(sEvilGloveProp);
                D_801FA840.flags |= 4;
                D_801FA840.flags &= ~1;
                D_801FA840.scale.x = 0.05f;
                D_801FA840.scale.y = 0.05f;
                D_801FA840.scale.z = 0.05f;
                actorLink(&D_801FA840);
                D_801FA840.beh->sphereRadius = 20.0f;
                D_801FA840.beh->damping = 0.9f;
                D_801FA840.beh->maxSpeed = 28.0f;
                D_801FA840.beh->moveSpeed = 28.0f;
                D_801FA840.col->spheres[0].unk18 = 20.0f;
                D_801FA840.beh->bounce = 0.5f;
                D_801FA840.damping = 0.9f;
                D_801FA840.pos.y = -5000.0f;
            } else if (gGameState[0].level == 0x26) {
                sfxSlotStop(&o->sfx[1]);
                gPlayer.unk3C0.model = NULL;
                actorUnlink(&gPlayer.unk3C0);
            }
            return;
        }
        v.x = randInt(0x19) - 12;
        v.y = randInt(0x19) - 12;
        v.z = randInt(0x19) - 12;
        VADD(&v, &v, &o->actor.pos);
        pclSpawn(6, &v, &D_801ED3C4, 0, 0);
    } else {
        sEvilGloveDyingSfx = 0;
    }

    if (gGameState[0].level == 0x12) {
        sEvilGloveProp->anim->speed = 0.87f;
        D_801FA840.pos.y = 39.0f;
        D_801FA840.flags = 4;
        o->actor.flags &= ~0x100;
        if (gModeFrames >= D_801F01F8) {
            if (gModeFrames == D_801F01F8) {
                sfxPlayAt(0x1B, &D_801ED3C4, 0x64, 0x78);
                sfxPlayAt(0x68, &D_801ED3C4, 0x64, 0x78);
                pclBurst(&o->actor.pos, 5, 0x13);
                pclSpawn(0xF, &o->actor.pos, &D_801ED3C4, 0, 0);
                for (i = 0; i < 10; i++) {
                    v.x = randInt(0xB) - 5;
                    v.z = randInt(0xB) - 5;
                    v.y = randInt(6) + 3;
                    p = pclSpawn(0x10, &o->actor.pos, &v, 0, 0);
                    if (p != NULL) {
                        p->act.timer = 5;
                        p->act.beh->damping = 0.6f;
                        p->act.damping = 0.6f;
                    }
                }
            }
            o->actor.scale.y = o->actor.scale.z = o->actor.scale.x = gNmeTypes[42].scale * 0.1 + o->actor.scale.x * 0.9;
            D_801FA840.scale.y = o->actor.scale.x * 0.05 / gNmeTypes[42].scale;
            D_801FA840.scale.x = D_801FA840.scale.y * 0.6;
            D_801FA840.scale.z = ABS(sineWave(6.0f, gModeFrames, -D_801F01F8) * MAX(D_801F01F8 + 0x82 - gModeFrames, 15) * D_801F01F4) + 0.035;
            v.x = v.z = 0.0f;
            v.y = D_801F01F0 * D_801FA840.scale.z;
            D_801FA840.rot.z = sineWave(8.0f, gModeFrames, -D_801F01F8) * 0.3;
            D_801FA840.rot.y = 0.0f;
            vec3RotateAxis(&v, &v, D_801FA840.rot.z, 2);
            vecXZCopy(&o->actor.pos, &v);
            o->actor.pos.y = v.y + D_801FA840.pos.y;
            o->actor.rot.z = D_801FA840.rot.z;
            if (o->actor.pos.y > o->actor.prevPos.y) {
                if (D_8029F118 == 0) {
                    sfxPlayAt(0x68, &D_801ED3C4, MIN(MAX(0x32, 0xDC - gModeFrames), 0x64), randInt(0x1F) + 0x69);
                    D_8029F118 = 1;
                }
            } else {
                D_8029F118 = 0;
            }
        } else {
            o->actor.scale.x = o->actor.scale.y = o->actor.scale.z = 0.0f;
            D_801FA840.scale.z = 0.0f;
        }
    }

    if (o->actor.anim->seg == 2) {
        if (o->sfx[1].handle == 0) {
            sfxSlotStart(&o->sfx[1], 0x24, 0x64, &o->actor.pos, 0x80);
        }
        e = bulletNew(6);
        e->act.pos = o->actor.pos;
        e->act.pos.z -= 8.0f;
        e->act.vel.x = randInt(9) - 4;
        e->act.vel.y = randInt(5) - 2;
        e->act.vel.z = -8 - randInt(3);
        bulletSetup(e, 0, 0);
        e->sub[0].anim.desc.scaleStart *= 3;
        e->sub[1].anim.desc.scaleStart *= 3;
        e->sub[0].anim.desc.scaleEnd *= 3;
        e->sub[1].anim.desc.scaleEnd *= 3;
        bulletLink(e);
        if (sEvilGloveAnim2Count++ > 10) {
            platFind(1)->act.scale.y -= 11.0 / 70.0;
        }
    } else if (gGameState[0].level == 0x1C) {
        if (o->sfx[1].handle != 0) {
            pl = platFind(1);
            if (pl != NULL) {
                platDestroy(pl, 0);
            }
            o->sfx[1].level -= 5;
            if (o->sfx[1].level <= 0) {
                sfxSlotStop(&o->sfx[1]);
            }
        }
    }

    if (o->actor.anim->seg == 0) {
        switch (gGameState[0].level) {
        case 0xE:
        case 0x12:
        case 0x17:
        case 0x26:
            if (nmeAnimPassed(86.0f, o)) {
                sfxPlayAt(0xAF, &o->actor.pos, 0x64, 0x80);
            }
            if (nmeAnimPassed(89.0f, o)) {
                e = bulletFire(&o->actor, 2, 1);
                e->act.flags &= ~0x10;
                e->effect = e->unk163 = 2;
                switch (gGameState[0].level) {
                case 0x17:
                    e->act.flags &= ~8;
                    if (gNmes[1].ai.effectTime[NME_EFFECT_FROG] > 0x32) {
                        e->target = &gNmes[1].actor;
                    } else if (gNmes[2].ai.effectTime[NME_EFFECT_FROG] > 0x32) {
                        e->target = &gNmes[2].actor;
                    } else {
                        e->target = &gNmes[0].actor;
                    }
                    break;
                case 0xE:
                    e->target = &gPlayerActor;
                    break;
                case 0x12:
                case 0x26:
                    e->target = &gNmes[0].actor;
                    break;
                }
            }
            break;
        case 0xD:
        case 0x21:
            if (89.0f <= o->actor.anim->frame && o->actor.anim->frame <= 100.0f) {
                if (o->sfx[0].handle == 0) {
                    sfxSlotStart(&o->sfx[0], 0x3E, 0x64, &o->actor.pos, 0x80);
                }
                if (gGameState[0].level == 0xD) {
                    v.x = v.z = 0.0f;
                    if (500.0f < gNmes[0].actor.pos.y) {
                        v.y = 36.0f;
                    } else if (500.0f < gNmes[1].actor.prevPos.y) {
                        v.y = 84.0f;
                    } else {
                        v.y = 120.0f;
                    }
                    if (gModeFrames % 3 == 0) {
                        pclBurst(&v, 5, 0x13);
                    }
                } else if (gGameState[0].level == 0x21) {
                    v.x = v.z = 0.0f;
                    v.y = 400.0f;
                }
                fromA.x = 8.0f;
                fromA.y = 10.0f;
                fromA.z = 10.0f;
                vec3RotateY(&fromA, &fromA, o->actor.rot.y);
                fromB.x = -8.0f;
                fromB.y = 10.0f;
                fromB.z = 10.0f;
                vec3RotateY(&fromB, &fromB, o->actor.rot.y);
                VADD(&fromA, &fromA, &o->actor.pos);
                VADD(&fromB, &fromB, &o->actor.pos);
                if (randInt(10) < 4) {
                    ribbonQueue(&fromA, &v, 0, 0, 0, 10, 1, 6, 1.0f, 1.0f);
                    ribbonQueue(&fromB, &v, 0, 0, 0, 10, 1, 6, 1.0f, 1.0f);
                    if (gModeFrames & 1) {
                        fadeSetRgb(0xFF, 0xFF, 0xFF);
                        gGameState[0].fade = 0xEB;
                    }
                } else {
                    ribbonQueue(&fromA, &v, 0xFF, 0xFF, 0xFF, 10, 1, 6, 1.0f, 1.0f);
                    ribbonQueue(&fromB, &v, 0xFF, 0xFF, 0xFF, 10, 1, 6, 1.0f, 1.0f);
                    if (gModeFrames & 1) {
                        fadeSetRgb(0, 0, 0);
                        gGameState[0].fade = 0xEB;
                    }
                }
            } else if (o->sfx[0].handle != 0) {
                sfxSlotStop(&o->sfx[0]);
            }
            break;
        }
    }
}

/* Both chained assignments are ordered by the ROM's store order, which is
 * source order reversed: cc1 evaluates a chain right to left, so the emitted
 * sequence 0x74,0x70 comes from "unk70 = unk74 = v" and 0xBC,0xC4,0xC0 from
 * "unkC0 = unkC4 = unkBC = v".  Writing either chain the other way round
 * swaps the stores (measured). */
void nmeUpdateKloset(Nme *o) {
    if (o->actor.stats->unk30 != 0) {
        o->actor.stats->unk30 = o->actor.stats->unk30 - 1;
    }
    if (gModeFrames == 1) {
        o->actor.col->spheres[0].unk18 = o->actor.col->spheres[0].unk1C = o->actor.beh->sphereRadius / 2.0f;
        o->actor.anim->frame = 1.0f;
    }
    o->actor.scale.y = o->actor.scale.z = o->actor.scale.x =
        o->actor.col->spheres[0].unk18 / o->actor.beh->sphereRadius * gNmeTypes[40].scale;
    o->actor.shadow->size = o->actor.col->spheres[0].unk18 * 0.8;
}

/* Spawns one effect node of kind `kind` at *pos (jittered by -10..10 on each
 * axis) moving with *vel, and scales its two size pairs: 0x118/0x150 and the
 * four signed halfwords by startScale, 0x11A/0x152 by endScale.
 *
 * The four unsigned halfwords go through cc1's float -> unsigned expansion,
 * which is what pools 2147483648.0f four times (0x8010AF00..0x8010AF0C): the
 * signed four are a bare trunc.w.s.  That pool is why the function waited for
 * the object to own its rodata run. */
void bulletSpawnScaled(Vec3f *pos, Vec3f *vel, s16 kind, f32 startScale, f32 endScale) {
    Bullet *e = bulletNew(kind);

    e->act.pos = *pos;
    e->act.pos.x = e->act.pos.x + (f32)(randInt(0x15) - 0xA);
    e->act.pos.z = e->act.pos.z + (f32)(randInt(0x15) - 0xA);
    e->act.pos.y = e->act.pos.y + (f32)(randInt(0x15) - 0xA);
    e->act.vel = *vel;
    bulletSetup(e, 0, 0);
    e->sub[0].anim.desc.scaleStart = e->sub[0].anim.desc.scaleStart * startScale;
    e->sub[1].anim.desc.scaleStart = e->sub[1].anim.desc.scaleStart * startScale;
    e->sub[0].anim.desc.scaleEnd = e->sub[0].anim.desc.scaleEnd * endScale;
    e->sub[1].anim.desc.scaleEnd = e->sub[1].anim.desc.scaleEnd * endScale;
    e->sub[0].scaleX = e->sub[0].scaleX * startScale;
    e->sub[0].scaleY = e->sub[0].scaleY * startScale;
    e->sub[1].scaleX = e->sub[1].scaleX * startScale;
    e->sub[1].scaleY = e->sub[1].scaleY * startScale;
    bulletLink(e);
}

void nmeUpdateBat(Nme *o) {
    if (gModeFrames % 20 == o->actor.stats->enemyIndex) {
        if (randInt(100) < 20) {
            sfxPlayAt(0xEB, &o->actor.pos, 0x3C, 0x80);
        }
    }
}

/* One of the colour-cycling records gPalAnimTex[] lists (src/game/texbank.c's
 * Obj_8014FE88, which steps them); unk08 is its speed.  The shared array is
 * s32[20], hence the cast in nmeUpdateEvilRobot. */
typedef struct CycleNode {
    /* 0x00 */ u8  pad00[0x8];
    /* 0x08 */ s16 unk08;
} CycleNode;


/* Copies a vector through two addresses, as the header's vector macros take
 * theirs; this one is this file's.  Required at 0x801A4C7C: see
 * nmeUpdateEvilRobot. */
#define VCOPY(d, s) { *(d) = *(s); }

/* The frame of the boss with two arms, each a pair of the level's moving
 * objects (ids n + 1 and n + 4, spheres n + 1 and n + 4 of its own).  The
 * player's radius is 180 while it lives.  sEvilRobotPartHealth is what the two arms
 * and the body can still take: an arm is hit when either of its objects'
 * path countdowns is running, the body (once both arms are gone and
 * unkD4->unk00 is 1) when its flag 0x4000000 is up.  A hit turns the boss
 * 0.35 away and starts a 20-frame guard; an arm's third hit throws its two
 * objects off spinning, with ten sparks.  Damaged parts smoke.  With the
 * body's third hit unkD4->unk00 is 0: it sinks, smoking and bursting, and
 * dies below three quarters of its unk30.
 * Alive it bobs (sineWave), leaves two coloured particles every other
 * frame, rises to 2000 and comes down to 350 on the timer unk188, turns to
 * the player, and in animations 5 and 6 picks its next attack (10 both
 * arms, 0 and 1 one each, 11 and 12 the body's); animations 11, 12, 10, 0
 * and 1 fire bulletFire's effects at a clip frame each.
 *
 * randInt is passed a FLOAT at 0x801A486C, 0x801A48F8 and 0x801A4984,
 * converted UNSIGNED (c.le.s against 2147483648.0f round each trunc.w.s):
 * the (u32) casts.
 *
 * What the ROM decided:
 *  - VCOPY(&e->act.unk34, &...->unk58[i + 1].unk00) in the smoke loop: the
 *    ROM adds i * 0x24 to the pointer and reads at 0x7C, index first
 *    (addu $v1,$s3,$v1 / lw 0x7C at 0x801A4C7C), with i itself kept ($s4).
 *    That is the element's ADDRESS taken: &a[i + 1] is a + (i + 1) to the
 *    front end, which adds the constant apart.  Assigned as a member,
 *    `= ...->unk58[i + 1].unk00`, the index is (i + 1) * 0x24 at 0x58 and
 *    i + 1 replaces i as the loop's counter (1660 words, 1628 aligned);
 *    (unk58 + 1)[i], (&unk58[1])[i] and (unk58 + i + 1)-> are the same
 *    bytes as the macro.  The twin of that block above the loop (sphere 3)
 *    is written the same way; there the two spellings are byte-identical.
 *    The plain index is what the ROM has where a member of a sphere is
 *    stored: (n + 1) * 0x24 at 0x78 (0x801A5120).
 *  - One chain for the three 180.0f at the top, the behaviour's first
 *    (stores 0x48, 0x74, 0x70 behind both pointer loads); as two statements
 *    the second pointer is loaded behind the first store (1650).
 *  - Two loop counters: the six bursts count in $s1 (0x801A49F4), the other
 *    two loops in $s4 (1651 with one).
 *  - `--sEvilRobotPartHealth[sEvilRobotArm] == 0` in the test: the ROM tests the value it
 *    stored (andi at 0x801A4FBC); decremented in a statement of its own the
 *    counter and the byte are read again (1661 words).  The body's at
 *    0x801A4678 is byte-identical either way and written the same.
 *  - `u8 c` for the colour: andi 0xFF behind randInt(5) (0x801A5404);
 *    an s32 has none (1655 words).
 *  - MAX(0x14, unk04 - 2) with the constant first and MIN(unk04 + 2, 0xA0)
 *    with it second: li / slti / bnez / move at 0x801A55AC against
 *    slti / beql / li at 0x801A5624 (1652 and 1642 the other way round).
 *  - The sinking block's statements in the order written (0x801A4AF8;
 *    1655 with unk58.z ahead of unk78.z or with unk194 first).
 *  - The switch's arms are laid out 5/6, 11, 12, 10, 0, 1.
 *  - CHOICE, byte-identical: `unk02 >= 5 && unk02 <= 6` for the two
 *    comparisons; `unk1A5 = unk1A4 = 1` as a chain in case 1;
 *    `sEvilRobotExhaustAngle += 0.4` ahead of the two VADDs; `(gModeFrames & 7) == 0`.
 *  - The frame has 8 bytes at 0x50 that nothing touches; cc1 makes them
 *    (vars= 40 with the two vectors declared), no local is needed.
 */
void nmeUpdateEvilRobot(Nme *o) {
    Vec3f v;
    Vec3f w;
    Bullet *e;
    Pcl *p;
    Plat *pl1;
    Plat *pl2;
    s32 i;
    s32 j;
    u8 c;

    gPlayerActor.col->spheres[0].unk18 = gPlayerActor.col->spheres[0].unk1C = gPlayerActor.beh->sphereRadius = 180.0f;
    sEvilRobotBobFrames++;
    if (o->actor.stats->unk30 != 0) {
        o->actor.stats->unk30 = o->actor.stats->unk30 - 1;
    }
    if (gModeFrames == 1) {
        sEvilRobotPartHealth[0] = sEvilRobotPartHealth[1] = sEvilRobotPartHealth[2] = 3;
        if (gPalAnimTex[D_801F0220] != 0) {
            ((CycleNode *)gPalAnimTex[D_801F0220])->unk08 = 8;
        }
    }
    if (o->actor.stats->health == 1) {
        if (gPalAnimTex[D_801F0220] != 0) {
            ((CycleNode *)gPalAnimTex[D_801F0220])->unk08 = 8;
        }
        if ((o->actor.flags & 0x4000000) && gEvilRobotPartCooldown[2] == 0) {
            sfxPlayAt(0x79, &o->actor.pos, 0xDC, 0x3C);
            gEvilRobotPartCooldown[2] = 0x14;
            if (o->ai.unk188 < D_801F021C / 2) {
                o->ai.unk18C = 0.0f;
            }
            if (--sEvilRobotPartHealth[2] == 0) {
                o->actor.stats->health = 0;
                o->actor.stats->unk30 = 0x14;
                o->actor.vel.x *= 0.6;
                o->actor.vel.z *= 0.6;
                if (o->actor.vel.y < 0.0f) {
                    o->actor.vel.y = 0.0f;
                }
                return;
            }
        }
    }
    if (o->actor.stats->health == 0) {
        e = bulletNew(0x11);
        VCOPY(&e->act.pos, &o->actor.col->spheres[3].unk00);
        e->act.pos.y += 90.0f;
        e->act.vel.x = o->actor.vel.x + (randInt(4) - 2) * 2;
        e->act.vel.z = o->actor.vel.z + (randInt(4) - 4);
        e->act.vel.y = o->actor.vel.y + 12.0f;
        bulletSetup(e, 0, 0);
        e->sub[0].scaleX = e->sub[0].scaleY = e->sub[0].anim.desc.scaleStart = e->sub[0].anim.desc.scaleEnd = (randInt(0x38) + 0x9C) * 3;
        bulletLink(e);
        if (gModeFrames % 8 == 0 && randInt(10) < 6) {
            sfxPlayAt(0x6A, &o->actor.pos, 0x96, randInt(0x3C) + 0x50);
            v.x = o->actor.radius / 3.0f + randInt((u32)(o->actor.radius / 2.0f));
            if (randInt(2)) {
                v.x = -v.x;
            }
            v.y = o->actor.radius / 3.0f + randInt((u32)(o->actor.radius / 2.0f));
            if (randInt(2)) {
                v.y = -v.y;
            }
            v.z = o->actor.radius / 3.0f + randInt((u32)(o->actor.radius / 2.0f));
            if (randInt(2)) {
                v.z = -v.z;
            }
            VADD(&w, &o->actor.pos, &v);
            for (j = 0; j < 6; j++) {
                v.x = randInt(0x15) - 10;
                v.y = randInt(0x15) - 10;
                v.z = randInt(0x15) - 10;
                e = bulletNew(4);
                e->act.pos = w;
                e->act.vel = v;
                bulletSetup(e, 0, 0);
                bulletLink(e);
                e->sub[0].anim.desc.scaleStart = randInt(0x100) + 0x138;
                e->sub[0].anim.desc.scaleEnd = randInt(0x38) + 0x164;
                e->sub[1].anim.desc.scaleStart = randInt(0x100) + 0x138;
                e->sub[1].anim.desc.scaleEnd = randInt(0x38) + 0x164;
                e->act.flags &= ~0x20000;
            }
        }
        o->actor.vel.y -= gGravity / 10.0f;
        o->actor.vel.x *= 0.6;
        o->actor.rot.z += 0.01;
        o->actor.vel.z *= 0.6;
        o->ai.pause = 5;
        if (o->sfx[0].handle != 0) {
            if (randInt(0x28) < 4) {
                sfxSlotStop(&o->sfx[0]);
            }
        } else if (randInt(0x28) < 4) {
            sfxSlotStart(&o->sfx[0], 0x153, 0xA0, &o->actor.pos, 0x50);
        }
        if (o->actor.pos.y <= o->actor.radius * 3.0f / 4.0f) {
            nmeKill(o);
        }
        return;
    }
    for (i = 0; i < 3; i++) {
        if (gEvilRobotPartCooldown[i] != 0) {
            gEvilRobotPartCooldown[i]--;
        }
        if (sEvilRobotPartHealth[i] != 0 && sEvilRobotPartHealth[i] < 3) {
            if (sEvilRobotPartHealth[i] == 1 || randInt(0x14) < 7) {
                e = bulletNew(0x11);
                VCOPY(&e->act.pos, &o->actor.col->spheres[i + 1].unk00);
                e->act.pos.y += 90.0f;
                e->act.vel.x = o->actor.vel.x + (randInt(4) - 2) * 2;
                e->act.vel.z = o->actor.vel.z + (randInt(4) - 4);
                e->act.vel.y = o->actor.vel.y + 12.0f;
                bulletSetup(e, 0, 0);
                e->sub[0].scaleX = e->sub[0].scaleY = e->sub[0].anim.desc.scaleStart = e->sub[0].anim.desc.scaleEnd = (randInt(0x38) + 0x9C) * 3;
                bulletLink(e);
            }
        }
    }
    if (o->ai.bobPeriod != 0) {
        o->actor.vel.y += sineWave(o->ai.bobPeriod, 0.0f, sEvilRobotBobFrames);
    }
    if (o->ai.step == 1) {
        if (o->ai.bobPeriod == 0) {
            fgObjCreate("panel.ndo", 0.0f, 0.0f, -300.0f, 0.0f, 3.1415927f, 0.0f, 1.0f, 1.0f, 1.0f, 0xFF);
            o->ai.bobPeriod = 8;
            sEvilRobotBobFrames = 0;
            sEvilRobotAnimRamp = 0;
            sEvilRobotLastShot = 0;
            o->ai.unk18C = 5.0f;
        }
        sEvilRobotAnimRamp++;
        gNmes[0].actor.anim->speed = MIN(sEvilRobotAnimRamp / 40.0f, gNmes[0].actor.anim->segs[5].speed);
    }
    for (sEvilRobotArm = 0; sEvilRobotArm < 2; sEvilRobotArm++) {
        if (gEvilRobotPartCooldown[sEvilRobotArm] != 0) {
            platFind(sEvilRobotArm + 1)->path->wait = -3;
            platFind(sEvilRobotArm + 4)->path->wait = -3;
        } else {
            pl1 = platFind(sEvilRobotArm + 1);
            pl2 = platFind(sEvilRobotArm + 4);
            if (pl1->path->wait > 0 || pl2->path->wait > 0) {
                pl1->path->wait = -3;
                pl2->path->wait = -3;
                gEvilRobotPartCooldown[sEvilRobotArm] = 0x14;
                if (sEvilRobotArm == 0) {
                    o->actor.rotVel[1] = 0.3f;
                    o->actor.rot.y = angleWrap(o->actor.rot.y + 0.35);
                } else {
                    o->actor.rotVel[1] = -0.3f;
                    o->actor.rot.y = angleWrap(o->actor.rot.y - 0.35);
                }
                if (--sEvilRobotPartHealth[sEvilRobotArm] == 0) {
                    if ((o->actor.anim->seg == 5 || o->actor.anim->seg == 6) && o->actor.anim->loop == 0) {
                        o->actor.anim->loop = 1;
                    }
                    for (i = 0; i < 10; i++) {
                        e = bulletNew(4);
                        e->act.pos = pl1->act.pos;
                        e->act.vel.x = (pl1->act.pos.x - o->actor.pos.x) / 8.0f + randInt(0x1F) - 15.0f;
                        e->act.vel.y = randInt(0x1F) - 15;
                        e->act.vel.z = randInt(0x1F) - 15;
                        bulletSetup(e, 0, 0);
                        bulletLink(e);
                        e->sub[0].anim.desc.scaleStart = randInt(0x100) + 0x138;
                        e->sub[0].anim.desc.scaleEnd = randInt(0x38) + 0x164;
                        e->sub[1].anim.desc.scaleStart = randInt(0x100) + 0x138;
                        e->sub[1].anim.desc.scaleEnd = randInt(0x38) + 0x164;
                        e->act.flags &= ~0x20000;
                    }
                    sfxPlayAt(0x6A, &pl1->act.pos, 0x64, 0x80);
                    o->actor.col->spheres[sEvilRobotArm + 1].unk20 = o->actor.col->spheres[sEvilRobotArm + 1].unk21 = 0;
                    o->actor.col->spheres[sEvilRobotArm + 4].unk20 = o->actor.col->spheres[sEvilRobotArm + 4].unk21 = 0;
                    VSUB(&pl1->act.vel, &pl1->act.pos, &o->actor.pos);
                    VSCALE(&pl1->act.vel, 0.2);
                    pl1->act.vel.y += 10.0f;
                    actorRandomSpinAxis(&pl1->act);
                    pl1->act.spin.w = 0.4f;
                    pl1->spin->damping = 1.0f;
                    VSUB(&pl2->act.vel, &pl2->act.pos, &o->actor.pos);
                    VSCALE(&pl2->act.vel, 0.18);
                    pl2->act.vel.y += 6.0f;
                    actorRandomSpinAxis(&pl2->act);
                    pl2->act.spin.w = 0.4f;
                    pl2->spin->damping = 1.0f;
                    o->actor.stats->unk30 = 0x14;
                    o->actor.stats->health--;
                    sfxPlayAt(0x63, &pl1->act.pos, 0xB4, 0xC8);
                } else {
                    sfxPlayAt(0x79, &pl1->act.pos, 0xDC, 0x3C);
                }
            }
        }
    }
    if (o->ai.bobPeriod != 0 && (gModeFrames & 1)) {
        v.x = 80.0f;
        v.y = -100.0f;
        v.z = 0.0f;
        vec3RotateY(&v, &v, sEvilRobotExhaustAngle);
        w.x = 0.0f;
        w.y = -20.0f;
        w.z = 0.0f;
        VADD(&v, &v, &o->actor.pos);
        VADD(&w, &o->actor.vel, &w);
        sEvilRobotExhaustAngle += 0.4;
        p = pclSpawn(0x15, &v, &w, 0, 0);
        if (p != NULL) {
            c = randInt(5);
            p->spr.r = sEvilRobotColours[c][0];
            p->spr.g = sEvilRobotColours[c][1];
            p->spr.b = sEvilRobotColours[c][2];
            p->spr.anim.desc.scaleStart *= 5;
            p->spr.anim.desc.scaleEnd *= 5;
            p->spr.scaleX *= 5;
            p->spr.scaleY *= 5;
        }
        v.x = -80.0f;
        v.y = -100.0f;
        v.z = 0.0f;
        vec3RotateY(&v, &v, sEvilRobotExhaustAngle);
        VADD(&v, &v, &o->actor.pos);
        p = pclSpawn(0x15, &v, &w, 0, 0);
        if (p != NULL) {
            c = randInt(5);
            p->spr.r = sEvilRobotColours[c][0];
            p->spr.g = sEvilRobotColours[c][1];
            p->spr.b = sEvilRobotColours[c][2];
            p->spr.anim.desc.scaleStart *= 5;
            p->spr.anim.desc.scaleEnd *= 5;
            p->spr.scaleX *= 5;
            p->spr.scaleY *= 5;
        }
    }
    if (o->ai.unk188 != 0) {
        o->ai.pause = 3;
        if (o->ai.unk188 <= D_801F021C) {
            if (o->ai.unk188 >= 0x8D) {
                o->ai.unk18C = 5.0f;
                o->sfx[0].level = MAX(0x14, o->sfx[0].level - 2);
                o->actor.flags |= 0x1000000;
                v.x = o->actor.pos.x;
                v.y = 2000.0f;
                v.z = o->actor.pos.z;
                nmeMoveTo(o, &v, 100.0f, 2);
            } else {
                o->sfx[0].level = MIN(o->sfx[0].level + 2, 0xA0);
                o->actor.beh->accel = 10.0f;
                o->actor.flags &= ~0x1000000;
                v.x = o->actor.pos.x;
                v.y = 350.0f;
                v.z = o->actor.pos.z;
                if (nmeMoveTo(o, &v, 100.0f, 2)) {
                    o->ai.unk188 = 1;
                }
                sEvilRobotBobFrames = 0;
            }
        }
        o->ai.unk188--;
        if (o->ai.unk188 == 0) {
            o->actor.beh->accel = 5.0f;
        }
    }
    if (o->ai.unk188 >= 0x3C) {
        return;
    }
    if (o->ai.pause != 0) {
        VSUB(&v, &gPlayerActor.pos, &o->actor.pos);
        o->actor.targetRot.y = angleWrap(atan2Table(v.x, v.z));
    }
    if (gGameState[0].cameoActive != 0) {
        return;
    }
    switch (o->actor.anim->seg) {
    case 5:
    case 6:
        if (o->actor.anim->loop == 1) {
            if ((o->actor.stats->health == 1 && (gModeFrames & 1) == 0) || o->actor.anim->speed == 0.0f || (gModeFrames % 20 == 0 && randInt(0x32) < 0x28)) {
                o->actor.anim->loop = 0;
                if (o->actor.stats->health == 1 || randInt(10) < 5) {
                    o->ai.shotIndex = 0;
                    if (o->actor.stats->health == 1 && o->ai.unk18C == 0.0f) {
                        animPlay(&o->actor, 0xB, 0, 0.0f < o->actor.anim->speed, 0.0f);
                        animPlay(&o->actor, randInt(2) + 5, 1, 1, 0.0f);
                    } else {
                        if (o->ai.unk18C != 0.0f) {
                            o->ai.unk18C -= 1.0f;
                        }
                        animPlay(&o->actor, 0xC, 0, 0.0f < o->actor.anim->speed, 0.0f);
                        if (o->actor.stats->health >= 2 && randInt(10) < 6) {
                            animPlay(&o->actor, randInt(2) + 5, 1, 1, 0.0f);
                        }
                    }
                } else if (randInt(10) < 5 && sEvilRobotPartHealth[0] != 0 && sEvilRobotPartHealth[1] != 0) {
                    animPlay(&o->actor, 0xA, 0, 0.0f < o->actor.anim->speed, 0.0f);
                    animPlay(&o->actor, randInt(2) + 5, 1, 1, 0.0f);
                } else {
                    if (sEvilRobotPartHealth[0] != 0) {
                        animPlay(&o->actor, 0, 0, 0.0f < o->actor.anim->speed, 0.0f);
                    }
                    if (sEvilRobotPartHealth[1] != 0) {
                        animPlay(&o->actor, 1, 0, 0.0f < o->actor.anim->speed || sEvilRobotPartHealth[0] != 0, 0.0f);
                    }
                    animPlay(&o->actor, randInt(2) + 5, 1, 1, 0.0f);
                }
            }
        }
        break;
    case 11:
        if (nmeAnimPassed(178.0f, o)) {
            sfxPlayAt(0x78, &o->actor.pos, 0x8C, 0x32);
        }
        if (nmeAnimPassed(210.0f, o)) {
            sfxPlayAt(0x78, &o->actor.pos, 0x8C, 0x32);
            o->ai.unk188 = D_801F021C + 1;
        }
        if (nmeAnimPassed(198.0f, o) && sEvilRobotLastShot + 5 < gModeFrames) {
            sEvilRobotLastShot = gModeFrames;
            o->ai.shotMode = 2;
            bulletFire(&o->actor, BULLET_SPIDERBOMB, 0);
            sfxPlayAt(0x5D, &o->actor.pos, 0x8C, 0x32);
        }
        break;
    case 12:
        if (nmeAnimPassed(156.0f, o) && sEvilRobotLastShot + 5 < gModeFrames) {
            sEvilRobotLastShot = gModeFrames;
            o->ai.shotMode = 1;
            bulletFire(&o->actor, BULLET_BOLT, 0);
            sfxPlayAt(0x54, &o->actor.pos, 0x8C, 0x32);
        }
        if (o->actor.anim->qSeg[0] == -1) {
            if (o->actor.anim->ended == 0xD || 175.5 <= o->actor.anim->frame) {
                o->actor.anim->seg = 5;
                o->actor.anim->speed = 0.0f;
                o->actor.anim->loop = 1;
            }
        }
        break;
    case 10:
        if (nmeAnimPassed(65.0f, o) && sEvilRobotLastShot + 5 < gModeFrames) {
            sEvilRobotLastShot = gModeFrames;
            if (sEvilRobotPartHealth[0] != 0 && sEvilRobotPartHealth[1] != 0) {
                o->ai.shotMode = 2;
                o->ai.shotIndex = 0;
            } else {
                o->ai.shotMode = 1;
                if (sEvilRobotPartHealth[0] != 0) {
                    o->ai.shotIndex = 0;
                } else {
                    o->ai.shotIndex = 1;
                }
            }
            bulletFire(&o->actor, BULLET_MISSILE, 0);
            sfxPlayAt(0x6A, &o->actor.pos, 0xFA, 0x50);
        }
        break;
    case 0:
        if (nmeAnimPassed(93.0f, o) && sEvilRobotLastShot + 5 < gModeFrames) {
            sEvilRobotLastShot = gModeFrames;
            if (sEvilRobotPartHealth[0] != 0) {
                o->ai.shotMode = 1;
                o->ai.shotIndex = 0;
                bulletFire(&o->actor, BULLET_MISSILE, 0);
                sfxPlayAt(0x6A, &o->actor.pos, 0x8C, 0x50);
            }
        }
        break;
    case 1:
        if (nmeAnimPassed(121.0f, o) && sEvilRobotLastShot + 5 < gModeFrames) {
            sEvilRobotLastShot = gModeFrames;
            if (sEvilRobotPartHealth[1] != 0) {
                o->ai.shotMode = 1;
                o->ai.shotIndex = 1;
                bulletFire(&o->actor, BULLET_MISSILE, 0);
                sfxPlayAt(0x6A, &o->actor.pos, 0x8C, 0x50);
            }
        }
        break;
    }
}


/* Two particles of kind 12 with velocity `vel`, one from each side of the
 * enemy: the offset (+-sTrailOffsetX, sTrailOffsetY, 4) turned by its orientation.
 * Each has flag 0x800000 cleared and its three sizes jittered by the same
 * -55..54.
 *
 * The jitter is a float variable ($f6, converted once and added three
 * times); the first two sizes are signed (a bare trunc.w.s), the third
 * unsigned (cc1's compare against 2147483648.0f, pooled once per block). */
static void nmeTrailParticles(Nme *o, Vec3f *vel) {
    Vec3f pos;
    Pcl *p;
    f32 r;

    pos.x = sTrailOffsetX;
    pos.y = sTrailOffsetY;
    pos.z = 4.0f;
    vec3RotateQuat(&pos, &pos, &o->actor.orient);
    pos.x += o->actor.pos.x;
    pos.y += o->actor.pos.y;
    pos.z += o->actor.pos.z;
    p = pclSpawn(0xC, &pos, vel, 0, 0);
    if (p != NULL) {
        p->act.flags &= ~0x800000;
        r = randInt(0x6E) - 0x37;
        p->spr.scaleX = p->spr.scaleX + r;
        p->spr.scaleY = p->spr.scaleY + r;
        p->spr.anim.desc.scaleStart = p->spr.anim.desc.scaleStart + r;
    }
    pos.x = -sTrailOffsetX;
    pos.y = sTrailOffsetY;
    pos.z = 4.0f;
    vec3RotateQuat(&pos, &pos, &o->actor.orient);
    pos.x += o->actor.pos.x;
    pos.y += o->actor.pos.y;
    pos.z += o->actor.pos.z;
    p = pclSpawn(0xC, &pos, vel, 0, 0);
    if (p != NULL) {
        p->act.flags &= ~0x800000;
        r = randInt(0x6E) - 0x37;
        p->spr.scaleX = p->spr.scaleX + r;
        p->spr.scaleY = p->spr.scaleY + r;
        p->spr.anim.desc.scaleStart = p->spr.anim.desc.scaleStart + r;
    }
}

/*
 * nmeUpdateHubChicken - FULL MATCH (413/413 words, modulo relocs), last function of
 * the object.  Span/launch state machine: allocates the span list on entry
 * (sprintf of the level name -> crcString -> mdlFindNode), decays and
 * grows span elements through the SpanList/SpanElem views, and on completion
 * hands the stage's CheatNote pair to sfxSlotStart.
 *
 * The matching decisions worth documenting:
 *
 *  - The level is read as the member gGameState[0].level, not as a scalar
 *    global: the selector load must stay pinned AFTER the o->unk26C = 1
 *    store, exactly as the ROM's sw-then-lb, and only a MEM_IN_STRUCT_P load
 *    is (a bare `s8` floats up into the load-delay slot: lb, sw, sltiu).
 *  - The case-7 do-while re-tests the seven constants in the ROM's order; six
 *    are hoisted into $f20..$f30 and the seventh, for which no call-saved FP
 *    register is left, into $s1 as its bit pattern (lui 0x40E0, then mtc1
 *    inside the loop), which is why the pool has no second 7.0f.
 *  - `gModeFrames % 20 == o->unkD4->unk02` keeps the remainder form (the %
 *    feeds a sltiu/div sequence; see the sibling nmeUpdateReggie note for the
 *    ==0 variant that folds).
 *  - The four stores at the end are to the current port's controller
 *    record: button 1 is made to read as not pressed, not down, to be
 *    ignored until let go, and last pressed 999999 frames ago.
 */
void nmeUpdateHubChicken(Nme *o) {
    char name[16];
    s32 x;
    s32 i;
    s32 q;
    SpanList *p;

    if (gModeFrames == 0) {
        sHubChickTimer = 0;
        o->ai.unk188 = 0;
        sprintf(name, "HubChick%d", nmeHubChickIndex() + 1);
        sHubChickNode = mdlFindNode(o->actor.model->root, crcString(name));
    }

    x = nmeHubChickIndex();

    if (sHubChickTimer != 0 && --sHubChickTimer == 0) {
        p = sHubChickNode;
        for (i = 0; i < p->unk10; i++) {
            p->unk20[i].unk04 -= 20.0f;
        }
    }

    if (o->ai.unk188 == 0) {
        if (gModeFrames % 20 == o->actor.stats->enemyIndex) {
            if (randInt(100) < 5) {
                sfxPlayAt((s16)(x + 0x6B), &o->actor.pos, 0x3C, 0x80);
                sHubChickTimer = D_801F0228[x];
                p = sHubChickNode;
                for (i = 0; i < p->unk10; i++) {
                    p->unk20[i].unk04 += 20.0f;
                }
            }
        }
    }

    if (o->ai.unk188 == 0) {
        if (gPads[gPadPort].pressed[1] != 0) {
            if (vec3DistSq(&gPlayerActor.pos, &o->actor.col->spheres[0].unk00) < 6400.0f) {
                o->ai.unk188 = 1;
                switch (gGameState[0].level) {
                case 0: o->ai.unk18C = 7.0f; break;
                case 1: o->ai.unk18C = 10.0f; break;
                case 2: o->ai.unk18C = 11.0f; break;
                case 3: o->ai.unk18C = 13.0f; break;
                case 4: o->ai.unk18C = 20.0f; break;
                case 5: o->ai.unk18C = 21.0f; break;
                case 6: o->ai.unk18C = 5.0f; break;
                case 7:
                    do {
                        o->ai.unk18C = (f32) randInt(0x1A);
                    } while (o->ai.unk18C == 7.0f ||
                             o->ai.unk18C == 10.0f ||
                             o->ai.unk18C == 11.0f ||
                             o->ai.unk18C == 13.0f ||
                             o->ai.unk18C == 20.0f ||
                             o->ai.unk18C == 21.0f ||
                             o->ai.unk18C == 5.0f);
                    break;
                }
                gPads[gPadPort].pressed[1] = 0;
                gPads[gPadPort].down[1] = 0;
                gPads[gPadPort].ignore[1] = 1;
                gPads[gPadPort].sincePressed[1] = 0xF423F;
                gPlayerStats[3] = 3;
                gHudMeters[2].value = 0x800;
            }
        }
    }

    if (o->ai.unk188 != 0) {
        o->ai.unk188 = o->ai.unk188 + 1;
        if (o->ai.unk188 % 15 == 2) {
            p = sHubChickNode;
            for (i = 0; i < p->unk10; i++) {
                p->unk20[i].unk04 += 20.0f;
            }
        }
        q = o->ai.unk188 / 15;
        if (o->ai.unk188 % 15 == 3) {
            D_8029F158 = q;
            x = D_801F21DC[(s32) o->ai.unk18C].unk[q];
            sfxSlotStart(&o->sfx[0], gCheatNotes[x].sfx, 0x64, &o->actor.pos,
                          gCheatNotes[x].pan);
            p = sHubChickNode;
            for (i = 0; i < p->unk10; i++) {
                p->unk20[i].unk04 -= 20.0f;
            }
        }
        if (o->ai.unk188 % 15 == 14) {
            if (D_8029F158 == 7) {
                o->ai.unk188 = 0;
            }
            sfxSlotStop(&o->sfx[0]);
        }
    }
}

s32 nmeHubChickIndex(void) {
    if (gGameState[0].level >= 0) {
        if (gGameState[0].level < 3) {
            return 2;
        }
        if (gGameState[0].level < 5) {
            return 1;
        }
    }
    return 0;
}
