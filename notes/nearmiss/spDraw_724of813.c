/* spDraw (vram 0x801CD578) -- BEST CANDIDATE "D": 724/813 LCS-aligned, built
 * length 809 (4 SHORT -- not admissible yet: the contract is byte-for-byte or
 * nothing, and a -4-word object shifts everything above it; score it the way
 * the TU is built or the number is noise -- this reads 32/813 without --sdk):
 *
 *     SEGSCORE=1 SDK=1 AS_OPT=-O2 bash tools/try_match.sh \
 *         notes/nearmiss/spDraw_724of813.c func_801CD578 '-O2 -G0'
 *
 * (try_match.sh takes the vram from the symbol name, so it must be passed the
 * func_ spelling even though the function is now named spDraw.)
 *
 * WHAT D CHANGES, AND WHY EACH PIECE IS PROVABLY THE ROM'S SHAPE.
 *
 * 1. SINGLE-POINTER ENTRY (the structure the 654 file already carried) --
 *    `dl = sp->rsp_dl_next; if (dl == NULL) dl = sp->rsp_dl; dl_start = dl;`
 *    with the dl_start assignment BEFORE `bm/ex/ey`. It now also resolves the
 *    $s0/$s1 flip that poisoned every earlier candidate: with D, Sprite* sits
 *    in $s1 exactly as the ROM does -- prologue lines 0x801CD57C `sw $s1,0x5C`
 *    and 0x801CD580 `addu $s1,$a0,$zero` byte-match. Cause (confirmed law):
 *    an extra loop-live pseudo was driving the register flip; a THIRD pointer
 *    local grafted on was never the answer (the three-pointer graft family
 *    scores 625 at +2 long; D reaches 724 with the split form, no extra var).
 *
 * 2. THE SPLIT-STATEMENT WRAP (+70 words, the single biggest lever found):
 *    `lry = (s32)(...ty + sp->bmheight...); lry += ey; if (sp->attr & 0x20)
 *    { lry--; }` -- the clone's split shape -- beats the fused
 *    `lry = (...) + ey; lry -= (sp->bmfmt != 1)`. Dose matters: moving the
 *    same split into the loop body too (variants E/E2) COSTS 3 LCS and 2 more
 *    length words, so wrap-split-only is exactly right (D2/D3/E/E2 all land
 *    715-721, none beat D).
 *
 * 3. THE REMAINING 4 SHORT WORDS ARE LOCALIZED to the entry cluster: ROM
 *    0x801CD5E0-0x801CD600 holds FOUR stores -- `lw $fp,0x34($s1)` (iterator
 *    load), `addu $t5,$zero,?` (ex), `lw $t8,0x30(sp)` (dl_start),
 *    `addu $t6,$zero,?` (ey) -- and then the slot-store `sw $t8,0x3C(sp)` IN
 *    A BRANCH DELAY SLOT. D emits only three: it has no 0x3C home at all, and
 *    its ey-zeroing sits in the first beqz's slot (0x801CD5FC) instead of
 *    0x801CD5F4. Other spill facts D already matches 1:1: the dl_start spill
 *    around the assert is `lw/sw $t7,0x50(sp)` around the jal at
 *    0x801CE1D8-801CE1E0 (D's twin at 0x801CDEB0/4->8 already aligns).
 *    The pointer-structure decode that the old 654 header carried stands:
 *    gl = address-taken local in slot 0x30(sp) for the whole function (the
 *    only addiu $a0,$sp,N is $sp,0x30 feeding drawbitmap at 0x801CDE78);
 *    dl_start in $t8 loaded once from 0x30 and alive to the end; ogl = slot
 *    0x3C read once at 0x801CE1AC by `subu $v0,$v0,$t9` + `sra $v0,$v0,3`
 *    (Gfx-pointer divided by 8 -- keep `gl - ogl` in do_switch) +
 *    `lh $v1,0x2A($s1)` (ndisplist IS Sprite+0x2A) + slt + the bnez that
 *    skips the assert. ex/ey in $t5/$t6, frame 0x98, 15 callee-saves incl $fp.
 *
 * 4. ONE NOTCH BELOW, the same two-register family persists: the ROM walks
 *    the iterator with `addiu $s5,$s5,0x10` (0x801DE... DED0) and its
 *    2nd-deref base is `lw $v0,0($s5)` at 0x8014DE70-family shape; D keeps
 *    both in $s4. Also banked, the exact call-cluster shape: the
 *    `(bmfmt != 1)` term compiles as `lbu $v0,0x30($s1) / xori $v0,1 /
 *    sltu $v0,$zero,$v0 / subu $t1,$t1,$v0` -- raw-word, no boolify.
 *
 * 5. THE $gp/0x4A0 MODEL IS DEAD (settled 2026-10-30 by direct reads): BOTH
 *    asm/nonmatchings/sp/sprite/drawbitmap.s AND the loader truth
 *    asm/nonmatchings/code_80180A80/func_80180B78.s (1159 lines) contain ZERO
 *    occurrences of $gp and of 0x4A0 -- the "$gp = per-sprite object, 0x4A0
 *    self-reference" model was an analysis artefact of neither function. The
 *    sp region is genuinely TWO units (drawbitmap.s 1194 + spDraw.s 813) both
 *    inside the one monolith src/sp/sprite.c, and keeping the monolith is the
 *    fork's explicit plumbing recommendation (per-object Makefile lines
 *    387/400/401 already correct: -O2 -G0 -quiet cc1, as -O2, --sdk; a 5/6-unit
 *    split adds plumbing with zero score upside until both units land). The
 *    func_80180B78 candidate (852/946, LENGTH-EXACT, lives in code_80180A80.c
 *    pragma) is the debug/free-camera updater -- cycle selector over the
 *    D_802904D4 circular list + two camera-follow blocks + one-line key
 *    handlers -- not the per-sprite loader; its 94-word residual needs the
 *    per-seg pass.
 *
 * 6. FOLLOW-UP PASS (2026-10-30) closed the spelling question: EVERY
 *    three-pointer variant (V2/V3/V4 ≡ C/D2: any assignment order, chained
 *    `ogl = dl_start = dl` stores, init-statement removal) converges to the
 *    SAME 694@811 -- the third pointer's effect is register PRESSURE, not
 *    spelling, exactly the pattern that fixed 14D66C's flips. D (two-pointer +
 *    split-wrap) stays best. The nop-count law does NOT transfer to spDraw:
 *    truth and D both carry exactly 49 nops -- the -4 is pure content.
 * 7. TAIL FULLY DECODED (E190-E1F0, verbatim): E190 `sw $v0,0x4($a0)` (the
 *    second SPCMD pair's tail), E194 `lw $a0,0x30(sp)` reloads gl for the
 *    assert; E198/9C/A0 `lui $v1,0xB800 / addiu $v0,$a0,8 / sw $v0,0x30(sp)`
 *    = gl++ per the SPCMD(gSPEndDisplayList=0xB8000000,0) at E1A4/1A6
 *    (sw $v1,0($a0) + sw $zero,4($a0) -- two-word SPCMD confirmed);
 *    E1AC-E1C0 the guard (lw 0x3C / lh 0x2A / subu / sra 3 / slt / bnez);
 *    E1C4 addiu ,0x2CB (=715, the assert line); E1D8 jal __assert with the
 *    SECOND spill pair (sw $t8,0x50 in its delay slot, lw at the join E1E0);
 *    E1E4/1E8 return path (lw $v1,0x30; addu $v0,$t8,$zero); and CRITICALLY
 *    E1EC `sh $v1,0x3C($s1)` -- sp->rsp_dl_next = dl is a HALFWORD store:
 *    the game's Sprite types rsp_dl_next as u16 (at 0x3C!), or the sw lives
 *    elsewhere as a split write. Epilogue from E1F0 (lw $ra,0x7C).
 *    Remaining D-gap inventory: entry-cluster -1 (truth's ey-zero `addu
 *    $t6,zero,zero` sits at CD5F4, the slot-store sw $t8,0x3C at CD600 -- D
 *    emits only ey, at CD5FC); iterator flip (`lw $v0,0($s5)` DE70 + `addiu
 *    $s5,$s5,0x10` DED0 vs D's $s4-for-both); `addiu $s7,$s7,1` BEFORE the
 *    iterator's +0x10 in truth, after D's addiu $fp.
 * Clone genealogy stands: ../libreultra src/sp/sprite.c
 * lines 392-719 IS this function's source lineage (its line 715 is the ROM's
 * assert line 0x2CB); D is that text adapted to raw SPCMD words end to end.
 * All prior superseded variants (SD1/SD3/SD4 twohomes family) live on only in
 * git history. Fork artifacts: scratchpad ws/spDraw_D.c (this file), _C.c,
 * _D2/_D3/_E/_E2.c (ruled out), spDraw_BASE.out / spDraw_D.out (full diffs).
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
                lry = (s32)((f32)sp->y + (f32)(ty + sp->bmheight) * scaley + 0.9999f);
                lry += ey;
                if (sp->attr & 0x20) {
                    lry--;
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
