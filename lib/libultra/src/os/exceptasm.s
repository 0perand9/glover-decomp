/*
 * The kernel's exception and thread-switch layer: __osException, the general
 * exception handler, with the interrupt dispatch through
 * __osIntOffTable/__osIntTable, and the run-queue primitives
 * (__osEnqueueAndYield, __osEnqueueThread, __osPopThread,
 * __osDispatchThread, __osCleanupThread). Its .rodata (the two dispatch
 * tables) and .data (__osHwIntTable) are at the end, each in the section the
 * layout places with this object.
 *
 * libultra's assembly objects were assembly in the SDK and stay assembly
 * here. This file was generated once from the disassembly of the ROM (splat,
 * spimdisasm) and is maintained by hand from now on; it is not copied from
 * any SDK source. Built by the Makefile's build/lib/%.s.o rule: cpp, then GNU
 * as at -O0, so every instruction and nop below is the ROM's.
 */

/* RCP registers this object touches, as KSEG1 (uncached) addresses. The
 * SP/VI/AI/PI/SI ones are in PR/rcp.h; the MIPS interface's are not. */
#include "PR/rcp.h"
#define PHYS_TO_K1(x)       ((x) | 0xA0000000)
#define MI_MODE_REG         0x04300000
#define MI_INTR_REG         0x04300008
#define MI_INTR_MASK_REG    0x0430000C

.include "macro.inc"

.set noat
.set noreorder
.set gp=64

.section .text, "ax"

