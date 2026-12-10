# src/game/texbank.c: matching notes

Moved out of the source in refactor step 2 (2026-12-10).

## The object and its boundaries

RUN 24'S OBJECT, WHOLE: vram [0x8014F400, 0x80150110), 4 functions --
texBanksInit, texBankLoad, texFind, texAnimatePalettes.

This file absorbs the whole of the old src/code_8014F510.c and
texAnimatePalettes from the old src/code_8014FE88.c. THREE translation units
had been carved over what the oracles say are TWO objects, and the upper
of the two bad seams -- 0x8014FE88, 8 mod 16 -- was one of the two
UNALIGNED object starts notes/TU_MAP.md condemns.

THE HEAD, 0x8014F400, is record-proved: the 12-byte SN object record
"00000301 04000000 01000000" at 0x8014F3F4 pads screen.c up to it
(carved as main2b). Run 23 is screen.c's, so with runs strictly
monotonic there is no room for an object between it and run 24.

THE TAIL, 0x80150110, rests on three things:

1. THE RCSID PARTITION, taken first and parsed from the ROM rather than
   from asm/*.s. Every %hi/%lo pair in .text 0x8014F400-0x8015C350 maps
   back to exactly one rcsid run -- run 24 (referencing instructions
   0x8014F550..0x8014FE4C), run 25 (0x80150A64..0x80155B14), run 26
   (0x80155C3C..0x8015BA60). No function references two runs and the
   ranges are strictly monotonic and non-overlapping, which fixes the
   object count over this text at three. The 24/25 seam therefore lies in
   (0x8014FE4C, 0x80150A64].

2. 16-ALIGNMENT. That window contains exactly four function starts --
   0x8014FE88 (8 mod 16), 0x80150110 (0), 0x80150168 (8), 0x8015092C
   (12) -- and object starts in this ROM are 16-byte aligned without
   exception, 16 for 16 across every record-confirmed seam. So
   0x80150110 is the only candidate the window admits, and the three
   alternatives are excluded rather than merely outscored.

3. REFERENCE CLOSURE, which is what makes texAnimatePalettes this object's
   function rather than the next object's first. gPalAnimTex and
   gPalAnimTexCount are referenced by texBanksInit, texBankLoad and
   texAnimatePalettes and by NOTHING at or above 0x80150110; putting the seam
   at 0x8014FE88 splits a two-global cluster that only these three
   functions touch. Evaluated over every global referenced in
   [0x8014F400, 0x80155B90), the straddle count is 5 at 0x8014FE88 and
   3 at 0x80150110, and the three that remain are cross-file plumbing
   that straddles every candidate in the window: gDebugBuf (the shared
   error-message buffer TU_MAP already identifies as a genuine cross-file
   global), D_802846F8, and D_B02607C0, which is a cart-domain hardware
   address and not an object-owned global at all. 0x80150110 is the
   closure minimum.

WHY 0x8014F510 WAS ALSO SPURIOUS: run 24's literals are referenced only
from texBankLoad and texFind (instructions 0x8014F550..0x8014FE4C),
so texBanksInit -- which references no rodata at all -- can only belong
to run 24's object, and gPalAnimTex/gPalAnimTexCount tie it to texBankLoad
directly. The two seams came from tools/split_tu.py partitioning on
rodata blocks, which is not the same partition as the rcsid runs.

OPT LEVEL: -O0, measured for this object. All four functions begin
`addu $fp,$sp,$zero` (0x03A0F021, SN cc1's -O0 frame setup) at
0x8014F408, 0x8014F51C, 0x8014FD04 and 0x8014FE90 and spill their
arguments to the frame pointer. Note this does NOT discriminate the
24/25 seam: run 25's object is -O0 too, 15 frames for 15 functions. The
opt-level oracle is silent here and the three mechanisms above are what
settle it. (It is decisive one seam higher up, at 0x80155B90.)

RODATA: run 24 is ROM 0x7600..0x7890; the declared subsegment
`[0x7818, .rodata, code_8014F510]` is the part of it the jump table and
the texture-error string need and is renamed with this file. It remains a
partial claim -- run 24's literals begin at 0x7624, not 0x7818 -- and is
left that way because widening it buys no byte and no unblocked function.

## .bss

THIS OBJECT'S UNINITIALISED GLOBALS: its .bss, vram [0x8028F780,
0x8028F818), in the order include/texbank.h declares them (address
order; COMM_IN_ORDER keeps it). The table of five at 0x8028F7D8 is 0x3C
bytes and goes on 8 under either alignment rule, so it would sit at
0x8028F7D0, directly behind the twenty words, if nothing lay between:
something nothing references does. Defined as four unknown bytes, the
smaller claim (the ladder pads the next variable to 8 either way); the
type is not known. notes/DATA_HIGH_EXTENTS.md has the extent.

So `u8 D_8028F7D0[4]` is defined as four unknown bytes, the smaller claim.

## Per function

- **texFind**: the bytes after the NUL of the "Whoops, texture '%X' not
  found!" string are this file's rodata tail: the ROM has them immediately
  after the string with no padding, so they must belong to the same object.
  printf stops at the NUL.
- **The `#ident` pair** heads run 24 and has to stay ahead of everything in
  this file that emits rodata (src/game/menu.c says why).

## include/texbank.h: Texture, where its members were found

| offset | member | evidence |
|---|---|---|
| 0x00 | id | texFind compares it with the key asked for |
| 0x0C | width | `lhu` at 0x8014A5DC (screenSprBuild), 0x8011CA74; playerThoughtBubble halves it to centre a sprite |
| 0x0E | height | `lhu` at 0x8014A630, 0x8011CA78 |
| 0x10 | masks, maskt | unsigned: texLoad (objbank.c) zero-extends both into its G_SETTILE words (`andi 0xffff`) |
| 0x14 | size | texFind steps to the next record by it |
| 0x18 | fmt | signed: backdropDraw passes it to a callee with no prototype, so the member's own sign picks `lh` (0x8014B4E0); `lh` at 0x801214D4 |
| 0x1A | siz | `lh` at 0x8014B4EC, 0x801214C8 |
| 0x1C | pixels | `lw` at 0x8014A8E4. `void *` in game.c, which hands it on |
| 0x20 | palette | `lw` at 0x8014B504, 0x801AEB90 |

The extent (0x24) is the last member shown. Before notes/names/render.tsv
four of the seven files that had a view shared one name (Img in two, PropSrc
in one).

TexPalAnim (was Obj_8014FE88) is texAnimatePalettes' view of the same record:
one definition for texbank.c and objbank.c. TexBank: one definition for the
same two files. Unk8028F7DC (menu.c and game.c's view of gTexBanks from +4,
`D_8028F7DC = gTexBanks + 0x4` in hardcoded_syms.txt) is menu.c's text.
