# code_8012C5E0: the object's own data

Steps 1-5 of `notes/STITCH_FREE.md` for `src/code_8012C5E0.c` (-O2, 13
functions, all C).

| section | extent | lower boundary | upper boundary |
|---|---|---|---|
| `.data` | vram 0x801E76D0..0x801E774C (ROM 0xE86D0..0xE874C) | 16-aligned behind "p@locale", linker debris that ends code_8012C2B0's block | "ng@G" debris, then code_801326F0's `D_801E7750` |
| `.bss` | vram 0x801FA6A0..0x801FA93C | 16-aligned; 14 unreferenced bytes below, behind code_8012C2B0's `D_801FA690` | 4 unreferenced bytes, then code_801326F0's 0x801FA940 |

Every referenced address in both extents is referenced by this object.
Other files read `D_801E76D4`, `D_801E76DC` (code_8011C7F0), `D_801FA750`
(code_801A8E30), `D_801FA754` (code_8011C7F0) and members of `D_801FA840`
(code_8019A990). All five were already in `include/variables.h`; the file's
whole `.bss` now is, as one run in order (the header's rule).

## What is not this object's code but is in its extents

- **`.data` 0x801E76F4**, a word holding 1, referenced by nothing. It is
  defined as `s32 D_801E76F4 = 1`, marked UNKNOWN.
- **`.data` 0x801E770C..0x801E772C**, 0x20 bytes referenced by nothing.
  Read as halfwords they are five (x, 122, z) triples and a zero, so they
  are defined as `s16 D_801E770C[16]`, marked UNKNOWN. The element type and
  grouping are not shown.
- **`.bss` 0x801FA83C**, four bytes between the two Actors. They are the
  alignment of the global `D_801FA840` (an Actor, 0xE4 bytes, so on 8), not
  a variable.

## Three statics, by alignment

`D_801FA6B4`, `D_801FA6CC` and `D_801FA6E4` are `static`. Each is a 12-byte
Vec3f at 4 mod 8 directly behind another 12-byte object, which only a
static's alignment allows (`notes/BSS_ALIGNMENT.md`). All three are used by
this file alone. Because a static cannot be pre-declared in a header, the
file's `.bss` is defined above its `#include "variables.h"`; the header
lists the twenty globals.

An intermediate commit (da4a296) used one alignment rule for both kinds and
defined an UNKNOWN `s32 D_801FA83C` instead; that is superseded.

## Pins

Eight of the file's `.data` variables are at addresses that are not a
multiple of four, and `undefined_syms_auto.txt` set them to numbers
(`D_801E76D6`, `D_801E76DA`, `D_801E76F1..F3`, `D_801E76FA`, `D_801E76FB`,
`D_801E76FD`). `symbol_addrs.txt` now marks them `defined:True` (the entry
for `D_801E76FB` already existed with its type). After a clean split,
nothing in either extent is pinned.

## Shift test

`notes/stitchfree/shift_result_8012C5E0.txt` (rerun after the statics): 3,956 of 3,956 symbols moved
and 347 of 347 references followed, with no word that is not a relocation
changed. One raw hit remains, ROM 0x2B0F88 = 0x801FA81D: an odd address in
the asset pack, a coincidence.
