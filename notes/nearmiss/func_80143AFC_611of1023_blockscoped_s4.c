/* SESSION 4 BASE -- func_80143AFC, 611/1023 whole-function, 838/1023
 * segment-aligned (up from 786 for the session-3 blockscoped file).  Derived
 * from notes/nearmiss/func_80143AFC_611of1023_blockscoped.c, whose header note
 * below still applies: this is the per-site block-scoped `Gfx *` shape, which
 * is the length-correct one.  Use the segment table, not the whole-function
 * word count: the remaining 13-instruction deficit (segments 14 and 15, the
 * closed cse negative result) shifts every later word and pins the aggregate
 * at 611 no matter what else improves.
 *
 * SESSION 4 CHANGES, both in the Sub[] loop, worth +52 segment-aligned words:
 *
 *  1. The alpha clamp is a conditional EXPRESSION, not an if/else:
 *         m->sub[k].unk04->unk20 = (sa < 0x100) ? sa : 0xFF;
 *     `expand_assignment` expands the lvalue before the rhs, so the
 *     `lw $a1,0x4($v0)` that computes `part` lands in the block BEFORE the
 *     clamp branch.  That is what lets reorg fill the *next* branch's delay
 *     slot with `sb $v1,0x20($a1)` (ROM 80144838/8014483C), which is the
 *     +1-instruction diff session 3 had localised but not explained.  The
 *     if/else spelling puts the address in the merge block, so the `sb` has
 *     nothing movable before it and gcc emits a `nop`.
 *     Polarity matters and is counter-intuitive: `(sa < 0x100) ? sa : 0xFF`
 *     is right, `(sa >= 0x100) ? 0xFF : sa` is 3 words worse and +2 long.
 *     Two separate stores in two arms is +6 long (no cross-jump merge).
 *
 *  2. The following flag test is spelled with the arms swapped:
 *         if (sa >= 0xFF) { ... &= 0xFE; } else { ... |= 1; }
 *     gcc emits `jumpifnot(cond) -> else_label`, so the ROM's
 *     `slti $v0,$a0,0xFF; bnez $v0, <the |=1 arm>` is the `>=` spelling with
 *     the `&= 0xFE` arm as the fallthrough.  Worth 3 words and it makes
 *     segment 17 exact.  (Same idiom the decode note records for `nPos >= 2`.)
 *
 *  3. The Sub[] loop's alpha is its OWN variable (`sa`), not the `alpha` the
 *     D_801EC878 block uses.  One shared variable is one pseudo and therefore
 *     one hard register; the ROM has the display-list alpha in $a2 and the
 *     Sub[] alpha in $a0, so they cannot be the same variable.  Sharing it
 *     costs 3 words in segment 10.  Likewise the clamp value is a compiler
 *     temp ($v1 in the ROM), not the `dt` the interpolation uses: giving `dt`
 *     that extra use lengthens its range and moves it off $v1.
 *
 * Segment 16 went 40/93 -> 91/93 and is now exact apart from the sx/sy FP
 * register assignment described below.  Segments still differing, all
 * register-allocation, no length error:
 *
 *   seg  0   383/457   the three interpolation blocks (63 words, 21 each,
 *                      identical at all three sites) + 4 words of FP regs
 *   seg  2   4 words   m->unk3C wants $a0, we give $v0
 *   seg  4   4 words   same site, scale arm
 *   seg  6   1 word    pz: ROM $f24, ours $f28
 *   seg  8   3 words   sx/sy/sz FP rotation
 *   seg 13   3 words   D_801EC87C/D_80263ABC block
 *   seg 16   2 words   sx/sy FP rotation
 *   seg 18   2 words   m->unk3C wants $a0
 *   seg 20   3 words   sx/sy/sz FP rotation
 *
 * THE FP REGISTER ROTATION (13-14 words, segments 0/6/8/16/20).  Six
 * call-crossing FP quantities compete for five callee-saved FP registers plus
 * one GPR.  From the .greg dump of this file, pseudo = declaration order
 * (81=sx, 82=sy, 83=sz, 78=px, 79=py, 80=pz) and global.c's `allocno_compare`
 * priority floor_log2(refs)*refs/live_length reproduces the observed order
 * exactly:
 *     83 sz  8 refs/506 -> 474      81 sx  7/505 -> 277
 *     82 sy  7/505     -> 277       80 pz  4/303 -> 264
 *     78 px  3/296     -> 101       79 py  3/301 ->  99
 * allocated in that order to $f22,$f24,$f26,$f28,$f30,$s1 (lowest free first;
 * find_reg pass 0 can only reuse an already-used reg, so pass 1 takes the
 * lowest).  The ROM has sx=$f26, sy=$f22, sz=$f28, pz=$f24, px=$f30, py=$s1,
 * i.e. the order sy, pz, sx, sz, px, py.  That requires
 *     14/Lsy > 8/Lpz > 14/Lsx > 24/Lsz
 * hence Lsx > 1.75*Lpz and Lsz > 1.714*Lsx > 3*Lpz -- sz live more than three
 * times as long as pz and sx strictly longer than sy.  With `sx = sy = sz =
 * 1.0f` all three have essentially the same range, so THE CHAINED ASSIGNMENT
 * CANNOT BE THE ORIGINAL SHAPE.  Whatever is right has to split sx's and sy's
 * live lengths.  Note also that the ROM loads the 1.0f straight into $f22 =
 * sy and movs it to sx and sz, whereas `sx = sy = sz = 1.0f` loads into sz
 * (insn 24 sets the sz pseudo; insns 26 and 28 copy from it), so the innermost
 * assignment of the original chain is sy, not sz -- another sign the three are
 * not one chained statement.
 *
 * Original session-3 header follows.
 * ----------------------------------------------------------------------
 */

