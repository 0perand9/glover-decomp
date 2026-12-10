#ifndef _GBI_H_
#define _GBI_H_

/* PR/gbi.h -- the graphics binary interface, cut down to what this ROM's
 * decompiled objects actually use.
 *
 * DELIBERATELY MINIMAL, and not a reconstruction of the SDK header. The real
 * gbi.h is several thousand lines: a union of one struct per RDP/RSP command
 * plus the g/gs macro pairs that pack them. None of that is recoverable
 * from a linked ROM -- the macros leave no trace, only the words they
 * produced. What IS recoverable, and all that is asserted here, is the shape
 * every display-list producer in this ROM writes through: an 8-byte, 8-aligned
 * command of two big-endian words, stepped one command at a time.
 *
 * Consequently the sprite library's command emission is still spelled as the
 * literal pairs of words read off the ROM rather than as g* macro calls. Each
 * one is annotated with the command byte it carries. Recovering the macro
 * spelling means recovering gbi.h first; that is its own job.
 */

#include "common.h"

/* The words of one display-list command. In the SDK this is the `words`
 * member of the Gfx union; nothing in this object reaches any other member,
 * so no other member is claimed here. */
typedef struct Gfx {
    /* 0x00 */ u32 w0;
    /* 0x04 */ u32 w1;
} Gfx;

/* One RSP vertex: position, flag, texture coordinates, colour (G_VTX loads
 * them, 0x10 bytes each). code_8014F400.c, code_80150110.c and
 * code_80188F90.c fill them member by member; a Footprint carries four.
 *
 * The union's alignment member is the SDK's and is not decoration:
 * code_801B7B40.c copies vertices whole, and each copy is four word moves,
 * which move_by_pieces only emits for an object aligned to 4 or more -- the
 * members alone are 2-aligned and would be copied as eight halfwords. */
typedef struct Vtx_t {
    /* 0x00 */ s16 ob[3];
    /* 0x06 */ u16 flag;
    /* 0x08 */ s16 tc[2];
    /* 0x0C */ u8  cn[4];
} Vtx_t; /* 0x10 */

typedef union Vtx {
    Vtx_t v;
    long long int force_structure_alignment;
} Vtx;

/* The lighting records the RSP reads (G_MOVEMEM): a directional light and
 * the ambient one, each a colour and its copy, the light with a direction.
 * code_80188F90.c builds the frame's lights in them.
 * The SDK's long long alignment: code_80188F90.c had spelled the unions with
 * s32 fillers (4-aligned), and every object is byte-identical either way
 * (measured, all 182); the objects of these types the ROM has are 8-aligned
 * anyway (0x80297C38, 0x802991A0, 0x802988C0). */
typedef struct {
    /* 0x00 */ u8 col[3];
    /* 0x03 */ s8 pad1;
    /* 0x04 */ u8 colc[3];
    /* 0x07 */ s8 pad2;
    /* 0x08 */ s8 dir[3];
    /* 0x0B */ s8 pad3;
} Light_t;

typedef union {
    Light_t l;
    long long int force_structure_alignment[2];
} Light;

typedef struct {
    /* 0x00 */ u8 col[3];
    /* 0x03 */ s8 pad1;
    /* 0x04 */ u8 colc[3];
    /* 0x07 */ s8 pad2;
} Ambient_t;

typedef union {
    Ambient_t l;
    long long int force_structure_alignment[1];
} Ambient;

/* Mtx is the RSP's fixed-point matrix -- 16 s15.16 values split into an
 * all-integer half and an all-fraction half, which is exactly what guMtxF2L
 * (0x801C5300) builds with its 0xFFFF0000 mask and its two walking pointers
 * 0x20 apart. */
typedef long Mtx_t[4][4];

typedef union {
    Mtx_t m;
    long long int force_structure_alignment;
} Mtx;

/* gu/lookathil.c writes these byte by byte: dir[0..2] at +0x8/+0x9/+0xA
 * (the six sb+c.lt.s sites 0x801C4F18-0x801C4FE4) and the second light's
 * dir at +0x18/+0x19/+0x1A, so each Light is 0x10, the union's alignment
 * padding the twelve bytes of members; the literal 0x80 lands on the two
 * col/colc second bytes (one addiu $v0,$zero,0x80 feeds four sb's through
 * cse). LookAt is the pair. Hilite's four ints are the sw/swc1 pair every
 * half-angle branch writes (+0x0/+0x4 first light, +0x8/+0xC second). */
typedef struct {
    Light l[2];
} LookAt;

typedef struct {
    int x1, y1, x2, y2;
} Hilite_t;

typedef union {
    Hilite_t h;
    long int force_structure_alignment[4];
} Hilite;

#endif /* _GBI_H_ */
