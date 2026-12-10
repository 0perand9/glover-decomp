# Physics: the actor layer, collision and the ball

Phase-2 notes for src/game/actor.c (the actor layer), src/game/collide.c
(collision) and src/game/ball.c (the ball). Every name below is in
notes/names/physics.tsv with its evidence; this note says how the pieces fit.

## The records

| record | where | what |
|---|---|---|
| `Actor` (0xE4) | include/actor.h | every moving thing: Glover (D_802902D8), the ball (gBall), the eye (D_8028F8E0), enemies (Unk300.actor), platforms (Plat.act), bullets, particles (Pcl.act) |
| `ActorList` | D_8026A148, gPlaneActorList (0x8026A058), D_80269F70 | a sentinel Actor plus a count; three lists through three link pairs |
| `ActBeh` (0x50) | gActBeh[59] (0x801ED8F0), or jalloc "ActBeh%d" | an actor's physical tuning: mass, speeds, damping, bounce, turn rate, squash, default flags, sphere radius |
| `ActStats` (0x34) | jalloc "Act_Stats" | health/damage, the enemy index, the state and previous state, the armed warp, the squash pulse |
| `ActCol` (0x18C, render's) | jalloc "ActCol%d" | up to four contact planes and their points, eight collision spheres, the platforms stood on/against, the per-frame contact bits |
| `ObjPlane` (0x78) | Actor.planes, jalloc "Obj_Planes" / "Plat_Plane" | one collision triangle (layout below); every file keeps its own definition (ruling) |
| `SurfType` (0x1C) | gSurfTypes[14] (0x801ED74C) | per surface material: slip, bounce, slope and min-speed divisors, grip, break speed |
| `BallState` (0x164) | gBallState (0x8029F468) | the ball's kind, holder, hit count, growth, sound slots, timers |

### Actor, annotated

    +00 next, prev            D_8026A148: every linked actor (actorLink / actorUnlink)
    +08 planeNext, planePrev  gPlaneActorList: actors whose planes are collided with (not flag 4)
    +10 sortNext, sortPrev    D_80269F70: sorted by eyeDistSq (actorSortInsert, the render pass)
    +18 eyeDistSq             squared distance to the eye actor's position (render sets it)
    +1C statMtx               jalloc(0x40, "statMtx"): the actor's fixed-point matrix
    +20 kind      s16         1 Glover, 2 the ball, 4 carried; an enemy's ActBeh index
    +22 unk22     s8          0/1/2/10; 2 makes actorUpdate unlink it (not named: 10 is the player's)
    +23 unk23     u8          a period in frames (water.c), a platform byte
    +24 timer     s16         a countdown its owner steps (life of bullets and particles)
    +26 alpha     s16         opacity, 0 = not drawn, 100 the usual
    +28 flags     u32         see below
    +2C owner                 holder / shooter; never collided with
    +30 radius                bounding radius from the spheres (actorUpdateRadius)
    +34 pos, +40 prevPos      position, and position before this frame's step
    +4C unk4C                 platCarry's second position (copied from pos by platforms)
    +58 vel, +64 prevVel      velocity, and velocity at the top of the frame
    +70 damping, +74 speed    velocity factor per frame; |vel|
    +78 rot, +84 targetRot    Euler angles and their steering target
    +90 rotVel[3]             added to rot per frame
    +9C orient    Quat        orientation (eulerToQuat(rot), or turned by spin)
    +AC spin      Quat        axis + angle, under flag 0x4000 (rolling)
    +BC scale
    +C8 model (ActSkel), +CC shadow, +D0 beh, +D4 stats, +D8 col, +DC anim, +E0 planes

Flag bits as physics reads them (Actor.flags; ActBeh.flags is the default):

| bit | read by | effect |
|---|---|---|
| 0x1 | actorCollideAndFall | gravity applies |
| 0x2 | actorCollideActors | set when health goes negative |
| 0x4 | actorLink | not put on gPlaneActorList |
| 0x8 | actorCollideAndFall | collide with actors (actorCollideActors); the ball loses it when destroyed |
| 0x10 | actorCollideAndFall, actorUpdate | collide with the world (actorCollideWorld); the ground test |
| 0x20 | actorCollideAndFall | roll from motion (actorRoll / actorRollWithPlatform) |
| 0x40 | actorCollideAndFall | half gravity |
| 0x80 | actorCollideActors, actorCollidePoly | ends on contact (timer = 1): bullets |
| 0x4000 | actorMove, actorAccelFacing | turned by spin/orient instead of rot |
| 0x8000 | actorUpdate, actorMove | speed capped in 3D; no vertical damping |
| 0x1000000 | actorCapSpeed, actorUpdate | no speed cap, no 15 cap on vel.y |
| 0x200000 | actorCollideAndFall, actorMove, actorCollidePoly | keeps the full fall speed when stats.unk09 is set; air damping when kind 4; with a platform's own 0x200000, the push is softened |
| 0x40000, 0x20000, 0x80000, 0x100000, 0x80A0000 | actorCollideActors | what touching it does to the ball / Glover (ballHit, hurt, destroy) |
| 0x40000000, 0x4000000 | actorCollideActors | set on contact with Glover / with the ball |

### ObjPlane, as polyInit fills it

    +00 n      the unit normal (Vec3f in every definition)
    +0C d      the plane constant (n.p + d = 0)
    +10 v      the corners: Vec3f[3] in three files; f32[21] in collide.c and
               water.c, where the unit edge directions [9..17] and the edge
               lengths [18..20] follow (player.c's view: +0x58 edgeLen[3];
               -1.0f marks an edge polyDropSharedEdges dropped, polyEdgeDist skips it)
    +64 e1u, e2u, e1v, e2v   corners 1 and 2 minus corner 0 along axisU / axisV
               (the point-in-triangle test of actorCollidePoly and polyFloorDist)
    +74 surf   the surface material (gSurfTypes index; 5 and 0xC throw effects, 6 and
               9 hurt; landload.c sets it from the level file)
    +75 axisU, +76 axisV     the projection axes (the normal's largest component dropped)

Ruling 2026-12-10: the twelve definitions (Plane, Poly, Floor, PolyInfo and
two bare tags) stay per file, each with its own corner type, and the same
offset has the same name in all of them (applied; unaccessed bytes are
`padNN`). The member rows are scoped by the tag `ObjPlane`; the definitions
themselves were edited by hand, because rename.py's definition step looks for
`} ObjPlane;` (its `!! DEFINITION` message for ObjPlane is expected).
collide.c's three f32 normal components became `Vec3f n`
(`n.x/n.y/n.z`; objcheck: the same bytes).

## Life cycle

- **Level load**: the loaders (landload.c, game.c) allocate
  each actor's blocks (draw.c, func_80142700), "Obj_Planes" for a
  scenery object's triangles and fill them with polysFromMesh (polyInit
  per triangle, polyDropSharedEdges over all); actorLink puts it on the lists.
  ballInit (from func_8011C8F4) sets the ball up.
- **Per frame** (levelUpdate): actorUpdate on Glover, the ball and the eye,
  and from the enemy, bullet and particle updates; ballUpdate; then
  physicsLateUpdate after the player's controls.
- **Teardown**: actorFree (unlink, actorFreeBlocks(0x1F), sprites, planes,
  the record); actorListsInit empties the lists on a scene change.

## One actorUpdate

1. unk22 == 2: unlink (and re-arm an enemy), done.
2. the squash pulse (stats.squash, beh.squashFreq/Decay/Stop); prevVel = vel.
3. speed caps (beh.maxSpeed); spheres eased to their target radius (beh.sphereRate).
4. platCarry with the platforms stood on / hung from (col->unk178[0], [1]).
5. warp (actorWarpUpdate) while a trigger is armed.
6. actorMove: pos += vel, damping (beh.damping, the floor's slip), turn.
7. actorCollideAndFall: under 0x18 actorCollideWorld / actorCollideActors
   and the roll; under 0x1 gravity (gGravity = 1.2) and the push out of
   the planes touched.
8. the caps again, the slide on too-steep slopes (beh.slopeLimit /
   surf.slopeDiv), vel.y <= 15, speed, the on-ground flag (col->unk188),
   Glover's last standing place, orient from rot.

Collision against the world (actorCollideWorld): every plane actor in reach
of radius and every platform, triangle by triangle (actorCollidePoly), each
sphere walked back toward prevPos if it crossed the plane; contacts go to
ActCol's four slots (gContactCount), bounces are reflected (vec3Reflect)
and summed (gBounceSum) by beh.bounce and surf.bounce, edges are resolved
by a swept retry (gSweepSteps). Against actors (actorCollideActors): sphere
pairs, damage, then an elastic exchange weighted by beh.mass.

## The ball

gBall is an ordinary actor (kind 2, gActBeh[0], flags 0x60493D) plus
gBallState. Kinds 0..6 pick its look (gBallTextures: newball2, bowling,
power, bearing, beach, snow2, cball) and its stock radius
(gActBehRadius[kind]). Hits (ballHit, from touching a flag-0x40000 actor or
a bullet) add a hit mark (gBallHitMarks) with 60 frames' grace; at maxHits
(4/3/2 by the save slot's difficulty) ballDestroy: kinds 1, 3, 6 shatter
(ballShatter), others burst (state 2) while lostTimer runs down to
func_8017479C. On surfaces 10/11 the ball grows (growth; ballShrink,
ballEndGrowth). Carried by Glover: ballCarry; held by an enemy: state 1,
holder/holdSphere/holdOffset, released by ballRelease.

## Left unnamed, and why

Refactor step 2 (2026-12-10, notes/names/physics.tsv batch 5) named
playerHoldsBall, ballPushSpeed (since renamed ballBounceMoveSpeed: see below), ballPushSpot, playerSnapToPushSpot,
playerEaseToPushSpot, ballTurnWithPlayer, ballCameraWanted,
ballTextureMixKind, gProbeHeight, gHitMarkScaleTarget, gBallKindPotion, the
ball's tuning statics and Actor.carryPos (was unk4C). What is left:

- functions: func_801AEB0C (links the three extra actors D_80297940[0..2],
  starts BallState.unk104 and swaps the ball's textures to gTexRestart's:
  what the effect is, the ROM does not say), func_801B13CC (shadows back,
  gPlayer.unk23 = 7, the camera to Glover: the meaning of unk23 is the
  player's). func_801B150C, the ball's moveSpeed set every frame of
  PLAYER_STATE_BALL's body, is now ballPushSpeed, and the function that name
  was first given (stored once on entering state 14) is ballBounceMoveSpeed
  (notes/MAGIC.md, owner's ruling).
- Actor.unk22, unk23; ActBeh.unk2C; ActStats.unk08..unk0B, unk30;
  SurfType.unk18; BallState.unk18..unk1D, unk020, unk104/108, unk10C, unk160.
- D_801EEB64 (static, always 1), D_801F1AA4 (static, write-only), the
  model-patch pointers D_8029F438..D_8029FA60, D_80269F70.

## Constants (refactor step 2)

include/actor.h: `enum ActorKind` (1, 2, 4), the `ACTOR_FLAG_*` bits of the
table above (0x200000, 0x400, 0x200, 0x800000, 0x8000000 stay numbers),
`enum ActSteer`. include/collide.h: `enum SurfKind` (5 water, 6 deadly, 9
hurt, 10/11 snow, 12 ripple). include/ball.h: `enum BallStateKind`. actor.c:
`TRIG_*`.

## Requests to other owners

- render (ActCol): unk000[4] contact planes, unk010[4] contact points,
  unk040[4] the sphere of each contact, unk044[4] frames in contact,
  unk054[4] "is a floor" (n.y > 0), unk058[8] the spheres (Hit: unk00
  centre, unk18 radius, unk1C target radius, flags 1/2/4/8/0x10/0x20),
  unk178[0] the platform stood on, [1] last frame's, [2] touched, [3]
  last frame's, unk188 on-ground (not a count: actorUpdate sets it 0/1),
  unk189 last frame's, unk18A contact bits (1 plane, 2/4 edge, 8 actor),
  unk18B sphere count. D_80269F70 (the sorted list).
- world (Plat): unk4C is the warp trigger (`Trig *`, func_8016225C's
  `Surf` view), unk68 the pull, unk5C the push velocity, unk14 0x200
  "carries", unk40 the push block (unk04 mass, unk00[3] axes).
- player: D_802902D8 is Glover's actor (kind 1, actorUpdate from
  levelUpdate); D_8028FBD8.unk114 and .unk030 are his two feeler actors
  (physicsLateUpdate).
- enemies: Blk/D_80290300 read as an actor at +0x28 (render's and enemies'
  note): if it is one, retyping it to Actor is a layout change for its
  owner, not a rename.

## Tool notes

- func_80160830 is `actorCapGroundSpeed`: the player's table took
  `actorCapSpeedXZ` for func_80139ACC (input.c), a different function.
- A macro whose parameter shares a member's new name captures it: IMPACT's
  parameter `n` had to become `k` once ObjPlane's normal was `n`.
- rename.py's definition rewriter also renames a member-shaped word in a
  definition's comment when `;`, `,` or `:` follows it ("(unk24, unk25)").

retype.py (and so rename.py member rows) misses accesses in declaration
initialisers (`Plat *p = a->unkD8->...`) and some inside macro arguments
(`VSUB(&a->unk58, ...)`). They fail to compile, so objcheck finds them; the
physics batches fixed 35 such lines by hand (ball.c,
collide.c, anim.c, nme.c, nmetype.c,
bullet.c, objbank.c). After a merge, re-running the table
will meet them again in any file that still spells the old names: compile,
and rename the reported lines.
