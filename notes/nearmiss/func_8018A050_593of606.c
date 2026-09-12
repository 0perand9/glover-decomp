/* func_8018A050 -- 593/606 flat, 598/606 LCS, exact length, 13 words left.
 *
 * Draws one deferred effect request as a two-vertex-wide ribbon: it emits a
 * gDPSetPrimColor, builds a chain of n+1 points from *pos to *dir in
 * D_80298928[14], jitters the interior points by a random amount derived from
 * the segment length, converts each point plus a sideways offset into a pair
 * of Vtx in *D_80269F3C, then emits the gSPVertex and n gSP2Triangles pairs.
 * func_80189C9C is the only caller.
 *
 * All 12 call-bounded segments except the third loop are byte-exact. The 13
 * remaining words are ONE phenomenon, at two sites (0x8018A5E8 and
 * 0x8018A7C0):
 *
 *     ROM   lw   $v0,D_80269F3C / lwc1 $f0,D_80298928+$s2 /
 *           addu $a0,$s0,$v0   / trunc.w.s / mfc1 $v0 / sh $v0,0x0($a0)
 *     ours  lwc1 $f0,... / lw $v0,D_80269F3C / trunc.w.s / mfc1 $v1 /
 *           addu $a0,$s0,$v0 / sh $v1,0x0($a0)
 *
 * Same instructions, same count; the Vtx element address `addu` is three
 * insns later, which costs the converted value $v0 and puts it in $v1.
 *
 * Diagnosed from the cc1 -da trace, not guessed. Generation order is already
 * the ROM's (x.i.flow: insn 646 = the D_80269F3C load, 651 = the addu, 663 =
 * the D_80298928 load -- destination address first, as expand_assignment
 * does). sched1 moves it: x.i.sched, basic block 45, reads
 *
 *     ;; ready list at T-16: 651 (7f000001) 666 (3), now 651 666
 *
 * -- priority 0x7f000001 is adjust_priority's LAUNCH_PRIORITY, so insn 651 is
 * a birthing insn (single-assignment pseudo, live at that point) and is taken
 * the instant it becomes ready, which plants it immediately in front of its
 * first consumer. The ROM's copy is not promoted, i.e. its pseudo has
 * reg_n_sets > 1.
 *
 * The only source lever for that is assigning the address to a variable more
 * than once, and the ROM excludes it: the four colour bytes at +0xC..+0xF
 * (and +0x1C..+0x1F) each reload D_80269F3C before their `sb`, which is the
 * QImode-store cse-table wipe acting on an *array* reference. Route the six
 * 16-bit fields through a reused `Vtx *vp` and the colour bytes through
 * D_80269F3C[...] and the function grows 5 instructions and drops to 531 LCS
 * (tried: notes/nearmiss is not carrying that variant, it regressed
 * segments 0, 1, 10 and 11 at once). So the construct that would fix these 13
 * words is contradicted by the ROM's own addressing of the same object.
 *
 * Everything else in here IS established, each by measurement:
 *
 *  - all three point-chain loops use element pointers, not array subscripts;
 *    the first loop needs its own pair (`dst`, `q`) because a pointer live
 *    after the loop is not loop.c-`replaceable` and costs an inserted
 *    move-insn (+2 words, and 449 -> 582 LCS across the three loops).
 *  - `step` and the jitter amplitude are ONE f32 local. Two separate locals
 *    put the reciprocal in caller-saved $f8; the ROM has both in $f20, which
 *    only happens if they are the same pseudo. Worth 571 - 533 = 38 words.
 *  - the index is cast: `(f32)i * (5.0 / n)`, giving cvt.s.w + cvt.d.s where
 *    a plain `i` gives one cvt.d.w. Three sites, and it is the whole length
 *    error (-3 -> exact).
 *  - the G_TRI2 word ORs the 0xB1000000 in LAST. Writing it first, as gbi.h's
 *    gSP2Triangles does, leaves the constant in the innermost `or`; fold's
 *    associate wants var-then-con and the ROM agrees. 10 words.
 *  - `1.4`, `0.5`, `3.0`, `5.0`, `10.0` are doubles (cvt.d.s / mul.d /
 *    cvt.s.d) and `1.0f`, `2.0f`, `8.0f`, `2147483648.0f` are floats; the two
 *    undeduplicated `10.0` entries in the pool are two source literals.
 *  - the six colour/direction components reach D_80269F3C through u8 locals,
 *    which is why every conversion is float->unsigned.
 *
 * Score with:
 *   SEGSCORE=1 bash tools/try_match.sh \
 *       notes/nearmiss/func_8018A050_593of606.c func_8018A050 '-O2 -G0'
 */
#include "common.h"

typedef struct Vec3f {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
} Vec3f;

typedef struct Gfx {
    u32 w0;
    u32 w1;
} Gfx;

typedef struct {
    /* 0x00 */ s16 x;
    /* 0x02 */ s16 y;
    /* 0x04 */ s16 z;
    /* 0x06 */ s16 flag;
    /* 0x08 */ s16 u;
    /* 0x0A */ s16 v;
    /* 0x0C */ u8 r;
    /* 0x0D */ u8 g;
    /* 0x0E */ u8 b;
    /* 0x0F */ u8 a;
} Vtx;

extern Gfx *D_80202240;
extern Vtx *D_80269F3C;
extern Vec3f D_80298928[14];
extern f32 D_8028F95C;

f32 sqrtf(f32 x);
extern s32 func_80147000(u32 n);
extern void func_801490AC(Vec3f *dst, Vec3f *src, f32 angle);

