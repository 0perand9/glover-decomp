#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"
#include "PR/gbi.h"

/* THIS OBJECT'S .data, vram 0x801EC7A0..0x801EC7FC (ROM 0xED7A0..0xED7FC),
 * in the ROM's order (notes/code_80139D70_DATA.md): flush on the 16-byte
 * boundary behind code_80133E60's block, and "aits..llocator" debris above
 * it. D_801EC7A0, which only code_8011C7F0 and code_801B4010 use, is here BY
 * POSITION ONLY: it could as well be code_80133E60's last variable or the
 * CRC object's only one; nothing in the ROM separates the three. The ones
 * other files use are declared in include/variables.h. */
f32 D_801EC7A0 = 40000.0f;
u8 D_801EC7A4 = 0;
u8 D_801EC7A5 = 1;
u8 D_801EC7A6 = 0;
u8 D_801EC7A7 = 0;
u8 D_801EC7A8 = 0;
/* UNKNOWN: a byte holding 0x79 that nothing references. */
u8 D_801EC7A9 = 0x79;
u8 D_801EC7AA = 1;
u8 D_801EC7AB = 0x8C;
u8 D_801EC7AC = 10;
u8 D_801EC7AD = 20;
u8 D_801EC7AE = 0x73;
Vec3f D_801EC7B0 = { 0.0f, 1.0f, 0.0f };
Vec3f D_801EC7BC = { 0.0f, 1.0f, 0.0f };
s32 D_801EC7C8 = 0;
s32 D_801EC7CC = 0;
u8 D_801EC7D0 = 1;
u8 D_801EC7D1 = 4;
u8 D_801EC7D2 = 0;
u8 D_801EC7D3 = 0;
s32 D_801EC7D4 = 0x1000;
u8 D_801EC7D8 = 0;
u8 D_801EC7D9 = 1;
s16 D_801EC7DA = 2000;
s16 D_801EC7DC = 6;
s16 D_801EC7DE = 45;
s16 D_801EC7E0 = 45;
u8 D_801EC7E2 = 0;
u8 D_801EC7E3 = 0;
u8 D_801EC7E4 = 0;
u8 D_801EC7E5 = 0;
u8 D_801EC7E6 = 1;
u8 D_801EC7E7 = 4;
u8 D_801EC7E8 = 1;
u8 D_801EC7E9 = 2;
u8 D_801EC7EA = 1;
u8 D_801EC7EB = 4;
u8 D_801EC7EC = 0;
s32 D_801EC7F0 = 0;
u8 D_801EC7F4 = 0;
s16 D_801EC7F6 = 0;
float D_801EC7F8 = 1.0f;

extern s32 D_80105BC4;
extern s32 sprintf(void *buf, void *fmt, ...);
extern void func_801C61F4(u8 *arg0, s32 arg1, s32 arg2, s32 arg3);
extern u8 D_802B0D40[];
extern s32 gIdleThread;
extern s32 osPiRawReadIo(u32 devAddr, u32 *data);
extern u8 D_80000430[];

/* Graphics task wrapper: ten per buffer, two buffers, built by mainproc.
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







typedef struct {
    s16 unk00;
} Msg;




extern s32  D_802586E8;
extern f32  D_80201000;
extern f64  D_80105CF4;
extern f64  D_80105CFC;
extern f64  D_80105D04;

extern OSMesgQueue D_8025D140;
extern OSMesg D_80202220[8];
extern u8 D_80202210[];
extern u8 gHiScores[];
extern u8 gBestTimes[];
/* Declared here rather than from <string.h>, and deliberately without
 * const/size_t: at -O2 this cc1 expands a standard-prototype memcpy()/
 * strlen() inline (lwl/lwr + swl/swr for a constant size), and the ROM
 * calls libc/string.c's out-of-line copy at 0x801D211C instead. A
 * prototype that conflicts with the builtin is what keeps the call. */
extern void memcpy(u8 *dst, u8 *src, s32 len);
extern s32 D_80296C30;
extern s32  osGetCount(void);
extern void profNewFrame(void);
extern void func_801CF530(s32 *arg0);
extern void func_801CF5B8(s32 *arg0);

extern s32  *D_8028DA38;
extern s32   D_80105CCC;
extern f32   D_80105CD8;
extern f32   D_80105CDC;
extern f64   D_80105CE0;
extern f64   D_80105CE8;
extern f32   D_80105CF0;
extern void func_8014308C(void);
extern void profDraw(void);

extern void cheatNameScroll(void);
extern f32  func_801C4030(f32);
extern void func_8018E380(void);
extern void func_801B6B3C(void);
extern void func_8018E7F4(void);
extern void func_8018AE5C(void);
extern void func_801A6B5C(void);
extern void func_8015D020(void *);
extern void func_801ACDFC(void);
extern void func_80160EFC(void);
extern void func_801AEE04(void);
extern void func_80162FF8(void);
extern void func_801A8528(void);
extern void cameoUpdateAll(void);
extern s32 gCheatText;
extern s32 D_80105D14;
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
extern f32 D_801EEB94;
extern f32 D_801EEB98;
extern f32 D_801EEB9C;



extern Vec3f  D_80202248[];
extern f32 D_80202260;
extern f32 D_80202264;
extern f32 D_80202268;
extern Vec3f  D_802586F8[];
extern f32 D_80105BE4;
extern f32 D_80105BE8;
extern f32 D_80105BEC;
extern void func_801C5224(u8 *a, u8 *b, u8 *c, f32 d, f32 e, f32 f, f32 g, f32 h, f32 i, f32 j, f32 k, f32 l, s32 m, s32 n, f32 o, s32 p, s32 q, f32 r, s32 s, s32 t);

#define GPACK_RGBA5551(r, g, b, a) ((((r) << 8) & 0xF800) | \
                                    (((g) << 3) & 0x7C0) | \
                                    (((b) >> 2) & 0x3E) | ((a) & 0x1))

