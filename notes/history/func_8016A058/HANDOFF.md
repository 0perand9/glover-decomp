# func_8016A058 — context dump

Pick up here in a new chat. Read this, then `MAP.md` (1200 lines, every finding
in detail). `WORKSPACE.md` is the tooling guide.

## LANDED 2026-11-26 -- `src/code_80165340.c` IS NOW THE SOURCE OF TRUTH

`func_8016A058` is C in `src/code_80165340.c`; its pragma is gone and
`make verify` is byte-for-byte from a clean split (coverage 25.22% -> 28.30%).

It landed WITH KNOWN ODDITIES, under an owner ruling of 2026-11-26, verbatim:

> for a function this large, its okay for now to have some oddities in my
> opinion. i would say start an agent and start including that in the build
> please

Scope: this function, for now.  It is not a relaxation of the contract's
rule 2 for anything else (the top-level `HANDOFF.md` records it under
"Rulings on cases that came close to the line").  Every oddity is tagged
`ODDITY:` at its site in the source and listed, with what would resolve it,
under "KNOWN ODDITIES" in the function's header comment.  That list is the
work queue; `grep -n ODDITY src/code_80165340.c` finds the sites.  An entry
comes off the list when a follow-up commit resolves it with `make verify`
still byte-for-byte.

What changed on the way in, relative to the wired `func_8016A058.c`:

* types and declarations are written out in the `.c` (no `types.h`); the
  size-guard typedefs were dropped;
* 150 unused externs are gone (144 at addresses inside the function's own
  pool, `D_80107B90` and `D_80107F4C_` among them; `D_80147000_dummy`,
  `D_8028FBDC`, `D_80290168`, `D_802901D0`, `D_802993A4`, `D_80299960`) and
  one unused prototype
  (`func_8016FBAC`); duplicate declarations collapsed;
* the 39 unused `Lcase_N:` labels and the dead `break;` after case 4's goto
  are gone; comments were rewritten to say what the ROM shows instead of how
  the workspace got there (no code token changed in that pass: checked by
  comparing the source with comments and whitespace stripped);
* `Top` and `extern Top *D_802903B0` are gone from the file:
  `func_80176C3C` reads `D_802902D8.unk0D8->unk178` and `Ctl.unk178` is a
  `Sub *` (LINKING.md's reconciliation; still byte-exact);
* `linker_scripts/symbol_addrs.txt`: the `D_80107B90` and `D_80107C5C` lines
  are deleted (their owner is C now), and `D_80290000 = 0x80290000;` is added
  as a commented PLACEHOLDER so the invented `Gbl` links.  `hardcoded_syms.txt`,
  `glover.yaml` and the `Makefile` are unchanged.

FOLLOW-UP, same day: the oddity list went from 20 entries to 6, every step a
commit with `make verify` byte-for-byte.  What that established, in one
place (the evidence is in the source, at the declarations):

* `Tmr` and `Gbl` were one object: 0x5AC bytes at 0x8028FBD8.  func_801758D0
  zeroes exactly that with func_8013FBC0, forming the address off
  &D_80290140.  The placeholder `D_80290000` is gone from the source and from
  `symbol_addrs.txt`.  The 100 bytes behind it are `s32 D_80290188[25]`.
* The object at 0x8029F468 (0x8029F46C..0x8029F5CB shown, the first word
  inferred) replaces `fp`, `Flg` and ten separate externs.
* The object `src/code_8011AB30.c` bases at 0x8028FA00 starts at 0x8028F9C8
  with an actor record at +4.  This file declares it so; that file is
  untouched.
* `Ent` is `Scene`, `Rig` is `Ctl`, a `Rec` opens with a `Scene`; Ctl opens
  with four `Plane *` and carries eight 0x24-byte records at +0x58.
* No goto, no raw-offset cast, no literal-holding or unused local is left.
  Clamps are `MIN(MAX())`, range tests are two-sided comparisons.
* The frame: 80 of the 104 untouched bytes are stack slots reload allocates
  and abandons; 24 are unexplained and declared as `u8 sp68[0x18]`.

Three tools came out of it and are reusable for any function:

    sh notes/func_8016A058/objcheck.sh [-v]       this file's object against the ROM
    python notes/history/func_8016A058/addrscan.py LO HI  which addresses the ROM forms from which
    python notes/func_8016A058/bzscan.py          every func_8013FBC0 (zero n bytes) call

`bzscan.py` is the cheapest object-extent oracle found so far: a struct
cleared in one call gives its base and its sizeof.  `addrscan.py` is a linear
scan and has false positives where a register is stale (a second
`addiu $s0,$s0,k` on another branch); read the site before believing a line.

THIS WORKSPACE IS NOW HISTORY.  `head_wip.c` / `sections.c` / `tail.c` /
`types.h` / `wire.py` still produce the function as it was at 7731/7731, but
they are not kept in step with `src/`, and `./w score`, `./w rom` and the
other tools read `asm/nonmatchings/code_80165340/func_8016A058.s`, which a
split no longer writes now that the function is C.  To use them again, put
the pragma back in a scratch checkout and split there.  For follow-up work
on the landed function the measurement is `make verify` itself (an
incremental build recompiles one file and relinks).  The ROM's own code can
be read without a split:

    dd if=baserom.z64 bs=1 skip=$((0x6B058)) count=$((0x78CC)) of=f.bin
    mips-unknown-linux-gnu-objdump -D -b binary -m mips:4300 -EB --adjust-vma=0x8016A058 f.bin

## What we are doing

Decompiling `func_8016A058` — 7,731 instructions, the largest function in the
Glover (USA) ROM — to C that compiles **byte-identical** to the original with
gcc 2.7.2.3 (`tools/sn272/cc1-sn0001 -O2 -G0`). The user legally owns the game.
Ghidra is available. The repo itself builds and verifies clean today (18.70%
decompiled); our function is still `#pragma GLOBAL_ASM` at
`src/code_80165340.c:37`.

Structure: a 44-slot switch on `D_802902D8.unk0D4->unk04`, dispatched by a head
(0x8016A058..0x8016A874), 39 case bodies, and a shared tail at 0x80171480.
Source lives in `notes/func_8016A058/` as `head_wip.c` + `sections.c` (39
`void secNN(void)` bodies) + `tail.c` + `types.h`; `wire.py` assembles them into
`func_8016A058.c`.

## SESSION 2026-11-26e: 7731 of 7731.  BYTE-EXACT IN THE HARNESS -- NOT YET LANDABLE

    7731 rows, 7731 exact, 0 regs, 0 missing, 0 extra, 0 branch-len, 0 pool

Every instruction matches.  The function is still a pragma, and it stays one
until the source also passes the contract's second rule; byte-exactness is
necessary, not sufficient.  Reports for the last two rounds are in
`reports/2026-11-26c/` (branches and small sections, 7640 -> 7709) and
`reports/2026-11-26d/` (register rows, 7709 -> 7731).

How the last 91 rows fell:

* Two more missing-code bugs found as branches into different code: sec07
  lacked `func_80167604(3); return;`, sec35 had a block outside its test;
  sec36's countdown was mis-nested.
* sec02 had a REVERSED COMPARISON (`>` for `<` at 0x8016C578).  Same opcode,
  operands swapped, so it had been counted as a register row for months.
* The head, sec27 and sec03 were clamps written out by hand:
  `MIN(MAX(...))`, and in sec03 `h = h + MIN(td / 2.0, 0.5)`.
* The tail's jitter is the function-wide float `lim` (18 rows; a private
  variable leaves 12).  sec02's quotient is case 42's `w`, not `lim`: the
  sqrt temporary inherits its register preference from the variable it is
  divided into, and only `w` prefers $f14.
* sec40's two `unkDC` sites are not one variable ($a1 at one, $a0 at the
  other); written in place.

`./w varreg` is the tool for the last class: it maps our named locals to
their hard registers, pairs them with the ROM's through the aligned diff, and
lists required splits, call-saved values with no local reason, and
temporaries with the copies their preferences come from.  It found sec40's
split and sec02's owner; it could not see sec03.

BEFORE THIS CAN LAND -- constructs in the file that are not obviously
original source, listed with section and line in
`reports/2026-11-26d/REPORT_register_rows.md`:

* struct members declared as their own externs: sec35's `D_8029034C` /
  `D_80290308` (a byte-identical plain spelling is in
  `NOT_APPLIED_byte_identical_cleanups.patch` beside the report), six
  addresses inside `Tmr`, seventeen inside `Gbl`'s declared extent;
* `Gbl D_80290000` itself, which `types.h` calls a placeholder: an aggregate
  whose base the ROM has not been shown to give;
* `fp = &D_8029F468` in the tail (a lever; its object is unidentified);
* `wire.py`'s provisional padding that sizes the stack frame;
* the unassigned read of `pick` in sec44 (the ROM does it; owner's ruling
  pending), `chg` in sec20 (a single-use flag; three spellings are
  byte-identical), the gotos in sec01 and sec04, literal-holding locals,
  raw-offset casts, unused locals;
* sec40's two gotos and the tail's nested clamp, both of which have a
  byte-identical `MIN(MAX())` spelling in the same patch.

## SESSION 2026-11-26d: 7342 -> 7640 exact (= effective; the tail is aligned), 91 rows left

    end: 7734 rows, 7640 exact, 82 reg, 3 miss, 3 extra, 6 branch-len, 0 pool, 7640 effective

Three section agents (sec31, sec33, sec44) plus two cross-cutting patches,
merged and re-scored together.  Reports, probes and exclusion scripts are in
`reports/2026-11-26b/`.  Every pre-tail section is now the ROM's length, so
exact and effective coincide.

* sec33: 7 fixable -> 0, REG 11 -> 0.  One statement: each arm assigned
  `sp38.y` and then added to it; the ROM stores the sum once.  flow.c cannot
  delete the first store because `sp28.y` is read between them.
* sec44: 19 fixable -> 0, REG 20 -> 0, all five wrong-target branches gone.
  No `if (pick >= 0)` guard round the `i` loop (that was the extra word); the
  `j` loop is a `for` with the quotient computed in the body; `lim`/`limb`
  were literals; an early `return` and a mis-nested block were behaviour
  bugs.  ONE OPEN RULING: `pick` is read unassigned on one path.  The ROM at
  0x8016F174 branches to `bltz $s6` with nothing on that path writing $s6,
  and either initialisation puts an instruction where the ROM has none.  It
  is in the file as the ROM has it; whether that meets the contract's bar for
  an uninitialised read is the owner's call, not settled here.
* sec31: 11 fixable -> 0, REG 33 -> 0 with the merge below.  Chain order
  `unk078 = unk084 = f()`; push-apart block in plain x,y,z order (all 1,152
  statement orders were built: 32 give the ROM, byte-identical to each other).
  The "unsteerable" FP cluster was one variable.
* ONE FUNCTION-WIDE FLOAT IN $f22 (`reports/2026-11-26b/sec31_xsec_full_APPLIED.patch`):
  the head's jitter, case 1's `d`/`ax`, the distances in cases 14 and 20,
  case 31's difference and sqrt distance, and cases 40/44's value are one
  variable (called `lim` here).  Worth 42 rows by itself, 36 of them case 1's.
* Prototypes found by the linked build (below): `func_801BB064` takes a
  pointer (three call sites were passing nothing; the ROM has it in $a0), and
  `func_801B7344`'s third parameter is f32.  +11.
* `D_80290000.unkE0->unk13C` replaces `extern f32 *D_802900E0f`, a member
  declared as its own extern.

What is left, 91 rows: 82 REG (head 10, sec01, sec40 and the tail hold most),
6 structural (head 3, sec41 2, sec14 2, sec01 2, sec27 1, sec20 1 counted
per section), 4 branches into different code (sec07 0x8016BF0C, sec35
0x8016EBA0, sec36 0x8016EF98 / 0x8016EFB8).  An agent is on the branches and
the small structural rows as this is written.

LINKED BUILD: branch `feat/mega-link` makes the object own its rodata run and
adds `linked.sh`, which swaps the C into `src/code_80165340.c`, builds the
real ROM and compares in three buckets.  Result at 7342: nothing outside the
function and its pool differs, and the linked function is byte-identical to
this harness's build.  `LINKING.md` on that branch has the landing recipe.

## THE NUMBER TO WATCH: "effective", not "exact"  (2026-11-26c)