glabel __osException
    lui        $k0, %hi(D_801C6630)
    addiu      $k0, $k0, %lo(D_801C6630)
    jr         $k0
     nop
  alabel D_801C6630
    lui        $k0, %hi(__osThreadSave)
    addiu      $k0, $k0, %lo(__osThreadSave)
    sd         $at, 0x20($k0)
    mfc0       $k1, $12
    sw         $k1, 0x118($k0)
    addiu      $at, $zero, -0x4
    and        $k1, $k1, $at
    mtc0       $k1, $12
    sd         $t0, 0x58($k0)
    sd         $t1, 0x60($k0)
    sd         $t2, 0x68($k0)
    sw         $zero, 0x18($k0)
    mfc0       $t0, $13
    addu       $t0, $k0, $zero
    lui        $k0, %hi(__osRunningThread)
    lw         $k0, %lo(__osRunningThread)($k0)
    ld         $t1, 0x20($t0)
    sd         $t1, 0x20($k0)
    ld         $t1, 0x118($t0)
    sd         $t1, 0x118($k0)
    ld         $t1, 0x58($t0)
    sd         $t1, 0x58($k0)
    ld         $t1, 0x60($t0)
    sd         $t1, 0x60($k0)
    ld         $t1, 0x68($t0)
    sd         $t1, 0x68($k0)
    sd         $v0, 0x28($k0)
    sd         $v1, 0x30($k0)
    sd         $a0, 0x38($k0)
    sd         $a1, 0x40($k0)
    sd         $a2, 0x48($k0)
    sd         $a3, 0x50($k0)
    sd         $t3, 0x70($k0)
    sd         $t4, 0x78($k0)
    sd         $t5, 0x80($k0)
    sd         $t6, 0x88($k0)
    sd         $t7, 0x90($k0)
    sd         $s0, 0x98($k0)
    sd         $s1, 0xA0($k0)
    sd         $s2, 0xA8($k0)
    sd         $s3, 0xB0($k0)
    sd         $s4, 0xB8($k0)
    sd         $s5, 0xC0($k0)
    sd         $s6, 0xC8($k0)
    sd         $s7, 0xD0($k0)
    sd         $t8, 0xD8($k0)
    sd         $t9, 0xE0($k0)
    sd         $gp, 0xE8($k0)
    sd         $sp, 0xF0($k0)
    sd         $fp, 0xF8($k0)
    sd         $ra, 0x100($k0)
    mflo       $t0
    sd         $t0, 0x108($k0)
    mfhi       $t0
    sd         $t0, 0x110($k0)
    lw         $k1, 0x118($k0)
    andi       $t1, $k1, 0xFF00
    beqz       $t1, .L801C6764
     nop
    lui        $t0, %hi(__OSGlobalIntMask)
    addiu      $t0, $t0, %lo(__OSGlobalIntMask)
    lw         $t0, 0x0($t0)
    addiu      $at, $zero, -0x1
    xor        $t2, $t0, $at
    andi       $t2, $t2, 0xFF00
    or         $t4, $t1, $t2
    lui        $at, (0xFFFF00FF >> 16)
    ori        $at, $at, (0xFFFF00FF & 0xFFFF)
    and        $t3, $k1, $at
    or         $t3, $t3, $t4
    sw         $t3, 0x118($k0)
    andi       $t0, $t0, 0xFF00
    and        $t1, $t1, $t0
    lui        $at, (0xFFFF00FF >> 16)
    ori        $at, $at, (0xFFFF00FF & 0xFFFF)
    and        $k1, $k1, $at
    or         $k1, $k1, $t1
  .L801C6764:
    lui        $t1, %hi(PHYS_TO_K1(MI_INTR_MASK_REG))
    lw         $t1, %lo(PHYS_TO_K1(MI_INTR_MASK_REG))($t1)
    beqz       $t1, .L801C679C
     nop
    lui        $t0, %hi(__OSGlobalIntMask)
    addiu      $t0, $t0, %lo(__OSGlobalIntMask)
    lw         $t0, 0x0($t0)
    srl        $t0, $t0, 16
    addiu      $at, $zero, -0x1
    xor        $t0, $t0, $at
    andi       $t0, $t0, 0x3F
    lw         $t4, 0x128($k0)
    and        $t0, $t0, $t4
    or         $t1, $t1, $t0
  .L801C679C:
    sw         $t1, 0x128($k0)
    mfc0       $t0, $14
    sw         $t0, 0x11C($k0)
    lw         $t0, 0x18($k0)
    beqz       $t0, .L801C6800
     nop
    cfc1       $t0, $31
    nop
    sw         $t0, 0x12C($k0)
    sdc1       $f0, 0x130($k0)
    sdc1       $f2, 0x138($k0)
    sdc1       $f4, 0x140($k0)
    sdc1       $f6, 0x148($k0)
    sdc1       $f8, 0x150($k0)
    sdc1       $f10, 0x158($k0)
    sdc1       $f12, 0x160($k0)
    sdc1       $f14, 0x168($k0)
    sdc1       $f16, 0x170($k0)
    sdc1       $f18, 0x178($k0)
    sdc1       $f20, 0x180($k0)
    sdc1       $f22, 0x188($k0)
    sdc1       $f24, 0x190($k0)
    sdc1       $f26, 0x198($k0)
    sdc1       $f28, 0x1A0($k0)
    sdc1       $f30, 0x1A8($k0)
  .L801C6800:
    mfc0       $t0, $13
    sw         $t0, 0x120($k0)
    addiu      $t1, $zero, 0x2
    sh         $t1, 0x10($k0)
    andi       $t1, $t0, 0x7C
    addiu      $t2, $zero, 0x24
    beq        $t1, $t2, .L801C6B00
     nop
    addiu      $t2, $zero, 0x2C
    beq        $t1, $t2, .L801C6C50
     nop
    addiu      $t2, $zero, 0x0
    bne        $t1, $t2, .L801C6B64
     nop
    and        $s0, $k1, $t0
  .L801C683C:
    andi       $t1, $s0, 0xFF00
    srl        $t2, $t1, 12
    bnez       $t2, .L801C6854
     nop
    srl        $t2, $t1, 8
    addi       $t2, $t2, 0x10
  .L801C6854:
    lui        $at, %hi(__osIntOffTable)
    addu       $at, $at, $t2
    lbu        $t2, %lo(__osIntOffTable)($at)
    lui        $at, %hi(__osIntTable)
    addu       $at, $at, $t2
    lw         $t2, %lo(__osIntTable)($at)
    jr         $t2
     nop
  jlabel .L801C6874
    addiu      $at, $zero, -0x2001
    b          .L801C683C
     and       $s0, $s0, $at
  jlabel .L801C6880
    addiu      $at, $zero, -0x4001
    b          .L801C683C
     and       $s0, $s0, $at
  jlabel .L801C688C
    mfc0       $t1, $11
    mtc0       $t1, $11
    addiu      $a0, $zero, 0x18
    jal        send_mesg
     nop
    lui        $at, (0xFFFF7FFF >> 16)
    ori        $at, $at, (0xFFFF7FFF & 0xFFFF)
    b          .L801C683C
     and       $s0, $s0, $at
  jlabel .L801C68B0
    addiu      $a0, $zero, 0x10
    addiu      $at, $zero, -0x801
    and        $s0, $s0, $at
    lui        $sp, %hi(leoDiskStack)
    addiu      $sp, $sp, %lo(leoDiskStack)
    addiu      $sp, $sp, 0xFF0
    addiu      $t2, $zero, 0x4
    lui        $at, %hi(__osHwIntTable)
    addu       $at, $at, $t2
    lw         $t2, %lo(__osHwIntTable)($at)
    beqz       $t2, .L801C68F8
     nop
    jalr       $t2
     nop
    beqz       $v0, .L801C68F8
     addiu     $a0, $zero, 0x10
    b          .L801C6B18
     nop
  .L801C68F8:
    jal        send_mesg
     nop
    b          .L801C683C
     nop
  jlabel .L801C6908
    lui        $s1, %hi(PHYS_TO_K1(MI_INTR_REG))
    lw         $s1, %lo(PHYS_TO_K1(MI_INTR_REG))($s1)
    lui        $t0, %hi(__OSGlobalIntMask)
    addiu      $t0, $t0, %lo(__OSGlobalIntMask)
    lw         $t0, 0x0($t0)
    srl        $t0, $t0, 16
    and        $s1, $s1, $t0
    andi       $t1, $s1, 0x1
    beqz       $t1, .L801C697C
     nop
    andi       $s1, $s1, 0x3E
    lui        $t4, %hi(PHYS_TO_K1(SP_STATUS_REG))
    lw         $t4, %lo(PHYS_TO_K1(SP_STATUS_REG))($t4)
    ori        $t1, $zero, 0x8008
    lui        $at, %hi(PHYS_TO_K1(SP_STATUS_REG))
    sw         $t1, %lo(PHYS_TO_K1(SP_STATUS_REG))($at)
    andi       $t4, $t4, 0x300
    beqz       $t4, .L801C696C
     nop
    jal        send_mesg
     addiu     $a0, $zero, 0x20
    beqz       $s1, .L801C6A48
     nop
    b          .L801C697C
     nop
  .L801C696C:
    jal        send_mesg
     addiu     $a0, $zero, 0x58
    beqz       $s1, .L801C6A48
     nop
  .L801C697C:
    andi       $t1, $s1, 0x8
    beqz       $t1, .L801C69A4
     nop
    andi       $s1, $s1, 0x37
    lui        $at, %hi(PHYS_TO_K1(VI_CURRENT_REG))
    sw         $zero, %lo(PHYS_TO_K1(VI_CURRENT_REG))($at)
    jal        send_mesg
     addiu     $a0, $zero, 0x38
    beqz       $s1, .L801C6A48
     nop
  .L801C69A4:
    andi       $t1, $s1, 0x4
    beqz       $t1, .L801C69D0
     nop
    andi       $s1, $s1, 0x3B
    addiu      $t1, $zero, 0x1
    lui        $at, %hi(PHYS_TO_K1(AI_STATUS_REG))
    sw         $t1, %lo(PHYS_TO_K1(AI_STATUS_REG))($at)
    jal        send_mesg
     addiu     $a0, $zero, 0x30
    beqz       $s1, .L801C6A48
     nop
  .L801C69D0:
    andi       $t1, $s1, 0x2
    beqz       $t1, .L801C69F8
     nop
    andi       $s1, $s1, 0x3D
    lui        $at, %hi(PHYS_TO_K1(SI_STATUS_REG))
    sw         $zero, %lo(PHYS_TO_K1(SI_STATUS_REG))($at)
    jal        send_mesg
     addiu     $a0, $zero, 0x28
    beqz       $s1, .L801C6A48
     nop
  .L801C69F8:
    andi       $t1, $s1, 0x10
    beqz       $t1, .L801C6A24
     nop
    andi       $s1, $s1, 0x2F
    addiu      $t1, $zero, 0x2
    lui        $at, %hi(PHYS_TO_K1(PI_STATUS_REG))
    sw         $t1, %lo(PHYS_TO_K1(PI_STATUS_REG))($at)
    jal        send_mesg
     addiu     $a0, $zero, 0x40
    beqz       $s1, .L801C6A48
     nop
  .L801C6A24:
    andi       $t1, $s1, 0x20
    beqz       $t1, .L801C6A48
     nop
    andi       $s1, $s1, 0x1F
    addiu      $t1, $zero, 0x800
    lui        $at, %hi(PHYS_TO_K1(MI_MODE_REG))
    sw         $t1, %lo(PHYS_TO_K1(MI_MODE_REG))($at)
    jal        send_mesg
     addiu     $a0, $zero, 0x48
  .L801C6A48:
    addiu      $at, $zero, -0x401
    b          .L801C683C
     and       $s0, $s0, $at
  jlabel .L801C6A54
    lw         $k1, 0x118($k0)
    addiu      $at, $zero, -0x1001
    and        $k1, $k1, $at
    sw         $k1, 0x118($k0)
    lui        $t1, %hi(D_801F43DC)
    addiu      $t1, $t1, %lo(D_801F43DC)
    lw         $t2, 0x0($t1)
    beqz       $t2, .L801C6A84
     nop
    addiu      $at, $zero, -0x1001
    b          .L801C6B18
     and       $s0, $s0, $at
  .L801C6A84:
    addiu      $t2, $zero, 0x1
    sw         $t2, 0x0($t1)
    jal        send_mesg
     addiu     $a0, $zero, 0x70
    addiu      $at, $zero, -0x1001
    and        $s0, $s0, $at
    lui        $t2, %hi(__osRunQueue)
    lw         $t2, %lo(__osRunQueue)($t2)
    lw         $k1, 0x118($t2)
    addiu      $at, $zero, -0x1001
    and        $k1, $k1, $at
    b          .L801C6B18
     sw        $k1, 0x118($t2)
  jlabel .L801C6AB8
    addiu      $at, $zero, -0x201
    and        $t0, $t0, $at
    mtc0       $t0, $13
    addiu      $a0, $zero, 0x8
    jal        send_mesg
     nop
    addiu      $at, $zero, -0x201
    b          .L801C683C
     and       $s0, $s0, $at
  jlabel .L801C6ADC
    addiu      $at, $zero, -0x101
    and        $t0, $t0, $at
    mtc0       $t0, $13
    addiu      $a0, $zero, 0x0
    jal        send_mesg
     nop
    addiu      $at, $zero, -0x101
    b          .L801C683C
     and       $s0, $s0, $at
  .L801C6B00:
    addiu      $t1, $zero, 0x1
    sh         $t1, 0x12($k0)
    jal        send_mesg
     addiu     $a0, $zero, 0x50
    b          .L801C6B18
     nop
  jlabel .L801C6B18
    lw         $t1, 0x4($k0)
    lui        $t2, %hi(__osRunQueue)
    lw         $t2, %lo(__osRunQueue)($t2)
    lw         $t3, 0x4($t2)
    slt        $at, $t1, $t3
    beqz       $at, .L801C6B4C
     nop
    addu       $a1, $k0, $zero
    lui        $a0, %hi(__osRunQueue)
    jal        __osEnqueueThread
     addiu     $a0, $a0, %lo(__osRunQueue)
    j          __osDispatchThread
     nop
  .L801C6B4C:
    lui        $t1, %hi(__osRunQueue)
    addiu      $t1, $t1, %lo(__osRunQueue)
    lw         $t2, 0x0($t1)
    sw         $t2, 0x0($k0)
    j          __osDispatchThread
     sw        $k0, 0x0($t1)
  .L801C6B64:
    lui        $at, %hi(__osFaultedThread)
    sw         $k0, %lo(__osFaultedThread)($at)
    addiu      $t1, $zero, 0x1
    sh         $t1, 0x10($k0)
    addiu      $t1, $zero, 0x2
    sh         $t1, 0x12($k0)
    mfc0       $t2, $8
    sw         $t2, 0x124($k0)
    jal        send_mesg
     addiu     $a0, $zero, 0x60
    j          __osDispatchThread
     nop
