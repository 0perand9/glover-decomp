/* func_8019E7E8 -- src/code_8019A990.c, 564/564, BYTE-EXACT, NEEDS A RULING.
 *
 * Put in place of its pragma this body links byte-for-byte (make verify OK,
 * measured on feat/tu-8019A990 at ef3c883 plus the three prototypes that are
 * now above the pragma).  It is held back for one construct:
 *
 *     f32 step = 1.2566371f;          a local holding a literal,
 *     ...                             read at ONE site, 300 instructions on:
 *     angle = angle + step;
 *
 * WHAT THE ROM SHOWS.  The constant (2*pi/5, 0x3FA0D97C) is loaded into $f24
 * at 0x8019E828, in the function's first basic block, and is used once per
 * iteration of the five-puff loop at 0x8019ED28 (add.s $f20,$f20,$f24).
 * $f24/$f25 are saved for it and the frame is 0x70.  It is also the first
 * entry of the function's pool (0x8010AA94), ahead of the 4.0f the second
 * statement of the function uses, so the assembler met its load first.
 *
 * WHY THAT NEEDS A VARIABLE.  loop.c moves an invariant to the loop's own
 * pre-header (0x8019EC74 here), never above it, and nothing else moves a
 * load across basic blocks; a load in the entry block is an initialiser.
 *
 * ALTERNATIVES BUILT:
 *   literal in the loop (angle = angle + 1.2566371f)   562 words, 504/564
 *       aligned: loaded inside the loop into $f2, $f24/$f25 not saved, frame
 *       0x68, and the pool entry lands between the -20.0f and the 2.0f
 *   the local assigned ahead of the loop instead of at its declaration:
 *       not built; by the same argument it is loaded in the pre-header
 *
 * Everything else in the body is ordinary (see the comment below).  `n` is
 * also a local, but it holds a loaded member, is read twice and the ROM keeps
 * it in $s0 across a call.
 */

/* The frame of the big enemy the pair of func_801A21B8 attends.  It leaves
 * footprints and dust while it is on the ground, throws something on frames
 * 135..146 of animation 12 (the thing is func_801A9054's effect 13, given a
 * collision record and a size here), and lands from a jump (animation 8)
 * with a footprint, a shake and a ring of five puffs.  The ball hitting it
 * costs a hit point; at two left it knocks the ball away, sends records 1
 * and 2 off on step 1 and starts spinning (unk188 == 2) until it is 470 from
 * the middle, where it dies.
 *
 * What the ROM decided:
 *  - `step`, the fifth of a turn between puffs, is a local initialised at
 *    its declaration: the ROM loads it into $f24 in the function's first
 *    block (0x8019E828), 300 instructions above the loop that uses it.
 *    loop.c hoists a constant to the loop's own pre-header and no further;
 *    written as a literal in the loop it is loaded inside the loop into $f2,
 *    $f24/$f25 are not saved and the frame is 0x68 (562 words, 504/564
 *    aligned).  The pool agrees: it is the function's first entry
 *    (0x8010AA94).
 *  - `n`, the state read for the last block, is a variable of its own: the
 *    ROM keeps it in $s0 across func_80178134 for func_801B9894's last
 *    argument.  Read twice from the record it is reloaded (one word long);
 *    with the loop counter reused it takes $s2, with `hp` 540/564.
 *  - The two stores written ahead of calls (unkD4->unk30 before
 *    func_80178134, the flags before func_80149428) are in those calls'
 *    delay slots.
 *  - The thrown thing's three sizes are one chained assignment (stores
 *    0x38, 0x74, 0x70 off one loaded pointer).
 *  - The particle's first two sizes are signed (lh), the other two unsigned.
 *  - The puff's velocity is scaled x then z; the ROM's loads come out z
 *    first. */
