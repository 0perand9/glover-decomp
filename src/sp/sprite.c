/* sp/sprite.c -- the N64 SDK's display-list sprite library, vram
 * 0x801CC0D0-0x801CE2E4.
 *
 * The object names itself: spDraw hands the pair ("EX", "sprite.c") and a
 * line number to the assert handler at __assert, which is the IRIX assert()
 * macro
 *
 *     #define assert(EX) ((EX) ? (void)0 : __assert("EX", __FILE__, __LINE__))
 *
 * quoting its own parameter name rather than stringifying the argument. Every
 * object in this part of .text carries the same "EX\0\0<file>.c\0" pair at the
 * head of its rodata run, which is how these library objects can be told apart
 * at all -- the $Revision rcsid stamps stop at ROM 0xCF40 and there are no SN
 * object-record seams anywhere in this 96 KB of text.
 *
 * The line number in the one surviving assert is 0x2CB = 715, from the
 * `addiu $a2, $zero, 0x2CB` at 0x801CE1C4, so the file was at least that long;
 * this object holds only its last eight functions.
 *
 * WHERE THE NAMES COME FROM. A linked ROM carries no symbol table, so every
 * identifier below is a claim. The claims are the sprite library's published
 * interface, cross-checked against decompals/ultralib, which is a matching
 * decompilation of this same library at SDK 2.0I-2.0L. Each one is then
 * confirmed against what this ROM's code actually does -- see the note above
 * each function. Nothing is named by size or by position alone.
 *
 * GLOVER'S SDK IS OLDER THAN THE REFERENCE, and this file dates it. By 2.0I
 * the sprite library is seven functions in sprite.c -- spSetZ, spMove,
 * spScissor, drawbitmap, spInit, spDraw, spFinish -- with spSetAttribute
 * living in its own one-function file, setattribute.c. Here spSetAttribute is
 * still the first function of sprite.c, ahead of spSetZ and inside the same
 * object: there is no alignment pad between it and spSetZ, and the only pad
 * in the neighbourhood is the single word at 0x801CC0CC that ends the
 * preceding object. So the eighth function is not a helper this version has
 * and the reference lacks; it is one function's worth of a split that had not
 * happened yet. The rest of that split HAD: spColor (0x801CC010),
 * spClearAttribute (0x801CC030) and spScale (0x801CC050) are already three
 * separate one-function objects immediately below this one, each padded out
 * to its own 16-byte boundary, exactly as color.c, clearattribute.c and
 * spscale.c are in 2.0I.
 *
 * Glover linked an assert-ENABLED build, so spDraw's assert is really there
 * where the reference decompiled a build with it compiled out.
 *
 * STILL SPELLED AS RAW COMMAND WORDS. Every display-list command below is the
 * literal pair of words read off the ROM, annotated with the command byte it
 * carries, rather than the g* macro call the original must have used. The
 * macros leave no trace in a linked ROM -- only the words they produced -- so
 * recovering the spelling means reconstructing gbi.h first. See PR/gbi.h.
 */
#include <PR/gbi.h>
#include <PR/sp.h>
#include <assert.h>

/* File-scope state. All six are static in the original: nothing outside this
 * object's text touches any of them, which is how the object's boundaries
 * were closed in the first place -- the four scissor bounds are referenced
 * from 38 sites between 0x801CC0F4 and 0x801CE038 and nowhere else, and the
 * two caches from 12 sites between 0x801CC2B8 and 0x801CE2A4 and nowhere
 * else. They are declared extern here only because their storage still lives
 * in the raw .data and .bss segments; carving those is a separate job.
 *
 * Both the .bss order (xmax, ymax, xmin, ymin) and the .data order
 * (prev_bmbuf then sp_attr) are the declaration order the reference uses,
 * which is independent corroboration of the names.
 *
 * prev_bmbuf caches the last bitmap loaded into TMEM so that a repeat can
 * skip the load; spDraw clears it on entry. sp_attr caches the attribute
 * word the emitted RDP state currently reflects, so that spDraw only emits
 * the state that actually changed and spFinish knows what to put back. */
extern s32 scissor_xmax;    /* 0x802AD620 */
extern s32 scissor_ymax;    /* 0x802AD624 */
extern s32 scissor_xmin;    /* 0x802AD628 */
extern s32 scissor_ymin;    /* 0x802AD62C */
extern void *prev_bmbuf;    /* 0x801F46E0 */
extern u16 sp_attr;         /* 0x801F46E4 */

/* Append one command and step the packet pointer -- the shape every gbi macro
 * expands to. A stand-in for the macros themselves; see the file header. */
