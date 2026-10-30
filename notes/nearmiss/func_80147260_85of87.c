/* NEAR-MISS, func_80147260 (vram 0x80147260, code_80147000): table acosf
 * WITH linear interpolation -- the companion of func_80147114 (same u16
 * table D_801D41D0, same 10000/20000 scales). Best measured 85/87 (length
 * exact) with this exact text:
 *   AS_OPT=-O1 SEGSCORE=1 tools/try_match.sh <this> func_80147260 '-O2 -G0'
 * Remaining diff: the two words at 80147384/80147390 -- the ROM computes
 * a*(1-f) into a FRESH register ($f2) and then add.s $f4,$f2,$f0; this text
 * gets the product into a's own $f4. Established on the way (each measured):
 *  - `extern const f32 D_801061C0` (1.0f) is what keeps 1.0 in $f22 across
 *    the func_80139D94 call (the ROM loads it once, at 8014726C); a plain
 *    extern reloads it after the call -> length 88.
 *  - the range test is BITWISE `(x > 1) | (x < -1)` (the ROM materialises
 *    both flags and `or`s them).
 *  - `a = *t; a /= D_801061D4;` (two statements) puts the u16 conversion
 *    straight into a's register: 72 -> 78.
 *  - single return of `a` at the end (shared mov.s $f0,$f4 at 80147394).
 *  - last-arm spellings: single expression a = a*(1-f) + b*f -> 78 (20000.0f
 *    moves to $f6); `a *= 1-f; a += b*f;` -> 85; `g = a*(1-f); a = g+b*f`
 *    with `g = 1-f; a *= g;` in the i==10000 arm -> 85 (this file);
 *    `b *= f; a = a*(1-f) + b` -> 86 insn. Return-variable / early-return
 *    restructurings: 57..72.
 * NOT LANDABLE AS-IS in any case until D_801061C0 is spelled to the repo's
 * taste (const extern) -- flagged, not decided. */
typedef float f32; typedef double f64; typedef int s32; typedef unsigned short u16;
typedef unsigned char u8;
extern s32 sprintf(void *buf, void *fmt, ...);
extern void func_80139D94(void *arg0);
extern const f32 D_801061C0;
extern f32 D_801061C4, D_801061D0, D_801061D4;
extern f64 D_801061C8;
extern char D_801061B4[];
extern u16 D_801D41D0[];
f32 func_80147260(f32 x) {
    u16 *t = D_801D41D0;
    s32 i;
    f32 f;
    f32 a;
    f32 b;
    f32 g;

    if ((x > D_801061C0) | (x < D_801061C4)) {
        func_80139D94(D_801061B4);
    }
    i = x * D_801061C8;
    if (i == 10000) {
        return 0.0f;
    }
    f = x * D_801061D0;
    t += i + 10000;
    a = *t;
    a /= D_801061D4;
    if (f > i) {
        f -= i;
        i++;
        if (i == 10000) {
            g = D_801061C0 - f;
            a *= g;
        } else {
            b = D_801D41D0[i + 10000] / D_801061D4;
            g = a * (D_801061C0 - f);
            a = g + b * f;
        }
    }
    return a;
}
