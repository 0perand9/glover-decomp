# lzss.c: matching notes

Moved out of `src/game/lzss.c` in refactor step 2 (2026-12-10). The data
extents are in `notes/code_8012C2B0_DATA.md`.

## The object

vram 0x8012C2B0..0x8012C5E0 (0x330 bytes, 3 functions), -O0. Carved out of
the `main` blob (vram 0x8010C920..0x80139D70), which had no translation unit
before this; method and oracles in `notes/MAIN_CARVE.md`.

- rodata run 11, 0x801019A0..0x801019D0: the 0x24-byte rcsid pair plus 0xC
  and nothing else. The object emits no literals, so no rodata is claimed for
  it in glover.yaml.
- Lower boundary 0x8012C2B0: fill, the 0x03002E74 word described as cameo.c's
  upper seam. Corroborated by optimisation level.
- Upper boundary 0x8012C5E0: fill. jr $ra at 0x8012C5D0, delay slot
  0x8012C5D4, then 0x00000000 0x00000177 at 0x8012C5D8; the second is not an
  instruction. Corroborated by optimisation level.
- The object is -O0 and both neighbours are -O2, an independent proof of both
  seams. All three functions build a frame with `addu $fp, $sp, $zero`, and
  two spill their arguments to $fp-relative slots. (MATCHING_GUIDE warns that
  `sra $fp, $v0, 1` is an ordinary callee-saved use; the instruction here is
  the frame-pointer setup itself.)
- The raw split produced 9 symbols for the 3 functions, because -O0 reaches
  each loop's epilogue with an unconditional `j` and spimdisasm reads that as
  a function end. The merges are declared in linker_scripts/symbol_addrs.txt.

## Data

- `gLzssOut` is loaded with lw and stored through with sb: a `u8 *`.
  `gLzssOutCount` increments by 1 per byte written. Both are zero in the ROM.
- `gLzssWindowPos` is read with lh where it is a subscript and with lhu where
  it is only incremented: an s16. The ROM masks it with 0xFFF.
- All four are used by this file alone and are `static` (refactor step 2).
  Measured byte-identical: the two .bss statics keep their addresses (the
  0x1000-byte window is on 16 at 0x801F9690 either way; the s16 index aligns
  to 2 under both rules).

## lzssDecode

- `(len & 0xF0) * 16` is the ROM's own arithmetic. Written as
  `(len & 0xF0) << 4` the function is 133/135, the two missing words being the
  sll 16 / sra 16 pair that sign-extends the AND result from s16 to int. gcc
  2.7's build_binary_op gives LSHIFT_EXPR `result_type = type0` and marks its
  operands already converted, so a shift stays in the short type and needs no
  extension, while a multiply goes through the usual arithmetic conversions
  and emits one. `(s16)(len & 0xF0) << 4` is also 133/135. With the multiply:
  135/135.
- The inner `else` is likewise the ROM's: without it the dead `j` to the end
  of the outer then-branch at 0x8012C4A8 is not emitted and the guard's branch
  displacement is two words short.
