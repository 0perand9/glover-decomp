# The render subsystem

Phase 2 of the naming pass (notes/NAMING.md, notes/CALL_TREE.md). Nine files,
100 functions; every name below is in notes/names/render.tsv with its
evidence. What is still `func_`/`unk` is listed at the end.

Prefixes: `anim` (the Act_Anim player), `actor`, `mdl` (a model's node tree),
`mesh`, `obj` (object banks), `tex` (texture banks), `cam`, `light`,
`ribbon`, `footprint`, `shadow`, `water`, `pcl` (particles).

## Files

| file | what | main records |
|---|---|---|
| code_80133900 | the animation player: animReset, animPlay, animSetSpeed, animClearQueue, animStep, animAtFrame | ActAnim ("Act_Anim", Actor.unkDC), AnimSeg |
| code_801425D0 | actor sub-records (actorAllocParts: "ActBeh%d", "ActCol%d", "Act_Anim", "Act_Shad", "Act_Stats"), actorLoadModel, loadCommonModels, buildStatMtx ("statMtx"), the draw pass drawScene ("NEAR") -> actorDraw -> mdlDrawNode, meshWaveUv / meshScrollUv | MdlNode, ActShad, ActCol |
| code_8014F400 | texture banks: texBanksInit, texBankLoad ("TexBank", "..._TEX_BANK"), texFind, texAnimatePalettes | TexBank, Texture |
| code_80150110 | object banks (objBankLoad "ObjBank", objFind, objFindNode, mdlFindNode), relocation (objReloc, mdlRelocate "OFTC%d", dlRelocate), loadLandscape ("LandData"), loadRecord ("RecKey"), meshDraw, texLoad, stopDrawing/startDrawing | ObjBank, ObjBankEntry |
| code_80162BE0 | the camera: camInit, camReset, camFixedShot, camUpdate, camPushOffWalls, camSwing, camGlideFrom, camFaceLookAt | Camera (gCamera), the eye gCamEye (an Actor) |
| code_80188F90 | lights (lightsInit, lightAdd, lightSet, lightsEmit, lightsUpdate, lightTurn, lightFadeStep, lightSetDir, lightTurnBy, lightsSetAmbient) and the ribbon effect (ribbonQueue, ribbonsDraw, ribbonDraw) | Lights (gLights), LightNode ("Light"), Ribbon |
| code_801A6820 | "Footprint" records (footprint*), platform shadows (platShadowsCreate, platShadowSize), actor shadows (shadowDraw, shadowsDraw, shadowsProbe), footprintStep | Footprint, FootprintList (gFootprints), gShadQuad |
| code_801B4010 | water (waterAdd, waterUpdate, waterActorUpdate, waterTestActor, waterSplash, waterRipples, waterWake, waterFind, underwaterUpdate) and meshAnimateAll | WaterBody ("Water"), gWaters |
| code_801B6370 | particles: pclInit ("SFL_Tex"), pclSpawn, pclRetire, pclUpdateAll, rings and bursts | Pcl (gPcls[120]), PclKind (gPclKinds), PclTex (gPclTex) |

## Life cycle

- Boot (mainproc): camInit, then objBankLoad(0).
- Loading a scene (flow's loaders, code_8011C7F0 / code_8010E0D0):
  texBankLoad and objBankLoad for the level's banks; loadLevel calls
  loadCommonModels (Glover, the ball, debris models, bullet models);
  loadLandscape hands the level file to the parser (code_80182090), which
  creates "Light" (lightAdd) and "Water" (waterAdd) records;
  platShadowsCreate; pclInit (called by the loaders in code_8010E0D0,
  code_8011C7F0 and code_80182090; the first two free the frames). Freeing a scene clears the bank slots
  (freeScn/freeLevel2/killTitle write gObjBanks / gTexBanks directly).
- Lookups at run time: objFind(&actor->unkC8, crcString(name), name, 1)
  (actorLoadModel), texFind(&tex, crcString("x.bmp"), 1).

## Per frame

levelUpdate (modes 4/5), in this order among the render calls:
texAnimatePalettes; waterUpdate (underwaterUpdate inside); pclUpdateAll;
footprintReap; camUpdate, camSwing; shadowsProbe; lightsUpdate.

graphicsThread (every retrace): camFaceLookAt; buildStatMtx; then inside
func_8013C9BC's "NEAR" scope drawScene:

```
drawScene
  sort the actor list by distance (func_8015C7C4), gVtxHead into gVtxBufs, fog
  opaque actors         actorDraw (lightsEmit first unless node flag 8)
  the 120 particles, the bullets
  translucent actors and bullets
  modes 4/5: third pass, D_801EC7E4 set (func_801A7AC4 + actorDraw for node flag 0x80),
             shadowsDraw, footprintsDraw, ribbonsDraw, func_801BB0A4
  the overlay list D_80269F40[D_801EC860] (front-end 3D objects)
actorDraw -> animStep -> mdlDrawNode (recursive: child, next) -> meshDraw / G_DL -> texLoad
```

and meshAnimateAll (UV animation of meshes with node flag 0x20, and of
moving platforms' meshes with flag 0x200).

## Records

- **Texture** (was Src): a texture of a bank. id (crcString of the file
  name), width/height, masks/maskt, size (stride in the bank), fmt/siz (the
  SDK image format and pixel size), pixels, palette. +4..+0xB is a pad here;
  texAnimatePalettes' view (Obj_8014FE88) shows palFirst/palLast (u8),
  flags (+6, bit 4 = animated palette, texBankLoad's view), palSpeed,
  palPhase. Not split out yet (the views would have to adopt the shared
  type first).
- **TexBank** (was Unk8028F7D8), **ObjBank** / **ObjBankEntry**: five slots
  each, `data` the allocation (0 = free), `count`, the table.
- **MdlNode**: name, alpha, key tracks (scale/pos/rot, MdlKey), mesh,
  dl, sprite entries, flags (h32: 1 drawn with the second colour set,
  2 translucent (the second pass, alpha), 4 toggles D_801EC7E2, 8 unlit
  (G_LIGHTING cleared, no lightsEmit), 0x20 UV-animated, 0x40 rotation
  track driven by the frame counter, 0x80 the third pass with D_801EC7E4
  set), child, next, hit. unk00 is both the key mdlFindNode
  compares and the frame meshAnimateAll stamps; left unnamed.
- **ActAnim** / **AnimSeg**: seg, ended, loop, speed, the five-entry queue
  (qSeg/qLoop/qSpeed, qLen), segs, frame; a segment's first/last/speed.
- **ActShad**: groundDist (-1 none), ground plane, size, alpha / alphaTo /
  alphaStep, quad (from gShadQuad), sphere.
- **Camera**: dist/wantDist, height/baseHeight, lookAt (an Actor), follow
  and lead, mode (1 = glide to glideTo), the fixed shot (shotTimer and the
  saved* members), turnTimer/turnTo, wallDepth/wallStop, prevPitch/prevYaw.
- **LightNode**: life, dir, spinX/spinY, cur/tgt colour and rate,
  angle/angleTo/angleRest, turnStep (the old uv/duv names were a view that
  read the angles as a texture scroll; lightTurn shows they are angles).
- **Footprint** (was Ptcl, the ROM's "Footprint"): a textured decal quad
  (tex, plat, pos, normal, colour, alpha/alphaTo/alphaStep, flags,
  size/sizeTo/sizeRate, life, age, vtx, freeDelay). Footprints, platform
  shadows, splash rings and wakes are all this record.
- **WaterBody** (was NodeJ, the ROM's "Water"; `Water` is taken by
  code_80182090.c's local view): actor, box, current, level, levelTo, id.
- **Ribbon** (was Req): a jittered strip request, two end points,
  colour, segs, life, flags, jitter, width.
- **Pcl**: an Actor, inUse, kind, life, spr.

## Left as it is (no evidence enough)

Functions: func_801425D0 (relocates a staged node; nothing calls it),
func_80145298 (samples position/rotation tracks into D_80290374 through
mtxToQuat), func_80153588 (commented), func_80188FB4 / func_80189098 (a
second light registry D_802988C0 nothing else uses), func_801A7AC4 (the
overlay pass's render state with an alpha), func_801A8794 (four core
setup calls), func_801B48D4 (empty), func_801B760C (six func_801BB5C4).
Globals: D_801EC866, D_801EC87C, D_801EC8E8/EC/F0 (meshWaveUv's mode and
divisors), D_80269F40/D_801EC860 (the overlay list), D_80297C30,
D_801EEBC8/9 (camSwing's button hold-offs), D_801F1B04/08, D_80269F68,
D_8026A140, the ROM-range symbols D_B0xxxxxx of the bank tables.

## Requests to other owners

- world (MdlMesh): unk02 is the vertex count (meshRadius loops over it),
  unk0C a colour set, unk10 the per-corner Uv (meshWaveUv, meshScrollUv),
  unk14 its saved copy, unk18 a second colour/normal set, unk20 the
  per-triangle textures. code_80182090.c's local `Water` is WaterBody.
- physics (ActSkel): +0x0C is the root MdlNode, +0x18 the model's ActAnim.
- core: D_801EC7EC (texLoad's mirror flag, set around drawScene's overlay
  pass), D_801EC7DA (draw distance: actorInRange, ribbonQueue),
  D_8025D0C0 + 0x80 (the frame's matrix buffer, gFrameMtxCount indexes it).
- flow: D_80297908 (the shadow texture "newshadow.bmp"), D_80297910
  ("blastring.bmp"), D_8029793C ("gloveprnt.bmp"), D_80297BF0 (the splash
  texture waterRipples is passed).