extern Gfx *gDisplayListHead;
extern s16 D_80202270[8];
/* The fog (code_8014A5C0.c defines it): its colour here, its enable below. */
extern Fog D_801ED400;
extern f32 D_80105BF0;
extern f32 D_80105BF4;
extern f32 D_80105BF8;
extern void func_801C59C0(void *m, u16 *perspNorm, f32 fovy, f32 aspect, f32 near, f32 far, f32 scale);
extern void func_801C4510(void *m, f32 xEye, f32 yEye, f32 zEye, f32 xAt, f32 yAt, f32 zAt, f32 xUp, f32 yUp, f32 zUp);
extern u32 D_8025D0C8[];

typedef struct { u8 pad[0x2B230]; } BigThing;

extern Task **D_80202244;
extern Gfx  *gDisplayListHead;
extern Gfx   D_80025C60[];

extern void func_801D0480(s32 arg0, void *arg1, void *arg2, s32 arg3);
extern u8 D_801FBC80;
extern u8 D_801FBC50;
extern u8 gMainThread;
extern OSMesg D_802586EC;
extern OSMesgQueue D_80201C40;
extern OSMesg D_80258EF8;
extern OSMesgQueue D_80201C28;
extern OSMesg D_802586F0;
extern OSMesgQueue D_801FFE48;
extern OSMesg D_8020226C;
extern void osWritebackDCache(void *arg0, u32 arg1);
extern void *gGfxTaskQ;
extern void schedCreate(void *arg0, u8 arg1, u8 arg2);
extern void schedAddClient(void *arg0, void *arg1, void *arg2);
extern void crcInit(void);
extern void func_801326F0(void);
extern u8    gSched[];
extern OSMesgQueue D_80258EE0;
extern OSMesg D_80200900[8];
extern u8    D_802008F8;
extern s16   D_802586E0;
extern Task *D_8025D0F0[10];
extern Task *D_8025D118[10];
extern Task  D_80200920[10];
extern Task  D_80200C90[10];
extern u8    D_802004F7;
extern u8    D_801F6030;
extern u8    D_80201028;
extern BigThing D_80202280[];
extern u32 D_8025D0B8[];
extern void *D_8025D0BC;
extern u8    D_80092030;
extern u8    D_800B7830;
extern u8    D_80105D0C;
extern u8  rspbootTextStart;
extern u8  rspbootTextEnd;
extern u8  gspF3DEX_fifoDataStart;
extern u8  gspSprite2DDataStart;
extern u8  gspSprite2DTextStart;
extern u8  gspF3DEX_fifoTextStart;
extern u8 D_430;

extern void profStart(s32 arg0, s32 *arg1);
extern void profStop(s32 arg0);












/* Forward declarations for functions defined in this file,
 * generated from the definitions so they cannot drift. */
void boot(void);
void idleproc(void *arg0);
void createMesgQueues(void);
void gfxTaskSetMicrocode(s32 arg0, s32 arg1);
void func_8013C458(void);
void func_8013C9BC(void);
void func_8013CA1C(void);
void func_8013CBBC(void);
void func_8013D24C(void);
void func_8013D4DC(void);
void gfxSendTasks(void);
void gameLoop(s32 arg0);
void controllerThread(s32 arg0);
void graphicsThread(s32 arg0);
void measureRetrace(void);
void mainproc(void *arg0);
void func_8013F2E4(void);
void levelUpdate(void);

/* Stub: takes an argument and does nothing. */
void debugPrint(s32 arg0) {
}

void debugCrash(s32 arg0) {
    debugPrint(sprintf(&gDebugBuf, &D_80105BC4, arg0));
}

void boot(void) {
    u32 i;
    s32 *p;
    s32 sp20[16];

    osInitialize();
    p = (s32 *)0xFFB000;
    for (i = 0; i < 0x10; i++, p++) {
        osPiRawReadIo((u32)p, (u32 *)&sp20[i]);
    }
    osCreateThread(&gIdleThread, 1, idleproc, 0, &D_801FBC50, D_801EC7AA);
    osStartThread(&gIdleThread);
}


void idleproc(void *arg0) {
    func_801D0480(0x96, &D_801FBC80, &D_801FBC50, 0xC);
    osCreateThread(&gMainThread, 3, mainproc, (void *)arg0, &gMainThread, D_801EC7AC);
    osStartThread(&gMainThread);
    osSetThreadPri(0, 0);
    for (;;) {
    }
}


void createMesgQueues(void) {
    osCreateMesgQueue(&gDmaMesgQ, &D_802586EC, 1);
    osCreateMesgQueue(&D_80201C40, &D_80258EF8, 1);
    osCreateMesgQueue(&D_80201C28, &D_802586F0, 1);
    osCreateMesgQueue(&D_801FFE48, &D_8020226C, 1);
}

void gfxTaskSetMicrocode(s32 arg0, s32 arg1) {
    D_80202244[arg0]->unk18 = &rspbootTextStart;
    D_80202244[arg0]->unk1C = (s32)&rspbootTextEnd - (s32)&rspbootTextStart;
    switch (D_801EC7EB) {
    case 4:
        D_80202244[arg0]->unk20 = &gspF3DEX_fifoTextStart;
        D_80202244[arg0]->unk28 = &gspF3DEX_fifoDataStart;
        D_80202244[arg0]->unk3C = &D_80025C60[D_801EC7D4];
        D_80202244[arg0]->unk14 = 0;
        break;
    }
    if (arg1 != 0) {
        D_80202244[arg0]->unk20 = &gspSprite2DTextStart;
        D_80202244[arg0]->unk28 = &gspSprite2DDataStart;
    }
    D_80202244[arg0 + 1]->unk40 = gDisplayListHead;
}


void func_8013A1F4(void) {
    Gfx *gfx;

    func_801C61F4(D_8025D0C0 + 0x40, 0, 0, 0);
    gfx = gDisplayListHead++;
    gfx->w0 = 0x1020040;
    gfx->w1 = (u32)D_8025D0C0 + 0x80000040;
}

void func_8013A284(void) {
    u16 sp50;

    func_801C59C0(D_8025D0C0, &sp50, (f32)D_801EC7DE, 1.3333334f,
                  (f32)D_801EC7DC, (f32)D_801EC7DA, D_80105BE4);
    vec3RotateY(&D_80202260, &D_801EC7BC, D_8028F8E0.unk78.y);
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
    { Gfx *g = gDisplayListHead++; g->w0 = 0x01030040; g->w1 = (u32)D_8025D0C0 + 0x80000000; }
    { Gfx *g = gDisplayListHead++; g->w0 = 0x01010040; g->w1 = (u32)D_8025D0C0 + 0x80004080; }
    { Gfx *g = gDisplayListHead++; g->w0 = 0xBC00000E; g->w1 = sp50; }
}

