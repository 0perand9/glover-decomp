# code_80179810 -- state and findings

`src/code_80179810.c` is run 31's object, vram `[0x80179810, 0x8017F200)`,
23 functions, `-O2 -G0`, assembled at `-O1`: the game's moving objects
(platforms, lifts, doors, everything in the list at `0x802904D4`), their
per-frame update and their collision triangles.

All 23 functions are C and byte-exact through a linked `make verify` from a
clean split (coverage 33.62% -> 35.81%). The object owns its `.rodata` run.
Nothing is left as a near-miss and nothing needed a ruling.

| function | insns | landed |
|---|---|---|
| func_80179810 | 423 | `dae868a` |
| func_80179EAC | 8 | before this branch |
| func_80179ECC | 20 | before this branch |
| func_80179F1C | 16 | before this branch; now `__inline`, see 3.1 |
| func_80179F5C | 268 | `b78f3d1` |
| func_8017A38C | 98 | before this branch; its 0.0001 is a literal since the carve |
| func_8017A514 | 105 | `13e08d9` |
| func_8017A6B8 | 469 | `b1b43fa` |
| func_8017AE0C | 219 | `679dbfb` |
| func_8017B178 | 386 | `34c47b5` |
| func_8017B780 | 404 | `db96bea` |
| func_8017BDD0 | 235 | `e07f4a7` |
| func_8017C17C | 865 | `740fafb`, tidied in `5e3c503` |
| func_8017CF00 | 127 | `bd1ced8` |
| func_8017D0FC | 72 | before this branch |
| func_8017D21C | 207 | `78e7507` |
| func_8017D558 | 152 | `b307c20` |
| func_8017D7B8 | 250 | `1f7fedc` |
| func_8017DBA0 | 14 | before this branch; now `__inline`, see 3.1 |
| func_8017DBD8 | 14 | before this branch |
| func_8017DC10 | 453 | `5f3b603` |
| func_8017E324 | 94 | `db3b98f` |
| func_8017E49C | 857 | `b675bae` |

Every function reached its final form by reading the ROM, not by a spelling
search; where an order or a declaration was decided by building the
alternatives, the count is in the comment at the function.

**One construct to look at when merging**, although it is inside an existing
ruling and was landed: func_8017E49C has a function-scope local `f64 d =
0.05`, read four times. Section 6 has the evidence.

## 1. Rodata (commit `3bf52ab`)

Run 31 is ROM `0x9780..0x9960` (vram `0x80108780..0x80108960`), cut pair to
pair; both ends 16-aligned. It is the "$Revision:" pair and then nothing but
floating constants, pooled by the period assembler per function in first-use
order with no alignment. No strings, no jump table.

* `glover.yaml`: `[0x9780, .rodata, code_80179810]`; the filler that used to
  start there is now `[0x9960, rodata, main_rdata2c_r32]` (runs 32 and 33).
