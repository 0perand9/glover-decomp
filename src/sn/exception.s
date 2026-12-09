/*
 * SN Systems' exception handler and host-debugger entry, vram
 * [0x8010D860, 0x8010E0D0), 2160 bytes. Hand-written assembly in the original
 * (notes/FUNCTION_REGIONS.md): COP0 moves, `cache`, 64-bit ld/sd, $k0/$k1,
 * `eret`, no stack frames. Built byte-for-byte from this file (the Makefile
 * runs it through cpp for the names defined below, then GNU as).
 *
 * The C half of the same library is src/code_8010C920.c, SN's PC file-server
 * client: func_8010D104 there calls sn_install_vectors, and func_8010D170 is
 * the debugger's command loop that the handler below enters.
 *
 * One object or several cannot be told: there is no fill, pad or seam record
 * anywhere in the range (every word is an instruction or the nine-word break
 * table), and the two ends are the language seam with code_8010C920 below and
 * code_8010E0D0's start above. So it is one file. No string or record names
 * any routine; the names are from what each does.
 *
 * How it works. sn_install_vectors copies a five-instruction stub over the
 * first five instructions of the general exception vector (0x80000180) and of
 * the TLB-refill vector (0x80000000), keeping the five it overwrote in the
 * stub's "saved" area. The stub parks $k0 in ErrorEPC and jumps to
 * sn_exception_handler. For an exception the debugger does not want, the
 * handler runs the saved five instructions and jumps back to the vector's
 * sixth (0x80000194 / 0x80000014): the OS's handler then runs as if nothing
 * had intervened. For one it does want, it saves every register, switches to
 * its own stack and calls the command loop, which talks to the host over the
 * SN board's mailbox; when the host lets it go, it restores everything and
 * returns with `eret`.
 *
 * Written in the original's encodings, which is why the source has
 * `bgez $zero, x` where `b x` would assemble to `beq`, `bal`, and `addi`
 * where cc1 would have written `addiu`.
 */

/* COP0 registers (the SDK's R4300.h names; numbers for the reserved ones) */
#define C0_INX          $0
#define C0_RAND         $1
#define C0_ENTRYLO0     $2
#define C0_ENTRYLO1     $3
#define C0_CONTEXT      $4
#define C0_PAGEMASK     $5
#define C0_WIRED        $6
#define C0_BADVADDR     $8
#define C0_COUNT        $9
#define C0_ENTRYHI      $10
#define C0_COMPARE      $11
#define C0_SR           $12
#define C0_CAUSE        $13
#define C0_EPC          $14
#define C0_PRID         $15
#define C0_CONFIG       $16
#define C0_LLADDR       $17
#define C0_WATCHLO      $18
#define C0_WATCHHI      $19
#define C0_XCONTEXT     $20
#define C0_ECC          $26
#define C0_CACHE_ERR    $27
#define C0_TAGLO        $28
#define C0_TAGHI        $29
#define C0_ERROR_EPC    $30

#define SR_CU1          0x20000000  /* FPU usable */
#define SR_FR           0x04000000  /* 32 64-bit FPRs */
#define SR_ERL          0x00000004  /* error level: resume at ErrorEPC */
#define CAUSE_IP3       0x00000800  /* the cartridge interrupt */
#define CAUSE_EXCSHIFT  2
#define EXC_BREAK       9           /* ExcCode of `break` */

#define CACH_PI_INDEX_INV    0x00   /* cache op: I-cache Index_Invalidate */
#define CACH_PD_INDEX_WB_INV 0x01   /* D-cache Index_Writeback_Invalidate */

#define PI_STATUS_REG   0xA4600010
#define PI_STATUS_BUSY  0x3         /* DMA busy | I/O busy */
#define SN_MAILBOX_CMD  0xB1FFFFF0  /* host -> target command word (nonzero: wants attention) */

/* `break 0x400` .. `break 0x408` call into the debugger (.Lbreak_table) */
#define BREAK_FUNC_FIRST 0x400

/* Exceptions that stop in the debugger, one bit per ExcCode: all but
 * 0 (Int, tested separately) and 11 (CpU, which the OS uses for the FPU). */
#define EXC_MASK_DEFAULT (-0x802)   /* 0xFFFFF7FE */

/*
 * The save area, D_801F5690 (.bss; src/code_8010C920.c reads it and maps the
 * host's addresses 0xF1000000.. onto it). Base $k0 throughout.
 */
