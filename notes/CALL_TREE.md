# The call tree: how the program is put together

Phase 1 of the "understanding" pass. Everything here is read off the build:
`tools/callgraph.py` (direct calls, indirect sites, pointers taken in code
and stored in data, osCreateThread entries) and the strings each function
loads; the names are the ones notes/names/*.tsv gave (core.tsv,
core_modes.tsv), with the evidence for each there. Where this note says
"func_X", nobody has named it yet; notes/names/OWNERS.md says who will.

    python tools/callgraph.py tree [ROOT] --depth N     # the tree below; default root is the entry point
    python tools/callgraph.py info NAME                 # callers, callees, strings, globals of one function
    python tools/callgraph.py file code_X.c             # one object: what calls in, what it calls out
    python tools/callgraph.py threads | tables | strings [RE] | refs GLOBAL

The game is 55 source files (src/code_*.c, src/copy.c), about 735 KB of code
in 1,356 functions counting the SDK; the SDK libraries (src/libultra,
src/libaudio, src/sp, src/libgcc), the RSP microcode (src/rsp) and SN's
debugger code (src/sn, src/code_8010C920.c) sit beside it.

## Boot

```
asm/entry.s  (func_80100000)   sp = top of the boot stack, clear .bss 0x801F5680..0x802B0D10
 └ boot                        osInitialize; read 16 words at PI 0xFFB000; thread 1
    └ idleproc  (thread 1)     osCreatePiManager (func_801D0480); thread 3; own priority to 0; spin
       └ mainproc (thread 3)   the game's own init, then gameLoop, which never returns
```

`boot`/`idleproc`/`mainproc` are the SDK sample programs' boot sequence,
instruction for instruction (that is the evidence for the names).

mainproc, in order: profInit; schedCreate(&gSched, 2 = NTSC or 0x1E = MPAL
mode index, 1 retrace) (a PAL console hangs here: case 0 is `while (1)`);
the graphics client queue (osCreateMesgQueue + schedAddClient) and
gGfxTaskQ = schedGetGfxTaskQ; osViSetSpecialFeatures; **jallocInit(heap =
0x802B0D10 .. 0x80400000)**, i.e. everything above the image is Jalloc's;
two sets of ten gfx task records; createMesgQueues (gDmaMesgQ ...);
measureRetrace; crcInit; func_8011FD80 (flow); atanTableInit; mtxStackInit;
func_80162BE0 (camera init); textQueueInit; textLoadFonts; func_801326F0
(audio init, code_801326F0); stopDrawing("main");
func_80150EA4(0) (load object bank 0); gameLoop.

## Threads

| id | pri | entry | made by | what it does |
|---|---|---|---|---|
| 1 | 1 | idleproc | boot | PI manager, main thread, then idle |
| 3 | 10 | mainproc | idleproc | init, then becomes the game loop |
| 6 | 0x73 | controllerThread | gameLoop | per retrace: controllers (osContStartReadData/GetReadData), the player's input (func_8013407C, or demo playback func_80135568), one EEPROM command off the save queue; profiler slot 2 "CONTROL" |
| 4 | 20 | graphicsThread | gameLoop | per retrace: builds and sends the frame's display lists; profiler slot 1 "GRAPHICS" |
| 0x13 | 0x78 | schedEventThread | schedCreate | VI retrace / pre-NMI events -> broadcast to clients (frame message every N retraces, audio message every 3) |
| 0x12 | 0x6E | schedAudioThread | schedCreate | runs audio tasks, yielding a gfx task; profiler 7 "MUSIC" |
| 0x11 | 0x64 | schedGfxThread | schedCreate | runs gfx tasks, waits on the framebuffer, swaps; profiler 8/9 "RSP"/"RDP" |
| 3 | arg | func_801C3040 | func_801C2C10 (audio manager, IDO) | the audio manager: builds audio frames (func_801C3198: osAiSetNextBuffer, task to schedGetAudioTaskQ) |
| - | 0xFE | viMgrMain | osCreateViManager (schedCreate) | SDK |
| - | 0x96 | __osDevMgrMain | osCreatePiManager (idleproc) | SDK |

The SN debugger (src/code_8010C920.c, the PC file-server client, and
src/sn/exception.s) has no thread: it hooks the exception vectors
(sn_install_vectors) and runs from the exception handler; the game calls its
file routines only from the debug tools in code_80180A80.c (screenshots,
recorded demos under "c:\n64\oddballs\incbins\records").

Message codes: the scheduler sends clients a pointer to an s16, 9 = retrace
(frame), 1 = audio frame (via the record's +0), 3 = pre-NMI; the gfx task's
done message is 2.

## The main loop: gameLoop

```
gameLoop
  create controllerThread, graphicsThread; schedAddClient(game queue)
  gSaveSigned ? saveLoadScores/Times/Slots/Checksums + saveRepair
              : defaults, then saveStore* (and the initials "BTA")
  gGameState.mode = 1
  for (;;) on each message:
    textQueueReap
    if retrace:  mode 2 -> levelSelect, 1 -> doMenu, 15 -> timeTrial
                 then by mode (below), with the frame counters (D_802004E0 frames in this mode,
                 D_80201004 frames overall) stepped
```

### The game-state machine (gGameState.mode)

gGameState (GameState, include/structs.h) holds the mode, the level, the
previous level (unk02), the world/sub-level indices (unk03/unk04), the exit
reason (unk11), the fade pair (unk0C/unk0E) and the message line (unk14).

| mode | handler (gameLoop) | what | evidence |
|---|---|---|---|
| 1 | doMenu | the front end: title, save slots, options, records, name entry. Its own state machine: the table D_801E58BC (36 handler pointers, 0xEC per state) run by func_8010F9C0 through `jalr` | "domenu" |
| 2 | levelSelect | level select | "levelselect", "SELECT LEVEL" |
| 4 | levelUpdate, func_80180A80, levelTransition, func_80125294 | in a level | profiled as "Main" |
| 5 | as 4, after testing a button that requests exit reason 14 (levelExitRequest(0xE)) | in a level, quit allowed | |
| 7 | eolScn | end-of-level screen | "eolscn" |
| 8 | func_80121FCC -> stNewLevel(level) | start the next level; stNewLevel sets 4 or 5 | "stnewlevel" |
| 9 | eowScn | end of a world | "eowscn" |
| 10 | func_80122D68 -> stNewLevel(level) | as 8; set by exit reasons 6..11 | |
| 13 | errorScn | "PRESS A TO CONTINUE": set by the loaders with "LEVEL UNPLAYABLE - NO LEV FILE" etc. | "errorscn" |
| 14 | selLang | language select | "sellang" |
| 15 | timeTrial | time-trial results | "timetrial" |
| 3, 11 | none | gameModeHasWorld treats them as world-less; nothing sets them in the C | |

Level exits: any object can call `levelExitRequest(reason, freeze, flag)`
(six files do); levelTransition, once the fade is done, switches on the
reason to set the next mode and level (reasons 1..24; for example 1, 4
and 5 -> mode 7, 2 and 12..24 -> mode 8, 3 -> mode 9, 6..11 -> mode 10 with
level 0x2A and sub-level 1..6, 15 -> mode 1). What each reason means in the
game is for the flow agent to establish.
loadLevel / freeScn / freeLevel2 / killTitle / titleScn load and free the
scenes (all label themselves to stopDrawing; the label is the evidence).

### One in-level frame: levelUpdate ("Main", profiler slot 0)

Called by gameLoop in modes 4 and 5. Mostly one call per subsystem, each
that subsystem's per-frame update; by file, in order: code_801779C0
(func_80178E98, audio), code_801BB710 (func_801BC240, cheats, when
D_801F21A4 is set), the field of view stepped toward its target
(D_801EC7DE), code_8014A5C0 (func_8014ED2C), code_8014F400 (func_8014FE88),
code_80180A80 (func_80181A40 on one or two records); then while the world
runs (gameModeHasWorld): code_80179810 (func_8017E49C), code_8018B310
(func_8018C55C, collectibles), code_801B4010 (func_801B4D90), code_8018E380
(func_8018E380, spikes), code_801B6370 (func_801B6B3C), code_8018E660
(func_8018E7F4, puzzles), code_8018A9D0 (func_8018AE5C, wind),
code_80179810 (func_80179810), code_801B7B40 (func_801B8824,
func_801B7C0C); code_80191120 (func_80194FE8, enemies); code_801A6820
(func_801A6B5C); the actor layer's func_8015D020 on D_802902D8,
D_8029F978 and D_8028F8E0 (three of the game's main actors); code_801A8E30
(func_801ACDFC, bullets); code_80133E60 (func_801366E8, player controls),
code_8015C350 (func_80160EFC), code_801AE510 (func_801AEE04, the ball),
code_80165340 (func_80171924, Glover); code_80162BE0 (func_80162FF8,
func_801648E0, camera); code_801A6820 (func_801A8528), code_80188F90
(func_8018978C, lights), code_801B7B40 (func_801B91D0, func_801B9C44,
func_801BB128); code_8012C5E0 (func_8012C5E0: a switch on the level, the
boss fights included) and code_8012ACC0 (func_8012AE00, sequences).
Which record is Glover and which the ball is for the player/physics agents
to settle; this list only follows the calls.

### One drawn frame: graphicsThread

On retrace: camera smoothing (func_80165230); pick the buffer
(gDisplayListHead into the frame's 0x2B230-byte gfx area); gfxSendTasks
(the previous frame's tasks); RDP setup (func_8013CEEC, func_8013D4DC,
func_8013D24C); gfxCloseTask; then unless drawing is stopped
(stopDrawing/startDrawing): the 3D view's matrices (func_8013A284),
func_8014308C (code_801425D0, once only), func_8014CF98 when in a world-less
mode, func_8014B360 (code_8014A5C0), gfxCloseTask; func_801B4BBC
(code_801B4010), the end of the "NEAR" profiler scope (func_8013C9BC), the
2D passes func_8014AD0C, textQueueDraw, func_8014B03C, func_8014D3AC;
gfxCloseTask; profDraw; gfxCloseTask(0, 0x40) (the last task
swaps); screenFadeUpdate.

## Indirect calls

138 indirect sites; 57 are switch tables (func_8010D170's, in SN's code,
reads as `via D_800F8000` because its table lies below the first rodata
symbol); 25 more are `jr` in the SDK's hand-written code. The real function-pointer calls:

| site | through | what |
|---|---|---|
| func_8010F9C0 | D_801E58BC | the front end's state table (36 handlers in 8 files) |
| func_801ACDFC (3), func_801AD764 | D_801F0330 (with D_801F0DA0 and D_801F0F0C, the same block of per-kind records) | bullets: per-kind routines |
| func_801C15B8 | aspMainDataEnd (0x801F40C0, the label splat gave the table) | the IDO sequencer's 43 event handlers |
| func_801126C4, func_80112E18 | not resolved by the tool | front-end code (code_80110520, code_80112830) |

Pointers taken in code: the thread entries above; func_801C0300 hands
func_801C1338 to the sequencer; func_801C3AFC installs alFxPull /
alFxParam / alFxParamHdl (the game's alFxNew).

There is no generic list library. Every intrusive list (actors, platforms,
garibs, sprites, text, lights, ...) has its own sentinel record and its own
link/unlink pair in the file that owns it (several `__inline`, open-coded
where used); see the sentinel notes in include/structs.h.

## Subsystems

Each game file belongs to one subsystem; tools/owners.py holds the map and
writes notes/names/OWNERS.md, which gives every shared type and every
global one owner. Sizes are code bytes.

| subsystem | bytes | files | what |
|---|---|---|---|
| core | 64 K | code_80139D70 (boot, threads, game loop, gfx tasks), code_8017F25C (scheduler), code_801802E0 (profiler), code_8013FBC0 (Jalloc, DMAGetSize/DMAMemory), code_8012C2B0 (LZSS), code_80139C40 (CRC-32), code_80132940 (EEPROM save), code_80147000 (maths), code_8010C920 (SN client), data: code_801D41D0 (acos table), code_801DDE20 (atan table), code_801E5840 | the things every subsystem calls |
| render | 82 K | code_801425D0 (actor creation "ActBeh%d"/"ActCol%d", model load and draw, "statMtx"), code_80150110 (object banks "OFTC%d", level data "LandData", model relocation and drawing, stop/startDrawing), code_8014F400 (texture banks "TexBank"), code_80188F90 (lights "Light"), code_80133900 (animation player), code_80162BE0 (camera), code_801A6820 ("Footprint"), code_801B4010 (shadows/footprint emitters), code_801B6370 (sprite particles "smoke", "SFL_Tex") | |
| player | 99 K | code_80165340 (Glover: the largest file; func_8016A058 alone is 7,731 instructions), code_80133E60 (controllers, input, demo record/playback, player controls) | |
| physics | 77 K | code_8015C350 (actor layer: lists, motion, carrying, teardown), code_80155B90 (collision, "COLLISION PROB FOUND"), code_801AE510 (the ball: "newball2.bmp", "bowling.bmp", "beach.bmp", "bearing.bmp", ...) | |
| enemies | 110 K | code_80191120 (enemy roster and instancing, "UniqAct", "Found duplicate enemy %s", garib groups), code_80197360 (AI instructions, "NMEInitInstruction", "NMEADDNORMAL"), code_8019A990 (behaviours), code_801A8E30 (bullets, "Bullet") | |
| world | 100 K | code_80182090 (level file parser, "Parsing landscape file %s": "Platform", "Vent", "Cameo", "Wind", "Water", "CamColSph", "Light", "tip"...), code_80179810 (platform movement), code_8011AB30 (platform push, bonus), code_8018A9D0 (wind), code_8018B310 (collectibles "Collect"), code_8018E380 (spikes), code_8018E660 (puzzles "Puzzle"), code_801B7B40 (tips and other registries) | |
| flow | 99 K | code_8011C7F0 (the mode handlers, level load/free, HUD setup, level transitions), code_8012C5E0 (per-level code, bosses, level clock), code_8012ACC0 (presentation and fly-through sequences), code_801BB710 (cheats, "LOCATE GARIBS"), code_80180A80 (debug: screenshots, demo records) | |
| frontend | 78 K | code_8010E0D0 (front-end state table, fades, logos), code_80110520 (save-slot select), code_80112830 (title), code_80114740 (records/high scores), code_80117020 (sound options), code_80118B70 (name entry), code_8014A5C0 (2D screen objects, HUD, "SCREEN DEBRIS"), code_80145680 (text printer), data: code_801EAB30 (all the game's messages) | |
| audio | 27 K | code_801779C0 (game-side sound: songs, "AmbSnd", effects at positions), code_801326F0 (bank loading, audio init), code_801BF800 / code_801C2C10 / code_801C3710 (IDO: sequencer, audio manager, synth set-up), data: code_801E7760 (effect streams), copy.c | |

### Phase 2: a proposed split into parallel agents

Seven agents, one table each (notes/names/<subsystem>.tsv), so that no two
write the same table; their renames touch call sites in every file, which
the tables make re-appliable after a merge (`rename.py apply --merge`).

1. **core + audio** (91 K): the rest of code_80139D70's graphics setup
   (func_8013A284 view, func_8013CEEC RDP setup, ...), the scheduler's and
   profiler's structs (`GameCtx`/`Sched` are one record viewed twice), the
   remaining core globals, and the audio files.
2. **render** (82 K).
3. **player** (99 K): one huge file; the controller record `Pad190` and the
   player's records.
4. **physics** (77 K): `Actor` and its blocks (most-shared type in the game:
   coordinate member names with everyone, but only this agent renames them).
5. **enemies** (110 K).
6. **world** (100 K).
7. **flow + frontend** (177 K, two halves that call each other constantly;
   split them into two agents if time matters, with flow owning GameState
   members and frontend owning Spr/TextEntry/ObjB).

Rules for them: rename only what OWNERS.md gives your subsystem; a member
rename of a shared struct goes through its owner; every row cites evidence
(notes/NAMING.md); each batch `make objcheck` + clean split + `make verify`.
