/*
 * func_801BC43C (src/code_801BB710.c) -- 106/106 in tools/try_match.sh
 * (AS_OPT=-O1, '-O2 -G0'), NOT linkable yet: the 1.0f it passes twice is the
 * literal D_8010C014 in run 50, still inside the uncarved rodata subsegment
 * main_rdata2c2f (glover.yaml). Needs run 50 carved first.
 *
 * Private context: extern u8 D_802AAFF0[], D_802AB000[]; extern s32
 * D_801F21A8; func_801469E4 as in src/code_8011C7F0.c; memcpy from
 * include/string.h (cc1 expands the 8-byte copy inline as lwl/lwr/swl/swr).
 * D_802AAFF0 is the entered code as glyphs (0xAA..0xAD the four C-button
 * arrows), D_802AB000 the copy func_801BC240 scrolls.
 *
 * Levers, each measured: the cases in the order 2, 3, 1, 0 (that order is
 * what loop.c hoists the four glyph constants in: t2=0xAA, t1=0xAB, t0=0xAC,
 * a3=0xAD; 0..3 order gives 90/106); `i = 0` at the declaration with an
 * empty for-init (the ROM clears $a1 before the first test; `for (i = 0;`
 * gives 98/106).
 */
void func_801BC43C(void) {
    s32 i = 0;

    if (D_801EC7D2 != 0 || D_801E7530[0].unk01 == 45) {
        for (; i < 8; i++) {
            switch (D_801F2198[i]) {
            case 2:
                D_802AAFF0[i] = 0xAA;
                break;
            case 3:
                D_802AAFF0[i] = 0xAB;
                break;
            case 1:
                D_802AAFF0[i] = 0xAC;
                break;
            case 0:
                D_802AAFF0[i] = 0xAD;
                break;
            default:
                D_802AAFF0[i] = ' ';
                break;
            }
        }
        D_802AAFF0[i] = '\0';
        if (D_801E7530[0].unk01 == 45) {
            return;
        }
    }
    if (D_801EC7D2 != 0) {
        func_80145680(1);
        func_801469E4(0x70, 0xC8, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 1, D_802AAFF0, 0);
    }
    if (D_801F21A8 == 0 && D_801F21A1 != 0) {
        D_801F21A1 = 0;
        memcpy(D_802AB000, D_802AAFF0, 8);
        func_8012C2B0(D_801F2198, 0xFF, 8);
    }
}
