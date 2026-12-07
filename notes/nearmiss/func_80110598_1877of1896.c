/* func_80110598 (src/code_80110520.c), the save-slot screen's per-frame draw
 * and input: the six slots, their names, the three (or two) buttons, the
 * copy and erase prompts. NOT LANDED: two sites short.
 *
 * SCORE (tools/try_match.sh's comparison, -O2 -G0, as -O1, the tool as it
 * stands): 1894 instructions built for 1896, LCS 1877/1896. NOT LINKED.
 * Everything else is the ROM's: the 54 calls, both jump tables' arms, every
 * loop. The pending fixup rules do not touch this function (no multiply sits
 * in a slot here).
 *
 * THE EXACT REMAINING DIFF (ROM on the left)
 *
 * (A) 0x80111644-0x801116B4, the third button's text, 15 instructions (and
 *     the x temp of that call, $t0 in the ROM at 0x80111584/0x801116A4, $a3
 *     here, which follows from it):
 *
 *       80111644  lw    $a2, D_801E65A0          lw    $a0, D_801E65A0
 *       8011164C  li    $v0, 1                   li    $v0, 1
 *       80111650  la    $a3, D_801EADF8          la    $a2, D_801EADF8
 *       80111658  sw    $v0, 0x20($sp)           beqz  $a0, F
 *       8011165C  beqz  $a2, F                    sw   $v0, 0x20($sp)
 *       80111660   addiu $a0, $a2, 2             lh    $v1, D_801EAB24
 *       80111664  lh    $v1, D_801EAB24          lh    $v0, D_801F6864
 *       8011166C  lh    $v0, D_801F6864          beq   $v1, $v0, M
 *       80111674  bnel  $v1, $v0, F+4             addiu $v1, $a0, 3
 *       80111678   sll  $v0, $a0, 1           F: lw    $v1, D_801E65A0
 *       8011167C  addiu $v1, $a2, 3              addiu $v1, $v1, 2
 *       80111680  sll   $v0, $v1, 1           M: sll   $v0, $v1, 1
 *       80111684  j     M                        addu  $v0, $v0, $v1
 *       80111688   addu $v0, $v0, $v1            sll   $v0, $v0, 2
 *       8011168C  F: sll $v0, $a0, 1             addu  $v1, $a2, $v0
 *       80111690  addu  $v0, $v0, $a0
 *       80111694  M: sll $v0, $v0, 2
 *       80111698  addu  $v1, $v0, $a3
 *
 *     What the ROM has and this does not: (1) the false arm does not reload
 *     D_801E65A0, it uses the register the test loaded ($a2), although its
 *     label is reached from both halves of the `&&`, where cse has no path;
 *     (2) `row + 2` is in a register of its own ($a0) ahead of the second
 *     test; (3) the multiply by three is in BOTH arms, on two different
 *     registers ($v1, $a0), so jump2 could not merge them, and only the
 *     `sll 2` and the base are shared. So the arms are (r + 3) * 12 and
 *     (r + 2) * 12 at tree level, with r and (r + 2) evaluated once ahead of
 *     the branches -- the shape of `(S + (c ? 1 : 0)) * 12` with S a
 *     SAVE_EXPR of `D_801E65A0 + 2`, which I could not write: fold turns
 *     `c ? 1 : 0` into the truth value before it distributes.
 *     Measured (LCS/1896, everything else as below):
 *       D_801EADF8[c ? A0 + 3 : A0 + 2][lang]                  1877  (below)
 *       D_801EADF8[A0 + (c ? 3 : 2)][lang]                     the same code
 *       D_801EADF8[A0 + 2 + (c ? 1 : 0)][lang]                 1851  a store-flag
 *       (c ? D_801EADF8[A0 + 3] : D_801EADF8[A0 + 2])[lang]    1856
 *       c ? D_801EADF8[A0 + 3][lang] : D_801EADF8[A0 + 2][lang] 1855
 *       (*(D_801EADF8 + (c ? A0 + 3 : A0 + 2)))[lang]          1870
 *       a one-dimensional table, [(A0 + (c ? 3 : 2)) * 3 + lang] 1878
 *         (wrong besides: the ROM scales the row and the language
 *         separately, base + row * 12 first, then + lang * 4)
 *     In every one of them cc1 leaves ONE multiply behind the join and
 *     reloads D_801E65A0 in the false arm. Not tried: a local holding
 *     D_801E65A0 (it would be a single-use local, to be held for a ruling in
 *     any case).
 *
 * (B) 0x80111CF8-0x80111D14, B pressed on the slot info page, 4 instructions
 *     in the wrong place:
 *
 *       80111CF4   li   $v0, 6                    li   $v0, 6
 *       80111CF8  lw    $v1, D_801F6860          lw    $t4, 0x134($sp)
 *       80111D00  lw    $t4, 0x134($sp)          sw    $v0, 0($t4)
 *       80111D04  sw    $v0, 0($t4)              lw    $v0, D_801F6860
 *       80111D08  lw    $t4, 0x13C($sp)          lw    $t4, 0x13C($sp)
 *       80111D0C  sw    $zero, D_801E65A8        sw    $zero, D_801E65A8
 *       80111D14  sw    $v1, 0x1C($t4)           sw    $v0, 0x1C($t4)
 *
 *     The ROM reads D_801F6860 AHEAD of the store through arg0. Written
 *     `*arg0 = 6; D_801E65A8 = 0; arg1->cur = D_801F6860;` with `s32 *arg0`
 *     the load is pinned behind that store (a varying non-struct store
 *     against a fixed scalar load: sched.c's true_dependence has no
 *     exemption). Measured: the other two statement orders are worse (1872,
 *     1875: the stores themselves then come out in the wrong order), and
 *     with the store spelled as a member store through a struct pointer,
 *     `((struct { s32 v; } *)arg0)->v = 6`, the site is EXACT (1880, nothing
 *     left there). So either the input code the seven State handlers are
 *     handed is the first member of a record (the handlers in this object,
 *     code_80112830, code_80114740, code_80117020 and code_80118B70 all
 *     take it as `s32 *`, and src/code_8010E0D0.c's func_801100B8 switches
 *     on `*input`), or the original read D_801F6860 into something first.
 *     Neither is this function's to decide: a one-member record is exactly
 *     the wrapper the guide says to refuse on score alone, and it would have
 *     to be measured against every landed handler that stores through the
 *     pointer. NEEDS A RULING on which, once (A) is solved.
 *
 * To continue: src/code_80110520.c's `ObjB` is `u8 pad00[0x74]`; this needs
 * the members (the typedefs of src/code_80112830.c: Tile, Sprite, ObjB).
 * Replace the pragma with everything below. D_801EADF8 has no other user in
 * C, so it may need a line in linker_scripts/symbol_addrs.txt once the
 * pragma's .s no longer names it (not checked: never linked).
 *
 * What the ROM decided (each measured):
 *  - three more counters than `i` and `j`: the completion count's loop has
 *    its own ($t2, with the five shift amounts in $a1-$a3/$t0/$t1) and so
 *    has the loop that sets the actors' unk26 ($v1). With `i` for the first
 *    the counter takes $s0; with one variable for the two of them the first
 *    loop's counter takes $a1 and its five givs each move up a register.
 *  - `count` is unsigned (multu/srl for `* 100 / 90` at 0x80110870) and is
 *    zeroed ahead of the `if`, between the two stores it sits between in
 *    the ROM (0x80110758).
 *  - the slot name's x is `i * 50 + (s16)(xoff + 35)`. The ROM adds 35 to
 *    the offset and then the i * 50 induction variable, which starts at 0
 *    (0x80110CF8, 0x80110DC0). Without the narrowing fold moves the 35 onto
 *    i * 50 whichever way the sum is associated (both orders: the variable
 *    then starts at 0x23 and the addiu is gone), and the cast on any other
 *    term (three placements) gives a different operand order. Worth the owner's eye: it is a
 *    cast to the parameter's own type.
 *  - the string table is two-dimensional, D_801EADF8[text][language]: the
 *    ROM scales the two separately at 0x80111694, and cse reaches
 *    [11][lang] as -0xC off the register holding &[12] (0x80110938) and
 *    [8][lang] as +0x18 off &[6] (0x80111B14).
 *  - the erase prompt's second line is drawn by two calls, one per arm of
 *    `lang == 2` (0.8f wide in that language); the ROM has the argument
 *    stores in both arms (0x80111AB0, 0x80111ADC).
 *  - `D_80269F40[2]->unk26 = 0` twice in a row is the ROM's (0x801116E8,
 *    0x801116F4).
 *  - case 2 walks down with `i - 1` as the index (`for (i = 6; i > 0;
 *    i--)`): the ROM keeps i and i - 1 in two registers and does not reduce
 *    the index (0x80112210). `for (i = 5; i >= 0; i--)` is reduced to a
 *    walking offset.
 *  - the three `arg1->cur = 0; D_801F6860 = k; D_801E65A8 = 1;` tails are
 *    in that order (six orders measured; the others leave a store in the
 *    wrong place or the first tail merged into the other two).
 *  - case 3's toggle is func_80110520's body written out; with it written
 *    out the ROM's code is reproduced, so nothing says it was a call.
 *  - `(s32)arg1->cur` is tested signed throughout (bgtz/blez/slti at
 *    0x80111114, 0x80111138, 0x80111B4C, 0x80111D4C). */
