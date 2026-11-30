# code_80191120 -- state and findings

`src/code_80191120.c` is run 41's object, vram `[0x80191120, 0x80197360)`,
35 functions: the enemies (their model copies, their per-type setup, the
instructions of their programs, their frame, their death). It owns its
`.rodata` run now (ROM `0xAA50..0xB480`).

| | functions |
|---|---|
| C, byte-exact through a linked `make verify` from a clean split | 34 |
| near-miss with a body | 1: `func_80191284` (124/134 LCS; 130 with a `do { } while (0)` macro, which is not byte-exact either) |

## Six reads of a local nothing assigned

`func_80193FC8`, `func_8019418C`, `func_80194354`, `func_80194548`,
`func_80193D60` and `func_80194754` each read a local on a path where the
ROM reads a register nothing wrote. They are in the build on the owner's
standing decision that such a read, when the ROM itself performs it, is
recovered source (as `pick` in `func_8016A058` and `sp50` in
`func_801648E0`). In the first four it is one bug written four times: an
instruction that names neither the player, the ball nor "the nearer" prints
`NME_xxx:error no player specified` and carries on to use `target`. In
`func_80193D60` it is `r`, read when the instruction's timer is not positive
and flag 0x4000 is set; in `func_80194754` it is `d`, with flag 0x800000 and
neither 0x40 nor 0x80. Each function's comment has the path, the address of
the read, the stores the path skips, and what an assignment cost at each
place one was built.

## Rodata

Run 41 opens with the `$Revision:` pair and, straight behind it, the 55 model
file names (`nmefrog.ndo` .. `bovva.ndo`, `X`) that the object's `.data`
table at `0x801F00A8` points to. No code references them, so the whole of
`0x80109A50..0x80109D04` is one hand-placed symbol. They would come out of C
only if the object owned that `.data` table as well.

Behind that each function's literals follow in function order: strings (and
jump tables) from cc1, floats and doubles pooled by the assembler in first-use
order. Eight cuts in `symbol_addrs.txt` put the 4-mod-8 doubles on function
boundaries; two of them are jump tables whose last entry spimdisasm read as
half a double. The run's last word, `0x00078404` at `0x8010A47C`, is debris
and has a symbol and a pragma of its own.

