/*
 * func_801AEE04 (src/code_801AE510.c) -- the ball's frame: sounds, the fire
 * and bowling trails, growth, the hands' spheres, the carried power-up, the
 * pull back to the player, and the pop.
 *
 * SCORE: 1996/2038 LCS under try_match (-O2 -G0), built 2034 instructions for
 * 2038; with the pending assembler rule notes/fixup_asm-mul-behind-hoisted-j.patch
 * (integration branch; not in tools/fixup_asm.py) applied to a scratch copy
 * of the tool, 1999/2038 and 2037 built: three of the missing words are that
 * rule's second nop at 0x801B0930, 0x801B097C and 0x801B09C8 (`mul.d / j /
 * nop / nop / mul.d`, three of the ten sites ROM-wide). The object is
 * byte-identical at -O3 with its `inline` keywords deleted, and this body
 * scores the same at -O3. Everything outside ONE block is the ROM's, word for word (ldiff over
 * the whole function shows no other difference). The block is the speed
 * clamp at 0x801B08E4..0x801B09D4 (42 words).
 *
 * HOW TO SCORE IT. The body is written against:
 *  - src/code_801AE510.c's head (everything above the #ident pair), with its
 *    ActCol given the full sphere array (`Hit unk058[8]` at +0x58 in place of
 *    unk058 pad / unk070 / unk074 / unk078 / unk07C[7]) and
 *    `#define LOCAL_PROTOTYPE_func_801AE2E8` ahead of the includes;
 *  - a copy of include/structs.h in which Unk164 has `f32 unk108;` (it is
 *    `u8 unk108[4]`) and `s32 unk11C; s32 unk120;` (it is `u8 unk11C[8]`).
 *    These are the member spellings notes/reconcile/BLOCKERS.md asks for at
 *    0x8029F570, 0x8029F584 and 0x8029F588; they are NOT in the tree yet.
 *    unk108 is read as a float here (lwc1 4($v1) at 0x801AFFA0) and
 *    func_801AEB0C stores an integer zero in it.
 * Prepend that head, put the patched structs.h beside the file, and run
 * tools/try_match.sh.
 *
 * ---------------------------------------------------------------------------
 * THE REMAINING DIFF (0x801B08E4..0x801B09D4), exactly:
 *
 *   ROM, per component (y shown, 0x801B0938..0x801B0998):
 *       div.s  $f0,$f8,$f6            0.6f / speed; 0.6f stays in $f8, speed in $f6
 *       lwc1   $f5/$f4, 0.9
 *       lwc1   $f2, %lo(D_8029F9D4)   the component, ABSOLUTE
 *       cvt.d.s $f0,$f0 / c.lt.d $f0,$f4
 *       la     $v0, D_8029F9D0        the address of the WHOLE velocity
 *       bc1f / cvt.d.s $f2,$f2 / mul.d $f2,$f2,$f4 | mul.d $f2,$f2,$f0
 *       cvt.s.d $f2,$f2 / swc1 $f2,4($v0)       stored at base + 4
 *   here:
 *       la $v1, D_8029F9D4 / lwc1 $f2,0($v1) ... swc1 $f0,0($v1)
 *       (the member's own address, shared by the load and the store), the
 *       0.9 in $f6, the product in a register of its own, 0.6f in $f12 and
 *       the speed copied to $f8 (`mov.s $f8,$f6`).
 *
 *   Two things, and the second follows from the first:
 *   (1) The ROM's three stores go through a register that holds
 *       &D_8029F978.unk58 -- $s1 for x (formed BEFORE the sqrtf NaN call, in
 *       the bc1t's slot at 0x801B08D4, as $s0 + 0x30), a fresh `la $v0` for
 *       y and for z -- while the three loads are symbolic. `unk58.y *= ...`
 *       and `unk58.y = unk58.y * ...` both stabilise the MEMBER's address and
 *       use it for load and store (measured: 1996 both). A pointer local
 *       `Vec3f *vel = &D_8029F978.unk58` keeps one register for all three
 *       stores and the loads (1986); three inline helpers taking the vector
 *       are worse (1978). What gives "load folded, store through a base
 *       register rebuilt per statement" was not found.
 *   (2) Because the stores here use member addresses, local-alloc has one
 *       more block-local pseudo per statement and takes $f6; the two values
 *       that cross the joins (speed, and 0.6f) are then pushed to $f8/$f12.
 *       In the ROM the block-locals fit in $f0/$f2/$f4 and the two globals
 *       get $f6/$f8.
 *   That 0.6f is a VARIABLE is settled: the ROM loads it once (0x801B08E8)
 *   and divides by it at three places behind if/else joins, where cse
 *   cannot carry a constant; written as a literal it is loaded three times
 *   and the pool grows by two entries (measured: 2038 instructions by
 *   coincidence, 2000 LCS, and the wrong pool).
 *
 * ---------------------------------------------------------------------------
 * WHAT THE ROM DECIDED ELSEWHERE (all in the body below):
 *
 *  - D_801F1AD8 is an array of three (the periods of the three colour
 *    channels): with three scalars the loads for the first call are
 *    scheduled above the four `sh` stores through the particle and the last
 *    store lands in the call's delay slot; as members of one array they
 *    stay behind the stores, as in the ROM (0x801AF4B8..0x801AF4E4).
 *  - D_80297BEC is u32 (as src/code_801BB710.c found).
 *  - the trail's index is a local of its own (`n`), not the loop counter:
 *    the ROM keeps n * 0xE4 in $s3 across four calls and the clamped index
 *    itself in a scratch register.
 *  - `unkD4->unk18.i = unkD4->unk1C = 0` is one chain: the pointer is loaded
 *    once (0x801AF770); as two statements it is reloaded behind the first
 *    store.
 *  - unk15C is `MAX(0.01, ...)` assigned straight to the member and passed
 *    on from it: one store, in the call's delay slot, of the argument
 *    register (`sw $a2,0($a3)` at 0x801AF9BC).
 *  - the hands' positions are written through a pointer to the hand's
 *    position (`d`): the ROM forms that address once (0x801B01EC) and stores
 *    0/4/8 off it. The spheres' radii index `unk058[i + 1]`, their positions
 *    `(&unk058[1])[i]`: the ROM scales i + 1 for the first (0x801B0094) and
 *    i for the second (0x801B00D8).
 *  - func_801AE2E8 is called with four arguments (0x801B061C), as in
 *    src/code_80165340.c; hence the unprototyped declaration.
 *  - func_80147000's argument at 0x801B0C08.. is converted float -> UNSIGNED
 *    (the 2^31 compare); written here as a cast, it more likely means the
 *    parameter is unsigned.
 *  - the frame has 0x40 bytes between `w` and the saved registers that no
 *    instruction touches; the body's locals give the ROM's frame as they
 *    are (0xB0), so nothing is declared for them.
 */

