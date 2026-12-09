#include "common.h"

/* IDO-COMPILED AUDIO OBJECT 2 of 3: vram [0x801C2C10, 0x801C3708), 7
 * functions, followed by an 8-byte zero pad (asm/pad_801C3708.s). Lower seam
 * pad-proved: two zero words after func_801C2BB0's spent delay slot.
 *
 * The audio manager. func_801C2C10 creates it: osCreateMesgQueue,
 * osCreateThread/osStartThread, alHeapDBAlloc, osAiSetFrequency,
 * osCartRomInit and osDriveRomInit in one function. func_801C3198 is the
 * per-frame AI feed (osAiGetLength, osVirtualToPhysical, osAiSetNextBuffer,
 * osSendMesg). The shape is that of the SDK sample audio manager that many
 * games copied; the names are not recovered here.
 *
 * IDO-compiled like the object below it (see code_801BF800.c and
 * notes/FUNCTION_REGIONS.md). Every function is GLOBAL_ASM.
 */

#pragma GLOBAL_ASM("asm/nonmatchings/code_801C2C10/func_801C2C10.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801C2C10/func_801C3040.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801C2C10/func_801C3198.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801C2C10/func_801C3364.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801C2C10/func_801C33A4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801C2C10/func_801C35B8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801C2C10/func_801C35F0.s")
