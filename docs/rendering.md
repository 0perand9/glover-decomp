# Rendering

How models and textures are loaded, how a frame's 3D scene is drawn, and the
camera, lights, shadows, particles, water and microcode behind it.

Main sources: [`../src/game/objbank.c`](../src/game/objbank.c) (object
banks, relocation, the landscape loader's file access, mesh drawing),
[`../src/game/texbank.c`](../src/game/texbank.c) (texture banks),
[`../src/game/draw.c`](../src/game/draw.c) (actor blocks, model loading, the
draw pass), [`../src/game/anim.c`](../src/game/anim.c) (animation),
[`../src/game/camera.c`](../src/game/camera.c),
[`../src/game/light.c`](../src/game/light.c) (lights and ribbons),
[`../src/game/shadow.c`](../src/game/shadow.c) (shadows and footprints),
[`../src/game/particle.c`](../src/game/particle.c),
[`../src/game/water.c`](../src/game/water.c),
[`../src/game/main.c`](../src/game/main.c) (graphics state and tasks),
[`../src/rsp/`](../src/rsp/) (microcode). Header:
[`../include/draw.h`](../include/draw.h). Notes:
[`../notes/subsystems/render.md`](../notes/subsystems/render.md),
[`../notes/MICROCODE.md`](../notes/MICROCODE.md).

## Banks

Models and textures come in **banks**, files in the asset region that are
loaded whole and stay resident while a scene runs.

**Object banks** ([objbank.c](../src/game/objbank.c)). `objBankLoad(n)`
selects a bank by number. The case labels name them: 0 "SYSTEM", 1 "GENERIC",
2..9 "HUB_PART1".."HUB_PART8", 10 "CAVE", 11 "ASSAULT COURSE", 12
"ATLANTIS_SHARED", 13.. the Atlantis levels, and so on through the worlds,
64 "HUB_SHARED", 65 "INTRO", 66 "OUTRO", 67 "WAYROOM", 68 "PRESENTATION",
69 "FLYTHRU", 71 "TWEEN". It reads the bank with `DMAMemory`, decompressing
FLA2, into a "ObjBank" block. Then it relocates each entry (`objReloc`,
`mdlRelocate`, `dlRelocate`: file offsets become pointers, display list
addresses included) and stores it in a free slot of `gObjBanks[5]`. An
unknown number hangs with "ERROR: no object bank specified". A sixth bank
prints "too many object banks". Bank 0 also creates the fade actors
(`fadeCreate`).

A bank is a directory of `{id, object}` entries, ending with a null object.
The id is the CRC-32 of the object's file name (`crcString("bovva.ndo")`,
[crc.c](../src/game/crc.c): polynomial 0x04C11DB7, initial value 0, no final
xor). `objFind(&actor->model, crc, name, ...)` searches the loaded banks.

**Texture banks** ([texbank.c](../src/game/texbank.c)). `texBankLoad(n)`
loads a bank into `gTexBanks[5]` ("TexBank", "Loaded texture bank %s").
`texFind(&tex, crcString("x.bmp"), ...)` finds a texture by the CRC of its
name. A `Texture` has its id, width and height, wrap masks, the SDK image
format and pixel size (CI4, CI8, RGBA16 or IA16), the pixels and the palette.
Flag 4 marks palette cycling, which `texAnimatePalettes` runs each frame.

**What a level loads** (`loadLevel`, [game.c](../src/game/game.c)): texture
bank 2, the world's texture bank, the world-shared object bank, object bank
1 ("GENERIC"), the level's own object bank, then `loadCommonModels` (Glover,
the ball, debris and bullet models). Object bank 0 ("SYSTEM") stays loaded
from boot. The bank formats are in
[`../tools/gloverassets/README.md`](../tools/gloverassets/README.md).

## Models

An actor's `model` (`ActSkel`) points at a tree of `MdlNode`s (0x40 bytes,
[draw.h](../include/draw.h)):

| member | meaning |
|---|---|
| `name[9]` | the node's name; code looks parts up by name (`mdlFindNode`, e.g. an enemy's hit spheres in `nmeLoadType`) |
| `alpha` | |
| `nScale`, `nPos`, `nRot` and `scale`, `pos`, `rot` | keyframe tracks (`MdlKey`): scale and position are vectors, rotation is a quaternion |
| `mesh` | an `MdlMesh`: triangle count, vertex count, vertices, triangles, vertex colours, per-corner UVs (and a saved copy), a second colour set, per-triangle textures. The CPU uses it for collision and UV animation, and draws it when the node has no display list |
| `dl` | the node's own F3DEX display list, if it has one |
| `sub` | sprite entries attached to the node |
| `flags` | 1 second colour set, 2 translucent (second pass), 4 toggles a render flag, 8 unlit (no lighting, no `lightsEmit`), 0x20 UV-animated, 0x40 rotation track driven by the frame counter, 0x80 drawn in the third pass |
| `child`, `next` | first child, next sibling |
| `hit` | a point (`Hit`) that rides the node: collision spheres, camera collision spheres |

