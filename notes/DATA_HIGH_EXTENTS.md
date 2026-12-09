# The upper game objects' globals: extents and evidence

Step 1 of `notes/STITCH_FREE.md` for the game objects whose text is at or
above 0x8014F400 (`code_8014F400` .. `code_801BB710`, and `copy.c`). Each
object gets a section here before its `.data`/`.bss` are defined, in the form
of `notes/code_80133E60_GLOBALS.md`.

## How the references were collected

`notes/stitchfree/xref.py dump` on a verified build, then, per address of
`.data` (0x801D41D0..0x801F5680) and `.bss` (0x801F5680..0x802B0D10), the set
of objects whose relocations resolve to it (HI16 rows dropped, as `census.py`
does). After the 2026-12-07 session every game function is C except
`func_80191284`, so almost every reference has a C declaration whose type can
be read; "#" below marks a reference from a blob (a raw word in `.data` that
splat turned into a relocation).

## What the map of the region looks like

Read in address order, the referenced addresses fall into three bands:

| band | `.data` | `.bss` | shape |
|---|---|---|---|
| lower objects | ..0x801ED668 | ..0x8028F72B | not this note's |
| **the shared middle** | 0x801ED670..0x801EF47C | 0x8028F780..0x802903B4 | blocks of `14F400`, `150110`, `155B90`, `15C350`, `162BE0`, `165340` interleave with variables that ten to twenty objects use (the game state, the player, the camera). Who DEFINED most of these is not decided by references; a text-less object (a "globals" file) is possible |
| **the per-object top** | 0x801EF480..0x801F263C | 0x802903C0..0x802AB009 | one block per object, ascending with the text: `1779C0`, `179810`, `17F25C`, `180A80`, `182090`, `188F90`, `18B310`, `18E380`, `191120`, `19A990`, `1A6820`, `1A8E30`, `1AE510`, `1B4010`, `1B6370`, `1B7B40`, `1BB710` |

Above the last game block, `.data` from 0x801F2640 is the RSP microcode's
data (`D_801F2640` and `D_801F2E40` are handed to the graphics task as
`ucode_data` by `code_80139D70`), then, from 0x801F3E00 to 0x801F46D0, the
data of the three IDO-built audio objects at 0x801BF800..0x801C4030
(notes/FUNCTION_REGIONS.md, found after this note was begun), whose `.bss`
starts at 0x802AB010. Those objects also own `.data` 0x801F0000..0x801F008C,
inside the band below, and are out of scope until the owner decides how they
are built: nothing here touches those ranges, and the fillers that hold them
(`main_data_r18b`, `main_data_r50z`, `main_bss_r50z`) are left whole there.

So the work goes from the top down: there the blocks are clean and ownership
by reference is good evidence; the middle needs the types settled first.

`src/copy.c` (vram 0x801CB2D0, one byte-copy loop) references no global and
has no data or bss. Nothing to do.

## code_801BB710 (the cheat codes)

### `.data`: `[0x801F2190, 0x801F263C)`, 0x4AC bytes

