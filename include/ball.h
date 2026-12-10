#ifndef BALL_H
#define BALL_H

/*
 * src/game/ball.c (physics): the ball: ballInit/ballUpdate/ballHit;
 * "newball2.bmp", "bowling.bmp", "beach.bmp"
 */

#include "types.h"
#include "actor.h"
#include "maths.h"
#include "sound.h"

/* The object at 0x8029F468.  Three results put it together:
 *
 *   - 0x8029F46C..0x8029F487 is one object by src/game/ball.c's result
 *     (its `Party`): ballRelease's stores to +0x1A, +0x00, a 12-byte copy
 *     at +0x04 and +0x12 keep their order only as members of one object.
 *   - 0x8029F487 on is the same symbol by address arithmetic.  powerUpStart
 *     forms 0x8029F488 as "addiu $s3,$s2,0x1" and 0x8029F550 as
 *     "addiu $a0,$s2,0xC9" off &gBallKind (0x8018CF70, 0x8018CF90);
 *     ballHit forms 0x8029F5A8 as "addiu $a0,$s1,0x121" off
 *     &gBallKind (0x801AEDD8); ballUpdate reads 0x8029F5A8 as
 *     "lw -0x22($s2)" off &D_8029F5CA (0x801AF1D4) and 0x8029F487 as
 *     "lb -0x13D($a3)" off &D_8029F5C4 (0x801AF9AC).  So the two words at
 *     0x8029F5C4 / 0x8029F5C8 are in it too, and the last address the ROM
 *     relates is 0x8029F5CA.
 *   - 0x8029F468 is a member of an aggregate: this function's tail has
 *     `la $t0` + lw/sw 0($t0) for it (0x80171568, 0x801715F4), playerDie
 *     and ballUpdate read and write it through a register the same way
 *     (0x80174368, 0x801B0AC8, 0x801B0D7C), and spelled as a scalar here 36
 *     instructions differ (measured).
 *
 * ODDITY: what is NOT shown is that 0x8029F468 is this object's first member
 * rather than a one-word aggregate of its own.  No instruction relates it to
 * 0x8029F46C; the function matches with it at offset 0, at a non-zero offset
 * of a lower symbol, and in a struct by itself (all measured).  It is placed
 * here because it is a member of something, it is the word directly below an
 * object that must start on a 4-byte boundary at or below 0x8029F484, and
 * the alternative is an aggregate of one s32.  The end is likewise the last
 * related address rounded up, 0x8029F5CC, not a size the ROM states.
 *
 * +0x20..+0x103 is an actor record (unk020): powerUpLoadModel (collect.c)
 * tests its unkC8 (0x8029F550) and writes its unk78.y (0x8029F504) exactly as
 * it does the player's second actor gPlayer.unk1F8, and ballUpdate
 * takes an actor's member offsets off it (+0x34, +0x78, +0x7C, +0x9C from
 * 0x8029F504) and its +0xC8 from 0x8029F487. 0xE4 bytes, sizeof(Actor).
 * unk15C is read as a float here (0x8016A994 lwc1); src/game/ball.c,
 * which had it and unk160 as a `Timers` of its own, only stores zero to it. */
struct BallState {
    /* 0x000 */ s32     lostTimer;  /* frames until playerLoseLife once the ball is gone */
    /* 0x004 */ Nme *holder;     /* the enemy holding the ball. `Nme *` in src/game/nme.c;
                                     * case 42 reads the s16 at +0x20 of what it points at */
    /* 0x008 */ Vec3f   holdOffset; /* where on the holder */
    /* 0x014 */ s16     holdSphere; /* the holder's sphere, -1 none. 80191120; lh at 0x8016120C, sh at
                                     * 0x80194EB4 */
    /* 0x016 */ s16     ownerTimer; /* gBall.owner is cleared when it runs out */
    /* 0x018 */ s16     unk18;
    /* 0x01A */ s16     unk1A;
    /* 0x01C */ s8      unk1C;
    /* 0x01D */ u8      unk1D;
    /* 0x01E */ s8      state;      /* 0 free, 1 held, 2 destroyed, 5 inside its holder */
    /* 0x01F */ s8      kind;       /* 0..6, the look (gBallTextures) */
    /* 0x020 */ Actor   unk020;     /* see above */
    /* 0x104 */ s32     unk104;
    /* 0x108 */ f32     unk108;     /* 801AE510: lwc1 at 0x801AFFA0 and 0x801AFFE8 (as +4 off a
                                     * register holding &unk104), swc1 at 0x801AFFD8; ballUpdate
                                     * eases it between 0 and 1 while unk104 counts down */
    /* 0x10C */ s32     unk10C;     /* 80179810, 8019A990; lw/sw at 0x8013F924/34, sw at 0x8017E5F0 */
    /* 0x110 */ Vec3f   holderRot;  /* 80191120: the holder's rot copied here whole (0x80194EF8) */
    /* 0x11C */ s32     lookFrames; /* 801AE510: a frame count; lwc1 / cvt.s.w at 0x801AF6CC, lw /
                                     * addiu 1 / sw at 0x801AF70C..20 */
    /* 0x120 */ s32     prevKind;   /* 801AE510: lw into $a1 for ballBlendPalette at 0x801AF6F4 */
    /* 0x124 */ SfxSlot sfx[2];     /* [0] rolling, [1] hit. 8011C7F0 (it was D_8029F58C there): addiu
                                     * at 0x8011CDC4, lw at 0x8011CDF4 and 0x8012AB8C; handles tested,
                                     * slots passed to sfxSlotStop */
    /* 0x15C */ f32     growth;     /* non-zero while the ball is grown */
    /* 0x160 */ s8      unk160;     /* its load at 0x8016AAA0 does not move above the
                                     * `unk0D8->... = ` store at 0x8016AA98, as a
                                     * scalar global's would */
    /* 0x161 */ u8      hits;       /* 8011C7F0; sb at 0x8011CE84, lbu at 0x801431D8 (801425D0 has
                                     * it as a global of its own, D_8029F5C9), 0x801AECF0 */
    /* 0x162 */ u8      hitGrace;   /* 8019A990: `lbu $v0,%lo(D_8029F5CA)` at 0x8019CD0C (nmeUpdateRobes) */
    /* 0x163 */ u8      maxHits;    /* 801AE510: `lbu %lo(D_8029F5CB)` at 0x801AECF8, compared with
                                     * hits (ballHit) */
};

