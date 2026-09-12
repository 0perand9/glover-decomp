#include "common.h"

typedef struct Gfx { u32 w0; u32 w1; } Gfx;

typedef struct Bitmap {
    /* 0x00 */ s16 width;
    /* 0x02 */ s16 width_img;
    /* 0x04 */ s16 s;
    /* 0x06 */ s16 t;
    /* 0x08 */ void *buf;
    /* 0x0C */ s16 actualHeight;
    /* 0x0E */ s16 LUToffset;
} Bitmap;

typedef struct Sprite {
    /* 0x00 */ s16 x;
    /* 0x02 */ s16 y;
    /* 0x04 */ s16 width;
    /* 0x06 */ s16 height;
    /* 0x08 */ f32 scalex;
    /* 0x0C */ f32 scaley;
    /* 0x10 */ s16 expx;
    /* 0x12 */ s16 expy;
    /* 0x14 */ u16 attr;
    /* 0x16 */ s16 zdepth;
    /* 0x18 */ u8 red;
    /* 0x19 */ u8 green;
    /* 0x1A */ u8 blue;
    /* 0x1B */ u8 alpha;
    /* 0x1C */ s16 startTLUT;
    /* 0x1E */ s16 nTLUT;
    /* 0x20 */ void *LUT;
    /* 0x24 */ s16 istart;
    /* 0x26 */ s16 istep;
    /* 0x28 */ s16 nbitmaps;
    /* 0x2A */ s16 ndisplist;
    /* 0x2C */ s16 bmheight;
    /* 0x2E */ s16 bmHreal;
    /* 0x30 */ u8 bmfmt;
    /* 0x31 */ u8 bmsiz;
    /* 0x32 */ s16 unk32;
    /* 0x34 */ Bitmap *bitmap;
    /* 0x38 */ Gfx *rsp_dl;
    /* 0x3C */ Gfx *rsp_dl_next;
    /* 0x40 */ s16 frac_s;
    /* 0x42 */ s16 frac_t;
} Sprite;

extern void func_801CA030(const char *, const char *, s32);
extern void func_801CC118(Gfx **, Sprite *, Bitmap *, s32, s32, s32, s32, s32, s32, s32, s32);

extern Gfx *D_801F46E0;
extern u16 D_801F46E4;
extern s32 D_802AD620;
extern s32 D_802AD624;
extern s32 D_802AD628;
extern s32 D_802AD62C;

#define assert(EX) ((EX) ? (void)0 : func_801CA030("EX", __FILE__, __LINE__))

#define SPCMD(pkt, hi, lo)         \
{                                  \
    Gfx *_g = (Gfx *)(pkt);        \
    _g->w0 = (u32)(hi);            \
    _g->w1 = (u32)(lo);            \
}

#define GPACK_RGBA5551(r, g, b, a) ((((r) << 8) & 0xF800) | (((g) << 3) & 0x7C0) | (((b) >> 2) & 0x3E) | ((a) & 0x1))

