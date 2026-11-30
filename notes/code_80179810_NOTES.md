# code_80179810 -- state and findings

`src/code_80179810.c` is run 31's object, vram `[0x80179810, 0x8017F200)`,
23 functions, `-O2 -G0`, assembled at `-O1`: the game's moving objects
(platforms, lifts, doors, everything in the list at `0x802904D4`), their
per-frame update and their collision triangles.

State at the commit that adds this file (`db96bea` + this): 19 of 23 are C and
byte-exact through a linked `make verify`. The object owns its `.rodata` run.

| function | insns | state |
|---|---|---|
| func_80179810 | 423 | pragma, decoded on paper, not yet written (section "Not landed") |
| func_80179EAC | 8 | C (before this branch) |
| func_80179ECC | 20 | C (before this branch) |
| func_80179F1C | 16 | C (before this branch); now `__inline`, see 3.1 |
| func_80179F5C | 268 | C, `b78f3d1` |
| func_8017A38C | 98 | C (before this branch); its 0.0001 is a literal since the carve |
| func_8017A514 | 105 | C, `13e08d9` |
| func_8017A6B8 | 469 | C, `b1b43fa` |
| func_8017AE0C | 219 | C, `679dbfb` |
| func_8017B178 | 386 | C, `34c47b5` |
| func_8017B780 | 404 | C, `db96bea` |
| func_8017BDD0 | 235 | C, `e07f4a7` |
| func_8017C17C | 865 | pragma, not attempted |
| func_8017CF00 | 127 | C, `bd1ced8` |
| func_8017D0FC | 72 | C (before this branch) |
| func_8017D21C | 207 | C, `78e7507` |
| func_8017D558 | 152 | C, `b307c20` |
| func_8017D7B8 | 250 | C, `1f7fedc` |
| func_8017DBA0 | 14 | C (before this branch) |
| func_8017DBD8 | 14 | C (before this branch) |
| func_8017DC10 | 453 | pragma, not attempted |
| func_8017E324 | 94 | C, `db3b98f` |
| func_8017E49C | 857 | pragma, not attempted |

Every landed function reached its final form by reading the ROM, not by a
spelling search; where an order or a declaration was decided by building the
alternatives, the count is in the comment at the function. No near-miss file
exists for this object and none of the landed functions needed a ruling.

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
  cut they would ride into func_8017E49C's `.s` and vanish the day that
  function becomes C.
* func_8017A38C used to name its 0.0001 as `extern f64 D_801087C0`; it is a
  literal now and that declaration is gone.
* Which function owns which literal (`/tmp`-free way to recompute: every
  `%lo(D_801087xx/88xx/89xx)` in `asm/nonmatchings/code_80179810/*.s`):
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
`notes/code_801779C0/README.md` section 2 describes.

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
| 0x24 | `void *unk24` | (func_80179810 reads a count and sounds through it) |
| 0x28 | `Orbit *unk28` | circle it is carried round (func_8017B780) |
| 0x2C | `Spin *unk2C` | its own rotation (func_8017B178) |
| 0x30 | `Drv *drv` | scale animation (func_8017A38C) |
| 0x34 | `Gear *unk34` | drives other objects' Spin by id (func_8017A6B8) |
| 0x38 | `Path *unk38` | stops it moves between (func_8017A6B8) |
| 0x3C | `Fall *unk3C` | timed fall (func_8017A514) |
| 0x44 | `Box *unk44` | box its position is kept in (func_8017BDD0) |
| 0x54 | `Port *unk54` | (func_8017E324) |
| 0x6C | `s16 id` | |
| 0x6E | `u16 unk6E` | frame the triangles were last built |
| 0x78, 0x7A, 0x7C | `u16` | "stop for good" flags of Path, Spin, Orbit |
| 0x80 | `Actor act` | |
| 0x164 | `SfxSlot unk164` | the object's own sound |

Every pointer from 0x24 to 0x58 is freed by func_80179F5C, 0x44 twice (that
is the ROM: `0x8017A320` and `0x8017A32C`).

### 3.3 Other objects this file had to declare