| address | size | bytes | type (definition) | references |
|---|---|---|---|---|
| *0x801F218C* | 4 | 00004010 | | none. Not claimed: linker fill in front of a 16-byte boundary (`code_801B7B40`'s last referenced word is 0x801F2180) |
| 0x801F2190 | 4 | 0 | `s32` | 801BB710 only |
| 0x801F2194 | 4 | 12 | `s32` | 801BB710 only (func_801BC240) |
| 0x801F2198 | 8 | FF x8 | `u8[8]` | 801BB710, 8011C7F0, 8012C5E0. (0x801F2197 is `D_801F2198 - 1`, the `[count - 1]` index, not a variable) |
| 0x801F21A0 | 1 | 0 | `u8` | 801BB710, 801AE510 |
| 0x801F21A1 | 1 | 0 | `u8` | 801BB710, 8011C7F0 |
| *0x801F21A2* | 2 | 0 | cc1's `.align 2` before the pointer | none |
| 0x801F21A4 | 4 | 0 | `Entry *` | 801BB710, 80139D70 (as `s32`, tested against 0) |
| 0x801F21A8 | 4 | 1 | `s32` | 801BB710, 80112830 |
| 0x801F21AC | 0x10 | 4 x {s16, s16} | `PairAC[4]` | 801BB710, 8019A990 |
| 0x801F21BC | 0x478 | 26 x 0x2C | `Cheat[26]` | 801BB710, 8012C5E0; `D_801F21DC` (= +0x20, record 0's sequence) by 8019A990 |
| 0x801F2634 | 4 | 000A008E | **unknown**, `u8[4]` | **none** |
| 0x801F2638 | 4 | 20 | `s32` | 801BB710 only |
| *0x801F263C* | 4 | 00004810 | | none. Not claimed: fill in front of the microcode data at 0x801F2640 |

Lower boundary: every address from 0x801F2190 up is referenced by this object
(with others), and the block below is `code_801B7B40`'s, whose last
referenced word is 0x801F2180 (a 16-byte Gfx-sized slot running to
0x801F218C). 0x801F2190 is a multiple of 16; the word in front of it,
0x00004010, has the shape of the one behind the block, 0x00004810: neither
is zero, nothing references either, and each sits directly in front of a
16-byte boundary where a new owner begins. Read as the original linker's
unzeroed fill (`notes/TU_MAP.md`); not claimed.

Upper boundary: 0x801F2640 is the microcode's (above). The one unreferenced
word inside, 0x801F2634, has to be defined because `D_801F2638` sits behind
it; it is declared as four bytes, as the evidence allows.

The 26 records: 0x801F21BC + 26 x 0x2C = 0x801F2634 exactly, and each
record's name ends in NULs to +0x20, its eight sequence bytes are each 0..3
(func_801BB8D4's button numbers), and its last word is 0 or 1, which is
func_801BB9AC's switch/message test. The 27th "record" would start with the
bytes 000A008E, which are none of those.

### `.bss`: `[0x802AAFF0, 0x802AB009)`

| address | size | type | references |
|---|---|---|---|
| 0x802AAFF0 | 9 (9..12) | `u8[]`, the entered code as glyphs | 801BB710, 8012C5E0 |
| 0x802AAFFC | 4 | `s32` | 801BB710 only |
| 0x802AB000 | 9 (9..0x10) | `u8[]`, the scrolled copy | 801BB710 only |

Lower boundary: `code_801B7B40`'s last referenced byte is 0x802AAFEA;
0x802AAFF0 is the next multiple of 16. Upper: the IDO audio objects' `.bss`
begins at 0x802AB010 (notes/FUNCTION_REGIONS.md), so `D_802AB000` is at most
0x10 bytes; nothing references 0x802AB009..0x802AB00F. The minimum sizes are what the code
writes ([0..8] of the first; memcpy of 8 and a string read of the second,
which needs its [8] to be zero); anything larger is not shown by the ROM, so
the rest stays in the filler `main_bss_r50z`.

### Pins

`D_801F21A1` (1 mod 4) was written into `undefined_syms_auto.txt` and is now
`defined:True` in `symbol_addrs.txt`; `D_801F21AC` and `D_801F21BC` have their
sizes there. `D_801F2197 = 0x801F2197;` is still generated and is harmless: no
object names it (the one access is `D_801F2198 - 1`). `D_801F21DC` is
`D_801F21BC + 0x20` in `hardcoded_syms.txt`, a debt of `code_8019A990.c`.

### Shift test (`notes/stitchfree/shift_obj.sh`, at 966fea7)

16 bytes in at the head of the object's `.data` and of its `.bss`: 2915
symbols defined by objects in the shifted region all moved as expected; all
66 references to this object's globals followed; `D_801F21DC` (an offset)
moved; the one number left is `D_801F2197`, which nothing names. No word of
the image changed that is not a relocation site. Raw words holding an address
in the extents: 481 are halves of relocated `lui`s; one word-aligned
(ROM 0x232258) and nine unaligned hits are in the RSP microcode's text
(ROM 0xC3FC2..0xC4F1A) and the asset pack, none of them a boundary of a
variable here except by chance (0x801F21FD, 0x801F2631 are odd addresses).

## code_801B7B40 (hints, beams, launchers, shake, trails, weather)

### `.data`: `[0x801F20F0, 0x801F2180)` defined; 0x801F2180 left in the filler

| address | size | bytes | type | references |
|---|---|---|---|---|
| *0x801F20EC* | 4 | 00004010 | | none: fill in front of the 16-byte boundary; `code_801B6370`'s block ends below it |
| 0x801F20F0 | 1 | 0 | `u8` (variables.h) | 801B7B40, 8011C7F0, 80133E60 |
| 0x801F20F4 | 0xF | five RGB triples | `u8[5][3]` | 801B7B40 only (+0, +1, +2) |
| 0x801F2104 | 4 | 0 | `s32` | 801B7B40 only |
| 0x801F2108 | 4 | 0.0 | `f32` | 801B7B40 only |
| 0x801F210C | 1 | 0 | `u8` | 801B7B40 only |
| 0x801F2110..0x801F211C | 4 x 4 | 10, 60, 0.1, 0.05 | `f32` each | 801B7B40 only |
| 0x801F2120 | 0x10 | the trail vertex | `Vtx` | 801B7B40 only |
| 0x801F2130 | 0x50 | ten commands | `Gfx[10]` | 801B7B40 only (the G_DL in func_801BB0A4) |
| 0x801F2180 | 1 | 0 | `u8` | 801B7B40 only. **Not defined**: see below |
| *0x801F2181..0x801F218F* | 15 | 0 x11, then 00004010 | | none |

The display list was decoded command by command against F3D's encoding (the
annotation at each line); ten commands, the last `gsSPEndDisplayList()`,
ending exactly at 0x801F2180. The colours: the extent (15 bytes, then the
s32 at 0x801F2104 on its word) is what fixes five triples; how func_801BB5C4
picks among them the table does not show.

`D_801F2180` is this object's by reference, but the bytes behind it up to
code_801BB710's block are not anyone's (eleven zeros, then the fill word), so
the object's `.data` really ends at 0x801F2181. A `data` subsegment cannot
start there (spimdisasm works in whole words), and `--pad-data16` would emit
zeros where the ROM has 00004010. So the byte stays `extern`, in
`main_data_r49z` with the pad, exactly as code_80182090 leaves its s16 at
0x801EFD44. It costs one variable that is a declaration and could be a
definition; no address depends on it.

### `.bss`: NOT DEFINED, blocked by the header rule

The block is `[0x802AA700, 0x802AAFEB)`: s16 0x802AA700, Quake 0x802AA708,
ObjB 0x802AA720, s32 0x802AA794, void *[2] 0x802AA798, ListO 0x802AA7A0,
ObjB 0x802AA828, ObjB 0x802AA8A0, ListP 0x802AA918 (count at 0x802AA9D0),
four unreferenced bytes at 0x802AA9D4 (or a ListP padded to 0xC0), Cue *
0x802AA9D8, ListQ 0x802AA9E0 (count at 0x802AAF58), ListN 0x802AAF60 (count
at 0x802AAFD0), Weather 0x802AAFD8. That is consistent with the 2/4/8 ladder
everywhere except 0x802AA9D4. Below it nothing is referenced from 0x802A2108
(code_801B6370's last byte) to 0x802AA700.

**Unblocked (feat/shared-types, 2026-12-09):** every type is now shared
(`ObjB`, `Tip`/`ListP`, `TipLine` for the 8-byte `Cue`, `NodeQ`/`ListQ`) and
`include/variables.h` declares all thirteen as one run in address order, so
the file can define them without a header change. What follows is how it
stood before.

What stopped it: `include/variables.h` already declares four of these
(`D_802AA708` Quake, `D_802AA7A0` ListO, `D_802AAF60` ListN, `D_802AAFD8`
Weather), so by the rule at its top it must declare all of them, in address
order, once the file defines them. The others are of types that are still
per-file: `ObjB` is typedef'd in ten files, `Tip` in three, `Cue` means a
different record in `code_801779C0.c`, `NodeQ` a different one in
`code_80165340.c`, and `code_8011C7F0.c` declares `D_802AA918` and
`D_802AA9E0` as `Link`. Declaring them in the header needs those reconciled
first (notes/reconcile/), or the four taken back out of the header, which
edits lower objects' files. Left for that decision.

### Shift test (`.data` only, at d08ba0d)

2928 symbols in the shifted region moved as expected; all 51 references to
the object's globals followed; no name of the object is a number; no raw word
in the image holds an address in `[0x801F20F0, 0x801F2180)`.

## code_801B6370 (the particle system)

### `.data`: `[0x801F1B20, 0x801F20E4)`, 0x5C4 bytes

| address | size | type | references |
|---|---|---|---|
| *0x801F1B18* | 8 | | none: `02001D00 00007F4D`, fill behind code_801B4010's block (its last referenced word is 0x801F1B14) |
| 0x801F1B20 | 4 | `s32` = 0 | 801B6370 only |
| 0x801F1B24 | 0x260 | `PclTex[38]` | 801B6370; 8010E0D0, 8011C7F0, 80112830, 80117020 (records by address); the WidgetDesc tables of other objects at 0x801EFD64.. and 0x801F0280.. (raw words in the blobs) |
| 0x801F1D84 | 0x180 | `WidgetDesc[24]` | 801B6370 only |
| 0x801F1F04 | 0x1E0 | `PclKind[24]` | 801B6370 only |
| *0x801F20E4* | 0xC | | none: 8 zero bytes and the fill word 00004010 in front of code_801B7B40's block at 0x801F20F0 |

Counts: 38 textures is the ROM's loop bound (`slti $v0,$s5,0x26` at
0x801B6534) and 0x260 bytes is exactly the distance to 0x801F1D84; 24 kinds is
func_801B66D4's clamp (0x17) and both 0x180 = 24 x 0x10 and 0x1E0 = 24 x 0x14
are exactly the distances to the next table and to the pad. Every texture's
name ends in NULs to +8 and every frames pointer is zero; every non-zero
WidgetDesc pointer is 0x801F1B24 + k x 0x10 for k < 38, written as
`(WidgetSub *)&D_801F1B24[k]`.

The references from 801B6370 to 0x801F1B14 and 0x801F1B18 are
`D_801F1B24[i - 1]` (addends -0x10, -0xC), not variables.

### `.bss`: `[0x8029FA80, 0x802AA700)`

`ActBeh D_8029FA80[120]` then `Pcl D_802A2000[120]`: 120 x 0x50 =
0x2580 ends exactly at 0x802A2000, and 120 x 0x120 = 0x8700 ends exactly at
0x802AA700, where code_801B7B40's first variable is. Below, code_801B4010's
last referenced address is 0x8029FA70. Only element 0's members are referenced
by absolute address; nothing else lies in the 0x85F9 bytes splat had as one
label behind 0x802A2107.

### Names inside

`D_801F1BE4`, `D_801F1CD4`, `D_801F1CE4`, `D_801F1D34` (records 12, 27, 28,
33, which code_8011C7F0, code_80112830 and code_80117020 declare as arrays of
their own) are offsets in `hardcoded_syms.txt`. The sizes in
`symbol_addrs.txt` make every other name inside the tables (the blobs' raw
pointers into the textures among them) an offset.

### Shift test (at a8db19d)

2892 symbols moved as expected; the four offset names moved; all 113
references followed; no name of the object is a number. **One raw word does
not follow**: ROM 0xF2908 (vram 0x801F1908) holds 0x801F1EE4, which is
`&D_801F1D84[22]`, inside code_801A8E30's table of records (the ones holding
function pointers 0x801AADDC / 0x801AB88C). splat left it as a `.float`
because nothing gave it a reason to symbolise the word. It is the stitch
`census.py` counts ("6 into .data"): it goes when that table is defined in C
with `&D_801F1D84[22]` as the initialiser (code_801A8E30 is in this scope;
see its section). The other word-aligned hits are in the asset pack (ROM
0x10B74C and up) and in instruction streams; none of them is a pointer.

## code_801B4010 (the ball)

### `.data`: `[0x801F1B00, 0x801F1B18)`

| address | size | bytes | type | references |
|---|---|---|---|---|
| *0x801F1AF8* | 8 | 00000000 400030C0 | | none; fill behind code_801AE510's last word (0x801F1AF4) |
| 0x801F1B00 | 4 | 6.0 | `f32` | 801B4010 only |
| 0x801F1B04 | 4 | 10 | `s32` | 801B4010 only (a particle kind) |
| 0x801F1B08 | 4 | -6.0 | `f32` | 801B4010 only |
| 0x801F1B0C | 4 | 0000FF00 | **unknown**, `u8[4]` | none |
| 0x801F1B10 | 2 | 920 | `u16` | 801B4010 only (`lhu`) |
| *0x801F1B12* | 2 | 0 | cc1's `.align 2` | |
| 0x801F1B14 | 4 | 0 | `s32` | 801B4010; 801B6370's one hit is `D_801F1B24[i - 1]` |
| *0x801F1B18* | 8 | 02001D00 00007F4D | | none; fill in front of code_801B6370 |

### `.bss`: `[0x8029FA70, 0x8029FA74)`

One `s32`, 801B4010 only. Below, code_801AE510's last referenced address is
0x8029FA60 (an `s32`/pointer two files use); above, the twelve bytes up to
code_801B6370's block at 0x8029FA80 are referenced by nothing and stay in
the filler.

### Shift test (at 8d546e7)

2901 symbols moved as expected; all 13 references followed; no name of the
object is a number; no raw word holds an address in either extent.

## code_801AE510 (the ball's handling)

### `.data`: `[0x801F1A90, 0x801F1AF8)`

| address | size | bytes | type | references |
|---|---|---|---|---|
| *0x801F1A88* | 8 | 0.008f, "    " | | none. The float is unreferenced and probably code_801A8E30's last variable; the spaces are fill. Not claimed |
| 0x801F1A90 | 4 | 0.003 | `f32` | 801AE510 only |
| 0x801F1A94 | 4 | 0.003 | `f32` (variables.h) | 801AE510, 80133E60 |
| 0x801F1A98 | 0xC | 7, 9, -1, 12, -1, -1 | `s16[6]` (variables.h) | 801AE510, 80165340 |
| 0x801F1AA4 | 2 | -1 | `s16` | 801AE510 only |
| *0x801F1AA6* | 2 | 0 | cc1's `.align 2` | |
| 0x801F1AA8 | 0x10 | eight halfwords | `s16[8]` | 801AE510 only |
| 0x801F1AB8 | 0x10 | eight halfwords | `s16[8]` | 801AE510 only |
| 0x801F1AC8..0x801F1AD4 | 4 x 4 | 0.05, 1, 20, 2 | `f32` each | 801AE510 only |
| 0x801F1AD8 | 0xC | 2.1, 4.1, 6.1 | `f32[3]` (the RULING NEEDED at the site stands) | 801AE510 only |
| 0x801F1AE4 | 4 | 3 | `s32` | 801AE510 only |
| 0x801F1AE8..0x801F1AF4 | 4 x 4 | 0.3, 0.3, 16.5, 6 | `f32` each | 801AE510 only |
| *0x801F1AF8* | 8 | 0, 400030C0 | | none; the zero word could be an unused variable, the second is fill. Not claimed |

The two eight-halfword tables are indexed by the ball kind; whether their
last (zero) halfword is an element or alignment is not shown.

### `.bss`: NOT DEFINED

The object's block is the ball's state, `[0x8029F430?, 0x8029FA64)`, and its
lower end is not settled: 0x8029F398..0x8029F3AC are referenced only by
code_80165340 and 0x8029F428 only by code_8018B310, between code_801A8E30's
0x8029F394 and this object's first own word 0x8029F430. The block holds the
records eighteen other objects use (`D_8029F468` Unk164, `D_8029F5D8` Actor[],
the ball `D_8029F978` with the members other files name as globals
0x8029F9A0..0x8029FA60). `include/variables.h` declares several of them
already, so the header rule needs every one there, with types the other
files agree on; that is reconcile work, not done here.

## code_801A8E30 (bullets)

### `.data`: `[0x801F0280, 0x801F1A88)`, 0x1808 bytes

| address | size | type | references |
|---|---|---|---|
| *0x801F027A* | 6 | | none: "DU?$ch", fill behind code_801A6820's last bytes (0x801F0278/9) |
| 0x801F0280 | 0xB0 | `WidgetDesc[11]` | no instruction of this object; the kinds' sprite pointers (raw words in the old blob, 0x801F0348..), code_80191120 ([4]) and code_8012C5E0 ([10]) |
| 0x801F0330 | 0x1680 | `Kind[30]` | 801A8E30 (39 + five members by name), 801425D0 (its `Slot` view), 8019A990 ([13].unkB0) |
| 0x801F19B0 | 2 | `s16` = 10 (variables.h) | 801A8E30, 80165340 |
| 0x801F19B2 | 2 | `s16` = 4 | 80165340 only |
| 0x801F19B4 | 4 | `s32` = 600 | 801A8E30 only |
| 0x801F19B8, 0x801F19BC | 4 + 4 | `s32` = 0 (variables.h) | 801A8E30, 80182090, 8019A990, 8012C5E0 |
| 0x801F19C0 | 0x88 | `Rgb[17]` (variables.h) | 801A8E30, 8011C7F0, 8014A5C0 |
| 0x801F1A48 | 4 | **unknown**, `u8[4]` = 0 | none |
| 0x801F1A4C..0x801F1A84 | 15 x 4 | `f32` each | 801A8E30 (1A6C also 8011C7F0, 80191120) |
| *0x801F1A88* | 8 | 0.008f, "    " | none. Not claimed: the float may be this object's last variable, the spaces are fill |

The table at 0x801F0280 is given to this object, not to code_801A6820 below
it: nothing in code_801A6820 references it, this object's own kinds point
into it (their first sprites are entries 1 and 2, 0x801F0290 and
0x801F02A0), and it begins on the 16-byte boundary after code_801A6820's last
referenced byte and six bytes of fill. 30 kinds is func_80142A10's loop
(code_801425D0) and 0x1680 is exactly 0x801F19B0 - 0x801F0330; seventeen
palette entries is the room up to the unreferenced word at 0x801F1A48.

Every record's model name at +0x00 ends in NULs to +0x10 and its skeleton
pointer at +0x10 is zero; every sprite pointer is an entry of 0x801F0280 or,
once (record 29), entry 22 of code_801B6370's 0x801F1D84; every routine
pointer is one of the 27 functions of this object (`func_801AB0A4` takes no
argument and stands in an on-hit slot: converted, as the comment says). The
`pad98` word of `Kind` held 10.0 or 6.0 in five records, so it is a member,
`f32 unk98`, which no instruction reads.

Names: `D_801F02C0`, `D_801F0320`, `D_801F0DA0` (other files) and
`D_801F0F0C`, `D_801F1760`, `D_801F18CE`, `D_801F1998` (this file's matched
functions, free-standing) are offsets in `hardcoded_syms.txt`;
`D_801F19B2` is `defined:True`. `D_801F19B6` is still generated as a number;
nothing names it (it is `D_801F19B4 + 2`).

### `.bss`: NOT DEFINED

`D_8029F210` (the bullet list, five objects), 0x8029F214 and the word
0x8029F394 (three objects) are this object's by position; the block's upper
end is not settled (0x8029F398..0x8029F3AC are referenced only by
code_80165340, 0x8029F428 only by code_8018B310). Left with code_801AE510's
block, which has the same question.

### Shift test (`.data` only, at a901206)

2945 symbols moved; the seven offset names moved; all 146 references
followed; the one number is `D_801F19B6`, which nothing names. Every raw hit
is in the asset pack or the microcode. The word at 0x801F1908 that the
code_801B6370 test found not following is now `&D_801F1D84[22]`, a
relocation.

## code_8019A990 (the enemies)

### `.data`: `[0x801F01B0, 0x801F0228)` defined; 0x801F0228 left in the filler

29 scalars and one `u8[5][3]`, every one referenced by this object only,
each group by one function (the comments at the definitions name them). In
front: code_80191120's last variable is the f32 at 0x801F01A0 and
0x801F01A4..0x801F01AF is fill ("XZ.?uflow@?$"). Two `.align 2` pads are
cc1's (none here: the s16 run is four, the colour table is followed by an
s32 on its word after one pad byte at 0x801F021B).