extern f32      D_801E58A0;
extern s32      D_801E5894;
extern f32      D_801E6598;
extern s32      D_801E65A8;
extern s32      D_801E65B8;
extern f32      D_801E6614[4];
extern char    *D_801EAD5C[];
extern char    *D_801EADF8[][3];
extern f32      D_801F60A0[];
extern s32      D_801F6128[];
extern s32      D_801F6860;
extern ObjB     D_801F9208;

int  abs(int x);
s32  sprintf(char *s, const char *fmt, ...);
f32  sinf(f32 x);
void func_8010E400(void);
void func_8010F1AC(s32 n);
void func_8010F520(s32 n);
s32  func_801100B8(s32 *input, State *state);
s32  func_80112808(s32 slot);
void func_8012519C(void);
void *func_801469E4(s16 x, s16 y, u8 r, u8 g, u8 b, u8 a, f32 sx, f32 sy, u8 state, void *text, u8 centered);

#define PULSE(k) (sinf(D_801E58A0 * (k)) * 90.0f + 128.0f + 38.0f)
#define ITEM_ALPHA(n) \
    ((arg1->cur == (n)) ? ((D_801E65A0 != 0) ? pulse / 2.0f : pulse) : ((D_801E65A0 != 0) ? 0x80 : 0xFF))
