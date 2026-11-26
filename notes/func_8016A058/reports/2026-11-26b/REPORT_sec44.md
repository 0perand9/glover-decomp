# sec44 (0x8016F02C-0x8016F908) -- report, 2026-11-26

Workspace: `/tmp/opencode/mega/s44/`.  Nothing in the repository was edited,
built or committed.  I did not run `./w rom` / `make verify`; every number below
is from the scratch harness `w` (real compiler, linked at the true address,
compared with the ROM) and from `md5.sh`, which hashes the whole linked
function, so "byte-identical" means all of it and not a window.

## Numbers

| | rows | exact | regs | missing | extra | branch-len | pool | **effective** |
|---|---|---|---|---|---|---|---|---|
| baseline (`base/sections.c`) | 7750 | 7342 | 199 | 20 | 19 | 170 | 0 | **7494** |
| final (`ws/sections.c`) | 7741 | 7386 | 174 | 12 | 10 | 159 | 0 | **7535** |
| final + measurement-only pad (not delivered) | 7743 | 7512 | 174 | 12 | 12 | 33 | 0 | 7535 |

sec44 in `w rank` / `w diag sec44`:

| | rows ROM/ours | exact | REG | BRANCH | REAL | ADD | REM | fixable |
|---|---|---|---|---|---|---|---|---|
| baseline | 567 / 568 | 523 | 20 | 14 | 2 | 9 | 8 | **19** |
| final | 567 / 567 | 564 | 0 | 3 | 0 | 0 | 0 | **0** |
| final + pad | 567 / 567(+2 nops) | **567** | 0 | 0 | 0 | 0 | 0 | 0 |

* sec44 is the ROM's length (it was one word long).
* `w brt`: 11 rows -> 6.  All five sec44 rows are gone (0x8016F1B8, 0x8016F368,
  0x8016F374, 0x8016F544, 0x8016F550).  Each was a real control-flow error.
* sec01 gained 4 exact rows (339 -> 343) from one of the changes (item 2).
* The 3 remaining non-exact rows in sec44 are two absolute `j` and one `bc1f`
  to the tail.  The code ahead of sec44 is two words short (sec31, sec33 -- not
  mine), so their encodings are 8 bytes low.  With two throw-away nops at the
  top of sec44 (`exclude.py pad`) the section is 567/567 byte-identical and the
  function is 7512 exact, 33 branch-len.  The pad is NOT in the delivered file.
* Whole function is now 7729 words against the ROM's 7731; the deficit is
  entirely sec31/sec33.

Steps, each measured on the whole function:

| step | exact | effective | sec44 fixable | sec44 REG |
|---|---|---|---|---|
| baseline | 7342 | 7494 | 19 | 20 |
| items 1, 3-7 (control flow, loops, literals), count still its own variable | 7371 | 7520 | 4 | 7 |
| item 2: the count is case 1's `pick` | 7384 | 7533 | 4 | 0 |
| item 8: `(&D_8029F398[pick])->x` | 7386 | 7535 | 0 | 0 |

## What changed, the ROM evidence, and the pass decision

All in `void sec44(void)`.  `exclude.py` re-applies every alternative named
below to the final file and prints the result (`exclude.out` is its output;
it restores the file).

### 1. `pick` is not initialised to -1, and one path reads it unassigned

**This contradicts the brief's "no uninitialised reads" rule, and the ROM
requires it.**  ROM 0x8016F16C: `lw $a2,D_8029020C; beqz $a2,0x8016F228`, and
0x8016F228 is `bltz $s6`.  Nothing on the path 0x8016F02C -> 0x8016F050 ->
0x8016F16C -> 0x8016F174 -> 0x8016F228 writes `$s6`; in the whole function
`$s6` is written only at 0x8016B304/0x8016B37C (case 1) and
0x8016F160/0x8016F1B4 (here).  So when the first test fails and `D_8029020C`
is NULL the loop bound is whatever the caller left in `$s6`.

Both ways of defining it are excluded:

* `pick = -1;` before the first test (`exclude.py init`): the `li` takes the
  `bc1f` delay slot at 0x8016F054 where the ROM has `sll $v0,$v1,1`, the
  section is one word long, and the count leaves `$s6` (15 REG rows).
