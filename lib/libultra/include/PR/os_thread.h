#ifndef _OS_THREAD_H_
#define _OS_THREAD_H_

#include "common.h"

/* The public types of the thread interface. They were in
 * lib/libultra/src/os/osint.h, the library's private header, which includes this
 * one now; the game's files include it themselves (include_files.py).
 *
 * OSThread is 0x1B0 bytes: the game's scheduler record holds three of them
 * back to back (src/game/sched.c, 0x158/0x308/0x4B8), and the audio
 * manager's record has its queues 0x1B0 bytes behind its thread. The
 * prototypes name it by tag, `struct OSThread_s *`, as they always have.
 */
typedef s32 OSPri;
typedef s32 OSId;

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

/* The functions. Each prototype is its definition's own first line (the file
 * is named), on one line; the game's files and the library both see it. A
 * game file that is byte-exact only with another declaration keeps its own,
 * marked PROTOTYPE EXCEPTION, and defines LOCAL_PROTOTYPE_<name> ahead of its
 * includes (notes/reconcile/EXCEPTIONS.md). Maintained with
 * notes/reconcile/sdkproto.py. */
void osCreateThread(struct OSThread_s *t, OSId id, void (*entry)(void *), void *arg, void *sp, OSPri p); /* os/createthread.c */
void osStartThread(struct OSThread_s *t); /* os/startthread.c */
void osStopThread(struct OSThread_s *t); /* os/stopthread.c */
void osSetThreadPri(struct OSThread_s *t, OSPri pri); /* os/setthreadpri.c */
void osInitialize(void); /* os/initialize.c */

#endif /* _OS_THREAD_H_ */
