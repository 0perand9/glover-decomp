#ifndef STRUCTS_H
#define STRUCTS_H

/* The game's shared types, each defined once.
 *
 * LAYOUT OF include/ (the SDK's own headers are PR/ and the libc ones):
 *
 *   common.h     the scalar typedefs; the SDK sources include it too
 *   structs.h    types more than one game file uses        (this file)
 *   functions.h  prototypes of the game's functions
 *   variables.h  the game's globals
 *
 * Three files because a prototype and a global both need the types and
 * nothing else needs anything: structs.h is at the bottom and the other two
 * include it. It is the layout the other N64 decompilations use, so the next
 * reader knows where to look. The game files include all three after
 * common.h; the SDK directories include none of them (PR/gu.h has an MtxF of
 * its own).
 *
 * SDK TYPES THE GAME USES come the other way: this file includes the SDK's
 * PUBLIC header that defines them, one small header per need, and no game
 * file keeps a copy. Today: PR/os_cont.h (OSContStatus, OSContPad),
 * PR/os_thread.h (OSPri, OSId), PR/os_message.h (OSMesg, OSMesgQueue,
 * OSEvent), PR/os_time.h (OSTime, OSTimer) and PR/sp.h (Sprite, Bitmap, and
 * the sprite library's prototypes; it brings PR/gbi.h: Gfx, Vtx, Mtx, Light,
 * Ambient). The SDK's
 * private headers (src/libultra/os/osint.h and the ones beside the sources)
 * are not included from here: they carry the library's internals.
 *
 * WHAT MAY BE HERE. A type is here only when every file that used to define
 * it has been compared field by field (notes/reconcile/inventory_structs.md)
 * and each file's object is byte-identical with the shared definition (make
 * objcheck). A member that code reads or writes is named; a member no matched
 * function touches is padding and says so. Where two files disagreed and the
 * ROM decided, the comment at the member cites the instruction; where it did
 * not, the comment says CHOICE.
 *
 * WHAT MAY NOT. No object base or extent that the ROM does not show. Where a
 * base is "A or B, the ROM does not say", that is what the comment says.
 *
 * A name here cannot be redefined by a .c (this cc1 rejects even an identical
 * second typedef), so types private to one file keep living in that file,
 * under names that do not collide with these.
 */

#include "common.h"
#include "PR/os_cont.h"
#include "PR/os_thread.h"
#include "PR/os_message.h"
#include "PR/os_time.h"
#include "PR/os_vi.h"
#include "PR/sp.h"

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

#endif /* STRUCTS_H */
