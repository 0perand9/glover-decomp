# code_801EAB30: run 15's object, the one with no text

Step 1 of `notes/STITCH_FREE.md` for the text-less object that sits between
`code_80132940` and `code_80133900` in link order. Its source is now
`src/code_801EAB30.c`. The file is named for the start of its `.data`
because the object has no text address; its original name is not in the ROM.

## The answer

| section | extent | size | lower boundary | upper boundary |
|---|---|---|---|---|
| `.rodata` | ROM `0x2FD0..0x6902`, vram `[0x80101FD0, 0x80105902)` | 0x3932 | the run-15 `$Revision:` pair, 16-aligned | the NUL of the last string; 14 bytes of non-zero debris follow, carried as `main_rdata1b_r15z` |
| `.data` | ROM `0xEBB30..0xED740`, vram `[0x801EAB30, 0x801EC740)` | 0x1C10 | 16-aligned, directly behind `code_80132940`'s last word | flush against `code_80133E60`'s `.data` |
| `.bss` | none | | | |

Both sections compile byte-identical from 23 definitions: 19 message tables,
the credits, and three Cue tables.

## Why this is one object, and whose

- No instruction anywhere references a byte of `[0x80101FD0, 0x80105910)`.
  What does reference it: **1,208 aligned words**, scanned over all of
  `.data` and `.rodata`, and every one lies in `[0x801EAB30, 0x801EC740)`.
  The one other pointer into runs 13..15, `0x801EAB2C = 0x80101FC4`
  ("GVR8"), points into run 14 and is `code_80132940`'s (its only users are
  func_80133264 and func_80133350).
- Every word of `[0x801EAB30, 0x801EC740)` is one of three things: such a
  pointer, a Cue code (0, 1 or 2) beside one, or zero. So the block holds
  nothing that is not text or about text.
- cc1 writes the strings of a file-scope initialiser into the `.rdata` of the
  file that holds the initialiser. So the tables and the strings belong to
  one file. Rodata has three pairs (runs 13, 14 and 15) and two objects with
  text (code_801326F0, code_80132940); the third object is this one.
- Below: `code_80132940`'s `.data` ends with `D_801EAB2C`. The save layer's
  data (`D_801EA9E0..D_801EAB2C`) is NOT claimed here; it belongs to that
  object's own pass.
- Above: `code_80133E60`'s `.data` begins at 0x801EC740
  (`notes/code_80133E60_GLOBALS.md`). `code_80133900` has no data.

## The tables, and how the ROM shows where each one ends

cc1 emits the strings of ONE initialiser in reverse: the last element's
string is at the lowest address (measured on code_80182090.c's 15-entry
table). Initialisers are emitted in definition order, and an identical
string is emitted once per file. So in `.data` order a table's fresh strings
DESCEND, and a new initialiser starts exactly where a pointer goes ABOVE
every string seen so far. A repeat as the first element can hide a boundary,
but only inside a run of repeats; the rule never invents one.
`notes/stitchfree/strorder.py` walks `.data` from 0x801EAB2C and marks each
word whose string address exceeds the running maximum.

The starts it finds:

| start | table | rows x cols | was declared by consumers as |
|---|---|---|---|
| 0x801EAB30 | PRESS START | [3] | same |
| 0x801EAB3C | no controller, three lines | [3] | same |
| 0x801EAB48 | PAUSE | [3] | same |
| 0x801EAB54 | GAME | [3] | same |
| 0x801EAB60 | OVER | [3] | same |
| 0x801EAB6C | MR TIP SAYS | [3] | same |
| 0x801EAB78 | end-of-level | [3][3] | `D_801EAB78[]` + `D_801EAB84[]` |
| 0x801EAB9C | TIME UP | [3] | same (`[][3]` in code_8011C7F0) |
| 0x801EABA8 | worlds + stages | [11][3] | `D_801EABA8[][3]` + `D_801EABF0[][3]` |
| 0x801EAC2C | level complete | [5][3] | `D_801EAC2C[]`, `D_801EAC38[]`, `D_801EAC50[]` |
| 0x801EAC68 | cutscene titles | [10][3], 7 rows initialised | same |
| 0x801EACE0 | build tag | `char *` | same |
| 0x801EACE4 | pause menu | [5][3] | same |
| 0x801EAD20 | front-end menus | [12][3] | `D_801EAD20` + seven row names |
| 0x801EADB0 | difficulty | [5][3] | `D_801EADB0` + three row names |
| 0x801EADEC | CREDITS | [3] | same |
| 0x801EADF8 | save slot + shared | [15][3] | `D_801EADF8` + `D_801EAE70`, `D_801EAEA0` |
| 0x801EAEAC | short world names | [6][3] | same |
| 0x801EAEF4 | GO! | [3] | same |
| 0x801EAF00 | credits | `Unk801EAF00[199]` | same |
| 0x801EB538 | hints, English | `Cue[191]` | same |
| 0x801EBB30 | hints, French | `Cue[192]` | same |
| 0x801EC130 | hints, German | `Cue[194]` | same |

