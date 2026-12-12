# The `code_8014A5C0` split at `0x8014E760`, and the two walls behind it

> **STATUS: the split described in sections 1-4 was WRONG and has been
> reverted. `code_8014A5C0.c` is one translation unit again, spanning
> `0x8014A5C0..0x8014F3F4`, and `make verify` is byte-for-byte
> (`270be17b3c8da9b88a7b99c2a545b0bce16837f4`).**
>
> **Read section 5 first.** The load-bearing fact of sections 1-2 -- that a
> struct-member declaration of `D_8028D9C0` can only give a three-word head
> load -- is false for an *inlined* reference, and `func_8014E9F4` /
> `func_8014ED9C` contain inlined copies of `func_8014AB20` /
> `func_8014AAB8`. Sections 1-4 are kept verbatim as the record of how a
> careful, exhaustive, 62-experiment search produced a confident wrong answer:
> every experiment varied the *spelling* and none varied the *mechanism*.
> Where those sections say "the split was executed", read "was executed and
> has since been undone". In particular section 4's pragma paths are void --
> everything is back under `asm/nonmatchings/code_8014A5C0/` -- and the
> "second, independent defect" at the end of section 2 is not a defect at all:
> the contradiction it reports (symbolic counter addressing *and*
> struct-shaped allocation at once) is exactly what inlining produces, and is
> resolved in section 5.

Companion to `README_func_8014B110.md`. Everything here was measured with
`cc1-sn0001 -O2 -G0`; the probe scripts (`probe_member_vs_scalar{,2,3}.py`,
`probe_reorg_delay_slot{,2}.py`) locate the repo from their own path and can be
run from anywhere.

## 1. The boundary verdict was attacked and survived (62 more experiments)

`notes/TU_MAP.md` put the TU boundary at `0x8014E760` on one load-bearing
fact: `func_8014E9F4`'s head load of `D_8028D9C0` is **four** words in the ROM
(`lui $s0,%hi` / `lw $s0,%lo` / `lui $v0,%hi` / `addiu $v0,%lo`) where a
struct-member declaration gives **three** (`la $v0,SYM` + `lw $s0,0($v0)`).
Nine spellings and seven flag settings had been tried; the note asked for one
more attempt before acting. I tried 62 more and **every one gave three words.**

* **34 member spellings** — plain `.head.next`; a flat member at offset 0; the
  sentinel spelled `&L.head` rather than `(ObjB *)&L`; the member reached
  through a pointer held in a local (`ListB *L = &D_8028D9C0; L->head.next`,
  sentinel spelled both ways); `extern ListB L[1]` with `L[0].head.next` and
  the sentinel as `L` and as `&L[0]`; `extern ListB L[4]` with a constant
  index; three levels of nesting; a union member at offset 0; a union read
  through one arm and addressed through the other; `*(ObjB **)&L`; the sentinel
  materialised into a local *before* the load; a one-field wrapper at offset 0;
  `extern ObjB L[]` with `L[0].next`; a `static` definition instead of
  `extern`; the comparison written `(u32)q != (u32)&L`; `do/while` with the
  test only at the bottom; `for(;;)` with the test at the top;
  `for (q = ...; q != &L; q = q->next)`; a `register` local for the sentinel;
  the count incremented before the loop.
* **20 flag settings** — `-G4`, `-G8`, `-G16`, `-O1`, `-O3`,
  `-fno-rerun-cse-after-loop`, `-fno-cse-follow-jumps`, `-fno-cse-skip-blocks`,
  `-fno-expensive-optimizations`, `-fno-strength-reduce`, `-fno-thread-jumps`,
  `-fno-schedule-insns`, `-fno-schedule-insns2`, `-fno-peephole`,
  `-fno-delayed-branch`, `-fno-function-cse`, `-fno-defer-pop`,
  `-fomit-frame-pointer`, `-fno-inline`, `-funroll-loops`, `-fno-caller-saves`,
  `-fforce-addr`, `-fno-force-mem`.

The bare-scalar control reproduces the ROM's four words exactly, register for
register. The split was executed and `make verify` was byte-for-byte -- and
the split was still wrong. None of the 62 experiments inlined anything, so
none of them could have found the shape the ROM actually has; see section 5.

### Why it is structural, not merely unobserved

This is the part worth keeping, because it turns a survey into a mechanism.
Read off the `cc1 -da` `.rtl` dump:

