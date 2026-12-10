/*
 * maths.c: the game's maths layer: vectors (vec3*, the ground-plane vecXZ*),
 * quaternions (quat*), angles, boxes, the table-driven acos/atan, the
 * random-number generator, the matrix stack (mtxStack*), and two sprite
 * helpers (screenObjInit/screenObjAdd).
 *
 * Records: Vec3f, Quat, MtxF, Box (maths.h); the matrix stack gMtxStack.
 * Built -O3: the compiler expands the small functions into their callers,
 * which is why none of them can be static (notes/matching/maths.md).
 */
#include "common.h"
#include "types.h"
#include "actor.h"
#include "anim.h"
#include "draw.h"
#include "landload.h"
#include "main.h"
#include "maths.h"
#include "objbank.h"
#include "platform.h"
#include "screen.h"
#include "sound.h"
#include "texbank.h"
#include "text.h"
#include "wind.h"

/* The rcsid pair stays ahead of everything that emits rodata. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* The SDK's sqrtf, called: the ROM has the hardware square root with the
 * library call on the NaN path (notes/matching/maths.md). */
extern f32 sqrtf(f32);

/* The SDK's sinf, cosf and guMtxCatF. */
extern f32 sinf(f32);
extern f32 cosf(f32);
extern void guMtxCatF(f32 m[4][4], f32 n[4][4], f32 res[4][4]);

extern s32 sprintf(void *buf, void *fmt, ...);
extern s32 crcString(char *arg0);
extern void screenSprBuild(ScreenSpr *arg0);
extern void screenSprLink(ScreenSpr *node);

/* .data, in the ROM's order (notes/code_80147000_DATA.md): the zero vector,
 * the identity quaternions and the random-number state. This object's by
 * position and subject (owner ruling of 2026-12-09, fourth set). */
/* Unreferenced. */
static s32 D_801ED3C0 = 0x1E6D3457;
Vec3f gVec3Zero = { 0.0f, 0.0f, 0.0f };
Quat gQuatIdentity = { { 0.0f, 0.0f, 0.0f }, 1.0f };
/* The +Y axis; quatFromYawAndNormal sets the angle. */
Quat gUpAxisAngle = { { 0.0f, 1.0f, 0.0f }, 0.0f };
/* The random-number state. randInt steps it; randReset resets it
 * to this boot seed. */
static u32 sRandSeed = 0x6151F;

/* The arc-tangent table, src/game/atantab.c: [0] its length, [1] its scale,
 * then the entries. */
extern u16 gAtanTable[];
extern u16 gAtanScale;
extern u16 gAtanMax;

/* The arc-cosine table in .data (src/game/acostab.c; 0xF56F =
 * pi*20000 at its head, ~pi/2*20000 at D_801D8FF0, its middle), u16 because
 * every read is lhu. */
extern u16 gAcosTable[];

f32  atanTable(f32 x);
f32  vecXZDistSq(Vec3f *a, Vec3f *b);
void snapToZero(f32 *p);
void mtxStackLoad(MtxF *m);
void mtxStackCopyTop(void);
void vec3RotateAxisAngle(Vec3f *dst, Vec3f *src, Quat *q);
void screenObjInit(ScreenSpr *o, char *name, s32 x, s32 y, s32 depth, s32 arg5);
void screenObjAdd(ScreenSpr *o, char *name, s32 x, s32 y, s32 depth, s32 arg5);

/* Defined below, called above their definitions. */
void quatSlerp(Quat *from, Quat *to, f32 t, Quat *res);
void quatToAxisAngle(Quat *dst, Quat *src);

/* The XZ forms below touch x and z only: the ground-plane versions of their
 * 3D neighbours. */

/* The game's random-number generator: step the 32-bit state sRandSeed and
 * return it modulo n (0 when n is 0). randReset below re-seeds it.
 * More: notes/matching/maths.md. */
s32 randInt(s32 n) {
    if (n == 0) {
        return 0;
    }
    sRandSeed ^= sRandSeed << 1;
    if (!(sRandSeed & 0x80000000)) {
        sRandSeed++;
    } else if (sRandSeed == 0x80000000) {
        sRandSeed = 0;
    }
    return sRandSeed % n;
}

/* Re-seed the random-number generator (randInt) to its boot value.
 * More: notes/matching/maths.md. */
void randReset(void) {
    sRandSeed = 0x6151F;
}

/* Cross product: dst = a x b, written component by component straight into
 * dst.
 * More: notes/matching/maths.md. */
void vec3Cross(Vec3f *dst, Vec3f *a, Vec3f *b) {
    dst->x = a->y * b->z - a->z * b->y;
    dst->y = a->z * b->x - a->x * b->z;
    dst->z = a->x * b->y - a->y * b->x;
}

/* XZ-plane perpendicular: dst = (src.z, 0, -src.x), i.e. src rotated a
 * quarter turn about the Y axis with the Y component cleared. Another of
 * the ground-plane helpers of this object (see the XZ note above).
 * More: notes/matching/maths.md. */
void vecXZPerp(Vec3f *dst, Vec3f *src) {
    dst->x = src->z;
    dst->y = 0.0f;
    dst->z = -src->x;
}

/* acosf by table: range-check x (printing "ACOS" through the debug path
 * when |x| > 1.000001), return 0 for exactly 1.0, otherwise the u16 entry of
 * the 20001-entry arc-cosine table gAcosTable at (s32)(x * 10000) + 10000,
 * divided by 20000. (The table runs from 0xF56F = pi*20000 at x = -1 down
 * through 0x7AB9 ~ pi/2*20000 at the middle, D_801D8FF0 -- an acos table.)
 * More: notes/matching/maths.md. */
