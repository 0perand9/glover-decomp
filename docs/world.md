# The world: levels, platforms, collectibles, puzzles

A level is built at load time from its **landscape script**, a stream of
16-bit opcodes that creates platforms, scenery, enemies, garibs, pickups,
puzzles, lights, wind, water and the rest. Afterwards each kind of object
runs from its own registry once per frame.

Main sources: [`../src/game/landload.c`](../src/game/landload.c) (the script
parser), [`../src/game/platform.c`](../src/game/platform.c) (platforms),
[`../src/game/levplat.c`](../src/game/levplat.c) (per-level platform code),
[`../src/game/collect.c`](../src/game/collect.c) (garibs, pickups, power-ups,
score), [`../src/game/puzzle.c`](../src/game/puzzle.c) (puzzles),
[`../src/game/wind.c`](../src/game/wind.c), [`../src/game/spike.c`](../src/game/spike.c),
[`../src/game/worldobj.c`](../src/game/worldobj.c) (hints, vents, buzzers,
quakes, blasts, blur trails, weather),
[`../src/game/levelcode.c`](../src/game/levelcode.c) (per-level code and
bosses), [`../src/game/cameo.c`](../src/game/cameo.c) (scripted sequences).
Headers: [`../include/platform.h`](../include/platform.h),
[`../include/puzzle.h`](../include/puzzle.h),
[`../include/collect.h`](../include/collect.h),
[`../include/worldobj.h`](../include/worldobj.h). Notes:
[`../notes/subsystems/world.md`](../notes/subsystems/world.md).

## How world objects are kept

Every kind of world object is a record that the loader `jalloc`s under a tag
("Platform", "Garib", "Wind", ...) and links into a registry of its own: a
sentinel record plus a count, with its own `xxxListInit` / `xxxAdd` (some
also have `Remove`, or `FindNext` by id).

| registry | record | tag | file |
|---|---|---|---|
| `gPlatList` | `Plat` (0x180) | "Platform", "Rope_Plat", "Sine_Plat", "Orbit_Plat" | platform.c |
| `gGaribGpList` | `GaribGp` (0xD8) with `Garib`s (0xB0) | "GaribGp%d", "Garib" | collect.c |
| `gCollectList` | `Collect` (0x100) | "Collect" | collect.c |
| `gPuzzleList` | `Puzzle` (0x50) with `Condition`s and `Action`s | "Puzzle", "Condition", "Action" | puzzle.c |
| `gWindList` | `Wind` | "Wind" | wind.c |
| `gSpikeList` | `Spike` (0xC) | "spike" | spike.c |
| `gTipList` | `Tip` | "tip" | worldobj.c |
| `gVentList` | `VentNode` (0x70) | "Vent" | worldobj.c |
| `gBuzzerList` | `BuzzerNode` (0x80) | "Buzzer" | worldobj.c |
| `gBlurList` | `BlurTrail` | "Blur" | worldobj.c |
| `gWaters` | water body | "Water" | [water.c](../src/game/water.c) |
| `gLights` | `LightNode` | "Light" | [light.c](../src/game/light.c) |
| `gAmbSnds` | `AmbSnd` | "AmbSnd" | [sound.c](../src/game/sound.c) |
| `gBackdrops` | `Backdrop` | "Backdrop" | [screen.c](../src/game/screen.c) |
| `gCameos` | `Seq` + `CameoInst`s | "Cameo", "CameoInst" | cameo.c |