The object's last variable, `s16 D_801F0228[3]` = {1, 5, 15} (indexed by the
hub chicken, func_801A6170), ends at 0x801F022E, and the two bytes behind it
are fill ("ar") in front of code_801A6820's block at 0x801F0230. A `data`
subsegment cannot start at 0x801F022E, so the array stays `extern` in
`main_data_r41z` (the code_80182090 precedent).

`D_801F01BA` and `D_801F01BE` are `defined:True` and `D_801F020C` has its
size in `symbol_addrs.txt`; no name in the range is a number after the split.

### `.bss`: NOT DEFINED

The object's block is roughly `[0x80299930, 0x8029F164)`, interleaved with
references from code_80191120, code_801A8E30 and code_8012C5E0 at its low end
(0x80299930..0x802999E8), so its lower boundary needs the code_80191120
block settled first. Not attempted.

## code_801A6820 (footprints, shadows)

### `.data`: `[0x801F0230, 0x801F0278)` defined; 0x801F0278/9 left in the filler

| address | size | bytes | type | references |
|---|---|---|---|---|
| *0x801F022E* | 2 | "ar" | | fill behind code_8019A990's `s16[3]` |
| 0x801F0230 | 2 | 0 | **unknown**, `u8[2]` | none |
| 0x801F0232 | 2 | 0 | `s16` | 801A6820 only (func_801A6FD0 stores) |
| *0x801F0234* | 4 | 0 | cc1's `.align 3` ahead of the quad | |
| 0x801F0238 | 0x40 | four vertices | `ShadQuad` (variables.h) | 801A6820 (address x4), 801425D0 (whole copy) |
| 0x801F0278, 0x801F0279 | 1 + 1 | 0x78, 0x50 | `u8` each | 801A6820 only. **Not defined**: end off a word boundary in front of fill |
| *0x801F027A* | 6 | "DU?$ch" | | fill in front of code_801A8E30's block |

