# Follow-up round: cross-module requests (2026-12-10)

Collected by the driver from the nine refactor-step-2 reports. Each item is
assigned to the group that owns the FILES it edits:

- **A**: core + audio + render files: main, sched, prof, jalloc, lzss, crc,
  maths, input, savegame, debug, memmap, src/sn/libsn.c, sound, audioinit,
  sfxdata, src/audio/*, draw, texbank, objbank, anim, camera, light, shadow,
  water, particle; plus include/PR/*, tools/**.
- **B**: player + physics + enemies + world files: player, actor, collide,
  ball, nme, nmeai, nmetype, bullet, landload, platform, collect, puzzle,
  wind, spike, worldobj, levplat.
- **C**: flow + frontend files: game, levelcode, cameo, cheat, menu, slotsel,
  title, records, options, namescr, screen, text, messages.

A group edits only its files and their headers. A RENAME is applied by the
group that owns the symbol's definition, through `tools/rename.py` (it edits
every file that uses the name, mechanically; the driver re-applies tables with
`apply --merge` at merge time).

Every change must be byte-identical: `make verify`, `make objcheck`,
`make symcheck REF=<previous ELF>`, `notes/reconcile/var.py check`, and
`make demotest-quick` (needs `make demotest-ref` once in the worktree).

## 1. Headers instead of local declarations (every group, in its files)
- Files declaring `crcString` / `crcInit` / `crcBuffer` locally (17): include
  `crc.h`, drop the local lines.
- Drop local prototypes/externs the module headers now declare: the pcl*,
  water*, light*/lightSet/lightAdd, footprint*/shadowsProbe/buildStatMtx/
  platShadowsCreate, spikes/wind/puzzles update, bullet*, nme*, player*
  (playerLoseLife, playerToIdle, ...), `ambSndAddAt` (sound.h), sequencer
  functions (sequencer.h), `screenObjAdd`/`screenSprFree`, `profStart`
  (prof.h; draw.c's local takes `u8 *`, the header `char *`).
- Where the local declaration's types differ from the definition (void vs
  s32 returns, `void *` params, s16 vs s32), move to the header ONLY if
  objcheck stays identical; otherwise leave it and record why in
  notes/matching/<file>.md.

## 2. Named constants at call sites (in your files)
- `playerSetState(literal)` -> `PLAYER_STATE_*` (player.h): ball.c 0x2A,
  cameo.c 0x14, collect.c 0x20 and 3, game.c 3, levplat.c 3, nme.c 0x24,
  nmetype.c 0x13, platform.c 0 and 2, worldobj.c 2 (and any other named one).
- `gGameState` mode / level / exit-reason literals -> `GameMode` / `LevelId` /
  `ExitReason` (game.h): main.c (mode switch, `levelExitRequest(0xE)`),
  menu.c / namescr.c (`cheatStart(0xF/2)`), player.c, platform.c, levplat.c,
  input.c, screen.c. `Plat.unk18` holds an `ExitReason`.
- Cheat bits -> `CHEAT_BIT(CHEAT_*)` (cheat.h): debug.c, ball.c, main.c.
- `ai.flags` literals -> `NME_FLAG_*` (nme.h): collide.c, player.c, cameo.c
  (0x100 = NME_FLAG_HELD), actor.c, landload.c (`|= 4` NME_FLAG_NO_BLOCK_CHECK,
  `& 0x40` NME_FLAG_HAS_GARIB).
- `gControlMode` 0/1/2 -> `CONTROL_MODE_LOOK/NORMAL/BALL_CAM` (input.h):
  player.c (61 uses).
- `gPlayerStats[0]/[1]` -> `PSTAT_SCORE/PSTAT_GARIBS`: collect.c, game.c.
  (player: add PSTAT_* names for the power-up timers 5..19 if evidence.)
- `gMenuState = 1` etc. -> `MENU_*` (menu.h): game.c.
- `texBankLoad` -> `TEX_BANK_*`; `pclSpawn` kinds -> `PCL_*`; `debrisSpawn`/
  `debrisBurst` kinds -> `DebrisKind`; sprite animation tables -> `SPR_ANIM_*`;
  message rows -> `MSG_END_*`/`MSG_DONE_*`/`MSG_PAUSE_*`.
