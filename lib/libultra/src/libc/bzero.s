/*
 * bzero: clears with unaligned stores up to a word boundary, then words.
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

glabel bzero
    negu       $v1, $a0
    slti       $at, $a1, 0xC
    bnez       $at, .L801D20A0
     nop
    andi       $v1, $v1, 0x3
    beqz       $v1, .L801D2044
     subu      $a1, $a1, $v1
    swl        $zero, 0x0($a0)
    addu       $a0, $a0, $v1
  .L801D2044:
    addiu      $at, $zero, -0x20
    and        $a3, $a1, $at
    beqz       $a3, .L801D2080
     subu      $a1, $a1, $a3
    addu       $a3, $a3, $a0
  .L801D2058:
    sw         $zero, 0x0($a0)
    sw         $zero, 0x4($a0)
    sw         $zero, 0x8($a0)
    sw         $zero, 0xC($a0)
    addiu      $a0, $a0, 0x20
    sw         $zero, -0x10($a0)
    sw         $zero, -0xC($a0)
    sw         $zero, -0x8($a0)
    bne        $a0, $a3, .L801D2058
     sw        $zero, -0x4($a0)
  .L801D2080:
    addiu      $at, $zero, -0x4
    and        $a3, $a1, $at
    beqz       $a3, .L801D20A0
     subu      $a1, $a1, $a3
    addu       $a3, $a3, $a0
  .L801D2094:
    addiu      $a0, $a0, 0x4
    bne        $a0, $a3, .L801D2094
     sw        $zero, -0x4($a0)
  .L801D20A0:
    blez       $a1, .L801D20B8
     nop
    addu       $a1, $a1, $a0
  .L801D20AC:
    addiu      $a0, $a0, 0x1
    bne        $a0, $a1, .L801D20AC
     sb        $zero, -0x1($a0)
  .L801D20B8:
    jr         $ra
     nop
endlabel bzero