#define SPCMD(pkt, hi, lo)         \
{                                  \
    Gfx *_g = (Gfx *)(pkt);        \
    _g->w0 = (u32)(hi);            \
    _g->w1 = (u32)(lo);            \
}

/* GPACK_RGBA5551 as gbi.h defines it, inlined so the fill-colour arithmetic
 * (sll/andi chains in the b == NULL path) is spelled exactly once. */
#define GPACK_RGBA5551(r, g, b, a) ((((r) << 8) & 0xF800) | (((g) << 3) & 0x7C0) | (((b) >> 2) & 0x3E) | ((a) & 0x1))

/* spSetAttribute / spSetZ / spMove are the accessors the library exports for
 * the three Sprite fields a caller changes most often. spSetAttribute is
 * named from the far end rather than from its body: spScale at 0x801CC050,
 * whose documented job is to set SP_SCALE when either scale differs from 1.0
 * and clear it when neither does, calls func_801CC030 with 0x10 on the
 * "both are 1.0" arm and this function with 0x10 on the other. func_801CC030
 * is `attr &= ~x` and this is `attr |= x`, so the pair is
 * spClearAttribute/spSetAttribute and this is the setter. */
void spSetAttribute(Sprite *sp, s32 attr) {
    sp->attr |= attr;
}

void spSetZ(Sprite *sp, s32 z) {
    sp->zdepth = z;
}

void spMove(Sprite *sp, s32 x, s32 y) {
    sp->x = x;
    sp->y = y;
}

/* The clipping window drawbitmap rejects and clamps against. The argument
 * order is fixed by the ROM and matches the published one: the first argument
 * lands in the same word drawbitmap uses as the low x bound and spInit resets
 * to 0, the second in the one used as the high x bound and reset to 320. */
void spScissor(s32 xmin, s32 xmax, s32 ymin, s32 ymax) {
    scissor_xmin = xmin;
    scissor_ymin = ymin;
    scissor_xmax = xmax;
    scissor_ymax = ymax;
}

/* Renders one Bitmap of a sprite into the caller's display list: rejects it
 * against the scissor window, clamps it to the window while compensating the
 * texture coordinates, loads the texel data into TMEM unless prev_bmbuf says
 * it is already there, and emits the texture rectangle.
 *
 * static in the original -- spDraw is its only caller anywhere in the ROM,
 * and it is the one function here with no sp* name, i.e. not part of the
 * published interface. Still assembly; the eleven arguments are confirmed
 * from both ends, the first four in $a0-$a3 and the rest at 0x88..0xA0($sp)
 * off a 0x78 frame, which is exactly what spDraw stores at its 0x10..0x28.
 *
 * Two things about it are now settled rather than guessed, and both are in
 * notes/nearmiss/drawbitmap_NOTES.md. The sixteen bytes at the bottom of its
 * frame are ONE bit-field struct, not four scalars -- the layout there
 * reproduces 0x801CD21C-0x801CD2B0 instruction for instruction, including the
 * sb for the 8-bit command field and the single read-modify-write that gcc
 * merges two adjacent field writes into. And the four callee-saved registers
 * $s4-$s7, each written once with zero and never read anywhere in the 1194
 * instructions, are NOT plain s32 locals threaded through the tile macro:
 * that spelling was compiled and gcc deletes all four. */
#pragma GLOBAL_ASM("asm/nonmatchings/sp/sprite/drawbitmap.s")

/* Opens a sprite sequence in the caller's display list: resets the clipping
 * window to the whole screen and the cached attribute state, then appends the
 * eleven RDP setup commands every sprite in the sequence relies on -- pipe
 * sync, one-cycle mode, the identity texture scale with tile 0 enabled, and
 * eight further render-state words ending in the sprite render mode.
 *
 * Named from the reset: 320x240 is the full screen, and no other function in
 * this object writes the scissor bounds except spScissor, which takes them
 * from its caller. Its own caller in the game, func_80145680.c's text
 * renderer, calls it once ahead of a run of spDraw calls and spFinish once
 * after, which is the documented spInit/spDraw/spFinish sequence. */
