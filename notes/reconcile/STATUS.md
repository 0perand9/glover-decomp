# Reconciliation: where it stands

## 2026-12-09: the types that blocked the .bss blocks (feat/shared-types)

By hand, one type per commit, each `make objcheck` and `make verify`
byte-for-byte. UNIFY_LOG.md (last section) has each name and what decided
it, RENAMES.md (last section) every respelling.

- **code_801B7B40.c's `.bss` is unblocked.** Shared now: `ObjB` (ten
  files), `Tip`/`ListP` (four, with code_80182090.c's `Decal`), `TipLine`
  (the hint text line two files called `Cue`; code_801779C0.c's `Cue` is a
  different record and keeps the name), `NodeQ`/`ListQ`/`BlurSeg`; the SDK's
  `Sprite`/`Bitmap` (`PR/sp.h`) and `Vtx_t`/`Vtx` (`PR/gbi.h`) for every
  game file. `variables.h` declares all thirteen of the file's `.bss`
  globals as one run, so it can define them with no header change.
- **variables.h is one address-ordered run.** It was two sorted runs, which
  put some objects' globals in both (code_801AE510.c's) and would have
  failed `var.py bss` for them.
- **0x8029F164..0x8029FA70 (code_801A8E30, code_801AE510):** the seven model
  pointers are `struct ActSkel *` in `variables.h` (`func_801B362C` takes
  one), `D_8029F170` is `PtclList` there. What is left in that range:
  `D_8029F440`, below.
- **HANDOFF item 5:** `D_801EC878` is `s16` (u16 changes func_80143AFC);
  `D_801EAE70` was already gone; `State.cur` is `s32` with two `(u32)` casts
  in func_801100B8 (EXCEPTIONS.md); `func_8014D61C` was already settled at
  its definition; code_80133900.c's four functions and code_8010C920.c's
  three are in `functions.h`.

- **Then by count of definitions:** `AnimSeg` (5 files; the tag completed),
  `PlatCrumb` (4), `PlatPath` (9) with `Stop` taking in the loader's
  `PathPoint` (+0x10 is a word: the reader's `lh 0x12` is cc1 narrowing it
  to an s16 argument, measured). `unify.py` now finds the objcheck Python
  through `PYTHON`; note that `unify.py run` REWRITES UNIFY_LOG.md (restore
  it with git afterwards). After this: 300 named struct definitions in the
  game files, 54 names defined twice or more (`Node` 11, `Col`, `Entry`,
  `ObjC`, `ListC` 6 each).
- **Next:** `PlatSpin` (twelve views of Plat+0x2C): `Vec3f` against indexed
  `f32[3]` at +0x38..+0x5C, signedness at +0x08/+0x0A/+0x0E, `s32` against
  `f32` at +0x20, and the loader's floats over the `SfxSlot` at +0x74, each
  to measure; then `ActSkel`/`ActCol` and the 0x802991A0.. list heads.

- **Second session (after main f459873):** every platform block is shared
  (`PlatSpin` 12 files with `Axes4`, `PlatDest`, `PlatOrbit`, `PlatStr`,
  `PlatMvSpn`, `PlatPush`, `PlatConf`, `PlatCat`); `ListB`, `ObjC`/`ListC`,
  `Meter`, `TextEntry` (four files' `Entry`), `SprSlot` (three files'
  `Slot`), with `D_8028D9C0`, `D_8028F350`, `D_80284DC0` in `variables.h` and
  `func_8014E9F4`/`func_8014ED9C` in `functions.h`. Renamed where one name
  was several records: `Collect`/`CollectList`, `NodeCList`
  (code_8018B310.c), `BankEntry` (code_8014F400.c, code_80150110.c), `Kind`
  (code_801425D0.c). `Env` and `D_802AAFDC` are `Weather` members; their
  hardcoded_syms.txt lines are gone. Now: 246 named struct definitions in
  the game files, 46 names defined twice or more.