Two traps met on the way, both already in `notes/MAIN1F_CARVE.md`:
`.late_rodata_alignment` ahead of a function whose rodata is only a jump
table (`func_80196610`, while it was assembly), and a string two functions
name (`"UniqAct"` / `"UniqSpr"`: `func_80191120`'s, but `func_80191284`
open-codes it and is still assembly, so the two stay externs in the C and
ride in `func_80191284`'s migrated `.s` until that function lands).
`func_801919F4`'s jump table, its 43 strings and its 61 pooled constants
come from cc1 and the assembler now.

## What is `__inline` here, and how each was established

Non-static, so both copies exist:

* `func_80193B14`, open-coded at the end of `func_80193FC8`. The open-coded
  copy also decides its two `return` statements (`return f() < 0.1;` is the
  same 70 words out of line and flips a branch in the copy).
* `func_80193C2C`, open-coded in `func_80193D60` at `0x80193E78`. Nothing
  calls the out-of-line copy.
* `func_80191548`, open-coded twice in `func_80195794`, once with the count's
  address folded to `D_802996A8[0x3A]`.
* `releaseMeshNode` (`static __inline`, the body `func_8019149C` wraps) was
  there before; `func_80195794`'s two copies of `func_80191548` carry it
  along, each with its address-taken pointer at `0x18($sp)`.
* `func_80191120` is open-coded in `func_80191284` and is NOT `__inline` in
  the file yet: it gets the keyword, and its two tags become literals, in
  the commit that lands `func_80191284`. See that function's near-miss file.

## Objects, and where they disagree with other files

* **The 0x300-byte enemy record** (`Unk300`) is an actor record, then a
  0x1E4-byte struct at `+0xE4` (`NmeAi` here; `src/code_80197360.c`'s
  `NmeCfg` is the same storage seen from an array based at `+0xE4`), then two
  sound slots at `+0x2C8`. Both seams are the ROM's: `func_80194548` and
  `func_801948C8` keep `o + 0xE4` in a register and reach `+0x178`..`+0x190`
  off it, and `func_80194FE8` anchors on `&D_802996E8[0] + 0x2C8` where a
  member of the `+0xE4` struct would anchor on `+0xE4` (seven words differ).
  The record's first 0xE4 bytes are still written out member by member, not
  as the shared `Actor`; three things here bear on that type:
  * `+0x78` is an AGGREGATE of three floats: `func_80194D30` copies it out
    as three words (`0x80194EF8`), and `func_80195224` does again. The
    shared `Actor` has `f32 unk78[3]`, which C cannot assign.
  * `+0x22` is `s8` here too (`lb` at `0x801918F8`).
  * `+0x58` is copied whole (`func_80192F84`), as `Actor.unk58` has it.
* **The instruction** at the head of that struct (`Instr`, 0x48 bytes) has
  operands at `+4..+0x1F` that each kind reads its own way; it is declared
  with two unions that say no more than the code does.
* **`ActCol`'s records** are `Hit`, 0x24 bytes from `+0x58`, as
  `src/code_80165340.c` has them: `func_80195224` copies record 1's position
  as an aggregate. This file's earlier view (an array from `+0x5C`) was four
  bytes late; `func_8019655C` is respelled and still 45/45.
* **`MeshNode.unk2C`** is read two ways by the ROM itself: `func_80191120`
  and `func_8019149C` treat `unk2C[i]` as `count` pointers, `func_80194FE8`
  treats `unk2C[0]` as an array of `count` 0x18-byte sprites. They agree for
  a count of 1, and one pointer is all there is room for: `func_801919F4`
  ORs 0x40 into a halfword at `+0x32` (`0x80192EA4`) and stores a collision
  record's address at `+0x3C` (`sw $v1,0x3C($v0)`, 37 times). The node is
  what `func_80152220` returns; `src/code_80150110.c` and
  `src/code_8014F400.c` have `+0x3C` as an `s32`, and
  `src/code_8019A990.c` declares the function as returning its own
  `SpanList *`.
* **`Hit.flags` (`+0x22` of a collision record) is a signed short**:
  `func_801919F4` shares the mask -33 between two `&= ~0x20` in one case
  (`addiu $a0,$zero,-0x21` at `0x80191C10`), which an unsigned short cannot
  produce. `+0x20` and `+0x21` are bytes of their own (`sb` at
  `0x80192C28`/`0x80192C30`). `src/code_80165340.c`'s `Hit` has the four
  bytes as `u8 unk20[4]`.
* **The shared actor sub-structs** (`ActShad`, `ActBeh`, `ActStats`,
  `ActAnim`, `SfxSlot`) are `include/structs.h`'s since the merge of main @
  f63dc15. One member was added there: `ActShad.unk50`, a byte
  `func_801919F4` writes (`0x80191BA0`). `ActBeh.unk44` is `u32` there; this
  file only masks and tests bits of it, so nothing here decides its sign.
* **`+0x2C` of an enemy** is a pointer to another enemy: types 36 and 37 set
  it to `&D_802996E8[0]` and `&D_802996E8[1]` (`0x80192934`, `0x801928E4`).
  The shared `Actor.unk2C` is an `Actor *`.
* **`0x801EFDE4`** is a table of 12-byte records per enemy type (flags,
  scale, a word). `func_801919F4` reads the first word off `type * 12` with
  `lui $at,%hi(D_801EFDE4)` / `lw $v0,%lo(D_801EFDE4)($at)` at `0x80191B3C`
  / `0x80191B44` (and again at `0x80191B5C` / `0x80191B64`). The scale alone
  is at `0x801EFDE8`, which is where a first reading put the table.
  `src/code_80182090.c` declares the same array from `0x801EFDE4` with
  12-byte elements of its own type (`Unk12`) and reads the same first word,
  so the two files agree on base and stride.
* **`0x8029F46C`** (the enemy the player holds) is `D_8029F468.unk04`.
  `func_801963AC` used to need a second, aliased declaration of the word to
  get the ROM's two loads; as the member it has them without (65/65), and
  the alias symbol `D_8029F46S` is gone from `hardcoded_syms.txt`.
* `D_802903AC`, `D_802900C8`, `D_8029F9AC`, `D_8029F486`, `D_8028FBF6`,
  `D_8028FAC8`/`D_8028FAD0` and a dozen more that splat names are members of
  `D_802902D8`, `D_8029F978`, `D_8028FBD8`, `D_8029F468` and `D_8028F9C8`
  and are written so. `func_80194D30` is where most of them meet.
* **Prototypes this object's code pins:**
  * `func_80133998`'s third and fourth parameters are `u8` (the callee masks
    them; `func_80193988` passes an `s32` member and the ROM loads its low
    byte). Five files declare them `s32`.
  * `func_80193298` / `func_801936CC` take `(o, Vec3f *, f32, s32)` and
    return whether the enemy has arrived.
  * `func_801B66D4` returns the particle it made (`func_80195D50` writes a
    dozen of its members).
