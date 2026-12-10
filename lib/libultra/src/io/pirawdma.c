/* io/pirawdma.c -- __osPiRawStartDma, vram 0x801D0610-0x801D06E0. One
 * function, 52 instructions, which is the whole object.
 *
 * Every address it touches is an immediate in the instruction stream and none
 * of them is a symbol of ours: the PI busy spin reads 0xA4600010,
 * osVirtualToPhysical's result goes to 0xA4600000, the cartridge address to
 * 0xA4600004, and the transfer length to 0xA460000C or 0xA4600008 depending on
 * the direction. No domain registers -- that is what separates it from
 * __osEPiRawStartDma next door, which programs four of them off an OSPiHandle.
 *
 * Three things the ROM decides that are easy to get wrong:
 *
 *  * The direction test is a SWITCH, not an if/else. Two compares against 0
 *    and 1 with a fall-through "j" carrying "addiu $v0, $zero, -0x1" is what
 *    cc1 emits for a two-case switch with a default; the shared
 *    "addiu $v0, $s2, -0x1 / sw $v0, 0x0($v1)" tail at 0x801D06BC is the jump
 *    optimiser cross-jumping the two arms' identical stores and keeping only
 *    the register that differs, which is the address.
 *  * OS_READ (0) stores to PI_WR_LEN and OS_WRITE (1) to PI_RD_LEN, read off
 *    the "ori $v1, $v1, 0xC" in the beqz arm and the "ori $v1, $v1, 0x8" in
 *    the beq arm. The names look inverted because they are the RCP's, not the
 *    caller's: a read into DRAM is a write by the PI.
 *  * The physical translation is a MASK against 0x1FFFFFFF built with
 *    lui/ori into $a1, not a subtraction of a segment base.
 *
 * The object asserts nothing, and it emits no .rodata: unlike its SI siblings
 * it does not check that devAddr is word-aligned. That is the ROM's word
 * against the assert-enabled build, so it is recorded rather than added.
 *
 * Boundaries: FLUSH on both sides, 0x801D0610 and 0x801D06E0. Both are argued
 * from pimgr.c, which stores the two addresses as two different fields of the
 * device-manager record.
 */
#include <PR/os_internal.h>
#include <PR/rcp.h>
#include "piint.h"

s32 __osPiRawStartDma(s32 dir, u32 devAddr, void *dramAddr, u32 size) {
    u32 stat;

    WAIT_ON_IOBUSY(stat);

    IO_WRITE(PI_DRAM_ADDR_REG, osVirtualToPhysical(dramAddr));
    IO_WRITE(PI_CART_ADDR_REG, K0_TO_PHYS(osRomBase | devAddr));

    switch (dir) {
        case OS_READ:
            IO_WRITE(PI_WR_LEN_REG, size - 1);
            break;
        case OS_WRITE:
            IO_WRITE(PI_RD_LEN_REG, size - 1);
            break;
        default:
            return -1;
    }
    return 0;
}
