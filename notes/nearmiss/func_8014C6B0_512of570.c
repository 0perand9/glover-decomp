#include "common.h"

typedef struct Gfx {
    /* 0x00 */ u32 w0;
    /* 0x04 */ u32 w1;
} Gfx;

typedef struct Src {
    /* 0x00 */ u8  pad00[0xC];
    /* 0x0C */ u16 unk0C;
    /* 0x0E */ u16 unk0E;
    /* 0x10 */ u8  pad10[8];
    /* 0x18 */ s16 unk18;
    /* 0x1A */ s16 unk1A;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 unk20;
} Src;

/* NOTE vs src/code_8014A5C0.c: unk00 is Src ** here (was s32 *) so that
 * func_8014B7F0's `self->unk08 = desc->unk00->unk00[self->unk36];` still type
 * checks once Widget.unk08 becomes Src *. Both spellings emit the same lw. */
typedef struct WidgetSub {
    /* 0x00 */ Src **unk00;
    /* 0x04 */ s16 unk04;
    /* 0x06 */ u8  pad06[2];
} WidgetSub;

typedef struct WidgetDesc {
    /* 0x00 */ WidgetSub *unk00;
    /* 0x04 */ u8  pad04[1];
    /* 0x05 */ u8  unk05;
    /* 0x06 */ u8  unk06;
    /* 0x07 */ u8  pad07[1];
    /* 0x08 */ u16 unk08;
    /* 0x0A */ u16 unk0A;
    /* 0x0C */ u16 unk0C;
    /* 0x0E */ s16 unk0E;
} WidgetDesc; /* 0x10 */

typedef struct Widget {
    /* 0x00 */ u8  pad00[8];
    /* 0x08 */ Src *unk08;   /* was s32 in src/code_8014A5C0.c */
    /* 0x0C */ u8  pad0C[0xC];
    /* 0x18 */ s16 unk18;
    /* 0x1A */ s16 unk1A;
    /* 0x1C */ u8  pad1C[4];
    /* 0x20 */ u8  unk20;
    /* 0x21 */ u8  unk21;
    /* 0x22 */ u8  pad22[2];
    /* 0x24 */ WidgetDesc unk24;
    /* 0x34 */ s16 unk34;
    /* 0x36 */ u8  unk36;
    /* 0x37 */ u8  unk37;
} Widget;

/* The Src last uploaded to TMEM; func_8014C054 stores into it right after
 * calling this function, so an unchanged source skips the whole tile setup. */
extern Src *D_80289318;

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

/* Emits the RDP setup plus the three-command texture rectangle for one HUD
 * widget: a SETPRIMDEPTH, then the tile/TLUT load for the widget's Src chosen
 * by Src.unk1A (0 = CI4, 1 = CI8, 2 = 16b, 3 = 32b), then TEXRECT +
 * RDPHALF_1 + RDPHALF_2.  arg5/arg6 are the horizontal/vertical scales the
 * caller derived from Src.unk18/unk1A, and Widget.unk21 bits 2 and 4 mirror
 * the rectangle in s and t. */
