# code_8011C7F0: the object's own data

`src/code_8011C7F0.c` (the in-game layer: 0xE4C8 bytes of text, all C). Its
`.rodata` (run 9) was already the object's.

| section | extent | lower boundary | upper boundary |
|---|---|---|---|
| `.data` | vram 0x801E6790..0x801E76A6 (ROM 0xE7790..0xE86A6) | 16-aligned behind "streambuf_it" debris (0x801E6784), which ends code_8011AB30's block | "@AAEXW4eve" debris from 0x801E76A6 to code_8012ACC0's word at 0x801E76B0 |
| `.bss` | vram 0x801F7D90..0x801F95BC | 16-aligned behind code_8011AB30's last referenced word (0x801F7D88) | 4 bytes below code_8012ACC0's 16-aligned 0x801F95C0 |

## `.data`

About a hundred definitions in the ROM's order, generated from the ROM:
- the best times and their defaults (`LevelBest[32]` x2);
- the 48 levels (`Level`);
- the seven worlds (`World`);
- the captions (`Caption[9]`);
- the difficulties (`Difficulty[3]`);
- the state record `D_801E7530` (`Unk801E7530[1]`);
- the scalars.

Points of note:
- **Level names hold bytes after their NUL** ("50%", "90%" at +0x18 in
  most). The ROM has them, so the initialisers spell them, with the NULs
  written out.
- **A raw pointer.** 0x801E7528 held 0x801E7480, the address of the
  0x80-byte buffer `D_801E7480`. It is now `u8 *D_801E7528 = D_801E7480;`,
  a relocation.
- **UNKNOWN pieces** (nothing references them; each is the smallest
  declaration that holds the next address): `D_801E7438` (s32 1, behind the
  worlds); `D_801E750C..D_801E752C` (0x24 bytes behind the difficulties:
  zeros, 8, 8, 4, 4, 0x80, 2, &D_801E7480, 0; they read like a descriptor
  of that buffer, but no code shows its shape); `D_801E759C`, `D_801E75C8`,
  `D_801E75CC`, `D_801E769C` (one word each).
- **`D_801E76A0` is `u8[3]`, not `Rgb`.** The 8-byte Rgb would overlap the
  s16 `D_801E76A4`; the three bytes are read as r, g, b. If the shared-types
  branch wants a named 3-byte colour type, this is the variable.
- **`D_801E6850` is `LevelBest[]`** in include/variables.h (it was an
  anonymous struct of the same layout, waiting for LevelBest to reach
  structs.h).
- **code_80139D70's ten row names** (`D_801E67AE` etc., five records =
  0x1E bytes each) are now spelled `D_801E6790 + 0x1E * k` and
  `(u8 *)D_801E6850 + 0x1E * k`; byte-identical.
- **`D_801E7544`**, the message buffer at +0x14 of the state record that
  code_8011C7F0 and code_80150110 sprintf into, is now
  `D_801E7544 = D_801E7530 + 0x14` in hardcoded_syms.txt. Unk801E7530 calls
  those 0x40 bytes `pad14`. **Needs a type change (listed for
  feat/shared-types):** a `char` member there would let the line go.
- **`D_801E7462`** is used only by code_80165340 but lies in this block, so
  it is defined here.
- **Pins.** The three pause-menu bytes `D_801E7665..67`, which
  hardcoded_syms.txt set to numbers, are now definitions. In
  symbol_addrs.txt, seven odd-address variables are marked `defined:True`
  and nine arrays and records are given a `size:`. After a clean split,
  nothing in the extent is pinned.
- **The debris above starts at 0x801E76A6, not on a word.** A `data`
  subsegment cannot start there, so it is a `bin` in `.data` order
  (`main_data_r9d`), as `main_rdata1b_r12z` is in `.rodata`.

## `.bss`

57 definitions. The layout fits the alignment rule exactly, with eight
statics and three UNKNOWN pieces, and ends at 0x801F95BC.

**The rule, revised: statics align at most to 4.** `TextEntry
*D_801F8414[2]` is eight bytes that the code needs as one aggregate (the
note at its old declaration explains why: cse). It sits at 4 mod 8, directly
behind a Vec3f. "Largest power of two dividing the size, at most 8" would put
it on 8, so the cap is 4. Three s32 arrays whose sizes are multiples of 8
(`D_801F7DCC[14]`, `D_801F7E0C[14][3]`, `D_801F7EB4[48]`) and the 0x1C-byte
`SfxSlot D_801F842C` are at 4 mod 8 likewise. code_8012C5E0 is unchanged
under the revision. Per the owner's ruling, a third object refining the
rule is recorded here and in notes/BSS_ALIGNMENT.md.

**The eight statics:** `D_801F7DCC`, `D_801F7E0C`, `D_801F7EB4`,
`D_801F83E4`, `D_801F83FC`, `D_801F8414`, `D_801F842C`, `D_801F846C`. Each
is at 4 mod 8 directly behind the previous object's end, and each is used by
this file alone.

**UNKNOWN pieces:**
- `D_801F83DC`: 4 bytes in front of the f32 `D_801F83E0`;
- `D_801F8461..63`: three bytes between the u8 `D_801F8460` and the u8
  `D_801F8464`;
- `D_801F8490[0x740]`: exactly sixteen ObjBs' worth, in front of the ObjB
  array `D_801F8BD0[11]`.

**Position-only ownership:** `ObjB D_801F9208`. Lower files use it
(code_8010E0D0, 80110520, 80112830, 80114740, 80118B70) and this one never
does, but it lies among this file's ObjBs.

**Order.** The block is defined at the top of the file, above
`#include "variables.h"` and above every other declaration of these names,
because statics cannot be pre-declared in a header and the `.bss` order is
first-declaration order. The file-local `Slide` type moved up with it,
unchanged. include/variables.h declares none of this file's `.bss`.

Verified from a clean split; no pins in either extent.

## Shift test

`notes/stitchfree/shift_result_8011C7F0.txt`. With 16 bytes pushed in at
the head of each section:
- 3,494 of 3,494 symbols moved, including `D_801E7544`, the offset name;
- 1,539 of 1,539 references followed;
- no word that is not a relocation changed.

The raw word-aligned hits are one in the boot code (ROM 0xE38) and the rest
in the asset pack, all coincidences.

## Later: the message buffer named

`Unk801E7530`'s 0x40 bytes at +0x14 are now `char unk14[0x40]`, a message
line: code_8011C7F0 draws it and code_80150110 sprintf's into it. Both files
spell `D_801E7530[0].unk14`. The `D_801E7544` name is gone from
include/variables.h, and its line is gone from hardcoded_syms.txt. `make
verify` is byte-identical. objcheck reports func_80122D90 as changed, but
only the relocation's form differs: it is now against `D_801E7530` with
+0x14 in the `addiu`, where before it was against a linker-script name.

`D_801E76A0` stays `u8[3]`: include/structs.h has no 3-byte colour type.