* **`func_80147000`**: every call here that passes a float is the SIGNED
  kind, a bare `trunc.w.s` (`func_80193C2C`'s three, and their copies in
  `func_80193D60`); the source casts with `(s32)`. The rest pass integers.
  That makes two files signed and two unsigned for that prototype.
* `func_8015C924`, `func_80160728` and `func_8015CB44` are `functions.h`'s
  now, with `Actor *`; this file hands them its `Unk300 *` (a warning, the
  same bytes). `func_80162B60` is `(Ent *)` in `src/code_8015C350.c` and
  `(Unk300 *)` here.

## Codegen facts measured here

* **A store through a pointer forgets every cached struct member in cse**
  (`note_mem_written` sets `nonscalar`, `invalidate_memory` drops every
  `in_struct` entry). So `p->a = x; p->b = y; if (p->a ...)` reloads `a`,
  and `p->a = x; p->b = p->a; p->c = p->a;` stores the register once and
  reloads once. `func_80195794` has both shapes; the reload right behind its
  own store (`swc1 $f0,0xBC` / `lwc1 $f0,0xBC`) is sched moving it up.
* **`NOTE_INSN_LOOP_BEG`/`END` are scheduling barriers** (sched.c makes the
  next insn depend on everything) and stop local-alloc's
  `optimize_reg_copy_1`. A constant load that sits in the middle of a
  straight-line block, where sched1 would have sunk it to the head, says a
  loop note or a label stood there. (`func_80191284`.)
* **In a loop with a call, loop.c does not hoist a pseudo with one use**; it
  substitutes the source into the use (`reg_single_usage`). It hoists when
  the pseudo has two uses or a label lies between set and use, and a user
  variable set behind the loop's first conditional jump is not hoisted at
  all unless every use is in the set's own block. (`func_80192F84`.)
* **A member reached through an explicit address is a pseudo, and that is
  how a vector macro shows.** `(&o->unk058)->y = 0.0f` expands to
  `P = o + 0x58; mem[P + 4] = ...` where `o->unk058.y = 0.0f` is
  `mem[o + 0x5C]` at once (the member at offset 0 gets no pseudo either
  way). cse then folds the stores back to `o + 0x5C`, because on this
  target a register plus a small constant is a cheaper address (1) than a
  bare register (4, `mips_address_cost`), so the stores look the same in
  the ROM; but P is still there, and the next `&o->unk058` in the cse path
  becomes P. In `func_80192F84` that next one is a call argument in the
  other arm of an `if`: a label between set and use, so loop.c hoists P.
  The one instruction out of place there (`addiu $a0,$s1,0x58` in the
  pre-header) was the only trace of the macro; 156/166 on plain members,
  166/166 with `VEC_ZERO(&o->unk058)`. The file's four other chained
  zeroings are byte-identical either way.
