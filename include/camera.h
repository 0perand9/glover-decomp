#ifndef CAMERA_H
#define CAMERA_H

/*
 * src/game/camera.c (render): camInit, camUpdate, camSwing, camFixedShot
 */

#include "types.h"
#include "actor.h"
#include "maths.h"

/* ---- the camera object --------------------------------------------------- */

/* THE CAMERA OBJECT, 0x8028F9C8..0x8028FB98 at least. Established by
 * camera.c, whose functions own it; "this file" below is that file.
 *
 * Two objects lie in 0x8028F8E0..0x8028FB98, and this file's code separates
 * them:
 *
 *   - `Actor gCamEye` (include/camera.h), the scene's eye: 0xE4 bytes,
 *     0x8028F8E0..0x8028F9C4. camInit zeroes exactly that with
 *     memZero (0x80162BE8..0x80162BF8) and hands it to actorAllocParts;
 *     camSwing forms &gCamEye.unk34 as "addiu $a0,$a0,-0x24" off a
 *     register holding &gCamEye.unk58 (0x80165088).
 *   - the object below, which camInit reaches by a second lui/addiu
 *     (0x80162C1C) in the same straight-line block. That the two are not
 *     one symbol is MEASURED, not inferred: declared as members of one
 *     aggregate based at 0x8028F8E0, camInit is 21/78 (cse derives the
 *     second address from the first), camFixedShot 10/83, camPushOffWalls
 *     86/302 and camSwing 504/536.
 *
 * What ties the camera object together (cse's use_related_value only
 * relates addresses that share a symbol):
 *   - camUpdate holds &D_8028FAC0 in $a0 (la at 0x80163558) and reads
 *     0x8028F9C8 as "lwc1 -0xF8($a0)" (0x80163588), then forms its address
 *     as "addiu $v0,$a0,-0xF8" (0x80163598).
 *   - camUpdate holds &D_8028FB90 in $v1 (la at 0x801641F4) and reads
 *     0x8028FB24 as "lwc1 -0x6C($v1)" (0x80164228) and 0x8028FB28 as
 *     "lwc1 -0x68($v1)" (0x801642FC; $v1 is still &D_8028FB90 there, the
 *     addiu at 0x80164258 being on the other arm).
 *   - camPushOffWalls forms 0x8028FB50 as "addiu $a3,$v0,-0x10" off
 *     &D_8028FB60 (0x801644BC) and walks four floats from it.
 *   - camInit zeroes 0xE4 bytes at 0x8028F9CC (0x80162C1C..0x80162C28)
 *     and hands them to actorAllocParts: an actor record at +4. Its position
 *     is 0x8028FA00, which src/game/levplat.c took for the object's start;
 *     that file and src/game/actor.c relate 0x8028FA00 to 0x8028FAB0,
 *     0x8028FAF8, 0x8028FB3C, 0x8028FB6C, 0x8028FB7C and 0x8028FB80
 *     (0x8011BB84, 0x8011BC04, 0x80161A00, 0x80161D00, 0x80162148,
 *     0x8016220C), so the actor and everything up to +0x1B8 are one symbol.
 *   - 0x8028FB94 (+0x1CC) is related by no instruction. It is a member
 *     because camUpdate's store to it at 0x80163088 stays between the
 *     three loads and the three member stores around it; declared as a
 *     global of its own the store leaves that place (measured on the
 *     near-miss, where those rows match). The six functions landed here are
 *     byte-identical with it either way.
 *
 * THE BASE: 0x8028F9C8 OR 0x8028F9C4, AND THE ROM DOES NOT DECIDE. 0x8028F9C8
 * is the lowest address any instruction relates to the rest. The four bytes
 * at 0x8028F9C4, between the eye's record and this, are touched by nothing
 * in .text; an object starting there with an unused first word compiles to
 * the same code. It is declared at 0x8028F9C8 because that is the smaller
 * claim. THE END is likewise the last member shown, +0x1CC; 0x8028FB98 on is
 * not related to it by anything found.
 * (player.c adds: the highest address an instruction RELATES to the
 * rest is 0x8028FB90, +0x1C8, by camUpdate's "lwc1 -0x6C($v1)" off it at
 * 0x80164228.)
 *
 * A member is named when a function of this file reads or writes it; the
 * instruction is given where the function is camUpdate, which is not
 * landed (notes/history/nearmiss/). Members other files reach are named with the
 * file. The rest is padding.
 *
 * HOW THE FILES SAW IT before this was shared (camera.c's notes):
 *   `Aud D_8028FA00` in src/game/levplat.c and src/game/worldobj.c is this
 *   object from +0x38: its pos is unk004.unk34 and every other member is
 *   0x38 higher here. `Eye gCamera` in src/game/player.c is this
 *   object and agrees member for member. D_8028F9CC (two files) is
 *   &unk004; D_8028FA00/04/08, D_8028FA0C, D_8028FAC8, D_8028FAD0,
 *   D_8028FAF4, D_8028FB24, D_8028FB68, D_8028FB6C, D_8028FB84, D_8028FB88
 *   and D_8028FB94, each a global of its own in one file or another, are
 *   members; `Hud D_8028FAC8` (two files) is an aggregate declared inside
 *   it, from +0x100. */
