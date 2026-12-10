# The game's source files: old name -> new name

Generated from tools/refactor/files.tsv by `python tools/refactor/files.py md`;
do not edit by hand. Until 2026-12-10 every game file was named after its
first address (src/code_XXXXXXXX.c). Notes written before then use those
names; this is the key. The evidence for each name is in the table.

| old | new | subsystem | why this name |
|---|---|---|---|
| src/code_8010C920.c | src/sn/libsn.c | core | SN Systems' PC file-server/debugger client (file comment); SN's library code, not the game's: next to src/sn/exception.s. Original file name unknown. |
| src/code_8010E0D0.c | src/game/menu.c | frontend | doMenu, the front-end state table D_801E58BC; "domenu" |
| src/code_80110520.c | src/game/slotsel.c | frontend | slotSelInit/slotSelUpdate/slotSelDone; "slotseldone", "saveslot.bmp" |
| src/code_80112830.c | src/game/title.c | frontend | titleEnter/titleUpdate/titleExit; "inittitlewait", "titleboxb.ndo" |
| src/code_80114740.c | src/game/records.c | frontend | recordsInit/recordsUpdate, creditsInit/creditsUpdate |
| src/code_80117020.c | src/game/options.c | frontend | optionsInit/optionsUpdate (sound options) |
| src/code_80118B70.c | src/game/namescr.c | frontend | initNameScr/nameScrUpdate, difficulty; "initnamescr" |
| src/code_8011AB30.c | src/game/levplat.c | world | per-level platform code called from levelCodeUpdate: atBonus ("atbonus"), "Plat_Push" |
| src/code_8011C7F0.c | src/game/game.c | flow | gameInitNew/gameInitFromSlot, loadLevel ("loadlevel"), freeScn, eolScn/eowScn/errorScn, levelSelect, timeTrial |
| src/code_8012ACC0.c | src/game/cameo.c | flow | cameoStart/cameoUpdate/cameoRunInst, setPresent ("setpresent"), setFlythru ("setflythru"); "Cameo", "CameoInst" |
| src/code_8012C2B0.c | src/game/lzss.c | core | lzssDecode, lzssPutByte |
| src/code_8012C5E0.c | src/game/levelcode.c | flow | levelCodeUpdate (a switch on the level), the bosses (carnivalBossUpdate, fearBossUpdate, ...) |
| src/code_801326F0.c | src/game/audioinit.c | audio | func_801326F0 audio init and bank loading (mainproc calls it; CALL_TREE.md) |
| src/code_80132940.c | src/game/savegame.c | core | saveLoad*, saveStore*, saveQueue*, eepRead*, eepWrite*. NOT "save.c": the ROM's "save.c" is libaudio's (src/libaudio/save.c, alSavePull's assert); a second save.c would be ambiguous in the map, objcheck and callgraph output |
| src/code_80133900.c | src/game/anim.c | render | animReset/animPlay/animStep/animAtFrame; "Act_Anim" |
| src/code_80133E60.c | src/game/input.c | player | padInit/padRead/padReadDemo, playerControls, the demo record/playback |
| src/code_80139C40.c | src/game/crc.c | core | crcInit, crcBuffer, crcString |
| src/code_80139D70.c | src/game/main.c | core | boot, idleproc, mainproc, gameLoop, the threads; stopDrawing("main") |
| src/code_8013FBC0.c | src/game/jalloc.c | core | jalloc/jfree/jallocInit; "Jalloc initialised", "Jalloc size: %d" |
| src/code_801425D0.c | src/game/draw.c | render | drawScene ("NEAR"), actorDraw, mdlDrawNode, actorLoadModel, actorAllocParts ("ActBeh%d", "ActCol%d"), buildStatMtx ("statMtx") |
| src/code_80145680.c | src/game/text.c | frontend | text*: textPrint, textQueueAdd/Draw/Reap, textLoadFonts |
| src/code_80147000.c | src/game/maths.c | core | vectors, quaternions, matrix stack, angle and table lookups (acosTable, atanTable) |
| src/code_8014A5C0.c | src/game/screen.c | frontend | screenSpr*, screenFade*, backdrop*, hudDraw, debris* ("SCREEN DEBRIS") |
| src/code_8014F400.c | src/game/texbank.c | render | texBanksInit, texBankLoad ("TexBank", "Loaded texture bank %s"), texFind |
| src/code_80150110.c | src/game/objbank.c | render | objBankLoad ("ObjBank", "Loaded object bank %s"), objFind, objReloc, loadLandscape ("LandData"), stopDrawing/startDrawing |
| src/code_80155B90.c | src/game/collide.c | physics | actorCollideWorld/actorCollideActors/actorCollidePoly, poly*; "COLLISION PROB FOUND" |
| src/code_8015C350.c | src/game/actor.c | physics | the actor layer: actorListsInit, actorLink, actorMove, actorFree, ... |
| src/code_80162BE0.c | src/game/camera.c | render | camInit, camUpdate, camSwing, camFixedShot |
| src/code_80165340.c | src/game/player.c | player | Glover: player* (playerCanEnterState, playerCatapultUpdate, ...), the state machine func_8016A058 |
| src/code_801779C0.c | src/game/sound.c | audio | game-side sound: songs, "AmbSnd", effects at positions; "Error, so song specified" |
| src/code_80179810.c | src/game/platform.c | world | plat*: platAdd, platMove, platPathUpdate, platOrbitUpdate, platListInit |
| src/code_8017F25C.c | src/game/sched.c | core | schedCreate, schedEventThread, schedGfxThread, schedAudioThread (the SDK sample scheduler's shape, whose file is sched.c) |
| src/code_801802E0.c | src/game/prof.c | core | profInit, profStart/profStop, profDraw ("CONTROL", "GRAPHICS", "MUSIC" slots) |
| src/code_80180A80.c | src/game/debug.c | flow | debugControls, takeScreenShot ("Taking screen shot"), demo records ("c:\n64\oddballs\incbins\records\%s.moo") |
| src/code_80182090.c | src/game/landload.c | world | landLoad, landOp*: "Parsing landscape file %s" |
| src/code_80188F90.c | src/game/light.c | render | lightsInit/lightAdd/lightsUpdate ("Light"), ribbons |
| src/code_8018A9D0.c | src/game/wind.c | world | windAdd/windUpdate/windListInit ("Wind") |
| src/code_8018B310.c | src/game/collect.c | world | collectAdd/collectiblesUpdate ("Collect"), garibs, power-ups |
| src/code_8018E380.c | src/game/spike.c | world | spikeAdd/spikesUpdate/spikeListInit ("spike") |
| src/code_8018E660.c | src/game/puzzle.c | world | puzzleAdd/puzzlesUpdate, conditions and actions ("Puzzle") |
| src/code_80191120.c | src/game/nme.c | enemies | nmeCreate/nmeKill/nmeLoadType: the roster and instancing ("UniqAct", "Found duplicate enemy %s") |
| src/code_80197360.c | src/game/nmeai.c | enemies | NMEInitInstruction, nmeRunAi, nmeExecInstruction: the AI programs ("Instruct") |
| src/code_8019A990.c | src/game/nmetype.c | enemies | nmeUpdate<Type> for each enemy type (nmeUpdateBat, nmeUpdateCannon, ...) |
| src/code_801A6820.c | src/game/shadow.c | render | shadowDraw/shadowsDraw/platShadowsCreate, footprint* ("Footprint") |
| src/code_801A8E30.c | src/game/bullet.c | enemies | bulletFire/bulletHit/bullet<Kind>Update ("Bullet") |
| src/code_801AE510.c | src/game/ball.c | physics | the ball: ballInit/ballUpdate/ballHit; "newball2.bmp", "bowling.bmp", "beach.bmp" |
| src/code_801B4010.c | src/game/water.c | render | waterAdd/waterUpdate/waterSplash ("Water"), underwaterUpdate |
| src/code_801B6370.c | src/game/particle.c | render | pclInit ("SFL_Tex"), pclSpawn, pclUpdateAll, pclRing*, pclBurst |
| src/code_801B7B40.c | src/game/worldobj.c | world | the smaller world objects: tips (tipsUpdate), vents, buzzers ("Buzzer"), blur trails ("Blur"), quake, blast, weather |
| src/code_801BB710.c | src/game/cheat.c | flow | cheatEnterUpdate/cheatMatch/cheatCodeDraw ("LOCATE GARIBS") |
| src/code_801BF800.c | src/audio/sequencer.c | audio | IDO-compiled music sequencer (43 event handlers, songs and effects) |
| src/code_801C2C10.c | src/audio/audiomgr.c | audio | IDO-compiled audio manager, the SDK sample audiomgr's shape (include/audiomgr.h already names it) |
| src/code_801C3710.c | src/audio/synth.c | audio | IDO-compiled copy of alInit/alSynNew/alSynAllocFX/alFxNew |
| src/code_801D41D0.c | src/game/acostab.c | core | text-less: the arc-cosine table maths.c reads |
| src/code_801DDE20.c | src/game/atantab.c | core | text-less: the arc-tangent table maths.c reads |
| src/code_801E5840.c | src/game/memmap.c | core | text-less: the host-access memory map libsn.c reads, and run 1's $Revision pair (inferred) |
| src/code_801E7760.c | src/game/sfxdata.c | audio | text-less: the sound effects' byte streams and the two tables audioinit.c hands the library |
| src/code_801EAB30.c | src/game/messages.c | frontend | text-less: every message the game draws (run 15) and the tables pointing at them |
| src/copy.c | src/libaudio/copy.c | sdk | libaudio's copy.c (alCopy): byte-identical shape to the SDK's alCopy, placed between heapalloc.c and synthesizer.c in the library's run |