1. **Any `COMPONENT_REF`/`ARRAY_REF` on a static begins life as two insns.**
   `expand_expr` reaches `change_address` -> `memory_address` ->
   `break_out_memory_refs`, which `force_reg`s a `CONSTANT_ADDRESS_P` address
   of non-VOIDmode. The RTL is always `(set (reg N) (symbol_ref SYM))` +
   `(set (dst) (mem/s (reg N)))`. Present in the dump for the one-reference
   case *and* the two-reference case — it is not reference-count dependent.
2. **A bare scalar's `DECL_RTL` is already `(mem (symbol_ref))`.**
   `memory_address` is never called, so no address pseudo ever exists.
3. **`combine` folds the symbol back into the MEM iff that address pseudo has
   exactly one use.** One member reference -> folded -> `lui`/`%lo`, two words.
4. **A second reference to `SYM` in the same cse extended basic block makes cse
   share the pseudo**, giving it two uses, so step 3 cannot fire: `la` +
   `0(reg)`, three words at offset 0.

So a member declaration yields four words only when the two references sit in
**different** cse extended basic blocks — demonstrated: an `if`/`else` join
between the load and the `&L` comparison does produce `lui`/`%lo` for the load
plus a separate `la` (case B in `probe_member_vs_scalar2.py`). The ROM's four
words are **adjacent**, with no label between `lw $s0,%lo(L)` and
`addiu $v0,$v0,%lo(L)`, so they are in one basic block and therefore one
extended basic block. The member declaration is excluded, not unobserved.

Corollary: at a **non-zero** offset the member and scalar forms are the same
*length* (4 words for a counter load, 5 with the store), so only offset 0
gives the instruction-count argument. Elsewhere the difference is shape, and
shape can be argued with.

### Boundary closure, re-checked after the driver's `pair - 0xC` correction

The cut is at **`0x80106548`** (ROM `0x7548`), the first texture-bank `.bmp`
filename — not at `pair - 0xC` and not at `pair + 0x24`. The run's single
`$Revision:` pair at `0x7440` and the 12 bytes below it stay with the lower
object, which already owns them through a `D_80106434.s` pragma.

A strict adjacent-`%hi`/`%lo` scan of the whole `.text` (`scratch/closure.py`
in this session) over `0x80106400..0x80106600` finds exactly one reference
crossing the boundary: **`D_8010646C`**, the `"oo la la\n"` string, referenced
by `func_8014AB20` (below) and `func_8014E9F4` (above). Its bytes sit at
`0x8010646C`, *below* the cut, so they stay in the lower object and the upper
file names it `extern char D_8010646C[];` — which is how the build already
spelled it. No bytes move. Every other symbol in the range is referenced only
from its own side. The upper object also has **no unreferenced data at all**,
so the "orphaned blob larger than 0x24" hazard does not arise here.

## 2. `func_8014E9F4` — 196/206 LCS, and the delay slot is not reachable

Length is already exact, by accident: the `kind == 0 || kind == 6` arm is
**one word long** and the head load is **one word short**.

**The arm's extra word is not reachable from admissible C.** 22 spellings were
tried: ternary all three ways (`kind == 0 ? 7 : 21`, `kind != 0 ? 21 : 7`,
`kind == 6 ? 21 : 7`), the ternary with no preceding `= 5`, `= 5` before vs
after `unk82 = 0`, two independent `if`s, `else if`, `unk08 = D_8028D8CC`
duplicated into both arms and hoisted above the conditional, a local carrying
the value, a chained `unk8C = unk8D = 5`, `if (kind)` with the arms swapped,
and the plain `if`/`else`. All give 6 words where the ROM has 5.

ROM:

    sb   $v0,0x8D($s1)      ; unk8D = 5
    bnez $a1,L
     li  $v0,21             ; slot, copied from the taken arm
    li   $v0,7
  L: sb  $v0,0x8D($s1)

Candidate: `reorg`'s `fill_simple_delay_slots` backward scan takes the `sb`
into the slot, so `fill_eager_delay_slots` never runs and the `j` around the
else arm survives.

Micro-tested (`probe_reorg_delay_slot.py`, `probe_reorg_delay_slot2.py`) —
**what does and does not stop the backward scan:**

