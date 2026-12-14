# Matching guide — Glover decompilation

Everything below was learned the hard way on 26 already-matched functions. Read it
before guessing; most "impossible" mismatches are one of these idioms.

## The loop

    cd glover
    nix-shell shell.nix --run "bash tools/try_match.sh /tmp/batch/<name>.c <func> -O0"

Output ends with `N/M words match`, and `*** FULL MATCH (modulo relocs) ***` when
done. A build takes ~1s. Iterate freely.

`modulo relocs` is expected and fine: unlinked objects hold placeholders for
`jal`/`%hi`/`%lo`, so the harness compares only opcode+register fields there.

## Compiler

SN Systems 2.7.2 Build 0001, at `-O0` for this cluster. The harness selects it.
Do not change compiler or flags.

## Reading the target

    grep -E '^\s+/\*' asm/nonmatchings/code_80139D70/<func>.s \
      | sed 's/^\s*\/\* [0-9A-F]* \([0-9A-F]*\) [0-9A-F]* \*\//\1  /'

Ghidra is also available over MCP (`mcp__ghidra__decompile_function`, address like
`8013CA1C`). Its pseudocode is a good skeleton but **loose**: it renders f64 copies
as four 32-bit assignments, negates conditions, and invents `CONCAT44`/`undefined`
types. Always cross-check field offsets and types against the disassembly.

## -O0 idioms that decide matches

1. **Local declaration order fixes stack slots.** First declared gets the lowest
   offset. If only slot numbers differ in the diff, read the target's layout off
   the diff and reorder your declarations to suit.

2. **`* N` vs `<< N`.** Assigning to an s16/u8, `x << 3` makes gcc narrow the load
   to `lhu sym+2`; `x * 8` keeps the full `lw`. Same arithmetic, different codegen.

3. **`x++` vs `x = x + 1`.** Post-increment materialises the result then moves it
   (an extra `addu`). Explicit addition is one instruction shorter.

4. **`for` vs hoisted `while`.** A `for` emits an extra `nop` after the prologue.
   A stray unexplained nop is usually loop-structure evidence, not noise.

5. **`while (A && B)`** yields a direct `beqz` for A and an inverted `bne` for B.
   A `for(;;)` with two `if (...) break;` inverts the first test instead.

6. **Write range tests positively**: `x >= 0x41 && x <= 0x5A`, never the negated
   `x < 0x41 || x > 0x5A` a decompiler prints. The negation flips branch sense.

7. **No trailing `else`.** `if (c) return a; return b;` differs from an explicit
   else, which makes both arms jump to a shared epilogue.

8. **Comma expressions in the `for` increment** control ordering. Statements at the
   end of a body come out in source order; `for (i=0; i<n; i++, j++, k++)` gives
   the ROM's order when counters advance together.

9. **Split convert-then-multiply.** `t = (f32)x; t = t * s;` stores the
   intermediate back; one combined expression does not.

10. **Early `return` vs wrapping the body in `if`.** A `beqz` that skips a `j` to
    the epilogue is an early return.

11. **Immediates are literal.** The ROM's `+ 0x90` is not your `- 0x70`, even
    though they agree for a u8.

12. **Chained assignment** `a = b = &x;` computes the address once; two statements
    recompute it.

## Traps

* **cc1 segfaulting means a type error in your C**, not a compiler bug. Usual
  causes: calling a function defined later in the file without a prototype, or
  passing a mismatched pointer type. Fix the types.
* **A wrong `-O` level fails silently** by changing a function's length. Always
  check the reported instruction count matches.
* The harness assembles at `as -O1`, correct for `-O0` code. It under-reports
  `-O2` functions by one word (unfilled delay slot) — not relevant here.

## Rules for this task

* Write **only** to `/tmp/batch/`. Do **not** edit `src/*.c`, the `Makefile`,
  `glover.yaml`, or anything under `asm/` — the main session integrates results.
* One self-contained `.c` per function: `#include "common.h"`, then any `extern`
  declarations and typedefs it needs, then the function.
* Report per function: name, final `N/M`, and the file path. If you cannot reach a
  full match, say so plainly with your best score and what you tried. A clearly
  reported near-miss is more useful than a false claim of success.

## Hard-won lessons (added after the first batch)

* **The harness now defaults to the SN compiler.** It previously defaulted to
  stock gcc, which silently tested against the wrong compiler and produced
  spurious near-misses. Do not pass `CC1=` unless you are deliberately comparing.

* **Float literals work fine.** Write `1.3333334f`. An earlier round wrongly
  concluded this compiler truncates float mantissas and worked around it by
  passing a `u32` bit pattern -- that was an artefact of the wrong compiler.
  Never pass a float as an integer bit pattern to force bytes.

* **`try_match.sh` assembles but does not link.** Undefined symbols are masked as
  relocations and can score a FULL MATCH that fails at link time. If you call
  something, make sure it is declared; if it is an SDK macro such as
  `GPACK_RGBA5551`, define it as a `#define` **in your .c file**.

* **Emit `.rodata` only if the TU owns a block.** A `switch` produces a jump
  table and a floating literal is pooled; both land in `.rodata`. In a file
  whose object owns no block those bytes duplicate data already in the ROM and
  shift everything after it -- say so in your report, an if/else chain is
  usually matchable instead. In a file that owns one, the opposite holds:
  write the `switch` and write the literals, because the ROM's bytes have to
  come from somewhere and the C is now the only source for them. See "Rodata
  ownership" below for which files are which.

* **Report absorbed fragments.** The splitter cuts functions at internal jump
  targets, so one real function often spans several `.s` files. The harness
  measures the real function (it walks to `jr $ra`), so your C may cover more
  than the file you were given. List every extra `func_XXXXXXXX.s` your code
  subsumes -- those pragmas have to be deleted together with the main one.

* **Types must be inferred from opcodes.** `sltiu` means the compared value is
  unsigned; `slti` means signed. `addiu` for an address means an array;
  `lw` then index means a pointer. Getting this wrong changes a single opcode
  byte and is easy to miss.

## Assembler-expansion rules (tools/fixup_asm.py)

The rewrites below bridge GNU as to the period SN assembler. Each was verified by
counting the pattern across the ROM's .text before being adopted, and the full
build is re-verified after any change:

| rewrite | ROM evidence |
|---|---|
| `move` -> `addu` | 8730 addu-form vs 360 or-form |
| FP compare -> insert hazard nop | 2025 with nop, 0 without |
| `sym($reg)` -> use `$at` as scratch (`sym+off` and `sym-off` alike: cc1 writes `lbu $3,D_801E7390-14($2)` for an index with a negative constant part, ROM 0x80123B68) | confirmed by disassembly both ways |
| `div`/`divu` -> explicit check expansion | 81 div-then-branch, 0 branch-then-div |
| bare-symbol load/store -> explicit `lui`+op | 14 mflo->mult pairs, all 2 apart |
| `li.s`/`li.d` into `$fN` -> pooled in `.rdata` | func_80181DC8's 17-entry pool matches the emitted macros one for one |
| FP multiply in a delay slot -> hoisted in front of the branch (pass 0) | 0 of 2889 game multiplies sit in a slot |
| ...also out of the ANNULLED slot of an integer likely branch (pass 0b) | 3 sites, `mul / beql|bnel / nop`; 0 of 1033 likely branches have a multiply in the slot; see below |
| ...and the compare's hazard nop is decided BEFORE that hoist (pass 0a) | 14 with the nop, 0 without; see below |
| pool entry directly behind `mfhi`/`mflo` -> written behind its own load (pass 2a) | 4 such loads in the game's `.text`, 0 padded; see below |
| FP multiply directly followed by `mult` -> nop between (rule 7a) | 1 site, padded; the reverse order 4 sites, none padded; see below |

If a function is stuck and the difference is a *register choice* or an *extra
nop* rather than different instructions, suspect this layer rather than the C.
Say so in your report and describe the rule; do not edit tools/ yourself.

Note the `li.s` rule has a trap worth remembering: a **load** may use its
destination register as the address scratch, but a **store** may not, because
that register holds the value being stored. Stores must use `$at`.

### The hoisted multiply: the assembler padded first and hoisted second

The period assembler never left an FP multiply in a delay slot; it moved it in
front of the branch and left a nop behind. That is pass 0. **Pass 0a** is the
order it did things in: when the branch is a `bc1t`/`bc1f` sitting directly
behind its compare, the compare got its hazard nop while the branch was still
adjacent, and the multiply was moved in afterwards.

    cc1                          ROM (func_801B9974, 0x801B9A7C)
    c.lt.s  $f4,$f6              c.lt.s  $f4,$f6
    bc1t    $L102                nop
     mul.s  $f2,$f2,$f0          mul.s   $f2,$f2,$f0
                                 bc1t
                                 nop

Every FP compare in the game's `.text` (0x8010C920..0x801BB6A0) whose next FP
branch has a multiply immediately in front of it:

| shape | sites |
|---|---|
| `c.cond / nop / mul / bc1x / nop` | 14 (13 `mul.s`, 1 `mul.d`) |
| `c.cond / mul / bc1x / nop` | 0 |
| `c.cond / mul / bc1x / <filled slot>` | 1, at 0x8015AEDC |

The one site without a nop has a filled slot, so its multiply was never in a
slot: cc1 scheduled it between the compare and the branch, where it counts
towards the distance as pass 1 has always assumed. **If you are one word short
around an FP compare and the missing word is a nop in front of a multiply,
this is the layer, not the C.**

**The rule as implemented reaches 5 of the 14** -- the non-likely ones, at
0x80165AE8 (`func_8016536C`), 0x801B10FC (`func_801B10B8`) and 0x801B9A7C
(`func_801B9974`, landed with it), and the two `bc1tl` sites of
`func_801A77D8` below. The other eleven are **likely** FP branches
(`bc1tl`/`bc1fl`); the ROM says the assembler hoisted out of all of them.
**Part 1 is implemented and measured** (owner-approved 2026-12-01): pass 0b
hoists out of `bc1tl`/`bc1fl` as it does out of an integer likely branch, and
pass 0a's compare pad then fires for them. That is the shape of the two
`func_801A77D8` sites, which landed with it: 187 of 187 words with the rule,
185 without, and 168 of 168 `.raw.s`, `.fixed.s` and C objects of a
from-scratch build identical to the verified build before it. **Part 2 is
implemented as pass 0c** (2026-12-07): the nine sites below, with a second
multiply behind the slot, also get a mul->mul pad behind the emptied slot.
9 of 9 ROM sites are padded; `func_801170DC` is 1321 with it and 1317 without,
`func_801B1B4C` 191 and 190. Its companion, pass 0d, is the nop behind a
multiply hoisted out of the slot of a `j` (`mul / j / nop / nop / mul`, 10 of
10 ROM sites, all ten now exercised by linked C). Both were measured to change
no other object, alone and together; the counts are in the tool's comments.

*Nine sites* -- `func_80112F80` (0x801137D4, 0x801139B4, 0x80113B98,
0x80113D7C), `func_801170DC` (0x80117A44, 0x80117C04, 0x80117DC8, 0x801180B8)
and `func_801B1B4C` (0x801B1C0C) -- have two multiplies sharing one factor
and one destination, one per arm, the shape of `k * (c ? a : b)`. All nine
are `bc1fl` and all nine read the same way:

    801B1C0C  c.lt.d  $f4,$f0
    801B1C10  nop                    the compare's pad (pass 0a)
    801B1C14  mul.d   $f0,$f2,$f0    arm A, out of the annulled slot
    801B1C18  bc1fl   0x801B1C28
    801B1C1C  nop                    the emptied slot
    801B1C20  nop                    a mul->mul pad
    801B1C24  mul.d   $f0,$f2,$f4    arm B, the fall-through
    801B1C28  ...

    801137D4  c.lt.s  $f0,$f14
    801137D8  nop
    801137DC  mul.s   $f0,$f0,$f2
    801137E0  bc1fl   0x801137A4     (backwards; the target is itself a
    801137E4  nop                     mul->mul pad ahead of a third multiply)
    801137E8  nop
    801137EC  mul.s   $f0,$f2,$f14
    801137F0  j       0x801137A4

