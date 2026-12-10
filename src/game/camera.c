#include "common.h"
#include "types.h"
#include "actor.h"
#include "anim.h"
#include "ball.h"
#include "bullet.h"
#include "camera.h"
#include "collide.h"
#include "draw.h"
#include "game.h"
#include "input.h"
#include "jalloc.h"
#include "landload.h"
#include "light.h"
#include "main.h"
#include "maths.h"
#include "menu.h"
#include "nme.h"
#include "nmeai.h"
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
#include "wind.h"

/* THIS OBJECT'S UNINITIALISED GLOBALS: its .bss, vram [0x8028F8E0,
 * 0x8028FB9C), in the order include/variables.h declares them (address
 * order; COMM_IN_ORDER keeps it): the scene's eye, the camera behind it (on
 * 8 by the global ladder: the word at 0x8028F9C4 is the ladder's padding on
 * this reading, see Camera in include/structs.h for the open question of the
 * base), and a word only src/game/input.c reads, which lies in this block
 * because no block can start at 0x8028FB98 (notes/DATA_HIGH_EXTENTS.md). */
Actor gCamEye;
Camera gCamera;
s32 D_8028FB98;

/* The two actor sub-objects this file writes to (tags from include/structs.h;
 * only the members this file touches are named). */

/* A surface an actor touches; it opens with the plane's normal (src/
 * player.c has the rest of it). */
typedef struct ObjPlane {
    /* 0x00 */ Vec3f n;
} Plane;

#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif

/* THIS OBJECT'S INITIALISED GLOBALS: its .data, vram [0x801EEB70,
 * 0x801EEBC8), DEFINED here in the ROM's order (glover.yaml;
 * notes/DATA_HIGH_EXTENTS.md has the extent's evidence, notes/STITCH_FREE.md
 * the rules). The order of these lines is the layout; the pads at
 * 0x801EEB7A and 0x801EEBAD are cc1's `.align 2`.
 *
 * The camera's height and distance (include/variables.h declares them, with
 * the zoom step gCamZoom, 0..2). */
s32 gCamHeight = -30;
s32 gCamDist = 100;
s16 gCamZoom = 1;
/* The zoom factor of each step. src/game/main.c rescales the three from
 * gCamZoomScaleBase below, and names them as globals of their own (D_801EEB80;
 * src/game/input.c D_801EEB84): offsets in
 * linker_scripts/hardcoded_syms.txt. */
f32 gCamZoomScale[3] = { 0.8f, 1.2f, 1.6f };
/* UNKNOWN. Three words nothing in the ROM references, 0.2f, 0.5f and 0.7f
 * by their bytes; defined as what the bytes say because the next table's
 * address depends on them. Whether they are three more elements of the
 * zoom table the ROM does not show. */
f32 D_801EEB88[3] = { 0.2f, 0.5f, 0.7f };
/* The zoom factors gCamZoomScale is rescaled from (src/game/main.c reads
 * all three by name). */
f32 gCamZoomScaleBase[3] = { 0.8f, 1.2f, 1.6f };
/* UNKNOWN, as D_801EEB88: the same three values, nothing references them. */
f32 D_801EEBA0[3] = { 0.2f, 0.5f, 0.7f };
/* Set: button 13 only makes a sound (include/variables.h). */
u8 gCamZoomLocked = 0;
/* UNKNOWN. A word nothing references, 20.0f by its bytes. */
f32 D_801EEBB0 = 20.0f;
/* The run-turn: the speed above which the eye turns behind the player, the
 * factor, the angle window, the turn of this frame, and the slope rise. */
f32 gCamRunTurnSpeed = 0.6f;
f32 gCamRunTurnFactor = 1.0f;
f32 gCamRunTurnWindow = 0.3f;
f32 gCamRunTurn = 0.0f;
f32 gCamSlopeRise = 0.0f;
/* This object's last two .data bytes, 0x801EEBC8 and 0x801EEBC9, NOT
 * DEFINED: they end off a word boundary in front of fill ("?is_bo"), where a
 * `data` filler cannot start; they stay in main_data_r28z (the
 * landload.c precedent).
 * Two u8 globals, not `u8 D_801EEBC8[2]`: camSwing reads, decrements and
 * writes each back by absolute address (0x801649A0/D4, 0x80164A00/18); as an
 * array the first becomes `la $a0` and two 0($a0) (520/536). */
extern u8     D_801EEBC8;
extern u8     D_801EEBC9;

f32  sqrtf(f32);
f32  sinf(f32);
f32  cosf(f32);
f32  atan2Table(f32 y, f32 x);
/* Defined in src/game/collide.c as (Vec3f *, Poly **, Plat **, Ctx *). The
 * fourth argument here is the eye's Actor.unkD8, so that file's `Ctx` is the
 * collision record under another tag; the two out-parameters are not read. */
f32  findFloor(Vec3f *arg0, void **arg1, void **arg2, struct ActCol *arg3);
void camReset(void);

/* The head of this object's .rodata run (rcsid run 28, ROM 0x84A0..0x870C):
 * the unreferenced "$Revision:" pair every source file in this ROM emits,
 * written as the two `#ident` lines it came from. cc1 puts them at the head
 * of .rdata, unlabelled and unaligned: 0x24 bytes, the ROM's
 * (src/game/input.c has the measurement, notes/STITCH_FREE.md the recipe).
 * They have to stay ahead of everything in this file that emits rodata. Until
 * this was done the pair was a GLOBAL_ASM pragma for D_801074A0. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* Sets the two camera records up from nothing: the scene's eye (gCamEye,
 * through camReset) and the camera's own actor, which starts at
 * (33, 30, -48) following the player.
 * The two records' addresses are formed separately (0x80162BE8, 0x80162C1C):
 * see the note at Camera. */
