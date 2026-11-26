#include "common.h"

typedef struct Vec3 { f32 x; f32 y; f32 z; } Vec3;
typedef struct Quat { f32 unk00; f32 unk04; f32 unk08; f32 unk0C; } Quat;

typedef struct Mode {
    /* 0x00 */ u8  unk00[2];
    /* 0x02 */ s8  unk02;      /* lb 0x2($v0) at 0x8016EE14 */
    /* 0x03 */ u8  unk03;
    /* 0x04 */ s16 unk04;
    /* 0x06 */ s16 unk06;
    /* 0x08 */ u8  unk08;
    /* 0x09 */ u8  unk09;
} Mode;

typedef struct Seg {
    /* 0x00 */ s16 unk00;
    /* 0x02 */ s16 unk02;
    /* 0x04 */ f32 unk04;
    /* 0x08 */ u8  unk08[4];
} Seg;                                     /* 0x0C */

typedef struct Ctx {                       /* Scene.unk0DC */
    /* 0x00 */ u8  unk00[2];
    /* 0x02 */ s16 unk02;
    /* 0x04 */ s32 unk04;
    /* 0x08 */ s32 unk08;
    /* 0x0C */ f32 unk0C;
    /* 0x10 */ s16 unk10;
    /* 0x12 */ u8  unk12[0x36];
    /* 0x48 */ struct Seg *unk48;
    /* 0x4C */ f32 unk4C;
} Ctx;

typedef struct Cam {                       /* Scene.unk0D0 */
    /* 0x00 */ f32 unk00;
    /* 0x04 */ u8  unk04[4];
    /* 0x08 */ f32 unk08;
    /* 0x0C */ f32 unk0C;
    /* 0x10 */ u8  unk10[0x18];
    /* 0x28 */ f32 unk28;
    /* 0x2C */ u8  unk2C[0x20];
    /* 0x4C */ f32 unk4C;
} Cam;
/* Cam is also read as a f32 array: [2]=unk08, [3]=unk0C, [0x13]=unk4C */

typedef struct Path {
    /* 0x00 */ f32 unk00;      /* lwc1 0x0($v1) at 0x8016EBC8 */
    /* 0x04 */ f32 unk04;
    /* 0x08 */ f32 unk08;
    /* 0x0C */ u8  unk0C[0x68];
    /* 0x74 */ u8  unk74;
} Path;

/* Verbatim from src/code_8014A5C0.c (matched), except that its pad02[0xA] is
 * split into the named s8 fields this function reads. Size 0x60 and alignment
 * 4 are unchanged -- that file's comment says the alignment is load-bearing.
 * The ROM holds &D_801E7530[0].unk01 in $t1 and reads unk03/unk07/unk08/unk09/
 * unk0A at +2/+6/+7/+8/+9 off it, which is why they cannot be separate globals. */
typedef struct Sub7530 {
    /* 0x00 */ s8  unk00;
    /* 0x01 */ s8  unk01;
    /* 0x02 */ u8  pad02;
    /* 0x03 */ s8  unk03;
    /* 0x04 */ u8  pad04[3];
    /* 0x07 */ s8  unk07;
    /* 0x08 */ s8  unk08;
    /* 0x09 */ s8  unk09;
    /* 0x0A */ s8  unk0A;
    /* 0x0B */ u8  pad0B;
    /* 0x0C */ s16 unk0C;
    /* 0x0E */ s16 unk0E;
    /* 0x10 */ u8  unk10;
    /* 0x11 */ u8  pad11[3];
    /* 0x14 */ s32 pad14[0x12];
    /* 0x5C */ s16 unk5C;
    /* 0x5E */ s16 unk5E;
} Sub7530;                                     /* 0x60 */
extern Sub7530 D_801E7530[];

typedef struct Ply {                       /* *D_802900E0 */
    /* 0x00 */ u8   unk00[0x54];
    /* 0x54 */ Ctx *unk54;
    /* 0x58 */ u8   unk58[0xE4];
    /* 0x13C */ f32 unk13C;                /* case 31: lwc1 0x13C($v0) at 0x8016DC40 */
} Ply;

/* the nested list walked by case 42: an outer list at D_802993A0 whose nodes
 * each carry an inner list (sentinel at +8, first element at +0xC). */
