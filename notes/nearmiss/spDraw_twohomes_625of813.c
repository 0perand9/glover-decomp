/* spDraw (vram 0x801CD578), 625/813 LCS, 406/813 flat, TWO INSTRUCTIONS LONG.
 * NOT the best candidate -- spDraw_652of813.c is, at 654/813 LCS and the
 * correct length. This file is kept only because it isolates one fact the
 * better candidate cannot show, and rebuilding it would cost another session.
 *
 *     SEGSCORE=1 SDK=1 AS_OPT=-O2 bash tools/try_match.sh \
 *         notes/nearmiss/spDraw_twohomes_625of813.c func_801CD578 '-O2 -G0'
 *
 * THE FACT. The ROM keeps the entry display-list pointer in TWO homes at once
 * and reads a different one at each of its three uses:
 *
 *   0x801CD5F0  lw $t8, 0x30($sp)     dl_start = dl  (dl is address-taken)
 *   0x801CD600  sw $t8, 0x3C($sp)     ...and into a stack slot as well
 *   0x801CD674  sw $a0, 0x0($t8)      the first emitted command, from $t8
 *   0x801CE1AC  lw $t9, 0x3C($sp)     the assert's base, from the SLOT
 *   0x801CE1E8  addu $v0, $t8, $zero  the return value, from $t8
 *
 * $t8 is also caller-saved around both calls, at 0x50($sp), exactly as the
 * single-variable candidate's pseudo is. So the slot at 0x3C is not $t8's
 * spill -- it is a SECOND long-lived value equal to the same pointer, living
 * in memory for its whole range and read once.
 *
 * This file gets that slot by spelling it as a second local (`dl_head`)
 * assigned from `dl` and used only by the assert. It does produce the
 * 0x801CD600 store, and the flat score jumps 50 -> 406 because the first
 * segment's length error disappears. But it costs eight more bytes of frame
 * (0xA0 against the ROM's 0x98), because gcc gives the second value a
 * call-clobbered register and a sixth caller-save slot instead of leaving it
 * in memory, and the LCS drops to 625. So a plain duplicate local is NOT the
 * spelling; whatever the original wrote, gcc had no register left for it.
 *
 * What this rules out, for the next person: the extra value is not a spill of
 * the returned pointer, and it is not a duplicate local. It is one more
 * genuinely live thing, and it is what reverses the $s0/$s1 assignment of the
 * Sprite pointer and `lry`, and the $s4/$s5 assignment of `ty` and the
 * bm+8 induction variable. See the README entry for the full census.
 */
#include <PR/gbi.h>
#include <PR/sp.h>
#include <assert.h>

extern s32 scissor_xmax;
extern s32 scissor_ymax;
extern s32 scissor_xmin;
extern s32 scissor_ymin;
extern void *prev_bmbuf;
extern u16 sp_attr;

extern void drawbitmap(Gfx **glp, Sprite *s, Bitmap *b, s32 x, s32 y, s32 xx,
                       s32 yy, s32 fs, s32 ft, s32 sx, s32 sy);

#define SPCMD(pkt, hi, lo)         \
{                                  \
    Gfx *_g = (Gfx *)(pkt);        \
    _g->w0 = (u32)(hi);            \
    _g->w1 = (u32)(lo);            \
}

#define GPACK_RGBA5551(r, g, b, a) ((((r) << 8) & 0xF800) | (((g) << 3) & 0x7C0) | (((b) >> 2) & 0x3E) | ((a) & 0x1))

Gfx *spDraw(Sprite *sp) {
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

    prev_bmbuf = NULL;
    dl = sp->rsp_dl_next;
    if (dl == NULL) {
        dl = sp->rsp_dl;
    }
    bm = sp->bitmap;
    ex = 0;
    ey = 0;
    dl_start = dl;
    dl_head = dl;


    if (sp_attr & 0x400) {
        sp_attr = ~sp->attr;
    }
    if (sp->attr & 0x400) {
        sp_attr = sp->attr;
    }

    if (sp->attr != sp_attr) {
        if (sp->attr & 0x1) {
            if (!(sp_attr & 0x1)) {
                SPCMD(dl++, 0xB900031D, 0x00504240);
            }
        } else {
            if (sp_attr & 0x1) {
                SPCMD(dl++, 0xB900031D, 0x0F0A7008);
            }
        }
        if (sp->attr & 0x2) {
            if (!(sp_attr & 0x2)) {
                SPCMD(dl++, 0xF9000000, 0xFFFFFF01);
                SPCMD(dl++, 0xB9000002, 0x00000001);
            }
        } else {
            if (sp_attr & 0x2) {
                SPCMD(dl++, 0xB9000002, 0x00000000);
            }
        }
        if (sp->attr & 0x80) {
            if (!(sp_attr & 0x80)) {
                SPCMD(dl++, 0xBA000C02, 0x00003000);
            }
        } else {
            if (sp_attr & 0x80) {
                SPCMD(dl++, 0xBA000C02, 0x00002000);
            }
        }
    }
    attr = sp->attr;
    sp_attr = attr;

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
                drawbitmap(&dl, sp, bm, ulx, uly, lrx, lry, ss, tt, dsdx, dtdy);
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
        if (x0 < scissor_xmax && y0 < scissor_ymax && x1 >= scissor_xmin && y1 >= scissor_ymin) {
            if (x0 < scissor_xmin) {
                x0 = scissor_xmin;
            }
            if (x1 >= scissor_xmax) {
                x1 = scissor_xmax - 1;
            }
            if (y0 < scissor_ymin) {
                y0 = scissor_ymin;
            }
            if (y1 >= scissor_ymax) {
                y1 = scissor_ymax - 1;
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
    assert((dl - dl_head) < sp->ndisplist);
    sp->rsp_dl_next = dl;
    return dl_start;
}
