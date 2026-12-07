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

`notes/nearmiss/func_8014308C_premises_tested.c`.

## 6. code_80147000.c: the four pragmas are one problem, and it is rodata ownership

Not attempted this session; this is the plan, with the evidence that it is
the right one. `src/code_80147000.c` does not own its rodata (run 22, ROM
0x7160..0x7434): every constant is an `extern` into `main_rdata2a1`. Its four
remaining functions (`func_80147260` 85/87, `func_80147704` 180/259,
`func_801489F0` 66/147, `func_8014A040` 257/264) all stall on FP register
allocation, and all four near-miss files write inlined helpers out by hand
against per-instance externs. The ROM says the original did neither:

* **The helpers were real inline functions.** `func_80147114`'s five-entry
  pool (1.000001, -1.000001, 1.0 as doubles, then 10000.0f, 20000.0f) appears
  seven times in the run: once for the function itself (0x80106194) and once
  per expansion at 0x8010622C, 0x8010624C, 0x8010626C (`func_80147B10`),
  0x8010628C, 0x801062AC, 0x801062CC (`func_80148000`). `"ACOSBETTER"` at
  0x801061B4 is referenced by `func_80147260`, `func_80147704` and
  `func_801489F0`: one string, one copy, three users, which is
  `func_80147260`'s diagnostic expanded into the other two. (`"\n%f\n"` and
  `"ACOS"` the same way for `func_80147114`, five users.)
* **The constants were literals.** Inside `func_80147704` the expanded copy
  of `func_80147260` tests its argument against 1.0 with `c.lt.s $f22,$f20`
  at 0x80147884, and `$f22` is the 1.0 the CALLER loaded at 0x8014784C for
  `1.0f + cosom` (D_80106208). An inline's `x > 1.0f` and the caller's
  `1.0f + cosom` are one CONST_DOUBLE to cse; two externs are two loads. So
  the pool entries are the assembler's, one per `li.s` that survived cse,
  which is also why they are not deduplicated.

A hand-expanded body differs from an expanded inline in exactly the things
these four are stuck on: `expand_inline_function` gives every parameter and
the return value a pseudo of its own, which changes reference counts and
live ranges for local-alloc and global-alloc. And a literal is a
CONST_DOUBLE where an extern is a MEM (the `func_8014E8B4` precedent in
glover.yaml: 76/80 with `extern const`, 80/80 with literals).

**Ownership can be taken in stages, in address order.** An object has one
contiguous `.rodata`, emitted in function order; functions that still use
externs emit nothing. So `[0x7160, .rodata, code_80147000]` can end at any
function boundary of the pool, with the rest left as a `rodata` blob:

    0x80106160  the "$Revision:" pair                       (two #ident lines)
    0x80106184  func_80147114   "\n%f\n" "ACOS", then its five constants
    0x801061B4  func_80147260   "ACOSBETTER", 1.0f -1.0f 10000.0 10000.0f 20000.0f
    0x801061D8  func_801473F8   40000.0f
    0x801061DC  func_80147460   ... 0x80106204
    0x80106208  func_80147704   ... 0x8010622C
    0x8010622C  func_80147B10   (three expansions of func_80147114) ...

Stage 1 is the first four rows plus `func_80147460`: three matched functions
respelled with literals, `func_80147260` either landed or kept as a pragma
whose literals splat migrates (it is their only referent bar the shared
string, which needs a `function_owner`). That is enough to try
`func_80147704` as `func_80147260` expanded inline, which no earlier attempt
could build. The doubles at 4 mod 8 (0x80106194 and friends) are the period
assembler's pool, which fixup_asm reproduces for `li.d`; type any that stay
in a pragma's `.s` as f32 pairs so spimdisasm writes no `.align 3`.

One measurement already made toward it: declaring `func_80147260` `__inline`
does not change its own out-of-line code (85/87 either way), so its two
words are not explained by the inlining alone.
