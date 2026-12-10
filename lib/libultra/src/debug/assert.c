/* assert.c -- __assert, vram 0x801CA030-0x801CA038.
 *
 * The whole object is two words: "jr $ra" and the nop in its delay slot. It
 * takes no action on any of its three arguments and returns nothing. So the
 * asserts scattered through the SDK libraries in this ROM are real -- eleven
 * objects call this address with ("EX", __FILE__, __LINE__), which is how five
 * of them were identified -- but firing one costs two instructions and a call
 * and has no effect. Glover was linked against a build in which the handler's
 * body had been compiled away.
 *
 * The declaration is the IRIX one already carried in include/assert.h, which
 * the asserting objects' call sites fix: three arguments, the first two
 * pointers to string literals in .rodata and the third an "addiu $a2, $zero,
 * N" line number.
 *
 * Boundaries, both PAD-proved. Below, two zero words at 0x801CA028 and
 * 0x801CA02C pad the object at 0x801C9D00 up to the 16-byte line; the word
 * above them, 0x801CA024, is that object's own jr $ra delay slot, so the pad
 * is a real 8 bytes rather than a lone word that is really a delay slot. Above,
 * two more zero words at 0x801CA038 pad this object up to 0x801CA040, where
 * filter.c begins. In this region functions are only 4-aligned, so a run of
 * zeroes ending on a 16-byte line is a section boundary.
 *
 * Which library archive the object came from is NOT settled by the ROM. It
 * sits between two libaudio objects, which is where the linker would have put
 * it if it was pulled in while the audio members were being placed, and the
 * reference decompilations keep __assert in a debug/ directory of their own
 * rather than under audio/. The file is placed here on that basis; nothing in
 * the build depends on the choice.
 */
#include "common.h"
#include "assert.h"

void __assert(const char *failedexpr, const char *file, s32 line)
{
}
