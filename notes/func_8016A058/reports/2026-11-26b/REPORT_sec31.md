# sec31 (0x8016D8C4-0x8016DD44) -- report, 2026-11-26

Workspace `/tmp/opencode/mega/s31/`. Every number is from the scratch harness
(`w`, and `pb`/`ub`/`md5.sh` built on the same `wire.py` + `bytes.sh`): real
compiler, linked at the true address, compared with the ROM. Nothing in the
repository was written, built or verified. "Byte-identical" means the md5 of
the whole linked function (`md5.sh`, private TMPDIR; `w md5` picks the newest
`/tmp/tmp.*` and can return another agent's build -- do not use it).

## Numbers

| | rows | exact | regs | missing | extra | branch-len | pool | effective | total fixable |
|---|---|---|---|---|---|---|---|---|---|
| baseline (`base/`) | 7750 | 7342 | 199 | 20 | 19 | 170 | 0 | **7494** | 49 |
| final `ws/` (sec31 + `Ply` in types.h) | 7746 | 7514 | 168 | 15 | 15 | 34 | 0 | **7530** | 38 |
| + `xsec_min.patch` (not in `ws/`, touches sec14, sec20) | 7746 | 7518 | 164 | 15 | 15 | 34 | 0 | 7534 | 38 |
| + `xsec_full.patch` (not in `ws/`, touches head, sec01, sec14, sec20) | 7746 | 7556 | 126 | 15 | 15 | 34 | 0 | 7572 | 37 |

sec31:

| | ROM / ours | exact | REG | BRANCH | REAL | ADD | REM | fixable |
|---|---|---|---|---|---|---|---|---|
| baseline | 288 / 287 | 244 | 33 | 4 | 2 | 4 | 5 | **11** |
| final `ws/` | 288 / 288 | 284 | 4 | 0 | 0 | 0 | 0 | **0** |
| + `xsec_min.patch` or `xsec_full.patch` | 288 / 288 | **288** | 0 | 0 | 0 | 0 | 0 | 0 |

sec31 is the ROM's length, so the code ahead of the shared tail is no longer a
word short (sec33 -1 and sec44 +1 cancel): branch-len 170 -> 34 and the raw
exact count rises by 172, of which 36 is real (effective). No other section's
fixable count moved (`rank.final.txt`; sec44 19, sec33 7, sec01 3, head 3,
sec41 2, sec14 2, sec27 1, sec20 1). `w brt` is 11 rows before and after, none in
sec31.

## Changes in `ws/` (all in `void sec31`, plus one struct member)

### 1. `unk078 = unk084 = func_801496C8(...)` (fixable 11 -> 9)

ROM 0x8016D9DC stores `unk084` (absolute), 0x8016D9E0 stores `unk078` through
the `$s0` the test loaded it with. The old text assigned `unk078` first.
A chain stores right to left, and stores to one object keep their order in
sched. Measured (`probe/v8.py`):

| spelling | result |
|---|---|
| `unk078 = unk084 = f()` | exact |
| `unk084 = f(); unk078 = unk084;` | byte-identical to the row above |
| `unk078 = f(); unk084 = unk078;` (old) / `unk084 = unk078 = f()` | 1 ADD + 1 REM |

Decided: `unk084` is assigned first. Not decided: chain or two statements.

### 2. The push-apart block in x,y,z order, doubling straight after the scale (9 -> 1)

ROM 0x8016DBCC..0x8016DC3C. Old text: `fx fz y2 fy y0 gx gz gy`, a shape that
was fitted by score and left 3 ADD + 3 REM + 2 REAL. New text:

    sp28.x *= k; sp28.y *= k; sp28.z *= k;   sp28.y += sp28.y;
    F.x += sp28.x; F.y += sp28.y; F.z += sp28.z;   sp28.y = 0.0f;
    G.x -= sp28.x; G.y -= sp28.y; G.z -= sp28.z;

Exhaustive measurement, 1,152 statement orders with the real compiler
(`probe/v7.py`, `probe/v7.out`): 48 distinct binaries; 32 orders give the ROM's
instruction sequence and all 32 are byte-identical. They are exactly the orders
satisfying: z scaled last; the doubling after the whole scale and before every
add; x and y added before z; every add before every subtract; `sp28.y = 0`
after the y add and before the y subtract; x subtracted before z. The next
best binary has 14 REG rows in sec31 against 4. The plain x,y,z text is one of the 32; which
of the 32 the original had is not decidable.

Pass: sched1. The order of the three `mul.s` and of the dependent adds is
generation order among equal priorities; the old text generated `F.x + xk`
before `zk` and the doubling after two adds, which is the interleaving the
diag showed. The first three differences (before the 250.0 test) need only x
before z (`probe/v2.py`: x,y,z / x,z,y / y,x,z byte-identical); now x,y,z.

### 3. The difference and the distance are one variable that is not sec31's own (1 -> 0, section length right)

ROM: `sub.s $f22,$f10,$f16` (0x8016DB4C), used at 0x8016DB58 and 0x8016DBBC;
`sqrt.s $f2` ... `mov.s $f22,$f2` (0x8016DCE8), used at 0x8016DCEC/DCFC.
$f22 is call-saved and neither value crosses a call in this case.

Measured alternatives (`probe/v9.py`, `probe/v5.py`):

| who holds what | fixable | REG | note |
|---|---|---|---|
| difference an expression, distance a sec31 local (old) | 1 | 13 | no `mov.s`: global-alloc gives the local the sqrt temporary's register |
| difference in `lim`, distance a sec31 local | 1 | 5 | same missing `mov.s` |
| one sec31 local for both | 0 | 19 | `mov.s` present, variable in `$f14` |
| difference an expression, distance in `lim` | 0 | 12 | difference in `$f18`, z in `$f22` |
| **both in `lim`** | 0 | 4 | everything 0x8016DB34..0x8016DC70 exact |

So the ROM requires a variable that (a) holds both values and (b) is in $f22
for reasons outside this case. Candidates are the existing variables that live
in $f22 (`probe/v5.py`, all with the same sec31 text):

| X | sec31 REG | effective | |
|---|---|---|---|
| `lim` (cases 40, 44) | 4 | 7530 | |
| `v2` (case 42) | 4 | 7530 | byte-identical to `lim` |
| `dist` (cases 14, 20) | 9 | 7509 | `dist` itself moves to $f20 in all three cases |
| `hi`, `w` | 12 | 7512 | |
| `lo`, `h`, `limb` ($f20 variables) | 12 | 7522 | |
| `d` (case 1), `v` | 13 + 1 REAL | 7520 | |
| `jit` (head) | 23 | 7511 | |

Why `lim` is in $f22 (dump `x.i.greg`): its conflict list contains hard
register 52 ($f20), from case 40's block-local `k = 13.0f` (pseudo "in block
689", crosses a call, so local-alloc gave it $f20) which overlaps `lim =
131.0f`. That is a hard conflict, independent of priority. With X in $f22 the
rest follows from `find_reg` with no further source change: the eleven values
of the block are allocated in priority order to the lowest free register and
z, x, 60.0 are the last three -> $f20, $f24, $f26, as in the ROM. That is the
33-row "unsteerable" cluster; it was one variable.

`lim` and `v2` cannot be told apart from inside sec31. I used `lim` because
section 5 below shows independently that it is the right family.

### 4. The quotient is its own value

ROM 0x8016DCFC `div.s $f4,$f22,$f0`: the distance stays in $f22 and the
multiplier is in $f4; the scale `k` of the block above was in $f2. Old text
`kd_31 = kd_31 / unk074`.

| spelling | sec31 REG |
|---|---|
| `kd_31 = lim / unk074;` then three multiplies | 4 |
| `x * (lim / unk074)` written three times | 4, byte-identical |
| `lim = lim / unk074` | 10 |
| reusing `k_31` for the quotient | 32 (one pseudo, two registers in the ROM) |

Decided: not the distance variable and not `k_31`. Not decided: named local or
repeated expression.

### 5. `D_80290000.unkE0->unk13C` instead of `extern f32 *D_802900E0f`

`D_802900E0f[0x4F]` was `Gbl.unkE0` declared a second time as its own extern
with a different type. Replaced by the member through the `Ply` struct that
`types.h` already has for `*D_802900E0`, with `f32 unk13C` added at 0x13C
(evidence: `lwc1 $f0,0x13C($v0)` at 0x8016DC40). Byte-identical
(md5 6b62a578 both). This is the only change outside `sections.c`; it is the
second half of `result.patch`.

## The remaining 4 REG rows, and what they prove (not in `ws/`)

0x8016DCBC..0x8016DCE8: the sqrt temporary is `$f2` in the ROM, `$f4` in ours.

Mechanism, read from `global.c` and confirmed in the dumps. The sum
`x2+y2+z2` (lower priority, conflicts with the temporary) prefers $f2, because
its first operand is a block-local in $f2, so `regs_someone_prefers` keeps the
temporary off $f2 in `find_reg`'s first pass -- unless the temporary prefers
$f2 too. The temporary's only source of preferences is `expand_preferences`
on the copy `X = tmp`, i.e. X's own. So the ROM's X has a raw preference for
$f2 somewhere in the function. In the ROM's $f22 code there is one candidate
whose destination is a block-local: case 14's `cvt.d.s $f2,$f22` at 0x8016C1A4,
the `dist < ...` test.

Prediction: X is also case 14's `dist`. Measured (`ub`, `probe/unify.py`):

| merge on top of `ws/` | sec31 | effective | fixable |
|---|---|---|---|
| none | 284, 4 REG | 7530 | 38 |
| case 14 `dist` -> `lim` | **288** | 7526 | 38 |
| cases 14 and 20 `dist` -> `lim` (`xsec_min.patch`) | **288** | 7534 | 38 |
| head `jit` -> `lim` | 284 | 7534 | 38 |
| case 1: squared length in its own variable `sq` | 284 | 7539 | 37 |
| case 1: `sq`, and `d` -> `lim` | 284 | 7558 | 37 |
| head, case 1 (`sq`, `d`, `ax` -> `lim`) | 284 | 7568 | 37 |
| all of the above (`xsec_full.patch`) | **288** | **7572** | 37 |

Dump check for the `xsec_min` state: the temporary's pruned preferences are
`34 36` and it is assigned 34 ($f2); in `ws/` they are `36` only.

`dist` alone as X fails (table in section 3) because merging raises its
priority above case 14's double constant, which then loses $f20 to it; `lim`
supplies the hard $f20 conflict that makes the priority irrelevant. So
sec31's variable, cases 14/20's `dist` and cases 40/44's `lim` are one
variable, and each half of that is forced by a different ROM instruction.

The same reading explains two things outside sec31 that the ROM shows and the
tree did not:

* head 0x8016A14C..0x8016A164: the jitter value is in $f22 though it lives in
  one block and crosses no call (4 REG rows). Same variable.
* case 1: `d` and `ax` are in $f22 and the ROM has no $f20 anywhere in case 1,
  so nothing inside case 1 can push them off $f20 (36 REG rows at baseline).
  Same variable. Separately, 0x8016B100/B134 compute the squared length into
  `$f12` and 0x8016B138 is `sqrt.s $f0,$f12` with `mov.s $f22,$f0` after it: the
  argument is not `d`. With `d = sqrtf(d)` the variable gains a copy
  preference for $f12 and case 1 has a REAL row at 0x8016B150.

These are the one-name-one-pseudo rule applied to $f22: the function has a
single general-purpose float there. I did not apply them to `ws/` because the
brief limits me to sec31; `xsec_min.patch` and `xsec_full.patch` are relative
to the final `ws/`, the resulting files are in `xsec_min/` and `xsec_full/`.
The name `lim` is the tree's, not a claim about the original; if the merge is
taken the variable wants a neutral name. I did not test the other $f22
variables (`hi`, `w`, `v2`, case 2's, the tail's) for membership.

## Tried and dropped

* The lead `lead_kd31_HYPOTHESIS.patch` (difference and distance in `kd_31`):
  right idea, wrong variable. It is the "one sec31 local for both" row above.
* `Vec3 *` temporaries for the two positions: 28 fixable (`probe/v6.py`).
* Reading the recomputation after the if-block in x,y,z order with plain
  members: 12 fixable (`.z` at `4($reg)`), as the pointer audit found.
* Choosing X by name over 30 existing locals (`probe/v3.py`). Kept only as the
  exclusion table; the choice rests on the conflict and preference evidence.

## Contradicts the notes

* "sec31 k-block FP allocation (33/53 REG rows), not steerable": it is one
  variable's identity plus the statement order; no row of it is left.
* "sp28 scaled in place, y doubled" (the +7 shape of 2026-10-30b) had the
  doubling and the adds in an order the ROM excludes; it scored because part
  of the interleaving came out right.
* HANDOFF open item 1, "sec31 (one `mov.s` still missing, one `jal`
  unmerged)": the `jal` is merged (0x8016DB2C `j 0x8016D434` exact since the
  case 7 fix), the `mov.s` is section 3.
* The harness's `w md5` is unsafe with several agents running.

## Open

* In `ws/`: the 4 REG rows above; they need the cross-section merge.
* Undecided by the ROM, recorded so nobody settles them by score:
  the recomputation as plain members in z,x,y order against `f32 *` to the two
  `.y` members in x,y,z order (still byte-identical after my changes,
  `probe/v6.py`; I kept the plain members); chain against two statements for
  `unk084`/`unk078`; named quotient against the expression written three
  times; which of the 32 statement orders; `lim` against `v2` as long as the
  merge of section "remaining 4 rows" is not taken.

## Not verified

* Nothing was built in the repository; `make verify` was not run.
* `Ply.unk13C` is typed from this one load. I did not look for other users of
  `*D_802900E0` in `src/` or check that an existing declaration agrees.
* The pass-internal statements (which `global.c` rule fires) are from reading
  the 2.7.2.3 sources and the real compiler's `.lreg`/`.greg` dumps; I did not
  instrument the compiler. The predictions made from them were then measured.
* The cross-section patches were only measured, not reviewed against each
  section's own evidence beyond what is written above; the agents on sec01,
  sec14 and the head may have conflicting edits.

## Files

* `ws/sections.c`, `ws/types.h` -- final. `sections.final.c`, `types.final.h` are copies.
* `result.patch` -- `diff -u base/sections.c ws/sections.c` then `diff -u
  base/types.h ws/types.h`; checked to reproduce `ws/` from `base/`.
* `xsec_min.patch`, `xsec_full.patch` (+ `xsec_min/`, `xsec_full/`) -- the
  cross-section merges, relative to `ws/`. NOT applied.
* `rank.final.txt`, `dump/` (pass dumps of the final `ws/`).
* `pb VARIANTS.py` -- parallel batch of sec31 texts, one private workspace copy
  each; `ub "steps" ...` -- cross-section merge subsets; `md5.sh`; `try.sh`.
* `probe/tpl.py` (sec31 text builder), `probe/v1..v9.py` + `.out` (the variant
  sets and their results; v1-v4 predate the final text and are superseded by
  v5-v9), `probe/top.py` (ranks an `.out`), `probe/unify.py`,
  `probe/alloc.py` / `probe/vars.py` (allocation order, refs, live length,
  priority, hard register per pseudo / per named local), `probe/blk.py`,
  `probe/rtl1.py` (from the pointer audit).
* `snapshots/` -- intermediate states.