void func_8013A6B0(void) {
    u16 perspNorm;
    Gfx *g;

    g = gDisplayListHead++;
    g->w0 = 0xE7000000;
    g->w1 = 0;

    func_801C59C0(D_8025D0C0, &perspNorm, (f32)D_801EC7DE, 1.3333334f, (f32)D_801EC7DC, (f32)D_801EC7DA, D_80105BF0);
    func_801C4510((u8 *)D_8025D0C0 + 0x40C0, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, D_80105BF4, 0.0f, D_80105BF8, 0.0f);

    g = gDisplayListHead++;
    g->w0 = 0x01030040;
    g->w1 = (u32)D_8025D0C0 + 0x80000000;

    g = gDisplayListHead++;
    g->w0 = 0x01010040;
    g->w1 = (u32)D_8025D0C0 + 0x800040C0;

    g = gDisplayListHead++;
    g->w0 = 0xBC00000E;
    g->w1 = perspNorm;

    D_801EC7E6 = 0;
}

void func_8013A874(void) {
    Gfx *g;

    g = gDisplayListHead++;
    g->w0 = 0xE7000000;
    g->w1 = 0;
    g = gDisplayListHead++;
    g->w0 = 0xB7000000;
    g->w1 = 0x205;
    if (D_801ED400.enable == 1) {
        g = gDisplayListHead++;
        g->w0 = 0xB7000000;
        g->w1 = 0x00010000;
        g = gDisplayListHead++;
        g->w0 = 0xBA001402;
        g->w1 = 0x00100000;
        if (D_801EC7E3 != 0) {
            if (D_801EC7E2 != 0) {
                g = gDisplayListHead++;
                g->w0 = 0xFCFF97FF;
                g->w1 = 0xFFFCFE38;
            } else {
                g = gDisplayListHead++;
                g->w0 = 0xFC127FFF;
                g->w1 = 0xFFFFF638;
            }
            g = gDisplayListHead++;
            g->w0 = 0xFA000000;
            g->w1 = (s16)(D_801EC878 & 0xFF);
            if (D_801EC7E5 == 0 && D_801EC7E6 != 0) {
                g = gDisplayListHead++;
                g->w0 = 0xB7000000;
                g->w1 = 1;
                g = gDisplayListHead++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C1849D8 : 0xC81049D8;
            } else if (D_801EC7E5 == 2 && D_801EC7E6 != 0) {
                g = gDisplayListHead++;
                g->w0 = 0xB7000000;
                g->w1 = 1;
                g = gDisplayListHead++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C184A50 : 0xC8104A50;
            } else if (D_801EC7E5 == 0 && D_801EC7E6 == 0) {
                g = gDisplayListHead++;
                g->w0 = 0xB6000000;
                g->w1 = 1;
                g = gDisplayListHead++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C1841C8 : 0xC81041C8;
            } else if (D_801EC7E5 == 1 && D_801EC7E6 != 0) {
                g = gDisplayListHead++;
                g->w0 = 0xB7000000;
                g->w1 = 1;
                g = gDisplayListHead++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C192038 : 0xC8112038;
            } else if (D_801EC7E5 == 1 && D_801EC7E6 == 0) {
                g = gDisplayListHead++;
                g->w0 = 0xB6000000;
                g->w1 = 1;
                g = gDisplayListHead++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C192008 : 0xC8112008;
            } else {
                g = gDisplayListHead++;
                g->w0 = 0xB6000000;
                g->w1 = 1;
                g = gDisplayListHead++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C184240 : 0xC8104240;
            }
        } else if (D_801EC7E2 != 0) {
            g = gDisplayListHead++;
            g->w0 = 0xFC127FFF;
            g->w1 = 0xFFFFF238;
            if (D_801EC7E5 == 0 && D_801EC7E6 != 0) {
                g = gDisplayListHead++;
                g->w0 = 0xB7000000;
                g->w1 = 1;
                g = gDisplayListHead++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C193078 : 0xC8113078;
            } else if (D_801EC7E5 == 2 && D_801EC7E6 != 0) {
                g = gDisplayListHead++;
                g->w0 = 0xB7000000;
                g->w1 = 1;
                g = gDisplayListHead++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C193078 : 0xC8113078;
            } else if (D_801EC7E5 == 0 && D_801EC7E6 == 0) {
                g = gDisplayListHead++;
                g->w0 = 0xB6000000;
                g->w1 = 1;
                g = gDisplayListHead++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C193048 : 0xC8113048;
            } else if (D_801EC7E5 == 1 && D_801EC7E6 != 0) {
                g = gDisplayListHead++;
                g->w0 = 0xB7000000;
                g->w1 = 1;
                g = gDisplayListHead++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C193078 : 0xC8113078;
            } else if (D_801EC7E5 == 1 && D_801EC7E6 == 0) {
                g = gDisplayListHead++;
                g->w0 = 0xB6000000;
                g->w1 = 1;
                g = gDisplayListHead++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C193048 : 0xC8113048;
            } else {
                g = gDisplayListHead++;
                g->w0 = 0xB6000000;
                g->w1 = 1;
                g = gDisplayListHead++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0F0A7008 : 0xCB027008;
            }
        } else {
            g = gDisplayListHead++;
            g->w0 = 0xFC127FFF;
            g->w1 = 0xFFFFF638;
            if (D_801EC7E5 == 0 && D_801EC7E6 != 0) {
                g = gDisplayListHead++;
                g->w0 = 0xB7000000;
                g->w1 = 1;
                g = gDisplayListHead++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C192078 : 0xC8112078;
            } else if (D_801EC7E5 == 2 && D_801EC7E6 != 0) {
                g = gDisplayListHead++;
                g->w0 = 0xB7000000;
                g->w1 = 1;
                g = gDisplayListHead++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C192230 : 0xC8112230;
            } else if (D_801EC7E5 == 0 && D_801EC7E6 == 0) {
                g = gDisplayListHead++;
                g->w0 = 0xB6000000;
                g->w1 = 1;
                g = gDisplayListHead++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C192048 : 0xC8112048;
            } else if (D_801EC7E5 == 1 && D_801EC7E6 != 0) {
                g = gDisplayListHead++;
                g->w0 = 0xB7000000;
                g->w1 = 1;
                g = gDisplayListHead++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C192038 : 0xC8112038;
            } else if (D_801EC7E5 == 1 && D_801EC7E6 == 0) {
                g = gDisplayListHead++;
                g->w0 = 0xB6000000;
                g->w1 = 1;
                g = gDisplayListHead++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C192008 : 0xC8112008;
            } else {
                g = gDisplayListHead++;
                g->w0 = 0xB6000000;
                g->w1 = 1;
                g = gDisplayListHead++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0F0A4000 : 0xCB024000;
            }
        }
    } else {
        if (D_801EC7E2 != 0) {
            g = gDisplayListHead++;
            g->w0 = 0xFC127E24;
            g->w1 = 0xFF33F9FF;
        } else {
            g = gDisplayListHead++;
            g->w0 = 0xFC127E24;
            g->w1 = 0xFFFFF7FB;
        }
        g = gDisplayListHead++;
        g->w0 = 0xFA000000;
        g->w1 = (s16)(D_801EC878 & 0xFF);
        if (D_801EC7E3 != 0) {
            if (D_801EC7E5 == 0 && D_801EC7E6 != 0) {
                g = gDisplayListHead++;
                g->w0 = 0xB7000000;
                g->w1 = 1;
                g = gDisplayListHead++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C1849D8 : 0x005049D8;
            } else if (D_801EC7E5 == 2 && D_801EC7E6 != 0) {
                g = gDisplayListHead++;
                g->w0 = 0xB7000000;
                g->w1 = 1;
                g = gDisplayListHead++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C184A50 : 0x00504A50;
            } else if (D_801EC7E5 == 0 && D_801EC7E6 == 0) {
                g = gDisplayListHead++;
                g->w0 = 0xB6000000;
                g->w1 = 1;
                g = gDisplayListHead++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C1841C8 : 0x005041C8;
            } else if (D_801EC7E5 == 1 && D_801EC7E6 != 0) {
                g = gDisplayListHead++;
                g->w0 = 0xB7000000;
                g->w1 = 1;
                g = gDisplayListHead++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C192038 : 0x00552038;
            } else if (D_801EC7E5 == 1 && D_801EC7E6 == 0) {
                g = gDisplayListHead++;
                g->w0 = 0xB6000000;
                g->w1 = 1;
                g = gDisplayListHead++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C192008 : 0x00552008;
            } else {
                g = gDisplayListHead++;
                g->w0 = 0xB6000000;
                g->w1 = 1;
                g = gDisplayListHead++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C184240 : 0x00504240;
            }
        } else if (D_801EC7E2 != 0) {
            g = gDisplayListHead++;
            g->w0 = 0xFC127E24;
            g->w1 = 0xFF33F9FF;
            if (D_801EC7E5 == 0 && D_801EC7E6 != 0) {
                g = gDisplayListHead++;
                g->w0 = 0xB7000000;
                g->w1 = 1;
                g = gDisplayListHead++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C193078 : 0x00553078;
            } else if (D_801EC7E5 == 2 && D_801EC7E6 != 0) {
                g = gDisplayListHead++;
                g->w0 = 0xB7000000;
                g->w1 = 1;
                g = gDisplayListHead++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C193078 : 0x00553078;
            } else if (D_801EC7E5 == 0 && D_801EC7E6 == 0) {
                g = gDisplayListHead++;
                g->w0 = 0xB6000000;
                g->w1 = 1;
                g = gDisplayListHead++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C193048 : 0x00553048;
            } else if (D_801EC7E5 == 1 && D_801EC7E6 != 0) {
                g = gDisplayListHead++;
                g->w0 = 0xB7000000;
                g->w1 = 1;
                g = gDisplayListHead++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C193078 : 0x00553078;
            } else if (D_801EC7E5 == 1 && D_801EC7E6 == 0) {
                g = gDisplayListHead++;
                g->w0 = 0xB6000000;
                g->w1 = 1;
                g = gDisplayListHead++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C193048 : 0x00553048;
            } else {
                g = gDisplayListHead++;
                g->w0 = 0xB6000000;
                g->w1 = 1;
                g = gDisplayListHead++;
                g->w0 = 0xB900031D;
                g->w1 = 0x0F0A7008;
            }
        } else {
            if (D_801EC7E5 == 0 && D_801EC7E6 != 0) {
                g = gDisplayListHead++;
                g->w0 = 0xB7000000;
                g->w1 = 1;
                g = gDisplayListHead++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C192078 : 0x00552078;
            } else if (D_801EC7E5 == 2 && D_801EC7E6 != 0) {
                g = gDisplayListHead++;
                g->w0 = 0xB7000000;
                g->w1 = 1;
                g = gDisplayListHead++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C192230 : 0x00552230;
            } else if (D_801EC7E5 == 0 && D_801EC7E6 == 0) {
                g = gDisplayListHead++;
                g->w0 = 0xB6000000;
                g->w1 = 1;
                g = gDisplayListHead++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C192048 : 0x00552048;
            } else if (D_801EC7E5 == 1 && D_801EC7E6 != 0) {
                g = gDisplayListHead++;
                g->w0 = 0xB7000000;
                g->w1 = 1;
                g = gDisplayListHead++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C192038 : 0x00552038;
            } else if (D_801EC7E5 == 1 && D_801EC7E6 == 0) {
                g = gDisplayListHead++;
                g->w0 = 0xB6000000;
                g->w1 = 1;
                g = gDisplayListHead++;
                g->w0 = 0xB900031D;
                g->w1 = (D_801EC7E8 == 2) ? 0x0C192008 : 0x00552008;
            } else {
                g = gDisplayListHead++;
                g->w0 = 0xB6000000;
                g->w1 = 1;
                g = gDisplayListHead++;
                g->w0 = 0xB900031D;
                g->w1 = 0x0F0A4000;
            }
        }
    }
}

