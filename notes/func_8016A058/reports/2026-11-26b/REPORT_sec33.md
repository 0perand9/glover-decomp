# sec33 (0x8016DEE0-0x8016E790) -- report, 2026-11-26

Workspace `/tmp/opencode/mega/s33/`.  Nothing in the repository was edited,
built or committed, and I did not run a real-ROM build.  Every number is from
the scratch harness `w` (real compiler, linked at the true address, compared
with the ROM).  "Byte-identical" below means the md5 of the assembled object
of the whole wired function is equal (`probes/md5.sh`).

## Numbers

`w score`:

| | rows | exact | regs | missing | extra | branch-len | pool | effective |
|---|---|---|---|---|---|---|---|---|
| baseline (`base/sections.c`) | 7750 | 7342 | 199 | 20 | 19 | 170 | 0 | **7494** |
| final (`ws/sections.c`) | 7747 | 7485 | 188 | 16 | 16 | 42 | 0 | **7510** |

sec33 in `w rank` / `w diag sec33`:

| | rows ROM/ours | exact | REG | BRANCH | REAL | ADD | REM | fixable |
|---|---|---|---|---|---|---|---|---|
| baseline | 556 / 555 | 529 | 11 | 12 | 0 | 3 | 4 | **7** |
| final | 556 / 556 | 549 | 0 | 7 | 0 | 0 | 0 | **0** |

Total fixable over the function 49 -> 42; every other section's
REAL/ADD/REM is unchanged (`probes/base.rank`, `probes/final.rank`).
`w brt` 11 -> 10: the sec33 row (0x8016E57C) is gone, the other ten are
untouched (`probes/base.brt`, `probes/final.brt`).

Reading the exact count.  Effective rose by 16 = 11 REG + 4 REMOVED rows that
are now exact + the `j` at 0x8016E57C that now reaches the ROM's target.
Exact rose by 143 because sec33 is now the ROM's length, so the code ahead of
the shared tail is no longer a word short (sec31 -1 and sec44 +1 cancel) and
the `j func_80171480` rows are exact again.  That part is alignment, not
content.

The 7 remaining non-exact rows in sec33 are all BRANCH and none is in
`w brt`:

    8016E0F8 8016E1F8 8016E248 8016E320 8016E57C 8016E728   absolute `j` inside sec33, target 4 bytes low
    8016E780                                                `bc1tl` to the tail, displacement one word long

The six `j` rows: sec33 sits one word low because sec31, ahead of it, is one
word short.  Shown with a throw-away `__asm__("nop");` at the top of sec32
(NOT in the delivered file): all six become exact, sec33 is 553/556, and the
rows left are the three tail references (0x8016E770, 0x8016E780, 0x8016E788),
which that pad pushes a word late; the two `j func_80171480` among them are
exact without the pad.

The `bc1tl` at 0x8016E780 is one word long in both builds and is exact in
neither.  Its displacement spans everything from there to the tail, and that
span is one word too long: the two sec33 instructions after it are exact, so
the word is sec44's surplus (576 ROM rows, 9 added, 8 removed).  It reaches
the tail's first instruction (not listed by `w brt`).  It becomes exact when
sec44 is the right length; I did not show that with a build.

## What changed, the ROM evidence, the pass decision

### 1. One assignment to `sp38.y` per arm, the three sums in x, y, z order

Was, in both arms:

    sp38.x = P.x + sp28.x;
    sp38.y = P.y;
    sp38.z = P.z + sp28.z;
    sp38.y = sp38.y + sp28.y;

Now:

    sp38.x = P.x + sp28.x;
    sp38.y = P.y + sp28.y;
    sp38.z = P.z + sp28.z;

(`P` is `D_8029F978.unk034` in the `unk18A != 0` arm and `D_802902D8.unk034`
in the other.)  This single edit closes all 7 structural rows, all 11 REG
rows, the wrong-target `j` and the length.

ROM evidence.  Between `jal func_801490AC` and `jal func_80149398` each path
has exactly one store to `0x3C($sp)`: 0x8016E6A4, in the merged tail, and it
stores the sum (`add.s $f4,$f4,$f0` at 0x8016E684).  Ours had two on each
path: `swc1 $f10,0x3C($sp)` (the unsummed `P.y`) and then the sum.

Pass decisions.

* expand emits one store insn per assignment.  cse1 forwards the stored
  register into the re-read of `sp38.y`, so the second statement no longer
  reads the slot, but the first store stays.
* flow.c is the only pass that deletes a dead memory store (`insn_dead_p`,
  `rtx_equal_p (r, last_mem_set)`), and `last_mem_set` is cleared by any MEM
  read and replaced by any other store on the way back (`mark_used_regs` case
  MEM, `mark_set_1`).  Between the two `sp38.y` stores there is at least the
  load of `sp28.y`, so the first store is never seen as dead.  The frame slot
  is `(mem (plus $fp 20))` at that point, so the "no stores through SP"
  exemption does not apply.  A second assignment therefore always costs a
  word, in any position.
