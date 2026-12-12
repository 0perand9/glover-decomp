# Front end, HUD, text, cheats

The menus, the in-level HUD and pause menu, the text printer and the
languages, and the cheat codes.

Main sources: [`../src/game/menu.c`](../src/game/menu.c) (the menu state
machine, fades, foreground objects, logos),
[`../src/game/title.c`](../src/game/title.c),
[`../src/game/slotsel.c`](../src/game/slotsel.c),
[`../src/game/options.c`](../src/game/options.c),
[`../src/game/records.c`](../src/game/records.c),
[`../src/game/namescr.c`](../src/game/namescr.c),
[`../src/game/screen.c`](../src/game/screen.c) (2D sprites, backdrops, the
screen fade, the HUD, screen debris),
[`../src/game/text.c`](../src/game/text.c) (the text printer),
[`../src/game/messages.c`](../src/game/messages.c) (every message, in three
languages), [`../src/game/cheat.c`](../src/game/cheat.c),
[`../src/game/game.c`](../src/game/game.c) (pause menu, level select, end
screens). Notes:
[`../notes/subsystems/frontend.md`](../notes/subsystems/frontend.md),
[`../notes/subsystems/flow.md`](../notes/subsystems/flow.md).

## The menu machine

`gameLoop` runs `doMenu` ([menu.c](../src/game/menu.c)) in mode 1. On its
first tick it sets up the scene (a light, fog, and for every state except 0
the backdrop "backgr.bmp"). On every tick it turns the pad into a
`MenuInput`: 0/1 stick down/up (repeating every 6 ticks), 4 A or Start,
5 B, 6 nothing. A and B count only once the screen's objects have settled.
Then it calls `menuRunState` and `menuFadeUpdate`.

`gMenuStates[13]` holds one `State` per screen. A `State` has **seven handler
slots**, a cursor, an item count and up to ten `MenuItem`s (kind, x, y,
`onLeave`, `next` state). `menuRunState` calls `funcs[gMenuStep](input,
state)` and skips empty slots. A handler that returns non-zero advances
`gMenuStep` (`menuNextStep`). After slot 6 the state becomes the queued
`gMenuNextState` (13 means none).

A screen usually has this shape:

- **init** (slot 0 or 1): open the fade (`menuFadeOpen`), build the objects,
  start the swing-in (`fgSwingInit`);
- **update** (a middle slot, every tick): draw, read input, `fgSwingArrive`.
  Most screens call `menuNavigate`, which eases the cursor sprite
  ("glob01.bmp") to the current item, moves the cursor on up/down, queues
  `items[cur].next` on A (sound 0xD8) and state 1 on B (sound 0xD9);
- **exit** (the last slot): keep drawing and swing the objects out
  (`fgSwingLeave`) until the fade has closed (`gMenuFadeDone`), then free
  the screen and call the chosen item's `onLeave`.

Pieces every screen shares:

- **The fade** (`menuFadeClose`/`menuFadeOpen`): two sprites ("fade1.bmp",
  "fade2.bmp") that slide together or apart, 16% faster each tick.
