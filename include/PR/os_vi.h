#ifndef _OS_VI_H_
#define _OS_VI_H_

#include "common.h"
#include "PR/os_thread.h"

/* The video interface's public functions, as far as the game's files call
 * them. osViSetMode is not here: it takes an OSViMode, which is in the
 * library's private src/libultra/io/viint.h.
 */


/* The functions. Each prototype is its definition's own first line (the file
 * is named), on one line; the game's files and the library both see it. A
 * game file that is byte-exact only with another declaration keeps its own,
 * marked PROTOTYPE EXCEPTION, and defines LOCAL_PROTOTYPE_<name> ahead of its
 * includes (notes/reconcile/EXCEPTIONS.md). Maintained with
 * notes/reconcile/sdkproto.py. */
void osCreateViManager(OSPri pri); /* io/vimgr.c */
void osViBlack(u8 active); /* io/viblack.c */
void osViSetEvent(void *mq, void *msg, u32 retraceCount); /* io/visetevent.c */
void osViSetSpecialFeatures(u32 func); /* io/visetspecial.c */
void osViSetYScale(f32 scale); /* io/visetyscale.c */
void osViSwapBuffer(void *frameBufPtr); /* io/viswapbuf.c */
void *osViGetCurrentFramebuffer(void); /* io/vigetcurrframebuf.c */
void *osViGetNextFramebuffer(void); /* io/vigetnextframebuf.c */

#endif /* _OS_VI_H_ */
