#ifndef OSINT_H
#define OSINT_H

/* The os/ layer's private header. The SDK keeps a header like this beside the
 * library sources rather than in the public include tree, which is why it
 * lives here and not in include/PR -- the same arrangement io/ already uses
 * for siint.h, piint.h and viint.h.
 *
 * Every structure offset below is read out of this ROM, not assumed. The
 * accessors that establish each one are named against the field.
 */

#include "common.h"

typedef s32   OSPri;
typedef s32   OSId;
typedef void *OSMesg;
typedef u64   OSTime;

/* OSThread. Only the head of the structure is needed by the objects carved so
 * far, and only those fields are declared: giving the thread context a shape
 * it has not been proved to have would be inventing layout.
 *
 *   +0x00 next      -- __osDequeueThread walks "lw $v0, 0x0($v0)", and
 *                      osCreateMesgQueue seeds both queue heads with the
 *                      address of __osThreadTail, whose own first word is a
 *                      next pointer.
 *   +0x04 priority  -- the second word of __osThreadTail, which thread.c
 *                      initialises to -1 so that every real thread sorts
 *                      ahead of the tail sentinel.
 */
typedef struct OSThread_s {
    struct OSThread_s *next;
    OSPri              priority;
} OSThread;

/* OSMesgQueue. The six words osCreateMesgQueue writes, in the order it writes
 * them: "sw $v0, 0x0($a0)" and "sw $v0, 0x4($a0)" plant &__osThreadTail in the
 * two wait queues, "sw $zero, 0x8" and "sw $zero, 0xC" clear the counters, and
 * "sw $a2, 0x10" / "sw $a1, 0x14" store the third and second arguments -- which
 * is what fixes msgCount at 0x10 and msg at 0x14 rather than the reverse.
 */
typedef struct {
    OSThread *mtqueue;
    OSThread *fullqueue;
    s32       validCount;
    s32       first;
    s32       msgCount;
    OSMesg   *msg;
} OSMesgQueue;

/* The sentinel both message-queue wait lists and the thread queues terminate
 * on, at 0x801F43F0. It is a two-word structure rather than a whole OSThread:
 * only its next and priority fields are ever touched, and taking the address
 * of its next field is the same address as the structure itself, which is the
 * value osCreateMesgQueue stores.
 */
extern struct __osThreadTail_s {
    OSThread *next;
    OSPri     priority;
} __osThreadTail;

/* Kernel state. __osCurrentTime at 0x802AD5E8 is the 64-bit software clock and
 * __osBaseCounter at 0x802AD5E0 is the CP0 Count value it was last aligned to;
 * osGetTime reads exactly those two and nothing else.
 */
extern OSTime __osCurrentTime;
extern u32    __osBaseCounter;

extern u32  osGetCount(void);
extern u32  __osDisableInt(void);
extern void __osRestoreInt(u32);

extern void __osDequeueThread(OSThread **queue, OSThread *t);

#endif /* OSINT_H */
