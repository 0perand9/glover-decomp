#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* The model an actor draws (Actor.unkC8, `struct ActSkel` in
 * include/structs.h) and the mesh node at +0xC of it, as far as this file
 * reads them. They were here under seven names, one or two per function
 * (PathNode, Geom, MdlNode for the node; ActSkel, ActSkel, ActSkel,
 * ActSkel for the model); the members are the union, at the offsets those
 * had. */

typedef struct ObjPlane { f32 unk00; f32 unk04; u8 pad08[0x6C]; u8 unk74; u8 pad75[3]; } PolyInfo;


/* The motion-blur trail landOpPlatSpin hangs off a platform. Only the two
 * fields it touches are named; the rest is the 0x580 bytes the allocation
 * asks for. */

/* Tele points back at a Plat, so it is defined after Plat; Plat only needs
 * the incomplete tag for its 0x4C pointer. */
struct PlatTele;


/* "Plat_Tele" (0x18 bytes), landOpPlatAttach op 0x89. */

/* "Buzzer" (0x80 bytes) held in gLandBuzzer, landOpPlatAttach ops 0xB5/0xB6.
 * Same shape family as Vent (gLandVent) but a different, larger record, so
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

extern void func_8012ACE4(Cameo *c);

extern f32 func_801C4040(f32 a);
extern f32 func_801C6000(f32 a);


extern void ventUpdate(void *arg0);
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

/* gLandRestCount: the level-parse platform counter, a plain s16 scalar.
 * WHY scalar (it was u8[] with a "*(s16 *)" cast): landOpPlatAttach op 0x63
 * pre-increments it, and the ROM (0x80186F0C..) does
 *     lhu v0,%lo(D)(v0) ; addiu v0,1 ; lui at ; sh v0,%lo(D)(at)
 * -- two independent %hi/%lo address formations. "++*(s16 *)gLandRestCount"
 * makes cc1 save the cast pointer once (addiu v0,v0,%lo(D)) and go through
 * it, which is a different instruction sequence (measured: mismatch from
 * 0x80186F0C). Only an lvalue that IS the variable gives the ROM shape.
 * The other two users keep their exact codegen:
 *  - landLoad's "*(s16 *)gLandRestCount = 0" becomes "gLandRestCount = 0":
 *    a constant-address s16 store either way (one sh).
 *  - landOpPlatProps's byte address "&gLandRestCount[8]" becomes
 *    "(u8 *)&gLandRestCount + 8": the same symbol+8 address constant (it is the
 *    model-name buffer the TU also knows as gLandModelName).
 * Whole object re-measured: every byte outside landOpPlatAttach identical. */
/* THIS OBJECT'S UNINITIALISED GLOBALS: its .bss, vram [0x80297C00,
 * 0x80297C24), defined here in address order (their first declarations;
 * COMM_IN_ORDER keeps it; the header declares none of them): the puzzle,
 * action and condition being built and the garib group, two counters, the
 * model-name buffer the level script reads eight bytes into (on 8: the
 * word at 0x80297C14 is the ladder's pad), two more counters. Every word is
 * this object's alone (notes/DATA_HIGH_EXTENTS.md). */
Puzzle *gLandPuzzle;
Action *gLandAction;
Condition *gLandCondition;
GaribGp *gLandGaribGp;
s16 gLandRestCount;
s16 gLandRowId;
u8 gLandModelName[8];
s16 gCamColSphCount;
s16 gLandChainCount;
extern s16 gLandLastOp;

extern s32 sprintf(void *buf, void *fmt, ...);
extern void *memcpy(void *dst, void *src, s32 n);
extern f32   atan2Table(f32 y, f32 x);
extern f32   sqrtf(f32);
extern void  blurAdd(Blur *blur);
extern void blurStart(Blur *blur, Vec3f *arg1, Vec3f *arg2, u8 arg3, u8 arg4, u8 arg5, u8 arg6);

/* Forward declarations for functions defined in this file,
 * generated from the definitions so they cannot drift. */
s32 landOpCameo(s16 arg0, u8 **pp);
s32 landOpPlatMvSpn(s16 arg0, u8 **arg1, Plat *arg2);
s32 landOpPlatOrbit(s16 arg0, u8 **arg1, Plat *arg2);
s32 landOpPlatSpin(s16 arg0, u8 **arg1, Plat *arg2);
s32 landOpPlatPath(s16 arg0, u8 **argPtr, Plat *actor);
s32 landOpPlatProps(s16 arg0, u8 **arg1, Plat *arg2);

typedef struct Unk12 {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ u8  pad04[0x8];
} Unk12;

/* The rope records (Chain, include/structs.h; code_80179810.c defines the
 * table): landLoad clears ten of them; landOpPlatRow fills one per rope
 * and counts them in gLandChainCount. */

extern s32    D_801EFDD0;
extern Unk12  D_801EFDE4[];

extern void  func_801B6370(void);
/* Declared here rather than from <string.h>, and deliberately without
 * const/size_t: at -O2 this cc1 expands a standard-prototype memcpy()/
 * strlen() inline (lwl/lwr + swl/swr for a constant size), and the ROM
 * calls libc/string.c's out-of-line copy at 0x801D211C instead. A
 * prototype that conflicts with the builtin is what keeps the call. */
extern s32   strlen(u8 *s);
extern void  ventAdd(Vent *vent);
extern s32   crcString(char *name);
extern f32   func_801570AC(MdlMesh *arg0, Vec3f *arg1, PolyInfo *arg2, Vec3f *arg3, Quat *arg4, s32 arg5);
extern f32 func_8015B524(void *arg0, void *arg1, void *arg2, void *arg3);
extern void  garibGpRemove(GaribGp *g);

extern s32 landOpScenery(s16 arg0, u8 **pp);
extern s32 landOpPuzzle(s16 arg0, u8 **pp);
extern s32 landOpGarib(s16 arg0, u8 **pp);
extern s32 landOpPlatAttach(s16 arg0, u8 **pp, Plat *plat);
extern s32 landOpPlatRow(s16 arg0, u8 **pp);

/* Globals and callees only landOpPlatAttach (so far) uses from this file. */
extern u8      D_801EAA55[];
extern void    buzzerAdd(Buzzer *arg0);
/*
 * The current Plat_Rest platform, 0x802900E0, is D_8028FBD8.unk508 (Unk5AC,
 * include/structs.h); this file declared it as a one-field struct `CurPlat` of its
 * own. What follows is the measurement that it MUST be MEM_IN_STRUCT_P: a member of an
 * aggregate (or, equivalently for codegen, an array element -- Plat *D_802900E0[]
 * with [0] also scores 1033/1033, file v_array.c).
 *
 * WHY THIS IS THE CORRECT SHAPE, not an aliasing trick -- three ROM sites in three
 * TUs, each discriminating, each reproduced with cc1-sn0001 -O2 -G0 on a minimal
 * probe of the ROM block (probes: ws/probe_8012643C.c, ws/probe_8017E49C.c):
 *
 *                                          plain   volatile  struct  array
 *   landOpPlatAttach (this; code_80182090)      X        X        OK      OK
 *     ROM: sw s1,D ; lw v0,0x54(s1) ; sw zero,4(v0) ; lb ...
 *     plain/volatile: the store has no dependents (true_dependence clause 2
 *     exempts plain-fixed store vs mem/s-varying load) so it sinks below the lw/lb.
 *   func_8012643C @0x80127818 (code_8011C7F0)  X        OK       OK      OK
 *     ROM: lw a2,D_801F8454 ; sw a2,D ; lw v0,D ; lw v1,0x54(v0) ; li 0x41 ; sh 2(v1)
 *     i.e. "D = E; D->unk54->unk02 = 0x41;" with D RE-LOADED right after the store.
 *     plain: cse forwards the stored register (no reload) and the store sinks
 *     to the bottom of the block. Only volatile or /s gives store+reload.
 *   platRestSequence @0x8017E730 (code_80179810)  X        X        OK      OK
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
 * The object's extent was not determined from this file (the only matched neighbour
 * access, "D_802900E8 = 0;" in func_801ADFC8, sits alone in its block after a call and
 * cannot discriminate); it is Unk5AC's, derived in src/code_80165340.c, and 0x802900E8
 * and 0x802900F0 are its unk510 and unk518.
 */

/* This object owns ROM 0x9BA0..0xA4F0 of .rodata (rcsid run 35), so every byte
 * of that run has to be emitted from this file in ascending rodata address
 * order. The run opens with the unreferenced "$Revision:" rcsid pair every
 * source file in this ROM emits, written as the two `#ident` lines it came
 * from: cc1 puts them at the head of .rdata, unlabelled and unaligned
 * (src/code_80133E60.c has the measurement, notes/STITCH_FREE.md the recipe).
 * They have to stay ahead of everything in this file that emits rodata. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* THIS OBJECT'S INITIALISED GLOBALS: its .data, vram [0x801EFCC0,
 * 0x801EFD44), DEFINED here in the ROM's order (glover.yaml;
 * notes/DATA_HIGH_EXTENTS.md has the extent's evidence, notes/STITCH_FREE.md
 * the rules). The order of the definitions from here to the end of
 * gPowerUpModels is the layout. Every one is zero but gSavedBallLevel.
 *
 * The level script's player start (op 1, landRead reads twelve bytes
 * into it), the ball's position as placed, and the player's checkpoint
 * position (include/variables.h declares the last two). */
Vec3f gPlayerStart = { 0.0f, 0.0f, 0.0f };
Vec3f gBallStart = { 0.0f, 0.0f, 0.0f };
Vec3f gSavedBallPos = { 0.0f, 0.0f, 0.0f };
/* UNKNOWN. A zero word nothing in the ROM references; defined as bytes
 * because gLandVent's address depends on them, the type is not known. */
u8 D_801EFCE4[4] = { 0, 0, 0, 0 };
/* The level's "Vent", "Cameo" and the actor the level's mesh came from. */
Vent *gLandVent = NULL;
Cameo *gLandCameo = NULL;
Actor *gLandActor = NULL;
/* Copied from the level script by op 0xB7 (four bytes). */
f32 gLandPlatLift = 0.0f;
/* The checkpoint state: whether the ball is placed, how it was placed and
 * the level the checkpoint was taken in (-1: none). include/variables.h
 * declares the three. */
