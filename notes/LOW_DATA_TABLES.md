# The bottom of .data: three text-less objects

`main_data` was 0x801D41D0..0x801E5890 (71 KB), the bottom of the game's
`.data`, which had never been mapped. With `xref.py` over a verified build,
exactly four addresses in it are referenced:

| address | referenced by |
|---|---|
| 0x801D41D0 | code_80147000: func_80147114 and its callers (acos) |
| 0x801D8FF0 | the same, as the table's middle (index 10000) |
| 0x801DDE20, 0x801DDE22 | code_80147000: func_801473BC, func_801473F8 (atan), func_80147460 |
| 0x801E5840, 0x801E5844 | code_8010C920: func_8010CF54 |

There are no raw pointers into the range and no raw pointers in it. The
layout:

| extent | what | padding behind it |
|---|---|---|
| 0x801D41CC..0x801D41D0 | "V?$b", linker debris (`main_data_pre`) | |
| 0x801D41D0..0x801DDE12 | 20001 u16: acos(i / 10000 - 1) * 20000, truncated; the last entry is 6 where the formula gives 0 | 14 zero bytes to 0x801DDE20 |
| 0x801DDE20..0x801E5838 | u16 [0] = 15626, [1] = 125, then exactly 15626 u16: atan(i / 125) * 40000, truncated (every entry) | 8 zero bytes to 0x801E5840 |
| 0x801E5840..0x801E5888 | nine MemRegion {end, flags}, ended by 0xFFFFFFFF | 8 zero bytes to 0x801E5890, code_8010E0D0's `.data` |

**Three objects, not one.** Each block starts on a 16-byte boundary, and
the zeros behind each reach exactly the next one. That is the linker
starting each object on 16. cc1 never aligns a definition to 16, so the
second table cannot be a second array of the first's file. Each is
therefore its own text-less object:
- `src/code_801D41D0.c`
- `src/code_801DDE20.c`
- `src/code_801E5840.c`

They are named after their `.data` address, as ruled.

**Not code_80147000's**, although it is the tables' only reader: that
object's own `.data` is in its place in link order (0x801ED3E0..). These
lie below everything else in `.data`, so their objects were linked first.
Neither table has a `$Revision:` pair, so neither file included the game's
header. Generated tables are the likely reading.

**The memory map and run 1 (an inference).** Run 1's bare pair (ROM 0x1070)
lies in `.rodata` between code_8010C920's switch table and code_8010E0D0's
run 2. code_8010C920 cannot have written it, because cc1 puts `#ident`
ahead of a jump table. The only other object in that position is SN's
hand-written asm/main.s. The memory map's object is the one whose `.data`
sits in that place, so `src/code_801E5840.c` carries the pair. If the map
was main.s's, run 1 has no owner.

**Splat and the order.** A text-less object's `.data` is placed as a filler
is, hoisted in front of the next sibling with text (code_8010E0D0). That is
why the map could not simply be defined in code_8010C920.c: that object's
sibling is emitted at its text position, the very start of `.data`. The
first table's 14-byte tail starts 2 mod 4, so it is a `bin` in `.data`
order.

**Respelled:** code_80147000 now reads `u16 D_801DDE20[]` with `[0]`,
`[1]` and the body from `D_801DDE20 + 2`. The file had measured that
spelling as identical, and objcheck confirms it. `MemRegion` moved from
code_8010C920.c to include/structs.h, since both files use it.

Verified from a clean split; nothing in 0x801D41D0..0x801E5890 is pinned.

Shift test (`notes/stitchfree/shift_result_low_tables.txt`, a pad at
0x801D41D0, which moves all three): 3,171 of 3,171 symbols moved and 27 of
27 references followed. The one raw word-aligned hit in `.data`, ROM
0xD9A8C, is two acos entries side by side (0x801D, 0x801B); the rest are in
the asset pack.
