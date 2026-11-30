# code_80133E60: the object's globals, where they are and how sure

Step 1 of the stitch-free experiment (`notes/STITCH_FREE.md` is the recipe
and the result). No source changes with this note; it is the claim the two
moves that follow are checked against.

## The answer

| section | extent | size | lower boundary | upper boundary |
|---|---|---|---|---|
| `.data` | vram `[0x801EC740, 0x801EC7A0)`, ROM `0xED740..0xED7A0` | 0x60 | good, not proved | **not proved**; the smaller claim is kept |
| `.bss` | vram `[0x801FA9E0, 0x801FB298)` | 0x8B8 | good, not proved | good, not proved |

Nothing below is a proof of ownership in the sense the text boundaries have
one (an optimisation level, fill bytes). A global can be defined in one file
and used only by another, and the ROM keeps no record of which file a
variable came from. What the ROM does give is: who references each address,
the order and the alignment of the addresses, and the bytes.

## How the references were collected

`notes/stitchfree/xref.py` (added with the write-up) reads every relocation
of every object of a verified build (`build/src/**/*.c.o`, which include the
functions still in assembly, and `build/asm/**/*.s.o`, which are the blobs),
resolves each to its final address with the map and the ELF, and names the
function it sits in: 58,599 relocations, 27,839 in C, 29,436 in functions
still assembly, 1,324 in the blobs. A `*` after a function below means it is
still assembly. No blob (`asm/*.s`, `asm/data/*.s`) references either
range. Raw words were checked separately: scanning the whole ROM at every
byte offset for a 32-bit value in `[0x801EC740, 0x801EC7A0)` finds nothing,
and for `[0x801FA9E0, 0x801FB2A0)` finds one word-aligned hit, ROM 0x5FABF4 =
0x801FB06F, in the asset pack (an odd address inside the fourth pad record;
texture bytes, not a pointer) and otherwise only the `lui 0x801F` / `sw`
pairs the relocations already account for.

## The neighbours, in link order

The brief names `code_80132940` below and `code_80139C40` / `code_80139D70`
above. There are two more objects between `code_80132940` and this one, and
they matter for the lower `.data` boundary:

| object | text | rodata run | `.data` | `.bss` |
|---|---|---|---|---|
| `code_801326F0` | 0x801326F0 | 13 or 14 (pair only) | | 0x801FA940..0x801FA988 (sixteen words it alone stores) |
| `code_80132940` | 0x80132940 | 13 or 14 (pair only) | | 0x801FA9A8 (shared), 0x801FA9B0, 0x801FA9B8, 0x801FA9D0, 0x801FA9D4, last byte referenced 0x801FA9D7 |
| **an object with no text** | none | 15, 0x80101FD0..0x80105910: French and German message strings and nothing else | the three tables of (string, s32) pairs `D_801EB538`, `D_801EBB30`, `D_801EC130`, the last ending at 0x801EC740 | none seen |
| the object at 0x80133900 (`asm/main2z.s`, six labels, no frame pointer) | 0x80133900 | 16 (one float) | none: it references no address above .text | none |
| **`code_80133E60`** | 0x80133E60 | 17 | 0x801EC740.. | 0x801FA9E0.. |
| `code_80139C40` | 0x80139C40 | | none seen | `D_801FB2A0`, 0x400 bytes (its table), to 0x801FB6A0 |
| `code_80139D70` | 0x80139D70 | 18 | 0x801EC7A4.. (most of the bytes there) | 0x801FB6A0.. |

The object with no text is inferred, not seen: rodata has three `$Revision:`
pairs (runs 13, 14, 15) between `code_8012C5E0`'s run 12 and run 16, and only
two objects with text to own them; runs 13 and 14 are the bare pair; run 15
is strings that no instruction references; the three tables hold 577
pointers into it (0x80103210..0x801058F0), every one a raw word in the blob. Whichever of the three runs belongs to the text-less
file, the tables are in the `.data` of an object linked below 0x80133900, and
their only user is `code_801B7B40` (one `addiu` each, by `extern`).

