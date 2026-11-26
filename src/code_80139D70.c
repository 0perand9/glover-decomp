#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

extern u8  D_8025D578[];
extern s32 D_80105BC4;
extern s32 sprintf(void *buf, void *fmt, ...);
extern void func_801C61F4(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);
extern u8 D_802B0D40[];
extern s32 D_801FB6A0;
extern u8  D_801EC7AA;
extern void osInitialize(void);
extern s32 osPiRawReadIo(u32 devAddr, u32 *data);
extern u8 D_80000430[];
extern u8 D_801EC7E8;
extern u8 D_801EC7E9;

typedef struct { u32 w0; u32 w1; } Gfx;

/* Graphics task wrapper: ten per buffer, two buffers, built by func_8013EB18.
 * Offsets confirmed against the disassembly. */
typedef struct {
    /* 0x00 */ s32   unk00;  /* 0x04 */ s32   unk04;
    /* 0x08 */ s32   unk08;  /* 0x0C */ s32   unk0C;
    /* 0x10 */ s32   unk10;  /* 0x14 */ s32   unk14;
    /* 0x18 */ void *unk18;  /* 0x1C */ s32   unk1C;
    /* 0x20 */ void *unk20;  /* 0x24 */ s32   unk24;
    /* 0x28 */ void *unk28;  /* 0x2C */ s32   unk2C;
    /* 0x30 */ void *unk30;  /* 0x34 */ s32   unk34;
    /* 0x38 */ void *unk38;  /* 0x3C */ void *unk3C;
    /* 0x40 */ void *unk40;  /* 0x44 */ u32   unk44;
    /* 0x48 */ void *unk48;  /* 0x4C */ s32   unk4C;
    /* 0x50 */ void *unk50;  /* 0x54 */ void *unk54;
} Task; /* 0x58 */





typedef struct Thing {
    /* 0x00 */ u8   pad00[0xC];
    /* 0x0C */ u16  unk0C;
    /* 0x0E */ u16  unk0E;
    /* 0x10 */ u8   pad10[0xC];
    /* 0x1C */ void *unk1C;
} Thing;


typedef struct {
    s32 unk0;
    s32 unk4;
} Sub;

typedef struct {
    u8   pad0[0xDC];
    Sub *unkDC;
} Obj;


typedef struct {
    s16 unk00;
} Msg;




extern s32  D_802586E8;
extern f32  D_80201000;
extern f64  D_80105CF4;
extern f64  D_80105CFC;
extern f64  D_80105D04;

extern u8 D_801EC7E7;
extern u8 D_80202060[];
extern u8 D_8025CF00[];
extern u8 D_8025D140[];
extern u8 D_80202220[];
extern u8 D_80202210[];
extern u8 D_801EA9E4[];
extern u8 D_801EAA14[];
extern u8 D_801E6790[];
extern u8 D_801E6850[];
extern u8 D_801E67AE[];
extern u8 D_801E686E[];
extern u8 D_801E67CC[];
extern u8 D_801E688C[];
extern u8 D_801E67EA[];
extern u8 D_801E68AA[];
extern u8 D_801E6808[];
extern u8 D_801E68C8[];
extern u8 D_801E6826[];
extern u8 D_801E68E6[];
extern u8  D_80202218;
extern u8  D_801EC7AE;
extern u8  D_801EC7AD;
extern s32 D_801E747C;
extern s32 D_80297BEC;
extern u8  D_801EAB29;
extern u8  D_801FA9A8;
extern u8  D_801FA9A9;
extern u8  D_801FA9AA;
extern u8  D_801E7584;
extern u8  D_801EC7D3;
extern s32 D_801EC818;
extern s32 D_80201004;
extern s32 D_801E7470;
extern s32 D_801E58A8;
extern s32  func_80133E60(void);
extern void func_80132A9C(void);
extern void func_80132A30(void);
extern void func_80132B08(void);
extern void func_80132BB0(void);
extern void func_80132C58(void);
extern void func_80132D54(void);
extern void func_801336E8(void);
extern void func_80132B5C(void);
extern void func_80132C04(void);
extern void func_80132CAC(void);
extern void func_80132D00(void);
extern void func_80132DA8(void);
/* Declared here rather than from <string.h>, and deliberately without
 * const/size_t: at -O2 this cc1 expands a standard-prototype memcpy()/
 * strlen() inline (lwl/lwr + swl/swr for a constant size), and the ROM
 * calls libc/string.c's out-of-line copy at 0x801D211C instead. A
 * prototype that conflicts with the builtin is what keeps the call. */
extern void memcpy(u8 *dst, u8 *src, s32 len);
extern void func_80145D88(void);
extern void func_8011E51C(void);
extern void func_8010FC84(void);
extern void func_8011EAB8(void);
extern s32  func_8013990C(s32 arg0);
extern void func_80128DF8(s32 arg0, s32 arg1, s32 arg2);
extern void func_80155AE4(u8 *name);
extern void func_80180A80(void);
extern void func_80123514(void);
extern void func_80125294(void);
extern void func_80120D18(void);
extern void func_80121FCC(void);
extern void func_80121FF4(void);
extern void func_80122D68(void);
extern void func_80122D90(void);
extern void func_8012860C(void);
extern s16 D_801EC7F6;
extern s32 D_80296C30;
extern s32 D_801FB268;
extern s32 D_801FB280;
extern s32 D_801EC7F0;
extern u8  D_801FA9B0;
extern s32  osGetCount(void);
extern void func_80180370(void);
extern void func_801CF530(s32 *arg0);
extern void func_801CF5B8(s32 *arg0);
extern void func_80135568(s32 arg0);
extern void func_8013407C(s32 arg0);
extern void func_80132FF4(void);
extern void func_8013305C(void);
extern void func_801330C4(void);
extern void func_8013312C(void);
extern void func_80133194(void);
extern void func_801331FC(void);
extern void func_80133264(void);
extern void func_80133350(void);
extern void func_801333D0(void);
extern void func_801334F0(void);
extern void func_80132990(void);

extern u8    D_801EC7A4;
extern u8    D_801EC7A5;
extern u8    D_801EC7A7;
extern u8    D_801EC7A8;
extern Obj  *D_8026A148;
typedef struct V3 { f32 x; f32 y; f32 z; } V3;
extern V3 D_8028F914;
extern V3 D_8028F920;
extern V3 D_8028FA00;
extern V3 D_8028FA0C;
extern V3 D_801F95C8;
extern V3 D_801F95F0;
extern s16   D_802902FE;
extern s16   D_8029F99E;
extern f32   D_8028F958;
extern f32   D_8028FB84;
extern s32   D_80284E98;
extern s32   D_80289398;
extern s32  *D_8028DA38;
extern s32   D_801EC7CC;
extern s32   D_80105CCC;
extern s32   D_802004E0;
extern f32   D_80105CD8;
extern f32   D_80105CDC;
extern f64   D_80105CE0;
extern f64   D_80105CE8;
extern f32   D_80105CF0;
extern void osRecvMesg(void *arg0, void *arg1, s32 arg2);
extern void func_80165230(void);
extern f32  func_8014944C(f32 arg0, f32 arg1);
extern f32  func_80148EBC(V3 *arg0, V3 *arg1);
extern void func_8014308C(void);
extern void func_8014CF98(void);
extern void func_8014B360(void);
extern void func_801B4BBC(void);
extern void func_8014AD0C(void);
extern void func_80145EAC(void);
extern void func_8014B03C(void);
extern void func_8014D3AC(void);
extern void func_80180644(void);
extern void func_80122F9C(void);

