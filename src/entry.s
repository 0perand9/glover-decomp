/*
 * crt0, ROM 0x1000, vram 0x80100000: the entry point the cartridge header
 * names. IPL3 copies the first megabyte of the ROM behind the boot code to
 * 0x80100000 and jumps here. It sets the stack (D_8025F158, the top of the
 * boot stack in .bss), zeroes .bss word by word from main_BSS_START to
 * main_BSS_END (the layout's symbols, linker_scripts/rom.ld), and calls
 * boot(), which never returns; the break behind it marks that.
 *
 * Assembly in the original, as every N64 game's crt0. Generated once from the
 * disassembly of the ROM and maintained by hand from now on. Built by the
 * Makefile's build/src/%.s.o rule (cpp, then GNU as at -O0).
 */

.include "macro.inc"

.set noat
.set noreorder
.set gp=64

.section .text, "ax"

glabel func_80100000
    lui        $sp, %hi(D_8025F158)
    addiu      $sp, $sp, %lo(D_8025F158)
    lui        $t0, %hi(main_BSS_START)
    addiu      $t0, $t0, %lo(main_BSS_START)
    lui        $t1, %hi(main_BSS_END)
    addiu      $t1, $t1, %lo(main_BSS_END)
    beq        $t0, $t1, .L80100030
     nop
  .L80100020:
    addiu      $t0, $t0, 0x4
    sltu       $at, $t0, $t1
    bnez       $at, .L80100020
     sw        $zero, -0x4($t0)
  .L80100030:
    jal        boot
     nop
    break      1, 2
endlabel func_80100000
    nop
