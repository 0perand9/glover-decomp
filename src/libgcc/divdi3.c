/* libgcc's __divdi3, vram 0x801D3AA0-0x801D3B38 (ROM 0xD4AA0-0xD4B38). One
 * function, still a GLOBAL_ASM pragma.
 *
 * Not the SDK's libc. See src/libgcc/udivdi3.c for the whole argument: these
 * are the compiler's own 64-bit integer helpers, built one function per object
 * the way libgcc always is, which is why the ROM separates every one of them
 * and the SDK's single ll.c would not have.
 *
 * Named by cc1 itself: compiling "a / b" on two long longs with this compiler
 * emits a call to __divdi3, and lldiv in libc/ldiv.c -- carved and matched at
 * 0x801D2EE4 -- is exactly such a call site, landing here.
 *
 * The body agrees. It clears a sign accumulator, tests each operand's HIGH
 * word for negative (a bgez on $a0 and on $a2, which is the union-of-two-words
 * test libgcc uses rather than a 64-bit compare), complements the accumulator
 * and negates that operand with the two-word negu/negu/sltu/subu sequence,
 * calls __udivmoddi4 at 0x801D3B60 with a null remainder pointer, and negates
 * the quotient back the same way if the accumulator ended non-zero.
 *
 * Boundaries are proved on both sides: eight nops at 0x801D3A98 below, and
 * above, the eight bytes at 0x801D3B38 are an SN object record ("tor@DU?$").
 *
 * Left as asm because the remaining gap is register allocation, not structure:
 * the ROM materialises each negation into fresh temporaries ($t0/$t1, $t2/$t3,
 * $s0/$s1) and then copies them into the operand registers, which is what an
 * inlined two-word negate written through a separate union variable produces.
 * A straight "uu.ll = -uu.ll" gives the same 33 instructions in the same order
 * but negates in place and comes out five short.
 */
#pragma GLOBAL_ASM("asm/nonmatchings/libgcc/divdi3/__divdi3.s")