* `0x802900E0` is `D_8028FBD8.unk508`, a member of the 0x5AC-byte object
  `src/code_80165340.c` derives; `0x80290130` is its `unk558`. Declared here
  as a private `Unk5AC` with only those two members named.
  `src/code_80165340.c` types `unk508` as `struct Ply *` whose `unk54` is its
  `Ctx` (the `ActAnim` tag); here `unk508` is an `Obj *` and `unk54` a
  `Port *`. Both read only the `s16` at +2 through it. `Ply` is this file's
  `Obj` (0x54 pointer, 0x13C float).
* `0x8029F170` is the registry `src/code_801A6820.c` owns (`ListI`, 0x90-byte
  nodes). func_80179F5C names four members of the node: `Obj *` at +0x0C,
  `Vec3f *` at +0x10, `Vec3f` at +0x14 and +0x20.
* `0x802A2000` is 120 records of 0x120 bytes that open with an `Actor` and
  have an in-use byte at +0xE4 (`Rec120` here; `src/code_801425D0.c` walks
  the same array as `Obj`).
* `ActCol` (the tag in `structs.h`) has four `Obj *` at +0x178.
  `src/code_80165340.c`'s `Ctl` has `Sub *unk178` and three `u32` there.
* `0x801EFC84` is a float (1.0) in `.data`, read only by func_8017BDD0. It
  sits behind the three axis bytes of `D_801EFC80` (`s8[]` in `variables.h`,
  indexed below 3) and is declared as a global of its own.
* `MeshA` here is defined under the `ActSkel` tag, with `MeshB`/`MeshC` as
  in `src/code_80155B90.c`; `MeshC` gains the vertex array at +4 and the
  index triples at +8. `Poly` (0x78 bytes) is that file's, spelled with a
  normal, a distance and three corners.
* Prototypes this object's call sites pin and no header carries:
  `func_801785E0(SfxSlot *, s16, s16, Vec3f *, s16)` (three sites pass
  `slot.unk0C`, an `s32`, as the third argument and the ROM narrows it with
  `lh` at +0xE of the slot), `func_80178704(SfxSlot *)`,
  `func_80178760(SfxSlot *)`, `func_801B4078(ColNode *, Actor *, s32)`,
  `func_8015739C(s16, Poly *, s32)`, `func_801A6AEC(NodeI *)`,
  `func_801627AC(Actor *)`, `func_8015B524(Vec3f *, Poly **, Obj **, void *)`.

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
with the signed (`code_801B7B40.c`). The header is not changed here; the
three calls are to be written with an explicit `(u32)` cast, as
`code_80188F90.c` does, and marked at the site.

## 6. Not landed

### func_80179810 (423) -- decoded, to be written

Two loops over the object list and a call to func_8017DC10.

1. A counted walk (`n < count`, as func_80179F5C's children walk) that
   destroys every object with flag 2 in `unk14`: if it has a block at +0x24,
   object 0x74 on level 0x23 (`D_801E7530[0].unk01`) first throws twenty
   things from func_801AA5BC; then the block's sound, then `unk24->unk00`
   pieces from func_801B66D4, each at the position jittered by the half
   extents (the three unsigned calls above) with a velocity a fifth of the
   offset; unless flag 0x80000, a second func_801B66D4 and func_801B70F8.
   Then func_80179F5C(o, 1) and the walk restarts from the head.
   The ROM keeps the successor in `$a0` and moves it to `$s1` in the loop
   branch's slot in both arms, so the loop variable is assigned from a
   `next`, as in func_80179F5C's registry loop.
2. `for (o = head; o != &sentinel; o = o->prev)`: func_8017CF00(o); an
   object whose Fall has started and is not yet falling is shaken about its
   rest position by `(f32)(func_80147000(0x19) - 0xD) / 10.0` in x and z; an
   object with a Spin and without 0x4000 in `act.unk28` has its orientation
   built from the Spin's angles (func_8015C350).

Pool: 2147483648.0f (the conversion's own constant), 0.2, 10.0f, 5.0f, 10.0.

### func_8017DC10 (453), func_8017E49C (857), func_8017C17C (865)

Not attempted. func_8017DC10 has one pooled double (0.075); func_8017C17C
has 30 pool words and func_8017E49C 46. None has a jump table.
