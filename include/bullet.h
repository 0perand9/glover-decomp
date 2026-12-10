#ifndef BULLET_H
#define BULLET_H

/*
 * src/game/bullet.c (enemies): bulletFire/bulletHit/bullet<Kind>Update
 * ("Bullet")
 */

#include "types.h"
#include "actor.h"
#include "maths.h"
#include "screen.h"
#include "sound.h"

/* A bullet: 0x184 bytes, and both the size and the name are the ROM's.
 * bulletNew (bullet.c) makes one with
 * jalloc(0x184, 1, "Bullet") (`addiu $a0,$zero,0x184` at 0x801AA61C,
 * the string at 0x8010B364) and hands the address 8 bytes in to
 * actorAllocParts, which sets up an Actor (`addiu $a0,$s0,0x8` at 0x801AA634).
 * So: two links, an actor, and behind the actor two sprites, which
 * bulletFree walks as an array (`addiu $s1,$s1,0x38` off +0xEC, a count
 * per kind) and takes out of the sprite list with sprUnlink; the two end
 * at +0x15C, where the next member begins.
 * The links belong to the list at 0x8029F210 (BulletList below);
 * bulletLink puts a bullet in and bulletFree takes it out.
 * Views before this: Obj and Body (the record 8 bytes in) in bullet.c,
 * NodeM in three files, Chunk in two, Effect, Wrap, Unk8029020C.
 * CHOICE of names: `prev` at +0 and `next` at +4 are four files'. The ROM
 * does not say which way is forward: bulletLink puts a new bullet beside
 * the sentinel's +0 neighbour, and draw.c walks the list through +0.
 * `act` as in Plat and Pcl (one file each had act, actor and body); `sub` is
 * three files'. */
struct Bullet {
    /* 0x000 */ struct Bullet *prev; /* lw at 0x801A8E58 (the sentinel's), 0x801A8E60; sw at 0x801A8E64 */
    /* 0x004 */ struct Bullet *next; /* sw at 0x801A8E5C, 0x801A8E6C */
    /* 0x008 */ Actor act;           /* actorAllocParts's argument, 0x801AA634 */
    /* 0x0EC */ Spr   sub[2];        /* addiu 0xEC at 0x80169F94; [0].unk18 is lh 0x104 at
                                      * 0x801A43C4, [1].unk18 lh 0x13C at 0x801A43E4 */
    /* 0x15C */ s16   age;        /* sh at 0x801AA694; lh at 0x801AB0F0 */
    /* 0x15E */ s16   unk15E;        /* lh at 0x801ADABC (bulletHit) */
    /* 0x160 */ u8    homing;        /* sb at 0x801AA6C4; lbu at 0x801AC7F4 */
    /* 0x161 */ u8    kind;          /* bulletNew's argument: sb at 0x801AA698. lbu at
                                      * 0x801A8E88; it indexes the 0xC0-byte records at 0x801F0330 */
    /* 0x162 */ s8    effect;        /* SIGNED, by the ROM: lb at 0x801AD1F8 (bulletUpdateAll, still
                                      * assembly). The three files that name it only store */
    /* 0x163 */ s8    unk163;        /* lb at 0x801A9530 (bulletFire, still assembly) */
    /* 0x164 */ Actor *target;       /* whose it is: 8019A990 compares it with the enemy and sets
                                      * it to the player. lw at 0x801AAFD8, 0x8019C884 */
    /* 0x168 */ SfxSlot sfx;         /* 8011C7F0; bulletFree passes its address to
                                      * sfxSlotStop (addiu 0x168 at 0x801A9018) */
}; /* 0x184 */

/* The list of bullets at 0x8029F210. The count is a member, and that is
 * codegen, not analogy (bullet.c): bulletLink increments it, and as
 * a member it matches where a free-standing `extern s32 D_8029F394` does not
 * (33 of 41 instructions: a non-struct scalar's load floats above the four
 * link stores made through the node pointer). */
