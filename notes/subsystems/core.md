# Core

Names and their evidence: notes/names/core.tsv (phase 1 and the "Phase 2"
section), notes/names/core_modes.tsv. The call tree around it:
notes/CALL_TREE.md.

## Files

| file | what |
|---|---|
| main.c | boot, idleproc, mainproc, gameLoop, controllerThread, graphicsThread, levelUpdate; the graphics state (gfx*) and the frame's tasks |
| sched.c | the scheduler: the SDK sample scheduler's shape with three threads |
| prof.c | the profiler (prof*) |
| jalloc.c | Jalloc and the ROM loader (DMAGetSize, DMAMemory) |
| lzss.c | LZSS ("FLA2" files) |
| crc.c | CRC-32 |
| savegame.c | EEPROM save: a command queue (save*) run by controllerThread (eep*) |
| maths.c | maths, the matrix stack, screenObjInit/Add |
| libsn.c | SN's PC file-server client: PCinit..PClseek over the sn* PI helpers, and the debugger's command loop |
| acostab.c, atantab.c | gAcosTable, gAtanTable |
| memmap.c | gSnMemMap, the memory map snMemTransfer walks |

## Main records

- **gSched** (`Sched`, also viewed as `GameCtx` by schedCreate and as
  `Obj_80180024` by schedTimerLoop): the SDK's OSSched in shape. retraceMsg
  (1) is broadcast every third retrace (the audio manager's tick), prenmiMsg
  (3) on pre-NMI; audioTaskQ/gfxTaskQ take tasks; eventQ receives VI retrace
  (0x29A) and pre-NMI (0x29D); spDoneQ/dpDoneQ the RSP/RDP done events;
  waitQ is a temporary client queue (framebuffer wait, audio/gfx hand-over);
  three OSThreads kept as byte arrays (an OSThread member would raise the
  struct's alignment); clientList; curGfxTask/curAudioTask/waitingGfxTask;
  screenBlack.
- **GfxTask** (main.c's local type): the SDK's OSScTask with the
  OSTask flattened (type, taskFlags, ucodeBoot ... yieldDataSize). 2 frames x
  10 tasks (gGfxTaskRecords, pointers gGfxTaskPtrs, the current frame's ten
  in gGfxTasks). flags 0x40 = swap the framebuffer after this task.
- **GfxFrame** (gGfxFrames[2], current gGfxFrame): 0x2B230 bytes per frame;
  the projection at +0, the identity modelview at +0x40, the look-at at
  +0x4080/+0x40C0, the display lists from +0x4100 (gDisplayListHead).
- gGameState (`GameState`, flow owns its members).

## Life cycle

boot -> idleproc (PI manager) -> mainproc: profInit, schedCreate (NTSC
mode 2 / MPAL 0x1E; a PAL console hangs), gGfxMesgQ as a scheduler client,
jallocInit (heap = end of image .. 0x80400000), the 2 x 10 GfxTasks,
createMesgQueues, measureRetrace, crcInit, the flow/camera/text inits,
audioInit, stopDrawing("main"), the first object bank, gameLoop.

gameLoop: controllerThread and graphicsThread, the save loaded (gSaveSigned)
or defaulted, then per scheduler message (gGameMesgQ): textQueueReap, and on
a retrace (SchedMsg.code 9) the mode's handler (CALL_TREE.md's mode table).
gWorldFrozen (set by levelExitRequest's freeze argument) makes levelUpdate
skip the objects; gPaused (a button in input.c) stops the mode's frame
counter while the pause menu runs.

## Per frame

- **Frame pacing** (schedEventThread): a frame message (gSchedFrameMsg, 9)
  every gFrameInterval retraces (2; seven files set 2 or 3), withheld while
  gGfxTasksPending is non-zero; the retraceMsg (1) every third retrace;
  pre-NMI: gPreNmiCountdown 0x14 -> fade, then the game's threads stop.
- **controllerThread** ("CONTROL"): gFrameStartCount = osGetCount,
  profNewFrame, controllers, the player's input or the demo playback
  (gDemoMode 2), one save command (gControllerBusy around it).
- **graphicsThread** ("GRAPHICS"), on a retrace: gDrawActive follows
  gDrawRequest (stopDrawing/startDrawing) when no task is pending; the
  camera copied into gViewEye/gViewAt[gFrameIndex]; gfxSendTasks (last
  frame's tasks); the new frame: gfxInitState (gfxRdpInit, gfxRspInit,
  texture/combiner by gTextureMode and gShadingMode), gfxClearZBuffer,
  gfxClearFramebuffer (to the fog colour while drawing), task 1; then, while
  drawing, gfxSetupView (guPerspective with gViewFov/gViewNear/gViewFar, the
  look-at) and the 3D passes, task 2; the 2D passes, task 3; profDraw and the
  swapping task (flags 0x40), which flips gFrameIndex; screenFadeUpdate.
  gGfxFreeze (the screenshot) skips the frame altogether.
- The render-state flags gfxSetRenderMode reads: gRenderXlu (XLU render
  modes), gRenderTexEdge (TEX_EDGE), gRenderAAMode (0 AA, 1 reduced AA, 2
  none), gRenderZBuffer; draw.c (render) sets them per model node.

## Left unnamed (evidence short)

func_80133558/func_80133580 (empty, uncalled), D_801EC7A7 (keeps the 3D pass
drawing while stopped; set by the slot select), D_80201000 (measureRetrace's
frame time, by TV type), D_80202260..68 (the rotated up vector, three f32
symbols), D_8025D118/D_80200C90 (frame 1's halves of the task arrays),
D_80292C10/D_80292C18 (VI mode index and saved field record), the PI-space
debugger state D_801F59B0/B2/D_801F5808, func_8013F2E4 (zeroes 1 MB at
0x802B0D40; uncalled), debug.c's func_80180A80/func_80181DC8/func_80181FC4/
func_80182018, input.c's D_801EC78C.

Named in refactor step 2 (core.tsv): gfxDrawScene (was func_8013C9BC),
gStatMtxBuilt (D_801EC7A4), gDepthBuffer (D_80000430), gFramebuffer0/1,
gVec3Zero/gQuatIdentity/gUpAxisAngle, input.c's tuning statics; every global
made static has the s prefix. Per-file notes: notes/matching/<file>.md.

## Requests to other owners

- render: gfxSetupViewOrigin's callers (func_8014308C and screen.c's
  2D passes) and what sets gRenderXlu/gRenderTexEdge per node in
  draw.c would confirm the render-flag names.
- frontend: ObjB is the record screenObjInit/screenObjAdd fill (image by
  crcString, position, scale 0x400, depth, alpha, Sprite attr); if ObjB is
  renamed, those two may want its prefix. D_80092030/D_800B7830 are the two
  framebuffers (gFramebuffers holds their addresses).
- player: D_801EC7F0 is named gDemoMode from controllerThread's test (2 ->
  func_80135568, the demo playback per CALL_TREE.md); the title cycles 0..2.
