# Pointer-local audit, func_8016A058 (2026-11-26)

Workspace `/tmp/opencode/mega/ptrs/`. Everything below was measured with `./w`
(real compiler, linked at the true address, compared against the ROM) and with
`./md5.sh`, which hashes the linked function so "byte-identical" means the whole
7,731-instruction function, not a window. The repository was not built or
verified; nothing outside this directory was written.

## Numbers

| | rows | exact | regs | missing | extra | branch-len | pool | fixable (`w rank`) |
|---|---|---|---|---|---|---|---|---|
| baseline (`sections.base.c`, `tail.base.c`) | 7779 | 7262 | 306 | 48 | 48 | 114 | 1 | 118 |
| final (`ws/`) | 7771 | 7291 | 281 | 40 | 40 | 118 | 1 | 98 |

`w rank` rows that changed (rom / exact / REAL / ADD / REM / fixable):

| section | baseline | final |
|---|---|---|
| sec30 | 178 173 0 2 2 **4** | 176 176 0 0 0 **0** |
| sec31 | 298 219 1 10 10 **21** | 294 243 2 6 5 **13** |
| sec33 | 561 519 3 5 5 **13** | 559 533 0 3 4 **7** |
| sec14 | 289 284 2 1 1 **4** | 289 287 0 1 1 **2** |
| sec20 | 388 381 1 0 0 **1** | 388 383 1 0 0 **1** |
| head | 519 504 3 0 0 3 | 519 499 3 0 0 3 |
| sec32 | 103 103 0 0 0 0 | 103 97 0 0 0 0 |
| sec42 | 881 716 8 19 20 47 | 881 710 8 19 20 47 |

