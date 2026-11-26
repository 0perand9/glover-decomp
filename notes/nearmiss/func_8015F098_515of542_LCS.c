/* func_8015F098 -- 515/542 LCS-aligned (built 534 insns, flat 284/542), NOT landed.
 * src/code_8015C350.c keeps the pragma.  Scored in the TU (the types below
 * plus the ones in src/code_8015C350.c at the commit that adds this file),
 * cc1-sn0001 -O2 -G0, as -O1.
 *
 * What it is: an actor standing on an armed trigger (stats->unk0C) is
 * teleported.  stats->unk03 counts the shrink down, then the actor is moved
 * (onto the trigger's platform, swapped with the other of Glover/ball, or to
 * the trigger's own point), then it counts the grow back up.  unkBC is the
 * actor's scale; for the ball it is derived from its first collision
 * sphere's radius, in double.
 *
 * The control flow, every constant and every pool entry are right: the object
 * built from this body has a 0x2D8-byte .rodata, i.e. the 0.05/9.0 doubles
 * and the two 0.05f come out in the ROM's order.
 *
 * REMAINING DIFF, two sites.
 *
 * 1. 0x8015F508-0x8015F604, the block that drags the camera along
 *    (-8 insns, all of the length error):
 *
 *        ROM   lui v0,%hi(D_8028FAC8) ; lw v0,%lo(D_8028FAC8)(v0)
 *              la  v0,D_8028F914      ; x at 0(v0), y/z absolute
 *              D_8028FA00 / FA04 / FA08 all ABSOLUTE (lui at / lwc1 %lo)
 *        ours  la v1,D_8028FA00+0xC8  ; lw v0,0(v1)
 *              la v0,D_8028F914       ; same as the ROM
 *              D_8028FA00.pos at -0xC8(v1), -0xC4(v1), -0xC0(v1)
 *
 *    This is a DECLARATION question and the ROM decides it against the
 *    layout below, which is src/code_8011AB30.c's `Aud` (pos at +0, the
 *    follow pointer at +0xC8).  Measured with cc1-sn0001 on the body below
 *    and on four-line probes of the same block:
 *
 *      pointer and pos in one object, pos at offset 0      -0xC8(reg)   (ours)
 *      pointer a separate symbol, pos its own Vec3f        la reg,D_8028FA00 ; 0(reg)
 *      pointer and pos in one object, pos at offset > 0    ALL ABSOLUTE (the ROM)
 *      D_8028F914 and pos in one object, pointer separate  ALL ABSOLUTE (the ROM)
 *
 *    The third row IS the ROM's block: with the object declared 0x38 lower
 *    and pos at +0x38 (an arbitrary offset, used only as a probe) the whole
 *    function scores 540/542 in the TU, the two words left being site 2.  The fourth is excluded by
 *    code_8011AB30.c's own evidence that 0x8028FA00..0x8028FB7C is one
 *    object with 0x8028FAC8 inside it.  So: the object holding 0x8028FA00
 *    starts BELOW 0x8028FA00, and 0x8028FA00 is a member at a non-zero
 *    offset.  cse relates the first member address it sees in the block
 *    (+0xC8 here) to the later ones; when one of the later ones is the bare
 *    symbol the (plus anchor k) forms survive cse2, otherwise they fold back
 *    to constants and combine folds the single-use anchor too.
 *
 *    Where the object starts is NOT recoverable from this function, and I
 *    did not find it elsewhere: a scan of .text 0x8010C920-0x801BB6A0 for
 *    one address formed off another (addiu off a la'd register, or a
 *    non-zero displacement off one) relates 0x8028FAB0, 0x8028FAF8,
 *    0x8028FB7C and 0x8028FB80 down to 0x8028FA00/04 and nothing in that
 *    object to anything lower.  0x8028F914 is a different object (it anchors
 *    on its own here) which also holds 0x8028F938 (func_80165088 forms
 *    &D_8028F914 as &D_8028F938 - 0x24).  So the base lies in
 *    (0x8028F940, 0x8028FA00) and picking one would be inventing it.
 *    func_80160EFC in this same TU reaches 0x8028FA04 as -0xAC off
 *    &D_8028FAB0 at 0x80161D00 and will have to satisfy the same layout.
 *
 * 2. 0x8015F130-0x8015F138: `addiu v0,v0,-0xF` and `li a0,5` are exchanged
 *    around the third random offset (2 words, schedule only).  Not chased.
 *
 * RULED OUT for site 1: `extern Vec3f *D_8028FAC8` beside `extern Vec3f
 * D_8028FA00` (x comes out through a register); a pointer temporary for pos
 * (same); and the layout below.  Three bare f32 externs for 0x8028FA00/04/08
 * would also give the ROM's bytes and are inadmissible. */

