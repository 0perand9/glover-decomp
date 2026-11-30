/* func_80162FF8 -- src/code_80162BE0.c, the camera's per-frame update.
 * 1266 of 1292 words in place; the build is the ROM's length (1292) and its
 * pool is byte-identical to the ROM's 0x801074FC..0x80107678.
 *
 * Measured standalone with notes/code_8010E0D0/cc.sh (cc1-sn0001 -O2 -G0,
 * fixup_asm, as -O1) and a comparison that resolves relocations as
 * notes/code_8010E0D0/rcmp.py does and compares branch offsets in full.  NOT
 * linked: the function is a pragma in the tree.
 *
 * THE 26 ROWS THAT DIFFER are register names only, at three sites.  Left
 * column the ROM, right column this file:
 *
 *   8016325C c.lt.s      $f20, $f0                    | c.lt.s      $f20, $f4
 *   8016326C neg.s       $f0, $f0                     | neg.s       $f0, $f4
 *   801633C0 lw          $s0, 0x4($v0)                | lw          $s2, 0x4($v0)
 *   801633C4 beqz        $s0, . + 4 + (0x44 << 2)     | beqz        $s2, . + 4 + (0x44 << 2)
 *   801633D8 addiu       $s2, $sp, 0x30               | addiu       $s1, $sp, 0x30
 *   80163414 addu        $a0, $s2, $zero              | addu        $a0, $s1, $zero
 *   80163418 lui         $s1, 0x8029                  | lui         $s0, 0x8029
 *   8016341C addiu       $s1, $s1, -0x6EC             | addiu       $s0, $s0, -0x6EC
 *   80163420 addu        $a1, $s1, $zero              | addu        $a1, $s0, $zero
 *   8016342C lwc1        $f2, 0x0($s0)                | lwc1        $f2, 0x0($s2)
 *   8016343C lwc1        $f2, 0x4($s0)                | lwc1        $f2, 0x4($s2)
 *   8016344C lwc1        $f4, 0x8($s0)                | lwc1        $f4, 0x8($s2)
 *   80163458 addu        $a0, $s2, $zero              | addu        $a0, $s1, $zero
 *   8016345C addu        $a1, $s1, $zero              | addu        $a1, $s0, $zero
 *   801637EC lwc1        $f2, -0x6E4($at)             | lwc1        $f6, -0x6E4($at)
 *   801637F4 lwc1        $f4, -0x6E8($at)             | lwc1        $f2, -0x6E8($at)
 *   801637F8 sub.s       $f14, $f14, $f2              | sub.s       $f14, $f14, $f6
 *   80163808 lwc1        $f6, -0x4E8($at)             | lwc1        $f4, -0x4E8($at)
 *   8016380C sub.s       $f0, $f0, $f4                | sub.s       $f0, $f0, $f2
 *   80163814 swc1        $f6, -0x4E0($at)             | swc1        $f4, -0x4E0($at)
 *   8016384C mov.s       $f6, $f0                     | mov.s       $f4, $f0
 *   80163850 cvt.d.s     $f4, $f6                     | cvt.d.s     $f6, $f4
 *   80163854 c.lt.d      $f2, $f4                     | c.lt.d      $f2, $f6
 *   8016386C mul.s       $f2, $f6, $f0                | mul.s       $f2, $f4, $f0
 *   801638DC c.lt.d      $f4, $f0                     | c.lt.d      $f6, $f0
 *   801638F4 neg.s       $f2, $f6                     | neg.s       $f2, $f4
 *
 * Site 1, 0x8016325C (2 rows).  The ROM tests and negates the turn in $f0,
 *   the register func_801494CC returned it in, and keeps a copy in $f4 for
 *   the store and the `* 5.0`.  Here the absolute value is taken from the
 *   copy.  Ruled out, all the same two rows: `sp20.z = f(); ABS(sp20.z)`,
 *   `a = sp20.z = f()`, `sp20.z = a = f()`, `a = f(); sp20.z = a; ABS(sp20.z)`.
 *
 * Site 2, 0x801633C0..0x8016345C (13 rows).  One fact: the ROM has the
 *   normal pointer in $s0, &D_8028F8E0.unk34 in $s1 and &sp30 in $s2; here
 *   they are $s2, $s0, $s1.  The -da dumps say why: here the two addresses
 *   are block-local quantities (.lreg: "Register 252 in 17", "253 in 16") and
 *   local-alloc hands them $s0/$s1 before global-alloc places the pointer,
 *   which is one pseudo from its NULL test to its last read ("Register 236
 *   used 5 times across 33 insns; crosses 1 call").  The ROM's assignment is
 *   what local-alloc gives if the pointer is ALSO a quantity of that block,
 *   i.e. a second pseudo copied from the tested value after the
 *   `unk044 >= 2` branch, with the tested value taking $s0 by copy
 *   preference.  cse merges such a copy into the tested pseudo
 *   (make_regs_eqv keeps the older register canonical unless the newer one
 *   outlives the extended basic block), so no spelling found so far leaves
 *   it standing.  Ruled out: the assignment inside the `&&` (this file had
 *   it first), the assignment as the first statement of the inner block
 *   (identical code), and one `Vec3f *` variable shared with the pointer `e`
 *   below (1257 and 1249 in place; the pointer becomes global and worse).
 *
 * Site 3, 0x801637EC..0x801638F4 (11 rows).  The turn back to unk150: the
 *   ROM has the angle in $f6 and its double in $f4, here $f4 and $f6, and
 *   the three loads ahead of the call rotate with them.  `a = a * 3.0f`
 *   before the clamp was ruled out (the product is in $f2 in the ROM, a
 *   value of its own); with the product inside the MIN this is what is left.
 *   Elsewhere in the function the ROM has its angles in $f4 (0x80163258,
 *   0x80163C98, 0x8016402C), so by the one-variable-one-register rule the
 *   value at this site is not the same variable as those.  Not yet tried:
 *   a variable of its own for this site.
 *
 * WHAT THE ROM DECIDED, measured on the way here:
 *  - The eye's position is read through a pointer from 0x801635E8 to
 *    0x801637D8: x is `0($s0)` at 0x801635F0, 0x80163680, 0x80163768,
 *    0x80163794 and 0x801637D8, y and z are absolute at every one of those
 *    sites.  Direct members (`D_8028F8E0.unk34.y`) give 0x4($s0)/0x8($s0)
 *    and a build 11 words short (1281): cse1 keeps the address pseudos of
 *    .y and .z alive across the block and cse2 then finds a register for
 *    them.  `e = &D_8028F8E0.unk34; e->x, e->y, e->z` gives the ROM's.
 *    After func_80164428 the ROM reads x absolute (0x80163B90) and $s0 is
 *    &unk1A8, so the pointer is dead by then.  WHERE the pointer comes from
 *    (a block-local, a macro, an inline) is not settled; func_8014CF98 in
 *    src/code_8014A5C0.c needs the same for the same member.
 *  - The two clamps of unk000 are `MIN(difference, lim)` with the difference
 *    written in place; held in a float local it lands in $f22.
 *  - The first distance (`d`) is a variable of its own: sharing `spd` puts
 *    it in $f22 and the zero in $f20, the ROM has $f20 and $f22.
 *  - In the last arm the negated angle is `-a` in place, not `a = -a`
 *    (0x8016403C is `neg.s $f2,$f4`).
 *  - Pool: every double is the nine-digit pi family or a short decimal; all
 *    63 literals compare equal with the spellings below.
 *
 * A LINE OF notes/func_8016A058/addrscan.py's OUTPUT THAT IS WRONG:
 *   "801642FC lwc1 -0x68($v1)  base 8028FB24 -> 8028FABC" (and the two
 *   stores at 0x80164314 / 0x8016434C).  $v1 is &D_8028FB90 at 0x801642FC:
 *   the `addiu $v1,$v1,-0x6C` at 0x80164258 is in the delay slot of a branch
 *   on the OTHER arm (the bc1f at 0x80164220 has already left).  The access
 *   is 0x8028FB28 (unk160).  Nothing in this function touches 0x8028FABC.
 *
 * NOT EXPLAINED: the frame has eight bytes at 0x50..0x57($sp) that no
 * instruction touches (four Vec3f at 0x10..0x4F, saved registers from 0x58).
 * This file reproduces the ROM's frame size without declaring anything for
 * them, so they are not a missing local.
 */