void spInit(Gfx **glistp) {
    Gfx *dl = *glistp;

    scissor_xmax = 320;
    scissor_ymax = 240;
    sp_attr = 0;
    scissor_xmin = 0;
    scissor_ymin = 0;

    SPCMD(dl++, 0xE7000000, 0x00000000);  /* pipe sync                      */
    SPCMD(dl++, 0xBA001402, 0x00000000);  /* cycle type = 1 cycle           */
    SPCMD(dl++, 0xBB000001, 0x80008000);  /* texture on, scale 1.0, tile 0  */
    SPCMD(dl++, 0xB9000002, 0x00000000);  /* alpha compare off              */
    SPCMD(dl++, 0xBA001301, 0x00000000);  /* texture persp off              */
    SPCMD(dl++, 0xBA000C02, 0x00002000);  /* texture filter                 */
    SPCMD(dl++, 0xBA000903, 0x00000C00);  /* texture convert                */
    SPCMD(dl++, 0xBA001102, 0x00000000);  /* texture detail                 */
    SPCMD(dl++, 0xBA001001, 0x00000000);  /* texture LOD off                */
    SPCMD(dl++, 0xBA000E02, 0x00000000);  /* texture LUT off                */
    SPCMD(dl++, 0xB900031D, 0x0F0A7008);  /* render mode                    */

    *glistp = dl;
}

/* spDraw (vram 0x801CD578) -- *** FULL MATCH: 813/813 words, built length 813,
 * all three segments 592/592 + 202/202 + 19/19, "FULL MATCH (modulo relocs)" ***
 *
 * Score it exactly the way the TU is built (sprite.c: cc1 -O2 -G0, gas -O2,
 * SDK assembler mode), inside the toolchain shell:
 *
 *     nix-shell shell.nix --run "SDK=1 AS_OPT=-O2 SEGSCORE=1 bash \
 *         tools/try_match.sh <this file> func_801CD578 '-O2 -G0'"
 *
 * (try_match.sh derives the vram from the symbol, so pass the func_ spelling.)
 * The only words not compared bit-for-bit are relocated ones (lui/%lo pairs of
 * prev_bmbuf, sp_attr, scissor_*, the "EX"/"sprite.c" assert strings, and the
 * jal targets of drawbitmap / __assert); their opcodes and registers DO match,
 * and the link fills the addresses -- `make verify` is the final authority.
 *
 * ---------------------------------------------------------------------------
 * HOW THIS CLOSED THE 4-WORD GAP OF CANDIDATE "D" (724/813 @ 809)
 * ---------------------------------------------------------------------------
 * The front of this function (everything up to the `if (b != NULL)` block) is
 * D's text verbatim plus the third pointer `ogl`. The bitmap block is NOT D's
 * restructured text any more: it is the libreultra source
 * (../libreultra/src/sp/sprite.c lines 541-649)
 * transcribed statement for statement, with the original VARIABLE SET:
 * x, y, x2, y2 (texel-space row/column positions) as their own s32 locals
 * alongside tx, ty, tx2, ty2 (screen positions), the float `x = 0.0F;
 * y = 0.0F;` initialisers, the block-scope `int bh`, and the original
 * `for (i = 0; (i < n) && (b->width > 0); i++, b++)` loop header.
 *
 * Why that was the lever, and why the earlier conclusion "the 3-pointer
 * spellings all converge to 694@811, so it is pressure not spelling" was only
 * half right: it IS pressure -- but the missing pressure was never at the
 * entry. D (and the C/V2-V5 three-pointer grafts onto D) folded x2/y2 into
 * the expressions that consume them (`(ty + bm->actualHeight) * scaley`,
 * `(tx + bm->width) * scalex`). In the ROM those sums are separate pseudos
 * that live across basic blocks: truth `addu $t3,$s4,$a0` (y2 = y +
 * bmheight) sits in a beqz delay slot at 0x801CDCBC and is consumed after the
 * join; `addu $t4,$s3,$v0` (x2 = x + b->width) likewise. Global allocation
 * therefore hands $t3/$t4 to y2/x2 and pushes ex/ey/isx/dl_start up to
 * $t5/$t6/$t7/$t8 -- exactly the entry-cluster registers D/C got wrong
 * (C had $t3/$t4/$t5/$t7). With the register numbering right, the entry
 * cluster 0x801CD5E0-0x801CD600 (lw $fp / addu $t5 / lw $t8,0x30 / addu $t6 /
 * slot `sw $t8,0x3C`) and the 0x40..0x50 caller-save block both fall out with
 * no statement-order games at all. Gap inventory items (a)-(d) of the 724
 * header are ALL closed by this one change:
 *   (a) entry cluster four stores + delay-slot sw $t8,0x3C   -> matched
 *   (b) iterator `lw $v0,0($s5)` / `addiu $s5,$s5,0x10`        -> matched
 *   (c) `addiu $s7,$s7,1` before the +0x10 step                -> matched
 *   (d) (bmfmt != 1) as lbu/xori/sltu/subu                     -> matched
 *       (gcc's jump.c if-converts the original `if ((attr & SP_FASTCOPY)
 *       && (bmfmt != YUV)) ty2--;` inner test into the scc form; no manual
 *       `-= (bmfmt != 1)` spelling is needed or used.)
 *
 * ABLATION GRID (each row = this file with one change; built len / LCS):
 *   this file (F1)                                   813 / 813  FULL MATCH
 *   A1 drop ogl, assert on (gl - dl_start)           811 / 768  (third pointer
 *        is required: ogl is the stack-homed pseudo in slot 0x3C that the
 *        assert guard reloads at 0x801CE1AC `lw $t9,0x3C($sp)`, while
 *        dl_start is the $t8 pseudo returned at 0x801CE1E8 and caller-saved
 *        in 0x50 around both calls -- two pseudos, two homes)
 *   A2 `x = 0; y = 0;` instead of 0.0F               813 / 813  (inert: cc1
 *        folds (int)0.0F to 0 before RTL; the float spelling is kept only
 *        because it is the lineage text)
 *   A3 loop as `for(i<n)` + `if (width<=0) break` + b++ at tail
 *                                                    813 / 812  (the &&/comma
 *        header is the ROM's: it decides where the i++/b++ step lands)
 *   A4 `ogl = gl;` before `dl_start = gl;`           813 / 813  (inert)
 *   A5 `bh` at function scope instead of block       813 / 813  (inert)
 *   A6 inline y2 in the wrap (no `y2 = y + bmheight`) 813 / 808 (the separate
 *        y2 pseudo is load-bearing -- this is the pressure lever)
 * So the load-bearing facts are: three pointers (gl/ogl/dl_start), separate
 * x2/y2 pseudos, and the original loop header. A2/A4/A5 show the remaining
 * spellings are free; the lineage spelling is kept for them.
 *
 * ERRATUM to the 724 header item 7: the rsp_dl_next store at 0x801CE1EC is
 * `sw $v1,0x3C($s1)` (word 0xAE23003C), NOT a halfword `sh` -- Sprite.rsp_dl_next
 * is the plain Gfx* at 0x3C that include/PR/sp.h already declares.
 *
 * Settled facts carried over from the 724 header (still true): sp region = ONE
 * monolith src/sp/sprite.c; frame 0x98 with 15 callee saves incl $fp and
 * $f20/$f22/$f24; gl is the only address-taken local (slot 0x30, passed as
 * &gl to drawbitmap at 0x801CDE78); assert line 0x2CB = 715 via #line; the
 * guard is (gl - ogl) as Gfx* difference = subu + sra 3; ndisplist at +0x2A.
 */
