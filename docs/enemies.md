# Enemies and bullets

Enemies are actors driven by small **programs**, lists of instructions that
the level script supplies, plus optional per-type code. Bullets are a
separate pool of short-lived actors with per-kind behaviour.

Main sources: [`../src/game/nme.c`](../src/game/nme.c) (creation,
instancing, the per-frame update, the instruction handlers, death),
[`../src/game/nmeai.c`](../src/game/nmeai.c) (the program interpreter and
some per-type routines), [`../src/game/nmetype.c`](../src/game/nmetype.c)
(the rest of the per-type routines), [`../src/game/bullet.c`](../src/game/bullet.c)
(bullets). Headers: [`../include/nme.h`](../include/nme.h),
[`../include/nmeai.h`](../include/nmeai.h),
[`../include/nmetype.h`](../include/nmetype.h),
[`../include/bullet.h`](../include/bullet.h). Notes:
[`../notes/subsystems/enemies.md`](../notes/subsystems/enemies.md).

The prefix `nme` is the game's own word ("NMEInitInstruction",
"NMEADDNORMAL", "NMECONDITIONSMET").

## Records

| record | where | contents |
|---|---|---|
| `Nme` (0x300) | `gNmes[30]`; `gNmeCount` is the next free slot | an `Actor`, the AI state `ai` (`NmeAi`), two sound slots |
| `NmeAi` (0x1E4) | `Nme.ai` | a copy of the current instruction `instr`; the three programs `normal[30]`, `conditional[10]`, `attack[30]` and their counts; the running `program`, `step`, `stepTime`, `stepLeft`; `returnStep`, `inConditional`; `attackTime`, `cooldown`, `loopCount`, `pause`; `flags`; `target`, `home`, `heading`, `bounds`; bobbing (`bobPeriod`, `bobAmp`); bullet cycling (`shotMode`, `shotIndex`); effect timers `effectTime[3]` |
| `Instr` (0x48, "Instruct") | in the programs | `op`, `duration`, operands at +0x04 (an int, a vector or a box) and +0x1C (an int or a float), `flags`, a condition `cond` with `condMin`/`condMax` |
| `NmeType` (12 bytes) | `gNmeTypes[59]` | per type: initial AI flags, scale, points on a kill |
| model names | `gNmeModelNames[59]` | the **type is the index of its model** |

Up to 30 enemies exist per level.

## The enemy types

`gNmeModelNames` ([nme.c](../src/game/nme.c)). Types 0..6 are "X"
placeholders. The per-type routine is the case of `nmeRunAi`'s switch on
`actor.kind`, and each is named `nmeUpdate<Model>`.

