/* gu/translate.c -- guTranslateF and guTranslate, vram 0x801C61A0-0x801C6264.
 * Two functions, no pad between them; the 12-byte pad at 0x801C6264 above is
 * the next object's. The lower seam (0x801C61A0) is flush, where gu/sinf.c
 * ends -- a bet, corroborated by the rodata split.
 *
 * This is the smallest of the float-matrix builders and it says so: ident,
 * then overwrite the three translation components. The F variant is __inline
 * like the rest of this library's float builders (the lookat.c note documents
 * that this library inlines them), and -- again exactly as with lookat -- it
 * still exists out of line at its own address 0x801C61A0 while guTranslate
 * open-codes the same three stores over its own 0x78-byte frame. Both copies
 * keep x/y/z in the callee-saved FP pair registers $f20/$f22/$f24, spilling
 * each with sdc1 and restoring with ldc1 around the guMtxIdentF call, and
 * write mf[3][0..2] with swc1 -- the row that holds the translation, at +0x30
 * /+0x34/+0x38 of the 4x4.
 *
 * Written as the SDK's own source: the structure and names are the reference
 * decompilations' (both clones carry src/gu/translate.c), adapted to this
 * repo's f32/Mtx/Matrix typedefs and the __inline spelling the ROM forces.
 */
#include "guint.h"

__inline void guTranslateF(f32 mf[4][4], f32 x, f32 y, f32 z) {
    guMtxIdentF(mf);

    mf[3][0] = x;
    mf[3][1] = y;
    mf[3][2] = z;
}

void guTranslate(Mtx *m, f32 x, f32 y, f32 z) {
    Matrix mf;

    guTranslateF(mf, x, y, z);

    guMtxF2L(mf, m);
}
