# code_8019A990 -- state and findings

`src/code_8019A990.c` is run 43's object, vram `[0x8019A990, 0x801A6820)`,
36 functions: per-kind enemy routines (each takes the 0x300-byte enemy record)
and the effects they spawn. It owns its `.rodata` run (ROM `0xB830..0xC0E0`).

| | functions |
|---|---|
| C, byte-exact through a linked `make verify` | 36 |
| not landed | none |

The file is complete.  Its only pragmas are the `$Revision:` pair
(`D_8010A830`) and the debris word (`D_8010B0DC`).  No `.s` outside
`asm/nonmatchings/code_8019A990/` names a label inside the object's text
(`D_801A6814` is the fill behind it, defined by its own `pad` segment).

`func_801A44F8` (1657/1657) was read off the ROM and compiled 1606/1657
the first time; five spellings closed it (its header has each with the
alternative's score).  No local holds a literal or an address read at one
site, no store goes unread and no test is one the compiler should have
removed; the frame's 8 untouched bytes at 0x50 are cc1's own (`vars= 40`
with the two vectors declared).

`func_801A29F0` (1473/1473) landed from the previous agent's decode of its
first 700 instructions (which compiled correct as read) and a reading of the
rest; the first build was 1347/1473 and four spellings closed it, all at the
function's header.  The one that cost time: the ROM's `F8 - (frame - 0x82)`
is fold's `associate` at work on the source `F8 + 0x82 - frame`; every
spelling with the constant beside the frame comes out the other way, and
only a bound value (a variable, an inline's parameter) reproduces the ROM's
shape from that side.  **Before concluding an expression needs a binding,
build the spelling with the constant on the OTHER operand**
(`notes/history/objects/levelcode.md` has the rule; it was not consulted until an
invented `static __inline` was already byte-exact).

`func_8019E7E8` (564/564) landed on the driver's ruling: its local `step`
(2*pi/5, initialised at its declaration, read once per trip of a loop 300
instructions further on) is shown by where the ROM loads it, the entry block
and the first pool entry. The evidence and the two alternatives built are at
the declaration.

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
| `func_8019E7E8` | WIP | the same, plus an initialised local the ROM's entry block shows (landed on a ruling) |

The address-taking vector macros were tried at every vector site of
`func_8019F0B8`, `func_8019B968`, `func_8019C52C` and `func_801A0444` and were
byte-identical to the members written out at all but one: the squash loop of
`func_801A0444` (0x801A0EDC) zeroes the player's velocity with three absolute
stores beside a hoisted register for the flags, and only a macro taking the
vector's address gives that (`VZERO`, this file's; 1074/1093 without).

## A byte-exact construct that was NOT landed (func_801A29F0, 0x801A3794)

The bob's amplitude at 0x801A3794 / 0x801A37F8 / 0x801A3850 is
`addiu $v0,<frame>,-0x82` / `subu $v1,<D_801F01F8>,$v0` / `slti $v0,$v1,0xF`.
Written `MAX(D_801F01F8 - (D_802004E0 - 0x82), 15)` fold moves the constant
to the other operand (`addiu <F8>,0x82` / `subu`, 16 instructions off), and
so do `-(frame - 0x82) + F8`, `F8 + (0x82 - frame)`, `F8 - (frame + -0x82)`,
`-((frame - 0x82) - F8)`, a cast on either operand and a comma expression
(all built).  What did reproduce the ROM from that side was a BOUND value:

    static __inline s32 amp(s32 t) { return MAX(D_801F01F8 - t, 15); }
    ... * amp(D_802004E0 - 0x82) * ...

byte-exact through a linked verify, as were a two-parameter
`MAX(a - b, 15)` helper and a GNU statement expression holding
`t = D_802004E0 - 0x82`.  None of them is in the tree: no out-of-line copy
of such a helper exists anywhere in the ROM (0x801F01F8 is referenced by
this function alone, and -0x82 is an immediate at these three sites only).

The spelling that needs none of it is `MAX(D_801F01F8 + 0x82 - D_802004E0,
15)`: fold's `associate` rewrites `(a + c) - b` as `a - (b - c)`, which is
the ROM's shape.  **If an expression seems to need an inline, a statement
expression or an assignment inside it to keep a constant beside one operand,
the constant was written beside the OTHER operand.**  Do not re-invent the
helper.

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
  a struct. (`notes/history/objects/nme.md` has the other half: a singly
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

* **`MAX(expr, K)` and `MAX(K, expr)` are different trees.**  With the
  expression first, `(a) > (b) ? (a) : (b)` is fold's "A op B ? A : B" and
  becomes a MAX_EXPR: `slti` / `beqz` / `li K` in place, and a product it
  stands in is one multiply.  With the constant first it stays a COND_EXPR,
  and fold distributes a multiply (and the int -> float conversion) over its
  arms: `func_801A29F0`, 1500 words for 1473.
* **A value loaded again behind a branch tree it could have crossed says a
  byte was stored first.**  `func_801A29F0` clears a flag in an effect's
  actor, sets two bytes of the effect and switches on the level; case 0x17
  loads the flags again (0x801A3D00).  With the byte stores written first cse
  carries the flags into the case; with the flag statement first the byte
  stores empty its table, and sched moves them above the flag's store, so the
  ROM's order of stores is the reverse of the source's.
* **`&a[i + K]` and `a[i + K]` differ in where K goes.**  The front end
  turns `&a[i + K]` into `a + (i + K)` and pointer arithmetic adds the
  constant apart, so the access is `i * size` off the pointer at
  `offset + K * size`, the index first in the `addu`.  A member assigned
  through the plain index keeps `(i + K) * size`, and in a loop `i + K`
  then replaces `i` as the counter.  `func_801A44F8`'s smoke loop copies
  `unk58[i + 1].unk00` with the first shape (0x801A4C7C) and stores
  `unk58[n + 1].unk20` with the second (0x801A5120): a vector copied
  through its address, `VCOPY`, this file's, beside `VZERO`.  The header's
  note on `func_8015C924` is the same thing seen from `&spheres[i].pos`.
* **`--x == 0` in a test uses the value stored; `x--; if (x == 0)` reads a
  byte array element again** when its index is itself a byte in memory
  (`func_801A44F8`, 0x801A4FBC): the byte store empties cse's table.
* **`MIN(expr, K)` / `MAX(K, expr)` can stand side by side** in one
  function (`func_801A44F8`, 0x801A5624 and 0x801A55AC): the first is a
  MIN_EXPR, the second stays a conditional (see the entry above).
* **A chained `= 0.0f` puts the zero in a register, and cse then uses that
  register for a later 0.0f in the block, across a call** (`$f20`,
  `func_801A29F0` at 0x801A38D0/0x801A3910); two plain statements are two
  `sw $zero`.
* **A byte store pins every later load of a global.** `func_8019C52C`'s
  particle block ends `...; p->a = p->b = p->c = D_801F01B8; p->unk108 =
  p->unk112;`. The ROM has the global's load in front of the last byte store
  and that is the whole evidence for the order: a QImode store may alias
  anything, so sched1 cannot lift a later non-struct load over it, while it
  moves everything else in the block freely. About 200 orders with the byte
  copy earlier were built before the dump's "ready list" showed the store
  waiting on the load (850/858 at best). **Read the `.sched` trace for which
  insn is not initially ready before permuting.**
* **An enemy type's scale read twice round a store is a table element.**
  `func_801A1558` reloads 0x801EFFC8 after a store through the enemy
  pointer; as `D_801EFDE4[40].scale` (a struct member) it does, as a float
  global of its own the first load is kept (773/792).
* **`if (c == 0) f(a); else f(b);` and the same with the arms exchanged
  differ in the branch's slot** after cross-jumping merges the calls: plain
  `beqz` with the taken arm's argument move in the slot, or `beql`
  (`func_801A0444`, 0x801A1014). A conditional expression in the argument
  loads `b` into a temporary instead.
* **A harness that swaps a pragma for a candidate silently measures the
  landed function once the pragma is gone.** Two "byte-identical" variants of
  `func_801A0444` were the landed body twice; the linked verify of one of
  them was 2 words short. The scratch harness now swaps the definition.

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
* `func_80147000` is passed integers at every call but three:
  `func_801A44F8` passes `o->actor.unk30 / 2.0f` at 0x801A486C, 0x801A48F8
  and 0x801A4984, each converted UNSIGNED (`c.le.s` against 2147483648.0f
  round the `trunc.w.s`), written `(u32)(...)`.
* **0x8029F140..0x8029F157** is `func_801A44F8`'s own state: `u8[3]` at
  0x140 and 0x144 (indexed off their own symbols, bound 3), a `u8` loop
  counter at 0x148, three `s32` at 0x14C/150/154; 0x801F020C is a `u8[5][3]`
  colour table, 0x801F021C/220 `s32`, 0x801F0224 `f32`.
* **`D_8028F780`** (`s32[20]` in `variables.h`) holds pointers:
  `func_801A44F8` stores a halfword at +8 of element `D_801F0220`
  (0x801A45D8), through a cast to this file's `CycleNode`
  (`src/code_8014F400.c`'s `Obj_8014FE88`).
* `Hit` has two bytes at 0x20/0x21 and `NmeAi` two at 0x1A4/0x1A5
  (0x801A5134, 0x801A5B80); `PlatSpin.unk6C` and `PlatPath.unk50` are named
  in this file's completions of the shared tags.
* **`D_801F9628`** is a list sentinel in `src/code_8011C7F0.c` (`NodeK`) and
  a `Cut *` in `src/code_8011AB30.c` and `src/code_8012C5E0.c`.
  `func_801A29F0` reads `D_801F9628.next->unk10[0]`, `[4]` and `[9]`
  (halfwords at +8, +2, +2 of what they point to) and is byte-identical under
  either declaration; it is declared as the sentinel here, the one form that
  serves all four files.
* **0x8029F110..0x8029F13F** is `func_801A29F0`'s own state: four `s32`
  flags and counters, an `Actor *`, a `Vec3f[2]`, an `s32`; every access is
  absolute (scalar globals).  0x8029F100 is `src/code_80197360.c`'s.
* **`func_8018C584`** (assembly in `src/code_8018B310.c`) is called as
  `(Actor *, s32, f32)` at 0x801A2AE4.
* **A `Pcl` opens with an actor**: `func_801A29F0` sets its `unk24`, `unk70`
  and `unkD0->unk18` (0x801A369C..0x801A36A8); this file's `Pcl` names them
  flat.  **`Effect`** has two bytes at 0x162/0x163 (0x801A3CA4).
* **`Unk801E7530.unk58`** (a pointer, named in `include/structs.h`) takes the
  object `func_8017DBA0(3)` returns (0x801A0684).
* **`ActCol.unk180`** is a pointer to the moving object stood on (its
  velocity is read at 0x801A0E48); `src/code_80165340.c` has `u32`.
* **`func_801AEB0C`** is defined in `src/code_801AE510.c` with a `void *`
  parameter that it stores into `D_8029F468.unk104` (an `s32` in
  `src/code_80165340.c`); `func_8019C52C` passes it 500 (0x8019CFBC).
* **`Effect.unk15C`** is stored as a halfword (0x8019CA04);
  `src/code_801A8E30.c`'s `Obj` has a pointer there.
* Prototypes guessed from the calls here, their bodies still assembly:
  `func_8018C700(s32, s32)`, `func_801AEC14(void)`, `func_80173CE8(s32)`,
  `func_80174058(s32)`, `func_80165140(Vec3f *)`, `func_80148000(Quat *,
  Quat *, f32, Quat *)`.
* For the header's vector macros: `D_801ED3E0` (a `Quat`) has its first three
  words copied as an aggregate at 0x801A03F4, written `*(Vec3f *)&D_801ED3E0`
  here as `src/code_801B4010.c` writes `*(Vec3f *)q`.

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