`D_801F0238` was `MtxF` in `include/variables.h` and `ActShad.unk10` (owner
ruling 2026-12-09 to retype it to the vertex data its bytes are, kept only if
code_801425D0 stays byte-identical). Its bytes are four `Vtx_t`: positions
(+-1, 0, +-1), flag 0, texture coordinates 0/0x400, cn (0, 127, 0, 255).
Measured with objcheck: a struct of four bare `PtclVtx` (2-aligned) changes
code_801425D0 in eight functions (the 0x40-byte copy in func_80142700 stops
being four-word lw/sw steps and everything behind moves); the same four
inside the SDK `Vtx`'s union with `long long` (8-aligned) gives all 181
objects identical. So `ShadQuad` (include/structs.h, placed just ahead of
`ActShad`, with `PtclVtx` moved up with it) is that, and the 8-alignment
also explains the four zero bytes at 0x801F0234 as cc1's own `.align 3`.

### `.bss`: not done

`D_8029F170` (the footprint list `PtclList`, three objects), 0x8029F174 and
0x8029F200 are this object's. It is next to code_8019A990's and
code_801A8E30's blocks, which wait for feat/shared-types; done with them.

### Shift test (at 9c2abc0)

3007 symbols moved; all 6 references followed; no name of the object is a
number; one unaligned raw hit, not a pointer.

