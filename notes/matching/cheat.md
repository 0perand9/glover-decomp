# cheat.c: how it was matched

The measurements and history that used to stand in src/game/cheat.c's
comments, moved here in refactor step 2 (2026-12-10). The source keeps a
one-line pointer where a construct needs one.

## The object (was the file header)

vram 0x801BB710-0x801BC710, 7 functions, 4096 bytes, `-O2`.

Object 14 of the fourteen carved out of the main1f blob, which was the
single largest uncarved region in the ROM (235 KB, 23% of the code budget).
The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:

RODATA. This object owns rcsid run 50, ROM 0xCF40..0xD064
(vram 0x8010BF40..0x8010C064). notes/TU_MAP.md's stamp oracle says a
file's literals begin at its "$Revision:" pair + 0x24, and 0x8010BF64 is
referenced by cheatThrow -- the first rodata-referencing function of this
text range. Reference closure over the fourteen runs is exact in BOTH
directions: across all 437 labels in main1f not one function references two
runs, and the runs' function ranges are strictly monotonic and
non-overlapping.

LOWER SEAM 0x801BB710. FILL -- 12 bytes at 0x801BB704.

UPPER SEAM 0x801BC710. PAD -- one zero word at 0x801BC70C, and above it RSP
microcode rather than CPU code (COP2 0x4Axxxxxx opcodes, the RSP's own
branch encodings, and "functions" that never execute a jr $ra). So this is
the last game object in main1f; 0x801BC710-0x801C4030 is carved as the asm
subsegment main1f2 and is not decompilation work.

WHY FOURTEEN. Fourteen rcsid runs sit between light.c's (run 36) and the
first library rodata, and there are exactly fourteen object starts in
0x8018A9D0-0x801BC710 -- twelve fill-proved, two forced by the runs. Nothing
is left over on either side. A fifteenth game object hiding in here would
have to emit no stamp, and no stampless game object has ever been
demonstrated in this ROM.

-O2, verified for the whole subsegment and not inferred from a neighbour:
there is not one "addu $fp, $sp, $zero" anywhere in main1f, so no function
builds an -O0 frame pointer; the 77 $fp mentions are ordinary callee-saved
uses.

The .rodata half is owned (glover.yaml, `[0xCF40, .rodata, cheat.c]`), cut
at the pair and ending at 0x8010C064, the end of cheatAllowed's jump table
jtbl_8010C018 -- the last literal anything here references. The twelve bytes
above it stay in main_rdata2c2f with the library data.

## The data

THIS OBJECT'S INITIALISED GLOBALS: its .data, vram [0x801F2190, 0x801F263C),
0x4AC bytes, DEFINED in the ROM's order (glover.yaml carves the range out of
the old main_data_r18c; the extent's evidence is in
notes/DATA_HIGH_EXTENTS.md, the rules in notes/STITCH_FREE.md). cc1 writes an
initialised global into .data where its definition stands, so the order of
the lines IS the layout. A variable holding zero is there, and not in .bss,
because the source gave it an explicit `= 0`.

gCheatNotes: unkAE (now `pan`) goes to sfxPlay as a u8, which is why the ROM
reads only its low byte (lbu at +3).

gCheats: 26 records, 0x801F21BC + 26 * 0x2C is 0x801F2634, where the next
word begins. cheatThrow is what shows the third member: it tests the word at
+0x28 against 0 and 1 (lw at 0x801BBA0C, 0x801BC140) and hands the record's
address to sprintf's %s (0x801BC1A4). This file used to declare the same
bytes a second time as `Row44 D_801F21DC[]`, an array of its own starting at
the sequence of record 0; cheatMatch compiles to the same bytes off the
member.

D_801F2634: four bytes nothing in the ROM references, 00 0A 00 8E; read as
halfwords they are 10 and 142, which says nothing certain. Defined as bytes
because sCheatTextHold's address depends on them; the type is not known.

sCheatTextHold: the word behind it, 0x00004810 at 0x801F263C, is not claimed:
it sits in front of the microcode's data at the 16-byte boundary 0x801F2640
and reads as the linker's unzeroed fill (0x801F218C, in front of this block,
holds 0x00004010).

THE .bss, vram [0x802AAFF0, 0x802AB009), in first-declaration order (the
Makefile's COMM_IN_ORDER keeps it). gCheatCodeGlyphs is the entered code as
glyphs (0xAA..0xAD the four C-button arrows) with its terminator at [8]
(cheatCodeDraw writes [0..8]), and sCheatCodeShown the copy cheatNameScroll
scrolls: memcpy'd eight bytes from gCheatCodeGlyphs and drawn as a string, so
its [8] is the zero the array never has written into it. THE SIZES ARE
MINIMA. 9 for gCheatCodeGlyphs is what the code writes and any of 9..12 puts
sCheatNoteFrames where it is. Nothing past sCheatCodeShown[8] is referenced
up to the audio objects' .bss at 0x802AB010, so the ROM says only that the
buffer is 9 to 16 bytes; the rest stays in the filler.

Refactor step 2 made sCheatNoteFrames and sCheatCodeShown static (no other
object uses them). Measured: their addresses do not move. sCheatNoteFrames
is an s32 (4 under either rule); sCheatCodeShown, 9 bytes, would be on 8 as
a global and is on 1 as a static (notes/BSS_ALIGNMENT.md), and it starts at
0x802AB000, which is 8-aligned, directly behind sCheatNoteFrames' end.

## cheatButtonDigit: the fourth button test (owner ruling 2026-12-01)

The [13] test is dead as compiled: both outcomes return 0, so jump.c drops
its branch and its load (the ROM never reads +0x43 here, though
cheatEnterUpdate does). It is the fourth arm of the four-button mapping.
What the ROM shows is that `return 0` is reached from two places: its tail
is `bnez / li $v0,1` then `move $v0,$zero` (0x801BB924..0x801BB92C).
Without the fourth test jump.c folds the third into a store-flag sltu
(23 insns, 18/25).

## cheatThrow

`on` is a u8 at function scope: the ROM keeps it in $s4 and masks it at
every test (`andi $v0,$s4,0xFF`), which is a QImode variable set on more
than one path. The two trail loops count up; loop.c turns them into the
ROM's walk down from 0x2AC (`bgez`), and written as a count down from 3 the
counter survives beside the pointer.

## cheatEnterUpdate returns u8; cheatThrow and it are in cheat.h (follow-up round, 2026-12-10)

pauseMenuUpdate (game.c) tests `cheatEnterUpdate() != 0` with an `andi 0xFF`
on the result: the caller sees a u8 return (with an s32 prototype game.c is
4 bytes short, 17 functions move). The definition was `s32`; as `u8` cheat.c
is byte-identical (it returns only the constants 0 and 1), so the definition
now says u8 and cheat.h declares both entry points. title.c's
`cheatThrow(s32, s32)` declaration went: its one call passes constants, and
the u8 prototype leaves title.c identical.
