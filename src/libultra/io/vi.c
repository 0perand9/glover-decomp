/* io/vi.c -- __osViInit, vram 0x801CE950-0x801CEA54. One function, which is
 * the whole object's .text.
 *
 * Identified from what it initialises: it bzeroes two context records, points
 * the .data words at 0x801F4760 and 0x801F4764 at them, selects one of the
 * three OSViMode tables at 0x801F54D0/0x801F5520/0x801F5570 by reading osTvType
 * out of the boot globals at 0x80000300, and finishes by calling
 * __osViSwapContext. That is the VI subsystem's one-time init, and the two
 * pointers it writes are the __osViCurr/__osViNext pair every other object in
 * this directory dereferences.
 *
 * The file name is vi.c rather than viinit.c because this object owns those two
 * pointers as well as the function -- the reference decompilations keep the
 * same grouping.
 *
 * Boundaries: 8-byte pad ending at 0x801CE950 below, 12-byte pad at 0x801CEA54
 * above.
 *
 * The .data and .bss this object owns (the two pointers and the two context
 * records) are not claimed by a subsegment here: this carve is .text only, and
 * the pointers are still emitted from asm/data/main_data.data.s under the names
 * linker_scripts/symbol_addrs.txt now gives them.
 */
#include "common.h"

#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/vi/__osViInit.s")
