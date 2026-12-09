# code_8012C2B0: the LZSS decompressor's data

| section | extent | evidence |
|---|---|---|
| `.data` | vram 0x801E76C0..0x801E76C8 (ROM 0xE86C0..0xE86C8) | two zero words, `u8 *D_801E76C0` and `s32 D_801E76C4`, referenced only by func_8012C32C and func_8012C3BC. Linker debris on both sides: "@@Z.?_Clocpt" (0x801E76B4..0x801E76C0) below and "p@locale" (0x801E76C8..0x801E76D0) above |
| `.bss` | vram 0x801F9690..0x801FA692 | `u8 D_801F9690[0x1000]` (the window) and `s16 D_801FA690` (its index), referenced only by the same two functions. 16-aligned at 0x801F9690; the last address below that anything references is 0x801F9688 (code_8012ACC0 and others). 14 bytes above it are unreferenced, up to code_8012C5E0's 0x801FA6A0 |
| `.rodata` | ROM 0x29A0..0x29C4 (run 11) | the bare `$Revision:` pair, two `#ident` lines; the object has no literals. It is the only pair between code_8012ACC0's (0x2890) and code_8012C5E0's run 12 (0x29D0), and this is the only object with text between them. 4 bytes of debris below it ("\n\0\1\2") and 12 above stay in the blobs |

Verified from a clean split. No pins in either extent.

Shift test (`notes/stitchfree/shift_result_8012C2B0.txt`): 4087 of 4087
symbols moved and 16 of 16 references followed. The remaining raw hits are
unaligned bytes and coincidences in the asset pack.