#define SAVE_GPR(n)     ((n) * 8)           /* 0x000..0x0F8: $0..$31, 64-bit */
#define SAVE_LO         0x100
#define SAVE_HI         0x108
#define SAVE_PC         0x110               /* where `eret` resumes */
#define SAVE_C0(n)      (0x118 + (n) * 8)   /* 0x118..0x210: COP0 $0..$31 */
#define SAVE_FPR(n)     (0x218 + (n) * 8)   /* 0x218..0x310: $f0..$f31 */
#define SAVE_FCR0       0x318
#define SAVE_FCR31      0x31C
#define SAVE_STOP       0x320   /* byte: stop code; 1 running (C: D_801F59B0) */
#define SAVE_STATE      0x322   /* byte: cleared on a stop (C: D_801F59B2) */
#define SAVE_AT         0x328   /* scratch: the interrupted $at */
#define SAVE_V0         0x330   /* scratch: the interrupted $v0 */
#define SAVE_EXC_MASK   0x338   /* word: EXC_MASK_DEFAULT, or `break 0x406`'s $a0 */
#define SAVE_ACTIVE     0x33C   /* word: nonzero while stopped in the debugger */

.include "macro.inc"

.set noat
.set noreorder
.set gp=64
.set fp=64

.section .text, "ax"

/*
 * sn_exc_vector_stub: the five words sn_install_vectors copies to the general
 * exception vector, 0x80000180. $k0 is the only register an exception may
 * use, so it is parked in ErrorEPC (otherwise unused outside reset and NMI)
 * and the handler's address loaded into it.
 *
 * sn_exc_vector_saved: the five words the stub replaced, stored here at
 * install (zero, i.e. nops, until then), then a jump to the vector's sixth
 * word. Jumping here runs the original vector unchanged.
 */
glabel sn_exc_vector_stub
    mtc0    $k0, C0_ERROR_EPC
    lui     $k0, %hi(sn_exception_handler)
    addiu   $k0, $k0, %lo(sn_exception_handler)
    jr      $k0
     nop
alabel sn_exc_vector_saved
    nop
    nop
    nop
    nop
    nop
    lui     $k0, (0x80000194 >> 16)
    ori     $k0, $k0, (0x80000194 & 0xFFFF)
    jr      $k0
     nop

/* The same pair for the TLB-refill vector at 0x80000000. */
alabel sn_tlb_vector_stub
    mtc0    $k0, C0_ERROR_EPC
    lui     $k0, %hi(sn_exception_handler)
    addiu   $k0, $k0, %lo(sn_exception_handler)
    jr      $k0
     nop
alabel sn_tlb_vector_saved
    nop
    nop
    nop
    nop
    nop
    lui     $k0, (0x80000014 >> 16)
    ori     $k0, $k0, (0x80000014 & 0xFFFF)
    jr      $k0
     nop
endlabel sn_exc_vector_stub

/*
 * sn_install_vectors: swap the two stubs into the exception vectors, keeping
 * what they overwrite in the *_saved areas, write back and invalidate both
 * caches so the CPU fetches the new vectors, and set the exception mask to
 * EXC_MASK_DEFAULT. Called with interrupts disabled (func_8010D104).
 * An ordinary leaf with a frame for $ra.
 */
glabel sn_install_vectors
    addi    $sp, $sp, -0x8
    sw      $ra, 0x0($sp)
    lui     $t0, %hi(sn_exc_vector_stub)
    addiu   $t0, $t0, %lo(sn_exc_vector_stub)
    lui     $t1, %hi(sn_exc_vector_saved)
    addiu   $t1, $t1, %lo(sn_exc_vector_saved)
    lui     $t2, (0x80000180 >> 16)
    ori     $t2, $t2, (0x80000180 & 0xFFFF)
    lui     $t3, %hi(sn_exc_vector_saved)
    addiu   $t3, $t3, %lo(sn_exc_vector_saved)
.Lswap_exc_vector:
    lw      $t4, 0x0($t2)
    lw      $t5, 0x0($t0)
    addiu   $t0, $t0, 0x4
    sw      $t4, 0x0($t1)
    addiu   $t1, $t1, 0x4
    sw      $t5, 0x0($t2)
    bne     $t0, $t3, .Lswap_exc_vector
     addiu  $t2, $t2, 0x4
    lui     $t0, %hi(sn_tlb_vector_stub)
    addiu   $t0, $t0, %lo(sn_tlb_vector_stub)
    lui     $t1, %hi(sn_tlb_vector_saved)
    addiu   $t1, $t1, %lo(sn_tlb_vector_saved)
    lui     $t2, 0x8000
    lui     $t3, %hi(sn_tlb_vector_saved)
    addiu   $t3, $t3, %lo(sn_tlb_vector_saved)
