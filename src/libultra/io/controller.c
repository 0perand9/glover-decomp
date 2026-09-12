/* io/controller -- carved, not yet decompiled.
 *
 * Three functions, no pad between them:
 *
 *   0x801CF8C0  osContInit
 *   0x801CFA5C  __osContGetInitData
 *   0x801CFB10  __osPackRequestData
 *
 * osContInit is named by its timing: it is the only function in this directory
 * that calls osGetTime and osSetTimer before its first __osSiRawStartDma,
 * which is the SDK's "wait for the PIF to come up" delay, and it is also the
 * only caller of __osSiCreateAccessQueue (0x801CF7D0). The other two are
 * called from it and from nowhere else. Data: the same PIF image at 0x802AE900
 * the read-data object uses, plus this object's own initialised flag at
 * 0x801F54C0.
 *
 * Boundaries: 8-byte pad below at 0x801CF8B8, 4-byte pad above at 0x801CFBCC.
 */
#include "common.h"

#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/controller/osContInit.s")
#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/controller/__osContGetInitData.s")
#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/controller/__osPackRequestData.s")
