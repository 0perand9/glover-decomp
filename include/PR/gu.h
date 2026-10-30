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

/* The light structures gu/lookathil.c writes byte by byte. The layout is the
 * stores: dir[0..2] at +0x8/+0x9/+0xA (the six sb+c.lt.s sites
 * 0x801C4F18-0x801C4FE4) and the second entry's dir at +0x18/+0x19/+0x1A,
 * which makes each entry 0x10 -- 12 bytes of members plus the 8-alignment the
 * union's padding forces -- and the colour block fills +0x0..+0x7 and
 * +0x10..+0x17, the literal 0x80 landing on the two col/colc second bytes
 * (one addiu $v0,$zero,0x80 feeds four sb's through cse). LookAt is the pair.
 * Hilite's four int fields are the sw/swc1 pair every half-angle branch writes
 * (+0x0/+0x4 first light, +0x8/+0xC second). In the SDK these live in gbi.h;
 * this tree has no reason to split them from the rest of the interface. */
typedef struct {
    u8      col[3];
    char    pad1;
    u8      colc[3];
    char    pad2;
    s8      dir[3];
    char    pad3;
} Light_t;

typedef union {
    Light_t l;
    /* The union's alignment is what makes the entry 16 and 8-aligned, as the
     * 16-byte stride fixes. */
    u64     align[2];
} Light;

typedef struct {
    Light l[2];
} LookAt;

typedef struct {
    s32 x1, y1, x2, y2;
} Hilite_t;

typedef union {
    Hilite_t h;
    s32      align[4];
} Hilite;

#define MIN(a, b) (((a) < (b)) ? (a) : (b))

/* The clamped byte store, spelled as the reference does. The ROM shows the
 * MIN shape exactly: v = 0x7F executes unconditionally (it rides the branch's
 * delay slot at 0x801C4F48), overwritten by (s32)(x*128.0f) when the c.lt.s
 * against the inline 127.0f (lui 0x42FE) is true. The & 0xff emits no
 * instruction: every consumer is an sb. */
#define FTOFRAC8(x) ((int)MIN(((x) * (128.0f)), 127.0f) & 0xff)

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

extern void guLookAtHiliteF(f32 mf[4][4], LookAt *l, Hilite *h,
                            f32 xEye, f32 yEye, f32 zEye,
                            f32 xAt, f32 yAt, f32 zAt,
                            f32 xUp, f32 yUp, f32 zUp,
                            f32 xl1, f32 yl1, f32 zl1,
                            f32 xl2, f32 yl2, f32 zl2,
                            s32 twidth, s32 theight);
extern void guLookAtHilite(Mtx *m, LookAt *l, Hilite *h,
                           f32 xEye, f32 yEye, f32 zEye,
                           f32 xAt, f32 yAt, f32 zAt,
                           f32 xUp, f32 yUp, f32 zUp,
                           f32 xl1, f32 yl1, f32 zl1,
                           f32 xl2, f32 yl2, f32 zl2,
                           s32 twidth, s32 theight);

extern void guScale(Mtx *m, f32 x, f32 y, f32 z);
extern void guScaleF(f32 mf[4][4], f32 x, f32 y, f32 z);

extern void guRotate(Mtx *m, f32 a, f32 x, f32 y, f32 z);
extern void guRotateF(f32 m[4][4], f32 a, f32 x, f32 y, f32 z);

extern void guPerspective(Mtx *m, u16 *perspNorm, f32 fovy, f32 aspect,
                          f32 near, f32 far, f32 scale);
extern void guPerspectiveF(f32 mf[4][4], u16 *perspNorm, f32 fovy, f32 aspect,
                           f32 near, f32 far, f32 scale);

#endif /* _PR_GU_H_ */