* That word was hidden in the length by jump2.  `find_cross_jump` merges the
  longest identical suffix of the two arms, and the suffix ends at the
  `addiu $a0,<base>` insn, the first one that differs (`$s0+0x34` against
  `$s1+8`).  With the extra store the block was scheduled with that `addiu`
  AHEAD of the x add and the `sp28.y` load in both arms
  (`probes/dump_base/x.s` lines 5400-5409 and 5469-5475), so those two insns
  were inside the suffix and were merged: -2 in arm 1, +1 dead store = the
  one-word deficit, and a `j` landing at the code aligned with 0x8016E674.
  In the final build both arms end `... add.s $f6,$f6,$f0 / lwc1
  $f0,0x2C($sp) / addiu $a0,<base>` and the suffix begins at `addu $a1,$a0`
  = 0x8016E680, the ROM's target (`probes/dump_final/x.s` 5400-5411,
  5471-5478); dbr then takes arm 1's `addiu` into the `j`'s delay slot
  (0x8016E580).  So there are two arms, as before; the number of arms was
  never wrong.
* Order x, y, z.  The three sums are symmetric, so only their position in the
  insn stream tells them apart.  In sched1 the three stores tie at priority
  0x12 and the three adds at 0x7f000001, and ties go by LUID
  (`dump/x.i.sched`, block ending at insn 9261: 9237, 9227, 9217 are taken in
  that order).  Which of `$f2/$f4/$f6/$f10` each sum gets follows from that
  order.  I read the sched1 trace; I did not trace local-alloc or sched2 for
  this block.  The other five orders are excluded by measurement (below):
  each is 0 structural but 10 or 15 REG rows in sec33.

### 2. `sc_33` and `ed` removed (byte-identical)

    sc_33 = D_8029F978.unk02C; if (sc_33 == &D_802902D8 && ...)   ->   if (D_8029F978.unk02C == &D_802902D8 && ...)
    ed = D_801ED680; hi = ed * 5.0f * ...; lo = -ed * 6.0f * ...  ->   D_801ED680 written in both expressions

Neither is required by the ROM: with or without them the object file is the
same (md5 7acce209d798).  `sc_33` was a single-use local.  `ed` looked
required because `D_801ED680` is loaded once (0x8016E408, `$f4`) and reused
after `swc1 $f22,0xC($v0)`, but that store is a varying-address struct
member in SFmode, which does not invalidate a fixed-address scalar in cse
(MATCHING_GUIDE, "What invalidates a cached global load"); cse reuses the
load by itself.  The plain form also matches the `else` branch of the same
`if`, which already wrote `D_801ED680` twice.  The header comment's list of
"kept splits" named `sc_33` and `vt` (gone since the pointer audit); I removed
those two tokens.

### 3. Comment at the site

States the evidence for item 1 and for `blend` / `blendb` (below).

## `blend` / `blendb`: required to be two pseudos, name not decidable

ROM, both arms: `mtc1 $v0,$f8 / cvt.s.w $f8,$f8 / div.s $f8,$f8,$f0`.  The
conversion temporaries share the destination's register.  That is
local-alloc tying quantities, which it does only for a pseudo confined to
one basic block.  `dump/x.i.lreg` for the final file, and
`probes/dump_oneblend/lreg_reg120.txt` for the one-variable variant:

    final:       Register 120 used 2 times across 16 insns in block 528
                 Register 121 used 2 times across 16 insns in block 529      both "in 40" ($f8)
    one `blend`: Register 120 used 4 times across 32 insns; dies in 2 places  (no block -> global-alloc)

With one variable assigned in both arms the quotient lands in `$f10`, the
temporaries in `$f2`, and sec33 has 4 structural rows.  So the ROM excludes
one function-level variable shared by the arms.  It does not choose between
two variables and no variable (the quotient written out twice in the call):
those are byte-identical.  I kept the file's two names; a block-scoped
`f32 blend` in each arm would be the same thing, and `wire.py` cannot express
that without an initialiser.

## Tried, with numbers

`probes/exclude.py` applies each variant to the final file, measures and
restores it; output in `probes/exclude.out`.

Columns: whole-function exact / effective / total fixable, then sec33's
ROM rows (as aligned) / exact / REAL / ADD / REM.

