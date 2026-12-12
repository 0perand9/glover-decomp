# Near-misses in code_80188F90 (vram 0x80188F90-0x8018A9C8, -O2 -G0)

Score them with:

    nix-shell shell.nix --run "bash tools/try_match.sh notes/history/nearmiss/<file> <func> '-O2 -G0'"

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

## `func_80189908` — **MATCHED**, now in `src/code_80188F90.c`

Closed, 84/84 by linked `make verify`. The candidate that stood here (82
instructions against 84, LCS 71) had the clamp as four `*u = t + ...`
assignments through an explicit `f32 *u = &n->uv[i]`, and its residual was a
second induction variable for that pointer. Both were artefacts of the
spelling. The source is one compound assignment per sign of the difference:

    if (0.0f < d) {
        n->uv[i] += (d < n->unk54) ? d : n->unk54;
    } else {
        n->uv[i] += (d < -n->unk54) ? -n->unk54 : d;
    }

Why this and nothing else, in the order the old notes listed the open points:

* **One load per outer arm, ahead of the inner branch.** fold distributes the
  `+` over the `?:` and wraps the left operand in a SAVE_EXPR
  (`tools/MATCHING_GUIDE.md`, "Fold distributes a binary operator over a
  COND_EXPR"), so `n->uv[i]` is read once and the add is duplicated in both
  arms. The old notes had found the shape (`t = n->uv[i];` at the top of each
  outer arm) without the construct.
* **The store through a pointer, and the `addu $v0,$s1,$zero` copies.** The
  compound assignment takes the lvalue's address before it expands the
  right-hand side, so each outer arm has its own address pseudo set ahead of
  the inner branch; loop.c reduces those to one register and leaves a copy at
  each set. No pointer variable exists in the source, which is why every
  spelling with one grew a giv the ROM does not have. The probe's `p = u;`
  alias was standing in for exactly these two address pseudos.

The two candidate files (`func_80189908.c`, `func_80189908_lenexact_probe.c`)
are removed; the function's comment in the source carries the evidence.
