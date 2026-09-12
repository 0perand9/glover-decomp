# Near-misses in code_80188F90 (vram 0x80188F90-0x8018A9C8, -O2 -G0)

Score them with:

    nix-shell shell.nix --run "bash tools/try_match.sh notes/nearmiss/<file> <func> '-O2 -G0'"

## `func_80189E78` — **MATCHED**, now in `src/code_80188F90.c`

Closed. Two facts were needed and both are recorded in the comment above the
function:

* The guard is `if (func_80148EBC(...) > (f32)(D_801EC7DA * D_801EC7DA))`, not
  the conversion-first spelling. With the multiply first its `cvt.s.w` result
  is live across the call and takes a callee-saved `$f20`, which pushes both
  `f32` parameters up to `$f22`/`$f24`, adds a second pair of `swc1`/`lwc1`
  saves and grows the frame by 8.

* The last 12 words were **not** downstream of that. The ROM materialises the
  table base into a register as a standalone instruction *before* the `i*40`
  expansion, and no array reference can do that: `expand_expr`'s
  `both_summands` unconditionally puts the `MULT` first in the address rtx
  ("Put a constant term last and put a multiplication first"), and
  `force_operand` then expands operand 0 before forcing operand 1, so the
  symbol's `lui`/`addiu` is always emitted immediately before the `addu`.
  So the base was a pointer local in the original. Proven by exclusion:

  - an assigned-but-unused local is deleted, so the local must be *used* by
    the `.pos` copy (a variant with it unused scores the old 104/118);
  - with *both* copies spelled `tbl[i]`, cse shares one row address and
    reaches `.dir` at `0xC` off it — 116 instructions against 118. Only the
    array form gives `.dir` the distinct constant `D_802989D0+12`, which cse
    then rewrites against the base register as the ROM's `addiu $a0,$a0,0xC`.

  The mechanism was read off `cc1 -da`: `.sched` shows the block scheduled
  bottom-up with `rank_for_schedule` breaking priority ties by **largest**
  `INSN_LUID` (`ready[0]` is taken), so sched1 reproduces generation order
  here and the diff was a generation-order fact, not a scheduling one.

## `func_80189908` — 82 instructions against 84, `func_80189908.c`

flat 37/84, **LCS 71/84** (was flat 4, LCS 48). Everything except the loop's
induction variables is understood, and a probe below makes the whole if-region
byte-exact.

Two facts closed the clamp:

* **The value is read once per *outer* arm, not once per inner arm.** The ROM
  loads `n->uv[i]` between the `c.lt.s` and the inner branch — it fills the FP
  hazard slot, so no nop is needed there — and gcc 2.7 has no gcse and cannot
  hoist it out of two arms. An explicit `t = n->uv[i];` at the top of each
  outer arm, with the arms written `*u = t + d;` etc, reproduces it. That is
  the whole reason the earlier candidate was one instruction long: it had three
  loads (two arms plus the cross-jumped `A`/`D` tail) where the ROM has two.

* **The store goes through `f32 *u = &n->uv[i]`, computed in the loop's head
  block.** The loads keep the `0x3C($s0)` form and only the store is
  `0x0($v0)`, because cse's extended basic block reaches the loads (the arms
  are entered by fall-through or across a BARRIER) but stops at the merge
  label, which has several predecessors — so the store's `(mem (reg))` never
  gets folded back to the displacement form.

Do **not** spell the pointer as written-out arithmetic. `(f32 *)((u8 *)n +
i * 4 + 0x3C)` and `(f32 *)((f32 *)n + i) + 15` both give the tree
`(n + i*4) + 60`, which is exactly the MEM address form, so cse folds the
pointer away entirely and the function comes out 80 instructions with no
pointer at all. The pointer survives *because* `&n->uv[i]` folds to
`n + (i*4 + 0x3C)`, a different rtx.

### What is left: one induction variable too many

`cc1 -da`'s `.loop` says it in four lines:

    Insn 42: giv reg 87 ... mult 4 add 60
    Insn 50: giv reg 90 ... mult 4 add (reg/v:SI 72)
    giv at 50 combined with giv at 159
    giv at 42 reduced to (reg:SI 132)

`&n->uv[i]` folds to `n + (i*4 + 0x3C)`, so its giv is `mult 4 add 60`, which
differs from the memory giv's `mult 4 add n` by a non-constant. `combine_givs`
therefore cannot derive one from the other and reduces the pointer into its own
induction variable (`$s3` counting 0x3C..0x44), which then also captures the
exit test (`slti $v0,$s3,0x44`). The ROM has one reduced giv, `$s0 = n + i*4`,
computes the pointer from it each iteration as `addiu $s1,$s0,0x3C` — that is
what a *combined* giv looks like — and tests `slt $v0,$s0,$s3` against
`$s3 = n + 8`. So the ROM's pointer giv had `add = n + 0x3C`. Finding the
spelling that produces that tree without letting cse fold the pointer away is
the remaining work.

### The probe: `func_80189908_lenexact_probe.c`

84/84 instructions, flat 55, LCS 59, and **every instruction from the first
`c.lt.s` through the shared `swc1 $f0,0x0($v0)` matches byte for byte**,
including both `addu $v0,$s1,$zero` delay-slot fills and the plain `bc1t`/`j`
pair that the ROM has where a single-pointer spelling gets `bc1tl`. It gets
there by adding `p = u;` at the top of each outer arm and storing through `p`,
which supplies the second pseudo the ROM's copies imply.

`p = u;` is a bare alias and is **not admissible source** — it is kept only to
pin down what is left, which is now exactly the induction-variable structure
above and nothing in the if. Its lower LCS than the plain candidate is pure
register renaming from that same extra giv.

