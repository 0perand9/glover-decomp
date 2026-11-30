# code_8019A990 -- state and findings

`src/code_8019A990.c` is run 43's object, vram `[0x8019A990, 0x801A6820)`,
36 functions: per-kind enemy routines (each takes the 0x300-byte enemy record)
and the effects they spawn. It owns its `.rodata` run (ROM `0xB830..0xC0E0`).

| | functions |
|---|---|
| C, byte-exact through a linked `make verify` | 30 |
| byte-exact in C, held back for a ruling | 1: `func_8019E7E8` (564/564), `notes/nearmiss/func_8019E7E8_564of564_NEEDS_RULING.c` |
| not attempted | 5: `func_801A1558` (792), `func_8019C52C` (858), `func_801A0444` (1093), `func_801A29F0` (1473), `func_801A44F8` (1657) |

The per-function reasoning is in the comment above each function; this file
is the parts another object can reuse.

## What closed the nine near-misses this object had

Not one of them was closed by a spelling inside the function. Eight were
declarations, one was two local pointers:

| function | was | closed by |
|---|---|---|
| `func_801A41B4` | 174/174, rodata-blocked | the object owning its run |
| `func_801A21B8` | 443/445 | the enemy's own state being a struct at `+0xE4` of the record (below) |
| `func_8019E248` | 175/188, 187/188 with invented view types | three function-scope pointers, `c = &o->ai`, a copy of the parameter and `in = &c->instr` (the idiom of `src/code_80197360.c`), declared in the prologue's order; `ABS()` of a double local for the last word |
| `func_801A02A0` | 101/105 LCS | the level as `D_801E7530[0].unk01`: a member's load stays behind a store through a pointer, a bare `s8` floats above it |
| `func_8019F9F4` | 395/412 | three globals of their own that are members of `D_802996E8[0]` (385/412 aligned with them separate) |
| `func_8019D58C` | 366/380 | ten globals of their own that are members of `D_8029F978` and `D_8029F468` |
| `func_8019F0B8` | WIP | nineteen such globals; then three statement orders (below) |
| `func_8019E7E8` | WIP | the same, plus a literal-holding local the ROM requires: needs a ruling |

The address-taking vector macros were tried at every vector site of
`func_8019F0B8` and `func_8019B968` and were byte-identical to the members
written out each time; what decided those sites was statement order.

## One enemy record, and what its nesting does to an address