void func_8019E7E8(Unk300 *o) {
    Vec3f sp18;
    Vec3f sp28;
    s32 hp;
    s32 i;
    s32 n;
    f32 angle;
    f32 step = 1.2566371f;
    Pcl *pcl;
    Effect *part;

    if (o->actor.unkD4->unk30 != 0) {
        o->actor.unkD4->unk30 = o->actor.unkD4->unk30 - 1;
    }

    if (o->actor.unkD8->unk188 != 0 && o->actor.unkCC->unk00 <= o->actor.unk30 + 4.0f) {
        o->actor.unk28 &= ~0x80000;
    } else {
        o->actor.unk28 |= 0x80000;
    }

    if (o->actor.unkDC->unk02 == 0xF) {
        if (func_801A2944(33.0f, o) != 0) {
            func_80178134(0xE, &o->actor.unk34, 0x64, 0x80);
        } else if (func_801A2944(43.0f, o) != 0) {
            func_80178134(0xF, &o->actor.unk34, 0x64, 0x80);
        }
    }

    if (o->actor.unkD4->unk09 != 0) {
        sp18.x = 0.0f;
        sp18.z = -55.0f;
        func_801490AC(&sp18, &sp18, o->actor.unk78[1]);
        func_8014932C(&sp18, &o->actor.unk34);
        sp18.y = o->actor.unk34.y;
        func_801B614C(&sp18, &o->actor.unk58, 0, -7.5f, 5.0f, &D_801ED3E0);
        if ((o->actor.unk90[1] != 0.0f && D_802004E0 % 3 == 0) || D_802004E0 % 10 == 0) {
            sp28.x = func_80147000(5) - 2;
            sp28.y = func_80147000(9) + 4;
            sp28.z = func_80147000(5) - 2;
            sp18.y = sp18.y - 15.0f;
            pcl = func_801B66D4(3, &sp18, &sp28, 0, 0);
            if (pcl != 0) {
                if (func_80147000(0xA) < 5) {
                    pcl->unk109 |= 2;
                }
            }
        }
    }

    if (o->ai.unk188 != 2) {
        if (ABS(o->actor.unk90[1]) < 0.05) {
            o->ai.unk194 = 0;
            o->actor.unkD0->unk24[1] = 1;
            o->actor.unk90[1] = 0.0f;
        }
    }

    if (o->actor.unkDC->unk02 == 0xC) {
        if (135.0f <= o->actor.unkDC->unk4C && o->actor.unkDC->unk4C <= 146.0f) {
            if (o->unk2C8[0].handle == 0) {
                func_801785E0(&o->unk2C8[0], 0xC, 0x64, &o->actor.unk34, 0x80);
            }
            part = func_801A9054(o, 0xD, 0);
            if (part != 0) {
                part->actor.unk28 |= 8;
                part->unk120 = 0xB;
                part->unk11E = 0xB;
                func_80142700(&part->actor, 2);
                part->actor.unkD8->unk58[0].unk18 = part->actor.unkD8->unk58[0].unk1C = part->actor.unk30 = D_801F0DA0;
            }
        }
    } else {
        if (o->unk2C8[0].handle != 0) {
            o->unk2C8[0].unk04 = o->unk2C8[0].unk04 - 5;
            if (o->unk2C8[0].unk04 <= 0) {
                func_80178704(&o->unk2C8[0]);
            }
        }
    }

    if (o->actor.unkDC->unk02 == 8 && o->actor.unkD8->unk188 != 0 && o->actor.unkD8->unk189 == 0) {
        func_80178134(0xD, &o->actor.unk34, 0xFF, 0x80);
        func_801A02A0(&o->actor.unk34, 0x15, -o->actor.unk30 / 1.1, -0.7f);
        func_801B9974(&o->actor.unk34, 5, 5000.0f, 2500.0f, 1, 3);
        angle = (f32)func_80147000(6);
        for (i = 0; i < 5; i++) {
            sp18.x = 25.0f;
            sp18.z = 0.0f;
            func_801490AC(&sp18, &sp18, angle);
            sp18.y = -20.0f;
            func_80149318(&sp28, &sp18);
            sp28.x *= 0.2;
            sp28.z *= 0.2;
            sp28.y = 0.0f;
            sp18.x = sp18.x + o->actor.unk34.x;
            sp18.y = sp18.y + o->actor.unk34.y;
            sp18.z = sp18.z + o->actor.unk34.z;
            angle = angle + step;
            pcl = func_801B66D4(0, &sp18, &sp28, 0, 0);
            if (pcl != 0) {
                if (i & 1) {
                    pcl->unk109 |= 2;
                }
                pcl->unk100 *= 2;
                pcl->unk102 *= 2;
                pcl->unk116 = pcl->unk116 << 1;
                pcl->unk114 = pcl->unk114 << 1;
            }
        }
    }

    if ((o->actor.unk28 & 0x4000000) && o->ai.unk194 == 0 && D_8029F978.unkD8->unk188 == 0 &&
        D_8028FBD8.unk1E == 0 && (D_8029F978.unk2C == NULL || D_8028FBD8.unk23 != 0)) {
        o->actor.unkD4->unk30 = 0x14;
        func_80178134(0x75, &o->actor.unk34, 0x64, 0x46);
        hp = (s8)--o->actor.unkD4->unk00;
        if (hp == 2) {
            o->actor.unk28 &= ~0x19;
            func_80149428(&sp18, &D_8029F978.unk34, &o->actor.unk34);
            func_80149604(&sp18);
            func_80148D50(&D_8029F978.unk34, &sp18, 2.0f);
            func_80148D50(&D_8029F978.unk58, &sp18, 2.0f);
            func_80148D50(&o->actor.unk58, &sp18, -15.0f);
            o->actor.unk28 &= ~1;
            o->actor.unkD0->unk18 = 1.0f;
            o->actor.unk70 = 1.0f;
            o->ai.unk188 = hp;
            o->actor.unkD0->unk28 = 0.45f;
            o->ai.unk194 = 0x2710;
            o->ai.unk164 = 0x2710;
            func_80197794(&D_802996E8[1], 1, 1);
            D_802996E8[1].actor.unk28 |= 0x111;
            D_802996E8[1].ai.unk188 = 1;
            D_802996E8[1].actor.unkD4->unk08 = 0;
            func_80197794(&D_802996E8[2], 1, 1);
            D_802996E8[2].actor.unk28 |= 0x110;
            D_802996E8[2].ai.unk188 = 1;
            D_802996E8[2].ai.unk164 = 0x96;
        } else {
            o->ai.unk194 = 0x2710;
            if (D_802004E0 & 1) {
                o->actor.unk90[1] = 0.6f;
            } else {
                o->actor.unk90[1] = -0.6f;
            }
            o->actor.unkD0->unk24[1] = 0;
        }
    }

    n = o->ai.unk188;
    if (n == 2) {
        f32 len;
        o->actor.unk84.y = o->actor.unk78[1] = func_801496C8(o->actor.unk78[1] + 0.45);
        o->actor.unk58.y = 0.0f;
        len = sqrtf(o->actor.unk34.x * o->actor.unk34.x + o->actor.unk34.z * o->actor.unk34.z);
        if (470.0f < len) {
            func_80178134(0xD, &o->actor.unk34, 0xFF, 0x80);
            func_801B9894(6, 1000, 500, 1, n);
            o->actor.unkD0->unk18 = 0.9f;
            o->actor.unkD0->unk28 = 0.07f;
            func_80195D50(o);
        }
    }
}