f32 acosTable(f32 x) {
    u16 *t = gAcosTable;

    if (x > 1.000001) {
        debugPrint(sprintf(gDebugBuf, "\n%f\n", x));
        debugCrash("ACOS");
    }
    if (x < -1.000001) {
        debugPrint(sprintf(gDebugBuf, "\n%f\n", x));
        debugCrash("ACOS");
    }
    if (x == 1.0) {
        return 0.0f;
    }
    t += (s32)(x * 10000.0f) + 10000;
    return *t / 20000.0f;
}

/* Arc cosine by table WITH linear interpolation between neighbouring
 * entries: acosTable's companion over the same u16 table (entries are
 * acos * 20000, index (x + 1) * 10000). Its diagnostic is "ACOSBETTER".
 * quatSlerp and quatToAxisAngle contain an expansion of it each.
 * More: notes/matching/maths.md. */
f32 acosTableLerp(f32 x) {
    u16 *t = gAcosTable;
    s32 i;
    f32 f;
    f32 a;
    f32 b;
    f32 g;

    if ((x > 1.0f) | (x < -1.0f)) {
        debugCrash("ACOSBETTER");
    }
    i = x * 10000.0;
    if (i == 10000) {
        return 0.0f;
    }
    f = x * 10000.0f;
    t += i + 10000;
    a = *t;
    a /= 20000.0f;
    if (f > i) {
        g = f - i;
        i++;
        if (i == 10000) {
            a *= 1.0f - g;
        } else {
            t = gAcosTable;
            t += i + 10000;
            b = *t;
            b /= 20000.0f;
            a = a * (1.0f - g) + b * g;
        }
    }
    return a;
}

/* Initialise the two u16 cells atanTable consumes from the header of
 * the u16 table at gAtanTable: gAtanScale = header[1] (0x7D in the ROM
 * data) and gAtanMax = header[0] / header[1] (0x3D0A / 0x7D = 125 in the
 * shipped data; what the quotient means is not yet established).
 * atanTable then clamps its float argument against gAtanMax, scales
 * it by gAtanScale and indexes the table body at +4.
 * More: notes/matching/maths.md. */
void atanTableInit(void) {
    gAtanScale = gAtanTable[1];
    gAtanMax = gAtanTable[0] / gAtanTable[1];
}

/* Table lookup: clamp x to gAtanMax, scale it by gAtanScale, and return
 * the u16 entry at that index of the table body (header at gAtanTable is
 * two halfwords, entries start at +4) divided by 40000.0f. atanTableInit
 * above sets the two cells from the table's header.
 * More: notes/matching/maths.md. */
f32 atanTable(f32 x) {
    u16 *t = gAtanTable;

    if (x > gAtanMax) {
        x = gAtanMax;
    }
    t += (s32)(x * gAtanScale) + 2;
    return *t / 40000.0f;
}

/* atan2f by table: the angle of (x, y) in (-pi, pi], 0 for the origin.
 * Each quadrant reduces to a ratio in [0, inf) and looks it up exactly as
 * atanTable above does -- clamp to gAtanMax, scale by gAtanScale,
 * index the u16 table body at gAtanTable + 4, divide by 40000.0f -- then
 * offsets the result by +-pi/2 (doubles) or negates it. The axes return
 * constants. Callers pass (y, x) in that order, e.g. atan2Table(d.x, d.z)
 * for a heading.
 * More: notes/matching/maths.md. */
f32 atan2Table(f32 y, f32 x) {
    if (x == 0.0f && y == 0.0f) {
        return 0.0f;
    }
    if (x > 0.0f) {
        if (y > 0.0f) {
            return atanTable(y / x);
        } else {
            return -(atanTable(-y / x));
        }
    } else if (x < 0.0f) {
        if (y > 0.0f) {
            return atanTable(-x / y) + 1.570796327;
        } else if (y < 0.0f) {
            return -1.570796327 - atanTable(x / y);
        } else {
            return 3.1415927f;
        }
    } else {
        f32 r = 1.5707964f;

        if (!(y > 0.0f)) {
            r = -1.5707964f;
        }
        return r;
    }
}

/* Quaternion slerp: res = slerp(from, to, t), by the textbook routine.
 * The nearer of to / -to is taken (|from - to|^2 against |from + to|^2; the
 * negated copy is a stack Quat); cosom is the 4D dot product. If 1 + cosom
 * is not tiny: omega = acos(cosom) through acosTableLerp, and the weights
 * are sin((1 - t) omega) / sin(omega) and sin(t omega) / sin(omega), or
 * plain 1 - t and t when 1 - cosom is tiny. Otherwise (opposite
 * quaternions) res is the perpendicular (-y, x, -w, z) and its xyz part is
 * blended with sin((1 - t) pi/2), sin(t pi/2). Callers: draw.c,
 * player.c, and quatTurnToward / quatTurnTowardLong below.
 * More: notes/matching/maths.md. */
