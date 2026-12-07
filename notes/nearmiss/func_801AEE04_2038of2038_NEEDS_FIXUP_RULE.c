/*
 * func_801AEE04 (src/code_801AE510.c) -- the ball's frame.
 *
 * STATUS: EXACT, and held as a pragma ONLY by the pending assembler rule
 * notes/fixup_asm-mul-behind-hoisted-j.patch (not in tools/fixup_asm.py; not
 * approved). Nothing in the C is open.
 *
 *   with the rule     2038/2038 under try_match, and LINKED:
 *                     `make verify` -> "OK  build matches baserom
 *                     byte-for-byte", sha1 270be17b3c8da9b88a7b99c2a545b0bce16837f4,
 *                     coverage 72.47% -> 73.28%. objcheck against the
 *                     verified baseline: 1 of 170 objects differs, this one,
 *                     so the rule moves no other object (2026-12-07, tool
 *                     patched for the measurement and restored).
 *   without the rule  2035 instructions for 2038, 2032 by LCS: the three
 *                     words missing are the rule's second nop at 0x801B0930,
 *                     0x801B097C and 0x801B09C8 (`mul.d / j / nop / nop /
 *                     mul.d`, three of the ten sites ROM-wide) and nothing
 *                     else differs (the other three are branch offsets
 *                     across them).
 *   -O3 -G0           the same as -O2 -G0, with and without the rule.
 *
 * TO LAND IT once the rule is in tools/fixup_asm.py:
 *   git apply notes/nearmiss/func_801AEE04_integration.patch
 * which is this file's body in place of the pragma, plus the one declaration
 * change it needs in the same file: ActCol's spheres as `Hit unk058[8]` at
 * +0x58 (it is a pad, unk070, unk074 and `Hit unk07C[7]` today), with the
 * file's other functions respelled to it (unk070 -> unk058[0].unk18, unk074
 * -> unk058[0].unk1C, unk07C[n] -> unk058[n + 1]; byte-neutral, the verify
 * above was of that tree). It is a patch and not a commit because
 * notes/nearmiss/func_801B1B4C_191of191_NEEDS_FIXUP_RULE.c, staged on another
 * branch for the same file, is written against unk070: whoever lands second
 * respells three lines. include/structs.h already has what it needs
 * (Unk164.unk108 f32, unk11C / unk120 s32: commit 184b81f, objcheck clean).
 *
 * WHAT CLOSED IT (round 3; rounds 1 and 2 stopped at 1996/2038 with the
 * speed clamp at 0x801B08E4..0x801B09D4 open).
 *
 * The ROM stores the three velocity components 0 / 4 / 8 off a register
 * holding &D_8029F978.unk58, built once per statement, and loads them by
 * their own addresses. The premise tested and excluded in round 2 was "some
 * spelling of the member keeps a base register". The mechanism is in the
 * front end, not in cse: gcc 2.7.2's build_unary_op (gcc-2.7.2.3/
 * c-typeck.c:3067) does not build an ADDR_EXPR for `&obj.member`, it builds
 * `(T *)&obj + offset`, a PLUS_EXPR. build_indirect_ref (c-typeck.c:1318)
 * folds `*&x` back to `x` only for an ADDR_EXPR whose operand has the
 * pointed-to type, so `(&obj.vec)->y` survives as an INDIRECT_REF of a constant
 * sum: expand forces that constant into a register (memory_address) and
 * the component is (plus (reg) 4). cse then folds the LOAD back to the
 * symbol (find_best_addr, the register's value is known in the block) and
 * cannot fold the STORE, which stands behind the label where the two arms of
 * the MAX() join. That is the ROM's code exactly, and the spelling is the
 * vector macro include/structs.h already has for the files that need it:
 *
 *     VSCALE(&D_8029F978.unk58, MAX(0.9, lim / spd));
 *
 * One macro call accounts for all three things the ROM does per component:
 * the address built again, `0.6f / speed` divided again, the 0.9 loaded
 * again. The sibling is func_80139ACC (src/code_80133E60.c), the same clamp
 * for the horizontal speed, which lands only with VEC_SCALE_XZ.
 *
 * Measured, each as the whole function under the rule (LCS of 2038 / built):
 *     VSCALE(&vel, MAX(0.9, lim / spd))                     2038 / 2038
 *     the header's VSCALE or `(v)->x *= (s)`: the same      2038 / 2038
 *     `(&D_8029F978.unk58)->x *= ...` written out           2038 / 2038
 *     D_8029F978.unk58.x *= MAX(0.9, lim / spd), x3         1999 / 2037
 *     f = MAX(0.9, lim / spd); VSCALE(&vel, f)              1982 / 2009
 *     the 0.6f as a literal (no `lim`)                      2028 / 2042
 *   and from round 2, without the rule: a pointer local 1986, three inline
 *   helpers taking the vector 1978.
 *
 * The same reading removed two constructs round 2 needed in the hands' loop
 * and could not account for (`(&unk058[1])[i].unk00` and a pointer local
 * `d`): they are VCOPY, VSCALE and VADD on `&unk058[i + 1].unk00` and
 * `&D_80297940[i].unk34`, each required:
 *     VCOPY as a plain struct assignment                    2030 / 2038
 *     VSCALE as three `unk058[i + 1].unk00.x *= ...`        2029 / 2038
 *     VADD as three member assignments                      2025 / 2042
 * and the unprototyped `void func_801AE2E8();` is gone: include/functions.h
 * has had the four-parameter prototype since the definition was matched, and
 * it gives the same bytes.
 *
 * HOW TO SCORE IT WITHOUT INTEGRATING: prepend src/code_801AE510.c's head
 * (everything above the #ident pair) with ActCol's sphere members replaced by
 * `Hit unk058[8];`, then tools/try_match.sh <file> func_801AEE04 '-O2 -G0'.
 * (It reports D_801EC740 as undefined; src/code_80133E60.c defines it.)
 */

