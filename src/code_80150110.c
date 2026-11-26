#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* RUN 25'S OBJECT, WHOLE: vram [0x80150110, 0x80155B84), 15 functions.
 *
 * This file replaces src/code_8014FE88.c, whose declared head 0x8014FE88 is
 * 8 mod 16 and was one of the two UNALIGNED object starts
 * notes/TU_MAP.md condemns. Object starts in this ROM are 16-byte aligned
 * without exception -- 16 for 16 across every record-confirmed seam -- so
 * 0x8014FE88 could not have been one. func_8014FE88 has moved into
 * src/code_8014F400.c, which is run 24's object and carries the full
 * derivation; the summary is that the rcsid partition puts the 24/25 seam in
 * (0x8014FE4C, 0x80150A64], 0x80150110 is the only 16-aligned function start
 * in that window, and D_8028F780/D_8028F814 are referenced by
 * func_8014F400/F510/FE88 and by nothing at or above 0x80150110, so the
 * three of them are one object.
 *
 * THE UPPER SEAM is record-proved and unchanged: the 12 bytes
 * "14000000 03000000 0A000000" at 0x80155B84 pad this object up to
 * 0x80155B90, where run 26's object (src/code_80155B90.c) begins.
 *
 * OPT LEVEL: -O0, measured for this object: `addu $fp,$sp,$zero`
 * (0x03A0F021) occurs 15 times in [0x80150110, 0x80155B90), once at the
 * head of each of the fifteen functions, and not once in
 * [0x80155B90, 0x8015C350) above it. That contrast is what proves the upper
 * seam; it says nothing about the lower one, because run 24's object is -O0
 * as well.
 *
 * BY FILL CLASS THIS SEAM IS ONLY A BET, and check_boundaries.py says so: it
 * reports SLOT, because func_8014FE88 ends flush on the 16-byte line and the
 * lone zero word at 0x8015010C is its jr $ra's delay slot, not padding. No
 * fill was emitted here at all. Expect that row to keep reading SLOT; the
 * partition, the alignment rule and the closure argument are what make the
 * boundary a proof.
 *
 * RODATA: the declared subsegment (ROM 0x7908..0x7D60) is renamed with this
 * file. It remains a partial claim on run 25 -- the run's literals begin at
 * 0x78B4, not 0x7908 -- and is left that way deliberately.
 */



typedef struct {
    /* 0x0 */ u8 *unk00;   /* func_8014FCF8 uses this member as a pointer */
    /* 0x4 */ s32 unk04;
    /* 0x8 */ s32 unk08;
} Unk8028F7D8;

typedef struct {
    f32 x;
    f32 y;
    f32 z;
} Vec3f;

typedef struct {
    s16 unk00;
    s16 unk02;
    Vec3f *unk04;
} Unk80151EC0;

typedef struct Unk80152220 {
    s32 unk00;
    s8 pad04[0x30];
    struct Unk80152220 *unk34;
    struct Unk80152220 *unk38;
} Unk80152220;


typedef struct S1 {
    s16 unk00;
    s16 unk02;
    s32 unk04;
    s32 unk08;
    s32 unk0C;
    s32 unk10;
    s32 unk14;
    s32 unk18;
    s32 unk1C;
    s32 *unk20;
} S1;

typedef struct S2 {
    s32 unk00;
    s8  pad04[0x14];
} S2;

typedef struct Obj {
    s32 unk00;
    u8  name[0x10];
    S1 *unk14;
    s32 unk18;
    s32 unk1C;
    s32 unk20;
    s32 unk24;
    s32 unk28;
    S2 *unk2C;
    s32 unk30;
    struct Obj *unk34;
    struct Obj *unk38;
} Obj;

typedef struct S3 {
    s8  pad00[0x1C];
    s32 unk1C;
    s32 unk20;
} S3;


typedef struct {
    /* 0x00 */ s32   unk0;
    /* 0x04 */ s32   unk4;
    /* 0x08 */ s32   unk8;
    /* 0x0C */ void *unkC;
} Thing;

typedef struct {
    /* 0x0 */ s32    unk0;
    /* 0x4 */ Thing *unk4;
} Entry;

typedef struct {
    /* 0x00 */ s32    unk0;
    /* 0x04 */ s32    unk4;
    /* 0x08 */ s32    unk8;
    /* 0x0C */ Entry *unkC;
} Bank;





typedef struct {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ s32 unk04;
    /* 0x08 */ s32 unk08;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s32 unk14;
} Node;



typedef struct {
    u32 w0;
    u32 w1;
} Gfx;

typedef struct {
    s8 unk00[0xC];
    u16 unk0C;
    u16 unk0E;
    u16 unk10;
    u16 unk12;
    s8 unk14[4];
    s16 unk18;
    s16 unk1A;
    u32 unk1C;
    u32 unk20;
} Unk80154300;


typedef struct { f32 x, y, z; } Vec3f_801528E0;

typedef struct { s16 unk00, unk02, unk04; } Tri;

typedef struct { u8 r, g, b, a; } RGBA;

typedef struct { u16 u, v; } Uv;

typedef struct {
    s16 x;
    s16 y;
    s16 z;
    s16 flag;
    s16 u;
    s16 v;
    u8 r;
    u8 g;
    u8 b;
    u8 a;
} Vtx;

typedef struct {
    s16 unk00;
    s16 unk02;
    Vec3f *unk04;
    Tri *unk08;
    RGBA *unk0C;
    Uv *unk10;
    u8 pad14[0xC];
    s32 *unk20;
} Model;

typedef struct {
    u8 pad00[0x14];
    Model *unk14;
} Obj_801528E0;


typedef struct { f32 x, y, z; } Vec3f_80153588;

typedef struct {
    s16 unk00;
    s16 unk02;
    Vec3f *unk04;
    Tri *unk08;
    RGBA *unk0C;
    Uv *unk10;
    u8 pad14[4];
    RGBA *unk18;
    u8 pad1C[4];
    s32 *unk20;
} Model_80153588;

typedef struct {
    u8 pad00[0x14];
    Model *unk14;
} Obj_80153588;


typedef struct {
    /* 0x00 */ s32  unk0;
    /* 0x04 */ u8   unk4;
    /* 0x05 */ u8   unk5;
    /* 0x06 */ u8   unk6[2];
    /* 0x08 */ s16  unk8;
    /* 0x0A */ s16  unkA;
    /* 0x0C */ u8   unkC[0x14];
    /* 0x20 */ u16 *unk20;
} Obj_8014FE88;


typedef struct {
    s32 unk00;
    s32 unk04;
    s32 unk08;
    s32 unk0C;
    s32 unk10;
    s32 unk14;
    s32 unk18;
    s32 unk1C;
    s32 unk20;
    s32 unk24;
    s32 unk28;
    s32 unk2C;
    s32 unk30;
    s32 unk34;
    s32 unk38;
    s32 unk3C;
    s32 unk40;
    s32 unk44;
    s32 unk48;
} Unk80150EA4Obj;

typedef struct {
    s32 unk00;
    s32 unk04;
} Unk80150EA4Elem;

typedef struct {
    s32 unk00;
    s32 unk04;
    Unk80150EA4Elem *unk08;
    s32 unk0C;
} Unk8028F82C;

