#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* RUN 24'S OBJECT, WHOLE: vram [0x8014F400, 0x80150110), 4 functions --
 * func_8014F400, func_8014F510, func_8014FCF8, func_8014FE88.
 *
 * This file absorbs the whole of the old src/code_8014F510.c and
 * func_8014FE88 from the old src/code_8014FE88.c. THREE translation units
 * had been carved over what the oracles say are TWO objects, and the upper
 * of the two bad seams -- 0x8014FE88, 8 mod 16 -- was one of the two
 * UNALIGNED object starts notes/TU_MAP.md condemns.
 *
 * THE HEAD, 0x8014F400, is record-proved: the 12-byte SN object record
 * "00000301 04000000 01000000" at 0x8014F3F4 pads code_8014A5C0 up to it
 * (carved as main2b). Run 23 is code_8014A5C0's, so with runs strictly
 * monotonic there is no room for an object between it and run 24.
 *
 * THE TAIL, 0x80150110, rests on three things:
 *
 * 1. THE RCSID PARTITION, taken first and parsed from the ROM rather than
 *    from asm/*.s. Every %hi/%lo pair in .text 0x8014F400-0x8015C350 maps
 *    back to exactly one rcsid run -- run 24 (referencing instructions
 *    0x8014F550..0x8014FE4C), run 25 (0x80150A64..0x80155B14), run 26
 *    (0x80155C3C..0x8015BA60). No function references two runs and the
 *    ranges are strictly monotonic and non-overlapping, which fixes the
 *    object count over this text at three. The 24/25 seam therefore lies in
 *    (0x8014FE4C, 0x80150A64].
 *
 * 2. 16-ALIGNMENT. That window contains exactly four function starts --
 *    0x8014FE88 (8 mod 16), 0x80150110 (0), 0x80150168 (8), 0x8015092C
 *    (12) -- and object starts in this ROM are 16-byte aligned without
 *    exception, 16 for 16 across every record-confirmed seam. So
 *    0x80150110 is the only candidate the window admits, and the three
 *    alternatives are excluded rather than merely outscored.
 *
 * 3. REFERENCE CLOSURE, which is what makes func_8014FE88 this object's
 *    function rather than the next object's first. D_8028F780 and
 *    D_8028F814 are referenced by func_8014F400, func_8014F510 and
 *    func_8014FE88 and by NOTHING at or above 0x80150110; putting the seam
 *    at 0x8014FE88 splits a two-global cluster that only these three
 *    functions touch. Evaluated over every global referenced in
 *    [0x8014F400, 0x80155B90), the straddle count is 5 at 0x8014FE88 and
 *    3 at 0x80150110, and the three that remain are cross-file plumbing
 *    that straddles every candidate in the window: D_8025D578 (the shared
 *    error-message buffer TU_MAP already identifies as a genuine cross-file
 *    global), D_802846F8, and D_B02607C0, which is a cart-domain hardware
 *    address and not an object-owned global at all. 0x80150110 is the
 *    closure minimum.
 *
 * WHY 0x8014F510 WAS ALSO SPURIOUS: run 24's literals are referenced only
 * from func_8014F510 and func_8014FCF8 (instructions 0x8014F550..0x8014FE4C),
 * so func_8014F400 -- which references no rodata at all -- can only belong
 * to run 24's object, and D_8028F780/D_8028F814 tie it to func_8014F510
 * directly. The two seams came from tools/split_tu.py partitioning on
 * rodata blocks, which is not the same partition as the rcsid runs.
 *
 * OPT LEVEL: -O0, measured for this object. All four functions begin
 * `addu $fp,$sp,$zero` (0x03A0F021, SN cc1's -O0 frame setup) at
 * 0x8014F408, 0x8014F51C, 0x8014FD04 and 0x8014FE90 and spill their
 * arguments to the frame pointer. Note this does NOT discriminate the
 * 24/25 seam: run 25's object is -O0 too, 15 frames for 15 functions. The
 * opt-level oracle is silent here and the three mechanisms above are what
 * settle it. (It is decisive one seam higher up, at 0x80155B90.)
 *
 * RODATA: run 24 is ROM 0x7600..0x7890; the declared subsegment
 * `[0x7818, .rodata, code_8014F510]` is the part of it the jump table and
 * the texture-error string need and is renamed with this file. It remains a
 * partial claim -- run 24's literals begin at 0x7624, not 0x7818 -- and is
 * left that way because widening it buys no byte and no unblocked function.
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


typedef struct {
    /* 0x0 */ u8 *unk00;
    /* 0x4 */ s32 unk04;
    /* 0x8 */ s32 unk08;
} Unk8028F7D8_8014F510;

