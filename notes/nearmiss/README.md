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
| `func_801CAF2C` | `reverb.c` | 31/39 | **37/39** | 2 | -1 | AS_OPT=-O2 |
| `func_801C984C` | `env.c` | 1/53 | **50/53** | 3 | -1 | AS_OPT=-O2 |
| `func_801CB5DC` | `synthesizer.c` | 102/108 | **104/108** | 4 | exact | AS_OPT=-O2 |
| `func_8014E9F4` | `code_8014E760.c` | 97/206 | **196/206** | 10 | exact | — |
| `func_80189E78` | `code_80188F90.c` | 104/118 | **106/118** | 12 | exact | — |
| `func_8014ED9C` | `code_8014E760.c` | 341/380 | **368/380** | 12 | -1 | — |
| `func_8014B110` | `code_8014A5C0.c` | 84/148 | **129/148** | 19 | -1 | — |
| `func_80181DC8` | `code_80181A40.c` | 103/127 | **103/127** | 24 | exact | — |
| `func_8014C6B0` | `code_8014A5C0.c` | 512/570 | **542/570** | 28 | -3 | — |
| `func_801835F4` | `code_80181A40.c` | 340/1160 | **1131/1160** | 29 | +1 | — |
| `func_80189908` | `code_80188F90.c` | 4/84 | **48/84** | 36 | +1 | — |
| `func_8014D66C` | `code_8014A5C0.c` | 544/1085 | **1010/1085** | 75 | -2 | — |

## What is left on each, where it is known

- **`func_801CAF2C`** — combine folds `ptr += 3; return ptr;` into one addiu into $v0; ROM writes back to $s0 then copies, needing >1 use of the pointer pseudo after the add
- **`func_801C984C`** — ROM keeps a second copy of the mixer pointer in $v1 for exactly one store; 4 spellings and 6 flag combinations recorded
- **`func_801CB5DC`** — the six words are a permutation of three prologue argument copies -- a sched1 tie-break, same class as func_80142A10
- **`func_8014E9F4`** — delay-slot decision at 0x8014EAE0: ROM stores unk8D=5 before the bnez and fills the slot with li $v0,21. **Now shown NOT reachable from C** (22 arm spellings; the eager fill needs the bnez to be the first insn of its basic block and nothing branches to 0x8014EAE4) — see README_split_code_8014A5C0.md
- **`func_80189E78`** — float-comparison operand order: conversion first makes its result live across the call, taking $f20
- **`func_8014B110`** — blocker SOLVED: D_8028DA38 is ListB D_8028D9C0 + 0x78, type Gfx *. Also needs the FP pool literals (1024.0f/2.0f, not extern f32)
- **`func_80181DC8`** — NOT a combine tie: a register-COUNT difference, ROM's local-alloc commits four FP regs per channel block where ours commits two plus global-alloc's
- **`func_801835F4`** — four address-hoist sites left; two closed. Site 5's last word is a bnez delay slot reorg declines because the fall-through's first insn is may_trap_p

## Closed — do not attempt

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
