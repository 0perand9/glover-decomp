# Near-miss candidates — measured inventory

> **Historical (2026-12-12).** Every function in this inventory has since
> landed byte-exact. What is kept here: the candidates rejected under rule 2
> (`*_INADMISSIBLE*`, `*_REJECTED_*`, `func_80184FC0_*`), the probes and
> decodes that tools/MATCHING_GUIDE.md and the per-file notes cite, and the
> diagnoses. The other candidate bodies the table names were deleted as
> superseded; they are in git history
> (`git log --all -- 'notes/nearmiss/<file>'`).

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

    SEGSCORE=1 [AS_OPT=-O2] bash tools/try_match.sh notes/history/nearmiss/<file> <func> '-O2 -G0'

**`AS_OPT=-O2` is mandatory for the SDK library files** (`env.c`, `reverb.c`,
`save.c`, `synthesizer.c`, `sprite.c`, the raw-access files). Without it the
score is only a lower bound.

| function | TU | flat | LCS | words left | length | flags |
|---|---|---|---|---|---|---|
| `func_8014B8F8` | `code_8014A5C0.c` | 166/166 | **166/166** | 0 (2 bytes linked) | exact | NOT a cc1 question: the residual is where the assembler puts a HI/LO nop relative to a label. Byte-exact linked with `notes/fixup_asm-hilo-label.patch`; see `func_8014B8F8_166of166_NEEDS_fixup_hilo_label.c` |
| `func_80160EFC` | `code_8015C350.c` | 794/1240 | **1238/1240** | 2 | -2 | NOT a cc1 question: the two words are assembler nops at `mul / j / nop / nop / mul` sites (0x80161B14, 0x80161B6C). 1240/1240 and `make verify` OK with `notes/fixup_asm-mul-behind-hoisted-j.patch` (pending); see `func_80160EFC_1240of1240_NEEDS_FIXUP_RULE.c` |
| `func_8014E9F4` | `code_8014A5C0.c` | 59/206 | **203/206** | 3 | +1 | — |
| `func_801963AC` | `code_80191120.c` | 6/65 | **62/65** | 3 | -2 | residual is ONE duplicated global load; see the file header |
| `func_801A02A0` | `code_8019A990.c` | 89/105 | **101/105** | 4 | exact | residual is ONE basic block's schedule; multiset and length correct |
| `func_80193B14` | `code_80191120.c` | 1/70 | **53/70** | 17 | -4 | residual is ONE extra pointer pseudo (an inlined parameter); see the file header |

| `func_8011E51C` | `code_8011C7F0.c` | 63/359 | **331/359** | 28 | +6 | one missing live value, see the file |
| `func_801230A8` | `code_8011C7F0.c` | 86/283 | **279/283** | 4 | -1 | source believed complete; blocked by a fixup_asm hazard-gap bug, see the file |
| `func_80184FC0` | `code_80182090.c` | 174/203 | **199/203** | 4 | +1 | ceiling proved, see below |
| `func_8014ED9C` | `code_8014A5C0.c` | 347/380 | **372/380** | 8 | -1 | — |
| `func_80189E78` | `code_80188F90.c` | 104/118 | **106/118** | 12 | exact | — |
| `func_8018A050` | `code_80188F90.c` | 593/606 | **598/606** | 13 | exact | — |
| `func_8014B110` | `code_8014A5C0.c` | 84/148 | **129/148** | 19 | -1 | — |
| `func_80181DC8` | `code_80180A80.c` | 103/127 | **103/127** | 24 | exact | — |
| `func_8014C6B0` | `code_8014A5C0.c` | 512/570 | **542/570** | 28 | -3 | — |
| `func_801835F4` | `code_80182090.c` | 340/1160 | **1131/1160** | 29 | +1 | — |
| `_Printf` | `libultra/libc/xprintf.c` | 55/348 | **338/348** | 2 | -2 | SDK: needs `SDK=1 AS_OPT=-O2`; residual PROVED to be 2 insn |
| `_Ldtob` | `libultra/libc/xldtob.c` | 266/272 | **266/272** | 6 | exact | needs `--no-pool-doubles` + `--no-construct-floats`; see below |
| `_Genld` | `libultra/libc/xldtob.c` | 324/360 | **326/360** | 36 | exact | 33 of the 36 are one register swap; see below |
| `func_8014D66C` | `code_8014A5C0.c` | 544/1085 | **1010/1085** | 75 | -2 | — |
| `func_80180B78` | `code_80180A80.c` | 852/946 | **888/946** | 94 | exact | sched1 placement of 3 struct copies |
| `spDraw` | `sp/sprite.c` | 50/813 | **654/813** | 159 | exact | register allocation only; see below |
| `spDraw` (two-homes) | `sp/sprite.c` | 406/813 | 625/813 | 188 | +2 | isolates the 0x3C slot; not the best |

| `func_80180B78` | `code_80180A80.c` | not attempted | — | 969 | — | decode note only |

**All twelve io/ candidates that were blocked on placement rather than on
their C have LANDED** and their files are gone from this directory:
`osCartRomInit`, `osLeoDiskInit`, `osDriveRomInit`, all three functions of
`io/siacs.c` and of `io/piacs.c`, `__osEPiRawStartDma`, `__osEPiRawReadIo` and
`__osEPiRawWriteIo`. What unblocked them is in the section below; the source
files carry the per-object reasoning.

## The twelve placement-blocked io/ candidates all LANDED

`osCartRomInit` 53/53, `osLeoDiskInit` 61/61, `osDriveRomInit` 47/47, all
three functions of `io/siacs.c` and of `io/piacs.c` 58/58 each,
`__osEPiRawStartDma` 115/115, `__osEPiRawReadIo` 100/100,
`__osEPiRawWriteIo` 81/81. None of them was ever a source problem; all twelve
were blocked on how the build places bytes. The candidate files are deleted
and each source file carries its own derivation. What follows is only the
mechanism, because it is reusable and two thirds of it was previously recorded
wrong.

### COMMON placement: three pieces, all in tracked build files

1. **`bss_contains_common: True` on the `main` segment in `glover.yaml`.**
   splat has this option and it emits each object's `.bss` input statement as
   `<obj>(.bss COMMON .scommon)` instead of `<obj>(.bss)`. A global tentative
   definition compiles to `.comm`, a common lives in no input section, and with
   no statement naming COMMON ld drops every common in the image into one
   ORPHAN section immediately after `.main_bss`. No tool change was needed.
   A bare `*(COMMON)` at the end of `.main_bss` is NOT equivalent — it
   produces the same single orphan run.
2. **`-G 0` on the link.** ld's own default is `-G 8` and the MIPS backend
   moves any COMMON of that size or under into a synthetic `.scommon` input
   section, which is laid out ahead of the object's COMMON block. That splits
   `io/siacs.c`'s four-byte buffer away from its 0x18 queue, and under
   `SUBALIGN(1)` the queue then sits 4 bytes past the buffer instead of 16.
3. **`--sort-common=ascending` on the link, and this one is easy to get
   wrong.** ld's default is *no sort at all*: it walks the link hash table, so
   the order of an object's commons is whatever the names hash to. Under the
   default `io/siacs.c` comes out in the ROM's order and `io/piacs.c`'s
   identically declared pair comes out reversed — 8 wrong bytes. "ascending"
   walks each object's commons by increasing alignment.

**GNU as's `.comm` alignment is `pow2 >= size`, capped at 16.** Measured
directly: 4 → 4, 0x18 → 16, 0x74 → 16, 0x1B0 → 16, 0x1000 → 16. That is the
same rule the original linker used, which is what makes the 12-byte gap
between `siacs.c`'s buffer and its queue ordinary COMMON alignment and not an
invented filler static. The `.lcomm` ladder still caps at 8, so `vimgr.c`'s
reasoning is untouched.

**`--sort-common` is NOT a claim that the original linker sorted.** It
allocated in order of appearance, and ascending-by-alignment coincides with
that only where an object's commons happen to be declared
smallest-alignment-first. `io/siacs.c` and `io/piacs.c` are such objects;
`io/leodiskinit.c` would not be, if `__osDiskHandle` is really its second
common. That is the one open question left in this group and the file's header
states it — see below.

### Two measured properties of splat's `.bss` and `.data` emission order

Neither is visible from the yaml and both decide whether a chain is
expressible at all:

* a `.bss` (or `.data`) **sibling is emitted at its `c` subsegment's TEXT
  position** in the linker script, not where the bss list puts it in the yaml;
* a standalone `bss` (or `data`) **filler is hoisted to sit immediately before
  the next sibling** in the chain, and the last filler goes last.

