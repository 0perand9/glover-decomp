# The player subsystem

src/game/input.c (the controllers, the demo recorder, the player's
controls) and src/game/player.c (Glover: the record, the state machine,
damage and death, the catapult, the footprint, the thought bubble). The
names are notes/names/player.tsv's; each row there has its evidence. Phase 2
of the naming pass (notes/NAMING.md, notes/CALL_TREE.md).

## Main records

| record | type | what |
|---|---|---|
| `gPads[5]` (0x801FAA90) | `Pad` (0x190) | one per port, filled by padRead each frame: `stickX/stickY` (dead zone 5, clamp 0x4F), `stickMag`/`stickAngle` and their history (`stickMag1/2`, `stickAngle1/2/3`), and per button (index `PAD_A` .. `PAD_CDOWN`, the order of `gPadButtonMasks`) `down`, `downPrev`, `pressed`, `ignore` (swallow until released), `stateFrames`, `prevStateFrames`, `sincePressed`; `present`. The port in play is D_80202218 (padInit's result). |
| `gContPads[4]`, `gContStatus[4]` | the SDK's OSContPad / OSContStatus | what osContGetReadData / osContInit fill |
| `gPlayerActor` (0x802902D8) | `Actor` (physics owns it) | Glover. `unkD4->unk04` is the player state, `unkD4->unk06` the one before. The ball is D_8029F978 (physics). |
| `gPlayer` (0x8028FBD8) | `Player` (0x5AC) | the player's own state: `stateLock`, `stateFrames`, `lastState`, `gait`, `inputLock`, `deathTimer`, `idleFrames`, `fallFrames`, `airJumpUsed`, `contactFrames`; five embedded actors (`unk030`, `probe` at +0x114 for the ledge and wall probes, three companions at +0x1F8/+0x2DC/+0x3C0); `catapult`, `ridden` (+`rideOffset`, `rideSphere`), `otherGlove`, the footprint (`footprint`, `footprintPos`, `footprintFrames`), `thought` (two sprites), `sfx[2]` |
| `gPlayerStats[25]` (0x80290188) | s32 | `PSTAT_LIVES` 2, `PSTAT_HEALTH` 3, power-up timers 5..19 (which is which is not named yet: 9 makes the player bigger and faster, 10 faster with the "Blur" trail, 8 slower), `PSTAT_HURT_FRAMES` 21, `PSTAT_POTION` 22 / `PSTAT_CAST` 23 / 24 (the potion R casts) |
| `sPlayerStateTable[45][45]` (0x801EEC44, static) | u8 | which state may follow which |
| `gControlMode` (0x801EC740) | s32 | 0 the look-around view, 1 normal, 2 the ball-camera mode (levplat.c hides the player and follows the ball). Almost every voluntary state change needs 1. |

## Life cycle

- Boot: gameLoop calls `padInit` (osContInit, the queues, `present`); the
  result is the port in play.
- Every retrace, controllerThread (profiled "CONTROL") reads the controllers
  and runs `padRead(port)`, or `padReadDemo(port)` while D_801EC7F0 == 2
  (demo playback from `gDemoRecord`, (frame, buttons) pairs; recording is
  padRead's tail while D_801EC7F0 == 1).
- Level load: func_8011C8F4 (flow) calls `playerInit(1)`: the glove's
  textures and constants, `gPlayer` zeroed, its actors rebuilt; level 0x28
  makes the robot ("bot_foot_R" ...) in state 0x29. platform.c calls
  `playerInit(0)`; `playerRestoreGlove` too.
- Each in-level frame (levelUpdate, "Main"), in this order:
  `playerControls` (pause request, the look-around view, the stick turned
  into heading and push by state), then `playerUpdate`:
  `playerFootprintUpdate`, lean and fall handling, sound slots, the hurt
  flicker, the death countdown (`deathTimer` -> `playerLoseLife`), the
  shape change of the other glove (`playerGloveChangeUpdate`), then
  `playerCatapultUpdate`, `playerDrivePlats` (what the platform under the player
  drives), `playerStateUpdate`, `playerCompanionsUpdate`, orientation,
  and, while `stateLock` is 0, the transition walk: the first `j` with
  `sPlayerStateTable[state][j]` and `playerCanEnterState(j)` is entered with
  `playerSetState(j)`. Then the frame counters (`idleFrames`, `stateFrames`
  ...) and the per-frame speeds by power-up.
- Damage: `playerDamage(kind, amount)` (enemies, bullets, spikes, levels)
  takes health; at 0 `playerDie(kind)`: state HURT, `deathTimer` 0x50, then
  `playerLoseLife` (lives - 1 and health 3, or exit reason 5 on game over).
- Input lock: `playerLockInput(n)` (eight files) holds the pad idle and the
  controls off for n frames in modes 4/5.

## The state machine

`playerSetState(s)` enters a state (its clips, sizes via `playerScaleSize`,
velocities, sounds; `stateFrames` = 0; it may set `stateLock`), called from
fifteen files. `playerStateUpdate` runs the current state's body every frame
(its head first: the "Blur" trail, the contact flags, countdowns). The
voluntary transitions are `sPlayerStateTable` x `playerCanEnterState`; bodies
and other files also call `playerSetState` or store the state directly (a
direct store skips the entry: `gPlayerActor.unkD4->unk04 = 2` is "falling"
where `playerSetState(2)` is a jump).

Named states (include/player.h `PLAYER_STATE_*`), with what shows it:

| # | name | enter | evidence |
|---|---|---|---|
| 0 | IDLE | stick 0, on ground, speed < 0.3 | idle clip 0x2A; fidgets past `idleFrames` 400 |
| 1 | WALK | stick > 5 on ground | gait -1/0/1/2 by speed picks clips 0x18/0xC/0x3A; `playerFootsteps`; playerControls pushes along the heading |
| 2 | AIR | A on the ground (entry: upward speed from gPlayerSizeScale) | holding A in frames 1..4 adds height; a second A press while `airJumpUsed` is 0 is the double jump; a long fall is stored as 2 directly |
| 3 | BALL | ball close in height, `unk532` | ball.unk2C = the player; the player's contacts copied from the ball; playerControls pushes the ball by the stick |
| 4 | THROW_HIGH | B let go in AIM_HIGH (its only way in) | a frame later `playerThrowHigh` launches the ball (upward twice the push); sound 0xA7 |
| 5 | AIM_LONG | A held 3 frames with the ball | held still; after 21 frames a copy of the ball (`playerMakeBallCopy`) is sent along `playerThrowLong`'s path; Z cancels to BALL |
| 6 | THROW_LONG | A let go in AIM_LONG (its only way in) | a frame later `playerThrowLong` launches the ball (14 along the heading, 5.25 up); sound 0xAB; shares 16's body |
| 7 | SKID | stick turned > 2.5 rad at speed > 3, or a slippery surface | clip 0x3D, sound 0x96, dust for four frames |
| 8 | CROUCH | Z held 4 frames on ground | contact size 4, speed * 0.8 a frame |
| 10 | CROUCH_END | Z released | size 13, a small hop |
| 11 | AIM_HIGH | B held 5 frames, the ball within five radii in height | as AIM_LONG, along `playerThrowHigh`'s path; Z cancels to BALL |
| 17 | LAND | contact after 2+ frames in the air states | clip 0x2D, footstep; on a platform with unk70 set it goes straight back to AIR |
| 18 | POUND | Z in the air, falling slower than -9 | still for 3 frames, then -14 |
| 19 | POUND_LAND | contact from POUND | sound 0xA6, dust, `playerMakeFootprint` (whose blast throws the ball up and hits enemies) |
| 20 | ON_BALL | L in BALL | contact forced on, faces the ball's motion, the stick rolls the ball (reversed unless the save slot's unk11), walking clips 0/1 by speed; falls off to WALK |
| 21 | CRAWL | stick in CROUCH for 5+ frames | moves only between animation frames 270 and 280 |
| 22 | LUNGE | Z tapped (pressed and let go within 6 frames) on the ground | contact size 6.5, a hop of 6 at frame 4, pushed forward frames 4..21 by `sLungePush` (3.5, x0.95 a frame) |
| 23 | EDGE_CLIMB | A or the stick from EDGE_HANG | turns at frame 10, pushes -0.2 then +0.2 |
| 24 | EDGE_HANG | slow walk (or SKID) onto an edge with a drop of 30+ beyond (`playerFindEdge`) | turned 180, held at `gPlayerEdgePoint` on the platform |
| 25 | LEDGE_GRAB | in the air, the `probe` 18 ahead finds a floor 0..12 below it | pulled to the ledge point |
| 26 | LEDGE_CLIMB | A or the stick from LEDGE_GRAB | the point moved 16 above the probe |
| 27 | LEDGE_DROP | Z or the stick from EDGE_HANG/LEDGE_GRAB | pushed off by 4 |
| 28 | HURT | playerDamage, playerDie | knock-back; `stateLock` 2003 (2000 = until landing) |
| 29 | PUSH | walking against a wall (plane y < 0.5 against the push) 3+ frames | shares WALK's body; follows the steepest plane |
| 32 | CAST | R with a potion | clip and two "Light"s on entry; projectiles (func_801A9054) at frame 8/10 by the potion; potion 15 becomes state 0x29 or 0x2A |
| 34 | TAKE_BALL | B with `playerCanTakeBall` | moved onto the ball, then BALL |
| 35 | SLIDE | `playerCheckSlide` on a steep plane | heading down the plane, dust; playerControls scales the push |
| 36 | RIDE | entered by other files | `ridden` = gPlayerActor.unk2C, `playerRideUpdate` puts the player on its back, A makes it hop, Z `playerLetGoRide` |
| 42 | LOCATE | B held with no ball to take | `playerThoughtBubble`; the bubble's widget points at the ball, or with unk564 at the nearest garib or flagged enemy |

Not named yet (the bodies are read in player.c; what they are in the
game is not shown well enough): 9 (Z with the ball: probes ahead, pushes
ball or player), 12, 13, 14/15/16 (around the ball bouncing: 14 sets the
ball's upward speed and repeats on A/B; 16 shares THROW_LONG's body), 30 (A tapped with the ball: the ball thrown up), 31 (the ball
in reach, `playerBallInReach`), 33 (pitch turned pi, A rises, speed clamped:
possibly swimming), 37..41, 43, 44 (the other glove's states: 37 its
standing, 38 a hop on A, 39 on B, 44 on Z sends out a bullet that drags
enemies and garibs back and ends in 37; 40 rides an enemy by its sphere, 41
the robot of level 0x28).

## Requests to other owners

- physics: `Actor.unkD4->unk04/unk06` are the actor's state and previous
  state (for the player: `PLAYER_STATE_*`); D_8029F978 is the ball (`gBall`
  would read well at the player's ~400 sites). `Actor.unkD8->unk188` is the
  contact count, `unk178[0]` the platform stood on, `unk000[]` the contact
  planes.
- every file that calls `playerSetState` with a literal (34 sites in 14
  files) can spell `PLAYER_STATE_*`; gPads' constant indices can spell
  `PAD_*`. Byte-neutral, owner's choice.
- flow/core: D_801EC7F0 (1 recording, 2 playing a demo), D_80202218 (the port
  in play, padInit's result).

## Left

Functions: func_80173F6C (public: releases the player from its owner after
`unk502` frames; `playerRelease` / `releaseTimer` proposed, the renames touch
bullet.c, nme.c, nmeai.c and four more files), func_80177888. Most `Player`
members between +0x04 and +0x26 and +0x4A8..+0x572 (the ones other files
touch are theirs to rename with us); the power-up timers' identities.

## Refactor step 2 (2026-12-10)

player.c's file-scope functions and data are static; the states are
`enum PlayerState`; `PSTAT_SCORE`/`PSTAT_GARIBS`; locals named; the matching
measurements are in notes/matching/player.md (`[Mn]` in the code).