void quatSlerp(Quat *from, Quat *to, f32 t, Quat *res) {
    Quat tmp;
    f32 dx, dy, dz, dw;
    f32 dm;
    Quat *q;
    f32 cosom;
    f32 omega;
    f32 sinom;
    f32 sclp;
    f32 sclq;

    dx = from->xyz.x - to->xyz.x;
    dy = from->xyz.y - to->xyz.y;
    dz = from->xyz.z - to->xyz.z;
    dw = from->w - to->w;
    dm = dx * dx + dy * dy + dz * dz + dw * dw;
    dx = from->xyz.x + to->xyz.x;
    dy = from->xyz.y + to->xyz.y;
    dz = from->xyz.z + to->xyz.z;
    dw = from->w + to->w;
    if (dm < dx * dx + dy * dy + dz * dz + dw * dw) {
        q = to;
    } else {
        tmp.xyz.x = -to->xyz.x;
        tmp.xyz.y = -to->xyz.y;
        tmp.xyz.z = -to->xyz.z;
        tmp.w = -to->w;
        q = &tmp;
    }
    cosom = from->xyz.x * q->xyz.x + from->xyz.y * q->xyz.y + from->xyz.z * q->xyz.z + from->w * q->w;
    if (1.0f + cosom > 0.00001f) {
        if (1.0f - cosom > 0.00001f) {
            omega = acosTableLerp(cosom);
            sinom = sinf(omega);
            sclp = sinf((1.0f - t) * omega) / sinom;
            sclq = sinf(t * omega) / sinom;
        } else {
            sclp = 1.0f - t;
            sclq = t;
        }
        res->xyz.x = sclp * from->xyz.x + sclq * q->xyz.x;
        res->xyz.y = sclp * from->xyz.y + sclq * q->xyz.y;
        res->xyz.z = sclp * from->xyz.z + sclq * q->xyz.z;
        res->w = sclp * from->w + sclq * q->w;
    } else {
        res->xyz.x = -from->xyz.y;
        res->xyz.y = from->xyz.x;
        res->xyz.z = -from->w;
        res->w = from->xyz.z;
        sclp = sinf((1.0f - t) * 1.5707964f);
        sclq = sinf(t * 1.5707964f);
        res->xyz.x = sclp * from->xyz.x + sclq * res->xyz.x;
        res->xyz.y = sclp * from->xyz.y + sclq * res->xyz.y;
        res->xyz.z = sclp * from->xyz.z + sclq * res->xyz.z;
    }
}

/* |x| the way this file writes it everywhere (angleDist, snapToZero):
 * a conditional expression, so the argument is evaluated twice on either
 * path. quatTurnToward is where that shows. */
#define ABS(x) ((x) > 0.0f ? (x) : -(x))

/* Turn `from` toward `to` by at most `max`: if the angle between them is
 * larger, res = quatSlerp(from, to, max / angle) (slerp) and 0 is
 * returned; otherwise res = *to and 1 (arrived). The angle is
 * |acos(cos)| with cos the 4D dot product taken positive -- the two
 * squared distances |from - to|^2 and |from + to|^2 pick the hemisphere, as
 * in quatSlerp -- and acos is acosTable's table lookup. Callers:
 * src/game/player.c and nmeai.c, `quatTurnToward(&actor->unk9C,
 * &q, 0.15f, &actor->unk9C)`.
 * More: notes/matching/maths.md. */
s32 quatTurnToward(Quat *from, Quat *to, f32 max, Quat *res) {
    f32 f;

    f = (from->xyz.x - to->xyz.x) * (from->xyz.x - to->xyz.x)
      + (from->xyz.y - to->xyz.y) * (from->xyz.y - to->xyz.y)
      + (from->xyz.z - to->xyz.z) * (from->xyz.z - to->xyz.z)
      + (from->w - to->w) * (from->w - to->w);
    if (f < (from->xyz.x + to->xyz.x) * (from->xyz.x + to->xyz.x)
          + (from->xyz.y + to->xyz.y) * (from->xyz.y + to->xyz.y)
          + (from->xyz.z + to->xyz.z) * (from->xyz.z + to->xyz.z)
          + (from->w + to->w) * (from->w + to->w)) {
        f = from->xyz.x * to->xyz.x + from->xyz.y * to->xyz.y + from->xyz.z * to->xyz.z + from->w * to->w;
    } else {
        f = -(from->xyz.x * to->xyz.x + from->xyz.y * to->xyz.y + from->xyz.z * to->xyz.z + from->w * to->w);
    }
    f = ABS(acosTable(f));
    if (max < f) {
        quatSlerp(from, to, max / f, res);
        return 0;
    }
    *res = *to;
    return 1;
}

/* quatTurnToward with the hemisphere test the other way round: the dot
 * product is used as is when |from - to|^2 > |from + to|^2 and negated
 * otherwise, so the angle measured and stepped is the long way round.
 * src/game/player.c calls it `quatTurnTowardLong(&actor->unk9C, &target,
 * speed * 1.5, &actor->unk9C)`.
 * More: notes/matching/maths.md. */
s32 quatTurnTowardLong(Quat *from, Quat *to, f32 max, Quat *res) {
    f32 f;

    f = (from->xyz.x - to->xyz.x) * (from->xyz.x - to->xyz.x)
      + (from->xyz.y - to->xyz.y) * (from->xyz.y - to->xyz.y)
      + (from->xyz.z - to->xyz.z) * (from->xyz.z - to->xyz.z)
      + (from->w - to->w) * (from->w - to->w);
    if (f > (from->xyz.x + to->xyz.x) * (from->xyz.x + to->xyz.x)
          + (from->xyz.y + to->xyz.y) * (from->xyz.y + to->xyz.y)
          + (from->xyz.z + to->xyz.z) * (from->xyz.z + to->xyz.z)
          + (from->w + to->w) * (from->w + to->w)) {
        f = from->xyz.x * to->xyz.x + from->xyz.y * to->xyz.y + from->xyz.z * to->xyz.z + from->w * to->w;
    } else {
        f = -(from->xyz.x * to->xyz.x + from->xyz.y * to->xyz.y + from->xyz.z * to->xyz.z + from->w * to->w);
    }
    f = ABS(acosTable(f));
    if (max < f) {
        quatSlerp(from, to, max / f, res);
        return 0;
    }
    *res = *to;
    return 1;
}

