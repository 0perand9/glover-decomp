#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"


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

typedef struct Geom { u8 pad00[0x4]; char name[0x10]; MeshInfo *unk14; } Geom;

typedef struct Holder_80182EB4 { u8 pad00[0xC]; Geom *unk0C; } Holder_80182EB4;

typedef struct PolyInfo { f32 unk00; f32 unk04; u8 pad08[0x6C]; u8 unk74; u8 pad75[3]; } PolyInfo;

typedef struct Actor_80182EB4 { u8 pad000[0x148]; Holder_80182EB4 *unk148; u8 pad14C[0x14]; PolyInfo *unk160; } Actor_80182EB4;


typedef struct PathPoint {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
    /* 0x0C */ u16 unk0C;
    /* 0x0E */ u8 pad0E[2];
    /* 0x10 */ s32 unk10;
    /* 0x14 */ u16 unk14;
    /* 0x16 */ u16 unk16;
} PathPoint;

typedef struct Path {
    /* 0x00 */ PathPoint *points[20];
    /* 0x50 */ s16 unk50;
    /* 0x52 */ u8 pad52[2];
    /* 0x54 */ u8 unk54;
    /* 0x55 */ u8 numPoints;
    /* 0x56 */ u8 unk56;
    /* 0x57 */ u8 unk57;
    /* 0x58 */ s32 unk58;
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

typedef struct Actor_80182F0C {
    /* 0x000 */ struct Actor_80182F0C *next;
    /* 0x004 */ u8 pad004[0x1C];
    /* 0x020 */ s16 unk20;
    /* 0x022 */ u8 pad022[0x3];
    /* 0x025 */ u8 unk25;
    /* 0x026 */ u8 pad026[0x2];
    /* 0x028 */ s32 unk28;
    /* 0x02C */ u8 pad02C[0x4];
    /* 0x030 */ f32 unk30;
    /* 0x034 */ Vec3f unk34;
    /* 0x040 */ u8 pad040[0x5C];
    /* 0x09C */ Vec4f unk9C;
    /* 0x0AC */ u8 pad0AC[0x10];
    /* 0x0BC */ Vec3f unkBC;
    /* 0x0C8 */ Holder_80182EB4 *unkC8;
    /* 0x0CC */ u8 pad0CC[0x14];
    /* 0x0E0 */ PolyInfo *unkE0;
} Actor_80182F0C;

typedef struct Mesh {
    /* 0x00 */ u8 pad00[0x14];
    /* 0x14 */ s16 *unk14;
    /* 0x18 */ u8 pad18[0x1A];
    /* 0x32 */ u16 unk32;   /* func_80186420 ops 0xB3: "|= 0x20" (lhu/ori/sh 0x32) */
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
    /* 0x00 */ f32   unk00;
    /* 0x04 */ Axes4 unk04;
    /* 0x08 */ s16   unk08;
    /* 0x0A */ u16   unk0A;
    /* 0x0C */ u8    unk0C;
    /* 0x0D */ u8    unk0D;
    /* 0x0E */ u8    unk0E[2];
    /* 0x10 */ u16   unk10;
    /* 0x12 */ u8    unk12[2];
    /* 0x14 */ f32   unk14;
    /* 0x18 */ f32   unk18;
    /* 0x1C */ f32   unk1C;
    /* 0x20 */ f32   unk20;
    /* 0x24 */ f32   unk24;
    /* 0x28 */ f32   unk28;
    /* 0x2C */ f32   unk2C;
    /* 0x30 */ f32   unk30;
    /* 0x34 */ f32   unk34;
    /* 0x38 */ f32   unk38[3];
    /* 0x44 */ f32   unk44[3];
    /* 0x50 */ f32   unk50[3];
    /* 0x5C */ f32   unk5C[3];
    /* 0x68 */ u8    unk68[4];
    /* 0x6C */ f32   unk6C;
    /* 0x70 */ f32   unk70;
    /* 0x74 */ f32   unk74;
    /* 0x78 */ s32   unk78;
    /* 0x7C */ s32   unk7C;
    /* 0x80 */ s32   unk80;
    /* 0x84 */ u16   unk84;
    /* 0x86 */ u16   unk86;
    /* 0x88 */ u8    unk88[8];
    /* 0x90 */ s32   unk90;
    /* 0x94 */ u16   unk94;
    /* 0x96 */ u16   unk96;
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

/* The motion-blur trail func_801877C0 hangs off a platform. Only the two
 * fields it touches are named; the rest is the 0x580 bytes the allocation
 * asks for. */
typedef struct Blur {
    /* 0x000 */ u8  unk000[0x577];
    /* 0x577 */ u8  unk577;
    /* 0x578 */ f32 unk578;
    /* 0x57C */ u8  unk57C[4];
} Blur;

/* Per-behaviour records func_80186420 allocates and hangs off a Plat
 * (the strings are the func_8013FCDC allocation tags it passes: "Plat_Cat",
 * "Plat_Fan"/"Plat_Magnet", "Plat_Rest", "Plat_Crumb", "Plat_Push",
 * "Plat_Conf"; sizes match the 0x24/0x20/0x20/0x34/8/0x18 it asks for).
 * They are defined here, ahead of Plat, because Plat's 0x3C..0x54 members
 * point at them -- typedef names must be complete-or-declared before use.
 * Only the members func_80186420 touches are named. */
typedef struct Cat {
    /* 0x00 */ f32 unk00[3];
    /* 0x0C */ f32 unk0C;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ s16 unk14;
    /* 0x16 */ u8  pad16[6];
    /* 0x1C */ f32 unk1C;
    /* 0x20 */ u16 unk20;
    /* 0x22 */ u8  pad22[2];
} Cat;

typedef struct Fan {
    /* 0x00 */ f32 unk00[3];
    /* 0x0C */ s16 unk0C;
    /* 0x0E */ u8  pad0E[2];
    /* 0x10 */ f32 unk10;
    /* 0x14 */ f32 unk14;
    /* 0x18 */ f32 unk18;
    /* 0x1C */ f32 unk1C;
} Fan;

typedef struct Rest {
    /* 0x00 */ u8    pad00[2];
    /* 0x02 */ s16   unk02;
    /* 0x04 */ Vec3f unk04;
    /* 0x10 */ u8    pad10[4];
    /* 0x14 */ s16   unk14;
    /* 0x16 */ u8    pad16;
    /* 0x17 */ u8    unk17;
    /* 0x18 */ f32   unk18;
    /* 0x1C */ f32   unk1C;
} Rest;

typedef struct Crumb {
    /* 0x00 */ u8    pad00[2];
    /* 0x02 */ u16   unk02;
    /* 0x04 */ u16   unk04;
    /* 0x06 */ u8    pad06[2];
    /* 0x08 */ f32   unk08;
    /* 0x0C */ Vec3f unk0C;
    /* 0x18 */ u8    pad18[4];
    /* 0x1C */ s32   unk1C;
    /* 0x20 */ u8    pad20[4];
    /* 0x24 */ s32   unk24;
    /* 0x28 */ u16   unk28;
    /* 0x2A */ u16   unk2A;
    /* 0x2C */ u8    pad2C[8];
} Crumb;

typedef struct Push {
    /* 0x00 */ u8  unk00;
    /* 0x01 */ u8  unk01;
    /* 0x02 */ u8  unk02;
    /* 0x03 */ u8  pad03;
    /* 0x04 */ f32 unk04;
} Push;

typedef struct Conf {
    /* 0x00 */ f32 unk00[3];
    /* 0x0C */ f32 unk0C[3];
} Conf;

/* Tele points back at a Plat, so it is defined after Plat; Plat only needs
 * the incomplete tag for its 0x4C pointer. */
struct Tele;

typedef struct Plat {
    /* 0x000 */ struct Plat *unk00;
    /* 0x004 */ u8       pad04[0x8];
    /* 0x00C */ f32      unk0C;
    /* 0x010 */ u8       unk10[0x4];
    /* 0x014 */ s32      unk14;
    /* 0x018 */ s32      unk18;     /* func_80186420 op 0xA8 */
    /* 0x01C */ f32      unk1C;     /* func_80186420 op 0x5B */
    /* 0x020 */ struct Plat *unk20;
    /* 0x024 */ u8       unk24[0x4];
    /* 0x028 */ Orbit   *unk28;
    /* 0x02C */ Orbit98 *unk2C;
    /* 0x030 */ s32      unk30;
    /* 0x034 */ Rec40   *unk34;
    /* 0x038 */ Owner   *unk38;
    /* 0x03C */ Crumb   *unk3C;     /* "Plat_Crumb", op 0x67 */
    /* 0x040 */ Push    *unk40;     /* "Plat_Push",  op 0x5B */
    /* 0x044 */ Conf    *unk44;     /* "Plat_Conf",  op 0x72 */
    /* 0x048 */ Fan     *unk48;     /* "Plat_Fan"/"Plat_Magnet", ops 0x8A/0x8B */
    /* 0x04C */ struct Tele *unk4C; /* "Plat_Tele",  op 0x89 */
    /* 0x050 */ Cat     *unk50;     /* "Plat_Cat",   op 0x69 */
    /* 0x054 */ Rest    *unk54;     /* "Plat_Rest",  op 0x63 */
    /* 0x058 */ Blur    *unk58;
    /* 0x05C */ f32      unk5C[3];  /* ops 0x68/0x9E */
    /* 0x068 */ f32      unk68;     /* op 0x9E */
    /* 0x06C */ u8       pad6C[0x4];
    /* 0x070 */ f32      unk70;     /* op 0x6E */
    /* 0x074 */ u8       unk74;     /* op 0x6E flag bits 1/2/4 */
    /* 0x075 */ u8       unk75;
    /* 0x076 */ u8       unk76;
    /* 0x077 */ u8       pad77[0x9];
    /* 0x080 */ u8       unk80[0x20];
    /* 0x0A0 */ s16      unkA0;
    /* 0x0A2 */ u8       padA2;
    /* 0x0A3 */ u8       unkA3;     /* op 0xB4 */
    /* 0x0A4 */ u8       padA4[0x2];
    /* 0x0A6 */ s16      unkA6;     /* op 0xA8 */
    /* 0x0A8 */ s32      unkA8;
    /* 0x0AC */ u8       padAC[0x4];
    /* 0x0B0 */ f32      unkB0;
    /* 0x0B4 */ f32      unkB4[3];
    /* 0x0C0 */ u8       padC0[0x30];
    /* 0x0F0 */ f32      unkF0;
    /* 0x0F4 */ u8       padF4[0x28];
    /* 0x11C */ Vec4f    unk11C;
    /* 0x12C */ u8       pad12C[0x10];
    /* 0x13C */ f32      unk13C;
    /* 0x140 */ f32      unk140;
    /* 0x144 */ f32      unk144;
    /* 0x148 */ Model   *unk148;
    /* 0x14C */ u8       pad14C[0x14];
    /* 0x160 */ PolyInfo *unk160;
    /* 0x164 */ u8       pad164[0x1C];
} Plat;

/* "Plat_Tele" (0x18 bytes), func_80186420 op 0x89. */
typedef struct Tele {
    /* 0x00 */ f32   unk00[3];
    /* 0x0C */ s16   unk0C;
    /* 0x0E */ s16   unk0E;
    /* 0x10 */ u16   unk10;
    /* 0x12 */ u16   unk12;
    /* 0x14 */ Plat *unk14;
} Tele;

/* "Buzzer" (0x80 bytes) held in D_801EFD04, func_80186420 ops 0xB5/0xB6.
 * Same shape family as Vent (D_801EFCE8) but a different, larger record, so
 * it gets its own type rather than reusing Vent's offsets. */
typedef struct Buzzer {
    /* 0x00 */ u8    pad00[0x8];
    /* 0x08 */ Vec3f unk08;
    /* 0x14 */ Vec3f unk14;
    /* 0x20 */ Plat *unk20;
    /* 0x24 */ Plat *unk24;
    /* 0x28 */ u16   unk28;
    /* 0x2A */ u16   unk2A;
    /* 0x2C */ u8    unk2C;
    /* 0x2D */ u8    unk2D;
    /* 0x2E */ u8    unk2E;
    /* 0x2F */ u8    unk2F;
    /* 0x30 */ u8    unk30;
    /* 0x31 */ u8    unk31;
    /* 0x32 */ s16   unk32;
    /* 0x34 */ s16   unk34[6];
    /* 0x40 */ s16   unk40[6];
    /* 0x4C */ s16   unk4C;
    /* 0x4E */ u8    pad4E[2];
    /* 0x50 */ f32   unk50;
    /* 0x54 */ f32   unk54;
    /* 0x58 */ u8    unk58[0x1C];
    /* 0x74 */ Vec3f unk74;
} Buzzer;



typedef struct Cameo {
    /* 0x00 */ u8  pad00[0xC];
    /* 0x0C */ s32 count;
    /* 0x10 */ u8  *list[1];
} Cameo;

extern Cameo *D_801EFCEC;
extern void func_8012ACE4(Cameo *c);

extern char D_80109040[];
extern char D_8010904C[];
extern char D_80109080[];
extern char D_801090B8[];
extern Plat *func_8017DBA0(s16 arg0);
extern f32 func_801496C8(f32 a);
extern f32 func_801C4040(f32 a);
extern f32 func_801C6000(f32 a);
typedef struct Holder148 {
    /* 0x00 */ u8 pad00[0xC];
    /* 0x0C */ Geom *unk0C;
    /* 0x10 */ u8 pad10[0x8];
    /* 0x18 */ void *unk18;
} Holder148;

typedef struct Unk24 {
    /* 0x00 */ void *unk00;
    /* 0x04 */ Model *unk04;
    /* 0x08 */ s32 unk08;
    /* 0x0C */ u16 unk0C;
    /* 0x0E */ u16 unk0E;
} Unk24;

typedef struct Unk30 {
    /* 0x00 */ u8 pad00[0xC];
    /* 0x0C */ u8 unk0C[0xC];
    /* 0x18 */ u16 unk18;
    /* 0x1A */ s16 unk1A;
    /* 0x1C */ u16 unk1C;
    /* 0x1E */ u8 pad1E[0xA];
} Unk30;

typedef struct UnkFCF0 {
    /* 0x00 */ u8     pad00[0x23];
    /* 0x23 */ u8     unk23;      /* func_80186420 op 0xB4 */
    /* 0x24 */ u16    unk24;
    /* 0x26 */ u8     pad26[2];
    /* 0x28 */ s32    unk28;      /* func_80186420 op 0xB9 */
    /* 0x2C */ u8     pad2C[0x9C];
    /* 0xC8 */ Model *unkC8;      /* func_80186420 op 0xB3 */
} UnkFCF0;

typedef struct Actor_80188A5C {
    /* 0x000 */ u8 pad000[0x14];
    /* 0x014 */ s32 unk14;
    /* 0x018 */ u8 pad018[0xC];
    /* 0x024 */ Unk24 *unk24;
    /* 0x028 */ u8 pad028[0x8];
    /* 0x030 */ Unk30 *unk30;
    /* 0x034 */ u8 pad034[0x4];
    /* 0x038 */ Path *unk38;
    /* 0x03C */ u8 pad03C[0x30];
    /* 0x06C */ u8 unk6C[0x14];
    /* 0x080 */ u8 unk80[0x28];
    /* 0x0A8 */ s32 unkA8;
    /* 0x0AC */ u8 pad0AC[0x90];
    /* 0x13C */ u8 unk13C[0xC];
    /* 0x148 */ Holder148 *unk148;
    /* 0x14C */ u8 pad14C[0x10];
    /* 0x15C */ void *unk15C;
    /* 0x160 */ PolyInfo *unk160;
} Actor_80188A5C;

typedef struct Unk82 {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ u8 pad04[0x4];
    /* 0x08 */ Actor_80188A5C *unk08;
} Unk82;


typedef struct Spin {
    /* 0x00 */ u8  pad00[0x5];
    /* 0x05 */ u8  unk05;
    /* 0x06 */ u8  pad06[0x16];
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ u8  pad20[0x14];
    /* 0x34 */ f32 unk34;
    /* 0x38 */ u8  pad38[0x4];
    /* 0x3C */ f32 unk3C;
    /* 0x40 */ u8  pad40[0x20];
    /* 0x60 */ f32 unk60;
    /* 0x64 */ u8  pad64[0x4];
    /* 0x68 */ u8  unk68;
    /* 0x69 */ u8  unk69;
    /* 0x6A */ u8  unk6A;
    /* 0x6B */ u8  pad6B[0x1];
    /* 0x6C */ s32 unk6C;
    /* 0x70 */ u8  pad70[0x28];
} Spin;

typedef struct Actor_801884A4 {
    /* 0x000 */ u8 pad000[0x14];
    /* 0x014 */ s32 unk14;
    /* 0x018 */ u8 pad018[0x4];
    /* 0x01C */ s32 unk1C;
    /* 0x020 */ struct Actor_801884A4 *parent;
    /* 0x024 */ u8 pad024[0x8];
    /* 0x02C */ Spin *unk2C;
    /* 0x030 */ u8 pad030[0x8];
    /* 0x038 */ Path *unk38;
    /* 0x03C */ u8 pad03C[0x78];
    /* 0x0B4 */ Vec3f pos;
    /* 0x0C0 */ Vec3f prevPos;
    /* 0x0CC */ u8 pad0CC[0x24];
    /* 0x0F0 */ s32 unkF0;
    /* 0x0F4 */ u8 pad0F4[0x48];
    /* 0x13C */ Orbit orbit;
} Actor_801884A4;

extern void func_8013FBC0(void *ptr, s32 size);
extern char D_801090D0[];
extern char D_80109420[];
extern char D_80109454[];
extern f32 D_801EFCF4;

extern void func_80133900(void *arg0);
extern void func_80133998(void *arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
extern void func_80141720(PolyInfo **arg0);
extern void func_8017CF00(Actor_80188A5C *arg0);
extern void func_801B922C(void *arg0);
extern void func_8018E610(Unk82 *arg0);
typedef struct Vent {
    /* 0x00 */ u8    pad00[0x8];
    /* 0x08 */ s16   unk08;
    /* 0x0A */ s16   unk0A;
    /* 0x0C */ u8    unk0C;
    /* 0x0D */ u8    unk0D;
    /* 0x0E */ u8    unk0E;
    /* 0x0F */ u8    unk0F;
    /* 0x10 */ u16   unk10[6];
    /* 0x1C */ s16   unk1C[6];
    /* 0x28 */ u16   unk28;
    /* 0x2A */ u8    pad2A[0x2];
    /* 0x2C */ Vec3f unk2C;
    /* 0x38 */ Vec3f unk38;
    /* 0x44 */ Plat *unk44;
    /* 0x48 */ u8    unk48[0x1C];
    /* 0x64 */ Vec3f unk64;
} Vent;

/* D_80297C10: the level-parse platform counter, a plain s16 scalar.
 * WHY scalar (it was u8[] with a "*(s16 *)" cast): func_80186420 op 0x63
 * pre-increments it, and the ROM (0x80186F0C..) does
 *     lhu v0,%lo(D)(v0) ; addiu v0,1 ; lui at ; sh v0,%lo(D)(at)
 * -- two independent %hi/%lo address formations. "++*(s16 *)D_80297C10"
 * makes cc1 save the cast pointer once (addiu v0,v0,%lo(D)) and go through
 * it, which is a different instruction sequence (measured: mismatch from
 * 0x80186F0C). Only an lvalue that IS the variable gives the ROM shape.
 * The other two users keep their exact codegen:
 *  - func_80182090's "*(s16 *)D_80297C10 = 0" becomes "D_80297C10 = 0":
 *    a constant-address s16 store either way (one sh).
 *  - func_80188A5C's byte address "&D_80297C10[8]" becomes
 *    "(u8 *)&D_80297C10 + 8": the same symbol+8 address constant (it is the
 *    model-name buffer the TU also knows as D_80297C18).
 * Whole object re-measured: every byte outside func_80186420 identical. */
extern s16 D_80297C10;
extern s16 D_801EFD44;
extern Vent *D_801EFCE8;
extern UnkFCF0 *D_801EFCF0;
extern u8 D_80109488[];
extern u8 D_80109494[];
extern u8 D_801094A0[];
extern u8 D_801094A8[];
extern u8 D_801094DC[];

extern void func_8015C840(Actor *actor);
extern void *func_8013FCDC(s32 size, s32 arg1, void *name);
extern s32 sprintf(void *buf, void *fmt, ...);
extern void func_80139D70(s32 arg0);
extern u8 D_8025D578[];
extern s32 D_802904D0;
extern char D_80108D34[];
extern char D_80108D40[];
extern char D_80108D4C[];
extern char D_80108D8C[];
extern void func_8017D21C(Actor_8018315C *actor, f32 arg1);
extern void *memcpy(void *dst, void *src, s32 n);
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
extern void  func_8013FBC0(void *ptr, s32 size);
extern f32   func_801494CC(f32 arg0, f32 arg1);
extern void  func_8014915C(Vec3f *dst, Vec3f *src, f32 arg2, s32 arg3);
extern void  func_801BAF8C(Blur *blur);
extern void  func_801BA644(Blur *blur, Vec3f *arg1, Vec3f *arg2, s32 arg3, s32 arg4, s32 arg5, s32 arg6);
extern char  D_801090D0[];








/* Forward declarations for functions defined in this file,
 * generated from the definitions so they cannot drift. */
void func_80182EB4(Actor_80182EB4 *actor, u8 arg1);
void func_80182F0C(Actor_80182F0C *actor, u8 arg1);
void func_80182F64(Platform *plat, f32 x, f32 y, f32 z, s32 arg4);
void func_8018315C(Actor_8018315C *actor, Vec3f *pos, f32 arg2);
void func_801831FC(void *dst, u8 **pp, s32 n);
void func_80183240(Actor_80183240 *actor, s32 arg1, f32 x, f32 y, f32 z, s32 arg5);
s32 func_80183340(s16 arg0, u8 **pp);
void func_80182090(s32 arg0);
s32 func_801852EC(s16 arg0, u8 **arg1, Plat *arg2);
s32 func_80187444(s16 arg0, u8 **arg1, Plat *arg2);
s32 func_801877C0(s16 arg0, u8 **arg1, Plat *arg2);
s32 func_801884A4(s16 arg0, u8 **argPtr, Actor_801884A4 *actor);
s32 func_80188A5C(s16 arg0, u8 **arg1, Actor_80188A5C *arg2);

typedef struct Node2 {
    /* 0x00 */ struct Node2 *prev;
    /* 0x04 */ struct Node2 *next;
    /* 0x08 */ u8  pad08[0x5];
    /* 0x0D */ s8  unk0D;
    /* 0x0E */ u8  pad0E[0x16];
    /* 0x24 */ Vec3f unk24;
    /* 0x30 */ u8  pad30[0x20];
    /* 0x50 */ f32 unk50;
    /* 0x54 */ u8  unk54[0x24];
} Node2;

typedef struct Group {
    /* 0x000 */ struct Group *prev;
    /* 0x004 */ struct Group *next;
    /* 0x008 */ struct Node2 *unk08;
    /* 0x00C */ struct Node2 *unk0C;
    /* 0x010 */ u8  pad010[0xA8];
    /* 0x0B8 */ s32 unkB8;
    /* 0x0BC */ u8  pad0BC[0x4];
    /* 0x0C0 */ Vec3f unkC0;
    /* 0x0CC */ f32 unkCC;
} Group;

typedef struct Shadow {
    /* 0x00 */ struct Shadow *next;
    /* 0x04 */ u8 pad04[0x44];
    /* 0x48 */ Vec3f unk48;
    /* 0x54 */ u8 pad54[0x8C];
    /* 0xE0 */ PolyInfo *unkE0;
} Shadow;

typedef struct Decal {
    /* 0x00 */ struct Decal *next;
    /* 0x04 */ u8 pad04[0x4];
    /* 0x08 */ Vec3f unk08;
    /* 0x14 */ u8 pad14[0xC];
    /* 0x20 */ f32 unk20;
    /* 0x24 */ Vec3f unk24;
} Decal;

typedef struct Unk300 {
    /* 0x000 */ u8  pad000[0x27C];
    /* 0x27C */ s32 unk27C;
    /* 0x280 */ u8  pad280[0x10];
    /* 0x290 */ f32 unk290[6];
    /* 0x2A8 */ u8  pad2A8[0x58];
} Unk300;

typedef struct Unk12 {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ u8  pad04[0x8];
} Unk12;

extern s16    D_80297C12;
extern s16    D_80297C22;
extern s32    D_801EFCFC;
extern s32    D_801EFDD0;
extern s32    D_802900F0;
extern s32    D_801F19BC;
extern s32    D_801F19B8;
extern s32    D_801EFD00;
extern s32    D_801EFCF8;
extern s32    D_8029F9A4;
extern Vec3f  D_8029F9AC;
extern Vec3f  D_801EFCCC;
extern Vec3f  D_801EFCD8;
extern u8     D_80290430[];
/*
 * D_801E7530: the byte block at 0x801E7530..; 0x801E7531 and 0x801E7534 are read as
 * D_801E7530[1] / D_801E7530[4].  WHY: the lb of 0x801E7531 must stay BELOW
 * "sw \,4(\)" (arg2->unk54->unk04.x = 0).  gcc 2.7 sched.c true_dependence
 * exempts (store mem/s, varying addr, non-QI) vs (load plain, fixed addr) -- clause 1.
 * An ARRAY_REF gives the load MEM_IN_STRUCT_P, so the exemption fails and the
 * dependence sw->lb is recorded.  The README already withdrew its objection to this
 * half: the array spelling of D_801E7530 is make-verify-neutral for the existing
 * matched readers, and func_801835F4 needs the same array form independently.
 * Declared s8 to agree with the TU's existing "extern s8 D_801E7530;" (readers at
 * src/code_80182090.c:677/807 compare "== 0xD", which needs lb). Those two readers
 * (func_80182090) now read D_801E7530[0] (README: measured make-verify-
 * neutral, sha1 270be17b...).
 * Here the "< 8" test is an UNSIGNED compare in the ROM (ROM 0x80186F34: lbu + sltiu 8),
 * hence the (u8) cast; the "== 0x29" test needs the sign-extended lb, hence no cast (ROM 0x80187060: lb).
 */
extern s8     D_801E7530[];
extern s32    D_801F0198;
extern s32    D_80299398;
extern Unk300 D_802993E8[];
extern Unk300 D_802996E8[];
extern Unk12  D_801EFDE4[];
extern Actor_80182F0C D_8026A148;
extern Plat   D_802904D4;
extern Shadow D_80299290;
extern Group  D_802993A0;
extern Decal  D_802AA918;

extern void *func_80152498(s32 arg0);
extern void  func_8018B3B8(void);
extern void  func_801B6370(void);
/* Declared here rather than from <string.h>, and deliberately without
 * const/size_t: at -O2 this cc1 expands a standard-prototype memcpy()/
 * strlen() inline (lwl/lwr + swl/swr for a constant size), and the ROM
 * calls libc/string.c's out-of-line copy at 0x801D211C instead. A
 * prototype that conflicts with the builtin is what keeps the call. */
extern s32   strlen(u8 *s);
extern void  func_801785E0(void *arg0, s32 arg1, s32 arg2, void *arg3, s32 arg4);
extern void  func_801B9164(Vent *vent);
extern void  func_80179ECC(Plat *plat);
extern s32   func_80139CA0(char *name);
extern void  func_80191640(s16 arg0, f32 x, f32 y, f32 z, s16 arg4, f32 arg5);
extern void  func_80197794(Unk300 *arg0, s32 arg1, s32 arg2);
extern void  func_801975A8(u8 **pp);
extern void  func_8019764C(u8 **pp);
extern void  func_801976F0(u8 **pp);
extern f32   func_801570AC(MeshInfo *arg0, Vec3f *arg1, PolyInfo *arg2, Vec3f *arg3, Vec4f *arg4, s32 arg5);
extern void  func_801627AC(Actor_80182F0C *actor);
extern f32   func_8015B524(void *arg0, void *arg1, void *arg2, s32 arg3);
extern void  func_8018B44C(Group *g);
extern f32   func_80148E48(Vec3f *a, Vec3f *b);

extern s32 func_801835F4(s16 arg0, u8 **pp);
extern s32 func_80184814(s16 arg0, u8 **pp);
extern s32 func_80184FC0(s16 arg0, u8 **pp);
extern s32 func_80186420(s16 arg0, u8 **pp, Plat *plat);
extern s32 func_801857D4(s16 arg0, u8 **pp);

/* Globals and callees only func_80186420 (so far) uses from this file. */
extern Buzzer *D_801EFD04;
extern s16     D_801EAB24;
extern u8      D_801EAA55[];
extern Vec3f   D_8028F914;
extern void    func_80178704(void *arg0);
extern void    func_801B87E8(Buzzer *arg0);
extern void    func_801490AC(f32 *arg0, f32 *arg1, f32 arg2);
/*
 * D_802900E0 ("current Plat_Rest platform") MUST be MEM_IN_STRUCT_P: a member of an
 * aggregate (or, equivalently for codegen, an array element -- Plat *D_802900E0[]
 * with [0] also scores 1033/1033, file v_array.c).
 *
 * WHY THIS IS THE CORRECT SHAPE, not an aliasing trick -- three ROM sites in three
 * TUs, each discriminating, each reproduced with cc1-sn0001 -O2 -G0 on a minimal
 * probe of the ROM block (probes: ws/probe_8012643C.c, ws/probe_8017E49C.c):
 *
 *                                          plain   volatile  struct  array
 *   func_80186420 (this; code_80182090)      X        X        OK      OK
 *     ROM: sw s1,D ; lw v0,0x54(s1) ; sw zero,4(v0) ; lb ...
 *     plain/volatile: the store has no dependents (true_dependence clause 2
 *     exempts plain-fixed store vs mem/s-varying load) so it sinks below the lw/lb.
 *   func_8012643C @0x80127818 (code_8011C7F0)  X        OK       OK      OK
 *     ROM: lw a2,D_801F8454 ; sw a2,D ; lw v0,D ; lw v1,0x54(v0) ; li 0x41 ; sh 2(v1)
 *     i.e. "D = E; D->unk54->unk02 = 0x41;" with D RE-LOADED right after the store.
 *     plain: cse forwards the stored register (no reload) and the store sinks
 *     to the bottom of the block. Only volatile or /s gives store+reload.
 *   func_8017E49C @0x8017E730 (code_80179810)  X        X        OK      OK
 *     ROM: lw D ; D_8029030C = D->unkB4 (3 lw/3 sw) ; sh zero,2(s3) ;
 *          lw D ; lw 0x54 ; lwc1 0x1C   -- the 2nd load of D stays AFTER the stores.
 *     plain AND volatile: the 2nd "lw D" is independent of the struct stores
 *     (same clause-1 exemption) and is hoisted to the top of the block
 *     ("lw D; lw R; lw D; ..."). Only /s keeps it after the stores.
 *
 * So the ONLY declaration consistent with all three ROM sites is a MEM_IN_STRUCT_P
 * one; plain scalar fails all three and volatile fails two.  The README's
 * counter-arguments do not survive:
 *   - "nothing reaches 0x802900xx through a base register": at -G0 gcc NEVER uses a
 *     base register for a fixed-offset member of a global struct; it emits
 *     %hi/%lo(sym+off), which splat labels as D_802900E4 etc.  Absence of base-reg
 *     access is therefore what an aggregate predicts, not evidence against it.
 *   - "D_802900E4 is a float with its address taken / E8 is an int with its address
 *     taken": heterogeneous members whose addresses are taken individually are normal
 *     for a struct (&g.field). It only rules out a Plat* ARRAY spanning E0..EC.
 *   - "D_802900F0 is a matched plain scalar": a one-field struct (or a struct ending
 *     before 0xF0) does not touch F0.
 * The struct's true extent is NOT determined by the ROM evidence found here (the only
 * matched neighbour access, "D_802900E8 = 0;" in func_801ADFC8, sits alone in its block
 * after a call and cannot discriminate), so the minimal one-field form is used.
 */
typedef struct CurPlat { Plat *cur; } CurPlat;
extern CurPlat D_802900E0;

/* This object owns ROM 0x9BA0..0xA4F0 of .rodata (rcsid run 35), so every byte
 * of that run has to be emitted from this file in ascending rodata address
 * order. The run opens with the unreferenced "$Revision:" rcsid pair every
 * source file in this ROM emits, followed by 0x170 bytes of model-name strings
 * that nothing in .text points at either. Nothing references them, so splat
 * cannot place them by migration and only invents a symbol there while
 * creating a .c from scratch -- the pragma has to lead this file's rodata by
 * hand, and has to exist here before the split that generates the .s, or every
 * later literal in the run is emitted 0x194 bytes early. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_80182090/D_80108BA0.s")

void func_80182090(s32 arg0) {
    s16 sp18[2];
    u8 *p;
    s32 sp24;
    s16 sp28;
    f32 sp2C;
    f32 sp30;
    f32 sp34;
    f32 sp38;
    PolyInfo *sp3C;
    Plat *plat;
    Group *g;
    Group *nextG;
    Actor_80182F0C *actor;
    Actor_80182F0C *nextActor;
    Shadow *sh;
    Decal *dc;
    Node2 *n;
    s32 i;
    s16 op;
    f32 maxDist;
    s32 numPolys;

    D_80297C12 = 10000;
    D_80297C22 = 0;
    /* D_80297C10 is the s16 platform counter func_80186420 bumps (see its
     * declaration for why it is a scalar). */
    D_80297C10 = 0;
    D_801EFCFC = 0;
    D_801EFDD0 = 0;
    D_802900F0 = 0;
    D_801F19BC = 0;
    D_801F19B8 = 0;
    if (arg0 == 0x2A && D_801EFD00 >= 0x2A) {
        D_801EFD00 = arg0;
    }
    if (D_801EFD00 == arg0) {
        D_8029F9AC = D_801EFCD8;
        D_801EFCF8 = 0;
        D_801EFCFC = 0;
    } else if (D_801EFD00 != -1) {
        D_801EFCFC = 2;
        D_8029F9AC.x = 0.0f;
        D_8029F9AC.z = 0.0f;
        D_801EFCCC.x = 0.0f;
        D_801EFCCC.z = 0.0f;
        D_8029F9A4 = 0;
        D_801EFCF8 = 0;
        D_8029F9AC.y = -5000.0f;
        D_801EFCCC.y = -5000.0f;
    } else {
        D_801EFCF8 = 1;
    }
    if (arg0 == 9) {
        D_801EFD00 = -1;
        D_801EFCF8 = 1;
    }

    p = func_80152498(arg0);
    for (i = 0; i < 10; i++) {
        func_8013FBC0(&D_80290430[i * 0x10], 0x10);
    }
    func_8018B3B8();
    func_801B6370();
    if (p == NULL) {
        return;
    }
    sp3C = (PolyInfo *)p;
    p = p + 4;
    func_80139D70(sprintf(D_8025D578, "\nParsing landscape file %s\n", p));
    p += strlen(p) + 1;

    /* plat is only given a value by the platform opcodes (0x62/0x5D); the
     * handlers receive whatever it last held, and the script format
     * guarantees a platform comes before anything that needs one. The ROM
     * does the same: the register carrying plat is passed uninitialised on
     * the first iteration. */
    op = *(u16 *)p;
    while (op != 0x7D00) {
        p += 2;
        if (D_801E7530[0] == 0xD) {
            break;
        }
        if (!func_801835F4(op, &p) && !func_80183340(op, &p) && !func_80184814(op, &p) &&
            !func_80184FC0(op, &p) && !func_801852EC(op, &p, plat) &&
            !func_80186420(op, &p, plat) && !func_80187444(op, &p, plat) &&
            !func_801877C0(op, &p, plat) && !func_801884A4(op, &p, (Actor_801884A4 *)plat) &&
            !func_80188A5C(op, &p, (Actor_80188A5C *)plat) && !func_801857D4(op, &p)) {
        if (op == 0xA2) {
            D_801EFD44 = 0xA2;
            D_801EFCE8 = func_8013FCDC(0x70, 1, "Vent");
            func_801831FC(&D_801EFCE8->unk08, &p, 2);
            func_801831FC(&D_801EFCE8->unk0A, &p, 2);
            func_801831FC(sp18, &p, 2);
            if (sp18[0] != 0) {
                D_801EFCE8->unk44 = func_8017DBA0(sp18[0]);
            }
            func_801831FC(&D_801EFCE8->unk38, &p, 0xC);
            func_801831FC(&D_801EFCE8->unk2C, &p, 0xC);
            D_801EFCE8->unk0D = 1;
            switch (D_801EFCE8->unk08) {
            case 9:
                D_801EFCE8->unk0C = 0x18;
                break;
            case 0:
                D_801EFCE8->unk0C = 4;
                if (D_801EFCE8->unk44 != NULL) {
                    D_801EFCE8->unk64.x = D_801EFCE8->unk38.x + D_801EFCE8->unk44->unkB4[0];
                    D_801EFCE8->unk64.y = D_801EFCE8->unk38.y + D_801EFCE8->unk44->unkB4[1];
                    D_801EFCE8->unk64.z = D_801EFCE8->unk38.z + D_801EFCE8->unk44->unkB4[2];
                } else {
                    D_801EFCE8->unk64 = D_801EFCE8->unk38;
                }
                func_801785E0(D_801EFCE8->unk48, 0x24, 0x64, &D_801EFCE8->unk64, 0x64);
                break;
            case 1:
            case 2:
                D_801EFCE8->unk0C = 5;
                break;
            case 3:
                D_801EFCE8->unk0C = 0x11;
                break;
            case 4:
                D_801EFCE8->unk0C = 0x12;
                break;
            case 5:
                D_801EFCE8->unk0C = 0x13;
                break;
            case 6:
                D_801EFCE8->unk0C = 0x14;
                break;
            case 7:
                D_801EFCE8->unk0C = 0x15;
                break;
            case 10:
                D_801EFCE8->unk0C = 0xD;
                break;
            }
            func_801B9164(D_801EFCE8);
        } else if (op == 0xA3) {
            func_801831FC(&D_801EFCE8->unk10[D_801EFCE8->unk0F], &p, 2);
            func_801831FC(&D_801EFCE8->unk1C[D_801EFCE8->unk0F], &p, 2);
            if (D_801EFCE8->unk0F == 0) {
                if (D_801EFCE8->unk1C[0] == -1) {
                    D_801EFCE8->unk0E = 1;
                }
                D_801EFCE8->unk28 = D_801EFCE8->unk10[0];
            }
            D_801EFCE8->unk0F = D_801EFCE8->unk0F + 1;
        } else if (op == 0x62) {
            D_801EFCF4 = 0.0f;
            D_801EFD44 = 0x62;
            plat = func_8013FCDC(0x180, 1, "Platform");
            func_80179ECC(plat);
            func_80142700((Actor_80183240 *)plat->unk80, 0);
            func_801831FC(&sp24, &p, 4);
            func_801831FC(D_80297C18, &p, 8);
            func_80151FD0(&plat->unk148, sp24, D_80297C18, 1);
            if (sp24 == func_80139CA0("exitpost.ndo")) {
                plat->unkB0 = 20.0f;
                func_80142700((Actor_80183240 *)plat->unk80, 4);
                func_80133998(plat->unk80, 0, 1, 0, 0);
                plat->unk13C = plat->unk144 = 1.5f;
                plat->unk140 = 2.0f;
            }
            numPolys = plat->unk148->unk0C->unk14[0];
            plat->unk160 = func_8013FCDC(numPolys * 0x78, 1, "Plat_Plane");
            plat->unkA8 = 0x10004;
            plat->unkA0 = 0x3B;
            func_8015C840((Actor *)plat->unk80);
            plat->unk11C = D_801ED3D0;
            plat->unkF0 = 1.0f;
        } else if (op == 0x5D) {
            plat = func_8013FCDC(0x180, 1, "Platform");
            plat->unk11C = D_801ED3D0;
            func_80179ECC(plat);
            plat->unkA0 = 0x3B;
            plat->unk14 |= 0x80;
            func_80142700((Actor_80183240 *)plat->unk80, 0);
            plat->unkF0 = 1.0f;
        } else if (op == 0x83) {
            func_801831FC(&sp28, &p, 2);
            func_801831FC(sp18, &p, 2);
            func_801831FC(&sp2C, &p, 4);
            func_801831FC(&sp30, &p, 4);
            func_801831FC(&sp34, &p, 4);
            func_801831FC(&sp38, &p, 4);
            func_80191640(sp28, sp2C, sp30, sp34, sp18[0], sp38);
            D_802996E8[D_801F0198 - 1].unk290[3] = -1.0f;
            if (D_801EFDE4[sp28].unk00 & 0x40) {
                D_80299398 = D_80299398 + 1;
            }
        } else if (op == 0xA1) {
            func_801831FC(D_802993E8[D_801F0198].unk290, &p, 0x18);
        } else if (op == 0xBA) {
            D_802996E8[D_801F0198 - 1].unk27C |= 4;
        } else if (op == 0x84) {
            func_80197794(&D_802993E8[D_801F0198], 0, 0);
        } else if (op == 0x9A) {
            func_801975A8(&p);
        } else if (op == 0x9B) {
            func_8019764C(&p);
        } else if (op == 0x9C) {
            func_801976F0(&p);
        }
        }
        op = *(u16 *)p;
    }

    func_80141720(&sp3C);
    if (D_801E7530[0] == 0xD) {
        return;
    }

    for (actor = D_8026A148.next; actor != &D_8026A148; actor = nextActor) {
        nextActor = actor->next;
        if (actor->unk20 == 0x3C || actor->unk20 == 0x3E) {
            numPolys = actor->unkC8->unk0C->unk14->numPolys;
            if (numPolys > 0) {
                actor->unkE0 = func_8013FCDC(numPolys * 0x78, 1, "Obj_Planes");
                actor->unk30 = func_801570AC(actor->unkC8->unk0C->unk14, &actor->unk34,
                                             actor->unkE0, &actor->unkBC, &actor->unk9C,
                                             actor->unk20 == 0x3C && (actor->unk28 & 4) == 0);
                if (actor->unk20 == 0x3C) {
                    func_80182F0C(actor, actor->unk25);
                } else {
                    func_80141720(&actor->unkE0);
                }
            } else {
                func_80139D70(sprintf(D_8025D578, "WARNING - zero poly object %s\n\n",
                                            actor->unkC8->unk0C->name));
                func_801627AC(actor);
            }
        }
    }

    for (plat = D_802904D4.unk00; plat != &D_802904D4; plat = plat->unk00) {
        if (plat->unk14 & 0x20000) {
            plat->unk14 &= ~0x20000;
        } else if (plat->unk38 == 0 && plat->unk2C == 0 && plat->unk28 == 0 &&
                   plat->unk40 == 0 && plat->unk30 == 0 && plat->unk34 == 0 &&
                   plat->unk3C == 0 && plat->unk20 == 0) {
            plat->unk14 |= 0x20000;
        }
    }

    for (sh = D_80299290.next; sh != &D_80299290; sh = sh->next) {
        sh->unkE0->unk00 = func_8015B524(&sh->unk48, &sh->unkE0->unk04, &plat, 0);
    }

    for (g = D_802993A0.next; g != &D_802993A0; g = nextG) {
        nextG = g->next;
        if (g->unkB8 == 0) {
            func_8018B44C(g);
            func_80141720((PolyInfo **)&g);
        } else {
            g->unkC0.x = g->unkC0.y = g->unkC0.z = 0.0f;
            for (n = g->unk0C; n != (Node2 *)&g->unk08; n = n->next) {
                g->unkC0.x += n->unk24.x;
                g->unkC0.y += n->unk24.y;
                g->unkC0.z += n->unk24.z;
                if (n->unk0D != 0) {
                    n->unk50 = func_8015B524(&n->unk24, n->unk54, &plat, 0);
                }
            }
            g->unkC0.x = g->unkC0.x * (1.0f / g->unkB8);
            g->unkC0.y = g->unkC0.y * (1.0f / g->unkB8);
            g->unkC0.z = g->unkC0.z * (1.0f / g->unkB8);
            maxDist = 1.0f;
            for (n = g->unk0C; n != (Node2 *)&g->unk08; n = n->next) {
                f32 d = func_80148E48(&g->unkC0, &n->unk24);
                if (maxDist < d) {
                    maxDist = d;
                }
            }
            g->unkCC = maxDist + 30.0f;
        }
    }

    for (dc = D_802AA918.next; dc != &D_802AA918; dc = dc->next) {
        dc->unk20 = func_8015B524(&dc->unk08, &dc->unk24, &plat, 0);
    }
}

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
            func_80139D70(sprintf(D_8025D578, D_80108D4C, D_802904D0));
        }
    } else {
        func_80139D70(sprintf(D_8025D578, D_80108D8C, D_802904D0));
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

/* `inline` (non-static, so this out-of-line copy is still emitted at this
 * position for the callers ABOVE, which cannot inline a not-yet-defined
 * function): func_80184FC0 below calls it for every stream read, and only the
 * inlined expansion reproduces that function's ROM shape -- inlining passes
 * the destination as an EXPAND_SUM sum straight into $a0 instead of through a
 * cse-shareable pseudo (see the comment at func_80184FC0). */
inline void func_801831FC(void *dst, u8 **pp, s32 n) {
    memcpy(dst, *pp, n);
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

#pragma GLOBAL_ASM("asm/nonmatchings/code_80182090/D_80108D34.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80182090/D_80108D40.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80182090/D_80108D4C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80182090/D_80108D8C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80182090/D_80108DB8.s")

/* The case bodies come out in source order while the jump table is indexed by
 * case number, so the ROM's layout -- 0, 1, 5, 2, 3, 4, 6 -- is the order the
 * original wrote them in. */
s32 func_80183340(s16 arg0, u8 **pp) {
    u8 *inst;
    Cameo *c;

    if (arg0 == 0xAA) {
        D_801EFCEC = func_8013FCDC(0x60, 1, "Cameo");
        func_8012ACE4(D_801EFCEC);
        return 1;
    }
    if (arg0 != 0xAB) {
        return 0;
    }
    inst = func_8013FCDC(0x1C, 1, "CameoInst");
    memcpy(inst, *pp, 2);
    *pp = *pp + 2;
    switch (*(s16 *)inst) {
    case 0:
        memcpy(inst + 0xA, *pp, 2);
        *pp = *pp + 2;
        memcpy(inst + 0xC, *pp, 2);
        *pp = *pp + 2;
        memcpy(inst + 0xE, *pp, 2);
        *pp = *pp + 2;
        memcpy(inst + 0x18, *pp, 4);
        *pp = *pp + 4;
        break;
    case 1:
        memcpy(inst + 0xA, *pp, 2);
        *pp = *pp + 2;
        memcpy(inst + 0xC, *pp, 0xC);
        *pp = *pp + 0xC;
        break;
    case 5:
        memcpy(inst + 0xA, *pp, 2);
        *pp = *pp + 2;
        break;
    case 2:
        memcpy(inst + 0xA, *pp, 2);
        *pp = *pp + 2;
        memcpy(inst + 0xC, *pp, 0xC);
        *pp = *pp + 0xC;
        memcpy(inst + 0x18, *pp, 4);
        *pp = *pp + 4;
        break;
    case 3:
        memcpy(inst + 0xA, *pp, 2);
        *pp = *pp + 2;
        memcpy(inst + 0xC, *pp, 4);
        *pp = *pp + 4;
        break;
    case 4:
        memcpy(inst + 0xA, *pp, 2);
        *pp = *pp + 2;
        memcpy(inst + 0xC, *pp, 2);
        *pp = *pp + 2;
        memcpy(inst + 0xE, *pp, 2);
        *pp = *pp + 2;
        break;
    case 6:
        memcpy(inst + 0xC, *pp, 2);
        *pp = *pp + 2;
        memcpy(inst + 0xE, *pp, 2);
        *pp = *pp + 2;
        break;
    }
    memcpy(inst + 4, *pp, 2);
    *pp = *pp + 2;
    memcpy(inst + 6, *pp, 2);
    *pp = *pp + 2;
    c = D_801EFCEC;
    c->list[c->count] = inst;
    c->count = c->count + 1;
    return 1;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80182090/func_801835F4.s")

typedef struct CamCond {
    /* 0x00 */ f32 unk00[3];
    /* 0x0C */ f32 unk0C[3];
    /* 0x18 */ s32 unk18;
    /* 0x1C */ u8  pad1C[0x8];
} CamCond;

typedef struct Cond {
    /* 0x00 */ u8       pad00[0x8];
    /* 0x08 */ u8       unk08;
    /* 0x09 */ u8       unk09;
    /* 0x0A */ s16      unk0A;
    /* 0x0C */ CamCond *unk0C;
} Cond;

typedef struct CamAction {
    /* 0x00 */ f32 unk00[3];
    /* 0x0C */ s32 unk0C;
    /* 0x10 */ u8  pad10[0x8];
} CamAction;

typedef struct Action {
    /* 0x00 */ u8         pad00[0x8];
    /* 0x08 */ s16        unk08;
    /* 0x0A */ s16        unk0A;
    /* 0x0C */ s16        unk0C;
    /* 0x0E */ s16        unk0E;
    /* 0x10 */ f32        unk10;
    /* 0x14 */ s16        unk14;
    /* 0x16 */ s16        unk16;
    /* 0x18 */ s16        unk18;
    /* 0x1A */ s16        unk1A;
    /* 0x1C */ s16        unk1C;
    /* 0x1E */ s16        unk1E;
    /* 0x20 */ s32        unk20;
    /* 0x24 */ CamAction *unk24;
} Action;

typedef struct Puzzle {
    /* 0x00 */ u8  pad00[0x8];
    /* 0x08 */ s32 unk08;
    /* 0x0C */ u8  pad0C[0x10];
    /* 0x1C */ s16 unk1C;
    /* 0x1E */ s16 unk1E;
    /* 0x20 */ s32 unk20;
} Puzzle;

extern Puzzle *D_80297C00;
extern Action *D_80297C04;
extern Cond   *D_80297C08;


extern Puzzle *func_8018E738(void);
extern void    func_8018E660(Cond *cond, void *arg1);
extern void    func_8018E698(Action *action, void *arg1);
extern s32     func_801910AC(s16 arg0);
extern s32     func_80191024(s16 arg0);

s32 func_80184814(s16 arg0, u8 **arg1) {
    s16 sp10[12];
    s16 *hdr;
    s32 type;
    s32 sub;

    if (arg0 == 4) {
        D_80297C00 = func_8018E738();
        return 1;
    }
    if (arg0 == 5) {
        if (D_80297C00 != NULL) {
            D_80297C00->unk1C = 0;
        } else {
            func_80139D70(sprintf(D_8025D578, "WARNING!! Cannot have an AND without a PUZZLE\n"));
        }
        return 1;
    }
    if (arg0 == 6) {
        if (D_80297C00 != NULL) {
            D_80297C00->unk1C = 1;
        } else {
            func_80139D70(sprintf(D_8025D578, "WARNING!! Cannot have an OR without a PUZZLE\n"));
        }
        return 1;
    }
    if (arg0 == 7) {
        if (D_80297C00 != NULL) {
            memcpy(&D_80297C00->unk1E, *arg1, 2);
            *arg1 += 2;
        } else {
            func_80139D70(sprintf(D_8025D578, "WARNING!! Cannot have a NUMTIMES without a PUZZLE\n"));
        }
        return 1;
    }
    if (arg0 == 8) {
        if (D_80297C00 != NULL) {
            memcpy(&D_80297C00->unk1C, *arg1, 2);
            *arg1 += 2;
        } else {
            func_80139D70(sprintf(D_8025D578, "WARNING!! Cannot have an ANY without a PUZZLE\n"));
        }
        return 1;
    }
    if (arg0 == 0x95) {
        if (D_80297C00 != NULL) {
            hdr = sp10;
            memcpy(hdr, *arg1, 2);
            *arg1 += 2;
            type = sp10[0];
            D_80297C08 = func_8013FCDC(0x10, 1, "Condition");
            sub = type - 9;
            func_8018E660(D_80297C08, &D_80297C00->unk08);
            D_80297C08->unk08 = sub;
            if (func_801910AC(sub)) {
                D_80297C08->unk0C = func_8013FCDC(0x24, 1, "CamCond");
                switch (type) {
                case 0x22:
                    memcpy(D_80297C08->unk0C->unk00, *arg1, 0xC);
                    *arg1 += 0xC;
                    memcpy(D_80297C08->unk0C->unk0C, *arg1, 0xC);
                    *arg1 += 0xC;
                    memcpy(&D_80297C08->unk0C->unk18, *arg1, 4);
                    *arg1 += 4;
                    break;
                case 0x23:
                case 0x25:
                case 0x27:
                    memcpy(D_80297C08->unk0C->unk00, *arg1, 0xC);
                    *arg1 += 0xC;
                    memcpy(D_80297C08->unk0C->unk0C, *arg1, 0xC);
                    *arg1 += 0xC;
                    break;
                case 0x24:
                case 0x26:
                case 0x28:
                    memcpy(D_80297C08->unk0C->unk00, *arg1, 0xC);
                    *arg1 += 0xC;
                    memcpy(&D_80297C08->unk0C->unk18, *arg1, 4);
                    *arg1 += 4;
                    break;
                case 0x29:
                    memcpy(D_80297C08->unk0C->unk00, *arg1, 0xC);
                    *arg1 += 0xC;
                    memcpy(D_80297C08->unk0C->unk0C, *arg1, 8);
                    *arg1 += 8;
                    break;
                }
            } else {
                memcpy(hdr, *arg1, 2);
                *arg1 += 2;
                D_80297C08->unk09 = sp10[0];
                memcpy(&D_80297C08->unk0A, *arg1, 2);
                *arg1 += 2;
            }
        } else {
            func_80139D70(sprintf(D_8025D578, "WARNING!! Cannot have a CONDITION without a PUZZLE\n"));
        }
        return 1;
    }
    if (arg0 == 0x96) {
        if (D_80297C00 != NULL) {
            D_80297C04 = func_8013FCDC(0x28, 1, "Action");
            memcpy(sp10, *arg1, 2);
            *arg1 += 2;
            type = sp10[0];
            sub = type - 0x2D;
            D_80297C04->unk0C = sub;
            D_80297C04->unk08 = -1;
            func_8018E698(D_80297C04, &D_80297C00->unk20);
            if (func_80191024(sub)) {
                D_80297C04->unk24 = func_8013FCDC(0x18, 1, "CamAction");
                switch (type) {
                case 0x56:
                    memcpy(&D_80297C04->unk14, *arg1, 0xA);
                    *arg1 += 0xA;
                    break;
                case 0x55:
                    memcpy(D_80297C04->unk24->unk00, *arg1, 4);
                    *arg1 += 4;
                    break;
                case 0x54:
                    memcpy(sp10, *arg1, 0x10);
                    *arg1 += 0x10;
                    memcpy(D_80297C04->unk24->unk00, *arg1, 0xC);
                    *arg1 += 0xC;
                    D_80297C04->unk14 = sp10[0];
                    D_80297C04->unk16 = sp10[1];
                    D_80297C04->unk18 = sp10[2];
                    D_80297C04->unk1A = sp10[3];
                    D_80297C04->unk1C = sp10[4];
                    D_80297C04->unk1E = sp10[5];
                    D_80297C04->unk10 = sp10[6];
                    D_80297C04->unk0E = sp10[7];
                    break;
                case 0x46:
                case 0x47:
                case 0x48:
                    memcpy(D_80297C04->unk24->unk00, *arg1, 4);
                    *arg1 += 4;
                    break;
                case 0x4A:
                    memcpy(D_80297C04->unk24->unk00, *arg1, 4);
                    *arg1 += 4;
                    memcpy(&D_80297C04->unk24->unk0C, *arg1, 4);
                    *arg1 += 4;
                    break;
                case 0x49:
                case 0x4D:
                    memcpy(D_80297C04->unk24->unk00, *arg1, 0xC);
                    *arg1 += 0xC;
                    break;
                }
                memcpy(&D_80297C04->unk0A, *arg1, 2);
                *arg1 += 2;
            } else {
                if (sub == 0x11 || sub == 0x12 || sub == 0x13 || sub == 0x0E || sub == 0x0F ||
                    sub == 0x10 || sub == 8) {
                    memcpy(&D_80297C04->unk14, *arg1, 0xC);
                    *arg1 += 0xC;
                } else if (sub == 0x22) {
                    memcpy(&D_80297C04->unk14, *arg1, 8);
                    *arg1 += 8;
                }
                memcpy(&D_80297C04->unk10, *arg1, 4);
                *arg1 += 4;
                memcpy(&D_80297C04->unk0E, *arg1, 2);
                *arg1 += 2;
                memcpy(&D_80297C04->unk0A, *arg1, 2);
                *arg1 += 2;
                memcpy(&D_80297C04->unk20, *arg1, 4);
                *arg1 += 4;
            }
        } else {
            func_80139D70(sprintf(D_8025D578, "WARNING!! Cannot have an ACTION without a PUZZLE\n"));
        }
        return 1;
    }
    return 0;
}


/* ---------------------------------------------------------------------------
 * func_80184FC0 -- script opcodes 0x85 (GaribGp group), 0x86 (one Garib),
 * 0x87 (spawner call).  203/203, byte-exact.
 *
 * THE CLOSING MECHANISM (why this was 199/203 for so long): every stream read
 * here is func_801831FC(dst, pp, n) -- the TU's own memcpy-then-advance helper,
 * defined above and now marked `inline` -- not a hand-written
 * `memcpy(dst, *pp, n); *pp += n;` pair.  The two spellings differ in exactly
 * one place, 0x80185280/0x801852CC in case 0x87, where the ROM computes &sp18
 * TWICE (`addiu $a0,$sp,0x18` for the copy, `addiu $a1,$sp,0x18` in the
 * delay slot of jal func_8018DD54) instead of once into a callee-saved $s0:
 *  - Written out by hand, `&sp18` is an ADDR_EXPR expanded with modifier 0:
 *    expand_expr (expr.c ADDR_EXPR) ends in force_operand(), which for a
 *    non-zero frame offset `(plus (reg 69) 8)` allocates a pseudo.  The
 *    second `&sp18` makes another pseudo, cse finds the first one still
 *    holding sp+24 (no CODE_LABEL between the two uses) and shares it, so the
 *    value lives across the memcpy call in $s0: addiu $s0 / move $a0 / move $a1
 *    -- one extra word plus two shifted branch offsets = the old 4-word deficit.
 *  - Through the inlined helper, expand_inline_function evaluates each actual
 *    argument with EXPAND_SUM (integrate.c:1279) and, the formal `dst` never
 *    being stored to, substitutes the raw `(plus (reg 69) 8)` sum into the
 *    callee body via const_equiv_map.  The copy's destination is then set
 *    straight into the hard reg $a0 -- no pseudo -- and $a0 is invalidated by
 *    the call, so cse has nothing to share when func_8018DD54's `&sp18` is
 *    built; that pseudo is single-use and combine folds it into $a1.  Two
 *    addiu, exactly the ROM.  (Every other read in the function addresses a
 *    single-use location, which is why the helper/hand-written spellings are
 *    otherwise identical and nothing else moved.)
 *  - The frame proof that a "Vec3f at frame offset 0" escape is impossible
 *    (record at 0x10, Vec3f 0x18, sprintf buffer 0x28, s16[3] 0x38, saves
 *    0x40..0x48) is in notes/nearmiss/func_80184FC0_199of203.c; it still
 *    holds -- the inline route sidesteps it rather than contradicting it.
 *
 * Other recovered facts (all ROM-pinned, see the nearmiss note):
 *  - g->unk20->unk0E is read with lhu => u16; g->unk0D is stored from a u8
 *    (lbu GaribGp+0xD1) and re-read with lb for `!= 0` => s8.
 *  - D_801EFD64[3] is the 0x2000-flag sprite (stride 0x10 = WidgetDesc).
 *  - The guard `sp38[0] != 7 && sp38[0] != 9` is ONE if: fold turns the
 *    TRUTH_ANDIF into TRUTH_AND, giving the ROM's xori/sltu/xori/sltu/and +
 *    single beqz; nested ifs or an early return do not.
 *  - Strings "GaribGp%d"/"Garib" and the -1.0f/1.0f literals are this
 *    function's own .rodata/.late_rodata (0x80109024..0x8010903C, carried
 *    by the retired func_80184FC0.s), emitted here by the C in that order.
 * ------------------------------------------------------------------------- */

typedef struct WidgetSub {
    /* 0x00 */ s32 *unk00;
    /* 0x04 */ s16  unk04;
    /* 0x06 */ u8   pad06[2];
} WidgetSub;

typedef struct WidgetDesc {
    /* 0x00 */ WidgetSub *unk00;
    /* 0x04 */ u8  pad04[1];
    /* 0x05 */ u8  unk05;
    /* 0x06 */ u8  unk06;
    /* 0x07 */ u8  pad07[1];
    /* 0x08 */ u16 unk08;
    /* 0x0A */ u16 unk0A;
    /* 0x0C */ u16 unk0C;
    /* 0x0E */ u16 unk0E; /* lhu at the unk3B store => unsigned */
} WidgetDesc; /* 0x10: stride pinned by `sll $v0,$v1,4` in the indexed arm */

typedef struct Garib {
    /* 0x00 */ u8    pad00[0xD];
    /* 0x0D */ s8    unk0D; /* stored from u8, re-read with lb => s8 */
    /* 0x0E */ u8    unk0E;
    /* 0x0F */ u8    unk0F;
    /* 0x10 */ f32   unk10;
    /* 0x14 */ f32   unk14;
    /* 0x18 */ u8    unk18[8]; /* widget handle passed to func_8014B7F0/AC1C */
    /* 0x20 */ WidgetDesc *unk20; /* stored there by func_8014B7F0 */
    /* 0x24 */ Vec3f unk24; /* BLKmode copy: lw/lw/lw/sw/sw/sw (movstrsi) */
    /* 0x30 */ u8    pad30[5];
    /* 0x35 */ u8    unk35;
    /* 0x36 */ u8    unk36;
    /* 0x37 */ u8    unk37;
    /* 0x38 */ u8    pad38[2];
    /* 0x3A */ s8    unk3A;
    /* 0x3B */ s8    unk3B;
    /* 0x3C */ u8    pad3C[0x14];
    /* 0x50 */ f32   unk50;
    /* 0x54 */ u8    pad54[0x5C];
} Garib; /* 0xB0: the func_8013FCDC size */

typedef struct GaribGp {
    /* 0x00 */ u8 pad00[8];
    /* 0x08 */ u8 unk08[0xC8];
    /* 0xD0 */ u8 unkD0;
    /* 0xD1 */ u8 unkD1;
    /* 0xD2 */ u8 unkD2[2];
    /* 0xD4 */ u8 padD4[4];
} GaribGp; /* 0xD8: the func_8013FCDC size */

/* Globals and callees only func_80184FC0 (so far) uses from this file. */
extern void func_8018B3FC(GaribGp *g);
extern void func_8018B47C(void *arg0);
extern void func_8018B48C(GaribGp *gp, Garib *g);
extern void func_8014B7F0(void *self, WidgetDesc *desc, s16 arg2);
extern void func_8014AC1C(void *self, s32 arg1);
extern void func_8018DD54(s16 arg0, Vec3f *arg1, s16 arg2, s16 arg3);
extern GaribGp *D_80297C0C;
extern s32 D_80299478;
extern s32 D_80297BEC;
extern WidgetDesc D_801EFD64[];

s32 func_80184FC0(s16 arg0, u8 **arg1) {
    /* Declaration order IS the frame: BLK slots are assigned in declaration
     * order, giving 0x10 / 0x18 / 0x28 / 0x38 exactly as the ROM addresses
     * them (each BLK slot rounded to 8; vars area 0x10..0x40). */
    u16 sp10[2];
    Vec3f sp18;
    char sp28[0x10];
    s16 sp38[3];
    Garib *g;

    if (arg0 == 0x85) {
        sprintf(sp28, "GaribGp%d", D_80299478);
        D_80297C0C = func_8013FCDC(0xD8, 1, sp28);
        func_8018B3FC(D_80297C0C);
        func_8018B47C(&D_80297C0C->unk08[0]);
        D_80297C0C->unkD0 = 1;
        func_801831FC(&D_80297C0C->unkD2[0], arg1, 2);
        func_801831FC(&sp38[0], arg1, 2);
        D_80297C0C->unkD1 = sp38[0];
        return 1;
    }
    if (arg0 == 0x86) {
        func_801831FC(&sp18, arg1, 0xC);
        func_801831FC(&sp10[0], arg1, 4);
        g = func_8013FCDC(0xB0, 1, "Garib");
        func_8018B48C(D_80297C0C, g);
        g->unk24 = sp18;
        g->unk0E = sp10[0];
        g->unk0F = sp10[1];
        g->unk50 = -1.0f;
        g->unk0D = D_80297C0C->unkD1;
        g->unk14 = g->unk10 = 1.0f;
        if (g->unk0E == 0) {
            if (D_80297BEC & 0x2000) {
                func_8014B7F0(&g->unk18[0], &D_801EFD64[3], 0);
            } else {
                func_8014B7F0(&g->unk18[0], &D_801EFD64[0], 0);
            }
        } else {
            func_8014B7F0(&g->unk18[0], &D_801EFD64[g->unk0E], 0);
        }
        g->unk35 = 0xFF;
        g->unk36 = 0xFF;
        g->unk37 = 0xFF;
        g->unk3A = -g->unk20->unk0C / 2;
        g->unk3B = -g->unk20->unk0E / 2;
        if (g->unk0D != 0) {
            func_8014AC1C(&g->unk18[0], 0);
        }
        if (g->unk0E != 2) {
            D_80299398 += 1;
        }
        return 1;
    }
    if (arg0 == 0x87) {
        func_801831FC(&sp38[0], arg1, 2);
        func_801831FC(&sp38[1], arg1, 2);
        func_801831FC(&sp38[2], arg1, 2);
        /* &sp18 here reaches $a0 as the helper's substituted EXPAND_SUM
         * argument, so the &sp18 below is re-materialized, not shared. */
        func_801831FC(&sp18, arg1, 0xC);
        if (sp38[0] != 7 && sp38[0] != 9) {
            func_8018DD54(sp38[0], &sp18, sp38[1], sp38[2]);
        }
        return 1;
    }
    return 0;
}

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
        memcpy(&arg2->unk34->unk14, *arg1, 2);
        *arg1 += 2;
        memcpy(&arg2->unk34->unk10, *arg1, 4);
        *arg1 += 4;
        return 1;
    }
    if (arg0 == 0x59) {
        if (arg2->unk34 == NULL) {
            arg2->unk34 = func_8013FCDC(0x40, 1, D_80109040);
        }
        memcpy(&arg2->unk34->unk24, *arg1, 2);
        *arg1 += 2;
        memcpy(&arg2->unk34->unk20, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->unk34->unk28[0], *arg1, 0xC);
        *arg1 += 0xC;
        return 1;
    }
    if (arg0 == 0x5A) {
        if (arg2->unk34 == NULL) {
            arg2->unk34 = func_8013FCDC(0x40, 1, D_80109040);
        }
        memcpy(&arg2->unk34->unk1C, *arg1, 2);
        *arg1 += 2;
        memcpy(&arg2->unk34->unk18, *arg1, 4);
        *arg1 += 4;
        return 1;
    }
    if (arg0 == 0x71) {
        memcpy(sp18, *arg1, 2);
        *arg1 += 2;
        if (sp18[0] != 0) {
            if (arg2->unk38 == NULL || arg2->unk38->unk55 == 0) {
                arg2->unk20 = func_8017DBA0(sp18[0]);
                if (arg2->unk20 == NULL) {
                    func_80139D70(sprintf(D_8025D578, D_8010904C, sp18[0], D_802904D0));
                }
            } else {
                func_80139D70(sprintf(D_8025D578, D_80109080, D_802904D0));
            }
        }
        return 1;
    }
    if (arg0 == 0x73) {
        if (arg2->unk34 == NULL) {
            arg2->unk34 = func_8013FCDC(0x40, 1, D_80109040);
        }
        memcpy(&arg2->unk34->unk0C, *arg1, 2);
        *arg1 += 2;
        memcpy(&arg2->unk34->unk00[0], *arg1, 0xC);
        *arg1 += 0xC;
        return 1;
    }
    if (arg0 == 0x74) {
        if (arg2->unk34 == NULL) {
            arg2->unk34 = func_8013FCDC(0x40, 1, D_80109040);
        }
        memcpy(&arg2->unk34->unk34[0], *arg1, 0xC);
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

#pragma GLOBAL_ASM("asm/nonmatchings/code_80182090/D_80109040.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80182090/D_8010904C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80182090/D_80109080.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80182090/D_801090B8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80182090/func_801857D4.s")

/*
 * func_80186420 -- 1033/1033 (full word match, non-SDK vr4300 assembler, -O1 gas,
 * which is what the Makefile sets for build/src/code_80182090.c.o).
 *
 * The code is that of notes/nearmiss/func_80186420_1033of1033_INADMISSIBLE.c.
 * What is new is the ARGUMENT: the "inadmissible" ruling rested on the claim that a
 * MEM_IN_STRUCT_P (aggregate) declaration of D_802900E0 has "no independent support"
 * in the ROM.  That claim is refuted below by two OTHER ROM functions, in two OTHER
 * TUs, whose schedules can only be produced when D_802900E0 is MEM_IN_STRUCT_P.
 * See the comment on the D_802900E0 declaration.
 *
 * Score:  nix-shell shell.nix --run "AS_OPT=-O1 SEGSCORE=1 tools/try_match.sh <this> func_80186420 '-O2 -G0'"
 *   -> 1033/1033 FULL MATCH.  (NOTE: with SDK=1 the build is 1050 insns because SDK mode
 *      assembles the 0.5 double as real ldc1 etc.; SDK=1 is the wrong assembler for this TU --
 *      Makefile line for code_80182090 uses -march=vr4300, i.e. non-SDK.  Both the old 1027
 *      file and this one go to 1050 under SDK=1, so that score is meaningless here.)
 */
/*
 * Spelling notes for landing in this TU (codegen-neutral, re-scored 1033/1033):
 *  - memcpy/sprintf are this file's names for 0x801D211C/0x801D2150
 *    (linker_scripts/symbol_addrs.txt); same prototypes as before.
 *  - Orbit98's 0x04 member is the Axes4 union here, so the "[0] = 1" store
 *    is spelled .b[0].
 *  - D_80297C10 is used as the plain s16 scalar it is (see its declaration:
 *    the ROM's ++ needs the variable itself as the lvalue, not a cast deref).
 *  - D_801E7531/D_801E7534 are spelled D_801E7530[1]/[4] (array read gives
 *    the load MEM_IN_STRUCT_P; see the D_801E7530 declaration), and the
 *    D_802900E0 store is "D_802900E0.cur = arg2" (see its declaration).
 */
s32 func_80186420(s16 arg0, u8 **arg1, Plat *arg2) {
    s16 sp18[8];
    Plat *tgt;
    Tele *tele;
    s16 *hdr;
    s8 idx;

    if (arg0 == 0xB8) {
        arg2->unk14 |= 0x20000;
        return 1;
    }
    if (arg0 == 0xB3) {
        if (D_801EFD44 == 0x62) {
            arg2->unk148->unk0C->unk32 |= 0x20;
        } else {
            D_801EFCF0->unkC8->unk0C->unk32 |= 0x20;
        }
        return 1;
    }
    if (arg0 == 0xB7) {
        memcpy(&D_801EFCF4, *arg1, 4);
        *arg1 += 4;
        return 1;
    }
    if (arg0 == 0xB5) {
        D_801EFD04 = func_8013FCDC(0x80, 1, "Buzzer");
        memcpy(&D_801EFD04->unk2A, *arg1, 2);
        *arg1 += 2;
        hdr = sp18;
        memcpy(hdr, *arg1, 4);
        *arg1 += 4;
        if (sp18[0] != 0) {
            D_801EFD04->unk20 = func_8017DBA0(sp18[0]);
        }
        if (sp18[1] != 0) {
            D_801EFD04->unk24 = func_8017DBA0(sp18[1]);
        }
        memcpy(&D_801EFD04->unk28, *arg1, 2);
        *arg1 += 2;
        memcpy(hdr, *arg1, 8);
        *arg1 += 8;
        D_801EFD04->unk2C = sp18[0];
        D_801EFD04->unk2D = sp18[1];
        D_801EFD04->unk2E = sp18[2];
        D_801EFD04->unk2F = sp18[3];
        memcpy(&D_801EFD04->unk08, *arg1, 0xC);
        *arg1 += 0xC;
        memcpy(&D_801EFD04->unk14, *arg1, 0xC);
        *arg1 += 0xC;
        memcpy(&D_801EFD04->unk50, *arg1, 4);
        *arg1 += 4;
        memcpy(&D_801EFD04->unk54, *arg1, 4);
        *arg1 += 4;
        if (!(D_801EFD04->unk28 & 0x20)) {
            if (D_801EFD04->unk20 != NULL) {
                D_801EFD04->unk74.x = D_801EFD04->unk08.x + D_801EFD04->unk20->unkB4[0];
                D_801EFD04->unk74.y = D_801EFD04->unk08.y + D_801EFD04->unk20->unkB4[1];
                D_801EFD04->unk74.z = D_801EFD04->unk08.z + D_801EFD04->unk20->unkB4[2];
            } else {
                D_801EFD04->unk74 = D_801EFD04->unk08;
            }
            if (D_801EFD04->unk24 != NULL) {
                D_801EFD04->unk74.x += D_801EFD04->unk24->unkB4[0];
                D_801EFD04->unk74.y += D_801EFD04->unk24->unkB4[1];
                D_801EFD04->unk74.z += D_801EFD04->unk24->unkB4[2];
            }
            D_801EFD04->unk74.x += D_801EFD04->unk14.x;
            D_801EFD04->unk74.y += D_801EFD04->unk14.y;
            D_801EFD04->unk74.z += D_801EFD04->unk14.z;
            D_801EFD04->unk74.x *= 0.5;
            D_801EFD04->unk74.y *= 0.5;
            D_801EFD04->unk74.z *= 0.5;
            func_801785E0(D_801EFD04->unk58, 0x3C, 0x64, &D_801EFD04->unk74, 0x80);
            D_801EFD04->unk30 = 1;
        }
        D_801EFD04->unk31 = 1;
        func_801B87E8(D_801EFD04);
        return 1;
    }
    if (arg0 == 0xB6) {
        memcpy((s16 *)(D_801EFD04->unk32 * 2 + (s32)D_801EFD04 + 0x34), *arg1, 2);
        *arg1 += 2;
        memcpy((s16 *)(D_801EFD04->unk32 * 2 + (s32)D_801EFD04 + 0x40), *arg1, 2);
        *arg1 += 2;
        if (D_801EFD04->unk32 == 0) {
            if (D_801EFD04->unk40[0] == -1) {
                D_801EFD04->unk31 = 1;
            } else {
                D_801EFD04->unk31 = 0;
                func_80178704(D_801EFD04->unk58);
            }
            D_801EFD04->unk4C = D_801EFD04->unk34[0];
        }
        D_801EFD04->unk32++;
        return 1;
    }
    if (arg0 == 0xB4) {
        memcpy(sp18, *arg1, 2);
        *arg1 += 2;
        if (D_801EFD44 == 0x92) {
            D_801EFCF0->unk23 = sp18[0];
        } else if (D_801EFD44 == 0x62) {
            arg2->unkA3 = sp18[0];
        }
        return 1;
    }
    if (arg0 == 0xB9) {
        if (D_801EFD44 == 0x92) {
            D_801EFCF0->unk28 |= 0x20000000;
        } else if (D_801EFD44 == 0x62) {
            arg2->unkA8 |= 0x20000000;
        }
        return 1;
    }
    if (arg0 == 0xA8) {
        memcpy(sp18, *arg1, 2);
        *arg1 += 2;
        memcpy(&sp18[1], *arg1, 2);
        *arg1 += 2;
        arg2->unk18 = sp18[0];
        if (sp18[1] == 0) {
            arg2->unkA6 = 0;
            arg2->unk14 |= 4;
            func_80141720(&arg2->unk160);
        }
        return 1;
    }
    if (arg0 == 0x69) {
        arg2->unk50 = func_8013FCDC(0x24, 1, "Plat_Cat");
        if (arg2->unk2C == NULL) {
            arg2->unk2C = func_8013FCDC(0x98, 1, D_801090B8);
            arg2->unk2C->unk04.b[0] = 1;
        } else {
            func_80139D70(sprintf(D_8025D578, D_801090D0));
            func_8013FBC0(arg2->unk2C, 0x98);
        }
        arg2->unk2C->unk6C = 1.0f;
        memcpy(&arg2->unk50->unk20, *arg1, 2);
        *arg1 += 2;
        memcpy(arg2->unk50, *arg1, 0xC);
        *arg1 += 0xC;
        memcpy(&arg2->unk50->unk0C, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->unk50->unk10, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->unk50->unk1C, *arg1, 4);
        *arg1 += 4;
        arg2->unk50->unk14 = 1;
        return 1;
    }
    if (arg0 == 0x68) {
        arg2->unk14 |= 0x200;
        memcpy(&arg2->unk5C[0], *arg1, 0xC);
        *arg1 += 0xC;
        return 1;
    }
    if (arg0 == 0x9E) {
        arg2->unk14 |= 0x200;
        memcpy(&arg2->unk5C[0], *arg1, 0xC);
        *arg1 += 0xC;
        memcpy(&arg2->unk68, *arg1, 4);
        *arg1 += 4;
        return 1;
    }
    if (arg0 == 0x89) {
        memcpy(sp18, *arg1, 4);
        *arg1 += 4;
        tgt = func_8017DBA0(sp18[1]);
        if (tgt != NULL || sp18[1] == 0) {
            tele = func_8013FCDC(0x18, 1, "Plat_Tele");
            if (sp18[1] != 0) {
                tele->unk14 = tgt;
            }
            memcpy(&tele->unk10, *arg1, 2);
            *arg1 += 2;
            memcpy(&tele->unk12, *arg1, 2);
            *arg1 += 2;
            memcpy(tele, *arg1, 0xC);
            *arg1 += 0xC;
            tele->unk0E = 1;
            tele->unk0C = sp18[0];
            arg2->unk4C = tele;
        } else {
            func_80139D70(sprintf(D_8025D578,
                "WARNING!! Platform %d cannot TELEPORT - no such target tag %d\n",
                D_802904D0, sp18[1]));
        }
        return 1;
    }
    if (arg0 == 0x8A) {
        arg2->unk48 = func_8013FCDC(0x20, 1, "Plat_Fan");
        memcpy(&arg2->unk48->unk0C, *arg1, 2);
        *arg1 += 2;
        memcpy(arg2->unk48, *arg1, 0xC);
        *arg1 += 0xC;
        memcpy(&arg2->unk48->unk10, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->unk48->unk14, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->unk48->unk18, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->unk48->unk1C, *arg1, 4);
        *arg1 += 4;
        return 1;
    }
    if (arg0 == 0x8B) {
        arg2->unk48 = func_8013FCDC(0x20, 1, "Plat_Magnet");
        memcpy(&arg2->unk48->unk0C, *arg1, 2);
        *arg1 += 2;
        memcpy(arg2->unk48, *arg1, 0xC);
        *arg1 += 0xC;
        memcpy(&arg2->unk48->unk10, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->unk48->unk14, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->unk48->unk18, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->unk48->unk1C, *arg1, 4);
        *arg1 += 4;
        if (arg2->unk48->unk0C != 0) {
            arg2->unkA8 |= 0x400;
        }
        return 1;
    }
    if (arg0 == 0x63) {
        arg2->unk54 = func_8013FCDC(0x20, 1, "Plat_Rest");
        memcpy(sp18, *arg1, 2);
        *arg1 += 2;
        arg2->unk54->unk17 = sp18[0];
        memcpy(&arg2->unk54->unk1C, *arg1, 4);
        *arg1 += 4;
        if (D_80297C10 == 0 || D_801EAA55[D_801EAB24 * 0x1C] != 2) {
            arg2->unk54->unk14 = 1;
            arg2->unk54->unk18 = 1.0f;
        }
        if (++D_80297C10 == 1) {
            if ((u8)D_801E7530[1] < 8) {
                idx = D_801E7530[4] - 1;
                switch (idx) {
                case 0:
                    arg2->unkB4[0] = 0.0f;
                    arg2->unkB4[1] = 0.0f;
                    arg2->unkB4[2] = 1253.0f;
                    arg2->unk54->unk1C = func_801496C8(3.141592741f);
                    break;
                case 1:
                    arg2->unkB4[0] = -1086.0f;
                    arg2->unkB4[1] = 0.0f;
                    arg2->unkB4[2] = 630.0f;
                    arg2->unk54->unk1C = func_801496C8(8.341592789f);
                    break;
                case 2:
                    arg2->unkB4[0] = 1117.0f;
                    arg2->unkB4[1] = 0.0f;
                    arg2->unkB4[2] = 636.0f;
                    arg2->unk54->unk1C = func_801496C8(4.271592617f);
                    break;
                case 3:
                    arg2->unkB4[0] = -1092.0f;
                    arg2->unkB4[1] = 0.0f;
                    arg2->unkB4[2] = -623.0f;
                    arg2->unk54->unk1C = func_801496C8(7.341592789f);
                    break;
                case 4:
                    arg2->unkB4[0] = 1110.0f;
                    arg2->unkB4[1] = 0.0f;
                    arg2->unkB4[2] = -631.0f;
                    arg2->unk54->unk1C = func_801496C8(5.231592655f);
                    break;
                case 5:
                    arg2->unkB4[0] = -10.0f;
                    arg2->unkB4[1] = 0.0f;
                    arg2->unkB4[2] = -1250.0f;
                    arg2->unk54->unk1C = func_801496C8(6.301592827f);
                    break;
                }
            }
            /* Store via the /s object.  cc1's .flow order is already the ROM order
             * (sw D, lw unk54, sw unk04.x, lb); what makes sched1 KEEP it is the two
             * memory dependences sw D -> lw 0x54(s1) (needs D /s, see decl) and
             * sw 4(v0) -> lb 0x801E7531 (needs the array read below). With both, the
             * four insns form a dependence chain and sched1 cannot reorder them. */
            D_802900E0.cur = arg2;
            arg2->unk54->unk04.x = 0.0f;
            if (D_801E7530[1] == 0x29) {
                arg2->unk54->unk04.y = 0.0f;
            } else {
                arg2->unk54->unk04.y = 195.0f;
            }
            arg2->unk54->unk04.z = 169.0f;
            func_801490AC(&arg2->unk54->unk04.x, &arg2->unk54->unk04.x, arg2->unk54->unk1C);
            arg2->unk54->unk04.x += arg2->unkB4[0];
            arg2->unk54->unk04.y += arg2->unkB4[1];
            arg2->unk54->unk04.z += arg2->unkB4[2];
            arg2->unk54->unk02 = 0x41;
            D_8028F914 = arg2->unk54->unk04;
            arg2->unk54->unk14 = 0;
        }
        return 1;
    }
    if (arg0 == 0x67) {
        arg2->unk3C = func_8013FCDC(0x34, 1, "Plat_Crumb");
        memcpy(&arg2->unk3C->unk02, *arg1, 2);
        *arg1 += 2;
        memcpy(&arg2->unk3C->unk04, *arg1, 2);
        *arg1 += 2;
        memcpy(&arg2->unk3C->unk08, *arg1, 4);
        *arg1 += 4;
        arg2->unk3C->unk0C = *(Vec3f *)&arg2->unkB4[0];
        return 1;
    }
    if (arg0 == 0xC7) {
        memcpy(sp18, *arg1, 6);
        *arg1 += 6;
        arg2->unk3C->unk2A = sp18[0];
        arg2->unk3C->unk1C = sp18[1];
        arg2->unk3C->unk24 = sp18[1];
        arg2->unk3C->unk28 = sp18[2];
        return 1;
    }
    if (arg0 == 0x6E) {
        memcpy(sp18, *arg1, 2);
        *arg1 += 2;
        if (sp18[0] & 1) {
            arg2->unk74 = 1;
        }
        if (sp18[0] & 2) {
            arg2->unk75 = 1;
        }
        if (sp18[0] & 4) {
            arg2->unk76 = 1;
        }
        memcpy(&arg2->unk70, *arg1, 4);
        *arg1 += 4;
        return 1;
    }
    if (arg0 == 0x8E) {
        memcpy(sp18, *arg1, 2);
        *arg1 += 2;
        if (sp18[0] != 0) {
            arg2->unk14 |= 0x4000;
        }
        arg2->unk14 |= 8;
        return 1;
    }
    if (arg0 == 0x5B) {
        arg2->unk40 = func_8013FCDC(8, 1, "Plat_Push");
        memcpy(sp18, *arg1, 2);
        *arg1 += 2;
        if (sp18[0] & 1) {
            arg2->unk40->unk00 = 1;
        }
        if (sp18[0] & 2) {
            arg2->unk40->unk01 = 1;
        }
        if (sp18[0] & 4) {
            arg2->unk40->unk02 = 1;
        }
        memcpy(&arg2->unk40->unk04, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->unkF0, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->unk1C, *arg1, 4);
        *arg1 += 4;
        return 1;
    }
    if (arg0 == 0x72) {
        arg2->unk44 = func_8013FCDC(0x18, 1, "Plat_Conf");
        memcpy(arg2->unk44, *arg1, 0xC);
        *arg1 += 0xC;
        memcpy(&arg2->unk44->unk0C[0], *arg1, 0xC);
        *arg1 += 0xC;
        return 1;
    }
    return 0;
}

s32 func_80187444(s16 arg0, u8 **arg1, Plat *arg2) {
    u16 sp10[8];
    f32 sp20[2];
    Orbit *p;
    s32 i;
    s32 j;
    s32 v;

    if (arg0 == 0xC4) {
        memcpy(sp10, *arg1, 6);
        *arg1 += 6;
        arg2->unk28->unk3A = sp10[0];
        arg2->unk28->unk2C = (s16)sp10[1];
        arg2->unk28->unk34 = (s16)sp10[1];
        arg2->unk28->unk38 = sp10[2];
        return 1;
    }
    if (arg0 == 0xC6) {
        memcpy(sp10, *arg1, 6);
        *arg1 += 6;
        arg2->unk28->unk4A = sp10[0];
        arg2->unk28->unk44 = (s16)sp10[1];
        arg2->unk28->unk48 = sp10[2];
        return 1;
    }
    if (arg0 == 0x75) {
        arg2->unk28 = func_8013FCDC(0x4C, 1, D_80109100);
        memcpy(sp10, *arg1, 2);
        *arg1 += 2;
        arg2->unk28->unk04[(s16)sp10[0]] = 1;
        if (arg2->unk38 == 0 || arg2->unk38->unk55 < 2) {
            memcpy(&arg2->unk28->unk18[0], *arg1, 0xC);
            *arg1 += 0xC;
            memcpy(arg2->unk28, *arg1, 4);
            *arg1 += 4;
        } else {
            func_80139D70(sprintf(D_8025D578, D_80109234, D_802904D0));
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
            memcpy(&arg2->unk28->unk08, *arg1, 2);
            *arg1 += 2;
            memcpy(sp10, *arg1, 2);
            *arg1 += 2;
            arg2->unk28->unk0C = sp10[0];
            p = arg2->unk28;
            p->unk0D = (p->unk0C - 1 >= 2) ? 1 : (p->unk0C - 1);

        } else {
            func_80139D70(sprintf(D_8025D578, D_80109278, D_802904D0));
        }
        return 1;
    }
    if (arg0 == 0x77) {
        if (arg2->unk28->unk0C == 0) {
            memcpy(&arg2->unk28->unk08, *arg1, 2);
            *arg1 += 2;
            memcpy(&arg2->unk28->unk10, *arg1, 4);
            *arg1 += 4;
        } else {
            func_80139D70(sprintf(D_8025D578, D_801092C0, D_802904D0));
        }
        return 1;
    }
    return 0;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80182090/D_80109234.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80182090/D_80109278.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80182090/D_801092C0.s")

s32 func_801877C0(s16 arg0, u8 **arg1, Plat *arg2) {
    f32 sp20[9];
    u16 sp48[8];
    Vec3f sp58;
    Vec3f sp68;
    f32 sp78;
    f32 sp7C;
    f32 sp80;
    f32 sp84;
    Orbit98 *p;
    s32 i;
    s32 j;
    f32 t;

    if (arg0 == 0xC3) {
        memcpy(sp48, *arg1, 6);
        *arg1 += 6;
        arg2->unk2C->unk86 = sp48[0];
        arg2->unk2C->unk78 = (s16)sp48[1];
        arg2->unk2C->unk80 = (s16)sp48[1];
        arg2->unk2C->unk84 = sp48[2];
        return 1;
    }
    if (arg0 == 0xC5) {
        memcpy(sp48, *arg1, 6);
        *arg1 += 6;
        arg2->unk2C->unk96 = sp48[0];
        arg2->unk2C->unk90 = (s16)sp48[1];
        arg2->unk2C->unk94 = sp48[2];
        return 1;
    }
    if (arg0 == 0x9F) {
        if (arg2->unk2C == NULL) {
            arg2->unk2C = func_8013FCDC(0x98, 1, D_801090B8);
        } else {
            func_80139D70(sprintf(D_8025D578, D_801090D0));
            func_8013FBC0(arg2->unk2C, 0x98);
        }
        memcpy(&arg2->unk2C->unk6C, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->unk2C->unk70, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->unk2C->unk1C, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->unk2C->unk28, *arg1, 4);
        *arg1 += 4;
        arg2->unkA8 |= 0x4000;
        arg2->unk14 |= 0x10000;
        return 1;
    }
    if (arg0 == 0x7C) {
        memcpy(sp48, *arg1, 4);
        *arg1 += 4;
        if (arg2->unk2C->unk14 == 0.0f) {
            arg2->unk2C->unk0C = sp48[0];
            arg2->unk2C->unk0A = sp48[1];
            p = arg2->unk2C;
            p->unk0D = (p->unk0C - 1 >= 2) ? 1 : (p->unk0C - 1);
        } else {
            func_80139D70(sprintf(D_8025D578, "WARNING!! Platform %d cannot SPINPAUSE - SPINFLIP already specified\n", D_802904D0));
        }
        return 1;
    }
    if (arg0 == 0x7D) {
        if (arg2->unk2C->unk0C == 0) {
            memcpy(&arg2->unk2C->unk0A, *arg1, 2);
            *arg1 += 2;
            memcpy(&arg2->unk2C->unk14, *arg1, 4);
            *arg1 += 4;
        } else {
            func_80139D70(sprintf(D_8025D578, "WARNING!! Platform %d cannot SPINFLIP - SPINPAUSE already specified\n", D_802904D0));
        }
        return 1;
    }
    if (arg0 == 0x7E) {
        memcpy(&arg2->unk2C->unk28, *arg1, 4);
        *arg1 += 4;
        return 1;
    }
    if (arg0 == 0x7F) {
        if (arg2->unk2C == NULL) {
            arg2->unk2C = func_8013FCDC(0x98, 1, D_801090B8);
        } else {
            func_80139D70(sprintf(D_8025D578, D_801090D0));
            func_8013FBC0(arg2->unk2C, 0x98);
        }
        memcpy(sp48, *arg1, 2);
        *arg1 += 2;
        arg2->unk2C->unk04.b[(s16)sp48[0]] = 1;
        memcpy((f32 *)((s16)sp48[0] * 4 + (s32)arg2->unk2C + 0x38), *arg1, 4);
        *arg1 += 4;
        arg2->unk2C->unk30 = arg2->unk2C->unk38[(s16)sp48[0]];
        memcpy(arg2->unk2C, *arg1, 4);
        *arg1 += 4;
        arg2->unk2C->unk6C = 1.0f;
        return 1;
    }
    if (arg0 == 0x80) {
        if (arg2->unk2C == NULL) {
            arg2->unk2C = func_8013FCDC(0x98, 1, D_801090B8);
        } else {
            func_80139D70(sprintf(D_8025D578, D_801090D0));
            func_8013FBC0(arg2->unk2C, 0x98);
        }
        memcpy(sp48, *arg1, 2);
        *arg1 += 2;
        memcpy(&sp78, *arg1, 4);
        *arg1 += 4;
        memcpy(&sp7C, *arg1, 4);
        *arg1 += 4;
        memcpy(&sp80, *arg1, 4);
        *arg1 += 4;
        memcpy(&sp84, *arg1, 4);
        *arg1 += 4;
        memcpy(sp20, *arg1, 4);
        *arg1 += 4;
        memcpy(&sp48[1], *arg1, 2);
        *arg1 += 2;
        arg2->unk2C->unk04.b[(s16)sp48[0]] = 1;
        arg2->unk2C->unk38[(s16)sp48[0]] = arg2->unk2C->unk30 = arg2->unk2C->unk5C[(s16)sp48[0]] = sp80;
        if (sp78 > 0.0f) {
            arg2->unk2C->unk68[(s16)sp48[0]] = 1;
        }
        arg2->unk14 |= 0x10;
        arg2->unk2C->unk6C = sp20[0];
        arg2->unk2C->unk1C = sp78;
        arg2->unk2C->unk28 = sp7C;
        arg2->unk2C->unk2C = sp84;
        arg2->unk2C->unk70 = (s16)sp48[1];
        arg2->unk2C->unk10 |= 3;
        return 1;
    }
    if (arg0 == 0x81) {
        if (arg2->unk2C == NULL) {
            arg2->unk2C = func_8013FCDC(0x98, 1, D_801090B8);
        } else {
            func_80139D70(sprintf(D_8025D578, D_801090D0));
            func_8013FBC0(arg2->unk2C, 0x98);
        }
        memcpy(sp48, *arg1, 2);
        *arg1 += 2;
        memcpy(&sp78, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->unk2C->unk28, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->unk2C->unk24, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->unk2C->unk2C, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->unk2C->unk6C, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->unk2C->unk70, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->unk2C->unk10, *arg1, 2);
        *arg1 += 2;
        arg2->unk2C->unk04.b[(s16)sp48[0]] = 1;
        if (sp78 > 0.0f) {
            arg2->unk2C->unk68[(s16)sp48[0]] = 1;
        }
        arg2->unk14 |= 0x10;
        arg2->unk2C->unk1C = sp78;
        return 1;
    }
    if (arg0 == 0x60) {
        if (arg2 != NULL) {
            if (arg2->unk2C == NULL) {
                arg2->unk2C = func_8013FCDC(0x98, 1, D_801090B8);
            } else {
                func_80139D70(sprintf(D_8025D578, D_801090D0));
                func_8013FBC0(arg2->unk2C, 0x98);
            }
            arg2->unk2C->unk04.b[1] = 1;
            memcpy(&arg2->unk2C->unk6C, *arg1, 4);
            *arg1 += 4;
            arg2->unk14 |= 0x400;
            memcpy(&arg2->unk2C->unk1C, *arg1, 4);
            *arg1 += 4;
            arg2->unk2C->unk68[1] = 1;
        } else {
            func_80139D70(sprintf(D_8025D578, "WARNING!! Cannot have LOOKATHAND without PLATFORM\n"));
        }
        return 1;
    }
    if (arg0 == 0x61) {
        if (arg2 != NULL) {
            if (arg2->unk2C == NULL) {
                arg2->unk2C = func_8013FCDC(0x98, 1, D_801090B8);
            } else {
                func_80139D70(sprintf(D_8025D578, D_801090D0));
                func_8013FBC0(arg2->unk2C, 0x98);
            }
            arg2->unk2C->unk04.b[1] = 1;
            memcpy(&arg2->unk2C->unk6C, *arg1, 4);
            *arg1 += 4;
            arg2->unk14 |= 0x800;
            memcpy(&arg2->unk2C->unk1C, *arg1, 4);
            *arg1 += 4;
            arg2->unk2C->unk68[1] = 1;
        } else {
            func_80139D70(sprintf(D_8025D578, "WARNING!! Cannot have LOOKATBALL without PLATFORM\n"));
        }
        return 1;
    }
    if (arg0 == 0x70) {
        if (arg2->unk2C == NULL) {
            arg2->unk2C = func_8013FCDC(0x98, 1, D_801090B8);
        } else {
            func_80139D70(sprintf(D_8025D578, D_801090D0));
            func_8013FBC0(arg2->unk2C, 0x98);
        }
        memcpy(sp48, *arg1, 2);
        *arg1 += 2;
        arg2->unk2C->unk04.b[(s16)sp48[0]] = 1;
        memcpy((f32 *)((s16)sp48[0] * 4 + (s32)arg2->unk2C + 0x38), *arg1, 4);
        *arg1 += 4;
        arg2->unk2C->unk30 = arg2->unk2C->unk38[(s16)sp48[0]];
        memcpy(&arg2->unk2C->unk18, *arg1, 4);
        *arg1 += 4;
        arg2->unk2C->unk6C = 1.0f;
        memcpy(sp20, *arg1, 4);
        *arg1 += 4;
        memcpy(&sp48[1], *arg1, 2);
        *arg1 += 2;
        for (i = 0; i < (s16)sp48[1]; i++) {
            for (j = 0; j < 3; j++) {
                arg2->unk2C->unk50[j] -= func_801494CC(arg2->unk2C->unk38[j], 0.0f) / arg2->unk2C->unk18;
                arg2->unk2C->unk38[j] += arg2->unk2C->unk50[j];
                arg2->unk2C->unk38[j] = func_801496C8(arg2->unk2C->unk38[j]);
                t = arg2->unk2C->unk50[j];
                if (t > 0.0f) {
                } else {
                    t = -t;
                }
                if (t <= 0.0005) {
                    arg2->unk2C->unk50[j] = 0.0f;
                }
            }
        }
        sp58.x = 0.0f;
        sp58.y = -arg2->unk0C;
        sp58.z = 0.0f;
        func_8014915C(&sp58, &sp58, arg2->unk2C->unk30, ((s8 *)sp48)[1]);
        sp68 = sp58;
        sp68.x = sp68.x * 0.82;
        sp68.y = sp68.y * 0.82;
        sp68.z = sp68.z * 0.82;
        sp58.x += arg2->unkB4[0];
        sp58.y += arg2->unkB4[1];
        sp58.z += arg2->unkB4[2];
        sp68.x += arg2->unkB4[0];
        sp68.y += arg2->unkB4[1];
        sp68.z += arg2->unkB4[2];
        if (sp20[0] != 0.0f) {
            arg2->unk58 = func_8013FCDC(0x580, 1, "Blur");
            arg2->unk58->unk578 = sp20[0];
            func_801BAF8C(arg2->unk58);
            func_801BA644(arg2->unk58, &sp58, &sp68, 0xFF, 0, 0x14, 0x14);
            arg2->unk58->unk577 = 0xFF;
        }
        return 1;
    }
    if (arg0 == 0x78) {
        memcpy(&arg2->unk2C->unk08, *arg1, 2);
        *arg1 += 2;
        return 1;
    }
    return 0;
}


#pragma GLOBAL_ASM("asm/nonmatchings/code_80182090/D_80109420.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80182090/D_80109454.s")

s32 func_801884A4(s16 arg0, u8 **argPtr, Actor_801884A4 *actor) {
    u16 sp18[8];
    f32 sp28[6];
    u8 **arg1 = argPtr;
    Actor_801884A4 *arg2 = actor;

    if (arg0 == 0xC1) {
        memcpy(sp18, *arg1, 6);
        *arg1 += 6;
        arg2->orbit.unk3A = sp18[0];
        arg2->orbit.unk2C = (s16)sp18[1];
        arg2->orbit.unk34 = (s16)sp18[1];
        arg2->orbit.unk38 = sp18[2];
        return 1;
    }
    if (arg0 == 0xC2) {
        memcpy(sp18, *arg1, 6);
        *arg1 += 6;
        arg2->unk38->points[arg2->unk38->numPoints - 1]->unk16 = sp18[0];
        arg2->unk38->points[arg2->unk38->numPoints - 1]->unk10 = (s16)sp18[1];
        arg2->unk38->points[arg2->unk38->numPoints - 1]->unk14 = sp18[2];
        return 1;
    }
    if (arg0 == 0x5E) {
        if (arg2 != NULL) {
            if (arg2->unk2C == NULL) {
                arg2->unk2C = func_8013FCDC(0x98, 1, D_801090B8);
            } else {
                func_80139D70(sprintf(D_8025D578, D_801090D0));
                func_8013FBC0(arg2->unk2C, 0x98);
            }
            memcpy(&arg2->unk2C->unk6C, *arg1, 4);
            *arg1 += 4;
            memcpy(&arg2->unk2C->unk1C, *arg1, 4);
            *arg1 += 4;
            arg2->unk14 |= 0x1000;
            arg2->unk2C->unk69 = 1;
            arg2->unk2C->unk05 = 1;
            arg2->unk2C->unk60 = arg2->unk2C->unk3C =
                func_801496C8(func_80147460(arg2->unk38->points[0]->x - arg2->unk38->points[1]->x,
                                            arg2->unk38->points[0]->z - arg2->unk38->points[1]->z));
        } else {
            func_80139D70(sprintf(D_8025D578, D_80109420));
        }
        return 1;
    }
    if (arg0 == 0x5F) {
        if (arg2 != NULL) {
            if (arg2->unk2C == NULL) {
                arg2->unk2C = func_8013FCDC(0x98, 1, D_801090B8);
            } else {
                func_80139D70(sprintf(D_8025D578, D_801090D0));
                func_8013FBC0(arg2->unk2C, 0x98);
            }
            memcpy(&arg2->unk2C->unk6C, *arg1, 4);
            *arg1 += 4;
            memcpy(&arg2->unk2C->unk1C, *arg1, 4);
            *arg1 += 4;
            memcpy(&arg2->unkF0, *arg1, 4);
            *arg1 += 4;
            memcpy(&arg2->unk2C->unk34, *arg1, 4);
            *arg1 += 4;
            if (arg2->unk2C->unk34 != 0.0f) {
                arg2->unk2C->unk6A = 1;
            }
            arg2->unk14 |= 0x3000;
            arg2->unk2C->unk69 = 1;
            arg2->unk2C->unk68 = 1;
            arg2->unk2C->unk05 = 1;
            arg2->unk2C->unk60 = arg2->unk2C->unk3C =
                func_801496C8(func_80147460(arg2->unk38->points[0]->x - arg2->unk38->points[1]->x,
                                            arg2->unk38->points[0]->z - arg2->unk38->points[1]->z));
        } else {
            func_80139D70(sprintf(D_8025D578, D_80109454));
        }
        return 1;
    }
    if (arg0 == 0xA6) {
        f32 temp;

        memcpy(&arg2->pos, *arg1, 0xC);
        *arg1 += 0xC;
        temp = D_801EFCF4;
        if (arg2->parent != NULL) {
            arg2->pos.x += arg2->parent->pos.x;
            arg2->pos.y += arg2->parent->pos.y;
            arg2->pos.z += arg2->parent->pos.z;
        }
        arg2->prevPos = arg2->pos;
        func_8017D21C((Actor_8018315C *)arg2, temp);
        return 1;
    }
    if (arg0 == 0x6B) {
        memcpy(sp18, *arg1, 2);
        *arg1 += 2;
        memcpy(sp28, *arg1, 0xC);
        *arg1 += 0xC;
        func_80182F64((Platform *)arg2, sp28[0], sp28[1], sp28[2], (s16)sp18[0]);
        return 1;
    }
    if (arg0 == 0xA7) {
        memcpy(sp18, *arg1, 2);
        *arg1 += 2;
        arg2->unk38->unk57 = sp18[0];
        arg2->unk38->unk56 = sp18[0];
        arg2->pos = *(Vec3f *)arg2->unk38->points[(s16)sp18[0]];
        arg2->prevPos = arg2->pos;
        arg2->unk38->unk50 = arg2->unk38->points[(s16)sp18[0]]->unk0C;
        return 1;
    }
    if (arg0 == 0x6C) {
        memcpy(&arg2->unk1C, *arg1, 4);
        *arg1 += 4;
        return 1;
    }
    if (arg0 == 0x6D) {
        if (arg2->unk38 == NULL) {
            arg2->unk38 = func_8013FCDC(0x5C, 1, D_80108D34);
        }
        memcpy(&arg2->unk38->unk58, *arg1, 4);
        *arg1 += 4;
        return 1;
    }
    return 0;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80182090/D_80109488.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80182090/D_80109494.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80182090/D_801094A0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80182090/D_801094A8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80182090/D_801094DC.s")

s32 func_80188A5C(s16 arg0, u8 **arg1, Actor_80188A5C *arg2) {
    u16 sp18[8];
    Unk82 *p;
    s32 i;
    s32 j;
    u8 v;

    if (arg0 == 0xC0) {
        if (arg2->unk148 != NULL) {
            if (arg2->unk148->unk18 != NULL) {
                arg2->unk15C = func_8013FCDC(0x50, 1, D_80109488);
                func_80133900(arg2->unk80);
            }
        }
        func_80133998(arg2->unk80, 0, 1, 0, 0);
    }
    if (arg0 == 0xA4) {
        arg2->unkA8 |= 0x200000;
        return 1;
    }
    if (arg0 == 0x5C) {
        memcpy(sp18, *arg1, 2);
        *arg1 += 2;
        if (D_801EFD44 == 0x62) {
            for (i = 0; i < (s16)sp18[0]; i++) {
                func_8017CF00(arg2);
            }
        } else if (D_801EFD44 == 0xA2) {
            for (i = 0; i < (s16)sp18[0]; i++) {
                func_801B922C(D_801EFCE8);
            }
        }
        return 1;
    }
    if (arg0 == 0x64) {
        arg2->unk14 |= 4;
        func_80141720(&arg2->unk160);
        return 1;
    }
    if (arg0 == 0x65) {
        arg2->unk24 = func_8013FCDC(0x10, 1, D_80109494);
        memcpy(sp18, *arg1, 2);
        *arg1 += 2;
        if (sp18[0] & 1) {
            arg2->unk14 |= 0x100;
        }
        if (sp18[0] & 2) {
            arg2->unk14 |= 0x40000;
        }
        if (sp18[0] & 4) {
            arg2->unk14 |= 0x80000;
        }
        memcpy(arg2->unk24, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->unk24->unk04, *arg1, 4);
        *arg1 += 4;
        memcpy(D_80297C18, *arg1, 8);
        *arg1 += 8;
        func_80151FD0(&arg2->unk24->unk04, (s32)arg2->unk24->unk04, (u8 *)&D_80297C10 + 8, 1);
        return 1;
    }
    if (arg0 == 0xC8) {
        memcpy(sp18, *arg1, 6);
        *arg1 += 6;
        arg2->unk24->unk0E = sp18[0];
        arg2->unk24->unk08 = (s16)sp18[1];
        arg2->unk24->unk0C = sp18[2];
        return 1;
    }
    if (arg0 == 0x9D) {
        arg2->unkA8 |= 1;
        return 1;
    }
    if (arg0 == 0x66) {
        arg2->unk14 |= 0x20;
        return 1;
    }
    if (arg0 == 0x6A) {
        memcpy(sp18, *arg1, 2);
        *arg1 += 2;
        if (D_801EFD44 == 0x62) {
            v = sp18[0];
            for (j = 0; j < arg2->unk148->unk0C->unk14->numPolys; j++) {
                /* (j << 7) - (j << 3) == j * 0x78.  Written with shifts because
                 * fold() canonicalises PLUS_EXPR(ptr, MULT_EXPR) by swapping the
                 * multiply to the front, which emits "addu $v0,$a0,$v0"; the ROM
                 * has "addu $v0,$v0,$a0". */
                ((PolyInfo *)((u8 *)arg2->unk160 + ((j << 7) - (j << 3))))->unk74 = v;
            }
        } else {
            D_801EFCF0->unk24 = sp18[0];
        }
        return 1;
    }
    if (arg0 == 0x6F) {
        memcpy(arg2->unk6C, *arg1, 2);
        *arg1 += 2;
        return 1;
    }
    if (arg0 == 0x82) {
        p = func_8013FCDC(0xC, 1, D_801094A0);
        p->unk08 = arg2;
        arg2->unk14 |= 4;
        p->unk00 = 0;
        func_80141720(&arg2->unk160);
        func_8018E610(p);
    }
    if (arg0 == 0x79) {
        if (arg2->unk38 == NULL || arg2->unk38->numPoints == 0) {
            memcpy(arg2->unk13C, *arg1, 0xC);
            *arg1 += 0xC;
        } else {
            func_80139D70(sprintf(D_8025D578, D_801094A8, D_802904D0));
        }
        return 1;
    }
    if (arg0 == 0x7A) {
        arg2->unk30 = func_8013FCDC(0x28, 1, D_801094DC);
        memcpy(arg2->unk30->unk0C, *arg1, 0xC);
        *arg1 += 0xC;
        memcpy(&arg2->unk30->unk18, *arg1, 2);
        *arg1 += 2;
        memcpy(&arg2->unk30->unk1C, *arg1, 2);
        *arg1 += 2;
        arg2->unk30->unk1A = 1;
        return 1;
    }
    return 0;
}

