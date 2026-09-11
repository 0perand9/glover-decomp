#include "common.h"


typedef struct {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
} Vec3f;

typedef struct Poly {
    /* 0x00 */ f32 unk00;
    /* 0x04 */ f32 unk04;
    /* 0x08 */ f32 unk08;
    /* 0x0C */ f32 unk0C;
    /* 0x10 */ f32 unk10[21];
    /* 0x64 */ f32 unk64;
    /* 0x68 */ f32 unk68;
    /* 0x6C */ f32 unk6C;
    /* 0x70 */ f32 unk70;
    /* 0x74 */ u8  unk74;
    /* 0x75 */ u8  unk75;
    /* 0x76 */ u8  unk76;
    /* 0x77 */ u8  unk77;
} Poly;

typedef struct MeshC {
    /* 0x00 */ s16 unk00;
} MeshC;

typedef struct MeshB {
    /* 0x00 */ u8     pad00[0x14];
    /* 0x14 */ MeshC *unk14;
} MeshB;

typedef struct MeshA {
    /* 0x00 */ u8     pad00[0xC];
    /* 0x0C */ MeshB *unk0C;
} MeshA;

typedef struct Actor {
    /* 0x000 */ struct Actor *unk000;
    /* 0x004 */ u8     pad004[0x10];
    /* 0x014 */ s32    unk014;
    /* 0x018 */ u8     pad018[0x56];
    /* 0x06E */ u16    unk06E;
    /* 0x070 */ u8     pad070[0x40];
    /* 0x0B0 */ f32    unk0B0;
    /* 0x0B4 */ Vec3f  unk0B4;
    /* 0x0C0 */ u8     pad0C0[0x88];
    /* 0x148 */ MeshA *unk148;
    /* 0x14C */ u8     pad14C[0x14];
    /* 0x160 */ Poly  *unk160;
} Actor;

/* One 0xE8 record. It was decompiled from two directions -- as the element of
 * a collider list (position, radius, mesh, polys) and as the node of three
 * intrusive lists (the link pairs at 0x00/0x08/0x10 and the count at 0xE4) --
 * so both names are kept for readability. The 0xC8 pointer is reached as two
 * different shapes by the two views; it is typed here as the one with the
 * deeper chain and cast at the other site. */
typedef struct Ent {
    /* 0x00 */ struct Ent *unk00;
    /* 0x04 */ struct Ent *unk04;
    /* 0x08 */ struct Ent *unk08;
    /* 0x0C */ struct Ent *unk0C;
    /* 0x10 */ struct Ent *unk10;
    /* 0x14 */ struct Ent *unk14;
    /* 0x18 */ f32         unk18;
    /* 0x1C */ u8          pad1C[0xC];
    /* 0x28 */ s32         unk28;
    /* 0x2C */ u8          pad2C[4];
    /* 0x30 */ f32         unk30;
    /* 0x34 */ Vec3f       unk34;
    /* 0x40 */ u8          pad40[0x88];
    /* 0xC8 */ MeshA      *unkC8;
    /* 0xCC */ u8          padCC[0x14];
    /* 0xE0 */ Poly       *unkE0;
    /* 0xE4 */ s32         unkE4;
} Ent;

typedef Ent Node;

typedef struct Ctx {
    /* 0x000 */ Poly  *unk000;
    /* 0x004 */ u8     pad004[0x10];
    /* 0x014 */ f32    unk014;
    /* 0x018 */ u8     pad018[0x160];
    /* 0x178 */ Actor *unk178;
} Ctx;

typedef struct {
    /* 0x00 */ Vec3f unk00;
    /* 0x0C */ u8    pad0C[0x16];
    /* 0x22 */ u16   unk22;
} Unk58;

typedef struct {
    /* 0x000 */ u8    pad000[0x58];
    /* 0x058 */ Unk58 unk58[8];
    /* 0x178 */ u8    pad178[0x13];
    /* 0x18B */ u8    unk18B;
} UnkD8;

