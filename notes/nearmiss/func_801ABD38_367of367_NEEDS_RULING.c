/* NEEDS RULING: func_801ABD38 -- 367/367, `make verify` byte-for-byte OK with
 * this in src/code_801A8E30.c (objcheck: only code_801A8E30.c.o differs).
 * Kept as a pragma until the owner rules on ONE construct, item 1 below.
 *
 * 1. THE QUESTION: `r = 0xFF;` -- the red channel held in a local, set ahead
 *    of the inner if, instead of the literal 0xFF passed straight to
 *    func_8014D61C.  The ROM sets $a0 = 0xFF BEFORE the branch that picks g/b
 *    (`addiu $a0,$zero,0xFF` in the delay slot of the non-likely bc1f at
 *    0x801ABE48, live on both arms; there is no other $a0 set before the jal at
 *    0x801ABEEC).  With the literal at the call, cc1 sets $a0 in the merged
 *    tail instead (336/367: also costs the s16 typing below).  Argument for
 *    accepting: r/g/b is an ordinary colour triple, one channel of which
 *    happens to be constant on this path; nothing about it is a no-op the
 *    ROM does not show, and it is the analogue of the approved "local holding
 *    a literal when the ROM loads it before a [branch] test".  Argument
 *    against: it is a local holding a literal.  The three are s16 (with s32
 *    locals $a0 also needs a sign-extension the ROM does not have: 336/367).
 *
 * 2. Prototype exception (sanctioned mechanism, functions.h header comment):
 *    the ROM sign-extends $a1, $a2 and $a3 with sll/sra 16 at the merge
 *    (0x801ABEC8..D4, 0x801ABEE8/F0), which is an s16 parameter; under the
 *    definition's own `(u8, u8, u8, s16, s16)` (code_8014A5C0.c, matched;
 *    its body masks the u8s) cc1 emits `andi 0xFF` instead.  So this file saw
 *    another declaration.  Needs, in include/functions.h:
 *        #ifndef LOCAL_PROTOTYPE_func_8014D61C
 *        void func_8014D61C(u8 arg0, u8 arg1, u8 arg2, s16 arg3, s16 arg4);
 *        #endif
 *    and in code_801A8E30.c `#define LOCAL_PROTOTYPE_func_8014D61C` ahead of
 *    the includes plus, under a PROTOTYPE EXCEPTION comment,
 *        void func_8014D61C(s16 arg0, s16 arg1, s16 arg2, s16 arg3, s16 arg4);
 *    and an EXCEPTIONS.md row.  func_801AADFC's existing call (all literals)
 *    is byte-identical under either.
 *
 * 3. Other recoveries, all measured:
 *    - `if (D_801E7530[0].unk01 != 40) { ...both pushes... }` and NOT an early
 *      `return 0`: with the early return, cse's extended block after the
 *      MAX join is fresh, so the player's unk70 / unk34.y accesses come out as
 *      absolute addresses (lui pairs) where the ROM has 0x3C($s0)/0x4($s0)
 *      off &D_802902D8.unk34 (276/367 -> 367/367);
 *    - the clamp is MAX(5.0f, y): the ROM stores unconditionally after a
 *      bc1tl that picks 5.0f (an `if` gives a conditional store);
 *    - unkBC.x += D_801F1A64 * 2 / ... : fold turns *2 into the add.s
 *      $f2,$f2,$f2 at 0x801ABF24;
 *    - unk0C's clamp is `x < 0.6 ? 0.6 : x` in double: the compare is against
 *      the double 0.6 and fold pushes the float conversion into the arms, which
 *      is where the single 0.6f at 0x8010B458 comes from.
 *
 * 4. EXCLUSION EVIDENCE FOR ITEM 1, added 2026-12-07 (agent allc-155-1a8;
 *    every row scored against the ROM with the whole of code_801A8E30.c
 *    compiled around it and the s16 prototype of item 2 in scope):
 *
 *      spelling of the red channel                              words
 *      `r = 0xFF;` ahead of the inner if (the body below)       367/367
 *      `r = 0xFF;` as the first statement of BOTH arms, i.e.
 *        { r = 0xFF; g = 0xFF; bl = 0xFF; } else
 *        { r = 0xFF; g = ...;  bl = ...;  }                     367/367
 *      literal 0xFF at the one call, g and bl variables         336/367
 *      the call written in each arm, g/bl variables,
 *        literal 0xFF in both calls                             331/367 LCS
 *      the call written in each arm, every argument an
 *        expression (no locals at all)                          331/367 LCS
 *      one call, literal 0xFF, g and bl as two ?: on the test   337/367 LCS
 *
 *    What the ROM shows: $a0 is loaded BEFORE the merge label func_801ABEA8
 *    (0x801ABE4C, the slot of the bc1f that picks g/bl), and the merged tail
 *    sign-extends $a1 and $a2 (sll/sra 16 at 0x801ABEC8..D4), so g and bl are
 *    s16 variables converted at one call.  A literal argument of that one
 *    call is loaded where the call is expanded, behind the label: no pass
 *    moves it up (the label has two predecessors, so it starts a block for
 *    cse and sched alike, and reorg's thread for the bc1f ends at it).  With
 *    the call duplicated into the arms the then-arm's constants need no
 *    sign-extension, so jump2 has no common tail that contains them.  The
 *    0xFF in $a0 ahead of the merge is therefore a pseudo that is live
 *    across it: a variable.  WHERE it was assigned is not recovered -- once
 *    ahead of the if, or in each arm with g and bl, give the same bytes
 *    (in the second form reorg fills the slot from the else arm and
 *    try_merge_delay_insns deletes the then-arm's copy).  The second form
 *    is the plainer source, a colour triple set per arm, and holds no
 *    literal "pre-loaded ahead of a branch"; the ruling can take either.
 *
 *    On item 2: no prototype at all gives the same bytes as the s16 one if
 *    the fourth argument is an s16 too (a local or a cast) -- both come to
 *    "this file did not see (u8, u8, u8, s16, s16)".  Not measured here.
 *
 * TU additions it needs besides item 2 (externs, read off the ROM):
 *    extern f32 D_801F1A64; extern f32 D_801F1A68; extern f32 D_801F1A70;
 *    extern f32 D_801F1A74; extern s16 D_801F0F0C;
 *    extern struct ActSkel *D_8029F0F0;
 *    #define MAX(a, b) ((a) > (b) ? (a) : (b))
 *    (ABS/MIN, sqrtf, func_801B0DDC are already in the file.) */