.Lswap_tlb_vector:
    lw      $t4, 0x0($t2)
    lw      $t5, 0x0($t0)
    addiu   $t0, $t0, 0x4
    sw      $t4, 0x0($t1)
    addiu   $t1, $t1, 0x4
    sw      $t5, 0x0($t2)
    bne     $t0, $t3, .Lswap_tlb_vector
     addiu  $t2, $t2, 0x4
    jal     sn_dcache_writeback_invalidate_all
     nop
    jal     sn_icache_invalidate_all
     nop
    addiu   $t0, $zero, EXC_MASK_DEFAULT
    lui     $at, %hi(D_801F5690 + SAVE_EXC_MASK)
    sw      $t0, %lo(D_801F5690 + SAVE_EXC_MASK)($at)
    lw      $ra, 0x0($sp)
    jr      $ra
     addi   $sp, $sp, 0x8
endlabel sn_install_vectors

/*
 * sn_dcache_writeback_invalidate_all: Index_Writeback_Invalidate on every
 * line of the 8 KB data cache (16-byte lines), by index from 0x80000000.
 */
glabel sn_dcache_writeback_invalidate_all
    lui     $t0, 0x8000
    addiu   $t1, $t0, 0x1FF0
.Ldcache_line:
    cache   CACH_PD_INDEX_WB_INV, 0x0($t0)
    bne     $t0, $t1, .Ldcache_line
     addiu  $t0, $t0, 0x10
    jr      $ra
     nop
endlabel sn_dcache_writeback_invalidate_all

/*
 * sn_icache_invalidate_all: Index_Invalidate on every line of the 16 KB
 * instruction cache (32-byte lines).
 */
glabel sn_icache_invalidate_all
    lui     $t0, 0x8000
    addiu   $t1, $t0, 0x3FE0
.Licache_line:
    cache   CACH_PI_INDEX_INV, 0x0($t0)
    bne     $t0, $t1, .Licache_line
     addiu  $t0, $t0, 0x20
    jr      $ra
     nop
endlabel sn_icache_invalidate_all

/* sn_get_sr / sn_set_sr: read and write the Status register. */
glabel sn_get_sr
    mfc0    $v0, C0_SR
    jr      $ra
     nop
endlabel sn_get_sr

glabel sn_set_sr
    mtc0    $a0, C0_SR
    jr      $ra
     nop
endlabel sn_set_sr

/*
 * sn_exception_handler: entered from either vector stub with the
 * interrupted $k0 in ErrorEPC; uses $k0 as the save area's base and spills
 * $at and $v0 to scratch slots first.
 *
 * Which exceptions stop in the debugger:
 *   - an interrupt (ExcCode 0) only if Cause.IP3 is pending: the cartridge
 *     interrupt, which the SN board raises when the host wants the target;
 *   - any other exception whose bit is set in the save area's exception mask
 *     (1 << ExcCode; EXC_MASK_DEFAULT clears only Int and CpU, which the OS
 *     needs for itself);
 *   - a `break` whose code is 0x400..0x408 is a call into the debugger
 *     rather than a stop, handled through .Lbreak_table below.
 * Anything else goes to .Lchain_to_os: restore $at/$v0 and run the original
 * vector (sn_exc_vector_saved), so the OS sees the exception untouched.
 *
 * Stopping: the stop code (SAVE_STOP, the byte the host reads back) is the
 * ExcCode, 9 for a breakpoint, or what a break function sets; SAVE_ACTIVE
 * is set, every register is saved (sn_save_registers), $sp moves to the
 * debugger's stack (D_801F6010) and the command loop runs (func_8010D170,
 * C). When it returns the caches are flushed (the host may have written
 * code), SAVE_STOP becomes 1 (running), everything is restored from the save
 * area, including Status, EPC and the FPU when Status.CU1 is set (odd FPRs
 * only when Status.FR is), SAVE_ACTIVE is cleared, $k0 comes back from
 * ErrorEPC, and `eret` resumes at the saved PC.
 */
glabel sn_exception_handler
    lui     $k0, %hi(D_801F5690)
    addiu   $k0, $k0, %lo(D_801F5690)
    sd      $at, SAVE_AT($k0)
    sd      $v0, SAVE_V0($k0)
    mfc0    $at, C0_CAUSE
    lw      $v0, SAVE_EXC_MASK($k0)
    srl     $at, $at, CAUSE_EXCSHIFT
    andi    $at, $at, 0x1F
    beqz    $at, .Linterrupt
     srlv   $v0, $v0, $at
    andi    $v0, $v0, 0x1
    bnez    $v0, .Lwanted_exception
     nop
.Lchain_to_os:
    ld      $at, SAVE_AT($k0)
    ld      $v0, SAVE_V0($k0)
    bgez    $zero, sn_exc_vector_saved
     nop
