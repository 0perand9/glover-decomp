# The lower game objects' `.data`: seams by linker debris

Below 0x801E7750, `.data` is cut into objects by runs of linker debris:
fragments of mangled C++ library names ("streambuf_it", "har_traits@G",
"p@locale"). Debris lies only BETWEEN objects. The table lists every such run
from 0x801E5840 up. They were found by scanning for words that nothing
references and that hold three or more name characters, using the
reference table from `notes/stitchfree/xref.py` and a word dump of the ROM.

| debris | object below it ends | object above it starts | status |
|---|---|---|---|
| 0x801E66A4..0x801E66B0 "ey_get@G$0A@" | code_80114740 | 0x801E66B0 code_80117020 | not done |
| 0x801E66BC "f_it" | code_80117020 (0x801E66B0..0x801E66BC) | 0x801E66C0 code_80118B70 | not done |
| 0x801E6784..0x801E6790 "streambuf_it" | code_8011AB30 (0x801E6730 is its first referenced word) | 0x801E6790 code_8011C7F0 | not done; code_80118B70 / code_8011AB30 seam between 0x801E66C0 and 0x801E6730 not found yet (no debris) |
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
