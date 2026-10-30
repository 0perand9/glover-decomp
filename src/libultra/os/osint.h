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
/* The saved register file of a suspended thread. osCreateThread writes five of
 * its fields, and those five are what anchor the whole layout -- the register
 * file between them is forced by the spacing, since every general register
 * slot is eight bytes wide:
 *
 *   thread 0x038  context.a0     sign-extended argument
 *   thread 0x0F0  context.sp     sign-extended stack pointer, less 16
 *   thread 0x100  context.ra     sign-extended &__osCleanupThread
 *   thread 0x118  context.sr     0xFF03
 *   thread 0x11C  context.pc     the entry point
 *   thread 0x128  context.rcp    0x3F
 *   thread 0x12C  context.fpcsr  0x01000800
 *
 * The context begins at thread offset 0x20 rather than 0x1C: fp is a single
 * word at 0x18, and the eight-byte alignment of the first register slot pads
 * the four bytes after it.
 */
typedef struct {
    /* 0x000 */ u64 at, v0, v1;
    /* 0x018 */ u64 a0, a1, a2, a3;
    /* 0x038 */ u64 t0, t1, t2, t3, t4, t5, t6, t7;
    /* 0x078 */ u64 s0, s1, s2, s3, s4, s5, s6, s7;
    /* 0x0B8 */ u64 t8, t9;
    /* 0x0C8 */ u64 gp, sp, s8, ra;
    /* 0x0E8 */ u64 lo, hi;
    /* 0x0F8 */ u32 sr, pc, cause, badvaddr, rcp, fpcsr;
    /* 0x110 */ u64 fp0, fp2, fp4, fp6, fp8, fp10, fp12, fp14;
    /* 0x150 */ u64 fp16, fp18, fp20, fp22, fp24, fp26, fp28, fp30;
} __OSThreadContext;

typedef struct OSThread_s {
    /* 0x000 */ struct OSThread_s  *next;
    /* 0x004 */ OSPri               priority;
    /* 0x008 */ struct OSThread_s **queue;
    /* 0x00C */ struct OSThread_s  *tlnext;
    /* 0x010 */ u16                 state;
    /* 0x012 */ u16                 flags;
    /* 0x014 */ OSId                id;
    /* 0x018 */ s32                 fp;
    /* 0x020 */ __OSThreadContext   context;
} OSThread;

/* The initial CP0 status word osCreateThread plants, "ori $v0, $zero, 0xFF03":
 * every interrupt mask bit set, interrupts enabled, and EXL set so the thread
 * starts inside an exception context that the dispatcher unwinds.
 */
#define SR_IE    0x0001
#define SR_EXL   0x0002
#define SR_IMASK 0xFF00

/* The RCP half of the interrupt mask, shifted down to the six bits the
 * context's rcp word holds -- "addiu $v0, $zero, 0x3F".
 */
#define RCP_IMASK      0x3F0000
#define RCP_IMASKSHIFT 16

/* The initial FP control/status, "lui/ori 0x01000800": flush denormals to zero
 * and enable the invalid-operation exception, rounding to nearest.
 */
#define FPCSR_FS    0x01000000
#define FPCSR_EV    0x00000800
#define FPCSR_RM_RN 0x00000000

/* Every interrupt source enabled. osCreateThread folds this against the masks
 * above at compile time, which is why the ROM shows only the results.
 */
#define OS_IM_ALL 0x003FFF01

/* Boot-time constants osInitialize uses, each pinned by its own ROM literal:
 * SR_CU1 is the `lui $a0,(0x20000000>>16)` OR'd into the SR; the four vector
 * bases are the `lui/ori` pairs on the exception copies (the first is a bare
 * %hi lui, which is how UT_VEC is distinguishable from the other three);
 * PIF_RAM_END-3 is the spun address 0x1FC007FC; OS_CLOCK_RATE is the .data
 * init word-pair at 0x801F43D0 before the *3/4 rewrite; and the three clock
 * constants are the lui/ori pairs of the tv-type chain. The selector values
 * come from the landed io/vi.c, whose byte-exact __osViInit selects on the
 * same global: 0 takes PAL, 2 takes MPAL, anything else falls through to
 * NTSC -- so OS_TV_PAL is 0 and OS_TV_MPAL is 2, and the NTSC arm needs no
 * constant. */
#define TRUE  1                  /* osInitialize's `addiu $v0,$zero,0x1` */
#define FALSE 0
#define SR_CU1             0x20000000
#define PIF_RAM_END        0x1FC007FF   /* END-3 is the spun 0x1FC007FC -- the
                                           last word's base, not (start+0x40) */
#define UT_VEC             0x80000000
#define XUT_VEC            0x80000080
#define ECC_VEC            0x80000100
#define E_VEC              0x80000180
#define OS_CLOCK_RATE      62500000
#define OS_APP_NMI_BUFSIZE 0x40          /* the `addiu $a1,$zero,0x40` slot */
#define OS_TV_PAL          0
#define OS_TV_MPAL         2
#define VI_NTSC_CLOCK      48681812      /* 0x02E6D354 */
#define VI_MPAL_CLOCK      48628316      /* 0x02E6025C */
#define VI_PAL_CLOCK       49656530      /* 0x02F5B2D2 */

extern void __osCleanupThread(void);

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

/* The two CP0 status mask bits io/devmgr.c's arguments are built from. They
 * arrive as full lui/ori immediates -- 0x100401 at 0x801D14B4 and 0x100C01
 * at 0x801D15A0 -- and the relation between them is the evidence:
 * 0x100C01 = 0x100401 | SR_IBIT4 forces SR_IBIT4 = 0x800 (the SI bit, which
 * the reference's second call names: __osSetGlobalIntMask(OS_IM_PI |
 * SR_IBIT4)), and the 0x100000 both share is SR_IBIT5, the PI bit -- so
 * OS_IM_PI itself decomposes exactly into this repo's SR_IBIT5 plus the
 * OS_IM_RCP pair above.
 */
#define SR_IBIT4   0x00000800
#define SR_IBIT5   0x00100000
#define OS_IM_PI   (SR_IBIT5 | OS_IM_RCP)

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

/* __osViIntrCount sits at 0x802AD5E4, in the word between __osBaseCounter and
 * __osCurrentTime -- __osTimerServicesInit clears all three in that order.
 * __osTimerCounter is the CP0 Count value the timer list was last serviced at.
 */
extern u32 __osViIntrCount;
extern u32 __osTimerCounter;

extern u32  osGetCount(void);
extern u32  __osDisableInt(void);
extern void __osRestoreInt(u32);

extern void __osDequeueThread(OSThread **queue, OSThread *t);
extern void __osEnqueueAndYield(OSThread **queue);
extern void __osEnqueueThread(OSThread **queue, OSThread *t);
extern void __osDispatchThread(void);
extern OSThread *__osPopThread(OSThread **queue);

extern void osStartThread(OSThread *t);
extern s32  osSendMesg(OSMesgQueue *mq, OSMesg msg, s32 flag);
/* The head-insertion form, os/jammesg.c. Same signature; it differs only in
 * stepping mq->first backwards instead of appending at first + validCount. */
extern s32  osJamMesg(OSMesgQueue *mq, OSMesg msg, s32 flag);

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
extern void   __osSetCompare(u32 value);

#endif /* OSINT_H */
