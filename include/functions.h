#ifndef FUNCTIONS_H
#define FUNCTIONS_H

/* Prototypes of the game's own functions, each written once.
 *
 * A function is here when it is defined in C and some other file calls it.
 * The prototype is the definition's own first line: where a caller used to
 * declare it differently, the caller was changed, and the change was accepted
 * only if the caller's object came out byte-identical (make objcheck).
 *
 * A prototype wrapped in `#ifndef LOCAL_PROTOTYPE_<name>` has callers that are
 * byte-exact only with a different declaration. Those files define the macro
 * and keep their own declaration, marked PROTOTYPE EXCEPTION, with the
 * measurement; notes/reconcile/EXCEPTIONS.md lists them all. That means the
 * original caller saw another declaration or none, and it is recorded rather
 * than forced.
 *
 * Kept in address order, one section per defining file. Every prototype is on
 * ONE line: tools/asm_processor.py takes a wrapped one for a definition.
 * Maintained with notes/reconcile/proto.py.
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

#endif /* FUNCTIONS_H */
