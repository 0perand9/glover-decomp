/* libgcc's __udivdi3, vram 0x801D3B40-0x801D3B60 (ROM 0xD4B40-0xD4B60).
 *
 * This is NOT the SDK's libc. notes/SDK_REGION_MAP.md put 0x801D3AA0,
 * 0x801D3B40, 0x801D3B60 and 0x801D41A0 in "libc/ll.c" and recorded, as an
 * open puzzle, that the ROM splits them into four objects where the reference
 * keeps one file. The puzzle resolves the other way round: they are not ll.c
 * at all. They are the compiler's own 64-bit integer runtime, and libgcc is
 * built one function per object -- which is exactly why there is a pad or an
 * SN object record between every one of them.
 *
 * The names are the compiler's, read out of cc1 itself: compiling "a / b" on
 * two unsigned long longs with this cc1 emits a call to __udivdi3, "a % b"
 * emits __umoddi3, and the signed forms emit __divdi3 and __moddi3. lldiv at
 * 0x801D2EE4 (libc/ldiv.c, carved and matched) is one such call site and it
 * lands on 0x801D3AA0, which is therefore __divdi3.
 *
 * The three-argument worker at 0x801D3B60 is libgcc's __udivmoddi4: it reads a
 * fifth argument off the stack at sp+0x18 and, when that pointer is non-null,
 * stores the remainder through it. 0x801D3B40 passes a null there and returns
 * the quotient (this file); 0x801D41A0 passes the address of a local, ignores
 * the return value and hands back what was stored, which is __umoddi3.
 *
 * Boundaries. Below: the eight bytes at 0x801D3B38 are an SN object record
 * ("tor@DU?$" -- stale linker-buffer text, the same oracle that marks seams
 * lower down in this ROM), so that seam is proved, not a flush bet. Note this
 * is the twelfth SN record and it sits exactly at the address SDK_REGION_MAP
 * gave as the upper limit of the region it had searched. Above: 0x801D3B60 is
 * FLUSH -- __udivdi3's last instruction ends on the 16-byte boundary and there
 * is no padding. The seam is carried by the record below plus the fact that
 * the function at 0x801D3B60 is the shared worker this one calls.
 *
 * Codegen fact proved here, and it is not the one the rest of the region uses:
 * this object's assembler did NOT fill delay slots. The epilogue is
 * "lw $ra / addiu $sp / jr $ra / nop" -- four instructions with the stack
 * adjustment left in front of the jump and a nop in the slot. Assembling at
 * -O2, which is right for every SDK library object carved so far, moves the
 * addiu into the slot and makes the function seven instructions instead of
 * eight. At -O1 it is 8/8. That is consistent with a prebuilt libgcc.a that
 * went through a different assembler run from the SDK's libraries.
 */
typedef unsigned long long UDItype;

extern UDItype __udivmoddi4(UDItype n, UDItype d, UDItype *rp);

UDItype __udivdi3(UDItype n, UDItype d) {
    return __udivmoddi4(n, d, (UDItype *)0);
}
