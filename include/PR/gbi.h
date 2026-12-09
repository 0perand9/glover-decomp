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
 * code_80188F90.c fill them member by member; a Ptcl carries four.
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

#endif /* _GBI_H_ */