struct BulletList {
    /* 0x000 */ Bullet sentinel;
    /* 0x184 */ s32    count;
}; /* 0x188 */

/* Rgb: one definition for 3 files (8011C7F0, 8014A5C0, 801A8E30). The text is src/game/bullet.c's. */
struct Rgb {
    /* 0x00 */ u8 r;
    /* 0x01 */ u8 g;
    /* 0x02 */ u8 b;
    /* 0x03 */ u8 pad03;
    /* 0x04 */ u8 r2;
    /* 0x05 */ u8 g2;
    /* 0x06 */ u8 b2;
    /* 0x07 */ u8 pad07;
}; /* 0x08 */

/* The per-kind bullet record, 0xC0 bytes, at 0x801F0330: bulletNew
 * indexes it from that base (sll 1 / addu / sll 6, addiu %lo(gBulletKinds)) and
 * reads members up to +0xB0, and draw.c's loadCommonModels walks the
 * same thirty records from the same base, loading the model named at +0x00
 * into +0x10 while the s16 at +0x14 is 0.  bulletFree reads that s16 as the bullet's sprite
 * count, and bulletMissileUpdate and bulletBubble1Update the f32 at +0x88.
 * bulletFire reads the two tables of four vectors (stride 0xC from +0x28
 * and +0x58, 0x801A91D8..E0), how many of them count (lbu +0x92) and a
 * second flag word at +0xB4. */
/* One of a kind's sprites: what it animates from and its colour. */
struct KindSpr {
    /* 0x00 */ WidgetDesc *desc;
    /* 0x04 */ u8 r;
    /* 0x05 */ u8 g;
    /* 0x06 */ u8 b;
    /* 0x07 */ u8 pad07;
}; /* 0x08 */

/* The bullet kinds (gBulletKinds[kind], Bullet.kind) that have a model are
 * named after it; the others are sprite kinds the ROM gives no name. */
enum BulletKindId {
    BULLET_STING = 10,
    BULLET_BUBBLE2 = 11,
    BULLET_BUBBLE1 = 12,
    BULLET_CANCERCLAW = 14,
    BULLET_BOMB = 15,
    BULLET_KLOSPIE = 16,
    BULLET_SNOWBALL = 18,
    BULLET_BOULDER = 19,
    BULLET_PRE1TOOTH = 20,
    BULLET_GBALL = 22,
    BULLET_FIREBALL = 23,
    BULLET_CANNON = 24,
    BULLET_GBALL2 = 25,     /* the second "gball.ndo" kind */
    BULLET_MISSILE = 26,
    BULLET_BOLT = 27,
    BULLET_SPIDERBOMB = 28,
    BULLET_KIND_COUNT = 30
};

/* A kind's routines (BulletKind.onEnd, .onUpdate). onEnd is run when a
 * bullet ends (its life runs out, it has no model, or it hits) and takes the
 * bullet's Actor; onUpdate is run every frame and takes the Bullet, and a
 * non-zero result ends it. notes/matching/bullet.md says how the two argument types
 * were told apart. */
typedef void (*BulletEndFn)(Actor *act);
typedef s32 (*BulletUpdateFn)(Bullet *b);

struct BulletKind {
    /* 0x00 */ u8  modelName[0x10];
    /* 0x10 */ struct ActSkel *model;
    /* 0x14 */ s16 count;
    /* 0x16 */ u8  pad16[2];
    /* 0x18 */ KindSpr spr[2];
    /* 0x28 */ Vec3f vel[4];
    /* 0x58 */ Vec3f offset[4];
    /* 0x88 */ f32 accel;
    /* 0x8C */ f32 turnRate;
    /* 0x90 */ u8  trailPtcl;
    /* 0x91 */ u8  endPtcl;
    /* 0x92 */ u8  shots;
    /* 0x93 */ u8  pad93;
    /* 0x94 */ f32 unk94;
    /* 0x98 */ f32 unk98;      /* 10.0 or 6.0 in five records of the table, 0 in the
                                * rest; no instruction in the ROM reads it */
    /* 0x9C */ u16 life;
    /* 0x9E */ s16 minHitAge;
    /* 0xA0 */ u8  homing;
    /* 0xA1 */ u8  padA1[3];
    /* 0xA4 */ u32 flags;
    /* 0xA8 */ f32 unkA8;
    /* 0xAC */ f32 unkAC;
    /* 0xB0 */ f32 radius;
    /* 0xB4 */ u32 fireFlags;
    /* 0xB8 */ BulletEndFn onEnd;
    /* 0xBC */ BulletUpdateFn onUpdate;
};

