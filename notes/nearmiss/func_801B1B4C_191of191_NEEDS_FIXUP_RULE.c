/*
 * func_801B1B4C (src/code_801AE510.c) -- BYTE-EXACT IN A LINKED BUILD, held
 * back by one unmerged assembler rule and nothing else.
 *
 *   tools/try_match.sh, tree as it stands:        190 built / 191, one word short
 *   same, with notes/fixup_asm-likely-fp-branch-pads.patch applied to a COPY
 *   of tools/fixup_asm.py:                         191/191
 *   linked `make verify` of a scratch copy of the whole tree with that patch
 *   and this body in place of the pragma:          OK, byte-for-byte
 *
 * The C below needs no ruling: it is the plain spelling, first attempt apart
 * from two readings of the ROM noted at the end. It drops into
 * src/code_801AE510.c in place of the func_801B1B4C pragma as it is (the
 * file's own ActCol, MIN and MAX; D_8029F978 / D_802902D8 / D_80290188 from
 * include/variables.h, i.e. the member spellings notes/reconcile/BLOCKERS.md
 * asks for).
 *
 * THE ONE SITE (0x801B1C0C):
 *     ROM   c.lt.d $f4,$f0 / nop / mul.d $f0,$f2,$f0 / bc1fl +3 / nop / nop / mul.d $f0,$f2,$f4
 *     cc1   c.lt.d $f4,$f0 / bc1fl L / mul.d $f0,$f2,$f0 (annulled slot) / mul.d $f0,$f2,$f4
 * i.e. the period assembler hoisted the multiply out of the likely branch's
 * slot (pass 0b, in the tool since 2026-12-01) AND kept the mul->mul pad it
 * had already decided between the slot multiply and the one behind it. Pass
 * 0b today refuses to hoist when a multiply stands behind the slot, so this
 * site keeps cc1's order and comes out a word short. It is one of the nine
 * sites the parked patch names (func_80112F80 x4, func_801170DC x4, this).
 *
 * MEASURED (notes/fixup_asm-likely-fp-branch-pads.MEASURED.md has the
 * procedure): with the patch, the fixup output of 0 of the 168 C objects of
 * a from-scratch build changes, this function goes from 190 to 191/191, and
 * the linked ROM is identical.
 *
 * TWO THINGS THE ROM SAID THAT A FIRST READING GETS WRONG:
 *  - the divisor is `(0.05 * 0.05)`, not 0.0025. The pool holds
 *    3F647AE1 47AE147C (0.0025000000000000005, one ulp above the literal's
 *    ...7B) and the folded -5.0 / that, C09F3FFF FFFFFFFE; cc1 folds
 *    0.05 * 0.05 to exactly those bits. Found by the linked verify, which
 *    reported 14 bytes of .rodata; try_match cannot see pool contents.
 *  - the result is one `if (A || B) return 1; return 0;`: both exits to 1
 *    share the epilogue with `li $v0,1` in the branch's delay slot. Two
 *    `if (...) return 1;` statements give `beqz / nop / j`.
 * The first operand of the product is MAX(-5.0, h - 9.0) / (0.05 * 0.05) *
 * D_801EEC40: fold distributes the divide and the multiply over the MAX's
 * two arms, which is the ROM's "one load of D_801EEC40 ahead of the branch,
 * the multiply in both arms".
 */

f32 func_80147460(f32 x, f32 z);

s32 func_801B1B4C(Vec3f *arg0, Vec3f *arg1) {
    Vec3f v;
    Vec3f w;
    f32 dx;
    f32 dz;
    f32 ang;

    v.x = 0.0f;
    v.y = 0.0f;
    v.z = MAX(-5.0, D_8029F978.unkD8->unk070 - 9.0) / (0.05 * 0.05) * D_801EEC40 * MIN(0.05, D_802902D8.unkBC.x);
    if (D_80290188[9] != 0) {
        if (D_8029F978.unkD8->unk070 < 9.0) {
            v.y = 9.0 - D_8029F978.unkD8->unk070;
        }
        v.z -= 2.0f;
    }
    func_8014915C(&v, &v, -D_802902D8.unk78.x, 0);
    w = v;
    func_801490AC(&v, &v, func_801496C8(D_802902D8.unk78.y + 3.141592654));
    arg0->x = D_8029F978.unk34.x + v.x;
    arg0->y = D_8029F978.unk34.y + v.y;
    arg0->z = D_8029F978.unk34.z + v.z;
    dx = D_8029F978.unk34.x - D_8029F978.unk40.x;
    dz = D_8029F978.unk34.z - D_8029F978.unk40.z;
    ang = func_801496C8(func_80147460(dx, dz));
    func_801490AC(&w, &w, ang);
    arg1->x = D_8029F978.unk34.x + w.x;
    arg1->y = D_8029F978.unk34.y + w.y;
    arg1->z = D_8029F978.unk34.z + w.z;
    if ((dx == 0.0f && dz == 0.0f) || func_8014944C(ang, D_802902D8.unk78.y) < 1.0f) {
        return 1;
    }
    return 0;
}