/* SESSION 3 NOTE -- READ THIS FIRST.  This file, not the 612 one, is the
 * length-correct source shape.  Per-site block-scoped `Gfx *` locals are what
 * the gbi `gDma1p` / `gSPSetGeometryMode` macros expand to, and the measured
 * length accounting confirms it:
 *     this file                                              1010 insn
 *     this file + one store that sets cse's `writes->all`     1024 (after
 *         subtracting the 2 words the probe store itself costs)
 *     minus the seg-16 alpha-clamp +1                         1023 EXACT
 * The 612of1023 file shares one `gfx` local across all eight display-list
 * sites and is 1015; with the same probe it lands 1028, i.e. five words long,
 * because each geometry arm then needs an `addu $aN,$vN,$zero` copy.  So
 * prefer this shape.  It scores one word lower (611 vs 612) only because of
 * the deficit's misalignment.
 *
 * The remaining 8-instruction deficit is a CLOSED NEGATIVE RESULT; the full
 * mechanism (gcc 2.7 cse.c `cse_end_of_basic_block`, `note_mem_written`,
 * `invalidate_memory`, and why no admissible C sets `writes->all` in that
 * region) is written up in notes/nearmiss/func_80143AFC_612of1023.c under
 * "SESSION 3: THE DEFICIT IS CLOSED".  Do not re-open it.
 */