extern void func_80178E98(void);
extern void func_801BC240(void);
extern f32  func_801C4030(f32);
extern void func_8014ED2C(void);
extern void func_8014FE88(void);
extern void func_80181A40(void *, u16, u16);
extern s32  func_80124FF8(void);
extern void func_8017E49C(void);
extern void func_8018C55C(void);
extern void func_801B4D90(void);
extern void func_8018E380(void);
extern void func_801B6B3C(void);
extern void func_8018E7F4(void);
extern void func_8018AE5C(void);
extern void func_80179810(void);
extern void func_801B8824(void);
extern void func_801B7C0C(void);
extern void func_80194FE8(void);
extern void func_801A6B5C(void);
extern void func_8015D020(void *);
extern void func_801ACDFC(void);
extern void func_801366E8(void);
extern void func_80160EFC(void);
extern void func_801AEE04(void);
extern void func_80171924(void);
extern void func_80162FF8(void);
extern void func_801648E0(void);
extern void func_801A8528(void);
extern void func_8018978C(void);
extern void func_801B91D0(void);
extern void func_801B9C44(void);
extern void func_801BB128(void);
extern void func_8012C5E0(void);
extern void func_8012AE00(void);
extern s32 D_801F21A4;
extern s32 D_80105D14;
extern u8  D_801EC7D2;
extern s16 D_801EC7E0;
extern float D_801EC7F8;
extern f32 D_80105D1C;
extern f32 D_80105D20;
extern f32 D_80105D24;
extern f32 D_80105D28;
extern f32 D_80105D2C;
extern f32 D_80105D30;
extern f64 D_80105D34;
extern f64 D_80105D3C;
extern f32 D_80105D44;
extern f64 D_80105D48;
extern f32 D_80105D50;
extern f32 D_8028D8A4;
extern f32 D_8028D8A8;
extern f32 D_8028D8AC;
extern f32 D_801EEB7C;
extern f32 D_801EEB80;
extern f32 D_801EEB84;
extern f32 D_801EEB94;
extern f32 D_801EEB98;
extern f32 D_801EEB9C;
extern Thing *D_80297900;
extern Thing *D_80297904;
extern s8  D_801E7531;
extern s8  D_801E7530;
extern s32 D_8028FB68;
extern s32 D_8028FAF4;
extern s32 D_8028FB94;
extern s16 D_8029010A;
extern V3  D_8029F9D0;
extern V3  D_8029F9DC;
extern V3  D_8025D678;
extern V3  D_8029030C;
extern s32 D_8029F574;
extern s32 D_8029F9A0;
extern u8  D_802902D8[];
extern u8  D_8029F978[];
extern s32 D_801EC740;
extern f32 D_8028FB88;
extern u8  D_8028F8E0[];
extern s32 D_80290134;
extern s32 D_80290300;
extern V3  D_802900F8;
extern V3  D_80290350;
extern s32 D_801F9688;

extern u8 D_801ED403;
extern u8 D_801EC7E2;
extern u8 D_801EC7E3;
extern u8 D_801EC7E5;
extern u16 D_801EC878;


extern V3  D_80202248[];
extern f32 D_80202260;
extern f32 D_80202264;
extern f32 D_80202268;
extern V3  D_802586F8[];
extern f32 D_80105BE4;
extern f32 D_80105BE8;
extern f32 D_80105BEC;
extern s32 D_801EC7BC;
extern f32 D_8028F95C;
extern void func_801490AC(f32 *a, s32 *b, f32 c);
extern void func_801C5224(u8 *a, u8 *b, u8 *c, f32 d, f32 e, f32 f, f32 g, f32 h, f32 i, f32 j, f32 k, f32 l, s32 m, s32 n, f32 o, s32 p, s32 q, f32 r, s32 s, s32 t);

#define GPACK_RGBA5551(r, g, b, a) ((((r) << 8) & 0xF800) | \
                                    (((g) << 3) & 0x7C0) | \
                                    (((b) >> 2) & 0x3E) | ((a) & 0x1))

extern Gfx *D_80202240;
extern s16 D_80202270[8];
extern u8 D_801EC7F4;
extern u8 D_801EC7A6;
extern u8 D_801ED400;
extern u8 D_801ED401;
extern u8 D_801ED402;
extern s16 D_801EC7DA;
extern s16 D_801EC7DC;
extern s16 D_801EC7DE;
extern u8 D_801EC7E6;
extern f32 D_80105BF0;
extern f32 D_80105BF4;
extern f32 D_80105BF8;
extern void func_801C59C0(void *m, u16 *perspNorm, f32 fovy, f32 aspect, f32 near, f32 far, f32 scale);
extern void func_801C4510(void *m, f32 xEye, f32 yEye, f32 zEye, f32 xAt, f32 yAt, f32 zAt, f32 xUp, f32 yUp, f32 zUp);
extern u32 D_8025D0C8[];
extern u8 D_8025D578[];
extern u8 D_801EC7D0;

typedef struct { u8 pad[0x2B230]; } BigThing;

extern Task **D_80202244;
extern Gfx  *D_80202240;
extern Gfx   D_80025C60[];

extern void func_801D0480(s32 arg0, void *arg1, void *arg2, s32 arg3);
extern void osCreateThread(void *arg0, s32 arg1, void *arg2, void *arg3, void *arg4, s32 arg5);
extern void osStartThread(void *arg0);
extern void osSetThreadPri(s32 arg0, s32 arg1);
extern u8 D_801FBC80;
extern u8 D_801FBC50;
extern u8 D_801FFC98;
extern u8 D_801EC7AC;
extern void osCreateMesgQueue(void *arg0, void *arg1, s32 arg2);
extern u8 D_80201008;
extern u8 D_802586EC;
extern u8 D_80201C40;
extern u8 D_80258EF8;
extern u8 D_80201C28;
extern u8 D_802586F0;
extern u8 D_801FFE48;
extern u8 D_8020226C;
extern void osWritebackDCache(void *arg0, u32 arg1);
extern void osSendMesg(void *arg0, void *arg1, s32 arg2);
extern u8    D_801EC7D0;
extern s32   D_801EC7C8;
extern u8 *D_8025D0C0;
extern void *D_80201020;
extern void func_801802E0(void);
extern void func_8017F25C(void *arg0, s32 arg1, u8 arg2);
extern void func_8017F9A4(void *arg0, void *arg1, void *arg2);
extern void *func_8017F698(void *arg0);
extern void osViSetSpecialFeatures(s32 arg0);
extern void func_8013FC38(void *arg0, s32 arg1);
extern void func_80139C40(void);
extern void func_8011FD80(void);
extern void func_801473BC(void);
extern void func_80149750(void);
extern void func_80162BE0(void);
extern void func_801458E8(void);
extern void func_801456DC(void);
extern void func_801326F0(void);
extern void func_80155A44(void *arg0);
extern void func_80150EA4(s32 arg0);
extern s32   D_80000300;
extern u8    D_801FFE60[];
extern u8    D_801ED400;
extern u8    D_801ED401;
extern u8    D_801ED402;
extern u8    D_80258EE0;
extern u8    D_80200900;
extern u8    D_802008F8;
extern s16   D_802586E0;
extern u8    D_802B0D10;
extern Task *D_8025D0F0[10];
extern Task *D_8025D118[10];
extern Task  D_80200920[10];
extern Task  D_80200C90[10];
extern u8    D_802004F7;
extern u8    D_801F6030;
extern u8    D_80201028;
extern u8    D_801EC7F4;
extern BigThing D_80202280[];
extern u32 D_8025D0B8[];
extern void *D_8025D0BC;
extern u8    D_80092030;
extern u8    D_800B7830;
extern u8    D_80105D0C;
extern u8  D_8011C720;
extern u8  D_8011C7F0;
extern u8  D_801EC7EB;
extern s32 D_801EC7D4;
extern u8  D_801F2640;
extern u8  D_801F2E40;
extern u8  D_801BDB40;
extern void func_801BC710(void);
extern u8 D_430;

extern s32 D_801EFD50;
extern u8  D_8025D0B0;
extern void func_801804A0(s32 arg0, s32 *arg1);
extern void func_80180534(s32 arg0);
extern void func_801431AC(void);












