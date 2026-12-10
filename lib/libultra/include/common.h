#ifndef COMMON_H
#define COMMON_H

/* Shared types for decompiled Glover code.
 *
 * Kept deliberately small: only what decompiled functions actually need. The
 * N64 ABI here is 32-bit (o32), so long is 32 bits and long long is 64.
 */

typedef signed char        s8;
typedef unsigned char      u8;
typedef signed short       s16;
typedef unsigned short     u16;
typedef signed int         s32;
typedef unsigned int       u32;
typedef signed long long   s64;
typedef unsigned long long u64;

typedef float  f32;
typedef double f64;

#ifndef NULL
#define NULL ((void *)0)
#endif

#endif /* COMMON_H */
