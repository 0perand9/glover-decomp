# unify.py: one definition per struct

Result of `notes/reconcile/unify.py` on 2026-12-08 (branch `cleanup/structs`, from main a723757).
51 struct names now have ONE definition; 170 local definitions were replaced. Each name is one commit,
made only after every game object was rebuilt and `objcheck.py` found it linking to the same bytes as the
verified baseline; the branch was then verified byte-for-byte from a from-scratch split.

How a name is unified, and what the driver refuses, is in the script's docstring.

## Unified

| name | files that had their own copy | now defined in |
|---|---|---|
| `SaveSlot` | 12 | `include/structs.h` |
| `Gfx` | 10 | `include/PR/gbi.h` |
| `Fog` | 9 | `include/structs.h` |
| `ObjRest` | 7 | `include/structs.h` |
| `MenuItem` | 6 | `include/structs.h` |
| `State` | 6 | `include/structs.h` |
| `Quake` | 5 | `include/structs.h` |
| `SurfType` | 5 | `include/structs.h` |
| `GfxB` | 4 | `include/structs.h` |
| `LevelBest` | 4 | `include/structs.h` |
| `NodeJ` | 4 | `include/structs.h` |
| `Stop` | 4 | `include/structs.h` |
| `Unk80150EA4Elem` | 4 | `include/structs.h` |
| `Unk80150EA4Obj` | 4 | `include/structs.h` |
| `Unk8028F82C` | 4 | `include/structs.h` |
| `Level` | 3 | `include/structs.h` |
| `ListN` | 3 | `include/structs.h` |
| `ListO` | 3 | `include/structs.h` |
| `NmeType` | 3 | `include/structs.h` |
| `NodeN` | 3 | `include/structs.h` |
| `NodeO` | 3 | `include/structs.h` |
| `NodeP` | 3 | `include/structs.h` |
| `PlatFan` | 3 | `include/structs.h` |
| `Rgb` | 3 | `include/structs.h` |
| `Unk801F1B24` | 3 | `include/structs.h` |
| `Blur` | 2 | `include/structs.h` |
| `Difficulty` | 2 | `include/structs.h` |
| `DmaWord` | 2 | `include/structs.h` |
| `GfxC` | 2 | `include/structs.h` |
| `HiScore` | 2 | `include/structs.h` |
| `Joint` | 2 | `include/structs.h` |
| `ListJ` | 2 | `include/structs.h` |
| `ListR` | 2 | `include/structs.h` |
| `MtxStack` | 2 | `include/structs.h` |
| `Obj_8014FE88` | 2 | `include/structs.h` |
| `PairAC` | 2 | `include/structs.h` |
| `Prim` | 2 | `include/structs.h` |
| `RGBA` | 2 | `include/structs.h` |
| `S1` | 2 | `include/structs.h` |
| `S2` | 2 | `include/structs.h` |
| `S3` | 2 | `include/structs.h` |
| `Song` | 2 | `include/structs.h` |
| `Tele` | 2 | `include/structs.h` |
| `Unk58` | 2 | `include/structs.h` |
| `Unk80151EC0` | 2 | `include/structs.h` |
| `Unk80152220` | 2 | `include/structs.h` |
| `Unk801EAF00` | 2 | `include/structs.h` |
| `Unk8028F7D8` | 2 | `include/structs.h` |
| `Unk8028F7DC` | 2 | `include/structs.h` |
| `Uv` | 2 | `include/structs.h` |
| `Weather` | 2 | `include/structs.h` |

## Tried and reverted (the tree is as it was for these)