#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* As in src/code_80162BE0.c at 43eb614, with the four member types this
 * function shows (unk0F8 f32, unk164/unk168 s32, unk16C s16) and
 * ActCol.unk044 named. */
typedef struct Camera {
    /* 0x000 */ f32   unk000;
    /* 0x004 */ Actor unk004;
    /* 0x0E8 */ f32   unk0E8;
    /* 0x0EC */ f32   unk0EC;
    /* 0x0F0 */ f32   unk0F0;
    /* 0x0F4 */ f32   unk0F4;
    /* 0x0F8 */ f32   unk0F8;
    /* 0x0FC */ s32   unk0FC;
    /* 0x100 */ Vec3f *unk100;
    /* 0x104 */ Vec3f *unk104;
    /* 0x108 */ Vec3f *unk108;
    /* 0x10C */ Vec3f *unk10C;
    /* 0x110 */ Vec3f unk110;
    /* 0x11C */ s32   unk11C;
    /* 0x120 */ Vec3f unk120;
    /* 0x12C */ s32   unk12C;
    /* 0x130 */ s32   unk130;
    /* 0x134 */ Vec3f unk134;
    /* 0x140 */ Vec3f unk140;
    /* 0x14C */ s32   unk14C;
    /* 0x150 */ f32   unk150;
    /* 0x154 */ f32   unk154;
    /* 0x158 */ f32   unk158;
    /* 0x15C */ f32   unk15C;
    /* 0x160 */ f32   unk160;
    /* 0x164 */ s32   unk164;
    /* 0x168 */ s32   unk168;
    /* 0x16C */ s16   unk16C;
    /* 0x170 */ f32   unk170;
    /* 0x174 */ f32   unk174;
    /* 0x178 */ u8    unk178[0x10];
    /* 0x188 */ f32   unk188[4];
    /* 0x198 */ f32   unk198;
    /* 0x19C */ f32   unk19C;
    /* 0x1A0 */ s32   unk1A0;
    /* 0x1A4 */ s32   unk1A4;
    /* 0x1A8 */ s32   unk1A8;
    /* 0x1AC */ s32   unk1AC;
    /* 0x1B0 */ s32   unk1B0;
    /* 0x1B4 */ s32   unk1B4;
    /* 0x1B8 */ s32   unk1B8;
    /* 0x1BC */ f32   unk1BC;
    /* 0x1C0 */ f32   unk1C0;
    /* 0x1C4 */ f32   unk1C4;
    /* 0x1C8 */ s16   unk1C8;
    /* 0x1CC */ s32   unk1CC;
} Camera;

