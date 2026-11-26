#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* PROVISIONAL: the evidence for this object's extent goes here once every
 * function of the file has been read. */
typedef struct Camera {
    /* 0x000 */ f32   unk000;
    /* 0x004 */ Actor unk004;
    /* 0x0E8 */ f32   unk0E8;
    /* 0x0EC */ f32   unk0EC;
    /* 0x0F0 */ f32   unk0F0;
    /* 0x0F4 */ f32   unk0F4;
    /* 0x0F8 */ s32   unk0F8;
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
    /* 0x14C */ f32   unk14C;
    /* 0x150 */ f32   unk150;
    /* 0x154 */ f32   unk154;
    /* 0x158 */ f32   unk158;
    /* 0x15C */ f32   unk15C;
    /* 0x160 */ f32   unk160;
    /* 0x164 */ f32   unk164;
    /* 0x168 */ f32   unk168;
    /* 0x16C */ f32   unk16C;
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
    /* 0x1C8 */ f32   unk1C8;
    /* 0x1CC */ s32   unk1CC;
} Camera;

/* The game-state record at 0x801E7530 (`Sub` in src/code_8011C7F0.c,
 * `Sub7530` in src/code_80165340.c; 0x60 bytes there). unk01 is the level.
 * It is a member and not a global of its own: func_80162D18 loads it at
 * 0x80162DDC, behind the three stores through unkD0 that precede the test in
 * the source; declared `extern s8 D_801E7531` the load rises above them
 * (86/101). */
typedef struct Sub7530 {
    /* 0x00 */ s8  unk00;
    /* 0x01 */ s8  unk01;
    /* 0x02 */ u8  pad02[0x5E];
} Sub7530;                                     /* 0x60 */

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
    /* 0x010 */ u8  pad010[0x60];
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

extern Sub7530 D_801E7530[];
extern s32    D_801EEB70;
extern s32    D_801EEB74;
extern s16    D_801EEB78;
extern f32    D_801EEB7C[];
extern Actor  D_8028F8E0;
extern Camera D_8028F9C8;
extern Actor  D_802902D8;

f32  sqrtf(f32);
f32  func_80147460(f32 y, f32 x);
void func_801364D0(void);
void func_80142700(Actor *actor, s32 flags);
void func_80162D18(void);
void func_80173CE8(s16 arg0);

/* The head of this object's .rodata run (rcsid run 28, ROM 0x84A0..0x870C):
 * the unreferenced "$Revision:" pair every source file in this ROM emits.
 * Nothing points at it, so splat cannot place it by migration; it has to lead
 * the file's rodata by hand or every later literal in the run is emitted 0x24
 * bytes early. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_80162BE0/D_801074A0.s")

/* Sets the two camera records up from nothing: the scene's eye (D_8028F8E0,
 * through func_80162D18) and the camera's own actor, which starts at
 * (33, 30, -48) following the player.
 * The two records' addresses are formed separately (0x80162BE8, 0x80162C1C):
 * see the note at Camera. */
void func_80162BE0(void) {
    func_8013FBC0((u8 *)&D_8028F8E0, sizeof(Actor));
    func_80142700(&D_8028F8E0, 0x13);
    D_8028F8E0.unk20 = 0;
    func_80162D18();
    func_8013FBC0((u8 *)&D_8028F9C8.unk004, sizeof(Actor));
    func_80142700(&D_8028F9C8.unk004, 1);
    D_8028F9C8.unk004.unk34.x = 33.0f;
    D_8028F9C8.unk004.unk34.y = 30.0f;
    D_8028F9C8.unk004.unk34.z = -48.0f;
    D_8028F9C8.unk004.unk70 = 0.2f;
    D_8028F9C8.unk004.unkD0->unk1C = 0.8f;
    D_8028F9C8.unk004.unkD0->unk08 = 30.0f;
    D_8028F9C8.unk004.unkD0->unk18 = D_8028F9C8.unk004.unk70;
    D_8028F9C8.unk100 = &D_802902D8.unk34;
    D_8028F9C8.unk160 = (f32)D_801EEB70;
    D_8028F9C8.unk15C = (f32)D_801EEB74 * D_801EEB7C[D_801EEB78];
}

/* The defaults of the scene's eye and of the camera's state, shared by the
 * set-up above and whatever resets the camera on its own.
 * unk70 is 0x3E888889, the float nearest 4/15; the ROM gives the value and
 * not its spelling (0.2666667f is one bit higher). CHOICE. */
