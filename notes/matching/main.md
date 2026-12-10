# main.c: matching notes

Moved out of `src/game/main.c` in refactor step 2 (2026-12-10).

## the #ident pair

The head of this object's .rodata run (run 18): the unreferenced
"$Revision:" pair every source file in this ROM emits, as the two `#ident`
lines it came from (see src/game/menu.c). They have to stay ahead of
everything in this file that emits rodata.

## .data

THIS OBJECT'S .data, vram 0x801EC7A0..0x801EC7FC (ROM 0xED7A0..0xED7FC),
in the ROM's order (notes/code_80139D70_DATA.md): flush on the 16-byte
boundary behind input.c's block, and "aits..llocator" debris above
it. gViewFarSq, which only game.c and water.c use, is here BY
POSITION ONLY: it could as well be input.c's last variable or the
CRC object's only one; nothing in the ROM separates the three. The ones
other files use are declared in include/main.h.

## memcpy

Declared here rather than from <string.h>, and deliberately without
const/size_t: at -O2 this cc1 expands a standard-prototype memcpy()/
strlen() inline (lwl/lwr + swl/swr for a constant size), and the ROM
calls libc/string.c's out-of-line copy at 0x801D211C instead. A
prototype that conflicts with the builtin is what keeps the call.

## forward declarations

Forward declarations for functions defined in this file,
generated from the definitions so they cannot drift.

## func_8013C9BC

Tear down profiling scope 3 and reset the pause state.

## Refactor step 2

- `static`, each measured byte-identical (only the binding differs): the
  .data variables D_801EC7A9 and the twelve now spelled sIdleThreadPri,
  sMainThreadPri, sGraphicsThreadPri, sControllerThreadPri, sGfxTaskCount,
  sGfxFifoLen, sRenderAAMode, sClipRatio, sTextureMode, sShadingMode,
  sControllerBusy, sViewFovStep; and idleproc, createMesgQueues,
  gfxTaskSetMicrocode, gfxSetClipRatio, func_8013C9BC, gfxRspInit,
  gfxRdpInit, gfxClearFramebuffer, gfxClearZBuffer, gfxSendTasks, gameLoop,
  controllerThread, graphicsThread, measureRetrace, mainproc, levelUpdate.
  This object has no COMM_IN_ORDER .bss, so nothing moves. boot stays global
  (entry.s jumps to it), func_8013F2E4 too (hardcoded_syms.txt names it).
- graphicsThread's label `block_874` is `swap` and the code it jumps into is
  indented with its case; whitespace and a label name change no byte.
- Locals: gfxTaskSetMicrocode (task, sprite), gfxSetupView perspNorm,
  gfxCloseTask (sprite, flags), controllerThread (mq, mesgBuf, client, msg,
  wasBusy), graphicsThread (dlLen, msg, moved, jumpDistSq), levelUpdate
  (ballVel, zoom).
- The game modes gameLoop dispatches on are GameState.mode, which flow owns;
  their constants are flow's to add (requested).