void camInit(void) {
    memZero((u8 *)&gCamEye, sizeof(Actor));
    actorAllocParts(&gCamEye, 0x13);
    gCamEye.kind = 0;
    camReset();
    memZero((u8 *)&gCamera.lookAt, sizeof(Actor));
    actorAllocParts(&gCamera.lookAt, 1);
    gCamera.lookAt.pos.x = 33.0f;
    gCamera.lookAt.pos.y = 30.0f;
    gCamera.lookAt.pos.z = -48.0f;
    gCamera.lookAt.damping = 0.2f;
    gCamera.lookAt.beh->spinDamping = 0.8f;
    gCamera.lookAt.beh->maxSpeed = 30.0f;
    gCamera.lookAt.beh->damping = gCamera.lookAt.damping;
    gCamera.follow = &gPlayerActor.pos;
    gCamera.baseHeight = (f32)gCamHeight;
    gCamera.wantDist = (f32)gCamDist * gCamZoomScale[gCamZoom];
}

/* The defaults of the scene's eye and of the camera's state, shared by the
 * set-up above and whatever resets the camera on its own.
 * unk70 is 0x3E888889, the float nearest 4/15; the ROM gives the value and
 * not its spelling (0.2666667f is one bit higher). CHOICE.
 * The level is read as the member gGameState[0].level: its load at 0x80162DDC
 * stays behind the three stores through unkD0 that precede the test, where a
 * global of its own (`extern s8 D_801E7531`) rises above them (86/101). */
void camReset(void) {
    gCamEye.col->spheres[0].unk18 = 40.0f;
    gCamEye.col->spheres[0].unk1C = 40.0f;
    gCamHeight = -30;
    gCamDist = 100;
    gCamEye.flags = 0x10;
    gCamera.unk1B4 = 1;
    gCamera.unk1B8 = 0;
    gCamera.mode = 0;
    gCamEye.col->unk18B = 1;
    gCamEye.damping = 4.0f / 15.0f;
    gCamEye.beh->bounce = -1.0f;
    gCamEye.beh->spinDamping = 0.8f;
    gCamEye.beh->damping = gCamEye.damping;
    if (gGameState[0].level == 0x28) {
        gCamEye.beh->maxSpeed = 200.0f;
    } else {
        gCamEye.beh->maxSpeed = 20.0f;
    }
    gCamEye.beh->turnSpeed = 0.05f;
    gCamEye.beh->steer[0] = 1;
    gCamEye.unk22 = 1;
    gCamera.dist = 250.0f;
    gCamera.height = 0.0f;
    gCamera.unk1AC = 0;
    gCamera.unk174 = 2.0f;
    gCamera.unk1A4 = 1;
    lookViewExit();
    gCamera.lead = &gPlayerActor.vel;
}

/* Sends the camera to a fixed shot: the scene's eye goes to (arg0, arg1,
 * arg2), stopped, looking at *arg3, with arg4 as the velocity the look-at
 * point is led by. What it replaces (the two pointers, the mode, the eye and
 * the look-at point) is saved beside it for camUpdate to put back. arg5
 * is how long the shot lasts.
 * The four saves are in the one order of the 24 that gives the ROM's loads
 * and stores (measured); the velocity is one chained assignment (stores in
 * z, y, x order). */
void camFixedShot(f32 arg0, f32 arg1, f32 arg2, Vec3f *arg3, Vec3f *arg4, s32 arg5, s32 arg6) {
    gCamera.shotTimer = arg5;
    gCamera.savedFollow = gCamera.follow;
    gCamera.savedLead = gCamera.lead;
    gCamera.savedMode = gCamera.mode;
    gCamera.savedEye = gCamEye.pos;
    gCamEye.pos.x = arg0;
    gCamEye.pos.y = arg1;
    gCamEye.pos.z = arg2;
    gCamEye.vel.x = gCamEye.vel.y = gCamEye.vel.z = 0.0f;
    gCamera.follow = arg3;
    gCamera.lead = arg4;
    gCamera.unk0F0 = gCamera.unk0EC;
    gCamera.savedLookAt = gCamera.lookAt.pos;
    gCamera.lookAt.pos = *arg3;
    if (gGameState[0].level != 0x2B) {
        playerLockInput(arg5 + 10);
        gCamera.unk1CC = arg6;
    }
}


#define ABS(x) ((x) > 0 ? (x) : -(x))

s32 camPushOffWalls(void);

