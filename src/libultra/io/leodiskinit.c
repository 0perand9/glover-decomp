/* io/leodiskinit -- carved, not yet decompiled.
 *
 * osLeoDiskInit, 0x801D0B90-0x801D0C84. One function: osCartRomInit's shape
 * over the 64DD block, reading 0xA5000018 and programming the four PI domain
 * registers 0xA4600024..0xA4600030 directly rather than through a raw read.
 * Its handle is 0x802AFBE4 and it links onto the same list at 0x801F55DC.
 *
 * Boundaries: 12-byte pads on both sides, at 0x801D0B84 and 0x801D0C84.
 */
#include "common.h"

#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/leodiskinit/osLeoDiskInit.s")