void func_8014C6B0(Gfx **dlp, Widget *w, f32 x, f32 y, u16 arg4, s32 arg5, s32 arg6) {
    Gfx *dl = *dlp;
    s16 dsdx;
    s16 dtdy;
    s32 xoff;
    s32 yoff;
    s32 uls;
    s32 ult;
    s32 s;
    s32 t;
    f32 lrx;
    f32 lry;

    {
        Gfx *g = dl++;
        g->w0 = 0xEE000000;
        g->w1 = arg4 << 16;
    }

    dsdx = arg5;
    if (w->unk21 & 2) {
        dsdx = -dsdx;
    }
    dtdy = arg6;
    if (w->unk21 & 4) {
        dtdy = -dtdy;
    }

    yoff = -16;
    if (arg5 >= 0x200) {
        yoff -= ((s32) y & 3) * 8;
    }
    xoff = -16;

    if (w->unk08 != D_80289318) {
        switch (w->unk08->unk1A) {
        case 0:
            {
                Gfx *g = dl++;
                g->w0 = 0xBA000E02;
                g->w1 = 0x8000;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xFD100000;
                g->w1 = w->unk08->unk20;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE8000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF5000100;
                g->w1 = 0x07000000;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE6000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF0000000;
                g->w1 = 0x0703C000;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE7000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xFD080000 | ((w->unk08->unk18 & 7) << 21) | (((w->unk08->unk0C >> 1) - 1) & 0xFFF);
                g->w1 = w->unk08->unk1C;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF5080000 | ((w->unk08->unk18 & 7) << 21) | ((((w->unk08->unk0C >> 1) + 7) >> 3 & 0x1FF) << 9);
                g->w1 = 0x07080200;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE6000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF4000000;
                g->w1 = 0x07000000 | (((w->unk08->unk0C - 1) * 2 & 0xFFF) << 12) | ((w->unk08->unk0E - 1) * 4 & 0xFFF);
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE7000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF5000000 | ((w->unk08->unk18 & 7) << 21) | ((((w->unk08->unk0C >> 1) + 7) >> 3 & 0x1FF) << 9);
                g->w1 = 0x00080200;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF2000000;
                g->w1 = (((w->unk08->unk0C - 1) * 4 & 0xFFF) << 12) | ((w->unk08->unk0E - 1) * 4 & 0xFFF);
            }
            break;
        case 1:
            {
                Gfx *g = dl++;
                g->w0 = 0xBA000E02;
                g->w1 = 0x8000;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xFD100000;
                g->w1 = w->unk08->unk20;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE8000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF5000100;
                g->w1 = 0x07000000;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE6000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF0000000;
                g->w1 = 0x073FC000;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE7000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xFD080000 | ((w->unk08->unk18 & 7) << 21) | ((w->unk08->unk0C - 1) & 0xFFF);
                g->w1 = w->unk08->unk1C;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF5080000 | ((w->unk08->unk18 & 7) << 21) | (((w->unk08->unk0C + 7) >> 3 & 0x1FF) << 9);
                g->w1 = 0x07080200;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE6000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF4000000;
                g->w1 = 0x07000000 | (((w->unk08->unk0C - 1) * 4 & 0xFFF) << 12) | ((w->unk08->unk0E - 1) * 4 & 0xFFF);
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE7000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF5080000 | ((w->unk08->unk18 & 7) << 21) | (((w->unk08->unk0C + 7) >> 3 & 0x1FF) << 9);
                g->w1 = 0x00080200;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF2000000;
                g->w1 = (((w->unk08->unk0C - 1) * 4 & 0xFFF) << 12) | ((w->unk08->unk0E - 1) * 4 & 0xFFF);
            }
            break;
        case 2:
            {
                Gfx *g = dl++;
                g->w0 = 0xBA000E02;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xFD100000 | ((w->unk08->unk18 & 7) << 21) | ((w->unk08->unk0C - 1) & 0xFFF);
                g->w1 = w->unk08->unk1C;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF5100000 | ((w->unk08->unk18 & 7) << 21) | (((w->unk08->unk0C * 2 + 7) >> 3 & 0x1FF) << 9);
                g->w1 = 0x07080200;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE6000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF4000000;
                g->w1 = 0x07000000 | (((w->unk08->unk0C - 1) * 4 & 0xFFF) << 12) | ((w->unk08->unk0E - 1) * 4 & 0xFFF);
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE7000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF5100000 | ((w->unk08->unk18 & 7) << 21) | (((w->unk08->unk0C * 2 + 7) >> 3 & 0x1FF) << 9);
                g->w1 = 0x00080200;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF2000000;
                g->w1 = (((w->unk08->unk0C - 1) * 4 & 0xFFF) << 12) | ((w->unk08->unk0E - 1) * 4 & 0xFFF);
            }
            break;
        case 3:
            {
                Gfx *g = dl++;
                g->w0 = 0xFD180000 | ((w->unk08->unk18 & 7) << 21) | ((w->unk08->unk0C - 1) & 0xFFF);
                g->w1 = w->unk08->unk1C;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF5180000 | ((w->unk08->unk18 & 7) << 21) | (((w->unk08->unk0C * 2 + 7) >> 3 & 0x1FF) << 9);
                g->w1 = 0x07080200;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE6000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF4000000;
                g->w1 = 0x07000000 | (((w->unk08->unk0C - 1) * 4 & 0xFFF) << 12) | ((w->unk08->unk0E - 1) * 4 & 0xFFF);
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE7000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF5180000 | ((w->unk08->unk18 & 7) << 21) | (((w->unk08->unk0C * 2 + 7) >> 3 & 0x1FF) << 9);
                g->w1 = 0x00080200;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF2000000;
                g->w1 = (((w->unk08->unk0C - 1) * 4 & 0xFFF) << 12) | ((w->unk08->unk0E - 1) * 4 & 0xFFF);
            }
            break;
        }
    }

    lrx = (w->unk08->unk0C - 1) * 4096.0f / arg5 + x;
    lry = (w->unk08->unk0E - 1) * 4096.0f / arg6 + y;

    if (w->unk21 & 2) {
        uls = w->unk08->unk0C * 32 - xoff - 32;
    } else {
        uls = xoff;
    }
    if (w->unk21 & 4) {
        ult = w->unk08->unk0E * 32 - yoff - 32;
    } else {
        ult = yoff;
    }

    {
        Gfx *g = dl++;

        g->w0 = 0xE4000000 | ((MAX((s16) lrx, 0) & 0xFFF) << 12) | (MAX((s16) lry, 0) & 0xFFF);
        g->w1 = ((MAX((s16) x, 0) & 0xFFF) << 12) | (MAX((s16) y, 0) & 0xFFF);
    }
    {
        Gfx *g2 = dl++;

        g2->w0 = 0xB4000000;
        if ((s16) x < 0) {
            if (dsdx < 0) {
                s = (uls - MAX(((s16) x * dsdx) >> 7, 0)) << 16;
            } else {
                s = (uls - MIN(((s16) x * dsdx) >> 7, 0)) << 16;
            }
        } else {
            s = uls << 16;
        }
        if (y < 0.0f) {
            if (dtdy < 0) {
                t = (ult - MAX(((s16) y * dtdy) >> 7, 0)) & 0xFFFF;
            } else {
                t = (ult - MIN(((s16) y * dtdy) >> 7, 0)) & 0xFFFF;
            }
        } else {
            t = ult & 0xFFFF;
        }
        g2->w1 = s | t;
    }
    {
        Gfx *g = dl++;
        g->w0 = 0xB3000000;
        g->w1 = (dsdx << 16) | (u16) dtdy;
    }
    *dlp = dl;
}