/* The camera's update, once a frame: the scene's eye (gCamEye) follows
 * the look-at point at the distance unk000 and the height unk0F8.
 *  - a fixed shot (camFixedShot) counts down and what it replaced is put
 *    back;
 *  - button 13 steps the zoom (gCamZoom, three steps, into gCamZoomScale),
 *    or only makes a sound while gCamZoomLocked is set;
 *  - unk16C turns the eye sideways until its bearing is unk170;
 *  - the height follows the ground under the player (or under the ball, when
 *    the player's state is 3, 5 or 0x14): the eye's distance to a point one
 *    unit above the actor is compared with its distance to the point one
 *    ground normal away, so a slope facing the eye raises it (gCamSlopeRise);
 *  - mode 1 (unk130) glides the eye to unk134; otherwise it is pushed along
 *    its bearing to keep the distance, turned towards unk150 on request
 *    (unk14C), turned behind the player while he runs, and levelled.
 *  - while unk1C8 counts, unk160 (the height) grows towards 500, and with
 *    no ground under the player (unkCC->unk00 == -1) unk15C (the distance)
 *    halves down to 10; otherwise both come from the zoom step.
 *
 * RULING NEEDED: `Plane *p = NULL;`, an initialised declaration whose value
 * nothing reads (first entry below). THE ROM SHOWS THAT THE PLANE IS A
 * SECOND PSEUDO, A QUANTITY OF ONE BLOCK, WHICH cse KEEPS ONLY IF THE
 * VARIABLE WAS ALREADY ASSIGNED EARLIER IN THE FUNCTION; WHICH EARLIER
 * ASSIGNMENT IT WAS IS NOT RECOVERED. The initialiser is the plainest
 * statement that gives the ROM's bytes, not a recovered one: a dead load
 * (`Plane *p = gPlayerActor.shadow->unk04;`) and `p = NULL;` as the function's
 * first statement give the same bytes. Same class as blurDraw's
 * `i += nv;`.
 *
 * What the ROM decided (notes/code_80162BE0/README.md has the method):
 *  - `p` IS ASSIGNED BEFORE THE BLOCK THAT USES IT, and that is the only
 *    thing the ROM shows about the initialiser below: it leaves no
 *    instruction. The ROM has the ground plane in $s0, loaded straight into
 *    it for the NULL test at 0x801633C0, with &gCamEye.pos in $s1 and
 *    &sp30 in $s2. local-alloc hands out $s0 first, so the pointer was a
 *    quantity of the block 0x801633DC..0x80163488 like the two addresses,
 *    which a value tested two blocks earlier is not: it was a second pseudo,
 *    copied from the tested one. cse merges such a copy into the older
 *    register (cse.c make_regs_eqv) unless the new one's last use lies past
 *    the end of the path being scanned or ITS FIRST BEFORE THE START, i.e.
 *    unless the variable was already assigned earlier in the function. A
 *    later use keeps the copy but makes the variable global ($s2, 1257 of
 *    1292); an earlier one that flow can delete is all that is left, and an
 *    initialised declaration is the plainest. Without it: 1280 of 1292, the
 *    three registers rotated ($s2, $s0, $s1). As a statement `p = NULL;`
 *    it is byte-identical as the function's first and directly ahead of the
 *    `who` selection, and 1280 again directly ahead of the `unk130 == 0`
 *    test and at three places inside it (the path cse scans). WHAT the
 *    earlier assignment was is not recoverable.
 *  - The eye's position is read through VSUB: 0($s0) for x and absolutely
 *    for y and z at 0x801635F0, 0x80163680, 0x80163768/94 and 0x801637D8.
 *    Direct members are 11 words short.
 *  - 0x8016325C: the turn is `sp20.z = angleDiff(...)` and ABS(sp20.z),
 *    no local; through the function-wide `a` the test and the negate use the
 *    copy in $f4 (2 words).
 *  - 0x8016384C: the turn back to unk150 is a variable of its own (`b`, $f6
 *    where `a` is $f4), and `unk158 = unk150` is not the last of the four
 *    statements ahead of the call (five of the 24 orders give the ROM;
 *    CHOICE of this one). `b * 3.0f` is inside the MIN.
 *  - The two clamps of unk000 are MIN(difference, lim) with the difference
 *    written in place; `d` is a variable of its own; the last arm negates
 *    `a` in place.
 *  - The eight bytes at 0x50..0x57($sp) that nothing touches come without a
 *    declaration (cc1 reports vars= 72). */
