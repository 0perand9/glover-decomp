# src/game/slotsel.c: matching notes

The measurements and history that used to stand in src/game/slotsel.c's comments, moved here verbatim by the 2026-12-10 refactor (step 2). Each section is headed by the function or definition it was written at; names are as of the move.

## File header (the carve)

```text
vram 0x80110520-0x80112830 (0x2310 bytes, 5 functions), -O2.

Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
had no translation unit at all. All five functions are C. Method and
oracles: notes/MAIN_CARVE.md.

rodata run 3: 0x80100220-0x80100400. First literal 0x80100244 (= pair +
0x24), last one referenced from this text range 0x801003F0. Nothing
outside 0x80110520-0x80112830 references into the run, and no function in
this object references outside it. Claimed in glover.yaml as
[0x80100220, 0x801003FC): the pair is the `#ident` lines below, and the
non-zero debris from 0x801003FC to the next pair is an asm subsegment.

LOWER boundary 0x80110520 -- FILL. jr $ra at 0x80110510, delay slot 0x80110514, then two words of
non-zero fill 0x80110518..0x80110520 reading "len\0__im" -- _tcslen next
to the PE import-thunk prefix __imp_. Not code, not program data.

UPPER boundary 0x80112830 -- FILL. jr $ra at 0x80112824, delay slot 0x80112828 (sltiu $v0,$v0,1), then
one word 0x0A00CCA8 at 0x8011282C. find_boundaries.py does NOT report
this seam because that word decodes as a syntactically valid `j`; its
target is 0x800332A0, which is not in the ROM's address space, so it
cannot be an instruction that ever executes.
/
```

## The #ident pair

```text
The head of this object's .rodata run: the unreferenced "$Revision:"
pair every source file in this ROM emits, as the two `#ident` lines it
came from (see src/game/menu.c). They have to stay ahead of
everything in this file that emits rodata.
```

## The slot screen's texts

```text
The slot screen's texts, [text][language]. The ROM scales the two indices
separately (0x80111694), and cse reaches [11][lang] as -0xC off the
register holding &[12] (0x80110938) and [8][lang] as +0x18 off &[6]
(0x80111B14).
```

## slotSelCopyToggle

```text
Starts or ends a slot copy: the first press remembers the slot under the
cursor as the source, the second asks to overwrite if the cursor has moved.
It is a menu item's callback (sMenuStates[2].items[3].unk0C, the word at
0x801E5B00), and slotSelUpdate's case 3 calls it: its body is in the ROM there, statement
for statement (0x801120D0), and nothing in the ROM jumps to it.

`__inline`, without `static`, gives both copies with the object compiled
-O2 as the Makefile has it; without the keyword the call is a jal (1867 of
slotSelUpdate's 1896 words). Compiled -O3 no keyword is needed: all five
functions are byte-identical with it and without it, and the object's
three other calls into itself are the ones -finline-functions leaves alone
(saveSlotIsEmpty, defined after its caller; slotSelUpdate, 1896 words). So
the bytes do not say which of the two the original had.
```

## slotSelUpdate

```text
The save-slot screen, drawn and run every frame: the heading, the six
slots with their names, and under them either the three buttons (start,
erase, copy) or, while sSlotPrompt is set, the two answers to the erase /
overwrite prompt. sSlotPicking is the slot page (a button was chosen and the
cursor is on the slots; the chosen button is kept in sSlotAction and the
slot's time and completion are shown), sSlotCopying the copy in progress
(source slot sSlotCopySrc) and gSaveSlotIndex the slot under the cursor.

What the ROM decided, each with the alternative measured (words of 1896):
 - the third button's text row is `sSlotCopying + 2 + (sSlotCopying ?
   (gSaveSlotIndex == sSlotCopySrc) : 0)`: copy, paste, and cancel on the source
   slot. The ROM (0x80111644) reads sSlotCopying once, has `+ 2` in a
   register ahead of both tests, and multiplies by three in each arm on a
   different register (the + 3 arm and the + 2 arm) with only the `sll 2`
   shared. That is fold distributing `+` over a conditional operand, which
   wraps the other operand in a SAVE_EXPR, and then `* 12` over the result:
   (S, c1 ? (c2 ? (S + 1) * 12 : S * 12) : S * 12). fold does it for a
   `?:` or a comparison, not for `&&`: `+ (sSlotCopying && ...)` is a
   store-flag (1869), and with the conditional around the whole row,
   `c ? sSlotCopying + 3 : sSlotCopying + 2` or `sSlotCopying + (c ? 3 : 2)`,
   there is no SAVE_EXPR, the false arm reloads sSlotCopying and jump2 merges
   the multiplies (1880; a conditional over the rows or over the strings
   1873, 1872). `(c2 ? 1 : 0)` inside and `!= 0` on the test are the same
   bytes as this.
 - `input->code = MENU_INPUT_NONE; sSlotPicking = 0; state->cur = sSlotAction;` (B on the
   slot page, 0x80111CF8) loads sSlotAction ahead of the store through
   input: the store is a member store. See MenuInput in include/menu.h.
 - three more counters than `i` and `j`: the completion count's loop has
   its own ($t2, with the five shift amounts in $a1-$a3/$t0/$t1) and so
   has the loop that sets the actors' unk26 ($v1). With `i` for the first
   the counter takes $s0; with one variable for the two of them the first
   loop's counter takes $a1 and its five givs each move up a register.
 - `count` is unsigned (multu/srl for `* 100 / 90` at 0x80110870) and is
   zeroed ahead of the `if`, between the two stores it sits between in
   the ROM (0x80110758).
 - the slot name's x is `i * 50 + (s16)(xoff + 35)`: the ROM adds 35 to
   the offset and then the i * 50 induction variable, which starts at 0
   (0x80110CF8, 0x80110DC0). Without the narrowing fold moves the 35 onto
   i * 50 whichever way the sum is associated (1892, 1889: the variable
   then starts at 0x23 and the addiu is gone); the cast around the whole
   sum or on the left (1892, 1889, 1894) and an s16 `xoff` (1886, 1885,
   1885, 1888) give other code. It is a cast to the parameter's own type
   and the only spelling found.
 - the erase prompt's second line is drawn by two calls, one per arm of
   `lang == 2` (0.8f wide in that language); the ROM has the argument
   stores in both arms (0x80111AB0, 0x80111ADC).
 - `gFgObjs[2]->alpha = 0` twice in a row is the ROM's (0x801116E8,
   0x801116F4).
 - case 2 walks down with `i - 1` as the index (`for (i = 6; i > 0;
   i--)`): the ROM keeps i and i - 1 in two registers and does not reduce
   the index (0x80112210). `for (i = 5; i >= 0; i--)` is reduced to a
   walking offset.
 - the three `state->cur = 0; sSlotAction = k; sSlotPicking = 1;` tails are
   in that order (six orders measured; the others leave a store in the
   wrong place or the first tail merged into the other two).
 - case 3's toggle is a call of slotSelCopyToggle, expanded in place (see
   there). Written out statement by statement it is the same bytes.
 - `state->cur` (s32) is tested signed throughout (bgtz/blez/slti at
   0x80111114, 0x80111138, 0x80111B4C, 0x80111D4C).
```
