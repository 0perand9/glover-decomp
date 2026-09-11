#include "common.h"


typedef struct PathNode {
    /* 0x00 */ u8 pad00[0x32];
    /* 0x32 */ u16 flags;
    /* 0x34 */ struct PathNode *unk34;
    /* 0x38 */ struct PathNode *unk38;
} PathNode;

typedef struct Holder {
    /* 0x00 */ u8 pad00[0xC];
    /* 0x0C */ PathNode *unk0C;
} Holder;

typedef struct Actor {
    /* 0x00 */ u8 pad00[0xC8];
    /* 0xC8 */ Holder *unkC8;
} Actor;

typedef struct MeshInfo { s16 numPolys; } MeshInfo;

typedef struct Geom { u8 pad00[0x14]; MeshInfo *unk14; } Geom;

typedef struct Holder_80182EB4 { u8 pad00[0xC]; Geom *unk0C; } Holder_80182EB4;

typedef struct PolyInfo { u8 pad00[0x74]; u8 unk74; u8 pad75[3]; } PolyInfo;

typedef struct Actor_80182EB4 { u8 pad000[0x148]; Holder_80182EB4 *unk148; u8 pad14C[0x14]; PolyInfo *unk160; } Actor_80182EB4;

typedef struct Actor_80182F0C { u8 pad000[0xC8]; Holder_80182EB4 *unkC8; u8 pad0CC[0x14]; PolyInfo *unkE0; } Actor_80182F0C;

typedef struct PathPoint {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
    /* 0x0C */ s16 unk0C;
    /* 0x0E */ u8 pad0E[0xA];
} PathPoint;

typedef struct Path {
    /* 0x00 */ PathPoint *points[20];
    /* 0x50 */ s16 unk50;
    /* 0x52 */ u8 pad52[2];
    /* 0x54 */ u8 unk54;
    /* 0x55 */ u8 numPoints;
    /* 0x56 */ u8 pad56[6];
} Path;

typedef struct Platform {
    /* 0x00 */ u8 pad00[0x28];
    /* 0x28 */ s32 unk28;
    /* 0x2C */ u8 pad2C[0xC];
    /* 0x38 */ Path *path;
} Platform;

typedef struct Vec3f {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
} Vec3f;

typedef struct Actor_8018315C {
    /* 0x00 */ u8 pad00[0x20];
    /* 0x20 */ struct Actor_8018315C *parent;
    /* 0x24 */ u8 pad24[0x90];
    /* 0xB4 */ Vec3f pos;
    /* 0xC0 */ Vec3f prevPos;
} Actor_8018315C;

typedef struct Vec4f {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
    /* 0x0C */ f32 w;
} Vec4f;

typedef struct Mesh {
    /* 0x00 */ u8 pad00[0x14];
    /* 0x14 */ s16 *unk14;
} Mesh;

typedef struct Model {
    /* 0x00 */ u8 pad00[0xC];
    /* 0x0C */ Mesh *unk0C;
} Model;

typedef struct Actor_80183240 {
    /* 0x00 */ u8 pad00[0x28];
    /* 0x28 */ s32 flags;
    /* 0x2C */ u8 pad2C[0x8];
    /* 0x34 */ f32 unk34;
    /* 0x38 */ f32 unk38;
    /* 0x3C */ f32 unk3C;
    /* 0x40 */ u8 pad40[0x5C];
    /* 0x9C */ Vec4f unk9C;
    /* 0xAC */ u8 padAC[0x10];
    /* 0xBC */ f32 unkBC;
    /* 0xC0 */ f32 unkC0;
    /* 0xC4 */ f32 unkC4;
    /* 0xC8 */ Model *unkC8;
} Actor_80183240;

typedef struct Orbit {
    /* 0x00 */ f32 unk00;
    /* 0x04 */ s8  unk04[4];
    /* 0x08 */ s16 unk08;
    /* 0x0A */ s16 unk0A;
    /* 0x0C */ u8  unk0C;
    /* 0x0D */ u8  unk0D;
    /* 0x0E */ u8  unk0E[2];
    /* 0x10 */ f32 unk10;
    /* 0x14 */ f32 unk14;
    /* 0x18 */ f32 unk18[3];
    /* 0x24 */ f32 unk24;
    /* 0x28 */ s32 unk28;
    /* 0x2C */ s32 unk2C;
    /* 0x30 */ s32 unk30;
    /* 0x34 */ s32 unk34;
    /* 0x38 */ u16 unk38;
    /* 0x3A */ u16 unk3A;
    /* 0x3C */ u8  unk3C[8];
    /* 0x44 */ s32 unk44;
    /* 0x48 */ u16 unk48;
    /* 0x4A */ u16 unk4A;
} Orbit;