/* Quaternion to rotation matrix (Shoemake's form, normalising by
 * s = 2 / |q|^2 so q need not be unit length); the bottom row and right
 * column are 0 with 1 in the corner. src/game/draw.c declares it
 * `quatToMtx(Quat *q, f32 *m)` and passes an f32[16].
 * More: notes/matching/maths.md. */
void quatToMtx(Quat *q, MtxF *m) {
    f32 s;
    f32 xs, ys, zs;
    f32 wx, wy, wz;
    f32 xx, xy, xz;
    f32 yy, yz, zz;

    s = 2.0f / (q->xyz.x * q->xyz.x + q->xyz.y * q->xyz.y + q->xyz.z * q->xyz.z + q->w * q->w);
    xs = q->xyz.x * s;
    ys = q->xyz.y * s;
    zs = q->xyz.z * s;
    wx = q->w * xs;
    wy = q->w * ys;
    wz = q->w * zs;
    xx = q->xyz.x * xs;
    xy = q->xyz.x * ys;
    xz = q->xyz.x * zs;
    yy = q->xyz.y * ys;
    yz = q->xyz.y * zs;
    zz = q->xyz.z * zs;
    m->m[0][0] = 1.0f - (yy + zz);
    m->m[0][1] = xy + wz;
    m->m[0][2] = xz - wy;
    m->m[0][3] = 0.0f;
    m->m[1][0] = xy - wz;
    m->m[1][1] = 1.0f - (xx + zz);
    m->m[1][2] = yz + wx;
    m->m[1][3] = 0.0f;
    m->m[2][0] = xz + wy;
    m->m[2][1] = yz - wx;
    m->m[2][2] = 1.0f - (xx + yy);
    m->m[2][3] = 0.0f;
    m->m[3][0] = 0.0f;
    m->m[3][1] = 0.0f;
    m->m[3][2] = 0.0f;
    m->m[3][3] = 1.0f;
}

/* Rotation matrix to quaternion, Shoemake's method: from the trace when it
 * is positive, otherwise from the largest diagonal element i with j, k the
 * next two axes cyclically. The inverse of quatToMtx above.
 * src/game/draw.c declares it `mtxToQuat(f32 *m, u8 *name)` and
 * passes an f32[16] and the quaternion's address.
 * More: notes/matching/maths.md. */
void mtxToQuat(MtxF *m, Quat *q) {
    f32 tr;
    f32 s;
    s32 i, j, k;
    f32 *qi, *qj, *qk;

    tr = m->m[0][0] + m->m[1][1] + m->m[2][2];
    if (tr > 0.0f) {
        s = sqrtf(tr + 1.0f);
        q->w = s * 0.5f;
        s = 0.5f / s;
        q->xyz.x = (m->m[1][2] - m->m[2][1]) * s;
        q->xyz.y = (m->m[2][0] - m->m[0][2]) * s;
        q->xyz.z = (m->m[0][1] - m->m[1][0]) * s;
    } else {
        if (m->m[0][0] < m->m[1][1]) {
            if (m->m[1][1] < m->m[2][2]) {
                qi = &q->xyz.z;
                i = 2;
                qj = &q->xyz.x;
                j = 0;
                qk = &q->xyz.y;
                k = 1;
            } else {
                qi = &q->xyz.y;
                i = 1;
                qj = &q->xyz.z;
                j = 2;
                qk = &q->xyz.x;
                k = 0;
            }
        } else if (m->m[0][0] < m->m[2][2]) {
            qi = &q->xyz.z;
            i = 2;
            qj = &q->xyz.x;
            j = 0;
            qk = &q->xyz.y;
            k = 1;
        } else {
            qi = &q->xyz.x;
            i = 0;
            qj = &q->xyz.y;
            j = 1;
            qk = &q->xyz.z;
            k = 2;
        }
        s = sqrtf(m->m[i][i] - (m->m[j][j] + m->m[k][k]) + 1.0f);
        *qi = s * 0.5f;
        s = 0.5f / s;
        q->w = (m->m[j][k] - m->m[k][j]) * s;
        *qj = (m->m[i][j] + m->m[j][i]) * s;
        *qk = (m->m[i][k] + m->m[k][i]) * s;
    }
}

/* Quaternion product dst = a * b (Hamilton, w the scalar part), built in a
 * stack Quat and copied out so dst may alias a or b. src/game/collide.c
 * declares it `quatMul(Quat *dst, Quat *a, Quat *b)`.
 * More: notes/matching/maths.md. */
void quatMul(Quat *dst, Quat *a, Quat *b) {
    Quat t;

    t.w = a->w * b->w - (a->xyz.x * b->xyz.x + a->xyz.y * b->xyz.y + a->xyz.z * b->xyz.z);
    t.xyz.x = a->w * b->xyz.x + b->w * a->xyz.x + a->xyz.y * b->xyz.z - a->xyz.z * b->xyz.y;
    t.xyz.y = a->w * b->xyz.y + b->w * a->xyz.y + a->xyz.z * b->xyz.x - a->xyz.x * b->xyz.z;
    t.xyz.z = a->w * b->xyz.z + b->w * a->xyz.z + a->xyz.x * b->xyz.y - a->xyz.y * b->xyz.x;
    *dst = t;
}