`initLevelSystems` ([game.c](../src/game/game.c)) empties them all before
each level. Their per-frame updates run from `levelUpdate`
([architecture.md](architecture.md#one-frame-of-a-level-levelupdate)).

## Level loading

`landLoad(level)` ([landload.c](../src/game/landload.c)) is called by
`levelSetup` ([game.c](../src/game/game.c)):

1. Restores or hides the ball, depending on whether its position was saved
   for this level (the ball "checkpoint", `gSavedBallLevel`).
2. `loadLandscape(level)` ([objbank.c](../src/game/objbank.c)) loads the
   level's script from ROM. If the file is missing, the loader writes
   "LEVEL UNPLAYABLE - NO LEV FILE" and the game goes to the error screen
   (mode 13).
3. Clears the rope-plank table and the pickups and calls `pclInit`.
4. The script begins with a word, then the file's name as a NUL-terminated
   string ("Parsing landscape file %s"). Then come 16-bit opcodes until
   **0x7D00**. Each opcode is offered to the handlers in turn: `landOpScenery`,
   `landOpCameo`, `landOpPuzzle`, `landOpGarib`, the platform handlers
   (`landOpPlatMvSpn`, `landOpPlatAttach`, `landOpPlatOrbit`,
   `landOpPlatSpin`, `landOpPlatPath`, `landOpPlatProps`), `landOpPlatRow`.
   The opcodes no handler claims (vents, plain platforms, enemies) are
   handled by `landLoad` itself. Operands are read with `landRead`, which
   copies `n` bytes and advances. Values are big-endian, as the N64 stores
   them.
5. After the script:
   - every scenery actor (kinds 0x3C and 0x3E) gets its collision triangles
     ("Obj_Planes", `polysFromMesh`). An object with no triangles is warned
     about and freed;
   - a platform with no moving block (no path, spin, orbit, push, stretch,
     coupling, crumble or parent) is marked static (flag 0x20000);
   - pickups, garibs and hint-givers get their ground height (`findFloor`);
   - each garib group gets its centre and radius. Empty groups are freed.

**The "current" object.** Most platform opcodes modify the **current
platform**, the one the last 0x62 or 0x5D created. Opcodes that modify "the
last object" check `gLandLastOp` to see whether it was a platform (0x62), a
scenery actor (0x91, 0x92, 0xBC) or a vent (0xA2). Enemy opcodes act on the
last enemy created (`gNmes[gNmeCount - 1]`), puzzle opcodes on the last
puzzle, garib opcodes on the last group.

The script's keywords survive in the loader's warnings: POINTS, PARENTTAG,
TELEPORT, ORBITPAUSE, ORBITFLIP, SPINPAUSE, SPINFLIP, LOOKATHAND, LOOKATBALL,
LOOKATPOINT, GOFORWARDS, AND, OR, NUMTIMES, ANY, CONDITION, ACTION, PUZZLE.
They match the opcodes below. The names of the other opcodes are not in the
ROM. The table names them by what they do.

### The opcodes

Operand sizes are in bytes. *Plat* means the current platform.

**Scenery and level settings** (`landOpScenery`):

| op | operands | effect |
|---|---|---|
| 0x01 | pos (12) | Glover's start position (`gPlayerStart`) |
| 0x02 | kind (2), pos (12, conditional) | the ball's start. Skipped if the ball's position was saved for this level, or (kind 2) unless the slot's crystal counts match |
| 0x03 | pos (12), rot (8) | the camera's start |
| 0x91 / 0xBC | model id (4), name (8), pos (12) | a background actor ("Bkg_Actor"; 0xBC is animated, kind 0x3F) |
| 0x92 | model id (4), name (8), pos (12) | a scenery actor with collision ("Land_Actor", kind 0x3C) |
| 0x93 | rot (12) | orientation of the last scenery actor |
| 0x94 | scale (12) | scale of the last scenery actor |
| 0x97 | rgb (6), two angles (8) | a directional light ("Light", `lightAdd`) |
| 0x98 | rgb (6) | the ambient light |
| 0xA5 | enable, r, g, b (4), near (2), far (2) | fog, and the draw distance `gViewFar` |
| 0xA9 | value (4) | `gGravity` (the comment above `landOpScenery` calls this "the fade distance", but the code reads it into `gGravity`) |
| 0xBB | pos (12), hint (2) | a hint-giver ("tip", Mr Tip) with its hint number. Easy difficulty changes hint 0xE to 0x20 and drops hint 0x1F |
| 0xBD | sound, level, pitch (6) | an ambient sound (`ambSndAdd`) |
| 0xBE | 8 x s16 (16), pos (12), radius (4) | a positional ambient sound (`ambSndAddAt`) |
| 0xBF | slot (2), node key (4) | binds a camera collision sphere ("CamColSph") to a node of the last scenery actor |
| 0x8C | corner (12), size (12), dir (12), strength, falloff, on, id (16) | a wind box ("Wind") |
| 0xA0 | box (24), level, current x/z (12), id (2), then a model like 0x92 | a water body ("Water") and its surface actor ("Wtr_Actor", kind 0x3E) |
| 0x99 | texture id (4), 3 x s16, 8 x s16, parent index (2) | a backdrop layer ("Backdrop") |

**Platforms** (`landLoad`, `landOpPlat*`):

| op | handler | effect |
|---|---|---|
| 0x62 | landLoad | a new platform ("Platform") with a model (id 4, name 8): it becomes the current platform. "exitpost.ndo" gets an animation and a bigger radius |
| 0x5D | landLoad | a new platform with no model (flag 0x80) |
| 0xA6 | landOpPlatPath | Plat's position (12), raised by the lift set with 0xB7 |
| 0x79 | landOpPlatProps | Plat's scale (12); must come before the first path point |
| 0x6F | landOpPlatProps | Plat's id (2), used by `platFind`, puzzles and other scripts |
| 0x6B | landOpPlatPath | POINTS: add a path point ("Plat_Path", "Path_Point": wait (2), pos (12)); up to 20 |
| 0xA7 | landOpPlatPath | start at path point n (2) |
| 0x6C | landOpPlatPath | Plat's `maxSpeed` (4) |
| 0x6D | landOpPlatPath | the path's acceleration (4) |
| 0x5E, 0x5F | landOpPlatPath | LOOKATPOINT, GOFORWARDS: turn toward a point, or face along the path |
| 0x60, 0x61 | landOpPlatSpin | LOOKATHAND, LOOKATBALL: turn about y to face Glover or the ball |
| 0x7F | landOpPlatSpin | a constant spin: axis (2), start angle (4), speed (4) ("Plat_Spin") |
| 0x80, 0x81 | landOpPlatSpin | a spin that seeks an angle goal (axis, acceleration, limits, maximum turn, damping) |
| 0x70 | landOpPlatSpin | a swing: axis, angle, spring, and an optional motion-blur trail ("Blur") |
| 0x9F | landOpPlatSpin | a free quaternion spin (damping, acceleration, limit) |
| 0x7C / 0x7D | landOpPlatSpin | SPINPAUSE (stops round the circle) / SPINFLIP (swing back and forth); mutually exclusive |
| 0x7E | landOpPlatSpin | the spin's limit (4) |
| 0x78 | landOpPlatSpin | the spin's snap count (2) |
| 0x7B | landOpPlatMvSpn | spin coupled to the parent platform |
| 0x58, 0x59, 0x5A, 0x73, 0x74 | landOpPlatMvSpn | "Plat_MvSpn": couple this platform's turn into other platforms' motion |
| 0x71 | landOpPlatMvSpn | PARENTTAG: follow the platform with that id |
| 0x75 | landOpPlatOrbit | orbit: axis (2), centre (12) ("Plat_Orbit") |
| 0x76 / 0x77 | landOpPlatOrbit | ORBITPAUSE / ORBITFLIP |
| 0x8D | landOpPlatRow | a rope bridge: a row of "Rope_Plat" planks whose rotations are coupled (`gPlatChains`) |
| 0x90 | landOpPlatRow | a row of "Sine_Plat" platforms |
| 0x8F | landOpPlatRow | a ring of "Orbit_Plat" platforms |
| 0x67 | landOpPlatAttach | crumbles: break and fall times, weight ("Plat_Crumb") |
| 0x5B | landOpPlatAttach | pushable along the given axes, with mass, damping and max speed ("Plat_Push") |
| 0x72 | landOpPlatAttach | confines the platform's motion to a box ("Plat_Conf") |
| 0x8A / 0x8B | landOpPlatAttach | a fan / magnet ("Plat_Fan" / "Plat_Magnet"): on, direction, strength |
| 0x89 | landOpPlatAttach | TELEPORT to the platform with the target id ("Plat_Tele") |
| 0x69 | landOpPlatAttach | a catapult ("Plat_Cat", with a spin block) |
| 0x63 | landOpPlatAttach | a "rest" platform ("Plat_Rest"): the ball entering it starts `platRestSequence` |
| 0x68 / 0x9E | landOpPlatAttach | a constant push velocity (flag 0x200), with a pull for 0x9E |
| 0xA8 | landOpPlatAttach | makes Plat a **level exit**: exit reason and kind (see [architecture.md](architecture.md#leaving-a-level-levelexitrequest-and-leveltransition)) |
| 0xB5 / 0xB6 | landOpPlatAttach | a buzzer (an electric beam between two points, optionally on platforms) and its on/off times |
| 0xB3 | landOpPlatAttach | marks the last object's mesh UV-animated (node flag 0x20) |
| 0xB4 | landOpPlatAttach | the last object's `unk23` byte |
| 0xB7 | landOpPlatAttach | a height lift for following platform positions |
| 0xB8 | landOpPlatAttach | keeps the platform from being marked static after the script (the post-pass clears 0x20000 where this set it) |
| 0xB9 | landOpPlatAttach | actor flag 0x20000000 on the last object |
| 0x6E, 0x8E, 0xC7 | landOpPlatAttach | per-axis flags, flag 8 (and 0x4000), the crumble sound |
| 0xC0 | landOpPlatProps | an animation player for the platform's model ("PlatAnim") |
| 0xA4 | landOpPlatProps | floats in water (actor flag 0x200000) |
| 0x5C | landOpPlatProps | run the platform's update n times now (pre-roll its motion) |
| 0x64 | landOpPlatProps | invisible, no collision (flag 4) |
| 0x65 / 0xC8 | landOpPlatProps | destructible: burst into pieces ("Plat_Dest") / its burst sound |
| 0x9D | landOpPlatProps | affected by gravity (actor flag 1) |
| 0x66 | landOpPlatProps | the path reverses at its ends (flag 0x20) |
| 0x6A | landOpPlatProps | surface material of every triangle (the last scenery actor's `timer` if that was last) |
| 0x82 | landOpPlatProps | spiked: a "spike" record; touching it hurts |
| 0x7A | landOpPlatProps | stretch: the scale oscillates ("Plat_Str") |
| 0xC1 | landOpPlatPath | the platform's moving sound |
| 0xC2 | landOpPlatPath | the sound on arriving at the last path point |
| 0xC3, 0xC5 | landOpPlatSpin | the spin's moving and stopping sounds |
| 0xC4, 0xC6 | landOpPlatOrbit | the orbit's moving and stopping sounds |

**Enemies** (`landLoad`, [enemies.md](enemies.md)):

| op | operands | effect |
|---|---|---|
| 0x83 | type (2), group (2), x, y, z, heading (16) | `nmeCreate`. Types flagged 0x40 count toward the level's garib total (they drop one) |
| 0xA1 | box (24) | the last enemy's bounds |
| 0xBA | | the last enemy's AI flag 4 |
| 0x84 | | start the last enemy at step 0 |
| 0x9A / 0x9B / 0x9C | an instruction | append to the normal / conditional / attack program (`nmeAddNormal` / `nmeAddConditional` / `nmeAddAttack`) |

**Vents** (`landLoad`): 0xA2 creates a "Vent": type (2), sound (2),
platform id (2), position (12), direction (12). Its type picks the bullet it
fires (type 0 also starts a sound). Each 0xA3 adds an (on, off) time pair.

**Garibs and pickups** (`landOpGarib`):

| op | operands | effect |
|---|---|---|
| 0x85 | id (2), visible (2) | a new garib group ("GaribGp%d") |
| 0x86 | pos (12), kind (2), (2) | a garib in the current group. Kinds 0..3 pick its sprite (the MAD GARIBS cheat swaps kind 0's). Kind 2 does not count toward the total |
| 0x87 | kind (2), (2), (2), pos (12) | a pickup (`collectNew`). Kinds 7 and 9 are skipped |

**Puzzles** (`landOpPuzzle`):

| op | effect |
|---|---|
| 0x04 | PUZZLE: a new puzzle |
| 0x05 / 0x06 | AND / OR: all conditions needed / any one |
| 0x08 | ANY n: n conditions needed |
| 0x07 | NUMTIMES n: how often the puzzle may fire |
| 0x95 | CONDITION: type (2), then a volume (kinds 25..32) or a subject (2) and a value (2). The condition's kind is the type minus 9 |
| 0x96 | ACTION: type (2), then operands by kind. The action's kind is the type minus 0x2D |

**Cameos** (`landOpCameo`): 0xAA starts a cameo ("Cameo"), and each 0xAB adds
an instruction ("CameoInst": an op, a target, operands, then a start frame and
a length). Cameos are the level's scripted sequences. Puzzle action 36 and
level code start them (`cameoStart`), and `cameoUpdateAll`
([cameo.c](../src/game/cameo.c)) runs them. Each instruction runs from its
frame for its length. A length of -1 means "until done", and a length below
-1 means "until instruction `-length` is done". The targets are 0 for
Glover, n for enemy n-1, -1 for the camera, and other negative values for
special cases. The instructions (`cameoRunInst`):

| op | effect |
|---|---|
| 0 | play an animation on the target |
| 1 | the camera follows the target (or a point) |
| 2 | move the target toward a point at a speed. Special targets do one-off things, e.g. -6 starts the end-of-world warp |
| 3 | turn the target (or swing the camera sideways) |
| 4 | attach the target to a sphere of another actor |
| 5 | set an enemy's AI flag 0x100 |
| 6 | lightning (`gWeather`) with a thunder sound |

## Platforms

`Plat` (0x180 bytes, [platform.h](../include/platform.h)) holds two link
pairs, half-extents, `flags`, `maxSpeed`, `parent`, a pointer for each
optional behaviour block (named after its allocation tag), the `id`, the
stop flags puzzles set (`pathStop`, `spinStop`, `orbitStop`), an embedded
`Actor` `act` (kind 0x3B) and its moving sound `sfx`.

`platUpdate`, once per platform per frame ([platform.c](../src/game/platform.c)):

| block | tag | update | behaviour |
|---|---|---|---|
| planes | "Plat_Plane" | `platUpdatePlanes` | collision triangles rebuilt when stale |
| exit | (Plat+0x18) | `levelExitObjUpdate` ([game.c](../src/game/game.c)) | a level exit (opcode 0xA8) |
| water | (actor flag 0x200000) | `platWaterUpdate` | floats in water boxes |
| fan | "Plat_Fan", "Plat_Magnet" | `platFanUpdate` ([wind.c](../src/game/wind.c)) | pushes actors in a cone along its direction (the sign picks which actors) |
| crumb | "Plat_Crumb" | `platCrumbUpdate` | crumbles after `breakAt`, falls after `fallAt`, returns home after 400 frames |
| str | "Plat_Str" | `platStrUpdate` | scale oscillates between two corners |
| parent | PARENTTAG | `platFollowParent` | carried and turned with its parent chain |
| path | "Plat_Path" | `platPathUpdate` | up to 20 stops, a `wait` at each (negative: wait for a rider), acceleration capped at `maxSpeed`, reverses at the ends with flag 0x20 |
| spin | "Plat_Spin" | `platSpinUpdate`, then `platTurn` | stops round the circle (SPINPAUSE) or a swinging arc (SPINFLIP); seek and look-at goals, spring, limits, damping, banking |
| orbit | "Plat_Orbit" | `platOrbitUpdate` | circles a centre, ORBITPAUSE or ORBITFLIP |
| conf | "Plat_Conf" | `platMove` | velocity applied, ground bounce with gravity, clamped into a box |
| rest | "Plat_Rest" | `platRestUpdate` | the ball entering it starts `platRestSequence`: Glover and the ball are taken in and thrown out, and the camera moves |
| dest | "Plat_Dest" | `platsUpdate` | bursts into pieces when destroyed (flag 2) |
| push, cat, tele | "Plat_Push", "Plat_Cat", "Plat_Tele" | player and physics code | pushing, the catapult, teleporting |

After all platforms, `platChainsUpdate` couples the rope planks' rotations.
`platDestroy` frees a platform and its children.

Riding: an actor standing on a platform is moved with it by `platCarry` in
`actorUpdate` ([actors.md](actors.md#one-physics-step-actorupdate)).

**Per-level platform code.** [levplat.c](../src/game/levplat.c) holds code
that `levelCodeUpdate` calls for single levels: `atBonus` (level 0xE,
ATLANTIS BONUS) and the unnamed `func_8011AB30` (level 0x13),
`func_8011BBD0` (0x1D), `func_8011BB3C` (0x22) and `func_8011C36C` (0x27).
`levelCodeUpdate` ([levelcode.c](../src/game/levelcode.c)) also runs the
bosses (`carnivalBossUpdate`, `fearBossUpdate`, `piratesBossUpdate`,
`prehistBossUpdate`, `spaceBoss2Update`), `piratesBonusUpdate`,
`wayroomUpdate` and the level clock.

## Garibs, pickups, power-ups

**Garibs** ([collect.c](../src/game/collect.c)). A `GaribGp` holds a list of
`Garib`s, each a billboard sprite with a kind, a size and a state (0 hidden).
`garibsUpdate`:

- a released group falls and bounces;
- a live garib within reach of Glover or the ball is collected
  (`garibCollected`). Collections in quick succession build a combo
  (`gComboCount`, `gComboTimer`) scoring 10, 20, 50, 100 or 500;
- every tenth garib restores a health point, every `garibsPerLife` garibs is
  a life ([player.md](player.md#damage-and-death)), and collecting
  `gGaribTotal`, all of the level's garibs, scores 5000 and starts Glover's
  celebration.

Puzzle action 24 (`garibGpRelease`) reveals a hidden group. Killed enemies
can drop a garib into `gNmeGaribGroup` ([enemies.md](enemies.md)). What the LOCATE thought bubble points at is in
[player.md](player.md#states).

**Pickups.** A `Collect` record is a pickup in the world. Its model comes
from its kind (`gPowerUpModels`). `collectsUpdate` hands it to
`powerUpStart(kind, time)` when taken ([player.md](player.md#power-ups) has
the kinds). Puzzles can spawn pickups (action 14) and test for them
(condition 34 with the pickup's `tag`).

**Score and lives:** `scoreAdd`, `gainLife` ([collect.c](../src/game/collect.c)).

## Puzzles

A `Puzzle` ([puzzle.c](../src/game/puzzle.c)) is a condition list and an
action list. Each frame `puzzlesUpdate` tests the conditions
(`condListTest`: all of them, or `needed` of them). When they hold and the
puzzle's `repeats` is not used up, `actionsStart` loads each action's delay,
`actionsStep` counts the delays down, and `actionDo` carries out each action
when its delay reaches zero. Puzzles have 100 script variables,
`gPuzzleVars[100]`.

### Conditions (`conditionTest`)

| kind | true when |
|---|---|
| 0 | every platform with id `subject` has reached path stop `value` and stopped |
| 3 | path stop `value` reached and waiting (or, value -1, moving and close to its stop) |
| 1, 4 | the spinner is at stop `value` and stopped / pausing (1 with -1: not spinning) |
| 2, 5 | the orbiter is at stop `value`, waiting / pausing |
| 6 / 7 | Glover stands on the platform (or not, by `value`) / just stepped on or off it (value 2: and ground-pounded) |
| 8 / 9 | the ball stands on it / just arrived or left |
| 10 / 11 | any enemy stands on it / just arrived or left |
| 12..17 | as 6..11, for touching instead of standing |
| 18..21 | `gPuzzleVars[subject]` ==, !=, >, < `value`. A subject of 100 or more compares two variables |
| 22 / 23 | the platform sits at / has just arrived at its confinement bound on an axis |
| 24 | the enemies of group `subject` are all dead (or, value 0, any alive) |
| 25 | always |
| 26 / 27 | Glover inside a box / a sphere |
| 28 / 29 | the ball inside a box / a sphere |
| 30 / 31 | the camera inside a box / a sphere |
| 32 | Glover inside an upright cylinder |
| 33 | never (the platform case returns 0) |
| 34 | a pickup with tag `subject` exists (0) / does not (1); a garib group has live garibs (2) / none (3). Other values fall through to kind 18 |
| 35 | power-up `subject` running (or not) |

### Actions (`actionDo`)

| kind | effect |
|---|---|
| 0 | platform path speed (`maxSpeed`), with stop flags. With a negative target: move platform `-target` up by `value` |
| 1 | spin speed, with stop flags |
| 2 | orbit speed, with stop flags |
| 3 | send the path to stop `value` |
| 4 | the spinner's next stop |
| 5 | the spin's pause |
| 6 | the spin axis |
| 7 | switch a fan, teleport, catapult or flag on/off (by flags); also vents (flag 0x100) and buzzers (0x400) with that id |
| 8 | the platform's push velocity |
| 9 | show (and make solid) or hide/destroy the platform |
| 10 | gravity on/off for the platform |
| 11 / 12 / 13 | set / add / subtract a script variable (flag 0x80: from another variable) |
| 14 | spawn a pickup with a tag, with a burst and a flash |
| 15 | bring the enemies of a group to life at a position |
| 16 | set the platform's velocity |
| 17 | a fixed camera shot of the platform (`camFixedShot`) |
| 18, 19 | a fixed camera shot of a point (19 stores the camera position, 18 uses it) |
| 20 / 21 | camera distance / height |
| 22 | jump a group's enemies to program step `value` |
| 23 | switch wind boxes with that id |
| 24 | release a garib group (`garibGpRelease`) |
| 25, 26, 27, 28, 29, 31, 32 | camera actions: base height, wanted distance, angle modes, glide to a point |
| 33 | set a water body's target level |
| 34 | screen shake (`quakeStart`) |
| 35 | set `gGravity` |
| 36 | start a cameo |
| 37 | the platform's path direction |
| 38 | give the ball back its collision and gravity |
| 39 | start or stop an ambient sound, or play a sound at a point |
| 40 | change the first backdrop's texture |
| 41 | fog colour and distances |
| 42 | add to the score |

Camera actions (`actionHasCamAction`) wait while a camera turn is in
progress.

## Wind, spikes, vents, buzzers, hint-givers

- **Wind** ([wind.c](../src/game/wind.c)): an axis-aligned box with a
  direction, a strength and an `on` switch. `windUpdate` spawns streak
  particles and pushes every actor with flag 0x800 inside the box, scaled by
  its mass. Puzzle action 23 switches it. Fans and magnets on platforms
  (`platFanUpdate`) are the platform-borne version.
- **Spikes** ([spike.c](../src/game/spike.c)): a spiked platform (opcode
  0x82). `spikesUpdate` damages Glover within reach of it when he moves
  faster than 1.6 or is in the air, destroys the ball, and kills enemies of
  type 0x1C. The reach (`gSpikeReach`) is 20, or 15 in level 0x22.
- **Vents** ([worldobj.c](../src/game/worldobj.c)): fire bullets of the vent's
  type ([enemies.md](enemies.md#bullets)) on an on/off cycle (`ventUpdate`).
  Type 8 emits particles instead.
- **Buzzers** (worldobj.c): an electric beam between two points, optionally
  riding platforms, on an on/off cycle. It hurts Glover and the ball
  (`buzzerUpdate`, `actorTouchesSegment`).
- **Hint-givers** (worldobj.c): Mr Tip. `tipsUpdate` bobs the sprite and
  opens the hint when Glover is within 20 and presses B. `tipPanelUpdate`
  prints the hint's lines (`TipLine` tables in
  [messages.c](../src/game/messages.c), one per language). Two hints open on
  their own (in HUB 1 during its cameo, and in the ASSAULT COURSE).
- **Others** (worldobj.c): `quakeStart`/`quakeStartAt` (screen shake),
  `blastAt` (an explosion's push and damage), `blurStart`/`blurAddSeg`
  (motion-blur ribbons), `weatherSet`/`weatherUpdate` (rain, snow and
  lightning; `stNewLevel` sets it for levels 0x19, 0x1C, 0x1E, 0x20).

## Open questions

- The meaning of several platform opcodes' operands (0x58..0x5A, 0x73, 0x74
  "Plat_MvSpn"; 0x6E; 0x8E; 0xB4; 0xB8) and of `Plat` members +0x18 (exit
  reason, partly), +0x5C, +0x68, +0x70, +0x74.
- `func_80182EB4`/`func_80182F0C` set every triangle's material byte from
  the actor's `timer`. Why is not shown.
- The level-specific functions of levplat.c (other than `atBonus`) are
  unnamed. What each does in its level is level knowledge the code alone
  does not give.
- `PlatMvSpn`, `PlatCat`, `PlatStr` and `Weather` members.
- The cameo instructions' special negative targets (-2 .. -7) are one-offs
  for particular scenes. Which scene uses which is not established.
- `D_801EFCF8`/`D_801EFCFC`: the ball-checkpoint state.
- Opcode 0x02 reads the ball's 12-byte position only when it is going to use
  it (`landOpScenery`). When it skips, those bytes are not consumed, so either
  the scripts never reach that branch with a position following, or the
  format differs from what the code suggests. Not checked against the
  extracted scripts.
