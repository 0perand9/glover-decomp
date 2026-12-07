# feat/allc-8018: what landed, what it rests on, what is left

Scope: the parser objects, `code_80188F90` .. `code_8019A990`, and the four
functions that sat in `asm/main1e.s`. Every commit was made after a linked
`make verify` reported the ROM byte-for-byte; the yaml changes were verified
from an empty `asm/` and `build/`.

## Data pragmas: 40 of 40 gone

| what | how |
|---|---|
| rcsid pairs of `code_80188F90`, `code_8018A9D0`, `code_8018B310`, `code_8018E380`, `code_8018E660` | two `#ident` lines |
| `func_80181B4C`'s BMP header and seven strings (`code_80180A80`) | the header is a local `u8 hdr[0x36] = {...}` (cc1 writes the image ahead of the function's strings), the strings are literals |
| seventeen strings and a `1.0f` in `code_80182090` | literals at the use sites; cc1 keeps one copy per file, in the chunk of the first function that names it |
| trailing zero pads of runs 34, 35, 36, 39 | `--pad-rodata16` per object in the Makefile (two of them were `asm()` statements in the `.c`) |
| the head blobs of runs 35 and 41 (pair + model names) | the names are the strings of a file-scope `char *[]` initialiser, so the two tables are defined in C (below) |
| the debris words behind runs 41, 42, 43 | `rodata` fillers `main_rdata2c_r41z/r42z/r43z`; they are the original linker's unzeroed fill and no C expresses them |

The last one, `D_801090B8` ("Plat_Spin"), went with `func_801857D4`: that
function's assembly was what still needed the symbol. `D_801090D0` and
`D_80109100` became literals at the same time; `include/variables.h` still
declares `D_801090D0`, which no object defines or uses any more.

### The two model-name tables

`D_801EFD08[15]` (power-ups, indexed by code_8018B310) and `D_801F00A8[59]`
(enemies) are `.data`, and their strings sit directly behind an rcsid pair in
REVERSE table order with duplicates shared. That is cc1's order for the
strings of one initialiser (measured: a five-entry table gives `$LC3, $LC2,
$LC1, $LC0`), and it names the owner: run 35 for the first, run 41 for the
second. Each is a `.data` subsegment of its object with `data` fillers either
side (`main_data_r18b`, `main_data_r18c`); the chain is the one
`notes/STITCH_FREE.md` describes. Only the tables are claimed. Two names for
the inside of `D_801F00A8` that other files declare as globals of their own
are offsets from the definition in `hardcoded_syms.txt`.

## main1e: the profiler

`func_80180370`, `func_801804A0`, `func_80180534`, `func_80180644` are the
tail of `code_801802E0`'s object, which also gets rcsid run 33 (a pair with no
literals behind it). The derivation is in the yaml comment at the segment:
FILL at both ends, exactly one pair between runs 32 and 34, the two profiler
tables referenced by these five functions only, one optimisation level.
`main1e` is now the 4-byte `_fin` record alone.

## Functions

| function | result | what decided it |
|---|---|---|
| `func_80189908` | 84/84 | the clamp is `n->uv[i] += cond ? a : b`: fold distributes the `+` over the `?:` (one load ahead of the inner branch, the add in both arms) and the compound assignment takes the lvalue's address per outer arm (the two `addu $v0,$s1,$zero`). No pointer variable. |
| `func_8018BFA4` | 366/366 | one float scratch for the three size computations; the player's position through a pointer set at the top of the second loop's body (x on a hoisted register, y and z by address) |
| `func_8018B650` | 597/597 | the vector difference is a static inline with constant arguments (every component read by its own address, no base register); the player's radius read ahead of the comparison; five reads of unassigned locals the ROM itself performs |
| `func_801857D4` | 787/787 | carried as "closed at 762/787". The two clamps are `MIN(a, b) ((a) > (b) ? (b) : (a))` INSIDE their expressions (that was the "hoisted load": the lvalue and the multiplier are evaluated ahead of the macro's argument), and the third opcode is an `if` block with `return 0` behind it instead of an early `if (arg0 != 0x8F) return 0;` (that was the "unfilled delay slot": only the annul bit of two loop branches) |
| the four profiler functions | 76, 37, 68, 270 | `max = 0xFFFFFFFF` is a variable (register subtraction in the loop, set in the entry block); `x`, `y`, `y2` are variables assigned after the scale lines |

Two things from these that generalise:

* **A constant address read "by its own symbol" three times in a row, with no
  base register, is an inlined pointer parameter.** Member spelling
  (`obj.pos.x`, `.y`, `.z`) makes cse share one base pseudo through
  `use_related_value`, and loop.c then hoists it. A real pointer variable
  whose value cse knows gives x through the register and y/z by symbol
  (`find_best_addr` folds `reg + 4` but leaves a bare `reg`). Only integrate's
  constant substitution gives all three by symbol. `func_8018BFA4` is the
  second shape and `func_8018B650` the third, in one file.
* **`0xFFFFFFFF - x` shows whether the constant was a variable.** As a literal
  fold reassociates `(C - a) + b` to `(b - 1) - a`. In a variable set in the
  same block cse folds it to `nor`; in a variable set in another block it is a
  register subtraction.

## Not done

`func_8018C700` (839), `func_8018D39C` (632), `func_8018E9AC` (1416),
`func_8018FF50` (1132): not started. `func_8018D39C` and `func_8018C700` are
switches over the power-up kind with a jump table each, and they touch a
dozen objects at 0x8029F438..0x8029FA5C that no file declares yet; whoever
takes them should settle those declarations first.

`func_801835F4` (1131/1160) and `func_80191284` (124/134 LCS): no new
measurement this session; the candidates and diagnoses in `notes/nearmiss/`
stand as they were. `func_801857D4`'s closure says how to read them: its
"cannot be reached from C" verdict rested on a statement split in two and on
where a `return` stood, and both residuals looked like scheduling.
`HANDOFF.md`'s "Closed questions" entry for it is now wrong (that file is not
in this branch's commit paths).

One observation on `func_80191284` that the near-miss file does not have: the
ROM's `T = X` / `S = T` copies behind the allocation call are where sched1
would put integrate's two argument copies (they are register copies of
pseudos, free to move across the call, and a birthing insn is planted in
front of its first consumer), so their position says nothing about where they
were generated; what is unexplained is only that cse did not fold the chain.

One observation on `func_801835F4`, from scoring the stored candidate once
(1161 built against 1160, 1131 LCS) and not followed up: the largest group of
residual words is `addiu $a0,$sp,0x38` / `addiu $a2,$sp,0x38` /
`addiu $a1,$sp,0x38` formed afresh at each use in the ROM (0x801836AC,
0x801836F4, 0x801841C8, 0x801841E8) where the candidate holds the address in
`$s0`. `tools/MATCHING_GUIDE.md` ("A local's address becomes a pseudo iff the
local is NOT at frame-vars offset 0") reads that as: the buffer at
0x38($sp) is the FIRST local of the frame in the original, i.e. everything
below it is outgoing-argument area. The candidate has locals below it. Check
the widest call's argument list before anything else.
