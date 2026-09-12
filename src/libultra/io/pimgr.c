/* io/pimgr -- carved, not yet decompiled.
 *
 * osCreatePiManager, 0x801D0480-0x801D0610. One function, which is the whole
 * object, and the ROM settles both halves of its identity:
 *
 *  * it is osCreateViManager's twin -- osGetThreadPri, osSetThreadPri,
 *    osCreateMesgQueue, osSetEventMesg, osCreateThread, osStartThread, all
 *    under __osDisableInt -- and it is the only caller of
 *    __osPiCreateAccessQueue (0x801D1B60);
 *  * it fills the device-manager record at 0x801F55C0 with 0x801D0610
 *    (__osPiRawStartDma), 0x801D06E0 (__osEPiRawStartDma) and 0x801D13E0 as
 *    its dma, edma and thread entries.
 *
 * That third address is worth recording as a ROM fact: the thread entry this
 * object installs lives in ANOTHER object (devmgr.c, 0x801D13E0), where the
 * reference decompilation keeps a static ramromMain inside pimgr.c itself.
 * The ROM's pimgr.c has exactly one function. Observation, not a version
 * claim.
 *
 * Boundaries: 12-byte pad below at 0x801D0474. FLUSH above: __osPiRawStartDma starts on
 * the 16-byte boundary at 0x801D0610 with no pad. The bet is safe in the sense
 * that matters -- this object takes that address, so the two are certainly
 * different objects unless the SDK took the address of a static in the same
 * file, which it does not do anywhere else here.
 */
#include "common.h"

#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/pimgr/osCreatePiManager.s")
