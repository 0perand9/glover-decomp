/* func_80167604, 0x80167604 -- checkpoint, 2705 of 2709 instructions aligned
 * (built 2710).  Enters the state func_8016536C approved: one case per state.
 *
 * Written against the spellings of main @ c73f5ac (the private platform type
 * `Obj`, `unk014` and the rest), BEFORE the merge of main @ 1615a0e.  It goes
 * into src/code_80165340.c in place of the function's GLOBAL_ASM pragma; the
 * declarations it needs (Light, the Prop inside Unk8029020C, the externs and
 * prototypes) are in that file as of this commit.
 *
 * WHAT IS LEFT, two sites:
 *  - case 10 (0x801684B0): the ROM forms (unk06 == 8) & (prev < 4) and
 *    branches on zero; this body forms the two negations, ors them and has
 *    one instruction more.  `!(a && b) || c` and `!(a && b && !c)` both give
 *    this.
 *  - case 30 (0x80169450): `addu $a2,$zero,$zero` stands before the load of
 *    BALL.unkD4 in the ROM and after the FP load here: statement order
 *    (five statements; three orders tried).
 *
 * WHAT WAS FOUND ON THE WAY
 *  - `prev` (the old unk12) is an int: `lh $s1`, compared with `slti`.
 *  - case 32: in each arm the two calls come first and `n = ...; f = ...;`
 *    after them.  The scheduler does not tie either assignment to a call
 *    (callee-saved register, constant source), so `li $s5` ends in the first
 *    call's delay slot and the load of $f20 between the argument moves of
 *    the second; the order `n, call, f, call` puts $f20 first (2697), and
 *    `n, call, call, f` puts it one move early (2701).
 *  - case 36: unk2C->unk84.y is read before `unk28 &= ~0x100` is stored.
 *  - case 15 of the inner switch: `D_80299398 > D_80290188[1]`.
 *  - Actor +0x64 is copied whole as a Vec3f (0x80167D5C..0x80167D74); the
 *    header has three floats there, so the body casts.  To be reported.
 *
 * THE DIFF (ROM | this body), aligned:
 * func_80167604: built 2710, target 2709; aligned-equal 2705/2709; exact-positional 949
 * --- hunk 1: ROM 801684C0..801684C0 (0)  ours +943..+944 (1)
 *       801684B0  lui         $v0, 0x8029
 *       801684B4  lw          $v0, 0x3AC($v0)
 *       801684B8  lh          $v0, 0x6($v0)
 *       801684BC  slti        $v1, $s1, 0x4
 *    !                                                     | xori        $v1, $v1, 0x1
 * --- hunk 2: ROM 801684C4..801684D0 (3)  ours +945..+948 (3)
 *       801684B4  lw          $v0, 0x3AC($v0)
 *       801684B8  lh          $v0, 0x6($v0)
 *       801684BC  slti        $v1, $s1, 0x4
 *       801684C0  xori        $v0, $v0, 0x8
 *    !  801684C4  sltiu       $v0, $v0, 0x1                | sltu        $v0, $zero, $v0
 *    !  801684C8  and         $v0, $v0, $v1                | or          $v0, $v0, $v1
 *    !  801684CC  beqz        $v0, . + 4 + (0x7 << 2)      | bnez        $v0, . + 4 + (0x7 << 2)
 * --- hunk 3: ROM 80169450..80169454 (1)  ours +1940..+1940 (0)
 *       80169440  sw          $a0, 0x4($a2)
 *       80169444  sw          $a1, 0x8($a2)
 *       80169448  addiu       $a0, $v1, -0x34
 *       8016944C  addiu       $a1, $zero, 0x2E
 *    !  80169450  addu        $a2, $zero, $zero            |
 * --- hunk 4: ROM 80169464..80169464 (0)  ours +1944..+1945 (1)
 *       80169454  lui         $t0, 0x802A
 *       80169458  lw          $t0, -0x5B4($t0)
 *       8016945C  lui         $at, 0x8010
 *       80169460  lwc1        $f0, 0x7AE8($at)
 *    !                                                     | addu        $a2, $zero, $zero
 */