## code_80191120 (the enemies' common code): the rest of its `.data`

### `.data`: `[0x801EFDD0, 0x801F01A4)` (was only the name table)

| address | size | type | references |
|---|---|---|---|
| *0x801EFDC4* | 0xC | | "flags@@YA?AU", fill behind code_8018E380's `D_801EFDC0` |
| 0x801EFDD0 | 4 | `GaribGp *` = NULL | 80191120 (x8), 80182090 (as `s32`, a store of 0) |
| 0x801EFDD4..D9 | 6 x 1 | `u8` C8 C8 C8 08 01 3C | 80191120 only |
| 0x801EFDDC, 0x801EFDE0 | 4 + 4 | `f32` 4.0, 0.7 | 80191120 only |
| 0x801EFDE4 | 0x2C4 | `NmeType[59]` | 80191120, 80182090, 8018E660, 8019A990 (offsets of the base); as names of members: `D_801EFDE8` (8018E660, 801AE510, 801BB710), `D_801EFE48` (801A8E30), `D_801F00A0` (80165340, 80191120) |
| 0x801F00A8 | 0xEC | `u8 *[59]` (already defined) | |
| 0x801F0194 | 4 | `Unk300 *` = `D_802996E8` | **none** (a raw pointer word) |
| 0x801F0198 | 4 | `s32` = 0 (variables.h) | eleven objects |
| 0x801F019C | 4 | **unknown**, `u8[4]` 0A 00 00 00 | none |
| 0x801F01A0 | 4 | `f32` 2.0 | 80191120 only |
| *0x801F01A4* | 0xC | | "XZ.?uflow@?$", fill in front of code_8019A990's block |

