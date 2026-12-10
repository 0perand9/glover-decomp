#ifndef _OS_THREAD_H_
#define _OS_THREAD_H_

#include "common.h"

/* The public scalar types of the thread interface. They were in
 * lib/libultra/src/os/osint.h, the library's private header, which includes this
 * one now; the game's files include it themselves (include_files.py).
 *
 * OSThread itself is NOT here: lib/libultra/src/os/osint.h has only the head of
 * it (what the carved objects prove), so its size is not known and a game
 * file must not define one from it. A prototype that takes a thread names it
 * by tag, `struct OSThread_s *`.
 */
typedef s32 OSPri;
typedef s32 OSId;

struct OSThread_s;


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