void func_8013C458(void) {
    switch (D_801EC7E7) {
    case 1:
        { Gfx *g = gDisplayListHead++; g->w0 = 0xBC000404; g->w1 = 1; }
        { Gfx *g = gDisplayListHead++; g->w0 = 0xBC000C04; g->w1 = 1; }
        { Gfx *g = gDisplayListHead++; g->w0 = 0xBC001404; g->w1 = 0xFFFF; }
        { Gfx *g = gDisplayListHead++; g->w0 = 0xBC001C04; g->w1 = 0xFFFF; }
        break;
    case 2:
        { Gfx *g = gDisplayListHead++; g->w0 = 0xBC000404; g->w1 = 2; }
        { Gfx *g = gDisplayListHead++; g->w0 = 0xBC000C04; g->w1 = 2; }
        { Gfx *g = gDisplayListHead++; g->w0 = 0xBC001404; g->w1 = 0xFFFE; }
        { Gfx *g = gDisplayListHead++; g->w0 = 0xBC001C04; g->w1 = 0xFFFE; }
        break;
    case 3:
        { Gfx *g = gDisplayListHead++; g->w0 = 0xBC000404; g->w1 = 3; }
        { Gfx *g = gDisplayListHead++; g->w0 = 0xBC000C04; g->w1 = 3; }
        { Gfx *g = gDisplayListHead++; g->w0 = 0xBC001404; g->w1 = 0xFFFD; }
        { Gfx *g = gDisplayListHead++; g->w0 = 0xBC001C04; g->w1 = 0xFFFD; }
        break;
    case 4:
        { Gfx *g = gDisplayListHead++; g->w0 = 0xBC000404; g->w1 = 4; }
        { Gfx *g = gDisplayListHead++; g->w0 = 0xBC000C04; g->w1 = 4; }
        { Gfx *g = gDisplayListHead++; g->w0 = 0xBC001404; g->w1 = 0xFFFC; }
        { Gfx *g = gDisplayListHead++; g->w0 = 0xBC001C04; g->w1 = 0xFFFC; }
        break;
    case 5:
        { Gfx *g = gDisplayListHead++; g->w0 = 0xBC000404; g->w1 = 5; }
        { Gfx *g = gDisplayListHead++; g->w0 = 0xBC000C04; g->w1 = 5; }
        { Gfx *g = gDisplayListHead++; g->w0 = 0xBC001404; g->w1 = 0xFFFB; }
        { Gfx *g = gDisplayListHead++; g->w0 = 0xBC001C04; g->w1 = 0xFFFB; }
        break;
    case 6:
        { Gfx *g = gDisplayListHead++; g->w0 = 0xBC000404; g->w1 = 6; }
        { Gfx *g = gDisplayListHead++; g->w0 = 0xBC000C04; g->w1 = 6; }
        { Gfx *g = gDisplayListHead++; g->w0 = 0xBC001404; g->w1 = 0xFFFA; }
        { Gfx *g = gDisplayListHead++; g->w0 = 0xBC001C04; g->w1 = 0xFFFA; }
        break;
    }
}

