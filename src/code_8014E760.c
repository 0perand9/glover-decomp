#include "common.h"

typedef struct Vec3f {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
} Vec3f;

/* 40-entry sprite/HUD slot table. D_8028DD58 and D_8028DD5A are not separate
 * arrays -- they are unk88/unk8A of this struct, which splat named after the
 * nearest label. */
typedef struct Slot {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ s32 unk04;
    /* 0x08 */ s32 unk08;
    /* 0x0C */ s32 unk0C;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s16 unk14;
    /* 0x16 */ s16 unk16;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ u8  unk20[3];
    /* 0x23 */ u8  unk23;
    /* 0x24 */ u8  unk24[0x64];
    /* 0x88 */ s16 unk88;
    /* 0x8A */ s16 unk8A;
    /* 0x8C */ s32 unk8C;
} Slot; /* 0x90 */

/* One node of the circular, sentinel-headed sprite/HUD draw list, whose head
 * and counter live at D_8028D9C0 as one `ListB`. */
typedef struct ObjB {
    /* 0x00 */ struct ObjB *next;
    /* 0x04 */ struct ObjB *prev;
    /* 0x08 */ u8 pad08[0x6C];
} ObjB; /* 0x74 */

extern Slot D_8028DCD0[];
/* D_8028DCF8 is D_8028DCD0 + 0x28; kept under its own name because that is the
 * relocation the ROM uses here. */
extern u8   D_8028DCF8[];

/* The sprite/HUD draw list: one object, head at +0x00 and the node count at
 * +0x74, declared exactly as code_8014A5C0.c declares it.
 *
 * This used to be spelled as two bare scalars (`ObjB *D_8028D9C0` and
 * `s32 D_8028DA34`) because func_8014E9F4 and func_8014ED9C address both with
 * a bare %hi/%lo pair where the list functions below use `la` + `0(reg)`, and
 * no directly-written declaration produces both forms. It is not two
 * declarations: those two functions contain *inlined copies* of func_8014AB20
 * and func_8014AAB8, and expand_inline_function never reaches the force_reg in
 * memory_address, so the inlined MEM keeps the symbolic address and its
 * MEM_IN_STRUCT_P at once. Measured in notes/nearmiss/probe_member_vs_scalar4.py;
 * consequences in notes/nearmiss/README_split_code_8014A5C0.md section 5. */
typedef struct ListB {
    /* 0x00 */ ObjB head;
    /* 0x74 */ s32 count;
} ListB;

extern ListB D_8028D9C0;

extern u8 D_8028D8CC[];
extern u8 D_80289394[];
extern u8 D_8028D7D8[];
extern u8 D_8028D8D0[];
extern u8 D_8028D8D4[];
extern u8 D_8028F3C8[];

extern char D_80106548[];
extern char D_80106554[];
extern char D_80106564[];
extern char D_80106574[];
extern char D_80106580[];
extern char D_80106588[];

/* Defined in the object below and named as externs from here: the shared
 * message buffer and the "oo la la\n" diagnostic the list walk prints. */
extern u8   D_8025D578[];
extern char D_8010646C[];

extern void func_80141720(void *arg0);
extern s32  func_80139CA0(char *arg0);
extern void func_80139D70(s32 arg0);
extern s32  func_801D2150(void *buf, void *fmt, ...);
extern s32  func_80147000(s16 arg0);
extern void func_8014FCF8(void *arg0, s32 arg1, s32 arg2);
/* Rotates src about Y by -angle into dst; the two may be the same vector. The
 * angle is the third argument, so o32 hands it over in $a2 as a GPR. */
extern void func_801490AC(Vec3f *dst, Vec3f *src, f32 angle);
extern void func_80139D94(char *arg0);
extern void func_8014A5C0(ObjB *arg0);

void func_8014ED9C(Slot *arg0);
/* Returns the slot it claimed, or NULL when all 40 are busy. */
Slot *func_8014E9F4(s32 arg0, s32 arg1, f32 arg2, f32 arg3, s32 arg4, s32 arg5);