Gfx *func_801CD578(Sprite *sp) {
    Gfx *dl;
    Gfx *dl_start;
    Gfx *dl_head;
    Bitmap *bm;
    s32 i;
    f32 scalex;
    f32 scaley;
    f32 fx;
    f32 fy;
    s32 dsdx;
    s32 dtdy;
    s32 ulx, uly, lrx, lry;
    s32 ss, tt;
    s32 tx, ty;
    s32 ex, ey;
    s32 h;
    s32 x0, y0, x1, y1;
    s32 col;
    u16 attr;

    if (sp->attr & 0x4) {
        return NULL;
    }

    D_801F46E0 = NULL;
    dl = sp->rsp_dl_next;
    if (dl == NULL) {
        dl = sp->rsp_dl;
    }
    bm = sp->bitmap;
    ex = 0;
    ey = 0;
    dl_start = dl;


    if (D_801F46E4 & 0x400) {
        D_801F46E4 = ~sp->attr;
    }
    if (sp->attr & 0x400) {
        D_801F46E4 = sp->attr;
    }

    if (sp->attr != D_801F46E4) {
        if (sp->attr & 0x1) {
            if (!(D_801F46E4 & 0x1)) {
                SPCMD(dl++, 0xB900031D, 0x00504240);
            }
        } else {
            if (D_801F46E4 & 0x1) {
                SPCMD(dl++, 0xB900031D, 0x0F0A7008);
            }
        }
        if (sp->attr & 0x2) {
            if (!(D_801F46E4 & 0x2)) {
                SPCMD(dl++, 0xF9000000, 0xFFFFFF01);
                SPCMD(dl++, 0xB9000002, 0x00000001);
            }
        } else {
            if (D_801F46E4 & 0x2) {
                SPCMD(dl++, 0xB9000002, 0x00000000);
            }
        }
        if (sp->attr & 0x80) {
            if (!(D_801F46E4 & 0x80)) {
                SPCMD(dl++, 0xBA000C02, 0x00003000);
            }
        } else {
            if (D_801F46E4 & 0x80) {
                SPCMD(dl++, 0xBA000C02, 0x00002000);
            }
        }
    }
    attr = sp->attr;
    D_801F46E4 = attr;

    if (attr & 0x8) {
        SPCMD(dl++, 0xEE000000, (sp->zdepth & 0xFFFF) << 16);
    }

    SPCMD(dl++, 0xFA000000,
          (sp->red << 24) | (sp->green << 16) | (sp->blue << 8) | sp->alpha);

    if (sp->bmfmt == 3 || sp->bmfmt == 4) {
        if (sp->alpha == 0xFF) {
            SPCMD(dl++, 0xFC11FE23, 0xFFFFF3F9);
        } else {
            SPCMD(dl++, 0xFC119623, 0xFF2FFFFF);
        }
    } else {
        if (sp->alpha == 0xFF) {
            SPCMD(dl++, 0xFC11FE23, 0xFFFFF3F9);
        } else {
            SPCMD(dl++, 0xFC119623, 0xFF2FFFFF);
        }
    }

    if (sp->bmfmt == 2) {
        SPCMD(dl++, 0xBA000E02, 0x00008000);
        SPCMD(dl++, 0xFD100000, sp->LUT);
        SPCMD(dl++, 0xE8000000, 0x00000000);
        SPCMD(dl++, 0xF5000000 | ((sp->startTLUT + 256) & 0x1FF), 0x07000000);
        SPCMD(dl++, 0xE6000000, 0x00000000);
        SPCMD(dl++, 0xF0000000, 0x07000000 | (((sp->nTLUT - 1) & 0x3FF) << 14));
        SPCMD(dl++, 0xE7000000, 0x00000000);
        SPCMD(dl++, 0xE6000000, 0x00000000);
    }

    if (sp->bmfmt == 1) {
        if (sp->attr & 0x20) {
            SPCMD(dl++, 0xBA000903, 0x00000000);
            SPCMD(dl++, 0xBA000C02, 0x00000000);
            SPCMD(dl++, 0xFC17FE2F, 0x77FCF87C);
            SPCMD(dl++, 0xEC15FD5D, 0x3B78E42A);
        } else {
            SPCMD(dl++, 0xBA001402, 0x00100000);
            SPCMD(dl++, 0xBA000C02, 0x00002000);
            SPCMD(dl++, 0xBA000903, 0x00000A00);
            SPCMD(dl++, 0xEC15FD5D, 0x3B78E42A);
            SPCMD(dl++, 0xFC27FFFF, 0x7FFD7E38);
        }
    }

    if (sp->attr & 0x10) {
        scalex = sp->scalex;
        scaley = sp->scaley;
    } else {
        scalex = scaley = 1.0f;
    }
    dsdx = (s32)(1024.0f / scalex + 0.5f);
    dtdy = (s32)(1024.0f / scaley + 0.5f);

    if (bm != NULL) {
        if ((sp->attr & 0x20) && sp->bmfmt != 1) {
            SPCMD(dl++, 0xBA001402, 0x00200000);
        }

        ty = 0;
        fy = (f32)sp->y + scaley * (f32)ty;
        uly = (s32)(fy + 0.99999f);
        tt = (s32)((f32)dtdy * ((f32)uly - fy));
        tt = (tt + 16) >> 5;
        tx = 0;
        if (sp->attr & 0x80) {
            tt += 16;
        }
        if (sp->attr & 0x100) {
            tt += sp->frac_t;
        }
        lry = (s32)((f32)sp->y + (f32)sp->bmheight * scaley + 0.99999f);
        if (sp->attr & 0x20) {
            lry -= (sp->bmfmt != 1);
        }

        for (i = 0; i < sp->nbitmaps; i++) {
            if (bm->width <= 0) {
                break;
            }
            if (tx + bm->width > sp->width) {
                ty += sp->bmheight;
                fy = (f32)sp->y + (f32)ty * scaley;
                uly = (s32)(fy + 0.9999f);
                tt = (s32)((f32)dtdy * ((f32)uly - fy));
                tt = (tt + 16) >> 5;
                tx = 0;
                ex = 0;
                ey += sp->expy;
                if (sp->attr & 0x80) {
                    tt += 16;
                }
                if (sp->attr & 0x100) {
                    tt += sp->frac_t;
                }
                uly += ey;
                lry = (s32)((f32)sp->y + (f32)(ty + sp->bmheight) * scaley + 0.9999f) + ey;
                if (sp->attr & 0x20) {
                    lry -= (sp->bmfmt != 1);
                }
                if (bm->actualHeight != 0) {
                    h = bm->actualHeight;
                } else {
                    h = sp->bmheight;
                }
                if (ty + h > sp->height) {
                    break;
                }
            }

            fx = (f32)sp->x + (f32)tx * scalex;
            ulx = (s32)(fx + 0.9999f);
            ss = (s32)((f32)dsdx * ((f32)ulx - fx));
            ss = (ss + 16) >> 5;
            if (sp->attr & 0x80) {
                ss += 16;
            }
            if (sp->attr & 0x100) {
                ss += sp->frac_s;
            }
            lrx = (s32)((f32)sp->x + (f32)(tx + bm->width) * scalex + 0.9999f);
            if (bm->actualHeight != 0) {
                lry = (s32)((f32)sp->y + (f32)(ty + bm->actualHeight) * scaley + 0.9999f) + ey;
                if (sp->attr & 0x20) {
                    lry -= (sp->bmfmt != 1);
                }
            }
            ulx += ex;
            lrx += ex;
            if (sp->attr & 0x20) {
                lrx -= (sp->bmfmt != 1);
            }
            if (bm->buf != NULL) {
                func_801CC118(&dl, sp, bm, ulx, uly, lrx, lry, ss, tt, dsdx, dtdy);
            }
            tx += bm->width;
            ex += sp->expx;
            bm++;
        }

        if (sp->attr & 0x20) {
            SPCMD(dl++, 0xBA001402, 0x00000000);
        }
        if (sp->bmfmt == 1) {
            SPCMD(dl++, 0xBA001402, 0x00000000);
            SPCMD(dl++, 0xBA000C02, 0x00002000);
            SPCMD(dl++, 0xBA000903, 0x00000C00);
        }
    } else {
        x0 = sp->x;
        y0 = sp->y;
        x1 = (s32)((f32)x0 + (f32)sp->width * scalex - 1.0f);
        y1 = (s32)((f32)y0 + (f32)sp->height * scaley - 1.0f);
        if (x0 < D_802AD620 && y0 < D_802AD624 && x1 >= D_802AD628 && y1 >= D_802AD62C) {
            if (x0 < D_802AD628) {
                x0 = D_802AD628;
            }
            if (x1 >= D_802AD620) {
                x1 = D_802AD620 - 1;
            }
            if (y0 < D_802AD62C) {
                y0 = D_802AD62C;
            }
            if (y1 >= D_802AD624) {
                y1 = D_802AD624 - 1;
            }
            col = GPACK_RGBA5551(sp->red, sp->green, sp->blue, sp->alpha >> 7);
            SPCMD(dl++, 0xBB000000, 0x80008000);
            SPCMD(dl++, 0xBA001402, 0x00300000);
            SPCMD(dl++, 0xF7000000, (col << 16) | col);
            SPCMD(dl++, 0xF6000000 | ((x1 & 0x3FF) << 14) | ((y1 & 0x3FF) << 2),
                        ((x0 & 0x3FF) << 14) | ((y0 & 0x3FF) << 2));
            SPCMD(dl++, 0xBA001402, 0x00000000);
            SPCMD(dl++, 0xBB000001, 0x80008000);
        }
    }

    if (sp->bmfmt == 2) {
        SPCMD(dl++, 0xBA000E02, 0x00000000);
    }
    SPCMD(dl++, 0xB8000000, 0x00000000);

#line 715 "sprite.c"
    assert((dl - dl_start) < sp->ndisplist);
    sp->rsp_dl_next = dl;
    return dl_start;
}
