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

### `.bss`: `[0x802AA700, 0x802AAFEC)`, defined (after feat/shared-types)

| address | size | type | gap before it |
|---|---|---|---|
| 0x802AA700 | 2 | `s16` | flush behind code_801B6370's pool |
| 0x802AA708 | 0x14 | `Quake` | 6: the ladder (8 for 8 bytes or more) |
| 0x802AA720 | 0x74 | `ObjB` | 4: ladder |
| 0x802AA794 | 4 | `s32` | 0 |
| 0x802AA798 | 8 | `Src *[2]` | 0 |
| 0x802AA7A0 | 0x84 | `ListO` | 0 |
| 0x802AA828 | 0x74 | `ObjB` | 4: ladder |
| 0x802AA8A0 | 0x74 | `ObjB` | 4: ladder |
| 0x802AA918 | 0xBC | `ListP` | 4: ladder |
| 0x802AA9D4 | 4 | **unknown**, `u8[4]` | none referenced; see below |
| 0x802AA9D8 | 4 | `TipLine *` | 0 |
| 0x802AA9E0 | 0x57C | `ListQ` | 4: ladder |
| 0x802AAF60 | 0x74 | `ListN` | 4: ladder |
| 0x802AAFD8 | 0x14 | `Weather` | 4: ladder |
| *0x802AAFEC* | 4 | | the filler, to code_801BB710's block at 0x802AAFF0 |

