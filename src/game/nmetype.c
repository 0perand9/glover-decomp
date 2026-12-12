/*
 * nmetype.c -- the per-type enemy routines nmeRunAi (nmeai.c) dispatches on
 * the enemy type, nmeUpdate<Model> after the type's model file, from
 * nmeUpdateSwish to nmeUpdateHubChicken, the bosses among them (robot, spank,
 * evilglove, evilrobot), and their helpers: nmeAnimPassed (the animation
 * crossed a frame this step), nmeSetSpinY, nmeSpawnRing/nmeRingPush (the
 * "Footprnt" shock ring), bulletSpawnScaled, nmeHubChickIndex.
 *
 * Records: Nme (include/nme.h); the routines' own state is this file's
 * statics. Entry points: the routines (include/nmetype.h).
 *
 * Object 7 of main1f's fourteen (notes/MAIN1F_CARVE.md): vram
 * 0x8019A990-0x801A6820, rcsid run 43, -O2. The matching notes that stood in
 * this file's comments are in notes/matching/nmetype.md.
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
#include "crc.h"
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

/* The head of this object's .rodata run (rcsid run 43): the unreferenced
 * "$Revision:" pair, as the two #ident lines it came from; it must stay ahead
 * of everything that emits rodata. */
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

/* Local launch-parameter block built by nmeUpdateSwish: a position Vec3f at +0
   and a velocity Vec3f at +0x10, 4 bytes of gap between.  &dust.pos escapes
   into pclSpawn, which is what keeps the velocity stores alive. */
typedef struct LaunchParams {
    /* 0x00 */ Vec3f pos;
    /* 0x0C */ u8   pad0C[0x4];
    /* 0x10 */ Vec3f vel;
} LaunchParams;

/* nmeUpdateBovva's callees and data. */
extern f32  sqrtf(f32 x);

#define ABS(x) ((x) > 0.0f ? (x) : -(x))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

/* This object's .data, defined in the ROM's order (the order is the layout);
 * each group is read by one routine. nmeUpdateCannon: */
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
static s32 sRobotBallInGoal = 0;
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
static s32 sEvilGloveAppearFrame = 100;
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
static s32 sEvilRobotPalTex = 0;
static f32 sEvilRobotExhaustAngle = 0.0f;
/* The hub chickens' frame counts (sHubChickTimer is loaded from them): this
 * object's last .data, ending off a word boundary. */
s16 gHubChickTimes[3] = { 1, 5, 15 };

/* Callees of the enemy routines further down, as the files that define them
 * have them. */

/* This object's .bss, in definition order (COMM_IN_ORDER; no header declares
 * it). All but gEvilRobotPartCooldown are static, and alignment requires
 * both: sEvilGlovePos (0x18 bytes) sits on 4 only as a static,
 * gEvilRobotPartCooldown on 2 only as a global; the unreferenced D_8029F147
 * keeps the next byte off it (notes/BSS_ALIGNMENT.md,
 * notes/matching/nmetype.md). nmeUpdateEvilGlove's state: */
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

extern s32  sprintf(void *buf, void *fmt, ...);
extern SpanList *mdlFindNode(void *arg0, s32 arg1);
static void nmeStartHelperAttacks(void);

/* NME_SWISH: sounds by clip and frame; in clip 3 it throws up dust and keeps
 * its speed while turning to its velocity; when Glover faces it from behind
 * and close enough he climbs on and rides it (playerSetState(0x28), the
 * camera follows it) (notes/matching/nmetype.md). */
void nmeUpdateSwish(Nme *o) {
    LaunchParams dust;

    o->actor.flags &= ~0x200;
    o->actor.col->spheres[1].flags |= HIT_IGNORE_WORLD;

    switch (o->actor.anim->seg) {
    case 9:
        if (nmeAnimPassed(52.0f, &o->actor)) {
            sfxPlayAt(0x46, &o->actor.pos, 0x64, 0x80);
        } else if (nmeAnimPassed(59.0f, &o->actor)) {
            sfxPlayAt(0x47, &o->actor.pos, 0x64, 0x80);
        }
        break;
    case 15:
        if (nmeAnimPassed(11.0f, &o->actor)) {
            sfxPlayAt(0x46, &o->actor.pos, 0x64, 0x80);
        } else if (nmeAnimPassed(24.0f, &o->actor)) {
            sfxPlayAt(0x47, &o->actor.pos, 0x64, 0x80);
        }
        break;
    case 0:
        o->actor.flags |= 0x200;
        o->actor.col->spheres[1].flags &= ~HIT_IGNORE_WORLD;
        if (nmeAnimPassed(144.0f, &o->actor)) {
            sfxPlayAt(0x48, &o->actor.pos, 0x64, 0x80);
        } else if (nmeAnimPassed(156.0f, &o->actor)) {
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
            dust.pos.y = o->actor.pos.y - o->actor.col->spheres[0].radius + 3.0f;

            dust.vel = *&o->actor.vel;
            dust.vel.x = dust.vel.x * 0.8;
            dust.vel.z = dust.vel.z * 0.8;

            dust.pos.x += randInt(5) - 2;
            dust.pos.z += randInt(5) - 2;
            dust.pos.y += 4.0f;

            pclSpawn(PCL_SMOKE, &dust.pos, &o->actor.vel, 0, 0);
        }

        vec3Normalize(&o->actor.vel);
        o->actor.vel.x = o->actor.vel.x * sqrtf(o->actor.prevVel.x * o->actor.prevVel.x + o->actor.prevVel.y * o->actor.prevVel.y + o->actor.prevVel.z * o->actor.prevVel.z);
        o->actor.vel.y = o->actor.vel.y * sqrtf(o->actor.prevVel.x * o->actor.prevVel.x + o->actor.prevVel.y * o->actor.prevVel.y + o->actor.prevVel.z * o->actor.prevVel.z);
        o->actor.vel.z = o->actor.vel.z * sqrtf(o->actor.prevVel.x * o->actor.prevVel.x + o->actor.prevVel.y * o->actor.prevVel.y + o->actor.prevVel.z * o->actor.prevVel.z);
    }

    if (o->actor.anim->seg == 14) {
        if (o->actor.anim->frame >= 104.0f) {
            vecXZCopy(&o->actor.vel, &gVec3Zero);
        }
    }

    if (o->actor.anim->seg == 9 || gPlayer.ridden == &o->actor) {
        o->actor.flags |= ACTOR_FLAG_NO_SPEED_CAP;
    } else {
        o->actor.flags &= ~ACTOR_FLAG_NO_SPEED_CAP;
    }

    if (gBallState.state != BALL_STATE_DESTROYED && o->ai.attackTime == 0 && playerHoldsBall() == 0 &&
        actorFacesActor(&gPlayerActor, &o->actor, 1.2f) != 0 &&
        actorFacesActor(&o->actor, &gPlayerActor, 1.2f) == 0 &&
        gPlayerActor.stats->state != PLAYER_STATE_HURT && gPlayerActor.stats->state != 9 &&
        gPlayer.ridden == NULL &&
        vec3Dist(&gPlayerActor.pos, &o->actor.pos) <=
            gPlayerActor.radius + o->actor.col->spheres[0].radius + 4.0f) {
        gPlayer.unk16 = 4;
        gPlayerActor.owner = &o->actor;
        gPlayer.releaseTimer = 0;
        gPlayer.letGoFrames = 0;
        gPlayer.ridden = &o->actor;
        gPlayer.rideSphere = 2;
        animPlay(&o->actor, 0xF, 1, 0, o->actor.anim->segs[15].speed * gRideAnimScale);
        o->ai.pause = 0x7530;
        o->ai.cooldown = 0x7530;
        gPlayerActor.flags &= ~ACTOR_FLAG_GRAVITY;
        playerSetState(0x28);
        gCamera.follow = &o->actor.pos;
        gCamera.lead = &o->actor.vel;
    }
}

/* Starts the enemy spinning about its vertical axis at `v`, the sign by
 * gModeFrames' parity, and clears its upright flag. Non-static __inline:
 * nmeUpdateCannon open-codes it twice. */
__inline void nmeSetSpinY(Nme *o, f32 v) {
    o->actor.spin.xyz.x = 0.0f;
    o->actor.spin.xyz.z = 0.0f;
    o->actor.spin.xyz.y = 1.0f;
    if (gModeFrames & 1) {
        o->actor.spin.w = v;
    } else {
        o->actor.spin.w = -v;
    }
    o->actor.flags &= ~ACTOR_FLAG_ROLL;
}

/* The frame of an enemy that spits at whichever of the player and the ball is
 * nearer. Each step of its program starts an animation by opcode (0: 13 then
 * 15, 2: 5, 4: sometimes a sound). During the first half of animation 13's
 * clip it stands still. In animation 12 it picks its target on the step's
 * first frame, turns and tips towards it, and 35 frames into the clip starts
 * its second sound slot and fires (bulletFire's effect 6).
 * (notes/matching/nmetype.md) */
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

/* The frame of an enemy that can be knocked spinning. Upright (flag 0x20) and
 * slow, it turns towards the player and now and then (1 in 70) starts a spin;
 * on opcode 9 the spin comes with a hop. Spinning, it comes upright again
 * when it is moving fast enough or the spin has died away. Flag 8 of unk198
 * (hit) spins it at 3 for 500 frames. (notes/matching/nmetype.md) */
