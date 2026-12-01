/*
 * func_801A76CC (src/code_801A6820.c) -- 59/67 under try_match (-O2 -G0,
 * gas -O1). Target is 67 words, not 72.
 *
 * Everything up to the join at 0x801A7770 is exact, including the 1.5
 * double that straddles D_8010B130/D_8010B138 (pool order: 1.5, 150.0f,
 * 3.0f, 0.5, 0.5f -- the literals as written). The remaining 8 words are FP
 * register choice in the scale computation:
 *   ROM:  sub.s f2,f4,f6 / mul.s f2,f2,f0(3.0) / div.s f2,f2,f4 -> s in f2,
 *         0.5 (double) in f4/f5
 *   here: s shares f6 with h (this spelling), or lands in f4 with the
 *         0.5 double in f2 (the one-expression spelling, 57/67).
 * From the .lreg/.greg dumps: s (pseudo 76) is global; in the ROM the
 * double 0.5 skips f2 during local allocation, which means something local
 * already occupied f2 across the compare -- as if the divide's result were a
 * block-local pseudo copied into s. Spellings tried without closing it: the
 * one-expression form, `3.0f * (...)`, compound `*=`/`/=`, s and h merged,
 * declaration order, poly/plat scoped to the if, `0.5` vs `0.5f` in the
 * clamp, ternary clamps (worse), a MAX-style double expansion (57).
 *
 * PlatRest is src/code_80182090.c's view plus the f32 at +0x10 this
 * function reads (`lwc1 0x10` at 0x801A776C); Poly is src/code_80179810.c's.
 */

typedef struct PlatRest {
    /* 0x00 */ u8    pad00[2];
    /* 0x02 */ s16   unk02;
    /* 0x04 */ Vec3f unk04;
    /* 0x10 */ f32   unk10;
    /* 0x14 */ s16   unk14;
    /* 0x16 */ u8    pad16;
    /* 0x17 */ u8    unk17;
    /* 0x18 */ f32   unk18;
    /* 0x1C */ f32   unk1C;
} Rest;

typedef struct ObjPlane {
    /* 0x00 */ Vec3f n;
    /* 0x0C */ f32   d;
    /* 0x10 */ Vec3f v[3];
    /* 0x34 */ u8    pad34[0x44];
} Poly;

f32 func_8015B524(Vec3f *pos, Poly **poly, Plat **plat, void *col);

void func_801A76CC(Ptcl *p) {
    Poly *poly;
    Plat *plat;
    f32 h;
    f32 s;

    if (p->unk0C->unk54->unk17) {
        h = func_8015B524(&p->unk0C->act.unk34, &poly, &plat, NULL);
        p->unk14 = p->unk0C->act.unk34;
        p->unk14.y -= h - 1.5;
        p->unk20 = poly->n;
    } else {
        h = p->unk0C->unk54->unk10;
    }
    s = (150.0f - h) * 3.0f;
    s /= 150.0f;
    if (s < 0.5) {
        s = 0.5f;
    }
    p->unk38 = p->unk0C->act.unkBC.x * s;
}
