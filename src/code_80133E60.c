#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* RUN 17'S OBJECT: vram [0x80133E60, 0x80139C34), 9 functions, 24020 bytes.
 *
 * This is one of the two seams notes/MAIN_CARVE.md investigated and DECLINED,
 * on the ground that "the two internal seams have NO fill at all" and each was
 * a ~78% FLUSH bet. That is still true of the fill; what has changed is that a
 * second mechanism is available.
 *
 * THE LOWER SEAM IS PROVED BY OPTIMISATION LEVEL, measured for both objects:
 *
 *   `addu $fp,$sp,$zero` (0x03A0F021, SN cc1's -O0 frame-pointer setup)
 *   occurs NINE times in [0x80133E60, 0x80139C34) -- at 0x80133E6C,
 *   0x8013408C, 0x80135578, 0x80136418, 0x801364E4, 0x80136714, 0x80139914,
 *   0x801399F4, 0x80139AD8 -- and NOT ONCE in [0x80133900, 0x80133E60).
 *
 * The nine are one per function, each inside its function's prologue. Below
 * the seam there is no frame pointer at all, and the two clearest cases
 * exclude -O0 outright rather than merely failing to show it: func_80133900's
 * FIRST instruction is `addu $a3,$a0,$zero`, with no stack adjustment
 * anywhere, and func_80133B90 is three instructions long
 * (lw 0xDC($a0) / jr $ra / move). At -O0 this cc1 allocates a frame and
 * spills every parameter to it before use, so neither shape is reachable at
 * -O0. A different optimisation level cannot be the same translation unit.
 *
 * BY FILL CLASS THE SEAM IS STILL FLUSH and nothing changes that:
 * func_80133E24's jr $ra is at 0x80133E58, its delay slot at 0x80133E5C, and
 * 0x80133E60 is `addiu $sp,$sp,-0x30` with no padding between. The fill
 * oracle is simply silent here; the opt-level argument is what makes the
 * boundary a proof, exactly as for code_8017F25C's head.
 *
 * THE UPPER SEAM IS FILL-PROVED: twelve non-zero bytes
 * "30C02E69 64617461 24340000" -- ASCII ".idata$4" -- at 0x80139C34, after
 * func_80139ACC's jr $ra at 0x80139C2C and its delay slot. Carved as
 * asm/main2z2; the object above it is src/code_80139C40.c.
 *
 * THE RCSID PARTITION AGREES, derived independently: run 17's 140 references
 * span instructions 0x8013647C..0x80139C0C, every one inside this range, and
 * run 16's single reference (-1.0f at 0x80105934) is at 0x80133D9C, below the
 * seam. No function references two runs.
 *
 * SPLAT MIS-SPLITS THIS OBJECT 9 -> 22. The extents are declared in
 * linker_scripts/symbol_addrs.txt; every merged address was checked three
 * ways and the function count is confirmed by the nine frame setups.
 *
 * RODATA: the object owns run 17, ROM 0x6940..0x6B9C (glover.yaml). It is
 * the period assembler's li.s/li.d pool and nothing else, per function in
 * first-use order, so the functions below write their constants as plain
 * literals and must stay in text order.
 */

/* The head of the run: the unreferenced "$Revision:" pair every source file
 * in this ROM emits. Nothing points at it, so splat cannot place it by
 * migration; it has to lead the file's rodata by hand or every later literal
 * in the run is emitted 0x24 bytes early. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_80133E60/D_80105940.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80133E60/func_80133E60.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80133E60/func_8013407C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80133E60/func_80135568.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80133E60/func_8013640C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80133E60/func_801364D0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80133E60/func_801366E8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80133E60/func_8013990C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80133E60/func_801399EC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80133E60/func_80139ACC.s")
