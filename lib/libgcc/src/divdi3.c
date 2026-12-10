/* libgcc's __divdi3, vram 0x801D3AA0-0x801D3B38 (ROM 0xD4AA0-0xD4B38). One
 * function, 38/38.
 *
 * Not the SDK's libc. See lib/libgcc/src/udivdi3.c for the whole argument: these
 * are the compiler's own 64-bit integer helpers, built one function per object
 * the way libgcc always is, which is why the ROM separates every one of them
 * and the SDK's single ll.c would not have.
 *
 * Named by cc1 itself: compiling "a / b" on two long longs with this compiler
 * emits a call to __divdi3, and lldiv in libc/ldiv.c -- carved and matched at
 * 0x801D2EE4 -- is exactly such a call site, landing here.
 *
 * Boundaries are proved on both sides: eight nops at 0x801D3A98 below, and
 * above, the eight bytes at 0x801D3B38 are an SN object record ("tor@DU?$").
 *
 * The one codegen question this object settles: HOW the two-word negation is
 * spelled. An earlier note here recorded the function as blocked on register
 * allocation, because "uu.ll = -uu.ll" gives the same instructions in the same
 * order but negates in place and comes out five short. That is not a register
 * allocator difference -- it is a different *insn*. mips.md carries a real
 * negdi2 pattern (mips.md:1689 in 2.7.2.3), whose template is one fixed
 * four-instruction block writing its high word twice into the SAME register:
 *
 *     subu %L0,$0,%L1 ; sltu %2,$0,%L0 ; subu %M0,$0,%M1 ; subu %M0,%M0,%2
 *
 * The ROM is not that. It has
 *
 *     negu $t1,$a1 ; negu $v1,$a0 ; sltu $v0,$zero,$t1 ; subu $t0,$v1,$v0
 *
 * -- four INDEPENDENT rtl insns, which is why sched1 was free to hoist the
 * second negu above the sltu, why the high word passes through $v1 into a
 * different register $t0, and why the result pair is then copied into $a0/$a1
 * with two addus instead of having been built there. Four separate insns plus
 * a copy out of a second variable is what an inlined helper that returns its
 * value through its own union produces, and nothing else here does.
 *
 * So the negation is a C-level two-word subtract, not the md pattern, and the
 * copy pair says it comes back from a callee. Both are explained at once by
 * libgcc2.c making __negdi2 "static inline" precisely when it is building
 * __divdi3 or __moddi3 (it is an out-of-line entry point otherwise): the
 * source calls a function, gcc 2.7 inlines it at -O2, and the return value is
 * assigned across from the callee's union into the caller's.
 *
 * Second fact, from the sign accumulator. The two arms are NOT the same
 * instruction: the first is "addiu $s2,$zero,-1" and the second
 * "nor $s2,$zero,$s2". That asymmetry is the signature of "c = ~c" written
 * twice over a "word_type c = 0" -- in the first arm c is still known to be 0
 * so ~c folds to the constant -1, and in the second it cannot fold. A "c = !c"
 * or a flag flipped with xor would have given two identical arms, and a single
 * combined sign test would have given one.
 */
typedef int SItype;
typedef unsigned int USItype;
typedef long long DItype;
typedef unsigned long long UDItype;
typedef int word_type;

/* Two halves of a DImode value in memory order. The whole point of the union
 * is that this code is the 64-bit arithmetic, so it cannot use any: every
 * operation here has to be done a word at a time. */
struct DIstruct {
    SItype high, low;
};

typedef union {
    struct DIstruct s;
    DItype ll;
} DIunion;

extern UDItype __udivmoddi4(UDItype n, UDItype d, UDItype *rp);

/* Negate a 64-bit value one word at a time: complement the low word, and
 * complement the high word less the borrow the low word generated, which is
 * exactly "the negated low word is non-zero". */
static inline DItype __negdi2(DItype u)
{
    DIunion w;
    DIunion uu;

    uu.ll = u;

    w.s.low = -uu.s.low;
    w.s.high = -uu.s.high - ((USItype)w.s.low > 0);

    return w.ll;
}

/* Signed 64-bit divide: take both operands positive, remembering in c whether
 * an odd number of them was negative, divide unsigned, and put the sign back.
 * The sign test is on the high word alone rather than on the 64-bit value,
 * because a 64-bit compare is the thing this function exists to provide. */
DItype __divdi3(DItype u, DItype v)
{
    word_type c = 0;
    DIunion uu, vv;
    DItype w;

    uu.ll = u;
    vv.ll = v;

    if (uu.s.high < 0)
        c = ~c, uu.ll = __negdi2(uu.ll);
    if (vv.s.high < 0)
        c = ~c, vv.ll = __negdi2(vv.ll);

    w = __udivmoddi4(uu.ll, vv.ll, (UDItype *)0);
    if (c)
        w = __negdi2(w);

    return w;
}
