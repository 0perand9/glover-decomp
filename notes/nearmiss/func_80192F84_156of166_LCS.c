/* func_80192F84 (src/code_80191120.c) -- NOT LANDED.  166 instructions built
 * for the ROM's 166; 118/166 positional, 156/166 on an opcode+register LCS
 * (rcmp.py LCS=1).  Never linked.
 *
 * WHAT IT DOES.  An enemy on the move looks 20 units ahead along its
 * horizontal velocity.  If the ground there (func_8015B524) is outside the
 * band unk1C4..unk1C8 it stops; if one of the four surfaces it is touching
 * is steeper than 0.8 it stops and is pushed off along that surface's
 * normal (type 0x1C: twice the normal; the others: the normal added to the
 * velocity by func_8014932C).  When either happened it turns round
 * (unk078[4] + pi when it was heading within pi/2 of where it faces) and
 * arms a 0x1E-frame hold-off in unk194.  Returns whether it did.
 *
 * Everything outside the four-way loop matches.  THE REMAINING DIFF is one
 * instruction's place and the register rotation that follows from it:
 *
 *     ROM, loop pre-header                 built from this body
 *     8019309C  addu  $a1,$zero,$zero      addu  $a0,$zero,$zero     i = 0
 *     801930A0  lui/lwc1/lwc1 0.8          lui/lwc1/lwc1 0.8
 *     801930AC  addiu $a0,$s1,0x58         --
 *     801930B0  addiu $a3,$zero,0x1C       addiu $a1,$zero,0x1C
 *     801930B4  mtc1  $zero,$f2            mtc1  $zero,$f2
 *     ...                                  ...
 *     80193158  jal   func_8014932C        jal   func_8014932C
 *     8019315C  addu  $a1,$a2,$zero        addiu $a0,$s1,0x58   <- and `addu $a1,$a2` ahead of the jal
 *
 * The ROM forms func_8014932C's first argument, &o->unk058, ONCE, AHEAD OF
 * THE LOOP, and keeps it in $a0 through the loop; here it is formed at the
 * call.  With it hoisted the loop counter moves to $a1 and the type constant
 * to $a3, which is every other differing word.
 *
 * WHAT THAT SAYS, from gcc-2.7.2.3/loop.c.  calls.c puts the argument in a
 * pseudo P (`P = o + 88`, `$a0 = P`).  In a loop that contains a call,
 * scan_loop does not move a pseudo with exactly one use: it substitutes the
 * source into the use and deletes the set (the reg_single_usage block), which
 * is what happens here.  It moves P instead only if P is used by two insns
 * in the loop (a REG_EQUAL note counts), or a label lies between its set and
 * its use, or the loop has no call.  And P is not a user variable: a user
 * variable set after the loop's first conditional jump is only moved when
 * all its uses are in the set's own basic block (measured: `vel` below).
 * In the ROM's pre-header the address sits between the 0.8 load and the 0x1C
 * constant, i.e. among the insns loop.c moved, not ahead of them where a
 * source statement before the loop lands (measured: the last two rows).
 * So the original evaluated `&o->unk058` into a compiler temporary before
 * the `type == 0x1C` branch, or used it twice.  No spelling that does so
 * was found.
 *
 * ALTERNATIVES BUILT (LCS / positional, all 166 words):
 *   as below                                               156 / 118
 *   early `return 0` for the unk194 test instead of the
 *     enclosing `if`                                       153 /  83
 *   `Vec3f *vel = &o->unk058;` first thing in the found
 *     block, used for the copy and the call (zeroing
 *     through `o`, or through `vel` as well)               154 / 144
 *     -- the address stays in the loop, in the block ahead
 *        of the type test
 *   `vel = &o->unk058;` as a statement ahead of the `for`  163 / 159
 *     -- hoisted, but emitted ahead of `i = 0` and the 0.8
 *        load (it fills the three branch delay slots the ROM
 *        gives to `i = 0`)
 *   the type test inverted (`!= 0x1C`, call arm first)     152 / 116
 *   `hit = 1; break;` written in both arms, either arm
 *     first, with or without the `else`          131..150, 167 words
 *   `for (i = 0, vel = &o->unk058; i < 4; i++)`            165 / 162
 *     -- right registers everywhere; the address is one
 *        place early, ahead of the 0.8 load.  Contrived, and
 *        still not the ROM.
 */
