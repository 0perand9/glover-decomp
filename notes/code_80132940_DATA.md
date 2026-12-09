# code_80132940: the save layer's own data

Steps 1-4 of `notes/STITCH_FREE.md` for `src/code_80132940.c` (EEPROM save
layer, -O0, 28 functions, all C). Commit 41e058c, verified from a clean
split.

## The answer

| section | extent | size | lower boundary | upper boundary |
|---|---|---|---|---|
| `.rodata` | ROM `0x2FA0..0x2FC9` (run 14) | 0x29 | the pair, 16-aligned | "GVR8\0"; then 7 bytes of debris ("unnamed") up to run 15, carried as `main_rdata1b_r14z` |
| `.data` | vram `[0x801EA9E0, 0x801EAB30)`, ROM `0xEB9E0..0xEBB30` | 0x150 | 16-aligned behind 12 bytes of linker debris ("V?$allocator") | flush against `code_801EAB30` |
| `.bss` | vram `[0x801FA9A8, 0x801FA9D8)` | 0x30 | **not proved**: the 0x20 unreferenced bytes below (from 0x801FA988) stay in `main_bss` | 8 unreferenced bytes (`main_bss_r14`), then `code_80133E60` at 0x801FA9E0 |

## Evidence

- **Run 14 is this object's.** Outside `code_801EAB30`'s tables, the only
  pointer into runs 13..15 is `0x801EAB2C = 0x80101FC4`, run 14's one string
  "GVR8". Only this object references `0x801EAB2C` (func_80133264 compares
  the EEPROM signature against it, and func_80133350 sprintf's it). cc1 puts
  an initialiser's string in its own file's `.rdata`.
- **`.data`.** Everything in the range is the save state this object moves
  to and from the EEPROM (flag, high scores and their defaults, the slots
  and the default slot, the slot in play, the queue count, the signature
  flag and pointer). Gameplay files read parts of it too.
- **`.bss`.** `0x801FA9A8..0x801FA9D7` is referenced by this object (the
  initials are also read by code_80118B70, 8011C7F0 and 80139D70). The
  ladder fits exactly: u8[3] at A8, 8 bytes at B0, s32[8] at B8, ending at
  D8.

## Shapes decided here (each byte-identical by `make verify`)

- `D_801FA9B8` is `s32[8]`. func_801333D0 and func_801334F0 move all eight
  words as one 0x20-byte transfer. The file's old `D_801FA9D0` and
  `D_801FA9D4` are `[6]` (high-score checksum) and `[7]` (best-times
  checksum).
- `D_801FA9A8` is `u8[3]`, the initials. Two files index it and pass its
  address. `D_801FA9A9` and `D_801FA9AA` were bytes 1 and 2; this file and
  code_80139D70 are respelled.
- `D_801FA9B0` is `u8[8]`. The queue is six deep (func_80132990), but a 6-
  or 7-byte object would put the next one at 0x801FA9BC (the ladder aligns
  4..7 bytes to 4), so the declaration was 8 bytes.
- `D_801EAA44` is `SaveSlot[7]`. code_8010E0D0 selects slot 6 for unsaved
  play, and the six saved ones are the 0xA8 block. `D_801EAB08`, the
  default memcpy'd over a bad slot, is a separate `SaveSlot`. One `[8]`
  would lay out the same, and the code names it separately.
- `D_801EA9E4` and `D_801EAA14` are `HiScore[6]`, the type the other
  readers already used; `variables.h`'s anonymous struct is now `HiScore`.
- **UNKNOWN**: two zero bytes at 0x801EAB26 that nothing references.
  Without them a u8 behind the s16 `D_801EAB24` would land at 0x801EAB26.
  They are defined as `s16 D_801EAB26 = 0`, the smallest declaration that
  holds the next address.
- `include/variables.h` now declares the file's three `.bss` globals as one
  run (`var.py check` passes).

## Unpinning

- `symbol_addrs.txt`: `D_801EA9E4 size:0x30`, `D_801EAA44 size:0xC4`,
  `D_801EAB08 size:0x1C`, `D_801EAB29 defined:True`. Before this,
  `undefined_syms_auto.txt` set `D_801EAB29` (a variable this file defines)
  and eight odd addresses inside the arrays to numbers. After the clean
  split, nothing in either range is pinned.
- `hardcoded_syms.txt`, other files' debts, written as offsets:
  `D_801EAA48 = D_801EAA44 + 0x4` (code_80180A80's `Rec D_801EAA48[]`) and
  `D_801EAA55 = D_801EAA44 + 0x11` (code_80182090's `u8 D_801EAA55[]`).
  Both files are outside this branch's scope.
- The shift test (`notes/stitchfree/shift_result_80132940.txt`): with 16
  bytes pushed in at the head of the `.data` and of the `.bss`, all 13 of
  this object's symbols moved (+16 / +32), both offset names moved, and 316
  of 316 references followed. No word that is not a relocation changed.
  The two raw hits (ROM 0x34F5FB, 0x679099) are unaligned bytes in the
  asset pack.

  **The `.bss` anchor must be `#include "variables.h"`, not the first
  definition**, for any file at "all" under variables.h's `.bss` rule. The
  header declares the file's `.bss` first, so a pad declared after it comes
  last in first-declaration order. The first run, anchored on the
  definition, moved the three `.bss` symbols by +16 only; that was the pad
  landing behind them, not a pin.

## Left below it

- Run 13 (`code_801326F0`'s bare pair) is still in `main_rdata1b_r13`.
- `code_801326F0`'s `.data` is `D_801E7750` (s32 0) plus 12 bytes of debris;
  its `.bss` is `D_801FA940` (AudioConfig, 0x48).
- 0x801E7760..0x801EA9D4 is a block with **no rcsid run**: sound-effect byte
  streams, `D_801E9CB4` (420 absolute pointers into them) and `D_801EA344`
  (420 s32), passed to the audio init by func_801326F0. It starts 16-aligned
  behind debris, so it is probably an object of its own. Its 420 raw
  pointers must become `&symbol` before it can move.
