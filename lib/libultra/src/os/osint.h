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

/* OSPri, OSId, OSMesg, OSMesgQueue, OSEvent, OSTime and OSTimer are the
 * SDK's PUBLIC types (the game's files use them too): they are in
 * lib/libultra/include/PR/os_thread.h, os_message.h and os_time.h, with what this ROM
 * shows of each. */
#include "PR/os_thread.h"
#include "PR/os_message.h"
#include "PR/os_time.h"

/* OSThread and its saved register file are the SDK's public types:
 * lib/libultra/include/PR/os_thread.h. */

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

/* Kernel state, timerintr.c's commons, declared here in the order the ROM
 * lays them out (0x802AD5E0..0x802AD620): cc1 writes an object's `.comm`
 * lines in the order of each symbol's FIRST declaration, headers included,
 * and the SDK's linker allocated them in that order (Makefile,
 * SDK_COMM_IN_ORDER). __osBaseCounter at 0x802AD5E0 is the CP0 Count value
 * the software clock was last aligned to; __osViIntrCount at 0x802AD5E4 sits
 * between it and __osCurrentTime, the 64-bit clock at 0x802AD5E8 (8-aligned);
 * __osTimerServicesInit clears those three in that order, and osGetTime reads
 * the first and the third. __osTimerCounter at 0x802AD5F0 is the CP0 Count
 * value the timer list was last serviced at.
 */
extern u32    __osBaseCounter;
extern u32    __osViIntrCount;
extern OSTime __osCurrentTime;
extern u32    __osTimerCounter;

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


extern __OSEventState __osEventStateTab[];


/* The timer list head at 0x801F4410. osSetTimer compares __osTimerList->next
 * against the timer it just inserted to decide whether the hardware compare
 * register has to be reprogrammed.
 */
extern OSTimer *__osTimerList;

extern OSTime __osInsertTimer(OSTimer *t);
extern void   __osSetTimerIntr(OSTime tim);
extern void   __osSetCompare(u32 value);

#endif /* OSINT_H */
