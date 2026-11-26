# sec42 (0x8017035C-0x801710D4) -- report, 2026-11-26

Workspace: `/tmp/opencode/mega/hoist/`.  Nothing in the repository was edited,
built or committed.  I did not run `./w rom` / `make verify`; every number below
is from the scratch harness `w`.

## Numbers

| | `w score` exact | regs | missing | extra | branch-len | pool | total fixable |
|---|---|---|---|---|---|---|---|
| baseline (`sections.base.c`) | 7262 | 306 | 48 | 48 | 114 | 1 | 118 |
| final, sec42 changes only (`result.sec42only.patch`) | 7286 | 230 | 29 | 32 | 186 | 0 | 74 |
| final (`result.patch` = sec42 + one line in sec07) | **7296** | 229 | 29 | 28 | 177 | 0 | **69** |
| final + a measurement-only 1-word pad (not delivered) | 7423 | 229 | 29 | 29 | 50 | 0 | - |

sec42 in `w rank` / `w diag sec42`:

| | rows ROM/ours | exact | REG | BRANCH | REAL | ADD | REM | fixable |
|---|---|---|---|---|---|---|---|---|
| baseline | 862 / 861 | 716 | 68 | 49 | 8 | 19 | 20 | **47** |
| final, sec42 only | 862 / 864 | 842 | 0 | 19 | 1 | 2 | 0 | 3 |
| final | 862 / 862 | 842 | 0 | 20 | 0 | 0 | 0 | **0** |
| final + pad | 862 / 862 | **862** | 0 | 0 | 0 | 0 | 0 | 0 |

Reading the exact score: sec42 is now the ROM's length.  At baseline it was one
word short and cancelled sec44's extra word; with the sec07 line sec31 also
becomes two words shorter (its own `jal`+`nop` turn into the ROM's
`j 0x8016D434`).  The code before the tail is therefore net ONE WORD SHORT
(sec31 -2, sec44 +1), every absolute `j` after sec31 is off by 4 or 8 bytes and
the 46 `j tail` rows are branch-len again.  sec42's 20 remaining non-exact rows
are exactly that: 19 `j` whose target is 4 bytes low and the `beq` into case
17.  To show it is only alignment I put `__asm__("nop");` at the top of sec37
in a throw-away copy: sec42 came out 862/862 byte-identical and the function
7423 exact, 50 branch-len.  That pad is NOT in the delivered file.  The aligned
figure is the one to compare with 7262; 7296 is what `w score` prints today.

One variant shows how misleading the raw score is: spelling the slot word as
`extern s32 D_801EAA48[]` (`exclude.py s32arr`) scores 7382 because it makes
sec42 one word too long and so re-aligns the tail, while sec42 itself goes from
0 to 7 fixable rows.

## What changed, the ROM evidence, and the pass decision

All in `void sec42(void)` unless stated.  `exclude.py` re-measures every
alternative named below against the final file (it restores the file).

### 1. The object loop is an if / else-if chain with the subtraction in every arm (47 -> 27 fixable)

Before: four copies of `sp28 = ob->unk0B4 - player pos`, two of them behind
`goto L42_near` / `goto L42_far` labels, and `continue`s.  Now: thirteen
`VSUB42(ob)` sites (the same pointer-temporary block as before, as a macro), no
labels, no gotos.

ROM evidence: after 0x80170BC0 the ROM re-reads `D_801E7530[0].unk01`
(`lbu $a0,0($t1)`) and `ob->unk018` (0x80170BD4, 0x80170C74, 0x80170D78) and
materialises a second `6` (0x80170D8C) although `$v1`/`$a2`/`$v0` held all three
a few instructions earlier.  cse1 therefore starts a new block at 0x80170BC0.

Pass decision (cse.c `cse_end_of_basic_block`): a conditional jump is followed
only if its label has exactly one use.  With `goto L42_near` the arm
`if (unk018 == 6 && unk01 == 1)` compiles to `bne ->L; beq ->near; L:`, L has one
use, cse follows the path "around" and keeps everything.  With a body in the
arm it is `bne ->L; bne ->L; body; j end; L:`, L has two uses and the block ends.
Dump: `x.i.cse` label 14979 has 2 `label_ref`s and "Processing block from 14981"
starts there.  jump2's cross-jumping then folds the thirteen bodies into the
ROM's three (0x801709E4, 0x80170D4C, 0x80170D98) and leaves `beq ->near`.
Consequences that fell out with no further change: the constant 6 is no longer
one long-lived pseudo (was "life 162", hoisted into `$t7`; now two pseudos,
"life 2 savings 2 not desirable"), `bnel`/`li $v0,6` at 0x80170ACC, the `li 9`
delay slots at 0x80170C7C/C94, and loop.c's insn count goes 247 -> 377, which
item 3 depends on.

