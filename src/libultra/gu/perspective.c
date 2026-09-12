/* gu/perspective.c -- guPerspectiveF and guPerspective, vram
 * 0x801C5810-0x801C5B88. Two functions, no pad between them, one object.
 *
 * Named by what it builds: identity, then the cotangent of half the field of
 * view on the two diagonal terms, (n+f)/(n-f) at [2][2], -1 at [2][3],
 * 2nf/(n-f) at [3][2] and zero at [3][3] -- the standard projection matrix.
 * The cotangent is cosf/sinf of the same halved angle, which is what makes
 * this the only object in the library to call both.
 *
 * The perspective-normalisation output is the other half of the signature:
 * when the caller passes a u16 *, the function writes 0xFFFF if n+f is at most
 * 2, and otherwise 131072/(n+f) clamped up to 1. The 2147483648.0 constant is
 * not source -- it is gcc's double-to-unsigned conversion, which is what a
 * double assigned to a u16 goes through.
 *
 * fovy is scaled in DOUBLE: the ROM converts to double, multiplies by
 * 0x3F91DF469D353918 and converts back. That constant is 3.1415926/180.0 to
 * the bit, not M_PI/180.0 (which would be 0x3F91DF46A2529D39), so the source
 * spelled pi out to seven digits.
 *
 * .rodata: this object owns 0x8010C2D0-0x8010C310, 64 bytes -- the same four
 * constants twice, once for each function, because the period assembler pooled
 * each li.d where it met it and cc1 pools per function rather than per file.
 * The run is 16-aligned at both ends, sits between gu/lookathil.c's below and
 * gu/sinf.c's above, and its position matches this object's in .text.
 *
 * Boundaries. Below: flush on 0x801C5810, where gu/mtxcatl.c's guMtxXFML ends
 * -- a flush bet. Above: the 8-byte pad at 0x801C5B88, a proof.
 *
 * guPerspectiveF is __inline for the same reason guScaleF is: guPerspective
 * has it open-coded (it calls guMtxIdentF itself and runs the whole body over
 * its own 0x40-byte frame) and it still exists out of line.
 */
#include "guint.h"

__inline void guPerspectiveF(f32 mf[4][4], u16 *perspNorm, f32 fovy, f32 aspect,
                             f32 near, f32 far, f32 scale) {
    f32 cot;
    f64 d;
    s32 i, j;

    guMtxIdentF(mf);

    fovy *= 3.1415926 / 180.0;
    cot = cosf(fovy / 2) / sinf(fovy / 2);

    mf[0][0] = cot / aspect;
    mf[1][1] = cot;
    mf[2][2] = (near + far) / (near - far);
    mf[2][3] = -1;
    mf[3][2] = 2 * near * far / (near - far);
    mf[3][3] = 0;

    for (i = 0; i < 4; i++)
        for (j = 0; j < 4; j++)
            mf[i][j] *= scale;

    if (perspNorm != NULL) {
        if (near + far <= 2.0) {
            *perspNorm = 0xFFFF;
        } else {
            d = 2.0 * 65536.0 / (near + far);
            *perspNorm = d;
            if (*perspNorm == 0) {
                *perspNorm = 1;
            }
        }
    }
}

void guPerspective(Mtx *m, u16 *perspNorm, f32 fovy, f32 aspect, f32 near,
                   f32 far, f32 scale) {
    f32 mf[4][4];

    guPerspectiveF(mf, perspNorm, fovy, aspect, near, far, scale);

    guMtxF2L(mf, m);
}