So a filler → object → filler chain only works when the objects' required
addresses ascend in the same order as their text does. For this group they do:
text 0x801CF7D0 < 0x801D0AB0 < 0x801D0B90 < 0x801D1320 < 0x801D1B60 against
.bss 0x802AE890 < 0x802AFB60 < 0x802AFBE0 < 0x802B0C60 < 0x802B0CE0, and
text 0x801CF7D0 < 0x801D1B60 against .data 0x801F54B0 < 0x801F55F0.

### The EPI link failure: it was a THREE-BYTE rodata deficit, nothing else

The recorded diagnosis — that `--sdk` plus a real body produces
`jump to a non-instruction-aligned address` "inside a large asm blob" — was
chasing the wrong object. `epirawdma.c` and `epirawwrite.c` link clean on the
first try with `--sdk`, `-march=mips2 -G 0 -O2` and the body in place; there
is no flag problem and no symbol collision.

The failure is `epirawread.c`'s `.rodata`, and it is the length trap already in
the handoff seen from the other side. **cc1 writes its `.align` BEFORE each
object and not after the last one**, so the pool is *seventeen* bytes —
`"EX\0"` rounded to four, then `"epirawread.c\0"` — and not the twenty the
run to the next literal suggests. Declare the subsegment as
0x8010C710..0x8010C724 and the object contributes 17 bytes where 20 were
reserved; `.text` lands three bytes low and every `jal` in the image becomes
unaligned. That was **8844 errors across ~100 unrelated files**, from
`entry.s` to `__umoddi3`. The error names the file whose jump could not be
resolved and never the object that shifted, which is exactly what makes it
look like a problem in a blob.

The fix is `io/sirawwrite.c`'s arrangement verbatim: run the subsegment to the
next 16-byte boundary and carry the twelve stale bytes at 0x8010C724 as an
unreferenced `GLOBAL_ASM` blob (`align:4 force_not_migration:True` in
`symbol_addrs.txt`), whose spimdisasm `.align 2` is the only thing that can
supply the three zero pad bytes at 0x8010C721.

**Generalise it this way:** when a `.rodata`-owning SDK object's declared run
is short of what cc1 emits by 1-3 bytes, the whole image's `.text` shifts and
the diagnostic points everywhere except at the cause. Check the object's own
pool length before believing any other explanation.

### The `--sdk` SYMBASE GPR-load rule was and remains necessary

Landed in `tools/fixup_asm.py` before this round. Built without it,
`epirawdma` links at the correct size and differs by exactly nine bytes at
0x801D0740, where the ROM uses the load's own destination register as the
address scratch and the unaided rewrite forces `$at`. All three objects
verify with it.

### The one open question: `__osDiskHandle`

`io/leodiskinit.c` declares it `extern`. The four-byte pointer at 0x802AFC54
is flush against `LeoDiskHandle + 0x74` with no alignment gap, which fits both
"this object's second common" and "the next object's first common" — and
0x802AFC58..0x802B0C60 above it is referenced from nowhere in the image, so
something with unreferenced state does sit there. `extern` is the weaker
claim: the four bytes stay in the unattributed filler and no object claims
them. It costs no bytes either way, because a tentative definition and an
extern declaration generate identical references.

This supersedes item 5 of `notes/history/IO_REST_NOTES.md`'s "Corrections" list, which
asserted 0x802AFC54 is leodiskinit.c's. Nothing proves that, and this build
cannot express it: under `--sort-common=ascending` a 0x74 handle declared
before a four-byte pointer comes out in the opposite order.

### The codegen fact the rom-init trio proved, by exclusion

**The "already initialised" guard is an EARLY RETURN, not an if-wrapped
body.** Nine spellings of the if-wrapped form were measured on
`osDriveRomInit` — plain, `register`-qualified `saveMask`, a pointer local for
the insertion, a pointer local for the whole body, the two list stores
swapped, a comma expression, the bzero target spelled as a byte offset, the
`speed` store moved — and every one came out **45 of 47 with identical
instruction content**. The early return is 47/47.

The mechanism: with the body inside an `if`, the merge block keeps the
struct's base register (`&handle + 0xC`, which cc1 builds for the word
accesses) live to the return, so `&handle` is derived from it as one
`addu $v0, $s0, -0xC` and one callee-saved register suffices. With an early
return the base dies inside the body, so the tail re-materialises the address
as a fresh `lui`/`addiu` pair and the list-insertion pointer takes a second
callee-saved register — which is the ROM's `$s0`/`$s1` pair and its extra
`sw`/`lw`. That accounts for exactly the two missing words.

### The `__inline` finding, with its justification corrected

`__osSiCreateAccessQueue` and `__osPiCreateAccessQueue` are **non-static
`__inline`**, and both halves are forced by the ROM:

* not static — `osContInit` calls the out-of-line SI body at 0x801CFA10 from
  `io/controller.c`, and `osCreatePiManager` calls the PI one at 0x801D04F4;
* not an ordinary function — `__osSiGetAccess` does not call it, it open-codes
  the flag store, the `osCreateMesgQueue` and the `osSendMesg`.

`__inline` without `static` emits both forms and they differ exactly as the
ROM has them: the standalone copy keeps the queue address in `$s0` across its
two calls, the inlined copy re-materialises it at each use.

**One correction to what was recorded here before:** `io/piacs.c`'s
created-once flag is **not** static. `osCreatePiManager` reads 0x801F55F0
directly at 0x801D04E4, so the flag is external, where `io/siacs.c`'s twin at
0x801F54B0 is private — nothing outside that object touches it. The asymmetry
is the ROM's, and it was found by a link error, not by a score.


## What is left on each, where it is known

- **`spDraw`** (`src/sp/sprite.c`, 0x801CD578) — **654/813 LCS, exact length,
  and the entire remaining gap is register allocation.** The structure is
  right: every one of the 159 differing words differs only in which register
  it names. Files: `spDraw_652of813.c` (best) and
  `spDraw_twohomes_625of813.c` (one isolated fact, see its header).

  The allocation census, ROM against the best candidate. Nine callee-saved
  registers and five caller-saved values are live across the `drawbitmap`
  call in BOTH, and thirteen of the fourteen assignments agree. The
  disagreement is two transposed pairs:

  | value | ROM | candidate |
  |---|---|---|
  | `sp` (the Sprite \*) | `$s1` | `$s0` |
  | `lry` | `$s0` | `$s1` |
  | `ty` | `$s4` | `$s5` |
  | bm+8 induction variable | `$s5` | `$s4` |
  | `tt` `tx` `uly` `i` `bm` | `$s2 $s3 $s6 $s7 $fp` | same |
  | `dtdy` | `$t2` | `$t2` |
  | `ex` `ey` `dsdx` `dl_start` | `$t5 $t6 $t7 $t8` | `$t3 $t4 $t5 $t7` |

  Plus one extra live value in the ROM, which is almost certainly the cause of
  both transpositions: a second home for the entry display-list pointer at
  `0x3C($sp)`, written once at 0x801CD600 and read once at 0x801CE1AC for the
  assert, while `$t8` holds the same pointer for the first emitted command and
  the return. `$t8` has its own caller-save slot at `0x50`, so `0x3C` is not
  its spill.

  What has been ruled out, each by measurement rather than by argument:

  1. **It is not the Sprite reference profile.** All 26 offsets and the count
     at every one of them agree, 65 references in total. Hoisting `sp->attr`
     or `sp->bmfmt` into a local moves the census AWAY from the ROM.
  2. **It is not a missing induction variable.** An earlier reading suspected
     the ROM's second pointer into the Bitmap array (`$s5` = bm+8, serving
     `bm->buf` and `bm->actualHeight`) was something the candidate lacked. It
     is not: the candidate builds the same giv, in `$s4`. Both loops carry
     exactly two pointers into the array.
  3. **It is not a duplicate local.** Spelling the second home as a second
     `Gfx *` assigned from `dl` produces the 0x801CD600 store and fixes the
     first segment's length error (flat 50 -> 406), but gcc gives it a
     call-clobbered register and a sixth caller-save slot, so the frame comes
     out 0xA0 against the ROM's 0x98 and the LCS drops to 625.
  4. **It is not the compiler.** Scored under all four other cc1 builds in
     `tools/`: `sn272/cc1-sn0006` 407/813, stock `gcc272/cc1` 569/813, and
     both come out the wrong length as well. `cc1-sn0001` at 654 is the best
     available by a wide margin, so this is not the `simplify_shift_const`
     kind of point-release gap that blocks `drvrnew.c`.

  So the open question is narrow and stated exactly: what one more live value
  does the original have, such that gcc has no register for it and leaves it
  in memory at `0x3C` for its whole range? It is not a spill of the returned
  pointer and not a duplicate of it.