**So the data order is the link order here, and the bss order is too**: each
object's symbols form one block, the blocks ascend with the text, and an
object that references nothing contributes nothing.

## `.data`: `[0x801EC740, 0x801EC7A0)`

"gap" is the distance to the next symbol; "size" is what I believe the
variable is. Type is this file's unless another file is named.

| address | gap | size | bytes | type | references |
|---|---|---|---|---|---|
| 0x801EC740 | 4 | 4 | 00000001 | `s32` (`include/variables.h`) | 74 from 12 objects. Stored by this object (func_8013640C `sw`, func_801364D0 `sw`) and by code_8011AB30 (func_8011BCB8, func_8011BD60); read here (func_801366E8 `lw` x5) and in code_8012ACC0 (8012AD30*), 8012C5E0 (801308A4*), 80139D70, 80162BE0, 80165340 (eight labels, seven in assembly), 80179810, 8018E660 (assembly), 80191120, 801AE510 (assembly), 801BB710 (801BC5E4*) |
| 0x801EC744 | 4 | 4 | 00000000 | `s32` | this object only: func_8013407C `lw` x2. Nothing stores it |
| 0x801EC748 | 1 | 1 | 00 | `u8` (also code_8012C5E0) | read here (func_801366E8 `lbu`); stored by 8011C7F0 (8012443C), 8012ACC0 (8012BCA8*, 8012C0E8), 8012C5E0 (80132648) |
| 0x801EC749 | 3 | 1 | 00 | `u8` (also code_8012C5E0) | stored here (func_80133E60 `sb` x2), read here (func_80135568) and by 8011C7F0, 8012ACC0 (8012BEE0*, 8012C124*), 8012C5E0 |
| 0x801EC74A | | | 0000 | padding: cc1's `.align 2` ahead of the array | none |
| 0x801EC74C | 0x1C | 0x1C | fourteen halfwords, the button masks | `u16[14]` | this object only: func_8013407C (`addiu` x2, indexed), func_80135568 (`addiu`, `lhu` at +0, +2, +6) |
| 0x801EC768 | 4 | 4 | 00000000 | `u16 *` here; `u8 *` in code_80180A80 | here (func_8013407C `lw`; func_80135568 `lw` x2, `addiu` x2), 8011C7F0 (8012000C `sw` x2), 80180A80 (80180B78) |
| 0x801EC76C | 4 | 4 | FFFF FFFF | `u16[2]` (a CHOICE over two `u16`) | this object only: func_8013407C, halfwords at +0 and +2 |
| 0x801EC770 | 2 | 2 | 0000 | `u16` | this object only: func_8013407C |
| 0x801EC772 | 2 | 2 | 0000 | `s16` | this object only: func_80135568 |
| 0x801EC774 | 4 | 2 | 0000 | `s16` | this object only: func_80135568 (`lh`, `lhu`, `sh`: sixteen bits at the address itself) |
| 0x801EC776 | | | 0000 | padding: `.align 2` ahead of the float | none |
| 0x801EC778 | 4 | 4 | 0.4f | `f32` | this object only: func_801366E8 x8 |
| 0x801EC77C | 4 | 4 | 0.3f | `f32` | this object only: func_801366E8 x3 |
| 0x801EC780 | 4 | 4 | 200.0f | `f32` | this object only: func_801366E8 |
| 0x801EC784 | 4 | 4 | 16.0f | `f32` | this object only: func_801366E8 x2 |
| 0x801EC788 | 4 | 4 | 100.0f | `f32` | this object only: func_801364D0 |
| 0x801EC78C | 4 | 4 | 00000000 | `s32` | this object only: func_801366E8 `lw` |
| 0x801EC790 | 4 | 4 | 3BE56042 = 0.007f | unknown; `f32` by its bytes | **none anywhere** (splat gives it no label: it rides behind `D_801EC78C`) |
| 0x801EC794 | 4 | 4 | 6.0f | `f32` | this object only: func_801366E8 |
| 0x801EC798 | 4 | 4 | 1.0f | `f32` | this object only: func_801366E8 x2 |
| 0x801EC79C | 4 | 4 | 5.0f | `f32` | this object only: func_801366E8 x2 |
| *0x801EC7A0* | 4 | 4 | 40000.0f | `f32` by its users | **not this object**: stored by 8011C7F0 (8011DF08), read by 801B4010 (801B614C) |
| *0x801EC7A4..* | | | bytes | | code_80139D70's functions, with 8011C7F0, 80150110, 80180A80, 8010E0D0 |

