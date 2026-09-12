/* io/vimgr.c -- the VI manager, vram 0x801CEAA0-0x801CEDD0. Two functions and
 * no pad between them, so one object:
 *
 *   0x801CEAA0  osCreateViManager  102 instructions
 *   0x801CEC38  viMgrMain           94 instructions
 *
 * osCreateViManager is identified by its call sequence, which is the VI
 * manager's setup and nothing else: osGetThreadPri, osSetThreadPri,
 * osCreateMesgQueue three times, osSetEventMesg, osCreateThread, osStartThread,
 * __osViInit -- and it takes viMgrMain's address as the thread entry, which is
 * what ties the two functions into one object independently of the padding.
 *
 * viMgrMain is the thread body: it blocks on osRecvMesg, and on each retrace
 * calls __osViGetCurrentContext and __osViSwapContext and forwards the event
 * to the client queue.
 *
 * spimdisasm calls 0x801CEDB0 a third function. It is not one: those eight
 * instructions are viMgrMain's epilogue, reached by an early return, which is
 * why they restore $s0-$s4 and $ra from a frame no prologue there sets up.
 * They are pragma'd separately only because the splitter emits them that way.
 *
 * Boundaries: 8-byte pad ending at 0x801CEAA0 below; the upper seam is FLUSH --
 * viMgrMain's epilogue ends exactly on the 16-byte boundary at 0x801CEDD0 with
 * no pad, and the object above is osGetThreadPri, which belongs to os/ rather
 * than to the VI manager.
 */
#include "common.h"

#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/vimgr/osCreateViManager.s")
#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/vimgr/viMgrMain.s")
#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/vimgr/func_801CEDB0.s")
