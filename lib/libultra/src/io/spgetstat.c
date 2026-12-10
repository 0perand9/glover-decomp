/* io/spgetstat.c -- __osSpGetStatus, vram 0x801CE900-0x801CE910. Four
 * instructions: read SP_STATUS_REG and return it.
 *
 * Boundaries: 4-byte pad ending at 0x801CE900 below; above,
 * osViGetCurrentFramebuffer starts flush at 0x801CE910, so the upper seam is a
 * flush bet -- but a strong one, since the object above is the first of an
 * unbroken pad-separated chain of VI objects that closes on sirawread.c.
 */
#include "common.h"
#include <PR/rcp.h>
#include <PR/os_internal.h>

u32 __osSpGetStatus(void) {
    return IO_READ(SP_STATUS_REG);
}
