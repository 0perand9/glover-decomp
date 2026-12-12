# code_8011AB30: the object's own data

| section | extent | evidence |
|---|---|---|
| `.data` | vram 0x801E6730..0x801E6784 (ROM 0xE7730..0xE7784) | flush on the 16-byte boundary against code_80118B70 below; "streambuf_it" debris above |
| `.bss` | vram 0x801F7D40..0x801F7D8C | four Vec3fs, then scalars. `D_801F7D84` and `D_801F7D88` are also used by code_8012C5E0. 16-aligned, 4 bytes below code_8011C7F0's 0x801F7D90 |

**UNKNOWN in `.data`:**
- `s16 D_801E6750` (two zero bytes): without them, the s16 `D_801E6752`
  behind an f32 would sit at 0x801E6750.
- `f32 D_801E6760 = 4.0f`: an unreferenced word, typed by its bytes, as
  code_80133E60's `D_801EC790` is.

**Two statics in `.bss`:** `D_801F7D4C` and `D_801F7D64`. Each is a Vec3f at
4 mod 8 directly behind another Vec3f (`notes/BSS_ALIGNMENT.md`), and this
file alone uses them. The `.bss` is therefore defined above
`#include "variables.h"`. The header declares the nine globals (`var.py
check`: all).

The `Aud` base declaration mentioned in the file's header was not touched.

Verified from a clean split; no pins.

Shift test (`notes/stitchfree/shift_result_8011AB30.txt`): every symbol moved
and 82 of 82 references followed; no word that is not a relocation changed.