/* func_80143AFC -- 125/1023. NOT close on words; what this file is worth is
 * the decode. All 1023 instructions have been read, every global and callee
 * has a type, and the overall control-flow shape below is confirmed against
 * the disassembly (the mnemonic sequence lines up end to end apart from the
 * four regions listed under "what is left" -- run the harness and compare
 * opcode sequences, not words, to see that).
 *
 * What the function is: the scene-graph node renderer. For one Mdl node it
 * samples three keyframe tracks at `t` (position at nPos/pos, scale at
 * nScale/scale, rotation at nRot/rot), builds translate * rotate * scale and
 * pushes it, emits the display-list commands (alpha, matrix load, geometry
 * mode, the mesh or the node's own Gfx), rewrites the node's Sub[] parts, and
 * recurses into unk34 (child, with the scale pushed onto the D_80269EC0
 * stack) and unk38 (sibling).
 *
 * Facts established, all of them cheap to re-lose:
 *
 *  * The frame is exactly accounted for: args 0x20 (the 7-argument
 *    func_801C565C call), then BLK locals in declaration order --
 *    Vec4f q @0x20, f32 m0[16] @0x30, m1 @0x70, m2 @0xB0, Vec3f pos @0xF0 --
 *    which is 0x100 of vars, then 8 GPR saves @0x120 and 12 FPR saves @0x140.
 *    0x20 + 0x100 + 0x20 + 0x30 = 0x170. Getting any of those wrong moves
 *    every stack reference in the function.
 *
 *  * `pos` is a Vec3f, not f32[3]. It is the out-parameter of both
 *    func_801C565C calls (&pos.x, &pos.y, &pos.z at 0x10/0x14/0x18($sp)) and
 *    it is then *assigned as a struct* to Sub.unk04->unk0C, to
 *    unk3C->cur and to func_8017DBA0()+0xB4. The ROM does those three as
 *    3 x lw + 3 x sw, which is gcc's 12-byte block move; three f32 stores
 *    give interleaved lwc1/swc1 instead. Same for
 *    `m->unk3C->unk0C = m->unk3C->cur`.
 *
 *  * The three track lookups are written out longhand, not called. Each one
 *    pools its own 1.0f (D_801060A0/A4/A8), and a fourth copy (D_8010609C) is
 *    loaded into $f22 at the top for `sx = sy = sz = 1.0f`. Those four
 *    undeduplicated 1.0f entries plus 100.0f and 255.0f are the .late_rodata
 *    this function owns, so the C has to write the literals, not externs.
 *
 *  * Each lookup is a binary search followed by a linear scan, unlike its
 *    sibling func_80145298 which only scans. The binary search's `mid` and
 *    the scan's counter are the same variable -- both live in $s0 -- so one
 *    `k` covers both; two variables put `mid` in $v1.
 *
 *  * lo/hi are s16 (sll/sra 16 at every use) and `mid` is int: the ROM has no
 *    sign extension after `sra $s0,$v1,1`, so `(lo + hi) >> 1` lands in an
 *    int. It is `>> 1`, not `/ 2`: a signed divide would add the
 *    round-toward-zero correction.
 *
 *  * Every `if (n < 2)` is written `if (n >= 2) { interpolate } else { key 0 }`.
 *    The ROM puts the one-key path out of line after the interpolating path,
 *    which is the `>=` spelling; the `<` spelling inlines the small arm and
 *    shifts the whole body. Same for D_801EC7E4, which is tested `== 0` with
 *    the display-list arm in the else.
 *
 *  * `m` lives in $s2 and the recursion's two s16 arguments in $s5/$s6, so
 *    params 3 and 4 are s16 (the tail re-extends both with sll/sra 16 before
 *    each recursive jal).
 *
 *  * func_801C5300 takes two arguments at both call sites. The second call
 *    only sets $a0 because $a1 still holds D_80263ABC from the preceding
 *    `beqz`; Ghidra renders it as a one-argument call and that is wrong.
 *
 *  * The `& 0x40` path overwrites the incoming `t` with
 *    (f32)(D_802004E0 % 40 + 1) -- the modulo is the 0x66666667 multiply.
 *    The Sub[] alpha is `m->unk0D * D_80269F38->unk26 / 100`, the 0x51EB851F
 *    multiply.
 *
 *  * The Sub[] loop reads its translation from `m->sub->unk08/0A/0C` with no
 *    index -- $s1 (the 0x18-stride giv) is not added at 0x80144870. That
 *    looks like a bug in the original; reproduce it, do not "fix" it.
 *
 *  * `if (m->nSub > 0) for (k = 0; k < m->nSub; k++)` -- the ROM's two
 *    consecutive `blez` are the redundant-guard idiom from the guide.
 *
 * What is left, in descending order of value:
 *
 *  1. The block at 0x801445F8-0x80144658 (matrix-load Gfx + D_801EC86C). The
 *     ROM is 25 instructions, this C compiles to 14: the ROM reloads
 *     D_8025D0C0, D_801EC86C and D_801EC870 where this spelling CSEs them
 *     against the func_801C5300 argument computed just above. The ROM reads
 *     D_801EC86C once into $a0 and uses that one value for both `* 0x40` and
 *     `+ 1`, so there is a temp there; the surrounding loads are separate.
 *     This region is essentially the whole 11-instruction length deficit.
 *
 *  2. `m` in $s3 instead of $s2, and sz in $f24 instead of $f28. Global
 *     allocation order; with 1000 instructions and 20 live values this needs
 *     the .greg dump read rather than guessed, exactly as the birth-order
 *     entry in the guide says.
 *
 *  3. 0x8014443C-0x80144480 (the alpha clamp) and 0x80144788-0x801447D4 (the
 *     Sub[] scale multiplies): the same instructions, scheduled differently.
 *
 *  4. The two `m->flags.h.h32` reads in the geometry-mode block: the ROM
 *     loads the halfword once into $v1 and does `andi 1` and `andi 8` off it;
 *     this C reloads it, so the two tests need to share one value.
 *
 * Reproduce with:
 *   nix-shell shell.nix --run \
 *     "bash tools/try_match.sh notes/nearmiss/func_80143AFC_decode.c \
 *      func_80143AFC '-O2 -G0'"
 */