void camUpdate(void) {
    Vec3f sp10;
    Vec3f sp20;
    Vec3f sp30;
    Vec3f sp40;
    Actor *who = &gPlayerActor;
    Plane *p = NULL;        /* RULING NEEDED: never read; see above */
    f32 a;
    f32 b;
    f32 d;
    f32 lim;
    f32 dist;
    f32 spd;

    if (gGameState[0].level >= 0x2E) {
        return;
    }
    if (gCamera.unk1A4 != 1) {
        return;
    }
    if (gCamera.shotTimer != 0) {
        gCamera.shotTimer--;
        if (gCamera.shotTimer == 0) {
            gCamera.unk1CC = 0;
            gCamera.follow = gCamera.savedFollow;
            gCamera.lead = gCamera.savedLead;
            gCamera.mode = gCamera.savedMode;
            gCamEye.pos = gCamera.savedEye;
            gCamera.lookAt.pos = gCamera.savedLookAt;
            gCamera.lookAt.pos.y = gCamera.unk0F0;
            if (gCamera.mode == 1) {
                gCamera.glideTo = gCamera.savedGlideTo;
            }
            if (gCamera.follow == &gBall.pos) {
                if (gBall.owner != who) {
                    gCamera.follow = &who->pos;
                    gCamera.lead = &who->vel;
                }
            }
        }
    }
    if (gPads[gPadPort].pressed[13] != 0) {
        if (gCamZoomLocked == 0) {
            gCamZoom++;
            sfxPlay(0xDB, 100, 0x80, 100);
            if (gCamZoom >= 3) {
                gCamZoom = 0;
            }
        } else {
            sfxPlay(0x6F, 100, 0x80, 100);
        }
    }
    if (gCamera.turnTimer != 0) {
        gCamera.turnTimer--;
        sp20.x = sp20.y = sp20.z = 0.0f;
        sp20.z = angleDiff(gCamera.turnTo, gCamEye.rot.y);
        if (ABS(sp20.z) < 0.05) {
            gCamera.turnTimer = 0;
        }
        sp20.z *= 5.0;
        vec3RotateY(&sp20, &sp20, angleWrap(gCamEye.rot.y - 1.570796327));
        gCamEye.vel.x += sp20.x;
        gCamEye.vel.y += sp20.y;
        gCamEye.vel.z += sp20.z;
    }
    if (gPlayerActor.stats->state == 3 || gPlayerActor.stats->state == 5 || gPlayerActor.stats->state == 0x14) {
        who = &gBall;
    }
    if (gCamera.mode == 0 && gCamera.shotTimer == 0 && gCamera.wallStop == 0) {
        if (gCamera.unk168 != 0 && gPlayerStats[8] == 0) {
            if (who->col->planes[0] != NULL && who->shadow->ground != NULL) {
                if (who->col->unk044[0] >= 2) {
                    p = who->shadow->ground;
                    sp40.x = sp40.z = 0.0f;
                    sp40.y = 1.0f;
                    sp30.x = who->pos.x + sp40.x;
                    sp30.y = who->pos.y + sp40.y;
                    sp30.z = who->pos.z + sp40.z;
                    d = vec3Dist(&sp30, &gCamEye.pos);
                    sp30.x = p->n.x + who->pos.x;
                    sp30.y = p->n.y + who->pos.y;
                    sp30.z = p->n.z + who->pos.z;
                    gCamSlopeRise = (vec3Dist(&sp30, &gCamEye.pos) - d) * 15.0f;
                    if (gCamSlopeRise >= 0.0f) {
                        gCamSlopeRise = MIN(9.0f, gCamSlopeRise);
                    } else {
                        gCamSlopeRise = MAX(gCamSlopeRise, -6.0f);
                    }
                }
            } else if (who->col->unk044[0] >= 2) {
                gCamSlopeRise = 0.0f;
            }
        } else {
            gCamSlopeRise = 0.0f;
        }
        gCamera.height = (gCamSlopeRise + 3.0f) * 10.0f * gPlayerSizeScale / 0.05;
        gCamera.height += gCamera.baseHeight;
        lim = 5.0f;
        if (gGameState[0].level == 0x28) {
            lim = 50.0f;
        }
        if (gCamera.dist > gCamera.wantDist + 1.0f) {
            gCamera.dist -= MIN(gCamera.dist - gCamera.wantDist, lim);
        } else if (gCamera.dist < gCamera.wantDist - 1.0f) {
            gCamera.dist += MIN(gCamera.wantDist - gCamera.dist, lim);
        }
    }
    VSUB(&sp10, &gCamEye.pos, &gCamera.lookAt.pos);
    a = atan2Table(sp10.x, sp10.z);
    gCamera.prevYaw = gCamEye.rot.y;
    gCamEye.rot.y = angleWrap(a + 3.141592654);
    if (gCamera.mode == 1) {
        VSUB(&sp10, &gCamEye.pos, &gCamera.glideTo);
        gCamera.height = 0.0f;
        sp10.x *= 0.25;
        sp10.y *= 0.25;
        sp10.z *= 0.25;
        sp10.y += sp10.y;
        if (sp10.x * sp10.x + sp10.y * sp10.y + sp10.z * sp10.z > 400.0f) {
            vec3Normalize(&sp10);
            sp10.x *= 20.0f;
            sp10.y *= 20.0f;
            sp10.z *= 20.0f;
        }
        VSUB(&gCamEye.pos, &gCamEye.pos, &sp10);
    } else if (gCamera.shotTimer == 0) {
        if (gCamera.unk14C == 1) {
            gCamera.unk158 = gCamera.unk150;
            VSUB(&sp20, &gPlayerActor.pos, &gCamEye.pos);
            b = angleDiff(angleWrap(atan2Table(sp20.x, sp20.z)), gCamera.unk150);
            if (b > 0.01) {
                sp20.x = sp20.y = sp20.z = 0.0f;
                sp20.z = MIN(gCamera.unk154, b * 3.0f) * 10.0f;
                vec3RotateY(&sp20, &sp20, angleWrap(gCamEye.rot.y + 1.570796327));
                gCamEye.vel.x += sp20.x;
                gCamEye.vel.y += sp20.y;
                gCamEye.vel.z += sp20.z;
            } else if (b < -0.01) {
                sp20.x = sp20.y = sp20.z = 0.0f;
                sp20.z = MIN(gCamera.unk154, -b * 3.0f) * 10.0f;
                vec3RotateY(&sp20, &sp20, angleWrap(gCamEye.rot.y - 1.570796327));
                gCamEye.vel.x += sp20.x;
                gCamEye.vel.y += sp20.y;
                gCamEye.vel.z += sp20.z;
            }
        }
        dist = sqrtf(sp10.x * sp10.x + sp10.z * sp10.z);
        spd = 10.0f;
        if (gGameState[0].level == 0x28 && gGameState[0].cameoActive == 0) {
            spd = 100.0f;
        }
        gCamEye.beh->maxSpeed = spd * 2.0f;
        if (dist > gCamera.dist + gPlayerSizeScale * 10.0f / 0.05) {
            actorAccelForward(&gCamEye, MIN((dist - (gCamera.dist + gPlayerSizeScale * 10.0f / 0.05)) / 2.0, spd), gCamEye.beh->maxSpeed);
        }
        if (dist < gCamera.dist - gPlayerSizeScale * 10.0f / 0.05) {
            actorAccelForward(&gCamEye, -MIN((gCamera.dist - gPlayerSizeScale * 10.0f / 0.05 - dist) / 2.0, spd), gCamEye.beh->maxSpeed);
        }
        gCamera.wallStop = camPushOffWalls();
        if (gCamera.unk1AC == 0) {
            sp20.x = gCamera.follow->x - gCamEye.pos.x;
            sp20.y = gCamera.follow->y - gCamEye.pos.y;
            sp20.z = gCamera.follow->z - gCamEye.pos.z;
            gCamera.unk158 = angleWrap(atan2Table(sp20.x, sp20.z));
            if (gCamera.unk14C == 0) {
                if (gCamera.wallStop == 0 && gWorldFrozen == 0 &&
                    sqrtf(gPlayerActor.vel.x * gPlayerActor.vel.x + gPlayerActor.vel.z * gPlayerActor.vel.z) > gCamRunTurnSpeed &&
                    gPlayerActor.stats->state != 0x1D) {
                    a = angleDiff(gCamEye.rot.y, angleWrap(gPlayerActor.rot.y));
                    if (ABS(a) > gCamRunTurnWindow && ABS(a) < 3.141592654 - gCamRunTurnWindow) {
                        if (ABS(a) < 1.570796327) {
                            gCamRunTurn = ABS(a / 1.570796327);
                        }
                        if (ABS(a) > 1.570796327) {
                            gCamRunTurn = (3.141592654 - ABS(a)) / 1.570796327;
                        }
                        gCamRunTurn = ABS(gCamRunTurn);
                        gCamRunTurn = gCamRunTurn * gCamZoomScale[gCamZoom];
                        if (a > 0.0f) {
                            sp20.x = sp20.y = sp20.z = 0.0f;
                            sp20.z = gCamRunTurnFactor * sqrtf(gPlayerActor.vel.x * gPlayerActor.vel.x + gPlayerActor.vel.z * gPlayerActor.vel.z) * gCamRunTurn;
                            vec3RotateY(&sp20, &sp20, angleWrap(gCamEye.rot.y + 1.570796327));
                            gCamEye.vel.x += sp20.x;
                            gCamEye.vel.y += sp20.y;
                            gCamEye.vel.z += sp20.z;
                        } else {
                            sp20.x = sp20.y = sp20.z = 0.0f;
                            sp20.z = gCamRunTurnFactor * sqrtf(gPlayerActor.vel.x * gPlayerActor.vel.x + gPlayerActor.vel.z * gPlayerActor.vel.z) * gCamRunTurn;
                            vec3RotateY(&sp20, &sp20, angleWrap(gCamEye.rot.y - 1.570796327));
                            gCamEye.vel.x += sp20.x;
                            gCamEye.vel.y += sp20.y;
                            gCamEye.vel.z += sp20.z;
                        }
                    }
                }
                if (gCamera.unk14C == 0 && gCamera.unk164 != 0 && gCamera.wallStop == 0 &&
                    gPads[gPadPort].stickMag == 0.0f) {
                    a = angleDiff(gCamEye.rot.y, angleWrap(gPlayerActor.rot.y));
                    if (a > 0.0f) {
                        sp20.x = sp20.y = sp20.z = 0.0f;
                        if (a > 0.2) {
                            sp20.z = 2.0f;
                        } else {
                            sp20.z = a * 10.0;
                        }
                        vec3RotateY(&sp20, &sp20, angleWrap(gCamEye.rot.y + 1.570796327));
                        gCamEye.vel.x += sp20.x;
                        gCamEye.vel.y += sp20.y;
                        gCamEye.vel.z += sp20.z;
                    } else {
                        sp20.x = sp20.y = sp20.z = 0.0f;
                        if (-a > 0.2) {
                            sp20.z = 2.0f;
                        } else {
                            sp20.z = -a * 10.0;
                        }
                        vec3RotateY(&sp20, &sp20, angleWrap(gCamEye.rot.y - 1.570796327));
                        gCamEye.vel.x += sp20.x;
                        gCamEye.vel.y += sp20.y;
                        gCamEye.vel.z += sp20.z;
                    }
                }
            }
        }
    }
    if (gCamera.shotTimer == 0 && gCamera.wallStop == 0 && gCamera.mode == 0) {
        sp10.y -= gCamera.dist / 3.0f + gCamera.height;
        gCamEye.vel.y -= sp10.y / 8.0f;
    }
    if (gCamera.unk1C8 != 0) {
        if (gPlayerActor.shadow->groundDist == -1.0f) {
            gCamera.wantDist = MAX(10.0, gCamera.wantDist / 2.0);
            if (gCamera.baseHeight < 100.0f) {
                gCamera.baseHeight = 100.0f;
            } else {
                gCamera.baseHeight = MIN(gCamera.baseHeight * 1.3, 500.0);
            }
            if (gCamEye.vel.y < 0.0f) {
                gCamEye.vel.y = 0.0f;
            }
        } else {
            if (gCamera.baseHeight < 10.0f) {
                gCamera.baseHeight = 10.0f;
            } else {
                gCamera.baseHeight = MIN(gCamera.baseHeight * 1.05, 500.0);
            }
        }
        gCamera.unk1C8++;
    } else {
        gCamera.baseHeight = (f32)gCamHeight;
        gCamera.wantDist = (f32)gCamDist * gCamZoomScale[gCamZoom];
    }
    if (gCamera.turnTimer == 0) {
        gCamera.unk1B0 = gCamera.unk1AC;
        gCamera.unk1AC = 0;
        gCamera.unk14C = 0;
        gCamera.mode = 0;
        gCamera.unk168 = 1;
    }
    gCamera.unk168 = 1;
}

