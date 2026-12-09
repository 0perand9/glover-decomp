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
prototype, following the precedent of func_8011A6EC's `func_8010E0D8()`
(owner ruling 2026-12-01). Several have their own signatures:
- `s32 f(void)`: func_8010E86C, func_8010E174, func_8010E0D8, and others in
  their own files;
- `void func_80112830(void)`;
- `s32 func_80112F58(void *, void *)`.

The dispatcher calls every slot as `(MenuInput *, State *)`. Three
initialisers therefore draw gcc's "initialization from incompatible pointer
type" warning: the slots holding this file's own `(void)` handlers and
`void func_80112830`. That is the original's mismatch, and the build already
carries warnings of this kind. **Not decided:** whether the original cast
here. The ROM cannot show a cast.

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