void func_8017479C(void);
f32 sqrtf(f32 x);
void func_801B10B8(Actor *a, Vec3f *dir, f32 speed, f32 max);
extern f32 D_801F1A94;
extern s16 D_801F1AA4;
extern s16 D_801F1AA8[];
extern s16 D_801F1AB8[];
extern f32 D_801F1AC8;
extern f32 D_801F1ACC;
extern f32 D_801F1AD0;
extern f32 D_801F1AD4;
/* The periods of the three colour channels of the circling particle. An
 * array of three and not three scalars: with three scalars the loads for
 * the first func_80149724 are scheduled above the four `sh` stores through
 * the particle and the last store lands in the call's delay slot; as
 * elements of one array they stay behind the stores, as in the ROM
 * (0x801AF4B8..0x801AF4E4). */
extern f32 D_801F1AD8[3];
extern s32 D_801F1AE4;
extern Vec3f D_801EFCCC;
extern s32 D_8028F1FC[];
extern u8 D_801F21A0;
extern Vec3f D_801EFDE8[];
extern u32 D_80297BEC;          /* u32, as src/code_801BB710.c has it */
struct PlatRest {
    /* 0x00 */ u8  pad00[2];
    /* 0x02 */ s16 unk02;
};

#define CLAMP(x, lo, hi) MIN(MAX(lo, x), hi)
/* A vector copied through two addresses, as the header's vector macros take
 * theirs (src/code_8019A990.c and src/code_8012ACC0.c have the same macro).
 * Required at 0x801B0108: see func_801AEE04. */
#define VCOPY(d, s) { *(d) = *(s); }

