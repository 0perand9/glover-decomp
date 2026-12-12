# Carving `main1f` — the derivation

`main1f` was the single largest uncarved blob in the ROM: **235,112 bytes of
`.text`, vram `0x8018A9C8`–`0x801C4030`, about 23% of the whole 1,005,248-byte
code budget**, with no translation unit at all. Nothing in it could be worked
by anyone, because a function in an uncarved blob has no known object, so its
rodata ownership, its optimisation level and its neighbours are all unknown.

It is now **fourteen `c` subsegments** covering `0x8018A9D0`–`0x801BC710`, plus
one `asm` subsegment (`main1f2`) for the RSP microcode above them.

## The answer

| # | object | end | size | rcsid run | lower-seam evidence |
|---|---|---|---|---|---|
| 1 | `code_8018A9D0` | 0x8018B310 | 0x93C | 37 | FILL `@streamb` at 0x8018A9C8 |
| 2 | `code_8018B310` | 0x8018E380 | 0x3070 | 38 | FILL 0x5C8B0200 at 0x8018B30C |
| 3 | `code_8018E380` | 0x8018E660 | 0x2D8 | 39 | FILL `?str` at 0x8018E37C |
| 4 | `code_8018E660` | 0x80191120 | 0x2AB4 | 40 | FILL `@QAEAAV1` at 0x8018E658 |
| 5 | `code_80191120` | 0x80197360 | 0x623C | 41 | FILL `ackfail@stdi` at 0x80191114 |
| 6 | `code_80197360` | 0x8019A990 | 0x3628 | 42 | PAD, two zero words |
| 7 | `code_8019A990` | 0x801A6820 | 0xBE84 | 43 | FILL `0000C800 00000000` at 0x8019A988 |
| 8 | `code_801A6820` | 0x801A8E30 | 0x2608 | 44 | FILL 12 bytes at 0x801A6814 |
| 9 | `code_801A8E30` | 0x801AE510 | 0x56D8 | 45 | FILL ` . `.ida` at 0x801A8E28 |
| 10 | `code_801AE510` | 0x801B4010 | 0x5AF8 | 46 | FILL `00000800 00000700` at 0x801AE508 |
| 11 | `code_801B4010` | 0x801B6370 | 0x2354 | 47 | **FLUSH — the one bet** |
| 12 | `code_801B6370` | 0x801B7B40 | 0x17C4 | 48 | FILL 12 bytes at 0x801B6364 |
| 13 | `code_801B7B40` | 0x801BB710 | 0x3BC4 | 49 | FILL `ta$5` at 0x801B7B34 |
| 14 | `code_801BB710` | 0x801BC710 | 0xFFC | 50 | FILL 12 bytes at 0x801BB704 |

Twelve of the fourteen starts are FILL or PAD proofs under
`tools/check_boundaries.py`. The two that are not are `0x80197360` (argued
below) and `0x801B4010` (the bet, argued in `src/code_801B4010.c`).

## Oracle 1 — the rcsid runs, and why they reach this far

`notes/TU_MAP.md` warns that its stamp table "says nothing above about
`0x801BB9AC`". That is true of the *top* of the table and it is exactly the
limit that matters here: stamps **37 to 50** are the fourteen `$Revision:`
runs between `code_80188F90`'s (run 36, `ROM 0xA4F0`) and the first library
rodata, and they cover precisely the text this carve partitions.

Run boundaries, as ROM offsets (vram = ROM + 0x800FF000):

    37 A590   38 A600   39 A7D0   40 A810   41 AA50   42 B480   43 B830
    44 C0E0   45 C200   46 C570   47 CAC0   48 CCC0   49 CDB0   50 CF40

`TU_MAP`'s rule is that a file's first literal is at `pair + 0x24`. For **all
fourteen** runs that address is referenced by the first rodata-referencing
function of the text block above, which is the check that ties each run to a
text range:

| run | pair + 0x24 | first referencing function |
|---|---|---|
| 37 | 0x801095B4 | func_8018AA60 |
| 38 | 0x80109624 | func_8018B4C4 |
| 39 | 0x801097F4 | func_8018E380 |
| 40 | 0x80109834 | func_8018E738 |
| 41 | 0x80109A74 | (the `.ndo` name table, reached through a `.data` pointer array; the first direct reference is func_80191120 at 0x80109D04) |
| 42 | 0x8010A4A4 | func_80197360 |
| 43 | 0x8010A854 | func_8019A990 |
| 44 | 0x8010B104 | func_801A6844 |
| 45 | 0x8010B224 | func_801A9054 |
| 46 | 0x8010B594 | func_801AE510 |
| 47 | 0x8010BAE4 | func_801B4078 |
| 48 | 0x8010BCE4 | func_801B6370 |
| 49 | 0x8010BDD4 | func_801B7C0C |
| 50 | 0x8010BF64 | func_801BB9AC |

Reference closure is exact **in both directions**, which is the part the
`code_80181A40` post-mortem in `TU_MAP` says the old one-directional argument
missed. Measured over all 437 labels in `asm/main1f.s`, matching only
`%hi`/`%lo` pairs within three instructions of each other:

* **no function references two different runs**, and
* the runs' referencing-function ranges are **strictly monotonic and
  non-overlapping** — run *n*'s last referencing function is below run *n+1*'s
  first, for all thirteen adjacent pairs.

The three shared literals that do exist are all *within* one object
(`0x80109D04`/`0x80109D0C` by func_80191120 and func_80191284;
`0x8010A4E8` by func_801975A8, func_8019764C and func_801976F0;
`0x8010B114` by func_801A7360 and func_801A87CC; `0x8010BBC4` by
func_801B52BC and func_801B614C), so the shared-literal oracle agrees with the
partition rather than crossing it.

## Oracle 2 — linker fill, and two boundaries the tool cannot see

`tools/find_boundaries.py` proposes 20 starts in this region. Twelve of my
fourteen carry fill; two of those twelve are boundaries **the tool does not
report**, and the reason is a bug worth fixing (see
`notes/history/BOUNDARY_CANDIDATES.md`):

* **`0x8018B310`.** The fill is one word, `0x5C8B0200`. Its primary opcode is
  0x17 (BGTZL), which the tool's `is_code()` accepts — but BGTZL requires
  `rt == 0` and this has `rt = 11`, so the word is not an instruction at all.
  spimdisasm agrees: splat emitted it as a `.word` carrying its own "invalid
  instruction" comment. Because the fill word looked like code, the fill was
  discarded and the boundary never proposed.
* **`0x8019A990`.** The fill is eight bytes, `0000C800 00000000`, which
  disassembles as `sll $t9, $zero, 0` plus a zero. splat labelled it
  `func_8019A988` — but there is no `jr $ra` in it, and a compiled function
  always returns. cc1's nop is always `0x00000000`; it has no reason to shift
  `$zero` into `$t9`.

Three further fill blobs in the region were likewise mislabelled as functions
by splat and are likewise real seams: `func_801A8E28` (` . `.ida`),
`func_801AE508` (`00000800 00000700`) and `func_801BB704`
(`00000800 00000700 8C003F3F`, the third word `lw $zero, 0x3F3F($zero)`). All
three were already reported by the tool, from the ROM side.

