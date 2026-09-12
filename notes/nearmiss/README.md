# Near-miss candidates — measured inventory

Every candidate here, scored against current `main`. **Read the two score
columns before picking a target**, because they can differ by hundreds of
words and the *flat* one is the misleading one.

- **flat** is `try_match`'s whole-function score. One missing instruction
  shifts every later word, so this number measures where the first length
  error is, not how close the source is.
- **LCS** is the alignment-aware score (`SEGSCORE=1`, added after agents kept
  hand-computing it). This is the one that tells you how much work is left.

`func_801835F4` is the extreme case: flat 340/1160, LCS 1131/1160. It is 29
words from done and the flat score hides that completely. Several filenames in
this directory record an old hand-computed figure; the table below is
authoritative.

Regenerate with:

    SEGSCORE=1 [AS_OPT=-O2] bash tools/try_match.sh notes/nearmiss/<file> <func> '-O2 -G0'

**`AS_OPT=-O2` is mandatory for the SDK library files** (`env.c`, `reverb.c`,
`save.c`, `synthesizer.c`, `sprite.c`, the raw-access files). Without it the
score is only a lower bound.

| function | TU | flat | LCS | words left | length | flags |
|---|---|---|---|---|---|---|
| `func_8014E9F4` | `code_8014A5C0.c` | 59/206 | **203/206** | 3 | +1 | — |
| `func_8014ED9C` | `code_8014A5C0.c` | 347/380 | **372/380** | 8 | -1 | — |
| `func_80189E78` | `code_80188F90.c` | 104/118 | **106/118** | 12 | exact | — |
| `func_80189908` | `code_80188F90.c` | 37/84 | **71/84** | 13 | -2 | — |
| `func_8014B110` | `code_8014A5C0.c` | 84/148 | **129/148** | 19 | -1 | — |
| `func_80181DC8` | `code_80180A80.c` | 103/127 | **103/127** | 24 | exact | — |
| `func_8014C6B0` | `code_8014A5C0.c` | 512/570 | **542/570** | 28 | -3 | — |
| `func_801835F4` | `code_80182090.c` | 340/1160 | **1131/1160** | 29 | +1 | — |
| `func_8014D66C` | `code_8014A5C0.c` | 544/1085 | **1010/1085** | 75 | -2 | — |

## What is left on each, where it is known

- **`func_8014E9F4`** — 196 -> **203/206**. The list insert at the tail is an
  **inlined copy of `func_8014AB20`**, and with it the whole region
  0x8014EC5C..0x8014ED00 (four-word head load, walk, link stores, symbolic
  counter update, $s0/$s1/$s2) is byte-exact. There is only ONE declaration of
  the list -- `ListB D_8028D9C0`, `count` at +0x74 -- and the "second
  declaration" the split was derived from is `expand_inline_function` not
  taking `expand_expr`'s force-reg path. Candidate:
  `func_8014E9F4_inline_203of206.c`; mechanism: `probe_member_vs_scalar4.py`.
  The one-TU precondition is **met**: the split at 0x8014E760 has been reverted,
  and the body compiled inside the real `src/code_8014A5C0.c` -- against the TU's
  own non-static `__inline func_8014AB20` and its shared `Slot` / `Src *` /
  `ListB` declarations -- links at exactly the same **203/206**, so nothing in
  the candidate depends on being alone in a file.
  The last 3 words are the delay-slot decision at 0x8014EAE0 (22 arm spellings,
  plus the ternary `p->unk8D = (kind == 0) ? 7 : 0x15`, which compiles
  identically). **Correct the diagnosis:** the branch is a plain `bnez`
  (`0x14A00002`), not a `beql`, so annulment is not what blocks it. The ROM
  fills that slot from the *target* thread (`addiu $v0,0x15`, dead on the
  fall-through) and thereby needs no `j` over the other arm -- 5 insns. cc1
  fills it from the *own* thread instead (`sb $v0,0x8D($s1)`, the preceding
  `p->unk8D = 5`), which forces the `j` back in -- 6 insns, and that one extra
  insn is the whole residual including the shifted `beqz` offset at 0x8014EAAC.
  `fill_simple_delay_slots` runs before `fill_eager_delay_slots` and wins the
  slot. What has NOT been excluded is a source shape that denies the simple
  fill its candidate -- anything that stops `p->unk8D = 5` being the insn
  immediately above the branch in the same basic block