/* Pushes the scene's eye off the walls it touches. The up-to-four contact
 * planes of its collision record are summed, each weighted by how deep the
 * eye is in it (unk188[i], against half the record's radius); what happens
 * to the sum depends on how the eye's velocity and the line to the camera's
 * look-at point lie against it. Head on and close (returns 1): the eye
 * stops, and unk19C becomes how much nearer than unk000 it has to keep to
 * the player. Otherwise the sum joins the velocity, six times over unless
 * the eye is already moving away. unk198 trails unk19C at an eighth a call.
 * The double at 0x80107680 is 0x4000C1523836D8E0, which is not the nearest
 * double to any nine-digit decimal; 2.0 * 3.141592654 / 3.0 gives it, and so
 * do other quotients of the same pi (CHOICE of spelling). The square root is
 * taken into `d` because the clamp is the MIN macro, which names its argument
 * twice: written inside it, the root is computed twice (324 words for 302). */
s32 camPushOffWalls(void) {
    Vec3f sp10;
    Vec3f sp20;
    s32 ret;
    s32 near;
    s32 i;
    Plane *p;
    f32 r;
    f32 a;
    f32 b;
    f32 c;
    f32 m;
    f32 d;

    ret = 0;
    near = 0;
    gCamera.unk198 += (gCamera.unk19C - gCamera.unk198) / 8.0f;
    sp20.x = sp20.y = sp20.z = 0.0f;
    r = gCamEye.col->spheres[0].unk18 / 2.0f;
    m = gCamEye.col->spheres[0].unk18 - r;
    for (i = 0; i < 4; i++) {
        p = gCamEye.col->planes[i];
        if (p == NULL) {
            break;
        }
        sp10 = p->n;
        sp10.x *= 2.0f - gCamera.wallDepth[i] / m;
        sp10.y *= 2.0f - gCamera.wallDepth[i] / m;
        sp10.z *= 2.0f - gCamera.wallDepth[i] / m;
        sp20.x += sp10.x;
        sp20.y += sp10.y;
        sp20.z += sp10.z;
        if (gCamera.wallDepth[i] < r / 2.0f) {
            near = 1;
        }
    }
    gCamera.unk19C = 0.0f;
    if (i != 0) {
        a = angleWrap(atan2Table(gCamEye.vel.z, gCamEye.vel.x));
        b = angleWrap(atan2Table(sp20.z, sp20.x));
        c = angleWrap(atan2Table(gCamEye.pos.z - gCamera.lookAt.pos.z, gCamEye.pos.x - gCamera.lookAt.pos.x));
        if (angleDist(a, b) > 2.0 * 3.141592654 / 3.0 && angleDist(c, b) > 1.570796327) {
            if (near) {
                sp10.x = gCamEye.pos.x - gPlayerActor.pos.x;
                sp10.z = gCamEye.pos.z - gPlayerActor.pos.z;
                gCamEye.vel.x = gCamEye.vel.y = gCamEye.vel.z = 0.0f;
                d = sqrtf(sp10.x * sp10.x + sp10.z * sp10.z);
                gCamera.unk19C = MIN(gCamera.dist - d, 120.0f);
                if (gCamera.unk19C < 0.0f) {
                    gCamera.unk19C = 0.0f;
                }
                ret = 1;
            }
        } else if (angleDist(a, b) < 1.570796327 && angleDist(c, b) > 1.570796327) {
            sp20.x *= 1.0f / i;
            sp20.y *= 1.0f / i;
            sp20.z *= 1.0f / i;
            gCamera.unk19C = 0.0f;
            gCamEye.vel.x += sp20.x;
            gCamEye.vel.y += sp20.y;
            gCamEye.vel.z += sp20.z;
        } else {
            sp20.x *= 1.0f / i;
            sp20.y *= 1.0f / i;
            sp20.z *= 1.0f / i;
            sp20.x *= 6.0f;
            sp20.y *= 6.0f;
            sp20.z *= 6.0f;
            gCamera.unk19C = 0.0f;
            gCamEye.vel.x += sp20.x;
            gCamEye.vel.y += sp20.y;
            gCamEye.vel.z += sp20.z;
        }
    }
    return ret;
}

