/* func_801170DC (src/code_80117020.c), the sound options screen's per-frame
 * draw and input. NOT LANDED: the C is complete, the assembler layer is not.
 *
 * SCORE: 1321/1321 with notes/fixup_asm-likely-fp-branch-pads-jump.patch
 * applied to tools/fixup_asm.py, and a LINKED `make verify` then reports the
 * ROM identical. With the tool as it stands: 1317 instructions for 1321, LCS
 * 1305/1321 -- one `nop` missing at each of 0x80117A54, 0x80117C14,
 * 0x80117DD8 and 0x801180C8 (the pad behind an emptied `bc1fl` slot, see the
 * patch), and the twelve branch offsets that span them. Nothing else differs.
 *
 * To land: apply the patch (owner's call; its measurement is in its header),
 * replace the pragma in src/code_80117020.c with the body below (the externs
 * and prototypes it needs are already in that file), make verify.
 *
 * What the ROM decided:
 *  - FADE is one expression written out at each use: 255 at full, and
 *    (110 - x) * 255 / 110 clamped at 0 once x is under 111 (the first test
 *    is against 111, the value against 110; both are the ROM's). Multiplied
 *    by the pulse it is `k * (c ? a : b)`, the product in each arm, which is
 *    where the four bc1fl sites come from.
 *  - the sliders' loop has a counter of its own (`j`, in $a2: no call in the
 *    loop); the actor loop's is `i` ($s0).
 *  - `D_801F6DC0.unk0C` is set before `D_801F7CB8.unk0C`: the ROM anchors
 *    D_801F60A0's addresses on [2], the first one the block meets
 *    (la at 0x80117528, [1] and [0] at -4 and -8 off it in the loop).
 *  - the stick's step is narrowed to s16 before it is added (sll/sra 16 at
 *    0x80117458).
 *  - only slider 1 clicks (func_801C08E4 with a five-frame gap); case 0 has
 *    no such block in the ROM.
 *  - `(s32)arg1->cur >= 2` is a signed test (slti at 0x801184B4), as the
 *    switch in func_801190BC is.
 *  - no local buffer here: the frame's 8 bytes at 0x30($sp) are reload's
 *    (built without one the frame is the ROM's 0x70). */
#define FADE(x, full) \
    ((D_801F6128[4] < 2) \
        ? (((111.0f - (x)) * 255.0f / 110.0f > 255.0f) \
            ? (full) \
            : (((110.0f - (x)) * 255.0f / 110.0f < 0) ? 0 : (110.0f - (x)) * 255.0f / 110.0f)) \
        : (full))
#define FADE_HALF(x) \
    ((D_801F6128[4] < 2) \
        ? (((111.0f - (x)) * 255.0f / 110.0f > 255.0f) \
            ? 0x7F \
            : (((110.0f - (x)) * 255.0f / 110.0f < 0) ? 0 : (110.0f - (x)) * 255.0f / 110.0f / 2.0f)) \
        : 0x7F)
#define PULSE(k) (sinf(D_801E58A0 * (k)) * 90.0f + 128.0f + 38.0f)

