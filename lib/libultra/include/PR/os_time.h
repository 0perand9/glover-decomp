#ifndef _OS_TIME_H_
#define _OS_TIME_H_

#include "common.h"
#include "PR/os_message.h"

/* The timer interface's public types, from lib/libultra/src/os/osint.h (which
 * includes this header now). */
typedef u64 OSTime;

/* OSTimer, laid out by the six stores at the head of osSetTimer: next and prev
 * at 0x0 and 0x4, the 64-bit interval at 0x8, the 64-bit countdown value at
 * 0x10, then the queue at 0x18 and the message at 0x1C. The two OSTime fields
 * are written as register pairs, which is what shows them to be 64 bits wide
 * rather than two unrelated words.
 */
typedef struct OSTimer_s {
    struct OSTimer_s *next;
    struct OSTimer_s *prev;
    OSTime            interval;
    OSTime            value;
    OSMesgQueue      *mq;
    OSMesg            msg;
} OSTimer;


/* The functions. Each prototype is its definition's own first line (the file
 * is named), on one line; the game's files and the library both see it. A
 * game file that is byte-exact only with another declaration keeps its own,
 * marked PROTOTYPE EXCEPTION, and defines LOCAL_PROTOTYPE_<name> ahead of its
 * includes (notes/reconcile/EXCEPTIONS.md). Maintained with
 * notes/reconcile/sdkproto.py. */
OSTime osGetTime(void); /* os/gettime.c */
s32 osSetTimer(OSTimer *t, OSTime countdown, OSTime interval, OSMesgQueue *mq, OSMesg msg); /* os/settimer.c */

#endif /* _OS_TIME_H_ */
