/* spDraw (vram 0x801CD578), 654/813 LCS-aligned at exact length 813. Not
 * admissible: the contract is byte-for-byte or nothing. Score it the way the
 * TU is built, or the number is noise -- this reads 32/813 without --sdk.
 * UPDATED 2026-10-30 from the sp/sprite.c clone analysis (both clones spell
 * spDraw with THREE pointer locals -- gl, ogl, dl_start -- and the libreultra
 * file's line 715 IS the `assert((gl - ogl) < s->ndisplist)` line, exactly the
 * ROM's 0x2CB, so the clone is this function's genealogical source; the game's
 * own variant differs, since the two-extra-pointer spelling scores 625 here and
 * +2 long, while the single-pointer form with the `dl_start = dl` assignment
 * MOVED BEFORE `bm/ex/ey` (the clone's statement order) scores 654. The dead
 * `dl_head` declaration the old file carried is gone. The remaining 159 words
 * stay what the old header diagnosed: pure register selection, driven by the
 * entry pointer's home (register here vs the ROM's stack slot 0x3C written at
 * 0x801CD600 ~35 insns in, read once at 0x801CE1AC by the assert) -- the clone's
 * full local set and order (i,x,y,sx,sy,b,gl,ogl,dl_start,isx,isy,tx,ty,tx2,
 * ty2,x2,y2,ftx,fty,fs,ft,ex,ey) is the untried faithful text; adapting it to
 * raw SPCMD words is the open job. Clone: ../libreultra/
 * src/sp/sprite.c lines 392-719 (ultralib's sp/sprite.c is the same lineage).
 *
 *     SEGSCORE=1 SDK=1 AS_OPT=-O2 bash tools/try_match.sh \
 *         notes/nearmiss/spDraw_652of813.c func_801CD578 '-O2 -G0'
 *
 * (try_match.sh takes the vram out of the symbol name, so it has to be passed
 * the func_ spelling even though the function is now called spDraw.)
 *
 * WHAT IS NOW KNOWN, AND ONE THING THAT WAS RECORDED WRONG.
 *
 * 1. The Sprite reference profile is EXACTLY RIGHT. An earlier note read the
 *    register ranking as implying the original makes about 13 fewer references
 *    to the Sprite * than this candidate does. It does not. Counting every
 *    load and store through the Sprite base register, the ROM and this
 *    candidate agree on all 26 distinct field offsets and on the count at
 *    every single one -- 15 at +0x14, 10 at +0x30, 4 at +0x02, 4 at +0x1B,
 *    2 at each of ten more, 1 at each of twelve more, 65 in total, identical.
 *    So the Sprite usage is not where the difference is, and no amount of
 *    hoisting sp->attr or sp->bmfmt into locals will help -- that would move
 *    the census AWAY from the ROM. Whatever outranks the Sprite * for $s0 is
 *    a different pseudo.
 *
 * 2. The "entry display-list pointer in two homes" is one spill, and the
 *    frame says exactly where. Both frames are 0x98. Both use 0x10-0x28 as
 *    the outgoing argument area for the drawbitmap call, 0x30 as the
 *    address-taken home of dl (the only `addiu $a0, $sp, N` in the function
 *    is `$sp, 0x30` at 0x801CDE78, feeding drawbitmap), 0x40/0x44/0x48/0x4C
 *    as one-shot spills around that call, 0x50 as the one-shot spill around
 *    the __assert call, and 0x58 upwards for the callee-saved registers.
 *    The ONLY difference in the whole frame is 0x3C: the ROM writes dl_start
 *    there at 0x801CD600 and reads it back once at 0x801CE1AC, and this
 *    candidate never uses the slot at all because it keeps dl_start in a
 *    register for its whole live range.
 *
 *    That is a pressure difference, not a spelling difference: the ROM is one
 *    live value short of registers across the tile loop and this candidate is
 *    not. So the original has one more variable live across the loop than
 *    this does -- and that same extra pseudo is what takes $s0 ahead of the
 *    Sprite *, which is the whole of the $s0/$s1 swap that misaligns the
 *    function from its second instruction onward. Find that one variable and
 *    both recorded problems go at once.
 *
 * 3. #line 715 is confirmed from the ROM: `addiu $a2, $zero, 0x2CB` at
 *    0x801CE1C4, the third argument of the only __assert call in the object.
 *    0x2CB = 715.
 *
 * 4. The rodata-ownership recipe in glover.yaml is still needed. Compiled the
 *    way the TU is built (-O2 -G0, --sdk, as -march=mips2 -G 0) this file
 *    emits exactly 13 bytes of .rodata and no float pool at all: 4 for "EX\0"
 *    rounded up and 9 for "sprite.c\0". li.s expanding inline settles the
 *    question the yaml comment left open -- there is no pool to own -- but 13
 *    bytes still falls three short of the 16-byte run at 0xD660..0xD670, so
 *    the three padding bytes still have to come from somewhere and the recipe
 *    beside the subsegment stands as written.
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
    dl_start = dl;
    bm = sp->bitmap;
    ex = 0;
    ey = 0;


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
    assert((dl - dl_start) < sp->ndisplist);
    sp->rsp_dl_next = dl;
    return dl_start;
}
