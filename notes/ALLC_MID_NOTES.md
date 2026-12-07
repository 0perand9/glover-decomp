# feat/allc-mid -- session notes (2026-12-07)

What this branch found that is not already written at the site where it
applies. Everything here was measured in this worktree; where something is an
inference it says so.

## 1. A pool that ends off a word boundary: `pad`, not a blob in the .c

HANDOFF ("Carving a TU: the traps") says a separate `rodata` subsegment
cannot supply the 1-3 filler bytes behind an SDK object whose pool ends off a
word, and that the bytes therefore have to ride inside the owning `.c` as an
unreferenced `GLOBAL_ASM` blob. The first half is true (spimdisasm works in
whole words). The second is not the only way: splat has a `pad` segment type,
which it writes into the linker script as `. += N;` directly behind the
preceding entry of the same section.

    - [0xD610, .rodata, libaudio/save]          # cc1's 11 bytes
    - [0xD61B, pad, pad_rodata_D61B]            # ". += 0x1"
    - [0xD61C, rodata, main_rdata2c2_savez]     # the 4 stale bytes, word-aligned

Used for `libaudio/save.c`, `io/sirawwrite.c`, `io/epirawread.c`. Where the
filler is all zeros up to the 16-byte line (`libaudio/synthesizer.c`,
`libaudio/drvrnew.c`) the object's own `--pad-rodata16` does it. Where the
pool already ends on a word (`libc/xprintf.c`) a plain `rodata` blob does.
None of the five `.c` files carries foreign bytes any more.

A `.rodata` sibling is emitted in yaml order, not at its object's text
position: `libgcc/udivmoddi4.c`'s table sits at ROM 0xD070, far below the
gu/ runs, while its text is the last function but one in the image, and it
links where the yaml lists it.

## 2. `lp->fc >> 1` was `(lp->fc * SCALE) >> 15`: there is no SDK compiler gap