All fourteen are globals (the header rule: `include/variables.h` declares
the run, the unknown included). Every gap is the global ladder's except one:
the `ListP` (Tip 0xB8 + count) ends at 0x802AA9D4, and the pointer behind it,
which the ladder puts on 4, is at 0x802AA9D8. The four bytes are defined as
an unknown variable of their own, the smaller claim; the other reading, a
ListP padded to 0xC0, would change a shared type (not this branch's).
Nothing would separate the two in the ROM, and `static` (BSS_ALIGNMENT.md)
does not enter: a four-byte static aligns to 4 as well.

Names of members other files use: `D_802AAFDC` (code_8011C7F0, Weather.unk04)
and `D_802AAFE0` (code_8014A5C0's `Env`, a view of Weather from +8: its
unk06, unk09, unk0A are Weather's unk0E, unk11, unk12) are offsets in
`hardcoded_syms.txt`. For shared-types: `Env` is a second view of `Weather`.

Shift test (at a379e72, `.data` and `.bss` both padded): every symbol in the
shifted region moved; the two offset names moved; all 268 references
followed; one word-aligned raw hit, in the asset pack.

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

### `.bss`: `[0x8029F430, 0x8029FA64)`, defined (after the Src ruling)

| address | size | type | gap before it |
|---|---|---|---|
| 0x8029F430, 0x8029F434 | 4 + 4 | `f32` x2 | (block start) |
| 0x8029F438 | 4 | `s32 *` | 0 |
| 0x8029F43C | 4 | `struct ActSkel *` | 0 |
| 0x8029F440 | 0x1C | `Src *[7]` | 0 (on 8 already) |
| 0x8029F45C | 4 | `s32 *` | 0 |
| 0x8029F460 | 4 | `struct ActSkel *` | 0 |
| 0x8029F468 | 0x164 | `Unk164` | 4: ladder (8 for 8 bytes or more) |
| 0x8029F5CC, 0x8029F5D0 | 4 + 4 | `struct ActSkel *`, `s32 *` | 0 |
| 0x8029F5D8 | 0x390 | `Actor[4]` | 4: ladder |
| 0x8029F968..0x8029F970 | 3 x 4 | `s32 *`, `s32 *`, `struct ActSkel *` | 0 |
| 0x8029F978 | 0xE4 | `Actor` (the ball) | 4: ladder |
| 0x8029FA5C, 0x8029FA60 | 4 + 4 | `s32 *`, `struct ActSkel *` | 0 |
| *0x8029FA64* | 0xC | | filler, up to code_801B4010's word at 0x8029FA70 |

Sixteen globals, every gap the global ladder's, nothing unreferenced inside.
`D_8029F440[7]`: func_801AE510 binds [0..6]; 7 x 4 ends exactly at the next
variable. code_8018B310's references at 0x8029F428, 0x8029F454 and
0x8029F458 are `D_8029F440 - 0x18` (an address it forms), [5] and [6]: no
variable of their own, so the unreferenced run 0x8029F3B0..0x8029F42F has no
reference at all. The lower end, 0x8029F430, is the smaller claim: the block
could start lower (0x8029F3B0..0x8029F420) with unused variables; nothing
shows it. `Actor[4]`: 0x390 bytes, exactly to 0x8029F968.

`include/variables.h` now declares all sixteen as one run in address order
(it had `D_8029F440` out of order, ahead of the run, which would have put it
first in the block; moved).

Names other files use: `D_8029F458` (code_8011C7F0, `[6]`), `D_8029FA14`
(this file, the ball's `unk9C`), `D_8029F487` (this file, `Unk164.unk1F`,
its documented FREE-STANDING EXCEPTION) are offsets in `hardcoded_syms.txt`.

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

### `.bss`: `[0x8029F210, 0x8029F398)` defined; the rest of the block left

`BulletList D_8029F210` (0x188: the Bullet sentinel, 0x8029F214 its `next`,
and the count at 0x8029F394). The block continues above it, since a new
object cannot start at 0x8029F398, but what is there is not shown well
enough to define: `Vec3f D_8029F398[]` is read only by code_80165340 (two
elements by index, extent unknown: nothing is referenced from 0x8029F3B0 to
0x8029F428, which only code_8018B310 reads), and where this block ends and
code_801AE510's begins below 0x8029F430 is not settled. Only the list is
claimed; the rest stays in the filler `main_bss_r44z`.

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

### `.bss`: NOT DEFINED (ownership too weak) -- SUPERSEDED, see below

Re-examined after feat/shared-types (no type conflicts remain). The range
`[0x80299930, 0x8029F164)` is not one object's block by reference: inside it
other objects each have words they ALONE reference, interleaved with this
object's -- 0x8029993C..0x80299944 (code_8012C5E0), 0x80299970..0x802999C4
(code_801A8E30, code_80179810, code_80182090), 0x80299A1C (code_8012ACC0),
0x80299A40 (code_8011AB30), 0x8029F0F0 (code_801425D0, code_801A8E30) and
0x8029F100 (code_80197360) -- with 0x80299964 read by six objects. Only
0x8029F110..0x8029F164 is this object's alone, and it cannot be the object's
whole block, because the object also references 0x80299A10..0x80299FA0 far
below. That is the shared band's shape again (a globals file, or data not
in text order); the reference table does not say which file defined what.
Left in the filler.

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

### `.bss`: `[0x8029F170, 0x8029F204)`, defined

`PtclList D_8029F170` (0x94: the 0x90-byte sentinel and the count at
0x8029F200; 0x8029F174 is the sentinel's `next`). Below, code_8019A990's
last word is 0x8029F160; above, code_801A8E30's bullet list starts at
0x8029F210, a 16-byte boundary eight bytes past this block's end, which the
global ladder (8 for 8 bytes or more) does not explain: an object boundary.
The eight bytes stay in the filler.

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

### code_80165340: `[0x801EEBD0, 0x801EF47C)`, defined (after feat/shared-types)

Fill on both sides ("?is_bo" below, "ic_f" above); every referenced word is
code_80165340's, a few also read by 133E60, 162BE0, 179810, 19A990, 1A8E30
or 1AE510 (`D_801EEC14`, `D_801EEC40`, `D_801EF444`, `D_801EF474`, all in
variables.h). The layout, in definition order:

| address | type | notes |
|---|---|---|
| 0x801EEBD0, 0x801EEBD4 | `NodeQ *` x2 | the "Blur" trails of func_8016A058 |
| 0x801EEBD8 | `Quat` (0,0,0,1) | |
| 0x801EEBE8, 0x801EEBEC | `f32` -0.4, `s32` 0 | |
| 0x801EEBF0 | **unknown**, `u8[2]` | unreferenced |
| 0x801EEBF2, 0x801EEBF4 | `s16` 257, `s32` 275 | |
| 0x801EEBF8..0x801EEC04 | `f32` 7, 7, 8, 10 | |
| 0x801EEC08, 0x801EEC0C | **unknown**, `f32` 10.0, 1.0 by their bytes | unreferenced |
| 0x801EEC10, 0x801EEC12 | `u16` 28, 48 | |
| 0x801EEC14 | `f32[11]` | [0] a reach (here and 1A8E30), [1..10] squash steps; [10] also read as `D_801EEC3C` (offset in hardcoded_syms.txt) |
| 0x801EEC40 | `f32` 0.05 | |
| 0x801EEC44 | `u8[45][45]` | the state-transition table, 0/1; + 3 bytes cc1 `.align 2` |
| 0x801EF430..0x801EF458 | `f32` x11 | |
| 0x801EF45C, 0x801EF460, 0x801EF464, 0x801EF468 | `s32` 20, `f32` 0, `s32` 4, `s32` 1 | |
| 0x801EF46C..0x801EF471 | `u8` x6 FF 80 00 FF FF FF | + 2 bytes cc1 `.align 2` |
| 0x801EF474, 0x801EF478 | `f32` 0.5, 10.0 | |

`D_801EEC14`'s count: indices 0..10 are read (unk510 runs 1..10 and is
reset when it passes 10; [0] by two functions), and the next variable is at
+0x2C. The grid's 45 is the row stride of the code (cc1's multiply by 45)
and 2025 bytes plus the three pad bytes is exactly the extent.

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