| insn immediately before the branch | outcome |
|---|---|
| a single-insn store (`sb $v0,off($reg)`) | taken into the slot; `j` survives (6 words) |
| a single-insn load | taken into the slot (6 words) |
| an insn setting the branch's own operand | skipped, but the scan walks further back and takes the next eligible insn (6 words) |
| a store already consumed by a **preceding call's** delay slot | slot empty -> eager fill (5 words) |
| a **`CODE_LABEL`** (branch is the first insn of its basic block) | slot empty -> eager fill (5 words) |
| a store to a **global** (`lui`+`sb` macro, length 2) | ineligible -> eager fill (5 words) |
| nothing at all (branch is the function's first insn) | eager fill (5 words) |

`stop_search_p (trial, labels_p=1)` stops the scan at a `CODE_LABEL`; that is
why a join *immediately* before the branch works. A join placed earlier in the
same block does **not** help — the scan walks past the join's own insns.
`eligible_for_delay` rejects the length-2 store macro.

So reproducing the ROM needs the `bnez` to be the first insn of its basic
block, i.e. a branch into `0x8014EAE4`. **The ROM's own disassembly has no
branch targeting `0x8014EAE4`**, and the preceding store is a single-insn `sb`
through `$s1`, not a macro. The shape is not reachable from any source that
also reproduces the surrounding straight-line stores.

The ROM is *inconsistent* about this inside the same function: the
`kind == 4 || 5` arm at `0x8014EBF4` does take its store (`sw $v1,0x8($s1)`)
into the slot and does keep the `j`. So the difference at `0x8014EAE0` is
structural, not a flag.

`func_8014ED9C`'s remaining word (`j func_8014F33C` at `0x8014F324`, slot left
empty where cc1 fills it with the preceding `mul.s`) is the same class, and the
same check applies: nothing branches to `0x8014F324` either.

### And a second, independent defect the split exposed

`func_8014E9F4_scalar_decl_47of206.c` is the **correct** post-split source: it
declares `D_8028D9C0` and `D_8028DA34` as bare scalars and so reproduces both
the ROM's four-word head load and its five-word symbolic counter update. It
scores *worse* — 134/206 LCS against 196 for the member declaration — and the
whole difference is one register pair:

|  | head load | counter update | `x` / `p` |
|---|---|---|---|
| head member, counter member | 3 words (wrong) | `la`+`0(reg)` (wrong) | `$s0` / `$s1` — **ROM** |
| head scalar, counter scalar | **4 words, ROM** | **symbolic, ROM** | `$s1` / `$s0` — wrong |
| head scalar, counter offset-0 struct | **4 words, ROM** | `la`+`0(reg)` (wrong) | `$s0` / `$s1` — ROM; **199/206 LCS** |

`p` is referenced ~60 times, so putting it in `$s0` instead of `$s1` costs
about 65 LCS words on its own; that is the entire 196 -> 134 drop. **The swap
is driven by the counter's declaration, not by the head load**, and nothing
source-level moves it: six permutations of the local declaration order, five
spellings of the increment (`= x + 1`, `++`, `++x`, `+= 1`, `1 + x`, through a
local), the increment moved above the four link stores, `p = D_8028DCD0 + i`,
the `x`/`y` stores swapped, and explicit `(f32)` casts were all tried — every
one keeps `x` in `$s1`.

The offset-0 struct is the forbidden one-field wrapper, so the 199 is not a
candidate; it is a **measurement**, and what it measures is that the ROM wants
the symbolic counter addressing *and* the struct-shaped allocation at once.
That is the same contradiction `func_8014ED9C` already records for the same
symbol at `0x8014F208`, now seen from a second function. Two independent
sites agreeing means the upper TU's real declaration of `D_8028DA34` is
something not yet found — not a plain scalar, and not a wrapper.

## 3. `func_8014B110` — 129/148 LCS, and the residual is now arithmetic

Blocker resolved as documented in `README_func_8014B110.md`, and the FP-pool
claim was **tested rather than inferred** (the driver's warning from run 34
applies): with `1024.0f` / `2.0f` written as literals, cc1 holds 1024.0 in
`$f20` across all three calls and everything up to `0x8014B23C` is
byte-identical. That part of the hypothesis holds for this function.