s32 func_801ABD38(Bullet *b) {
    Vec3f d1;
    Vec3f d2;
    f32 dist1;
    f32 dist2;
    s16 r;
    s16 g;
    s16 bl;

    if (b->act.unk24 <= D_801F1A6C) {
        if (b->act.unk24 == D_801F1A6C) {
            func_80178134(0x63, &b->act.unk34, 0xFF, 0x80);
            func_801B9974(&b->act.unk34, 0x32, 3000.0f, 0.0f, 1, 6);
            b->act.unkBC.x = b->act.unkBC.y = b->act.unkBC.z = 0.0f;
            b->act.unkC8 = D_8029F0F0;
            b->act.unk28 &= ~0x19;
        }
        if (D_801F1A6C / 2.0f < b->act.unk24) {
            r = 0xFF;
            if (D_801F1A6C * 7.0f / 8.0f < b->act.unk24) {
                g = 0xFF;
                bl = 0xFF;
            } else {
                g = b->act.unk24 * 8 / (D_801F1A6C * 7.0f) * 255.0f;
                bl = (b->act.unk24 - D_801F1A6C / 2.0f) * 16.0f / (D_801F1A6C * 7.0f) * 255.0f;
            }
            func_8014D61C(r, g, bl, b->act.unk24 / D_801F1A6C * 255.0f, -30);
        }
        if (D_801E7530[0].unk01 == 40) {
            b->act.unkBC.x += D_801F1A64 * 2 / (D_801F1A6C * D_801F1A70 - b->act.unk24);
            b->act.unk24--;
        } else {
            b->act.unkBC.x += D_801F1A64 / (D_801F1A6C * D_801F1A70 - b->act.unk24);
        }
        b->act.unkBC.y = b->act.unkBC.x * 0.9;
        b->act.unkBC.z = b->act.unkBC.x;
        b->act.unk26 = b->act.unk24 / D_801F1A6C * 100.0f;
        b->act.unk78.y = func_801496C8(b->act.unk78.y + 0.2);
        func_8015C350(&b->act.unk9C, &b->act.unk78.x);
        if (D_801E7530[0].unk01 != 40) {
        d1.x = D_802902D8.unk34.x - b->act.unk34.x;
        d1.y = D_802902D8.unk34.y - b->act.unk34.y;
        d1.z = D_802902D8.unk34.z - b->act.unk34.z;
        dist1 = sqrtf(d1.x * d1.x + d1.z * d1.z);
        d2.x = D_8029F978.unk34.x - b->act.unk34.x;
        d2.y = D_8029F978.unk34.y - b->act.unk34.y;
        d2.z = D_8029F978.unk34.z - b->act.unk34.z;
        dist2 = sqrtf(d2.x * d2.x + d2.z * d2.z);
        if (D_8028FBD8.unk1E == 0 && dist1 <= b->act.unkBC.x * D_801F1A68) {
            if (D_801F1A74 <= b->act.unk26) {
                func_80174058(0);
            }
            func_80148D0C(&D_802902D8.unk58, &d1, 14.0f / dist1);
            D_802902D8.unk58.y = MAX(5.0f, D_802902D8.unk58.y);
            D_802902D8.unk28 |= 0x1002010;
            D_802902D8.unk70 = D_8028FBCC;
            D_802902D8.unk34.y += 1.0f;
        }
        if (dist2 <= b->act.unkBC.x * D_801F1A68) {
            if (D_801F1A74 <= b->act.unk26) {
                func_801B0DDC();
            }
            func_80148D0C(&D_8029F978.unk58, &d2, 7.0f / dist2);
            D_8029F978.unk58.y = MAX(5.0f, D_8029F978.unk58.y);
        }
        }
    } else {
        b->act.unkDC->unk0C = ((D_801F0F0C - b->act.unk24) * 0.03 < 0.6) ?
                                  0.6 : (D_801F0F0C - b->act.unk24) * 0.03;
        if (func_801A2944(10.0f, &b->act) != 0) {
            func_80178134(0xB6, &b->act.unk34, 0xFF, 0x80);
        }
    }
    return 0;
}