- World files: actor flags -> `ACTOR_FLAG_*` (actor.h).
- draw.c: `gfxCloseTask(..., 0x40)` -> `GFX_SWAPBUFFER` (main.h).

## 3. Renames (by the definition's owner, via rename.py)
- **B (world)**: the commented "REQUESTED" rows at the end of
  notes/names/world.tsv (bonus-level functions carnivalBonusUpdate /
  prehistBonusUpdate / fearBonusUpdate / spBtweenUpdate, ballCamModeEnter/
  Exit, gCarnivalShots/Hits, gLastGaribTotal (D_80299394), Plat +0x18
  exitKind, +0x5C carry, +0x68 pull, +0x70 bounce, +0x74 bounceAxes, PlatCat /
  PlatMvSpn / Weather members). landload.c's local `Unk12` is `NmeType`
  (`gNmeTypes[i].unk00` -> `.aiFlags`).
- **B (enemies)**: func_801AE204 -> gloverEffectEnd; func_801AE2E8 (a
  short-lived particle spawn) a name; D_801F19B0/B2/B8/BC/C0 if evidence.
- **B (player)**: func_80173F6C -> playerRelease, gPlayer.unk502 ->
  releaseTimer.
- **A (render)**: ActCol members (physics' proposals in
  notes/subsystems/physics.md: unk010, unk040, unk044, unk054, unk188 =
  on-ground flag, unk178[0] = platform stood on, ...); D_801EC860 ->
  gFgObjCount; Hit sphere flag names (1/2/4/8/0x10/0x20); ActStats.unk09
  (water state, values in WaterState) and unk0A — ActStats is physics' (B),
  coordinate by leaving it to B if unsure.
- **A (audio)**: D_801EF494 -> gIntroCues, D_801EF894 -> gOutroCues.
- **C (frontend)**: D_801E58B8 -> gMenuKeepBanks, D_801F6CB0 ->
  gCreditsLine, and the 19 message tables (notes/subsystems/frontend.md has
  the proposed names: gMsgPressStart, gMsgNoController, ..., gTips{English,
  French,German}).

