/*
 * func_801B7494 -- 94/94, and `make verify` byte-for-byte OK with this body
 * dropped in place of its pragma in src/code_801B6370.c (checked on
 * feat/small-801B6370 at 04a06c6, and again at 353a5b2 together with
 * func_801B7344 and its symbol_addrs cut).  NOT committed: it needs the same ruling as
 * notes/nearmiss/func_801B7344_84of84_NEEDS_RULING.c on `r`, a local holding
 * the literal 4.0f read at one site.
 *
 * What the ROM shows: the 4.0f load (D_8010BD60 -> $f26) sits BEFORE the
 * duplicated loop-entry test `blez $s2` (0x801B7508..0x801B7510), and the add
 * is `add.s $f0, $f26, $f0` -- the 4.0f register first.  With the literal in
 * the body (`v.x = 4.0f + func_80147000(3);`) the load lands after the blez
 * (loop.c hoists invariants to NOTE_INSN_LOOP_BEG, after the duplicated
 * test, as func_801B70F8's 2^31 constant shows) and the operands swap:
 * 89/94.  The same before-the-test 4.0f appears in all three siblings
 * func_801B70F8 / func_801B7344 / func_801B7494, so it reads as a radius
 * variable in the original, not a lever.  Still a single-use literal local,
 * so it waits for a ruling.
 */

void func_801B7494(Vec3f *pos, s32 n, f32 y) {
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
        v.x = r + func_80147000(3);
        func_801490AC(&v, &v, ang);
        v.y = y + func_80147000(9);
        ang = func_801496C8(ang + step);
        p = func_801B66D4(3, pos, &v, 0, 0);
        if ((i & 1) && p != NULL) {
            p->unkE8.unk21 |= 2;
        }
    }
}