#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"
typedef struct Spread {
     Vec3f base;
     Vec3f range;
} Spread;
typedef struct Instr {
     s16 unk00;
     s16 unk02;
     union {
                   Spread area;
                   Vec3f  ofs;
                   s32    flags;
               } unk04;
     union {
                   s32 i;
                   f32 f;
               } unk1C;
     u8  pad20[0x8];
     s32 unk28;
     u8  pad2C[0x1C];
} Instr;
typedef struct SfxSlot {
     s32 handle;
     u8  pad04[0x18];
} SfxSlot;
typedef struct NmeAi {
     Instr instr;
     s32   unk48;
     u8    unk4C[0xA0];
     u8    unkEC[0x78];
     s16   unk164;
     s16   unk166;
     s16   unk168;
     s16   unk16A;
     void *unk16C;
     u8    unk170;
     u8    unk171;
     u8    pad172[0x2];
     s32   unk174;
     s32   unk178;
     Vec3f unk17C;
     s32   unk188;
     u8    pad18C[0x8];
     s16   unk194;
     u8    pad196[0x2];
     s32   unk198;
     s16   unk19C;
     u8    pad19E[0xE];
     Spread unk1AC;
     f32   unk1C4;
     f32   unk1C8;
     f32   unk1CC;
     s16   unk1D0[3];
     u8    pad1D6[0x2];
     Vec3f unk1D8;
} NmeAi;
typedef struct ActBeh {
     u8  pad00[0x44];
     s32 unk44;
     f32 unk48;
     u8  pad4C[0x4];
} UnkD0;
typedef struct ActStats {
     u8  pad00[0x2];
     s8  unk02;
     u8  pad03;
     s16 unk04;
     u8  pad06[0x2];
     u8  unk08;
     u8  pad09[0x27];
     s16 unk30;
} UnkD4;
typedef struct Plane {
     Vec3f unk00;
} Plane;
typedef struct UnkD8Elem {
     f32 unk00;
     u8  pad04[0x14];
     f32 unk18;
     u8  pad1C[0x2];
     u16 flags;
     u8  pad20[0x4];
} UnkD8Elem;
typedef struct ActCol {
     struct Plane *unk000[4];
     u8 pad010[0x4C];
     UnkD8Elem arr[8];
     u8 pad17C[0xC];
     u8 unk188;
     u8 pad189[0x2];
     u8 count;
} UnkD8;
typedef struct ActAnim {
     u8  pad00[0x8];
     s32 unk08;
} UnkDC;
typedef struct PrimObj {
     u8    pad00[0xC];
     Vec3f unk0C;
} PrimObj;
typedef struct Prim {
     u8   pad00[0x4];
     PrimObj *unk04;
     u8   pad08[0x10];
} Prim;
typedef struct MeshNode {
     u8   pad00[0x28];
     s32  count;
     Prim *unk2C[2];
     struct MeshNode *unk34;
     struct MeshNode *unk38;
     u8   pad3C[0x4];
} MeshNode;
typedef struct ActShad {
     f32   unk00;
     void *unk04;
} UnkCC;
typedef struct ActSkel {
     u8 pad00[0xC];
     MeshNode *unk0C;
} UnkC8;
typedef struct Unk300 {
     u8   pad000[0x20];
     s16  unk020;
     s8   unk022;
     u8   pad023[0x5];
     u32  unk028;
     u8   pad02C[0x8];
     Vec3f unk034;
     u8   pad040[0x18];
     Vec3f unk058;
     u8   pad064[0x10];
     f32  unk074;
     f32  unk078[0x9];
     Quat unk09C;
     u8   pad0AC[0x10];
     f32  unkBC;
     f32  unkC0;
     f32  unkC4;
     UnkC8 *unkC8;
     UnkCC *unkCC;
     UnkD0 *unkD0;
     UnkD4 *unkD4;
     UnkD8 *unkD8;
     UnkDC *unkDC;
     u8   pad0E0[4];
     NmeAi unkE4;
     SfxSlot unk2C8[2];
} Unk300;
typedef struct Unk5AC {
     u8     pad000[0x1E];
     s16    unk1E;
     u8     pad020[0x4D0];
     Actor *unk4F0;
     u8     pad4F4[0xB8];
} Unk5AC;
extern u8 D_802996A8[59];
extern Unk300 D_802996E8[];
typedef struct Unk164 {
     s32   unk00;
     Unk300 *unk04;
     u8    pad008[0x16];
     s8    unk1E;
     u8    pad01F[0x145];
} Unk164;
extern Unk5AC D_8028FBD8;
extern Unk164 D_8029F468;
extern UnkD0 D_801ED8F0[];
extern char D_80109D04[];
extern char D_80109D0C[];
extern s32   func_80148F10(Spread *box, Vec3f *p);
extern s32   func_80160E80(Unk300 *o, Vec3f *pos, f32 arg2);
extern s32   func_80193298(Unk300 *o, Vec3f *pos, f32 arg2, s32 flags);
extern s32   func_801936CC(Unk300 *o, Vec3f *pos, f32 arg2, s32 flags);
extern f32   sqrtf(f32 x);
extern void  func_80142928(Unk300 *o, u8 *name, f32 x, f32 y, f32 z, s32 arg5);
extern u8   *D_801F00A8[];
extern Actor D_802902D8;
extern Actor D_8029F978;
extern void  func_8016049C(Unk300 *o, f32 a, f32 b);
extern s32  sprintf(void *buf, void *fmt, ...);
extern void func_80133998(void *arg0, s32 arg1, u8 arg2, u8 arg3, f32 arg4);
extern void func_801B70F8(Vec3f *pos, s32 arg1, f32 arg2, f32 arg3);
extern void *func_801B66D4(s32 arg0, Vec3f *arg1, Vec3f *arg2, s32 arg3, s32 arg4);
extern f32   D_801F01A0;
extern Vec3f D_801ED3C4;
extern void func_801A9054(Unk300 *o, s32 arg1, s32 arg2);
extern void func_80178760(SfxSlot *s);
extern void func_8014932C(Vec3f *a, Vec3f *b);
extern void func_80178704(SfxSlot *s);
extern void func_80195794(Unk300 *o);
extern f32  func_8015B524(Vec3f *pos, void **arg1, void **arg2, UnkD8 *col);
extern Vec3f D_801EFDE8[];
extern void func_80195224(s32 idx);
extern void func_801ADDC4(Unk300 *o, s32 arg1, s32 arg2);
extern void func_80195D50(Unk300 *o);
extern f32  func_80147460(f32 y, f32 x);
extern void func_80133900(Unk300 *o);
extern void func_8015C840(Unk300 *o);
extern void func_801982F0(Unk300 *o);
extern void func_80197794(Unk300 *o, s32 arg1, s32 arg2);
extern void func_801764A8(void);
extern void func_80173F6C(s32 arg0);
extern void func_80191284(Unk300 *o, s32 idx);
extern void func_801919F4(Unk300 *o, s32 idx);
void func_80191794(Unk300 *o, f32 x, f32 y, f32 z, s32 arg4, f32 arg5, s32 arg6);
void func_8019149C(MeshNode *n);

