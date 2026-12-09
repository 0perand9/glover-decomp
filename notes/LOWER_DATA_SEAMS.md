# The lower game objects' `.data`: seams by linker debris

Below 0x801E7750, `.data` is cut into objects by runs of linker debris:
fragments of mangled C++ library names ("streambuf_it", "har_traits@G",
"p@locale"). Debris lies only BETWEEN objects. The table lists every such run
from 0x801E5840 up. They were found by scanning for words that nothing
references and that hold three or more name characters, using the
reference table from `notes/stitchfree/xref.py` and a word dump of the ROM.

| debris | object below it ends | object above it starts | status |
|---|---|---|---|
| 0x801E66A4..0x801E66B0 "ey_get@G$0A@" | code_80114740 | 0x801E66B0 code_80117020 | **done** |
| 0x801E66BC "f_it" | code_80117020 (0x801E66B0..0x801E66BC) | 0x801E66C0 code_80118B70 | **done** |
| 0x801E6784..0x801E6790 "streambuf_it" | code_8011AB30 (0x801E6730..0x801E6784; flush against code_80118B70 on the 16-byte boundary, no debris) | 0x801E6790 code_8011C7F0 | **done** |
| 0x801E76A8..0x801E76B0 "AEXW4eve" | code_8011C7F0 | 0x801E76B0 code_8012ACC0 | **done** |
| 0x801E76B4..0x801E76C0 "@@Z.?_Clocpt" | code_8012ACC0 | 0x801E76C0 code_8012C2B0 | **done** |
| 0x801E76C8..0x801E76D0 "p@locale" | code_8012C2B0 | 0x801E76D0 code_8012C5E0 | **done** |
| 0x801E774C..0x801E7750 "ng@G" | code_8012C5E0 | 0x801E7750 code_801326F0 | **done** |
| 0x801E7754..0x801E7760 "har_traits@G" | code_801326F0 | 0x801E7760 code_801E7760 (no text) | **done** |
| 0x801EA9D4..0x801EA9E0 "V?$allocator" | code_801E7760 | 0x801EA9E0 code_80132940 | **done** |

Below 0x801E66A4 no debris was found down to 0x801E5840 (`asm/main`'s
`D_801E5840` memory map). The front end's state tables there, 0x801E5890..,
belong to code_8010E0D0..code_80114740 and hold function pointers as raw
words (0x801E59A8.. -> func_80112830, ...). Each must become `&func` before
anything can move. Their seams need the reference table and the 16-byte
alignment, as in STITCH_FREE.md step 1.

At the very bottom of `.data`, the tables at 0x801D41D0.. (the acos table
and its siblings) are referenced only by code_80147000, an object far above
in link order. Their position below everything the lower objects own is
unexplained, so they are not claimed.

## Status, 2026-12-09 (second round)

Every game object's `.data` from 0x801E5890 to code_80133E60 is now defined
in C: code_8010E0D0, 80110520, 80112830, 80114740 (notes/code_8010E0D0_DATA.md),
80117020, 80118B70, 8011AB30, 8011C7F0, 8012ACC0, 8012C2B0, 8012C5E0,
801326F0, the text-less 801E7760, 80132940 and the text-less 801EAB30. More
seams, found since:
- "@@8" at 0x801E659C (code_8010E0D0 | code_80110520);
- "amb" at 0x801E662D, mid-word (code_80112830 | code_80114740);
- "@A" + "AEXW4eve" from 0x801E76A6, mid-word (code_8011C7F0 | code_8012ACC0).

Debris that starts mid-word is a `bin` subsegment in `.data` order.

`.bss` is defined for code_80117020 and up. **Not yet:** the four front-end
objects' `.bss` (0x801F6040..0x801F6DB4). It has large unreferenced stretches
(0x1F0 bytes at 0x801F6140, the gaps around the u8 groups at 0x801F6330 and
0x801F63A8, 0x168 bytes at 0x801F6868, 0x10 at 0x801F6C78) that need sizing
per object. `D_801F6030` (u8, used only by code_80139D70) lies between
asm/main.s's block and code_8010E0D0's; its owner is not settled.

## 0x801EC7A0..0x801ED674 (was main_data_r18), mapped 2026-12-09

| debris | below | above | status |
|---|---|---|---|
| (none; flush on 16 behind code_80133E60) | | 0x801EC7A0 code_80139D70 | **done** (notes/code_80139D70_DATA.md) |
| "aits..llocator" 0x801EC7FC | code_80139D70 | 0x801EC810 code_801425D0 (code_8013FBC0 has no .data) | **done** |
| "00V?$ostream" 0x801EC8F4 | code_801425D0 | 0x801EC900 code_80145680 | not done |
| 0x801ED3C0 (0x1E6D3457, unreferenced; 16-aligned) | code_80145680 ends 0x801ED3C0 | 0x801ED3C0..0x801ED3E0: shared globals (0x801ED3C4 used by ~30 files, 0x801ED3C8/CC by code_8015C350, 0x801ED3D0 by ~12) that neither neighbour uses -- probably a text-less object; undecided | not done |
| (16-aligned) | | 0x801ED3E0..0x801ED3F4 code_80147000 | not done |
| "DD@Z..?do" 0x801ED3F8 | code_80147000 | 0x801ED400 code_8014A5C0 | not done |
| "@?$c" 0x801ED66C | code_8014A5C0 | 0x801ED670: code_80150110's word (data-high's, done) | |

code_80145680 (0x801EC900..0x801ED3C0) is the text renderer's data: two
glyph maps (`D_801EC908`, `D_801EC940`), width tables (`D_801EC994`,
`D_801ECA00`), glyph tables (`D_801ECAAC`, `D_801ECE0C`), two font
descriptors (`D_801ED324`, `D_801ED338`, declared s32 today) whose words are
RAW pointers into those tables (0x801EC908, 0x801ECAA4; 0x801EC940,
0x801ECE04 -- note 0x801ECAA4 and 0x801ECE04 are 8 bytes below the glyph
tables' names). It also has two raw .bss addresses (0x801ED380 = 0x8026A230,
0x801ED384 = 0x8026DE30) and two .doubles. Its types (Asset, GlyphEntry,
Sprite, the descriptor) have to be read against the code before definitions
can be written.

Any filler that starts 4 mod 8 and holds one of the .doubles at 0x801ED3A8/B0
needs a 4-byte peel (gas aligns .double against the section start).