s32 D_801EFCF8 = 0;
s32 D_801EFCFC = 0;
s32 gSavedBallLevel = -1;
/* The level's "Buzzer" (landOpPlatAttach's ops 0xB5/0xB6). */
Buzzer *gLandBuzzer = NULL;
/* The power-up model names, indexed by the pickup's kind (code_8018B310's
 * powerUpLoadModel and collectNew read it). It is this file's initialised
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
u8 *gPowerUpModels[15] = {
    "rblades.ndo", "death.ndo", "frogspell.ndo",
    "sticky.ndo", "hercules.ndo", "fast.ndo",
    "blades.ndo", "bowling.ndo", "power.ndo",
    "bearing.ndo", "beach.ndo", "",
    "", "boomer.ndo", "vanish.ndo"
};

void landLoad(s32 arg0) {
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
    GaribGp *g;
    GaribGp *nextG;
    Actor *actor;
    Actor *nextActor;
    Collect *sh;
    Tip *dc;
    Garib *n;
    s32 i;
    s16 op;
    f32 maxDist;
    s32 numPolys;

    gLandRowId = 10000;
    gLandChainCount = 0;
    /* gLandRestCount is the s16 platform counter landOpPlatAttach bumps (see its
     * declaration for why it is a scalar). */
    gLandRestCount = 0;
    D_801EFCFC = 0;
    D_801EFDD0 = 0;
    D_8028FBD8.unk518 = 0;
    D_801F19BC = 0;
    D_801F19B8 = 0;
    if (arg0 == 0x2A && gSavedBallLevel >= 0x2A) {
        gSavedBallLevel = arg0;
    }
    if (gSavedBallLevel == arg0) {
        D_8029F978.unk34 = gSavedBallPos;
        D_801EFCF8 = 0;
        D_801EFCFC = 0;
    } else if (gSavedBallLevel != -1) {
        D_801EFCFC = 2;
        D_8029F978.unk34.x = 0.0f;
        D_8029F978.unk34.z = 0.0f;
        gBallStart.x = 0.0f;
        gBallStart.z = 0.0f;
        D_8029F978.unk2C = 0;
        D_801EFCF8 = 0;
        D_8029F978.unk34.y = -5000.0f;
        gBallStart.y = -5000.0f;
    } else {
        D_801EFCF8 = 1;
    }
    if (arg0 == 9) {
        gSavedBallLevel = -1;
        D_801EFCF8 = 1;
    }

    p = func_80152498(arg0);
    for (i = 0; i < 10; i++) {
        memZero(&gPlatChains[i], 0x10);
    }
    collectListInit();
    func_801B6370();
    if (p == NULL) {
        return;
    }
    sp3C = (PolyInfo *)p;
    p = p + 4;
    debugPrint(sprintf(gDebugBuf, "\nParsing landscape file %s\n", p));
    p += strlen(p) + 1;

    /* plat is only given a value by the platform opcodes (0x62/0x5D); the
     * handlers receive whatever it last held, and the script format
     * guarantees a platform comes before anything that needs one. The ROM
     * does the same: the register carrying plat is passed uninitialised on
     * the first iteration. */
    op = *(u16 *)p;
    while (op != 0x7D00) {
        p += 2;
        if (gGameState[0].mode == 0xD) {
            break;
        }
        if (!landOpScenery(op, &p) && !landOpCameo(op, &p) && !landOpPuzzle(op, &p) &&
            !landOpGarib(op, &p) && !landOpPlatMvSpn(op, &p, plat) &&
            !landOpPlatAttach(op, &p, plat) && !landOpPlatOrbit(op, &p, plat) &&
            !landOpPlatSpin(op, &p, plat) && !landOpPlatPath(op, &p, plat) &&
            !landOpPlatProps(op, &p, plat) && !landOpPlatRow(op, &p)) {
        if (op == 0xA2) {
            gLandLastOp = 0xA2;
            gLandVent = jalloc(0x70, 1, "Vent");
            landRead(&gLandVent->unk08, &p, 2);
            landRead(&gLandVent->unk0A, &p, 2);
            landRead(sp18, &p, 2);
            if (sp18[0] != 0) {
                gLandVent->unk44 = platFind(sp18[0]);
            }
            landRead(&gLandVent->unk38, &p, 0xC);
            landRead(&gLandVent->unk2C, &p, 0xC);
            gLandVent->unk0D = 1;
            switch (gLandVent->unk08) {
            case 9:
                gLandVent->unk0C = 0x18;
                break;
            case 0:
                gLandVent->unk0C = 4;
                if (gLandVent->unk44 != NULL) {
                    gLandVent->unk64.x = gLandVent->unk38.x + gLandVent->unk44->act.unk34.x;
                    gLandVent->unk64.y = gLandVent->unk38.y + gLandVent->unk44->act.unk34.y;
                    gLandVent->unk64.z = gLandVent->unk38.z + gLandVent->unk44->act.unk34.z;
                } else {
                    gLandVent->unk64 = gLandVent->unk38;
                }
                func_801785E0(gLandVent->unk48, 0x24, 0x64, &gLandVent->unk64, 0x64);
                break;
            case 1:
            case 2:
                gLandVent->unk0C = 5;
                break;
            case 3:
                gLandVent->unk0C = 0x11;
                break;
            case 4:
                gLandVent->unk0C = 0x12;
                break;
            case 5:
                gLandVent->unk0C = 0x13;
                break;
            case 6:
                gLandVent->unk0C = 0x14;
                break;
            case 7:
                gLandVent->unk0C = 0x15;
                break;
            case 10:
                gLandVent->unk0C = 0xD;
                break;
            }
            ventAdd(gLandVent);
        } else if (op == 0xA3) {
            landRead(&gLandVent->unk10[gLandVent->unk0F], &p, 2);
            landRead(&gLandVent->unk1C[gLandVent->unk0F], &p, 2);
            if (gLandVent->unk0F == 0) {
                if (gLandVent->unk1C[0] == -1) {
                    gLandVent->unk0E = 1;
                }
                gLandVent->unk28 = gLandVent->unk10[0];
            }
            gLandVent->unk0F = gLandVent->unk0F + 1;
        } else if (op == 0x62) {
            gLandPlatLift = 0.0f;
            gLandLastOp = 0x62;
            plat = jalloc(0x180, 1, "Platform");
            platAdd(plat);
            func_80142700(&plat->act, 0);
            landRead(&sp24, &p, 4);
            landRead(gLandModelName, &p, 8);
            func_80151FD0(&plat->act.unkC8, sp24, gLandModelName, 1);
            if (sp24 == crcString("exitpost.ndo")) {
                plat->act.unk30 = 20.0f;
                func_80142700(&plat->act, 4);
                func_80133998(&plat->act, 0, 1, 0, 0);
                plat->act.unkBC.x = plat->act.unkBC.z = 1.5f;
                plat->act.unkBC.y = 2.0f;
            }
            numPolys = plat->act.unkC8->unk0C->unk14->count;
            plat->act.unkE0 = jalloc(numPolys * 0x78, 1, "Plat_Plane");
            plat->act.unk28 = 0x10004;
            plat->act.unk20 = 0x3B;
            func_8015C840(&plat->act);
            plat->act.unk9C = D_801ED3D0;
            plat->act.unk70 = 1.0f;
        } else if (op == 0x5D) {
            plat = jalloc(0x180, 1, "Platform");
            plat->act.unk9C = D_801ED3D0;
            platAdd(plat);
            plat->act.unk20 = 0x3B;
            plat->unk14 |= 0x80;
            func_80142700(&plat->act, 0);
            plat->act.unk70 = 1.0f;
        } else if (op == 0x83) {
            landRead(&sp28, &p, 2);
            landRead(sp18, &p, 2);
            landRead(&sp2C, &p, 4);
            landRead(&sp30, &p, 4);
            landRead(&sp34, &p, 4);
            landRead(&sp38, &p, 4);
            func_80191640(sp28, sp2C, sp30, sp34, sp18[0], sp38);
            D_802996E8[D_801F0198 - 1].ai.unk1AC.size.x = -1.0f;
            if (D_801EFDE4[sp28].unk00 & 0x40) {
                gGaribTotal = gGaribTotal + 1;
            }
        } else if (op == 0xA1) {
            landRead(&D_802996E8[D_801F0198 - 1].ai.unk1AC, &p, 0x18);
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

    jfree(&sp3C);
    if (gGameState[0].mode == 0xD) {
        return;
    }

    for (actor = D_8026A148.sentinel.unk00; actor != &D_8026A148.sentinel; actor = nextActor) {
        nextActor = actor->unk00;
        if (actor->unk20 == 0x3C || actor->unk20 == 0x3E) {
            numPolys = actor->unkC8->unk0C->unk14->count;
            if (numPolys > 0) {
                actor->unkE0 = jalloc(numPolys * 0x78, 1, "Obj_Planes");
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
                    jfree(&actor->unkE0);
                }
            } else {
                debugPrint(sprintf(gDebugBuf, "WARNING - zero poly object %s\n\n",
                                            actor->unkC8->unk0C->name));
                func_801627AC(actor);
            }
        }
    }

    for (plat = gPlatList.sentinel.unk00; plat != &gPlatList.sentinel; plat = plat->unk00) {
        if (plat->unk14 & 0x20000) {
            plat->unk14 &= ~0x20000;
        } else if (plat->unk38 == 0 && plat->unk2C == 0 && plat->unk28 == 0 &&
                   plat->unk40 == 0 && plat->unk30 == 0 && plat->unk34 == 0 &&
                   plat->unk3C == 0 && plat->unk20 == 0) {
            plat->unk14 |= 0x20000;
        }
    }

    for (sh = gCollectList.sentinel.prev; sh != &gCollectList.sentinel; sh = sh->prev) {
        sh->act.unkCC->unk00 = func_8015B524(&sh->act.unk34, &sh->act.unkCC->unk04, &plat, 0);
    }

    for (g = gGaribGpList.sentinel.next; g != &gGaribGpList.sentinel; g = nextG) {
        nextG = g->next;
        if (g->list.count == 0) {
            garibGpRemove(g);
            jfree((PolyInfo **)&g);
        } else {
            g->unkC0.x = g->unkC0.y = g->unkC0.z = 0.0f;
            for (n = g->list.sentinel.next; n != &g->list.sentinel; n = n->next) {
                g->unkC0.x += n->unk18.unk0C.x;
                g->unkC0.y += n->unk18.unk0C.y;
                g->unkC0.z += n->unk18.unk0C.z;
                if (n->unk0D != 0) {
                    n->unk50 = func_8015B524(&n->unk18.unk0C, &n->unk54, &plat, 0);
                }
            }
            g->unkC0.x = g->unkC0.x * (1.0f / g->list.count);
            g->unkC0.y = g->unkC0.y * (1.0f / g->list.count);
            g->unkC0.z = g->unkC0.z * (1.0f / g->list.count);
            maxDist = 1.0f;
            for (n = g->list.sentinel.next; n != &g->list.sentinel; n = n->next) {
                f32 d = vec3Dist(&g->unkC0, &n->unk18.unk0C);
                if (maxDist < d) {
                    maxDist = d;
                }
            }
            g->unkCC = maxDist + 30.0f;
        }
    }

    for (dc = gTipList.sentinel.prev; dc != &gTipList.sentinel; dc = dc->prev) {
        dc->unk20 = func_8015B524(&dc->unk08, &dc->unk24, &plat, 0);
    }
}

void func_80182EB4(Plat *actor, u8 arg1) {
    s32 i;
    PolyInfo *p;

    for (i = 0; i < actor->act.unkC8->unk0C->unk14->count; i++) {
        p = &actor->act.unkE0[i];
        p->unk74 = arg1;
    }
}

void func_80182F0C(Actor *actor, u8 arg1) {
    s32 i;
    PolyInfo *p;

    for (i = 0; i < actor->unkC8->unk0C->unk14->count; i++) {
        p = &actor->unkE0[i];
        p->unk74 = arg1;
    }
}

void platAddPathPoint(Plat *plat, f32 x, f32 y, f32 z, s32 arg4) {
    if (plat->unk38 == NULL) {
        plat->unk38 = jalloc(0x5C, 1, "Plat_Path");
    }
    if (plat->unk38->numPoints < 20) {
        plat->unk38->unk54 = 1;
        if (plat->unk28 == 0) {
            plat->unk38->stops[plat->unk38->numPoints] = jalloc(0x18, 1, "Path_Point");
            if (arg4 == 0) {
                plat->unk38->stops[plat->unk38->numPoints]->unk0C = 1;
            } else {
                plat->unk38->stops[plat->unk38->numPoints]->unk0C = arg4;
            }
            plat->unk38->stops[plat->unk38->numPoints]->pos.x = x;
            plat->unk38->stops[plat->unk38->numPoints]->pos.y = y;
            plat->unk38->stops[plat->unk38->numPoints]->pos.z = z;
            plat->unk38->numPoints = plat->unk38->numPoints + 1;
            if (plat->unk38->numPoints == 1) {
                platPlace(plat, plat->unk38->stops[0], 0);
                plat->unk38->unk50 = arg4;
                if (plat->unk38->unk50 == 0) {
                    plat->unk38->unk50 = plat->unk38->unk50 + 1;
                }
            }
        } else {
            debugPrint(sprintf(gDebugBuf, "WARNING!! Platform %d cannot follow path - it is an orbiter\n", gPlatList.count));
        }
    } else {
        debugPrint(sprintf(gDebugBuf, "WARNING!! Platform %d has too many POINTS!\n", gPlatList.count));
    }
}

void platPlace(Plat *actor, Vec3f *pos, f32 arg2) {
    actor->act.unk34 = *pos;
    if (actor->unk20 != NULL) {
        actor->act.unk34.x += actor->unk20->act.unk34.x;
        actor->act.unk34.y += actor->unk20->act.unk34.y;
        actor->act.unk34.z += actor->unk20->act.unk34.z;
    }
    actor->act.unk40 = actor->act.unk34;
    platSetupPlanes(actor, arg2);
}

/* `inline` (non-static, so this out-of-line copy is still emitted at this
 * position for the callers ABOVE, which cannot inline a not-yet-defined
 * function): landOpGarib below calls it for every stream read, and only the
 * inlined expansion reproduces that function's ROM shape -- inlining passes
 * the destination as an EXPAND_SUM sum straight into $a0 instead of through a
 * cse-shareable pseudo (see the comment at landOpGarib).  landOpScenery
 * below is the same: sixty-one reads, every one a call of this. */
inline void landRead(void *dst, u8 **pp, s32 n) {
    memcpy(dst, *pp, n);
    *pp = *pp + n;
}

/* `inline` for the same reason as landRead above, and the ROM shows it
 * without help: nothing in the game calls this (there is no `jal` to
 * 0x80183240), and its body stands three times in landOpScenery below, the
 * only function that uses it. */
inline void landActorSetup(Actor *actor, s32 arg1, f32 x, f32 y, f32 z, s32 arg5) {
    func_80151FD0(&actor->unkC8, arg1, gLandModelName, 1);
    if (actor->unkC8 != NULL) {
        func_80142700(actor, arg5);
        actor->unk34.x = x;
        actor->unk34.y = y;
        actor->unk34.z = z;
        actor->unkBC.x = actor->unkBC.y = actor->unkBC.z = 1.0f;
        actor->unk9C = D_801ED3D0;
        if (!(actor->unk28 & 4)) {
            if (actor->unkC8->unk0C->unk14->count == 0) {
                actor->unk28 |= 4;
            }
        }
    }
}

/* The case bodies come out in source order while the jump table is indexed by
 * case number, so the ROM's layout -- 0, 1, 5, 2, 3, 4, 6 -- is the order the
 * original wrote them in. */
s32 landOpCameo(s16 arg0, u8 **pp) {
    u8 *inst;
    Cameo *c;

    if (arg0 == 0xAA) {
        gLandCameo = jalloc(0x60, 1, "Cameo");
        func_8012ACE4(gLandCameo);
        return 1;
    }
    if (arg0 != 0xAB) {
        return 0;
    }
    inst = jalloc(0x1C, 1, "CameoInst");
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
    c = gLandCameo;
    c->list[c->count] = inst;
    c->count = c->count + 1;
    return 1;
}

/* What landOpScenery builds or fills in, each as far as it does. */

/* src/code_8011C7F0.c's Joint, what D_801E76B0 points to and a mesh node's
 * unk3C: a camera collision sphere. */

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

/* A save slot (src/code_80132940.c's), six of them at 0x801EAA44. */

extern Fog    D_801ED400;
extern u8     D_801ED40C[][4];
extern Hit  D_801F95C8;
extern Hit  D_801F95F0;

extern void func_80178B6C(s32 arg0, s32 arg1, Vec3f *arg2, s16 arg3, s16 arg4, s16 arg5, s16 arg6, s16 arg7,
                          s16 arg8, f32 arg9);
extern void tipAdd(Tip *tip);
extern void func_801890EC(LightNode *l, u8 r, u8 g, u8 b, u8 r2, u8 g2, u8 b2, f32 u, f32 v, f32 rate);
extern void func_80188FD8(LightNode *l);
extern MdlNode *func_80152220(MdlNode *arg0, s32 arg1);
extern void windAdd(Wind *w);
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
 * forms `&sp38`, `&gPlayerStart` and `&D_801ED400` afresh at each use where a
 * hand-written `memcpy(dst, *pp, n); *pp += n;` shares one pseudo across
 * the call. Every stream read here is a call of landRead, the file's
 * own read-and-advance function defined above, and the three model set-ups
 * are calls of landActorSetup, also defined above; both are expanded in
 * line. Expansion hands the destination to memcpy as a constant sum and not
 * through a pseudo, so there is nothing for cse to share -- the mechanism
 * landOpGarib's note describes. landActorSetup has no caller left in the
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
 *    then `gCamColSphCount++` is 1116.
 *  - case 0x99's level test is a range (`lbu`, `sltiu` at 0x80184718, where
 *    every other read of the level here is `lb`); `< 8` alone is 1149.
 *  - case 0x99 counts in sp58, the word the model key is read into in the
 *    actor cases (0x58($sp) at 0x801847AC..0x801847C8); a counter of its
 *    own is 1121.
 *  - `else if (arg0 == 0x92)` tests again (0x80183F24); a plain else is
 *    1107.
 * The function builds the same 1160 words at -O3 with the two `inline`
 * keywords deleted. */
