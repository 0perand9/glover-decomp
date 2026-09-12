/* io/piacs -- carved, not yet decompiled.
 *
 * Three functions, no pad between them:
 *
 *   0x801D1B60  __osPiCreateAccessQueue
 *   0x801D1BB4  __osPiGetAccess
 *   0x801D1C20  __osPiRelAccess
 *
 * The PI side of siacs.c, and the same three calls (osCreateMesgQueue,
 * osRecvMesg, osSendMesg) over its own queue at 0x802B0CE0, buffer at
 * 0x802B0CF0 and initialised flag at 0x801F55F0. Its only outside caller is
 * osCreatePiManager.
 *
 * Boundaries: 12-byte pad below at 0x801D1B54, 8-byte pad above at 0x801D1C48.
 */
#include "common.h"

#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/piacs/__osPiCreateAccessQueue.s")
#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/piacs/__osPiGetAccess.s")
#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/piacs/__osPiRelAccess.s")
