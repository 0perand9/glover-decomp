#include "common.h"

/* reverb.c -- the libaudio effects (reverb) filter, vram
 * 0x801CA480-0x801CB054, eight functions.
 *
 * The object names itself: func_801CA480 hands the pair ("EX", "reverb.c")
 * and a line number to the assert handler at func_801CA030, which is the IRIX
 * assert() macro
 *
 *     #define assert(EX) ((EX) ? (void)0 : __assert("EX", __FILE__, __LINE__))
 *
 * quoting its own parameter name rather than stringifying the argument. The
 * $Revision rcsid stamps stop at ROM 0xCF40 and there is no SN object-record
 * seam anywhere in this part of .text, so that string is the only thing that
 * names this file.
 *
 * Its .rodata run is 0x8010C5B0-0x8010C610: the assert pair, func_801CA844's
 * 8-entry jump table, then one constant pool per function. 1.0 appears three
 * times in that run because cc1 pools constants per function rather than per
 * file.
 */

/* libaudio's filter header; see src/save.c for how the fields were
 * recovered. */
typedef struct ALFilter {
    /* 0x00 */ struct ALFilter *source;
    /* 0x04 */ void *(*handler)(void *, s16 *, s32, s32, void *);
    /* 0x08 */ s32 (*setParam)(void *, s32, void *);
} ALFilter;

#pragma GLOBAL_ASM("asm/nonmatchings/reverb/func_801CA480.s")

/* Param handler. The only parameter this filter takes is its upstream
 * filter; everything else is ignored and the return is always 0. */
s32 func_801CA830(ALFilter *f, s32 paramID, void *param) {
    switch (paramID) {
        case 1:
            f->source = param;
            break;
    }
    return 0;
}

#pragma GLOBAL_ASM("asm/nonmatchings/reverb/func_801CA844.s")

#pragma GLOBAL_ASM("asm/nonmatchings/reverb/func_801CAA34.s")

#pragma GLOBAL_ASM("asm/nonmatchings/reverb/func_801CAC4C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/reverb/func_801CADBC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/reverb/func_801CAF2C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/reverb/func_801CAFC8.s")
