#ifndef _ASSERT_H_
#define _ASSERT_H_

/* The IRIX assert() the SDK libraries were built against. It quotes its own
 * parameter name rather than stringifying the condition, which is why every
 * asserting object in this ROM leaves "EX\0" at the head of its .rodata run
 * instead of the text of the expression. Recovered from the ROM, not assumed:
 * the first argument string really is the four bytes "EX\0\0". */
extern void __assert(const char *, const char *, s32);

#ifdef NDEBUG
#define assert(EX) ((void)0)
#else
#define assert(EX) ((EX) ? (void)0 : __assert("EX", __FILE__, __LINE__))
#endif

#endif