.Linterrupt:
    mfc0    $at, C0_CAUSE
    nop
    andi    $at, $at, CAUSE_IP3
    beqz    $at, .Lchain_to_os
     nop
    bgez    $zero, .Lstop
     nop
.Lwanted_exception:
    /* A breakpoint: look at the `break` instruction's code field. */
    addiu   $v0, $zero, EXC_BREAK
    bne     $at, $v0, .Lstop_with_code
     nop
    mfc0    $v0, C0_EPC
    nop
    lw      $v0, 0x0($v0)
    nop
    srl     $v0, $v0, 6
    addiu   $at, $v0, -BREAK_FUNC_FIRST
    bgez    $at, .Lbreak_function
     nop
.Lstop_at_breakpoint:
    addiu   $at, $zero, EXC_BREAK
.Lstop_with_code:
    /* $at: the stop code */
    sb      $at, SAVE_STOP($k0)
    sb      $zero, SAVE_STATE($k0)
.Lstop:
    addiu   $at, $zero, 0x1
    sw      $at, SAVE_ACTIVE($k0)
    ld      $at, SAVE_AT($k0)
    ld      $v0, SAVE_V0($k0)
    sd      $ra, SAVE_GPR(31)($k0)
    jal     sn_save_registers
     nop
    lui     $sp, %hi(D_801F6010)
    addiu   $sp, $sp, %lo(D_801F6010)
    jal     func_8010D170
     nop
    jal     sn_dcache_writeback_invalidate_all
     nop
    jal     sn_icache_invalidate_all
     nop
    lui     $k0, %hi(D_801F5690)
    addiu   $k0, $k0, %lo(D_801F5690)
    addiu   $at, $zero, 0x1
    sb      $at, SAVE_STOP($k0)
    ld      $t0, SAVE_HI($k0)
    nop
    mthi    $t0
    ld      $t0, SAVE_LO($k0)
    nop
    mtlo    $t0
    ld      $t0, SAVE_C0(12)($k0)
    nop
    mtc0    $t0, C0_SR
    ld      $t0, SAVE_PC($k0)
    nop
    mtc0    $t0, C0_EPC
    ld      $t0, SAVE_GPR(26)($k0)
    mtc0    $t0, C0_ERROR_EPC
    ld      $t0, SAVE_C0(12)($k0)
    lui     $t1, (SR_CU1 >> 16)
    and     $t1, $t1, $t0
    beqz    $t1, .Lrestore_gprs
     nop
    lw      $t0, SAVE_FCR0($k0)
    nop
    ctc1    $t0, $0
    lw      $t0, SAVE_FCR31($k0)
    nop
    ctc1    $t0, $31
    ldc1    $f0, SAVE_FPR(0)($k0)
    ldc1    $f2, SAVE_FPR(2)($k0)
    ldc1    $f4, SAVE_FPR(4)($k0)
    ldc1    $f6, SAVE_FPR(6)($k0)
    ldc1    $f8, SAVE_FPR(8)($k0)
    ldc1    $f10, SAVE_FPR(10)($k0)
    ldc1    $f12, SAVE_FPR(12)($k0)
    ldc1    $f14, SAVE_FPR(14)($k0)
    ldc1    $f16, SAVE_FPR(16)($k0)
    ldc1    $f18, SAVE_FPR(18)($k0)
    ldc1    $f20, SAVE_FPR(20)($k0)
    ldc1    $f22, SAVE_FPR(22)($k0)
    ldc1    $f24, SAVE_FPR(24)($k0)
    ldc1    $f26, SAVE_FPR(26)($k0)
    ldc1    $f28, SAVE_FPR(28)($k0)
    ldc1    $f30, SAVE_FPR(30)($k0)
    lui     $t1, (SR_FR >> 16)
    and     $t1, $t1, $t0
    beqz    $t1, .Lrestore_gprs
     nop
    ldc1    $f1, SAVE_FPR(1)($k0)
    ldc1    $f3, SAVE_FPR(3)($k0)
    ldc1    $f5, SAVE_FPR(5)($k0)
    ldc1    $f7, SAVE_FPR(7)($k0)
    ldc1    $f9, SAVE_FPR(9)($k0)
    ldc1    $f11, SAVE_FPR(11)($k0)
    ldc1    $f13, SAVE_FPR(13)($k0)
    ldc1    $f15, SAVE_FPR(15)($k0)
    ldc1    $f17, SAVE_FPR(17)($k0)
    ldc1    $f19, SAVE_FPR(19)($k0)
    ldc1    $f21, SAVE_FPR(21)($k0)
    ldc1    $f23, SAVE_FPR(23)($k0)
    ldc1    $f25, SAVE_FPR(25)($k0)
    ldc1    $f27, SAVE_FPR(27)($k0)
    ldc1    $f29, SAVE_FPR(29)($k0)
    ldc1    $f31, SAVE_FPR(31)($k0)
