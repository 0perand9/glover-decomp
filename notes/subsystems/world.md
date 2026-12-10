# The world subsystem

Phase 2 of the naming pass (notes/NAMING.md). Names and their evidence are in
notes/names/world.tsv; this note says how the pieces fit together. Files:
landload.c (level script loader), platform.c (platforms),
levplat.c (per-level platform code), wind.c (wind, fans),
collect.c (garibs, pickups, power-ups, score), spike.c (spikes),
puzzle.c (puzzles), worldobj.c (hints, vents, buzzers, shake, blast,
trails, weather).

## Shape

Every kind of world object is a record the loader `jalloc`s under a tag
("Platform", "Garib", "Wind", ...) and links into a registry of its own: a
global list head that is a whole sentinel record plus a count (`gPlatList`,
`gGaribGpList`, `gCollectList`, `gWindList`, `gSpikeList`, `gPuzzleList`,
`gTipList`, `gVentList`, `gBuzzerList`, `gBlurList`), each with its own
`xxxListInit` / `xxxAdd` (some also `Remove`, `FindNext` by id). The list
inits run from flow's level setup (game.c) before the loader; the
per-frame updates run from levelUpdate; freeing is flow's.

## Life cycle of a level

1. flow calls the `*ListInit`s, then `landLoad(level)`.
2. `landLoad` (prints "Parsing landscape file %s") gets the level's script
   (func_80152498), clears the rope table and the pickups, and reads 16-bit
   opcodes until 0x7D00, offering each to the handlers in turn:
   `landOpScenery` (sounds, tips, lights, starts, fog, camera spheres, land
   and background actors, wind, water, backdrop), `landOpCameo`,
   `landOpPuzzle`, `landOpGarib`, and the platform handlers
   `landOpPlatMvSpn`, `landOpPlatAttach`, `landOpPlatOrbit`, `landOpPlatSpin`,
   `landOpPlatPath`, `landOpPlatProps`, `landOpPlatRow`; ops it handles itself
   are 0x62/0x5D (a "Platform", which becomes the *current platform* every
   platform op works on), 0xA2/0xA3 ("Vent"), 0x83/0xA1/0xBA/0x84/0x9A..0x9C
   (enemies, handed to code_80191120/code_80197360). Reads go through
   `landRead` (memcpy and advance). `gLandLastOp` remembers what kind of
   object the last one was (platform / land actor / vent) for the ops that
   modify "the last object". The script's warnings name its keywords:
   POINTS, PARENTTAG, TELEPORT, ORBITPAUSE/ORBITFLIP, SPINPAUSE/SPINFLIP,
   LOOKATHAND/LOOKATBALL/LOOKATPOINT/GOFORWARDS, AND/OR/NUMTIMES/ANY,
   CONDITION, ACTION, PUZZLE. landload.c's `enum LandOp` names the opcodes.
   Op 0xA9 is the level's gravity (read into gGravity), not a fade distance.

   **Op 0x02 (the ball's start) skips its position sometimes, and that is
   harmless in the shipped scripts** (checked 2026-12-10). It reads a kind,
   then the 12-byte position only if gSavedBallLevel is not this level and
   (kind != 2 or the save slot's unk12 == unk13). The skip does happen:
   gSavedBallLevel is set to the hub levels, the cave (8) and the wayroom
   (0x2A) when the ball is left there, and every one of those scripts has op
   0x02 (HUB2..7, CAVE, WAYROOM with kind 2). Walking all 48 scripts in
   assets_dump/rom_files/landscapes/ with the operand sizes landload.c and
   NMEInitInstruction read (normal paths) reaches LAND_OP_END in every one,
   and in all 22 uses of op 0x02 none of the six halfwords of the position is
   an opcode any handler knows (the (0, -5000, 0) of the hubs is 0000 0000
   C59C 4000 0000 0000). An unknown opcode reads nothing, so the walk is back
   in step at the next real opcode. A script with a position whose words
   happen to be an opcode would break; none does.
3. After the script: actors get their collision planes ("Obj_Planes"), a
   platform with no moving block gets flag 0x20000 (static), pickups, garibs
   and tips get their ground height and plane (func_8015B524), each garib
   group its centre and radius (empty groups are freed).
4. Per frame (levelUpdate order): `platRestSequence`, `collectiblesUpdate`
   (garibsUpdate + collectsUpdate), `spikesUpdate`, `puzzlesUpdate`,
   `windUpdate`, `platsUpdate`, `buzzersUpdate`, `tipsUpdate`; later
   `ventsUpdate`, `quakeUpdate`, `blursUpdate`; per-level code from
   func_8012C5E0 (`atBonus` for level 0xE, func_8011AB30 for 0x13, ...).
   `blursDraw` is called from the draw pass.

## Platforms

`Plat` (0x180, "Platform", also "Rope_Plat"/"Sine_Plat"/"Orbit_Plat"/"Plat"):
two links, `halfExt`, `flags`, `maxSpeed`, `parent`, fourteen optional
blocks named by their allocation tags, `id` (script op 0x6F; `platFind` /
`platFindNext`), the stop flags the puzzles set (`pathStop`, `spinStop`,
`orbitStop`), an embedded Actor `act` (position act.unk34, velocity act.unk58,
speed act.unk74, orientation act.unk9C, scale act.unkBC, planes act.unkE0)
and its moving sound `sfx`.

`platUpdate`, once per platform per frame, in order:

| block | tag | update | behaviour |
|---|---|---|---|
| planes | "Plat_Plane" | platUpdatePlanes | collision triangles rebuilt when stale (`planesFrame`) |
| - | - | func_801246AC (flow) | when Plat+0x18 is set (script op 0xA8) |
| water | - | platWaterUpdate | act flag 0x200000 (op 0xA4): floats in "Water" boxes |
| fan | "Plat_Fan"/"Plat_Magnet" | platFanUpdate | pushes actors inside a cone along `dir` (the sign picks which actors) |
| crumb | "Plat_Crumb" | platCrumbUpdate | crumbles after `breakAt`, falls after `fallAt`, returns `home` after 400 frames |
| str | "Plat_Str" | platStrUpdate | scale oscillates between two corners |
| parent | PARENTTAG | platFollowParent | carried and turned with its parent chain |
| path | "Plat_Path" + "Path_Point" | platPathUpdate | up to 20 stops, `wait` at each (negative: wait for a rider), `accel` capped at `maxSpeed`, reverses at the ends with flag 0x20 |
| spin | "Plat_Spin" | platSpinUpdate | stops round the circle (SPINPAUSE) or a swinging arc (SPINFLIP) |
| orbit | "Plat_Orbit" | platOrbitUpdate | circles a centre, ORBITPAUSE stops or ORBITFLIP arc |
| conf | "Plat_Conf" | platMove | velocity applied, ground bounce (act flag 1), clamped into a box |
| spin (2) | "Plat_Spin" | platTurn | seek/look-at goals, spring, limits, damping, bank; "Plat_MvSpn" couples the turn into other platforms' velocity or spin |
| rest | "Plat_Rest" | platRestUpdate | the ball entering it starts `platRestSequence` (player and ball taken in and thrown out, camera moved) |
| dest | "Plat_Dest" | platsUpdate | burst of `pieces` with a `model` and `burstSfx` when the platform is destroyed (flag 2) |
| push, cat, tele | "Plat_Push", "Plat_Cat", "Plat_Tele" | player/physics code | not run here |
| blur | "Blur" (0x580) | platTurn feeds a trail | the spin's motion blur |

After every platform, `platChainsUpdate` couples the rope planks' rotations
(`gPlatChains`, filled by op 0x8D). `platDestroy` frees a platform and its
children.

## Garibs, pickups, power-ups

- `GaribGp` ("GaribGp%d", 0xD8): an inner list of `Garib`s ("Garib", 0xB0,
  each a sprite `spr`), `centre`, `radius`, `held`, `id`. `garibsUpdate`: a
  released group falls and bounces; a live garib within range of the player
  or the ball is collected (combo `gComboCount`/`gComboTimer`, score
  10/20/50/100/500, `garibCollected`). `garibGpRelease` (puzzle action 24)
  reveals a group. `gGaribTotal` is the level's garib count; reaching it
  scores 5000 and starts the player's celebration.
- `Collect` ("Collect", 0x100): a power-up pickup (model by `kind` from
  `gPowerUpModels`: "rblades.ndo".."vanish.ndo"), taken in `collectsUpdate`
  and applied by `powerUpStart(kind, time)`; fifteen timers in
  D_80290188[5..19] run down to `powerUpEnd`. Kinds 7..12 change the ball's
  kind, 0..2 the carried model, 13/14 the ball partner's.
- `scoreAdd`, `gainLife`: score and lives (D_80290188[0] score, [1] garibs,
  [2] lives, [3]).

## Puzzles

A `Puzzle` ("Puzzle", 0x50) holds a `CondList` of `Condition`s ("Condition",
0x10: kind, subject, value, and a "CamCond" volume for kinds 25..32) and an
`ActionList` of `Action`s ("Action", 0x28: timer, delay, kind, target,
value, args, flags, and a "CamAction" for the camera kinds).
`puzzlesUpdate`: when `condListTest` holds (all conditions, or `needed` of
them) and `repeats` is not 0, `actionsStart` loads each action's countdown;
`actionsStep` counts them down and `actionDo` carries each out at zero.
`conditionTest` covers script variables (`gPuzzleVars`, 100 words), enemy
groups, the player/ball/camera in a box/sphere/cylinder, pickups, garibs,
power-ups, and platform states (path stop reached, spin/orbit stop, who
stands on it, position against its `conf` bounds). Actions drive platforms
(speed, stop flags, flags, velocity), the camera, variables, fog, score,
enemies, vents/buzzers, winds, garib release and pickups.

## Other records (worldobj.c and neighbours)

- `Tip` ("tip"): hint-givers; `tipsUpdate` opens one when the player is near
  with the button down, `tipPanelUpdate` prints the hint's `TipLine`s.
- `VentNode` ("Vent", 0x70): fires bullets (func_801AA5BC) on an on/off cycle.
- `BuzzerNode` ("Buzzer", 0x80): an electric beam between two points
  (optionally riding platforms) on an on/off cycle; hurts the player/ball.
- `Quake` (`gQuake`): screen shake; `quakeStart`, `quakeStartAt`.
- `blastAt`: an explosion's push and damage.
- `BlurTrail` ("Blur", 0x578): motion-blur ribbons (`blurStart`,
  `blurAddSeg`, `blurDraw`).
- `Weather` (`gWeather`): drops and lightning (`weatherSet`, `weatherUpdate`).
- `Wind` ("Wind"): boxes pushing actors along `dir` (`windUpdate`).
- `Spike` ("spike"): makes a platform hurt (`spikesUpdate`).

## Open / for other owners

- The loader's local views `Vent` and `Buzzer` (landload.c) are the
  shared VentNode/BuzzerNode; the local names hold the ROM's words and a
  rename would rewrite the allocation strings (rename.py substitutes inside
  string literals), so the shared types got `...Node`. Replacing the local
  views with the shared types is a type change, not a rename. `Unk12` there
  is enemies' NmeType.
- After the merge of main: the loader's local `Water` (same layout) was
  replaced by render's shared water record, objcheck identical, and that
  record took the ROM's tag `Water` (render.tsv's NodeJ row and its member
  rows now say Water, so the chain does not leave a row matching nothing).
  The local `Cameo` view was replaced by flow's `Seq` (the store into it is
  `insts[count] = (CameoInst *)inst`, objcheck identical).