- **Foreground objects** (`gFgObjs`, "FGObj"): 3D banners
  ("newwave.ndo"), the glove ("newglove.ndo"), boxes ("titleboxb.ndo").
  They swing in from 300 units away with three bounces, staggered, and
  swing out fading. The draw pass draws them last
  ([rendering.md](rendering.md#the-draw-pass)).
- **Text** through `textPrint` with the strings of
  [messages.c](../src/game/messages.c), indexed by `gGameState[0].language`.

### The 13 screens

| state | screen | handlers (slot: function) | items lead to |
|---|---|---|---|
| 0 | boot logos | 0 `logoScreens` ("n64.bmp", "licence.bmp"), 1 `setPresent` ([cameo.c](../src/game/cameo.c): the attract level 0x2B) | |
| 1 | title: START, PRACTICE, OPTIONS, TIME TRIAL | 0 `titleEnter`, 1 `initTitleWait`, 2 `titleStartSway`, 3 `titleUpdate`, 6 `titleExit` | a hidden item, LEVEL SELECT, shown only with the LEVEL SELECT cheat (bit 23 of `gCheatsOn`, `titleUpdate`) → 9; START → 2; PRACTICE → 11; OPTIONS → 3; TIME TRIAL → 12; 600 idle ticks → 7 |
| 2 | save slots (six), CONTINUE, NEW GAME, COPY/PASTE SLOT, CANCEL, the erase prompt | 0 `slotSelInit`, 3 `slotSelUpdate`, 6 `slotSelDone` | CONTINUE → 8; NEW GAME → 5 (empty slot) or the erase prompt; COPY → `slotSelCopyToggle` |
| 3 | options: music and sound sliders, CREDITS, HI SCORES | 1 `optionsInit`, 2 `optionsStartSway`, 3 `optionsUpdate`, 6 `optionsExit` | CREDITS → 6; HI SCORES → 4 |
| 4 | records: HI SCORES and each world's BEST TIMES | 0 `recordsInit`, 1 `recordsUpdate`, 3 `recordsExit` | → 3 |
| 5 | name entry ("ENTER YOUR NAME", or "NEW BEST TIME!") | 0 `initNameScr`, 1 `nameScrUpdate`, 2 `nameScrExit` | end → 10; back → 2 |
| 6 | credits (scrolling `CreditLine`s) | 0 `creditsInit`, 1 `creditsUpdate`, 2 `creditsExit` | end → 1; back → 3 |
| 7 | demo | 3 `titleDemoStart` | levels 10, 16, 20, 25, 30 or the fly-through, in turn (`gDemoIndex`) |
| 8 | continue | 3 `contGameStart` → `actContGame` | the slot's game |
| 9 | level select | 3 `levelSelectStart` → `cheatStart(2)` | mode 2 |
| 10 | difficulty: EASY, NORMAL | 2 `difficultyInit`, 3 `difficultyUpdate`, 4 `difficultyExit` → `actStNg` | a new game: the name goes into the slot, level 0x2E (INTRO) |
| 11 | practice | 3 `practiceStart` | slot 6, level 9 (ASSAULT COURSE), `gPracticeMode` |
| 12 | time trial | 3 `timeTrialStart` → `cheatStart(0xF)` | mode 15 (`timeTrial`) |

The game returns to the front end at state 1 after practice and the end of a
time trial, and at state 5 for a new best time. `killTitle` tears the front
end down on every way out.

**Difficulty** is the save slot's `unk11`: 0 EASY, 1 NORMAL, 2 TIME TRIAL
(the strings of `D_801EADB0` in [messages.c](../src/game/messages.c)). EASY
turns on LOCATE GARIBS by itself (`stNewLevel`). TIME TRIAL gives every
world level a clock ([levelcode.c](../src/game/levelcode.c)) and its own end
screens.

**Language** (mode 14, `selLang` in [game.c](../src/game/game.c)): English,
French or German (`gGameState[0].language`, 0..2). Every message table in
[messages.c](../src/game/messages.c) has three columns. On this USA ROM
`selLang` sets English and goes straight to the front end whenever the TV
type is NTSC or MPAL, and a PAL console never gets past `mainproc`. So the
language screen cannot be reached, though its code and the French and German
text are in the ROM.

The debug screen's build tag is in [messages.c](../src/game/messages.c):
"V25 08AUG98".

## 2D drawing: screen.c

| thing | record | what |
|---|---|---|
| screen sprites | `ScreenSpr` (`gScreenSprs`) | a picture drawn through an SDK `Sprite`, tiled into "bit-%d" bitmaps (`screenSprBuild`, `screenSprTile`), sorted by depth. Drawn in two passes around the text: `hudDraw` (those marked `belowText`, then the HUD) before `textQueueDraw`, `screenSprDrawOver` after. `screenObjInit` ([maths.c](../src/game/maths.c)) makes one from a texture name |
| world sprites | `Spr` (`gSprs`) | billboards in 3D (garibs, hint-givers, sprite particles): position, scale, RGBA and an animation from a `WidgetDesc` (`sprAnimStart`, `sprAnimStep`). Drawn by the draw pass (`sprDrawList`): distance cull, projection, fog fade |
| backdrops | `Backdrop` (`gBackdrops`, "Backdrop") | scrolling or parented background layers (landscape opcode 0x99, or the front end), placed by `backdropPlaceAll`, drawn as texture rectangles by `backdropDrawAll` |
| the screen fade | `gGameState[0].fade` → `fadeTarget` | the alpha of the fade actor: `screenFadeOut`, `screenFadeIn`, `screenFadeIsOut`, `screenFadeIsIn`, `screenFadeSet` (a coloured flash); `screenFadeDraw` draws it last, `screenFadeUpdate` ([game.c](../src/game/game.c)) eases it |
| screen debris | `gDebris[40]` | sparkles, lives, rain, snow, "yes"/"no" pictures; `debrisSpawn`, `debrisBurst`, `debrisUpdateAll` |

### The HUD

`hudDrawStatus` ([screen.c](../src/game/screen.c)) runs in mode 4, except in
levels 0x27 and 0x2B..0x2D. It drives nine eased meters (`gHudMeters`) and
draws the score ("%8d" of `gPlayerStats[0]`), the health pips, the lives
("numlives01.bmp"), the garib count ("%d/%d"), and a boss's hit bar
("hitbar2.bmp", coloured per boss level in `stNewLevel`). While
`gShowPadSprites` is set (demo playback) it also draws the controller
diagram that shows which buttons the demo presses.

### The pause menu

Start pauses (`playerControls`, [input.c](../src/game/input.c)).
`pauseMenuUpdate` ([game.c](../src/game/game.c)) shows CONTINUE,
CHECKPOINT, RETURN TO CASTLE, QUIT GAME and, in time trial, RESTART (the
`D_801EACE4` table in [messages.c](../src/game/messages.c)). RETURN TO
CASTLE is exit 13, QUIT GAME exit 15, RESTART exit 24
([architecture.md](architecture.md#leaving-a-level-levelexitrequest-and-leveltransition)).
The pause menu eases the live sound levels toward the option settings, and
the cheat codes are entered in it (below).

## Text

[text.c](../src/game/text.c). Two fonts: 0 is the big font
("bigfinal.bmp", upper case) and 1 the help font ("helpfnt3.bmp"). Each is a
character map in glyph order, a bitmap per glyph, and offsets that
`textLoadFonts` relocates at boot.

`textPrint(x, y, r, g, b, a, scaleX, scaleY, font, string, ...)` queues a
`TextEntry` in `gTextQueue`. `graphicsThread` draws the queue
(`textQueueDraw`: `textSetPos`, `textSetColor`, `textSetScale`, then each
glyph through `gTextSprite`), and `gameLoop` frees the drawn entries
(`textQueueReap`). `textWidth` and `textCharWidth` measure text for
centring.

**Messages** ([messages.c](../src/game/messages.c)) is a data-only file: 19
tables of string pointers, each row a message in English, French and German
(for example `D_801EAB30`, "PRESS START"), plus the credits
(`CreditLine`, 199 lines) and the hint-givers' lines (`TipLine`, one table per
language, which `tipListInit` picks by language). Accented characters are
the character codes the fonts map, e.g. `\334` for Ü.

## Cheats

[cheat.c](../src/game/cheat.c). Cheats are entered in the pause menu
(`pauseMenuUpdate` calls `cheatEnterUpdate` between ticks 7 and 999, not on
bonus levels or level 40) with the four C buttons. Each press plays a note
(`gCheatNotes`) and adds a digit: C-left 2, C-right 3, C-up 1, C-down 0
(`cheatButtonDigit`, with the button order of `gPadButtonMasks` in
[input.c](../src/game/input.c)). After eight digits (or Z), `cheatMatch` looks the code
up in `gCheats[26]`, and `cheatThrow`, if `cheatAllowed`, either flips bit n
of `gCheatsOn` and prints "%s ON!" / "%s OFF!", or, for a one-shot, prints
its name and acts once.

The table from [`../notes/subsystems/flow.md`](../notes/subsystems/flow.md),
with what the code does for each:

| n | name | code | what the code does |
|---|---|---|---|
| 0 | LOCATE GARIBS | 2 1 3 0 2 1 2 2 | turned on by itself on EASY |
| 1 | CALL BALL | 1 2 2 1 3 2 0 1 | L brings the ball to Glover (`debugControls`); refused in level 8 |
| 2 | CHECKPOINTS | 0 0 3 2 1 1 0 2 | the pause menu's checkpoint line lists every checkpoint |
| 3 | INFINITE LIVES | 1 1 1 1 1 3 0 3 | `playerLoseLife` takes no life |
| 4 | POWERBALL | 1 0 1 0 1 0 2 1 | power-up 8 on/off |
| 5 | CONTROL BALL | 2 3 2 3 1 0 3 3 | a per-level routine (`func_8011BCB8`) each frame |
| 6 | INFINITE ENERGY | 3 3 0 3 3 3 1 2 | `playerDamage` takes no health |
| 7 | ENEMY BALL | 2 0 1 3 2 2 0 0 | the ball takes an enemy's model, by world |
| 8 | LOW GRAVITY | 2 2 1 2 3 1 1 1 | gravity halved |
| 9 | BIG BALL | 0 0 1 0 0 2 3 0 | ball radius 20 |
| 10 | FISH EYE | 2 3 2 3 2 3 2 3 | field of view 0x78 |
| 11 | CAMERA ROTATE R | 2 3 1 1 0 3 0 3 | one-shot: turns the up vector by -45 degrees |
| 12 | CAMERA ROTATE L | 3 0 3 0 1 1 3 2 | one-shot: by +45 degrees |
| 13 | MAD GARIBS | 0 3 0 1 2 0 2 1 | the garibs' sprite swapped |
| 14 | DEATH SPELL | 1 2 2 2 2 1 3 1 | power-up 1 for 1000 frames; not on boss levels |
| 15 | FROG SPELL | 0 2 0 0 2 0 1 2 | power-up 2; not on boss levels |
| 16 | HERCULES | 0 0 0 2 2 0 3 2 | power-up 4 |
| 17 | SPEEDUP | 2 2 3 1 3 2 0 0 | power-up 5 |
| 18 | BOOMERANG BALL | 3 1 1 1 1 2 2 0 | power-up 13 |
| 19 | VANISH BALL | 0 0 2 2 1 1 0 1 | power-up 14 |
| 20 | FROGGY | 1 3 0 3 1 2 2 1 | a 1000-frame player timer |
| 21 | SECRET CHEAT | 0 1 3 3 0 2 3 3 | level 0x13 alternates its texture banks (`loadLevel`) |
| 22 | ALL CHEATS OFF! | 0 0 0 0 0 0 0 0 | one-shot: every switch off, the up vector reset |
| 23 | LEVEL SELECT | 1 1 1 2 2 3 2 3 | the title's hidden level-select item (state 9) |
| 24 | OPEN PORTALS | 1 3 3 0 2 0 1 3 | exits to the hub go to HUB 8 |
| 25 | OPEN LEVELS | 0 0 2 1 1 1 3 0 | `bonusLevelOpen` is always true; in the wayroom `stNewLevel` drops platforms 1..4 out of the world |

`loadLevel` clears bits 7..10 and 20 (ENEMY BALL to FISH EYE, and FROGGY) at
every level. After the game is finished, FLYTHRU2 shows each cheat's name and
code during the credits when the slot qualifies
([architecture.md](architecture.md#the-end-of-the-game)).

## Open questions

- `func_8010E0D0` and `func_8010E558` are empty functions (an item callback
  that does nothing, and the call every exit handler makes while waiting).
- `u3dtg` (named for the label it hands `startDrawing`) is a `doMenu`-like
  driver that nothing calls.
- `Spr.unk1C` and `Meter.unk10` are not understood. (The HUD layout
  settings, `D_801ED640`..`D_801ED668`, are named since round 3:
  `sHudBar*`, `sPadStick*`, `sPadButtonLitFrames`, `sDebrisDrift*`,
  `sSnowScale*`.)
- [`../notes/subsystems/flow.md`](../notes/subsystems/flow.md) gives the
  cheat digits as "C-up/C-down/C-left/C-right -> 2, 3, 1, 0". With the
  button order of `gPadButtonMasks` (indices 10..13 are C-left, C-right,
  C-up, C-down, the SDK's masks 0x0002, 0x0001, 0x0008, 0x0004), the code
  gives C-left 2, C-right 3, C-up 1, C-down 0, as above. The codes in the
  table are digit sequences either way.