/* Forward declarations for functions defined in this file,
 * generated from the definitions so they cannot drift. */
void func_80139D70(s32 arg0);
void func_80139D94(s32 arg0);
void func_80139DE8(void);
void func_80139ED4(void *arg0);
void func_80139F80(void);
void func_8013A018(s32 arg0, s32 arg1);
void func_8013A1F4(void);
void func_8013A284(void);
void func_8013A6B0(void);
void func_8013A874(void);
void func_8013C458(void);
void func_8013C9BC(void);
void func_8013CA1C(void);
void func_8013CBBC(void);
void func_8013CEEC(void);
void func_8013D24C(void);
void func_8013D4DC(void);
void func_8013D624(s32 arg0, s32 arg1);
void func_8013D8AC(void);
void func_8013D990(s32 arg0);
void func_8013DF34(s32 arg0);
void func_8013E1B0(s32 arg0);
void func_8013E90C(void);
void func_8013EB18(void *arg0);
void func_8013F2E4(void);
void func_8013F358(void);

/* Stub: takes an argument and does nothing. */
void func_80139D70(s32 arg0) {
}

void func_80139D94(s32 arg0) {
    func_80139D70(sprintf(&D_8025D578, &D_80105BC4, arg0));
}

void func_80139DE8(void) {
    u32 i;
    s32 *p;
    s32 sp20[16];

    osInitialize();
    p = (s32 *)0xFFB000;
    for (i = 0; i < 0x10; i++, p++) {
        osPiRawReadIo((u32)p, (u32 *)&sp20[i]);
    }
    osCreateThread(&D_801FB6A0, 1, func_80139ED4, 0, &D_801FBC50, D_801EC7AA);
    osStartThread(&D_801FB6A0);
}


void func_80139ED4(void *arg0) {
    func_801D0480(0x96, &D_801FBC80, &D_801FBC50, 0xC);
    osCreateThread(&D_801FFC98, 3, func_8013EB18, (void *)arg0, &D_801FFC98, D_801EC7AC);
    osStartThread(&D_801FFC98);
    osSetThreadPri(0, 0);
    for (;;) {
    }
}


void func_80139F80(void) {
    osCreateMesgQueue(&D_80201008, &D_802586EC, 1);
    osCreateMesgQueue(&D_80201C40, &D_80258EF8, 1);
    osCreateMesgQueue(&D_80201C28, &D_802586F0, 1);
    osCreateMesgQueue(&D_801FFE48, &D_8020226C, 1);
}

void func_8013A018(s32 arg0, s32 arg1) {
    D_80202244[arg0]->unk18 = &D_8011C720;
    D_80202244[arg0]->unk1C = (s32)&D_8011C7F0 - (s32)&D_8011C720;
    switch (D_801EC7EB) {
    case 4:
        D_80202244[arg0]->unk20 = func_801BC710;
        D_80202244[arg0]->unk28 = &D_801F2640;
        D_80202244[arg0]->unk3C = &D_80025C60[D_801EC7D4];
        D_80202244[arg0]->unk14 = 0;
        break;
    }
    if (arg1 != 0) {
        D_80202244[arg0]->unk20 = &D_801BDB40;
        D_80202244[arg0]->unk28 = &D_801F2E40;
    }
    D_80202244[arg0 + 1]->unk40 = D_80202240;
}


void func_8013A1F4(void) {
    Gfx *gfx;

    func_801C61F4(D_8025D0C0 + 0x40, 0, 0, 0);
    gfx = D_80202240++;
    gfx->w0 = 0x1020040;
    gfx->w1 = (u32)D_8025D0C0 + 0x80000040;
}

void func_8013A284(void) {
    u16 sp50;

    func_801C59C0(D_8025D0C0, &sp50, (f32)D_801EC7DE, 1.3333334f,
                  (f32)D_801EC7DC, (f32)D_801EC7DA, D_80105BE4);
    func_801490AC(&D_80202260, &D_801EC7BC, D_8028F95C);
    if (D_801EC7E9 == 2) {
        func_801C5224(D_8025D0C0 + 0x4080, D_8025D0C0 + 0x2B200, D_8025D0C0 + 0x2B220,
                      D_80202248[D_801EC7F4].x,
                      D_80202248[D_801EC7F4].y,
                      D_80202248[D_801EC7F4].z,
                      D_802586F8[D_801EC7F4].x,
                      D_802586F8[D_801EC7F4].y,
                      D_802586F8[D_801EC7F4].z,
                      D_80202260, D_80202264, D_80202268,
                      0, 0, D_80105BE8, 0, 0, D_80105BEC, 0x20, 0x20);
    } else {
        func_801C4510(D_8025D0C0 + 0x4080,
                      D_80202248[D_801EC7F4].x,
                      D_80202248[D_801EC7F4].y,
                      D_80202248[D_801EC7F4].z,
                      D_802586F8[D_801EC7F4].x,
                      D_802586F8[D_801EC7F4].y,
                      D_802586F8[D_801EC7F4].z,
                      D_80202260, D_80202264, D_80202268);
    }
    { Gfx *g = D_80202240++; g->w0 = 0x01030040; g->w1 = (u32)D_8025D0C0 + 0x80000000; }
    { Gfx *g = D_80202240++; g->w0 = 0x01010040; g->w1 = (u32)D_8025D0C0 + 0x80004080; }
    { Gfx *g = D_80202240++; g->w0 = 0xBC00000E; g->w1 = sp50; }
}

void func_8013A6B0(void) {
    u16 perspNorm;
    Gfx *g;

    g = D_80202240++;
    g->w0 = 0xE7000000;
    g->w1 = 0;

    func_801C59C0(D_8025D0C0, &perspNorm, (f32)D_801EC7DE, 1.3333334f, (f32)D_801EC7DC, (f32)D_801EC7DA, D_80105BF0);
    func_801C4510((u8 *)D_8025D0C0 + 0x40C0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, D_80105BF4, 0.0f, D_80105BF8, 0.0f);

    g = D_80202240++;
    g->w0 = 0x01030040;
    g->w1 = (u32)D_8025D0C0 + 0x80000000;

    g = D_80202240++;
    g->w0 = 0x01010040;
    g->w1 = (u32)D_8025D0C0 + 0x800040C0;

    g = D_80202240++;
    g->w0 = 0xBC00000E;
    g->w1 = perspNorm;

    D_801EC7E6 = 0;
}