/* Quaternion to axis-angle: dst->w = 2 * acos(src->w) (the interpolating
 * table lookup), and dst->xyz = src->xyz / sin(dst->w / 2) normalised, or
 * (0, 1, 0) when that sine is zero. vec3RotateQuat calls it.
 * More: notes/matching/maths.md. */
void quatToAxisAngle(Quat *dst, Quat *src) {
    f32 angle;
    f32 s;
    f32 len;

    angle = acosTableLerp(src->w) * 2.0f;
    s = sinf(angle / 2.0f);
    dst->w = angle;
    if (s != 0.0f) {
        dst->xyz.x = src->xyz.x / s;
        dst->xyz.y = src->xyz.y / s;
        dst->xyz.z = src->xyz.z / s;
        len = sqrtf(dst->xyz.x * dst->xyz.x + dst->xyz.y * dst->xyz.y + dst->xyz.z * dst->xyz.z);
        if (len != 0.0f) {
            dst->xyz.x /= len;
            dst->xyz.y /= len;
            dst->xyz.z /= len;
        }
    } else {
        dst->xyz.x = 0.0f;
        dst->xyz.y = 1.0f;
        dst->xyz.z = 0.0f;
    }
}

/* Axis-angle to quaternion: dst = (axis * sin(w/2), cos(w/2)), where src
 * holds the axis in x/y/z and the angle in w. src/game/collide.c already
 * declares it `axisAngleToQuat(Quat *dst, Quat *src)`.
 * More: notes/matching/maths.md. */
void axisAngleToQuat(Quat *dst, Quat *src) {
    f32 half = src->w / 2.0f;
    f32 s = sinf(half);

    dst->w = cosf(half);
    dst->xyz.x = s * src->xyz.x;
    dst->xyz.y = s * src->xyz.y;
    dst->xyz.z = s * src->xyz.z;
}

void vec3AddScaled(Vec3f *dst, Vec3f *a, Vec3f *b, f32 s) {
    dst->x = a->x + b->x * s;
    dst->y = a->y + b->y * s;
    dst->z = a->z + b->z * s;
}

void vec3AccScaled(Vec3f *a, Vec3f *b, f32 s) {
    a->x += b->x * s;
    a->y += b->y * s;
    a->z += b->z * s;
}

void vecXZAccScaled(Vec3f *a, Vec3f *b, f32 s) {
    a->x += b->x * s;
    a->z += b->z * s;
}

void vecXZAddScaled(Vec3f *dst, Vec3f *a, Vec3f *b, f32 s) {
    dst->x = a->x + b->x * s;
    dst->z = a->z + b->z * s;
}

/* XZ (ground-plane) distance between a and b: sqrtf(dx*dx + dz*dz), with
 * the difference produced by vecXZSub (the XZ subtract below) into a
 * stack Vec3f. src/game/nme.c calls it with two positions.
 * More: notes/matching/maths.md. */
f32 vecXZDist(Vec3f *a, Vec3f *b) {
    Vec3f d;

    vecXZSub(&d, a, b);
    return sqrtf(d.x * d.x + d.z * d.z);
}

/* The squared form of vecXZDist: dx*dx + dz*dz, no square root.
 * More: notes/matching/maths.md. */
f32 vecXZDistSq(Vec3f *a, Vec3f *b) {
    Vec3f d;

    vecXZSub(&d, a, b);
    return d.x * d.x + d.z * d.z;
}

f32 vec3Dist(Vec3f *a, Vec3f *b) {
    Vec3f d;

    d.x = a->x - b->x;
    d.y = a->y - b->y;
    d.z = a->z - b->z;
    return sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
}

/* The squared-distance form of vec3Dist. The three stores to `d` survive
 * at -O2 because gcc 2.7 keeps every aggregate in memory, which is why the
 * function allocates 0x10 of frame it never reads back. */
f32 vec3DistSq(Vec3f *a, Vec3f *b) {
    Vec3f d;

    d.x = a->x - b->x;
    d.y = a->y - b->y;
    d.z = a->z - b->z;
    return d.x * d.x + d.y * d.y + d.z * d.z;
}

/* Is point p inside the axis-aligned box b (pos = min corner, size =
 * extents)? Inclusive on every face.
 * More: notes/matching/maths.md. */
s32 boxContains(Box *b, Vec3f *p) {
    return p->x >= b->pos.x && p->x <= b->pos.x + b->size.x
        && p->y >= b->pos.y && p->y <= b->pos.y + b->size.y
        && p->z >= b->pos.z && p->z <= b->pos.z + b->size.z;
}

/* boxContains with the box's top raised by `extra`: the y upper bound is
 * pos.y + size.y + extra.
 * More: notes/matching/maths.md. */
s32 boxContainsRaised(Box *b, Vec3f *p, f32 extra) {
    return p->x >= b->pos.x && p->x <= b->pos.x + b->size.x
        && p->y >= b->pos.y && p->y <= b->pos.y + b->size.y + extra
        && p->z >= b->pos.z && p->z <= b->pos.z + b->size.z;
}

/* The XZ (ground-plane) form of boxContains: is p inside box b,
 * ignoring y? src/game/nmetype.c calls it `boxContainsXZ(Vec3 *, Vec3 *)`.
 * More: notes/matching/maths.md. */
s32 boxContainsXZ(Box *b, Vec3f *p) {
    return p->x >= b->pos.x && p->x <= b->pos.x + b->size.x
        && p->z >= b->pos.z && p->z <= b->pos.z + b->size.z;
}

