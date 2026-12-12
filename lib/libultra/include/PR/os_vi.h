#ifndef _OS_VI_H_
#define _OS_VI_H_

#include "common.h"
#include "PR/os_message.h"
#include "PR/os_thread.h"

/* The video interface's public functions, as far as the game's files call
 * them. osViSetMode is not here: it takes an OSViMode, which is in the
 * library's private lib/libultra/src/io/viint.h.
 */

/* osViSetSpecialFeatures's bits, as the SDK's header spells them
 * (lib/libultra/src/io/viint.h has the same lines for the library). */
#define OS_VI_GAMMA_ON          0x0001
#define OS_VI_GAMMA_OFF         0x0002
#define OS_VI_GAMMA_DITHER_ON   0x0004
#define OS_VI_GAMMA_DITHER_OFF  0x0008
#define OS_VI_DIVOT_ON          0x0010
#define OS_VI_DIVOT_OFF         0x0020
#define OS_VI_DITHER_FILTER_ON  0x0040
#define OS_VI_DITHER_FILTER_OFF 0x0080

/* Indices of osViModeTable (lib/libultra/src/io/vitbl.c, whose entries carry
 * the SDK's names): the two modes the game's schedCreate is handed. */
#define OS_VI_NTSC_LAN1 2
#define OS_VI_MPAL_LAN1 30


/* The functions. Each prototype is its definition's own first line (the file
 * is named), on one line; the game's files and the library both see it. A
 * game file that is byte-exact only with another declaration keeps its own,
 * marked PROTOTYPE EXCEPTION, and defines LOCAL_PROTOTYPE_<name> ahead of its
 * includes (notes/reconcile/EXCEPTIONS.md). Maintained with
 * notes/reconcile/sdkproto.py. */
void osCreateViManager(OSPri pri); /* io/vimgr.c */
void osViBlack(u8 active); /* io/viblack.c */
void osViSetEvent(OSMesgQueue *mq, OSMesg msg, u32 retraceCount); /* io/visetevent.c */
void osViSetSpecialFeatures(u32 func); /* io/visetspecial.c */
void osViSetYScale(f32 scale); /* io/visetyscale.c */
void osViSwapBuffer(void *frameBufPtr); /* io/viswapbuf.c */
void *osViGetCurrentFramebuffer(void); /* io/vigetcurrframebuf.c */
void *osViGetNextFramebuffer(void); /* io/vigetnextframebuf.c */

#endif /* _OS_VI_H_ */
