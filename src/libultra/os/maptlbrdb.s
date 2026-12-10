/*
 * osMapTLBRdb: map the RDB port's TLB entry.
 *
 * libultra's assembly objects were assembly in the SDK and stay assembly
 * here. This file was generated once from the disassembly of the ROM (splat,
 * spimdisasm) and is maintained by hand from now on; it is not copied from
 * any SDK source. Built by the Makefile's build/src/%.s.o rule: cpp, then GNU
 * as at -O0, so every instruction and nop below is the ROM's.
 */

.include "macro.inc"

.set noat
.set noreorder
.set gp=64

.section .text, "ax"

glabel osMapTLBRdb
    mfc0       $t0, $10
    addiu      $t1, $zero, 0x1F
    mtc0       $t1, $0
    mtc0       $zero, $5
    addiu      $t2, $zero, 0x17
    lui        $t1, (0xC0000000 >> 16)
    mtc0       $t1, $10
    lui        $t1, (0x80000000 >> 16)
    srl        $t3, $t1, 6
    or         $t3, $t3, $t2
    mtc0       $t3, $2
    addiu      $t1, $zero, 0x1
    mtc0       $t1, $3
    nop
    tlbwi
    nop
    nop
    nop
    nop
    mtc0       $t0, $10
    jr         $ra
     nop
endlabel osMapTLBRdb