| variant | exact | effective | fixable (all) | sec33 | verdict |
|---|---|---|---|---|---|
| final | 7485 | 7510 | 42 | 556 549 0 0 0 | md5 7acce209d798 |
| baseline form: `sp38.y = P.y;` ... `sp38.y = sp38.y + sp28.y;` | 7342 | 7494 | 49 | 559 529 0 3 4 | the 7 rows |
| same with `sp38.y += sp28.y;` | 7342 | 7494 | 49 | 559 529 0 3 4 | byte-identical to the baseline form |
| baseline form in arm 1 only | 7251 | 7408 | 54 | 567 532 1 11 0 | arms no longer merge |
| baseline form in arm 2 only | 7247 | 7404 | 58 | 569 528 1 13 2 | arms no longer merge |
| order x, z, y | 7475 | 7500 | 42 | 556 539 0 0 0 | 10 REG rows |
| order y, x, z | 7475 | 7500 | 42 | 556 539 0 0 0 | 10 REG rows |
| order y, z, x | 7470 | 7495 | 42 | 556 534 0 0 0 | 15 REG rows |
| order z, x, y | 7470 | 7495 | 42 | 556 534 0 0 0 | 15 REG rows |
| order z, y, x | 7475 | 7500 | 42 | 556 539 0 0 0 | 10 REG rows |
| one `blend` for both arms | 7461 | 7486 | 46 | 558 525 0 2 2 | excluded, see above |
| blend assigned after the three sums | 7485 | 7510 | 42 | 556 549 0 0 0 | byte-identical; not decidable |
| no blend variable, quotient written twice in the call | 7485 | 7510 | 42 | 556 549 0 0 0 | byte-identical; not decidable |
| `sc_33` local put back | 7485 | 7510 | 42 | 556 549 0 0 0 | byte-identical; dropped |
| `ed` local put back | 7485 | 7510 | 42 | 556 549 0 0 0 | byte-identical; dropped |
| `vc_33` made the same variable as `vb_33` | 7473 | 7498 | 42 | 556 537 0 0 0 | 12 REG rows; not adopted |

The REG counts for the five orders are 549 minus the exact column; I did not
list those rows individually.  The two one-arm rows are there to show that
the statement must change in both arms together: mixed, the tails differ and
jump2 keeps two calls.

## What remains in sec33

No structural rows and no register rows.  Seven BRANCH rows: six need
sec31's missing word, one needs sec44's surplus word gone (see "Reading the
exact count").

Not examined, because they were exact before and after: the first half of
the section, including whether `v_33`, `vb_33`, `vc_33`, `hi`, `lo`, `dv`
are each required.  One data point only: making `vc_33` the same variable as
`vb_33` costs 12 REG rows.

## Where this differs from the notes and the brief

* The brief expected a cross-jumping problem that depends on the number of
  arms.  The arm structure was right.  The merge point moved because of one
  dead store, which changed where `addiu $a0` was scheduled in both arms.
* The two clusters "0x100 apart" were not two defects: 0x8016E554-78 is arm 1
  and 0x8016E654-A4 is arm 2 plus the merged tail, both from the same
  statement.
* HANDOFF, session 2026-09-15: "Inlining that call + `sp38.y +=` into BOTH
  arms".  The per-arm call is right; the `sp38.y +=` carried over from the
  shared-tail version is what kept the section a word off.
* The header comment in `sections.c` lists `sc_33` among the splits that were
  "each measured" as needed.  It is byte-neutral now, as that comment itself
  warns can happen.
* HANDOFF "sec33 -1" under open item 1 is closed.  The remaining tail-length
  items are sec31 -1 and sec44 +1, which cancel at the tail but leave
  everything between them (sec32 to sec44's surplus word) 4 bytes low: that is
  the 42 branch-len rows.

## Not verified

* No real-ROM build; the repository was not touched.
* The mechanism for the x, y, z order is read from the sched1 trace only.
  The register outcome of the other five orders is measured, not traced.
* Where `addiu $a0` was scheduled in the baseline was read off the assembly
  output, not off a scheduler trace, and I did not determine whether sched1
  or sched2 put it there.
* All 556 rows exact in one build: not shown (needs sec31's word and sec44's).
* Whether the original had two differently named blend variables, two
  block-scoped ones, or none.
* `tail.c`, `head_wip.c`, `types.h` are unchanged from `base/`.

## Files

    ws/sections.c              final
    result.patch               diff -u base/sections.c ws/sections.c  (sec33, plus two tokens in the header comment)
    probes/exclude.py, .out    the alternatives above, re-measurable
    probes/md5.sh              md5 of the assembled function for the current ws/
    probes/dump_base, dump_final   cc1 -da dumps and x.s before / after
    probes/dump_oneblend       x.s and the lreg line for the one-`blend` variant
    probes/base.{score,rank,brt}, final.{score,rank,brt}
    probes/sections.step1.c    item 1 alone;  probes/sections.final.c = ws/sections.c
