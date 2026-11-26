#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* Object 0x8015C350-0x80162BE0, built -O2 -G0 and assembled at -O1: the
 * actor layer -- list membership, motion, platform carrying, triggers and
 * teardown.  It owns rodata run 27 (ROM 0x81C0..0x8498), so every literal
 * below is written as a literal; the pool is the period assembler's, in
 * li.s/li.d order.  32 of its 36 functions are C.  Still assembly:
 * func_8015D020, func_8015E0A0 and func_80160EFC (not attempted) and
 * func_8015F098 (notes/nearmiss/func_8015F098_515of542_LCS.c).
 *
 * Seven functions here are `__inline` without `static` -- func_8015C4C8,
 * func_8015CA7C, func_8015CC70, func_80160728, func_80160830, func_801625F0
 * and func_801626EC.  Each exists out of line at its own address and is also
 * open-coded in a later function of this file, which is what a non-static
 * inline gives; none is open-coded in a function ABOVE its definition
 * (func_80160610 calls func_80160728 for real).
 *
 * The lower seam is the four-byte SN object record at 0x8015C34C (value
 * 0x00001700), which pads the previous object's .text up to the 16-byte
 * boundary at 0x8015C350; it lives in asm/main1c2.s because splat drops a
 * trailing data symbol that falls at the end of a `c` segment.  Two oracles
 * agree on that seam and neither was used to derive the other: run 26's
 * literals [0x80106EC4, 0x801071B4) are referenced only by functions below
 * 0x8015C34C, and run 27's first literal D_801071E4 = stamp + 0x24 exactly,
 * referenced by func_8015C350 -- the first function above the record.
 */

typedef struct {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
} Vec3f;

typedef struct { f32 x, y, z, w; } Quat;

typedef struct Img {
    /* 0x00 */ u8   pad00[0xC];
    /* 0x0C */ u16  unk0C;
    /* 0x0E */ u16  unk0E;
} Img;

typedef struct Spr {
    /* 0x00 */ u8   pad00[8];
    /* 0x08 */ Img *unk08;
    /* 0x0C */ Vec3f unk0C;
    /* 0x18 */ u8   pad18[5];
    /* 0x1D */ u8   unk1D;
    /* 0x1E */ u8   unk1E;
    /* 0x1F */ u8   unk1F;
    /* 0x20 */ u8   unk20;
    /* 0x21 */ u8   unk21;
    /* 0x22 */ s8   unk22;
    /* 0x23 */ s8   unk23;
    /* 0x24 */ u8   pad24[0x14];
} Spr;

typedef struct Elem {
    /* 0x00 */ Img *unk00;
    /* 0x04 */ Spr *unk04;
    /* 0x08 */ u8   pad08[6];
    /* 0x0E */ s16  unk0E;
    /* 0x10 */ s16  unk10;
    /* 0x12 */ u8   pad12[4];
    /* 0x16 */ u16  unk16;
} Elem;

/* The deform mesh a model node points at; only the buffer at +0x14 is touched
 * here (code_801425D0.c's `Mesh` has the rest). */
typedef struct Mesh {
    /* 0x00 */ u8    pad00[0x14];
    /* 0x14 */ void *unk14;
} Mesh;

/* One node of a model's binary tree: the same record code_801425D0.c walks
 * as `Node`.  unk04 is the node's name, printed with %s. */
typedef struct SceneObj {
    /* 0x00 */ u8   pad00[4];
    /* 0x04 */ char unk04[9];
    /* 0x0D */ u8   unk0D;
    /* 0x0E */ u8   pad0E[6];
    /* 0x14 */ Mesh *unk14;
    /* 0x18 */ u8   pad18[0x10];
    /* 0x28 */ s32  unk28;
    /* 0x2C */ Elem *unk2C;
    /* 0x30 */ u16  unk30;
    /* 0x32 */ u16  unk32;
    /* 0x34 */ struct SceneObj *unk34;
    /* 0x38 */ struct SceneObj *unk38;
} SceneObj;

typedef struct Holder {
    /* 0x00 */ u8   pad00[0xC];
    /* 0x0C */ SceneObj *unk0C;
} Holder;

/* A moving platform, the record code_8011AB30.c calls `Obj` (unk02C, unk0B4
 * and unk11C are the same members there). */
typedef struct PlatView {
    /* 0x00 */ u8  pad00[0x38];
    /* 0x38 */ f32 unk38[3];
    /* 0x44 */ f32 unk44[3];
} PlatView;

typedef struct PlatAnim {
    /* 0x00 */ u8  pad00[4];
    /* 0x04 */ f32 unk04;
} PlatAnim;

typedef struct Plat {
    /* 0x000 */ u8    pad000[0xC];
    /* 0x00C */ f32   unk00C;
    /* 0x010 */ u8    pad010[4];
    /* 0x014 */ s32   unk014;
    /* 0x018 */ u8    pad018[8];
    /* 0x020 */ struct Plat *unk020;
    /* 0x024 */ u8    pad024[8];
    /* 0x02C */ PlatView *unk02C;
    /* 0x030 */ PlatAnim *unk030;
    /* 0x034 */ u8    pad034[0x1C];
    /* 0x050 */ s32   unk050;
    /* 0x054 */ u8    pad054[8];
    /* 0x05C */ Vec3f unk05C;
    /* 0x068 */ f32   unk068;
    /* 0x06C */ u8    pad06C[0x48];
    /* 0x0B4 */ Vec3f unk0B4;
    /* 0x0C0 */ Vec3f unk0C0;
    /* 0x0CC */ u8    pad0CC[0x50];
    /* 0x11C */ Quat  unk11C;
    /* 0x12C */ u8    pad12C[0x14];
    /* 0x140 */ f32   unk140;
} Plat;

/* One collision sphere of an actor's "ActCol" block, stride 0x24. */
typedef struct Unk58 {
    /* 0x00 */ Vec3f unk00;
    /* 0x0C */ u8    pad0C[0xC];
    /* 0x18 */ f32   unk18;
    /* 0x1C */ f32   unk1C;
    /* 0x20 */ u8    pad20[2];
    /* 0x22 */ u16   unk22;
} Unk58;

typedef struct Floor {
    /* 0x00 */ u8 pad00[0x74];
    /* 0x74 */ u8 unk74;
} Floor;

typedef struct UnkD8 {
    /* 0x000 */ Floor *unk000;
    /* 0x004 */ u8    pad004[0x54];
    /* 0x058 */ Unk58 unk58[8];
    /* 0x178 */ Plat *unk178;
    /* 0x17C */ Plat *unk17C;
    /* 0x180 */ u8    pad180[0xB];
    /* 0x18B */ u8    unk18B;
} UnkD8;

/* What a collision surface's unk4C points at: the trigger a touching actor
 * may set off.  unk0C says which kinds of actor it applies to. */
typedef struct Trig {
    /* 0x00 */ Vec3f unk00;
    /* 0x0C */ u16   unk0C;
    /* 0x0E */ s16   unk0E;
    /* 0x10 */ s16   unk10;
    /* 0x12 */ s16   unk12;
    /* 0x14 */ Plat *unk14;
} Trig;

