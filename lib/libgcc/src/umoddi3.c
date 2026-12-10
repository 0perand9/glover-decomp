/* libgcc's __umoddi3, vram 0x801D41A0-0x801D41CC (ROM 0xD51A0-0xD51CC). One
 * function, 11/11, and the last code in the image: .text ends where it does.
 *
 * See lib/libgcc/src/udivdi3.c for why this is the compiler's runtime and not the
 * SDK's ll.c. Named by cc1: "ull % base" on two unsigned long longs emits a
 * call to __umoddi3, and _Litob in libc/xlitob.c is such a call site.
 *
 * It hands __udivmoddi4 the address of a local for the remainder, drops the
 * quotient and returns what was stored. Like __udivdi3 it CALLS the worker;
 * see lib/libgcc/src/udivmoddi4.c for what that says about the libgcc it came
 * from.
 *
 * Below, the four bytes at 0x801D419C are an SN object record ("$bas"), so
 * the seam under this object is proved. Assembled at -O1 like the other
 * libgcc objects: the epilogue is "lw $ra / addiu $sp / jr $ra / nop".
 */
typedef unsigned long long UDItype;

extern UDItype __udivmoddi4(UDItype n, UDItype d, UDItype *rp);

UDItype __umoddi3(UDItype u, UDItype v)
{
    UDItype w;

    (void)__udivmoddi4(u, v, &w);

    return w;
}
