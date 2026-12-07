/* func_8014A040 (src/code_80147000.c), second line of attack: the wrap is a
 * REAL inline with LITERAL constants. 263 insns against 264, 259/264 LCS. Not
 * better than func_8014A040_257of264.c by score (that one is length-exact);
 * kept because it is the first candidate built the way the ROM says the
 * original was (notes/ALLC_MID_NOTES.md section 6), and because of what it
 * showed:
 *
 * 1. With literals, func_801496C8's landed spelling is WRONG.
 *    `if (a > 6.283185308) a -= 6.283185308; return (a < 0.0f) ? a +
 *    6.283185308 : a;` is 23/23 only against two different externs. As
 *    literals cse shares the first two and the function is 20 instructions.
 *    `r = (a > 6.283185308) ? a - 6.283185308 : a; return (r < 0.0f) ? r +
 *    6.283185308 : r;` is 23/23 with literals (so is the if/else form of the
 *    first step). That is what `wrap` below is. Whoever takes rodata
 *    ownership for this file must respell func_801496C8 this way; the same
 *    check applies to every function there that reads one value through two
 *    externs.
 * 2. The caller's `6.283185308 - a->unk78.y` and the inline's first two uses
 *    are ONE load in the ROM (0x8014A08C, D_801063F8), the `+` in the second
 *    step is its own (D_80106400): exactly what one literal in the caller and
 *    three in the inline give, and what hand-written externs had to imitate.
 * 3. With the argument held in a local (`f32 h = ...; wrap(h)`) every
 *    register up to the first branch is the ROM's (h in $f4, the double in
 *    $f0, 2pi in $f2/$f3). Passing the expression directly puts h in $f0.
 * 4. What is left: the ROM keeps the first step's result in $f2
 *    (`mov.s $f2,$f4` in the bc1fl slot, `cvt.s.d $f2,$f0`) and copies it to
 *    $f4 BEFORE the `< 0` test (`mtc1 $zero,$f0 / mov.s $f4,$f2 /
 *    c.lt.s $f4,$f0`), then adds in place. Here global-alloc gives the
 *    argument, the first step's result and the return value one register
 *    (x.i.greg: pseudo 88 conflicts with $f0 and $f2/$f3 only, so it takes
 *    $f4, and h takes $f4 after it) and both copies vanish: one instruction
 *    short. In the ROM the first step's result and the value tested are two
 *    pseudos with a copy between them that is emitted ahead of the compare.
 *    expr.c's COND_EXPR "singleton" path (X ? A + B : A: copy A to the
 *    output, test, add in place) has that shape but does not fire here,
 *    because the arms are double (`(double)r + 2pi` : `(double)r`) and the
 *    copy would be the cvt.d.s. Not resolved.
 *    Also measured, all 263 insns: the two steps as two inline helpers
 *    composed (`lo(hi(h))`, either at the call site or inside one wrapper)
 *    -- cse forwards the inner result into the outer parameter and the same
 *    single pseudo comes out (259 LCS with `h` a local, 253 without); the
 *    result held in a local before the store (253); the second step as a
 *    statement `if (r < 0.0f) r += 2pi` (the helper alone is then 19/23).
 *    What the ROM's order `mtc1 $zero,$f0 / mov.s $f4,$f2 / c.lt.s $f4,$f0`
 *    asks for, read against sched.c: the copy is a single-assignment pseudo
 *    (it is promoted together with the zero load and wins the tie as the
 *    unit-latency insn), so the `+ 2pi` arm writes a different pseudo that
 *    merely shares $f4, and the copy exists before cse1 (the compare and the
 *    add read the COPY). A parameter copy that cse does not forward is the
 *    only construct found with that description; no source that produces
 *    one was found.
 *
 * Score: bash tools/try_match.sh <this> func_8014A040 '-O2 -G0' (the helpers
 * are static here so that the object holds this one function).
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
#define D_801063F4 -1.0f
#define D_801063F8 6.283185308
#define D_80106400 6.283185308
#define D_80106408 3.1415927f
#define D_8010640C 1.0f
#define D_80106410 1.000001
#define D_80106418 -1.000001
#define D_80106420 1.0
#define D_80106428 10000.0f
#define D_8010642C 20000.0f
#define D_80106430 2.0f

static __inline void func_801470F8(Vec3f *dst, Vec3f *src) {
    dst->x = src->z;
    dst->y = 0.0f;
    dst->z = -src->x;
}

static __inline void func_801488C0(Quat *dst, Quat *a, Quat *b) {
    Quat t;

    t.w = a->w * b->w - (a->xyz.x * b->xyz.x + a->xyz.y * b->xyz.y + a->xyz.z * b->xyz.z);
    t.xyz.x = a->w * b->xyz.x + b->w * a->xyz.x + a->xyz.y * b->xyz.z - a->xyz.z * b->xyz.y;
    t.xyz.y = a->w * b->xyz.y + b->w * a->xyz.y + a->xyz.z * b->xyz.x - a->xyz.x * b->xyz.z;
    t.xyz.z = a->w * b->xyz.z + b->w * a->xyz.z + a->xyz.x * b->xyz.y - a->xyz.y * b->xyz.x;
    *dst = t;
}

static __inline void func_80149318(Vec3f *dst, Vec3f *src) {
    dst->x = src->x;
    dst->z = src->z;
}

static __inline void func_80149604(Vec3f *v) {
    f32 len = sqrtf(v->x * v->x + v->z * v->z);

    if (len != 0.0f) {
        v->x /= len;
        v->z /= len;
    }
}

static __inline f32 wrap(f32 a) {
    f32 r;
    r = (a > 6.283185308) ? a - 6.283185308 : a;
    return (r < 0.0f) ? r + 6.283185308 : r;
}

void func_8014A040(Actor *a, Quat *out, Vec3f *n) {
    Quat ax;
    Quat r;
    Vec3f v;

    if (n->y == D_801063F4) {
        f32 h = 6.283185308 - a->unk78.y;

        D_801ED3E0.w = wrap(h);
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