typedef struct Surf {
    /* 0x00 */ u8    pad00[0x4C];
    /* 0x4C */ Trig *unk4C;
} Surf;

/* An actor's "Act_Stats" block: unk04 is the state every `D_802903AC->unk04`
 * in the tree reads (0x802903AC is D_802902D8.unkD4). */
typedef struct Stats {
    /* 0x00 */ u8    pad00[3];
    /* 0x03 */ s8    unk03;
    /* 0x04 */ s16   unk04;
    /* 0x06 */ u8    pad06[6];
    /* 0x0C */ Trig *unk0C;
} Stats;

/* One row of the surface-material table at 0x801ED74C, stride 0x1C. */
typedef struct SurfType {
    /* 0x00 */ f32 unk00;
    /* 0x04 */ f32 unk04;
    /* 0x08 */ f32 unk08;
    /* 0x0C */ f32 unk0C;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ f32 unk14;
    /* 0x18 */ f32 unk18;
} SurfType;

/* An actor's "ActBeh" block. */
typedef struct Beh {
    /* 0x00 */ u8  pad00[0x18];
    /* 0x18 */ f32 unk18;
    /* 0x1C */ f32 unk1C;
    /* 0x20 */ u8  pad20[4];
    /* 0x24 */ s8  unk24[3];
    /* 0x28 */ f32 unk28;
} Beh;

/* The actor record, the same 0xE8 node as `Ent` in code_80155B90.c and
 * `Actor` in code_801425D0.c: three intrusive list links, then the motion
 * state, then the five sub-blocks func_80142700 allocates. */
typedef struct Ent {
    /* 0x00 */ struct Ent *unk00;
    /* 0x04 */ struct Ent *unk04;
    /* 0x08 */ struct Ent *unk08;
    /* 0x0C */ struct Ent *unk0C;
    /* 0x10 */ struct Ent *unk10;
    /* 0x14 */ struct Ent *unk14;
    /* 0x18 */ f32         unk18;
    /* 0x1C */ void       *unk1C;
    /* 0x20 */ s16         unk20;
    /* 0x22 */ u8          pad22[4];
    /* 0x26 */ s16         unk26;
    /* 0x28 */ s32         unk28;
    /* 0x2C */ struct Ent *unk2C;
    /* 0x30 */ f32         unk30;
    /* 0x34 */ Vec3f       unk34;
    /* 0x40 */ Vec3f       unk40;
    /* 0x4C */ u8          pad4C[0xC];
    /* 0x58 */ Vec3f       unk58;
    /* 0x64 */ u8          pad64[0xC];
    /* 0x70 */ f32         unk70;
    /* 0x74 */ f32         unk74;
    /* 0x78 */ f32         unk78[3];
    /* 0x84 */ f32         unk84[3];
    /* 0x90 */ f32         unk90[3];
    /* 0x9C */ Quat        unk9C;
    /* 0xAC */ Quat        unkAC;
    /* 0xBC */ Vec3f       unkBC;
    /* 0xC8 */ Holder     *unkC8;
    /* 0xCC */ void       *unkCC;
    /* 0xD0 */ Beh        *unkD0;
    /* 0xD4 */ Stats      *unkD4;
    /* 0xD8 */ UnkD8      *unkD8;
    /* 0xDC */ void       *unkDC;
    /* 0xE0 */ void       *unkE0;
    /* 0xE4 */ s32         unkE4;
} Ent;

typedef Ent Node;

extern Ent D_802902D8;
extern Ent D_8029F978;

extern Quat D_801ED3D0;
extern Vec3f D_801ED3C4;
extern s8   D_801EFC80[];
extern u8   D_8028FBFB;
extern s32  D_802901DC;
extern u8   D_801EEB60;
extern SurfType D_801ED74C[];
extern s16  D_802900DC;
extern Node D_80269F70;
extern Node D_8026A148;
extern Ent  D_8026A058;
extern u8   D_8025D578[];
extern Quat D_801ED3E0;

extern void  func_80148C3C(Quat *dst, Quat *src);
extern void  func_801488C0(Quat *dst, Quat *a, Quat *b);
extern void *func_8013FCDC(s32 size, s32 count, char *tag);
extern void  func_8014AC1C(Spr *arg0, s32 arg1);
extern void  func_8014ACB4(Spr *arg0);
extern void  func_80141720(void *arg0);
extern f32   sqrtf(f32 arg0);
extern f32   sinf(f32 arg0);
extern f32   cosf(f32 arg0);
extern s32   func_80147000(u32 n);
extern f32   func_80147460(f32 y, f32 x);
extern void  func_80149428(Vec3f *dst, Vec3f *a, Vec3f *b);
extern f32   func_8014944C(f32 a, f32 b);
extern void  func_80149568(Vec3f *v);
extern f32   func_801496C8(f32 a);
extern void  func_801470F8(Vec3f *dst, Vec3f *src);
extern f32   func_80147114(f32 x);
extern void  func_801490AC(Vec3f *dst, Vec3f *src, f32 angle);
extern void  func_8014915C(Vec3f *dst, Vec3f *src, f32 angle, s8 axis);
extern void  func_80149374(Vec3f *dst, Vec3f *a, Vec3f *b);
extern void  func_80149604(Vec3f *v);
extern void  func_801499A0(Vec3f *dst, Vec3f *src, Quat *q);
extern void  func_80139D70(s32 arg0);
extern void  func_80167604(s32 arg0);
extern void  func_8018D39C(s32 arg0);
extern void *func_801B66D4(s32 arg0, Vec3f *arg1, Vec3f *arg2, s32 arg3, s32 arg4);
extern void  func_80178134(s32 arg0, Vec3f *arg1, s32 arg2, s32 arg3);
extern s32   sprintf(void *buf, void *fmt, ...);

/* Forward declarations for functions defined in this file,
 * generated from the definitions so they cannot drift. */
void func_8015C350(Quat *arg0, f32 *arg1);
__inline s32 func_8015C4C8(void);
void func_8015C580(SceneObj *arg0);
void func_8015C758(void);
void func_8015C7C4(Node *arg0);
void func_8015C840(Node *arg0);
void func_8015C924(Ent *arg0);
__inline void func_8015CA7C(SceneObj *arg0, s32 arg1);
void func_8015CB44(Ent *arg0);
__inline void func_8015CC70(f32 *arg0, f32 *arg1);
void func_8015CD4C(f32 *arg0, f32 *arg1);
void func_8015CE38(Vec3f *arg0, Plat *arg1, Vec3f *arg2, s32 arg3);
void func_8015EE6C(Ent *arg0);
void func_8015F910(Vec3f *arg0, Vec3f *arg1, Vec3f *arg2, Vec3f *arg3, Vec3f *arg4, Quat *arg5, u8 arg6, s32 arg7, Plat *arg8, Plat *arg9);
void func_80160228(Ent *arg0, s32 arg1);
void func_8016049C(Ent *arg0, f32 arg1, f32 arg2);
void func_80160610(Ent *arg0, f32 arg1, f32 arg2);
__inline void func_80160728(Ent *arg0, f32 arg1);
__inline void func_80160830(Ent *arg0, f32 arg1);
void func_80160920(Ent *arg0, f32 arg1, f32 arg2, Quat *arg3, s32 arg4);
void func_80160B6C(Ent *arg0, Ent *arg1, f32 arg2, f32 arg3);
void func_80160CC4(Ent *arg0, Ent *arg1, f32 arg2, f32 arg3);
s32 func_80160E00(Ent *arg0, Ent *arg1, f32 arg2);
s32 func_80160E80(Ent *arg0, Vec3f *arg1, f32 arg2);
s32 func_8016225C(Ent *arg0, Surf *arg1);
__inline void func_801625F0(Ent *arg0, s32 arg1);
void func_80162694(SceneObj *arg0);
__inline void func_801626EC(SceneObj *arg0);
void func_801627AC(Ent *arg0);
void func_801628F4(Ent *arg0, Vec3f *arg1, f32 arg2, f32 arg3, f32 arg4, s32 arg5);
void func_80162A38(Ent *arg0, Vec3f *arg1, f32 arg2, f32 arg3, Quat *arg4, s32 arg5);
void func_80162B60(Ent *arg0);

