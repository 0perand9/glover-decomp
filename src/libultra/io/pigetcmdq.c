/* io/pigetcmdq -- carved, not yet decompiled.
 *
 * osPiGetCmdQueue, 0x801D0A90-0x801D0AB0. Eight instructions and no calls:
 * it returns &__osPiDevMgr.cmdQueue (0x801F55C8) if __osPiDevMgr.active
 * (0x801F55C0) is set, and NULL otherwise.
 *
 * Boundaries: 12-byte pad below at 0x801D0A84. FLUSH above: osCartRomInit starts on the
 * 16-byte boundary at 0x801D0AB0 with no pad. The bet rests on one accessor
 * per object, which holds everywhere in this library that a pad can check it.
 */
#include "common.h"

#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/pigetcmdq/osPiGetCmdQueue.s")
