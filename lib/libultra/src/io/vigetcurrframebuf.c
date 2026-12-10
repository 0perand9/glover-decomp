/* io/vigetcurrframebuf.c -- osViGetCurrentFramebuffer, vram
 * 0x801CE910-0x801CE948. One function, which is the whole object.
 *
 * Identified from behaviour: the function brackets a single load with
 * __osDisableInt/__osRestoreInt and reads +0x04 of the context pointer held in
 * the .data word at 0x801F4760. That word is the one __osViGetCurrentContext
 * (0x801CEDF0) returns outright, which is what fixes it as __osViCurr rather
 * than __osViNext -- the identical function two objects up at 0x801CEA60 reads
 * 0x801F4764 instead and is osViGetNextFramebuffer.
 *
 * Boundaries: below, the object starts flush on a 16-byte boundary at the end
 * of __osSpGetStatus (0x801CE900-0x801CE910), which is a different library and
 * certainly a different object; above, the 8-byte pad at 0x801CE948.
 */
#include "viint.h"

void *osViGetCurrentFramebuffer(void) {
    void *fp;
    u32 saveMask = __osDisableInt();

    fp = __osViCurr->framep;
    __osRestoreInt(saveMask);
    return fp;
}
