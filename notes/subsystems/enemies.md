# The enemies subsystem

Four files: nme.c (the roster: creation, instancing, per-frame
update, death, effects), nmeai.c (the program interpreter and the
first per-type routines), nmetype.c (the rest of the per-type
routines), bullet.c (bullets). Every name below is in
notes/names/enemies.tsv with its evidence. Prefixes: `nme` (the ROM's own
word: "NMEInitInstruction", "NMEADDNORMAL", "NME_FACEPLAYER") and `bullet`
(jalloc(0x184, 1, "Bullet")).

## Records

| record | where | what |
|---|---|---|
| `Nme` (0x300) | `gNmes[30]`, `gNmeCount` the next free | an Actor (`actor`), the enemy's own state `ai` (NmeAi, at +0xE4), two sound slots `sfx[2]` |
| `NmeAi` (0x1E4) | `Nme.ai` | the current instruction `instr` (a copy), the three programs `normal[30]`, `conditional[10]`, `attack[30]` with their counts, the running one `program`/`step`/`stepTime`/`stepLeft`, `returnStep`, `inConditional`, `attackTime`, `cooldown`, `loopCount`, `pause`, `flags`, `target`, `home`, `heading`, `bounds`, the bobbing (`bobPeriod`, `bobAmp`), the bullet cycling (`shotMode`, `shotIndex`), the effect timers `effectTime[3]` |
| `Instr` (0x48, "Instruct") | the programs | `op`, `duration`, operands at +0x04 (a vector, an int or a Box by opcode) and +0x1C, `flags`, the condition `cond` with `condMin`/`condMax` |
| `NmeType` (12) | `gNmeTypes[59]` | per type: `aiFlags` (what ai.flags starts as), `scale`, `points` (the score on a kill) |
| model names | `gNmeModelNames[59]` | the type IS the index of the model: "X" x7, "bovva.ndo" (7) ... "nmefrog.ndo" (58) |
| `Bullet` (0x184, "Bullet") | the list `gBullets` | links, an Actor, two sprites, `age`, `homing`, `kind`, `effect`, `target`, a sound slot |
| `BulletKind` (0xC0) | `gBulletKinds[30]` | per kind: `modelName`/`model` or two sprites `spr`, per-shot `vel`/`offset` tables and `shots`, `accel`, `turnRate`, `trailPtcl`/`endPtcl`, `life`, `minHitAge`, `homing`, `flags`, `radius`, `fireFlags`, the routines `onEnd` and `onUpdate` |

Other enemy-side globals: `gNmeTypeCounts[59]` (live enemies per type),
`gNmeFrogModel` ("nmefrog.ndo"), `gNmeGaribGroup` (where killed enemies'
garibs go), and the file-local statics `sNmeChainedSteps`, the ribbon colour
`sNmeRibbonR/G/B/Spread`, `sNmeSpinPeriod`, `sEffectTime` (600: what a bullet's
effect adds); and
`gModeFrames` (D_802004E0, the frames-in-this-mode counter the whole game
reads; enemies was given it as its heaviest reader).

## Life cycle