/* Tear down profiling scope 3 and reset the pause state. */
void func_8013C9BC(void) {
    profStart(3, "NEAR");
    D_801EFD50 = 0;
    profStop(3);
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

    g = gDisplayListHead++;
    g->w0 = 0x03800010;
    g->w1 = (u32)D_80202270;

    g = gDisplayListHead++;
    g->w0 = 0xB6000000;
    g->w1 = 0x001F3205;

    g = gDisplayListHead++;
    g->w0 = 0xB7000000;
    g->w1 = 0x2000;

    if (D_801EC7E9 == 1) { 
        g = gDisplayListHead++;
        g->w0 = 0xB7000000;
        g->w1 = 0x204;
    }
    if (D_801EC7E9 == 2) {
        g = gDisplayListHead++;
        g->w0 = 0xB7000000;
        g->w1 = 0x20204;
    }
}

void func_8013CBBC(void) {
    { Gfx *g = gDisplayListHead++; g->w0 = 0xBA001701; g->w1 = 0; }
    { Gfx *g = gDisplayListHead++; g->w0 = 0xED000000; g->w1 = 0x005003C0; }
    { Gfx *g = gDisplayListHead++; g->w0 = 0xBA001001; g->w1 = 0; }
    { Gfx *g = gDisplayListHead++; g->w0 = 0xBA000E02; g->w1 = 0; }
    { Gfx *g = gDisplayListHead++; g->w0 = 0xBA001102; g->w1 = 0; }
    { Gfx *g = gDisplayListHead++; g->w0 = 0xBA001301; g->w1 = 0x00080000; }
    { Gfx *g = gDisplayListHead++; g->w0 = 0xBA000C02; g->w1 = 0x2000; }
    { Gfx *g = gDisplayListHead++; g->w0 = 0xBA000903; g->w1 = 0xC00; }
    { Gfx *g = gDisplayListHead++; g->w0 = 0xBA000801; g->w1 = 0; }
    { Gfx *g = gDisplayListHead++; g->w0 = 0xB9000002; g->w1 = 0; }
    { Gfx *g = gDisplayListHead++; g->w0 = 0xF9000000; g->w1 = 0xFFFFFF00; }
    { Gfx *g = gDisplayListHead++; g->w0 = 0xBA000602; g->w1 = 0; }
    { Gfx *g = gDisplayListHead++; g->w0 = 0xFE000000; g->w1 = (u32)D_80000430; }
    { Gfx *g = gDisplayListHead++; g->w0 = 0xFA000000; g->w1 = 0xFF; }
    { Gfx *g = gDisplayListHead++; g->w0 = 0xB9000201; g->w1 = 0; }
    { Gfx *g = gDisplayListHead++; g->w0 = 0xE7000000; g->w1 = 0; }
}