/* The ball's frame, in the order it runs:
 *  - the squash D_801F1A90 moves a quarter of the way to D_801F1A94;
 *  - while a trail actor has just been shed (unk162 frames left) the ball
 *    throws a puff off the last one and is pushed back by it, with sparks on
 *    a behaviour that has them, and sound slot 1 follows the count;
 *  - the rolling sound (slot 0): its volume from the speed over gravity and
 *    its pitch from the ball's kind while the ball is on something, faded
 *    out by 30 a frame otherwise;
 *  - unk160 > 0 sheds a circling particle whose colour cycles; a negative
 *    one counts up to zero;
 *  - the change of look runs for D_801F1AD0 frames (func_801B39DC), unk11C
 *    counting them;
 *  - with D_801EFCFC set the ball is taken out of play and, without
 *    D_801EFCF8, parked at D_801EFCCC, which ends the frame;
 *  - on a surface of material 10 or 11, moving faster than 3 across it, the
 *    ball starts to grow (func_8018C700) or, once growing, its target radius
 *    rises by D_801F1AC8 a frame to 18 (40 in level 0x1C); while it is grown
 *    the look and the behaviour follow the radius, and it pops
 *    (func_801B3EF4) on flag 8 or a hard knock, and in level 0x1C outside
 *    z < -42 on a knock against a wall, where it is put back above the
 *    player;
 *  - its opacity, the timer that drops unk2C, the glow and sparks of kind 6;
 *  - while unk104 runs, the three spheres of the hands swell or shrink with
 *    unk108 and the hands' actors are carried on them; at its end the ball's
 *    textures are put back and the hands linked in;
 *  - the power-up it carries (unk020) circles it, or the player once the
 *    ball is gone, spins, shrinks over its last 30 frames and sparkles;
 *  - the ball's scale and shadow follow its radius;
 *  - from frame 0x32 of unk1A it is drawn to the player, its speed eased
 *    towards 0.6 by a tenth a frame at most;
 *  - bursting (unk1E == 2): the player is sent to state 0x2A, the ball
 *    scatters pieces every fourth frame of unk00, and func_8017479C ends it.
 *
 * What the ROM fixes that is not obvious:
 *  - THE VECTOR MACROS, at five places, each required. `&obj.member` is a sum
 *    under this cc1 (c-typeck.c builds base + offset for the address of a
 *    member), so `(&obj.vec)->y` is not folded back to `obj.vec.y`: the
 *    vector's address goes into a register and the component is an offset
 *    from it. That is what the ROM has, and include/structs.h has the
 *    macros and the other files that need them.
 *      . The speed clamp, VSCALE(&D_8029F978.unk58, MAX(0.9, lim / spd)),
 *        0x801B08FC..0x801B09D4. Per component the ROM divides afresh
 *        (div.s at 0x801B08FC, 0x801B0938, 0x801B0984), loads its own 0.9,
 *        loads the component by its own address (0x801B0954, 0x801B09A0) and
 *        stores it 0 / 4 / 8 off a register holding &unk58, which is built
 *        again for y and for z (la $v0 at 0x801B0960 and 0x801B09AC; for x
 *        it is the copy at 0x801B08F8 of the $s1 the `+=` above left). The
 *        macro gives all of it: the argument is expanded three times, the
 *        address is forced into a register once per statement, cse folds
 *        the load (it knows what the register holds) and cannot fold the
 *        store, which stands behind the join of the MAX's two arms. The
 *        members written out reach y and z by their own addresses (1999 of
 *        2038 instructions the ROM's); the scale held in a variable is one
 *        division (1982); a pointer local is one register for everything
 *        (1986); inline functions taking the vector, 1978.
 *      . VCOPY, VSCALE and the address handed to func_801499A0 in the hands'
 *        loop all take &unk058[i + 1].unk00: the address of an element is
 *        pointer arithmetic, where the front end multiplies the index and
 *        its constant term apart, so the ROM scales i there (0x801B00D4..DC,
 *        offsets 0x7C..0x84) while the radius, a member read directly,
 *        scales i + 1 (0x801B0094..A4, offsets 0x70 and 0x74). With the copy
 *        a plain assignment 2030 of 2038; with the scaling written on the
 *        members 2029.
 *      . VADD into the hand's position forms that address once and stores
 *        0 / 4 / 8 off it (0x801B01EC..0x801B0214); the members written out
 *        index each store separately (2042 instructions for 2038).
 *    VEC_LEN on either side of the clamp is a choice (the sums written out
 *    are byte-identical); it is the spelling src/code_8011C7F0.c uses for
 *    the same vector.
 *  - `lim` is a variable: the ROM loads the 0.6f once (0x801B08E8) and
 *    divides by it at three places behind joins, where cse cannot carry a
 *    constant. As a literal it is loaded three times and the pool has two
 *    more entries (2042 instructions).
 *  - the trail's index is a local of its own (`n`), not the loop counter:
 *    the ROM keeps n * 0xE4 in $s3 across four calls and the clamped index
 *    itself in a scratch register.
 *  - `unkD4->unk18.i = unkD4->unk1C = 0` is one chain: the pointer is loaded
 *    once (0x801AF770); as two statements it is reloaded behind the first
 *    store.
 *  - unk15C is `MAX(0.01, ...)` assigned straight to the member and passed
 *    on from it: one store, in the call's delay slot, of the argument
 *    register (sw $a2,0($a3) at 0x801AF9BC).
 *  - ActCol's eight spheres are one array at +0x58 (`unk058[i + 1]` above
 *    needs the index to count from the first).
 *  - func_80147000's argument at 0x801B0C08 is converted float to UNSIGNED
 *    (the 2^31 compare). It is a cast here; the parameter being unsigned
 *    would do the same.
 *  - the frame has 0x40 bytes between `w` and the saved registers that no
 *    instruction touches; the locals below give the ROM's frame (0xB0) as
 *    they are, so nothing is declared for them.
 *  - THE ASSEMBLER: the three `mul.d / j / nop / nop / mul.d` at 0x801B0924,
 *    0x801B0970 and 0x801B09BC are tools/fixup_asm.py's rule for a multiply
 *    behind a multiply hoisted out of a `j`'s slot (three of the ten sites
 *    in the ROM). */
