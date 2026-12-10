#ifndef _OS_MESSAGE_H_
#define _OS_MESSAGE_H_

#include "common.h"
#include "PR/os_thread.h"

/* The message interface's public types. They were in
 * src/libultra/os/osint.h, which includes this header now, as
 * do include/input.h and the game files that use it: the game defines queues of its own
 * (src/game/input.c, src/game/sched.c).
 */
typedef void *OSMesg;

/* OSMesgQueue. The six words osCreateMesgQueue writes, in the order it writes
 * them: "sw $v0, 0x0($a0)" and "sw $v0, 0x4($a0)" plant &__osThreadTail in the
 * two wait queues, "sw $zero, 0x8" and "sw $zero, 0xC" clear the counters, and
 * "sw $a2, 0x10" / "sw $a1, 0x14" store the third and second arguments -- which
 * is what fixes msgCount at 0x10 and msg at 0x14 rather than the reverse.
 */
typedef struct {
    struct OSThread_s *mtqueue;
    struct OSThread_s *fullqueue;
    s32       validCount;
    s32       first;
    s32       msgCount;
    OSMesg   *msg;
} OSMesgQueue;

typedef s32 OSEvent;


/* The functions. Each prototype is its definition's own first line (the file
 * is named), on one line; the game's files and the library both see it. A
 * game file that is byte-exact only with another declaration keeps its own,
 * marked PROTOTYPE EXCEPTION, and defines LOCAL_PROTOTYPE_<name> ahead of its
 * includes (notes/reconcile/EXCEPTIONS.md). Maintained with
 * notes/reconcile/sdkproto.py. */
void osCreateMesgQueue(OSMesgQueue *mq, OSMesg *msg, s32 msgCount); /* os/createmesgqueue.c */
s32 osRecvMesg(OSMesgQueue *mq, OSMesg *msg, s32 flag); /* os/recvmesg.c */
s32 osSendMesg(OSMesgQueue *mq, OSMesg msg, s32 flag); /* os/sendmesg.c */
void osSetEventMesg(OSEvent event, OSMesgQueue *mq, OSMesg msg); /* os/seteventmesg.c */

#endif /* _OS_MESSAGE_H_ */
