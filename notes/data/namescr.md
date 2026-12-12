# code_80118B70: the object's own data

| section | extent | evidence |
|---|---|---|
| `.data` | vram 0x801E66C0..0x801E6730 (ROM 0xE76C0..0xE7730) | 16-aligned behind "f_it" debris. The upper seam has no debris: it is the 16-byte boundary at 0x801E6730, where code_8011AB30's references begin, and the two objects' references do not overlap |
| `.bss` | vram 0x801F7D34..0x801F7D38 | `u32 D_801F7D34`, the only word it references. The 8 bytes from code_80117020's end (0x801F7D2C) up to it are referenced by nothing and are not claimed |

Contents of `.data`, in order:
- the name-entry alphabet `"ABCDEFGHIJKLMNOPQRSTUVWXYZ!?:-1234567890'.,*@ @$@\243"`;
- three one-glyph strings `"\202"`, `"\201"`, `"\200"`;
- `u8 D_801E6700[4]`, the name bytes (three are used, four are cleared);
- the screen's u32/s32 parameters;
- an UNKNOWN word holding -30 (`D_801E6728`);
- `s32 D_801E672C`.

Pins: `symbol_addrs.txt` gives `D_801E66FC`, `D_801E6700` and `D_801E672C`
sizes, so that splat stops writing `D_801E66FF`, `D_801E6701`, `D_801E6702`
and `D_801E672F` as numbers. All four are C relocations against those
symbols plus an addend (0x801E66FF is `D_801E6700[-1]`).

Verified from a clean split.

Shift test (`notes/stitchfree/shift_result_80118B70.txt`): every symbol moved
and 97 of 97 references followed; no word that is not a relocation changed.
