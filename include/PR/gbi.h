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

#endif /* _GBI_H_ */
