#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* THE CAMERA OBJECT, 0x8028F9C8..0x8028FB98 at least.
 *
 * Two objects lie in 0x8028F8E0..0x8028FB98, and this file's code separates
 * them:
 *
 *   - `Actor D_8028F8E0` (include/variables.h), the scene's eye: 0xE4 bytes,
 *     0x8028F8E0..0x8028F9C4. func_80162BE0 zeroes exactly that with
 *     func_8013FBC0 (0x80162BE8..0x80162BF8) and hands it to func_80142700;
 *     func_801648E0 forms &D_8028F8E0.unk34 as "addiu $a0,$a0,-0x24" off a
 *     register holding &D_8028F8E0.unk58 (0x80165088).
 *   - the object below, which func_80162BE0 reaches by a second lui/addiu
 *     (0x80162C1C) in the same straight-line block. That the two are not
 *     one symbol is MEASURED, not inferred: declared as members of one
 *     aggregate based at 0x8028F8E0, func_80162BE0 is 21/78 (cse derives the
 *     second address from the first), func_80162EAC 10/83, func_80164428
 *     86/302 and func_801648E0 504/536.
 *
 * What ties the camera object together (cse's use_related_value only
 * relates addresses that share a symbol):
 *   - func_80162FF8 holds &D_8028FAC0 in $a0 (la at 0x80163558) and reads
 *     0x8028F9C8 as "lwc1 -0xF8($a0)" (0x80163588), then forms its address
 *     as "addiu $v0,$a0,-0xF8" (0x80163598).
 *   - func_80162FF8 holds &D_8028FB90 in $v1 (la at 0x801641F4) and reads
 *     0x8028FB24 as "lwc1 -0x6C($v1)" (0x80164228) and 0x8028FB28 as
 *     "lwc1 -0x68($v1)" (0x801642FC; $v1 is still &D_8028FB90 there, the
 *     addiu at 0x80164258 being on the other arm).
 *   - func_80164428 forms 0x8028FB50 as "addiu $a3,$v0,-0x10" off
 *     &D_8028FB60 (0x801644BC) and walks four floats from it.
 *   - func_80162BE0 zeroes 0xE4 bytes at 0x8028F9CC (0x80162C1C..0x80162C28)
 *     and hands them to func_80142700: an actor record at +4. Its position
 *     is 0x8028FA00, which src/code_8011AB30.c took for the object's start;
 *     that file and src/code_8015C350.c relate 0x8028FA00 to 0x8028FAB0,
 *     0x8028FAF8, 0x8028FB3C, 0x8028FB6C, 0x8028FB7C and 0x8028FB80
 *     (0x8011BB84, 0x8011BC04, 0x80161A00, 0x80161D00, 0x80162148,
 *     0x8016220C), so the actor and everything up to +0x1B8 are one symbol.
 *   - 0x8028FB94 (+0x1CC) is related by no instruction. It is a member
 *     because func_80162FF8's store to it at 0x80163088 stays between the
 *     three loads and the three member stores around it; declared as a
 *     global of its own the store leaves that place (measured on the
 *     near-miss, where those rows match). The six functions landed here are
 *     byte-identical with it either way.
 *
 * THE BASE: 0x8028F9C8 OR 0x8028F9C4, AND THE ROM DOES NOT DECIDE. 0x8028F9C8
 * is the lowest address any instruction relates to the rest. The four bytes
 * at 0x8028F9C4, between the eye's record and this, are touched by nothing
 * in .text; an object starting there with an unused first word compiles to
 * the same code. It is declared at 0x8028F9C8 because that is the smaller
 * claim. THE END is likewise the last member shown, +0x1CC; 0x8028FB98 on is
 * not related to it by anything found.
 *
 * A member is named when a function of this file reads or writes it; the
 * instruction is given where the function is func_80162FF8, which is not
 * landed (notes/nearmiss/). The rest is padding. src/code_80165340.c reads
 * an s16 at +0x178, inside pad178.
 *
 * HOW THE OTHER FILES SEE IT (none edited from here):
 *   `Aud D_8028FA00` in src/code_8011AB30.c and src/code_801B7B40.c is this
 *   object from +0x38: its pos is unk004.unk34 and every other member is
 *   0x38 higher here. `Eye D_8028F9C8` in src/code_80165340.c is this
 *   object and agrees member for member. D_8028F9CC (two files) is
 *   &unk004; D_8028FA00/04/08, D_8028FA0C, D_8028FAC8, D_8028FAD0,
 *   D_8028FAF4, D_8028FB24, D_8028FB68, D_8028FB6C, D_8028FB84, D_8028FB88
 *   and D_8028FB94, each a global of its own in one file or another, are
 *   members; `Hud D_8028FAC8` (two files) is an aggregate declared inside
 *   it, from +0x100. */
