#include "common.h"

/* Object 0x80165340-0x801779BC, rodata run 29 (pair 0x80107710).  The largest
 * of the five objects carved out of the main1d blob -- 35 functions, 0x12680
 * bytes.  -O2, measured: no `addu $fp,$sp,$zero` anywhere in the object.
 *
 * Lower seam: FILL, eight bytes of ASCII "      0 " at 0x80165338, after
 * func_80165230's jr $ra and its delay slot.  Upper seam: FILL, the one
 * non-zero word 0x00000300 at 0x801779BC.  Both are proofs; the derivation
 * and the rcsid-run partition behind them are in notes/MAIN1D_CARVE.md.
 */

/* 45 bytes per row.  The row scale is synthesized as (x*3)<<4 - (x*3), which
 * is how cc1 multiplies by 45; a 45-byte row is what makes arg0 the row. */
extern u8 D_801EEC44[][45];

typedef struct Sub {
    /* 0x00 */ u8  pad00[0x70];
    /* 0x70 */ f32 unk70;
} Sub;

/* ---- func_8016A058: its types, the objects it touches, its prototypes ----
 * Only the members that function reads or writes are named.  Constructs that
 * are not recovered source are tagged ODDITY: and listed in its header. */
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

/* the same Obj list already recovered in src/code_8011AB30.c: next at 0x00,
 * kind at 0x18, position Vec3 at 0xB4. */
typedef struct Obj {
    /* 0x000 */ struct Obj *next;
    /* 0x004 */ u8   unk004[0x14];
    /* 0x018 */ s32  unk018;
    /* 0x01C */ u8   unk01C[0x98];
    /* 0x0B4 */ Vec3 unk0B4;
} Obj;

/* The 0x300-byte records of the array at 0x802996E8 (the base
 * linker_scripts/hardcoded_syms.txt already names): the ROM forms it as
 * `lui 0x802A / addiu -0x6918` and reaches the Vec3 at +0x34 off it
 * (0x8016F7FC, 0x801700C0).
 * ODDITY: offsets 0x30 / 0x34 are Scene's unk030 / unk034 and case 40 compares
 * a record's address with the Ent pointer, so Rec, Ent and Scene are probably
 * one type; declared separately here. */
typedef struct Rec {
    /* 0x000 */ u8   pad000[0x22];
    /* 0x022 */ s8   unk022;
    /* 0x023 */ u8   pad023[0x0D];
    /* 0x030 */ f32  unk030;
    /* 0x034 */ Vec3 unk034;
    /* 0x040 */ u8   pad040[0x238];
    /* 0x278 */ s16  unk278;
    /* 0x27A */ u8   pad27A[2];
    /* 0x27C */ u32  unk27C;
    /* 0x280 */ u8   pad280[0x80];
} Rec;                                     /* 0x300 */

/* The nested list walked by cases 42 and 44: an outer list at D_802993A0
 * whose nodes each carry an inner list (sentinel at +8, first element at
 * +0xC). */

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

    /* 0x178 */ Sub *unk178;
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

/* *D_802900C8 (Gbl.unkC8).  Offsets recovered from case 40 only.
 * ODDITY: every offset named in Ent is one Scene has (0x28 flags, 0x34, 0x58,
 * 0x7C, 0x88, 0x9C, 0xD0, 0xD8, 0xDC) and case 40 passes an Ent where a
 * Scene * is expected; Rig likewise repeats Ctl (+0x188..0x18A).  They are
 * probably Scene and Ctl.  Declared separately, unifying them is unmeasured. */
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

/* ODDITY: PLACEHOLDER AGGREGATE.  What the ROM shows is that the named
 * members are struct members and not scalars: at four call sites it forms the
 * address once (la) and loads it TWICE for args 9/10 of func_8015F910 (e.g.
 * 0x8016D124..30).  A plain global scalar is exempt from the outgoing-arg
 * store's invalidation (fixed SYMBOL_REF) and cse folds the pair to one load;
 * only a MEM_IN_STRUCT_P load loses the exemption and reloads.  So 0x80290094
 * and 0x802900A8 are members of SOME aggregate, and the per-member notes
 * below are the same class of evidence.  What the ROM does NOT show is this
 * struct: no instruction forms 0x80290000, that address lies inside the
 * 0x40-byte blob splat labels D_8028FFD4, and nothing ties these members to
 * one another.  The base, the extent and whether this is one object or
 * several are not established; `D_80290000` is defined for the link by a
 * placeholder entry in linker_scripts/symbol_addrs.txt. */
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
    /* 0x1D0 */ s32  unk1D0;    /* D_802901D0.  As a
                                 * member its load keeps its place after case 30's
                                 * D_801FAA90[i].unk0E8 store (varying in-struct
                                 * store vs in-struct load = possible alias in
                                 * gcc-2.7), landing in $v1 right before the test
                                 * so case 16's tail cross-jumps to 0x8016D88C. */
} Gbl;
extern Gbl D_80290000;

/* ODDITY: an aggregate whose base and extent are provisional.  The evidence
 * is per member and of the same class as Gbl's: the head's decrement is
 * `la $a0,D_8028FBDC; lh 0($a0); sh 0($a0)`, where a plain scalar folds both
 * accesses and only a member keeps the address pseudo.  0x8028FBD8 is the
 * lowest member seen, not a base the ROM forms for the whole.  No other
 * matched file touches 0x8028FBD8..0x8028FBF0; D_8028FC04 is a scalar (the
 * ROM folds it at 0x8016A7C0). */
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
    /* 0x22 */ u8  unk22;       /* D_8028FBFA: case 39 reads and writes it
                                 * via la + lbu/sb 0($s2) -- member form (a
                                 * scalar folds both). */
    /* 0x23 */ u8  unk23;       /* D_8028FBFB: the ROM holds &it in $a1 and
                                 * does lbu/sb 0($a1) across 0x8016A7D0..
                                 * 0x8016A820, which only a member produces.
                                 * Three matched files declare 0x8028FBFB as
                                 * its own `extern u8`; a site that touches it
                                 * once per block cannot see the difference
                                 * (the Aud/Hud situation code_8011AB30.c
                                 * documents). */
} Tmr;
extern Tmr D_8028FBD8;

/* D_8029F5C4/C8 are adjacent, and the ROM's load of C8 at 0x8016AAA0 does NOT
 * hoist above the `unk0D8->unk074 = ...` store at 0x8016AA98 -- which a fixed
 * scalar at a SYMBOL_REF is free to do, being exempt from a varying struct
 * store.  A MEM_IN_STRUCT_P load loses that exemption.
 * ODDITY: that shows C8 is a member; the two-member extent is an assumption. */
typedef struct Flg {
    /* 0x00 */ f32 unk00;      /* D_8029F5C4 */
    /* 0x04 */ s8  unk04;      /* D_8029F5C8 */
} Flg;
extern Flg D_8029F5C4;

extern Scene D_802902D8;
extern Scene D_8029F978;

/* The `Aud` object of src/code_8011AB30.c (0x8028FA00; one symbol out to at
 * least +0x17C, shown there by use_related_value address arithmetic).
 * func_80160EFC forms &D_8028FA00 as `addiu $a0,$s0,-0x13C` off a register
 * holding 0x8028FB3C, so +0x13C/+0x140 are members too; +0x13C is an f32 here
 * (swc1 at 0x8016DC70).  Only the members this function touches are named. */
typedef struct Aud {
    /* 0x000 */ Vec3  pos;
    /* 0x00C */ u8    pad00C[0xBC];
    /* 0x0C8 */ Vec3 *unk0C8;
    /* 0x0CC */ u8    pad0CC[4];
    /* 0x0D0 */ Vec3 *unk0D0;
    /* 0x0D4 */ u8    pad0D4[0x68];
    /* 0x13C */ f32   unk13C;
    /* 0x140 */ s16   unk140;
} Aud;
extern Aud D_8028FA00;

/* The 0x1C-byte save slot, as declared in src/code_8011C7F0.c (matched). */
typedef struct SaveSlot {
    /* 0x00 */ u8  unk00;
    /* 0x01 */ u8  unk01;
    /* 0x02 */ u8  unk02;
    /* 0x03 */ u8  pad03[1];
    /* 0x04 */ s32 unk04;
    /* 0x08 */ s32 unk08;
    /* 0x0C */ s32 unk0C;
    /* 0x10 */ u8  unk10;
    /* 0x11 */ u8  unk11;
    /* 0x12 */ u8  unk12;
    /* 0x13 */ u8  unk13;
    /* 0x14 */ u8  pad14[4];
    /* 0x18 */ s16 unk18;
    /* 0x1A */ s16 unk1A;
} SaveSlot;                                    /* 0x1C */

extern s16      D_801E7460;
extern s16      D_801E7462;
extern SaveSlot D_801EAA44[];
extern s16      D_801EAB24;
extern s32      D_801EC740;
extern Vec3     D_801ED3C4;
extern Quat     D_801ED3E0;
extern f32      D_801ED680;
extern void     *D_801EEBD0;
extern void     *D_801EEBD4;
extern s16      D_801EEBF2;
extern s32      D_801EEBF4;
extern f32      D_801EEC00;
extern f32      D_801EEC04;
extern f32      D_801EEC14;
extern f32      D_801EEC40;
extern f32      D_801EF43C;
extern f32      D_801EF440;
extern f32      D_801EF444;
extern f32      D_801EF448;
extern f32      D_801EF44C;
extern f32      D_801EF450;
extern f32      D_801EF454;
extern f32      D_801EF458;
extern s32      D_801EF45C;
extern f32      D_801EF460;
extern s32      D_801EFCFC;
extern s32      D_801EFD00;
extern s32      D_801F0198;
extern s16      D_801F1A98[];
extern Pad190   D_801FAA90[];
extern s32      D_802004E0;
extern u8       D_80202218;
extern f32      D_8028F95C;
extern f32      D_8028FBC4;
/* ODDITY: the next four are inside Tmr's declared extent (+0x0C, +0x10,
 * +0x18, +0x1E) and D_8028FBFE is two bytes past its end: members declared
 * as their own externs, or scalars -- not measured site by site. */
extern s32      D_8028FBE4;
extern s16      D_8028FBE8;
extern s32      D_8028FBF0;
extern s16      D_8028FBF6;
extern s16      D_8028FBFE;
extern s32      D_8028FC04;
extern f32      D_8028FD24;
/* ODDITY: D_8029007C .. D_802901C4 below (nineteen names) are inside the
 * extent `Gbl D_80290000` declares.  Whether each is a member or a scalar
 * waits on what Gbl really is; see its comment. */
extern f32      D_8029007C;
extern f32      D_80290080;
extern f32      D_80290088;
extern f32      *D_802900AC;
extern Vec3     D_802900CC;
extern s16      D_802900D8;
extern void     *D_802900F0;
extern s16      D_802900F4;
extern s16      D_80290108;
extern s16      D_8029011E;
extern s16      D_8029012E;
extern s32      D_80290134;
extern s32      D_8029013C;
extern Prop     *D_80290140[2];
extern SfxSlot  D_8029014C[];
extern s32      D_802901A8;
extern s32      D_802901AC;
extern s32      D_802901B0;
extern s32      D_802901C4;
extern s32      D_802901D4;
extern s32      D_802901E4;
extern s32      D_802901E8;
extern Vec3     D_802901F0;
extern s32      D_802901FC;
extern Vec3     D_80290200;
extern Actor    *D_8029020C;
/* ODDITY: D_802902D8.unk030 and .unk074 declared as their own externs
 * (case 35).  The member spellings are measured byte-identical. */
extern f32      D_80290308;
extern f32      D_8029034C;
extern Obj      D_802904D4;
extern u32      D_80297BEC;
extern ONode    D_802993A0;
extern Rec      D_802996E8[];
extern Vec3     D_8029F398[];
/* ODDITY: 0x8029F468..0x8029F487 is probably one object (the tail reaches
 * D_8029F468 as a member, through `fp`); its nine names are separate externs
 * here.  linker_scripts/hardcoded_syms.txt already carries a second name for
 * 0x8029F46C on behalf of src/code_80191120.c. */
extern s32      D_8029F468;
extern void     *D_8029F46C;
extern s16      D_8029F47E;
extern s16      D_8029F480;
extern s16      D_8029F482;
extern s8       D_8029F484;
extern u8       D_8029F485;
extern s8       D_8029F486;
extern s8       D_8029F487;
extern s32      D_8029F56C;

void func_80133998(void *a, s32 b, s32 c, s32 d, f32 e);
void func_80133B90(Scene *a, f32 b);
void *func_8013FCDC(s32 a, s32 b, char *c);
void func_80141720(void *a);
void func_80145298(void *o, f32 t, s16 lo, s16 hi, f32 dt);
s32 func_80147000(s32 arg0);
f32 func_80147460(f32 a, f32 b);
void func_80147B10(Quat *a, Quat *b, f32 c, Quat *d);
void func_801488C0(Quat *a, Quat *b, Quat *c);
void func_801489F0(Quat *a, Quat *b);
void func_80148C3C(Quat *a, Quat *b);
void func_80148CC8(Vec3 *a, Vec3 *b, void *c, f32 d);
void func_80148D0C(Vec3 *a, Vec3 *b, f32 c);
f32 func_80148DB0(Vec3 *a, Vec3 *b);
f32 func_80148E48(Vec3 *a, Vec3 *b);
f32 func_80148EBC(Vec3 *a, Vec3 *b);
void func_801490AC(Vec3 *a, Vec3 *b, f32 c);
void func_8014915C(Vec3 *a, Vec3 *b, f32 c, s32 d);
void func_80149318(Vec3 *a, Vec3 *b);
void func_80149374(Vec3 *a, Vec3 *b, Vec3 *c);
void func_80149398(Vec3 *a, Vec3 *b, f32 c, Vec3 *d, f32 e);
void func_801493EC(Vec3 *a, Vec3 *b, f32 c, Vec3 *d, f32 e);
void func_80149428(Vec3 *a, Vec3 *b, Vec3 *c);
f32 func_8014944C(f32 a, f32 b);
void func_80149568(Vec3 *a);
f32 func_801496C8(f32 a);
f32 func_80149724(f32 a, f32 b, s32 c);
void func_801499A0(Vec3 *a, Vec3 *b, Quat *c);
void func_801499EC(Vec3 *a, Vec3 *b, Quat *c);
void func_8015C350(Quat *a, f32 *b);
s32 func_8015C4C8(void);
void func_8015F910(Vec3 *a, Vec3 *b, Vec3 *c, s32 d, s32 e, s32 f, s32 g, s32 h, void *i, void *j);
void func_80160228(Scene *a, s32 b);
void func_8016049C(Scene *a, f32 b, f32 c);
void func_80160610(Scene *a, f32 b, f32 c);
s32 func_8016536C(s32 a);
void func_80167604(s32 a);
s32 func_80174B58(void);
void func_80175388(void *a, f32 b);
void func_8017541C(Scene *a);
void func_801754C0(void *a);
void func_80175560(void);
void func_80175EC0(void);
void func_801764A8(void);
void func_801766C0(void);
void func_8017753C(void);
void func_80177888(Vec3 *a);
void func_80177910(void);
void func_8017797C(void);
void func_80178134(s32 a, Vec3 *b, s32 c, s32 d);
void func_801785E0(void *a, s32 b, s32 c, Vec3 *d, s32 e);
void func_80178704(SfxSlot *a);
void func_8018DF4C(void);
void func_80195D50(Rec *a);
s32 func_801A2944(f32 a, Scene *b);
void func_801A9054(Scene *a, s32 b, s32 c);
void func_801B13CC(void);
f32 func_801B150C(void);
s32 func_801B1580(void);
void func_801B1E48(void);
void func_801B2A1C(void);
void func_801B2B58(Scene *a, f32 b, f32 c);
void func_801B3CA8(void);
Pcl *func_801B66D4(s32 a, Vec3 *b, Vec3 *c, s32 d, s32 e);
void func_801B7344(Vec3 *a, s32 b, f32 c);
void func_801BA644(void *a, Vec3 *b, Vec3 *c, s32 d, s32 e, s32 f, s32 g);
void func_801BA700(void *a, Vec3 *b, Vec3 *c);
void func_801BAF8C(void *a);
void func_801BB064(void *a);
f32 sqrtf(f32);

/* The textbook pair, as code_8014A5C0.c / code_80150110.c already define it.
 * MIN(MAX(lo, x), hi) is the ROM's clamp shape (test x<lo, test x<hi, RE-test
 * x<lo): the outer condition is `(x<lo ? lo : x) < hi`, and the inner
 * conditional is expanded twice. */
#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif

/* The head of this object's .rodata run (rcsid run 29, ROM 0x8710..0x9570):
 * the unreferenced "$Revision:" pair every source file in this ROM emits, and
 * the zero word that 8-aligns func_8016536C's jump table behind it.  Nothing
 * points at it, so splat cannot place it by migration; it has to lead the
 * file's rodata by hand or every later literal in the run is emitted 0x28
 * bytes early. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/D_80107710.s")

u8 func_80165340(s32 arg0, s32 arg1) {
    return D_801EEC44[arg0][arg1];
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_8016536C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_80167604.s")

/* func_8016A058 -- 0x8016A058..0x80171924, 7,731 instructions, frame 0x120.
 * The largest function in the ROM: the per-frame state handler of the object
 * at 0x802902D8 (`Scene`; its partner is the one at 0x8029F978).
 *
 * SHAPE
 *   head    0x8016A058..0x8016A874.  Runs before every state: the "Blur"
 *           trail object in D_801EEBD0, the sound slot D_8029014C[1], the
 *           flag bits, and the countdowns in D_8028FBD8.
 *   switch  on D_802902D8.unk0D4->unk04, states 0..44 through the 45-word
 *           jump table at 0x80107BA8.  39 bodies: 29 shares case 1's and 16
 *           case 6's; 10, 12, 13 and 15 have none.  The bodies are written
 *           in the ROM's physical order, not numeric order, because that is
 *           the order cc1 lays a switch out in.
 *   tail    0x80171480..0x80171924, reached by every `break`.
 *
 * WHAT THE ROM DECIDED (the non-obvious spellings; each has its evidence at
 * the site)
 *   - Every float and double is a plain literal.  The pool at
 *     0x80107B90..0x801081DC is this function's own, assembler-built in
 *     first-use order with no merging, "Blur" first; the C emits all of it.
 *   - Code shared between cases (0x8016CAA4, 0x8016D434, 0x801710C4,
 *     0x80170238, ...) is what jump2's cross-jumping leaves of statements
 *     written out in each case, not gotos.  The exceptions are listed below.
 *   - One float variable serves the whole function.  The head's jitter, case
 *     1's distance, the distances in cases 14, 20 and 31, case 40's bound and
 *     the tail's jitter are all in $f22, a call-saved register most of them
 *     never need; private variables give other registers.  It is called
 *     `lim` here.  Likewise case 2's quotient is case 42's `w` ($f14 for the
 *     sqrt temporary comes from w's use as a second argument there), and
 *     `prev`, `dy`, `q48`, `i`, `sp28` and `sp38` are shared between cases.
 *   - Clamps are MIN(MAX()): three tests, the first repeated, is what the
 *     macro pair expands to.
 *   - Members and scalars compile differently, and that is how the objects
 *     were told apart: a member's address is a pseudo (cse relates sibling
 *     members to the first one seen in a block, `la` + 0($reg)), its loads
 *     do not move across varying stores, and it is reloaded after a call's
 *     argument stores; a scalar global is `(mem (symbol_ref))`, folded and
 *     cached.  Where the ROM reads `.x` through a register and `.y`/`.z`
 *     absolutely, the access went through a pointer whose value cse knew.
 *   - Stack slots follow declaration order (sp28 0x28, sp38 0x38, q48 0x48,
 *     spD8 0x58).
 *
 * KNOWN ODDITIES (landed under an owner ruling of 2026-11-26, to be resolved)
 * The ruling, verbatim: "for a function this large, its okay for now to have
 * some oddities in my opinion. i would say start an agent and start including
 * that in the build please".  It covers this function, for now.  Nothing in
 * this list is recovered source in the sense of the project's rule 2, and
 * none of it is a precedent for another function.  Each is tagged `ODDITY:`
 * at its site; an entry comes off this list when it is resolved.
 *
 *    1. `Gbl D_80290000`: a placeholder aggregate.  Its members are shown to
 *       be members; its base and extent are not shown at all, and the symbol
 *       is defined by a placeholder line in linker_scripts/symbol_addrs.txt.
 *       Resolved by: finding, from address arithmetic elsewhere in the ROM,
 *       what object or objects hold 0x80290094..0x802901D0.
 *    2. Nineteen externs (D_8029007C .. D_802901C4) at addresses inside the
 *       extent Gbl declares.  Resolved with 1: each is a member of whatever
 *       is really there, or a scalar, by the ROM's codegen at its sites.
 *    3. `Tmr D_8028FBD8`: members shown, base and extent provisional; and
 *       D_8028FBE4, D_8028FBE8, D_8028FBF0, D_8028FBF6 inside it (D_8028FBFE
 *       just past it) are their own externs.  Resolved by: measuring each as
 *       a member, and establishing the extent as for 1.
 *    4. `Flg D_8029F5C4`: the second word is shown to be a member; that the
 *       object is exactly these two words is assumed.
 *    5. D_8029034C and D_80290308 (case 35) are D_802902D8.unk074 / .unk030
 *       declared as their own externs.  Resolved by: the member spellings,
 *       already measured byte-identical.
 *    6. `fp = &D_8029F468` in the tail is a lever for a member access, and
 *       the nine names at 0x8029F468..0x8029F487 are separate externs.
 *       Resolved by: identifying that object; plain `.unk00` then matches.
 *    7. `Vec3 z1; f32 z2[2];`: 20 bytes of padding that make the frame
 *       0x120.  Resolved by: deriving what the frame's untouched 0x68..0xCF
 *       are and declaring only that.
 *    8. Case 44 reads `pick` on a path where it was never assigned.  The ROM
 *       does (0x8016F174 -> 0x8016F228 tests $s6, unwritten on that path).
 *       Accepted for now by the ruling above; nothing else is known to
 *       reproduce it.
 *    9. Case 20's single-use flag `chg`.  The ROM needs the comparison as a
 *       value (0x8016CD74 `xori`); three spellings are byte-identical and
 *       the ROM cannot choose.  Accepted for now by the ruling above.
 *   10. gotos: two in case 1 (over the `unk14 = ev` store), one from case 4
 *       into case 30, two in case 40 (into the arms of an if/else).
 *       Resolved by: case 40's is a MIN(MAX()) clamp, measured
 *       byte-identical; the other two need a structured spelling measured.
 *   11. Clamps expanded by hand: the tail's (`tt`, `n`) and case 40's
 *       (`t_40`, `df`) have macro spellings measured byte-identical; case
 *       42's two (`xp`'s three-way store, `wa`/`sv`) are not measured.
 *   12. Locals that only hold a literal: `lim = 131.0f` and `k = 13.0f`
 *       (case 40), `v = 1.0f` (case 42), `t = 10.0f` (tail).  Resolved by:
 *       excluding the plain literal at each site, or using it.
 *   13. Pointer locals: `sfx` (head), `vl` (case 35), `hs`, `xp`, `p0`/`p1`
 *       (case 42), `ve` (case 44), the `Vec3 *vp` / `vq` temporaries (cases
 *       34, 44) and the VSUB42 macro wrapping one (case 42).  Each has the
 *       ROM evidence that a pointer was involved; none says what the
 *       original wrote to get one.
 *   14. `(&D_8029F398[n])[1].x` and `(&D_8029F398[pick])->x` (case 44).
 *   15. Raw-offset and view casts: case 40's `+0xC`/`+0x34` chain, its
 *       0x24-stride array at Rig+0x58, `unk48 + 0xB8` and `unk48 + 0x250`
 *       (Seg[15].unk04, Seg[49].unk04), `*(s32 *)D_801EEBD4`,
 *       `*(s16 *)((u8 *)D_8029F46C + 0x20)`, the Ctl read as `Plane **`
 *       (cases 1, 34), the Cam read as `f32 *` (case 20), three Scene floats
 *       copied as a Vec3 (case 36).  Resolved by: giving the structs the
 *       fields, each measured.
 *   16. Ent and Rec repeat Scene's layout and Rig repeats Ctl's; case 40
 *       casts between them.  Resolved by: one type, measured.
 *   17. Leftovers: `sg`, `r`, `rad`, `vy`, `best` are never used; `dd` (case
 *       42) is assigned and never read; `dy` in case 3 is a single-use local
 *       that fixes an evaluation order; `ec` (case 2) is assigned inside a
 *       condition.  Deleting an unused local renumbers the pseudos behind
 *       it, so each removal has to be measured.
 *   18. Range tests written as the unsigned subtraction the ROM has (cases
 *       2, 9, 22, 42) instead of two comparisons.
 *   19. Names: the function-wide float is called `lim`, and v_02, k_31,
 *       kd_31, v_33, vb_33, vc_33, v_40, t_40 still carry a case number.
 *   20. This file's types agree with the other matched files in offsets but
 *       not always in names or member types (D_8029F978 is a `World` in
 *       src/code_8011AB30.c, a `Scene` here; D_801E7530 has two layouts).
 *
 * History, measurements and the exclusion scripts behind the statements
 * above: notes/func_8016A058/HANDOFF.md, LINKING.md and reports/.  This file
 * is the source of truth; that workspace is no longer in step with it.
 */