- `Blur` (0x580, the loader's) and `BlurTrail` (0x578) are not reconciled.
- OWNERS.md lists PlatPath, PlatDest, PlatStr, PlatMvSpn, PlatConf, PlatPush,
  PlatCat, Stop and CamAction as "core, unused in game code" (owners.py sees
  them only through members). They are platform/puzzle blocks; this table
  named members of PlatPath, Stop, PlatDest, PlatPush, PlatConf.
- Refactor step 2 (2026-12-10, feat/clean-world): file-local functions and
  data are `static`; PLAT_FLAG_* / PLAT_STOP_* (platform.h), enum LandOp
  (landload.c), enum CondKind / ActionKind and ACTION_FLAG_* (puzzle.h),
  enum GaribState / GaribKind / PowerUpKind (collect.h); matching notes in
  notes/matching/<file>.md. The names that would reach other owners' files
  are REQUESTED rows at the end of notes/names/world.tsv, with their
  evidence: levplat.c's functions (carnivalBonusUpdate 0x13,
  prehistBonusUpdate 0x1D, fearBonusUpdate 0x22, spBtweenUpdate 0x27, from
  game.c's level table; ballCamModeEnter/Exit), gCarnivalShots/Hits,
  gLastGaribTotal (D_80299394), Plat +0x18 exitKind, +0x5C carry, +0x68 pull,
  +0x70 bounce, +0x74 bounceAxes, PlatCat's members, PlatMvSpn's vel/standId/
  velBias, Weather's timer/flash/alphas/velocities.
- Still not named: D_801EFCF8/D_801EFCFC (ball checkpoint state, mostly
  flow's use); PlatCat.unk16 (only stored); Plat flag 8; opcodes 0x80, 0x81,
  0xB3, 0xB4, 0xBA; action kinds 27, 29, 30, 31, 32, 38.