/* BallState.state. */
enum BallStateKind {
    BALL_STATE_FREE      = 0,
    BALL_STATE_HELD      = 1, /* by an enemy, BallState.holder (nme.c sets it) */
    BALL_STATE_DESTROYED = 2, /* ballDestroy, ballShatter: the burst ballUpdate plays */
    BALL_STATE_INSIDE    = 5  /* inside its holder: physicsLateUpdate puts it there, actorCollideAndFall
                               * confines it (actorConfineToSphere) */
};

void ballInit(void);
void func_801AEB0C(void *frames);
void ballHit(void);
void ballUpdate(void);
void ballDestroy(void);
void ballSetLost(s32 frames);
void actorSquash(Actor *actor, Vec3f *dir, f32 speed, f32 max);
void ballRelease(s16 ownerFrames);
void func_801B13CC(void);
f32 ballPushSpeed(void);
f32 func_801B150C(void);
s32 ballPlayerOnTop(void);
void playerEaseToPushSpot(void);
void playerSnapToPushSpot(void);
void ballCarry(void);
void ballTurnWithPlayer(void);
s32 ballCameraWanted(void);
void actorRoll(Actor *actor, f32 dx, f32 dz);
void actorRollWithPlatform(Actor *actor);
void ballShatter(void);
void actorThrowPieces(Actor *actor, struct ActSkel *model, s32 n, f32 speed);
void ballTextureMixKind(s32 tex);
void ballBlendPalette(s32 dst, s32 src, f32 t);
void ballSetKind(s32 kind);
void ballEndGrowth(void);
void ballPlaceHitMarks(void);

extern f32 gHitMarkScaleTarget;
extern s16 gBallKindPotion[];

/* The ball's hold height, now and where it is heading (ball.c). */
extern f32 gBallHoldOffset;
extern f32 gBallHoldTarget;
extern s32 *D_8029F438;
extern struct ActSkel *D_8029F43C;
extern Texture *gBallTextures[];
extern s32 *D_8029F45C;
extern struct ActSkel *D_8029F460;

/* The object at 0x8029F468; see BallState in include/ball.h for its layout
 * and what is and is not shown about its base and extent. */
extern BallState gBallState;

extern struct ActSkel *D_8029F5CC;
extern s32 *D_8029F5D0;
extern Actor gBallHitMarks[];
extern s32 *D_8029F968;
extern s32 *D_8029F96C;
extern struct ActSkel *D_8029F970;

/* An actor record: the ball, in the same reading. BASE: ballSetKind
 * (ball.c) forms
 * 0x8029F978 as "addiu $s0,$v0,-0xC8" off a register holding 0x8029FA40, so
 * the object starts at or below 0x8029F978 and 0x8029FA40 is its +0xC8. It
 * is not 0x8029F9A0, which that file once took for the base: 0x8029F9A0,
 * 0x8029F9D0 and 0x8029FA48 are one object (ballRelease only falls into
 * place with 0x8029FA48 a member of the object its 12-byte copy writes
 * into). 0x8029F978 is also what bulletFreeHoming compares a pointer against
 * and what ballShrink passes to actorThrowPieces. */
extern Actor gBall;

extern s32 *D_8029FA5C;

/* The save slots, 0x1C bytes each, as src/game/game.c has them; this
 * file reads the byte at +0x11 of the one in use. (ball.c) */
extern struct ActSkel *D_8029FA60;

#endif /* BALL_H */