- **Next: the model chain, as one piece of work.** `ActSkel` (Actor.unkC8,
  17 views) cannot be shared alone: every view agrees on its layout (+0x0C
  the root node, +0x18 the animation record: `ActAnim *` in code_80133900.c,
  `s32`/`void *` elsewhere), but +0x0C's type is the model-tree node, which
  is per-file under nine names: `Mdl` (code_801425D0.c, code_80165340.c,
  code_801B4010.c), `Mesh` (code_80182090.c), `MeshB` (three files), `GfxB`
  (structs.h, through the four files' `GfxA`), `SceneObj` (two), `PathNode`
  (code_80180A80.c), `MeshNode` (code_80191120.c), `Obj` (code_8014F400.c and
  code_80150110.c, whose whole type sections are identical copies). They
  agree on the tree (+0x34 first child, +0x38 next sibling, flags at
  +0x30/+0x32, a name at +0x04 that is at most 9 bytes: code_801425D0.c has
  members at +0x0D..+0x12) but each points at further per-file types: the
  mesh at +0x14 (`Mesh` in code_801425D0.c, `Model`, `MeshC`, `GfxC`,
  `MeshInfo`), the sub-items at +0x2C (`Sub`, `Elem`, `Prim *[1]`, `S2 *`),
  and a 0x24-byte record at +0x3C (`Part`, `Hit`, `Joint`, `Vec3f *`) whose
  +0x18 is read as an f32 (Hit: lwc1), an s16 pair (Part) and an s32
  (Joint) -- that one has to be measured first. Bottom up: +0x3C, the mesh,
  the sub-items, the node, then ActSkel.
- Also open: `ActCol` (25 completions of the tag), `ObjPlane`'s per-file
  typedef names (`Plane`, `Poly`, ...), `Node` (10 files, generic: several
  records), `Group` and the 0x802991A0.. list heads.

- **Third session (after main d4ee7c4): the model chain and ActCol.**
  Shared, bottom up: `Hit` takes in `Joint` (the camera's "CamColSph"
  spheres) and `Unk58`, and its +0x0C is a `Vec3f`; code_801425D0.c's `Part`
  was two records (`Hit` at a node's +0x3C, `Spr` at a sprite entry's +0x04);
  `MdlSpr` (a node's sprite entry, "UniqSpr"; Sub/Elem/S2 and
  code_80191120.c's Prim), `Tri`, `MdlMesh` (11 views), `MdlKey`, `MdlNode`
  (14 views, nine names), `ActSkel` (17 files) and `ActCol` (25 files), all
  byte-identical. Now: 200 named struct definitions in the game files, 29
  names defined twice or more.
- **Not merged, and why:** code_8014F400.c's and code_80150110.c's
  relocation views of the node and the mesh (`Obj`, `S1`: every pointer as
  s32, for func_80150110's fix-ups) would need casts at every fix-up; they
  are the same records as `MdlNode`/`MdlMesh`.

- **Fourth session (after main 8e19ccb): Node, the garibs, the list heads.**
  The ten `Node`s were seven records: `Wind`/`WindList` (0x80299210),
  `LightNode` (the 0x58 "Light"; not `Light`, the SDK's lighting type), the
  text queue's links (`TextEntry`), a picture bank record (`Src`, which gains
  its key at +0x00 and size at +0x14), the SDK scheduler's `OSScClient`
  (code_8017F25C.c: func_8017F9A4 is osScAddClient), and the loader's
  relocation view of a model node (`RelocNode`, kept as its own view like
  `Obj`). Then `Garib`/`GaribGp`/`GaribList` (0x802993A0; nineteen local
  names), `Collect`/`CollectList` (0x80299290), `ListJ` for 0x80299250 in the
  two files that had views of it, `Spike`/`SpikeList` (0x80299488; 0x8029948C
  is its sentinel). All five list heads are in variables.h. Now: 154 named
  struct definitions in the game files, 21 names defined twice or more.
- **Next, mapped:** the puzzle registry at 0x802994B0. The ROM names five
  records: "Puzzle" (0x50: code_8018E660.c's NodeH, code_8011C7F0.c's NodeH),
  "Condition" (0x10: Cond in two files, code_8011C7F0.c's SubB), "CamCond"
  (0x24, code_80182090.c only), "Action" (0x28: code_8018E660.c's NodeG,
  code_8011C7F0.c's SubA, code_80182090.c's Action), "CamAction" (0x18, two
  files, which disagree at +0x0C: s32 against f32; code_8018E660.c says kind
  40's first word is a picture key). code_8018E660.c builds the two inner
  lists on a generic two-word link (NodeF) that one pair of link functions
  serves for both owners, where the other files spell the links flat; that
  decides how the shared types are written and wants a pass of its own.
- Then the lighting header at 0x802991A0 / 0x802988C0 (an SDK-shaped
  ambient followed by a LightList whose sentinel is a LightNode: views
  `Ambient` (three files), `Lights` (two), `Group` (code_80180A80.c,
  code_80188F90.c)); it means putting the SDK's Ambient/Light in PR/gbi.h
  with this ROM's alignment (code_80188F90.c has s32 force_structure_alignment
  where the SDK has long long).
- Left among the 21 and needing no ruling: `Blk`, `Owner`, `Asset`, `Thing`,
  `Kind` (code_801A8E30.c's table, code_801425D0.c's view), `Mtx` (two
  local copies of the SDK's fixed-point matrix), `AMConfig` (the audio
  manager's config, two IDO objects), and code_8014F400.c's and
  code_80150110.c's identical copies of `Obj_801528E0` and `Obj_80153588`
  (drawing-side views of MdlNode: +0x14 is the mesh), `Bank`, `BankEntry`
  and `Unk80154300` (not yet examined). Not to be merged: `Plane`/`Poly`
  (ObjPlane, with the owner) and the relocation view `Obj` in those two
  files (left as asked; code_80155B90.c's and code_8017F25C.c's `Obj` are
  unrelated records that share the name).

- **Fifth session (after main 34addce).** The owner's rulings: `Src`
  +0x1C/+0x20 stay s32 (pointer types would need about 37 casts; measured,
  EXCEPTIONS.md) and `D_8029F440` is `Src *[]`; Blur/NodeQ and ObjPlane are
  recorded in EXCEPTIONS.md. Then the puzzle registry (`Puzzle`,
  `Condition`, `Action`, `CamAction`, `CondList`, `ActionList`,
  `PuzzleList`, `DLink`; CamAction+0x0C is f32), the SDK's `Light`/`Ambient`
  in PR/gbi.h (the SDK's long long alignment, byte-identical; measured), the
  two lighting sets `Lights`/`LightList` (0x802991A0, 0x802988C0; the lists
  as their members), and code_8014F400.c's/code_80150110.c's two MdlNode
  views. code_8011C7F0.c's `Link` is gone.
- **Left, mapped, no ruling needed:**
  - `Thing` in code_8014F400.c/code_80150110.c is what func_80151FD0 loads,
    an `ActSkel` (every other caller passes `struct ActSkel **`); its s32 at
    +0x00..+0x08 would become ActSkel members.
  - `Bank` (`D_8028F828[]`, two identical copies) overlaps the shared
    `Unk8028F82C` four bytes in (0x8028F82C): one table seen from two bases.
  - `Unk80154300` (two identical copies) is a `Src` view with u16 where Src
    has s16 at +0x10/+0x12 and u32 at +0x1C/+0x20: measure.
  - code_80139D70.c's `Thing` is a `Src` view too.
  - `Blk`, `Owner`, `Asset`, `Kind`, `Mtx` (two copies of the SDK's
    fixed-point matrix; PR/gu.h's MtxF collides with structs.h's), and
    `AMConfig` (two IDO audio objects).

**RULING NEEDED: `struct ObjPlane` +0x10.** The collision triangle's
corners: code_80165340.c (func_80173D28), code_80179810.c and
code_801A6820.c walk them as `Vec3f[3]`; code_80155B90.c and code_801B4010.c
index 21 floats flat (`unk10[i * 3]`, `unk10[18 + edge]` for the edge
lengths at +0x58, `unk10[axis]`), and code_801B4010.c measured `Vec3f [j]`
as wrong there (323/331). One definition is reachable byte-identically:
with `Vec3f` corners, code_801B4010.c's site written
`((f32 *)p->unk10)[k * 3]` matches (measured). But that, or the reverse for
the three Vec3f files, is a spelling chosen for the codegen, at every flat
site of code_80155B90.c. Which side the original's declaration was on is
the question; until then the twelve completions of the tag stay, under
their typedef names (`Plane`, `Poly`, `Floor`, `PolyInfo`).

**RULING NEEDED: `Src.unk1C` / `Src.unk20`.** `D_8029F440[]` (the ball's
seven pictures, code_801AE510.c binds each with func_8014FCF8 as a `Src`)
is `Pal *[]` in code_8018B310.c (Src's layout exactly) and `Grid *[]` in
code_801AE510.c, which reads and writes +0x1C a byte at a time and +0x20 a
halfword at a time (func_801B392C). So +0x1C and +0x20 are a `u8 *` and a
`u16 *` by the ROM, where `structs.h` has `s32` (a recorded choice:
RENAMES.md, Src). Retyping them is byte-identical in all 181 objects
(measured) but turns about forty integer uses (display-list words, the
`*D_8029F438 = ...` slots, func_801C6270's arguments) into `(s32)` casts in
four files. Either way the array can then be `Src *D_8029F440[]` in
`variables.h`. Not done: it reverses the recorded choice.

**Not reconciled, and why.** `Blur` (structs.h, 0x580, an f32 at +0x578)
and `NodeQ` (0x578) are the same allocation name: the platform allocates
0x580 bytes and writes the float, the player 0x578, and the list head at
0x802AA9E0 has its count at +0x578, so the node type is 0x578. Expressing
`Blur` as `{ NodeQ; f32; pad }` is open. The lower end of code_8019A990's
block, 0x802991A0..0x802996E4, is still declared under several types per
address (`D_802991A0` six ways, `D_802993A0` eight, `D_80299210`,
`D_80299250`, `D_80299290`, `D_802994B0`): those are code_80191120's and its
neighbours' list heads and need their node types reconciled first.

## 2026-12-08: the struct pass (`unify.py`)

After the 2026-12-07 session every function agent had left its own local
declarations behind, and the counts below had grown well past this file's
table. One automated pass then gave 51 struct names a single definition:

| | before the pass (main a723757) | after |
|---|---|---|
| types in `include/structs.h` | 39 | 89 |
| named struct definitions in the game files | 599 | 480 |
| struct names defined 2+ times | 121 | 73 |

`UNIFY_LOG.md` lists every name unified, every one tried and reverted and why,
and every one not tried. `unify.py`'s docstring says how it decides. What is
left is mostly not mechanical: about fifty names are generic ones (`Node`,
`List`, `Entry`, `Slot`) that several files use for unrelated records, or
records two files really read differently; they need a name each, or a ruling
from the code, before they can be shared. `unify.py plan --merge` shows the
current list.

Not done by that pass, and still the order of work below: the same struct
under different names where no struct tag links them (`inventory_classes.md`),
globals declared in several files (`var.py auto`), and prototypes
(`INVENTORY.md`: 426 declarations of C-defined functions are still written in
a caller's `.c`).

**The globals pass, same day (`var.py auto`).** Of 182 globals declared in two
or more game files, 99 are now declared once in `include/variables.h`; 67 are
declared differently from file to file and were left; 16 wait on a struct that
is not shared yet. `GLOBALS_LOG.md` has all three lists.

The rest of this file is as it stood before that pass; its numbers are older.


State of `feat/reconcile`. Every commit on it passed `make objcheck` and
`make verify`; each round handed over was also verified from a clean split.
`RENAMES.md` lists every change to something already published in the shared
headers.

The numbers below are from `INVENTORY.md`, which `inventory.py` regenerates.

| | start (main @ 6072f77, 33%) | now (main @ e2e3a9a, 59%) |
|---|---|---|
| prototypes in `include/functions.h` | 0 | 365, and 23 SDK prototypes in `include/PR/` |
| globals in `include/variables.h` | 0 | 209 |
| types in `include/structs.h` | 0 | 32, and seven macros |
| declarations of C-defined functions that differ from the definition in class, width, count or return | 96 | 11: 9 of SDK functions (`memcpy`, `strlen`, two sprite calls) |
| callers kept on their own declaration (`PROTOTYPE EXCEPTION`) | - | 1 (`func_801AE2E8` in code_80165340.c) |
| globals kept free-standing (`FREE-STANDING EXCEPTION`) | - | 1 (`D_8029F487` in code_801AE510.c) |
| global addresses declared from 2+ places | 265 | 159 |
| addresses declared free-standing inside an object another declaration makes whole | 108 | 53 (`BLOCKERS.md`: 62 counting each file's) |
| named struct definitions in the game files | 545 | 522 |
| struct names defined 2+ times | 111 | 115 |

Seventeen percentage points of new C landed between "start" and "now", each
file with its own local declarations, so the last rows are a moving target:
the queue grows with the decompilation. The count of free-standing addresses
went back up (57 after the last round) for a good reason: code_80133E60.c
now DEFINES `D_801FAA90[5]`, so its extent is known and the names other
files have inside it are visible.

## Done

**Prototypes.** Every function defined in C that another file calls and
whose prototype needs only shared types is in `functions.h` (224), except
three that a held file still declares differently (`func_801785E0`,
`func_80178704`, `func_801399EC`). Every caller's declaration in a file
that is free agrees with the definition in what a caller's code depends on.

**Types in `structs.h`:** `Vec3f`, `Quat`, `MtxF`, `Actor` (0xE4),
`ActorList` (0xE8), `ActShad`, `ActBeh`, `ActStats`, `ActAnim`, `SfxSlot`,
`Unk801E7530`, `Camera`, `Pad190`, `Unk5AC`, `Unk164`, `Plat`, `PlatList`, `Ptcl`,
`PtclList`, `Box`, `Hit`, `Instr`, `NmeAi`, `Unk300`, `Src`, `WidgetSub`,
`WidgetDesc`, `Spr`, `SprList`, `Pcl`, `Bullet`, `BulletList`. Tags only: `struct ActSkel`,
`struct ActCol`, `struct ObjPlane`, `struct StatsTrig`, `struct AnimSeg`, and the
fourteen platform blocks (`struct PlatDest` ... `struct Blur`).
Macros: `VSUB`, `VADD`, `VDOT`, `VSCALE`, `VEC_LEN_XZ`, `VEC_LEN`,
`VEC_SCALE_XZ`.

**The actor record.** Every free file's own view of the 0xE4 record is
`Actor`. `unk78` and `unk84` are settled as `Vec3f` (each is copied whole;
the code that indexes them matches on the struct). Still private: the
per-function views in code_80182090.c, code_801425D0.c's second view `Obj`
(0x120), and the 0x300-byte
record that opens with an actor (`Unk300` in six files, `Rec`, `Stage`,
`ObjK`, `Body`).

**The camera object** (`Camera D_8028F9C8`; base 0x8028F9C8 or 0x8028F9C4,
the ROM does not decide): every free file is on it, including the two whose
`Aud D_8028FA00` was the same object from +0x38 and the two whose `Hud` was
its +0x100, and fifteen free-standing symbols inside it are members.

**Controller state** (`Pad190 D_801FAA90[]`): six files.

**The game-state record** at 0x801E7530 (`Unk801E7530`).

**The platform record** (`Plat`, 0x180, the ROM's name and size; `PlatList
D_802904D0`): thirteen files' views merged, the actor at +0x80 as `act`,
the fourteen blocks as tags under the ROM's allocation names.

**The footprint record** (`Ptcl`, 0x90; `PtclList` at 0x8029F170): five
files' views merged.

**Vector macros.** One family of address-taking macros now serves every
site that had needed a pointer variable (`EXCEPTIONS.md`); the four in
`func_8016A058` are measured and wait as a patch for the held file.

**Globals.** 196 in `variables.h`, among them the whole `.bss` of code_80133E60.c as one ordered run (the `.bss` rule at the top of that header).

## Left

`BLOCKERS.md` (generated by `blockers.py`): 61 file-symbol pairs still
declared as globals of their own inside a larger object, 22 of them at
addresses a function still in assembly references (each row names those
functions and their files); and per unmatched function the members it will
need. All convertible now.

In the owner's order:

1. (done) `Actor.unk64` is a `Vec3f`; the collision plane has one tag,
   `struct ObjPlane`; `func_80133998`, `func_80133B9C` and `func_801B39DC`
   have prototypes read off their bodies; `Quat` is `{ Vec3f xyz; f32 w; }`;
   the demo cursor is `s16 *`. Left from these: call sites that pass an
   `Unk300 *` where the prototype says `Actor *` (they go with the `Unk300`
   merge, as `&o->actor`).
2. (done) `Unk300`/`NmeAi`/`Instr` and `Box` are shared; the enemy array
   `D_802996E8[]` is in `variables.h`; `D_802993E8` was that array indexed
   `[n - 1]`, not an object. `Hit` is shared (its flags are s16 by the
   ROM). The sprite record is shared as `Spr` (allocated as "Spr" and
   "Obj_Sprite"), with `Src`, `WidgetDesc`, `WidgetSub` and the list
   `SprList` (`D_802892D8`); `Pcl` on top of it (an actor, four bytes, a
   sprite; `D_802A2000[120]`), and `func_801B66D4` returns one. The node
   of the list at 0x8029F210 is shared as `Bullet` (0x184, allocated under
   that name by `func_801AA5BC`: two links, an actor at +8, two sprites at
   +0xEC), with `BulletList` (`D_8029F210`); eleven views of the node in
   eleven files and five of the list are on it, and the six functions that make, link and unlink one have
   prototypes. Next: `Meter`, `NodeK`, `Level`.
3. The platform block definitions (`PlatSpin` seven files, `PlatPath` six,
   ...); `ActSkel` and the mesh node; `ActCol`.
4. List heads into `variables.h`: `D_8029F170` (`PtclList`; code_8011C7F0.c
   has a 4-byte `Link`), 0x802991A0/0x802991A8 (one object), `D_801F9628`.
5. `D_8028F780`'s element type; `func_80147000` (fifteen unsigned sites to
   four signed); `VCOPY`/`VZERO`/`VEC_ZERO` into the macro family.
6. SDK: `osViSetMode`, `osPiStartDma`, the `osSpTask` functions, `sprintf`
   (no held file blocks it now), `sinf`/`cosf`, the `sp` functions, the
   thread objects. `memcpy` and `strlen` must NOT take the libc prototype.
7. The `$Revision` pair as `#ident` in the fourteen files that still have
   assembly functions, as each is completed.
8. Functions still in assembly declared differently by their callers; the
   other struct names defined more than once (`inventory_classes.md`, 84
   groups).

Open questions about what is already shared are in `EXCEPTIONS.md`.

## Held files

None, since main @ 1b2c2f9: every function agent has finished and this is
the only work going on in the tree. `proto.FROZEN` is empty. Everything that
had waited on a held file is open (the list is in "Left").

## Things found on the way that are not reconciliation

- `func_80182018` called `func_8015CB44()` with no argument (fixed).
- `func_80147000`'s parameter type is a choice the ROM does not make
  (`EXCEPTIONS.md`).
- `Actor.unk18` is read as a float by one matched function and stored as an
  integer by another, through two views in code_801425D0.c.
- code_80165340.c's `Unk8029020C` (what `D_8029020C` points to) reaches
  members exactly 8 bytes above an actor record's: possibly an 8-byte header
  followed by an `Actor`. Not established.
- The first version of `objcheck.py` compared raw relocations and would have
  recorded a false exception for every member conversion; it now compares the
  bytes as linked.
