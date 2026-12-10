/* io/vimodempallan1.c -- osViModeMpalLan1, one OSViMode and nothing else: an
 * object with no text, whose .data is vram 0x801F5570-0x801F55C0, 0x50 bytes
 * on a 16-byte line between osViModePalLan1 and io/pimgr.c's record. io/vi.c's
 * __osViInit is its only reader: it picks this record when osTvType is MPAL.
 * The bytes are the ROM's and equal osViModeTable[30] (io/vitbl.c); the ROM
 * cannot tell one object per record from one object for all three, and the
 * file split is the reference decompilations' (notes/SDK_DATA.md).
 */
#include "viint.h"

OSViMode osViModeMpalLan1 = { 30,
  { 0x0000311E, 0x00000140, 0x04651E39, 0x0000020D, 0x00040C11, 0x0C190C1A, 0x006C02EC, 0x00000200, 0x00000000 },
  { { 0x00000280, 0x00000400, 0x002501FF, 0x000E0204, 0x00000002 },
    { 0x00000280, 0x00000400, 0x002501FF, 0x000E0204, 0x00000002 } } };