* `else { pick = -1; }` on the NULL path only (`init_else`): an
  `addiu $s4,$zero,-1` appears in the delay slot at 0x8016F178 where the ROM
  has `nop`, same 15 REG rows.

The argument does not depend on those two spellings: any defined value needs
an instruction that writes `$s6` on that path, and the ROM has none.  I read
this as an original bug that never fires (the case presumably does not run
with `D_8029020C == NULL` while the timer is past `D_801EEC04`); I did not
check callers.

### 2. The count is case 1's `pick`, not a variable of its own (`n_44`)

ROM: case 1 keeps `pick` in `$s6` (0x8016B304 `addiu $s6,$zero,-1`,
0x8016B37C, 0x8016B398).  In case 1 it crosses no call, so alone it gets a
caller-saved register -- ours had `$a0`.  A callee-saved register for a value
that never crosses a call means the pseudo is live across a call somewhere
else; the only other `$s6` in the function is this section's count, which does
cross calls.  One pseudo has one hard register in this compiler, so they are
one variable.

Measured (`exclude.py own_n`): with its own variable the count goes to `$s7`
and `&D_8029F398[1]` to `$s6` (8 REG rows here), and case 1's `pick` goes back
to `$a0` (sec01 343 -> 339).  Shared: 0 REG rows in sec44, +4 in sec01.
This corrects the header comment in `sections.c`, which listed `n_44` as a
"kept split".  It is evidence that the two are one variable (a function-level
`s32`), not that it was called `pick`.

### 3. No `if (pick >= 0)` around the `i` loop  (this was the extra word)

ROM 0x8016F1B8 `bltz $s6,0x8016F228` jumps to the loop's own entry test, and
0x8016F228 is `bltz $s6,0x8016F360` with `i = 0` in its delay slot.

Pass decision (jump.c `thread_jumps`): a branch to a label followed by a
branch on the same condition is redirected past it only if every insn between
the label and the second branch has an identical insn in front of the first.
With `for (i = 0; i <= pick; i++)` alone, `i = 0` stands between the label and
the loop's entry test (`0 > pick`, the second `bltz`), so the first
branch is left alone and `i = 0` is available for the delay slot.  With the
`if` around it the test comes first: 0x8016F1B8 is threaded to 0x8016F360 and
the second `bltz` gets a `nop` (`exclude.py guard`: sec44 568 rows, 1 ADDED,
and the `w brt` row is back).  That nop was the "one word LONGER".