void func_8013A874(void) {
    Gfx *g;

    g = D_80202240++;
    g->w0 = 0xE7000000;
    g->w1 = 0;
    g = D_80202240++;
    g->w0 = 0xB7000000;
    g->w1 = 0x205;
    if (D_801ED403 == 1) {
        g = D_80202240++;
        g->w0 = 0xB7000000;
        g->w1 = 0x00010000;
        g = D_80202240++;
        g->w0 = 0xBA001402;
        g->w1 = 0x00100000;
        if (D_801EC7E3 != 0) {
            if (D_801EC7E2 != 0) {
                g = D_80202240++;
                g->w0 = 0xFCFF97FF;
                g->w1 = 0xFFFCFE38;
            } else {
                g = D_80202240++;
                g->w0 = 0xFC127FFF;
                g->w1 = 0xFFFFF638;
            }
            g = D_80202240++;
            g->w0 = 0xFA000000;
            g->w1 = (s16)(D_801EC878 & 0xFF);
            if (D_801EC7E5 == 0 && D_801EC7E6 != 0) {
                g = D_80202240++;
                g->w0 = 0xB7000000;
                g->w1 = 1;
                g = D_80202240++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C1849D8 : 0xC81049D8;
            } else if (D_801EC7E5 == 2 && D_801EC7E6 != 0) {
                g = D_80202240++;
                g->w0 = 0xB7000000;
                g->w1 = 1;
                g = D_80202240++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C184A50 : 0xC8104A50;
            } else if (D_801EC7E5 == 0 && D_801EC7E6 == 0) {
                g = D_80202240++;
                g->w0 = 0xB6000000;
                g->w1 = 1;
                g = D_80202240++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C1841C8 : 0xC81041C8;
            } else if (D_801EC7E5 == 1 && D_801EC7E6 != 0) {
                g = D_80202240++;
                g->w0 = 0xB7000000;
                g->w1 = 1;
                g = D_80202240++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C192038 : 0xC8112038;
            } else if (D_801EC7E5 == 1 && D_801EC7E6 == 0) {
                g = D_80202240++;
                g->w0 = 0xB6000000;
                g->w1 = 1;
                g = D_80202240++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C192008 : 0xC8112008;
            } else {
                g = D_80202240++;
                g->w0 = 0xB6000000;
                g->w1 = 1;
                g = D_80202240++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C184240 : 0xC8104240;
            }
        } else if (D_801EC7E2 != 0) {
            g = D_80202240++;
            g->w0 = 0xFC127FFF;
            g->w1 = 0xFFFFF238;
            if (D_801EC7E5 == 0 && D_801EC7E6 != 0) {
                g = D_80202240++;
                g->w0 = 0xB7000000;
                g->w1 = 1;
                g = D_80202240++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C193078 : 0xC8113078;
            } else if (D_801EC7E5 == 2 && D_801EC7E6 != 0) {
                g = D_80202240++;
                g->w0 = 0xB7000000;
                g->w1 = 1;
                g = D_80202240++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C193078 : 0xC8113078;
            } else if (D_801EC7E5 == 0 && D_801EC7E6 == 0) {
                g = D_80202240++;
                g->w0 = 0xB6000000;
                g->w1 = 1;
                g = D_80202240++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C193048 : 0xC8113048;
            } else if (D_801EC7E5 == 1 && D_801EC7E6 != 0) {
                g = D_80202240++;
                g->w0 = 0xB7000000;
                g->w1 = 1;
                g = D_80202240++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C193078 : 0xC8113078;
            } else if (D_801EC7E5 == 1 && D_801EC7E6 == 0) {
                g = D_80202240++;
                g->w0 = 0xB6000000;
                g->w1 = 1;
                g = D_80202240++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C193048 : 0xC8113048;
            } else {
                g = D_80202240++;
                g->w0 = 0xB6000000;
                g->w1 = 1;
                g = D_80202240++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0F0A7008 : 0xCB027008;
            }
        } else {
            g = D_80202240++;
            g->w0 = 0xFC127FFF;
            g->w1 = 0xFFFFF638;
            if (D_801EC7E5 == 0 && D_801EC7E6 != 0) {
                g = D_80202240++;
                g->w0 = 0xB7000000;
                g->w1 = 1;
                g = D_80202240++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C192078 : 0xC8112078;
            } else if (D_801EC7E5 == 2 && D_801EC7E6 != 0) {
                g = D_80202240++;
                g->w0 = 0xB7000000;
                g->w1 = 1;
                g = D_80202240++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C192230 : 0xC8112230;
            } else if (D_801EC7E5 == 0 && D_801EC7E6 == 0) {
                g = D_80202240++;
                g->w0 = 0xB6000000;
                g->w1 = 1;
                g = D_80202240++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C192048 : 0xC8112048;
            } else if (D_801EC7E5 == 1 && D_801EC7E6 != 0) {
                g = D_80202240++;
                g->w0 = 0xB7000000;
                g->w1 = 1;
                g = D_80202240++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C192038 : 0xC8112038;
            } else if (D_801EC7E5 == 1 && D_801EC7E6 == 0) {
                g = D_80202240++;
                g->w0 = 0xB6000000;
                g->w1 = 1;
                g = D_80202240++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C192008 : 0xC8112008;
            } else {
                g = D_80202240++;
                g->w0 = 0xB6000000;
                g->w1 = 1;
                g = D_80202240++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0F0A4000 : 0xCB024000;
            }
        }
    } else {
        if (D_801EC7E2 != 0) {
            g = D_80202240++;
            g->w0 = 0xFC127E24;
            g->w1 = 0xFF33F9FF;
        } else {
            g = D_80202240++;
            g->w0 = 0xFC127E24;
            g->w1 = 0xFFFFF7FB;
        }
        g = D_80202240++;
        g->w0 = 0xFA000000;
        g->w1 = (s16)(D_801EC878 & 0xFF);
        if (D_801EC7E3 != 0) {
            if (D_801EC7E5 == 0 && D_801EC7E6 != 0) {
                g = D_80202240++;
                g->w0 = 0xB7000000;
                g->w1 = 1;
                g = D_80202240++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C1849D8 : 0x005049D8;
            } else if (D_801EC7E5 == 2 && D_801EC7E6 != 0) {
                g = D_80202240++;
                g->w0 = 0xB7000000;
                g->w1 = 1;
                g = D_80202240++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C184A50 : 0x00504A50;
            } else if (D_801EC7E5 == 0 && D_801EC7E6 == 0) {
                g = D_80202240++;
                g->w0 = 0xB6000000;
                g->w1 = 1;
                g = D_80202240++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C1841C8 : 0x005041C8;
            } else if (D_801EC7E5 == 1 && D_801EC7E6 != 0) {
                g = D_80202240++;
                g->w0 = 0xB7000000;
                g->w1 = 1;
                g = D_80202240++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C192038 : 0x00552038;
            } else if (D_801EC7E5 == 1 && D_801EC7E6 == 0) {
                g = D_80202240++;
                g->w0 = 0xB6000000;
                g->w1 = 1;
                g = D_80202240++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C192008 : 0x00552008;
            } else {
                g = D_80202240++;
                g->w0 = 0xB6000000;
                g->w1 = 1;
                g = D_80202240++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C184240 : 0x00504240;
            }
        } else if (D_801EC7E2 != 0) {
            g = D_80202240++;
            g->w0 = 0xFC127E24;
            g->w1 = 0xFF33F9FF;
            if (D_801EC7E5 == 0 && D_801EC7E6 != 0) {
                g = D_80202240++;
                g->w0 = 0xB7000000;
                g->w1 = 1;
                g = D_80202240++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C193078 : 0x00553078;
            } else if (D_801EC7E5 == 2 && D_801EC7E6 != 0) {
                g = D_80202240++;
                g->w0 = 0xB7000000;
                g->w1 = 1;
                g = D_80202240++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C193078 : 0x00553078;
            } else if (D_801EC7E5 == 0 && D_801EC7E6 == 0) {
                g = D_80202240++;
                g->w0 = 0xB6000000;
                g->w1 = 1;
                g = D_80202240++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C193048 : 0x00553048;
            } else if (D_801EC7E5 == 1 && D_801EC7E6 != 0) {
                g = D_80202240++;
                g->w0 = 0xB7000000;
                g->w1 = 1;
                g = D_80202240++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C193078 : 0x00553078;
            } else if (D_801EC7E5 == 1 && D_801EC7E6 == 0) {
                g = D_80202240++;
                g->w0 = 0xB6000000;
                g->w1 = 1;
                g = D_80202240++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C193048 : 0x00553048;
            } else {
                g = D_80202240++;
                g->w0 = 0xB6000000;
                g->w1 = 1;
                g = D_80202240++;
                g->w0 = 0xB900031D;
                g->w1 = 0x0F0A7008;
            }
        } else {
            if (D_801EC7E5 == 0 && D_801EC7E6 != 0) {
                g = D_80202240++;
                g->w0 = 0xB7000000;
                g->w1 = 1;
                g = D_80202240++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C192078 : 0x00552078;
            } else if (D_801EC7E5 == 2 && D_801EC7E6 != 0) {
                g = D_80202240++;
                g->w0 = 0xB7000000;
                g->w1 = 1;
                g = D_80202240++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C192230 : 0x00552230;
            } else if (D_801EC7E5 == 0 && D_801EC7E6 == 0) {
                g = D_80202240++;
                g->w0 = 0xB6000000;
                g->w1 = 1;
                g = D_80202240++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C192048 : 0x00552048;
            } else if (D_801EC7E5 == 1 && D_801EC7E6 != 0) {
                g = D_80202240++;
                g->w0 = 0xB7000000;
                g->w1 = 1;
                g = D_80202240++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C192038 : 0x00552038;
            } else if (D_801EC7E5 == 1 && D_801EC7E6 == 0) {
                g = D_80202240++;
                g->w0 = 0xB6000000;
                g->w1 = 1;
                g = D_80202240++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C192008 : 0x00552008;
            } else {
                g = D_80202240++;
                g->w0 = 0xB6000000;
                g->w1 = 1;
                g = D_80202240++;
                g->w0 = 0xB900031D;
                g->w1 = 0x0F0A4000;
            }
        }
    }
}