- **`_Printf`** — **55/348 flat, 338/348 LCS, two instructions short, and the
  residual is PROVED rather than estimated.** File:
  `_Printf_346of348_338LCS.c` (rebuilt from the ROM this session; read its
  header, it is the full write-up). The three older `_Printf_*` files in this
  directory are **header-only — their C bodies were never written to disk**, so
  the candidates they describe were lost; the two that are superseded now say
  so at the top. `_Printf_gotoloop_FALSIFIED.c` still records a real dead end.

  Compile the current candidate, hand-insert one `andi $3,$4,0x00ff` at each of
  the two `'*'` tests (and let the `- '0'` read the raw load), run
  `fixup_asm --sdk` and assemble: the result is **348/348 FULL MATCH**. So
  everything else — every register, every delay slot — is already the ROM's.
  The patch is a diagnostic only; rewriting an opcode cc1 chose is a compiler
  difference and is inadmissible in `fixup_asm` on the guide's own test.

  What changed this session, and it corrects the previous diagnosis: the
  `&fbits` hoist out of the outer format loop (the 7th callee-saved register
  and the function-wide rename) was recorded as "not a source shape" and as a
  `move_movables` reference-count split. **It is a source shape — the pad
  loop's.** Guarding the pad loop with `if (0 < len)` removes the hoist
  entirely and puts the `lui`/`addiu` in the flags-loop preheader where the ROM
  has it. Nothing about `fbits` was touched. Two further facts were measured:
  the pad loop needs the guard *and* the `for` form (the `for` is what makes
  reorg annul the five `blezl`s and steal the loop increment, via
  `mostly_true_jump`'s loop-note prediction — a `do`/`while` loses 20 words at
  the same length), and the literal-run length must share a variable with the
  pad *chunk*, not the pad *count*, or the `$s0`/`$s1` pair comes out swapped.

  Nine spellings of the remaining `andi` were measured and all fail; the andi
  survives only when the load and the zero-extend are in different basic
  blocks, and then the raw value does not reach the block that needs it.
  `combine.c` is byte-identical between gcc 2.7.2.2 and 2.7.2.3, so this is not
  a stock point-release gap; `cc1-sn0006` is far worse (336 insn, 216 LCS) and
  `gcc272`, `gcc272kmc` and `sn64gcc` will not compile the file. Same family as
  the `simplify_shift_const` gap in `MATCHING_GUIDE.md`. Measure with

      SDK=1 AS_OPT=-O2 SEGSCORE=1 bash tools/try_match.sh \
          notes/history/nearmiss/_Printf_346of348_338LCS.c _Printf_801D21E0 '-O2 -G0'

  `_Putfld`, `_Litob` and `_Ldunscale` in the same object are byte-exact, so
  the shared `_Pfd` descriptor in `src/libultra/libc/xstdio.h` is settled and
  must not be contradicted.

- **`_Ldtob`** — **266/272, EXACT LENGTH, six words short.** File:
  `_Ldtob_266of272.c` (rebuilt from the ROM this session; its header is the
  full write-up). The older `_Ldtob_246of272.c` is **header-only — its C body
  was never written to disk** and it now says so at the top; every fact it
  recorded is confirmed by the rebuild.

  **Measure it through the assembler-pooling route, not the harness default.**
  The two double-pooling routes disagree on the LENGTH of this function, which
  corrects `MATCHING_GUIDE.md`: the guide says both routes emit the same two
  instructions and differ only in `.rdata`, but `fixup_asm`'s inline
  `.rdata/.align/.word/.text` pool makes GNU `as` emit a hazard `nop` across
  the section switch. Here `li.d $f22,1e8` follows two `mtc1 $0,$f24/$f25` and
  the inline route gains a `nop` the ROM does not have. So **xldtob.c must be
  built `--sdk --no-pool-doubles` with `--no-construct-floats`**, the way the
  gu objects are. Nothing in the TU verifies today that contradicts it
  (`_Ldunscale` is byte-exact and has no FP constants), so the choice was open
  and is now settled by measurement. Under the harness default it reads 273
  instructions, one long, same 266 LCS.

  The residual is six words: two instances of `px->prec + K + xexp`, where the
  ROM groups `(prec + K) + xexp` and cc1 groups `prec + (xexp + K)` — same
  three opcodes, and at the second site the regrouping also lets cc1 pick `lhu`
  where the ROM has `lh`. Eleven spellings were measured; every one that parses
  gives the same 266, because fold-const normalises the chain before expand
  sees it. Same class as `_Printf`'s two `andi`s.

  What took it from 244 to 266, each by exclusion: the function uses
  `default; if (cond) override;` in three places (an if/else reloads
  `px->prec`, leaves a delay slot empty and needs a `j`); the second
  `code == 'f'` test instead needs a block-scope `int prec = px->prec;` and the
  two prec temporaries are two separate block-scope locals, because the ROM
  holds them in `$a0` and `$a1`; `nsig = p - &ac[1]` and not `p - 1 - ac`,
  which fold turns into `p - (ac + 1)` and comes out one instruction short;
  and each exponent-scaling loop needs its own counter (sharing the digit
  loop's stretches a live range across `ldiv` and forces a callee-saved
  register where the ROM has `$v1`) — that one alone is worth 30 words.

