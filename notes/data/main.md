# code_80139D70: the object's .data

`.data` vram 0x801EC7A0..0x801EC7FC (ROM 0xED7A0..0xED7FC), 47 definitions,
in the ROM's order. It is flush on the 16-byte boundary behind
code_80133E60's 0x60 bytes, and "aits\0..\0lloc ator" debris (0x801EC7FC)
lies above it.

- **`D_801EC7A0` (40000.0f) is here by position only.** Only code_8011C7F0
  and code_801B4010 use it. It could equally be code_80133E60's last
  variable (that object's note declined it) or the CRC object
  code_80139C40's only one; no debris and no alignment separates the three.
- **UNKNOWN:** `u8 D_801EC7A9 = 0x79` (0x801EC7A9), between two u8 that are
  used.
- **`D_801EC7BC` is a Vec3f {0, 1, 0}.** code_8011C7F0 writes .x/.y/.z, and
  this file passes `&D_801EC7BC` as a `Vec3f *`; its `extern s32` here was
  a placeholder.
- **`D_801EC7F8` is defined as `float`, not `f32`.** This file is -O0, and
  measured: spelling the existing `extern float D_801EC7F8` as
  `extern f32` alone grows func_8013F358 by two words. cc1 allocates two
  more FP registers there, although `f32` is a typedef of `float`. The
  definition keeps the file's spelling.
- **`-G 0` for gas, as every defining object has.**
- **The filler above (`main_data_r18`) now starts 4 mod 8**, and holds two
  `.double`s that gas aligns against the section start. So four bytes are
  peeled into `main_data_r18pre`, as `main_data_pre` is at the bottom of
  `.data`.
- **Pins:** 22 odd-address variables are marked `defined:True` in
  symbol_addrs.txt.

Verified from a clean split.