| type | model | routine | | type | model | routine |
|---|---|---|---|---|---|---|
| 7 | bovva | `nmeUpdateBovva` | | 33 | kloset | `nmeUpdateKloset` |
| 8 | cannon | `nmeUpdateCannon` | | 34 | willy | `nmeUpdateWilly` |
| 9 | samtex | `nmeUpdateSamtex` | | 35 | joff | `nmeUpdateJoff` |
| 10 | mallet | `nmeUpdateMallet` | | 36 | cancer | `nmeUpdateCancer` |
| 11 | generalw | `nmeUpdateGeneralw` | | 37 | kirk | `nmeUpdateKirk` |
| 12 | lionfish | `nmeUpdateLionfish` | | 38 | robot | `nmeUpdateRobot` |
| 13 | chester | `nmeUpdateChester` | | 39 | evilrobot | `nmeUpdateEvilRobot` |
| 14 | keg | `nmeUpdateKeg` | | 40 | spank | `nmeUpdateSpank` |
| 15 | reggie | `nmeUpdateReggie` | | 41 | babyspk2 | `nmeUpdateBabySpk` |
| 16 | swish | `nmeUpdateSwish` | | 42 | evilglove | `nmeUpdateEvilGlove` |
| 17 | thrice | `nmeUpdateThrice` | | 43 | dibber | none |
| 18 | robes | `nmeUpdateRobes` | | 44 | brundle | none |
| 19 | fumble | `nmeUpdateFumble` | | 45 | malcom | `nmeUpdateMalcom` |
| 20 | mike | `nmeUpdateMike` | | 46 | spotty | none |
| 21 | raptor | `nmeUpdateRaptor` | | 47 | gordon | none |
| 22 | crumpet | `nmeUpdateCrumpet` | | 48 | sidney | none |
| 23 | tracey | `nmeUpdateTracey` | | 49 | weevil | none |
| 24 | yoofow | `nmeUpdateYoofow` | | 50 | chopstik | `nmeUpdateChopstik` |
| 25 | opec | `nmeUpdateOpec` | | 51 | butterfly | none |
| 26 | cymon | `nmeUpdateCymon` | | 52 | spider | none |
| 27 | sucker | `nmeUpdateSucker` | | 53 | bat | `nmeUpdateBat` |
| 28 | bugle | `nmeUpdateBugle` | | 54 | frog | `nmeUpdateFrog` |
| 29 | dennis | `nmeUpdateDennis` | | 55 | dragfly | none |
| 30 | chuck | `nmeUpdateChuck` | | 56 | boxthing | none |
| 31 | hubchicken1 | `nmeUpdateHubChicken` | | 57 | bug | none |
| 32 | frankie2 | none | | 58 | nmefrog | `nmeUpdateNmefrog` (via `nmeUpdateFrogged`) |

