/*
 * func_801B7764 -- 136/136 under try_match (-O2 -G0, gas -O1), and
 * `make verify` byte-for-byte OK (feat/small2-801B6370 off db0436f, from a
 * clean split) with this body in place of its pragma in src/code_801B6370.c,
 * together with the func_801B70F8 candidate (whose note lists the two
 * symbol_addrs.txt cuts that one needs; this function needs none -- its pool
 * at 0x8010BD70 is 8-aligned).  NOT committed: the same ruling as
 * func_801B7344 / func_801B7494 / func_801B70F8 on `r`, a local holding 4.0f
 * read at one site.
 *
 * What the ROM shows: the 4.0f load (D_8010BD80 -> $f26) sits BEFORE the
 * duplicated loop-entry test `blez $s3` (0x801B77F4..0x801B77FC); the 0.9f
 * (D_8010BD84 -> $f22), an ordinary in-loop literal, is hoisted after it.
 * With `v.x = 4.0f;` in the body instead: 18/136 (132 insns -- the register
 * allocation and frame change, length mismatch).  So this is the fourth
 * sibling of the family with a radius set up before the loop.
 *
 * Other things the ROM decides:
 *  - the third parameter is s16: sll/sra 16 of $a2 in the loop preheader,
 *    the hoisted extension of the promoted argument.  Callers declare it s32
 *    and pass small constants (5/0x13, 8/0x15, ...), which is ABI-identical.
 *  - `(f32)func_80147000(0x3E) / 10.0`: cvt.s.w then cvt.d.s before div.d.
 *  - `kind == 0x13 && p != NULL` is computed as an and of two setcc's, the
 *    hoisted (kind == 0x13) in $s4 first: `and $v0,$s4,$v0`.  The other
 *    operand order gives `and $v0,$v0,$s4`.
 *  - the order of the six doublings came from a search over orders (the
 *    four halfwords permuted, the two floats placed as a pair); this was the
 *    first one that reproduces the ROM's scheduling, so others may too.
 */

void func_801B7764(Vec3f *pos, s32 n, s16 kind) {
    Vec3f v;
    f32 step;
    f32 ang;
    s32 i;
    f32 r;
    Pcl *p;

    step = 6.283185308 / n;
    ang = (f32)func_80147000(0x3E) / 10.0;
    r = 4.0f;
    for (i = 0; i < n; i++) {
        v = D_801ED3C4;
        v.x = r;
        func_801490AC(&v, &v, ang);
        v.y = (func_80147000(10) / 40.0f + 1.0f) * 10.0f;
        ang += step;
        p = func_801B66D4(kind, pos, &v, 0, 0);
        if (kind == 0x13 && p != NULL) {
            p->act.unk28 &= ~0x800000;
            p->act.unk70 = 0.9f;
            p->act.unkD0->unk18 = 0.9f;
            p->act.unk58.y = 8.0f;
            p->act.unk58.x *= 2;
            p->act.unk58.z *= 2;
            p->unkE8.unk24.unk08 *= 2;
            p->unkE8.unk24.unk0A *= 2;
            p->unkE8.unk18 *= 2;
            p->unkE8.unk1A *= 2;
        }
    }
}
