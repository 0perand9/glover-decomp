/*
 * prof.c: the frame profiler. Ten timers (PROF_MAIN .. PROF_RDP, prof.h), each
 * with up to ten start/stop samples a frame, and an on-screen bar chart of
 * the frame before.
 *
 * Records: ProfTimer, two sets of ten (the frame being measured and the last
 * complete one, which is drawn).
 * Entry points: profInit; profNewFrame once a frame (controllerThread);
 * profStart/profStop around a phase; profDraw while gProfDisplay is set.
 * Object boundaries and measurements: notes/matching/prof.md.
 */
#include "common.h"
#include "types.h"
#include "PR/gbi.h"
#include "prof.h"

#define PROF_SAMPLES 10

typedef struct ProfTimer {
    /* 0x00 */ s32  running;     /* set by start, cleared by stop */
    /* 0x04 */ u32  start[PROF_SAMPLES]; /* osGetCount() at each start */
    /* 0x2C */ u32  end[PROF_SAMPLES];   /* osGetCount() at each stop */
    /* 0x54 */ u32  total[PROF_SAMPLES]; /* ticks between them */
    /* 0x7C */ u32  frame;       /* gFrameStartCount when the frame was reset */
    /* 0x80 */ char name[0x1F];
    /* 0x9F */ u8   count;       /* samples taken this frame */
} ProfTimer;

/* This object's .data: whether profDraw draws (debug.c cycles it 0..2). */
u8 gProfDisplay = 0;

static ProfTimer sProfLast[PROF_TIMERS]; /* the last complete frame, which is drawn */
static ProfTimer sProfCur[PROF_TIMERS];  /* the frame being measured */
extern u32 gFrameStartCount;           /* osGetCount() at the top of the frame */
extern u32 gRetraceTicks;           /* ticks the last frame took */
extern Gfx *gDisplayListHead;

extern u32 osGetCount(void);
extern s32 sprintf(void *buf, void *fmt, ...);

/* The display-list macros, as src/game/screen.c spells them: each declares
 * its own block-local Gfx pointer. */
#define gDPPipeSync(pkt)                                                    \
{                                                                           \
    Gfx *_g = (Gfx *)(pkt);                                                 \
    _g->w0 = G_RDPPIPESYNC << 24;                                           \
    _g->w1 = 0;                                                             \
}

#define gDPSetRenderMode(pkt, mode)                                         \
{                                                                           \
    Gfx *_g = (Gfx *)(pkt);                                                 \
    _g->w0 = (G_SETOTHERMODE_L << 24) | 0x00031D;                           \
    _g->w1 = (u32)(mode);                                                   \
}

#define gDPSetCycleType(pkt, type)                                          \
{                                                                           \
    Gfx *_g = (Gfx *)(pkt);                                                 \
    _g->w0 = (G_SETOTHERMODE_H << 24) | 0x001402;                           \
    _g->w1 = (u32)(type);                                                   \
}

#define gDPSetFillColor(pkt, d)                                             \
{                                                                           \
    Gfx *_g = (Gfx *)(pkt);                                                 \
    _g->w0 = G_SETFILLCOLOR << 24;                                          \
    _g->w1 = (u32)(d);                                                      \
}

#define gDPFillRectangle(pkt, ulx, uly, lrx, lry)                           \
{                                                                           \
    Gfx *_g = (Gfx *)(pkt);                                                 \
    _g->w0 = (G_FILLRECT << 24) | (((lrx) & 0x3FF) << 14) | (((lry) & 0x3FF) << 2); \
    _g->w1 = (((ulx) & 0x3FF) << 14) | (((uly) & 0x3FF) << 2);              \
}

#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

void profInit(void) {
    s32 i;
    s32 j;

    for (i = 0; i < PROF_TIMERS; i++) {
        sProfCur[i].running = 0;
        for (j = 0; j < PROF_SAMPLES; j++) {
            sProfCur[i].start[j] = 0;
            sProfCur[i].end[j] = 0;
            sProfCur[i].total[j] = 0;
        }
        sProfCur[i].name[0] = 0;
        sProfCur[i].count = 0;
    }
}

/* Once a frame: every timer that is not running is copied to the drawn set,
 * and unless one was still running the live set is cleared and stamped with
 * the frame's start time. */
void profNewFrame(void) {
    s32 i;
    s32 j;
    u8 busy;

    busy = 0;
    for (i = 0; i < PROF_TIMERS; i++) {
        if (sProfCur[i].running == 0) {
            sProfLast[i] = sProfCur[i];
        } else {
            busy = 1;
        }
    }
    if (busy != 1) {
        for (i = 0; i < PROF_TIMERS; i++) {
            sProfCur[i].count = 0;
            sProfCur[i].name[0] = 0;
            sProfCur[i].frame = gFrameStartCount;
            for (j = 0; j < PROF_SAMPLES; j++) {
                sProfCur[i].start[j] = 0;
                sProfCur[i].end[j] = 0;
                sProfCur[i].total[j] = 0;
            }
        }
    }
}

/* Starts timer `idx` (PROF_*) under `name`. */
void profStart(s32 idx, char *name) {
    s32 n;

    n = sProfCur[idx].count;
    if (n < PROF_SAMPLES) {
        sProfCur[idx].start[n] = osGetCount();
        sProfCur[idx].running = 1;
        sprintf(sProfCur[idx].name, name);
    }
}

/* Stops timer `idx` and adds the elapsed ticks to the sample, allowing for
 * one wrap of the 32-bit counter. Why `max` is a variable:
 * notes/matching/prof.md. */
void profStop(s32 idx) {
    u32 max = 0xFFFFFFFF;
    s32 n;

    n = sProfCur[idx].count;
    if (n < PROF_SAMPLES) {
        sProfCur[idx].end[n] = osGetCount();
        if (sProfCur[idx].start[n] < sProfCur[idx].end[n]) {
            sProfCur[idx].total[n] += sProfCur[idx].end[n] - sProfCur[idx].start[n];
        } else {
            sProfCur[idx].total[n] += (max - sProfCur[idx].start[n]) + sProfCur[idx].end[n];
        }
        sProfCur[idx].running = 0;
        if (n < PROF_SAMPLES) {
            sProfCur[idx].count++;
        }
    }
}

/* Draws the last complete frame as a bar chart in fill mode: a white scale
 * line at x = 100 and three more at the frame time (in ticks / 10000,
 * ticks / 20000 and raw), then one 5-pixel bar per sample, a row per timer
 * 16 pixels apart, coloured by sample index, starting at the sample's offset
 * into the frame and as long as its total, both in ticks / 20000.
 * `max`, `x`, `y` and `y2` are variables as the ROM requires:
 * notes/matching/prof.md. */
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
        for (i = 0; i < PROF_TIMERS; i++) {
            for (j = 0; j < sProfLast[i].count; j++) {
                if (sProfLast[i].start[j] != 0) {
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
                    len = sProfLast[i].total[j] / 20000;
                    off = ((sProfLast[i].start[j] > sProfLast[i].frame)
                               ? sProfLast[i].start[j] - sProfLast[i].frame
                               : (max - sProfLast[i].frame) + sProfLast[i].start[j]) / 20000;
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
