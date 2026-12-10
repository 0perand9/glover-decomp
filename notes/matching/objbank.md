# src/game/objbank.c: matching notes

Moved out of the source in refactor step 2 (2026-12-10), verbatim.

## The object

RUN 25'S OBJECT, WHOLE: vram [0x80150110, 0x80155B84), 15 functions.

This file replaces src/code_8014FE88.c, whose declared head 0x8014FE88 is
8 mod 16 and was one of the two UNALIGNED object starts
notes/TU_MAP.md condemns. Object starts in this ROM are 16-byte aligned
without exception -- 16 for 16 across every record-confirmed seam -- so
0x8014FE88 could not have been one. texAnimatePalettes has moved into
src/game/texbank.c, which is run 24's object and carries the full
derivation; the summary is that the rcsid partition puts the 24/25 seam in
(0x8014FE4C, 0x80150A64], 0x80150110 is the only 16-aligned function start
in that window, and gPalAnimTex/gPalAnimTexCount are referenced by
texBanksInit/F510/FE88 and by nothing at or above 0x80150110, so the
three of them are one object.

THE UPPER SEAM is record-proved and unchanged: the 12 bytes
"14000000 03000000 0A000000" at 0x80155B84 pad this object up to
0x80155B90, where run 26's object (src/game/collide.c) begins.

OPT LEVEL: -O0, measured for this object: `addu $fp,$sp,$zero`
(0x03A0F021) occurs 15 times in [0x80150110, 0x80155B90), once at the
head of each of the fifteen functions, and not once in
[0x80155B90, 0x8015C350) above it. That contrast is what proves the upper
seam; it says nothing about the lower one, because run 24's object is -O0
as well.

BY FILL CLASS THIS SEAM IS ONLY A BET, and check_boundaries.py says so: it
reports SLOT, because texAnimatePalettes ends flush on the 16-byte line and the
lone zero word at 0x8015010C is its jr $ra's delay slot, not padding. No
fill was emitted here at all. Expect that row to keep reading SLOT; the
partition, the alignment rule and the closure argument are what make the
boundary a proof.

RODATA: the declared subsegment (ROM 0x7908..0x7D60) is renamed with this
file. It remains a partial claim on run 25 -- the run's literals begin at
0x78B4, not 0x7908 -- and is left that way deliberately.

## .data and .bss

THIS OBJECT'S INITIALISED GLOBAL: its .data, the one word at 0x801ED670
(glover.yaml; notes/DATA_HIGH_EXTENTS.md). The counter mdlRelocate
numbers the copies it names with (sprintf of "OFTC%d");
src/game/game.c resets it. include/objbank.h declares it.

THIS OBJECT'S UNINITIALISED GLOBAL (the part shown): the five object
banks, vram [0x8028F828, 0x8028F878) (notes/DATA_HIGH_EXTENTS.md). The
object's block starts on the 16-byte line at 0x8028F820; what fills the
eight bytes in front of the table nothing references, and they are not
defined. include/objbank.h declares the table.

## memcpy

Declared here rather than from <string.h>, and deliberately without
const/size_t: at -O2 this cc1 expands a standard-prototype memcpy()/
strlen() inline (lwl/lwr + swl/swr for a constant size), and the ROM
calls libc/string.c's out-of-line copy at 0x801D211C instead. A
prototype that conflicts with the builtin is what keeps the call.

## Rodata run 25

The head of this object's .rodata run (run 25): the unreferenced
"$Revision:" pair every source file in this ROM emits, as the two `#ident`
lines it came from (see src/game/menu.c). They have to stay ahead of
everything in this file that emits rodata.

## Refactor step 2

`static` (each used only here; objcheck sections and functions unchanged,
symcheck 0 moved): objReloc, dlRelocate, mdlRelocate, meshRadius,
objFindNode. func_80153588 is named meshDrawColour2 (notes/names/render.tsv).