void func_8013CEEC(void) {
    func_8013CBBC();
    func_8013CA1C();
    if (D_801EC7E8 != 0) {
        { Gfx *g = gDisplayListHead++; g->w0 = 0xBA000C02; g->w1 = 0x2000; }
        if (D_801EC7E8 == 2) {
            { Gfx *g = gDisplayListHead++; g->w0 = 0xBB002801; g->w1 = 0xFFFFFFFF; }
            { Gfx *g = gDisplayListHead++; g->w0 = 0xBA001102; g->w1 = 0; }
            { Gfx *g = gDisplayListHead++; g->w0 = 0xBA001001; g->w1 = 0x10000; }
            { Gfx *g = gDisplayListHead++; g->w0 = 0xBA001701; g->w1 = 0x800000; }
            if (D_801EC7E9 == 0) {
                { Gfx *g = gDisplayListHead++; g->w0 = 0xFC26A1FF; g->w1 = 0x1FFC923C; }
            } else {
                { Gfx *g = gDisplayListHead++; g->w0 = 0xFC26A004; g->w1 = 0x1FFC93FC; }
            }
        } else {
            { Gfx *g = gDisplayListHead++; g->w0 = 0xBB000001; g->w1 = 0xFFFFFFFF; }
            if (D_801EC7E9 == 0) {
                { Gfx *g = gDisplayListHead++; g->w0 = 0xFCFFFFFF; g->w1 = 0xFFFCF87C; }
            } else {
                { Gfx *g = gDisplayListHead++; g->w0 = 0xFC127E24; g->w1 = 0xFFFFF9FC; }
            }
        }
    } else {
        { Gfx *g = gDisplayListHead++; g->w0 = 0xBB000000; g->w1 = 0; }
        if (D_801EC7E9 == 0) {
            { Gfx *g = gDisplayListHead++; g->w0 = 0xFCFFFFFF; g->w1 = 0xFFFDF6FB; }
        } else {
            { Gfx *g = gDisplayListHead++; g->w0 = 0xFCFFFFFF; g->w1 = 0xFFFE793C; }
        }
    }
}

void func_8013D24C(void) {
    Gfx *g;

    g = gDisplayListHead++;
    g->w0 = 0xBA001402;
    g->w1 = 0x00300000;

    g = gDisplayListHead++;
    g->w0 = 0xFF10013F;
    g->w1 = D_8025D0B8[D_801EC7F4] + 0x80000000;

    if (D_801EC7A6 != 0) {
        g = gDisplayListHead++;
        g->w0 = 0xF7000000;
        g->w1 = (GPACK_RGBA5551(D_801ED400.r, D_801ED400.g, D_801ED400.b, 1) << 16) |
                GPACK_RGBA5551(D_801ED400.r, D_801ED400.g, D_801ED400.b, 1);
    } else {
        g = gDisplayListHead++;
        g->w0 = 0xF7000000;
        g->w1 = 0x00010001;
    }

    g = gDisplayListHead++;
    g->w0 = 0xF64FC3BC;
    g->w1 = 0;

    g = gDisplayListHead++;
    g->w0 = 0xE7000000;
    g->w1 = 0;

    if (D_801EC7E8 == 2) {
        g = gDisplayListHead++;
        g->w0 = 0xBA001402;
        g->w1 = 0x00100000;
    } else {
        g = gDisplayListHead++;
        g->w0 = 0xBA001402;
        g->w1 = 0;
    }
}

void func_8013D4DC(void) {
    Gfx *gfx;

    gfx = gDisplayListHead++;
    gfx->w0 = 0xFF10013F;
    gfx->w1 = (u32)&D_430;
    gfx = gDisplayListHead++;
    gfx->w0 = 0xE7000000;
    gfx->w1 = 0;
    gfx = gDisplayListHead++;
    gfx->w0 = 0xBA001402;
    gfx->w1 = 0x00300000;
    gfx = gDisplayListHead++;
    gfx->w0 = 0xF7000000;
    gfx->w1 = 0xFFFCFFFC;
    gfx = gDisplayListHead++;
    gfx->w0 = 0xF64FC3BC;
    gfx->w1 = 0;
    gfx = gDisplayListHead++;
    gfx->w0 = 0xE7000000;
    gfx->w1 = 0;
}

void gfxCloseTask(s32 arg0, s32 arg1) {
    s32 unused;
    Gfx *g;

    g = gDisplayListHead++;
    g->w0 = 0xE9000000;
    g->w1 = 0;

    g = gDisplayListHead++;
    g->w0 = 0xB8000000;
    g->w1 = 0;

    D_80202244[D_801EC7D0]->unk44 = (gDisplayListHead - (Gfx *)D_80202244[D_801EC7D0]->unk40) * sizeof(Gfx);
    D_8025D0C8[D_801EC7D0] = D_80202244[D_801EC7D0]->unk44;

    if (D_80202244[D_801EC7D0]->unk44 >= 0x4E20) {
        debugPrint(sprintf(gDebugBuf, "Overran the graphics list......."));
        return;
        debugCrash((s32)"GFX LIST");
    }

    gfxTaskSetMicrocode(D_801EC7D0, arg0);
    D_80202244[D_801EC7D0]->unk08 = arg1;
    D_80202244[D_801EC7D0]->unk0C = D_8025D0B8[D_801EC7F4];

    if (arg1 == 0x40) {
        unused = (gDisplayListHead - ((Gfx *)D_8025D0C0 + 0x820)) * sizeof(Gfx);
        D_801EC7F4 ^= 1;
    }

    D_801EC7D0++;
}

void gfxSendTasks(void) {
    s32 i;

    if (D_801EC7D0 == 1) {
        return;
    }
    osWritebackDCache(D_8025D0C0, 0x2B230);
    i = 1;
    while (i < D_801EC7D0) {
        osSendMesg(gGfxTaskQ, D_80202244[i], 1);
        D_801EC7C8++;
        i++;
    }
}


