# code_8010E0D0 .. code_80114740: the front end's .data

Four objects, all `.data` defined in C, verified from a clean split.

| object | `.data` (vram) | lower seam | upper seam |
|---|---|---|---|
| code_8010E0D0 | 0x801E5890..0x801E659C | behind asm/main.s's memory map `D_801E5840` (0x50 bytes) | "@@8\0" debris (0x801E659C) |
| code_80110520 | 0x801E65A0..0x801E65BC | 16-aligned behind it | an unreferenced word, 0x3C (debris or a variable; not claimed) |
| code_80112830 | 0x801E65C0..0x801E662D | 16-aligned; the reference set changes here | "amb" debris from 0x801E662D (2 mod 4, so a `bin` in `.data` order) |
| code_80114740 | 0x801E6630..0x801E66A4 | 16-aligned behind it | "ey_get@G$0A@" debris |

No debris separates code_80110520 from code_80112830, so that seam rests on
two things. First, 0x801E65C0 is the 16-byte boundary behind code_80110520's
last word. Second, the referencing objects change there: 0x801E65A0..B8 are
code_80110520's alone (0x801E65B0 is shared), and 0x801E65C8.. are
code_80112830's. **0x801E65C0 and 0x801E65C4 are position-only:** only
code_80117020 and code_8011C7F0 use them. They sit in code_80112830's range,
so they are defined there.

## The state table: 36 raw code addresses become functions

`State D_801E58BC[13]` (include/structs.h; 0xEC each, ending exactly at
0x801E64B8) holds each screen's handlers in `funcs[7]` and an item-leave
call in `items[].unk0C`. They were 36 raw words in the ROM's `.data`.
They are now the functions they name, in four objects: code_8010E0D0,
80110520, 80112830, 80114740, 80117020, 80118B70, 8011C7F0 (via
`func_8012BCA8` in code_8012ACC0).

The other files' handlers are declared in code_8010E0D0.c without a
prototype. Three of this file's own handlers (`func_8010E86C`,
`func_8010E174`, `func_8010E0D8`) were declared `(void)`. They take the
slot's `(MenuInput *, State *)` byte-identically (-O2, parameters unused),
so they do now. That also gives func_8011A6EC's call of func_8010E0D8 a
prototype, resolving the 2026-12-01 ruling's unprototyped declaration.

**One handler genuinely differs:** `void func_80112830(void)` (state 1,
slot 0) returns nothing. Its initialiser draws gcc's "incompatible pointer
type" warning and is left uncast, per the driver's instruction; the ROM
cannot show whether the original cast it.

## UNKNOWN pieces

All are unreferenced; each is the smallest declaration that keeps its place.

| object | address | value / declaration |
|---|---|---|
| code_8010E0D0 | 0x801E58AC | 0.3f |
| code_8010E0D0 | 0x801E64D0 | 0.5f |
| code_8010E0D0 | 0x801E64DC | three 1.0f, as `f32[3]` |
| code_8010E0D0 | 0x801E6594 | 0 |
| code_80112830 | 0x801E6610 | -110; what `D_801E6614[cur - 1]` reads at cur 0 |
| code_80114740 | 0x801E664C | 0x34 zero bytes, as `s32[13]` |
| code_80114740 | 0x801E6684 | 4 |
| code_80114740 | 0x801E6688 | 0x104 |

Pins: three of code_80112830's u8 are marked `defined:True`. After a clean
split nothing in 0x801E5890..0x801E66A4 is pinned.

## .bss

All four define their `.bss` in C (COMM_IN_ORDER, `-G 0` for gas), verified
from a clean split. Every gap between two objects is a `bss` filler; every
gap inside one is an UNKNOWN declaration.

| object | `.bss` (vram) | contents |
|---|---|---|
| code_8010E0D0 | 0x801F6040..0x801F652C | the menu's `LightNode`, the backdrop `ObjC *`, `f32[4]`, the swing words `s32[5]` and `D_801F613C`, two highlight `ObjB`s, `D_801F63FC`/`6400`, `f32[4]`, the two fade `ObjB`s, the fade alpha `D_801F6528` |
| code_80110520 | 0x801F65A8..0x801F6866 | the six slot `ObjB`s, an s32, an s16 |
| code_80112830 | 0x801F69D0..0x801F6C8C | six `ObjB` (func_80112F80's), `D_801F6C88` |
| code_80114740 | 0x801F6C90..0x801F6DB4 | fourteen scalars, the two arrow `ObjB`s, `D_801F6DB0` |

Fillers, nothing referencing them: `main_bss_r2` 0x801F652C (0x7C),
`main_bss_r3` 0x801F6866 (0x16A), `main_bss_r4` 0x801F6C8C (4),
`main_bss_r5` 0x801F6DB4 (0xC, to code_80117020's 16-aligned start).

- **The two highlight sprites, `ObjB D_801F6310` and `D_801F6388`.** The ROM
  addresses only eight bytes, 0x801F6330..33 and 0x801F63A8..AB, which
  func_8010EB14 writes as two RGBA quads (they were eight `u8` externs).
  They are `ObjB.unk20..unk23`, the colour spColor is given: two `ObjB`
  globals on the ladder sit 0x78 apart (0x74 rounded up to 8), and the
  second ends exactly at `D_801F63FC`. As members the function is
  byte-identical (objcheck).
- **UNKNOWN** (code_8010E0D0): 0x78 bytes at 0x801F60B0, 0x1D0 at
  0x801F6140 (exactly four `ObjB`, not claimed as such), 0x28 at 0x801F6408
  (the four bytes in front of it are the ladder's padding). code_80114740:
  the word at 0x801F6C98. The two bytes behind code_80114740's s16
  `D_801F6CA0` are the ladder's.
- **`D_801F652B`** (code_80114740, `lbu`) is the low byte of the s32 fade
  alpha `D_801F6528`: `D_801F652B = D_801F6528 + 3` in hardcoded_syms.txt, a
  debt of code_80114740, with `size:0x4` on `D_801F6528` in symbol_addrs.txt.
- **Not claimed:** `D_801F6030` (0x801F6030..0x801F6040, used only by
  code_80139D70) stays in `main_bss`, behind asm/main.s's boot stack
  (`D_801F59C8`, 0x648, whose top `D_801F6010` main.s loads into $sp). By
  position it could be main.s's or code_8010E0D0's; nothing decides it.
- **include/variables.h** lists all of code_8010E0D0's, code_80112830's and
  code_80114740's `.bss`, in address order, one block each (`var.py bss`,
  then gathered by hand: the header rule). code_80110520's are in none.

Shift tests (16 bytes at the head of each object's `.data` and `.bss`;
notes/stitchfree/shift_result_<object>_bss.txt): every symbol moved as
expected (`D_801F652B` as an offset), every reference followed (459, 122,
127, 182), no non-relocation word changed, and the few raw address-like words
are in the asset pack.
