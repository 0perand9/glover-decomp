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

Above the last game block, `.data` 0x801F2640..0x801F43A0 is the RSP
microcode's data (`D_801F2640` and `D_801F2E40` are handed to the graphics
task as `ucode_data` by `code_80139D70`), and `.bss` from 0x802AD3A0 is the
SDK's. Neither is a game object's.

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
| 0x802AB000 | 9 (9..0x23A0) | `u8[]`, the scrolled copy | 801BB710 only |

Lower boundary: `code_801B7B40`'s last referenced byte is 0x802AAFEA;
0x802AAFF0 is the next multiple of 16. Upper: nothing is referenced from
0x802AB009 to os/initialize's 0x802AD3A0. The minimum sizes are what the code
writes ([0..8] of the first; memcpy of 8 and a string read of the second,
which needs its [8] to be zero); anything larger is not shown by the ROM, so
the rest stays in the filler `main_bss_r50z`.

### Pins

`D_801F21A1` (1 mod 4) was written into `undefined_syms_auto.txt` and is now
`defined:True` in `symbol_addrs.txt`; `D_801F21AC` and `D_801F21BC` have their
sizes there. `D_801F2197 = 0x801F2197;` is still generated and is harmless: no
object names it (the one access is `D_801F2198 - 1`). `D_801F21DC` is
`D_801F21BC + 0x20` in `hardcoded_syms.txt`, a debt of `code_8019A990.c`.