void func_801AE2E8();
void func_8017479C(void);
f32 sqrtf(f32 x);
void func_801B10B8(Actor *a, Vec3f *dir, f32 speed, f32 max);
#define CLAMP(x, lo, hi) MIN(MAX(lo, x), hi)
extern f32 D_801F1A94;
extern s16 D_801F1AA4;
extern s16 D_801F1AA8[];
extern s16 D_801F1AB8[];
extern f32 D_801F1AC8;
extern f32 D_801F1ACC;
extern f32 D_801F1AD0;
extern f32 D_801F1AD4;
extern f32 D_801F1AD8[3];
extern s32 D_801F1AE4;
extern Vec3f D_801EFCCC;
extern s32 D_8028F1FC[];
extern u8 D_801F21A0;
extern Vec3f D_801EFDE8[];
extern u32 D_80297BEC;
struct PlatRest {
    /* 0x00 */ u8  pad00[2];
    /* 0x02 */ s16 unk02;
};

void func_801AEE04(void) {
    Vec3f v;
    Vec3f w;
    Pcl *p;
    s32 i;
    s32 n;
    Vec3f *d;
    f32 f;
    f32 len;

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
            (&D_8029F978.unkD8->unk058[1])[i].unk00 = D_80297940[i].unk58;
            (&D_8029F978.unkD8->unk058[1])[i].unk00.x *= D_8029F978.unkBC.x * D_8029F468.unk108 * 1.2 / 0.05;
            (&D_8029F978.unkD8->unk058[1])[i].unk00.y *= D_8029F978.unkBC.x * D_8029F468.unk108 * 1.2 / 0.05;
            (&D_8029F978.unkD8->unk058[1])[i].unk00.z *= D_8029F978.unkBC.x * D_8029F468.unk108 * 1.2 / 0.05;
            func_801499A0(&v, &(&D_8029F978.unkD8->unk058[1])[i].unk00, &D_8029F978.unk9C);
            d = &D_80297940[i].unk34;
            d->x = D_8029F978.unk34.x + v.x;
            d->y = D_8029F978.unk34.y + v.y;
            d->z = D_8029F978.unk34.z + v.z;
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
            spd = sqrtf(D_8029F978.unk58.x * D_8029F978.unk58.x + D_8029F978.unk58.y * D_8029F978.unk58.y +
                        D_8029F978.unk58.z * D_8029F978.unk58.z);
            lim = 0.6f;
            if (spd > lim) {
                D_8029F978.unk58.x *= MAX(0.9, lim / spd);
                D_8029F978.unk58.y *= MAX(0.9, lim / spd);
                D_8029F978.unk58.z *= MAX(0.9, lim / spd);
            }
            D_8029F978.unk74 = sqrtf(D_8029F978.unk58.x * D_8029F978.unk58.x + D_8029F978.unk58.y * D_8029F978.unk58.y +
                                     D_8029F978.unk58.z * D_8029F978.unk58.z);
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