/* Rotate src about the Y axis by -angle into dst (through a stack Vec3f, so
 * dst may alias src). Callers: src/game/screen.c / debug.c declare
 * it `vec3RotateY(Vec3f *dst, Vec3f *src, f32 angle)`.
 * More: notes/matching/maths.md. */
void vec3RotateY(Vec3f *dst, Vec3f *src, f32 angle) {
    Vec3f t;
    f32 c = cosf(-angle);
    f32 s = sinf(-angle);

    t.y = src->y;
    t.x = c * src->x + -s * src->z;
    t.z = c * src->z + s * src->x;
    *dst = t;
}

/* Rotate src by `angle` about coordinate axis `axis` (0 = X, 1 = Y,
 * 2 = Z) into dst, through a stack Vec3f. The two components that change
 * are chosen by a switch: (u, v) = (1, 2) for X, (2, 0) for Y, (0, 1) for Z,
 * and then t[u] = c*src[u] - s*src[v], t[v] = c*src[v] + s*src[u].
 * More: notes/matching/maths.md. */
void vec3RotateAxis(Vec3f *dst, Vec3f *src, f32 angle, s8 axis) {
    Vec3f t;
    s8 u;
    s8 v;

    switch (axis) {
        case 0:
            u = 1;
            v = 2;
            break;
        case 1:
            u = 2;
            v = 0;
            break;
        case 2:
            u = 0;
            v = 1;
            break;
    }
    ((f32 *)&t)[axis] = ((f32 *)src)[axis];
    ((f32 *)&t)[u] = cosf(angle) * ((f32 *)src)[u] + -sinf(angle) * ((f32 *)src)[v];
    ((f32 *)&t)[v] = cosf(angle) * ((f32 *)src)[v] + sinf(angle) * ((f32 *)src)[u];
    *dst = t;
}

void vec3Negate(Vec3f *v) {
    v->x = -v->x;
    v->y = -v->y;
    v->z = -v->z;
}

void vecXZNegate(Vec3f *v) {
    v->x = -v->x;
    v->z = -v->z;
}

void vecXZCopy(Vec3f *dst, Vec3f *src) {
    dst->x = src->x;
    dst->z = src->z;
}

void vecXZAddTo(Vec3f *a, Vec3f *b) {
    a->x += b->x;
    a->z += b->z;
}

void vecXZSubFrom(Vec3f *a, Vec3f *b) {
    a->x -= b->x;
    a->z -= b->z;
}

void vecXZAdd(Vec3f *dst, Vec3f *a, Vec3f *b) {
    dst->x = a->x + b->x;
    dst->z = a->z + b->z;
}

void vec3Combine(Vec3f *dst, Vec3f *a, f32 sa, Vec3f *b, f32 sb) {
    dst->x = a->x * sa + b->x * sb;
    dst->y = a->y * sa + b->y * sb;
    dst->z = a->z * sa + b->z * sb;
}

void vecXZCombine(Vec3f *dst, Vec3f *a, f32 sa, Vec3f *b, f32 sb) {
    dst->x = a->x * sa + b->x * sb;
    dst->z = a->z * sa + b->z * sb;
}

void vecXZSub(Vec3f *dst, Vec3f *a, Vec3f *b) {
    dst->x = a->x - b->x;
    dst->z = a->z - b->z;
}

/* Unsigned angular distance between angles a and b (radians): |a - b|
 * folded into [0, pi]... as the ROM computes it: if |a - b| > pi the
 * result is (b - a when a > b, else a - b) + 2pi, otherwise |a - b|.
 * Callers in src/game/main.c, nme.c declare
 * `f32 angleDist(f32, f32)`.
 * More: notes/matching/maths.md. */
f32 angleDist(f32 a, f32 b) {
    f32 d = a - b;

    if ((d > 0.0f ? d : -d) > 3.141592654) {
        return ((a > b) ? b - a : d) + 6.283185308;
    }
    return d > 0.0f ? d : -d;
}

/* Signed angle difference a - b wrapped into (-pi, pi]. Callers in
 * src/game/screen.c / landload.c declare `f32 angleDiff(f32, f32)`.
 * More: notes/matching/maths.md. */
f32 angleDiff(f32 a, f32 b) {
    f32 d = a - b;

    if (d > -3.141592654 && d <= 3.141592654) {
        return d;
    }
    if (d > 3.141592654) {
        return a - b - 6.283185308;
    }
    return a + 6.283185308 - b;
}

/* Normalise v in place (no-op on the zero vector).
 * More: notes/matching/maths.md. */
void vec3Normalize(Vec3f *v) {
    f32 len = sqrtf(v->x * v->x + v->y * v->y + v->z * v->z);

    if (len != 0.0f) {
        v->x /= len;
        v->y /= len;
        v->z /= len;
    }
}

/* The XZ form of vec3Normalize: normalise (x, z) in place, y untouched.
 * More: notes/matching/maths.md. */
void vecXZNormalize(Vec3f *v) {
    f32 len = sqrtf(v->x * v->x + v->z * v->z);

    if (len != 0.0f) {
        v->x /= len;
        v->z /= len;
    }
}

/* Snap *p to exactly 0 when |*p| < 0.0001.
 * More: notes/matching/maths.md. */
void snapToZero(f32 *p) {
    if ((*p > 0.0f ? *p : -*p) < 0.0001) {
        *p = 0.0f;
    }
}