| name | why |
|---|---|
| `AnimSeg` | retype.py cannot find the text of the definition in code_80133900.c |
| `Asset` | the bytes of func_801456DC (code_80145680.c) change: the definitions really differ |
| `Entry` | accesses in code_80150110.c are left on the old member names (`prev`, `unk0`) |
| `Fall` | accesses in code_8011C7F0.c and code_80182090.c are left on the old member names (`sfx`) |
| `Garib` | the merged definition does not parse (a member type the header cannot spell) |
| `Light` | the game's `Light` is not the SDK's (members at +0x18 and +0x1C have no counterpart): a different struct that shares the name |
| `Mtx` | include/PR/gu.h brings its own `MtxF`, which include/structs.h also defines |
| `NodeF` | the merged definition does not parse (a member type the header cannot spell) |
| `NodeU` | the merged definition does not parse (a member type the header cannot spell) |
| `Path` | accesses in code_8011AB30.c and code_80182090.c are left on the old member names |
| `Sprite` | adopting include/PR/sp.h clashes with code_8014A5C0.c's own prototype of `spColor` |
| `Tri` | one file names its members through a macro argument (`EMIT(0, unk00)` in code_80150110.c), which retype.py cannot respell; no other definition as the text fixes it |

## Not tried

"HARD" means two definitions of the name describe the same bytes differently and BOTH files' code uses those
bytes. Most of these are generic names (`Node`, `List`, `Entry`, `Slot`, `Obj`) that different files use for
unrelated records, so they are several structs under one name, not one struct defined several times; giving
each its own name comes before any of them can be shared. `notes/reconcile/inventory_structs.md` has the
member-by-member comparison for every one.

