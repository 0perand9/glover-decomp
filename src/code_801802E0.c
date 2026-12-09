#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"
#include "PR/gbi.h"

/* The frame profiler: ten timers, each with up to ten start/stop samples per
 * frame, and an on-screen bar chart of the frame before. The main loop
 * (src/code_80139D70.c) resets it once a frame, brackets its phases with
 * func_801804A0 / func_80180534 ("CONTROL", "NEAR", ...) and draws it with
 * func_80180644 while the debug flag D_801EFCA0 is set.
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
    /* 0x7C */ u32  frame;       /* D_80296C30 when the frame was reset */
    /* 0x80 */ char name[0x1F];
    /* 0x9F */ u8   count;       /* samples taken this frame */
} ProfTimer;

/* THIS OBJECT'S UNINITIALISED GLOBALS: its .bss, vram [0x80296C60,
 * 0x802978E0), defined here in address order (their first declarations;
 * COMM_IN_ORDER keeps it; the header declares neither): ten 0xA0-byte
 * timers each, flush (notes/DATA_HIGH_EXTENTS.md). */
ProfTimer D_80296C60[10]; /* the last complete frame, which is drawn */
ProfTimer D_802972A0[10]; /* the frame being measured */
extern u32 D_80296C30;           /* osGetCount() at the top of the frame */
extern u32 D_802586E8;           /* ticks the last frame took */
extern Gfx *D_80202240;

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

void func_801802E0(void) {
    s32 i;
    s32 j;

    for (i = 0; i < 10; i++) {
        D_802972A0[i].running = 0;
        for (j = 0; j < 10; j++) {
            D_802972A0[i].start[j] = 0;
            D_802972A0[i].end[j] = 0;
            D_802972A0[i].total[j] = 0;
        }
        D_802972A0[i].name[0] = 0;
        D_802972A0[i].count = 0;
    }
}

/* Once a frame: every timer that is not running is copied to the drawn set,
 * and unless one was still running the live set is cleared and stamped with
 * the frame's start time. The copy is the first arm of the if: the ROM
 * branches (bnel, 0x80180398) to `busy = 1` and falls through into the copy. */
void func_80180370(void) {
    s32 i;
    s32 j;
    u8 busy;

    busy = 0;
    for (i = 0; i < 10; i++) {
        if (D_802972A0[i].running == 0) {
            D_80296C60[i] = D_802972A0[i];
        } else {
            busy = 1;
        }
    }
    if (busy != 1) {
        for (i = 0; i < 10; i++) {
            D_802972A0[i].count = 0;
            D_802972A0[i].name[0] = 0;
            D_802972A0[i].frame = D_80296C30;
            for (j = 0; j < 10; j++) {
                D_802972A0[i].start[j] = 0;
                D_802972A0[i].end[j] = 0;
                D_802972A0[i].total[j] = 0;
            }
        }
    }
}

/* Starts timer `idx` under `name`. The sample index is an int copy of the u8
 * count: the ROM compares it signed (slti, 0x801804CC) and never masks it. */
void func_801804A0(s32 idx, char *name) {
    s32 n;

    n = D_802972A0[idx].count;
    if (n < 10) {
        D_802972A0[idx].start[n] = osGetCount();
        D_802972A0[idx].running = 1;
        sprintf(D_802972A0[idx].name, name);
    }
}

/* Stops timer `idx` and adds the elapsed ticks to the sample, allowing for
 * one wrap of the 32-bit counter. `max` is a variable because the drawing
 * function below needs it to be one (see there); here it is set and read in
 * one block, so cse folds 0xFFFFFFFF - x into the ROM's `nor` (0x801805D8).
 * A literal in its place does not give that: fold reassociates
 * (0xFFFFFFFF - start) + end into (end - 1) - start (66/68). */
void func_80180534(s32 idx) {
    u32 max = 0xFFFFFFFF;
    s32 n;

    n = D_802972A0[idx].count;
    if (n < 10) {
        D_802972A0[idx].end[n] = osGetCount();
        if (D_802972A0[idx].start[n] < D_802972A0[idx].end[n]) {
            D_802972A0[idx].total[n] += D_802972A0[idx].end[n] - D_802972A0[idx].start[n];
        } else {
            D_802972A0[idx].total[n] += (max - D_802972A0[idx].start[n]) + D_802972A0[idx].end[n];
        }
        D_802972A0[idx].running = 0;
        if (n < 10) {
            D_802972A0[idx].count++;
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
 *    in the entry block, ahead of the test of D_801EFCA0, and the wrap arm at
 *    0x80180948 subtracts from that register; a literal there folds away (as
 *    in func_80180534 above) and no pass moves a load up across the test.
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
void func_80180644(void) {
    u32 max = 0xFFFFFFFF;
    s32 x;
    s32 y;
    s32 y2;
    s32 i;
    s32 j;
    u32 len;
    u32 off;

    if (D_801EFCA0 != 0) {
        gDPPipeSync(D_80202240++);
        gDPSetRenderMode(D_80202240++, 0x0F0A4000); /* G_RM_OPA_SURF, G_RM_OPA_SURF2 */
        gDPPipeSync(D_80202240++);
        gDPSetCycleType(D_80202240++, 0x00300000);  /* G_CYC_FILL */
        gDPSetFillColor(D_80202240++, 0xFFFFFFFF);
        gDPFillRectangle(D_80202240++, 100, 30, 101, 195);
        gDPFillRectangle(D_80202240++, D_802586E8 / 10000 + 100, 30, D_802586E8 / 10000 + 101, 195);
        gDPFillRectangle(D_80202240++, D_802586E8 / 20000 + 100, 30, D_802586E8 / 20000 + 101, 195);
        gDPFillRectangle(D_80202240++, D_802586E8 + 100, 30, D_802586E8 + 101, 195);
        x = 100;
        y = 30;
        y2 = 35;
        for (i = 0; i < 10; i++) {
            for (j = 0; j < D_80296C60[i].count; j++) {
                if (D_80296C60[i].start[j] != 0) {
                    gDPPipeSync(D_80202240++);
                    switch (j & 3) {
                    case 0:
                        gDPSetFillColor(D_80202240++, 0xF001F001);
                        break;
                    case 1:
                        gDPSetFillColor(D_80202240++, 0x07810781);
                        break;
                    case 2:
                        gDPSetFillColor(D_80202240++, 0x003D003D);
                        break;
                    case 3:
                        gDPSetFillColor(D_80202240++, 0xF783F783);
                        break;
                    }
                    len = D_80296C60[i].total[j] / 20000;
                    off = ((D_80296C60[i].start[j] > D_80296C60[i].frame)
                               ? D_80296C60[i].start[j] - D_80296C60[i].frame
                               : (max - D_80296C60[i].frame) + D_80296C60[i].start[j]) / 20000;
                    len += 100;
                    if (D_801EFCA0 != 0) {
                        gDPFillRectangle(D_80202240++, x + off, y, len + off, y2);
                    }
                }
            }
            y += 16;
            y2 += 16;
        }
        gDPPipeSync(D_80202240++);
        gDPSetCycleType(D_80202240++, 0);           /* G_CYC_1CYCLE */
        gDPPipeSync(D_80202240++);
        gDPSetRenderMode(D_80202240++, 0x00552078); /* G_RM_AA_ZB_OPA_SURF, G_RM_AA_ZB_OPA_SURF2 */
    }
}
