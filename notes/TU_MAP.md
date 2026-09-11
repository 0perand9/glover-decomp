# Translation-unit map from the rcsid stamps

Every source file **of the game itself** emits the same pair of rcsid strings,
`$Revision: 1.17 $\0$Revision: 1.49 $\0` (0x24 bytes), into its own `.rodata`
run. Scanning `baserom.z64` for that pair finds **55** of them, every one
16-byte aligned, and each stamp bounds one file's rodata.

> **Scope limit — read this before using the table.** An earlier version of
> this file called 55 "a count of the source files". That is wrong. The stamp
> comes from a header the game's own sources include and the **N64 SDK
> libraries do not**, so the table covers `.text` only up to about
> `0x801BB9AC` and says nothing above it. The last stamp is #50 at ROM
> `0xCF40`; its first literal at `0x8010BF64` is referenced by
> `func_801BB9AC`, which is where that file begins. Everything above is
> library code emitting no stamp at all — and it is a large fraction of
> `.text`. Use the assert-name oracle below there instead.
>
> The SN object-record oracle **also fails in that region**: there is no SN
> record anywhere between `0x801BB710` and `0x801D3B38`, 96 KB of `.text`.

Generate this table with:

    python -c "import re;rom=open('baserom.z64','rb').read();
    print([hex(m.start()) for m in re.finditer(rb'\$Revision: 1\.17 \$\x00\$Revision: 1\.49 \$\x00',rom)])"

## The rule holds — confirmed

    a file's .rodata run = [its stamp, the next stamp)
    its first literal    = stamp + 0x24

Confirmed by mapping all 50 runs in the first region to their referencing
functions: the function address space partitions across the runs almost
perfectly monotonically. Four independent stamp+0x24 confirmations were checked
by hand while carving `code_80188F90` (runs 18, 32, 33, 34), plus the original
`code_801425D0` case.

**The two apparent exceptions were not exceptions — both declarations are
simply partial.**

- `code_80139D70`'s declared `.rodata` starts at ROM `0x6C00`, but its run's
  real head is the stamp at `0x6BA0`, and `func_80139D94` references
  `D_80105BC4` = `0x6BC4` = stamp + 0x24. The literals from `0x6BC4` to
  `0x6C00` belong to the same object and are still sitting in `main_rdata`.
  It links because the pieces are adjacent.
- `code_80181A40`'s declared rodata starts at `0x9AA0`, mid-run; its run's head
  is the stamp at `0x99D0`.

## A second, independent seam oracle

SN's toolchain left fragments of its own object records in `.text` at object
boundaries. `code_80188F90`'s two seams carry `_imp_??_` at `0x80188F88` and
`@streamb` at `0x8018A9C8`. The same kind of record sits at `.idata`
`0x8013FBB8`, `_fin` `0x80180A7C`, `?str` `0x8018E37C`, `INK 4.20`
`0x8012ACB8` and a dozen more, and every one checked lands exactly where the
rodata rule independently predicts a boundary. Enumerate them with
`grep 'dlabel D_' asm/**/*.s` over the text `.s` files.

Two oracles that agree is what makes a boundary safe to act on. Reference
closure remains the confirmation of last resort.

## Third oracle, and the strongest: objects name themselves

The SDK libraries call the IRIX `assert()` macro, which has the historical bug
of quoting its parameter name instead of stringifying it:

    #define assert(EX) ((EX) ? (void)0 : __assert("EX", __FILE__, __LINE__))

So every object that asserts leaves `"EX\0\0<file>.c\0"` at the head of its
own rodata run, and `__FILE__` gives the **actual source file name**. That is
strictly more than either other oracle provides: not just where an object
begins, but what it is called. `func_801CD578` passes
`("EX", "sprite.c", 715)`, which is how `src/sprite.c` got its real name
instead of `src/code_801CC0D0.c`.

In rodata order the run of names reads `env.c`, `reverb.c`, `save.c`,
`synthesizer.c`, `sprite.c`, `sprawdma.c`, `sirawread.c`, `sirawwrite.c`,
`sirawdma.c`, `pirawread.c` — the SDK audio and PI/SI libraries. Grep the
rodata for `\bEX\0` to enumerate them.

## Fourth oracle for the library region: alignment padding

Functions in the library region are only 4-aligned, so a run of `nop`s padding
*up to* a 16-byte boundary between two functions marks a section start.
Validated backwards, which is what makes it usable: **there is not one such
pad inside any of the eleven TUs carved so far**, and the pad at `0x80139D6C`
ends exactly on `code_80139D70`'s first function.

The two kinds of seam are complementary and distinguishable: in game-source
territory the seams are *non-zero* SN records (`0x801425C8`, `0x80145678`,
`0x8018A9C8`); in library territory they are zero padding.

## Correction on enumerating the SN records

`grep 'dlabel D_'` is **not** a correct enumeration — splat only emits a
`dlabel` for records it has already been told about. The records are non-zero,
non-code 8- or 12-byte blobs sitting after a `jr $ra` + `nop` and padding to a
16-byte boundary. Find them by scanning for that shape, not by grepping
labels.

## Known carving errors, found by applying the rule backwards

**`code_80181A40` currently spans two source files.** Stamp #35 at `0x9BA0`
lies *inside* its declared rodata range. The missing front of its run
(`0x801089F4`–`0x80108A9C`) is referenced by functions still sitting in
`asm/main1e.s` at `0x80180A80`–`0x8018189C`, so those functions belong to the
same object as `code_80181A40`'s first few. Both halves are `-O2` and the
rodata order happens to be monotone, which is the only reason it verifies.