* **`x &= ~0x20` on a signed short keeps -33 in a register when a block does
  it twice**; on an unsigned short the tree is `& 0xFFDF` from the start and
  every site is an `andi`. With one use combine narrows the signed form to
  the same `andi`, and both load with `lhu`, so only a block with two uses
  tells the sign. (`func_801919F4`: 1380 words signed, 1376 unsigned.)
* **A variable that more than one block mentions is allocated by global, not
  local-alloc, and then a call's result is copied out of `$v0`.** local-alloc
  gives a block-local pseudo set from `$v0` that register (a copy
  suggestion, taken before anything else); a pseudo it does not handle
  (`reg_basic_block` global, or more than one death) is left to global,
  which finds `$v0` taken by the temporary local-alloc put there. So
  `n = f(); n->flags |= 0x40;` is `addu $v1,$v0,$zero; lhu $v0,..($v1)` when
  `n` is used in other cases of the switch and `lhu $v1,..($v0)` when it is
  not. Where the next use of `n` is a store THROUGH it of a value computed
  later (`n->unk3C = &...`) both allocations give the same code, which is
  why only one of `func_801919F4`'s 42 sites shows it.
* **Cross-jumping runs once, after reload** (`toplev.c`: only the last
  `jump_optimize` call has `cross_jump` set). Tails that merged were whole
  separate blocks through register allocation, so their registers were
  chosen independently and merely came out equal; a shared tail says
  nothing about blocks at flow time.
* **`a.x = a.y = v;` and `a.y = v; a.x = v;` differ through a pointer**: the
  chain loads the pointer once and stores twice (inner member first), the
  two statements load it again between the stores (the cse rule in the
  first bullet). `func_801919F4` has 29 of the first and one of the
  second.
* **A nested member of an array element anchors on the nested struct**:
  `&D[i].inner.m` is formed as `(&D[0].inner + i*size) + off`, so which
  address the ROM materialises for a strength-reduced loop tells whether a
  member sits inside a nested struct. (`func_80194FE8`.)
* **sched1 knows a compiler temporary's constant** (`reg_known_value`, from
  its REG_EQUAL note) and so can move a store to `SYM+k` past a load through
  a register that holds `SYM+j`. Statement order then matters where it
  seems not to: `func_80194D30`'s `unk2C = NULL` sinks below two loads
  unless the flag clear is written ahead of the nudge.
* **Three float tests joined with `&&` are not three branches**: the first
  two fold into one flag computation. Nested `if`s keep them
  (`func_80195224`). Integer tests there compile the same either way.
* **A value computed for three uses is not always a variable**:
  `func_80193298`'s braking factor has to be written out as `d / lim` at
  each use; in a local it takes `$f0` from the distance and costs a move.
* **Where the order of independent stores is open, enumerate.**
  `func_80195D50`'s particle block has six groups of statements; all 720
  orders were built in two minutes and 26 are byte-identical, which gives
  the constraints the ROM actually imposes (seven pairwise orders) instead
  of one lucky spelling. `/tmp`-style scripts for this are four lines; the
  ones used are described in the function's comment.

## func_801919F4

1380 instructions, first build 1357 on the LCS, landed 1380/1380. It is
straight-line, then a 54-way switch (types 5..58, table at `0x80109F38`)
whose cases are in the ROM's order of address. What took it from 1357 to
1380, in the order found: the clamp of `unk070` as a conditional expression
(there is no `MAX` in the headers; the undeclared name compiled as a call),
`Hit.flags` signed, the name buffer's size (9..16 bytes), and the node
variable `n` shared between cases. Its comment has the measured
alternatives. An aligned diff (difflib over opcode+register keys, hunks
only) was the tool that made a function this long workable: with one
instruction missing the positional score was 190/1380.

The helpers that made it readable were scratch and are trivial to rewrite:
one that joins each `lui`/`%lo` pair and prints pool floats and strings by
value, and the aligned diff.