Gfx *spDraw(Sprite *sp) {
    /* DECLARATION SET = libreultra's, one-for-one. Order of declaration does
     * not affect gcc 2.7 allocation (pseudo numbers follow first use), but the
     * SET does: every name below is a distinct pseudo, and the ROM's register
     * map ($s3 = x, $s4 = y, $t3 = y2, $t4 = x2, $t5 = ex, $t6 = ey,
     * $t7 = isx, $t2 = isy, $t8 = dl_start, $s7 = i, $fp = b, $s5 = &b->buf
     * induction variable) only comes out when all of them exist. */
    s32 i;
    s32 x, y;           /* texel-space column/row origin of the current tile */
    f32 sx, sy;         /* scale ($f24/$f20 in the ROM)                      */
    Bitmap *b;          /* tile iterator, $fp                                */
    Gfx *gl;            /* address-taken (passed as &gl): lives in 0x30(sp)  */
    Gfx *ogl;           /* assert base: spilled pseudo homed in 0x3C(sp)     */
    Gfx *dl_start;      /* return value: $t8, caller-saved to 0x50(sp)       */
    s32 isx, isy;       /* 1/scale in 6.10 fixed point                       */
    s32 tx, ty;         /* screen-space upper-left of the tile               */
    s32 tx2, ty2;       /* screen-space lower-right                          */
    s32 x2, y2;         /* LOAD-BEARING separate pseudos (ablation A6): they
                         * occupy $t4/$t3 across blocks and push ex/ey/isx/
                         * dl_start up to $t5..$t8, fixing the entry cluster */
    f32 ftx, fty;       /* unrounded screen position                         */
    s32 fs, ft;         /* texture s/t sub-texel offsets                     */
    s32 ex, ey;         /* accumulated per-tile expansion                    */
    u16 attr;           /* one lhu of sp->attr reused for sp_attr and SP_Z   */

    /* SP_HIDDEN (0x4): truth 0x801CD5B4-C0 `lhu / andi 4 / bnez epilogue`
     * with `addu $v0,$zero,$zero` (the NULL return) in the delay slot. */
    if (sp->attr & 0x4) {
        return NULL;
    }

    prev_bmbuf = NULL;
    /* gl starts at the resume point, else the buffer start. Because gl is
     * address-taken both arms store straight to 0x30(sp): truth 0x801CD5C4-DC
     * `lw 0x3C($s1) / bnez / sw 0x30 (slot) / lw 0x38($s1) / sw 0x30`. */
    gl = sp->rsp_dl_next;
    if (gl == NULL) {
        gl = sp->rsp_dl;
    }
    /* Both copies are taken from ONE reload of 0x30(sp): truth 0x801CD5F0
     * `lw $t8,0x30($sp)` (dl_start, kept in $t8) and the delay-slot store
     * 0x801CD600 `sw $t8,0x3C($sp)` (ogl's stack home -- ogl lost the
     * allocation fight, so reload homes it in memory). Order of these two
     * statements is inert (ablation A4); the lineage order is kept. */
    dl_start = gl;
    ogl = gl;
    b = sp->bitmap;     /* 0x801CD5E0 `lw $fp,0x34($s1)`                     */
    ex = 0;             /* 0x801CD5E4 `addu $t5,$zero,$zero`                 */
    ey = 0;             /* 0x801CD5F4 `addu $t6,$zero,$zero`                 */


    /* SP_EXTERN (0x400) handling, two independent ifs as in libreultra:
     * previous-extern forces every mode to look changed (nor = ~attr),
     * current-extern forces every mode to look unchanged. */
    if (sp_attr & 0x400) {
        sp_attr = ~sp->attr;
    }
    if (sp->attr & 0x400) {
        sp_attr = sp->attr;
    }

    /* Mode deltas. Each libreultra `if (A && !B) ... else if (!A && B)` pair
     * compiles to the nested if/else below (A tested once); the raw words are
     * the SDK's G_RM_XLU_SURF / SPRITE_SURF render modes, the 0xFF,0xFF,0xFF,1
     * blend colour + G_AC_THRESHOLD/G_AC_NONE, and G_TF_AVERAGE/G_TF_BILERP. */
    if (sp->attr != sp_attr) {
        if (sp->attr & 0x1) {
            if (!(sp_attr & 0x1)) {
                SPCMD(gl++, 0xB900031D, 0x00504240);
            }
        } else {
            if (sp_attr & 0x1) {
                SPCMD(gl++, 0xB900031D, 0x0F0A7008);
            }
        }
        if (sp->attr & 0x2) {
            if (!(sp_attr & 0x2)) {
                SPCMD(gl++, 0xF9000000, 0xFFFFFF01);
                SPCMD(gl++, 0xB9000002, 0x00000001);
            }
        } else {
            if (sp_attr & 0x2) {
                SPCMD(gl++, 0xB9000002, 0x00000000);
            }
        }
        if (sp->attr & 0x80) {
            if (!(sp_attr & 0x80)) {
                SPCMD(gl++, 0xBA000C02, 0x00003000);
            }
        } else {
            if (sp_attr & 0x80) {
                SPCMD(gl++, 0xBA000C02, 0x00002000);
            }
        }
    }
    /* `sp_attr = s->attr; if (sp_attr & SP_Z)`: one lhu feeds both the sh to
     * sp_attr and the andi 8 test, so the value is held in a local rather
     * than re-read from the global (as banked in D, unchanged here). */
    attr = sp->attr;
    sp_attr = attr;

    if (attr & 0x8) {
        SPCMD(gl++, 0xEE000000, (sp->zdepth & 0xFFFF) << 16);   /* PrimDepth */
    }

    SPCMD(gl++, 0xFA000000,                                       /* PrimColor */
          (sp->red << 24) | (sp->green << 16) | (sp->blue << 8) | sp->alpha);

    /* Combine mode: IA/I formats vs the rest; both alpha==255 arms are the
     * same MODULATEIDECALA_PRIM words, kept duplicated as the ROM keeps them. */
    if (sp->bmfmt == 3 || sp->bmfmt == 4) {
        if (sp->alpha == 0xFF) {
            SPCMD(gl++, 0xFC11FE23, 0xFFFFF3F9);
        } else {
            SPCMD(gl++, 0xFC119623, 0xFF2FFFFF);
        }
    } else {
        if (sp->alpha == 0xFF) {
            SPCMD(gl++, 0xFC11FE23, 0xFFFFF3F9);
        } else {
            SPCMD(gl++, 0xFC119623, 0xFF2FFFFF);
        }
    }

    /* CI format: TextureLUT RGBA16 + gDPLoadTLUT expansion + LoadSync. */
    if (sp->bmfmt == 2) {
        SPCMD(gl++, 0xBA000E02, 0x00008000);
        SPCMD(gl++, 0xFD100000, sp->LUT);
        SPCMD(gl++, 0xE8000000, 0x00000000);
        SPCMD(gl++, 0xF5000000 | ((sp->startTLUT + 256) & 0x1FF), 0x07000000);
        SPCMD(gl++, 0xE6000000, 0x00000000);
        SPCMD(gl++, 0xF0000000, 0x07000000 | (((sp->nTLUT - 1) & 0x3FF) << 14));
        SPCMD(gl++, 0xE7000000, 0x00000000);
        SPCMD(gl++, 0xE6000000, 0x00000000);
    }

    /* YUV format (bmfmt 1): fast-copy vs 2-cycle convert setup. */
    if (sp->bmfmt == 1) {
        if (sp->attr & 0x20) {
            SPCMD(gl++, 0xBA000903, 0x00000000);
            SPCMD(gl++, 0xBA000C02, 0x00000000);
            SPCMD(gl++, 0xFC17FE2F, 0x77FCF87C);
            SPCMD(gl++, 0xEC15FD5D, 0x3B78E42A);
        } else {
            SPCMD(gl++, 0xBA001402, 0x00100000);
            SPCMD(gl++, 0xBA000C02, 0x00002000);
            SPCMD(gl++, 0xBA000903, 0x00000A00);
            SPCMD(gl++, 0xEC15FD5D, 0x3B78E42A);
            SPCMD(gl++, 0xFC27FFFF, 0x7FFD7E38);
        }
    }

    /* SP_SCALE (0x10). Two separate 1.0F stores as in libreultra; truth keeps
     * sx in $f24 (the `mov.s $f24,$f20` at 0x801CDA90 is the CSE'd copy). */
    if (sp->attr & 0x10) {
        sx = sp->scalex;
        sy = sp->scaley;
    } else {
        sx = 1.0f;
        sy = 1.0f;
    }
    /* (1<<10)/scale + 0.5 -> truth lui 0x4480 (1024.0f), two div.s, lui
     * 0x3F00 (0.5f), trunc.w.s into $t7 (isx) and $t2 (isy). */
    isx = (s32)(1024.0f / sx + 0.5f);
    isy = (s32)(1024.0f / sy + 0.5f);

    /* ---- bitmap path: libreultra lines 541-649, statement for statement ----
     * `beqz $fp` at 0x801CDACC enters the fill-rectangle path below. */
    if (b != NULL) {
        /* SP_FASTCOPY && !YUV -> G_CYC_COPY (0xBA001402 / 0x00200000). */
        if ((sp->attr & 0x20) && sp->bmfmt != 1) {
            SPCMD(gl++, 0xBA001402, 0x00200000);
        }
        /* The lineage's float initialisers. cc1 folds (int)0.0F to 0, so the
         * spelling is inert (ablation A2) -- kept as the source text. y lands
         * in $s4 (`addu $s4,$zero,$zero` 0x801CDB0C) and x in $s3 (delay
         * slot of the TEXSHIFT beqz, 0x801CDB94). */
        x = 0.0f;
        y = 0.0f;
        /* First row: fty/ty/ft exactly as the wrap does below but with the
         * 0.99999F constant (0x3F7FFF58 at 0x801CDB34) instead of 0.9999F. */
        fty = sp->y + y * sy;
        ty = (s32)(fty + 0.99999f);
        ft = (s32)(isy * (ty - fty));
        ft = (ft + 16) >> 5;
        if (sp->attr & 0x80) {          /* SP_TEXSHIFT: half texel */
            ft += 16;
        }
        if (sp->attr & 0x100) {         /* SP_FRACPOS: micro-positioning */
            ft += sp->frac_t;
        }
        /* y2 as its own statement: `lh $t3,0x2C($s1)` at 0x801CDBB0 is
         * y + bmheight with y == 0 (cse sees y == 0 and keeps the bare load,
         * but the pseudo identity -- $t3 -- is the one the wrap reuses). */
        y2 = y + sp->bmheight;
        ty2 = (s32)(sp->y + y2 * sy + 0.99999f);
        /* `if (A && B) ty2--` : jump.c turns the inner B test into the scc
         * subtract `lbu 0x30 / xori 1 / sltu $zero / subu` (0x801CDBE0-EC);
         * only the A test (andi 0x20 / beqz) stays a branch. */
        if ((sp->attr & 0x20) && sp->bmfmt != 1) {
            ty2--;
        }

        /* The original loop header, && plus comma step (ablation A3: the
         * break-in-body spelling costs one word). The first test compares
         * $s4 (y, which holds 0 there) against nbitmaps -- truth
         * 0x801CDBF4 `slt $v0,$s4,$v0` (observed; reproduced only by this
         * header + variable set, not by D's text, which folded it to a
         * blez) -- and `i = 0` ($s7) rides the
         * beqz delay slot. b++ is strength-reduced into the $s5 = &b->buf
         * induction pointer (`addiu $s5,$fp,8`, step `addiu $s5,$s5,0x10`
         * after `addiu $s7,$s7,1`). */
        for (i = 0; (i < sp->nbitmaps) && (b->width > 0); i++, b++) {
            /* Next tile would cross the sprite's right edge: wrap a row. */
            if ((x + b->width) > sp->width) {
                /* Block-scope as in the source (function scope is inert,
                 * ablation A5). Lands in $v1 via the bnez/delay-slot select
                 * at 0x801CDD18-24. */
                s32 bh;

                x = 0;                  /* `addu $s3,$zero,$zero` */
                fs = 0;                 /* dead store, deleted by flow */
                ex = 0;                 /* `addu $t5,$zero,$zero` */
                ey += sp->expy;         /* `lh 0x12 / addu $t6,$t6,$v0` */
                y += sp->bmheight;      /* `addu $s4,$s4,$a0` */
                y2 = y + sp->bmheight;  /* `addu $t3,$s4,$a0` in a beqz delay
                                         * slot (0x801CDCBC): the cross-block
                                         * y2 pseudo -- the pressure lever */
                fty = sp->y + y * sy;
                ty = (s32)(fty + 0.9999f);      /* 0x3F7FF972 in $f22 */
                ft = (s32)(isy * (ty - fty));
                ft = (ft + 16) >> 5;
                if (sp->attr & 0x80) {
                    ft += 16;
                }
                if (sp->attr & 0x100) {
                    ft += sp->frac_t;
                }
                ty2 = (s32)(sp->y + y2 * sy + 0.9999f);
                ty += ey;               /* `addu $s6,$s6,$t6` */
                ty2 += ey;              /* `addu $s0,$s0,$t6` (delay slot) */
                if ((sp->attr & 0x20) && sp->bmfmt != 1) {
                    ty2--;
                }
                if (b->actualHeight != 0) {     /* `lh $v0,0x4($s5)` = +0xC */
                    bh = b->actualHeight;
                } else {
                    bh = sp->bmheight;
                }
                if ((y + bh) > sp->height) {    /* can't wrap any more */
                    break;
                }
            }
            /* Column position; sx in $f24, 0.9999F in $f22. */
            ftx = sp->x + x * sx;
            tx = (s32)(ftx + 0.9999f);          /* $a3 (drawbitmap arg 4) */
            fs = (s32)(isx * (tx - ftx));       /* $t0 */
            fs = (fs + 16) >> 5;
            if (sp->attr & 0x80) {              /* compiles to a bnel here */
                fs += 16;
            }
            if (sp->attr & 0x100) {
                fs += sp->frac_s;
            }
            /* x2 as its own statement: `addu $t4,$s3,$v0` -- the second
             * cross-block pseudo of the pressure lever. */
            x2 = x + b->width;
            tx2 = (s32)(sp->x + x2 * sx + 0.9999f);     /* $t1 */
            if (b->actualHeight != 0) {
                y2 = y + b->actualHeight;       /* `addu $t3,$s4,$v1` (slot) */
                ty2 = (s32)(sp->y + y2 * sy + 0.9999f);
                ty2 += ey;
                if ((sp->attr & 0x20) && sp->bmfmt != 1) {
                    ty2--;
                }
            }
            tx += ex;
            tx2 += ex;
            if ((sp->attr & 0x20) && sp->bmfmt != 1) {
                tx2--;
            }
            /* Skip blank tiles. Around this call the ROM caller-saves
             * $t2/$t5/$t6/$t7 to 0x40..0x4C and $t8 (dl_start) to 0x50 --
             * this exact slot set is observed only with ogl present (A1
             * without ogl is 2 words short and shifts this block). */
            if (b->buf != NULL) {
                drawbitmap(&gl, sp, b, tx, ty, tx2, ty2, fs, ft, isx, isy);
            }
            x += b->width;
            ex += sp->expx;
        }

        if (sp->attr & 0x20) {                  /* back to G_CYC_1CYCLE */
            SPCMD(gl++, 0xBA001402, 0x00000000);
        }
        if (sp->bmfmt == 1) {                   /* YUV: 1CYCLE/BILERP/FILT */
            SPCMD(gl++, 0xBA001402, 0x00000000);
            SPCMD(gl++, 0xBA000C02, 0x00002000);
            SPCMD(gl++, 0xBA000903, 0x00000C00);
        }
    } else {
        /* No bitmaps: a solid fill rectangle in the sprite colour, clipped
         * to the scissor box (libreultra lines 651-689). Reuses x/y/x2/y2,
         * exactly as the source does -- these are the same pseudos. */
        s32 rgba;

        x = sp->x;
        y = sp->y;
        x2 = (s32)((f32)x + (f32)sp->width * sx - 1.0f);
        y2 = (s32)((f32)y + (f32)sp->height * sy - 1.0f);
        /* The source's two empty debug-print branches + final else collapse
         * to this single conjunction (same branch tree). */
        if (x < scissor_xmax && y < scissor_ymax && x2 >= scissor_xmin && y2 >= scissor_ymin) {
            if (x < scissor_xmin) {
                x = scissor_xmin;
            }
            if (x2 >= scissor_xmax) {
                x2 = scissor_xmax - 1;
            }
            if (y < scissor_ymin) {
                y = scissor_ymin;
            }
            if (y2 >= scissor_ymax) {
                y2 = scissor_ymax - 1;
            }
            rgba = GPACK_RGBA5551(sp->red, sp->green, sp->blue, sp->alpha >> 7);
            SPCMD(gl++, 0xBB000000, 0x80008000);        /* gSPTexture off */
            SPCMD(gl++, 0xBA001402, 0x00300000);        /* G_CYC_FILL */
            SPCMD(gl++, 0xF7000000, (rgba << 16) | rgba);  /* FillColor */
            SPCMD(gl++, 0xF6000000 | ((x2 & 0x3FF) << 14) | ((y2 & 0x3FF) << 2),
                        ((x & 0x3FF) << 14) | ((y & 0x3FF) << 2));  /* FillRect */
            SPCMD(gl++, 0xBA001402, 0x00000000);        /* G_CYC_1CYCLE */
            SPCMD(gl++, 0xBB000001, 0x80008000);        /* gSPTexture on */
        }
    }

    if (sp->bmfmt == 2) {                       /* TextureLUT NONE */
        SPCMD(gl++, 0xBA000E02, 0x00000000);
    }
    SPCMD(gl++, 0xB8000000, 0x00000000);        /* gSPEndDisplayList */

    /* 0x2CB = 715 is the ROM's assert line (truth 0x801CE1C4 `addiu $a2,
     * $zero,0x2CB`), and "sprite.c" its __FILE__ string. Guard = (gl - ogl)
     * reading ogl from its 0x3C home (`lw $t9,0x3C($sp)` 0x801CE1AC), Gfx*
     * difference as subu + sra 3, against lh 0x2A (ndisplist). */
#line 715 "sprite.c"
    assert((gl - ogl) < sp->ndisplist);
    /* `lw $v1,0x30 / addu $v0,$t8,$zero / sw $v1,0x3C($s1)` (0x801CE1E4-EC):
     * a full-word store -- rsp_dl_next is a Gfx*, not a u16. */
#line 718 "build/src/sp/sprite.stripped.c"
    sp->rsp_dl_next = gl;
    return dl_start;
}

/* Closes a sprite sequence: restores the identity texture scale, puts back
 * whichever of the two render-state words the sequence changed -- sp_attr
 * still holds the last sprite's attributes, so SP_TRANSPARENT means the
 * render mode needs restoring and SP_CUTOUT means the alpha compare does --
 * and ends the sub-list. */
void spFinish(Gfx **glistp) {
    Gfx *dl = *glistp;

    SPCMD(dl++, 0xBB000000, 0x80008000);  /* texture off                    */
    SPCMD(dl++, 0xFCFFFFFF, 0xFFFE793C);  /* combine mode = shade           */
    if (sp_attr & SP_TRANSPARENT) {
        SPCMD(dl++, 0xB900031D, 0x0F0A4000);  /* render mode back to opaque */
    }
    if (sp_attr & SP_CUTOUT) {
        SPCMD(dl++, 0xB9000002, 0x00000000);  /* alpha compare back off     */
    }
    SPCMD(dl++, 0xB8000000, 0x00000000);  /* end display list               */

    *glistp = dl;
}
