/* io/vigetcurrcontext.c -- __osViGetCurrentContext, vram
 * 0x801CEDF0-0x801CEDFC. Three instructions: load the .data word at
 * 0x801F4760 and return it.
 *
 * That word is the one osViGetCurrentFramebuffer dereferences, which is what
 * names it __osViCurr and this accessor with it.
 *
 * Boundaries: 8-byte pad ending at 0x801CEDF0 below, 4-byte pad at
 * 0x801CEDFC above.
 */
#include "viint.h"

__OSViContext *__osViGetCurrentContext(void) {
    return __osViCurr;
}
