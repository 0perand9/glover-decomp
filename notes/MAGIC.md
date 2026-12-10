# Magic numbers: the worklist

Inventory only: no C was changed. The data behind it is
`tools/magic.py` (its docstring says how to run it), which writes:

- `notes/magic/slots.md`: every ranked slot (403) with its values, counts,
  kinds of use, the constant set its named uses draw from, the owning
  header and the files, then the constant subscripts into named tables, the
  counted/ordered slots and the quantities;
- `notes/magic/sections.md`: the mechanical tables of sections A, C and D
  below, site by site (file and line).

Re-run it after each apply round: a literal that was replaced stops being
reported, and a slot that gains a named use is linked to its set by that.

## How the inventory was made

`magic.py` reuses `notes/reconcile/inventory.py`'s preprocessing, parser and
expression typing over the 57 game files (src/game, src/audio, src/sn) and
records 28,605 literal sites in 3,017 slots: case labels (with the switch
expression), operands of == != < > <= >= against an lvalue or a call,
right sides of = and of compound assignments, & | ^ ~ masks, constant
subscripts into a named table, and call arguments (callee#position).

- **Slot**: a global (`gSaveSlotIndex`), a member by its record
  (`BallState.kind`), an element at a constant subscript
  (`gPlayerStats[23]`, so PSTAT_CAST is not PSTAT_HEALTH), a parameter
  (`playerSetState#0`), a call's result (`randInt()`), or a local whose
  every assignment comes from one slot (marked `~`). The free-standing
  `gBallKind` is folded into `BallState.kind` (ALIASES).
- **Bare or named**: a literal whose digits are not on its source line came
  out of a macro; an UPPER_CASE #define on that line with the value is a
  *named* use, as is an enum constant in the AST. Named uses (as values:
  not orderings, not *_COUNT/_MAX/_LEN bounds, not the NME_X0..X6
  placeholders) link a slot to the enum or #define block they come from.
  `MANUAL_LINKS` adds the links the code does not show yet (24 entries:
  the player-state slots, PSTAT_POTION/CAST, the steer slots, the PAD_
  subscripts, osTvType, ...).
- **Ranked** (403 slots): no local, and a case label, a mask, a linked set,
  or only equality uses with at most 24 distinct values beyond 0/±1.
  Float-typed slots and the parameters/members whose names say quantity
  (x, y, r, g, b, vol, pitch, *Timer, *Frames, size, ...) go to E.
  Display-list words (`Gfx.w0/w1`) are left out: the gbi macros build them.

Heuristics, so expect a few misfiles; every row cites its file and line.

## Counts

| section | slots | sites |
|---|---|---|
| A. existing constants not used | 64 | 1046 (+ ~20 noted by hand) |
| B. new enums needed | 12 new sets over ~25 slots | ~330 |
| C. flag masks | 70 | 705 |
| D. sound effect ids | 169 ids in 6 parameters (33 get a name) | 367 (78 named) |
| E. not worth naming | the quantities and counted slots (slots.md's last two tables) | |
| F. unknown | about 45 slots in 21 rows | ~800 |

Top 15 slots by bare sites (ranked set): `Actor.flags` 297, `ActAnim.seg`
209, `ActStats.state` 105, `Hit.flags` 94, `State.cur` 73,
`NmeAi.unk188` 72, `textPrint#8` 70, `textPrint#10` 69, `musicPlay#0` 68,
`objBankLoad#0` 67, `randInt()` 65, `Instr.flags` 61, `ActAnim.ended` 53,
`platFind#0` 52, `BallState.kind` 48.

---

## A. Existing constants not used (mechanical)

The full site lists (every line number) are in `notes/magic/sections.md`,
"A". Each bare literal there has exactly one constant of the slot's set
with its value; masks are spelled as an OR of single-bit constants where
every bit is named (`0x19` = `ACTOR_FLAG_GRAVITY | ACTOR_FLAG_HIT_ACTORS |
ACTOR_FLAG_HIT_WORLD`). A literal whose value the set does not name stays
(it is in B, C or F).

| # | slot | set | sites | per file (group of the file) |
|---|---|---|---|---|
| 1 | `Actor.flags` | `ACTOR_FLAG_*` | 192 | nmetype 66 (B), player 57 (B), bullet 22 (B), levelcode 15 (C), nme 9 (B), draw 4 (A), game 4 (C), nmeai 4 (B), cameo 3 (C), input 2 (A), particle 2 (A), water 2 (A), camera 1 (A) |
| 2 | `Hit.flags` | `HIT_*` | 94 | nme 66 (B), collide 11 (B), levelcode 5 (C), player 5 (B), nmeai 2, nmetype 2, actor 1, collect 1, landload 1 (B) |
| 3 | `textPrint#10` | `TEXT_ALIGN_*` | 69 | game 48 (C), levelcode 9 (C), cameo 4 (C), cheat 4 (C), worldobj 4 (B) |
| 4 | `Pad.pressed[N]` | `PAD_*` | 45 | game 15 (C), cheat 9 (C), player 5 (B), menu 3 (C), namescr 2, nmetype 2, worldobj 2, camera 1, debug 1, input 1, levelcode 1, levplat 1, slotsel 1 |
| 5 | `textPrint#8` | `TEXT_STATE_*` (1 only) | 43 | game 28 (C), levelcode 9 (C), worldobj 4 (B), cheat 2 (C) |
| 6 | `ActStats.state` | `PLAYER_STATE_*` | 40 | player 12 (B), input 9 (A), camera 4 (A), levplat 3, water 3 (A), actor 2, game 2 (C), bullet 1, collect 1, levelcode 1 (C), nme 1, nmetype 1 |
| 7 | `osRecvMesg#2` | `OS_MESG_*` | 36 | main 17, sched 10, jalloc 4, objbank 4, audioinit 1 (all A) |
| 8 | `Plat.flags` | `PLAT_FLAG_*` | 32 | collide 12 (B), levelcode 6 (C), debug 5 (A), ball 3, actor 2, player 2, game 1 (C), water 1 (A) |
| 9 | `ActStats.waterState` | `WATER_*` | 32 | player 14 (B), water 4, shadow 3, sound 3 (A), ball 2, actor 1, bullet 1, collide 1, game 1 (C), nmeai 1, nmetype 1 |
| 10 | `Pad.down[N]` | `PAD_*` | 32 | player 15 (B), screen 8 (C), camera 6 (A), input 1, levelcode 1, nmetype 1 |
| 11 | `textSetFont#0` | `TEXT_FONT_*` | 29 | game 17 (C), cheat 4, levelcode 4, cameo 2 (C), worldobj 2 (B) |
| 12 | `gPlayerStats[23]` (PSTAT_CAST) | `POWERUP_*` | 26 | player 24 (B), bullet 1 (B), input 1 (A) |
| 13 | `GameState.level` | `LEVEL_*` | 25 | nmetype 19 (B), draw 3 (A), game 1, landload 1, player 1 |
| 14 | `Actor.kind` | `ACTOR_KIND_*`, `NME_*` | 24 | player 6, collide 4, water 4 (A), actor 3, bullet 2, shadow 2 (A), ball 1, particle 1 (A), spike 1 |
| 15 | `pclBurst#2` | `PCL_*` | 21 | nme 5, cameo 4 (C), game 3 (C), nmetype 3, puzzle 2, ball 1, bullet 1, collect 1, levelcode 1 (C) |
| 16 | `actorSteerAngle#1` | `STEER_*` | 17 | player 8, nmetype 7, game 2 (C) |
| 17 | `BallState.state` | `BALL_STATE_*` | 15 | player 7, nme 3, nmetype 3, platform 1, spike 1 |
| 18 | `powerUpEnd#0` | `POWERUP_*` | 13 | cheat 6 (C), player 4, actor 1, bullet 1, game 1 (C) |
| 19 | `Spr.flags` | `SPR_FLAG_*` | 13 | particle 4 (A), nmetype 2, actor 1, ball 1, draw 1 (A), landload 1, player 1, shadow 1 (A), wind 1 |
| 20 | `sndSetMasterVolume#0` | `SND_MASK_*` | 13 | game 9 (C), jalloc 4 (A) |
| 21 | `D_80000300` (osTvType) | `OS_TV_*` (PAL only; see B12) | 12 | game 4, menu 2, cameo 1, levelcode 1 (C), main 2, sched 2 (A) |
| 22 | `SaveSlot.unk11` (difficulty) | `DIFFICULTY_*` | 12 | namescr 5, menu 1, title 1 (C), ball 2, landload 2 (B), input 1 (A) |
| 23 | `ScreenDebris.flags` | `DEBRIS_*` | 10 | game 10 (C) |
| 24 | `sRenderAAMode` | `RENDER_*` (main.c) | 12 | main 12 (A) |
| 25 | `gPlayerStats[N]` subscripts | `PSTAT_*` | 12 | game 7 (C), collect 2, player 2, nmetype 1 |
| 26 | `Pad.ignore[N]` | `PAD_*` | 12 | camera 4 (A), collect 2, player 2, game 1 (C), input 1 (A), nmetype 1, worldobj 1 |
| 27 | `Pad.sincePressed[N]` | `PAD_*` | 12 | screen 8 (C), game 2 (C), nmetype 1, player 1 |
| 28 | `gSaveQueue[0]` | `SAVE_CMD_*` | 11 | savegame 10, main 1 (A) |
| 29 | `powerUpStart#0` | `POWERUP_*` | 10 | cheat 7 (C), collect 2, cameo 1 (C) |
| 30 | `sndStopAll#0` | `SND_MASK_*` | 10 (+1 as `SND_MASK_SOUNDS \| SND_MASK_MUSIC`) | game 11 (C) |
| 31 | `sndCountPlaying#0` | `SND_MASK_*` | 10 (+1 likewise) | game 11 (C) |
| 32 | `Instr.op` | `NME_OP_*` | 9 | levelcode 9 (C) |
| 33 | `Garib.state` | `GARIB_*` | 8 | bullet 4, player 2, shadow 2 (A) |
| 34 | `ActBeh.steer[1]` | `STEER_*` | 8 | input 5 (A), nmetype 2, player 1 |
| 35 | `gControlMode` | `CONTROL_MODE_*` | 7 | player 2, puzzle 2, cameo 1, cheat 1, levelcode 1 (C) |
| 36 | `stNewLevel#0` | `LEVEL_*` | 7 | title 5, menu 1, namescr 1 (C) |
| 37 | `osSendMesg#2` | `OS_MESG_*` | 6 | sched 5, main 1 (A) |
| 38 | `MenuInput.code` | `MENU_INPUT_*` | 6 | game 6 (C) |
| 39 | `bulletFire#1` | `BULLET_*` | 5 | levelcode 3 (C), levplat 2 (B) |
| 40 | `sndStartSound#4` | `SND_PRIO_*` | 5 | sound 5 (A) |
| 41-64 | 24 slots with 1-4 sites each | | 46 | `gSavedBallLevel`, `ActAnim.qSeg[0]/[4]`, `Plat.pathStop/orbitStop/spinStop`, `osRecvMesg#1`, `Plane.surf`, `Poly.surf`, `gPlayerStats[22]/[24]`, `Garib.kind`, `GameState.language`, `OSContPad.button`, `nmeFreeModel#1`, `NmeAi.flags`, `NmeAi.effectTime[N]`, `bulletNew#0`, `Action.flags`, `WidgetDesc.mode`, `cheatThrow#0`, `GameState.world`, `debrisBurst#3`, `loadLevel#0` (sections.md has each) |

Noted by hand (the tool cannot see them):

- **`gCheatsOn`**: `gCheatsOn & 0x400` (water.c 542, 578) is
  `CHEAT_BIT(CHEAT_FISH_EYE)`, `& 0x800000` (title.c 348) is
  `CHEAT_BIT(CHEAT_LEVEL_SELECT)`. The rest of the code already spells
  CHEAT_BIT, which the tool cannot link (it is a shift, not a value).
- **`OSContPad.button & 0x4000`** (levelcode.c 1561) is the SDK's
  `B_BUTTON`, beside an `A_BUTTON` that is already named; the SDK's
  os_cont.h in include/PR/ has both.
- **`ActStats.state`**: the sites are on `gPlayerActor.stats` (checked: 78
  of 105 spell it, the rest are case labels of a switch on it), so
  PLAYER_STATE_* applies. The values it does not name are F1.
- **`textPrint#8`**: 1 is `TEXT_STATE_NEW`; the 26 zeros are not a
  TextState value (the enum starts at 1) and stay.
- **`Actor.kind`**: 1, 2, 4 are ACTOR_KIND_*; 8, 0x10, 0x1C, 0x1D, 0x1E,
  0x3A are enemy kinds and take NME_* (an enemy's Actor.kind is its type,
  include/actor.h). 0x3B..0x3F are B2. 0 (camera.c 109, collide.c 210,
  actor.c 1036) and 3 (actor.c 1798, the TRIG_OTHERS test) stay: no
  evidence of what 3 is.

---

## B. New enums needed

Each entry: the slot(s), the values seen, what each means with the
evidence, the proposed names in the project's style (UPPER_SNAKE, a prefix
per set, notes/NAMING.md), the owning header (the slot's record or global:
tools/refactor/types.tsv, notes/names/OWNERS.md), and the values that stay
numbers. The group that owns the header defines the enum; each literal site
is changed by the group owning its file.

### B1. `BallState.kind` (and `gBallKind`): the ball's material -- `include/ball.h`, group B

48 sites (ball.c 29, collide.c 8, nmetype.c 5, nmeai.c 2, bullet/collect/nme/player 1 each),
plus `gBallTextures[N]` subscripts 19 (collect.c 12, ball.c 7),
`ballSetKind#0` 3, `ballTextureMixKind#0` 3, `ballBlendPalette#0/#1` 3,
and the `kind - 6` arithmetic in collect.c's power-ups.

| value | proposed | evidence |
|---|---|---|
| 0 | `BALL_KIND_NORMAL` | ballInit loads "newball2.bmp" into `gBallTextures[0]`; powerUpEnd(7..12) returns the ball to it (`ballSetKind(0)`, collect.c 849); docs/actors.md "the ball": "0 normal" |
| 1 | `BALL_KIND_BOWLING` | "bowling.bmp" into `gBallTextures[1]`; POWERUP_BOWLING (7) is kind 7 - 6; the bowling-ball test of PLAT_FLAG_BOWLING_BREAKS (collide.c 1327 `gBallState.kind == 1 && speed > 6`) |
| 2 | `BALL_KIND_POWER` | "power.bmp"; POWERUP_POWER (8) |
| 3 | `BALL_KIND_BEARING` | "bearing.bmp" (into `[3]`, loaded after beach); POWERUP_BEARING (9) |
| 4 | `BALL_KIND_BEACH` | "beach.bmp" (into `[4]`); POWERUP_BEACH (10) |
| 5 | `BALL_KIND_SNOW` | "snow2.bmp"; power-up 11 grows the ball and shows `gBallTextures[5]` (powerUpStart, collect.c 566); SURF_SNOW grows it toward the same look (include/collide.h) |
| 6 | `BALL_KIND_CBALL` | "cball.bmp"; power-up 12; brings its own model (ballSetKind swaps `D_8029F5CC`); one hit destroys it (`ballHit`: `hits == maxHits \|\| kind == 6`); `caveUpdate` uses it (game.c 2839) |

The bounce sounds confirm the order (collide.c 795..815): kind 0 sfx 0x83,
1 0x84, 2 0x85, 3 0x86, 4 0x87, 6 0x89, and a grown ball (power-up 11,
kind 5) 0x88, the sound the snowball bullet ends with. Owner's ruling: 6 is
spelled `CBALL` after the texture; nothing in the code says "crystal".
`BALL_KIND_COUNT = 7` (`gBallTextures[7]`).

Related: `ballSetKind`'s loop `gPlayerStats[i + 11] = 0` for `i` 1..6 is
`PSTAT_POWERUP(i + 6)`, i.e. the power-up of ball kind i
(`PSTAT_POWERUP(POWERUP_BOWLING - BALL_KIND_BOWLING + i)` is the honest
spelling; a macro `POWERUP_OF_BALL_KIND(k) ((k) + 6)` would serve both this
and collect.c's `kind - 6`). `gBallKindPotion[6] = { 7, 9, -1, 12, -1, -1 }`
is indexed by ball kind but gives power-up 7 for kind 0, which reads oddly;
leave its initialiser as numbers until someone explains it.

### B2. `Actor.kind`: the non-enemy kinds -- `include/actor.h` (enum ActorKind), group B

17 sites (landload.c 12, levplat.c 1, collect.c 1, draw.c 1, plus the tests).

| value | proposed | evidence |
|---|---|---|
| 0x3B | `ACTOR_KIND_PLAT` | every platform's `plat->act.kind = 0x3B` (landload.c 499, 507, 1524, 1596, 1648; levplat.c 506) |
| 0x3C | `ACTOR_KIND_LAND` | the "Land_Actor" (landload.c 961, kind at 980): scenery with collision planes (landLoad builds "Obj_Planes" for 0x3C and 0x3E) |
| 0x3D | `ACTOR_KIND_COLLECT` | `collectNew`: `jalloc(.., "Collect")` then `n->act.kind = 0x3D` (collect.c 921) |
| 0x3E | `ACTOR_KIND_WATER` | the "Wtr_Actor" (landload.c 1024) |
| 0x3F | `ACTOR_KIND_BKG_ANIM` | `op == LAND_OP_BKG_ACTOR_ANIM` sets it (landload.c 972) |

Stay numbers: 0, 3 (see A). docs/actors.md's Actor table already describes
0x3B..0x3F the same way.

### B3. `GameState.exitFlags` bits -- `include/game.h`, group C

37 sites (game.c 24, sound.c 4, levelcode.c 3, cameo.c 2, title.c 2, levplat.c 1, main.c 1).

| bit | proposed | evidence |
|---|---|---|
| 1 | `EXIT_FLAG_PENDING` | levelExitRequest sets it before the fade; the member's comment: "bit 0 an exit is pending" |
| 2 | `EXIT_FLAG_COUNTS` | levelExitRequest sets it when `counts`; eolScn reads it for the best time (game.c 1783, 1808) |

`&= ~3` (stNewLevel) is `~(EXIT_FLAG_PENDING | EXIT_FLAG_COUNTS)`.

### B4. `Instr.cond`: an enemy instruction's condition -- `include/nmeai.h`, group B

23 sites, all the case labels of `nmeConditionsMet` (nmeai.c). The meanings
are tabled in docs/enemies.md "Conditions", read from those cases.

| value | proposed | | value | proposed |
|---|---|---|---|---|
| 0 | `NME_COND_BALL_NEAR` (3D distance in range, ball free) | | 11 | `NME_COND_PLAYER_HAS_BALL` |
| 1 | `NME_COND_BALL_NEAR_XZ` | | 12 | `NME_COND_PLAYER_NO_BALL` |
| 2 | `NME_COND_GLOVER_NEAR` | | 13 | `NME_COND_HOLDS_BALL` |
| 3 | `NME_COND_GLOVER_NEAR_XZ` | | 14 | `NME_COND_NOT_HOLDS_BALL` |
| 4 | `NME_COND_NEARER_NEAR` | | 15 | `NME_COND_HOLDS_GLOVER` |
| 5 | `NME_COND_NEARER_NEAR_XZ` | | 16 | `NME_COND_NOT_HOLDS_GLOVER` |
| 6 | `NME_COND_FACES_BALL` | | 17 | `NME_COND_BALL_AT_ZERO` (distance 0) |
| 7 | `NME_COND_FACES_GLOVER` | | 18 | `NME_COND_GLOVER_AT_ZERO` |
| 8 | `NME_COND_NOT_FACING_EVERY` (not facing the nearer, then as 9) | | 19 | `NME_COND_OUT_OF_BOUNDS` |
| 9 | `NME_COND_EVERY` (every condMin frames) | | 20 | `NME_COND_ALWAYS` |
| 10 | `NME_COND_PITCH_EVERY` | | 21 | `NME_COND_NEVER` |
| | | | 22 | `NME_COND_CHANCE` (rand(1000) <= condMin) |

All values are shown; the exact wording is the owner's choice (GLOVER as
in the docs' "Glover", against PLAYER, which the opcodes use for "Glover,
the ball or the nearer").

### B5. `objBankLoad#0`: object bank ids -- `include/objbank.h`, group A

67 sites: 57 case labels in objBankLoad itself, 10 calls (game.c 7, menu.c 2,
main.c 1). Each case label prints the bank's name (`sprintf(.., "SYSTEM")`
...; docs/rendering.md "Banks"), the evidence class of TEX_BANK_*. Proposed
`enum ObjBankId` with the printed names: `OBJ_BANK_SYSTEM` 0,
`OBJ_BANK_GENERIC` 1, `OBJ_BANK_HUB_PART1..8` 2..9, `OBJ_BANK_CAVE` 10,
`OBJ_BANK_ASSAULT_COURSE` 11 ("ASSAULT COURSE"), `OBJ_BANK_ATLANTIS_SHARED`
12, ... `OBJ_BANK_HUB_SHARED` 64, `OBJ_BANK_INTRO` 65, `OBJ_BANK_OUTRO` 66,
`OBJ_BANK_WAYROOM` 67, `OBJ_BANK_PRESENTATION` 68, `OBJ_BANK_FLYTHRU` 69,
`OBJ_BANK_TITLE` 70 ("TITLE_BANK"), `OBJ_BANK_TWEEN` 71. The world banks
(13..63) take their printed names too (`ATLANTIS_L1`, `CARNIVAL_L2A`,
`OOTW_BOSS1`, ...); where several case labels share one body only the
printed name is shown, so the apply round reads the label list off the
switch. The call sites use 0 (SYSTEM), 1 (GENERIC), 0x45 (FLYTHRU), 0x46/70
(TITLE). The per-level ones come from `gLevels[].objBank` /
`sWorlds[].objBank` (data, left as numbers).

### B6. `CameoInst.target`: who a cameo step acts on -- `include/cameo.h`, group C

21 sites (cameo.c). The comment at `cameoRunInst` and its cases: 0 the
player, n > 0 enemy n - 1 (`gNmes[target - 1]`), -1 the step's own position
(CAMERA) or the eye (MOVE, TURN), -2 the camera's target.

Proposed: `CAMEO_TARGET_PLAYER` 0, `CAMEO_TARGET_SELF` -1, `CAMEO_TARGET_CAMERA` -2.
Stay numbers: -4..-7, the set pieces of CAMEO_OP_MOVE (one each, by level).

### B7. `powerUpStart#0` / `powerUpEnd#0` / `PSTAT_CAST`: power-ups 11 and 12 -- `include/collect.h` (enum PowerUpKind), group B

21 sites with 11 or 12 (powerUpEnd 9 + 3, powerUpStart 4 + 5, the
`gPlayerStats[23]` cases 2 + 2, `ball.c`/`cheat.c`). POWERUP_* is named from
the pickup models ("bowling.ndo"); 11 and 12 have no model
(`gPowerUpModels`, docs/player.md). What they do: 11 turns the ball into
BALL_KIND_SNOW and grows it (powerUpStart, collect.c 566), 12 into
BALL_KIND_CBALL and clears CHEAT_ENEMY_BALL. Proposed `POWERUP_SNOW` 11,
`POWERUP_CBALL` 12, named after the ball kinds they make. **Owner's
ruling**: these are named from behaviour, not from a model name as the rest.

### B8. `playerDamage#0` / `playerDie#0`: the kind of a hit -- `include/player.h`, group B

36 sites (collide.c 13, bullet.c 6, player.c 8, levelcode.c 3, worldobj.c 3,
nmetype.c 2, spike.c 1). Only one value is shown well enough:

- 3: `PLAYER_HIT_CRUSH`: ACTOR_FLAG_CRUSHES' comment ("falling onto Glover
  is playerDamage(3, -1)"), collide.c 336/348; playerDie(3) plays the
  flattened clip 0x14 (nmetype.c 2041 for the robot).

Stay numbers (partly shown): 0 (knocked back along his heading; the default
death), 1 (pushed away from `gPlayer.unk4C0`; actorCollidePoly's hurt
surface, the fear boss), 2 (no knock-back; the cannon and snowball bullets;
playerDie(2) falls off without contact).

### B9. `vec3RotateAxis#3`: the axis -- `include/maths.h`, group A

35 sites (actor.c 7, player.c 4, input.c 4, maths.c 3, 12 more files). The
body: axis 0 rotates y/z, 1 z/x, 2 x/y, the component `axis` kept: rotation
about x, y, z. Proposed `AXIS_X` 0, `AXIS_Y` 1, `AXIS_Z` 2 (maths.h; also
usable for the `((f32 *)&v)[axis]` indexing there).

### B10. `Instr.flags`: the named bits -- `include/nmeai.h`, group B

See C; the bits docs/enemies.md explains: 0x40 `INSTR_FLAG_AT_GLOVER`, 0x80
`INSTR_FLAG_AT_BALL`, 0x100 `INSTR_FLAG_AT_NEARER` ("the player" of the
handlers: Glover, the ball or the nearer; also passed on as nmeGrab#3 and
nmeFacePlayer#1), 0x800 `INSTR_FLAG_IN_PLACE` (a conditional's action runs
once without switching), 0x8000 `INSTR_FLAG_REPEAT` (repeats while the
condition holds), 0x100000 / 0x200000 / 0x400000 `INSTR_FLAG_FACE_GLOVER` /
`_FACE_BALL` / `_FACE_NEARER` (turned before the opcode). 20 of 61 sites.
The other bits stay numbers (F).

### B11. `Texture.siz`: texel size -- `include/PR/gbi.h` (SDK), group A

8 sites (screen.c 4, objbank.c 3, game.c 1): sprDrawRect and texLoad switch
on it 0..3 and load blocks of 4/8/16/32 bits. These are the SDK's
`G_IM_SIZ_4b/8b/16b/32b`, which this tree's include/PR/gbi.h does not
define (nor G_IM_FMT_*). **Owner's ruling**: add the SDK's lines to
include/PR/gbi.h (an SDK header, so its spelling is the SDK's), then this
is section A. `Texture.fmt & 7` is a field mask and stays.

### B12. `osTvType` (`D_80000300`): NTSC and MPAL -- SDK header, group A

2 sites, values 1 and 2: the case labels of mainproc's switch on osTvType
(main.c 1311, 1314; the PAL case 0 is at 1307). `OS_TV_PAL` is defined by sound.c for itself (0); the SDK's os.h
has `OS_TV_PAL 0`, `OS_TV_NTSC 1`, `OS_TV_MPAL 2`, which include/PR/ lacks
(src/libultra/os/osint.h has two of them privately). **Owner's ruling**:
add the three to the include/PR/ header where the SDK has them, drop
sound.c's copy, and the 14 sites become A.

### B13. Sound ids -- `include/sound.h`, group A (the sound bank's numbering)

See D: 33 ids get a name from what the call site shows; the rest stay.

### B14. A combined value

`sndStopAll(3)` and `sndCountPlaying(3)` (game.c, group C): 3 is
`SND_MASK_SOUNDS | SND_MASK_MUSIC` (sequencer.h), the two bits of the
mask parameter. 2 sites.

---

## C. Flag masks

All 70 slots and their bits are in `notes/magic/sections.md` "C" (with
counts and files); a bit the slot's set names is printed `=NAME`, a value
whose bits are all named is printed as their OR. The ones with unnamed
bits that a later round could name:

| slot (owner, group) | sites | bits named | bits not named |
|---|---|---|---|
| `Actor.flags` (actor.h, B) | 283 | 0x1..0x80, 0x4000, 0x8000, 0x20000..0x100000, 0x400000, 0x1000000, 0x2000000, 0x4000000, 0x20000000..0x80000000 | 0x100 (11), 0x200 (5: "fast actor" breaks a PLAT_FLAG_BREAKABLE platform, include/platform.h), 0x400 (5), 0x800 (2), 0x1000 (13), 0x2000 (9), 0x10000 (4: Land/Wtr/Collect actors start with it) |
| `Instr.flags` (nmeai.h, B) | 61 | none yet (B10 names 7) | 1, 2, 4, 8, 0x10, 0x20, 0x200, 0x400, 0x1000, 0x4000, 0x10000, 0x40000, 0x80000, 0x800000 |
| `Hit.flags` (draw.h, A) | 48 | all six | |
| `Plat.flags` (platform.h, B) | 35 | all but two | 8 (2), 0xA000 = 0x2000 (GO_FORWARDS) \| 0x8000 (unnamed) |
| `GameState.exitFlags` (game.h, C) | 30 | none | 1, 2: B3 |
| `Texture.fmt/masks/maskt` (texbank.h, A) | 58 | | 7 and 0xF are field masks (a 3-bit format, a 4-bit mask): E |
| `Spr.flags` (screen.h, C) | 12 | 1, 2, 4 | 0x20 (1), 0xFE (= ~SPR_FLAG_LATE as u8: `~SPR_FLAG_LATE`) |
| `Player.unk55C` (player.h, B) | 12 | | 1 (the only bit; meaning F) |
| `ActCol.contactFlags` (draw.h, A) | 10 | | 1, 2, 4, 8 (the HIT_SOFT comment says "contact bit 8"; the others F) |
| `BulletKind.fireFlags`, `Bullet.homing`, `BulletKind.flags`, `Blk.flags` (bullet.h, B) | 20 | | each bit tested once in bullet.c; the homing bits are described in docs/enemies.md "Bullets" only as "homing bits": F |
| `actorAllocParts#1`, `actorFreeBlocks#1` (draw.h A, actor.h B) | 10 | | 1, 2, 4, 8, 0x10: which parts ("Act_Stats", "ActCol", "Act_Anim", shadow, ...) each bit allocates is readable in actorAllocParts; a next round can name them from its jalloc tags (`ACTOR_PART_STATS` ...) |
| `nmeMoveTo#3`, `nmeMoveToXZ#3` (nme.h, B) | 9 | | 1, 2, 4, 0x1000, 0x2000: F |
| `gCheatsOn` (debug.h, A) | 3 | | `CHEAT_BIT(CHEAT_FISH_EYE)`, `CHEAT_BIT(CHEAT_LEVEL_SELECT)`: A |
| `BallState.unk10C`, `D_80201004`, `Camera.unk1CC`, `PlatSpin.unk10`, `Quake.flags`, `BuzzerNode.flags`, `MdlSpr.unk16`, `ribbonDraw#6` | 25 | | F |

Not flags although masked: `snHostCommand()` (0x8000, 0xFFFF0000: halves
of a word), `SeqTrack.*Stream & 0x7F` (MIDI data bytes), `Texture.palette`
(RGBA5551 channel masks), `gSndRandState`, `sRandSeed` (random-number
arithmetic): E.

---

## D. Sound effect ids

Every id with its call sites is in `notes/magic/sections.md` "D" (169 ids,
367 sites, in `sfxPlay#0`, `sfxPlayAt#0`, `sfxSlotStart#1`,
`sndStartSound#0`, `sndStartSoundBank#1`, `garibCollected#2`; ids computed
at run time such as `randInt(4) + 0x105` are not in it). Proposed names
only where the call site shows unambiguously what the sound is for; the
enum would be `enum SfxId` in include/sound.h (group A), the sites edited
by each file's group:

| id | proposed | sites | evidence |
|---|---|---|---|
| 3 | `SFX_STEP_WATER` | 3 | playerFootsteps: in water or on SURF_WATER; waterActorUpdate |
| 0x94 | `SFX_STEP_1` | 5 | playerFootsteps, the first set of anim frames (27, 69, 85); the evil glove's footsteps |
| 0x95 | `SFX_STEP_2` | 5 | the second set (58, 76, 90) |
| 0x139 | `SFX_STEP_STICKY` | 2 | playerFootsteps with ACTOR_FLAG_CAP_3D, which the sticky power-up sets (docs/player.md: power-up 3 "sets actor flags 0xC000") |
| 0x83 | `SFX_BOUNCE` | 3 | actorCollideWorld: ball kind 0, and every actor that is not the ball (collide.c 819); options.c plays it as the sound-volume sample |
| 0x84 | `SFX_BOUNCE_BOWLING` | 1 | ball kind 1 |
| 0x85 | `SFX_BOUNCE_POWER` | 1 | kind 2 |
| 0x86 | `SFX_BOUNCE_BEARING` | 1 | kind 3 |
| 0x87 | `SFX_BOUNCE_BEACH` | 1 | kind 4 |
| 0x89 | `SFX_BOUNCE_CBALL` | 1 | kind 6 |
| 0x88 | `SFX_BOUNCE_SNOW` | 2 | actorCollideWorld for the ball while grown (`growth != 0`, power-up 11); bulletSnowballEnd |
| 0x8B | `SFX_BALL_HIT` | 2 | ballHit, ballDestroy (on the ball) |
| 0x5B | `SFX_BALL_HIT_SLOT` | 3 | ballHit, ballDestroy, on `BallState.sfx[1]` ("[1] hit") -- with 0x8B: **ruling** on telling the two apart |
| 0x67 | `SFX_ROLL` | 3 | ballUpdate on `BallState.sfx[0]` ("[0] rolling"); bulletSetup for a rolling bullet |
| 0x114 | `SFX_BALL_GONE` | 4 | ballDestroy and ballShatter, on `gPlayer.sfx` |
| 0x8C | `SFX_GARIB` | 3 | garibsUpdate and the gball bullet pass it to garibCollected (the garib pickup) |
| 0x110 | `SFX_ALL_GARIBS` | 1 | garibCollected when `PSTAT_GARIBS == gGaribTotal` (5000 points) |
| 0x8F, 0x10D | `SFX_EXTRA_LIFE_1`, `_2` | 2 | gainLife's two jingles |
| 0x93 | `SFX_PICKUP` | 1 | collectsUpdate: a Collect picked up (PSTAT_CAST set from it) |
| 0x92 | `SFX_POWERUP` | 4 | powerUpStart, four of the power-ups' starts |
| 0x13D | `SFX_WARP_IN` | 1 | actorTouchWarp |
| 0x13E | `SFX_WARP_OUT` | 1 | actorWarpUpdate, where the actor comes out |
| 0x14E | `SFX_LEVEL_EXIT` | 3 | levelExitObjUpdate and levelTransition, timed by gWarpTimer |
| 0xD4 | `SFX_MENU_MOVE` | 12 | menuNavigate on MENU_INPUT_DOWN/UP; the same in selLang, timeTrial, nameScr |
| 0xD8 | `SFX_MENU_SELECT` | 7 | menuNavigate on MENU_INPUT_SELECT |
| 0xD9 | `SFX_MENU_BACK` | 4 | menuNavigate on MENU_INPUT_BACK |
| 0xB3 | `SFX_PAUSE` | 5 | playerControls on Start (pausing); pauseMenuUpdate moving the cursor |
| 0xB4 | `SFX_PAUSE_CHECKPOINT` | 3 | pauseMenuUpdate stepping the checkpoint choice; tipPanelUpdate |
| 0xB5 | `SFX_PAUSE_SELECT` | 1 | pauseMenuUpdate on A |
| 0xA8 | `SFX_POUND` | 4 | playerSetState(PLAYER_STATE_POUND); ballCarry, playerCanEnterState, playerStateUpdate: check each before naming them |
| 0x98 | `SFX_EDGE_CLIMB` | 1 | playerSetState(PLAYER_STATE_EDGE_CLIMB) |
| 0xA7 | `SFX_TAKE_BALL` | 3 | playerSetState(PLAYER_STATE_TAKE_BALL); two more sites to check |

Left as numbers: the enemy and boss sounds (one function each:
`nmeUpdateTracey` 0x27..0x2A, `fearBossUpdate` 0x3D..0x43, ...; named only
by the enemy that plays them, which says nothing about the sound), the
shared ones whose sites disagree (0x13: the hop on the ball and nmeJump
and the carnival boss; 0x6A: six bullet ends and two bosses; 0xF8: jalloc's
error beep and a cameo; 0x1B), and the rest with one site and no telling
context. 0xE8/0xE9, 0x115..0x117 (underwaterUpdate) could be named once
that function's branches are read.

---

## E. Not worth naming

The boundary applied: a literal is a name only when the value stands for a
member of a set (a kind, state, id, bit, index); a magnitude stays a
number even when it recurs, unless one value is clearly one shared setting.

Left as numbers, for example:

- **Tuning returned or assigned by kind**: `ballPushSpeed` 7/6/5/8 and
  `func_801B150C` 14/7/8.4 -- the switch labels become BALL_KIND_*, the
  speeds stay.
- **Timers, counts, alphas, colours, positions** (slots.md "Counted or
  ordered" and "Quantities"): `Player.stateLock` (27 values; 2000 = "until
  landing" is the one candidate, `stateLock` 2003 in HURT, docs/player.md),
  `GameState.fade` / `fadeTarget` (0x12C = 300, a fade length used 28
  times: the one value that might earn `FADE_FRAMES`), `NmeAi.stepTime`,
  `Actor.alpha`, `ScreenSpr.r/g/b/a`, `textPrint#0..5` (x, y, colour),
  `screenFadeSet#*`, `sfxPlay*` volume/pan/pitch (`SFX_CENTRE` 0x80 already
  exists in sound.c for pan; making it shared is optional), `quakeStartAt`,
  `ribbonQueue`, `gViewFovTarget`, `gViewFar`.
- **Sizes**: `jalloc#0`, `memcpy#2`, `memZero#1`, `eepDelay(10000)`.
- **Random ranges**: `randInt#0` and the comparisons of `randInt()` (65
  sites: chances out of N).
- **Per-model clip numbers**: `ActAnim.seg` (209), `animPlay#1` (275),
  `ActAnim.ended` (53): an animation index means something only for one
  model; naming them would need a table per model (a later project).
- **Level data ids**: `platFind#0`, `platFindNext#1`, `Plat.id`,
  `platIdGoToStop#*` (ids written in the level files), `musicPlay#0` (song
  numbers; the songs are assets with no names in the ROM, musicPlay's case
  labels only select ROM ranges), `Condition.value` (per condition kind).
- **Stream cursors**: `landOp*#1*` (`*p += 4`: the reader's step).
- **Field masks**: `Texture.fmt & 7`, `masks/maskt & 0xF`.

---

## F. Unknown (the evidence does not show the meaning)

| slot (owner, group) | sites | values | what is known |
|---|---|---|---|
| F1 `ActStats.state` / `playerSetState#0` / `playerCanEnterState#0` / `prevState` unnamed player states (player.h, B) | ~110 | 9, 12..16, 30, 31, 33, 37..41, 43, 44 | notes/subsystems/player.md "Not named yet": 9 Z with the ball; 14 sets the ball's upward speed (ballPushSpeed on entry); 16 shares THROW_LONG's body; 30 the ball thrown up; 31 ball in reach; 33 pitch turned (swimming?); 37..39, 44 the other glove; 40 riding an enemy; 41 the robot of level 0x28; 43 (0x2B) entered after 400 idle frames with the ball or by R with the ball (player.c 1943, 1950). Not enough for names except perhaps 41 and 43: owner's call |
| `State.cur` (menu.h, C) | 73 | 0..4 | the cursor row of each menu screen; differs per screen (slotsel, options, difficulty): per-file constants at most |
| `NmeAi.unk188` (nmeai.h, B) | 72 | many | a per-type scratch counter/state (Crumpet 1/2, Cancer 9/10/30, Robot 1000, ...) |
| `Actor.unk22` (actor.h, B) | 43 | 0, 1, 2, 10 | 2 set by nmeKill (dead), 1 by bulletNew and ballInit, 10 by player.c 3071 for an enemy taken by the other glove (playerRestoreGlove tests it): likely an actor life state; needs one more reading |
| `Player.unk23` (player.h, B) | 37 | 0, 5, 7 | 0 is tested with "holds the ball" (playerHoldsBall); 5 playerLetGoRide, 7 func_801B13CC |
| `D_801EFCFC` (landload.h, B) | 36 | 0, 2 | 2 set by levelExitObjUpdate and caveUpdate, tested by playerCanEnterState and ballUpdate |
| `sTextureMode` (main.c, A) | 37 | 0, 2 | picks render-mode words in gfxSetRenderMode |
| `gDemoMode` (main.h, A) | 23 | 0..3 | the attract demo's phases |
| `sPausePrompt`, `sPauseLines[]`, `sSlotPrompt`, `sRecordsPage`, `sTitleCursor` (game.c, slotsel.c, records.c: statics, C) | 99 | 0..5, -1 | file-local UI state machines; `static` enums in their own files if the reading supports it |
| `Condition.value`, `PlatPath.reached` (puzzle.h, platform.h, B) | 39 | -1..4 | depends on the condition kind (COND_*) |
| `nmeSetStep#1` (nmeai.h, B) | 29 | 0..7 | a program step index |
| `Player.gait` (player.h, B) | 17 | -1..3 | "gait (-1/0/1/2) by speed picks the clip" (docs/player.md): ordered speeds, E rather than names |
| `NmeAi.shotMode` (nmeai.h, B) | 11 | 1, 2 | stored only |
| `Camera.unk1A4`, `Camera.unk178` (camera.h, A) | 17 | 0..2 | |
| `Garib.state` 2, 0xC; `Garib.unk0F` (collect.h, B) | 10 | | 2 and 0xC are outside GaribState |
| `SfxSlot.sound` (sound.h, A) | 14 | 0x1C, 0xA0, 0xDF | sound ids compared (D) |
| `gSaveSlotIndex` 5, 6 (savegame.h, A) | 8 | | 6 slots 0..5; 6 = none? (namescr/menu): check |
| `actorLoadModel#5`, `actorThrowPieces#2`, `pclBurst#1` | 47 | | counts and model-part indices |
| `Tip.state`, `Vent.unk08` (cases 0..10), `Vent.unk0C` (worldobj.h / landload.c, B) | 26 | | the vent types of the level files: needs the land-file format reading |
| `PlatSpin.unk10`, `Quake.flags`, `BuzzerNode.flags`, `MdlSpr.unk16`, `Camera.unk1CC`, `BallState.unk10C`, `D_80201004`, `Player.unk55C` | ~50 | | the unnamed flag words of C |
| `GameState.starFade`, `D_801E7468`, `ActStats.unk30`, `BallState.unk104`, `Player.unk16`, `Player.unk510` | ~65 | | |

---

## Functions whose meaning this shows

- **`func_801B150C`** (ball.c): the ball's `beh->moveSpeed` while Glover has
  it in PLAYER_STATE_BALL -- player.c calls it every frame of that state's
  body (player.c 1957, the `case PLAYER_STATE_BALL` of
  playerStateUpdate's switch at 1929): 14 under POWERUP_FAST, else by ball
  kind (7, CBALL 8.4). That is what `ballPushSpeed`'s comment claims for
  ballPushSpeed, but **ballPushSpeed is called once, on entering state 14**
  (playerSetState's `case 14`, player.c 1301), which the notes describe as
  the ball being bounced. So: `func_801B150C` -> `ballPushSpeed`
  (evidence: the BALL state body), and the current `ballPushSpeed` ->
  something for state 14 once 14 has a name. **Owner's ruling**: renaming
  ballPushSpeed is a correction of an existing name (notes/names/ physics
  table and include/ball.h's comment).
- **`ballBlendPalette(dst, src, t)`**, **`ballTextureMixKind(tex)`**: both
  take ball kinds (B1); the names are fine, the parameters become
  `BallKind`-valued.
- `gBallKindPotion` (above, B1): the name says potion; its values are
  POWERUP_* (7 BOWLING, 9 BEARING, 12) and powerUpStart takes them, so
  `gBallKindPowerUp` would be accurate.

## Owner's rulings needed

1. B1: `BALL_KIND_CBALL` (the texture's word) or a reading of "cball".
2. B7: `POWERUP_SNOW` / `POWERUP_CBALL` named from behaviour, against the
   model-name rule the other POWERUP_* follow.
3. B11, B12: adding the SDK's `G_IM_SIZ_*`/`G_IM_FMT_*` and `OS_TV_*` lines
   to include/PR/ (SDK headers), and dropping sound.c's private OS_TV_PAL.
4. `func_801B150C` / `ballPushSpeed` (above): the existing name looks
   attached to the wrong function.
5. D: 0x8B versus 0x5B (two "ball hit" sounds, one plain and one on the
   ball's hit slot); 0xA8/0xA7 have sites outside the state that names them.
6. F1: whether 41 (robot) and 43 (0x2B) are shown well enough for
   PLAYER_STATE_ names.

## Assignment for the apply round

A new enum is defined by the group that owns its header; a literal site is
changed by the group that owns its file (one editor per file). Groups:
**A** core+audio+render (main sched prof jalloc lzss crc maths input
savegame debug memmap libsn sound audioinit sfxdata src/audio/* draw texbank
objbank anim camera light shadow water particle), **B** player+physics+
enemies+world (player actor collide ball nme nmeai nmetype bullet landload
platform collect puzzle wind spike worldobj levplat), **C** flow+frontend
(game levelcode cameo cheat menu slotsel title records options namescr
screen text messages).

| new constants | header | defined by | sites in files of |
|---|---|---|---|
| B1 `BALL_KIND_*` | ball.h | B | B (ball, collide, nmetype, nmeai, bullet, collect, nme, player), C (game.c 2839 `ballTextureMixKind(6)`, `ballBlendPalette`) |
| B2 `ACTOR_KIND_PLAT/LAND/COLLECT/WATER/BKG_ANIM` | actor.h | B | B (landload, levplat, collect), A (draw.c 471) |
| B3 `EXIT_FLAG_*` | game.h | C | C (game, levelcode, cameo, title), A (sound, main), B (levplat) |
| B4 `NME_COND_*` | nmeai.h | B | B (nmeai) |
| B5 `OBJ_BANK_*` | objbank.h | A | A (objbank, main), C (game, menu) |
| B6 `CAMEO_TARGET_*` | cameo.h | C | C (cameo) |
| B7 `POWERUP_SNOW/CBALL` | collect.h | B | B (collect, player, ball, bullet, nmetype, actor), C (cheat, cameo, game, levelcode) |
| B8 `PLAYER_HIT_CRUSH` | player.h | B | B (collide, nmetype) |
| B9 `AXIS_*` | maths.h | A | A (maths, input, light, water, debug), B (actor, player, ball, bullet, nme, nmetype, platform, wind, worldobj, levplat), C (cheat) |
| B10 `INSTR_FLAG_*` | nmeai.h | B | B (nme, nmeai, nmetype) |
| B11 `G_IM_SIZ_*` | PR/gbi.h | A | A (objbank), C (screen, game) |
| B12 `OS_TV_*` | PR (os.h) | A | A (main, sched, sound), C (game, menu, cameo, levelcode) |
| D `SFX_*` | sound.h | A | every group (sections.md lists each site's file) |

Section A's sites follow the per-file group column of its table; the
headers already define those constants.
