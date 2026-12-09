#include "common.h"

/* IDO-COMPILED AUDIO OBJECT 3 of 3: vram [0x801C3710, 0x801C4024), 9
 * functions, followed by a 12-byte zero pad (asm/pad_801C4024.s) and then
 * gu/sqrtf.s. Lower seam pad-proved: two zero words after func_801C35F0's
 * spent delay slot.
 *
 * Synthesizer construction: func_801C3758 calls the same drvrnew.c
 * constructors alSynNew does, and func_801C3C34 sets up the effect bus
 * (_init_lpfilter, 30.0f and 1000.0f constants). One pooled literal at
 * .rodata 0x8010C200.
 *
 * IDO-compiled like the two objects below it (see code_801BF800.c and
 * notes/FUNCTION_REGIONS.md). Every function is GLOBAL_ASM.
 */

#pragma GLOBAL_ASM("asm/nonmatchings/code_801C3710/func_801C3710.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801C3710/func_801C3758.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801C3710/func_801C3A58.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801C3710/func_801C3AFC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801C3710/func_801C3C34.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801C3710/func_801C3F18.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801C3710/func_801C3F30.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801C3710/func_801C3F78.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801C3710/func_801C3FC0.s")