/* The two actor sub-objects this file writes to (tags from include/structs.h;
 * only the members this file touches are named). */
typedef struct ActBeh {                        /* Actor.unkD0 */
    /* 0x00 */ u8  pad00[8];
    /* 0x08 */ f32 unk08;
    /* 0x0C */ u8  pad0C[0xC];
    /* 0x18 */ f32 unk18;
    /* 0x1C */ f32 unk1C;
    /* 0x20 */ f32 unk20;
    /* 0x24 */ u8  unk24;
    /* 0x25 */ u8  pad25[3];
    /* 0x28 */ f32 unk28;
} Beh;

/* A surface an actor touches; it opens with the plane's normal (src/
 * code_80165340.c has the rest of it). */
typedef struct Plane {
    /* 0x00 */ Vec3f unk00;
} Plane;

typedef struct ActCol {                        /* Actor.unkD8 */
    /* 0x000 */ Plane *unk000[4];
    /* 0x010 */ u8  pad010[0x34];
    /* 0x044 */ s32 unk044;
    /* 0x048 */ u8  pad048[0x28];
    /* 0x070 */ f32 unk070;
    /* 0x074 */ f32 unk074;
    /* 0x078 */ u8  pad078[0x113];
    /* 0x18B */ u8  unk18B;
} Col;

