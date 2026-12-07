/* func_80112F80 (src/code_80112830.c), the title menu's per-frame draw and
 * input: the four entries, the banners' sway, the idle timeout into the demo.
 * NOT LANDED: the C is complete, the assembler layer is not.
 *
 * SCORE: 1417/1417 with notes/fixup_asm-likely-fp-branch-pads-jump.patch AND
 * notes/fixup_asm-jump-slot-mul-pad.patch applied to tools/fixup_asm.py (in
 * that order), and a LINKED `make verify` from a from-scratch split then
 * reports the ROM identical (sha1 270be17b3c8da9b88a7b99c2a545b0bce16837f4).
 *   tool as it stands:        1409 instructions for 1417, LCS 1395/1417
 *   + the pending rule:       1413 instructions,          LCS 1403/1417
 *   + pass 0d (the new one):  1417/1417
 * The eight missing words are all `nop`: at each of the four selected-entry
 * alphas, the pad behind the emptied `bc1fl` slot (0x801137E8, 0x801139C8,
 * 0x80113BAC, 0x80113D90: the pending rule) and the pad at the head of the
 * block behind the `j` whose slot held the other arm's multiply (0x801137F8,
 * 0x801139D8, 0x80113BBC, 0x80113DA0: pass 0d, measured in that patch's
 * header -- ten sites in the ROM, 168 of 168 objects unchanged). The other
 * differing words are the fourteen branch offsets that span them. Nothing
 * else differs.
 *
 * To land (owner's call on the two tool rules): apply both patches; in
 * src/code_80112830.c change the prototype `s32 func_80112F80(void *arg0,
 * void *arg1);` to `(MenuInput *arg0, State *arg1)` and replace the pragma with
 * everything below; append `D_801F69D0 = 0x801F69D0; // size:0x2B8` to
 * linker_scripts/symbol_addrs.txt; split from scratch, make verify.
 *
 * What the ROM decided (each measured with the tool as it stands, LCS/1417):
 *  - the selected entry's brightness is `D_801E65D8[i] / 255` in all four
 *    arms, not `[0]`..`[3]`: 1374 against 1124. cse folds the index inside
 *    each `if (i == k)` (the ROM's absolute `lw %lo(D_801E65D8 + 4k)`), but
 *    the address pseudos they leave behind are loop.c movables: with them
 *    D_801E65D8's address has savings 5 and life 5, which at the threshold
 *    it meets (61 less 3 for each of the four moved before it) is
 *    49 * 25 = 1225 against the loop's 1191 insns, so it is moved and the
 *    clamps get the walking pointer in $s5. With constant indices it has
 *    savings 2 and stays. One more move is also what keeps 3.14 in the loop
 *    (life 88 at threshold 10 or 13); it is then loaded there into $f20,
 *    and the 0.0f sits in $s7 (`mtc1 $s7,$f14` at every compare with zero),
 *    as the ROM has both. (.loop: "Insn 447: regno 252 (life 5), move-insn
 *    savings 5 moved", "Insn 2611: regno 1192 (life 88) ... not desirable".)
 *  - every entry's y is `i * 35 + K` (53, 63, 73, 83), in the dim arms too:
 *    1382 against 1374 with the literals 53/98/143/188 there. In the dim
 *    arms cse folds all four sums to constants in pseudos. loop.c moves the
 *    first two out of the loop (life 79 at thresholds 43 and 19), where they
 *    get no register and are rebuilt at the call, last (`addiu $a1,$zero,
 *    0x35` at 0x8011335C, 0x62 at 0x80113480); by the last two the
 *    threshold is 13 (79 * 13 < 1191) and they stay where the sum was
 *    computed, ahead of the alpha (0x801134EC, 0x80113614). A literal is
 *    loaded last in all four. In the lit arms cse has lost `i` by then (its
 *    path is ten branches long) and the sum is the ROM's
 *    `addiu $a1,$t0,K` off the i * 35 induction variable.
 *  - the two clamps test `D_801E65C8[i] < D_801E65D8[i]` and `>` with the
 *    target on the left: 1395 against 1382. The later of the two loads is
 *    the giv loop.c reduces first, and the ROM steps D_801E65D8's pointer
 *    ahead of D_801E65C8's (0x801140E8, 0x80114108).
 *  - both clamps have an `else` that stores the target, so the second undoes
 *    the first's step: the ROM's own logic.
 *  - `(s32)arg1->cur > 0` is a signed test (blez at 0x801143A8), as
 *    func_801170DC's and func_801190BC's are.
 *  - D_801F69D0 is six ObjB directly ahead of D_801F6C88 (0x801F69D0 +
 *    6 * 0x74 = 0x801F6C88); the ROM walks their unk0C from 0x801F69DC in
 *    steps of 0x74. Nothing else in the ROM references them.
 *  - the cursor's easing in the `else` of `D_801E64C8 != 0` is the head of
 *    func_801100B8 (src/code_8010E0D0.c) written out again.
 *  - D_801E7584 is D_801E7530[0].unk54 and D_801FB108 is
 *    D_801FAA90[4].unk036[2] (notes/reconcile/BLOCKERS.md). */
