# The flow subsystem

Files: src/game/game.c (the mode screens, level load and free, HUD set-up,
level exits, pause menu), src/game/levelcode.c (each level's own code, the
bosses, the level clock), src/game/cameo.c (cameos: the scripted
sequences a level file declares), src/game/cheat.c (cheats),
src/game/debug.c (debug keys, screenshots, demo records). The names and
their evidence are in notes/names/flow.tsv; the mode handlers themselves are
phase 1's (notes/names/core_modes.tsv, notes/CALL_TREE.md).

## The main records

| record | what |
|---|---|
| `GameState gGameState` | mode, level, prevLevel, world (0 hub, 1..6), prevWorld, worldDone[7] (boss beaten), fade/fadeTarget (the fade plane's alpha), starFade/starFadeTarget (the fade star), exitReason, exitFlags (bit 0 exit pending, bit 1 it counts), cameoActive, errorText, caveStep, language (0 English, 1 French, 2 German), exitObj. unk10 is stored by func_8014D61C and read by nothing matched. |
| `Level gLevels[48]` | name ("HUB 1" .. "OUTRO"), objBank, progressIndex (the save slot's bit and the best-time index), sfxRange, song, timeLimit (-1 none) |
| `World sWorlds[7]` (static in game.c) | objBank, texBank, levels[5] (stages [0..2], boss [3], bonus [4]), backdrop bitmap |
| `Difficulty gDifficulties[3]` | lives, garibsPerLife, scorePerLife, by the save slot's difficulty (unk11: 0 EASY, 1 NORMAL, 2 TIME TRIAL, the strings of messages.c's D_801EADB0) |
| `LevelBest gBestTimes[32]`, `gBestTimesDefault` | best time and initials by progressIndex |
| `Backdrop` (was ObjC) | the "Backdrop" records of the list gBackdrops: tex, depth (sort key), alpha |
| `Seq`, `CameoInst`, `CameoList gCameos` | the level's "Cameo" records and their "CameoInst" instructions |
| `Cheat gCheats[26]`, `CheatNote gCheatNotes[4]`, `u32 gCheatsOn` | the cheat table, the notes the code buttons play, the switch bits |
| `gFadePlane`, `gFadeStar` | the two fade actors ("fadeplane.ndo", "fadestar.ndo", fadeCreate) |

The level indices that matter (gLevels' own names): 0..7 "HUB 1".."HUB 8",
8 "CAVE", 9 "ASSAULT COURSE", 10..41 the six worlds (five each: three
stages, BOSS, BONUS; space has "SPBTWEEN" 39 and "SPACE BOSS 2" 40 before
its bonus 41), 0x2A "WAYROOM", 0x2B "PRESENT", 0x2C "FLYTHRU", 0x2D
"FLYTHRU2", 0x2E "INTRO", 0x2F "OUTRO". levelGetWorld maps them to worlds.
(Several older comments in the code called level 8 "the hub", 0x2E "the
hub's cutscene" and 0x2F "the ending"; the table says CAVE, INTRO, OUTRO,
and the comments now do.)

## Life cycle

1. Boot: mainproc calls initLevelSystems (22 list resets), gameLoop starts in
   mode 1 (doMenu).
2. The front end ends in stNewLevel(level) (via gameInitNew or
   gameInitFromSlot for the run's counters): initLevelSystems, the demo
   buffer ("reckey") or a demo, loadLevel, the HUD sprites and meters, mode 4
   (5 from level 0x2E up).
3. loadLevel: banks (the world's and the level's), the HUD/effect bitmaps
   (gTex*), the controller diagram in demo playback (gPadSprites,
   gShowPadSprites), levelSetup ("IMP:level:%d": player, ball, camera,
   landscape parse), the level's song and draw distance.
4. Each frame in modes 4/5: levelUpdate (with cameoUpdateAll, levelCodeUpdate
   = the level's own function + the clock, cheatNameScroll), then
   func_80180A80 (debugControls, pauseMenuUpdate, cheatCodeDraw, the
   listener), levelTransition, and gameOverUpdate while gGameOverTick is set.
   Exit objects (Plat.unk18 != 0) run levelExitObjUpdate from the platform
   code.
5. Exit: anything calls levelExitRequest(reason, freeze, counts). Once the
   fade is done (func_8014D5E0) levelTransition times the level (gLevelTime),
   frees it (freeLevel2) and switches on exitReason.
6. The next mode's handler (eolScn, eowScn, func_80121FCC/func_80122D68,
   ...) ends in stNewLevel again.

### Exit reasons (levelTransition)

| reason | from | next |
|---|---|---|
| 1 | exit of kind 1 | mode 7 (eolScn), level + 1 |
| 2 | exit of kind 2 | mode 8, level + 1 (0x26 turns on demo playback) |
| 3 | the warp (gWarpTimer: the ball's goal, cameo target -6) | worldDone[world] = 1, mode 9 (eowScn), then the wayroom if bonusLevelOpen, else the hub level in the save slot (HUB 8 with OPEN PORTALS) |
| 4 | | mode 7, the world's bonus level |
| 5 | the clock ran out | mode 7, the wayroom |
| 6..11 | the hub's portals | mode 10, the wayroom of world 1..6 |
| 12 | | mode 8, the CAVE |
| 13 | pause menu "RETURN TO CASTLE" | mode 8, the slot's hub level |
| 14 | mode 5's button (gameLoop) | from the INTRO to HUB 1 |
| 15 | pause menu "QUIT GAME", the fly-throughs | mode 1 |
| 16..20 | | mode 8, world level [reason - 16] |
| 21 | | mode 8, ASSAULT COURSE |
| 22 | caveUpdate, all seven crystals placed | mode 8, OUTRO |
| 23 | time trial: the clock ran out | |
| 24 | pause menu "RESTART" (time trial) | mode 8, the same level |

Afterwards levels 0x2C/0x2D go to the front end, 0x2B to mode 14, and in
time trial (difficulty 2) a new best time goes to the front end's banner,
otherwise to timeTrial (mode 15).

## The end of the game

caveUpdate (level 8) carries the crystals; with seven placed the platforms
rise and exit 22 starts the OUTRO (outroUpdate: the wizard's fireball, the
"wizend2.bmp" white-out), which hands over to outroSummary
("CONGRATULATIONS!", missed bonus levels), then setFlythr2: FLYTHRU2
(flythru2Update) runs the credits and, when the save slot's unk08 bit 29 is
set, shows each cheat's name and code in turn. (Its loop means "every world's
bonus garibs" but zeroes the flag on every pass, so only world 6's bit
counts.)

## The cheats

Entered in the pause menu (pauseMenuUpdate calls cheatEnterUpdate from tick
7 to 999, not on bonus levels or level 40) with the four C buttons, each
playing a note (gCheatNotes). Eight digits; cheatMatch looks the code up in
gCheats; cheatThrow (gated by cheatAllowed) flips bit n of gCheatsOn for a
switch and prints "%s ON!"/"%s OFF!", or prints the name of a one-shot.
Digits: Pad.pressed[10..13] are C-left, C-right, C-up and C-down (input.c's
gPadButtonMasks: 0x0002, 0x0001, 0x0008, 0x0004), and cheatButtonDigit maps
them to 2, 3, 1, 0: C-down 0, C-up 1, C-left 2, C-right 3 (CHEAT_DIGIT_* in
include/cheat.h). Drawn as glyphs 0xAA..0xAD for digits 2, 3, 1, 0
(cheatCodeDraw). (Corrected 2026-12-10: this line had the buttons in the
wrong order; docs/frontend.md follows the code.)

| n | name | code | what the code shows |
|---|---|---|---|
| 0 | LOCATE GARIBS | 2 1 3 0 2 1 2 2 | on by itself on EASY (stNewLevel) |
| 1 | CALL BALL | 1 2 2 1 3 2 0 1 | debugControls: a button brings the ball to the player; refused in level 8 |
| 2 | CHECKPOINTS | 0 0 3 2 1 1 0 2 | the pause menu's checkpoint line lists every checkpoint |
| 3 | INFINITE LIVES | 1 1 1 1 1 3 0 3 | |
| 4 | POWERBALL | 1 0 1 0 1 0 2 1 | power-up 8 on/off |
| 5 | CONTROL BALL | 2 3 2 3 1 0 3 3 | func_8011BCB8 each frame (bit 5) |
| 6 | INFINITE ENERGY | 3 3 0 3 3 3 1 2 | |
| 7 | ENEMY BALL | 2 0 1 3 2 2 0 0 | the ball takes an enemy model by world (gCheatEnemyBall) |
| 8 | LOW GRAVITY | 2 2 1 2 3 1 1 1 | D_801ED680 halved |
| 9 | BIG BALL | 0 0 1 0 0 2 3 0 | ball radius 20 |
| 10 | FISH EYE | 2 3 2 3 2 3 2 3 | field of view 0x78 |
| 11 | CAMERA ROTATE R | 2 3 1 1 0 3 0 3 | one-shot: turns the vector D_801EC7B0 about z by -45 degrees |
| 12 | CAMERA ROTATE L | 3 0 3 0 1 1 3 2 | one-shot: the same by +45 degrees |
| 13 | MAD GARIBS | 0 3 0 1 2 0 2 1 | the garibs' sprites swapped |
| 14 | DEATH SPELL | 1 2 2 2 2 1 3 1 | grant: power-up 1 for 1000 frames; not on boss levels |
| 15 | FROG SPELL | 0 2 0 0 2 0 1 2 | grant: power-up 2; not on boss levels |
| 16 | HERCULES | 0 0 0 2 2 0 3 2 | grant: power-up 4 |
| 17 | SPEEDUP | 2 2 3 1 3 2 0 0 | grant: power-up 5 |
| 18 | BOOMERANG BALL | 3 1 1 1 1 2 2 0 | grant: power-up 0xD |
| 19 | VANISH BALL | 0 0 2 2 1 1 0 1 | grant: power-up 0xE |
| 20 | FROGGY | 1 3 0 3 1 2 2 1 | grant: D_8028FBD8.unk540[2] = 1000 |
| 21 | SECRET CHEAT | 0 1 3 3 0 2 3 3 | level 0x13 alternates its texture banks (loadLevel, bit 21) |
| 22 | ALL CHEATS OFF! | 0 0 0 0 0 0 0 0 | one-shot: throws every switch off, D_801EC7B0 back to (0, 1, 0) |
| 23 | LEVEL SELECT | 1 1 1 2 2 3 2 3 | |
| 24 | OPEN PORTALS | 1 3 3 0 2 0 1 3 | exits to the hub go to HUB 8 |
| 25 | OPEN LEVELS | 0 0 2 1 1 1 3 0 | bonusLevelOpen is 1; stNewLevel drops the wayroom's objects 1..3 out of the world |

loadLevel clears bits 7..10 and 20 (ENEMY BALL .. FISH EYE, FROGGY) at every
level. nmetype.c plays cheat codes too (an enemy reads gCheats' codes
as gCheats[n].code and plays gCheatNotes: the hub chickens' tunes).

## Debug (debug.c)

debugControls reads controller record 4 (D_801FAA90[4]): next/previous
platform warp (gDebugWarpPlat), the D_802978E8 vectors, the song, light
tweaks, CALL BALL, and with D_801EC7F0 == 1 (recording) writes the demo to
"c:\n64\oddballs\incbins\records\%s.moo" on the PC host and quits.
takeScreenShot writes "c:\n64%04d.bmp"; texBlur animates "restart.bmp".

## Left unnamed, and why

- func_8011C7F0 (a one-line wrapper of freeBackdrops, no caller),
  func_8011C870, func_8011FD64 (resets of a few counters), func_801282BC
  (a doMenu-like driver labelled "u3dtg", no caller found), func_80180A80
  (levelUpdate's companion: debug keys, pause menu, cheat code, listener),
  func_80181DC8 (a colour curve), func_80181FC4/func_80182018 (model-node
  flag). Named in refactor step 2: nextLevelStart / wayroomStart (gameLoop's
  mode 8 and 10 handlers: identical one-liners), screenSprFree (was
  func_8011FF08).
- `Cam D_802978E8`: written by flow, debug keys and one enemy; nothing
  matched reads it.
- `Seq`: the ROM tag is "Cameo", but landload.c (world) has a local
  `Cameo` type for the same record, so the name is taken. Request below.
- GameState.unk10 (stored by screen.c only), most screen sprites
  (D_801F92F8, D_801F9280, D_801F9370, D_801F9548), the UNKNOWN fillers.
  Named in refactor step 2: gCamColSphs / gCamColSphEye / gCamColSphLook
  (was D_801E76B0, the "CamColSph" records), the boss levels' state
  (sCarnival*, sFear*, sSpace*, gSpaceShield, gBossWeapon, sBossProp).

## Round 3 (2026-12-12)

Named (flow.tsv, "round 3"): u3dtg (was func_801282BC, by its startDrawing
label), resetIdleAndPotion (func_8011FD64), sEndingTick (the cave ending ->
outro -> summary counter), sCaveBoltSfx, gEolScoreSpr, gEolTrophySpr,
sGameOverText, sOutroFireballCentre, sU3dtgRepeat, sU3dtgPrevFov,
gCanLocateGaribs, gModeTicks (was D_80201004: frames, paused ones too), the
HUD's ScreenSprs loadLevel builds (gHudBossBars, gHudHealthFull/Empty,
gHudLivesSpr, gHudGaribSpr, gHudTubeSprs), and the members of the views
Unk80299244 (cornerY, sizeY: a Wind) and Unk8029F458 (pixels, palette: a
Texture). hardcoded_syms.txt's D_801F21DC (gCheats + 0x20) is retired:
nmetype.c spells gCheats[n].code.

Still unnamed: func_8011C7F0 and func_8011C870 (above); D_801F92F8 (one
ScreenSpr three modes reuse for unrelated pictures: the title logo, the
level clock, the end-of-level clock line); D_801F9370 (only unlinked);
D_801E7462 (read by player.c's footsteps, never written); D_801E7660
(written once, never read); D_801E76FC (read, never written); the UNKNOWN
words; CameoInst.arg.s.unk00/unk02 (three meanings by opcode: base and
random range, animation and loop, actor and sphere); GameState.unk10
(screenFadeSet's fifth argument, stored, never read).

## Requests and rulings

- world: landload.c's local `Cameo` is the shared `Seq`; with it
  dropped, `Seq` can take the ROM's name `Cameo`.
- frontend: `setFlyThru` was asked for; the label is "setflythru" (one word
  in the ROM), and its twin is "setflythr2", so the table has `setFlythru` /
  `setFlythr2`. D_801ED408 is named gShowPadSprites, not an inventory flag:
  it is set only with the controller-diagram sprites loaded for demo
  playback, and the HUD draws exactly those sprites when it is set
  (screen.c's comment calls it an inventory screen).
- render: D_80297BF0 is named gTexAiRipple after the bitmap bound into it
  ("ai_ripple.bmp") rather than "splash".
- tools/rename.py: a member rename does not reach a definition whose struct
  holds a union with a nested struct (the regex allows one level of braces):
  CameoInst's definition was renamed by hand, identically to the rows.
  `rename.py status` reports member rows as pending even when applied.
  After the merge with main's fixed tools the definition pass does reach
  CameoInst, but it also renamed the nested `arg.s.unk00/unk02` to `op` /
  `frame` (same names as the outer members): put back by hand. And a merge
  that leaves an old name only in comments counts the row as applied, so
  those comments stay stale: they were renamed by a word pass over the
  table's pairs.
- frontend named the options sliders gSfxVolume / gMusicVolume
  (D_801E65C0/C4), so the values pauseMenuUpdate eases toward them are
  gSfxVolumeNow (D_801E765A, was gSfxVolume here) and gMusicVolumeNow
  (D_801E7658: channel 2 is the music by frontend's evidence).

## Refactor step 2 (2026-12-10)

The four files read as production code: include/game.h has the enums
(GameMode, LevelId, WorldId, ExitReason, DifficultyLevel, Language),
include/cheat.h CheatId / CHEAT_BIT / CheatDigit and the Cheat record,
include/cameo.h CameoOp. Everything only one file uses is static where the
bytes allow (notes/matching/<file>.md says what could not be). Game modes 3
and 11 are tested by gameModeHasWorld and set by no store in the C (menu.c's
cheatStart takes 15 or 2 from its callers). The matching notes that stood in
the sources are in notes/matching/{game,levelcode,cameo,cheat}.md.