Owner: the block is between code_8018E380's word (0x801EFDC0) and
code_8019A990's block (0x801F01B0), both ends on 16-byte boundaries after
fill; every address in it is referenced by this object or holds its tables.
code_8018E660, whose text lies between code_8018E380 and this object, has no
address in it that it alone references, so nothing places a block of its own
here. 59 enemy-type records x 12 = 0x2C4 ends exactly at the name table, and
59 is the name table's count; each record is (flags, scale, a word handed to
func_8018E260).

**The IDO audio objects' range.** notes/FUNCTION_REGIONS.md gives those
objects `.data` 0x801F0000..0x801F008C. That range is records 26..37 of this
table: no relocation of the three IDO objects (or of anything else) targets
an address in it (xref.py on the merged build: the only references into
[0x801EFDD0, 0x801F01A4) are the ones above), the IDO objects' assembly names
no symbol below 0x801F3E00, and the 12-byte (flags, scale, word) pattern
runs through it unbroken from 0x801EFDE4 to 0x801F00A8. So it is taken as
this object's; flagged for the driver.

### Shift test (at 1b14281)

3055 symbols moved; the five offset names moved; all 161 references
followed; no name of the object is a number; the raw hits are in the asset
pack.

## code_80188F90, code_8018B310, code_8018E380: three small blocks

Between code_80182090's table (ending with its s16 at 0x801EFD44) and
code_80191120's block (0x801EFDD0), the words are:

| address | bytes | owner | type | references |
|---|---|---|---|---|
| *0x801EFD48* | "@?$basic" | | fill | |
| 0x801EFD50 | 0 | **code_80188F90** | `s32` (variables.h) | 80188F90 x7, 80139D70 |
| *0x801EFD54* | "eambuf@DU?$c" | | fill | |
| 0x801EFD60 | 6 | **code_8018B310** | `s16` | 8018B310 only |
| 0x801EFD62 | 145 | 8018B310 | `s16` | 8018B310 only |
| 0x801EFD64 | 4 x 0x10 | 8018B310 | `WidgetDesc[4]` (variables.h) | 8018B310, 80165340, 80182090, 80191120, 801BB710 |
| 0x801EFDA4 | 10, 13, 13, 0 | 8018B310 | `f32[4]` | 8018B310 only |
| 0x801EFDB4, 0x801EFDB6 | 0, 0 | 8018B310 | `s16` | 8018B310 only |
| 0x801EFDB8 | 8 | 8018B310 | `s16`, **not defined** (ends off a word boundary) | 8018B310 only |
| *0x801EFDBA* | "@Z.?se" | | fill | |
| 0x801EFDC0 | 20 | **code_8018E380** | `s32` (variables.h) | 8018E380 x3, 8011C7F0 |
| *0x801EFDC4* | "flags@@YA?AU" | | fill | |

Each block starts on a 16-byte boundary after fill whose shape is the
linker's (MSVC-mangled fragments), and each owner is the one object of the
group that references every word of it; the other referencers are lower
objects (80139D70, 8011C7F0) or users of the shared sprite table. Text order
(188F90 < 18A9D0 < 18B310 < 18E380 < 18E660) agrees with the data order, and
code_8018A9D0 and code_8018E660 have no address here that they alone use,
so they contribute no `.data` and the chain needs nothing from them.

