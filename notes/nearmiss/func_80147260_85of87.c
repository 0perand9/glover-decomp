/* === CRACK-TIER PASS (2026-10-31): still 85/87, root cause pinned ===
 * DIAGNOSIS (from cc1 -da .lreg dumps + gcc-2.7.2.3 local-alloc.c):
 *  The 2 residual words are decided by local-alloc block_alloc in the
 *  else-arm basic block. qty_compare_1 priority =
 *    floor_log2(n_refs)*n_refs*size / (death-birth) * 10000
 *  Q1 = {mtc1/cvt of the 2nd table entry, b = /20000, b*f}: 6 refs over
 *  10 insn-halves -> 12000.  Q2 = {1-f, a*(1-f)}: 4 refs over 6 -> 13333.
 *  Q2 is allocated first and takes $f0, so the ROM's
 *  cvt->$f0 / sub->$f2 / add $f4,$f2,$f0 assignment is impossible. The ROM
 *  needs Q1 to rank first: Q1 refs >= 7 (or more, weighted), or Q2's span
 *  stretched by an invisible insn in [sub, add), or s/p made non-local.
 *
 * FOUND 87/87 BUT FORBIDDEN (not landed, recorded so nobody re-derives it):
 *    do { b = D_801D41D0[i + 10000] / D_801061D4; } while (0);
 *    a = a * (D_801061C0 - f) + b * f;
 *  The no-op loop puts b's chain at loop_depth 1, so flow weights its refs
 *  x2 (.lreg: regs 106/109/110 "used 4 times" vs 2 without the loop). Q1
 *  then outranks Q2 and the ROM allocation falls out exactly. This is a
 *  no-op construct that steers the register allocator, which the contract
 *  forbids (it is also not what the original code was). Wrapping the
 *  second statement (78/87) or both statements (73/87) does NOT match, so
 *  the effect is specific to weighting Q1 alone. Any admissible landing
 *  must raise Q1's weighted ref count, or lower Q2's priority, without a
 *  fake loop. Candidate (unmeasured): a real enclosing loop in the
 *  original source, but the ROM has no backward branch, so it is unlikely.
 *
 * TWO DISTINCT 85/87 FORMS (both length-exact):
 *  (A) this file's body (product var g in both arms): the diff is at
 *      80147354/58, where arm1 gets sub.s into $f2 and the ROM has $f0.
 *  (B) arm1 `a *= D_801061C0 - f;`, else
 *      `b = D_801D41D0[i+10000]/D_801061D4; a *= D_801061C0 - f; a += b*f;`
 *      arm1 matches the ROM exactly. The diff is 80147384 mul.s $f4,$f4,$f2
 *      (ROM $f2,$f4,$f2) and 80147390 add.s $f4,$f4,$f0 (ROM $f4,$f2,$f0).
 *
 * ADDITIONALLY RULED OUT (measured unless marked):
 *  - 162-variant combinatorial sweep (temp/no-temp b, product var,
 *    statement order, cast placement, i+1 vs i++): all <= 78.
 *  - b computed in place / inline lerp helper / `!=` arm order / common
 *    `a *= 1-f` hoisted above the branch / i+1 index forms: 53..85.
 *  - real float literals (1.0f, 20000.0f) vs `extern const`: identical
 *    allocation (const extern == RTX_UNCHANGING literal here).
 *  - (by gcc source) sub before div (r98 conflict); return-into-$f0
 *    forms; tying the int to the SF chain (MODES_TIEABLE_P SI/SF = 0,
 *    floatsisf2 is one insn, so no ref gain).
 *  - the original near-miss notes below remain valid.
 */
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