/* Wrap an angle once into [0, 2pi): subtract 2pi if above it, then add 2pi
 * if negative. Callers in src/game/nme.c, nmetype.c,
 * landload.c declare `f32 angleWrap(f32 a)`.
 * More: notes/matching/maths.md. */
f32 angleWrap(f32 a) {
    a = (a > 6.283185308) ? a - 6.283185308 : a;
    return (a < 0.0f) ? a + 6.283185308 : a;
}

/* sinf((t + offset) / period): one sample of a sine wave of the given
 * period, at integer time t plus a float phase offset. Every caller
 * multiplies the result by an amplitude, e.g. src/game/draw.c's
 * `sineWave(20.0f, (f32)..., gModeFrames) * 8.0f` and
 * src/game/screen.c's `(sineWave(2.0f, gModeFrames / 3.0f, 0) + 1.0f)`
 * (gModeFrames is a frame counter there).
 * More: notes/matching/maths.md. */
f32 sineWave(f32 period, f32 offset, s32 t) {
    return sinf((t + offset) / period);
}

/* Reset the matrix stack (gMtxStack, see the MtxStack note above): top = 0,
 * every entry of every slot zeroed, then slot 0 set to the identity.
 * Called from src/game/main.c.
 * More: notes/matching/maths.md. */
void mtxStackInit(void) {
    s32 i;
    s32 j;
    s32 k;

    gMtxStack.top = 0;
    for (i = 0; i < 20; i++) {
        for (j = 0; j < 4; j++) {
            for (k = 0; k < 4; k++) {
                gMtxStack.stack[i].m[j][k] = 0;
            }
        }
    }
    gMtxStack.stack[0].m[0][0] = 1.0f;
    gMtxStack.stack[0].m[1][1] = 1.0f;
    gMtxStack.stack[0].m[2][2] = 1.0f;
    gMtxStack.stack[0].m[3][3] = 1.0f;
}

/* Load matrix m into the current stack slot (clamping a negative top to
 * 0 first): s.stack[s.top] = *m.
 * More: notes/matching/maths.md. */
void mtxStackLoad(MtxF *m) {
    if (gMtxStack.top < 0) {
        gMtxStack.top = 0;
    }
    gMtxStack.stack[gMtxStack.top] = *m;
}

/* Push: ++s.top, copy m into the new slot, then multiply it by the slot
 * below -- stack[i] = m * stack[i-1] via guMtxCatF. src/game/draw.c
 * declares it `mtxStackPush(f32 *m)`.
 * More: notes/matching/maths.md. */
void mtxStackPush(MtxF *m) {
    u8 i = ++gMtxStack.top;

    gMtxStack.stack[i] = *m;
    guMtxCatF(gMtxStack.stack[i].m, gMtxStack.stack[i - 1].m, gMtxStack.stack[i].m);
}

/* Pop: --s.top, reporting "MatrixStack underflow" through the debug
 * print path first when the stack is already empty (top == -1).
 * src/game/draw.c declares it `mtxStackPop(void)`.
 * More: notes/matching/maths.md. */
void mtxStackPop(void) {
    if (gMtxStack.top == -1) {
        debugPrint(sprintf(gDebugBuf, "MatrixStack underflow\n"));
        debugCrash("POP MATRIX");
    }
    gMtxStack.top--;
}

/* Copy the top-of-stack matrix out to the "current" matrix:
 * s.cur = s.stack[s.top]. (D_80284D74, s.cur, is what the still-asm
 * renderers in draw.c hand on.)
 * More: notes/matching/maths.md. */
void mtxStackCopyTop(void) {
    Vec3f unused;

    gMtxStack.cur = gMtxStack.stack[gMtxStack.top];
}

/* Rotate src by quaternion q into dst: quatToAxisAngle (still asm) converts q
 * into a 16-byte stack temporary, which vec3RotateAxisAngle (below) then
 * applies to src. src/game/levplat.c declares it
 * `vec3RotateQuat(Vec3 *dst, Vec3 *src, Quat *q)` (collide.c's
 * `(Vec3f *, Unk58 *, f32 *)` is the same call with looser types).
 * More: notes/matching/maths.md. */
void vec3RotateQuat(Vec3f *dst, Vec3f *src, Quat *q) {
    Quat t;

    quatToAxisAngle(&t, q);
    vec3RotateAxisAngle(dst, src, &t);
}

/* Rotate src about the unit axis q->xyz by the angle q->w into dst
 * (Rodrigues by decomposition): par is src's projection on the axis, perp
 * the remainder, cr = axis x perp rescaled to |perp|; then
 * dst = par + cos(w) * perp + sin(w) * cr. A src on the axis (|perp| == 0)
 * is copied straight through. vec3RotateQuat above calls it with the
 * axis-angle quatToAxisAngle builds.
 * More: notes/matching/maths.md. */
void vec3RotateAxisAngle(Vec3f *dst, Vec3f *src, Quat *q) {
    Vec3f par;
    Vec3f perp;
    Vec3f cr;
    f32 f;
    f32 m;
    f32 c;
    f32 s;

    f = src->x * q->xyz.x;
    f += src->y * q->xyz.y;
    f += src->z * q->xyz.z;
    par.x = f * q->xyz.x;
    par.y = f * q->xyz.y;
    par.z = f * q->xyz.z;
    perp.x = src->x - par.x;
    perp.y = src->y - par.y;
    perp.z = src->z - par.z;
    cr.x = q->xyz.y * perp.z - q->xyz.z * perp.y;
    cr.y = q->xyz.z * perp.x - q->xyz.x * perp.z;
    cr.z = q->xyz.x * perp.y - q->xyz.y * perp.x;
    f = sqrtf(perp.x * perp.x + perp.y * perp.y + perp.z * perp.z);
    if (f == 0.0f) {
        *dst = *src;
        return;
    }
    m = sqrtf(cr.x * cr.x + cr.y * cr.y + cr.z * cr.z);
    if (m != 0.0f) {
        f /= m;
        cr.x *= f;
        cr.y *= f;
        cr.z *= f;
    }
    c = cosf(q->w);
    s = sinf(q->w);
    dst->x = par.x + c * perp.x + s * cr.x;
    dst->y = par.y + c * perp.y + s * cr.y;
    dst->z = par.z + c * perp.z + s * cr.z;
}