void gameLoop(s32 arg0) {
    Msg *msg;

    msg = NULL;
    D_80202218 = func_80133E60();
    D_80202218 = func_80133E60();
    saveQueueClear();
    osCreateThread(gControllerThread, 6, controllerThread, (void *)arg0, gControllerThread, D_801EC7AE);
    osStartThread(gControllerThread);
    saveProbe();
    osCreateMesgQueue(&D_8025D140, D_80202220, 8);
    schedAddClient(gSched, D_80202210, &D_8025D140);
    osCreateThread(gGraphicsThread, 4, graphicsThread, (void *)arg0, gGraphicsThread, D_801EC7AD);
    osStartThread(gGraphicsThread);
    gScreenTick = 0;
    gCheatsOn = 0;

    if (gSaveSigned != 0) {
        saveLoadScores();
        saveLoadTimes();
        saveLoadSlots();
        saveLoadChecksums();
        saveRepair();
    } else {
        memcpy(gHiScores, gHiScoresDefault, 0x30);
        memcpy(gBestTimes, gBestTimesDefault, 0x1E);
        memcpy(gBestTimes + 0x1E * 1, (u8 *)gBestTimesDefault + 0x1E * 1, 0x1E);
        memcpy(gBestTimes + 0x1E * 2, (u8 *)gBestTimesDefault + 0x1E * 2, 0x1E);
        memcpy(gBestTimes + 0x1E * 3, (u8 *)gBestTimesDefault + 0x1E * 3, 0x1E);
        memcpy(gBestTimes + 0x1E * 4, (u8 *)gBestTimesDefault + 0x1E * 4, 0x1E);
        memcpy(gBestTimes + 0x1E * 5, (u8 *)gBestTimesDefault + 0x1E * 5, 0x1E);
        saveStoreScores();
        saveStoreTimes();
        saveStoreSlots();
        saveStoreSignature();
        saveStoreChecksums();
        D_801FA9A8[0] = 0x42;
        D_801FA9A8[1] = 0x54;
        D_801FA9A8[2] = 0x41;
    }

    gGameState[0].mode = 1;

    while (1) {
        osRecvMesg(&D_8025D140, &msg, 1);
        textQueueReap();

        if (msg->unk00 == 9) {
            if (gGameState[0].mode == 2) {
                levelSelect();
            } else if (gGameState[0].mode == 1) {
                doMenu();
            } else if (gGameState[0].mode == 0xF) {
                timeTrial();
            }
        }

        if (msg->unk00 == 9) {
            switch (gGameState[0].mode) {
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
                    if (!(gGameState[0].exitFlags & 1) && gGameState[0].level != 0x2F) {
                        if (func_8013990C(D_80202218) != 0 ||
                            (D_8026A148.sentinel.unk00->unkDC != NULL && D_8026A148.sentinel.unk00->unkDC->unk04 != 0)) {
                            levelExitRequest(0xE, 1, 1);
                        }
                    }
                    /* fallthrough */
                case 4:
                    if (D_802004E0 == 1) {
                        startDrawing("doPolu");
                    }
                    levelUpdate();
                    func_80180A80();
                    D_8025D0B0 = 1;
                    D_801EC818 = 1;
                    if (D_801EC7D3 == 0) {
                        D_802004E0++;
                    }
                    D_80201004++;
                    levelTransition();
                    if (gGameOverTick != 0) {
                        gameOverUpdate();
                    }
                    D_801E58A8 = 0;
                    break;
                case 7:
                    eolScn();
                    break;
                case 8:
                    func_80121FCC();
                    break;
                case 9:
                    eowScn();
                    break;
                case 10:
                    func_80122D68();
                    break;
                case 13:
                    errorScn();
                    break;
                case 14:
                    D_8025D0B0 = 1;
                    selLang();
                    break;
            }
        }
    }
}




void controllerThread(s32 arg0) {
    OSMesgQueue sp10;
    OSMesg sp28[8];
    u8 sp48[8];
    s16 *sp50 = NULL;
    s32 sp54;

    osCreateMesgQueue(&sp10, sp28, 8);
    schedAddClient(&gSched, sp48, &sp10);

    while (1) {
        if (D_801EC7F6 == 0) {
            osRecvMesg(&sp10, &sp50, 1);
            if (*sp50 == 9) {
                D_80296C30 = osGetCount();
                profNewFrame();
                profStart(2, "CONTROL");
                func_801CF530(&gSiMesgQ);
                osRecvMesg(&gSiMesgQ, NULL, 1);
                func_801CF5B8(&D_801FB280);
                if (D_801EC7F0 == 2) {
                    func_80135568(D_80202218);
                } else {
                    func_8013407C(D_80202218);
                }
                profStop(2);
                if (gSaveQueue[0] != 0) {
                    sp54 = D_801EC7F6;
                    D_801EC7F6 = 1;
                    switch (gSaveQueue[0]) {
                        case 1:
                            eepWriteScores();
                            break;
                        case 2:
                            eepReadScores();
                            break;
                        case 4:
                            eepWriteTimes();
                            break;
                        case 5:
                            eepReadTimes();
                            break;
                        case 6:
                            eepWriteSlots();
                            break;
                        case 7:
                            eepReadSlots();
                            break;
                        case 8:
                            eepCheckSignature();
                            break;
                        case 9:
                            eepWriteSignature();
                            break;
                        case 11:
                            eepWriteChecksums();
                            break;
                        case 10:
                            eepReadChecksums();
                            break;
                    }
                    saveQueuePop();
                    D_801EC7F6 = sp54;
                }
            }
        }
    }
}