/* The head of this object's .rodata run (rcsid run 27, ROM 0x81C0..0x8498):
 * the unreferenced "$Revision:" pair every source file in this ROM emits.
 * Nothing points at it, so splat cannot place it by migration; it has to lead
 * the file's rodata by hand or every later literal in the run is emitted 0x24
 * bytes early. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_8015C350/D_801071C0.s")

void func_8015C350(Quat *arg0, f32 *arg1) {
    Quat sp10;
    Quat sp20;
    s32 i;

    *arg0 = D_801ED3D0;
    for (i = 0; i < 3; i++) {
        if (arg1[D_801EFC80[i]] != 0.0f) {
            switch (D_801EFC80[i]) {
            case 0:
                sp10.x = 1.0f;
                sp10.y = 0.0f;
                sp10.z = 0.0f;
                break;
            case 1:
                sp10.x = 0.0f;
                sp10.y = 1.0f;
                sp10.z = 0.0f;
                break;
            case 2:
                sp10.x = 0.0f;
                sp10.y = 0.0f;
                sp10.z = 1.0f;
                break;
            }
            sp10.w = arg1[D_801EFC80[i]];
            func_80148C3C(&sp20, &sp10);
            func_801488C0(arg0, arg0, &sp20);
        }
    }
}

/* Is Glover, with the ball in hand, in one of the states that hold him in
 * place?  `__inline` without `static`: out of line here and open-coded in
 * func_8016225C. */
__inline s32 func_8015C4C8(void) {
    s16 var;

    if (D_8028FBFB == 0 && D_8029F978.unk2C == &D_802902D8) {
        var = D_802902D8.unkD4->unk04;
        if (var == 3 || var == 5) {
            return 1;
        }
        if (var == 11 || var == 12) {
            return 1;
        }
        if (var == 14 || var == 15) {
            return 1;
        }
        if (var == 16 || var == 43) {
            return 1;
        }
        if (var == 33) {
            return 1;
        }
    }
    return 0;
}

void func_8015C580(SceneObj *arg0) {
    s32 i;
    Spr *sp;

    if (arg0->unk28 > 0) {
        for (i = 0; i < arg0->unk28; i++) {
            sp = (Spr *)func_8013FCDC(0x38, 1, "Obj_Sprite");
            sp->unk08 = arg0->unk2C[i].unk00;
            sp->unk0C = D_801ED3C4;
            if ((arg0->unk2C[i].unk16 & 8) == 0) {
                arg0->unk2C[i].unk16 |= 8;
                if (sp->unk08->unk0C == 0x10) {
                    arg0->unk2C[i].unk0E = arg0->unk2C[i].unk0E * 2;
                }
                if (sp->unk08->unk0E == 0x10) {
                    arg0->unk2C[i].unk10 = arg0->unk2C[i].unk10 * 2;
                }
            }
            sp->unk1F = 0xFF;
            sp->unk1E = 0xFF;
            sp->unk1D = 0xFF;
            sp->unk20 = 0x80;
            if (arg0->unk0D < 0xFF) {
                sp->unk21 = 1;
            } else {
                sp->unk21 = 0;
            }
            sp->unk22 = -sp->unk08->unk0C / 2;
            sp->unk23 = -sp->unk08->unk0E / 2;
            func_8014AC1C(sp, 0);
            arg0->unk2C[i].unk04 = sp;
        }
    }
    if (arg0->unk34 != 0) {
        func_8015C580(arg0->unk34);
    }
    if (arg0->unk38 != 0) {
        func_8015C580(arg0->unk38);
    }
}

void func_8015C758(void) {
    D_8026A148.unkE4 = 0;
    D_8026A148.unk00 = D_8026A148.unk04 = &D_8026A148;
    D_8026A058.unkE4 = 0;
    D_8026A058.unk08 = D_8026A058.unk0C = &D_8026A058;
    D_80269F70.unkE4 = 0;
    D_80269F70.unk10 = D_80269F70.unk14 = &D_80269F70;
    D_80269F70.unk18 = 0.0f;
}

void func_8015C7C4(Node *arg0) {
    Node *p;

    if (D_80269F70.unkE4 != 0) {
        for (p = &D_80269F70; p != D_80269F70.unk14; p = p->unk10) {
            if (arg0->unk18 < p->unk18) {
                break;
            }
        }
    } else {
        p = &D_80269F70;
    }
    D_80269F70.unkE4 += 1;
    arg0->unk10 = p;
    arg0->unk14 = p->unk14;
    p->unk14->unk10 = arg0;
    p->unk14 = arg0;
}

void func_8015C840(Node *arg0) {
    Node *p;
    Node *q;
    SceneObj *o;

    p = D_8026A148.unk00;
    if (arg0->unk00 == 0) {
        if ((arg0->unk28 & 4) == 0) {
            q = D_8026A058.unk08;
            D_8026A058.unkE4 += 1;
            arg0->unk08 = q;
            arg0->unk0C = q->unk0C;
            q->unk0C->unk08 = arg0;
            q->unk0C = arg0;
        }
        if (arg0->unkC8 != 0) {
            o = arg0->unkC8->unk0C;
            if ((o->unk32 & 2) != 0) {
                p = &D_8026A148;
            }
            if (o != 0) {
                func_8015C580(o);
            }
        }
        D_8026A148.unkE4 += 1;
        arg0->unk00 = p;
        arg0->unk04 = p->unk04;
        p->unk04->unk00 = arg0;
        p->unk04 = arg0;
    }
}

/* Recompute the actor's bounding radius from its collision spheres: the
 * farthest reach of any sphere, measured from the actor for spheres flagged
 * 0x10 (which are in world space) and from the origin for the rest.
 *
 * The subtraction goes through pointers to the two vectors, which is what the
 * ROM's operand order says: `&spheres[i].pos` is pointer arithmetic, so the
 * scaled index comes first in the address add (addu $v0,$s1,$v0), where a
 * plain spheres[i].pos.y puts the base first as the flag test above does. */
#define VEC3F_SUB(d, a, b) \
    ((d)->x = (a)->x - (b)->x, (d)->y = (a)->y - (b)->y, (d)->z = (a)->z - (b)->z)

