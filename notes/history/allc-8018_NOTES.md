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

## Second round: the six function pragmas

| function | state |
|---|---|
| `func_8018FF50` (1077) | landed, `code_8018E660.c` |
| `func_8018E9AC` (1339) | landed, `code_8018E660.c`; the file is all C |
| `func_801835F4` (1160) | landed, `code_80182090.c`; the file is all C |
| `func_8018D39C` (607), `func_8018C700` (807) | byte-exact and linked, HELD: `notes/history/nearmiss/*_NEEDS_RULING.*` (two pointer pairs as arrays, a shared header and an out-of-scope file) |
| `func_80191284` (134) | not landed: 132 words built, 117 whole words on the LCS; `notes/history/nearmiss/func_80191284_124of134_LCS.c`, four rounds |

(The first round's counts for these included their rodata lines; the numbers
above are instructions.)

### What closed `func_801835F4`

Three sessions had four sites of it down as out of reach of C. They were two
things, and neither was a codegen question:

* **The reads were written out by hand.** The file has a read-and-advance
  function, `func_801831FC`, and a model set-up function, `func_80183240`,
  both defined above `func_801835F4`; the candidate spelled the first as
  `memcpy(dst, *pp, n); *pp += n;` sixty-one times and had re-invented the
  second as a `static __inline`. Written as calls and expanded, the
  destination of each copy reaches `memcpy` as a constant sum and never as a
  pseudo, so cse has nothing to carry from one read to the next, and the ROM's
  re-formed `&sp38`, `&D_801EFCC0` and `&D_801ED400` come out by themselves.
  1131 to 1153 on that alone, and five steering locals fell out of the body.
* **One `return 1` where the candidate had two.** See the next section.

`func_80183240` has no `jal` anywhere in the ROM. That is the signature to
look for: an out-of-line function nobody calls, in front of a function that
carries its body.

### A second `return` is not free: jump2 walks the return tails

Every `return 1;` whose value load stands directly in front of the jump to
the epilogue is a two-insn tail, `li v0,1; j ret`. find_cross_jump merges two
jumps to one label on two matching insns -- or on ONE if the first of them has
a label in front of it ("we will get to this code by jumping"). So:

* a tail that something jumps into (the end of an `if` without `else`, a loop
  exit, a tail an earlier merge was pointed at) merges into the first other
  tail down the `jump_chain`, which is the last one in the function;
* that one now has a label, and merges in the next pass; and so on, one tail
  per pass, from the end of the function towards its head, until a tail has
  no mergeable tail in front of it. The survivor is the one every far branch
  to "return 1" reaches. The labels the walk makes are visible in the
  `.jump2` dump as the highest uids.

What it costs when the source has a `return` the original did not: the walk
ends somewhere else (two branch targets in `func_801835F4`), and the early
return's own block is folded into the survivor, so its test branches to a
shared label instead of owning its fall-through, and reorg can no longer fill
the slots from it (`beql` and a `nop` where the ROM has `beq` and a filled
slot). `if (c) return 1; rest; return 1;` and `if (!c) { rest } return 1;`
are different programs to this compiler. Read the far branches' targets
first: they name the survivor.

### `-O3` over the ten objects and `code_801802E0`

Measured with `tools/o3check.py`, which runs the Makefile's own
commands into a temporary directory: each object built from the tree, and
built again at `-O3` from the
same source with every `inline` / `__inline` keyword deleted. Sections,
relocations and symbols compared.

| object | keywords deleted | `-O3` vs the tree's `-O2` |
|---|---|---|
| `code_801802E0`, `code_8018A9D0`, `code_8018E380`, `code_8018E660` | 0 | identical |
| `code_80180A80` | 1 | identical (see below) |
| `code_80182090` | 2 | identical |
| `code_80188F90`, `code_80197360` | 1 | identical |
| `code_8018B310`, `code_80191120` | 4 | identical |
| `code_8019A990` | 2 | identical |

`code_80180A80` was the one that differed, by 29 words: `func_80182018`
carried `func_80181FC4`'s body by hand, and `-O3` expanded each of the two
calls in that copy once more. As the plain call it is the ROM at `-O2` with
`inline` and at `-O3` without, and that is how it now stands. So in these
eleven objects every `jal` from one function to another above it is one
`-O3` would also have left a call, and every keyword in them is doing what
`-O3` does unasked. No Makefile flag was changed.

### Other findings

* **A value stored and then tested is tested as stored.** `func_801835F4`'s
  `lhu`, `sh`, `sll`/`sra` is `p->unk18 = buf[0]; if (p->unk18 == 0xE)`: cse
  forwards the stored register and re-extends it. Testing `buf[0]` again
  loads it twice, and a local for it is not needed.
* **`x >= 0 && x < 8` on a signed byte is `lbu` and `sltiu`.** fold turns the
  range into one unsigned compare; a lone `(u8)` cast among `lb` reads of the
  same byte is that.
* **`a[n++]` and `a[n]; n++;` differ** when `n` is a short global: the first
  keeps the old value in the register that is incremented in place.
* **Statement order shows in what a load could not cross.** sched1 will sink
  a store to one global past a block copy between two others (reg_known_value
  makes the three addresses distinct constants) but will not lift a load
  through a pointer over that copy, nor over a store through another pointer;
  so a load ahead of such a store was written ahead of it
  (`func_8018E9AC` cases 41, 14, 29, 32).
* **do/while, while and for are told apart by the bottom of the loop and by
  reorg.** A registry walk `do { p = next(p); if (p) {...} } while (p);` ends
  in `bnez`; `while ((p = next(p)) != NULL)` has no bottom test; a `for` with
  an `if` as its whole body gets the increment in an annulled slot (`beql`)
  where a do/while gets the first insn of the `if`'s body.
* **Two registers for one pointer are two variables** (`it`/`p` in both
  `code_8018E660` functions, `r`/`q` in `func_8018E9AC`, where one of them
  has its address taken).
* The earlier rules of this branch, used again and holding: the offset-0
  aggregate member loaded twice when tested and then stored through; the
  cross-jump difference between `if (a || b) return` and two `if`s; ARRAY_REF
  on a struct's array member adding the base first for `[i - K]`.

## Not done

`func_80191284`: `notes/history/nearmiss/func_80191284_124of134_LCS.c`. What is left
is one thing seen twice -- a block boundary in front of the mesh copy that
the ROM had through sched1 and has no more, and integrate's argument copies
surviving cse behind it. No spelling with evidence in the ROM produces
either; the `do {} while (0)` probe that shows the mechanism stops four words
short and is not source.

`func_8018D39C`, `func_8018C700`: with the owner.

`HANDOFF.md`'s "Closed questions" entries for `func_801857D4` and
`func_801835F4` are now wrong, and `include/variables.h` still declares
`D_801090D0`; neither file is in this branch's commit paths.
