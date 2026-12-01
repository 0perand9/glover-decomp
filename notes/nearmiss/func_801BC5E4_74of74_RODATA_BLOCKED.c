/*
 * func_801BC5E4 (src/code_801BB710.c) -- 74/74 in tools/try_match.sh
 * (AS_OPT=-O1, '-O2 -G0'), but NOT linkable yet: its switch's jump table is
 * jtbl_8010C018, which lives in the uncarved rodata subsegment main_rdata2c2f
 * (glover.yaml). Made C, cc1 emits its own copy of the table and the asm
 * one's .L801BC6xx labels go undefined at link. Needs run 50 (ROM 0xCF40..)
 * carved as code_801BB710's .rodata first, which in turn needs
 * func_801BB9AC's literals (0x8010BF64..) reproduced in order.
 *
 * Plain externs only, all from include/variables.h: D_801E7530[0].unk01 is the
 * ROM's D_801E7531, D_8029F468.unk04 is D_8029F46C, D_8028FBD8.unk4F0 is
 * D_802900C8.
 *
 * The shape that matters: each case `return 0`s and otherwise breaks to one
 * shared `return 1` after the switch (which is also the jump table's
 * default). Written as `if (...) return 0; return 1;` per case, jump.c turns
 * every tail into an xori/sltu store-flag (9/74); with the shared label it
 * cannot, and the ROM's bne/li 1/move 0 tails come out.
 */
s32 func_801BC5E4(s32 arg0) {
    switch (arg0) {
    case 1:
        if (D_801E7530[0].unk01 == 8) {
            return 0;
        }
        break;
    case 5:
        if (D_8029F468.unk04 != NULL || D_8028FBD8.unk4F0 != NULL || D_801E7530[0].unk01 == 8 || D_801EFCFC != 0) {
            return 0;
        }
        break;
    case 18:
    case 19:
        if (D_801EFCFC != 0 || D_801EC740 == 2) {
            return 0;
        }
        break;
    case 14:
    case 15:
        if (D_801E7530[0].unk01 == 13 || D_801E7530[0].unk01 == 18 || D_801E7530[0].unk01 == 23 || D_801E7530[0].unk01 == 28 || D_801E7530[0].unk01 == 33 || D_801E7530[0].unk01 == 38 ||
            D_801E7530[0].unk01 == 40) {
            return 0;
        }
        break;
    }
    return 1;
}