`else if` versus `if (...) { ...; continue; }` is not decided by the ROM: both
give the same bytes (`exclude.py elseif`).  What is decided is that each arm
contains its body.

### 2. `unk01 >= 2 && unk01 <= 3`, `unk01 >= 4 && unk01 <= 5` instead of `(u32)(unk01 - k) < 2`

ROM: `lbu $a0` then `addiu $v0,$a0,-2 / sltiu`, `addiu $v0,$a0,-4`, and for
`unk01 == 6` `sll $v0,$a0,24 / sra 24` (0x80170D84).  A zero-extending byte load
that is later sign-extended is a QImode pseudo.  fold-const's `range_test`
turns the two comparisons on the s8 into `(u8)x - 2 <= 1` in QImode; expand
loads `(reg:QI)`, adds on a paradoxical subreg, and combine drops the
zero-extend (`simplify_comparison`, the "simplifies many range checks" case).
`x.i.cse` insns 14983-14988 show exactly that.  The `(u32)` spelling gives
`lb` and no `sll/sra`: 3 fixable rows (`exclude.py u32`).
`D_801EFD00 >= 1 && D_801EFD00 <= 6` is the same bytes as the old
`(u32)(D_801EFD00 - 1) < 6`; I used the range form only for consistency.

### 3. `D_801EAA44[D_801EAB24].unk04` instead of `extern s32 D_801EAA48[]` (27 -> 17)

`SaveSlot D_801EAA44[]` (0x1C bytes, `unk04` at +4) is already declared and
used by matched code (`src/code_8011C7F0.c`, `src/code_80180A80.c`); the scalar
array was a member declared as its own extern.  I copied the typedef into the
preamble of `sections.c` in place of that extern (the one declaration change).

Pass decisions.  expand: a member of an indexed struct array goes through
`get_inner_reference` and becomes `(mem (plus (const sym+4) (reg)))` at once
(`x.i.rtl` insn 14589 in the dump of that step); an `s32` array element is
`*(&a + i*4)` and emits a separate `la` and `addu`.  loop.c: with no `la`/`addu`
insns there is nothing but the `lh` to hoist.  The arithmetic, from the final
`x.i.loop` ("Loop from 14406 to 15409: 377 real insns"):

    threshold = 2 * (1 + n_non_fixed_regs) = 122, minus 3 per register moved
    insn 14604  lh D_801EAB24   life 2 savings 2   8 moved before  4 * 98 = 392 >= 377  moved
    insn 14609  x << 3          life 2 savings 2  11 moved before  4 * 89 = 356 <  377  not desirable
    insn 15268  &unk0A ($t6)    life 5 savings 1  14 moved before  5 * 80 = 400 >= 377  moved

With the `la` present it was moved too (life 5 savings 2), which lowered the
threshold by 3 and left `&unk0A` at 5 * 77 = 385 < 391 "not desirable": that
was the missing `addiu $t6,$t1,9` and the two absolute `lb` at 0x80170CEC/CF8.
122 is inferred from two dumps (it must be in 121..123 and is even); I did not
read `n_non_fixed_regs` out of the compiler.

### 4. The slot word and shift count are written in the expression, no `mask` / `sh` locals (17 -> 15)

ROM order 0x80170AE4: `sll 3`, `lb unk03`, `subu`, `sll 2`, `lw`.  With
`mask = ...; sh = ...;` ours was `sll, subu, lb`; with the two statements
swapped `lb, sll, subu` (`exclude.py maskvar`, `shfirst`).  Written as
`(D_801EAA44[D_801EAB24].unk04 >> ((D_801E7530[0].unk03 - 1) * 5)) & 1`, expand
keeps the left operand as a MEM while it computes the shift count and loads it
only when the shift insn is emitted, so the `lw` has a later LUID than the
`lb` chain.  sched1 breaks priority ties by LUID; the trace in `x.i.sched`
(block 14601..14635) puts the `lw` at T-6, the `addiu -1` at T-7, and the
3-cycle `lb` becomes ready at T-10 where it ties with `sll 3` instead of
`subu`.  (sched2 afterwards swaps the `lw` and the `addiu`; I read that off the
output, not off a trace.)  This is also the spelling matched code uses for the same word
(`func_8011FB8C`).  The later arms repeat the expression; cse1 reduces each to
`shift + k`.

### 5. The two leading tests are two `if`s (branch targets at 0x80170A98 / 0x80170AA8)