/* Lets the player swing the scene's eye round the look-at point with the two
 * shoulder buttons: a sideways push of 16 units, plus, while unk1AC is set, a
 * push that takes the eye's bearing from the look-at point back to unk158.
 * The push is turned along the walls the eye touches (the sum of its contact
 * planes' normals) or dropped if it runs straight into them, in which case
 * the button is held off for 20 calls (D_801EEBC8/9 count them down).
 *
 * TWO THINGS HERE ARE THE ROM'S AND NOT TIDY SOURCE. Both landed on standing
 * owner decisions (an uninitialised read the ROM itself performs is recovered
 * source; an unused aggregate the frame requires is declared), 2026-11-29.
 *
 * 1. sp50 is read on a path where nothing assigned it. The only stores to
 *    0x50/0x54/0x58($sp) are at 0x80164C10..18 (the copy `sp50 = sp60`),
 *    inside the block guarded by `bnez $v0` on unk14C at 0x80164AF4, whose
 *    target 0x80164C1C is the instruction after the copy. The only reads are
 *    at 0x80164D68/74/80, guarded by unk1AC == 1 alone (0x80164D5C). So
 *    unk1AC == 1 with unk14C != 0 reads three stack words the function never
 *    wrote. It is the shape a compiler warns "may be used uninitialized"
 *    about and not a bug the ROM shows happening: unk14C == 1 has returned at
 *    0x80164964, and the five stores to 0x8028FB14 in .text (0x8012DA30,
 *    0x8012F230, 0x801643D0, 0x8018F650, 0x8018F6A8; by absolute address, a
 *    store through a pointer would not show) write 0 or 1.
 *    Every spelling that assigns sp50 on that path was built:
 *
 *      as below                                          536/536
 *      sp50 zeroed beside sp40 and sp60                  539 words
 *      `else { sp50.x = sp50.y = sp50.z = 0.0f; }`       542 words
 *      the copy moved behind the unk14C block            535/536: the branch
 *          at 0x80164AF4 then targets the copy (offset 0x43), the ROM's
 *          skips it (0x49)
 *      the sum guarded by unk1AC == 1 && unk14C == 0     540 words
 *      `if (unk14C != 1)` for `== 0`                     537 words
 *      no sp50, the sum taken from sp60                  530 words
 *
 *    flow does not delete a store to a frame aggregate, so an initialisation
 *    in the source would be three instructions in the ROM; they are not there.
 *
 * 2. sp30 is declared and never used. The frame has six 16-byte aggregate
 *    slots at 0x10..0x6F and the code touches five: nothing reads or writes
 *    0x30..0x3F($sp). Aggregates get their slots in declaration order, so
 *    without the declaration every slot above moves down (461/536). Its size
 *    is recoverable only modulo 8 and its type not at all; Vec3f is its five
 *    neighbours' type and nothing more.
 *
 * Also decided by the ROM: `d` (the turn left to make) and `h` (the height
 * over the ground) are locals of their own -- as the function's `a` they sit
 * in $f20 where the ROM has $f4 and $f6 (520/536); the four early returns
 * are four `if`s; unk12C is tested twice (0x801648E4, 0x80164990). */