`Unk300` is `{ Actor actor; NmeAi ai; SfxSlot unk2C8[2]; }`. The file had 90
flat members and three overlay views (`StateE4`, `Unk130`, a `Blk` laid over
the player's actor from +0x28); all 18 functions that were C are
byte-identical under the nested type. Two functions need the first seam:

* `func_8019C020` keeps `&o->ai` in a register for one store (it had a cast
  to an invented type for that).
* `func_801A21B8` forms `&D_802996E8[i].ai.normal` as `(sym + i*0x300) +
  0x130`, two instructions. **fold keeps the two constants of a doubly nested
  member apart** -- `&D[i].ai` is `(sym + 0xE4) + i*0x300` and that sum is not
  flagged constant, so `+ 0x4C` is not associated into it -- and **combine
  then merges the three additions** (a three-insn combination that does not
  match is split at its inner PLUS, `try_combine` / `find_split_point`), which
  gives `(sym + i*0x300)` and `+ 0x130`. With the table a direct member, fold
  makes `(sym + 0x130) + i*0x300` and there is no third insn to trigger the
  split. So the ROM's association of an address reads the NESTING of the
  member: three terms folded to two with the symbol bare means a struct inside
  a struct. (`notes/code_80191120_NOTES.md` has the other half: a singly
  nested member anchors on the nested struct.)

## Codegen facts measured here that are not in the guide

* **The first member of an object a block names is the one cse keeps in a
  register.** `func_8019F0B8`'s throw writes four members of `D_802902D8`;
  the ROM has `la` for `unk58.x` and absolute addresses for the rest. That is
  the source order: with the velocity doubled first its address is the anchor
  and has two uses (582/591 with `unk70` first, everything absolute). The same
  function's opening block: `sp10.x`, `sp10.z`, `sp10.y` in that order.
* **A reciprocal held in a local is not the reciprocal written into three
  products.** `func_8019B968` normalises with `VSCALE(&v, 1.0f / d)`: cse
  makes one division of it and its register is a temporary's. In a local
  that is used again later it takes that local's register (366/383).
* **A clamp in the assignment's own expression is done in the expression's
  type.** `t = MIN(3.0f, <double expr>)` compares in double; assigned first
  and clamped in a second statement the value is narrowed and the comparison
  is `c.lt.s` (`func_8019B968`).
* **An arm that ends in a call of its own is not an arm that sets a local for
  one call behind the join.** `func_8019F0B8` assigns the heading in each of
  four arms, `func_801496C8` included; cross-jumping leaves one call and each
  arm computes straight into `$f12`. With one call behind the arms the two
  additions in front of it are merged too (588 words for 591).
* **A constant loaded in the entry block for a loop 300 instructions on is an
  initialised local** (`func_8019E7E8`'s `step`): loop.c hoists to the loop's
  pre-header and no further. Held for a ruling.
* `func_8019B02C` is a non-static `__inline` (out of line, and twice in
  `func_8019B3DC`, each copy with its own pooled 1.0f).

## Objects, and where they disagree with other files

* **`func_801A6844` returns a value** (`beqz $v0` at 0x801A0340);
  `src/code_801B4010.c` declares it `void`.
* **`D_801ED3E0`** is a `Quat` in four files and its first three words are
  copied as an aggregate in `func_801A02A0` (0x801A03F4), as
  `src/code_801B4010.c`'s `func_801B614C` does through its `Quat *`.
* **The particle** (`Ptcl`, 0x90): position is a `Vec3f` at 0x14 (passed to
  `func_80149428` at 0x801A00F0) and 0x38 is a float; `src/code_801B4010.c`
  has `unk10[0x1C]` padding over the first and agrees on the second.
* **`func_801A9054` returns `Effect *`** = two links, an `Actor`, then its own
  state (`src/code_801A8E30.c`'s `Obj`, `src/code_80197360.c`'s `Part`).
* **`func_80148000`** (assembly in `src/code_80147000.c`) is called as
  `(Quat *, Quat *, f32, Quat *)` at 0x8019B4E8.
* `Unk5AC`, `Unk164`, `Quake`, `Instr`, `Hit`, `Pcl` are reduced copies of
  other files' declarations under the same names; `ActAnim.unk44` (s16) was
  named in `include/structs.h`.
* `func_80147000` is passed integers at every call in the functions landed;
  no float argument yet.

## Rodata

Run 43 was two verbatim blobs with a 32-byte island (func_801A6170's jump
table) between them, and the 17 functions that were C read their constants
through 86 `extern f32 D_8010xxxx` (three of them `const` to get a hoist).
It is one `.rodata` subsegment now and every constant is a literal. Nothing in
any of the 17 functions had to change besides the spelling of the constants:
cse shares a literal used twice (`func_8019A990`'s 1.2f, one `lwc1` into
`$f20` and an `mfc1 $a2` per call), so the `const` externs were not needed.

The run is assembler-pooled, first use first, no alignment; three cc1 jump
tables (0x8010AE50, 0x8010AFF8, 0x8010B080) each 8-aligned by cc1's `.align 3`
and three strings (`bomb.ndo`, `panel.ndo`, `HubChick%d`) plus `Footprnt`.

* Two function-to-function boundaries fall at 4 mod 8 and were cut in
  `linker_scripts/symbol_addrs.txt` (0x8010A8A4, 0x8010A9EC).
* `func_801A02A0`'s `"Footprnt"` (12 bytes with padding) and the 0.5 behind
  it at 4 mod 8 came out of splat as two standalone units; typed and given an
  owner they migrate.
* 0x8010B0DC is `0002178A`, debris between the object's last literal and the
  next object's `$Revision:` pair. It and the pair are the two data pragmas.
* The three `hardcoded_syms.txt` names for 4-mod-8 doubles (0x8010A924,
  0x8010A93C, 0x8010AC2C) are gone.

`func_801A41B4` (174/174) was byte-exact and blocked on exactly this: its
four float -> `u16` conversions pool 2147483648.0f four times, and a
conversion constant has no symbol an extern could name.