void func_8015C924(Ent *arg0) {
    Vec3f d;
    f32 max;
    f32 r;
    s32 i;

    max = 0.0f;
    for (i = 0; i < arg0->unkD8->unk18B; i++) {
        if (arg0->unkD8->unk58[i].unk22 & 0x10) {
            VEC3F_SUB(&d, &arg0->unk34, &arg0->unkD8->unk58[i].unk00);
            r = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
        } else {
            r = sqrtf(arg0->unkD8->unk58[i].unk00.x * arg0->unkD8->unk58[i].unk00.x +
                      arg0->unkD8->unk58[i].unk00.y * arg0->unkD8->unk58[i].unk00.y +
                      arg0->unkD8->unk58[i].unk00.z * arg0->unkD8->unk58[i].unk00.z);
        }
        r += arg0->unkD8->unk58[i].unk18;
        if (max < r) {
            max = r;
        }
    }
    arg0->unk30 = max;
}

/* Unlink every sprite of a model tree from the draw list, and with arg1 set
 * free them too.  `__inline` without `static`: the ROM has this out of line
 * here and also open-coded once in func_8015CB44, with the arg1 test folded
 * away and the two recursive calls left as calls. */
__inline void func_8015CA7C(SceneObj *arg0, s32 arg1) {
    s32 i;

    if (arg0->unk2C != 0) {
        for (i = 0; i < arg0->unk28; i++) {
            if (arg0->unk2C[i].unk04 != 0) {
                func_8014ACB4(arg0->unk2C[i].unk04);
            }
            if (arg1 != 0) {
                func_80141720(&arg0->unk2C[i].unk04);
            }
        }
    }
    if (arg0->unk34 != 0) {
        func_8015CA7C(arg0->unk34, arg1);
    }
    if (arg0->unk38 != 0) {
        func_8015CA7C(arg0->unk38, arg1);
    }
}

/* Take an actor off the two lists func_8015C840 put it on and unlink its
 * model's sprites.  The counts are the sentinels' own unkE4, addressed as
 * members (one `la` and two uses at 0($v1)). */
void func_8015CB44(Ent *arg0) {
    if (arg0->unk00 != 0) {
        arg0->unk04->unk00 = arg0->unk00;
        arg0->unk00->unk04 = arg0->unk04;
        D_8026A148.unkE4 -= 1;
        arg0->unk00 = 0;
    }
    if (arg0->unk08 != 0) {
        arg0->unk0C->unk08 = arg0->unk08;
        arg0->unk08->unk0C = arg0->unk0C;
        D_8026A058.unkE4 -= 1;
        arg0->unk08 = 0;
    }
    if (arg0->unkC8 != 0) {
        if (arg0->unkC8->unk0C != 0) {
            func_8015CA7C(arg0->unkC8->unk0C, 0);
        }
    }
}

/* Add arg1 to arg0 where they oppose; otherwise take, per axis, whichever is
 * larger in arg1's direction.  The vectors are indexed as arrays: the ROM's
 * loop bound is a signed `slt` on the walking pointer, which is what loop.c
 * leaves of an `s32 i < 3` once the counter is eliminated.  `__inline`
 * without `static`: func_8015F910 carries a copy. */
__inline void func_8015CC70(f32 *arg0, f32 *arg1) {
    s32 i;

    if (arg0[0] * arg1[0] + arg0[1] * arg1[1] + arg0[2] * arg1[2] < 0.0f) {
        arg0[0] += arg1[0];
        arg0[1] += arg1[1];
        arg0[2] += arg1[2];
    } else {
        for (i = 0; i < 3; i++) {
            if ((0.0f < arg1[i] && arg0[i] < arg1[i]) || (arg1[i] < 0.0f && arg1[i] < arg0[i])) {
                arg0[i] = arg1[i];
            }
        }
    }
}

/* The counterpart: subtract arg1 from arg0, cancelling any axis on which
 * arg0 already runs past arg1 in arg1's direction. */
void func_8015CD4C(f32 *arg0, f32 *arg1) {
    s32 i;

    if (arg0[0] * arg1[0] + arg0[1] * arg1[1] + arg0[2] * arg1[2] < 0.0f) {
        arg0[0] -= arg1[0];
        arg0[1] -= arg1[1];
        arg0[2] -= arg1[2];
    } else {
        for (i = 0; i < 3; i++) {
            if ((0.0f < arg1[i] && arg0[i] < arg1[i]) || (arg1[i] < 0.0f && arg1[i] < arg0[i])) {
                arg0[i] = 0.0f;
            } else {
                arg0[i] -= arg1[i];
            }
        }
    }
}

/* The velocity a platform imparts to something at arg2, stored into arg0
 * (arg3) or added to it.  A platform with no pull just hands over its own
 * motion, turned by its orientation when it has a parent; one with a pull
 * (unk068) drags toward (positive) or away from its centre on the ground
 * plane, never faster than the pull and never past the centre. */
