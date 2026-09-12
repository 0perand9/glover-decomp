#include "common.h"

typedef struct Model Model;

typedef struct Vec4f {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
    /* 0x0C */ f32 w;
} Vec4f;

typedef struct Actor {
    /* 0x00 */ s32   unk00;
    /* 0x04 */ u8    pad04[0x14];
    /* 0x18 */ f32   unk18;
    /* 0x1C */ u8    pad1C[0xC];
    /* 0x28 */ s32   unk28;
    /* 0x2C */ u8    pad2C[0x4];
    /* 0x30 */ f32   unk30;
    /* 0x34 */ f32   unk34;
    /* 0x38 */ f32   unk38;
    /* 0x3C */ f32   unk3C;
    /* 0x40 */ u8    pad40[0x5C];
    /* 0x9C */ Vec4f unk9C;
    /* 0xAC */ u8    padAC[0x10];
    /* 0xBC */ f32   unkBC;
    /* 0xC0 */ f32   unkC0;
    /* 0xC4 */ f32   unkC4;
    /* 0xC8 */ Model *unkC8;
    /* 0xCC */ u8    padCC[0x18];
} Actor;

typedef struct Slot {
    /* 0x00 */ u8     unk00[0x10];
    /* 0x10 */ Model *unk10;
    /* 0x14 */ s16    unk14;
    /* 0x16 */ u8     pad16[0xAA];
} Slot;

extern s8    D_801E7531;
extern Vec4f D_801ED3D0;
extern Actor D_802902D8;
extern Actor D_8029F978;
extern Actor D_80297940[];
extern Actor D_8029F5D8[];
extern Slot  D_801F0330[];

extern Model *D_8029F5CC;
extern Model *D_8029FA60;
extern Model *D_8029F460;
extern Model *D_8029F43C;
extern Model *D_8029F970;
extern Model *D_8029F0F0;
extern Model *D_802996E4;

extern u8 D_80105FC0[];
extern u8 D_80105FCC[];
extern u8 D_80105FD8[];
extern u8 D_80105FE8[];
extern u8 D_80105FF4[];
extern u8 D_80106004[];
extern u8 D_80106010[];
extern u8 D_8010601C[];
extern u8 D_8010602C[];
extern u8 D_80106038[];
extern u8 D_80106048[];
extern u8 D_80106054[];

extern f32 D_80106060;
extern f32 D_80106064;
extern f32 D_80106068;
extern f32 D_8010606C;
extern f32 D_80106070;
extern const f32 D_80106074;
extern const f32 D_80106078;
extern f32 D_8010607C;
extern f32 D_80106080;
extern f32 D_80106084;

extern s32  func_80139CA0(u8 *name);
extern void func_80151FD0(Model **dst, s32 handle, u8 *name, s32 arg3);
extern void func_80142700(Actor *actor, s32 arg1);
extern void func_80191284(Actor *actor, s32 arg1);
extern void func_8015C840(Actor *actor);
extern s32  func_801D2150(void *buf, void *fmt, ...);

static __inline void loadModel(Actor *a, u8 *name) {
    s32 handle;

    handle = func_80139CA0(name);
    func_80151FD0(&a->unkC8, handle, name, 1);
}