What cc1 must have emitted is `c.cond / bc1xl / mul A (annulled slot) / mul B`.
Read against that, the ROM is three decisions taken on the stream as cc1 wrote
it, and only then the hoist: the compare was padded because the branch followed
it; **A and B were padded apart because A, in the slot, was directly followed
by B** (pass 1b's rule, hence the *second* nop after the branch); then A was
moved in front of the branch. So a rule for these needs (1) pass 0 to hoist
out of `bc1tl`/`bc1fl`, (2) pass 0a's nop, and (3) pass 1b's mul->mul pad
computed on the pre-hoist order and emitted after the emptied slot. In all
nine, A's destination is rewritten by B without being read, so running A on
the fall-through path changed nothing; whether the assembler checked that or
hoisted unconditionally these sites cannot say. (The pass-0 table's 0 of 2889
says it left no multiply in any slot, likely or not.)

*Two sites*, both in `func_801A77D8` (0x801A7850, 0x801A7884), are `sqrtf()`'s
NaN check with a multiply as the first instruction after it:

    801A784C  sqrt.s  $f0,$f20
    801A7850  c.eq.s  $f0,$f0
    801A7854  nop
    801A7858  mul.s   $f0,$f22,$f0   copied from the branch target
    801A785C  bc1tl   0x801A7870
    801A7860  nop
    801A7864  jal     sqrtf
    801A7868  mov.s   $f12,$f20
    801A786C  mul.s   $f0,$f22,$f0   the original
    801A7870  ...

One nop after the branch, because the slot multiply was followed by a `jal`
and not by another multiply. These need (1) and (2) only -- part 1, which is
implemented; `func_801A77D8` is C. Here too the hoisted multiply's result is
dead on the fall-through path (the call's return value replaces it).

One more count, unexamined, that looks like the same pre-hoist mul->mul pad on
unconditional jumps: `mul / j / nop / nop / mul` occurs 10 times in the game's
`.text` (`func_80112F80` x4, `func_80157708`, `func_80160EFC` x2,
`func_801AEE04` x3), all in functions still in assembly. Whether the tool
already reproduces those has not been tested.

### The multiply in a likely branch's slot: hoisted too (pass 0b)

A likely branch's slot is annulled when the branch is not taken, so pass 0
used to leave a multiply there alone. The period assembler did not:

    cc1 (func_80175EC0)              ROM, 0x801762DC
    li.s  $f0,21.0                   lui/lwc1 $f0          (21.0)
    beql  $2,$0,$L953                mul.s  $f0,$f20,$f0
     mul.s $f0,$f20,$f0              beql   $v0,$zero,0x801762FC
    li.s  $f0,4.0                    nop
    mul.s $f0,$f20,$f0               lui/lwc1 $f0          (4.0)
    $L953:                           mul.s  $f0,$f20,$f0

**The count** (`notes/fixup_asm/scan_mul_likely_slot.py`, the game's
`.text`): 1033 likely branches, 533 integer and 500 FP.

| | sites |
|---|---|
| an FP multiply IN the delay slot of a likely branch | 0 |
| a likely branch with a NOP in its slot | 14 |
| ...of those, with an FP multiply directly in front of the branch | 14 |

cc1 only writes a likely branch when reorg has filled its slot from the
target, so an empty likely slot is by itself the trace of something taken out
afterwards; all fourteen have a multiply in front. Three are integer branches
-- 0x801762E8 `beql` (`func_80175EC0`, landed with the rule), 0x801B2BC0
`beql` (`func_801B2B58`), 0x801B72E8 `bnel` (`func_801B70F8`) -- and eleven
are the `bc1tl`/`bc1fl` sites of the section above. None of the fourteen was
in a matching C function when the rule went in.

**Pass 0b reaches the three integer sites and the two `bc1tl` sites of
`func_801A77D8`, and nothing else.** It hoists, and leaves a nop in the slot;
at an FP branch pass 0a adds the compare pad. It does not fire when the
instruction behind the slot is itself a multiply: no integer site in the ROM
has one, so whether a pad would stand there is unknown, and the nine FP sites
that do need a mul->mul pad behind the slot that is not implemented (hoisting
alone would give a third shape that is neither cc1's nor the ROM's).

**It is not behaviour-preserving in general.** In front of the branch the
multiply also runs when the branch is not taken. At all three integer sites
(and, by the earlier note, the eleven FP ones) its result is dead on that
path: overwritten by the next instruction at 0x801762E4, recomputed or lost
across a call at 0x801B2BBC, and at 0x801B72E4 the fall-through is the
epilogue. Whether the assembler checked for that or hoisted blind is not
known. The rule models what the ROM shows.

**If you are one word short at a `beql`/`bnel`/`bc1tl`/`bc1fl` and cc1's `.s`
has a `mul.s` in the slot, this is the layer** -- and if a second multiply
stands behind the slot, it is the part that is not implemented yet. When the
integer rule went in, and again when it was extended to `bc1tl`/`bc1fl`, 168
of 168 `.raw.s`, `.fixed.s` and C objects of a from-scratch build were
identical to the verified build before it.

### The pool entry behind an `mfhi`: our own section switch made the assembler pad

Pass 2 gives every `li.s`/`li.d` a pool entry, written where the macro stood:
`.rdata` / `.align 2` / label / `.word`s / `.text`, then the `lui`/`lwc1` load.
That is a section switch in the middle of the instruction stream, and GNU as
cannot see past one. `s_change_sec` calls `mips_emit_delays`, which in reorder
mode pads for the worst instruction that could come next and then forgets its
history (`gas/config/tc-mips.c`, read in binutils 2.46, the version the
project's shell provides). Under the game objects' invocation
(`-march=vr4300`) the only worst case is a HI/LO write within two instructions
of a HI/LO read, so the switch costs two nops directly behind an `mfhi` or
`mflo`, and one with a single instruction between:

    cc1                        ROM (func_80198310, 0x8019887C)     pass 2 before 2a
    rem   $3,$2,$3             ... mfhi $v1                        ... mfhi $v1
    li.d  $f2,0.01             lui  $at,%hi(0.01)                  nop
    mtc1  $3,$f4               lwc1 $f3,...                        nop
                               lwc1 $f2,...                        lui  $at,...
                               mtc1 $v1,$f4

An assembler expanding the macro itself has no such switch to make. gas's own
`li.d` (`match_float_constant`: `subseg_new`, `frag_align`, `frag_more`,
`subseg_set`) never calls `mips_emit_delays`, and measured in that position it
adds nothing. So the two nops were an artifact of how this tool spells a pool
entry, not something either period tool did.

**The scope, measured** (`notes/fixup_asm/probe_pool_switch.py`; words
added by the switch with 0, 1 and 2 plain instructions between the named
instruction and the switch):

| behind | entry in front of its load | inside `.set noreorder` | entry behind its load | gas's own `li.d` |
|---|---|---|---|---|
| `mfhi`, `mflo` | 2 / 1 / 0 | 0 / 0 / 0 | 0 / 0 / 0 | 0 |
| `mult`, `div` | 0 | 0 | 0 | 0 |
| `c.cond`, `mtc1`, `mfc1`, `cfc1`, `ctc1` | 0 | 0 | 0 | 0 |
| `lwc1`, `swc1`, `lw` | 0 | 0 | 0 | 0 |
| `mul.s`, `cvt.s.w`, `addu` | 0 | 0 | 0 | 0 |

Measure this kind of thing by `.text` size or with `objdump -d -z`: plain
`objdump -d` hides a run of two or more zero words, and the first version of
the table read "0 nops behind `mfhi`" because of it.

**The ROM** (`notes/fixup_asm/scan_pool_after_hilo.py`): of the 3760 pooled
FP-literal loads in the game's `.text`, four stand directly behind an
`mfhi`/`mflo` and none of the four is padded; no load has one with a single
instruction between.

| address of the load | | function |
|---|---|---|
| 0x80115F30 | `mfhi`, `li.s` | `func_80115CE4` (assembly) |
| 0x80118C04 | `mflo`, `li.s` | `func_80118B70` (assembly) |
| 0x801730B8 | `mflo`, `li.d` | `func_80171924` (assembly) |
| 0x80198880 | `mfhi`, `li.d` | `func_80198310` (landed with the rule) |

**Pass 2a** writes such an entry BEHIND its own load instead of in front. It
moves across the two or three lines of its own load and nothing else, so the
order, contents and alignment of the pool cannot change; at its new place the
switch has the load behind it and pads nothing. It fires only where an
`mfhi`/`mflo` (or a `div`/`rem` macro, which ends in one) is one of the two
instruction lines in front of the `li`; when it went in, no `.fixed.s` and no
object in the tree changed (168 of 168). The one-instruction-between case is
covered on the mechanism alone: the ROM has no instance.

**If you are two words long behind an `mfhi`/`mflo` and the extra words are
nops in front of a `lui $at`, look for a section switch there** -- this rule
covers pass 2's pool entries under the game invocation only. The `--sdk`
invocation (`-march=mips2`) has a longer list (an FP compare, `mtc1`, `mfc1`
and `cfc1` cost one nop there, `ctc1` two; run the probe with `--sdk`), which
is the `_Ldtob` case below and is handled per TU with `--no-pool-doubles`,
not by this pass.

### An FP multiply directly followed by `mult`: the mul->mul pad, one instruction wider

The period assembler put a nop between two FP multiplies that stand back to
back (rule 7 in the tool: 67 pairs in the game's `.text`, none unpadded). The
ROM shows the same pad once more, between an FP multiply and the INTEGER
multiply behind it:

    cc1 (func_8012EFD0)          ROM
    mul.d  $f0,$f0,$f2           8012F6B8  mul.d  $f0,$f0,$f2
    mult   $4,$3                 8012F6BC  nop
                                 8012F6C0  mult   $a0,$v1

One site, so this rule (7a) is thinner than the others here, and it is in for
two reasons: it extends a measured rule to the one further instruction the
same hazard covers, and the ROM has the asymmetry a hazard predicts.
`notes/fixup_asm/scan_fmul_imul.py`, over the game's `.text`:

| | back-to-back | with a nop |
|---|---|---|
| `mul.s`/`mul.d` then `mul.s`/`mul.d` | 0 | 67 |
| `mul.s`/`mul.d` then `mult` | 0 | 1 (0x8012F6B8, `func_8012EFD0`) |
| `mul.s`/`mul.d` then `multu`, `div`, `divu`, 64-bit forms | 0 | 0 |
| `mult` then `mul.s`/`mul.d` | 4 (0x80113728, 0x80113908, 0x80113AEC, 0x80113CD0, all `func_80112F80`) | 0 |
| `multu` then `mul.s`/`mul.d` | 0 | 0 |

So the rule is `mult` only and one direction only: `multu`, the divides and
the 64-bit forms have no site behind an FP multiply and are not touched, and
an integer multiply in FRONT of an FP multiply is left back-to-back, as the
ROM has it four times. The two instructions were adjacent in cc1's output
with no label or directive between them; the rule uses the mul->mul rule's
lookahead (comments and `.set` skipped, a label stops it), so a `mult` that
is a branch target is not padded. When it went in, with `func_8012EFD0` still
assembly, no `.raw.s`, `.fixed.s` or C object in the tree changed (0 of 168
each, from an empty `build/`).

**If you are one word short and the missing word is a nop between an FP
multiply and a `mult`, it is this.** If the instruction behind the multiply is
a `multu` or a divide, it is NOT covered: count that shape in the ROM with the
script before proposing to widen the rule.

## The SDK assembler's hazard family (`--sdk`, five rules, one cause)

The library objects went through a different assembler than the game's own
code, and every difference between the two comes down to a single fact:

> **Whenever it was cc1 and not the assembler that placed a branch's delay
> slot, the SDK's assembler demanded one more instruction of separation than
> GNU `as` does.**

cc1 fills a delay slot only by wrapping the branch in its own `.set noreorder`,
and `as` inserts nothing inside `noreorder` — so whatever `fixup_asm` emits is
all there is. That one sentence generates rules 1, 1b2 and 1c below. Each was
adopted only after counting the pattern across the whole ROM and finding a
clean split with no exceptions; the counts are in the pass comments in
`tools/fixup_asm.py` and should be re-read before touching any of them.

The decisive measurement, for the coprocessor-move rule — every
move-followed-by-branch site in the image, classified two ways:

| region | branch reads dest? | slot filled? | nop | no nop |
|---|---|---|---|---|
| game 0x80100000-0x801BB6A0 | yes | yes | 0 | 8 |
| game | yes | no | 0 | 3 |
| game | no | yes | 0 | 255 |
| game | no | no | 0 | 88 |
| library 0x801C4030-0x801D4200 | no | yes | **10** | 0 |
| library | no | no | 0 | **13** |

The library has no branch-reads-dest sites at all, and the remaining 23 split
purely on whether the slot is filled. Two agents independently proposed
narrower versions of this rule ("the slot must read the register"); that is
true of only 4 of the 10 and misses two sites inside the gu objects
themselves. **The discriminator is the filled slot, not the dependence.**

Rule 1 is a minimum **distance**, not a count of nops: insert `need - already
present`, where `need` is 2 under `--sdk` with a filled slot and 1 otherwise.
Instructions cc1 already scheduled into the gap count towards it. Two agents
converged on this formulation from disjoint evidence (the trig objects and
the libaudio front end) after a fixed-count version came up one nop short at
4 of its 9 sites. In the game's code `need` is always 1, which is why a
non-zero gap there never needs padding.

Rule 1d is a **dependence** rule and the only one in the family that is: a nop
before a `mul.d` reading a register the immediately preceding instruction
wrote, when that instruction is across a basic-block boundary. Over
0x801BB700-0x801D3B60, 40 such pairs are adjacent with the producer in the
same straight-line run and carry nothing; 6 carry one nop and all 6 have the
producer across a boundary. It is `mul.d` only — 0x801C1C90 and 0x801C1F90 are
`mul.s` at a branch target with a dependent `add.s` adjacent and no nop, so
widening to any FP consumer is wrong by 21 counterexamples, and reading it as
a coprocessor-load rule is wrong 103-to-2.

**RETRACTED.** An earlier version of rule 1d claimed the hazard was a *divide*
reaching a label through a delay slot. It was wrong twice over. It never ran
at all: `BR_LBL` and `LABEL` were both spelled `[.\w]+`, which excludes `$`,
and every label cc1 emits is `$L12:` — the regexes had been written against
spimdisasm's `.L801CA9DC` spelling, the disassembler's rather than the
compiler's. And when the regex was fixed, the nop at the site that motivated
it turned out to protect a fall-through dependence on `add.d`'s `$f4`, not the
delay slot's `div.d`. Both halves of a rule can be wrong while the rule still
appears to fire in the right place. Verifying that a rule is SAFE (the build
stays byte-exact) is not verifying it is CORRECT — nothing exercised it.

### `li.s` and `li.d` take different routes, and they are exclusive per TU

The SDK assembler built a single-precision constant in `$at` and moved it
across, but appended a double to the object's `.rdata` and loaded it with a
real `ldc1`. `io/aisetfreq.c` spells both halves out in one function.

There are two ways to get the double pooled, and **they must not both be
applied to the same TU**:

- `fixup_asm` writes the `.rdata` entry itself (the default under `--sdk`).
  `io/aisetfreq.c`, `io/viswapcontext.c` and the libaudio objects match this.
- `as --no-construct-floats` lets the assembler pool it, with `fixup_asm
  --no-pool-doubles` leaving the `li.d` alone. The gu objects match this.

**CORRECTED. This entry used to say "both emit the same two instructions, so
`.text` is unaffected; they differ in how `.rdata` is laid out". The second
half is right and the first half is WRONG.** `fixup_asm` writes its pool
*inline*, mid-instruction-stream (`.rdata` / `.align` / `.word` / `.text`), and
GNU `as` emits a hazard nop across that section switch. So the route does
change `.text`, by a whole instruction, and only at sites where the switch
lands inside a hazard window. `_Ldtob` is the case that caught it: `li.d
$f22,1e8` follows two `mtc1 $0,$f24/$f25`, and the inline route gains a nop
the ROM does not have. `xldtob.c` therefore takes the assembler's route --
`--sdk --no-pool-doubles` plus `--no-construct-floats` -- and that setting is
verified not to disturb `_Ldunscale`, the one already-matching function in the
TU, which has no FP constants and so could not have revealed the difference.

**So the choice between the two routes is per-TU and must be MEASURED, not
inherited.** A TU whose matched functions happen to have no FP constants tells
you nothing about which route it wants.

Running both routes at once is what made `cosf.c` four bytes long. And
`--no-pool-doubles` must leave the `li.d` *untouched* rather than fall through
to the non-SDK rewrite, which splits a double into two `lwc1` halves — getting
that wrong took one build from +16 to +64 bytes.

Without `--no-construct-floats`, `as` materialises any double whose low word
is zero (0.5, 2.0, 131072.0 ...) from two `mtc1`s. Watch for the trap this
creates: `_frexpf` built that way comes out the **correct length** at 43/56,
because three `lui/mtc1/mtc1` triples happen to cancel three missing nops.
Right length is not right shape.

### What belongs in fixup_asm, and what does not

Every rule in `fixup_asm.py` models the period **assembler**: it decides
something the assembler itself had latitude over. cc1 wrote `li.s`, or a
branch with an unfilled slot, and left the expansion open; the rule picks the
expansion the period tool picked. Such a rule can only lengthen the output or
choose between encodings of the same instruction.

A rule that **deletes an instruction cc1 emitted, or rewrites an opcode cc1
chose, does not belong here** -- it is compensating for a *compiler*
difference, and the assembler never had a say. The test to apply: *did cc1
leave this open, or did cc1 decide it?*

This was settled by rejecting a working, ROM-wide-safe rule that would have
rewritten `lhu; sll 16; sra 16+n` into `lh; sra n` and taken two functions to
523/523. The transformation it compensated for is combine's
`simplify_shift_const`. Applying it would have recorded those functions as
byte-exact when the C does not compile to the ROM under the real toolchain --
only under our patched fixup. The number would stop meaning what every other
number in this project means, which is worse than a pragma.

See `notes/history/patches/REJECTED-fixup_asm-sdk-narrow-shift.patch`.

**RETRACTED (2026-12-07): this paragraph used to say the patch was evidence
that `cc1-sn0001` is not exactly the compiler that built the SDK objects.** It
is not. The two functions (`_init_lpfilter`, `alFxNew`) are byte-exact under
`cc1-sn0001` once the source is right: the pole is `(lp->fc * SCALE) >> 15`,
and the ROM's `lh` / `sra 1` is what combine leaves of a multiply by 2^14 and a
shift by 15. The expression had been read back off the two instructions and
then six spellings of THAT expression were tried under six compilers. The
refusal of the rule was right for the reason given above, and it is also what
kept the question open long enough to be answered.

## Types come from opcodes

The ROM tells you the type; do not guess from context.

* `lbu`/`lhu` -> unsigned, `lb`/`lh` -> signed. A wrong choice here still scores
  a full match standalone and only shows up after integration.
* `sltiu` -> the compared value is unsigned, `slti` -> signed.
* `addiu` to form an address -> the symbol is an array; `lw` then index -> it is
  a pointer.
* A symbol used as an address must be declared `extern u8 foo[];` not
  `extern u8 foo;` -- the array form decays, the scalar form needs `&` and
  changes the instruction sequence.

## Declarations that change codegen

* A multi-line prototype matters. A 20-parameter function's declaration wraps,
  and losing it resizes the caller's outgoing-argument area and its stack frame.
* `extern float x;` and `extern f32 x;` are not always equivalent through the
  typedef -- cc1 can wrap one in a SAVE_EXPR and hoist an extra load.

## -O2 idioms that decide matches

This ROM contains both -O0 and -O2 code, sometimes in adjacent translation
units. Determine the level before writing any C: an $fp frame with arguments
spilled straight to stack slots is -O0; values held in $s0-$s7/$f20+ across
calls with no $fp, strength-reduced loops and filled delay slots is -O2.
Guessing from a neighbouring file has been wrong twice.

At -O2 the following source choices change the output. Each was found the
expensive way.

**Ternary arm placement decides branch-likely.** `(c) ? A : 1` puts A on the
fall-through and cc1 fuses the whole thing into a `beql`, one instruction
shorter. The inverted spelling `(!c) ? 1 : A` puts A on the taken side, and
delay-slot reorg copies A into a plain `bnez` slot and redirects past it. A
near-miss that is exactly one word short around a ternary is this.

**Operand order of an address `addu` follows how you spell the access.**
`arr[i].field = v` emits `addu $v0,$giv,$base`; a pointer temp inside the loop
(`p = &arr[i]; p->field = v;`) emits `addu $v0,$base,$giv`, which is usually
what the ROM has. The same effect appears as `*(p + i)` versus `p[i]`: the
array form builds one giv per array, the pointer form builds a shared one.

**But the lever that decides whether loop.c REDUCES the giv at all is how many
times the pointer is ASSIGNED per iteration, not which form you index with.**
`&arr[i]` expands to `base + (i*elt + off)`, and loop.c's `.loop` dump reports
that inner giv as `mult <elt> add <off>` and reduces it to a walking pointer —
a fourth callee-saved register and an `addiu $rN,$rN,<elt>` at the loop bottom.
Writing the pointer in two statements,

    pp = n->arr;      /* loop-invariant base */
    pp += i;          /* same pseudo, second assignment */

leaves the pseudo `set` twice inside the loop, so it is neither loop-invariant
nor a giv, and the ROM's `addiu $rB,$rObj,<off>` / `sll $rT,$i,2` /
`addu $rB,$rB,$rT` falls out instead. Measured on `func_8019149C`
(`src/game/nme.c`): `&n->unk2C[i]` 22/43, a pointer temp holding
`&n->unk2C[i]` 22/43, `n->unk2C + i` 22/43 (this one hoists the invariant and
still reduces), the two-statement form 43/43. `func_80191120` and
`func_8019655C` in the same object need it too.

A related read-off: the duplicated `addiu $rB,$rObj,<off>` that appears both
just before the loop label and in the branch's delay slot is ONE instruction
before reorg. Reorg stole the loop top into an annulled slot, which is what
makes the branch `bnel`. Do not count it as two.

**`const` on an extern rodata float means "hoist this".** `extern const f32`
sets RTX_UNCHANGING_P, which lets the load move above preceding stores and out
of a loop into a callee-saved $f register; a plain `extern f32` leaves it
memory-dependent and pinned. Worth 15+ words in one function.

But it is not a blanket rule -- **match the hoist you see in the target.**
Where the ROM did not hoist the load, `const` is wrong and dropping it is the
fix. Read whether the target loads inside or outside the loop, then choose.

**Statement order decides address-CSE.** Whether cc1 materialises a symbol
address into a register (`la $3,X+228; lw $2,0($3)`) or uses the symbolic form
(`lw $2,X+228`) depends only on the order of surrounding statements, and it
changes instruction count. If a count must be read before a pointer is first
assigned, write it in that order even when it reads oddly.

**Chained assignment stores right-to-left.** `a->x = a->y = a->z = 0.0f;`
emits the stores in z,y,x order and hoists the zero into one register. Three
separate statements do not.

**Scalar fields beat an array for small vectors.** With `f32 n[3]`, fold stops
distributing a comparison over the elements and the duplicated compare arms
collapse. Three named fields keep the distribution.

**A redundant guard can be load-bearing.** `if (n > 0) for (i = 0; i < n; i++)`
produces the ROM's duplicated `blez`; the bare `for` does not.

**Getting a promoted-subreg parameter.** cc1 promotes a u8 *local* to a plain
SImode register (no `andi` ever), but a u8 *parameter* keeps a
`(subreg:QI (reg:SI))`, so reading it costs an `andi` and writing a
float->unsigned result into it is a plain move. If the target shows that
pattern, the original had a helper taking u8 parameters -- reproduce it with
`static __inline`, which this cc1 does inline at -O2.

**Stack-slot assignment at -O2 is two-phase.** BLK-mode locals (arrays,
structs) get their slots first, in declaration order, each 8-byte aligned with
the size rounded up to 8. Address-taken *scalars* get slots afterwards, in
first-use order. A one-element array (`s32 x[1]`) is not BLK-mode and behaves
as a scalar. Reading the target's frame layout against this rule is the
fastest way to recover the original's declaration order.

**Both halves of that rule are now measured, and the second half is the
counter-intuitive one.** `notes/history/nearmiss/probe_stack_slots.c`: with
`s32 x; s16 h[8]; f32 v[3];` and `&x` used *first*, `x` still lands *above*
both arrays (`h` at vars+0, `v` at vars+16, `x` at vars+32) — declaration
order does not promote a scalar into the BLK phase. And with two scalars
declared `x, y` but used `y, x`, `y` gets the lower slot. So: BLK phase is
**declaration** order, scalar phase is **first-use** order. Do not infer one
from the other; a candidate whose scalars are declared in first-use order
tells you nothing, because both rules then agree.

**Consequence worth knowing before you count a frame: a BLK local's declared
size is only recoverable modulo 8.** The rounding is applied to the *size*,
not to the following offset, so the next object's offset gives you a range.
`func_801857D4`'s two arrays are pinned to *rounded* sizes 0x28 and 0x10 —
`f32[9]` and `f32[10]` are indistinguishable, as are `s16[5]` through
`s16[8]`. Pick the one the sibling functions use and say in the commit that
the codegen does not discriminate, rather than reporting a recovered length.

**A local's address becomes a pseudo iff the local is NOT at frame-vars offset
0, and that decides whether cse shares it.** `expand_expr`'s ADDR_EXPR case
ends in `force_operand (XEXP (op0, 0), NULL_RTX)` (`expr.c:6336`). For the
object at vars+0 the address IS the bare virtual-stack-vars REG, which
`force_operand` returns unchanged, so no pseudo ever exists and every use
instantiates its own `addiu $r,$sp,off`. For any later object the address is
`(plus (reg 69) off)`, a pseudo is allocated, and cse merges the second
reference intra-block unconditionally -- which also costs a callee-saved
register. Measured both ways in `notes/history/nearmiss/probe_addr_pseudo.c`, with a
conditional branch and a call between the two uses so it isolates the pseudo
rather than the block structure:

    2nd BLK local (vars+8):  addu $17,$sp,24 / move $4,$17 / move $5,$17
                             3 insns, regs= 3/0
    1st BLK local (vars+0):  addu $4,$sp,16 ... addu $5,$sp,16
                             2 insns, regs= 2/0

**Read as an oracle this runs backwards from the obvious direction: a REPEATED
stack-buffer address in the ROM says the local is FIRST in declaration order,
and a shared address in a callee-saved register says it is not.** It is a
statement about declaration order, not about statement order or distance.
This inverts the reading in the old `func_80186420` note, which took two
materialisations as evidence the address had been cse'd into a callee-saved
register -- that is the shape of the OTHER case.

**MEM_IN_STRUCT_P drives aliasing in gcc 2.7.** A varying struct or array
reference does not conflict with a non-varying non-struct reference, and vice
versa. So a plain scalar local survives a store through a pointer where an
array element does not. Declaring a set of spill slots as nine `f32` scalars
rather than `f32 x[9]` moved one function from 217 to 659 matching words in a
single edit. The same rule decides which global loads get hoisted across
pointer stores.

**Chained assignment avoids pointer reloads.** `p->a[i] = p->b = p->c[i] = v;`
keeps one base register across three float stores; three separate statements
reload the base each time.

**Read the `-da` dumps instead of guessing; three of them answer three whole
classes of diff.** `cc1 -da` writes one file per pass beside the input. The
three that pay for themselves:

- **sched1 runs backwards.** `priority()` is depth *from the block start* with
  `cost - 1`, so unit-latency insns all get priority 1 and do not move; ties go
  to `INSN_LUID`. And `local-alloc.c`'s `qty_compare` has **no** tie-break,
  unlike `global.c`'s `allocno_compare` which falls back to allocno number
  (= declaration order); `find_free_reg` pass 0 can only reuse an
  already-used hard register, so pass 1 takes the lowest free one.
- `.lreg` gives every pseudo as `Register N used R times across L insns`, which
  is exactly the input to local/global-alloc's priority
  `floor_log2(R) * R * size / L`. When two quantities compete for a register,
  compute both and the winner is arithmetic, not guesswork. This is not a
  heuristic: the formula was checked against `.greg`'s actual ordering on a
  1000-instruction function and reproduced it exactly, to four significant
  figures across six FP quantities. Treat it as a lookup.
- `.loop` is loop.c's whole decision trace: `possible biv, reg N, const = K`,
  then every giv with its `mult` and `add`, which givs were combined, and what
  each reduced to. Any "wrong number of loop pointers" or "wrong stride" diff
  is a lookup in this file.
- `.rtl`, `.flow` and `.sched` together give generation order before and after
  scheduling, which is what settles the birth-order tie above.

On `func_80144AF8` both remaining diffs were resolved by reading a dump rather
than by trying spellings; on `func_80144F0C` the answer came first try after
~38 blind spellings had failed.

**Lengthening a variable's live range can *win* the register fight, because
priority divides by live length.** Counter-intuitive but load-bearing: with a
private counter in four fix-up loops, `.lreg` gave the counter `44 refs / 36
insns` -> 5*44/36 = 6.1, beating the loop pointer's `14 / 8` -> 3*14/8 = 5.25,
so the counter took `$v1`. Reusing a counter already live in an enclosing loop
stretched its range past the crossover and handed `$v1` to the pointer, which
is what the ROM has. That closed the last 26 words of `func_80144AF8` in one
edit. So when the ROM puts a *pointer* where you have a *counter*, ask whether
the original reused an existing loop variable rather than declaring a new one.

**Three stack slots at `0x0/0x4/0x8($sp)` are more likely a local array than
spills.** A `T *p[3]` local looks exactly like three spilled pointers, but it
also does something spills cannot: storing through it carries
`MEM_IN_STRUCT_P`, so it invalidates a *varying* struct load and stops cse
unifying repeated `x->field` reads. If the ROM reloads a pointer it could
obviously have kept, and the frame has a suspiciously exact size, look for the
array before trying to force a spill. Diagnosing this as a spill on
`func_80144AF8` cost one session; there was no spill.

**A lone `$v1`-for-`$a0` register diff means a call argument was lost.** If
the only remaining diffs are one pseudo sitting in `$v1` (or any non-arg
register) where the ROM has `$a0`-`$a3`, with identical opcodes otherwise,
suspect a nearby callee whose prototype was recovered with too few arguments.
The original passes that value to the call; the copy preference is the only
surviving trace, because once the pseudo is allocated to the arg register the
argument move is a no-op and is deleted. Check the callee's disassembly for
reads of `$a0`-`$a3` before grinding on source shape. Found on
`func_80182090`, where `func_8018B44C` actually takes the group pointer.

**A `%lo` constant off by a multiple of the element size points at an interior
alias.** When your build's `%lo` relocation constant disagrees with the ROM by
`n * sizeof(elem)` while the index math carries an explicit `addiu +-k`, the
original addressed the array through its own symbol for `base + n*size` (e.g.
`D_802996E8 = &D_802993E8[1]`, indexed `[count-1]`). Spelling the access off
the array head folds the offset into the index and moves the reloc constant.
The alias needs an entry in linker_scripts/hardcoded_syms.txt.

**A giv's stride tells you whether the original indexed 2D or flat.** For a
`s16 (*idx)[3]` field, `idx[i][j]` strength-reduces to a giv in *bytes*
(`addiu $s5,$s5,6` at the bottom of the outer loop) and keeps a separate
`sll $v0,$j,1` for the column; for a `s16 *idx` field, `idx[i*3+j]` reduces to
a giv in *elements* (`addiu $s5,$s5,3`) and applies the scale after the add,
one instruction later. Read the ROM's outer-loop `addiu` constant first and
pick the form that matches it; guessing costs six words per site.

But the stride does **not** separate an array of arrays from an array of
structs. `s16 (*idx)[3]` and `typedef struct { s16 v[3]; } Tri; Tri *tris`
give the same 6-byte giv and the same five-instruction address computation,
and on `func_80144F0C` only the struct spelling matched. Which one you have is
decided by the rule below, not by the stride.

**When two quantities tie, the one *generated* first wins the register, and
the lever is expression shape rather than statement order.** local-alloc ranks
by span and reference count; on a tie it falls back to quantity number, which
is birth order in the forward scan, so the earlier-generated quantity takes the
lower-numbered hard register. An array-of-arrays row expands the row-base load
before the column shift; an array-of-structs row expands the column shift
first. That single difference is what put `$v0` on the column and closed the
last six words of `func_80144F0C`.

Be careful about *why* statement order is the wrong tool here, because an
earlier version of this entry over-generalised it. local-alloc sees
**post-sched1** order, and sched1 does reorder within a block — demonstrably
so on `func_80186420`, where `.flow` and `.sched` disagree. It happens not to
reorder the pair in `func_80144F0C`, which is why generation order survived to
the allocator there. So: sched1 re-derives order from the dependency graph and
discards generation order wherever the graph constrains it. Moving statements
does not help because it does not change the graph. What changes the graph is
**aliasing** — and what changes generation order, in the cases sched1 leaves
alone, is expression shape. Check `.flow` against `.sched` to see which
situation you are in before choosing a lever.

Do not guess at this: `cc1 -da` writes `.rtl`, `.flow`, `.sched` and `.lreg`
dumps, and the birth order and the quantities can be read straight off them.
That turns the whole class of "identical instructions, swapped registers" diff
from a search into a lookup.

**Landing a call's result in a temp changes which scratch register the
float->int conversion gets.** `p[0] += (s32)(f(...) * k);` keeps the converted
value in `$v0`/`$v1`; `t = (s32)(f(...) * k); p[0] += t;` lengthens that
quantity's live range enough to push it past `$v0`/`$v1` in local-alloc's
order, so it lands in `$a0` -- which is what the ROM often has. If the only
diffs around a `trunc.w.s`/`mfc1` pair are the GPR, try the temp before
anything else. Worth six words across two sites in `func_80144F0C`, and it is
ordinary source, not a register-allocator hack.

**sched1's ordering is settled — see the dedicated section below.** The
short version: `priority()` is depth from the block *start*, the scheduler
runs backwards, and the dominant effect is `adjust_priority` promoting a
single-assignment pseudo's defining insn to the head of the ready list. An
earlier version of this bullet said priority is the longest path to the *end*
of the block; that is backwards and it retired one function for the wrong
reason.

**A counter that sits beside a list head is a member of the same struct.**
`MEM_IN_STRUCT_P` lets a plain scalar global load move above stores made
through a struct pointer; declared as `list.count` it conflicts and stays put.
Worth 11 of 21 words on `func_80189098`.

**But a counter incremented in place wants to stay a scalar.**
`if (++D_80297C10 == 1)` needs symbolic `%lo` addressing; declared as an array
cc1 materialises the address into a register and `func_80186420` drops from
1033 to 1018. These two entries pull in opposite directions, which is the
point: the aliasing bit is not a knob to turn until the score improves, it is
a fact about what the original declaration was. Decide it from the other
references to the symbol, not from the score.

**Two references to one address must be structurally different expressions if
the ROM materialises it twice.** `func_80188A5C` computes `0x80297C18` twice
with no CSE; spelling both as the same symbol makes cc1 share one register and
costs 47 bytes. Writing one as `(u8 *)&D_80297C10 + 8` and the other off its
own symbol keeps them distinct. **`try_match` cannot see this** — it was caught
only by a linked `make verify`.

### Inlining and calls

*(2026-12-07: read "Inline expansion" in the closing section first. At `-O3`
the compiler does this unasked for every small function defined earlier in the
file, and for every object checked the two spellings give the same bytes.)*

**Non-static `__inline` gives you both copies.** `func_80189040` is open-coded
inside `func_8018978C` *and* exists out-of-line at its own address;
`__inline` without `static` reproduces both byte-exactly. The inlined copy
addresses a counter symbolically where the standalone one materialises the
address into a register — same source, different register pressure.

**Inside a `switch`, a call shared by every arm must be written in every
arm.** cc1's cross-jumping merges the tails itself and produces the ROM's
shared labels. Writing the call once after the switch does not reproduce it.

**A short-circuit guard followed by an error path puts the error block where
the source puts it.** `if (ok || x == 0) { normal } else { warning }` is not
interchangeable with `if (!ok && x != 0) { warning; return; } normal;` — the
negated spelling inlines the warning and shifts everything after it by one
instruction.

**Store-then-reload around a call means two statements.** `x += d; x = f(x);`
stores the sum and reloads it; `x = f(x + d)` keeps it in a register and
spills the delta to a callee-saved FP register instead.

### Addresses and pointers

**`sw $v0, 0x0($v0)` — the stored value equal to the store address — is a
pointer dereference, not a self-reference.** `head = tail = (Node *)&head`
emits both stores through `$at`. The ROM's form comes from
`Node *s = (Node *)&list; list.tail = s; s->next = s;` — register form for
offset 0, symbolic for the other. Spelling the pair as a two-pointer struct
makes cse anchor at `list+4` and derive both, which is wrong either way.

**Two uses of a stack-buffer address in one block are CSE'd into a
callee-saved register, but only if a pointer holds it.** The ROM materialises
`&sp18` once into `$s1` and copies it to `$a0` at each call — one instruction
*longer* than recomputing. Passing the array directly at both sites
recomputes `addiu $a0,$sp,0x18` and comes out a word short; a local
`s16 *hdr = sp18;` assigned immediately before its first use reproduces the
ROM. Assigning it earlier in the block orders the two instructions wrongly.

**`&p->arr[i]` cannot produce `(base + i*size) + offset`.** The front end
rewrites `&x[y]` to `x + y` and fold reassociates `(p + K) + i*s` into
`p + (i*s + K)`, putting the `addiu` on the index. Neither passing the array
as a pointer nor making the elements a struct changes it. Written-out integer
arithmetic associates left to right and keeps the constant outermost, which is
the form that works: `(f32 *)((s16)sp48[0] * 4 + (s32)arg2->unk2C + 0x38)`.

### Types read off the codegen

**A `u8` parameter compared against a `u8` struct field costs an `andi`.** If
the ROM has no mask there, the parameter is `s32`.

**One `s16` array explains both `lh` and `lhu` on the same slot.** Uses needing
the sign-extended value (`sw` into an `s32`, a `beqz`, a call argument) emit
`lh`; uses where only the low bits survive (`sb`, `sh`, `andi`) emit `lhu`,
because `force_to_mode` rewrites the sign-extend to a zero-extend. No `u16`
alias and no casts are needed — and inventing one to explain the `lhu` sends
you down a blind alley.

**The frame proves an array's length.** At -O2 a BLK local rounds up to 8, so
subtracting outgoing arguments and saved registers from the frame size
distinguishes `s16 x[8]` from `s16 x[4]`.

**`* 0.5` is a double.** The source writing a bare `0.5` gives
`cvt.d.s`/`mul.d`/`cvt.s.d` and a `.late_rodata` double, not an `f32`
multiply.

**sched1 emits two independent adjacent stores in reverse source order.** Closed the last 4 words of `func_80189BE8` — but **the rule as phrased is too broad and has not been re-derived** against the settled model below. It is most likely the birthing promotion on the stored values, or the dependence-class test, rather than anything about stores. Check the `.sched` trace before relying on it.

**The addressing form of a global access reads its declaration off the ROM.**
Measured directly against `cc1-sn0001 -O2 -G0`, in all three cases:

| declaration | refs per extended basic block | emitted |
|---|---|---|
| struct member, any offset incl. 0 | one | `lw $2,SYM+off` (macro → `lui`/`%lo`) |
| struct member, any offset incl. 0 | two or more | `la $3,SYM+off` then `0($3)` |
| bare scalar | any number | `lw $2,SYM` / `sw $2,SYM` every time |

An earlier version of this entry said `memory_address` force-regs *every*
`COMPONENT_REF`, so that `obj.field` "always" materialises the address. That is
wrong: a member referenced once per block keeps the `%hi`/`%lo` form and is
indistinguishable from a scalar. The register form is CSE sharing the symbolic
address, and it needs two references to trigger.

The instruction *count* is the part that cannot be argued with. At offset 0
with two references, the member form is three words
(`la $r,SYM` + `lw $d,0($r)`) and the scalar form is four
(`lui $d,%hi` + `lw $d,%lo` + `la $r,SYM`), so the ROM tells you which
declaration it was regardless of register naming. And if two functions in one
TU need opposite answers for the same symbol, that is evidence about the *TU
boundary*, not an invitation to pick the higher-scoring spelling — see
`notes/TU_MAP.md` on `D_8028D9C0`, where it settled a boundary against two
other oracles.

**A store before a branch is unconditionally delay-slot eligible, so you
cannot stop `reorg` taking it.** MIPS's `define_delay` in `mips.md` requires
only `dslot == no && length == 1`, and the backward scan always takes the
first eligible insn, which blocks the eager fill that produces some ROM
shapes. A survey of all 26 instances of the idiom in this ROM found the
preceding instruction ineligible in every case inspected — so where the ROM
fills the slot differently, something about the preceding insn differs, and
the only remaining lever would be `volatile`, which is not admissible as a
codegen device. Read `reorg.c` and `mips.md` before spending a session on a
delay-slot diff.

**Member versus bare scalar: the mechanism, and when it is an
instruction-count argument.** Two earlier versions of this entry were wrong in
opposite directions, so here is what the `.rtl` dumps actually show.

`expand_expr` force-regs *any* `COMPONENT_REF`'s constant address
(`change_address` → `memory_address` → `break_out_memory_refs`)
**unconditionally** — the `(set (reg N) (symbol_ref))` is present in both the
one-reference and two-reference dumps. What is conditional is the *fold-back*:
`combine` folds the symbol back into the MEM **iff that pseudo has exactly one
use**. So:

| declaration | refs in one cse EBB | emitted |
|---|---|---|
| member at any offset | one | folded: `lw $2,SYM+off` |
| member at any offset | two or more | pseudo shared, no fold: `la $3,SYM+off` then `0($3)` |
| bare scalar | any | `DECL_RTL` is already `(mem (symbol_ref))`, no pseudo ever exists |

**An int->f32->f64 chain whose double is a loop invariant wants the f32 step
in the SAME callee-saved register, and a dedicated local cannot get you
there.** local-alloc runs BEFORE global-alloc. A freshly declared f32 that is
set and used in one block is a block-local quantity, so local-alloc takes it
first and hands it the lowest free register ($f0); the double is a global
allocno that global-alloc later puts in a callee-saved one. `.lreg` says it in
one line -- ";; Register 82 in 32." -- and no spelling of the local moves it:
`f64` with an explicit `(f32)` cast, a separate f64 local, an explicit `(f64)`
at the use site and declaration order were all measured (the last also
confirming local-alloc has no declaration-order tie-break, unlike
global-alloc). **The fix is to reuse a variable that is ALREADY a global
allocno in the register you want** -- on func_8011AB30 that is `speed`, dead
since the sound block and already living in $f20, and reusing it took the
function from 1024/1027 to byte-exact. Same shape as func_8012A850 reusing `i`
rather than declaring a third counter: when the ROM puts a short-lived value in
a callee-saved register, ask which earlier variable it belongs to before
inventing a new one.

**A ternary assigned straight to a MEM stores once per arm, and that costs
you the DELAY SLOT of the next call -- not where you would look for it.**
`p->field = c ? a : b;` (and the equivalent if/else) emits a store in each arm.
jump2's cross-jumping merges them, but it runs AFTER sched2 and drops the
merged store at the HEAD of the merge block, so sched2 never saw it: the next
call's `li $a0` is still adjacent to the `jal` and reorg takes the `li` for the
slot. Written `t = c ? a : b; p->field = t;` the single store is in the merge
block from the start, sched2 moves the unit-less `li` to the block head (the
schedule_select rule below), and reorg takes the store -- which is what the ROM
has. `.sched2` shows it directly: with the two-arm form the store sits BEFORE
the code_label and the `li` after it. Worth 4 words across two sites on
func_8011AB30.

**Clamp constants are assigned to the variable, not stored directly.** The ROM
loads a clamp constant into the register the clamped value already occupies and
stores from there. `x->f = 5.4977871445;` puts the constant in a fresh register
and wastes the one the value was in; `t = 5.4977871445;` then `x->f = t;`
reuses it. Worth 4 words on func_8011AB30's pitch clamp, two arms.

**A global struct member written ONCE comes out as the symbolic macro unless
TWO things are true at once. SOLVED on func_8011AB30; both halves measured.**
An earlier version of this entry called it a cse2 fold. That is wrong.

*First, expand decides whether a base register can exist at all.* Spelled
`Obj.field = v` or `Arr[0].field = v` with everything constant, expand builds
the whole address `(const (plus SYM off))`, force_regs THAT, and the pseudo has
one use -- combine folds it straight back and no later pass gets a vote. A base
register exists only if something else already put the object's address in one:
a pointer variable, or **the address passed to a call** (an array decaying to a
pointer argument is the common case, and is why the object's real array type
matters).

*Second, cse folds it anyway if it knows the register's value*, in
`find_best_addr`:

    if (GET_CODE (addr) != REG
        && validate_change (insn, loc, fold_rtx (addr, insn), 0))
      addr = *loc;

before any cost comparison, no guard. The cost model would have refused --
`mips_address_cost` gives `(plus reg small_int)` = 1 against 2 for a CONST
symbolic address under `-G0` -- so it is not a decision, it is unconditional.

*So the stores must land in a cse block that does not contain the definition,*
and `-fcse-skip-blocks` is what bridges them. `cse_end_of_basic_block` skips
only when `LABEL_NUSES (JUMP_LABEL (p)) == 1`, the last real insn before the
merge label is not a `CODE_LABEL`, and `no_labels_between_p (p, q)`. **An
`if (c) { ... }` with no else is skippable; an if/else or a ternary is not** --
its then-arm ends in a jump, so a BARRIER starts a fresh block.

Consequence, and it is ordinary source rather than a codegen device:
`x = c ? a : b;` and `x = b; if (c) x = a;` are the same arithmetic and NOT
interchangeable. On func_8011AB30 the ternary is what makes both stores come
out as `4($s0)` / `0x10($s0)`; the `if` form gives the symbolic macro for both.
func_8011FB8C in src/game/game.c is the worked example and said so without
knowing why: "the ?: for D_80290188[2] has to precede the [3] store: written
the other way round the store is emitted ahead of the branch and in symbolic
form."

**To find more examples:** scan the ROM for `sw $x,K($r)` with `r = la
<global>` and intersect with the linker map's function symbols -- pragma'd
functions carry a `.NON_MATCHING` suffix there, which is a clean way to ask
"is this one already solved in C?". 62 matching C functions have this shape.

**A base pseudo shared across DIFFERENT offsets of one object does not
survive cse2 under cc1-sn0001, and that is separate from the table above.**
The table counts references to ONE address; its "two or more refs" row is a
read-modify-write, and it emits `la $r,SYM+off` with offset 0. A base at SYM
carrying several offsets (`4($r)`, `16($r)`) is a different shape: cse1 does
build it -- the `.cse` dump shows `(mem (plus (reg 233) 4))` with reg 233 at
four uses, so combine cannot fold it -- and cse2 takes it apart again, so the
symbolic macro is what comes out. Measured over struct members and array
elements, with and without the base address already live, with and without an
intervening call and branch: `notes/history/nearmiss/probe_cse2_shared_base.c`.

cc1-sn0006, gcc281pm and the sn64gcc 2.7.2-970404 recreation all KEEP the
shared base. That is tempting, and it is wrong: func_8011BCB8 needs sn0001's
behaviour at 0x8011BCD8 and is byte-exact in the ROM, while func_8011AB30
needs the other one at 0x8011B058 -- both in the same object. **Before
proposing any compiler swap on this project, test the candidate against that
pair.** A better score somewhere is not evidence; producing both shapes is.

**The SN 2.7.2 line has been swept and it settles this.** A fourth build
exists that was not in the tree -- `cygnus-2.7.2-970404 SN32.3.7.0004`, from
decomp.me's manifest, installed as `tools/sn272/n64_sn272_0004`. PE timestamps
give 0001 = 1997-02-10, 0004 = 1997-08-22, 0006 = 1997-11-26, so the line
rebases onto the cygnus 970404 snapshot between February and August 1997 and
that rebase is precisely where the folding changes. Pre-rebase folds;
post-rebase does not.

Refute a compiler on a WHOLE OBJECT, never on one function. sn0004 and sn0001
disagree about declarations in a way that makes any single-function verdict
unsafe: three separate extern scalars give three `lui/sw %lo` macros under
both, while three members of one struct share a base under 0004 only. So "this
function is two words short under 0004" can be a statement about your own
declarations. What settles it is all five byte-exact functions of
src/game/levplat.c at once -- 42/42, 32/32, 37/37, 58/58, 237/237 under
sn0001, and 40, 31, 34, 62, 221 insns under sn0004: five functions broken in
BOTH directions by up to sixteen words, which no declaration choice produces.

Builds 0002 and 0003 are not published anywhere findable. **The SN toolchain
is exhausted as an explanation -- a residual of this shape is a
source-modelling problem, not a compiler problem.**

**The instruction-count argument only exists at offset 0.** There, a member
with two refs costs 3 words and a bare scalar's load-plus-separate-`la` costs
4, so the ROM's word count distinguishes them. At non-zero offsets the counts
are equal and the codegen cannot tell you which declaration the original had —
you need evidence about the object instead.

And the reference count is not a free lever: the two references must be in the
*same* extended basic block to share the pseudo. Putting an `if`/`else` join
between them splits the EBB and produces the bare-scalar word count *from a
member declaration* — which is how `screen.c`'s boundary was settled
structurally rather than by exhaustion, since the ROM's four words are adjacent
with no label between them and so cannot be two EBBs.

Practical consequence: **a one-field wrapper at offset 0 is still
indistinguishable from a real member** (same table row), so a wrapper must be
refused on evidence about the object, never on score. That is the trap behind
every byte-exact candidate this project has rejected.

**`as -O1` versus `as -O2` changes delay-slot filling, and the harness
defaults to `-O1`.** gas at `-O2` splits a macro — the `lui`+`sw` of a store
to a global — so its second half can fill a branch's delay slot, which `-O1`
leaves unfilled. The Makefile sets the level per TU. `tools/try_match.sh`
defaults to `-O1`, so on an `as -O2` TU **its score is only a lower bound** and
a function that links byte-exact can report short: `func_801CC0F4` reads 7/9 at
`-O1` and is a full match at `-O2`. Pass `AS_OPT=-O2` for such a TU. Check
`grep ASFLAGS_C Makefile` before trusting any score.

**Switch blocks are laid out in source case-label order, not jump-table
order.** Worth ~180 words on `func_80184814`. And a tail shared by the arms
must sit *inside* the then-arm for cross-jumping to absorb the delay-slot
store.

**Two references to a global in one cse extended basic block always merge;
two in opposite arms of an `if`/`else` do not**, unless a reference before the
branch seeds the table. If the ROM repeats a `la` you think should have been
shared, check which arm each reference is in before reaching for a flag.

**`-fno-expensive-optimizations` is not this ROM's flag.** It reproduces
repeated `la`s in a micro test, which is tempting, but it changes 416 lines
inside already-matched functions. Per-TU flag guesses must be checked against
the functions that already match, not just against the one you are working on.

**The first BLK local's address never becomes a pseudo; every later one's
does.** Useful for reading declaration order out of a frame.

### What invalidates a cached global load in gcc 2.7

Microtested one case per function, counting `lw $N,%lo(sym)` occurrences:

| store | kills a cached global scalar load? |
|---|---|
| to a distinct global `s32`/`u8`/`s16`/`f32` | **no** |
| to a global array element, constant or variable index | **no** |
| through a plain pointer (`*p = v`) | **yes** |
| to any address-taken local | **yes** |
| **any QImode store at a varying address** — incl. `p->bytefield = v` | **yes, and it wipes the whole table** |

That last row is the one to remember. `note_mem_written` sets `writes->all`
when `!((MEM_IN_STRUCT_P(x) || GET_CODE(XEXP(x,0)) == PLUS) && GET_MODE(x) != QImode)`
— the `QImode` exemption is there because ANSI lets a `char *` alias anything.
So a single `u8` store through a pointer invalidates cse's *entire* memory
table, struct or not, `PLUS` address or not. The only four things that set
`all` are: that QImode case, a BLKmode store at any address, a
`(mem (scratch))`, and a varying non-struct store at a bare-`REG` address.
Verified by inserting `*(u8 *)m = 3;` into a region and watching all eight
previously-CSE'd loads come back.

This is `true_dependence` plus `fixed_scalar_and_varying_struct_p`: a fixed
scalar at a `SYMBOL_REF` is exempt from a *varying struct* store, and
`memrefs_conflict_p` separates two distinct `SYMBOL_REF`s — but 2.7 has no
`base_alias_check`, so it cannot separate a register- or frame-based address
from a symbol, and a varying **non**-struct store therefore kills the cache.
Use the table before theorising about why a load did or did not survive.

**Only a `CODE_LABEL` ends a cse block in *both* passes.** `cse_end_of_basic_block`
terminates on a `CODE_LABEL`, on `NOTE_INSN_LOOP_END` when `after_loop == 0`,
or on `NOTE_INSN_SETJMP` — and there is no mid-block table flush, since
overrunning `max_qty` calls `abort()` rather than flushing, and `PATHLENGTH`
only caps how many branches a path follows. So wrapping code in `do { } while (0)`
*does* break cse1 and restore CSE'd loads — and then cse2 runs with
`after_loop == 1`, which disables exactly that break, and deletes them again.
A bare `goto L; L:` does not help either: jump.c deletes it before cse1 ever
runs. If you need a block boundary in both passes you need a real label with a
real use, and a conditional jump is followed only when
`LABEL_NUSES(target) == 1` and the insn before the target label is a `BARRIER`.

**`combine_regs` only ever fires for a pseudo confined to one basic block.**
local-alloc owns block-local quantities and only local-alloc combines, so
sharing one local across two `switch` arms silently promotes it to
global-alloc and forfeits every combine in both. On `func_801835F4` a single
`s16` reused for two cases cost an `addiu` in place plus the `lhu`+`sll`/`sra`
load form; splitting it into two locals recovered four words and three register
names at once. `.lreg` says it in one line — a quantity annotated "in block N"
is local-alloc's, one without is global-alloc's. This is the `func_80144AF8`
live-range entry seen from the other side: the same rule, opposite direction.

**`-fcse-skip-blocks` carries cse's table across a block the branch skips, but
only while that block is straight-line.** Two chained conditions put a
conditional jump inside it and the constant is rematerialised. Useful as an
*exclusion*: if the ROM shares a constant in one register across a merge label
and the skipped block is not straight-line, cse cannot be the mechanism, so the
original had a variable.

**cse merges two identical address computations in one basic block
unconditionally**, for every spelling tried, and an intervening `jal` does not
break it — `invalidate_for_call` drops only hard registers. `move_by_pieces`
always calls `copy_addr_to_reg`, and cse's `COST` makes a pseudo strictly
cheaper than a `SYMBOL_REF` under `-G0`. So a ROM that declines to merge two
references in one block had no pseudo at the first reference, which usually
means they are different symbols at one address — and that needs alias
evidence, not a guess.

**Exactly four things leave a conditional branch's delay slot free for the
*backward* scan**, and a single-instruction store or load before the branch is
never one of them — `reorg`'s backward scan always takes it. The four: a
`CODE_LABEL` immediately before the branch (`stop_search_p` with `labels_p`); a
preceding store already consumed by a *preceding call's* slot; a preceding
store that is a two-instruction global macro (`eligible_for_delay` rejects it);
or an empty predecessor. Reusable probes:
`notes/history/nearmiss/probe_reorg_delay_slot{,2}.py`.

**But do not conclude from a trapping insn that the *thread* scan gave up.**
`fill_slots_from_thread`'s loop condition is `(! lose || own_thread)`, and for
a fall-through thread it always owns the thread — so an insn that loses on
`may_trap_p` only sets `lose` and updates `set`/`needed`, and **the scan
continues past it**. A trapping first insn costs you that one insn, not the
search. An earlier version of this file said the opposite, and it was wrong.

**On MIPS an annulled delay slot can only come from the *target* thread.**
`mips.md`'s `define_delay` for `type=branch` is `[eligible, nil, branch_likely]`,
so `ANNUL_IFTRUE_SLOTS` is undefined. A `beql` in cc1's output is therefore
always `INSN_FROM_TARGET_P` — which tells you which side an insn came from
without reading a dump. Read it *after* inversion, since `relax_delay_slots`
flips that bit when it inverts a jump around an unconditional jump. Corollary:
if the ROM has `beql` where you emit `beq` (or vice versa), the question is
whether a register is provably dead at the merge label, not how the arms are
spelled.

**A back edge alone changes delay-slot filling elsewhere in the function.**
The same statements written straight-line rather than in a `for` loop flipped a
fill roughly **900 instructions away** — loop-depth weighting of `REG_N_REFS`
reaching `mark_target_live_regs`. Before blaming a local spelling for a
delay-slot diff, check whether anything nearby became or stopped being a loop.

**`.lreg` prints the hard-register answer, not just the inputs.** Lines read
`;; Register N in M.`, with `$f0 = 32`, `$f2 = 34`, `$f4 = 36`, `$f6 = 38`.
So an FP register question is a two-line lookup rather than a derivation from
the priority formula — look for the assignment before computing anything.

**A construct that *assembles* to a branch need not *be* a branch in the
RTL.** `abs()` is `BUILT_IN_ABS` → `abs:SI` → mips.md's `abssi2`, a **single**
insn of type `multi` whose template is literally
`bltzl %1,1f; subu %0,$0,%0; 1:`. The hand-written `if (dt < 0) dt = -dt;`
emits the same two instructions but is a real `jump_insn` plus `negsi2`, which
**terminates the basic block**. On `func_80143AFC` that one difference
controlled 68 words: with the block split, a numerator could never share a
block with its subtraction, and three sessions read the resulting schedule as a
tie-break problem. **When a schedule diff will not move however you arrange the
statements, check whether the ROM's sequence is one mips.md `multi` template
rather than two insns.** Grep `mips.md` for the mnemonic pair.

Note this cuts against an earlier entry in this file which says `abs()` always
costs a copy and the ROM's in-place negate is explicit source. Both are true
and they are about different things: `expand_abs` does allocate a fresh pseudo
when the target appears in the operand, so the *copy* is real — but the
`bltzl`/`negu` pair itself is one insn either way, and it is the block
structure, not the copy, that decides the surrounding schedule.

**Check the byte-exact siblings in the same TU for the same computation before
inventing a spelling.** `func_80145298` had `func_80143AFC`'s interpolation
idiom, character for character, and had been byte-exact for two sessions while
three agents searched for it. Grep the TU for the ROM's constants and for the
callee names before writing anything.

**Grep the whole tree for a callee's prototype before grinding on registers.**
Ten words of `func_80143AFC` were a lost argument whose correct prototype was
already written down in a different source file.

### sched1: what gcc 2.7's scheduler actually does

Settled against `gcc-2.7.2.x/sched.c` and measured on `cc1-sn0001`. The probe is
`notes/history/nearmiss/probe_sched1_model.py` — **run it before trusting anything
here.**

**Direction.** `priority()` walks **`LOG_LINKS`** — the insns an insn depends
*on* — so it is the longest path from the block **start**, never to the end.
`schedule_block` runs **backwards**: the first insn taken off the ready list is
emitted **last**. An insn is ready when every insn depending on it is scheduled.

**Edge weight** is `insn_cost(producer) - 1`. MIPS `ADJUST_COST` zeroes anti-
and output-dependences, so those weigh **0**; true dependences weigh the
producer's function-unit READY-DELAY minus one: **load 3, xfer 2, fcmp 3,
fadd 4, fmul 7 (SF) / 8 (DF), fdiv 23/36, imul 17, idiv 38, store and plain
arith 1**. A load therefore adds **+2** to every consumer. "Everything is unit
latency so nothing moves" is false on this target.

**`rank_for_schedule` compares, in order:** priority descending; then
**dependence class w.r.t. `last_scheduled_insn`** descending — class 3
(independent, or latency 1) beats class 1 (the last-placed insn truly consumes
this one with latency > 1); class 2 is unreachable on MIPS because
`ADJUST_COST` zeroes anti/output; then `INSN_LUID` descending, which keeps
generation order. **The class test is real and decisive whenever priority
ties** — which is why "the scheduler preserves generation order" is too strong.

**The dominant effect is `adjust_priority`, and it is not a priority
computation at all.** In sched1 only (`reload_completed == 0`), every insn is
passed through `adjust_priority` the instant it becomes ready. REG_DEAD notes
are already stripped, so it reduces to: *if this is a birthing insn, set its
priority to `LAUNCH_PRIORITY` (0x7f000001)*. `birthing_insn_p` is true for
`(set (reg R) …)` when **R is live at that point and `reg_n_sets[R] == 1`**. A
promoted insn goes straight to the head of the ready list and is taken at
once — planted immediately in front of its first consumer, shortening R's live
range. In real blocks this overrides the computed priority entirely, so **when
an insn becomes ready matters far more than what `priority()` says.**

**A fourth comparison exists, and it is not a no-op: `schedule_select`'s
`potential_hazard`.** When the settled model above was written, `schedule_select`
was inspected and judged "a no-op for the memory unit (multiplicity 1,
issue-delay 0)". A later trace contradicts that, so treat the following as the
stronger evidence — it is an observation, where the no-op call was an inference:

On MIPS every memory-unit insn (load, store, xfer) returns non-zero
`potential_hazard` and every unit-less insn (integer arith, `li`) returns 0, and
`schedule_select` prefers the **greater** hazard within a same-priority run.
`x.i.sched` shows it directly — `ready list at T-2: … 159 (1), now 159 156 …`
followed by `insn 156 has a greater potential hazard`: the `li` sorts first in
the ready list and still loses to every store, at every step, so it ends up
emitted at the **block head**.

**The hard exclusion that follows:** a constant load can never be the last insn
of a block that still has an unscheduled store — unless `adjust_priority`
promotes it, which requires `reg_n_sets == 1`. If you are trying to move a `li`
down a block past a store, stop; it cannot go there.

**CORRECTED. This entry used to say stores never reorder among themselves,
because `sched_analyze_insn` creates the dependence "with no aliasing test at
all". That is wrong — BOTH loops in the store path are gated by an aliasing
test**, checked against `gcc-2.7.2.3/sched.c` around line 1760:

    pending reads  ->  if (anti_dependence   (pending_mem, dest))  REG_DEP_ANTI
    pending writes ->  if (output_dependence (pending_mem, dest))  REG_DEP_OUTPUT

So **stores to provably distinct addresses reorder freely**, and two stores to
different `SYMBOL_REF`s are exactly that case. The old reading held only where
the stores may alias — through one base register, or into one object.

The corrected rule is a better tool than the wrong one was. When the ROM's
store order is **unreachable from any statement order you can write**, that is
evidence the globals involved SHARE AN OBJECT, because only then does the
scheduler have to keep them ordered. Six source orderings failed on
`func_801B1344`; merging `0x8029F46C..0x8029F487` into one struct fixed it, and
the same merge at `0x8029F5C4` — forced independently by `func_801B13CC` —
retro-fixed `func_801B3CA8` from 40/46 to 46/46. Store order is a probe for
aggregate membership, not a free readout of statement order.

Two further mechanism details, measured independently by a second agent:
`memrefs_conflict_p` proves non-overlap for two MEMs that are **the same base
register plus different constant offsets**, so a run of stores through one
struct pointer at distinct offsets carries no dependencies at all. And the
unconditional behaviour my original entry described does exist, but only as a
fallback: a block with more than 32 pending memory refs makes
`sched_analyze_insn` call `flush_pending_lists`, after which every dependency
is created without a test (`sched.c:1740`). So the old rule was a description
of the overflow path, generalised to everything.

`func_80194754` is the worked counter-example: three stores at +0x58, +0x60,
+0x5C are EMITTED 0x5C, 0x58, 0x60, and only the source order 0x58, 0x60, 0x5C
reaches 93/93. All six permutations were measured (93, 89, 89, 89, 86, 86), so
the ROM does discriminate between source orders — it just does not hand them
to you unchanged. **Read the emitted store order as a hypothesis, not a
readout.**

Where the stores DO alias the old consequence still holds: on `func_801857D4`,
two stores through `plat->unk2C` really do pin
`D_80297C12 = D_80297C12 + 1;` between them.

**sched2** disables the promotion (`birthing_insn_p` returns 0 post-reload) and
its `INSN_LUID`s are **sched1's output order**. That is how the passes compose:
sched1 decides, sched2's LUID tie-break preserves.

**Practical consequences.**

- Two loads of pooled constants in one block can come out in either order with
  no change to the dependence graph, because their *readiness times* differ: a
  value consumed inside the block waits for its consumers plus the load's own
  3-cycle queue delay, while a value only live-out waits only for the
  anti-dependence from the next call — and backwards, the call is reached first.
- **`reg_n_sets` is a source-visible lever.** Assigning a local a second time
  *anywhere in the function* suppresses its promotion and can flip a whole
  group's emitted order. Probe case 2 shows the same block, same graph, same
  statement order, flipped by a later unrelated assignment.
- Statement order still controls the **priority-1 tail group**, which sched1
  empties in descending LUID and therefore emits in generation order. That is
  where "moving a statement moves the insn" is true; elsewhere it is not.

**Read `x.i.sched`, do not reason about it.** `cc1 -da` writes
`schedule_block`'s full trace into the dump header: per-insn
`priority = N, ref_count = M`, then a `ready list at T-k: …, now …` line per
step showing the list before and after `rank_for_schedule`. **T-1 is the last
insn of the emitted block; T-max is the first.** A priority printed as
`7f000001` is a promotion; `7ffffxxx` is `TAIL_PRIORITY - i`, pinned at the
block end. `x.i.sched2` carries the same trace for the post-reload pass. This
turns a scheduler diff from an argument into a lookup.

**What this cost.** Four incompatible statements of this model were in circulation
before it was settled, one function was retired on the backwards version, and a
second was declared intractable partly on it. If a verdict in this file rests on
scheduling, check it against the trace.

### More expression-level levers

**`abs()` always costs a copy, so the ROM's in-place negate is explicit
source.** cc1 expands `ABS_EXPR` as `t = x; if (t >= 0) goto L; t = -t; L:`,
and `expand_abs` deliberately allocates a fresh pseudo whenever the target is
mentioned in the operand — so `(f32)abs(dt)` emits
`bgez` / `addu $v0,$a0,$zero` / `negu`. The ROM's `bltzl $v0,+1` / `negu` is
`if (dt < 0) { dt = -dt; }` written out. Do **not** "improve" that to
`(dt < 0 ? -dt : dt)`: on `func_80143AFC` the ternary scores 119/1023 against
605 for the statement form.

**Fold reaches through a pointer-to-integer cast to associate constants.**
`(u32)(p + i*K + C) - C2` folds to `p + i*K + (C-C2)`; `(u32)(p + (i*K + C)) - C2`
does not. On MIPS that is `sll` / `addu base` / `addu <folded>` versus
`sll` / `addiu C` / `addu base` / `lui` / `subu`. Parenthesising the scaled
index buries the constant inside a non-constant operand where fold cannot
reach it.

**Fold hoists an integer literal out of whichever operand carries it, onto the
other operand.** So `(a - i) + (b - 1)` is emitted as `(a - i - 1) + b` — one
`addu`, reusing a cse'd `a - i - 1` if the surrounding condition already
computed it — and `a - i + b - 1` as `((a - i) + b) - 1`. Six spellings were
swept on `func_801857D4` (`(a-i)+(b-1)`, `a-i+b-1`, `(b-1)+(a-i)`, `b-1+a-i`,
and both branch senses) and **no single expression produces `b - 1` first**.
Use it as an exclusion: if the ROM computes `b - 1` into a register and only
then adds, the `- 1` was a *separate statement* in the original, not part of
the expression. Two words on `func_801857D4`, left unfixed because inventing a
temp for two words is the construct the contract rejects.

**Fold distributes a binary operator over a `COND_EXPR`, wrapping the other
operand in a `SAVE_EXPR`.** The ROM signature is unmistakable and no other
construct produces it: **one** load of the shared operand *before* the branch
and the operation duplicated in **both** arms. An `if`/`else` over two
assignment statements loads the operand inside each arm; a float-typed ternary
(`c ? (f32)i : (f32)t`) operates once after the merge. Only the plain
`shared * (c ? i : t)` gives the ROM's shape, because fold rewrites it to
`c ? shared'*i : shared'*t` with `shared'` a SAVE_EXPR evaluated once. This is
the same machinery as the `simple_operand_p` distribution that turns
`TRUTH_ANDIF` into `TRUTH_AND`. Found on `func_801857D4`'s
`plat->unk2C->unk28 = sp18[3] + sp18[6] * (t >= i ? i : t);`; the unary rule
(`(f32)(c ? i : t)` -> `c ? (f32)i : (f32)t`) always applies and is what
duplicates the `cvt.s.w`.

**A chained assignment `a = b = c = K` is not free.** It gives the chain head
`c` an extra reference, which can move it several places up global-alloc's
priority order and rotate a whole group of callee-saved registers. Three
separate assignments are the same length but a different allocation. Read
this together with the two entries above on chained assignment: the chain is
right for the *store order* and for keeping one base register, and still
wrong if the ROM's register assignment says the original wrote it out.

### Reading the audio libraries

**Before anything else: these objects need `--sdk`.** They were assembled by a
different assembler from the game's own code — no coprocessor-hazard nops,
real `sdc1`/`ldc1`, and `li.s` expanded inline instead of pooled. Build with
`FIXUPFLAGS := --sdk` and score with `SDK=1`. A score taken without it is not a
conservative lower bound, it is noise: one function reads 32/813 without and
652/813 with. The boundary is sharp — everything above `0x801BF918` is library,
everything below `0x801BB6A0` is game code, and nothing mixes.


**cc1 pools FP constants per function, not per file.** `synthesizer.c`'s run
carries the same 1e6/0.5 pair *twice*, once for each of two functions, and
`reverb.c`'s carries 1.0 three times. **Duplicated constants inside one rodata
run are not evidence of two objects** — do not use them that way when arguing
a boundary.

**`lhu x,0x02(b)` and `lbu x,0x2F(b)` are narrowed masked loads of 32-bit
fields at +0x00 and +0x2C, not `u16`/`u8` fields.** gcc picks the big-endian
low half or low byte for `x & 0xFFFF` / `x & 0xFF`. Proven by a
`sw $zero,0x2C(b)` writing all four bytes of the same field. This is what the
audio ABI's field-packing macros produce and it recurs throughout libaudio —
typing those as narrow fields will mis-size every struct in the file.

**gcc 2.7 emits a branch to the fall-through with an annulled delay slot from a
plain one-case switch.** `beql $a1,$v0,+1` guarding a single store needs no
source trickery; do not go looking for a construct to explain it.

**Published SDK signatures are a guide — but check them against *source*, not
against prose or your own expectation.** This entry previously claimed that
this ROM's `sprawdma.c` had its direction test *inverted* relative to the
documented `__osSpRawStartDma`, with `direction == 0` selecting `SP_WR_LEN`
rather than `SP_RD_LEN`. **That was wrong.** libreultra's actual source does
exactly what this ROM does:

    if (direction == OS_READ)
        IO_WRITE(SP_WR_LEN_REG, size - 1);

`OS_READ` is 0, and writing the SP's *write*-length register is how you make
the RSP read. The claim came from comparing against a mental model of what
`OS_READ` ought to mean. Nothing was inverted, and an agent nearly wrote the
wrong branch layout to "correct" it.

**There is a matching decompilation of libultra**, `n64decomp/libreultra`,
whose `src/io/` carries the same filenames this ROM's assert strings give.
Consult it before reasoning about any SDK object. Where it and the ROM
disagree, the ROM wins and the difference gets documented — but on the four
`libultra/io` objects checked here there was **no structural difference at
all**, only that Glover linked an assert-enabled build where libreultra
decompiled an NDEBUG one.

**A free-list pop needs the long spelling.**
`ALLink *node = NULL; if (h != NULL) { node = h; … } return node;` gives the
ROM's 11 instructions; `node = h; if (node)` keeps one pseudo and comes out 10.

**Caching a field in a local versus respelling it decides the whole register
assignment, and it cuts both ways.** `func_801CB5DC` went 3/108 → 102/108
purely from writing `f = drvr->outputFilter;` once instead of at three use
sites. But `func_801CAC4C` needs `r->base` *respelled* at each use, because an
intervening call invalidates cse. Decide it from whether a call sits between
the uses, not by trying both. Related: a function-scope local passed as a
call's first argument will win `$a0` away from the parameter.

## Facts proved this round (each by exclusion, not by score)

**A struct member is pinned behind a varying struct store where a bare scalar
is not.** `true_dependence`'s exemption requires `!MEM_IN_STRUCT_P(x) &&
!varying(x)` **on the load**. So a fixed non-struct load floats above a varying
struct store, and the same address spelled as a member does not. Control,
which is what makes this usable: a `u32 *` store at a bare REG address pins the
load; one at REG+4 does not. This is the mechanism behind the member-vs-scalar
entry above, and it is worth 5 words on `D_801ED403` — which is therefore the
`.enable` member of a `Fog`, not a scalar, in any TU that schedules it against
pointer stores.

**`x--` and `x = x - 1` differ in giv ACCOUNTING, not instruction count.** `--`
records no second DEST_ADDR giv, so `combine_givs` bases the store on a
different giv and a reference count moves between allocnos, flipping the
outcome of global-alloc's `floor_log2(R)*R*size/L`. 8 words from one edit.

**Every local at function scope suppresses sched1's `adjust_priority`
promotion of the assignment insn.** Worth 31 words in `func_80189224`. Related:
`adjust_priority`/`birthing_insn_p` promotes single-assignment pseudos to
`LAUNCH_PRIORITY` 0x7f000001, and `reg_n_sets[R] == 1` is the source-visible
lever for it.

**Order of first use breaks saved-register ties.** In the libaudio `syn*`
setters, `drvr` and the payload have one use each; the allocation ties, and the
tie breaks on which is mentioned first. Writing the parameter-fill block in the
obvious order (type, payload, next, delta) gives 35 instructions against a
36-instruction target and 10/36; moving the `delta` line — the only expression
mentioning `drvr` — to the top gives 36/36. The same one-line move took all
five matching siblings from short-and-wrong to byte-exact.

**Signedness of a mask decides whether a bit test becomes a shift.**
`(1 << 31)` is an `int`, so `INT_MIN`; against a signed value the mask stays
negative, `integer_pow2p` reads its sign-extended high word and says "not a
power of two", `do_store_flag`'s bit-test-to-shift shortcut never fires, and
combine folds the surviving `(and x signbit) != 0` into `x < 0` — an `slti`
where the ROM has an `srl`. Spell it `0x80000000`. The two reference
decompilations disagree with each other on exactly this header line; the ROM
picks the shift.

**A double constant used more than once is not kept in an FP register.** In
`gu/lookat.c` the reused 1.0 lives in the GPR pair `$s6/$s7` and is
re-materialised with two `mtc1`s at each use, while the once-used -1.0 is a
plain `ldc1`.

**Reciprocal square roots are computed in double.** `-1.0 / sqrtf(...)` with no
`f` suffix; `-1.0f` gives one `div.s` and loses four instructions per
normalisation.

**A double-width intermediate must be spelled back down to `f32`.** Splitting
`val -= RANGE/2; return d->rsgain * val;` gives `cvt.s.d` + `mul.s`; folding it
into one expression keeps everything in double and costs four words.

**One source store can be two ROM stores.** `d->rsval = cond ? a : b` puts one
`swc1` per arm into two different branches' delay slots.

**`x * 2.0` on doubles lowers to `add.d x,x,x`** — and not for want of a pool
entry, since the same file pools a real 2.0 later.

**cc1-sn0001 emits an explicitly zero-initialised static as `.data`/`.byte 0`,
not `.bss`.** Which is why some statics are carveable as ordinary `.data` and
others are not.

## Hoisting a constant: loop.c's arithmetic, and what it proves about the source

**A loop-invariant constant sitting in a callee-saved register means the
original source had a local.** `func_8011BDE0` compares against `$s3`, loaded
with 1 in the loop preheader and paid for with a `sw`/`lw` pair in the frame.
No compiler spends a callee-saved register plus a save/restore on a bare
comparison literal, and `-dl` says why. loop.c moves a movable when

    threshold * savings * lifetime >= insn_count

with `savings = n_times_set` (a `bcopy` of it -- the count of SETS, not uses)
and `threshold = (loop_has_call ? 1 : 2) * (1 + n_non_fixed_regs)`. The dump
prints the inputs directly, so the bar is measurable rather than guessed:

    Insn 324: regno 169 (life 1), move-insn savings 1 not desirable
    Insn 313: regno 165 (life 87), savings 1  moved to 777
    Insn 360: regno 174 (life 2), savings 2   moved to 779

With `insn_count` 109 and two moved cases at products 87 and 4 against one
refused at 1, `threshold` is pinned to [28, 109). Written `kind == 1` the
constant is materialised immediately before the compare, gets life 1, and can
never clear the bar; a local assigned a few statements earlier gives it life 4,
which does. **The exclusion is what makes this a rule-2 pass and not a lever**:
plain `kind == 1`, a `switch`, and an `s16 kind` all fail to emit `$s3` at all.
What is recovered is that a local existed and held the value; its name is not.

**Preheader order is the order of the moved sets in the body, then sched1.**
The `moved to <luid>` numbers are monotonic, so movables land in the preheader
in the order loop.c walked them -- which is the order of their *sets*, not of
their uses. sched1 then hoists the loads over the ALU ops, so a `li.s` moves
ahead of an `addiu $reg,$sp,K` that preceded it. To place a hoisted value at
position N, read `.cse` to find where the neighbouring movables are actually
created and put the set between them. Locating them by eye fails: the
`(plus fp K)` pseudo for `&local` is created by the **struct copy** that writes
the local, not by the later call that passes its address.

**loop.c will not hoist a user variable's set from inside a conditional.**
Moving `one = 1;` into either arm of the `if` left it in the loop (and cost a
word); movable *temps* inside the same arm still move. The set has to sit in
the unconditionally-executed part of the body.

**`mfc1 $aN,$fM` feeding an integer argument register means that parameter is
`f32`.** The value is the hoisted `0.0f` pseudo being handed to an o32 integer
arg slot. The same argument in the other arm of the `if` emitted
`move $a2,$zero` -- a separate, unhoisted `const_double` that folds. That
asymmetry is a prototype signal, not a scheduling accident; here it was
confirmed by the already-matching definition in `src/game/landload.c`, which
declares the third parameter `f32`. A stale local prototype in a candidate file
is worth re-checking against the TU that defines the callee.

**A value that must outlive a call needs a variable; one that need not should
be a direct field re-read.** The first loop keeps `kind` in `$s0` across
`func_8013FCDC`, so a local is required. The second loop re-loads `unk06C` into
`$v0` before each of its two tests -- a variable there would have survived in a
callee-saved register and mismatched. Same field, opposite spelling, decided by
whether a call sits in between.

**A shift-tolerant diff is what makes a length error diagnosable.** After the
first missing word the flat score collapses (185/355 while 350/355 instructions
were actually correct) and reports only *where the first error is*. An LCS over
a key of (opcode, registers) -- immediates and jump targets masked on both
sides, so relocation placeholders compare equal -- aligns across the gap and
prints the handful of genuine differences. Masking only one side's relocations
desynchronises the alignment and produces garbage.

## Rodata ownership: the governing constraint

One object file gets exactly one contiguous `.rodata` block, so a C file can
own only one contiguous run of the ROM's read-only data. Two regimes:

**TU owns no .rodata block** (the common case so far). The object must emit
zero bytes of .rodata. Every string, float and double is referenced as an
`extern` symbol; a literal allocates a constant-pool entry with nowhere to
live. Check with `objdump -h` -- do not trust the match score alone.

**TU owns a .rodata block.** Then the C must emit its literals itself, in the
ROM's order, and the block's start and end must be respected. A jump table
forces this regime: a switch generates a table into the TU's own rodata, so a
function with a switch cannot be decompiled until its TU owns a block.

Finding a TU's extent: map the rodata symbols each function references, then
grow the function set until nothing outside it references anything inside its
rodata range. That converges in one or two rounds and gives a boundary derived
from the data rather than guessed.

Two tells that a block belongs to the period assembler rather than to cc1:
constants at 4-byte-aligned addresses (cc1 always 8-aligns a double in its
pool), and several undeduplicated copies of the same value. Both mean the
original source wrote plain literals and the assembler pooled them in
first-use order. fixup_asm now reproduces that pooling, so in a file that owns
a block those constants are written as ordinary C literals -- `1.0f`, `0.82`.
Never as `extern`s, and never as a `const` global either: making the constant a
MEM instead of a CONST_DOUBLE changes its allocno priority and moves it to a
different callee-saved FP register.

Ordering inside an owned block is decided by the order of units in the .c, and
the .c must list them ascending by rodata address. Three kinds of unit carry
bytes: a function pragma carries the rodata splat migrated into its .s, a
standalone `D_*.s` pragma carries a literal splat could not attribute to one
function, and a decompiled C function carries whatever cc1 pools for it --
its strings and jump table in a `.rdata` chunk just ahead of its `.ent`, then
its floating constants. Splat decides the first two; two knobs in
linker_scripts/symbol_addrs.txt adjust it when it decides wrong:

* `function_owner:func_XXXXXXXX` forces a literal shared by two functions into
  that function's chunk. Without it splat emits it standalone, which lands it
  after the owning function's whole chunk instead of in the middle of it.
* `force_not_migration:True` keeps a literal out of a function's chunk. Needed
  when the owning function is already C and refers to the literal as an
  `extern` -- otherwise the bytes vanish with the pragma.

For a decompiled function containing a `switch`, cc1's `.rdata` chunk order
is: strings first (ahead of the `.ent`), then the pooled `li.s` constants and
the jump table interleaved in .s-stream order -- a float whose load precedes
the switch lands ahead of the table, floats after it land behind. Verifying
the pool from an isolated object can show a spurious 4-byte pad before the
table's `.align 3`; in the real full-TU section context the block base makes
the alignment free and the pad disappears. Judge padding only from the linked
section, never from a standalone object.

## Traps found this round

**splat drops an unreachable epilogue with no warning.** `__osDevMgrMain` ends
in an infinite `j`, so cc1's register-restore tail is unreferenced and
unlabelled, and the object came out 0x24 short until it was declared:
`func_801D1774 = 0x801D1774; // type:func size:0x24`. The same shape is why
`func_801CEDB0` needs no name of its own — it is `viMgrMain`'s unreachable
epilogue, and matching `viMgrMain` in C reproduces it.

**A `data` subsegment's LENGTH is rounded down to whole words.** 15 bytes from
0xF56F1 became 12 and shifted everything above it by 3, silently. `type:u8`
does not help.

**splat prints `Error:` and still exits 0.** "Unable to determine a segment for
osRomBase" is printed on every split and is benign — but it means grepping the
split log for "Error" cannot be the standing check. splat's own suggested fix
(`absolute:True`) BREAKS THE LINK, because this build relies on splat emitting
that symbol into `undefined_syms_auto.txt`. By contrast "segments out of order"
DOES exit nonzero. So: check the exit status, and check that every GLOBAL_ASM
pragma still has its `.s`.

**A lone zero word before a boundary may be a delay slot, not padding.** `jr
$ra` plus its nop is the ordinary tail of a leaf function and looks identical
to one word of padding. `tools/check_boundaries.py` now reports these as SLOT
rather than PAD; twelve boundaries moved from proof to bet when that was fixed,
and every one of them was preceded by `03E00008`. **A one-word pad is not a
proof.**

**An `.align` is content, not an attribute.** `SUBALIGN(1)` overrides what a
section *declares*; it cannot touch fill bytes gas has already laid in. A
trailing `.align 4` emits the byte — which is what `fixup_asm --pad-rodata16`
/ `--pad-data16` do, and what finally landed `__osSiRawStartDma` without
needing a splat change.

**When merging two branches that both edit `glover.yaml`, merge by ADDRESS.** A
union of the two sides concatenates them and leaves entries out of order, which
splat rejects. Group each entry with its preceding comment block and sort.

## Method: derive from the ROM, do not transcribe the references

The reference decompilations (`decompals/ultralib` and
`n64decomp/libreultra`) are a **fact-checking oracle**, not a
source to copy: use them to confirm a field offset, a symbol name, or whether a
reading of the control flow is right. Those files carry explicit SGI
proprietary notices, and none of their banners, comment prose or bodies should
enter this tree. Derive each body from the ROM disassembly using this project's
own recovered names and types.

This is policy, and it also pays. Two agents reached it independently, and one
of them found six transposed region-map rows precisely because it was reading
ROM evidence — each `syn*` setter stores its message type as an immediate,
`addiu $v0,$zero,N; sh $v0,0x8` — that nobody copying a reference would have
had reason to look at.

Where the ROM and a reference disagree, the ROM wins and the disagreement gets
recorded rather than smoothed over.

## Verification, and what the harness cannot see

`tools/try_match.sh` assembles but never links. Undefined symbols therefore
appear as relocations and a function can report FULL MATCH while being
unlinkable. Two real cases: `sqrtf()`, which cc1 expands to an inline `sqrt.s`
plus a NaN-path `jal sqrtf`, and a 64-bit divide lowered to `__udivdi3`.
Both are emitted by the compiler under names the ROM's own disassembly does
not use, and both needed an alias in linker_scripts/hardcoded_syms.txt.

If your C uses sqrtf, fmodf, or 64-bit division or modulo, say so explicitly
when reporting. The only authority on correctness is `make verify` reporting
byte-for-byte against the base ROM.


## What closed the "unreachable" functions (2026-12-07)

Sixty-one of the 62 functions that were still pragmas landed in one session,
and twelve more that had no source file, among them every function this
project had recorded as out of reach of C. None needed a new fact about the
compiler that was not already in gcc 2.7.2.3's source; each needed a different
SOURCE from the one the candidate assumed. The mechanisms, with the site whose
comment has the measurement:

- **Inline expansion: a body of an earlier function repeated inside a later one
  is a plain call in the source.** `src/game/maths.c` is built `-O3`
  (`-finline-functions`): every small function defined earlier in the file is
  expanded at each use, and the object's only real `jal`s into itself go to
  functions defined after their caller or over the size limit. Four near-misses
  there, and `func_801835F4` (61 hand-written stream reads and a re-invented
  model set-up, 1131 -> 1153 of 1160 from that alone), were hand-expanded copies.
  An expansion brings its own pseudos and statement order, so a hand copy sits
  a few words off in register names. A dead-looking store in the ROM (three
  components written to a vector nothing reads, `func_8018BFA4`) is the trace
  of one. `tools/intra_object_calls.py` lists an object's calls
  into itself; `tools/o3check.py` compares an object at `-O2` and
  `-O3`.
- **A block at the end of BOTH arms of an if/else, not once behind it.**
  `func_80143AFC`'s "14 instructions unreachable from cse.c" were a display-list
  command written in both arms. Through cse, loop and sched there are two
  copies, each ending at the join label, so everything behind starts with an
  empty cse table; cross-jumping merges the identical tails after reload and
  the label goes with them, which is why the ROM shows no trace of it. Count
  the loads in the `.rtl` and `.jump2` dumps, not in the ROM.
- **Where the unconditional jumps are.** `func_8014308C`'s `beql` (the old "one
  bit"): reorg's `mark_target_live_regs` is overruled only by an unconditional
  jump on the path, so an else arm that leaves with `continue`, with the work
  standing BEHIND the if/else, gives `beql` where the work inside the arm gives
  `beqz`. `func_801857D4` and `func_801835F4`: one `return` behind an `if`
  block, not an early `return`, changes which return tail jump2 picks and with
  it the annul bit of far branches. `notes/history/ALLC_MID2_NOTES.md`,
  `notes/history/allc-8018_NOTES.md`.
- **`fold` runs before any RTL exists.** `func_80110598`: `fold` distributes `+`
  over a conditional operand through a `SAVE_EXPR`, so
  `a + 2 + (a ? (b == c) : 0)` gives a multiply in each arm on different
  registers and a value held across the test, and `&&` does not. Where a note
  says "cse cannot produce this", look at the first insns of the `.rtl` dump.
- **Macros evaluate their argument in each arm, and `&obj.member` is a sum.**
  Clamps closed as `MIN()`/`MAX()` written inside the expression
  (`func_801857D4`, `func_801A76CC`, `func_801ACDFC`, `func_80133BD0`). In this
  front end `&obj.member` is a PLUS_EXPR, so `(&obj.vec)->y` is not folded back
  to the member: a macro taking a vector's address (`VSCALE`, `VSUB`, `VADD`,
  `VCOPY` in `include/structs.h`) forms that address once per statement, stores
  through it and loads symbolically (`func_801AEE04`'s speed clamp);
  `(&a->b[i])->x` likewise puts the scaled index first where `a->b[i].x` puts
  the base first (`func_8015E0A0`).
- **What a store goes through decides what sched may lift over it.** A load
  pinned behind `*arg0 = 6` through `s32 *` is free when the store is a member
  store through a record pointer (`MenuInput`, proved by respelling every other
  handler byte-neutrally). The same family: two adjacent pointers that behave
  as an array of two (`D_8028FBB0`, `D_802902D0`).
- **cse's `make_regs_eqv` has a clause the earlier notes left out.** A copy
  survives when the new register's FIRST reference lies before the path being
  scanned (`func_80162FF8`, `Plane *p = NULL;`). Register-name residues with
  everything else exact are worth reading against that rule.
- **loop.c's `move_movables` takes 3 off its threshold per invariant it moves.**
  So whether a constant is hoisted depends on what was moved ahead of it, not
  only on the loop's size; an invariant moved and then deleted by flow still
  cost its 3 (`func_801A7B8C`, `func_8014308C`, `func_801ACDFC`).
- **Rodata ownership first.** `func_8015739C` and the four of `maths.c`
  could not match while their object's literals came from a pragma's `.s`;
  with the run owned, plain literals at the use sites gave the ROM's pool.
- **The assembler layer was three nops and a label.** `func_8014B8F8`'s two
  bytes and the nops of six functions were the period assembler, not cc1:
  passes 0c and 0d and rule 10 of `tools/fixup_asm.py`.
- **A wrong expression read back off two instructions** produced the "SDK
  compiler gap" (above, retracted).
