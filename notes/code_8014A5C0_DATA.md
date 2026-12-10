# code_8014A5C0: the object's .data

`.data` vram 0x801ED400..0x801ED66C (ROM 0xEE400..0xEE66C), in the ROM's
order, between the debris "DD@Z..?do" (0x801ED3F8, with the word
0xFFFFFFFF in front of it at 0x801ED3F4, both in `main_data_r20e`) and
"@?$c" (0x801ED66C, `main_data_r20f`). Above that is code_80150110's word at
0x801ED670.

- **`D_801ED400`, the `Fog`** (colour 0x00/0x51/0xB3, enable 0xFF, range
  995..1000), used by nine files. `D_801ED408` (u8), the pause flag.
- **`D_801ED40C`, `u8[8][4]`**: an RGBA per `D_801E7530[0].unk01`.
  code_80182090 reads the colour; code_801B4010 reads the alpha of [6] (it
  was `D_801ED427`, now spelled `D_801ED40C[6][3]`, byte-neutral).
- **Eight display lists**, 0x801ED430..0x801ED628, written as words with the
  Fast3D macro beside each (the code_801425D0 style). Seven are referenced
  here; `D_801ED608` (pipe sync, 1-cycle, pipe sync, end; the twin of
  `D_801ED5E8`, which selects 2-cycle) is referenced by nothing. They were
  `u8[]` / `Gfx[]` externs. The two combine modes are not decoded.
- **The rest**: `D_801ED628` (a counter), three `TextEntry *` that
  code_8012ACC0 sets, `D_801ED638`, then func_8014D66C's settings
  (`640`..`65A`) and func_8014ED9C's floats (`65C`..`668`).
- **UNKNOWN**: a zero word at 0x801ED42C (behind the table; it is not known
  whether the table has a ninth entry) and the word 0x00FA0000 at
  0x801ED63C. Two bytes behind `D_801ED650` are the compiler's padding
  before an f32.

Spellings:
- code_80139D70 read the fog colour and enable as `u8 D_801ED400..403`; it
  now uses the `Fog` members (byte-neutral, -O0).
- code_8014A5C0's own `D_801ED404[1] - D_801ED404[0]` is now
  `D_801ED400.max - D_801ED400.min` (byte-neutral).
- **`D_801ED403` stays** in code_8014A5C0 (include/variables.h) and is
  `D_801ED403 = D_801ED400 + 3` in hardcoded_syms.txt, a debt of this file.
  As `D_801ED400.enable` its -O2 cc1 keeps the address in `$s0` across
  func_8014BB90's calls; the ROM loads the symbol at each use (measured).
- symbol_addrs.txt: `D_801ED65A` `defined:True` (2 mod 4), and `size:` for
  `D_801ED400` (0x8) and `D_801ED40C` (0x20), so that splat does not write
  the bytes inside them (401..403, 406, 40D, 40E, 427) as numbers in
  undefined_syms_auto.txt.

-G 0 for gas (Makefile); cc1 already had -G0. Verified from a clean split.

Shift test (`SHIFT_DATA0=801ED400 SHIFT_DATA_END=801ED66C`,
notes/stitchfree/shift_result_8014A5C0.txt): every symbol moved +16
(`D_801ED403` as an offset), 184 of 184 references followed, no raw word
holds an address of the block.
