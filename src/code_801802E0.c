#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"
#include "PR/gbi.h"

/* The frame profiler: ten timers, each with up to ten start/stop samples per
 * frame, and an on-screen bar chart of the frame before. The main loop
 * (src/code_80139D70.c) resets it once a frame, brackets its phases with
 * profStart / profStop ("CONTROL", "NEAR", ...) and draws it with
 * profDraw while the debug flag gProfDisplay is set.
 *
 * THE OBJECT is vram 0x801802E0..0x80180A7C, all five functions. The lower
 * seam is FILL ("    729 " at 0x801802D8) and the upper one is the "_fin"
 * object record at 0x80180A7C; between them (derivation in glover.yaml):
 * exactly one "$Revision:" pair, run 33, lies between code_8017F25C's run 32
 * and code_80180A80's run 34, and it has no literals behind it, as an object
 * with no strings, floats or switch tables has; the two tables below are
 * referenced by these five functions and by nothing else in the ROM; and all
 * five are -O2. */

typedef struct ProfTimer {
    /* 0x00 */ s32  running;     /* set by start, cleared by stop */
    /* 0x04 */ u32  start[10];   /* osGetCount() at each start */
    /* 0x2C */ u32  end[10];     /* osGetCount() at each stop */
    /* 0x54 */ u32  total[10];   /* ticks between them */
    /* 0x7C */ u32  frame;       /* gFrameStartCount when the frame was reset */
    /* 0x80 */ char name[0x1F];
    /* 0x9F */ u8   count;       /* samples taken this frame */
} ProfTimer;

/* THIS OBJECT'S UNINITIALISED GLOBALS: its .bss, vram [0x80296C60,
 * 0x802978E0), defined here in address order (their first declarations;
 * COMM_IN_ORDER keeps it; the header declares neither): ten 0xA0-byte
 * timers each, flush (notes/DATA_HIGH_EXTENTS.md). */
ProfTimer gProfLast[10]; /* the last complete frame, which is drawn */
ProfTimer gProfCur[10]; /* the frame being measured */
extern u32 gFrameStartCount;           /* osGetCount() at the top of the frame */
extern u32 gRetraceTicks;           /* ticks the last frame took */
extern Gfx *gDisplayListHead;

extern u32 osGetCount(void);
extern s32 sprintf(void *buf, void *fmt, ...);

/* The display-list macros, as src/code_8014A5C0.c spells them: each declares
 * its own block-local Gfx pointer. */
#define gDPPipeSync(pkt)                                                    \
{                                                                           \
    Gfx *_g = (Gfx *)(pkt);                                                 \
    _g->w0 = 0xE7000000;                                                    \
    _g->w1 = 0;                                                             \
}

#define gDPSetRenderMode(pkt, mode)                                         \
{                                                                           \
    Gfx *_g = (Gfx *)(pkt);                                                 \
    _g->w0 = 0xB900031D;                                                    \
    _g->w1 = (u32)(mode);                                                   \
}

#define gDPSetCycleType(pkt, type)                                          \
{                                                                           \
    Gfx *_g = (Gfx *)(pkt);                                                 \
    _g->w0 = 0xBA001402;                                                    \
    _g->w1 = (u32)(type);                                                   \
}

#define gDPSetFillColor(pkt, d)                                             \
{                                                                           \
    Gfx *_g = (Gfx *)(pkt);                                                 \
    _g->w0 = 0xF7000000;                                                    \
    _g->w1 = (u32)(d);                                                      \
}

#define gDPFillRectangle(pkt, ulx, uly, lrx, lry)                           \
{                                                                           \
    Gfx *_g = (Gfx *)(pkt);                                                 \
    _g->w0 = 0xF6000000 | (((lrx) & 0x3FF) << 14) | (((lry) & 0x3FF) << 2); \
    _g->w1 = (((ulx) & 0x3FF) << 14) | (((uly) & 0x3FF) << 2);              \
}

