#include "common.h"

/* The head of this object's .rodata run: the unreferenced rcsid pair every
 * source file in this ROM emits. Nothing points at it, so splat cannot place
 * it by migration and drops it wherever its own ordering happens to fall; it
 * has to lead the file by hand or every later literal in the run is emitted
 * 0x24 bytes early. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_80188F90/D_801094F0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80188F90/func_80188F90.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80188F90/func_80188FB4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80188F90/func_80188FD8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80188F90/func_80189040.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80188F90/func_80189098.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80188F90/func_801890EC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80188F90/func_801891A4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80188F90/func_801891E4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80188F90/func_80189224.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80188F90/func_8018978C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80188F90/func_80189908.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80188F90/func_80189A58.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80188F90/func_80189B50.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80188F90/func_80189BE8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80188F90/func_80189C9C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80188F90/func_80189E78.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80188F90/func_8018A050.s")