* The pair is the hand-placed `D_80108780` pragma at the top of the `.c`.
* Two function-to-function boundaries fall at 4 mod 8 inside what spimdisasm
  takes for one double, and are cut in `linker_scripts/symbol_addrs.txt`:
  `0x80108808 | 0x8010880C` (func_8017BDD0's 0.7 ends, func_8017C17C's pi
  begins) and `0x80108880 | 0x80108884` (func_8017C17C's 0.018 ends,
  func_8017CF00's 0.25 begins).
* The last literal is the low word of func_8017E49C's 0.6, at `0x80108950`.
  The twelve bytes `0x9954..0x9960` are zero padding up to run 32's pair.
  `D_80108950` is cut at four bytes and `D_80108954 // size:0xC` is declared
  so that nothing carries them; `FIXUPFLAGS := --pad-rodata16` in the
  `Makefile` makes the object's own trailing `.align` write them. Without the
  cut they would have ridden into func_8017E49C's `.s` and vanished the day
  that function became C; it is C now and the tail is byte-exact.
* func_8017A38C used to name its 0.0001 as `extern f64 D_801087C0`; it is a
  literal now and that declaration is gone.
* Which function owns which literal (taken from every `%lo(D_801087xx/
  88xx/89xx)` in the split's `.s` files while the functions were still
  assembly):
  func_80179810 `87A4..87BF`, func_8017A38C `87C0`, func_8017B178
  `87C8..87DF`, func_8017B780 `87E0..87EF`, func_8017BDD0 `87F0..880B`,
  func_8017C17C `880C..8883`, func_8017CF00 `8884..888B`, func_8017D7B8
  `888C`, func_8017DC10 `8890..8897`, func_8017E324 `8898`, func_8017E49C
  `889C..8953`. Contiguous and ascending in text order.

Verified from a clean split (split exit status checked separately, the
missing-pragma-file check, then `make verify`).

## 2. The two `Actor` members named from padding (commit `6bd0e00`)

`include/structs.h`, no size or offset changed; `make objcheck` showed no
object other than this one differing, `make verify` byte-for-byte.

* `Actor.unk23`, `u8` (was `pad23`): func_8017CF00 tests it with
  `lbu $v0,0xA3($s0)` at `0x8017D034`, `$s0` the object, the actor at +0x80.
* `Actor.unk4C`, `Vec3f` (was `pad4C[0xC]`): func_8017AE0C copies `unk34`
  into it as one aggregate, `lw/lw/lw 0xB4..0xBC($s2)` then
  `sw/sw/sw 0xCC..0xD4($s2)` at `0x8017AE34`.

Both survived the merge of `main` @ e9ae25a (`9435814`) without conflict.

## 3. What the object is, as the landed functions show it

### 3.1 One node type: `NodeS` was `Obj`

The file carried a `NodeS` (prev, next, id at +0x6C) for the list at
`0x802904D4` beside an `Obj` for the per-object helpers. They are one type:
func_80179F5C unlinks its argument with an open-coded func_80179F1C and
func_80179810 reads the id off the nodes it walks. `ObjList { s32 count; Obj
sentinel; }` at `0x802904D0` replaces `ListS`. Other files declare
`D_802904D4` alone, as `Obj`, `Plat` or `ObjList`; here the count has to be
in the same object as the sentinel (the comment at `ObjList` has the
instruction).

func_80179F1C is `__inline`, not static: its body is open-coded in
func_80179F5C, with the count there as two symbolic macros where the
out-of-line body has `la` and two `0($v1)` -- the difference
`notes/history/objects/sound.md` section 2 describes.

func_8017DBA0 (find an object by id) is `__inline` too: func_8017DC10 carries
five open-coded copies of it, and it exists out of line for the other files
that call it. func_8017DBD8, the same search resumed from a node, is NOT
inlined anywhere: func_8017A6B8 and func_8017C17C sit above its definition
and reach it with a `jal`.

### 3.2 An `Obj` carries an `Actor` at +0x80 (commit `f066f69`)

func_80179F5C hands `&obj->act` to func_801627AC, which destroys an actor.
The Quat given to func_8015C350 and func_801484F0 is the actor's `unk9C`,
the triangles are its `unkE0`, the mesh its `unkC8`, and the sound slot at
+0x164 starts on the byte the actor ends. So what other files call a Plat's
`unk0B4` is `act.unk34`, `unk0D8` is `act.unk58`, `unk13C` is `act.unkBC`,
and so on. Eleven functions were respelled on it, all byte-identical.

`Obj` is 0x180 bytes as far as this file shows (the slot ends there). The
members, all private to this file:

| offset | member | what |
|---|---|---|
| 0x08 | `Vec3f unk08` | half extents (func_8017D21C grows them) |
| 0x14 | `u32 unk14` | flags |
| 0x1C | `f32 unk1C` | maximum speed |
| 0x20 | `Obj *unk20` | the object this one is attached to |
| 0x18 | `s32 unk18` | non-zero: func_801246AC is called for the object |
| 0x24 | `Burst *unk24` | what it leaves behind when destroyed (func_80179810) |
| 0x28 | `Orbit *unk28` | circle it is carried round (func_8017B780) |
| 0x2C | `Spin *unk2C` | its own rotation (func_8017B178) |
| 0x30 | `Drv *drv` | scale animation (func_8017A38C) |
| 0x34 | `Gear *unk34` | drives other objects' Spin by id (func_8017A6B8) |
| 0x38 | `Path *unk38` | stops it moves between (func_8017A6B8) |
| 0x3C | `Fall *unk3C` | timed fall (func_8017A514) |
| 0x44 | `Box *unk44` | box its position is kept in (func_8017BDD0) |
| 0x54 | `Port *unk54` | (func_8017E324, func_8017E49C) |
| 0x58 | `Trail *unk58` | drawn by func_801BA700 (func_8017C17C) |
| 0x6C | `s16 id` | |
| 0x6E | `u16 unk6E` | frame the triangles were last built |
| 0x78, 0x7A, 0x7C | `u16` | "stop for good" flags of Path, Spin, Orbit |
| 0x80 | `Actor act` | |
| 0x164 | `SfxSlot unk164` | the object's own sound |

Every pointer from 0x24 to 0x58 is freed by func_80179F5C, 0x44 twice (that
is the ROM: `0x8017A320` and `0x8017A32C`).

### 3.3 Other objects this file had to declare

Every address below is declared as a member of the object another file makes
whole, under a private copy of that file's type with only the members this
file touches named. None is a symbol of its own.

* **`D_8028FBD8`, the 0x5AC-byte object** `src/code_80165340.c` derives
  (`Unk5AC`). Named here: `unk00` (s16), `unk1C`, `unk1E`, `unk28` (s16),
  `unk23` (u8), `unk508` (`Obj *`, the 0x802900E0 every file reads),
  `unk510` (s32), `unk540` (`s16[3]`, walked with a pointer in
  func_8017E49C), `unk558` (`NodeI *`), `unk574` (`SfxSlot[2]`).
  `src/code_80165340.c` has `unk1C` and `unk28` as bytes it does not touch,
  and types `unk508` as `struct Ply *` whose `unk54` is its `Ctx` (the
  `ActAnim` tag); here `unk508` is an `Obj *` and `unk54` a `Port *`. Both
  files read only the `s16` at +2 through it. `Ply` is this file's `Obj`
  (0x54 pointer, 0x13C float).
* **`D_80290188[25]`** (the 100 bytes behind it): elements 21, 23 and 24.
* **`D_8028F9C8`, `Eye`** (as `src/code_80165340.c` has it; `Aud` at +0x38
  in `src/code_8011AB30.c`): `unk000`, the actor at +4 (its position is the
  0x8028FA00 other files start from), `unk100` / `unk108` (the two
  `Vec3f *` it follows), and new here `unk12C` (s32), `unk174`, `unk17C`,
  `unk184` (f32), `unk1C8` (s16).
* **`D_8029F468`, `Unk164`**: `unk00`, `unk16`, `unk18`, `unk1E`, `unk104`
  and new here `unk10C` (s32). `unk104` is read and written through one
  register (`la $v1` + `lw`/`sw 0($v1)`, 0x8017E858), the member form.
* **`D_802996E8[]`, 0x300-byte records opening with an actor** (`Rec`):
  `unk280` (s16), `unk2B0` (f32), `unk2BC` (Vec3f) and the two slots at
  +0x2C8, all handed to func_80191794.
* **The three actors** `D_802902D8`, `D_8029F978` (declared here) and
  `D_8028F8E0` (from `variables.h`; the local declaration was deleted after
  the merge of `main`). func_8017E49C reaches 0x80290300..0x802903B0,
  0x8029F9A8..0x8029FA50 and 0x8028F914..0x8028F940 as their members.
* **`D_80290430[10]`, `Chain`**: ten 0x10-byte records (first id, last id,
  stiffness, kind) that end on the byte `D_802904D0` starts.
  `src/code_80182090.c` clears them 0x10 bytes at a time through
  `u8 D_80290430[]`.
* `0x8029F170` is the registry `src/code_801A6820.c` owns (`ListI`, 0x90-byte
  nodes). func_80179F5C names four members of the node: `Obj *` at +0x0C,
  `Vec3f *` at +0x10, `Vec3f` at +0x14 and +0x20.
* `0x802A2000` is 120 records of 0x120 bytes that open with an `Actor` and
  have an in-use byte at +0xE4 (`Rec120` here; `src/code_801425D0.c` walks
  the same array as `Obj`).
* `ActCol` (the tag in `structs.h`) has `f32 unk70`, `unk74` and four
  `Obj *` at +0x178. `src/code_80165340.c`'s `Ctl` has `Sub *unk178` and
  three `u32` there. `ActShad` has an `f32` at +8.
* `0x801EFC84` is a float (1.0) in `.data`, read only by func_8017BDD0. It
  sits behind the three axis bytes of `D_801EFC80` (`s8[]` in `variables.h`,
  indexed below 3) and is declared as a global of its own.
* Scalars: `u32 D_80297BEC` (two symbolic macros for its `&= ~0x20`),
  `s32 D_801EFCF8`, `f32 D_801EEC40`, `Vec3f D_801ED3C4`.
* `MeshA` here is defined under the `ActSkel` tag, with `MeshB`/`MeshC` as
  in `src/code_80155B90.c`; `MeshC` gains the vertex array at +4 and the
  index triples at +8. `Poly` (0x78 bytes) is that file's, spelled with a
  normal, a distance and three corners.

### 3.4 Prototypes this object's call sites pin

None of these is in `include/functions.h`; each is declared in the `.c`.

| function | as declared here | what shows it / who disagrees |
|---|---|---|
| func_801785E0 | `(SfxSlot *, s16, s16, Vec3f *, s16)` | four sites pass `slot.unk0C`, an `s32`, third; the ROM narrows it (`lh` at +0xE of the slot) |
| func_80178704, func_80178760 | `(SfxSlot *)` | |
| func_801B4078 | `(ColNode *, Actor *, s32)` | the second argument is `&obj->act` |
| func_8015739C | `(s16, Poly *, s32)` | `lhu` + `sll`/`sra` on the count at 0x8017D4F8 |
| func_801A6AEC | `(NodeI *)` | |
| func_801627AC, func_80162B60, func_8015D020 | `(Actor *)` | defined with `Ent *` in `src/code_8015C350.c`; here the arguments are `&obj->act`, `&D_8029F978`, `&D_8028F8E0` |
| func_8015B524 | `f32 (Vec3f *, Poly **, Obj **, void *)` | `src/code_80155B90.c`: `(Vec3f *, Poly **, Plat **, Ctx *)`; `Plat` is this file's `Obj` |
| func_801B66D4 | `Actor *(s32, Vec3f *, Vec3f *, s32, s32)` | the result's +0x28, +0x90, +0xBC and +0xC8 are written as an actor's; `Pcl *` in two files |
| func_801B70F8 | `(Vec3f *, s32, f32, f32)` | 0x80179D10 passes `lui $a2,0x4100` (8.0f) third; `src/code_801A8E30.c` declares the third `s32` and passes 0, which cannot tell |
| func_801AA5BC | `Chunk *(s32)` | `NodeM *` in `src/code_8011C7F0.c`; the same record, other members |
| func_801A96A8, func_801A8E54 | `(Chunk *, s32, s32)`, `(Chunk *)` | |
| func_801BA700 | `(Trail *, Vec3f *, Vec3f *)` | defined with `NodeQ *` in `src/code_801B7B40.c` |
| func_80191794 | `(Rec *, f32, f32, f32, s32, f32, s32)` | as `src/code_80191120.c` |
| func_801BB5C4 | `(Vec3f *, Vec3f *, f32)` | as defined in `src/code_801B7B40.c` |
| func_801AE204 | `(s16)` | as defined; `sll`/`sra` on the loop counter at 0x8017E818 |

## 4. Codegen facts measured here that are not in the guide

* **An index triple is a struct, not `s16 (*)[3]`.** Same 6-byte stride; the
  struct row expands the column shift before the row-base load, which is what
  puts the shift in `$v0` (func_8017D558: 147/152 with the array, 152/152
  with `struct { s16 v[3]; }`). The guide has this for func_80144F0C; it is
  the same mesh type.
* **`verts[k].x` three times, not a pointer to the vertex.** Indexing afresh
  for each component (cse merges them) gives `addu $v0,$v0,$a0`; a pointer
  temporary gives the operands the other way round (143/152).
* **A callee's prototype can decide a sched1 order far from the call.**
  func_8017D21C hands its `f32 arg1` on to func_8017D558. Without the
  prototype in scope the float is passed as a double in `$a2/$a3`; with it,
  in `$a1`. `$a1` is then set twice in the function, so `reg_n_sets != 1` and
  sched1 does not promote the last loop's `lw $a1` over the `sll` beside it.
  205/207 LCS and three words long without the prototype, 207/207 with.
* **`sinf`/`cosf` are built-ins to this cc1.** In `m->f * sinf(x)` the
  pointer `m` is loaded before the call and `m->f` after it
  (`preexpand_calls` skips built-ins, so the left operand is still an
  unloaded MEM when the call is emitted); with an ordinary function in that
  position the pointer is loaded after the call. Measured on a two-function
  probe. So a callee-saved register holding a struct pointer across a
  `jal sinf` is not a variable.
* **`if (--x == K)` against `x--; if (x == K)`.** The first tests the
  decremented value still in its register (`sh`, then `sll`/`sra` of the same
  register); the second reloads the member. func_8017A6B8, three sites.
* **`a = 0.0f; b = c = d = a;` against `b = c = d = a = 0.0f;`.** As a
  statement of its own the zero is stored with `sw $zero` and loaded back as
  a float for the chain; as the innermost link it is one FP register.
* **`x < ABS(y)` distributes**, giving the compare in both arms of the sign
  test (`#define ABS(x) ((x) > 0.0f ? (x) : -(x))`). Five functions here.
  A macro used above its `#define` is an implicit function call and still
  compiles: func_8017B178 read 11/386 for that reason alone and 386/386 once
  the definition was moved above it.
* **`a == 1 && b == 0` on an adjacent byte and halfword** is one word load
  masked with `0xFF00FFFF` (fold_truthop); on fields in different words
  (func_8017B780) it stays two tests.
* **Guards that index an array, a body that goes through a pointer.**
  func_80179F5C's loop over `D_802A2000`: the ROM has the two guards as
  symbol-plus-index and the tests as `0xD8` off a walking pointer. Indexing
  throughout makes loop.c walk `&rec.act.unkD8` itself (252/268); taking
  `a = &D_802A2000[i].act` after the guards gives the ROM.
* **The frame says how long an array is, once reload's own slots are known.**
  func_8017B780's scratch is `f32[2]`: vars = 24 with it, 32 with `f32[3]` or
  a `Vec3f`. (The other 16 bytes are slots the compiler allocates itself;
  they are there with every declaration tried.)
* **Statement order at a function's head, by exclusion.** func_8017BDD0:
  twelve orders of its five opening statements were built; one is the ROM's
  (`lim`, `sp10.y`, `sp10.x`, `sp10.z`, `hit`), the next best 225/235, and
  the same order is what assigns `$s2`/`$s3`.
* **`-=` / `+=` on a value just stored keeps it in one register across an
  intervening test**; `x = a - b` written out again reloads `a`.
* **The order of the two operands of an array element's address says how the
  element was reached.** With the array at frame offset 0 (so its address is
  never a pseudo), `arr[n].x` expands `base + n*size` and `(&arr[n])->x` --
  or `(arr + n)->x`, the same tree -- expands `n*size + base`, and so does a
  whole-element copy `arr[n] = v`. The `.rtl` and `.cse` dumps show both
  orders as expand wrote them; nothing later swaps them. func_8017DC10:
  nine sites, 444/453 with the member form, 453/453 with the pointer form,
  406 LCS with a pointer variable.
* **`a - 1 - b` and `a - (b + 1)` are different trees.** Fold moves the
  constant onto `b` in the first and the ROM's `b + 1` then `a - that` comes
  out; written with the parentheses it is 441/453 (func_8017DC10).
* **A runtime `cvt.s.d` of a pooled double constant is a variable.** A
  literal assigned to a float is folded to a float constant when it is
  parsed, whatever its suffix (`0.05`, `0.05f` and `(f32)0.05` were built:
  all three give the `li.s`). `f32 x = d;` with `f64 d = 0.05;` keeps the
  conversion. func_8017E49C, section 6.
* **A conditional expression whose target is one of its own arms goes
  through a temporary.** `d = (d < K) ? d + C : d;` builds the result in a
  scratch register and copies it to `d` at the join; `if (d < K) d += C;`
  writes `d` in place. func_8017C17C has one of each shape in consecutive
  statements and only two conditional expressions reproduce it (848/865
  with two `if`s).
* **A zero in a guard's delay slot was assigned ahead of the guard.**
  `Actor *tgt = NULL;` then `if (...) return;` puts the `move $v1,$zero` in
  the guard branch's slot; assigned after the guard it is its own
  instruction and the function is a word long (func_8017C17C). An
  initialiser and a statement `tgt = NULL;` above the guard are
  byte-identical.
* **`x -= MIN(a, b)`** is one load of `x` ahead of the compare and the
  subtraction in each arm (fold distributing over the conditional), the
  same shape `ABS` gives a compare.
* **A seven-term `&&` chain of simple compares** comes out as three `and`
  pairs and a lone branch: fold_truthop merges each new term with the right
  operand of the chain so far when both are simple (func_8017E49C,
  0x8017E60C).
* **Two loop variables.** func_80179810's first walk keeps its pointer in
  `$s1` and its second in `$s0`: two variables (410/423 with one reused).
  Its first walk assigns the pointer from a `next` computed in both arms
  (419/423 without).

## 4a. The scorer's FULL is not the build's: one incident here

`notes/code_801779C0/score.sh` prints `N/N FULL` from a comparison that masks
every relocated word, and then an `[rcmp]` line that resolves them. On
func_8017E49C I read only the first line while trying simplifications of an
already-verified body, and "simplified" three statements `x = 0.5f; y = 0.5f;
z = 0.5f;` into the chain `x = y = z = 0.5f`: 857/857 FULL on the first line,
`!R` on two words in the rcmp lines, and `make verify` 17 bytes off (three
`swc1` to 0x80290394/98/9C in the other order). Nothing was committed -- the
commit was chained behind verify's own exit status -- but two claims of
"byte-identical alternative" made that way had to be re-measured. Every such
claim in the source comments and in this file is now from the rcmp line.
Read the `[rcmp]` line, not the `FULL`.



## 5. `func_80147000`'s parameter: this object is a second unsigned witness

`include/functions.h` declares `s32 func_80147000(s32 n)`, recorded in
`notes/reconcile/EXCEPTIONS.md` as a CHOICE: `func_801B9C44`
(`src/code_801B7B40.c`) passes a float through a bare `trunc.w.s`, and
`func_8018A050` (`src/code_80188F90.c`) has the unsigned conversion at nine
calls from an explicit `(u32)step`.

This object calls it 21 times, all in func_80179810:

| call | argument | conversion |
|---|---|---|
| `0x80179A48` | `unk08.x + unk08.x` (float) | UNSIGNED: `c.le.s $f22,$f2` against 2147483648.0f at `0x80179A1C`, `sub.s`, second `trunc.w.s`, `or` with `0x80000000` |
| `0x80179AA0` | `unk08.y + unk08.y` (float) | UNSIGNED, the same sequence from `0x80179A74` |
| `0x80179AF8` | `unk08.z + unk08.z` (float) | UNSIGNED, the same sequence from `0x80179ACC` |
| the other 18 | integer constants (`0x28`, `0x100`, `0x38`, `0xA`, `6`, `0x65`, `0x19`) | cannot tell |

No call in this object converts a float the signed way. func_8017DC10,
func_8017C17C and func_8017E49C do not call it. So the count across files is
two with the unsigned conversion (`code_80188F90.c`, this one) against one
with the signed (`code_801B7B40.c`). The header is not changed. The three
calls are written `func_80147000((u32)(o->unk08.x * 2))`, as
`code_80188F90.c` does, and the comment at func_80179810 marks them as the
second witness; without the cast the function is 387 instructions for 423.

## 6. func_8017E49C's local double

The one place in the object where the byte-exact source has a local holding a
literal. It is inside the ruling in `HANDOFF.md` ("a named local holding a
literal, read at more than one site, is allowed ... the test is whether the
ROM's codegen requires the construct, demonstrated by excluding the
alternative"), so it was landed; the evidence is set out here so that the
owner can look at it without rebuilding anything.

    d = 0.05;
    sp20.x = sp20.y = sp20.z = d;
    D_802902D8.unkBC = sp20;
    D_802902D8.unkBC.x *= D_801EEC40 / d;      (and .y, .z)

What the ROM shows (0x8017ED20..0x8017ED50): the double 0.05 is loaded once
from the pool (0x801088F0) into `$f0/$f1`, divides `D_801EEC40`, and is then
converted to float at run time, `cvt.s.d $f0,$f0`, to fill sp20. The pool has
no float 0.05 at that point: 0x801088EC is 1.257f, 0x801088F0 the double,
0x801088F8 9.0f.

| spelling | result (rcmp) |
|---|---|
| `sp20.x = sp20.y = sp20.z = 0.05;` (also `0.05f` and `(f32)0.05`, each built), divisions by `0.05` | 856/857 LCS, 858 words: a `li.s` and a pool word the ROM does not have |
| `f64 d` at function scope, `d = 0.05`, read by the assignment and the three divisions | 857/857, and `make verify` |
| the same, the three divisions written `/ 0.05` | 857/857 (byte-identical: cse shares the register) |
| `f64 d = 0.05;` declared in the block | 850 LCS |
| `d = D_801EEC40 / 0.05; sp20... = D_801EEC40 / d;` | 852 LCS |

The exclusion: every literal spelling built gives a float constant (the
front end folds the conversion before any RTL exists), and the ROM has a
conversion at run time, so the operand was a double that was not a constant
when the statement was parsed. That is a variable. What the ROM cannot show:
its name, and whether the divisions read it.

The last block of the same function assigns `0.05f` to the same three
members directly and has the `li.s` (pool word 0x80108944), so the two sites
were written differently in the original and are written differently here.

## 7. Tool gap that was not met

The brief warned that a pooled `li.d` directly behind an `mfhi`/`mflo`
builds two words long. func_8017A6B8 (`%`, two sites), func_8017B178 and
func_8017B780 (`%`), and func_8017B178's `/ 10` (a `mult`/`mfhi`) all have an
`mfhi`; none has a pooled double as the next macro, and all four are
byte-exact with the tool as it is.
