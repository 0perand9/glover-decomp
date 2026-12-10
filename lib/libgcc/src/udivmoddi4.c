/* libgcc's __udivmoddi4, vram 0x801D3B60-0x801D419C (ROM 0xD4B60-0xD519C).
 * One function, 399/399, plus the object's own table: the 256-byte
 * leading-zero-count table at vram 0x8010C070 (ROM 0xD070-0xD170).
 *
 * See lib/libgcc/src/udivdi3.c for why this is the compiler's runtime and not the
 * SDK's ll.c. This is the worker the other three helpers call: a 64-by-64
 * unsigned divide done a 32-bit word at a time, returning the quotient and,
 * when the third argument is non-null, storing the remainder through it. The
 * third argument is the fifth o32 word, which is why the function opens by
 * reading sp+0x18.
 *
 * What the ROM shows about WHICH libgcc this is, each read off the code:
 *
 * - It is an out-of-line function that __udivdi3, __divdi3 and __umoddi3 call.
 *   gcc 2.7.2.3's libgcc2.c makes it "static inline" inside each of those
 *   objects, so they would contain a copy and not a jal. The SN library was
 *   built from the older arrangement.
 *
 * - The 32x32->64 multiply is "multu / mflo / mfhi" back to back, at
 *   0x801D4100. That is an asm template naming both moves itself. The later
 *   longlong.h spells the multiply as a bare "multu" with "=l"/"=h" output
 *   constraints and lets the compiler copy LO and HI out afterwards; built
 *   that way cc1 emits "multu / mfhi / sltu / mflo" and the function is
 *   396/399, the three words being exactly those. So the template below is
 *   the three-instruction one.
 *
 * - There is no hardware two-word divide on MIPS, so each 64-by-32 step is
 *   the generic schoolbook routine on 16-bit digits (udiv_qrnnd below), which
 *   needs a normalised divisor; hence the shift counts from the table.
 *
 * Boundaries. Below, 0x801D3B60 is flush against __udivdi3 (see that file).
 * Above, the four bytes at 0x801D419C are an SN object record ("$bas"), kept
 * in the asm segment pad_801D419C. The table's run is closed the same way:
 * the twelve bytes under it at 0x8010C064 are stale linker-buffer text
 * ("XXZP6AXXZ@Z") padding this object's .rodata up to its 16-byte line, and
 * it ends flush on 0x8010C170. Nothing but this function references it.
 *
 * Assembled at -O1 like the other libgcc objects (Makefile).
 */
typedef unsigned char UQItype;
typedef int SItype;
typedef unsigned int USItype;
typedef long long DItype;
typedef unsigned long long UDItype;

#define SI_TYPE_SIZE 32

struct DIstruct {
    SItype high, low;
};

typedef union {
    struct DIstruct s;
    DItype ll;
} DIunion;

/* Half-word digits: the base is 2^16. */
#define __BITS4 (SI_TYPE_SIZE / 4)
#define __ll_B (1L << (SI_TYPE_SIZE / 2))
#define __ll_lowpart(t) ((USItype)(t) % __ll_B)
#define __ll_highpart(t) ((USItype)(t) / __ll_B)

/* (w1,w0) = u * v, unsigned. The template carries its own mflo/mfhi; see the
 * header for why it cannot be the form with LO/HI output constraints. */
#define umul_ppmm(w1, w0, u, v)                                         \
    __asm__("multu %2,%3\n\tmflo %0\n\tmfhi %1"                         \
            : "=d"((USItype)(w0)), "=d"((USItype)(w1))                  \
            : "d"((USItype)(u)), "d"((USItype)(v)))

/* (sh,sl) = (ah,al) - (bh,bl), the borrow being "the low difference came out
 * larger than what it was subtracted from". */
#define sub_ddmmss(sh, sl, ah, al, bh, bl)                              \
    do {                                                                \
        USItype __x;                                                    \
        __x = (al) - (bl);                                              \
        (sh) = (ah) - (bh) - (__x > (al));                              \
        (sl) = __x;                                                     \
    } while (0)

/* Divide the two-word (n1,n0) by the normalised word d, n1 < d: quotient to
 * q, remainder to r. Two rounds of estimate-a-16-bit-digit from the divisor's
 * high half, then correct it downwards at most twice. */
#define udiv_qrnnd(q, r, n1, n0, d)                                     \
    do {                                                                \
        USItype __d1, __d0, __q1, __q0;                                 \
        USItype __r1, __r0, __m;                                        \
        __d1 = __ll_highpart(d);                                        \
        __d0 = __ll_lowpart(d);                                         \
                                                                        \
        __r1 = (n1) % __d1;                                             \
        __q1 = (n1) / __d1;                                             \
        __m = (USItype)__q1 * __d0;                                     \
        __r1 = __r1 * __ll_B | __ll_highpart(n0);                       \
        if (__r1 < __m) {                                               \
            __q1--, __r1 += (d);                                        \
            if (__r1 >= (d))                                            \
                if (__r1 < __m)                                         \
                    __q1--, __r1 += (d);                                \
        }                                                               \
        __r1 -= __m;                                                    \
                                                                        \
        __r0 = __r1 % __d1;                                             \
        __q0 = __r1 / __d1;                                             \
        __m = (USItype)__q0 * __d0;                                     \
        __r0 = __r0 * __ll_B | __ll_lowpart(n0);                        \
        if (__r0 < __m) {                                               \
            __q0--, __r0 += (d);                                        \
            if (__r0 >= (d))                                            \
                if (__r0 < __m)                                         \
                    __q0--, __r0 += (d);                                \
        }                                                               \
        __r0 -= __m;                                                    \
                                                                        \
        (q) = (USItype)__q1 * __ll_B | __q0;                            \
        (r) = __r0;                                                     \
    } while (0)