.Lrestore_gprs:
    ld      $at, SAVE_GPR(1)($k0)
    ld      $v0, SAVE_GPR(2)($k0)
    ld      $v1, SAVE_GPR(3)($k0)
    ld      $a0, SAVE_GPR(4)($k0)
    ld      $a1, SAVE_GPR(5)($k0)
    ld      $a2, SAVE_GPR(6)($k0)
    ld      $a3, SAVE_GPR(7)($k0)
    ld      $t0, SAVE_GPR(8)($k0)
    ld      $t1, SAVE_GPR(9)($k0)
    ld      $t2, SAVE_GPR(10)($k0)
    ld      $t3, SAVE_GPR(11)($k0)
    ld      $t4, SAVE_GPR(12)($k0)
    ld      $t5, SAVE_GPR(13)($k0)
    ld      $t6, SAVE_GPR(14)($k0)
    ld      $t7, SAVE_GPR(15)($k0)
    ld      $s0, SAVE_GPR(16)($k0)
    ld      $s1, SAVE_GPR(17)($k0)
    ld      $s2, SAVE_GPR(18)($k0)
    ld      $s3, SAVE_GPR(19)($k0)
    ld      $s4, SAVE_GPR(20)($k0)
    ld      $s5, SAVE_GPR(21)($k0)
    ld      $s6, SAVE_GPR(22)($k0)
    ld      $s7, SAVE_GPR(23)($k0)
    ld      $t8, SAVE_GPR(24)($k0)
    ld      $t9, SAVE_GPR(25)($k0)
    ld      $k1, SAVE_GPR(27)($k0)
    ld      $gp, SAVE_GPR(28)($k0)
    ld      $sp, SAVE_GPR(29)($k0)
    ld      $fp, SAVE_GPR(30)($k0)
    ld      $ra, SAVE_GPR(31)($k0)
    sw      $zero, SAVE_ACTIVE($k0)
    mfc0    $k0, C0_ERROR_EPC
    eret

/*
 * The break functions: `break 0x400` .. `break 0x408`, by the code in the
 * instruction ($v0). Codes from 0x40A up stop as plain breakpoints. The test
 * is one too generous: 0x409 passes it and jumps through the word after the
 * nine-entry table, which is .Lbreak_poll_host's first instruction. As in
 * the ROM.
 */
.Lbreak_function:
    addiu   $at, $v0, -0x40A
    bgez    $at, .Lstop_at_breakpoint
     nop
    lui     $at, %hi(.Lbreak_table)
    addiu   $at, $at, %lo(.Lbreak_table)
    addiu   $v0, $v0, -BREAK_FUNC_FIRST
    sll     $v0, $v0, 2
    addu    $v0, $v0, $at
    lw      $v0, 0x0($v0)
    nop
    jr      $v0
     nop
.Lbreak_table:
    .word   .Lbreak_poll_host           /* 0x400 */
    .word   .Lbreak_stop_ff             /* 0x401 */
    .word   .Lbreak_stop_ff_2           /* 0x402 */
    .word   .Lstop_at_breakpoint        /* 0x403 */
    .word   .Lbreak_stop                /* 0x404 */
    .word   .Lbreak_remove_vectors      /* 0x405 */
    .word   .Lbreak_set_exc_mask        /* 0x406 */
    .word   .Lbreak_stop_after          /* 0x407 */
    .word   .Lbreak_get_init            /* 0x408 */

/*
 * 0x400, poll: stop if the host has posted a command in the mailbox, else
 * step over the `break` and carry on. Ignored while already stopped
 * (SAVE_ACTIVE). Waits for the PI to be idle before reading the board.
 */
.Lbreak_poll_host:
    lw      $at, SAVE_ACTIVE($k0)
    nop
    bnez    $at, .Lstep_over_break
     nop
    lui     $at, (PI_STATUS_REG >> 16)
    ori     $at, $at, (PI_STATUS_REG & 0xFFFF)
.Lwait_pi_idle:
    lw      $v0, 0x0($at)
    nop
    andi    $v0, $v0, PI_STATUS_BUSY
    bnez    $v0, .Lwait_pi_idle
     nop
    lui     $at, (SN_MAILBOX_CMD >> 16)
    ori     $at, $at, (SN_MAILBOX_CMD & 0xFFFF)
    lw      $at, 0x0($at)
    nop
    beqz    $at, .Lstep_over_break
     nop
    bgez    $zero, .Lstop
     nop