#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif

extern s32    D_801EEB70;
extern s32    D_801EEB74;
extern s16    D_801EEB78;
extern f32    D_801EEB7C[];
extern Camera D_8028F9C8;
extern Actor  D_802902D8;

f32  sqrtf(f32);
f32  func_80147460(f32 y, f32 x);
void func_801364D0(void);
void func_80162D18(void);
void func_80173CE8(s16 arg0);

typedef struct Pad190 {
    /* 0x000 */ u8  pad000[4];
    /* 0x004 */ f32 unk004;
    /* 0x008 */ u8  pad008[0x1C];
    /* 0x024 */ u8  unk024;
    /* 0x025 */ u8  unk025;
    /* 0x026 */ u8  pad026[0x1D];
    /* 0x043 */ u8  unk043;
    /* 0x044 */ u8  pad044[0x26];
    /* 0x06A */ u8  unk06A;
    /* 0x06B */ u8  unk06B;
    /* 0x06C */ u8  pad06C[0x124];
} Pad190;
extern Pad190 D_801FAA90[];
extern u8     D_801EEBC8;
extern u8     D_801EEBC9;
extern Actor  D_8029F978;
f32  sinf(f32);
f32  cosf(f32);
void func_801492D4(Vec3f *v);
f32  func_8015B524(Vec3f *arg0, void **arg1, void **arg2, struct ActCol *arg3);
typedef struct ActShad {
    /* 0x00 */ f32 unk00;
    /* 0x04 */ Vec3f *unk04;
} Shad;
typedef struct ActStats {
    /* 0x00 */ u8  pad00[4];
    /* 0x04 */ s16 unk04;
} Stats;
extern u8  D_801EEBAC;
extern f32 D_801EEBB4;
extern f32 D_801EEBB8;
extern f32 D_801EEBBC;
extern f32 D_801EEBC0;
extern f32 D_801EEBC4;
extern f32 D_801EEC40;
extern s32 D_80290188[25];
void func_8016049C(Actor *arg0, f32 arg1, f32 arg2);
s32 func_80164428(void);
#define ABS(x) ((x) > 0 ? (x) : -(x))
#define cam D_8028F9C8
#define eye D_8028F8E0

