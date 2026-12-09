#include "common.h"

/* SN SYSTEMS' PC FILE-SERVER CLIENT: vram [0x8010C920, 0x8010D860), 3904
 * bytes, 24 functions, -O2. The compiled half of what used to be asm/main.s.
 *
 * This was carried as "SN's host-comms and exception code, assembly in the
 * original". That holds only for [0x8010D860, 0x8010E0D0). Counted over whole
 * words (notes/FUNCTION_REGIONS.md has the script):
 *
 *                              [0x8010C920,   [0x8010D860,
 *                               0x8010D860)    0x8010E0D0)
 *   mfc0/mtc0/eret                   0             51
 *   cache                            0              2
 *   ld/sd                            0            121
 *   $k0/$k1 as an operand            0            153
 *   addiu $sp,$sp,-N prologue       20              0
 *   addu rd,rs,$zero (cc1 move)    164              0
 *
 * and every function below has cc1's shape: $s registers saved in the
 * prologue interleaved with argument copies, the first call's delay slot
 * filled by a save, returns through `jr $ra`. 0x8010D860 is 16-aligned and is
 * where the language changes, so it is the upper seam. Nothing inside the
 * range is fill and every function end is flush, so whether this is one
 * object or several cannot be told; it is carved as one.
 *
 * What it is. Everything talks to the SN development board through PI space:
 * func_8010C988/func_8010C9C0 write/read a word after polling PI_STATUS
 * (0xA4600010) for idle, the next group moves bytes and blocks between RAM
 * and the board on top of those, and func_8010D39C posts a four-word command
 * to the mailbox at 0xB1FFFFE0..0xB1FFFFEC and spins until the host answers.
 * The seven wrappers above it issue commands 0x101..0x707, which are SN's
 * PCinit, PCopen(name, mode), PCcreat(name, attr), PCclose(fd),
 * PCread(fd, buf, len), PCwrite(fd, buf, len), PClseek(fd, offset, mode);
 * the game's demo recorder calls PCopen/PCwrite/PCclose
 * (func_8010D4DC/func_8010D728/func_8010D5FC, src/code_80180A80.c).
 * func_8010D104 installs the hand-written vectors in asm/main.s and
 * func_8010D170 is the debugger's command loop that the exception stub there
 * enters.
 *
 * func_8010D170 must stay assembly while .rodata is owned by the blobs: its
 * switch table is jtbl_80100040, the first word of .rodata, and the C would
 * emit that table into this object.
 */

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010C920/func_8010C920.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010C920/func_8010C958.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010C920/func_8010C988.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010C920/func_8010C9C0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010C920/func_8010C9FC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010C920/func_8010CA44.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010C920/func_8010CA84.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010C920/func_8010CB60.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010C920/func_8010CB9C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010C920/func_8010CCB0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010C920/func_8010CD28.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010C920/func_8010CE14.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010C920/func_8010CEE0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010C920/func_8010CF54.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010C920/func_8010D104.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010C920/func_8010D170.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010C920/func_8010D39C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010C920/func_8010D470.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010C920/func_8010D490.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010C920/func_8010D4DC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010C920/func_8010D56C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010C920/func_8010D5FC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010C920/func_8010D664.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010C920/func_8010D728.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8010C920/func_8010D7F0.s")
