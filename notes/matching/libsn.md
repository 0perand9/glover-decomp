# libsn.c: matching notes

Moved out of `src/sn/libsn.c` in refactor step 2 (2026-12-10).

## The object

SN Systems' PC file-server client: vram [0x8010C920, 0x8010D860), 3904 bytes,
24 functions, -O2. The compiled half of what used to be asm/main.s; the
hand-written half is src/sn/exception.s.

This was carried as "SN's host-comms and exception code, assembly in the
original". That holds only for [0x8010D860, 0x8010E0D0). Counted over whole
words (notes/FUNCTION_REGIONS.md has the script):

                                 [0x8010C920,   [0x8010D860,
                                  0x8010D860)    0x8010E0D0)
      mfc0/mtc0/eret                   0             51
      cache                            0              2
      ld/sd                            0            121
      $k0/$k1 as an operand            0            153
      addiu $sp,$sp,-N prologue       20              0
      addu rd,rs,$zero (cc1 move)    164              0

and every function has cc1's shape: $s registers saved in the prologue
interleaved with argument copies, the first call's delay slot filled by a
save, returns through `jr $ra`. 0x8010D860 is 16-aligned and is where the
language changes, so it is the upper seam. Nothing inside the range is fill
and every function end is flush, so whether this is one object or several
cannot be told; it is carved as one.

The object's .rodata is snCommandLoop's switch table, jtbl_80100040, the first
nine words of .rodata (ROM 0x1040..0x1064, its subsegment in glover.yaml); it
has no "$Revision:" pair. It has no .data or .bss of its own: gSnDelayCount ..
D_801F59B2 and D_801F5808, which it uses, are at the head of .bss, below
everything any game object defines, and are not claimed here.

## Why nothing here is static (refactor step 2)

Nineteen of the 24 functions are called from this file alone. They stay
global: this is SN's library, and since one object or several cannot be told
(above), a `static` would claim a module structure the ROM does not show. The
seven PC* functions are SN's public file-server API whether the game calls
them or not; libsn.h declares only the three the game calls.

## Names of the constants

The mailbox and buffer addresses (SN_HOST_*, SN_DBG_*, SN_FILE_*) and the
PC_CMD_* command words are named from their use in this file: snHostCommand
writes ARG0..ARG2 and then CMD and waits for CMD to read zero, then reads
ANSWER; snCommandLoop polls DBG_CMD and acknowledges at DBG_ACK; snMemTransfer
reads DBG_ADDR/DBG_LEN and moves the data through DBG_BUF; PCopen/PCcreat put
the name and PCread/PCwrite the data at FILE_BUF, at most 0x8000 bytes a call.
The memory map's flags are in include/memmap.h; a transfer's mode is
MEMMAP_READ (the host reads target memory: 0x18) or MEMMAP_WRITE (0x17).

## snPiFill

The fill word is built after the `n >= 4` test and held in $s2. Built inside a
plain while, loop.c hoists only part of it (6/53).

## snMemTransfer

`end - addr + 1` is 103/108: fold reassociates it into an add of 1 after the
subtract, where the ROM subtracts addr - 1. Hence `end + 1 - addr`.

## snCommandLoop

0x10 is acknowledged and does nothing: the ROM's switch table is nine words
based at 0x10 (jtbl_80100040, owned here), and its first entry is the end of
the switch, where a `break` goes; with no 0x10 label cc1 builds eight words
based at 0x11.

## snHostCommand

`break 1` at 0x8010D420: a debugger trap, which C has no spelling for. The
original had inline assembly here too. Admitted by the owner ruling of
2026-12-09 (HANDOFF.md, "Inline assembly for an instruction C cannot
express").

## PCread / PCwrite

A zero-length reply returns without restoring the interrupt state: the ROM
branches straight to the epilogue at 0x8010D6F8, past the call at 0x8010D6F0.
PCwrite does the same at 0x8010D7A0.
