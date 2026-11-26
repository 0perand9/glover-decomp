#ifndef STRUCTS_H
#define STRUCTS_H

/* The game's shared types, each defined once.
 *
 * LAYOUT OF include/ (the SDK's own headers are PR/ and the libc ones):
 *
 *   common.h     the scalar typedefs; the SDK sources include it too
 *   structs.h    types more than one game file uses        (this file)
 *   functions.h  prototypes of the game's functions
 *   variables.h  the game's globals
 *
 * Three files because a prototype and a global both need the types and
 * nothing else needs anything: structs.h is at the bottom and the other two
 * include it. It is the layout the other N64 decompilations use, so the next
 * reader knows where to look. The game files include all three after
 * common.h; the SDK directories include none of them (the SDK has types named
 * Gfx, Vtx, Mtx and Sprite of its own, and so do several game files).
 *
 * WHAT MAY BE HERE. A type is here only when every file that used to define
 * it has been compared field by field (notes/reconcile/inventory_structs.md)
 * and each file's object is byte-identical with the shared definition (make
 * objcheck). A member that code reads or writes is named; a member no matched
 * function touches is padding and says so. Where two files disagreed and the
 * ROM decided, the comment at the member cites the instruction; where it did
 * not, the comment says CHOICE.
 *
 * WHAT MAY NOT. No object base or extent that the ROM does not show. Where a
 * base is "A or B, the ROM does not say", that is what the comment says.
 *
 * A name here cannot be redefined by a .c (this cc1 rejects even an identical
 * second typedef), so types private to one file keep living in that file,
 * under names that do not collide with these.
 */

#include "common.h"

#endif /* STRUCTS_H */
