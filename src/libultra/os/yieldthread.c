/* os/yieldthread -- carved, not yet decompiled.
 *
 * osYieldThread, 0x801D1830-0x801D1878. One function: it pushes
 * __osRunningThread (0x801F4400) back onto the run queue at 0x801F43F8 under
 * __osDisableInt and re-dispatches. Called from __osDevMgrMain.
 *
 * Boundaries: FLUSH below at 0x801D1830 (see resetglobalintmask.c), 8-byte pad above at
 * 0x801D1878.
 */
#include "common.h"

#pragma GLOBAL_ASM("asm/nonmatchings/libultra/os/yieldthread/osYieldThread.s")