/* The block whose base address bulletSnowballEnd keeps in one register.  Its
 * extent, 0x80290300..0x802903B3, is established in src/game/ball.c:
 * bulletSnowballEnd reaches +0xC and +0x30 off 0x80290300 and func_801B13CC
 * reaches the same two addresses as -0xA4 and -0x80 off 0x802903B0.  +0xC is
 * a Vec3f: bulletCannonEnd hands it to vec3DistSq. Two files had it
 * (bullet.c, ball.c); the second also names +0xA4 and +0xAC,
 * and is where struct Mode is completed. */
struct Blk {
    /* 0x000 */ u32 flags;
    /* 0x004 */ u8 unk004[8];
    /* 0x00C */ Vec3f unk00C;
    /* 0x018 */ u8 unk018[0x18];
    /* 0x030 */ u8 unk030[0x18];
    /* 0x048 */ f32 unk048;
    /* 0x04C */ u8 unk04C[4];
    /* 0x050 */ f32 unk050;
    /* 0x054 */ f32 unk054;
    /* 0x058 */ u8 unk058[0x4C];
    /* 0x0A4 */ ActShad *unk0A4;
    /* 0x0A8 */ u8 unk0A8[4];
    /* 0x0AC */ struct Mode *unk0AC;
    /* 0x0B0 */ u8 *unk0B0;
};

void bulletListInit(void);
void bulletLink(Bullet *n);
void bulletFree(Bullet *n);
/* Six files declared it: void *, Actor * or Nme * first, s32 for the other two, and one as returning void. The definition homes both s16 as halfwords (sh 0x26($sp), sh 0x2E($sp)). */
Bullet *bulletFire(Actor *src, s16 kind, s16 flash);
/* Six files declared (Bullet *, s32, s32); every call from another file passes 0, 0. The second is the actor that fired it (bulletFire passes its own), the third an s16 only case 0xE reads. */
void bulletSetup(Bullet *b, Actor *src, s16 arg2);
/* s16: it sign-extends its argument itself before indexing the 0xC0-byte kind records (sll 16 / sra 16 at 0x801AA5C0). Seven files declared the parameter s32; every call passes a constant, and they build the same either way. */
Bullet *bulletNew(s16 kind);
void nmeEffectEnd(Nme *o, s16 effect);
void func_801AE204(s16 effect);
void bulletFreeHoming(void);
void func_801AE2E8(s16 kind, Vec3f *pos, Vec3f *vel, s32 arg3);

/* loadCommonModels's globals. The model handles are ActSkel * because that is what
 * objFind loads into (Actor.unkC8 is the same type). (draw.c) */
extern BulletKind gBulletKinds[];
extern s16 D_801F19B0;
extern s32 D_801F19B8;
extern s32 D_801F19BC;
extern Rgb D_801F19C0[];
extern f32 D_801F1A6C;

/* The list of bullets (BulletList, include/bullet.h). 0x8029F394 is its
 * count, a member and not a scalar of its own, in two files' code: in
 * bullet.c (see the type), and in levplat.c's func_8011AB30,
 * where as a non-struct scalar its load floats above the three stores into
 * cam->unk0B4 and reorg then takes the third into the `beqz` delay slot,
 * where the ROM has a nop. Five files. */
extern BulletList gBullets;

#endif /* BULLET_H */
