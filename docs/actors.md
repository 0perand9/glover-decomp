# Actors, physics and the ball

Almost everything that moves or is drawn in 3D is an **actor**: Glover, the
ball, the camera's eye, enemies, platforms, bullets, particles, pickups,
scenery with collision, and the front end's 3D objects. This document covers
the record, the blocks attached to it, the lists actors live on, an actor's
life cycle, the physics step, collision, and the ball.

Main sources: [`../src/game/actor.c`](../src/game/actor.c) (lists, motion,
teardown), [`../src/game/collide.c`](../src/game/collide.c) (collision),
[`../src/game/ball.c`](../src/game/ball.c) (the ball),
[`../src/game/draw.c`](../src/game/draw.c) (block allocation, model
loading), [`../include/actor.h`](../include/actor.h),
[`../include/draw.h`](../include/draw.h). Notes:
[`../notes/subsystems/physics.md`](../notes/subsystems/physics.md).

## The Actor record

`Actor` is 0xE4 bytes ([`../include/actor.h`](../include/actor.h)).

| offset | member | meaning |
|---|---|---|
| 0x00 | `next`, `prev` | links in `gActors`, the list of every live actor |
| 0x08 | `planeNext`, `planePrev` | links in `gPlaneActorList`, actors whose triangles others collide with |
| 0x10 | `sortNext`, `sortPrev` | links in the draw list `D_80269F70`, sorted by distance to the eye each frame |
| 0x18 | `eyeDistSq` | squared distance to the eye, set by the draw pass |
| 0x1C | `statMtx` | a fixed-point matrix block ("statMtx", `buildStatMtx`) |
| 0x20 | `kind` | 1 Glover, 2 the ball, 4 carried. For an enemy, its type (an index into `gActBeh`). 0x3B a platform, 0x3C a scenery actor with collision, 0x3E a water surface, 0x3F an animated background actor (all set by [landload.c](../src/game/landload.c)) |
| 0x22 | `unk22` | 0 inactive, 1 live, 2 "remove": `actorUpdate` unlinks it. Meaning beyond that is not settled |
| 0x23 | `unk23` | a small per-object byte (a period in frames for water, set by script opcode 0xB4) |
| 0x24 | `timer` | a countdown its owner steps (bullet and particle lifetimes) |
| 0x26 | `alpha` | opacity. 0 is not drawn, 100 is the usual value |
| 0x28 | `flags` | see the flag table below |
| 0x2C | `owner` | holder or shooter. An actor never collides with its owner |
| 0x30 | `radius` | bounding radius from the collision spheres (`actorUpdateRadius`) |
| 0x34 | `pos`, `prevPos` | position, and the position before this frame's step |
| 0x4C | `unk4C` | a second position the platform code keeps (carrying riders) |
| 0x58 | `vel`, `prevVel` | velocity, and the velocity at the top of the frame |
| 0x70 | `damping` | velocity factor per frame |
| 0x74 | `speed` | the length of `vel` |
| 0x78 | `rot`, `targetRot` | Euler angles and the steering target `actorSteerAngle` turns them toward |
| 0x90 | `rotVel[3]` | added to `rot` each frame |
| 0x9C | `orient` | orientation quaternion (from `rot` by `eulerToQuat`, or turned by `spin`) |
| 0xAC | `spin` | axis and angle, used under flag 0x4000 (rolling) |
| 0xBC | `scale` | |
| 0xC8 | `model` | the model (`ActSkel`): node tree at +0x0C, its own animation at +0x18 |
| 0xCC | `shadow` | `ActShad`, "Act_Shad" |
| 0xD0 | `beh` | `ActBeh`, the physical tuning |
| 0xD4 | `stats` | `ActStats`, "Act_Stats" |
| 0xD8 | `col` | `ActCol`, "ActCol%d" |
| 0xDC | `anim` | `ActAnim`, "Act_Anim" |
| 0xE0 | `planes` | the actor's own collision triangles ("Obj_Planes", "Plat_Plane") |