/* 0x300-stride records based at the TRUE array start 0x802996E8 (already in
 * linker_scripts/hardcoded_syms.txt).  The waves that built this file anchored
 * at 0x80299700 = 996E8 + 0x18, i.e. INSIDE record 0, and named members
 * accordingly; the ROM's own C started at 996E8 and its anchor materializations
 * (lui 0x802A / addiu -0x6918) plus member displacements (+0x34 for the Vec3,
 * tools/imm rows 8016F7FC/801700C0/801700C4) prove it.  Every member here is
 * the old name + 0x18; all addresses are byte-identical either way (996E8+0x34
 * == 99700+0x1C for every i, stride unchanged). */
/* the same Obj list already recovered in src/code_8011AB30.c: next at 0x00,
 * kind at 0x18, position Vec3 at 0xB4. */
typedef struct Obj {
    /* 0x000 */ struct Obj *next;
    /* 0x004 */ u8   unk004[0x14];
    /* 0x018 */ s32  unk018;
    /* 0x01C */ u8   unk01C[0x98];
    /* 0x0B4 */ Vec3 unk0B4;
} Obj;

typedef struct Rec {
    /* 0x000 */ u8   pad000[0x22];
    /* 0x022 */ s8   unk022;                 /* was spelled unk00A off the 99700 anchor */
    /* 0x023 */ u8   pad023[0x0D];
    /* 0x030 */ f32  unk030;                 /* was unk018 */
    /* 0x034 */ Vec3 unk034;                 /* was unk01C -- the imm-row member */
    /* 0x040 */ u8   pad040[0x238];
    /* 0x278 */ s16  unk278;                 /* was unk260 */
    /* 0x27A */ u8   pad27A[2];
    /* 0x27C */ u32  unk27C;                 /* was unk264 */
    /* 0x280 */ u8   pad280[0x80];   /* was pad268[0x98]: base moved -0x18, record still ends 0x300 */
} Rec;                                     /* 0x300 */

typedef struct INode {
    /* 0x00 */ struct INode *prev;
    /* 0x04 */ struct INode *next;
    /* 0x08 */ u8   unk08[5];
    /* 0x0D */ s8   unk0D;
    /* 0x0E */ u8   unk0E;
    /* 0x0F */ u8   unk0F;
    /* 0x10 */ u8   unk10[0x14];
    /* 0x24 */ Vec3 pos;
} INode;

typedef struct ONode {
    /* 0x00 */ struct ONode *prev;
    /* 0x04 */ struct ONode *next;
    /* 0x08 */ INode        *inner;
    /* 0x0C */ INode        *first;
    /* 0x10 */ u8            unk10[0xA8];
    /* 0xB8 */ s32           count;
    /* 0xBC */ u8            unkBC[4];
    /* 0xC0 */ Vec3          centre;
    /* 0xCC */ f32           radius;
} ONode;

typedef struct Prop {                      /* the two D_80290140 entries */
    /* 0x00 */ u8   unk00[0x0C];
    /* 0x0C */ Vec3 unk0C;
    /* 0x18 */ s16  unk18;
    /* 0x1A */ s16  unk1A;
    /* 0x1C */ u8   unk1C[0x10];
    /* 0x2C */ s16  unk2C;
    /* 0x2E */ s16  unk2E;
} Prop;

typedef struct Plane {
    /* 0x00 */ f32 a;
    /* 0x04 */ f32 b;
    /* 0x08 */ f32 c;
    /* 0x0C */ f32 d;
} Plane;

typedef struct Ctl {                       /* Scene.unk0D8, and *D_8029FA50 */
    /* 0x000 */ Path *unk000;
    /* 0x004 */ u8   unk004[0x19];
    /* 0x01D */ u8   unk01D;
    /* 0x01E */ u8   unk01E[0x44];
    /* 0x062 */ u8   unk062;
    /* 0x063 */ u8   unk063[0xD];
    /* 0x070 */ f32  unk070;
    /* 0x074 */ f32  unk074;
    /* 0x078 */ u8   unk078[0x100];

    /* 0x178 */ u32  unk178;
    /* 0x17C */ u32  unk17C;
    /* 0x180 */ u32  unk180;
    /* 0x184 */ u32  unk184;
    /* 0x188 */ u8   unk188;
    /* 0x189 */ u8   unk189;
    /* 0x18A */ u8   unk18A;
} Ctl;

typedef struct Actor {                     /* *D_8029020C */
    /* 0x000 */ s32  unk000;
    /* 0x004 */ u8   pad004[0x28];
    /* 0x02C */ s16  unk02C;
    /* 0x02E */ u8   pad02E[0x0E];
    /* 0x03C */ Vec3 unk03C;
    /* 0x048 */ u8   pad048[0x18];
    /* 0x060 */ Vec3 unk060;
    /* 0x06C */ u8   pad06C[0x74];
    /* 0x0E0 */ Ctl *unk0E0;
    /* 0x0E4 */ u8   pad0E4b[0x14];
    /* 0x0F8 */ Vec3 unk0F8;
    /* 0x104 */ u8   pad104[0x60];
    /* 0x164 */ s32  unk164;
} Actor;

