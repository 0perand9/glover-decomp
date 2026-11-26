# func_8016A058 -- wrong-target branches and minor-section leftovers

Workspace `/tmp/opencode/mega/brt4/`.  Nothing in the repository was edited,
built or committed; every number is from the scratch harness `w`.

## Which base each number is on

| base | what it is | untouched `w score` |
|---|---|---|
| OLD | the workspace I was given (`oldbase/`) | 7750 rows, 7342 exact, 199 regs, 20 missing, 19 extra, 170 branch-len, 0 pool, **7494 effective** |
| NEW | repository commit 8a40704 (`base/`, identical to `/tmp/opencode/mega/merge2/ws/`) | 7734 rows, 7640 exact, 82 regs, 3 missing, 3 extra, 6 branch-len, 0 pool, **7640 effective** |

I re-measured the untouched NEW base myself before re-applying anything (7640,
as stated).  `result.patch` is against NEW.  Unless a line says OLD, every
measurement below was taken on NEW.

## Result (NEW base)

| | rows | exact | regs | missing | extra | branch-len | pool | effective |
|---|---|---|---|---|---|---|---|---|
| NEW untouched | 7734 | 7640 | 82 | 3 | 3 | 6 | 0 | 7640 |
| NEW + `result.patch` | 7731 | **7709** | 22 | 0 | 0 | 0 | 0 | **7709** |

* `w rank`: total fixable 13 -> **0**; all 41 sections "nothing fixable left".
* `w brt`: 6 differing branch rows, 4 reaching different code -> **0 and 0**.
* The 22 remaining rows are register rows: sec40 12, sec03 6, sec02 4.
* md5 of the linked `.text`: `916091416a9e90bae115b2d2c4d1c681` (`final/md5.txt`).

Per section, NEW untouched -> final (exact / rom):

    head  509 -> 519 / 519     sec20 383 -> 388 / 388     sec41  39 ->  53 / 53
    sec01 380 -> 381 / 381     sec27  99 -> 112 / 112     tail  279 -> 297 / 297
    sec02 231 -> 234 / 238     sec35 180 -> 181 / 181
    sec07  54 ->  55 /  55     sec36 149 -> 151 / 151
    sec14 287 -> 288 / 288     30 of 41 sections unchanged

Running total as each item went in: 7640 -> 7641 (sec07) -> 7642 (sec35) ->
7644 (sec36) -> 7654 (head) -> 7668 (sec41) -> 7669 (sec14) -> 7682 (sec27)
-> 7687 (sec20) -> 7688 (sec01) -> 7706 (tail) -> 7709 (sec02).

## Part 1: branches that reached different code

### 0x8016BF0C, sec07 -- a missing call (not a goto)
ROM: `bnez $v0, 0x8016CAA4`, and 0x8016CAA4 is case 20's
`jal func_80167604; li $a0,3; j tail`.  Our arm was `{ return; }`, so it went to
the tail.  Change: `if (func_8016536C(3) != 0) { func_80167604(3); return; }`.
jump2 cross-jumps it with case 20's copy; no label, no goto.  7640 -> 7641, the
row is exact.  Same kind of finding as the sec42 report's 0x8016BF44.
This changes what case 7 does; the evidence is the branch target only.

### 0x8016EBA0, sec35 -- the second `if` is inside the first
ROM: the `0.1 < sqrtf(..)` test's `bc1f` goes to the tail, not to the
`unk0D8->unk000 != NULL` test at 0x8016ECDC.  Change: that block moved inside
the speed test.  7641 -> 7642, sec35 181/181.

### 0x8016EF98 and 0x8016EFB8, sec36 -- nesting, and the goto is not needed
ROM: both go to 0x80170238, case 40's `unk038 != 0 && D_801EC740 == 1` test.
Ours returned on `unk02 == 0` and ran the `unk058.y` store on every other path.
Change: the countdown is nested, the store belongs to the `== 0` arm, and the
`unk038` test always runs.  7642 -> 7644, sec36 151/151.

