# Glover: controls, states, damage, power-ups

Glover is a magic glove. It walks, jumps, double-jumps, crawls and climbs
ledges, and it moves the ball by carrying it, dribbling it, rolling it,
standing on it and throwing it. This document covers the input path, the
player record, the state machine that does all of that, damage and death,
and power-ups.

Main sources: [`../src/game/input.c`](../src/game/input.c) (controllers, demo
recording and playback, `playerControls`),
[`../src/game/player.c`](../src/game/player.c) (the player: the largest file
in the game), [`../include/player.h`](../include/player.h),
[`../include/input.h`](../include/input.h). Power-ups are in
[`../src/game/collect.c`](../src/game/collect.c). Notes:
[`../notes/subsystems/player.md`](../notes/subsystems/player.md).

## Input

Every frame the controller thread ([main.c](../src/game/main.c)) reads the
pads and runs `padRead(gPadPort)` ([input.c](../src/game/input.c)). During
demo playback (`gDemoMode == 2`) it runs `padReadDemo` instead.
`gPadPort` is the port `padInit` found.

`gPads[5]` holds one `Pad` per port (record 4 is read by the debug keys).
For the stick a `Pad` keeps `stickX`/`stickY` with a dead zone of 5 and a
clamp of 0x4F, the magnitude and angle and their recent history. For each of
the 14 buttons (`PAD_A`, `PAD_B`, `PAD_Z`, `PAD_START`, `PAD_L`, `PAD_R`,
the D-pad, the four C buttons) it keeps `down`, `pressed` (this frame),
`stateFrames` (frames in the current state), `sincePressed`, and `ignore`
(swallow the button until it is released).

**Demos.** The attract mode and the in-game demos replay recorded pad input.
A record ("reckey") is a list of (frame, buttons) pairs. Recording
(`gDemoMode == 1`) is the tail of `padRead`, and `debugControls`
([debug.c](../src/game/debug.c)) writes the record to the PC host. The 44
recordings in the ROM are under `reckeys/` in the asset dump
([assets.md](assets.md)), loaded by `loadRecord`.

`playerLockInput(n)` holds the pad idle for `n` frames. Eight files use it
during cutscenes and scripted moments.

### The controls in a level