void func_80142A10(void) {
    u8 buf[0x10];
    Actor *p;
    s32 i;
    s32 handle;
    s8 type;
    f32 s1;
    f32 s2;

    p = &D_802902D8;
    p->unk00 = 0;
    p->unk28 |= 4;
    type = D_801E7531;
    if (type == 0x28) {
        loadModel(p, D_80105FC0);
        if (p->unkC8 != NULL) {
            func_80142700(p, -1);
            p->unk34 = 0.0f;
            p->unk38 = 0.0f;
            p->unk3C = 0.0f;
            p->unkBC = p->unkC0 = p->unkC4 = D_80106060;
            p->unk9C = D_801ED3D0;
        }
        p->unkBC = p->unkC0 = p->unkC4 = D_80106064;
        func_80191284(p, 0x26);
    } else {
        if (type >= 0x2C && type <= 0x2D) {
            loadModel(p, D_80105FCC);
            if (p->unkC8 != NULL) {
                func_80142700(p, -1);
                p->unk34 = 0.0f;
                p->unk38 = 0.0f;
                p->unk3C = 0.0f;
                p->unkBC = p->unkC0 = p->unkC4 = D_80106068;
                p->unk9C = D_801ED3D0;
            }
        } else {
            loadModel(p, D_80105FD8);
            if (p->unkC8 != NULL) {
                func_80142700(p, -1);
                p->unk34 = 0.0f;
                p->unk38 = 0.0f;
                p->unk3C = 0.0f;
                p->unkBC = p->unkC0 = p->unkC4 = D_80106068;
                p->unk9C = D_801ED3D0;
            }
        }
        p->unkBC = p->unkC0 = p->unkC4 = D_8010606C;
    }
    func_8015C840(p);

    p = &D_8029F978;
    p->unk00 = 0;
    p->unk28 |= 4;
    loadModel(p, D_80105FE8);
    if (p->unkC8 != NULL) {
        func_80142700(p, 0x1A);
        p->unk34 = 0.0f;
        p->unk38 = 0.0f;
        p->unk3C = 0.0f;
        p->unkBC = p->unkC0 = p->unkC4 = D_80106070;
        p->unk9C = D_801ED3D0;
    }
    func_8015C840(p);
    p->unkBC = p->unkC0 = p->unkC4 = D_8010607C;

    s1 = D_80106074;
    s2 = D_80106078;
    func_801D2150(buf, D_80105FF4);
    handle = func_80139CA0(buf);
    func_80151FD0(&D_8029F5CC, handle, buf, 0);
    func_801D2150(buf, D_80106004);
    handle = func_80139CA0(buf);
    func_80151FD0(&D_8029FA60, handle, buf, 0);
    func_801D2150(buf, D_80106010);
    handle = func_80139CA0(buf);
    func_80151FD0(&D_8029F460, handle, buf, 0);
    func_801D2150(buf, D_8010601C);
    handle = func_80139CA0(buf);
    func_80151FD0(&D_8029F43C, handle, buf, 0);
    func_801D2150(buf, D_8010602C);
    handle = func_80139CA0(buf);
    func_80151FD0(&D_8029F970, handle, buf, 0);
    func_801D2150(buf, D_80106038);
    handle = func_80139CA0(buf);
    func_80151FD0(&D_8029F0F0, handle, buf, 0);
    func_801D2150(buf, D_80106048);
    handle = func_80139CA0(buf);
    func_80151FD0(&D_802996E4, handle, buf, 0);

    for (i = 0; i < 3; i++) {
        p = &D_80297940[i];
        p->unk00 = 0;
        p->unk28 |= 4;
        loadModel(p, D_80105FE8);
        if (p->unkC8 != NULL) {
            func_80142700(p, 0);
            p->unk34 = 0.0f;
            p->unk38 = 0.0f;
            p->unk3C = 0.0f;
            p->unkBC = p->unkC0 = p->unkC4 = s1;
            p->unk9C = D_801ED3D0;
        }
        p->unkBC = p->unkC0 = p->unkC4 = s2;
    }

    s1 = D_80106080;
    s2 = D_80106084;
    for (i = 0; i < 4; i++) {
        p = &D_8029F5D8[i];
        p->unk00 = 0;
        p->unk28 |= 4;
        loadModel(p, D_80106054);
        if (p->unkC8 != NULL) {
            func_80142700(p, 0x10);
            p->unk34 = 0.0f;
            p->unk38 = 0.0f;
            p->unk3C = 0.0f;
            p->unkBC = p->unkC0 = p->unkC4 = s1;
            p->unk9C = D_801ED3D0;
        }
        p->unkBC = p->unkC0 = p->unkC4 = s2;
    }

    for (i = 0; i < 30; i++) {
        if (D_801F0330[i].unk14 == 0) {
            handle = func_80139CA0(D_801F0330[i].unk00);
            func_80151FD0(&D_801F0330[i].unk10, handle, D_801F0330[i].unk00, 0);
        }
    }
}
