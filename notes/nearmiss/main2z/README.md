# main2z: the six animation functions, in C, waiting on one seam

`asm/main2z.s`, vram 0x80133900-0x80133E60 (1376 bytes, 344 instructions),
is six -O2 functions with no source file. All six are written here, one file
each, and all six assemble to the ROM's words:

| function | what it is | try_match (`-O2 -G0`, as -O1) |
|---|---|---|
| `func_80133900` | reset an actor's animation state from its model's | 38/38 |
| `func_80133998` | play / queue a segment (`func_80133998(actor, seg, loop, queue, speed)`) | 126/126 |
| `func_80133B90` | set the playing speed | 3/3 |
| `func_80133B9C` | empty the queue | 13/13 |
| `func_80133BD0` | advance one tick: clamp or wrap, take the next queued segment | 149/149 |
| `func_80133E24` | is the current frame in `[frame, frame + speed)` | 15/15 |

    SEGSCORE=1 bash tools/try_match.sh notes/nearmiss/main2z/<func>.c <func> '-O2 -G0'

**These are harness scores, not a linked verify.** No function here was ever
linked: that needs the segment below turned into a `c` segment, which is the
decision this note is about. The harness masks relocations, and the only
relocations in all six are one `jal func_80133B9C` and the `%hi/%lo` of the
pooled -1.0f in `func_80133BD0`, so the exposure is small, but it is not zero.

`anim.h` is the layout the six share. It is `ActAnim` of include/structs.h
with the queue filled in: `s16 unk10[5]` (structs.h has a scalar `unk10`),
`s32 unk1C[5]` (padding there), `f32 unk30[5]` (a scalar `unk30` there). Landing
these means widening those three members in structs.h and respelling the two
scalar users as `[0]` (code_80165340.c reads `unk10` and stores `unk30`, both
element 0 of the arrays); `make objcheck` is the judge. `AnimSeg` is the
12-byte entry structs.h only has by tag.

Things the ROM decided, for whoever lands them:

- `func_80133900` is one struct assignment (`*actor->unkDC = *actor->unkC8->unk18`,
  the 0x50-byte word loop) and then ten stores, each through a fresh
  `actor->unkDC`; the five queue slots are written out, not looped
  (`func_80133B9C` is the loop).
- `func_80133BD0`'s clamp is `MIN(MAX(frame, first), last)` as macros: the ROM
  has the comparison distributed over both arms (first < frame ? frame < last
  : first < last) and then the inner MAX evaluated again.
- `func_80133E24` adds `speed + frame` in that operand order (`add.s $f0,$f0,$f2`).
- `func_80133998`: `if (seg > anim->unk00) seg = 0;` is the ROM's
  `seg &= -(count >= seg)`; the two early tests are one `&&` chain (the ROM's
  `and` of two set-flags) followed by a nested `if`.

## The seam: what is established, and what is not

Established (glover.yaml, notes/REMAINDER_CARVE.md): rodata run 15 is the
0x3940-byte localised string table, referenced by no `%hi/%lo` anywhere; run
16 is one literal, the -1.0f `func_80133BD0` loads at 0x80133D9C. So
`func_80133BD0` (and everything above it up to 0x80133E60) is run 16's object.
The two 16-aligned function starts below it, 0x80133B90 and 0x80133BD0, are
both FLUSH, and no other oracle separates them. I looked for a second one
with the C in hand and did not find one:

- the six functions touch no global, so no declaration, no `la`-versus-`%lo`
  form and no .data/.bss neighbourhood can place them;
- every FP constant below 0x80133BD0 is 0.0f (`mtc1 $zero`), so the pool order
  of run 16 says nothing about what precedes `func_80133BD0` in its object;
- the one call inside the range (`func_80133998` -> `func_80133B9C`) compiles
  the same with the callee in the same file or another;
- there is no macro store in any of them, so the assembler level of the two
  hypothetical objects cannot differ visibly either.

**A third reading the earlier notes did not weigh, offered as a reading and
not as a proof.** The two-candidate analysis assumes run 15's object owns some
text. Nothing shows that it does. Run 15 is a table of UI strings reached only
through pointer arrays in .data; a source file that is nothing but those
arrays emits a `$Revision:` pair, .rodata and .data, and no .text at all. On
that reading there is no seam inside main2z: all six functions are run 16's
object, and the boundary below them is 0x80133900, which is already declared
and FILL-proved ("D.dll/  "). What speaks for it is coherence, not
measurement: the six functions are one module by any reading (every one of
them works on `Actor.unkDC`, and they are init / play / set speed / clear
queue / tick / query), `func_80133998` calls `func_80133B9C`, and neither
seam candidate leaves the string table in a file with code that uses it --
0x80133B90 puts it with reset and play, 0x80133BD0 with those plus set-speed
and clear-queue, and none of the four names a string. What speaks against
declaring it: it is an inference about an object nobody can see, the same
kind of bet as the other two.

So the choice for the owner is between three, and the C is the same in all:

| reading | files | what it claims |
|---|---|---|
| seam at 0x80133B90 | `code_80133900.c` (2 functions), `code_80133B90.c` (4, owns run 16) | the string table's file also holds reset and play |
| seam at 0x80133BD0 | `code_80133900.c` (4), `code_80133BD0.c` (2, owns run 16) | ... and set-speed and clear-queue |
| no seam (run 15 has no text) | `code_80133900.c` (6, owns run 16) | the string table's file has no code |

Whichever is ruled, the mechanical part is the same: the `asm` segment
`[0x34900, asm, main2z]` becomes one or two `c` segments, run 16's pair
(0x80105910, two `#ident` lines) and its one literal become the upper file's
`.rodata` subsegment (the literal is pooled by the assembler from
`anim->unk30[4] = -1.0f`), and the functions go in as they are here.
