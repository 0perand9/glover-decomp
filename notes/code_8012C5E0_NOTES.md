# code_8012C5E0 -- state and findings

`src/code_8012C5E0.c`, vram `[0x8012C5E0, 0x801326E4)`, 13 functions,
`-O2 -G0`, assembled at `-O1`. It owns its `.rodata` run (ROM
`0x29D0..0x2F63`).

| function | insns | state |
|---|---|---|
| func_8012C5E0 | 787 | C |
| func_8012D22C | 106 | C |
| func_8012D3D4 | 41 | C, `__inline`; reads two locals unassigned as the ROM does |
| func_8012D478 | 1750 | pragma, not attempted |
| func_8012EFD0 | 1410 | pragma, not attempted |
| func_801305D8 | 18 | C |
| func_80130620 | 23 | C |
| func_8013067C | 44 | C |
| func_8013072C | 94 | C |
| func_801308A4 | 736 | C; reads `i` unassigned as the ROM does |
| func_80131424 | 817 | C |
| func_801320E8 | 344 | C |
| func_80132648 | 39 | C |

## `ActStats.unk00` is s8 (decided; in `include/structs.h` since 92e3c86)

The header had `u8 unk00` from `src/code_80191120.c`, whose one use is a
decrement. func_801308A4 reads it with `lb` six times (0x80130A74,
0x80130C70, 0x80130EFC, 0x80131000, 0x80131054, 0x80131124) and func_8012D478
eleven more (0x8012D4F4 the first). The owner decided `s8`; with it
func_801308A4 is 736/736, `make objcheck` shows no other object differing and
the decrement (`lbu` / `addiu -1` / `sb`) comes out the same.

## Flags

The `Makefile` had no line for the object (default `-O2 -quiet`, no `-G0`).
It now has the two lines every other game object has. Checked with
func_801305D8 and func_80130620, the two functions with no rodata: byte-exact
through a linked `make verify`.

## Tools

The loop used throughout: `notes/code_8010E0D0/cc.sh` on the `.c` itself (cc1
ignores the pragmas) and `notes/code_8010E0D0/rcmp.py` for one function, then
`make verify`.

## Rodata

Run 12, ROM `0x29D0..0x2F70`, cut at the pair. Layout, in function order:
the pair; func_8012C5E0's four strings, the zero word of cc1's `.align 3`,
its 33-entry jump table (0x80101A18) and its floats; then per function cc1's
strings followed by the period assembler's `li.s`/`li.d` pool, first use
first, no alignment (doubles at 4 mod 8). No double straddles two functions,
so `symbol_addrs.txt` needs no cut; it has `function_owner` for the strings
of the functions still in assembly, each sized to the next literal so the
alignment bytes ride with the string.

**The tail is the one thing that was not routine.** The last literal,
func_80132648's `"setflythr2"`, ends at 0x80101F63, and the thirteen bytes
up to run 13's pair are non-zero debris starting on that odd byte
(`10 60100B00 00000E10 00000000`). What was tried:

| arrangement | result |
|---|---|
| subsegment to 0x2F70, func_80132648 assembly | verifies: spimdisasm emits the string as two words and three `.byte`s and the debris rides behind it in the function's `.s` (a symbol declared at 0x80101F63 is printed as a label INSIDE the string's symbol, `force_not_migration` or not: symbols are cut on words) |
| the same, func_80132648 in C | the debris has nothing to carry it |
| a `rodata` subsegment at 0x2F63 | known not to work: a section that starts off a word comes out three bytes short (HANDOFF.md) |
| `.rodata` subsegment to 0x2F63, then `{start: 0x2F63, type: bin, name: main_rdata1b_r12z, linker_section_order: .rodata}`, func_80132648 in C | verifies. splat writes the 13 bytes to `assets/main_rdata1b_r12z.bin`, the Makefile's `%.bin.o` rule makes a `.data` section of them and the linker script lists it right behind the object's `.rodata`; with `-no-pad-sections` and `SUBALIGN(1)` it lands on 0x80101F63 |
| the same, func_80132648 assembly | does NOT work: spimdisasm rounds the `.rodata` subsegment down to 0x2F60 and the migrated string loses `r2\0` |

So the two commits are ordered: the carve with the debris riding (3b38944),
then func_80132648 in C with the bin (8877343). If func_80132648 ever goes
back to a pragma the bin subsegment has to go with it.