/* Every D_8029 03xx symbol this function touches is a member of this one
 * object, not a free-standing global -- 0x80290300 is flags, 0x8029030C is
 * unk034, 0x80290374 is unk09C, 0x802903AC is unk0D4. The ROM proves it:
 * at 0x801716F4 it holds &unk068 in $s0 and reaches the base as -0x68.
 * Offsets 0x028/0x034/0x09C/0x0D4/0x0D8 agree with the Scene already
 * recovered in src/code_8011AB30.c. */
typedef struct Scene {
    /* 0x000 */ u8    unk000[0x24];
    /* 0x024 */ s16   unk024;
    /* 0x026 */ s16   unk026;
    /* 0x028 */ u32   flags;
    /* 0x02C */ struct Scene *unk02C;   /* World* in src/code_8011AB30.c */
    /* 0x030 */ f32   unk030;
    /* 0x034 */ Vec3  unk034;
    /* 0x040 */ Vec3  unk040;
    /* 0x04C */ u8    unk04C[0xC];
    /* 0x058 */ Vec3  unk058;
    /* 0x064 */ u8    unk064[4];
    /* 0x068 */ f32   unk068;
    /* 0x06C */ u8    unk06C[4];
    /* 0x070 */ f32   unk070;
    /* 0x074 */ f32   unk074;
    /* 0x078 */ f32   unk078;
    /* 0x07C */ f32   unk07C;
    /* 0x080 */ u8    unk080[4];
    /* 0x084 */ f32   unk084;
    /* 0x088 */ f32   unk088;
    /* 0x08C */ f32   unk08C;
    /* 0x090 */ u8    unk090[0xC];
    /* 0x09C */ Quat  unk09C;
    /* 0x0AC */ u8    unk0AC[0x10];
    /* 0x0BC */ Vec3  unk0BC;
    /* 0x0C8 */ u8    unk0C8[4];
    /* 0x0CC */ f32  *unkCC;
    /* 0x0D0 */ Cam  *unk0D0;
    /* 0x0D4 */ Mode *unk0D4;
    /* 0x0D8 */ Ctl  *unk0D8;
    /* 0x0DC */ Ctx  *unk0DC;
} Scene;

typedef struct SfxSlot {
    /* 0x00 */ s32 handle;
    /* 0x04 */ s32 unk04;
    /* 0x08 */ s32 vol;
    /* 0x0C */ u8  pad0C[4];
    /* 0x10 */ s16 unk10;
    /* 0x12 */ u8  pad12[0xA];
} SfxSlot;                                 /* 0x1C */

typedef struct Pad190 {
    /* 0x000 */ u8  pad000[4];
    /* 0x004 */ f32 unk004;
    /* 0x008 */ u8  pad008[0x12];
    /* 0x01A */ u8  unk01A;
    /* 0x01B */ u8  unk01B;
    /* 0x01C */ u8  unk01C;
    /* 0x01D */ u8  pad01D[2];
    /* 0x01F */ u8  unk01F;
    /* 0x020 */ u8  pad020[9];
    /* 0x029 */ u8  unk029;
    /* 0x02A */ u8  pad02A[0xC];
    /* 0x036 */ u8  unk036;    /* lbu D_801FAAC6 at 0x8016C380 */
    /* 0x037 */ u8  unk037;    /* lbu D_801FAAC7 at 0x8016C394 */
    /* 0x038 */ u8  unk038;
    /* 0x039 */ u8  unk039;
    /* 0x03A */ u8  unk03A;
    /* 0x03B */ u8  unk03B;
    /* 0x03C */ u8  pad03C[0x19];
    /* 0x055 */ u8  unk055;
    /* 0x056 */ u8  unk056;
    /* 0x057 */ u8  unk057;
    /* 0x058 */ u8  pad058[8];
    /* 0x060 */ u8  unk060;
    /* 0x061 */ u8  unk061;     /* sb D_801FAAF1 at 0x8016BCB4 */
    /* 0x062 */ u8  pad062[7];
    /* 0x069 */ u8  unk069;
    /* 0x06A */ u8  pad06A[0x7E];
    /* 0x0E8 */ s32 unk0E8;    /* sw D_801FAB78 at 0x8016D874 -- a word store,
                                * so Pad190's alignment becomes 4; sizeof is
                                * still 0x190 and the guard below checks it. */
    /* 0x0EC */ u8  pad0EC[0xA4];
} Pad190;                                  /* 0x190 */