extern Unk8028F82C D_8028F82C[];
extern u8 D_802846F8[];
extern void func_80120A90(void);
extern u8 D_801068BC[];
extern u8 D_801068C4[];
extern u8 D_801068CC[];
extern u8 D_801068D4[];
extern u8 D_801068DC[];
extern u8 D_801068EC[];
extern u8 D_801068F4[];
extern u8 D_801068FC[];
extern u8 D_B02607C0[];
extern u8 D_B0282600[];
extern u8 D_B0287700[];
extern u8 D_B028C700[];
extern u8 D_B0293680[];
extern u8 D_B02A0200[];
extern u8 D_B02B0440[];
extern u8 D_B02B1B40[];
extern u8 D_B02B92C0[];
extern u8 D_B02C5980[];
extern u8 D_B02CCA00[];
extern u8 D_B02D6980[];
extern u8 D_B02E6540[];
extern u8 D_B02E8BC0[];
extern u8 D_B02EE880[];
extern u8 D_B02F8580[];
extern u8 D_B0304800[];
extern u8 D_B0314A40[];
extern u8 D_B0316400[];
extern u8 D_B0320C80[];
extern u8 D_B0327DC0[];
extern u8 D_B0330840[];
extern u8 D_B0337D80[];
extern u8 D_B033C5C0[];
extern u8 D_B03458C0[];
extern u8 D_B0351400[];
extern u8 D_B035DDC0[];
extern u8 D_B0369000[];
extern u8 D_B036CBC0[];
extern u8 D_B037A100[];
extern u8 D_B037EF00[];
extern u8 D_B038BC40[];
extern u8 D_B0396D80[];
extern u8 D_B039E280[];
extern u8 D_B03AB800[];
extern u8 D_B03B4540[];
extern u8 D_B03BF440[];
extern u8 D_B03CB680[];
extern u8 D_B03CFB40[];
extern u8 D_B03D3D80[];
extern u8 D_B03DB380[];
extern u8 D_B03E15C0[];
extern u8 D_B0402540[];
extern u8 D_B040A540[];
extern u8 D_B0417340[];
extern u8 D_B04239C0[];
extern u8 D_B0430040[];
extern u8 D_B043C6C0[];
extern u8 D_B0448D00[];
extern u8 D_B0455640[];
extern u8 D_B0462040[];
extern u8 D_B0465DC0[];
extern u8 D_B046B180[];
extern u8 D_B047D680[];
extern u8 D_B047DA80[];
extern u8 D_B0485880[];

#define EMIT_80153588(vi, fld)                              \
    sp2C = sp28 + sp34->fld;                       \
    sp4C = sp50 + sp34->fld;                       \
    D_80269F3C[vi].x = sp2C->x;                    \
    D_80269F3C[vi].y = sp2C->y;                    \
    D_80269F3C[vi].z = sp2C->z;                    \
    D_80269F3C[vi].flag = 0;                       \
    D_80269F3C[vi].u = sp24->u;                    \
    D_80269F3C[vi].v = (sp24++)->v;                \
    D_80269F3C[vi].r = sp4C->r;                    \
    D_80269F3C[vi].g = sp4C->g;                    \
    D_80269F3C[vi].b = sp4C->b;                    \
    D_80269F3C[vi].a = D_801EC879;

#define GVTXW0(n) ((((((n) * 3) << 10) | ((((n) * 3) << 4) - 1)) & 0xFFFF) | 0x04000000)
#define TRI1(v0, v1, v2) (((((v0) * 2) & 0xFF) << 16) | ((((v1) * 2) & 0xFF) << 8) | (((v2) * 2) & 0xFF))
#define EMIT(vi, fld)                              \
    sp2C = sp28 + sp34->fld;                       \
    D_80269F3C[vi].x = sp2C->x;                    \
    D_80269F3C[vi].y = sp2C->y;                    \
    D_80269F3C[vi].z = sp2C->z;                    \
    D_80269F3C[vi].flag = 0;                       \
    D_80269F3C[vi].u = sp24->u;                    \
    D_80269F3C[vi].v = (sp24++)->v;                \
    D_80269F3C[vi].r = sp4C->r;                    \
    D_80269F3C[vi].g = sp4C->g;                    \
    D_80269F3C[vi].b = sp4C->b;                    \
    D_80269F3C[vi].a = D_801EC879;

extern Vtx *D_80269F3C;
extern u8 D_801EC879;

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

extern Gfx *D_80202240;
extern u8 D_801EC7EC;

extern u8 D_80106864[];

extern u8 D_80106D60[];
extern u8 D_80106D78[];
extern u8 D_80106DB8[];
extern u8 D_80106DDC[];

extern u8 D_B077BBE0[];
extern u8 D_B077DE20[];
extern u8 D_80106E20[];
extern u8 D_80106E2C[];
extern u8 D_80106E4C[];

typedef union { u32 v; u64 align; } DmaWord;

extern u8 D_B0492500[];
extern u8 D_B04D5890[];
extern u8 D_8025D558[];
extern u8 D_80201008[];
extern u8 D_80106DE4[];
extern u8 D_80106DF4[];
extern u8 D_80106E14[];
extern u8 D_801E7544[];
extern u8 D_801E7530;
extern void osInvalDCache(void *addr, s32 len);
extern void osWritebackDCache(void *addr, s32 len);
extern void func_801D1C50(void *mb, s32 pri, s32 dir, void *devAddr, void *dramAddr, u32 size, void *mq);
extern void osRecvMesg(void *mq, void *msg, s32 flag);
extern s32 func_80141C2C(void *start, void *end);
extern void func_80141DD8(s32 arg0, void *arg1, void *arg2);

extern Bank D_8028F828[];
extern u8 D_80106D98[];

extern s32 func_8013FCDC(s32 size, s32 arg1, void *name);
/* Declared here rather than from <string.h>, and deliberately without
 * const/size_t: at -O2 this cc1 expands a standard-prototype memcpy()/
 * strlen() inline (lwl/lwr + swl/swr for a constant size), and the ROM
 * calls libc/string.c's out-of-line copy at 0x801D211C instead. A
 * prototype that conflicts with the builtin is what keeps the call. */
extern void memcpy(void *dst, void *src, s32 len);
extern s32 D_801ED670;
extern u8 D_801068B4[];
extern s32 *D_8029F438;
extern s32 *D_8029F45C;
extern s32 *D_8028FBB0;
extern s32 *D_8028FBB4;
extern s32 *D_8029F968;
extern s32 *D_8029F96C;
extern s32 *D_8029FA5C;
extern s32 *D_802902D0;
extern s32 *D_802902D4;
extern s32 *D_8029F5D0;

extern u8 D_801EC7A5;
extern u8 D_801EC7A6;
extern u8 D_801EC7A7;
extern u8 D_801EC7D8;
extern u8 D_8025D578[];
extern u8 D_80106E78[];
extern s32 sprintf(void *buf, void *fmt, ...);
extern void func_80139D70(s32 arg0);
extern u8 D_80106E54[];
extern Unk8028F7D8 D_8028F7D8[5];
extern s32 D_8028F780[20];
extern s32 D_8028F814;
extern f32 func_801C4030(f32 arg0);




















/* Forward declarations for functions defined in this file,
 * generated from the definitions so they cannot drift. */
void func_8014F400(void);
void func_8014FCF8(void **out, s32 key, s32 verbose);
s32 func_80150110(s32 arg0, s32 arg1);
void func_80150168(u8 *arg0, s32 arg1, Obj *arg2);
void func_8015092C(Obj *arg0, s32 arg1);
void func_80150EA4(s32 arg0);
f32 func_80151EC0(Unk80151EC0 *arg0);
void func_80151FD0(Thing **out, s32 key, u8 *name, s32 verbose);
Unk80152220 *func_80152220(Unk80152220 *arg0, s32 arg1);
void func_80152330(void **out, s32 arg1);
s32 func_80152498(s32 count);
s32 func_801526C4(s32 count);
void func_801528E0(Obj_801528E0 *arg0);
void func_80153588(Obj_80153588 *arg0);
void func_80154300(Unk80154300 *arg0);
void func_80155A44(s32 arg0);
void func_80155AE4(s32 arg0);