/* 0x401 and 0x402: stop with stop code 0xFF. */
.Lbreak_stop_ff:
    addiu   $at, $zero, -0x1
    j       .Lstop_with_code
     nop
.Lbreak_stop_ff_2:
    addiu   $at, $zero, -0x1
    j       .Lstop_with_code
     nop

/* 0x404: stop as a breakpoint (0x403 goes there directly). */
.Lbreak_stop:
    j       .Lstop_at_breakpoint
     nop

/* 0x405: put the original vectors back (sn_remove_vectors), carry on. */
.Lbreak_remove_vectors:
    sd      $v1, SAVE_GPR(3)($k0)
    sd      $a0, SAVE_GPR(4)($k0)
    sd      $ra, SAVE_GPR(31)($k0)
    bal     sn_remove_vectors
     nop
    ld      $ra, SAVE_GPR(31)($k0)
    ld      $a0, SAVE_GPR(4)($k0)
    bgez    $zero, .Lstep_over_break
     ld     $v1, SAVE_GPR(3)($k0)
endlabel sn_exception_handler

/*
 * sn_remove_vectors: copy the saved five words of each vector back over the
 * stub (undoing sn_install_vectors) and flush both caches. Reached only
 * through `break 0x405`, by `bal`; uses $at, $v0, $v1, $a0.
 */
glabel sn_remove_vectors
    lui     $v1, (0x80000180 >> 16)
    ori     $v1, $v1, (0x80000180 & 0xFFFF)
    lui     $v0, %hi(sn_exc_vector_saved)
    addiu   $v0, $v0, %lo(sn_exc_vector_saved)
    addi    $a0, $v0, 0x14
.Lrestore_exc_vector:
    lw      $at, 0x0($v0)
    addi    $v0, $v0, 0x4
    sw      $at, 0x0($v1)
    addi    $v1, $v1, 0x4
    bne     $v0, $a0, .Lrestore_exc_vector
     nop
    lui     $v1, 0x8000
    lui     $v0, %hi(sn_tlb_vector_saved)
    addiu   $v0, $v0, %lo(sn_tlb_vector_saved)
    addi    $a0, $v0, 0x14
.Lrestore_tlb_vector:
    lw      $at, 0x0($v0)
    addi    $v0, $v0, 0x4
    sw      $at, 0x0($v1)
    addi    $v1, $v1, 0x4
    bne     $v0, $a0, .Lrestore_tlb_vector
     nop
    jal     sn_dcache_writeback_invalidate_all
     nop
    jal     sn_icache_invalidate_all
     nop
    jr      $ra
     nop

/*
 * The handler's remaining break functions sit here, behind
 * sn_remove_vectors, in the original's order.
 *
 * 0x406: the exception mask becomes $a0; carry on.
 */
.Lbreak_set_exc_mask:
    sw      $a0, SAVE_EXC_MASK($k0)
    j       .Lstep_over_break
     nop

/* 0x407: stop with stop code 0, resuming after the `break`. */
.Lbreak_stop_after:
    mfc0    $at, C0_EPC
    nop
    addiu   $at, $at, 0x4
    mtc0    $at, C0_EPC
    addiu   $at, $zero, 0x0
    j       .Lstop_with_code
     nop

/*
 * 0x408: loads func_8010D104's address (the debugger's initialisation) into
 * $v0 -- which .Lstep_over_break then overwrites with the saved $v0, so the
 * caller never sees it. As in the ROM.
 */
.Lbreak_get_init:
    lui     $v0, %hi(func_8010D104)
    addiu   $v0, $v0, %lo(func_8010D104)
    j       .Lstep_over_break
     nop

/* Resume after the `break`: EPC += 4, restore $at/$v0 and $k0, `eret`. */
.Lstep_over_break:
    mfc0    $at, C0_EPC
    nop
    addiu   $at, $at, 0x4
    mtc0    $at, C0_EPC
    ld      $at, SAVE_AT($k0)
    ld      $v0, SAVE_V0($k0)
    mfc0    $k0, C0_ERROR_EPC
    eret
endlabel sn_remove_vectors

/*
 * sn_save_registers: store the stopped context into the save area at $k0
 * for the host to read: all GPRs (the interrupted $k0 from ErrorEPC, where
 * the stub parked it), LO and HI, all 32 COP0 registers, and when Status.CU1
 * is set FCR0, FCR31 and the even FPRs (all 32 when Status.FR is set). The
 * resume address is ErrorEPC if Status.ERL is set, else EPC. Called from the
 * handler with the interrupted $at, $v0 and $ra already back in place.
 */