Other files' declarations that disagree with the types above: `u8
*D_801EC768` in `src/code_80180A80.c` (this file: `u16 *`; the reason is at
the definition and in `notes/code_80133E60_NOTES.md`). No other.

**Lower boundary, 0x801EC740.** Everything from 0x801EC744 to 0x801EC79C is
either referenced by this object alone (fifteen symbols) or by this object
and others (two bytes, one pointer), with one word nobody references in the
middle. Below, the tables end exactly at 0x801EC740 and belong to another
object (their strings are in another object's rodata). That leaves the one
word at 0x801EC740. It is this object's by three things, none conclusive
alone: this object stores it (two of the four storing functions in the ROM);
the object below it in link order that has any data never touches it; and a
start at 0x801EC744 would be the only object boundary in this neighbourhood
that is not a multiple of 16 (see "Alignment" below). If it is NOT this
object's, it is the text-less object's last variable, used by twelve files
and not by its own.

**Upper boundary, 0x801EC7A0: not proved.** The run this object alone
references ends with the float at 0x801EC79C. The next word, 40000.0f at
0x801EC7A0, is used by `code_8011C7F0` and `code_801B4010` and by neither
this object nor the two above it, so by references it could be this object's
last variable, `code_80139C40`'s only one, or `code_80139D70`'s first.
0x801EC7A0 is a multiple of 16, so alignment does not separate the cases
either. The claim made is the smaller one: this object's `.data` ends at
0x801EC7A0, and `D_801EC7A0` stays in the blob. If it is in fact this
object's, the cost of the error is one variable left `extern` that could be
a definition; no address depends on it.

## `.bss`: `[0x801FA9E0, 0x801FB298)`

| address | gap | size | type | references |
|---|---|---|---|---|
| *0x801FA9D4* | 0xC | 4 | | code_80132940 (801333D0 `sw`, 801336E8 `lw`): the last address below that anything references |
| *0x801FA9D8* | | 8 | | **none**. Unowned: see "Lower boundary" |
| 0x801FA9E0 | 4 | 4 | `s32` | this object only: func_8013407C `lw`, `sw` |
| 0x801FA9E4 | 4 | 2 | `u16` | this object only: func_80135568 `lhu`, `sh` x3 |
| 0x801FA9E8 | 8 | 4 | `s32` | this object only: func_80135568 `lw`, `sw` |
| 0x801FA9F0 | 0x18 | 0x18 | an `OSMesgQueue` (first argument of `osCreateMesgQueue`, `osSetEventMesg`, `osContInit`); declared `u8[]` here | this object only: func_80133E60 `addiu` x3 |
| 0x801FAA08 | 0x10 | 0x10 | `OSContStatus[4]` | this object only: func_80133E60 (`addiu`; `lbu` at +3, indexed by 4) |
| 0x801FAA18 | 4 | 4 | `s32` (`src/code_80180A80.c`) | **not this object's code**: 8011C7F0 (8012399C `lw`), 80180A80 (80180B78 `lw` x2, `sw`) |
| 0x801FAA1C | 4 | 4 | `f32` | this object only: func_8013640C `swc1`, func_801366E8 `lwc1` |
| 0x801FAA20 | 0x70 | 0x20 | the message buffer of the second queue, eight `OSMesg` (count 8 at the call) | this object only: func_80133E60 `addiu` |
| 0x801FAA40 | | 0x50 | **unknown** | **none anywhere** |
| 0x801FAA90 | 0x7D0 | 0x7D0 | `Pad190[5]` (0x190 each) | 444 from 20 objects, 122 of them from functions still assembly: this one 193, code_80165340 104 (64 assembly), 8011C7F0 33 (20), 80180A80 30, 8014A5C0 20, 80162BE0 12 (2), 801BB710 8 (8), 80118B70 6 (6), 8015C350 6 (6), 8010E0D0 5, 8019A990 5, 8012C5E0 4 (4), 80117020 3 (3), 8011AB30 3, 801AE510 3 (3), 801B7B40 3, 80110520 2 (2), 8018B310 2 (2), 80112830 1 (1), 80114740 1 (1) |
| 0x801FB260 | 4 | 4 | `u16 *` here; `u8 *` in code_80180A80 | here (func_8013407C, func_80135568: 18), 8011C7F0 (8012000C `sw`), 80180A80 (80180B78) |
| 0x801FB264 | 4 | 4 | the message buffer of the first queue, one `OSMesg` (count 1) | this object only: func_80133E60 `addiu` |
| 0x801FB268 | 0x18 | 0x18 | an `OSMesgQueue` (`osCreateMesgQueue` here; `osRecvMesg` in code_80139D70; the EEPROM calls in code_80132940); `u8[]` here and in code_80132940, `s32` in code_80139D70 | here (func_80133E60 `addiu` x2), 80132940 (eleven functions), 80139D70 (8013DF34 x2) |
| 0x801FB280 | 0x20 | 0x18 | `OSContPad[4]` (6 each); `s32` in code_80139D70 | here (func_8013407C, func_80135568: 10), 8011C7F0 (80123514*), 8012C5E0, 80139D70, 8013FBC0 |
| *0x801FB298* | | 8 | | **none**. Unowned: see "Upper boundary" |
| *0x801FB2A0* | 0x400 | 0x400 | | code_80139C40 only (three functions, two still assembly) |

**The element count of `D_801FAA90` is 5.** The room from 0x801FAA90 to the
next symbol is 0x7D0 = 5 x 0x190 exactly. Ports 0..3 are the ones this
object's start-up loop walks; the fifth record, 0x801FB0D0..0x801FB260, is
addressed by `src/code_80180A80.c` through nineteen free-standing names
(`D_801FB0D0`, `D_801FB0D2`, `D_801FB0EA`.. `D_801FB111`) whose offsets are
Pad190's own: +0x00 and +0x02 (the stick), +0x1A.. (`unk01A[0..2]`, `[7..9]`,
`[12]`, `[13]`), +0x37..+0x3D and +0x40, +0x41 (`unk036[1..7]`, `[10]`,
`[11]`). What the layout cannot say is whether the source had one array of
five or an array of four with a fifth `Pad190` declared right behind it: the
two lay out identically (0x640 is a multiple of 8). One array of five is the
definition made, because one object is one definition and no instruction
separates them.

The interior of the array is referenced under 46 other names: 25 that three
C files declare as globals of their own (`D_801FAA92[]` in code_8011C7F0;
`D_801FAAAB[]`, `D_801FAAC7[]`, `D_801FAAF1[]`, `D_801FAB74[]` in
code_8019A990; `D_801FAACA[]` and the nineteen above in code_80180A80), and
21 more that only assembly uses, where splat names every address a function
references. Those names have no storage of their own once this object
defines the array; what that costs is in `notes/STITCH_FREE.md`.

Other files' declarations that disagree with the types above:

| symbol | here | elsewhere |
|---|---|---|
| `D_801FB260` | `u16 *` | `u8 *` in `src/code_80180A80.c` |
| `D_801FB268` | `u8[]` (an OSMesgQueue) | `s32` in `src/code_80139D70.c`, which takes its address; `u8[]` in `src/code_80132940.c` |
| `D_801FB280` | `OSContPad[]` | `s32` in `src/code_80139D70.c`, which takes its address; `OSContPad[]` in code_8012C5E0 and code_8013FBC0 |
| `D_801FAA90` | `Pad190[]` | `Stats[]` in `src/code_8014A5C0.c`; `Pad190Priv` views in the held files; `D_801FAA92[]` two bytes in (code_8010E0D0, code_8011C7F0) |
| inside `D_801FAA90` | members | twenty-four free-standing scalars and arrays in code_80180A80 (20) and code_8019A990 (4) |

**The order inside the block is the order of one list.** Every address above
is where the next variable lands if the variables are laid down one after
another, each aligned to 8 if it is 8 bytes or larger, to 4 if 4 or larger,
to 2 if 2 or larger: 4, 2, (2 pad), 4, (4 pad), 0x18, 0x10, 4, 4, 0x70,
0x7D0, 4, 4, 0x18, 0x18. No gap is larger than that rule makes, and one
object that must be a non-static global (the queue at 0x801FB268, used by
three files) sits at 8 mod 16, which the rule measured for the SDK's commons
(a power of two at or above the size, up to 16) does not allow. What that
means for the source is in `notes/STITCH_FREE.md`.

**Lower boundary, 0x801FA9E0.** The seven addresses from 0x801FA9E0 to
0x801FAA20 less one are referenced by this object alone; the block below is
`code_80132940`'s by the same test (its last referenced byte is 0x801FA9D7).
The eight bytes between are referenced by nothing. They are either padding
of this object's start to a multiple of 16 or a variable of `code_80132940`
that nothing uses; they are not this object's unless its block starts off a
multiple of 16 with an unused variable. They stay in the filler.

**Upper boundary, 0x801FB298.** `D_801FB280` is the array `osContGetReadData`
fills, four pads of six bytes, and ends at 0x801FB298. The next referenced
address, 0x801FB2A0, is `code_80139C40`'s 0x400-byte table, which under the
rule above could have sat at 0x801FB298 and does not. So the eight bytes
between are again either padding to 16 or an unused variable of one of the
two objects. They stay in the filler.

## Alignment: every boundary seen here is a multiple of 16

| boundary | address | bytes unreferenced in front of it |
|---|---|---|
| `code_801326F0`'s .bss | 0x801FA940 | 4 (0x801FA93C) |
| this object's .bss | 0x801FA9E0 | 8 |
| `code_80139C40`'s .bss | 0x801FB2A0 | 8 |
| `code_80139D70`'s .bss | 0x801FB6A0 | 0 |
| this object's .data | 0x801EC740 | 0 |
| end of this object's .data run | 0x801EC7A0 | 0 |

Three of the six have a gap in front that is exactly the distance to the
next multiple of 16 and that no instruction references. That is what a
linker that starts each object's section on a 16-byte boundary leaves, and
it is what the SDK objects at the top of the image show as well
(`glover.yaml`, the comments on `libultra/io/aisetnextbuf` and on the bss
chain). It is consistent, not proved: each gap could also be a variable
nothing uses. Neither move depends on it. The gaps are left in the blobs on
either side, so this object claims only bytes it defines.

## What is NOT known

- Whether `D_801EC7A0` is this object's (above).
- What the 0x50 bytes at 0x801FAA40 are. Eight messages need 0x20; whether
  the buffer was declared larger than the count it was created with, or
  other variables nothing uses follow it, the ROM does not say.
- Whether the three variables at the head of the bss block (0x801FA9E0,
  0x801FA9E4, 0x801FA9E8) were `static` inside func_8013407C and
  func_80135568. Each is used by one function only and they are in function
  order, which is where this cc1 would put function-local statics, and
  equally where three file-scope variables declared first would go.
- Whether any of the object's variables was `static` at all.
