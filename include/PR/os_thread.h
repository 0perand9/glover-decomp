#ifndef _OS_THREAD_H_
#define _OS_THREAD_H_

#include "common.h"

/* The public scalar types of the thread interface. They were in
 * src/libultra/os/osint.h, the library's private header, which includes this
 * one now; include/structs.h does too, so the game's files can name them.
 *
 * OSThread itself is NOT here: src/libultra/os/osint.h has only the head of
 * it (what the carved objects prove), so its size is not known and a game
 * file must not define one from it. A prototype that takes a thread names it
 * by tag, `struct OSThread_s *`.
 */
typedef s32 OSPri;
typedef s32 OSId;

struct OSThread_s;

#endif /* _OS_THREAD_H_ */
