/*
 * func_801A77D8 (src/code_801A6820.c) -- 185 of 187 words; the C is complete.
 *
 * BLOCKER: TOOLING, NOT THE C. The two missing words are the two
 * `c.eq.s / nop / mul.s / bc1tl / nop` sites tools/MATCHING_GUIDE.md
 * ("The hoisted multiply", "*Two sites*, both in func_801A77D8") already
 * names: sqrtf()'s NaN check with the following multiply hoisted out of the
 * annulled slot of a bc1tl. fixup_asm.py does not hoist out of bc1tl/bc1fl.
 * Without it cc1's own order comes out (bc1tl with mul.s in the slot), two
 * words short; every other word is identical once aligned (checked: after
 * the second site only relocated jal/j words differ, which is the
 * unlinked-candidate placeholder).
 *
 * MEASURED WITH notes/fixup_asm-likely-fp-branch-pads.patch applied to
 * tools/fixup_asm.py (applies with a 67-line offset): 187/187 in try_match,
 * `make verify` byte-for-byte OK with this function landed in the TU, and
 * `make objcheck` shows NO object changing other than the two this branch
 * landed functions in (code_801A6820.c.o, code_801AE510.c.o). So the patch,
 * at least for the whole current tree, changes nothing else. Not committed:
 * tools/ is outside what this task may commit. Whoever owns fixup_asm can
 * land the patch and then this function as-is.
 *
 * Choices to review when landing:
 *  - D_801F0238 is a `Vtx[]` here (compared with the caller's Vtx pointer,
 *    which goes to gSPVertex unconverted); src/code_801425D0.c declares the
 *    same address `MtxF` (it copies an identity matrix from it). The ROM here
 *    only compares the address.
 *  - Mtx is declared locally: include/PR/gu.h has it, but gu.h's
 *    `typedef f32 MtxF[4][4]` collides with structs.h's struct MtxF.
 *  - Vtx is the SDK's Vtx_t shape; only cn[3] (+0xF, the alpha) is reached.
 *  - MIN as code_80133E60.c / code_80165340.c spell it. The fold of
 *    `MIN(...) * 7.0f` into both arms is what gives the two 7.0f pool
 *    entries and the re-evaluated sqrtf.
 *  - The loop over the four vertices is written counting up; cc1 reverses it
 *    (dbra) exactly as the ROM has it.
 *
 * Insert the declarations after the TU's gDP macros and the function in place
 * of its GLOBAL_ASM pragma.
 */

typedef struct Vtx {
    /* 0x00 */ s16 ob[3];
    /* 0x06 */ u16 flag;
    /* 0x08 */ s16 tc[2];
    /* 0x0C */ u8  cn[4];
} Vtx;

typedef union {
    s32 m[4][4];
    s16 i[16];
} Mtx;

extern Vtx D_801F0238[];
extern s32 D_801EC86C;
extern u8 *D_8025D0C0;

f32 sqrtf(f32 x);
void func_80149C4C(Quat *q, Vec3f *dir);
void func_801484F0(Quat *q, MtxF *m);
void guTranslateF(f32 mf[4][4], f32 x, f32 y, f32 z);
void guScaleF(f32 mf[4][4], f32 x, f32 y, f32 z);
void guMtxCatF(f32 m[4][4], f32 n[4][4], f32 res[4][4]);
void guMtxF2L(f32 mf[4][4], Mtx *m);

#define MIN(a, b) ((a) < (b) ? (a) : (b))

void func_801A77D8(Vec3f *pos, Vec3f *dir, f32 size, f32 dist, u16 alpha, Vtx *vtx, Vec3f *off) {
    Quat q;
    MtxF rot;
    MtxF scale;
    MtxF trans;
    MtxF m;
    Vec3f p;
    f32 s;
    s32 i;

    if (dir == NULL || dist <= 0.0f) {
        return;
    }
    s = (MIN(size * sqrtf(size / dist), size) * 7.0f + size) / 8.0f;
    gDPSetPrimColor(D_80202240++, 0, 0, 0, 0, 0, alpha);
    if (vtx != D_801F0238) {
        for (i = 0; i < 4; i++) {
            vtx[i].cn[3] = alpha;
        }
    }
    func_80149C4C(&q, dir);
    func_801484F0(&q, &rot);
    func_80148CC8(&p, pos, off, 1.5 - dist);
    guTranslateF(trans.m, p.x, p.y, p.z);
    guScaleF(scale.m, s, 1.0f, s);
    guMtxCatF(rot.m, trans.m, m.m);
    guMtxCatF(scale.m, m.m, m.m);
    guMtxF2L(m.m, (Mtx *)(D_8025D0C0 + 0x80) + D_801EC86C);
    {
        Gfx *_g = D_80202240++;
        _g->w0 = 0x01040040;
        _g->w1 = (u32)((Mtx *)(D_8025D0C0 + 0x80) + D_801EC86C++) - 0x80000000;
    }
    {
        Gfx *_g = D_80202240++;
        _g->w0 = 0x0400103F;
        _g->w1 = (u32)vtx;
    }
    {
        Gfx *_g = D_80202240++;
        _g->w0 = 0xB1040002;
        _g->w1 = 0x00060004;
    }
    {
        Gfx *_g = D_80202240++;
        _g->w0 = 0xBD000000;
        _g->w1 = 0;
    }
}