void func_8018A050(Vec3f *pos, Vec3f *dir, u8 r, u8 g, u8 b, s16 n, s16 flags, f32 scale, f32 width) {
    Vec3f sp10;
    s32 i;
    f32 step;
    Vec3f *p;
    Vec3f *q;
    Vec3f *dst;

    { Gfx *gp = D_80202240++; gp->w0 = 0xFA000000; gp->w1 = (r << 24) | (g << 16) | (b << 8) | 0xFF; }
    step = 1.0f / n;
    D_80298928[0] = *pos;
    D_80298928[n] = *dir;
    sp10.x = dir->x - pos->x;
    sp10.y = dir->y - pos->y;
    sp10.z = dir->z - pos->z;
    sp10.x = sp10.x * step;
    sp10.y = sp10.y * step;
    sp10.z = sp10.z * step;
    for (i = 1; i < n + 1; i++) {
        dst = &D_80298928[i];
        q = &D_80298928[i - 1];
        dst->x = q->x + sp10.x;
        dst->y = q->y + sp10.y;
        dst->z = q->z + sp10.z;
    }
    step = sqrtf(sp10.x * sp10.x + sp10.y * sp10.y + sp10.z * sp10.z) * 1.4 * scale;
    for (i = 1; i < n; i++) {
        if (flags & 4) {
            sp10.x = func_80147000((u32)step) - step / 2.0f;
            sp10.y = func_80147000((u32)step) - step / 2.0f;
            sp10.z = func_80147000((u32)step) - step / 2.0f;
        } else if (flags & 8) {
            sp10.x = -func_80147000((u32)step);
            sp10.y = -func_80147000((u32)step);
            sp10.z = -func_80147000((u32)step);
        } else {
            sp10.x = func_80147000((u32)step);
            sp10.y = func_80147000((u32)step);
            sp10.z = func_80147000((u32)step);
        }
        if (i == 1 || i == n - 1) {
            sp10.x = sp10.x * 0.5;
            sp10.y = sp10.y * 0.5;
            sp10.z = sp10.z * 0.5;
        }
        p = &D_80298928[i];
        p->x = p->x + sp10.x;
        p->y = p->y + sp10.y;
        p->z = p->z + sp10.z;
    }
    for (i = 0; i < n + 1; i++) {
        D_80269F3C[i * 2].x = D_80298928[i].x;
        D_80269F3C[i * 2].y = D_80298928[i].y;
        D_80269F3C[i * 2].z = D_80298928[i].z;
        D_80269F3C[i * 2].flag = 0;
        D_80269F3C[i * 2].u = 0;
        D_80269F3C[i * 2].v = (i & 1) ? 0x200 : 0;
        D_80269F3C[i * 2].r = 0xFF;
        D_80269F3C[i * 2].g = 0xFF;
        D_80269F3C[i * 2].b = 0xFF;
        D_80269F3C[i * 2].a = 0xFF;
        if (flags & 1) {
            sp10.x = (f32)i * (5.0 / n) + 3.0;
        } else if (flags & 2) {
            if (i < n / 2) {
                sp10.x = (f32)i * (10.0 / n) + 3.0;
            } else {
                sp10.x = (f32)(n - i) * (10.0 / n) + 3.0;
            }
        } else {
            sp10.x = 8.0f;
        }
        sp10.x = sp10.x * width;
        sp10.y = 0.0f;
        sp10.z = 0.0f;
        func_801490AC(&sp10, &sp10, D_8028F95C);
        p = &D_80298928[i];
        sp10.x = sp10.x + p->x;
        sp10.y = sp10.y + p->y;
        sp10.z = sp10.z + p->z;
        D_80269F3C[i * 2 + 1].x = sp10.x;
        D_80269F3C[i * 2 + 1].y = sp10.y;
        D_80269F3C[i * 2 + 1].z = sp10.z;
        D_80269F3C[i * 2 + 1].flag = 0;
        D_80269F3C[i * 2 + 1].u = 0x200;
        D_80269F3C[i * 2 + 1].v = (i & 1) ? 0x200 : 0;
        D_80269F3C[i * 2 + 1].r = 0xFF;
        D_80269F3C[i * 2 + 1].g = 0xFF;
        D_80269F3C[i * 2 + 1].b = 0xFF;
        D_80269F3C[i * 2 + 1].a = 0xFF;
    }
    { Gfx *gp = D_80202240++;
      gp->w0 = 0x04000000 | ((((i * 2) << 10) | (16 * (i * 2) - 1)) & 0xFFFF);
      gp->w1 = (u32)D_80269F3C; }
    D_80269F3C += i * 2;
    for (i = 0; i < n; i++) {
        { Gfx *gp = D_80202240++;
          gp->w0 = ((((i * 2) * 2) & 0xFF) << 16)
                 | ((((i * 2 + 2) * 2) & 0xFF) << 8)
                 | (((i * 2 + 1) * 2) & 0xFF)
                 | 0xB1000000;
          gp->w1 = ((((i * 2 + 2) * 2) & 0xFF) << 16)
                 | ((((i * 2 + 3) * 2) & 0xFF) << 8)
                 | (((i * 2 + 1) * 2) & 0xFF); }
        { Gfx *gp = D_80202240++;
          gp->w0 = ((((i * 2) * 2) & 0xFF) << 16)
                 | ((((i * 2 + 1) * 2) & 0xFF) << 8)
                 | (((i * 2 + 2) * 2) & 0xFF)
                 | 0xB1000000;
          gp->w1 = ((((i * 2 + 2) * 2) & 0xFF) << 16)
                 | ((((i * 2 + 1) * 2) & 0xFF) << 8)
                 | (((i * 2 + 3) * 2) & 0xFF); }
    }
}
