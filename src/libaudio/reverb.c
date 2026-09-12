#include "common.h"

/* reverb.c -- the libaudio effects (reverb) filter, vram
 * 0x801CA480-0x801CB054, eight functions.
 *
 * The object names itself: func_801CA480 hands the pair ("EX", "reverb.c")
 * and a line number to the assert handler at __assert, which is the IRIX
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

/* The audio ABI's command packet, and the three packet builders this file
 * uses. Their originals live in the SDK's abi.h; the packing reproduced here
 * is read off the emitted shifts and masks.
 *
 * The one structural detail that matters is that each builder binds its `pkt`
 * argument to a local before dereferencing it. That is what lets a caller
 * pass `ptr++`, and it is load-bearing for codegen -- see func_801CAF2C. */
typedef struct Acmd {
    /* 0x00 */ u32 w0;
    /* 0x04 */ u32 w1;
} Acmd;

#define A_SETBUFF   0x08
#define A_LOADADPCM 0x0B
#define A_POLEF     0x0E

#define _SHIFTL(v, s, w) ((u32)(((u32)(v) & ((1 << (w)) - 1)) << (s)))

#define aSetBuffer(pkt, f, i, o, c)                                          \
{                                                                            \
    Acmd *_a = (Acmd *)pkt;                                                  \
    _a->w0 = _SHIFTL(A_SETBUFF, 24, 8) | _SHIFTL(f, 16, 8) |                 \
             _SHIFTL(i, 0, 16);                                              \
    _a->w1 = _SHIFTL(o, 16, 16) | _SHIFTL(c, 0, 16);                         \
}

#define aLoadADPCM(pkt, c, d)                                                \
{                                                                            \
    Acmd *_a = (Acmd *)pkt;                                                  \
    _a->w0 = _SHIFTL(A_LOADADPCM, 24, 8) | _SHIFTL(c, 0, 16);                \
    _a->w1 = (u32)d;                                                         \
}

#define aPoleFilter(pkt, fl, g, s)                                           \
{                                                                            \
    Acmd *_a = (Acmd *)pkt;                                                   \
    _a->w0 = _SHIFTL(A_POLEF, 24, 8) | _SHIFTL(fl, 16, 8) |                  \
             _SHIFTL(g, 0, 16);                                              \
    _a->w1 = (u32)s;                                                         \
}

/* libaudio's one-pole low-pass state, as reached by func_801CAF2C. Every
 * offset is read off the disassembly, and two of the accesses are narrowed
 * loads of 32-bit fields rather than narrow fields: `lhu 0x2(lp)` is
 * `lp->fc & 0xFFFF` and `lbu 0x2F(lp)` is `lp->first & 0xFF` -- the latter
 * confirmed by the `sw $zero, 0x2C(lp)` that clears all four bytes of the
 * same field. */
typedef struct ALLowPass {
    /* 0x00 */ s32   fc;         /* cutoff, packed into aPoleFilter's w0 */
    /* 0x04 */ u8    unk04[4];   /* not referenced in this file */
    /* 0x08 */ s16   fcvec[16];  /* the filter's ADPCM coefficient book */
    /* 0x28 */ void *fstate;
    /* 0x2C */ s32   first;
} ALLowPass;

/* osVirtualToPhysical, at vram 0x801C7D90 -- libultra, its own object. */
extern u32 osVirtualToPhysical(void *);

#pragma GLOBAL_ASM("asm/nonmatchings/libaudio/reverb/func_801CA480.s")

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

#pragma GLOBAL_ASM("asm/nonmatchings/libaudio/reverb/func_801CA844.s")

#pragma GLOBAL_ASM("asm/nonmatchings/libaudio/reverb/func_801CAA34.s")

#pragma GLOBAL_ASM("asm/nonmatchings/libaudio/reverb/func_801CAC4C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/libaudio/reverb/func_801CADBC.s")

/* Emit the three-packet sequence that runs the reverb's one-pole low-pass
 * filter in place over `count` samples at DMEM address `dmem`, and return the
 * packet pointer past them. `first` is the ucode's "reload the filter state"
 * flag, set by whoever last changed the coefficients and cleared here once
 * the ucode has been told to honour it. */
Acmd *func_801CAF2C(ALLowPass *lp, s32 dmem, s32 count, Acmd *p) {
    Acmd *ptr = p;

    aSetBuffer(ptr++, 0, dmem, dmem, count << 1);
    aLoadADPCM(ptr++, 32, osVirtualToPhysical(lp->fcvec));
    aPoleFilter(ptr++, lp->first, lp->fc, osVirtualToPhysical(lp->fstate));
    lp->first = 0;

    return ptr;
}

#pragma GLOBAL_ASM("asm/nonmatchings/libaudio/reverb/func_801CAFC8.s")
