/* os/getthreadpri.c -- osGetThreadPri, vram 0x801CEDD0-0x801CEDE8. One
 * function, which is the whole object.
 *
 * Identified from shape: a null argument is replaced by the thread pointer in
 * the .data word at 0x801F4400, then +0x04 is loaded and returned. 0x801F4400
 * is the word __osDispatchThread (0x801C6DE4) and __osEnqueueAndYield
 * (0x801C6C84) both write, i.e. __osRunningThread, and "field +0x04 of the
 * current thread when the caller passes NULL" is the priority accessor.
 *
 * Boundaries: the object below it is vimgr.c (0x801CEAA0-0x801CEDD0), whose
 * last function ends flush on the 16-byte boundary this one starts at, so the
 * lower seam is a flush bet rather than a pad proof; it is taken on the
 * strength of osGetThreadPri belonging to os/ and not to the VI manager, and
 * on the one-function-per-object rule this library follows everywhere else.
 * The upper seam is the 8-byte pad at 0x801CEDE8.
 */
#include "common.h"

typedef struct OSThread_s {
    /* 0x00 */ struct OSThread_s *next;
    /* 0x04 */ s32 priority;
} OSThread;

extern OSThread *__osRunningThread;

s32 osGetThreadPri(OSThread *t) {
    if (t == NULL) {
        t = __osRunningThread;
    }
    return t->priority;
}