| input | effect | where |
|---|---|---|
| stick | walk, turned into a heading and a push depending on the state. With the ball it pushes or rolls the ball | `playerControls` ([input.c](../src/game/input.c)) |
| A | jump. Holding A for frames 1..4 of the jump adds height, and a second press in the air is the double jump. Climbs up from a ledge | states AIR, LEDGE_CLIMB, EDGE_CLIMB |
| B | take the ball when it is near (TAKE_BALL). Held with no ball in reach, a thought bubble points at the ball (LOCATE). With the ball, B and A start the throw and bounce states | states 34, 42, 4/11, 5/6, 14 |
| Z | crouch (held 4 frames), crawl (stick while crouched), ground pound in the air, let go of a ledge or a ridden object | states CROUCH, CRAWL, POUND, LEDGE_DROP, RIDE |
| L | stand on the ball (ON_BALL) | state 20 |
| R | cast the current potion (CAST) | state 32 |
| C-up | the look-around view (`lookViewEnter`). C-down, C-up, A, B or Z leave it | `playerControls` |
| C-left / C-right | swing the camera | `camSwing` ([camera.c](../src/game/camera.c)) |
| C-down | cycle the camera distance (three settings) unless a script has locked it | `camUpdate` |
| Start | pause | `playerControls`, then `pauseMenuUpdate` ([game.c](../src/game/game.c)) |
| C buttons in the pause menu | enter a cheat code | `cheatEnterUpdate` ([cheat.c](../src/game/cheat.c), [frontend.md](frontend.md#cheats)) |

`gControlMode` gates most voluntary actions: 0 is the look-around view, 1 is
normal, and 2 is a mode where the camera follows the ball and the player is
hidden (set by per-level platform code in [levplat.c](../src/game/levplat.c)).

## The player record

| global | type | what |
|---|---|---|
| `gPlayerActor` | `Actor` | Glover's actor. `stats->state` and `stats->prevState` hold the state machine |
| `gPlayer` | `Player` (0x5AC, [player.h](../include/player.h)) | the player's own state: `stateLock`, `stateFrames`, `lastState`, `gait`, `inputLock`, `deathTimer`, `idleFrames`, `fallFrames`, `airJumpUsed`, `contactFrames`. It embeds five actors: `unk030`, `probe` (ledge and wall feelers) and three companion models at +0x1F8, +0x2DC, +0x3C0 (the power-up models). It also holds the catapult, a ridden object (`ridden`), `otherGlove`, the footprint, the thought bubble and two sound slots |
| `gPlayerStats[25]` | `s32` | the run's counters, below |
| `gPlayerStateTable[45][45]` | `u8` | which state may follow which |

`gPlayerStats` (indices from [player.h](../include/player.h) and their
users):

| index | meaning |
|---|---|
| 0 | score (`scoreAdd`) |
| 1 | garibs collected this level |
| 2 | lives (`PSTAT_LIVES`) |
| 3 | health, 0..3 (`PSTAT_HEALTH`) |
| 5 + k | timer of power-up k (k = 0..14), below |
| 21 | invulnerability frames after a hit (`PSTAT_HURT_FRAMES`, 0x3C) |
| 22 | the potion R casts (`PSTAT_POTION`, 15 = none) |
| 23, 24 | the potion being cast (`PSTAT_CAST`) |

## Life cycle

- **Level load:** `levelSetup` ([game.c](../src/game/game.c)) calls
  `playerInit(1)`, which binds the glove's textures and constants, zeroes
  `gPlayer` and rebuilds its actors. In level 0x28 (SPACE BOSS 1) the player
  becomes a robot ("bot_foot_R" ...) in state 0x29.
- **Each frame** (`levelUpdate`): `playerControls`, then `physicsLateUpdate`
  and `ballUpdate`, then `playerUpdate` ([player.c](../src/game/player.c)):

  1. footprints, leaning and fall handling, sound slots;
  2. the hurt flicker, and the death countdown (`deathTimer` → `playerLoseLife`);
  3. the other glove's shape change (`playerGloveChangeUpdate`), the catapult
     (`playerCatapultUpdate`), whatever the platform underneath drives
     (`func_801748D0`);
  4. **`playerStateUpdate`**, the current state's body;
  5. companions (`playerCompanionsUpdate`) and orientation;
  6. **the transition walk:** while `stateLock` is 0, `playerUpdate` scans the
     current state's row of `gPlayerStateTable` from column 0 upwards and
     enters the first state `j` for which the table allows it and
     `playerCanEnterState(j)` is true, via `playerSetState(j)`. Lower state
     numbers therefore have priority;
  7. counters (`idleFrames`, `stateFrames`) and the per-frame speeds as
     power-ups change them.

## The state machine

Three functions make it up, all in [player.c](../src/game/player.c):

| function | job |
|---|---|
| `playerCanEnterState(s)` | the condition for entering `s`: buttons, contact, speed, probes |
| `playerSetState(s)` | entering `s`: animation clips, collision size (`playerScaleSize`), velocities, sounds, `stateFrames = 0`, possibly `stateLock`. Fifteen files call it |
| `playerStateUpdate()` | the body of the current state, every frame. At 7,731 instructions it is the largest function in the ROM (it was `func_8016A058` in older notes) |

Some code stores the state directly instead of calling `playerSetState`,
which skips the entry. For example, `gPlayerActor.stats->state = 2` means
"falling", while `playerSetState(2)` is a jump.

### States

The named states are `PLAYER_STATE_*` in
[`../include/player.h`](../include/player.h):

| # | name | entered when | what it does |
|---|---|---|---|
| 0 | IDLE | stick released, on the ground, speed < 0.3 | idle clip. Fidgets after 400 idle frames |
| 1 | WALK | stick past 5 on the ground | gait (-1/0/1/2) by speed picks the clip. Footsteps (`playerFootsteps`) |
| 2 | AIR | A on the ground (via `playerSetState`) | jump; holding A in frames 1..4 adds height; a second A while `airJumpUsed` is 0 is the double jump. A long fall stores 2 directly |
| 3 | BALL | the ball is close in height | Glover has the ball (`gBall.owner`), the stick pushes it, Glover's contacts copy the ball's |
| 7 | SKID | the stick turned more than 2.5 rad at speed > 3, or a slippery surface | skid clip, sound, dust for four frames |
| 8 | CROUCH | Z held for 4 frames on the ground | small collision size, speed * 0.8 per frame |
| 10 | CROUCH_END | Z released | normal size again, a small hop |
| 17 | LAND | contact after two or more frames in the air | landing clip, footstep. On a bouncy platform it goes straight back to AIR |
| 18 | POUND | Z in the air while falling slower than -9 | held still for 3 frames, then falls at -14 |
| 19 | POUND_LAND | contact from POUND | sound, dust and `playerMakeFootprint`, whose blast throws the ball up and hits enemies |
| 20 | ON_BALL | L while holding the ball | standing on the ball. The stick rolls it (the direction depends on the save slot's setting); falls off to WALK |
| 21 | CRAWL | stick while crouched for 5+ frames | moves only between animation frames 270 and 280 |
| 23 | EDGE_CLIMB | A or the stick from EDGE_HANG | climbs back up |
| 24 | EDGE_HANG | a slow walk (or a skid) onto an edge with a drop of 30 or more (`playerFindEdge`) | turned round and held at the edge |
| 25 | LEDGE_GRAB | in the air, the probe 18 ahead finds a floor 0..12 below it | pulled to the ledge point |
| 26 | LEDGE_CLIMB | A or the stick from LEDGE_GRAB | up onto the ledge |
| 27 | LEDGE_DROP | Z or the stick from EDGE_HANG or LEDGE_GRAB | pushed off by 4 |
| 28 | HURT | `playerDamage`, `playerDie` | knock-back. `stateLock` 2003 (2000 means "until landing") |
| 29 | PUSH | walking against a wall for more than 3 frames | shares WALK's body and follows the steepest plane |
| 32 | CAST | R with a potion | a clip and two lights on entry. The potion's projectiles fire at frame 8 or 10. Potion 15 becomes state 0x29 or 0x2A |
| 34 | TAKE_BALL | B with the ball within 40 (`playerCanTakeBall`) | moved onto the ball, then BALL |
| 35 | SLIDE | landing on a slope steeper than its surface allows (`playerCheckSlide`) | slides down the plane, with dust |
| 36 | RIDE | entered by other files | on the back of `gPlayerActor.owner` (`playerRideUpdate`). A hops, Z lets go (`playerLetGoRide`) |
| 42 | LOCATE | B held with no ball to take | `playerThoughtBubble`: the bubble points at the ball, or at the nearest garib or flagged enemy |

States without names yet (bodies read, meaning in game not certain):

| # | what the code does |
|---|---|
| 4, 11 | B held then released with the ball: 11 aims (the stick turns the heading), 4 lets the ball go (`func_8017541C`) |
| 5, 6 | the same with A: 6 shares 16's body and uses `func_801754C0` |
| 9 | Z with the ball: probes ahead, pushes the ball or Glover. Also entered when the ball takes a hit while Glover holds it (`ballHit`) |
| 12, 13, 15, 16 | around bouncing the ball |
| 14 | sets the ball's upward speed and repeats on A/B (dribbling) |
| 22 | Z tapped on the ground: a forward lunge with a hop at frame 4 |
| 30 | A tapped with the ball: the ball thrown up |
| 31 | the ball in reach (`playerBallInReach`) |
| 33 | pitch turned by pi, A rises, speed clamped (possibly swimming) |
| 37, 38, 39, 44 | the "other glove": 37 standing, 38 a hop on A, 39 on B, 44 (Z) sends out a bullet that drags enemies and garibs back |
| 40 | rides an enemy by its sphere |
| 41 | the robot of level 0x28 |
| 43 | unknown |

### Transitions

`gPlayerStateTable[from][to]` ([player.c](../src/game/player.c)), read
row by row. The automatic walk tries the targets left to right. States also
change outside this table: state bodies, damage, power-ups and other files
call `playerSetState` directly.

| from | may go to (in the walk's order) |
|---|---|
| 0 IDLE | 1 WALK, 2 AIR, 3 BALL, 7 SKID, 8 CROUCH, 20 ON_BALL, 22, 24 EDGE_HANG, 25 LEDGE_GRAB, 29 PUSH, 31, 32 CAST, 34 TAKE_BALL, 42 LOCATE |
| 1 WALK | 0 IDLE, 2 AIR, 3 BALL, 7 SKID, 8 CROUCH, 20 ON_BALL, 22, 24 EDGE_HANG, 25 LEDGE_GRAB, 29 PUSH, 31, 32 CAST, 42 LOCATE |
| 2 AIR | 3 BALL, 17 LAND, 18 POUND, 20 ON_BALL, 24 EDGE_HANG, 25 LEDGE_GRAB, 31, 32 CAST, 42 LOCATE |
| 3 BALL | 5, 9, 11, 14, 30 |
| 4 | 17 LAND, 20 ON_BALL |
| 5 | 6 |
| 6 | 1 WALK, 3 BALL |
| 7 SKID | 0 IDLE, 1 WALK, 2 AIR, 3 BALL, 8 CROUCH, 13, 22, 24 EDGE_HANG, 31, 42 LOCATE |
| 8 CROUCH | 10 CROUCH_END, 21 CRAWL |
| 9 | 17 LAND |
| 10 CROUCH_END | 0 IDLE, 1 WALK |
| 11 | 4 |
| 12 | 3 BALL |
| 13 | 0 IDLE, 1 WALK, 7 SKID, 20 ON_BALL |
| 14 | 9, 11, 15, 16 |
| 15 | 3 BALL |
| 16 | 17 LAND |
| 17 LAND | 0 IDLE, 1 WALK, 2 AIR, 20 ON_BALL, 25 LEDGE_GRAB |
| 18 POUND | 2 AIR, 19 POUND_LAND |
| 19 POUND_LAND | 0 IDLE, 1 WALK, 20 ON_BALL |
| 20 ON_BALL | 2 AIR |
| 21 CRAWL | 8 CROUCH, 10 CROUCH_END |
| 22 | 0 IDLE, 1 WALK |
| 23 EDGE_CLIMB | 0 IDLE, 1 WALK |
| 24 EDGE_HANG | 23 EDGE_CLIMB, 27 LEDGE_DROP |
| 25 LEDGE_GRAB | 26 LEDGE_CLIMB, 27 LEDGE_DROP |
| 26 LEDGE_CLIMB | 0 IDLE, 1 WALK |
| 27 LEDGE_DROP | 0 IDLE, 1 WALK, 17 LAND |
| 28 HURT | 0 IDLE, 1 WALK, 17 LAND |
| 29 PUSH | 0 IDLE, 1 WALK, 2 AIR, 3 BALL, 8 CROUCH, 20 ON_BALL, 22 |
| 30 | 0 IDLE, 1 WALK |
| 32 CAST | 0 IDLE, 1 WALK |
| 34 TAKE_BALL | 3 BALL |
| 35 SLIDE | 0 IDLE, 1 WALK, 25 LEDGE_GRAB |
| 37 | 38, 39, 44 |
| 38 | 37 |
| 39 | 37, 38 |
| 41 | 0 IDLE, 1 WALK |
| 42 LOCATE | 3 BALL, 20 ON_BALL, 31, 34 TAKE_BALL |
| 31, 33, 36, 40, 43, 44 | nothing: these are left only by code |

```mermaid
stateDiagram-v2
    IDLE --> WALK
    WALK --> IDLE
    IDLE --> AIR: A
    WALK --> AIR: A
    AIR --> LAND
    AIR --> POUND: Z
    POUND --> POUND_LAND
    AIR --> LEDGE_GRAB
    LEDGE_GRAB --> LEDGE_CLIMB: A / stick
    LEDGE_GRAB --> LEDGE_DROP: Z
    WALK --> EDGE_HANG
    EDGE_HANG --> EDGE_CLIMB
    WALK --> CROUCH: Z
    CROUCH --> CRAWL: stick
    CROUCH --> CROUCH_END: Z released
    IDLE --> TAKE_BALL: B
    TAKE_BALL --> BALL
    BALL --> ON_BALL: L
    IDLE --> LOCATE: B held
    IDLE --> CAST: R
```

## Damage and death

- `playerDamage(kind, amount)` ([player.c](../src/game/player.c)) is called
  by enemies, bullets, spikes, buzzers and level code. It first ends
  power-up 6. It does nothing in control mode 2, while a death is counting
  down, or while the invulnerability counter (`gPlayerStats[21]`) runs. If Glover is in its "other glove" shape (`gPlayer.otherGlove`), the shape
  is restored and Glover dies at once. Otherwise it takes health (none with the INFINITE
  ENERGY cheat, bit 6 of `gCheatsOn`), locks input for 0x14 frames and
  knocks Glover back into HURT. The player flickers while
  `gPlayerStats[21]` counts down.
- At 0 health `playerDie(kind)` enters HURT with `deathTimer = 0x50`. When
  that runs out, `playerLoseLife` takes a life (none with INFINITE LIVES, bit
  3) and refills health to 3. When the lives go below 0 it sets
  `gGameOverTick` and freezes the world, and `gameOverUpdate`
  ([game.c](../src/game/game.c)) runs the game over. On a bonus level, losing
  a life is not counted: the level just ends (exit 5).
- Losing the ball also costs a life: `ballDestroy` starts
  `gBallState.lostTimer` ([actors.md](actors.md#the-ball)).
- Every tenth garib restores one health point (`garibCollected`,
  [collect.c](../src/game/collect.c)).
- Extra lives: `gainLife` every `garibsPerLife` garibs and every time the
  score crosses a multiple of `scorePerLife` (`scoreAdd`). Both come from
  `gDifficulties` by the slot's difficulty (easy 40 garibs / 5000 points,
  normal 50 / 10000, the third entry 60 / 15000). Starting lives are 10, 5
  and 3 ([game.c](../src/game/game.c)).

## Power-ups

Pickups (`Collect` records, [world.md](world.md#garibs-pickups-power-ups))
call `powerUpStart(kind, time)` ([collect.c](../src/game/collect.c)). The
timer is `gPlayerStats[5 + kind]`, a pickup taken while one runs adds time,
and `powerUpEnd(kind)` undoes it. The model names come from
`gPowerUpModels` ([landload.c](../src/game/landload.c)). The cheat column is
from the cheat table ([frontend.md](frontend.md#cheats)).

| kind | model | what the code does | cheat |
|---|---|---|---|
| 0 | rblades.ndo | a potion: `gPlayerStats[22] = 0`, ends kinds 1, 2 | |
| 1 | death.ndo | potion 1 (cast with R); model on the companion actor | DEATH SPELL |
| 2 | frogspell.ndo | potion 2 | FROG SPELL |
| 3 | sticky.ndo | swaps Glover's textures and sets actor flags 0xC000 | |
| 4 | hercules.ndo | mass 18, a bigger collision size | HERCULES |
| 5 | fast.ndo | `accel` and `moveSpeed` 10 (from 5 and 7) | SPEEDUP |
| 6 | blades.ndo | ends 3, 4, 5, enters state 0x21, accel * 0.2, a flat model under Glover | |
| 7..12 | bowling.ndo, power.ndo, bearing.ndo, beach.ndo, (none), (none) | the ball becomes kind 1..6. 11 grows the ball (`growth`) instead when it is not grown yet | POWERBALL (8) |
| 13 | boomer.ndo | a model that circles the ball; the ball is released from any enemy | BOOMERANG BALL |
| 14 | vanish.ndo | as 13, with its own effect on ending | VANISH BALL |

`powerUpStart(-1, ...)` ends kinds 7..12. Which in-game names the kinds
other than those matched by a cheat correspond to is not established by
the code.

## Open questions

- The meaning of states 4..6, 9, 11..16, 22, 30, 31, 33 and 37..44 in game
  terms.
- Most of `Player` between +0x02 and +0x28, +0x4A4..+0x544 and
  +0x55C..+0x572.
- `func_80173F6C` (sets state 2 and unties the player from its owner after a
  delay; called by enemies), `func_801748D0`, `func_8017541C`,
  `func_801754C0`, `func_80175560`, `func_80176C3C`, `func_80177888`,
  `func_80177910`.
- What state 0x21 is (power-up 6 enters it; `playerSetState` tests for it).