void nmeUpdateCannon(Nme *o) {
    Quat upright;
    f32 speed;

    speed = sqrtf(o->actor.vel.x * o->actor.vel.x + o->actor.vel.z * o->actor.vel.z);
    if (o->ai.flags & NME_FLAG_HIT) {
        actorRandomSpinAxis(&o->actor);
        o->ai.effectTime[NME_EFFECT_STUN] = 500;
        o->actor.spin.w = 3.0f;
        o->actor.flags &= ~ACTOR_FLAG_ROLL;
    }
    if (o->actor.flags & ACTOR_FLAG_ROLL) {
        if (o->ai.instr.op != NME_OP_FOLLOW_PLAYER) {
            o->actor.flags &= ~0x08000000;
            if (speed < D_801F01B4) {
                gUpAxisAngle.w = atan2Table(gPlayerActor.pos.x - o->actor.pos.x, gPlayerActor.pos.z - o->actor.pos.z);
                axisAngleToQuat(&upright, &gUpAxisAngle);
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
            o->actor.flags |= ACTOR_FLAG_ROLL;
        } else {
            o->ai.pause = 2;
        }
    }
}

/* NME_MALCOM: in clips 9 and 15 it starts clip 5 when Glover comes within 60;
 * in clips 5 and 6 it stands, and clip 5 ends into 6 and 15 once he is
 * further than about 61. A real switch; the case order is the ROM's
 * (notes/matching/nmetype.md). */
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
    if (o->actor.liveState != 2 && o->actor.anim->seg == 0xC && o->actor.anim->ended != 0) {
        screenFadeSet(0xFF, 0xC8, 0x32, 0xFF, -0x14);
        blastAt(&o->actor.pos, 60.0f, 180.0f, o, 30.0f, 0.5f);
        quakeStartAt(&o->actor.pos, 0xE, 2500.0f, 1250.0f, 1, 3);
        sfxPlayAt(0x6A, &o->actor.pos, 0xFF, 0x80);
        nmeKill(o);
    }
}

/* The frame of an enemy that sucks the ball in and spits it out. It puffs
 * smoke from its third sphere every third frame. Holding the ball
 * (gBallState.holder) it plays animation 9; at the end of animation 10 it
 * fires the ball off (28 up, 2 back, turned to its heading). In animation 12
 * it faces the ball, drags it towards its second sphere harder the longer the
 * step has run (actorSquash), and from frame 10 of the clip pulls it in 12
 * units a frame until it has it, then moves to its next step.
 * (notes/matching/nmetype.md) */
