/* filter.c -- libaudio's common filter-header constructor.
 * vram 0x801CA040-0x801CA05C, one function, C here.
 *
 * Both seams are pad-proved: the 8 zero bytes at 0x801CA038 below (the object
 * under them is __assert, two instructions) and the 4 zero bytes at 0x801CA05C
 * above, in a region where functions are only 4-aligned.
 *
 * The object emits no .rodata, .data or .bss, so it cannot name itself. The
 * file name is the reference decompilations' (decompals/ultralib,
 * ninjagirl/libreultra), whose audio/filter.c holds exactly this one function;
 * the function name is fixed by what it does -- every *New constructor in
 * drvrnew.c at 0x801C7EB0 calls it to install a (handler, setParam) pair and a
 * filter type into the ALFilter header, which is alFilterNew's whole job.
 *
 * The seven instructions are the six assignments below in source order, with
 * the last folded into the return's delay slot. They are also what pins
 * ALFilter's layout: the two zeroed halfwords at +0x0C and +0x0E are `inp` and
 * `outp`, and `type` is the full word at +0x10.
 */
#include "synthInternals.h"

void alFilterNew(ALFilter *f, ALCmdHandler h, ALSetParam s, s32 type)
{
    f->source   = 0;
    f->handler  = h;
    f->setParam = s;
    f->inp      = 0;
    f->outp     = 0;
    f->type     = type;
}