#include "common.h"

typedef struct Vec4f { f32 x, y, z, w; } Vec4f;
typedef struct Gfx { u32 w0; u32 w1; } Gfx;
typedef struct Vec3f { f32 x; f32 y; f32 z; } Vec3f;
typedef struct Tri { s16 v[3]; } Tri;
typedef struct Wave { u16 a; u16 b; } Wave;

typedef struct Mesh {
    /* 0x00 */ s16    count;
    /* 0x02 */ u8     pad02[0x2];
    /* 0x04 */ Vec3f *verts;
    /* 0x08 */ Tri   *tris;
    /* 0x0C */ u8     pad0C[0x4];
    /* 0x10 */ Wave  *wave;
    /* 0x14 */ Wave  *base;
} Mesh;

typedef struct Key { f32 v[4]; s32 t; } Key;

typedef struct Vec3fG { f32 unk00; f32 unk04; f32 unk08; } Vec3fG;

typedef struct Part {
    /* 0x00 */ Vec3f cur;
    /* 0x0C */ Vec3f unk0C;
    /* 0x18 */ s16  unk18;
    /* 0x1A */ s16  unk1A;
    /* 0x1C */ u8   pad1C[0x4];
    /* 0x20 */ u8   unk20;
    /* 0x21 */ u8   unk21;
    /* 0x22 */ u8   pad22[0x92];
    /* 0xB4 */ Vec3f unkB4;
} Part;

typedef struct Sub {
    /* 0x00 */ u8    pad00[0x4];
    /* 0x04 */ Part *unk04;
    /* 0x08 */ s16   unk08;
    /* 0x0A */ s16   unk0A;
    /* 0x0C */ s16   unk0C;
    /* 0x0E */ s16   unk0E;
    /* 0x10 */ s16   unk10;
    /* 0x12 */ u8    pad12[0x6];
} Sub;

typedef struct Mdl {
    /* 0x00 */ u8    pad00[0xD];
    /* 0x0D */ u8    unk0D;
    /* 0x0E */ s16   nScale;
    /* 0x10 */ s16   nPos;
    /* 0x12 */ s16   nRot;
    /* 0x14 */ Mesh *unk14;
    /* 0x18 */ Gfx  *unk18;
    /* 0x1C */ Key  *scale;
    /* 0x20 */ Key  *pos;
    /* 0x24 */ Key  *rot;
    /* 0x28 */ s32   nSub;
    /* 0x2C */ Sub  *sub;
    /* 0x30 */ union { u32 w; struct { u16 h30; u16 h32; } h; } flags;
    /* 0x34 */ struct Mdl *unk34;
    /* 0x38 */ struct Mdl *unk38;
    /* 0x3C */ Part *unk3C;
} Mdl;

typedef struct Mtx { u32 m[16]; } Mtx;

typedef struct Actor {
    /* 0x00 */ u8   pad00[0x26];
    /* 0x26 */ s16  unk26;
    /* 0x28 */ u8   pad28[0x74];
    /* 0x9C */ u8   unk9C[0x80];
} Actor;

extern u8      D_801EC87C;
extern u8      D_8026A144;
extern u8      D_801EC7E2;
extern u8      D_801EC7E3;
extern u8      D_801EC7E4;
extern u8      D_801EC8E4;
extern s16     D_801EC878;
extern s16     D_801EC87A;
extern s32     D_802004E0;
extern s32     D_801EC868;
extern s32     D_801EC86C;
extern s32     D_801EC870;
extern Vec3fG  D_80263AB0;
extern Vec3fG  D_80269EC0[];
extern Mtx    *D_80263ABC;
extern Gfx    *D_80202240;
extern u8     *D_8025D0C0;
extern u8      D_80284D74[];
extern Actor  *D_80269F38;