void func_8015CE38(Vec3f *arg0, Plat *arg1, Vec3f *arg2, s32 arg3) {
    Vec3f v;
    f32 len;

    if (arg1->unk068 == 0.0f) {
        if (arg1->unk02C != 0) {
            func_801499A0(&v, &arg1->unk05C, &arg1->unk11C);
        } else {
            v = arg1->unk05C;
        }
    } else {
        func_80149374(&v, &arg1->unk0B4, &arg1->unk05C);
        func_80149428(&v, &v, arg2);
        len = sqrtf(v.x * v.x + v.z * v.z);
        if (len == 0.0f) {
            return;
        }
        v.x *= 1.0f / len;
        v.z *= 1.0f / len;
        if (0.0f < arg1->unk068) {
            len = (arg1->unk068 < len) ? arg1->unk068 : len;
        } else {
            len = (arg1->unk068 < -len) ? -len : arg1->unk068;
        }
        v.x *= len;
        v.z *= len;
        v.y = 0.0f;
    }
    if (arg3 != 0) {
        *arg0 = v;
    } else {
        arg0->x += v.x;
        arg0->y += v.y;
        arg0->z += v.z;
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8015C350/func_8015D020.s")
#pragma GLOBAL_ASM("asm/nonmatchings/code_8015C350/func_8015E0A0.s")
/* One tick of an actor's motion: move by the velocity, damp each axis, then
 * turn -- by the spin quaternion under flag 0x4000, otherwise each Euler
 * angle by its own rate, steering toward its target where the behaviour
 * block asks for it.
 *
 * The three position/velocity vectors are walked as arrays (the ROM's loop
 * is one pointer compared against arg0 + 0xC, and `i == 1` survives as a
 * compare against arg0 + 4).  The floor-friction term divides by
 * `(k < 1.0f) ? 1.0f : k`: fold distributes the divide over the ?: and
 * evaluates the dividend once, which is the ROM's sub.s in the branch's delay
 * slot with the div.s on one side only. */
void func_8015EE6C(Ent *arg0) {
    Quat q;
    s32 i;

    for (i = 0; i < 3; i++) {
        (&arg0->unk40.x)[i] = (&arg0->unk34.x)[i];
        (&arg0->unk34.x)[i] += (&arg0->unk58.x)[i];
        if (arg0->unkD8 != 0 && arg0->unkD8->unk000 == 0 &&
            (arg0->unk20 != 4 || (arg0->unk28 & 0x200000)) && arg0->unk20 != 0) {
            (&arg0->unk58.x)[i] *= 1.0f - (1.0f - arg0->unkD0->unk18) / 4.0f;
        } else if (i == 1 && !(arg0->unk28 & 0x8000)) {
            (&arg0->unk58.x)[i] *= arg0->unkD0->unk18;
        } else if (arg0->unkD8 != 0 && arg0->unkD8->unk000 != 0) {
            (&arg0->unk58.x)[i] *=
                1.0f - (1.0f - arg0->unk70) / ((D_801ED74C[arg0->unkD8->unk000->unk74].unk00 < 1.0f)
                                                   ? 1.0f
                                                   : D_801ED74C[arg0->unkD8->unk000->unk74].unk00);
        } else {
            (&arg0->unk58.x)[i] *= arg0->unk70;
        }
    }
    if (arg0->unk28 & 0x4000) {
        func_80148C3C(&q, &arg0->unkAC);
        func_801488C0(&arg0->unk9C, &q, &arg0->unk9C);
        arg0->unkAC.w *= arg0->unkD0->unk1C;
    } else {
        for (i = 0; i < 3; i++) {
            arg0->unk78[i] += arg0->unk90[i];
            arg0->unk78[i] = func_801496C8(arg0->unk78[i]);
            if (arg0->unkD0->unk24[i] != 0) {
                func_80160228(arg0, i);
            }
            arg0->unk90[i] *= arg0->unkD0->unk1C;
            if (D_801EEB60 == 0) {
                arg0->unk90[i] = 0.0f;
            }
        }
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8015C350/func_8015F098.s")
/* Carry something along with the platform it stands on (arg8) or hangs from
 * (arg9): add the platform's pull (func_8015CE38), then its own movement
 * since last frame and that of every parent, then turn the position -- and
 * the velocity arg2, and the facing arg3/arg4 or the orientation arg5 --
 * about the platform's origin by however far each of its three angles
 * moved.  A platform with unk050 set or flags 0xA000 turns about all three
 * axes in turn; any other about the one axis that changed.
 *
 * What the ROM decided:
 *  - func_8015CC70 is open-coded at 0x8015FABC while func_8015CD4C beside it
 *    is a call, so the first is `__inline` and the second is not.
 *  - `pl` is assigned in two arms, tested through arg8 and arg9 themselves
 *    (bnez $s0 / beqz $s4, with the copies in the delay slots).  Written
 *    `pl = arg8; if (pl == 0) ...` it shares arg8's register and the copy
 *    disappears (541/582 LCS).
 *  - the single-axis scan fills sp10 through an index, `sp10[n++]`; a walking
 *    `f32 *p` is the same instructions with the three loop registers
 *    permuted (572/582).  sp10's length is only known modulo 8 bytes.
 *  - the prototype above is kept on one line: tools/asm_processor.py takes
 *    the first line that names a function and does not end in `;` for its
 *    definition, and a wrapped prototype moved this function to the head of
 *    .text. */
void func_8015F910(Vec3f *arg0, Vec3f *arg1, Vec3f *arg2, Vec3f *arg3, Vec3f *arg4, Quat *arg5,
                   u8 arg6, s32 arg7, Plat *arg8, Plat *arg9) {
    f32 sp10[3];
    Quat sp20;
    Vec3f sp30;
    Vec3f sp40;
    Plat *pl;
    Plat *up;
    f32 len;
    f32 ang;
    s32 n;
    s32 axis;
    s32 i;

    if (arg8 != 0 && (arg8->unk014 & 0x200)) {
        if (arg8->unk02C != 0) {
            sp30.x = arg0->x - arg8->unk0B4.x;
            sp30.y = arg0->y - arg8->unk0B4.y;
            sp30.z = arg0->z - arg8->unk0B4.z;
            func_801490AC(&sp30, &sp30, arg8->unk02C->unk38[1] - arg8->unk02C->unk44[1]);
            arg1->x = sp30.x + arg8->unk0B4.x;
            arg1->y = sp30.y + arg8->unk0B4.y;
            arg1->z = sp30.z + arg8->unk0B4.z;
        } else {
            *arg1 = *arg0;
        }
        func_8015CE38(&sp40, arg8, arg0, 1);
        arg0->x += sp40.x;
        arg0->y += sp40.y;
        arg0->z += sp40.z;
        if (arg9 != arg8) {
            func_8015CD4C(&arg2->x, &sp40.x);
        }
    }
    if (arg9 != 0 && arg8 != arg9 && (arg9->unk014 & 0x200)) {
        func_8015CE38(&sp40, arg9, arg0, 1);
        func_8015CC70(&arg2->x, &sp40.x);
    }
    if (arg8 != 0) {
        pl = arg8;
    } else if (arg9 != 0) {
        pl = arg9;
    } else {
        return;
    }
    if (-10.0f < pl->unk0B4.y - pl->unk0C0.y) {
        arg0->x += pl->unk0B4.x;
        arg0->y += pl->unk0B4.y;
        arg0->z += pl->unk0B4.z;
        arg0->x -= pl->unk0C0.x;
        arg0->y -= pl->unk0C0.y;
        arg0->z -= pl->unk0C0.z;
        for (up = pl->unk020; up != 0; up = up->unk020) {
            arg0->x += up->unk0B4.x;
            arg0->y += up->unk0B4.y;
            arg0->z += up->unk0B4.z;
            arg0->x -= up->unk0C0.x;
            arg0->y -= up->unk0C0.y;
            arg0->z -= up->unk0C0.z;
        }
        if (pl->unk050 != 0 || (pl->unk014 & 0xA000)) {
            if (pl->unk02C->unk38[1] != pl->unk02C->unk44[1]) {
                func_801490AC(arg2, arg2, pl->unk02C->unk38[1] - pl->unk02C->unk44[1]);
                if (!(arg7 & 0x20)) {
                    arg3->y += pl->unk02C->unk38[1] - pl->unk02C->unk44[1];
                    arg4->y += pl->unk02C->unk38[1] - pl->unk02C->unk44[1];
                }
                sp10[0] = arg0->x - pl->unk0B4.x;
                sp10[1] = arg0->z - pl->unk0B4.z;
                len = sqrtf(sp10[0] * sp10[0] + sp10[1] * sp10[1]);
                ang = func_801496C8(func_80147460(sp10[1], sp10[0]) -
                                    (pl->unk02C->unk38[1] - pl->unk02C->unk44[1]));
                sp10[0] = len * cosf(ang);
                sp10[1] = len * sinf(ang);
                arg0->x = sp10[0] + pl->unk0B4.x;
                arg0->z = sp10[1] + pl->unk0B4.z;
            }
            if (pl->unk02C->unk38[0] != pl->unk02C->unk44[0]) {
                sp30.x = arg0->x - pl->unk0B4.x;
                sp30.y = arg0->y - pl->unk0B4.y;
                sp30.z = arg0->z - pl->unk0B4.z;
                func_8014915C(&sp30, &sp30, -pl->unk02C->unk38[1], 1);
                sp10[0] = sp30.y;
                sp10[1] = sp30.z;
                len = sqrtf(sp10[0] * sp10[0] + sp10[1] * sp10[1]);
                ang = func_801496C8(func_80147460(sp10[1], sp10[0]) +
                                    (pl->unk02C->unk38[0] - pl->unk02C->unk44[0]));
                sp10[0] = len * cosf(ang);
                sp10[1] = len * sinf(ang);
                sp30.y = sp10[0];
                sp30.z = sp10[1];
                func_8014915C(&sp30, &sp30, pl->unk02C->unk38[1], 1);
                arg0->x = pl->unk0B4.x + sp30.x;
                arg0->y = pl->unk0B4.y + sp30.y;
                arg0->z = pl->unk0B4.z + sp30.z;
            }
            if (pl->unk02C->unk38[2] != pl->unk02C->unk44[2]) {
                sp30.x = arg0->x - pl->unk0B4.x;
                sp30.y = arg0->y - pl->unk0B4.y;
                sp30.z = arg0->z - pl->unk0B4.z;
                func_8014915C(&sp30, &sp30, -pl->unk02C->unk38[1], 1);
                sp10[0] = sp30.x;
                sp10[1] = sp30.y;
                len = sqrtf(sp10[0] * sp10[0] + sp10[1] * sp10[1]);
                ang = func_801496C8(func_80147460(sp10[1], sp10[0]) +
                                    (pl->unk02C->unk38[2] - pl->unk02C->unk44[2]));
                sp10[0] = len * cosf(ang);
                sp10[1] = len * sinf(ang);
                sp30.x = sp10[0];
                sp30.y = sp10[1];
                func_8014915C(&sp30, &sp30, pl->unk02C->unk38[1], 1);
                arg0->x = pl->unk0B4.x + sp30.x;
                arg0->y = pl->unk0B4.y + sp30.y;
                arg0->z = pl->unk0B4.z + sp30.z;
            }
        } else if (pl->unk02C != 0) {
            if (pl->unk02C->unk38[1] != pl->unk02C->unk44[1]) {
                func_801490AC(arg2, arg2, pl->unk02C->unk38[1] - pl->unk02C->unk44[1]);
                if (arg7 & 0x4000) {
                    D_801ED3E0.w = pl->unk02C->unk38[1] - pl->unk02C->unk44[1];
                    func_80148C3C(&sp20, &D_801ED3E0);
                    func_801488C0(arg5, &sp20, arg5);
                } else if (arg6 != 0) {
                    arg3->y += pl->unk02C->unk38[1] - pl->unk02C->unk44[1];
                    arg4->y += pl->unk02C->unk38[1] - pl->unk02C->unk44[1];
                }
            }
            axis = 10;
            n = 0;
            for (i = 0; i < 3; i++) {
                if (pl->unk02C->unk38[i] == pl->unk02C->unk44[i]) {
                    sp10[n++] = (&arg0->x)[i] - (&pl->unk0B4.x)[i];
                } else {
                    axis = i;
                }
            }
            if (axis != 10) {
                sp30.x = arg0->x - pl->unk0B4.x;
                sp30.y = arg0->y - pl->unk0B4.y;
                sp30.z = arg0->z - pl->unk0B4.z;
                func_8014915C(&sp30, &sp30, pl->unk02C->unk38[axis] - pl->unk02C->unk44[axis], axis);
                arg0->x = pl->unk0B4.x + sp30.x;
                arg0->y = pl->unk0B4.y + sp30.y;
                arg0->z = pl->unk0B4.z + sp30.z;
            }
        }
    }
}

/* Steer Euler angle arg1 toward its target the short way round, by at most
 * the behaviour block's turn rate and by the whole remaining difference
 * (halved for mode 1's divisor of 2) once that is smaller.
 *
 * Each step is one assignment with the choice inside it.  Written as an
 * if/else over two assignments the store address is not held in its own
 * register across the second func_8014944C call (the ROM's $s0 = $s3 copy in
 * the branch's delay slot) and the function comes out 4 words long. */
void func_80160228(Ent *arg0, s32 arg1) {
    f32 div;
    f32 cur;

    div = 1.0f;
    if (arg0->unkD0->unk24[arg1] == 1) {
        div = 2.0f;
    }
    arg0->unk84[arg1] = func_801496C8(arg0->unk84[arg1]);
    if (func_8014944C(arg0->unk78[arg1], arg0->unk84[arg1]) <= 0.01) {
        arg0->unk78[arg1] = arg0->unk84[arg1];
    } else {
        cur = arg0->unk78[arg1];
        if (cur < arg0->unk84[arg1]) {
            if (arg0->unk84[arg1] - cur > 3.141592654) {
                arg0->unk78[arg1] =
                    cur - ((arg0->unkD0->unk28 > func_8014944C(cur, arg0->unk84[arg1]) / div)
                               ? func_8014944C(arg0->unk78[arg1], arg0->unk84[arg1]) / div
                               : arg0->unkD0->unk28);
            } else {
                arg0->unk78[arg1] =
                    cur + ((arg0->unkD0->unk28 > func_8014944C(cur, arg0->unk84[arg1]) / div)
                               ? func_8014944C(arg0->unk78[arg1], arg0->unk84[arg1]) / div
                               : arg0->unkD0->unk28);
            }
        } else if (arg0->unk84[arg1] < cur) {
            if (cur - arg0->unk84[arg1] > 3.141592654) {
                arg0->unk78[arg1] =
                    cur + ((arg0->unkD0->unk28 > func_8014944C(cur, arg0->unk84[arg1]) / div)
                               ? func_8014944C(arg0->unk78[arg1], arg0->unk84[arg1]) / div
                               : arg0->unkD0->unk28);
            } else {
                arg0->unk78[arg1] =
                    cur - ((arg0->unkD0->unk28 > func_8014944C(cur, arg0->unk84[arg1]) / div)
                               ? func_8014944C(arg0->unk78[arg1], arg0->unk84[arg1]) / div
                               : arg0->unkD0->unk28);
            }
        }
    }
    arg0->unk78[arg1] = func_801496C8(arg0->unk78[arg1]);
}

/* Accelerate the actor by arg1 along its own heading and cap the ground
 * (XZ) speed at arg2.
 *
 * The XZ length is written back into arg1.  The ROM keeps it in $f22 -- a
 * callee-saved register although no call follows, and the one arg1 lived in
 * -- and a separate local lands in $f0 with the two parameters swapped
 * between $f20 and $f22 (36/93). */
void func_8016049C(Ent *arg0, f32 arg1, f32 arg2) {
    f32 ang;

    ang = arg0->unk78[1];
    arg0->unk58.x += arg1 * sinf(ang);
    arg0->unk58.z += arg1 * cosf(ang);
    arg0->unk74 = sqrtf(arg0->unk58.x * arg0->unk58.x + arg0->unk58.y * arg0->unk58.y +
                        arg0->unk58.z * arg0->unk58.z);
    if (!(arg0->unk28 & 0x1000000)) {
        arg1 = sqrtf(arg0->unk58.x * arg0->unk58.x + arg0->unk58.z * arg0->unk58.z);
        if (arg2 < arg1) {
            arg0->unk58.x *= arg2 / arg1;
            arg0->unk58.z *= arg2 / arg1;
            arg0->unk74 = sqrtf(arg0->unk58.x * arg0->unk58.x + arg0->unk58.y * arg0->unk58.y +
                                arg0->unk58.z * arg0->unk58.z);
        }
    }
}

/* Accelerate the actor by arg1 along the way it faces -- its quaternion when
 * flag 0x4000 says it has one, otherwise pitch then yaw -- and cap the speed
 * at arg2.  func_80160728 is defined below this, so here it is a real call.
 *
 * `v.y = v.x = 0.0f`: the ROM stores the zero from an FP register, x first
 * (mtc1 $zero,$f0 / swc1 0x10 / swc1 0x14).  Two plain statements store
 * $zero directly, and the chain the other way round stores y first.  The yaw
 * is read before the pitch call and held in $f20 across it. */
void func_80160610(Ent *arg0, f32 arg1, f32 arg2) {
    Vec3f v;
    f32 ang;

    v.y = v.x = 0.0f;
    v.z = 1.0f;
    if (arg0->unk28 & 0x4000) {
        func_801499A0(&v, &v, &arg0->unk9C);
    } else {
        ang = arg0->unk78[1];
        func_8014915C(&v, &v, arg0->unk78[0], 0);
        func_801490AC(&v, &v, ang);
    }
    v.x *= arg1;
    v.y *= arg1;
    v.z *= arg1;
    arg0->unk58.x += v.x;
    arg0->unk58.y += v.y;
    arg0->unk58.z += v.z;
    func_80160728(arg0, arg2);
}

/* Refresh the actor's speed (unk74) from its velocity and, unless flag
 * 0x1000000 exempts it, scale the velocity down to arg1.  The three divides
 * are written out: the ROM re-reads unk74 for the second and third.
 *
 * This and func_80160830 are `__inline` without `static`: both exist here out
 * of line and are open-coded in func_80160920, func_80160B6C and
 * func_80160CC4 below, while func_80160610 above them makes a real call. */
__inline void func_80160728(Ent *arg0, f32 arg1) {
    arg0->unk74 = sqrtf(arg0->unk58.x * arg0->unk58.x + arg0->unk58.y * arg0->unk58.y +
                        arg0->unk58.z * arg0->unk58.z);
    if (!(arg0->unk28 & 0x1000000) && arg1 < arg0->unk74) {
        arg0->unk58.x *= arg1 / arg0->unk74;
        arg0->unk58.y *= arg1 / arg0->unk74;
        arg0->unk58.z *= arg1 / arg0->unk74;
        arg0->unk74 = sqrtf(arg0->unk58.x * arg0->unk58.x + arg0->unk58.y * arg0->unk58.y +
                            arg0->unk58.z * arg0->unk58.z);
    }
}

/* The ground-plane form: only the XZ speed is tested and only x and z are
 * scaled, by arg1 over the 3D speed already in unk74. */
__inline void func_80160830(Ent *arg0, f32 arg1) {
    if (!(arg0->unk28 & 0x1000000) &&
        arg1 < sqrtf(arg0->unk58.x * arg0->unk58.x + arg0->unk58.z * arg0->unk58.z)) {
        arg0->unk58.x *= arg1 / arg0->unk74;
        arg0->unk58.z *= arg1 / arg0->unk74;
        arg0->unk74 = sqrtf(arg0->unk58.x * arg0->unk58.x + arg0->unk58.y * arg0->unk58.y +
                            arg0->unk58.z * arg0->unk58.z);
    }
}

/* The same push along an arbitrary orientation, capped in 3D (arg4) or on
 * the ground plane; both caps are open-coded here. */
void func_80160920(Ent *arg0, f32 arg1, f32 arg2, Quat *arg3, s32 arg4) {
    Vec3f v;

    v.y = v.x = 0.0f;
    v.z = 1.0f;
    func_801499A0(&v, &v, arg3);
    v.x *= arg1;
    v.y *= arg1;
    v.z *= arg1;
    arg0->unk58.x += v.x;
    arg0->unk58.y += v.y;
    arg0->unk58.z += v.z;
    if (arg4 != 0) {
        func_80160728(arg0, arg2);
    } else {
        func_80160830(arg0, arg2);
    }
}

/* Push arg1 by arg2 along arg0's heading, capped at arg3 in 3D ... */
void func_80160B6C(Ent *arg0, Ent *arg1, f32 arg2, f32 arg3) {
    arg1->unk58.x += arg2 * sinf(arg0->unk78[1]);
    arg1->unk58.z += arg2 * cosf(arg0->unk78[1]);
    func_80160728(arg1, arg3);
}

/* ... and capped on the ground plane only. */
void func_80160CC4(Ent *arg0, Ent *arg1, f32 arg2, f32 arg3) {
    arg1->unk58.x += arg2 * sinf(arg0->unk78[1]);
    arg1->unk58.z += arg2 * cosf(arg0->unk78[1]);
    func_80160830(arg1, arg3);
}

/* Is arg1 within arg2 radians of straight ahead of arg0?  func_80149428
 * leaves the XZ offset in d, func_80147460 turns it into a bearing. */
s32 func_80160E00(Ent *arg0, Ent *arg1, f32 arg2) {
    Vec3f d;

    func_80149428(&d, &arg1->unk34, &arg0->unk34);
    if (func_8014944C(arg0->unk78[1], func_801496C8(func_80147460(d.x, d.z))) < arg2) {
        return 1;
    }
    return 0;
}

/* The same test against a bare position. */
s32 func_80160E80(Ent *arg0, Vec3f *arg1, f32 arg2) {
    Vec3f d;

    func_80149428(&d, arg1, &arg0->unk34);
    if (func_8014944C(arg0->unk78[1], func_801496C8(func_80147460(d.x, d.z))) < arg2) {
        return 1;
    }
    return 0;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8015C350/func_80160EFC.s")
/* An actor has touched a surface: if the surface carries a live trigger that
 * applies to this kind of actor in Glover's current state, arm it in the
 * actor's stats block (and in Glover's and the ball's when one stands in for
 * the other) and play the trigger sound.  Returns whether it fired.
 *
 * Glover is D_802902D8 and the ball D_8029F978, both actor records, and the
 * ROM says the words this function reaches are their members rather than
 * free-standing globals: `D_802902D8.unk28 &= ~0x40` forms the address once
 * and uses 0($v0) twice, and D_802902D8.unkD4 is re-read after the word
 * store through it at 0x801624F0, which a bare scalar pointer would survive.
 * func_8015C4C8 is open-coded at 0x801622A4. */
s32 func_8016225C(Ent *arg0, Surf *arg1) {
    Trig *t;

    if (arg1->unk4C != 0) {
        if (arg1->unk4C->unk0E != 1) {
            return 0;
        }
        t = arg1->unk4C;
        if ((arg0->unk20 == 1 && (t->unk0C & 2) && !func_8015C4C8() &&
             D_802902D8.unkD4->unk04 != 0x14 && D_802902D8.unkD4->unk04 != 6) ||
            (arg0->unk20 == 2 &&
             (((t->unk0C & 1) && D_802902D8.unkD4->unk04 != 5 && D_802902D8.unkD4->unk04 != 3) ||
              (D_802902D8.unkD4->unk04 == 3 && (t->unk0C & 8)))) ||
            ((t->unk0C & 4) && arg0->unk20 != 3 && arg0->unk20 != 4)) {
            if (arg0 == &D_8029F978) {
                switch (D_802902D8.unkD4->unk04) {
                case 0xE:
                    func_80167604(9);
                    D_802902D8.unk28 &= ~0x40;
                    break;
                case 0x14:
                    func_80167604(1);
                    D_8029F978.unk2C = 0;
                    break;
                }
            } else if (arg0 == &D_802902D8) {
                D_802901DC = 0;
                D_802902D8.unk26 = 100;
            }
            if (D_802902D8.unkD4->unk04 == 3 && (arg0 == &D_802902D8 || arg0 == &D_8029F978)) {
                if (D_802902D8.unkD4->unk0C != 0) {
                    return 0;
                }
                if (D_8029F978.unkD4->unk0C != 0) {
                    return 0;
                }
                D_802902D8.unkD4->unk0C = t;
                D_802902D8.unkD4->unk03 = t->unk10;
                D_8029F978.unkD4->unk0C = t;
                D_8029F978.unkD4->unk03 = t->unk10;
            } else {
                if (t->unk0C & 0x40) {
                    D_802900DC = t->unk10 + t->unk12;
                    if (arg0 == &D_802902D8) {
                        D_8029F978.unkD4->unk0C = t;
                        D_8029F978.unkD4->unk03 = t->unk10 + 1;
                    } else if (arg0 == &D_8029F978) {
                        D_802902D8.unkD4->unk0C = t;
                        D_802902D8.unkD4->unk03 = t->unk10 + 1;
                    }
                }
                arg0->unkD4->unk0C = t;
                arg0->unkD4->unk03 = t->unk10;
            }
            func_80178134(0x13D, &arg0->unk34, 100, 0x80);
            return 1;
        }
    }
    return 0;
}

/* Free the actor's sub-blocks selected by arg1, one bit each.  `__inline`
 * without `static`: func_801627AC carries a copy with arg1 = 0x1F folded
 * through, so all five frees there are unconditional. */
__inline void func_801625F0(Ent *arg0, s32 arg1) {
    if (arg0->unkC8 != 0) {
        func_80141720(&arg0->unk1C);
    }
    if (arg1 & 1) {
        func_80141720(&arg0->unkD0);
    }
    if (arg1 & 2) {
        func_80141720(&arg0->unkD8);
    }
    if (arg1 & 4) {
        func_80141720(&arg0->unkDC);
    }
    if (arg1 & 8) {
        func_80141720(&arg0->unkCC);
    }
    if (arg1 & 0x10) {
        func_80141720(&arg0->unkD4);
    }
}

/* Free the deform buffer of every node in a model tree, children first. */
void func_80162694(SceneObj *arg0) {
    if (arg0->unk34 != 0) {
        func_80162694(arg0->unk34);
    }
    if (arg0->unk38 != 0) {
        func_80162694(arg0->unk38);
    }
    func_80141720(&arg0->unk14->unk14);
}

/* Free every sprite of a model tree, logging each.  `__inline` without
 * `static`: func_801627AC carries a copy, and the format string is emitted
 * once, here. */
__inline void func_801626EC(SceneObj *arg0) {
    s32 i;

    if (arg0->unk2C != 0) {
        for (i = 0; i < arg0->unk28; i++) {
            func_80141720(&arg0->unk2C[i].unk04);
            func_80139D70(sprintf(D_8025D578, "Freeing sprite %d from %s\n", i, arg0->unk04));
        }
    }
    if (arg0->unk34 != 0) {
        func_801626EC(arg0->unk34);
    }
    if (arg0->unk38 != 0) {
        func_801626EC(arg0->unk38);
    }
}

/* Destroy an actor: unlink it, free all five sub-blocks, its model's sprites
 * and its unkE0 buffer, then the record itself.  arg0's address is taken for
 * that last free, so it lives in its home slot and is reloaded after every
 * call. */
void func_801627AC(Ent *arg0) {
    func_8015CB44(arg0);
    func_801625F0(arg0, 0x1F);
    if (arg0->unkC8 != 0) {
        if (arg0->unkC8->unk0C != 0) {
            func_801626EC(arg0->unkC8->unk0C);
        }
        func_80141720(&arg0->unkE0);
    }
    func_80141720(&arg0);
}

/* Push the actor by arg2 along the direction D_801ED3E0 (an axis and an
 * angle, the angle set here from arg4) tilted so that "up" is the surface
 * normal arg1.  A normal pointing straight down has no cross product to tilt
 * about, so it is a half turn about x with the angle mirrored.
 *
 * ax.w is assigned before ax.x: the period assembler pooled pi ahead of 1.0
 * (0x80107484, 0x80107488), and the order of the pool is the order of the
 * li.s macros in cc1's output. */
void func_801628F4(Ent *arg0, Vec3f *arg1, f32 arg2, f32 arg3, f32 arg4, s32 arg5) {
    Quat q;
    Quat r;
    Quat ax;

    if (arg1->y == -1.0f) {
        D_801ED3E0.w = func_801496C8(6.283185308 - arg4);
        ax.w = 3.1415927f;
        ax.x = 1.0f;
        ax.y = 0.0f;
        ax.z = 0.0f;
    } else {
        D_801ED3E0.w = arg4;
        func_801470F8((Vec3f *)&ax, arg1);
        func_80149604((Vec3f *)&ax);
        ax.w = func_80147114(arg1->y);
    }
    func_80148C3C(&q, &D_801ED3E0);
    func_80148C3C(&r, &ax);
    func_801488C0(&q, &r, &q);
    func_80160920(arg0, arg2, arg3, &q, arg5);
}

/* The same with the caller's own orientation in place of D_801ED3E0. */
void func_80162A38(Ent *arg0, Vec3f *arg1, f32 arg2, f32 arg3, Quat *arg4, s32 arg5) {
    Quat q;
    Quat r;
    Quat ax;

    q = *arg4;
    if (arg1->y == -1.0f) {
        ax.w = 3.1415927f;
        ax.x = 1.0f;
        ax.y = 0.0f;
        ax.z = 0.0f;
    } else {
        func_801470F8((Vec3f *)&ax, arg1);
        func_80149604((Vec3f *)&ax);
        ax.w = func_80147114(arg1->y);
    }
    func_80148C3C(&r, &ax);
    func_801488C0(&q, &r, &q);
    func_80160920(arg0, arg2, arg3, &q, arg5);
}

/* Give the actor a random unit spin axis: three components in -10..10,
 * normalised by func_80149568. */
void func_80162B60(Ent *arg0) {
    arg0->unkAC.x = func_80147000(21) - 10;
    arg0->unkAC.y = func_80147000(21) - 10;
    arg0->unkAC.z = func_80147000(21) - 10;
    func_80149568((Vec3f *)&arg0->unkAC);
}

