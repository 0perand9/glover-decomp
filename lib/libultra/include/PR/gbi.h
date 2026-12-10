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
 * spelling means recovering gbi.h first; that is its own job. What is here
 * besides the shapes: the command bytes and the geometry-mode bits, constants
 * the microcode itself defines (lib/ucode/src/), which the game's display lists
 * spell by name.
 */

#include "common.h"

/* The words of one display-list command. In the SDK this is the `words`
 * member of the Gfx union; nothing in this object reaches any other member,
 * so no other member is claimed here. */
typedef struct Gfx {
    /* 0x00 */ u32 w0;
    /* 0x04 */ u32 w1;
} Gfx;

/* The command byte of each command (w0 bits 24..31), as the F3DEX
 * microcode (gspF3DEX_fifo, lib/ucode/src/) and the RDP read them. The game's hand-
 * built display lists put them in w0 as `G_X << 24`; the operands below the
 * byte stay the literal words read off the ROM. Spelled as the SDK's gbi.h
 * spells them, so that lib/libultra/src/sp/sprite.c's and worldobj.c's own copies of a few
 * are identical redefinitions (G_RDPHALF_1/2 are left to sprite.c, which
 * writes them in the Fast3D numbering). */
#define G_SPNOOP            0x00
#define G_MTX               0x01
#define G_MOVEMEM           0x03
#define G_VTX               0x04
#define G_DL                0x06
#define G_TRI2              0xB1
#define G_MODIFYVTX         0xb2
#define G_QUAD              0xb5
#define G_CLEARGEOMETRYMODE 0xb6
#define G_SETGEOMETRYMODE   0xb7
#define G_ENDDL             0xb8
#define G_SETOTHERMODE_L    0xb9
#define G_SETOTHERMODE_H    0xba
#define G_TEXTURE           0xbb
#define G_MOVEWORD          0xbc
#define G_POPMTX            0xbd
#define G_CULLDL            0xbe
#define G_TRI1              0xbf
#define G_NOOP              0xc0
#define G_TEXRECT           0xe4
#define G_TEXRECTFLIP       0xe5
#define G_RDPLOADSYNC       0xe6
#define G_RDPPIPESYNC       0xe7
#define G_RDPTILESYNC       0xe8
#define G_RDPFULLSYNC       0xe9
#define G_SETKEYGB          0xea
#define G_SETKEYR           0xeb
#define G_SETCONVERT        0xec
#define G_SETSCISSOR        0xed
#define G_SETPRIMDEPTH      0xee
#define G_RDPSETOTHERMODE   0xef
#define G_LOADTLUT          0xf0
#define G_SETTILESIZE       0xf2
#define G_LOADBLOCK         0xf3
#define G_LOADTILE          0xf4
#define G_SETTILE           0xf5
#define G_FILLRECT          0xf6
#define G_SETFILLCOLOR      0xf7
#define G_SETFOGCOLOR       0xf8
#define G_SETBLENDCOLOR     0xf9
#define G_SETPRIMCOLOR      0xfa
#define G_SETENVCOLOR       0xfb
#define G_SETCOMBINE        0xfc
#define G_SETTIMG           0xfd
#define G_SETZIMG           0xfe
#define G_SETCIMG           0xff

/* G_SETGEOMETRYMODE / G_CLEARGEOMETRYMODE's word (F3DEX). */
#define G_ZBUFFER            0x00000001
#define G_SHADE              0x00000004
#define G_SHADING_SMOOTH     0x00000200
#define G_CULL_FRONT         0x00001000
#define G_CULL_BACK          0x00002000
#define G_CULL_BOTH          0x00003000
#define G_FOG                0x00010000
#define G_LIGHTING           0x00020000
#define G_TEXTURE_GEN        0x00040000
#define G_TEXTURE_GEN_LINEAR 0x00080000
#define G_LOD                0x00100000
#define G_CLIPPING           0x00800000

/* A texture image's format and texel size (G_SETTIMG, G_SETTILE): the SDK's
 * values. texLoad and sprDrawRect switch on Texture.siz; the sprite
 * library's own copies in lib/libultra/src/sp/sprite.c are identical redefinitions. */
#define G_IM_FMT_RGBA 0
#define G_IM_FMT_YUV  1
#define G_IM_FMT_CI   2
#define G_IM_FMT_IA   3
#define G_IM_FMT_I    4

#define G_IM_SIZ_4b   0
#define G_IM_SIZ_8b   1
#define G_IM_SIZ_16b  2
#define G_IM_SIZ_32b  3

/* G_SETOTHERMODE_H's cycle type (w0 `(G_SETOTHERMODE_H << 24) | 0x001402`:
 * shift 20, two bits), the SDK's values. */
#define G_MDSFT_CYCLETYPE 20
#define G_CYC_1CYCLE (0 << G_MDSFT_CYCLETYPE)
#define G_CYC_2CYCLE (1 << G_MDSFT_CYCLETYPE)
#define G_CYC_COPY   (2 << G_MDSFT_CYCLETYPE)
#define G_CYC_FILL   (3 << G_MDSFT_CYCLETYPE)

/* One RSP vertex: position, flag, texture coordinates, colour (G_VTX loads
 * them, 0x10 bytes each). texbank.c, objbank.c and
 * light.c fill them member by member; a Footprint carries four.
 *
 * The union's alignment member is the SDK's and is not decoration:
 * worldobj.c copies vertices whole, and each copy is four word moves,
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
 * light.c builds the frame's lights in them.
 * The SDK's long long alignment: light.c had spelled the unions with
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
