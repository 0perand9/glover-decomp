#ifndef _OS_MESSAGE_H_
#define _OS_MESSAGE_H_

#include "common.h"
#include "PR/os_thread.h"

/* The message interface's public types. They were in
 * lib/libultra/src/os/osint.h, which includes this header now, as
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

/* osRecvMesg / osSendMesg's flag, and osSetEventMesg's events, as the SDK's
 * header spells them (lib/libultra/src/os/osint.h and the library files that
 * define a few of them privately have the same values). */
#define OS_MESG_NOBLOCK 0
#define OS_MESG_BLOCK   1

#define OS_EVENT_SW1          0
#define OS_EVENT_SW2          1
#define OS_EVENT_CART         2
#define OS_EVENT_COUNTER      3
#define OS_EVENT_SP           4
#define OS_EVENT_SI           5
#define OS_EVENT_AI           6
#define OS_EVENT_VI           7
#define OS_EVENT_PI           8
#define OS_EVENT_DP           9
#define OS_EVENT_CPU_BREAK    10
#define OS_EVENT_SP_BREAK     11
#define OS_EVENT_FAULT        12
#define OS_EVENT_THREADSTATUS 13
#define OS_EVENT_PRENMI       14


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
