# Reconciliation: where it stands

State of `feat/reconcile`. Every commit on it passed `make objcheck` and
`make verify`; the last one was also verified from a clean split.

The numbers below are from `INVENTORY.md`, which `inventory.py` regenerates.
"Start" is the first measurement after merging main @ 6072f77.

| | start | now |
|---|---|---|
| prototypes in `include/functions.h` | 0 | 176 |
| globals in `include/variables.h` | 0 | 161 |
| types in `include/structs.h` | 0 | 4 |
| declarations of C-defined functions that differ from the definition in class, width, count or return | 96 | 21, all of SDK functions |
| ... that differ only in the names of pointed-to types | 194 | 124 |
| callers kept on their own declaration (`PROTOTYPE EXCEPTION`) | - | 0 |
| globals kept free-standing (`FREE-STANDING EXCEPTION`) | - | 0 |
| global addresses declared from 2+ places | 265 | 89 |
| ... whose declared types differ in layout | 66 | 53 |
| addresses declared free-standing inside an object another declaration makes whole | 108 | 91 |
| named struct definitions in the game files | 545 | 488 |
| struct names defined 2+ times | 111 | 102 |
| ... conflicting where both files use the bytes | 25 | 23 |

## Done

**Prototypes (step 3).** Every function defined in C that another file calls
and whose prototype needs only scalars, `Vec3f`, `Quat` or `Actor` is in
`functions.h` and nowhere else: 176. For the rest (their prototype names a
type that is not shared yet) every caller's declaration agrees with the
definition in everything a caller's code depends on. No exceptions; two
definitions were corrected from their callers (`EXCEPTIONS.md`).

**Basic types (step 4).** `Vec3f` (27 definitions under five names) and
`Quat` (14 under two).

**The actor record (step 5).** `Actor`, 0xE4 bytes, in `structs.h`, merged
from the members each file's matched code reaches. On it: code_8010E0D0,
8011AB30, 8011C7F0, 801425D0, 8014A5C0, 80165340, 801779C0, 80180A80,
80182090 (two of its three views), 801A8E30 (`World`), 801AE510 (`Rec`),
801B7B40. The three records at 0x802902D8, 0x8029F978 and 0x8028F8E0 are
`Actor` in every file that is free to edit except the two below, and 23
symbols inside them became members.

**The game-state record (a known item: the fade object declared two ways).**
`Unk801E7530`, 0x60 bytes; all five struct definitions and all nine
free-standing spellings of its members, in fourteen files, are on it.

**Globals.** 161 in `variables.h`: the globals that two or more files
declared with one and the same type and that lie outside any larger object,
plus `D_801E7530` and four `Actor` objects.

## Left, in the order I would take it

1. **code_8015C350.c and code_80155B90.c onto `Actor`.** Their `Ent` is
   0xE8 bytes because it is also the type of the three list sentinels, which
   carry a count at +0xE4. The sentinels are an actor-sized record followed
   by a count (`{ Actor head; s32 count; }`, the idiom the tree already has
   as `ListC`, `ListB`, `ListP`): 0x80269F70 and 0x8026A058 are exactly 0xE8
   apart and 0x8026A148 is 8 bytes further than that again, so the three are
   not one array. Five files type the
   sentinels five ways (`Ent`, `Node`, `Obj` 0x120, `List2`, a pointer). The
   other obstacle is `unk84`: code_8015C350.c indexes it with a variable
   (`unk84[arg1]`), code_80165340.c copies it as an aggregate. `Actor` has it
   as a Vec3f; whether `(&p->unk84.x)[i]` is byte-identical there is the
   first thing to measure. This unlocks 11 prototypes (everything taking
   `Ent *`) and `D_802902D8` / `D_8029F978` in `variables.h`.
2. **The six actor sub-objects.** Declared by tag in `structs.h`
   (`struct ActSkel` ... `struct ActAnim`) and defined locally in each file
   that looks inside one. Definitions carrying each tag today: ActSkel 6,
   ActStats 8, ActCol 5, ActBeh 4, ActShad 2, ActAnim 2; the files not yet on
   `Actor` have more under their own names (`inventory_classes.md` groups
   them: 15 definitions in the model-handle group). Each is a merge like
   `Actor`'s. "ActCol" is 0x18C bytes by the ROM's own allocator call and
   the files reach different parts of it.
3. **The 0x300-byte record that opens with an actor** (`Unk300` in five
   files, `Rec`, `Stage`, `ObjK`): code_80191120.c and code_80197360.c are
   held, so it waits for them.
4. **`Unk5AC D_8028FBD8`, `D_80290188`, `Unk164 D_8029F468`** from
   code_80165340.c into the headers, then the free-standing symbols inside
   them in the other files (code_8019A990.c has the most, as one-element
   arrays). 0x8028FBD8 is the largest single source of the 91 rows left.
5. **The camera object.** Not touched: the agent on code_80162BE0.c is
   settling its base. code_8011AB30.c and code_801B7B40.c still declare
   `Aud D_8028FA00`, code_80165340.c `Eye D_8028F9C8`, three files a Vec3f or
   three floats at 0x8028FA00.
6. **SDK functions the game declares for itself** (21 declarations:
   `osRecvMesg`, `osSendMesg`, `osSetTimer`, `spColor`, `spDraw`, `memcpy`,
   `strlen` ...). The game files include no SDK header today; `structs.h`
   says why (`Gfx`, `Vtx`, `Mtx`, `Sprite` exist on both sides). `memcpy` and
   `strlen` must NOT take the libc prototype: code_8014F400.c records that
   cc1 then expands them inline where the ROM calls the out-of-line copy.
   code_801B7B40.c's local display-list macros against `PR/gbi.h` belong
   here too (its `gSPVertex` is the older F3DEX form).
7. **Functions still in assembly, declared differently by their callers**
   (15). There is no definition to be the truth; the callee's own code is.
8. **The other struct names defined more than once** (102 in all).
   `inventory_classes.md` groups the definitions by object (85 groups). The ones that are one object under
   several names and already identical in layout (`Fog` x5, `Holder` x4,
   `Unk8028F82C` x4 ...) are mechanical; the generic names that cover
   unrelated things (`Obj` x12, `Node` x11) need renaming apart
   before anything with those names can be shared.

## Held files

code_80162BE0.c, code_801B4010.c, code_80179810.c, code_80197360.c and
code_80191120.c are being worked on by other agents and were not edited
after e13e89c. They still carry local prototypes and externs for things that
are in the shared headers (code_80191120.c: 34 declarations, 12 structs).
`func_80142928` could not go to `functions.h` because code_80191120.c
declares it with `Unk300 *`. When they come back: `proto.py auto` and
`var.py auto` over their declarations, then `retype.py fit` for their views
of `Actor`.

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
