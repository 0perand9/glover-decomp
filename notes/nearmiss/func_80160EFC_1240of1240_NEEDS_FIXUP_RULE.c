/* NEEDS A FIXUP_ASM RULE: func_80160EFC (src/code_8015C350.c) -- 1238/1240
 * without the rule, 1240/1240 with it.
 *
 * Every instruction cc1 emits for this body is the ROM's (whole file compiled
 * around it and compared at the function's address: built 1238, target 1240,
 * a longest-common-subsequence of 1238).  The two missing words are nops the
 * period ASSEMBLER put at a label, in front of an FP multiply that follows a
 * multiply hoisted out of a `j`'s delay slot.  Both are in the ball's drag,
 * one per axis of VEC_SCALE_XZ(&D_8029F978.unk58, MIN(1.6 - d, 0.9)):
 *
 *     80161B08  mul.d  $f6,$f0,$f2        80161B60  mul.d  $f0,$f0,$f2
 *     80161B0C  j      0x80161B1C         80161B64  j      0x80161B74
 *     80161B10   nop                      80161B68   nop
 *     80161B14  nop      <- missing       80161B6C  nop      <- missing
 *     80161B18  mul.d  $f6,$f0,$f8        80161B70  mul.d  $f0,$f0,$f4
 *
 * These are two of the ten `mul / j / nop / nop / mul` sites of
 * notes/fixup_asm-mul-behind-hoisted-j.patch (integration worktree; the
 * patch names both addresses).  Nothing in the C can put a nop at a label.
 *
 * MEASURED (2026-12-07, feat/allc-mid, tools/fixup_asm.py patched with that
 * file for the measurement and restored with `git checkout` afterwards):
 *   - unpatched tool, this body in place: 1238 instructions for 1240; the
 *     other 35 functions of the object unchanged.
 *   - patched tool, this body in place: every function of the object equal
 *     to the ROM (0 differing words), under `-O2 -G0` and under `-O3 -G0`
 *     with the eight `__inline` keywords deleted; `make verify` (incremental,
 *     all C rebuilt because include/structs.h changed): OK byte-for-byte,
 *     matching C coverage 65.55%.
 *
 * TO LAND: apply the rule to tools/fixup_asm.py, replace the pragma in
 * src/code_8015C350.c with everything below the dashed line, change the
 * header comment's "35 of its 36" / "Still assembly", verify.  Everything
 * else the body needs is already in the tree and byte-neutral: the members
 * Camera.unk0E8 / unk180 and Unk5AC.unk4D4[4] (include/structs.h), this
 * file's `typedef struct ObjPlane { ... } Floor`, VCOPY, and the externs for
 * D_801EEB68, func_801B10B8, func_801B182C, func_801B1E70 and func_801B2AF0.
 *
 * What was tried on the way, with the residue each left (all scored the same
 * way; LCS out of 1240).  The first pass had all of these at once and scored
 * 1132:
 *   - plain struct assignment from `...unk58[i].unk00`: the base comes first
 *     in the addu; VCOPY of the element's address puts the index first.
 *   - `|= 1; &= ~0x18` adjacent: one store, the ROM has two.
 *   - `sp10.y = D_801EEB68; sp10.z = 18.0f;`: the ROM loads and stores them
 *     in the other order.
 *   - the x/z scales written as members: x is reloaded for the scale; the
 *     ROM keeps the x it read for the dot product and holds its address.
 *   - one scratch float for everything: it is $f6 throughout; the ROM has
 *     $f6 for the stacking height and the camera's angle, $f4 for the rest.
 *   - `d = ABS(VDOT(...)) / D_8029F978.unk74` in one statement: fold
 *     distributes the divide over the ?: (two div.s).  `d = VDOT(...);
 *     d = ABS(d); d /= unk74`: the ?: goes through $f0 (mov.s / neg.s
 *     $f0,$f4), 1234.  ABS of the dot product itself, then `d /=`: exact.
 *   - MIN(step, half) for the camera's two height steps: step is evaluated
 *     first and the compare's operands are the other way round; the ROM
 *     divides unk174 by 2.0f first, so they are written `half > step ? step
 *     : half`.
 *   - `if (unk0EC < y)` for the second height step: unk0EC's address is
 *     formed and y's derived from it (addiu -0xB0); the ROM forms y's.
 * ------------------------------------------------------------------------ */