The shared tail is aligned in both (all `j func_80171480` rows exact). Three
sections lost exact words with REAL/ADD/REM unchanged (head 5, sec32 6, sec42
6). sec32's six are all BRANCH in `w diag`; I did not itemise the other two,
but nothing in them was edited and the cause is the same: code in
0x8016DCE8..0x8016DF3C is now one word late. That is a length effect and it is explained, not hidden: sec31 used to be
`+2` (its `jal func_8017797C` is not merged into case 17's, a known open item)
and `-2` (both `mov.s` at 0x8016DCDC/0x8016DCE8 missing); it now has the first
`mov.s`, so it is `+1` from 0x8016DCE8. sec33 used to be `+1` at 0x8016DF3C and
`-1` at 0x8016E574; its head is now exact, so it is only `-1` at 0x8016E574.
The two cancel at the tail. `sec42` itself was not edited
(`void sec42` is identical to the baseline text).

Order of the steps and what each one did to the bytes:

| step | exact | fixable | note |
|---|---|---|---|
| baseline | 7262 | 118 | md5 583a55b5 |
| sec30: `+=` first, `py30` gone | 7265 | 114 | sec30 0 fixable |
| `pfb` -> `D_8028FA00.unk13C/.unk140` member stores | 7265 | 114 | byte-identical to the step before (also checked on the bare baseline: md5 583a55b5 both) |
| sec14: plain members + `MIN(MAX())` divisor, `yp`/`pyb`/`dv_14` gone | 7190 | 104 | site 72/72; sec31 gains the first `mov.s` (+1 word) -> tail one word late, 216 branch-len |
| sec31: plain members, recompute order z,x,y, `pya`/`pyb` gone | 7190 | 104 | byte-identical (md5 2c2f574c both) |
| sec35 respelled, sec34 leftovers, `bp` -> `D_8028FBD8.unk14`, `D_8028FBEC`/`D_8028FAC8`/`D_8028FAD0` externs gone | 7190 | 104 | byte-identical |
| sec33: `MIN`/`MIN(MAX())` member stores, `ip`/`hp`/`ti`/`vt`/`e4` gone | 7289 | 98 | head 48/48, sec33 one word shorter -> tail aligned again |
| sec20: `kind` is case 1's `prev` (not a pointer item, see below) | 7291 | 98 | md5 06e7533f |

## Verdict per pointer

### `py30` (sec30) -- lever, removed
ROM 0x8016D618..0x8016D6B4, straight line, no call: `la $a0,D_8029F9B0` at
0x8016D654, `lwc1 $f8,0($a0)` 0x8016D684, `swc1 $f8,0($a0)` 0x8016D6A4 (two
uses); the three `D_8029F978.unk058` stores and both `flags` accesses absolute;
`D_802902D8.unk058.x` through `$a1` (two uses), `.y/.z` absolute.
Prediction: the anchor is the first member address of the symbol in the block,
so `unk034.y` is in a register only if the `+=` is the first `D_8029F978`
reference; left after the zeroing the anchor is `unk058.z`, used once.
Measured: plain `+=` in its old place 7247 (sec30 17 fixable, `unk034.y`
absolute); plain `+=` as the first statement 7265, sec30 176/176. The pointer
version had 4 fixable rows there (the `flags` load two words early). The
pointer was a stand-in for statement order.

### `pfb` (sec31) -- lever, removed; the cause is a member store
ROM 0x8016DC64..0x8016DC70: the skipped block is `sh $v0,-0x4C0($at)`,
`swc1 $f12,-0x4C4($at)`. No call, no byte store, no block copy -- three of the
four candidates are excluded by the ROM itself. After the block all six
coordinates are reloaded (0x8016DC74..0x8016DCA4).
Mechanism (cse.c `invalidate_skipped_block` / `invalidate_skipped_set` /
`note_mem_written`): when cse goes around the block it only looks at each
store's address. A member store's address is a pseudo set inside the skipped
block, so it has no known constant, `cse_rtx_addr_varies_p` is true,
`nonscalar` is set and promoted to `all`: every memory value is dropped. A
scalar global is `(mem (symbol_ref))` and only invalidates itself.
The symbol is already known: `src/code_8011AB30.c` (matching) recovers `Aud` at
0x8028FA00 with `unk13C`/`unk140`, and func_80160EFC forms `&D_8028FA00` as
`addiu $a0,$s0,-0x13C` off a register holding 0x8028FB3C (0x801621E4..0x8016220C),
which only one symbol can produce.
Measured: `D_8028FA00.unk140 = 2; D_8028FA00.unk13C = 0.0f;` is byte-identical
to the pointer store; a plain scalar `D_8028FB3C = 0.0f` loses the reload
(7153, sec31 REM 19). `probe/p31.c -DSTORE=...` shows the same three ways.
Because one object cannot be declared twice, `D_8028FAC8`/`D_8028FAD0` (sec33)
became `D_8028FA00.unk0C8/.unk0D0`: byte-identical.

### `pya`, `pyb` (sec31) -- not required; replaced by plain members, with a forced statement order
ROM 0x8016DB34..0x8016DCA4: `la $a0,&D_8029F978.unk034.y`, `la $v1,&D_802902D8.unk034.y`,
three uses each (load, store, reload after the if-block); `.x/.z` of both
absolute at all three sites. No loop; calls only before the block.
Prediction from the table: plain members give exactly that, the `.y` addresses
being the first referenced (the 60.0 test). Measured: not quite -- plain members
with the recomputation in x,y,z order put `.z` at `4($a0)`/`4($v1)` at all three
sites (7151 before the sec14 change, 7179 after).
Why, traced with an instrumented `find_best_addr` (`gccdbg/`, `probe/p31.fba.txt`):
cse1 processes the code after the if-block's join label on two paths that go
around the block and then once more as a block of its own. In that last scan a
`.y` access's fresh address pseudo (already a copy of the anchor, with a
REG_EQUAL constant) makes the anchor's constant known; a later `(plus anchor 4)`
is then folded to the constant and replaced by the cheapest equivalent in the
table, which is the `.z` address pseudo left over from the first block. That
pseudo stays alive, and in cse2 its presence stops every `(plus anchor 4)` from
refolding. A sibling read *before* the anchor access cannot be folded yet and
stays `(plus anchor k)`, which cse2 makes absolute. So with plain members `.y`
must be recomputed last. The pointer spelling avoids it because `*pya` creates
no address pseudo.
Measured (after the sec14 change, so `pyb` is no longer shared):

