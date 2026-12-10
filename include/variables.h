#ifndef VARIABLES_H
#define VARIABLES_H

/* The game's globals, each declared once.
 *
 * A global is here when more than one game file refers to it and every one of
 * those files is byte-identical with this declaration (make objcheck).
 *
 * MEMBER OR GLOBAL OF ITS OWN. An address inside an object is declared as that
 * object's member, never as a symbol of its own: under this compiler the two
 * compile differently as soon as a function touches the object twice (see
 * "The vector-access mechanism" in notes/playerStateUpdate/HANDOFF.md), so the
 * spelling is a claim the ROM can test. Where a file is byte-exact only with
 * the free-standing spelling, it keeps its own declaration, marked
 * FREE-STANDING EXCEPTION with the measurement, and
 * notes/reconcile/EXCEPTIONS.md lists it.
 *
 * Kept in address order, and for the .bss that order is load-bearing:
 *
 * THE .bss RULE: ALL OF A DEFINING FILE'S UNINITIALISED GLOBALS, OR NONE.
 * A file that DEFINES its uninitialised globals (today src/game/input.c;
 * the Makefile's `COMM_IN_ORDER := 1` lines mark them) gets them placed in
 * .bss in the order it FIRST DECLARES them, headers included: cc1 writes the
 * .comm lines at the end of the file in first-declaration order and the link
 * keeps it (notes/STITCH_FREE.md, "What a header may and may not do";
 * measured there with gPads and gSiMesgQ). So an `extern` here for one
 * such global, seen before the file's own definitions, moves that variable
 * to the front of the file's block and the ROM no longer matches. Therefore:
 *
 *   - Either this header declares EVERY uninitialised global the file
 *     defines, private ones too, as one run in address order (which is the
 *     order this header is kept in anyway, and is then information the ROM
 *     gives: the order the original declared them in), or it declares NONE
 *     of them and the files that use one keep a local `extern`.
 *   - "All" is the end state. A file is at "none" only while something
 *     stands in the way, and the reason is written at the table below.
 *   - Initialised globals are not affected: .data follows the definition.
 *
 * notes/reconcile/var.py enforces it (it refuses to add one such global by
 * itself; `var.py bss FILE` adds a file's whole set in one step and
 * `var.py check` verifies the header), and `make objcheck` fails on a
 * violation, since the defining object's .bss symbols move; its message says
 * so.
 *
 *   defining file         state  since
 *   src/game/input.c   all    its fourteen, gPadRecordFrame .. gContPads, are
 *                                one run below, in the order the file
 *                                defines them. (It was at "none" while two
 *                                of them had SDK types no game file could
 *                                name; PR/os_cont.h ended that.)
 *   src/game/texbank.c   all    its four, gPalAnimTex .. gPalAnimTexCount.
 *   src/game/objbank.c   all    its one, gObjBanks.
 *   src/game/sound.c   all    its six, gAmbSnds .. gMusicSong.
 *   src/game/camera.c   all    its three, gCamEye .. D_8028FB98.
 *   src/game/player.c   all    its sixteen, D_8028FBA0 .. gPlayerActor.
 *   src/game/platform.c   all    its two, gPlatChains and gPlatList.
 *   src/game/debug.c   all    its eleven, D_802978E8 .. gTexAiRipple.
 *   src/game/light.c   all    its ten, D_80297C30 .. gLights.
 *   src/game/wind.c   all    its one, gWindList.
 *   src/game/collect.c   all    its four, gCollectList .. gGaribGpList.
 *   src/game/spike.c   all    its one, gSpikeList.
 *   src/game/puzzle.c   all    its four, gPuzzleCamPos .. gPuzzleVars.
 *   src/game/nme.c   all    its three, gNmeTypeCounts .. gNmes.
 *   src/game/ball.c   all    its sixteen, gBallHoldOffset .. D_8029FA60.
 *   src/game/water.c   all    its one, gUnderwaterPhase.
 *   src/game/particle.c   all    its two, gPclBeh and gPcls.
 *   src/game/cheat.c   all    its three, gCheatCodeGlyphs .. gCheatCodeShown.
 *   src/game/levelcode.c   all    its twenty globals; it defines its .bss
 *                                above its #include of this header, because
 *                                three of the block are static.
 *   src/game/savegame.c   all    its three, gInitials .. gSaveChecksums.
 *   src/game/cameo.c   all    its six, gCameoSavedCamFollow .. gCameos.
 *   src/game/levplat.c   all    its nine globals; .bss defined above the
 *                                #include (two statics).
 *   src/game/game.c   none   .bss defined above the #include (eight
 *                                statics); other files keep local externs.
 *   src/game/options.c   none   its four are declared where they are used.
 *   src/game/namescr.c   none   its one is used by no other file.
 *   src/game/lzss.c   none   its two are used by no other file.
 *   src/game/audioinit.c   none   its one has a type only that file has.
 *
 *   src/game/worldobj.c   all    its fourteen, gTipHint .. gWeather, one
 *                                run in address order (the extent is in
 *                                notes/DATA_HIGH_EXTENTS.md).
 */

#include "common.h"
#include "structs.h"

/* TRANSITIONAL (refactor step 4): every module header. Files will
 * include the module headers they use instead, and this header goes. */
#include "types.h"
#include "maths.h"
#include "actor.h"
#include "objbank.h"
#include "draw.h"
#include "anim.h"
#include "collide.h"
#include "camera.h"
#include "input.h"
#include "sound.h"
#include "platform.h"
#include "shadow.h"
#include "nmeai.h"
#include "nme.h"
#include "texbank.h"
#include "screen.h"
#include "particle.h"
#include "bullet.h"
#include "text.h"
#include "player.h"
#include "ball.h"
#include "light.h"
#include "menu.h"
#include "records.h"
#include "game.h"
#include "cameo.h"
#include "savegame.h"
#include "worldobj.h"
#include "water.h"
#include "cheat.h"
#include "messages.h"
#include "landload.h"
#include "collect.h"
#include "spike.h"
#include "puzzle.h"
#include "wind.h"
#include "memmap.h"
#include "libsn.h"
#include "levplat.h"
#include "lzss.h"
#include "levelcode.h"
#include "main.h"
#include "jalloc.h"
#include "sched.h"
#include "prof.h"
#include "debug.h"
#include "nmetype.h"
#include "slotsel.h"
#include "title.h"
#include "assets.h"

#endif /* VARIABLES_H */
