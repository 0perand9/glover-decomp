# code_8012ACC0: the object's own data

`src/code_8012ACC0.c` (-O2, 10 functions, all C). Its run-10 `.rodata` was
already the object's.

| section | extent | evidence |
|---|---|---|
| `.data` | vram 0x801E76B0..0x801E76B4 (ROM 0xE86B0..0xE86B4) | one word, `Joint *D_801E76B0 = 0`, with linker debris on both sides: "AEXW4eve" (0x801E76A8..0x801E76B0) ends code_8011C7F0's block, and "@@Z.?_Clocpt" (0x801E76B4..0x801E76C0) starts code_8012C2B0's. Debris lies only between objects, and this is the only object with text between those two, so the word is its whole `.data`. Its own code does not use it; code_8011C7F0 and code_80182090 do |
| `.bss` | vram 0x801F95C0..0x801F968C | `Vec3f *D_801F95C0`, `*D_801F95C4` (this file); `Joint D_801F95C8`, `D_801F95F0` (code_80139D70, code_80182090); `Vec3f D_801F9618` (this file); `SeqList D_801F9628` (six files). Below it, code_8011C7F0's last object is the 0x74-byte ObjB `D_801F9548`, which ends at 0x801F95BC, so the block starts on the 16-byte boundary behind it. Above, 4 unreferenced bytes up to code_8012C2B0's 0x801F9690 |

**Alignment.** The second Joint (0x801F95F0), the Vec3f (0x801F9618) and
the SeqList (0x801F9628) each sit on 8, directly behind an end at 4 mod 8.
That is the ladder for globals (`notes/BSS_ALIGNMENT.md`), and it is half of
the evidence for the split rule. All six are global; nothing here shows a
`static`.

**Respelled.** code_80139D70 declared the two Joints as `Vec3f` and
copied them whole. It now reads `.unk00`, the Joint's first member at the
same address; byte-identical.

**Header.** All six are in include/variables.h in order (`var.py check`
passes).

Verified from a clean split; no pins in either extent.

Shift test (`notes/stitchfree/shift_result_8012ACC0.txt`): 3,951 of 3,951
symbols moved and 59 of 59 references followed. No raw word holds an
address in either extent.