- **`_Genld`** (`libultra/libc/xldtob.c`, 0x801D34F8, 360 instructions) —
  **324/360 flat, 326/360 LCS, EXACT LENGTH, first attempt.** File:
  `_Genld_324of360.c`; its header is the full write-up. This was recorded as
  "not attempted"; it is now fully decoded.

  **33 of the 36 remaining words are a single register choice.** The ROM holds
  `nsig` in `$s5` and `xexp` in `$s4`; we get them the other way round, and
  every one of those 33 words is byte-identical once the two register numbers
  are exchanged — same opcode, same other operands, same position. The other
  three are sched1 ordering in one memcpy setup at 0x801D3688. Control flow,
  statement order, member assignments and every other register are already the
  ROM's.

  The swap is not obviously a source problem: the two parameters are declared
  in the order the ABI fixes (`nsig` fourth in `$a3`, `xexp` fifth at
  `sp+0x40`), so their pseudo numbers are fixed, and `global.c`'s
  `allocno_compare` breaks a priority tie by allocno number — which gives
  `nsig` the earlier register, as we get. For the ROM's assignment `xexp` must
  have the strictly higher `floor_log2(refs) * refs / live_length`, and with an
  otherwise identical instruction stream the reference counts are identical
  too, so it turns on a live-length difference of a few insns. Four nudges were
  measured and none moves it.

  What the ROM pinned, each by exclusion — read the header for all of them, but
  three are worth naming here: **the exponent digits are a NESTED chain** that
  tests `xexp < 100` before `xexp < 1000` (two sequential `if`s cost 14 words);
  **the sign branch tests the positive case** (`if (0 <= xexp) '+' else '-'`,
  which is what makes the ROM's `bltz` go to the minus arm); and
  **`px->n1 += nsig` comes before `px->nz1 = xexp - nsig`** in the
  `nsig < xexp` arm, because the reverse lets cc1 forward the stored `px->n1`
  into the '.' write instead of reloading it the way the ROM does — worth 18
  words and one instruction of length. Also measured: the two %g range tests
  are **not** interchangeable, `-4 <= xexp` must come before
  `xexp < px->prec` or px->prec is loaded ahead of the cheap constant test and
  the function comes out eight instructions short.

- **`func_801857D4`** — **MATCHED 787/787 (linked), 2026-12-07; the text below is the superseded diagnosis, kept for the record. What closed it is in the function's comment in `src/code_80182090.c`: the two clamps are a `MIN(a, b) ((a) > (b) ? (b) : (a))` inside their expressions, and the third opcode is an `if` block with `return 0` behind it.** Formerly: 189/787 flat, 762/787 LCS, one word short.
  Rebuilt from scratch this session; the previously reported 754/787 was never
  preserved and was not recoverable from any branch, so nothing was carried
  over. Files: `func_801857D4_754of787.c` (the first complete decode) and
  `func_801857D4_769of787_LCS.c` (current best; it replaced `func_801857D4_762of787.c`). Measure with

      SEGSCORE=1 bash tools/try_match.sh notes/history/nearmiss/func_801857D4_769of787_LCS.c \
          func_801857D4 '-O2 -G0'

  It is the platform opcodes of the same script parser: `0x8D` Rope_Plat,
  `0x90` Sine_Plat, `0x8F` Orbit_Plat, tested in that order as a plain `if`
  chain — not a `switch`, because 0x8D/0x90/0x8F is not sorted and gcc 2.7
  builds a sorted balanced tree, which is exactly what the *inner*
  `switch (sp50)` on 0x58/0x59/0x5A does emit. The prototype is pinned by
  already-matching code: `func_80182090` calls `func_801857D4(op, &p)` with
  `s16 op`.

  Three things it needed, each measured:

  1. **The frame.** Vars start at `$sp+0x18` (outgoing args are 0x18 because of
     the five-argument `func_80182F64`). `assign_stack_local` rounds a BLK
     local's size up to 8 but aligns an address-taken scalar only to its own
     mode, so the ROM's second BLK at `0x40` and its first scalar at `0x50` fix
     the two arrays at *rounded* sizes 0x28 and 0x10 — `f32 sp18[9..10]` and
     `s16 sp40[5..8]`. The codegen cannot narrow it further than that range;
     `f32 sp18[10]` / `s16 sp40[8]` is the choice here, and `s16 sp40[8]`
     matches `func_801835F4`'s own `s16 sp28[8]`. With the naive `f32[7]` /
     `s16[3]` the frame comes out 0xB8 against the ROM's 0xC8 and the whole
     function misaligns.
  2. **44 bytes of the vars area are compiler slack, not locals.** Our own
     build leaves an identical 0x2C-byte gap above its last declared local, so
     the ROM's gap is not evidence of undiscovered locals. Worth writing down
     because it looks exactly like a missing declaration.
  3. **The three float stores through `plat->unk2C` are one chained
     assignment**, `a->unk38[n] = a->unk30 = a->unk5C[n] = v;`. As three
     statements the base is reloaded twice — a varying struct store kills a
     `MEM_IN_STRUCT_P` load — and the stores come out in source order; chained,
     one base serves all three and they emit right-to-left, which is the ROM's
     `0x5C`, `0x30`, `0x38` order. Eight words.

  The 25 that remain are in three places:

  - **~21 words in one 20-instruction window of case 0x8D**, around
    `plat->unk2C->unk28 = sp18[3] + sp18[6] * (t >= i ? i : t);`. The
    *structure* is already right, and it was reached by exclusion rather than
    search: the ROM loads `sp18[6]` **once before** the branch and multiplies
    in **both** arms, which no if/else and no float-typed ternary can produce.
    That shape is gcc 2.7's `fold` distributing a binary operator over a
    `COND_EXPR` and wrapping the other operand in a `SAVE_EXPR` — the same
    machinery as the `simple_operand_p` note in `MATCHING_GUIDE.md`. What is
    still wrong is sched1's order inside the block (ours hoists the
    `D_80297C22` load and its `sll` above the `D_80297C12` increment; the ROM
    puts them after) and the register fallout: `D_80297C12`'s value sits in
    `$a0` where the ROM has `$v1`, and the two pooled floats take `$f2`/`$f4`
    the other way round. Six spellings of the statement were swept and 762 is
    the ceiling for every one; both orderings of the surrounding
    five-statement group and `D_80297C12++` versus `= D_80297C12 + 1` also give
    762, so the lever is not in that group.
  - **2 words in case 0x8F's mirror index.** The ROM computes
    `(sp40[0] - i) + (sp40[2] - 1)` as `addiu -1` then `addu`; every single
    expression spelling gives `addu` then `addiu -1`, because gcc 2.7's `fold`
    hoists an integer literal out of whichever operand carries it onto the
    other one — verified on six spellings in a micro test (`(a-i)+(b-1)`,
    `a-i+b-1`, `(b-1)+(a-i)`, `b-1+a-i`, and both branch senses). Reaching the
    ROM's order needs `sp40[2] - 1` to be a *variable* at fold time, i.e. a
    separate statement in the original. **Not written that way here**, because
    a temp added for two words is exactly the construct the contract rejects
    unless the ROM forces it, and this exclusion has so far been run over
    expression spellings only, not over the neighbouring statements.
  - **2 words: `bnel` where the ROM has `bnez`**, on the outer-loop back edges
    of cases 0x90 and 0x8F (the identical edge in case 0x8D is already
    `bnez`). `reorg` takes `addiu $a0,0x180` from the loop head into the slot
    in both builds; the ROM leaves it non-annulled, so `$a0` is provably dead
    on the fall-through there and is not in ours. Untraced.

  **Integration is not free** and has not been done: the TU's `Plat` needs
  `f32 unk1C` at 0x1C and `s16 unk6C` at 0x6C, `Owner` needs `f32 unk58`, and
  `D_80290430` wants a 0x10-byte record type in place of today's
  `extern u8 D_80290430[]` (which would also rewrite `func_80182090`'s
  `&D_80290430[i * 0x10]` to `&D_80290430[i]`). The `"Plat_Plane"` literal must
  dedup against `func_80182090`'s copy at `D_80108CAC`, and `"Plat_Spin"` must
  stay the `D_801090B8` extern, or the TU's rodata grows and the ROM shifts.


- **`func_80180B78`** — **not attempted; structural decode only**, in
  `notes/history/nearmiss/func_80180B78_decode.md`. 969 instructions, and the largest
  untouched function in the game's own code. It is three stacked things: a
  next/previous selector over the `D_802904D4` circular list (four near-identical
  copies of one ~22-instruction idiom), three near-identical camera-follow
  blocks, and about a dozen independent one-line debug-key handlers on the
  `D_801FB0xx` byte flags. The note gives the top-level control flow, the
  selector's C shape including why the five-instruction `xori`/`sltiu`/`and`
  run is a plain `&&`, one camera block written out, the two non-obvious
  idioms in the key handlers (an `i*28` struct stride and a reciprocal-multiply
  divide by 3), the six callees whose prototypes are already in the tree, and a
  suggested order of attack. The three camera blocks each own their own pooled
  float, so they are three source literals.

- **`func_80180B78`** — **852/946 flat, 888/946 LCS, length exact**, in
  `notes/history/nearmiss/func_80180B78_852of946.c`. 16 of its 18 jal-delimited
  segments are byte-exact. The remaining 94 words are all one mechanism, in
  two places (segment 0's block at `0x80181024`, 565/622, and segment 9 at
  `0x801816AC`, 87/124): three 12-byte struct copies, each a single
  `movstrsi_internal` insn of priority 1, which sched1 plants in the first
  FP-queue stall it finds instead of at the head of the block where the ROM
  has them. Two exits are closed. `adjust_priority` promotes every FP
  temporary in those blocks to `LAUNCH_PRIORITY` because each is a
  single-assignment pseudo, and the ROM holds all six subtraction results live
  at once in six different FP registers — so `reg_n_sets`, the one
  source-visible lever on the promotion, cannot be moved. And a memory
  dependence cannot pin the copy either: `sched.c`'s
  `true_dependence`/`anti_dependence` fall through to `memrefs_conflict_p`,
  which needs both MEMs to share a `SYMBOL_REF`, and the spellings that do
  share one all score *worse* because making the store a struct member costs
  it the symbolic addressing the ROM has (eight combinations measured,
  `probe_func80180B78_seg9.py`). Six statement orderings of block C were also
  measured (`probe_func80180B78_blockc.py`); three of them change the
  instruction count. Same class as `func_80142A10` and `func_801857D4`.

  **Eight facts recovered along the way, each by exclusion. Reuse these.**
  - `D_801FB110`/`D_801FB111` are two `u8` flags that the outer guard reads
    together as a word (`*(u32 *)&D_801FB110 & 0xFFFF0000`). A single `u32`
    declaration cannot give the arms: `(x & 0x00FF0000)` emits
    `lui 0xFF`/`and`/`beql`, never the ROM's `lbu` at +1.
  - `if (!(p->unk14 & 0x80)) count++;` **if-converts** to the ROM's
    `andi`/`sltu`/`addu`. The value form `count += (x & 0x80) == 0` cannot:
    `do_store_flag` (gcc-2.7.2.3 `expr.c:9799`) unconditionally rewrites any
    `(x & pow2) == 0` used as a value into `((x >> n) ^ 1) & 1`. Six spellings
    measured.
  - `p->q->a = p->q->b = v` must be chained; the first store is through a
    pointer, which wipes cse's table, so two statements reload `p->q`.
  - The eye/target components at `0x8028F914` and `0x8028FA00` are bare `f32`
    scalars, not `Vec3f` members. Each is referenced twice in one extended
    basic block, and the member spelling makes cse share the offset-0 address
    pseudo with the struct copy's base, emitting `la`+`0($r)` where the ROM is
    symbolic. `func_80180A80` does not contradict it — it touches each
    component once, where the two spellings agree.
  - A three-component clamp is plain `G.x = G.x < K ? K : G.x;` on a `Vec3f`
    global. A pointer local reads better and is **three words longer**: cse
    propagates the constant address into every MEM and each access folds to
    the symbolic form, where the member spelling keeps one `la` and 0/4/8
    offsets. Five shapes measured.
  - `strlen` returns an **unsigned** type here — the loop guard is `sltu`.
  - A 16-byte round-up must be `len += 0x10 - len % 0x10;`. Any spelling of
    `len = len + 0x10 - len % 0x10` lets fold cancel the `len` against the one
    inside the expansion of `%`, giving `(len/16)*16 + 16` and no `subu` pair.
  - The `strlen` loop's counter and the byte count passed to the later write
    are **one local**. With two, the counter and loop.c's giv swap `$s0`/`$s1`
    and the count lands in `$a2`; with one it holds `$s0` across the loop's
    calls and the giv takes `$s1`, which is the ROM. Four spellings measured.

  **Two free tells worth generalising.** A 12-byte struct copy comes out
  `lw,lw,sw,sw,lw,sw` when neither address is shared with a neighbouring
  reference and `lw,lw,lw,sw,sw,sw` when cse hands it an already-live base
  register. And `move_by_pieces` (gcc-2.7.2.3 `expr.c:1425`) copies an address
  to a register **only when it is `CONSTANT_P`** — MIPS has no auto-increment
  — so `(plus (reg) (const))` is left alone. That is how you read a struct
  copy's operand spelling straight off the ROM.

