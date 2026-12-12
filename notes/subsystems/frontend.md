# The front end (frontend subsystem)

Files: menu.c (state machine, fades, foreground objects, logos,
teardown), title.c (title), slotsel.c (save slots), options.c
(options), records.c (records, credits), namescr.c (name entry,
difficulty), screen.c (screen sprites, world sprites, backdrops, screen
fade, HUD, screen debris), text.c (text printer), messages.c (every
message the game draws). Names and their evidence: notes/names/frontend.tsv
(core.tsv has the text printer's functions).

## How the front end runs

gameLoop calls `doMenu` in game mode 1. Its first tick (gameLoop's frame
counter D_801E747C at 0) sets the scene up: the menu light (`sMenuLight`),
fog, and for every state but 0 the "backgr.bmp" `gMenuBackdrop`; then every
tick it turns the pad into a `MenuInput` code -- 0/1 stick down/up (6-tick
repeat, `sMenuStickDelay`), 4 A or Start, 5 B (not in state 1), 6 nothing;
A/B count only once the screen's objects have settled (`gMenuReady`) -- and
runs `menuRunState` and `menuFadeUpdate`.

`sMenuStates` is 13 `State`s. A State has seven handler slots, a cursor, an
item count and up to ten `MenuItem`s ({kind, x, y, onLeave, next}).
`menuRunState` calls `funcs[gMenuStep](input, state)`, skipping empty slots;
a handler returning non-zero advances `gMenuStep` (`menuNextStep`), and past
slot 6 `gMenuState` becomes the queued `gMenuNextState` (13 = none).
`menuNavigate` is the generic handler every screen calls: it eases the
cursor sprite (flow's D_801F9208, "glob01.bmp") to the current item, moves
`cur` on 0/1, queues `items[cur].next` on 4 (sound 0xD8) and state 1 on 5
(sound 0xD9).

The usual shape of a screen: slot 0/1 *init* (`menuFadeOpen`, build the
objects, `fgSwingInit`), a slot that runs every tick (*update*: draw, input,
`fgSwingArrive`), and a last slot (*exit*) that keeps drawing and runs
`fgSwingLeave` until the fade has closed (`gMenuFadeDone`), then frees the
screen and calls the chosen item's `onLeave`. Choosing an item calls
`menuFadeClose` + `fgSwingLeaveInit`.

| state | screen | handlers (slot: name) | items -> state |
|---|---|---|---|
| 0 | boot logos | 0 `logoScreens` ("n64.bmp" / "licence.bmp"), 1 flow's func_8012BCA8 ("setpresent": the attract level 0x2B) | |
| 1 | title: "START", "PRACTICE", "OPTIONS", "TIME TRIAL" | 0 `titleEnter`, 1 `initTitleWait`, 2 `titleStartSway`, 3 `titleUpdate`, 6 `titleExit` | hidden item 0 -> 9 (shown only with D_80297BEC bit 23, a cheat), START -> 2, PRACTICE -> 11, OPTIONS -> 3, TIME TRIAL -> 12; 600 idle ticks -> 7 |
| 2 | save slots: six slots, "CONTINUE", "NEW GAME", "COPY SLOT"/"PASTE SLOT"/"CANCEL", erase prompt | 0 `slotSelInit`, 3 `slotSelUpdate`, 6 `slotSelDone` ("slotseldone") | CONTINUE -> 8, NEW GAME -> 5 (empty slot) or the erase prompt, COPY -> `slotSelCopyToggle` |
| 3 | options: music and sound-effect sliders, "CREDITS", "HI SCORES" | 1 `optionsInit`, 2 `optionsStartSway`, 3 `optionsUpdate`, 6 `optionsExit` | sliders stay, CREDITS -> 6, HI SCORES -> 4 |
| 4 | records: "HI SCORES" and each world's "BEST TIMES" | 0 `recordsInit`, 1 `recordsUpdate`, 3 `recordsExit` | -> 3 |
| 5 | name entry: "ENTER YOUR NAME" (or "NEW BEST TIME!") | 0 `initNameScr` ("initnamescr"), 1 `nameScrUpdate`, 2 `nameScrExit` | end cell -> 10; back -> 2 |
| 6 | credits (scrolling `CreditLine`s) | 0 `creditsInit`, 1 `creditsUpdate`, 2 `creditsExit` | -> 1 at the end, back -> 3 |
| 7 | demo | 3 `titleDemoStart` ("dkr") | levels 10, 16, 20, 25, 30 or the fly-through, in turn (`sDemoIndex`) |
| 8 | continue | 3 `contGameStart` -> `actContGame` ("actcontgame") | |
| 9 | level select | 3 `levelSelectStart` -> `cheatStart(2)` ("cheatstart") | |
| 10 | difficulty: "SELECT DIFFICULTY", "EASY", "NORMAL" | 2 `difficultyInit`, 3 `difficultyUpdate`, 4 `difficultyExit` -> `actStNg` ("actstng": name into the slot, level 0x2E) | |
| 11 | practice | 3 `practiceStart` ("practice": slot 6, level 9, `gPracticeMode`) | |
| 12 | time trial | 3 `timeTrialStart` -> `cheatStart(0xF)` (mode 15, timeTrial) | |

flow re-enters the front end at state 1 (after a level in practice mode, the
end of a time trial), at state 5 (a new best time, `SaveSlot.unk11 == 2`) and
at state 1 for levels 0x2C/0x2D. `killTitle` tears the front end down on
every way out (practice, demo, continue, new game, cheatStart).

### Pieces every screen shares

- **The fade** (`sMenuFadeSprites`, "fade1.bmp"/"fade2.bmp"): two sprites
  that slide together (`menuFadeClose`, direction +1) or apart
  (`menuFadeOpen`, -1), 16% faster each tick, until `gMenuFadeDone`. With
  `gMenuExitFade` set they stop over the screen and the music fades (the
  choices that leave the front end). `gMenuFadeAlpha` falls with it.
- **The foreground objects** (`gFgObjs`, allocated "FGObj" by
  `fgObjCreate`; D_801EC860 counts them): banners ("newwave.ndo"), the glove
  ("newglove.ndo"), the boxes ("titleboxb.ndo"). `fgSwingInit` puts each
  300 off its rest position along its `gFgSwingDir`; `fgSwingArrive` brings
  them in with three bounces (`gFgSwingStage`), staggered by
  `sFgSwingDelay`; `fgSwingLeave` sends them out, fading. Screens also slide
  their text by `gFgSwingAmp`. `gBannerSpin` spins the banner under a
  cursor move; the banners sway by `gMenuTimer` while `gBannerSwayOff` is 0.
- **Text** by `textPrint` with the strings of messages.c, column
  `gGameState.unk56` (English, French, German).

### Settings the front end owns

`gMusicVolume` (D_801E65C4) and `gSfxVolume` (D_801E65C0), 0..160, the
options' two sliders (note and horn); game.c scales them to 0x7FFF
for func_801C066C(2/1, ..) and keeps them in the save slot (unk1A/unk18).

## screen.c: what is drawn in 2D

- **ScreenSpr** (was ObjB): a picture drawn through an SDK Sprite, tiled into
  "bit-%d" Bitmaps (`screenSprBuild`, `screenSprTile`), linked by depth into
  `gScreenSprs`. graphicsThread draws them in two passes around the text:
  `hudDraw` (those with `belowText`, then the HUD) before `textQueueDraw`,
  `screenSprDrawOver` after.
- **Spr**: a world-space billboard (position, scales, RGBA, an animation
  from a WidgetDesc: `sprAnimStart`/`sprAnimStep`), in `gSprs`;
  draw.c draws them (`sprDrawList`/`sprDrawListFrom`: distance cull,
  projection, fog fade, `sprDrawRect`).
- **Backdrops** (ObjC, allocated "Backdrop"; flow owns the type): scrolling
  or parented background layers, placed per frame (`backdropPlaceAll`) and
  drawn as texture rectangles (`backdropDrawAll`).
- **The screen fade**: gGameState.unk0C eases to unk0E (flow's
  screenFadeUpdate) and is the alpha of the fade actor D_8028D7E8:
  `screenFadeOut` (to 300, dark), `screenFadeIn` (to 0), `screenFadeIsOut`,
  `screenFadeIsIn`, `screenFadeSet`; `screenFadeDraw` draws it last.
- **The HUD** (`hudDrawStatus`, game mode 4 outside levels 0x27, 0x2B..0x2D):
  nine eased `Meter`s (D_80284DC0) driving text entries, the score ("%8d" of
  D_80290188[0]), three lives pips (D_80290188[3]), "%d/%d" counts, a boss
  bar, or the inventory panels (D_801F8BD0) while D_801ED408 is set.
- **Screen debris** (`gDebris`, 40 `ScreenDebris`): sparkles, lives, rain,
  snow, "yes"/"no" (`debrisInit` loads the six pictures), spawned singly
  (`debrisSpawn`) or in a ring (`debrisBurst`), aged by `debrisUpdate`.

## text.c: text

Two fonts: 0 `sFontBig` ("bigfinal.bmp", upper case) and 1 `sFontHelp`
("helpfnt3.bmp"), each a character map in glyph order, a Bitmap per glyph
and the offsets textLoadFonts relocates. `textPrint` queues a `TextEntry`
(scaled by `gTextScale`) in `gTextQueue`; graphicsThread's `textQueueDraw`
sets position/colour/scale (`textSetPos`/`textSetColor`/`textSetScale`) and
emits each string through `gTextSprite`; gameLoop's `textQueueReap` frees
the drawn ones.

## Left unnamed, and why

- menuItemNop and menuFadeWait (were func_8010E0D0 / func_8010E558) are the
  empty stubs, named for where they are used (refactor step 2).
- D_801E58B0 (written, never read), D_801F69D0 (six ScreenSpr only
  stepped), title.c's D_801E65E8/D_801E65F8 (eased, never used), records.c's
  D_801F6CBC and D_801E6690 (computed, never read), and the words nothing
  references (marked UNKNOWN at their definitions). The HUD settings
  D_801ED640..D_801ED668 are named in round 3 (below).
- (Named in the follow-up round: D_801E58B8 gMenuKeepBanks, D_801F6CB0
  gCreditsLine, and messages.c's tables, gMsgPressStart .. gMsgGo,
  gBuildTag, gCreditsList, gTipsEnglish/French/German; frontend.tsv.)
- Spr.unk1C (cleared by sprLink, propagated by sprUnlink, read nowhere
  else) and Meter.unk10 are not understood. SprList.unk3C is now
  lateModeSet (sprDraw sets it at the first SPR_FLAG_LATE sprite).
- The step's enums are in include/menu.h (MenuScreen, MenuInputCode,
  MenuItemKind, MenuFadeDir), text.h (TextFont, TextAlign, TextState),
  screen.h (SprAnimMode, SPR_FLAG_*, DebrisKind, DEBRIS_*) and messages.h
  (Language and the fixed rows).

## Round 3 (2026-12-12)

Named (frontend.tsv, "round 3"): hudDrawStatus's settings (sHudBarStepY,
sHudBarTop, sHudBarLeft, sHudBarSparks, sPadButtonLitFrames, sPadStickDiv,
sPadStickX/Y), debrisUpdate's (sDebrisDriftMove/Turn, sSnowScaleRate/Max),
gHubBackdropTint, gFlythruLine0..2, sDlSpr1Cycle, gSprViewProj,
gSprFogScale, the sprite display-list buffers gScreenSprDl0/1 and their
limits, gTextBitmaps / gTextDl (gTextSprite's arrays), ListB.dlNext,
Backdrop's members (parent, offsetX/Y, sprite, spriteWrap, x, y, scaleX/Y,
flipX/Y, visible, scroll, anchorX, r, g, b), Unk801F1B24.frames, screen.c's
Boss view (segments, segmentFill), and hudDrawStatus's local `jitter`.