void camSwing(void) {
    Vec3f sp10;
    Vec3f sp20;
    Vec3f sp30;     /* never used: see the header */
    Vec3f sp40;
    Vec3f sp50;     /* read at 0x80164D68 without being assigned on one path:
                     * see the header */
    Vec3f sp60;
    void *sp70;
    void *sp74;
    s32 n;
    s32 i;
    f32 a;
    f32 d;
    f32 h;

    n = 0;
    if (gCamera.shotTimer != 0 && (gCamera.unk1CC & 1)) {
        gPlayerActor.vel.x = gPlayerActor.vel.y = gPlayerActor.vel.z = 0.0f;
        gBall.vel.x = gBall.vel.y = gBall.vel.z = 0.0f;
    }
    if (gCamera.unk14C == 1) {
        return;
    }
    if (gCamera.mode == 1) {
        return;
    }
    if (gControlMode == 0) {
        return;
    }
    if (gCamera.shotTimer != 0) {
        return;
    }
    sp40.x = sp40.y = sp40.z = 0.0f;
    sp60.x = sp60.y = sp60.z = 0.0f;
    if (D_801EEBC8 != 0) {
        D_801EEBC8--;
        gPads[gPadPort].ignore[10] = 1;
    }
    if (D_801EEBC9 != 0) {
        D_801EEBC9--;
        gPads[gPadPort].ignore[11] = 1;
    }
    if (gCamera.unk1AC == 1) {
        if (gPads[gPadPort].down[11] != 0 || gPads[gPadPort].down[10] != 0) {
            sp60.x = gCamera.follow->x - gCamEye.pos.x;
            sp60.y = gCamera.follow->y - gCamEye.pos.y;
            sp60.z = gCamera.follow->z - gCamEye.pos.z;
            gCamera.unk158 = angleWrap(atan2Table(sp60.x, sp60.z));
        }
        if (gCamera.unk14C == 0) {
            sp60.x = gCamera.follow->x - gCamEye.pos.x;
            sp60.y = gCamera.follow->y - gCamEye.pos.y;
            sp60.z = gCamera.follow->z - gCamEye.pos.z;
            d = angleDiff(angleWrap(atan2Table(sp60.x, sp60.z)), gCamera.unk158);
            sp60.x = sp60.y = sp60.z = 0.0f;
            if (d > 0.0f) {
                sp60.z = d * 10.0f * 4.0f;
                vec3RotateY(&sp60, &sp60, angleWrap(gCamEye.rot.y + 1.570796327));
            } else {
                sp60.z = -d * 10.0f * 4.0f;
                vec3RotateY(&sp60, &sp60, angleWrap(gCamEye.rot.y - 1.570796327));
            }
            sp50 = sp60;        /* 0x80164C04..18, the only stores to sp50 */
        }
    }
    if (gCamera.unk1C8 == 0) {
        if (gPads[gPadPort].down[11] != 0) {
            sp10.x = sinf(gCamEye.rot.y - 1.570796327) * 4.0 * 4.0;
            sp10.y = 0.0f;
            sp10.z = cosf(gCamEye.rot.y - 1.570796327) * 4.0 * 4.0;
            sp40 = sp10;
        } else if (gPads[gPadPort].down[10] != 0) {
            sp10.x = sinf(gCamEye.rot.y + 1.570796327) * 4.0 * 4.0;
            sp10.y = 0.0f;
            sp10.z = cosf(gCamEye.rot.y + 1.570796327) * 4.0 * 4.0;
            sp40 = sp10;
        }
    }
    if (gCamera.unk1AC == 1) {
        /* 0x80164D5C tests unk1AC alone; unk14C is not looked at again */
        sp40.x += sp50.x;
        sp40.y += sp50.y;
        sp40.z += sp50.z;
    }
    sp20.x = sp20.y = sp20.z = 0.0f;
    for (i = 0; i < 4; i++) {
        if (gCamEye.col->planes[i] == NULL) {
            break;
        }
        sp20.x += gCamEye.col->planes[i]->n.x;
        sp20.y += gCamEye.col->planes[i]->n.y;
        sp20.z += gCamEye.col->planes[i]->n.z;
        n++;
    }
    if (n != 0) {
        vec3Normalize(&sp20);
        vec3Negate(&sp20);
        sp10 = sp40;
        vec3Normalize(&sp10);
        a = angleWrap(acosTable(sp10.x * sp20.x + sp10.y * sp20.y + sp10.z * sp20.z));
        if (a > 1.0f) {
            a = sqrtf(sp40.x * sp40.x + sp40.y * sp40.y + sp40.z * sp40.z);
            sp20.x *= a * 1.3;
            sp20.y *= a * 1.3;
            sp20.z *= a * 1.3;
            sp40.x -= sp20.x;
            sp40.y -= sp20.y;
            sp40.z -= sp20.z;
            vec3Normalize(&sp40);
            sp40.x *= a;
            sp40.y *= a;
            sp40.z *= a;
        } else {
            gCamEye.vel.x = gCamEye.vel.y = gCamEye.vel.z = 0.0f;
            if (a > 0.0f) {
                if (gPads[gPadPort].down[10] != 0) {
                    D_801EEBC8 = 20;
                    gPads[gPadPort].ignore[10] = 1;
                }
                if (gPads[gPadPort].down[11] != 0) {
                    D_801EEBC9 = 20;
                    gPads[gPadPort].ignore[11] = 1;
                }
                return;
            }
        }
    }
    gCamEye.vel.x += sp40.x;
    gCamEye.vel.y += sp40.y;
    gCamEye.vel.z += sp40.z;
    if (n != 0) {
        h = findFloor(&gCamEye.pos, &sp70, &sp74, gCamEye.col);
        if (h < 30.0f && h >= 0.0f) {
            gCamEye.pos.y += 30.0f - h;
            gCamEye.vel.y /= 2.0f;
        }
    }
}