endlabel __osException

glabel send_mesg
    addu       $s2, $ra, $zero
    lui        $t2, %hi(__osEventStateTab)
    addiu      $t2, $t2, %lo(__osEventStateTab)
    addu       $t2, $t2, $a0
    lw         $t1, 0x0($t2)
    beqz       $t1, .L801C6C48
     nop
    lw         $t3, 0x8($t1)
    lw         $t4, 0x10($t1)
    slt        $at, $t3, $t4
    beqz       $at, .L801C6C48
     nop
    lw         $t5, 0xC($t1)
    addu       $t5, $t5, $t3
    div        $zero, $t5, $t4
    bnez       $t4, .L801C6BDC
     nop
    break      7
  .L801C6BDC:
    addiu      $at, $zero, -0x1
    bne        $t4, $at, .L801C6BF4
     lui       $at, (0x80000000 >> 16)
    bne        $t5, $at, .L801C6BF4
     nop
    break      6
  .L801C6BF4:
    mfhi       $t5
    lw         $t4, 0x14($t1)
    addiu      $at, $zero, 0x4
    mult       $t5, $at
    mflo       $t5
    addu       $t4, $t4, $t5
    lw         $t5, 0x4($t2)
    sw         $t5, 0x0($t4)
    addiu      $t2, $t3, 0x1
    sw         $t2, 0x8($t1)
    lw         $t2, 0x0($t1)
    lw         $t3, 0x0($t2)
    beqz       $t3, .L801C6C48
     nop
    jal        __osPopThread
     addu      $a0, $t1, $zero
    addu       $t2, $v0, $zero
    addu       $a1, $t2, $zero
    lui        $a0, %hi(__osRunQueue)
    jal        __osEnqueueThread
     addiu     $a0, $a0, %lo(__osRunQueue)
  .L801C6C48:
    jr         $s2
     nop
  .L801C6C50:
    lui        $at, (0x30000000 >> 16)
    and        $t1, $t0, $at
    srl        $t1, $t1, 28
    addiu      $t2, $zero, 0x1
    bne        $t1, $t2, .L801C6B64
     nop
    addiu      $t1, $zero, 0x1
    sw         $t1, 0x18($k0)
    lw         $k1, 0x118($k0)
    lui        $at, (0x20000000 >> 16)
    or         $k1, $k1, $at
    b          .L801C6B4C
     sw        $k1, 0x118($k0)