| spelling | result |
|---|---|
| pointers, recompute x,y,z | 7190, md5 2c2f574c |
| plain, recompute **z,x,y** | 7190, md5 2c2f574c -- byte-identical |
| plain, recompute x,z,y | 7182: 8 REG rows worse (the x and y differences swap `$f8`/`$f6`) |
| pointers, recompute x,z,y | 7182, same counts as the row above (md5 not compared) |
| plain, recompute x,y,z | 7179, sec31 25 fixable: `.z` at `4($reg)` at all six references |

The ROM cannot tell the first two apart. Per the brief the plain one is kept;
the comment in the source records why the order is what it is. This is the one
verdict that rests on "identical bytes" rather than exclusion: if z,x,y is
judged an implausible thing to have written, the pointer pair with x,y,z is
the only other spelling found.

### `pyb` reused in sec14, and `yp` -- levers, removed
ROM 0x8016C1BC..0x8016C2D8: `la $s0,&D_8029F978.unk058.y`, `lwc1 0($s0)`;
`addu $v0,$s0,$zero` at 0x8016C24C, before the first branch of the clamp;
three `div.d`, then one `cvt.s.d` + `swc1 $f0,0($v0)` at the join 0x8016C2A4;
the -15 arm stores `0($s0)`; the read after the join is absolute.
That is one assignment with a conditional right-hand side:
`store_field` makes the address pseudo before expanding the right-hand side
(expr.c), cse1 turns it into a copy of the block's anchor, and the store sits
in the join block where nothing knows the copy.
`D_8029F978.unk058.y = (f32)(D_801EEC40 * 84.0 / 0.05 / MIN(MAX(unk0D0->unk00, 10.0f), 15.0))`
gives 72/72 in that window and fixes sec14's two REAL rows. fold distributes
the division into the arms (the three `div.d`) and evaluates the numerator once
before them (the `div.d ... $f20` in the delay slot at 0x8016C254), so `dv_14`
is not a variable either. `yp` is the plain member, which is the block's first
`D_8029F978` member address.
Side effect: with `pyb` no longer shared between two cases, sec31 gains the
ROM's `mov.s $f2,$f0` at 0x8016DCDC and its `la` pair comes out in ROM order;
sec31 21 -> 13 fixable.

### `vl` (sec35) -- required, kept, respelled
ROM 0x8016EB4C..0x8016ECA8: `la $s0,&D_802902D8.unk058` with three uses (the
sqrtf test's x, and the scale's x load and store, after four calls and six
branches on the fall-through path); y and z absolute everywhere.
Plain members cannot produce it: `.z` already has an address pseudo from the
test, and when cse1 rescans from the label after the test's `sqrtf` call the
scale's plain `.x` access teaches it the anchor's constant, after which `.z`
is rewritten to the old pseudo -> `8($s0)` at three sites (measured: sec35 0 ->
7 fixable). The orders that avoid it (z first) emit z first. Through a pointer
no member address pseudo exists and y, z fold to constants in cse1.
Kept as `vl = &D_802902D8.unk058; vl->x.. vl->y.. vl->z..` inside the arm, the
test plain. Byte-identical alternatives, all measured: the old mixed spelling
(`vl->x` with `.y/.z` as members), and `vl` assigned before the test and used
there too. The mixed spelling is gone; which of the other two the original had
is not decidable from the ROM.