void nmeUpdateSucker(Nme *o) {
    Vec3f v;
    Vec3f vel;
    f32 d;
    f32 t;

    if (randInt(500) < 5) {
        sfxPlayAt((s16)(randInt(3) + 0x5E), &o->actor.pos, 0x64, 0x80);
    }
    if (gModeFrames % 3 == 0) {
        v.x = o->actor.col->spheres[2].pos.x;
        v.y = o->actor.col->spheres[2].pos.y + 8.0f;
        v.z = o->actor.col->spheres[2].pos.z;
        vel.x = vel.z = 0.0f;
        vel.y = 3.0f;
        vec3AccScaled(&vel, &o->actor.vel, 0.8f);
        pclSpawn(PCL_SMK, &v, &vel, 0, 0);
    }

    if (gBallState.holder == o && o->actor.anim->seg != 10 && o->actor.anim->seg != 3) {
        animPlay(&o->actor, 9, 1, 0, 0.0f);
        o->actor.flags |= ACTOR_FLAG_NO_SPEED_CAP;
        if (o->ai.flags & NME_FLAG_HIT) {
            o->actor.targetRot.y = o->actor.rot.y;
            animPlay(&o->actor, 10, 0, 0, 0.0f);
            o->ai.pause = 0x1E;
        }
    } else {
        o->actor.flags &= ~ACTOR_FLAG_NO_SPEED_CAP;
        if (o->actor.anim->seg == 10 && o->actor.anim->ended != 0) {
            ballRelease(5);
            v.x = 0.0f;
            v.y = 28.0f;
            v.z = -2.0f;
            vec3RotateY(&gBall.vel, &v, o->actor.rot.y);
            gBall.flags |= ACTOR_FLAG_HIT_ACTORS | ACTOR_FLAG_HIT_WORLD | ACTOR_FLAG_NO_SPEED_CAP;
            animPlay(&o->actor, 0xB, 0, 0, 0.0f);
            animPlay(&o->actor, 0xF, 1, 1, 0.0f);
            o->ai.cooldown = 0x96;
            sfxPlayAt(0x5D, &o->actor.pos, 0xC8, 0x80);
        }
    }

    if (gBallState.holder == o) {
        if (gBallState.kind != BALL_KIND_CBALL) {
            sfxPlayAt(0x61, &o->actor.pos, 0x64, 0x80);
            powerUpStart(POWERUP_CBALL, -1);
            gBall.flags &= ~(ACTOR_FLAG_HIT_ACTORS | ACTOR_FLAG_HIT_WORLD);
        }
        gPlayerStats[PSTAT_POWERUP(POWERUP_CBALL)] = -1;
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
        actorSteerAngle(&o->actor, STEER_HALF);
        actorSteerAngle(&o->actor, STEER_HALF);
        v.x = gBall.pos.x - o->actor.col->spheres[1].pos.x;
        v.y = gBall.pos.y - o->actor.col->spheres[1].pos.y;
        v.z = gBall.pos.z - o->actor.col->spheres[1].pos.z;
        d = sqrtf(v.x * v.x + v.y * v.y + v.z * v.z);
        if (d != 0.0f) {
            VSCALE(&v, 1.0f / d);
        }
        t = (f32)o->ai.stepTime * 2.0 / 10.0 + 1.0;
        t = MIN(3.0f, t);
        actorSquash(&gBall, &v, -t, 1.0f - t / 6.0f);
        if (o->actor.anim->segs[12].first + 10 <= o->actor.anim->frame) {
            gBall.flags &= ~(ACTOR_FLAG_HIT_ACTORS | ACTOR_FLAG_HIT_WORLD);
            if (gBall.owner == &gPlayerActor && gPlayer.letGoFrames == 0) {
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

/* NME_CHOPSTIK: in clip 15 it stands still until frame 20 and brakes after
 * frame 36. The comparisons are field-first, as the ROM's operand order shows
 * (notes/matching/nmetype.md). */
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

/* NME_OPEC: hit, it plays clip 4 and pauses until it ends; in clip 5 it wakes
 * (clip 10) when the ball or Glover is within 160, and clip 10 ends into its
 * program at step 1; every fourth frame it puffs a particle below it
 * (notes/matching/nmetype.md). */
void nmeUpdateOpec(Nme *o) {
    f32 d1;
    f32 dist;
    f32 m;
    Vec3f pos;
    Vec3f vel;
    NmeAi *ai = &o->ai;

    if (o->actor.flags & ACTOR_FLAG_TOUCHED_BALL) {
        if (gBall.owner != &gPlayerActor || gPlayer.letGoFrames != 0) {
            animPlay(&o->actor, 4, 0, 0, 0.0f);
            o->ai.pause = -1;
        }
    }

    if (o->actor.anim->seg == 5) {
        d1 = vec3Dist(&gBall.pos, &o->actor.pos);
        dist = vec3Dist(&gPlayerActor.pos, &o->actor.pos);
        m = (d1 < dist) ? d1 : dist;                     /* min into temp: keeps one ai.le.s */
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
        /* Two particle vectors; the operand order of each sum is the ROM's (notes/matching/nmetype.md). */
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
        pclSpawn(PCL_SMK, &pos, &vel, 0, 0);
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
            ai->pause = 1;                               /* sh 0x194($s2), $s2 = &o->ai */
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

/* The frame of an enemy that catches thrown things and throws them back, and
 * swallows the ball. It trails a particle every sRobesPclPeriod frames (the
 * four sRobesPclLife.. words are set per level on frame 0). For the first
 * effect node that is its own and inside 250 it either turns to the node and
 * steps (`mode` 2), or plays animation 4 and, by frame, holds the node still
 * (0), swings (1) or lets it go at the player. Opcode 7 with no operand is
 * the lunge at the ball: on frames 181..186 of its animation, if the ball is
 * in its mouth, it bursts into ten particles and the ball is taken away.
 * (notes/matching/nmetype.md) */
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
        if (gGameState[0].level == LEVEL_FEAR_1) {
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
        p = pclSpawn(PCL_SFAIR2, &o->actor.pos, &gVec3Zero, 0, 0);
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
                    actorSteerAngle(&o->actor, STEER_HALF);
                    o->actor.beh->turnSpeed /= 6.0f;
                    break;
                }
                VSUB(&v, &gPlayerActor.pos, &o->actor.pos);
                o->actor.targetRot.y = angleWrap(atan2Table(v.x, v.z));
                o->actor.beh->turnSpeed *= 6.0f;
                actorSteerAngle(&o->actor, STEER_HALF);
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
        if (gBallState.hitGrace == 0 && gBallState.kind != BALL_KIND_CBALL && gBallState.extraSphereFrames == 0) {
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
                        p = pclSpawn(PCL_FARDUS4, &v, &gVec3Zero, 0, 0);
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
                    if (gGameState[0].level == LEVEL_FEAR_BONUS) {
                        ballHit();
                    } else if (randInt(100) < 0x32) {
                        powerUpStart(POWERUP_CBALL, -1);
                        screenFadeSet(0, 0xC8, 0, 0xF0, -0x1E);
                    } else {
                        ballSproutSpheres(500);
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

/* NME_RAPTOR: footstep sounds by clip and frame (a real switch); clip 9 sets
 * flag 0x01000000; clip 12 throws up particles under it; clip 5 shakes the
 * screen once (notes/matching/nmetype.md). */
void nmeUpdateRaptor(Nme *o) {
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
    case 0xC:
        if (nmeAnimPassed(56.0f, &o->actor)) {
            sfxPlayAt(0x2D, &o->actor.pos, 0x64, 0x80);
        }
        break;
    }

    if (o->actor.anim->seg == 9) {
        o->actor.flags |= ACTOR_FLAG_NO_SPEED_CAP;
    } else {
        o->actor.flags &= ~ACTOR_FLAG_NO_SPEED_CAP;
    }

    if (o->actor.anim->seg == 0xC) {
        if (o->actor.anim->frame > 48.0f) {
            pos.x = o->actor.pos.x + (f32)randInt(5) - 2.0f;
            pos.y = o->actor.pos.y - o->actor.radius + 3.0f;
            pos.z = o->actor.pos.z + (f32)randInt(5) - 2.0f;
            pclSpawn(PCL_SMOKE, &pos, &gVec3Zero, 0, 0);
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

/* The frame of an enemy that carries the ball off. While it holds the ball
 * (gBallState.holder is this enemy) its looping sound plays; an animation-7
 * step with flag 0x80 flies it onto the ball -- 4 units a frame towards a
 * point above the ball's top, snapping when inside 4 -- and takes hold.
 * Otherwise it startles when the player comes inside 150. It lets go (the
 * ball is thrown, actorAccelForward) when hit, when the player's flag 8 is up
 * or when the ball is 50 above its shadow. (notes/matching/nmetype.md) */
void nmeUpdateChuck(Nme *o) {
    Vec3f top;
    Vec3f dir;
    s32 there;
    f32 d;

    if (gBallState.holder == o) {
        if (o->sfx[0].handle == 0) {
            sfxSlotStart(&o->sfx[0], 0x17, 0x64, &o->actor.pos, 0x80);
        }
        o->actor.flags |= ACTOR_FLAG_NO_SPEED_CAP;
        if (gBallState.kind == BALL_KIND_BOWLING) {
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
        o->actor.flags &= ~ACTOR_FLAG_NO_SPEED_CAP;
    }

    if (o->actor.anim->seg == 7 && (o->ai.instr.flags & INSTR_FLAG_AT_BALL)) {
        if (playerHoldsBall() == 0) {
            gBall.vel.x = gBall.vel.x * 0.7;
            gBall.vel.z = gBall.vel.z * 0.7;
        }
        top = gBall.pos;
        top.y = top.y + (gBall.col->spheres[0].radius + o->actor.radius);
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
            gBall.flags |= ACTOR_FLAG_GRAVITY;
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
            if (o->actor.col->onGround != 0 && (o->ai.flags & NME_FLAG_HIT)) {
                sfxPlayAt(0x6D, &o->actor.pos, 0x64, 0x87);
                o->actor.vel.y = 5.0f;
            }
        }
    }
}

/* NME_FROG: a sound on frame 2 of NME_OP_JUMP; on the ground it brakes, and
 * when it has left its bounds it turns to their centre and restarts at step 1
 * (80 frames' cooldown). `centre.y` is never written, as in the ROM; only its
 * x and z are used. */
void nmeUpdateFrog(Nme *o) {
    Vec3f dir;
    Vec3f centre;

    if (o->ai.instr.op == NME_OP_JUMP && o->ai.stepTime == 2) {
        sfxPlayAt(0x68, &o->actor.pos, 0x32, 0x8C);
    }
    if (o->actor.col->onGround != 0) {
        if (o->actor.anim->seg != 7) {
            if (nmeAnimPassed(35.0f, &o->actor) != 0) {
                sfxPlayAt(0xDA, &o->actor.pos, 0x32, 0x80);
            }
            o->actor.vel.x = o->actor.vel.x * 0.6;
            o->actor.vel.z = o->actor.vel.z * 0.6;
        }
        if (o->ai.cooldown == 0) {
            if (boxContainsXZ(&o->ai.bounds, &o->actor.pos) == 0) {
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

/* NME_BOVVA: within 130 of the ball it charges it (nmeMoveTo, knocking it on
 * with its velocity when they meet) until its cooldown runs out; in clip 12
 * it aims at Glover, and in clip 3 it fires a sting
 * (notes/matching/nmetype.md). */
void nmeUpdateBovva(Nme *o) {
    Vec3f dir;

    if (o->ai.unk188 == 1 && o->ai.pause == 0) {
        if (o->actor.flags & ACTOR_FLAG_TOUCHED_BALL) {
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
        actorSteerAngle(&o->actor, STEER_HALF);
        actorSteerAngle(&o->actor, STEER_OFF);
    }

    if (o->actor.anim->seg == 3 && o->ai.stepTime == 1) {
        sfxPlayAt(0x66, &o->actor.pos, 0x64, 0x80);
        bulletFire(&o->actor, BULLET_STING, 0);
        o->actor.targetRot.x = 0.0f;
    }
}

/* NME_TRACEY: clip 11 walks at Glover; footsteps and a looping sound in clip
 * 5 (faded out otherwise); sounds and puffs in clips 9 and 10; under
 * NME_OP_JUMP the landing thuds, shakes the screen and leaves a ring
 * (notes/matching/nmetype.md). */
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
        if (nmeAnimPassed(15.0f, &o->actor)) {
            sfxPlayAt(0x28, &o->actor.pos, 0x32, 0x80);
        } else if (nmeAnimPassed(47.0f, &o->actor)) {
            sfxPlayAt(0x28, &o->actor.pos, 0x32, 0x80);
        } else if (nmeAnimPassed(31.0f, &o->actor)) {
            sfxPlayAt(0x29, &o->actor.pos, 0x32, 0x80);
        } else if (nmeAnimPassed(63.0f, &o->actor)) {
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
        if (nmeAnimPassed(122.0f, &o->actor)) {
            sfxPlayAt(0x28, &o->actor.pos, 0x64, 0x80);
        } else if (nmeAnimPassed(128.0f, &o->actor)) {
            sfxPlayAt(0x29, &o->actor.pos, 0x64, 0x80);
        }
    }
    if (o->actor.anim->seg == 10) {
        if (nmeAnimPassed(94.0f, &o->actor)) {
            sfxPlayAt(0x27, &o->actor.pos, 0x64, 0x80);
        } else if (nmeAnimPassed(105.0f, &o->actor)) {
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
            pclSpawn(PCL_HEART, &pos, &vel, 0, 0);
        }
    }
    if (o->ai.instr.op == NME_OP_JUMP) {
        if (o->ai.stepTime == 2) {
            sfxPlayAt(0x7D, &o->actor.pos, 0x64, 0x80);
        }
        o->actor.flags |= ACTOR_FLAG_KILLS_PLAYER | ACTOR_FLAG_CRUSHES;
        if (o->actor.col->onGround != 0 && o->actor.col->wasOnGround == 0) {
            sfxPlayAt(0x2A, &o->actor.pos, 0xC8, 0x80);
            quakeStartAt(&o->actor.pos, 6, 2000.0f, 1000.0f, 1, 2);
            pclRing5(&o->actor.pos, -20.0f);
            nmeSpawnRing(&o->actor.pos, 0x14, -28.5f, 0.3f);
        }
    } else {
        o->actor.flags &= ~ACTOR_FLAG_KILLS_PLAYER;
    }
}

/* The frame of a flying enemy with two looping sounds (its wings, slots 0 and
 * 1, played while animation 15, 13 or 9 runs and stopped otherwise). On
 * opcode 9 it starts animation 9 when the step begins; on opcode 2 it turns,
 * starts animation 10 once its heading is within 0.4 of a quarter turn from
 * the target heading, and when that ends snaps to it and goes back to
 * animation 5. Being hit (flag 0x04000000) tips it over for 70 frames.
 * (notes/matching/nmetype.md) */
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
    if ((o->actor.flags & ACTOR_FLAG_TOUCHED_BALL) && o->ai.attackTime == 0) {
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
 * animation frame (a real switch: 15, 9, 10, 4 in the ROM's block order), a
 * wake-up when the player or the ball comes inside 100 while it idles
 * (animation 5), and, hit (flag 8) while it is not already down, a knock-back
 * that makes it drop the ball and restart its normal program at step 3.
 * (notes/matching/nmetype.md) */
void nmeUpdateFumble(Nme *o) {
    if (o->actor.anim->seg == 6) {
        o->ai.flags |= NME_FLAG_KILLABLE;
    } else {
        o->ai.flags &= ~NME_FLAG_KILLABLE;
    }

    switch (o->actor.anim->seg) {
    case 15:
        if (nmeAnimPassed(69.0f, &o->actor)) {
            sfxPlayAt(0x38, &o->actor.pos, 0x64, 0x80);
        } else if (nmeAnimPassed(84.0f, &o->actor)) {
            sfxPlayAt(0x38, &o->actor.pos, 0x64, 0x80);
        }
        break;
    case 9:
        if (nmeAnimPassed(119.0f, &o->actor)) {
            sfxPlayAt(0x38, &o->actor.pos, 0x64, 0x80);
        } else if (nmeAnimPassed(123.0f, &o->actor)) {
            sfxPlayAt(0x38, &o->actor.pos, 0x64, 0x80);
        }
        break;
    case 10:
        if (nmeAnimPassed(87.0f, &o->actor)) {
            sfxPlayAt(0x7F, &o->actor.pos, 0x64, 0x80);
        }
        break;
    case 4:
        if (nmeAnimPassed(136.0f, &o->actor)) {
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
        o->actor.flags |= ACTOR_FLAG_NO_SPEED_CAP;
    } else {
        o->actor.flags &= ~ACTOR_FLAG_NO_SPEED_CAP;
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

/* The frame of the big enemy the pair of nmeUpdateBabySpk attends. It leaves
 * footprints and dust while it is on the ground, throws something on frames
 * 135..146 of animation 12 (the thing is bulletFire's effect 13, given a
 * collision record and a size here), and lands from a jump (animation 8) with
 * a footprint, a shake and a ring of five puffs. The ball hitting it costs a
 * hit point; at two left it knocks the ball away, sends records 1 and 2 off
 * on step 1 and starts spinning (unk188 == 2) until it is 470 from the
 * middle, where it dies. (notes/matching/nmetype.md) */
void nmeUpdateJoff(Nme *o) {
    Vec3f pos;
    Vec3f vel;
    s32 hp;
    s32 i;
    s32 n;
    f32 angle;
    /* 2*pi/5 in a local: the ROM loads it in the first block, far above the
     * loop (landed on the driver's reading of the contract;
     * notes/matching/nmetype.md). */
    f32 step = 1.2566371f;
    Pcl *pcl;
    Bullet *part;

    if (o->actor.stats->unk30 != 0) {
        o->actor.stats->unk30 = o->actor.stats->unk30 - 1;
    }

    if (o->actor.col->onGround != 0 && o->actor.shadow->groundDist <= o->actor.radius + 4.0f) {
        o->actor.flags &= ~ACTOR_FLAG_KILLS_PLAYER;
    } else {
        o->actor.flags |= ACTOR_FLAG_KILLS_PLAYER;
    }

    if (o->actor.anim->seg == 0xF) {
        if (nmeAnimPassed(33.0f, &o->actor) != 0) {
            sfxPlayAt(0xE, &o->actor.pos, 0x64, 0x80);
        } else if (nmeAnimPassed(43.0f, &o->actor) != 0) {
            sfxPlayAt(0xF, &o->actor.pos, 0x64, 0x80);
        }
    }

    if (o->actor.stats->waterState != WATER_OUT) {
        pos.x = 0.0f;
        pos.z = -55.0f;
        vec3RotateY(&pos, &pos, o->actor.rot.y);
        vecXZAddTo(&pos, &o->actor.pos);
        pos.y = o->actor.pos.y;
        waterWake(&pos, &o->actor.vel, 0, -7.5f, 5.0f, &gUpAxisAngle);
        if ((o->actor.rotVel[1] != 0.0f && gModeFrames % 3 == 0) || gModeFrames % 10 == 0) {
            vel.x = randInt(5) - 2;
            vel.y = randInt(9) + 4;
            vel.z = randInt(5) - 2;
            pos.y = pos.y - 15.0f;
            pcl = pclSpawn(PCL_AI_SPL, &pos, &vel, 0, 0);
            if (pcl != 0) {
                if (randInt(0xA) < 5) {
                    pcl->spr.flags |= SPR_FLAG_FLIP_X;
                }
            }
        }
    }

    if (o->ai.unk188 != 2) {
        if (ABS(o->actor.rotVel[1]) < 0.05) {
            o->ai.pause = 0;
            o->actor.beh->steer[1] = STEER_HALF;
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
                part->act.flags |= ACTOR_FLAG_HIT_ACTORS;
                part->sub[0].anim.life = 0xB;
                part->sub[0].anim.desc.life = 0xB;
                actorAllocParts(&part->act, ACTOR_PART_COL);
                part->act.col->spheres[0].radius = part->act.col->spheres[0].targetRadius = part->act.radius = gBulletKinds[13].radius;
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

    if (o->actor.anim->seg == 8 && o->actor.col->onGround != 0 && o->actor.col->wasOnGround == 0) {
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
            pcl = pclSpawn(PCL_SMOKE, &pos, &vel, 0, 0);
            if (pcl != 0) {
                if (i & 1) {
                    pcl->spr.flags |= SPR_FLAG_FLIP_X;
                }
                pcl->spr.scaleX *= 2;
                pcl->spr.scaleY *= 2;
                pcl->spr.anim.desc.scaleEnd = pcl->spr.anim.desc.scaleEnd << 1;
                pcl->spr.anim.desc.scaleStart = pcl->spr.anim.desc.scaleStart << 1;
            }
        }
    }

    if ((o->actor.flags & ACTOR_FLAG_TOUCHED_BALL) && o->ai.pause == 0 && gBall.col->onGround == 0 &&
        gPlayer.deathTimer == 0 && (gBall.owner == NULL || gPlayer.letGoFrames != 0)) {
        o->actor.stats->unk30 = 0x14;
        sfxPlayAt(0x75, &o->actor.pos, 0x64, 0x46);
        hp = (s8)--o->actor.stats->health;
        if (hp == 2) {
            o->actor.flags &= ~(ACTOR_FLAG_GRAVITY | ACTOR_FLAG_HIT_ACTORS | ACTOR_FLAG_HIT_WORLD);
            vecXZSub(&pos, &gBall.pos, &o->actor.pos);
            vecXZNormalize(&pos);
            vecXZAccScaled(&gBall.pos, &pos, 2.0f);
            vecXZAccScaled(&gBall.vel, &pos, 2.0f);
            vecXZAccScaled(&o->actor.vel, &pos, -15.0f);
            o->actor.flags &= ~ACTOR_FLAG_GRAVITY;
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
            o->actor.beh->steer[1] = STEER_OFF;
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

/* The frame of the second rider on enemy record 0 (nmeUpdateKirk is the
 * first): until it is let go it sits on that record's second sphere. It first
 * puts a point for the camera to look at, 70 above a spot pushed out from the
 * player towards itself, while that spot is inside 500 of the middle. Loose,
 * it walks at the player or circles the ball, and jumps on animation 7. Hit
 * by the ball going faster than 7 (or with flag 8) it either gives up
 * (playerSetState) or throws the player off and counts 250 frames down, at
 * the end of which, hit again, it dies and sends record 2 off on step 0.
 * (notes/matching/nmetype.md) */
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
        if (nmeAnimPassed(14.0f, &o->actor) || nmeAnimPassed(31.0f, &o->actor) ||
            nmeAnimPassed(41.0f, &o->actor) || nmeAnimPassed(48.0f, &o->actor) ||
            nmeAnimPassed(58.0f, &o->actor) || nmeAnimPassed(68.0f, &o->actor) ||
            nmeAnimPassed(80.0f, &o->actor) || nmeAnimPassed(90.0f, &o->actor) ||
            nmeAnimPassed(100.0f, &o->actor)) {
            sfxPlayAt(0x10, &o->actor.pos, 0x64, 0x80);
        }
        o->actor.pos = gNmes[0].actor.col->spheres[1].pos;
        o->actor.targetRot.y = o->actor.rot.y = gNmes[0].actor.rot.y;
        o->actor.anim->speed = 0.0f;
        o->actor.anim->frame = gNmes[0].actor.anim->frame;
        return;
    }

    if (o->actor.anim->seg == 15) {
        if (nmeAnimPassed(283.0f, &o->actor) || nmeAnimPassed(298.0f, &o->actor) ||
            nmeAnimPassed(311.0f, &o->actor) || nmeAnimPassed(326.0f, &o->actor)) {
            sfxPlayAt(0x10, &o->actor.pos, 0x64, 0x80);
        }
    }

    if (o->ai.unk188 >= 10) {
        o->actor.beh->turnSpeed = o->actor.beh->turnSpeed * 4.0f;
        actorSteerAngle(&o->actor, STEER_FULL);
        o->actor.beh->turnSpeed = o->actor.beh->turnSpeed / 4.0f;
        o->ai.cooldown = 2;
        o->ai.unk188 = o->ai.unk188 - 1;
        if (o->ai.unk188 < 31) {
            o->actor.targetRot.z = 0.0f;
            o->actor.targetRot.x = 0.0f;
            if (o->ai.unk188 == 30) {
                o->actor.vel.y = 10.0f;
                o->actor.col->spheres[0].targetRadius = o->actor.col->spheres[0].targetRadius - 6.0f;
            }
            if (o->ai.unk188 == 9) {
                o->ai.unk188 = 1;
            }
            return;
        }
        if ((o->ai.flags & NME_FLAG_HIT) ||
            ((o->actor.flags & ACTOR_FLAG_TOUCHED_BALL) && gBallState.kind == BALL_KIND_BOWLING && gBall.speed > 7.0f)) {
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
        ((o->actor.flags & ACTOR_FLAG_TOUCHED_BALL) && gBallState.kind == BALL_KIND_BOWLING && gBall.speed > 7.0f)) {
        if ((gPlayer.bubbleFlags & 1) || o->actor.anim->seg != 15) {
            playerSetState(PLAYER_STATE_POUND_LAND);
        } else {
            o->ai.unk188 = 250;
            playerSetState(PLAYER_STATE_POUND_LAND);
            o->actor.targetRot.z = 3.141592654f;
            o->actor.targetRot.x = 0.4f;
            o->actor.vel.y = 10.0f;
            o->actor.col->spheres[0].targetRadius = o->actor.col->spheres[0].targetRadius + 6.0f;
            gPlayerActor.vel.x *= 2.0f;
            gPlayerActor.vel.z *= 2.0f;
            gPlayerActor.damping = gPlayerDamping;
            gPlayerActor.flags |= 0x01002000;
        }
    } else {
        if (o->ai.attackTime == 0) {
            if (o->actor.col->onGround != 0 && o->actor.anim->seg == 15 && gBallState.state != BALL_STATE_DESTROYED) {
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

/* The frame of an enemy that rides on enemy record 0 (gNmes[0]) until it is
 * let go: while unk188 is 0 it sits 8 below that record's third collision
 * sphere, faces the way it faces and plays its animation frame for frame.
 * Loose (unk188 == 1) it waits to be picked up; otherwise it circles 70 out
 * from the player, climbing, until it is 250 above him, then drops, and on
 * landing leaves a footprint and shakes the camera.
 * (notes/matching/nmetype.md) */
void nmeUpdateKirk(Nme *o) {
    Vec3f point;

    if (o->ai.unk188 == 0) {
        o->actor.pos = gNmes[0].actor.col->spheres[2].pos;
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
        if (nmeAnimPassed(179.0f, &o->actor) != 0) {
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
        if (o->actor.flags & ACTOR_FLAG_NO_SPEED_CAP) {
            if (o->actor.col->planes[0] != NULL) {
                sfxPlayAt(0xD, &o->actor.pos, 0xFF, 0x80);
                animPlay(&o->actor, 4, 0, 0, 0.0f);
                nmeSpawnRing(&o->actor.pos, 0x1E, -o->actor.radius / 1.1, -0.7f);
                quakeStartAt(&o->actor.pos, 5, 5000.0f, 2500.0f, 1, 3);
                o->ai.cooldown = 0x7D0;
                o->ai.attackTime = 0;
                o->ai.flags |= NME_FLAG_KILLABLE;
                o->actor.flags &= ~(ACTOR_FLAG_HITS_BALL | ACTOR_FLAG_KILLS_PLAYER | ACTOR_FLAG_NO_SPEED_CAP);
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
                o->actor.flags |= ACTOR_FLAG_HITS_BALL | ACTOR_FLAG_KILLS_PLAYER | ACTOR_FLAG_NO_SPEED_CAP;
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
 * up. The player only when he can be (not riding, no cutscene).
 * (notes/matching/nmetype.md) */
void nmeRingPush(Footprint *p) {
    Vec3f dir;
    f32 d;

    if (p->alpha > 0x14) {
        if (gPlayerActor.col->onGround != 0 && !(gPlayer.bubbleFlags & 1) && gPlayerStats[PSTAT_HURT_FRAMES] == 0 && gPlayer.deathTimer == 0) {
            vecXZSub(&dir, &gPlayerActor.pos, &p->pos);
            d = sqrtf(dir.x * dir.x + dir.z * dir.z);
            if (d < p->size * 10.0f && p->size * 7.5 < d) {
                playerDamage(2, 1);
                vecXZAccScaled(&gPlayerActor.vel, &dir, 8.0f / d);
                gPlayerActor.flags |= 0x2000;
                gPlayerActor.vel.y = 6.0f;
            }
        }
        if (gBall.col->onGround != 0) {
            vecXZSub(&dir, &gBall.pos, &p->pos);
            d = sqrtf(dir.x * dir.x + dir.z * dir.z);
            if (d < p->size * 10.0f && p->size * 7.0f < d) {
                vecXZAccScaled(&gBall.vel, &dir, 6.0f / d);
                gBall.vel.y = 6.0f;
            }
        }
    }
}

/* Leaves a footprint particle at `pos`: n frames long, raised by `a`, of size
 * `b`. On level 13 it is kept at least 0.5 up. (notes/matching/nmetype.md) */
void nmeSpawnRing(Vec3f *pos, s32 n, f32 a, f32 b) {
    Footprint *p;

    p = jalloc(sizeof(Footprint), 1, "Footprnt");
    if (footprintInit(p, pos, NULL, n / 2 + 1, n, gTexBlastRing, 6, 0x800) != 0) {
        p->pos.y = p->pos.y + a;
        if (gGameState[0].level == LEVEL_ATLANTIS_BOSS) {
            if (p->pos.y < 0.5) {
                p->pos.y = 0.5f;
            }
        }
        p->alpha = 0x96;
        p->size = 0.0f;
        p->alphaTo = 0;
        p->alphaStep = p->alpha / (f32)n;
        p->normal = gUpAxisAngle.xyz;
        p->sizeRate = b;
        footprintLink(p);
    }
}

/* Zeroes a vector through its address, as the header's vector macros do
 * theirs; this one is this file's.  Required at 0x801A0EDC: see
 * nmeUpdateRobot. */
#define VZERO(v) { (v)->x = (v)->y = (v)->z = 0.0f; }

/* The frame of the boss that carries three moving objects of the level: its
 * hands (objects 1 and 2, kept at its second and third spheres, offset
 * sideways by its scale) and a third (object 3). It scales with its size as
 * nmeUpdateSpank's does (type 38's scale). When the player has carried the
 * ball onto object 2 the fight ends: everything is stopped and the ball is
 * drawn to object 3, then the level's ending starts. Otherwise it circles,
 * slams its hands (animations 11/12, `landed` when a hand meets its rest
 * height) and chases. Anyone standing under a descending hand is squashed
 * (playerDie, ballDestroy). (notes/matching/nmetype.md) */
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
        sRobotBallInGoal = 0;
    }
    if (sRobotBallInGoal != 0 || (gBall.owner == &gPlayerActor && platFind(2)->act.pos.y < platFind(2)->halfExt.y + 10.0f)) {
        pl = platFind(3);
        VSUB(&v, &pl->act.pos, &gBall.pos);
        d = VEC_LEN(&v);
        if (sRobotBallInGoal != 0) {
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
                    gGameState[0].exitReason = EXIT_NEXT_LEVEL;
                    gBall.flags &= ~(ACTOR_FLAG_HIT_ACTORS | ACTOR_FLAG_HIT_WORLD);
                }
            } else {
                vec3AccScaled(&gBall.pos, &v, 5.0f);
            }
            return;
        }
        if (d < 50.0f) {
            sRobotBallInGoal = 1;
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
    VSUB(&v, &o->actor.col->spheres[1].pos, &o->actor.pos);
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
    VSUB(&v, &o->actor.col->spheres[2].pos, &o->actor.pos);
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
        o->actor.col->spheres[0].radius = o->actor.col->spheres[0].targetRadius = o->actor.beh->sphereRadius / 20.0f;
        sRobotBallInGoal = 0;
        D_801F01C8 = 0;
        gCamEye.flags = 0;
        gCamEye.col->planes[0] = NULL;
        o->ai.unk18C = 3.0f;
        o->ai.unk188 = 0;
    }
    o->actor.scale.y = o->actor.scale.z = o->actor.scale.x = o->actor.col->spheres[0].radius / o->actor.beh->sphereRadius * gNmeTypes[38].scale;
    o->actor.shadow->size = o->actor.col->spheres[0].radius * 0.8;
    o->actor.beh->accel = o->actor.scale.x * 3.4 / gNmeTypes[38].scale;
    o->actor.beh->moveSpeed = o->actor.scale.x * 3.4 / gNmeTypes[38].scale;
    o->actor.pos.y = o->actor.scale.x * 250.0f / gNmeTypes[38].scale;
    o->actor.vel.y = 0.0f;
    o->actor.stats->unk08 = 0;

    if (gPlayerActor.col->onGround != 0 && gPlayerActor.col->plats[2] != NULL && gPlayerActor.col->plats[2]->act.vel.y < 0.0f) {
        for (i = 0; i < 4; i++) {
            if (gPlayerActor.col->planes[i] != NULL && gPlayerActor.col->planes[i]->n.y < 0.0f) {
                playerDie(PLAYER_HIT_CRUSH);
                gPlayerActor.flags &= ~(ACTOR_FLAG_GRAVITY | ACTOR_FLAG_HIT_WORLD);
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
        gPlayerActor.flags &= ~(ACTOR_FLAG_GRAVITY | ACTOR_FLAG_HIT_WORLD);
    }
    if (gBall.col->onGround != 0 && gBall.col->plats[2] != NULL && gBall.col->plats[2]->act.vel.y < 0.0f) {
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
    VSUB(&v, &o->actor.col->spheres[2].pos, &o->actor.pos);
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
        o->actor.flags &= ~ACTOR_FLAG_HIT_ACTORS;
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
        if (nmeAnimPassed(43.0f, &o->actor)) {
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

/* The frame of a boss that shrinks when it is hurt. Its size (the last
 * sphere's radius) eases towards its target a step of at most 1 a frame and
 * drives its scale, its shadow and its height off the ground. Then by
 * animation: 10 stops and braces; 5 sits buried until the ball hits it hard
 * enough (then it winds up, unk18C counting); 11 is the jump out and the
 * landing; 12 turns on the player and charges; 6 is the stunned state, in
 * which a hit costs a hit point and a quarter of its size and throws the
 * player off; 7 walks back to its hole; 9 chases the player until he is past
 * it or far enough away. (notes/matching/nmetype.md) */
void nmeUpdateSpank(Nme *o) {
    Vec3f v;
    f32 d;

    if (o->actor.col->spheres[7].targetRadius != o->actor.col->spheres[7].radius) {
        o->actor.col->spheres[7].radius = o->actor.col->spheres[7].radius + MIN(MAX(-1.0f, (o->actor.col->spheres[7].targetRadius - o->actor.col->spheres[7].radius) / 4.0f), 1.0f);
    }
    if (gModeFrames == 1) {
        o->actor.col->spheres[7].radius = o->actor.col->spheres[7].targetRadius = o->actor.beh->sphereRadius / 2.0f;
    }
    o->ai.target.y = (gNmeTypes[40].scale - o->actor.scale.y) * 35.0f / 0.04;
    o->actor.scale.y = o->actor.scale.z = o->actor.scale.x = o->actor.col->spheres[7].radius / o->actor.beh->sphereRadius * gNmeTypes[40].scale;
    o->actor.shadow->size = o->actor.col->spheres[7].radius * 0.8;
    o->actor.col->spheres[1].targetRadius = o->actor.col->spheres[7].targetRadius * 20.0f / o->actor.beh->sphereRadius;
    if (o->actor.stats->unk30 != 0) {
        o->actor.stats->unk30 = o->actor.stats->unk30 - 1;
    }
    if (gModeFrames % 50 == 0) {
        if (randInt(20) < 5) {
            sfxPlayAt((s16)(randInt(2) + 0x73), &o->actor.pos, 0x64, 0x80);
        }
    }
    o->actor.flags &= ~ACTOR_FLAG_NO_SPEED_CAP;
    o->actor.flags &= ~(ACTOR_FLAG_KILLS_PLAYER | ACTOR_FLAG_BURSTS_BALL);
    if (o->actor.anim->seg == 8) {
        if (nmeAnimPassed(172.0f, &o->actor)) {
            sfxPlayAt(0x52, &o->actor.pos, 0x96, 0x80);
        }
    }

    if (o->actor.anim->seg == 10) {
        o->actor.vel.x = o->actor.vel.y = o->actor.vel.z = 0.0f;
        actorAccelForward(&o->actor, 2.0f, 20.0f);
    } else if (o->actor.anim->seg == 5) {
        o->actor.pos.y = (gNmeTypes[40].scale - o->actor.scale.y) * 35.0f / 0.04;
        if (nmeAnimPassed(67.0f, &o->actor) || nmeAnimPassed(79.0f, &o->actor)) {
            sfxPlayAt(0x50, &o->actor.pos, 0x32, 0x80);
        }
        o->actor.vel.y = 0.0f;
        o->actor.flags &= ~(ACTOR_FLAG_GRAVITY | ACTOR_FLAG_HIT_WORLD);
        o->actor.col->onGround = 0;
        o->actor.col->planes[0] = NULL;
        if (o->ai.unk18C == 0.0f && (o->actor.flags & ACTOR_FLAG_TOUCHED_BALL)) {
            if (D_801F01E0 < sqrtf(gBall.vel.x * gBall.vel.x + gBall.vel.y * gBall.vel.y + gBall.vel.z * gBall.vel.z)) {
                if (gBall.owner == NULL || gPlayer.letGoFrames != 0) {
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
            o->actor.flags |= ACTOR_FLAG_NO_SPEED_CAP;
            if (o->ai.unk18C == 15.0f) {
                o->actor.vel.y = D_801F01E4;
                o->actor.vel.z = D_801F01E8;
                o->actor.anim->frame = 113.2f;
                o->ai.unk18C = 1.0f;
                o->actor.flags |= ACTOR_FLAG_GRAVITY;
                o->actor.col->spheres[0].targetRadius = o->actor.col->spheres[7].targetRadius * 25.0f / o->actor.beh->sphereRadius;
            }
            if (o->actor.vel.y < 0.0f) {
                o->actor.flags |= ACTOR_FLAG_HIT_WORLD;
            }
            if (nmeAnimPassed(116.0f, &o->actor)) {
                sfxPlayAt(0x52, &o->actor.pos, 0xFF, 0x80);
                quakeStartAt(&o->actor.pos, 0xA, 2000.0f, 1000.0f, 1, 2);
                pclRing5(&o->actor.pos, -25.0f);
            }
            if (o->actor.col->onGround != 0 && (o->actor.flags & ACTOR_FLAG_HIT_WORLD)) {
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
        o->actor.flags |= ACTOR_FLAG_GRAVITY | ACTOR_FLAG_HIT_WORLD;
        if (o->actor.anim->seg == 1) {
            o->actor.col->spheres[0].targetRadius = o->actor.col->spheres[7].targetRadius * 32.0f / o->actor.beh->sphereRadius;
        } else if (o->actor.anim->seg == 0xC) {
            o->actor.flags |= ACTOR_FLAG_NO_SPEED_CAP;
            o->actor.flags |= ACTOR_FLAG_KILLS_PLAYER | ACTOR_FLAG_BURSTS_BALL;
            vecXZSub(&v, &gPlayerActor.pos, &o->actor.col->spheres[1].pos);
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
                o->actor.col->spheres[7].targetRadius -= o->actor.beh->sphereRadius / 4.0f;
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
                    gPlayerActor.damping = gPlayerDamping;
                    nmeStartHelperAttacks();
                }
            }
        } else if (o->actor.anim->seg == 7) {
            o->actor.flags &= ~ACTOR_FLAG_HIT_WORLD;
            o->actor.col->onGround = 0;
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
            if (nmeAnimPassed(32.0f, &o->actor)) {
                sfxPlayAt(0x52, &o->actor.pos, 0x32, 0x80);
            }
            o->actor.flags |= ACTOR_FLAG_NO_SPEED_CAP;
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

/* The frame of one of a pair of enemies (records 1 and 2 of gNmes; the other
 * of the pair is record 3 - unkD4->unk02). Whichever of them the ball
 * (gBall.owner) is with runs its normal program from step 1 and hands over
 * after a while; the other chases the ball (nmeMoveToXZ), and when its
 * animation 10 ends it sends its partner off on step 4. Flag 8 of unk198
 * knocks the holder down (the ball is thrown, actorPushAlongHeading) or stuns
 * the other; animation 6 is the stunned state with stars over the head
 * (nmeSpinParticles) and a countdown in unk18C. (notes/matching/nmetype.md) */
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
        if (playerHoldsBall()) {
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
                nmeGrab(o, &gVec3Zero, 2, 0x20080);
            }
        }
        actorAccelForward(&o->actor, o->actor.beh->accel, o->actor.beh->moveSpeed);
        o->actor.col->spheres[1].targetRadius = 0.0f;
    } else {
        o->actor.col->spheres[1].targetRadius = 15.0f;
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
            if (gBallState.state != BALL_STATE_DESTROYED) {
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

/* Starts the attack of enemies 1 and 2 at step 2 for 300 frames unless they
 * are attacking. Field reads through gNmes[i] and calls with &gNmes[i] give
 * the ROM's two induction variables. */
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

/* Whether the animation frame crossed x this step: x <= frame < x + speed.
 * Non-static __inline: nmeUpdateEvilGlove open-codes it three times. */
__inline s32 nmeAnimPassed(f32 x, Actor *a) {
    ActAnim *s = a->anim;

    if ((x <= s->frame) && (s->frame < (x + s->speed))) {
        return 1;
    }
    return 0;
}

/* NME_REGGIE: every tenth frame in clip 15 a footstep sound (the remainder
 * spelling is the ROM's, notes/matching/nmetype.md). */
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

/* Defined lower in this file; both take or return what default promotions
 * would change. */
static void nmeTrailParticles(Nme *o, Vec3f *vel);

/* NME_EVILGLOVE: the boss six levels share (0xD, 0xE, 0x12, 0x17, 0x21,
 * 0x26) and the set pieces of three more:
 *  - level 0x26 carries a second model on gPlayer.bladesActor, dropped when the
 *    boss dies;
 *  - level 0x27 trails two particles a frame (nmeTrailParticles);
 *  - level 0x28 flies, leaves smoke from its last two positions
 *    (bulletSpawnScaled), and when the tenth cameo entry comes up above 270
 *    runs a 0x4E-frame countdown that shakes enemy 0;
 *  - level 0x12 has a bomb (gBossWeapon) that goes off on frame
 *    sEvilGloveAppearFrame, after which the boss grows to its type's scale and bobs.
 * Common to all: the sounds of animations 4, 6 and 2, death in animation 6,
 * and what it fires in animation 0 (notes/matching/nmetype.md). */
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
        if (gGameState[0].level == LEVEL_CARNIVAL_BOSS) {
            for (sEvilGloveProp = gActors.sentinel.next; sEvilGloveProp != &gActors.sentinel; sEvilGloveProp = sEvilGloveProp->next) {
                if (sEvilGloveProp->kind == ACTOR_KIND_BKG_ANIM) {
                    break;
                }
            }
        }
        if (gGameState[0].level == LEVEL_SPACE_BOSS_1) {
            o->ai.bobPeriod = 5;
            o->ai.bobAmp = 0.2f;
            powerUpLoadModel(&gPlayer.bladesActor, 0, 0.2f);
            gPlayer.bladesActor.pos.x = gPlayer.bladesActor.pos.y = gPlayer.bladesActor.pos.z = 0.0f;
            sfxSlotStart(&o->sfx[1], 0x138, 0x3C, &gPlayer.bladesActor.pos, 0xCD);
            gPlayer.bladesActor.owner = &o->actor;
            gPlayer.bladesActor.scale.x = 0.15f;
            gPlayer.bladesActor.scale.y = 0.05f;
            gPlayer.bladesActor.scale.z = 0.15f;
            gPlayer.bladeSpin = gGravity;
        }
        if (gGameState[0].level == LEVEL_SPACE_BOSS_2) {
            sEvilGloveTimer = 0;
            o->actor.rot.x = o->actor.targetRot.x = 1.5707964f;
            sfxSlotStart(&o->sfx[0], 0x156, 0x28, &o->actor.pos, 0x50);
        } else if (gGameState[0].level == LEVEL_SPBTWEEN) {
            sfxSlotStart(&o->sfx[1], 0x156, 0x28, &o->actor.pos, 0x50);
        }
    }
    if (gGameState[0].level == LEVEL_SPBTWEEN) {
        v.x = 0.0f;
        v.y = -7.0f;
        v.z = 0.0f;
        VADD(&v, &o->actor.vel, &v);
        nmeTrailParticles(o, &v);
        if (o->actor.anim->seg != 4 && o->ai.step == 5) {
            animPlay(&o->actor, 4, 0, 0, 1.5f);
        }
    }
    if (gGameState[0].level == LEVEL_SPACE_BOSS_2) {
        sEvilGlovePos[sEvilGlovePosIdx] = o->actor.pos;
        gCamera.sideLeadOn = 0;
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
            o->actor.flags &= ~ACTOR_FLAG_SPIN;
            actorAccelFacing(&o->actor, 15.0f, 15.0f);
            o->actor.flags |= ACTOR_FLAG_SPIN;
            o->actor.rot.x = angleWrap(o->actor.rot.x + 1.570796327);
            o->actor.targetRot.y = o->actor.rot.y = angleWrap(yaw + D_801F0204 * 2.0f);
            eulerToQuat(&o->actor.orient, &o->actor.rot.x);
            gEulerOrder[0] = 1;
            gEulerOrder[1] = 2;
            gEulerOrder[2] = 0;
        } else if (gNmes[0].actor.stats->health == 0) {
            o->actor.flags |= ACTOR_FLAG_SPIN;
        } else {
            o->actor.flags &= ~ACTOR_FLAG_SPIN;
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
                        sfxPlayAt(SFX_STEP_1, &gNmes[0].actor.pos, 0xC8, 0xDC - (sEvilGloveTimer - 0x39) * 5);
                    } else if (gModeFrames % 4 == 2) {
                        sfxPlayAt(SFX_STEP_2, &gNmes[0].actor.pos, 0xC8, 0xDC - (sEvilGloveTimer - 0x39) * 5);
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
                nmeTrailParticles(o, &gVec3Zero);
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
        if (nmeAnimPassed(218.0f, &o->actor)) {
            sfxPlayAt(0xA5, &o->actor.pos, 0x64, 0x8C);
        }
        if (o->actor.anim->ended == 7) {
            screenFadeSet(0xFF, 0, 0, 0x12C, 0);
            nmeKill(o);
            if (gGameState[0].level == LEVEL_CARNIVAL_BOSS) {
                actorLoadModel(&gBossWeapon, "bomb.ndo", 0.0f, 300.0f, 0.0f, 0);
                pclBurst(&sEvilGloveProp->pos, 5, PCL_STAR);
                pclSpawn(PCL_POPB, &sEvilGloveProp->pos, &gVec3Zero, 0, 0);
                actorFree(sEvilGloveProp);
                gBossWeapon.flags |= ACTOR_FLAG_NO_PLANES;
                gBossWeapon.flags &= ~ACTOR_FLAG_GRAVITY;
                gBossWeapon.scale.x = 0.05f;
                gBossWeapon.scale.y = 0.05f;
                gBossWeapon.scale.z = 0.05f;
                actorLink(&gBossWeapon);
                gBossWeapon.beh->sphereRadius = 20.0f;
                gBossWeapon.beh->damping = 0.9f;
                gBossWeapon.beh->maxSpeed = 28.0f;
                gBossWeapon.beh->moveSpeed = 28.0f;
                gBossWeapon.col->spheres[0].radius = 20.0f;
                gBossWeapon.beh->bounce = 0.5f;
                gBossWeapon.damping = 0.9f;
                gBossWeapon.pos.y = -5000.0f;
            } else if (gGameState[0].level == LEVEL_SPACE_BOSS_1) {
                sfxSlotStop(&o->sfx[1]);
                gPlayer.bladesActor.model = NULL;
                actorUnlink(&gPlayer.bladesActor);
            }
            return;
        }
        v.x = randInt(0x19) - 12;
        v.y = randInt(0x19) - 12;
        v.z = randInt(0x19) - 12;
        VADD(&v, &v, &o->actor.pos);
        pclSpawn(PCL_GLOW, &v, &gVec3Zero, 0, 0);
    } else {
        sEvilGloveDyingSfx = 0;
    }

    if (gGameState[0].level == LEVEL_CARNIVAL_BOSS) {
        sEvilGloveProp->anim->speed = 0.87f;
        gBossWeapon.pos.y = 39.0f;
        gBossWeapon.flags = ACTOR_FLAG_NO_PLANES;
        o->actor.flags &= ~0x100;
        if (gModeFrames >= sEvilGloveAppearFrame) {
            if (gModeFrames == sEvilGloveAppearFrame) {
                sfxPlayAt(0x1B, &gVec3Zero, 0x64, 0x78);
                sfxPlayAt(0x68, &gVec3Zero, 0x64, 0x78);
                pclBurst(&o->actor.pos, 5, PCL_STAR);
                pclSpawn(PCL_POPB, &o->actor.pos, &gVec3Zero, 0, 0);
                for (i = 0; i < 10; i++) {
                    v.x = randInt(0xB) - 5;
                    v.z = randInt(0xB) - 5;
                    v.y = randInt(6) + 3;
                    p = pclSpawn(PCL_P, &o->actor.pos, &v, 0, 0);
                    if (p != NULL) {
                        p->act.timer = 5;
                        p->act.beh->damping = 0.6f;
                        p->act.damping = 0.6f;
                    }
                }
            }
            o->actor.scale.y = o->actor.scale.z = o->actor.scale.x = gNmeTypes[42].scale * 0.1 + o->actor.scale.x * 0.9;
            gBossWeapon.scale.y = o->actor.scale.x * 0.05 / gNmeTypes[42].scale;
            gBossWeapon.scale.x = gBossWeapon.scale.y * 0.6;
            gBossWeapon.scale.z = ABS(sineWave(6.0f, gModeFrames, -sEvilGloveAppearFrame) * MAX(sEvilGloveAppearFrame + 0x82 - gModeFrames, 15) * D_801F01F4) + 0.035;
            v.x = v.z = 0.0f;
            v.y = D_801F01F0 * gBossWeapon.scale.z;
            gBossWeapon.rot.z = sineWave(8.0f, gModeFrames, -sEvilGloveAppearFrame) * 0.3;
            gBossWeapon.rot.y = 0.0f;
            vec3RotateAxis(&v, &v, gBossWeapon.rot.z, AXIS_Z);
            vecXZCopy(&o->actor.pos, &v);
            o->actor.pos.y = v.y + gBossWeapon.pos.y;
            o->actor.rot.z = gBossWeapon.rot.z;
            if (o->actor.pos.y > o->actor.prevPos.y) {
                if (D_8029F118 == 0) {
                    sfxPlayAt(0x68, &gVec3Zero, MIN(MAX(0x32, 0xDC - gModeFrames), 0x64), randInt(0x1F) + 0x69);
                    D_8029F118 = 1;
                }
            } else {
                D_8029F118 = 0;
            }
        } else {
            o->actor.scale.x = o->actor.scale.y = o->actor.scale.z = 0.0f;
            gBossWeapon.scale.z = 0.0f;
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
    } else if (gGameState[0].level == LEVEL_PREHIST_BOSS) {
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
        case LEVEL_ATLANTIS_BONUS:
        case LEVEL_CARNIVAL_BOSS:
        case LEVEL_PIRATES_BOSS:
        case LEVEL_SPACE_BOSS_1:
            if (nmeAnimPassed(86.0f, &o->actor)) {
                sfxPlayAt(0xAF, &o->actor.pos, 0x64, 0x80);
            }
            if (nmeAnimPassed(89.0f, &o->actor)) {
                e = bulletFire(&o->actor, 2, 1);
                e->act.flags &= ~ACTOR_FLAG_HIT_WORLD;
                e->effect = e->castKind = 2;
                switch (gGameState[0].level) {
                case LEVEL_PIRATES_BOSS:
                    e->act.flags &= ~ACTOR_FLAG_HIT_ACTORS;
                    if (gNmes[1].ai.effectTime[NME_EFFECT_FROG] > 0x32) {
                        e->target = &gNmes[1].actor;
                    } else if (gNmes[2].ai.effectTime[NME_EFFECT_FROG] > 0x32) {
                        e->target = &gNmes[2].actor;
                    } else {
                        e->target = &gNmes[0].actor;
                    }
                    break;
                case LEVEL_ATLANTIS_BONUS:
                    e->target = &gPlayerActor;
                    break;
                case LEVEL_CARNIVAL_BOSS:
                case LEVEL_SPACE_BOSS_1:
                    e->target = &gNmes[0].actor;
                    break;
                }
            }
            break;
        case LEVEL_ATLANTIS_BOSS:
        case LEVEL_FEAR_BOSS:
            if (89.0f <= o->actor.anim->frame && o->actor.anim->frame <= 100.0f) {
                if (o->sfx[0].handle == 0) {
                    sfxSlotStart(&o->sfx[0], 0x3E, 0x64, &o->actor.pos, 0x80);
                }
                if (gGameState[0].level == LEVEL_ATLANTIS_BOSS) {
                    v.x = v.z = 0.0f;
                    if (500.0f < gNmes[0].actor.pos.y) {
                        v.y = 36.0f;
                    } else if (500.0f < gNmes[1].actor.prevPos.y) {
                        v.y = 84.0f;
                    } else {
                        v.y = 120.0f;
                    }
                    if (gModeFrames % 3 == 0) {
                        pclBurst(&v, 5, PCL_STAR);
                    }
                } else if (gGameState[0].level == LEVEL_FEAR_BOSS) {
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
        o->actor.col->spheres[0].radius = o->actor.col->spheres[0].targetRadius = o->actor.beh->sphereRadius / 2.0f;
        o->actor.anim->frame = 1.0f;
    }
    o->actor.scale.y = o->actor.scale.z = o->actor.scale.x =
        o->actor.col->spheres[0].radius / o->actor.beh->sphereRadius * gNmeTypes[40].scale;
    o->actor.shadow->size = o->actor.col->spheres[0].radius * 0.8;
}

/* Spawns one effect node of kind `kind` at *pos (jittered by -10..10 on each
 * axis) moving with *vel, and scales its two size pairs: 0x118/0x150 and the
 * four signed halfwords by startScale, 0x11A/0x152 by endScale.
 * (notes/matching/nmetype.md) */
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

/* Copies a vector through two addresses, as the header's vector macros take
 * theirs; this one is this file's.  Required at 0x801A4C7C: see
 * nmeUpdateEvilRobot. */
#define VCOPY(d, s) { *(d) = *(s); }

/* The frame of the boss with two arms, each a pair of the level's moving
 * objects (ids n + 1 and n + 4, spheres n + 1 and n + 4 of its own). The
 * player's radius is 180 while it lives. sEvilRobotPartHealth is what the two
 * arms and the body can still take: an arm is hit when either of its objects'
 * path countdowns is running, the body (once both arms are gone and
 * unkD4->unk00 is 1) when its flag 0x4000000 is up. A hit turns the boss 0.35
 * away and starts a 20-frame guard; an arm's third hit throws its two objects
 * off spinning, with ten sparks. Damaged parts smoke. With the body's third
 * hit unkD4->unk00 is 0: it sinks, smoking and bursting, and dies below three
 * quarters of its unk30. Alive it bobs (sineWave), leaves two coloured
 * particles every other frame, rises to 2000 and comes down to 350 on the
 * timer unk188, turns to the player, and in animations 5 and 6 picks its next
 * attack (10 both arms, 0 and 1 one each, 11 and 12 the body's); animations
 * 11, 12, 10, 0 and 1 fire bulletFire's effects at a clip frame each.
 * (notes/matching/nmetype.md) */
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

    gPlayerActor.col->spheres[0].radius = gPlayerActor.col->spheres[0].targetRadius = gPlayerActor.beh->sphereRadius = 180.0f;
    sEvilRobotBobFrames++;
    if (o->actor.stats->unk30 != 0) {
        o->actor.stats->unk30 = o->actor.stats->unk30 - 1;
    }
    if (gModeFrames == 1) {
        sEvilRobotPartHealth[0] = sEvilRobotPartHealth[1] = sEvilRobotPartHealth[2] = 3;
        if (gPalAnimTex[sEvilRobotPalTex] != 0) {
            gPalAnimTex[sEvilRobotPalTex]->palSpeed = 8;
        }
    }
    if (o->actor.stats->health == 1) {
        if (gPalAnimTex[sEvilRobotPalTex] != 0) {
            gPalAnimTex[sEvilRobotPalTex]->palSpeed = 8;
        }
        if ((o->actor.flags & ACTOR_FLAG_TOUCHED_BALL) && gEvilRobotPartCooldown[2] == 0) {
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
        VCOPY(&e->act.pos, &o->actor.col->spheres[3].pos);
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
                e->act.flags &= ~ACTOR_FLAG_HURTS_PLAYER;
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
                VCOPY(&e->act.pos, &o->actor.col->spheres[i + 1].pos);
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
                        e->act.flags &= ~ACTOR_FLAG_HURTS_PLAYER;
                    }
                    sfxPlayAt(0x6A, &pl1->act.pos, 0x64, 0x80);
                    o->actor.col->spheres[sEvilRobotArm + 1].posPlat = o->actor.col->spheres[sEvilRobotArm + 1].rotPlat = 0;
                    o->actor.col->spheres[sEvilRobotArm + 4].posPlat = o->actor.col->spheres[sEvilRobotArm + 4].rotPlat = 0;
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
        p = pclSpawn(PCL_PUFF, &v, &w, 0, 0);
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
        p = pclSpawn(PCL_PUFF, &v, &w, 0, 0);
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
                o->actor.flags |= ACTOR_FLAG_NO_SPEED_CAP;
                v.x = o->actor.pos.x;
                v.y = 2000.0f;
                v.z = o->actor.pos.z;
                nmeMoveTo(o, &v, 100.0f, 2);
            } else {
                o->sfx[0].level = MIN(o->sfx[0].level + 2, 0xA0);
                o->actor.beh->accel = 10.0f;
                o->actor.flags &= ~ACTOR_FLAG_NO_SPEED_CAP;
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
        if (nmeAnimPassed(178.0f, &o->actor)) {
            sfxPlayAt(0x78, &o->actor.pos, 0x8C, 0x32);
        }
        if (nmeAnimPassed(210.0f, &o->actor)) {
            sfxPlayAt(0x78, &o->actor.pos, 0x8C, 0x32);
            o->ai.unk188 = D_801F021C + 1;
        }
        if (nmeAnimPassed(198.0f, &o->actor) && sEvilRobotLastShot + 5 < gModeFrames) {
            sEvilRobotLastShot = gModeFrames;
            o->ai.shotMode = 2;
            bulletFire(&o->actor, BULLET_SPIDERBOMB, 0);
            sfxPlayAt(0x5D, &o->actor.pos, 0x8C, 0x32);
        }
        break;
    case 12:
        if (nmeAnimPassed(156.0f, &o->actor) && sEvilRobotLastShot + 5 < gModeFrames) {
            sEvilRobotLastShot = gModeFrames;
            o->ai.shotMode = 1;
            bulletFire(&o->actor, BULLET_BOLT, 0);
            sfxPlayAt(0x54, &o->actor.pos, 0x8C, 0x32);
        }
        if (o->actor.anim->qSeg[0] == ANIM_NO_SEG) {
            if (o->actor.anim->ended == 0xD || 175.5 <= o->actor.anim->frame) {
                o->actor.anim->seg = 5;
                o->actor.anim->speed = 0.0f;
                o->actor.anim->loop = 1;
            }
        }
        break;
    case 10:
        if (nmeAnimPassed(65.0f, &o->actor) && sEvilRobotLastShot + 5 < gModeFrames) {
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
        if (nmeAnimPassed(93.0f, &o->actor) && sEvilRobotLastShot + 5 < gModeFrames) {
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
        if (nmeAnimPassed(121.0f, &o->actor) && sEvilRobotLastShot + 5 < gModeFrames) {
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
 * enemy: the offset (+-sTrailOffsetX, sTrailOffsetY, 4) turned by its
 * orientation. Each has flag 0x800000 cleared and its three sizes jittered by
 * the same -55..54. (notes/matching/nmetype.md) */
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
    p = pclSpawn(PCL_SFAIR2, &pos, vel, 0, 0);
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
    p = pclSpawn(PCL_SFAIR2, &pos, vel, 0, 0);
    if (p != NULL) {
        p->act.flags &= ~0x800000;
        r = randInt(0x6E) - 0x37;
        p->spr.scaleX = p->spr.scaleX + r;
        p->spr.scaleY = p->spr.scaleY + r;
        p->spr.anim.desc.scaleStart = p->spr.anim.desc.scaleStart + r;
    }
}

/* NME_HUBCHICKEN: the hub chickens. Now and then one clucks and puffs up;
 * when Glover presses the button next to one it plays the level's tune of
 * eight notes (a cheat's code, gCheats[n].code, played
 * through gCheatNotes), one every 15 frames
 * (notes/matching/nmetype.md). */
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
                sHubChickTimer = gHubChickTimes[x];
                p = sHubChickNode;
                for (i = 0; i < p->unk10; i++) {
                    p->unk20[i].unk04 += 20.0f;
                }
            }
        }
    }

    if (o->ai.unk188 == 0) {
        if (gPads[gPadPort].pressed[PAD_B] != 0) {
            if (vec3DistSq(&gPlayerActor.pos, &o->actor.col->spheres[0].pos) < 6400.0f) {
                o->ai.unk188 = 1;
                switch (gGameState[0].level) {
                case LEVEL_HUB_1: o->ai.unk18C = 7.0f; break;
                case LEVEL_HUB_2: o->ai.unk18C = 10.0f; break;
                case LEVEL_HUB_3: o->ai.unk18C = 11.0f; break;
                case LEVEL_HUB_4: o->ai.unk18C = 13.0f; break;
                case LEVEL_HUB_5: o->ai.unk18C = 20.0f; break;
                case LEVEL_HUB_6: o->ai.unk18C = 21.0f; break;
                case LEVEL_HUB_7: o->ai.unk18C = 5.0f; break;
                case LEVEL_HUB_8:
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
                gPads[gPadPort].pressed[PAD_B] = 0;
                gPads[gPadPort].down[PAD_B] = 0;
                gPads[gPadPort].ignore[PAD_B] = 1;
                gPads[gPadPort].sincePressed[PAD_B] = 0xF423F;
                gPlayerStats[PSTAT_HEALTH] = 3;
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
            x = gCheats[(s32) o->ai.unk18C].code[q];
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
    if (gGameState[0].level >= LEVEL_HUB_1) {
        if (gGameState[0].level < LEVEL_HUB_4) {
            return 2;
        }
        if (gGameState[0].level < LEVEL_HUB_6) {
            return 1;
        }
    }
    return 0;
}