typedef struct Owner {
    /* 0x00 */ u8 unk00[0x55];
    /* 0x55 */ u8 unk55;
} Owner;

typedef union Axes4 {
    s8  b[4];
    s32 w;
} Axes4;

typedef struct Orbit98 {
    /* 0x00 */ u8    unk00[4];
    /* 0x04 */ Axes4 unk04;
    /* 0x08 */ u8    unk08[0x30];
    /* 0x38 */ f32   unk38[3];
    /* 0x44 */ u8    unk44[0x18];
    /* 0x5C */ f32   unk5C[3];
    /* 0x68 */ u8    unk68[0x30];
} Orbit98;

typedef struct Rec40 {
    /* 0x00 */ f32 unk00[3];
    /* 0x0C */ s16 unk0C;
    /* 0x0E */ u8  unk0E[2];
    /* 0x10 */ f32 unk10;
    /* 0x14 */ s16 unk14;
    /* 0x16 */ u8  unk16[2];
    /* 0x18 */ f32 unk18;
    /* 0x1C */ s16 unk1C;
    /* 0x1E */ u8  unk1E[2];
    /* 0x20 */ f32 unk20;
    /* 0x24 */ s16 unk24;
    /* 0x26 */ u8  unk26[2];
    /* 0x28 */ f32 unk28[3];
    /* 0x34 */ f32 unk34[3];
} Rec40;

typedef struct Plat {
    /* 0x00 */ u8       unk00[0x14];
    /* 0x14 */ s32      unk14;
    /* 0x18 */ u8       unk18[0x8];
    /* 0x20 */ struct Plat *unk20;
    /* 0x24 */ u8       unk24[0x4];
    /* 0x28 */ Orbit   *unk28;
    /* 0x2C */ Orbit98 *unk2C;
    /* 0x30 */ u8       unk30[0x4];
    /* 0x34 */ Rec40   *unk34;
    /* 0x38 */ Owner   *unk38;
    /* 0x3C */ u8       unk3C[0x78];
    /* 0xB4 */ f32      unkB4[3];
} Plat;


extern s32 D_801EFCB8;
extern char D_80109040[];
extern char D_8010904C[];
extern char D_80109080[];
extern char D_801090B8[];
extern Plat *func_8017DBA0(s16 arg0);
extern f32 func_801496C8(f32 a);
extern f32 func_801C4040(f32 a);
extern f32 func_801C6000(f32 a);

extern void func_8015CB44(void);
extern void func_8015C840(Actor *actor);
extern void *func_8013FCDC(s32 size, s32 arg1, void *name);
extern s32 func_801D2150(void *buf, void *fmt, ...);
extern void func_80139D70(s32 arg0);
extern u8 D_8025D578[];
extern s32 D_802904D0;
extern char D_80108D34[];
extern char D_80108D40[];
extern char D_80108D4C[];
extern char D_80108D8C[];
extern void func_8017D21C(Actor_8018315C *actor, f32 arg1);
extern void *func_801D211C(void *dst, void *src, s32 n);
extern void func_80151FD0(Model **dst, s32 arg1, u8 *name, s32 arg3);
extern void func_80142700(Actor_80183240 *actor, s32 arg1);
extern u8 D_80297C18[];
extern f32 D_80108DB8;
extern Vec4f D_801ED3D0;
extern u8  D_80109100[];
extern u8  D_80109234[];
extern u8  D_80109278[];
extern u8  D_801092C0[];
extern f32   func_80147460(f32 y, f32 x);
extern f32   sqrtf(f32);




/* Forward declarations for functions defined in this file,
 * generated from the definitions so they cannot drift. */
