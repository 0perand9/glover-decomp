# src/game/namescr.c: matching notes

The measurements and history that used to stand in src/game/namescr.c's comments, moved here verbatim by the 2026-12-10 refactor (step 2). Each section is headed by the function or definition it was written at; names are as of the move.

## File header (the carve)

```text
vram 0x80118B70-0x8011AB30 (0x1FC0 bytes, 10 functions), -O2.

Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
had no translation unit at all. Method and oracles:
notes/MAIN_CARVE.md.

rodata run 7: 0x80100A70-0x80100C30. First literal 0x80100A94 (= pair +
0x24), last one referenced from this text range 0x80100C20. Nothing
outside 0x80118B70-0x8011AB30 references into the run, and no function in
this object references outside it. Claimed in glover.yaml as
[0x80100A70, 0x80100C24): the pair is the `#ident` lines below, and the
non-zero debris from 0x80100C24 to the next pair is an asm subsegment.

LOWER boundary 0x80118B70 -- FILL, the "tcstok._" words described as options.c's upper seam.

UPPER boundary 0x8011AB30 -- FILL. jr $ra at 0x8011AB1C, delay slot 0x8011AB20, then three words at
0x8011AB24 -- 0x24350000 0x00000400 0x00000301, i.e. "$5" and then two
small non-instruction words: the tail of an ".idata$5" section name.
/
```

## The #ident pair

```text
The head of this object's .rodata run: the unreferenced "$Revision:"
pair every source file in this ROM emits, as the two `#ident` lines it
came from (see src/game/menu.c). They have to stay ahead of
everything in this file that emits rodata.
```

## difficultyInit

```text
Resets the four floats and puts up the two "newwave" actors, then goes on
as difficultyUpdate in state 6. The ROM reads gBannerSpin[0] back once, just
after zeroing it, and keeps it in $f22 across both fgObjCreate calls,
so it is a local.
```

## actStNg

```text
Copies the three name bytes at sNameBuf into gInitials and into the
current save slot, then saveRecordSlot(0) and level 0x2E. __inline and not
static: the ROM has this body out of line here and again inside
difficultyExit, and -O2 does not inline on its own.
```

## difficultyUpdate

```text
The two-choice screen difficultyInit sets up, drawn and run every frame:
the heading, a line whose alpha sDifficultyNoteAlpha rises while choice 0 is
selected and falls otherwise, and the two choices, the selected one at
full size and pulsing; the two banners sway. Input 5 backs out; input 4
clears the current save slot and sets its unk11 to the choice.

The frame has eight bytes, 0x30..0x38($sp), that no instruction touches.
They were carried as an unused `char buf[2]` until the messages became rows
of their tables (D_801EADB0[0], [1], [4]; D_801EADF8[10], [14]; see
src/game/messages.c). With those rows, cc1 leaves the slot itself, for an
address pseudo, and the local is gone (byte-identical; it was the only
spelling that matched while each row was a symbol of its own).

The switch is on a signed value and has a third case: the ROM tests
`cur == 1`, then `cur < 2` (slti) to leave, then `cur != 0`. That is the
decision tree of three labels with 1 in the middle -- two labels give
`beq 0 / beq 1` with no range test -- and the `bnez` behind the range test
is only needed when the index can be negative. The third label does
nothing; any value above 1 compiles to the same bytes, so the 2 is not
recovered, only that a label was there.
```

## nameScrUpdate

```text
The name entry screen, drawn and run every frame: the heading (unless the
save slot is in state 2), the two swaying boxes fading in, the grid of
sNameRows rows by sNameCols characters out of sNameChars with the one
under the cursor half as large again, the name so far, and a prompt. The
stick moves the cursor (sNameCursor, skipping '@' cells, with a seven-frame
repeat delay in sNameStickDelay); one button deletes; the other takes the
cell: '$' deletes, 0xA3 ends, anything else is appended, and the third
character moves the cursor to the last cell.

What the ROM decided:
 - `buf` is a 20-byte array initialised from "M" inside the loop body: the
   ROM copies the literal's two bytes and clears the other 0x12 with
   memset (memFill) on every pass, 0x80119C84..0x80119CA8.
 - the '@' cell is `memcpy(buf, " ", strlen(" "))` like the other three:
   the ROM loads the byte out of the literal " " (lbu at 0x80119D70)
   where an assignment of ' ' would be an immediate.
 - the second '@' skip of each direction stands BEHIND the if/else, not in
   its else-arm: the first arm's loop falls into it (j at 0x8011A1E8).
 - the append stores the terminator at strlen + 1, AFTER the character
   has made the string one longer (0x8011A618..0x8011A628): with two
   characters in, the third's terminator lands on sNameCursor's first
   byte, which the next statement rewrites.
 - the grid's cell positions go to float as UNSIGNED (cvt.d.w, a 2^32
   correction, cvt.s.d), and the row and column tests are sltu.
   sNameTextY is u32 by its own conversion at 0x80119F54. For the rest
   the ROM asks only that one side be unsigned -- the six words from
   sNameCursor or the loop counters; the globals are a CHOICE.
 - abs() and not a written-out test: bltzl / negu in place
   (0x8011A0FC) is the built-in's single insn.
```