- **`func_8018A050`** — **593/606 flat, 598/606 LCS, exact length.** Eleven of
  the twelve call-bounded segments are byte-exact; the 13 words left are one
  phenomenon at two sites, and it is diagnosed from the `cc1 -da` trace rather
  than guessed. Generation order already matches the ROM (`x.i.flow`: the
  `D_80269F3C` load, then the `addu` forming the Vtx element address, then the
  `D_80298928` load — destination address first, as `expand_assignment` does).
  sched1 moves the `addu` three insns later: `x.i.sched` basic block 45 prints
  `ready list at T-16: 651 (7f000001)`, and `7f000001` is `adjust_priority`'s
  `LAUNCH_PRIORITY`, so the `addu` is a birthing insn and is planted
  immediately in front of its first consumer. That costs the converted value
  `$v0` and it lands in `$v1`. The ROM's copy is not promoted, so its pseudo
  has `reg_n_sets > 1` — and the only source lever for that, holding the
  element address in a reused pointer variable, is **contradicted by the ROM**:
  the four colour bytes at `+0xC..+0xF` reload `D_80269F3C` before each `sb`,
  which only happens for an *array* reference hit by the QImode cse-table
  wipe. Forcing a pointer for just the six 16-bit fields costs 5 instructions
  and regresses segments 0, 1, 10 and 11 together (531 LCS). Do not re-try it
  that way. Everything else about the function is settled and written up in the
  candidate's header comment.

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
- **`func_8018B3D8`** (`code_8018B310.c`, one of the fourteen new `main1f`
  TUs) — **a byte-exact 9/9 exists and was REJECTED**
  (`func_8018B3D8_9of9_INADMISSIBLE_split_decl.c`): it declares the registry's
  `next` pointer at 0x802993A4 as a free-standing global while `prev` at
  0x802993A0 and the count at 0x80299478 stay members of one struct — two
  declarations of one object in one TU, the same move that sank
  `func_8014D3AC`'s and `func_80186420`'s candidates. Decisive against it:
  `func_8018B3FC` in the same TU is byte-exact at 20/20 with 0x802993A4 as the
  member. **Not a live near-miss** — the honest one declaration reaches 9/9 too
  and has landed, via the chained assignment
  `sentinel.next = sentinel.prev = &sentinel`; see `notes/MAIN1F_CARVE.md`.
  This is the second vindication of the rule after `func_8014D3AC`.
- **`func_80189908`** — MATCHED (84/84 linked). The clamp is `n->uv[i] += cond ? a : b`, one per sign; see README_code_80188F90.md.  Superseded text follows: the clamp is a temp read once per *outer* arm plus a `f32 *u = &n->uv[i]` store. Everything but the loop induction is solved; see `README_code_80188F90.md` for the probe that makes the whole if-region byte-exact
- **`func_8014B110`** — blocker SOLVED, but **the +0x78 claim is RETRACTED**:
  `D_8028DA38` is a *standalone* `Gfx *` graphics-buffer pointer, not part of the
  list object -- it is referenced by name from three other TUs. The FP-pool fix is
  confirmed: writing `1024.0f`/`2.0f` as literals rather than `extern f32` keeps
  1024.0 in `$f20` across all three calls, and everything to 0x8014B23C is then
  byte-identical. The residual is one local-alloc comparison shown to be
  *arithmetically* structural -- four SF pseudos all with `R = 2`, so priority
  reduces to `2/L`, and the ROM's assignment needs `L136 <= L145` where the spans
  differ by exactly 1. That same decision is also the missing word. 19 variants tried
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

## Session findings — `code_8014A5C0.c` (delay slots, sched1/sched2, cross-jumping)

All four numbers below were re-measured against this tree, and `make verify` is
green (`sha1 270be17b3c8da9b88a7b99c2a545b0bce16837f4`) after the work, so the
~29 byte-exact functions in this TU are unaffected.

### A codegen fact proved this session — `schedule_select`'s hazard tie-break

In gcc 2.7's `sched.c`, when several ready insns share the same `INSN_PRIORITY`,
`schedule_select` does **not** fall through to the `INSN_LUID` tie-break: it
first picks the insn with the largest
`potential_hazard (insn_unit (insn), insn, 0)`. On MIPS every `memory`-unit
insn (mips.md: `load`, `store`, `xfer`) returns a non-zero hazard and every
unit-less insn (plain arith, `li`) returns 0.

Experiment: `func_8014E9F4`'s `kind == 0 || kind == 6` arm, with the else value
hoisted into a two-set local so that a `li` sits last in the block. `x.i.sched`
prints

    ;; ready list at T-2: 128 (1) 133 (1) ... 156 (1) 159 (1), now 159 156 151 ...
    ;; insn 156 has a greater potential hazard, now 156 159 151 ...

insn 159 is the `li`, insn 156 a `sb`. The `li` is at the head of the sorted
ready list (highest LUID) and still loses, at every step, to whichever store is
still unscheduled — so it ends up emitted **first** in the block.

**Consequence, and it is a hard exclusion:** a constant load can never be the
last insn of a block that still has an unscheduled store, *unless* it is
birthing-promoted (`adjust_priority` -> `LAUNCH_PRIORITY`, which needs
`reg_n_sets[R] == 1`). Any plan that relies on "put a non-store immediately
above the branch so `fill_simple_delay_slots` cannot take the store" must
therefore also arrange for that insn's pseudo to be assigned exactly once.

### `func_8014E9F4` — 3 words, and the `fill_simple` route is now excluded

The handoff's corrected diagnosis is confirmed, and the escape it suggested is
**measured and ruled out**. Three shapes, all built and scored in this tree:

| shape | insns | flat | LCS |
|---|---|---|---|
| committed candidate (`if (kind == 0) p->unk8D = 7; else p->unk8D = 0x15;`) | 207 | 59 | 203 |
| `t = 0x15; if (kind == 0) t = 7; p->unk8D = t;` | **206** | 190 | 203 |
| `t = 0x15; if (kind == 0) p->unk8D = 7; else p->unk8D = t;` | **206** | 203 | **204** |

The two-set local (row 2) gets the length right, but sched1 pushes the `li` to
the *head* of the block by the hazard rule above, so it takes `$v1` and the
slot still gets the store. The single-set local (row 3) *is* birthing-promoted:
`x.i.sched` shows `159 (7f000001)` taken at T-2, the `li` lands immediately
above the branch, and `fill_simple_delay_slots` takes it into the slot — the
ROM's five-instruction shape exactly. What is left there is a three-word
rotation: in **sched2** the promotion is off (`birthing_insn_p` returns 0
post-reload), every priority in the block is 1 (`ADJUST_COST` zeroes the
anti/output deps that chain the `$v0` reuse), and at T-2 `sh $zero,0x82($s1)`
beats the `li` on the same hazard rule and goes into the slot instead:

    ;; ready list at T-2: 151 (1) 159 (1), now 159 151
    ;; insn 151 has a greater potential hazard, now 151 159

