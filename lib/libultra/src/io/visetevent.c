/* io/visetevent.c -- osViSetEvent, vram 0x801CEE00-0x801CEE58. One function,
 * which is the whole object.
 *
 * Identified from the three stores it makes into __osViNext (0x801F4764)
 * between __osDisableInt and __osRestoreInt: the first argument goes to +0x10,
 * the second to +0x14 and the third, halfword-wide, to +0x02. That is the
 * (queue, message, retrace count) triple of the VI event registration, and it
 * is what pins +0x10/+0x14 as the context's message queue and message and
 * +0x02 as its retrace counter.
 *
 * Boundaries: 4-byte pad ending at 0x801CEE00 below, 8-byte pad at 0x801CEE58
 * above.
 */
#include <PR/os_vi.h>
#include "viint.h"

void osViSetEvent(OSMesgQueue *mq, OSMesg msg, u32 retraceCount) {
    u32 saveMask = __osDisableInt();

    __osViNext->msgq = mq;
    __osViNext->msg = msg;
    __osViNext->retraceCount = retraceCount;
    __osRestoreInt(saveMask);
}