/* The head (and the whole) of this object's .rodata run, rcsid run 33, ROM
 * 0x99A0..0x99D0: the unreferenced "$Revision:" pair every source file in
 * this ROM emits, written as the two `#ident` lines it came from. cc1 puts
 * them at the head of .rdata, unlabelled and unaligned: 0x24 bytes, the
 * ROM's (src/code_80133E60.c has the measurement, notes/STITCH_FREE.md the
 * recipe). Nothing follows them but the pad to the next 16 bytes. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

void profInit(void) {
    s32 i;
    s32 j;

    for (i = 0; i < 10; i++) {
        gProfCur[i].running = 0;
        for (j = 0; j < 10; j++) {
            gProfCur[i].start[j] = 0;
            gProfCur[i].end[j] = 0;
            gProfCur[i].total[j] = 0;
        }
        gProfCur[i].name[0] = 0;
        gProfCur[i].count = 0;
    }
}

/* Once a frame: every timer that is not running is copied to the drawn set,
 * and unless one was still running the live set is cleared and stamped with
 * the frame's start time. The copy is the first arm of the if: the ROM
 * branches (bnel, 0x80180398) to `busy = 1` and falls through into the copy. */
void profNewFrame(void) {
    s32 i;
    s32 j;
    u8 busy;

    busy = 0;
    for (i = 0; i < 10; i++) {
        if (gProfCur[i].running == 0) {
            gProfLast[i] = gProfCur[i];
        } else {
            busy = 1;
        }
    }
    if (busy != 1) {
        for (i = 0; i < 10; i++) {
            gProfCur[i].count = 0;
            gProfCur[i].name[0] = 0;
            gProfCur[i].frame = gFrameStartCount;
            for (j = 0; j < 10; j++) {
                gProfCur[i].start[j] = 0;
                gProfCur[i].end[j] = 0;
                gProfCur[i].total[j] = 0;
            }
        }
    }
}

/* Starts timer `idx` under `name`. The sample index is an int copy of the u8
 * count: the ROM compares it signed (slti, 0x801804CC) and never masks it. */
void profStart(s32 idx, char *name) {
    s32 n;

    n = gProfCur[idx].count;
    if (n < 10) {
        gProfCur[idx].start[n] = osGetCount();
        gProfCur[idx].running = 1;
        sprintf(gProfCur[idx].name, name);
    }
}

/* Stops timer `idx` and adds the elapsed ticks to the sample, allowing for
 * one wrap of the 32-bit counter. `max` is a variable because the drawing
 * function below needs it to be one (see there); here it is set and read in
 * one block, so cse folds 0xFFFFFFFF - x into the ROM's `nor` (0x801805D8).
 * A literal in its place does not give that: fold reassociates
 * (0xFFFFFFFF - start) + end into (end - 1) - start (66/68). */
void profStop(s32 idx) {
    u32 max = 0xFFFFFFFF;
    s32 n;

    n = gProfCur[idx].count;
    if (n < 10) {
        gProfCur[idx].end[n] = osGetCount();
        if (gProfCur[idx].start[n] < gProfCur[idx].end[n]) {
            gProfCur[idx].total[n] += gProfCur[idx].end[n] - gProfCur[idx].start[n];
        } else {
            gProfCur[idx].total[n] += (max - gProfCur[idx].start[n]) + gProfCur[idx].end[n];
        }
        gProfCur[idx].running = 0;
        if (n < 10) {
            gProfCur[idx].count++;
        }
    }
}