Neither shape is admissible recovered source — row 3 in particular has the else
arm storing a local while the then arm stores a literal — so the committed
candidate stands.

**What this leaves.** Because sched2 puts `sb $v0,0x8D($s1)` last in the block
for *every* spelling of that arm, the ROM's slot can only have been filled by
`fill_eager_delay_slots` from the target thread, which requires
`fill_simple_delay_slots`' backward scan to have rejected that store. Read
against `reorg.c` there is no resource reason for it to: for a `bnez`,
`mark_set_resources (insn, &set, 0, 0)` leaves `set` empty (the pattern's only
dest is `(pc)`) and `mark_referenced_resources (insn, &needed, 0)` gives
`needed = {$a1}` with `needed.memory == 0`, while the store sets only memory;
and `eligible_for_delay` passes because mips.md's `dslot` attribute is `yes`
only for `branch,jump,call,load,xfer,hilo,fcmp` — `store` is not in that list.
The ROM takes exactly this kind of store elsewhere in the same function
(0x8014EBF4's `bne` slot holds the preceding `sw $v1,0x8($s1)`), so the
mechanism is live there. **Do not spend another session on arm spellings**; the
open question is what makes those two sites differ, not another way to write
the `if`.

### `func_8014ED9C` — 8 words; the delay-slot half is the same open question

Itemisation confirmed (4 register + 4 delay slot). New facts:

- The empty slot is `j func_8014F33C` at 0x8014F324. Verified from cc1's own
  `.s` that cc1 emits the fill itself, inside `.set noreorder`/`.set nomacro`,
  so `fixup_asm.py` and `as -O1` are **not** involved — this is `reorg`, not the
  assembler. mips.md's `define_delay` for `type = "jump"` is
  `(and (eq_attr "dslot" "no") (eq_attr "length" "1"))`, and the preceding
  `mul.s $f0,$f22,$f0` is `fmul` / length 1, so it is eligible; an
  unconditional jump's pattern `(set (pc) (label_ref ...))` leaves both `set`
  and `needed` empty. Same class as `func_8014E9F4` above.
- The ROM's **other two** unfilled slots in that region are explained, and we
  already reproduce them — which is what makes the third one anomalous. `beqz`
  at 0x8014F2D4 is blocked because the preceding `andi` sets `$v0`, which the
  branch reads, and the `lbu` before it puts `memory` into `needed`, killing
  every store further back. `bc1f` at 0x8014F310 is blocked because `c.lt.s`
  (`fcmp`) and `mtc1` (`xfer`) both carry `dslot = yes`, and the insn before
  them is the `jal`'s filled SEQUENCE, which `stop_search_p` stops on.

### `func_8014C6B0` — 28 words, three independent items (first real diagnosis)

1. **−3 instructions: a cross-jump the ROM did not make.** The two `dtdy` arms
   of the `t` computation (0x8014CEEC and 0x8014CF20) end with an identical
   `and $v0,$v0,$v1` / `subu $v0,$t0,$v0` / `andi $v0,$v0,0xFFFF` tail. cc1's
   post-reload `jump_optimize (insns, 1, 1, 0)` (toplev.c, after sched2 and
   before `dbr_schedule`) merges them and invents a label; the ROM keeps both
   copies. `find_cross_jump` is reached through the `jump_chain` path — both
   arms are simplejumps to the same label, `minimum = 2`, three insns match —
   so on the face of it our version *must* merge.
   **The decisive evidence that this is site-specific and not a general fact:**
   the sibling `s` computation 100 bytes earlier (0x8014CE84..0x8014CEC4) has
   the identical shape — same `MAX`/`MIN` idioms, same three-insn tail — and the
   ROM **is** cross-jumped there (`j func_8014CEB8`, into a compiler-made
   label), and we reproduce that byte-for-byte. So the difference is in the `t`
   arms, not in the pass. The only structural difference between the two sites
   is that the `t` arms each additionally carry the
   `trunc.w.s`/`mfc1`/`sll`/`sra` of `(s16) y`, because `y` is a float and the
   conversion is not live in the common predecessor, whereas `(s16) x` and
   `(s16) dsdx` already are.
   **Where item 1 stands after reading `jump.c` (re-measured 512/570 flat,
   542/570 LCS, 567 insns against 570).** `jump_optimize`'s cross-jumping tries
   a simplejump two ways (`jump.c:1969`): **path 1** is
   `find_cross_jump (insn, JUMP_LABEL (insn), 1, …)`, which walks backward from
   the *label*; **path 2**, tried only if path 1 found nothing, iterates
   `jump_chain[INSN_UID (JUMP_LABEL (insn))]` and calls
   `find_cross_jump (insn, target, 2, …)`.
   - **Path 1 is already excluded at the `t` site, and this is the difference
     from the `s` site.** Walking back from the merge label `0x8014CF58` lands
     on the *third* arm's single insn `andi $v0,$t0,0xFFFF` (the
     `else t = ult & 0xFFFF;` case, `0x8014CF54`), which differs from arm 1's
     `andi $v0,$v0,0xFFFF` in one register, so the very first comparison fails.
   - **So the whole question is path 2**, which on the face of it must fire:
     `jump_chain` is built in a full prepass over every insn
     (`jump.c:209`) so arm 2's `j 0x8014CF58` is already on the chain, the two
     tails `and $v0,$v0,$v1` / `subu $v0,$t0,$v0` / `andi $v0,$v0,0xFFFF` are
     register-identical in the ROM, and three matches against `minimum = 2`
     leaves `minimum < 0`. jump2 runs after reload (`toplev.c:3142`, between
     sched2 and `dbr_schedule`) so the registers are final and nothing renames
     afterwards.
   - **Path 2's one escape hatch was checked and does NOT apply here.**
     `INSN_UID (JUMP_LABEL (insn)) < max_uid` (`jump.c:1985`) does disable path
     2 for any label created *during* the pass, and `max_uid` is indeed
     computed once at `jump.c:174` ahead of the `while (changed)` loop — so a
     `get_label_before` label minted by an earlier `do_cross_jump` is
     permanently invisible to path 2. But `0x8014CF58` is an ordinary
     expand-time if/else merge label, so its UID is below `max_uid` and path 2
     is live for it.
   - **Therefore item 1 is not a source-shape question, and the obvious
     rewrite is excluded by the ROM's own length.** To stop path 2 the two arms
     must share fewer than two insns (`minimum = 2` fires at `minimum <= 0`,
     i.e. at two matches). Hoisting `t = (ult - v) & 0xFFFF;` out of the inner
     `if`/`else` does exactly that — `MAX(x,0)` ends `nor/sra31/and` and
     `MIN(x,0)` ends `slti/negu/and`, leaving only the `and` in common — but it
     also removes one `subu` and one `andi` from the ROM, which duplicates both
     in both arms. So the ROM's source is the spelling already in the
     candidate, the three-insn tail really is register-identical at jump2 time
     (which runs after reload, so nothing renames afterwards), and cc1's merge
     is forced. Same intractable class as `func_801857D4` — do not sweep
     statement shapes for it.

2. **FP register swap at 0x8014CD34..0x8014CDF4 (8 words), a `.lreg` lookup.**
   The pooled `4096.0f` shared by the `lrx` and `lry` statements is pseudo 560,
   `used 3 times across 20 insns in block 18`, priority
   `floor_log2(3) * 3 * 1 / 20 = 0.15` — the **lowest** of the nine FP
   quantities in that block, so it is assigned last and takes `$f6` (38). The
   ROM gives it `$f2` (34), which requires it to outrank pseudo 572
   (`2 refs / 5 insns` -> `1 * 2 * 1 / 5 = 0.40`). There are exactly two ways to
   get there: either `L(560) <= 7`, i.e. the `lrx` and `lry` statements sit
   closer together in the original than in this candidate, or the literal has a
   **fourth** reference somewhere in the function
   (`floor_log2(4) * 4 * 1 / 20 = 0.40`, a tie — and `qty_compare` has no
   tie-break, so the earlier-born quantity 560 wins).
3. **Prologue / global register assignment (5 words).** The function is a leaf
   (no `jal`; the whole body is a single `try_match` segment). The ROM puts
   parameter 0 in `$t9` (call-clobbered), the stack argument from `0x20($sp)`
   in `$s1`, and the constant `-0x10` in `$s0`; we put parameter 0 in `$s0`,
   the stack argument in `$t9`, and `-0x10` in `$s1` — and the two `sw $s0` /
   `sw $s1` saves come out in the opposite order. Since nothing is live across
   a call, this is pure `global.c` `allocno_compare` ordering and should be a
   `.greg` read.