/* The camera object as code_8011AB30.c has it -- the layout the ROM rejects
 * for this function. */
typedef struct Cam {
    /* 0x00 */ Vec3f  pos;
    /* 0x0C */ u8     pad0C[0xBC];
    /* 0xC8 */ Vec3f *unkC8;
} Cam;

extern Vec3f D_8028F914;
extern Cam   D_8028FA00;

s32 func_8015F098(Ent *arg0) {
    Vec3f sp18;
    Trig *t;
    s32 i;

    if (arg0->unkD4 == 0) {
        return 0;
    }
    if (arg0->unkD4->unk0C != 0) {
        for (i = 0; i < 1; i++) {
            sp18 = arg0->unk34;
            sp18.x += func_80147000(31) - 15;
            sp18.y += func_80147000(31) - 15;
            sp18.z += func_80147000(31) - 15;
            func_801B66D4(5, &sp18, &D_801ED3C4, 0, 0);
        }
        if (arg0->unkD4->unk03 == 0) {
            t = arg0->unkD4->unk0C;
            arg0->unkD4->unk03 = -t->unk12;
            if (arg0->unkD4->unk03 == 0) {
                if (arg0 == &D_8029F978) {
                    D_8029F978.unkBC.x = D_8029F978.unkBC.y = D_8029F978.unkBC.z =
                        D_8029F978.unkD8->unk58[0].unk18 * 0.05 / 9.0;
                } else {
                    arg0->unkBC.x = arg0->unkBC.y = arg0->unkBC.z = 0.05f;
                }
                arg0->unkD4->unk0C = 0;
            }
            if (t->unk14 != 0) {
                if (t->unk14->unk02C != 0) {
                    if (t->unk14->unk02C->unk3C != 0.0f) {
                        func_801490AC(&sp18, &t->unk00, t->unk14->unk02C->unk3C);
                    } else if (t->unk14->unk02C->unk38 != 0.0f) {
                        func_8014915C(&sp18, &t->unk00, t->unk14->unk02C->unk38, 0);
                    } else if (t->unk14->unk02C->unk40 != 0.0f) {
                        func_8014915C(&sp18, &t->unk00, t->unk14->unk02C->unk40, 2);
                    }
                    arg0->unk34.x = sp18.x + t->unk14->unk0B4.x;
                    arg0->unk34.y = sp18.y + t->unk14->unk0B4.y;
                    arg0->unk34.z = sp18.z + t->unk14->unk0B4.z;
                } else {
                    arg0->unk34.x = t->unk00.x + t->unk14->unk0B4.x;
                    arg0->unk34.y = t->unk00.y + t->unk14->unk0B4.y;
                    arg0->unk34.z = t->unk00.z + t->unk14->unk0B4.z;
                }
                if (t->unk0C & 0x20) {
                    arg0->unkD8->unk17C = arg0->unkD8->unk178 = t->unk14;
                    if (t->unk14->unk030 != 0) {
                        arg0->unk34.y = t->unk14->unk0B4.y +
                                        t->unk14->unk00C * t->unk14->unk140 / t->unk14->unk030->unk04;
                    } else {
                        arg0->unk34.y = t->unk14->unk0B4.y + t->unk14->unk00C;
                    }
                }
            } else if (t->unk0C & 0x40) {
                if (arg0 == &D_802902D8) {
                    sp18 = D_8029F978.unk34;
                    D_8029F978.unk34 = D_802902D8.unk34;
                    D_802902D8.unk34 = sp18;
                    D_8029F978.unkD4->unk03 = -t->unk12;
                    D_8029F978.unkD4->unk0C = t;
                    D_8029F978.unkD8->unk58[0].unk18 = D_8029F978.unkD8->unk58[0].unk1C = 0.0f;
                } else if (arg0 == &D_8029F978) {
                    sp18 = D_8029F978.unk34;
                    D_8029F978.unk34 = D_802902D8.unk34;
                    D_802902D8.unk34 = sp18;
                    D_802902D8.unkD4->unk03 = -t->unk12;
                    D_802902D8.unkD4->unk0C = t;
                    D_802902D8.unkBC.x = D_802902D8.unkBC.y = D_802902D8.unkBC.z = 0.0f;
                }
            } else {
                arg0->unk34 = t->unk00;
            }
            if (D_8028FA00.unkC8 == &arg0->unk34) {
                D_8028F914.x += arg0->unk34.x;
                D_8028F914.y += arg0->unk34.y;
                D_8028F914.z += arg0->unk34.z;
                D_8028F914.x -= arg0->unk40.x;
                D_8028F914.y -= arg0->unk40.y;
                D_8028F914.z -= arg0->unk40.z;
                D_8028FA00.pos.x += arg0->unk34.x;
                D_8028FA00.pos.y += arg0->unk34.y;
                D_8028FA00.pos.z += arg0->unk34.z;
                D_8028FA00.pos.x -= arg0->unk40.x;
                D_8028FA00.pos.y -= arg0->unk40.y;
                D_8028FA00.pos.z -= arg0->unk40.z;
            }
            if (t->unk0C & 0x10) {
                arg0->unk58.x = arg0->unk58.y = arg0->unk58.z = 0.0f;
            }
            arg0->unk34.y += arg0->unk30;
            arg0->unk40 = arg0->unk34;
            func_80178134(0x13E, &arg0->unk34, 100, 0x80);
            if (arg0 == &D_802902D8) {
                func_8018D39C(3);
            }
            return 0;
        }
        if (arg0->unkD4->unk03 > 0) {
            arg0->unkD4->unk03--;
            if (arg0 == &D_8029F978) {
                D_8029F978.unkBC.x = D_8029F978.unkBC.y = D_8029F978.unkBC.z =
                    (f32)(D_8029F978.unkD4->unk03 * 0.05 * D_8029F978.unkD8->unk58[0].unk18) /
                    (D_8029F978.unkD4->unk0C->unk10 * 9.0);
            } else {
                arg0->unkBC.x = arg0->unkBC.y = arg0->unkBC.z =
                    (f32)(arg0->unkD4->unk03 * 0.05) / arg0->unkD4->unk0C->unk10;
            }
            return 1;
        }
        arg0->unkD4->unk03++;
        if (arg0 == &D_8029F978) {
            D_8029F978.unkBC.x = D_8029F978.unkBC.y = D_8029F978.unkBC.z =
                (f32)((D_8029F978.unkD4->unk0C->unk12 + D_8029F978.unkD4->unk03) * 0.05 *
                      D_8029F978.unkD8->unk58[0].unk18) /
                (D_8029F978.unkD4->unk0C->unk12 * 9.0);
        } else {
            arg0->unkBC.x = arg0->unkBC.y = arg0->unkBC.z =
                (f32)(arg0->unkD4->unk0C->unk12 + arg0->unkD4->unk03) * 0.05 / arg0->unkD4->unk0C->unk12;
        }
        if (arg0->unkD4->unk03 == 0) {
            if (arg0 == &D_8029F978) {
                D_8029F978.unkBC.x = D_8029F978.unkBC.y = D_8029F978.unkBC.z =
                    D_8029F978.unkD8->unk58[0].unk18 * 0.05 / 9.0;
            } else {
                arg0->unkBC.x = arg0->unkBC.y = arg0->unkBC.z = 0.05f;
            }
            arg0->unkD4->unk0C = 0;
        }
    }
    return 0;
}