/* This object owns ROM 0x7548..0x75F4 of .rodata and emits no "$Revision:"
 * rcsid pair of its own -- the one anomaly the two-object reading of the old
 * code_8014A5C0 carve has to accept, and the reason the run's stamp stays with
 * the object below. Every byte of 0x7548..0x75F4 has to come out of this file
 * in ascending rodata address order: the six standalone D_*.s pragmas below
 * carry the texture-bank filenames (nothing splat can migrate, since their only
 * referent func_8014E760 is already C), then func_8014E8B4's own pooled
 * literals, then func_8014E9F4's and func_8014ED9C's pragmas. */
/* The six texture-bank filenames, sitting in the run between func_8014D66C's
 * literals and func_8014E8B4's. Their only referent is func_8014E760 below,
 * which is already C, so they are standalone pragmas for the same reason as the
 * three at the head of the file. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_8014E760/D_80106548.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014E760/D_80106554.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014E760/D_80106564.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014E760/D_80106574.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014E760/D_80106580.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014E760/D_80106588.s")

void func_8014E760(void) {
    Slot *p;
    s32 i;

    for (i = 0; i < 0x28; i++) {
        p = &D_8028DCD0[i];
        D_8028DCD0[i].unk88 = 0;
        D_8028DCD0[i].unk8A = 0;
        p->unk18 = p->unk1C = 0x400;
        p->unk0C = 0;
        p->unk10 = 0;
        p->unk14 = 1;
        p->unk23 = 0xFF;
        p->unk00 = 0;
    }

    func_8014FCF8(D_8028D8CC, func_80139CA0(D_80106548), 0);
    func_8014FCF8(D_80289394, func_80139CA0(D_80106554), 0);
    func_8014FCF8(D_8028D7D8, func_80139CA0(D_80106564), 0);
    func_8014FCF8(D_8028D8D0, func_80139CA0(D_80106574), 0);
    func_8014FCF8(D_8028D8D4, func_80139CA0(D_80106580), 0);
    func_8014FCF8(D_8028F3C8, func_80139CA0(D_80106588), 0);
}

/* Spreads `count` debris sprites evenly around a circle, one call to
 * func_8014E9F4 each. `v` is only ever read back through .x and .z, which is
 * why .y is never initialised -- func_801490AC copies it through untouched and
 * nothing downstream looks at it.
 *
 * The three constants here are this object's own literals rather than externs,
 * and that is load-bearing rather than cosmetic: as `extern const` they are
 * MEMs, which ranks them differently in the global allocator and exchanges
 * $f24 and $f26 between `step` and the hoisted 3.0f. See glover.yaml. */
void func_8014E8B4(s32 arg0, s32 arg1, s32 count, s32 arg3) {
    Vec3f v;
    s32 i;
    f32 step;
    f32 ang;

    step = 6.28 / count;
    ang = func_80147000(6);
    ang = ang / 3.0f;
    for (i = 0; i < count; i++) {
        v.z = 3.0f;
        v.x = 0.0f;
        func_801490AC(&v, &v, ang);
        if (arg3 == 0) {
            v.z = v.z + 1.2;
        }
        func_8014E9F4(arg0, arg1, v.x, v.z, arg3, 0);
        ang = ang + step;
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014E760/func_8014E9F4.s")

void func_8014ED2C(void) {
    s32 i;

    for (i = 0; i < 40; i++) {
        if (D_8028DCD0[i].unk88 != 0) {
            func_8014ED9C(&D_8028DCD0[i]);
        }
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014E760/func_8014ED9C.s")

void func_8014F38C(void) {
    s32 i;
    u8 *base;
    u8 *p;
    u8 *q;

    i = 0;
    base = D_8028DCF8;
    q = base - 4;
    p = base;
    while (i < 40) {
        func_80141720(p + 0x34);
        func_80141720(q);
        q += 0x90;
        p += 0x90;
        i++;
    }
}