typedef struct {
    /* 0x00 */ s32   unk00;
    /* 0x04 */ s16   unk04;
    /* 0x06 */ s16   unk06;
    /* 0x08 */ s32   unk08;
    /* 0x0C */ s32   unk0C;
    /* 0x10 */ s32   unk10;
    /* 0x14 */ s32   unk14;
    /* 0x18 */ s32   unk18;
    /* 0x1C */ void *unk1C;
    /* 0x20 */ u8   *unk20;
    /* 0x24 */ u8    unk24[4];
} Node_8014F510;

extern s32 D_800DD030[];
extern u8 D_80106624[];
extern u8 D_80106634[];
extern u8 D_80106648[];
extern u8 D_8010665C[];
extern u8 D_80106670[];
extern u8 D_80106680[];
extern u8 D_80106690[];
extern u8 D_801066A0[];
extern u8 D_801066B0[];
extern u8 D_801066C4[];
extern u8 D_801066D8[];
extern u8 D_801066EC[];
extern u8 D_80106700[];
extern u8 D_80106714[];
extern u8 D_8010672C[];
extern u8 D_80106740[];
extern u8 D_80106750[];
extern u8 D_80106764[];
extern u8 D_80106778[];
extern u8 D_80106790[];
extern u8 D_801067A4[];
extern u8 D_801067AC[];
extern u8 D_801067CC[];
extern u8 D_801067EC[];
extern u8 D_B00F6780[];
extern u8 D_B0115240[];
extern u8 D_B01266C0[];
extern u8 D_B01373C0[];
extern u8 D_B0143B00[];
extern u8 D_B0157A80[];
extern u8 D_B016BEC0[];
extern u8 D_B0180F00[];
extern u8 D_B018F800[];
extern u8 D_B01B0AC0[];
extern u8 D_B01E5F40[];
extern u8 D_B01EA940[];
extern u8 D_B0206500[];
extern u8 D_B023AB40[];
extern u8 D_B024DEC0[];
extern u8 D_B0250880[];
extern u8 D_B0251FC0[];
extern u8 D_B0253C00[];
extern u8 D_B0255740[];
extern u8 D_B025EFC0[];
extern void func_80139D94(void *arg0);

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




















void func_8014FCF8(void **out, s32 key, s32 verbose);
void func_8014FE88(void);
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


/* Forward declarations for functions defined in this file,
 * generated from the definitions so they cannot drift. */
void func_8014F400(void);
void func_8014F510(s32 arg0);
void func_8014FCF8(void **out, s32 key, s32 verbose);
void func_8014FE88(void);


void func_8014F400(void) {
    s32 i;

    for (i = 0; i < 5; i++) {
        D_8028F7D8[i].unk04 = 0;
        D_8028F7D8[i].unk00 = 0;
        D_8028F7D8[i].unk08 = 0;
    }
    D_8028F814 = 0;
    for (i = 0; i < 20; i++) {
        D_8028F780[i] = 0;
    }
}


