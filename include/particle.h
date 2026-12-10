#ifndef PARTICLE_H
#define PARTICLE_H

/*
 * src/game/particle.c (render): pclInit ("SFL_Tex"), pclSpawn,
 * pclUpdateAll, pclRing*, pclBurst
 */

#include "types.h"
#include "actor.h"
#include "screen.h"

/* A particle, what pclSpawn returns: an actor, four bytes and a sprite,
 * 0x120 bytes. The pool of them is gPcls[120] (two files declare the
 * count). draw.c's drawScene walks the pool by that stride and
 * draws each record whose byte at +0xE4 is set; water.c reads +0xE5.
 * The actor is shown by func_80175560, which copies the ball's 0x50-byte
 * ActBeh into the one at +0xD0, sets flags at +0x28 and an owner at +0x2C and
 * writes ActCol members through +0xD8; the sprite by func_80177888, which
 * passes +0xE8 to the sprite list's functions.
 * Ten views in nine files: Pcl in six, Rec120 in two, Obj120 and Obj. Five of
 * them had the actor's or the sprite's members flattened to their offsets in
 * the record.
 * CHOICE of name: Pcl, six files; `act` is what three of the five files that
 * had the actor as an Actor called it. */
struct Pcl {
    /* 0x000 */ Actor act;
    /* 0x0E4 */ u8    inUse;         /* in use. 801425D0 (the pool walk), 80179810, 801B4010 */
    /* 0x0E5 */ u8    kind;         /* lbu at 0x801B50D0 */
    /* 0x0E6 */ s16   life;         /* 80191120: sh at 0x801962C4 */
    /* 0x0E8 */ Spr   spr;         /* 80165340 had it whole; the others by offset: +0xF8 is
                                      * its unk0C.y (lwc1 at 0x801298D4), +0x100 its unk18 (lh
                                      * at 0x8019C7BC), +0x114 its unk24.unk08, and so on */
}; /* 0x120 */

/* as src/game/screen.c (game.c) */
/* Still assembly (particle.c). Read off the body: $a0 is compared as a signed word (slti 0x17 at 0x801B67E0); $a1 and $a2 are copied whole, three words each, to +0x34 and +0x58 of the record (0x801B6894, 0x801B67C8); $a3 and the word at 0x38($sp) are kept whole; the result is an element of gPcls[] (index * 0x120) or 0. Twelve files declared it, with five return types. */
Pcl *pclSpawn(s32 arg0, Vec3f *arg1, Vec3f *arg2, s32 arg3, s32 arg4);

extern ActBeh gPclBeh[120];
extern Pcl gPcls[120];

#endif /* PARTICLE_H */