void func_80162D18(void) {
    D_8028F8E0.unkD8->unk070 = 40.0f;
    D_8028F8E0.unkD8->unk074 = 40.0f;
    D_801EEB70 = -30;
    D_801EEB74 = 100;
    D_8028F8E0.unk28 = 0x10;
    D_8028F9C8.unk1B4 = 1;
    D_8028F9C8.unk1B8 = 0;
    D_8028F9C8.unk130 = 0;
    D_8028F8E0.unkD8->unk18B = 1;
    D_8028F8E0.unk70 = 4.0f / 15.0f;
    D_8028F8E0.unkD0->unk20 = -1.0f;
    D_8028F8E0.unkD0->unk1C = 0.8f;
    D_8028F8E0.unkD0->unk18 = D_8028F8E0.unk70;
    if (D_801E7530[0].unk01 == 0x28) {
        D_8028F8E0.unkD0->unk08 = 200.0f;
    } else {
        D_8028F8E0.unkD0->unk08 = 20.0f;
    }
    D_8028F8E0.unkD0->unk28 = 0.05f;
    D_8028F8E0.unkD0->unk24 = 1;
    D_8028F8E0.unk22 = 1;
    D_8028F9C8.unk000 = 250.0f;
    D_8028F9C8.unk0F8 = 0;
    D_8028F9C8.unk1AC = 0;
    D_8028F9C8.unk174 = 2.0f;
    D_8028F9C8.unk1A4 = 1;
    func_801364D0();
    D_8028F9C8.unk108 = &D_802902D8.unk58;
}

/* Sends the camera to a fixed shot: the scene's eye goes to (arg0, arg1,
 * arg2), stopped, looking at *arg3, with arg4 as the velocity the look-at
 * point is led by. What it replaces (the two pointers, the mode, the eye and
 * the look-at point) is saved beside it for func_80162FF8 to put back. arg5
 * is how long the shot lasts.
 * The four saves are in the one order of the 24 that gives the ROM's loads
 * and stores (measured); the velocity is one chained assignment (stores in
 * z, y, x order). */
