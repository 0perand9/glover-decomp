/*
 * memmap.c: the host-access memory map, which SN's debugger client
 * (libsn.c, snMemTransfer) checks a host memory request against: a member
 * of libsn.a with it (owner, 2026-12-10; it was src/game/memmap.c). A
 * text-less object: this table and run 1's $Revision pair (an inference:
 * notes/matching/memmap.md).
 *
 * Nine regions, each the last address it covers and the access allowed
 * there, ended by the one that covers everything:
 *
 *   0x00000000..0x7FFFFFFF  none
 *   0x80000000..0x803FFFFF  read/write          RDRAM, cached
 *   0x80400000..0x9FFFFFFF  none
 *   0xA0000000..0xA03FFFFF  read/write          RDRAM, uncached
 *   0xA0400000..0xA3FFFFFF  none
 *   0xA4000000..0xA4001FFF  read/write, words   the RSP's DMEM/IMEM
 *   0xA4002000..0xAFFFFFFF  none
 *   0xB0000000..0xB1FDFFFF  read/write, PI      the cartridge
 *   0xB1FE0000..0xFFFFFFFF  none
 */
#include "common.h"
#include "memmap.h"

/* Run 1's pair, by inference (owner ruling of 2026-12-09, third set): run 1
 * lies in .rodata between libsn.c's jump table and menu.c's run 2; libsn.c
 * cannot have emitted it (cc1 writes #ident ahead of a jump table), and the
 * only other candidate is SN's hand-written code. The ruling placed it here
 * while this file was the game's; it moved with the file into libsn.a, so
 * on either reading the pair is SN's library's. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

MemRegion gSnMemMap[9] = {
    { 0x7FFFFFFF, 0 },
    { 0x803FFFFF, MEMMAP_READ | MEMMAP_WRITE },
    { 0x9FFFFFFF, 0 },
    { 0xA03FFFFF, MEMMAP_READ | MEMMAP_WRITE },
    { 0xA3FFFFFF, 0 },
    { 0xA4001FFF, MEMMAP_READ | MEMMAP_WRITE | MEMMAP_WORD },
    { 0xAFFFFFFF, 0 },
    { 0xB1FDFFFF, MEMMAP_READ | MEMMAP_WRITE | MEMMAP_PI },
    { 0xFFFFFFFF, 0 },
};