/* Draws the last complete frame as a bar chart in fill mode: a white scale
 * line at x = 100 and three more at the frame time (in ticks / 10000,
 * ticks / 20000 and raw), then one 5-pixel bar per sample, a row per timer
 * 16 pixels apart, coloured by sample index, starting at the sample's offset
 * into the frame and as long as its total, both in ticks / 20000.
 *
 * What the ROM fixes about the locals:
 *  - `max` is initialised where it is declared. 0x80180654 loads -1 into $s3
 *    in the entry block, ahead of the test of gProfDisplay, and the wrap arm at
 *    0x80180948 subtracts from that register; a literal there folds away (as
 *    in profStop above) and no pass moves a load up across the test.
 *    The fill colour at 0x801807B8 is the literal and shares the register by
 *    cse.
 *  - `x`, `y` and `y2` are variables assigned after the scale lines, which
 *    are written with literals: 100, 30 and 35 are loaded into $fp, $s2 and
 *    $s1 behind the scale lines' constants (0x801806AC..B4) and read as
 *    registers inside the loops (0x8018098C, 0x80180848, 0x80180858), where
 *    a literal would be an immediate; with x and y assigned ahead of the
 *    scale lines and used in them the loads come first (255/270).
 *  - `y2` is a variable of its own stepped beside `y` (0x801809B8/BC), not
 *    `y + 5`: that spelling is three instructions short, with the sum
 *    recomputed ahead of every inner loop.
 *  - the offset is one expression: written as an if/else into a temporary
 *    that is then divided it is 237/270 by LCS where the ?: is 265 (both
 *    measured with x and y still ahead of the scale lines). */
void profDraw(void) {
    u32 max = 0xFFFFFFFF;
    s32 x;
    s32 y;
    s32 y2;
    s32 i;
    s32 j;
    u32 len;
    u32 off;

    if (gProfDisplay != 0) {
        gDPPipeSync(gDisplayListHead++);
        gDPSetRenderMode(gDisplayListHead++, 0x0F0A4000); /* G_RM_OPA_SURF, G_RM_OPA_SURF2 */
        gDPPipeSync(gDisplayListHead++);
        gDPSetCycleType(gDisplayListHead++, 0x00300000);  /* G_CYC_FILL */
        gDPSetFillColor(gDisplayListHead++, 0xFFFFFFFF);
        gDPFillRectangle(gDisplayListHead++, 100, 30, 101, 195);
        gDPFillRectangle(gDisplayListHead++, gRetraceTicks / 10000 + 100, 30, gRetraceTicks / 10000 + 101, 195);
        gDPFillRectangle(gDisplayListHead++, gRetraceTicks / 20000 + 100, 30, gRetraceTicks / 20000 + 101, 195);
        gDPFillRectangle(gDisplayListHead++, gRetraceTicks + 100, 30, gRetraceTicks + 101, 195);
        x = 100;
        y = 30;
        y2 = 35;
        for (i = 0; i < 10; i++) {
            for (j = 0; j < gProfLast[i].count; j++) {
                if (gProfLast[i].start[j] != 0) {
                    gDPPipeSync(gDisplayListHead++);
                    switch (j & 3) {
                    case 0:
                        gDPSetFillColor(gDisplayListHead++, 0xF001F001);
                        break;
                    case 1:
                        gDPSetFillColor(gDisplayListHead++, 0x07810781);
                        break;
                    case 2:
                        gDPSetFillColor(gDisplayListHead++, 0x003D003D);
                        break;
                    case 3:
                        gDPSetFillColor(gDisplayListHead++, 0xF783F783);
                        break;
                    }
                    len = gProfLast[i].total[j] / 20000;
                    off = ((gProfLast[i].start[j] > gProfLast[i].frame)
                               ? gProfLast[i].start[j] - gProfLast[i].frame
                               : (max - gProfLast[i].frame) + gProfLast[i].start[j]) / 20000;
                    len += 100;
                    if (gProfDisplay != 0) {
                        gDPFillRectangle(gDisplayListHead++, x + off, y, len + off, y2);
                    }
                }
            }
            y += 16;
            y2 += 16;
        }
        gDPPipeSync(gDisplayListHead++);
        gDPSetCycleType(gDisplayListHead++, 0);           /* G_CYC_1CYCLE */
        gDPPipeSync(gDisplayListHead++);
        gDPSetRenderMode(gDisplayListHead++, 0x00552078); /* G_RM_AA_ZB_OPA_SURF, G_RM_AA_ZB_OPA_SURF2 */
    }
}
