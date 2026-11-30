# code_80191120 -- state and findings

`src/code_80191120.c` is run 41's object, vram `[0x80191120, 0x80197360)`,
35 functions: the enemies (their model copies, their per-type setup, the
instructions of their programs, their frame, their death). It owns its
`.rodata` run now (ROM `0xAA50..0xB480`).

| | functions |
|---|---|
| C, byte-exact through a linked `make verify` | 27 |
| byte-exact in C, held back for a ruling (`notes/nearmiss/*_NEEDS_RULING.c`) | 5: `func_80193D60`, `func_80193FC8`, `func_8019418C`, `func_80194354`, `func_80194548` |
| near-miss with a body | 2: `func_80191284` (124/134 LCS), `func_80192F84` (156/166 LCS) |
| not attempted | 1: `func_801919F4` (1380 instructions; decoded head below) |

With the five held-back bodies in place of their pragmas the ROM still
verifies byte-for-byte (measured, not committed).

## The five held back, and one that is already in

Each of the five reads a local on a path where the ROM reads a register
nothing wrote; the contract says such a body keeps its pragma until someone
rules. In four of them it is the same source line: an instruction that names
neither the player, the ball nor "the nearer" prints
`NME_xxx:error no player specified` and carries on with `target` never
assigned. In `func_80193D60` it is `r`, read when the instruction's timer is
not positive and flag 0x4000 is set. For each, an assignment was built in
every place one could go and costs or moves an instruction; the files have
the ROM path and the scores.

`func_80194754`, which was C before this round, does the same with `d` (its
comment says so). It was not touched; it belongs with the five when they are
ruled on.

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
* `func_80191120` is open-coded in `func_80191284`, which is why that
  function is hard: see its near-miss file.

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
  a count of 1.
* **`0x801EFDE4`** is a table of 12-byte records per enemy type (flags,
  scale, a word). The scale alone is at `0x801EFDE8`, which is where a first
  reading put the table.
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
* **`func_80147000`**: every call here that passes a float is the bare
  `trunc.w.s` kind (`func_80193C2C`'s three, and their copies in
  `func_80193D60`); the source casts with `(s32)`. The rest pass integers.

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

## func_801919F4, for whoever takes it

`func_801919F4(Unk300 *o, s32 type)` sets an enemy up as a type. It is
straight-line, then a 54-way switch (types 5..58, table at `0x80109F38`),
each arm a run of stores into the collision records and calls of the form

    func_80152220(o->unkC8->unk0C, func_80139CA0("bone name"))->unk3C = &o->unkD8->unk058[k].unk00;

with tails shared by cross-jumping (`0x80192358`, `0x80192514`, `0x801925D4`,
`0x80192A04`, `0x80192ED4`, ...). Its head, read off the ROM and not
compiled:

    Unk300 *p = o;                       /* $s2 = copy of $s1, as elsewhere */
    p->unkE4.<+0x1A4> = 1;               /* sb, 0x288 */
    p->unkE4.<+0x1A5> = 0;               /* sb, 0x289 */
    p->unkE4.unk1A8 = -0.8f;
    p->unk070 = MAX(0.0f, p->unkD0->unk18);
    p->unk028 = p->unkD0->unk44 & ~0x100;
    p->unkD8->unk058[0].unk18 = p->unkD8->unk058[0].unk1C = p->unkD0->unk48;
    p->unkCC->unk08 = p->unkD8->unk058[0].unk18 * 0.8;
    p->unkCC->unk00 = -1.0f;
    if (p->unkE4.unk1CC != -1.0f) func_8015C840(p);
    p->unkD4->unk08 = (p->unk028 & 1) ? 0 : 1;
    o->unkE4.unk1C8 = 1.0f;
    o->unkE4.unk1C4 = p->unkD8->unk058[0].unk1C + 5.0f;
    o->unkE4.unk18C = 0.0f;  o->unkE4.unk188 = 0;
    o->unkE4.unk198 = (o->unkE4.unk198 & 0x80) ? D_801EFDE4[type].unk00 | 0x80
                                               : D_801EFDE4[type].unk00;
    /* both sounds stopped if playing, o->unkCC-><+0x50> = 0, velocity zeroed */
    switch (type) { ... }

`tools`-free helpers that made it readable are in the scratch directory of
the run and are trivial to rewrite: one that joins each `lui`/`%lo` pair and
prints pool floats and strings by value.