**The no-`jr $ra` test is a cheap independent check on any fill candidate**,
and it is the one that separates "splat called this a function" from "this is
really a function". Use it alongside the byte pattern.

## Why fourteen and not fifteen

Fourteen rcsid runs, fourteen object starts, nothing left over on either side.
That is the load-bearing claim, because it is what excludes a boundary that
neither oracle happens to see:

* a fifteenth *game* object hiding inside the range would have to emit no
  `$Revision:` pair, and `TU_MAP` records that no stampless game object has
  ever been demonstrated in this ROM (the one candidate,
  `code_8014A5C0`'s upper half, was resolved the other way);
* below `0x8018A9D0` the `@streamb` record closes `code_80188F90`, and above
  `0x801BC710` there is no game code left to own a run — see the next section.

## The top of the region is RSP microcode, not CPU code

Run 50's object is `[0x801BB710, 0x801BC710)`, seven functions. Everything from
`0x801BC710` up to the `gu/` library at `0x801C4030` is **RSP vector code**:
COP2 opcodes (`0x4Axxxxxx`), the RSP's own load/store and branch encodings, and
"functions" that never execute a `jr $ra` — 30 of the labels in that stretch
have no `jr $ra` at all. It is not decompilation work and is carved as one
`asm` subsegment, `main1f2`.

This also explains four of `find_boundaries`' 20 proposals —
`0x801BD670`, `0x801BD690`, `0x801BDCC0`, `0x801BDCE0` — which fall inside the
microcode data blobs and are almost certainly false positives: they come in two
pairs 0x20 apart carrying identical "debris", which is what a data table looks
like, not what two object seams look like. The stricter instruction validator
described in `notes/history/BOUNDARY_CANDIDATES.md` drops all four.

## `0x80197360` is a PAD, not a SLOT

`check_boundaries.py` reports SLOT — "lone zero word is `03E00008`'s delay
slot, not padding" — whenever it finds one zero word above a `jr $ra`, and
that verdict is a bet. It does not apply here. func_801971A8's `jr $ra` is at
`0x80197354` and its delay slot is the nop at `0x80197358`, *inside* the
function; the word at `0x8019735C` is a **second** zero word, and one delay
slot cannot account for two. The checker agrees once it counts them: it reports
`PAD, 2 zero word(s) before it -- proof`.

## Optimisation level: -O2, measured

The whole 235 KB is -O2, and this is measured for the subsegment rather than
inferred from a neighbour — `TU_MAP` records that inferring it from a
neighbour has been wrong twice. There is **not one `addu $fp, $sp, $zero`**
anywhere in `asm/main1f.s`, so no function in any of the fourteen objects
builds an -O0 frame pointer. The 77 `$fp` mentions are ordinary callee-saved
uses.

The **assembler** stays at -O1, as it does for every other game TU, and that
is not cosmetic: see the Makefile note added with this carve. At the default
-O2 gas splits a store-to-global macro so its second half fills the preceding
`jr $ra` delay slot, which makes the function four bytes shorter than the
ROM's. It bit func_8018A9D0 and func_8018A9F8, and it presented as 7587
differing ranges beginning in `.rodata` at ROM `0x1008` — nowhere near the
functions involved.

## Carving the rodata runs — twelve of the fourteen are done

**Twelve of the fourteen runs are now `.rodata` subsegments owned by their
objects**, verified byte-for-byte at sha1
`270be17b3c8da9b88a7b99c2a545b0bce16837f4`:

| run | object | ROM | standalone pragmas it needed |
|---|---|---|---|
| 37 | `code_8018A9D0` | 0xA590..0xA600 | 2 |
| 38 | `code_8018B310` | 0xA600..0xA7D0 | 1 |
| 39 | `code_8018E380` | 0xA7D0..0xA810 | 2 |
| 40 | `code_8018E660` | 0xA810..0xAA50 | 1 |
| 41 | `code_80191120` | 0xAA50..0xB480 | **not carved** — `.c` owned by another agent |
| 42 | `code_80197360` | 0xB480..0xB830 | 8 |
| 43 | `code_8019A990` | 0xB830..0xC0E0 | **not carved** — `.c` owned by another agent |
| 44 | `code_801A6820` | 0xC0E0..0xC200 | 3 |
| 45 | `code_801A8E30` | 0xC200..0xC570 | 6 + 7 `force_not_migration` |
| 46 | `code_801AE510` | 0xC570..0xCAC0 | 3 + 1 jtbl |
| 47 | `code_801B4010` | 0xCAC0..0xCCC0 | 3 |
| 48 | `code_801B6370` | 0xCCC0..0xCDB0 | 3 |
| 49 | `code_801B7B40` | 0xCDB0..0xCF40 | 2 |
| 50 | `code_801BB710` | 0xCF40..? | **not carved** — upper end unknown, see below |

Runs 45 and 46 were done first, because they were the two with live demand; the
other ten were then a transcription of the same mechanism. **Runs 41 and 43 are
mechanical whenever their `.c` files are free** — carving a run means editing
its `.c` to place the head pragma, and both were being worked when this landed.
They sit between carved runs as plain `rodata` subsegments and that is
expressible: splat flushes a standalone `rodata` subsegment immediately before
the next `.rodata`-owning `c` segment, and these objects' text is in the same
order as their runs.

**Run 50 is a different question and should not be done by transcription.** Its
lower end is a pair but its upper end is not: the run head at `0xCF40` is
followed by `code_801BB710`'s strings, jump tables and floats through about
`0x8010C060`, then a 0x100-byte 0..8 lookup table and then atan/log series
coefficients (`3FB55555 55555555`, `3FE62E42 FEFA39EC`) which are library
material, not game data. The seam between them has to be established before the
run can be closed. Everything from `0xCF40` up to the first `gu/` run is left
in `main_rdata2c2f`.

What follows is the mechanism. The section below it is the original decision not
to carve, kept because its reasoning still holds for run 50.

### What was actually blocking the functions

`src/code_801A8E30.c`'s header said "113 distinct pooled doubles and NOT ONE
has a label at its own address". The 113 is right, the conclusion is right, and
the diagnosis was **half wrong** — which matters, because the correct form tells
you *which* doubles are affected and why an `extern` was never the answer:

* 113 distinct doubles are loaded from the two objects, each by the `lwc1`
  pair GNU as expands `l.d` into on MIPS I (odd register from base+0, even
  register from base+4).
* **57 are 8-aligned.** spimdisasm types those correctly and labels them at
  their own address; the ROM spells them `%lo(D_X)` / `%lo(D_X + 0x4)`, one
  symbol, and they *are* nameable.
* **56 are 4 mod 8, and those are the broken ones.** From the pair
  `%lo(X+4)` / `%lo(X+8)` spimdisasm types the 8-aligned word at X as an f64,
  which swallows the real double's high word, so no symbol lands on the
  double's own address and the load reads as two references to two unrelated
  symbols. **16** of the remaining functions in the two objects load one.

Either way the fix is the one `MATCHING_GUIDE.md` already prescribes: own the
run, write the constants as ordinary C literals, and let `fixup_asm`'s `li.d`
pooling reproduce the assembler's unaligned first-use pool. An `extern double`
would be wrong even where it links — it makes the constant a MEM instead of a
CONST_DOUBLE and moves it to a different callee-saved FP register.

### The mechanism, in the order you need it

1. **Cut at the pair.** Both are 16-aligned. `pair - 0xC` is linker debris
   belonging to the object below: `00000000 000A92B6 000A8FB0` for run 45,
   `??0__non_rtt` for run 46. Confirms what this file already said.

2. **The jump-table lookback does NOT apply anywhere in `main1f`, and this is
   measured for all fourteen runs.** `MAIN_CARVE.md`'s rule that a `switch`
   puts its tables *below* the rcsid pair is a **cc1** rule. These pools were
   built by the period assembler, which appends in first-use order, so a jump
   table sits wherever its function's first pool reference falls —
   `jtbl_8010B238` (`func_801A9054`) at `pair + 0x38` and `jtbl_8010B880`
   (`func_801B1498`) at `pair + 0x310`, both **above** their own pair. The
   test is cheap and decisive: scan every word of all fourteen runs for a value
   inside **any** of the fourteen objects' text ranges. **485 such words
   exist, and every one points into the text of the object that owns the run it
   sits in** — zero foreign pointers in either direction. Runs 37, 39, 44, 48
   and 49 contain no text pointers at all. So no run's head is further back
   than its pair, and this is now a settled fact about `main1f` rather than a
   per-run check.

3. **Budget for unreferenced and orphaned pool entries — 34 pragmas over the
   twelve runs, 144 bytes in runs 45 and 46 alone.** Three kinds, and every one
   of them has to be named in the `.c` *before* the split that generates it:
   - the unreferenced 0x24-byte `$Revision:` pair at each run head;
   - unreferenced pool entries: `D_8010B364`/`D_8010B368` ("Bullet\0\0" plus
     the high word of a 4-mod-8 double), `D_8010B4EC`, `D_8010BAB0`. Name
     strings reached through the `.data` record table, and the low halves of
     4-mod-8 doubles, are the two recurring cases;
   - literals whose owning function is **already C**. Seven of these. They need
     `force_not_migration:True` in `symbol_addrs.txt` as well, or splat tries
     to migrate them into an `.s` that does not exist and the bytes vanish.

   Finding them: move the `.c` aside, re-split so splat writes a fresh one with
   the complete pragma list, then diff the byte coverage of the real split's
   `asm/nonmatchings/<tu>/*.s` against the run's extent. Both `.rodata`
   (strings, `.asciz`) and `.late_rodata` (floats, jump tables) chunks count,
   and a missing byte is *not* reported by anything — it surfaces later as a
   jump-alignment storm in unrelated files.

4. **A new splat trap: `.late_rodata_alignment`.** When a jump table is the
   **first** element of a function's migrated `.late_rodata`, splat writes
   `.late_rodata_alignment 8` ahead of it. That is an IDO/asm-processor
   directive; `tools/asm_processor.py` does not consume it and GNU as rejects
   it (`unknown pseudo-op`). Fix without touching `tools/`: give the table
   `force_not_migration:True` and its own pragma immediately ahead of its
   function's, which keeps the bytes in address order and emits plain
   `.section .rodata`. `jtbl_8010B880` needs this; `jtbl_8010B238` does not,
   and the difference is not the table's alignment — both are 8-aligned.

5. **Ordering.** Within an owned block the order of the units in the `.c` *is*
   the order of the bytes, so every pragma — function or standalone — has to be
   listed ascending by rodata address. Units that carry no rodata can sit
   anywhere. A standalone `D_*.s` can only be placed before or after a whole
   chunk, never inside one.

6. **`.align 3` is free here.** Both runs start 16-aligned, so the `.align 3`
   spimdisasm writes ahead of a migrated `.double` resolves to a no-op at its
   section-relative offset. A run that started 4 mod 8 would need its 8-byte
   constants typed as `f32` pairs instead (`HANDOFF.md`'s rule); none of the
   fourteen does, because every pair in this region is 16-aligned.

### How the ten follow-on runs were done, and what it cost

Ten runs took one pass, because the whole search can be mechanised:

* declare all ten `.rodata` subsegments at once;
* move the ten `.c` files aside and re-split, so splat writes a **fresh** `.c`
  for each with its complete pragma list and a full symbol map;
* restore the real `.c` files, re-split, and diff the byte coverage of each
  object's `asm/nonmatchings/<tu>/*.s` against its run extent. Every missing
  range is a symbol that needs a hand-written pragma;
* read the insertion point straight off the fresh split's address-ordered unit
  list: a standalone symbol goes immediately before the pragma of the next
  *function* unit above it, or after the previous one if it is the run's tail.

25 pragmas across the ten, all of them **already standalone in the fresh
split** — i.e. unreferenced or shared pool entries — so not one of them needed
`force_not_migration:True`. That is the difference from runs 45 and 46: nothing
decompiled in those ten objects yet references a pooled literal. The coverage
diff is the pre-flight check that matters; it runs off a split alone, in about
a minute, and catches a deficit before a build can turn it into a jump-alignment
storm.

## The original decision not to carve them, kept for its reasoning

**The fourteen rodata runs are not yet carved as `.rodata` subsegments.** The
table above records each object's run exactly, so adding them is mechanical,
but it was left out on purpose: rodata ownership only pays when someone is
matching a function that uses pooled literals (the `func_801877C0` case, 818 →
825 the moment ownership landed), and every function matched so far in this
region references no rodata at all. Whoever needs it should expect the two
traps `TU_MAP` documents — splat drops the unreferenced `$Revision:` pair
wherever its own ordering falls, so the `D_<pair>.s` pragma has to be
hand-placed at the top of the `.c` *before* the split that generates it, and
each run's last twelve bytes are the **next** run's build stamp.

Cut each run at its pair, not at `pair - 0xC`: every pair here is 16-aligned,
`pair - 0xC` is 4 mod 8, and run 35 is the standing proof that those twelve
bytes can belong to the object below.

## Functions matched so far

76 of the region's functions, all confirmed by a linked `make verify`.
**213 function pragmas remain**, counted directly rather than subtracted from
the earlier figure of 232, which does not reconcile (232 - 21 = 211):

    code_8018A9D0  2   code_80191120 23   code_801A8E30 33   code_801B6370 10
    code_8018B310 10   code_80197360 21   code_801AE510 28   code_801B7B40 23
    code_8018E380  1   code_8019A990 25   code_801B4010  8   code_801BB710  7
    code_8018E660  9   code_801A6820 13

Matched so far:

    code_8018A9D0  func_8018A9D0 func_8018A9F8 func_8018B2D4
    code_8018B310  func_8018B310 func_8018B358 func_8018B3B8 func_8018B3D8
                   func_8018B3FC func_8018B44C func_8018B47C func_8018B48C
                   func_8018C55C func_8018DD18
    code_8018E380  func_8018E5F0 func_8018E610
    code_8018E660  func_8018E660 func_8018E698 func_8018E6D0 func_8018E6E8
                   func_8018E6F8 func_8018E7A4
    code_80191120  func_80191120 func_80191260 func_8019149C func_80191548
                   func_80191640 func_8019321C func_80193C2C func_80194754
                   func_80194CC8 func_80195CD4 func_801964B0 func_8019655C
    code_80197360  func_801982F0
    code_8019A990  func_8019B02C func_8019B658 func_8019B7AC func_8019BF64
                   func_8019DB7C func_801A2944 func_801A28AC func_801A297C
                   func_801A40F4 func_801A446C func_801A67E4
    code_801A6820  func_801A6820 func_801A6FC0 func_801A8794
    code_801A8E30  func_801A8E30 func_801AA8A8 func_801AAB10 func_801AAB3C
                   func_801AAB88 func_801AABD0 func_801AAC00 func_801AADDC
                   func_801AB0A4 func_801AE204
    code_801AE510  func_801B1E48
    code_801B4010  func_801B4010 func_801B4030 func_801B5458
    code_801B7B40  func_801B7BD0 func_801B87C4 func_801B87E8 func_801B9140
                   func_801B9164 func_801B91A0 func_801B91D0 func_801B97EC
                   func_801B9824 func_801B985C func_801BAF6C func_801BB064

A per-object count rather than a name list, because the name list went stale
within one session and a count can be regenerated. All confirmed by a linked
`make verify`. **205 function `GLOBAL_ASM` pragmas remain in the region**, down
from the 232 this section used to record.

Regenerate the table by moving each `.c` aside, re-splitting so splat writes a
fresh one naming every function, and differencing that against the real `.c`'s
pragmas.

| object | functions | pragmas left | matched |
|---|---|---|---|
| `code_8018A9D0` | 5 | 2 | 3 |
| `code_8018B310` | 20 | 10 | 10 |
| `code_8018E380` | 3 | 1 | 2 |
| `code_8018E660` | 15 | 9 | 6 |
| `code_80191120` | ? | 34 | (another agent's, not counted) |
| `code_80197360` | 22 | 21 | 1 |
| `code_8019A990` | ? | 33 | (another agent's, not counted) |
| `code_801A6820` | 16 | 13 | 3 |
| `code_801A8E30` | 43 | 18 | **25** |
| `code_801AE510` | 29 | 16 | **13** |
| `code_801B4010` | 11 | 8 | 3 |
| `code_801B6370` | 10 | 10 | 0 |
| `code_801B7B40` | 35 | 23 | 12 |
| `code_801BB710` | ? | 7 | (not counted) |

**78 matched across the eleven objects counted.** The two that the rodata carve
itself closed are `func_801AA74C` (87/87, in `code_801A8E30`; four literals
including a double at 4 mod 8, all written as plain C and pooled by fixup_asm)
and `func_801B1498` (29/29, in `code_801AE510`; a `switch`, so cc1 emits
`jtbl_8010B880` itself). Those two are the proof that owning a run unblocks
work rather than just relabelling data.

func_8018B310 and func_8018B358 are new symbols, declared in
`linker_scripts/symbol_addrs.txt`: the non-instruction fill word ahead of them
made spimdisasm give up on the whole stretch and emit `0x8018B30C`–`0x8018B3B8`
as one data blob, so before this carve they were not functions at all.

## The idiom this region is built out of

Almost everything small in `main1f` is a **circular doubly-linked registry
with an embedded sentinel** — the same shape `code_80188F90` next door
recovered byte-exact. The List's own words are the sentinel's links, so
`(Node *)&list` is itself a usable node and the list is never null-checked.
There are at least nine distinct instances, and they differ in three ways that
each change the codegen:

* **where the links sit in the Node** — `+0x00/+0x04` for most, but
  `+0x34/+0x38` for `code_8018A9D0`'s;
* **where the count sits relative to the sentinel** — `+0x3C`, `+0x50`,
  `+0xB0`, `+0x100`, `+0xD8`, `+0x90`, `+0x184`, and *before* the sentinel in
  `code_8018E380`'s;
* **whether the list is a file-scope global or a parameter.**

The count must be declared as a **member of the same object as the sentinel**,
not as a free-standing scalar. That is what makes its address a *related value*
of the sentinel's, which is the only thing that produces the negative `addiu`
the ROM uses to form the sentinel pointer (`-0x3C` at 0x8018A9DC, `-0x100` at
0x8018B33C, `-0xD8` at 0x8018B3E0, `-0x50` at 0x8018E71C). A bare scalar gives
a two-instruction `lui`/`sw` with no register for cse to relate to. This is the
same reason `code_80188F90` gives for its own `count`, arrived at
independently.

Three further codegen facts, each established by exclusion, are written up in
the commit messages and in place in the `.c` files:

1. **the chained sentinel assignment** (`a.next = a.prev = &a`), required
   wherever the ROM's `jr` delay slot is empty;
2. **the do/while with the decrement inside the subscript**, required to get
   cc1 to strength-reduce a descending table clear into the ROM's second
   induction variable;
3. **an s32 search key where the field is s16**, required to keep the
   sign-extending `sll` out of a loop-guard branch's delay slot so that reorg
   still annuls it into a `beql`.

## Objects 5 and 7: what the next agent needs (added with the 21 above)

**Both objects are pinned to `as -O1`** by the Makefile and both compile at
`-O2 -G0`.  Score with `'-O2 -G0'`: without `-G0` an `extern f32` is addressed
off `$gp`, which reads as a diff nowhere near its cause.

**`Unk300` is one type and three partial views of it were being carried
separately** -- `ObjT` and `ObjR` in `code_8019A990` and `ObjK` in
`code_80197360`.  `code_8019A990` is now unified on `Unk300`; `code_80197360`'s
`ObjK` should be folded in the same way when someone is next in that file.  The
chain that proves it: `func_801A28AC` passes `&D_802996E8[i]` (declared
`Unk300 *` in `code_80182090`) to `func_8019321C`, which writes
0x250/0x254/0x255/0x258; `func_80198C20` in `code_80197360` hands ONE pointer
to `func_801A297C`, `func_801A40F4` and `func_801A446C` while itself touching
0x248/0x24A/0x258/0x278/0xDC; and `code_80197360`'s already-matching
`func_801982F0` writes that same 0x250/0x254/0x255/0x258 block.

**Prototype corrections that other TUs are carrying wrong** (each matches at
its own call sites by coincidence, so only the site named here discriminates):

| callee | correction | what proves it |
|---|---|---|
| `func_80133998` | arg4 is `f32`, not `s32` | `func_8019B658` passes a pooled float there; a zero shows `sw $zero` either way because gcc 2.7's `movsf` stores CONST_DOUBLE 0.0 to memory with `sw $0` |
| `func_80147000` | arg0 is `s32`, not `s16` | `func_80193C2C` feeds it a `trunc.w.s` result with no sign-extending `sll`/`sra` |
| `func_80191640` | arg0 AND arg4 are `s32`, not `s16` | either as `s16` inserts an `sll 16`/`sra 16` pair the ROM does not have |
| `func_80178134` | arg1 is a `Vec3 *`, not `u8 *` | the ROM passes `&o->unk034`, which `func_80148EBC` (a Vec3 distance) is called on too |
| `func_80191794` | `(Unk300 *, f32, f32, f32, s32, f32, s32)` | read off `func_80191640`'s call, three args on the stack |

**Rodata is still NOT carved for either run**, and the interim convention
(extern-per-literal) now covers ~20 constants.  Five 4-mod-8 doubles that splat
never labelled are declared in `linker_scripts/hardcoded_syms.txt` rather than
`symbol_addrs.txt`, deliberately: a `type:f64` entry would make spimdisasm emit
a `.double` and gas would 8-align it inside its section, which is the trap
`TU_MAP.md` already records for `code_8014A5C0`'s pool.

**`func_80196610` is blocked on rodata**, not on source shape: it switches
through `jtbl_8010A3D0`, and a `switch` in C makes cc1 emit its own jump table
into this TU's `.rodata`, which shifts the image.  It needs run 41 carved
first.