typedef struct Pcl {
    /* 0x00 */ u8   unk00[0x28];
    /* 0x28 */ u32  unk28;
    /* 0x2C */ u8   unk2C[0x44];
    /* 0x70 */ f32  unk70;
    /* 0x74 */ u8   unk74[0x5C];
    /* 0xD0 */ struct Mat *unk0D0;
} Pcl;

typedef struct Mat {
    /* 0x00 */ u8  unk00[0x18];
    /* 0x18 */ f32 unk18;
} Mat;

/* *D_802900C8 -- the actor the camera is following. Offsets recovered from
 * case 40 only; large gaps are still unknown. */
typedef struct Rig {                       /* Ent.unkD8 -- same record shape
                                            * as Ctl; case 40 reads +0x188 */
    /* 0x000 */ u8   unk000[0x7C];
    /* 0x07C */ Vec3 unk07C;
    /* 0x088 */ u8   unk088[0xC];
    /* 0x094 */ f32  unk094;
    /* 0x098 */ u8   unk098[0xF0];
    /* 0x188 */ u8   unk188;
    /* 0x189 */ u8   unk189;
    /* 0x18A */ u8   unk18A;
} Rig;

typedef struct Ent {
    /* 0x00 */ u8    unk00[0x28];
    /* 0x28 */ u32   unk28;
    /* 0x2C */ u8    unk2C[8];
    /* 0x34 */ Vec3  unk34;
    /* 0x40 */ u8    unk40[0x18];
    /* 0x58 */ f32   unk58;
    /* 0x5C */ f32   unk5C;
    /* 0x60 */ f32   unk60;
    /* 0x64 */ u8    unk64[0x18];
    /* 0x7C */ f32   unk7C;
    /* 0x80 */ u8    unk80[8];
    /* 0x88 */ f32   unk88;
    /* 0x8C */ u8    unk8C[0x10];
    /* 0x9C */ Quat  unk9C;
    /* 0xAC */ u8    unkAC[0x1C];
    /* 0xC8 */ struct Ent *unkC8;
    /* 0xCC */ u8    unkCC[4];
    /* 0xD0 */ f32  *unkD0;
    /* 0xD4 */ u8    unkD4[4];
    /* 0xD8 */ struct Rig *unkD8;
    /* 0xDC */ Ctx  *unkDC;
} Ent;

/* Aggregate proven by codegen, not adjacency: at four call sites the ROM
 * materialises the address once (la) and loads it TWICE for args 9/10 of
 * func_8015F910 (e.g. 0x8016D124-30). A plain global scalar is exempt from
 * the outgoing-arg store's invalidation (fixed SYMBOL_REF) and cse folds the
 * pair to one load; only a MEM_IN_STRUCT_P load loses the exemption and
 * reloads. So 0x80290094 and 0x802900A8 are members of an aggregate. The
 * base is NOT constrained by codegen (never formed bare); 0x80290000 is a
 * placeholder until some site proves the real extent. */
typedef struct Gbl {
    /* 0x00 */ u8    unk00[0x94];
    /* 0x94 */ void *unk94;
    /* 0x98 */ u8    unk98[0x10];
    /* 0xA8 */ void *unkA8;
    /* 0xAC */ u8    unkAC[0x1C];
    /* 0xC8 */ struct Ent *unkC8;  /* D_802900C8 -- case 40 RELOADS it at
                                    * 0x8016FBCC/FD50/FEA0/...; a fixed scalar
                                    * would stay cached across those pointer
                                    * stores, a member cannot. */
    /* 0xCC */ u8    unkCC[0x10];
    /* 0xDC */ s16   unkDC;     /* head RMW: la $s0 + lh/sh 0($s0), 8016A708 */
    /* 0xDE */ u8    padDE[2];
    /* 0xE0 */ struct Ply *unkE0;
    /* 0xE4 */ f32   unkE4;     /* la + lwc1 0($reg) at 8016DF74/8016E048 */
    /* 0xE8 */ u8    padE8[0x1D0 - 0xE8];
    /* 0x1D0 */ s32  unk1D0;    /* was the scalar D_802901D0 (2026-10-30b): as a
                                 * MEMBER its load keeps its place after case 30's
                                 * D_801FAA90[i].unk0E8 store (varying in-struct
                                 * store vs in-struct load = possible alias in
                                 * gcc-2.7), landing in $v1 right before the test
                                 * so case 16's tail cross-jumps to 0x8016D88C. */
} Gbl;
extern Gbl D_80290000;

