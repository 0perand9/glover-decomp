#include "common.h"

/* RUN 2'S OBJECT: vram [0x8010E0D0, 0x80110518), 24 functions, 5192 bytes.
 * The LOWEST C object in the ROM -- everything below it is SN's hand-written
 * host-comms and exception plumbing.
 *
 * notes/MAIN_CARVE.md investigated this region and DECLINED it, naming
 * 0x8010E0D0 as "the best available seam for run 2's object ... That is a
 * bet, so it is not declared." It is no longer a bet. The mechanism is
 * LANGUAGE -- the one already accepted for main_asmblob_8011C720 higher up:
 * cc1 cannot emit these instructions, so a blob containing them cannot share
 * a translation unit with C.
 *
 * MEASURED ON BOTH SIDES, by whole-word decoding of every instruction:
 *
 *                              below the seam      this object
 *     COP0 (mfc0/mtc0/tlb)           51                 0
 *     cache                           2                 0
 *     break                           1                 0
 *     ld / sd (64-bit)              121                 0
 *     $k0 or $k1 as an operand      217                 0
 *
 * 392 below, zero here. cc1 -mabi=32 emits none of them: $k0/$k1 are
 * reserved for the exception handler and are never allocatable, ld/sd are
 * not generated for 32-bit scalars, and mfc0/mtc0/cache/break have no C
 * spelling at all. The function immediately below the seam settles it by
 * itself -- it ends `ld $t0,0x208($k0)` at 0x8010E0BC and
 * `sd $t0,0x110($k0)` at 0x8010E0C4, restoring saved registers through the
 * kernel-reserved base register.
 *
 * The four apparent $k0/$k1 uses the same scan reports inside this object
 * were checked and are FALSE POSITIVES of a crude decoder: 0x8010EF40,
 * 0x8010EF44, 0x8010F08C and 0x8010F090 are swc1/lwc1 on $f27 and $f26,
 * where the rt field holds an FP register number, not a GPR. Recorded
 * because the same scan will report them again.
 *
 * THE SEAM IS UNIQUE, and that is what turns the language partition into an
 * address. The language argument puts it above 0x8010DFD4, the last mfc0.
 * The rcsid partition puts it at or below 0x8010E1C8: run 2 is the only run
 * this text references, and 0x8010E1C8 is its first referencing instruction.
 * Between 0x8010DFD4 and 0x8010E0D0 there is no function boundary at all --
 * the COP0-register dump runs through its jr $ra at 0x8010E0C8 -- and the
 * only function starts in (0x8010E0D0, 0x8010E1C8] are 0x8010E0D8 (8 mod 16)
 * and 0x8010E174 (4 mod 16), both excluded because object starts in this ROM
 * are 16-byte aligned without exception. One admissible address.
 *
 * By fill class the seam is FLUSH, and that is deliberately not what is
 * relied on.
 *
 * func_8010E0D0 AND func_8010E558 ARE C BECAUSE splat MADE THEM C, not
 * because anything was reverse-engineered: each is `jr $ra` + nop, an
 * eight-byte empty stub, and spimdisasm recognises that shape and emits
 * `void f(void) {}`. Neither had a label before this carve -- both are the
 * target of no jal, so spimdisasm folded their two words into the end of the
 * function above. Declaring the segment at 0x8010E0D0 is what made the first
 * one a symbol, the same way the segment boundary alone recovered
 * func_80155B90 and func_80139C40.
 *
 * OPT LEVEL: -O2, measured -- not one `addu $fp,$sp,$zero` in the range.
 * Assembler at -O1.
 *
 * NO SPLAT MIS-SPLIT: all 22 of the remaining labels are preceded by
 * jr $ra + delay slot and each contains a jr $ra of its own.
 *
 * RODATA: run 2, ROM 0x10A0..0x1220, deliberately NOT claimed.
 */


void func_8010E0D0(void) {
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010E0D0/func_8010E0D8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010E0D0/func_8010E174.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010E0D0/func_8010E2B4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010E0D0/func_8010E2F4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010E0D0/func_8010E400.s")

void func_8010E558(void) {
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010E0D0/func_8010E560.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010E0D0/func_8010E6AC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010E0D0/func_8010E86C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010E0D0/func_8010EB14.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010E0D0/func_8010EBE8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010E0D0/func_8010EEF8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010E0D0/func_8010F0B8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010E0D0/func_8010F1AC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010E0D0/func_8010F23C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010E0D0/func_8010F520.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010E0D0/func_8010F94C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010E0D0/func_8010F9C0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010E0D0/func_8010FB30.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010E0D0/func_8010FB80.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010E0D0/func_8010FC10.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010E0D0/func_8010FC84.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010E0D0/func_801100B8.s")
