/* io/visetspecial.c -- osViSetSpecialFeatures, vram 0x801CEEB0-0x801CF014.
 * One function, which is the whole object.
 *
 * Identified from shape: a long run of independent test-and-set/test-and-clear
 * pairs over __osViNext's control word and state halfword, one pair per feature
 * bit of the argument, including the 0xFFFEFFFF clear that no other object here
 * performs. Nothing else in the VI library has that structure.
 *
 * Boundaries: 4-byte pad ending at 0x801CEEB0 below, 12-byte pad at 0x801CF014
 * above.
 */
#include "common.h"

#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/visetspecial/osViSetSpecialFeatures.s")
