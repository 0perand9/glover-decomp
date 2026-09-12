/* io/aisetfreq.c -- osAiSetFrequency, vram 0x801CE300-0x801CE428. One
 * function, which is the whole object.
 *
 * Identified from the three registers it writes -- AI_CONTROL_REG,
 * AI_DACRATE_REG and AI_BITRATE_REG -- and from the arithmetic between them:
 * the requested rate is divided into a clock, the quotient rounded with a 0.5
 * and clamped, and the bit rate derived from it and capped at the 16 the
 * hardware allows.
 *
 * This object owns the .rodata run at 0x8010C670: a lone 30.0f, then zero
 * padding to 0x8010C680. The run sits between sprite.c's assert pair at
 * 0x8010C660 and sprawdma.c's at 0x8010C680, and in .text this object is the
 * only rodata-emitting one between those two -- which is what assigns the run
 * and, with it, corroborates both of this object's seams.
 *
 * Boundaries: below, osAiGetLength ends flush on the 16-byte boundary at
 * 0x801CE300 (a flush bet, argued from the rodata above); the 8-byte pad at
 * 0x801CE428 proves the upper seam.
 */
#include "common.h"

#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/aisetfreq/osAiSetFrequency.s")