s32 func_80150110(s32 arg0, s32 arg1) {
    s32 v;

    v = arg0 & 0xFFFFFF;
    v = v + arg1;
    return v;
}


void func_80150168(u8 *arg0, s32 arg1, Obj *arg2) {
    u8 *p;
    s32 t;
    s32 *pp;
    S3 *q;

    p = arg0;
    for (;;) {
        if (p[0] == 0xB8) {
            return;
        }
        switch (p[0]) {
        case 0x04:
            pp = (s32 *) (p + 4);
            t = *pp;
            t = func_80150110(t, arg1);
            *pp = t;
            p = p + 8;
            break;
        case 0xFD:
            if (p[8] == 0xF5) {
                pp = (s32 *) (p + 4);
                t = *pp;
                func_8014FCF8(&q, t, 1);
                if (q != 0) {
                    *pp = q->unk1C;
                }
                p = p + 0x38;
                if (arg2->name[0] == 'g' && arg2->name[1] == 'b' && arg2->name[2] == 'a' && arg2->name[3] == 'l' && arg2->name[4] == 'l' && arg2->name[5] == 0) {
                    D_8029F438 = pp;
                } else if (arg2->name[0] == 'c' && arg2->name[1] == 'b' && arg2->name[2] == 'a' && arg2->name[3] == 'l' && arg2->name[4] == 'l' && arg2->name[5] == 0) {
                    D_8029F45C = pp;
                } else if (arg2->name[0] == 'G' && arg2->name[1] == 'S' && arg2->name[2] == 'h' && arg2->name[3] == 'i' && arg2->name[4] == 'n' && arg2->name[5] == 'L' && arg2->name[6] == 0) {
                    D_8028FBB0 = pp;
                } else if (arg2->name[0] == 'G' && arg2->name[1] == 'S' && arg2->name[2] == 'h' && arg2->name[3] == 'i' && arg2->name[4] == 'n' && arg2->name[5] == 'R' && arg2->name[6] == 0) {
                    D_8028FBB4 = pp;
                } else if (D_8029F968 == 0 && arg2->name[0] == 'g' && arg2->name[1] == 'b' && arg2->name[2] == 'l' && arg2->name[3] == '_' && arg2->name[4] == 'b' && arg2->name[5] == 't' && arg2->name[6] == 0) {
                    D_8029F968 = pp;
                }
            } else if (p[8] == 0xE8) {
                pp = (s32 *) (p + 4);
                t = *pp;
                func_8014FCF8(&q, t, 1);
                if (q != 0) {
                    *pp = q->unk20;
                }
                p = p + 0x30;
                if (arg2->name[0] == 'g' && arg2->name[1] == 'b' && arg2->name[2] == 'a' && arg2->name[3] == 'l' && arg2->name[4] == 'l' && arg2->name[5] == 0) {
                    D_8029F96C = pp;
                } else if (arg2->name[0] == 'c' && arg2->name[1] == 'b' && arg2->name[2] == 'a' && arg2->name[3] == 'l' && arg2->name[4] == 'l' && arg2->name[5] == 0) {
                    D_8029FA5C = pp;
                } else if (arg2->name[0] == 'G' && arg2->name[1] == 'S' && arg2->name[2] == 'h' && arg2->name[3] == 'i' && arg2->name[4] == 'n' && arg2->name[5] == 'L' && arg2->name[6] == 0) {
                    D_802902D0 = pp;
                } else if (arg2->name[0] == 'G' && arg2->name[1] == 'S' && arg2->name[2] == 'h' && arg2->name[3] == 'i' && arg2->name[4] == 'n' && arg2->name[5] == 'R' && arg2->name[6] == 0) {
                    D_802902D4 = pp;
                } else if (D_8029F5D0 == 0 && arg2->name[0] == 'g' && arg2->name[1] == 'b' && arg2->name[2] == 'l' && arg2->name[3] == '_' && arg2->name[4] == 'b' && arg2->name[5] == 't' && arg2->name[6] == 0) {
                    D_8029F5D0 = pp;
                }
            } else {
                p = p + 0x10;
            }
            break;
        default:
            p = p + 8;
            break;
        }
    }
}




void func_8015092C(Obj *arg0, s32 arg1) {
    s32 sp;
    s32 i;
    u8 buf[16];

    sp = (s32) arg0->unk14;
    if (sp != 0) {
        arg0->unk14 = (S1 *) func_80150110((s32) arg0->unk14, arg1);
        arg0->unk14->unk04 = func_80150110(arg0->unk14->unk04, arg1);
        if (arg0->unk14->unk00 != 0) {
            arg0->unk14->unk08 = func_80150110(arg0->unk14->unk08, arg1);
            if (arg0->unk14->unk0C != 0) {
                arg0->unk14->unk0C = func_80150110(arg0->unk14->unk0C, arg1);
            }
            if (arg0->unk14->unk10 != 0) {
                arg0->unk14->unk10 = func_80150110(arg0->unk14->unk10, arg1);
                sprintf(buf, D_801068B4, D_801ED670++);
                arg0->unk14->unk14 = func_8013FCDC(arg0->unk14->unk00 * 12, 1, buf);
                memcpy((void *) arg0->unk14->unk14, (void *) arg0->unk14->unk10, arg0->unk14->unk00 * 12);
            }
            if (arg0->unk14->unk1C != 0) {
                arg0->unk14->unk1C = func_80150110(arg0->unk14->unk1C, arg1);
            }
            if (arg0->unk14->unk20 != 0) {
                arg0->unk14->unk20 = (s32 *) func_80150110((s32) arg0->unk14->unk20, arg1);
                for (i = 0; i < arg0->unk14->unk00; i++) {
                    func_8014FCF8(&arg0->unk14->unk20[i], arg0->unk14->unk20[i], 1);
                }
            }
        }
        if (arg0->unk14->unk18 != 0) {
            arg0->unk14->unk18 = func_80150110(arg0->unk14->unk18, arg1);
        }
    }
    sp = (s32) arg0->unk2C;
    if (sp != 0) {
        arg0->unk2C = (S2 *) func_80150110((s32) arg0->unk2C, arg1);
        for (i = 0; i < arg0->unk28; i++) {
            func_8014FCF8(&arg0->unk2C[i], arg0->unk2C[i].unk00, 1);
        }
    }
    sp = arg0->unk18;
    if (sp != 0) {
        arg0->unk18 = func_80150110(arg0->unk18, arg1);
    }
    sp = arg0->unk1C;
    if (sp != 0) {
        arg0->unk1C = func_80150110(arg0->unk1C, arg1);
    }
    sp = arg0->unk20;
    if (sp != 0) {
        arg0->unk20 = func_80150110(arg0->unk20, arg1);
    }
    sp = arg0->unk24;
    if (sp != 0) {
        arg0->unk24 = func_80150110(arg0->unk24, arg1);
    }
    sp = (s32) arg0->unk34;
    if (sp != 0) {
        arg0->unk34 = (Obj *) func_80150110((s32) arg0->unk34, arg1);
    }
    sp = (s32) arg0->unk38;
    if (sp != 0) {
        arg0->unk38 = (Obj *) func_80150110((s32) arg0->unk38, arg1);
    }
    if (arg0->unk18 != 0) {
        func_80150168(arg0->unk18, arg1, arg0);
    }
    if (arg0->unk34 != 0) {
        func_8015092C(arg0->unk34, arg1);
    }
    if (arg0->unk38 != 0) {
        func_8015092C(arg0->unk38, arg1);
    }
}