void func_8013C458(void) {
    switch (D_801EC7E7) {
    case 1:
        { Gfx *g = D_80202240++; g->w0 = 0xBC000404; g->w1 = 1; }
        { Gfx *g = D_80202240++; g->w0 = 0xBC000C04; g->w1 = 1; }
        { Gfx *g = D_80202240++; g->w0 = 0xBC001404; g->w1 = 0xFFFF; }
        { Gfx *g = D_80202240++; g->w0 = 0xBC001C04; g->w1 = 0xFFFF; }
        break;
    case 2:
        { Gfx *g = D_80202240++; g->w0 = 0xBC000404; g->w1 = 2; }
        { Gfx *g = D_80202240++; g->w0 = 0xBC000C04; g->w1 = 2; }
        { Gfx *g = D_80202240++; g->w0 = 0xBC001404; g->w1 = 0xFFFE; }
        { Gfx *g = D_80202240++; g->w0 = 0xBC001C04; g->w1 = 0xFFFE; }
        break;
    case 3:
        { Gfx *g = D_80202240++; g->w0 = 0xBC000404; g->w1 = 3; }
        { Gfx *g = D_80202240++; g->w0 = 0xBC000C04; g->w1 = 3; }
        { Gfx *g = D_80202240++; g->w0 = 0xBC001404; g->w1 = 0xFFFD; }
        { Gfx *g = D_80202240++; g->w0 = 0xBC001C04; g->w1 = 0xFFFD; }
        break;
    case 4:
        { Gfx *g = D_80202240++; g->w0 = 0xBC000404; g->w1 = 4; }
        { Gfx *g = D_80202240++; g->w0 = 0xBC000C04; g->w1 = 4; }
        { Gfx *g = D_80202240++; g->w0 = 0xBC001404; g->w1 = 0xFFFC; }
        { Gfx *g = D_80202240++; g->w0 = 0xBC001C04; g->w1 = 0xFFFC; }
        break;
    case 5:
        { Gfx *g = D_80202240++; g->w0 = 0xBC000404; g->w1 = 5; }
        { Gfx *g = D_80202240++; g->w0 = 0xBC000C04; g->w1 = 5; }
        { Gfx *g = D_80202240++; g->w0 = 0xBC001404; g->w1 = 0xFFFB; }
        { Gfx *g = D_80202240++; g->w0 = 0xBC001C04; g->w1 = 0xFFFB; }
        break;
    case 6:
        { Gfx *g = D_80202240++; g->w0 = 0xBC000404; g->w1 = 6; }
        { Gfx *g = D_80202240++; g->w0 = 0xBC000C04; g->w1 = 6; }
        { Gfx *g = D_80202240++; g->w0 = 0xBC001404; g->w1 = 0xFFFA; }
        { Gfx *g = D_80202240++; g->w0 = 0xBC001C04; g->w1 = 0xFFFA; }
        break;
    }
}

/* Tear down profiling scope 3 and reset the pause state. */
void func_8013C9BC(void) {
    func_801804A0(3, "NEAR");
    D_801EFD50 = 0;
    func_80180534(3);
    func_801431AC();
    D_8025D0B0 = 0;
}

void func_8013CA1C(void) {
    Gfx *g;

    D_80202270[0] = 0x280;
    D_80202270[1] = 0x1E0;
    D_80202270[2] = 0x1FF;
    D_80202270[3] = 0;
    D_80202270[4] = 0x280;
    D_80202270[5] = 0x1E0;
    D_80202270[6] = 0x1FF;
    D_80202270[7] = 0;

    g = D_80202240++;
    g->w0 = 0x03800010;
    g->w1 = (u32)D_80202270;

    g = D_80202240++;
    g->w0 = 0xB6000000;
    g->w1 = 0x001F3205;

    g = D_80202240++;
    g->w0 = 0xB7000000;
    g->w1 = 0x2000;

    if (D_801EC7E9 == 1) { 
        g = D_80202240++;
        g->w0 = 0xB7000000;
        g->w1 = 0x204;
    }
    if (D_801EC7E9 == 2) {
        g = D_80202240++;
        g->w0 = 0xB7000000;
        g->w1 = 0x20204;
    }
}

void func_8013CBBC(void) {
    { Gfx *g = D_80202240++; g->w0 = 0xBA001701; g->w1 = 0; }
    { Gfx *g = D_80202240++; g->w0 = 0xED000000; g->w1 = 0x005003C0; }
    { Gfx *g = D_80202240++; g->w0 = 0xBA001001; g->w1 = 0; }
    { Gfx *g = D_80202240++; g->w0 = 0xBA000E02; g->w1 = 0; }
    { Gfx *g = D_80202240++; g->w0 = 0xBA001102; g->w1 = 0; }
    { Gfx *g = D_80202240++; g->w0 = 0xBA001301; g->w1 = 0x00080000; }
    { Gfx *g = D_80202240++; g->w0 = 0xBA000C02; g->w1 = 0x2000; }
    { Gfx *g = D_80202240++; g->w0 = 0xBA000903; g->w1 = 0xC00; }
    { Gfx *g = D_80202240++; g->w0 = 0xBA000801; g->w1 = 0; }
    { Gfx *g = D_80202240++; g->w0 = 0xB9000002; g->w1 = 0; }
    { Gfx *g = D_80202240++; g->w0 = 0xF9000000; g->w1 = 0xFFFFFF00; }
    { Gfx *g = D_80202240++; g->w0 = 0xBA000602; g->w1 = 0; }
    { Gfx *g = D_80202240++; g->w0 = 0xFE000000; g->w1 = (u32)D_80000430; }
    { Gfx *g = D_80202240++; g->w0 = 0xFA000000; g->w1 = 0xFF; }
    { Gfx *g = D_80202240++; g->w0 = 0xB9000201; g->w1 = 0; }
    { Gfx *g = D_80202240++; g->w0 = 0xE7000000; g->w1 = 0; }
}

