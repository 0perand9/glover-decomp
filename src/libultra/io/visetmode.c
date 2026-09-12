/* io/visetmode.c -- osViSetMode, vram 0x801CEE60-0x801CEEAC. One function,
 * which is the whole object.
 *
 * Identified from the store pattern: the argument is written to __osViNext's
 * +0x08, the state halfword at +0x00 is set (not or-ed) to 1, and +0x0C is
 * loaded from +0x04 of the argument. Assigning the state rather than or-ing a
 * bit into it is the tell for osViSetMode specifically -- every other setter in
 * this directory or-s.
 *
 * The reload of +0x08 into $a1 before the second copy is in the ROM too: the
 * source reads the field back through the context rather than reusing the
 * argument, which is why the object carries a load the argument register
 * already held.
 *
 * Boundaries: 8-byte pad ending at 0x801CEE60 below, 4-byte pad at 0x801CEEAC
 * above.
 */
#include "viint.h"

void osViSetMode(OSViMode *modep) {
    u32 saveMask = __osDisableInt();

    __osViNext->modep = modep;
    __osViNext->state = VI_STATE_MODE_UPDATED;
    __osViNext->control = ((OSViMode *)__osViNext->modep)->ctrl;
    __osRestoreInt(saveMask);
}