| name | why |
|---|---|
| `ActCol` | definitions conflict where both files use the bytes (HARD): 25 definitions |
| `ActSkel` | definitions conflict where both files use the bytes (HARD): 17 definitions |
| `Ambient` | Ambient is another type's name in 8010E0D0 |
| `Anim` | definitions conflict where both files use the bytes (HARD): 10 definitions |
| `Bank` | its definition (src/code_80150110.c) names types only that file has: Entry |
| `Blk` | definitions conflict where both files use the bytes (HARD): 2 definitions |
| `Burst` | definitions conflict where both files use the bytes (HARD): 2 definitions |
| `CamAction` | definitions conflict where both files use the bytes (HARD): 2 definitions |
| `CamTarget` | definitions conflict where both files use the bytes (HARD): 25 definitions |
| `Cat` | definitions conflict where both files use the bytes (HARD): 4 definitions |
| `Col` | definitions conflict where both files use the bytes (HARD): 25 definitions |
| `Cond` | its definition (src/code_80182090.c) names types only that file has: CamCond |
| `Conf` | merge: +0x0 is f32 [3] in one file and f32 [6] in another |
| `Crumb` | definitions conflict where both files use the bytes (HARD): 4 definitions |
| `Ctl` | definitions conflict where both files use the bytes (HARD): 25 definitions |
| `Cue` | definitions conflict where both files use the bytes (HARD): 2 definitions |
| `Drv` | definitions conflict where both files use the bytes (HARD): 4 definitions |
| `Elem` | definitions conflict where both files use the bytes (HARD): 3 definitions |
| `Floor` | merge: +0x0 is Vec3f in one file and f32 in another |
| `GaribGp` | definitions conflict where both files use the bytes (HARD): 2 definitions |
| `Gear` | definitions conflict where both files use the bytes (HARD): 3 definitions |
| `GfxA` | definitions conflict where both files use the bytes (HARD): 17 definitions |
| `Group` | merge: two files rely on different sizes (0x4, 0xD0) |
| `Holder` | its definition (src/code_80182090.c) names types only that file has: Mesh |
| `Lights` | its definition (src/code_8011C7F0.c) names types only that file has: Link |
| `List` | definitions conflict where both files use the bytes (HARD): 3 definitions |
| `ListB` | definitions conflict where both files use the bytes (HARD): 4 definitions |
| `ListC` | definitions conflict where both files use the bytes (HARD): 6 definitions |
| `Mdl` | merge: +0x32 overlaps the member before it |
| `Mesh` | definitions conflict where both files use the bytes (HARD): 4 definitions |
| `MeshA` | definitions conflict where both files use the bytes (HARD): 17 definitions |
| `MeshB` | its definition (src/code_8012C5E0.c) names types only that file has: MeshC |
| `MeshC` | merged definition names types local to the files: Tri |
| `Meter` | its definition (src/code_8014A5C0.c) names types only that file has: Entry |
| `Model` | its definition (src/code_80150110.c) names types only that file has: Tri |
| `Model_80153588` | its definition (src/code_80150110.c) names types only that file has: Tri |
| `Node` | definitions conflict where both files use the bytes (HARD): 13 definitions |
| `Node2` | definitions conflict where both files use the bytes (HARD): 2 definitions |
| `NodeG` | definitions conflict where both files use the bytes (HARD): 2 definitions |
| `NodeH` | its definition (src/code_8018E660.c) names types only that file has: ListF, ListG |
| `NodeQ` | its definition (src/code_801B7B40.c) names types only that file has: Seg, Vtx |
| `Obj` | definitions conflict where both files use the bytes (HARD): 4 definitions |
| `ObjB` | definitions conflict where both files use the bytes (HARD): 10 definitions |
| `ObjC` | definitions conflict where both files use the bytes (HARD): 6 definitions |
| `ObjCat` | definitions conflict where both files use the bytes (HARD): 4 definitions |
| `ObjDef` | definitions conflict where both files use the bytes (HARD): 4 definitions |
| `ObjGear` | definitions conflict where both files use the bytes (HARD): 3 definitions |
| `ObjPath` | definitions conflict where both files use the bytes (HARD): 9 definitions |
| `ObjSpin` | definitions conflict where both files use the bytes (HARD): 12 definitions |
| `Obj_801528E0` | its definition (src/code_80150110.c) names types only that file has: Model |
| `Obj_80153588` | its definition (src/code_80150110.c) names types only that file has: Model |
| `Orbit` | definitions conflict where both files use the bytes (HARD): 4 definitions |
| `Orbit98` | definitions conflict where both files use the bytes (HARD): 12 definitions |
| `Owner` | its definition (src/code_8017F25C.c) names types only that file has: Node |
| `Plane` | merge: +0x0 is Vec3f in one file and f32 in another |
| `PlatAnim` | definitions conflict where both files use the bytes (HARD): 4 definitions |
| `PlatPath` | definitions conflict where both files use the bytes (HARD): 9 definitions |
| `PlatSpin` | definitions conflict where both files use the bytes (HARD): 12 definitions |
| `PlatView` | definitions conflict where both files use the bytes (HARD): 12 definitions |
| `Poly` | merge: +0x0 is f32 in one file and Vec3f in another |
| `PolyInfo` | merge: +0x0 is f32 in one file and Vec3f in another |
| `Push` | definitions conflict where both files use the bytes (HARD): 3 definitions |
| `Rec40` | definitions conflict where both files use the bytes (HARD): 3 definitions |
| `SceneObj` | its definition (src/code_8015C350.c) names types only that file has: Elem, Mesh |
| `Seg` | definitions conflict where both files use the bytes (HARD): 6 definitions |
| `Skel` | its definition (src/code_801425D0.c) names types only that file has: Mdl |
| `Slot` | definitions conflict where both files use the bytes (HARD): 5 definitions |
| `Spawn` | definitions conflict where both files use the bytes (HARD): 25 definitions |
| `Spin` | definitions conflict where both files use the bytes (HARD): 12 definitions |
| `Thing` | definitions conflict where both files use the bytes (HARD): 3 definitions |
| `Tip` | merge: two files rely on different sizes (0xB8, 0x30) |
| `Unk24` | definitions conflict where both files use the bytes (HARD): 2 definitions |
| `Unk30` | definitions conflict where both files use the bytes (HARD): 4 definitions |
| `Unk80154300` | Unk80154300 is another type's name in 80188F90 |
| `UnkC8` | definitions conflict where both files use the bytes (HARD): 17 definitions |
| `UnkD8` | definitions conflict where both files use the bytes (HARD): 25 definitions |
| `View` | definitions conflict where both files use the bytes (HARD): 12 definitions |
| `Vtx` | Vtx is another type's name in 801A6820 |
| `Wave` | definitions conflict where both files use the bytes (HARD): 5 definitions |

## 2026-12-09, by hand (feat/shared-types)

The names this table lists as HARD or skipped that block a `.bss` block
(notes/DATA_HIGH_EXTENTS.md), compared member by member. Each row is one
commit, `make objcheck` and `make verify` byte-for-byte.

