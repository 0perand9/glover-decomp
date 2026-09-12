#ifndef _PR_GU_H_
#define _PR_GU_H_

/* Types and prototypes for the N64 SDK's gu (graphics utility) library, the
 * objects at vram 0x801C4030-0x801C6270.
 *
 * Recovered from the ROM, not transcribed: every signature below is fixed by
 * the calling sequence of the object that implements it plus the argument
 * registers its callers load. The names are the library's published interface.
 * Mtx is the RSP's fixed-point matrix -- 16 s15.16 values split into an
 * all-integer half and an all-fraction half, which is exactly what guMtxF2L
 * (0x801C5300) builds with its 0xFFFF0000 mask and its two walking pointers
 * 0x20 apart.
 */

#include "common.h"

typedef union {
    s32 m[4][4];
    s16 i[16];
} Mtx;

typedef f32 MtxF[4][4];

extern f32 sqrtf(f32 x);
extern f32 sinf(f32 x);
extern f32 cosf(f32 x);

extern void guMtxIdent(Mtx *m);
extern void guMtxIdentF(f32 mf[4][4]);
extern void guMtxF2L(f32 mf[4][4], Mtx *m);
extern void guMtxL2F(f32 mf[4][4], Mtx *m);

extern void guMtxCatF(f32 m[4][4], f32 n[4][4], f32 res[4][4]);
extern void guMtxCatL(Mtx *m, Mtx *n, Mtx *res);
extern void guMtxXFMF(f32 m[4][4], f32 x, f32 y, f32 z, f32 *ox, f32 *oy,
                      f32 *oz);
extern void guMtxXFML(Mtx *m, f32 x, f32 y, f32 z, f32 *ox, f32 *oy, f32 *oz);

extern void guNormalize(f32 *x, f32 *y, f32 *z);

extern void guLookAt(Mtx *m, f32 xEye, f32 yEye, f32 zEye, f32 xAt, f32 yAt,
                     f32 zAt, f32 xUp, f32 yUp, f32 zUp);
extern void guLookAtF(f32 mf[4][4], f32 xEye, f32 yEye, f32 zEye, f32 xAt,
                      f32 yAt, f32 zAt, f32 xUp, f32 yUp, f32 zUp);

extern void guScale(Mtx *m, f32 x, f32 y, f32 z);
extern void guScaleF(f32 mf[4][4], f32 x, f32 y, f32 z);

extern void guRotate(Mtx *m, f32 a, f32 x, f32 y, f32 z);
extern void guRotateF(f32 m[4][4], f32 a, f32 x, f32 y, f32 z);

extern void guPerspective(Mtx *m, u16 *perspNorm, f32 fovy, f32 aspect,
                          f32 near, f32 far, f32 scale);
extern void guPerspectiveF(f32 mf[4][4], u16 *perspNorm, f32 fovy, f32 aspect,
                           f32 near, f32 far, f32 scale);

#endif /* _PR_GU_H_ */
