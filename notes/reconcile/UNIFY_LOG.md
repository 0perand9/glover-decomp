# unify.py: one definition per struct

Written by `notes/reconcile/unify.py run` (3 rounds). 43 names now have one definition in `include/structs.h` (131 local definitions removed); 13 were tried and reverted; 89 were not tried.

## Unified

| name | files | how |
|---|---|---|
| `SaveSlot` | 12 | base 8011C7F0 |
| `Fog` | 9 | base 8010E0D0 |
| `Quake` | 5 | base 801B7B40 |
| `SurfType` | 5 | base 8015C350 |
| `LevelBest` | 4 | base 80114740 |
| `NodeJ` | 4 | base 801B4010 |
| `Stop` | 4 | base 80179810 |
| `Unk80150EA4Elem` | 4 | base 8010E0D0 |
| `Unk80150EA4Obj` | 4 | base 80150110 |
| `NmeType` | 3 | base 80191120 |
| `NodeN` | 3 | base 801B7B40 |
| `NodeO` | 3 | base 801B7B40 |
| `NodeP` | 3 | base 801779C0 |
| `Rgb` | 3 | base 801A8E30 |
| `Unk801F1B24` | 3 | base 8010E0D0 |
| `Difficulty` | 2 | base 8018B310 |
| `DmaWord` | 2 | base 80150110 |
| `GfxC` | 2 | base 8011C7F0 |
| `HiScore` | 2 | base 80114740 |
| `MtxStack` | 2 | base 80147000 |
| `Obj_8014FE88` | 2 | base 8014F400 |
| `PairAC` | 2 | base 8019A990 |
| `Prim` | 2 | base 80191120 |
| `RGBA` | 2 | base 80150110 |
| `S1` | 2 | base 80150110 |
| `S2` | 2 | base 80150110 |
| `S3` | 2 | base 80150110 |
| `Song` | 2 | base 801779C0 |
| `Unk58` | 2 | base 8015C350 |
| `Unk80151EC0` | 2 | base 80150110 |
| `Unk80152220` | 2 | base 80150110 |
| `Unk801EAF00` | 2 | base 80114740 |
| `Unk8028F7D8` | 2 | base 8014F400 |
| `Unk8028F7DC` | 2 | base 8010E0D0 |
| `Uv` | 2 | base 80150110 |
| `Weather` | 2 | base 801B7B40 |
| `Blur` | 2 | base 80182090; also called Trail |
| `GfxB` | 4 | base 8011C7F0 |
| `Unk8028F82C` | 4 | base 8010E0D0 |
| `ListN` | 3 | base 801B7B40 |
| `ListO` | 3 | base 801B7B40 |
| `ListJ` | 2 | base 801B4010 |
| `ListR` | 2 | base 801779C0 |

## Tried and reverted (the tree is as it was for these)

| name | files | why |
|---|---|---|
| `Entry` | 6 | does not compile (80150110): build/src/code_80150110.stripped.c:881: structure has no member named `prev' / build/src/code_80150110.stripped.c:884: structure has no member named `unk0' |
| `MenuItem` | 6 | does not compile (80110520, 80112830): build/src/code_80110520.stripped.c:656: called object is not a function |
| `Tri` | 5 | does not compile (80150110): build/src/code_80150110.stripped.c:1070: structure has no member named `unk00' / build/src/code_80150110.stripped.c:1071: structure has no member named `unk02' |
| `Asset` | 3 | objects differ: build/src/code_80145680.c.o functions whose bytes or relocations changed: func_801456DC |
| `AnimSeg` | 3 | cannot find the definition's text in src/code_80133900.c |
| `Conf` | 2 | does not compile (8018E660): build/src/code_8018E660.stripped.c:176: redefinition of `struct PlatConf' |
| `Fall` | 3 | does not compile (8011C7F0, 80155B90, 80182090): build/src/code_8011C7F0.stripped.c:5494: structure has no member named `sfx' / build/src/code_8011C7F0.stripped.c:5494: structure has no member named `sfx' |
| `PlatFan` | 2 | does not compile (8018E660): build/src/code_8018E660.stripped.c:269: redefinition of `struct PlatFan' |
| `Port` | 3 | does not compile (8011C7F0, 80182090, 8018E660, 801A6820, 801AE510): build/src/code_8011C7F0.stripped.c:4123: redefinition of `struct PlatRest' |
| `Push` | 2 | does not compile (80155B90): build/src/code_80155B90.stripped.c:1242: redefinition of `struct PlatPush' |
| `Rest` | 3 | does not compile (8011C7F0, 8018E660, 801A6820, 801AE510): build/src/code_8011C7F0.stripped.c:4123: redefinition of `struct PlatRest' |
| `Trail` | 2 | cannot find the definition's text in src/code_80179810.c |
| `Path` | 7 | does not compile (8011AB30, 80155B90, 80182090, 8018E660): build/src/code_8011AB30.stripped.c:651: structure has no member named `unk00' / build/src/code_8011AB30.stripped.c:652: structure has no member named `unk04' |

