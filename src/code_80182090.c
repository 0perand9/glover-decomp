#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* The model an actor draws (Actor.unkC8, `struct ActSkel` in
 * include/structs.h) and the mesh node at +0xC of it, as far as this file
 * reads them. They were here under seven names, one or two per function
 * (PathNode, Geom, Mesh for the node; Holder, Holder, Holder,
 * Holder for the model); the members are the union, at the offsets those
 * had. */
typedef struct MeshInfo { s16 numPolys; } MeshInfo;

typedef struct Mesh {
    /* 0x00 */ u8 pad00[0x4];
    /* 0x04 */ char name[0x10];
    /* 0x14 */ MeshInfo *unk14;
    /* 0x18 */ u8 pad18[0x1A];
    /* 0x32 */ u16 unk32;   /* func_80186420 ops 0xB3: "|= 0x20" (lhu/ori/sh 0x32) */
    /* 0x34 */ struct Mesh *unk34;
    /* 0x38 */ struct Mesh *unk38;
    /* 0x3C */ struct Joint *unk3C;
} Mesh;

typedef struct ActSkel {
    /* 0x00 */ u8 pad00[0xC];
    /* 0x0C */ Mesh *unk0C;
    /* 0x10 */ u8 pad10[0x8];
    /* 0x18 */ void *unk18;
} Holder;

typedef struct ObjPlane { f32 unk00; f32 unk04; u8 pad08[0x6C]; u8 unk74; u8 pad75[3]; } PolyInfo;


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

typedef struct PlatPath {
    /* 0x00 */ PathPoint *points[20];
    /* 0x50 */ s16 unk50;
    /* 0x52 */ u8 pad52[2];
    /* 0x54 */ u8 unk54;
    /* 0x55 */ u8 numPoints;
    /* 0x56 */ u8 unk56;
    /* 0x57 */ u8 unk57;
    /* 0x58 */ f32 unk58;           /* swc1 at 0x80185F7C (func_801857D4) */
} Path;