/* Makes the camera follow *arg0 from the player's side: the point at arg0's
 * x and z and the player's height, pushed unk15C further along the line from
 * it to the player and raised by gCamHeight, becomes unk134.
 * sp10 is filled x, z, y: that order makes the player's y the first of his
 * three coordinates the block sees, which is why the ROM's base register
 * holds &gPlayerActor.pos.y and reads x at -4 (the other five orders that
 * keep each subtraction behind its operand score 49..52 of 60). */
void camGlideFrom(Vec3f *arg0) {
    Vec3f sp10;
    Vec3f sp20;

    gCamera.mode = 1;
    sp10.x = arg0->x;
    sp10.z = arg0->z;
    sp10.y = gPlayerActor.pos.y;
    sp20.x = gPlayerActor.pos.x - sp10.x;
    sp20.y = gPlayerActor.pos.y - sp10.y;
    sp20.z = gPlayerActor.pos.z - sp10.z;
    vec3Normalize(&sp20);
    sp20.x *= gCamera.wantDist;
    sp20.z *= gCamera.wantDist;
    vecXZAdd(&sp10, &gPlayerActor.pos, &sp20);
    sp10.y += (f32)gCamHeight;
    gCamera.glideTo = sp10;
}

/* Turns the scene's eye to face the camera's look-at point: yaw from the
 * horizontal offset, pitch from its length against the height. The angles it
 * replaces are kept in unk1C0 and unk1BC.
 * Each bearing is taken into `a` before the old angle is saved: nested in
 * the call, the save is emitted ahead of atan2Table (24/66), and the ROM
 * has it behind (0x801652A4, 0x80165314). */
void camFaceLookAt(void) {
    Vec3f d;
    f32 a;

    d.x = gCamEye.pos.x - gCamera.lookAt.pos.x;
    d.y = gCamEye.pos.y - gCamera.lookAt.pos.y;
    d.z = gCamEye.pos.z - gCamera.lookAt.pos.z;
    a = atan2Table(d.x, d.z);
    gCamera.prevYaw = gCamEye.rot.y;
    gCamEye.rot.y = angleWrap(a + 3.141592654);
    a = atan2Table(sqrtf(d.x * d.x + d.z * d.z), d.y);
    gCamera.prevPitch = gCamEye.rot.x;
    gCamEye.rot.x = angleWrap(a - 1.570796327);
}
