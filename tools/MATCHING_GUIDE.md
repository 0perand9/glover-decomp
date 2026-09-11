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

* **Avoid emitting `.rodata`.** A `switch` produces a jump table and FP constants
  may be pooled; both land in `.rodata`, which duplicates data already present in
  the ROM and shifts everything after it. If your function needs a jump table,
  say so in your report -- an if/else chain is usually matchable instead, and if
  not, the function must wait for infrastructure.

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

Five rewrites bridge GNU as to the period SN assembler. Each was verified by
counting the pattern across the ROM's .text before being adopted, and the full
build is re-verified after any change:

| rewrite | ROM evidence |
|---|---|
| `move` -> `addu` | 8730 addu-form vs 360 or-form |
| FP compare -> insert hazard nop | 2025 with nop, 0 without |
| `sym($reg)` -> use `$at` as scratch | confirmed by disassembly both ways |
| `div`/`divu` -> explicit check expansion | 81 div-then-branch, 0 branch-then-div |
| bare-symbol load/store -> explicit `lui`+op | 14 mflo->mult pairs, all 2 apart |

If a function is stuck and the difference is a *register choice* or an *extra
nop* rather than different instructions, suspect this layer rather than the C.
Say so in your report and describe the rule; do not edit tools/ yourself.

Note the last rule has a trap worth remembering: a **load** may use its
destination register as the address scratch, but a **store** may not, because
that register holds the value being stored. Stores must use `$at`.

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