/* Same evidence class at 0x8028FBDC: the head's decrement is la $a0,
 * D_8028FBDC; lh 0($a0); sh 0($a0) -- a plain scalar folds both (microtest
 * mt_rmw.c), only a member keeps the address pseudo. Base/extent provisional;
 * no matched TU touches 0x8028FBD8..0x8028FBF0. FBFA/FC04 stay free scalars
 * (the ROM folds them at 8016A7B8/8016A7C0). */
typedef struct Tmr {
    /* 0x00 */ s16 unk00;       /* D_8028FBD8 */
    /* 0x02 */ s16 unk02;
    /* 0x04 */ s16 unk04;       /* D_8028FBDC */
    /* 0x06 */ u8  pad06[2];
    /* 0x08 */ s32 unk08;       /* D_8028FBE0 */
    /* 0x0C */ u8  pad0C[6];
    /* 0x12 */ s16 unk12;       /* D_8028FBEA */
    /* 0x14 */ s8  unk14;      /* D_8028FBEC: la + lb 0x0($s1), 0x8016CD18 */
    /* 0x15 */ u8  pad15;
    /* 0x16 */ s16 unk16;       /* D_8028FBEE */
    /* 0x18 */ u8  pad18[8];
    /* 0x20 */ s16 unk20;       /* D_8028FBF8: case 0 opens by putting &it in
                                 * $s1 (0x8016ACBC) and works off that base. */
    /* 0x22 */ u8  unk22;       /* D_8028FBFA: sec39 RMWs it via la+lbu/sb
                                 * 0($s2) -- member form (2 refs; a scalar
                                 * folds at 2). NB: 0x8028FBFB is declared
                                 * `extern u8` by three matched TUs; same
                                 * Aud/Hud situation as code_8011AB30.c
                                 * documents -- single-ref sites cannot see
                                 * the difference, revision deferred. */
    /* 0x23 */ u8  unk23;       /* D_8028FBFB -- and the deferral above is now
                                 * settled: the ROM holds &it in $a1 and does
                                 * lbu/sb 0($a1) across 0x8016A7D0..0x8016A820,
                                 * which only a member produces. */
} Tmr;
extern Tmr D_8028FBD8;

/* D_8029F5C4/C8 are adjacent, and the ROM's load of C8 at 0x8016AAA0 does NOT
 * hoist above the `unk0D8->unk074 = ...` store at 0x8016AA98 -- which a fixed
 * scalar at a SYMBOL_REF is free to do, being exempt from a varying struct
 * store. A MEM_IN_STRUCT_P load loses that exemption. */
typedef struct Flg {
    /* 0x00 */ f32 unk00;      /* D_8029F5C4 */
    /* 0x04 */ s8  unk04;      /* D_8029F5C8 */
} Flg;
extern Flg D_8029F5C4;

extern Prop   *D_80290140[2];
extern Vec3    D_8029F398[];
extern f32     D_801EEC00;
extern Obj     D_802904D4;
extern Rec     D_802996E8[];
extern Actor  *D_8029020C;
extern ONode   D_802993A0;
extern ONode  *D_802993A4;
extern s32     D_8029013C;
extern Vec3    D_802900CC;
extern s16     D_802900D8;   /* lh at 0x8016FCB0 */
extern Pad190  D_801FAA90[];
extern s32     D_8028FC04;
f32 sqrtf(f32);
extern u8      D_80202218;
extern Scene   D_802902D8;
extern Scene   D_8029F978;
extern SfxSlot D_8029014C[];
extern Vec3    D_801ED3C4;
extern s32     D_802004E0;
extern s32     D_80147000_dummy;
s32  func_80147000(s32 arg0);
void func_801785E0(void *a, s32 b, s32 c, Vec3 *d, s32 e);
s32  func_8015C4C8(void);

/* Size guards. Several of these are indexed with a hard-coded stride by the
 * ROM (Pad190 by D_80202218, Rec by the D_801F0198 loop, Seg by Ctx.unk02),
 * so a field edit that changes sizeof() silently corrupts every index. These
 * fail the build instead. A negative array size is the C89 way to assert. */
typedef char sz_Sub[sizeof(Sub7530) == 0x60 ? 1 : -1];
typedef char sz_Seg[sizeof(Seg)    == 0x00C ? 1 : -1];
typedef char sz_Rec[sizeof(Rec)    == 0x300 ? 1 : -1];
typedef char sz_Pad[sizeof(Pad190) == 0x190 ? 1 : -1];
typedef char sz_Sfx[sizeof(SfxSlot)== 0x01C ? 1 : -1];