The whole residual is **one local-alloc priority comparison**, readable off
`cc1 -da`'s `.lreg` rather than guessed. Four SF pseudos compete for
`$f0`/`$f2`/`$f4`/`$f6`; all have `R = 2` references and size 1, so the
priority `floor_log2(R)*R*size/L` reduces to `2/L` — pure
shortest-live-range-first. `.lreg` prints the answer too
(`;; Register N in M.`, with `$f0 = 32`, `$f2 = 34`, `$f4 = 36`, `$f6 = 38`):

| pseudo | value | L (insns) | 2/L | gets | ROM wants |
|---|---|---|---|---|---|
| 149 | `obj->sy / 1024.0f` | 5 | 0.400 | `$f0` | `$f0` |
| 145 | `img->unk0E / 2.0f` | 6 | 0.333 | `$f2` | **`$f4`** |
| 136 | `obj->sx / 1024.0f` | 7 | 0.286 | `$f4` | **`$f2`** |
| 132 | `img->unk0C / 2.0f` | 10 | 0.200 | `$f6` | `$f6` |

The ROM needs `L136 <= L145` — a tie suffices, since quantity numbers follow
birth order and 136 is born first. In post-`sched1` order the two spans share
insns `223,226,229,212`; reg136 additionally covers its own `div` plus the
`lhu`+`float` of `img->unk0E` (3 insns), reg145 additionally covers the
`lwc1 obj->x` plus its own `mul` (2 insns). For this arithmetic the difference
is structurally `3 - 2 = 1`, so no statement ordering closes it — the guide's
rule applies, sched1 re-derives order from the dependency graph and the graph
is fixed by the expression.

That one decision is also the missing word. Under the ROM's assignment `$f0`
still holds `sy/1024` when the first `mul.s` retires, so `lwc1 obj->x` cannot
be scheduled between the two `mul.s`; they stay adjacent and `fixup_asm`'s
FP-multiply hazard rule emits the `nop` at `0x8014B288`. Under the swapped
assignment `$f4` is free, the load fills the gap, and the `nop` disappears.

**19 source variants tried**, all 84/148 flat or worse: halves in `f32` locals
(declared before and after `sp`, assigned in either order, one of the two
only); offsets in `f32` locals (one or both); positions in `s32` locals; scales
in `f32` locals; the product spelled `scale * half`; `(f32)` casts on the image
dimensions; `img` inlined as `obj->unk08->unk0C`; `img` assigned before and
after `sp->dl = ...`; `sp->dl` moved above `func_801CD3C0`; explicit
parenthesisation of the halves.

## 4. Pragma paths moved (VOID -- the split is reverted)

*Historical. All pragmas in `src/code_8014A5C0.c` are back under
`asm/nonmatchings/code_8014A5C0/`, and `src/code_8014E760.c` no longer
exists. The `ROM = vram - 0x800FF000` arithmetic below is still correct and
still worth remembering.*

`func_8014E9F4`, `func_8014ED9C` and the six `D_801065xx` data pragmas were
`asm/nonmatchings/code_8014E760/...`. `func_8014B110`, `func_8014B8F8`,
`func_8014C6B0` and `func_8014D66C` stay in
`asm/nonmatchings/code_8014A5C0/...`.

One correction for `notes/history/TU_BOUNDARY_PLANS.md`: Plan B gives the new `c`
segment as `0x04D760`. That is wrong — `ROM = vram - 0x800FF000`, so
`0x8014E760` is `0x04F760`. `0x04D760` is vram `0x8014C760`, which is inside
`func_8014C6B0`; splat accepts it silently and drops `func_8014D66C`'s `.s`
file, which is how it was caught. The `.rodata` line (`0x7548`) is correct.

## 5. CORRECTION: the two "declarations" are one declaration plus `__inline`

Everything in section 1 above measured correctly and concluded wrongly. The
counter question was reopened from the *other* end -- "what object gives
symbolic addressing AND struct aliasing at once" -- and the answer makes the
split's load-bearing fact evaporate.

### The contradiction, restated

The ROM's upper functions need the counter MEM to be **both**

* `(mem (symbol_ref SYM+0x74))` -- no address pseudo, so `lui/%lo` on the load
  and `lui $at/%lo` on the store; and
* `MEM_IN_STRUCT_P` -- so gcc 2.7's `true_dependence` does not exempt it from
  conflicting with the link stores and it stays *below* them.

