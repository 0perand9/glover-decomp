/* NEAR-MISS, func_80147704 (vram 0x80147704, code_80147000): quaternion
 * slerp, res = slerp(from, to, t). Built 251 words vs 259; 180/259
 * LCS-aligned (SEGSCORE=1). Control flow, statement order, constants and
 * every block after the first are right up to register names.
 *
 * WHAT IT IS (Watt & Watt's slerp): pick the nearer of to / -to by
 * comparing |from - to|^2 with |from + to|^2 (the negated copy is a stack
 * Quat); cosom = 4D dot; if 1 + cosom > 1e-5: either omega = acos(cosom)
 * (func_80147260's interpolating table acos, written out with its own pool
 * D_80106208..20 and the "ACOSBETTER" diagnostic), sclp = sin((1 - t)omega)
 * / sin(omega), sclq = sin(t omega) / sin(omega), or, when 1 - cosom is
 * tiny, plain lerp weights; res = sclp*from + sclq*q. Otherwise (opposite
 * quaternions) res = the perpendicular (-y, x, -w, z) and the xyz part is
 * blended with sin((1 - t)pi/2), sin(t pi/2). Callers:
 * code_801425D0.c, code_80165340.c; func_80147B10 / func_80148000 (matched)
 * call it.
 *
 * WHAT IS LEFT -- the first block (80147750..801477DC) and what follows
 * from it:
 *  - the ROM keeps all eight loaded components live while it forms the
 *    four differences ($f22/$f24/$f26/$f22 -- callee-saved), then the four
 *    sums, loading the components in x, y, w, z order; it needs $f20..$f31
 *    (12 FP saves; t ends in $f30, to->x in $f28). Every spelling here
 *    interleaves the sums early, frees the components, and fits in
 *    $f20..$f27 (8 saves): -8 words of prologue/epilogue.
 *  - consequently the global allocation differs: the ROM has from in $s1
 *    and the acos table base in $s0, this text the reverse (same symptom
 *    as the func_801489F0 near-miss).
 *  Measured block-1 spellings (shape = instruction sequence with FP
 *  registers ignored, of 32): the single comparison below 19; distance
 *  assigned first (`d = ...; if (d < ...)`, the form that closed
 *  func_80147B10) 19 -- here it does not order the schedule; sums first 16;
 *  per-component temporaries 20; one reused `d` accumulating `da +=
 *  d * d` 26 (closest schedule, still 8 saves). None reproduces the ROM's
 *  x, y, w, z load order. Next step: cc1 -da .sched on the ROM-shaped
 *  accumulation to see what dependency puts w before z.
 */
#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

extern f32 sinf(f32);
extern u16 D_801D41D0[];
extern char D_801061B4[];
extern const f32 D_80106208;
extern const f32 D_8010620C;
extern const f32 D_80106210;
extern const f64 D_80106214;
extern const f32 D_8010621C;
extern const f32 D_80106220;
extern const f32 D_80106224;
extern const f32 D_80106228;

void func_80147704(Quat *from, Quat *to, f32 t, Quat *res) {
    Quat tmp;
    Quat *q;
    f32 cosom;
    f32 omega;
    f32 sinom;
    f32 sclp;
    f32 sclq;

    if ((from->xyz.x - to->xyz.x) * (from->xyz.x - to->xyz.x)
            + (from->xyz.y - to->xyz.y) * (from->xyz.y - to->xyz.y)
            + (from->xyz.z - to->xyz.z) * (from->xyz.z - to->xyz.z)
            + (from->w - to->w) * (from->w - to->w)
        < (from->xyz.x + to->xyz.x) * (from->xyz.x + to->xyz.x)
            + (from->xyz.y + to->xyz.y) * (from->xyz.y + to->xyz.y)
            + (from->xyz.z + to->xyz.z) * (from->xyz.z + to->xyz.z)
            + (from->w + to->w) * (from->w + to->w)) {
        q = to;
    } else {
        tmp.xyz.x = -to->xyz.x;
        tmp.xyz.y = -to->xyz.y;
        tmp.xyz.z = -to->xyz.z;
        tmp.w = -to->w;
        q = &tmp;
    }
    cosom = from->xyz.x * q->xyz.x + from->xyz.y * q->xyz.y + from->xyz.z * q->xyz.z + from->w * q->w;
    if (D_80106208 + cosom > D_8010620C) {
        if (D_80106208 - cosom > D_8010620C) {
            u16 *p = D_801D41D0;
            s32 i;
            f32 f;
            f32 a;

            if ((cosom > D_80106208) | (cosom < D_80106210)) {
                func_80139D94(D_801061B4);
            }
            i = cosom * D_80106214;
            if (i == 10000) {
                omega = 0.0f;
            } else {
                f = cosom * D_8010621C;
                p += i + 10000;
                a = *p;
                a /= D_80106220;
                if (f > i) {
                    f -= i;
                    i++;
                    if (i == 10000) {
                        a *= D_80106208 - f;
                    } else {
                        a = a * (D_80106208 - f) + D_801D41D0[i + 10000] / D_80106220 * f;
                    }
                }
                omega = a;
            }
            sinom = sinf(omega);
            sclp = sinf((D_80106224 - t) * omega) / sinom;
            sclq = sinf(t * omega) / sinom;
        } else {
            sclp = D_80106208 - t;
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
        sclp = sinf((D_80106208 - t) * D_80106228);
        sclq = sinf(t * D_80106228);
        res->xyz.x = sclp * from->xyz.x + sclq * res->xyz.x;
        res->xyz.y = sclp * from->xyz.y + sclq * res->xyz.y;
        res->xyz.z = sclp * from->xyz.z + sclq * res->xyz.z;
    }
}