glabel sn_save_registers
    sd      $zero, SAVE_GPR(0)($k0)
    sd      $at, SAVE_GPR(1)($k0)
    sd      $v0, SAVE_GPR(2)($k0)
    sd      $v1, SAVE_GPR(3)($k0)
    sd      $a0, SAVE_GPR(4)($k0)
    sd      $a1, SAVE_GPR(5)($k0)
    sd      $a2, SAVE_GPR(6)($k0)
    sd      $a3, SAVE_GPR(7)($k0)
    sd      $t0, SAVE_GPR(8)($k0)
    sd      $t1, SAVE_GPR(9)($k0)
    sd      $t2, SAVE_GPR(10)($k0)
    sd      $t3, SAVE_GPR(11)($k0)
    sd      $t4, SAVE_GPR(12)($k0)
    sd      $t5, SAVE_GPR(13)($k0)
    sd      $t6, SAVE_GPR(14)($k0)
    sd      $t7, SAVE_GPR(15)($k0)
    sd      $s0, SAVE_GPR(16)($k0)
    sd      $s1, SAVE_GPR(17)($k0)
    sd      $s2, SAVE_GPR(18)($k0)
    sd      $s3, SAVE_GPR(19)($k0)
    sd      $s4, SAVE_GPR(20)($k0)
    sd      $s5, SAVE_GPR(21)($k0)
    sd      $s6, SAVE_GPR(22)($k0)
    sd      $s7, SAVE_GPR(23)($k0)
    sd      $t8, SAVE_GPR(24)($k0)
    sd      $t9, SAVE_GPR(25)($k0)
    sd      $k1, SAVE_GPR(27)($k0)
    sd      $gp, SAVE_GPR(28)($k0)
    sd      $sp, SAVE_GPR(29)($k0)
    sd      $fp, SAVE_GPR(30)($k0)
    mfc0    $t0, C0_ERROR_EPC
    sd      $t0, SAVE_GPR(26)($k0)
    mflo    $t0
    sd      $t0, SAVE_LO($k0)
    mfhi    $t0
    sd      $t0, SAVE_HI($k0)
    mfc0    $t0, C0_INX
    nop
    sd      $t0, SAVE_C0(0)($k0)
    mfc0    $t0, C0_RAND
    nop
    sd      $t0, SAVE_C0(1)($k0)
    mfc0    $t0, C0_ENTRYLO0
    nop
    sd      $t0, SAVE_C0(2)($k0)
    mfc0    $t0, C0_ENTRYLO1
    nop
    sd      $t0, SAVE_C0(3)($k0)
    mfc0    $t0, C0_CONTEXT
    nop
    sd      $t0, SAVE_C0(4)($k0)
    mfc0    $t0, C0_PAGEMASK
    nop
    sd      $t0, SAVE_C0(5)($k0)
    mfc0    $t0, C0_WIRED
    nop
    sd      $t0, SAVE_C0(6)($k0)
    mfc0    $t0, $7
    nop
    sd      $t0, SAVE_C0(7)($k0)
    mfc0    $t0, C0_BADVADDR
    nop
    sd      $t0, SAVE_C0(8)($k0)
    mfc0    $t0, C0_COUNT
    nop
    sd      $t0, SAVE_C0(9)($k0)
    mfc0    $t0, C0_ENTRYHI
    nop
    sd      $t0, SAVE_C0(10)($k0)
    mfc0    $t0, C0_COMPARE
    nop
    sd      $t0, SAVE_C0(11)($k0)
    mfc0    $t0, C0_SR
    nop
    sd      $t0, SAVE_C0(12)($k0)
    mfc0    $t0, C0_CAUSE
    nop
    sd      $t0, SAVE_C0(13)($k0)
    mfc0    $t0, C0_EPC
    nop
    sd      $t0, SAVE_C0(14)($k0)
    mfc0    $t0, C0_PRID
    nop
    sd      $t0, SAVE_C0(15)($k0)
    mfc0    $t0, C0_CONFIG
    nop
    sd      $t0, SAVE_C0(16)($k0)
    mfc0    $t0, C0_LLADDR
    nop
    sd      $t0, SAVE_C0(17)($k0)
    mfc0    $t0, C0_WATCHLO
    nop
    sd      $t0, SAVE_C0(18)($k0)
    mfc0    $t0, C0_WATCHHI
    nop
    sd      $t0, SAVE_C0(19)($k0)
    mfc0    $t0, C0_XCONTEXT
    nop
    sd      $t0, SAVE_C0(20)($k0)
    mfc0    $t0, $21
    nop
    sd      $t0, SAVE_C0(21)($k0)
    mfc0    $t0, $22
    nop
    sd      $t0, SAVE_C0(22)($k0)
    mfc0    $t0, $23
    nop
    sd      $t0, SAVE_C0(23)($k0)
    mfc0    $t0, $24
    nop
    sd      $t0, SAVE_C0(24)($k0)
    mfc0    $t0, $25
    nop
    sd      $t0, SAVE_C0(25)($k0)
    mfc0    $t0, C0_ECC
    nop
    sd      $t0, SAVE_C0(26)($k0)
    mfc0    $t0, C0_CACHE_ERR
    nop
    sd      $t0, SAVE_C0(27)($k0)
    mfc0    $t0, C0_TAGLO
    nop
    sd      $t0, SAVE_C0(28)($k0)
    mfc0    $t0, C0_TAGHI
    nop
    sd      $t0, SAVE_C0(29)($k0)
    mfc0    $t0, C0_ERROR_EPC
    nop
    sd      $t0, SAVE_C0(30)($k0)
    mfc0    $t0, $31
    nop
    sd      $t0, SAVE_C0(31)($k0)
    ld      $t0, SAVE_C0(12)($k0)
    lui     $t1, (SR_CU1 >> 16)
    and     $t1, $t1, $t0
    beqz    $t1, .Lsave_resume_pc
     nop
    cfc1    $t0, $0
    nop
    sw      $t0, SAVE_FCR0($k0)
    cfc1    $t0, $31
    nop
    sw      $t0, SAVE_FCR31($k0)
    sdc1    $f0, SAVE_FPR(0)($k0)
    sdc1    $f2, SAVE_FPR(2)($k0)
    sdc1    $f4, SAVE_FPR(4)($k0)
    sdc1    $f6, SAVE_FPR(6)($k0)
    sdc1    $f8, SAVE_FPR(8)($k0)
    sdc1    $f10, SAVE_FPR(10)($k0)
    sdc1    $f12, SAVE_FPR(12)($k0)
    sdc1    $f14, SAVE_FPR(14)($k0)
    sdc1    $f16, SAVE_FPR(16)($k0)
    sdc1    $f18, SAVE_FPR(18)($k0)
    sdc1    $f20, SAVE_FPR(20)($k0)
    sdc1    $f22, SAVE_FPR(22)($k0)
    sdc1    $f24, SAVE_FPR(24)($k0)
    sdc1    $f26, SAVE_FPR(26)($k0)
    sdc1    $f28, SAVE_FPR(28)($k0)
    sdc1    $f30, SAVE_FPR(30)($k0)
    lui     $t1, (SR_FR >> 16)
    and     $t1, $t1, $t0
    beqz    $t1, .Lsave_resume_pc
     nop
    sdc1    $f1, SAVE_FPR(1)($k0)
    sdc1    $f3, SAVE_FPR(3)($k0)
    sdc1    $f5, SAVE_FPR(5)($k0)
    sdc1    $f7, SAVE_FPR(7)($k0)
    sdc1    $f9, SAVE_FPR(9)($k0)
    sdc1    $f11, SAVE_FPR(11)($k0)
    sdc1    $f13, SAVE_FPR(13)($k0)
    sdc1    $f15, SAVE_FPR(15)($k0)
    sdc1    $f17, SAVE_FPR(17)($k0)
    sdc1    $f19, SAVE_FPR(19)($k0)
    sdc1    $f21, SAVE_FPR(21)($k0)
    sdc1    $f23, SAVE_FPR(23)($k0)
    sdc1    $f25, SAVE_FPR(25)($k0)
    sdc1    $f27, SAVE_FPR(27)($k0)
    sdc1    $f29, SAVE_FPR(29)($k0)
    sdc1    $f31, SAVE_FPR(31)($k0)
.Lsave_resume_pc:
    ld      $t0, SAVE_C0(12)($k0)
    nop
    andi    $t0, $t0, SR_ERL
    bnez    $t0, .Lresume_at_error_epc
     nop
    ld      $t0, SAVE_C0(14)($k0)
    j       .Lstore_resume_pc
     nop
.Lresume_at_error_epc:
    ld      $t0, SAVE_C0(30)($k0)
    nop
.Lstore_resume_pc:
    sd      $t0, SAVE_PC($k0)
    jr      $ra
     nop
endlabel sn_save_registers

/*
 * src/code_8010C920.c still calls three of these by their address names;
 * renaming them there is a C change, left for its own commit.
 */
.globl func_8010D8D0
.set func_8010D8D0, sn_install_vectors
.globl func_8010D9B4
.set func_8010D9B4, sn_get_sr
.globl func_8010D9C0
.set func_8010D9C0, sn_set_sr