void func_80162FF8(void) {
    Vec3f sp10;
    Vec3f sp20;
    Vec3f sp30;
    Vec3f sp40;
    Actor *who = &D_802902D8;
    Vec3f *n;
    Vec3f *e;
    f32 a;
    f32 d;
    f32 lim;
    f32 dist;
    f32 spd;

    if (D_801E7530[0].unk01 >= 0x2E) {
        return;
    }
    if (cam.unk1A4 != 1) {
        return;
    }
    if (cam.unk12C != 0) {
        cam.unk12C--;
        if (cam.unk12C == 0) {
            cam.unk1CC = 0;
            cam.unk100 = cam.unk104;
            cam.unk108 = cam.unk10C;
            cam.unk130 = cam.unk11C;
            eye.unk34 = cam.unk140;
            cam.unk004.unk34 = cam.unk110;
            cam.unk004.unk34.y = cam.unk0F0;
            if (cam.unk130 == 1) {
                cam.unk134 = cam.unk120;
            }
            if (cam.unk100 == &D_8029F978.unk34) {
                if (D_8029F978.unk2C != who) {
                    cam.unk100 = &who->unk34;
                    cam.unk108 = &who->unk58;
                }
            }
        }
    }
    if (D_801FAA90[D_80202218].unk043 != 0) {
        if (D_801EEBAC == 0) {
            D_801EEB78++;
            func_801793DC(0xDB, 100, 0x80, 100);
            if (D_801EEB78 >= 3) {
                D_801EEB78 = 0;
            }
        } else {
            func_801793DC(0x6F, 100, 0x80, 100);
        }
    }
    if (cam.unk16C != 0) {
        cam.unk16C--;
        sp20.x = sp20.y = sp20.z = 0.0f;
        a = func_801494CC(cam.unk170, eye.unk78[1]);
        sp20.z = a;
        if (ABS(a) < 0.05) {
            cam.unk16C = 0;
        }
        sp20.z *= 5.0;
        func_801490AC(&sp20, &sp20, func_801496C8(eye.unk78[1] - 1.570796327));
        eye.unk58.x += sp20.x;
        eye.unk58.y += sp20.y;
        eye.unk58.z += sp20.z;
    }
    if (D_802902D8.unkD4->unk04 == 3 || D_802902D8.unkD4->unk04 == 5 || D_802902D8.unkD4->unk04 == 0x14) {
        who = &D_8029F978;
    }
    if (cam.unk130 == 0 && cam.unk12C == 0 && cam.unk1A8 == 0) {
        if (cam.unk168 != 0 && D_80290188[8] == 0) {
            if (who->unkD8->unk000[0] != NULL && who->unkCC->unk04 != NULL) {
                if (who->unkD8->unk044 >= 2) {
                    n = who->unkCC->unk04;
                    sp40.x = sp40.z = 0.0f;
                    sp40.y = 1.0f;
                    sp30.x = who->unk34.x + sp40.x;
                    sp30.y = who->unk34.y + sp40.y;
                    sp30.z = who->unk34.z + sp40.z;
                    d = func_80148E48(&sp30, &eye.unk34);
                    sp30.x = n->x + who->unk34.x;
                    sp30.y = n->y + who->unk34.y;
                    sp30.z = n->z + who->unk34.z;
                    D_801EEBC4 = (func_80148E48(&sp30, &eye.unk34) - d) * 15.0f;
                    if (D_801EEBC4 >= 0.0f) {
                        D_801EEBC4 = MIN(9.0f, D_801EEBC4);
                    } else {
                        D_801EEBC4 = MAX(D_801EEBC4, -6.0f);
                    }
                }
            } else if (who->unkD8->unk044 >= 2) {
                D_801EEBC4 = 0.0f;
            }
        } else {
            D_801EEBC4 = 0.0f;
        }
        cam.unk0F8 = (D_801EEBC4 + 3.0f) * 10.0f * D_801EEC40 / 0.05;
        cam.unk0F8 += cam.unk160;
        lim = 5.0f;
        if (D_801E7530[0].unk01 == 0x28) {
            lim = 50.0f;
        }
        if (cam.unk000 > cam.unk15C + 1.0f) {
            cam.unk000 -= MIN(cam.unk000 - cam.unk15C, lim);
        } else if (cam.unk000 < cam.unk15C - 1.0f) {
            cam.unk000 += MIN(cam.unk15C - cam.unk000, lim);
        }
    }
    e = &eye.unk34;
    sp10.x = e->x - cam.unk004.unk34.x;
    sp10.y = e->y - cam.unk004.unk34.y;
    sp10.z = e->z - cam.unk004.unk34.z;
    a = func_80147460(sp10.x, sp10.z);
    cam.unk1C0 = eye.unk78[1];
    eye.unk78[1] = func_801496C8(a + 3.141592654);
    if (cam.unk130 == 1) {
        sp10.x = e->x - cam.unk134.x;
        sp10.y = e->y - cam.unk134.y;
        sp10.z = e->z - cam.unk134.z;
        cam.unk0F8 = 0.0f;
        sp10.x *= 0.25;
        sp10.y *= 0.25;
        sp10.z *= 0.25;
        sp10.y += sp10.y;
        if (sp10.x * sp10.x + sp10.y * sp10.y + sp10.z * sp10.z > 400.0f) {
            func_80149568(&sp10);
            sp10.x *= 20.0f;
            sp10.y *= 20.0f;
            sp10.z *= 20.0f;
        }
        e->x -= sp10.x;
        e->y -= sp10.y;
        e->z -= sp10.z;
    } else {
        if (cam.unk12C != 0) {
            goto skip;
        }
        if (cam.unk14C == 1) {
            sp20.x = D_802902D8.unk34.x - e->x;
            sp20.y = D_802902D8.unk34.y - e->y;
            sp20.z = D_802902D8.unk34.z - e->z;
            cam.unk158 = cam.unk150;
            a = func_801494CC(func_801496C8(func_80147460(sp20.x, sp20.z)), cam.unk150);
            if (a > 0.01) {
                sp20.x = sp20.y = sp20.z = 0.0f;
                sp20.z = MIN(cam.unk154, a * 3.0f) * 10.0f;
                func_801490AC(&sp20, &sp20, func_801496C8(eye.unk78[1] + 1.570796327));
                eye.unk58.x += sp20.x;
                eye.unk58.y += sp20.y;
                eye.unk58.z += sp20.z;
            } else if (a < -0.01) {
                sp20.x = sp20.y = sp20.z = 0.0f;
                sp20.z = MIN(cam.unk154, -a * 3.0f) * 10.0f;
                func_801490AC(&sp20, &sp20, func_801496C8(eye.unk78[1] - 1.570796327));
                eye.unk58.x += sp20.x;
                eye.unk58.y += sp20.y;
                eye.unk58.z += sp20.z;
            }
        }
        dist = sqrtf(sp10.x * sp10.x + sp10.z * sp10.z);
        spd = 10.0f;
        if (D_801E7530[0].unk01 == 0x28 && D_801E7530[0].unk12 == 0) {
            spd = 100.0f;
        }
        eye.unkD0->unk08 = spd * 2.0f;
        if (dist > cam.unk000 + D_801EEC40 * 10.0f / 0.05) {
            func_8016049C(&eye, MIN((dist - (cam.unk000 + D_801EEC40 * 10.0f / 0.05)) / 2.0, spd), eye.unkD0->unk08);
        }
        if (dist < cam.unk000 - D_801EEC40 * 10.0f / 0.05) {
            func_8016049C(&eye, -MIN((cam.unk000 - D_801EEC40 * 10.0f / 0.05 - dist) / 2.0, spd), eye.unkD0->unk08);
        }
        cam.unk1A8 = func_80164428();
        if (cam.unk1AC == 0) {
            sp20.x = cam.unk100->x - eye.unk34.x;
            sp20.y = cam.unk100->y - eye.unk34.y;
            sp20.z = cam.unk100->z - eye.unk34.z;
            cam.unk158 = func_801496C8(func_80147460(sp20.x, sp20.z));
            if (cam.unk14C == 0) {
                if (cam.unk1A8 == 0 && D_801EC7D2 == 0 &&
                    sqrtf(D_802902D8.unk58.x * D_802902D8.unk58.x + D_802902D8.unk58.z * D_802902D8.unk58.z) > D_801EEBB4 &&
                    D_802902D8.unkD4->unk04 != 0x1D) {
                    a = func_801494CC(eye.unk78[1], func_801496C8(D_802902D8.unk78[1]));
                    if (ABS(a) > D_801EEBBC && ABS(a) < 3.141592654 - D_801EEBBC) {
                        if (ABS(a) < 1.570796327) {
                            D_801EEBC0 = ABS(a / 1.570796327);
                        }
                        if (ABS(a) > 1.570796327) {
                            D_801EEBC0 = (3.141592654 - ABS(a)) / 1.570796327;
                        }
                        D_801EEBC0 = ABS(D_801EEBC0);
                        D_801EEBC0 = D_801EEBC0 * D_801EEB7C[D_801EEB78];
                        if (a > 0.0f) {
                            sp20.x = sp20.y = sp20.z = 0.0f;
                            sp20.z = D_801EEBB8 * sqrtf(D_802902D8.unk58.x * D_802902D8.unk58.x + D_802902D8.unk58.z * D_802902D8.unk58.z) * D_801EEBC0;
                            func_801490AC(&sp20, &sp20, func_801496C8(eye.unk78[1] + 1.570796327));
                            eye.unk58.x += sp20.x;
                            eye.unk58.y += sp20.y;
                            eye.unk58.z += sp20.z;
                        } else {
                            sp20.x = sp20.y = sp20.z = 0.0f;
                            sp20.z = D_801EEBB8 * sqrtf(D_802902D8.unk58.x * D_802902D8.unk58.x + D_802902D8.unk58.z * D_802902D8.unk58.z) * D_801EEBC0;
                            func_801490AC(&sp20, &sp20, func_801496C8(eye.unk78[1] - 1.570796327));
                            eye.unk58.x += sp20.x;
                            eye.unk58.y += sp20.y;
                            eye.unk58.z += sp20.z;
                        }
                    }
                }
                if (cam.unk14C == 0 && cam.unk164 != 0 && cam.unk1A8 == 0 &&
                    D_801FAA90[D_80202218].unk004 == 0.0f) {
                    a = func_801494CC(eye.unk78[1], func_801496C8(D_802902D8.unk78[1]));
                    if (a > 0.0f) {
                        sp20.x = sp20.y = sp20.z = 0.0f;
                        if (a > 0.2) {
                            sp20.z = 2.0f;
                        } else {
                            sp20.z = a * 10.0;
                        }
                        func_801490AC(&sp20, &sp20, func_801496C8(eye.unk78[1] + 1.570796327));
                        eye.unk58.x += sp20.x;
                        eye.unk58.y += sp20.y;
                        eye.unk58.z += sp20.z;
                    } else {
                        sp20.x = sp20.y = sp20.z = 0.0f;
                        if (-a > 0.2) {
                            sp20.z = 2.0f;
                        } else {
                            sp20.z = -a * 10.0;
                        }
                        func_801490AC(&sp20, &sp20, func_801496C8(eye.unk78[1] - 1.570796327));
                        eye.unk58.x += sp20.x;
                        eye.unk58.y += sp20.y;
                        eye.unk58.z += sp20.z;
                    }
                }
            }
        }
    }
    if (cam.unk12C == 0 && cam.unk1A8 == 0 && cam.unk130 == 0) {
        sp10.y -= cam.unk000 / 3.0f + cam.unk0F8;
        eye.unk58.y -= sp10.y / 8.0f;
    }
skip:
    if (cam.unk1C8 != 0) {
        if (D_802902D8.unkCC->unk00 == -1.0f) {
            cam.unk15C = MAX(10.0, cam.unk15C / 2.0);
            if (cam.unk160 < 100.0f) {
                cam.unk160 = 100.0f;
            } else {
                cam.unk160 = MIN(cam.unk160 * 1.3, 500.0);
            }
            if (eye.unk58.y < 0.0f) {
                eye.unk58.y = 0.0f;
            }
        } else {
            if (cam.unk160 < 10.0f) {
                cam.unk160 = 10.0f;
            } else {
                cam.unk160 = MIN(cam.unk160 * 1.05, 500.0);
            }
        }
        cam.unk1C8++;
    } else {
        cam.unk160 = (f32)D_801EEB70;
        cam.unk15C = (f32)D_801EEB74 * D_801EEB7C[D_801EEB78];
    }
    if (cam.unk16C == 0) {
        cam.unk1B0 = cam.unk1AC;
        cam.unk1AC = 0;
        cam.unk14C = 0;
        cam.unk130 = 0;
        cam.unk168 = 1;
    }
    cam.unk168 = 1;
}
