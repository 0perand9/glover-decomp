/* gu/mtxcatl.c -- the fixed-point wrappers around gu/mtxcatf.c, vram
 * 0x801C5710-0x801C5810. Two functions, no pad between them, one object.
 *
 * Both are pure call sequences and that is what names them. guMtxCatL
 * (0x801C5710) converts both operands with guMtxL2F, calls guMtxCatF and
 * converts the result back with guMtxF2L; its 0xE0 frame holds three 0x40-byte
 * matrices at 0x10, 0x50 and 0x90, which is the -O2 rule that BLK locals take
 * their slots in declaration order. guMtxXFML (0x801C5784) converts one
 * matrix and forwards the point to guMtxXFMF, carrying x/y/z across the call
 * in $f20/$f22/$f24.
 *
 * Boundaries. Below: the 8-byte pad at 0x801C5708, a proof. Above: flush on
 * 0x801C5810, where gu/perspective.c begins -- a flush bet, corroborated by
 * the reference file grouping exactly this pair and by perspective.c's own
 * upper pad.
 *
 * No .rodata, .data or .bss.
 */
#include "guint.h"

void guMtxCatL(Mtx *m, Mtx *n, Mtx *res) {
    f32 mf[4][4], nf[4][4], resf[4][4];

    guMtxL2F(mf, m);
    guMtxL2F(nf, n);

    guMtxCatF(mf, nf, resf);

    guMtxF2L(resf, res);
}

void guMtxXFML(Mtx *m, f32 x, f32 y, f32 z, f32 *ox, f32 *oy, f32 *oz) {
    f32 mf[4][4];

    guMtxL2F(mf, m);

    guMtxXFMF(mf, x, y, z, ox, oy, oz);
}
