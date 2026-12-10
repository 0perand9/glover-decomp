#ifndef _STDDEF_H_
#define _STDDEF_H_

/* The subset of the SDK's <stddef.h> that the libc objects in this ROM need.
 * size_t is 32 bits here: memcpy's count arrives in $a2 and is counted down
 * with addiu/-1 and tested with bnez, a 32-bit register operation, and
 * strlen's return is a 32-bit subu. */
typedef unsigned int size_t;

#ifndef NULL
#define NULL ((void *)0)
#endif

#endif /* _STDDEF_H_ */
