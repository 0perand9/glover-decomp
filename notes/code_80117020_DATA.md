# code_80117020: the object's own data

| section | extent | evidence |
|---|---|---|
| `.data` | vram 0x801E66B0..0x801E66BC (ROM 0xE76B0..0xE76BC) | three words between linker debris: "ey_get@G$0A@" ends code_80114740's block below, and "f_it" (0x801E66BC) starts code_80118B70's. Only `D_801E66B4` (5) is referenced. `D_801E66B0` (0) and `D_801E66B8` (3) are UNKNOWN, each the smallest declaration that holds its place |
| `.bss` | vram 0x801F6DC0..0x801F7D2C | `ObjB D_801F6DC0`, `ObjB D_801F6E38[16]`, `ObjB D_801F7578[16]`, `ObjB D_801F7CB8`. Each array is exactly 0x740 = 16 x 0x74 bytes to the next name. All are globals on the ladder. 16-aligned behind code_80114740's last word (0x801F6DB0) |

include/variables.h declares none of the four (the header's "none"). Verified
from a clean split; no pins.

Shift test (`notes/stitchfree/shift_result_80117020.txt`): every symbol moved
and 36 of 36 references followed; no word that is not a relocation changed.