`./w score` now prints a last line, `N effective = exact + branches reaching
the same code`.  A branch whose opcode and registers match and whose target is
the same instruction in the alignment is counted as matching: it differs only
because code ahead of it has a different length and becomes exact by itself
when the lengths are right.  The raw exact count drops ~120 whenever the code
ahead of the shared tail is a word off, which made correct length-changing
fixes look like regressions and got several of them backed out ("needs a
cancelling pair").  Effective does not move: 7494 with and without a
throw-away alignment pad.  Reference points: 7334 at the start of 2026-11-26,
7494 after the merge below.  Judge every change by effective and by
`./w rank`'s fixable column; quote exact only as the landing criterion.

## SESSION 2026-11-26b: 7262 -> 7342 exact (7464 with the tail aligned), structural rows 118 -> 49

    end: 7750 rows, 7342 exact, 199 reg, 20 miss, 19 extra, 170 branch-len, 0 pool
    aligned (throw-away one-word pad in sec37, NOT in the file): 7464 exact, 48 branch-len

Two agents worked from the mechanism in the section below, each in a scratch
copy; their patches are merged here and re-scored together.  Their full
reports, probes and exclusion scripts are in `reports/2026-11-26/`; read those
before touching sec42 or any pointer local.

The 122 rows between 7342 and 7464 are one fact: the code ahead of the shared
tail is ONE WORD SHORT (sec31 -1, sec33 -1, sec44 +1), so every absolute `j`
and the tail's own addresses are 4 bytes low.  They come back when those three
lengths are right.  Compare against 7464, not 7342, when judging a change that
alters length.

What landed:

* sec42: 47 fixable -> 0, REG 68 -> 0, 842/862 exact and 862/862 once aligned.
  The object loop is an if / else-if chain with the subtraction written out in
  every arm (13 sites through `VSUB42`), no gotos; range tests are
  `unk01 >= 2 && unk01 <= 3`; the slot word is `D_801EAA44[D_801EAB24].unk04`
  on the `SaveSlot` struct `src/code_8011C7F0.c` already declares; no `mask` /
  `sh` locals; two leading `if`s rather than one `(A && B) || C`.  The earlier
  claim that the four subtraction arms were "already right" was wrong: the
  goto structure caused the whole cluster.
* sec07: `if (unk0DC->unk04 == 0x3E) { func_8017797C(); return; }`.  ROM
  0x8016BF44 branches to case 17's `jal`, so the call was MISSING from our
  sec07.  This also makes sec31's `j 0x8016D434` and sec42's `beq` exact.
* Pointer locals audited (10): eight were levers and are plain code now
  (`py30`, `pya`, `pyb`, `pfb`, `yp`, `bp`, `hp`, `ip`), one is required
  (`vl`, sec35, reason in place), one is a known lever still in the file
  (`fp`, tail.c -- see below).  `pfb` was two member stores into the `Aud`
  object at 0x8028FA00; `yp`/`pyb` in sec14 was one assignment divided by
  `MIN(MAX(x, 10.0f), 15.0)`; `hp`/`ip` were two member stores with clamped
  right-hand sides.  Five more separate-symbol externs went with them.
* `src/code_8011AB30.c`: `Aud.unk13C` is `f32`, not `s32` (this function
  stores it with `swc1`).  Changed there too; `make verify` still byte-exact.

New tool: `./w brt` lists branch rows whose TARGET is different code.  The
BRANCH class is NOT always self-fixing: 19 such rows at the start of the
session, 11 now (sec07 0x8016BF0C, sec33, sec35, sec36, sec40, sec44).  Each
is a control-flow difference hiding in the "harmless" class.

Corrections to earlier notes:

* loop.c's threshold is not a constant.  It starts at
  `2 * (1 + n_non_fixed_regs)` and falls as registers are moved, so the same
  savings x lifetime product is moved early in the movable list and refused
  later.
* "Remaining rows are allocation, not source-steerable" is not established:
  REG rows fell 306 -> 199 from source changes alone this session.

Open, in the order I would take them:

1. The one-word tail deficit: sec31 (one `mov.s` still missing, one `jal`
   unmerged), sec33 -1, sec44 +1.  Worth 122 rows by itself.
2. sec44, 19 fixable: untouched this session.
3. `./w brt`'s 11 rows.
4. `fp = &D_8029F468` in tail.c is a lever.  Plain `.unk00` on a struct is
   byte-identical (`reports/2026-11-26/fp_member_NOT_APPLIED.patch`), but that
   patch invents a one-member struct at an address whose base the ROM has not
   shown, which the contract also rejects.  Find the real object first
   (0x8029F46C..0x8029F487 are its neighbours and this function uses several).
5. Fourteen `Tmr`-range and `Party`-range members are still scalar externs in
   `sections.c`.  Same problem the coordinates had; needs `types.h`.
6. Undecided by the ROM, recorded so nobody re-litigates by score: sec31's
   plain z,x,y against pointers x,y,z (byte-identical); sec35's `vl` assigned
   before or after the test; sec42's subtraction as a macro or 13 written-out
   blocks; sec20's `prev` being case 1's variable (the ROM has both in $s0).

## SESSION 2026-11-26: 7262 held, the separate-symbol spelling is GONE (24 refs -> 0)

    end: 7262 exact, 306 reg, 48 miss, 48 extra, 114 branch-len, 1 pool  (row for row as before)

`sections.c` no longer declares `D_8029030C/10/14` or `D_8029F9AC/B0/B4` as
scalar externs.  That spelling split one struct field off as its own global,
which the repo contract rejects outright (README rule 2, and AGENT.md's own
"NEVER declare one as its own extern"), so the function could not have landed
with it at any score.  All eight sites (sec42 ob-loop x4, sec34 plane loop,
sec44 x2) now read the coordinates through a POINTER TEMPORARY to the real
member, `Vec3 *vp = &D_802902D8.unk034; ... vp->x, vp->y, vp->z`, and the
build is byte-identical to the scalar-extern version.

### The vector-access mechanism (measured; replaces the two "laws")

The POINTER-ANCHOR law and the SEPARATE-SYMBOL law were two views of one
mechanism.  Pass by pass, with the gcc-2.7.2.3 function that does it (sources
in ../../../oldgcc/gcc-2.7.2.3):

1. expand.  Every struct-member access goes through `change_address` ->
   `memory_address` -> `force_reg`: the address is a pseudo with a REG_EQUAL
   note.  A scalar global read is `(mem (symbol_ref))` straight from DECL_RTL.
2. cse1 (before loop).  The first address pseudo of a symbol in an extended
   basic block is the anchor; later member addresses become `(plus anchor k)`
   (`use_related_value`).  So at loop time a DIRECT member is register-based.
   But `p->y`, where `p` is any pseudo whose constant value cse knows, enters
   `find_best_addr` as `(plus (reg p) k)`, and that form is folded
   unconditionally to `(mem (const sym+off))`.  `p->x` at offset 0 is
   `(mem (reg p))` and stays.
3. loop.c.
   - A load is a movable in conditionally executed code only if
     `!may_trap_p`: a register-based MEM traps (`rtx_addr_can_trap_p`), a
     constant-address MEM does not.  So only constant-address loads are
     hoisted as VALUES out of an arm.
   - A loop with a call hoists no memory load at all
     (`unknown_address_altered`), and substitutes a single-use movable into
     its one use instead of moving it (`reg_single_usage`).
   - Address loads are movables; identical ones combine across arms only if
     each register is used exactly once (`combine_movables`).
   - A USER-VARIABLE destination is movable only when not `maybe_never`, or
     when every use is in the set's own basic block (`reg_in_basic_block_p`).
     Compiler temporaries have no such restriction.
   - `force_movables` doubles the savings of a chain link, and the `.loop`
     dump prints `(life L) savings S` for every movable: in the 247-insn
     ob-loop, product 1 is "not desirable", product >= 4 is moved.
4. cse2 (after loop) refolds `(plus anchor k)` to a constant address when the
   anchor's constant is known in that block, which it is NOT inside a loop
   whose anchor was hoisted.
5. combine folds a single-use address pseudo into its MEM (absolute).

Reading a ROM site with it:

| ROM shows | source |
|---|---|
| in a call-free loop: `.x` at `0($reg)`, `.y/.z` hoisted as values, loaded absolutely | pointer temporary (`probe_vec_access.c` fC) |
| in a loop: `0/4/8($reg)` off one hoisted register | direct members (fA) |
| all three hoisted as values | inline function, constant substituted (fB) |
| loop with a call: all three absolute in the loop | pointer temporary, single use |
| loop with a call: `.x` off a hoisted register that has a second use, `.y/.z` absolute | pointer temporary assigned before the first branch of the body (sec34) |
| straight line: `.x` through a register used twice, `.y/.z` absolute | either; the anchor is whichever member address is seen first in the block |

`probe_vec_access.c` is the three-way probe; it reproduces the ROM's ob-loop
pre-header register for register ($a3, $f4, $f6).

### Consequences not yet acted on

* The explicit pointer locals the pointer-anchor law introduced (`pya`, `pyb`,
  `pfb`, `py30`, `vl`, ...) were found by score.  Some are probably plain
  member accesses whose anchor is fixed by first reference in the block
  (sec30's `la $a0, D_8029F9B0` is what `D.unk034.y -= k` gives when `.y` is
  the first member of that symbol touched).  Re-derive each from the table
  above before trusting it; a pointer local that is only a lever is the same
  category of problem the scalar externs were.
* The pre-header's instruction ORDER is a sched artefact.  loop.c emits moved
  insns in movable-list order (the `.loop` dump's "moved to N"); sched then
  reorders the block.  Do not read source order off it.
* sec42's open hoist, restated: the ROM hoists `lh D_801EAB24` and leaves the
  `*7`, `*4` and address insns in the loop; ours moves the whole chain
  (dump: insns 14542..14554, each "savings 2", life 2..5) and also hoists a
  constant 6 the ROM keeps in the loop (insn 14678, life 162).  Both are
  lifetime questions: the ROM's links each have product <= 2, so the mask
  load sits next to its index arithmetic, and the two uses of 6 are not on
  one cse path.

## SESSION 2026-10-30e (main session): 7240 -> 7259 (+19), TAIL ACTIONABLE 10 -> 0

    end: 7259 exact, 306 reg, 48 miss, 48 extra, 114 branch-len, 4 pool; tail 279/297 exact, 0 actionable
  7240 -> 7251  CLAMP v5 (commit 4c9c2ec): the tail clamp's 5 missing rows closed by
                the inverted-outer spelling `if(!(tt<0.0f)){ if(tt<128.0f){ inner } else
                {0x80} } else {0}` with the REDUNDANT inner re-test kept.  Mechanism:
                every clamp write lands in a branch dS and later writes overwrite; 0.0
                hoists to its FIRST use (mtc1 $zero,$f4 at 0x801717A0) and both t<0
                tests read $f4; the re-test survives because cse's single qty_comparison
                slot is clobbered by the t<128 test between them.  FAILED variants: ||
                outer (compiled as BITWISE or-fold of two cmp results, 5 rows, 7244)
                and the flat 4-statement chain (tail skew, 7130).
  -> 7259       fp = &D_8029F468 pointer anchor (tail:38 read + first write go through
                *fp) + the SECOND write spelled as a PLAIN global: now structurally
                exact — anchor materializes lui $s0/addiu -0xB98 + lw 0($s0) and the
                post-call write folds lui $at + sw -0xB98($at) exactly like the ROM.
                LAST 2 ACTIONABLE = pure allocation: anchor must land in caller-saved
                $t0 (ROM) not callee-saved $s0 (ours) — candidate lever per 14B110:
                an extra reference elsewhere re-ranks global priorities.
  SEC42 RESULTS this session: V2 `c5 = D_801EAB24;` pre-loop + `D_801EAA48[c5*7]`
  = 7137; V4 mask/sh pair moved ABOVE the (D_801EFD00-1)<6 test = 7132 + tail skew.
  Both reverted; the dd8b12c shape (direct in-loop global read) stays the 7240-base.
  NOTE the dd8b12c lesson stands: re-try failed hoists after structural fixes.
  Rank now: sec42 47, sec31 21, sec44 19, sec33 13, sec30 4, sec14 4, sec01 3,
  head 3, sec41 2, sec27 1, sec20 1, tail 0.

## SESSION 2026-10-30d (Opus 5.5 helper, round 3): 7204 -> 7240 exact (+36)

    end: 7240 exact, tail still aligned (pre-tail REM-ADD: sec42 +1, sec44 -1, rest 0)

  7204 -> 7224  SEPARATE-SYMBOL LAW: inside loops the ROM reads the player coords
                absolutely; cse relates sibling members of ONE symbol and loop.c
                hoists anchor+offset.  Spelling them as scalar externs
                D_8029030C/10/14 (D_8029F9AC/B0/B4 for the other actor) removes the
                relation.  sec44 do-loop + else arm (with `ve = &D_8029F398[i]`
                walking, ROM $s3 += 0xC -- no $fp problem any more).
  -> 7230       sec42 ob-loop: y/z arms as separate symbols (ROM hoists the y/z
                VALUES, f4/f6) + `D_801EAA48[D_801EAB24 * 7]` read inside the loop
                (no c5 local; +103 together, mostly the y/z arms + tail realign).
                NOTE: ours STILL hoists the whole &D_801EAA48[c5*7] into $s0; the
                ROM hoists only the lh and recomputes the index at 0x80170AE4.
  -> 7240       sec01: m merged into d (ROM keeps d / every m arm / best in $f22;
                the 1.4 arm becomes `d = (cond) ? (f32)(...) : 1.4f`, the `m = d`
                arm disappears), ppl from D_802902D8.unk0D8 (absolute), and
                `d = (*ppl)->b` re-reads the cursor.  sec01 length-exact.

UNDERSTOOD, NOT LANDED (needs a cancelling pair):
  * sec34 with y/z as separate symbols and x via the struct: the window is
    40/40 exact (x anchors hoisted into $a0/$s0 exactly as the ROM), but sec34
    gets 2 words SHORTER -> tail misaligned (7139).  Land it together with a
    +2-words fix elsewhere (sec42 is +1 short, sec44 -1 long).
  * jal-merge to sec17 (0x8016D434): the gotos (sec17 label; sec31/sec42 `TAIL->
    L8016D434`) reproduce the ROM beq shape at 0x801710C4 and the j at 0x8016DB2C,
    but (a) gcc then picks the WRONG survivor for the jal and (b) sec16/26 stop
    cross-jumping into case 42's compare (jump.c find_cross_jump needs >= 2
    matching insns for jump-to-jump; `beq L; j tail` only offers 1).  A kv/kc
    shared-variable version cross-jumps but one insn too early (lw included) and
    with v0/v1 swapped.  All variants net -100..-130 because they unbalance the
    tail; revisit only together with the sec31 two-mov.s and sec42 shortfalls.
  * sec31 k-block REG cluster: scalar-symbol spelling of x/z is score-identical
    (allocation, not addressing).
  * sec42: whole &D_801EAA48[c5*7] still hoisted into $s0 in ours (ROM hoists
    only the lh); 0x80170488 constant/load order; 0x801709C0 sh placement.

## SESSION 2026-10-30c (Opus 5.5 helper, continued): 7036 -> 7204 exact (+168)

    start (2566276):  7801 rows  7036 exact  309 reg  93 miss  70 extra  284 br  9 pool
    end:              7796 rows  7204 exact  310 reg  69 miss  65 extra  143 br  5 pool

THE PRE-TAIL GAP IS CLOSED: our shared tail now starts at +0x7428 like the ROM
(all 46 `j tail` rows exact; branch-len 284 -> 143).  Every pre-tail section now
nets REM-ADD = 0 except sec42 +3 / sec44 -1 / sec34 -2, which cancel.  ANY
future length change before the tail must be done in cancelling pairs or the
46 rows flip back (watch `./w rank` REM-ADD column; branch-len jumps ~+50).

Steps (exact words):
  7036 -> 7048  sec35 POINTER-ANCHOR LAW: `vl = &D_802902D8.unk058; vl->x ...`
                with .y/.z still spelled as globals -> siblings stay absolute
                (cse use_related_value only rewrites them as (plus anchor k) when
                the anchor is a const-equivalent temp; dumps showed cse2 refolds
                (plus anchor k) only when no other pseudo holds that address).
                sec35 now 0 actionable.
  -> 7059       sec31: same law with the .y members as anchors (pya/pyb).
  -> 7074       sec30: py30 = &D_8029F978.unk034.y, assigned FIRST in the block.
  -> 7089       sec34: anchors assigned INSIDE the loop (outside -> loop.c hoists
                siblings as anchor+4 -> 7039).  x still absolute (ROM: hoisted reg).
  -> 7089       sec27 cp27 = unk0D8 (+ a/a1 web split): length-exact, score-neutral.
  -> 7102/7158  sec16: `if (unk02 == 0) { if (unk0DC->unk04 == 0x48) func_8017797C(); }`
                -- gcc DOES cross-jump it into case 42's 0x33 compare (j 0x801710C4,
                0x48 in the slot), REFUTING the old "does not tail-merge" note; written
                as the ELSE arm (`if (unk02 != 0) {...} else {...}`) so it lands last.
  -> 7100       D_802901D0 is a MEMBER: Gbl.unk1D0 (types.h).  As a struct member its
                load stays after case 30's D_801FAA90[i].unk0E8 store (varying in-struct
                store may alias an in-struct load), lands in $v1, and sec16's tail
                cross-jumps to 0x8016D88C exactly like the ROM.  (-58 transiently: it
                shortened sec16 and broke tail alignment.)
  -> 7117       sec14: arms store through `pyb = yp` (copy survives only because pyb
                is used again later in sec31 -> make_regs_eqv "lives longer" rule).
  -> 7202       sec01 REAL BUG: the pick block scales unk058.x/.z by the SIGNED ax
                (ROM $f22), not m; fabs only in the test:
                `if (0.01 < ((0.0f < ax) ? ax : -ax))`.  Closed the tail gap (+85).
  -> 7204       sec01 best -> d (one variable in the ROM: $f22).