The fix: split `code_80181A40` at a function boundary between `func_80181F0C`
and `func_80182F64`, and extend the lower half down to `0x80180A80`. The `_fin`
record at `0x80180A7C` marks that seam, and `code_801802E0`'s empty run #33
(one of the 0x30 gaps) independently confirms it ends at `0x80180A7C`.

**Two more of the same shape, uninvestigated:** run 25's functions stop at
`0x80155AE4` while `code_8014FE88` is carved through `0x80156B84`; run 26 spans
`main1c` *and* `code_8015B524`.

## The trap when you own a rodata run

splat drops the unreferenced rcsid pair wherever its own ordering happens to
fall — nothing references it, so rodata migration cannot place it. In
`code_80188F90` it landed between two functions in the middle of the file.
**The `D_<stamp>.s` pragma must be moved to the top of the generated `.c` by
hand**, or every literal in the run is emitted 0x24 bytes early. This cost 59
bytes across five functions before it was spotted, and every future TU that
owns a rodata run will hit it.

A gap of exactly 0x30 between consecutive stamps means the file in between
emitted no literals at all, only its stamp.

## The stamps

| # | ROM | vram | gap to previous | carved as |
|---|---|---|---|---|
| 1 | 0x001070 | 0x80100070 |  |  |
| 2 | 0x0010A0 | 0x801000A0 |  |  |
| 3 | 0x001220 | 0x80100220 |  |  |
| 4 | 0x001400 | 0x80100400 |  |  |
| 5 | 0x001600 | 0x80100600 |  |  |
| 6 | 0x001840 | 0x80100840 |  |  |
| 7 | 0x001A70 | 0x80100A70 |  |  |
| 8 | 0x001C30 | 0x80100C30 |  |  |
| 9 | 0x001DC0 | 0x80100DC0 |  |  |
| 10 | 0x002890 | 0x80101890 |  |  |
| 11 | 0x0029A0 | 0x801019A0 |  |  |
| 12 | 0x0029D0 | 0x801019D0 |  |  |
| 13 | 0x002F70 | 0x80101F70 |  |  |
| 14 | 0x002FA0 | 0x80101FA0 |  |  |
| 15 | 0x002FD0 | 0x80101FD0 |  |  |
| 16 | 0x006910 | 0x80105910 |  |  |
| 17 | 0x006940 | 0x80105940 |  |  |
| 18 | 0x006BA0 | 0x80105BA0 |  | (contains code_80139D70 rodata) |
| 19 | 0x006D60 | 0x80105D60 |  |  |
| 20 | 0x006F50 | 0x80105F50 |  | code_801425D0 |
| 21 | 0x0070F0 | 0x801060F0 |  |  |
| 22 | 0x007160 | 0x80106160 |  |  |
| 23 | 0x007440 | 0x80106440 |  |  |
| 24 | 0x007600 | 0x80106600 |  | (contains code_8014F510 rodata) |
| 25 | 0x007890 | 0x80106890 |  | (contains code_8014FE88 rodata) |
| 26 | 0x007EA0 | 0x80106EA0 |  |  |
| 27 | 0x0081C0 | 0x801071C0 |  |  |
| 28 | 0x0084A0 | 0x801074A0 |  |  |
| 29 | 0x008710 | 0x80107710 |  |  |
| 30 | 0x009570 | 0x80108570 |  |  |
| 31 | 0x009780 | 0x80108780 |  |  |
| 32 | 0x009960 | 0x80108960 |  |  |
| 33 | 0x0099A0 | 0x801089A0 |  |  |
| 34 | 0x0099D0 | 0x801089D0 |  | (contains code_80181A40 rodata) |
| 35 | 0x009BA0 | 0x80108BA0 |  |  |
| 36 | 0x00A4F0 | 0x801094F0 |  |  |
| 37 | 0x00A590 | 0x80109590 |  |  |
| 38 | 0x00A600 | 0x80109600 |  |  |
| 39 | 0x00A7D0 | 0x801097D0 |  |  |
| 40 | 0x00A810 | 0x80109810 |  |  |
| 41 | 0x00AA50 | 0x80109A50 |  |  |
| 42 | 0x00B480 | 0x8010A480 |  |  |
| 43 | 0x00B830 | 0x8010A830 |  |  |
| 44 | 0x00C0E0 | 0x8010B0E0 |  |  |
| 45 | 0x00C200 | 0x8010B200 |  |  |
| 46 | 0x00C570 | 0x8010B570 |  |  |
| 47 | 0x00CAC0 | 0x8010BAC0 |  |  |
| 48 | 0x00CCC0 | 0x8010BCC0 |  |  |
| 49 | 0x00CDB0 | 0x8010BDB0 |  |  |
| 50 | 0x00CF40 | 0x8010BF40 |  |  |
| 51 | 0x0F6680 | 0x801F5680 |  |  |
| 52 | 0x0F66B0 | 0x801F56B0 |  |  |
| 53 | 0x0F66E0 | 0x801F56E0 |  |  |
| 54 | 0x0F6710 | 0x801F5710 |  |  |
| 55 | 0x0F6740 | 0x801F5740 |  |  |

## What this means for scheduling work

Ten translation units are carved. The first rodata region holds **50** stamps,
so roughly 40 source files in the main segment are still entirely untouched —
and this table gives each one's rodata run up front instead of costing a
discovery pass per cluster. `code_80188F90` was carved from this table plus the
seam records in about one session, 12 of its 17 functions matching, which is
the intended use.

Pick the next TU the same way: a run whose referencing functions form a
contiguous block, with an SN object record at each end, preferably adjacent to
carved territory. Verify the optimisation level for the TU itself — this ROM
contains both `-O0` and `-O2` files *in adjacent objects*, and inferring it
from a neighbour has been wrong twice.