## 4. Declaration/type mismatches (owner of the definition decides; objcheck)
- actorTouchWarp takes `Surf *` (actor.c's local view of Plat) while collide.c
  passes `Plat *` (B).
- textPrint / textQueueRemove local declarations with `void *` in cameo,
  cheat, game, levelcode, worldobj (C owns text; B owns worldobj).
- D_801EAB9C read as `[][3]` in game.c, one row in levelcode.c; D_801EAB6C
  `u8 *` in worldobj.c (C, with B for worldobj).
- powerUpStart callers declare `(s16, s32)`, definition `(s32, s32)` (B owns).
- cameo.c declares D_801ED62C/630/634 `void *`; they are `TextEntry *` (C).
- cameo.c's setPresent: give it `(MenuInput *, State *)` so menu.c can drop its
  unprototyped declaration — ONLY if byte-identical; the 2026-12-01 ruling
  covers the unprototyped form (C).
- footprintStep `s16` declaration (player.c -> shadow.h); func_80145298's
  declaration in player.c; pclBurst kind type (A defines, B calls).
- cheatEnterUpdate / cheatThrow declarations (C).
- nmeUniqueModel declared `(Actor *, ...)` in draw.c and player.c, defined
  with `Nme *` (B defines).
- actorUpdate / modelAllocSprites / modelUnlinkSprites / modelFreeDeform /
  findFloor / actorTopPlane: callers declare with `void *` or own types (B
  defines; callers in all groups).

## 5. The variables still in src/sn/linker_debris.s (`.objdata.*`, owner defines)
Define each in its .c (explicit initialiser, `.data`), delete ONLY that
`.objdata` section from linker_debris.s; byte-identical, symcheck clean:
- camera.c 0x801EEBC8/9 (two u8) — A
- prof.c 0x801EFCA0 and gProfDisplay (all of prof.c's .data) — A
- shadow.c 0x801F0278/9 (gFootprintAlpha/gFootprintGrey; drops the
  `gFootprintGrey = gFootprintAlpha + 1` line in hardcoded_syms.txt) — A
- landload.c 0x801EFD44 — B
- collect.c 0x801EFDB8 — B
- nmetype.c 0x801F0228 — B
- worldobj.c 0x801F2180 — B

## 6. A only
- include/PR/gbi.h: the F3DEX opcode constants and G_* geometry-mode flags;
  respell the hand-built display lists in shadow, light, draw, objbank with
  them where byte-identical (B/C files have none known).
- include/PR/os_cont.h: the SDK button masks and CONT_NO_RESPONSE_ERROR (now
  in input.h); move them.
- include/sequencer.h: also declare the public functions nothing calls yet
  (sndPause, sndSetSongFx, sndPlaySoundBank, sndStartSoundBank, sndGetBank,
  sfxSetRange, romRead) — driver's ruling: a library header declares its
  API. sound.c / audioinit.c keep their own AudioConfig view (ruling: no casts
  to unify it with SndConfig).
- tools/demotest: resolve symbol names through notes/names/*.tsv (as
  symcheck does), so a rename never breaks a scenario.
- tools/rename.py: it cannot parse src/audio/sequencer.c (cpp needs the IDO
  include path -Isrc); member rows scoped to a struct renamed since
  (Obj_8014FE88 -> TexPalAnim, Unk801F21BC) should follow the type rename.
- Stale comments: include/particle.h (func_80175560 -> playerMakeBallCopy),
  include/bullet.h ("Kind"), nmetype.c (Obj_8014FE88) — A may fix comments
  in any file.

## Rulings recorded by the driver (no action)
- A global that stays global because the static alignment rule would move it
  is correct as is (the ROM shows it was a global).
- sched.c's twin stacks: static where measured neutral, global where the ROM
  pins it; the asymmetry is documented, not changed.

## Group B: what is left, with the measurements (2026-12-10)
- Declarations a header can take, blocked only by other groups' local
  declarations of a conflicting type (each measured byte-identical, objcheck
  185/185, with the header prototype and every local dropped; not landed):
  - `void actorUpdate(Actor *actor);`, `void modelAllocSprites(MdlNode *node);`,
    `void modelUnlinkSprites(MdlNode *node, s32 release);`,
    `void modelFreeDeform(MdlNode *node);` in actor.h: main.c (A) has
    `actorUpdate(void *)`, cheat.c / game.c / menu.c (C) `void *` locals; every
    call passes an Actor * / MdlNode * already (nme.c's call becomes
    `&gNmes[idx].actor`).
  - `void actorTopPlane(Actor *actor, struct ObjPlane **best, s32 *bestIdx);` in
    ball.h: water.c (A) declares `Vec3f **best`; with its local `Poly *plane`
    and `vec3AccScaled(&a->vel, &plane->n, ...)` it is identical.
  - `void powerUpStart(s32 kind, s32 time);` in collect.h: cameo.c, cheat.c,
    game.c (C) declare `(s16, s32)`.
- Not attempted: findFloor (its definition's fourth parameter is collide.c's
  own view `Ctx` of ActCol, A's record; callers use void ** for the platform);
  blurStart/blurAdd/blurAddSeg and ventAdd/ventUpdate/buzzerAdd (landload.c
  and player.c pass their own views, Blur / Vent / Buzzer, of worldobj.c's
  records; the 2026-12-09 ruling keeps Blur and BlurTrail separate).
- `levelExitRequest(5)` stays a literal in levplat.c and player.c: game.h's
  name EXIT_TIME_UP is the clock's case only, and these are the bonus levels'
  ends (and a life lost in one); reason 5 is "the score screen, then the
  wayroom". A wider name is C's to choose.
- linker_scripts/rom.ld still names the four deleted .objdata pieces
  (801EFD44, 801EFDB8, 801F0228, 801F2180): the lines match nothing now and
  the link is identical; rom.ld is not a group-B file.

## Tidy-up (feat/tidy, 2026-12-10): what is left
`tools/dupdecls.py` (on a built tree) lists every local declaration a header
the file sees declares too. After the tidy-up, four remain, each left on
purpose:
- actor.c `__inline void modelUnlinkSprites(...)`: the forward declaration
  carries `__inline`, which the header's prototype does not.
- game.c, records.c `extern HiScore gHiScores[];` against savegame.h's
  `gHiScores[6]`: an incomplete type against a complete one, not an exact
  duplicate (not measured).
- player.c `extern Camera gCamera;`: tagged `ODDITY:` in func_8016A058's
  list (the object's base is inferred), so it stays with its tag.