### `bp` (sec20) -- lever, removed
ROM 0x8016CD10..0x8016CD70: `la $s1,D_8028FBEC`, `lb 0($s1)`, three `sb 0($s1)`
across two calls. `types.h` already has it as `Tmr.unk14` with this very site
as the evidence. `D_8028FBD8.unk14` at all four sites is byte-identical, and
so is converting case 1's six `D_8028FBEC` references; the `extern s8
D_8028FBEC` declaration is deleted.

### `hp`, `ip` (sec33) -- levers, removed
ROM 0x8016DF04..0x8016DF9C: `la $a0,&D_8029014C[1].unk04` before the first
conditional, `sw $v1,0($a0)` after its join; `addiu $a2,$a0,0xC` before the
clamp, one `sh $a0,0($a2)` after it; the clamp is test `<10`, test `<200`,
re-test `<10`.
Two member stores with conditional right-hand sides:
`D_8029014C[1].unk04 = MIN(D_80290000.unkE4 * 60.0f + 60.0f, 220.0f);`
`D_8029014C[1].unk10 = MIN(MAX(10.0f, D_80290000.unkE4 * 200.0f - 50.0f), 200.0f);`
48/48 in 0x8016DEE0..0x8016DFA0 (was 49 rows with 3 REAL), sec33 13 -> 7.
The address pseudos come first because of `store_field`; there is one store
per statement because the condition reads memory, so the MEM is not a safe
target for the conditional (`safe_from_p`) and the value goes through a
register. Copy `unkE4` into a local first and each arm stores for itself (54
rows; `probe/pminmax.c` f1 vs f2). `e4`, `vt`, `ti` were scaffolding for the
pointers and are gone. `MIN`/`MAX` are the definitions two matching files in
the repo already use; `sec42`'s own `hp` is untouched.

### `fp` (tail.c) -- lever, proven, NOT removed
ROM 0x80171568..0x80171640: `la $t0,D_8029F468`, `lw 0($t0)`, `sw 0($t0)` in
the same block; after the call and a label the second write is absolute.
That is a member read and two member writes: same block shares the address
pseudo, the one after the label is single-use and folds. func_80174058
(0x80174364) and func_801AEE04 reach the symbol the same way.
With `D_8029F468` declared as a struct, plain `D_8029F468.unk00` at the three
tail sites is byte-identical (md5 06e7533f). It is not applied because case
42 reads the symbol too and I was told not to edit `void sec42`; the complete
change (one token there) is `fp_member.patch`, measured byte-identical in a
throwaway copy. `ws/tail.c` differs from the baseline only in its comments.

### Leftovers
`Vec3 *va; Vec3 *vb34;` in sec34: deleted, byte-identical.

## Changes that are not pointer items

They fell out of the sites above; each is flagged so it can be dropped.

* `MIN`/`MAX` and the removal of `dv_14`, `e4`, `vt`, `ti` (needed to remove
  `yp`/`pyb` and `ip`/`hp`).
* `Aud D_8028FA00` declared in `sections.c` (the members this function touches)
  replacing the scalar externs `D_8028FB3C`, `D_8028FB40`, `D_8028FAC8`,
  `D_8028FAD0`; `extern s8 D_8028FBEC` replaced by `D_8028FBD8.unk14`. Five
  more separate-symbol declarations gone, all byte-neutral.
* sec20 `kind` renamed to `prev`, i.e. made the same variable as case 1's
  `prev`. Both hold the saved `D_8028FBD8.unk14`; the ROM keeps both in `$s0`
  (0x8016B028, 0x8016CD18), and a value that crosses no call in case 20 does
  not get a callee-saved register on its own. +2 exact, nothing else moves.

## What the table in HANDOFF.md needs added

1. A member address pseudo left over from an earlier block is picked up again
   in a join block if an access to the anchor member precedes it there. Order
   within a join block matters: siblings before the anchor member are absolute,
   siblings after it are register-based if they were referenced before the
   label. A pointer spelling is immune. (sec31, sec35; `probe/p31.c`.)
2. A member store inside a block cse skips drops every cached memory value; a
   scalar global store does not. (sec31.)
3. A member store's address pseudo is created before its right-hand side. With
   a conditional right-hand side that reads memory the ROM shows the address
   (or a copy of the block's anchor) before the first branch and one store
   after the join. (sec14, sec33; `probe/pminmax.c`.)
4. A member read used as a pointer base (`S.p->x`) is expanded with a constant
   address and never becomes an anchor (expr.c COMPONENT_REF under EXPAND_SUM;
   visible in `dump/x.i.rtl`).

## Unresolved, and what I did not verify

* sec31 plain z,x,y versus pointers x,y,z: byte-identical, not decidable.
* sec35: which of the two byte-identical pointer placements is original.
* `fp`: not applied (see above). The aggregate `D_8029F468` belongs to is
  unknown; the patch declares a one-member struct at that address, which is a
  provisional extent in the same sense as `Tmr`/`Flg` in `types.h`.
* `Aud.unk13C` is `s32` in `src/code_8011AB30.c` and `f32` here (the ROM uses
  `swc1`/`lwc1` on it in this function, func_80160EFC and func_801364D0). I did
  not check whether that file still matches with `f32`.
* Not audited, and the same category the scalar externs were: `sections.c`
  still declares `D_8028FBDC`, `D_8028FBE0`, `D_8028FBE4`, `D_8028FBE8`,
  `D_8028FBF0`, `D_8028FBF6`, `D_8028FBFE` (inside `Tmr`'s span) and
  `D_8029F47E/80/82/84/85/86/87` (inside the `Party` object
  `src/code_801AE510.c` declares at 0x8029F46C) as scalars. `types.h` would
  have to change, which was outside what I was allowed to edit.
* The cse trace was taken with a native rebuild of gcc-2.7.2.3 (mips-elf), not
  with `cc1-sn0001`. It reproduces the `4($reg)` result on the probe, and the
  conclusions were then checked on the real compiler by measurement, but the
  pass-internal statements rest on that rebuild.
* `./w pool` does not run in this scratch harness (it looks for the base ROM
  relative to `ws/`). The pool row count is 1 before and after and the sec33
  window with its five literal loads is exact, so I believe the literal order
  is unchanged; I did not confirm it with the tool.
* Leads, measured but not applied:
  * sec31, `lead_kd31.patch`: making the 60.0-test difference and the `sqrtf`
    result one variable produces the ROM's second `mov.s` (0x8016DCE8) and
    takes sec31 to 12 fixable, total 97. sec31's exact rows still drop
    243 -> 234 (the difference leaves `$f22`, and the section is a word
    longer) and the tail is one word late (7183 exact, 219 branch-len). The ROM has that value in `$f22` both times, which is what
    one variable would do, but the allocation does not follow, so this is a
    hypothesis.
  * With both `mov.s` in place sec31 is exactly the unmerged `jal` (+2 words)
    too long. Labelling case 17's `jal` and jumping to it from sec31 makes gcc
    keep case 42's copy instead (7181); the ROM's survivor is case 17's and
    case 42 branches to it, so that needs sec42.
  * sec20 0x8016CD74 `xori $v0,$s0,3` / `beqz` (ours `li` / `beq`) is still
    the section's one REAL row.

## Files

* `ws/sections.c`, `ws/tail.c` -- final state. `sections.final.c` is a copy.
* `result.patch` -- `diff -u sections.base.c ws/sections.c` then
  `diff -u tail.base.c ws/tail.c`; checked to reproduce `ws/` from the base files.
* `fp_member.patch` -- from `ws/` to the member spelling of `D_8029F468`
  (touches one token in sec42). `fp_member/` has the two files.
* `lead_kd31.patch` -- the sec31 lead above.
* `md5.sh`, `ws/md5.py` -- hash of the linked function for the current `ws/`.
  `try.sh` -- score plus rank diff against `rank.base.txt`.
* `probe/p31.c`, `probe/pminmax.c`, `probe/show.sh`, `probe/cc.sh`,
  `probe/rtl1.py` (one insn per line from a `-da` dump), `probe/p31.fba.txt`
  (the `find_best_addr` trace), `probe/out/` (dumps per variant).
* `gccdbg/` -- scratch copy of gcc-2.7.2.3 with `find_best_addr` instrumented
  (`cse_fba_debug.patch`, `rebuild.sh`; run `CSEDBG=1 gccdbg/gcc-2.7.2.3/cc1dbg x.i -O2 -G0 -quiet`).
* `scripts/` -- the variant generators used for the sec31/sec33/sec35/sec14
  measurements; `snapshots/` -- intermediate `sections.c` states they start from.
* `dump/` -- `cc1 -da` dumps of the final wired function.
