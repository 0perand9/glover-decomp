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
| `func_801CB5DC` | `synthesizer.c` | 102/108 | **104/108** | 4 | exact | AS_OPT=-O2 |
| `func_8014E9F4` | `code_8014A5C0.c` | 97/206 | **196/206** | 10 | exact | — |
| `func_80189E78` | `code_80188F90.c` | 104/118 | **106/118** | 12 | exact | — |
| `func_8014ED9C` | `code_8014A5C0.c` | 341/380 | **368/380** | 12 | -1 | — |
| `func_8014B110` | `code_8014A5C0.c` | 84/148 | **129/148** | 19 | -1 | — |
| `func_80181DC8` | `code_80181A40.c` | 103/127 | **103/127** | 24 | exact | — |
| `func_8014C6B0` | `code_8014A5C0.c` | 512/570 | **542/570** | 28 | -3 | — |
| `func_801835F4` | `code_80181A40.c` | 340/1160 | **1131/1160** | 29 | +1 | — |
| `func_80189908` | `code_80188F90.c` | 4/84 | **48/84** | 36 | +1 | — |
| `func_8014D66C` | `code_8014A5C0.c` | 544/1085 | **1010/1085** | 75 | -2 | — |

## What is left on each, where it is known

- **`func_801CB5DC`** — the six words are a permutation of three prologue argument copies -- a sched1 tie-break, same class as func_80142A10
- **`func_8014E9F4`** — delay-slot decision at 0x8014EAE0: ROM stores unk8D=5 before the bnez and fills the slot with li $v0,21. NOT mostly the declaration -- fix the slot first
- **`func_80189E78`** — float-comparison operand order: conversion first makes its result live across the call, taking $f20
- **`func_8014B110`** — blocker SOLVED: D_8028DA38 is ListB D_8028D9C0 + 0x78, type Gfx *. Also needs the FP pool literals (1024.0f/2.0f, not extern f32)
- **`func_80181DC8`** — NOT a combine tie: a register-COUNT difference, ROM's local-alloc commits four FP regs per channel block where ours commits two plus global-alloc's
- **`func_801835F4`** — four address-hoist sites left; two closed. Site 5's last word is a bnez delay slot reorg declines because the fall-through's first insn is may_trap_p

## Closed — do not attempt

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
- **`func_80143AFC`** 611/1023 flat, **LCS 865/1023**. Its 8-instruction
  deficit is closed as a proven negative result from `cse.c`. What remains is
  register allocation; prefer the `_blockscoped` candidate, which scores one
  word lower and is the faithful shape (the gbi `gDma1p` expansion).
- **`func_80144AF8_decode.c`** — historical. That function matched 261/261.

