#include "common.h"

/* RUN 19'S OBJECT, WHOLE: vram [0x8013FBC0, 0x801425C8), 13 functions, 10760
 * bytes. Previously the whole of asm/main1b, with no translation unit.
 *
 * Shape: the model/actor asset loader that sits below code_801425D0's cluster.
 * func_8013FCDC is already named from two already-matching files --
 * src/code_8014F400.c and src/code_80155B90.c both declare it
 * `func_8013FCDC(s32 size, s32 count, u8 *tag)` returning a pointer, i.e. a
 * tagged allocator -- and src/code_8014F400.c also declares
 * `func_80141C2C(void *start, void *end)` and
 * `func_80141DD8(s32, void *, void *)`. Three prototypes to start from.
 *
 * THE RCSID PARTITION SAYS "ONE OBJECT" AND LEAVES NOTHING OVER. Every
 * %hi/%lo pair in .text 0x8013FBB8-0x801425D0, parsed from the ROM rather
 * than asm/*.s and matched only within three instructions, lands in rodata
 * run 19 (pair 0x80105D60, literals 0x80105D84..0x80105F20) and in NO other
 * run -- 26 references, zero exceptions, spanning instructions
 * 0x8013FCAC..0x80142524, the full width of the text. Run 18 is
 * code_80139D70's and run 20 is code_801425D0's; both objects are already
 * declared, so there is no room for anything else.
 *
 * BOTH SEAMS were already established and nothing new is claimed at either:
 * the 8-byte SN record at 0x8013FBB8 below (now asm/main1b), and above, the
 * OPT-LEVEL seam that code_801425D0's own yaml comment derives -- every
 * function from 0x8013FBC0 to 0x801425C8 builds an $fp frame and not one
 * function from 0x801425D0 up does. What is new here is only that the text
 * between them is a TU.
 *
 * OPT LEVEL: -O0, and this is the object that measures it: `addu $fp,$sp,$zero`
 * (0x03A0F021, SN cc1's -O0 frame-pointer setup) occurs exactly 13 times in
 * the range. The assembler stays at -O1 as for every game TU.
 *
 * SPLAT MIS-SPLITS THIS OBJECT 13 -> 40. At -O0 gcc gives each loop its own
 * epilogue block and reaches it with an unconditional `j`, so spimdisasm sees
 * `j` + delay slot and reads it as the end of a function. 27 of its 40 labels
 * are such fragments, and a pragma for an epilogue block cannot be
 * decompiled, so the real extents are declared in
 * linker_scripts/symbol_addrs.txt. Every merged address was checked three
 * ways (no jal, no function pointer, preceded by `j` + slot) and THE COUNT IS
 * CONFIRMED INDEPENDENTLY: the 13 frame setups land one per declared function
 * start and none inside any fragment.
 *
 * Two things in there are worth knowing before working the file:
 *
 *  - func_801420E0 is the target of no jal and of no function pointer
 *    anywhere in the ROM. It is still a real function -- 0x801420C8 is a
 *    complete epilogue and 0x801420E0 is a prologue with its own frame setup
 *    -- and it is the standing reminder that "not called" alone never
 *    identifies a fragment.
 *
 *  - func_80141874 dispatches a switch through `jr $reg` at 0x80141A70, so
 *    THIS OBJECT HAS A JUMP TABLE. Per notes/MAIN_CARVE.md jump tables are
 *    emitted BEFORE the rcsid pair, so run 19's real rodata head is further
 *    back than 0x80105D60 by the size of its tables. Anyone claiming the
 *    rodata must establish that first; cutting at the pair would leave the
 *    table in code_80139D70's run.
 *
 * RODATA: run 19 deliberately NOT claimed -- every constant is an extern.
 */


#pragma GLOBAL_ASM("asm/nonmatchings/code_8013FBC0/func_8013FBC0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8013FBC0/func_8013FC38.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8013FBC0/func_8013FCDC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8013FBC0/func_8013FDF8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8013FBC0/func_80140528.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8013FBC0/func_80140C1C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8013FBC0/func_801411DC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8013FBC0/func_80141720.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8013FBC0/func_8014178C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8013FBC0/func_80141874.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8013FBC0/func_80141C2C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8013FBC0/func_80141DD8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8013FBC0/func_801420E0.s")
