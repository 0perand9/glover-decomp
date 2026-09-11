# Translation-unit map from the rcsid stamps

Every source file in this ROM emits the same pair of rcsid strings,
`$Revision: 1.17 $\0$Revision: 1.49 $\0` (0x24 bytes), into its own `.rodata`
run. Scanning `baserom.z64` for that pair finds **55** of them, every one
16-byte aligned. That is a count of the source files, and each stamp bounds one
file's rodata.

Generate this table with:

    python -c "import re;rom=open('baserom.z64','rb').read();
    print([hex(m.start()) for m in re.finditer(rb'\$Revision: 1\.17 \$\x00\$Revision: 1\.49 \$\x00',rom)])"

## How far to trust it

Confirmed: `code_801425D0`'s rodata range, which was derived the expensive way
(reference closure over the TU's functions), starts at ROM 0x6F74 — exactly its
stamp at 0x6F50 plus the 0x24-byte pair. So for that file the rule
"rodata run = [stamp, next stamp), literals begin at stamp+0x24" is exact.

Not confirmed generally: `code_80139D70` (rodata 0x6C00) and `code_80181A40`
(rodata 0x9AA0) do **not** line up with a stamp the same way. Either those two
declared ranges cover only part of the file's run, or some files emit the stamp
somewhere other than the head. **Treat a stamp as a strong prior on a boundary,
not as proof.** The reference-closure method in HANDOFF.md is still what
settles a boundary; this table tells you where to point it.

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

Five translation units have carved rodata. The first rodata region holds **50**
stamps. So roughly 45 source files in the main segment are still entirely
untouched, and this table gives each one's rodata run up front instead of
requiring a discovery pass per cluster.

