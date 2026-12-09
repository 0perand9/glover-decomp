/* os/initialize.c -- osInitialize, vram 0x801C7110-0x801C7320. One function,
 * 132 words, plus the object's own .data at 0x801F43D0-0x801F43F0:
 * osClockRate (the 8-byte OSTime whose halves the ROM writes as two sws at
 * +0x0/+0x4), osViClock at +0x8, __osShutdown at +0xC and __OSGlobalIntMask
 * at +0x10 (0x003FFF01), in declaration order, then twelve zero bytes up to
 * thread.c's block on the 16-byte line (--pad-data16). The mask is read by
 * the exception handler, setintmask.s and leointerrupt.c and written by the
 * two global-int-mask accessors; none of them has data here, and the word is
 * flush against __osShutdown, so it is this object's (notes/SDK_DATA.md).
 * The lower seam is pad_801C7104; the upper seam at 0x801C7320 is
 * FLUSH (the function happens to end 16-aligned) and is os/getsr.s.
 *
 * Written as the SDK's own source (libreultra's src/os/initialize.c, single
 * arm), adapted to this repo's names: the exception preamble is the symbol
 * the ROM calls __osException (os/exceptasm.s), and the kmc/pt machinery the
 * ultralib clone wraps in #ifdefs is absent here -- the 132 words are fully
 * accounted for without it, and __kmc_pt_mode never appears.
 *
 * ROM-pinned details:
 *   - frame 0x20; pifdata lives at 0x10(sp) (the read loop's la $a1,sp+0x10
 *     and the write loop's reload `lw $a1,0x10($sp)` pin both slots), clock
 *     at 0x14, initialised by `sw $zero,0x14($sp)` -- `u32 clock = 0`;
 *   - the __osFinalrom store sits in the delay slot of
 *     jal __osGetSR, storing addiu $v0,1 staged before the lui;
 *   - FPCSR is loaded lui(0x100)>>16 / ori -- FPCSR_FS|FPCSR_EV exactly;
 *   - each vector copy is three lw+sw pairs plus a fourth single pair, and
 *     the base arrives as bare lui %hi for UT_VEC but lui+ori for the other
 *     three -- four separate 16-byte struct assignments;
 *   - writeback/invalidate both use addiu $a1,0x190 in the call slot:
 *     E_VEC - UT_VEC + sizeof(vector) = 0x180 + 16;
 *   - osMapTLBRdb's call slot is a plain nop, then osPiRawReadIo(4,&clock)
 *     with `addiu $a1,$sp,0x14` in its slot;
 *   - `clock &= ~0xf` writes back through the stack slot in the beqz's own
 *     delay slot, and the if(clock != 0) store writes BOTH osClockRate halves
 *     (hi via `addu $v0,$zero,$zero`);
 *   - the *3/4 is 64-bit: two-word reload, sll 1 / srl 31 / or for the hi
 *     arm, sll/addu/sltu/addu carry chain for the lo arm, then
 *     jal __udivdi3 with addiu $a3,4 in the slot and addiu $a2,0 before;
 *     the result's hi half is stored normally and the lo half lands in the
 *     osResetType test's own delay slot;
 *   - bzero(osAppNMIBuffer, 0x40) is skipped by `bnez` on the lw of
 *     D_8000030C;
 *   - the tv chain is the folded three-way: bnel against 0 takes the PAL
 *     constant pair (lui 0x02F5 / ori 0xB2D2, j + slot ori), the link-form
 *     first branch's slot stages addiu $v0,2 for the second test -- a plain
 *     bne $v1,$v0 whose fall-through stores 0x02E6025C and whose target only
 *     oris the low half of 0x02E6D354 in; the store is
 *     `lui %hi(osViClock); sw $v0,%lo(osViClock)`.
 */
#include <PR/os_internal.h>
#include <PR/rcp.h>
#include "osint.h"

typedef struct {
    /* 0x0 */ unsigned int inst1;
    /* 0x4 */ unsigned int inst2;
    /* 0x8 */ unsigned int inst3;
    /* 0xC */ unsigned int inst4;
} __osExceptionVector;

/* The boot globals, all bound by ABS() in os/parameters.s. */
extern u32   osTvType, osResetType;
extern u8    osAppNMIBuffer[];
extern __osExceptionVector __osException;

OSTime osClockRate = OS_CLOCK_RATE;
s32    osViClock = VI_NTSC_CLOCK;
u32    __osShutdown = 0;
u32    __OSGlobalIntMask = OS_IM_ALL;
/* The object's one uninitialised global and its whole .bss, at 0x802AD3A0: a
 * flag osInitialize sets to TRUE and nothing in the ROM reads. The name is the
 * references' (whose non-final-ROM arm has __kmc_pt_mode here instead; the
 * TRUE store is __osFinalrom's). */
u32    __osFinalrom;

extern void bzero(void *b, s32 len);

void osInitialize(void) {
    u32 pifdata;
    u32 clock = 0;

    __osFinalrom = TRUE;
    __osSetSR(__osGetSR() | SR_CU1);        /* enable fpu */
    __osSetFpcCsr(FPCSR_FS | FPCSR_EV);     /* flush denorm to zero, enable invalid op */

    while (__osSiRawReadIo(PIF_RAM_END - 3, &pifdata)) {   /* last byte of joychannel ram */
        ;
    }
    while (__osSiRawWriteIo(PIF_RAM_END - 3, pifdata | 8)) {
        ;
    }

    *(__osExceptionVector *)UT_VEC = __osException;
    *(__osExceptionVector *)XUT_VEC = __osException;
    *(__osExceptionVector *)ECC_VEC = __osException;
    *(__osExceptionVector *)E_VEC = __osException;
    osWritebackDCache((void *)UT_VEC, E_VEC - UT_VEC + sizeof(__osExceptionVector));
    osInvalICache((void *)UT_VEC, E_VEC - UT_VEC + sizeof(__osExceptionVector));
    osMapTLBRdb();
    osPiRawReadIo(4, &clock);   /* read clock rate from the ROM header */
    clock &= ~0xf;
    if (clock != 0) {
        osClockRate = clock;
    }
    osClockRate = osClockRate * 3 / 4;

    if (osResetType == 0) {     /* cold reset */
        bzero(osAppNMIBuffer, OS_APP_NMI_BUFSIZE);
    }

    if (osTvType == OS_TV_PAL) {
        osViClock = VI_PAL_CLOCK;
    } else if (osTvType == OS_TV_MPAL) {
        osViClock = VI_MPAL_CLOCK;
    } else {
        osViClock = VI_NTSC_CLOCK;
    }
}