void func_80162EAC(f32 arg0, f32 arg1, f32 arg2, Vec3f *arg3, Vec3f *arg4, s32 arg5, s32 arg6) {
    D_8028F9C8.unk12C = arg5;
    D_8028F9C8.unk104 = D_8028F9C8.unk100;
    D_8028F9C8.unk10C = D_8028F9C8.unk108;
    D_8028F9C8.unk11C = D_8028F9C8.unk130;
    D_8028F9C8.unk140 = D_8028F8E0.unk34;
    D_8028F8E0.unk34.x = arg0;
    D_8028F8E0.unk34.y = arg1;
    D_8028F8E0.unk34.z = arg2;
    D_8028F8E0.unk58.x = D_8028F8E0.unk58.y = D_8028F8E0.unk58.z = 0.0f;
    D_8028F9C8.unk100 = arg3;
    D_8028F9C8.unk108 = arg4;
    D_8028F9C8.unk0F0 = D_8028F9C8.unk0EC;
    D_8028F9C8.unk110 = D_8028F9C8.unk004.unk34;
    D_8028F9C8.unk004.unk34 = *arg3;
    if (D_801E7530[0].unk01 != 0x2B) {
        func_80173CE8(arg5 + 10);
        D_8028F9C8.unk1CC = arg6;
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80162BE0/func_80162FF8.s")

/* Pushes the scene's eye off the walls it touches. The up-to-four contact
 * planes of its collision record are summed, each weighted by how deep the
 * eye is in it (unk188[i], against half the record's radius); what happens
 * to the sum depends on how the eye's velocity and the line to the camera's
 * look-at point lie against it. Head on and close (returns 1): the eye
 * stops, and unk19C becomes how much nearer than unk000 it has to keep to
 * the player. Otherwise the sum joins the velocity, six times over unless
 * the eye is already moving away. unk198 trails unk19C at an eighth a call.
 * The double at 0x80107680 is 0x4000C1523836D8E0, which is not the nearest
 * double to any nine-digit decimal; 2.0 * 3.141592654 / 3.0 gives it, and so
 * do other quotients of the same pi (CHOICE of spelling). The square root is
 * taken into `d` because the clamp is the MIN macro, which names its argument
 * twice: written inside it, the root is computed twice (324 words for 302). */
s32 func_80164428(void) {
    Vec3f sp10;
    Vec3f sp20;
    s32 ret;
    s32 near;
    s32 i;
    Plane *p;
    f32 r;
    f32 a;
    f32 b;
    f32 c;
    f32 m;
    f32 d;

    ret = 0;
    near = 0;
    D_8028F9C8.unk198 += (D_8028F9C8.unk19C - D_8028F9C8.unk198) / 8.0f;
    sp20.x = sp20.y = sp20.z = 0.0f;
    r = D_8028F8E0.unkD8->unk070 / 2.0f;
    m = D_8028F8E0.unkD8->unk070 - r;
    for (i = 0; i < 4; i++) {
        p = D_8028F8E0.unkD8->unk000[i];
        if (p == NULL) {
            break;
        }
        sp10 = p->unk00;
        sp10.x *= 2.0f - D_8028F9C8.unk188[i] / m;
        sp10.y *= 2.0f - D_8028F9C8.unk188[i] / m;
        sp10.z *= 2.0f - D_8028F9C8.unk188[i] / m;
        sp20.x += sp10.x;
        sp20.y += sp10.y;
        sp20.z += sp10.z;
        if (D_8028F9C8.unk188[i] < r / 2.0f) {
            near = 1;
        }
    }
    D_8028F9C8.unk19C = 0.0f;
    if (i != 0) {
        a = func_801496C8(func_80147460(D_8028F8E0.unk58.z, D_8028F8E0.unk58.x));
        b = func_801496C8(func_80147460(sp20.z, sp20.x));
        c = func_801496C8(func_80147460(D_8028F8E0.unk34.z - D_8028F9C8.unk004.unk34.z, D_8028F8E0.unk34.x - D_8028F9C8.unk004.unk34.x));
        if (func_8014944C(a, b) > 2.0 * 3.141592654 / 3.0 && func_8014944C(c, b) > 1.570796327) {
            if (near) {
                sp10.x = D_8028F8E0.unk34.x - D_802902D8.unk34.x;
                sp10.z = D_8028F8E0.unk34.z - D_802902D8.unk34.z;
                D_8028F8E0.unk58.x = D_8028F8E0.unk58.y = D_8028F8E0.unk58.z = 0.0f;
                d = sqrtf(sp10.x * sp10.x + sp10.z * sp10.z);
                D_8028F9C8.unk19C = MIN(D_8028F9C8.unk000 - d, 120.0f);
                if (D_8028F9C8.unk19C < 0.0f) {
                    D_8028F9C8.unk19C = 0.0f;
                }
                ret = 1;
            }
        } else if (func_8014944C(a, b) < 1.570796327 && func_8014944C(c, b) > 1.570796327) {
            sp20.x *= 1.0f / i;
            sp20.y *= 1.0f / i;
            sp20.z *= 1.0f / i;
            D_8028F9C8.unk19C = 0.0f;
            D_8028F8E0.unk58.x += sp20.x;
            D_8028F8E0.unk58.y += sp20.y;
            D_8028F8E0.unk58.z += sp20.z;
        } else {
            sp20.x *= 1.0f / i;
            sp20.y *= 1.0f / i;
            sp20.z *= 1.0f / i;
            sp20.x *= 6.0f;
            sp20.y *= 6.0f;
            sp20.z *= 6.0f;
            D_8028F9C8.unk19C = 0.0f;
            D_8028F8E0.unk58.x += sp20.x;
            D_8028F8E0.unk58.y += sp20.y;
            D_8028F8E0.unk58.z += sp20.z;
        }
    }
    return ret;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80162BE0/func_801648E0.s")

/* Makes the camera follow *arg0 from the player's side: the point at arg0's
 * x and z and the player's height, pushed unk15C further along the line from
 * it to the player and raised by D_801EEB70, becomes unk134.
 * sp10 is filled x, z, y: that order makes the player's y the first of his
 * three coordinates the block sees, which is why the ROM's base register
 * holds &D_802902D8.unk34.y and reads x at -4 (the other five orders that
 * keep each subtraction behind its operand score 49..52 of 60). */
void func_80165140(Vec3f *arg0) {
    Vec3f sp10;
    Vec3f sp20;

    D_8028F9C8.unk130 = 1;
    sp10.x = arg0->x;
    sp10.z = arg0->z;
    sp10.y = D_802902D8.unk34.y;
    sp20.x = D_802902D8.unk34.x - sp10.x;
    sp20.y = D_802902D8.unk34.y - sp10.y;
    sp20.z = D_802902D8.unk34.z - sp10.z;
    func_80149568(&sp20);
    sp20.x *= D_8028F9C8.unk15C;
    sp20.z *= D_8028F9C8.unk15C;
    func_80149374(&sp10, &D_802902D8.unk34, &sp20);
    sp10.y += (f32)D_801EEB70;
    D_8028F9C8.unk134 = sp10;
}

/* Turns the scene's eye to face the camera's look-at point: yaw from the
 * horizontal offset, pitch from its length against the height. The angles it
 * replaces are kept in unk1C0 and unk1BC.
 * Each bearing is taken into `a` before the old angle is saved: nested in
 * the call, the save is emitted ahead of func_80147460 (24/66), and the ROM
 * has it behind (0x801652A4, 0x80165314). */
void func_80165230(void) {
    Vec3f d;
    f32 a;

    d.x = D_8028F8E0.unk34.x - D_8028F9C8.unk004.unk34.x;
    d.y = D_8028F8E0.unk34.y - D_8028F9C8.unk004.unk34.y;
    d.z = D_8028F8E0.unk34.z - D_8028F9C8.unk004.unk34.z;
    a = func_80147460(d.x, d.z);
    D_8028F9C8.unk1C0 = D_8028F8E0.unk78[1];
    D_8028F8E0.unk78[1] = func_801496C8(a + 3.141592654);
    a = func_80147460(sqrtf(d.x * d.x + d.z * d.z), d.y);
    D_8028F9C8.unk1BC = D_8028F8E0.unk78[0];
    D_8028F8E0.unk78[0] = func_801496C8(a - 1.570796327);
}