struct Camera {
    /* 0x000 */ f32   dist;       /* how far the eye keeps from its target */
    /* 0x004 */ Actor lookAt;       /* the camera's own actor; .unk34 is what the eye looks at */
    /* 0x0E8 */ f32   lookHeight;       /* how far above the followed position it looks: lwc1 at 0x80161CD0
                                     * (physicsLateUpdate) and at 0x8012B954 (cameoRunInst, 8012ACC0) */
    /* 0x0EC */ f32   lookY;
    /* 0x0F0 */ f32   savedLookY;       /* lookY as it was before camFixedShot's shot */
    /* 0x0F4 */ u8    pad0F4[4];
    /* 0x0F8 */ f32   height;       /* swc1 0x0($a0) at 0x80163560 */
    /* 0x0FC */ u8    pad0FC[4];
    /* 0x100 */ Vec3f *follow;      /* the position followed */
    /* 0x104 */ Vec3f *savedFollow;      /* ... saved by camFixedShot */
    /* 0x108 */ Vec3f *lead;      /* the velocity it is led by */
    /* 0x10C */ Vec3f *savedLead;      /* ... saved */
    /* 0x110 */ Vec3f savedLookAt;       /* unk004.unk34, saved */
    /* 0x11C */ s32   savedMode;       /* mode, saved */
    /* 0x120 */ Vec3f savedGlideTo;       /* copied to glideTo at 0x80163114..0x80163138 */
    /* 0x12C */ s32   shotTimer;       /* frames left of a fixed shot */
    /* 0x130 */ s32   mode;
    /* 0x134 */ Vec3f glideTo;
    /* 0x140 */ Vec3f savedEye;       /* the eye's position, saved */
    /* 0x14C */ s32   bearingTurn;
    /* 0x150 */ f32   bearing;       /* lwc1 at 0x80163808 */
    /* 0x154 */ f32   bearingSpeed;       /* lwc1 at 0x80163874 */
    /* 0x158 */ f32   heldBearing;
    /* 0x15C */ f32   wantDist;
    /* 0x160 */ f32   baseHeight;
    /* 0x164 */ s32   unk164;       /* lw at 0x80163FB4 */
    /* 0x168 */ s32   slopeRise;       /* lw at 0x80163390, sw at 0x801643F4 */
    /* 0x16C */ s16   turnTimer;       /* lh at 0x8016321C */
    /* 0x170 */ f32   turnTo;       /* lwc1 at 0x8016322C */
    /* 0x174 */ f32   lookSpeed;       /* swc1 at 0x8016DC70 (playerStateUpdate) */
    /* 0x178 */ s16   lookSpeedDelay;       /* 80165340, 8011AB30: sh at 0x8011AE0C, 0x8011BEDC, 0x80167E9C,
                                     * 0x8016DC68; lh/sh at 0x8016215C/70 */
    /* 0x17A */ u8    pad17A[2];
    /* 0x17C */ f32   sideLead;       /* 80179810 (swc1 at 0x8017EA94); lwc1 at 0x80162030 and 0x801620D8,
                                     * swc1 at 0x801620FC. 80133E60 had it s32 from `sw $zero` at
                                     * 0x80136684, which is how this cc1 stores a float zero */
    /* 0x180 */ f32   sideLeadTarget;       /* the sideways lead sideLead eases toward: swc1 at 0x80161FE0 */
    /* 0x184 */ f32   sideLeadVel;       /* 80179810 (swc1 at 0x8017EA8C); swc1 at 0x80159760 */
    /* 0x188 */ f32   wallDepth[4];    /* depth in each of the eye's four contact planes */
    /* 0x198 */ f32   wallNear;
    /* 0x19C */ f32   wallNearTarget;
    /* 0x1A0 */ s32   unk1A0;       /* 80139D70 (it was `s32 D_8028FB68` there) */
    /* 0x1A4 */ s32   tracking;
    /* 0x1A8 */ s32   wallStop;       /* camPushOffWalls's result, sw 0x0($s0) at 0x80163B80 */
    /* 0x1AC */ s32   bearingHold;
    /* 0x1B0 */ s32   prevBearingHold;       /* sw at 0x801643E8 */
    /* 0x1B4 */ s32   sideLeadOn;
    /* 0x1B8 */ s32   unk1B8;
    /* 0x1BC */ f32   prevPitch;       /* the eye's pitch and yaw before camFaceLookAt */
    /* 0x1C0 */ f32   prevYaw;
    /* 0x1C4 */ u8    pad1C4[4];
    /* 0x1C8 */ s16   riseFrames;
    /* 0x1CC */ s32   shotFreeze;
};                                      /* 0x1D0 shown */