typedef struct Camera {
    /* 0x000 */ f32   unk000;       /* how far the eye keeps from its target */
    /* 0x004 */ Actor unk004;       /* the camera's own actor; .unk34 is what the eye looks at */
    /* 0x0E8 */ u8    pad0E8[4];
    /* 0x0EC */ f32   unk0EC;
    /* 0x0F0 */ f32   unk0F0;       /* unk0EC as it was before func_80162EAC's shot */
    /* 0x0F4 */ u8    pad0F4[4];
    /* 0x0F8 */ f32   unk0F8;       /* swc1 0x0($a0) at 0x80163560 */
    /* 0x0FC */ u8    pad0FC[4];
    /* 0x100 */ Vec3f *unk100;      /* the position followed */
    /* 0x104 */ Vec3f *unk104;      /* ... saved by func_80162EAC */
    /* 0x108 */ Vec3f *unk108;      /* the velocity it is led by */
    /* 0x10C */ Vec3f *unk10C;      /* ... saved */
    /* 0x110 */ Vec3f unk110;       /* unk004.unk34, saved */
    /* 0x11C */ s32   unk11C;       /* unk130, saved */
    /* 0x120 */ Vec3f unk120;       /* copied to unk134 at 0x80163114..0x80163138 */
    /* 0x12C */ s32   unk12C;       /* frames left of a fixed shot */
    /* 0x130 */ s32   unk130;
    /* 0x134 */ Vec3f unk134;
    /* 0x140 */ Vec3f unk140;       /* the eye's position, saved */
    /* 0x14C */ s32   unk14C;
    /* 0x150 */ f32   unk150;       /* lwc1 at 0x80163808 */
    /* 0x154 */ f32   unk154;       /* lwc1 at 0x80163874 */
    /* 0x158 */ f32   unk158;
    /* 0x15C */ f32   unk15C;
    /* 0x160 */ f32   unk160;
    /* 0x164 */ s32   unk164;       /* lw at 0x80163FB4 */
    /* 0x168 */ s32   unk168;       /* lw at 0x80163390, sw at 0x801643F4 */
    /* 0x16C */ s16   unk16C;       /* lh at 0x8016321C */
    /* 0x170 */ f32   unk170;       /* lwc1 at 0x8016322C */
    /* 0x174 */ f32   unk174;
    /* 0x178 */ u8    pad178[0x10];
    /* 0x188 */ f32   unk188[4];    /* depth in each of the eye's four contact planes */
    /* 0x198 */ f32   unk198;
    /* 0x19C */ f32   unk19C;
    /* 0x1A0 */ u8    pad1A0[4];
    /* 0x1A4 */ s32   unk1A4;
    /* 0x1A8 */ s32   unk1A8;       /* func_80164428's result, sw 0x0($s0) at 0x80163B80 */
    /* 0x1AC */ s32   unk1AC;
    /* 0x1B0 */ s32   unk1B0;       /* sw at 0x801643E8 */
    /* 0x1B4 */ s32   unk1B4;
    /* 0x1B8 */ s32   unk1B8;
    /* 0x1BC */ f32   unk1BC;       /* the eye's pitch and yaw before func_80165230 */
    /* 0x1C0 */ f32   unk1C0;
    /* 0x1C4 */ u8    pad1C4[4];
    /* 0x1C8 */ s16   unk1C8;
    /* 0x1CC */ s32   unk1CC;
} Camera;                                      /* 0x1D0 shown */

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
    /* 0x044 */ s32 unk044;         /* lw 0x44($v1) at 0x801633CC (func_80162FF8) */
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