extern s32      D_801E589C;
extern f32      D_801E58A0;
extern s32      D_801E64C0;
extern s32      D_801E65C8[4];
extern s32      D_801E65D8[4];
extern f32      D_801E65E8[4];
extern f32      D_801E65F8[4];
extern u8       D_801E6624;
extern u8       D_801E6625;
extern u8       D_801E6626;
extern s32      D_801E6628;
extern char    *D_801EAD20[][3];
extern char    *D_801EADC8[];
extern f32      D_801F60A0[];
extern s32      D_801F63FC;
extern s32      D_801F6400;
extern ObjB     D_801F69D0[];
extern s32      D_80297BEC;

void func_8010E400(void);
void func_8010F1AC(s32 n);
void func_8010F520(s32 n);
s32  func_801100B8(s32 *input, State *state);
void func_8012519C(void);
void func_80180644(void);
void *func_801469E4(s16 x, s16 y, u8 r, u8 g, u8 b, u8 a, f32 sx, f32 sy, u8 state, void *text, u8 centered);
f32  sinf(f32 x);

#define ABS(x) ((x) > 0 ? (x) : -(x))
#define FADE(x, full) \
    ((D_801F6128[4] < 2) \
        ? (((111.0f - (x)) * 255.0f / 110.0f > 255.0f) \
            ? (full) \
            : (((110.0f - (x)) * 255.0f / 110.0f < 0) ? 0 : (110.0f - (x)) * 255.0f / 110.0f)) \
        : (full))
#define PULSE(k) (sinf(D_801E58A0 * (k)) * 90.0f + 128.0f + 38.0f)

