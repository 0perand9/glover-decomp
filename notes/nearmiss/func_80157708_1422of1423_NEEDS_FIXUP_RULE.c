/* NEEDS A FIXUP_ASM RULE: func_80157708 (src/code_80155B90.c) -- 1422/1423.
 *
 * Every instruction cc1 emits for this body is the ROM's (try_match, whole
 * file compiled around it: built 1422, target 1423, the only difference one
 * missing word; linked, the image is one word short from 0x80157CFC on).
 * The missing word is a nop the period ASSEMBLER put between two FP
 * multiplies that cc1 had each put in the delay slot of a `j`:
 *
 *     80157CF0  mul.s  $f20,$f0,$f8
 *     80157CF4  j      0x80157D14
 *     80157CF8   nop
 *     80157CFC  nop                    <- not emitted by tools/fixup_asm.py
 *     80157D00  mul.s  $f20,$f0,$f8
 *     80157D04  j      0x80157D14
 *
 * That is tools/MATCHING_GUIDE.md's "mul / j / nop / nop / mul, 10 sites,
 * unexamined".  The rule, its ROM-wide count (10 of 10 behind a `j`, none
 * unpadded) and the patch are in notes/fixup_asm-mul-behind-hoisted-j.patch.
 * WITH THE PATCH this body links byte-for-byte (`make verify` OK, 65.41%),
 * and the patch changes none of the 168 objects built today.  Without it the
 * function stays a pragma: nothing in the C can produce a nop at a label.
 *
 * To land: apply the patch to tools/fixup_asm.py, replace the pragma in
 * src/code_80155B90.c with everything below the dashed line, verify.  The
 * struct ActCol members it reads (unk000, unk040, unk044) are already in the
 * file.  The extern block and the func_80158F84 prototype below repeat
 * declarations func_80158F84's own block now makes further down the file;
 * when this lands, move that block up here and drop these.  Re-scored after
 * func_80158F84 landed: still 1422 instructions for 1423, the nop the only
 * difference.
 *
 * What the ROM decided (all measured):
 *  - the seven globals cleared at the top are one chain for the three
 *    counters and one for the seven floats, in the ROM's store order.
 *  - `r` is the sum, then its square, in two statements: add.s into $f20,
 *    mul.s $f20,$f20,$f20.
 *  - the loudness is `if (vol < MIN(IMPACT, 100.0f)) vol = MIN(IMPACT,
 *    100.0f)`: the ROM evaluates the clamped product twice (0x80157B58 and
 *    0x80157BBC), with the comparison `vol < x`.  MAX(MIN(), vol) compares
 *    the other way round and keeps one more value live (1241 of 1423, LCS,
 *    in the first draft).
 *  - inside `if (a == &D_8029F978)` the ball is `a`: a->unk58.y and
 *    VSUB(&c, &c, &a->unk34).  cse knows a's value there and folds the three
 *    addresses to constants, which is the ROM's three absolute loads.
 *    Spelled D_8029F978.unk34 the x load becomes 0x34($s3) -- cse relates the
 *    constant to the register that already holds a + 0x34 for the struct
 *    copy just above -- and the block is scheduled differently (1367 of
 *    1423, LCS).
 *  - `hit = a->unk34;` in the last block is a store nothing reads; the ROM
 *    has it (0x80158548).
 *  - the vector statements are the VADD/VSUB/VSCALE/VDOT macros of
 *    include/structs.h where the ROM has their code (x through a register,
 *    y and z folded).
 *  - D_801ED6EC[...] in the last loop is reached through its address,
 *    `(&D_801ED6EC[n])->x`: the ROM forms the table's address once
 *    (0x80158B88) and indexes it; plain element access folds the symbol
 *    into each load.
 *  - `goto done` twice: a result with bit 2 set leaves BOTH list walks, from
 *    inside their inner loops, to the code behind the D_801ED684 test.  The
 *    ROM branches there directly (0x80157928, 0x80157A78 to 0x80157ACC).
 *    Measured without it -- a flag set with `break`, tested behind each
 *    inner loop, in the second walk's condition and in the D_801ED684 test:
 *    1433 instructions for 1423 and a register for the flag.  It is the one
 *    construct here that needs the owner's eye: the goto is what the control
 *    flow is (C has no two-level break) and not a codegen device, but the
 *    contract names gotos.
 *
 * ---------------------------------------------------------------------- */
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define IMPACT(a, n) \
    (ABS((a)->unk58.x * (a)->unkD8->unk000[n]->unk00 + (a)->unk58.y * (a)->unkD8->unk000[n]->unk04 + \
         (a)->unk58.z * (a)->unkD8->unk000[n]->unk08) * 15.0f)

