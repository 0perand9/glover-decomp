# code_80145680: the object's .data

`.data` vram 0x801EC900..0x801ED3C0 (ROM 0xED900..0xEE3C0), in the ROM's
order, behind the "00V?$ostream" debris. It ends at 0x801ED3C0, whose word
(0x1E6D3457) nothing references, in front of globals this object does not use.
Everything here is the text renderer's: two fonts and the sprite strings are
drawn as.

- **The fonts.** Character maps `D_801EC908` (54 glyphs) and `D_801EC940`
  (82), per-glyph texel offsets `D_801EC994`/`D_801ECA00` (u16, one per glyph),
  and glyph tables `D_801ECAA4`/`D_801ECE04`, SDK `Bitmap` arrays whose `buf`
  is NULL in the ROM and filled in by func_801456DC (offset + texture base).
  The two `FontInfo`s (`D_801ED324`, `D_801ED338`) point at a map and a table
  and carry the letter spacing (-3, -1); func_801456DC fills in their texture
  record and base.
- **The glyph tables were based at +8** (`D_801ECAAC`, `D_801ECE0C`, a
  `GlyphEntry` view) and the descriptors were `s32`. They are now `Bitmap`
  members and `FontInfo` fields; the code is byte-identical (objcheck).
  `Asset`, `GlyphEntry` and `Tex` are gone: the texture record is `Src`.
- **`D_801ED34C` is an SDK `Sprite`** (0x44 bytes). Its `bitmap` and `rsp_dl`
  are `D_8026A230` (0x3C00 bytes = `Bitmap[960]`, nbitmaps) and `D_8026DE30`
  (0x168C0 bytes = `Gfx[11544]`, ndisplist), both labels in the unowned
  `main_bss_r18`. The stores `D_801ED388 = D_801ED384` are now
  `rsp_dl_next = rsp_dl`.
- **The settings** `D_801ED390`..`D_801ED3BC`: colour bytes, two s32 pairs, the
  two scale doubles, the string length and `D_801ED3BC` (f32 1.0, which
  code_8010E0D0, code_80112830 and code_80114740 also read through
  include/variables.h; position-only ownership, the one word they share with
  this object).
- **Padding is the compiler's**: two bytes after the s16 `D_801EC904` (the
  char array is word-aligned) and a word at 0x801ED3A4 (the f64 is
  8-aligned). No UNKNOWN declarations.
- **-G0 for cc1 and -G 0 for gas** (Makefile): without them the scalars go to a
  .sdata that the link discards.
- The `main_data_r20pre` peel is gone: the doubles that needed it are in C,
  and the debris in front of this block is one filler again.

- **`D_801ED391`..`393`** are in symbol_addrs.txt as `defined:True`: splat
  otherwise numbers the odd addresses in undefined_syms_auto.txt, and that
  assignment overrides the definition (the first shift test caught it).

Verified from a clean split. Shift test (16 bytes at the head of the .data,
`SHIFT_DATA0=801EC900 SHIFT_DATA_END=801ED3C0`,
notes/stitchfree/shift_result_80145680.txt): all 20 symbols moved +16, 78 of
78 references followed, no non-relocation word changed; the five raw
address-like words are in the asset pack.
