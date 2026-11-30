# Reconciliation: where it stands

State of `feat/reconcile`. Every commit on it passed `make objcheck` and
`make verify`; each round handed over was also verified from a clean split.
`RENAMES.md` lists every change to something already published in the shared
headers.

The numbers below are from `INVENTORY.md`, which `inventory.py` regenerates.

| | start (main @ 6072f77, 33%) | now (main @ aa9d930, 43%) |
|---|---|---|
| prototypes in `include/functions.h` | 0 | 222 |
| globals in `include/variables.h` | 0 | 164 |
| types in `include/structs.h` | 0 | 13, and seven macros |
| declarations of C-defined functions that differ from the definition in class, width, count or return | 96 | 25: 21 of SDK functions, 4 in held files |
| ... that differ only in the names of pointed-to types | 194 | 125 |
| callers kept on their own declaration (`PROTOTYPE EXCEPTION`) | - | 0 |
| globals kept free-standing (`FREE-STANDING EXCEPTION`) | - | 0 |
| global addresses declared from 2+ places | 265 | 111 |
| ... whose declared types differ in layout | 66 | 55 |
| addresses declared free-standing inside an object another declaration makes whole | 108 | 80 |
| named struct definitions in the game files | 545 | 534 |
| struct names defined 2+ times | 111 | 113 |

Ten percentage points of new C landed between "start" and "now", each file
with its own local declarations, so the last rows are a moving target: the
queue grows with the decompilation.

## Done

**Prototypes.** Every function defined in C that another file calls and
whose prototype needs only shared types is in `functions.h` (222), except
three that a held file still declares differently (`func_801785E0`,
`func_80178704`, `func_801399EC`). Every caller's declaration in a file
that is free agrees with the definition in what a caller's code depends on.

**Types in `structs.h`:** `Vec3f`, `Quat`, `MtxF`, `Actor` (0xE4),
`ActorList` (0xE8), `ActShad`, `ActBeh`, `ActStats`, `ActAnim`, `SfxSlot`,
`Unk801E7530`, `Camera`, `Pad190`. Tags only: `struct ActSkel`,
`struct ActCol`, `struct ObjPlane`, `struct StatsTrig`, `struct AnimSeg`.
Macros: `VSUB`, `VADD`, `VDOT`, `VSCALE`, `VEC_LEN_XZ`, `VEC_LEN`,
`VEC_SCALE_XZ`.

**The actor record.** Every free file's own view of the 0xE4 record is
`Actor`. `unk78` and `unk84` are settled as `Vec3f` (each is copied whole;
the code that indexes them matches on the struct). Still private: the
per-function views in code_80182090.c, code_801425D0.c's second view `Obj`
(0x120), code_801B4010.c's own list type for 0x8026A148, and the 0x300-byte
record that opens with an actor (`Unk300` in six files, `Rec`, `Stage`,
`ObjK`, `Body`).

**The camera object** (`Camera D_8028F9C8`; base 0x8028F9C8 or 0x8028F9C4,
the ROM does not decide): every free file is on it, including the two whose
`Aud D_8028FA00` was the same object from +0x38 and the two whose `Hud` was
its +0x100, and fifteen free-standing symbols inside it are members.

**Controller state** (`Pad190 D_801FAA90[]`): six files.

**The game-state record** at 0x801E7530 (`Unk801E7530`).

**Vector macros.** One family of address-taking macros now serves every
site that had needed a pointer variable (`EXCEPTIONS.md`); the four in
`func_8016A058` are measured and wait as a patch for the held file.

**Globals.** 164 in `variables.h`.

## Left

1. **When the held files are free** (each is mechanical, and listed in
   `RENAMES.md`): code_80165340.c: `Eye` -> `Camera`, `Pad190Priv` ->
   `Pad190`, the vector-macro patch, its declaration of `func_801785E0`.
   code_8011C7F0.c: `Pad190Priv` (based at 0x801FAA92) -> `Pad190`, the
   camera members `D_8028F9CC`/`FAC8`/`FAF4`/`FB24`, `func_801399EC`.
   code_8019A990.c: `D_8028FAC8`/`FAD0`, four declarations that disagree
   with their definitions, `func_80178704`. Then `D_8028F9C8` and
   `D_801FAA90` can go to `variables.h`.
2. **`Unk5AC D_8028FBD8`, `D_80290188`, `Unk164 D_8029F468`** from
   code_80165340.c (held) into the headers, then the free-standing symbols
   inside them in the other files. `Unk5AC`'s members were measured in one
   function; the other files are the test of that layout. Four files have
   since named more of its padding.
3. **`ActSkel` and `ActCol`.** `ActCol` (0x18C by the allocator) has real
   disagreements at +0, +0x58 (an array of 0x24-byte elements; `Hit` has
   separate bytes at +0x20/+0x21 and a signed short at +0x22 per
   code_80191120.c), +0x70/+0x74 and +0x178.
4. **The 0x300-byte record** (`Unk300` and its other names). Three of its
   files are free now; code_8019A990.c, the largest user, is held.
5. **SDK functions the game declares for itself** (21 declarations).
   `memcpy` and `strlen` must NOT take the libc prototype (code_8014F400.c
   records why).
6. **Functions still in assembly, declared differently by their callers**
   (17 of 52).
7. **The other struct names defined more than once** (113; 95 groups in
   `inventory_classes.md`).
8. **The input queue**: the "belongs in the shared headers" and "where
   other files disagree" sections of `notes/code_80179810_NOTES.md`,
   `code_80197360_NOTES.md`, `code_801B4010_NOTES.md`,
   `code_80162BE0/README.md`, `code_80133E60_NOTES.md`,
   `code_80191120_NOTES.md`. Taken from it so far: `func_801B70F8`'s third
   parameter, `Camera.unk17C`, the sub-object members.

Open questions about what is already shared are in `EXCEPTIONS.md`.

## Held files

code_80133E60.c, code_80165340.c, code_8011C7F0.c, code_8019A990.c and
code_8012C5E0.c (`proto.FROZEN`). They get only edits a header change
forces. Note for code_80133E60.c: it was free when `Pad190`, `Camera` and
the vector macros moved out of it into the headers, so on this branch it no
longer has its private copies; a branch forked from main @ aa9d930 still
does.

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