/* One controller's state: D_801FAA90[D_80202218], 0x190 bytes (func_801648E0
 * scales the index by 400 at 0x801649D8). Five other files have a type of
 * this name. Where they overlap this one they agree: unk004 is the f32 of
 * src/code_80165340.c's (it is what gives both the alignment of 4;
 * func_80162FF8 reads it, lwc1 at 0x80163FF4), and every other member named
 * here lies in that file's padding, as its named bytes lie in this one's.
 * src/code_8011AB30.c and src/code_801B7B40.c name two s16 at +0 and +2
 * (inside pad000 here); src/code_8010E0D0.c and src/code_8011C7F0.c declare
 * the same array from 0x801FAA92, two bytes up, with their members shifted
 * to match. unk024/unk025 are the two buttons func_801648E0 swings the eye
 * with; unk06A/unk06B are set to hold them off. */
typedef struct Pad190 {
    /* 0x000 */ u8  pad000[4];
    /* 0x004 */ f32 unk004;
    /* 0x008 */ u8  pad008[0x1C];
    /* 0x024 */ u8  unk024;     /* lbu D_801FAAB4 at 0x80164A88 */
    /* 0x025 */ u8  unk025;     /* lbu D_801FAAB5 at 0x80164A74 */
    /* 0x026 */ u8  pad026[0x44];
    /* 0x06A */ u8  unk06A;     /* sb D_801FAAFA at 0x801649F8 */
    /* 0x06B */ u8  unk06B;     /* sb D_801FAAFB at 0x80164A3C */
    /* 0x06C */ u8  pad06C[0x124];
} Pad190;                                      /* 0x190 */

extern s32    D_801EEB70;
extern s32    D_801EEB74;
extern s16    D_801EEB78;
extern f32    D_801EEB7C[];
/* Two u8 globals, not `u8 D_801EEBC8[2]`: func_801648E0 reads, decrements and
 * writes each back by absolute address (0x801649A0/D4, 0x80164A00/18); as an
 * array the first becomes `la $a0` and two 0($a0) (520/536). */
extern u8     D_801EEBC8;
extern u8     D_801EEBC9;
extern Pad190 D_801FAA90[];
extern Camera D_8028F9C8;
extern Actor  D_802902D8;
extern Actor  D_8029F978;

f32  sqrtf(f32);
f32  sinf(f32);
f32  cosf(f32);
f32  func_80147460(f32 y, f32 x);
void func_801364D0(void);
void func_801492D4(Vec3f *v);
/* Defined in src/code_80155B90.c as (Vec3f *, Poly **, Plat **, Ctx *). The
 * fourth argument here is the eye's Actor.unkD8, so that file's `Ctx` is the
 * collision record under another tag; the two out-parameters are not read. */
f32  func_8015B524(Vec3f *arg0, void **arg1, void **arg2, struct ActCol *arg3);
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
 * not its spelling (0.2666667f is one bit higher). CHOICE.
 * The level is read as the member D_801E7530[0].unk01: its load at 0x80162DDC
 * stays behind the three stores through unkD0 that precede the test, where a
 * global of its own (`extern s8 D_801E7531`) rises above them (86/101). */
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
    D_8028F9C8.unk0F8 = 0.0f;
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