void func_8016A058(void) {
    /* One set of locals for the head, all 39 bodies and the tail.  The order
     * is load-bearing twice over: stack slots follow it (sp28, sp38, q48 at
     * 0x48, spD8 at 0x58), and so do pseudo numbers, which break ties in
     * register allocation.
     * ODDITY: sg, r, rad, vy and best are never used; t_40, df, tt and n
     * exist only for the two hand-expanded clamps; several names still carry
     * the case they came from (v_02, k_31, v_33, v_40). */
    Scene *sc;
    SfxSlot *sfx;
    Vec3 sp28;
    Vec3 sp38;
    f32 lim;
    Pcl *pc;
    Plane *pl;
    s32 i;
    f32 v_02;
    f32 w;
    s32 ec;
    f32 dy;
    f32 k_31;
    f32 kd_31;
    f32 k;
    f64 dk;
    Vec3 *vl;
    s32 prev;
    s32 chg;
    Quat q48;
    Seg *sg;
    Rec *r;
    f32 v_40;
    f32 t_40;
    f32 df;
    f32 rad;
    f32 vy;
    f32 h;
    f64 td;
    f64 drop;
    Plane **ppl;
    f32 best;
    f32 sq;
    f32 axb;
    f32 az;
    s32 pick;
    s32 ev;
    f32 v_33;
    f32 vc_33;
    f32 vb_33;
    f32 blend;
    f32 blendb;
    f32 hi;
    f32 lo;
    f64 dv;
    Quat spD8;
    Obj *ob;
    ONode *on;
    INode *in;
    Ctx *xp;
    Prop *pp;
    Prop *pq;
    Prop *p1;
    Prop *p0;
    s16 *hs;
    f32 wa;
    f32 v2;
    f32 v;
    f32 vf;
    f32 vq;
    s16 sv;
    s16 sva;
    s16 svb;
    s32 dd;
    INode *q;
    Actor *ac;
    Vec3 *ve;
    f32 tc;
    f32 tb;
    f32 ta;
    f32 u;
    s32 j;
    f32 t;
    f32 tt;
    s32 n;
    s32 *fp;
    /* ODDITY: frame padding.  The ROM's frame is 0x120 with locals at
     * 0x28..0xCF and nothing above 0x68 ever touched; these 20 bytes make the
     * size come out and are not recovered variables. */
    Vec3 z1; f32 z2[2];

    /* ---- head: 0x8016A058..0x8016A874 ---- */
    if (D_802901B0 >= 0x28) {
        sp28.y = 0.0f;
        sp28.z = 0.0f;
        sp28.x = 8.0f;
        func_801499A0(&sp38, &sp28, &D_802902D8.unk09C);
        sp28.x = D_802902D8.unk034.x + sp38.x;
        sp28.y = D_802902D8.unk034.y + sp38.y;
        sp28.z = D_802902D8.unk034.z + sp38.z;
        sp38.x = D_802902D8.unk034.x - sp38.x;
        sp38.y = D_802902D8.unk034.y - sp38.y;
        sp38.z = D_802902D8.unk034.z - sp38.z;
        lim = (f32)(func_80147000(5) - 2);
        sp28.y = sp28.y + lim;
        sp38.y = sp38.y - lim;
        if (D_801EEBD0 == NULL) {
            /* "Blur" is a string literal: cc1 emits it into .rodata ahead of
             * this function's float pool, which is the ROM's 0x80107B90
             * "Blur\0" + pad with the first pooled float at 0x80107B98. */
            D_801EEBD0 = func_8013FCDC(0x578, 1, "Blur");
            func_801BAF8C(D_801EEBD0);
            func_801BA644(D_801EEBD0, &sp28, &sp38, 0xFF, 0xFF, 0x1E, 0x1E);
        } else {
            func_801BA700(D_801EEBD0, &sp28, &sp38);
        }
        if (D_802902D8.unk0DC->unk02 == 0x3A || D_802902D8.unk0DC->unk02 == 1) {
            D_8029014C[1].unk04 = 0x64;
            if (D_8029014C[1].handle == 0) {
                func_801785E0(&D_8029014C[1], 0x81, 0x64, &D_802902D8.unk034, 0xB4);
            } else if (D_802004E0 % 10 == 0) {
                /* Four evaluations of the jittered value, tested <0xA0, <0xC8,
                 * <0xA0 (0x8016A278..0x8016A2F0): the macro clamp, as in case
                 * 33's writes to this slot.  All four reads are 0xC($s0) off the
                 * block's unk04 anchor; $s1 = $s0+0xC is the store address,
                 * made before the right-hand side is expanded. */
                D_8029014C[1].unk10 =
                    MIN(MAX(0xA0, D_8029014C[1].unk10 + func_80147000(0xD) - 6), 0xC8);
            }
        } else {
            /* ODDITY: pointer local.  0x8016A2F4: the ROM forms &slot into $a0
             * and reads the handle as 0($a0) -- base +0, i.e. the STRUCT --
             * while folding the unk04 accesses that follow.  Opposite of the
             * sibling branch, which wants a pointer to the FIELD.  Plain
             * members here are not measured. */
            sfx = &D_8029014C[1];
            if (sfx->handle != 0) {
                D_8029014C[1].unk04 = D_8029014C[1].unk04 - 0xA;
                if (D_8029014C[1].unk04 <= 0) {
                    func_80178704(sfx);
                }
            }
        }
    } else if (D_802901B0 == 1 || D_802004E0 == 1 ||
               (D_80290000.unkE0 != NULL && D_80290000.unkE0->unk54->unk02 != 0)) {
        if (D_801EEBD0 != NULL) {
            func_801BB064(D_801EEBD0);
            func_80141720(&D_801EEBD0);
        }
    }
    if (D_802004E0 == 1) {
        if (D_801EEBD4 != NULL) {
            func_801BB064(D_801EEBD4);
            func_80141720(&D_801EEBD4);
        }
    }
    if ((D_802902D8.unk0D4->unk04 == 0x29 && D_801E7460 == 0) ||
        ((D_802902D8.unk0D4->unk04 == 0xB ||
          (D_802902D8.unk0D4->unk04 == 0x2A && D_802902D8.unk0DC->unk02 != 0x32)) &&
         D_802902D8.unk0D8->unk188 == 0)) {
        D_802902D8.flags = D_802902D8.flags & ~1;
    } else {
        D_802902D8.flags = D_802902D8.flags | 1;
    }
    if (D_802902D8.unk0D4->unk04 != 5 && D_802902D8.unk0D4->unk04 != 0xB) {
        if (D_801E7530[0].unk01 == 0x28) {
            D_802902D8.unk0D0->unk28 = 0.5f;
        } else if (D_802902D8.unk0D4->unk04 == 0x21) {
            D_802902D8.unk0D0->unk28 = 0.2f;
        } else {
            D_802902D8.unk0D0->unk28 = 0.6f;
        }
    }
    if (D_802902D8.unk0D4->unk04 == 0xE || D_802902D8.unk0D4->unk04 == 0x21) {
        D_802902D8.flags = D_802902D8.flags | 0x40;
    } else {
        D_802902D8.flags = D_802902D8.flags & ~0x40;
    }
    if (D_802902D8.unk0D4->unk04 == 0x12) {
        D_802902D8.flags = D_802902D8.flags | 0x200;
    } else {
        D_802902D8.flags = D_802902D8.flags & ~0x200;
    }
    if (D_802902D8.unk0D4->unk04 != 0xE) {
        D_8028FBD8.unk08 = 0;
    }
    if (D_8028FBD8.unk04 > 0) {
        D_8028FBD8.unk04 = D_8028FBD8.unk04 - 1;
    }
    if (D_802902D8.unk0D4->unk04 == 3 || D_802902D8.unk0D4->unk04 == 5 ||
        D_802902D8.unk0D4->unk04 == 0xE) {
        D_802902D8.flags = D_802902D8.flags & ~0x18;
        D_802902D8.unk0D8->unk178 = D_8029F978.unk0D8->unk178;
        D_802902D8.unk0D8->unk17C = D_8029F978.unk0D8->unk17C;
        D_802902D8.unk0D8->unk180 = D_8029F978.unk0D8->unk180;
        D_802902D8.unk0D8->unk184 = D_8029F978.unk0D8->unk184;
        D_802902D8.unk0D8->unk188 = D_8029F978.unk0D8->unk188;
    } else if (D_8028FBF6 == 0 && D_802902D8.unk0D4->unk04 != 0x29) {
        D_802902D8.flags = D_802902D8.flags | 0x18;
    }
    if (D_802902D8.unk0D4->unk04 == 3) {
        if ((D_802902D8.flags & 0x2000) == 0) {
            D_8029F978.flags = D_8029F978.flags & ~0x1000000;
        }
        sc = &D_8029F978;
    } else {
        sc = &D_802902D8;
    }
    if (D_80290000.unkDC != 0) {
        D_80290000.unkDC = D_80290000.unkDC - 1;
    }
    if (func_8015C4C8() == 0 && D_802902D8.unk0D4->unk04 != 0x21 &&
        D_801FAA90[D_80202218].unk01B != 0) {
        D_80290000.unkDC = D_80290000.unkDC + 1;
    }
    if (D_802902D8.unk0D8->unk188 == 1 && D_802902D8.unk0D4->unk04 != 0x27) {
        D_8028FBD8.unk22 = 0;
        D_8028FC04 = 0;
    }
    /* One store, no goto: hoisting the `unk23 != 0` test into both arms lets
     * the final else be the single `= 0`, which is what the ROM has (it folds
     * that store at 0x8016A844 while using the $a1 base at 0x8016A7F8/0x820). */
    if (D_8028FBD8.unk23 != 0 && D_8029F978.unk02C == &D_802902D8) {
        D_8028FBD8.unk23 = D_8028FBD8.unk23 - 1;
        if (D_8028FBD8.unk23 == 0) {
            D_8029F978.unk02C = NULL;
        }
    } else if (D_8028FBD8.unk23 != 0 && D_802902D8.unk02C != 0) {
        D_8028FBD8.unk23 = D_8028FBD8.unk23 - 1;
        if (D_8028FBD8.unk23 == 0) {
            D_802902D8.unk02C = 0;
        }
    } else {
        D_8028FBD8.unk23 = 0;
    }

    switch (D_802902D8.unk0D4->unk04) {
    case 3:    /* 0x8016A874 */
        if ((D_8029F978.unk0D4->unk09 != 0 && (D_8029F978.flags & 0x200000) != 0) &&
            *D_8029F978.unkCC > D_8029F978.unk0D8->unk070 + 11.0) {
            func_801B13CC();
            func_80167604(0x14);
            break;
        }
        if (D_801FAA90[D_80202218].unk03A != 0) {
            if (D_801EC740 == 1) {
                func_80167604(0x14);
                break;
            }
        } else if (D_801EC740 == 1 && D_8028FBD8.unk20 == 400) {
            func_80167604(0x2B);
            break;
        }
        if ((D_80297BEC & 0x80) == 0 && D_801EC740 == 1 && D_8029F56C == 0 &&
            D_8029F5C4.unk00 <= 0.9 &&
            D_801FAA90[D_80202218].unk01F != 0 && D_8029F5C4.unk04 == 0) {
            D_8029F5C4.unk04 = 0x1E;
            func_80177910();
            func_80167604(0x2B);
            break;
        }
        if (D_802902D8.unk0DC->unk04 != 0 && func_80147000(500) < 10) {
            func_80133998(&D_802902D8, 0x39, 0, 0, 0.0f);
        }
        D_8029F978.unk0D0->unk0C = func_801B150C();
        D_802902D8.unk0D8->unk074 = D_8029F978.unk0D8->unk074 + 0.05;
        if (D_8029F5C4.unk04 != 0 || D_8028FBD8.unk12 < 11 || D_802901D4 != 0) { break; }
        if (D_80290000.unkE0 != NULL && D_80290000.unkE0->unk54->unk02 != 0) { break; }
        td = D_8029F978.unk0D8->unk070 - 9.0;
        h = td;
        if (h > 0.0f) {
            /* MIN, not an if/else on a local: 0x8016AB34 divides into $f4 with
             * td's $f2 free, and the 0.5 is in $f2.  fold distributes the add
             * over the conditional and converts h once ahead of the test, so the
             * conversion is live across it in $f0 and the quotient takes $f4. */
            h = h + MIN(td / 2.0, 0.5);
        }
        if (D_801E7462 == 0) {
            if (func_80148DB0(&D_802902D8.unk034, &D_8029F978.unk034) > h + 13.0 &&
                D_802901B0 == 0) {
                D_802902D8.unk058 = D_8029F978.unk058;
                func_80167604(7);
                D_8028FBD8.unk00 = 10;
                func_801B13CC();
            }
        }
        drop = 9.0 - D_8029F978.unk030;
        /* ODDITY: single-use local.  0x8016AC5C converts the LHS BEFORE the
         * RHS's +5.0, so reorg takes the add into the bc1f delay slot; the named
         * local forces that evaluation order.  (dy is also case 31's.) */
        dy = D_802902D8.unk034.y - D_8029F978.unk034.y;
        if (dy > D_8029F978.unk0D8->unk070 + 5.0 + (drop < 0.0 ? 0.0 : drop)) {
            func_80167604(0xE);
            D_802902D8.unk058.y = D_8029F978.unk058.y;
        }
        break;
    case 0:    /* 0x8016ACBC */
        if (D_8028FBD8.unk20 < 0x191 || D_801EC740 != 1) { break; }
        if (D_802902D8.unk0DC->unk02 == 0x2A) {
            if (func_80147000(0x32) < 0x19 || D_802901A8 != 0) {
                func_80133998(&D_802902D8, 6, 0, 0, 1.0f);
                func_80133998(&D_802902D8, 0x1A, 0, 1, 0.0f);
            } else {
                func_80133998(&D_802902D8, 0xB, 0, 0, 0.0f);
                func_80133998(&D_802902D8, 0x46, 0, 1, 0.0f);
                func_80133998(&D_802902D8, 0xB, 0, 1, (-0.66f));
                func_80133998(&D_802902D8, 0x2A, 1, 1, 0.0f);
                D_802902D8.unk088 = func_801496C8((f32)(D_8028F95C + 3.141592654));
                D_8028FBD8.unk20 = 0;
            }
        } else {
            if (600.0 < (f64)D_8028FBD8.unk20) {
                func_80133998(&D_802902D8, 7, 0, 0, 0.0f);
                func_80133998(&D_802902D8, 0x2A, 1, 1, 0.0f);
                D_8028FBD8.unk20 = 0;
            }
            if (D_802902D8.unk0DC->unk02 == 0x1A &&
                func_801A2944(328.0f, &D_802902D8) != 0) {
                func_80178134(0xA4, &D_802902D8.unk034, 0x5A,
                              (s16)(func_80147000(0x10) + 0x78));
            }
        }
        if (D_802004E0 % 0x1E != 0 || func_80147000(10) > 3) { break; }
        func_80133998(&D_802902D8, 0x1A, 0, 1, 0.0f);
        func_80133998(&D_802902D8, 0x1A, 0, 1, 0.0f);
        if (func_80147000(10) > 4) { break; }
        func_80133998(&D_802902D8, 0x1A, 0, 1, 0.0f);
        break;
    case 21:    /* 0x8016AF64 */
        if (func_801A2944((f32)D_801EEBF4, &D_802902D8) != 0) {
            func_80178134(D_801EEBF2, &D_802902D8.unk034, 0x50,
                          (s16)(func_80147000(0x38) + 0x64));
        }
        break;
    case 1:
    case 29:    /* 0x8016AFB8 */
        if (D_802902D8.unk0D4->unk06 == 7 && D_8028FBD8.unk12 < 3) {
            D_802902D8.unk07C = D_802902D8.unk088;
        }
        /* Two separate tests, not one || chain: 0x8016B008 branches to .L8016B024
         * (skipping the unk04 check) while 0x8016B01C returns, and the
         * D_8028FBEC read sits BETWEEN them at 0x8016B028. */
        if (D_802902D8.unk0DC->unk10 != -1) {
            if (D_802902D8.unk0D4->unk04 == 1) {
                break;
            }
        }
        prev = D_8028FBD8.unk14;
        if (D_802902D8.unk0DC->unk02 == 0x50 || D_802902D8.unk0DC->unk02 == 0x34) {
            break;
        }
        sp28.x = D_802902D8.unk034.x - D_802902D8.unk040.x;
        sp28.y = D_802902D8.unk034.y - D_802902D8.unk040.y;
        sp28.z = D_802902D8.unk034.z - D_802902D8.unk040.z;
        if ((D_802902D8.flags & 0x8000) != 0) {
            D_802902D8.unk0D0->unk0C = 2.3333333f;
            sq = sp28.x * sp28.x + sp28.y * sp28.y + sp28.z * sp28.z;
        /* 0x8016B0C4 reads 0x188($v0), i.e. Ctl.unk188 -- not unk062 -- and the
         * ROM tests the positive form (`unk188 == 0 && flags & 0x1000`) falling
         * into the x^2+z^2 arm, so the arms go this way round. */
        } else if (D_802902D8.unk0D8->unk188 == 0 &&
                   (D_802902D8.flags & 0x1000) != 0) {
            D_802902D8.unk0D0->unk0C = 1.4f;
            sq = sp28.x * sp28.x + sp28.z * sp28.z;
        } else {
            D_802902D8.unk0D0->unk0C = 7.0f;
            sq = sp28.x * sp28.x + sp28.y * sp28.y + sp28.z * sp28.z;
        }
        lim = sqrtf(sq);
        if (D_802901B0 != 0) { lim = (f32)(lim * 1.5); }
        /* 0x8016B184: the ROM tests (D_80290134 & 1) FIRST and puts `D_8028FBEC = 2`
         * in the beqz delay slot -- a real if/else, not defaults-then-override. */
        if ((D_80290134 & 1) != 0) {
            ev = 2;
            lim = 1.0f;
        } else {
            /* The -1 arm comes FIRST (`lim == 0.0f`), not as the trailing else of
             * `lim != 0.0f`.  0x8016B2DC is `li $v0,2` AHEAD of `sh $zero`: the
             * last arm falls into the store with no jump.  With the -1 arm laid
             * out after it there is a `j store` whose delay slot takes the li
             * (reorg.c fill_simple_delay_slots skips the two-word sh), and when
             * that jump is deleted the li lands after the sh.  A default
             * `ev = -1` ahead of the test is excluded too (measured): moved into
             * the bc1t slot it leaves a USE at the block head, $v0 counts as
             * live there, and 0x8016B18C's `li $v0,2` stays in the `j` slot
             * instead of being stolen into the beqz slot. */
            if (lim == 0.0f) {
                ev = -1;
            } else {
                if (lim < 1.6 || (D_802902D8.flags & 0x8000) != 0) {
                    D_8028FBD8.unk14 = 0;
                    D_8028FBFE = D_8028FBFE + 1;
                    /* 0x8016B1F0..0x8016B230: bc1tl with mov.s in the annulled
                     * slot is the target thread, i.e. a conditional expression. */
                    /* 0x8016B1F0 forms the product into $f6, then 0x8016B218
                     * does cvt.d.s on THAT before comparing -- the test is on the
                     * product, not on d. */
                    lim = ((f32)(lim * 4.0f) < 2.8)
                            ? (f32)(lim * 4.0f) : 2.8f;
                    goto L8016B2F0;     /* ODDITY: goto, see the label */
                /* 0x8016B248: `c.lt.d; bc1f skip` then `lbu unk09; beq 3, skip`
                 * -- the ROM tests the POSITIVE form and falls into the "1" arm,
                 * so the arms are this way round, not negated. */
                } else if (lim < 3.5 && D_802902D8.unk0D4->unk09 != 3) {
                    D_8028FBD8.unk14 = 1;
                    /* 0x8016B294 loads the default BEFORE the counter load and
                     * the 1.4 constants; 0x8016B2B8 increments the counter BEFORE
                     * the c.lt.d. So the increment precedes the test in the C.
                     * 0x8016B2C4 bc1tl+annulled cvt.s.d is the if-form, not a
                     * ternary (tried; gcc emits an extra j). */
                    D_8028FBFE = D_8028FBFE + 1;
                    /* The arms compute into a temporary and `mov.s $f22,$f4` rides the
                     * j's delay slot (0x8016B238/B2D0): the value tested and the value
                     * assigned are one variable, the function-wide float. */
                    lim = ((lim - 0.7) * 0.8 < 1.4) ? (f32)((lim - 0.7) * 0.8) : 1.4f;
                    goto L8016B2F0;     /* ODDITY: goto, see the label */
                } else {
                    ev = 2;
                    D_8028FBFE = 0;
                    lim = 1.0f;
                }
            }
        }
        D_8028FBD8.unk14 = ev;
      /* ODDITY: two gotos over the store.  The two arms above that write
       * D_8028FBD8.unk14 themselves jump past `unk14 = ev` (0x8016B234 and
       * 0x8016B2CC are `j 0x8016B2F0`); the other three fall into it.  A
       * structured spelling (each arm storing, or ev set in every arm) has not
       * been measured against this one. */
      L8016B2F0: ;
        if (D_802902D8.unk0D4->unk04 == 0x1D) {
            pick = -1;
            /* the running minimum is the function-wide float too (ROM $f22) */
            lim = 2.0f;
            /* 0x8016B390 advances the cursor by 4 in the loop's delay slot and
             * 0x8016B368 loads through it -- a walking pointer, not arr[i]. */
            /* ODDITY: the Ctl is walked as an array of four Plane pointers (its
             * first word is declared `Path *unk000`).  Absolute D_802902D8.unk0D8
             * here (ROM 0x8016B310 lui/lw), not sc->; and the assignment below
             * re-reads the cursor (ROM 0x8016B368). */
            ppl = (Plane **)D_802902D8.unk0D8;
            for (i = 0; i < 4; i++, ppl++) {
                pl = *ppl;
                if (pl != NULL) {
                    /* 0x8016B330 tests 0.0f < b ONCE and branches to one of two
                     * compares (neg.s rides the annulled bc1fl slot at 0x8016B338);
                     * `pick = i` is in the bc1t delay slot at 0x8016B37C, so it
                     * lands BEFORE the negation. */
                    if ((0.0f < pl->b) ? (pl->b < lim) : (-pl->b < lim)) {
                        lim = (*ppl)->b;
                        pick = i;
                        if (!(0.0f < lim)) { lim = -lim; }
                    }
                }
            }
            /* The ROM re-indexes the plane at each use (0x8016B40C via sc->unk0D8,
             * 0x8016B45C and 0x8016B4A0 via D_802902D8.unk0D8) instead of caching
             * it, and passes the PLANE to func_80149318 -- its a/b/c read as a
             * Vec3 (matched prototype: func_80149318(Vec3f *dst, Vec3f *src)). */
            if (pick != -1) {
                lim = D_80290080 * ((Plane **)D_802902D8.unk0D8)[pick]->a
                   + D_80290088 * ((Plane **)D_802902D8.unk0D8)[pick]->c;
                /* The ROM keeps the SIGNED value in $f22 and scales unk058.x/.z
                 * by it (0x8016B42C/B438 `mul.s ..,$f22`); the fabs is only the
                 * test operand (0x8016B3E0 bc1t + mov.s/neg.s into $f0). */
                if (0.01 < ((0.0f < lim) ? lim : -lim)) {
                    func_80149318(&D_802902D8.unk058,
                                  (Vec3 *)((Plane **)sc->unk0D8)[pick]);
                    D_802902D8.unk058.x = D_802902D8.unk058.x * lim;
                    D_802902D8.unk058.z = D_802902D8.unk058.z * lim;
                    D_802902D8.unk088 = func_801496C8(func_80147460(
                        D_802902D8.unk058.x, D_802902D8.unk058.z));
                    axb = ((Plane **)D_802902D8.unk0D8)[pick]->a;
                    az = ((Plane **)D_802902D8.unk0D8)[pick]->c;
                    D_802902D8.unk084 = func_80147460(
                        ((Plane **)D_802902D8.unk0D8)[pick]->b,
                        sqrtf(axb * axb + az * az));
                }
            }
        } else {
            if (prev != D_8028FBD8.unk14 && D_802902D8.unk0DC->unk10 == -1) {
                switch (D_8028FBD8.unk14) {
                case 0:
                    func_80133998(&D_802902D8, 0x18, 1, 0, 0.0f);
                    break;
                case 1:
                    func_80133998(&D_802902D8, 0xC, 1, 0, 0.0f);
                    break;
                case 2:
                    func_80133998(&D_802902D8, 0x3A, 1, 0, 0.0f);
                    break;
                }
            }
            if (D_802901B0 != 0) { lim = (f32)(lim * 1.5); }
            func_80133B90(&D_802902D8, lim);
        }
        func_8017753C();
        break;
    case 28:    /* 0x8016B5AC */
        if (D_802902D8.unk0DC->unk04 == 0x2A) { D_802902D8.unk0D4->unk04 = 2; }
        break;
    case 8:    /* 0x8016B5CC */
        D_802902D8.unk058.x = D_802902D8.unk058.x * 0.8;
        D_802902D8.unk058.y = D_802902D8.unk058.y * 0.8;
        D_802902D8.unk058.z = D_802902D8.unk058.z * 0.8;
        break;
    case 9:    /* 0x8016B634 */
        D_802902D8.unk070 = 0.8f;
        if (D_802902D8.unk0D4->unk06 == 0xE) {
            /* The five factors are the pool doubles at 0x80107D38/40/50/58/60,
             * read in that order by the five arms: 1.05, 1.4, 1.1, 1.05, 1.1. */
            D_802902D8.unk058.x = D_802902D8.unk058.x * 1.05;
            D_802902D8.unk058.z = D_802902D8.unk058.z * 1.05;
        }
        /* ODDITY: range test written as the unsigned subtraction the ROM has
         * (`addiu -2; sltiu 2`); `unk09 >= 2 && unk09 <= 3` is not measured here
         * (case 42 has that spelling for an s8 and it matches). */
        if ((u32)(D_802902D8.unk0D4->unk09 - 2) < 2) {
            D_802902D8.unk058.x = D_802902D8.unk058.x * 1.4;
            D_802902D8.unk058.z = D_802902D8.unk058.z * 1.4;
        }
        if (D_802901AC != 0 || 9.0 < D_8029F978.unk030) {
            D_802902D8.unk058.x = D_802902D8.unk058.x * 1.1;
            D_802902D8.unk058.z = D_802902D8.unk058.z * 1.1;
        }
        if (D_802901AC != 0 && D_802901C4 != 0) {
            D_802902D8.unk058.x = D_802902D8.unk058.x * 1.05;
            D_802902D8.unk058.z = D_802902D8.unk058.z * 1.05;
        }
        if (D_802901C4 != 0) {
            D_802902D8.unk058.x = D_802902D8.unk058.x * 1.1;
            D_802902D8.unk058.z = D_802902D8.unk058.z * 1.1;
        }
        if (D_802902D8.unk0D4->unk06 == 0x14 && 9.0 < D_8029F978.unk030) {
            D_802902D8.unk058.x = D_802902D8.unk058.x * 1.1;
            D_802902D8.unk058.z = D_802902D8.unk058.z * 1.1;
        }
        if ((D_802902D8.flags & 0x1000) == 0) {
            if (D_802902D8.unk0D4->unk09 == 0) { break; }
        }
        if (D_8028FBD8.unk00 != 0) { break; }
        /* .L8016B8E8 -- case 28 cross-jumps into this store */
        D_802902D8.unk0D4->unk04 = 2;
        break;
    case 6:
    case 16:    /* 0x8016B8FC */
        /* The unk02 == 0 arm is the else.  Cross-jumping merges its call into
         * case 42's `unk04 == 0x33` compare at 0x801710C4 with 0x48 in the j's
         * delay slot (the ROM's 0x8016B9C0 block), and as the else it lands at
         * the end of the case (ROM `beqz -> 0x8016B9C0`). */
        if (D_8028FBD8.unk02 != 0) {
            D_8028FBD8.unk02 = D_8028FBD8.unk02 - 1;
            D_802902D8.unk058.x = D_802902D8.unk058.y = D_802902D8.unk058.z = 0.0f;
            D_8029F978.unk058 = D_802902D8.unk058;
            if (D_8028FBD8.unk02 != 0) { break; }
            func_801754C0(&D_8029F978);
            func_80178134(0xAB, &D_802902D8.unk034, 0x64, 0x80);
            func_801B13CC();
            D_8028FBD8.unk00 = 7;
            func_801B2B58(&D_8029F978, D_8029F978.unk058.x, D_8029F978.unk058.z);
            D_8029F485 = 1;
            if (D_80290000.unk1D0 != 0) { D_8029F482 = 1; }
        } else {
            if (D_802902D8.unk0DC->unk04 == 0x48) { func_8017797C(); }
        }
        break;
    case 5:    /* 0x8016B9D4 */
        if (D_801FAA90[D_80202218].unk01C != 0 && D_801EC740 == 1) {
            D_801FAA90[D_80202218].unk060 = 1;
            func_80167604(3);
            func_80133998(&D_802902D8, 0x48, 0, 0, (-1.0f));
            break;
        }
        func_801B1E48();
        D_802902D8.unk058 = D_801ED3C4;
        if (D_8028FBD8.unk12 < 0x15) { break; }
        if (D_802900F0 != NULL) { break; }
        if (D_802900F4 != 0) { break; }
        func_80175560();
        if (D_802900F0 == NULL) { break; }
        func_801754C0(D_802900F0);
        break;
    case 11:    /* 0x8016BAD0 */
        D_802902D8.unk058.x = D_802902D8.unk058.x * 0.5;
        D_802902D8.unk058.y = D_802902D8.unk058.y * 0.5;
        D_802902D8.unk058.z = D_802902D8.unk058.z * 0.5;
        if (D_802902D8.unk0D4->unk06 == 0x1F && D_8028FBD8.unk12 > 3) {
            func_80167604(3);
            func_80133998(&D_802902D8, 0x44, 0, 0, (-1.0f));
            break;
        }
        if (D_802902D8.unk0D8->unk188 == 0 && (D_802004E0 & 1) == 0) {
            sp28.x = (f32)(func_80147000(0xB) - 5);
            sp28.y = (-22.0f);
            sp28.z = (f32)(func_80147000(0xB) - 5);
            sp28.x = sp28.x + D_802902D8.unk034.x;
            sp28.y = sp28.y + D_802902D8.unk034.y;
            sp28.z = sp28.z + D_802902D8.unk034.z;
            pc = func_801B66D4(7, &sp28, &D_802902D8.unk058, 0, 0);
            if (pc != NULL) {
                pc->unk28 = pc->unk28 | 0x41;
                pc->unk0D0->unk18 = 0.6f;
                pc->unk70 = 0.6f;
            }
        }
        D_802902D8.unk058.y = 0.0f;
        if (D_801FAA90[D_80202218].unk01C != 0 && D_801EC740 == 1) {
            D_801FAA90[D_80202218].unk061 = 1;
            func_80167604(3);
            func_80133998(&D_802902D8, 0x44, 0, 0, (-1.0f));
            break;
        }
        if (D_8028FBD8.unk12 > 0x14 && D_802900F0 == NULL && D_802900F4 == 0) {
            func_80175560();
            if (D_802900F0 != NULL) { func_8017541C(D_802900F0); }
        }
        break;
    case 4:    /* 0x8016BD34 */
        if (D_8028FBD8.unk02 == 0) { break; }
        D_8028FBD8.unk02 = D_8028FBD8.unk02 - 1;
        if (D_8028FBD8.unk02 != 0) { break; }
        func_80133998(&D_802902D8, 0x43, 0, 0, 0.5f);
        func_80133998(&D_802902D8, 0x2A, 1, 1, 0.0f);
        D_8028FBD8.unk00 = 0xC;
        func_8017541C(&D_8029F978);
        func_801B2B58(&D_8029F978, D_8029F978.unk058.x, D_8029F978.unk058.z);
        D_802902D8.unk058.y = (f32)(D_802902D8.unk058.y + D_801ED680 * 0.7 * 10.0);
        D_802902D8.unk058.y =
            D_802902D8.unk058.y * (D_802902D8.unk0D0->unk00 / 1.0e1f);
        func_801B13CC();
        func_80178134(0xA7, &D_802902D8.unk034, 100, 0x80);
        if (D_8029F487 == 1) {
            func_80178134(0x104, &D_802902D8.unk034, 100, 0x80);
        }
        if (D_80290000.unk1D0 == 0) { break; }
        /* ODDITY: goto into case 30's body.  0x8016BE88 is `j 0x8016D894`, the
         * `D_8029F482 = 1` store case 30 makes under the same test.  Writing the
         * store here and leaving the merge to cross-jumping is not measured. */
        goto L8016D894;
    case 7:    /* 0x8016BE90 */
        D_802902D8.unk070 = 0.85f;
        sp28 = D_802902D8.unk034;
        sp28.y = sp28.y - 1.0e1f;
        if ((D_80290134 & 1) == 0 && D_8028FBD8.unk12 < 4) {
            func_801B7344(&sp28, 2, 0);
        }
        /* 0x8016BF0C is `bnez $v0 -> 0x8016CAA4`, case 20's `jal func_80167604`
         * with 3 in the delay slot, not the tail: this arm makes the call too. */
        if (func_8016536C(3) != 0) { func_80167604(3); break; }
        if (func_8016536C(2) != 0) { func_80167604(2); break; }
        /* 0x8016BF44 is `beq $v1,$v0 -> 0x8016D434`, case 17's jal, not the tail:
         * this arm calls func_8017797C.  With the call here jump2's cross-jumping
         * keeps case 17's copy and cases 31 and 42 lose theirs, as in the ROM. */
        if (D_802902D8.unk0DC->unk04 == 0x3E) { func_8017797C(); break; }
        if (func_8016536C(0x18) != 0) { func_80167604(0x18); }
        break;
    case 14:    /* 0x8016BF6C */
        if (D_8029F978.unk0D4->unk09 != 0 && (D_8029F978.flags & 0x200000) != 0) {
            if (*D_8029F978.unkCC > D_8029F978.unk0D8->unk070 + 11.0) {
                D_8029F978.unk058.x = D_8029F978.unk058.x * 0.4;
                D_8029F978.unk058.y = D_8029F978.unk058.y * 0.4;
                D_8029F978.unk058.z = D_8029F978.unk058.z * 0.4;
                func_80167604(0x14);
            }
        }
        if (14.0 < D_802902D8.unk034.y - D_8029F978.unk034.y) {
            D_802902D8.unk058.y =
                (f32)(D_802902D8.unk058.y * 0.85 + D_8029F978.unk058.y * 0.15);
        }
        lim = func_80148E48(&D_802902D8.unk034, &D_8029F978.unk034);
        if (((D_801EC740 == 2 && D_8028FBD8.unk08 != 0) ||
             /* unk01B / unk01A: ROM 0x8016C120 lbu +0x1B, 0x8016C158
              * lbu +0x1A */
             (D_8028FBD8.unk08 != 0 && D_801FAA90[D_80202218].unk01B == 0 &&
              D_801EC740 != 0)) &&
            D_801FAA90[D_80202218].unk01A == 0) {
            if (lim < D_8029F978.unk0D8->unk070 + D_801EEC40 * 7.0 / 0.05) {
                if (D_8029F978.unk058.y < D_801EEC40 / 0.05) {
                    if (D_801EC740 != 2) {
                        func_80178134(0xAC, &D_802902D8.unk034, 100, 0x80);
                    }
                    if ((D_8029F978.unk0D8->unk18A & 2) != 0) {
                        /* One store with a clamp for a divisor.  fold distributes
                         * the division into the conditional's arms (three div.d),
                         * evaluates the numerator once ahead of them (the div.d by
                         * $f20 in the delay slot at 0x8016C254), and the store's
                         * address pseudo, made before the right-hand side, is the
                         * `addu $v0,$s0,$zero` at 0x8016C24C: a copy of this
                         * block's unk058.y anchor that the join block stores
                         * through (0x8016C1B8..0x8016C2D8). */
                        D_8029F978.unk058.y = (f32)(D_801EEC40 * 84.0 / 0.05 /
                            MIN(MAX(D_8029F978.unk0D0->unk00, 1.0e1f), 15.0));
                    } else {
                        /* -15.0f: pool word 0x80107E08 = 0xC1700000 */
                        D_8029F978.unk058.y = (f32)(D_801EEC40 * (-15.0f) / 0.05);
                    }
                    D_8028FBD8.unk08 = 0;
                    D_8029F978.unk068 = D_8029F978.unk058.y;
                    if (D_8028FBE8 == 0xE) {
                        if (3.0e1f < *D_8029F978.unkCC) {
                            func_80133998(&D_802902D8, 0x1B, 0, 0, 1.2f);
                        } else {
                            func_80133998(&D_802902D8, 0x1B, 0, 0, 2.2f);
                        }
                    }
                }
            }
        }
        /* unk036 / unk037 (ROM 0x8016C380 +0x36, 0x8016C394 +0x37), not
         * unk03A / unk03B. */
        if ((D_801FAA90[D_80202218].unk036 != 0 ||
             D_801FAA90[D_80202218].unk037 != 0) && D_801EC740 != 0) {
            /* Tmr.unk08, the member the head already writes -- not a scalar
             * extern.  0x8016C3BC stores it BETWEEN `lw unk0DC` and `lw 0x4($v0)`:
             * sched keeps a pointer load behind a store only when the store is
             * to a struct member (true_dependence); past a fixed scalar it moves
             * the load up. */
            D_8028FBD8.unk08 = 1;
            if (D_802902D8.unk0DC->unk04 != 0 && D_8028FBE4 == 0) {
                D_8028FBE4 = 1;
            }
        }
        break;
    case 18:    /* 0x8016C3EC */
        if (D_8028FBD8.unk12 < 3) { D_802902D8.unk058.y = 0.0f; }
        else                { D_802902D8.unk058.y = (-14.0f); }
        if ((D_802902D8.flags & 0x2000) == 0) {
            D_802902D8.unk058.x = D_802902D8.unk058.x / 2.0f;
            D_802902D8.unk058.z = D_802902D8.unk058.z / 2.0f;
        }
        break;
    case 19:    /* 0x8016C46C */
        if (D_8028FBD8.unk12 == 3) {
            func_80133998(&D_802902D8, 0x3F, 0, 0, 1.0f);
            func_80133998(&D_802902D8, 0x2A, 1, 1, 0.0f);
            D_8028FBD8.unk00 = 6;
        }
        if (func_801B1580() != 0) { func_80175388(&D_802902D8.unk0D8->unk074, 11.0f); }
        else                      { func_80175388(&D_802902D8.unk0D8->unk074, 13.0f); }
        break;
    case 2:    /* 0x8016C508 */
        if (D_8029F978.unk02C == NULL && D_802902D8.unk058.y < 0.0f) {
            v_02 = D_8029F978.unk0D8->unk070;
            /* `<`, not `>`: 0x8016C578 is `c.lt.s diff,limit; bc1f out`, so the
             * arm runs when the height difference is BELOW r1 + 3 * r2; with the
             * next test it lies between r1 + r2 and r1 + 3 * r2. */
            if (D_802902D8.unk034.y - D_8029F978.unk034.y <
                    v_02 + D_802902D8.unk0D8->unk070 * 3.0f &&
                v_02 + D_802902D8.unk0D8->unk070 < D_802902D8.unk034.y - D_8029F978.unk034.y &&
                D_802902D8.unk0D4->unk06 != 0x14) {
                if (func_80148DB0(&D_802902D8.unk034, &D_8029F978.unk034) <
                    D_8029F978.unk0D8->unk070 + 1.0e1f) {
                    func_80149428(&sp28, &D_802902D8.unk034, &D_8029F978.unk034);
                    /* 0.15: pool double at 0x80107E2C = 0x3FC3333333333333,
                     * loaded at 0x8016C600 */
                    sp28.x = (f32)(sp28.x * 0.15);
                    sp28.z = (f32)(sp28.z * 0.15);
                    func_80149428(&D_802902D8.unk058, &D_802902D8.unk058, &sp28);
                }
            }
        }
        if (D_8028FBD8.unk12 > 1 && D_8029F978.unk02C == &D_802902D8) { D_8029F978.unk02C = NULL; }
        /* ODDITY: range test as an unsigned subtraction with a (u16) cast (ROM
         * 0x8016C670 `lhu; addiu -1; sltiu 4`: the load itself is unsigned); a
         * two-sided comparison is not measured. */
        if ((u32)((u16)D_8028FBD8.unk12 - 1) < 4 && D_802902D8.unk0D4->unk06 != 0x12 &&
            /* unk01A: ROM 0x8016C6C0 `lbu $v0,-0x5556($at)` is
             * D_801FAA90 + 0x1A */
            D_801FAA90[D_80202218].unk01A != 0 && D_801EC740 == 1) {
            D_802902D8.unk058.y =
                (f32)(D_802902D8.unk058.y + D_801EEC40 * 1.2 / 0.05);
        }
        /* ODDITY: `ec` is assigned inside the condition and stored at the end of
         * the block.  The ROM keeps D_801EC740 in a register from this test to
         * the `D_8028FC04 = ` store (which stores that register, not a constant
         * 1); other spellings of the copy are not measured. */
        if (D_801FAA90[D_80202218].unk036 != 0 &&
            D_802902D8.unk0D8->unk188 == 0 && D_8028FBD8.unk12 > 1 &&
            (ec = D_801EC740) == 1 && D_8028FC04 == 0) {
            if ((-13.0f) <= D_802902D8.unk058.y) {
                func_80178134((s16)(func_80147000(4) + 0xFB), &D_802902D8.unk034,
                              100, 0x80);
                func_80133998(&D_802902D8, 0x42, 0, 0, 1.4f);
                /* The quotient is case 42's `w` (its horizontal length), not the
                 * function-wide `lim`.  0x8016C84C divides into $f22 and 0x8016C870
                 * negates it there with no call between, so the variable crosses a
                 * call somewhere else; lim, hi, v2 and w are the four in $f22.
                 * What picks w is the sqrt temporary: the ROM has it in $f14
                 * (0x8016C824), and it takes its preferences from the variable it
                 * is divided into (global.c expand_preferences).  Only w prefers
                 * $f14, from `func_80147460(sp28.y, w)` at 0x80170FB8.  With lim or
                 * v2 the temporary is in $f2; with hi case 33 moves. */
                w = sqrtf(D_802902D8.unk058.x * D_802902D8.unk058.x +
                          D_802902D8.unk058.z * D_802902D8.unk058.z) / 4.0f;
                D_802902D8.unk058.x = D_802902D8.unk058.z = 0.0f;
                func_8016049C(&D_802902D8, -w, D_802902D8.unk0D0->unk08);
                D_802902D8.unk058.y = (f32)(D_801EEC40 * 8.0 / 0.05);
                D_8028FC04 = ec;
            }
        }
        break;
    case 20:    /* 0x8016C8C0 */
        /* the saved D_8028FBD8.unk14 is case 1's `prev`: the ROM holds both in $s0 */
        if (func_801A2944(934.1f, &D_802902D8) != 0 ||
            func_801A2944(942.0f, &D_802902D8) != 0 ||
            func_801A2944(9.5e2f, &D_802902D8) != 0 ||
            func_801A2944(1079.1f, &D_802902D8) != 0 ||
            func_801A2944(1084.0f, &D_802902D8) != 0 ||
            func_801A2944(1088.0f, &D_802902D8) != 0) {
            func_80178134(0x94, &D_802902D8.unk034, 0x78,
                          (s16)(func_80147000(0x28) + 0x6E));
        } else {
            if (func_801A2944(937.0f, &D_802902D8) != 0 ||
                func_801A2944(946.0f, &D_802902D8) != 0 ||
                func_801A2944(954.0f, &D_802902D8) != 0 ||
                func_801A2944(1082.0f, &D_802902D8) != 0 ||
                func_801A2944(1086.0f, &D_802902D8) != 0 ||
                func_801A2944(1.09e3f, &D_802902D8) != 0) {
                func_80178134(0x95, &D_802902D8.unk034, 0x78,
                              (s16)(func_80147000(0x28) + 0x6E));
            }
        }
        /* ODDITY: Cam read as an f32 array; [3] is unk0C.  The member is not measured. */
        D_8029F978.unk0D0->unk0C = ((f32 *)D_802902D8.unk0D0)[3];
        /* 0x8016CAA4 -- case 7 cross-jumps into this call */
        if (((D_8029F978.flags & 0x200000) == 0 || D_8029F978.unk0D4->unk09 == 0) &&
            D_801FAA90[D_80202218].unk03A != 0 && D_801EC740 == 1) {
            func_80167604(3);
            break;
        }
        if (D_801FAA90[D_80202218].unk01C != 0 && D_801EC740 == 1) {
            func_801766C0();
            break;
        }
        if (D_801FAA90[D_80202218].unk01A == 0 && D_801EC740 == 1) {
            D_8028FBD8.unk22 = 0;
        }
        if (D_8028FBD8.unk00 == 0 &&
            ((D_8029F978.flags & 0x200000) == 0 || D_8029F978.unk0D4->unk09 == 0) &&
            D_8028FBD8.unk12 > 1 &&
            (D_802902D8.unk034.y - D_8029F978.unk034.y >
                 D_8029F978.unk030 + D_802902D8.unk0D8->unk070 + 1.0f ||
             D_801ED680 * 3.0f < D_8029F978.unk058.y)) {
            func_80167604(1);
            func_801B13CC();
            D_8029F978.unk02C = NULL;
            D_802902D8.unk058.y = D_8029F978.unk058.y;
        }
        func_801B2B58(&D_8029F978, D_8029F978.unk058.x, D_8029F978.unk058.z);
        if (0.1 < sqrtf(D_8029F978.unk058.x * D_8029F978.unk058.x +
                               D_8029F978.unk058.z * D_8029F978.unk058.z)) {
            D_802902D8.unk088 = func_801496C8(
                (f32)(func_80147460(D_8029F978.unk058.x, D_8029F978.unk058.z) + 3.141592654));
        }
        D_802902D8.unk0D8->unk188 = 1;
        lim = func_80148DB0(&D_8029F978.unk034, &D_8029F978.unk040);
        prev = D_8028FBD8.unk14;
        if (lim < 0.1) {
            if (prev != -1) {
                func_80133998(&D_802902D8, 2, 0, 0, 0.0f);
                func_80133998(&D_802902D8, 0x2A, 1, 1, 0.0f);
            }
            D_8028FBD8.unk14 = -1;
            break;
        }
        D_8028FBD8.unk14 = 3;
        /* ODDITY: single-use flag (accepted for now by the owner's ruling of
         * 2026-11-26).  0x8016CD74 is `xori $v0,$s0,3; beqz $v0`.  mips.c
         * gen_int_relational emits the XOR only when the comparison's VALUE is
         * wanted; a branch on reg != const is `li; beq`, as at 0x8016CD24 for
         * -1.  Measured as li/beq: `if (prev != 3)`, `prev ^ 3`,
         * `prev != D_8028FBD8.unk14`, `(u8)(prev != 3)`.  Byte-identical to
         * this: the flag computed before the store, and
         * `(prev == 3) != (D_8028FBD8.unk14 == 3)`.  The ROM requires a value;
         * which of those three spellings it was is not decided. */
        chg = prev != 3;
        if (chg) {
            if (D_802902D8.unk0DC->unk02 == 0x2A) {
                func_80133998(&D_802902D8, 2, 0, 0, (-0.6f));
                func_80133998(&D_802902D8, 0, 1, 1, 0.0f);
            } else {
                func_80133998(&D_802902D8, 0, 1, 0, 0.0f);
            }
        }
        if (D_802902D8.unk0DC->unk02 == 2) { break; }
        if (lim > D_801EF454 && D_802902D8.unk0DC->unk02 != 1) {
            func_80133998(&D_802902D8, 1, 1, 0, 0.0f);
        } else if (lim <= D_801EF454 && D_802902D8.unk0DC->unk02 != 0) {
            func_80133998(&D_802902D8, 0, 1, 0, 0.0f);
        }
        if (D_802902D8.unk0DC->unk02 == 0) {
            lim = (f32)(lim / D_801EF450);
        } else {
            lim = (f32)(lim / (D_801EF450 * 3.0f));
        }
        func_80133B90(&D_802902D8, lim);
        break;
    case 22:    /* 0x8016CED0 */
        if (D_8028FBD8.unk12 == 3) {
            D_801EF460 = 3.5f;
            func_80175388(&D_802902D8.unk0D8->unk074, 6.5f);
        }
        /* ODDITY: range test as an unsigned subtraction, as in case 2. */
        if ((u32)((u16)D_8028FBD8.unk12 - 4) < 0x12) {
            D_802902D8.unk0D0->unk08 = 14.0f;
            func_8016049C(&D_802902D8, D_801EF460, D_802902D8.unk0D0->unk08);
            D_801EF460 = (f32)(D_801EF460 * 0.95);
            D_802902D8.unk0D0->unk08 = 35.0f;
        }
        if (D_8028FBD8.unk12 == 0x16) {
            func_80175388(&D_802902D8.unk0D8->unk074, 13.0f);
        }
        if (D_8028FBD8.unk12 == 4) {
            D_802902D8.unk058.y = (f32)(D_802902D8.unk058.y + 6.0);
            func_80178134((s16)(func_80147000(2) + 0xFF), &D_802902D8.unk034,
                          100, 0x8A);
        }
        if (D_802902D8.unk0DC->unk04 != 0 && D_802902D8.unk0D8->unk188 != 0) {
            D_802902D8.unk07C = D_802902D8.unk088 = D_802902D8.unk07C;
        }
        break;
    case 23:    /* 0x8016D054 */
        if (D_8028FBD8.unk12 == 0xA) {
            D_802902D8.unk088 = func_801496C8(D_802902D8.unk07C + 3.141592654);
        }
        /* -0.2f on the fall-through arm (0x8016D0B0 `lui $a1,0xBE4C`), +0.2f on
         * the else (0x8016D0C8, 0x3E4C) */
        if (D_8028FBD8.unk12 < 0xB) { func_8016049C(&D_802902D8, -0.2f, D_802902D8.unk0D0->unk08); }
        else                  { func_8016049C(&D_802902D8, 0.2f, D_802902D8.unk0D0->unk08); }
        if (D_802902D8.unk0DC->unk04 != 0) { func_8017797C(); }
        break;
    case 24:    /* 0x8016D0EC */
        D_802902D8.unk058 = D_801ED3C4;
        sp28.x = sp28.y = sp28.z = 0.0f;
        func_8015F910(&D_80290200, &sp28, &D_801ED3C4, 0, 0, 0, 0, 0x20,
                      D_80290000.unk94, D_80290000.unk94);
        func_801493EC(&D_802902D8.unk034, &D_802902D8.unk034, 0.5f,
                      &D_80290200, 0.5f);
        if (D_8028FBD8.unk12 > 0x14 && D_802902D8.unk0DC->unk04 == 0x13 &&
            func_80147000(200) < 10) {
            func_80133998(&D_802902D8, 0x12, 0, 0, 0.0f);
        }
        if (D_802900AC[1] <= 0.92) { func_80167604(0x1B); }
        D_802902D8.unk0D8->unk188 = 1;
        break;
    case 26:    /* 0x8016D224 */
        if (func_801A2944(825.0f, &D_802902D8) != 0) {
            func_80178134(0x9A, &D_802902D8.unk034, 0x5A, 0x80);
        }
        sp28.x = sp28.y = sp28.z = 0.0f;
        func_8015F910(&D_80290200, &sp28, &D_801ED3C4, 0, 0, 0, 0, 0x20,
                      D_80290000.unkA8, D_80290000.unkA8);
        sp28.x = D_80290200.x - D_802902D8.unk034.x;
        sp28.y = D_80290200.y - D_802902D8.unk034.y;
        sp28.z = D_80290200.z - D_802902D8.unk034.z;
        func_80148D0C(&D_802902D8.unk034, &sp28, 0.4f);
        if (D_802902D8.unk0DC->unk04 == 0x23) { func_8017797C(); }
        break;
    case 25:    /* 0x8016D318 */
        sp28.x = sp28.y = sp28.z = 0.0f;
        func_8015F910(&D_80290200, &sp28, &D_801ED3C4, 0, 0, 0, 0, 0x20,
                      D_80290000.unkA8, D_80290000.unkA8);
        D_8028FD24 = D_8028FD24 - D_8029007C;
        D_802902D8.unk058.y = 0.0f;
        if (D_8028FBD8.unk12 < 0xB) {
            func_80149428(&sp28, &D_80290200, &D_802902D8.unk034);
            sp28.x = sp28.x * D_801EF43C;
            sp28.z = sp28.z * D_801EF43C;
            sp28.y = (D_80290200.y + D_801EF440) - D_802902D8.unk034.y;
            func_80148D0C(&D_802902D8.unk034, &sp28, 0.4f);
        }
        break;
    case 17:    /* 0x8016D420 */
        if (D_802902D8.unk0DC->unk04 != 0) {
            func_8017797C();
        }
        break;
    case 27:    /* 0x8016D444 */
        if (D_8028FBD8.unk12 > 3) {
            /* One compound assignment with the macro clamp.  0x8016D474 copies
             * the compared unk070 ($f2) into the += operand ($f6), the three arms
             * add into a fresh $f0 and one store at 0x8016D528 goes through the
             * unk0D8 loaded for the test ($v1), while the clamp's second
             * evaluation reloads everything (0x8016D4D0). */
            if (D_802902D8.unk0D8->unk074 != D_802902D8.unk0D8->unk070) {
                D_802902D8.unk0D8->unk070 += MIN(MAX(-D_802902D8.unk0D0->unk4C,
                    (D_802902D8.unk0D8->unk074 -
                     D_802902D8.unk0D8->unk070) / 4.0f),
                    D_802902D8.unk0D0->unk4C);
            }
            if (D_802902D8.unk0D4->unk06 == 0x18 && D_8028FBD8.unk12 < 6) {
                func_8016049C(&D_802902D8, 1.0f, D_802902D8.unk0D0->unk08);
            }
        }
        if (D_8028FBD8.unk12 == 3) {
            func_80175388(&D_802902D8.unk0D8->unk074, 13.0f);
            D_802902D8.flags = D_802902D8.flags | 1;
            if (D_802902D8.unk0D4->unk06 == 0x18) {
                func_8016049C(&D_802902D8, 4.0f, D_802902D8.unk0D0->unk08);
            } else {
                func_8016049C(&D_802902D8, -4.0f, D_802902D8.unk0D0->unk08);
            }
        }
        break;
    case 30:    /* 0x8016D604 */
        if (D_8028FBD8.unk12 < 5) {
            /* The += comes FIRST: ROM 0x8016D654 `la $a0,D_8029F9B0` + lwc1/swc1
             * 0($a0), with unk058.* and flags absolute.  cse1 anchors a symbol at
             * the first member address it sees in the block, so unk034.y has to
             * be the first D_8029F978 member referenced; written after the
             * zeroing it comes out absolute. */
            D_8029F978.unk034.y += D_801EF458;
            D_8029F978.unk058.x = D_8029F978.unk058.y = D_8029F978.unk058.z = 0.0f;
            D_8029F978.flags = D_8029F978.flags & ~1;
            D_802902D8.unk058.x = D_802902D8.unk058.x * 0.9;
            D_802902D8.unk058.y = D_802902D8.unk058.y * 0.9;
            D_802902D8.unk058.z = D_802902D8.unk058.z * 0.9;
            break;
        }
        if (D_8028FBD8.unk12 == 5) {
            D_8029F978.flags = D_8029F978.flags | 1;
            func_80178134(0xA8, &D_802902D8.unk034, 100, 0x80);
            D_8029F978.unk088 = D_802902D8.unk07C;
            D_8029F978.unk07C = D_802902D8.unk07C;
            func_801B13CC();
            D_8029F978.unk058.y = (f32)(D_802902D8.unk0D0->unk00 * 13.5 /
                (5.0f < D_8029F978.unk0D0->unk00
                     ? (f64)D_8029F978.unk0D0->unk00 : 5.0));
            D_8029F978.unk058.x = D_8029F978.unk058.z = 0.0f;
            D_8029F978.unk0D8->unk000 = NULL;
            func_8016049C(&D_8029F978,
                          (f32)(D_802902D8.unk0D0->unk00 * 3.0 / D_8029F978.unk0D0->unk00),
                          D_8029F978.unk0D0->unk08);
            func_801B2B58(&D_8029F978, D_8029F978.unk058.x, D_8029F978.unk058.z);
            D_802902D8.unk058 = D_801ED3C4;
            D_801FAA90[D_80202218].unk01C = 0;
            D_801FAA90[D_80202218].unk0E8 = 1000;
            D_80290000.unkDC = 10;
            if (D_80290000.unk1D0 != 0) {
          /* ODDITY: target of the goto in case 4 */
          L8016D894: ;
                D_8029F482 = 1;
            }
            break;
        }
        /* 0x8016D8A4 */
        if (func_8016536C(1) != 0) { func_80167604(1); }
        break;
    case 31:    /* 0x8016D8C4 */
        if (D_802901D4 != 0 || (D_80290000.unk1D0 != 0 && D_8029F482 > 0x31)) {
            func_80149428(&sp28, &D_8029F978.unk034, &D_802902D8.unk034);
            if (1.0e1f < sqrtf(sp28.x * sp28.x + sp28.z * sp28.z)) {
                D_802902D8.unk088 = func_801496C8(func_80147460(sp28.x, sp28.z));
            }
        }
        if (5.9 < D_802902D8.unk078 || D_802902D8.unk078 < 4.0f) {
            /* unk084 is stored first (0x8016D9DC, absolute), unk078 second
             * (0x8016D9E0, through the $s0 the test loaded it with). */
            D_802902D8.unk078 = D_802902D8.unk084 =
                func_801496C8((f32)(D_802902D8.unk078 - 0.24));
        }
        dy = D_8029F978.unk034.y - D_802902D8.unk034.y;
        if (dy > 0.0f ? dy < 15.0f : -dy < 15.0f) {
            if (func_80148DB0(&D_8029F978.unk034, &D_802902D8.unk034) <
                (D_8029F978.unk0D8->unk070 + D_802902D8.unk0D8->unk070) - 18.0f) {
                func_80178134(0xAB, &D_802902D8.unk034, 0x46, 0x8A);
                D_802902D8.unk0D4->unk04 = 0xB;
                D_802902D8.unk0D4->unk06 = 0x1F;
                D_8029F978.unk058.x = D_8029F978.unk058.x * 0.0f;
                D_8029F978.unk058.y = D_8029F978.unk058.y * 0.0f;
                D_8029F978.unk058.z = D_8029F978.unk058.z * 0.0f;
                D_8028FBD8.unk12 = 0;
                break;
            }
        }
        if (func_80174B58() == 0) {
            D_8029F978.unk02C = NULL;
            func_8017797C();
            break;
        }
        /* The height difference and, below, the distance are ONE variable, and it
         * is not this case's own: the ROM keeps both in $f22 (0x8016DB4C,
         * 0x8016DCE8), a call-saved register, although neither value crosses a
         * call here, and copies the sqrt result into it (`mov.s $f22,$f2`) rather
         * than computing it there.  A variable of this case's own that holds only
         * the distance is tied to the sqrt temporary and the copy disappears (the
         * section is then a word short); one that holds both keeps the copy but
         * is given a call-clobbered register.  It is the function-level float that
         * cases 40 and 44 call `lim`: what pins it to $f22 is its overlap with a
         * block-local in $f20 in case 40.  With it in $f22 the coordinate
         * temporaries fall into the ROM's registers by themselves ($f20 z, $f24 x,
         * $f26 60.0). */
        lim = D_8029F978.unk034.y - D_802902D8.unk034.y;
        if (lim < 6.0e1f) {
            sp28.x = D_802902D8.unk034.x - D_8029F978.unk034.x;
            sp28.y = D_802902D8.unk034.y - D_8029F978.unk034.y;
            sp28.z = D_802902D8.unk034.z - D_8029F978.unk034.z;
            if (sp28.x * sp28.x + sp28.z * sp28.z < 2.5e2f) {
                k_31 = (6.0e1f - lim) / 1.2e2f;
                /* Scale, double y, add to one actor, clear y, subtract from the
                 * other (0x8016DBCC..0x8016DC3C: sp28.y is stored three times).
                 * The ROM fixes: z scaled last, the doubling straight after the
                 * scale, x and y added before z, every add before every subtract,
                 * x subtracted before z. */
                sp28.x = sp28.x * k_31;
                sp28.y = sp28.y * k_31;
                sp28.z = sp28.z * k_31;
                sp28.y = sp28.y + sp28.y;
                D_8029F978.unk034.x = D_8029F978.unk034.x + sp28.x;
                D_8029F978.unk034.y = D_8029F978.unk034.y + sp28.y;
                D_8029F978.unk034.z = D_8029F978.unk034.z + sp28.z;
                sp28.y = 0.0f;
                D_802902D8.unk034.x = D_802902D8.unk034.x - sp28.x;
                D_802902D8.unk034.y = D_802902D8.unk034.y - sp28.y;
                D_802902D8.unk034.z = D_802902D8.unk034.z - sp28.z;
                if (D_80290000.unkE0->unk13C <= 0.001) {
                    /* Member stores, and that is why the ROM RELOADS all six coords
                     * below (0x8016DC74..DCA4): a member's address is a pseudo set
                     * inside this block, so when cse skips the block
                     * (invalidate_skipped_set) the store's address "varies",
                     * nonscalar is promoted to all, and every memory value is
                     * dropped.  A scalar global store has a constant address and
                     * leaves them cached. */
                    D_8028FA00.unk140 = 2;
                    D_8028FA00.unk13C = 0.0f;
                }
                /* y LAST, z before x.  The .y addresses are the cse anchors (first
                 * referenced, in the 60.0 test: $a0/$v1 at 0x8016DB34).  When cse1
                 * rescans this join block on its own, a .y access re-teaches it the
                 * anchor's constant (REG_EQUAL on the fresh address pseudo) and any
                 * sibling read AFTER it is rewritten to the sibling's old address
                 * register -> 4($a0) instead of the ROM's absolute load; x,y,z and
                 * every other order with y early does that.  x,z,y keeps them
                 * absolute but swaps $f6/$f8 for the x and y differences. */
                sp28.z = D_802902D8.unk034.z - D_8029F978.unk034.z;
                sp28.x = D_802902D8.unk034.x - D_8029F978.unk034.x;
                sp28.y = D_802902D8.unk034.y - D_8029F978.unk034.y;
                lim = sqrtf(sp28.x * sp28.x + sp28.y * sp28.y + sp28.z * sp28.z);
                if (lim < D_8029F978.unk074) {
                    /* The quotient is a value of its own: `div.s $f4,$f22,$f0`
                     * (0x8016DCFC) leaves the distance in $f22, and the scale k
                     * above was in $f2. */
                    kd_31 = lim / D_8029F978.unk074;
                    D_8029F978.unk058.x = D_8029F978.unk058.x * kd_31;
                    D_8029F978.unk058.y = D_8029F978.unk058.y * kd_31;
                    D_8029F978.unk058.z = D_8029F978.unk058.z * kd_31;
                }
            }
        }
        break;
    case 32:    /* 0x8016DD44 */
        if (D_802901E4 != 0xF) {
            D_802902D8.unk058.x = D_802902D8.unk058.x * 0.6;
            D_802902D8.unk058.y = D_802902D8.unk058.y * 0.6;
            D_802902D8.unk058.z = D_802902D8.unk058.z * 0.6;
        }
        if (D_802902D8.unk0D4->unk06 == 2 && D_8028FBD8.unk12 < 0x1E) {
            D_802902D8.unk058.y = 0.0f;
        }
        switch (D_802901E4) {
        case -1:
        case 7: case 8: case 9: case 10:
        case 11: case 12: case 13: case 14:
            if (D_8028FBD8.unk12 != 8) { break; }
            func_80178134(0xB0, &D_802902D8.unk034, 0x64, 0x80);
            func_801A9054(&D_802902D8, 0, 1);
            D_802902D8.unk088 = D_802902D8.unk07C;
            break;
        case 0: case 1: case 2:
            if (D_8028FBD8.unk12 != 0xA) { break; }
            func_80178134(0xB0, &D_802902D8.unk034, 0x64, 0x80);
            func_801A9054(&D_802902D8, 2, 1);
            D_802902D8.unk088 = D_802902D8.unk07C;
            break;
        case 3: case 4: case 5: case 6:
            if (func_801A2944(561.0f, &D_802902D8) == 0) { break; }
            func_80178134(0xB0, &D_802902D8.unk034, 0x64, 0x80);
            func_801A9054(&D_802902D8, 1, 1);
            D_802902D8.unk088 = D_802902D8.unk07C;
            break;
        default:
            break;
        }
        break;
    case 33:    /* 0x8016DEE0 */
        /* No locals.  Each store's address pseudo is made before its right-hand
         * side (`la $a0` at 0x8016DF04, `addiu $a2,$a0,0xC` at 0x8016DF40, the
         * second related to the first by cse), and because the conditions read
         * D_80290000.unkE4 from memory the conditional may not use the MEM as its
         * target (expr.c safe_from_p) -> one store per statement, after the join.
         * With unkE4 copied into a local first the MEM is the target and each arm
         * stores for itself (measured). */
        D_8029014C[1].unk04 = MIN(D_80290000.unkE4 * 60.0f + 60.0f, 220.0f);
        D_8029014C[1].unk10 = MIN(MAX(10.0f, D_80290000.unkE4 * 200.0f - 50.0f), 200.0f);
        D_80290000.unkE4 = D_80290000.unkE4 * 0.95;
        if (D_801FAA90[D_80202218].unk01A != 0 && D_801EC740 == 1) {
            dv = D_80290000.unkE4 + D_801ED680 * 0.06;
            if (D_801ED680 * 1.001 < dv) { dv = D_801ED680 * 1.001; }
            D_80290000.unkE4 = dv;
        }
        v_33 = D_80290000.unkE4;
        if (v_33 < D_801ED680 * 0.25) { v_33 = D_801ED680 * 0.25; }
        D_80290000.unkE4 = v_33;
        if (D_801EC740 == 1) {
            if (D_801FAA90[D_80202218].unk01B != 0) {
                vb_33 = D_801FAA90[D_80202218].unk004 / 300.0f;
                D_802902D8.unk084 =
                    func_801496C8(vb_33 < 0.6 ? vb_33 + 3.141592654 : 3.7415926f);
                D_802902D8.unk058.x = D_802902D8.unk058.x * 0.85;
                D_802902D8.unk058.z = D_802902D8.unk058.z * 0.85;
                D_802902D8.unk0D0->unk0C = 2.3333333f;
                D_802902D8.flags = D_802902D8.flags & ~1;
                D_802902D8.unk058.y = D_802902D8.unk058.y * 0.98;
                D_80290000.unkE4 = D_80290000.unkE4 * 0.8 + D_801ED680 * 0.8 * 0.2;
            } else {
                vc_33 = D_801FAA90[D_80202218].unk004 / 90.0f;
                D_802902D8.unk084 =
                    /* 3.84159255f, NOT 3.8415927f: cc1n64 rounds "3.8415927f" to 0x4075DCA8,
                     * the ROM pool word at 0x80108018 is 0x4075DCA7 (pi+0.7 rounded in f32). */
                    func_801496C8(vc_33 < 0.7 ? vc_33 + 3.141592654 : 3.84159255f);
                D_802902D8.flags = D_802902D8.flags | 1;
                if (D_801FAA90[D_80202218].unk029 == 0) {
                    v_33 = func_801496C8(D_802902D8.unk078 - 3.141592654);
                    D_802902D8.unk058.y = D_802902D8.unk058.y +
                        D_80290000.unkE4 * (1.0 - v_33 / 1.8);
                }
            }
        } else {
            D_802902D8.unk084 = 3.1415927f;
        }
        if (D_8029F47E == 0 && D_8029F978.unk02C == NULL &&
            (D_8029F978.flags & 0x40000000) != 0) {
            D_8029F978.unk02C = &D_802902D8;
            D_8028FBD8.unk23 = 0;
            D_80290000.unkDC = D_801EF45C - 1;
        }
        if (D_8029F978.unk02C == &D_802902D8 && D_8029F47E == 0) {
            func_801B2A1C();
            hi = D_801ED680 * 5.0f *
                 (D_802902D8.unk0D0->unk00 /
                  (D_802902D8.unk0D0->unk00 + D_8029F978.unk0D0->unk00 * 3.0f / 4.0f));
            D_802902D8.unk0D0->unk0C = hi;
            lo = -D_801ED680 * 6.0f *
                 ((D_802902D8.unk0D0->unk00 + D_8029F978.unk0D0->unk00 / 2.0f) /
                  D_802902D8.unk0D0->unk00);
            sp28.x = 0.0f;
            sp28.z = 0.0f;
            if (D_8029F978.unk0D8->unk18A != 0) {
                D_8029F978.flags = D_8029F978.flags | 1;
                D_8029F978.unk058 = D_802902D8.unk058;
                sp28.y = D_8029F978.unk0D8->unk070 + -9.0f;
                lo = -D_801ED680;
                func_8014915C(&sp28, &sp28,
                              func_801496C8(D_802902D8.unk078 - 3.141592654), 0);
                func_801490AC(&sp28, &sp28, D_802902D8.unk07C);
                /* The two arms are separate copies down to the call; jump2 merges
                 * only the tail from `addu $a1,$a0` (0x8016E680), which is where
                 * arm 1's `j` lands.  One assignment per member, in x, y, z order:
                 * the ROM has a single `swc1 ,0x3C($sp)` on each path (0x8016E6A4),
                 * and flow.c drops a first store only when no MEM is read before
                 * the second (last_mem_set), so `sp38.y = a; sp38.y = sp38.y + b`
                 * leaves two.  The other five orders differ in registers.
                 * blend / blendb: `mtc1 $v0,$f8; cvt.s.w $f8,$f8; div.s $f8,$f8,$f0`
                 * in both arms is local-alloc tying the conversion to its
                 * destination, which needs a pseudo confined to one basic block.
                 * One variable set in both arms goes to global-alloc ($f10).  Two block-local variables and no variable at
                 * all (the quotient written twice in the call) give the same
                 * bytes. */
                blend = (f32)D_80290000.unkDC / (f32)D_801EF45C;
                sp38.x = D_8029F978.unk034.x + sp28.x;
                sp38.y = D_8029F978.unk034.y + sp28.y;
                sp38.z = D_8029F978.unk034.z + sp28.z;
                func_80149398(&D_802902D8.unk034, &D_802902D8.unk034, blend, &sp38,
                              1.0f - blend);
            } else {
                D_8029F978.flags = D_8029F978.flags & ~1;
                D_8029F978.unk058 = D_802902D8.unk058;
                sp28.y = -(D_8029F978.unk0D8->unk070 + -9.0f);
                func_8014915C(&sp28, &sp28,
                              func_801496C8(D_802902D8.unk078 - 3.141592654), 0);
                func_801490AC(&sp28, &sp28, D_802902D8.unk07C);
                blendb = (f32)D_80290000.unkDC / (f32)D_801EF45C;
                sp38.x = D_802902D8.unk034.x + sp28.x;
                sp38.y = D_802902D8.unk034.y + sp28.y;
                sp38.z = D_802902D8.unk034.z + sp28.z;
                func_80149398(&D_8029F978.unk034, &D_8029F978.unk034, blendb, &sp38,
                              1.0f - blendb);
            }
            if (D_801FAA90[D_80202218].unk01C != 0 &&
                D_8029F978.unk0D8->unk18A == 0) {
                D_8029F47E = 6;
                D_8028FA00.unk0C8 = &D_802902D8.unk034;
                D_8028FA00.unk0D0 = &D_802902D8.unk058;
                D_8029F978.flags = D_8029F978.flags | 1;
            }
        } else {
            hi = D_801ED680 * 6.0f;
            lo = -D_801ED680 * 5.0f;
        }
        if (D_802902D8.unk058.y < lo) {
            D_802902D8.unk058.y = lo;
        } else if (hi < D_802902D8.unk058.y) {
            D_802902D8.unk058.y = hi;
        }
        break;
    case 34:    /* 0x8016E790 */
        for (i = 0; i < 4; i++) {
            /* ODDITY: pointer temporaries.  ROM 0x8016E794..A8 hoists
             * &D_8029F978.unk034 ($s0) and &D_802902D8.unk034 ($a0, with &D_802902D8
             * derived as $a0-0x34), reads .x through them and .y/.z ABSOLUTELY
             * inside the loop.  That is p->x / p->y / p->z through a pointer whose
             * constant value cse1 knows: p->x stays (mem (reg p)), p->y/p->z fold to
             * constant addresses in find_best_addr.  Direct members would read
             * 0/4/8 off one hoisted register.  The pointers are assigned at the TOP
             * of the body, ahead of the `pl != NULL` branch: a user-variable pointer
             * set after a conditional jump is not a loop.c movable unless every use
             * is in its own basic block, and these are used again after the call.
             * vq before vp is the ROM's order.  What the original wrote to get a
             * pointer here (an inline, a macro, a parameter) is not recovered.
             * The Ctl is again indexed as four Plane pointers, as in case 1. */
            Vec3 *vq = &D_8029F978.unk034; Vec3 *vp = &D_802902D8.unk034;
            pl = ((Plane **)D_802902D8.unk0D8)[i];
            if (pl != NULL) {
                if ((vp->x * pl->a + vp->y * pl->b +
                     vp->z * pl->c + pl->d) *
                    (vq->x * pl->a + vq->y * pl->b +
                     vq->z * pl->c + pl->d) < 0.0f) {
                    func_8017797C();
                    if (D_8029F978.unk02C == &D_802902D8) { D_8029F978.unk02C = NULL; }
                    break;
                }
            }
        }
        if (D_802902D8.unk0D4->unk04 != 0x22) { break; }
        func_80160228(&D_802902D8, 1);
        D_802902D8.unk0D8->unk074 = (f32)(D_8029F978.unk0D8->unk074 + 0.05);
        func_8015F910(&D_80290200, &sp28, &D_801ED3C4, 0, 0, 0, 0, 0x20,
                      D_80290000.unk94, D_80290000.unk94);
        if (D_802902D8.unk0DC->unk04 != 0) {
            D_8029F978.unk034 = D_80290200;
            D_8029F978.unk034.y = (f32)(D_8029F978.unk034.y +
                (D_8029F978.unk030 - D_802902D8.unk0BC.x * 13.0 / 0.05));
            func_80167604(3);
            break;
        }
        sp28.x = D_802901F0.x - D_80290200.x;
        sp28.y = D_802901F0.y - D_80290200.y;
        sp28.z = D_802901F0.z - D_80290200.z;
        if ((f32)(D_802902D8.unk0DC->unk48[8].unk00 +
                  (D_802902D8.unk0DC->unk48[8].unk02 -
                   D_802902D8.unk0DC->unk48[8].unk00) / 2) < D_802902D8.unk0DC->unk4C) {
            func_80148D0C(&D_802902D8.unk034, &sp28, -0.15f);
            D_802902D8.unk034.y = (D_8029F978.unk034.y + D_802902D8.unk034.y) / 2.0f;
            if (9.0 < D_8029F978.unk030) {
                D_802902D8.unk034.y = (f32)(D_802902D8.unk034.y + (D_8029F978.unk030 - 9.0));
            }
            func_80149318(&D_8029F978.unk034, &D_802902D8.unk034);
        } else {
            func_80148D0C(&D_802902D8.unk034, &sp28, (f32)(0.4 / D_8028FBD8.unk12));
        }
        D_8028FBC4 = D_802902D8.unk034.y;
        break;
    case 35:    /* 0x8016EAFC */
        if (func_8016536C(0x19) != 0) {
            func_80167604(0x19);
            break;
        }
        if (D_80290108 == 1) { break; }
        if (D_8028FBD8.unk12 == 4) { func_80133B90(&D_802902D8, 0); }
        /* The ROM's constant is the f64 at 0x80108094 (3FB999999999999A = 0.1);
         * splat labels 0x80108090 as a .double and 0x80108098 as a .float, so the
         * real literal straddles that boundary -- same class of rodata mis-split
         * as jtbl_80107BA8. Spelled as the literal here. */
        if (0.1 < sqrtf(D_802902D8.unk058.x * D_802902D8.unk058.x +
                        D_802902D8.unk058.z * D_802902D8.unk058.z)) {
            if (D_802902D8.unk0D8->unk000 != NULL &&
                D_802902D8.unk0D8->unk188 == 0) {
                D_802902D8.unk088 = func_801496C8(
                    func_80147460(D_802902D8.unk0D8->unk000->unk00,
                                  D_802902D8.unk0D8->unk000->unk08));
                /* ODDITY: D_8029034C is D_802902D8.unk074 and D_80290308 (below)
                 * is .unk030, declared as their own externs; the member spellings
                 * are measured byte-identical. */
                if (D_8029034C != 0.0f && D_8029034C < 5.0f) {
                    /* 2nd arg is unk088 -- the func_801496C8 result just stored to it.  ROM
                     * 0x8016EBF0 `mov.s $f14,$f0` keeps that value in the arg register and
                     * stores it from $f14; the old `0.1` 2nd arg emitted a spurious extra pool
                     * literal (0.1f) and broke the pool order from 0x801080A0 on. */
                    if (func_8014944C(D_802902D8.unk07C, D_802902D8.unk088) < 0.1) {
                        dk = (D_8029034C + 1.5) / D_8029034C;
                        /* ODDITY: pointer local.  The scale goes through a pointer;
                         * plain members cannot give the ROM's 0($s0) / absolute /
                         * absolute here.  .z already has an address pseudo from the
                         * sqrtf test, and when cse1 rescans from the label after that
                         * test a plain `.x` access ahead of it turns `.z` into 8($s0)
                         * (measured; z-first orders keep it absolute but emit z first).
                         * Through vl no member address pseudo is created, so y and z
                         * fold to constants.  Assigning vl before the test and using it
                         * there too is byte-identical. */
                        vl = &D_802902D8.unk058;
                        vl->x = (f32)(vl->x * dk);
                        vl->y = (f32)(vl->y * dk);
                        vl->z = (f32)(vl->z * dk);
                    }
                }
            } else {
                D_802902D8.unk088 = func_801496C8(
                    func_80147460(D_802902D8.unk058.x, D_802902D8.unk058.z));
            }
            /* inside the speed test: ROM 0x8016EBA0 `bc1f` goes to the tail,
             * not to the unk000 test at 0x8016ECDC */
            if (D_802902D8.unk0D8->unk000 != NULL) {
                func_80148CC8(&sp28, &D_802902D8.unk034, D_802902D8.unk0D8->unk000,
                              (f32)(-D_80290308 * 0.88));
                sp28.x = sp28.x + (f32)(func_80147000(7) - 3);
                sp28.z = sp28.z + (f32)(func_80147000(7) - 3);
                sp38.x = (f32)(D_802902D8.unk058.x / 1.4);
                sp38.y = 2.0f;
                sp38.z = (f32)(D_802902D8.unk058.z / 1.4);
                func_801B66D4(0, &sp28, &sp38, 0, 0);
            }
        }
        break;
    case 36:    /* 0x8016EDD0 */
        /* ODDITY: unk084 / unk088 / unk08C copied as one 12-byte aggregate through
         * a cast (three lw/sw in the ROM).  They are three f32 members in Scene;
         * a Vec3 member there, or three assignments, is not measured. */
        *(Vec3 *)&D_802902D8.unk02C->unk084 = *(Vec3 *)&D_802902D8.unk084;
        func_80160228(D_802902D8.unk02C, 1);
        D_802996E8[D_802902D8.unk02C->unk0D4->unk02].unk278 = 10;
        if (D_801FAA90[D_80202218].unk01A == 0 && D_801EC740 == 1) {
            D_8028FBD8.unk22 = 0;
        }
        func_80175EC0();
        if (D_801FAA90[D_80202218].unk01A != 0 && D_801EC740 == 1 &&
            D_802902D8.unk02C->unk0D8->unk188 != 0 && D_8028FBD8.unk02 == 0 &&
            D_8028FBD8.unk12 > 5) {
            if (D_8028FBD8.unk22 == 0) {
                func_80133998(D_802902D8.unk02C, 10, 0, 0, 0.0f);
                func_80133998(D_802902D8.unk02C, 7, 0, 1, 0.0f);
                D_8028FBD8.unk02 = 5;
            } else {
                D_8028FBD8.unk02 = 1;
                func_80133998(D_802902D8.unk02C, 7, 0, 0, 0.0f);
                func_80178134(0x13, &D_802902D8.unk034, 100, 0x80);
            }
        }
        /* 0x8016EF98 and 0x8016EFB8 both go to 0x80170238, the unk038 test, not to
         * the tail and not to the unk058.y store: the countdown block is nested,
         * the store belongs to the `== 0` arm, and the unk038 test always runs. */
        if (D_8028FBD8.unk02 != 0) {
            D_8028FBD8.unk02 = D_8028FBD8.unk02 - 1;
            if (D_8028FBD8.unk02 == 0) {
                func_80178134(0x13, &D_802902D8.unk034, 100, 0x80);
                if (D_8028FBD8.unk22 < 0xF) { D_8028FBD8.unk22 = D_8028FBD8.unk22 + 4; }
                D_802902D8.unk02C->unk058.x = D_802902D8.unk02C->unk058.y =
                    D_802902D8.unk02C->unk058.z = 0.0f;
                D_802902D8.unk02C->unk058.y = (f32)(D_8028FBD8.unk22 + 8);
            }
        }
        /* the same statement ends case 40; jump2 cross-jumps the two copies and
         * keeps case 40's (0x80170238), so no goto is needed */
        if (D_801FAA90[D_80202218].unk038 != 0 && D_801EC740 == 1) {
            func_801764A8();
        }
        break;
    case 44:    /* 0x8016F02C */
        if ((f32)D_8028FBD8.unk12 <= D_801EEC04) {
            D_8029F398[D_8028FBD8.unk12].x = D_8029020C->unk03C.x - D_802902D8.unk034.x;
            D_8029F398[D_8028FBD8.unk12].y = D_8029020C->unk03C.y - D_802902D8.unk034.y;
            D_8029F398[D_8028FBD8.unk12].z = D_8029020C->unk03C.z - D_802902D8.unk034.z;
            /* ODDITY: element [unk12 + 1] spelled `(&a[unk12])[1]`; the plain index
             * is not measured. */
            (&D_8029F398[D_8028FBD8.unk12])[1].x = D_8029020C->unk03C.x - D_802902D8.unk034.x;
            (&D_8029F398[D_8028FBD8.unk12])[1].y = D_8029020C->unk03C.y - D_802902D8.unk034.y;
            (&D_8029F398[D_8028FBD8.unk12])[1].z = D_8029020C->unk03C.z - D_802902D8.unk034.z;
            pick = D_8028FBD8.unk12;
        } else if (D_8029020C != NULL) {
            D_8029020C->unk164 = 0;
            D_8029020C->unk060.x = D_8029020C->unk060.y = D_8029020C->unk060.z = 0.0f;
            pick = (s32)((D_801EEC04 + D_801EEC04) - (f32)D_8028FBD8.unk12 + 1.0f);
            if (pick >= 0) {
                /* ODDITY: `(&a[pick])->x`.  0x8016F1BC: `la $v1` sits between the
                 * first shift and the rest of pick*12, and the three members are
                 * 0/4/8 off the sum.  As an lvalue the base is put in a register
                 * before the index is scaled; `p = &D_8029F398[pick]` scales first
                 * and sched1's LUID tie-break then emits the `la` last.  Plain
                 * `D_8029F398[pick].x` is not measured. */
                D_8029020C->unk03C.x = (&D_8029F398[pick])->x + D_802902D8.unk034.x;
                D_8029020C->unk03C.y = (&D_8029F398[pick])->y + D_802902D8.unk034.y;
                D_8029020C->unk03C.z = (&D_8029F398[pick])->z + D_802902D8.unk034.z;
                D_8029020C->unk0F8 = D_8029020C->unk03C;
            }
        }
        /* ODDITY: `pick` IS READ UNASSIGNED on one path (accepted for now by the
         * owner's ruling of 2026-11-26).  When the first test above fails and
         * D_8029020C is NULL neither arm runs and nothing has assigned pick.  The
         * ROM does exactly that: 0x8016F050 `bc1f 0x8016F16C`, 0x8016F16C..74
         * `lw $a2,D_8029020C; beqz $a2,0x8016F228`, and 0x8016F228 is
         * `bltz $s6,0x8016F360`, the loop's entry test on pick's register.  $s6
         * is written at 0x8016F160 (first arm) and 0x8016F1B4 (second arm) and
         * nowhere else outside case 1; on this path it still holds whatever the
         * caller left in it.  An initialisation of either kind (`pick = -1` ahead
         * of the tests, or an else arm) puts an instruction where the ROM has
         * none.
         * No `if (pick >= 0)` around the loop either: 0x8016F1B8 branches to the
         * entry test at 0x8016F228 instead of past it, which thread_jumps would
         * have done had `i = 0` not stood between the label and the test. */
        for (i = 0; i <= pick; i++) {
            if (i < pick) {
                /* 0x8016F258..278: the entry copy of the test runs `mov.s $f0,$f22`
                 * and the body's division uses the test's own $f0/$f2 on both
                 * paths.  That is cse_around_loop, which needs the quotient to be
                 * the first thing in a loop whose test is at the bottom. */
                for (j = 0; (f32)j < D_801EEC00; j++) {
                    u = (f32)j / D_801EEC00;
                    func_80149398(&sp28, &D_8029F398[i], u,
                                  &D_8029F398[i + 1], 1.0f - u);
                    /* ODDITY: pointer temporary, as in case 34.  ROM 0x8016F29C..2C0
                     * reads all three player coords ABSOLUTELY inside this loop.  A
                     * pointer temporary does that in a loop WITH a call: cse1 folds
                     * vp->y/vp->z to constant addresses, and loop.c's single-use
                     * replacement (loops with calls only) folds the one remaining use
                     * of vp into vp->x.  Direct members would hoist the anchor and
                     * read 0/4/8 off it. */
                    { Vec3 *vp = &D_802902D8.unk034;
                      sp28.x = sp28.x + vp->x;
                      sp28.y = sp28.y + vp->y;
                      sp28.z = sp28.z + vp->z; }
                    func_80177888(&sp28);
                }
            } else {
                /* ODDITY: pointer local.  ROM 0x8016F308 walks the element address
                 * in $s3 (+0xC); indexing in place is not re-measured against the
                 * current source. */
                ve = &D_8029F398[i];
                { Vec3 *vp = &D_802902D8.unk034;
                  sp28.x = ve->x + vp->x;
                  sp28.y = ve->y + vp->y;
                  sp28.z = ve->z + vp->z; }
                func_80177888(&sp28);
            }
        }
        /* 0x8016F368/374 go to 0x8016F79C, the first of the two closing tests,
         * not to the tail: everything up to there is inside this `if`. */
        if (D_8029020C != NULL && D_8029020C->unk000 != 0) {
            /* 0x8016F3F0: every access refolds `lui 0x802A; addu $at,$at,$s0` with the
             * 0x80299700 base in the %lo, so $s0 is the byte INDEX, not a pointer --
             * the C indexes the array directly rather than walking a pointer. And
             * 0x8016F408 recomputes unk030 + 10.0 AFTER the call, so it is not a
             * named temp. */
            for (i = 0; i < D_801F0198; i++) {
                if (D_802901FC == 0 && D_802996E8[i].unk022 == 1 &&
                    D_802996E8[i].unk030 <= D_801EEC14) {
                    if (func_80148EBC(&D_802996E8[i].unk034, &D_8029020C->unk03C) <
                        (D_802996E8[i].unk030 + 1.0e1f) *
                        (D_802996E8[i].unk030 + 1.0e1f)) {
                        D_802996E8[i].unk022 = 10;
                        D_802996E8[i].unk27C = D_802996E8[i].unk27C | 0x400;
                        D_8029020C->unk164 = 0;
                        if (D_801EEC04 >= (f32)D_8028FBD8.unk12) {
                            D_801EEC04 = (f32)D_8028FBD8.unk12;
                        }
                        D_802901FC = 1;
                    }
                }
                if ((D_802996E8[i].unk27C & 0x400) != 0) {
                    ta = (f32)D_8028FBD8.unk12 / (D_801EEC04 + D_801EEC04);
                    func_80149398(&D_802996E8[i].unk034, &D_8029020C->unk03C, ta,
                                  &D_802996E8[i].unk034, 1.0f - ta);
                }
            }
            for (on = D_802993A0.next; on != &D_802993A0; on = on->next) {
                for (in = on->first; in != (INode *)&on->inner; in = in->next) {
                    /* 0x8016F544/550 go to the `== 10` test at 0x8016F5C8, so that
                     * test is not inside this one. */
                    if (D_802901FC == 0 && in->unk0D != 0 && in->unk0F != 10) {
                        if (func_80148EBC(&in->pos, &D_8029020C->unk03C) <
                            256.0f) {
                            in->unk0F = 10;
                            if (D_801EEC04 >= (f32)D_8028FBD8.unk12) {
                                D_801EEC04 = (f32)D_8028FBD8.unk12;
                            }
                            D_802901FC = 1;
                        }
                    }
                    if (in->unk0F == 10) {
                        tb = (f32)D_8028FBD8.unk12 / (D_801EEC04 + D_801EEC04);
                        func_80149398(&in->pos, &D_8029020C->unk03C, tb, &in->pos,
                                      1.0f - tb);
                        on->centre.x = on->centre.y = on->centre.z = 0.0f;
                        for (q = on->first; q != (INode *)&on->inner; q = q->next) {
                            on->centre.x = on->centre.x + q->pos.x;
                            on->centre.y = on->centre.y + q->pos.y;
                            on->centre.z = on->centre.z + q->pos.z;
                        }
                        on->centre.x = on->centre.x * (1.0f / (f32)on->count);
                        on->centre.y = on->centre.y * (1.0f / (f32)on->count);
                        on->centre.z = on->centre.z * (1.0f / (f32)on->count);
                        for (q = on->first; q != (INode *)&on->inner; q = q->next) {
                            tc = func_80148E48(&on->centre, &q->pos);
                            if (on->radius < tc) { on->radius = tc; }
                        }
                        on->radius = on->radius + 3.0e1f;
                    }
                }
            }
            if (D_802901FC == 0 && D_8029020C->unk0E0 != NULL &&
                D_8029020C->unk0E0->unk18A != 0) {
                D_8029020C->unk164 = 0;
                D_8029020C->unk060.x = D_8029020C->unk060.y = D_8029020C->unk060.z = 0.0f;
                if (D_801EEC04 >= (f32)D_8028FBD8.unk12) { D_801EEC04 = (f32)D_8028FBD8.unk12; }
                D_802901FC = 1;
            }
        }
        if (D_801EEC04 + D_801EEC04 + 1.0f <= (f32)D_8028FBD8.unk12) {
            for (i = 0; i < D_801F0198; i++) {
                if ((D_802996E8[i].unk27C & 0x400) != 0) {
                    func_80195D50(&D_802996E8[i]);
                    func_8018DF4C();
                    func_80178134(0x6F, &D_802902D8.unk034, 100, 0xA0);
                    D_802902D8.unk0BC.x = (f32)(D_802902D8.unk0BC.x * 1.4);
                    D_802902D8.unk0BC.y = (f32)(D_802902D8.unk0BC.y * 1.4);
                    D_802902D8.unk0BC.z = (f32)(D_802902D8.unk0BC.z * 1.4);
                }
            }
        }
        if (D_801EEC04 + D_801EEC04 + 2.0f <= (f32)D_8028FBD8.unk12) {
            ac = D_8029020C;
            D_8029020C = NULL;
            ac->unk02C = 1;
            func_80167604(0x25);
        }
        break;
    case 37:    /* 0x8016F908 */
        if (func_801A2944(35.0f, &D_802902D8) != 0 && func_80147000(0x32) < 5) {
            func_80178134(0xDA, &D_802902D8.unk034, 0x64, 0x76);
        }
        if (D_802902D8.unk0D8->unk188 != 0 && D_802902D8.unk0D8->unk189 == 0) {
            D_802902D8.unk058.x = D_802902D8.unk058.x * 0.25;
            D_802902D8.unk058.z = D_802902D8.unk058.z * 0.25;
        }
        break;
    case 38:    /* 0x8016F9B8 */
        D_802902D8.unk070 = 0.9f;
        if (D_802902D8.unk0D8->unk188 == 0) {
            if (D_802902D8.unk0DC->unk04 != 8) { break; }
            if (D_802902D8.unk0D8->unk000 == NULL) { break; }
            if (!(0.0f < D_802902D8.unk0D8->unk000->unk04)) { break; }
        }
        if (D_802902D8.unk0DC->unk10 != -1) { break; }
        if (D_802902D8.unk0DC->unk02 != 7) { break; }
        if (!((f32)(D_802902D8.unk0DC->unk48[7].unk00 + 5) <
              D_802902D8.unk0DC->unk4C)) { break; }
        func_80178134(0xDA, &D_802902D8.unk034, 0x64, 0x76);
        func_80133998(&D_802902D8, 8, 0, 1, 0.0f);
        break;
    case 39:    /* 0x8016FA98 */
        D_802902D8.unk070 = 0.9f;
        if (D_8028FBD8.unk22 != 0) { D_8028FBD8.unk22 = D_8028FBD8.unk22 + 1; }
        if (D_802902D8.unk0D8->unk188 != 0) {
            if (D_802902D8.unk0D8->unk189 == 0) {
                D_802902D8.unk058.x = D_802902D8.unk058.x * 0.25;
                D_802902D8.unk058.z = D_802902D8.unk058.z * 0.25;
            }
            if (func_801A2944(5.0f, &D_802902D8) != 0) {
                func_80178134(0xDA, &D_802902D8.unk034, 0x32, 0x76);
                D_802902D8.unk058.y = 3.0f;
                func_80160610(&D_802902D8, 4.0f, D_802902D8.unk0D0->unk0C);
                D_8028FBD8.unk22 = 1;
            }
        }
        if (D_802902D8.unk0DC->unk04 != 0) {
            func_80133998(&D_802902D8, 0xF, 0, 0, -D_802902D8.unk0DC->unk0C);
        }
        break;
    case 40:    /* 0x8016FBC0 */
        /* The quaternion is the stack variable case 42 also uses: the ROM has it
         * at $sp+0x48 in both (0x8016FC64 `addiu $s1,$sp,0x48`), with case 42's
         * second one at $sp+0x58.  Slots follow declaration order. */
        /* No pointer local shared by this call and the test at 0x8016FFD8: the
         * ROM has unkDC in $a1 here and in $a0 there, and one variable is one
         * register (as one `cx` it conflicted with $v0..$a3 across both uses and
         * went to $t0).  Written in place at both, as case 41 writes the same
         * record; a local at either site alone is byte-identical. */
        /* ODDITY: raw-offset casts.  The first argument is
         * unkC8->unkC8->(+0xC)->(+0x34), two pointer members whose structs are not
         * declared. */
        func_80145298(*(void **)((u8 *)*(void **)((u8 *)D_80290000.unkC8->unkC8 +
                                                  0xC) + 0x34),
                      D_80290000.unkC8->unkDC->unk4C,
                      D_80290000.unkC8->unkDC->unk48[D_80290000.unkC8->unkDC->unk02].unk00,
                      D_80290000.unkC8->unkDC->unk48[D_80290000.unkC8->unkDC->unk02].unk02,
                      D_80290000.unkC8->unkDC->unk0C);
        sp28.x = 0.0f;
        sp28.y = 9.0f;
        sp28.z = sqrtf(D_80290000.unkC8->unk58 * D_80290000.unkC8->unk58 +
                       D_80290000.unkC8->unk60 * D_80290000.unkC8->unk60) - 8.0f;
        func_801489F0(&q48, &D_802902D8.unk09C);
        func_801499EC(&D_802900CC, &sp28, &q48);
        /* ODDITY: raw-offset cast.  0x8016FCB4..0x8016FCE4: three lw/sw off
         * (rig + D_802900D8*0x24 + 0x58), i.e. a Vec3 copied out of a 0x24-stride
         * record array based at rig+0x58 -- not a zero-fill.  Spelled as a cast
         * because Rig has no such array member yet. */
        D_802902D8.unk034 = *(Vec3 *)((u8 *)D_80290000.unkC8->unkD8 +
                                      D_802900D8 * 0x24 + 0x58);
        func_801499A0(&sp28, &D_802900CC, &D_80290000.unkC8->unk9C);
        D_802902D8.unk034.x = D_802902D8.unk034.x + sp28.x;
        D_802902D8.unk034.y = D_802902D8.unk034.y + sp28.y;
        D_802902D8.unk034.z = D_802902D8.unk034.z + sp28.z;
        D_80290000.unkC8->unk88 = D_802902D8.unk088;
        D_802902D8.unk088 = D_802902D8.unk07C = D_80290000.unkC8->unk7C;
        /* ODDITY: two gotos into the arms of an if/else, with `+ 0.0f`.  This is
         * a clamp expanded by hand:
         *   v_40 = MIN(MAX(unk004 / 24.0f, 0.0f), D_801EF44C - D_801EF448) + D_801EF448;
         * is measured byte-identical (reports/2026-11-26d) and replaces the
         * block, t_40 and df. */
        t_40 = D_801FAA90[D_80202218].unk004 / 24.0f;
        df = D_801EF44C - D_801EF448;
        if (t_40 > 0.0f) {
            if (t_40 < df) { goto L40_ramp; }
            goto L40_full;
        }
        if (df > 0.0f) {
        L40_ramp:
            v_40 = D_801FAA90[D_80202218].unk004 / 24.0f;
            if (v_40 > 0.0f) { v_40 = D_801EF448 + v_40; } else { v_40 = D_801EF448 + 0.0f; }
        } else {
        L40_full:
            v_40 = (D_801EF44C - D_801EF448) + D_801EF448;
        }
        D_801EF444 = v_40;
        if (D_80290000.unkC8->unkDC->unk02 == 0xF) {
            /* 0x8016FEB0..0x8016FEFC: the flag is the ENT's unk28, not the Scene's,
             * and it is cleared around the call and set again after it. */
            /* ODDITY: raw-offset cast, here and at the last call of the case:
             * +0xB8 off unk48 is Seg[15].unk04 (15 * 0xC + 4), and this arm is
             * the `unk02 == 0xF` one. */
            D_80290000.unkC8->unkDC->unk0C =
                (f32)(*(f32 *)((u8 *)D_80290000.unkC8->unkDC->unk48 + 0xB8) * v_40);
            D_80290000.unkC8->unk28 = D_80290000.unkC8->unk28 & ~0x1000000;
            func_8016049C((Scene *)D_80290000.unkC8, D_80290000.unkC8->unkD0[1],
                          (f32)(D_80290000.unkC8->unkD0[3] * v_40));
            D_80290000.unkC8->unk28 = D_80290000.unkC8->unk28 | 0x1000000;
        } else {
            D_802902D8.flags &= ~8;
            /* ODDITY: locals holding a literal.  `lim` (the function-wide float)
             * holds 131.0f for two uses and `k` 13.0f for two calls; k is what
             * gives lim its conflict with $f20.  Neither has been excluded as a
             * plain literal at each site. */
            lim = 131.0f;
            if (lim <= D_80290000.unkC8->unkDC->unk4C &&
                D_80290000.unkC8->unkDC->unk4C <= 172.0f) {
                sp28.x = D_80290000.unkC8->unkD8->unk07C.x - D_80290000.unkC8->unk34.x;
                sp28.y = D_80290000.unkC8->unkD8->unk07C.y - D_80290000.unkC8->unk34.y;
                sp28.z = D_80290000.unkC8->unkD8->unk07C.z - D_80290000.unkC8->unk34.z;
                func_80149568(&sp28);
                k = 13.0f;
                func_80148CC8(&sp38, &D_80290000.unkC8->unk34, &sp28, k);
                func_80148CC8(&sp28, &D_80290000.unkC8->unkD8->unk07C, &sp28, k);
                if (D_80290000.unkC8->unkDC->unk4C <
                    D_80290000.unkC8->unkDC->unk48[D_80290000.unkC8->unkDC->unk02].unk04 + lim) {
                    if (D_801EEBD4 != NULL) {
                        /* ODDITY: first word of the `void *` object read through a cast */
                        if (*(s32 *)D_801EEBD4 != 0) {
                            func_801BB064(D_801EEBD4);
                        }
                    } else {
                        D_801EEBD4 = func_8013FCDC(0x578, 1, "Blur");
                    }
                    func_801BAF8C(D_801EEBD4);
                    func_801BA644(D_801EEBD4, &sp28, &sp38, 0xFF, 0, 0x1E, 0x1E);
                }
                func_801BA700(D_801EEBD4, &sp28, &sp38);
            }
            for (i = 0; i < D_801F0198; i++) {
                /* ODDITY: an Ent pointer compared with a Rec address, and passed as
                 * a Scene * elsewhere in this case: see the types. */
                if (D_802996E8[i].unk022 == 1 &&
                    &D_802996E8[i] != (Rec *)D_80290000.unkC8) {
                    if (func_80148E48(&D_802996E8[i].unk034,
                                      &D_80290000.unkC8->unkD8->unk07C) <=
                        D_802996E8[i].unk030 +
                            D_80290000.unkC8->unkD8->unk094 + 5.0f) {
                        func_80195D50(&D_802996E8[i]);
                    }
                }
            }
        }
        D_801ED3E0.unk0C = D_802902D8.unk07C;
        func_80148C3C(&q48, &D_801ED3E0);
        func_801488C0(&D_802902D8.unk09C, &q48, &D_802902D8.unk09C);
        /* unk036 (ROM 0x801701C0 lbu +0x36), not unk03A. */
        if (D_801FAA90[D_80202218].unk036 != 0 &&
            D_80290000.unkC8->unkD8->unk188 != 0) {
            func_80133998((Scene *)D_80290000.unkC8, 0, 0, 0, 0.0f);
            func_80133998((Scene *)D_80290000.unkC8, 0xF, 1, 1,
                          *(f32 *)((u8 *)D_80290000.unkC8->unkDC->unk48 + 0xB8) *
                              D_801EF444);
        }
        if (D_801FAA90[D_80202218].unk038 != 0 && D_801EC740 == 1) {
            func_801764A8();
        }
        break;
    case 41:    /* 0x80170288 */
        func_8017753C();
        if (D_802902D8.unk0DC->unk02 == 0xD || D_802902D8.unk0DC->unk02 == 0x17) {
            D_802902D8.unk058.x = D_802902D8.unk058.y = D_802902D8.unk058.z = 0.0f;
            /* indexed in place and with unk4C on the left: 0x801702EC adds
             * index*12 + base (a pointer local gives base + index) and 0x80170314
             * loads unk4C ahead of the int->double conversions */
            if (D_802902D8.unk0DC->unk4C >
                D_802902D8.unk0DC->unk48[D_802902D8.unk0DC->unk02].unk00 +
                    (D_802902D8.unk0DC->unk48[D_802902D8.unk0DC->unk02].unk02 -
                     D_802902D8.unk0DC->unk48[D_802902D8.unk0DC->unk02].unk00) * 0.6) {
                func_80133998(&D_802902D8, 0x2A, 1, 1, 0.0f);
                D_802902D8.unk0D4->unk04 = 0;
            }
        }
        break;
    case 42:    /* 0x8017035C */
        /* ODDITY: a macro inside the function body, wrapping a pointer temporary.
         * sp28 = o->unk0B4 - player position: in the object loop the ROM hoists
         * the ADDRESS of .x ($a3, `lwc1 0($a3)`) and the VALUES of .y/.z
         * ($f4/$f6), which only the pointer spelling gives.  It is written out at
         * every site of the loop: the ROM's single copies at 0x801709E4 /
         * 0x80170D4C / 0x80170D98 are what cross-jumping leaves of thirteen.
         * Whether the original had a macro, an inline or thirteen written-out
         * blocks the ROM cannot say. */
    #define VSUB42(o) { Vec3 *vp = &D_802902D8.unk034; \
          sp28.x = (o)->unk0B4.x - vp->x; \
          sp28.y = (o)->unk0B4.y - vp->y; \
          sp28.z = (o)->unk0B4.z - vp->z; }
        sp28.x = (-12.0f);
        sp28.z = 0.0f;
        func_801490AC(&sp28, &sp28, D_8028F95C);
        for (i = 0; i < 2; i++) {
            if (D_80290140[i] != NULL) {
                func_80149374(&D_80290140[i]->unk0C, &D_802902D8.unk034, &sp28);
                D_80290140[i]->unk0C.y = D_802902D8.unk034.y + 20.0f;
            }
        }
        /* ODDITY: range test as an unsigned subtraction, as in case 2. */
        if ((u16)(D_802902D8.unk0DC->unk02 - 0x30) < 2) {
            for (i = 0; i < 2; i++) {
                pp = D_80290140[i];
                if (pp != NULL) {
                    /* ODDITY: `dd` is assigned inside the expression and never read
                     * again; without the assignment is not measured. */
                    sva = pp->unk2E +
                         (s16)(((1 - i) * 0x28 - (dd = pp->unk18 - 0x30)) / 2);
                    pp->unk2E = sva;
                    pp->unk2C = sva;
                    pp->unk1A = sva;
                    pp->unk18 = sva;
                }
            }
            if (D_8029013C == 0 && D_8029F468 != 0) {
                /* ODDITY: a literal in a local, two pointer locals for one
                 * pointer, and an expression evaluated twice.  1.0 is in the
                 * variable that is $f20 everywhere in this case (`mov.s $f12,$f20`
                 * at both calls); 16.0f is a literal, shared by cse1 in a set-once
                 * temporary, which is why sched1 puts its load last before the
                 * first jal (0x8017049C).  The test and the else arm are one
                 * expression written twice (two calls in the ROM), which is what
                 * MAX(0, x) expands to; the macro spelling is not measured. */
                v = 1.0f;
                p1 = D_80290140[1];
                wa = (f32)D_80290140[1]->unk18 +
                    func_80149724(v, (f32)D_802004E0, 0) * 16.0f;
                p0 = p1;
                if (wa < 0.0f) {
                    sv = 0;
                } else {
                    sv = (s16)(s32)((f32)D_80290140[1]->unk18 +
                         func_80149724(v, (f32)D_802004E0, 0) * 16.0f);
                }
                p0->unk18 = sv;
                p1->unk1A = sv;
            }
            if (func_801A2944(776.0f, &D_802902D8) != 0) {
                func_80178134((s16)(0xB2 - D_8029013C), &D_802902D8.unk034, 100, 0x80);
            }
            if (D_802902D8.unk0D4->unk06 == 2 || D_802902D8.unk0D4->unk06 == 0x20) {
                D_802902D8.unk058.y = (f32)(D_802902D8.unk058.y * 0.5);
            }
            /* 0x801705BC..0x8017064C: .L80170650 is reached two ways -- either the
             * first conjunction holds, or (at .L8017060C) D_8029013C == 1 with
             * Pad190.unk01F == 0. The second arm was missing entirely. */
            if ((D_8029013C == 0 && D_801FAA90[D_80202218].unk01B == 0 &&
                 D_8029F486 != 2) ||
                (D_8029013C == 1 && D_801FAA90[D_80202218].unk01F == 0)) {
                if (D_802902D8.unk0DC->unk02 == 0x31) {
                    D_802902D8.unk0DC->unk08 = 0;
                    func_80133998(&D_802902D8, 0x32, 0, 1, 1.0f);
                    func_80133998(&D_802902D8, 0x2A, 1, 1, 0.0f);
                }
            }
            if (D_8029013C == 1) {
                v2 = 1.0e7f;
                for (on = D_802993A0.next; on != &D_802993A0; on = on->next) {
                    for (in = on->first; in != (INode *)&on->inner; in = in->next) {
                        if (in->unk0D != 0 && in->unk0E != 2) {
                            v = func_80148E48(&in->pos, &D_802902D8.unk034);
                            if (v < v2) {
                                sp28 = in->pos;
                                v2 = v;
                            }
                        }
                    }
                }
                for (i = 0; i < D_801F0198; i++) {
                    if ((D_802996E8[i].unk27C & 0x40) != 0 &&
                        (D_802996E8[i].unk27C & 0x80) == 0) {
                        v = func_80148E48(&D_802996E8[i].unk034,
                                          &D_802902D8.unk034);
                        if (v < v2) {
                            sp28 = D_802996E8[i].unk034;
                            v2 = v;
                        }
                    }
                }
                if (v2 < 1.0e7f) {
                    sp28.x = sp28.x - D_802902D8.unk034.x;
                    sp28.y = sp28.y - D_802902D8.unk034.y;
                    sp28.z = sp28.z - D_802902D8.unk034.z;
                } else {
                    sp28.x = (f32)(func_80147000(20000) - 10000);
                    sp28.y = (f32)(func_80147000(20000) - 10000);
                    sp28.z = (f32)(func_80147000(20000) - 10000);
                }
            } else if (D_801EFCFC < 2) {
                sp28.x = D_8029F978.unk034.x - D_802902D8.unk034.x;
                sp28.y = D_8029F978.unk034.y - D_802902D8.unk034.y;
                sp28.z = D_8029F978.unk034.z - D_802902D8.unk034.z;
                /* ODDITY: D_8029F46C is a `void *` read at +0x20 through a cast, and
                 * one of the nine separately declared names at 0x8029F468.. */
                if ((D_80297BEC & 0x80) == 0 &&
                    D_801FAA90[D_80202218].unk03B != 0 &&
                    D_8029F5C4.unk00 <= 0.9 &&
                    (D_8029F46C == NULL ||
                     *(s16 *)((u8 *)D_8029F46C + 0x20) == 0x1C ||
                     *(s16 *)((u8 *)D_8029F46C + 0x20) == 0x1E)) {
                    /* ODDITY: pointer local.  0x801709B0..D0: lh / sw E4 / lh again /
                     * sh 12E / sw E8.  The second read stays below the first store
                     * only if sched sees a dependence, i.e. the read is a plain
                     * pointer dereference (an array-element read is moved above a
                     * scalar store).  The -1 store is last in the source; sched1
                     * ranks the second sw higher (it waits on its load) and keeps it
                     * next to the jal. */
                    hs = &D_801F1A98[D_8029F487];
                    D_802901E4 = *hs;
                    D_802901E8 = *hs;
                    D_8029012E = -1;
                    func_80167604(0x20);
                    break;
                }
            } else {
                /* 0x80170A24..0x80170DD4.  An if / else-if chain on
                 * D_801E7530[0].unk01, the subtraction written out in every arm:
                 *  - the `else` label after `unk018 == 6 && unk01 == 1` has two uses,
                 *    so cse1 starts a new block at 0x80170BC0: unk01 and ob->unk018
                 *    are re-read there, and the two 6s stay separate constants;
                 *  - `unk01 >= 2 && unk01 <= 3` is a range test on the s8 itself
                 *    (fold's range_test): QImode load `lbu $a0`, `addiu -2 / sltiu`,
                 *    and `unk01 == 6` then sign-extends $a0 (sll/sra 24);
                 *  - the two leading tests are separate ifs: each body then follows
                 *    its own conditional jump, loop.c moves both out of the loop
                 *    (absolute loads) and jump2 merges them at 0x801709E4;
                 *  - D_801EAA44[D_801EAB24].unk04 is the SaveSlot member: expand
                 *    gives (mem (plus sym+4 reg)) with no address insn to hoist, so
                 *    only the `lh D_801EAB24` leaves the loop ($t4);
                 *  - the slot word is the shift operand itself, not a local: it is
                 *    loaded after the shift count is computed, which is the order
                 *    sched1 needs for 0x80170AE4..B00. */
                for (ob = D_802904D4.next; ob != &D_802904D4; ob = ob->next) {
                    if (D_801EFD00 == 8 && ob->unk018 == 0xC) {
                        VSUB42(ob);
                        break;
                    }
                    if (D_801EFD00 == ob->unk018 + 0x24) {
                        VSUB42(ob);
                        break;
                    }
                    if (D_801E7530[0].unk01 == 8) {
                        if (ob->unk018 != 0) { VSUB42(ob); }
                    } else if (D_801E7530[0].unk01 == 0x2A) {
                        if (D_801EFD00 >= 1 && D_801EFD00 <= 6 && ob->unk018 == 0xD) {
                            VSUB42(ob);
                            break;
                        }
                        if (((D_801EAA44[D_801EAB24].unk04 >>
                              ((D_801E7530[0].unk03 - 1) * 5)) & 1) == 0) {
                            if (ob->unk018 == 0x10) { VSUB42(ob); }
                        } else if (((D_801EAA44[D_801EAB24].unk04 >>
                                     ((D_801E7530[0].unk03 - 1) * 5 + 1)) & 1) == 0) {
                            if (ob->unk018 == 0x11) { VSUB42(ob); }
                        } else if (((D_801EAA44[D_801EAB24].unk04 >>
                                     ((D_801E7530[0].unk03 - 1) * 5 + 2)) & 1) == 0) {
                            if (ob->unk018 == 0x12) { VSUB42(ob); }
                        } else if (((D_801EAA44[D_801EAB24].unk04 >>
                                     ((D_801E7530[0].unk03 - 1) * 5 + 3)) & 1) == 0) {
                            if (ob->unk018 == 0x13) { VSUB42(ob); }
                        } else if (ob->unk018 == 0x14) {
                            VSUB42(ob);
                        }
                    } else if (ob->unk018 == 6 && D_801E7530[0].unk01 == 1) {
                        VSUB42(ob);
                    } else if (D_801E7530[0].unk01 >= 2 && D_801E7530[0].unk01 <= 3) {
                        if (ob->unk018 == 8 &&
                            (D_801E7530[0].unk07 != 0 ||
                             (D_801E7530[0].unk08 == 0 &&
                              D_8028FBD8.unk12 % 0x3C > 0x1D))) {
                            VSUB42(ob);
                            break;
                        }
                        if (ob->unk018 == 7 &&
                            (D_801E7530[0].unk08 != 0 ||
                             (D_801E7530[0].unk07 == 0 &&
                              D_8028FBD8.unk12 % 0x3C < 0x1E))) {
                            VSUB42(ob);
                            break;
                        }
                    } else if (D_801E7530[0].unk01 >= 4 && D_801E7530[0].unk01 <= 5) {
                        if (ob->unk018 == 10 &&
                            (D_801E7530[0].unk09 != 0 ||
                             (D_801E7530[0].unk0A == 0 &&
                              D_8028FBD8.unk12 % 0x3C > 0x1D))) {
                            VSUB42(ob);
                            break;
                        }
                        if (ob->unk018 == 9 &&
                            (D_801E7530[0].unk0A != 0 ||
                             (D_801E7530[0].unk09 == 0 &&
                              D_8028FBD8.unk12 % 0x3C < 0x1E))) {
                            VSUB42(ob);
                            break;
                        }
                    } else if (ob->unk018 == 0xB && D_801E7530[0].unk01 == 6) {
                        VSUB42(ob);
                    }
                }
            }
            w = sqrtf(sp28.x * sp28.x + sp28.z * sp28.z);
            if (D_802902D8.unk0DC->unk02 == 0x31) {
                if ((D_8029013C == 1 && D_801FAA90[D_80202218].unk01F != 0) ||
                    ((D_801FAA90[D_80202218].unk01B != 0 || D_8029F486 == 2) &&
                     D_8029013C == 0)) {
                    vq = 3.0e2f / sqrtf(sp28.x * sp28.x + sp28.y * sp28.y +
                                           sp28.z * sp28.z);
                    /* ODDITY: pointer local and a hand-expanded clamp.  ROM
                     * 0x80170F04..F60: unk0DC is loaded ONCE into $v0 before the tests
                     * and all three arms store through it (xp); the tests are vq<0.2,
                     * vq<3.0, then vq<0.2 again reached by fall-through, with the
                     * vq-store in the bc1fl slot and the arms laid out 0.2f then 3.0f
                     * (pool order 0.2f at 0x80108178 before 3.0f).  Three tests with a
                     * redundant one is the MIN(MAX()) shape; that spelling is not
                     * measured here. */
                    xp = D_802902D8.unk0DC;
                    if (vq < 0.2 || vq < 3.0) {
                        if (vq < 0.2) {
                            xp->unk0C = 0.2f;
                        } else {
                            xp->unk0C = vq;
                        }
                    } else {
                        xp->unk0C = 3.0f;
                    }
                } else {
                    /* ODDITY: raw-offset cast; +0x250 off unk48 is Seg[49].unk04
                     * (49 * 0xC + 4), and this arm is the `unk02 == 0x31` one. */
                    vf = *(f32 *)((u8 *)D_802902D8.unk0DC->unk48 + 0x250);
                    if (vf < D_802902D8.unk0DC->unk0C) { vf = D_802902D8.unk0DC->unk0C; }
                    D_802902D8.unk0DC->unk0C = vf;
                }
            }
            /* 0x80170FA0 puts the div.s/func_80147460 block FIRST and the constant
             * quaternion build second (0x80170FF4), so the test is `w != 0`. */
            if (w != 0.0f) {
                /* chained assignment: ROM stores unk088 (0x80170FC0) BEFORE unk07C
                 * (0x80170FC8) and then sp38.y -- right-to-left evaluation of one chain,
                 * not `unk07C = f(); unk088 = unk07C; sp38.y = unk07C;`. */
                sp38.y = D_802902D8.unk07C = D_802902D8.unk088 =
                    func_80147460(sp28.x / w, sp28.z / w);
                sp38.x = -func_80147460(sp28.y, w);
                sp38.z = 0.0f;
                func_8015C350(&spD8, &sp38.x);
            } else {
                q48.unk00 = 1.0f;
                q48.unk08 = q48.unk04 = 0.0f;
                if (sp28.y > 0.0f) {
                    q48.unk0C = (-1.5707964f);
                } else {
                    q48.unk0C = 1.5707964f;
                }
                func_80148C3C(&spD8, &q48);
            }
        } else {
            /* 0x8017103C: the pointer is $v1 and the halved value $v0 here, $a1
             * and $v1 in the first loop above -- one pseudo cannot be in two hard
             * registers, so these are not that loop's variables. */
            for (i = 0; i < 2; i++) {
                pq = D_80290140[i];
                if (pq != NULL) {
                    svb = (s16)((u16)pq->unk2E >> 1);
                    pq->unk2E = svb;
                    pq->unk2C = svb;
                    pq->unk1A = svb;
                    pq->unk18 = svb;
                }
            }
            D_801ED3E0.unk0C = D_802902D8.unk07C;
            func_80148C3C(&spD8, &D_801ED3E0);
        }
        func_80147B10(&D_802902D8.unk09C, &spD8, 0.15f, &D_802902D8.unk09C);
        /* 0x801710C4 -- cases 6/16 and 26 are cross-jumped into this test */
        if (D_802902D8.unk0DC->unk04 == 0x33) {
            func_8017797C();
        }
        break;
    case 43:    /* 0x801710D4 */
        if ((D_801E7460 == 0 && D_802902D8.unk0DC->unk02 == 0x40 &&
             D_8029F5C4.unk04 > -0x10 && D_801FAA90[D_80202218].unk03B != 0) ||
            (D_8029F5C4.unk04 == 0 && D_801FAA90[D_80202218].unk01F != 0)) {
            func_801B3CA8();
            D_8028FBD8.unk12 = 0;
        }
        if (D_802902D8.unk0DC->unk08 != 0 &&
            (D_802902D8.unk0DC->unk02 == 0x40 || D_802902D8.unk0DC->unk02 == 0xE)) {
            if (D_8028FBD8.unk12 >= 0x3F ||
                !((D_801FAA90[D_80202218].unk004 == 0.0f ||
                   D_801FAA90[D_80202218].unk01F != 0 || D_8029F5C4.unk04 < -0x11) &&
                  (D_801E7460 == 0 || D_8028FBD8.unk12 < 0x1A))) {
                D_802902D8.unk0DC->unk08 = 0;
                if (D_801E7460 != 0) {
                    func_80133998(&D_802902D8, 3, 0, 1, 1.2f);
                } else {
                    if (D_802902D8.unk0DC->unk02 == 0x40) {
                        func_80133998(&D_802902D8, 0x41, 0, 0, 0.0f);
                    } else {
                        func_80133998(&D_802902D8, 0x10, 0, 0, (-0.66f));
                    }
                }
            }
        }
        if (D_802902D8.unk0DC->unk02 == 0x41 && D_801E7460 == 0) {
            func_80175388(&D_802902D8.unk0D8->unk074,
                          (f32)(D_8029F978.unk0D8->unk074 + 0.05));
        }
        if (D_802902D8.unk0DC->unk04 == 0x42 ||
            (D_802902D8.unk0DC->unk04 == 0x11 && D_802902D8.unk0DC->unk02 != 0xE)) {
            D_802902D8.unk0D4->unk04 = 3;
            D_8028FBD8.unk12 = 0;
        }
        if (func_801A2944(1289.0f, &D_802902D8) != 0) {
            func_80178134(0x94, &D_802902D8.unk034, 0x78,
                          (s16)(func_80147000(0x38) + 100));
        }
        if (func_801A2944(1293.0f, &D_802902D8) != 0) {
            func_80178134(0x95, &D_802902D8.unk034, 0x78,
                          (s16)(func_80147000(0x38) + 100));
        }
        if (D_802902D8.unk0DC->unk02 == 0x41 &&
            5.0f < D_801FAA90[D_80202218].unk004) {
            D_802902D8.unk0D4->unk04 = 3;
            D_8028FBD8.unk12 = 0;
        }
        break;
    case 10:   /* straight to the tail */
    case 12:   /* straight to the tail */
    case 13:   /* straight to the tail */
    case 15:   /* straight to the tail */
    default:
        break;
    }

    /* ---- shared tail: 0x80171480..0x80171924 ---- */
    if (D_8028FBD8.unk16 == 2) {
        /* ODDITY: local holding a literal, read at three sites.  The ROM keeps
         * 10.0 in $f20 across the three calls; a literal at each site reloads
         * it (measured in the workspace's history, not re-measured here). */
        t = 1.0e1f;
        sp28 = D_802902D8.unk034;
        /* The jitter goes through the function-wide float: 0x801714CC..D4 is
         * mtc1/cvt.s.w/div.s all into $f22, a callee-saved register the value
         * never needs (no call between its set and its use), as the head's
         * own jitter at 0x8016A14C.  Converted first, divided in place: with
         * `(f32)(..) / t` in one expression the conversion lands in $f0. */
        lim = (f32)(func_80147000(0x1E) - 0xF);
        lim = lim / t;
        sp28.x = sp28.x + lim;
        lim = (f32)(func_80147000(0x1E) - 0xF);
        lim = lim / t;
        sp28.y = sp28.y + lim;
        lim = (f32)(func_80147000(0x1E) - 0xF);
        lim = lim / t;
        sp28.z = sp28.z + lim;
        func_801B66D4(6, &sp28, &D_801ED3C4, 0, 0);
        D_802902D8.unk024 = D_802902D8.unk024 - 1;
        if (D_802902D8.unk024 == 0) {
            D_8028FBD8.unk16 = 0;
        }
    }
    /* ODDITY: `fp` is a lever standing in for a member access.  The ROM has
     * `la $t0,D_8029F468` + lw / sw 0($t0) for the read and the first write
     * and a folded `lui $at / sw -0xB98($at)` for the second (0x8017163C).
     * With D_8029F468 declared as the first member of a struct, plain
     * `.unk00` at all three sites is byte-identical
     * (reports/2026-11-26/fp_member_NOT_APPLIED.patch); that struct has to be
     * the real object at 0x8029F468.., which is not yet identified. */
    fp = &D_8029F468;
    if (*fp == 0) {
        if (D_8029F480 >= 0x13 && D_8029F978.unk0D8->unk18A != 0 &&
            /* pool doubles: -14.25 here (0x801081AC); -7.0 (0x801081B4) and
             * -15.0 (0x801081BC) below are two distinct doubles, so the ==
             * test reloads; 0.8 (0x801081D0) at the end */
            D_8029F978.unk0D8->unk18A != 8 && D_8029F978.unk068 < -14.25) {
            *fp = 0x1E;
            D_8029F486 = 2;
            func_801785E0(D_8029014C, 0x114, 0x64, &D_802902D8.unk034, 0x8C);
        }
        if (D_8029F480 >= 0x29) {
            /* After a label a member address is a single-use pseudo and
             * folds (0x8017163C `lui $at` / `sw -0xB98($at)`), so this
             * store is spelled without fp. */
            D_8029F468 = 0x1E;
            D_8029F486 = 2;
            func_801785E0(D_8029014C, 0x114, 0x64, &D_802902D8.unk034, 0x8C);
        }
    }
    if (D_802902D8.unk0D8->unk188 == 1 && D_8028FBF0 == 0 &&
        func_8015C4C8() == 0 && D_8029011E == 0) {
        if (D_802902D8.unk068 < -7.0) {
            if (D_802902D8.unk058.y == -15.0) {
                func_80133998(&D_802902D8, 0x50, 0, 0, 0.0f);
                func_80133998(&D_802902D8, 0x2A, 1, 1, 0.0f);
                D_8028FBD8.unk00 = 0x438;
            }
            sp28 = D_802902D8.unk034;
            sp28.y = sp28.y - 1.0e1f;
            if ((D_80290134 & 1) == 0) {
                func_801B7344(&sp28, 4, 0);
            }
        }
        /* ODDITY: a clamp expanded by hand, with a redundant re-test
         * (0x80171790..0x801717E8).  The ROM has three tests -- t<0 (bc1tl, 0),
         * t<128 (bc1fl, 0x80), t<0 again (bc1t, 0) -- then the conversion, with
         * 0.0 materialised once in $f4 at its first use.  That is what
         *   (s16)MIN(MAX(0.0f, -D_802902D8.unk068 * 15.0f), 128.0f)
         * expands to; written as the call's argument it is measured
         * byte-identical (reports/2026-11-26d) and replaces this block, `tt`
         * and `n`. */
        tt = -D_802902D8.unk068 * 15.0f;
        if (!(tt < 0.0f)) {
            if (tt < 128.0f) {
                if (!(tt < 0.0f)) {
                    n = (s16)tt;
                } else {
                    n = 0;
                }
            } else {
                n = 0x80;
            }
        } else {
            n = 0;
        }
        func_80178134(0x9A, &D_802902D8.unk034, n, 0x80);
    }
    if (D_8029F978.unk0D8->unk188 == 1 && D_8029F484 == 0 &&
        D_8029F978.unk0D8->unk000 != NULL && D_8029F978.unk0D8->unk000->unk74 != 5) {
        sp28 = D_8029F978.unk034;
        sp28.y = sp28.y - D_8029F978.unk0D8->unk070 * 0.8;
        if (D_8029F978.unk068 < (-1.0e1f)) {
            func_801B66D4(0, &sp28, &D_801ED3C4, 0, 0);
        }
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_80171924.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_801735E8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_80173CE8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_80173D28.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_80173F6C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_80174058.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_801743A8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_8017479C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_801748D0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_80174B58.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_80174D4C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_80175388.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_8017541C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_801754C0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_80175560.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_8017574C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_801758D0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_80175EC0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_801764A8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_801766C0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_80176758.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_80176AFC.s")

/* The `&&` is the ROM's own shape, not a stylistic choice: the "false" value
 * is materialised in the `beqz` delay slot, which is what short-circuit
 * evaluation of a boolean-valued expression produces.  The 0.0f comparand
 * comes from `mtc1 $zero` rather than from a pool literal, which is how cc1
 * spells the float constant zero. */
s32 func_80176C3C(void) {
    Sub *s = D_802902D8.unk0D8->unk178;

    return (s != NULL) && (s->unk70 != 0.0f);
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_80176C70.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_80176E9C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_8017723C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_80177390.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_8017753C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_80177888.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_80177910.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_8017797C.s")