void func_80150EA4(s32 arg0) {
    s32 sp10;
    u8 *sp14;
    u8 *sp18;
    s32 sp1C;
    s16 i;
    s16 j;
    s32 sp24;
    Unk80150EA4Obj *sp28;

    i = -1;
    j = 0;
    switch (arg0) {
    case 71:
        sp14 = D_B03CB680;
        sp18 = D_B03CFB40;
        sprintf(D_802846F8, D_801068BC);
        break;
    case 0:
        sp14 = D_B047D680;
        sp18 = D_B047DA80;
        sprintf(D_802846F8, D_801068C4);
        break;
    case 67:
        sp14 = D_B0402540;
        sp18 = D_B040A540;
        sprintf(D_802846F8, D_801068CC);
        break;
    case 66:
        sp14 = D_B046B180;
        sp18 = D_B047D680;
        sprintf(D_802846F8, D_801068D4);
        break;
    case 68:
        sp14 = D_B047DA80;
        sp18 = D_B0485880;
        sprintf(D_802846F8, D_801068DC);
        break;
    case 69:
        sp14 = D_B0485880;
        sp18 = D_B0492500;
        sprintf(D_802846F8, D_801068EC);
        break;
    case 65:
        sp14 = D_B03E15C0;
        sp18 = D_B0402540;
        sprintf(D_802846F8, D_801068F4);
        break;
    case 64:
        sp14 = D_B037A100;
        sp18 = D_B037EF00;
        sprintf(D_802846F8, D_801068FC);
        break;
    case 2:
        sp14 = D_B037EF00;
        sp18 = D_B038BC40;
        sprintf(D_802846F8, "HUB_PART1");
        break;
    case 3:
        sp14 = D_B040A540;
        sp18 = D_B0417340;
        sprintf(D_802846F8, "HUB_PART2");
        break;
    case 4:
        sp14 = D_B0417340;
        sp18 = D_B04239C0;
        sprintf(D_802846F8, "HUB_PART3");
        break;
    case 5:
        sp14 = D_B04239C0;
        sp18 = D_B0430040;
        sprintf(D_802846F8, "HUB_PART4");
        break;
    case 6:
        sp14 = D_B0430040;
        sp18 = D_B043C6C0;
        sprintf(D_802846F8, "HUB_PART5");
        break;
    case 7:
        sp14 = D_B043C6C0;
        sp18 = D_B0448D00;
        sprintf(D_802846F8, "HUB_PART6");
        break;
    case 8:
        sp14 = D_B0448D00;
        sp18 = D_B0455640;
        sprintf(D_802846F8, "HUB_PART7");
        break;
    case 9:
        sp14 = D_B0455640;
        sp18 = D_B0462040;
        sprintf(D_802846F8, "HUB_PART8");
        break;
    case 10:
        sp14 = D_B03DB380;
        sp18 = D_B03E15C0;
        sprintf(D_802846F8, "CAVE");
        break;
    case 11:
        sp14 = D_B0462040;
        sp18 = D_B0465DC0;
        sprintf(D_802846F8, "ASSAULT COURSE");
        break;
    case 1:
        sp14 = D_B02607C0;
        sp18 = D_B0282600;
        sprintf(D_802846F8, "GENERIC");
        break;
    case 12:
        sp14 = D_B0282600;
        sp18 = D_B0287700;
        sprintf(D_802846F8, "ATLANTIS_SHARED");
        break;
    case 13:
        sp14 = D_B0287700;
        sp18 = D_B028C700;
        sprintf(D_802846F8, "ATLANTIS_L1");
        break;
    case 14:
        sp14 = D_B028C700;
        sp18 = D_B0293680;
        sprintf(D_802846F8, "ATLANTIS_L2");
        break;
    case 15:
        sp14 = D_B0293680;
        sp18 = D_B02A0200;
        sprintf(D_802846F8, "ATLANTIS_L3A");
        break;
    case 17:
        sp14 = D_B02A0200;
        sp18 = D_B02B0440;
        sprintf(D_802846F8, "ATLANTIS_BOSS");
        break;
    case 18:
        sp14 = D_B02B0440;
        sp18 = D_B02B1B40;
        sprintf(D_802846F8, "ATLANTIS_BONUS");
        break;
    case 19:
        sp14 = D_B02B1B40;
        sp18 = D_B02B92C0;
        sprintf(D_802846F8, "CARNIVAL_SHARED");
        break;
    case 20:
        sp14 = D_B02B92C0;
        sp18 = D_B02C5980;
        sprintf(D_802846F8, "CARNIVAL_L1");
        break;
    case 21:
        sp14 = D_B02C5980;
        sp18 = D_B02CCA00;
        sprintf(D_802846F8, "CARNIVAL_L2A");
        break;
    case 23:
        sp14 = D_B02CCA00;
        sp18 = D_B02D6980;
        sprintf(D_802846F8, "CARNIVAL_L3A");
        break;
    case 25:
        sp14 = D_B02D6980;
        sp18 = D_B02E6540;
        sprintf(D_802846F8, "CARNIVAL_BOSS");
        break;
    case 26:
        sp14 = D_B02E6540;
        sp18 = D_B02E8BC0;
        sprintf(D_802846F8, "CARNIVAL_BONUS");
        break;
    case 38:
        sp14 = D_B02E8BC0;
        sp18 = D_B02EE880;
        sprintf(D_802846F8, "PIRATES_SHARED");
        break;
    case 39:
        sp14 = D_B02EE880;
        sp18 = D_B02F8580;
        sprintf(D_802846F8, "PIRATES_L1");
        break;
    case 40:
        sp14 = D_B02F8580;
        sp18 = D_B0304800;
        sprintf(D_802846F8, "PIRATES_L2A");
        break;
    case 43:
        sp14 = D_B038BC40;
        sp18 = D_B0396D80;
        sprintf(D_802846F8, "PIRATES_L3B");
        break;
    case 44:
        sp14 = D_B0304800;
        sp18 = D_B0314A40;
        sprintf(D_802846F8, "PIRATES_BOSS");
        break;
    case 45:
        sp14 = D_B0314A40;
        sp18 = D_B0316400;
        sprintf(D_802846F8, "PIRATES_BONUS");
        break;
    case 46:
        sp14 = D_B0316400;
        sp18 = D_B0320C80;
        sprintf(D_802846F8, "PREHISTORIC_SHARED");
        break;
    case 47:
        sp14 = D_B0320C80;
        sp18 = D_B0327DC0;
        sprintf(D_802846F8, "PREHISTORIC_L1A");
        break;
    case 49:
        sp14 = D_B0327DC0;
        sp18 = D_B0330840;
        sprintf(D_802846F8, "PREHISTORIC_L2A");
        break;
    case 52:
        sp14 = D_B0396D80;
        sp18 = D_B039E280;
        sprintf(D_802846F8, "PREHISTORIC_L3B");
        break;
    case 53:
        sp14 = D_B0330840;
        sp18 = D_B0337D80;
        sprintf(D_802846F8, "PREHISTORIC_BOSS");
        break;
    case 54:
        sp14 = D_B0337D80;
        sp18 = D_B033C5C0;
        sprintf(D_802846F8, "PREHISTORIC_BONUS");
        break;
    case 55:
        sp14 = D_B033C5C0;
        sp18 = D_B03458C0;
        sprintf(D_802846F8, "FORTRESS_SHARED");
        break;
    case 56:
        sp14 = D_B03458C0;
        sp18 = D_B0351400;
        sprintf(D_802846F8, "FORTRESS_L1A");
        break;
    case 58:
        sp14 = D_B0351400;
        sp18 = D_B035DDC0;
        sprintf(D_802846F8, "FORTRESS_L2A");
        break;
    case 61:
        sp14 = D_B035DDC0;
        sp18 = D_B0369000;
        sprintf(D_802846F8, "FORTRESS_L3B");
        break;
    case 63:
        sp14 = D_B0369000;
        sp18 = D_B036CBC0;
        sprintf(D_802846F8, "FORTRESS_BONUS");
        break;
    case 62:
        sp14 = D_B036CBC0;
        sp18 = D_B037A100;
        sprintf(D_802846F8, "FORTRESS_BOSS");
        break;
    case 27:
        sp14 = D_B03D3D80;
        sp18 = D_B03DB380;
        sprintf(D_802846F8, "OOTW_SHARED");
        break;
    case 29:
        sp14 = D_B039E280;
        sp18 = D_B03AB800;
        sprintf(D_802846F8, "OOTW_L2A");
        break;
    case 30:
        sp14 = D_B03AB800;
        sp18 = D_B03B4540;
        sprintf(D_802846F8, "OOTW_L2B");
        break;
    case 31:
        sp14 = D_B03B4540;
        sp18 = D_B03BF440;
        sprintf(D_802846F8, "OOTW_L3");
        break;
    case 33:
        sp14 = D_B03BF440;
        sp18 = D_B03CB680;
        sprintf(D_802846F8, "OOTW_BOSS1");
        break;
    case 35:
        sp14 = D_B03CFB40;
        sp18 = D_B03D3D80;
        sprintf(D_802846F8, "OOTW_BONUS");
        break;
    case 70:
        sp14 = D_B0465DC0;
        sp18 = D_B046B180;
        sprintf(D_802846F8, "TITLE_BANK");
        break;
    default:
        func_80139D70(sprintf(D_8025D578, "ERROR: no object bank specified....
"));
        for (;;) {
        }
        break;
    }
    sp1C = sp18 - sp14;
    sp10 = func_8013FCDC(func_80141C2C(sp14, sp18), 0, "ObjBank");
    func_80141DD8(sp10, sp14, sp18);
    if (sp10 != 0) {
        func_80139D70(sprintf(D_8025D578, "Loaded object bank %s (size %d)
", D_802846F8, sp1C));
    } else {
        func_80139D70(sprintf(D_8025D578, "Unable to load object bank %s
", D_802846F8));
        return;
    }
    for (;;) {
        if (D_8028F82C[++i].unk00 == 0) {
            break;
        }
    }
    if (i >= 5) {
        func_80139D70(sprintf(D_8025D578, "ERROR:too many object banks
"));
        return;
    }
    D_8028F82C[i].unk00 = sp10;
    D_8028F82C[i].unk08 = (Unk80150EA4Elem *) sp10;
    j = 0;
    for (;;) {
        if (D_8028F82C[i].unk08[j].unk04 == 0) {
            break;
        }
        sp24 = D_8028F82C[i].unk08[j].unk04;
        D_8028F82C[i].unk08[j].unk04 = func_80150110(sp24, sp10);
        sp28 = (Unk80150EA4Obj *) D_8028F82C[i].unk08[j].unk04;
        sp28->unk0C = func_80150110(sp28->unk0C, sp10);
        if (sp28->unk18 != 0) {
            sp28->unk18 = func_80150110(sp28->unk18, sp10);
            if (((Unk80150EA4Obj *) sp28->unk18)->unk48 != 0) {
                ((Unk80150EA4Obj *) sp28->unk18)->unk48 = func_80150110(((Unk80150EA4Obj *) sp28->unk18)->unk48, sp10);
            }
        }
        func_8015092C(sp28->unk0C, sp10);
        j++;
    }
    D_8028F82C[i].unk04 = j;
    if (arg0 == 0) {
        func_80120A90();
    }
}






f32 func_80151EC0(Unk80151EC0 *arg0) {
    s32 i;
    f32 max;
    f32 len;
    Vec3f *v;

    max = 0.0f;
    for (i = 0; i < arg0->unk02; i++) {
        v = arg0->unk04 + i;
        len = func_801C4030((v->x * v->x) + (v->y * v->y) + (v->z * v->z));
        if (len > max) {
            max = len;
        }
    }
    return max;
}



void func_80151FD0(Thing **out, s32 key, u8 *name, s32 verbose) {
    s32 i;
    s32 j;
    s32 x;

    for (i = 0; i < 5; i++) {
        if (D_8028F828[i].unk4 != 0) {
            x = D_8028F828[i].unk0;
            for (j = 0; j < D_8028F828[i].unk8; j++) {
                if (D_8028F828[i].unkC[j].unk0 == key) {
                    *out = D_8028F828[i].unkC[j].unk4;
                    return;
                }
            }
        }
    }
    *out = NULL;
    if (name != 0) {
        if (verbose != 0) {
            func_80139D70(sprintf(D_8025D578, D_80106D60, name));
            sprintf(D_801E7544, D_80106D78, name);
        }
    } else {
        func_80139D70(sprintf(D_8025D578, D_80106D98, key));
        if (verbose != 0) {
            sprintf(D_801E7544, D_80106DB8);
        }
    }
    if (verbose != 0) {
        func_80155A44(D_80106DDC);
        D_801E7530 = 0xD;
    }
    return;
}



Unk80152220 *func_80152220(Unk80152220 *arg0, s32 arg1) {
    Unk80152220 *node = NULL;

    node = arg0;
    if (node->unk00 == arg1) {
        return node;
    }
    if (arg0->unk34 != NULL) {
        node = func_80152220(arg0->unk34, arg1);
        if ((node != NULL) && (node->unk00 == arg1)) {
            return node;
        }
    }
    if (arg0->unk38 != NULL) {
        node = func_80152220(arg0->unk38, arg1);
        if ((node != NULL) && (node->unk00 == arg1)) {
            return node;
        }
    }
    return NULL;
}


void func_80152330(void **out, s32 arg1) {
    s32 i;
    s32 j;
    void *x;
    void *r;

    for (i = 0; i < 5; i++) {
        if (D_8028F828[i].unk4 != 0) {
            for (j = 0; j < D_8028F828[i].unk8; j++) {
                x = D_8028F828[i].unkC[j].unk4->unkC;
                r = func_80152220(x, arg1);
                if (r != 0) {
                    *out = r;
                    return;
                }
            }
        }
    }
    *out = NULL;
    func_80139D70(sprintf(D_8025D578, D_80106D98, arg1));
}


s32 func_80152498(s32 count) {
    u8 *p;
    s32 ret;
    s32 i;
    DmaWord size;

    p = D_B0492500;
    for (i = 0; i < count; i++) {
        osInvalDCache(&size, 4);
        osWritebackDCache(&size, 4);
        func_801D1C50(D_8025D558, 0, 0, p, &size, 4, D_80201008);
        osRecvMesg(D_80201008, 0, 1);
        p = p + size.v;
        if (p >= D_B04D5890) {
            func_80155A44(D_80106DE4);
            D_801E7530 = 0xD;
            sprintf(D_801E7544, D_80106DF4);
            return 0;
        }
    }
    osInvalDCache(&size, 4);
    osWritebackDCache(&size, 4);
    func_801D1C50(D_8025D558, 0, 0, p, &size, 4, D_80201008);
    osRecvMesg(D_80201008, 0, 1);
    ret = func_8013FCDC(func_80141C2C(p, p + size.v), 1, D_80106E14);
    func_80141DD8(ret, p, p + size.v);
    return ret;
}



s32 func_801526C4(s32 count) {
    u8 *p;
    s32 ret;
    s32 i;
    DmaWord size;

    p = D_B077BBE0;
    for (i = 0; i < count; i++) {
        osInvalDCache(&size, 4);
        osWritebackDCache(&size, 4);
        func_801D1C50(D_8025D558, 0, 0, p, &size, 4, D_80201008);
        osRecvMesg(D_80201008, 0, 1);
        p = p + size.v;
        if (p >= D_B077DE20) {
            func_80155A44(D_80106E20);
            D_801E7530 = 0xD;
            sprintf(D_801E7544, D_80106E2C);
            return 0;
        }
    }
    osInvalDCache(&size, 4);
    osWritebackDCache(&size, 4);
    func_801D1C50(D_8025D558, 0, 0, p, &size, 4, D_80201008);
    osRecvMesg(D_80201008, 0, 1);
    p = p + 4;
    ret = func_8013FCDC(size.v, 1, D_80106E4C);
    func_80141DD8(ret, p, p + size.v);
    return ret;
}



void func_801528E0(Obj_801528E0 *arg0) {
    s32 sp10;
    s32 sp14;
    s32 sp18;
    s32 sp1C;
    Model *sp20;
    Uv *sp24;
    Vec3f_801528E0 *sp28;
    Vec3f_801528E0 *sp2C;
    Tri *sp30;
    Tri *sp34;
    Vtx *sp38;
    s32 sp3C;
    s32 sp40;
    s32 sp44;
    s32 sp48;
    RGBA *sp4C;
    RGBA *sp50;
    Gfx *sp54;

    sp18 = 0;
    sp20 = arg0->unk14;
    sp24 = sp20->unk10;
    sp28 = sp20->unk04;
    sp30 = sp20->unk08;
    sp3C = sp20->unk00 / 10;
    sp40 = sp20->unk00 % 10;
    sp48 = 0;
    sp50 = sp20->unk0C;
    sp54 = D_80202240++;
    sp54->w0 = 0xE7000000;
    sp54->w1 = 0;

    sp10 = 0;
    for (;;) {
        if (sp10 >= sp3C) {
            break;
        }
        sp38 = D_80269F3C;
        sp14 = 0;
        for (;;) {
            if (sp14 >= 10) {
                break;
            }
            sp34 = sp30 + sp18;
            sp4C = sp50 + sp18;
            EMIT(0, unk00)
            EMIT(1, unk02)
            EMIT(2, unk04)
            sp18++;
            D_80269F3C = D_80269F3C + 3;
            sp14++;
        }
        sp54 = D_80202240++;
        sp54->w0 = GVTXW0(10);
        sp54->w1 = (u32)sp38;
        sp1C = 0;
        for (;;) {
            if (sp1C >= 10) {
                break;
            }
            if (sp48 != *(arg0->unk14->unk20 + (sp1C + sp18) - 10)) {
                sp48 = *(arg0->unk14->unk20 + (sp1C + sp18) - 10);
                sp54 = D_80202240++;
                sp54->w0 = 0xE7000000;
                sp54->w1 = 0;
                func_80154300(sp48);
            }
            sp54 = D_80202240++;
            sp54->w0 = 0xBF000000;
            sp54->w1 = TRI1(sp1C * 3 + 2, sp1C * 3, sp1C * 3 + 1);
            sp1C++;
        }
        sp10++;
    }

    sp38 = D_80269F3C;
    sp14 = 0;
    for (;;) {
        if (sp14 >= sp40) {
            break;
        }
        sp34 = sp30 + sp18;
        sp4C = sp50 + sp18;
        EMIT(0, unk00)
        EMIT(1, unk02)
        EMIT(2, unk04)
        sp18++;
        D_80269F3C = D_80269F3C + 3;
        sp14++;
    }

    if (sp40 != 0) {
        sp18 = sp18 - sp40;
        sp54 = D_80202240++;
        sp54->w0 = GVTXW0(sp40);
        sp54->w1 = (u32)sp38;
        sp44 = 0;
        sp10 = 0;
        for (;;) {
            if (sp10 >= sp40) {
                break;
            }
            if (sp48 != arg0->unk14->unk20[sp18]) {
                sp48 = arg0->unk14->unk20[sp18];
                sp54 = D_80202240++;
                sp54->w0 = 0xE7000000;
                sp54->w1 = 0;
                func_80154300(sp48);
            }
            sp54 = D_80202240++;
            sp54->w0 = 0xBF000000;
            sp54->w1 = TRI1(sp44++, sp44++, sp44++);
            sp18++;
            sp10++;
        }
    }
}





void func_80153588(Obj_80153588 *arg0) {
    s32 sp10;
    s32 sp14;
    s32 sp18;
    s32 sp1C;
    Model_80153588 *sp20;
    Uv *sp24;
    Vec3f_80153588 *sp28;
    Vec3f_80153588 *sp2C;
    Tri *sp30;
    Tri *sp34;
    Vtx *sp38;
    s32 sp3C;
    s32 sp40;
    s32 sp44;
    s32 sp48;
    RGBA *sp4C;
    RGBA *sp50;
    Gfx *sp54;

    sp18 = 0;
    sp20 = arg0->unk14;
    sp24 = sp20->unk10;
    sp28 = sp20->unk04;
    sp30 = sp20->unk08;
    sp3C = sp20->unk00 / 10;
    sp40 = sp20->unk00 % 10;
    sp48 = 0;
    sp50 = sp20->unk18;
    sp54 = D_80202240++;
    sp54->w0 = 0xE7000000;
    sp54->w1 = 0;

    sp10 = 0;
    for (;;) {
        if (sp10 >= sp3C) {
            break;
        }
        sp38 = D_80269F3C;
        sp14 = 0;
        for (;;) {
            if (sp14 >= 10) {
                break;
            }
            sp34 = sp30 + sp18;
            EMIT_80153588(0, unk00)
            EMIT_80153588(1, unk02)
            EMIT_80153588(2, unk04)
            sp18++;
            D_80269F3C = D_80269F3C + 3;
            sp14++;
        }
        sp54 = D_80202240++;
        sp54->w0 = GVTXW0(10);
        sp54->w1 = (u32)sp38;
        sp54 = D_80202240++;
        sp54->w0 = 0xE7000000;
        sp54->w1 = 0;
        sp1C = 0;
        for (;;) {
            if (sp1C >= 10) {
                break;
            }
            if (sp48 != *(arg0->unk14->unk20 + (sp1C + sp18) - 10)) {
                sp48 = *(arg0->unk14->unk20 + (sp1C + sp18) - 10);
                sp54 = D_80202240++;
                sp54->w0 = 0xE7000000;
                sp54->w1 = 0;
                func_80154300(sp48);
            }
            sp54 = D_80202240++;
            sp54->w0 = 0xBF000000;
            sp54->w1 = TRI1(sp1C * 3 + 2, sp1C * 3, sp1C * 3 + 1);
            sp1C++;
        }
        sp10++;
    }

    sp38 = D_80269F3C;
    sp14 = 0;
    for (;;) {
        if (sp14 >= sp40) {
            break;
        }
        sp34 = sp30 + sp18;
        EMIT_80153588(0, unk00)
        EMIT_80153588(1, unk02)
        EMIT_80153588(2, unk04)
        sp18++;
        D_80269F3C = D_80269F3C + 3;
        sp14++;
    }

    if (sp40 != 0) {
        sp18 = sp18 - sp40;
        sp54 = D_80202240++;
        sp54->w0 = GVTXW0(sp40);
        sp54->w1 = (u32)sp38;
        sp44 = 0;
        sp10 = 0;
        for (;;) {
            if (sp10 >= sp40) {
                break;
            }
            if (sp48 != arg0->unk14->unk20[sp18]) {
                sp48 = arg0->unk14->unk20[sp18];
                sp54 = D_80202240++;
                sp54->w0 = 0xE7000000;
                sp54->w1 = 0;
                func_80154300(sp48);
            }
            sp54 = D_80202240++;
            sp54->w0 = 0xBF000000;
            sp54->w1 = TRI1(sp44++, sp44++, sp44++);
            sp18++;
            sp10++;
        }
    }
    sp54 = D_80202240++;
    sp54->w0 = 0xE7000000;
    sp54->w1 = 0;
}





void func_80154300(Unk80154300 *arg0) {
    Gfx *gfx;

    if (arg0 == 0) {
        return;
    }
    switch (arg0->unk1A) {

    case 2:
        gfx = D_80202240++;
        gfx->w0 = 0xBA000E02;
        gfx->w1 = 0;
        if (D_801EC7EC != 0) {
            gfx = D_80202240++;
            gfx->w0 = ((arg0->unk18 & 7) << 21) | 0xFD100000;
            gfx->w1 = arg0->unk1C;
            gfx = D_80202240++;
            gfx->w0 = ((arg0->unk18 & 7) << 21) | 0xF5100000;
            gfx->w1 = 0x07000000 | 0 | (1 << 18) | ((arg0->unk12 & 0xF) << 14) | 0 | (1 << 8) | ((arg0->unk10 & 0xF) << 4) | 0;
            gfx = D_80202240++;
            gfx->w0 = 0xE6000000;
            gfx->w1 = 0;
            gfx = D_80202240++;
            gfx->w0 = 0xF3000000;
            gfx->w1 = 0x07000000 | ((MIN(arg0->unk0C * arg0->unk0E - 1, 0x7FF)) & 0xFFF) << 12 | (((0x800 + MAX(1, arg0->unk0C * 2 / 8) - 1) / MAX(1, arg0->unk0C * 2 / 8)) & 0xFFF);
            gfx = D_80202240++;
            gfx->w0 = 0xE7000000;
            gfx->w1 = 0;
            gfx = D_80202240++;
            gfx->w0 = 0xF5000000 | ((arg0->unk18 & 7) << 21) | 0x00100000 | (((arg0->unk0C * 2 + 7) >> 3) & 0x1FF) << 9 | 0;
            gfx->w1 = 0 | 0 | (1 << 18) | ((arg0->unk12 & 0xF) << 14) | 0 | (1 << 8) | ((arg0->unk10 & 0xF) << 4) | 0;
            gfx = D_80202240++;
            gfx->w0 = 0xF2000000;
            gfx->w1 = 0 | (((arg0->unk0C - 1) << 2) & 0xFFF) << 12 | (((arg0->unk0E - 1) << 2) & 0xFFF);
        } else {
            gfx = D_80202240++;
            gfx->w0 = ((arg0->unk18 & 7) << 21) | 0xFD100000;
            gfx->w1 = arg0->unk1C;
            gfx = D_80202240++;
            gfx->w0 = ((arg0->unk18 & 7) << 21) | 0xF5100000;
            gfx->w1 = 0x07000000 | 0 | (0 << 18) | ((arg0->unk12 & 0xF) << 14) | 0 | (0 << 8) | ((arg0->unk10 & 0xF) << 4) | 0;
            gfx = D_80202240++;
            gfx->w0 = 0xE6000000;
            gfx->w1 = 0;
            gfx = D_80202240++;
            gfx->w0 = 0xF3000000;
            gfx->w1 = 0x07000000 | ((MIN(arg0->unk0C * arg0->unk0E - 1, 0x7FF)) & 0xFFF) << 12 | (((0x800 + MAX(1, arg0->unk0C * 2 / 8) - 1) / MAX(1, arg0->unk0C * 2 / 8)) & 0xFFF);
            gfx = D_80202240++;
            gfx->w0 = 0xE7000000;
            gfx->w1 = 0;
            gfx = D_80202240++;
            gfx->w0 = 0xF5000000 | ((arg0->unk18 & 7) << 21) | 0x00100000 | (((arg0->unk0C * 2 + 7) >> 3) & 0x1FF) << 9 | 0;
            gfx->w1 = 0 | 0 | (0 << 18) | ((arg0->unk12 & 0xF) << 14) | 0 | (0 << 8) | ((arg0->unk10 & 0xF) << 4) | 0;
            gfx = D_80202240++;
            gfx->w0 = 0xF2000000;
            gfx->w1 = 0 | (((arg0->unk0C - 1) << 2) & 0xFFF) << 12 | (((arg0->unk0E - 1) << 2) & 0xFFF);
        }
        break;
    case 1:
        gfx = D_80202240++;
        gfx->w0 = 0xBA000E02;
        gfx->w1 = 0x8000;
        gfx = D_80202240++;
        gfx->w0 = 0xFD100000;
        gfx->w1 = arg0->unk20;
        gfx = D_80202240++;
        gfx->w0 = 0xE8000000;
        gfx->w1 = 0;
        gfx = D_80202240++;
        gfx->w0 = 0xF5000100;
        gfx->w1 = 0x07000000;
        gfx = D_80202240++;
        gfx->w0 = 0xE6000000;
        gfx->w1 = 0;
        gfx = D_80202240++;
        gfx->w0 = 0xF0000000;
        gfx->w1 = 0x073FC000;
        gfx = D_80202240++;
        gfx->w0 = 0xE7000000;
        gfx->w1 = 0;
        if (D_801EC7EC != 0) {
            gfx = D_80202240++;
            gfx->w0 = ((arg0->unk18 & 7) << 21) | 0xFD100000;
            gfx->w1 = arg0->unk1C;
            gfx = D_80202240++;
            gfx->w0 = ((arg0->unk18 & 7) << 21) | 0xF5100000;
            gfx->w1 = 0x07000000 | 0 | (1 << 18) | ((arg0->unk12 & 0xF) << 14) | 0 | (1 << 8) | ((arg0->unk10 & 0xF) << 4) | 0;
            gfx = D_80202240++;
            gfx->w0 = 0xE6000000;
            gfx->w1 = 0;
            gfx = D_80202240++;
            gfx->w0 = 0xF3000000;
            gfx->w1 = 0x07000000 | ((MIN(((arg0->unk0C * arg0->unk0E + 1) >> 1) - 1, 0x7FF)) & 0xFFF) << 12 | (((0x800 + MAX(1, arg0->unk0C / 8) - 1) / MAX(1, arg0->unk0C / 8)) & 0xFFF);
            gfx = D_80202240++;
            gfx->w0 = 0xE7000000;
            gfx->w1 = 0;
            gfx = D_80202240++;
            gfx->w0 = 0xF5000000 | ((arg0->unk18 & 7) << 21) | 0x00080000 | (((arg0->unk0C + 7) >> 3) & 0x1FF) << 9 | 0;
            gfx->w1 = 0 | 0 | (1 << 18) | ((arg0->unk12 & 0xF) << 14) | 0 | (1 << 8) | ((arg0->unk10 & 0xF) << 4) | 0;
            gfx = D_80202240++;
            gfx->w0 = 0xF2000000;
            gfx->w1 = 0 | (((arg0->unk0C - 1) << 2) & 0xFFF) << 12 | (((arg0->unk0E - 1) << 2) & 0xFFF);
        } else {
            gfx = D_80202240++;
            gfx->w0 = ((arg0->unk18 & 7) << 21) | 0xFD100000;
            gfx->w1 = arg0->unk1C;
            gfx = D_80202240++;
            gfx->w0 = ((arg0->unk18 & 7) << 21) | 0xF5100000;
            gfx->w1 = 0x07000000 | 0 | (0 << 18) | ((arg0->unk12 & 0xF) << 14) | 0 | (0 << 8) | ((arg0->unk10 & 0xF) << 4) | 0;
            gfx = D_80202240++;
            gfx->w0 = 0xE6000000;
            gfx->w1 = 0;
            gfx = D_80202240++;
            gfx->w0 = 0xF3000000;
            gfx->w1 = 0x07000000 | ((MIN(((arg0->unk0C * arg0->unk0E + 1) >> 1) - 1, 0x7FF)) & 0xFFF) << 12 | (((0x800 + MAX(1, arg0->unk0C / 8) - 1) / MAX(1, arg0->unk0C / 8)) & 0xFFF);
            gfx = D_80202240++;
            gfx->w0 = 0xE7000000;
            gfx->w1 = 0;
            gfx = D_80202240++;
            gfx->w0 = 0xF5000000 | ((arg0->unk18 & 7) << 21) | 0x00080000 | (((arg0->unk0C + 7) >> 3) & 0x1FF) << 9 | 0;
            gfx->w1 = 0 | 0 | (0 << 18) | ((arg0->unk12 & 0xF) << 14) | 0 | (0 << 8) | ((arg0->unk10 & 0xF) << 4) | 0;
            gfx = D_80202240++;
            gfx->w0 = 0xF2000000;
            gfx->w1 = 0 | (((arg0->unk0C - 1) << 2) & 0xFFF) << 12 | (((arg0->unk0E - 1) << 2) & 0xFFF);
        }
        break;
    case 0:
        gfx = D_80202240++;
        gfx->w0 = 0xBA000E02;
        gfx->w1 = 0x8000;
        gfx = D_80202240++;
        gfx->w0 = 0xFD100000;
        gfx->w1 = arg0->unk20;
        gfx = D_80202240++;
        gfx->w0 = 0xE8000000;
        gfx->w1 = 0;
        gfx = D_80202240++;
        gfx->w0 = 0xF5000100;
        gfx->w1 = 0x07000000;
        gfx = D_80202240++;
        gfx->w0 = 0xE6000000;
        gfx->w1 = 0;
        gfx = D_80202240++;
        gfx->w0 = 0xF0000000;
        gfx->w1 = 0x0703C000;
        gfx = D_80202240++;
        gfx->w0 = 0xE7000000;
        gfx->w1 = 0;
        if (D_801EC7EC != 0) {
            gfx = D_80202240++;
            gfx->w0 = ((arg0->unk18 & 7) << 21) | 0xFD100000;
            gfx->w1 = arg0->unk1C;
            gfx = D_80202240++;
            gfx->w0 = ((arg0->unk18 & 7) << 21) | 0xF5100000;
            gfx->w1 = 0x07000000 | 0 | (1 << 18) | ((arg0->unk12 & 0xF) << 14) | 0 | (1 << 8) | ((arg0->unk10 & 0xF) << 4) | 0;
            gfx = D_80202240++;
            gfx->w0 = 0xE6000000;
            gfx->w1 = 0;
            gfx = D_80202240++;
            gfx->w0 = 0xF3000000;
            gfx->w1 = 0x07000000 | ((MIN(((arg0->unk0C * arg0->unk0E + 3) >> 2) - 1, 0x7FF)) & 0xFFF) << 12 | (((0x800 + MAX(1, arg0->unk0C / 16) - 1) / MAX(1, arg0->unk0C / 16)) & 0xFFF);
            gfx = D_80202240++;
            gfx->w0 = 0xE7000000;
            gfx->w1 = 0;
            gfx = D_80202240++;
            gfx->w0 = 0xF5000000 | ((arg0->unk18 & 7) << 21) | 0x00000000 | (((arg0->unk0C / 2 + 7) >> 3) & 0x1FF) << 9 | 0;
            gfx->w1 = 0 | 0 | (1 << 18) | ((arg0->unk12 & 0xF) << 14) | 0 | (1 << 8) | ((arg0->unk10 & 0xF) << 4) | 0;
            gfx = D_80202240++;
            gfx->w0 = 0xF2000000;
            gfx->w1 = 0 | (((arg0->unk0C - 1) << 2) & 0xFFF) << 12 | (((arg0->unk0E - 1) << 2) & 0xFFF);
        } else {
            gfx = D_80202240++;
            gfx->w0 = ((arg0->unk18 & 7) << 21) | 0xFD100000;
            gfx->w1 = arg0->unk1C;
            gfx = D_80202240++;
            gfx->w0 = ((arg0->unk18 & 7) << 21) | 0xF5100000;
            gfx->w1 = 0x07000000 | 0 | (0 << 18) | ((arg0->unk12 & 0xF) << 14) | 0 | (0 << 8) | ((arg0->unk10 & 0xF) << 4) | 0;
            gfx = D_80202240++;
            gfx->w0 = 0xE6000000;
            gfx->w1 = 0;
            gfx = D_80202240++;
            gfx->w0 = 0xF3000000;
            gfx->w1 = 0x07000000 | ((MIN(((arg0->unk0C * arg0->unk0E + 3) >> 2) - 1, 0x7FF)) & 0xFFF) << 12 | (((0x800 + MAX(1, arg0->unk0C / 16) - 1) / MAX(1, arg0->unk0C / 16)) & 0xFFF);
            gfx = D_80202240++;
            gfx->w0 = 0xE7000000;
            gfx->w1 = 0;
            gfx = D_80202240++;
            gfx->w0 = 0xF5000000 | ((arg0->unk18 & 7) << 21) | 0x00000000 | (((arg0->unk0C / 2 + 7) >> 3) & 0x1FF) << 9 | 0;
            gfx->w1 = 0 | 0 | (0 << 18) | ((arg0->unk12 & 0xF) << 14) | 0 | (0 << 8) | ((arg0->unk10 & 0xF) << 4) | 0;
            gfx = D_80202240++;
            gfx->w0 = 0xF2000000;
            gfx->w1 = 0 | (((arg0->unk0C - 1) << 2) & 0xFFF) << 12 | (((arg0->unk0E - 1) << 2) & 0xFFF);
        }
        break;
    }
}


void func_80155A44(s32 arg0) {
    if (D_801EC7A5 == 1) {
        func_80139D70(sprintf(D_8025D578, D_80106E54, arg0));
    }
    D_801EC7A5 = 0;
    for (;;) {
        if (D_801EC7A6 != 1) {
            break;
        }
    }
    D_801EC7D8 = 1;
}


void func_80155AE4(s32 arg0) {
    if (D_801EC7A5 == 0) {
        func_80139D70(sprintf(D_8025D578, D_80106E78, arg0));
    }
    D_801EC7A5 = 1;
    for (;;) {
        if (D_801EC7A6 != 0) {
            break;
        }
    }
    D_801EC7D8 = 0;
    D_801EC7A7 = 0;
}

