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

## `func_80189908` — 85 instructions built against 84, `func_80189908_84vs85.c`

Structure is right (the +-`n->unk54` clamped step over `uv[0..1]`, then the
0/0/127 vector rotated by both angles into `n->dir`), and the constant pooling
is right. One instruction too many, in the inner if:

ROM shares **one** load of `n->uv[i]` between the two arms of each inner `if`,
and **one** store between all four arms, reaching the store through a register:

    lwc1  $f4, 0x54($s2)
    c.lt.s $f2, $f4
    lwc1  $f0, 0x3C($s0)      <- single load, fills the FP-compare hazard slot
    bc1t  .L801899B8
     addu $v0, $s1, $zero     <- $s1 = $s0 + 0x3C, computed before the call
    j     func_801899BC
     add.s $f0, $f0, $f4
    .L801899B8:
    add.s $f0, $f0, $f2
    func_801899BC:
    swc1  $f0, 0x0($v0)

Ours duplicates the load into the `bc1t` delay slot and again at the merge
label, and addresses the store as `0x3C($s0)`, so there is no `$v0`/`$s1`
address quantity and dbr has nothing to put in the delay slot.

Tried and rejected: `n->uv[i] = n->uv[i] + d` vs `n->uv[i] += d` (identical
output); a `f32 *u = &n->uv[i]` local used for the arm stores (87 insn, worse);
a `static __inline` helper taking `(f32 *u, f32 d, Node *n)` so the clamp gets
a pointer parameter and still re-reads `n->unk54` per arm (85 insn, identical
to the plain spelling — cse rewrites `(mem (reg u))` back to `0x3C($s0)`).

gcc 2.7 has no gcse, so it cannot hoist a load out of both arms of an `if` by
itself: the single load means the original wrote the value once. But every
spelling that loads it once also makes the *store* go through the same
register, which the ROM does not do for the `func_801496C8` call that follows.
Whatever shape produces "one load, one store through a register, and a second
load through the giv two instructions later" has not been found yet.
