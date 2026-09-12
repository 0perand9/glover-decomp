#ifndef _VIINT_H_
#define _VIINT_H_

#include "common.h"
#include <PR/rcp.h>

/* The VI manager's private header, recovered from the accessors in this
 * directory rather than assumed. Every field offset below is one a function in
 * vigetcurrframebuf.c, visetevent.c, visetmode.c, visetyscale.c, viswapbuf.c
 * or viblack.c actually loads or stores:
 *
 *   +0x00 u16   state          lhu/sh, or-ed and and-ed with the bits below
 *   +0x02 u16   retraceCount   sh, third argument of osViSetEvent
 *   +0x04 void *framep         lw in both framebuffer getters, sw in
 *                              osViSwapBuffer
 *   +0x08 OSViMode *modep      sw in osViSetMode
 *   +0x0C u32   control        sw in osViSetMode, from mode + 0x04
 *   +0x10 OSMesgQueue *msgq    sw, first argument of osViSetEvent
 *   +0x14 OSMesg  msg          sw, second argument of osViSetEvent
 *   +0x24 f32    y.factor      swc1 in osViSetYScale
 *
 * The two twelve-byte scale sub-structures at +0x18 and +0x24 are the SDK's
 * own shape; only y.factor is reached from an object carved here, the rest is
 * read by __osViSwapContext, which is still assembly.
 */

/* The mode descriptor. Only its comRegs.ctrl word at +0x04 is reached from an
 * object carved here: osViSetMode copies it into the context's control field,
 * and osViSetSpecialFeatures reads its anti-alias bits back out of it when the
 * dither filter is switched off. */
typedef struct {
    /* 0x00 */ u8 type;
    /* 0x04 */ u32 ctrl;
} OSViMode;

typedef struct {
    /* 0x00 */ f32 factor;
    /* 0x04 */ u16 offset;
    /* 0x08 */ u32 scale;
} __OSViScale; /* size 0x0C */

typedef struct {
    /* 0x00 */ u16 state;
    /* 0x02 */ u16 retraceCount;
    /* 0x04 */ void *framep;
    /* 0x08 */ OSViMode *modep;
    /* 0x0C */ u32 control;
    /* 0x10 */ void *msgq;
    /* 0x14 */ void *msg;
    /* 0x18 */ __OSViScale x;
    /* 0x24 */ __OSViScale y;
} __OSViContext; /* size 0x30 */

/* The state bits, as the immediates in this directory's objects give them:
 * 0x01 set by osViSetMode, 0x04 by osViSetYScale, 0x10 by osViSwapBuffer,
 * 0x20 set and cleared by osViBlack. */
#define VI_STATE_MODE_UPDATED   0x01
#define VI_STATE_XSCALE_UPDATED 0x02
#define VI_STATE_YSCALE_UPDATED 0x04
#define VI_STATE_CTRL_UPDATED   0x08
#define VI_STATE_BUFFER_UPDATED 0x10
#define VI_STATE_BLACK          0x20

/* The feature selectors osViSetSpecialFeatures takes. Each is one "andi $s0, N"
 * in that function, in this order, and they pair on/off across six control
 * bits; they belong to the public os_vi.h, which is not carved. */
#define OS_VI_GAMMA_ON          0x0001
#define OS_VI_GAMMA_OFF         0x0002
#define OS_VI_GAMMA_DITHER_ON   0x0004
#define OS_VI_GAMMA_DITHER_OFF  0x0008
#define OS_VI_DIVOT_ON          0x0010
#define OS_VI_DIVOT_OFF         0x0020
#define OS_VI_DITHER_FILTER_ON  0x0040
#define OS_VI_DITHER_FILTER_OFF 0x0080

extern __OSViContext *__osViCurr;
extern __OSViContext *__osViNext;

extern u32 __osDisableInt(void);
extern void __osRestoreInt(u32);

#endif
