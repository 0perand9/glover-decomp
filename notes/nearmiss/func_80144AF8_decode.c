/* func_80144AF8 -- 258/261 by length, 2/261 by words.
 *
 * NOT a near-miss in the usual sense: the score is low because the whole
 * function is shifted, not because the semantics are wrong. What this file is
 * worth is the decode -- every one of the 261 instructions has been read and
 * accounted for, and the C below says what the function does. Rebuilding that
 * from the disassembly is the expensive part; the remaining work is codegen
 * shape, not understanding.
 *
 * What the function does: for each triangle of the deform mesh it takes the
 * three vertices' wave pairs, measures the largest |difference| within the
 * triangle for each of the two components (e0, e1), measures the triangle's
 * largest extent in x and in z, scales those by the actor's unkBC/unkC4 when
 * non-zero, and turns the pair into a per-vertex increment. It then adds the
 * increment to all three vertices' pairs, and if any of them crossed 0x7FFF it
 * walks the three pairs back down (or up, depending on the increment's sign)
 * by the measured spread.
 *
 * Confirmed against the disassembly:
 *   * the mesh is the same Mesh/Tri/Vec3f layout func_80144F0C uses, and the
 *     outer giv again advances by 6, so tris[i].v[j] is the right spelling;
 *   * a1/a2 are f32 (mtc1 straight off the argument registers);
 *   * e0/e1 are u16 -- every comparison masks with andi 0xFFFF;
 *   * 0x7FFF lives in a register because the test is `> 0x7FFF`, which needs
 *     sltu with the constant on the left;
 *   * the two fix-up loops share one base pointer at w-4 bytes and differ only
 *     by a +2 displacement, and both count k = 1..3 downward.
 *
 * What is NOT solved -- all of it register pressure, all of it one cause:
 *   the ROM spills the three vertex pointers to 0x0/0x4/0x8(sp) (frame 0x20),
 *   and because the `mdl->unk14` pseudo is spilled too it is rematerialised as
 *   `lw 0x14($t7)` at each of the three vertex lookups. Every build here keeps
 *   that pointer in a register instead (frame 0x10-0x18, extra $s1/$s2 saves),
 *   so nothing spills and the whole body shifts. The ROM also carries THREE
 *   wave-derived pointers -- $t0 (the inner loop's cursor), $t8 (a giv for
 *   w[0]) and $t4 (a giv for w+0xA) -- where these builds produce only two.
 *   Recovering that third giv is probably the same lever as the spills: it is
 *   one more live value, and it is what tips the allocator over.
 *
 * Next thing to try: find the spelling of the inner loop that makes `w` an
 * outer-loop biv AND leaves a separate giv for the top-of-body reads. The two
 * spellings tried are `w += 2` inside the j-loop (gives two pointers, drops
 * 10 instructions) and `w[j*2]` with `w += 6` at the end (this file, gives the
 * right length but still two pointers, and hoists the 6 and 7 from the fix-up
 * indices into $s2/$s1, which the ROM does not do).
 */

#include "common.h"

typedef struct Vec3f { f32 x; f32 y; f32 z; } Vec3f;
typedef struct Tri { s16 v[3]; } Tri;

typedef struct Mesh {
    /* 0x00 */ s16    count;
    /* 0x02 */ u8     pad02[0x2];
    /* 0x04 */ Vec3f *verts;
    /* 0x08 */ Tri   *tris;
    /* 0x0C */ u8     pad0C[0x4];
    /* 0x10 */ u16   *wave;
    /* 0x14 */ u16   *base;
} Mesh;

typedef struct Mdl {
    /* 0x00 */ u8    pad00[0x14];
    /* 0x14 */ Mesh *unk14;
} Mdl;

typedef struct Skel {
    /* 0x00 */ u8   pad00[0xC];
    /* 0x0C */ Mdl *unk0C;
} Skel;

typedef struct Actor {
    /* 0x00 */ u8    pad00[0xBC];
    /* 0xBC */ f32   unkBC;
    /* 0xC0 */ f32   unkC0;
    /* 0xC4 */ f32   unkC4;
    /* 0xC8 */ Skel *unkC8;
} Actor;

extern int abs(int x);

void func_80144AF8(Actor *a, f32 sx, f32 sz) {
    Mdl *mdl;
    u16 *w;
    Vec3f *p0;
    Vec3f *p1;
    Vec3f *p2;
    f32 t;
    s32 i;
    s32 j;
    s32 k;
    s32 dx;
    s32 dz;
    s32 ax;
    s32 az;
    s32 f0;
    s32 f1;
    u16 e0;
    u16 e1;
    u16 e;

    mdl = a->unkC8->unk0C;
    w = mdl->unk14->wave;
    if (w == NULL) {
        return;
    }
    for (i = 0; i < mdl->unk14->count; i++) {
        p0 = &mdl->unk14->verts[mdl->unk14->tris[i].v[0]];
        p1 = &mdl->unk14->verts[mdl->unk14->tris[i].v[1]];
        p2 = &mdl->unk14->verts[mdl->unk14->tris[i].v[2]];
        e0 = abs(w[0] - w[2]);
        e = abs(w[0] - w[4]);
        if (e0 < e) {
            e0 = e;
        }
        e1 = abs(w[1] - w[3]);
        e = abs(w[1] - w[5]);
        if (e1 < e) {
            e1 = e;
        }
        t = p0->x - p1->x;
        dx = (0.0f < t) ? (s32)t : (s32)(-t);
        t = p0->x - p2->x;
        ax = (0.0f < t) ? (s32)t : (s32)(-t);
        if (dx < ax) {
            dx = ax;
        }
        t = p0->z - p1->z;
        dz = (0.0f < t) ? (s32)t : (s32)(-t);
        t = p0->z - p2->z;
        az = (0.0f < t) ? (s32)t : (s32)(-t);
        if (dz < az) {
            dz = az;
        }
        if (a->unkBC != 0.0f) {
            dx = (s32)((f32)dx * a->unkBC);
        }
        if (a->unkC4 != 0.0f) {
            dz = (s32)((f32)dz * a->unkC4);
        }
        if (dz != 0) {
            ax = (s32)(sx * (f32)e0 / (f32)dz);
        }
        if (dx != 0) {
            az = (s32)(sz * (f32)e1 / (f32)dx);
        }
        f0 = 0;
        f1 = 0;
        for (j = 0; j < 3; j++) {
            w[j * 2] += ax;
            if (w[j * 2] > 0x7FFF) {
                f0 = 1;
            }
            w[j * 2 + 1] += az;
            if (w[j * 2 + 1] > 0x7FFF) {
                f1 = 1;
            }
        }
        if (f0 != 0) {
            if (ax > 0) {
                for (k = 1; k < 4; k++) {
                    w[6 - 2 * k] -= e0;
                }
            } else {
                for (k = 1; k < 4; k++) {
                    w[6 - 2 * k] += e0;
                }
            }
        }
        if (f1 != 0) {
            if (az > 0) {
                for (k = 1; k < 4; k++) {
                    w[7 - 2 * k] -= e1;
                }
            } else {
                for (k = 1; k < 4; k++) {
                    w[7 - 2 * k] += e1;
                }
            }
        }
        w += 6;
    }
}