void graphicsThread(s32 arg0) {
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
            if (gGameState[0].level >= 0x2E) {
                if (D_8026A148.sentinel.unk00->unkDC == NULL || D_8026A148.sentinel.unk00->unkDC->unk04 == 0) {
                    D_8028F8E0.unk34 = D_801F95C8.unk00;
                    D_8028F9C8.unk004.unk34 = D_801F95F0.unk00;
                }
                D_802902D8.unk26 = 0;
                D_8029F978.unk26 = 0;
            }
            D_80202248[D_801EC7F4] = D_8028F8E0.unk34;
            D_802586F8[D_801EC7F4] = D_8028F9C8.unk004.unk34;
            func_80165230();
            if (gGameState[0].mode != 1 && gGameState[0].mode != 2 && D_802004E0 >= 0xB && gGameState[0].level >= 0x2E) {
                if (gGameState[0].level == 0x28) {
                    sp1C = D_80105CD8;
                } else {
                    sp1C = D_80105CDC;
                }
                if (angleDist(D_8028F8E0.unk78.x, D_8028F9C8.unk1BC) > D_80105CE0 ||
                    angleDist(D_8028F8E0.unk78.y, D_8028F9C8.unk1C0) > D_80105CE8 ||
                    (vec3DistSq(&D_8028F8E0.unk34, &D_8028F8E0.unk40) > sp1C &&
                     (sp18 = (vec3DistSq(&D_8028F9C8.unk004.unk34, &D_8028F9C8.unk004.unk40) > sp1C) ? D_80105CF0 : 0.0f) != 0.0f)) {
                    D_8028F8E0.unk40 = D_8028F8E0.unk34;
                    D_8028F9C8.unk004.unk40 = D_8028F9C8.unk004.unk34;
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
            profStart(1, &D_80105CCC);
            gfxSendTasks();
            D_8025D0C0 = (u8 *)&D_80202280[D_801EC7F4];
            D_80202244 = &D_8025D0F0[D_801EC7F4 * 10];
            gDisplayListHead = (Gfx *)(D_8025D0C0 + 0x4100);
            D_801EC7D0 = 1;
            D_80202244[D_801EC7D0]->unk40 = gDisplayListHead;
            func_8013CEEC();
            func_8013D4DC();
            func_8013D24C();
            gfxCloseTask(0, 0);
            if (D_801EC7A6 == 0 && D_801EC7A7 == 0) {
                goto block_874;
            }
    profStop(1);
    if (D_801EC7A4 == 0) {
        D_801EC7A4 = 1;
        func_8014308C();
    }
    profStart(1, &D_80105CCC);
    func_8013A284();
    if (gGameState[0].mode == 2 || gGameState[0].mode == 0xF || gameModeHasWorld() != 0) {
        func_8014CF98();
    }
    func_8014B360();
    gfxCloseTask(1, 0);
    profStop(1);
    if (D_801EC7A7 != 0) {
        goto block_874;
    }
    if (gGameState[0].mode != 0xD) {
        if (D_801EC7D2 == 0 && D_802004E0 >= 3) {
            func_801B4BBC();
        }
        func_8013C9BC();
    }
    profStart(1, &D_80105CCC);
    func_8014AD0C();
    textQueueDraw();
    func_8014B03C();
    func_8014D3AC();
    gfxCloseTask(0, 0);
        block_874:
            profDraw();
            gfxCloseTask(0, 0x40);
            sp10 = gDisplayListHead - ((Gfx *)D_8025D0C0 + 0x820);
            screenFadeUpdate();
            profStop(1);
            break;
        case 2:
            D_801EC7C8--;
            break;
        }
    }
}





void measureRetrace(void) {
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

void mainproc(void *arg0) {
    s32 i;
    s32 mode;

    mode = 1;
    profInit();
    switch (D_80000300) {
    case 0:
        while (1) {
        }
        break;
    case 1:
        schedCreate(&gSched, 2, mode);
        break;
    case 2:
        schedCreate(&gSched, 0x1E, mode);
        break;
    }
    D_801ED400.b = 0;
    D_801ED400.g = 0;
    D_801ED400.r = 0;
    osCreateMesgQueue(&D_80258EE0, D_80200900, 8);
    schedAddClient(&gSched, &D_802008F8, &D_80258EE0);
    gGfxTaskQ = schedGetGfxTaskQ(&gSched);
    D_802586E0 = 2;
    osViSetSpecialFeatures(0x66);
    jallocInit(&D_802B0D10, 0x80400000 - (s32)&D_802B0D10);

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
    createMesgQueues();
    measureRetrace();
    crcInit();
    initLevelSystems();
    atanTableInit();
    mtxStackInit();
    func_80162BE0();
    textQueueInit();
    textLoadFonts();
    func_801326F0();
    stopDrawing(&D_80105D0C);
    func_80150EA4(0);
    gameLoop((s32)arg0);
}




void func_8013F2E4(void) {
    s32 i;

    for (i = 0; i <= 0xFFFFF; i++) {
        D_802B0D40[i] = 0;
    }
}


void levelUpdate(void) {
    Vec3f sp10;
    f32 sp20;

    func_80178E98();
    if (gCheatText != 0) {
        cheatNameScroll();
    }
    profStart(0, &D_80105D14);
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
        texBlur((u8 *)gTexRestart->unk1C, gTexRestart->unk0C, gTexRestart->unk0E);
        if (gGameState[0].level == 13) {
            texBlur((u8 *)gTexBubble->unk1C, gTexBubble->unk0C, gTexBubble->unk0E);
        }
    }
    if (gameModeHasWorld() != 0) {
        if (D_801EC7D2 == 0) {
            func_8017E49C();
        }
        D_8028F9C8.unk1A0 = 1;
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
        profStop(0);
    }
    if (D_801EC7D2 == 0) {
        profStart(0, &D_80105D14);
        if (D_8028F9C8.unk12C == 0 || (D_8028F9C8.unk1CC & 4) == 0) {
            func_80194FE8();
        }
        profStop(0);
        func_801A6B5C();
    }
    if (gameModeHasWorld() != 0 && D_801EC7D2 == 0) {
        profStart(0, &D_80105D14);
        D_8028FBD8.unk532 = 0;
        sp10 = D_8029F978.unk58;
        D_8025D678 = D_802902D8.unk34;
        D_8029F468.unk10C &= ~8;
        D_8029F978.unk28 &= ~0x40000000;
        func_8015D020(&D_802902D8);
        func_8015D020(&D_8029F978);
        D_8029F978.unk64 = sp10;
    }
    if (D_801EC7D2 == 0) {
        if (D_801EC740 == 0) {
            D_8028F9C8.unk1C0 = D_8028F8E0.unk78.y;
        }
        func_8015D020(&D_8028F8E0);
        D_8028FBD8.unk55C &= ~1;
        if (D_8028F9C8.unk12C == 0 || (D_8028F9C8.unk1CC & 2) == 0) {
            func_801ACDFC();
        }
    }
    profStop(0);
    profStart(0, &D_80105D14);
    if (D_801EC7D2 == 0) {
        if (gameModeHasWorld() != 0) {
            if (gGameState[0].mode != 5) {
                func_801366E8();
                func_80160EFC();
                func_801AEE04();
                func_80171924();
                D_802902D8.unk28 &= ~0x1000;
                D_8028FBD8.unk520 = D_802902D8.unk78;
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
        if (D_8028F9C8.unk12C == 0 || (D_8028F9C8.unk1CC & 2) == 0) {
            func_801B91D0();
        }
        func_801B9C44();
        func_801BB128();
    }
    levelCodeUpdate();
    if (gCameos.count != 0 && D_801EC7D2 == 0) {
        cameoUpdateAll();
    }
    profStop(0);
}