## What is `__inline` here

* func_8012D3D4, non-static: out of line at its own address and open-coded
  three times in func_8012D478 (0x8012D520, 0x8012E4B0, 0x8012EC98; the pool
  repeats its six constants 1.0, 1.6, 1.4, 2.3, 2.0, 0.8 at 0x80101B80,
  0x80101C4C and 0x80101CE8). The copies are still assembly; the out-of-line
  body is all that is verified so far.

## Fold facts met here (not in the guide)

* **`x & (1 << n)` in a truth test becomes `(x >> n) & 1`** (fold-const.c,
  "If this is an EQ or NE comparison with zero and ARG0 is (1 << foo) & bar").
  The ROM's `sllv` / `and` needs the mask in a variable (func_801320E8, as
  func_801230A8 in `src/code_8011C7F0.c`), or a conversion on either
  operand.
* **`a - (b - 1)` and `(a + 1) - b` are swapped by fold's `associate`**: the
  first comes out as `addiu a,1` / `subu`, the second as `addiu b,-1` /
  `subu a,b`. Read the ROM's shape and write the OTHER one
  (func_8012C5E0, 0x8012D0C8). `a - b + 1` stays `subu` / `addiu 1`.
* **A chained `= 0.0f` behind a store of 0.0f to a member reads the zero back
  from that member** (cse prefers the MEM it already has): func_80131424's
  `lwc1 $f0,0x0($v0)` at 0x8013149C is `a[0] = a[1] = a[2] = 0.0f`.
* **An if/else with a store in each arm ends cse's block; `?:` assigned once
  does not.** func_8012C5E0 reloads two values behind
  `if (c) D = 17; else D = 20;` that it would have kept across
  `D = c ? 17 : 20`.
* **A `char[8]` (or smaller) buffer and an 8-byte slot the compiler makes for
  itself look like a `char[16]`**: func_8012C5E0's frame has 16 bytes of
  locals and only [1..8] gives it.
* **A switch whose lowest case has no code still sizes the table**:
  func_8012C5E0's `case 0xD: break;`.
* **Float to `s8` is the plain `trunc.w.s`; to `u8` the unsigned conversion**:
  func_80131424's vertex colours are signed bytes.

## Vector macros needed so far (for the shared headers)

Each takes addresses; the site is where direct members do not match.

| macro | shape | site |
|---|---|---|
| `VEC_LEN_XZ(v)` | `sqrtf((v)->x * (v)->x + (v)->z * (v)->z)` | func_8012D22C 0x8012D24C (`&D_802902D8.unk34`), 0x8012D2C8 (`&D_8029F978.unk34`) |
| `VEC_SCALE_XZ(v, s)` | `{ (v)->x *= (s); (v)->z *= (s); }` | func_8012D22C 0x8012D2A0, 0x8012D314 |

Both are `src/code_80133E60.c`'s, letter for letter. With direct members
func_8012D22C is 104 instructions for 106 (z comes out as `8($s0)`).

Used but NOT required (byte-identical with direct members, measured; marked
CHOICE): `VADD` at func_80131424 0x80131B20 and 0x80131BA0, `VSUB` at
func_801308A4 0x80130D98, `VEC_LEN_XZ` at func_801308A4 0x80130B64. Copies
are plain aggregate assignments everywhere.

Since the merge of main @ f976670 all four come from `include/structs.h`;
this file defines no vector macro of its own and needed none the header
lacks.

## Rulings used

* **An uninitialised read the ROM performs**: func_8012D3D4's `speed` and
  `rate` when `kind` is not 1..3 (paths 0x8012D3F0 and 0x8012D3FC to the
  stores at 0x8012D43C). Initialisers cost 2 instructions, a `default:` arm 4.
* **The same**: func_801308A4's `i` at 0x801311B8 when enemy 0 has no hits
  left and its animation counter is zero (none of the three loops that set
  $s3 has run). Five placements of an assignment were built; the table is at
  the function.

## Objects, and where they meet other files

* **0x801EE8E4 is a Vec3f** (or a struct with floats at +0 and +8):
  func_80132648 and func_801320E8 both form the address once, go through the
  register for +0 and reach +8 by absolute address. Nothing else in C names
  it.
