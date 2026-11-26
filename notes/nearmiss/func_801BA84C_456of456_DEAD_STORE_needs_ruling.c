/* func_801BA84C -- draws one trail.  NOT LANDED: the only spelling found that
 * is byte-exact needs a store nothing reads, and that is the contract's to
 * rule on, not this agent's.
 *
 * SCORES, all against src/code_801B7B40.c as it stands:
 *   456/456, and byte-for-byte through a full `make verify` (coverage read
 *            26.05% with it in), WITH the line marked DEAD STORE below;
 *   430/456, built 454 words, WITHOUT it and nothing else changed;
 *   441/456, built 456 words, with the remainder block moved out of the loop
 *            (while-style) instead.
 *
 * THE REMAINING DIFF without the dead store, exactly:
 *   - the ROM keeps the batch index `i` as a plain counter, `addiu $t2,$t2,
 *     0x1C` at 0x801BAE5C, and scales it at each of its two uses (`sll
 *     $v1,$t2,4` at 0x801BADE0 and 0x801BAEB4).  cc1 strength-reduces it: the
 *     two shifts go, the counter becomes a byte offset stepped by 0x1C0;
 *   - with `i` gone as a pseudo, the three collection loops' index moves from
 *     $t2 to $a3 and the constant 15 from $t3/$a3 to $t2 (register names
 *     only, in all three loops).
 *
 * DIAGNOSIS, from loop.c (gcc-2.7.2.3, strength_reduce) and the -da dumps.
 * The two `i * 16` givs are identical, so combine_givs merges them, the
 * merged benefit is 4, less 2 for the one increment, and 2 * lifetime *
 * threshold clears insn_count: "giv at 1218 reduced".  The ROM's cc1 did not
 * reduce them while it DID reduce `nv * 16 - 1` in the same loop (the $t3
 * that is initialised ahead of the loop and stepped by -0x1C0), and hoisted
 * one 0xB1000000 for both triangle loops.  So the remainder block is inside
 * the loop, `nv` is a clean biv there, and `i` is not one that loop.c would
 * reduce.  loop.c leaves it alone in exactly three cases:
 *   1. `i` is set somewhere else in the loop, so it is no biv at all
 *      (n_times_set != biv_count);
 *   2. `i` has two increments in the loop (benefit 4 - 2*2 = 0);
 *   3. only one of the two uses is inside the loop (benefit 2 - 2 = 0), which
 *      is the 441 variant and loses $t3 and the shared 0xB1000000.
 * Any store to `i` in the remainder arm gives case 1 and all 456 words.  It
 * is dead (`i` is not read again), flow deletes it, and so the ROM cannot say
 * which statement it was: `i += nv;` is this agent's guess at bookkeeping the
 * original kept symmetrical with the big batch's `i += 28;`, nothing more.
 *
 * RULED OUT (each scored):
 *   - `i += k; nv -= 28;` after the 27-step loop: 455/456, the ROM's 0x1C is
 *     an immediate and this adds the register;
 *   - `nv` reused for the triangle count: 404, `nv` stops being a biv and $t3
 *     goes;
 *   - `i` reused as the remainder's triangle counter: 407, that loop is in
 *     $a3 in the ROM;
 *   - the increments in a for-header or at the loop's foot: 427, the
 *     continue block is laid out after the remainder;
 *   - while (nv != 0), do/while, an early `return` in place of the break, an
 *     explicit `if (nv == 0) break;`: 402..430;
 *   - a separate `base` variable instead of reusing `i`: 430, same reduction.
 *
 * WHAT THE ROM DID DECIDE, and is safe to keep whichever way the ruling goes:
 *   - the two vertex buffers are one Vtx[2][30], picked by unk570 * 0x1E0;
 *   - the three collection loops are one body written three times (SEG);
 *   - gSPVertex is the F3DEX one, through gDma1p: `(n << 10) | (16n - 1)`
 *     masked once to 16 bits (`andi 0xFFFF`).  The later form masks the count
 *     to 6 bits and the size to 10 separately, which is not what the ROM has;
 *   - the loop is for (;;) with the test first: a `while (nv > 30)` is rotated
 *     and tests at the foot;
 *   - `i`, the collection loops' index, is the batch index too ($t2
 *     throughout).
 *
 * This file compiles on its own; in src/code_801B7B40.c the body goes in
 * place of the pragma with the macros above it, the types being the file's.
 */
#include "common.h"

