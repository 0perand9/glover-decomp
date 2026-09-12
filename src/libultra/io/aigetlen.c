/* io/aigetlen.c -- osAiGetLength, vram 0x801CE2F0-0x801CE300. Four
 * instructions: read AI_LEN_REG and return it.
 *
 * Boundaries: 8-byte pad ending at 0x801CE2F0 below -- the object below is
 * sprite.c, already carved, so that side is closed against known territory.
 * Above, osAiSetFrequency starts flush on the 16-byte boundary at 0x801CE300,
 * so the upper seam is a flush bet. It is corroborated by .rodata: the object
 * above owns the sixteen-byte run at 0x8010C670 (a lone 30.0f, then zero
 * padding), which sits between sprite.c's assert pair at 0x8010C660 and
 * sprawdma.c's at 0x8010C680 -- exactly one rodata-emitting object between
 * those two .text neighbours, and this one emits none.
 */
#include "common.h"
#include <PR/rcp.h>
#include <PR/os_internal.h>

u32 osAiGetLength(void) {
    return IO_READ(AI_LEN_REG);
}