**Animation** ([anim.c](../src/game/anim.c)). An `ActAnim` ("Act_Anim") plays
segments of the model's keyframe timeline: the current segment, `ended`,
`loop`, `speed`, `frame`, and a queue of up to five segments to play next.
`animPlay(actor, seg, loop, ..., speed)` starts or queues one, `animStep`
advances it (called from `actorDraw`), and `animAtFrame` samples it. Glover's
and the enemies' animations are segments numbered by the code (the
player's idle clip is 0x2A, for example).

## The draw pass

`graphicsThread` ([architecture.md](architecture.md#one-drawn-frame-graphicsthread))
calls `drawScene` ([draw.c](../src/game/draw.c)) inside the "NEAR" profiler
scope:

1. Places the ball's hit marks. Rebuilds the sorted draw list
   (`D_80269F70`): every actor's squared distance to the eye, inserted in
   order.
2. Sets the vertex buffer for this frame, initialises the RSP/RDP state and
   the view, and emits fog commands when fog is on.
3. **Opaque pass**, near to far: each actor whose root node is neither
   translucent (2) nor third-pass (0x80). `lightsEmit` first unless the node
   is unlit, then `actorDraw`.
4. The particles that have models (`gPcls`, 120 slots), then opaque bullets.
5. World-space sprites (`sprDrawList`): garibs, hint-givers, sprite
   particles.
6. **Translucent pass**, far to near: translucent actors, translucent bullets,
   the rest of the sprites.
7. In a level (modes 4 and 5), a **third pass** for nodes with flag 0x80,
   each with the actor's alpha (`func_801A7AC4`). Then the decals:
   `shadowsDraw`, `footprintsDraw`, `ribbonsDraw`, `blursDraw`.
8. The front end's 3D objects (`gFgObjs`) with a view from the origin
   (`gfxSetupViewOrigin`).

`actorDraw` → `animStep` → `mdlDrawNode`, which recurses over children and
siblings, pushes each node's matrix (key-framed scale, position and rotation)
and draws its display list or its mesh (`meshDraw`, `texLoad`).
`actorInRange` skips actors farther from the eye than `gViewFar` plus their
radius. `gViewFar` is the draw distance, set by the landscape script's fog
opcode (0xA5).
`meshAnimateAll` ([water.c](../src/game/water.c)) runs before the scene and
scrolls or waves the UVs of meshes flagged 0x20 (`meshWaveUv`,
`meshScrollUv`).

**Render state** ([main.c](../src/game/main.c)): `gfxInitState`,
`gfxSetRenderMode` (from `gRenderXlu`, `gRenderTexEdge`, `gRenderAAMode`,
`gRenderZBuffer`), `gfxSetupView` (perspective from `gViewFov`, `gViewNear`,
`gViewFar` and a look-at), `gfxCloseTask` (ends one of the frame's up to ten
graphics tasks; flag 0x40 on the last swaps the framebuffer).

## The camera

[camera.c](../src/game/camera.c). Two records: `gCamEye`, an `Actor` that is
the eye (it has physics, so it collides with walls and is pushed off them by
`camPushOffWalls`), and `gCamera` (`Camera`), the camera's controller:
distance and wanted distance, height and base height, a look-at actor,
`follow` and `lead` (the point followed and the velocity it is led by,
normally Glover's), a mode (1 glides to `glideTo`), a fixed shot, turn timers
and wall data.

| function | job |
|---|---|
| `camInit`, `camReset` | set both records up |
| `camUpdate` | each frame: follow `gCamera.follow` (normally Glover; the code switches it between Glover and the ball), keep the distance and height, C-down cycles the zoom (`gCamZoom`, three settings) unless a script locked it, restore after a fixed shot |
| `camSwing` | C-left / C-right swing the camera round the target |
| `camFixedShot` | a fixed shot from a point, looking at a moving point, for a time (puzzle actions 17 and 18) |
| `camGlideFrom` | follow a point from the player's side |
| `camFaceLookAt` | turn the eye to face the look-at point (from `graphicsThread`) |

Puzzles ([world.md](world.md#actions-actiondo)) and cameos
([world.md](world.md#the-opcodes)) take control of the camera for set
pieces. The level script's opcode 0xBF adds camera collision spheres.

## Lights

[light.c](../src/game/light.c). `gLights` holds the ambient colour and a list
of directional `LightNode`s ("Light": a life, a direction as two angles,
current and target colour with a rate, a turn). The level script adds them
(opcodes 0x97, 0x98), and the player's spell casting adds temporary ones.
`lightsUpdate` fades and turns them each frame, and `lightsEmit(actor)`
writes the lights for one actor before it is drawn.

The same file draws **ribbons** (`ribbonQueue`, `ribbonsDraw`): jittered
lightning strips between two points ("lightning.bmp"), used for the
shrinking effect on enemies and similar.

## Shadows and footprints

[shadow.c](../src/game/shadow.c).

- **Actor shadows:** an `ActShad` per actor (distance to the ground, the
  ground plane, size, alpha). `shadowsProbe` finds the ground under each
  actor each frame, and `shadowsDraw` draws a textured quad
  ("newshadow.bmp") on it.
- **Platform shadows:** `platShadowsCreate` at level load, sized by
  `platShadowSize`.
- **Footprints** ("Footprint", `gFootprints`): textured decal quads with a
  position, a normal, a colour, an alpha that fades, a size that grows, and a
  life. Glover's footprints ("gloveprnt.bmp"), the ground-pound blast ring
  ("blastring.bmp"), splash rings and wakes on water are all this record.
  `footprintReap` frees the expired ones.

## Particles

[particle.c](../src/game/particle.c). `gPcls[120]`: each `Pcl` is an actor
plus a kind, a life and a sprite. `pclInit` loads the sprite textures
("SFL_Tex"). `pclSpawn(kind, pos, dir, ...)` takes a free slot,
`pclUpdateAll` moves and ages them, and the helpers spawn rings
(`pclRing`, `pclRingScaled`, `pclRingRandom`, `pclRing5`) and bursts
(`pclBurst`). Kinds come from `gPclKinds`. Garibs use particle textures for
their sprites too (`gGaribSprites` in [collect.c](../src/game/collect.c)).

**2D debris** ([screen.c](../src/game/screen.c), `gDebris[40]`) is separate:
sparkles, lives, rain, snow, drawn on the screen rather than in the world.

## Water

[water.c](../src/game/water.c). A water body ("Water", script opcode 0xA0) is
a box with a surface level (and a target level puzzles can move it to,
action 33), a current and a surface actor. Each frame `waterUpdate` moves the
level toward its target, `waterActorUpdate`/`waterTestActor` apply buoyancy
and the current to actors inside, `waterSplash`, `waterRipples` and
`waterWake` make the surface effects (as footprint decals), and
`underwaterUpdate` runs while the eye is under water (`gEyeUnderwater`: a
different distance and a shake). `waterUpdate` also runs the weather
emitter (`weatherUpdate`). `waterFind(id)`
finds a body by id.

## The microcode

Four RSP programs are linked into the image, all built from armips source in
[`../src/rsp/`](../src/rsp/) ([`../notes/MICROCODE.md`](../notes/MICROCODE.md)):

| program | what | used for |
|---|---|---|
| `rspboot` | the SDK's RSP boot loader | every task's boot code |
| `gspF3DEX_fifo` | F3DEX 1.21 (the data says "RSP Gfx ucode F3DEX 1.21"), FIFO output variant | all 3D drawing |
| `gspSprite2D` | SDK Sprite2D microcode 2.0H, XBUS output | a task closed with `gfxCloseTask(1, ...)`: in `graphicsThread` that is the backdrop task (`backdropDrawAll`) |
| `aspMain` | the SDK's audio microcode, libaudio's ABI | audio tasks ([audio.md](audio.md)) |

F3DEX's output goes to a FIFO in DRAM (`gGfxFifo`), whose start and end are
the task's `outputBuff` fields. Each graphics task gets a 4 KB microcode slot
and 2 KB of data. Sprite2D draws no triangles: it supports only the sprite
commands (`G_SPRITE2D_BASE`, `G_SPRITE2D_SCALEFLIP`, `G_SPRITE2D_DRAW`).

## Open questions

- `func_80145298` (samples a model's tracks into a buffer through
  `mtxToQuat`), `func_80153588`, `func_801A7AC4` (the third pass's render
  state), `func_801A8794`, `func_801B760C`, `func_80188FB4`/`func_80189098`
  (a second light registry nothing else uses), and `func_801425D0` (relocates
  a staged node; never called).
- The count of front-end objects (`D_801EC860`) and several render flags (`D_801EC866`, `D_801EC7E4`, `D_801EC7EC`) are unnamed.
- `MdlNode.unk00` is both the key `mdlFindNode` compares and the frame
  `meshAnimateAll` stamps.
- The texture record's palette-animation members are not split out of the
  shared `Texture` type yet.