Types with no routine run on their program alone, and some of them have
set-up code in `nmeLoadType`. Type 58, "nmefrog", is what an enemy turns
into when frogged (below). The robot (38) and evil robot (39) appear on the
space boss levels ([levelcode.c](../src/game/levelcode.c),
[player.md](player.md#the-player-record) for level 0x28).

## Life cycle

1. **Creation** (the landscape script, opcode 0x83,
   [world.md](world.md#the-opcodes)): `nmeCreate(type, x, y, z, group,
   heading)` takes `gNmes[gNmeCount++]` and creates the actor from
   `gNmeModelNames[type]`. A second enemy of the same type gets its own copy
   of the model (`nmeUniqueModel`: "UniqObjC", "UniqAct", "UniqSpr", "Found
   duplicate enemy %s"), so each instance can animate independently.
   `nmePlace` sets the home, scale and physics record (`gActBeh[type]`) and
   calls `nmeLoadType`, the per-type set-up: hit spheres bound to model nodes
   by name, sounds, bobbing ("This enemy has no load code" for the rest).
   The group number (stored in `ai.unk19C`) is what puzzles use to address
   enemies ([world.md](world.md#puzzles)).
2. **Programs.** Opcodes 0x9A, 0x9B and 0x9C append instructions to the last
   enemy's normal, conditional and attack programs (`nmeAddNormal`,
   `nmeAddConditional`, `nmeAddAttack`, each through
   `NMEInitInstruction`). 0xA1 sets its bounds, and 0x84 starts it at step 0.
3. **Every frame** `nmeUpdateAll` ([nme.c](../src/game/nme.c)) calls
   `nmeUpdate(i)` for the enemies within the draw distance of the camera
   (always for some types, and on the first frame). `nmeUpdate` counts the
   effect timers down (`nmeEffectEnd` at 0), runs the actor's physics, then
   one of:
   - effect 1 (shrinking): `nmeShrinkRibbons` shrinks it with ribbons, and
     it dies at the end;
   - effect 0 (stunned): no AI, `nmeSpinParticles` (stars) above it;
   - effect 2 (frogged): `nmeUpdateFrogged` turns it into type 58
     ("nmefrog.ndo") and back (`nmeChangeType`);
   - otherwise `nmeRunAi`: the pause, `nmeCheckConditionals`,
     `nmeExecInstruction`, then the per-type routine.
4. **Hit.** The ball touching an enemy flagged 0x200 calls `nmeHit` (kill,
   stun or flag). Bullets with an effect add effect time
   (`nmeAddEffectTime`). Spikes kill type 0x1C.
5. **Death** (`nmeKill`: instruction 24, effect 1 running out, `nmeHit`,
   other files): the type's points, a garib dropped into `gNmeGaribGroup`,
   the ball released if held, `actor.unk22 = 2` (removed next frame), and
   the type's death effects.
6. **Reset.** `nmePlace` with the stored home and heading. Puzzle action 15
   brings a dead group back.

## The programs

Each enemy has three programs:

- **normal** (up to 30 instructions): what it does by default.
- **conditional** (up to 10): each is tested every frame
  (`nmeCheckConditionals`) unless the enemy is attacking or cooling down.
  The first whose condition holds takes over, and when it finishes the
  enemy returns to the normal program where it left. A conditional
  instruction with flag 0x800 runs its action once in place (op 5, 6 or 8)
  without switching.
- **attack** (up to 30): entered by instruction 15 (`nmeStartAttack`) and
  left by instruction 16 (`nmeEndAttack`, which sets `cooldown`).

`nmeSetStep(o, i, ...)` copies `program[i]` into `ai.instr`.
`nmeExecInstruction` runs it each frame. A step ends when its handler
reports done or when its duration (`stepLeft`) runs out. With flag 0x8000
the step repeats while its condition still holds. Up to four finished steps
can chain in one frame (`gNmeChainedSteps`).

Before the opcode, flags 0x100000 / 0x200000 / 0x400000 turn the enemy to
face Glover / the ball / the nearer of the two.

### Instruction opcodes

`nmeExecInstruction` ([nmeai.c](../src/game/nmeai.c)). "The player" in the
handlers and their messages means Glover, the ball, or the nearer of the
two, chosen by flags 0x40, 0x80 and 0x100.

| op | effect | handler |
|---|---|---|
| 0 | move to a point in 3D (vector, speed) | `nmeMoveTo` |
| 1 | move to a point on the ground | `nmeMoveToXZ` |
| 2 | turn toward a point | `nmeTurnToward` |
| 3 | wander: random points in a box | `nmeWander`, `nmePickWanderPoint` |
| 4 | an animation with dust | `func_80193988` |
| 5, 6 | an animation; type 25 (opec) fires bullet 3 | `func_80194CC8` |
| 7 | play an animation | |
| 8 | face the player | `nmeFacePlayer` |
| 9 | follow the player | `nmeFollowPlayer` |
| 10 | grab Glover or the ball | `nmeGrab` |
| 11 | throw what it holds | |
| 12 | flee the player | `nmeFleePlayer` |
| 13 | orbit | `nmeOrbit` |
| 14 | set `cooldown` | |
| 15 | start the attack program | `nmeStartAttack` |
| 16 | wait for the animation, then end the attack | `nmeEndAttack` |
| 17 | charge | `nmeCharge` |
| 18 | go to step n | |
| 19 | nothing (wait for the duration) | |
| 20 | loop back to step n while `loopCount` lasts | |
| 21 | set `loopCount` | |
| 22 | move along a direction | `nmeTurnToward` + `nmeMoveTo` |
| 23 | jump | `nmeJump` |
| 24 | die | `nmeKill` |

**Stream format** (`NMEInitInstruction`): op (2), duration (2), then
by op: ops 0, 1, 2, 9, 13, 22 read a vector (12) and an operand (4); op 3 a
box (24) and an operand (4); the others an int (4) and an operand (4).
Every instruction then reads `condMin` (4), `condMax` (4), `flags` (4) and
`cond` (2).

### Conditions

`nmeConditionsMet` first refuses some opcodes in some situations (for
example a grab of something the enemy already holds, or following a target
outside its box). Then it tests `cond`:

| cond | true when |
|---|---|
| 0 / 1 | the ball's distance (3D / ground) is in [`condMin`, `condMax`), and nobody holds it |
| 2 / 3 | Glover's distance (3D / ground) is in range, and he is not riding or dying |
| 4 / 5 | the same for the nearer of the two |
| 6 / 7 | the enemy faces the ball / Glover within `condMin` |
| 8 | the enemy does **not** face the nearer one, and then as 9 |
| 9 | every `condMin` frames |
| 10 | pitch in range, every n frames |
| 11 / 12 | Glover holds the ball / does not |
| 13 / 14 | this enemy holds the ball / does not |
| 15 / 16 | this enemy holds Glover / does not |
| 17 / 18 | the ball / Glover is at distance 0 |
| 19 | the enemy is outside its bounds |
| 20 | always |
| 21 | never |
| 22 | chance: a random number below 1000 is at most `condMin` |

## Bullets

`Bullet` (0x184, "Bullet", list `gBullets`) is an `Actor` with up to two
sprites, an age, homing state, a kind, an effect, a target and a sound slot.
`BulletKind` (`gBulletKinds[30]`, [bullet.c](../src/game/bullet.c)) gives
each kind a model or two sprites, per-shot velocity and offset tables and the
shot count, acceleration, turn rate, trail and end particles, lifetime, a
minimum age before it can hit, homing bits, flags, radius, and two routines:
`onUpdate` and `onEnd`.

- **Firing:** `bulletFire(src, kind, flash)` makes `shots` bullets (or one,
  by the enemy's `shotMode`) with `bulletNew` + `bulletSetup`, aims them with
  `bulletFindTarget` (homing bits: 1 ball, 2 Glover, 4 the nearest enemy) and
  links them. Enemies, vents ([world.md](world.md#wind-spikes-vents-buzzers-hint-givers)),
  potions cast by Glover ([player.md](player.md)) and some deaths fire them.
- **Each frame:** `bulletUpdateAll` runs `onUpdate`, the life countdown and
  `onEnd`, hits on Glover and the ball, and homing.
- **Hits:** `bulletHit` applies the bullet's effect (0 stun, 1 shrink, 2
  frog) to an enemy (`nmeAddEffectTime`) or to Glover
  (`gloverAddEffectTime`). Each hit adds `gEffectTime` (600 frames).
  `bulletFree` unlinks and frees.

Kinds with a model: 10 sting, 11 bubble2, 12 bubble1, 14 cancerclaw, 15 bomb,
16 klospie, 18 snowball, 19 boulder, 20 pre1tooth, 22 gball, 23 fireball,
24 cannon, 25 gball, 26 missile, 27 bolt, 28 spiderbomb. The rest are sprite
kinds. Their routines are `bullet<Model>Update` / `bullet<Model>End`
(`bulletGball22Update`, `bulletGball25Update` and `bulletGball25End` for the
two gball kinds).

## Open questions

- `func_80193988` (opcode 4) and `func_80194CC8` (opcodes 5, 6): what each is
  for, beyond the animations it plays.
- `func_801A28AC` (`nmeUpdateSpank` starts `gNmes[1]` and `[2]`'s attack at
  step 2) and `func_801A5EDC` (two particles beside `nmeUpdateEvilGlove`):
  which enemies, and what effect, is level knowledge.
- The sprite bullet kinds (2, 8, 9, 13, 14's end routine, ...) have no names.
- `NmeAi.unk188`/`unk18C`/`unk190` (each routine uses them its own way),
  `unk19C` (the script's group number), `unk1A8`, `unk1C4`/`unk1C8`.
- The tuning data of single routines in nmetype.c (cannon, robes, robot,
  spank, babyspk, evilglove, evilrobot, hubchicken) is unnamed.
- In-game names of the enemy types are not in the ROM, only the model file
  names.