/* Cam: the title-screen camera at 0x802978E8 (debug.c defines it): a
 * position and a second vector. debug.c (debugControls) and
 * nmeai.c step and clamp the second one's x, y and z as a vector
 * (they named it D_802978F4); game.c sets its three components to
 * 50. It was game.c's Cam with three f32 at +0xC; the same bytes. */
struct Cam {
    /* 0x00 */ Vec3f unk00;
    /* 0x0C */ Vec3f unk0C;
}; /* 0x18 */

void camInit(void);
/* Seven arguments, and the first three really are f32 reaching $a0-$a2 by
 * `lw`: plain o32 passes only the first two FP arguments in $f12/$f14. The
 * other call site, carnivalBonusUpdate, pins the tail (&gVec3Zero, 0xA, 0). (game.c) */
void camFixedShot(f32 arg0, f32 arg1, f32 arg2, Vec3f *arg3, Vec3f *arg4, s32 arg5, s32 arg6);
void camUpdate(void);
void camSwing(void);
void camGlideFrom(Vec3f *arg0);
void camFaceLookAt(void);

extern s32 gCamHeight;
extern s32 gCamDist;
extern s16 gCamZoom;
/* The zoom factor of each step, and the factors main.c rescales it from. */
extern f32 gCamZoomScale[3];
extern f32 gCamZoomScaleBase[3];
extern u8 gCamZoomLocked;

/* An actor record; sound.c, the sound layer, uses it as the
 * listener. That it is an actor: 0x8028F8E0 is handed to
 * actorUpdate next to gPlayerActor and gBall (main.c), so it
 * is the same kind of object, and sound.c reads its position at
 * +0x34, a heading at +0x7C and the byte at +9 of what +0xD4 points to,
 * exactly as it does for gPlayerActor. It ends at 0x8028F9C4; what follows
 * (the camera object) is not declared here yet. */
extern Actor gCamEye;

/* The camera object; see Camera in include/camera.h for its extent and for
 * the open question of its base (0x8028F9C8 or 0x8028F9C4). */
/* The object at 0x8028F9C8 that src/game/player.c derives (its `Camera`,
 * `Aud` at +0x38 in src/game/levplat.c): a float, an actor record at +4,
 * two pointers to the position and velocity it follows, and the members
 * platRestSequence sets besides. (platform.c)
 *
 * The object at 0x8028F9C8 (src/game/player.c derives its start and calls
 * it Camera; src/game/levplat.c bases the same storage at 0x8028FA00).  The
 * two pointers nmeGrab retargets are what it follows: a position and a
 * velocity. (nme.c) */
extern Camera gCamera;
/* camera.c's last word; input.c reads it: set to leave the look-around
 * view. */
extern s32 gLookLeaving;

#endif /* CAMERA_H */