void func_80167604(s32 state) {
    Vec3f v;
    Plane *pl;
    s32 i;
    s32 prev = D_8028FBD8.unk12;
    s32 found;
    f32 f;
    s32 n;
    Light *l;

    if (D_802902D8.unkD4->unk04 == 0x21) {
        func_8018D39C(6);
    }
    if (D_8028F9C8.unk100 == &D_8028FBC0) {
        D_8028F9C8.unk100 = &D_802902D8.unk34;
        D_8028F9C8.unk108 = &D_802902D8.unk58;
    }
    if (D_8028FBD8.unk00 != 0 && D_801E7530[0].unk12 != 0) {
        return;
    }
    if (state == 0x1C && func_8015C4C8() != 0) {
        func_801B13CC();
    }
    D_802902D8.unkD4->unk06 = D_802902D8.unkD4->unk04;
    D_802902D8.unkD4->unk04 = state;
    D_8029F978.unkD0->unk0C = 13.0f;
    D_8028FBD8.unk12 = 0;
    D_8028FBD8.unk0C = 0;
    D_8028FBD8.unk114.unk28 &= ~0x10;
    func_8015C924(&D_802902D8);
    if (state != 0x19 && state != 0x1A) {
        D_8028FBD8.unk4D0 = NULL;
    }
    switch (state) {
    case 0:
        if (D_802902D8.unkDC->unk02 == 0x3D) {
            D_802902D8.unkDC->unk0C = 0.666f;
            func_80133998(&D_802902D8, 0x2A, 1, 1, 0.0f);
        } else if (D_802902D8.unkD4->unk06 == 0x1D) {
            func_80133998(&D_802902D8, 0x34, 0, 0, 0.0f);
            func_80133998(&D_802902D8, 0x2A, 1, 1, 0.0f);
        } else if (D_802902D8.unkDC->unk10 != 0x2A) {
            if (D_802902D8.unkDC->unk02 == 7) {
                func_80133B9C(&D_802902D8);
                func_80133998(&D_802902D8, 0x2A, 1, 1, 0.0f);
            } else {
                func_80133998(&D_802902D8, 0x2A, 1, 0, 0.0f);
            }
        }
        func_80175388(&D_802902D8.unkD8->unk058[0].unk1C, 13.0f);
        break;
    case 1:
        if (D_8028FBD8.unk20 > 400) {
            func_80133998(&D_802902D8, 7, 0, 0, 1.0f);
            func_80133998(&D_802902D8, 0x18, 1, 1, 0.0f);
            D_8028FBD8.unk14 = 0;
        } else {
            if (D_802902D8.unkD4->unk06 == 0x1D) {
                func_80133998(&D_802902D8, 0x34, 0, 0, 0.0f);
                D_802902D8.unkDC->unk0C *= 2.0f;
                func_80133998(&D_802902D8, 0x18, 1, 1, 0.0f);
            } else {
                func_80133998(&D_802902D8, 0x18, 1, 0, 0.0f);
            }
            D_8028FBD8.unk14 = -1;
        }
        func_80175388(&D_802902D8.unkD8->unk058[0].unk1C, 13.0f);
        break;
    case 7:
        D_802902D8.unk70 = 0.85f;
        func_80173CE8(8);
        D_8028FBD8.unk00 = 8;
        func_80133998(&D_802902D8, 0x3D, 0, 0, 0.0f);
        func_80175388(&D_802902D8.unkD8->unk058[0].unk1C, 13.0f);
        D_802902D8.unk84.y = D_802902D8.unk78.y;
        func_80178134(0x96, &D_802902D8.unk34, 0x32, 0x80);
        break;
    case 2:
        D_802902D8.unkD0->unk0C = 7.0f;
        if (D_802902D8.unkD4->unk06 == 0x14) {
            D_8028FBD8.unk04 = 5;
            if (D_8029F978.unkD4->unk09 != 0) {
                D_8029F978.unk58.y = -5.0f;
            }
            func_801B13CC();
        }
        D_8028FBD8.unk2C = 0;
        func_80133B9C(&D_802902D8);
        func_80133998(&D_802902D8, 0x2C, 0, 0, 0.0f);
        if (D_8029F978.unkD0->unk30 != 0.0f && D_802902D8.unkD4->unk06 == 0x12 && D_802902D8.unkD8->unk188 == 0) {
            func_801B10B8(&D_8029F978, (Vec3f *)&D_801ED3E0, 10.0f, D_8029F978.unkD0->unk30);
            D_802902D8.unk58.y = D_801EEC40 * 15.0 / 0.05;
            func_80178134(0x13, &D_8029F978.unk34, 0x64, 0x80);
        } else {
            D_802902D8.unk58.y = D_801EEC40 * 7.0 / 0.05;
        }
        func_80175388(&D_802902D8.unkD8->unk058[0].unk1C, 13.0f);
        func_80178134(func_80147000(2) + 0xF9, &D_802902D8.unk34, 0x6E, 0x82);
        D_8028FBD8.unk00 = 1;
        D_802902D8.unk70 = D_8028FBCC;
        if (D_8028FBD8.unk10 == 0x14 && D_8029F978.unkD0->unk30 != 0.0f) {
            D_802902D8.unk58.x = D_802902D8.unk58.z = 0.0f;
            D_802902D8.unk58.y += (f32)D_8028FBD8.unk22 * 1.2;
            if (D_8028FBD8.unk22 < 3) {
                D_8028FBD8.unk22++;
            }
            func_80178134(0x13, &D_8029F978.unk34, D_8028FBD8.unk22 * 20 + 0x32, D_8028FBD8.unk22 * 10 + 0x64);
        }
        if (D_802902D8.unkD8->unk178[0] != NULL && D_802902D8.unkD8->unk178[0]->unk070 != 0.0f) {
            D_802902D8.unk58.y += (f32)D_8028FBD8.unk24 * 2.0;
            if (D_8028FBD8.unk24 < 4) {
                D_8028FBD8.unk24++;
            }
        }
        break;
    case 3:
        D_801EFCF8 = 1;
        if (D_802902D8.unkD4->unk06 != 0xC && D_802902D8.unkD4->unk06 != 0xF) {
            D_8029F978.unk58 = *(Vec3f *)&D_8029F978.unk64;
            func_801B182C();
            if (D_80290188[18] != 0 && D_8029F468.unk1A >= 0x32) {
                VSCALE(&D_8029F978.unk58, 0.35);
            }
            D_802902D8.unk58 = D_8029F978.unk58;
            if (D_802902D8.unkD4->unk06 != 0x22) {
                func_80133998(&D_802902D8, 0x36, 0, 0, 0.0f);
            }
            D_8028FBD8.unk00 = 4;
            D_8029F978.unk2C = &D_802902D8;
            D_8028FBD8.unk23 = 0;
            D_8029F468.unk16 = 0;
            D_802902D8.unkCC->unk0D = 0;
            D_802902D8.unkCC->unk0E = 0x14;
            D_8028F9C8.unk178 = 1;
            D_8028F9C8.unk174 = 0.0f;
        }
        D_8028FBD8.unk23 = 0;
        D_802902D8.unkD8->unk058[0].unk1C = D_8029F978.unkD8->unk058[0].unk1C + 0.05;
        D_8029F468.unk1A = 0;
        D_8029F978.unk28 |= 1;
        break;
    case 5:
        func_80133998(&D_802902D8, 0x48, 0, 0, 1.0f);
        func_80133998(&D_802902D8, 0x49, 1, 1, 0.0f);
        func_80175388(&D_802902D8.unkD8->unk058[0].unk1C, 8.0f);
        break;
    case 6:
        func_80133998(&D_802902D8, 0x47, 0, 0, 1.0f);
        D_8029F978.unk78 = D_802902D8.unk78;
        D_8028FBD8.unk00 = 3;
        D_8028FBD8.unk02 = 1;
        D_8028FBD8.unk04 = 10;
        func_80175388(&D_802902D8.unkD8->unk058[0].unk1C, 13.0f);
        D_802902D8.unkCC->unk0D = 0xFF;
        D_802902D8.unkCC->unk0E = 0x1E;
        D_8029F978.unkD4->unk0A = 0;
        break;
    case 9:
        D_802902D8.unk70 = 0.8f;
        func_80133998(&D_802902D8, 0x35, 0, 0, 0.6f);
        D_8028FBD8.unk00 = 5;
        D_8028FBD8.unk114.unk34 = D_802902D8.unk34;
        D_8028FBD8.unk114.unk40 = D_802902D8.unk34;
        f = D_8028FBD8.unk114.unkD8->unk058[0].unk18;
        D_8028FBD8.unk114.unk30 = D_8028FBD8.unk114.unkD8->unk058[0].unk1C =
            D_8028FBD8.unk114.unkD8->unk058[0].unk18 = 26.0f;
        func_8015C1D4(&D_8028FBD8.unk114);
        D_8028FBD0 = D_801ED8D4;
        for (i = 0; i < 8; i++) {
            D_80290270[i] = D_801ED68C[i];
            D_80290210[i] = D_801ED6EC[i];
        }
        func_80157708(&D_8028FBD8.unk114);
        D_801ED684 = 0;
        for (i = 0; i < 8; i++) {
            D_801ED68C[i] = D_80290270[i];
            D_801ED6EC[i] = D_80290210[i];
        }
        D_8028FBD8.unk114.unk34 = D_802902D8.unk34;
        D_801ED8D4 = D_8028FBD0;
        D_8028FBD8.unk114.unk30 = D_8028FBD8.unk114.unkD8->unk058[0].unk1C =
            D_8028FBD8.unk114.unkD8->unk058[0].unk18 = f;
        found = 0;
        for (i = 0; i < 4; i++) {
            if (D_8028FBD8.unk114.unkD8->unk000[i] != NULL && D_8028FBD8.unk114.unkD8->unk000[i]->unk00.y < 0.7) {
                v.x = 0.0f;
                v.y = 0.0f;
                v.z = 1.0f;
                func_801490AC(&v, &v, D_802902D8.unk78.y);
                if (VDOT(&v, &D_8028FBD8.unk114.unkD8->unk000[i]->unk00) > 0.2) {
                    found = 1;
                    break;
                }
            }
        }
        if (found) {
            func_80160B6C(&D_802902D8, &D_8029F978, 4.0f, D_8029F978.unkD0->unk08);
        } else {
            func_80160610(&D_802902D8, -10.0f, D_802902D8.unkD0->unk08);
            D_802902D8.unk58.y += 1.0f;
        }
        func_801B13CC();
        D_8028FBD8.unk04 = 10;
        break;
    case 8:
        if (D_802902D8.unkD4->unk06 != 0x15) {
            func_80133998(&D_802902D8, 0x24, 0, 0, 0.0f);
            func_80175388(&D_802902D8.unkD8->unk058[0].unk1C, 4.0f);
            D_802902D8.unkD8->unk058[0].unk18 = D_802902D8.unkD8->unk058[0].unk1C;
            D_8028FBD8.unk00 = 0x40C;
            func_80173CE8(8);
            D_802902D8.unkD0->unk0C = 17.0f;
        } else {
            D_802902D8.unkDC->unk08 = 0;
        }
        break;
    case 21:
        func_80133998(&D_802902D8, 0x23, 1, 0, 0.0f);
        D_802902D8.unkD0->unk18 = D_802902D8.unk70 = D_801EF438;
        break;
    case 10:
        if (!(D_802902D8.unkD4->unk06 == 8 && prev < 4 && D_802902D8.unkDC->unk02 != 0x23)) {
            func_80133998(&D_802902D8, 0x25, 0, 0, 0.0f);
            func_80133998(&D_802902D8, 0x2A, 1, 1, 0.0f);
            D_802902D8.unk58.y += 4.0f;
            D_8028FBD8.unk00 = 6;
            func_80175388(&D_802902D8.unkD8->unk058[0].unk18, 1.0f);
            func_80175388(&D_802902D8.unkD8->unk058[0].unk1C, 13.0f);
        }
        D_802902D8.unkD0->unk0C = 7.0f;
        D_802902D8.unkD0->unk18 = 0.8f;
        D_802902D8.unk70 = D_8028FBCC;
        break;
    case 12:
        D_802902D8.unk78.x = D_802902D8.unk84.x = 0.0f;
        func_80133998(&D_802902D8, 0x4B, 0, 0, 0.0f);
        D_8028FBD8.unk00 = 5;
        D_802902D8.unkD8->unk058[0].unk1C = D_8029F978.unkD8->unk058[0].unk1C + 0.05;
        break;
    case 11:
        if (D_802902D8.unkD4->unk06 == 3) {
            func_80133998(&D_802902D8, 0x44, 0, 0, 0.7f);
        } else {
            func_80133998(&D_802902D8, 0x44, 0, 1, 2.0f);
            D_802902D8.unk58.x *= 0.3;
            D_802902D8.unk58.y = 0.0f;
            D_802902D8.unk58.z *= 0.3;
        }
        if (D_802902D8.unkD8->unk188 == 0) {
            D_802902D8.unk28 &= ~1;
        }
        D_8028FBD8.unk08 = 0;
        D_8028FBD8.unk00 = 4;
        func_80175388(&D_802902D8.unkD8->unk058[0].unk1C, 19.0f);
        break;
    case 4:
        D_8028FBD8.unk00 = 10;
        D_8028FBD8.unk02 = 1;
        D_802902D8.unkCC->unk0D = 0xFF;
        D_802902D8.unkCC->unk0E = 0x1E;
        D_8029F978.unkD4->unk0A = 0;
        break;
    case 13:
        func_80133998(&D_802902D8, 0x2C, 0, 0, 0.0f);
        func_80175388(&D_802902D8.unkD8->unk058[0].unk1C, 13.0f);
        break;
    case 15:
        func_80133998(&D_802902D8, 0x1C, 0, 0, 0.7f);
        D_8028FBD8.unk00 = 0x404;
        D_802902D8.unkD8->unk058[0].unk1C = D_8029F978.unkD8->unk058[0].unk1C + 0.05;
        break;
    case 14:
        D_8029F978.unk2C = &D_802902D8;
        D_8029F468.unk16 = 0;
        D_8028FBD8.unk23 = 0;
        D_802902D8.unkCC->unk0D = 0;
        D_802902D8.unkCC->unk0E = 0x1E;
        func_80133998(&D_802902D8, 0x37, 0, 0, 0.0f);
        D_802902D8.unkD8->unk178[0] = D_802902D8.unkD8->unk178[1] = D_802902D8.unkD8->unk178[2] =
            D_802902D8.unkD8->unk178[3] = NULL;
        D_802902D8.unkD8->unk188 = 0;
        D_802902D8.unkD8->unk000[0] = NULL;
        func_801B33A0(&D_8029F978, &pl, &i);
        if (pl != NULL && pl->unk00.y > 0.1) {
            D_8029F978.unk58.y = D_801EEC40 * 84.0 / 0.05 / MIN(MAX(D_8029F978.unkD0->unk00, 10.0f), 15.0);
        }
        D_8029F978.unkD0->unk0C = func_801B1498();
        func_80175388(&D_802902D8.unkD8->unk058[0].unk1C, 12.0f);
        D_8029F978.unkD4->unk0A = 0;
        break;
    case 16:
        func_80133998(&D_802902D8, 0x47, 0, 0, 1.0f);
        D_8029F978.unk78 = D_802902D8.unk78;
        D_8029F978.unk34 = D_802902D8.unk34;
        D_8028FBD8.unk00 = 9;
        D_8028FBD8.unk02 = 1;
        D_8028FBD8.unk08 = 0;
        D_8028FBD8.unk04 = 10;
        func_80175388(&D_802902D8.unkD8->unk058[0].unk1C, 13.0f);
        D_802902D8.unkCC->unk0D = 0xFF;
        D_802902D8.unkCC->unk0E = 0x1E;
        break;
    case 17:
        if (func_80176C3C() != 0 || (func_80176C3C() != 0 && D_802902D8.unk68 < -12.0)) {
            func_80167604(2);
            break;
        }
        D_8028FBD8.unk24 = 0;
        D_801FAA90[D_80202218].unk0E0[2] = 100;
        if (D_802902D8.unkD4->unk06 == 9) {
            func_80178134(0x9A, &D_802902D8.unk34, 0x5A, 0x80);
        }
        func_80133998(&D_802902D8, 0x2D, 0, 0, 0.8f);
        func_80133998(&D_802902D8, 0x2A, 1, 1, 0.0f);
        if (D_801FAA90[D_80202218].unk01A[0] == 0) {
            if (D_801FAA90[D_80202218].unk004 == 0.0f) {
                D_802902D8.unk58.x *= 0.7;
                D_802902D8.unk58.z *= 0.7;
            }
            D_8028FBD8.unk00 = 3;
        }
        if (D_802902D8.unkD8->unk188 != 0) {
            func_801A87CC(4);
            func_801A87CC(-4);
        }
        break;
    case 18:
        func_80178134(0xA8, &D_802902D8.unk34, 0x64, 0x80);
        func_80133998(&D_802902D8, 0x3E, 0, 0, 2.0f);
        D_8028FBD8.unk00 = 4;
        func_80175388(&D_802902D8.unkD8->unk058[0].unk1C, 16.0f);
        break;
    case 19:
        if (D_802902D8.unkD8->unk188 != 0) {
            func_801A87CC(0);
        }
        v = D_802902D8.unk34;
        v.y -= 10.0f;
        D_8028FBD8.unk00 = 3;
        if (D_8028FBD8.unk55C & 1) {
            D_802902D8.unk58.y = 0.0f;
            break;
        }
        if (D_802902D8.unkD8->unk18A != 0) {
            func_80178134(0xA6, &D_802902D8.unk34, 0x64, 0x80);
            func_801B7344(&v, 8, 4.0f);
            func_80176C70();
            if (func_80176C3C() != 0) {
                func_80167604(2);
            }
        }
        break;
    case 20:
        f = ABS(D_802902D8.unk58.y / 25.0f);
        if (D_8029F978.unkD0->unk30 != 0.0f) {
            func_80178134(0x13, &D_8029F978.unk34,
                          (-D_802902D8.unk68 * 2.0f < 50.0f) ? 100 : -D_802902D8.unk68 * 2.0f + 50.0f, 0x80);
            func_801B10B8(&D_8029F978, (Vec3f *)&D_801ED3E0, f, D_8029F978.unkD0->unk30);
        }
        if (D_802902D8.unkD4->unk06 != 0x13) {
            func_80133998(&D_802902D8, 0x2D, 0, 0, 0.0f);
            func_80133998(&D_802902D8, 0x2A, 1, 1, 0.0f);
        }
        D_8029F978.unk2C = &D_802902D8;
        D_8029F468.unk16 = 0;
        D_8028FBD8.unk23 = 0;
        D_8028FBD8.unk14 = -1;
        if (D_802902D8.unkD4->unk06 != 2) {
            D_8028FBD8.unk00 = 0xF;
        }
        D_802902D8.unkCC->unk0D = 0;
        D_802902D8.unkCC->unk0E = 0x1E;
        func_80148D80(&D_8029F978.unk58, &D_8029F978.unk58, &D_802902D8.unk58,
                      D_802902D8.unkD0->unk00 / (MAX(10.0f, D_8029F978.unkD0->unk00) * 1.5));
        func_80175388(&D_802902D8.unkD8->unk058[0].unk1C, 13.0f);
        D_802902D8.unkD8->unk058[0].unk18 = D_802902D8.unkD8->unk058[0].unk1C;
        break;
    case 22:
        func_80133998(&D_802902D8, 0x1D, 0, 0, 0.8f);
        D_8028FBD8.unk00 = 0x405;
        func_80175388(&D_802902D8.unkD8->unk058[0].unk1C, 17.0f);
        D_802902D8.unk58.x = D_802902D8.unk58.y = D_802902D8.unk58.z = 0.0f;
        break;
    case 24:
        func_80175388(&D_802902D8.unkD8->unk058[0].unk1C, 2.0f);
        D_802902D8.unkD8->unk058[0].unk18 = D_802902D8.unkD8->unk058[0].unk1C;
        D_802902D8.unk58 = D_801ED3C4;
        D_8028FBD8.unk00 = 0x14;
        func_80133998(&D_802902D8, 0x3C, 0, 0, 0.0f);
        func_80133998(&D_802902D8, 0x12, 0, 1, 0.0f);
        D_802902D8.unkCC->unk0D = 0;
        D_802902D8.unkCC->unk0E = 0x1E;
        break;
    case 25:
        func_80178134(func_80147000(4) + 0x101, &D_802902D8.unk34, 0x64, 0x80);
        func_80175388(&D_802902D8.unkD8->unk058[0].unk1C, 2.0f);
        D_802902D8.unkD8->unk058[0].unk18 = D_802902D8.unkD8->unk058[0].unk1C;
        D_8028FBD8.unk114.unk28 |= 0x10;
        func_80133998(&D_802902D8, 0x1F, 0, 0, 0.0f);
        func_80133998(&D_802902D8, 0x21, 1, 1, 0.0f);
        D_8028FBD8.unk114.unk78.y = D_802902D8.unk84.y;
        D_802902D8.unk58 = D_801ED3C4;
        D_8028FBD8.unk00 = 0x14;
        func_801493EC(&D_80290200, &D_80290200, 0.8f, &D_802902D8.unk34, 0.2f);
        break;
    case 26:
        func_80178134(func_80147000(4) + 0x101, &D_802902D8.unk34, 0x64, 0x80);
        func_80133998(&D_802902D8, 0x22, 0, 0, 0.0f);
        func_80133998(&D_802902D8, 0x2A, 1, 1, 0.0f);
        func_80175388(&D_802902D8.unkD8->unk058[0].unk1C, 13.0f);
        D_80290200 = D_8028FBD8.unk114.unk34;
        D_80290200.y += 16.0f;
        D_8028FBD8.unk00 = 10;
        break;
    case 23:
        func_80178134(0x98, &D_802902D8.unk34, 0x78, 0x80);
        func_80133998(&D_802902D8, 0x13, 0, 0, 0.0f);
        D_802902D8.unkCC->unk0D = 0xFF;
        D_802902D8.unkCC->unk0E = 0x1E;
        func_80175388(&D_802902D8.unkD8->unk058[0].unk1C, 13.0f);
        D_802902D8.unkD8->unk058[0].unk18 = D_802902D8.unkD8->unk058[0].unk1C;
        D_8028FBD8.unk00 = 0x14;
        D_802902D8.unk28 |= 1;
        func_80173CE8(0x14);
        break;
    case 27:
        D_802902D8.unkCC->unk0D = 0xFF;
        D_802902D8.unkCC->unk0E = 0x1E;
        D_8028FBD8.unk4D0 = NULL;
        D_8028FBD8.unk4BC = NULL;
        if (D_802902D8.unkD4->unk06 == 0x18) {
            func_8016049C(&D_802902D8, 4.0f, D_802902D8.unkD0->unk08);
            func_80133998(&D_802902D8, 0x11, 0, 0, 0.0f);
        } else {
            func_8016049C(&D_802902D8, -4.0f, D_802902D8.unkD0->unk08);
            func_80133998(&D_802902D8, 0x20, 0, 0, 0.0f);
        }
        break;
    case 28:
        if (D_8029F978.unk2C == &D_802902D8) {
            func_801B13CC();
        }
        D_8028FBD8.unk00 = 0x7D3;
        func_80133998(&D_802902D8, 0x29, 0, 0, 0.5f);
        D_802902D8.unkCC->unk0D = 0xFF;
        D_802902D8.unkCC->unk0E = 0x1E;
        break;
    case 29:
        func_80178134(func_80147000(4) + 0x101, &D_802902D8.unk34, 0x64, 0x80);
        func_80133998(&D_802902D8, 0x2B, 0, 0, 0.0f);
        func_80133998(&D_802902D8, 0x33, 1, 1, 0.0f);
        D_8028FBD8.unk00 = 0x40C;
        break;
    case 30:
        D_8028F9C8.unk100 = &D_802902D8.unk34;
        D_8029F978.unk58 = D_802902D8.unk58;
        D_8028FBD8.unk00 = 0x416;
        D_8028F9C8.unk108 = &D_802902D8.unk58;
        D_8029F978.unkD4->unk0A = 0;
        func_80133998(&D_802902D8, 0x2E, 0, 0, 0.8f);
        break;
    case 31:
        func_80133998(&D_802902D8, 0x44, 0, 0, 2.0f);
        D_802902D8.unk78.x = D_802902D8.unk84.x = 0.5f;
        func_80175388(&D_802902D8.unkD8->unk058[0].unk1C, 19.0f);
        D_802902D8.unkD8->unk058[0].unk18 = D_802902D8.unk30;
        D_8029F978.unk2C = &D_802902D8;
        D_8029F468.unk16 = 0;
        D_8028FBD8.unk23 = 0;
        break;
    case 32:
        switch (D_80290188[23]) {
        case -1:
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
        case 14:
            func_80177910();
            func_80133998(&D_802902D8, 0x19, 0, 0, 1.0f);
            n = 1;
            f = 8.0f;
            break;
        case 0:
        case 1:
        case 2:
            func_80177910();
            func_80133998(&D_802902D8, 0x2F, 0, 0, 0.0f);
            n = 10;
            f = 8.0f;
            break;
        case 15:
            if (!(D_80297BEC & 1) && D_801E7464 == 0) {
                return;
            }
            if (D_80299398 > D_80290188[1]) {
                D_8028FBD8.unk564 = 1;
                func_80167604(0x2A);
                return;
            }
            func_80133998(&D_802902D8, 0xD, 0, 0, 0.0f);
            D_802902D8.unk84.y = D_8028F8E0.unk78.y;
            D_802902D8.unkD4->unk04 = 0x29;
            D_8028FBD8.unk00 = 0x3F5;
            func_80173CE8(0x14);
            VSCALE(&D_802902D8.unk58, 0.5);
            return;
        default:
            func_80177910();
            func_80133998(&D_802902D8, 0x3B, 0, 0, 0.6f);
            n = 0xF;
            f = 4.0f;
            break;
        }
        D_8028FBD8.unk00 = D_802902D8.unkDC->unk02 + 1000;
        l = func_8013FCDC(0x58, 1, "Light");
        func_801890EC(l, 0xFF, 0x32, 0x32, 0xFF, 0x50, 0x50, 0.0f, 0.0f, f);
        l->unk0A = n;
        l->unk09 = 2;
        l->unk18 = 0.7f;
        func_80188FD8(l);
        l = func_8013FCDC(0x58, 1, "Light");
        func_801890EC(l, 0x32, 0xFF, 0x32, 0x50, 0xFF, 0x50, 0.0f, 0.0f, f);
        l->unk0A = n;
        l->unk09 = 2;
        l->unk1C = 1.0f;
        func_80188FD8(l);
        break;
    case 33:
        func_80133998(&D_802902D8, 0x44, 0, 0, 2.0f);
        D_802902D8.unkD8->unk058[0].unk22 &= ~0x20;
        D_802902D8.unkD8->unk058[0].unk00.y = -9.0f;
        D_802902D8.unk78.x = D_802902D8.unk84.x = 3.141592654f;
        D_802902D8.unk34.y -= 9.0f;
        func_8015C350(&D_802902D8.unk9C, &D_802902D8.unk78.x);
        func_801785E0(&D_8028FBD8.unk574[1], 0x138, 0x28, &D_802902D8.unk34, 0x14);
        break;
    case 34:
        func_80133998(&D_802902D8, 8, 0, 0, 2.0f);
        func_80178134(0xA7, &D_802902D8.unk34, 0x64, 0xA0);
        D_8028FBC0 = D_802902D8.unk34;
        D_80290200 = D_802902D8.unk34;
        D_8029F978.unk2C = &D_802902D8;
        D_802901F0 = D_8029F978.unk34;
        D_8028F9C8.unk100 = &D_8028FBC0;
        D_8029F468.unk16 = 0;
        D_8028FBD8.unk23 = 0;
        D_8028F9C8.unk108 = &D_801ED3C4;
        if (D_8029F978.unk30 > 9.0) {
            D_802901F0.y += (D_8029F978.unk30 - 9.0) * 2.0;
        }
        VSUB(&v, &D_8029F978.unk34, &D_802902D8.unk34);
        D_802902D8.unk84.y = func_801496C8(func_80147460(v.x, v.z));
        D_801FAA90[D_80202218].unk060[1] = 1;
        D_8028FBD8.unk4BC = D_802902D8.unkD8->unk178[0];
        break;
    case 35:
        if (D_8028FBD8.unk1E == 0 && !(D_802902D8.unk28 & 0x2000) && D_8028FBD8.unk530 == 0) {
            func_80133998(&D_802902D8, 0x3D, 0, 0, 0.0f);
        }
        D_8028FBD8.unk00 = 10;
        break;
    case 36:
        func_80133998(&D_802902D8, 0xF, 1, 0, 0.7719f);
        D_8028FBD8.unk4F0 = D_802902D8.unk2C;
        D_802902D8.unk84.y = D_802902D8.unk2C->unk84.y;
        D_8028F9C8.unk100 = &D_802902D8.unk2C->unk34;
        D_802902D8.unk28 &= ~0x100;
        break;
    case 37:
        if (D_8029F978.unk2C == &D_802902D8) {
            func_801B13CC();
            func_80160610(&D_802902D8, -10.0f, D_802902D8.unkD0->unk08);
            D_8028FBD8.unk23 = 0;
            D_8029F978.unk2C = NULL;
            D_802902D8.unkD8->unk058[0].unk18 = D_802902D8.unkD8->unk058[0].unk1C = D_802902D8.unkD0->unk48;
        }
        D_802902D8.unk70 = 0.9f;
        func_80133998(&D_802902D8, 5, 1, 1, 0.0f);
        break;
    case 39:
        D_802902D8.unk70 = 0.9f;
        func_80133998(&D_802902D8, 0xF, 0, 0, 0.9f);
        D_8028FBD8.unk22 = 0;
        break;
    case 38:
        D_802902D8.unk70 = 0.9f;
        D_802902D8.unkDC->unk02 = 0;
        func_80133998(&D_802902D8, 7, 0, 0, 0.0f);
        D_802902D8.unk58.y = D_801EEBFC;
        func_80178134(0x68, &D_802902D8.unk34, 0x64, 0x76);
        func_8016049C(&D_802902D8, D_801EEBF8, D_802902D8.unkD0->unk0C);
        D_8028FBD8.unk00 = 5;
        if (D_802902D8.unkD8->unk178[0] != NULL) {
            func_8014932C(&D_802902D8.unk58, &D_802902D8.unkD8->unk178[0]->unk080.unk58);
        }
        break;
    case 40:
        func_80133998(&D_802902D8, 9, 0, 0, 0.0f);
        break;
    case 42:
        if (D_8028FBD8.unk4F0 != NULL) {
            func_801964B0();
        }
        func_80133998(&D_802902D8, 0x30, 0, 0, 0.0f);
        func_80133998(&D_802902D8, 0x31, 1, 1, 0.0f);
        D_8028FBA0 = D_802902D8.unk9C;
        if (D_8028FBD8.unk564 == 0) {
            if (D_8029F468.unk00 != 0) {
                func_80177390(&D_801EFD64[1]);
            } else {
                func_80177390(&D_801EFD64[2]);
            }
        } else {
            if (D_80297BEC & 0x2000) {
                func_80177390(&D_801EFD64[3]);
            } else {
                func_80177390(&D_801EFD64[0]);
            }
        }
        break;
    case 43:
        if (D_801E7460 != 0 || func_80147000(0x32) < 0x14 || D_8029F468.unk160 != 0) {
            func_80175388(&D_802902D8.unkD8->unk058[0].unk1C, 19.0f);
            if (D_8029F468.unk160 != 0) {
                func_80133998(&D_802902D8, 0x38, 0, 0, 2.5f);
                func_80133998(&D_802902D8, 0x40, 1, 1, 2.5f);
            } else {
                func_80133998(&D_802902D8, 0x38, 0, 0, 0.0f);
                func_80133998(&D_802902D8, 0x40, 1, 1, 0.0f);
            }
        } else {
            func_80175388(&D_802902D8.unkD8->unk058[0].unk1C, 10.0f);
            func_80133998(&D_802902D8, 0x10, 0, 0, 0.0f);
            func_80133998(&D_802902D8, 0xE, 1, 1, 0.0f);
        }
        D_8028FBD8.unk20 = 0;
        break;
    case 44:
        func_80178134(8, &D_802902D8.unk34, 0x64, 0x3C);
        D_8029020C = func_801A9054(&D_802902D8, 0x1D, 0);
        if (D_8029020C->unk164 != 0) {
            D_801EEC04 = D_801F19B0;
        } else {
            D_801EEC04 = D_801F19B2;
        }
        D_802901FC = 0;
        D_802902D8.unk84.y = D_802902D8.unk78.y;
        if (D_8029020C != NULL) {
            D_8029020C->unk0EC.unk21 = 0;
            D_8029020C->unk0EC.unk18 = D_801EEC12;
            D_8029020C->unk0EC.unk1A = D_801EEC12;
            D_8029020C->unk0EC.unk2C = D_801EEC12;
            D_8029020C->unk0EC.unk2E = D_801EEC12;
            func_8014ACB4(&D_8029020C->unk0EC);
            func_8014AC1C(&D_8029020C->unk0EC, NULL);
            VSUB(&D_8029F398[0], &D_8029020C->unk03C, &D_802902D8.unk34);
        }
        break;
    }
}