- **`func_8014ED9C`** — 368 -> **372/380**, same mechanism: the unlink at
  0x8014F1F0 is an inlined copy of `func_8014AAB8` and its counter update is
  now byte-exact. The inadmissible one-field `Counter` wrapper is gone.
  Candidate: `func_8014ED9C_inline_372of380.c`. One-TU precondition met and
  re-measured inside the real `src/code_8014A5C0.c`: **372/380** there too.
  **The residual is 8 words and only 4 of them are the delay slot.** Itemised:
  (a) 0x8014F324 `j func_8014F33C` with an EMPTY delay slot -- the ROM puts
  `mul.s $f0,$f22,$f0` *before* the jump and leaves the slot a nop, cc1 moves
  the mul into the slot; that is 2 words, and it drags the `beqz` at 0x8014F2D4
  and the `bc1f` at 0x8014F310 one off with it, for 4;
  (b) 0x8014F0D4/D8 and 0x8014F154/58, `$a0` where cc1 picks `$a1` -- 4 words
  of pure register allocation, NOT a delay slot at all. The ROM keeps the
  `p->unk84` value in two hard regs (`addu $a1,$a0,$zero` in the delay slot at
  0x8014F094, which we match) and reads `$a1` in the then-arm but `$a0` in the
  else-arm; cc1 coalesces both arms onto `$a1`. Hoisting the two fields into
  explicit `s32 a`/`s32 b` locals makes it much worse (355/380), so the
  candidate's direct `p->unk84` spelling stays
- **`func_80189E78`** — float-comparison operand order: conversion first makes its result live across the call, taking $f20
- **`func_80189E78`** — **a byte-exact 118/118 exists and was REJECTED** (`func_80189E78_118of118_INADMISSIBLE.c`): it needs `tbl[i].pos` spelled through a local used exactly once, amid a run of `D_802989D0[i]` accesses, purely so cse yields two distinct row addresses. The mechanism is real — the ROM materialises the base before the index, which an array reference cannot do — but no uniform spelling reaches it (both-array is 116 insns, both-pointer collapses to one address), which says the recovered *structure* is wrong, not that the original wrote the asymmetry.
- **`func_80189908`** — the clamp is a temp read once per *outer* arm plus a `f32 *u = &n->uv[i]` store. Everything but the loop induction is solved; see `README_code_80188F90.md` for the probe that makes the whole if-region byte-exact
- **`func_8014B110`** — blocker SOLVED: D_8028DA38 is ListB D_8028D9C0 + 0x78, type Gfx *. Also needs the FP pool literals (1024.0f/2.0f, not extern f32)
- **`func_80181DC8`** — NOT a combine tie: a register-COUNT difference, ROM's local-alloc commits four FP regs per channel block where ours commits two plus global-alloc's
- **`func_801835F4`** — the 29 words are now fully itemised: 18 from the four
  address-hoist sites, 6 pure branch-offset shifts that self-correct once the
  lengths are right, 3 the `bnez` delay slot at `80183894`, 2 a cross-jump
  representative. **Sites 1 and 2 (`&sp38`) are excluded by measurement** — a
  four-line micro test shows the first BLK local's address is never a pseudo
  and every later one's is, and the ROM's frame leaves no other layout. Since
  an alias cannot help those, it cannot make the function byte-exact, so the
  alias idea for sites 3/4 stays unbuilt. The delay slot is **not** caused by
  the four sites (measured) and **is** perturbed by the `for` loop in case
  `0x99` (measured); no lever found in nine variations

## Closed — do not attempt

- **`func_801CB5DC`** 108/108, byte-exact and merged. The six prologue words
  were **not** a sched tie-break, and the earlier note calling them one was
  wrong. Read `rank_for_schedule` in gcc 2.7's `sched.c`: for equal
  `INSN_PRIORITY` and equal dependence class it returns
  `INSN_LUID(y) - INSN_LUID(x)`, a *stable descending-LUID sort*, so the
  scheduler preserves generation order exactly and there is no freedom to
  exploit. All five entry moves have priority 1 (priority is the longest path
  from the block *start*, via `LOG_LINKS`, and a param copy has no in-block
  predecessor but the anti-dep on its own save), so their forward order is
  literally generation order. `assign_parms` emits argument copies in ABI
  order, which is fixed — therefore the ROM's `addu $s5,$a2,$zero` landing
  *after* `addu $s4,$s7,$zero` can only come from a copy of the third argument
  generated after the body's first statements. A cursor local
  (`s16 *out = outBuf;`) does exactly that: combine folds the `assign_parms`
  copy into it (i2dest dies in i3, `added_sets_2 == 0`), relocating the single
  surviving move to the higher LUID.