| name | files | what was done |
|---|---|---|
| `Sprite`, `Tile` | 8 | the SDK's `Sprite` and `Bitmap`: `structs.h` includes `PR/sp.h`; code_80145680.c's `TextCtx` is the same record. Not a conflict: the reduced copies padded what they did not reach |
| `ObjB` | 10 | one definition (code_8014A5C0.c's text). The HARD verdict was the sprite at +0x28: code_80147000.c named its +0x14 (`unk3C`, the `attr`) and the others padded it. `unk70` is `s32` there and a pointer elsewhere; that file only stores zero to it |
| `Tip`, `ListP` | 4 | one definition, merged: code_801B7B40.c's text with its flattened sprite (+0x80..+0x98) as `Spr unk78` (code_80182090.c's), +0x20 and +0x24 from code_801A6820.c. The "different sizes" verdict was code_801A6820.c's view stopping at +0x2D. `Decal` (code_80182090.c) is the same node; its `Vec3f unk24` was the plane pointer (`&dc->unk24` is func_8015B524's `struct ObjPlane **`). The list is `ListP` in all four files, code_8011C7F0.c's `Link` walk included |
| `Cue` | 3 | two records under one name: code_801779C0.c's music cue (0x10: start and stop clock, a sound handle) keeps `Cue`, private; the 8-byte line of hint text of code_801B7B40.c and code_801EAB30.c is `TipLine`, shared |
| `Vtx` | 5 | the SDK's `Vtx_t` and `Vtx` union, in `PR/gbi.h`. Three files had it as one flat struct with their own member names (stores only, member by member); code_801B7B40.c had the SDK's union, whose 8-byte alignment its whole-vertex copies need; structs.h's `PtclVtx` was `Vtx_t` under another name and is gone |
| `NodeQ`, `ListQ`, `Seg` | 3 | one definition, code_801B7B40.c's. code_80165340.c's `NodeQ` was NOT a different record: it is the same "Blur" node, of which it names the links only (its comment said so). code_801B7B40.c's `Seg` is `BlurSeg` (the name is five other records'). structs.h's `Blur` (0x580, an f32 at +0x578) is the platform's allocation of the same thing and is left separate: the list head's count at +0x578 shows the node type is 0x578 bytes (STATUS.md) |
| `Link` | 1 | code_8011C7F0.c's generic link for the lists it frees; the two of them that block code_801B7B40.c's `.bss` (0x802AA918, 0x802AA9E0) are now declared `ListP` and `ListQ` there. `Link` stays for the lists whose node types are not shared yet |
| `AnimSeg` | 5 | the tag `struct AnimSeg` (ActAnim.unk48) completed in `structs.h` as `AnimSeg`: five identical layouts, code_80165340.c's under the typedef name `Seg`. unify.py had failed on it for want of the definition's text (a bare `struct` body) |
| `Fall`, `Crumb`, `Wave` (`struct PlatCrumb`) | 4 | one definition, `PlatCrumb` (Plat+0x3C, "Plat_Crumb", 0x34). code_80182090.c's flattened +0x1C..+0x2A are the `SfxSlot`'s members and its `u16`s are stores only; code_80155B90.c completed the tag with two of the same `s16`s. unify.py had failed because the accesses go through `Plat.unk3C` and were left on `slot`/`unk1C`.. |
| `Path`, `Anim`, `ObjPath`, `PlatPath` (`struct PlatPath`) | 9 | one definition, `PlatPath` (Plat+0x38, "Plat_Path", 0x5C). Its stops are `Stop`, which needed +0x10 as a word (the loader's `sw`; the reader's `lh 0x12` is cc1's narrowing of that word to an s16 argument) to take in the loader's `PathPoint`. unify.py had failed on accesses through `Plat.unk38` |
| `Spin`, `Orbit98`, `View`, `PlatView`, `ObjSpin`, `PlatSpin` (`struct PlatSpin`), `Axes4` | 12 | one definition, `PlatSpin` (Plat+0x2C, "Plat_Spin", 0x98), and the loader's `Axes4` for +0x04. +0x38..+0x5C are `Vec3f` (a whole copy in code_80179810.c); the three files with `f32[3]` index them as `(&v.x)[i]`, byte-identical. +0x08 is `u8` (func_8017C17C reads a byte; the loader's s16 was a 2-byte memcpy target); +0x90 is a word read narrowed at +0x92, as `Stop`'s; the loader's +0x78..+0x86 are the `SfxSlot`'s |
| `Burst`, `Unk24` (`struct PlatDest`) | 2 | `PlatDest` (Plat+0x24, 0x10). +0x08 a word (loader `sw`, reader narrowed `lh 0xA`) |
| `Orbit` (three files), bare `struct PlatOrbit` (`struct PlatOrbit`) | 4 | `PlatOrbit` (Plat+0x28, 0x4C). The loader's f32[3] at +0x18 is a `Vec3f`, its +0x28..+0x3A the `SfxSlot`; +0x44 a word read narrowed at +0x46 |
| `Drv`, `Unk30`, `PlatAnim`, `ObjDef` (`struct PlatStr`) | 4 | `PlatStr` (Plat+0x30, 0x28), code_80179810.c's names. The loader only memcpy's and sets +0x1A |
| `Gear`, `Rec40`, `ObjGear` (`struct PlatMvSpn`) | 3 | `PlatMvSpn` (Plat+0x34, 0x40). The loader's f32[3]s are `Vec3f`; +0x0C an `s16[2]` (code_80165340.c's `[4]` ran over the f32 at +0x10) |
| `Node` (code_8011AB30.c), `Push`, bare `struct PlatPush` | 3 | `PlatPush` (Plat+0x40, 8). The flags are `s8` (as `u8` func_80158F84 changes) |
| `Conf` (two files), bare `struct PlatConf` (`struct PlatConf`) | 3 | `PlatConf` (Plat+0x44, 0x18) as one `f32 unk00[6]`: code_8018E660.c indexes all six with one variable; the others' `unk0C[i]` is `unk00[3 + i]`, byte-identical |
| `ObjCat`, `Cat`, two bare `struct PlatCat` (`struct PlatCat`) | 4 | `PlatCat` (Plat+0x50, 0x24), code_80165340.c's text. +0x20 is `s32` (as `s16` func_801735E8 changes; the loader only memcpy's to it) |
| `ListB` | 4 | three were code_8014A5C0.c's sprite list at 0x8028D9C0 (`ObjB` sentinel, count, the display-list cursor at +0x78), now shared; code_8018B310.c's was its "Collect" list and is `CollectList` there |
| `ObjC`, `ListC` | 6 | one definition each, code_8014A5C0.c's text. +0x48 is `Src` (two files' `Asset` agreed with it on what they reach); +0x5C..+0x5F four bytes (the loader's two s16 were only addresses handed to a two-byte reader). code_8018B310.c's `ListC` was the group list, `NodeCList` there |
| `Entry` | 6 | two records: the 0x64-byte queued text line of four files is `TextEntry`, shared; code_8014F400.c's and code_80150110.c's 8-byte bank element is `BankEntry` there |
| `Meter` | 4 | one definition, code_8014A5C0.c's text and description; +0x14 is a `TextEntry *` (`void *` or an incomplete `struct Entry *` in the others) |
| `Slot` | 5 | three records: the 0x90-byte debris sprite of three files (code_8014A5C0.c's D_8028DCD0 table) is `SprSlot`, shared; code_801425D0.c's is the kind table code_801A8E30.c calls `Kind` and takes that name; code_80180A80.c's (0x50, D_801ED934) keeps `Slot`, now its own |
| `Joint` (structs.h) | - | folded into `Hit`: the camera collision spheres ("CamColSph") are the actor's sphere record. `Hit.pad0C` is `Vec3f unk0C` (Joint's; code_801A6820.c passed it as a vector); Joint's `s32 unk18` was only zeroed, the same `sw $zero` as Hit's f32 |
| `Part` (code_801425D0.c) | 1 | two records under one type, as its comment allowed: what a model node's +0x3C points at is `Hit` (+0x00/+0x0C, the two u8 platform numbers); what a `Sub` entry's +0x04 points at is `Spr` (+0x0C position, s16 half-extents, alpha, flags). Byte-identical |
| `Sub`, `Elem` (two files), `S2` (structs.h), code_80191120.c's `Prim` | 5 | `MdlSpr`, a model node's sprite entry ("UniqSpr" when copied). code_80191120.c's `Prim *unk2C[1]` is the node's `MdlSpr *unk2C`, its loops `pp = &n->unk2C; pp += i`, byte-identical. `Prim` stays for code_8014A5C0.c's func_801C6270 record, without the Spr member that was code_80191120.c's. code_801425D0.c's 0x300-byte `Elem` is unrelated |
| `Tri` | 5 | one definition, `s16 v[3]`; the two files that named three s16 through an EMIT macro argument pass `v[0]`..`v[2]` (what had stopped unify.py), byte-identical |
| `Mesh` (three files), `MeshC` (three), `GfxC` (structs.h), `MeshInfo`, `Model`, `Model_80153588` (two each) | 11 | `MdlMesh`, a model node's mesh. +0x10/+0x14 are the corner UVs and their saved copy (`Uv`; code_801425D0.c's `Wave` was `Uv`), +0x18 a second `RGBA` set, +0x20 the pictures (`Src **`). Two byte-pointer colour writers take a cast. code_8014F400.c's and code_80150110.c's all-s32 relocation view (`S1`) is not merged |
| `Key`, `MdlKey` | 2 | `MdlKey`, identical in both |
| `Mdl` (three files), `Mesh` (code_80182090.c, the node), `MeshB` (three), `GfxB` (structs.h), `SceneObj` (two), `PathNode`, `MeshNode` | 13 | `MdlNode`, a model tree node (0x40, "UniqAct" when copied), code_801425D0.c's names and flags union (word and halves both tested). The name is nine bytes (the alpha is at +0x0D); the flags halves are `flags.h.h30/h32`. code_8014F400.c's and code_80150110.c's all-s32 `Obj` view is left with `S1` |
| `ActSkel` (`struct ActSkel`; GfxA, Skel, MeshA, Holder, UnkC8, three bare) | 17 | one definition: `MdlNode *unk0C`, `ActAnim *unk18`. Possible once the chain under it was shared (Hit, MdlSpr, MdlMesh, MdlKey, MdlNode). code_80155B90.c's `Holder` is another record and keeps its name |
| `Unk58` (structs.h) | 2 | folded into `Hit`: the same 0x24-byte sphere (`.unk22`, u16, is `Hit.flags`; the Hit comment has why s16 is byte-identical in the u16 files) |
| `ActCol` (`struct ActCol`; Col, Ctl, CamTarget, UnkD8, Spawn, ActCol, nine bare) | 25 | one definition, 0x18C: plane pointers, a Vec3f and an s32 per plane, four bytes twice, `Hit unk058[8]`, `Plat *unk178[4]`, four bytes. The flattened members (+0x70, +0x74, +0x7A, +0x7C, +0x94, +0x9E) are the first two spheres'; code_801425D0.c's s32 plane words are pointers (it only stores 0). Fitted through a temporarily renamed shared type, since the tool resolved the tag to the header's |
| `Node` (code_8018A9D0.c, code_8018E660.c), `Wind` (code_80182090.c), `NodeF` (code_8011C7F0.c); `List` (two files) | 4 | `Wind` ("Wind", 0x3C) and `WindList` (0x80299210), code_8018A9D0.c's text. The loader's f32 at +0x24/+0x30 were address-only; code_8011C7F0.c's `next` at +0x34 is `prev` |
| `Node` (code_80188F90.c, code_8010E0D0.c, code_8011C7F0.c), `Light` (code_80165340.c, code_80182090.c), `NodeU` (code_801B4010.c, code_8011C7F0.c) | 7 | `LightNode` ("Light", 0x58), code_80188F90.c's text. Not `Light`: that is the SDK's lighting type, which code_80188F90.c uses |
| `Garib` (three files), `Node2` (two), `NodeCSub`, `INode`, `GrpNode`, `CNode`, `SubG` | 10 | `Garib` ("Garib", 0xB0): a sprite at +0x18, so the +0x20/+0x24 two views named are its picture and position; +0x54 is the plane pointer (two views had a byte array there whose address was func_8015B524's out-parameter) |
| `GaribGp` (two), `Group` (three: code_80182090.c, code_801A6820.c, code_801A8E30.c), `ONode`, `NodeC`, `NodeG` (code_8011C7F0.c), `CGroup`, `GaribGroup`; `NodeCList`, `GaribList` | 11 | `GaribGp` ("GaribGp%d", 0xD8) and `GaribList` (0x802993A0). The inner list's sentinel is +0x08: two views had it as a byte array, so passing it is `&g->unk08` (as a pointer member, `g->unk08` made code_80191120.c one load longer; objcheck caught it). code_80180A80.c's and code_80188F90.c's `Group` are the lighting header, not this |
| `Collect`, `CollectList` (code_8018B310.c), `Pickup`, `PickupList` (code_8018E660.c), `Shadow` (code_80182090.c), a `Link` (code_8011C7F0.c) | 4 | `Collect` ("Collect", 0x100) and `CollectList` (0x80299290). `Shadow` had the actor flattened: +0x48 is `act.unk34`, +0xE0 (a `PolyInfo *` whose +0/+4 it used as a height and a plane **) is `act.unkCC`, the `ActShad` with exactly those |
| `NodeE`, `ListE` (code_8018E380.c), `Unk82` (code_80182090.c), a `Link` at 0x8029948C (code_8011C7F0.c) | 3 | `Spike` ("spike", 0xC) and `SpikeList` (0x80299488, the count first); code_8011C7F0.c's 0x8029948C is that list's sentinel |
| `NodeF`, `ListF`, `ListG`, `NodeG`, `NodeH`, `ListH`, `Cond`, `CamAction` (code_8018E660.c); `Cond`, `CamAction`, `Action`, `Puzzle` (code_80182090.c); `SubA`, `SubB`, `NodeH` (code_8011C7F0.c) | 3 | the puzzle registry, named by the ROM's allocations: `Puzzle`, `PuzzleList` (0x802994B0), `Condition`, `Action`, `CamAction`, `CondList`, `ActionList`, and `DLink`, the generic link code_8018E660.c's list functions serve both inner lists with (nodes walked through casts, as that file does). `CamAction`+0x0C is f32 (the reader's float test and negation; the loader only memcpy's) |
| `Lights` (code_8011C7F0.c, code_80182090.c), `Group` (code_80188F90.c, code_80180A80.c), `Ambient` for 0x802991A0 (three files), `List` (code_80188F90.c), `Colour`/`Tint` (code_80188F90.c), and 0x802991A8 / 0x802988C8 declared on their own | 7 | `Lights { Ambient a; LightList list; }` (0x802991A0, 0x802988C0), `LightList` (a LightNode sentinel and an s16 count). The lists are the headers' members (code_8011C7F0.c's one base register for both), byte-identical where files had them as globals. `Tint` was the SDK's `Light_t` (func_801891A4 fills its direction); func_801891E4 sets the header's ambient. The SDK's `Light`/`Ambient` are in PR/gbi.h |
| `Bank`/`BankEntry` (2 files), `Unk8028F82C`/`Unk80150EA4Elem` (4) | 6 | `ObjBank`/`ObjBankEntry` at 0x8028F828 (the -O0 func_80151FD0 loads each record's +0x00); the entry's object is `ActSkel *` |
| `Unk80154300` (2), `Thing` (code_80139D70.c), `Asset` (code_8011C7F0.c, code_8018E660.c) | 5 | `Src`; +0x10/+0x12 u16 (func_80154300: andi 0xffff) |
| `Kind` (code_801425D0.c, code_801A8E30.c), `KindSpr` | 2 | `Kind`, `KindSpr` |
| `Blk` (code_801A8E30.c, code_801AE510.c) | 2 | `Blk` |
| `Owner`/`ListD`/`NodeD` (code_8018B310.c), flat `GaribGp.unk08/unk0C/unkB8` | 9 | `GaribRing` as `GaribGp.list` |
| `Mtx` (PR/gu.h, code_801425D0.c, code_801A6820.c), PR/gu.h's `Light`/`LookAt`/`Hilite` | 3 + the gu library | the SDK's in PR/gbi.h |
| `AMConfig` (code_801BF800.c, code_801C2C10.c) | 2 | include/audiomgr.h |
