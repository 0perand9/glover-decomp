/*
 * func_801B70F8 -- 147/147 under try_match (-O2 -G0, gas -O1), and
 * `make verify` byte-for-byte OK (feat/small2-801B6370 off db0436f, from
 * rm -rf asm build && make split) with this body in place of its pragma in
 * src/code_801B6370.c, together with the func_801B7764 candidate beside it
 * and two cuts in linker_scripts/symbol_addrs.txt:
 *     D_8010BD3C = 0x8010BD3C; // type:f32 size:0x4 function_owner:func_801B70F8
 *     D_8010BD4C = 0x8010BD4C; // type:f32 size:0x4 function_owner:func_801B7344
 * (spimdisasm cuts 0x8010BD38 as one "double": func_801B6B3C's 0.7f plus the
 * high word of this function's 4-aligned 2pi; and 0x8010BD48 as this
 * function's 2^31 float plus func_801B7344's 2pi high word.  The second cut
 * is the one notes/nearmiss/func_801B7344_84of84_NEEDS_RULING.c already
 * lists.)  NOT committed: it needs the same ruling as func_801B7344 /
 * func_801B7494 on `r`, a local holding 4.0f, read at one site.
 *
 * What the ROM shows: the 4.0f load (D_8010BD44 -> $f30) sits BEFORE the
 * duplicated loop-entry test `blez $s2` (0x801B7184..0x801B718C), while the
 * 2^31 constant (D_8010BD48 -> $f24), a genuine in-loop literal hoisted by
 * loop.c, is loaded after it.  Then r * scale is itself hoisted (mul.s
 * $f0,$f30,$f20 in the preheader and again at the loop bottom).
 * With the literal in the body (`v.x = 4.0f * scale;`, no r): 109/147 -- the
 * 4.0f load moves after the blez, folds into the hoisted product, and every
 * callee-saved FP register shifts.
 *
 * The four Spr members are the ones func_801B7984 doubles (unk18, unk1A,
 * unk24.unk0A, unk24.unk08), here scaled by the f32 argument; the u16 ones go
 * through the 2^31 compare of an unsigned float->int conversion.
 */

void func_801B70F8(Vec3f *pos, s32 n, f32 y, f32 scale) {
    Vec3f v;
    f32 step;
    f32 ang;
    s32 i;
    f32 r;
    Pcl *p;

    step = 6.283185308 / n;
    ang = func_80147000(6);
    r = 4.0f;
    for (i = 0; i < n; i++) {
        v = D_801ED3C4;
        v.x = r * scale;
        func_801490AC(&v, &v, ang);
        v.y = y;
        ang = func_801496C8(ang + step);
        p = func_801B66D4(0, pos, &v, 0, 0);
        if (p != NULL) {
            if (i & 1) {
                p->unkE8.unk21 |= 4;
            }
            p->unkE8.unk18 *= scale;
            p->unkE8.unk1A *= scale;
            p->unkE8.unk24.unk0A *= scale;
            p->unkE8.unk24.unk08 *= scale;
        }
    }
}
