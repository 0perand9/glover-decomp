# Near-misses in code_80188F90 (vram 0x80188F90-0x8018A9C8, -O2 -G0)

Score them with:

    nix-shell shell.nix --run "bash tools/try_match.sh notes/nearmiss/<file> <func> '-O2 -G0'"

## `func_80189E78` — 104/118, `func_80189E78_104of118.c`

Correct length and the correct 118 instructions; the whole function matches
except **14 words in one place**, the address computation for
`D_802989D0[i].pos = *pos;` / `D_802989D0[i].dir = *dir;`.

ROM:

    sll   $v0, $v1, 2          (in the beq's delay slot)
    lui   $a0, %hi(D_802989D0)
    addiu $a0, $a0, %lo(D_802989D0)
    addu  $v0, $v0, $v1
    sll   $v0, $v0, 3
    addu  $v1, $v0, $a0

ours:

    sll   $v0, $v1, 2
    addu  $v0, $v0, $v1
    sll   $v0, $v0, 3
    lui   $v1, %hi(D_802989D0)
    addiu $v1, $v1, %lo(D_802989D0)
    addu  $a0, $v0, $v1

Same instruction multiset. The array-base quantity is born one position later
than in the ROM (after the multiply-by-40 expansion instead of inside it),
which swaps `$a0` and `$v1` for the rest of the two struct copies. This is the
local-alloc tie / sched1 birth-order class from MATCHING_GUIDE; the next step
is a `cc1 -da` `.lreg`/`.sched` dump rather than more source guessing.

Two things that were needed to get this far and are worth keeping:

* Writing the guard as `if (func_80148EBC(...) > (f32)(D_801EC7DA * D_801EC7DA))`
  rather than `if ((f32)(...) < func_80148EBC(...))`. The comparison is the
  same, but the spelling decides which operand is evaluated first: with the
  multiply first its `cvt.s.w` result is live across the call and has to go
  into a callee-saved `$f20`, which pushes both `f32` parameters up to
  `$f22`/`$f24`, adds a second pair of `swc1/lwc1` saves and grows the frame by
  8. Worth 4 instructions and the whole register assignment.
* `pos`/`dir` are copied with plain struct assignment (`lw`/`sw` triples), not
  field by field, which would give `lwc1`/`swc1`.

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
