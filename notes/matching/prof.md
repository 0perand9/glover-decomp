# prof.c: matching notes

Moved out of `src/game/prof.c` in refactor step 2 (2026-12-10).

## The object

vram 0x801802E0..0x80180A7C, all five functions. The lower seam is FILL
("    729 " at 0x801802D8) and the upper one is the "_fin" object record at
0x80180A7C; between them (derivation in glover.yaml): exactly one
"$Revision:" pair, run 33, lies between sched.c's run 32 and debug.c's run 34,
and it has no literals behind it, as an object with no strings, floats or
switch tables has; the two tables are referenced by these five functions and
by nothing else in the ROM; and all five are -O2.

The `#ident` pair is the head and the whole of the object's .rodata run, rcsid
run 33, ROM 0x99A0..0x99D0: cc1 puts the two lines at the head of .rdata,
unlabelled and unaligned, 0x24 bytes, the ROM's (src/game/input.c's notes have
the measurement, notes/STITCH_FREE.md the recipe). Nothing follows them but
the pad to the next 16 bytes.

## .bss

vram [0x80296C60, 0x802978E0): `gProfLast[10]` then `gProfCur[10]`, ten
0xA0-byte timers each, flush (notes/DATA_HIGH_EXTENTS.md). Used by this file
alone; `static` since refactor step 2. Measured byte-identical: both stay on
their addresses (0x640 bytes each; the first is 32-aligned and the second
follows directly, so the static rule's 4-byte alignment changes nothing).

`gProfDisplay`, this object's whole .data (one u8 at 0x801EFCA0), is still
defined in src/sn/linker_debris.s as an .objdata piece. Defining it here
also needs linker_scripts/rom.ld to place the debris piece 0x801EFCA1 after
prof.c's .data instead of in front of it (prof.c's .data starts on its
ALIGN(16) at 0x801EFCA0). Measured in the follow-up round of 2026-12-10:
with that rom.ld change, ROM, layout-check and symbols identical, prof.c.o's
.data 0 -> 1 byte. Staged as notes/patches/prof_gProfDisplay.patch
(rom.ld was not this round's to commit).

## profNewFrame

The copy is the first arm of the if: the ROM branches (bnel, 0x80180398) to
`busy = 1` and falls through into the copy.

## profStart

The sample index is an int copy of the u8 count: the ROM compares it signed
(slti, 0x801804CC) and never masks it.

## profStop

`max` is a variable because profDraw needs it to be one (below); here it is
set and read in one block, so cse folds 0xFFFFFFFF - x into the ROM's `nor`
(0x801805D8). A literal in its place does not give that: fold reassociates
(0xFFFFFFFF - start) + end into (end - 1) - start (66/68).

## profDraw: what the ROM fixes about the locals

- `max` is initialised where it is declared. 0x80180654 loads -1 into $s3 in
  the entry block, ahead of the test of gProfDisplay, and the wrap arm at
  0x80180948 subtracts from that register; a literal there folds away (as in
  profStop) and no pass moves a load up across the test. The fill colour at
  0x801807B8 is the literal and shares the register by cse.
- `x`, `y` and `y2` are variables assigned after the scale lines, which are
  written with literals: 100, 30 and 35 are loaded into $fp, $s2 and $s1
  behind the scale lines' constants (0x801806AC..B4) and read as registers
  inside the loops (0x8018098C, 0x80180848, 0x80180858), where a literal would
  be an immediate; with x and y assigned ahead of the scale lines and used in
  them the loads come first (255/270).
- `y2` is a variable of its own stepped beside `y` (0x801809B8/BC), not
  `y + 5`: that spelling is three instructions short, with the sum recomputed
  ahead of every inner loop.
- The offset is one expression: written as an if/else into a temporary that
  is then divided it is 237/270 by LCS where the ?: is 265 (both measured
  with x and y still ahead of the scale lines).
