/* io/conteepwrite -- carved, not yet decompiled.
 *
 * Three functions, no pad between them:
 *
 *   0x801CFC50  osEepromWrite
 *   0x801CFDD8  __osPackEepWriteData
 *   0x801CFE9C  __osEepStatus
 *
 * __osEepStatus is the one that gives the grouping away: osEepromProbe
 * (0x801CFBD0) and osEepromRead (0x801D0030) both call it and neither can own
 * it, since both are separated from it by their own boundaries. The reference
 * file holds exactly these three, in this order.
 *
 * Boundaries: 12-byte pad below at 0x801CFC44. FLUSH above: osEepromRead starts on the
 * 16-byte boundary at 0x801D0030 with no pad. The bet is argued from the
 * reference closure -- these three are one file there and the next two are
 * another -- and from the call direction, since conteepread.c calls INTO this
 * object (for __osEepStatus) and not the other way round.
 */
#include "common.h"

#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/conteepwrite/osEepromWrite.s")
#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/conteepwrite/__osPackEepWriteData.s")
#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/conteepwrite/__osEepStatus.s")
