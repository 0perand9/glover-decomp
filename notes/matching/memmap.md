# memmap.c: matching notes

Moved out of `src/game/memmap.c` in refactor step 2 (2026-12-10). The file
itself is `lib/libsn/src/memmap.c` since feat/libsplit's follow-up (owner,
2026-12-10): SN's host memory map, a member of libsn.a, with its header
private to libsn (`lib/libsn/src/memmap.h`, which declares the MemRegion
typedef the game's types.h used to). It stays where rom.ld places it; the
run-1 inference below moved with it, and makes the pair SN's library's on
either reading. The flag
names (MEMMAP_READ, MEMMAP_WRITE, MEMMAP_PI = 4, MEMMAP_WORD = 8) are read
off snMemTransfer in src/sn/libsn.c: 4 copies through snPiCopy, 8 writes
through snPiReadBlockPoke.

A TEXT-LESS OBJECT: the host-access memory map, vram 0x801E5840..
0x801E5888 (ROM 0xE6840..0xE6888) of .data, and rcsid run 1 (ROM
0x1070..0x1094) of .rodata. It has no code and no .bss.
notes/LOW_DATA_TABLES.md has the evidence.

THE .data is certain: nine regions, each the last address it covers and
the access allowed there, ended by the one that covers everything; only
src/sn/libsn.c's snMemTransfer reads it. It starts on a 16-byte
boundary behind the arc-tangent table's padding and ends eight zero bytes
short of menu.c's .data on the next one. Named after its .data
address.

  0x00000000..0x7FFFFFFF  none
  0x80000000..0x803FFFFF  read/write    RDRAM, cached
  0x80400000..0x9FFFFFFF  none
  0xA0000000..0xA03FFFFF  read/write    RDRAM, uncached
  0xA0400000..0xA3FFFFFF  none
  0xA4000000..0xA4001FFF  read/write, 8 the RSP's DMEM/IMEM
  0xA4002000..0xAFFFFFFF  none
  0xB0000000..0xB1FDFFFF  read/write, 4 the cartridge
  0xB1FE0000..0xFFFFFFFF  none

THE "$Revision:" PAIR IS AN INFERENCE, the one this file rests on. Run 1
lies in .rodata between src/sn/libsn.c's switch table and
src/game/menu.c's run 2, so its object is linked between those two.
libsn.c cannot have emitted it (cc1 writes #ident ahead of a jump
table, and that object's table is the first word of .rodata), and the only
other object there is SN's hand-written asm/main.s. This one, whose .data
is in that place in link order, is the object with the pair; if the map
was in fact main.s's, run 1 has no owner.
