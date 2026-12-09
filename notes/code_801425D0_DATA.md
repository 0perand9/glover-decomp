# code_801425D0: the object's .data

`.data` vram 0x801EC810..0x801EC8F4 (ROM 0xED810..0xED8F4), in the ROM's
order. "aits..llocator" debris lies below it and "00V?$ostream" above it.
code_8013FBC0, between it and code_80139D70 in link order, has no `.data`
(the one address it uses, 0x801EC7CC, is in code_80139D70's block).

- **Used:** `D_801EC810`, `814`, `818` (code_80139D70, code_8014A5C0),
  `860` (eleven files), `866`, `868`, `86C` (code_801A6820), `870`, `878`,
  `87A`, `87C`, `8E4`, `8E8`, `8EC`, `8F0`.
- **UNKNOWN**, each the smallest declaration that keeps the next address:
  0x44 zero bytes at 0x801EC81C (`s32[17]`), 2 bytes at 0x801EC864, a word
  at 0x801EC874, a word at 0x801EC8E0.
- **Two display lists at 0x801EC880 and 0x801EC8B0** that nothing references
  by name (`Gfx[6]` each): pipe sync, cycle type (2-cycle / 1-cycle),
  geometry mode (with / without fog), render mode (fog-shade + opaque
  surface / opaque surface), a combine, end. They are written as their
  words with the command named beside each, as code_801B7B40.c writes its
  list; include/PR/gbi.h has no gs* macros. The two combine modes are not
  decoded.
- **`D_801EC879`** (u8, code_8014F400 and code_80150110) is the low byte of
  the s16 `D_801EC878`, which code_80139D70 reads with lhu. It is now
  `D_801EC879 = D_801EC878 + 1` in hardcoded_syms.txt, a debt of those two
  files.
- **The filler above starts 4 mod 8 and held two .doubles**, so four bytes
  were peeled (`main_data_r20pre`), as for `main_data_r18pre`, until
  code_80145680 defined the doubles (notes/code_80145680_DATA.md).

Verified from a clean split; no pins.
