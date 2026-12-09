/* io/vimodepallan1.c -- osViModePalLan1, one OSViMode and nothing else: an
 * object with no text, whose .data is vram 0x801F5520-0x801F5570, 0x50 bytes
 * on a 16-byte line between osViModeNtscLan1 and osViModeMpalLan1. io/vi.c's
 * __osViInit is its only reader: it picks this record when osTvType is PAL.
 * The bytes are the ROM's and equal osViModeTable[16] (io/vitbl.c); the ROM
 * cannot tell one object per record from one object for all three, and the
 * file split is the reference decompilations' (notes/SDK_DATA.md).
 */
#include "viint.h"

OSViMode osViModePalLan1 = { 16,
  { 0x0000311E, 0x00000140, 0x04541E3A, 0x00000271, 0x00170C69, 0x0C6F0C6D, 0x00800300, 0x00000200, 0x00000000 },
  { { 0x00000280, 0x00000400, 0x005F0239, 0x0009026B, 0x00000002 },
    { 0x00000280, 0x00000400, 0x005F0239, 0x0009026B, 0x00000002 } } };