Measured both spellings of the shared tail on NEW: keeping
`/* TAIL-> L80170238 */` + `/* LABEL L80170238 */`, and writing the three-line
`if` out in sec36 with no label.  **Identical md5.**  The ROM decides the
nesting; it does not decide goto versus written-out.  I delivered the
written-out form (ordinary structure, jump2 keeps case 40's copy) and removed
the label line from sec40.

### 0x80170024, sec40 -- already fixed by the merge
On OLD I traced this to `func_801BB064()` being called with no argument: the
callee is `void func_801BB064(NodeQ *n)` in `src/code_801B7B40.c`, and with the
argument the tested pointer lives in `$a0`, which is what lets reorg skip the
reload at the branch target.  OLD: 7498 -> 7509, and the same fix cleared two
head rows.  NEW already has it; nothing in my patch.

## Part 2: structural leftovers

### head (3 -> 0, 519/519) -- the clamp is the macro clamp
ROM 0x8016A278..0x8016A2F0: four evaluations of `unk10 + func_80147000(0xD) - 6`,
tested `< 0xA0`, `< 0xC8`, `< 0xA0`, all four reads at `0xC($s0)`, one store
through `$s1 = $s0 + 0xC`.  That is
`D_8029014C[1].unk10 = MIN(MAX(0xA0, D_8029014C[1].unk10 + func_80147000(0xD) - 6), 0xC8);`
-- the same shape case 33 already uses for this slot.  The `tp` / `ti` locals
and the hand-written if-chain are gone.  7644 -> 7654.

### sec41 (2 -> 0, 53/53)
The record is indexed in place and `unk4C` is on the left of `>`.
Each half is needed, measured on NEW:

| spelling | effective | sec41 |
|---|---|---|
| pointer local `e`, `lhs < unk4C` (base) | 7654 | 39/53, 2 fixable |
| in place, `lhs < unk4C` | 7662 | 47/53, 2 fixable, 5 reg |
| pointer local, `unk4C > lhs` | 7659 | 44/53, 0 fixable, 9 reg |
| in place, `unk4C > lhs` | **7668** | **53/53** |

### sec14 (2 -> 0, 288/288) -- `D_8028FBE0` is `Tmr.unk08`
ROM 0x8016C3B4..C0: `lw unk0DC; sw D_8028FBE0; lw 0x4($v0)`.  Ours hoisted the
second load above the store.  sched's `true_dependence` lets a varying-address
struct load pass a store to a fixed scalar, and not a store to a struct member.
`types.h` already declares the member (`Tmr.unk08`) and the head already writes
it that way; sec14 used a separate `extern s32 D_8028FBE0`.  All four sec14
uses are now `D_8028FBD8.unk08` and the extern is deleted.  7668 -> 7669.
The 72/72 window from the pointer-audit report is untouched (I did not edit
that statement).

### sec27 (1 -> 0, 112/112) -- one compound assignment
ROM 0x8016D474 copies the compared `unk070` into a second register, the three
arms add into a fresh `$f0`, one store goes through the `unk0D8` loaded for the
test.  That is
`unk0D8->unk070 += MIN(MAX(-unk0D0->unk4C, (unk0D8->unk074 - unk0D8->unk070) / 4.0f), unk0D0->unk4C);`
inside `if (unk074 != unk070)`.  Five locals (`a`, `a1`, `b`, `lim`, `cp27`) are
gone and all 13 register rows with them.  7669 -> 7682.  `+=` and `x = x + ..`
are byte-identical (same md5).

### sec20 (1 -> 0, 388/388) -- three things
1. `div` is the function-wide float: ROM `div.s $f22,$f22,$f0`.  7682 -> 7685.
   On OLD this same edit LOST 16 (7557 -> 7541) because the float was not yet
   shared across cases; it only works on NEW.
2. `D_8028FBD8.unk14 = -1` was written in both arms of `if (prev != -1)`; one
   store after the `if` is byte-identical (same md5).  Kept the single store.
3. 0x8016CD74 `xori $v0,$s0,3; beqz $v0`.  **Read this one critically.**
   `mips.c` `gen_int_relational` emits the XOR only when the comparison's value
   is wanted; a branch on reg != const is `li; beq`.  Measured on NEW:

   | spelling | result |
   |---|---|
   | `if (prev != 3)`, `prev ^ 3`, `prev != D_8028FBD8.unk14`, `(u8)(prev != 3)` | `li; beq` (identical md5, 7685) |
   | `chg = prev != 3; if (chg)` after the store | ROM bytes, 7687 |
   | the same before the store | identical md5 |
   | `(prev == 3) != (D_8028FBD8.unk14 == 3)` | identical md5 |

   So the ROM requires a value-producing comparison, and three spellings give
   it.  I delivered the flag local `chg` because it is the plainest, but it is
   a single-use local and the ROM does not choose among the three.  If that is
   not acceptable, reverting it costs exactly these 2 rows.

### sec01 (2 -> 0, 381/381) -- the -1 arm comes first
ROM 0x8016B2DC is `li $v0,2` ahead of `sh $zero`; ours had them the other way.
Statement order does not matter (all six orders measured on OLD, same bytes).
The cause is in reorg.c: with `ev = -1` as the trailing `else`, the last arm
ends in `j store`, `fill_simple_delay_slots` skips the two-word `sh` and takes
the `li` into the slot, and when the jump is deleted the `li` lands after the
`sh`.  Written `if (lim == 0.0f) { ev = -1; } else { .. }` the last arm falls
into the store.  I predicted this from the source before measuring.  NEW:

| spelling | effective | sec01 |
|---|---|---|
| trailing `else { ev = -1; }` (base) | 7687 | 380/381, 2 fixable |
| `-1` arm first | **7688** | **381/381** |
| `ev = -1;` ahead of the test | 7686 | 379/381, 2 REAL |

Not changed: this block still mixes `ev` with direct stores and two
`goto L8016B2F0`.  On OLD I tried direct stores in every arm; the last arm then
cannot produce `li; sh; sb` (all four insns have sched priority 1, so the order
is source order).  I did not find a goto-free form.

## Beyond the list: register rows in my sections

These were not on the list.  Both are in sections I own and both are in
`result.patch`; they are separable (tail.c is only this; sec02 is one hunk
pair).

### tail (18 reg -> 0, 297/297) -- the jitter uses the function-wide float
ROM 0x801714CC..D4: `mtc1 / cvt.s.w / div.s` all into `$f22`, with no call
between the set and the use.  A callee-saved register for a value that never
crosses a call means the pseudo is shared with one that does; the head's
jitter at 0x8016A14C is the same idiom in the same register.  NEW:

| spelling | effective | tail |
|---|---|---|
| inline `(f32)(..) / t` (base) | 7688 | 279/297 |
| `lim = (f32)(..) / t; x += lim` | 7697 | 288/297 |
| `lim = (f32)(..); lim = lim / t; x += lim` | **7706** | **297/297** |
| the same with a private variable | 7694 | 285/297 |

The private-variable row is the exclusion: the sharing is required, not just
better.  `lim = ..; lim /= t; x += lim` is byte-identical to the third row.

### sec02 (7 reg -> 4) -- a reversed comparison, and the quotient
* 0x8016C578 is `c.lt.s diff,limit; bc1f out`.  Ours was
  `diff > r1 + r2 * 3.0f`, which compiles to the same opcode with the operands
  swapped, so it was classed as a register row.  It is a logic error: the ROM
  runs the arm when the height difference is BELOW `r1 + 3*r2` (with the next
  test: between `r1 + r2` and `r1 + 3*r2`).  Now `<`.  7706 -> 7707.
* 0x8016C84C / C870 divide and negate in `$f22`: the quotient is the
  function-wide float.  7707 -> 7709.  A private variable gives `$f2`
  (measured).  `f(-lim)` and `lim = -lim; f(lim)` are byte-identical.

## Open

* **sec02, 4 rows**: the `sqrtf` result is in `$f14` in the ROM
  (0x8016C824..C84C) and `$f2` in ours.  I could not explain it; `$f14` is
  late in the allocation order, so either a preference or conflicts I did not
  identify.  Not traced in the dumps.
* **sec40 (12 reg) and sec03 (6 reg)**: not investigated at all.
* **sec01**: `ev` + two gotos, see above.
* **sec20**: the `chg` spelling, see above.
* `D_8028FBFE`, `D_8028FBE4`, `D_8028FBE8`, `D_8028FBF0`, `D_8028FBDC`,
  `D_8028FBF6` are still scalar externs at addresses inside `Tmr`
  (0x8028FBD8).  Same category as the `D_8028FBE0` I fixed; `unk0C`/`unk10`
  fit in the existing `pad0C[6]` without changing the size, the others need
  the struct extended.  I did not touch `types.h`.
* Pre-existing, unchanged by me: `-Wall` reports unused `best` (sec01), `rad`
  and `vy` (sec14), `r`, `sg`, and "`pick` might be used uninitialized".

## Not verified

* No real-ROM build and no `make verify`.
* cc1's diagnostics with `-Wall` are identical to NEW's (`warn.base.txt`,
  `warn.ws.txt`); the harness itself discards stderr.
* The per-section probes (`probe.py` / `secdiff.py`) were not re-run on the
  edited sections, and I did not check that `head_wip.c` compiles standalone
  now that it uses `MIN`/`MAX` from the `sections.c` preamble (the wired file
  does).
* sec07, sec35, sec36 and sec02 change behaviour.  The evidence for each is
  ROM branch targets and operand order; I did not study what the cases do.
* The reorg.c account for sec01 and the sched account for sec14 come from
  reading the gcc 2.7.2.3 sources and from the measured exclusions, not from
  tracing the passes.
* OLD-base findings that the merge superseded (the `func_801BB064` argument,
  case 1's squared-length variable, the shared float in the head / sec01 /
  sec14 / sec20, `pick` shared with sec44's count) were reached independently
  and agree with NEW, but none of that is in my patch and I did not re-derive
  it on NEW.

## Files

    result.patch            diff -u base/ ws/ for sections.c, head_wip.c, tail.c (types.h unchanged)
                            verified: applied to the repo's files at 8a40704 it reproduces ws/ exactly
    ws/                     final state (sections.c, head_wip.c, tail.c)
    base/                   NEW base (8a40704)        oldbase/   the base I started on
    final/                  final sources, md5.txt, newbase_untouched.txt, final.txt (score/rank/brt)
    prerebase/              my state on OLD and old_base.patch (7457 exact / 7612 effective on OLD)
    rb.*.c                  NEW-base snapshots after each item
    dump/                   cc1 -da dumps of the final state
    wd LO HI [-v]           secdiag over an address range (`w diag head` does not work)
    wm                      md5 of the linked .text (own temp dir; `w md5` guesses the dir)
    wr                      non-branch mismatching rows per section
    wwarn DIR               cc1 -Wall diagnostics for DIR's sources