### The attached blocks

`actorAllocParts(actor, flags)` ([draw.c](../src/game/draw.c)) allocates the
optional blocks, one bit each. It also sets the scale to 1, `unk22` to 1 and
the alpha to 100.

| bit | block | size | tag | contents |
|---|---|---|---|---|
| 1 | `ActBeh` | 0x50 | "ActBeh%d" | physical tuning: `mass`, `accel`, `maxSpeed`, `moveSpeed`, `minSpeed`, `slopeLimit`, `damping`, `spinDamping`, `bounce`, `steer[3]`, `turnSpeed`, squash parameters (`squashMax`, `squashScale`, `squashStop`, `squashFreq`, `squashDecay`), default `flags`, `sphereRadius`, `sphereRate`. Many actors point at an entry of the shared table `gActBeh[59]` ([actor.c](../src/game/actor.c)) instead of their own copy |
| 2 | `ActCol` | 0x18C | "ActCol%d" | collision state: up to four contact `planes[]` with their contact points and per-contact counters, eight collision spheres (`spheres[8]`, each a `Hit`: centre, radius, target radius, flags), the platforms stood on or touched (`plats[4]`: [0] stood on, [1] last frame's, [2] touched, [3] last frame's), on-ground byte `unk188`, contact bits `unk18A`, sphere count `unk18B` |
| 4 | `ActAnim` | 0x50 | "Act_Anim" | the animation player's state ([anim.c](../src/game/anim.c)). Only allocated if the model has animation |
| 8 | `ActShad` | 0x58 | "Act_Shad" | the blob shadow: distance to the ground, the ground plane, size, alpha and fade |
| 0x10 | `ActStats` | 0x34 | "Act_Stats" | `health`, `damage` (what touching it does), `enemyIndex` (-1 if not an enemy), `warpTimer`, **`state` and `prevState`** (the player's state machine lives here), a warp trigger, and the squash/stretch pulse |

`ObjPlane` (0x78 bytes) is one collision triangle: unit normal `n`, plane
constant `d`, the corners (and in collide.c's view the unit edge directions
and edge lengths), projection data for the point-in-triangle test, and a
**surface material** byte `surf` at +0x74 (an index into `gSurfTypes`).
`polysFromMesh` and `polyInit` ([collide.c](../src/game/collide.c)) build
them from a mesh, and `polyDropSharedEdges` marks edges shared between
triangles so they are not treated as ledges.

### Flags

`Actor.flags` as the physics reads them (`ActBeh.flags` holds the defaults):

| bit | effect |
|---|---|
| 0x1 | gravity applies |
| 0x2 | set when health goes negative |
| 0x4 | not put on `gPlaneActorList` (others do not collide with its triangles) |
| 0x8 | collides with other actors (`actorCollideActors`) |
| 0x10 | collides with the world (`actorCollideWorld`) |
| 0x20 | rolls from its motion (`actorRoll`, `actorRollWithPlatform`) |
| 0x40 | half gravity |
| 0x80 | ends on contact (`timer` = 1): bullets |
| 0x4000 | turned by `spin`/`orient` instead of `rot` |
| 0x8000 | speed capped in 3D, no vertical damping |
| 0x200000 | air damping and softened platform pushes. Platforms with this flag float in water (script opcode 0xA4) |
| 0x1000000 | no speed cap and no cap of 15 on `vel.y` |
| 0x20000, 0x40000, 0x80000, 0x100000 | what touching it does to Glover or the ball (hurt, ball hit, destroy) in `actorCollideActors` |
| 0x4000000, 0x40000000 | set on contact with the ball / with Glover this frame |

The bits are listed in
[`../notes/subsystems/physics.md`](../notes/subsystems/physics.md). Not every
bit is understood.

## The lists

There is no generic list library. Every list in the game is an intrusive,
circular, doubly linked list whose head is a whole sentinel record followed
by a count, with its own link and unlink functions in the file that owns it.
Actors are on up to three lists at once (`ActorList`,
[`../include/actor.h`](../include/actor.h)):

| list | links | contents |
|---|---|---|
| `gActors` | `next`/`prev` | every linked actor (`actorLink`, `actorUnlink`) |
| `gPlaneActorList` | `planeNext`/`planePrev` | actors whose triangles are collided with: everything `actorLink` sees without flag 4 |
| `D_80269F70` | `sortNext`/`sortPrev` | rebuilt each frame by `drawScene`, sorted by `eyeDistSq` (`actorSortInsert`) |

Platforms, enemies, bullets and particles are also on lists of their own
(`gPlatList`, `gNmes[]`, `gBullets`, `gPcls[]`). Their actor is embedded in
their record.

## Life cycle

1. **Creation.** A loader allocates the actor record (or embeds it in a
   bigger record), calls `actorAllocParts`, loads its model with
   `actorLoadModel`/`objFind` (models are looked up by the CRC of their file
   name, e.g. `"exitpost.ndo"`, see [rendering.md](rendering.md#banks)), and
   links it with `actorLink`. Scenery actors from the level script get their
   collision triangles after the script is parsed
   ([world.md](world.md#level-loading)).
2. **Per frame.** `actorUpdate` is the physics step. `levelUpdate` calls it
   for Glover, the ball and the camera eye, and the enemy, bullet and
   particle updates call it for theirs.
3. **Removal.** Setting `unk22 = 2` makes the next `actorUpdate` unlink it.
   `actorFree` unlinks, frees the blocks (`actorFreeBlocks`), sprites and
   triangles, and frees the record. `actorListsInit` empties all three lists
   on a scene change.

The three special actors are globals: `gPlayerActor` (Glover,
[player.c](../src/game/player.c)), `gBall` ([ball.c](../src/game/ball.c)) and
`gCamEye` (the camera, [camera.c](../src/game/camera.c)).

## One physics step: `actorUpdate`

`actorUpdate` ([actor.c](../src/game/actor.c)), in order:

1. If `unk22 == 2`, unlink (re-arming an enemy) and stop.
2. Squash pulse from `stats->squash` and the `beh` squash parameters. Save
   `prevVel = vel`.
3. Speed caps from `beh->maxSpeed`. Spheres ease toward their target radius
   (`beh->sphereRate`).
4. Carrying: `platCarry` moves the actor with the platform it stands on or
   hangs from (`col->plats[0]`, `[1]`).
5. Warp: `actorWarpUpdate` while a teleport trigger is armed.
6. `actorMove`: `pos += vel`, damping from `beh->damping` and the floor's slip,
   turning.
7. `actorCollideAndFall`: with flags 0x18, collision with the world and with
   actors, and rolling. With flag 0x1, gravity (`gGravity`, 1.2 by default;
   the landscape script's opcode 0xA9 and puzzle action 35 change it) and the
   push out of any planes touched.
8. The caps again, the slide on too-steep slopes (`beh->slopeLimit` against
   the surface's `slopeDiv`), `vel.y <= 15`, the speed, the on-ground byte
   (`col->unk188`), and `orient` from `rot`.

`physicsLateUpdate` runs after the player's controls and updates Glover's two
feeler actors (the ledge and wall probes, [player.md](player.md)).

Helpers that the other subsystems use to move actors: `actorAccelForward`,
`actorAccelFacing`, `actorAccelQuat`, `actorAccelOnSurface`,
`actorCapSpeed`, `actorCapGroundSpeed`, `actorSteerAngle`,
`actorPushAlongHeading`, `actorFacesActor`, `actorFacesPoint`.

## Collision

**Against the world** (`actorCollideWorld`, [collide.c](../src/game/collide.c)):
every plane actor within reach of the actor's radius, and every platform, is
tested triangle by triangle (`actorCollidePoly`). A sphere that crossed a
plane is walked back toward `prevPos`. Contacts fill `ActCol`'s four slots,
and bounces are reflected (`vec3Reflect`), scaled by `beh->bounce` and the
surface's `bounce`, and summed. Edges are resolved by a swept retry.
`findFloor` and `polyFloorDist` find the ground under a point (pickups,
garibs, hint-givers and shadows use them).

**Surface materials** (`gSurfTypes[14]`, collide.c): per material, `slip`,
`bounce`, minimum-speed and slope divisors, `grip`, `breakSpeed`. The level
script sets a platform's material with opcode 0x6A. From the notes: materials
5 and 0xC throw effects, 6 and 9 hurt, and on 10 and 11 the ball grows. What
each material looks like in game is not recorded in the code.

**Against actors** (`actorCollideActors`): sphere pairs. Damage comes from
`stats->damage` and the flag bits above, and the push is an elastic exchange
weighted by `beh->mass`.

## The ball

`gBall` is an ordinary actor (kind 2, `beh = &gActBeh[0]` to start, flags
0x60493D), with extra state in `gBallState` (`BallState`,
[`../include/ball.h`](../include/ball.h)).

| member | meaning |
|---|---|
| `kind` | 0..6, the ball's material: 0 normal ("newball2.bmp"), 1 bowling, 2 power, 3 bearing, 4 beach, 5 snow ("snow2.bmp"), 6 "cball.bmp" (`caveUpdate` passes 6 to the ball's texture helpers in the cave) |
| `state` | 0 free, 1 held by an enemy, 2 destroyed, 5 inside its holder |
| `holder`, `holdOffset`, `holdSphere` | the enemy holding it and where |
| `hits`, `maxHits`, `hitGrace` | damage taken. `maxHits` is 4, 3 or 2 by the slot's difficulty (easy, normal, time trial) |
| `growth` | non-zero while the ball is grown (the snow ball, power-up 11) |
| `lostTimer` | frames until a life is lost once the ball is gone |
| `sfx[2]` | the rolling and hit sound slots |

**Changing kind.** Power-ups 7..12 turn the ball into kinds 1..6
(`powerUpStart`, [collect.c](../src/game/collect.c)). Each kind has its own
`gActBeh` entry, so mass, bounce and speed change with the material.
`ballSetKind` swaps the textures.

**Damage.** `ballHit` (from touching an actor with the "ball hit" flag, or a
bullet): bowling (1) and bearing (3) balls ignore hits. A grown ball shrinks
instead. Otherwise a hit mark is linked, the ball gets 60 frames' grace, and
at `maxHits` (or at once for kind 6) `ballDestroy` runs: some kinds shatter
(`ballShatter`), the rest burst, and `lostTimer` counts down to a lost life.

**Holding.** Glover carries it (`ballCarry`, player states BALL, ON_BALL and
others, see [player.md](player.md)). An enemy can grab it (state 1, released
by `ballRelease` / `nmeReleaseBall`). `ballUpdate` runs the ball's own rules
each frame, after the player's controls.

**Checkpoints.** The ball's position is remembered across a trip to the hub
or the cave (`gSavedBallLevel`, `gSavedBallPos`, set in `levelTransition`,
read by `landLoad`).

## Open questions

- `Actor.unk22`'s values other than 2, and `unk23` and `unk4C`, are only
  partly understood.
- `ActStats.unk08`..`unk0B` (`unk09` is where the actor is against the
  surface, 1..4) and `unk30` are not named.
- `BallState.unk18`..`unk1D`, `unk020` (an actor that circles the ball,
  possibly the carried power-up's model), `unk104`, `unk108`, `unk10C`,
  `unk160` are not named.
- Several ball functions have no names (`func_801AEB0C`, `func_801B13CC`,
  `func_801B1498`, `func_801B150C`, `func_801B182C`, `func_801B1B4C`,
  `func_801B1E48`, `func_801B2A1C`, `func_801B2AF0`, `func_801B392C`). Their
  meaning depends on the player states that use them.
- What each surface material is in the game.