void func_801AEE04(void) {
    Vec3f v;
    Vec3f w;
    Pcl *p;
    s32 i;
    s32 n;
    f32 f;

    if (D_801F1A90 != D_801F1A94) {
        D_801F1A90 += (D_801F1A94 - D_801F1A90) / 4.0f;
    }
    if (D_80297BEC & 0x10) {
        D_801F1AA4 = 8;
    } else {
        D_801F1AA4 = -1;
    }
    if (D_8029F468.unk162 != 0) {
        D_8029F468.unk162--;
        if (D_8029F468.unk00 == 0) {
            v.x = 0.0f;
            v.y = -1.0f;
            v.z = 0.0f;
            n = MAX(D_8029F468.unk161 - 1, 0);
            func_801499A0(&v, &v, &D_8029F5D8[n].unk9C);
            v.x *= 4.0f;
            v.y *= 4.0f;
            v.z *= 4.0f;
            v.x += (f32)(func_80147000(0x65) - 0x32) / 50.0;
            v.y += (f32)(func_80147000(0x65) - 0x32) / 50.0;
            v.z += (f32)(func_80147000(0x65) - 0x32) / 50.0;
            func_80148CC8(&w, &D_8029F5D8[n].unk34, &v, D_8029F978.unk30 / sqrtf(v.x * v.x + v.y * v.y + v.z * v.z));
            p = func_801B66D4(0x10, &w, &v, 0, 0);
            if (p != NULL) {
                p->unkE8.unk20 = p->unkE8.unk24.unk06 = D_8029F468.unk162 * 3 + 0x3C;
                p->unkE8.unk24.unk07 = 0;
            }
            func_80148D0C(&D_8029F978.unk58, &v, -0.05f);
            if (D_8029F978.unkD0->unk30 != 0.0f && D_802004E0 % 3 == 0 && func_80147000(10) < 7) {
                func_80149568(&v);
                func_801B10B8(&D_8029F978, &v, (f32)func_80147000(7) * 0.01 + 0.07, D_8029F978.unkD0->unk30);
            }
            D_8029F468.unk124[1].unk04 = D_8029F468.unk162 * 3;
            D_8029F468.unk124[1].unk10 = D_8029F468.unk162 + 0xA0;
        } else {
            D_8029F468.unk124[1].unk04 = D_8029F468.unk162 * 1.6 + 80.0;
            D_8029F468.unk124[1].unk10 = (D_8029F468.unk162 >> 1) + 0xC8;
        }
        func_80178760(&D_8029F468.unk124[1]);
    } else if (D_8029F468.unk124[1].handle != 0) {
        func_80178704(&D_8029F468.unk124[1]);
    }
    if (D_8029F978.unkD8->unk188 != 0 && D_8029F978.unkD8->unk054[0] != 0) {
        D_8029F468.unk124[0].unk04 = CLAMP((D_8029F978.unk74 - D_801ED680) * 5.0f, 0, 100);
        if (D_8029F468.unk124[0].unk04 > 0) {
            D_8029F468.unk124[0].unk04 = MIN(D_8029F468.unk124[0].unk04 * D_801F1AB8[D_8029F468.unk1F] / 256, 100);
        }
        D_8029F468.unk124[0].unk10 = CLAMP(D_801F1AA8[D_8029F468.unk1F] + D_8029F978.unk74 * 30.0f, 0, 254);
        if (D_8029F468.unk124[0].handle == 0) {
            func_801785E0(&D_8029F468.unk124[0], 0x67, D_8029F468.unk124[0].unk04, &D_8029F978.unk34, D_8029F468.unk124[0].unk10);
        } else {
            func_80178760(&D_8029F468.unk124[0]);
        }
    } else if (D_8029F468.unk124[0].handle != 0) {
        D_8029F468.unk124[0].unk04 -= 0x1E;
        if (D_8029F468.unk124[0].unk04 <= 0) {
            func_80178704(&D_8029F468.unk124[0]);
        } else {
            func_80178760(&D_8029F468.unk124[0]);
        }
    }
    if (D_8029F468.unk160 != 0) {
        if (D_8029F468.unk160 > 0) {
            v.x = 0.0f;
            v.y = func_80149724(5.0f, 0.0f, D_802004E0) * 5.0f;
            v.z = D_8029F978.unk30 + 4.0f;
            func_801490AC(&v, &v, D_802004E0 / D_801F1AD4);
            v.x += D_8029F978.unk34.x;
            v.y += D_8029F978.unk34.y;
            v.z += D_8029F978.unk34.z;
            w.x = 0.0f;
            w.y = 5.0f;
            w.z = 0.0f;
            p = func_801B66D4(0x15, &v, &w, 0, 0);
            if (p != NULL) {
                p->unkE8.unk34 = 0x14;
                p->unkE8.unk24.unk0E = 0x14;
                p->unkE6 = 0x14;
                p->act.unk24 = 0x14;
                p->unkE8.unk1D = func_80149724(D_801F1AD8[0], D_802004E0, 0) * 26.0f + 230.0f;
                p->unkE8.unk1E = func_80149724(D_801F1AD8[1], D_802004E0, 0) * 26.0f + 230.0f;
                p->unkE8.unk1F = func_80149724(D_801F1AD8[2], D_802004E0, 0) * 26.0f + 230.0f;
                p->act.unk28 &= ~0x800000;
                p->act.unk70 = p->act.unkD0->unk18 = 0.8f;
                p->unkE8.unk24.unk07 = 0;
                p->unkE8.unk21 |= 1;
            }
        }
        if (D_8029F468.unk160 < 0) {
            D_8029F468.unk160++;
        }
    }
    if (D_801E7530[0].unk01 == 0x1C) {
        D_801F1AC8 = 0.2f;
    } else {
        D_801F1AC8 = 0.05f;
    }
    if (D_8029F468.unk15C == 0.0f && D_8029F468.unk11C <= D_801F1AD0) {
        func_801B39DC(D_8029F468.unk1F, D_8029F468.unk120, D_8029F468.unk11C / D_801F1AD0);
    }
    D_8029F468.unk11C++;
    if (D_801EFCFC != 0) {
        D_8029F978.unk28 &= ~0x19;
        if (D_801EFCF8 == 0) {
            D_8029F978.unk34 = D_801EFCCC;
            D_8029F978.unkD4->unk18.i = D_8029F978.unkD4->unk1C = 0;
            return;
        }
    }
    if (D_801F1AD0 < D_8029F468.unk11C && !(D_80297BEC & 0x80) && D_8029F468.unk160 == 0 && D_8029F468.unk1F != 6 &&
        D_8029F978.unkD8->unk000[0] != NULL &&
        (D_8029F978.unkD8->unk000[0]->unk74 == 10 || D_8029F978.unkD8->unk000[0]->unk74 == 11) &&
        sqrtf(D_8029F978.unk58.x * D_8029F978.unk58.x + D_8029F978.unk58.z * D_8029F978.unk58.z) > 3.0f) {
        if (D_8029F468.unk15C == 0.0f) {
            func_8018C700(0xB, 1);
        } else {
            D_8029F978.unkD8->unk058[0].unk1C =
                MIN(D_8029F978.unkD8->unk058[0].unk1C + D_801F1AC8, (D_801E7530[0].unk01 == 0x1C) ? 40.0f : 18.0f);
        }
    }
    if (D_8029F468.unk15C != 0.0f) {
        D_8029F468.unk15C =
            MAX(0.01, (D_8029F978.unkD8->unk058[0].unk18 - D_801ED938[D_8029F468.unk1F].unk00) / D_801F1ACC);
        func_801B39DC(5, D_8029F468.unk1F, D_8029F468.unk15C);
        D_8029F978.unkD0->unk00 = (D_8029F978.unkD8->unk058[0].unk18 - 9.0) * 10.0 / 18.0 + 10.0;
        D_8029F978.unkD0->unk04 = 4.5 / D_8029F978.unkD8->unk058[0].unk18;
        if (D_801E7530[0].unk01 != 0x1C || (D_802902D8.unk34.z < -42.0f && D_8029F978.unk34.z < -42.0f)) {
            if ((D_8029F468.unk10C & 8) ||
                (D_8029F978.unkD8->unk000[0] != NULL &&
                 sqrtf(D_8029F978.unk64.x * D_8029F978.unk64.x + D_8029F978.unk64.y * D_8029F978.unk64.y +
                       D_8029F978.unk64.z * D_8029F978.unk64.z) > 10.0f)) {
                func_801B3EF4(1.0f, 3.0f, 1.5f);
            }
        } else {
            if (D_8029F468.unk10C & 8) {
                func_801B3EF4(1.0f, 3.0f, 1.5f);
            }
            if (D_8029F978.unkD8->unk000[0] != NULL) {
                if (sqrtf(D_8029F978.unk64.x * D_8029F978.unk64.x + D_8029F978.unk64.y * D_8029F978.unk64.y +
                          D_8029F978.unk64.z * D_8029F978.unk64.z) > 5.0f &&
                    D_8029F978.unkD8->unk000[0]->n.y < 0.5) {
                    func_80178134(0xC6, &D_8029F978.unk34, 100, 0x80);
                    func_801B362C(&D_8029F978, D_8029F460, 8, 5.0f);
                    func_8018D39C(0xB);
                    D_8029F978.unk34 = D_802902D8.unk34;
                    D_8029F978.unk58.x = D_8029F978.unk58.y = D_8029F978.unk58.z = 0.0f;
                    D_8029F978.unk34 = D_802902D8.unk34;
                    D_8029F978.unk34.y += 100.0f;
                    func_801B760C(&D_8029F978.unk34);
                }
            }
        }
    }
    if ((D_802902D8.unkD4->unk04 == 3 || D_802902D8.unkD4->unk04 == 0x14) && D_801FAA90[D_80202218].unk004 == 0.0f) {
        D_8029F978.unk70 = MAX(0.0f, 1.0f - (1.0f - D_8029F978.unkD0->unk18) * 4.0f);
    } else {
        D_8029F978.unk70 = D_8029F978.unkD0->unk18;
    }
    if (D_8029F468.unk16 != 0) {
        D_8029F468.unk16--;
        if (D_8029F468.unk16 == 0) {
            D_8029F978.unk2C = NULL;
        }
    }
    if (D_8029F468.unk1F == 6 && D_8029F468.unk00 == 0) {
        D_8029F978.unk26 = func_80149724(5.0f, 0.0f, D_802004E0) * 30.0f + 110.0f;
        D_8029F978.unkCC->unk0C = D_8029F978.unkCC->unk0D = (f32)D_8029F978.unk26 * 1.8;
        if (D_8029F468.unk00 == 0 && D_802004E0 % 3 == 0) {
            v.x = D_8029F978.unk34.x + func_80147000(0xF) - 7.0f;
            v.y = D_8029F978.unk34.y + func_80147000(0xF) - 7.0f;
            v.z = D_8029F978.unk34.z + func_80147000(0xF) - 7.0f;
            func_80149318(&w, &D_8029F978.unk58);
            w.y = D_8029F978.unk58.y + D_801ED680;
            func_801B66D4(10, &v, &w, 0, 0);
        }
    }
    if (D_8029F468.unk104 != 0) {
        if (D_8029F468.unk104 < 0x28) {
            D_8029F468.unk108 = MAX(0, D_8029F468.unk108 - 0.025);
        } else {
            D_8029F468.unk108 = MIN(D_8029F468.unk108 + 0.05, 1.0);
        }
        for (i = 0; i < 3; i++) {
            D_8029F978.unkD8->unk058[i + 1].unk18 =
                (D_8029F978.unkD8->unk058[i + 1].unk1C + func_80149724(i / 2 + 3, i, D_802004E0) * 1.2) *
                D_8029F978.unkBC.x * D_8029F468.unk108 / 0.05;
            VCOPY(&D_8029F978.unkD8->unk058[i + 1].unk00, &D_80297940[i].unk58);
            VSCALE(&D_8029F978.unkD8->unk058[i + 1].unk00, D_8029F978.unkBC.x * D_8029F468.unk108 * 1.2 / 0.05);
            func_801499A0(&v, &D_8029F978.unkD8->unk058[i + 1].unk00, &D_8029F978.unk9C);
            VADD(&D_80297940[i].unk34, &D_8029F978.unk34, &v);
            D_80297940[i].unk9C = D_8029F978.unk9C;
            D_80297940[i].unkBC.x = D_80297940[i].unkBC.y = D_80297940[i].unkBC.z =
                D_8029F978.unkD8->unk058[i + 1].unk18 * 0.05 / 9.0;
        }
        D_8029F468.unk104--;
        if (D_8029F468.unk104 == 0) {
            *D_8029F438 = (s32)D_8029F440[D_8029F468.unk1F]->cells;
            *D_8029F96C = (s32)D_8029F440[D_8029F468.unk1F]->unk20;
            *D_8029F45C = (s32)D_8029F440[D_8029F468.unk1F]->cells;
            *D_8029FA5C = (s32)D_8029F440[D_8029F468.unk1F]->unk20;
            *D_8029F968 = (s32)D_8029F440[D_8029F468.unk1F]->cells;
            *D_8029F5D0 = (s32)D_8029F440[D_8029F468.unk1F]->unk20;
            D_8029F978.unkD8->unk18B = 1;
            for (i = 0; i < 3; i++) {
                func_8015CB44(&D_80297940[i]);
            }
        }
    }
    if (D_8029F468.unk020.unkC8 != NULL) {
        if (D_8029F468.unk020.unk20 - 1000 == 0xE) {
            v.x = D_802902D8.unk30 + 5.0f;
        } else {
            v.x = D_8029F978.unk30 + 6.0f;
        }
        v.y = func_80149724(D_801F1AE4, 0.0f, D_802004E0) * 4.0f;
        v.z = 0.0f;
        func_801490AC(&v, &v, -D_8029F468.unk020.unk78.y);
        if (D_8029F468.unk020.unk20 - 1000 == 0xE && D_8029F978.unk30 <= 0.1) {
            D_8029F468.unk020.unk34.x = D_802902D8.unk34.x + v.x;
            D_8029F468.unk020.unk34.y = D_802902D8.unk34.y + v.y;
            D_8029F468.unk020.unk34.z = D_802902D8.unk34.z + v.z;
        } else {
            D_8029F468.unk020.unk34.x = D_8029F978.unk34.x + v.x;
            D_8029F468.unk020.unk34.y = D_8029F978.unk34.y + v.y;
            D_8029F468.unk020.unk34.z = D_8029F978.unk34.z + v.z;
        }
        D_8029F468.unk020.unk78.y = func_801496C8(D_8029F468.unk020.unk78.y + 0.3);
        func_8015C350(&D_8029F468.unk020.unk9C, &D_8029F468.unk020.unk78.x);
        if (D_8028F1FC[D_8029F468.unk020.unk20] < 0x1E) {
            D_8029F468.unk020.unkBC.x -= 0.01;
            D_8029F468.unk020.unkBC.y -= 0.01;
            D_8029F468.unk020.unkBC.z -= 0.01;
        }
        if (D_8028F1FC[D_8029F468.unk020.unk20] >= 0x10 && !(D_802004E0 & 1)) {
            v.x = v.z = 0.0f;
            v.y = 5.0f;
            func_801AE2E8(6, &D_8029F468.unk020.unk34, &v, D_8029F468.unk020.unk20 - 1000);
        }
    }
    if (D_8029F978.unkD4->unk0C == NULL) {
        if (D_80297BEC & 0x80) {
            D_8029F978.unkBC.x = D_8029F978.unkBC.y = D_8029F978.unkBC.z =
                D_8029F978.unkD8->unk058[0].unk18 * D_801EFDE8[D_801F21A0].x / D_801ED938[D_801F21A0].unk00;
            if (D_8028FBD8.unk508->unk54->unk02 <= 0) {
                D_8029F978.unkD8->unk058[0].unk1C = D_801ED938[D_801F21A0].unk00;
            }
        } else {
            if ((D_80297BEC & 0x200) && D_8028FBD8.unk508->unk54->unk02 <= 0 && D_80290188[19] == 0) {
                D_8029F978.unkD8->unk058[0].unk1C = 20.0f;
            }
            D_8029F978.unkBC.x = D_8029F978.unkBC.y = D_8029F978.unkBC.z = D_8029F978.unkD8->unk058[0].unk18 * 0.05 / 9.0;
        }
    }
    D_8029F978.unkCC->unk08 = D_8029F978.unkD8->unk058[0].unk18 * 0.85;
    if (D_8029F468.unk1A > 0) {
        if (D_8029F468.unk1A >= 0x32) {
            f32 spd;
            f32 lim;

            func_801963AC();
            D_8029F978.unk28 &= ~1;
            v.x = D_802902D8.unk34.x - D_8029F978.unk34.x;
            v.y = D_802902D8.unk34.y - D_8029F978.unk34.y;
            v.z = D_802902D8.unk34.z - D_8029F978.unk34.z;
            func_80149568(&v);
            v.x *= 1.5;
            v.y *= 1.5;
            v.z *= 1.5;
            D_8029F978.unk58.x += v.x;
            D_8029F978.unk58.y += v.y;
            D_8029F978.unk58.z += v.z;
            spd = VEC_LEN(&D_8029F978.unk58);
            lim = 0.6f;
            if (spd > lim) {
                VSCALE(&D_8029F978.unk58, MAX(0.9, lim / spd));
            }
            D_8029F978.unk74 = VEC_LEN(&D_8029F978.unk58);
        } else {
            D_8029F468.unk1A++;
        }
    }
    if (D_8029F468.unk1E == 2) {
        if (D_8028FBD8.unk1E == 0 && D_801EC740 != 2) {
            if (D_802902D8.unkD4->unk04 != 0x2A) {
                func_80167604(0x2A);
            } else {
                func_8014B7F0(D_8028FBD8.unk568[1], &D_801EFD64[1], 0);
                D_8028FBD8.unk564 = 0;
            }
        }
        D_802902D8.unk58.y -= D_801ED680;
        if (D_8029F468.unk00 <= 0) {
            return;
        }
        D_8029F978.unk28 &= ~9;
        if (D_8029F978.unkD0->unk30 != 0.0f) {
            p = func_801B66D4(0x10, &D_8029F978.unk34, &D_8029F978.unk58, 0, 0);
            if (p != NULL) {
                p->unkE8.unk24.unk07 = 0;
                func_801492D4(&p->act.unk58);
            }
            if ((D_8029F468.unk00 & 3) == 0) {
                v.x = func_80147000(10) - 5;
                v.y = func_80147000(10) - 5;
                v.z = func_80147000(10) - 5;
                func_80149568(&v);
                func_801B10B8(&D_8029F978, &v, (f32)(func_80147000(4) + 4) / 10.0, 10.0f);
                f = (0x50 - D_8029F468.unk00) * 10;
                v.x = (func_80147000((u32)f) - f / 2.0f) / 15.0f;
                v.z = (func_80147000((u32)f) - f / 2.0f) / 15.0f;
                v.y = func_80147000((u32)f) / 50.0f;
                D_8029F978.unk58 = v;
            }
        } else {
            D_8029F978.unk34 = D_8029F978.unk40;
        }
    }
    if (D_8029F468.unk00 > 0) {
        D_8029F468.unk00--;
        if (D_8029F468.unk00 == 0) {
            func_8017479C();
        }
    }
}