### 4. The `j` loop is a plain `for` with the quotient first in the body

    for (j = 0; (f32)j < D_801EEC00; j++) {
        u = (f32)j / D_801EEC00;

ROM 0x8016F258..0x8016F278: the entry copy of the test is
`mov.s $f0,$f22; lwc1 $f2,D_801EEC00; c.lt.s $f0,$f2`, then
`div.s $f0,$f0,$f2` runs once on entry (0.0 / D) and again in the `bc1tl`
delay slot at 0x8016F2FC, in both cases on the registers the test just
loaded.  The old source (`if (D > 0.0f) { j = 0; u = 0.0f; do { ...; j = j + 1;
u = (f32)j / D; } while (D > (f32)j); }`) has no division on entry: 4 fixable,
8 REG (`exclude.py dowhile`).

Pass decision (cse.c `cse_around_loop` / `cse_set_around_loop`): when cse1
reaches a loop's bottom test and its jump is the only one to the loop top, it
carries the hash table into the first insns of the body.  A body insn whose
source is already in a register set by the test is rewritten to use that
register, and a copy of the entry test's value into it is emitted in front of
the loop.  `dump/x.i.cse` shows exactly that: insns 17095 and 17098
(`(set (reg 3593) (reg 5520))`, `(set (reg 3594) (reg 5521))`, new uids, code
-1) after the entry copy 17009/17010, and the body's 11005/11007 reading
3593/3594.  loop.c then hoists `(set (reg 5520) (float 0))` out of the `i`
loop (`x.i.loop`: "Insn 17009 ... moved to 17306") = `mtc1 $zero,$f22`, which
leaves the copy as the ROM's `mov.s $f0,$f22`.
The scan stops at the first call or label, so the quotient has to precede the
call; putting another statement that changes the loop's givs in front of it
breaks the section elsewhere (`exclude.py u_late`, 5 fixable).

Not decided by the ROM (byte-identical, md5 a30b4383f045): `while` instead of
`for`; the test written `D_801EEC00 > (f32)j`; and no `u` at all, the quotient
written out in both arguments (`exclude.py while`, `gt`, `u_inline`).  I kept
`u`.

### 5. `1.0f` is a literal in both loops; `lim` and `limb` were not variables

ROM 0x8016F23C: the 1.0 (`D_801080C0`) is loaded into `$f20` inside the `i`
loop's pre-header, after the entry `bltz` and between `addiu $s7,$s5,0xC` and
`addu $s3,$s5,$zero`.  ROM 0x8016F518: the node loop's 1.0 (`D_801080CC`) is
loaded after that loop's entry `beq`, with `li $s5,10` and `mtc1 $zero,$f22`.
An assignment before the `for` is emitted ahead of the entry test, which is
where ours had both loads.

Pass decision (loop.c `scan_loop` / `move_movables`), read off `dump/x.i.loop`:

    Loop from 10993 to 11090: 38 real insns.        (j loop)
    Insn 11031: regno 3609 (life 1), move-insn savings 1  moved to 17304      <- 1.0
    Loop from 10976 to 11155: 68 real insns.        (i loop)
    Insn 17304: regno 3609 (life 45), ... halved since already moved  moved to 17312
    Loop from 11463 to 11762: 119 real insns.       (node loop)
    Insn 11488: regno 3763 (life 3), move-insn savings 3  moved             <- 10
    Insn 11582: regno 3797 (life 14), move-insn savings 2  moved            <- 1.0
    Insn 11662: regno 3813 (life 13), done move-insn matches 11582          <- the 1.0 of `1.0f / count`
    Insn 11598: regno 3799 (life 3), move-insn savings 1  moved             <- 0.0
    Loop from 11172 to 11443: 75 real insns.        (D_802996E8 loop)
    Insn 11416: regno 3752 (life 1), move-insn savings 1 not desirable      <- 1.0 stays, as ROM 0x8016F4C0

So the literal's own temporary is hoisted by loop.c, equal constants in one
loop are merged (`combine_movables`), and the one `li.s` per loop is why
`1.0f - tb` and the three `1.0f / count` share `$f20` and one pool entry.
`exclude.py lim`: 6 fixable (load ahead of the test, `$f20`/`$f22` swapped);
`exclude.py limb`: 4 fixable.

This is a counter-example to MATCHING_GUIDE "a loop-invariant constant sitting
in a callee-saved register means the original source had a local": here three
of them (`$f20`, `$f22`, `$s5`) are plain literals, and a local is what the ROM
excludes.  The discriminator is where the load sits relative to the loop's
entry test.

### 6. Everything from the `D_802996E8` loop to the `unk0E0` block is inside `if (D_8029020C != NULL && D_8029020C->unk000 != 0)`

ROM 0x8016F368 and 0x8016F374 are `beqz ...,0x8016F79C`, the
`D_801EEC04 + D_801EEC04 + 1.0f <= ...` test.  Ours had
`if (... == NULL || ... == 0) { return; }`, which skips the last two blocks
(the `func_80195D50` loop and the `func_80167604(0x25)` block) and goes to the
tail: a behavioural difference, classed BRANCH so it never counted.
`exclude.py return`: 2 `brt` rows back, effective 7533.
The `unk0E0` block is inside too: 0x8016F728/73C/748 also go to 0x8016F79C,
and with the block after the `if` the two leading branches target 0x8016F720
instead (`exclude.py third_out`, same 2 rows).

### 7. Node loop: the `unk0F == 10` block is not inside `if (D_802901FC == 0 && in->unk0D != 0)`

ROM 0x8016F544 `bnez $v0,0x8016F5C8` and 0x8016F550 `beqz $v0,0x8016F5C8`;
0x8016F5C8 is `lbu $v0,0xF($s2); bne $v0,$s5,...`, the `== 10` test.  Ours
skipped that block (target 0x8016F700).  Same shape as the `D_802996E8` loop
above it, where the `& 0x400` block already stood outside.
`exclude.py nest10`: 2 `brt` rows back.  Whether the first test is one
`A && B && unk0F != 10` or `if (A && B) { if (unk0F != 10) ...` is not decided
(`split10`, byte-identical).

### 8. `(&D_8029F398[pick])->x` instead of `ve = &D_8029F398[pick]; ve->x`

ROM 0x8016F1BC: `sll $v0,$s6,1` (delay slot), `la $v1,D_8029F398`,
`addu $v0,$v0,$s6`, `sll $v0,$v0,2`, `addu $v0,$v0,$v1`, then `0/4/8($v0)`.
Ours had the `la` after the second shift (2 ADDED + 2 REMOVED).

Pass decisions.  expand: for `p = &a[i]` (`binop:` in expr.c) the symbol is a
constant operand and only `expand_binop` puts it in a register, after the
multiply insns; for an lvalue `*(a + i)` the sum comes back unevaluated under
EXPAND_SUM and `memory_address` emits the symbol's register first
(`x.i.rtl` insn 10896 before 10898..10902).  sched1: every insn of the address
is promoted to launch priority, so each tie is settled by LUID, the higher one
being emitted later.  `dump/x.i.sched`, final file:

    ready list at T-30: 10896 (7f000001) 10902 (7f000001), now 10902 10896
    ready list at T-31: 10896 (7f000001) 10901 (7f000001), now 10901 10896
    ready list at T-32: 10896 (7f000001) 10899 (7f000001), now 10899 10896

The `la` (10896) loses all three and heads the block: `la, sll, addu, sll,
addu`.  dbr then steps over the two-word `la` and takes the first shift for
the `bltz` slot, which is the ROM's order.  With `ve = &D_8029F398[pick]` the
`la` has the highest LUID and wins the first tie instead
(`10898 (7f000001) 10900 (7f000001), now 10900 10898` in that dump).
I saw the insn order in the dumps; I did not trace which line of
`memory_address` / `LEGITIMIZE_ADDRESS` emits the symbol first.

Excluded (`exclude.py`): `ve = &D_8029F398[pick]`, `ve = D_8029F398 + pick`,
a block-scoped `Vec3 *vq = &D_8029F398[pick]` (all three the same bytes, 4
fixable); `D_8029F398[pick].x` (10 fixable: three `lui $at; addu` accesses, no
pointer); `ve = D_8029F398; ve += pick` (0 fixable but base and sum share a
register, 4 REG).
Not excluded, byte-identical: `ve = D_8029F398; ve[pick].x` (`elem_base`).  I
took the form with no local.  It is the idiom the first arm of this case
already needs: `(&D_8029F398[D_8028FBD8.unk12])[1].x` cannot be
`D_8029F398[D_8028FBD8.unk12 + 1].x` (`exclude.py plus1`: 6 fixable, the ROM
scales `unk12` and uses `D_8029F3A4` as the symbol).

### Housekeeping in sec44

Unused `Rec *r;`, `f32 t;`, `f32 lim;`, `f32 limb;` removed (no byte changes).
Comments rewritten to state the constraints above; the two stale comment
blocks about the do-loop and "+185" are gone.  Two lines of the header comment
at the top of `sections.c` were corrected (`n_44`, `limb`); no code outside
`sec44` changed, and `tail.c`, `head_wip.c`, `types.h` are untouched.

## Tried and dropped

| attempt | result |
|---|---|
| count as its own variable `n_44` | 7372 exact / 7521 eff; 8 REG here, sec01 -4 |
| `pick = -1` first / on the NULL path | 7365 / 7514 both; 1 REAL + 15 REG (item 1) |
| `if (pick >= 0)` kept around the loop | 7385 / 7534; +1 word, 1 `brt` row |
| `lim` / `limb` locals | 7380 / 7530 and 7383 / 7533 |
| old do-while `j` loop | 7367 / 7523; 4 fixable, 8 REG |
| early `return`; `unk0E0` block outside; `== 10` nested | 7384 / 7533 each, 2 `brt` rows each |
| `ve = &D_8029F398[pick]` and two respellings | 7384 / 7533, 4 fixable |
| `D_8029F398[pick].x` | 7374 / 7529, 10 fixable |
| else arm of the `i` loop as `D_8029F398[i].x` | 7277 / 7477, 12 fixable (no `$s3` walk) |
| `ta` and `tb` as one variable | 7376 / 7525, 10 REG (operands of both `div.s` swap) |
| `D_8029F398[unk12 + 1]` in the first arm | 7335 / 7489, 6 fixable, 34 pool rows |

## What remains in sec44

Nothing structural, no register rows, no `brt` rows.  Three rows differ only
because sec31 and sec33 are one word short each; shown with the pad.

Byte-identical alternatives I could not decide, one of each kept:

* `u` as a variable, or the quotient written twice.
* `for` or `while` for the `j` loop; `(f32)j < D` or `D > (f32)j`.
* else arm of the `i` loop: `ve = &D_8029F398[i]; ve->x` (kept, as the brief
  said to leave that site) or `(&D_8029F398[i])->x` with no `ve` in the
  section at all (`exclude.py else_amp`).
* `(&D_8029F398[pick])->x` or `ve = D_8029F398; ve[pick].x`.
* one `&&` chain or a nested `if` for the `unk0F != 10` test.

`ta`, `tb`, `tc` are still three variables; merging `ta`/`tb` is excluded,
`tc` I did not test.  The two `{ Vec3 *vp = &D_802902D8.unk034; ... }` blocks
are as I found them.

## Where the notes are wrong or incomplete

* Brief / HANDOFF "sec44 +1 word, needs correcting": it was the nop after the
  second `bltz`, caused by the `if (n >= 0)` wrapper (item 3).
* `sections.c` header: `n_44` and `limb` listed as kept splits.  `n_44` is
  case 1's `pick`; `limb` (and `lim`, listed as a dropped split) are literals.
* The in-file comment "sec44 inner do-loop" and the HANDOFF line "sec44
  do-loop + else arm" describe a do-while with a guard; the ROM's shape is a
  `for` loop and the guard is the loop's own duplicated entry test.
* All five sec44 rows `w brt` listed were real.  Three of them (0x8016F368,
  0x8016F374 and the pair at 0x8016F544/550) were behaviour differences: the
  old source returned early and skipped blocks the ROM executes.
* MATCHING_GUIDE's hoisted-constant rule, see item 5.
* The brief forbids uninitialised reads; the ROM has one here (item 1).

## Not verified

* No real-ROM build; the repository is untouched.
* Pass mechanisms: `thread_jumps`, `cse_around_loop` and the expand order were
  read in the gcc 2.7.2.3 sources and checked against `cc1-sn0001`'s own `-da`
  dumps and against the excluded variants.  I did not step through any of
  them, and did not use the `gccdbg` build.
* Item 1's claim that the unassigned path is unreachable in practice.
* That the shared variable was a function-level local in the original; the
  ROM only shows that case 1 and case 44 use one pseudo.
* `w brt` matches targets through the LCS alignment; I checked the five sec44
  targets against the ROM listing by hand, not the six that remain elsewhere.
* The harness leaves `/tmp/tmp.*` build directories behind; I did not remove
  them because other agents' runs use the same pattern.

## Files

    ws/sections.c        final (sec44 + two header-comment lines); sections.final.c is a copy
    result.patch         diff -u base/sections.c ws/sections.c  (checked: reproduces ws/ from base/)
    exclude.py           re-measures 26 alternatives against the final file; exclude.out is its output
    md5.sh, ws/md5.py    md5 of the linked function for the current ws/
    try.sh               one-off substitution + score + md5
    score.final.txt, rank.final.txt, diag.final.txt, brt.final.txt
    rom_a.txt, rom_b.txt ROM disassembly of the section
    dump/                cc1 -da dumps of the final file
    snap/                intermediate states (v1 control flow only, v2 + pick, v3 + lvalue form)