Shift test (at bb6acdf): 2894 symbols moved; `D_801EEC3C` moved; all 116
references followed; no raw word-aligned hit.

Shift tests (at 20986b0, .bss pads): code_801A6820 34/34 references followed,
code_801A8E30 38/38; every symbol in the shifted region moved.

Shift test (at 5cebfb9, .bss pad): 125 symbols in the shifted region moved;
the three offset names moved; all 1669 references followed.

## The list heads, `[0x80297C30, 0x802996A8)` (after feat/shared-types)

Sizes from cc1 itself (`sizeof` of the shared types): `Lights` 0x68,
`WindList` 0x40, `ListJ` 0x40, `CollectList` 0x104, `GaribList` 0xDC,
`SpikeList` 0x10, `PuzzleList` 0x54.

| block | owner | contents | evidence |
|---|---|---|---|
| `[0x80297C30, 0x80299208)` | code_80188F90 | `s32`, `Light[100][2]`, 3 x `u8`, `D_802988BC`, `Lights`, `Vec3f[14]`, `Req[50]`, `Lights D_802991A0` | contiguous on the ladder, every word 80188F90's or a member of its records. **Not defined**: `Req` is a type of that file alone, and `D_802988BC` is `Unk80154300 *` there and `Asset *` in code_8011C7F0; both need feat/shared-types |
| `[0x80299210, 0x80299250)` | **code_8018A9D0** | `WindList D_80299210` | its members are 8018A9D0's (and 8018E660's); a 16-byte boundary 8 bytes past the Lights end, where the ladder would have put a contiguous global at 0x80299208: an object start. Defined |
| `[0x80299250, 0x80299290)` | 18A9D0 or 18B310 | `ListJ D_80299250` | referenced by 11C7F0, 179810, 1A8E30, 1B4010 and by neither candidate. **Left** in a filler |
| `[0x80299290, 0x8029947C)` | **code_8018B310** by position | `CollectList`, `s32 D_80299394[1]`, `s32 D_80299398`, `GaribList D_802993A0` | the only object with text between the wind list's and the spike list's owners; contiguous on the ladder (GaribList on 8). Defined |
| `[0x80299488, 0x80299498)` | **code_8018E380** | `SpikeList D_80299488` | its members are referenced by 8018E380 alone. Defined. The 0xC bytes in front (0x8029947C..0x80299487) are an unreferenced 4-byte variable plus ladder pad in one of the two objects, or block padding; not claimed |
| `[0x802994A0, 0x80299698)` | **code_8018E660** | `Vec3f`, `s32`, `PuzzleList D_802994B0`, `s32[100]` | 16-byte boundary after the spike list; every gap the ladder's. Defined |

