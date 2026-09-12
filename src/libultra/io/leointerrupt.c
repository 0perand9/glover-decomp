/* io/leointerrupt -- carved, not yet decompiled.
 *
 * Three functions, no pad between them:
 *
 *   0x801D0C90  __osLeoInterrupt
 *   0x801D119C  __osLeoAbnormalResume
 *   0x801D126C  __osLeoResume
 *
 * The first is named outright by the 64DD ASIC registers it reads -- 0xA5000508
 * and 0xA5000510, which nothing else in the ROM touches -- and by its use of
 * __OSGlobalIntMask (0x801F43E0). The other two are called from it and from
 * nowhere else, and the reference file holds exactly these three in this
 * order.
 *
 * Boundaries: 12-byte pad below at 0x801D0C84. FLUSH above: osDriveRomInit starts on the
 * 16-byte boundary at 0x801D1320 with no pad. The bet is argued from subsystem
 * -- the interrupt handler and the rom-init accessor are different files in
 * every reference layout -- and from the call graph, which does not cross.
 */
#include "common.h"

#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/leointerrupt/__osLeoInterrupt.s")
#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/leointerrupt/__osLeoAbnormalResume.s")
#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/leointerrupt/__osLeoResume.s")