### `func_8014D66C` — 75 words (first real diagnosis)

1010/1085 LCS, 1083 built against 1085. The segment table localises all of it:
segments 0-5, 11, 12, 16 and 18 are byte-exact; the work is in segments 6-10
(0x8014DDD8-0x8014E01C), 13/14 (0x8014E0F0-0x8014E43C), 15 and 17. The length
errors are −2 in segment 7 (0x8014DE28), +2 in segment 9 and −2 in segment 10,
netting −2 overall.

Concrete finding in segments 6-10 — the log/assert region that calls
`func_801D2150` once and `func_801D20F8` twice:

- The ROM materialises the **address** of the symbol once into `$s1`
  (`lui` + `addiu`) and reads `lw $a0,0x0($s1)` at all three call sites, while
  separately re-loading the symbol's **value** with the bare-scalar form
  (`lui $s0` / `lw $s0,%lo`) at each of the two `func_801D20F8` sites. We emit
  the same two addressing forms, so the "two declarations at one address"
  question is already answered correctly in the candidate — what differs is
  *when* and *where*.
- The ROM loads that value **before** the call and keeps it in the
  callee-saved `$s0` across it (`lui $s0` / `lw $s0` at 0x8014DE2C/30, then
  `jal` at 0x8014DE34, then `addu $s0,$s0,$v0`). We load it **after** the call,
  into `$v1`. This is the guide's "statement order decides address-CSE": the
  ROM's source reads the base into a local before the call, ours computes it
  inside the subscript of the assignment. Rewriting those two statements as
  `base = SYM; n = func_801D20F8(...); base[n + 8] = K;` is the first thing to
  try.
- The ROM also hoists the format-string address (`lui $a1` / `addiu $a1`, at
  0x8014DDF8/DDFC) to the very top of the region, ahead of the argument loads;
  we emit it after them. And it uses `$s1` for the address and `$s0` for the
  value where we use `$s0` and `$v1`.


