/*
 * func_801B7344 -- 84/84 under try_match (-O2 -G0, gas -O1), but NOT committed:
 * it needs a ruling on `r`, a local holding the literal 4.0f read at ONE site.
 *
 * What the ROM shows: the 4.0f load (D_8010BD54 -> $f26) sits BEFORE the
 * duplicated loop-entry test `blez $s2` (0x801B73B8..0x801B73C0).  loop.c's
 * invariant hoisting cannot put it there: it places invariants after the
 * duplicated exit test, at NOTE_INSN_LOOP_BEG, and the sibling func_801B70F8
 * shows exactly that for its 2^31 constant (D_8010BD48, loaded after its
 * blez) -- while its own 4.0f (D_8010BD44 -> $f30) is, as here, loaded before
 * the test.  So in both siblings the 4.0f is materialised by a statement
 * that precedes the loop, i.e. a variable, not a literal inside the loop.
 *
 * Excluded spellings (literal `v.x = 4.0f;` in the body):
 *   for (i = 0; i < n; i++)          80/84  (the load lands after blez)
 *   i = 0; while (i < n) {...; i++;} 72/84
 *   i = 0; if (n > 0) do ... while   44/84
 *
 * By the func_801835F4 test this looks REQUIRED rather than a lever (both
 * siblings independently show a 4.0f radius set up before the loop, and
 * func_801B70F8 multiplies that register by its scale argument inside the
 * loop), but it is a single-use literal
 * local, which the contract lists as inadmissible absent a ruling.  Body
 * below is otherwise plain.
 *
 * make verify: byte-for-byte OK (checked on feat/small-801B6370 at 353a5b2,
 * from rm -rf asm && make split) with this body in place of its pragma, the
 * func_801B7494 candidate beside it, and one more cut in
 * linker_scripts/symbol_addrs.txt, the same kind as run 47's:
 *     D_8010BD4C = 0x8010BD4C; // type:f32 size:0x4 function_owner:func_801B7344
 * (spimdisasm cuts 0x8010BD48 as one "double": func_801B70F8's 2^31 float
 * plus the high word of this function's 4-aligned 2pi.  Without the cut the
 * word is emitted twice and the ROM grows by 16 bytes.)
 */

void func_801B7344(Vec3f *pos, s32 n, f32 y) {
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
        v.x = r;
        func_801490AC(&v, &v, ang);
        v.y = y;
        ang = func_801496C8(ang + step);
        p = func_801B66D4(0, pos, &v, 0, 0);
        if (p != NULL && (i & 1)) {
            p->unkE8.unk21 |= 4;
        }
    }
}
