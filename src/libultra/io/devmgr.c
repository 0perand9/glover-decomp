/* io/devmgr -- carved, not yet decompiled.
 *
 * __osDevMgrMain, 0x801D13E0-0x801D1798. One function plus its own dead tail.
 * The function ends at 0x801D1774 with "j 0x801D1410", an infinite loop, so the
 * 36-byte register-restore epilogue behind it is never entered; spimdisasm sees
 * no reference to it, labels nothing, and drops the bytes unless a symbol is
 * declared there, which is why func_801D1774 is pragma'd in below. Same shape
 * as func_801CEDB0, viMgrMain's epilogue one object down, and the reason the
 * region map counted "(+1)" here.
 *
 * It is the PI manager's thread entry, and three separate things say so:
 *
 *  * pimgr.c stores this address into the device-manager record as the thread
 *    function;
 *  * the seven-entry jump table at 0x8010C6EC dispatches inside it, at
 *    0x801D1644..0x801D1734;
 *  * its call set is exactly what a device-manager loop needs and what nothing
 *    else here calls: osRecvMesg, osSendMesg, __osSetGlobalIntMask
 *    (0x801D17A0), __osResetGlobalIntMask (0x801D17F0), osYieldThread
 *    (0x801D1830), __osEPiRawReadIo (0x801D1880) and __osEPiRawWriteIo
 *    (0x801D1A10).
 *
 * That last line is also what confirms the four objects above it, none of
 * which has any other caller in the ROM.
 *
 * Boundaries: 4-byte pad below at 0x801D13DC, 8-byte pad above at 0x801D1798.
 */
#include "common.h"

#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/devmgr/__osDevMgrMain.s")
#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/devmgr/func_801D1774.s")