endlabel send_mesg

glabel __osEnqueueAndYield
    lui        $a1, %hi(__osRunningThread)
    lw         $a1, %lo(__osRunningThread)($a1)
    mfc0       $t0, $12
    ori        $t0, $t0, 0x2
    sw         $t0, 0x118($a1)
    sd         $s0, 0x98($a1)
    sd         $s1, 0xA0($a1)
    sd         $s2, 0xA8($a1)
    sd         $s3, 0xB0($a1)
    sd         $s4, 0xB8($a1)
    sd         $s5, 0xC0($a1)
    sd         $s6, 0xC8($a1)
    sd         $s7, 0xD0($a1)
    sd         $gp, 0xE8($a1)
    sd         $sp, 0xF0($a1)
    sd         $fp, 0xF8($a1)
    sd         $ra, 0x100($a1)
    sw         $ra, 0x11C($a1)
    lw         $k1, 0x18($a1)
    beqz       $k1, .L801C6CFC
     nop
    cfc1       $k1, $31
    nop
    sw         $k1, 0x12C($a1)
    sdc1       $f20, 0x180($a1)
    sdc1       $f22, 0x188($a1)
    sdc1       $f24, 0x190($a1)
    sdc1       $f26, 0x198($a1)
    sdc1       $f28, 0x1A0($a1)
    sdc1       $f30, 0x1A8($a1)
  .L801C6CFC:
    lw         $k1, 0x118($a1)
    andi       $t1, $k1, 0xFF00
    beqz       $t1, .L801C6D3C
     nop
    lui        $t0, %hi(__OSGlobalIntMask)
    addiu      $t0, $t0, %lo(__OSGlobalIntMask)
    lw         $t0, 0x0($t0)
    addiu      $at, $zero, -0x1
    xor        $t0, $t0, $at
    andi       $t0, $t0, 0xFF00
    or         $t1, $t1, $t0
    lui        $at, (0xFFFF00FF >> 16)
    ori        $at, $at, (0xFFFF00FF & 0xFFFF)
    and        $k1, $k1, $at
    or         $k1, $k1, $t1
    sw         $k1, 0x118($a1)
  .L801C6D3C:
    lui        $k1, %hi(PHYS_TO_K1(MI_INTR_MASK_REG))
    lw         $k1, %lo(PHYS_TO_K1(MI_INTR_MASK_REG))($k1)
    beqz       $k1, .L801C6D74
     nop
    lui        $k0, %hi(__OSGlobalIntMask)
    addiu      $k0, $k0, %lo(__OSGlobalIntMask)
    lw         $k0, 0x0($k0)
    srl        $k0, $k0, 16
    addiu      $at, $zero, -0x1
    xor        $k0, $k0, $at
    andi       $k0, $k0, 0x3F
    lw         $t0, 0x128($a1)
    and        $k0, $k0, $t0
    or         $k1, $k1, $k0
  .L801C6D74:
    beqz       $a0, .L801C6D84
     sw        $k1, 0x128($a1)
    jal        __osEnqueueThread
     nop
  .L801C6D84:
    j          __osDispatchThread
     nop
