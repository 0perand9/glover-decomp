/* gu/mtxcatf.c -- floating-point matrix concatenate and transform, vram
 * 0x801C5580-0x801C5708. Two functions, no pad between them, one object.
 *
 * guMtxCatF (0x801C5580) is a 4x4x4 product accumulated into a 0x40-byte stack
 * matrix and then copied out, which is why it needs a temporary at all: the
 * result may alias either input. guMtxXFMF (0x801C565C) is the same product
 * against a single point, its three float arguments arriving in $a1-$a3
 * because the first argument is a pointer, and its three result pointers on
 * the stack at 0x10/0x14/0x18.
 *
 * Boundaries. Below: flush on 0x801C5580, where gu/mtxutil.c's guMtxIdent
 * ends -- a flush bet, corroborated by the reference file grouping exactly
 * this pair and by mtxutil.c's own four-function closure. Above: the 8-byte
 * pad at 0x801C5708, a proof.
 *
 * No .rodata, .data or .bss.
 *
 * The accumulator really is written back every iteration -- load, add, store,
 * three words per k -- because temp[][] is an address-taken array. Hoisting
 * the sum into a local and storing once is a word shorter and is not what the
 * ROM does.
 */
#include "guint.h"

void guMtxCatF(f32 m[4][4], f32 n[4][4], f32 res[4][4]) {
    s32 i, j, k;
    f32 temp[4][4];

    for (i = 0; i < 4; i++) {
        for (j = 0; j < 4; j++) {
            temp[i][j] = 0.0f;
            for (k = 0; k < 4; k++) {
                temp[i][j] += m[i][k] * n[k][j];
            }
        }
    }

    for (i = 0; i < 4; i++)
        for (j = 0; j < 4; j++)
            res[i][j] = temp[i][j];
}

void guMtxXFMF(f32 m[4][4], f32 x, f32 y, f32 z, f32 *ox, f32 *oy, f32 *oz) {
    *ox = m[0][0] * x + m[1][0] * y + m[2][0] * z + m[3][0];
    *oy = m[0][1] * x + m[1][1] * y + m[2][1] * z + m[3][1];
    *oz = m[0][2] * x + m[1][2] * y + m[2][2] * z + m[3][2];
}