Tried/dropped this round: removing sec31's pfb (7031), sec34 anchors outside the
loop (7039), sec35 operand swap (7028), yq copy with a fresh name (neutral),
ax -> m / ax -> d (7202 / 7117), tail clamp ROM-nesting + inline ternary (-1/-2),
pya/pfb/py30 instead of pyb for sec14 (7124).

Remaining queue: sec42 (51 fixable, ob-loop + the 0x33 compare that should
beq into sec17's shared jal), sec44 (42), sec31 k-block FP allocation (53 REG
rows, all one cluster 0x8016DB34..DC40), sec34 x-anchor as a hoisted register,
tail clamp re-test, sec33 (13).

## SESSION 2026-10-30b (Opus 5.5 helper): 6451 -> 7036 exact (+585)

    start (d8307c6, re-measured):  7823 rows  6451 exact  497 reg  116 miss  92 extra  307 br  360 pool
    end:                           7801 rows  7036 exact  309 reg   93 miss  70 extra  284 br    9 pool

Cumulative steps, each measured with ./w score (exact words):
  6451 -> 6472  HARNESS BUG: bytes.sh linked .text at 0x8016A060, not 0x8016A058
                (as/ld give the input section 2**4 alignment; both `. = A; .text :`
                and `.text A :` round up).  Every absolute `j` target was off by 2
                words.  Now `.text 0x8016A058 : SUBALIGN(4)`.  ALL earlier numbers in
                this file were measured with that skew.
  6472 -> 6504  127 f32 pool externs (D_80107xxx/D_80108xxx) -> plain float literals
                (plain-float-literals law; values from baserom), "Blur" string
                literal for D_80107B90.
  -> 6750       .rodata linked AT the ROM pool: `.rodata 0x80107B90 : SUBALIGN(8)`.
                The function's pool is assembler-built in first-use order with no
                dedup, so the C now emits the ENTIRE 0x80107B90..0x801081DC block;
                %hi/%lo of every literal/jtbl compare exactly.
  -> 6849       ./w pool exposed REAL bugs the old "pool = harness artefact" class hid:
                sec09 five damping factors were 0.75x5, really 1.05/1.4/1.1/1.05/1.1;
                sec02 0.75 -> 0.15; tail four placeholder 0.5's -> -14.25/-7.0/-15.0/0.8;
                sec35 func_8014944C(unk07C, unk088) (2nd arg was a literal 0.1);
                3.8415927f -> 3.84159255f (cc1 rounds the former 1ulp high);
                six D_801FAA90 field mixups (unk037/036/03A/03B vs unk01B/01A/036/037);
                sec23 +-0.2f arms swapped; sec42 `sp38.y = unk07C = unk088 = f()` chain
                order; sec14 10<x/x<15 clamp restructured (see comment there, +233 incl.
                the pool realign); sec42 v-clamp `if (v<0.2 || v<3.0){if(v<0.2)..}` + xp.
  -> 6863       sec31 reload cluster CRACKED: store through a pointer (`pfb = &D_8028FB3C;
                *pfb = 0.0f`) in the skipped if-block.  cse.c invalidate_skipped_set:
                a varying-address store sets nonscalar -> all, invalidating every
                memory value, exactly the ROM's six-coordinate reload.  (Plausible
                original: FB3C/FB40 are fields of a struct written via pointer.)
  -> 6873       STACK SLOTS: sec40's quaternion is q48 (ROM $sp+0x48), not spD8.
                Slots follow FIRST-SEEN declaration order across wire.py's merged
                locals; ./w spoff is now empty.  Refutes "declaration order does NOT fix it".
  -> 6880       sec31 push-apart in ROM statement shape (sp28 scaled in place, y doubled).
  -> 6896       sec33 `hp = (s16 *)((u8 *)ip + 0xC)` pointer assigned early + `!(v < 10.0f)`.
  -> 7036       ONE NAME = ONE PSEUDO law (biggest lever of the session, +140): wire.py
                dedupes locals by name and gcc-2.7 has no live-range splitting, so a
                scratch `v` shared by four sections was one callee-saved pseudo
                everywhere.  Split into per-web names with the measured greedy
                (webs.py); kept list + dropped list in the note atop sections.c.

NEW TOOLS (all `./w <cmd>`, all re-run wire.py first):
  pool   rodata pool vs ROM (LCS over words; jtbl words compare as JT) + every
         'pool'-class text row.  "0 pool runs differ" = literal values+order exact.
  spoff  rows differing only in a $sp displacement + ROM-slot -> our-slot map.
  imm    I-type rows with equal opcode+regs but different immediate (wrong
         const / field / global, or a scheduling swap of neighbouring fields).
  webs.py (python, JSON trials) greedy web splitter, keeps only score gains.

UNDERSTOOD BUT NOT FIXED (next agent):
  * PRE-TAIL GAP: our tail starts at +0x73BC, ROM +0x7428 (27 words short) ->
    46 `j tail` rows are branch-len.  Net shortfall by section: sec31 ~6, sec16 5,
    sec34 4, sec35 4, sec42 3, sec14 2 ... closing it is worth ~+45 at once.
  * use_related_value (cse.c:1781): our cse rewrites a member address as
    (plus anchor_reg k) when the anchor (first-seen same-symbol address pseudo)
    is in a DIFFERENT basic block, so combine cannot refold it to %hi/%lo; the
    ROM keeps .y/.z absolute (sec34 loop, sec31 z after the dy test, sec30
    unk034.y).  Operand-order and `+=` respellings: no effect.  The anchor/first-
    seen order is the lever to look at (same-symbol-dep law).
  * tail clamp (0x801717A0): ROM keeps a redundant t<0 re-test; ours folds it.
    Hypothesis: cse's single-slot qty_comparison record is overwritten by the
    t<128 test in the ROM's shape but not in ours.  Inline-ternary and
    ROM-nesting variants measured -1/-2; reverted.
  * sec14 0x8016C24C `addu $v0,$s0,$zero`: ROM stores the three dv/x arms
    through a COPY of yp; a `yq = yp` local was neutral (copy-propagated).
  * sec01: ROM holds d/m/best in callee-saved $f22 and pick in $s6 (ours in
    caller-saved) -- the opposite of the web-split direction; merging m into d
    is semantically wrong (arms read d after writing m).

## SESSION 2026-10-30 (state 6450/7824 exact, 118 missing, 93 extra, 497 reg, 306 branch)

- Repo-level: pimgr/devmgr/lookathil/translate landed (dd2206e..) plus BOTH former
  lib blockers: startthread 70/70 and rotate 181/181 at commit dfe4212. The
  startthread win was an assembler-layer rule (old gas NEVER swaps the first insn
  after a .set noreorder block into the following branch's delay slot; fixup_asm
  now has _old_gas_no_swap_after_noreorder under --sdk) and rotate's was a
  source-ARM question (xxsine/yxsine/zxsine as MACROS, pre-K arm). The no-swap
  rule is --sdk-gated for now; if game-region residuals are delay-slot-shaped
  (probe_reorg_delay_slot*.py) it may extend -- a helper session is checking.
- OPEN EXPERIMENT (this session, not yet reverted): tail.c clamp chain rewritten to
  the ROM nesting (D_801081CC test outermost, 0.0f inner). exact 6448->6450 but
  rows 7823->7824: we now emit an extra `mtc1 $zero,$f0` (0.0 materialised) where
  the ROM preloads 0.0 in $f4 upstream, our compares read $f20 not $f2, and the
  first branch is bc1f not bc1fl. Held pending the pass-order theory below.