typedef struct {
    /* 0x00 */ u8     pad00[0x34];
    /* 0x34 */ Vec3f  unk34;
    /* 0x40 */ u8     pad40[0x5C];
    /* 0x9C */ f32    unk9C[15];
    /* 0xD8 */ UnkD8 *unkD8;
} Obj;

typedef struct { f32 x, y, z, w; } Quat;

typedef struct {
    /* 0x00 */ s16 unk00;
    /* 0x02 */ s16 unk02;
    /* 0x04 */ s16 unk04;
} Unk802903AC;


typedef struct Img {
    /* 0x00 */ u8   pad00[0xC];
    /* 0x0C */ u16  unk0C;
    /* 0x0E */ u16  unk0E;
} Img;

typedef struct Vec3 {
    /* 0x00 */ s32  unk00;
    /* 0x04 */ s32  unk04;
    /* 0x08 */ s32  unk08;
} Vec3;

typedef struct Spr {
    /* 0x00 */ u8   pad00[8];
    /* 0x08 */ Img *unk08;
    /* 0x0C */ Vec3 unk0C;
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


typedef struct Holder {
    /* 0x00 */ u8   pad00[0xC];
    /* 0x0C */ Obj *unk0C;
} Holder;




extern u8   D_801071E8[];
extern Vec3 D_801ED3C4;
extern void *func_8013FCDC(s32 size, s32 count, u8 *tag);
extern void func_8014AC1C(Spr *arg0, s32 arg1);
extern Node D_80269F70;
extern Node D_8026A148;

extern void func_80149428(Vec3f *dst, Vec3f *a, Vec3f *b);
extern void func_8017D7B8(Actor *arg0);
extern Ent   D_8026A058;
extern Actor D_802904D4;
extern s32   D_802004E0;
extern const f32 D_80107160;
extern const f64 D_80107164;
extern const f32 D_8010716C;
extern const f32 D_80107170;
extern const f32 D_80107174;
extern const f32 D_80107178;
extern f32 D_8010717C;
extern f64 D_80107180;
extern f64 D_80107188;
extern f64 D_80107190;
extern f64 D_80107198;
extern f64 D_801071A0;
extern f64 D_801071A8;
extern f32 D_801071B0;
extern Vec3f D_801ED68C[];
extern Vec3f D_801ED6EC[];
extern void func_801499A0(Vec3f *dst, Unk58 *src, f32 *mtx);
extern Quat D_801ED3D0;
extern s8   D_801EFC80[];
extern const f32 D_801071E4;
extern void func_80148C3C(Quat *dst, Quat *src);
extern void func_801488C0(Quat *dst, Quat *a, Quat *b);
extern u8            D_8028FBFB;
extern u8           *D_8029F9A4;
extern u8            D_802902D8[];
extern Unk802903AC  *D_802903AC;




typedef struct SceneObj {
    /* 0x00 */ u8   pad00[0xD];
    /* 0x0D */ u8   unk0D;
    /* 0x0E */ u8   pad0E[0x1A];
    /* 0x28 */ s32  unk28;
    /* 0x2C */ Elem *unk2C;
    /* 0x30 */ u16  unk30;
    /* 0x32 */ u16  unk32;
    /* 0x34 */ struct SceneObj *unk34;
    /* 0x38 */ struct SceneObj *unk38;
} SceneObj;


#define ABS(x) ((x) > 0.0f ? (x) : -(x))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

extern f32 sqrtf(f32);

s32 func_8015C4C8(void);
void func_8015C580(SceneObj *arg0);
void func_8015C758(void);
void func_8015C7C4(Node *arg0);
void func_8015C840(Node *arg0);


/* Forward declarations for functions defined in this file,
 * generated from the definitions so they cannot drift. */
f32 func_8015B524(Vec3f *arg0, Poly **arg1, Actor **arg2, Ctx *arg3);
f32 func_8015B878(Vec3f *arg0, Poly *arg1, f32 *arg2, f32 arg3);
void func_8015BA6C(Poly *arg0);
void func_8015BE58(Poly *arg0);
void func_8015C1D4(Obj *obj);
void func_8015C350(Quat *arg0, f32 *arg1);
s32 func_8015C4C8(void);
void func_8015C580(SceneObj *arg0);
void func_8015C758(void);
void func_8015C7C4(Node *arg0);
void func_8015C840(Node *arg0);

f32 func_8015B524(Vec3f *arg0, Poly **arg1, Actor **arg2, Ctx *arg3) {
    Vec3f sp10;
    Vec3f sp20;
    Ent *ent;
    Actor *actor;
    Poly *poly;
    f32 dist;
    f32 best;
    u32 i;

    best = D_80107160;
    sp20 = *arg0;
    *arg1 = NULL;
    *arg2 = NULL;
    if (arg3 != NULL) {
        poly = arg3->unk000;
        if (poly != NULL && poly->unk04 >= D_80107164 && arg0->y >= arg3->unk014) {
            *arg1 = poly;
            *arg2 = arg3->unk178;
            return arg0->y - arg3->unk014;
        }
    }

    for (ent = D_8026A058.unk08; ent != &D_8026A058; ent = ent->unk08) {
        func_80149428(&sp10, arg0, &ent->unk34);
        if (sp10.x * sp10.x + sp10.z * sp10.z > ent->unk30 * ent->unk30) {
            continue;
        }
        if (arg0->y - ent->unk34.y - ent->unk30 > best) {
            continue;
        }
        for (i = 0; i < ((MeshA *)ent->unkC8)->unk0C->unk14->unk00; i++) {
            dist = func_8015B878(arg0, &ent->unkE0[i], (f32 *)&sp20, best);
            if (dist != D_8010716C) {
                best = dist;
                *arg1 = &ent->unkE0[i];
            }
        }
    }

    for (actor = D_802904D4.unk000; actor != &D_802904D4; actor = actor->unk000) {
        if (actor->unk014 & 0x84) {
            continue;
        }
        if (arg0->y - actor->unk0B4.y - actor->unk0B0 > best) {
            continue;
        }
        func_80149428(&sp10, arg0, &actor->unk0B4);
        if (sp10.x * sp10.x + sp10.z * sp10.z > actor->unk0B0 * actor->unk0B0) {
            continue;
        }
        if (actor->unk06E < D_802004E0) {
            func_8017D7B8(actor);
        }
        for (i = 0; i < actor->unk148->unk0C->unk14->unk00; i++) {
            dist = func_8015B878(arg0, &actor->unk160[i], (f32 *)&sp20, best);
            if (dist != D_80107170) {
                best = dist;
                *arg1 = &actor->unk160[i];
                *arg2 = actor;
            }
        }
    }

    dist = D_80107178;
    if (best != D_80107174) {
        dist = best;
    }
    return dist;
}

f32 func_8015B878(Vec3f *arg0, Poly *arg1, f32 *arg2, f32 arg3) {
    f32 t;
    f32 u;
    f32 v;
    f32 dx;
    f32 dy;

    if (arg1->unk04 <= 0.0f) {
        return D_801071B0;
    }
    {
        t = arg0->x * arg1->unk00 + arg0->y * arg1->unk04 + arg0->z * arg1->unk08 + arg1->unk0C;
        t = t / arg1->unk04;
        if (t > 0.0f && t < arg3) {
            arg2[1] = arg0->y - t;
            dx = arg2[arg1->unk75] - arg1->unk10[arg1->unk75];
            dy = arg2[arg1->unk76] - arg1->unk10[arg1->unk76];
            v = D_8010717C;
            if (arg1->unk64 == 0.0f) {
                u = dx / arg1->unk68;
                if (u >= D_80107180 && u <= D_80107188) {
                    v = (dy - u * arg1->unk70) / arg1->unk6C;
                }
            } else {
                u = (dy * arg1->unk64 - dx * arg1->unk6C) / (arg1->unk70 * arg1->unk64 - arg1->unk68 * arg1->unk6C);
                if (u >= D_80107190 && u <= D_80107198) {
                    v = (dx - u * arg1->unk68) / arg1->unk64;
                }
            }
            if (v < D_801071A0) {
                return D_801071B0;
            }
            if (v + u > D_801071A8) {
                return D_801071B0;
            }
            return t;
        }
    }
    return D_801071B0;
}

void func_8015BA6C(Poly *arg0) {
    u32 i;
    f32 m;

    arg0->unk0C = -(*(arg0->unk10 + 0) * arg0->unk00 + *(arg0->unk10 + 1) * arg0->unk04 + *(arg0->unk10 + 2) * arg0->unk08);

    m = MAX(ABS(arg0->unk00), MAX(ABS(arg0->unk04), ABS(arg0->unk08)));
    if (m == ABS(arg0->unk00)) {
        arg0->unk75 = 1;
        arg0->unk76 = 2;
    } else if (m == ABS(arg0->unk04)) {
        arg0->unk75 = 2;
        arg0->unk76 = 0;
    } else {
        arg0->unk75 = 0;
        arg0->unk76 = 1;
    }

    arg0->unk64 = *(arg0->unk10 + 3 + arg0->unk75) - *(arg0->unk10 + arg0->unk75);
    arg0->unk68 = *(arg0->unk10 + 6 + arg0->unk75) - *(arg0->unk10 + arg0->unk75);
    arg0->unk6C = *(arg0->unk10 + 3 + arg0->unk76) - *(arg0->unk10 + arg0->unk76);
    arg0->unk70 = *(arg0->unk10 + 6 + arg0->unk76) - *(arg0->unk10 + arg0->unk76);

    for (i = 0; i < 3; i++) {
        *(arg0->unk10 + i * 3 + 9) = *(arg0->unk10 + (i + 1) % 3 * 3) - *(arg0->unk10 + i * 3);
        *(arg0->unk10 + i * 3 + 10) = *(arg0->unk10 + (i + 1) % 3 * 3 + 1) - *(arg0->unk10 + i * 3 + 1);
        *(arg0->unk10 + i * 3 + 11) = *(arg0->unk10 + (i + 1) % 3 * 3 + 2) - *(arg0->unk10 + i * 3 + 2);
        *(arg0->unk10 + i + 18) = sqrtf(*(arg0->unk10 + i * 3 + 9) * *(arg0->unk10 + i * 3 + 9) +
                                    *(arg0->unk10 + i * 3 + 10) * *(arg0->unk10 + i * 3 + 10) +
                                    *(arg0->unk10 + i * 3 + 11) * *(arg0->unk10 + i * 3 + 11));
        if (*(arg0->unk10 + i + 18) != 0.0f) {
            *(arg0->unk10 + i * 3 + 9) = *(arg0->unk10 + i * 3 + 9) / *(arg0->unk10 + i + 18);
            *(arg0->unk10 + i * 3 + 10) = *(arg0->unk10 + i * 3 + 10) / *(arg0->unk10 + i + 18);
            *(arg0->unk10 + i * 3 + 11) = *(arg0->unk10 + i * 3 + 11) / *(arg0->unk10 + i + 18);
        }
    }
}

void func_8015BE58(Poly *arg0) {
    u32 i;
    f32 m;

    arg0->unk0C = -(*(arg0->unk10 + 0) * arg0->unk00 + *(arg0->unk10 + 1) * arg0->unk04 + *(arg0->unk10 + 2) * arg0->unk08);

    m = MAX(ABS(arg0->unk00), MAX(ABS(arg0->unk04), ABS(arg0->unk08)));

    if (m == ABS(arg0->unk00)) {
        arg0->unk75 = 1;
        arg0->unk76 = 2;
    } else if (m == ABS(arg0->unk04)) {
        arg0->unk75 = 2;
        arg0->unk76 = 0;
    } else {
        arg0->unk75 = 0;
        arg0->unk76 = 1;
    }

    arg0->unk64 = *(arg0->unk10 + 3 + arg0->unk75) - *(arg0->unk10 + arg0->unk75);
    arg0->unk68 = *(arg0->unk10 + 6 + arg0->unk75) - *(arg0->unk10 + arg0->unk75);
    arg0->unk6C = *(arg0->unk10 + 3 + arg0->unk76) - *(arg0->unk10 + arg0->unk76);
    arg0->unk70 = *(arg0->unk10 + 6 + arg0->unk76) - *(arg0->unk10 + arg0->unk76);

    for (i = 0; i < 3; i++) {
        *(arg0->unk10 + i * 3 + 9) = *(arg0->unk10 + (i + 1) % 3 * 3) - *(arg0->unk10 + i * 3);
        *(arg0->unk10 + i * 3 + 10) = *(arg0->unk10 + (i + 1) % 3 * 3 + 1) - *(arg0->unk10 + i * 3 + 1);
        *(arg0->unk10 + i * 3 + 11) = *(arg0->unk10 + (i + 1) % 3 * 3 + 2) - *(arg0->unk10 + i * 3 + 2);
        if (*(arg0->unk10 + i + 18) != 0.0f) {
            *(arg0->unk10 + i * 3 + 9) = *(arg0->unk10 + i * 3 + 9) / *(arg0->unk10 + i + 18);
            *(arg0->unk10 + i * 3 + 10) = *(arg0->unk10 + i * 3 + 10) / *(arg0->unk10 + i + 18);
            *(arg0->unk10 + i * 3 + 11) = *(arg0->unk10 + i * 3 + 11) / *(arg0->unk10 + i + 18);
        }
    }
}

void func_8015C1D4(Obj *obj) {
    Vec3f *pA;
    Vec3f *pB;
    u32 i;

    pA = D_801ED6EC;
    pB = D_801ED68C;
    for (i = 0; i < obj->unkD8->unk18B; i++) {
        if (obj->unkD8->unk58[i].unk22 & 0x20) {
            pA[i] = obj->unk34;
            pB[i].x = pB[i].y = pB[i].z = 0.0f;
        } else if (obj->unkD8->unk58[i].unk22 & 0x10) {
            pA[i] = obj->unkD8->unk58[i].unk00;
            pB[i].x = pA[i].x - obj->unk34.x;
            pB[i].y = pA[i].y - obj->unk34.y;
            pB[i].z = pA[i].z - obj->unk34.z;
        } else {
            func_801499A0(&pB[i], &obj->unkD8->unk58[i], obj->unk9C);
            pA[i].x = pB[i].x + obj->unk34.x;
            pA[i].y = pB[i].y + obj->unk34.y;
            pA[i].z = pB[i].z + obj->unk34.z;
        }
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8015B524/func_8015C34C.s")

void func_8015C350(Quat *arg0, f32 *arg1) {
    Quat sp10;
    Quat sp20;
    s32 i;

    *arg0 = D_801ED3D0;
    for (i = 0; i < 3; i++) {
        if (arg1[D_801EFC80[i]] != 0.0f) {
            switch (D_801EFC80[i]) {
            case 0:
                sp10.x = D_801071E4;
                sp10.y = 0.0f;
                sp10.z = 0.0f;
                break;
            case 1:
                sp10.x = 0.0f;
                sp10.y = D_801071E4;
                sp10.z = 0.0f;
                break;
            case 2:
                sp10.x = 0.0f;
                sp10.y = 0.0f;
                sp10.z = D_801071E4;
                break;
            }
            sp10.w = arg1[D_801EFC80[i]];
            func_80148C3C(&sp20, &sp10);
            func_801488C0(arg0, arg0, &sp20);
        }
    }
}

s32 func_8015C4C8(void) {
    s16 var;

    if (D_8028FBFB == 0 && D_8029F9A4 == D_802902D8) {
        var = D_802903AC->unk04;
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
            sp = (Spr *)func_8013FCDC(0x38, 1, D_801071E8);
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
            o = ((Holder *)arg0->unkC8)->unk0C;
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