**Measured both ways.** With these 23 definitions the `.rodata` is the run's
14,642 bytes exactly and the `.data`, relocated, is the ROM's 0x1C10 bytes
exactly. The first attempt used one definition per name the code used.
Its strings came out in a different order from 0x801020B4 on, the first
place where two names (`D_801EAB78`, `D_801EAB84`) are one initialiser.

**Where the rule meets the code.**
- `func_8011EAB8`'s notes (code_8011C7F0) had already measured from the code
  side that 0x801EAE94 belongs to the array with 0x801EAE70 and that
  0x801EAEAC does not. The string order gives the same boundary.
- The sixteen interior names were respelled as rows in the six consuming
  files (code_80110520, 80112830, 80114740, 80117020, 80118B70, 8011C7F0),
  following `include/variables.h`'s rule that an address inside an object is
  that object's member. Thirteen functions are byte-identical with the
  respelling unchanged. Three were not: each frame came out 8 bytes larger.
  Each of the three had a local held only for its frame. Removing or
  shrinking it makes all three byte-identical:
  - `func_801190BC`: `char buf[2]`, never used, documented as "the frame
    says it was declared". **Removed.**
  - `func_80121FF4`: `u8 sp30[8]`, "AN UNUSED LOCAL THE FRAME REQUIRES ...
    its type and what it was for the ROM cannot show". **Removed.** Its notes
    had named "the D_801EAC38 address whose `la` stays behind its folded
    first use" among the slots cc1 leaves. With the three messages as rows
    of one table, cc1 leaves that slot itself.
  - `func_80115CE4`: `char buf[64]`, its size inferred from the frame
    ("57..64"). It is now `buf[56]`, and the size is recovered as 49..56.
  So the frame-padding locals were the cost of spelling one table as several
  symbols. That is independent confirmation of the grouping.
- Remaining overrun: code_8011C7F0's `func_80121FF4` reads
  `D_801EAB9C[D_801E7530[0].unk04][lang]`, which for unk04 > 0 is past
  `D_801EAB9C`'s single row. The string order says `D_801EAB9C` ends there
  (the world names' strings start above it). Left as the code has it.

## What is NOT known

- Whether `D_801EAC68`'s three zero rows are its own (`[10][3]` with seven
  initialised, the reading made) or a separate zeroed definition. Nothing
  references them.
- The credits table's last eight records are behind the `"   "` terminator
  the code scans for: seven records, "THE END" among them, then `{0, 0}`.
  The string order puts them in the same initialiser. Whether the source
  wrote the last one as `{0, 0}` or `{NULL, NULL}` is not recoverable.
- `const`: the tables are `.data`, so they were not `const` arrays; the
  strings' own `const`-ness makes no difference to the bytes.
- `static`: none can be. The file has no code, so every table is read only
  by other files and must have external linkage.
- The original file name, and whether the Cue type was declared here or in
  a header (code_801B7B40.c declares it locally; this file repeats it).

## Pins

After the clean split, nothing in `[0x801EAB30, 0x801EC740)` appears in
`undefined_syms_auto.txt`, `undefined_funcs_auto.txt`, `hardcoded_syms.txt`
or `glover.ld`. No `symbol_addrs.txt` entries were needed.

## The shift test

`notes/stitchfree/shift_test.sh` now takes the object as parameters:

    SHIFT_C=src/code_801EAB30.c \
    SHIFT_DATA_ANCHOR='char *D_801EAB30[3] = { "PRESS START", "APPUIE SUR START", "DR\334CKE START" };' \
    SHIFT_BSS_ANCHOR= SHIFT_DATA0=801EAB30 SHIFT_DATA_END=801EC740 \
    bash notes/stitchfree/shift_test.sh /scratch/shift

The output is in `notes/stitchfree/shift_result_801EAB30.txt`. With 16 bytes
pushed in at the head of the object's `.data`:
- all 3,861 symbols that objects define above the pad moved; all 23 of this
  object's moved by +16;
- 99 of 99 references to them followed (none is a number, and none is an
  offset in `hardcoded_syms.txt`);
- the 86 names that did not follow are other objects' numbers above
  0x801EC7A0, unchanged by this work;
- raw words in the image holding an address in the range: none outside the
  asset pack (ROM 0x12AFDC and up; 457 of the 467 unaligned hits are the low
  halves of relocated `lui`s).

What is NOT shifted: `.rodata`. The 1,208 pointers from the tables to the
strings are now relocations the compiler writes (`.word $LCn`), not raw
numbers, so they follow the strings by construction. No test moved the
strings themselves.