/* Once a frame, after the actors have moved: Glover's two feelers, the
 * states in which Glover and the ball are tied to each other or to what holds
 * them, the ball's drag on a floor, and the camera's target, height and
 * sideways lead.
 *
 *  - two scratch floats: `f` ($f6: the stacking height, then the camera's
 *    angle off the back) and `d` ($f4: everything else).  The ball's drag
 *    takes ABS() of the dot product itself, so the ?: writes `d` in place
 *    (neg.s $f4,$f4); through a variable it goes by way of $f0.
 *  - `|= 1`, the VSUB, `&= ~0x18` in that order: flow drops the first of two
 *    stores to one address unless a load stands between them, and the ROM
 *    has both.
 *  - VCOPY of `&...unk58[i].unk00`, and VEC_SCALE_XZ for the two x/z scales:
 *    index first in the addu, and the x address held in a register.
 *  - the camera's two height steps compare `half > step`, so half is
 *    evaluated first; the second tests `y > unk0EC`, which is why y's
 *    address and not unk0EC's is the one formed there. */
void func_80160EFC(void) {
    Vec3f sp10;
    Vec3f sp20;
    Quat sp30;
    s32 i;
    f32 f;
    f32 d;
    f32 max;
    f32 len;

    D_8028F9C8.unk004.unk40 = D_8028F9C8.unk004.unk34;
    if (D_801E7530[0].unk01 >= 0x2E) {
        return;
    }
    sp10.x = sp10.y = 0.0f;
    sp10.z = 5.0f;
    func_801490AC(&sp10, &sp10, D_802902D8.unk78.y);
    VADD(&D_8028FBD8.unk030.unk34, &D_802902D8.unk34, &sp10);
    sp10.x = 0.0f;
    sp10.z = 18.0f;
    sp10.y = D_801EEB68;
    func_801490AC(&sp10, &sp10, D_802902D8.unk78.y);
    VADD(&D_8028FBD8.unk114.unk34, &D_802902D8.unk34, &sp10);
    if (D_802902D8.unkD4->unk04 == 0x19) {
        if (D_8028FBD8.unk12 < 0xC) {
            for (i = 0; i < 4; i++) {
                D_8028FBD8.unk4D4[i] = D_802902D8.unkD8->unk000[i];
            }
        } else {
            for (i = 0; i < 4; i++) {
                if (D_802902D8.unkD8->unk000[i] != NULL && D_802902D8.unkD8->unk000[i] != D_8028FBD8.unk4D4[i]) {
                    func_80167604(0x1B);
                    break;
                }
            }
        }
        D_802902D8.unk58.x = D_802902D8.unk58.y = D_802902D8.unk58.z = 0.0f;
    }
    if (D_802902D8.unkD4->unk04 == 0x14) {
        func_80149318(&D_802902D8.unk34, &D_8029F978.unk34);
        f = D_8029F978.unkD8->unk58[0].unk18 + D_802902D8.unkD8->unk58[0].unk18 + 2.0;
        if (D_802902D8.unk34.y - D_8029F978.unk34.y < f) {
            D_802902D8.unk34.y = D_8029F978.unk34.y + f - 5.0;
            if (D_8029F978.unk58.y > 0.0f) {
                D_802902D8.unk58.y = D_8029F978.unk58.y * 1.2;
            } else {
                D_802902D8.unk58.y = 0.0f;
            }
        }
    }
    if (D_8029F468.unk1E == 1) {
        D_8029F468.unk18 = 0;
        if (D_8029F468.unk14 == -1) {
            if (D_8029F468.unk04->actor.unk20 == 0x1E) {
                func_80149318(&D_8029F468.unk04->actor.unk34, &D_8029F978.unk34);
                func_80149318(&D_8029F978.unk58, &D_8029F468.unk04->actor.unk58);
                D_8029F468.unk04->actor.unk58.y = D_8029F978.unk58.y;
                D_8029F468.unk04->actor.unk34.y =
                    D_8029F978.unk34.y + D_8029F978.unkD8->unk58[0].unk18 +
                    D_8029F468.unk04->actor.unkD8->unk58[0].unk18 - D_8029F468.unk04->actor.unkD8->unk58[0].unk00.y - 5.0f;
            } else {
                func_801490AC(&sp20, &D_8029F468.unk08, D_8029F468.unk04->actor.unk78.y);
                VADD(&sp10, &D_8029F468.unk04->actor.unk34, &sp20);
                VSUB(&sp20, &D_8029F978.unk34, &sp10);
                VSCALE(&sp20, 0.5);
                VSUB(&D_8029F978.unk34, &D_8029F978.unk34, &sp20);
            }
        } else {
            VCOPY(&D_8029F978.unk34, &D_8029F468.unk04->actor.unkD8->unk58[D_8029F468.unk14].unk00);
            func_801499A0(&sp10, &D_8029F468.unk08, &D_8029F468.unk04->actor.unk9C);
            VADD(&D_8029F978.unk34, &D_8029F978.unk34, &sp10);
            VADD(&D_8029F978.unk34, &D_8029F978.unk34, &D_8029F468.unk04->actor.unk58);
        }
        if (D_8029F468.unk04->actor.unk20 == 0x1C) {
            func_80149568(&sp20);
            func_801B10B8(&D_8029F978, &sp20, -3.0f, 0.5f);
            if (func_80148E48(&D_8029F978.unk34, &D_8029F468.unk04->actor.unk34) <
                D_8029F468.unk04->actor.unk30 - 4.0f) {
                D_8029F468.unk1E = 5;
                D_8029F978.unk28 |= 1;
                VSUB(&D_8029F978.unk58, &D_8029F978.unk34, &D_8029F978.unk40);
                D_8029F978.unk28 &= ~0x18;
            }
        } else {
            D_801ED3E0.w = D_8029F468.unk04->actor.unk78.y - D_8029F468.unk110.y;
            func_80148C3C(&sp30, &D_801ED3E0);
            func_801488C0(&D_8029F978.unk9C, &sp30, &D_8029F978.unk9C);
        }
    }
    if (D_8028FBD8.unk16 == 3 || D_8028FBD8.unk16 == 4) {
        if (D_8028FBD8.unk16 == 3) {
            func_80173CE8(2);
            D_8028FBD8.unk00 = 2;
            D_802902D8.unk84.y = D_8028FBD8.unk4F0->unk78.y;
        }
        if (D_8028FBD8.unk500 == -1) {
            if (D_8028FBD8.unk4F0->unk28 & 0x4000) {
                func_801499A0(&sp20, &D_8028FBD8.unk4F4, &D_8028FBD8.unk4F0->unk9C);
            } else {
                func_801490AC(&sp20, &D_8028FBD8.unk4F4, D_8028FBD8.unk4F0->unk78.y);
            }
            VADD(&sp10, &D_8028FBD8.unk4F0->unk34, &sp20);
            VSUB(&sp20, &D_802902D8.unk34, &sp10);
            if (D_8028FBD8.unk16 != 4) {
                VSCALE(&sp20, 0.5);
            }
            VSUB(&D_802902D8.unk34, &D_802902D8.unk34, &sp20);
        } else {
            VCOPY(&D_802902D8.unk34, &D_8028FBD8.unk4F0->unkD8->unk58[D_8028FBD8.unk500].unk00);
            func_801499A0(&sp10, &D_8028FBD8.unk4F4, &D_8028FBD8.unk4F0->unk9C);
            VADD(&D_802902D8.unk34, &D_802902D8.unk34, &sp10);
        }
        D_802902D8.unk58 = D_8028FBD8.unk4F0->unk58;
    }
    if (((D_802902D8.unkD4->unk04 == 3) | (D_802902D8.unkD4->unk04 == 0xC)) || D_802902D8.unkD4->unk04 == 0xF) {
        func_801B182C();
    }
    if ((D_802902D8.unkD4->unk04 == 0xB) | (D_802902D8.unkD4->unk04 == 0x2B)) {
        func_801B1E70();
        D_8029F978.unk58 = D_802902D8.unk58;
    }
    if (D_802902D8.unkD4->unk04 == 0xE) {
        func_80149318(&D_802902D8.unk34, &D_8029F978.unk34);
        func_80149318(&D_802902D8.unk58, &D_8029F978.unk58);
        if (D_8029F468.unk104 == 0 && D_801FAA90[D_80202218].unk004 < 5.0f) {
            VEC_SCALE_XZ(&D_8029F978.unk58, 0.7);
        }
        d = D_8029F978.unk34.y - 6.0 + D_8029F978.unkD8->unk58[0].unk18;
        if (D_802902D8.unk34.y < d) {
            D_802902D8.unk34.y = d;
            if (D_802902D8.unk58.y < 0.0f) {
                D_802902D8.unk58.y = 0.0f;
            }
        }
    } else if (D_8028F9C8.unk1A4 != 0 &&
               (D_8028F9C8.unk100 != &D_802902D8.unk34 || D_802902D8.unkD4->unk04 != 0xB)) {
        func_80148D0C(&D_8028F9C8.unk004.unk34, D_8028F9C8.unk108, 0.4f);
    }
    if (D_8029F978.unk74 != 0.0f && D_8029F978.unkD8->unk189 == 0 &&
        ((D_802902D8.unkD4->unk04 != 3) & (D_802902D8.unkD4->unk04 != 0xE)) && D_8029F978.unkD8->unk188 != 0 &&
        D_8029F978.unkD8->unk000[0] != NULL && D_8029F978.unkD8->unk000[0]->unk00.y > 0.9) {
        d = ABS(VDOT(&D_8029F978.unk58, &D_8029F978.unkD8->unk000[0]->unk00));
        d /= D_8029F978.unk74;
        VEC_SCALE_XZ(&D_8029F978.unk58, MIN(1.6 - d, 0.9));
    }
    if (D_8028F9C8.unk1A4 != 0) {
        func_80165230();
        if (D_8028F9C8.unk12C == 0 && D_8028F9C8.unk1B8 == 0) {
            if (D_8028F9C8.unk100 == &D_802902D8.unk34 && func_801B2AF0()) {
                D_8028F9C8.unk100 = &D_8029F978.unk34;
                D_8028F9C8.unk108 = &D_8029F978.unk58;
            } else if (D_8028F9C8.unk100 == &D_8029F978.unk34 &&
                       ((D_802902D8.unkD4->unk04 == 0xB) | (D_802902D8.unkD4->unk04 == 0x10))) {
                D_8028F9C8.unk100 = &D_802902D8.unk34;
                D_8028F9C8.unk108 = &D_802902D8.unk58;
            }
            if ((D_8028F9C8.unk100 == &D_802902D8.unk34 || D_8028F9C8.unk100 == &D_8029F978.unk34) &&
                D_802902D8.unkD4->unk04 == 0xE) {
                D_8028F9C8.unk0EC = D_8029F978.unk34.y + (D_802902D8.unk34.y - D_8029F978.unk34.y) / 2.0f;
            } else {
                D_8028F9C8.unk0EC = D_8028F9C8.unk100->y + D_8028F9C8.unk0E8;
            }
            D_8028F9C8.unk0E8 = D_8028F9C8.unk000 / 11.0f;
            if (D_8028F9C8.unk004.unk34.y < D_8028F9C8.unk0EC) {
                D_8028F9C8.unk004.unk34.y +=
                    (D_8028F9C8.unk174 / 2.0f > (D_8028F9C8.unk0EC - D_8028F9C8.unk004.unk34.y) / 3.0f)
                        ? (D_8028F9C8.unk0EC - D_8028F9C8.unk004.unk34.y) / 3.0f
                        : D_8028F9C8.unk174 / 2.0f;
            }
            if (D_8028F9C8.unk004.unk34.y > D_8028F9C8.unk0EC) {
                D_8028F9C8.unk004.unk34.y -=
                    (D_8028F9C8.unk174 / 2.0f > (D_8028F9C8.unk004.unk34.y - D_8028F9C8.unk0EC) / 3.0f)
                        ? (D_8028F9C8.unk004.unk34.y - D_8028F9C8.unk0EC) / 3.0f
                        : D_8028F9C8.unk174 / 2.0f;
            }
            D_8028F8E0.unk58.y *= 0.8;
            if (D_8028F9C8.unk1B4 != 0 && D_801E7530[0].unk12 == 0) {
                if (D_802902D8.unkD4->unk04 != 0x14) {
                    d = func_801494CC(D_8028F8E0.unk78.y, func_801496C8(D_802902D8.unk78.y + 3.141592654));
                } else {
                    d = func_801494CC(D_8028F8E0.unk78.y, D_802902D8.unk78.y);
                }
                f = ABS(3.141592654 - ABS(d));
                if (f < 0.4 || f > 2.741592654) {
                    D_8028F9C8.unk180 = 0.0f;
                } else if ((f > 0.5 && f < 2.641592654) || (f < 2.641592654 && f > 0.5)) {
                    if (d > 0.0f) {
                        D_8028F9C8.unk180 = MIN(D_8028F9C8.unk000 / 10.0f, 40.0f);
                    } else {
                        D_8028F9C8.unk180 = MAX(-40.0f, -D_8028F9C8.unk000 / 10.0f);
                    }
                }
                d = (D_8028F9C8.unk180 - D_8028F9C8.unk17C) / 10.0f;
                if (d > 0.0f) {
                    d = MIN(d, 0.5);
                } else {
                    d = MAX(-0.5, d);
                }
                D_8028F9C8.unk184 = (D_8028F9C8.unk184 + d) * 0.6;
                D_8028F9C8.unk17C += D_8028F9C8.unk184;
                sp10.x = D_8028F9C8.unk17C;
                sp10.y = 0.0f;
                sp10.z = 0.0f;
                func_801490AC(&sp10, &sp10, D_8028F8E0.unk78.y);
            } else {
                sp10.x = sp10.y = sp10.z = 0.0f;
            }
        } else {
            sp10.x = sp10.y = sp10.z = 0.0f;
        }
        if (D_8028F9C8.unk1B8 == 0) {
            func_80149428(&sp20, D_8028F9C8.unk100, &D_8028F9C8.unk004.unk34);
            func_8014932C(&sp20, &sp10);
            if (D_8028F9C8.unk178 != 0) {
                D_8028F9C8.unk178--;
            } else if (D_8028F9C8.unk174 < 20.0f) {
                D_8028F9C8.unk174 += MIN((20.0f - D_8028F9C8.unk174) / 8.0f, 1.0f);
            }
            max = D_8028F9C8.unk174;
            len = sqrtf(sp20.x * sp20.x + sp20.z * sp20.z);
            if (max < len) {
                func_80148D50(&D_8028F9C8.unk004.unk34, &sp20, max / len);
            } else {
                func_8014932C(&D_8028F9C8.unk004.unk34, &sp20);
            }
        }
        D_8028F9C8.unk1B4 = 1;
    }
}