/* Lets the player swing the scene's eye round the look-at point with the two
 * shoulder buttons: a sideways push of 16 units, plus, while unk1AC is set, a
 * push that takes the eye's bearing from the look-at point back to unk158.
 * The push is turned along the walls the eye touches (the sum of its contact
 * planes' normals) or dropped if it runs straight into them, in which case
 * the button is held off for 20 calls (D_801EEBC8/9 count them down).
 *
 * TWO THINGS HERE ARE THE ROM'S AND NOT TIDY SOURCE. Both landed on standing
 * owner decisions (an uninitialised read the ROM itself performs is recovered
 * source; an unused aggregate the frame requires is declared), 2026-11-29.
 *
 * 1. sp50 is read on a path where nothing assigned it. The only stores to
 *    0x50/0x54/0x58($sp) are at 0x80164C10..18 (the copy `sp50 = sp60`),
 *    inside the block guarded by `bnez $v0` on unk14C at 0x80164AF4, whose
 *    target 0x80164C1C is the instruction after the copy. The only reads are
 *    at 0x80164D68/74/80, guarded by unk1AC == 1 alone (0x80164D5C). So
 *    unk1AC == 1 with unk14C != 0 reads three stack words the function never
 *    wrote. It is the shape a compiler warns "may be used uninitialized"
 *    about and not a bug the ROM shows happening: unk14C == 1 has returned at
 *    0x80164964, and the five stores to 0x8028FB14 in .text (0x8012DA30,
 *    0x8012F230, 0x801643D0, 0x8018F650, 0x8018F6A8; by absolute address, a
 *    store through a pointer would not show) write 0 or 1.
 *    Every spelling that assigns sp50 on that path was built:
 *
 *      as below                                          536/536
 *      sp50 zeroed beside sp40 and sp60                  539 words
 *      `else { sp50.x = sp50.y = sp50.z = 0.0f; }`       542 words
 *      the copy moved behind the unk14C block            535/536: the branch
 *          at 0x80164AF4 then targets the copy (offset 0x43), the ROM's
 *          skips it (0x49)
 *      the sum guarded by unk1AC == 1 && unk14C == 0     540 words
 *      `if (unk14C != 1)` for `== 0`                     537 words
 *      no sp50, the sum taken from sp60                  530 words
 *
 *    flow does not delete a store to a frame aggregate, so an initialisation
 *    in the source would be three instructions in the ROM; they are not there.
 *
 * 2. sp30 is declared and never used. The frame has six 16-byte aggregate
 *    slots at 0x10..0x6F and the code touches five: nothing reads or writes
 *    0x30..0x3F($sp). Aggregates get their slots in declaration order, so
 *    without the declaration every slot above moves down (461/536). Its size
 *    is recoverable only modulo 8 and its type not at all; Vec3f is its five
 *    neighbours' type and nothing more.
 *
 * Also decided by the ROM: `d` (the turn left to make) and `h` (the height
 * over the ground) are locals of their own -- as the function's `a` they sit
 * in $f20 where the ROM has $f4 and $f6 (520/536); the four early returns
 * are four `if`s; unk12C is tested twice (0x801648E4, 0x80164990). */