void func_8013CEEC(void) {
    func_8013CBBC();
    func_8013CA1C();
    if (D_801EC7E8 != 0) {
        { Gfx *g = D_80202240++; g->w0 = 0xBA000C02; g->w1 = 0x2000; }
        if (D_801EC7E8 == 2) {
            { Gfx *g = D_80202240++; g->w0 = 0xBB002801; g->w1 = 0xFFFFFFFF; }
            { Gfx *g = D_80202240++; g->w0 = 0xBA001102; g->w1 = 0; }
            { Gfx *g = D_80202240++; g->w0 = 0xBA001001; g->w1 = 0x10000; }
            { Gfx *g = D_80202240++; g->w0 = 0xBA001701; g->w1 = 0x800000; }
            if (D_801EC7E9 == 0) {
                { Gfx *g = D_80202240++; g->w0 = 0xFC26A1FF; g->w1 = 0x1FFC923C; }
            } else {
                { Gfx *g = D_80202240++; g->w0 = 0xFC26A004; g->w1 = 0x1FFC93FC; }
            }
        } else {
            { Gfx *g = D_80202240++; g->w0 = 0xBB000001; g->w1 = 0xFFFFFFFF; }
            if (D_801EC7E9 == 0) {
                { Gfx *g = D_80202240++; g->w0 = 0xFCFFFFFF; g->w1 = 0xFFFCF87C; }
            } else {
                { Gfx *g = D_80202240++; g->w0 = 0xFC127E24; g->w1 = 0xFFFFF9FC; }
            }
        }
    } else {
        { Gfx *g = D_80202240++; g->w0 = 0xBB000000; g->w1 = 0; }
        if (D_801EC7E9 == 0) {
            { Gfx *g = D_80202240++; g->w0 = 0xFCFFFFFF; g->w1 = 0xFFFDF6FB; }
        } else {
            { Gfx *g = D_80202240++; g->w0 = 0xFCFFFFFF; g->w1 = 0xFFFE793C; }
        }
    }
}

void func_8013D24C(void) {
    Gfx *g;

    g = D_80202240++;
    g->w0 = 0xBA001402;
    g->w1 = 0x00300000;

    g = D_80202240++;
    g->w0 = 0xFF10013F;
    g->w1 = D_8025D0B8[D_801EC7F4] + 0x80000000;

    if (D_801EC7A6 != 0) {
        g = D_80202240++;
        g->w0 = 0xF7000000;
        g->w1 = (GPACK_RGBA5551(D_801ED400, D_801ED401, D_801ED402, 1) << 16) |
                GPACK_RGBA5551(D_801ED400, D_801ED401, D_801ED402, 1);
    } else {
        g = D_80202240++;
        g->w0 = 0xF7000000;
        g->w1 = 0x00010001;
    }

    g = D_80202240++;
    g->w0 = 0xF64FC3BC;
    g->w1 = 0;

    g = D_80202240++;
    g->w0 = 0xE7000000;
    g->w1 = 0;

    if (D_801EC7E8 == 2) {
        g = D_80202240++;
        g->w0 = 0xBA001402;
        g->w1 = 0x00100000;
    } else {
        g = D_80202240++;
        g->w0 = 0xBA001402;
        g->w1 = 0;
    }
}

void func_8013D4DC(void) {
    Gfx *gfx;

    gfx = D_80202240++;
    gfx->w0 = 0xFF10013F;
    gfx->w1 = (u32)&D_430;
    gfx = D_80202240++;
    gfx->w0 = 0xE7000000;
    gfx->w1 = 0;
    gfx = D_80202240++;
    gfx->w0 = 0xBA001402;
    gfx->w1 = 0x00300000;
    gfx = D_80202240++;
    gfx->w0 = 0xF7000000;
    gfx->w1 = 0xFFFCFFFC;
    gfx = D_80202240++;
    gfx->w0 = 0xF64FC3BC;
    gfx->w1 = 0;
    gfx = D_80202240++;
    gfx->w0 = 0xE7000000;
    gfx->w1 = 0;
}

void func_8013D624(s32 arg0, s32 arg1) {
    s32 unused;
    Gfx *g;

    g = D_80202240++;
    g->w0 = 0xE9000000;
    g->w1 = 0;

    g = D_80202240++;
    g->w0 = 0xB8000000;
    g->w1 = 0;

    D_80202244[D_801EC7D0]->unk44 = (D_80202240 - (Gfx *)D_80202244[D_801EC7D0]->unk40) * sizeof(Gfx);
    D_8025D0C8[D_801EC7D0] = D_80202244[D_801EC7D0]->unk44;

    if (D_80202244[D_801EC7D0]->unk44 >= 0x4E20) {
        func_80139D70(sprintf(D_8025D578, "Overran the graphics list......."));
        return;
        func_80139D94((s32)"GFX LIST");
    }

    func_8013A018(D_801EC7D0, arg0);
    D_80202244[D_801EC7D0]->unk08 = arg1;
    D_80202244[D_801EC7D0]->unk0C = D_8025D0B8[D_801EC7F4];

    if (arg1 == 0x40) {
        unused = (D_80202240 - ((Gfx *)D_8025D0C0 + 0x820)) * sizeof(Gfx);
        D_801EC7F4 ^= 1;
    }

    D_801EC7D0++;
}

void func_8013D8AC(void) {
    s32 i;

    if (D_801EC7D0 == 1) {
        return;
    }
    osWritebackDCache(D_8025D0C0, 0x2B230);
    i = 1;
    while (i < D_801EC7D0) {
        osSendMesg(D_80201020, D_80202244[i], 1);
        D_801EC7C8++;
        i++;
    }
}


void func_8013D990(s32 arg0) {
    Msg *msg;

    msg = NULL;
    D_80202218 = func_80133E60();
    D_80202218 = func_80133E60();
    func_80132A9C();
    osCreateThread(D_80202060, 6, func_8013DF34, (void *)arg0, D_80202060, D_801EC7AE);
    osStartThread(D_80202060);
    func_80132A30();
    osCreateMesgQueue(D_8025D140, D_80202220, 8);
    func_8017F9A4(D_801FFE60, D_80202210, D_8025D140);
    osCreateThread(D_8025CF00, 4, func_8013E1B0, (void *)arg0, D_8025CF00, D_801EC7AD);
    osStartThread(D_8025CF00);
    D_801E747C = 0;
    D_80297BEC = 0;

    if (D_801EAB29 != 0) {
        func_80132B08();
        func_80132BB0();
        func_80132C58();
        func_80132D54();
        func_801336E8();
    } else {
        memcpy(D_801EA9E4, D_801EAA14, 0x30);
        memcpy(D_801E6790, D_801E6850, 0x1E);
        memcpy(D_801E67AE, D_801E686E, 0x1E);
        memcpy(D_801E67CC, D_801E688C, 0x1E);
        memcpy(D_801E67EA, D_801E68AA, 0x1E);
        memcpy(D_801E6808, D_801E68C8, 0x1E);
        memcpy(D_801E6826, D_801E68E6, 0x1E);
        func_80132B5C();
        func_80132C04();
        func_80132CAC();
        func_80132D00();
        func_80132DA8();
        D_801FA9A8 = 0x42;
        D_801FA9A9 = 0x54;
        D_801FA9AA = 0x41;
    }

    D_801E7530 = 1;

    while (1) {
        osRecvMesg(D_8025D140, &msg, 1);
        func_80145D88();

        if (msg->unk00 == 9) {
            if (D_801E7530 == 2) {
                func_8011E51C();
            } else if (D_801E7530 == 1) {
                func_8010FC84();
            } else if (D_801E7530 == 0xF) {
                func_8011EAB8();
            }
        }

        if (msg->unk00 == 9) {
            switch (D_801E7530) {
                case 2:
                case 15:
                    break;
                case 1:
                    D_8025D0B0 = 1;
                    D_801EC818 = 0;
                    D_802004E0++;
                    D_80201004++;
                    break;
                case 5:
                    if (!(D_801E7584 & 1) && D_801E7531 != 0x2F) {
                        if (func_8013990C(D_80202218) != 0 ||
                            (D_8026A148->unkDC != NULL && D_8026A148->unkDC->unk4 != 0)) {
                            func_80128DF8(0xE, 1, 1);
                        }
                    }
                    /* fallthrough */
                case 4:
                    if (D_802004E0 == 1) {
                        func_80155AE4("doPolu");
                    }
                    func_8013F358();
                    func_80180A80();
                    D_8025D0B0 = 1;
                    D_801EC818 = 1;
                    if (D_801EC7D3 == 0) {
                        D_802004E0++;
                    }
                    D_80201004++;
                    func_80123514();
                    if (D_801E7470 != 0) {
                        func_80125294();
                    }
                    D_801E58A8 = 0;
                    break;
                case 7:
                    func_80120D18();
                    break;
                case 8:
                    func_80121FCC();
                    break;
                case 9:
                    func_80121FF4();
                    break;
                case 10:
                    func_80122D68();
                    break;
                case 13:
                    func_80122D90();
                    break;
                case 14:
                    D_8025D0B0 = 1;
                    func_8012860C();
                    break;
            }
        }
    }
}




