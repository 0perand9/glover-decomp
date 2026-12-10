#ifndef _OS_SYSTEM_H_
#define _OS_SYSTEM_H_

/* The values of osTvType (the low-memory OS word at 0x80000300, which the
 * game's files spell D_80000300), as the SDK's header spells them.
 * lib/libultra/src/os/osint.h has two of them privately, the same values:
 * osInitialize and __osViInit select PAL on 0 and MPAL on 2, and NTSC
 * otherwise. */
#define OS_TV_PAL  0
#define OS_TV_NTSC 1
#define OS_TV_MPAL 2

#endif /* _OS_SYSTEM_H_ */
