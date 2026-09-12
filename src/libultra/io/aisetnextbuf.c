/* io/aisetnextbuf.c -- osAiSetNextBuffer, vram 0x801CE430-0x801CE4C4. One
 * function, which is the whole object.
 *
 * Identified from behaviour, and specifically from the hardware workaround
 * that is this function's signature in libultra: a static byte flag is tested,
 * and when it is set the caller's buffer pointer is backed up by 0x2000 before
 * use; the flag is then recomputed as "(bufPtr + size) is a multiple of
 * 0x2000". After that the function refuses if __osAiDeviceBusy(), and
 * otherwise writes osVirtualToPhysical(bufPtr) to AI_DRAM_ADDR_REG and the
 * size to AI_LEN_REG.
 *
 * Two details the ROM settles:
 *
 *  * The flag really is a file static, and it lives at 0x801F46F0 -- inside
 *    the LOADED data, not in .bss. That is not a guess about the original
 *    link: cc1-sn0001 emits "static u8 x = 0" as ".data / .byte 0", so the
 *    byte is initialised data, which is exactly where the ROM has it. The
 *    single byte is carved as this object's own .data subsegment.
 *
 *  * The recomputation tests the CALLER'S pointer, not the backed-up one.
 *    "addu $v0, $a0, $s1" at 0x801CE458 adds size to $a0, which still holds
 *    the incoming argument, while the adjusted copy is in $s0. So the
 *    adjustment and the test read two different values and the source has to
 *    keep both.
 *
 * The busy check sits AFTER the workaround, which is worth recording because
 * it is a bug: when the device is busy the function returns -1 without
 * starting a transfer, but it has already updated the flag, so the next call
 * applies the backup to a buffer that was never advanced.
 *
 * Boundaries: 8-byte pad ending at 0x801CE430 below, 12-byte pad at
 * 0x801CE4C4 above.
 */
#include <PR/os_internal.h>
#include <PR/rcp.h>

extern s32 __osAiDeviceBusy(void);
extern u32 osVirtualToPhysical(void *);

s32 osAiSetNextBuffer(void *bufPtr, u32 size) {
    static u8 hwFixup = 0;
    u8 *bptr;

    bptr = bufPtr;
    if (hwFixup) {
        bptr = (u8 *)bufPtr - 0x2000;
    }

    if ((((u32)bufPtr + size) & 0x1FFF) == 0) {
        hwFixup = 1;
    } else {
        hwFixup = 0;
    }

    if (__osAiDeviceBusy()) {
        return -1;
    }

    IO_WRITE(AI_DRAM_ADDR_REG, osVirtualToPhysical(bptr));
    IO_WRITE(AI_LEN_REG, size);
    return 0;
}