void func_8013DF34(s32 arg0) {
    u8 sp10[24];
    u8 sp28[32];
    u8 sp48[8];
    s16 *sp50 = NULL;
    s32 sp54;

    osCreateMesgQueue(sp10, sp28, 8);
    func_8017F9A4(&D_801FFE60, sp48, sp10);

    while (1) {
        if (D_801EC7F6 == 0) {
            osRecvMesg(sp10, &sp50, 1);
            if (*sp50 == 9) {
                D_80296C30 = osGetCount();
                func_80180370();
                func_801804A0(2, "CONTROL");
                func_801CF530(&D_801FB268);
                osRecvMesg(&D_801FB268, NULL, 1);
                func_801CF5B8(&D_801FB280);
                if (D_801EC7F0 == 2) {
                    func_80135568(D_80202218);
                } else {
                    func_8013407C(D_80202218);
                }
                func_80180534(2);
                if (D_801FA9B0 != 0) {
                    sp54 = D_801EC7F6;
                    D_801EC7F6 = 1;
                    switch (D_801FA9B0) {
                        case 1:
                            func_80132FF4();
                            break;
                        case 2:
                            func_8013305C();
                            break;
                        case 4:
                            func_801330C4();
                            break;
                        case 5:
                            func_8013312C();
                            break;
                        case 6:
                            func_80133194();
                            break;
                        case 7:
                            func_801331FC();
                            break;
                        case 8:
                            func_80133264();
                            break;
                        case 9:
                            func_80133350();
                            break;
                        case 11:
                            func_801333D0();
                            break;
                        case 10:
                            func_801334F0();
                            break;
                    }
                    func_80132990();
                    D_801EC7F6 = sp54;
                }
            }
        }
    }
}




void func_8013E1B0(s32 arg0) {
    s32 sp10 = 0;
    s16 *sp14 = NULL;
    f32 sp18;
    f32 sp1C;

    while (1) {
        osRecvMesg(&D_80258EE0, &sp14, 1);
        switch (*sp14) {
        case 9:
            if (D_801EC7C8 == 0) {
                if (D_801EC7A5 == 1) {
                    D_801EC7A6 = 1;
                }
                if (D_801EC7A5 == 0) {
                    D_801EC7A6 = 0;
                }
            }
            if (D_801E7531 >= 0x2E) {
                if (D_8026A148->unkDC == NULL || D_8026A148->unkDC->unk4 == 0) {
                    D_8028F914 = D_801F95C8;
                    D_8028FA00 = D_801F95F0;
                }
                D_802902FE = 0;
                D_8029F99E = 0;
            }
            D_80202248[D_801EC7F4] = D_8028F914;
            D_802586F8[D_801EC7F4] = D_8028FA00;
            func_80165230();
            if (D_801E7530 != 1 && D_801E7530 != 2 && D_802004E0 >= 0xB && D_801E7531 >= 0x2E) {
                if (D_801E7531 == 0x28) {
                    sp1C = D_80105CD8;
                } else {
                    sp1C = D_80105CDC;
                }
                if (func_8014944C(D_8028F958, D_8028FB84) > D_80105CE0 ||
                    func_8014944C(D_8028F95C, D_8028FB88) > D_80105CE8 ||
                    (func_80148EBC(&D_8028F914, &D_8028F920) > sp1C &&
                     (sp18 = (func_80148EBC(&D_8028FA00, &D_8028FA0C) > sp1C) ? D_80105CF0 : 0.0f) != 0.0f)) {
                    D_8028F920 = D_8028F914;
                    D_8028FA0C = D_8028FA00;
                    func_8013A284();
                }
            }
            if (D_801EC7A8 != 0) {
                break;
            }
            if (D_801EC7F4 != 0) {
                D_8028DA38 = &D_80284E98;
            } else {
                D_8028DA38 = &D_80289398;
            }
            D_801EC7CC++;
            func_801804A0(1, &D_80105CCC);
            func_8013D8AC();
            D_8025D0C0 = (u8 *)&D_80202280[D_801EC7F4];
            D_80202244 = &D_8025D0F0[D_801EC7F4 * 10];
            D_80202240 = (Gfx *)(D_8025D0C0 + 0x4100);
            D_801EC7D0 = 1;
            D_80202244[D_801EC7D0]->unk40 = D_80202240;
            func_8013CEEC();
            func_8013D4DC();
            func_8013D24C();
            func_8013D624(0, 0);
            if (D_801EC7A6 == 0 && D_801EC7A7 == 0) {
                goto block_874;
            }
    func_80180534(1);
    if (D_801EC7A4 == 0) {
        D_801EC7A4 = 1;
        func_8014308C();
    }
    func_801804A0(1, &D_80105CCC);
    func_8013A284();
    if (D_801E7530 == 2 || D_801E7530 == 0xF || func_80124FF8() != 0) {
        func_8014CF98();
    }
    func_8014B360();
    func_8013D624(1, 0);
    func_80180534(1);
    if (D_801EC7A7 != 0) {
        goto block_874;
    }
    if (D_801E7530 != 0xD) {
        if (D_801EC7D2 == 0 && D_802004E0 >= 3) {
            func_801B4BBC();
        }
        func_8013C9BC();
    }
    func_801804A0(1, &D_80105CCC);
    func_8014AD0C();
    func_80145EAC();
    func_8014B03C();
    func_8014D3AC();
    func_8013D624(0, 0);
        block_874:
            func_80180644();
            func_8013D624(0, 0x40);
            sp10 = D_80202240 - ((Gfx *)D_8025D0C0 + 0x820);
            func_80122F9C();
            func_80180534(1);
            break;
        case 2:
            D_801EC7C8--;
            break;
        }
    }
}





void func_8013E90C(void) {
    s32 start;
    s32 end;
    register f64 delta;

    osRecvMesg(&D_80258EE0, NULL, 1);
    osRecvMesg(&D_80258EE0, NULL, 1);
    osRecvMesg(&D_80258EE0, NULL, 1);
    osRecvMesg(&D_80258EE0, NULL, 1);
    osRecvMesg(&D_80258EE0, NULL, 1);
    osRecvMesg(&D_80258EE0, NULL, 1);
    osRecvMesg(&D_80258EE0, NULL, 1);
    osRecvMesg(&D_80258EE0, NULL, 1);
    osRecvMesg(&D_80258EE0, NULL, 1);
    osRecvMesg(&D_80258EE0, NULL, 1);
    osRecvMesg(&D_80258EE0, NULL, 1);
    osRecvMesg(&D_80258EE0, NULL, 1);
    start = osGetCount();
    osRecvMesg(&D_80258EE0, NULL, 1);
    end = osGetCount();

    D_802586E8 = end - start;

    /* (f64)(u32)(end - start), spelled out.  The compiler's own unsigned
     * conversion emits the 2^32 bias as an inline `li.d`, which cannot be
     * pointed at the ROM's pool entry; doing the bias by hand keeps the
     * same three instructions and lets the constant come from D_80105CF4. */
    {
        register s32 ticks;

        ticks = end;
        ticks -= start;
        delta = (f64)ticks;
        if (ticks < 0) {
            delta = delta + D_80105CF4;
        }
    }

    D_80201000 = (D_80000300 == 0) ? (delta * D_80105CFC) : (delta * D_80105D04);
}

