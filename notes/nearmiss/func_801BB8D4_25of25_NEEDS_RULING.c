/*
 * func_801BB8D4 (src/code_801BB710.c) -- 25/25 in tools/try_match.sh
 * (AS_OPT=-O1, '-O2 -G0'); no rodata, so it would link and pass make verify.
 * NOT committed to src: it needs a ruling on the `if (...[13]) return 0;`.
 *
 * What it is: which of the four C buttons went down this frame, as the 0..3
 * code digit func_801BB710 stores into D_801F2198 (and func_801BC43C turns
 * into glyphs 0xAD/0xAC/0xAA/0xAB). The caller only calls it when one of
 * unk036[10..13] is set, so the four tests are the four buttons, and [13]
 * is digit 0.
 *
 * Why the [13] test is there: without it (three tests, `return 0;`) jump.c
 * turns the last test into a store-flag `sltu $v0,$zero,$v0` and the
 * function comes out 23 insns, 18/25. Every spelling of the three-test
 * version tried folds the same way (if/else chain, local r with and
 * without an initialiser, nested ternary, u8/s8/s16 return, `== 0` first).
 * The ROM's `bnez / li $v0,1 / move $v0,$zero` tail needs `return 0` to be
 * reached from two places, and the [13] test is what provides the second:
 * its own branch is removed once both arms are the same `return 0`, and
 * its load dies with it, which is why the ROM never reads offset 0x43 here
 * while func_801BB710 does.
 *
 * The case for it being original: it is the fourth button of a four-way
 * mapping whose other three arms are in the ROM, written out in full, with
 * a defensive fall-through. The case against: as compiled, the test is
 * dead (both outcomes return 0), which the contract lists as forbidden if
 * it is there to steer codegen.
 */
s32 func_801BB8D4(void) {
    if (D_801FAA90[D_80202218].unk036[10]) {
        return 2;
    }
    if (D_801FAA90[D_80202218].unk036[11]) {
        return 3;
    }
    if (D_801FAA90[D_80202218].unk036[12]) {
        return 1;
    }
    if (D_801FAA90[D_80202218].unk036[13]) {
        return 0;
    }
    return 0;
}