s32 func_80112F80(MenuInput *arg0, State *arg1) {
    s32 i;
    s32 j;

    D_801E589C = 0;
    func_8012643C();
    if (arg0->code != 6) {
        D_801E6628 = 600;
    }
    for (i = 0; i < 6; i++) {
        if (D_801F69D0[i].unk0C < 44.0f) {
            D_801F69D0[i].unk0C += 2.0f;
        }
    }
    for (i = 0; i < 4; i++) {
        if (arg1->cur == i + 1) {
            D_801E65C8[i] = 0xFF;
            D_801E65E8[i] = 0.25f;
        } else {
            D_801E65C8[i] = 0xB4;
            D_801E65E8[i] = 0.1f;
        }
        if (D_801E65E8[i] < D_801E65F8[i]) {
            if (ABS(D_801E65E8[i] - D_801E65F8[i]) > 0.04) {
                D_801E65F8[i] -= 0.01;
            } else {
                D_801E65F8[i] = D_801E65E8[i];
            }
        }
        if (D_801E65E8[i] > D_801E65F8[i]) {
            if (ABS(D_801E65E8[i] - D_801E65F8[i]) > 0.04) {
                D_801E65F8[i] += 0.01;
            } else {
                D_801E65F8[i] = D_801E65E8[i];
            }
        }
        if (D_801E65C8[i] < D_801E65D8[i]) {
            D_801E65D8[i] -= 2;
        } else {
            D_801E65D8[i] = D_801E65C8[i];
        }
        if (D_801E65C8[i] > D_801E65D8[i]) {
            D_801E65D8[i] += 2;
        } else {
            D_801E65D8[i] = D_801E65C8[i];
        }
        if (arg1->cur != i + 1) {
            if (i == 0) {
                func_801469E4(D_801F60A0[1] + 199.0f, i * 35 + 53, D_801E6624, D_801E6625, D_801E6626, FADE(D_801F60A0[0], 0xFF), 0.8f, 0.8f, 1, D_801EAD20[i][D_801E7530[0].unk56], 1);
            }
            if (i == 1) {
                func_801469E4(199.0f - D_801F60A0[0], i * 35 + 63, D_801E6624, D_801E6625, D_801E6626, FADE(D_801F60A0[0], 0xFF), 0.8f, 0.8f, 1, D_801EAD20[i][D_801E7530[0].unk56], 1);
            }
            if (i == 2) {
                func_801469E4(D_801F60A0[2] + 199.0f, i * 35 + 73, D_801E6624, D_801E6625, D_801E6626, FADE(D_801F60A0[0], 0xFF), 0.8f, 0.8f, 1, D_801EAD20[i][D_801E7530[0].unk56], 1);
            }
            if (i == 3) {
                func_801469E4(D_801F60A0[2] + 199.0f, i * 35 + 83, D_801E6624, D_801E6625, D_801E6626, FADE(D_801F60A0[0], 0xFF), 0.8f, 0.8f, 1, D_801EADC8[D_801E7530[0].unk56], 1);
            }
        } else {
            if (i == 0) {
                func_801469E4(D_801F60A0[1] + 199.0f, i * 35 + 53, D_801E6624, D_801E6625, D_801E6626, FADE(D_801F60A0[0], 255.0f) * PULSE(0.65) * (D_801E65D8[i] / 255) / 255.0f, 1.0f, 1.0f, 1, D_801EAD20[i][D_801E7530[0].unk56], 1);
            }
            if (i == 1) {
                func_801469E4(199.0f - D_801F60A0[0], i * 35 + 63, D_801E6624, D_801E6625, D_801E6626, FADE(D_801F60A0[0], 255.0f) * PULSE(0.65) * (D_801E65D8[i] / 255) / 255.0f, 1.0f, 1.0f, 1, D_801EAD20[i][D_801E7530[0].unk56], 1);
            }
            if (i == 2) {
                func_801469E4(D_801F60A0[2] + 199.0f, i * 35 + 73, D_801E6624, D_801E6625, D_801E6626, FADE(D_801F60A0[0], 255.0f) * PULSE(0.65) * (D_801E65D8[i] / 255) / 255.0f, 1.0f, 1.0f, 1, D_801EAD20[i][D_801E7530[0].unk56], 1);
            }
            if (i == 3) {
                func_801469E4(D_801F60A0[2] + 199.0f, i * 35 + 83, D_801E6624, D_801E6625, D_801E6626, FADE(D_801F60A0[0], 255.0f) * PULSE(0.65) * (D_801E65D8[i] / 255) / 255.0f, 1.0f, 1.0f, 1, D_801EADC8[D_801E7530[0].unk56], 1);
            }
        }
        if (D_801E6608 == 0) {
            D_80269F40[0]->unk78.x = D_801E6614[2];
            D_80269F40[0]->unk78.y = sinf(D_801E58A0 * 0.2) * 0.1 + 3.14;
            D_80269F40[0]->unk78.z = sinf(D_801E58A0 * 0.15) * 0.1;
            D_80269F40[1]->unk78.x = D_801E6614[1];
            D_80269F40[1]->unk78.y = sinf(D_801E58A0 * 0.3) * 0.1 + 3.14;
            D_80269F40[1]->unk78.z = sinf(D_801E58A0 * 0.15) * 0.1;
            D_80269F40[2]->unk78.x = D_801E6614[0];
            D_80269F40[2]->unk78.y = sinf(D_801E58A0 * 0.1) * 0.1 + 3.14;
            D_80269F40[2]->unk78.z = sinf(D_801E58A0 * 0.15) * 0.1;
            D_80269F40[3]->unk78.x = D_801E6614[3];
            D_80269F40[3]->unk78.y = sinf(D_801E58A0 * 0.18) * 0.1 + 3.14;
            D_80269F40[3]->unk78.z = sinf(D_801E58A0 * 0.15) * 0.1;
        }
        for (j = 0; j < D_801EC860; j++) {
            func_8015C350(&D_80269F40[j]->unk9C, &D_80269F40[j]->unk78.x);
        }
    }
    D_801F6C88 = 1;
    func_8012519C();
    if (func_80147000(200) == 15) {
        if (D_80269F40[4]->unkDC->unk02 == 2 && D_80269F40[4]->unkDC->unk08 != 0) {
            D_80269F40[4]->unkDC->unk08 = 0;
            func_80133998(D_80269F40[4], 3, 0, 1, 1.0f);
            func_80133998(D_80269F40[4], 2, 1, 1, 1.0f);
        }
    }
    D_801E6628--;
    if (D_801E6628 == 0) {
        D_801E58A4 = 7;
        D_801E6608 = 31;
        D_801E6628 = 600;
        D_801EAB24 = 6;
        D_801F6C88 = 0;
        D_801E5894 = 1;
        D_801E7530[0].unk54 |= 1;
        func_8010E400();
        return 1;
    }
    if (D_801FAA90[4].unk036[2] != 0) {
        D_801EC7F0++;
        if (D_801EC7F0 >= 3) {
            D_801EC7F0 = 0;
        }
    }
    D_801F6128[4] = 1;
    if (D_801E64C8 != 0) {
        func_801100B8(arg0, arg1);
    } else {
        D_801F63FC = (f32)arg1->items[arg1->cur].unk04 + D_801E6598;
        D_801F6400 = arg1->items[arg1->cur].unk08;
        D_801F9208.unk0C -= (D_801F9208.unk0C - (f32)D_801F63FC) / 3.0f;
        D_801F9208.unk10 -= (D_801F9208.unk10 - (f32)D_801F6400) / 3.0f;
    }
    if (arg1->cur == 0 && !(D_80297BEC & 0x800000)) {
        arg1->cur = 1;
    }
    if (arg0->code == 0 || arg0->code == 1) {
        if ((s32)arg1->cur > 0) {
            D_801E6614[arg1->cur - 1] = 6.28f;
        }
    }
    D_801E6614[0] *= 0.9;
    D_801E6614[1] *= 0.9;
    D_801E6614[2] *= 0.9;
    D_801E6614[3] *= 0.9;
    if (arg0->code == 4 || arg0->code == 5) {
        if (D_801E64C0 == 1 && D_801E64C8 == 0) {
            return 0;
        }
        if (D_801E58A4 == 9 || D_801E58A4 == 12) {
            D_801E5894 = 1;
            D_801E7530[0].unk54 |= 1;
        }
        D_801E5894 = 0;
        if (arg1->cur == 2) {
            D_801E5894 = 1;
        }
        func_8010E400();
        func_8010F1AC(4);
        D_80269F40[4]->unkDC->unk08 = 0;
        func_80133998(D_80269F40[4], 1, 0, 0, 0.7f);
        return 1;
    }
    func_80180644();
    func_8010F520(4);
    return 0;
}