ROM: both branch BACK to 0x801709E4, the copy with absolute loads that sits in
front of the loop.  Ours branched forward to the in-loop copy at 0x80170D4C.
Both rows were classed BRANCH, so they never counted, but they reach different
code.  loop.c (`find_and_verify_loops`) moves a block that ends in a jump out
of the loop only if, scanning back, it meets the conditional jump around it
before any label.  `if ((A && B) || C) { body; break; }` has a label at the
body; two separate `if`s do not.  `x.i.loop` shows three bodies moved in front
of the loop (new labels 17043/17044/17045: these two and the `== 0xD` arm);
jump2 merges them.  `exclude.py or` shows the `||` form.

### 6. First block of the case

* `D_80290140[i]->unk0C.y = D_802902D8.unk034.y + 20.0f;`, no `v = 20.0f`
  before the loop.  ROM 0x8017036C has `i = 0` BEFORE the 20.0 load; sched1
  orders the two by LUID, and a literal's load is created by loop.c in the
  pre-header, after `i = 0` (`exclude.py v20`: one row out of place).
* `v = 1.0f;` (was a separate `vb`) and `* 16.0f` as a literal (was `v2`).
  ROM: 1.0 in `$f20` and `mov.s $f12,$f20` at both calls; `lwc1 $f22,16.0` is
  the last load before the first `jal` (0x8017049C).  sched1 (`adjust_priority`
  / `birthing_insn_p`) raises an insn to launch priority only if its
  destination is set exactly once in the function: the cse-shared temporary
  for the literal qualifies and is taken first (dump trace of block
  13667..13706 at the earlier step: v2, set several times, stayed at priority
  1 and went to the front).  `exclude.py v2`: 4 fixable.
  The 1.0 has to be `v` itself: with its own variable or as a literal, `v`
  is no longer live across any call, stops being callee-saved, and the ROM's
  `mov.s $f20,$f0` after both `func_80148E48` calls (0x80170720, 0x801707B4)
  disappears (`exclude.py vb`, `lit1`: 3 fixable, 7 REG).
  The pool row (1.0 / 16.0 order at 0x8010813C) closes with this.

### 7. 0x801709A0-D0: `hs = &D_801F1A98[D_8029F487]; D_802901E4 = *hs; D_802901E8 = *hs; D_8029012E = -1;`

ROM: `lh / sw E4 / lh / li -1 / sh 12E / sw E8`, address in `$v0`, both values
in `$v1`.  Two requirements:

* The second read comes before the `-1` store, so `D_8029012E = -1` is the
  last statement (it was the middle one).  sched1 then ranks the second `sw`
  above the `sh` (priority 7 against 5, it waits on its load) and keeps it
  next to the `jal`.  `exclude.py hsorder`: 6 fixable.
* The second read stays below `sw D_802901E4`.  sched's `true_dependence`
  sees no conflict between an array-element read (in-struct, varying address)
  and a store to a scalar at a fixed address, and moves the read up
  (`exclude.py arr`: 4 fixable).  A plain pointer dereference conflicts.
  The pointer is its own pseudo (`$v0`), not sec33's `hp` (`$a0`); I named it
  `hs`.

An alternative gives the same bytes and I did not adopt it: declare
`unk1E4`/`unk1E8` in `Gbl` (0x80290000) and read the array element directly
(`snap/v_gblmember.c` + `snap/types.gblmember.h`).  A store to a struct member
also creates the dependence.  The ROM does not choose between the two at this
site; the member form would make sec32's `D_802901E4` scalar reads the
forbidden spelling, so it is a decision for whoever owns `types.h`.

### 8. Last loop (0x8017103C): `pq`, `svb` instead of `pp`, `sv`

ROM: pointer in `$v1`, halved value in `$v0`; the first `unk2E` loop of this
case has its pointer in `$a1` and value in `$v1`.  One pseudo has one hard
register in this compiler, so these are different variables.  8 REG rows -> 0
(`exclude.py pp`).  This is the same argument the file already uses for `sva`,
`wa` etc.; it is evidence that they are distinct, not that they had these
names or this scope.

### 9. sec07, one line, outside my section: `if (unk0DC->unk04 == 0x3E) { func_8017797C(); return; }`

This is what closes 0x801710C4, and it is a missing call, not a shape issue.
ROM 0x8016BF44 is `beq $v1,$v0,0x8016D434`: when `unk04 == 0x3E` case 7 goes
to case 17's `jal func_8017797C`, not to the tail.  Our sec07 returned without
calling.  The row was classed BRANCH.