s32 func_801170DC(MenuInput *arg0, State *arg1) {
    s32 i;
    s32 j;

    func_80145680(1);
    func_801469E4(260, D_801F60A0[0] / 4.0f + 227.0f, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 1, D_801EAE70[D_801E7530[0].unk56], 1);
    func_80145680(0);
    if (D_801E6608 == 0) {
        D_80269F40[0]->unk78.x = D_801E6614[1];
        D_80269F40[0]->unk78.y = sinf(D_801E58A0 * 0.2) * 0.1 + 3.14;
        D_80269F40[0]->unk78.z = sinf(D_801E58A0 * 0.15) * 0.1;
        D_80269F40[1]->unk78.x = D_801E6614[0];
        D_80269F40[1]->unk78.y = sinf(D_801E58A0 * 0.3) * 0.1 + 3.14;
        D_80269F40[1]->unk78.z = sinf(D_801E58A0 * 0.15) * 0.1;
        D_80269F40[2]->unk78.x = D_801E6614[3];
        D_80269F40[2]->unk78.y = sinf(D_801E58A0 * 0.15) * 0.1 + 3.14;
        D_80269F40[2]->unk78.z = sinf(D_801E58A0 * 0.2) * 0.1;
        D_80269F40[3]->unk78.x = D_801E6614[2];
        D_80269F40[3]->unk78.y = sinf(D_801E58A0 * 0.19) * 0.1 + 3.14;
        D_80269F40[3]->unk78.z = sinf(D_801E58A0 * 0.2) * 0.1;
    }
    switch (arg1->cur) {
    case 0:
        D_801E65C4 += (s16)(D_801FAA90[D_80202218].stickX / 30);
        break;
    case 1:
        D_801E65C0 += (s16)(D_801FAA90[D_80202218].stickX / 30);
        if (D_801FAA90[D_80202218].stickX != 0) {
            if (D_801E66B4 == 0) {
                func_801C08E4(0x83, 100, 0x80, 0, -1);
                D_801E66B4 = 5;
            } else {
                D_801E66B4--;
            }
        }
        break;
    }
    D_801F6DC0.unk0C = 2.0f * D_801F60A0[2] + 260.0f;
    D_801F7CB8.unk0C = 270.0f - D_801F60A0[1];
    if (D_801E65C0 < 0) {
        D_801E65C0 = 0;
    }
    if (D_801E65C0 > 160) {
        D_801E65C0 = 160;
    }
    if (D_801E65C4 < 0) {
        D_801E65C4 = 0;
    }
    if (D_801E65C4 > 160) {
        D_801E65C4 = 160;
    }
    for (j = 0; j < 16; j++) {
        D_801F6E38[j].unk0C = (j * 6 + 135) + D_801F60A0[2];
        D_801F6E38[j].unk23 = FADE(D_801F60A0[0], 0xFF);
        D_801F7578[j].unk0C = (j * 6 + 135) - 2.0f * D_801F60A0[1];
        D_801F7578[j].unk23 = FADE(D_801F60A0[0], 0xFF);
        if ((f32)(D_801E65C4 - 5) / 10.0 < j) {
            D_801F6E38[j].unk23 = FADE_HALF(D_801F60A0[0]);
        }
        if ((f32)(D_801E65C0 - 5) / 10.0 < j) {
            D_801F7578[j].unk23 = FADE_HALF(D_801F60A0[0]);
        }
    }
    func_8012643C();
    for (i = 0; i < D_801EC860; i++) {
        func_8015C350(&D_80269F40[i]->unk9C, &D_80269F40[i]->unk78.x);
    }
    if (arg1->cur == 1) {
        D_801F7CB8.unk23 = FADE(D_801F60A0[0], 255.0f) * PULSE(0.65) / 255.0f;
    } else {
        D_801F7CB8.unk23 = FADE(D_801F60A0[0], 0xFF);
    }
    if (arg1->cur == 0) {
        D_801F6DC0.unk23 = FADE(D_801F60A0[0], 255.0f) * PULSE(0.65) / 255.0f;
    } else {
        D_801F6DC0.unk23 = FADE(D_801F60A0[0], 0xFF);
    }
    if (arg1->cur == 2) {
        func_801469E4(D_801F60A0[0] + 173.0f, 161, 0xFF, 0xFF, 0xFF, FADE(D_801F60A0[0], 255.0f) * PULSE(0.65) / 255.0f, 1.0f, 1.0f, 1, D_801EADEC[D_801E7530[0].unk56], 1);
    } else {
        func_801469E4(D_801F60A0[0] + 173.0f, 161, 0xFF, 0xFF, 0xFF, FADE(D_801F60A0[0], 0xFF), 0.8f, 0.8f, 1, D_801EADEC[D_801E7530[0].unk56], 1);
    }
    if (arg1->cur == 3) {
        func_801469E4(175, D_801F60A0[1] + 193.0f, 0xFF, 0xFF, 0xFF, FADE(D_801F60A0[0], 255.0f) * PULSE(0.65) / 255.0f, 1.0f, 1.0f, 1, D_801EAD8C[D_801E7530[0].unk56], 1);
    } else {
        func_801469E4(175, D_801F60A0[1] + 193.0f, 0xFF, 0xFF, 0xFF, FADE(D_801F60A0[0], 0xFF), 0.8f, 0.8f, 1, D_801EAD8C[D_801E7530[0].unk56], 1);
    }
    func_801469E4(160, 30, 0xFF, 0xFF, 0xFF, FADE(D_801F60A0[0], 0xFF), 0.8f, 0.8f, 1, D_801EAD38[D_801E7530[0].unk56], 1);
    func_8012519C();
    func_801100B8(arg0, arg1);
    if (arg0->code == 0 || arg0->code == 1) {
        D_801E6614[arg1->cur] = 6.28f;
    }
    D_801E6614[0] *= 0.9;
    D_801E6614[1] *= 0.9;
    D_801E6614[2] *= 0.9;
    D_801E6614[3] *= 0.9;
    if (arg0->code == 4 || arg0->code == 5) {
        if ((s32)arg1->cur >= 2 || arg0->code == 5) {
            if (D_801E64C0 == 1 && D_801E64C8 == 0) {
                return 0;
            }
            func_8010E400();
            func_8010F1AC(4);
            D_80269F40[4]->unkDC->unk08 = 0;
            func_80133998(D_80269F40[4], 1, 0, 0, 0.7f);
            return 1;
        }
    }
    func_8010F520(4);
    return 0;
}
