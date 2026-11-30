#ifndef _OS_MESSAGE_H_
#define _OS_MESSAGE_H_

#include "common.h"
#include "PR/os_thread.h"

/* The message interface's public types. They were in
 * src/libultra/os/osint.h, which includes this header now, as
 * include/structs.h does: the game defines queues of its own
 * (src/code_80133E60.c, src/code_8017F25C.c).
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

#endif /* _OS_MESSAGE_H_ */