Pass decision (jump.c `find_cross_jump`, called from jump2 for every `j` to a
shared label): two `[call; j tail]` sequences merge only if two insns match.
One is enough in two cases: the first sequence is `cond-jump L; call; j tail;
L:` (the "jump-around-jump" reduction), or a label stands directly in front of
its call.  Our sec31 and sec42 sites are neither, which is why they kept their
own `jal`; sec07 with the call is the first shape.  I read the rule in the
source but did NOT trace the order in which jump2 then performs the merges.
The outcome is measured: 0x8016BF44 exact, sec31's `sw; j 0x8016D434`
(0x8016DB2C) exact, sec42's `beq 0x8016D434` exact, and `jal func_8017797C`
appears twice in ours, at 0x8016D434 and 0x8016E844, as in the ROM (it was four
times).  No goto is needed anywhere; the notes' "gcc picks the wrong survivor"
was this missing call.  `result.sec07.patch` is the line alone, `result.sec42only.patch` is
everything else; `sections.sec42only.c` is the file without it.

## Tried and dropped

| attempt | result |
|---|---|
| range tests in the OLD goto structure | 7122 exact, sec42 52 fixable: cse still followed the path and reused the `lb` value (`andi 0xFF`); led to item 1 |
| `v` -> literal 20.0f before `v = 1.0f` existed | 7255, sec42 16: `v` lost its callee-saved register; works once item 6 is in |
| `return;` after the call in sec42's last `if` | no change in any word (jump1 removes the redundant jump); not kept |
| block-scoped `s16 *` instead of function-level `hs` | identical bytes; kept the file's convention |
| `Gbl.unk1E4/unk1E8` members (item 7) | identical bytes; not adopted, see above |
| unused locals `c5 c6 mask sh vb` removed | no change in any word; removed |

## What remains in sec42

Nothing structural and no register rows.  20 rows differ only because the code
in front of sec42 is one word short (sec31 -2, sec44 +1); they become exact
when those two sections reach the ROM's length (shown with the pad).
`Rec *r;` is still declared in sec42 and unused; I left it.

## Where the notes are wrong or incomplete

* "The four `sp28 = ...` arms are already right": their text was, their number
  and the labels were not.  The goto structure was the cause of the whole
  cluster.
* "product 1 is not moved and product 4 is": the threshold is not constant.
  It starts at 122 and loses 3 for every register moved, so the same product
  is moved early in the movable list and refused later.  In this loop the
  `lh` is hoisted for insn counts up to 392 and `x << 3` stays for counts
  above 356; we are at 377.  The ROM's count is unknown, so a later edit that
  adds or removes about 15-20 RTL insns in this loop can flip either.
* "BRANCH = displacement only, self-fixing": not always.  Four rows of that
  class in the baseline were real: 0x8016BF44 (missing call), 0x8016DB2C,
  0x80170A98, 0x80170AA8.  I added `w brt` (`ws/brtarget.py`): it lists branch
  rows whose target is different code in the alignment.  Baseline: 19 of 116;
  final: 11 of 178, none in sec42:

      8016BF0C sec07   ROM -> 8016CAA4 (inside case 20), ours -> tail
      8016E57C sec33   8016EBA0 sec35   8016EF98, 8016EFB8 sec36
      8016F1B8, 8016F368, 8016F374, 8016F544, 8016F550 sec44   80170024 sec40

  I did not investigate these.  The tool matches targets through the LCS
  alignment, so a target inside an unmatched run can be a false alarm; the
  ones that name the tail or another case are unlikely to be.
* HANDOFF "sec42's open hoist ... both are lifetime questions": the constant 6
  was a cse-block question (item 1) and the address chain an expand question
  (item 3); neither was reachable by moving statements.
* The sec42 web note at the top of `sections.c` listed `vb` as a kept split;
  item 6 shows it is `v`.  I edited that comment.

## Not verified

* No real-ROM build; the repository is untouched.
* `n_non_fixed_regs = 60` is inferred, not read from the compiler binary.
* That `VSUB42` was a macro in the original, rather than thirteen hand-written
  blocks, cannot be told from the ROM.  An inline function is excluded
  (`ws/probe_vec_access.c` fB).
* `else if` versus `continue`, the range spelling of `D_801EFD00`, and `hs`
  versus `Gbl` members are byte-equal alternatives; I picked one of each.
* The sec07 line changes sec07's behaviour.  The evidence is the ROM branch
  target and the three sites it fixes; I did not look at what case 7 is.

## Files

    ws/sections.c            final (sec42, the SaveSlot declaration, one sec07 line, one header comment)
    result.patch             diff -u sections.base.c ws/sections.c
    result.sec42only.patch   the same without the sec07 line  (sections.sec42only.c)
    result.sec07.patch       the sec07 line alone, on top of the previous
    exclude.py               re-measures 14 alternatives against the final file
    ws/brtarget.py, `w brt`  branch rows that reach different code
    dump/                    cc1 -da dumps of the final file
    snap/                    intermediate snapshots; v_gblmember.c + types.gblmember.h = the Gbl alternative