- PASS-ORDER THEORY (may subsume ALL remaining REG/branch-len residues): the real
  SN toolchain likely ran mips-ldg-max-conditional-copies BEFORE flow/
  reorder-blocks; our cc1 (tools/sn272/cc1-sn0001 = bash wrapper running the real
  Windows cc1n64.exe under WINE, NOT a Linux build) runs it after, per the
  gcc.11/gcc.7 pass-list evidence. Sources for experiments:
  ../oldgcc/gcc-2.7.2.{2,3} + build272*.sh. Any rebuilt cc1
  must first reproduce sn0001 on everything except the pass order (see the
  stock-cc1 traps warning atop tools/try_match.sh).

## State (2026-09-15)

    7826 rows   6448 exact   116 missing    95 extra   (pool 360, branch 308)
    Latest session (6390 -> 6445 exact, 167 -> 116 missing, 134 -> 106 extra):
    (1) sec01 uninitialised-ev bug + missing store fixed (+3);
    (2) sec11 wrong callee (func_801754C0 -> func_8017541C) un-merged a spurious
        cross-jump and restored sec05's 16 inline rows -- CASCADE (+13);
    (3) sec11 unk062 -> unk188 field fix (+1);
    (4) sec30 inline-ternary divisor (+15);
    (5) sec32 inline shared tail-call per-arm (+11);
    (6) sec33 inline blend/func_80149398 tail per-arm (+10);
    (7) sec30 unk12==5 EXIT control-flow bug (+2);
    (8) sec04 -> case 30 shared-store cross-jump (correct structure, neutral).
    See SOLVED + CROSS-CASE GOTOS (2026-09-15) below. Two reusable levers this session:
    INLINE-TERNARY-IN-EXPRESSION (sec30) and INLINE-SHARED-TAIL-PER-ARM (sec32/33).
    NOTE: branch-len climbed 287->308 as a side effect of the inline restructures
    (block offsets shifted); those are not real defects and settle as blocks align.
    VERIFIED clean by full-function scan: all 300 jal callees correct; no wrong
    call-arg immediates; no wrong andi/ori/slti masks. Remaining diffs are REG
    alloc (525), branch-len drift (287, self-correcting), POOL artifact (362),
    cross-jump placement (sec36 D_801FAA90 CSE), and FP scheduling (sec31/42/44/33).
    BIG (prior): $fp spill eliminated + prologue/epilogue aligned (provisional=20,
    frame 0x118 natural). sec42 tail restructured (88->64).
    $fp spill eliminated + prologue/epilogue aligned via provisional=20 (frame 0x118).
    Latest: sec42 tail RESTRUCTURED + c5 hoist (88->68 fixable, correct control
    flow + q48 blend + D_801EAB24 hoist). D_801ED3EC unified into D_801ED3E0.unk0C (+9 exact). Earlier:
    D_8028FB3C s16->f32 (sec31 REAL 3->2; the ROM stores it with
    swc1, we had it as `= 0` int store). sec30 confirmed unfixable from source
    (pointer-anchor 45->73, block reorder 45->50, both reverted).
    This pass: sec20 6->1 (invert-if/else), sec02 5->2 (MIS-SPLIT CONSTANT:
    `0.75 / 0.75` was really `1.2 / 0.05` -- a genuine wrong-value bug).
    7th pass: sqrtf resolver (+10), sec02 16->5, sec33 50->44, sec40 21->18.
    -- 4th pass was 6288 exact / 182 missing / 152 extra --

**sqrtf RESOLVER FIX (was inflating REG/branch across ~10 sites).** gcc
inlines `sqrtf` as `sqrt.s; c.eq.s (NaN check); bc1t; jal <fallback>` and the
fallback is a plain `jal sqrtf`. `sqrtf` does not match the resolver's
`func_[8hex]` pattern, so it was parked at 0x80400000 -> every sqrtf site had a
bogus `jal 0x80400000` (wrong target = REG + wrong branch-len). The ROM's sqrtf
fallback lives at 0x801C4030. build.sh/bytes.sh now special-case
`sqrtf = 0x801C4030;` in the park awk. If a future named libc call parks the
same way (`nm -u` shows a bare name), map it the same way -- find its ROM
address from the `jal func_XXXXXXXX` the aligner shows opposite our park call.
    sec39 + sec43 + sec22 now byte-exact (0 fixable). Frame provisional
    trimmed to 48 bytes; $fp/f28-f29 allocation is the remaining frame gap.
    -- earlier this pass: 7888 rows 6285 exact 181 missing 157 extra --

Remaining REAL/ADD/REM rows are now DOMINATED by allocation-class differences,
not clean bugs: register-class ($fp vs $f28/$f29), addressing-mode (absolute
global vs pointer+offset for the SAME struct member -- gcc picks per-load,
looks random, tried both directions), CSE of small constants (xori-imm vs
reg-compare), and instruction scheduling (same insns, shifted 3-5 slots).
Confirmed non-productive levers this pass: naming a Vec3* to anchor
&D_802902D8.unk034 (sec32 8->18, reverted), Sub7530* to anchor D_801E7530[0]
(sec42 88->112, reverted), statement reorder in sec30 (no change). The clean
structural bugs (wrong prototype/field-type/constant/operator) are essentially
exhausted; what is left needs the whole-function allocation to converge, which
is gated by the FRAME/$fp issue above.
    Sections at ZERO fixable: sec11, sec22, plus the original 16
    (sec00 03 07 08 09 17 18 19 21 23 24 25 26 28 37 38).

    sec42  648 exact   88 fixable   <- ob-loop interior (scheduling); no more
                                       big gap clusters, all under 6 rows now
    sec33  360 exact   50  (head done; rest = f64 blend sched + POOL dedup)
    sec30  122 exact   45  (scheduling displacement; statement reorder does
                            NOTHING here, confirmed -- it is register-driven)
    sec44  473 exact   33  (do-loop scheduling + strength-reduction base choice)
    sec31  191 exact   31  (Vec3 push-apart: CSE/reload drift)
    sec40  371 exact   21  (ramp done; rest = unkDC-pointer reg numbering +
                            i-loop induction-base choice D_802996E8 vs 80299700)
    sec01  282 exact   23  (mostly f-reg allocation now)
    tail   217 exact   18 · sec05 16 (NOT a bug) · sec02 16 · sec14 12
    sec36  12 (case-40 tail dup) · sec35 10 · sec34 9 (addr-mode drift) · sec27 4

Session-2 cumulative wins: sec44 61->33, sec33 66->50, sec40 77->21,
sec02 27->16, sec04 17->2, sec22 7->0, sec14 66->12, sec20 33->6, sec11->0.
Total this session: 5957->6285 exact, 364->181 missing, 301->157 extra.

Checkpoints: `sections.c.ok1` … `.ok25`, then TIMESTAMPED `sections.c.HHMMSS`
(`./w save` uses time-of-day names, not okN). Latest good = highest timestamp.


**$fp SPILL CRACKED (+17 exact, 2026-09-15).** The function was saving $fp
(9th callee-saved GPR) + $f20-$f27. ROOT CAUSE: a `ve = &D_8029F398[i];
ve->x...` pointer-walk in sec44's else-branch made gcc keep an EXTRA base
pointer (a redundant copy of &D_8029F398[0]) live, overflowing into $fp -- a
WHOLE-FUNCTION frame regression. Reverting to pure indexing
`D_8029F398[i].x...` dropped $fp entirely: +17 exact, branch-len 306->284,
prologue no longer saves $fp. This is the handoff's #1 lever ("array indexing
NOT pointer walking") operating at the frame level: a single pointer-walk
anywhere can force $fp and desync the entire prologue/epilogue/spill layout.
So: NEVER introduce `p = &arr[i]; p->field` in a loop that also indexes the
array elsewhere -- it costs far more (whole-function $fp) than it saves locally.
PROLOGUE/EPILOGUE ALIGNED (+24 more exact, total 6390): the wire.py PROVISIONAL
padding was sized to force the frame to 0x120 (ROM size) but that pushed the
saved-reg area UP, misaligning EVERY save/restore offset. Trimming it to 20
bytes gives our code its NATURAL frame 0x118 (correct -- we save 8 FPRs not 10),
and now $ra/$s0-s7/$f20-f27 all save & restore at the ROM's exact offsets. The
ONLY remaining prologue/epilogue diffs are the `addiu $sp` (0x118 vs 0x120) and
the 4 $f28/$f29 save+restore rows -- both tied to the ROM saving 2 UNUSED float
regs ($f28/$f29 are never referenced in the body; a gcc allocation artifact we
cannot force). ~6 unavoidable rows, but aligning everything else was worth +24.
LESSON: do NOT pad the provisional to force the ROM frame size; let the frame
be natural so the save OFFSETS align. Frame-size match is worth less than
save-offset match.

## STRUCTURAL DECOMP VERIFIED COMPLETE (2026-09-15)

Exhaustively swept every non-scheduling defect class -- ALL clean:
  - missing stores (REMOVED sw/sh/sb/swc1 to a global) -> none; all are the
    same stores, differently addressed or placed.
  - missing calls (REMOVED jal) -> none; sec05's two are cold-block relocation.
  - signedness/type loads (lb/lbu, lh/lhu, sw/swc1) -> zero.
  - float-vs-int prototype args (spurious trunc/cvt on a call arg) -> zero.
  - float/double precision (mul.d/div.d/cvt.d where ROM is .s or vice versa)
    -> zero (only sec30 has one cvt.d.s that is scheduled differently).
  - mis-split rodata constants -> all fixed (0.75/0.75->1.2/0.05 etc).
  - pointer-walks creating spurious base regs -> ve fixed (was the $fp cause).

CONCLUSION: every instruction the ROM emits, we emit (except the dead
$f28/$f29 saves and cold-block placement). There are NO wrong-operation bugs
left. The remaining ~366 actionable + ~527 REG rows are 100% gcc's ARRANGEMENT
of correct instructions -- register allocation (which reg holds which value,
base-anchor vs absolute addressing), instruction scheduling, and branch-likely
codegen -- plus the ~6-row $f28/$f29 artifact. Branch-len self-corrects as
blocks align (348->284 this session); the REG rows need gcc to make identical
allocation choices, which is emergent from pressure and not source-steerable
now that the C is structurally correct.

## IMPORTANT: the standalone harness == the real build (codegen-wise)

(2026-11-26: now MEASURED by a real link, not argued from the flags --
`./w rom` links the whole ROM and the linked function is byte-identical to the
standalone one, 0 of 7730 words, with nothing else in the image disturbed.
See LINKING.md.  The "blocker" section further down is solved.)

Verified 2026-09-15: the repo compiles src/code_80165340.c with
`cc1 -O2 -G0 -quiet` + `as -O1` (Makefile:258-259). bytes.sh/build.sh use the
EXACT same (`cc1 -O2 -G0`, `as -O1`). So the .text bytes `./w diag` measures
are byte-identical to what `make verify` would produce for this function.

CONSEQUENCE: getting `./w rom` to LINK would NOT improve the match. The
register allocation, instruction selection, scheduling, and $fp/frame layout
are ALREADY exactly the real build's. The only thing the standalone differs on
is the rodata POOL offset (our pool lands right after our .text; the ROM's is
in the shared object) -- and POOL rows are already excluded from the bug count.
So do NOT chase the rodata jtbl integration hoping to fix REG rows: it gives
ZERO match improvement and risks the passing repo build. The `./w rom` link is
purely a "can it drop in" milestone, orthogonal to byte-match quality.

The ONLY way to reduce REG/scheduling rows is C-level changes that make gcc
allocate/schedule differently (the levers). The $fp spill (we use $s0-s7+$fp
and $f20-f27; ROM uses $s0-s7 and $f20-f29) is a whole-function pressure
property -- 1 extra int live-range, 2 fewer float. Not yet cracked.

## MEASUREMENT RACE — READ THIS FIRST

(2026-10-30b: the POOL class below is OBSOLETE -- .rodata now links at the ROM
pool and the C emits it; 'pool' rows are real.  Use ./w pool.)

`./w diag/win/gaps/rank` compile the WIRED `func_8016A058.c`, and only
`./w score` (or serve.py's watcher, if the UI is running) re-runs `wire.py`.
An edit followed immediately by `./w diag` in the same shell command races the
watcher and can measure the PREVIOUS state. Always do:

    ../.venv/bin/python notes/func_8016A058/wire.py && ./w diag secNN

Several "this edit made it worse" results in the old log were this race.
wire.py's DECL regex now knows `s8`/`u16` locals (it silently dropped them
before, which broke the wired build with a mid-block declaration).