extern u32 D_801ED8D4;
extern u32 D_801ED8D8;
extern u32 D_801ED8DC;
extern s32 D_801ED8E0;
extern u8 D_801ED684;
extern f32 D_801ED688;
extern Poly *D_8028F880[4];
extern Vec3f D_8028F890;
extern Poly *D_8028F89C;
extern Vec3f D_8028F8A0;
extern Vec3f D_8028F8B0;
extern Poly *D_8028F8BC;
extern f32 D_8028F8C0;
extern f32 D_8028F8C4;
extern Vec3f D_8028F8C8;
s32 func_80158F84(Actor *a, Poly *p, Plat *plat);

void func_80157708(Actor *a) {
    Vec3f hit;
    Vec3f mv;
    Vec3f mv2;
    Vec3f tmp;
    Vec3f c;
    Actor *o;
    Plat *p;
    u32 i;
    u32 j;
    s32 res;
    s32 skip;
    f32 vy;
    f32 r;
    f32 vol;
    f32 len;

    vy = a->unk58.y;
    D_801ED8D4 = D_801ED8D8 = D_801ED8E0 = 0;
    D_8028F89C = NULL;
    D_8028F8B0.x = D_8028F8B0.y = D_8028F8B0.z = D_8028F8C8.x = D_8028F8C8.y = D_8028F8C8.z = D_8028F8C0 = 0.0f;
    D_8028F8A0 = a->unk34;
    D_8028F8C4 = sqrtf(a->unk58.x * a->unk58.x + a->unk58.z * a->unk58.z);
    for (j = 0; j < 4; j++) {
        D_8028F880[j] = a->unkD8->unk000[j];
        a->unkD8->unk000[j] = NULL;
    }
    if (a == &D_8028F8E0 || a == &D_8028FBD8.unk114) {
        D_801ED684 = 1;
    } else {
        D_801ED684 = 0;
    }
    for (o = D_8026A058.sentinel.unk08; o != &D_8026A058.sentinel; o = o->unk08) {
        if (o == a) {
            continue;
        }
        r = a->unk30 + o->unk30;
        r = r * r;
        if (a == &D_8028F8E0 && (o->unk28 & 0x20000000)) {
            continue;
        }
        if (func_80148EBC(&a->unk34, &o->unk34) > r) {
            continue;
        }
        for (i = 0; i < o->unkC8->unk0C->unk14->unk00; i++) {
            res = func_80158F84(a, &o->unkE0[i], NULL);
            if (res & 1) {
                return;
            }
            if (res & 2) {
                goto done;
            }
            if (res & 4) {
                o->unk26 = 0xD2;
            }
        }
    }
    for (p = D_802904D0.sentinel.unk00; p != &D_802904D0.sentinel; p = p->unk00) {
        if (p->unk14 & 0x84) {
            continue;
        }
        if (a == &D_8028F8E0 && (p->act.unk28 & 0x20000000)) {
            continue;
        }
        tmp.x = a->unk34.x - p->act.unk34.x;
        tmp.y = a->unk34.y - p->act.unk34.y;
        tmp.z = a->unk34.z - p->act.unk34.z;
        if (tmp.x * tmp.x + tmp.y * tmp.y + tmp.z * tmp.z >
            (a->unk30 + p->act.unk30) * (a->unk30 + p->act.unk30)) {
            continue;
        }
        if (p->unk6E < D_802004E0) {
            func_8017D7B8(p);
        }
        for (i = 0; i < p->act.unkC8->unk0C->unk14->unk00; i++) {
            res = func_80158F84(a, &p->act.unkE0[i], p);
            if (res & 1) {
                return;
            }
            if (res & 2) {
                goto done;
            }
            if (res & 4) {
                p->act.unk26 = 0xD2;
            }
        }
    }
    if (D_801ED684 != 0) {
        return;
    }
done:
    if (a->unk20 == 2 || D_801E7530[0].unk01 == 0x13) {
        if (D_801ED8E0 != 0 || (a->unkD8->unk000[0] != NULL && D_8028F880[0] == NULL)) {
            vol = 0.0f;
            for (j = 0; j < D_801ED8D4; j++) {
                if (vol < MIN(IMPACT(a, j), 100.0f)) {
                    vol = MIN(IMPACT(a, j), 100.0f);
                }
            }
            if (a == &D_8029F978) {
                if (D_8029F468.unk15C != 0.0f) {
                    func_80178134(0x88, &a->unk34, vol, func_80147000(0x38) + 100);
                } else {
                    switch (D_8029F468.unk1F) {
                    case 0:
                        func_80178134(0x83, &D_8029F978.unk34, vol, func_80147000(0x38) + 100);
                        break;
                    case 1:
                        func_80178134(0x84, &D_8029F978.unk34, vol, func_80147000(0x28) + 20);
                        break;
                    case 2:
                        func_80178134(0x85, &D_8029F978.unk34, vol, func_80147000(0x38) + 100);
                        break;
                    case 3:
                        func_80178134(0x86, &D_8029F978.unk34, vol, func_80147000(0x24) + 110);
                        break;
                    case 4:
                        func_80178134(0x87, &D_8029F978.unk34, vol, func_80147000(0x38) + 100);
                        break;
                    case 6:
                        func_80178134(0x89, &D_8029F978.unk34, vol, func_80147000(0x24) + 110);
                        break;
                    }
                }
            } else {
                func_80178134(0x83, &a->unk34, vol, 0x80);
            }
        }
    }
    if (D_801ED8D8 != 0) {
        if (a->unk58.y < -3.0) {
            a->unk70 = a->unkD0->unk18;
        }
        D_8028F8B0.x *= a->unk74 * a->unkD0->unk20 / D_801ED8D8;
        D_8028F8B0.y *= a->unk74 * a->unkD0->unk20 / D_801ED8D8;
        D_8028F8B0.z *= a->unk74 * a->unkD0->unk20 / D_801ED8D8;
        a->unk58 = D_8028F8B0;
    } else {
        if (a->unk28 & 1) {
            VSUB(&a->unk58, &a->unk34, &a->unk40);
        } else {
            func_80149428(&a->unk58, &a->unk34, &a->unk40);
        }
        if (D_801EEB60 != 0 && (a->unk28 & 1) && ABS(a->unk58.y) < 0.1) {
            a->unk58.y = a->unk58.y - D_801ED680 / 7.0f;
        }
        len = sqrtf(a->unk58.x * a->unk58.x + a->unk58.z * a->unk58.z);
        if (len != 0.0f && D_8028F8C4 < len) {
            a->unk58.x *= D_8028F8C4 / len;
            a->unk58.z *= D_8028F8C4 / len;
        }
        if (a->unkD4 != NULL && a->unkD4->unk08 != 0) {
            func_80149568(&a->unk58);
            a->unk58.x *= a->unk74;
            a->unk58.y *= a->unk74;
            a->unk58.z *= a->unk74;
        }
    }
    mv.x = a->unk34.x - a->unk40.x;
    mv.y = a->unk34.y - a->unk40.y;
    mv.z = a->unk34.z - a->unk40.z;
    if (sqrtf(mv.x * mv.x + mv.z * mv.z) < a->unkD0->unk10) {
        a->unk58.x = a->unk58.z = 0.0f;
    }
    func_8015CC70(&a->unk58.x, &D_8028F8C8.x);
    if (D_8028F8C0 != 0.0f) {
        skip = 0;
        if (D_8028F89C != NULL) {
            skip = 1;
            if ((D_801ED8D4 == 0 || a->unkD8->unk188 == 0) && a->unk58.y < -3.75 &&
                (D_801ED8D4 == 0 || (D_801ED8D4 == 1 && a->unkD8->unk000[0] == D_8028F89C))) {
                for (i = 0; i <= D_801ED688; i++) {
                    func_80149398(&tmp, &a->unk34, i / D_801ED688, &a->unk40, 1.0 - i / D_801ED688);
                    VADD(&tmp, &tmp, &D_801ED68C[D_801ED8DC]);
                    if (func_80158DC4(&tmp, D_8028F89C, a->unkD8->unk058[D_801ED8DC].unk18, &hit) != 0.0f) {
                        skip = 0;
                        D_8028F890 = hit;
                        a->unk34 = tmp;
                        break;
                    }
                }
            }
        }
        for (j = 0; j < 4; j++) {
            if (a->unkD8->unk000[j] != NULL && D_8028F8BC != a->unkD8->unk000[j]) {
                if (D_8028F8BC->unk00 * a->unkD8->unk000[j]->unk00 + D_8028F8BC->unk04 * a->unkD8->unk000[j]->unk04 +
                    D_8028F8BC->unk08 * a->unkD8->unk000[j]->unk08 > 0.95) {
                    if (ABS(D_8028F8BC->unk0C - a->unkD8->unk000[j]->unk0C) <= 0.5) {
                        skip = 1;
                    }
                }
            }
        }
        if (!skip) {
            hit = a->unk34;
            mv2.x = a->unk34.x - D_8028F890.x;
            mv2.y = a->unk34.y - D_8028F890.y;
            mv2.z = a->unk34.z - D_8028F890.z;
            if (a == &D_8029F978) {
                if (D_801ED8D4 == 0 && mv2.y < 0.0f && a->unk58.y < 0.0f) {
                    c = *(Vec3f *)&D_8028F8BC->unk10[0];
                    VADD(&c, &c, (Vec3f *)&D_8028F8BC->unk10[3]);
                    VADD(&c, &c, (Vec3f *)&D_8028F8BC->unk10[6]);
                    VSCALE(&c, 1.0 / 3.0);
                    VSUB(&c, &c, &a->unk34);
                    if (VDOT(&mv2, &c) > 0.0f && VDOT(&a->unk58, &c) > 0.0f) {
                        func_80139D70(sprintf(D_8025D578, "COLLISION PROB FOUND!!!!!!!!!!!!!!!!!!!!\n"));
                        func_801492D4(&mv2);
                    }
                }
            }
            if ((D_801ED8D4 == 0 || a->unkD8->unk188 == 0) && a->unk58.y < -3.75) {
                a->unk40 = a->unk34;
            }
            VADD(&mv2, &mv2, &D_801ED68C[D_801ED8DC]);
            func_80149568(&mv2);
            func_80148CC8(&a->unk34, &D_8028F890, &mv2, a->unkD8->unk058[D_801ED8DC].unk18);
            VSUB(&a->unk34, &a->unk34, &D_801ED68C[D_801ED8DC]);
            if (D_8028F89C != NULL) {
                a->unk58.x = tmp.x - D_8028F890.x;
                a->unk58.y = tmp.y - D_8028F890.y;
                a->unk58.z = tmp.z - D_8028F890.z;
                func_80149568(&a->unk58);
                a->unk58.x *= a->unk74 * a->unkD0->unk20;
                a->unk58.y *= a->unk74 * a->unkD0->unk20;
                a->unk58.z *= a->unk74 * a->unkD0->unk20;
            } else {
                VSUB(&a->unk58, &a->unk34, &a->unk40);
                if ((D_801ED8D4 == 0 || a->unkD8->unk188 == 0) && vy < -3.75) {
                    func_80149568(&a->unk58);
                    a->unk58.x *= a->unk74 * a->unkD0->unk20;
                    a->unk58.y *= a->unk74 * a->unkD0->unk20;
                    a->unk58.z *= a->unk74 * a->unkD0->unk20;
                }
                len = sqrtf(a->unk58.x * a->unk58.x + a->unk58.z * a->unk58.z);
                if (len != 0.0f && D_8028F8C4 < len) {
                    a->unk58.x *= D_8028F8C4 / len;
                    a->unk58.z *= D_8028F8C4 / len;
                }
            }
        }
    }
    if (D_801ED8D4 == 0) {
        if (D_8028F880[0] != NULL) {
            a->unkD8->unk044[0] = 0;
        } else {
            a->unkD8->unk044[0]++;
        }
    }
    for (i = 0; i < D_801ED8D4; i++) {
        for (j = 0; j < 4; j++) {
            if (a->unkD8->unk000[i] == D_8028F880[j] && a->unkD8->unk000[i] != NULL) {
                a->unkD8->unk044[i]++;
                break;
            }
        }
        if (j == 4) {
            a->unkD8->unk044[i] = 0;
        }
    }
    if (D_801ED8D4 < 2) {
        return;
    }
    skip = 1;
    for (i = 0; i < D_801ED8D4; i++) {
        len = (&D_801ED6EC[a->unkD8->unk040[i]])->x * a->unkD8->unk000[i]->unk00 +
              (&D_801ED6EC[a->unkD8->unk040[i]])->y * a->unkD8->unk000[i]->unk04 +
              (&D_801ED6EC[a->unkD8->unk040[i]])->z * a->unkD8->unk000[i]->unk08 + a->unkD8->unk000[i]->unk0C;
        if (len < a->unkD8->unk058[a->unkD8->unk040[i]].unk18 - 0.1) {
            len = a->unkD8->unk058[a->unkD8->unk040[i]].unk18 - len - 0.1 + 1.0;
            skip = 0;
            break;
        }
    }
    if (skip) {
        return;
    }
    tmp.x = tmp.y = tmp.z = 0.0f;
    for (i = 0; i < D_801ED8D4; i++) {
        tmp.x += a->unkD8->unk000[i]->unk00;
        tmp.y += a->unkD8->unk000[i]->unk04;
        tmp.z += a->unkD8->unk000[i]->unk08;
    }
    func_80149568(&tmp);
    func_80148D0C(&a->unk34, &tmp, len);
    func_80148D0C(&a->unk58, &tmp, len / 2.5);
}