void func_801648E0(void) {
    Vec3f sp10;
    Vec3f sp20;
    Vec3f sp30;     /* never used: see the header */
    Vec3f sp40;
    Vec3f sp50;     /* read at 0x80164D68 without being assigned on one path:
                     * see the header */
    Vec3f sp60;
    void *sp70;
    void *sp74;
    s32 n;
    s32 i;
    f32 a;
    f32 d;
    f32 h;

    n = 0;
    if (D_8028F9C8.unk12C != 0 && (D_8028F9C8.unk1CC & 1)) {
        D_802902D8.unk58.x = D_802902D8.unk58.y = D_802902D8.unk58.z = 0.0f;
        D_8029F978.unk58.x = D_8029F978.unk58.y = D_8029F978.unk58.z = 0.0f;
    }
    if (D_8028F9C8.unk14C == 1) {
        return;
    }
    if (D_8028F9C8.unk130 == 1) {
        return;
    }
    if (D_801EC740 == 0) {
        return;
    }
    if (D_8028F9C8.unk12C != 0) {
        return;
    }
    sp40.x = sp40.y = sp40.z = 0.0f;
    sp60.x = sp60.y = sp60.z = 0.0f;
    if (D_801EEBC8 != 0) {
        D_801EEBC8--;
        D_801FAA90[D_80202218].unk06A = 1;
    }
    if (D_801EEBC9 != 0) {
        D_801EEBC9--;
        D_801FAA90[D_80202218].unk06B = 1;
    }
    if (D_8028F9C8.unk1AC == 1) {
        if (D_801FAA90[D_80202218].unk025 != 0 || D_801FAA90[D_80202218].unk024 != 0) {
            sp60.x = D_8028F9C8.unk100->x - D_8028F8E0.unk34.x;
            sp60.y = D_8028F9C8.unk100->y - D_8028F8E0.unk34.y;
            sp60.z = D_8028F9C8.unk100->z - D_8028F8E0.unk34.z;
            D_8028F9C8.unk158 = func_801496C8(func_80147460(sp60.x, sp60.z));
        }
        if (D_8028F9C8.unk14C == 0) {
            sp60.x = D_8028F9C8.unk100->x - D_8028F8E0.unk34.x;
            sp60.y = D_8028F9C8.unk100->y - D_8028F8E0.unk34.y;
            sp60.z = D_8028F9C8.unk100->z - D_8028F8E0.unk34.z;
            d = func_801494CC(func_801496C8(func_80147460(sp60.x, sp60.z)), D_8028F9C8.unk158);
            sp60.x = sp60.y = sp60.z = 0.0f;
            if (d > 0.0f) {
                sp60.z = d * 10.0f * 4.0f;
                func_801490AC(&sp60, &sp60, func_801496C8(D_8028F8E0.unk78[1] + 1.570796327));
            } else {
                sp60.z = -d * 10.0f * 4.0f;
                func_801490AC(&sp60, &sp60, func_801496C8(D_8028F8E0.unk78[1] - 1.570796327));
            }
            sp50 = sp60;        /* 0x80164C04..18, the only stores to sp50 */
        }
    }
    if (D_8028F9C8.unk1C8 == 0) {
        if (D_801FAA90[D_80202218].unk025 != 0) {
            sp10.x = sinf(D_8028F8E0.unk78[1] - 1.570796327) * 4.0 * 4.0;
            sp10.y = 0.0f;
            sp10.z = cosf(D_8028F8E0.unk78[1] - 1.570796327) * 4.0 * 4.0;
            sp40 = sp10;
        } else if (D_801FAA90[D_80202218].unk024 != 0) {
            sp10.x = sinf(D_8028F8E0.unk78[1] + 1.570796327) * 4.0 * 4.0;
            sp10.y = 0.0f;
            sp10.z = cosf(D_8028F8E0.unk78[1] + 1.570796327) * 4.0 * 4.0;
            sp40 = sp10;
        }
    }
    if (D_8028F9C8.unk1AC == 1) {
        /* 0x80164D5C tests unk1AC alone; unk14C is not looked at again */
        sp40.x += sp50.x;
        sp40.y += sp50.y;
        sp40.z += sp50.z;
    }
    sp20.x = sp20.y = sp20.z = 0.0f;
    for (i = 0; i < 4; i++) {
        if (D_8028F8E0.unkD8->unk000[i] == NULL) {
            break;
        }
        sp20.x += D_8028F8E0.unkD8->unk000[i]->unk00.x;
        sp20.y += D_8028F8E0.unkD8->unk000[i]->unk00.y;
        sp20.z += D_8028F8E0.unkD8->unk000[i]->unk00.z;
        n++;
    }
    if (n != 0) {
        func_80149568(&sp20);
        func_801492D4(&sp20);
        sp10 = sp40;
        func_80149568(&sp10);
        a = func_801496C8(func_80147114(sp10.x * sp20.x + sp10.y * sp20.y + sp10.z * sp20.z));
        if (a > 1.0f) {
            a = sqrtf(sp40.x * sp40.x + sp40.y * sp40.y + sp40.z * sp40.z);
            sp20.x *= a * 1.3;
            sp20.y *= a * 1.3;
            sp20.z *= a * 1.3;
            sp40.x -= sp20.x;
            sp40.y -= sp20.y;
            sp40.z -= sp20.z;
            func_80149568(&sp40);
            sp40.x *= a;
            sp40.y *= a;
            sp40.z *= a;
        } else {
            D_8028F8E0.unk58.x = D_8028F8E0.unk58.y = D_8028F8E0.unk58.z = 0.0f;
            if (a > 0.0f) {
                if (D_801FAA90[D_80202218].unk024 != 0) {
                    D_801EEBC8 = 20;
                    D_801FAA90[D_80202218].unk06A = 1;
                }
                if (D_801FAA90[D_80202218].unk025 != 0) {
                    D_801EEBC9 = 20;
                    D_801FAA90[D_80202218].unk06B = 1;
                }
                return;
            }
        }
    }
    D_8028F8E0.unk58.x += sp40.x;
    D_8028F8E0.unk58.y += sp40.y;
    D_8028F8E0.unk58.z += sp40.z;
    if (n != 0) {
        h = func_8015B524(&D_8028F8E0.unk34, &sp70, &sp74, D_8028F8E0.unkD8);
        if (h < 30.0f && h >= 0.0f) {
            D_8028F8E0.unk34.y += 30.0f - h;
            D_8028F8E0.unk58.y /= 2.0f;
        }
    }
}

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
