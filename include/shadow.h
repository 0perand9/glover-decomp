#ifndef SHADOW_H
#define SHADOW_H

/*
 * src/game/shadow.c (render): shadowDraw/shadowsDraw/platShadowsCreate,
 * footprint* ("Footprint")
 */

#include "types.h"
#include "PR/gbi.h"
#include "draw.h"
#include "maths.h"

/* ---- the footprint record -------------------------------------------------- */

/* 0x90 bytes, and the size is the ROM's: it is allocated as
 * jalloc(0x90, 1, "Footprint") (0x801A73F4, 0x801A8A78, 0x801AD808,
 * 0x801B5348, 0x801B6214) and (0x90, 1, "Footprnt") (0x80176CAC,
 * 0x801A02D8). footprintInit fills one in and footprintLink links it into
 * the list at 0x8029F170 (FootprintList below); Player.unk558 points at one.
 *
 * Named after what the ROM calls the allocation (notes/names/render.tsv has
 * the name it had before: three of the five files that had a view of it,
 * player.c, nmetype.c, water.c, shared it; `NodeI` in
 * the two that only walk the list, platform.c, shadow.c).
 *
 * Something that hangs off a platform by an offset: the platform is at +0xC.
 * nmetype.c reads it as a ground particle (where it is, how long it has
 * left and how big); the position at +0x14 is from playerMakeFootprint, which
 * copies it out as one aggregate and adjusts its y.
 * footprintLink compares the word at +8 and reads +0x31 and +0x42;
 * footprintInit writes +0x08, +0x31, +0x40, +0x42 and +0x88.
 * footprintRetire (shadow.c) takes one: footprintLink walks this
 * list and calls it with the node it picked (the node goes to $a0
 * at 0x801A6AC4, the call is at 0x801A6AD4). That file had the argument as a
 * type of its own, `ObjL`. */
struct Footprint {
    /* 0x00 */ struct Footprint *prev;    /* 80179810, 801A6820 (8011C7F0 walks the list through +0 and
                                      * calls it `next`). lw at 0x8017A008; sw at 0x801A6830 */
    /* 0x04 */ struct Footprint *next;    /* named by 80179810 and 801A6820; the store at 0x801A682C
                                      * is to the sentinel's, by absolute address */
    /* 0x08 */ struct Texture *tex;         /* 801A6820: the particle's picture -- one of the three
                                      * Texture pointers texFind loads (gTexShadow, gTexBlastRing, gTexGlovePrint); handed to
                                      * texLoad (Texture *) and read through as a Texture (->unk18,
                                      * 0x801A6820's func at line 420); sw at 0x801A688C, compared for
                                      * equality between nodes at 0x801A6A1C */
    /* 0x0C */ struct Plat *plat;   /* 80165340, 80179810: lw at 0x8017A018, 0x8016F528. An s32
                                      * in 801B4010, which only stores zero (0x801B535C,
                                      * 0x801B6234) */
    /* 0x10 */ Vec3f *normalRef;         /* 80179810: lw at 0x8017A080, sw at 0x8017A0A8 */
    /* 0x14 */ Vec3f  pos;         /* copied whole by playerMakeFootprint (lw at 0x80176E0C, 10, 14) */
    /* 0x20 */ Vec3f  normal;         /* 80179810, 8019A990 (assigned whole, nmeSpawnRing:
                                      * sw at 0x801A0400) */
    /* 0x2C */ u8     r;         /* sb at 0x80176DEC, 0x801B6314. Stored only, as are g, */
    /* 0x2D */ u8     g;         /* b, unk30 and unk8A below: their sign is the files' */
    /* 0x2E */ u8     b;         /* spelling (three agree) */
    /* 0x2F */ u8     alpha;         /* lbu at 0x801A0088, 0x80176D60 */
    /* 0x30 */ u8     alphaTo;         /* sb at 0x80176D88, 0x801A03C0, 0x801B53D4 */
    /* 0x31 */ u8     flags;         /* flag bits: 801A6820 tests 0x2, 0x4 and 0x10 (lbu/andi at
                                      * 0x801A6908, 0x801A6928, 0x801A6AA0); sb at 0x801A68D8.
                                      * Only masked: the sign is CHOICE (EXCEPTIONS.md) */
    /* 0x32 */ u8     pad32[2];
    /* 0x34 */ f32    sizeRate;         /* 8019A990: lwc1 at 0x8019B224 */
    /* 0x38 */ f32    size;         /* lwc1 at 0x801A0128, 0x80174990; swc1 at 0x801B62F8 */
    /* 0x3C */ f32    sizeTo;         /* 80165340: lwc1 at 0x80176F80 (playerFootprintUpdate) */
    /* 0x40 */ s16    life;         /* 801A6820: sh at 0x801A68FC of a bare trunc.w.s of an f32;
                                      * signed by the ROM (as u16 footprintInit is 41/109) */
    /* 0x42 */ s16    age;         /* signed by the ROM: lh at 0x801A6AB0, slt against an s32 */
    /* 0x44 */ u8     pad44[4];
    /* 0x48 */ Vtx_t   vtx[4];     /* 801A6820: the quad it is drawn with. footprintDraw fills the
                                      * four in (sh 0x48..0x82, sb 0x54..0x87 off the record) and
                                      * hands their address to the RSP (addiu 0x48 at 0x801A72C8).
                                      * Vtx_t and not the Vtx union: nothing shows the record
                                      * 8-aligned */
    /* 0x88 */ s16    texExtent;         /* 801A6820: sh at 0x801A6888 from an int argument. Stored
                                      * only: the sign is CHOICE (EXCEPTIONS.md) */
    /* 0x8A */ u8     alphaStep;         /* sb at 0x80176DE8, 0x801A03D0, 0x801B53F4 */
    /* 0x8B */ u8     freeDelay;         /* 801A6820: sb at 0x801A6FCC (footprintRetire). Stored only */
    /* 0x8C */ u8     pad8C[4];
}; /* 0x90 */

/* The list of them at 0x8029F170: a sentinel, then the number linked.
 *
 * THAT THE SENTINEL AND THE COUNT ARE ONE OBJECT is the ROM's: footprintLink
 * holds &count (0x8029F200) in $a1 and forms the sentinel's address as
 * `addiu $v0,$a1,-0x90` (0x801A6A90), reading its first word as
 * `lw $v1,-0x90($a1)` (0x801A6A94). As with the other lists, only the
 * sentinel's two links are ever touched (0x8029F170 and 0x8029F174). */
struct FootprintList {
    /* 0x00 */ Footprint sentinel;
    /* 0x90 */ s32  count;
}; /* 0x94 */

void footprintListInit(void);
s32 footprintInit(Footprint *p, Vec3f *pos, Vec3f *vel, f32 arg3, f32 arg4, Texture *arg5, s32 arg6, s32 arg7);
void footprintLink(Footprint *p);
void func_801A8794(void);

extern ShadQuad gShadQuad;

/* The footprints (Footprint), shadow.c's list. */
extern FootprintList gFootprints;

#endif /* SHADOW_H */