#define ITEM_SCALE(n) ((arg1->cur == (n)) ? 1.0f : 0.8f)

s32 func_80110598(s32 *arg0, State *arg1) {
    char buf[256];
    s32 i;
    s32 j;
    s32 k;
    s32 m;
    u32 count;
    s32 xoff;
    f32 pulse;
    s32 saved;

    func_80145680(1);
    func_801469E4(260, D_801F60A0[0] / 4.0f + 227.0f, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 1, D_801EADF8[10][D_801E7530[0].unk56], 1);
    func_80145680(0);
    D_801F65A8[0].unk0C = 35.0f - D_801F60A0[2];
    D_801F65A8[1].unk0C = 85.0f - D_801F60A0[1];
    D_801F65A8[2].unk0C = 135.0f - D_801F60A0[0];
    D_801F65A8[3].unk0C = D_801F60A0[0] + 185.0f;
    D_801F65A8[4].unk0C = D_801F60A0[1] + 235.0f;
    D_801F65A8[5].unk0C = D_801F60A0[2] + 285.0f;
    D_80269F40[0]->unkBC.x = 1.5f;
    D_80269F40[1]->unkBC.x = 1.5f;
    D_80269F40[2]->unkBC.x = 1.5f;
    D_80269F40[2]->unkBC.y = 1.0f;
    count = 0;
    D_801F6128[4] = 1;
    D_80269F40[2]->unkBC.z = 1.0f;
    if (D_801E65A8 != 0) {
        for (k = 0; k < 6; k++) {
            if ((D_801EAA44[D_801EAB24].unk04 >> (k * 5)) & 1) {
                count += 2;
            }
            if ((D_801EAA44[D_801EAB24].unk04 >> (k * 5 + 1)) & 1) {
                count += 2;
            }
            if ((D_801EAA44[D_801EAB24].unk04 >> (k * 5 + 2)) & 1) {
                count += 2;
            }
            if ((D_801EAA44[D_801EAB24].unk04 >> (k * 5 + 3)) & 1) {
                count += 3;
            }
            if ((D_801EAA44[D_801EAB24].unk04 >> (k * 5 + 4)) & 1) {
                count += 2;
            }
            count += (D_801EAA44[D_801EAB24].unk08 >> (k * 5)) & 1;
            count += (D_801EAA44[D_801EAB24].unk08 >> (k * 5 + 1)) & 1;
            count += (D_801EAA44[D_801EAB24].unk08 >> (k * 5 + 2)) & 1;
            count += (D_801EAA44[D_801EAB24].unk08 >> (k * 5 + 4)) & 1;
        }
        count = count * 100 / 90;
        func_80145680(1);
        sprintf(buf, D_801EADF8[12][D_801E7530[0].unk56], D_801EAA44[D_801EAB24].unk0C,
                (D_801EAA44[D_801EAB24].unk10 < 3) ? 3 : D_801EAA44[D_801EAB24].unk10);
        func_801469E4(160, 80, 0xFF, 0xFF, 0, 0xFF, 0.8f, 0.8f, 1, buf, 1);
        sprintf(buf, D_801EADF8[11][D_801E7530[0].unk56], count);
        func_801469E4(160, 90, 0xFF, 0xFF, 0, 0xFF, 0.8f, 0.8f, 1, buf, 1);
        func_80145680(0);
    }
    if (D_801E65A4 != 0) {
        D_80269F40[0]->unkBC.x = 0.9f;
        D_80269F40[1]->unkBC.x = 0.9f;
        D_80269F40[2]->unkBC.x = 0.0f;
        D_80269F40[2]->unkBC.y = 0.0f;
        D_801F6128[4] = 2;
        D_801F6128[5] = 3;
        D_80269F40[2]->unkBC.z = 0.0f;
    }
    for (i = 0; i < 6; i++) {
        if (i == D_801EAB24 && (D_801E65A8 != 0 || D_801E65A0 != 0)) {
            D_801F65A8[i].unk20 = 0xFF;
            D_801F65A8[i].unk21 = 0xFF;
            D_801F65A8[i].unk22 = 0xFF;
            D_801F65A8[i].unk23 = (arg1->cur == 0) ? PULSE(0.65) : 0xFF;
            D_801F65A8[i].unk18 = 1500;
            D_801F65A8[i].unk1C = 1500;
        } else if (D_801E65A0 != 0 && i == D_801F6864) {
            D_801F65A8[i].unk20 = 0xFF;
            D_801F65A8[i].unk21 = 100;
            D_801F65A8[i].unk22 = 100;
            D_801F65A8[i].unk23 = 0xFF;
            D_801F65A8[i].unk18 = 1400;
            D_801F65A8[i].unk1C = 1400;
        } else {
            D_801F65A8[i].unk20 = 155;
            D_801F65A8[i].unk21 = 155;
            D_801F65A8[i].unk22 = 155;
            D_801F65A8[i].unk23 = 0xFF;
            D_801F65A8[i].unk18 = 0x400;
            D_801F65A8[i].unk1C = 0x400;
        }
    }
    if (arg1->cur == 0 || D_801E65A0 != 0) {
        if (D_801E65B0 != 0 && D_801E65A4 == 0 && D_801E64C8 != 0) {
            if (abs(D_801FAA90[D_80202218].stickX) > 20) {
                if (D_801E65B8 == 0) {
                    if (D_801FAA90[D_80202218].stickX > 0) {
                        if (D_801EAB24 < 5) {
                            D_801EAB24++;
                            func_801793DC(0xD4, 100, 0x80, 0x80);
                        }
                    } else if (D_801EAB24 > 0) {
                        func_801793DC(0xD4, 100, 0x80, 0x80);
                        D_801EAB24--;
                    }
                    D_801E65B8 = 8;
                }
            }
        }
        if (D_801E65B8 != 0) {
            D_801E65B8--;
        }
    } else {
        D_801E65B8 = 8;
    }
    func_80145680(1);
    for (i = 0; i < 6; i++) {
        switch (i) {
        case 0:
            xoff = -D_801F60A0[2];
            break;
        case 1:
            xoff = -D_801F60A0[1];
            break;
        case 2:
            xoff = -D_801F60A0[0];
            break;
        case 3:
            xoff = D_801F60A0[0];
            break;
        case 4:
            xoff = D_801F60A0[1];
            break;
        case 5:
            xoff = D_801F60A0[2];
            break;
        }
        func_80145680(1);
        if (func_80112808(i)) {
            func_801469E4(i * 50 + (s16)(xoff + 35), D_801E65B4 + 30, 0xFF, 0xFF, 0, 0xFF, 0.8f, 0.8f, 1, D_801EAD5C[D_801E7530[0].unk56], 1);
        } else {
            func_801469E4(i * 50 + (s16)(xoff + 35), D_801E65B4 + 30, 0xFF, 0xFF, 0xFF, 0xFF, 0.8f, 0.8f, 1, &D_801EAA44[i], 1);
        }
        func_80145680(0);
    }
    func_80145680(0);
    func_8012519C();
    pulse = PULSE(0.65);
    D_80269F40[0]->unk78.x = D_801E6614[2];
    D_80269F40[0]->unk78.y = sinf(D_801E58A0 * 0.2) * 0.1 + 3.14;
    D_80269F40[0]->unk78.z = sinf(D_801E58A0 * 0.15) * 0.1;
    D_80269F40[1]->unk78.x = D_801E6614[1];
    D_80269F40[1]->unk78.y = sinf(D_801E58A0 * 0.3) * 0.1 + 3.14;
    D_80269F40[1]->unk78.z = sinf(D_801E58A0 * 0.15) * 0.1;
    D_80269F40[2]->unk78.x = D_801E6614[0];
    D_80269F40[2]->unk78.y = sinf(D_801E58A0 * 0.1) * 0.1 + 3.14;
    D_80269F40[2]->unk78.z = sinf(D_801E58A0 * 0.15) * 0.1;
    for (j = 0; j < D_801EC860; j++) {
        func_8015C350(&D_80269F40[j]->unk9C, &D_80269F40[j]->unk78.x);
    }
    if (D_801E65A0 == 0) {
        if (arg1->cur == 0) {
            arg1->items[0].unk04 = D_801EAB24 * 50 + 35;
        }
        if (D_801E65B0 != 0) {
            func_801100B8(arg0, arg1);
        }
        if ((s32)arg1->cur <= 0) {
            if (D_801E65A8 == 0) {
                arg1->cur = 1;
            }
        }
        if ((s32)arg1->cur > 0) {
            if (D_801E65A8 != 0) {
                arg1->cur = 0;
            }
        }
    } else {
        D_801F9208.unk0C -= (D_801F9208.unk0C - (f32)(D_801EAB24 * 50 + 35)) / 3.0f;
        D_801F9208.unk10 -= (D_801F9208.unk10 - 60.0f) / 3.0f;
    }
    if (D_801E65A4 == 0) {
        for (m = 0; m < D_801EC860; m++) {
            D_80269F40[m]->unk26 = 0xFF;
        }
        saved = arg1->cur;
        if (D_801E65A8 != 0) {
            arg1->cur = D_801F6860;
        }
        func_801469E4(D_801F60A0[0] + 160.0f, D_801E65B4 + 95, 0xFF, 0xFF, 0xFF, ITEM_ALPHA(1), ITEM_SCALE(1), ITEM_SCALE(1), 1, D_801EADF8[0][D_801E7530[0].unk56], 1);
        func_801469E4(160.0f - D_801F60A0[1], D_801E65B4 + 126, 0xFF, 0xFF, 0xFF, ITEM_ALPHA(2), ITEM_SCALE(2), ITEM_SCALE(2), 1, D_801EADF8[1][D_801E7530[0].unk56], 1);
        func_801469E4(D_801F60A0[2] + 160.0f, D_801E65B4 + 159, 0xFF, 0xFF, 0xFF, (arg1->cur == 3) ? pulse : 0xFF, ITEM_SCALE(3), ITEM_SCALE(3), 1,
                      D_801EADF8[(D_801E65A0 != 0 && D_801EAB24 == D_801F6864) ? D_801E65A0 + 3 : D_801E65A0 + 2][D_801E7530[0].unk56], 1);
        arg1->cur = saved;
    } else {
        D_80269F40[2]->unk26 = 0;
        D_80269F40[2]->unk26 = 0;
        func_801469E4(D_801F60A0[0] + 160.0f, D_801E65B4 + 124, 0xFF, 0xFF, 0xFF, ITEM_ALPHA(2), ITEM_SCALE(2), ITEM_SCALE(2), 1, D_801EADF8[5][D_801E7530[0].unk56], 1);
        func_801469E4(160.0f - D_801F60A0[0], D_801E65B4 + 159, 0xFF, 0xFF, 0xFF, ITEM_ALPHA(3), ITEM_SCALE(3), ITEM_SCALE(3), 1, D_801EADF8[6][D_801E7530[0].unk56], 1);
        func_80145680(1);
        func_801469E4(D_801F60A0[0] + 160.0f, D_801E65B4 + 78, 0xFF, 50, 50, 0xFF, 1.0f, 1.0f, 1, D_801EADF8[7][D_801E7530[0].unk56], 1);
        if (D_801E7530[0].unk56 == 2) {
            func_801469E4(160.0f - D_801F60A0[0], D_801E65B4 + 93, 0xFF, 50, 50, 0xFF, 0.8f, 1.0f, 1, D_801EADF8[8][D_801E7530[0].unk56], 1);
        } else {
            func_801469E4(160.0f - D_801F60A0[0], D_801E65B4 + 93, 0xFF, 50, 50, 0xFF, 1.0f, 1.0f, 1, D_801EADF8[8][D_801E7530[0].unk56], 1);
        }
        func_80145680(0);
        if ((s32)arg1->cur < 2) {
            arg1->cur = 2;
        }
        if ((s32)arg1->cur > 3) {
            arg1->cur = 3;
        }
        if (*arg0 == 4) {
            *arg0 = 6;
            if (arg1->cur == 2) {
                if (D_801E65A4 == 2) {
                    *arg0 = 4;
                    D_801E65B0 = 0;
                    arg1->cur = 1;
                    D_801E65A4 = 3;
                } else {
                    D_801EAA44[D_801EAB24] = D_801EAA44[D_801F6864];
                    func_80132CAC();
                    func_80132DA8();
                    D_801E65A4 = 0;
                    arg1->cur = 3;
                }
            } else {
                if (D_801E65A4 == 2) {
                    arg1->cur = 2;
                }
                D_801E65A4 = 0;
            }
        }
    }
    if (D_801FAA90[D_80202218].unk036[1] != 0) {
        if (D_801E65A0 != 0) {
            D_801EAB24 = D_801F6864;
        } else if (D_801E65A8 != 0) {
            *arg0 = 6;
            D_801E65A8 = 0;
            arg1->cur = D_801F6860;
        }
    }
    if (D_801E65A8 != 0) {
        D_801F6128[5] = 0;
    }
    if (*arg0 == 0 || *arg0 == 1) {
        if ((s32)arg1->cur > 0) {
            D_801E6614[arg1->cur - 1] = 6.28f;
        }
    }
    D_801E6614[0] *= 0.9;
    D_801E6614[1] *= 0.9;
    D_801E6614[2] *= 0.9;
    if (*arg0 == 5) {
        if (D_801E65A4 == 0) {
            D_801E58A4 = 1;
            D_801E65A8 = 0;
            func_8010E400();
            D_801E65A0 = 0;
            D_801E65A4 = 0;
            func_8010F1AC(3);
            D_801E65AC = 1;
            D_801E65B0 = 0;
            return 1;
        }
        D_801E65A8 = 0;
        D_801E65A4 = 0;
    }
    if (D_801E65A4 != 0) {
        D_801E6598 = 40.0f;
    } else {
        D_801E6598 = 0.0f;
    }
    if (*arg0 == 4) {
        if (D_801E65A0 != 0) {
            func_801793DC(0xD8, 100, 0x80, 0x80);
        }
        switch (arg1->cur) {
        case 0:
            switch (D_801F6860) {
            case 1:
                if (D_801EAA44[D_801EAB24].unk00 == 0xD) {
                    arg1->cur = 2;
                    D_801E58A4 = 5;
                    D_801E65A8 = 0;
                    func_8010E400();
                    D_801E65B0 = 0;
                    func_8010F1AC(3);
                } else {
                    D_801E65B0 = 0;
                    D_801E5894 = 1;
                    func_8010E400();
                    D_801E65A8 = 0;
                    func_8010F1AC(3);
                }
                return 1;
            case 2:
                if (D_801EAA44[D_801EAB24].unk00 == 0xD) {
                    arg1->cur = 2;
                    D_801E65A8 = 0;
                    func_8010E400();
                    func_8010F1AC(3);
                    D_801E65B0 = 0;
                    return 1;
                }
                D_801E65A4 = 2;
                D_801E65A8 = 0;
                arg1->cur = 2;
                break;
            case 3:
                if (func_80112808(D_801EAB24)) {
                    if (D_801E65A0 != 0) {
                        D_801EAA44[D_801EAB24] = D_801EAA44[D_801F6864];
                        func_80132CAC();
                        func_80132DA8();
                        D_801E65A4 = 0;
                        D_801E65A8 = 0;
                        D_801E65A0 = 0;
                        arg1->cur = 3;
                        break;
                    }
                }
                if (D_801E65A0 == 0) {
                    D_801F6864 = D_801EAB24;
                } else if (D_801EAB24 != D_801F6864) {
                    D_801E65A4 = 1;
                }
                D_801E65A0 = D_801E65A0 == 0;
                D_801E58A8--;
                if (D_801E65A0 == 0) {
                    D_801E65A8 = 0;
                    arg1->cur = 3;
                }
                break;
            }
            break;
        case 1:
            if (D_801E65A4 == 3) {
                func_8010E400();
                D_801E65A8 = 0;
                arg1->cur = 2;
                func_8010F1AC(3);
                D_801E65B0 = 0;
                return 1;
            }
            D_801EAB24 = 0;
            for (i = 0; i < 6; i++) {
                if (D_801EAA44[i].unk00 != 0xD) {
                    D_801EAB24 = i;
                }
            }
            arg1->cur = 0;
            D_801F6860 = 1;
            D_801E65A8 = 1;
            break;
        case 2:
            for (i = 6; i > 0; i--) {
                if (D_801EAA44[i - 1].unk00 == 0xD) {
                    D_801EAB24 = i - 1;
                }
            }
            arg1->cur = 0;
            D_801F6860 = 2;
            D_801E65A8 = 1;
            break;
        case 3:
            D_801EAB24 = 0;
            for (i = 0; i < 6; i++) {
                if (D_801EAA44[i].unk00 != 0xD) {
                    D_801EAB24 = i;
                }
            }
            arg1->cur = 0;
            D_801F6860 = 3;
            D_801E65A8 = 1;
            break;
        case 4:
            func_8010E400();
            func_8010F1AC(3);
            D_801E65B0 = 0;
            return 1;
        }
    }
    func_8010F520(3);
    return 0;
}