void func_80181A40(u8 *buf, u32 count, u32 stride);
void func_80181FC4(PathNode *node);
void func_80182018(Actor *actor);
void func_80182EB4(Actor_80182EB4 *actor, u8 arg1);
void func_80182F0C(Actor_80182F0C *actor, u8 arg1);
void func_80182F64(Platform *plat, f32 x, f32 y, f32 z, s32 arg4);
void func_8018315C(Actor_8018315C *actor, Vec3f *pos, f32 arg2);
void func_801831FC(void *dst, u8 **pp, s32 n);
void func_80183240(Actor_80183240 *actor, s32 arg1, f32 x, f32 y, f32 z, s32 arg5);
s32 func_801852EC(s16 arg0, u8 **arg1, Plat *arg2);
s32 func_80187444(s16 arg0, u8 **arg1, Plat *arg2);

void func_80181A40(u8 *buf, u32 count, u32 stride) {
    u32 i;
    u32 j;
    u32 k;
    u32 size;
    u32 last;

    k = 0;
    for (i = 0; i < count; i++) {
        size = count * stride;
        last = size - 1;
        for (j = 0; j < count; j++, k++) {
            buf[k] = ((u32)(buf[(k + 1) % size] + buf[(k + last) % size] +
                            buf[(k + stride) % size] +
                            buf[(k - stride + size) % size]) >> 2) +
                     D_801EFCB8;
        }
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80181A40/func_80181B4C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80181A40/func_80181DC8.s")

void func_80181FC4(PathNode *node);



void func_80181FC4(PathNode *node) {
    node->flags |= 2;
    if (node->unk34 != NULL) {
        func_80181FC4(node->unk34);
    }
    if (node->unk38 != NULL) {
        func_80181FC4(node->unk38);
    }
}

void func_80182018(Actor *actor) {
    PathNode *node;

    func_8015CB44();
    if (actor->unkC8 != NULL) {
        node = actor->unkC8->unk0C;
        node->flags |= 2;
        if (node->unk34 != NULL) {
            func_80181FC4(node->unk34);
        }
        if (node->unk38 != NULL) {
            func_80181FC4(node->unk38);
        }
    }
    func_8015C840(actor);
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80181A40/func_80182090.s")

void func_80182EB4(Actor_80182EB4 *actor, u8 arg1) {
    s32 i;
    PolyInfo *p;

    for (i = 0; i < actor->unk148->unk0C->unk14->numPolys; i++) {
        p = &actor->unk160[i];
        p->unk74 = arg1;
    }
}

void func_80182F0C(Actor_80182F0C *actor, u8 arg1) {
    s32 i;
    PolyInfo *p;

    for (i = 0; i < actor->unkC8->unk0C->unk14->numPolys; i++) {
        p = &actor->unkE0[i];
        p->unk74 = arg1;
    }
}

void func_80182F64(Platform *plat, f32 x, f32 y, f32 z, s32 arg4) {
    if (plat->path == NULL) {
        plat->path = func_8013FCDC(0x5C, 1, D_80108D34);
    }
    if (plat->path->numPoints < 20) {
        plat->path->unk54 = 1;
        if (plat->unk28 == 0) {
            plat->path->points[plat->path->numPoints] = func_8013FCDC(0x18, 1, D_80108D40);
            if (arg4 == 0) {
                plat->path->points[plat->path->numPoints]->unk0C = 1;
            } else {
                plat->path->points[plat->path->numPoints]->unk0C = arg4;
            }
            plat->path->points[plat->path->numPoints]->x = x;
            plat->path->points[plat->path->numPoints]->y = y;
            plat->path->points[plat->path->numPoints]->z = z;
            plat->path->numPoints = plat->path->numPoints + 1;
            if (plat->path->numPoints == 1) {
                func_8018315C(plat, plat->path->points[0], 0);
                plat->path->unk50 = arg4;
                if (plat->path->unk50 == 0) {
                    plat->path->unk50 = plat->path->unk50 + 1;
                }
            }
        } else {
            func_80139D70(func_801D2150(D_8025D578, D_80108D4C, D_802904D0));
        }
    } else {
        func_80139D70(func_801D2150(D_8025D578, D_80108D8C, D_802904D0));
    }
}

void func_8018315C(Actor_8018315C *actor, Vec3f *pos, f32 arg2) {
    actor->pos = *pos;
    if (actor->parent != NULL) {
        actor->pos.x += actor->parent->pos.x;
        actor->pos.y += actor->parent->pos.y;
        actor->pos.z += actor->parent->pos.z;
    }
    actor->prevPos = actor->pos;
    func_8017D21C(actor, arg2);
}

void func_801831FC(void *dst, u8 **pp, s32 n) {
    func_801D211C(dst, *pp, n);
    *pp = *pp + n;
}

void func_80183240(Actor_80183240 *actor, s32 arg1, f32 x, f32 y, f32 z, s32 arg5) {
    func_80151FD0(&actor->unkC8, arg1, D_80297C18, 1);
    if (actor->unkC8 != NULL) {
        func_80142700(actor, arg5);
        actor->unk34 = x;
        actor->unk38 = y;
        actor->unk3C = z;
        actor->unkBC = actor->unkC0 = actor->unkC4 = D_80108DB8;
        actor->unk9C = D_801ED3D0;
        if (!(actor->flags & 4)) {
            if (actor->unkC8->unk0C->unk14[0] == 0) {
                actor->flags |= 4;
            }
        }
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80181A40/func_80183340.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80181A40/func_801835F4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80181A40/func_80184814.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80181A40/func_80184FC0.s")

s32 func_801852EC(s16 arg0, u8 **arg1, Plat *arg2) {
    f32 sp10[2];
    s16 sp18[8];
    Plat *parent;
    s32 i;
    s32 j;
    s32 k;
    f32 dist;
    f32 ang;

    if (arg0 == 0x58) {
        if (arg2->unk34 == NULL) {
            arg2->unk34 = func_8013FCDC(0x40, 1, D_80109040);
        }
        func_801D211C(&arg2->unk34->unk14, *arg1, 2);
        *arg1 += 2;
        func_801D211C(&arg2->unk34->unk10, *arg1, 4);
        *arg1 += 4;
        return 1;
    }
    if (arg0 == 0x59) {
        if (arg2->unk34 == NULL) {
            arg2->unk34 = func_8013FCDC(0x40, 1, D_80109040);
        }
        func_801D211C(&arg2->unk34->unk24, *arg1, 2);
        *arg1 += 2;
        func_801D211C(&arg2->unk34->unk20, *arg1, 4);
        *arg1 += 4;
        func_801D211C(&arg2->unk34->unk28[0], *arg1, 0xC);
        *arg1 += 0xC;
        return 1;
    }
    if (arg0 == 0x5A) {
        if (arg2->unk34 == NULL) {
            arg2->unk34 = func_8013FCDC(0x40, 1, D_80109040);
        }
        func_801D211C(&arg2->unk34->unk1C, *arg1, 2);
        *arg1 += 2;
        func_801D211C(&arg2->unk34->unk18, *arg1, 4);
        *arg1 += 4;
        return 1;
    }
    if (arg0 == 0x71) {
        func_801D211C(sp18, *arg1, 2);
        *arg1 += 2;
        if (sp18[0] != 0) {
            if (arg2->unk38 == NULL || arg2->unk38->unk55 == 0) {
                arg2->unk20 = func_8017DBA0(sp18[0]);
                if (arg2->unk20 == NULL) {
                    func_80139D70(func_801D2150(D_8025D578, D_8010904C, sp18[0], D_802904D0));
                }
            } else {
                func_80139D70(func_801D2150(D_8025D578, D_80109080, D_802904D0));
            }
        }
        return 1;
    }
    if (arg0 == 0x73) {
        if (arg2->unk34 == NULL) {
            arg2->unk34 = func_8013FCDC(0x40, 1, D_80109040);
        }
        func_801D211C(&arg2->unk34->unk0C, *arg1, 2);
        *arg1 += 2;
        func_801D211C(&arg2->unk34->unk00[0], *arg1, 0xC);
        *arg1 += 0xC;
        return 1;
    }
    if (arg0 == 0x74) {
        if (arg2->unk34 == NULL) {
            arg2->unk34 = func_8013FCDC(0x40, 1, D_80109040);
        }
        func_801D211C(&arg2->unk34->unk34[0], *arg1, 0xC);
        *arg1 += 0xC;
        return 1;
    }
    if (arg0 == 0x7B) {
        arg2->unk14 |= 0x40;
        if (arg2->unk2C == NULL) {
            arg2->unk2C = func_8013FCDC(0x98, 1, D_801090B8);
        }
        parent = arg2->unk20;
        if (parent == NULL) {
            return 1;
        }
        if (parent->unk2C == NULL) {
            return 1;
        }
        arg2->unk2C->unk04 = parent->unk2C->unk04;
        k = 10;
        j = 0;
        for (i = 0; i < 3; i++) {
            arg2->unk2C->unk38[i] += parent->unk2C->unk38[i];
            arg2->unk2C->unk5C[i] += parent->unk2C->unk38[i];
            if (parent->unk2C->unk04.b[i] == 0) {
                sp10[j] = arg2->unkB4[i] - parent->unkB4[i];
                j++;
            } else {
                k = i;
            }
        }
        if (k == 10) {
            return 1;
        }
        dist = sqrtf(sp10[0] * sp10[0] + sp10[1] * sp10[1]);
        ang = func_80147460(sp10[1], sp10[0]);
        if (k == 1) {
            ang -= parent->unk2C->unk38[1];
        } else {
            ang += parent->unk2C->unk38[k];
        }
        ang = func_801496C8(ang);
        sp10[0] = dist * func_801C4040(ang);
        sp10[1] = dist * func_801C6000(ang);
        j = 0;
        for (i = 0; i < 3; i++) {
            if (parent->unk2C->unk04.b[i] == 0) {
                arg2->unkB4[i] = sp10[j] + parent->unkB4[i];
                j++;
            }
        }
        return 1;
    }
    return 0;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80181A40/func_801857D4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80181A40/func_80186420.s")

s32 func_80187444(s16 arg0, u8 **arg1, Plat *arg2) {
    u16 sp10[8];
    f32 sp20[2];
    Orbit *p;
    s32 i;
    s32 j;
    s32 v;

    if (arg0 == 0xC4) {
        func_801D211C(sp10, *arg1, 6);
        *arg1 += 6;
        arg2->unk28->unk3A = sp10[0];
        arg2->unk28->unk2C = (s16)sp10[1];
        arg2->unk28->unk34 = (s16)sp10[1];
        arg2->unk28->unk38 = sp10[2];
        return 1;
    }
    if (arg0 == 0xC6) {
        func_801D211C(sp10, *arg1, 6);
        *arg1 += 6;
        arg2->unk28->unk4A = sp10[0];
        arg2->unk28->unk44 = (s16)sp10[1];
        arg2->unk28->unk48 = sp10[2];
        return 1;
    }
    if (arg0 == 0x75) {
        arg2->unk28 = func_8013FCDC(0x4C, 1, D_80109100);
        func_801D211C(sp10, *arg1, 2);
        *arg1 += 2;
        arg2->unk28->unk04[(s16)sp10[0]] = 1;
        if (arg2->unk38 == 0 || arg2->unk38->unk55 < 2) {
            func_801D211C(&arg2->unk28->unk18[0], *arg1, 0xC);
            *arg1 += 0xC;
            func_801D211C(arg2->unk28, *arg1, 4);
            *arg1 += 4;
        } else {
            func_80139D70(func_801D2150(D_8025D578, D_80109234, D_802904D0));
        }
        j = 0;
        for (i = 0; i < 3; i++) {
            if (arg2->unk28->unk04[i] == 0) {
                sp20[j] = arg2->unkB4[i] - arg2->unk28->unk18[i];
                j++;
            }
        }
        sqrtf(sp20[0] * sp20[0] + sp20[1] * sp20[1]);
        arg2->unk28->unk14 = arg2->unk28->unk24 = func_80147460(sp20[1], sp20[0]);
        return 1;
    }
    if (arg0 == 0x76) {
        if (arg2->unk28->unk10 == 0.0f) {
            func_801D211C(&arg2->unk28->unk08, *arg1, 2);
            *arg1 += 2;
            func_801D211C(sp10, *arg1, 2);
            *arg1 += 2;
            arg2->unk28->unk0C = sp10[0];
            p = arg2->unk28;
            p->unk0D = (p->unk0C - 1 >= 2) ? 1 : (p->unk0C - 1);

        } else {
            func_80139D70(func_801D2150(D_8025D578, D_80109278, D_802904D0));
        }
        return 1;
    }
    if (arg0 == 0x77) {
        if (arg2->unk28->unk0C == 0) {
            func_801D211C(&arg2->unk28->unk08, *arg1, 2);
            *arg1 += 2;
            func_801D211C(&arg2->unk28->unk10, *arg1, 4);
            *arg1 += 4;
        } else {
            func_80139D70(func_801D2150(D_8025D578, D_801092C0, D_802904D0));
        }
        return 1;
    }
    return 0;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80181A40/func_801877C0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80181A40/func_801884A4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80181A40/func_80188A5C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80181A40/func_80188F88.s")