endlabel __osEnqueueAndYield

glabel __osEnqueueThread
    addu       $t9, $a0, $zero
    lw         $t8, 0x0($a0)
    lw         $t7, 0x4($a1)
    lw         $t6, 0x4($t8)
    slt        $at, $t6, $t7
    bnez       $at, .L801C6DC0
     nop
  .L801C6DA8:
    addu       $t9, $t8, $zero
    lw         $t8, 0x0($t8)
    lw         $t6, 0x4($t8)
    slt        $at, $t6, $t7
    beqz       $at, .L801C6DA8
     nop
  .L801C6DC0:
    lw         $t8, 0x0($t9)
    sw         $t8, 0x0($a1)
    sw         $a1, 0x0($t9)
    jr         $ra
     sw        $a0, 0x8($a1)
endlabel __osEnqueueThread

glabel __osPopThread
    lw         $v0, 0x0($a0)
    lw         $t9, 0x0($v0)
    jr         $ra
     sw        $t9, 0x0($a0)
endlabel __osPopThread

glabel __osDispatchThread
    lui        $a0, %hi(__osRunQueue)
    jal        __osPopThread
     addiu     $a0, $a0, %lo(__osRunQueue)
    lui        $at, %hi(__osRunningThread)
    sw         $v0, %lo(__osRunningThread)($at)
    addiu      $t0, $zero, 0x4
    sh         $t0, 0x10($v0)
    addu       $k0, $v0, $zero
    lw         $k1, 0x118($k0)
    lui        $t0, %hi(__OSGlobalIntMask)
    addiu      $t0, $t0, %lo(__OSGlobalIntMask)
    lw         $t0, 0x0($t0)
    andi       $t0, $t0, 0xFF00
    andi       $t1, $k1, 0xFF00
    and        $t1, $t1, $t0
    lui        $at, (0xFFFF00FF >> 16)
    ori        $at, $at, (0xFFFF00FF & 0xFFFF)
    and        $k1, $k1, $at
    or         $k1, $k1, $t1
    mtc0       $k1, $12
    ld         $at, 0x20($k0)
    ld         $v0, 0x28($k0)
    ld         $v1, 0x30($k0)
    ld         $a0, 0x38($k0)
    ld         $a1, 0x40($k0)
    ld         $a2, 0x48($k0)
    ld         $a3, 0x50($k0)
    ld         $t0, 0x58($k0)
    ld         $t1, 0x60($k0)
    ld         $t2, 0x68($k0)
    ld         $t3, 0x70($k0)
    ld         $t4, 0x78($k0)
    ld         $t5, 0x80($k0)
    ld         $t6, 0x88($k0)
    ld         $t7, 0x90($k0)
    ld         $s0, 0x98($k0)
    ld         $s1, 0xA0($k0)
    ld         $s2, 0xA8($k0)
    ld         $s3, 0xB0($k0)
    ld         $s4, 0xB8($k0)
    ld         $s5, 0xC0($k0)
    ld         $s6, 0xC8($k0)
    ld         $s7, 0xD0($k0)
    ld         $t8, 0xD8($k0)
    ld         $t9, 0xE0($k0)
    ld         $gp, 0xE8($k0)
    ld         $sp, 0xF0($k0)
    ld         $fp, 0xF8($k0)
    ld         $ra, 0x100($k0)
    ld         $k1, 0x108($k0)
    mtlo       $k1
    ld         $k1, 0x110($k0)
    mthi       $k1
    lw         $k1, 0x11C($k0)
    mtc0       $k1, $14
    lw         $k1, 0x18($k0)
    beqz       $k1, .L801C6F14
     nop
    lw         $k1, 0x12C($k0)
    ctc1       $k1, $31
    ldc1       $f0, 0x130($k0)
    ldc1       $f2, 0x138($k0)
    ldc1       $f4, 0x140($k0)
    ldc1       $f6, 0x148($k0)
    ldc1       $f8, 0x150($k0)
    ldc1       $f10, 0x158($k0)
    ldc1       $f12, 0x160($k0)
    ldc1       $f14, 0x168($k0)
    ldc1       $f16, 0x170($k0)
    ldc1       $f18, 0x178($k0)
    ldc1       $f20, 0x180($k0)
    ldc1       $f22, 0x188($k0)
    ldc1       $f24, 0x190($k0)
    ldc1       $f26, 0x198($k0)
    ldc1       $f28, 0x1A0($k0)
    ldc1       $f30, 0x1A8($k0)
  .L801C6F14:
    lw         $k1, 0x128($k0)
    lui        $k0, %hi(__OSGlobalIntMask)
    addiu      $k0, $k0, %lo(__OSGlobalIntMask)
    lw         $k0, 0x0($k0)
    srl        $k0, $k0, 16
    and        $k1, $k1, $k0
    sll        $k1, $k1, 1
    lui        $k0, %hi(__osRcpImTable)
    addiu      $k0, $k0, %lo(__osRcpImTable)
    addu       $k1, $k1, $k0
    lhu        $k1, 0x0($k1)
    lui        $k0, (0xA430000C >> 16)
    ori        $k0, $k0, (0xA430000C & 0xFFFF)
    sw         $k1, 0x0($k0)
    nop
    nop
    nop
    nop
    eret
