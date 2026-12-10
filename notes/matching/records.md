# src/game/records.c: matching notes

The measurements and history that used to stand in src/game/records.c's comments, moved here verbatim by the 2026-12-10 refactor (step 2). Each section is headed by the function or definition it was written at; names are as of the move.

## File header (the carve)

```text
vram 0x80114740-0x80117020 (0x28E0 bytes, 10 functions), -O2.

Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
had no translation unit at all. All ten functions are C. Method and oracles:
notes/MAIN_CARVE.md.

rodata run 5: 0x80100600-0x80100840. First literal 0x80100624 (= pair +
0x24), last one referenced from this text range 0x80100834. Nothing
outside 0x80114740-0x80117020 references into the run, and no function in
this object references outside it. Claimed in glover.yaml as
[0x80100600, 0x80100838): the pair is the `#ident` lines below, and the
non-zero debris from 0x80100838 to the next pair is an asm subsegment.

LOWER boundary 0x80114740 -- FILL, the "ength.__" words described as title.c's upper seam.

UPPER boundary 0x80117020 -- FILL. jr $ra at 0x80117010, delay slot 0x80117014, then two words at
0x80117018 reading "cspbrk._" -- _tcscspn / _tcspbrk.
/
```

## The #ident pair

```text
The head of this object's .rodata run: the unreferenced "$Revision:"
pair every source file in this ROM emits, as the two `#ident` lines it
came from (see src/game/menu.c). They have to stay ahead of
everything in this file that emits rodata.
```

## creditsPageDraw

```text
Draws the story text one page at a time: record sCreditsHeading's second string
slides across the middle of the screen (x offset sCreditsSlideX) while record
D_801F6CB0's first string rises underneath it (y offset sCreditsRiseY), each
fading with its distance from rest. sCreditsPageRest counts the frames a page
has been at rest; after 50 both lines move on, and once the line is 500
off screen the next record is taken.

The two eased steps and the two alphas are each one expression per
variable: the ROM stores each eased value once behind the merge, and
computes 255 - |x| as `255 - x` in one arm and `x + 255` in the other,
which is the subtraction distributed over ABS's two arms.
```

## recordsDrawTimes

```text
Draws one best-times table: the title, then five rows of rank label, name
and m:ss time for records first..first+4, the rows sliding in from
alternate sides by sRecordsSlide. Five rows written out, not a loop: the ROM
has fifteen separate call sequences.

buf's size is recovered only as 49..56 bytes (a BLK local rounds up to
8): with 56 the frame is the ROM's 0xD0, the other 32 bytes of locals
being slots reload hands to pseudos that lose out once all nine
callee-saved registers are taken.
```

## recordsUpdate

```text
The records screen, drawn and run every frame: the heading, the two boxes
fading in and breathing with sRecordsBoxScale, the two arrows, and the page
sRecordsPage -- -1 the high-score table, 0..5 a level's five best times
(recordsDrawTimes). The stick turns the page: the old page drops away under
sRecordsSlideSpeed until it has gone 250 down, the new one (sRecordsNextPage) bounces
in. With sRecordsConfirmReset set the screen is asking whether to reset the page
shown: input 4 copies the defaults over it, 4 or 5 ends the question.

What the ROM decided:
 - the two tables are reset with memcpy between TYPED arrays: an inline
   word loop for the high scores (0x80116AC0) and lwl/lwr words with an
   `lh` tail for a level's five times (0x80116B08..0x80116B7C). cc1
   takes memcpy's alignment from the declarations and from nothing else
   (a cast leaves it at the bytes' 1; measured), so gHiScoresDefault and
   gBestTimesDefault are records in include/game.h.
 - the arrows' frames: the first arrow's eased size is updated BEFORE its
   position is set, and the second's after. cse bases every address of
   one object on the first it meets in the block, and the ROM holds
   &sRecordsArrows[0].scaleY in a register (0x80116520) but reaches
   sRecordsArrows[1]'s by absolute address. `sRecordsSlideSpeed -= 1.0f` stands
   between them: of the thirty orders that keep those two facts, only
   this one gives the ROM's three float registers ($f14, $f12, $f10).
 - `sRecordsSlideSpeed = -(sRecordsSlideSpeed * 0.2)` is ahead of `sRecordsBounces += 1.0f`:
   the ROM converts the old speed to double before it loads the bounce
   count (0x80116424, 0x8011642C).
 - the leave test is `if (gMenuFadeDir == MENU_FADE_CLOSE && gMenuFadeDone == 0) return 0;`
   inside `input->code == MENU_INPUT_BACK`, as difficultyUpdate has it: written as one
   condition around the body, cse carries the compared 1 across the two
   calls in a saved register and stores it to sRecordsLeaving; the ROM loads a
   fresh one (0x80116EE4).
 - the high-score loop has a counter of its own (`j`, $s4): sharing `i`
   with the two actor loops ($s0) trades their registers.
 - buf is recovered as 49..56 bytes (a BLK local rounds up to 8; the
   frame's other 24 bytes of locals are reload's). It read 57..64 while
   the menu rows D_801EAD20[8] and [9] were symbols of their own; as rows
   of one table (src/game/messages.c) cc1 keeps one more slot itself.
```