`D_801EFD64[4]`: four entries is the extent (the f32 table follows at
+0x40) and the garib kinds the f32 table is indexed by; every pointer is a
record of code_801B6370's `D_801F1B24` ([12], [35], [19], [36]), written as
`(WidgetSub *)&D_801F1B24[k]`. The fourth rest height is 0.0, an element by
the same count.

Shift tests (at d4a954b, each from a verified build): code_80188F90 8/8
references followed, code_8018B310 25/25, code_8018E380 4/4; every symbol in
the shifted region moved; no raw word holds an address in any of the three.

## code_80179810, code_8017F25C, code_80180A80: three small blocks

| address | bytes | owner | type | references |
|---|---|---|---|---|
| *0x801EFC74* | "nip@H@@H@Z.?" | | fill (behind code_801779C0's block) | |
| 0x801EFC80 | 01 02 00 | **code_80179810** by position | `s8[3]` (variables.h) | 8015C350, 8019A990 |
| *0x801EFC83* | 00 | | cc1's `.align 2` | |
| 0x801EFC84 | 1.0f | code_80179810 | `f32` | 80179810 only |
| *0x801EFC88* | "$basic_f" | | fill | |
| 0x801EFC90..0x801EFC92 | 00 02 02 | **code_8017F25C** | `u8` x3 (C92 in variables.h) | 8017F25C; C92 also 8010E0D0, 80114740, 8011C7F0 |
| *0x801EFC93* | 00 | | cc1's `.align 2` | |
| 0x801EFC94 | 00 09 00 0B | 8017F25C | `u8[4]` | 8017F25C only |
| 0x801EFC98, 0x801EFC9C | 0 | 8017F25C | `s16[2]` each | 8017F25C only |
| 0x801EFCA0 | 00 | **code_801802E0** | `u8`? | 801802E0, 80180A80. **Not defined**: a byte in front of fill ("rait s@D@@@@MAEP") |
| 0x801EFCB0 | 00000001 | **code_80180A80** by position | **unknown**, `u8[4]` | none |
| 0x801EFCB4..0x801EFCBC | | 80180A80 | `Plat *`, `s32`, `s32` | 80180A80 only |

Placement by position, the rule each of these rests on: an object's `.data`
starts on a 16-byte boundary and fill lies only between objects. So the word
0x801EFC84, which code_80179810 alone references, belongs to the block that
starts at 0x801EFC80, and the axis array in front of it with it, although
code_80179810 does not read the array (the two users are lower objects; the
array cannot be theirs without their blocks being out of text order). The
same for the unreferenced word 0x801EFCB0 in front of code_80180A80's three.
The byte 0x801EFCA0 sits alone between fill on both sides, so it is one
object's whole `.data`; code_80180A80's block begins after the fill behind
it, so it is code_801802E0's. It cannot be defined (a byte, with a filler
behind it) and stays extern.

Shift tests (at aabf765, each from a verified build): code_80179810 8/8
references followed, code_8017F25C 47/47, code_80180A80 18/18; every symbol
in the shifted region moved; no raw word holds an address in any of them.

## code_80182090: the rest of its `.data`

`[0x801EFCC0, 0x801EFD44)` now defined (was the table at 0x801EFD08 only):
three `Vec3f` (0x801EFCC0 this object only; 0x801EFCCC and 0x801EFCD8,
variables.h, also 8011C7F0 and 801AE510), one unreferenced zero word
(0x801EFCE4, `u8[4]`), the level's `Vent *`, `Cameo *`, `Actor *` (this
object only), an `f32` (op 0xB7), the three checkpoint words 0x801EFCF8..
0x801EFD00 (variables.h; up to ten objects read them) and the `Buzzer *`. All
zero but `D_801EFD00` = -1.