- **`func_80184FC0`** — **174/203 flat, 199/203 LCS, 204 built against 203**,
  in `notes/history/nearmiss/func_80184FC0_199of203.c`. This was previously carried as
  UNSCORED (`func_80184FC0_from_abandoned_branch.c`, written against the old
  `code_80181A40.c` carve and never re-measured) and the only byte-exact
  version was the rejected one that branched on an uninitialised local. The
  salvaged body is sound: with the barrier removed, the two-argument prototype
  the TU already declares, `g->unk20->unk0E` corrected to **u16** (the ROM
  reads it with `lhu`) and `g->unk0D` to **s8** (stored from a `lbu` value,
  read back with `lb`), everything except one instruction is byte-identical.

  **The whole 4-word residual is one instruction and it is closed.** In case
  0x87 the ROM computes `&sp18` twice — `addiu $a0,$sp,0x18` for the memcpy and
  `addiu $a1,$sp,0x18` in `func_8018DD54`'s delay slot — where we share one
  computation through `$s0` (`addiu $s0` + two `addu` copies). The extra word
  also shifts the branch offsets at `0x80185210` and `0x80185234`, which is the
  other 2.

  The mechanism is `expand_expr`'s ADDR_EXPR case (gcc-2.7.2.3 `expr.c:6336`),
  `force_operand (XEXP (op0, 0), NULL_RTX)`: **a local at frame-vars offset 0
  has a bare REG address and never becomes a pseudo, so cse cannot share it and
  every use instantiates its own `addiu`; any later local's address is
  `(plus (reg 69) off)`, gets a pseudo, and cse merges the second reference
  intra-block unconditionally.** Both halves measured in one file,
  `notes/history/nearmiss/probe_addr_pseudo.c` — `pA` reproduces our three
  instructions, `pB` reproduces the ROM's two exactly. **This generalises: a
  repeated stack-buffer address in the ROM is a statement about which local is
  first, not about statement order.**

  So the ROM's shape needs the `Vec3f` at frame-vars offset 0, and the ROM's
  own frame forbids it. Vars start at `0x10` (no call exceeds four argument
  words, so outgoing args are the o32 minimum) and the saves at
  `0x40/0x44/0x48` close them at `0x40`; the addresses the ROM touches pin four
  BLK objects at `0x10` (4-byte record), `0x18` (the Vec3f), `0x28` (sprintf
  buffer) and `0x38` (three s16), and the BLK phase is declaration order, so
  the Vec3f is necessarily **second**. Closed escapes: the 12 bytes are a
  BLKmode struct not three `f32` scalars (the copy into the Garib is
  `lw/lw/lw/sw/sw/sw`, i.e. `movstrsi`; scalars would be `lwc1`/`swc1`); the
  record at `0x10` cannot be an address-taken scalar because the scalar phase
  runs after the entire BLK phase; the guard must be the single
  `sp38[0] != 7 && sp38[0] != 9` (the `xori/sltu/.../and` is fold collapsing
  TRUTH_ANDIF, and the `beqz`-to-epilogue sense rules out the `||`/`else`
  forms — the early-return spelling builds 206 insns / 195/203); and
  `-fcse-skip-blocks` cannot be the difference because `cse_main`
  (`cse.c:8354`) reprocesses the same block with the branch NOT_TAKEN
  afterwards, which is independently confirmed by the ROM reusing the guard's
  `sp38[0]` load as the call's first argument in `$a0`.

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
- **`func_80143AFC`** — **LANDED, 1023/1023** by a linked `make verify`
  (`src/code_801425D0.c`). The four `func_80143AFC_*.c` files here are
  historical; `func_80143AFC_693of1023.c` is the body that landed, bar the
  change below. It was recorded here as closed ("14 instructions proven
  unreachable from `cse.c`"). The `cse.c` reading was right and the conclusion
  was wrong, because the premise about the SOURCE was wrong:

  * What `cse.c` says, and it holds: a cached `D_80202240` survives every
    store in the matrix-load block, and only a `CODE_LABEL` ends a cse block
    in both passes. The old note then looked for that label in the ROM's
    instruction stream between 0x80144614 and 0x80144660, found none, and
    stopped.
  * The label is not in the ROM because **jump2 deleted it**. The matrix load
    (`g = D_80202240++; w0 = 0x01040040; w1 = &mtx[D_801EC86C++]`) and the
    `D_801EC870++` behind it are written at the end of BOTH arms of the
    `if (D_801EC87C == 1 || D_8026A144 == 0) { ... } else { ... }` in front of
    them. So through cse1, loop, cse2, flow and both scheduling passes there
    are two copies, each ending at the join label of the if/else, and the
    `m->unk18` test and everything behind it start a new cse block with an
    empty table. After reload, cross-jumping finds the two tails identical,
    keeps one and moves the label up to its head (0x801445F8); the old join
    label loses its last use and goes.
  * Dump evidence, counting `(mem:SI (symbol_ref "D_80202240"))` loads in
    this function: written once, `.rtl` 8 and `.cse` 3 (five deleted, 14
    words); written in both arms, 9 in every dump from `.rtl` to `.sched2`
    and 8 in `.jump2` -- the ROM's eight.
  * The FP register swap went with it, as the old note predicted it would:
    `.lreg` now has sx at 7 refs / 532 insns against the 531 the formula
    asked for, and `.greg` gives `80 in 56` (pz, $f24), `81 in 58` (sx, $f26).
  * The tails have to be identical to the end of the block. Measured, each
    against 1023: `D_801EC870++` once after the join 993; `D_801EC86C++` as
    its own statement in both arms 993 (it is inside the `w1` expression, as
    in the byte-exact `func_801A6FD0`); only the Gfx block in both arms and
    both counters after the join 695 flat, two instructions long. `-O3`
    gives the same 1023 as `-O2`.
  * Two smaller things came out once the length was right: the geometry-mode
    arms are `if ((flags & 8) == 0) clear else set` (the ROM's `bnez` with
    the 0xB700 arm falling through), and the `m->unk18` display-list command
    is the ordinary `g = D_80202240++` form -- the interleaved spelling in the
    693 file was fitted to a block that was not yet the right block.

  **The lesson, which is general:** when a load "should have been CSE'd" and
  no store or label in the ROM explains why it was not, look at what
  PRECEDES the block for an if/else whose arms could both have ended in the
  same statements. Cross-jumping runs after both cse passes and both
  scheduling passes and leaves one copy and no label. Nothing in the ROM's
  instruction stream distinguishes the merged copy from a single one (reorg
  treats both alike), so the place to see it is the dumps: one more load in
  `.sched2` than in `.jump2`.
- **`func_80144AF8_decode.c`** — historical. That function matched 261/261.

- **`func_801CD578`** (`sprite.c`, the SDK sprite library's sprite-draw entry)
  — `func_801CD578_652of813.c`: **187/813 flat, 652/813 LCS**, 812 instructions
  against 813. Measure it with the SDK assembler mode, or every number is
  meaningless:

      SEGSCORE=1 SDK=1 AS_OPT=-O2 bash tools/try_match.sh \
          notes/history/nearmiss/func_801CD578_652of813.c func_801CD578 '-O2 -G0'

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

### Adjudication on `func_80180B78`'s type claims (added when merging)

Two of the reported "types other TUs should adopt" were checked before being
propagated, and one does not survive.

**`func_80177A14(u8)` — CONFIRMED, and on stronger evidence than the report
had.** It was inferred from argument registers; the other call sites prove it.
Two of them put `andi $a0, $a0, 0xff` in the jal's DELAY SLOT (0x80124BA8 and
0x80125448), which is the truncation cc1 emits when a wider expression is
passed to a `u8` parameter. Another loads the argument with `lbu`
(0x8011DEB4), and three pass small immediates (`li $a0,70/43/59`). Nineteen
call sites, none contradicting.

**`func_801B760C` — POINTER confirmed, element type NOT confirmed.** Two sites
pass `move $a0, $s0` and one passes `addiu $a0, $s0, -164`, i.e. address
arithmetic off a base, so the parameter is a pointer and not a scalar. Nothing
in the eight call sites fixes the pointed-to type; `Vec3f *` is consistent with
the surrounding `swc1` traffic but is not proved. Use it, and do not cite it
as evidence for anything else.

**`D_8028F914`/`918`/`91C` and `D_8028FA00`/`04`/`08` — the claim that the ROM
proves bare `f32` scalars rather than `Vec3f` is WITHDRAWN.** `%lo(D_8028FA04)`
and `%lo(D_8028FA00 + 4)` assemble to the same bytes, so the two spellings are
byte-identical by construction and no disassembly can separate them. The
separate `lui %hi` per access is suggestive but not probative: cse is free to
share a `%hi` across struct members and equally free not to.
`src/code_80180A80.c` already spells them as `Vec3f` members and is byte-exact
at 62/62, so the existing spelling is not contradicted and was left alone.

This is the same situation as the BLK-size rule: **the codegen does not
discriminate, so say that instead of reporting a recovered type.** Changing
already-matching code on a claim the bytes cannot support would be a
regression in faithfulness dressed up as a correction.

### The three EPI raw-access functions — SUPERSEDED, all three landed

This section used to carry the integration diagnosis. It was wrong about the
cause and the corrected account is at the top of this file, under "The EPI link
failure: it was a THREE-BYTE rodata deficit, nothing else". Two things from it
that were RIGHT and are worth keeping:

* **The `--sdk` SYMBASE GPR-load rule is proved necessary.** Without it,
  `epirawdma` links at the correct size and differs by exactly nine bytes at
  0x801D0740: the ROM writes
  `lui $v1 / addu $v1,$v1,$v0 / lw $v1,0x55E0($v1)` and unaided fixup forces
  `$at` for the address scratch. 0x801D0740, 0x801D18F0 and 0x801D1A44 — one
  in each of these three objects — are three of the only four `dest`-scratch
  sites in the whole library.
* **That rule's original justification was wrong and has already been
  rewritten in the tool.** It claimed the SDK region splits 5-of-5 on `dest`;
  measured over the real library region (0x801C4030 and up, *not* 0x801BF918 —
  the band below is the audio front end, which is game code, and that trap has
  caught two agents) it is 4 on `dest` and 14 on `$at`. The real basis is
  narrower: for the SDK TUs we compile, cc1's `sym($base)` GPR loads match
  gas's unaided expansion, and the 14 `$at` sites are in hand-written `.s`
  objects fixup never processes or in objects where cc1 emitted the
  already-expanded form, so SYMBASE never matches them.

And one thing it recorded that was a real integration detail: each candidate
carried its own copy of `typedef struct OSPiHandle_s`, byte-identical to
`piint.h`'s, which is a redefinition error once compiled in-tree. The landed
files use `piint.h`'s.

### Round of 2026-12-07 (`feat/allc-high`): three candidates, none landable as it stands

| function | TU | score | what holds it |
|---|---|---|---|
| `func_801B1B4C` | `code_801AE510.c` | 190 built / 191 with the tool as it is; **191/191 and a byte-exact linked ROM** with `notes/fixup_asm-likely-fp-branch-pads.patch` | nothing in the C. One site of the parked second-pad rule (0x801B1C0C). Measured: 0 of 168 objects change with the patch (`notes/fixup_asm-likely-fp-branch-pads.MEASURED.md`). File: `func_801B1B4C_191of191_NEEDS_FIXUP_RULE.c` |
| `func_801B2B58` | `code_801AE510.c` | **404/404, byte-exact through the link** | a ruling: one repeated test, `if (k >= 0.0f) { if (k >= 0.0f) return; }`. The ROM has two conditional branches on one compare there (the only such place in the ROM); a single test is 402 instructions, all of them the ROM's. File: `func_801B2B58_404of404_NEEDS_RULING.c` |
| `func_801A7B8C` | `code_801A6820.c` | **615/615, byte-exact through the link** (round 3; it was 605/615) | a ruling: one local `Actor *pl` and `pl = &D_802902D8;` first in the body of the bullet loop, where nothing reads it, and of the actor loop, where `a == pl` does. The actor loop needs a compare against a register cse1 knows nothing about (the literal folds every `a->` load: 589); the bullet loop needs one movable ahead of its 360000.0f that loop.c moves and flow deletes (61 - 3 < 60), which only an assignment to a variable read elsewhere gives. File: `func_801A7B8C_615of615_NEEDS_RULING.c`; to land: `func_801A7B8C_integration.patch` |

`func_801A76CC_59of67.c` is gone: the function landed (the clamp is `MAX()`
over the whole expression).

Second pass of the same round:

| function | TU | score | what holds it |
|---|---|---|---|
| `func_801AEE04` | `code_801AE510.c` | **2038/2038 and a byte-exact linked ROM** with the pending `fixup_asm-mul-behind-hoisted-j.patch`; 2035 built / 2032 LCS with the tool as it is | nothing in the C. Three sites of the pending `mul / j / nop / nop / mul` rule (0x801B0930, 0x801B097C, 0x801B09C8). The speed clamp closed as `VSCALE(&D_8029F978.unk58, MAX(0.9, lim / spd))`: `&obj.member` is a PLUS_EXPR in this front end, so `(&obj.vec)->y` is not folded back to the member and the vector's address goes into a register per statement (round 3, 2026-12-07). File: `func_801AEE04_2038of2038_NEEDS_FIXUP_RULE.c`; to land: `func_801AEE04_integration.patch` (it also turns ActCol's spheres into `Hit unk058[8]`) |
| `func_801B4078` | `code_801B4010.c` | plain spelling 531/535 at -O2 and -O3; 535/535 only with a single-use address local | re-measured, thirteen spellings: table in `func_801B4078_535of535_NEEDS_RULING.c` |

`func_801B1E70` landed.

Round 3 (`feat/allc-high2`, 2026-12-07): `func_801AEE04` is exact under the pending rule and `func_801A7B8C` is byte-exact and held for a ruling (rows above). Both keep their pragmas.

### Round of 2026-12-07 (`feat/allc-mid2`): one landed, one held for a ruling

| function | TU | score | what holds it |
|---|---|---|---|
| `func_8014308C` | `code_801425D0.c` | **72/72, landed** | nothing. `func_8014308C_premises_tested.c` is removed; `notes/history/ALLC_MID2_NOTES.md` section 2 says what in it held |
| `func_80162FF8` | `code_80162BE0.c` | **1292/1292, byte-exact through the link** (was 1280) | a ruling: `Plane *p = NULL;`, an initialiser nothing reads. The ROM shows the variable was assigned before the block that uses it (cse.c `make_regs_eqv`, the first-reference clause) and that the assignment left no instruction; which assignment it was is not recoverable. Files: `func_80162FF8_1292of1292_NEEDS_RULING.c` (exclusion argument, placement table, dumps) and `.patch` (link-verified, applies to `src/code_80162BE0.c`) |