s32 landOpScenery(s16 arg0, u8 **pp) {
    s16 sp28[8];
    Vec3f sp38;
    f32 sp48;
    f32 sp4C;
    f32 sp50;
    s32 sp54;
    s32 sp58;
    Tip *tip;
    LightNode *light;
    MdlNode *mesh;
    Actor *act;
    Wind *wind;
    Water *water;
    ObjC *bd;

    if (arg0 == 0xBD) {
        landRead(sp28, pp, 6);
        if (gGameState[0].mode != 0xF) {
            func_80178A58(sp28[0], sp28[1], sp28[2]);
        }
        return 1;
    }
    if (arg0 == 0xBE) {
        landRead(sp28, pp, 0x10);
        landRead(&sp38, pp, 0xC);
        landRead(&sp48, pp, 4);
        if (gGameState[0].mode != 0xF) {
            func_80178B6C(sp28[0], sp28[1], &sp38, sp28[2], sp28[3], sp28[4], sp28[5], sp28[6], sp28[7], sp48);
        }
        return 1;
    }
    if (arg0 == 0xA9) {
        landRead(&D_801ED680, pp, 4);
        return 1;
    }
    if (arg0 == 0xBB) {
        landRead(&sp48, pp, 4);
        landRead(&sp4C, pp, 4);
        landRead(&sp50, pp, 4);
        landRead(sp28, pp, 2);
        tip = jalloc(sizeof(Tip), 1, "tip");
        tip->unk14 = 0;
        tip->unk18 = sp28[0];
        if (gSaveSlots[gSaveSlotIndex].unk11 == 0 && tip->unk18 == 0xE) {
            tip->unk18 = 0x20;
        }
        tip->unk08.x = sp48;
        tip->unk08.y = sp4C;
        tip->unk08.z = sp50;
        tip->unkB0 = randInt(100);
        tip->unk78.unk21 |= 1;
        tip->unk2C = 0xFF;
        if (gSaveSlots[gSaveSlotIndex].unk11 != 0 || tip->unk18 != 0x1F) {
            tipAdd(tip);
            tip->unk78.unk08 = gTipSprites[0];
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
        landRead(sp28, pp, 6);
        landRead(&sp48, pp, 4);
        landRead(&sp4C, pp, 4);
        light = jalloc(sizeof(LightNode), 1, "Light");
        func_801890EC(light, sp28[0], sp28[1], sp28[2], sp28[0], sp28[1], sp28[2], sp48, sp4C, 1.0f);
        func_80188FD8(light);
        light->unk0A = -1;
        light->unk09 = 0;
        light->unk54 = 0.2f;
        return 1;
    }
    if (arg0 == 0x98) {
        landRead(sp28, pp, 6);
        func_801891E4(&D_802991A0, sp28[0], sp28[1], sp28[2]);
        return 1;
    }
    if (arg0 == 1) {
        landRead(&gPlayerStart, pp, 0xC);
        D_802902D8.unk34 = gPlayerStart;
        return 1;
    }
    if (arg0 == 2) {
        landRead(sp28, pp, 2);
        if (gSavedBallLevel != gGameState[0].level) {
            if (sp28[0] != 2 || gSaveSlots[gSaveSlotIndex].unk12 == gSaveSlots[gSaveSlotIndex].unk13) {
                landRead(&gBallStart, pp, 0xC);
                if (sp28[0] == 3 || (gSavedBallLevel != -1 && gSavedBallLevel != gGameState[0].level)) {
                    D_801EFCFC = 2;
                } else {
                    D_801EFCFC = sp28[0];
                }
                D_8029F978.unk34 = gBallStart;
                D_801EFCF8 = 0;
                D_8029F978.unk2C = NULL;
            }
        }
        if (gGameState[0].level == 0x2A && D_801EFCFC == 0) {
            D_801EFCF8 = 1;
        }
        return 1;
    }
    if (arg0 == 3) {
        landRead(&D_8028F8E0.unk34, pp, 0xC);
        landRead(&D_8028F8E0.unk78, pp, 8);
        D_8028F9C8.unk004.unk34 = D_802902D8.unk34;
        return 1;
    }
    if (arg0 == 0xA5) {
        landRead(&D_801ED400.enable, pp, 1);
        landRead(&D_801ED400.r, pp, 1);
        landRead(&D_801ED400.g, pp, 1);
        landRead(&D_801ED400.b, pp, 1);
        landRead(&D_801ED400.min, pp, 2);
        landRead(&D_801EC7DA, pp, 2);
        func_80181DC8(&D_801ED400.r, &D_801ED400.g, &D_801ED400.b);
        D_8028D7E0 = D_801ED400;
        return 1;
    }
    if (arg0 == 0xBF) {
        landRead(sp28, pp, 2);
        landRead(&sp54, pp, 4);
        mesh = func_80152220(gLandActor->unkC8->unk0C, sp54);
        if (sp28[0] == 0) {
            D_801E76B0 = jalloc(10 * sizeof(Hit), 1, "CamColSph");
            gCamColSphCount = 0;
            mesh->unk3C = &D_801F95C8;
            D_801F95C8.unk00.x = D_801F95C8.unk00.y = D_801F95C8.unk00.z = 0.0f;
        } else if (sp28[0] == 1) {
            mesh->unk3C = &D_801F95F0;
            mesh->unk3C->unk00.x = 0.0f;
            mesh->unk3C->unk00.y = 0.0f;
            mesh->unk3C->unk00.z = 100.0f;
        } else {
            mesh->unk3C = &D_801E76B0[gCamColSphCount++];
            mesh->unk3C->unk00.x = 0.0f;
            mesh->unk3C->unk00.y = 0.0f;
            mesh->unk3C->unk00.z = 0.0f;
        }
        mesh->unk3C->flags = 0x10;
        mesh->unk3C->unk18 = 0;
    }
    if (arg0 == 0x91 || arg0 == 0x92 || arg0 == 0xBC) {
        if (arg0 == 0x91 || arg0 == 0xBC) {
            act = jalloc(sizeof(Actor), 1, "Bkg_Actor");
            act->unk28 = 0x10004;
            gLandLastOp = arg0;
            gLandActor = act;
        } else if (arg0 == 0x92) {
            act = jalloc(sizeof(Actor), 1, "Land_Actor");
            act->unk28 = 0x10000;
            gLandLastOp = 0x92;
            gLandActor = act;
        }
        landRead(&sp58, pp, 4);
        landRead(gLandModelName, pp, 8);
        landRead(&sp48, pp, 4);
        landRead(&sp4C, pp, 4);
        landRead(&sp50, pp, 4);
        if (arg0 == 0xBC) {
            act->unk20 = 0x3F;
            landActorSetup(act, sp58, sp48, sp4C, sp50, 4);
            if (gGameState[0].level < 0x2E && gGameState[0].level != 0x12) {
                func_80133998(act, 0, 1, 0, 1.0f);
            } else {
                func_80133998(act, 0, 0, 0, 1.0f);
            }
        } else {
            act->unk20 = 0x3C;
            landActorSetup(act, sp58, sp48, sp4C, sp50, 0);
        }
        func_8015C840(act);
        return 1;
    }
    if (arg0 == 0x93) {
        landRead(&sp38, pp, 0xC);
        func_8015C350(&gLandActor->unk9C, &sp38.x);
        return 1;
    }
    if (arg0 == 0x94) {
        landRead(&gLandActor->unkBC, pp, 0xC);
        return 1;
    }
    if (arg0 == 0x8C) {
        wind = jalloc(sizeof(Wind), 1, "Wind");
        landRead(&wind->unk00, pp, 0xC);
        landRead(&wind->unk0C, pp, 0xC);
        landRead(&wind->dir, pp, 0xC);
        landRead(&wind->unk28, pp, 4);
        landRead(&wind->unk2C, pp, 4);
        landRead(&wind->unk24, pp, 4);
        landRead(&wind->id, pp, 4);
        windAdd(wind);
        return 1;
    }
    if (arg0 == 0xA0) {
        water = jalloc(sizeof(Water), 1, "Water");
        landRead(&water->box.pos, pp, 0xC);
        landRead(&water->box.size, pp, 0xC);
        landRead(&water->unk30, pp, 4);
        landRead(&water->unk24.x, pp, 4);
        landRead(&water->unk24.z, pp, 4);
        landRead(&water->unk38, pp, 2);
        func_801B4030(water);
        water->unk34 = water->unk30;
        if (water->unk30 - 25.0f < water->box.pos.y) {
            water->box.pos.y = water->unk30 - 25.0f;
        }
        if (water->box.size.y < (water->unk30 + 25.0f) - water->box.pos.y) {
            water->box.size.y = (water->unk30 + 25.0f) - water->box.pos.y;
        }
        act = jalloc(sizeof(Actor), 1, "Wtr_Actor");
        act->unk20 = 0x3E;
        act->unk28 |= 0x10004;
        landRead(&sp58, pp, 4);
        landRead(gLandModelName, pp, 8);
        landRead(&sp48, pp, 4);
        landRead(&sp4C, pp, 4);
        landRead(&sp50, pp, 4);
        landActorSetup(act, sp58, sp48, sp4C, sp50, 0);
        func_8015C840(act);
        water->unk08 = act;
        act->unkC8->unk0C->flags.h.h32 |= 0x20;
        return 1;
    }
    if (arg0 == 0x99) {
        bd = jalloc(sizeof(ObjC), 1, "Backdrop");
        func_8014AA20(bd);
        landRead(&sp54, pp, 4);
        func_8014FCF8((void **)&bd->unk48, sp54, 1);
        bd->unk48->unk0E--;
        landRead(sp28, pp, 6);
        bd->unk0C = sp28[0];
        bd->unk10 = sp28[1];
        bd->unk54 = sp28[2];
        landRead(&bd->unk66, pp, 2);
        landRead(&bd->unk58, pp, 2);
        landRead(&bd->unk5A, pp, 2);
        landRead(&bd->unk5C, pp, 2);
        landRead(&bd->unk5E, pp, 2);
        landRead(&bd->unk62, pp, 2);
        landRead(&bd->unk64, pp, 2);
        landRead(sp28, pp, 2);
        if (gGameState[0].level >= 0 && gGameState[0].level < 8) {
            bd->unk6C = D_801ED40C[gGameState[0].level][0];
            bd->unk6D = D_801ED40C[gGameState[0].level][1];
            bd->unk6E = D_801ED40C[gGameState[0].level][2];
            bd->unk6F = 0xFF;
        } else {
            bd->unk6C = 0xFF;
            bd->unk6D = 0xFF;
            bd->unk6E = 0xFF;
            bd->unk6F = 0xFF;
        }
        if (sp28[0] != 0) {
            bd->unk08 = &D_8028F350.sentinel;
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



extern s32     condHasCamCond(s16 arg0);
extern s32     actionHasCamAction(s16 arg0);

s32 landOpPuzzle(s16 arg0, u8 **arg1) {
    s16 sp10[12];
    s16 *hdr;
    s32 type;
    s32 sub;

    if (arg0 == 4) {
        gLandPuzzle = puzzleNew();
        return 1;
    }
    if (arg0 == 5) {
        if (gLandPuzzle != NULL) {
            gLandPuzzle->unk08.unk14 = 0;
        } else {
            debugPrint(sprintf(gDebugBuf, "WARNING!! Cannot have an AND without a PUZZLE\n"));
        }
        return 1;
    }
    if (arg0 == 6) {
        if (gLandPuzzle != NULL) {
            gLandPuzzle->unk08.unk14 = 1;
        } else {
            debugPrint(sprintf(gDebugBuf, "WARNING!! Cannot have an OR without a PUZZLE\n"));
        }
        return 1;
    }
    if (arg0 == 7) {
        if (gLandPuzzle != NULL) {
            memcpy(&gLandPuzzle->unk08.unk16, *arg1, 2);
            *arg1 += 2;
        } else {
            debugPrint(sprintf(gDebugBuf, "WARNING!! Cannot have a NUMTIMES without a PUZZLE\n"));
        }
        return 1;
    }
    if (arg0 == 8) {
        if (gLandPuzzle != NULL) {
            memcpy(&gLandPuzzle->unk08.unk14, *arg1, 2);
            *arg1 += 2;
        } else {
            debugPrint(sprintf(gDebugBuf, "WARNING!! Cannot have an ANY without a PUZZLE\n"));
        }
        return 1;
    }
    if (arg0 == 0x95) {
        if (gLandPuzzle != NULL) {
            hdr = sp10;
            memcpy(hdr, *arg1, 2);
            *arg1 += 2;
            type = sp10[0];
            gLandCondition = jalloc(0x10, 1, "Condition");
            sub = type - 9;
            condListAdd(&gLandCondition->links, &gLandPuzzle->unk08);
            gLandCondition->unk08 = sub;
            if (condHasCamCond(sub)) {
                gLandCondition->unk0C = jalloc(0x24, 1, "CamCond");
                switch (type) {
                case 0x22:
                    memcpy(gLandCondition->unk0C->unk00, *arg1, 0xC);
                    *arg1 += 0xC;
                    memcpy(gLandCondition->unk0C->unk0C, *arg1, 0xC);
                    *arg1 += 0xC;
                    memcpy(&gLandCondition->unk0C->unk18, *arg1, 4);
                    *arg1 += 4;
                    break;
                case 0x23:
                case 0x25:
                case 0x27:
                    memcpy(gLandCondition->unk0C->unk00, *arg1, 0xC);
                    *arg1 += 0xC;
                    memcpy(gLandCondition->unk0C->unk0C, *arg1, 0xC);
                    *arg1 += 0xC;
                    break;
                case 0x24:
                case 0x26:
                case 0x28:
                    memcpy(gLandCondition->unk0C->unk00, *arg1, 0xC);
                    *arg1 += 0xC;
                    memcpy(&gLandCondition->unk0C->unk18, *arg1, 4);
                    *arg1 += 4;
                    break;
                case 0x29:
                    memcpy(gLandCondition->unk0C->unk00, *arg1, 0xC);
                    *arg1 += 0xC;
                    memcpy(gLandCondition->unk0C->unk0C, *arg1, 8);
                    *arg1 += 8;
                    break;
                }
            } else {
                memcpy(hdr, *arg1, 2);
                *arg1 += 2;
                gLandCondition->unk09 = sp10[0];
                memcpy(&gLandCondition->unk0A, *arg1, 2);
                *arg1 += 2;
            }
        } else {
            debugPrint(sprintf(gDebugBuf, "WARNING!! Cannot have a CONDITION without a PUZZLE\n"));
        }
        return 1;
    }
    if (arg0 == 0x96) {
        if (gLandPuzzle != NULL) {
            gLandAction = jalloc(0x28, 1, "Action");
            memcpy(sp10, *arg1, 2);
            *arg1 += 2;
            type = sp10[0];
            sub = type - 0x2D;
            gLandAction->unk0C = sub;
            gLandAction->unk08 = -1;
            actionListAdd(&gLandAction->links, &gLandPuzzle->unk20);
            if (actionHasCamAction(sub)) {
                gLandAction->unk24 = jalloc(0x18, 1, "CamAction");
                switch (type) {
                case 0x56:
                    memcpy(&gLandAction->unk14, *arg1, 0xA);
                    *arg1 += 0xA;
                    break;
                case 0x55:
                    memcpy(&gLandAction->unk24->unk00, *arg1, 4);
                    *arg1 += 4;
                    break;
                case 0x54:
                    memcpy(sp10, *arg1, 0x10);
                    *arg1 += 0x10;
                    memcpy(&gLandAction->unk24->unk00, *arg1, 0xC);
                    *arg1 += 0xC;
                    gLandAction->unk14.w[0] = sp10[0];
                    gLandAction->unk14.w[1] = sp10[1];
                    gLandAction->unk14.w[2] = sp10[2];
                    gLandAction->unk14.w[3] = sp10[3];
                    gLandAction->unk14.w[4] = sp10[4];
                    gLandAction->unk14.w[5] = sp10[5];
                    gLandAction->unk10 = sp10[6];
                    gLandAction->unk0E = sp10[7];
                    break;
                case 0x46:
                case 0x47:
                case 0x48:
                    memcpy(&gLandAction->unk24->unk00, *arg1, 4);
                    *arg1 += 4;
                    break;
                case 0x4A:
                    memcpy(&gLandAction->unk24->unk00, *arg1, 4);
                    *arg1 += 4;
                    memcpy(&gLandAction->unk24->unk0C, *arg1, 4);
                    *arg1 += 4;
                    break;
                case 0x49:
                case 0x4D:
                    memcpy(&gLandAction->unk24->unk00, *arg1, 0xC);
                    *arg1 += 0xC;
                    break;
                }
                memcpy(&gLandAction->unk0A, *arg1, 2);
                *arg1 += 2;
            } else {
                if (sub == 0x11 || sub == 0x12 || sub == 0x13 || sub == 0x0E || sub == 0x0F ||
                    sub == 0x10 || sub == 8) {
                    memcpy(&gLandAction->unk14, *arg1, 0xC);
                    *arg1 += 0xC;
                } else if (sub == 0x22) {
                    memcpy(&gLandAction->unk14, *arg1, 8);
                    *arg1 += 8;
                }
                memcpy(&gLandAction->unk10, *arg1, 4);
                *arg1 += 4;
                memcpy(&gLandAction->unk0E, *arg1, 2);
                *arg1 += 2;
                memcpy(&gLandAction->unk0A, *arg1, 2);
                *arg1 += 2;
                memcpy(&gLandAction->unk20, *arg1, 4);
                *arg1 += 4;
            }
        } else {
            debugPrint(sprintf(gDebugBuf, "WARNING!! Cannot have an ACTION without a PUZZLE\n"));
        }
        return 1;
    }
    return 0;
}


/* ---------------------------------------------------------------------------
 * landOpGarib -- script opcodes 0x85 (GaribGp group), 0x86 (one Garib),
 * 0x87 (spawner call).  203/203, byte-exact.
 *
 * THE CLOSING MECHANISM (why this was 199/203 for so long): every stream read
 * here is landRead(dst, pp, n) -- the TU's own memcpy-then-advance helper,
 * defined above and now marked `inline` -- not a hand-written
 * `memcpy(dst, *pp, n); *pp += n;` pair.  The two spellings differ in exactly
 * one place, 0x80185280/0x801852CC in case 0x87, where the ROM computes &sp18
 * TWICE (`addiu $a0,$sp,0x18` for the copy, `addiu $a1,$sp,0x18` in the
 * delay slot of jal collectNew) instead of once into a callee-saved $s0:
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
 *    the call, so cse has nothing to share when collectNew's `&sp18` is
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
 *  - gGaribSprites[3] is the 0x2000-flag sprite (stride 0x10 = WidgetDesc).
 *  - The guard `sp38[0] != 7 && sp38[0] != 9` is ONE if: fold turns the
 *    TRUTH_ANDIF into TRUTH_AND, giving the ROM's xori/sltu/xori/sltu/and +
 *    single beqz; nested ifs or an early return do not.
 *  - Strings "GaribGp%d"/"Garib" and the -1.0f/1.0f literals are this
 *    function's own .rodata/.late_rodata (0x80109024..0x8010903C, carried
 *    by the retired landOpGarib.s), emitted here by the C in that order.
 * ------------------------------------------------------------------------- */

/* Globals and callees only landOpGarib (so far) uses from this file. */
extern void garibGpAdd(GaribGp *g);
extern void collectNew(s16 arg0, Vec3f *arg1, s16 arg2, s16 arg3);
extern s32 gGaribGpCount;

s32 landOpGarib(s16 arg0, u8 **arg1) {
    /* Declaration order IS the frame: BLK slots are assigned in declaration
     * order, giving 0x10 / 0x18 / 0x28 / 0x38 exactly as the ROM addresses
     * them (each BLK slot rounded to 8; vars area 0x10..0x40). */
    u16 sp10[2];
    Vec3f sp18;
    char sp28[0x10];
    s16 sp38[3];
    Garib *g;

    if (arg0 == 0x85) {
        sprintf(sp28, "GaribGp%d", gGaribGpCount);
        gLandGaribGp = jalloc(0xD8, 1, sp28);
        garibGpAdd(gLandGaribGp);
        garibRingInit(&gLandGaribGp->list);
        gLandGaribGp->unkD0 = 1;
        landRead(&gLandGaribGp->unkD2, arg1, 2);
        landRead(&sp38[0], arg1, 2);
        gLandGaribGp->unkD1 = sp38[0];
        return 1;
    }
    if (arg0 == 0x86) {
        landRead(&sp18, arg1, 0xC);
        landRead(&sp10[0], arg1, 4);
        g = jalloc(0xB0, 1, "Garib");
        garibGpAddGarib(gLandGaribGp, g);
        g->unk18.unk0C = sp18;
        g->unk0E = sp10[0];
        g->unk0F = sp10[1];
        g->unk50 = -1.0f;
        g->unk0D = gLandGaribGp->unkD1;
        g->unk14 = g->unk10 = 1.0f;
        if (g->unk0E == 0) {
            if (D_80297BEC & 0x2000) {
                func_8014B7F0(&g->unk18, &gGaribSprites[3], 0);
            } else {
                func_8014B7F0(&g->unk18, &gGaribSprites[0], 0);
            }
        } else {
            func_8014B7F0(&g->unk18, &gGaribSprites[g->unk0E], 0);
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
            gGaribTotal += 1;
        }
        return 1;
    }
    if (arg0 == 0x87) {
        landRead(&sp38[0], arg1, 2);
        landRead(&sp38[1], arg1, 2);
        landRead(&sp38[2], arg1, 2);
        /* &sp18 here reaches $a0 as the helper's substituted EXPAND_SUM
         * argument, so the &sp18 below is re-materialized, not shared. */
        landRead(&sp18, arg1, 0xC);
        if (sp38[0] != 7 && sp38[0] != 9) {
            collectNew(sp38[0], &sp18, sp38[1], sp38[2]);
        }
        return 1;
    }
    return 0;
}

s32 landOpPlatMvSpn(s16 arg0, u8 **arg1, Plat *arg2) {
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
            arg2->unk34 = jalloc(0x40, 1, "Plat_MvSpn");
        }
        memcpy(&arg2->unk34->unk14, *arg1, 2);
        *arg1 += 2;
        memcpy(&arg2->unk34->unk10, *arg1, 4);
        *arg1 += 4;
        return 1;
    }
    if (arg0 == 0x59) {
        if (arg2->unk34 == NULL) {
            arg2->unk34 = jalloc(0x40, 1, "Plat_MvSpn");
        }
        memcpy(&arg2->unk34->unk24, *arg1, 2);
        *arg1 += 2;
        memcpy(&arg2->unk34->unk20, *arg1, 4);
        *arg1 += 4;
        memcpy(&arg2->unk34->unk28.x, *arg1, 0xC);
        *arg1 += 0xC;
        return 1;
    }
    if (arg0 == 0x5A) {
        if (arg2->unk34 == NULL) {
            arg2->unk34 = jalloc(0x40, 1, "Plat_MvSpn");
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
                arg2->unk20 = platFind(sp18[0]);
                if (arg2->unk20 == NULL) {
                    debugPrint(sprintf(gDebugBuf, "WARNING!! No such parent tag %d for platform %d\n", sp18[0], gPlatList.count));
                }
            } else {
                debugPrint(sprintf(gDebugBuf, "WARNING!! Platform %d has parenttag after first point\n", gPlatList.count));
            }
        }
        return 1;
    }
    if (arg0 == 0x73) {
        if (arg2->unk34 == NULL) {
            arg2->unk34 = jalloc(0x40, 1, "Plat_MvSpn");
        }
        memcpy(&arg2->unk34->unk0C, *arg1, 2);
        *arg1 += 2;
        memcpy(&arg2->unk34->unk00.x, *arg1, 0xC);
        *arg1 += 0xC;
        return 1;
    }
    if (arg0 == 0x74) {
        if (arg2->unk34 == NULL) {
            arg2->unk34 = jalloc(0x40, 1, "Plat_MvSpn");
        }
        memcpy(&arg2->unk34->unk34.x, *arg1, 0xC);
        *arg1 += 0xC;
        return 1;
    }
    if (arg0 == 0x7B) {
        arg2->unk14 |= 0x40;
        if (arg2->unk2C == NULL) {
            arg2->unk2C = jalloc(0x98, 1, "Plat_Spin");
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
            (&arg2->unk2C->unk38.x)[i] += (&parent->unk2C->unk38.x)[i];
            (&arg2->unk2C->unk5C.x)[i] += (&parent->unk2C->unk38.x)[i];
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
        ang = atan2Table(sp10[1], sp10[0]);
        if (k == 1) {
            ang -= parent->unk2C->unk38.y;
        } else {
            ang += (&parent->unk2C->unk38.x)[k];
        }
        ang = angleWrap(ang);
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
 * landOpPlatRow test `a > b` and take b on that side (0x80185BC8,
 * 0x801862C4), and `b < a ? b : a`, `a <= b ? a : b` and `b >= a ? a : b`
 * each lay the two arms out the other way round. */
#define MIN(a, b) ((a) > (b) ? (b) : (a))

/* Three script opcodes that each make a row of platforms, one "Plat_Plane"
 * actor apiece: 0x8D a rope bridge (planks that spin about an axis, each
 * plank's sag weighted by its distance from the nearer end, the row recorded
 * in gPlatChains[gLandChainCount]), 0x90 a row of "Sine_Plat" platforms, each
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
s32 landOpPlatRow(s16 arg0, u8 **pp) {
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
        memcpy(gLandModelName, *pp, 8);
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

        gPlatChains[gLandChainCount].first = gLandRowId;
        gPlatChains[gLandChainCount].unk08 = sp18[0];
        gPlatChains[gLandChainCount].last = gLandRowId + sp40[0] - 1;
        for (i = 0; i < sp40[0]; i++) {
            plat = jalloc(0x180, 1, "Rope_Plat");
            platAdd(plat);
            plat->act.unk20 = 0x3B;
            func_80142700(&plat->act, 0);
            func_80151FD0(&plat->act.unkC8, sp54, gLandModelName, 1);
            plat->act.unkE0 = jalloc(plat->act.unkC8->unk0C->unk14->count * 0x78, 1, "Plat_Plane");
            plat->act.unk28 = 4;
            func_8015C840(&plat->act);
            plat->act.unk9C = D_801ED3D0;
            plat->act.unk70 = 1.0f;
            platAddPathPoint(plat, sp58 + i * sp64, sp5C + i * sp68, sp60 + i * sp6C, 0);
            if (plat->unk2C == NULL) {
                plat->unk2C = jalloc(0x98, 1, "Plat_Spin");
            } else {
                debugPrint(sprintf(gDebugBuf, "Plat already has spin\n"));
                memZero(plat->unk2C, 0x98);
            }
            plat->unk2C->unk10 |= 3;
            plat->unk2C->unk04.b[sp50] = 1;
            (&plat->unk2C->unk38.x)[sp50] = plat->unk2C->unk30 = (&plat->unk2C->unk5C.x)[sp50] = sp18[4];
            if (sp18[2] > 0.0f) {
                if (i == 0 || i == sp40[0] - 1) {
                    plat->unk2C->unk68[sp50] = 1;
                }
            }
            plat->unk14 |= 0x10;
            plat->id = gLandRowId;
            plat->unk2C->unk6C = sp18[1];
            gLandRowId = gLandRowId + 1;
            plat->unk2C->unk1C = sp18[2];
            plat->unk2C->unk28 = sp18[3] + MIN(i, gPlatChains[gLandChainCount].last - i - gPlatChains[gLandChainCount].first) * sp18[6];
            plat->unk2C->unk2C = sp18[5];
            plat->unk2C->unk70 = (f32)sp40[1];
            platSetupPlanes(plat, 0.0f);
        }
        if (sp18[6] == 0.0f) {
            gPlatChains[gLandChainCount].unk0C = 1;
        }
        gLandChainCount = gLandChainCount + 1;
        return 1;
    }
    if (arg0 == 0x90) {
        memcpy(sp40, *pp, 4);
        *pp = *pp + 4;
        memcpy(&sp54, *pp, 4);
        *pp = *pp + 4;
        memcpy(gLandModelName, *pp, 8);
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
            plat = jalloc(0x180, 1, "Sine_Plat");
            platAdd(plat);
            plat->act.unk20 = 0x3B;
            func_80142700(&plat->act, 0);
            func_80151FD0(&plat->act.unkC8, sp54, gLandModelName, 1);
            plat->act.unkE0 = jalloc(plat->act.unkC8->unk0C->unk14->count * 0x78, 1, "Plat_Plane");
            plat->act.unk28 = 4;
            func_8015C840(&plat->act);
            plat->act.unk9C = D_801ED3D0;
            plat->act.unk70 = 1.0f;
            platAddPathPoint(plat, sp58 + i * sp64, sp5C + i * sp68, sp60 + i * sp6C, 0);
            platAddPathPoint(plat, sp58 + i * sp64 + sp70, sp5C + i * sp68 + sp74,
                          sp60 + i * sp6C + sp78, 0);
            plat->unk1C = sp18[0];
            plat->unk38->unk58 = sp18[1];
            for (j = 0; j < i * sp40[1]; j++) {
                platUpdate(plat);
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
    memcpy(gLandModelName, *pp, 8);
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
        plat = jalloc(0x180, 1, "Orbit_Plat");
        platAdd(plat);
        plat->act.unk20 = 0x3B;
        func_80142700(&plat->act, 0);
        func_80151FD0(&plat->act.unkC8, sp54, gLandModelName, 1);
        plat->act.unkE0 = jalloc(plat->act.unkC8->unk0C->unk14->count * 0x78, 1, "Plat_Plane");
        plat->act.unk28 = 4;
        func_8015C840(&plat->act);
        plat->act.unk9C = D_801ED3D0;
        plat->act.unk70 = 1.0f;
        plat->unk28 = jalloc(0x4C, 1, "Plat_Orbit");
        plat->unk28->unk00 = sp18[0];
        plat->unk28->unk18.x = sp58 + i * sp64;
        plat->unk28->unk18.y = sp5C + i * sp64;
        plat->unk28->unk18.z = sp60 + i * sp64;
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
            platUpdate(plat);
        }
    }
    return 1;
    }
    return 0;
}

/*
 * landOpPlatAttach -- 1033/1033 (full word match, non-SDK vr4300 assembler, -O1 gas,
 * which is what the Makefile sets for build/src/code_80182090.c.o).
 *
 * The code is that of notes/nearmiss/func_80186420_1033of1033_INADMISSIBLE.c.
 * What is new is the ARGUMENT: the "inadmissible" ruling rested on the claim that a
 * MEM_IN_STRUCT_P (aggregate) declaration of D_802900E0 has "no independent support"
 * in the ROM.  That claim is refuted below by two OTHER ROM functions, in two OTHER
 * TUs, whose schedules can only be produced when D_802900E0 is MEM_IN_STRUCT_P.
 * See the comment on the D_802900E0 declaration.
 *
 * Score:  nix-shell shell.nix --run "AS_OPT=-O1 SEGSCORE=1 tools/try_match.sh <this> landOpPlatAttach '-O2 -G0'"
 *   -> 1033/1033 FULL MATCH.  (NOTE: with SDK=1 the build is 1050 insns because SDK mode
 *      assembles the 0.5 double as real ldc1 etc.; SDK=1 is the wrong assembler for this TU --
 *      Makefile line for code_80182090 uses -march=vr4300, i.e. non-SDK.  Both the old 1027
 *      file and this one go to 1050 under SDK=1, so that score is meaningless here.)
 */
/*
 * Spelling notes for landing in this TU (codegen-neutral, re-scored 1033/1033):
 *  - memcpy/sprintf are this file's names for 0x801D211C/0x801D2150
 *    (linker_scripts/symbol_addrs.txt); same prototypes as before.
 *  - PlatSpin's 0x04 member is the Axes4 union, so the "[0] = 1" store
 *    is spelled .b[0].
 *  - gLandRestCount is used as the plain s16 scalar it is (see its declaration:
 *    the ROM's ++ needs the variable itself as the lvalue, not a cast deref).
 *  - The level and the byte at 0x801E7534 are read as members of the
 *    game-state record, gGameState[0].level / .unk04. The lb of the level
 *    has to stay BELOW "sw $zero,4($v0)" (arg2->unk54->unk04.x = 0): sched.c's
 *    true_dependence exempts a plain fixed-address load from a varying
 *    struct store, so a bare `s8` scalar is hoisted over it; a member is
 *    MEM_IN_STRUCT_P and is not. This file used to get that from a byte
 *    array laid over the record (`s8 gGameState[]`, [1] and [4]); the real
 *    members give the same bytes. The "< 8" test is an UNSIGNED compare in
 *    the ROM (0x80186F34: lbu + sltiu 8), hence the (u8) cast; "== 0x29"
 *    needs the sign-extended lb (0x80187060), hence none.
 *  - The 0x802900E0 store is "D_8028FBD8.unk508 = arg2", a member (the
 *    measurement is above, after buzzerAdd's prototype).
 */
s32 landOpPlatAttach(s16 arg0, u8 **arg1, Plat *arg2) {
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
        if (gLandLastOp == 0x62) {
            arg2->act.unkC8->unk0C->flags.h.h32 |= 0x20;
        } else {
            gLandActor->unkC8->unk0C->flags.h.h32 |= 0x20;
        }
        return 1;
    }
    if (arg0 == 0xB7) {
        memcpy(&gLandPlatLift, *arg1, 4);
        *arg1 += 4;
        return 1;
    }
    if (arg0 == 0xB5) {
        gLandBuzzer = jalloc(0x80, 1, "Buzzer");
        memcpy(&gLandBuzzer->unk2A, *arg1, 2);
        *arg1 += 2;
        hdr = sp18;
        memcpy(hdr, *arg1, 4);
        *arg1 += 4;
        if (sp18[0] != 0) {
            gLandBuzzer->unk20 = platFind(sp18[0]);
        }
        if (sp18[1] != 0) {
            gLandBuzzer->unk24 = platFind(sp18[1]);
        }
        memcpy(&gLandBuzzer->unk28, *arg1, 2);
        *arg1 += 2;
        memcpy(hdr, *arg1, 8);
        *arg1 += 8;
        gLandBuzzer->unk2C = sp18[0];
        gLandBuzzer->unk2D = sp18[1];
        gLandBuzzer->unk2E = sp18[2];
        gLandBuzzer->unk2F = sp18[3];
        memcpy(&gLandBuzzer->unk08, *arg1, 0xC);
        *arg1 += 0xC;
        memcpy(&gLandBuzzer->unk14, *arg1, 0xC);
        *arg1 += 0xC;
        memcpy(&gLandBuzzer->unk50, *arg1, 4);
        *arg1 += 4;
        memcpy(&gLandBuzzer->unk54, *arg1, 4);
        *arg1 += 4;
        if (!(gLandBuzzer->unk28 & 0x20)) {
            if (gLandBuzzer->unk20 != NULL) {
                gLandBuzzer->unk74.x = gLandBuzzer->unk08.x + gLandBuzzer->unk20->act.unk34.x;
                gLandBuzzer->unk74.y = gLandBuzzer->unk08.y + gLandBuzzer->unk20->act.unk34.y;
                gLandBuzzer->unk74.z = gLandBuzzer->unk08.z + gLandBuzzer->unk20->act.unk34.z;
            } else {
                gLandBuzzer->unk74 = gLandBuzzer->unk08;
            }
            if (gLandBuzzer->unk24 != NULL) {
                gLandBuzzer->unk74.x += gLandBuzzer->unk24->act.unk34.x;
                gLandBuzzer->unk74.y += gLandBuzzer->unk24->act.unk34.y;
                gLandBuzzer->unk74.z += gLandBuzzer->unk24->act.unk34.z;
            }
            gLandBuzzer->unk74.x += gLandBuzzer->unk14.x;
            gLandBuzzer->unk74.y += gLandBuzzer->unk14.y;
            gLandBuzzer->unk74.z += gLandBuzzer->unk14.z;
            gLandBuzzer->unk74.x *= 0.5;
            gLandBuzzer->unk74.y *= 0.5;
            gLandBuzzer->unk74.z *= 0.5;
            func_801785E0(gLandBuzzer->unk58, 0x3C, 0x64, &gLandBuzzer->unk74, 0x80);
            gLandBuzzer->unk30 = 1;
        }
        gLandBuzzer->unk31 = 1;
        buzzerAdd(gLandBuzzer);
        return 1;
    }
    if (arg0 == 0xB6) {
        memcpy((s16 *)(gLandBuzzer->unk32 * 2 + (s32)gLandBuzzer + 0x34), *arg1, 2);
        *arg1 += 2;
        memcpy((s16 *)(gLandBuzzer->unk32 * 2 + (s32)gLandBuzzer + 0x40), *arg1, 2);
        *arg1 += 2;
        if (gLandBuzzer->unk32 == 0) {
            if (gLandBuzzer->unk40[0] == -1) {
                gLandBuzzer->unk31 = 1;
            } else {
                gLandBuzzer->unk31 = 0;
                func_80178704(gLandBuzzer->unk58);
            }
            gLandBuzzer->unk4C = gLandBuzzer->unk34[0];
        }
        gLandBuzzer->unk32++;
        return 1;
    }
    if (arg0 == 0xB4) {
        memcpy(sp18, *arg1, 2);
        *arg1 += 2;
        if (gLandLastOp == 0x92) {
            gLandActor->unk23 = sp18[0];
        } else if (gLandLastOp == 0x62) {
            arg2->act.unk23 = sp18[0];
        }
        return 1;
    }
    if (arg0 == 0xB9) {
        if (gLandLastOp == 0x92) {
            gLandActor->unk28 |= 0x20000000;
        } else if (gLandLastOp == 0x62) {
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
            jfree(&arg2->act.unkE0);
        }
        return 1;
    }
    if (arg0 == 0x69) {
        arg2->unk50 = jalloc(0x24, 1, "Plat_Cat");
        if (arg2->unk2C == NULL) {
            arg2->unk2C = jalloc(0x98, 1, "Plat_Spin");
            arg2->unk2C->unk04.b[0] = 1;
        } else {
            debugPrint(sprintf(gDebugBuf, "Plat already has spin\n"));
            memZero(arg2->unk2C, 0x98);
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
        tgt = platFind(sp18[1]);
        if (tgt != NULL || sp18[1] == 0) {
            tele = jalloc(0x18, 1, "Plat_Tele");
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
            debugPrint(sprintf(gDebugBuf,
                "WARNING!! Platform %d cannot TELEPORT - no such target tag %d\n",
                gPlatList.count, sp18[1]));
        }
        return 1;
    }
    if (arg0 == 0x8A) {
        arg2->unk48 = jalloc(0x20, 1, "Plat_Fan");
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
        arg2->unk48 = jalloc(0x20, 1, "Plat_Magnet");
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
        arg2->unk54 = jalloc(0x20, 1, "Plat_Rest");
        memcpy(sp18, *arg1, 2);
        *arg1 += 2;
        arg2->unk54->unk17 = sp18[0];
        memcpy(&arg2->unk54->unk1C, *arg1, 4);
        *arg1 += 4;
        if (gLandRestCount == 0 || D_801EAA55[gSaveSlotIndex * 0x1C] != 2) {
            arg2->unk54->unk14 = 1;
            arg2->unk54->unk18 = 1.0f;
        }
        if (++gLandRestCount == 1) {
            if ((u8)gGameState[0].level < 8) {
                idx = gGameState[0].unk04 - 1;
                switch (idx) {
                case 0:
                    arg2->act.unk34.x = 0.0f;
                    arg2->act.unk34.y = 0.0f;
                    arg2->act.unk34.z = 1253.0f;
                    arg2->unk54->unk1C = angleWrap(3.141592741f);
                    break;
                case 1:
                    arg2->act.unk34.x = -1086.0f;
                    arg2->act.unk34.y = 0.0f;
                    arg2->act.unk34.z = 630.0f;
                    arg2->unk54->unk1C = angleWrap(8.341592789f);
                    break;
                case 2:
                    arg2->act.unk34.x = 1117.0f;
                    arg2->act.unk34.y = 0.0f;
                    arg2->act.unk34.z = 636.0f;
                    arg2->unk54->unk1C = angleWrap(4.271592617f);
                    break;
                case 3:
                    arg2->act.unk34.x = -1092.0f;
                    arg2->act.unk34.y = 0.0f;
                    arg2->act.unk34.z = -623.0f;
                    arg2->unk54->unk1C = angleWrap(7.341592789f);
                    break;
                case 4:
                    arg2->act.unk34.x = 1110.0f;
                    arg2->act.unk34.y = 0.0f;
                    arg2->act.unk34.z = -631.0f;
                    arg2->unk54->unk1C = angleWrap(5.231592655f);
                    break;
                case 5:
                    arg2->act.unk34.x = -10.0f;
                    arg2->act.unk34.y = 0.0f;
                    arg2->act.unk34.z = -1250.0f;
                    arg2->unk54->unk1C = angleWrap(6.301592827f);
                    break;
                }
            }
            /* Store via the /s object.  cc1's .flow order is already the ROM order
             * (sw D, lw unk54, sw unk04.x, lb); what makes sched1 KEEP it is the two
             * memory dependences sw D -> lw 0x54(s1) (needs D /s, see decl) and
             * sw 4(v0) -> lb 0x801E7531 (needs the array read below). With both, the
             * four insns form a dependence chain and sched1 cannot reorder them. */
            D_8028FBD8.unk508 = arg2;
            arg2->unk54->unk04.x = 0.0f;
            if (gGameState[0].level == 0x29) {
                arg2->unk54->unk04.y = 0.0f;
            } else {
                arg2->unk54->unk04.y = 195.0f;
            }
            arg2->unk54->unk04.z = 169.0f;
            vec3RotateY(&arg2->unk54->unk04.x, &arg2->unk54->unk04.x, arg2->unk54->unk1C);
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
        arg2->unk3C = jalloc(0x34, 1, "Plat_Crumb");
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
        arg2->unk3C->sfx.unk12 = sp18[0];
        arg2->unk3C->sfx.unk04 = sp18[1];
        arg2->unk3C->sfx.unk0C = sp18[1];
        arg2->unk3C->sfx.unk10 = sp18[2];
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
        arg2->unk40 = jalloc(8, 1, "Plat_Push");
        memcpy(sp18, *arg1, 2);
        *arg1 += 2;
        if (sp18[0] & 1) {
            arg2->unk40->unk00[0] = 1;
        }
        if (sp18[0] & 2) {
            arg2->unk40->unk00[1] = 1;
        }
        if (sp18[0] & 4) {
            arg2->unk40->unk00[2] = 1;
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
        arg2->unk44 = jalloc(0x18, 1, "Plat_Conf");
        memcpy(arg2->unk44, *arg1, 0xC);
        *arg1 += 0xC;
        memcpy(&arg2->unk44->unk00[3], *arg1, 0xC);
        *arg1 += 0xC;
        return 1;
    }
    return 0;
}

s32 landOpPlatOrbit(s16 arg0, u8 **arg1, Plat *arg2) {
    u16 sp10[8];
    f32 sp20[2];
    PlatOrbit *p;
    s32 i;
    s32 j;
    s32 v;

    if (arg0 == 0xC4) {
        memcpy(sp10, *arg1, 6);
        *arg1 += 6;
        arg2->unk28->sfx.unk12 = sp10[0];
        arg2->unk28->sfx.unk04 = (s16)sp10[1];
        arg2->unk28->sfx.unk0C = (s16)sp10[1];
        arg2->unk28->sfx.unk10 = sp10[2];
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
        arg2->unk28 = jalloc(0x4C, 1, "Plat_Orbit");
        memcpy(sp10, *arg1, 2);
        *arg1 += 2;
        arg2->unk28->unk04[(s16)sp10[0]] = 1;
        if (arg2->unk38 == 0 || arg2->unk38->numPoints < 2) {
            memcpy(&arg2->unk28->unk18.x, *arg1, 0xC);
            *arg1 += 0xC;
            memcpy(arg2->unk28, *arg1, 4);
            *arg1 += 4;
        } else {
            debugPrint(sprintf(gDebugBuf, "WARNING!! Platform %d cannot orbit - more than one point specified\n", gPlatList.count));
        }
        j = 0;
        for (i = 0; i < 3; i++) {
            if (arg2->unk28->unk04[i] == 0) {
                sp20[j] = (&arg2->act.unk34.x)[i] - (&arg2->unk28->unk18.x)[i];
                j++;
            }
        }
        sqrtf(sp20[0] * sp20[0] + sp20[1] * sp20[1]);
        arg2->unk28->unk14 = arg2->unk28->unk24 = atan2Table(sp20[1], sp20[0]);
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
            debugPrint(sprintf(gDebugBuf, "WARNING!! Platform %d cannot ORBITPAUSE - ORBITFLIP already specified\n", gPlatList.count));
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
            debugPrint(sprintf(gDebugBuf, "WARNING!! Platform %d cannot ORBITFLIP - ORBITPAUSE already specified\n", gPlatList.count));
        }
        return 1;
    }
    return 0;
}

s32 landOpPlatSpin(s16 arg0, u8 **arg1, Plat *arg2) {
    f32 sp20[9];
    u16 sp48[8];
    Vec3f sp58;
    Vec3f sp68;
    f32 sp78;
    f32 sp7C;
    f32 sp80;
    f32 sp84;
    PlatSpin *p;
    s32 i;
    s32 j;
    f32 t;

    if (arg0 == 0xC3) {
        memcpy(sp48, *arg1, 6);
        *arg1 += 6;
        arg2->unk2C->sfx.unk12 = sp48[0];
        arg2->unk2C->sfx.unk04 = (s16)sp48[1];
        arg2->unk2C->sfx.unk0C = (s16)sp48[1];
        arg2->unk2C->sfx.unk10 = sp48[2];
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
            arg2->unk2C = jalloc(0x98, 1, "Plat_Spin");
        } else {
            debugPrint(sprintf(gDebugBuf, "Plat already has spin\n"));
            memZero(arg2->unk2C, 0x98);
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
            debugPrint(sprintf(gDebugBuf, "WARNING!! Platform %d cannot SPINPAUSE - SPINFLIP already specified\n", gPlatList.count));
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
            debugPrint(sprintf(gDebugBuf, "WARNING!! Platform %d cannot SPINFLIP - SPINPAUSE already specified\n", gPlatList.count));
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
            arg2->unk2C = jalloc(0x98, 1, "Plat_Spin");
        } else {
            debugPrint(sprintf(gDebugBuf, "Plat already has spin\n"));
            memZero(arg2->unk2C, 0x98);
        }
        memcpy(sp48, *arg1, 2);
        *arg1 += 2;
        arg2->unk2C->unk04.b[(s16)sp48[0]] = 1;
        memcpy((f32 *)((s16)sp48[0] * 4 + (s32)arg2->unk2C + 0x38), *arg1, 4);
        *arg1 += 4;
        arg2->unk2C->unk30 = (&arg2->unk2C->unk38.x)[(s16)sp48[0]];
        memcpy(arg2->unk2C, *arg1, 4);
        *arg1 += 4;
        arg2->unk2C->unk6C = 1.0f;
        return 1;
    }
    if (arg0 == 0x80) {
        if (arg2->unk2C == NULL) {
            arg2->unk2C = jalloc(0x98, 1, "Plat_Spin");
        } else {
            debugPrint(sprintf(gDebugBuf, "Plat already has spin\n"));
            memZero(arg2->unk2C, 0x98);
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
        (&arg2->unk2C->unk38.x)[(s16)sp48[0]] = arg2->unk2C->unk30 = (&arg2->unk2C->unk5C.x)[(s16)sp48[0]] = sp80;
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
            arg2->unk2C = jalloc(0x98, 1, "Plat_Spin");
        } else {
            debugPrint(sprintf(gDebugBuf, "Plat already has spin\n"));
            memZero(arg2->unk2C, 0x98);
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
                arg2->unk2C = jalloc(0x98, 1, "Plat_Spin");
            } else {
                debugPrint(sprintf(gDebugBuf, "Plat already has spin\n"));
                memZero(arg2->unk2C, 0x98);
            }
            arg2->unk2C->unk04.b[1] = 1;
            memcpy(&arg2->unk2C->unk6C, *arg1, 4);
            *arg1 += 4;
            arg2->unk14 |= 0x400;
            memcpy(&arg2->unk2C->unk1C, *arg1, 4);
            *arg1 += 4;
            arg2->unk2C->unk68[1] = 1;
        } else {
            debugPrint(sprintf(gDebugBuf, "WARNING!! Cannot have LOOKATHAND without PLATFORM\n"));
        }
        return 1;
    }
    if (arg0 == 0x61) {
        if (arg2 != NULL) {
            if (arg2->unk2C == NULL) {
                arg2->unk2C = jalloc(0x98, 1, "Plat_Spin");
            } else {
                debugPrint(sprintf(gDebugBuf, "Plat already has spin\n"));
                memZero(arg2->unk2C, 0x98);
            }
            arg2->unk2C->unk04.b[1] = 1;
            memcpy(&arg2->unk2C->unk6C, *arg1, 4);
            *arg1 += 4;
            arg2->unk14 |= 0x800;
            memcpy(&arg2->unk2C->unk1C, *arg1, 4);
            *arg1 += 4;
            arg2->unk2C->unk68[1] = 1;
        } else {
            debugPrint(sprintf(gDebugBuf, "WARNING!! Cannot have LOOKATBALL without PLATFORM\n"));
        }
        return 1;
    }
    if (arg0 == 0x70) {
        if (arg2->unk2C == NULL) {
            arg2->unk2C = jalloc(0x98, 1, "Plat_Spin");
        } else {
            debugPrint(sprintf(gDebugBuf, "Plat already has spin\n"));
            memZero(arg2->unk2C, 0x98);
        }
        memcpy(sp48, *arg1, 2);
        *arg1 += 2;
        arg2->unk2C->unk04.b[(s16)sp48[0]] = 1;
        memcpy((f32 *)((s16)sp48[0] * 4 + (s32)arg2->unk2C + 0x38), *arg1, 4);
        *arg1 += 4;
        arg2->unk2C->unk30 = (&arg2->unk2C->unk38.x)[(s16)sp48[0]];
        memcpy(&arg2->unk2C->unk18, *arg1, 4);
        *arg1 += 4;
        arg2->unk2C->unk6C = 1.0f;
        memcpy(sp20, *arg1, 4);
        *arg1 += 4;
        memcpy(&sp48[1], *arg1, 2);
        *arg1 += 2;
        for (i = 0; i < (s16)sp48[1]; i++) {
            for (j = 0; j < 3; j++) {
                (&arg2->unk2C->unk50.x)[j] -= angleDiff((&arg2->unk2C->unk38.x)[j], 0.0f) / arg2->unk2C->unk18;
                (&arg2->unk2C->unk38.x)[j] += (&arg2->unk2C->unk50.x)[j];
                (&arg2->unk2C->unk38.x)[j] = angleWrap((&arg2->unk2C->unk38.x)[j]);
                t = (&arg2->unk2C->unk50.x)[j];
                if (t > 0.0f) {
                } else {
                    t = -t;
                }
                if (t <= 0.0005) {
                    (&arg2->unk2C->unk50.x)[j] = 0.0f;
                }
            }
        }
        sp58.x = 0.0f;
        sp58.y = -arg2->unk08.y;
        sp58.z = 0.0f;
        vec3RotateAxis(&sp58, &sp58, arg2->unk2C->unk30, ((s8 *)sp48)[1]);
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
            arg2->unk58 = jalloc(0x580, 1, "Blur");
            arg2->unk58->unk578 = sp20[0];
            blurAdd(arg2->unk58);
            blurStart(arg2->unk58, &sp58, &sp68, 0xFF, 0, 0x14, 0x14);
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

s32 landOpPlatPath(s16 arg0, u8 **argPtr, Plat *actor) {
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
        arg2->unk38->stops[arg2->unk38->numPoints - 1]->unk16 = sp18[0];
        arg2->unk38->stops[arg2->unk38->numPoints - 1]->unk10 = (s16)sp18[1];
        arg2->unk38->stops[arg2->unk38->numPoints - 1]->unk14 = sp18[2];
        return 1;
    }
    if (arg0 == 0x5E) {
        if (arg2 != NULL) {
            if (arg2->unk2C == NULL) {
                arg2->unk2C = jalloc(0x98, 1, "Plat_Spin");
            } else {
                debugPrint(sprintf(gDebugBuf, "Plat already has spin\n"));
                memZero(arg2->unk2C, 0x98);
            }
            memcpy(&arg2->unk2C->unk6C, *arg1, 4);
            *arg1 += 4;
            memcpy(&arg2->unk2C->unk1C, *arg1, 4);
            *arg1 += 4;
            arg2->unk14 |= 0x1000;
            arg2->unk2C->unk68[1] = 1;
            arg2->unk2C->unk04.b[1] = 1;
            arg2->unk2C->unk5C.y = arg2->unk2C->unk38.y =
                angleWrap(atan2Table(arg2->unk38->stops[0]->pos.x - arg2->unk38->stops[1]->pos.x,
                                            arg2->unk38->stops[0]->pos.z - arg2->unk38->stops[1]->pos.z));
        } else {
            debugPrint(sprintf(gDebugBuf, "WARNING!! Cannot have LOOKATPOINT without PLATFORM\n"));
        }
        return 1;
    }
    if (arg0 == 0x5F) {
        if (arg2 != NULL) {
            if (arg2->unk2C == NULL) {
                arg2->unk2C = jalloc(0x98, 1, "Plat_Spin");
            } else {
                debugPrint(sprintf(gDebugBuf, "Plat already has spin\n"));
                memZero(arg2->unk2C, 0x98);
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
            arg2->unk2C->unk5C.y = arg2->unk2C->unk38.y =
                angleWrap(atan2Table(arg2->unk38->stops[0]->pos.x - arg2->unk38->stops[1]->pos.x,
                                            arg2->unk38->stops[0]->pos.z - arg2->unk38->stops[1]->pos.z));
        } else {
            debugPrint(sprintf(gDebugBuf, "WARNING!! Cannot have GOFORWARDS without PLATFORM\n"));
        }
        return 1;
    }
    if (arg0 == 0xA6) {
        f32 temp;

        memcpy(&arg2->act.unk34, *arg1, 0xC);
        *arg1 += 0xC;
        temp = gLandPlatLift;
        if (arg2->unk20 != NULL) {
            arg2->act.unk34.x += arg2->unk20->act.unk34.x;
            arg2->act.unk34.y += arg2->unk20->act.unk34.y;
            arg2->act.unk34.z += arg2->unk20->act.unk34.z;
        }
        arg2->act.unk40 = arg2->act.unk34;
        platSetupPlanes(arg2, temp);
        return 1;
    }
    if (arg0 == 0x6B) {
        memcpy(sp18, *arg1, 2);
        *arg1 += 2;
        memcpy(sp28, *arg1, 0xC);
        *arg1 += 0xC;
        platAddPathPoint(arg2, sp28[0], sp28[1], sp28[2], (s16)sp18[0]);
        return 1;
    }
    if (arg0 == 0xA7) {
        memcpy(sp18, *arg1, 2);
        *arg1 += 2;
        arg2->unk38->unk57 = sp18[0];
        arg2->unk38->unk56 = sp18[0];
        arg2->act.unk34 = *(Vec3f *)arg2->unk38->stops[(s16)sp18[0]];
        arg2->act.unk40 = arg2->act.unk34;
        arg2->unk38->unk50 = arg2->unk38->stops[(s16)sp18[0]]->unk0C;
        return 1;
    }
    if (arg0 == 0x6C) {
        memcpy(&arg2->unk1C, *arg1, 4);
        *arg1 += 4;
        return 1;
    }
    if (arg0 == 0x6D) {
        if (arg2->unk38 == NULL) {
            arg2->unk38 = jalloc(0x5C, 1, "Plat_Path");
        }
        memcpy(&arg2->unk38->unk58, *arg1, 4);
        *arg1 += 4;
        return 1;
    }
    return 0;
}

s32 landOpPlatProps(s16 arg0, u8 **arg1, Plat *arg2) {
    u16 sp18[8];
    Spike *p;
    s32 i;
    s32 j;
    u8 v;

    if (arg0 == 0xC0) {
        if (arg2->act.unkC8 != NULL) {
            if (arg2->act.unkC8->unk18 != NULL) {
                arg2->act.unkDC = jalloc(0x50, 1, "PlatAnim");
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
        if (gLandLastOp == 0x62) {
            for (i = 0; i < (s16)sp18[0]; i++) {
                platUpdate(arg2);
            }
        } else if (gLandLastOp == 0xA2) {
            for (i = 0; i < (s16)sp18[0]; i++) {
                ventUpdate(gLandVent);
            }
        }
        return 1;
    }
    if (arg0 == 0x64) {
        arg2->unk14 |= 4;
        jfree(&arg2->act.unkE0);
        return 1;
    }
    if (arg0 == 0x65) {
        arg2->unk24 = jalloc(0x10, 1, "Plat_Dest");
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
        memcpy(gLandModelName, *arg1, 8);
        *arg1 += 8;
        func_80151FD0(&arg2->unk24->unk04, (s32)arg2->unk24->unk04, (u8 *)&gLandRestCount + 8, 1);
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
        if (gLandLastOp == 0x62) {
            v = sp18[0];
            for (j = 0; j < arg2->act.unkC8->unk0C->unk14->count; j++) {
                /* (j << 7) - (j << 3) == j * 0x78.  Written with shifts because
                 * fold() canonicalises PLUS_EXPR(ptr, MULT_EXPR) by swapping the
                 * multiply to the front, which emits "addu $v0,$a0,$v0"; the ROM
                 * has "addu $v0,$v0,$a0". */
                ((PolyInfo *)((u8 *)arg2->act.unkE0 + ((j << 7) - (j << 3))))->unk74 = v;
            }
        } else {
            gLandActor->unk24 = sp18[0];
        }
        return 1;
    }
    if (arg0 == 0x6F) {
        memcpy(&arg2->id, *arg1, 2);
        *arg1 += 2;
        return 1;
    }
    if (arg0 == 0x82) {
        p = jalloc(0xC, 1, "spike");
        p->unk08 = arg2;
        arg2->unk14 |= 4;
        p->prev = NULL;
        jfree(&arg2->act.unkE0);
        spikeAdd(p);
    }
    if (arg0 == 0x79) {
        if (arg2->unk38 == NULL || arg2->unk38->numPoints == 0) {
            memcpy(&arg2->act.unkBC, *arg1, 0xC);
            *arg1 += 0xC;
        } else {
            debugPrint(sprintf(gDebugBuf, "WARNING!! Platform %d has scale after first point\n", gPlatList.count));
        }
        return 1;
    }
    if (arg0 == 0x7A) {
        arg2->unk30 = jalloc(0x28, 1, "Plat_Str");
        memcpy(&arg2->unk30->b, *arg1, 0xC);
        *arg1 += 0xC;
        memcpy(&arg2->unk30->count, *arg1, 2);
        *arg1 += 2;
        memcpy(&arg2->unk30->unk1C, *arg1, 2);
        *arg1 += 2;
        arg2->unk30->cc = 1;
        return 1;
    }
    return 0;
}