endlabel __osDispatchThread

glabel __osCleanupThread
    addu       $a0, $zero, $zero
    jal        osDestroyThread
     nop
endlabel __osCleanupThread

.section .rodata, "a"

dlabel __osIntOffTable
    .byte 0x00
    .byte 0x14
    .byte 0x18
    .byte 0x18
    .byte 0x1C
    .byte 0x1C
    .byte 0x1C
    .byte 0x1C
    .byte 0x20
    .byte 0x20
    .byte 0x20
    .byte 0x20
    .byte 0x20
    .byte 0x20
    .byte 0x20
    .byte 0x20
    .byte 0x00
    .byte 0x04
    .byte 0x08
    .byte 0x08
    .byte 0x0C
    .byte 0x0C
    .byte 0x0C
    .byte 0x0C
    .byte 0x10
    .byte 0x10
    .byte 0x10
    .byte 0x10
    .byte 0x10
    .byte 0x10
    .byte 0x10
    .byte 0x10
enddlabel __osIntOffTable

dlabel __osIntTable
    .word .L801C6B18
    .word .L801C6ADC
    .word .L801C6AB8
    .word .L801C6908
    .word .L801C68B0
    .word .L801C6A54
    .word .L801C6874
    .word .L801C6880
    .word .L801C688C
    .word 0x00000000
    .word 0x00000000
    .word 0x00000000
enddlabel __osIntTable

.section .data, "wa"

dlabel __osHwIntTable
    .word 0x00000000
    .word 0x00000000
    .word 0x00000000
    .word 0x00000000
    .word 0x00000000
enddlabel __osHwIntTable

/* Automatically generated and unreferenced pad */
dlabel D_801F43C4
    .word 0x00000000
    .word 0x00000000
    .word 0x00000000
enddlabel D_801F43C4