s32 func_80192F84(Unk300 *o) {
    Vec3f v;
    void *sp20;
    void *sp24;
    s32 hit = 0;
    s32 i;
    f32 h;
    Plane *pl;

    if (o->unkE4.unk194 == 0) {
    if (o->unkE4.unk198 & 4) {
        return 0;
    }
    v = o->unk058;
    v.y = 0.0f;
    func_80149568(&v);
    v.x *= 20.0f;
    v.z *= 20.0f;
    v.x = o->unk034.x + v.x;
    v.y = o->unk034.y + v.y;
    v.z = o->unk034.z + v.z;
    h = func_8015B524(&v, &sp20, &sp24, NULL);
    if (o->unkD8->unk188 == 1) {
        if (o->unkE4.unk1C4 < h || h < o->unkE4.unk1C8) {
            if (o->unkD4->unk08 == 0) {
                hit = 1;
                o->unk058.x = o->unk058.y = o->unk058.z = 0.0f;
            }
        }
    }
    for (i = 0; i < 4; i++) {
        pl = o->unkD8->unk000[i];
        if (pl != NULL && pl->unk00.y < 0.8) {
            o->unk058.x = o->unk058.y = o->unk058.z = 0.0f;
            if (o->unk020 == 0x1C) {
                v = pl->unk00;
                v.x *= 2.0f;
                v.y *= 2.0f;
                v.z *= 2.0f;
                o->unk058 = v;
            } else {
                func_8014932C(&o->unk058, &pl->unk00);
            }
            hit = 1;
            break;
        }
    }
    if (!hit) {
        return 0;
    }
    if (!(o->unkE4.instr.unk28 & 0x1000)) {
        if (func_8014944C(o->unk078[4], o->unk078[1]) < 1.570796327) {
            o->unk078[4] = o->unk078[4] + 3.141592654;
        }
        o->unk078[4] = func_801496C8(o->unk078[4]);
    }
    o->unkE4.unk194 = 0x1E;
    return 1;
    }
    return 0;
}