typedef struct Vec3 { f32 x; f32 y; f32 z; } Vec3;
typedef struct Gfx { u32 w0; u32 w1; } Gfx;
typedef struct Vtx_t { s16 ob[3]; u16 flag; s16 tc[2]; u8 cn[4]; } Vtx_t;
typedef union Vtx { Vtx_t v; long long int force_structure_alignment; } Vtx;
typedef struct Seg { Vec3 unk00; Vec3 unk0C; u8 unk18; u8 unk19; } Seg;
typedef struct NodeQ {
    /* 0x000 */ struct NodeQ *prev;
    /* 0x004 */ struct NodeQ *next;
    /* 0x008 */ Seg unk008[15];
    /* 0x1B0 */ Vtx unk1B0[2][30];
    /* 0x570 */ u8 unk570;
    /* 0x571 */ u8 unk571;
    /* 0x572 */ u8 unk572;
    /* 0x573 */ u8 unk573;
    /* 0x574 */ u8 unk574;
    /* 0x575 */ u8 unk575;
    /* 0x576 */ u8 unk576;
    /* 0x577 */ u8 unk577;
} NodeQ;
extern Gfx *D_80202240;

#define G_VTX 0x04
#define G_TRI2 0xB1
#define _SHIFTL(v, s, w) ((u32)(((u32)(v) & ((0x01 << (w)) - 1)) << (s)))
#define gDma1p(pkt, c, s, l, p) \
    { \
        Gfx *_g = (Gfx *)(pkt); \
        _g->w0 = (_SHIFTL((c), 24, 8) | _SHIFTL((p), 16, 8) | _SHIFTL((l), 0, 16)); \
        _g->w1 = (u32)(s); \
    }
#define gSPVertex(pkt, v, n, v0) gDma1p(pkt, G_VTX, v, ((n) << 10) | (sizeof(Vtx) * (n) - 1), (v0) * 2)
#define __gsSP1Triangle_w1(v0, v1, v2) (_SHIFTL((v0) * 2, 16, 8) | _SHIFTL((v1) * 2, 8, 8) | _SHIFTL((v2) * 2, 0, 8))
#define __gsSP1Triangle_w1f(v0, v1, v2, flag) \
    (((flag) == 0) ? __gsSP1Triangle_w1(v0, v1, v2) : ((flag) == 1) ? __gsSP1Triangle_w1(v1, v2, v0) : __gsSP1Triangle_w1(v2, v0, v1))
#define gSP2Triangles(pkt, v00, v01, v02, flag0, v10, v11, v12, flag1) \
    { \
        Gfx *_g = (Gfx *)(pkt); \
        _g->w0 = (_SHIFTL(G_TRI2, 24, 8) | __gsSP1Triangle_w1f(v00, v01, v02, flag0)); \
        _g->w1 = __gsSP1Triangle_w1f(v10, v11, v12, flag1); \
    }

#define SEG() \
    if (n->unk008[i].unk18 == 0 && n->unk008[i].unk19 == 0) { \
        n->unk576++; \
        if (n->unk576 == 15) { \
            n->unk576 = 0; \
        } \
    } else { \
        n->unk1B0[n->unk570][nv].v.ob[0] = n->unk008[i].unk00.x; \
        n->unk1B0[n->unk570][nv].v.ob[1] = n->unk008[i].unk00.y; \
        n->unk1B0[n->unk570][nv].v.ob[2] = n->unk008[i].unk00.z; \
        n->unk1B0[n->unk570][nv].v.cn[3] = n->unk008[i].unk18; \
        nv++; \
        n->unk1B0[n->unk570][nv].v.ob[0] = n->unk008[i].unk0C.x; \
        n->unk1B0[n->unk570][nv].v.ob[1] = n->unk008[i].unk0C.y; \
        n->unk1B0[n->unk570][nv].v.ob[2] = n->unk008[i].unk0C.z; \
        n->unk1B0[n->unk570][nv].v.cn[3] = n->unk008[i].unk19; \
        nv++; \
    }

void func_801BA84C(NodeQ *n) {
    s32 i;
    s32 nv = 0;
    s32 k;
    s32 count;

    if (n->unk575 < n->unk576) {
        for (i = n->unk576; i < 15; i++) {
            SEG();
        }
        for (i = 0; i < n->unk575; i++) {
            SEG();
        }
    } else {
        for (i = n->unk576; i < n->unk575; i++) {
            SEG();
        }
    }
    i = 0;
    if (nv < 4) {
        if (n->unk577 != 0xFF) {
            n->unk577++;
        }
        return;
    }
    for (;;) {
        if (nv > 30) {
            gSPVertex(D_80202240++, &n->unk1B0[n->unk570][i], 30, 0);
            for (k = 0; k < 27; k += 2) {
                gSP2Triangles(D_80202240++, k, k + 2, k + 1, 0, k + 1, k + 2, k + 3, 0);
            }
            i += 28;
            nv -= 28;
        } else {
            if (nv != 0) {
                gSPVertex(D_80202240++, &n->unk1B0[n->unk570][i], nv, 0);
                i += nv; /* DEAD STORE -- see the header */
                count = ((nv - 4) / 2 + 1) * 2;
                for (k = 0; k < count; k += 2) {
                    gSP2Triangles(D_80202240++, k, k + 2, k + 1, 0, k + 1, k + 2, k + 3, 0);
                }
            }
            break;
        }
    }
    n->unk570 = 1 - n->unk570;
}