typedef struct PlatOrbit {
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

typedef union Axes4 {
    s8  b[4];
    s32 w;
} Axes4;

typedef struct PlatSpin {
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

typedef struct PlatMvSpn {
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
typedef struct PlatCat {
    /* 0x00 */ f32 unk00[3];
    /* 0x0C */ f32 unk0C;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ s16 unk14;
    /* 0x16 */ u8  pad16[6];
    /* 0x1C */ f32 unk1C;
    /* 0x20 */ u16 unk20;
    /* 0x22 */ u8  pad22[2];
} Cat;

typedef struct PlatFan {
    /* 0x00 */ f32 unk00[3];
    /* 0x0C */ s16 unk0C;
    /* 0x0E */ u8  pad0E[2];
    /* 0x10 */ f32 unk10;
    /* 0x14 */ f32 unk14;
    /* 0x18 */ f32 unk18;
    /* 0x1C */ f32 unk1C;
} Fan;

typedef struct PlatRest {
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

typedef struct PlatCrumb {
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

typedef struct PlatPush {
    /* 0x00 */ u8  unk00;
    /* 0x01 */ u8  unk01;
    /* 0x02 */ u8  unk02;
    /* 0x03 */ u8  pad03;
    /* 0x04 */ f32 unk04;
} Push;

typedef struct PlatConf {
    /* 0x00 */ f32 unk00[3];
    /* 0x0C */ f32 unk0C[3];
} Conf;

/* Tele points back at a Plat, so it is defined after Plat; Plat only needs
 * the incomplete tag for its 0x4C pointer. */
struct PlatTele;


/* "Plat_Tele" (0x18 bytes), func_80186420 op 0x89. */
typedef struct PlatTele {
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

extern f32 func_801C4040(f32 a);
extern f32 func_801C6000(f32 a);
typedef struct PlatDest {
    /* 0x00 */ void *unk00;
    /* 0x04 */ Holder *unk04;
    /* 0x08 */ s32 unk08;
    /* 0x0C */ u16 unk0C;
    /* 0x0E */ u16 unk0E;
} Unk24;

typedef struct PlatStr {
    /* 0x00 */ u8 pad00[0xC];
    /* 0x0C */ u8 unk0C[0xC];
    /* 0x18 */ u16 unk18;
    /* 0x1A */ s16 unk1A;
    /* 0x1C */ u16 unk1C;
    /* 0x1E */ u8 pad1E[0xA];
} Unk30;

typedef struct Unk82 {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ u8 pad04[0x4];
    /* 0x08 */ Plat *unk08;
} Unk82;


extern f32 D_801EFCF4;

extern void func_80133900(void *arg0);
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
extern Actor *D_801EFCF0;

extern s32 sprintf(void *buf, void *fmt, ...);
extern void *memcpy(void *dst, void *src, s32 n);
extern void func_80151FD0(Holder **dst, s32 arg1, u8 *name, s32 arg3);
extern u8 D_80297C18[];
extern f32   func_80147460(f32 y, f32 x);
extern f32   sqrtf(f32);
extern void  func_801BAF8C(Blur *blur);
extern void func_801BA644(Blur *blur, Vec3f *arg1, Vec3f *arg2, u8 arg3, u8 arg4, u8 arg5, u8 arg6);

/* Forward declarations for functions defined in this file,
 * generated from the definitions so they cannot drift. */
s32 func_80183340(s16 arg0, u8 **pp);
s32 func_801852EC(s16 arg0, u8 **arg1, Plat *arg2);
s32 func_80187444(s16 arg0, u8 **arg1, Plat *arg2);
s32 func_801877C0(s16 arg0, u8 **arg1, Plat *arg2);
s32 func_801884A4(s16 arg0, u8 **argPtr, Plat *actor);
s32 func_80188A5C(s16 arg0, u8 **arg1, Plat *arg2);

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

typedef struct Unk12 {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ u8  pad04[0x8];
} Unk12;

/* One record per rope (opcode 0x8D): the ids of its first and last plank
 * and the float the script gives the rope. func_80182090 clears ten of them;
 * func_801857D4 fills one per rope and counts them in D_80297C22. */
typedef struct PlatRec {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ s32 unk04;
    /* 0x08 */ f32 unk08;
    /* 0x0C */ s32 unk0C;
} PlatRec;

extern s16    D_80297C12;
extern s16    D_80297C22;
extern s32    D_801EFDD0;
extern Vec3f  D_801EFCCC;
extern PlatRec D_80290430[];
extern Unk12  D_801EFDE4[];
extern Shadow D_80299290;
extern Group  D_802993A0;
extern Decal  D_802AA918;

extern void  func_801B6370(void);
/* Declared here rather than from <string.h>, and deliberately without
 * const/size_t: at -O2 this cc1 expands a standard-prototype memcpy()/
 * strlen() inline (lwl/lwr + swl/swr for a constant size), and the ROM
 * calls libc/string.c's out-of-line copy at 0x801D211C instead. A
 * prototype that conflicts with the builtin is what keeps the call. */
extern s32   strlen(u8 *s);
extern void  func_801B9164(Vent *vent);
extern s32   func_80139CA0(char *name);
extern f32   func_801570AC(MeshInfo *arg0, Vec3f *arg1, PolyInfo *arg2, Vec3f *arg3, Quat *arg4, s32 arg5);
extern f32 func_8015B524(void *arg0, void *arg1, void *arg2, void *arg3);
extern void  func_8018B44C(Group *g);

extern s32 func_801835F4(s16 arg0, u8 **pp);
extern s32 func_80184814(s16 arg0, u8 **pp);
extern s32 func_80184FC0(s16 arg0, u8 **pp);
extern s32 func_80186420(s16 arg0, u8 **pp, Plat *plat);
extern s32 func_801857D4(s16 arg0, u8 **pp);

/* Globals and callees only func_80186420 (so far) uses from this file. */
extern Buzzer *D_801EFD04;
extern u8      D_801EAA55[];
extern void    func_801B87E8(Buzzer *arg0);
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
 * source file in this ROM emits, written as the two `#ident` lines it came
 * from: cc1 puts them at the head of .rdata, unlabelled and unaligned
 * (src/code_80133E60.c has the measurement, notes/STITCH_FREE.md the recipe).
 * They have to stay ahead of everything in this file that emits rodata. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* The power-up model names, indexed by the pickup's kind (code_8018B310's
 * func_8018C584 and func_8018DD54 read it). It is this file's initialised
 * data, the fifteen words at 0x801EFD08 (this object's .data subsegment in
 * glover.yaml), and the ROM says so twice: the fourteen distinct strings sit
 * directly behind this file's rcsid pair, ahead of the first function's
 * literals, which is where cc1 writes the strings of a file-scope
 * initialiser; and they sit in REVERSE table order with the two empty names
 * sharing one copy ("vanish.ndo" first at 0x80108BC4, "rblades.ndo" last at
 * 0x80108C60), which is the order cc1 gives the strings of one initialiser
 * (measured: a five-entry table gave $LC3, $LC2, $LC1, $LC0). Until this was
 * done the pair and the names were one GLOBAL_ASM pragma, D_80108BA0, and the
 * table was bytes in the main_data_r18 blob. */
u8 *D_801EFD08[15] = {
    "rblades.ndo", "death.ndo", "frogspell.ndo",
    "sticky.ndo", "hercules.ndo", "fast.ndo",
    "blades.ndo", "bowling.ndo", "power.ndo",
    "bearing.ndo", "beach.ndo", "",
    "", "boomer.ndo", "vanish.ndo"
};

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
    Actor *actor;
    Actor *nextActor;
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
    D_8028FBD8.unk518 = 0;
    D_801F19BC = 0;
    D_801F19B8 = 0;
    if (arg0 == 0x2A && D_801EFD00 >= 0x2A) {
        D_801EFD00 = arg0;
    }
    if (D_801EFD00 == arg0) {
        D_8029F978.unk34 = D_801EFCD8;
        D_801EFCF8 = 0;
        D_801EFCFC = 0;
    } else if (D_801EFD00 != -1) {
        D_801EFCFC = 2;
        D_8029F978.unk34.x = 0.0f;
        D_8029F978.unk34.z = 0.0f;
        D_801EFCCC.x = 0.0f;
        D_801EFCCC.z = 0.0f;
        D_8029F978.unk2C = 0;
        D_801EFCF8 = 0;
        D_8029F978.unk34.y = -5000.0f;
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
        func_8013FBC0(&D_80290430[i], 0x10);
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
        if (D_801E7530[0].unk00 == 0xD) {
            break;
        }
        if (!func_801835F4(op, &p) && !func_80183340(op, &p) && !func_80184814(op, &p) &&
            !func_80184FC0(op, &p) && !func_801852EC(op, &p, plat) &&
            !func_80186420(op, &p, plat) && !func_80187444(op, &p, plat) &&
            !func_801877C0(op, &p, plat) && !func_801884A4(op, &p, plat) &&
            !func_80188A5C(op, &p, plat) && !func_801857D4(op, &p)) {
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
                    D_801EFCE8->unk64.x = D_801EFCE8->unk38.x + D_801EFCE8->unk44->act.unk34.x;
                    D_801EFCE8->unk64.y = D_801EFCE8->unk38.y + D_801EFCE8->unk44->act.unk34.y;
                    D_801EFCE8->unk64.z = D_801EFCE8->unk38.z + D_801EFCE8->unk44->act.unk34.z;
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
            func_80142700(&plat->act, 0);
            func_801831FC(&sp24, &p, 4);
            func_801831FC(D_80297C18, &p, 8);
            func_80151FD0(&plat->act.unkC8, sp24, D_80297C18, 1);
            if (sp24 == func_80139CA0("exitpost.ndo")) {
                plat->act.unk30 = 20.0f;
                func_80142700(&plat->act, 4);
                func_80133998(&plat->act, 0, 1, 0, 0);
                plat->act.unkBC.x = plat->act.unkBC.z = 1.5f;
                plat->act.unkBC.y = 2.0f;
            }
            numPolys = plat->act.unkC8->unk0C->unk14->numPolys;
            plat->act.unkE0 = func_8013FCDC(numPolys * 0x78, 1, "Plat_Plane");
            plat->act.unk28 = 0x10004;
            plat->act.unk20 = 0x3B;
            func_8015C840(&plat->act);
            plat->act.unk9C = D_801ED3D0;
            plat->act.unk70 = 1.0f;
        } else if (op == 0x5D) {
            plat = func_8013FCDC(0x180, 1, "Platform");
            plat->act.unk9C = D_801ED3D0;
            func_80179ECC(plat);
            plat->act.unk20 = 0x3B;
            plat->unk14 |= 0x80;
            func_80142700(&plat->act, 0);
            plat->act.unk70 = 1.0f;
        } else if (op == 0x83) {
            func_801831FC(&sp28, &p, 2);
            func_801831FC(sp18, &p, 2);
            func_801831FC(&sp2C, &p, 4);
            func_801831FC(&sp30, &p, 4);
            func_801831FC(&sp34, &p, 4);
            func_801831FC(&sp38, &p, 4);
            func_80191640(sp28, sp2C, sp30, sp34, sp18[0], sp38);
            D_802996E8[D_801F0198 - 1].ai.unk1AC.size.x = -1.0f;
            if (D_801EFDE4[sp28].unk00 & 0x40) {
                D_80299398 = D_80299398 + 1;
            }
        } else if (op == 0xA1) {
            func_801831FC(&D_802996E8[D_801F0198 - 1].ai.unk1AC, &p, 0x18);
        } else if (op == 0xBA) {
            D_802996E8[D_801F0198 - 1].ai.unk198 |= 4;
        } else if (op == 0x84) {
            func_80197794(&D_802996E8[D_801F0198 - 1], 0, 0);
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
    if (D_801E7530[0].unk00 == 0xD) {
        return;
    }

    for (actor = D_8026A148.sentinel.unk00; actor != &D_8026A148.sentinel; actor = nextActor) {
        nextActor = actor->unk00;
        if (actor->unk20 == 0x3C || actor->unk20 == 0x3E) {
            numPolys = actor->unkC8->unk0C->unk14->numPolys;
            if (numPolys > 0) {
                actor->unkE0 = func_8013FCDC(numPolys * 0x78, 1, "Obj_Planes");
                actor->unk30 = func_801570AC(actor->unkC8->unk0C->unk14, &actor->unk34,
                                             actor->unkE0, &actor->unkBC, &actor->unk9C,
                                             actor->unk20 == 0x3C && (actor->unk28 & 4) == 0);
                if (actor->unk20 == 0x3C) {
                    /* unk24 is an s16 and func_80182F0C's parameter a u8: the
                     * narrowing at the call is the ROM's `lbu 0x25` (0x80182B7C,
                     * the low byte of the halfword, read directly). This file
                     * once had a view of the actor with a u8 at +0x25 for it. */
                    func_80182F0C(actor, actor->unk24);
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

    for (plat = D_802904D0.sentinel.unk00; plat != &D_802904D0.sentinel; plat = plat->unk00) {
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

void func_80182EB4(Plat *actor, u8 arg1) {
    s32 i;
    PolyInfo *p;

    for (i = 0; i < actor->act.unkC8->unk0C->unk14->numPolys; i++) {
        p = &actor->act.unkE0[i];
        p->unk74 = arg1;
    }
}

void func_80182F0C(Actor *actor, u8 arg1) {
    s32 i;
    PolyInfo *p;

    for (i = 0; i < actor->unkC8->unk0C->unk14->numPolys; i++) {
        p = &actor->unkE0[i];
        p->unk74 = arg1;
    }
}

void func_80182F64(Plat *plat, f32 x, f32 y, f32 z, s32 arg4) {
    if (plat->unk38 == NULL) {
        plat->unk38 = func_8013FCDC(0x5C, 1, "Plat_Path");
    }
    if (plat->unk38->numPoints < 20) {
        plat->unk38->unk54 = 1;
        if (plat->unk28 == 0) {
            plat->unk38->points[plat->unk38->numPoints] = func_8013FCDC(0x18, 1, "Path_Point");
            if (arg4 == 0) {
                plat->unk38->points[plat->unk38->numPoints]->unk0C = 1;
            } else {
                plat->unk38->points[plat->unk38->numPoints]->unk0C = arg4;
            }
            plat->unk38->points[plat->unk38->numPoints]->x = x;
            plat->unk38->points[plat->unk38->numPoints]->y = y;
            plat->unk38->points[plat->unk38->numPoints]->z = z;
            plat->unk38->numPoints = plat->unk38->numPoints + 1;
            if (plat->unk38->numPoints == 1) {
                func_8018315C(plat, plat->unk38->points[0], 0);
                plat->unk38->unk50 = arg4;
                if (plat->unk38->unk50 == 0) {
                    plat->unk38->unk50 = plat->unk38->unk50 + 1;
                }
            }
        } else {
            func_80139D70(sprintf(D_8025D578, "WARNING!! Platform %d cannot follow path - it is an orbiter\n", D_802904D0.count));
        }
    } else {
        func_80139D70(sprintf(D_8025D578, "WARNING!! Platform %d has too many POINTS!\n", D_802904D0.count));
    }
}

void func_8018315C(Plat *actor, Vec3f *pos, f32 arg2) {
    actor->act.unk34 = *pos;
    if (actor->unk20 != NULL) {
        actor->act.unk34.x += actor->unk20->act.unk34.x;
        actor->act.unk34.y += actor->unk20->act.unk34.y;
        actor->act.unk34.z += actor->unk20->act.unk34.z;
    }
    actor->act.unk40 = actor->act.unk34;
    func_8017D21C(actor, arg2);
}

/* `inline` (non-static, so this out-of-line copy is still emitted at this
 * position for the callers ABOVE, which cannot inline a not-yet-defined
 * function): func_80184FC0 below calls it for every stream read, and only the
 * inlined expansion reproduces that function's ROM shape -- inlining passes
 * the destination as an EXPAND_SUM sum straight into $a0 instead of through a
 * cse-shareable pseudo (see the comment at func_80184FC0).  func_801835F4
 * below is the same: sixty-one reads, every one a call of this. */
inline void func_801831FC(void *dst, u8 **pp, s32 n) {
    memcpy(dst, *pp, n);
    *pp = *pp + n;
}

/* `inline` for the same reason as func_801831FC above, and the ROM shows it
 * without help: nothing in the game calls this (there is no `jal` to
 * 0x80183240), and its body stands three times in func_801835F4 below, the
 * only function that uses it. */
inline void func_80183240(Actor *actor, s32 arg1, f32 x, f32 y, f32 z, s32 arg5) {
    func_80151FD0(&actor->unkC8, arg1, D_80297C18, 1);
    if (actor->unkC8 != NULL) {
        func_80142700(actor, arg5);
        actor->unk34.x = x;
        actor->unk34.y = y;
        actor->unk34.z = z;
        actor->unkBC.x = actor->unkBC.y = actor->unkBC.z = 1.0f;
        actor->unk9C = D_801ED3D0;
        if (!(actor->unk28 & 4)) {
            if (actor->unkC8->unk0C->unk14->numPolys == 0) {
                actor->unk28 |= 4;
            }
        }
    }
}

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

/* What func_801835F4 builds or fills in, each as far as it does. */

/* A hint-giver, "tip": src/code_801B7B40.c's Tip (the registry at
 * 0x802AA918, which this file walks as Decal). Its last 0x38 bytes are a
 * sprite. */
typedef struct Tip {
    /* 0x00 */ u8    pad00[0x8];
    /* 0x08 */ Vec3f unk08;
    /* 0x14 */ u8    unk14;
    /* 0x15 */ u8    pad15[0x3];
    /* 0x18 */ s16   unk18;
    /* 0x1A */ u8    pad1A[0x12];
    /* 0x2C */ u8    unk2C;
    /* 0x2D */ u8    pad2D[0x4B];
    /* 0x78 */ Spr   unk78;
    /* 0xB0 */ s16   unkB0;
    /* 0xB2 */ u8    padB2[0x6];
} Tip; /* 0xB8 */

/* src/code_80188F90.c's Node, a light. */
typedef struct Light {
    /* 0x00 */ u8  pad00[0x9];
    /* 0x09 */ u8  unk09;
    /* 0x0A */ s16 unk0A;
    /* 0x0C */ u8  pad0C[0x48];
    /* 0x54 */ f32 unk54;
} Light; /* 0x58 */

/* src/code_8011C7F0.c's Joint, what D_801E76B0 points to and a mesh node's
 * unk3C: a camera collision sphere. */
typedef struct Joint {
    /* 0x00 */ Vec3f unk00;
    /* 0x0C */ u8    pad0C[0xC];
    /* 0x18 */ s32   unk18;
    /* 0x1C */ u8    pad1C[0x6];
    /* 0x22 */ s16   unk22;
} Joint; /* 0x24 */

/* src/code_8018A9D0.c's Node, a wind volume. */
typedef struct Wind {
    /* 0x00 */ Vec3f unk00;
    /* 0x0C */ Vec3f unk0C;
    /* 0x18 */ Vec3f unk18;
    /* 0x24 */ f32   unk24;
    /* 0x28 */ f32   unk28;
    /* 0x2C */ f32   unk2C;
    /* 0x30 */ f32   unk30;
    /* 0x34 */ u8    pad34[0x8];
} Wind; /* 0x3C */

/* src/code_801B4010.c's NodeJ, a body of water. */
typedef struct Water {
    /* 0x00 */ u8     pad00[0x8];
    /* 0x08 */ Actor *unk08;
    /* 0x0C */ Box    box;
    /* 0x24 */ Vec3f  unk24;
    /* 0x30 */ f32    unk30;
    /* 0x34 */ f32    unk34;
    /* 0x38 */ s16    unk38;
    /* 0x3A */ u8     pad3A[0x2];
} Water; /* 0x3C */

/* src/code_8014A5C0.c's ObjC, a backdrop layer. */
typedef struct ObjC {
    /* 0x00 */ struct ObjC *next;
    /* 0x04 */ struct ObjC *prev;
    /* 0x08 */ struct ObjC *unk08;
    /* 0x0C */ f32 unk0C;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ u8  pad14[0x34];
    /* 0x48 */ Src *unk48;
    /* 0x4C */ u8  pad4C[0x8];
    /* 0x54 */ s32 unk54;
    /* 0x58 */ s16 unk58;
    /* 0x5A */ s16 unk5A;
    /* 0x5C */ s16 unk5C;
    /* 0x5E */ s16 unk5E;
    /* 0x60 */ u8  pad60[0x2];
    /* 0x62 */ s16 unk62;
    /* 0x64 */ s16 unk64;
    /* 0x66 */ s16 unk66;
    /* 0x68 */ u8  pad68[0x4];
    /* 0x6C */ u8  unk6C;
    /* 0x6D */ u8  unk6D;
    /* 0x6E */ u8  unk6E;
    /* 0x6F */ u8  unk6F;
} ObjC; /* 0x70 */

typedef struct ListC {
    /* 0x00 */ ObjC head;
    /* 0x70 */ s32  count;
} ListC;

typedef struct Fog {
    /* 0x00 */ u8  r;
    /* 0x01 */ u8  g;
    /* 0x02 */ u8  b;
    /* 0x03 */ u8  enable;
    /* 0x04 */ s16 min;
    /* 0x06 */ s16 max;
} Fog;

/* A save slot (src/code_80132940.c's), six of them at 0x801EAA44. */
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
    /* 0x14 */ u8  pad14[0x8];
} SaveSlot; /* 0x1C */

typedef struct Lights {
    /* 0x00 */ u8 col[3];
} Lights;

extern SaveSlot D_801EAA44[];
extern Src   *D_802AA798[2];
extern Lights D_802991A0;
extern Vec3f  D_801EFCC0;
extern Fog    D_801ED400;
extern Fog    D_8028D7E0;
extern u8     D_801ED40C[][4];
extern Joint  D_801F95C8;
extern Joint  D_801F95F0;
extern Joint *D_801E76B0;
extern s16    D_80297C20;
extern ListC  D_8028F350;

extern void func_80178B6C(s32 arg0, s32 arg1, Vec3f *arg2, s16 arg3, s16 arg4, s16 arg5, s16 arg6, s16 arg7,
                          s16 arg8, f32 arg9);
extern void func_801B7BD0(Tip *tip);
extern void func_801890EC(Light *l, u8 r, u8 g, u8 b, u8 r2, u8 g2, u8 b2, f32 u, f32 v, f32 rate);
extern void func_80188FD8(Light *l);
extern void func_801891E4(Lights *t, u8 r, u8 g, u8 b);
extern Mesh *func_80152220(Mesh *arg0, s32 arg1);
extern void func_8018A9F8(Wind *w);
extern void func_801B4030(Water *w);
extern void func_8014AA20(ObjC *node);
extern void func_80181DC8(u8 *arg0, u8 *arg1, u8 *arg2);

/* The opcode handler for level scenery: ambient sounds (0xBD, 0xBE), the
 * fade distance (0xA9), a hint-giver (0xBB), lights (0x97, 0x98), the
 * player's, ball's and camera's starts (1, 2, 3), fog (0xA5), camera
 * collision spheres (0xBF), background and land actors (0x91, 0x92, 0xBC)
 * with their orientation (0x93) and scale (0x94), wind (0x8C), water (0xA0)
 * and a backdrop layer (0x99).
 *
 * WHAT CLOSED IT. For three sessions this stood at 1131/1160 with four sites
 * recorded as out of reach of C (notes/nearmiss had the candidate): the ROM
 * forms `&sp38`, `&D_801EFCC0` and `&D_801ED400` afresh at each use where a
 * hand-written `memcpy(dst, *pp, n); *pp += n;` shares one pseudo across
 * the call. Every stream read here is a call of func_801831FC, the file's
 * own read-and-advance function defined above, and the three model set-ups
 * are calls of func_80183240, also defined above; both are expanded in
 * line. Expansion hands the destination to memcpy as a constant sum and not
 * through a pseudo, so there is nothing for cse to share -- the mechanism
 * func_80184FC0's note describes. func_80183240 has no caller left in the
 * ROM (no `jal` to it anywhere), its body stands three times in this
 * function with a 1.0f pool entry each (D_80108E50, D_80108E5C,
 * D_80108E64), and its float arguments are loaded ahead of func_80151FD0
 * (0x80184004, 0x8018410C, 0x801844DC), which only an expanded parameter
 * can be. With the calls written as calls the candidate went from 1131 to
 * 1153, and the locals it carried to steer the allocator (a held 0xFF, two
 * copies of a halfword, a pointer to sp28, a `Fog *`) all come out again:
 * the function is exact without any of them. By hand, case 0xBE's two reads
 * alone cost four words (1156, 1161 built).
 *
 * The last seven words were case 0xBB's end. The sprite set-up is under
 * the test, with one `return 1` behind it; written as an early `return 1`
 * the block is a second return-1 tail, jump2's cross-jumping folds it into
 * the tail behind func_8014AC1C, and that tail and not case 0x98's becomes
 * the one the two far branches reach (0x801836F0 and 0x801847A8 go to
 * 0x80183A54 in the ROM) -- and the test's own branch comes out `beql`
 * with an empty slot ahead of it (1147, 1162 words built).
 *
 * Read off the ROM, not chosen:
 *  - case 0xBB tests the kind it has just stored (`lhu` into $a0, `sh`,
 *    then `sll`/`sra` of $a0 at 0x80183824), so the test reads tip->unk18;
 *    testing sp28[0] again loads it twice (1150, 1159 words built).
 *  - case 0xBF's counter is indexed and incremented in one expression
 *    (`lhu`, `sll`/`sra`, `addiu $a1,$a1,1` at 0x80183E90); indexing and
 *    then `D_80297C20++` is 1116.
 *  - case 0x99's level test is a range (`lbu`, `sltiu` at 0x80184718, where
 *    every other read of the level here is `lb`); `< 8` alone is 1149.
 *  - case 0x99 counts in sp58, the word the model key is read into in the
 *    actor cases (0x58($sp) at 0x801847AC..0x801847C8); a counter of its
 *    own is 1121.
 *  - `else if (arg0 == 0x92)` tests again (0x80183F24); a plain else is
 *    1107.
 * The function builds the same 1160 words at -O3 with the two `inline`
 * keywords deleted. */
s32 func_801835F4(s16 arg0, u8 **pp) {
    s16 sp28[8];
    Vec3f sp38;
    f32 sp48;
    f32 sp4C;
    f32 sp50;
    s32 sp54;
    s32 sp58;
    Tip *tip;
    Light *light;
    Mesh *mesh;
    Actor *act;
    Wind *wind;
    Water *water;
    ObjC *bd;

    if (arg0 == 0xBD) {
        func_801831FC(sp28, pp, 6);
        if (D_801E7530[0].unk00 != 0xF) {
            func_80178A58(sp28[0], sp28[1], sp28[2]);
        }
        return 1;
    }
    if (arg0 == 0xBE) {
        func_801831FC(sp28, pp, 0x10);
        func_801831FC(&sp38, pp, 0xC);
        func_801831FC(&sp48, pp, 4);
        if (D_801E7530[0].unk00 != 0xF) {
            func_80178B6C(sp28[0], sp28[1], &sp38, sp28[2], sp28[3], sp28[4], sp28[5], sp28[6], sp28[7], sp48);
        }
        return 1;
    }
    if (arg0 == 0xA9) {
        func_801831FC(&D_801ED680, pp, 4);
        return 1;
    }
    if (arg0 == 0xBB) {
        func_801831FC(&sp48, pp, 4);
        func_801831FC(&sp4C, pp, 4);
        func_801831FC(&sp50, pp, 4);
        func_801831FC(sp28, pp, 2);
        tip = func_8013FCDC(sizeof(Tip), 1, "tip");
        tip->unk14 = 0;
        tip->unk18 = sp28[0];
        if (D_801EAA44[D_801EAB24].unk11 == 0 && tip->unk18 == 0xE) {
            tip->unk18 = 0x20;
        }
        tip->unk08.x = sp48;
        tip->unk08.y = sp4C;
        tip->unk08.z = sp50;
        tip->unkB0 = func_80147000(100);
        tip->unk78.unk21 |= 1;
        tip->unk2C = 0xFF;
        if (D_801EAA44[D_801EAB24].unk11 != 0 || tip->unk18 != 0x1F) {
            func_801B7BD0(tip);
            tip->unk78.unk08 = D_802AA798[0];
            tip->unk78.unk0C = tip->unk08;
            tip->unk78.unk18 = tip->unk78.unk1A = 0x2C;
            tip->unk78.unk1D = tip->unk78.unk1E = tip->unk78.unk1F = tip->unk78.unk20 = 0xFF;
            tip->unk78.unk22 = -tip->unk78.unk08->unk0C / 2;
            tip->unk78.unk23 = -tip->unk78.unk08->unk0E / 2;
            func_8014AC1C(&tip->unk78, 0);
        }
        return 1;
    }
    if (arg0 == 0x97) {
        func_801831FC(sp28, pp, 6);
        func_801831FC(&sp48, pp, 4);
        func_801831FC(&sp4C, pp, 4);
        light = func_8013FCDC(sizeof(Light), 1, "Light");
        func_801890EC(light, sp28[0], sp28[1], sp28[2], sp28[0], sp28[1], sp28[2], sp48, sp4C, 1.0f);
        func_80188FD8(light);
        light->unk0A = -1;
        light->unk09 = 0;
        light->unk54 = 0.2f;
        return 1;
    }
    if (arg0 == 0x98) {
        func_801831FC(sp28, pp, 6);
        func_801891E4(&D_802991A0, sp28[0], sp28[1], sp28[2]);
        return 1;
    }
    if (arg0 == 1) {
        func_801831FC(&D_801EFCC0, pp, 0xC);
        D_802902D8.unk34 = D_801EFCC0;
        return 1;
    }
    if (arg0 == 2) {
        func_801831FC(sp28, pp, 2);
        if (D_801EFD00 != D_801E7530[0].unk01) {
            if (sp28[0] != 2 || D_801EAA44[D_801EAB24].unk12 == D_801EAA44[D_801EAB24].unk13) {
                func_801831FC(&D_801EFCCC, pp, 0xC);
                if (sp28[0] == 3 || (D_801EFD00 != -1 && D_801EFD00 != D_801E7530[0].unk01)) {
                    D_801EFCFC = 2;
                } else {
                    D_801EFCFC = sp28[0];
                }
                D_8029F978.unk34 = D_801EFCCC;
                D_801EFCF8 = 0;
                D_8029F978.unk2C = NULL;
            }
        }
        if (D_801E7530[0].unk01 == 0x2A && D_801EFCFC == 0) {
            D_801EFCF8 = 1;
        }
        return 1;
    }
    if (arg0 == 3) {
        func_801831FC(&D_8028F8E0.unk34, pp, 0xC);
        func_801831FC(&D_8028F8E0.unk78, pp, 8);
        D_8028F9C8.unk004.unk34 = D_802902D8.unk34;
        return 1;
    }
    if (arg0 == 0xA5) {
        func_801831FC(&D_801ED400.enable, pp, 1);
        func_801831FC(&D_801ED400.r, pp, 1);
        func_801831FC(&D_801ED400.g, pp, 1);
        func_801831FC(&D_801ED400.b, pp, 1);
        func_801831FC(&D_801ED400.min, pp, 2);
        func_801831FC(&D_801EC7DA, pp, 2);
        func_80181DC8(&D_801ED400.r, &D_801ED400.g, &D_801ED400.b);
        D_8028D7E0 = D_801ED400;
        return 1;
    }
    if (arg0 == 0xBF) {
        func_801831FC(sp28, pp, 2);
        func_801831FC(&sp54, pp, 4);
        mesh = func_80152220(D_801EFCF0->unkC8->unk0C, sp54);
        if (sp28[0] == 0) {
            D_801E76B0 = func_8013FCDC(10 * sizeof(Joint), 1, "CamColSph");
            D_80297C20 = 0;
            mesh->unk3C = &D_801F95C8;
            D_801F95C8.unk00.x = D_801F95C8.unk00.y = D_801F95C8.unk00.z = 0.0f;
        } else if (sp28[0] == 1) {
            mesh->unk3C = &D_801F95F0;
            mesh->unk3C->unk00.x = 0.0f;
            mesh->unk3C->unk00.y = 0.0f;
            mesh->unk3C->unk00.z = 100.0f;
        } else {
            mesh->unk3C = &D_801E76B0[D_80297C20++];
            mesh->unk3C->unk00.x = 0.0f;
            mesh->unk3C->unk00.y = 0.0f;
            mesh->unk3C->unk00.z = 0.0f;
        }
        mesh->unk3C->unk22 = 0x10;
        mesh->unk3C->unk18 = 0;
    }
    if (arg0 == 0x91 || arg0 == 0x92 || arg0 == 0xBC) {
        if (arg0 == 0x91 || arg0 == 0xBC) {
            act = func_8013FCDC(sizeof(Actor), 1, "Bkg_Actor");
            act->unk28 = 0x10004;
            D_801EFD44 = arg0;
            D_801EFCF0 = act;
        } else if (arg0 == 0x92) {
            act = func_8013FCDC(sizeof(Actor), 1, "Land_Actor");
            act->unk28 = 0x10000;
            D_801EFD44 = 0x92;
            D_801EFCF0 = act;
        }
        func_801831FC(&sp58, pp, 4);
        func_801831FC(D_80297C18, pp, 8);
        func_801831FC(&sp48, pp, 4);
        func_801831FC(&sp4C, pp, 4);
        func_801831FC(&sp50, pp, 4);
        if (arg0 == 0xBC) {
            act->unk20 = 0x3F;
            func_80183240(act, sp58, sp48, sp4C, sp50, 4);
            if (D_801E7530[0].unk01 < 0x2E && D_801E7530[0].unk01 != 0x12) {
                func_80133998(act, 0, 1, 0, 1.0f);
            } else {
                func_80133998(act, 0, 0, 0, 1.0f);
            }
        } else {
            act->unk20 = 0x3C;
            func_80183240(act, sp58, sp48, sp4C, sp50, 0);
        }
        func_8015C840(act);
        return 1;
    }
    if (arg0 == 0x93) {
        func_801831FC(&sp38, pp, 0xC);
        func_8015C350(&D_801EFCF0->unk9C, &sp38.x);
        return 1;
    }
    if (arg0 == 0x94) {
        func_801831FC(&D_801EFCF0->unkBC, pp, 0xC);
        return 1;
    }
    if (arg0 == 0x8C) {
        wind = func_8013FCDC(sizeof(Wind), 1, "Wind");
        func_801831FC(&wind->unk00, pp, 0xC);
        func_801831FC(&wind->unk0C, pp, 0xC);
        func_801831FC(&wind->unk18, pp, 0xC);
        func_801831FC(&wind->unk28, pp, 4);
        func_801831FC(&wind->unk2C, pp, 4);
        func_801831FC(&wind->unk24, pp, 4);
        func_801831FC(&wind->unk30, pp, 4);
        func_8018A9F8(wind);
        return 1;
    }
    if (arg0 == 0xA0) {
        water = func_8013FCDC(sizeof(Water), 1, "Water");
        func_801831FC(&water->box.pos, pp, 0xC);
        func_801831FC(&water->box.size, pp, 0xC);
        func_801831FC(&water->unk30, pp, 4);
        func_801831FC(&water->unk24.x, pp, 4);
        func_801831FC(&water->unk24.z, pp, 4);
        func_801831FC(&water->unk38, pp, 2);
        func_801B4030(water);
        water->unk34 = water->unk30;
        if (water->unk30 - 25.0f < water->box.pos.y) {
            water->box.pos.y = water->unk30 - 25.0f;
        }
        if (water->box.size.y < (water->unk30 + 25.0f) - water->box.pos.y) {
            water->box.size.y = (water->unk30 + 25.0f) - water->box.pos.y;
        }
        act = func_8013FCDC(sizeof(Actor), 1, "Wtr_Actor");
        act->unk20 = 0x3E;
        act->unk28 |= 0x10004;
        func_801831FC(&sp58, pp, 4);
        func_801831FC(D_80297C18, pp, 8);
        func_801831FC(&sp48, pp, 4);
        func_801831FC(&sp4C, pp, 4);
        func_801831FC(&sp50, pp, 4);
        func_80183240(act, sp58, sp48, sp4C, sp50, 0);
        func_8015C840(act);
        water->unk08 = act;
        act->unkC8->unk0C->unk32 |= 0x20;
        return 1;
    }
    if (arg0 == 0x99) {
        bd = func_8013FCDC(sizeof(ObjC), 1, "Backdrop");
        func_8014AA20(bd);
        func_801831FC(&sp54, pp, 4);
        func_8014FCF8((void **)&bd->unk48, sp54, 1);
        bd->unk48->unk0E--;
        func_801831FC(sp28, pp, 6);
        bd->unk0C = sp28[0];
        bd->unk10 = sp28[1];
        bd->unk54 = sp28[2];
        func_801831FC(&bd->unk66, pp, 2);
        func_801831FC(&bd->unk58, pp, 2);
        func_801831FC(&bd->unk5A, pp, 2);
        func_801831FC(&bd->unk5C, pp, 2);
        func_801831FC(&bd->unk5E, pp, 2);
        func_801831FC(&bd->unk62, pp, 2);
        func_801831FC(&bd->unk64, pp, 2);
        func_801831FC(sp28, pp, 2);
        if (D_801E7530[0].unk01 >= 0 && D_801E7530[0].unk01 < 8) {
            bd->unk6C = D_801ED40C[D_801E7530[0].unk01][0];
            bd->unk6D = D_801ED40C[D_801E7530[0].unk01][1];
            bd->unk6E = D_801ED40C[D_801E7530[0].unk01][2];
            bd->unk6F = 0xFF;
        } else {
            bd->unk6C = 0xFF;
            bd->unk6D = 0xFF;
            bd->unk6E = 0xFF;
            bd->unk6F = 0xFF;
        }
        if (sp28[0] != 0) {
            bd->unk08 = &D_8028F350.head;
            for (sp58 = 0; sp58 < sp28[0]; sp58++) {
                bd->unk08 = bd->unk08->next;
            }
        }
        return 1;
    }
    return 0;
}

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
 *  - g->unk18.unk08->unk0E (the picture's height) is read with lhu => u16; g->unk0D is stored from a u8
 *    (lbu GaribGp+0xD1) and re-read with lb for `!= 0` => s8.
 *  - D_801EFD64[3] is the 0x2000-flag sprite (stride 0x10 = WidgetDesc).
 *  - The guard `sp38[0] != 7 && sp38[0] != 9` is ONE if: fold turns the
 *    TRUTH_ANDIF into TRUTH_AND, giving the ROM's xori/sltu/xori/sltu/and +
 *    single beqz; nested ifs or an early return do not.
 *  - Strings "GaribGp%d"/"Garib" and the -1.0f/1.0f literals are this
 *    function's own .rodata/.late_rodata (0x80109024..0x8010903C, carried
 *    by the retired func_80184FC0.s), emitted here by the C in that order.
 * ------------------------------------------------------------------------- */

typedef struct Garib {
    /* 0x00 */ u8    pad00[0xD];
    /* 0x0D */ s8    unk0D; /* stored from u8, re-read with lb => s8 */
    /* 0x0E */ u8    unk0E;
    /* 0x0F */ u8    unk0F;
    /* 0x10 */ f32   unk10;
    /* 0x14 */ f32   unk14;
    /* 0x18 */ Spr   unk18; /* its sprite: passed to func_8014B7F0/AC1C; unk0C is a BLKmode
                            * copy, lw/lw/lw/sw/sw/sw (movstrsi) */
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
extern void func_8018DD54(s16 arg0, Vec3f *arg1, s16 arg2, s16 arg3);
extern GaribGp *D_80297C0C;
extern s32 D_80299478;
extern s32 D_80297BEC;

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
        g->unk18.unk0C = sp18;
        g->unk0E = sp10[0];
        g->unk0F = sp10[1];
        g->unk50 = -1.0f;
        g->unk0D = D_80297C0C->unkD1;
        g->unk14 = g->unk10 = 1.0f;
        if (g->unk0E == 0) {
            if (D_80297BEC & 0x2000) {
                func_8014B7F0(&g->unk18, &D_801EFD64[3], 0);
            } else {
                func_8014B7F0(&g->unk18, &D_801EFD64[0], 0);
            }
        } else {
            func_8014B7F0(&g->unk18, &D_801EFD64[g->unk0E], 0);
        }
        g->unk18.unk1D = 0xFF;
        g->unk18.unk1E = 0xFF;
        g->unk18.unk1F = 0xFF;
        g->unk18.unk22 = -g->unk18.unk08->unk0C / 2;
        g->unk18.unk23 = -g->unk18.unk08->unk0E / 2;
        if (g->unk0D != 0) {
            func_8014AC1C(&g->unk18, 0);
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
            arg2->unk34 = func_8013FCDC(0x40, 1, "Plat_MvSpn");
        }
        memcpy(&arg2->unk34->unk14, *arg1, 2);
        *arg1 += 2;
        memcpy(&arg2->unk34->unk10, *arg1, 4);
        *arg1 += 4;
        return 1;
    }
    if (arg0 == 0x59) {
        if (arg2->unk34 == NULL) {
            arg2->unk34 = func_8013FCDC(0x40, 1, "Plat_MvSpn");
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
            arg2->unk34 = func_8013FCDC(0x40, 1, "Plat_MvSpn");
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
            if (arg2->unk38 == NULL || arg2->unk38->numPoints == 0) {
                arg2->unk20 = func_8017DBA0(sp18[0]);
                if (arg2->unk20 == NULL) {
                    func_80139D70(sprintf(D_8025D578, "WARNING!! No such parent tag %d for platform %d\n", sp18[0], D_802904D0.count));
                }
            } else {
                func_80139D70(sprintf(D_8025D578, "WARNING!! Platform %d has parenttag after first point\n", D_802904D0.count));
            }
        }
        return 1;
    }
    if (arg0 == 0x73) {
        if (arg2->unk34 == NULL) {
            arg2->unk34 = func_8013FCDC(0x40, 1, "Plat_MvSpn");
        }
        memcpy(&arg2->unk34->unk0C, *arg1, 2);
        *arg1 += 2;
        memcpy(&arg2->unk34->unk00[0], *arg1, 0xC);
        *arg1 += 0xC;
        return 1;
    }
    if (arg0 == 0x74) {
        if (arg2->unk34 == NULL) {
            arg2->unk34 = func_8013FCDC(0x40, 1, "Plat_MvSpn");
        }
        memcpy(&arg2->unk34->unk34[0], *arg1, 0xC);
        *arg1 += 0xC;
        return 1;
    }
    if (arg0 == 0x7B) {
        arg2->unk14 |= 0x40;
        if (arg2->unk2C == NULL) {
            arg2->unk2C = func_8013FCDC(0x98, 1, "Plat_Spin");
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
                sp10[j] = (&arg2->act.unk34.x)[i] - (&parent->act.unk34.x)[i];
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
                (&arg2->act.unk34.x)[i] = sp10[j] + (&parent->act.unk34.x)[i];
                j++;
            }
        }
        return 1;
    }
    return 0;
}

/* The smaller of two ints, in the one spelling the ROM has: both uses in
 * func_801857D4 test `a > b` and take b on that side (0x80185BC8,
 * 0x801862C4), and `b < a ? b : a`, `a <= b ? a : b` and `b >= a ? a : b`
 * each lay the two arms out the other way round. */
#define MIN(a, b) ((a) > (b) ? (b) : (a))

/* Three script opcodes that each make a row of platforms, one "Plat_Plane"
 * actor apiece: 0x8D a rope bridge (planks that spin about an axis, each
 * plank's sag weighted by its distance from the nearer end, the row recorded
 * in D_80290430[D_80297C22]), 0x90 a row of "Sine_Plat" platforms, each
 * with a two-point path, 0x8F a ring of orbiting platforms. Returns 1 when
 * the opcode was one of the three.
 *
 * This function was carried as "closed at 762/787: the C cannot reach both
 * the hoisted load and the unfilled delay slot". Neither was a limit of the
 * compiler; three ordinary spellings were wrong:
 *
 *  - THE SAG, `sp18[3] + MIN(i, last - i - first) * sp18[6]`, IS ONE
 *    EXPRESSION. With the distance computed into a variable in a statement
 *    of its own, the lvalue plat->unk2C->unk28 and the multiplier sp18[6]
 *    are loaded behind that arithmetic; the ROM loads them ahead of it
 *    (0x80185B98, 0x80185B9C) because they are evaluated first and the
 *    index arithmetic is the right-hand operand. That was the "hoisted
 *    load". fold distributes the multiply over MIN's ?: (the cvt.s.w/mul.s
 *    pair in both arms, 0x80185BD4 and 0x80185BE8) and the operand order is
 *    the ROM's `mul.s $f0,$f0,$f4`.
 *  - THE RING'S SLOT, `j = MIN(i, n - i - 1) + sp40[2]`, likewise: fold
 *    distributes the `+` and moves the literal onto the other operand, which
 *    is the `addiu $v0,$v1,-1` at 0x801862CC that no if/else or written-out
 *    sum produces (tools/MATCHING_GUIDE.md had it as "the - 1 was a separate
 *    statement"; it was the macro).
 *  - THE LAST OPCODE IS AN `if` BLOCK LIKE THE OTHER TWO, with `return 0`
 *    behind it. Written `if (arg0 != 0x8F) return 0;` ahead of the block,
 *    every instruction is the same and the two loop branches at 0x80185FC4
 *    and 0x801863EC come out `bnel` where the ROM has `bnez`: only the
 *    annul bit, i.e. only reorg's view of whether `li $a0,0x180` may run on
 *    the fall-through, which it takes from the blocks around the function's
 *    return paths. That was the "unfilled delay slot" (the slot is filled
 *    either way). An else-if chain with one `return 1` is 789 instructions
 *    and a switch 792.
 *
 * The frame fixes the two arrays only to their rounded sizes (0x28 and
 * 0x10); f32[10] and s16[8] are the sibling functions' and the codegen does
 * not discriminate. */
s32 func_801857D4(s16 arg0, u8 **pp) {
    f32 sp18[10];
    s16 sp40[8];
    s16 sp50;
    s32 sp54;
    f32 sp58;
    f32 sp5C;
    f32 sp60;
    f32 sp64;
    f32 sp68;
    f32 sp6C;
    f32 sp70;
    f32 sp74;
    f32 sp78;
    Plat *plat;
    s32 i;
    s32 j;

    if (arg0 == 0x8D) {
        memcpy(sp40, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp50, *pp, 2);
        *pp = *pp + 2;
        memcpy(&sp54, *pp, 4);
        *pp = *pp + 4;
        memcpy(D_80297C18, *pp, 8);
        *pp = *pp + 8;
        memcpy(sp18, *pp, 0x1C);
        *pp = *pp + 0x1C;
        memcpy(&sp58, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp5C, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp60, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp64, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp68, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp6C, *pp, 4);
        *pp = *pp + 4;

        D_80290430[D_80297C22].unk00 = D_80297C12;
        D_80290430[D_80297C22].unk08 = sp18[0];
        D_80290430[D_80297C22].unk04 = D_80297C12 + sp40[0] - 1;
        for (i = 0; i < sp40[0]; i++) {
            plat = func_8013FCDC(0x180, 1, "Rope_Plat");
            func_80179ECC(plat);
            plat->act.unk20 = 0x3B;
            func_80142700(&plat->act, 0);
            func_80151FD0(&plat->act.unkC8, sp54, D_80297C18, 1);
            plat->act.unkE0 = func_8013FCDC(plat->act.unkC8->unk0C->unk14->numPolys * 0x78, 1, "Plat_Plane");
            plat->act.unk28 = 4;
            func_8015C840(&plat->act);
            plat->act.unk9C = D_801ED3D0;
            plat->act.unk70 = 1.0f;
            func_80182F64(plat, sp58 + i * sp64, sp5C + i * sp68, sp60 + i * sp6C, 0);
            if (plat->unk2C == NULL) {
                plat->unk2C = func_8013FCDC(0x98, 1, "Plat_Spin");
            } else {
                func_80139D70(sprintf(D_8025D578, "Plat already has spin\n"));
                func_8013FBC0(plat->unk2C, 0x98);
            }
            plat->unk2C->unk10 |= 3;
            plat->unk2C->unk04.b[sp50] = 1;
            plat->unk2C->unk38[sp50] = plat->unk2C->unk30 = plat->unk2C->unk5C[sp50] = sp18[4];
            if (sp18[2] > 0.0f) {
                if (i == 0 || i == sp40[0] - 1) {
                    plat->unk2C->unk68[sp50] = 1;
                }
            }
            plat->unk14 |= 0x10;
            plat->id = D_80297C12;
            plat->unk2C->unk6C = sp18[1];
            D_80297C12 = D_80297C12 + 1;
            plat->unk2C->unk1C = sp18[2];
            plat->unk2C->unk28 = sp18[3] + MIN(i, D_80290430[D_80297C22].unk04 - i - D_80290430[D_80297C22].unk00) * sp18[6];
            plat->unk2C->unk2C = sp18[5];
            plat->unk2C->unk70 = (f32)sp40[1];
            func_8017D21C(plat, 0.0f);
        }
        if (sp18[6] == 0.0f) {
            D_80290430[D_80297C22].unk0C = 1;
        }
        D_80297C22 = D_80297C22 + 1;
        return 1;
    }
    if (arg0 == 0x90) {
        memcpy(sp40, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp54, *pp, 4);
        *pp = *pp + 4;
        memcpy(D_80297C18, *pp, 8);
        *pp = *pp + 8;
        memcpy(&sp58, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp5C, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp60, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp64, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp68, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp6C, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp70, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp74, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp78, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp18[0], *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp18[1], *pp, 4);
        *pp = *pp + 4;

        for (i = 0; i < sp40[0]; i++) {
            plat = func_8013FCDC(0x180, 1, "Sine_Plat");
            func_80179ECC(plat);
            plat->act.unk20 = 0x3B;
            func_80142700(&plat->act, 0);
            func_80151FD0(&plat->act.unkC8, sp54, D_80297C18, 1);
            plat->act.unkE0 = func_8013FCDC(plat->act.unkC8->unk0C->unk14->numPolys * 0x78, 1, "Plat_Plane");
            plat->act.unk28 = 4;
            func_8015C840(&plat->act);
            plat->act.unk9C = D_801ED3D0;
            plat->act.unk70 = 1.0f;
            func_80182F64(plat, sp58 + i * sp64, sp5C + i * sp68, sp60 + i * sp6C, 0);
            func_80182F64(plat, sp58 + i * sp64 + sp70, sp5C + i * sp68 + sp74,
                          sp60 + i * sp6C + sp78, 0);
            plat->unk1C = sp18[0];
            plat->unk38->unk58 = sp18[1];
            for (j = 0; j < i * sp40[1]; j++) {
                func_8017CF00(plat);
            }
        }
        return 1;
    }
    if (arg0 == 0x8F) {
    memcpy(&sp50, *pp, 2);
    *pp = *pp + 2;
    memcpy(sp40, *pp, 6);
    *pp = *pp + 6;
    memcpy(&sp54, *pp, 4);
    *pp = *pp + 4;
    memcpy(D_80297C18, *pp, 8);
    *pp = *pp + 8;
    memcpy(&sp58, *pp, 4);
    *pp = *pp + 4;
    memcpy(&sp5C, *pp, 4);
    *pp = *pp + 4;
    memcpy(&sp60, *pp, 4);
    *pp = *pp + 4;
    memcpy(&sp64, *pp, 4);
    *pp = *pp + 4;
    memcpy(&sp68, *pp, 4);
    *pp = *pp + 4;
    memcpy(&sp6C, *pp, 4);
    *pp = *pp + 4;
    memcpy(&sp70, *pp, 4);
    *pp = *pp + 4;
    memcpy(&sp74, *pp, 4);
    *pp = *pp + 4;
    memcpy(&sp78, *pp, 4);
    *pp = *pp + 4;
    memcpy(&sp18[0], *pp, 4);
    *pp = *pp + 4;

    for (i = 0; i < sp40[0]; i++) {
        plat = func_8013FCDC(0x180, 1, "Orbit_Plat");
        func_80179ECC(plat);
        plat->act.unk20 = 0x3B;
        func_80142700(&plat->act, 0);
        func_80151FD0(&plat->act.unkC8, sp54, D_80297C18, 1);
        plat->act.unkE0 = func_8013FCDC(plat->act.unkC8->unk0C->unk14->numPolys * 0x78, 1, "Plat_Plane");
        plat->act.unk28 = 4;
        func_8015C840(&plat->act);
        plat->act.unk9C = D_801ED3D0;
        plat->act.unk70 = 1.0f;
        plat->unk28 = func_8013FCDC(0x4C, 1, "Plat_Orbit");
        plat->unk28->unk00 = sp18[0];
        plat->unk28->unk18[0] = sp58 + i * sp64;
        plat->unk28->unk18[1] = sp5C + i * sp64;
        plat->unk28->unk18[2] = sp60 + i * sp64;
        if (sp40[2] == -1) {
            plat->act.unk34.x = sp58 + i * sp64 + sp70;
            plat->act.unk34.y = sp5C + i * sp68 + sp74;
            plat->act.unk34.z = sp60 + i * sp6C + sp78;
        } else {
            j = MIN(i, sp40[0] - i - 1) + sp40[2];
            plat->act.unk34.x = sp58 + i * sp64 + j * sp70;
            plat->act.unk34.y = sp5C + i * sp68 + j * sp74;
            plat->act.unk34.z = sp60 + i * sp6C + j * sp78;
        }
        switch (sp50) {
        case 0x58:
            plat->unk28->unk04[0] = 1;
            break;
        case 0x59:
            plat->unk28->unk04[1] = 1;
            break;
        case 0x5A:
            plat->unk28->unk04[2] = 1;
            break;
        }
        for (j = 0; j < i * sp40[1]; j++) {
            func_8017CF00(plat);
        }
    }
    return 1;
    }
    return 0;
}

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
 *  - The level and the byte at 0x801E7534 are read as members of the
 *    game-state record, D_801E7530[0].unk01 / .unk04. The lb of the level
 *    has to stay BELOW "sw $zero,4($v0)" (arg2->unk54->unk04.x = 0): sched.c's
 *    true_dependence exempts a plain fixed-address load from a varying
 *    struct store, so a bare `s8` scalar is hoisted over it; a member is
 *    MEM_IN_STRUCT_P and is not. This file used to get that from a byte
 *    array laid over the record (`s8 D_801E7530[]`, [1] and [4]); the real
 *    members give the same bytes. The "< 8" test is an UNSIGNED compare in
 *    the ROM (0x80186F34: lbu + sltiu 8), hence the (u8) cast; "== 0x29"
 *    needs the sign-extended lb (0x80187060), hence none.
 *  - The D_802900E0 store is "D_802900E0.cur = arg2" (see its declaration).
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
            arg2->act.unkC8->unk0C->unk32 |= 0x20;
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
                D_801EFD04->unk74.x = D_801EFD04->unk08.x + D_801EFD04->unk20->act.unk34.x;
                D_801EFD04->unk74.y = D_801EFD04->unk08.y + D_801EFD04->unk20->act.unk34.y;
                D_801EFD04->unk74.z = D_801EFD04->unk08.z + D_801EFD04->unk20->act.unk34.z;
            } else {
                D_801EFD04->unk74 = D_801EFD04->unk08;
            }
            if (D_801EFD04->unk24 != NULL) {
                D_801EFD04->unk74.x += D_801EFD04->unk24->act.unk34.x;
                D_801EFD04->unk74.y += D_801EFD04->unk24->act.unk34.y;
                D_801EFD04->unk74.z += D_801EFD04->unk24->act.unk34.z;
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
            arg2->act.unk23 = sp18[0];
        }
        return 1;
    }
    if (arg0 == 0xB9) {
        if (D_801EFD44 == 0x92) {
            D_801EFCF0->unk28 |= 0x20000000;
        } else if (D_801EFD44 == 0x62) {
            arg2->act.unk28 |= 0x20000000;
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
            arg2->act.unk26 = 0;
            arg2->unk14 |= 4;
            func_80141720(&arg2->act.unkE0);
        }
        return 1;
    }
    if (arg0 == 0x69) {
        arg2->unk50 = func_8013FCDC(0x24, 1, "Plat_Cat");
        if (arg2->unk2C == NULL) {
            arg2->unk2C = func_8013FCDC(0x98, 1, "Plat_Spin");
            arg2->unk2C->unk04.b[0] = 1;
        } else {
            func_80139D70(sprintf(D_8025D578, "Plat already has spin\n"));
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
        memcpy(&arg2->unk5C, *arg1, 0xC);
        *arg1 += 0xC;
        return 1;
    }
    if (arg0 == 0x9E) {
        arg2->unk14 |= 0x200;
        memcpy(&arg2->unk5C, *arg1, 0xC);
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
                D_802904D0.count, sp18[1]));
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
            arg2->act.unk28 |= 0x400;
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
            if ((u8)D_801E7530[0].unk01 < 8) {
                idx = D_801E7530[0].unk04 - 1;
                switch (idx) {
                case 0:
                    arg2->act.unk34.x = 0.0f;
                    arg2->act.unk34.y = 0.0f;
                    arg2->act.unk34.z = 1253.0f;
                    arg2->unk54->unk1C = func_801496C8(3.141592741f);
                    break;
                case 1:
                    arg2->act.unk34.x = -1086.0f;
                    arg2->act.unk34.y = 0.0f;
                    arg2->act.unk34.z = 630.0f;
                    arg2->unk54->unk1C = func_801496C8(8.341592789f);
                    break;
                case 2:
                    arg2->act.unk34.x = 1117.0f;
                    arg2->act.unk34.y = 0.0f;
                    arg2->act.unk34.z = 636.0f;
                    arg2->unk54->unk1C = func_801496C8(4.271592617f);
                    break;
                case 3:
                    arg2->act.unk34.x = -1092.0f;
                    arg2->act.unk34.y = 0.0f;
                    arg2->act.unk34.z = -623.0f;
                    arg2->unk54->unk1C = func_801496C8(7.341592789f);
                    break;
                case 4:
                    arg2->act.unk34.x = 1110.0f;
                    arg2->act.unk34.y = 0.0f;
                    arg2->act.unk34.z = -631.0f;
                    arg2->unk54->unk1C = func_801496C8(5.231592655f);
                    break;
                case 5:
                    arg2->act.unk34.x = -10.0f;
                    arg2->act.unk34.y = 0.0f;
                    arg2->act.unk34.z = -1250.0f;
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
            if (D_801E7530[0].unk01 == 0x29) {
                arg2->unk54->unk04.y = 0.0f;
            } else {
                arg2->unk54->unk04.y = 195.0f;
            }
            arg2->unk54->unk04.z = 169.0f;
            func_801490AC(&arg2->unk54->unk04.x, &arg2->unk54->unk04.x, arg2->unk54->unk1C);
            arg2->unk54->unk04.x += arg2->act.unk34.x;
            arg2->unk54->unk04.y += arg2->act.unk34.y;
            arg2->unk54->unk04.z += arg2->act.unk34.z;
            arg2->unk54->unk02 = 0x41;
            D_8028F8E0.unk34 = arg2->unk54->unk04;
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
        arg2->unk3C->unk0C = *(Vec3f *)&arg2->act.unk34.x;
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
            arg2->unk74[0] = 1;
        }
        if (sp18[0] & 2) {
            arg2->unk74[1] = 1;
        }
        if (sp18[0] & 4) {
            arg2->unk74[2] = 1;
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
        memcpy(&arg2->act.unk70, *arg1, 4);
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
        arg2->unk28 = func_8013FCDC(0x4C, 1, "Plat_Orbit");
        memcpy(sp10, *arg1, 2);
        *arg1 += 2;
        arg2->unk28->unk04[(s16)sp10[0]] = 1;
        if (arg2->unk38 == 0 || arg2->unk38->numPoints < 2) {
            memcpy(&arg2->unk28->unk18[0], *arg1, 0xC);
            *arg1 += 0xC;
            memcpy(arg2->unk28, *arg1, 4);
            *arg1 += 4;
        } else {
            func_80139D70(sprintf(D_8025D578, "WARNING!! Platform %d cannot orbit - more than one point specified\n", D_802904D0.count));
        }
        j = 0;
        for (i = 0; i < 3; i++) {
            if (arg2->unk28->unk04[i] == 0) {
                sp20[j] = (&arg2->act.unk34.x)[i] - arg2->unk28->unk18[i];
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
            func_80139D70(sprintf(D_8025D578, "WARNING!! Platform %d cannot ORBITPAUSE - ORBITFLIP already specified\n", D_802904D0.count));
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
            func_80139D70(sprintf(D_8025D578, "WARNING!! Platform %d cannot ORBITFLIP - ORBITPAUSE already specified\n", D_802904D0.count));
        }
        return 1;
    }
    return 0;
}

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
            arg2->unk2C = func_8013FCDC(0x98, 1, "Plat_Spin");
        } else {
            func_80139D70(sprintf(D_8025D578, "Plat already has spin\n"));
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
        arg2->act.unk28 |= 0x4000;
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
            func_80139D70(sprintf(D_8025D578, "WARNING!! Platform %d cannot SPINPAUSE - SPINFLIP already specified\n", D_802904D0.count));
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
            func_80139D70(sprintf(D_8025D578, "WARNING!! Platform %d cannot SPINFLIP - SPINPAUSE already specified\n", D_802904D0.count));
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
            arg2->unk2C = func_8013FCDC(0x98, 1, "Plat_Spin");
        } else {
            func_80139D70(sprintf(D_8025D578, "Plat already has spin\n"));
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
            arg2->unk2C = func_8013FCDC(0x98, 1, "Plat_Spin");
        } else {
            func_80139D70(sprintf(D_8025D578, "Plat already has spin\n"));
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
            arg2->unk2C = func_8013FCDC(0x98, 1, "Plat_Spin");
        } else {
            func_80139D70(sprintf(D_8025D578, "Plat already has spin\n"));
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
                arg2->unk2C = func_8013FCDC(0x98, 1, "Plat_Spin");
            } else {
                func_80139D70(sprintf(D_8025D578, "Plat already has spin\n"));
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
                arg2->unk2C = func_8013FCDC(0x98, 1, "Plat_Spin");
            } else {
                func_80139D70(sprintf(D_8025D578, "Plat already has spin\n"));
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
            arg2->unk2C = func_8013FCDC(0x98, 1, "Plat_Spin");
        } else {
            func_80139D70(sprintf(D_8025D578, "Plat already has spin\n"));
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
        sp58.y = -arg2->unk08.y;
        sp58.z = 0.0f;
        func_8014915C(&sp58, &sp58, arg2->unk2C->unk30, ((s8 *)sp48)[1]);
        sp68 = sp58;
        sp68.x = sp68.x * 0.82;
        sp68.y = sp68.y * 0.82;
        sp68.z = sp68.z * 0.82;
        sp58.x += arg2->act.unk34.x;
        sp58.y += arg2->act.unk34.y;
        sp58.z += arg2->act.unk34.z;
        sp68.x += arg2->act.unk34.x;
        sp68.y += arg2->act.unk34.y;
        sp68.z += arg2->act.unk34.z;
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

s32 func_801884A4(s16 arg0, u8 **argPtr, Plat *actor) {
    u16 sp18[8];
    f32 sp28[6];
    u8 **arg1 = argPtr;
    Plat *arg2 = actor;

    if (arg0 == 0xC1) {
        memcpy(sp18, *arg1, 6);
        *arg1 += 6;
        arg2->unk164.unk12 = sp18[0];
        arg2->unk164.unk04 = (s16)sp18[1];
        arg2->unk164.unk0C = (s16)sp18[1];
        arg2->unk164.unk10 = sp18[2];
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
                arg2->unk2C = func_8013FCDC(0x98, 1, "Plat_Spin");
            } else {
                func_80139D70(sprintf(D_8025D578, "Plat already has spin\n"));
                func_8013FBC0(arg2->unk2C, 0x98);
            }
            memcpy(&arg2->unk2C->unk6C, *arg1, 4);
            *arg1 += 4;
            memcpy(&arg2->unk2C->unk1C, *arg1, 4);
            *arg1 += 4;
            arg2->unk14 |= 0x1000;
            arg2->unk2C->unk68[1] = 1;
            arg2->unk2C->unk04.b[1] = 1;
            arg2->unk2C->unk5C[1] = arg2->unk2C->unk38[1] =
                func_801496C8(func_80147460(arg2->unk38->points[0]->x - arg2->unk38->points[1]->x,
                                            arg2->unk38->points[0]->z - arg2->unk38->points[1]->z));
        } else {
            func_80139D70(sprintf(D_8025D578, "WARNING!! Cannot have LOOKATPOINT without PLATFORM\n"));
        }
        return 1;
    }
    if (arg0 == 0x5F) {
        if (arg2 != NULL) {
            if (arg2->unk2C == NULL) {
                arg2->unk2C = func_8013FCDC(0x98, 1, "Plat_Spin");
            } else {
                func_80139D70(sprintf(D_8025D578, "Plat already has spin\n"));
                func_8013FBC0(arg2->unk2C, 0x98);
            }
            memcpy(&arg2->unk2C->unk6C, *arg1, 4);
            *arg1 += 4;
            memcpy(&arg2->unk2C->unk1C, *arg1, 4);
            *arg1 += 4;
            memcpy(&arg2->act.unk70, *arg1, 4);
            *arg1 += 4;
            memcpy(&arg2->unk2C->unk34, *arg1, 4);
            *arg1 += 4;
            if (arg2->unk2C->unk34 != 0.0f) {
                arg2->unk2C->unk68[2] = 1;
            }
            arg2->unk14 |= 0x3000;
            arg2->unk2C->unk68[1] = 1;
            arg2->unk2C->unk68[0] = 1;
            arg2->unk2C->unk04.b[1] = 1;
            arg2->unk2C->unk5C[1] = arg2->unk2C->unk38[1] =
                func_801496C8(func_80147460(arg2->unk38->points[0]->x - arg2->unk38->points[1]->x,
                                            arg2->unk38->points[0]->z - arg2->unk38->points[1]->z));
        } else {
            func_80139D70(sprintf(D_8025D578, "WARNING!! Cannot have GOFORWARDS without PLATFORM\n"));
        }
        return 1;
    }
    if (arg0 == 0xA6) {
        f32 temp;

        memcpy(&arg2->act.unk34, *arg1, 0xC);
        *arg1 += 0xC;
        temp = D_801EFCF4;
        if (arg2->unk20 != NULL) {
            arg2->act.unk34.x += arg2->unk20->act.unk34.x;
            arg2->act.unk34.y += arg2->unk20->act.unk34.y;
            arg2->act.unk34.z += arg2->unk20->act.unk34.z;
        }
        arg2->act.unk40 = arg2->act.unk34;
        func_8017D21C(arg2, temp);
        return 1;
    }
    if (arg0 == 0x6B) {
        memcpy(sp18, *arg1, 2);
        *arg1 += 2;
        memcpy(sp28, *arg1, 0xC);
        *arg1 += 0xC;
        func_80182F64(arg2, sp28[0], sp28[1], sp28[2], (s16)sp18[0]);
        return 1;
    }
    if (arg0 == 0xA7) {
        memcpy(sp18, *arg1, 2);
        *arg1 += 2;
        arg2->unk38->unk57 = sp18[0];
        arg2->unk38->unk56 = sp18[0];
        arg2->act.unk34 = *(Vec3f *)arg2->unk38->points[(s16)sp18[0]];
        arg2->act.unk40 = arg2->act.unk34;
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
            arg2->unk38 = func_8013FCDC(0x5C, 1, "Plat_Path");
        }
        memcpy(&arg2->unk38->unk58, *arg1, 4);
        *arg1 += 4;
        return 1;
    }
    return 0;
}

s32 func_80188A5C(s16 arg0, u8 **arg1, Plat *arg2) {
    u16 sp18[8];
    Unk82 *p;
    s32 i;
    s32 j;
    u8 v;

    if (arg0 == 0xC0) {
        if (arg2->act.unkC8 != NULL) {
            if (arg2->act.unkC8->unk18 != NULL) {
                arg2->act.unkDC = func_8013FCDC(0x50, 1, "PlatAnim");
                func_80133900(&arg2->act);
            }
        }
        func_80133998(&arg2->act, 0, 1, 0, 0);
    }
    if (arg0 == 0xA4) {
        arg2->act.unk28 |= 0x200000;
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
        func_80141720(&arg2->act.unkE0);
        return 1;
    }
    if (arg0 == 0x65) {
        arg2->unk24 = func_8013FCDC(0x10, 1, "Plat_Dest");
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
        arg2->act.unk28 |= 1;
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
            for (j = 0; j < arg2->act.unkC8->unk0C->unk14->numPolys; j++) {
                /* (j << 7) - (j << 3) == j * 0x78.  Written with shifts because
                 * fold() canonicalises PLUS_EXPR(ptr, MULT_EXPR) by swapping the
                 * multiply to the front, which emits "addu $v0,$a0,$v0"; the ROM
                 * has "addu $v0,$v0,$a0". */
                ((PolyInfo *)((u8 *)arg2->act.unkE0 + ((j << 7) - (j << 3))))->unk74 = v;
            }
        } else {
            D_801EFCF0->unk24 = sp18[0];
        }
        return 1;
    }
    if (arg0 == 0x6F) {
        memcpy(&arg2->id, *arg1, 2);
        *arg1 += 2;
        return 1;
    }
    if (arg0 == 0x82) {
        p = func_8013FCDC(0xC, 1, "spike");
        p->unk08 = arg2;
        arg2->unk14 |= 4;
        p->unk00 = 0;
        func_80141720(&arg2->act.unkE0);
        func_8018E610(p);
    }
    if (arg0 == 0x79) {
        if (arg2->unk38 == NULL || arg2->unk38->numPoints == 0) {
            memcpy(&arg2->act.unkBC, *arg1, 0xC);
            *arg1 += 0xC;
        } else {
            func_80139D70(sprintf(D_8025D578, "WARNING!! Platform %d has scale after first point\n", D_802904D0.count));
        }
        return 1;
    }
    if (arg0 == 0x7A) {
        arg2->unk30 = func_8013FCDC(0x28, 1, "Plat_Str");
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