## Not tried

| name | why |
|---|---|
| `ActCol` | definitions conflict where both files use the bytes (HARD): 16 definitions |
| `ActSkel` | definitions conflict where both files use the bytes (HARD): 14 definitions |
| `Ambient` | Ambient is another type's name in 8010E0D0 |
| `Anim` | definitions conflict where both files use the bytes (HARD): 8 definitions |
| `Bank` | its definition (src/code_80150110.c) names types only that file has: Entry |
| `Blk` | definitions conflict where both files use the bytes (HARD): 2 definitions |
| `Burst` | definitions conflict where both files use the bytes (HARD): 2 definitions |
| `CamAction` | definitions conflict where both files use the bytes (HARD): 2 definitions |
| `CamTarget` | definitions conflict where both files use the bytes (HARD): 16 definitions |
| `Cat` | definitions conflict where both files use the bytes (HARD): 2 definitions |
| `Col` | definitions conflict where both files use the bytes (HARD): 16 definitions |
| `Cond` | its definition (src/code_80182090.c) names types only that file has: CamCond |
| `Crumb` | definitions conflict where both files use the bytes (HARD): 3 definitions |
| `Ctl` | definitions conflict where both files use the bytes (HARD): 16 definitions |
| `Cue` | definitions conflict where both files use the bytes (HARD): 2 definitions |
| `Drv` | definitions conflict where both files use the bytes (HARD): 4 definitions |
| `Elem` | definitions conflict where both files use the bytes (HARD): 3 definitions |
| `Fan` | no single definition serves all 2 files (needs a merged one: --merge) |
| `Floor` | no single definition serves all 10 files (needs a merged one: --merge) |
| `Garib` | no single definition serves all 3 files (needs a merged one: --merge) |
| `GaribGp` | definitions conflict where both files use the bytes (HARD): 2 definitions |
| `Gear` | definitions conflict where both files use the bytes (HARD): 3 definitions |
| `Gfx` | a header already defines Gfx |
| `GfxA` | definitions conflict where both files use the bytes (HARD): 14 definitions |
| `Group` | no single definition serves all 5 files (needs a merged one: --merge) |
| `Holder` | its definition (src/code_80182090.c) names types only that file has: Mesh |
| `Joint` | no single definition serves all 2 files (needs a merged one: --merge) |
| `Level` | no single definition serves all 3 files (needs a merged one: --merge) |
| `Light` | a header already defines Light |
| `Lights` | its definition (src/code_8011C7F0.c) names types only that file has: Link |
| `List` | definitions conflict where both files use the bytes (HARD): 3 definitions |
| `ListB` | definitions conflict where both files use the bytes (HARD): 4 definitions |
| `ListC` | definitions conflict where both files use the bytes (HARD): 6 definitions |
| `Mdl` | no single definition serves all 3 files (needs a merged one: --merge) |
| `Mesh` | definitions conflict where both files use the bytes (HARD): 4 definitions |
| `MeshA` | definitions conflict where both files use the bytes (HARD): 14 definitions |
| `MeshB` | its definition (src/code_8012C5E0.c) names types only that file has: MeshC |
| `MeshC` | no single definition serves all 3 files (needs a merged one: --merge) |
| `Meter` | its definition (src/code_8014A5C0.c) names types only that file has: Entry |
| `Model` | its definition (src/code_80150110.c) names types only that file has: Tri |
| `Model_80153588` | its definition (src/code_80150110.c) names types only that file has: Tri |
| `Mtx` | a header already defines Mtx |
| `Node` | definitions conflict where both files use the bytes (HARD): 12 definitions |
| `Node2` | definitions conflict where both files use the bytes (HARD): 2 definitions |
| `NodeF` | no single definition serves all 2 files (needs a merged one: --merge) |
| `NodeG` | definitions conflict where both files use the bytes (HARD): 2 definitions |
| `NodeH` | its definition (src/code_8018E660.c) names types only that file has: ListF, ListG |
| `NodeQ` | its definition (src/code_801B7B40.c) names types only that file has: Seg, Vtx |
| `NodeU` | no single definition serves all 2 files (needs a merged one: --merge) |
| `Obj` | definitions conflict where both files use the bytes (HARD): 4 definitions |
| `ObjB` | definitions conflict where both files use the bytes (HARD): 10 definitions |
| `ObjC` | definitions conflict where both files use the bytes (HARD): 6 definitions |
| `ObjCat` | definitions conflict where both files use the bytes (HARD): 2 definitions |
| `ObjDef` | definitions conflict where both files use the bytes (HARD): 4 definitions |
| `ObjGear` | definitions conflict where both files use the bytes (HARD): 3 definitions |
| `ObjPath` | definitions conflict where both files use the bytes (HARD): 7 definitions |
| `ObjRest` | no single definition serves all 3 files (needs a merged one: --merge) |
| `ObjSpin` | definitions conflict where both files use the bytes (HARD): 10 definitions |
| `Obj_801528E0` | its definition (src/code_80150110.c) names types only that file has: Model |
| `Obj_80153588` | its definition (src/code_80150110.c) names types only that file has: Model |
| `Orbit` | definitions conflict where both files use the bytes (HARD): 3 definitions |
| `Orbit98` | definitions conflict where both files use the bytes (HARD): 10 definitions |
| `Owner` | its definition (src/code_8017F25C.c) names types only that file has: Node |
| `Plane` | no single definition serves all 10 files (needs a merged one: --merge) |
| `PlatAnim` | definitions conflict where both files use the bytes (HARD): 4 definitions |
| `PlatPath` | definitions conflict where both files use the bytes (HARD): 7 definitions |
| `PlatSpin` | definitions conflict where both files use the bytes (HARD): 10 definitions |
| `PlatView` | definitions conflict where both files use the bytes (HARD): 10 definitions |
| `Poly` | no single definition serves all 10 files (needs a merged one: --merge) |
| `PolyInfo` | no single definition serves all 10 files (needs a merged one: --merge) |
| `Rec40` | definitions conflict where both files use the bytes (HARD): 3 definitions |
| `SceneObj` | its definition (src/code_8015C350.c) names types only that file has: Elem, Mesh |
| `Seg` | definitions conflict where both files use the bytes (HARD): 4 definitions |
| `Skel` | its definition (src/code_801425D0.c) names types only that file has: Mdl |
| `Slot` | definitions conflict where both files use the bytes (HARD): 5 definitions |
| `Spawn` | definitions conflict where both files use the bytes (HARD): 16 definitions |
| `Spin` | definitions conflict where both files use the bytes (HARD): 10 definitions |
| `Sprite` | a header already defines Sprite |
| `State` | no single definition serves all 6 files (needs a merged one: --merge) |
| `Thing` | definitions conflict where both files use the bytes (HARD): 3 definitions |
| `Tip` | no single definition serves all 3 files (needs a merged one: --merge) |
| `Unk24` | definitions conflict where both files use the bytes (HARD): 2 definitions |
| `Unk30` | definitions conflict where both files use the bytes (HARD): 4 definitions |
| `Unk80154300` | Unk80154300 is another type's name in 80188F90 |
| `UnkC8` | definitions conflict where both files use the bytes (HARD): 14 definitions |
| `UnkD8` | definitions conflict where both files use the bytes (HARD): 17 definitions |
| `View` | definitions conflict where both files use the bytes (HARD): 10 definitions |
| `Vtx` | Vtx is another type's name in 801A6820 |
| `Wave` | definitions conflict where both files use the bytes (HARD): 4 definitions |