/* The rotation quaternion taking +Y onto the unit vector dir: axis
 * Y x dir = (dir.z, 0, -dir.x) normalised, angle acos(dir.y). The axis is
 * built without a square root of x^2 + z^2: its z is +-sqrt(1 / (z^2/x^2 +
 * 1)) (negative when dir.x > 0), its x is -dir.z * az / dir.x. When dir.x is
 * 0 the axis is +-X by the sign of dir.z; when dir is vertical the result is
 * the identity (dir.y > 0) or a half turn about Z. q->y is always 0.
 * notes/nearmiss/func_801A77D8_185of187.c calls it `quatFromUp(&q, dir)`.
 * More: notes/matching/maths.md. */
void quatFromUp(Quat *q, Vec3f *dir) {
    if (dir->x != 0.0f) {
        q->xyz.z = sqrtf(1.0f / (dir->z * dir->z / (dir->x * dir->x) + 1.0f));
        if (dir->x > 0.0f) {
            q->xyz.z = -q->xyz.z;
        }
        q->xyz.x = -(dir->z * q->xyz.z) / dir->x;
        q->w = acosTable(dir->y) / 2.0f;
        q->xyz.x *= sinf(q->w);
        q->xyz.z *= sinf(q->w);
        q->w = cosf(q->w);
    } else if (dir->z != 0.0f) {
        q->xyz.z = 0.0f;
        q->w = acosTable(dir->y) / 2.0f;
        if (dir->z > 0.0f) {
            q->xyz.x = sinf(q->w);
        } else {
            q->xyz.x = -sinf(q->w);
        }
        q->w = cosf(q->w);
    } else if (dir->y > 0.0f) {
        q->xyz.x = 0.0f;
        q->xyz.z = 0.0f;
        q->w = 1.0f;
    } else {
        q->xyz.x = 0.0f;
        q->xyz.z = -1.0f;
        q->w = 0.0f;
    }
    q->xyz.y = 0.0f;
}

/* The orientation of an actor standing on a surface with normal n: its yaw
 * about +Y (taken from the global axis-angle gUpAxisAngle, whose angle is set
 * here from a->unk78.y) followed by the tilt that takes +Y onto n. The tilt
 * axis is the horizontal perpendicular of n, normalised, and its angle
 * acos(n->y); a normal pointing straight down has no such axis, so that
 * case turns half a circle about +X and mirrors the yaw (2pi - yaw,
 * wrapped). src/game/player.c calls it with (Actor *, Quat *, Plane *);
 * the normal is the plane's first member.
 * More: notes/matching/maths.md. */
void quatFromYawAndNormal(Actor *a, Quat *out, Vec3f *n) {
    Quat ax;
    Quat r;
    Vec3f v;

    if (n->y == -1.0f) {
        gUpAxisAngle.w = angleWrap(6.283185308 - a->rot.y);
        ax.w = 3.1415927f;
        ax.xyz.x = 1.0f;
        ax.xyz.y = 0.0f;
        ax.xyz.z = 0.0f;
    } else {
        gUpAxisAngle.w = a->rot.y;
        vecXZCopy(&v, n);
        v.y = 0.0f;
        vecXZNormalize(&v);
        vecXZPerp(&ax.xyz, &v);
        ax.w = acosTable(n->y);
    }
    axisAngleToQuat(out, &gUpAxisAngle);
    axisAngleToQuat(&r, &ax);
    quatMul(out, &r, out);
}

/* Initialise a sprite object (ScreenSpr, the 0x74-byte record of
 * src/game/screen.c): bind the named image, place it at (x, y) with depth
 * `depth`, scales 0x400 (= 1.0), then run screenSprBuild's setup and set the
 * alpha byte to 0xFF and the sprite's attr.
 * More: notes/matching/maths.md. */
void screenObjInit(ScreenSpr *o, char *name, s32 x, s32 y, s32 depth, s32 arg5) {
    texFind(&o->pic, crcString(name), 0);
    o->frames = 0;
    o->scaleY = 0x400;
    o->scaleX = 0x400;
    o->x = x;
    o->y = y;
    o->depth = depth;
    screenSprBuild(o);
    o->a = 0xFF;
    o->sprite.attr = arg5;
}

/* screenObjInit followed by screenSprLink(o), which links the object into
 * screen.c's depth-sorted list.
 * More: notes/matching/maths.md. */
void screenObjAdd(ScreenSpr *o, char *name, s32 x, s32 y, s32 depth, s32 arg5) {
    texFind(&o->pic, crcString(name), 0);
    o->frames = 0;
    o->scaleY = 0x400;
    o->scaleX = 0x400;
    o->x = x;
    o->y = y;
    o->depth = depth;
    screenSprBuild(o);
    o->a = 0xFF;
    o->sprite.attr = arg5;
    screenSprLink(o);
}