`notes/LIBAUDIO.md` has the correction in place. For the record of method:
the expression had been read back off the ROM's two instructions (`lh`,
`sra 1`), and six spellings of *that* expression were then tried under six
compilers. The ROM's instructions are what combine leaves of a multiply by
2^14 followed by a shift by 15, when the operand is still the sign-extended
load. `tools/MATCHING_GUIDE.md` ("What belongs in fixup_asm, and what does
not") still says the gap is evidence that `cc1-sn0001` is not the SDK's
compiler; it is not, and that paragraph should be corrected by whoever owns
`tools/`. No other compiler was needed and none was adopted.

## 3. libgcc: the multiply template dates the library

`__udivmoddi4` is 399/399 only with the three-instruction `umul_ppmm`
template (`multu` / `mflo` / `mfhi` in the asm string). gcc 2.7.2.3's
`longlong.h` has the bare `multu` with `=l`/`=h` outputs, which is 396/399
here (the compiler places the two moves itself, around an `sltu`). Together
with `__udivdi3` *calling* the worker (2.7.2.3 makes it `static inline` inside
each helper) this says the SN libgcc was built from an older libgcc2.c /
longlong.h than the 2.7.2.3 tree in `oldgcc/`.

## 4. func_8014B8F8: an assembler-layer difference, with a rule proposed

`notes/fixup_asm-hilo-label.patch` and
`notes/nearmiss/func_8014B8F8_166of166_NEEDS_fixup_hilo_label.c`. Short form:
the 2-byte linked residual is where the assembler puts its own HI/LO hazard
nop relative to a label, not anything cc1 decides. Needs the owner's eye on
`tools/fixup_asm.py`, and a decision on how `Spr`'s last 0x14 bytes are
declared in `include/structs.h`.

## 5. func_8014308C: four measured facts, see the near-miss file

`notes/nearmiss/func_8014308C_premises_tested.c`. (Landed since, on
feat/allc-mid2; that file is gone and `notes/ALLC_MID2_NOTES.md` section 2
says which of the four facts held.)

## 6. code_80147000.c: DONE -- the object owns its rodata, is built -O3, and has no pragma

The plan that stood here was executed (commits `2534e84` and the one after
it). What it turned out to be, in the order it was found:

* **Ownership cost nothing.** All 53 matched functions are byte-identical with
  their 82 `extern` constants written as literals, bar `func_801496C8` (below).
  The pool is the period assembler's, function-ordered, and fixup_asm's
  `li.s`/`li.d` pooling reproduces it, 4-mod-8 doubles included.
* **The object is `-O3`, not `-O2`.** The four stuck functions were all
  hand-expanded copies of earlier functions. Written as plain calls and
  compiled `-O3` (`-finline-functions`) the compiler expands them itself and
  every register is the ROM's. The evidence that it is the flag and not nine
  `inline` keywords is in the file's header: the ROM's six intra-object
  `jal`s all go to a function defined *after* its caller or over cc1's size
  limit, and every earlier, smaller function is expanded at every use (nine
  callees, twenty-two sites). **Worth checking in every other `-O2` game
  object**: an intra-object `jal` to a small function defined earlier in the
  same file says `-O2`; none at all, with bodies repeated, says `-O3`.
* **A hand-expanded copy is not the same RTL as an expansion.** The inliner
  gives every parameter and return value a pseudo of its own. That was the
  whole residual of `func_8014A040` (257/264 -> 264/264) and
  `func_801489F0` (66/147 -> 147/147).
* **A value read through two externs can hide a wrong statement.**
  `func_801496C8` was 23/23 as `if (a > 2pi) a -= 2pi; ...` only because the
  two 2pi's were two symbols; as one literal cse shares them (20 words). The
  ROM's two loads need the first step to be a conditional expression.
* **`func_80147260`'s two words were a spelling, not the allocator.** The
  note on record had a byte-exact body that needed a `do { } while (0)` to
  weight a reference count, correctly withheld. The second table lookup
  re-seats the pointer (`t = D_801D41D0; t += i + 10000; b = *t;`), the first
  lookup's own statements, and the registers fall out. And the fraction is a
  variable of its own, which only the expansion inside `func_80147704` shows.
* **`func_80147704`'s first block** (stuck on eight FP saves for twelve) is
  four variables each assigned twice. A value in a callee-saved register that
  is not tied to its own square is a multi-set pseudo.

## 7. `-O3` is probably the flag of every optimised game object, not of one file

Measured after section 6, on the three other game files in this branch's
scope, as they stand on this branch (each still has pragmas; the C functions
are what is compared, function by function at its ROM address, plus the
object's `.text` size):

| file | `-O2`, as committed | `-O3`, as committed | `-O3`, every `__inline` / `static __inline` keyword deleted |
|---|---|---|---|
| `code_8015C350.c` (7 keywords) | identical | identical | **identical**, `.text` 11872 both |
| `code_801425D0.c` (1, `static`) | identical | identical | **identical**, `.text` 8072 both |
| `code_8014A5C0.c` (3, one `static`) | identical | identical | **identical**, `.text` 19356 both |
| `code_80162BE0.c` (none) | identical | identical | -- |

So every `inline` keyword in those files is doing by hand what
`-finline-functions` does unasked, and placing it exactly where the
compiler's own rule (defined earlier in the file, under the size limit, not
the function itself) would. `notes/code_80147000/intra_object_calls.py LO HI`
lists an object's calls into itself with the callee's size and whether it is
defined ahead of the caller; in `code_8015C350` the five calls to a small
earlier function are to `func_8015CA7C` and `func_801626EC` (both call
themselves) and `func_8015CD4C`, and `-O3` leaves all five as calls.

What this is and is not: it is **not** a proof for those three files (both
flag settings give the same bytes for what is matched so far), and nothing
in them was changed. It is a strong prior for whoever writes their remaining
functions: **a body of an earlier function repeated inside a later one is a
plain call in the source**, and a hand-expanded copy will sit a few words
off for the reason `func_8014A040` did. If the owner takes `-O3` as the
project's flag, the keywords can go (measured byte-neutral above) and the
"non-static `__inline` gives you both copies" entry in MATCHING_GUIDE.md
becomes "the compiler did it".