- **`func_801C984C`** 53/53, byte-exact and merged. The ROM's second copy of
  the mixer pointer is the libaudio two-view idiom: the object reaches
  `filter` both as the generic `ALFilter *` header and as the concrete
  `ALEnvMixer *`. cse canonicalises every reference along the dispatch path
  onto the ALFilter view, which coalesces with the incoming `$a0`, so the
  ALEnvMixer view keeps its own pseudo at exactly one site — the
  `e->last = param` store after the if/else merge `CODE_LABEL`, which cse's
  path from the entry block cannot reach. That pseudo takes `$v1` and its
  entry copy is what reorg drops into the first dispatch branch's delay slot.
  Verified in the `.cse2` dump: 12 references on the ALFilter pseudo, 2 on the
  ALEnvMixer one. The `source`-local variant recorded earlier fails because it
  wins `$a0` away from the parameter; two *views of the same object* do not.

- **`func_801CAF2C`** 39/39, byte-exact and merged. The non-fold of
  `ptr += 3` into the return move is **not** a second use of the pointer: it
  is `can_combine_p`'s "don't combine across a CALL_INSN" rule
  (`INSN_CUID(i2) < last_call_cuid && ! CONSTANT_P (src)`). The audio ABI's
  packet builders bind `Acmd *_a = (Acmd *)pkt;` before dereferencing, so
  `aPoleFilter(ptr++, ..., osVirtualToPhysical(lp->fstate))` sequences the
  `ptr++` *ahead* of the call that computes `w1`. combine then refuses to fold
  the add into `(set (reg $2) ptr)` and both insns survive.

- **`func_80142A10`** 412/415 (LCS 413). sched1 ranks a load by its dependency
  path to the end of the block; the three `lwc1`s are in the right registers
  and only their order differs. Not reachable from C.
- **`func_80186420`** 1027/1033 (LCS 1030), measured by a *linked* verify
  reporting one 24-byte range. Needs two memory dependencies gcc 2.7 creates
  only when both MEMs carry `MEM_IN_STRUCT_P`. A byte-exact candidate exists
  and is **rejected** — `func_80186420_1033of1033_INADMISSIBLE.c`, kept as
  documentation of the mechanism. Do not merge it.
- **`func_80143AFC`** — best candidate `func_80143AFC_693of1023.c`:
  **693/1023 flat, 958/1023 LCS**, up from 611/865. Everything outside
  segments 13/14/15 is now exact except one FP register swap, and that swap is
  **coupled to the closed deficit** rather than independent — it needs
  `Lsx >= 531` against 508, and the live range that would supply it is exactly
  the display-list region whose 14 instructions are proven unreachable from
  `cse.c`. Recovering the deficit alone takes `Lsx` to only ~522. So this
  function is at its admissible ceiling unless someone overturns the `cse.c`
  result; do not attack the swap separately.
- **`func_80144AF8_decode.c`** — historical. That function matched 261/261.

- **`func_801CD578`** (`sprite.c`, the SDK sprite library's sprite-draw entry)
  — `func_801CD578_652of813.c`: **187/813 flat, 652/813 LCS**, 812 instructions
  against 813. Measure it with the SDK assembler mode, or every number is
  meaningless:

      SEGSCORE=1 SDK=1 AS_OPT=-O2 bash tools/try_match.sh \
          notes/nearmiss/func_801CD578_652of813.c func_801CD578 '-O2 -G0'

  Everything from the prologue to 801CDABC is byte-identical except register
  *names*; the whole body decodes and the display-list command words, the
  clipping path, the bitmap loop and the assert are all reproduced. Two things
  are left, and they are coupled:

  1. **One instruction, `sw $t8,0x3C($sp)` at 801CD600.** The ROM holds the
     entry value of `dl` in *two* places — a pseudo in `$t8`, used for the
     first emitted command at 801CD674 and for the return value, and a
     spilled pseudo at `0x3C($sp)`, used only as the base of the assert's
     `(dl - start)` subtraction. One source variable cannot produce both:
     whichever home the pseudo gets, both uses read it. Adding a second
     `Gfx *` local does produce exactly the ROM's two homes and the right
     length, but costs 8 bytes of frame (0xA0 against 0x98) because the spill
     slot stops falling in the padding hole the ROM reuses — see
     `scratch`-side variant `v3` in the session log. Both spellings are in
     this file's history; the one-variable form scores higher today.
  2. **Register naming.** The ROM allocates `$t5/$t6/$t7/$t8` where this
     candidate gets `$t3/$t4/$t5/$t7`, and swaps `$s0`/`$s1` (the ROM puts the
     `Sprite *` parameter in `$s1` and `lry` in `$s0`). `.greg` shows the
     allocno lists are otherwise identical, so this is `find_free_reg` seeing
     `$t3`/`$t4` already taken in the ROM and not here — one more live value
     somewhere in the middle of the function.

  Also unresolved, worth one instruction: the loop-entry guard at 801CDBF0 is
  `slt $v0,$s4,$v0` + `beqz` in the ROM (cse canonicalised the loop index to
  `ty`'s register, which also holds 0) where cc1 here folds it to `blez`.