1. Level load (landload.c's parser): `nmeClearTypeCounts`; for each enemy
   `nmeCreate(type, x, y, z, arg4, heading)` takes `gNmes[gNmeCount++]`,
   creates the actor from `gNmeModelNames[type]`, `nmeUniqueModel` (a second
   enemy of a type gets its own copy of the model, "UniqObjC"/"UniqAct"/
   "UniqSpr", "Found duplicate enemy %s"), then `nmePlace`, which sets the
   home, scale, behaviour record (physics' D_801ED8F0[type]) and calls
   `nmeLoadType` (the per-type set-up: hit spheres bound to model nodes by
   name, sounds, bobbing; "This enemy has no load code" for the rest).
   The parser then streams the three programs in: `nmeAddNormal`,
   `nmeAddConditional`, `nmeAddAttack`, each through `NMEInitInstruction`.
2. Every frame (levelUpdate): `nmeUpdateAll` -> `nmeUpdate(i)` for enemies
   near D_8028F8E0 (distance^2 <= D_801EC7DA^2 + 40000; always for some
   types and on the first frame) -> counts `effectTime[]` down
   (`nmeEffectEnd` at 0), runs the actor (physics' func_8015D020), then
   - effect 1: `nmeShrinkRibbons` (shrinks it, ribbons; at 0 it dies),
   - effect 0: no AI, `nmeSpinParticles` above it (bullets/collisions set 50 or 100),
   - effect 2: `nmeUpdateFrogged` (into type 0x3A "nmefrog.ndo" and back,
     `nmeChangeType`; its own routine `nmeUpdateNmefrog`),
   - otherwise `nmeRunAi`: the pause, `nmeCheckConditionals`,
     `nmeExecInstruction`, then the per-type routine (table below).
   The ball touching an enemy flagged 0x200 calls `nmeHit` (kill, stun or flag).
3. Death: `nmeKill` (opcode 24, effect 1 running out, nmeHit, other files):
   points (`gNmeTypes[type].points`), a garib into `gNmeGaribGroup`, the ball
   released, `actor.unk22 = 2`, the type's death effects (some fire a bullet).
4. Reset: platform.c calls `nmePlace` with the stored `home`/`heading`.

## The program

`nmeSetStep(o, i, noSkip)` copies `program[i]` into `instr`. Opcodes
(`nmeExecInstruction`'s switch; the handler where there is one):

| op | what | op | what |
|---|---|---|---|
| 0 | move to a point, 3D (`nmeMoveTo`) | 13 | `nmeOrbit` |
| 1 | move to a point on the ground (`nmeMoveToXZ`) | 14 | set `cooldown` |
| 2 | `nmeTurnToward` | 15 | `nmeStartAttack` |
| 3 | `nmeWander` (random points in a box) | 16 | wait for the animation, then `nmeEndAttack` |
| 4 | an animation with dust (`nmeAnimDust`) | 17 | `nmeCharge` |
| 5, 6 | `nmeTypeAction` (opec fires bullet 3) | 18 | go to step |
| 7 | play an animation | 20 / 21 | loop back / set `loopCount` |
| 8 | `nmeFacePlayer` | 22 | move along a direction |
| 9 | `nmeFollowPlayer` | 23 | `nmeJump` |
| 10 | `nmeGrab` (holds Glover or the ball) | 24 | `nmeKill` |
| 11 | throw what it holds | 12 | `nmeFleePlayer` |

"Player" in the NME_* messages covers both actors: flag 0x40 is Glover
(D_802902D8), 0x80 the ball (D_8029F978), 0x100 the nearer. Conditions
(`nmeConditionsMet`, crash label "NMECONDITIONSMET") test distances to
either, who holds whom, boxes, frame periods and chance. `nmeReleaseBall` /
`nmeReleaseGlover` undo a grab.

## The per-type routines (nmeRunAi's switch on actor.unk20)

7 Bovva, 8 Cannon, 9 Samtex, 10 Mallet, 11 Generalw, 12 Lionfish, 13 Chester,
14 Keg, 15 Reggie, 16 Swish, 17 Thrice, 18 Robes, 19 Fumble, 20 Mike,
21 Raptor, 22 Crumpet, 23 Tracey, 24 Yoofow, 25 Opec, 26 Cymon, 27 Sucker,
28 Bugle, 29 Dennis, 30 Chuck, 31 HubChicken, 33 Kloset, 34 Willy, 35 Joff,
36 Cancer, 37 Kirk, 38 Robot, 39 EvilRobot, 40 Spank, 41 BabySpk,
42 EvilGlove, 45 Malcom, 50 Chopstik, 53 Bat, 54 Frog, and 58 Nmefrog (run by
nmeUpdateFrogged): each `nmeUpdate<Model>`. Types with no routine: 0..6
("X"), 32 frankie2, 43 dibber, 44 brundle, 46 spotty, 47 gordon, 48 sidney,
49 weevil, 51 butterfly, 52 spider, 55 dragfly, 56 boxthing, 57 bug (some
have set-up in nmeLoadType only). Helpers: `nmeAnimPassed` (animation
position crossed a frame this step: the routines time sounds on it),
`nmeSetSpinY`, `nmeSpawnRing`/`nmeRingPush` (a growing "Footprnt" ring that
pushes Glover and the ball), `nmeHubChickIndex`, `bulletSpawnScaled`.

## Bullets

`bulletFire(src, kind, flash)` makes `shots` (or one, by the enemy's
`shotMode`) with `bulletNew` + `bulletSetup`, aims them (`bulletFindTarget`
by the `homing` bits: 1 ball, 2 Glover, 4 nearest enemy) and links them
(`bulletLink`). `bulletUpdateAll` (levelUpdate) runs `onUpdate`, the life
countdown and `onEnd`, hits on Glover and the ball, and homing (`accel`,
`turnRate`); `bulletHit` applies the bullet's `effect` (0..2) to an enemy
(`nmeAddEffectTime`) or to Glover (`gloverAddEffectTime`), and
`bulletFree` unlinks and frees.

Kinds with a model: 10 sting, 11 bubble2, 12 bubble1, 14 cancerclaw, 15 bomb,
16 klospie, 18 snowball, 19 boulder, 20 pre1tooth, 22 gball, 23 fireball,
24 cannon, 25 gball, 26 missile, 27 bolt, 28 spiderbomb; the rest are
sprite kinds ("" names). Their routines are `bullet<Model>End` /
`bullet<Model>Update` (`bulletGball22Update`, `bulletGball25Update`,
`bulletGball25End` for the two gball kinds).

## Left unnamed, and why

- Named in the refactor (feat/clean-enemies, notes/names/enemies.tsv):
  nmeAnimDust / nmeTypeAction (opcodes 4, 5/6), nmeStartHelperAttacks,
  nmeTrailParticles, the sprite-kind routines bulletSoundEnd (kind 9),
  bulletRingEnd / bulletWaterUpdate (kind 13), bulletPuffEnd (kinds 2, 8, 14).
- func_801AE204, func_801AE2E8 (particle helpers used by player/physics).
- NmeAi.unk188/unk18C/unk190 (each routine uses them its own way),
  unk19C (nmePlace's arg4, stored for the reset), unk1A8, unk1C4/unk1C8
  (nmeCheckBlocked's step limits: sign of the comparison not settled);
  Bullet.unk15E/unk163; BulletKind.unk94/unkA8/unkAC (go into physics'
  ActBeh); NmeType is complete.
- nmetype.c's .data/.bss: most now named after the routine that uses them
  (sRobes*, sEvilGlove*, sEvilRobot*, sHubChick*, ...); the rest (D_801F01B4,
  D_801F01C8.., D_8029F118, D_8029F158) are tuning values and
  state of single routines (cannon, robes, robot, spank, babyspk, evilglove,
  evilrobot, hubchicken), to be named with those routines' reading.
- The offset aliases in linker_scripts/hardcoded_syms.txt (D_801EFDE8,
  D_801EFE48, D_801F00A0, D_801F0DA0, D_801F0F0C, D_801F1760, D_801F18CE,
  D_801F1998, D_802997BC, D_8029999C, D_802999E8, D_80299A40, D_801ED934,
  D_801EEB58, D_80290300): they are members of other symbols; the right
  change is to spell the member at the use, not to name the alias.

## For other owners

- `D_80290300` / `Blk` (OWNERS.md gives both to enemies by count) are
  Glover's actor D_802902D8 seen from +0x28 (hardcoded_syms.txt line 301):
  Blk.flags is Actor.unk28, Blk.unk00C Actor.unk34. That belongs to
  player/physics, who own D_802902D8 and Actor; best folded into Actor uses.
- `KindSpr` is BulletKind's sprite entry (OWNERS.md: core, "unused in game
  code"); it is enemies' in fact. Left as it is.
- Actor members the enemy code relies on, for physics: unk20 the enemy type
  / kind, unk22 alive state (2 dead), unk24 a bullet's life, unk2C holder,
  unk30 radius, unk34 position, unk58 velocity, unk78/unk84 rotation and
  wanted rotation (unk84.y heading), unkBC scale, unkC8 model,
  unkD4->unk02 the enemy's index in gNmes (-1 for a bullet).

## The code after the refactor (2026-12-10, feat/clean-enemies)

- Enums: the enemy types `NME_X0`..`NME_NMEFROG`, `NME_TYPE_COUNT`
  (include/nme.h); the opcodes `NME_OP_*`, the ai flag bits `NME_FLAG_*`
  and the effect timers `NME_EFFECT_*` (include/nmeai.h); the model bullet
  kinds `BULLET_*` and the routine typedefs `BulletEndFn`/`BulletUpdateFn`
  (include/bullet.h).
- What only one file uses is `static`; the headers hold the public API.
  Not static: gNmeTypeCounts (the .bss rule keeps nme.c's whole run in
  nme.h, and a static first in the block would move behind the header's
  two), gEvilRobotPartCooldown (a static would sit a byte low), the
  non-static `__inline` functions the ROM has both open-coded and at their
  own address.
- The matching measurements that were the files' comments are in
  notes/matching/{nme,nmeai,nmetype,bullet}.md.