* **0x801F21BC is 26 records of 0x2C bytes**: text at +0 (handed to
  func_801469E4), eight bytes at +0x20 copied to D_801F2198.
  `src/code_8019A990.c` has `Row44 D_801F21DC[]`, the same records from their
  +0x20; `symbol_addrs.txt` has `D_801F21BC` as an asciz of 0x20.
* **0x801FA740, 44, 48, 4C** are four scalars (s32, s32, f32, s32):
  absolute at every reference in func_801320E8, several to a block. The
  block 0x801FA6A0..0x801FA938 is referenced by this object only.
* `SaveSlot.unk04`/`unk08` are `s32` as in every file that has the type
  (`srav` in func_8013072C). func_801320E8's bit test needs its mask in a
  variable, as func_801230A8's copy of the same loop in
  `src/code_8011C7F0.c` has it: written into the test, fold turns
  `x & (1 << n)` into `(x >> n) & 1`. (Check-in 1 said one operand had to be
  unsigned; a cast does stop fold, but the variable is the sibling's spelling
  and claims nothing about signedness.)
* `D_802996E8[0]` (enemy 0): `actor.unk22`, `actor.unkCC->unk00`,
  `actor.unk58.y`, `ai.unk188`, as `src/code_80191120.c` has them.
* `D_80299244` points to something with floats at +4 and +0x10; nothing in C
  names it.
* `D_801EAF00[]` is 8-byte records opening with a text pointer, indexed by
  `D_801F6CB0`; `D_801EAEF4[]` beside it is `char *` by language.
* **Prototypes**: func_80130620 takes `(Obj *, s32)` and compares `(s16)stop`
  (declared s16 the parameter is extended in place, 24 instructions for 23);
  func_8015B524's second argument here is `&act.unkCC->unk04`.
* **func_80147000**: func_801308A4 calls it 24 times, always with an integer
  constant; no float is passed. The landed functions do not call it.
* **This object's own state** (referenced by no other object; all bare
  scalars or whole aggregates by the addressing in the landed functions):
  `s16 D_801FA6A0` (frames to a second), `Vec3f D_801FA6C0`, `D_801FA6CC`,
  `D_801FA6D8`, `D_801FA6E4`, `f32 D_801FA6F0[3]`, `s32 D_801FA6FC`,
  `Widget D_801FA700` (0x38 bytes, zeroed in one func_8013FBC0 call),
  `u8 D_801FA738`, `s32 D_801FA73C`, `D_801FA740`, `D_801FA744`,
  `f32 D_801FA748`, `s32 D_801FA74C`, `D_801FA750`, `s16 D_801FA754`; and in
  `.data` `f32 D_801E76D0`, `s16 D_801E76D4`, `D6`, `D8`, `DA`, `DC`,
  `Quat D_801E76E0`, `f32 D_801E772C`, `30`, `34`, `38`, `s32 D_801E773C`,
  `f32 D_801E7740`, `u8 D_801E7744`, `f32 D_801E7748`.
* **`Widget`** (`src/code_8014A5C0.c`): func_80131424 names `s32` at +0, a
  `Vec3f` at +0xC (copied whole, 0x80131BF4), bytes at +0x1D, +0x1E, +0x1F,
  and signed bytes at +0x22, +0x23, all inside that file's padding.
* **`Level`** (`src/code_8011C7F0.c`): `u16` at +0x36 (lhu then sll/sra to
  compare with -1, 0x8012C8E8), in that file's `pad36`.
* **`Pad190`**: `stickX`, `stickY`, `unk01A[2]`, `unk036[0]` as in
  `src/code_80133E60.c`.
* **The vertex colours** behind `ActSkel->unk0C->unk14->unk18` are `u8 *` in
  `src/code_8011C7F0.c` (GfxC.unk18; that file only stores bytes through it)
  and have to be SIGNED here: func_80131424 stores eleven floats through a
  bare `trunc.w.s` / `mfc1` / `sb` (0x80131DE4 the first, then 0x80131E20,
  0x80131E4C, 0x80131E7C, 0x80131EAC, 0x80131EE4, 0x80131F1C, 0x80131F4C,
  0x80131F7C, 0x80131FB0, 0x80131FD8). Through a `u8 *` each takes the
  unsigned conversion: 984 instructions for 817. For the header agent: the
  member is `s8 *`, or the stores were cast.
