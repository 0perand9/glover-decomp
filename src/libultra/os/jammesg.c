/* os/jammesg -- carved, not yet decompiled.
 *
 * osJamMesg, 0x801D0950-0x801D0A84. One function, and it is osSendMesg's twin
 * (0x801C7560) -- the same __osDisableInt/queue-full/block-the-caller shape,
 * differing only in which end of the ring it writes. It is called from
 * osPiStartDma and from the game's audio code, never from osSendMesg's own
 * object, and the two are separated by pads, so they are not one file.
 *
 * os/ rather than io/: the function is a message-queue primitive, not a device
 * accessor, and the reference keeps it in os/jammesg.c.
 *
 * Boundaries: 12-byte pads on both sides, at 0x801D0944 and 0x801D0A84.
 */
#include "common.h"

#pragma GLOBAL_ASM("asm/nonmatchings/libultra/os/jammesg/osJamMesg.s")
