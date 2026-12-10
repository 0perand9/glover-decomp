/*
 * __osDisableInt / __osRestoreInt: clear Status.IE, returning the old value,
 * and put it back.
 *
 * libultra's assembly objects were assembly in the SDK and stay assembly
 * here. This file was generated once from the disassembly of the ROM (splat,
 * spimdisasm) and is maintained by hand from now on; it is not copied from
 * any SDK source. Built by the Makefile's build/lib/%.s.o rule: cpp, then GNU
 * as at -O0, so every instruction and nop below is the ROM's.
 */

.include "macro.inc"

.set noat
.set noreorder
.set gp=64

.section .text, "ax"

glabel __osDisableInt
    mfc0       $t0, $12
    addiu      $at, $zero, -0x2
    and        $t1, $t0, $at
    mtc0       $t1, $12
    andi       $v0, $t0, 0x1
    nop
    jr         $ra
     nop
endlabel __osDisableInt

glabel __osRestoreInt
    mfc0       $t0, $12
    or         $t0, $t0, $a0
    mtc0       $t0, $12
    nop
    nop
    jr         $ra
     nop
endlabel __osRestoreInt