Still unnamed: the computed-never-read values above (D_801E58B0,
D_801F69D0, D_801E65E8/F8, D_801F6CBC, D_801E6690); D_801ED638 (a margin
backdropPlaceAll adds to a scroller's half height; 0); Backdrop.unk5C/unk5E
(the high bytes of the two halfwords landload.c reads, never used),
unk64/unk66 (read from the level file; unk66 shifts a scroller's y);
ScreenDebris.unk16/unk20/unk24/unk6C, Slide.unk0C, Meter.unk10, Spr.unk1C;
text.c's D_80284F58/D_80289458 (inner labels of gScreenSprDl1/0 that
textEmit's bound is computed from); D_8028DCF8 (gDebris + 0x28, the
relocation the ROM uses).

## Requests to other owners

- flow: D_801F9208 -> gMenuCursor (the menu cursor ScreenSpr, "glob01.bmp");
  func_8012BCA8 "setpresent" and func_8012BEE0 "setflythru" (by their
  labels); ObjC -> Backdrop (allocated "Backdrop" by menu.c and
  landload.c) and D_8028F350 -> gBackdrops; func_8012A738 sets the fade
  actor's colour; GameState.unk0C/unk0E (fade level/target), unk5C/unk5E,
  unk56 (the language column every message table is indexed by);
  D_801E747C (the front end's tick, 0 = set up); D_801ED400 (gFog),
  D_801ED408 (HUD inventory screen on).
- render: D_801EC860 -> gFgObjCount (the count of gFgObjs).
- MenuItem: ruled the frontend's; its members are named.
- core: SaveSlot.unk00..02 (the name; unk00 0xD = empty, see
  saveSlotIsEmpty), unk11 (0 easy, 1 normal, 2 time trial), unk18/unk1A
  (sound-effect / music volume); D_801EC7F0 (demo: 1 recording, 2 playing);
  ListB -> ScreenSprList with unk78 -> dlNext (the type of gScreenSprs, listed
  as core's "unused"); D_80092030 / D_800B7830 are the two 320x240 frame
  buffers (gFrameBuffer0/1 was tried: they lie outside every splat segment,
  so a symbol_addrs.txt name is not emitted and the link fails; they need
  another mechanism).
- WidgetDesc's members are named in frontend.tsv (the driver's ruling,
  after enemies merged): frames, frameDelay, mode, alphaStart/alphaEnd,
  scaleStart/scaleEnd, flags, life.
- world: D_80284DC0 -> the HUD's nine Meters.
- player: D_80290188 [0] is the score and [3] the lives (hudDrawStatus).
