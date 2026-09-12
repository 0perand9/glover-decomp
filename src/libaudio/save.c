#include "common.h"

/* save.c -- the libaudio synthesis pipeline's output-save filter, vram
 * 0x801CB060-0x801CB188.
 *
 * The object names itself: func_801CB060 hands the pair ("EX", "save.c") and
 * line 34 to the assert handler at func_801CA030, which is the IRIX assert()
 * macro
 *
 *     #define assert(EX) ((EX) ? (void)0 : __assert("EX", __FILE__, __LINE__))
 *
 * quoting its own parameter name rather than stringifying the argument. The
 * $Revision rcsid stamps stop at ROM 0xCF40, so that string is the only thing
 * that names this file.
 *
 * The two functions are one object: 0x801C86A4 loads both their addresses
 * into $a1/$a2 for a single call, registering them together as one filter's
 * pull and param handlers, and they are the only users of this record's
 * +0x00 and +0x14 fields.
 */

/* libaudio's filter header, recovered from func_801CB060: +0x00 is the
 * upstream filter and +0x04 its pull handler, which func_801CB060 calls with
 * five arguments. +0x08 is the param handler, reached the same way from
 * func_801C984C in env.c. */
typedef struct ALFilter {
    /* 0x00 */ struct ALFilter *source;
    /* 0x04 */ void *(*handler)(void *, s16 *, s32, s32, void *);
    /* 0x08 */ s32 (*setParam)(void *, s32, void *);
} ALFilter;

/* This filter's record. Partial: func_801CB060 also reads +0x14 as the
 * address it hands to the audio microcode's save-buffer command. */
typedef struct ALSave {
    /* 0x00 */ ALFilter filter;
    /* 0x0C */ u8       unk0C[0x14 - 0x0C];
    /* 0x14 */ void    *dramout;
} ALSave;

#pragma GLOBAL_ASM("asm/nonmatchings/libaudio/save/func_801CB060.s")

/* Param handler. Only two of the filter parameters mean anything here: one
 * sets the upstream filter, the other the DRAM address the saved samples go
 * to. Everything else is ignored, and the return is always 0. */
s32 func_801CB160(ALSave *s, s32 paramID, void *param) {
    switch (paramID) {
        case 1:
            s->filter.source = param;
            break;
        case 6:
            s->dramout = param;
            break;
    }
    return 0;
}