Those are contradictory for a reference written directly in the function:
symbolic needs a bare scalar `VAR_DECL` (whose `DECL_RTL` is already a MEM, so
`memory_address` is never called), and a bare scalar is exactly what floats
above `p->next = q`. `probe_member_vs_scalar4.py` runs 20 spellings -- scalar
s32/u32, member at +0x74, one-field wrapper, two-field struct, `s32[]`,
`s32[1]`, union, 32-bit bitfields, array-of-ListB, nested struct, value routed
through a local, load and store split by a join -- and every one is either
`register + PINNED` or `symbolic + HOISTED`. Never both.

### The answer

`func_8014AAB8` and `func_8014AB20` are **`__inline`**, and the upper functions
contain **open-coded copies** of them. `expand_inline_function` copies the
callee's saved RTL instead of re-running `expand_expr`, so it never reaches
`memory_address` -> `break_out_memory_refs` -> `force_reg`: the inlined MEM
keeps the constant address *and* `MEM_IN_STRUCT_P`. One declaration produces
both shapes, in the same TU, from the same source text.

Measured (`probe_member_vs_scalar4.py` part 2, and on the real functions):

| | out-of-line copy | inlined copy |
|---|---|---|
| counter address | `la $r,SYM+0x74` + `0($r)` | `lui/%lo` + `lui $at/%lo` |
| counter placement | pinned below the link stores | pinned below the link stores |
| head load | `la $r,SYM` + `lw 0($r)` -- 3 words | `lui/lw %lo` + separate `la` -- **4 words** |
| matches | ROM `func_8014AAB8` / `func_8014AB20` | ROM `func_8014ED9C` / `func_8014E9F4` |

The last row is the one that matters: **a member declaration does give four
words for the head load**, when the reference is inlined. Section 1's
"structural, not merely unobserved" argument assumed the reference went through
`expand_expr` in the caller's own expansion. It does not, and the 62
experiments all tested the wrong shape -- none of them inlined anything.

### What it buys, measured

* `func_8014E9F4` 196 -> **203/206 LCS**. Segments 3, 4 and 5
  (0x8014EC5C..0x8014ED00) go from 2/18, 2/2, 25/32 to **18/18, 2/2, 32/32** --
  the entire inlined insert, register for register, including the four-word
  head load and the symbolic counter update.
* `func_8014ED9C` 368 -> **372/380 LCS**; segment 5 62/69 -> 68/69, and the
  counter update at 0x8014F20C is byte-exact.
* Candidates: `func_8014E9F4_inline_203of206.c`,
  `func_8014ED9C_inline_372of380.c`. They carry `static __inline` only so that
  `try_match` sees the target function first in `.text`; the real source has a
  non-static `__inline`, which also emits the out-of-line copy.
* `__inline` on `func_8014AAB8` and `func_8014AB20` in `src/code_8014A5C0.c` is
  **committed and `make verify` is byte-for-byte** (sha1
  `270be17b3c8da9b88a7b99c2a545b0bce16837f4`): marking them inline does not
  perturb the out-of-line copies, and the five byte-exact functions still
  match.

### Consequence for the boundary (ACTED ON: the split is reverted)

The inline can only be expanded if the callee body is visible, so landing
either candidate requires `code_8014A5C0.c` and `code_8014E760.c` to be **one
translation unit**. Three independent things now point that way:

1. The codegen above -- one declaration, both shapes, byte-exact.
2. `glover.yaml`'s own `.rodata` rule: *"each source file in this ROM emits an
   unreferenced 12-byte build stamp followed by two `$Revision: N.NN $`
   strings at the head of its own `.rodata` run"*, with markers at
   `0x801060E4`, `0x80106154`, `0x80106434` and `0x801065F4`. The run
   `[0x80106434, 0x801065F4)` is therefore one file's. The split's upper object
   starts at `0x80106548`, which carries **no build stamp** -- section 1 above
   even records the tell: *"The upper object also has no unreferenced data at
   all."*
3. `D_8010646C` (`"oo la la\n"`) is referenced from both sides. The original
   "one string, one copy, therefore one object" inference was right.

Done. `glover.yaml`'s `[0x7548, .rodata, code_8014E760]` subsegment was folded
back into `code_8014A5C0`'s `[0x7434, 0x75F4)` run, the `[0x04F760, c, ...]`
segment and the two per-TU `Makefile` lines were removed, `src/code_8014E760.c`
was merged back into `src/code_8014A5C0.c` in address order, and `make verify`
is byte-for-byte.
