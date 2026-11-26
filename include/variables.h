#ifndef VARIABLES_H
#define VARIABLES_H

/* The game's globals, each declared once.
 *
 * A global is here when more than one game file refers to it and every one of
 * those files is byte-identical with this declaration (make objcheck).
 *
 * MEMBER OR GLOBAL OF ITS OWN. An address inside an object is declared as that
 * object's member, never as a symbol of its own: under this compiler the two
 * compile differently as soon as a function touches the object twice (see
 * "The vector-access mechanism" in notes/func_8016A058/HANDOFF.md), so the
 * spelling is a claim the ROM can test. Where a file is byte-exact only with
 * the free-standing spelling, it keeps its own declaration, marked
 * FREE-STANDING EXCEPTION with the measurement, and
 * notes/reconcile/EXCEPTIONS.md lists it.
 *
 * Kept in address order.
 */

#include "common.h"
#include "structs.h"

extern s32 D_802004E0;
extern u8 D_8025D578[];

#endif /* VARIABLES_H */
