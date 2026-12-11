#ifndef _OS_H_
#define _OS_H_

#include "common.h"

/* The SDK's public address conversion, as its os.h spells it: a KSEG0
 * address minus the segment base. The game hands the RSP its matrices,
 * frame-area records and framebuffers this way. os_internal.h's K0_TO_PHYS
 * masks instead, which compiles differently; the two are not interchangeable
 * here. */
#define OS_K0_TO_PHYSICAL(x) (u32)(((char *)(x) - 0x80000000))

#endif /* _OS_H_ */
