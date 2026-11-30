# code_80133E60 — working notes

Run 17's object, vram `[0x80133E60, 0x80139C34)`, nine functions, `-O0 -G0`.
It is the controller layer (start-up, per-frame read, the per-port state
array `D_801FAA90`) and the camera's per-frame control function
`func_801366E8` with its helpers.

| function | insns | state |
|---|---|---|
| func_80133E60 | 135 | C |
| func_8013407C | 1339 | pragma |
| func_80135568 | 937 | pragma |
| func_8013640C | 49 | C |
| func_801364D0 | 134 | C |
| func_801366E8 | 3209 | pragma (the target) |
| func_8013990C | 56 | C |
| func_801399EC | 56 | C |
| func_80139ACC | 90 | C |

## Tools (scratch, under /tmp/opencode/fn-801366E8/; copies in notes/code_80133E60/)

- `cc0.sh cand.c out.o [-da]` — strip pragmas, cpp, `cc1-sn0001 -O0 -G0`,
  fixup_asm, `as -O1`: the Makefile's commands for this object.
- `cmp0.py out.o func_X` — relocation-aware comparison against the ROM. Like
  `notes/code_8010E0D0/rcmp.py`, plus: a load from the object's own pool is
  compared by the pooled VALUE against the value the ROM loads at that
  instruction (so a wrong constant, or a float where the ROM has a double, is
  a mismatch and not a masked relocation); local `j` targets are compared
  function-relative; prints the positional prefix (first differing address)
  and a difflib-aligned score with the differing hunks.

## Rodata

The run is the period assembler's `li.s`/`li.d` pool, nothing else. At `-O0`
cc1 emits `li.s $f0,2.0e-3` / `li.d $f2,5.0e-1` exactly as at `-O2`, and
`tools/fixup_asm.py` pools them per function in first-use order with no
alignment; `0.0f` is never pooled (`mtc1 $zero`). So constants are written
as plain literals and the ROM's pool order is the order of the loads in the
text. Whether a constant is a float or a double is visible in the pool (4
bytes against 8) and in the code (`cvt.d.s` on the other operand).

Carve: `[0x6940, .rodata, code_80133E60]`, cut at the pair; the non-zero fill
word at 0x6B9C in its own subsegment; two 4-mod-8 cuts in `symbol_addrs.txt`
(0x80105968 | 0x8010596C and 0x80105B88 | 0x80105B8C).

## A trap this object hit: a seam "branching" into it

`asm/main_seam_80132934.s` is twelve bytes of SN debris whose first word
spimdisasm reads as `bltz $zero, .L80133F14`, a label inside
`func_80133E60`. The link broke with `undefined reference to .L80133F14` the
moment that function became C. `linker_scripts/hardcoded_syms.txt` now
defines the name at its address. Anyone landing the first function of an
object should grep the seams for labels into it first:

    grep -rn '\.L8013[3-9]' asm --include='*.s' | grep -v nonmatchings

## -O0 findings (reusable)

- `(&a->unk58)->x` against `a->unk58.x`. The ROM forms `a + 0x58` in a
  register and loads `0x0`/`0x8` off it; the plain member access folds the
  offset into the load. Only a pointer expression gives the ROM's shape, so
  the source took the vector's address (macro or cast). func_80139ACC, eight
  sites.
- `x = x * k` forms the address twice (store, then load); the ROM does.
- `if (c) return 1; else return 0;` leaves a second, unreachable `j` to the
  epilogue behind the first return (the if/else's own jump over the else
  part). Without the `else` it is not there.
- A `u8` parameter gets a byte slot of its own in the frame (`sb` at
  0x0($fp), read back with `lbu`), not its home slot in the caller's
  argument area.
- `k * MIN(MAX(lo, x), hi)` in double: fold distributes the product over the
  conditional and the shared operand is saved in a call-saved FP register
  ($f20) across the tests, with no call in sight. So a saved `$f2x` at `-O0`
  does not need a call: a SAVE_EXPR whose value crosses a branch gets one.
- An unused local still takes its slot. func_80133E60's frame is 8 bytes
  larger than the locals it touches.
- At `-O0` `sqrtf()` is a plain `jal`: no inline `sqrt.s`.

## Types this object establishes (evidence at the declarations in the .c)

- `Pad190` (`D_801FAA90[]`, 0x190 a port): `s32 unk0E0[14]` at +0xE0
  (func_80133E60 indexes it, 0x80133F60..0x80133F84), `s32 unk118` behind it
  (0x80134008). `u8` at +0x1A, +0x1B, +0x1D, +0x36, +0x37, +0x39.
- `Camera` (0x8028F9C8): `s32` at +0x17C (0x80136684), inside what
  src/code_80162BE0.c carries as `u8 unk178[0x10]`.
- `OSContStatus D_801FAA08[]`: the `lbu` at +3 off a 4-byte stride
  (0x80133FC4).
