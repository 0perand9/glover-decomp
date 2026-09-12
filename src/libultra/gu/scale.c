/* gu/scale.c -- guScaleF and guScale, vram 0x801C5F20-0x801C5FFC. Two
 * functions, no pad between them, one object.
 *
 * guScaleF (0x801C5F20) calls guMtxIdentF and then writes its three arguments
 * to +0x00, +0x14 and +0x28 with 1.0 at +0x3C -- the diagonal of a 4x4 float
 * matrix, which is a scale and nothing else. guScale (0x801C5F80) is the same
 * over a 0x40-byte stack matrix followed by guMtxF2L.
 *
 * guScaleF is __inline: guScale contains it open-coded (it calls guMtxIdentF
 * directly and stores into its own frame) while guScaleF still exists at its
 * own address for other callers. The trailing 1.0 store proves the source
 * assigns [3][3] explicitly even though guMtxIdentF has already put it there.
 *
 * Boundaries. Below: the 8-byte pad at 0x801C5F18, a proof. Above: the 4-byte
 * pad at 0x801C5FFC, a proof.
 *
 * No .rodata, .data or .bss -- 1.0f is an inline lui/mtc1 pair.
 */
#include "guint.h"

__inline void guScaleF(f32 mf[4][4], f32 x, f32 y, f32 z) {
    guMtxIdentF(mf);

    mf[0][0] = x;
    mf[1][1] = y;
    mf[2][2] = z;
    mf[3][3] = 1.0f;
}

void guScale(Mtx *m, f32 x, f32 y, f32 z) {
    f32 mf[4][4];

    guScaleF(mf, x, y, z);

    guMtxF2L(mf, m);
}
