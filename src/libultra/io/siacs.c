/* io/siacs -- carved, not yet decompiled.
 *
 * Three functions, no pad between them:
 *
 *   0x801CF7D0  __osSiCreateAccessQueue
 *   0x801CF824  __osSiGetAccess
 *   0x801CF890  __osSiRelAccess
 *
 * Between them they call only osCreateMesgQueue, osRecvMesg and osSendMesg,
 * and they share one queue (0x802AE890), its one-message buffer (0x802AE8A0)
 * and an initialised flag at 0x801F54B0 -- the create-once mutex the whole SI
 * side takes. Instruction for instruction the same object as piacs.c at
 * 0x801D1B60, which is the same three functions over the PI queue.
 *
 * Boundaries: 8-byte pads on both sides, at 0x801CF7C8 and 0x801CF8B8.
 */
#include "common.h"

#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/siacs/__osSiCreateAccessQueue.s")
#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/siacs/__osSiGetAccess.s")
#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/siacs/__osSiRelAccess.s")
