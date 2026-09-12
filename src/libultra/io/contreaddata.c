/* io/contreaddata -- carved, not yet decompiled.
 *
 * Three functions, no pad between them:
 *
 *   0x801CF530  osContStartReadData
 *   0x801CF5B8  osContGetReadData
 *   0x801CF654  __osPackReadData
 *
 * The first two bracket __osSiRawStartDma (0x801CF710) with __osSiGetAccess
 * and __osSiRelAccess (0x801CF824 / 0x801CF890) and wait on osRecvMesg, which
 * is the SI access protocol; the third is called only from inside this run and
 * is the one that writes the PIF command block. The object's data footprint is
 * 0x802AE900 (__osContPifRam, the 64-byte PIF image) plus the flags at
 * 0x802AE8FC/0x802AE93C/0x802AE940. The reference groups exactly these three.
 *
 * Boundaries: 4-byte pads on both sides, at 0x801CF52C and 0x801CF70C.
 */
#include "common.h"

#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/contreaddata/osContStartReadData.s")
#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/contreaddata/osContGetReadData.s")
#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/contreaddata/__osPackReadData.s")