Removed with it: `D_802994B0 = 0x802994B0;` in `hardcoded_syms.txt`, a pin
from before (the sentinel splat could not label) that would have overridden
the definition. New offsets there: `D_80299244` (code_8012C5E0, the wind
sentinel's member at +0x34), `D_80299478` (code_80182090, the garib count).
`include/variables.h` had the five heads in an out-of-order group; they are
now in the address-ordered run with their files' other globals.

### code_80191120's `.bss`: `[0x802996A8, 0x8029F0E8)`, defined

`u8 D_802996A8[59]` (func_80191260 clears [0..58]; the pointer behind it is
at +0x3C on the 4 ladder), `struct ActSkel *D_802996E4`, and
`Unk300 D_802996E8[30]`: 30 x 0x300 = 0x5A00 ends at 0x8029F0E8, eight bytes
short of the next referenced word (0x8029F0F0). This settles most of what
the previous section called a band: every address other objects reference
alone in 0x80299930..0x80299FA0 is a member of one of the thirty enemies at
a fixed index (code_8012C5E0, code_8012ACC0, code_80179810, code_801A8E30,
code_8011AB30, code_80182090 and code_8019A990 reach records 0..2 by
address). Five of those files declare the member as a global of its own:
`D_802997BC`, `D_80299960`, `D_8029999C`, `D_802999E8`, `D_80299A40` are
offsets in `hardcoded_syms.txt`. The eight bytes at 0x802996A0 in front of
the block (on a 16-byte boundary after code_8018E660's array) are not
claimed. The `.data` word 0x801F0194 (`&D_802996E8`, also this object's)
now points at the definition.

Shift tests (at 76e71ed, each from a verified build, .bss pads): 8018A9D0
13/13 references followed, 8018B310 81/81, 8018E380 7/7, 8018E660 29/29;
every symbol moved, the offset names with them.

### Above the enemies: `[0x8029F0E8, 0x8029F170)`

| address | referenced by | decision |
|---|---|---|
| 0x8029F0F0 | 801425D0, 801A8E30 (`struct ActSkel *`, variables.h) | between code_80191120's block and code_80197360's word; either object's by position, neither references it. **Left** |
| 0x8029F100 | code_80197360 only (`s32`) | on a 16-byte boundary. **Defined** in code_80197360 (a global: a four-byte variable aligns to 4 as a static too, so nothing shows `static`) |
| 0x8029F110..0x8029F163 | code_8019A990 only | **Not defined**, see below |

code_8019A990's sixteen words do not fit either alignment rule
(notes/BSS_ALIGNMENT.md) as the file declares them: `Vec3f D_8029F124[2]`
(0x18 bytes) sits at 4 mod 8, where a global of that size goes on 8 by the
ladder and a static on 8 by divisibility; and `u8 D_8029F144[3]` is followed
by a byte the object reads at 0x8029F146 that no declaration covers, and a
`u8` at 0x8029F148 that the ladder (no alignment for one byte) would have put
at 0x8029F147. So the declarations are not the original variables here: two
separate twelve-byte statics at 0x8029F124 and 0x8029F130 would fit (a
static of 12 aligns to 4), as would a 4-byte `D_8029F144`, but each means
respelling matched code (`D_8029F124[1]`) and measuring it. Left for that
work; nothing is defined in the block. (For feat/shared-types: no struct
type is involved, only how code_8019A990 declares these.)

Shift tests: code_80191120 (at ea76005) 305/305 references followed, the
five offset names moved; code_80197360 (at 7cbf158) 3/3.

### code_80188F90's `.bss`: `[0x80297C30, 0x80299208)`, defined (after feat/shared-types)

`s32 D_80297C30`; `Light D_80297C38[100][2]` (on 8: the four bytes at
0x80297C34 are the ladder's); `u8` x3 at 0x802988B8; `Src *D_802988BC` (both
declarations now `Src *`); `Lights D_802988C0`; `Vec3f D_80298928[14]`;
`Req D_802989D0[50]` (0x28 each, exactly to 0x802991A0); `Lights D_802991A0`.
Every word is this object's or a member of its records; the other readers
(8011C7F0, 801B4010, 8010E0D0, 80182090, 80180A80) reach the three bytes and
the level's lights. Lower boundary: code_80182090's last word is 0x80297C22,
0x80297C30 the next 16-byte line. Upper: the wind list at 0x80299210.

`Req` moved from code_80188F90.c to include/structs.h, unchanged, because
the header now declares the request table (the .bss rule); objcheck showed
no other object changing.

Shift test (at e66abce + the pin removal): 95/95 references followed (88 before
the stale `D_802988C0 = 0x802988C0;` in hardcoded_syms.txt was removed).

## `.data` 0x801F263C..0x801F3E00 (the old main_data_r50z)

| range | what | references |
|---|---|---|
| 0x801F263C | 4 bytes, 00004810: linker fill behind code_801BB710's block | none |
| 0x801F2640..0x801F2E40 | 0x800 bytes, the data of the graphics microcode whose text is at 0x801BC710 (last non-zero word 0x801F29D4) | code_80139D70 (func_8013A018: `unk28 = &D_801F2640` with `unk20 = func_801BC710`) |
| 0x801F2E40..0x801F3E00 | the data of the microcode whose text is at 0x801BDB40 (0x338 bytes of content, last non-zero word 0x801F3174), then zeros | code_80139D70 (the same function's second arm) |
| 0x801F3E00.. | the audio microcode's data, then the IDO audio objects' tables | out of scope (notes/IDO_AUDIO.md) |

No game object owns any of it, and none of it is C: it is RSP microcode
data (the DMEM images of the microcodes), owned by feat/microcode. An
earlier commit here (82a5623) split it into two named data subsegments; that
was reverted so the microcode agent finds `main_data_r50z` as it was. What
this branch found, for that agent to check:
- 0x801F263C: one word of linker fill (00004810) behind code_801BB710.
- 0x801F2640..0x801F2E40 (0x800): handed to the RSP as ucode_data with the
  text at 0x801BC710 (code_80139D70's func_8013A018); last non-zero word
  0x801F29D4. The F3DEX 1.21 version string at 0x801F28F0 is inside it.
- 0x801F2E40..: handed as ucode_data with the text at 0x801BDB40 (same
  function, second arm); 0x338 bytes of content to 0x801F3174 ("RSP SW
  Version: 2.0H" at 0x801F30B0 is inside), then zeros to 0x801F3E00 (the
  audio microcode's data); where its own zeros end is not shown.
Nothing in this range is referenced by game or SDK C code as ordinary data.

## The shared band, re-examined: two objects

A scan of `[0x801ED670, 0x801EEB80)` for linker fill (ASCII fragments of the
PE image's mangled names) finds three runs: "@D@@MBEDD@Z." at 0x801ED674,
**"ABV1@@Z\0?equ" at 0x801ED8E4**, and "char" at 0x801EEB6C. The middle one
was not seen before; every other ASCII run inside is float bytes ("?333",
"?fff"). So the band is two objects' `.data`, each fenced by fill:

### code_80155B90: `[0x801ED680, 0x801ED8E4)`, defined

`f32` 1.2, `u8` 0 (+3 pad), `f32` 10.0, `Vec3f[8]` x2, `SurfType[14]`
(0x1C each, exactly 0x188 to 0x801ED8D4), and the four contact words
0x801ED8D4..0x801ED8E0 that code_80155B90 alone references. OWNER BY
POSITION (owner ruling: acceptable between seam records): it is the next
object with data after code_80150110 in text order, and the one that
references most of the block (the others, 133E60, 15C350, 165340, 18B310,
1AE510 and more, read the surface table and the scalars). Names other
objects reach inside are members (`D_801ED710` is `D_801ED6EC[3]`,
`D_801ED750..` are SurfType members) and link as offsets without new lines. Shift test (at af0deaf): 2088 symbols
moved; all 170 references followed; no raw word holds an address in it.

### code_8015C350: `[0x801ED8F0, 0x801EEB6C)`, defined (owner by position)

One table and three words. `ActBeh D_801ED8F0[59]`: 59 x 0x50 = 0x1270
ends exactly at 0x801EEB60. Every address any object reaches inside is a
record or a member at a fixed index, which is what had made the run look
like many objects' data:

| address | as | reached by |
|---|---|---|
| 0x801ED8F0 | the table (variables.h) | 18B310, 191120, 1A8E30, 1AE510 |
| 0x801ED90C | [0].unk1C | 1A8E30 |
| 0x801ED934 / 0x801ED938 | [0].unk44 / [0].unk48, as arrays of 0x50-byte views (`BallKind`, `Slot`, `Rank`) | 180A80, 18B310, 191120, 1AE510, 1BB710 |
| 0x801EDA80 | [5] | 18B310 |
| 0x801EE1F8, 0x801EE248, 0x801EE298 | [28..30].unk48 | 11AB30 |
| 0x801EE4D0, 0x801EEB10 | [38], [58] | 165340 |
| 0x801EE8E4, 0x801EE8EC | [51].unk04 as a Vec3f, [51].unk0C | 12ACC0, 12C5E0 |
| 0x801EEB58 | [58].unk48 | 191120 |
| 0x801EEB60, 0x801EEB64, 0x801EEB68 | `u8` 1, `s32` 1, `f32` 3.0 | 15C350; EB60 also 155B90, 180A80; EB68 also 165340 |

Every record's `pad27` byte is zero, and the fields fit the shared `ActBeh`
(floats, three signed bytes, a flag word). The names files declare as
globals of their own are offsets in `hardcoded_syms.txt`. OWNER BY POSITION
ONLY, as the comment at the site says: fill on both sides makes it one
object's whole `.data`, and code_8015C350 is the only object with text
between code_80155B90 and code_80162BE0.

## Still undecided (this round)

- `ListJ D_80299250`: directly behind code_8018A9D0's wind list and directly
  in front of code_8018B310's collectibles, contiguous with both on the
  ladder, with no fill on either side and referenced by neither. Either
  object's; nothing separates them.
- `D_8029F0F0`: neither code_80191120's block (ends 0x8029F0E8; a pointer
  would follow at 0x8029F0E8 on the ladder) nor code_80197360's (a word at
  0x8029F0F0 would put its s32 at 0x8029F0F4, not 0x8029F100) contiguously;
  an unreferenced variable in one or the other is needed either way.
- `Vec3f D_8029F398[]`: contiguous behind code_801A8E30's bullet list on the
  ladder, read only by code_80165340 by index; its length (2..12) is not
  shown.

## code_8017F25C: two thread stacks and two variables

func_8017F25C starts three threads and hands `osCreateThread` the top of
each stack: 0x80296C30, 0x80294C30 and `&D_80292C10`. A stack top is the
end of its array, so:
- 0x80292C10 `u8` (also the third stack's top; that stack lies below and its
  base is not shown, so it is not defined: 0x802904DC..0x80292C10 is
  unreferenced and could be it, wholly or in part, or code_80179810's);
- 0x80292C18 `u8[0x14]`, the mode record copied in and out (on 8 behind the
  byte: 8 bytes or more);
- 0x80292C30 and 0x80294C30, `u64[0x400]` each: 0x2000 bytes, each ending at
  the address the thread is given. The two calls now spell the top as
  `stack + 0x2000 / sizeof(u64)` (they passed the next symbol; same bytes);
- 0x80296C30, the word behind the last stack, is a timer code_80139D70
  writes and code_801802E0 reads; code_8017F25C's block or code_801802E0's
  (which begins with words at 0x80296C60), and not defined.
Defined as globals in first-declaration order (the header declares none).

Shift tests: code_8015C350 (at 6a0c7ea) 56/56 references followed, the nine
offset names moved, raw hits only in the asset pack; code_8017F25C (at
8fa137f) 6/6, every symbol moved.

## The lower upper-objects' `.bss`, 0x8028F780..0x8028F8D4

| block | owner | contents | gaps |
|---|---|---|---|
| `[0x8028F780, 0x8028F818)` | code_8014F400 | `s32[20]`, **unknown** `u8[4]` at 0x8028F7D0, `Unk8028F7D8[5]`, `s32` | the table of five (0x3C) goes on 8 under either rule and would sit at 0x8028F7D0; something unreferenced lies there. Four bytes, the smaller claim (eight would place the same). `D_8028F7DC` (code_8010E0D0, code_8011C7F0) is the table's +4, an offset |
| `[0x8028F828, 0x8028F878)` | code_80150110 | `ObjBank[5]` (0x10 each) | the block starts on the 16-byte line at 0x8028F820; the eight bytes in front are unreferenced and not defined |
| `[0x8028F880, 0x8028F8D4)` | code_80155B90 | `Poly *[4]`, `Vec3f`, `Poly *`, `Vec3f`, `Vec3f`, `Poly *`, `f32`, `f32`, `Vec3f` | every gap the global ladder's |

Each object's words are its own by reference (code_8019A990 also reads
0x8028F780; code_8011C7F0, code_8010E0D0, code_80180A80 read the 14F400 and
150110 tables), and the blocks ascend with the text.

Shift tests (at d9d2544, each from a verified build, .bss pads): 8014F400
28/28 references followed, 80150110 22/22, 80155B90 61/61.

## Still to do in `.bss` 0x8028F8D4..0x80297C00 (mapped, not defined)

- **code_801779C0, 0x802903C0..0x8029042C: DEFINED** (later commit).
  `ListR D_802903C0`, `u8 *D_80290410`, an unknown `u8[4]` at 0x80290414
  (the 4-byte `PtrBank` would sit there on the ladder), `PtrBank
  D_80290418`, `Song D_80290420` (on 8; 0x8029041C is the ladder's pad),
  `s32 D_80290428`. Reconciled first, byte-neutral (objcheck: no other
  object changed): one `extern ListR D_802903C0` in variables.h;
  code_801B7B40 reaches `&D_802903C0.sentinel`; code_8011C7F0's private
  `NodeR` (a `next` at +0 and a sound slot at +8) is NodeP's `prev` and
  `slot` and is gone; code_8018E660's local copy dropped; code_8017F25C's
  `extern void *D_80290424` is `D_80290420.handle`.
- **code_80179810, 0x80290430..0x80290654: DEFINED.** `Chain
  D_80290430[10]` (0xA0) and `PlatList D_802904D0` (0x184), contiguous on the
  ladder. Reconciled first, byte-neutral: code_80182090's `PlatRec` was the
  same four members as code_80179810's `Chain`; `Chain` moved to
  include/structs.h, code_80182090 spells `.first` / `.last`, one
  declaration in variables.h. code_80165340's free-standing `D_802904D4`
  (the sentinel) is an offset. Below code_8017F25C's byte at 0x80292C10 the
  unreferenced 0x80290654..0x80292C10 holds that object's third stack (top
  0x80292C10); its base is still not shown, so it stays in the filler.
- **code_801802E0, 0x80296C60..0x802978E0: DEFINED.** Two `ProfTimer[10]`
  (0xA0 each), flush. `D_80296C30` in front (written by code_80139D70, read
  by this object, once passed by code_8017F25C as a stack top) stays
  undefined: if it is code_8017F25C's (directly behind the last stack, on
  the ladder) this object's block starts at 0x80296C40 with 0x20 bytes
  nothing references; if it is this object's (block at 0x80296C30) the
  0x24..0x2C bytes behind it are unreferenced instead. Either reading needs
  an unknown, and nothing chooses.
- **code_80180A80, 0x802978E8..0x80297BF4: DEFINED** (owner by position:
  the only object with text between code_801802E0's and code_80182090's
  blocks). `Cam D_802978E8` (0x18), `Src *` x5 (0x80297900..0x80297910),
  `Src D_80297918[1]` (0x24, on 8: 0x80297914 is the ladder's pad),
  `Src *D_8029793C`, `Actor D_80297940[3]` (to 0x80297BEC exactly),
  `u32 D_80297BEC`, `Src *D_80297BF0`. The eight bytes at 0x802978E0 in
  front, where the ladder would have put the camera, are not claimed.
  Reconciled first, each measured byte-neutral with objcheck:
  - `D_80297BEC`: the eight files with `s32` (and the three with `u32`) are
    byte-identical with `u32`, which code_801BB710's codegen requires; one
    `extern u32` in variables.h with that evidence, every local copy gone.
  - `Cam`: code_8011C7F0's `{Vec3f; f32 x3}` and code_80180A80's /
    code_80197360's two Vec3f (`D_802978E8`, `D_802978F4`) are one record;
    `Cam {Vec3f unk00; Vec3f unk0C;}` in structs.h, the second vector spelled
    as the member everywhere (`D_802978F4` no longer exists).
  - `D_8029790C`, `D_80297BF0`: code_801B4010 had `s32`; it passes them on
    as func_801A6844's `Src *arg5` (through func_801B52BC's `arg6`, now
    `Src *` in both prototypes). `Src *` everywhere.
  Nothing went into EXCEPTIONS.md: no respelling changed an object.
- **code_80162BE0 and code_80165340, 0x8028F8E0..0x802903B8.** The shared
  player and camera records (`Actor D_8028F8E0`, `Camera D_8028F9C8`, the
  Unk5AC at 0x8028FBD8, `D_80290188[]`, `Blk D_80290300`, ...), read by up
  to twenty-five objects each, with documented doubts about two bases in
  func_8016A058's header. Not started; to be mapped as the `.data` was.

Shift tests: code_801779C0 (at d63f091) 38/38 references followed;
code_80179810 (d3d67d2) 146/146; code_801802E0 (fe9f379) 22/22.

## code_80182090's `.bss`: `[0x80297C00, 0x80297C24)`, defined

`Puzzle *`, `Action *`, `Condition *`, `GaribGp *`, `s16` x2, `u8[8]` (the
model-name buffer func_801831FC reads eight bytes into; on 8, so the word
at 0x80297C14 is the ladder's pad), `s16` x2. Every word is code_80182090's
alone. Its start is the 16-byte line behind code_80180A80's block (which
ends at 0x80297BF4); its end is 0xC bytes short of code_80188F90's block.

Shift tests: code_80180A80 (at 89acdd3) 132/132 references followed;
code_80182090 (6eabe12) 79/79.

## The player and camera records, `.bss` 0x8028F8E0..0x802903BC (mapped before editing)

Sizes from cc1 (`sizeof`): Actor 0xE4, Camera 0x1D0, Unk5AC 0x5AC, Blk 0xB4.

| address | size | type (declaration) | gap before it | owner |
|---|---|---|---|---|
| 0x8028F8E0 | 0xE4 | `Actor` (variables.h), the scene's eye | block start, on 16 behind code_80155B90's (0x8028F8D4) | code_80162BE0 |
| 0x8028F9C8 | 0x1D0 | `Camera` (variables.h) | 4: the global ladder (8 for 8 bytes or more) | code_80162BE0 |
| 0x8028FB98 | 4 | `s32` (code_80133E60 alone reads it) | 0 | code_80162BE0, by position (no block can start at 0x8028FB98) |
| 0x8028FBA0 | 0x10 | `Quat` | block start, on 16 | code_80165340 |
| 0x8028FBB0 | 8 | `s32 *[2]` (variables.h) | 0 | 80165340 |
| 0x8028FBB8 | 8 | `Src *[2]` (18B310) / `void *[2]` (165340) | 0 | 80165340 |
| 0x8028FBC0 | 0xC | `Vec3f`; 165340 also names its y, 0x8028FBC4, as an `f32` of its own | 0 | 80165340 |
| 0x8028FBCC | 4 | `f32` (variables.h) | 0 | 80165340 |
| 0x8028FBD0 | 4 | `s32` | 0 | 80165340 |
| 0x8028FBD8 | 0x5AC | `Unk5AC` (variables.h) | 4: ladder | 80165340 |
| 0x80290188 | 0x64 | `s32[25]` (variables.h) | 4: ladder | 80165340 |
| 0x802901F0 | 0xC | `Vec3f` | 4: ladder | 80165340 |
| 0x802901FC | 4 | `s32` | 0 | 80165340 |
| 0x80290200 | 0xC | `Vec3f` | 0 (on 8) | 80165340 |
| 0x8029020C | 4 | `Bullet *` | 0 | 80165340 |
| 0x80290210, 0x80290270 | 0x60 + 0x60 | `Vec3f[8]` each (the next variable is exactly 0x60 on) | 0 | 80165340 |
| 0x802902D0 | 8 | `s32 *[2]` (variables.h) | 0 | 80165340 |
| 0x802902D8 | 0xE4 | `Actor` (variables.h), the player | 0 | 80165340 |
| *0x802903BC* | 4 | | the ladder's pad in front of code_801779C0's ListR at 0x802903C0 | |

Every gap is the global ladder's; nothing unreferenced lies inside. Text
order agrees: code_80162BE0 (the camera) below code_80165340 (the player),
code_8015C350 between code_80155B90 and code_80162BE0 contributing nothing.

The documented doubts, honoured:
- **Camera's base, 0x8028F9C8 against 0x8028F9C4.** The eye actor ends at
  0x8028F9C4, and a 0x1D0-byte global goes on 8 by the ladder, i.e. at
  0x8028F9C8, the declared base: the doubted word is the ladder's padding
  on this reading. (A static Camera, 4-aligned, could sit at 0x8028F9C4;
  nothing shows one.) No instruction relates 0x8028F9C4 to a neighbour, so
  the base stays.
- **`Blk D_80290300`** lies inside the player actor (0x802902D8 + 0x28,
  0xB4 bytes, ending 0x802903B4 inside the actor's 0xE4): a view of the
  actor's members from +0x28 (code_801A8E30's func_801AAC30), not a
  variable. It keeps its declaration and links as an offset.
- **Unk164 `D_8029F468`** is in code_801AE510's block, already defined; not
  touched.

### Defined (after the map above)

code_80162BE0: `Actor D_8028F8E0`, `Camera D_8028F9C8`, `s32 D_8028FB98`.
code_80165340: the sixteen in the table, `Quat D_8028FBA0` .. `Actor
D_802902D8`. Both blocks exactly as mapped; nothing unknown inside.
Reconciled on the way, the ROM byte-identical:
- `D_8028FBB8`: `void *[2]` in code_80165340, `Src *[2]` in code_8018B310;
  one `Src *[2]` in variables.h, code_80165340 casts the two
  `func_8014FCF8` arguments to `void **` as code_801AE510 does.
- `D_8028FBC4`: code_80165340's own free-standing name for
  `D_8028FBC0.y`, respelled as the member (one store in func_8016A058's
  head; `make verify` identical).
- Names other files declare inside the records link as offsets
  (`D_8028F914`, `D_80290374` in code_801425D0; `D_80290300` the Blk view).
The bases: Camera stays at 0x8028F9C8 and the player actor at 0x802902D8;
nothing in this work relates a doubted word to a neighbour. objcheck: only
the two defining objects changed.

Shift tests (at 5667c24, each from a verified build, .bss pads):
code_80162BE0 791/791 references followed; code_80165340 3151/3151; every
symbol in the shifted region moved, the offset names with them.