**Resolver now handles `D_XXXXXXXXf` float-view names.** build.sh/bytes.sh
matched only `(D_|func_|jtbl_)[0-9A-Fa-f]{8}$`, so a name with a trailing `f`
(the repo's "accessed as float*" convention, e.g. `D_802900E0f`) fell through
to the 0x80400000 parked-symbol bucket and mis-resolved -- showing as a bogus
`lui 0x8040` REG/POOL diff. The regex now accepts an optional `f?` and keeps
the full name on the LHS (`D_802900E0f = 0x802900E0;`). Any future `D_...f`
resolves correctly now.

**FRAME SIZE / $fp -- the highest-value unsolved lever (affects EVERY
stack-touching section as REG rows).** The ROM frame is `0x120`; the ROM saves
$s0-$s7 and $f20-$f29 (10 float regs) and NEVER uses $fp. Our build was `0x128`
and saved $fp plus only $f20-$f27. Two parts:
  1. wire.py emits a PROVISIONAL padding block for unused aggregates the
     original declared (`Vec3 z1,z2,z3` + ...). It was 56 bytes; the real
     value is 48 (`Vec3 z1,z2,z3;`), which makes the prologue `addiu $sp`
     match. Trimmed -> +2 exact. If head's $ra/saved-reg offsets still differ,
     this block size is the first thing to retune.
  2. The remaining gap is a register-CLASS choice: the ROM allocated two more
     values into callee-saved FLOAT regs ($f28/$f29); ours spilled one to the
     GPR $fp instead. That is whole-function allocation, not steerable from
     source -- but if peak float pressure drops (e.g. sec42 needs fewer live
     doubles) $fp should disappear and ~30 head REG rows + epilogue rows across
     every section flip to exact. This is the big prize behind "registers fall
     in line."

**MIS-SPLIT CONSTANT: `X / X` (same literal twice) is a red flag.** sec02's
`D_801EEC40 * 0.75 / 0.75` (== *1) was really `* 1.2 / 0.05` (== *24). The splat
labelled 0x80107E30/E38 as absurd doubles (4.6e-62); the real doubles STRADDLE
the labels -- reassemble the words: mul const = word@E34:word@E38 =
`3FF3333333333333` = 1.2, div const = word@E3C:word@E40 = `3FA999999999999A`
= 0.05. Symptom in the diff: a REMOVED pair of `lwc1` loads (the ROM loads the
constant twice) because our identical `0.75/0.75` got CSE'd to one load. When
you see `* C / C` with the same C, or a REMOVED lwc1-pair, check the rodata
words at the ROM's %lo offsets and reassemble across the .align boundaries.

**DEFAULT-THEN-OVERRIDE where the ROM DUPLICATES

**DEFAULT-THEN-OVERRIDE where the ROM DUPLICATES: explicit if/else with the
SIMPLE case falling through.** sec20 had `div = C; if (unk02 != 0) div = C*K;
r = dist/div;`. gcc CSE'd the `C` load and did ONE divide; the ROM loads `C`
in BOTH arms and divides in BOTH (no CSE), branching `bnez unk02 -> complex`
with the simple arm as fall-through. Rewriting as
`if (unk02 == 0) div = dist/C; else div = dist/(C*K);` -- note the `== 0` so
the SIMPLE arm is the fall-through and the branch is `bnez` to the complex arm
-- reproduced the duplicated loads/divides: sec20 6->1. The `!= 0` form (simple
in the else) gave `beqz` + a backwards `j` and was worse. So: (1) duplicate the
whole computation into each arm (do not factor a shared temp+CSE), (2) invert
the condition so the ROM's fall-through arm is your `if` arm. The ternary form
`cond ? A : B` did NOT work here -- use real if/else.

**Wrong field access = int->float convert

**Wrong field access = int->float convert (mtc1+cvt.s.w) where ROM does lwc1.**
sec40's `func_80133998(...,0xF,...)` passed `unkDC->unk48[0].unk00 * D_801EF444`
(unk00 is s16 -> mtc1/cvt.s.w) but the ROM reads `*(f32*)((u8*)unk48 + 0xB8)`
directly (lwc1). Wrong offset AND wrong type. When our side shows mtc1+cvt.s.w
on a value the ROM loads with lwc1, we named the wrong (integer) field.

**Signed vs unsigned byte/half loads pin the field's signedness.** Rec.unk00A
compared `== 1`/`== 10` read as lb (s8) in the ROM; it was u8 (lbu). Value-equal
but wrong opcode. All lb/lbu and lh/lhu mismatches are now cleared -- if a new
one appears, flip the field's u8<->s8 / u16<->s16 to match the ROM opcode.

**Fabs idiom: `0 < x` not `x <= 0`.**

**Fabs idiom: `0 < x` not `x <= 0`.** The ROM writes `x = fabs(x)` as
`if (!(0.0f < x)) x = -x;` (emits `c.lt.s 0, x; bc1t skip; neg`). Our
`if (x <= 0.0f) x = -x;` emitted `c.le.s x, 0` -- logically equal, wrong
opcode. sec01's plane-normal fabs fixed this way (REAL 7->6); the loop just
above it already used the `!(0.0f < best)` idiom, so match it.

**Name a subexpression to fix a store's SCHEDULING position.** sec02 had
`v = a*a+b*b; unk058.x = unk058.z = 0; func(-(sqrtf(v)/C), ...)`. gcc emitted
the two zero-stores AFTER the sqrt/div; the ROM puts them BETWEEN the div and
the negate. Folding the sqrt/div into the named value --
`v = sqrtf(a*a+b*b) / C; unk058.x = unk058.z = 0; func(-v, ...)` -- made the
div happen first, the zeros land next, the negate at the call: sec02 16->5.
This is the one reliable scheduling lever found: when independent stores sit
between a multi-op float expression and its use, computing the expression into
a named local first fixes where the stores land.

**CORRECTED 2026-09-15 -- the `- 0.0f` WAS a real (small) source bug.** The ROM's
`sw $zero,0x2C($sp); lwc1; sub.s` is NOT a spill artifact: 0x2C($sp) is
`sp28.y`, so the original source is
    sp28.y = 0.0f;                                   /* -> sw $zero (0.0f==0 bits) */
    D_802902D8.unk034.y = D_802902D8.unk034.y - sp28.y;   /* -> lwc1 + sub.s */
Writing it that way reproduces the ROM's three instructions EXACTLY, where
`- 0.0f` emitted `mtc1 $zero` + `sub.s` and could never match. Applied. Score is
flat (exact unchanged, +1 extra) only because the block is still mis-scheduled by
the CSE/hoist issue above, but the idiom is now correct and rows moved 274->275
of 288 (the right direction -- see the TAIL-ALIGNMENT ROADMAP).

**sec39 was a real prototype bug (now byte-exact).**

**sec39 was a real prototype bug (now byte-exact).** `func_80160610`'s 3rd
param is `f32`, not `s32`. With `s32` the call emitted `trunc.w.s` (float->int
convert); the ROM passes the raw f32 bits in $a2 via `lw`. Whenever a call
shows `trunc.w.s`/`cvt` on an arg the ROM loads with plain `lw`/`lwc1`, the
prototype's param type is wrong.

**Constant reused across an unrolled sequence wants a named local.** tail's
three `.../ D_801081A8` divides each reloaded the divisor; the ROM holds it in
$f20. `t = D_801081A8;` once, then divide by `t` -> the reload disappears
(-5 extra). Same lever as the pool-constant-in-callee-saved-reg note.

**wire.py now collects tail.c locals** (it only scanned head + case bodies
before; tail decls were silently dropped and only worked when their names
happened to collide with a section local). It also knows the `Sub7530` type in
the DECL regex (ordered before `Sub`).

## Tooling — everything is `./w` from the repo root

`make` and the mips binutils are NOT on PATH by default; `./w` puts them there.

    ./w ui              live viewer -> http://localhost:8765 (edit+save = auto rebuild)
    ./w score           rebuild + score
    ./w rank            all 39 sections ranked by fixable rows (ONE build, ~3s)
    ./w diag secNN -v   one section categorised, with the offending rows
    ./w win LO HI       aligned ROM-vs-ours window
    ./w gaps N          worklist: missing/extra clusters >= N
    ./w swaps           blocks we emit in the wrong place
    ./w rom             build the REAL rom with this C swapped in
    ./w verify          build+verify repo as-is (passes)

**Categories matter.** Only REAL + ADDED + REMOVED are bugs:

    REG     right instruction, wrong register   -> allocation, downstream
    POOL    differs only in the rodata offset   -> harness artifact, NOT a bug
    BRANCH  right branch, wrong displacement    -> self-fixes, NOT a bug

POOL is because we link this one function standalone: our `.rodata` lands at
0x80171830 (right after our `.text`), the ROM's pool is at 0x80107xxx with the
whole object. The CONSTANTS ARE IDENTICAL — verified, e.g. `3ff9999999999999a`
(1.6) sits at our 0x80171944 and the ROM's 0x80107CD8. Never chase these.

Two classifier bugs already found and fixed — do not reintroduce:
- COP1 register fields are ft[20:16] fs[15:11] fd[10:6], NOT rs/rt. Getting this
  wrong inflated REAL ~3x.
- `./w rank` used to rebuild 78 times (>2 min). It is one build now.

## Levers proven this session (2026-09-14)

- **Named pool-constant variables.** ROM keeps f32 pool constants in
  callee-saved f-regs across calls (`v = D_8010813C;` -> $f20). The SAME
  variable can be reassigned different constants in different blocks (sec42's
  `v` is D_80108134 in the head loop, D_8010813C in the D_8029F468 block, and
  the ==1 loop's distance temp -- one variable, $f20 everywhere). Which var
  gets f20 vs f22 is decided by whole-function pseudo priority: if the regs
  come out SWAPPED, some other block is sharing the variable wrongly.
- **Drop pointer temps when the ROM reloads.** `if (D_80290140[i]) { use
  D_80290140[i]->x }` (reload after calls) vs naming `pp` (callee-saved,
  no reload). The ROM tells you which: fresh `lw` after a jal = no temp.
  sec36's `wsc` was wrong for this reason -- every use is a fresh
  `lw 0x304($at)` in the ROM.
- **Struct copies.** Three integer lw/sw = aggregate assignment
  (`D_8029F978.unk034 = D_80290200;`, `*(Vec3 *)&a->unk084 = ...`), never
  member-by-member float copies.
- **Embedded assignment stops fold.** `(1 - i) * 0x28 - (dd = x - 0x30)`
  keeps gcc from folding the constants together (sec42 loop 2).
- **Pointer temp stops reorder.** `hp = &D_801F1A98[i]; a = *hp; b = -1;
  c = *hp;` keeps the second load AFTER the intervening store (direct array
  indexing lets gcc prove no-alias and hoist). Same idea: `ip`/`yp`/`bp`
  pointer vars reproduce la-plus-offset addressing and per-arm stores
  (sec33 head, sec14, sec20).
- **Ternary-shaped conditions.** Two ROM patterns that look like && / || but
  are not: `(a < -lim ? -lim : a) < lim` (sec27 -- the old ||-form was
  semantically WRONG, recompute happens INSIDE bounds) and
  `dy > 0 ? dy < A : -dy < B` (sec31 -- the || form re-tests dy<=0, ROM
  does not). bc1fl with the arm-2 operand in the annulled delay slot is the
  giveaway.
- **Real switch statements.** beq mid-value first, then slti split = gcc
  case tree. sec01's 0/1/2 chain is a `switch`, not if/else.
- **Fewer call args than the repo prototype.** The ROM's compile unit for
  this file declared func_80149724 with 3 args (no a3, no 0x10(sp) store)
  and func_80145298 as (Anim*, f32, s16, s16, f32) with real values, not
  zeros. Trust the arg-setup instructions, not existing headers.
- **Field types from opcodes.** lb/lbu/lh/lhu/sh mismatches found and fixed:
  D_801F1A98 is s16[], D_8029012E s16, D_801EAB24 s16, D_8029F482 s16,
  Rec.unk260 s16 (the D_80299960 store is really
  `D_80299700[mode->unk02].unk260 = 10`), INode.unk0D s8, Ctl store in sec20
  is unk188 not unk062. Seg is {s16,s16,f32,pad} -- sec40 compares
  `unk48[i].unk04 + lim`, not unk02 + v.
- **List heads are structs.** `for (on = D_802993A0.next; on != &D_802993A0;)`
  -- the ROM derives &head as &head.next - 4. Never declare the .next slot
  (D_802993A4) as its own global.
- **Single vs double multiply from the cast position.** `(f32)(A) * B`
  keeps the outer multiply SINGLE (B is f32); `(f32)(A * B)` promotes B to
  double and emits mul.d. sec04's `unk058.y = (f32)(sum) * (u/k)` was doing a
  double multiply until the cast was moved inside. Splitting into two
  statements (`y = (f32)(sum); y = y * (u/k);`) also makes gcc keep the stored
  value live in the reg for the second op instead of reloading (sec04 17->2).
- **Chained self-assign reproduces a redundant store.** The ROM stored one
  loaded value to TWO addresses, one of which was the source: that is
  `a->unk07C = a->unk088 = a->unk07C;` (one load, store unk088, store unk07C),
  not `a->unk088 = a->unk07C;` (sec22).
- **`(u16)` cast forces lhu, and signedness is PER SITE.** A signed s16 field
  read for `(u32)(x - k) < n` emits lh; the ROM used lhu -> write
  `(u32)((u16)x - k) < n`. But the SAME field is read signed elsewhere: sec02
  reads D_8028FBD8.unk12 with `lh`+`slti` at one comparison (`unk12 > 1`,
  plain) and `lhu`+`sltiu` at another (`(u32)((u16)unk12 - 1) < 4`). Match the
  opcode at EACH site; do not blanket-cast or blanket-retype the field.
- **unk062 vs unk188 is a RECURRING mislabel.** The source decompile put
  `D_802902D8.unk0D8->unk062` where the ROM reads Ctl.unk188 (lbu 0x188) in
  sec20, sec22 AND sec02. sec11 line ~567 is the ONE genuine unk062 (verified:
  sec11 is byte-exact). When a lbu offset mismatches by exactly this pair,
  it is the mislabel; grep `unk062` when a Ctl flag test is off.
- **df/diff hoist + full-path recompute (sec40 ramp).** `diff = A - B` used in
  two branch tests wants to be a named local (gcc drops it in the first
  branch's delay slot), BUT a THIRD path that also needs `A - B` recomputes it
  fresh -- so `v = (A - B) + B;` there, NOT `v = df + B;`. And the else
  condition tested `A > 0` when the ROM tested `(A - B) > 0`: a real bug.
- **Array-element pointer for repeated `arr[i].field`.** `ve = &arr[i];
  ve->x` vs `arr[i].x` when the ROM forms the element address once and reads
  members off it (sec44). Same family as the "array indexing not pointer
  walking" lever but the OTHER direction — here naming the element pointer is
  what matches, because the loop already had `i` as the index.
- **Missing-code smells.** A REMOVED cluster ending in a store you never
  wrote is usually a genuinely missing statement, not scheduling: sec35 was
  missing a whole else-arm (`unk088 = func_801496C8(func_80147460(unk058.x,
  unk058.z))`), sec02 was missing `unk058.y = (f32)(D_801EEC40 * 8.0 / 0.05)`
  after the func_8016049C call.

## Known-stuck residue (do not burn time without a new idea)

- sec36 ADDED 11: cases 36+40 share the `unk038/D_801EC740` tail in the ROM
  (cross-jumped, one copy at 0x80170238). Our wired build compiles the two
  copies with different regs so jump.c will not merge them. Likely fixes
  itself as surrounding allocation converges.
- sec42 ob-loop interior (~40 rows): per-iteration reload scheduling of
  ob->unk018 (path-limited cse -- reloads at jump targets, reuse along
  fallthrough), the D_801EAA48 index math (ROM hoists only the lh, we hoist
  the whole address; c5/fy/fz variable experiments measured WORSE), and the
  first-arm break-block layout.
- sec30/sec31: same-instruction clusters displaced 3-5 slots by the
  scheduler; driven by register assignment upstream, not by source shape.
- sec42 loop-2 lhu placement (4 rows): operand-order and += rewrites had
  no effect; unk2E's load wants to sit between srl and addu.

## The levers that actually work (older notes, still valid)

Five source-level changes that move what looks like scheduling noise:

1. **Array indexing, not pointer walking.** BIGGEST WIN OF THE PROJECT.
   `r = &D_80299700[i]; r->x` vs `D_80299700[i].x`. The ROM refolds
   `lui; addu $at,$at,$s0` at every access — the base is in the %lo and $s0 is
   the byte INDEX. sec44 405 -> 459 exact, plus +37 elsewhere.
2. **if/else ARM ORDER controls block layout.** `if (w==0){A}else{B}` ->
   `if (w!=0){B}else{A}`. sec42 565 -> 580. `./w swaps` finds these.
3. **Operand order in a comparison** (`A < B` vs `B > A`) sets evaluation order,
   hence schedule and registers. Not universal — gcc canonicalises some.
4. **Naming a subexpression** forces it to be evaluated first.
5. **A global read BETWEEN two tests** proves an `||` chain is really two
   separate `if`s (the load can't live inside one expression).

Plus: a value carried in a register to one store at a merge vs stored per-arm —
check the ROM's actual store count before assuming. sec01 has exactly 3 `sb` to
D_8028FBEC, one of them `sb $zero`, which proves per-arm stores in the C with
cross-jumping merging the shared tails.

## Do NOT retry (all measured, all worse)

- sec01 0x8016B2C4 as a ternary — gcc emits an extra `j`. bc1tl+annulled is the
  IF form here. (It IS a ternary at 0x8016B1F0 — test each individually.)
- sec30 `tm = cond ? x : 5.0` — 121 -> 113 exact.

## SOLVED (2026-09-15)

- sec32 switch: +12. Arms did `kind = N; break;` into a shared-tail
  `func_801A9054(&D_802902D8, kind, 1)`. That makes gcc park `kind` in a
  callee-saved reg across the merge. The ROM instead sets a1=N per-arm and shares
  only the `jal`. FIX: INLINE the tail call into each arm with the literal
  (`func_801A9054(&D_802902D8, N, 1); D_802902D8.unk088=...; return;`); gcc's
  cross-jumping re-merges the identical calls into one shared jal while keeping
  a1=N per-arm -- matching the ROM. LESSON: a "shared tail reached via a merge
  variable" is frequently WRONG. When the ROM sets the call ARG per-arm and shares
  only the jal, inline the whole call+tail per-arm and let cross-jumping merge it.
  This is the inverse of the usual "extract a shared tail" instinct.
- sec33 blend/func_80149398: +10 (missing 137->118, extra 121->108). SAME pattern:
  the if/else arms set blend, tgt, sp38 then converged to a shared
  `func_80149398(tgt, tgt, blend, &sp38, 1.0f-blend)`. Inlining that call+`sp38.y+=`
  into BOTH arms (with the literal tgt per arm) matched the ROM's per-arm arg setup
  + cross-jumped jal. Branch-len rose (+20) but exact went up -- branch-len is not a
  real defect and self-corrects. RULE OF THUMB: any local (scalar OR fp OR pointer)
  set in every arm of an if/else and consumed only at a trailing shared call is a
  candidate -- inline the call per-arm and measure.

## COMPILER FLAGS ARE CORRECT -- PROVEN BY SWEEP (2026-09-16)

Across sec31, sec34 and sec42 the ROM consistently RELOADS a value where our
build CSEs it across a basic-block boundary. That pattern looked like it might be
a FLAG mismatch (gcc 2.7.2 -O2 turns on -fcse-follow-jumps / -fcse-skip-blocks),
so every plausible flag was swept against the full score. RESULT -- `-O2 -G0`
alone is the best; DO NOT go flag-hunting again:

    baseline (-O2 -G0)          6448 exact   117 missing    92 extra
    -fno-peephole               6448          (identical -- no effect at all)
    -fno-thread-jumps           6386
    -fno-strength-reduce        6374
    -fno-force-mem              6372
    -fno-cse-follow-jumps       6359   (missing 113 but extra 145 -- overcorrects)
    -fno-schedule-insns2        6269
    -fno-cse-skip-blocks        6266
    -fno-expensive-optimizations 5919
    -fno-delayed-branch         5734
    -fno-rerun-cse-after-loop   5556
    -fno-cse-follow-jumps -fno-cse-skip-blocks  -> cc1 FAILS to compile

So the CSE-vs-reload difference is NOT a flag. It comes from basic-block
STRUCTURE: gcc 2.7.2's CSE works over extended basic blocks, so our source's
control flow is merging blocks that the original's kept separate. Any further
progress on sec31/sec34/sec42 has to come from getting the if/else nesting and
the ORDER of the tests to match the ROM's block layout, not from flags and not
from spelling tricks.

## INSTRUCTION-MIX DETECTOR (2026-09-15) -- use this to prove "no real bug left"

Per section, histogram the ROM-only rows vs ours-only rows by MNEMONIC and
subtract. A non-zero count for an ARITHMETIC op (add/sub/mul/div/cvt/sll/...)
means a genuine missing or spurious computation; a non-zero count for only
lw/lwc1/sw/swc1/lui/nop/j means the code is semantically right and only the
memory-op PLACEMENT (CSE, addressing mode, scheduling) differs.

    ./w win <start> <end> | python -c "...histogram '+' vs '-  ' lines..."

Result across every remaining section (2026-09-15): NO section is missing real
arithmetic. sec31 = +6 lwc1/+5 lui/+4 swc1 (pure CSE/reload); sec34 = +4 lwc1
(pure addressing mode); sec42 = a few sll/sra/addu (the D_801EAA48[c5*7] index
recompute / LICM, whose fix regresses); sec30/sec33 = +/-1. This is a SECOND,
independent confirmation that the decompilation is semantically complete and
what remains is codegen shape.

## sec01 STORE-SHARING HYBRID (2026-09-15) -- extra 96 -> 92

The histogram showed sec01 emitting 2 MORE `sb` than the ROM. D_8028FBEC is
written by 5 arms, but the ROM only emits 3 `sb`: two arms store INLINE and then
`j func_8016B2F0` PAST the merge, while the other three fall into a single shared
store at func_8016B2E8. Reproduce it exactly with a label + goto inside the
section (wire.py passes a plain `goto Lxxx;` through untouched, and
`/* LABEL Lxxx */` emits the label):

    if ((D_80290134 & 1) != 0)      { ev = 2;  ... }        /* merges */
    else if (d != 0.0f) {
        if (d < 1.6 || ...)         { D_8028FBEC = 0; ... goto L8016B2F0; }
        else if (d < 3.5 && ...)    { D_8028FBEC = 1; ... goto L8016B2F0; }
        else                        { ev = 2;  ... }        /* merges */
    } else                          { ev = -1; ... }        /* merges */
    D_8028FBEC = ev;
    /* LABEL L8016B2F0 */

sb imbalance went to ZERO, sec01 actionable 18 -> 15, global extra 96 -> 92.
NOTE: neither all-direct NOR all-merged is right -- the ROM is a HYBRID, and only
the hybrid removes the imbalance. Check the `sb`/`sw` histogram to find more of
these.

## *** func_8017797C SHARING -- THE REAL STRUCTURE, MEASURED (2026-09-16) ***

A whole-function `jal` census settles this. Counting call sites per callee,
ROM vs ours, across ALL 298 calls: the ONLY discrepancy in the entire function is
`func_8017797C` -- ROM 2 sites, ours 4. Everything else matches exactly. So
cross-jumping is NOT globally broken; it is these sites specifically.

THE ROM'S ACTUAL STRUCTURE IS TWO-LEVEL SHARING:
  * ONE shared CALL at 0x8016D434 (it lives inside sec17's if-body).
      - sec31 reaches it with `j func_8016D434` (0x8016DB2C) instead of its own jal
      - sec42's compare branches to it
  * ONE shared COMPARE at 0x801710C4 (it lives in sec42):
      `beq $v1,$v0,8016D434`, with the CONSTANT supplied by each caller:
      - sec26 does `j func_801710C4` + `addiu $v0,0x23` in the delay slot (0x8016D310)
      - sec16 does `j func_801710C4` + `addiu $v0,0x48` in the delay slot (0x8016B9CC)
  * A second shared call at 0x8016E844 (sec34).

WHAT WE PRODUCE: the 6 source-level call sites collapse to 4 jal (gcc merges 2);
sec26 and sec16 emit their compare INLINE instead of jumping into the shared one.

EXPERIMENTS (all measured, all reverted -- baseline 6448/117 missing/92 extra):
  * sec31 `goto L8016D434` ALONE -> jal count becomes EXACTLY ROM's (298 vs 298),
    extra 92->90, branch-len 307->306, exact 6448->6447. Essentially a wash on
    score, structurally correct. The single cheapest of these changes.
  * sec31 + sec42 both goto -> also 298 vs 298, but exact 6433.
  * sec42 goto alone -> exact 6433; sec42's own window goes 3 actionable -> 0.

WHY THEY ALL COST: gcc picks a DIFFERENT SURVIVOR for the merged block than the
ROM did. ROM keeps the EARLIEST copy (sec17, 0x8016D434); our gcc keeps a LATER
one (0x8016D320 or 0x80171070 depending on the variant). sec17 then LOSES its
`jal` and shrinks, which desynchronises ~8 downstream sections (sec38 -6,
sec17/37/40/41 -2, sec26/39/44 -1). That survivor choice is not controllable from
C -- it follows from the surrounding block sizes still being wrong.

CONCLUSION: our SOURCE for these sites is right; the gotos are a workaround, not a
fix. The genuine remaining gap is that sec26 and sec16 must jump INTO the shared
compare at 0x801710C4 (carrying 0x23 / 0x48), which gcc will only do by
cross-jumping -- and it currently merges only the call, not the compare.

## TWO sec42 SHAPE DIFFERENCES (2026-09-16) -- NOT correctness bugs, NOT applied

IMPORTANT CORRECTION: these are CODEGEN-SHAPE differences, not bugs. In both
cases our C is already semantically identical to the ROM -- same values, same
conditions, same calls. Only the instruction ORDER / sharing differs. Neither is
applied; both scored WORSE and were reverted. Do not describe them as bugs.
They are recorded only because they reproduce the ROM's literal shape, which may
matter once the tail gap closes (see TAIL-ALIGNMENT ROADMAP below).

(1) 0x801710C4 -- sec42's `unk0DC->unk04 == 0x33` BRANCHES INTO sec17's shared
    `jal func_8017797C` at 0x8016D434 in the ROM, where we emit our own inline
    copy. Semantically identical; gcc simply did not cross-jump it:
        sec17:  if (unk0DC->unk04 != 0) { /* LABEL L8016D434 */ func_8017797C(); }
        sec42:  if (unk0DC->unk04 == 0x33) { goto L8016D434; }
    Result: that window becomes 8/8 rows with the ROM's exact `beq` sense
    (ours previously emitted `bne`+inline `jal`). Cost: -2 instructions,
    tail gap 13 -> 18, global 6448 -> 6433.

(2) 0x80170F00..0x80170F60 -- the unk0C three-way store. TWO separate bugs here:
    (a) the ROM loads `D_802902D8.unk0DC` ONCE, hoisted above all the branches,
        and all three arms store through it; we RELOADED it in every arm
        (6 redundant lui/lw). Fix: hoist into a bare `Ctx *xp;` + `xp = ...;`
        (a bare decl -- wire.py cannot hoist a decl WITH an initializer).
        This alone: extra 92 -> 88, regs 499 -> 496.
    (b) ARM EMISSION ORDER DIFFERS (semantics are IDENTICAL -- the constants are
        NOT mis-assigned; v<0.2 -> D_80108178 and v>=3.0 -> D_8010817C either
        way). The ROM emits the arms as
        [store v][store D_80108178][store D_8010817C] and performs THREE
        c.lt.d tests (v<0.2, v<3.0, then v<0.2 AGAIN, the third one jumped over
        by threading from the first). Ours emitted [v][817C][8178] with only two
        tests. The correct shape is an ELSE-IF CHAIN whose FIRST arm is the
        v-store, not a nested if/else:
            if (!(v < 0.2) && v < 3.0) { xp->unk0C = v; }
            else if (v < 0.2)          { xp->unk0C = D_80108178; }
            else                       { xp->unk0C = D_8010817C; }
        With it, 0x80170F48/0x80170F58 load -0x7E88/-0x7E84 in the ROM's
        emission order (ours emits them the other way round). This is purely
        ORDER -- re-verify before believing it buys anything. Adding `f64 vd; vd = v;` and testing `vd`
        lets gcc CSE the cvt.d.s and is slightly better (6442 vs 6439).
    Residual: gcc still re-loads the 0.2 double for the third test where the ROM
    keeps it in $f4 -- ~2 rows.

## *** TAIL-ALIGNMENT ROADMAP (2026-09-15) -- THE SINGLE BIGGEST PRIZE ***

Every case body's early exit is `j <tail>`. The ROM's tail is at 0x80171480;
OURS currently lands at 0x8017144C -- exactly 0x34 (13 instructions) EARLIER,
because our pre-tail code is 13 instructions SHORT. That one offset makes
**45 exit rows** mismatch, and they are all counted as BRANCH-LEN (not
missing/extra), so they are invisible in `actionable` but cost 45 exact rows.

    CLOSE THE 13-INSTRUCTION PRE-TAIL GAP  ->  ~+45 EXACT IN ONE STEP.

Net (REMOVED - ADDED) per section, i.e. how many instructions each is SHORT:

    sec31 +14   <-- dominant; alone nearly closes the whole gap
    sec34  +4     sec35 +3     sec16 +3     sec33 +2
    sec44  -2     sec01 -4     sec14 -3     sec27 -2
    (tail +6 is AFTER the tail starts and does NOT affect the offset)
    pre-tail net = +15, vs the 13 needed.

sec31 is therefore the highest-value target in the whole function. Its 14
missing rows are ONE cluster at 0x8016DC74..0x8016DCA4: the ROM RELOADS all six
Vec3 coords from memory (D_8029030C/10/14 and D_8029F9AC/B0/B4, the last two via
base regs $v1/$a0) before recomputing sp28 at source lines 821-823, where ours
keeps them all in registers (CSE after the stores at 811-818).

ROOT CAUSE (measured 2026-09-15, supersedes the $f28/$f29 guess):
  * The PROLOGUE/EPILOGUE NOW MATCH BYTE-FOR-BYTE, frame 0x120, and WE DO save
    and restore $f28/$f29 exactly like the ROM (both save them and never use them
    in the body). The old "$f28/$f29 gap" note is STALE -- that is solved.
  * sec31 uses the IDENTICAL set of FP registers in ROM and ours
    ($f0,1,2,3,4,6,8,10,12,13,14,16,18,20,22,24,26). So it is NOT a register
    budget/pressure difference at all.
  * The real chain is CSE -> HOIST:
      lines 811-818 store to D_802902D8.unk034.* / D_8029F978.unk034.*;
      lines 821-823 read them straight back.
      gcc CSEs the just-stored values (store-to-load forwarding), so the
      recomputation becomes PURE REGISTER ARITHMETIC with no memory dependency,
      and gcc is then free to HOIST it ABOVE the `if (D_802900E0f[0x4F] <= 0.001)`
      block at 817-820. Our output does exactly that (the two `sub.s` land before
      the `lw $v0,0xE0($v0)`); the ROM does them after.
      The ROM did NOT CSE, so it had real LOADS there, and the float store
      `D_8028FB3C = 0.0f` inside the if-block ALIASES them (gcc 2.7.2 has no
      strict aliasing), which PINS the recomputation below the if -- producing the
      10-row reload cluster at 0x8016DC74..DCA4.
  * So the whole +13 hinges on defeating gcc's store-to-load forwarding across
    those six globals. Tried: routing the two .y stores through `f32 *`
    pointers (gcc folds `*(&X)` back to `X` -- literally zero change).
    No legitimate source spelling found yet; anything that works would have to be
    a real difference in the original code, not an artificial barrier.

ALSO TRIED AND REGRESSED (do not repeat):
  - sec16's real 0x48 tail. 0x8016B9C0 loads unk0DC->unk04 + 0x48 and jumps INTO
    case 42's compare at func_801710C4, i.e. it is semantically
    `if (D_802902D8.unk0DC->unk04 == 0x48) func_8017797C();` sharing case 42's
    `== 0x33` code from the `beq` onward. Writing that out is SEMANTICALLY RIGHT
    but gcc does NOT tail-merge it across that distance: sec16 went 47 -> 57 rows
    against a ROM 54 (overshoot), exact 6448 -> 6447, extra 92 -> 98. Reverted.
    If cross-section tail-merging is ever made to work, revisit this one.
  - sec31 recomputation reordered to x,z,y to match the first block: no change.
  - sec31 `a + (b + b)` explicit parens to force the ROM's `add.s $f0,$f0`
    doubling: gcc ignores the grouping; 6448 -> 6442. Reverted.
  - sec34: the ROM loads .x via the live base reg (`0x0($a0)`) but .y/.z
    ABSOLUTELY (lui+lwc1) -- that asymmetry is the whole +4. The loop PREAMBLE is
    byte-identical (both build $a0=&D_802902D8.unk034, $s0=&D_8029F978.unk034),
    so it is purely gcc's per-load address-CSE choice: it matches SYMBOL_REF+0 to
    the live reg but re-materialises SYMBOL_REF+4/+8. Mirroring it in C with
    `Vec3 *pa/*pb` used ONLY for `->x` while leaving .y/.z as globals: 6448->6439.
    NOTE: wire.py cannot hoist a declaration WITH an initializer -- declare bare
    and assign in a statement, or the wired file gets a C89 parse error.

TRIED AND REGRESSED on sec31 (do not repeat):
  - `sp28.y = 0.0f;` + `unk034.y -= sp28.y`   (6448 -> 6448, rows +1)
  - `sp28.y = 0.0f;` alone, dropping the y store (6448 -> 6441)
  - reordering the 6 stores to x,z / x,z / y,y ROM order (6448 -> 6442)
  - The `- 0.0f` is NOT a bug (already documented): the ROM makes 0.0 via
    `sw $zero,slot; lwc1` because it is reusing a SPILLED stack slot.
  - D_802900E0f is already `extern f32 *` (a pointer), and the writes in that
    block (D_8028FB40/D_8028FB3C) are absolute stores, so nothing in the source
    can legitimately force the reload. Confirmed register-pressure-only.

## CROSS-CASE GOTOS (2026-09-15)

- sec36 -> sec40 SHARED TAIL (+3, sec36 now 147 exact / 0 actionable). sec36 and
  sec40 have a BYTE-IDENTICAL tail (`if (D_801FAA90[D_80202218].unk038 != 0 &&
  D_801EC740 == 1) func_801764A8();`) that the ROM cross-jumps to func_80170238.
  Ours was emitting sec36's copy INLINE (11 ADDED = the D_801FAA90 index recompute).
  FIX: `/* LABEL L80170238 */` before sec40's copy + `/* TAIL-> L80170238 */ return;`
  replacing sec36's copy. Removed all 11 ADDED. THIS IS THE KEY CROSS-SECTION
  PATTERN: two SMALL sections with an identical multi-instruction tail the ROM
  shares -> label one, goto from the other. (Different from sec32/33 which inline
  a tail WITHIN one section's arms.)
- sec42 -> sec23 (func_8016D434, the shared func_8017797C jal): REGRESSED -15,
  +13 branch-len, reverted. sec42 is 862 rows; ANY cross-jump edit there ripples
  through hundreds of branch targets. RULE: only do cross-section tail-sharing on
  SMALL sections (<=~200 rows). Big-section cross-jumps always lose to branch churn.


- sec30 unk12==5 EXIT: +2 (real win, row count 176/176). The ROM's D_802901D0
  test block (func_8016D88C) EXITS (`j func_80171480`) after the D_8029F482 store,
  so `func_8016536C` (line 366) runs ONLY for unk12>5, not unk12==5. Added an
  explicit `return;` at the end of the `if (unk12==5)` block. This was a genuine
  control-flow bug in our source, not just layout.
- sec04 -> case 30 shared store: added `/* LABEL L8016D894 */` at sec30's
  `D_8029F482 = 1;` store and `if (D_802901D0 == 0) { return; } /* TAIL-> L8016D894 */
  return;` in sec04. Removes sec04's 2 inline-store ADDED (now cross-jumps to the
  shared store like the ROM). Branch SENSE matches after writing the test as
  `== 0` (beqz->exit, fall-through to goto). Currently score-NEUTRAL: the goto
  target (our store at func_8016D8B4) is 0x20 off the ROM's func_8016D894, so it
  reads as branch-len until sec30's internal layout aligns. Kept -- it is the
  correct structure.
- sec16 -> case 30 (func_8016D88C) fall-through goto: REGRESSED (-3), reverted.
  gcc lays the goto out as a far branch, not the ROM's deferred load-and-jump; the
  ROM re-loads unk04/D_802901D0 at the cross-jump target and defers the unk02==0
  branch to the block end. The C goto can't force that layout. sec16's two tails
  (->30, ->42) remain the hard unsolved cross-case work.
- sec07 (->20/->17) and sec05/sec11 (->39) are already 0-actionable (branch-len
  only); their stubbed returns produce correct length. Do not touch.

## NEGATIVE RESULTS (2026-09-15) -- do not retry these

- CACHING A STRUCT POINTER IN A LOCAL consistently REGRESSES, even when the ROM
  clearly CSEs it (loads once, reuses one reg). Tried sec27 (`Ctl *cp` for
  unk0D8: 6443->6440) and sec42 (`Ctx *xp` for unk0DC across the unk0C ternary:
  6443->6422, +14 branch-len). Removing the reloads shifts block layout and the
  branch-len churn + lost alignment outweighs the local win. The ROM's reload vs
  keep-in-reg is emergent; forcing it from source loses. Leave `D_802902D8.unkXX->`
  spelled inline.
- BIG sections (sec42 = 862 rows) are BAD experiment targets: any structural edit
  ripples through hundreds of branch targets (huge branch-len churn). Restructure
  SMALL/medium sections only; that's where sec32/sec33 wins came from.
- sec16 cross-case goto to a real LABEL at func_801710C4 (instead of `goto Lcase_42`
  head): NEUTRAL. gcc lays the goto out as a far conditional branch, not the ROM's
  deferred load-and-jump. The cross-case tails (4->30, 5/11->39, 6/16->42, 7->20)
  remain the hard unsolved structural work.

- sec30 `tm` divisor: +15 exact. The ROM computes `tm = cond ? (f64)x : 5.0`
  INLINE at the div.d (bc1tl branch-likely, cvt.d.s in the annulled slot). Writing
  it as a separate statement -- either `tm=5.0; if(..) tm=..;` OR `tm = cond?x:5.0;`
  -- makes gcc HOIST the whole ternary up to where x is first loaded (7 rows out of
  place). FIX: inline the ternary directly into the arithmetic operand:
  `... * 13.5 / (D_80107EF4 < y ? (f64)y : 5.0)`. LESSON: when the ROM has a bc1tl
  (or bc1fl) with a cvt/mov in the annulled delay slot feeding straight into an
  arithmetic op, that is an INLINE ternary in the expression, never a preceding
  statement. Splitting it into a statement hoists it and mis-schedules.

- sec05's 16 "missing" rows WERE a source bug after all — a CASCADE from a wrong
  callee in sec11. sec11 tail (line 590) called func_801754C0 but the ROM calls
  func_8017541C (0x8017541C, differ by 0xA4). That made sec11's tail BYTE-identical
  to sec05's real tail, so gcc cross-jumped them and dropped sec05's 16 inline rows.
  Fixing the callee un-merged them: sec05 16 REMOVED -> 0, sec11 fixed, +13 exact
  global. LESSON: a chunk of consecutive REMOVED rows that also appears verbatim in
  a sibling section = a spurious cross-jump; the real fix is to find what makes the
  two tails wrongly identical (usually a wrong callee/const/field in ONE of them).
- sec01 uninitialised-`ev` bug: arms must store `D_8028FBEC = 0/1/2/-1` DIRECTLY
  (no `ev` local, no trailing `D_8028FBEC = ev`). The (D_80290134 & 1) arm was
  MISSING its `D_8028FBEC = 2` store entirely. Direct-store-per-arm lets gcc keep
  the d<1.6/d<3.5 stores inline (sb early) and cross-jump the tail-position arms
  to the merge, matching the ROM. +3 global, sec01 actionable 33 -> 18.

## Reading the asm

- `lui` + `lwc1` into an ODD register, then the even one 4 bytes later = a f64
  constant; the symbol is at the LOWER address (where the odd reg loads).
  Three-instruction shape = unsuffixed double in the C; a single `lwc1` +
  `c.lt.s` = an `f` suffix.
- `%lo` displacement is SIGNED: when it is >= 0x8000 the assembler bumps `%hi`
  by 1, so `lui 0x8011` + `-0x7F3C` is 0x801080C4.
- The splat MIS-SPLIT some rodata. Found one already: `D_80107DEC` is really
  84.0 and `$f20` held 0.05 (sec14 was missing a `/ 0.05` on three lines).
  Suspect this whenever a constant looks absurd, e.g. anything reading
  `-2.35343828187659745e-185`.

## The blocker for a real ROM build

(SOLVED 2026-11-26 -- code_80165340 owns its rodata run; see LINKING.md.
What follows is the old state.)

`./w rom` COMPILES CLEAN and fails at link:

    undefined reference to `.L8016DE50'  (main_rdata2c.rodata.s)

`jtbl_80107BA8` in rodata is still the original 44-entry table of
`.word .L8016XXXX` pointing at assembly labels. Once the function is C, gcc
emits its own jump table with its own labels, so the old one must come out of
`asm/data/main_rdata2c.rodata.s` and be left to the compiler. The function needs
45 entries, not 44 — `D_80107C58` should start at 0x80107C5C (fix `glover.yaml`).

Two integration fixes already in place: `types.h` is copied to the repo root
during `./w rom` (the build's cc line is `-Iinclude -I. -Isrc/`), and our `Sub`
was renamed `Sub7530` because `code_80165340.c` declares a different struct by
that name.

## Ground rules

- No uninitialised reads, dead branches, or no-op constructs to steer the
  allocator. No declaring a scalar `extern u8 x[]` to flip aliasing. A "match"
  that breaks these is a failure.
- Every `D_8029_03xx` global is a member of `Scene D_802902D8`
  (offset = addr - 0x802902D8). Never declare one as its own extern.
- Never change `sizeof()` of Seg, Rec, Pad190, SfxSlot (negative-array asserts).
- Measure every change with `./w diag secNN` before and after. Several
  "obviously right" edits scored worse.
- Do not spawn subagents unless asked.

**ADJACENT GLOBAL = STRUCT MEMBER (real win, +9 exact).** `D_801ED3EC` was a
separate `extern f32`, but it is `D_801ED3E0.unk0C` (D_801ED3E0 is a Quat at
0x801ED3E0; +0xC = 0x801ED3EC). The ROM forms `&D_801ED3EC` ONCE (`lui;addiu`),
uses it for the store `D_801ED3E0.unk0C = unk07C`, and derives `&D_801ED3E0`
as that `-0xC` for the func_80148C3C arg. Two separate externs made us compute
two addresses; unifying to `D_801ED3E0.unk0C` let gcc share it (sec40 17->10,
sec42 88->86). SIGNATURE to hunt: a REAL row `addiu $x,$y,-N` where the ROM
derives one global address from another N bytes away, or a `lui`-pair the ROM
collapses. Verify the delta matches a struct field before merging -- do NOT
blind-merge adjacent externs without the diff showing the derivation.

## sec42 tail -- RESTRUCTURED & LANDED (2026-09-14). Was a mis-reconstruction.

DONE: the back half now matches the ROM's decoded control flow --
  - B (D_801EFCFC<2) and C (ob-loop) moved INSIDE the `(u16)(unk02-0x30) < 2`
    block, as the else-if/else of `if (D_8029013C == 1)` (they were wrongly the
    top-level else of the X check).
  - the halving loop is now the `else` of `if (X < 2)` (was a separate
    `if (X >= 2)` re-check).
  - the w==0 arm builds a SEPARATE Quat q48 and blends it via
    `func_80148C3C(&spD8, &q48)` (it was building spD8 directly, missing the
    blend). w!=0 builds spD8 via func_8015C350 and skips func_80148C3C.
  - `D_801ED3EC` unified into `D_801ED3E0.unk0C` (see adjacent-global note).
  sec42 fixable 88 -> 64. func_80148C3C(dst,src) WRITES dst=f(src).
  ALSO landed: the v-clamp `if(v<0.2){0178}elif(v<3.0){v}else{017C}` -> flip to
  `if(!(v<0.2)){ if(v<3.0)v else 017C } else {0178}` so the small arm is the
  else (gcc places it out-of-line with bc1t, matching ROM). 68->64.
  TRIED & REVERTED: caching `cc=D_802902D8.unk0DC` for the clamp stores -- the
  ROM does cache unk0DC in $v0, and it cut actionable 64->58, BUT it turned 14
  genuinely-EXACT branch rows into displacement mismatches (+14 branch-len,
  -12 exact) that will not re-align. For a byte-match goal, do NOT trade exact
  rows for a lower abstract actionable count via branch-len; exact is truth.
  ALSO: `c5 = D_801EAB24;` hoisted before the ob-loop now HELPS (75->68) --
  it regressed BEFORE the restructure but helps after, because the correct
  control flow changed the register pressure. LESSON: re-try previously-failed
  hoists after a structural fix; their outcome flips. (fy/fz unk034 hoist still
  regresses, left out.) The arm-order lever (handoff) also works on the v-clamp.
REMAINING (frame-bound, not a source bug): spD8 lands at $sp+0x48 / q48 at
  $sp+0x58; the ROM has spD8=$sp+0x58 / q48=$sp+0x48 -- a 0x10 slot offset that
  is the $fp/frame layout issue. Declaration order does NOT fix it (wire.py
  assigns slots globally by first-occurrence). Will settle when the frame
  converges. The old decode notes below are kept for reference.

## sec42 tail -- decode reference (superseded by the section above)

The back half (0x80170F80..0x801710D4) is a control-flow MIS-RECONSTRUCTION,
now fully understood. Two stack Quats, not one:
  spD8 = $sp+0x58  (the OUTPUT, fed to func_80147B10)
  q48  = $sp+0x48  (a scratch const-quat, only in the w==0 arm)
func_80148C3C(dst, src) WRITES dst = f(src) -- it does NOT read dst, so dst
need not be pre-initialised (this resolves the "uninitialised spD8" worry).

ROM control flow (verified from the disassembly):
  0x801703F0  `beqz $v0,.L8017103C` : if (u16)(unk0DC->unk02-0x30) >= 2 -> jump
              straight to the HALVING loop at 0x8017103C. Else fall into A.
  A (X<2): the dd/sv per-arm loop + D_8029013C logic; computes sp28.
  then w = sqrtf(sp28.x^2+sp28.z^2); if(unk02==0x31){...};
  w!=0 arm (0x80170FA0): func_8015C350(&spD8,&sp38) builds spD8, then
      `j 0x80171098` -- SKIPS func_80148C3C entirely.
  w==0 arm (0x80170FF4): builds q48 ($sp+0x48) from consts D_80108180/84/88,
      then `j 0x80171030` -> func_80148C3C(&spD8, &q48).
  HALVING arm (X>=2, 0x8017103C): the D_80290140[i] >>1 loop, then
      D_801ED3EC = unk07C, then func_80148C3C(&spD8, &D_801ED3E0).
  all converge at 0x80171098 -> func_80147B10(&unk09C,&spD8,0.15,&unk09C).

So the correct C shape is roughly:
    if ((u16)(unk02-0x30) < 2) {
        ... A (existing 1616 body: dd/sv, D_8029013C) computes sp28 ...
        ... B/C (D_801EFCFC / ob-loop) also feed sp28 -- see note below ...
        w = sqrtf(...);
        if (unk02==0x31) {...}
        if (w != 0) { ...; func_8015C350(&spD8,&sp38); }
        else { q48.unk00=..; ..; func_80148C3C(&spD8,&q48); }
    } else {
        for(i<2){ D_80290140[i] fields >>=1 }
        D_801ED3EC = unk07C;
        func_80148C3C(&spD8, &D_801ED3E0);
    }
    func_80147B10(&unk09C,&spD8,0.15f,&unk09C);
    if (unk04==0x33) func_8017797C();

OPEN ITEM: the current source has A/B/C as a flat if/elseif/else
(`if(X<2){A} else if(D_801EFCFC<2){B} else{C}`), but the ROM's X>=2 goes
STRAIGHT to halving with NO D_801EFCFC test. So B (D_801EFCFC<2) and C (ob-loop)
must actually be INNER branches of the X<2 block (they compute sp28 before
w=sqrt), not the else of X. Re-nest them inside `if(X<2){...}`.

BLOCKER for landing it: stack slots must come out spD8=0x58, q48=0x48. Ours
currently puts spD8 at 0x48 (0x10 low) -- tied to the frame/$fp issue. A
partial fix (just the q48 blend) measured 88->89 WORSE because the slots and
the outer nesting are still off; it is all-or-nothing. Do the full re-nest +
q48 + halving-as-else in one pass with `./w ui`, and expect the stack offsets
to only settle once the frame $fp spill is also resolved.

## Next steps

1. sec42 (128 fixable) — `./w diag sec42 -v`, then `./w gaps 6` for its clusters.
2. sec40 (77) and sec33 (66) are untouched; sec33's REAL is only 11, so it is
   mostly ADD/REM = structural, which is the tractable kind.
3. sec14 still has a +33/-23 imbalance after the `/ 0.05` fix.
4. `./w swaps` output is a standing worklist of misplaced blocks.
5. The jtbl/yaml fix is what unlocks `./w rom` actually linking.