extern void  func_801C61A0(f32 *m, f32 x, f32 y, f32 z);
extern void  func_80149834(f32 *m);
extern void  func_801C5F20(f32 *m, f32 x, f32 y, f32 z);
extern void  func_801484F0(Vec4f *q, f32 *m);
extern void  func_801498CC(void);
extern void  func_80149940(void);
extern void  func_80147704(Key *a, Key *b, f32 t, Vec4f *out);
extern void  func_801C5300(u8 *a, void *b);
extern void  func_801C565C(u8 *m, f32 x, f32 y, f32 z, f32 *ox, f32 *oy, f32 *oz);
extern void  func_801488C0(u8 *a, u8 *b, Vec4f *q);
extern u8   *func_8017DBA0(void);
extern void  func_8013A874(void);
extern void  func_80153588(Mdl *m);
extern void  func_801528E0(Mdl *m);

void func_80143AFC(Mdl *m, f32 t, s16 c, s16 d) {
    Vec4f q;
    f32 m0[16];
    f32 m1[16];
    f32 m2[16];
    Vec3f pos;
    f32 px, py, pz;
    f32 sx, sy, sz;
    f32 frac;
    s32 dt;
    s32 alpha;
    s32 sa;
    s32 k;
    s16 i0, i1;
    s16 lo, hi;
    Part *part;

    i0 = -1;
    sx = sy = sz = 1.0f;
    if (D_801EC87C == 1 || D_8026A144 == 0) {
        i1 = -1;
        if (m->nPos >= 2) {
            lo = 0;
            hi = m->nPos - 1;
            while (lo <= hi) {
                k = (lo + hi) >> 1;
                if ((f32)m->pos[k].t == t) {
                    break;
                }
                if (t < (f32)m->pos[k].t) {
                    hi = k - 1;
                } else {
                    lo = k + 1;
                }
            }
            if (lo > 0) {
                lo = lo - 1;
            }
            for (k = lo; k < m->nPos; k++) {
                if (t < (f32)m->pos[k].t) {
                    i0 = k;
                    i1 = k - 1;
                    break;
                }
            }
            if (i1 != -1) {
                dt = m->pos[i0].t - m->pos[i1].t;
                if (dt < 0) {
                    dt = -dt;
                }
                frac = (t - (f32)m->pos[i1].t) / (f32)dt;
            } else {
                i0 = m->nPos - 1;
                i1 = i0;
                frac = 1.0f;
            }
            pos.x = m->pos[i1].v[0] + (m->pos[i0].v[0] - m->pos[i1].v[0]) * frac;
            pos.y = m->pos[i1].v[1] + (m->pos[i0].v[1] - m->pos[i1].v[1]) * frac;
            pos.z = m->pos[i1].v[2] + (m->pos[i0].v[2] - m->pos[i1].v[2]) * frac;
            px = pos.x;
            py = pos.y;
            pz = pos.z;
        } else {
            px = m->pos[0].v[0];
            py = m->pos[0].v[1];
            pz = m->pos[0].v[2];
        }

        i0 = -1;
        if (m->nScale >= 2) {
            i1 = -1;
            lo = 0;
            hi = m->nScale - 1;
            while (lo <= hi) {
                k = (lo + hi) >> 1;
                if ((f32)m->scale[k].t == t) {
                    break;
                }
                if (t < (f32)m->scale[k].t) {
                    hi = k - 1;
                } else {
                    lo = k + 1;
                }
            }
            if (lo > 0) {
                lo = lo - 1;
            }
            for (k = lo; k < m->nScale; k++) {
                if (t < (f32)m->scale[k].t) {
                    i0 = k;
                    i1 = k - 1;
                    break;
                }
            }
            if (i1 != -1) {
                dt = m->scale[i0].t - m->scale[i1].t;
                if (dt < 0) {
                    dt = -dt;
                }
                frac = (t - (f32)m->scale[i1].t) / (f32)dt;
            } else {
                i0 = m->nScale - 1;
                i1 = i0;
                frac = 1.0f;
            }
            pos.x = m->scale[i1].v[0] + (m->scale[i0].v[0] - m->scale[i1].v[0]) * frac;
            pos.y = m->scale[i1].v[1] + (m->scale[i0].v[1] - m->scale[i1].v[1]) * frac;
            pos.z = m->scale[i1].v[2] + (m->scale[i0].v[2] - m->scale[i1].v[2]) * frac;
            sx = pos.x;
            sy = pos.y;
            sz = pos.z;
        } else {
            sx = m->scale[0].v[0];
            sy = m->scale[0].v[1];
            sz = m->scale[0].v[2];
        }

        if (m->nRot >= 2) {
            if (m->flags.h.h32 & 0x40) {
                t = (f32)(D_802004E0 % 40 + 1);
            }
            i0 = -1;
            i1 = -1;
            lo = 0;
            hi = m->nRot - 1;
            while (lo <= hi) {
                k = (lo + hi) >> 1;
                if ((f32)m->rot[k].t == t) {
                    break;
                }
                if (t < (f32)m->rot[k].t) {
                    hi = k - 1;
                } else {
                    lo = k + 1;
                }
            }
            if (lo > 0) {
                lo = lo - 1;
            }
            for (k = lo; k < m->nRot; k++) {
                if (t < (f32)m->rot[k].t) {
                    i0 = k;
                    i1 = k - 1;
                    break;
                }
            }
            if (i1 != -1) {
                dt = m->rot[i0].t - m->rot[i1].t;
                if (dt < 0) {
                    dt = -dt;
                }
                frac = (t - (f32)m->rot[i1].t) / (f32)dt;
            } else {
                i0 = m->nRot - 1;
                i1 = i0;
                frac = 1.0f;
            }
            func_80147704(&m->rot[i1], &m->rot[i0], frac, &q);
            func_801484F0(&q, m0);
            if (m->unk3C != NULL && m->unk3C->unk21 != 0) {
                func_801488C0(func_8017DBA0() + 0x11C, (u8 *)D_80269F38 + 0x9C, &q);
            }
        } else {
            func_801484F0((Vec4f *)m->rot, m0);
            if (m->unk3C != NULL && m->unk3C->unk21 != 0) {
                func_801488C0(func_8017DBA0() + 0x11C, (u8 *)D_80269F38 + 0x9C, (Vec4f *)m->rot);
            }
        }

        func_801C61A0(m2, px * D_80263AB0.unk00 * D_80269EC0[D_801EC868].unk00,
                          py * D_80263AB0.unk04 * D_80269EC0[D_801EC868].unk04,
                          pz * D_80263AB0.unk08 * D_80269EC0[D_801EC868].unk08);
        m0[12] = m2[12];
        m0[13] = m2[13];
        m0[14] = m2[14];
        m0[15] = m2[15];
        func_80149834(m0);
        func_801C5F20(m1, sx * D_80263AB0.unk00, sy * D_80263AB0.unk04, sz * D_80263AB0.unk08);
        func_80149834(m1);
    }

    D_801EC8E4 = 0;
    if (D_801EC7E4 == 0) {
        if (m->flags.h.h32 & 4) {
            if (D_801EC7E2 == 0) {
                D_801EC7E2 = 1;
                D_801EC8E4 = 1;
            }
        } else {
            if (D_801EC7E2 == 1) {
                D_801EC7E2 = 0;
                D_801EC8E4 = 1;
            }
        }
        if (m->flags.h.h32 & 2) {
            if (D_801EC7E3 == 0) {
                D_801EC7E3 = 1;
                D_801EC8E4 = 1;
            }
            if (m->unk18 == NULL) {
                D_801EC7E3 = 1;
            }
            frac = (f32)D_801EC87A / 100.0f * (f32)m->unk0D;
            if (255.0f < frac) {
                frac = 255.0f;
            }
            alpha = (s32)frac;
            if (alpha != D_801EC878) {
                D_801EC8E4 = 1;
            }
            D_801EC878 = alpha;
        } else {
            if (D_801EC7E3 == 1) {
                D_801EC7E3 = 0;
                D_801EC8E4 = 1;
            }
        }
        if (D_801EC8E4 != 0) {
            func_8013A874();
        }
    } else {
        {
            Gfx *g = D_80202240++;
            g->w0 = 0xFA000000;
            g->w1 = m->unk0D | 0xFFFFFF00;
        }
    }

    if (D_801EC87C == 1 || D_8026A144 == 0) {
        func_80149940();
        func_801C5300(D_80284D74, D_8025D0C0 + (D_801EC86C * 0x40 + 0x80));
        if (D_801EC87C == 1 && D_80263ABC != NULL) {
            func_801C5300(D_80284D74, D_80263ABC);
        }
    } else {
        *(Mtx *)(D_8025D0C0 + (D_801EC86C * 0x40 + 0x80)) = *D_80263ABC;
    }

    {
        Gfx *g = D_80202240++;
        g->w0 = 0x01040040;
        g->w1 = (u32)(D_8025D0C0 + (D_801EC86C * 0x40 + 0x80)) - 0x80000000;
    }
    D_801EC86C = D_801EC86C + 1;
    D_801EC870 = D_801EC870 + 1;

    if (m->unk18 != NULL) {
        {
            Gfx *g = D_80202240;
            g->w0 = 0x06000000;
            D_80202240 = g + 1;
            g->w1 = (u32)m->unk18;
        }
    } else if (m->unk14->count != 0) {
        if (m->flags.h.h32 & 1) {
            if (m->flags.h.h32 & 8) {
                Gfx *g = D_80202240++;
                g->w0 = 0xB6000000;
                g->w1 = 0x00020000;
            } else {
                Gfx *g = D_80202240++;
                g->w0 = 0xB7000000;
                g->w1 = 0x00020000;
            }
            func_80153588(m);
        } else {
            if (m->flags.h.h32 & 8) {
                Gfx *g = D_80202240++;
                g->w0 = 0xB6000000;
                g->w1 = 0x00020000;
            } else {
                Gfx *g = D_80202240++;
                g->w0 = 0xB7000000;
                g->w1 = 0x00020000;
            }
            func_801528E0(m);
        }
    }

    if (m->nSub > 0) {
        for (k = 0; k < m->nSub; k++) {
            part = m->sub[k].unk04;
            if (part != NULL) {
                part->unk18 = (s32)((f32)m->sub[k].unk0E * D_80263AB0.unk00 * sx);
                m->sub[k].unk04->unk1A = (s32)((f32)m->sub[k].unk10 * D_80263AB0.unk04 * sy);
                sa = m->unk0D * D_80269F38->unk26 / 100;
                m->sub[k].unk04->unk20 = (sa < 0x100) ? sa : 0xFF;
                if (sa >= 0xFF) {
                    m->sub[k].unk04->unk21 = m->sub[k].unk04->unk21 & 0xFE;
                } else {
                    m->sub[k].unk04->unk21 = m->sub[k].unk04->unk21 | 1;
                }
                func_801C565C(D_80284D74, (f32)m->sub->unk08, (f32)m->sub->unk0A,
                              (f32)m->sub->unk0C, &pos.x, &pos.y, &pos.z);
                part->unk0C = pos;
            }
        }
    }

    if (m->unk3C != NULL) {
        func_801C565C(D_80284D74, 0.0f, 0.0f, 0.0f, &pos.x, &pos.y, &pos.z);
        m->unk3C->unk0C = m->unk3C->cur;
        m->unk3C->cur = pos;
        if (m->unk3C->unk20 != 0) {
            part = (Part *)func_8017DBA0();
            part->unkB4 = pos;
        }
    }

    {
        Gfx *g = D_80202240++;
        g->w0 = 0xBD000000;
        g->w1 = 0;
    }
    D_801EC870 = D_801EC870 - 1;
    if (D_801EC87C == 1 || D_8026A144 == 0) {
        func_801498CC();
        if (m->unk34 != NULL) {
            D_801EC868 = D_801EC868 + 1;
            D_80269EC0[D_801EC868].unk00 = sx;
            D_80269EC0[D_801EC868].unk04 = sy;
            D_80269EC0[D_801EC868].unk08 = sz;
            func_80143AFC(m->unk34, t, c, d);
            D_801EC868 = D_801EC868 - 1;
        }
        func_801498CC();
        if (m->unk38 != NULL) {
            func_80143AFC(m->unk38, t, c, d);
        }
    }
}
