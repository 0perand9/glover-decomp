/* SUPERSEDED -- see notes/history/nearmiss/func_80184FC0_199of203.c, which is this
 * body re-scored against the current carve with the inadmissible `dummy` cse
 * barrier removed, two type errors fixed (g->unk20->unk0E is u16, g->unk0D is
 * s8) and the two-argument prototype the TU already declares. That file
 * measures 199/203 LCS and names the mechanism for the last word. Kept here
 * only as the provenance of the body.
 *
 * func_80184FC0 -- candidate recovered from the abandoned branch
 * feat/parser-nearmiss, which was written against src/code_80181A40.c before
 * that TU was re-carved into code_80182090.c. The function is STILL UNMATCHED
 * on main, so this is live work, not history.
 *
 * NOT VERIFIED against the current tree: it was never scored after the
 * recarve, and the branch's sibling func_80181B4C has since been matched by
 * other means, so the surrounding declarations here may be stale. Treat the
 * body as a starting point and re-score it before trusting any number.
 */

s32 func_80184FC0(s16 arg0, u8 **arg1, void *arg2) {
    u16 sp10[2];
    Vec3f sp18;
    char sp28[0x10];
    s16 sp38[3];
    Garib *g;
    s32 dummy; /* never read for its value; see the cse barrier below */

    if (arg0 == 0x85) {
        func_801D2150(sp28, D_80109024, D_80299478);
        D_80297C0C = func_8013FCDC(0xD8, 1, sp28);
        func_8018B3FC(D_80297C0C);
        func_8018B47C(&D_80297C0C->unk08[0]);
        D_80297C0C->unkD0 = 1;
        func_801D211C(&D_80297C0C->unkD2[0], *arg1, 2);
        *arg1 += 2;
        func_801D211C(&sp38[0], *arg1, 2);
        *arg1 += 2;
        D_80297C0C->unkD1 = sp38[0];
        return 1;
    }
    if (arg0 == 0x86) {
        func_801D211C(&sp18, *arg1, 0xC);
        *arg1 += 0xC;
        func_801D211C(&sp10[0], *arg1, 4);
        *arg1 += 4;
        g = func_8013FCDC(0xB0, 1, D_80109030);
        func_8018B48C(D_80297C0C, g);
        g->unk24 = sp18;
        g->unk0E = sp10[0];
        g->unk0F = sp10[1];
        g->unk50 = D_80109038;
        g->unk0D = D_80297C0C->unkD1;
        g->unk14 = g->unk10 = D_8010903C;
        if (g->unk0E == 0) {
            if (D_80297BEC & 0x2000) {
                func_8014B7F0(&g->unk18[0], &D_801EFD94[0], 0);
            } else {
                func_8014B7F0(&g->unk18[0], &D_801EFD64[0], 0);
            }
        } else {
            func_8014B7F0(&g->unk18[0], &D_801EFD64[g->unk0E], 0);
        }
        g->unk35 = 0xFF;
        g->unk36 = 0xFF;
        g->unk37 = 0xFF;
        g->unk3A = -g->unk20->unk0C / 2;
        g->unk3B = -g->unk20->unk0E / 2;
        if ((s8)g->unk0D != 0) {
            func_8014AC1C(&g->unk18[0], 0);
        }
        if (g->unk0E != 2) {
            D_80299398 += 1;
        }
        return 1;
    }
    if (arg0 == 0x87) {
        func_801D211C(&sp38[0], *arg1, 2);
        *arg1 += 2;
        func_801D211C(&sp38[1], *arg1, 2);
        *arg1 += 2;
        func_801D211C(&sp38[2], *arg1, 2);
        *arg1 += 2;
        func_801D211C(&sp18, *arg1, 0xC);
        *arg1 += 0xC;
        /* cse barrier -- do not remove or "clean up". Without a two-armed
         * if/else here, both cse passes merge the two &sp18 address
         * computations below into one pseudo, which then wins $s0 and costs
         * an extra instruction. The condition must stay unfoldable (hence the
         * uninitialised dummy) or cse folds the branch away and re-merges;
         * both stores are dead, so flow deletes the whole thing and it emits
         * no code. This is compiler steering, not original source. */
        if (dummy != 0) { dummy = 1; } else { dummy = 2; }
        if (sp38[0] != 7 && sp38[0] != 9) {
            func_8018DD54(sp38[0], &sp18, sp38[1], sp38[2]);
        }
        return 1;
    }
    return 0;
}