void func_8014F510(s32 arg0) {
    s32 *sp10;
    u8 *sp14;
    u8 *sp18;
    s32 sp1C;
    s16 sp20;
    s16 sp22;
    Node_8014F510 *sp24;
    u8 *sp28;

    sp20 = -1;
    sp22 = 0;
    switch (arg0) {
    case 18:
        sp14 = D_B025EFC0;
        sp18 = D_B02607C0;
        sprintf(D_802846F8, D_80106624);
        break;
    case 15:
        sp14 = D_B0250880;
        sp18 = D_B0251FC0;
        sprintf(D_802846F8, D_80106634);
        break;
    case 16:
        sp14 = D_B0251FC0;
        sp18 = D_B0253C00;
        sprintf(D_802846F8, D_80106648);
        break;
    case 17:
        sp14 = D_B0253C00;
        sp18 = D_B0255740;
        sprintf(D_802846F8, D_8010665C);
        break;
    case 10:
        sp14 = D_B01E5F40;
        sp18 = D_B01EA940;
        sprintf(D_802846F8, D_80106670);
        sp20 = 0;
        break;
    case 9:
        sp14 = D_B018F800;
        sp18 = D_B01B0AC0;
        sprintf(D_802846F8, D_80106680);
        break;
    case 11:
        sp14 = D_B01EA940;
        sp18 = D_B0206500;
        sprintf(D_802846F8, D_80106690);
        break;
    case 0:
        sp14 = D_B00F6780;
        sp18 = D_B0115240;
        sprintf(D_802846F8, D_801066A0);
        break;
    case 1:
        sp14 = D_B01B0AC0;
        sp18 = D_B01E5F40;
        sprintf(D_802846F8, D_801066B0);
        break;
    case 14:
        sp14 = D_B0206500;
        sp18 = D_B023AB40;
        sprintf(D_802846F8, D_801066B0);
        break;
    case 2:
        sp14 = D_B0115240;
        sp18 = D_B01266C0;
        sprintf(D_802846F8, D_801066C4);
        break;
    case 3:
        sp14 = D_B01266C0;
        sp18 = D_B01373C0;
        sprintf(D_802846F8, D_801066D8);
        break;
    case 4:
        sp14 = D_B01373C0;
        sp18 = D_B0143B00;
        sprintf(D_802846F8, D_801066EC);
        break;
    case 6:
        sp14 = D_B0143B00;
        sp18 = D_B0157A80;
        sprintf(D_802846F8, D_80106700);
        break;
    case 7:
        sp14 = D_B0157A80;
        sp18 = D_B016BEC0;
        sprintf(D_802846F8, D_80106714);
        break;
    case 8:
        sp14 = D_B016BEC0;
        sp18 = D_B0180F00;
        sprintf(D_802846F8, D_8010672C);
        break;
    case 5:
        sp14 = D_B0180F00;
        sp18 = D_B018F800;
        sprintf(D_802846F8, D_80106740);
        break;
    case 12:
        sp14 = D_B023AB40;
        sp18 = D_B024DEC0;
        sprintf(D_802846F8, D_80106750);
        break;
    case 13:
        sp14 = D_B024DEC0;
        sp18 = D_B0250880;
        sprintf(D_802846F8, D_80106764);
        break;
    default:
        func_80139D70(sprintf(D_8025D578, D_80106778));
        func_80139D94(D_80106790);
        break;
    }
    sp1C = sp18 - sp14;
    if (arg0 != 10) {
        sp10 = (s32 *)func_8013FCDC(func_80141C2C(sp14, sp18), 0, D_801067A4);
    } else {
        sp10 = D_800DD030;
    }
    func_80141DD8((s32)sp10, sp14, sp18);
    if (sp10 != 0) {
        func_80139D70(sprintf(D_8025D578, D_801067AC, D_802846F8, sp1C));
    } else {
        func_80139D70(sprintf(D_8025D578, D_801067CC, D_802846F8));
        return;
    }
    if (arg0 != 10) {
        while (D_8028F7D8[++sp20].unk04 != 0) {
        }
        if (sp20 >= 5) {
            func_80139D70(sprintf(D_8025D578, D_801067EC));
            return;
        }
    }
    D_8028F7D8[sp20].unk04 = (s32)sp10;
    D_8028F7D8[sp20].unk08 = *sp10;
    sp10 = sp10 + 1;
    D_8028F7D8[sp20].unk00 = (u8 *)sp10;
    sp28 = D_8028F7D8[sp20].unk00;
    sp22 = 0;
    while (sp22 < D_8028F7D8[sp20].unk08) {
        sp24 = (Node_8014F510 *)sp28;
        sp24->unk1C = (u8 *)sp24 + 0x24;
        if (sp24->unk20 != 0) {
            sp24->unk20 = sp24->unk20 + (s32)sp24;
        }
        sp28 = sp28 + sp24->unk14;
        if (sp24->unk06 & 4) {
            D_8028F780[D_8028F814++] = (s32)sp24;
        }
        sp22++;
    }
}




void func_8014FCF8(void **out, s32 key, s32 verbose) {
    s32 i;
    s32 j;
    Node *e;
    u8 *p;

    for (i = 4; i >= 0; i--) {
        if (D_8028F7D8[i].unk04 != 0) {
            p = D_8028F7D8[i].unk00;
            for (j = 0; j < D_8028F7D8[i].unk08; j++) {
                e = (Node *)p;
                if (e->unk00 == key) {
                    *out = e;
                    return;
                }
                p = p + e->unk14;
            }
        }
    }
    *out = NULL;
    if (verbose != 0) {
        func_80139D70(sprintf(
            D_8025D578,
            /* The bytes after the NUL are this file's rodata tail: the ROM has
             * them immediately after the string with no padding, so they must
             * belong to the same object. printf stops at the NUL. */
            (void *)"Whoops, texture '%X' not found!\n"
                    "\000\020\013\000\003\000\156\020\000\000\000",
            key));
    }
    return;
}


void func_8014FE88(void) {
    s32 i;
    s32 j;
    Obj_8014FE88 *p;
    u16 *q;
    u16 t;

    for (i = 0; i < D_8028F814; i++) {
        p = D_8028F780[i];
        q = p->unk20;
        p->unkA = p->unkA + abs(p->unk8);
        while (p->unkA >= 0x40) {
            if (p->unk8 > 0) {
                t = q[p->unk4];
                for (j = p->unk4; j < p->unk5; j++) {
                    q[j] = q[j + 1];
                }
                q[p->unk5] = t;
                p->unkA = p->unkA - 0x40;
            } else {
                t = q[p->unk5];
                for (j = p->unk5; p->unk4 < j; j--) {
                    q[j] = q[j - 1];
                }
                q[p->unk4] = t;
                p->unkA = p->unkA - 0x40;
            }
        }
    }
}
