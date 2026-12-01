/* NEAR-MISS, func_8014A040 (vram 0x8014A040, code_80147000): 257/264,
 * length exact:
 *   AS_OPT=-O1 tools/try_match.sh-by-name <this> func_8014A040 '-O2 -G0'
 *   (try_match.sh compares the FIRST function; this file defines the four
 *   __inline helpers first -- use a by-name variant such as
 *   /tmp/opencode/small-801A6820/tm.sh)
 *
 * WHAT IT IS: src/code_8015C350.c's func_801628F4 with every helper call
 * expanded in place -- the actor's yaw quaternion from the global
 * axis-angle D_801ED3E0 (its w set from a->unk78.y, or 2pi - yaw wrapped by
 * func_801496C8's body when the surface normal points straight down),
 * pre-multiplied by the tilt taking +Y onto the normal (axis = perp of the
 * normal's XZ part normalised, angle = acos(n->y) by func_80147114's body).
 * Callers: code_80165340.c `func_8014A040(Actor *, Quat *, Plane *)`; the
 * normal is the plane's first member, so Vec3f * here.
 *
 * THE COPIES IN THE ROM: func_80149318 (XZ copy, then v.y = 0 -- the store
 * order x, z, y is what puts `sw $zero,0x34` after the sqrt, 251 -> 257),
 * func_80149604, func_801470F8 and func_801488C0 have no literals, so they
 * are __inline callees (the definitions in src/code_80147000.c would take
 * `__inline`; non-static, so their out-of-line copies are still emitted).
 * func_801496C8, func_80147114 and func_80148C3C (twice) read their own
 * pool entries here (D_801063F8/D_80106400, D_80106410..2C, D_80106430), so
 * they are written out, as in func_80147460 / func_80149C4C. The two
 * func_80148C3C copies are block-scoped (one shared half/s pair puts 2.0f in
 * $f20 and half/s in $f22/$f24: 213 -> 237). D_80106430 is loaded once and
 * kept in $f22 across four calls, so the literals are `extern const`.
 *
 * WHAT IS LEFT (7 words, all in the straight-down arm, 8014A0B4..8014A10C):
 * the ROM's wrap keeps THREE values -- the argument 2pi - yaw ($f4), the
 * wrapped value ($f2; `mov.s $f2,$f4` in the bc1fl slot on the not-greater
 * path) and the result ($f4, `mov.s $f4,$f2` before the `< 0` test) -- and
 * its 0.0f ($f0) is dead before ax.y/ax.z are stored with `sw $zero`.
 * Here the wrapped value lands in $f0 and the 0.0f in $f6, which cse then
 * reuses for the two ax stores (swc1 $f6). The spelling below (a ternary
 * into w, copied into ang) is the only one of 40 measured (4 shapes of the
 * first step x 5 of the second, ax stores before/after) that keeps all
 * three values; every other one is 237 or a length mismatch. A real
 * `__inline` func_801496C8 (diagnostic: its externs pointed at this pool)
 * gives 263 words, one short (259/264 LCS): it lacks the `mov.s $f2,$f4`
 * copy -- the inliner does NOT reproduce the three values either, so
 * the original's shape here is still unknown. The `ang = w` copy exists
 * only to keep a third value and would not be admissible as is.
 */
#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

extern f32 sqrtf(f32);
extern f32 sinf(f32);
extern f32 cosf(f32);
extern s32 sprintf(void *buf, void *fmt, ...);
extern u16 D_801D41D0[];
extern char D_80106184[];
extern char D_8010618C[];
extern const f32 D_801063F4;
extern const f64 D_801063F8;
extern const f64 D_80106400;
extern const f32 D_80106408;
extern const f32 D_8010640C;
extern const f64 D_80106410;
extern const f64 D_80106418;
extern const f64 D_80106420;
extern const f32 D_80106428;
extern const f32 D_8010642C;
extern const f32 D_80106430;

__inline void func_801470F8(Vec3f *dst, Vec3f *src) {
    dst->x = src->z;
    dst->y = 0.0f;
    dst->z = -src->x;
}

__inline void func_801488C0(Quat *dst, Quat *a, Quat *b) {
    Quat t;

    t.w = a->w * b->w - (a->xyz.x * b->xyz.x + a->xyz.y * b->xyz.y + a->xyz.z * b->xyz.z);
    t.xyz.x = a->w * b->xyz.x + b->w * a->xyz.x + a->xyz.y * b->xyz.z - a->xyz.z * b->xyz.y;
    t.xyz.y = a->w * b->xyz.y + b->w * a->xyz.y + a->xyz.z * b->xyz.x - a->xyz.x * b->xyz.z;
    t.xyz.z = a->w * b->xyz.z + b->w * a->xyz.z + a->xyz.x * b->xyz.y - a->xyz.y * b->xyz.x;
    *dst = t;
}

__inline void func_80149318(Vec3f *dst, Vec3f *src) {
    dst->x = src->x;
    dst->z = src->z;
}

__inline void func_80149604(Vec3f *v) {
    f32 len = sqrtf(v->x * v->x + v->z * v->z);

    if (len != 0.0f) {
        v->x /= len;
        v->z /= len;
    }
}

void func_8014A040(Actor *a, Quat *out, Vec3f *n) {
    Quat ax;
    Quat r;
    Vec3f v;

    if (n->y == D_801063F4) {
        f32 h = D_801063F8 - a->unk78.y;
        f32 w;
        f32 ang;

        w = (h > D_801063F8) ? h - D_801063F8 : h;
        ang = w;
        if (ang < 0.0f) {
            ang += D_80106400;
        }
        D_801ED3E0.w = ang;
        ax.w = D_80106408;
        ax.xyz.x = D_8010640C;
        ax.xyz.y = 0.0f;
        ax.xyz.z = 0.0f;
    } else {
        f32 y;
        u16 *t;
        f32 c;

        D_801ED3E0.w = a->unk78.y;
        func_80149318(&v, n);
        v.y = 0.0f;
        func_80149604(&v);
        func_801470F8(&ax.xyz, &v);
        y = n->y;
        t = D_801D41D0;
        if (y > D_80106410) {
            func_80139D70(sprintf(D_8025D578, D_80106184, y));
            func_80139D94(D_8010618C);
        }
        if (y < D_80106418) {
            func_80139D70(sprintf(D_8025D578, D_80106184, y));
            func_80139D94(D_8010618C);
        }
        if (y == D_80106420) {
            c = 0.0f;
        } else {
            t += (s32)(y * D_80106428) + 10000;
            c = *t / D_8010642C;
        }
        ax.w = c;
    }
    {
        f32 half = D_801ED3E0.w / D_80106430;
        f32 s = sinf(half);

        out->w = cosf(half);
        out->xyz.x = s * D_801ED3E0.xyz.x;
        out->xyz.y = s * D_801ED3E0.xyz.y;
        out->xyz.z = s * D_801ED3E0.xyz.z;
    }
    {
        f32 half = ax.w / D_80106430;
        f32 s = sinf(half);

        r.w = cosf(half);
        r.xyz.x = s * ax.xyz.x;
        r.xyz.y = s * ax.xyz.y;
        r.xyz.z = s * ax.xyz.z;
    }
    func_801488C0(out, &r, out);
}
