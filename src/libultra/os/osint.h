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
    struct OSThread_s  *next;
    OSPri               priority;
    struct OSThread_s **queue;
    struct OSThread_s  *tlnext;
    u16                 state;
    u16                 flags;
    OSId                id;
    s32                 fp;
} OSThread;

/* Thread states. osYieldThread stores the halfword 2 into state, which is the
 * runnable state -- it is putting the current thread back on the run queue,
 * not blocking it.
 */
#define OS_STATE_STOPPED  1
#define OS_STATE_RUNNABLE 2
#define OS_STATE_RUNNING  4
#define OS_STATE_WAITING  8

/* The RCP bit pair of the interrupt mask. __osResetGlobalIntMask spells the
 * constant out as an "ori $s0, $s0, 0x401" -- see resetglobalintmask.c.
 */
#define OS_IM_RCP 0x401

typedef u32 OSHWIntr;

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
extern void __osEnqueueAndYield(OSThread **queue);
extern void __osEnqueueThread(OSThread **queue, OSThread *t);
extern void __osDispatchThread(void);
extern OSThread *__osPopThread(OSThread **queue);

extern void osStartThread(OSThread *t);

/* The blocking flag osSendMesg and osRecvMesg take. Both compare it against a
 * literal in the ROM -- osRecvMesg branches on "flag != 0" to decide whether
 * to give up, and osSendMesg branches on "flag == 1" to decide whether to
 * wait -- which is what fixes NOBLOCK as 0 and BLOCK as 1.
 */
#define OS_MESG_NOBLOCK 0
#define OS_MESG_BLOCK   1

/* The thread queues, in the order the ROM lays them out immediately above
 * __osThreadTail: __osRunQueue at 0x801F43F8, __osActiveQueue at 0x801F43FC,
 * __osRunningThread at 0x801F4400. __osThreadTail occupies the two words at
 * 0x801F43F0 just below, so the four line up exactly as the SDK's thread.c
 * declares them.
 */
extern OSThread *__osRunQueue;
extern OSThread *__osActiveQueue;
extern OSThread *__osRunningThread;

/* The OS-internal mask of interrupts the hardware is allowed to raise at all,
 * at 0x801F43E0. osSetIntMask reads it and the two accessors below are the
 * only writers.
 */
extern u32 __OSGlobalIntMask;

/* The event dispatch table at 0x802AD560, written by osSetEventMesg and read
 * by exceptasm.s's send_mesg. Each entry is eight bytes: osSetEventMesg scales
 * the event number with "sll $s0, $s0, 3" before adding the table base, then
 * stores the queue at +0x0 and the message at +0x4.
 */
typedef struct {
    OSMesgQueue *messageQueue;
    OSMesg       message;
} __OSEventState;

typedef s32 OSEvent;

extern __OSEventState __osEventStateTab[];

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

/* The timer list head at 0x801F4410. osSetTimer compares __osTimerList->next
 * against the timer it just inserted to decide whether the hardware compare
 * register has to be reprogrammed.
 */
extern OSTimer *__osTimerList;

extern OSTime __osInsertTimer(OSTimer *t);
extern void   __osSetTimerIntr(OSTime tim);

#endif /* OSINT_H */
