# Reconciliation: where it stands

State of `feat/reconcile`. Every commit on it passed `make objcheck` and
`make verify`; each round handed over was also verified from a clean split.
`RENAMES.md` lists every change to something already published in the shared
headers.

The numbers below are from `INVENTORY.md`, which `inventory.py` regenerates.

| | start (main @ 6072f77, 33%) | now (main @ f63dc15, 42%) |
|---|---|---|
| prototypes in `include/functions.h` | 0 | 185 |
| globals in `include/variables.h` | 0 | 164 |
| types in `include/structs.h` | 0 | 11 |
| declarations of C-defined functions that differ from the definition in class, width, count or return | 96 | 33: 21 of SDK functions, 12 of functions in the files that landed since |
| ... that differ only in the names of pointed-to types | 194 | 129 |
| callers kept on their own declaration (`PROTOTYPE EXCEPTION`) | - | 0 |
| globals kept free-standing (`FREE-STANDING EXCEPTION`) | - | 0 |
| global addresses declared from 2+ places | 265 | 114 |
| ... whose declared types differ in layout | 66 | 58 |
| addresses declared free-standing inside an object another declaration makes whole | 108 | 89 |
| named struct definitions in the game files | 545 | 533 |
| struct names defined 2+ times | 111 | 116 |

The last three rows went UP between rounds: nine percentage points of new C
landed with its own local declarations. The work queue grows with the
decompilation; "now" is not comparable with "start" row for row.

## Done

**Prototypes.** Every function defined in C that another file calls and
whose prototype needs only shared types is in `functions.h`: 185. For the
rest every caller's declaration agreed with the definition in everything a
caller's code depends on, as of the last pass; the 12 new rows above are
from files that landed afterwards and have not had that pass.

**Types in `structs.h`:** `Vec3f`, `Quat`, `MtxF`, `Actor` (0xE4),
`ActorList` (0xE8), `ActShad`, `ActBeh`, `ActStats`, `ActAnim`, `SfxSlot`,
`Unk801E7530`. Tags only: `struct ActSkel`, `struct ActCol`,
`struct ObjPlane`, `struct StatsTrig`, `struct AnimSeg`.

**The actor record.** Every file's own view of the 0xE4 record is `Actor`
now, including code_8015C350.c and code_80155B90.c (whose 0xE8 `Ent` was the
type of the three list sentinels: those are `ActorList`). Still private:
the per-function views in code_80182090.c (`Actor_80182F0C`,
`Actor_80183240`), code_801425D0.c's second view `Obj` (0x120), and the
0x300-byte record that opens with an actor (`Unk300` in six files, `Rec`,
`Stage`, `ObjK`, `Body`).

**The game-state record** at 0x801E7530 (`Unk801E7530`): all five struct
definitions and all nine free-standing spellings of its members.

**Globals.** 164 in `variables.h`, including the three actor records, with
the evidence for each one's base at its declaration.

## Left

In the order agreed with the project owner:

1. **The camera object** (`Camera D_8028F9C8`; base 0x8028F9C8 or 0x8028F9C4,
   the ROM does not decide). Evidence and a per-file list of changes are in
   `notes/code_80162BE0/README.md`.
2. **Vector macros** (`VSUB`/`VADD` with every operand an address) in a
   shared header, and the "read through a pointer" sites retried with them
   (`EXCEPTIONS.md`).
3. **`Pad190`**, the controller state at 0x801FAA90, private in five files;
   evidence table in `notes/code_80133E60_NOTES.md`.
4. **`Unk5AC D_8028FBD8`, `D_80290188`, `Unk164 D_8029F468`** from
   code_80165340.c into the headers, then the free-standing symbols inside
   them in the other files. `Unk5AC`'s members were measured in one function;
   the other files are the test of that layout.
5. **`ActSkel` and `ActCol`.** `ActCol` (0x18C by the allocator) has real
   disagreements at +0, +0x58 (an array of 0x24-byte elements two files type
   differently), +0x70/+0x74 and +0x178.
6. **SDK functions the game declares for itself** (21 declarations). `memcpy`
   and `strlen` must NOT take the libc prototype (code_8014F400.c records
   why). code_801B7B40.c's local display-list macros against `PR/gbi.h`.
7. **Functions still in assembly, declared differently by their callers**
   (18 of 51).
8. **The other struct names defined more than once** (116).
   `inventory_classes.md` groups the definitions by object (98 groups).
9. **The input queue**: each finished file's notes end with "declarations
   that belong in the shared headers" and "where other files disagree".

Open questions about what is already shared are in `EXCEPTIONS.md`: the
types the ROM has not decided, the sites read through a pointer, and
`Actor.unk78`/`unk84`/`unk90`/`unkAC`.

## Held files

code_80191120.c, code_80165340.c, code_8011C7F0.c, code_8019A990.c and
code_8012C5E0.c are being worked on by other agents (`proto.FROZEN`). They
get only edits a header change forces. `func_80142928`, `func_8015C840` and
`func_8016049C` cannot go to `functions.h` until code_80191120.c stops
declaring them with `Unk300 *`.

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
