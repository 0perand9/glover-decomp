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
  grouping are not shown by the ROM.
- **`.bss` 0x801FA83C**, four bytes between the two 0xE4-byte Actors. They
  are defined as `s32 D_801FA83C`, marked UNKNOWN.

## The `.bss` alignment rule, corrected

This object's `.bss` is what refuted the rule STITCH_FREE.md took from gas
(8-align anything of 8 bytes or more). `D_801FA6B4` and `D_801FA6CC` are
12-byte Vec3fs at 4 mod 8, each directly behind another 12-byte Vec3f.
They are separate objects: the code names them separately, and two of them
are the two endpoints func_80189E78 is passed. gas puts a 12-byte `.lcomm`
on 8 (measured).

The rule that fits every placement measured so far (code_80133E60,
code_80132940, code_8012C2B0, this object, and data-high's three objects)
is: **the largest power of two that divides the size, at most 8**. The
Makefile's COMM_IN_ORDER now allocates with it, and all those objects build
byte-identical.

The alternative, gas's ladder, would need the Vec3fs to be members of
arrays the code does not show. Under that reading the four bytes at
0x801FA83C would be padding rather than a variable. The divisibility rule
needs that variable instead. Both readings reproduce the ROM only if one of
those two things is accepted; this file takes the rule that invents no
aggregates.

## Pins

Eight of the file's `.data` variables are at addresses that are not a
multiple of four, and `undefined_syms_auto.txt` set them to numbers
(`D_801E76D6`, `D_801E76DA`, `D_801E76F1..F3`, `D_801E76FA`, `D_801E76FB`,
`D_801E76FD`). `symbol_addrs.txt` now marks them `defined:True` (the entry
for `D_801E76FB` already existed with its type). After a clean split,
nothing in either extent is pinned.

## Shift test

`notes/stitchfree/shift_result_8012C5E0.txt`: 3,960 of 3,960 symbols moved
and 347 of 347 references followed, with no word that is not a relocation
changed. One raw hit remains, ROM 0x2B0F88 = 0x801FA81D: an odd address in
the asset pack, a coincidence.
