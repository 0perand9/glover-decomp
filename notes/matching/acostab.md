# acostab.c: matching notes

Moved out of `src/game/acostab.c` in refactor step 2 (2026-12-10).

A TEXT-LESS OBJECT: the arc-cosine table, the first thing in the game's
.data (vram 0x801D41D0..0x801DDE12, ROM 0xD51D0..0xDEE12). It has no
code, no .rodata and no .bss. notes/LOW_DATA_TABLES.md has the evidence.

20001 entries: entry i is acos(i / 10000 - 1) * 20000, truncated, to
within one unit -- 0xF56F (pi * 20000) at the head, 0x7AB7 (pi/2 * 20000)
at the middle, entry 10000 (0x801D8FF0) -- except the last, which is 6
where the formula gives 0. maths.c's acos reads it
(acosTable and the functions that call it); nothing else does.

Why it is an object of its own and not maths.c's: that object's
own .data is far above (0x801ED3E0..), in its place in the link order,
while this lies at the very bottom of .data, behind "V?$b" debris at
0x801D41CC and ahead of a second table that starts on the next 16-byte
boundary; the fourteen zero bytes behind the last entry are that
boundary's padding. It emits no "$Revision:" pair (run 1 is the memory
map's, src/game/memmap.c), so it did not include the game's common
header: a generated table, as the likely reading. Named after its .data
address, as src/game/messages.c is.
