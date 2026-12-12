# Renames and retypes of what is already in the shared headers

From main @ e9ae25a on, `include/structs.h`, `include/functions.h` and
`include/variables.h` are an interface other branches build against. Adding
to them needs no entry here. Changing the spelling or the type of something
that was already on `main` does, in the commit that makes the change, so
that a branch written against the old spelling can be fixed mechanically.

"Effect on other code" says what a file written against the old spelling
has to do; "nothing" means it still compiles to the same bytes unchanged.

| where | old | new | commit | reason | effect on other code |
|---|---|---|---|---|---|
| `Actor.unkE0` (structs.h) | `void *unkE0` | `struct ObjPlane *unkE0` | 3044a0e | the member is the actor's plane array, which the ROM names ("Obj_Planes", `numPolys * 0x78` bytes); code_80155B90.c indexes it, which `void *` cannot express | nothing for a file that only stores, passes or tests the pointer. A file that looks inside one defines its element type under the tag: `typedef struct ObjPlane { ... } Poly;` |
| `struct ActShad`, `struct ActBeh`, `struct ActStats`, `struct ActAnim` (structs.h) | incomplete tags; a file that looked inside one completed it itself: `typedef struct ActStats { ... } Mode;` | complete definitions, with typedef names `ActShad`, `ActBeh`, `ActStats`, `ActAnim` | a2a3a4a | all the files' definitions merged; no member conflicted | a file that completes one of these tags itself no longer compiles (redefinition). Delete its definition and map its members by offset: `retype.py fit FILE LocalName ActStats`. A file that only passes the pointers on is unaffected |
| `ActAnim.unk48` | `s32` in code_801425D0.c's old `Morph` (never in structs.h under that type; listed because code written against that file's view will have it as an integer) | `struct AnimSeg *` | a2a3a4a | func_8016A058 indexes it | a comparison with 0 is unaffected |
| `ActShad.unk04` | `void *unk04` | `struct ObjPlane *unk04` | d66e9bc | its address is what func_80191794 hands func_8015B524 as the `plane **` out-parameter | nothing: a file that stores or passes it compiles unchanged |
| `Unk5AC.unk4D0` | `void *` | `struct Plat *` | the commit that adds this row (feat/tu-8012C5E0) | func_8012EFD0 (code_8012C5E0.c) reads the platform's flags word through it (`lw 0x14` / `andi 0x4000`, 0x8012FA24); code_80165340.c only passes it to func_8015F910, whose last two parameters are `Plat *` | nothing: byte-identical in every object (`make objcheck`); a file that passes or tests the pointer compiles unchanged |
| `ActStats.unk00` | `u8` | `s8` | the commit that adds this row (feat/tu-8012C5E0) | func_801308A4 (code_8012C5E0.c) reads it with `lb` at six sites (0x80130A74 the first) and func_8012D478 at eleven more; the one earlier use, `unk00--` in code_80191120.c, is `lbu` / `addiu -1` / `sb` under either type | nothing: byte-identical in every object (`make objcheck`) |
| `Actor.unk78` | `f32 unk78[3]` | `Vec3f unk78` | 8ce6d39 | two functions copy it whole (0x80194EF8 and func_80195224, code_80191120.c), which an array cannot do; every file is byte-identical with the struct | `a.unk78[0]` / `[1]` / `[2]` -> `a.unk78.x` / `.y` / `.z`; passed as `f32 *` (func_8015C350): `a.unk78` -> `&a.unk78.x`; indexed with a variable: `a->unk78[i]` -> `(&a->unk78.x)[i]`. Done in every file in the tree, held ones included (code_8011C7F0.c 8 lines and one comment, code_80165340.c 23 lines) |
| `ActorList.head` | `Actor head` | `Actor sentinel` | bdbb6a3 | the member name the tree uses for this idiom (21 declarations in 13 files against 9); code_801B4010.c had the same struct as `ActList { Actor sentinel; s32 count; }` | `D_8026A148.head` -> `D_8026A148.sentinel` (likewise 0x8026A058, 0x80269F70). Done in code_8015C350.c, code_80155B90.c; no held file uses it |
| `Unk5AC.unk15` | `u8` | `s8` | a627bdd (feat/tu-80165340) | func_8016536C (code_80165340.c) reads it with `lb` at 0x80165D28 and compares it with 2; its one store, in func_80171924, copies the `s8 unk14` beside it | nothing: code_80165340.c is the only file that names it, and the store is `sb` under either type (`make verify` at a627bdd) |
| `Unk801E7530.unk11` | `u8` | `s8` | the commit that adds this row (feat/tu-8011C7F0) | func_80123514 (code_8011C7F0.c) reads it with `lb` at four sites (0x80123588, 0x801237F4, 0x80123B48, 0x801244C8) and its switch on it sign-extends from eight bits (0x80123A80); every other use only stores to it (func_80128DF8 and func_801246AC in the same file, `D_801E7530[0].unk11 = 2` in code_8019A990.c's func_801A0444) | nothing: a store is `sb` under either type; all 168 objects are byte-identical (`make objcheck` against a baseline saved from the verified tree in front of the change) |
| `Ptcl` +0x08, +0x31, +0x40, +0x42, +0x88 (structs.h) | `u8 pad08[4]`, `u8 pad31[3]`, `u8 pad40[0x4A]` | `s32 unk08`; `u8 unk31`, `u8 pad32[2]`; `s16 unk40`, `s16 unk42`, `u8 pad44[0x44]`, `s16 unk88` | 9898fc6 | func_801A69F8 compares +0x08 and reads +0x31 and +0x42; func_801A6844 writes all five (code_801A6820.c) | nothing: no file named the pads (`make objcheck`) |
| `Unk164.unk020` (structs.h) | `u8 unk020[0xE4]` | `Actor unk020` | 391de24 | func_8018C584 (code_8018B310.c) uses it exactly as the player's `D_8028FBD8.unk1F8`: tests its unkC8 (0x8029F550), writes its unk78.y (0x8029F504) | nothing: no file named it. A file with a free-standing global inside 0x8029F488..0x8029F56B can now spell it as a member: `D_8029F504` is `D_8029F468.unk020.unk78.y` |
| `Unk164` +0x163 (structs.h) | `u8 pad163` | `u8 unk163` | 19275ff | `lbu %lo(D_8029F5CB)` at 0x801AECF8 (func_801AEC14) | nothing |
| `func_801B39DC` (functions.h) | `void func_801B39DC(s8 arg0, s8 arg1, f32 arg2)` | `void func_801B39DC(s32 arg0, s32 arg1, f32 arg2)` | 66ae1d6 | the definition (now C) never extends either index; the s8 prototype had been read off func_801B3BB8's narrowing at the call, which is that caller passing the s8 global `D_8029F487` | a caller that relied on the prototype to narrow an int must narrow it itself; func_801B3BB8 now passes `D_8029F487`, code_8011C7F0.c passes constants and is unchanged |

## New shared names that a branch may already use locally

Not renames, but a `.c` that defines one of these names itself stops
compiling when it meets the header, so they are listed with the commit that
introduced them. Names introduced before main @ e9ae25a (`Vec3f`, `Quat`,
`Actor`, `Unk801E7530`) are not repeated here.

| name | kind | commit |
|---|---|---|
| `ActorList` | struct, 0xE8 | 3044a0e |
| `struct ObjPlane` | tag | 3044a0e |
| `Camera` | struct, 0x1D0 shown (code_80162BE0.c's, moved) | 83f15db |
| `Unk5AC`, `Unk164` | structs (code_80165340.c's, moved) | 81f8e78 |
| `struct Plat`, `struct Pcl`, `struct Ptcl`, `struct Prop`, `struct Plane`, `struct Unk300` | tags | 81f8e78 |
| `Pad190` | struct, 0x190 (code_80133E60.c's, moved) | ce26958 |
| `VSUB`, `VADD`, `VDOT`, `VSCALE`, `VEC_LEN_XZ`, `VEC_LEN`, `VEC_SCALE_XZ` | macros | bab4c33, 5260fb1 |
| `MtxF` | struct `{ f32 m[4][4]; }` | a2a3a4a |
| `ActShad`, `ActBeh`, `ActStats`, `ActAnim` | structs | a2a3a4a |
| `struct StatsTrig`, `struct AnimSeg` | tags | a2a3a4a |
| `SfxSlot` | struct, 0x1C. `src/code_80179810.c` and `src/code_80197360.c`, both held when it was introduced, define it locally and must drop their definition when they meet the header | the commit that adds this row |
| `Sprite`, `Bitmap` and the `sp*` prototypes | `include/structs.h` includes `PR/sp.h` (feat/shared-types). A game file's own `Sprite`, `Tile` or `sp*` declaration no longer compiles: `Tile` is `Bitmap`, `TextCtx` (code_80145680.c) is `Sprite`; the members by offset are sp.h's (`unk34` -> `bitmap`, `unk3C` -> `rsp_dl_next`, `unk28` -> `nbitmaps`, `unk04`/`unk06` -> `width`/`height`, `unk10` -> `expx`, `unk20` -> `LUT`; Bitmap `unk00`..`unk0E` -> `width`, `width_img`, `s`, `t`, `buf`, `actualHeight`, `LUToffset`) | the commit that adds this row |

## Spellings the merge of main @ 5e866fe changed in files that landed there

Not renames of anything in the headers, but spellings other branches forked
from main @ 5e866fe will still have. All in commit 04a2b91.

| file | old | new | why |
|---|---|---|---|
| any file that completes `struct ActShad` / `ActBeh` / `ActStats` / `ActAnim` or defines `SfxSlot` itself | the local definition | deleted; the type is the shared one, under the shared name (`Beh` -> `ActBeh`, `Stats` -> `ActStats`, `Shad` -> `ActShad`, `UnkD0`/`UnkD4`/`UnkDC`/`UnkCC` likewise) | the header defines them (rows above) |
| code_80133E60.c, code_80162BE0.c | `ActBeh.unk24` (u8) and `.unk25` (s8) as two members | `unk24[0]`, `unk24[1]` | the shared struct has `s8 unk24[3]`: code_8015C350.c indexes it with a variable |
| code_80191120.c | `ActStats.unk18` as an f32 | `unk18.f` | the shared struct has `union { s32 i; f32 f; }` there (code_801425D0.c stores an integer zero and reads a float) |
| code_80197360.c | `struct AnimClip` | `struct AnimSeg` | the 12-byte entries `ActAnim.unk48` points to; the header's tag |
| code_80191120.c | `extern void func_80160728(Unk300 *o, f32);`, `extern void func_8015CB44(Unk300 *o);` | removed | functions.h declares both with `Actor *`; a second, different declaration does not compile |

## The camera object (83f15db and the commits after it)

`Camera` moved from code_80162BE0.c to structs.h unchanged except for four
members named out of its padding (`s16 unk178`, `f32 unk17C`, `f32 unk184`,
`s32 unk1A0`). Private views of the same object that a branch may still
carry, and what each becomes:

| private spelling | shared spelling |
|---|---|
| `Eye D_8028F9C8` (code_80179810.c; still in the held code_80165340.c and code_80191120.c) | `Camera D_8028F9C8`, same member names |
| `Aud D_8028FA00` (code_8011AB30.c, code_801B7B40.c) | `Camera D_8028F9C8`; `.pos` -> `.unk004.unk34`, every other member 0x38 higher (`unk0C8` -> `unk100`, `unk0D0` -> `unk108`, `unk0F4` -> `unk12C`, `unk0F8` -> `unk130`, `unk0FC` -> `unk134`, `unk13C` -> `unk174`, `unk140` -> `unk178`, `unk17C` -> `unk1B4`). `FIT_BIAS=0x38 retype.py fit FILE Aud Camera` does it |
| `Camera.unk17C` as `s32` (code_80133E60.c's copy) | `f32` (lwc1/swc1 at four sites; a `= 0` store there is now `= 0.0f`, same `sw $zero`) |

## Pad190 (ce26958)

Shared as code_80133E60.c had it: the per-button members are arrays of
fourteen. Private views a branch may still carry, and what each becomes
(`retype.py fit FILE Local Pad190` maps by offset):

| private spelling | shared spelling |
|---|---|
| scalars `unk036`, `unk037`, ... (code_8011AB30.c, code_801B7B40.c, code_80162BE0.c) | elements: `unk036[0]`, `unk036[1]`, `unk01A[10]`, `unk060[10]`, ... |
| `Stats D_801FAA90[]` (code_8014A5C0.c): `unk1A[]`, `unkE0[]` | `Pad190`: `unk01A[]`, `unk0E0[]` |
| `Pad190 D_801FAA92[]`, the array based two bytes in (code_8010E0D0.c; still in the held code_8011C7F0.c): `stick`, `unk34`..`unk37` | `Pad190 D_801FAA90[]`: `stickY`, `unk036[0]`..`[3]` (`FIT_BIAS=2`) |
| `Pad190` defined in the held code_80165340.c and code_8011C7F0.c | renamed `Pad190Priv` there, same layout as before, so that the files compile next to the shared type. That rename is the only edit made to those two files for this |

## Unk5AC, Unk164, D_80290188 (81f8e78)

The two state objects moved from code_80165340.c to structs.h with their
evidence; `D_8028FBD8`, `D_80290188[25]` and `D_8029F468` are in
variables.h. Six files had reduced copies under the same names; all are
deleted and every file links to the same bytes on the shared definitions.

| private spelling | shared spelling |
|---|---|
| a local `typedef struct Unk5AC { ... } Unk5AC;` or `Unk164` | delete it (`retype.py fit FILE Unk5AC Unk5AC`). A member the shared struct lacks is added to the shared struct, with its instruction |
| `extern s32 D_8029F468;` (code_8011AB30.c, code_801AE510.c) | `D_8029F468.unk00` |
| `extern s16 D_8028FBD8;` (code_801AE510.c) | `D_8028FBD8.unk00` |
| `extern s32 D_80290188;` (code_8014A5C0.c, code_80132940.c) | `D_80290188[0]` |
| `Unk164.unk04` as `Rec *` (code_80165340.c) | `struct Unk300 *`; that file's `Rec` now carries the tag `Unk300` |
| `Unk5AC.unk508` as `Obj *` (code_80179810.c, code_8012C5E0.c) or `Ply *` (code_80165340.c) | `struct Plat *`; those files' `Obj` carries the tag `Plat`. The platform record has ONE tag: code_80165340.c's second view of it, `Ply`, is folded into its `Obj` (`unk508->unk54` -> `->unk054`, `unk508->unk13C` -> `->unk080.unkBC.x`) |
| `Unk5AC.unk544` (a scalar in code_80165340.c's local copy) | `unk540[2]`: the ROM indexes +0x540 with a variable up to 3 |
| `Unk5AC.unk558` as `void *` (the first shared version) or `NodeI *` (code_80179810.c) | `struct Ptcl *`; code_80179810.c's `NodeI` carries the tag `Ptcl` |
| `Unk5AC.unk518` as `void *` (the first shared version) | `struct Pcl *` |
| `Unk5AC` +0x1F8..+0x4A3 as bytes | `Actor unk1F8`, `unk2DC`, `unk3C0` |
| a local reduced `Unk5AC` / `Unk164` (code_8011C7F0.c) | deleted; `Unk164.unk124` (`SfxSlot[2]`) and `unk161` (`u8`) are in the shared struct |

Edits this made in HELD files, all forced by the shared names:
code_80165340.c (the three definitions and their comments moved out; `Rec`
tagged `Unk300`; `Eye` deleted; `Ply` folded into `Obj`, tagged `Plat`, four
uses respelled; `unk544` -> `unk540[2]`, three uses), code_80133E60.c (its
`Unk5AC` deleted), code_8019A990.c (its `Unk5AC` and `Unk164` deleted),
code_8012C5E0.c (its `Unk5AC` deleted, its `Obj` tagged `Plat`),
code_8011C7F0.c (its reduced `Unk5AC` and `Unk164` deleted).

From main @ fe8c86d on, a new member of `Unk5AC`, `Unk164`, `Camera`,
`Pad190` or an `Act*` struct is named in `structs.h` (own commit, the
instruction cited), not in a private copy.

## SDK types the game uses: `PR/os_cont.h`

`OSContStatus` and `OSContPad` are defined once, in `include/PR/os_cont.h`,
which `structs.h` includes (and `src/libultra/io/controller.h`, where they
were). A game file must not define them: this cc1 rejects a second typedef.

| private spelling | shared spelling |
|---|---|
| a local `typedef struct { u16 button; s8 stick_x; s8 stick_y; u8 errno; } OSContPad;` (code_80133E60.c, code_8013FBC0.c, code_8012C5E0.c) | delete it; same member names |
| a local `OSContStatus` (code_80133E60.c) | delete it; same member names |

Edit in a HELD file, forced: code_8012C5E0.c (its `OSContPad`, six lines,
deleted).

`OSPri`, `OSId` (`PR/os_thread.h`), `OSMesg`, `OSMesgQueue`, `OSEvent`
(`PR/os_message.h`), `OSTime`, `OSTimer` (`PR/os_time.h`) are defined once,
moved out of `src/libultra/os/osint.h`, which includes the three headers;
`structs.h` includes them too. `OSThread` is not public (only its head is
known); a prototype names it `struct OSThread_s *`.

| private spelling | shared spelling |
|---|---|
| a local `typedef void *OSMesg;` (code_8017F25C.c, code_801326F0.c) | delete it |
| a local opaque `OSMesgQueue` (`u8[0x18]`) or `OSTimer` (`u8[0x20]`) (code_8017F25C.c) | delete it; the SDK's has the same size |
| `u8 D_801FA9F0[0x18]`, `u8 D_801FB268[0x18]` (code_80133E60.c defines them; `variables.h`) | `OSMesgQueue D_801FA9F0`, `D_801FB268`; a use that let the array decay is `&D_801FB268` |
| `void *D_801FAA20[8]`, `void *D_801FB264[1]` | `OSMesg ...` (the same type) |
| `extern u8 D_80201008[];` (code_801326F0.c, code_8013FBC0.c, code_8014F400.c, code_80150110.c) or `extern u8 D_80201008;` (code_80139D70.c) | `OSMesgQueue D_80201008` in `variables.h`; a use that let the array decay is `&D_80201008` |
| a hand-written declaration of an SDK function (`void osRecvMesg(void *, void *, s32);` and 22 more names, eight files) | delete it: the prototype is in `PR/os_thread.h`, `os_message.h`, `os_time.h`, `os_cont.h` or `os_vi.h`, which every game file sees through `structs.h`. A different local declaration no longer compiles |

## Plat, the platform record

One definition in `structs.h` (0x180 bytes; the name and the size are the
ROM's, from its allocation calls). Thirteen files had a view of it; all are
deleted and every file links to the same bytes. The blocks that hang off a
platform are tags named after the ROM's allocation names (`struct PlatSpin`
for "Plat_Spin", and so on); each file's own type for a block now carries
that tag and keeps its own typedef name and members.

| private spelling | shared spelling |
|---|---|
| a local `Obj` (code_80179810.c, code_8012C5E0.c, code_80165340.c, code_8011AB30.c, code_801779C0.c, code_80180A80.c), `Plat` (code_8011C7F0.c, code_80155B90.c, code_8015C350.c, code_80182090.c, code_8019A990.c, code_801B7B40.c) or `NodeS` (code_801B4010.c) for the platform | `Plat`; delete the local definition (`retype.py fit FILE Local Plat`) |
| `.prev` / `.next` at +0 and +4 (code_80179810.c, code_8012C5E0.c, code_8019A990.c, code_801B4010.c); `.next` at +0 (code_8011AB30.c, code_80165340.c, code_80180A80.c); `.unk000` | `.unk00`, `.unk04` (the tree was split three ways on which is `next`) |
| `.act` (four files), `.unk080` (code_80165340.c), `.actor` (code_801B4010.c) | `.act` |
| a member of the flattened actor: `.unkB4`, `.unk0B4`, `.unk11C`, `.unk13C`, `.unk148`, `.unk160`, ... (code_80155B90.c, code_8015C350.c, code_80182090.c, code_801B7B40.c, code_8011AB30.c, code_801779C0.c, code_80180A80.c) | `.act.unk34`, `.act.unk9C`, `.act.unkBC.x`, `.act.unkC8`, `.act.unkE0`, ...: the offset minus 0x80, in `Actor` |
| `.id` (code_80179810.c, code_8012C5E0.c), `.unk06C` | `.id` |
| `.drv` (code_80179810.c) | `.unk30` |
| `.sfx` (code_8011C7F0.c) | `.unk164` |
| three-digit names `.unk018`, `.unk02C`, `.unk034`, `.unk038`, `.unk050`, `.unk070`, `.unk078` (code_80165340.c and others) | `.unk18`, `.unk2C`, `.unk34`, `.unk38`, `.unk50`, `.unk70`, `.unk78` |
| `.unk0C` as an `f32` (code_80182090.c, code_80180A80.c) | `.unk08.y` |
| `.unk5C[3]` as `f32[3]` (code_80182090.c); `.unk5C`, `.unk64` as floats (code_801B4010.c) | `Vec3f unk5C` (copied whole at 0x8015CE98) |
| `.unk054` as `ActAnim *` (code_80165340.c) | `.unk54`, a `struct PlatRest *`; that file completes the tag with the s16 at +2 it reads |
| `.unk30` as `s32` (code_80182090.c), `.unk050` as `s32` (code_8015C350.c) | pointers to `struct PlatStr`, `struct PlatCat` |
| the block types' tags: `Burst`, `Orbit`, `Spin`/`Orbit98`/`View`/`PlatView`/`ObjSpin`, `Drv`/`ObjDef`, `Gear`/`Rec40`/`ObjGear`, `Path`/`Owner`/`Anim`/`ObjPath`, `Fall`/`Crumb`/`Wave`, `Push`/`Node`, `Box`/`Conf`, `Fan`, `Tele`, `Cat`/`ObjCat`, `Port`/`Rest`, `Trail` | `struct PlatDest`, `PlatOrbit`, `PlatSpin`, `PlatStr`, `PlatMvSpn`, `PlatPath`, `PlatCrumb`, `PlatPush`, `PlatConf`, `PlatFan`, `PlatTele`, `PlatCat`, `PlatRest`, `Blur` (the typedef names are unchanged) |

Edits this made in HELD files, all forced (a second definition of
`struct Plat` does not compile):
code_80165340.c (its `Obj` deleted and the type renamed, 15 mentions; nine
member names respelled as in the table, 106 accesses; a two-member
`struct PlatRest` added for the s16 it reads at +2 of `unk54`; four block
types tagged; three comments), code_8011C7F0.c (its `Plat` deleted; `.sfx`
-> `.unk164`, one access; four block types tagged), code_8019A990.c (its
`Plat` deleted, nothing else).

`PlatList D_802904D0` (`{ s32 count; Plat sentinel; }`) is in `structs.h` /
`variables.h`:

| private spelling | shared spelling |
|---|---|
| a local `ObjList` / `ListS` `{ count; sentinel; }` and its `extern ... D_802904D0;` (code_80179810.c, code_8012C5E0.c, code_801B4010.c) | delete both |
| `extern Plat D_802904D4;` (code_8011AB30.c, code_80155B90.c, code_80182090.c) | `D_802904D0.sentinel` |
| `extern ObjList D_802904D4;` with `{ next; prev; }` (code_80180A80.c) | `D_802904D0.sentinel.unk00`, `.unk04` |
| `extern s32 D_802904D0;` (code_80182090.c) | `D_802904D0.count` |

Still on `extern Plat D_802904D4;`: code_8011C7F0.c and code_80165340.c
(held).

## Ptcl, the footprint record

One definition in `structs.h` (0x90 bytes, the size the ROM allocates under
"Footprint"), and `PtclList` (`{ Ptcl sentinel; s32 count; }`, the list at
0x8029F170). `struct Ptcl` was a tag only since 1ba8120.

| private spelling | shared spelling |
|---|---|
| a local `Ptcl` (code_80165340.c, code_8019A990.c, code_801B4010.c) | delete it; the member names are the same |
| `NodeI` (code_80179810.c, code_801A6820.c) | `Ptcl` |
| `ListI` (the same two files) | `PtclList` |
| `Ptcl.unk0C` as `s32` (code_801B4010.c, which only stores zero in it) | `struct Plat *` |
| `ObjL` (code_801A6820.c, func_801A6FC0's argument) | `Ptcl`; its byte at +0x8B is `Ptcl.unk8B` |

`D_8029F170` is NOT in `variables.h`: code_8011C7F0.c (held) declares it as
a 4-byte `Link`. The two free files declare it `extern PtclList` themselves.

Edits in HELD files, forced: code_80165340.c and code_8019A990.c (their
`Ptcl` definitions and the comment above each deleted; no access changes).

## The three actor lists and D_80269F40 in variables.h

`ActorList D_80269F70`, `D_8026A058`, `D_8026A148` and `Actor *D_80269F40[]`
are declared once. `D_8026A058` is not inside anything: it is the second
list, directly behind the first (0x80269F70 + 0xE8). BLOCKERS.md had it
"inside `D_80269F70`" because code_801425D0.c declared that list's head with
a 0x120-byte type of its own.

| private spelling | shared spelling |
|---|---|
| `extern Obj D_80269F70;` with `.unk10`, `.unk14`, `.unkE4.w` (code_801425D0.c) | `D_80269F70.sentinel.unk10`, `.sentinel.unk14`, `.count` |
| `extern Actor D_8026A148;` (code_80182090.c, code_80179810.c) | `D_8026A148.sentinel` |
| `extern List2 D_8026A148;` with `.next` (code_801425D0.c) | `D_8026A148.sentinel.unk00` |
| `extern Obj *D_8026A148;` read as a pointer (code_80139D70.c) | `D_8026A148.sentinel.unk00` (the first actor of the list) |
| `Obj *D_80269F40[]` (code_801425D0.c) | `Actor *D_80269F40[]` |
| code_801425D0.c's `Obj` and `Obj2` for an actor; `q->unk27` | `Actor`; `q->unk26` (an s16 narrowed to `func_801A7AC4`'s `u8` parameter: the same load) |
| `Obj_80189224` (code_80188F90.c, `func_80189224`'s parameter) | `Actor` |

## Actor.unk64 is a Vec3f

| private spelling | shared spelling |
|---|---|
| `Actor.unk64`, `.unk68`, `.unk6C` as three `f32` (code_80165340.c, code_8019A990.c, code_80197360.c, code_801B4010.c) | `.unk64.x`, `.unk64.y`, `.unk64.z`; a whole copy is `a.unk58 = a.unk64;` with no cast |
| `extern Vec3f D_8029F9DC;` (code_80139D70.c) | `D_8029F978.unk64` |

## One tag for the collision plane: struct ObjPlane

`struct Plane` (a tag in `structs.h` since 81f8e78, for `Unk5AC.unk4E4`) is
gone: the record is the 0x78-byte triangle `struct ObjPlane` already named
(`Actor.unkE0`, `ActShad.unk04`).

| private spelling | shared spelling |
|---|---|
| `typedef struct Plane { ... } Plane;` (code_80133E60.c, code_80162BE0.c, code_80165340.c, code_80191120.c) | `typedef struct ObjPlane { ... } Plane;` (the typedef name is the file's) |
| `Unk5AC.unk4E4` as `struct Plane *` | `struct ObjPlane *` |
| `(Plane *)a.unkCC->unk04`, `((Poly *)a->unkE0)` | no cast: the file's type completes the tag (code_80179810.c and code_801B4010.c tagged their `Poly`) |

## Quat is { Vec3f xyz; f32 w; }

It was `{ f32 x, y, z, w; }`. The vector part is moved whole and passed on
its own in six files; see the comment at `Quat` in `structs.h`.

| private spelling | shared spelling |
|---|---|
| `q.x`, `q.y`, `q.z` (code_80147000.c, code_8015C350.c, code_80165340.c, code_80197360.c, code_8012C5E0.c, code_8019A990.c: 72 accesses) | `q.xyz.x`, `q.xyz.y`, `q.xyz.z`; `q.w` is unchanged |
| `(Vec3f *)&q`, `*(Vec3f *)&q` | `&q.xyz`, `q.xyz` |
| `Vec4` with `.xyz` and `.w` (code_801AE510.c) | `Quat` |
| `extern Quat D_801ED3E0;` in five files (`Vec4` in one) | `variables.h` |

## The demo cursor is s16 *

| private spelling | shared spelling |
|---|---|
| `u16 *D_801EC768`, `u16 *D_801FB260` (`variables.h` since 9f37346 / 2db5178; code_80133E60.c defines them) | `s16 *`; `*(s16 *)D_801FB260 = -1;` in code_80180A80.c loses its cast |

## Box

`Box { Vec3f pos; Vec3f size; }` is in `structs.h`.

| private spelling | shared spelling |
|---|---|
| a local `Box` with `pos`, `size` (code_80147000.c, code_80197360.c, code_8019A990.c, code_801B4010.c) | delete it |
| `Box` with `min`, `max` (code_8012C5E0.c) | `pos`, `size`: the second vector is an extent (`func_80148F10` adds it to the first) |
| `Spread` with `base`, `range` (code_80191120.c) | `Box`, `pos`, `size` |
| code_80179810.c's `Box` for the "Plat_Conf" block (`struct PlatConf`), indexed `(&c->pos.x)[i]` | a local `Conf { f32 unk00[3]; f32 unk0C[3]; }`, as code_80182090.c has it; nothing shows that block to be a `Box` |

## Unk300, NmeAi, Instr: the enemy record

`Instr` (0x48), `NmeAi` (0x1E4) and `Unk300` (0x300) are defined in
`structs.h`; `struct Unk300` was a tag only since 81f8e78. Eight files had
views; all are deleted and every object is byte-identical.

| private spelling | shared spelling |
|---|---|
| a local `Unk300` (seven files) or `Rec` (code_80165340.c) | `Unk300 { Actor actor; NmeAi ai; SfxSlot unk2C8[2]; }` |
| code_80191120.c's flattened record: `o->unk034`, `o->unk0D8`, `o->unkBC` ... (857 accesses) | `o->actor.unk34`, `o->actor.unkD8`, `o->actor.unkBC.x` ...: the same offset in `Actor` |
| `.unkE4` for the AI block (code_80191120.c) | `.ai` |
| `.sfx` (code_8011C7F0.c, code_8012C5E0.c); `.ai.unk1E4` (code_80197360.c, whose `NmeCfg` reached to the end of the record) | `.unk2C8[n]`; the slots are not inside `ai` (see `Unk300`) |
| `Rec.unk000`, `.unk248`, `.unk278`, `.unk27C` (code_80165340.c); `.unk27C`, `.unk290[6]` (code_80182090.c) | `.actor`, `.ai.unk164`, `.ai.unk194`, `.ai.unk198`, `.ai.unk1AC` (a `Box`) |
| `NmeCfg` (code_80197360.c) | `NmeAi` |
| `NmeAi.unk4C`, `.unkC4`, `.unkEC`, `.unk166`, `.unk168`, `.unk16A`, `.unk048` | `.normal`, `.conditional`, `.attack`, `.numNormal`, `.numConditional`, `.numAttack`, `.unk48` |
| `Instr.unk04.area` / `.ofs` / `.flags` (code_80191120.c); `Vec3f unk04` (code_8012C5E0.c) | `.unk04.box` / `.unk04.v` / `.unk04.i` |
| `Instr.unk10` (code_80197360.c, code_8019A990.c) | `.unk04.box.size` |
| `Instr.unk1C` as a plain `s32` (code_8012C5E0.c) | `.unk1C.i` |
| a `Unk300 *` passed where the prototype says `Actor *` (`func_80133998(o, ...)` and nine more functions, 133 calls in four files) | `&o->actor` |

## Hit

`Hit` (0x24, an actor's collision sphere) is in `structs.h`.

| private spelling | shared spelling |
|---|---|
| a local `Hit` (code_8012C5E0.c, code_80165340.c, code_80191120.c, code_8019A990.c) | delete it |
| `u16 flags` (code_8012C5E0.c, code_8019A990.c), `u16 unk22` (code_80165340.c) | `s16 flags`: the ROM decides the sign (see the type) |

## Spr, Src, WidgetDesc, WidgetSub, SprList, Pcl

The sprite record (0x38), its picture, what it animates from, the list of
sprites at 0x802892D8 and the particle (0x120: an actor, four bytes, a sprite)
are in `structs.h`; `D_802892D8`, `D_801EFD64[]` and `D_802A2000[120]` are in
`variables.h`.

Published on `main` before this and changed:

| was | now |
|---|---|
| `struct Prop` (tag only) and `struct Prop *unk568[2]` in `Unk5AC` | `Spr`, `Spr *unk568[2]` |
| `struct Pcl` (tag only) and `struct Pcl *unk518` in `Unk5AC` | the complete `Pcl`; `struct Pcl *` still names it |

Private spellings:

| private spelling | shared spelling |
|---|---|
| a local `ObjA` (code_8010E0D0.c, code_8011C7F0.c, code_8014A5C0.c), `Widget` (code_8012C5E0.c, code_8014A5C0.c), `Spr` (code_80155B90.c, code_8015C350.c), `Prop` (code_80165340.c) | `Spr` |
| `Widget.prev` at +0 (code_8012C5E0.c) | `.next` |
| `ObjA.unk10` (code_8011C7F0.c) | `.unk0C.y` |
| `ObjA.unk29` (code_8014A5C0.c) | `.unk24.unk05` |
| `Prop.unk2C`, `.unk2E`, `s16` (code_80165340.c) | `.unk24.unk08`, `.unk24.unk0A`, `u16`: two files convert them to float after `lhu` |
| a local `Img` (code_80155B90.c, code_8015C350.c), `PropSrc` (code_80165340.c), `Src` (four files) | `Src` |
| `void *unk1C` in `Src` (code_8011C7F0.c) | `s32 unk1C` |
| `u16 unk0E` in `WidgetDesc` (code_80182090.c, code_80191120.c) | `s16 unk0E` (same code in both) |
| `s32 *unk00` in `WidgetSub` (code_80182090.c) | `Src **unk00` |
| `WidgetDesc *unk20` in `Garib` (code_80182090.c, code_80191120.c) | `Src *unk20`: it is the sprite's picture, whose +0xC/+0xE they read |
| `PropSrc D_801EFD64[]` (code_80165340.c) | `WidgetDesc D_801EFD64[]` |
| a local `ListA` with `.head` (three files); `extern Widget D_802892D8` (code_8012C5E0.c) | `SprList`, `.sentinel`; `D_802892D8.sentinel` |
| a local `Pcl` (six files), `Rec120` (code_8011C7F0.c, code_80179810.c), `Obj120` (code_801B4010.c), `Obj` (code_801425D0.c) | `Pcl` |
| `Pcl.unk24`, `.unk28`, `.unk58`, `.unk70`, `.unkD0` and the `unk0NN` forms of them (four files); `.unk000`, `.actor` | `.act.unk24` ...; `.act` |
| `s32 unk28` in `Pcl` (code_80191120.c, code_8019A990.c) | `.act.unk28`, `u32` |
| `Mat *unkD0` in `Pcl` (code_8011AB30.c, code_801B7B40.c) | `.act.unkD0`, an `ActBeh *` (its `unk18`) |
| `Pcl.unkF8` | `.unkE8.unk0C.y` |
| `Pcl.unk100`, `.unk102` | `.unkE8.unk18`, `.unkE8.unk1A` |
| `Pcl.unk105` ... `.unk109` | `.unkE8.unk1D` ... `.unkE8.unk21` |
| `Pcl.unk110`, `.unk112`, `.unk113`, `.unk114`, `.unk116`, `.unk11A` | `.unkE8.unk24.unk04`, `.unk06`, `.unk07`, `.unk08`, `.unk0A`, `.unk0E` |
| `Pcl.unk11C` | `.unkE8.unk34` |
| `union { u32 w; u8 b; } unkE4` in `Obj` (code_801425D0.c) | `u8 unkE4` |
| `Obj unk08` in `Wrap` (code_801425D0.c), reached as `w->unk08.act` | `Actor unk08`: nothing shows the node to be a 0x120 record |
| what func_801B66D4 returns, held in an `Obj *` (code_801A8E30.c: a list node whose body starts 8 bytes in) and reached as `p->body.sub[0].unk25`, `.unk14`, `.unk16`, `.unk28`, `.unk2A`, `.unk2E`, `.unk30`, `p->body.unk01C`, `.unk020`, `.unk0DE`, `.radius` | a `Pcl *`: `p->unkE8.unk24.unk05`, `.unkE8.unk18`, `.unkE8.unk1A`, `.unkE8.unk24.unk08`, `.unk0A`, `.unk0E`, `.unkE8.unk34`, `p->act.unk24`, `.act.unk28`, `p->unkE6`, `.act.unk34.y` |
| the same held in a `u8 *` and indexed `o[0x105]` ... `o[0x107]` (code_801A8E30.c) | `o->unkE8.unk1D` ... `.unk1F` |
| a local `Sub2` (code_801A8E30.c); `.unk2C`, `.unk2E` | `Spr`; `.unk24.unk08`, `.unk24.unk0A` |
| `Actor *` for func_801B66D4's result (code_80179810.c) | `Pcl *`, members through `.act` |
| `Garib.unk18[8]`, `.unk20`, `.unk24`, `.unk35` ... `.unk37`, `.unk39`, `.unk3A`, `.unk3B` (code_80182090.c, code_80191120.c: the sprite at +0x18, flattened) | `Spr unk18`: `&g->unk18`, `.unk18.unk08`, `.unk18.unk0C`, `.unk18.unk1D` ... `.unk1F`, `.unk18.unk21`, `.unk18.unk22`, `.unk18.unk23` |
| a local `PrimObj` (code_80191120.c: `Prim.unk04`, handed to func_8014B7F0) | `Spr` |
| `extern u8 D_801F0320[]` (code_8012C5E0.c: the second argument of func_8014B7F0) | `extern WidgetDesc D_801F0320` |

Published on `main` and changed with it:

| was | now |
|---|---|
| `void func_801AE2E8(s16 arg0, Vec3f *arg1, u8 *arg2)` | `Vec3f *arg2`: it is the velocity it hands to func_801B66D4, which copies it whole to +0x58 |

## Bullet, BulletList

`Bullet` (0x184, allocated under that name: two links, an actor at +8, two
sprites at +0xEC) and the list of them at 0x8029F210 are in `structs.h`.

| private spelling | shared spelling |
|---|---|
| a local `Chunk` and `ChunkSub` (code_8012C5E0.c); `.sub[n].unk2C`, `.unk2E`, `s16` | `Bullet`, `Spr`; `.sub[n].unk24.unk08`, `.unk24.unk0A`, `u16` (stores only, same code) |
| a local `Chunk` (code_80179810.c); `.unk3C`, `.unk60`, `.unk118`, `.unk11A`, `.unk150`, `.unk152` (the last four `s16`) | `Bullet`; `.act.unk34`, `.act.unk58`, `.sub[0].unk24.unk08`, `.sub[0].unk24.unk0A`, `.sub[1].unk24.unk08`, `.sub[1].unk24.unk0A` (`u16`; stores only) |
| a local `NodeM` (code_80191120.c); `.unk2C`, `.unk3C`, `.unkA4` | `Bullet`; `.act.unk24`, `.act.unk34`, `.act.unk9C` |
| a local `NodeM` and `Sub2` (code_801B7B40.c); `.unk3C`, `.unk60`, `.sub[n].unk2C`, `.unk2E`; `u8 unk162`, `unk163` | `Bullet`, `Spr`; `.act.unk34`, `.act.unk58`, `.sub[n].unk24.unk08`, `.unk24.unk0A`; `s8` (the ROM reads them with `lb`; this file only stores) |
| a local `NodeM` and `ListM` (code_8011C7F0.c); `.unk2C`, `.unk3C`, `.unk60`, `.unkA4`, `.unk109` ... `.unk10B`, `.unk118`, `.unk11A`, `.unk150`, `.unk152` (`s16`) | `Bullet`, `BulletList`; `.act.unk24`, `.act.unk34`, `.act.unk58`, `.act.unk9C`, `.sub[0].unk1D` ... `.unk1F`, `.sub[0].unk24.unk08`, `.unk0A`, `.sub[1].unk24.unk08`, `.unk0A` (`u16`; stores only) |
| a local `Effect` and `ListM` (code_8019A990.c); `.unk00`, `.actor`, `.unk104`, `.unk106`, `.unk118`, `.unk11A`, `.unk11E`, `.unk120`, `.unk13C`, `.unk13E`, `.unk150`, `.unk152`; `u8 unk162`, `unk163` | `Bullet`, `BulletList`; `.prev`, `.act`, `.sub[0].unk18`, `.unk1A`, `.sub[0].unk24.unk08`, `.unk0A`, `.unk0E`, `.sub[0].unk34`, `.sub[1].unk18`, `.unk1A`, `.sub[1].unk24.unk08`, `.unk0A`; `s8` (stores only here) |
| a local `ListM` with `u8 sentinel[0x184]` (code_8011AB30.c) | `BulletList` |
| a local `Unk8029020C` (code_80165340.c); `.unk000` (`s32`), `.unk02C`, `.unk03C`, `.unk060`, `.unk0E0`, `.unk0EC`, `s32 unk164` | `Bullet`; `.prev`, `.act.unk24`, `.act.unk34`, `.act.unk58`, `.act.unkD8`, `.sub[0]`, `Actor *unk164` (tested and cleared only) |
| a local `Obj` (two links and a `Body`), `Body` (0x17C) and `ListM` (code_801A8E30.c) | `Bullet`, its `Actor`, `BulletList` |
| `Body *b` in the slot-0 handlers (code_801A8E30.c); `b->pos`, `b->unk040`, `*(s32 *) b->unk02C` | `Actor *b`; `b->unk34`, `b->unk40`, `(Unk300 *) b->unk2C` |
| `o->body.pos`, `.vel`, `.flags`, `.radius`, `.unk024`, `.unk068`, `.unk0D8` (`struct Owner *`), `.unk0D4` (`s8 *`) | `o->act.unk34`, `.unk58`, `.unk28`, `.unk30`, `.unk24`, `.unk64.y`, `.unkD8` (`struct ActCol *`, completed in the file), `.unkD4` (`ActStats *`, its `unk00`) |
| `o->body.kind`, `.sub`, `.unk154`, `.unk15C` (`void *`), `.unk160` (`u8[4]`, passed to func_80178704), `.unk164` (`s32`) | `o->kind`, `.sub`, `.unk15C`, `.unk164` (`Actor *`), `&o->sfx`, `.sfx.unk04` |
| `func_801AE0CC(Obj *o, s16)` reading `o->body.ctl->unk02` through a local `Ctl` (code_801A8E30.c) | `func_801AE0CC(Unk300 *o, s16)`, `o->actor.unkD4->unk02`: its one caller passes an enemy, and +0xD4 of an actor is its `ActStats` |
| a local `Part` (code_8011AB30.c: what func_801A9054 returns); `.unk038`, `.unk03C`, `.unk060`, `.unk0C0`, `.unk0D0` (`Skel *`), `.unk0E0` (`Mat *`, its `unk70`) | `Bullet`; `.act.unk30`, `.act.unk34`, `.act.unk58`, `.act.unkAC.w`, `.act.unkC8` (`struct ActSkel *`), `.act.unkD8` (`struct ActCol *`, its `unk058[0].unk18`: the first sphere) |
| a local `Part` (code_80197360.c); `.unk60` | `Bullet`; `.act.unk58` |
| a local `Wrap` (a link, a word, an `Actor`) and `ListW` (code_801425D0.c); `lw->next`, `w->unk00`, `w->unk08`, `(Wrap *)&D_8029F210` | `Bullet`, `BulletList`; `lw->sentinel.prev`, `w->prev`, `w->act`, `&D_8029F210.sentinel` |

## The .bss blockers of code_801B7B40.c (feat/shared-types)

`ObjB`, `Tip`, `ListP` and `TipLine` are defined in `structs.h`; `Sprite`
and `Bitmap` come from `PR/sp.h` through it.

| private spelling | shared spelling |
|---|---|
| a local `Sprite`, `typedef struct Tile Tile;` (seven files) | delete both; `Tile` is `Bitmap`, `.unk28.unk34` is `.unk28.bitmap` |
| `TextCtx` (code_80145680.c) | `Sprite`; `unk04`, `unk06`, `unk10`, `unk20`, `unk28`, `unk34`, `unk3C` are `width`, `height`, `expx`, `LUT`, `nbitmaps`, `bitmap`, `rsp_dl_next` |
| a local `ObjB` (ten files) | delete it; the members are the same |
| `ObjB.unk3C` (code_80147000.c) | `.unk28.attr` |
| a local `Tip` (code_801B7B40.c, code_80182090.c, code_801A6820.c); `Decal` (code_80182090.c) | `Tip`. `.next` at +0 (Decal) is `.prev` |
| `Tip.unk80`, `.unk84`, `.unk90`, `.unk92`, `.unk98` (code_801B7B40.c) | `.unk78.unk08`, `.unk78.unk0C`, `.unk78.unk18`, `.unk78.unk1A`, `.unk78.unk20` |
| `Tip.unk24` as `Vec3f *` or `Vec3f` | `struct ObjPlane *`; passed as the normal, `&t->unk24->n` |
| `extern Tip D_802AA918;`, `Decal`, `Link` (code_801A6820.c, code_80182090.c, code_8011C7F0.c) | `ListP D_802AA918`; `.prev`/`.next` -> `.sentinel.prev`, `&D_802AA918` -> `&D_802AA918.sentinel` |
| `Cue` for a line of hint text (code_801B7B40.c, code_801EAB30.c) | `TipLine`. code_801779C0.c's `Cue` (a music cue) keeps its name |
| a local `Vtx` `{ x, y, z, flag, u, v, r, g, b, a }` (code_8014F400.c, code_80150110.c, code_80188F90.c) | the SDK's `Vtx` (`PR/gbi.h`, through structs.h): `.v.ob[0..2]`, `.v.flag`, `.v.tc[0..1]`, `.v.cn[0..3]` |
| a local `Vtx_t` / `union Vtx` (code_801B7B40.c); `typedef PtclVtx Vtx;` (code_801A6820.c) | delete it; `PR/gbi.h` defines both. `vtx[i].cn[3]` -> `vtx[i].v.cn[3]` |
| `PtclVtx` (structs.h, `Ptcl.unk48[4]`) | `Vtx_t`, the same struct |
| `Seg` (code_801B7B40.c, a trail's cross-section) | `BlurSeg` |
| a local `NodeQ` (code_801B7B40.c; code_80165340.c, links only), `ListQ` (code_801B7B40.c) | delete them; structs.h's are the same |
| `extern Link D_802AA9E0;` (code_8011C7F0.c) | `ListQ D_802AA9E0`, walked with `NodeQ *` through `.sentinel.prev` |
| `extern Link D_8029F170;` (code_8011C7F0.c), `extern PtclList D_8029F170;` (two files) | `PtclList D_8029F170` in `variables.h`; code_8011C7F0.c walks it with `Ptcl *` through `.sentinel.prev` |
| `s32` / `Skel *` / `UnkC8 *` for the model pointers `D_802996E4`, `D_8029F0F0`, `D_8029F43C`, `D_8029F460`, `D_8029F5CC`, `D_8029F970`, `D_8029FA60` | `struct ActSkel *` in `variables.h` (func_80151FD0 loads each; they are stored into `Actor.unkC8`) |
| `func_801B362C(Actor *, s32, s32, f32)` (five declarations) | `functions.h`: `(Actor *a, struct ActSkel *model, s32 n, f32 speed)` |
| `State.cur` (structs.h) | `u32`; `(s32)arg1->cur` at eleven sites in four screens | `s32`; `(u32)state->cur` at func_801100B8's two bound tests (EXCEPTIONS.md) |
| `D_801EC878` | `s16` (code_801425D0.c), `u16` (code_80139D70.c) | `s16` in `variables.h` |
| `struct AnimSeg` (structs.h, tag only; completed by five files) | `AnimSeg`, complete; code_80165340.c's `Seg` is `AnimSeg`. A file that completes the tag itself no longer compiles |
| `Fall` (code_80179810.c), `Crumb` (code_80182090.c), `Wave` (code_8011C7F0.c), a bare `struct PlatCrumb` (code_80155B90.c) | `PlatCrumb` (structs.h); `.slot` -> `.sfx`; `.unk1C`, `.unk24`, `.unk28`, `.unk2A` -> `.sfx.unk04`, `.sfx.unk0C`, `.sfx.unk10`, `.sfx.unk12` |
| `Stop` +0x0E..+0x13 (structs.h): `u8 pad0E[4]; s16 unk12;` | `u8 pad0E[2]; s32 unk10;` (the loader stores a word there); code_80179810.c's `->unk12` -> `->unk10`, the same `lh 0x12` |
| `PathPoint` (code_80182090.c); `.x`, `.y`, `.z` | `Stop`; `.pos.x`, `.pos.y`, `.pos.z` |
| `Path` (four files), `Anim` (code_8011AB30.c), `ObjPath` (code_80165340.c), a bare `struct PlatPath` (two files) | `PlatPath` (structs.h); `.unk55` -> `.numPoints`; `.points` -> `.stops`; code_8011AB30.c's `.unk00`, `.unk04` -> `.stops[0]`, `.stops[1]` |
| `Spin` (code_80179810.c, code_8012C5E0.c), `Orbit98` (code_80182090.c, code_8011C7F0.c), `View` (code_8011AB30.c), `PlatView` (code_8015C350.c), `ObjSpin` (code_80165340.c), a local `PlatSpin` (three files), a bare `struct PlatSpin` (two files) | `PlatSpin` (structs.h); `Axes4` moved there from code_80182090.c |
| `PlatSpin` +0x38/+0x44/+0x50/+0x5C as `f32[3]` (code_8015C350.c, code_80182090.c, code_8018E660.c) or scalars (code_8011AB30.c's `unk38`, `unk3C`, `unk44`, `unk48`; `unk3C` in three files; code_8012C5E0.c's `unk54`) | `Vec3f`: `[0]`..`[2]` -> `.x`..`.z`, `[i]` -> `(&v.x)[i]`; `unk3C` -> `unk38.y`, `unk48` -> `unk44.y`, `unk54` -> `unk50.y` |
| `PlatSpin.unk04[i]` (`s8[3]`, four files) | `.unk04.b[i]` |
| `PlatSpin.slot` (code_80179810.c); `.unk78`, `.unk80`, `.unk84`, `.unk86` (code_80182090.c) | `.sfx`; `.sfx.unk04`, `.sfx.unk0C`, `.sfx.unk10`, `.sfx.unk12` |
| `PlatSpin.unk92` (`s16`, code_80179810.c) | `.unk90` (`s32`; the same `lh 0x92`) |
| `Burst` (code_80179810.c), `Unk24` (code_80182090.c) | `PlatDest`; code_80179810.c's `.unk0A` -> `.unk08` (`s32`, the same `lh 0xA`) |
| `Orbit` (code_80179810.c, code_80182090.c, code_8011C7F0.c), a bare `struct PlatOrbit` (code_8018E660.c) | `PlatOrbit`; `.slot` -> `.sfx`; `.unk46` -> `.unk44`; the loader's `.unk18[i]` -> `(&.unk18.x)[i]`, `.unk2C`, `.unk34`, `.unk38`, `.unk3A` -> `.sfx.unk04`, `.sfx.unk0C`, `.sfx.unk10`, `.sfx.unk12` |
| `Drv` (code_80179810.c), `Unk30` (code_80182090.c), `PlatAnim` (code_8015C350.c), `ObjDef` (code_80180A80.c) | `PlatStr`; `.unk04` -> `.a.y`; the loader's `.unk0C` (bytes) -> `.b`, `.unk18` -> `.count`, `.unk1A` -> `.cc` |
| `Gear` (code_80179810.c), `Rec40` (code_80182090.c), `ObjGear` (code_80165340.c) | `PlatMvSpn`; the loader's `.unk00[0]`, `.unk28[0]`, `.unk34[0]` -> `.unk00.x` ...; `s16 unk0C[4]` -> `[2]` |
| `Node` (code_8011AB30.c), `Push` (code_80182090.c), a bare `struct PlatPush` (code_80155B90.c) | `PlatPush`; the loader's `.unk00`, `.unk01`, `.unk02` -> `.unk00[0..2]` |
| `Conf { f32 unk00[3]; f32 unk0C[3]; }` (code_80179810.c, code_80182090.c), `struct PlatConf { f32 unk00[6]; }` (code_8018E660.c) | `PlatConf { f32 unk00[6]; }`; `.unk0C[i]` -> `.unk00[3 + i]` |
| `Env D_802AAFE0` (code_8014A5C0.c: `.unk06`, `.unk09`); `extern s16 D_802AAFDC` (code_8011C7F0.c) | `D_802AAFD8.unk0E`, `.unk11`; `D_802AAFD8.unk04` (Weather). Their two offset names in hardcoded_syms.txt are gone |
| `ObjCat` (code_80165340.c), `Cat` (code_80182090.c), a bare `struct PlatCat` (code_8015C350.c, code_8018E660.c) | `PlatCat`; the members are the same |
| `NodeB`, `ListB` (code_8018B310.c: the 0x100-byte nodes at 0x80299290) | `Collect`, `CollectList` (the allocation name); `ListB` is code_8014A5C0.c's sprite list |
| a local `ListB` (code_8010E0D0.c, code_8011C7F0.c, code_8014A5C0.c); `D_8028D9C0.head` | `ListB` (structs.h); `D_8028D9C0.sentinel` |
| `ListC` (code_8018B310.c: the group list at 0x802993A0) | `NodeCList`; `ListC` is code_8014A5C0.c's list of ObjC |
| a local `ObjC`, `ListC` (six files); `D_8028F350.head` | `ObjC`, `ListC` (structs.h); `D_8028F350.sentinel`; `ObjC.unk48` is `Src *` (`Asset *` in code_8011C7F0.c, code_8018E660.c); the loader's `s16 unk5C`, `unk5E` are `u8 unk5C`..`unk5F` |
| `Entry` (code_8014F400.c, code_80150110.c: `{ s32; Thing *; }`, a Bank's element) | `BankEntry`; `Entry` was also four files' queued text line, shared as `TextEntry` |
| `Entry` (code_8011C7F0.c, code_80145680.c, code_8014A5C0.c, code_801BB710.c) | `TextEntry` (structs.h), the same members |
| a local `Meter` (four files) | `Meter` (structs.h); `.unk14` is `TextEntry *` |
| `Slot` (code_8014A5C0.c, code_8011C7F0.c, code_801B7B40.c: the debris sprite) | `SprSlot` (structs.h) |
| `Slot` (code_801425D0.c: D_801F0330[]) | `Kind`, code_801A8E30.c's name for the same table's record |
| `Joint` (structs.h; D_801E76B0, D_801F95C8, D_801F95F0; a model node's unk3C in code_80182090.c) | `Hit`; `.unk22` -> `.flags`. `Hit.pad0C` -> `Vec3f unk0C` |
| `Part` (code_801425D0.c) | `struct Hit *` at Mdl.unk3C (`.cur` -> `.unk00`); `Spr *` at Sub.unk04 |
| `Sub` (code_801425D0.c), `Elem` (code_80155B90.c, code_8015C350.c), `S2` (structs.h), `Prim` as a model node's entry (code_80191120.c) | `MdlSpr` (structs.h). code_80191120.c: `Prim *unk2C[1]` -> `MdlSpr *unk2C`, `pp = n->unk2C` -> `pp = &n->unk2C`, `n->unk2C[0]->unk04` -> `n->unk2C->unk04`, `unk2C[0][j]` -> `unk2C[j]` |
| `Prim.unk04` (`Spr *`, structs.h) | gone: `Prim` is `u8 pad00[0x18]`, func_801C6270's record |
| `Tri { s16 unk00, unk02, unk04; }` (code_8014F400.c, code_80150110.c), `Tri { s16 v[3]; }` (three files) | `Tri { s16 v[3]; }` (structs.h); `EMIT(n, unk00)` -> `EMIT(n, v[0])` ... |
| `Mesh` as a node's mesh (code_801425D0.c, code_8015C350.c, code_801B4010.c), `MeshC` (code_8012C5E0.c, code_80155B90.c, code_80179810.c), `GfxC` (structs.h), `MeshInfo` (code_80182090.c), `Model`, `Model_80153588` (code_8014F400.c, code_80150110.c) | `MdlMesh` (structs.h); `.unk00`/`.numPolys` -> `.count`, `.unk04` -> `.verts`, `.unk08` -> `.tris`, `.wave`/`.base` -> `.unk10`/`.unk14`; `GfxB.unk14` is `struct MdlMesh *` |
| `Wave { u16 a, b; }` (code_801425D0.c) | `Uv`; `.a`, `.b` -> `.u`, `.v` |
| `Key` (code_801425D0.c), `MdlKey` (code_80165340.c) | `MdlKey` (structs.h) |
| `Mdl` (code_801425D0.c, code_80165340.c, code_801B4010.c), `Mesh` (code_80182090.c), `MeshB` (code_8012C5E0.c, code_80155B90.c, code_80179810.c), `GfxB` (structs.h), `SceneObj` (code_80155B90.c, code_8015C350.c), `PathNode` (code_80180A80.c), `MeshNode` (code_80191120.c) | `MdlNode` (structs.h). `.unk32`/`.flags` (u16) -> `.flags.h.h32`; `.unk0E/10/12` -> `.nScale/.nPos/.nRot`; `.unk1C/20/24` -> `.scale/.pos/.rot`; `.unk04` -> `.name`; `.unk28`/`.count` -> `.nSub`; `.unk2C` -> `.sub` |
| `struct ActSkel` (tag only; completed by 17 files as GfxA, Skel, MeshA, Holder, UnkC8, ActSkel and bare) | `ActSkel` (structs.h), complete. A file that completes the tag itself no longer compiles |
| `Unk58` (structs.h; code_80155B90.c, code_8015C350.c) | `Hit`; `.unk22` -> `.flags` |
| `struct ActCol` (tag only; completed by 25 files as Col, Ctl, CamTarget, UnkD8, Spawn, ActCol and bare) | `ActCol` (structs.h), complete. Flattened members: `.unk070`/`.unk70` -> `.unk058[0].unk18`, `.unk074`/`.unk74` -> `.unk058[0].unk1C`, `.unk7A` -> `.unk058[0].flags`, `.unk7C` -> `.unk058[1].unk00`, `.unk94` -> `.unk058[1].unk18`, `.unk9E` -> `.unk058[1].flags`; scalars at array offsets -> `[0]`; `.unk17C/180/184` -> `.unk178[1..3]`; `.count` -> `.unk18B`; `.unk00`/`.unk58`/`.unk44` -> `.unk000`/`.unk058`/`.unk044` |
| `Node`, `List` (code_8018A9D0.c, code_8018E660.c), `Wind` (code_80182090.c), `NodeF` (code_8011C7F0.c) | `Wind`, `WindList` (structs.h); the loader's `.unk18`, `.unk30` -> `.dir`, `.id`; code_8011C7F0.c's `D_80299210.next` -> `.sentinel.prev` |
| `Node` (code_80188F90.c, code_8010E0D0.c, code_8011C7F0.c's 0x58-byte one), `Light` (code_80165340.c, code_80182090.c), `NodeU` (code_801B4010.c, code_8011C7F0.c) | `LightNode` (structs.h); code_8011C7F0.c's `NodeU.unk20`..`unk34` -> `.cur.x`..`.tgt.z` |
| `Node { next; prev; }` (code_80145680.c, the text queue's links) | `TextEntry` |
| `Node` (code_8014F400.c: a picture bank record, key at +0x00, size at +0x14; an unused copy in code_80150110.c) | `Src`; `Src.pad00`/`pad14` -> `s32 unk00` (key), `s32 unk14` (size) |
| `Node { next; void *unk04; }` (code_8017F25C.c) | `OSScClient { next; OSMesgQueue *msgQ; }`, the SDK scheduler's client (func_8017F9A4 is osScAddClient, func_8017FA1C osScRemoveClient) |
| `Node`, `NodeSub` (code_801425D0.c: the loader's view of a model node before relocation) | `RelocNode`, `RelocNodeSub` (local; not merged with MdlNode, as code_8014F400.c's `Obj` is not) |
| `Garib`, `Node2`, `NodeCSub`, `INode`, `GrpNode`, `CNode`, `SubG` (ten views) | `Garib` (structs.h); `.unk24` -> `.unk18.unk0C`; a byte array at +0x54 -> `struct ObjPlane *unk54`, its use `&n->unk54` |
| `GaribGp`, `Group` (code_80182090.c, code_801A6820.c, code_801A8E30.c), `ONode`, `NodeC`, `NodeG` (code_8011C7F0.c), `CGroup`, `GaribGroup` | `GaribGp` (structs.h); a byte array at +0x08 -> `Garib *unk08`, passed as `&g->unk08` |
| `NodeCList`, `GaribList`, and a bare group for `D_802993A0` (six files) | `GaribList`; `D_802993A0.next` -> `.sentinel.next`, `&D_802993A0` -> `&D_802993A0.sentinel` |
| `Pickup`, `PickupList` (code_8018E660.c), `Shadow` (code_80182090.c), `extern Link D_80299290` (code_8011C7F0.c) | `Collect`, `CollectList` (structs.h); `Shadow.next` -> `.prev`, `.unk48` -> `.act.unk34`, `.unkE0` -> `.act.unkCC` |
| `ColNode` (code_80179810.c), `LinkJ` (code_8011C7F0.c) for 0x80299250 | `NodeJ`, `ListJ` (structs.h, already shared); `D_80299250.prev` -> `.sentinel.prev` |
| `NodeE`, `ListE` (code_8018E380.c), `Unk82` (code_80182090.c), `extern Link D_8029948C` (code_8011C7F0.c) | `Spike`, `SpikeList` (structs.h); `D_8029948C` -> `D_80299488.sentinel`; `Unk82.unk00` -> `.prev` |
| code_8018E660.c: `NodeF`, `ListF`, `ListG`, `NodeG`, `NodeH`, `ListH`, `Cond` | `DLink`, `CondList`, `ActionList`, `Action`, `Puzzle`, `PuzzleList`, `Condition` (structs.h) |
| code_80182090.c: `Cond`, `CamAction` (f32[3], s32), `Action` (flat s16 at +0x14..+0x1E), `Puzzle` (`unk1C`, `unk1E`) | `Condition`; `CamAction` (Vec3f, f32; `memcpy(x->unk00, ...)` -> `memcpy(&x->unk00, ...)`); `Action` (`.unk14.w[0..5]`); `Puzzle` (`.unk08.unk14`, `.unk08.unk16`) |
| code_8011C7F0.c: `SubA`, `SubB`, `NodeH` | `Action`, `Condition`, `Puzzle`; walked through casts from the lists' DLink sentinels |
| local `Light_t`/`Light`/`Ambient_t`/`Ambient` (code_80188F90.c, s32 fillers), `struct Ambient` (code_801B4010.c), a forward `Ambient` (code_8010E0D0.c) | the SDK's in `PR/gbi.h` (long long fillers); code_801B4010.c's `.col[i]` -> `.l.col[i]` |
| `Grid *D_8029F440[]` (code_801AE510.c: `.cells`, `.unk20` as `u8 *`/`u16 *`), `Pal` (code_8018B310.c) | `Src *D_8029F440[]` (variables.h); `.cells[k]` -> `((u8 *)x->unk1C)[k]`, `.unk20[i]` -> `((u16 *)x->unk20)[i]`; `(s32)x->cells` -> `x->unk1C`; `Pal` -> `Src` |
| `Lights`, `Group` (four files), `extern Ambient D_802991A0` (three), code_80188F90.c's `List`, `Tint`, `Colour`; `D_802991A8`, `D_802988C8` | `Lights` (structs.h), `LightList`, the SDK's `Light`; `D_802991A8` -> `D_802991A0.list`, `.head`/`.tail` -> `.list.sentinel.next/.prev`; `D_802991A0.col` -> `.a.l.col`; `Tint.cur/.base/.tgt` -> `Light.l.col/.colc/.dir` (+ pads) |
| `Link` (code_8011C7F0.c) | gone: every list its teardown walks has its node type now |
| `Obj_801528E0`, `Obj_80153588` (code_8014F400.c, code_80150110.c: `{ pad[0x14]; MdlMesh *unk14; }`) | `MdlNode` |
| `Thing` (code_8014F400.c, code_80150110.c: `{ s32 unk0, unk4, unk8; void *unkC; }`) | `ActSkel` (what func_80151FD0 hands out; every other caller passes `ActSkel **`); `->unkC` -> `->unk0C` |
| `Bank`/`BankEntry` (code_8014F400.c, code_80150110.c, at 0x8028F828), `Unk8028F82C`/`Unk80150EA4Elem` (structs.h, at 0x8028F82C) | `ObjBank`/`ObjBankEntry` (structs.h), `D_8028F828[5]`; `D_8028F82C[i].unk00/04/08` -> `D_8028F828[i].unk04/08/0C`; the entry's object is `ActSkel *` |
| `Unk80154300` (code_8014F400.c, code_80150110.c), its forward declaration (code_80188F90.c), `Thing` (code_80139D70.c), `Asset` (code_8011C7F0.c; an unused one in code_8018E660.c) | `Src`; `func_80181A40(x->unk1C, ...)` -> `func_80181A40((u8 *)x->unk1C, ...)` (3 sites); `Src.unk10`/`unk12` s16 -> u16 |
| `Kind` (code_801425D0.c's view, code_801A8E30.c's full record), `KindSpr` | `Kind`, `KindSpr` (structs.h); code_801425D0.c's `.unk14` -> `.count` |
| `Blk` (code_801A8E30.c, code_801AE510.c) | `Blk` (structs.h): `Vec3f unk00C`, `ActShad *unk0A4`, `struct Mode *unk0AC`; `(u8 *)&blk->unk00C` -> `&blk->unk00C`, `D_80290300.unk00C` -> `&D_80290300.unk00C` |
| `Owner`/`ListD`/`NodeD` (code_8018B310.c); `GaribGp.unk08/unk0C/unkB8` (structs.h, 27 sites in 9 files) | `GaribGp`/`GaribRing`/`Garib`; `GaribGp.list` (a `GaribRing`: `Garib sentinel; s32 count`); `g->unk0C` -> `g->list.sentinel.next`, `(Garib *)&g->unk08` -> `&g->list.sentinel`, `g->unkB8` -> `g->list.count`, `&g->unk08` -> `&g->list` |
| `Owner` (code_8017F25C.c: `{ pad[0x668]; OSScClient *list; }`) | see the Sched entry |
| `Owner` (code_8017F25C.c) | `Sched` (the same file's scheduler): `Sched.clientList` at +0x668, `arg0->list` -> `arg0->clientList` |
| `Mtx` (PR/gu.h, code_801A6820.c: `union { s32 m[4][4]; s16 i[16]; }`; code_801425D0.c: `struct { s32 m[4][4]; }`), PR/gu.h's `Light_t`/`Light`/`LookAt`/`Hilite_t`/`Hilite` | the SDK's in PR/gbi.h (`Mtx_t`, long long alignment); PR/gu.h includes PR/gbi.h |
| `AMConfig` (code_801BF800.c, code_801C2C10.c, identical) | `AMConfig` in include/audiomgr.h (the SDK sample's header name; these IDO objects do not include structs.h) |
| `Obj`, `UnkD8` (code_80155B90.c: func_80155B90's and func_8015C1D4's actor and its collision block) | `Actor`, `ActCol`; `unkD8->unk58[i]` -> `unkD8->unk058[i]`, `func_801499A0(.., &..unk58[i], obj->unk9C)` -> `(.., &..unk058[i].unk00, &obj->unk9C)` as line 300 spells it; `func_8015C1D4((Obj *)a)` -> `func_8015C1D4(a)` |
| `Obj` (code_8017F25C.c: `{ pad[0x11C]; OSMesgQueue unk11C; }`) | `Sched` (func_8017FF5C's caller passes the Sched; it hands it to the client functions) |

## 2026-12-10: names (feat/names-core)

Renames of shared declarations from here on are made by tools/rename.py from
the tables in notes/names/*.tsv, which carry each name's evidence; this log
does not repeat them row by row. notes/reconcile/objcheck.py reads a renamed
symbol back under the name the table renamed it from, so the baseline did not
change. Applied: notes/names/core.tsv (181 functions and globals of the core:
boot/threads/game loop, scheduler, profiler, Jalloc and the ROM loader, LZSS,
CRC-32, EEPROM save, maths, text printer) and notes/names/core_modes.tsv (the
game-mode handlers, stopDrawing/startDrawing, `Unk801E7530` -> `GameState`,
`D_801E7530` -> `gGameState`, `GameState.unk00/unk01` -> `.mode/.level`).

## 2026-12-10: names (feat/names-flow)

notes/names/flow.tsv (the flow subsystem: code_8011C7F0, code_8012C5E0,
code_8012ACC0, code_801BB710, code_80180A80), applied by tools/rename.py in
batches; the table carries the evidence. It renames declarations in
include/functions.h, include/variables.h and include/structs.h.

## 2026-12-10: names (feat/names-frontend)

notes/names/frontend.tsv: the front end's state machine, fades, foreground
objects and screens (code_8010E0D0, code_80110520, code_80112830,
code_80114740, code_80117020, code_80118B70); the globals renamed include
the ones include/variables.h declares (`D_801E58BC` -> `gMenuStates`,
`D_801E58B4` -> `gMenuState`, `D_801E65C0/C4` -> `gSfxVolume`/`gMusicVolume`,
`D_80269F40` -> `gFgObjs`, ...). The table has the evidence.
Batch 2: the types `ObjB` -> `ScreenSpr`, `SprSlot` -> `ScreenDebris`,
`Unk801EAF00` -> `CreditLine`; code_8014A5C0's screen sprites, world
sprites, backdrop lists, screen fade, HUD and debris; the text printer's
state (`D_801ED34C` -> `gTextSprite`, `D_802846F4` -> `gTextFont`, ...).

## 2026-12-10: names (feat/names-player)

Applied by tools/rename.py from notes/names/player.tsv (evidence per row
there): the controller layer and the player. Shared declarations renamed:
`Pad190` -> `Pad` (with `stickMag`, `stickAngle`, `down`, `downPrev`,
`pressed`, `ignore`, `stateFrames`, `sincePressed` ...), `Unk5AC` -> `Player`
(with `stateLock`, `stateFrames`, `lastState`, `inputLock`, `deathTimer`,
`ridden` ...), `D_801FAA90` -> `gPads`, `D_801FB280` -> `gContPads`,
`D_8028FBD8` -> `gPlayer`, `D_802902D8` -> `gPlayerActor`, `D_80290188` ->
`gPlayerStats`, `D_801EC740` -> `gControlMode`, and the player's functions
in include/functions.h (`playerSetState`, `playerDamage`, `playerLockInput`
...). include/structs.h gains byte-neutral defines: `PAD_*` (button indices),
`PLAYER_STATE_*` (24 of the 45 states), `PSTAT_*` (gPlayerStats indices);
only the player's two files spell them so far.

## 2026-12-10: names (feat/names-enemies)

Applied: notes/names/enemies.tsv (the enemy roster, the program interpreter,
the per-type routines named after their models, bullets and their per-kind
routines; `Unk300` -> `Nme`, `Kind` -> `BulletKind`, `D_802996E8` ->
`gNmes`, `D_801F0198` -> `gNmeCount`, `D_801EFDE4` -> `gNmeTypes`,
`D_8029F210` -> `gBullets`, `D_801F0330` -> `gBulletKinds`, `D_802004E0` ->
`gModeFrames`; members of Nme, NmeAi, NmeType, Instr, Bullet, BulletKind).
Two places notes/reconcile/retype.py missed and were renamed by hand:
`BulletKind`'s function-pointer members in the definition (`(*unkB8)`,
`(*unkBC)`) and the initializer `u8 step = o->ai.unk170;` in
nmeExecInstruction. A re-run with --merge after a conflict there needs the
same two touches.

## 2026-12-10: names (feat/names-physics)

notes/names/physics.tsv, applied by tools/rename.py in four batches: the
actor layer, collision and the ball -- 67 functions, 32 globals, `Unk164` ->
`BallState`, 94 members (Actor, ActBeh, ActStats, SurfType, BallState,
ActSkel, and code_8015C350.c's Trig / code_801AE510.c's Rank). The shared
declarations in include/functions.h, include/variables.h, include/structs.h
and linker_scripts/hardcoded_syms.txt follow the table. Member accesses
retype.py could not place (declaration initialisers, macro arguments; 35
lines) were renamed by hand; notes/subsystems/physics.md, "Tool notes".

## 2026-12-10: names (feat/names-world)

notes/names/world.tsv: the world subsystem's functions and globals (level
script loader `land*`, platforms `plat*`, garibs/pickups/power-ups, wind,
spikes, puzzles, hints, vents, buzzers, shake, trails, weather), then its
types and members, each row with its evidence.

Phase 2, core + audio (notes/names/core.tsv from "Phase 2", notes/names/audio.tsv):
the graphics state and frame tasks of code_80139D70 (gfx*, gView*, gRender*,
gGfxTask*, the local `Task` -> `GfxTask` with the SDK's OSScTask member names),
the scheduler record's members (`Sched`/`GameCtx`, OSSched's roles) and its
globals; include/variables.h and include/functions.h follow the tables.

Refactor step 2, player (notes/names/player.tsv, "clean-player"): include/player.h
follows the table for gSavedContactCount, gSavedSpherePos, gSavedSphereOffset and
the Player members actionDelay, hopCount, bounceCount, ledgeDepth, wallFrames (used
by player.c alone); the rest of the rows are player.c's statics.
Phase 2 / refactor step 2, physics (notes/names/physics.tsv, batch 5): the
functions, globals and statics left in actor.c, collide.c and ball.c, and
Actor.unk4C -> carryPos; include/actor.h and include/ball.h follow the table.

Refactor step 2, frontend (notes/names/frontend.tsv from "refactor step 2"):
the variables the step made static take the `s` prefix (98 `static`
rows continuing their address-name rows: a chain, as player.tsv has); func_8010E0D0 -> menuItemNop, func_8010E558 ->
menuFadeWait, D_801F6C88 -> gMenuCallOnLeave, and records.c's and
slotsel.c's file-local address names; D_801EABA8 -> gMsgLevelNames,
D_801EADEC -> gMsgCredits (the two message tables only frontend files
read). include/menu.h, title.h and
records.h follow the table.
Refactor step 2, core (notes/names/core.tsv, "Refactor step 2"): the globals
made static take the s prefix (chained rows); gFramebuffer0/1, gDepthBuffer
(hardcoded_syms.txt); maths.h's gVec3Zero, gQuatIdentity, gUpAxisAngle;
main.h's gStatMtxBuilt; gfxDrawScene. Applied across every user by rename.py.
Follow-up round, world (notes/names/world.tsv, the "REQUESTED" rows): the
bonus-level updates carnivalBonusUpdate / prehistBonusUpdate /
fearBonusUpdate / spBtweenUpdate, ballCamModeEnter/Exit, gCarnivalShots/Hits
(include/levplat.h), gLastGaribTotal (include/collect.h; game.c's local
extern follows). tools/demotest/layout.py tracks gCollectList with an
explicit 0x108, the extent the references had while D_80299394 was skipped.
Follow-up round, world members (world.tsv, same block): Plat exitKind /
carry / pull / bounce / bounceAxes, PlatMvSpn vel / standId / velBias, the
PlatCat members, the rest of Weather's; include/platform.h and worldobj.h
follow the table.
Follow-up round, enemies (enemies.tsv, last block): func_801AE204 -> gloverEffectEnd, func_801AE2E8 -> pclSpawnShort; include/bullet.h follows.
Follow-up round, player (player.tsv, last block): func_80173F6C -> playerRelease, Player.unk502 -> releaseTimer; include/player.h follows. (Their six chain rows end in core.tsv's static rows; rename.py links chains through every table under notes/names/ since the tidy-up, so player.tsv checks clean alone.)

Follow-up round, frontend (notes/names/frontend.tsv, "follow-up round"):
D_801E58B8 -> gMenuKeepBanks, D_801F6CB0 -> gCreditsLine, and messages.c's
tables (gMsgPressStart .. gMsgGo, gBuildTag, gCreditsList, gTipsEnglish/
French/German). Applied across every user by rename.py (worldobj.c's
included); include/menu.h, records.h, messages.h, game.h, worldobj.h follow.
Follow-up round, physics/world (by hand, byte-identical): actor.c's `Trig`
(struct StatsTrig) and landload.h's Plat_Tele were one record; the one
definition is landload.h's struct PlatTele (typedef Tele) with actor.c's
member names and types (pos, flags, live, shrinkFrames, growFrames, plat;
the loader only stores them). ActStats.warp is `struct PlatTele *`.
actorTouchWarp takes `Plat *` and reads plat->tele (actor.c's `Surf` view
is gone); include/actor.h declares it. tools/refactor/types.tsv still lists
struct:StatsTrig (not a group-B file).
Follow-up round, physics (physics.tsv, last block): ActStats.unk09 -> waterState (a WaterState); include/actor.h follows, every user by rename.py; the Trig member rows are scoped PlatTele now.

Follow-up round, group A (notes/names/audio.tsv, render.tsv): D_801EF494 ->
gIntroCues, D_801EF894 -> gOutroCues (sound.c; no header declares them yet:
game.c's local u8[] view stands), D_801EC860 -> gFgObjCount (draw.c;
include/draw.h follows). Applied across every user by rename.py.
ActCol members (render.tsv, follow-up round, physics' proposals): points, sphereIdx,
contactFrames, isFloor, onGround, wasOnGround, contactFlags, sphereCount;
include/draw.h follows.

Tidy-up (feat/tidy, 2026-12-10): no rename. world.tsv's `Tele` rows (unk0E ->
on, unk14 -> target) and flow.tsv's `Unk801F21BC` rows are comments now: the
tree has physics.tsv's PlatTele names (live, plat) and cheat.h's Cheat
(name, code). `rename.py apply --merge notes/names/*.tsv` reports nothing and
changes nothing on the merged tree.

Magic numbers, group B (feat/magic-b, 2026-12-10): include/ball.h's
`ballPushSpeed` (0x801B1498) is now `ballBounceMoveSpeed`, and
`func_801B150C` is `ballPushSpeed`: the name was on the wrong function
(owner's ruling, notes/MAGIC.md). notes/names/physics.tsv's row for
func_801B1498 was edited in place, so a branch that still spells
`ballPushSpeed` for 0x801B1498 must be renamed by hand before
`rename.py apply --merge` (which would otherwise read it as the new
ballPushSpeed).

Naming round 3, group C (feat/names-c, 2026-12-12): include/game.h
and include/screen.h's shared declarations renamed by notes/names/flow.tsv and frontend.tsv ("round 3"
blocks): the HUD's ScreenSprs (gHudBossBars, gHudHealthFull/Empty,
gHudLivesSpr, gHudGaribSpr, gHudTubeSprs), gModeTicks, gCanLocateGaribs,
the sprite display-list buffers (gScreenSprDl0/1 and their limits),
ListB.unk78 -> dlNext, and Backdrop's members (parent, offsetX/Y, sprite,
spriteWrap, x, y, scaleX/Y, flipX/Y, visible, scroll, anchorX, r, g, b).
Re-run `rename.py apply --merge` on both tables after a merge.

Naming round 3, group A (feat/names-a, 2026-12-12): the rows under "round 3,
group A" in notes/names/core.tsv, render.tsv and audio.tsv. Shared
declarations renamed in include/ (main.h, draw.h, debug.h, input.h, game.h,
savegame.h's SaveSlot members, camera.h, ...); a branch that still spells an
old name: `rename.py apply --merge notes/names/*.tsv`. Offset lines retired
from hardcoded_syms.txt in the same branch (the users spell the member or
element now): D_801EAA48 and D_801EAA55 (gSaveSlots), D_801EEB80/84/98/9C
(gCamZoomScale / gCamZoomScaleBase, now declared in camera.h).
Not a table row: SaveSlot's first three u8 (unk00..unk02) and pad03 are
`u8 name[4]` (the initials, zero-terminated; slotsel.c prints it as a
string), so `.unk00`/`.unk01`/`.unk02` on a SaveSlot are `.name[0..2]`; a
branch that still spells them needs that by hand. Also retired:
D_8029999C, D_8028F914, D_80290374 (draw.c spells gNmes[].ai.effectTime[0],
gCamEye.pos, gPlayerActor.orient) and D_8028F7DC with its Unk8028F7DC view
(game.c and menu.c spell gTexBanks[i].data).
Also retired on feat/names-a: D_801EC879 (objbank.c stores gDrawAlpha
into the u8 colour; cc1 still loads the low byte, lbu 0x801EC879) and the
unreferenced D_801060DC line. The draw.c's `extern MtxF D_80284D74` is
`gMtxStack.cur`, and main.c's second graphics-task tables are the upper
halves of `gGfxTaskPtrs[2 * GFX_TASKS]` / `gGfxTaskRecords[2 * GFX_TASKS]`;
their interior labels stay in src/bss_unowned.s (symcheck keeps every
object-defined name).
sched.c: D_801F47B8 retired (osViModeTable[i].fldRegs[0] through a file-local ModeEntry laid out as OSViMode; ModeInfo's members take OSViFieldRegs' names).

Naming round 3, group B (feat/names-b, 2026-12-12): player.tsv, physics.tsv,
enemies.tsv and world.tsv, the blocks headed "round 3". Shared declarations
renamed in include/player.h, ball.h, bullet.h, landload.h, worldobj.h,
actor.h, draw.h and debug.h; every user by rename.py. The frog form's
tongue (player state 44) is named in player.c and bullet.c (gTongue,
gTonguePath, gTongueOutFrames, ...); D_801EFCFC/D_801EFCF8 are
gBallInactive/gBallTaken.