Owner: the block starts directly behind code_80180A80's sixteen bytes with no
fill between (0x801EFCC0, a 16-byte boundary); every word except the
unreferenced one is referenced by this object, and the words only other
objects reference (8011C7F0 reads D_801EFCD8's y and z) are members of its
variables. It ends at its s16 `D_801EFD44`, which stays extern as before.

Shift test (at 87a3862): 3084 symbols moved; all 168 references followed;
no name of the object is a number; no raw word holds an address in it.

## code_801779C0 (the music player)

### `.data`: `[0x801EF480, 0x801EFC74)`

| address | size | type | references |
|---|---|---|---|
| *0x801EF47C* | 4 | "ic_f", fill behind code_80165340's last word (0x801EF478) | |
| 0x801EF480 | 4 | `s32` 800 (variables.h) | 801779C0 x7, 8011C7F0 |
| 0x801EF484 | 4 | `s32` 0 (variables.h) | 801779C0, 8011C7F0 |
| 0x801EF488 | 4 | `s32` | 801779C0 only |
| 0x801EF48C | 2 | `u16` (+2 cc1 `.align 2`) | 801779C0 only |
| 0x801EF490 | 4 | `Cue *` | 801779C0 only |
| 0x801EF494 | 0x400 | `Cue[64]` | 801779C0, 8011C7F0 |
| 0x801EF894 | 0x3E0 | `Cue[62]` | 8011C7F0 only (by name), interior of the block |
| *0x801EFC74* | 0xC | "nip@H@@H@Z.?", fill | |

Each cue table is a run of 16-byte `Cue` records whose last has unk00 = -1
(func_80179524's loop stops on a negative unk00) and whose every other
record has unk00 >= 0: the first ends at 0x801EF894, exactly where the
second begins (the address code_8011C7F0 starts it from), the second at
0x801EFC74, exactly where the fill begins. Every handle word is zero. The
second table is referenced only by code_8011C7F0, but it lies inside this
object's block (no fill or boundary between the two tables) and has the
type of the first.

`D_801EF46D..D_801EF471` are still numbers in `undefined_syms_auto.txt`:
they are code_80165340's (below this block), not this object's.

Shift test (at 121cad8): 3109 symbols moved; all 45 references followed; no
name of the object is a number; one raw word-aligned hit in the asset pack.

## code_80162BE0 (the camera)

### `.data`: `[0x801EEB70, 0x801EEBC8)` defined; 0x801EEBC8/9 left in the filler

| address | bytes | type | references |
|---|---|---|---|
| *0x801EEB6C* | "char" | fill | |
| 0x801EEB70, 0x801EEB74 | -30, 100 | `s32` (variables.h) | 80162BE0, 8018E660, 8019A990, 8011C7F0 |
| 0x801EEB78 | 1 (+2 pad) | `s16` (variables.h) | 80162BE0, 8011C7F0 |
| 0x801EEB7C | 0.8 1.2 1.6 | `f32[3]` | 80162BE0 (indexed by the 0..2 zoom step), 80139D70 ([0], [1]), 80133E60 ([2]) |
| 0x801EEB88 | 0.2 0.5 0.7 | **unknown**, `f32[3]` by its bytes | none |
| 0x801EEB94 | 0.8 1.2 1.6 | `f32[3]` | 80139D70 only (all three) |
| 0x801EEBA0 | 0.2 0.5 0.7 | **unknown**, `f32[3]` by its bytes | none |
| 0x801EEBAC | 0 (+3 pad) | `u8` (variables.h) | 80162BE0, 8018E660 |
| 0x801EEBB0 | 20.0 | **unknown**, `f32` by its bytes | none |
| 0x801EEBB4..0x801EEBC4 | 0.6 1.0 0.3 0 0 | `f32` x5 | 80162BE0 only |
| 0x801EEBC8, 0x801EEBC9 | 0, 0 | `u8` x2, **not defined** (end off a word boundary) | 80162BE0 only |
| *0x801EEBCA* | "?is_bo" | fill | |

Owner by position: the run is fenced by linker fill on both sides, and the
only object with text inside the right range that references it is
code_80162BE0; code_80139D70 (lower) reads the second zoom table and
rescales the first, code_80133E60 reads the zoom. The two unreferenced
triples repeat the tail of a 0.8/1.2/1.6/0.2/0.5/0.7 pattern: they may be
elements 3..5 of the two tables, which nothing shows; they are declared on
their own as the smaller claim.

Shift test (at c2ca530): 3199 symbols moved; the four offset names moved;
all 59 references followed; no name of the object is a number; no raw word
holds an address in it.

### The rest of the shared band, `[0x801ED670, 0x801EEB70)`: NOT DONE

Mapped and left, because ownership by reference does not decide it:
- 0x801ED680..0x801ED8E0: 155B90, 15C350 and 165340 interleave word by word
  (0x801ED680 is read by fifteen objects), with 18B310's 0x801ED710 inside.
- 0x801ED8F0..0x801EDA80: tables read only by 180A80, 18B310, 191120,
  1A8E30, 1AE510, 1BB710, i.e. objects whose own blocks are higher up.
- 0x801EE1F8..0x801EE298 read only by code_8011AB30, 0x801EE8E4 by
  code_8012ACC0/code_8012C5E0, 0x801EEB80.. by code_80139D70: lower objects'
  data in the middle of the upper band.
- 0x801EEB58 (191120) and 0x801EEB60..0x801EEB68 (15C350 with others),
  between fills.
That shape is what a separate, text-less "globals" object would look like,
or what objects whose data does not follow their text would; either way the
reference table does not say which file defined what. Left in the blob.

### code_80165340: `[0x801EEBD0, 0x801EF47C)`, held

Clean by reference (fill "?is_bo" below, "ic_f" above; everything inside is
80165340's or a member of a table it owns: `Quat` identity at 0x801EEBD8,
`f32 D_801EEC14[11]` read [0..10], `u8 D_801EEC44[45][45]` + 3 pad, then the
scalars to 0x801EF478). Not defined yet: its declarations use `NodeQ`, which
feat/shared-types is unifying; doing it after that lands avoids a conflict.

## code_80150110: one word

`s32 D_801ED670 = 0` (variables.h): code_80150110's func_8015092C
post-increments it as a sprintf counter, code_8011C7F0 resets it. Fill on
both sides ("@?$c" at 0x801ED66C behind code_8014A5C0's last float at
0x801ED668; "@D@@MBEDD@Z." from 0x801ED674 to the 16-byte boundary at
0x801ED680), so it is one object's whole `.data`; of the objects whose text
lies between code_8014A5C0 and the shared band (code_8014F400,
code_80150110, ...) only code_80150110 references it.

code_8014F400 references no `.data` address at all (only `.bss`), so it has
no `.data` to define. code_80155B90 and code_8015C350's `.data` are inside
the interleaved run at 0x801ED680.. (above): not done.

Shift test (at db26932): all 3 references followed; 3276 symbols moved.