/* Leading zero bits of x: pick the highest non-zero byte with two compares,
 * and look the rest up. */
#define count_leading_zeros(count, x)                                   \
    do {                                                                \
        USItype __xr = (x);                                             \
        USItype __a;                                                    \
                                                                        \
        __a = __xr < (1 << 2 * __BITS4)                                 \
                  ? (__xr < (1 << __BITS4) ? 0 : __BITS4)               \
                  : (__xr < (1 << 3 * __BITS4) ? 2 * __BITS4 : 3 * __BITS4); \
                                                                        \
        (count) = SI_TYPE_SIZE - (__clz_tab[__xr >> __a] + __a);        \
    } while (0)

/* Number of significant bits in a byte, 0..8. vram 0x8010C070. */
static const UQItype __clz_tab[] = {
    0, 1, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 4, 4, 4, 4,
    5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5,
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
    6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6, 6,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
    8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8, 8,
};

UDItype __udivmoddi4(UDItype n, UDItype d, UDItype *rp)
{
    DIunion ww;
    DIunion nn, dd;
    DIunion rr;
    USItype d0, d1, n0, n1, n2;
    USItype q0, q1;
    USItype b, bm;

    nn.ll = n;
    dd.ll = d;

    d0 = dd.s.low;
    d1 = dd.s.high;
    n0 = nn.s.low;
    n1 = nn.s.high;

    if (d1 == 0) {
        if (d0 > n1) {
            /* One-word divisor larger than the dividend's high word: the
             * quotient fits one word. */
            count_leading_zeros(bm, d0);

            if (bm != 0) {
                d0 = d0 << bm;
                n1 = (n1 << bm) | (n0 >> (SI_TYPE_SIZE - bm));
                n0 = n0 << bm;
            }

            udiv_qrnnd(q0, n0, n1, n0, d0);
            q1 = 0;
        } else {
            /* One-word divisor, two-word quotient. A zero divisor is turned
             * into a real divide by zero: the "break 7" at 0x801D3CF8. */
            if (d0 == 0)
                d0 = 1 / d0;

            count_leading_zeros(bm, d0);

            if (bm == 0) {
                /* Already normalised, so the top quotient digit is 1; a
                 * shift by the full word width must not be attempted. */
                n1 -= d0;
                q1 = 1;
            } else {
                b = SI_TYPE_SIZE - bm;

                d0 = d0 << bm;
                n2 = n1 >> b;
                n1 = (n1 << bm) | (n0 >> b);
                n0 = n0 << bm;

                udiv_qrnnd(q1, n1, n2, n1, d0);
            }

            udiv_qrnnd(q0, n0, n1, n0, d0);
        }

        if (rp != 0) {
            rr.s.low = n0 >> bm;
            rr.s.high = 0;
            *rp = rr.ll;
        }
    } else {
        if (d1 > n1) {
            /* Divisor larger than the dividend: quotient 0, remainder n. */
            q0 = 0;
            q1 = 0;

            if (rp != 0) {
                rr.s.low = n0;
                rr.s.high = n1;
                *rp = rr.ll;
            }
        } else {
            /* Two-word divisor: the quotient is a single word. */
            count_leading_zeros(bm, d1);
            if (bm == 0) {
                /* Top bits of both high words set, so the quotient is 0 or
                 * 1 and a two-word compare decides it. */
                if (n1 > d1 || n0 >= d0) {
                    q0 = 1;
                    sub_ddmmss(n1, n0, n1, n0, d1, d0);
                } else
                    q0 = 0;

                q1 = 0;

                if (rp != 0) {
                    rr.s.low = n0;
                    rr.s.high = n1;
                    *rp = rr.ll;
                }
            } else {
                USItype m1, m0;

                b = SI_TYPE_SIZE - bm;

                d1 = (d1 << bm) | (d0 >> b);
                d0 = d0 << bm;
                n2 = n1 >> b;
                n1 = (n1 << bm) | (n0 >> b);
                n0 = n0 << bm;

                /* Estimate from the high words, then check the estimate
                 * against the divisor's low word and step it down once. */
                udiv_qrnnd(q0, n1, n2, n1, d1);
                umul_ppmm(m1, m0, q0, d0);

                if (m1 > n1 || (m1 == n1 && m0 > n0)) {
                    q0--;
                    sub_ddmmss(m1, m0, m1, m0, d1, d0);
                }

                q1 = 0;

                if (rp != 0) {
                    sub_ddmmss(n1, n0, n1, n0, m1, m0);
                    rr.s.low = (n1 << b) | (n0 >> bm);
                    rr.s.high = n1 >> bm;
                    *rp = rr.ll;
                }
            }
        }
    }

    ww.s.low = q0;
    ww.s.high = q1;
    return ww.ll;
}
