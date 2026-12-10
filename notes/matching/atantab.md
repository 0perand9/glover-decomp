# atantab.c: matching notes

Moved out of `src/game/atantab.c` in refactor step 2 (2026-12-10).

A TEXT-LESS OBJECT: the arc-tangent table, vram 0x801DDE20..0x801E5838
(ROM 0xDEE20..0xE6838). It has no code, no .rodata and no .bss.
notes/LOW_DATA_TABLES.md has the evidence.

A header of two halfwords, then the table: [0] is the number of entries
(15626, exactly the halfwords that follow), [1] the scale a ratio is
multiplied by to index it (125), and entry i is atan(i / 125) * 40000,
truncated (every entry, checked).
maths.c's atanTableInit reads the two header words, and
atanTable (atan) indexes the body at +4 and divides by 40000.0f;
nothing else reads it.

Its own object for the reasons notes/matching/acostab.md gives: it starts on a
16-byte boundary behind that table's padding, and the eight zero bytes
behind its last entry pad to the next object, the memory map at
0x801E5840. No "$Revision:" pair.
