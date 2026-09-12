# `func_80181DC8` — 103/127, blocked on FP register allocation

> **Moved since this was written.** The TU was split at `0x80182090`;
> this function now lives in `src/code_80180A80.c`, the lower object,
> and its asm under `asm/nonmatchings/code_80180A80/`. See the third
> session at the bottom of this file.

`src/code_80181A40.c`, `-O2 -G0`, 127 instructions, leaf function with no
stack frame. Candidate: `func_80181DC8_103of127.c`.

## What it is

A per-channel colour adjustment on three `u8`s passed by pointer. It reads
all three bytes first, computes each new value, then writes all three back.
Channels 1 and 3 divide (darken), channel 2 multiplies (brighten):

```c
void func_80181DC8(u8 *arg0, u8 *arg1, u8 *arg2) {
    u8 r = *arg0, g = *arg1, b = *arg2;
    f32 t;

    t = r; t = t / ((1.0f - t * (1.0f / 255.0f)) * 0.086 + 1.0);
    if (t > 255.0f) t = 255.0f;
    r = t;
    t = g; t = (1.0f - t * (1.0f / 255.0f)) * 0.04 * t + t;
    if (t > 255.0f) t = 255.0f;
    g = t;
    t = b; t = t / ((1.0f - t * (1.0f / 255.0f)) * 0.06 + 1.0);
    if (t > 255.0f) t = 255.0f;
    b = t;

    *arg0 = r; *arg1 = g; *arg2 = b;
}
```

## The constant pool was mislabelled by splat, and is now decoded

`asm/nonmatchings/code_80181A40/func_80181DC8.s` shows five `.double`s with
absurd values (`-6.01517e-215`, `-8.679e+209`, `0.00781250185…`). They are
splat mis-framing the pool: the doubles sit at **4-byte-aligned** addresses,
which per the guide means the *assembler* pooled them from `li.d` macros
(cc1 always 8-aligns its own). Reframed, the 17-entry pool at
`0x80108B44`–`0x80108B9B` is, in first-use order:

| addr | type | value | addr | type | value |
|---|---|---|---|---|---|
| B44 | f32 | `1.0f/255.0f` | B74 | f32 | `255.0f` |
| B48 | f32 | `1.0f` | B78 | f32 | `2147483648.0f` |
| B4C | f64 | `0.086` | B7C | f32 | `1.0f/255.0f` |
| B54 | f64 | `1.0` | B80 | f32 | `1.0f` |
| B5C | f32 | `255.0f` | B84 | f64 | `0.06` |
| B60 | f32 | `2147483648.0f` | B8C | f64 | `1.0` |
| B64 | f32 | `1.0f/255.0f` | B94 | f32 | `255.0f` |
| B68 | f32 | `1.0f` | B98 | f32 | `2147483648.0f` |
| B6C | f64 | `0.04` | | | |

All clean decimals. The three `2147483648.0f` are **compiler-generated**, not
source constants — they are gcc's float→unsigned conversion
(`if (f >= 2^31) { (s32)(f - 2^31) | 0x80000000 } else { (s32)f }`), emitted
because each result is assigned to a `u8`. The 17 entries match the emitted
`li.s`/`li.d` macros one for one, which is the claim `MATCHING_GUIDE.md`
already makes about this function.

Undeduplicated repeats (three `1.0f/255.0f`, three `255.0f`, three `1.0f`,
two `1.0`) confirm assembler pooling, so the C writes plain literals.

## What is left

All 127 instructions are correct in opcode, operand order, GPR and sequence.
**The only 24 differences are FP register numbers.** For example, channel 1:

```
ROM   li.s $f6,1/255 ; mul.s $f6,$f4,$f6 ; sub.s $f6,$f0,$f6 ; cvt.d.s $f0,$f6
ours  li.s $f2,1/255 ; mul.s $f2,$f4,$f2 ; sub.s $f0,$f0,$f2 ; cvt.d.s $f0,$f0
```

The ROM keeps the float chain in `$f6` — a register our build never uses —
and later reuses `$f4` for `(double)t` (`cvt.d.s $f4,$f4`) where we take
`$f2`. Everything downstream is a consequence of that one choice.

This is not the "pool ownership" case from `MATCHING_GUIDE.md`: cc1 already
emits `li.s`/`li.d` macros (CONST_DOUBLE), the same form the ROM's pool was
built from, so the constants are not MEMs. Verified by reading the raw cc1
`.s` before `fixup_asm.py` runs.

Twenty-two source shapes were measured; none beats 103:

| shape | score |
|---|---|
| single expression per channel (best) | 103 |
| named intermediate `x = 1.0f - t*(1/255)` | 85 |
| separate result variable `u` | 86 |
| distinct float temps per channel | 103 |
| `f32 t` declared before the `u8`s | 103 |
| `0.086 * (…)` instead of `(…) * 0.086` | 103 |
| `1.0 + (…)` instead of `(…) + 1.0` | 103 |
| `(1.0f/255.0f)*t` instead of `t*(1.0f/255.0f)` | 103 |
| `0.0039215689f` literal instead of `1.0f/255.0f` | 103 |
| channel 2 as `t + (…)*0.04*t` | 98 |
| clamp as a ternary | 19 |
| `static __inline` helper taking `(u8, f64)` | 63 |
| separate `u8` result variables | 36 |
| loads deferred into their channels | 19 |
| no float temp (u8 straight into the expression) | 12 |
| `+ 1.0f` instead of `+ 1.0` (still folds to a double) | 103 |
| one inline helper with a constant direction flag | 36 |
| the reciprocal held in a shared `f32` variable | 35 |
| an `s32` temp between the `u8` and the float | 103 |
| clamp written `if (255.0f < t)` | 103 |
| the three stores in reverse order | 100 |
| `(f32)r` in the expression instead of a float temp | 12 |

The `u8` locals are right: channels 2 and 3 read them through
`andi $v0,$reg,0xFF`, the QImode-pseudo signature, while channel 1 feeds
straight off its `lbu` because combine folds the extension into the load.
The loads must all precede the stores (they do in the ROM, and pointer
aliasing would forbid hoisting them otherwise), which pins the
read-all / compute / write-all shape.

## What the `-da` dumps say

The dumps localise this exactly, and rule out the two mechanisms the guide
offers. For the first channel, `.lreg` gives:

| pseudo | what it is | refs / insns | we allocate |
|---|---|---|---|
| 78 | the shared `f32 t` | 27 / 61 | `$f4` (hard 36) |
| 81 | the `1.0f/255.0f` constant | 2 / 6 | `$f2` (34) |
| 82 | `t * (1.0f/255.0f)` | 2 / 3 | `$f2` (34) |
| 83 | the `1.0f` constant | 2 / 4 | `$f0` (32) |
| 84 | `1.0f - t*(1/255)` | 2 / 3 | `$f0` (32) |

`.greg` shows `t` is the only quantity global-alloc handles — `;; 16 regs to
allocate: 78 …`, first in priority order, and it takes `$f4`, which is what
the ROM has. Everything else is block-local, so local-alloc runs with
`$f0`, `$f2`, `$f6`… free.

The pairs that share a register are the pairs local-alloc *combined*: 82 into
81 (both `$f2`), and 84 into 83 (both `$f0`). The ROM instead has 84 in
`$f6`, chained off 82. `combine_regs` takes the first input operand that dies,
and for `(minus (reg 83) (reg 82))` that is 83 — the `1.0f`. C offers no way
to write `1.0f - y` with the constant as the second operand, and the negated
spelling `-(y - 1.0f)` costs an instruction (9/127).

The mechanism is confirmed rather than guessed: holding `1.0f` in a variable
live across all three channels is the one edit that makes cc1 use hard reg 38
(`$f6`) at all — `;; Hard regs used: … 36 38 67` instead of stopping at 36 —
because 83 then no longer dies at the subtraction and 84 combines with 82.
It also collapses the three pooled `1.0f` into one, so it scores 36/127. The
ROM has three `li.s 1.0f` *and* the chain in `$f6`, which needs each
channel's `1.0f` pseudo to have a third reference that costs no instruction,
and there is no such instruction in the block.

Two things the guide suggests were measured and are not the cause: making the
constants MEMs instead of CONST_DOUBLEs (three `extern f32` for the `1.0f`,
then three for the reciprocal) leaves the allocation bit-identical, and
generation order is already correct — `.flow` and `.sched` agree on the
instruction order, so no scheduling is involved here at all.

Same intractable class as the `$v0`/`$v1` tie in `func_80144F0C`: the
instruction multiset, order and integer registers are all correct and only
the float register assignment differs.

---

# Second session: still 103/127, but the diagnosis was wrong in one load-bearing way

No score improvement. The reason is worth recording, because the previous
diagnosis ("one local-alloc combine tie at the `sub.s`") sent the search at
the wrong target, and three measurements now rule that framing out.

## The ROM does not have one shared `f32 t`

Read the ROM's three channels side by side and the float temp is **not in the
same register in all three**:

| | channel 1 (0.086, divide) | channel 2 (0.04, multiply) | channel 3 (0.06, divide) |
|---|---|---|---|
| the float temp `t` | `mtc1 $v0,$f4` | `mtc1 $v0,$f2` | `mtc1 $v0,$f4` |
| the `1/255` -> product -> difference chain | `$f6` | `$f6` | `$f6` |
| the `1.0f` and the double accumulator | `$f0` | `$f0` | `$f0` |
| the pooled double constant | `$f2`/`$f3` | `$f4`/`$f5` | `$f2`/`$f3` |

A single pseudo gets a single hard register — gcc 2.7 does no live-range
splitting — so **`t` cannot be one pseudo in the ROM**. The two register sets
are mutually exclusive: channel 2 puts a *local* DFmode quantity on `$f4`,
which a global `t` living in `$f4` would conflict with.

That kills the previous reading of the `.greg` dump. `;; 16 regs to allocate:
78 …` does put our `t` first in global-alloc's priority order and it does take
`$f4`, which matches channels 1 and 3 — but matching two of three was read as
matching, and channel 2 was attributed to knock-on. It isn't.

**Three distinct `f32` temps, one per channel, produce byte-identical output**
(re-measured; the earlier table's "distinct float temps per channel | 103" is
right but the reason matters): local-alloc only ever commits `$f0` and `$f2`
in our build, so global-alloc hands all three temps the same first-free
register, `$f4`. Splitting the variable changes nothing unless something else
occupies `$f4` in channel 2's block.

## The real invariant is how many FP registers local-alloc commits

`.lreg`'s assignment lines are unambiguous — every block-local FP quantity in
our build goes to hard reg 32 or 34:

    ;; Register 80 in 34.   ;; Register 81 in 34.   ;; Register 82 in 34.
    ;; Register 83 in 32.   ;; Register 84 in 32.   ;; Register 85 in 32.
    ... (no local FP quantity anywhere in the function gets 36 or 38)

and `.greg` closes it:

    ;; Hard regs used:  2 3 4 5 6 7 8 9 29 32 33 34 35 36 67

`38` (`$f6`) is never used — `grep -c 'in 38\.'` over `.lreg` is 0. The ROM
uses `$f6` in all three channels. So the ROM's local-alloc commits **four** FP
hard registers per channel block (32, 34, 36, 38) where ours commits **two**
(32, 34) plus global-alloc's 36. Everything in the 24-word residual follows
from that one difference, and it is a *register-count* difference, not an
operand-order difference.

## So it is not a combine at the `sub.s` after all

The previous note argued the ROM combined pseudo 84 (the difference) into 82
(the product) where `combine_regs` combines it into 83 (the `1.0f`), and that
C offers no way to write `1.0f - y` with the constant second. That argument
still holds as far as it goes — MIPS `subsf3` is `(minus op1 op2)`, `fold`
canonicalises the constant to op1, and op1 always dies — but it is not what
the ROM needs.

In the ROM there need be **no combine at the `sub.s` at all**. The chain
quantity `{1/255 const, product}` is allocated `$f6`; it dies at the
subtraction; and the difference, allocated independently *after* 32/34/36 are
committed, gets the register the chain has just vacated. `sub.s $f6,$f0,$f6`
is what independent allocation looks like when only 38 is left, and it is
indistinguishable from a combine.

The same reframing applies to `cvt.d.s $f4,$f4` in channels 1 and 3, which the
previous note did not address. `(double)t` sharing `t`'s register cannot be a
combine, because `t` spans the clamp branch and so is global-allocated, and
local-alloc never combines into a global quantity. It is again two independent
allocations landing on 36 because `t` dies at exactly the insn where
`(double)t` is born, so they do not conflict.

## Newly measured, beyond the 22 shapes already in the table

| shape | score |
|---|---|
| divisor named as an `f64` local, `t = t / d` | 78 |
| `t = (f64)t / (...)` explicit cast | 103 |
| separate result variable `u` per channel, `t` kept for the input | 86 |

The last one is the informative failure. It is structurally what the ROM looks
like — `t` dying inside the block at the `cvt.d.s`, a second variable carrying
the clamped result across the branch — and it makes things *worse* in a
specific way: the whole result chain moves off `$f4` onto `$f2`
(`cvt.s.d $f2,$f2`, `c.lt.s $f0,$f2`, `mov.s $f2,$f0`, `trunc.w.s $f0,$f2`),
breaking eight words that were previously right. So the ROM reuses one
variable for input and result — the candidate's shape is correct — and the
`$f6` chain has to come from somewhere other than the variable structure.

## Where a next attempt should look

Not at spellings of the arithmetic: 25 are now measured and the ceiling is
103. The question is narrower and answerable from `.lreg`:

**what additional block-local FP quantity does the ROM's channel block contain
that ours does not, such that local-alloc has to reach 38?**

Our channel-1 block has six local FP quantities (the `1/255` chain, the
`1.0f`, the two pooled doubles, the double accumulator, and the `255.0f`) and
they two-colour. The ROM's needs four colours.

Two candidates were checked and are *not* it:

* The pooled double constants are two separate quantities per channel, not
  one; `.lreg` gives each `2 times across 3 insns; 8 bytes`, and the ROM
  reloads the second one (`lwc1 $f3,B54; lwc1 $f2,B58`) rather than reusing
  the first, so this matches already.
* The `2147483648.0f` float->unsigned guard constant is **not** it either.
  The whole conversion tail (`80181E38`-`80181E6C` in channel 1) is
  byte-identical in our build, so that quantity's live range already agrees.

Which leaves the conflict graph itself. The `$f6` chain and the `$f4` `t` in
the ROM overlap the pooled double constant's range, which is what forces four
colours; in our build the `1.0f`/difference/accumulator all collapse onto
`$f0` and the chain onto `$f2`, so nothing overlaps three-deep. The lever, if
there is one, has to *lengthen* the `1/255` chain's live range past the double
constant's — priority divides by live length, so a longer chain is allocated
later and gets a higher-numbered register. No source shape found that does it
without also changing the instruction sequence, but that is the shape of the
answer, and it is a different search from the 25 arithmetic spellings already
measured.

---

# Third session: rodata ownership landed, and it changes nothing. 103/127.

The `func_801877C0` precedent — "if the remaining diff is register *names*
around FP constants, suspect pool ownership rather than grinding on source
shape" — has now been **tested and falsified for this function**. Recording it
as a clean negative so nobody spends the session again.

## What was tested

`code_80181A40` was split at `0x80182090` into two objects, and
`func_80181DC8` now sits in `src/code_80180A80.c`, which owns rcsid run 34
(ROM `0x99D0..0x9BA0`) **outright** — including the front of the run
(`0x99F4..0x9AA0`) that before the split belonged to no TU at all and sat in
the `main_rdata2c` asm segment. The candidate was compiled inside that TU and
measured against a *linked* build, not a standalone harness.

## Result: 103/127, the same 24 words

Byte-identical residual to the previous two sessions: 24 words differing only
in FP register number, no change in opcode, operand order, GPR or sequence.
The pool addresses are exactly right — every `lwc1` in our build carries the
ROM's own `%lo(D_80108B44)` … `%lo(D_80108B98)` offsets — so ownership was
already correct for this pool before the split and the split did not give the
allocator anything new. The register-*count* diagnosis in the previous section
stands: local-alloc commits `$f0`/`$f2` in our build and four registers per
channel block in the ROM.

**Do not retry this via rodata ownership.** The open question is still the one
at the end of the previous section: what additional block-local FP quantity
does the ROM's channel block contain such that local-alloc has to reach 38.

## Measuring it: two traps

1. **`diff_func.py` reports 127/127 when the function is fine.** Making
   `func_80181DC8` C costs the object 4 bytes of `.rodata` (below), and
   because this segment's physical layout is data -> text -> data, a
   `.rodata` deficit shifts `.text` as well. The whole ROM moves 4 bytes,
   `diff_func` compares a window offset by one word, and every instruction
   "differs". Compare at `vram - 4` (or `cmp` the ROM and find the first
   differing byte) before believing a score of 0.
2. **The 4 bytes are run 34's trailing alignment pad at `0x9B9C`.** The ROM
   has `4F000000 00000000` at `0x9B98`/`0x9B9C`, the second word being the
   pad that brings run 35's pair to a 16-byte boundary. splat's migrated
   `.s` emits it; `cc1` + `fixup_asm.py` does not, because the pad is not
   part of any pool. Whoever finally matches this function has to emit it —
   e.g. a `force_not_migration` symbol at `0x80108B9C` pragma'd after the
   function — or the build will be 4 bytes short with the *function itself*
   byte-exact.

## One claim from session one re-checked and confirmed

Raw `cc1` output for this function contains 17 `li.s`/`li.d` macros and zero
`$FP` pool labels (`build/src/code_80180A80.raw.s`). The `.rdata` / `$FPn`
pools visible in `build/src/code_80180A80.s` are created by
`tools/fixup_asm.py`, not by the compiler. So the constants really are
`CONST_DOUBLE`s and not MEMs, as session one said, and "the pool is
assembler-pooled" remains the right reading of the 4-mod-8 doubles.