void func_8013EB18(void *arg0) {
    s32 i;
    s32 mode;

    mode = 1;
    func_801802E0();
    switch (D_80000300) {
    case 0:
        while (1) {
        }
        break;
    case 1:
        func_8017F25C(&D_801FFE60, 2, mode);
        break;
    case 2:
        func_8017F25C(&D_801FFE60, 0x1E, mode);
        break;
    }
    D_801ED402 = 0;
    D_801ED401 = 0;
    D_801ED400 = 0;
    osCreateMesgQueue(&D_80258EE0, &D_80200900, 8);
    func_8017F9A4(&D_801FFE60, &D_802008F8, &D_80258EE0);
    D_80201020 = func_8017F698(&D_801FFE60);
    D_802586E0 = 2;
    osViSetSpecialFeatures(0x66);
    func_8013FC38(&D_802B0D10, 0x80400000 - (s32)&D_802B0D10);

    D_80202244 = D_8025D0F0;
    i = 0;
    while (i < 10) {
        D_80202244[i] = &D_80200920[i];
        D_80202244[i]->unk10 = 1;
        D_80202244[i]->unk14 = 0;
        D_80202244[i]->unk24 = 0x1000;
        D_80202244[i]->unk2C = 0x800;
        D_80202244[i]->unk30 = (void *)((s32)&D_802004F7 & ~0xF);
        D_80202244[i]->unk34 = 0x400;
        D_80202244[i]->unk38 = D_80025C60;
        D_80202244[i]->unk3C = &D_801F6030;
        D_80202244[i]->unk48 = &D_80201028;
        D_80202244[i]->unk4C = 0xC00;
        D_80202244[i]->unk00 = 0;
        D_80202244[i]->unk08 = 0;
        D_80202244[i]->unk50 = &D_80258EE0;
        D_80202244[i]->unk54 = &D_802586E0;
        i++;
    }

    D_80202244 = D_8025D118;
    i = 0;
    while (i < 10) {
        D_80202244[i] = &D_80200C90[i];
        D_80202244[i]->unk10 = 1;
        D_80202244[i]->unk14 = 0;
        D_80202244[i]->unk24 = 0x1000;
        D_80202244[i]->unk2C = 0x800;
        D_80202244[i]->unk30 = (void *)((s32)&D_802004F7 & ~0xF);
        D_80202244[i]->unk34 = 0x400;
        D_80202244[i]->unk38 = D_80025C60;
        D_80202244[i]->unk3C = &D_801F6030;
        D_80202244[i]->unk48 = &D_80201028;
        D_80202244[i]->unk4C = 0xC00;
        D_80202244[i]->unk00 = 0;
        D_80202244[i]->unk08 = 0;
        D_80202244[i]->unk50 = &D_80258EE0;
        D_80202244[i]->unk54 = &D_802586E0;
        i++;
    }

    D_8025D0C0 = (u8 *)&D_80202280[D_801EC7F4];
    D_80202244 = &D_8025D0F0[D_801EC7F4 * 10];
    D_8025D0B8[0] = (u32)&D_80092030;
    D_8025D0B8[1] = (u32)&D_800B7830;
    func_80139F80();
    func_8013E90C();
    func_80139C40();
    func_8011FD80();
    func_801473BC();
    func_80149750();
    func_80162BE0();
    func_801458E8();
    func_801456DC();
    func_801326F0();
    func_80155A44(&D_80105D0C);
    func_80150EA4(0);
    func_8013D990((s32)arg0);
}




void func_8013F2E4(void) {
    s32 i;

    for (i = 0; i <= 0xFFFFF; i++) {
        D_802B0D40[i] = 0;
    }
}


void func_8013F358(void) {
    V3 sp10;
    f32 sp20;

    func_80178E98();
    if (D_801F21A4 != 0) {
        func_801BC240();
    }
    func_801804A0(0, &D_80105D14);
    if (D_801EC7D2 == 0) {
        D_801EC7DE = (f32)D_801EC7DE +
            (((-D_801EC7F8 * D_80105D1C > (f32)((D_801EC7E0 - D_801EC7DE) / 4))
                    ? -D_801EC7F8 * D_80105D20
                    : (f32)((D_801EC7E0 - D_801EC7DE) / 4)) < D_801EC7F8
                ? ((-D_801EC7F8 * D_80105D24 > (f32)((D_801EC7E0 - D_801EC7DE) / 4))
                        ? -D_801EC7F8 * D_80105D28
                        : (f32)((D_801EC7E0 - D_801EC7DE) / 4))
                : D_801EC7F8);
        if (D_801EC7DE >= 0x31) {
            D_8028D8A4 = D_8028D8A8 = D_8028D8AC = D_80105D2C;
        } else {
            D_8028D8A4 = D_8028D8A8 = D_8028D8AC = D_80105D30;
        }
        sp20 = D_80105D34 / func_801C4030((f32)(D_801EC7DE * D_801EC7DE * D_801EC7DE));
        D_801EEB7C = D_801EEB94 * sp20;
        D_801EEB80 = (D_801EEB98 * sp20 < D_80105D3C) ? D_80105D44 : D_801EEB98 * sp20;
        D_801EEB84 = (D_801EEB9C * sp20 < D_80105D48) ? D_80105D50 : D_801EEB9C * sp20;
        func_8014ED2C();
        func_8014FE88();
        func_80181A40(D_80297900->unk1C, D_80297900->unk0C, D_80297900->unk0E);
        if (D_801E7531 == 13) {
            func_80181A40(D_80297904->unk1C, D_80297904->unk0C, D_80297904->unk0E);
        }
    }
    if (func_80124FF8() != 0) {
        if (D_801EC7D2 == 0) {
            func_8017E49C();
        }
        D_8028FB68 = 1;
        if (D_801EC7D2 == 0) {
            func_8018C55C();
            func_801B4D90();
            func_8018E380();
            func_801B6B3C();
            func_8018E7F4();
            func_8018AE5C();
            func_80179810();
            func_801B8824();
        }
        func_801B7C0C();
        func_80180534(0);
    }
    if (D_801EC7D2 == 0) {
        func_801804A0(0, &D_80105D14);
        if (D_8028FAF4 == 0 || (D_8028FB94 & 4) == 0) {
            func_80194FE8();
        }
        func_80180534(0);
        func_801A6B5C();
    }
    if (func_80124FF8() != 0 && D_801EC7D2 == 0) {
        func_801804A0(0, &D_80105D14);
        D_8029010A = 0;
        sp10 = D_8029F9D0;
        D_8025D678 = D_8029030C;
        D_8029F574 &= ~8;
        D_8029F9A0 &= ~0x40000000;
        func_8015D020(D_802902D8);
        func_8015D020(D_8029F978);
        D_8029F9DC = sp10;
    }
    if (D_801EC7D2 == 0) {
        if (D_801EC740 == 0) {
            D_8028FB88 = D_8028F95C;
        }
        func_8015D020(D_8028F8E0);
        D_80290134 &= ~1;
        if (D_8028FAF4 == 0 || (D_8028FB94 & 2) == 0) {
            func_801ACDFC();
        }
    }
    func_80180534(0);
    func_801804A0(0, &D_80105D14);
    if (D_801EC7D2 == 0) {
        if (func_80124FF8() != 0) {
            if (D_801E7530 != 5) {
                func_801366E8();
                func_80160EFC();
                func_801AEE04();
                func_80171924();
                D_80290300 &= ~0x1000;
                D_802900F8 = D_80290350;
            }
        } else {
            func_80160EFC();
        }
    }
    if (D_801EC7D2 == 0) {
        func_80162FF8();
        func_801648E0();
        func_801A8528();
        func_8018978C();
        if (D_8028FAF4 == 0 || (D_8028FB94 & 2) == 0) {
            func_801B91D0();
        }
        func_801B9C44();
        func_801BB128();
    }
    func_8012C5E0();
    if (D_801F9688 != 0 && D_801EC7D2 == 0) {
        func_8012AE00();
    }
    func_80180534(0);
}
