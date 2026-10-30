/* gu/rotate.c -- guRotateF and guRotate, vram 0x801C5B90-0x801C5E64. Two
 * functions, 87 + 94 words, no pad between them; the 12-byte pad at
 * 0x801C5E64 above is its own asm subsegment. The object also owns a 16-byte
 * .data run (see the per-object --pad-data16 note in the Makefile).
 *
 * This is the axis-angle matrix builder: normalise the axis, scale the angle
 * by a static pi/180 (the float 0x3C8EFA35 at 0x801F43A0, the only .data the
 * object owns), take sine and cosine, then write
 *
 *   m = [ t+c(1-t)   ab+cs      ca-cs  ]      t = x*x, y*y, z*z in turn
 *       [ ca+cs      bc+cs      ab-cs  ]      cs = the axis component * sine
 *       [ bc-cs      ca+cs      t+c(1-t) ]
 *
 * in the row/element order the stores show. guRotateF is __inline like the
 * rest of this library's float builders, so the object holds BOTH an
 * out-of-line copy (87 words at 0x801C5B90) and the inlined body inside
 * guRotate (94 words at 0x801C5CEC, frame 0xA8).
 *
 * The text is the SDK's ORIGINAL arm, not the ultralib clone's K-version
 * layout: xxsine/yxsine/zxsine are macros expanded at the use points, not
 * named locals. That difference is exactly what was blocked here for so long:
 * with three named locals every register gets a hard-reg suggestion in
 * local-alloc's first pass and cosine and ab land in $f28/$f24 swapped against
 * the ROM; with the macros ab is built at its use point, gets the deeper
 * reference count, and the whole downstream schedule comes out right.
 *
 * Written as the SDK's own source: structure and names per the reference
 * decompilations' src/gu/rotate.c (#else arm, BUILD_VERSION < VERSION_K),
 * adapted to this repo's f32/Matrix typedefs.
 */
#include "guint.h"

__inline void guRotateF(f32 mf[4][4], f32 a, f32 x, f32 y, f32 z)
{
    static f32    dtor = 3.1415926 / 180.0;
    f32    sine;
    f32    cosine;
    f32    ab, bc, ca, t;

    guNormalize(&x, &y, &z);
    a *= dtor;
    sine = sinf(a);
    cosine = cosf(a);
    t = (1-cosine);
    ab = x*y*t;
    bc = y*z*t;
    ca = z*x*t;

    guMtxIdentF(mf);

#define xxsine (x * sine)
#define yxsine (y * sine)
#define zxsine (z * sine)

    t = x*x;
    mf[0][0] = t+cosine*(1-t);
    mf[2][1] = bc-xxsine;
    mf[1][2] = bc+xxsine;

    t = y*y;
    mf[1][1] = t+cosine*(1-t);
    mf[2][0] = ca+yxsine;
    mf[0][2] = ca-yxsine;

    t = z*z;
    mf[2][2] = t+cosine*(1-t);
    mf[1][0] = ab-zxsine;
    mf[0][1] = ab+zxsine;
}

void guRotate(Mtx *m, f32 a, f32 x, f32 y, f32 z)
{
    Matrix    mf;

    guRotateF(mf, a, x, y, z);

    guMtxF2L(mf, m);
}
