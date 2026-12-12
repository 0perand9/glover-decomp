# `func_801835F4` -- CLOSED, 1160/1160 and linked

> **Landed in `src/code_80182090.c`.** Everything below this box is the
> record of three sessions at 1118..1131, kept for its measurements; its
> conclusions about what "cannot be reached from C" are WRONG and are
> corrected here. The two candidate files that went with it
> (`func_801835F4_1131of1160.c`, `func_801835F4_1125of1160_aligned.c`) are
> deleted; the function's own comment in the source has the short form.
>
> **What the four "address-hoist" sites were.** Not a declaration question
> and not a frame question: the candidate wrote each stream read as
> `memcpy(dst, *pp, n); *pp += n;` by hand. The file has a function for
> that, `func_801831FC`, defined above this one, and a function for the
> model set-up, `func_80183240`, also above (the candidate had re-invented
> it as a `static __inline setupModel`). Both are expanded in line here --
> which is what `-O3` does to every earlier function of a file without being
> asked, and what `inline` does at `-O2`. An expanded call passes `&sp38`,
> `&D_801EFCC0` and `&D_801ED400` to `memcpy` as constant sums straight into
> `$a0`, with no pseudo for cse to share, so each later use forms the address
> again: exactly the ROM. With the sixty-one reads written as calls the
> candidate went from 1131 to 1153 with nothing else changed, and the four
> locals it carried to steer the allocator (`alpha`, `n`, `m`, `hdr`, plus
> the `Fog *`) became unnecessary -- the landed body has none of them.
> `func_80183240` has no `jal` anywhere in the ROM.
>
> **What the delay slot at `80183894` and the two cross-jump targets were.**
> One thing, and a source shape after all: case `0xBB` has ONE `return 1`,
> with the sprite set-up under `if (slot.unk11 != 0 || tip->unk18 != 0x1F)`.
> Written as an early `return 1`, the two-insn block `li v0,1; j ret` is a
> return-1 tail of its own. jump2's cross-jumping walks the return-1 tails
> from the end of the function backwards, one merge per pass (a tail that
> has been jumped into has a label in front of its `li v0,1`, and
> find_cross_jump lets a labelled tail merge into the next one down the
> `jump_chain` on one matching insn). In the `-da` dump of the early-return
> build the six labels that walk makes are uids 2679..2684, and the last of
> them stands in case `0xBB`'s tail with the early return's branch
> re-pointed at it: the walk has run one tail past case `0x98`'s and taken
> the early return's block with it. So the representative is case `0xBB`'s
> tail instead of case `0x98`'s (the two far branches, `801836F0` and
> `801847A8`), and the test's branch reaches a shared label instead of
> owning its fall-through, which is where `beql` and the empty slot came
> from. With one `return 1` the tail behind `func_8014AC1C` has a label
> from the start, merges away in the first pass, and the walk stops at case
> `0x98`'s: the ROM. The third session's "it is the `for` loop in case
> `0x99`" was a perturbation of the same chain (without the loop the walk
> ends on the early return's own block: the far branch then goes to
> `801838A8`, measured), not a cause.
>
> The codegen facts numbered 1-7 below stand as measured, except 7 (the
> helper is the file's own `func_80183240`, not a new `static __inline`),
> and "the first BLK local's address never becomes a pseudo" is true but was
> not the reason for anything here.

---

# `func_801835F4` — LCS 1131/1160, four cse-merge sites and one delay slot short

> **Renamed since this was written.** The TU was split at `0x80182090`;
> this function now lives in `src/code_80182090.c` and its asm under
> `asm/nonmatchings/code_80182090/`. Paths below that still say
> `code_80181A40` are historical.

`src/code_80182090.c`, `-O2 -G0`, 1160 instructions (0x1220 bytes). The
largest remaining function in the project. **Current candidate:
`func_801835F4_1131of1160.c`** -- its `u8 alpha = 0xFF` has since been ruled
admissible (see HANDOFF.md's rulings), so it is the one to build on.
`func_801835F4_1125of1160_aligned.c` is the earlier, six-words-worse one.

Measure it with the alignment-aware score, never the flat one:

    SEGSCORE=1 bash tools/try_match.sh notes/history/nearmiss/func_801835F4_1131of1160.c \
        func_801835F4 '-O2 -G0'

which reports flat 340/1160 and **LCS 1131/1160** at 1161 instructions.

`tools/try_match.sh` reports **47/1160**, which is misleading: the positional
score collapses because the earliest of six ±1-word shifts is at instruction
46, so almost everything after it is compared against the wrong slot. Aligned
with a difflib pass, **1118 of 1160 instructions are byte-correct**. The link
check is clean.

## What it is

The opcode handler for level scenery: 17 `arg0` cases covering camera
tips (0xBB), lights (0x97/0x98), the ambient/fade vectors (1/2/3), fog
(0xA5), camera collision spheres (0xBF), background and land actors
(0x91/0x92/0xBC), actor orientation/scale (0x93/0x94), wind (0x8C), water
(0xA0) and the backdrop (0x99). 15 of the 17 cases are exactly right.

The rodata is confirmed correct against the ROM block: nine strings in
first-use order (`tip`, `Light`, `CamColSph`, `Bkg_Actor`, `Land_Actor`,
`Wind`, `Water`, `Wtr_Actor`, `Backdrop`) followed by the nine-entry float
pool `1.0, 0.2, 100.0, 1.0, 1.0, 1.0, 1.0, 25.0, 1.0` at
`D_80108DEC..D_80108E64`.

## What blocks it: six sites, all one mechanism

At each, cc1 hoists a twice-used address into a pseudo where the ROM
recomputes it. Net +2 words.

| ROM addr | what | ours | ROM |
|---|---|---|---|
| `801836AC`/`801836F4` | `&sp38` in case 0xBE | `addiu $s0,$sp,0x38` + two `addu` | two `addiu $aN,$sp,0x38` |
| `801841C8` | `&sp38` in case 0x93 | same | same |
| `80183A68`/`80183A8C` | `&D_801EFCC0` in case 1 | one pseudo shared by the memcpy and the block copy | two separate `la`s |
| `80183C98`/`80183D20` | `&D_801ED400` in case 0xA5 | memcpy pseudo reused as the `Fog *` | memcpy `la` plus a separate `la $s0` |
| `80183894`/`801838E4`/`80183860` | the `0xFF` constant and early return in 0xBB | constant rematerialised, extra `nop`, `beql` | `0xFF` held in `$s1` across the call, plain `beq` |
| `80183E90` | the `D_80297C20` increment | `addiu $v0,$a1,1` | `addiu $a1,$a1,1` |

Knock-on: sign-extended `arg0` lands in `$s0` instead of `$s2`, which
accounts for most of the residual register renames. Raw `arg0` in `$s3` and
`pp` in `$s1` already match.

The `&sp38` pair is argued to be **unreachable from C**: the first BLK local's
address is the virtual-stack-vars register itself and so never becomes a
pseudo, while every later local's address does. `sp28[8]` has to be the first
BLK local (its `lh 0x28($sp)`…`lh 0x36($sp)` reads pin it), which puts `sp38`
at frame offset 16 where a twice-used address unavoidably gets a pseudo.

## Codegen facts proved, each with its experiment

1. **`-fno-expensive-optimizations` is not this TU's flag.** It does reproduce
   the ROM's repeated `la`s in a micro test, but recompiling the whole TU with
   it changes 416 lines inside *already-matched* functions — `func_80181B4C`
   loses a `la $16,D_8025D578` that the ROM does have at `80181C40`. Flags
   stay `-O2 -G0`.
2. **Two references to the same global in one cse extended basic block are
   always merged into a pseudo.** Bare symbol, `&arr[0]`, sized array,
   `volatile` and a struct field all merge. A conditional branch does not end
   the EBB.
3. **But two references in the two arms of an `if`/`else` are not merged,
   unless a reference before the branch seeds the table.** This was the single
   biggest gain: spelling the 8-byte name read as `&D_80297C10[8]` — the
   spelling the already-matched `func_80188A5C` uses for that same address —
   rather than `D_80297C18` de-seeds the table and gives five independent
   `la`s. Aligned score 999 → 1118.
4. **The first BLK local's address never becomes a pseudo; later ones do.**
   A twice-used address at frame offset 0 is recomputed; at offset 16 it is
   merged.
5. **Frame size pins the counter idiom.** `ch->unk3C = &D_801E76B0[D_80297C20];
   D_80297C20 = D_80297C20 + 1;` costs an 8-byte phantom slot (vars 64 vs 56)
   and emits `lh`. Splitting it into `n = D_80297C20; D_80297C20 = n + 1;
   ch->unk3C = &D_801E76B0[n];` gives vars=56 *and* the ROM's `lhu` plus
   `sll`/`sra`.
6. **`a == 0 && b == 0xE` goes branchless when `b` is a simple local**
   (`simple_operand_p` lets fold turn `TRUTH_ANDIF` into `TRUTH_AND`). Nesting
   the two `if`s restores the ROM's two branches.
7. **The three model-setup sites must be a `static __inline` helper.** The
   `lwc1 $f20/$f22/$f24` loads land *before* `func_80151FD0`, which only
   happens for inlined parameters — a call clobbers address-taken locals, so
   post-call reads cannot hoist. The three separate `1.0f` pool entries
   (`D_80108E50/E5C/E64`) confirm three instantiations.

## Shared-TU changes it would need — one of them needs a decision

* `extern UnkFCF0 *D_801EFCF0;` becomes `Act *` (an actor type); `Act` needs
  `s16 unk20` at 0x20 and `u16 unk24` at 0x24 so the existing
  `D_801EFCF0->unk24` at the other use site still works.
* `Mesh` needs `u16 unk32` at 0x32 — the same field `func_80186420` needs.
* Many new externs and prototypes (two of them 10-argument), listed in the
  agent report.
* No absorbed fragments: `func_801835F4.s` covers all 0x1220 bytes and the
  internal branch targets are `alabel`s inside it, so only the one pragma
  would be deleted.
* **`extern s8 D_801E7530;` would become `extern s8 D_801E7530[];`**, with the
  two existing scalar reads in matched code rewritten to `D_801E7530[0]`.
  See the note below — this is now measured, and it is not the blocker it
  looked like.

## The `D_801E7530` declaration, measured

This came up independently in `func_80186420` and again here, so it was
tested against the whole TU rather than argued about:

**Rewriting `extern s8 D_801E7530;` to `extern s8 D_801E7530[];` and the two
matched-code reads to `D_801E7530[0]` leaves `make verify` byte-for-byte
identical** (sha1 `270be17b…`). So unlike the `func_8014BE1C` precedent in
HANDOFF.md — where the ROM contradicted itself under one declaration and that
settled it — here the ROM does **not** discriminate: both spellings keep every
currently-matched function byte-exact.

That removes the objection, and there is now positive evidence for the array
form from two directions: it is what this function needs for the
`la $a0,D_801E7531; lbu; lb; lb` sequence in case 0x99 *and* the lone
symbolic `lb %lo(D_801E7531)` in case 2, from one spelling; and it is what
`func_80186420` needs to order its `lb` after a struct store. A dense run of
individually-addressed bytes at `0x801E7530`–`0x801E7544`, with `addiu`
taking interior addresses at 7530, 7531, 7534, 7536, 753B, 753C and 7544,
independently suggests one multi-byte object.

It was **not** landed here, because on its own it changes no bytes and neither
function that wants it is byte-exact yet. It is a decision for whoever lands
one of them.

---

# Second session: 1118 -> 1125 (1131 with one contested edit)

Two of the six sites closed, plus a register-rename group that was not one of
the six. Method was the `-da` dumps and two micro tests, not spelling sweeps.
Scores below are *aligned-exact* against the ROM window; the harness's
positional score is still meaningless for this function.

## Closed

### Site 6, `80183E90` -- the `D_80297C20` increment. CLOSED.

ROM `addiu $a1,$a1,0x1` (in place, `n` dead); ours was `addiu $v0,$a1,0x1`,
which also pushed the `ch->unk3C` reload from `$v0` to `$v1`. Four words.

`.lreg` gives the answer in one line:

    Register 88 used 6 times across 23 insns; dies in 2 places; 2 bytes; GR_REGS

Register 88 is the `s16 n` local, and the candidate reused it for *both* the
`sp28[0]` value in case 0xBB and the `D_80297C20` counter in case 0xBF. That
makes it live in more than one basic block, so local-alloc treats it as a
non-local quantity (`reg_qty == -1`) and `combine_regs` is never offered the
chance to fold the increment's fresh destination (register 414, `in 2`) into
it. **Declaring a separate `s16 m` for the case-0xBF counter** makes it a
local quantity, `combine_regs` fires, and all four words fall -- *and* the
`lhu`+`sll`/`sra` load form is preserved, which the two obvious statement
reorderings both destroy (increment before the pointer store: 1079; increment
after the three zero stores: 1088, which reverts to a single `lh`).

This is the exact inverse of the `func_80144AF8` lesson in
`MATCHING_GUIDE.md` ("reusing a counter already live in an enclosing loop
closed 26 words"). Both are the same rule seen from opposite sides: **what
matters is whether the pseudo is confined to one basic block**, because that
is what decides whether local-alloc or global-alloc owns it, and only
local-alloc combines. Sharing a local across two `switch` arms is the cheapest
way to accidentally promote it.

### Bonus: `80183800`/`80183810`/`80183824` -- `$a0` vs `$a1`. CLOSED.

Three words, not in the original six. They fell out of the same edit: with the
counter split off, case 0xBB's `n` is block-local and takes `$a0` where the
shared pseudo had been forced to `$a1`. In the ROM these really are two
different registers (`$a0` in case 0xBB, `$a1` in case 0xBF), which is
independent confirmation that the original had two variables.

### Site 5, `80183860`/`801838E4` -- the `0xFF` constant. CLOSED, with a caveat.

ROM holds `0xFF` in `$s1` across `jal func_801B7BD0` *and across the merge
label* at `.L801838A8`, five uses of one register. Ours rematerialised it
(`addiu $a0,$zero,0xFF` before, `addiu $v0,$zero,0xFF` after): six words.

A micro test settles the mechanism exactly. Four shapes, one `sb` of `0xFF`
before an `if`, four after:

| shape | result |
|---|---|
| `if (c) { p->f = K; }` -- simple if, no jump inside | **one** `li 255`, shared in `$17` |
| `if (p->f == K) return 1;` -- single test, body falls through | **one** `li 255` |
| `if (A[i] == 0) { if (p->f == K) return 1; }` | **two** `li 255` |
| `if (A[i] == 0 && p->f == K) return 1;` | **two** `li 255` |

So `-fcse-skip-blocks` (on at `-O2`) *does* carry cse's table across a block
the branch skips -- but only when the skipped block is straight-line. Two
chained conditions put a conditional jump inside it, cse gives up, and the
constant is rematerialised. The ROM's code at `80183894` has exactly that
two-branch shape, so **cse cannot be what shares the `0xFF` in the ROM**: the
value has to be one pseudo from the start, which from C means a variable.

Writing `alpha = 0xFF; tip->unk2C = alpha; ... = alpha;` scores 1131 and is
byte-correct across all six words. It is committed separately as
`func_801835F4_1131of1160_shared_const_VARIANT.c` rather than as the main
candidate, because a local whose only purpose is to hold a literal is close
enough to "no-op construct to steer the register allocator" that it wants a
ruling, not a unilateral decision. **Nothing turns on that ruling today** --
the function cannot be byte-exact while the four sites below stand -- but it
should be settled before anyone tries to land it, and the *mechanism* is
proved either way.

## Still open: four sites, all one mechanism, and it is not a spelling

| ROM addr | what |
|---|---|
| `801836AC`/`801836F4` | `&sp38` in case 0xBE |
| `801841C8`/`801841E8` | `&sp38` in case 0x93 |
| `80183A68`/`80183A84` | `&D_801EFCC0` in case 1 |
| `80183C98`/`80183D20` | `&D_801ED400` in case 0xA5 |

At each, the ROM computes one address twice; cse1 merges ours into a pseudo
that then has to live across a call in `$s0`, costing the `addu` copies and
the register renames. `.rtl` shows expand already makes a fresh pseudo per
reference (registers 366 and 89 for `D_801ED400`, 114 and 131 for `&sp38`);
`.cse` shows cse1 deleting the second set and rewriting every use to the
first pseudo.

Three things were newly ruled out this session:

1. **`-fno-expensive-optimizations` is excluded for the upper half too, on its
   own evidence.** The previous session excluded it because it changes
   already-matched functions -- all of which are in the *lower* half of this
   mis-carved TU, so that argument did not actually cover `func_801835F4` and
   it was worth re-testing. Compiling the candidate with it gives
   **1004/1160 at 1204 instructions**: it does de-merge the four `la`s, but it
   also de-merges the `*pp` load/store fusion (`lw $a1,0($s1)` ...
   `addiu $a1,$a1,n` ... `sw $a1,0($s1)`) that the ROM has at ~20 sites,
   adding 44 instructions. The flag is wrong for this function on its own
   merits, not just by neighbourhood.

2. **No spelling of the same object avoids the merge.** A micro test of five
   shapes -- `&A`, a sized array, the first field `&A.x`, an extra intervening
   call, and an element-wise copy instead of a struct assignment -- merges in
   all five. `move_by_pieces` calls `copy_addr_to_reg` on both operands
   unconditionally, so a struct assignment always asks for the address in a
   register; and cse's `COST` makes a pseudo (0) strictly cheaper than a
   `SYMBOL_REF` (2 insns under `-G0`), so the substitution is always taken.

3. **A call does not break it.** cse's `invalidate_for_call` only drops *hard*
   registers, so the pseudo survives every `jal` in between. This is why the
   ROM's form -- first reference straight into `$a0`, which the call then
   clobbers -- is reachable only if no pseudo is created at the first
   reference at all.

What that leaves, stated plainly so the next person does not re-derive it:

* For **`&sp38`** the merge looks unreachable. The first BLK local's address
  is `(reg virtual-stack-vars)` itself, so each use is a plain copy that
  reload expands independently -- which is exactly why `sp28` at frame offset
  0 matches with two independent `addiu $a0,$sp,0x28` in case 0x99. `sp38`
  sits at frame offset 16, so its address is a `PLUS`, `force_operand` makes a
  pseudo, and cse merges. `sp28` has to be the local at offset 0 (its
  `lhu 0x28($sp)` ... `lh 0x36($sp)` reads pin it), and the outgoing-argument
  area is 0x28 bytes because of the two 10-argument calls, which pins
  `$sp+0x38` to frame offset 16. There is no third ordering.

* For **`&D_801EFCC0`** and **`&D_801ED400`** there *is* a hypothesis, and it
  is a declaration question rather than a codegen one: the ROM's refusal to
  merge two references in one cse basic block is only possible if the two are
  **different symbols** that the linker resolves to the same address -- the
  memcpy destinations being individual byte/vector globals, and the `Fog *`
  base and the struct-copy source being a separately-declared object at the
  same address, which would need an alias in `hardcoded_syms.txt`. Unlike the
  interior-alias case in `MATCHING_GUIDE.md` there is **no `%lo` offset
  evidence** here: both spellings assemble to the same bytes, so the only
  evidence is the cse behaviour itself. **It was deliberately not acted on.**
  Since `&sp38` cannot be fixed by an alias at all, an alias cannot make this
  function byte-exact, so there is nothing to gain by guessing and a real
  precedent to lose.

## Also still open: three words at `80183894`-`801838A0`

> **The second session's diagnosis of this site was wrong** and is corrected
> below. It said `reorg` declines the slot "because the first instruction of
> the fall-through thread is `may_trap_p`". `reorg` does no such thing: it
> *scans past* a trapping insn in a thread it owns and takes the next eligible
> one. See the micro test.

ROM, at the second `D_801EAA55` test in case `0xBB`:

    bnez  $v0, .L801838A8
     addiu $v0, $zero, 0x1F      <- slot, from the fall-through thread
    lh    $v1, 0x18($s0)
    beq   $v1, $v0, <epilogue>
     addiu $v0, $zero, 0x1       <- slot, non-annulled

Ours emits an unfilled `bnez` (so GNU `as` inserts a `nop`, which is the whole
`+1` length error), then `lh`, then `li 0x1F`, then **`beql`**. Three words.

### The micro test that corrects the diagnosis

    typedef struct S { short f; int g; } S;
    extern unsigned char G[];
    extern int h(S *);
    int t(S *p, int i) {
        h(p);
        if (G[i] == 0) { if (p->f == 0x1F) return 1; }
        h(p);  p->g = 5;  return 2;
    }

`cc1-sn0001 -O2 -G0` gives **exactly the ROM's shape** -- `bne` with `li 31`
in the slot, then the `lh`, then a plain `beq` with `li 1` in its slot. The
leading `h(p)` only exists to consume the one movable insn before the branch,
so that the backward scan of `fill_simple_delay_slots` finds nothing and the
eager fill is forced to use the fall-through thread. Without it the slot is
filled with a `move` from before the branch (still correct behaviour, wrong
control).

So the source shape here is **right**, and `fill_slots_from_thread`'s loop
condition is `(! lose || own_thread)`: once it owns the thread -- which it
always does for a fall-through with `allow_fallthrough` -- a losing insn sets
`lose` and updates `set`/`needed`, and the scan **continues**. The `lh` loses
on `may_trap_p`; the `li 0x1F` two insns later wins. That is a general result
worth keeping: *a trapping first insn does not end the search, it only costs
that one insn.*

### What actually causes it

`beql` means `must_annul` was set, and on MIPS `define_delay` supplies only
the annul-if-false slot (`branch_likely`), so `ANNUL_IFTRUE_SLOTS` is
undefined and an annulled fill can only come from a *target* thread. Both
words therefore come from one fact: at the merge label, the value in `$v0` is
not provably dead, so neither the `li 0x1F` nor the `li 1` can be taken
non-annulled.

Three experiments, each a single recompile of the 1131 candidate:

1. **It is not any of the four address-hoist sites.** De-merging all four at
   once (two private `sp38` arrays, and `D_801EFCC0`/`D_801ED400` spelled as
   second symbols) still leaves the slot unfilled and the branch `beql`. So
   this word is independent of them and will not fall out when they do.
2. **It is the `for` loop in case `0x99`.** Truncating the function after each
   case in turn: every cut through case `0x99` fills the slot, the whole
   function does not. Narrowed to lines `for (sp58 = 0; sp58 < sp28[0];
   sp58++) { bd->unk08 = bd->unk08->next; }`. Deleting just those three lines
   fills the slot.
3. **It is the loop, not the insns.** Replacing the loop with the same
   statements straight-line (`sp58 = 0; bd->unk08 = bd->unk08->next; sp58 =
   sp58 + 1;`) also fills the slot. So it is the back edge -- loop-depth
   weighting of `REG_N_REFS`, hence allocation, hence what `mark_target_live_regs`
   maps as live at the merge label -- not code size or register count.

The loop is required: our case `0x99` is byte-correct against the ROM
(`8018478C`-`801847D4`) apart from one branch target, so the ROM has the same
loop and still fills the slot. The perturbation must therefore come from
somewhere else in the function that is still wrong, and the only things still
wrong are the four sites -- but experiment 1 rules out their *direct* effect,
so if there is a path it is through allocation pressure rather than through
the sites themselves.

Nine source variations swept, all still unfilled: `alpha` as `s32`, `alpha`
initialised at its declaration, `alpha` declared first, nested `if`s instead
of `&&`, `tip->unk2C` stored before `tip->unk99 |= 1`, `sp58` as `s16`, the
loop as a `while`, plus the previous session's Yoda spelling. **No lever
found.** Reproducing the perturbation in a micro test also failed (the same
function shape plus an unrelated loop still fills the slot), so it needs the
full function's register pressure.

---

# Third session: the complete 29-word inventory, and two exclusions made final

Nothing moved: the candidate is still `func_801835F4_1131of1160.c` at
flat 340/1160, LCS 1131/1160, 1161 instructions against 1160.

An LCS-aligned word-by-word diff of the whole function accounts for all 29:

| words | where | cause |
|---|---|---|
| 12 | `801836AC`, `801836F4`, `80183A68`, `80183A8C`-`80183AA8`, `80183C98`, `80183D20`, `801841C8`, `801841E8` | the four address-hoist sites |
| 6 | `80183A94`-`80183AA8` | the struct copy's schedule and registers, a *consequence* of site 3 |
| 6 | `80183668`, `80183690`, `80183770`, `80183A5C`, `80183C78`, `801841BC` | branch **offsets** only -- they self-correct the moment the lengths are right |
| 3 | `80183894`-`801838A0` | the delay slot above |
| 2 | `801836F0`, `801847A8` | cross-jumping picked a different `return 1` tail |

The last row is new and worth recording. Two branches -- case `0xBE`'s early
return and case `0x99`'s loop-entry guard -- need a `j <epilogue>; addiu
$v0,1` block to jump to. The ROM sends both to case `1`'s tail at `80183A54`;
we send both to case `0xBB`'s at `$L76`, 71 words earlier, and case `0xBB`'s
tail is unreferenced in the ROM. Both blocks are identical two-insn tails, so
this is jump.c's cross-jump representative, chosen off the `jump_chain` list
rather than by source order. Making case `0xBB`'s tail unmergeable (returning
a different value) does move the choice but does **not** fix the delay slot,
so the two are independent.

## Sites 1 and 2 (`&sp38`) are now excluded by direct measurement

The second session argued this from the sources. It reproduces in four lines:

    void t(void) {
        short a[8];
        float b[3];
        cp(a, P, 16);  cp(b, P, 12);
        use(a[0], b, a[1]);  use(a[2], a, a[3]);
    }

`cc1-sn0001 -O2 -G0` gives, for the **first** BLK local, two independent
`addu $4,$sp,16` / `addu $5,$sp,16`; for the **second**, one `addu $16,$sp,32`
and two `move`s off it. That is exactly the ROM-versus-ours difference at both
`&sp38` sites, and the reason is `force_reg` returning its argument unchanged
when it is already a REG: the first BLK local's address *is*
`virtual_stack_vars_rtx`, every later one's is a `PLUS` that gets a pseudo,
which cse then merges.

The ROM's frame pins which is which and leaves no freedom: `args = 0x28` (two
ten-argument calls) puts the vars area at `$sp+0x28`; the `lh 0x28($sp)` …
`lh 0x36($sp)` reads make the 16-byte `s16[8]` the local at offset 0; so the
12-byte object is at offset 16 and its address is unavoidably a pseudo.
**These two sites cannot be reached from C**, and because they cannot, an
alias for sites 3/4 could not make the function byte-exact either -- which is
why that alias still must not be invented.

## Site 4 re-read: the ROM does merge, just into two groups

Worth stating precisely, because it narrows what an explanation would have to
look like. At `80183D20` the ROM materialises `&D_801ED400` into `$s0` and
then uses it **five** times (`$s0`, `$s0+1`, `$s0+2` as the three arguments to
`func_80181DC8`, then `lwl/lwr 0($s0)` for the struct copy). So cse merged that
group. What it did *not* do is merge that group with the `la $a0,D_801ED400`
of the second `func_801D211C` a few insns earlier, in the same straight-line
block. Site 3 has the same signature. So the ROM is not "not merging"; it is
merging two references that our build merges into a third. Any explanation has
to separate the memcpy destination from the later base while leaving the later
base's own uses merged -- which is what two symbols at one address would do,
and nothing else tried does.

The `lwl/lwr` pair at `80183D4C` also confirms the `Fog` object is byte-aligned
(all `u8` fields), which our candidate already reproduces.

---

# Fourth session: the exclusion re-derived from the ROM, independently

Nothing moved. Re-measured: flat 340/1160, **LCS 1131/1160**, 1161 instructions
against 1160. The candidate is still `func_801835F4_1131of1160.c`.

The only thing worth adding is that the exclusion which closes this function
was checked again **without reading the third session's arithmetic**, because
the whole verdict hangs on it and it had only ever been derived once.

**The frame, from the ROM alone.** The outgoing-argument area is `0x28`: the
ten-argument call spills its 5th..10th arguments to `0x10`, `0x14`, `0x18`,
`0x1C`, `0x20`, `0x24($sp)`, so args run `0x00`–`0x27` and the vars area starts
at `$sp+0x28`. The callee-saved area is six GPRs at `0x60`–`0x77`
(`$s0`–`$s4`, `$ra`) and six FP registers at `0x78`–`0x8F` (`$f20`–`$f25`),
total frame `0x90`. gcc 2.7's `compute_frame_size` puts the highest saved GPR
at `args + var_size + gp_reg_size - 4`, and `$ra` is at `0x74`, so
`var_size = 0x74 - 0x28 - 0x14 = 0x38` — 56 bytes, `$sp+0x28`–`$sp+0x5F`.

**That leaves exactly one layout.** The halfword reads `lh 0x28($sp)` …
`lh 0x36($sp)` put a 16-byte `s16[8]` at vars offset 0. A 12-byte BLK object
next gets vars offset 16 (`$sp+0x38`) and its size rounds to 16, so the scalar
phase starts at vars offset 32 — `$sp+0x48` — and that is precisely where the
ROM's five address-taken scalars sit (`0x48`, `0x4C`, `0x50`, `0x54`, `0x58`),
ending at `0x5C` with 4 bytes of slack. Every byte of the 56 is accounted for
and no other assignment fits. In particular the 12-byte object **cannot** be
three address-taken `f32` scalars instead: they would be allocated in the
scalar phase at `0x38`/`0x3C`/`0x40` and push the remaining scalars to `0x44`,
which the ROM does not have.

**So `&sp38` is the second BLK local, its address is a `PLUS`, and it gets a
pseudo.** The premise this rests on — that the BLK phase runs first in
declaration order — is now itself measured rather than assumed, in
`notes/history/nearmiss/probe_stack_slots.c`: a scalar declared *before* two arrays and
address-taken *first* still lands above both. Before that probe, "declare the
float object first" looked like an untried escape; it is not one, because the
`s16[8]` is pinned to vars offset 0 by its own reads and only one object can be
there.

**Verdict, stated plainly: `func_801835F4` cannot be byte-exact.** Sites 1 and 2
are unreachable from C, and because they are, an alias for sites 3 and 4 could
not make the function exact either — so inventing that alias would spend a
precedent for nothing. 1131/1160 is the ceiling and this is a permanent
near-miss unless someone falsifies the frame arithmetic above. The three
independent residuals that are *not* blocked (the 3-word delay slot at
`80183894`, the 2-word cross-jump tail, the 6 branch offsets) are worth nothing
on their own, since the branch offsets only self-correct once the lengths are
right and the lengths cannot be.
