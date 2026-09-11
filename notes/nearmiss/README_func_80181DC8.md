# `func_80181DC8` — 103/127, blocked on FP register allocation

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
