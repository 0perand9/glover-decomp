/* func_8019418C (src/code_80191120.c) -- BYTE-EXACT, 114/114, AND NOT LANDED:
 * it needs the owner's ruling.
 *
 * THE QUESTION.  The only spelling found that reproduces the ROM reads the
 * local `target` on a path where nothing has assigned it, because the ROM
 * reads $s0 on a path where nothing has written it:
 *
 *   0x801941D0 `beqz $v0,0x80194274` (none of 0x40, 0x80, 0x100),
 *   0x80194274..0x80194290 (sprintf, func_80139D70, no register written but
 *   $a0/$a1/$v0), then 0x80194294 on, where 0x801942AC passes `addu
 *   $a1,$s0,$zero` and 0x801942BC reads `lwc1 $f0,0x0($s0)`.
 *
 * Reading a variable that was never assigned is on the contract's forbidden
 * list, and where the ROM itself requires it the rule is to keep the pragma
 * and ask.  So: the body below is what the ROM has, and the pragma stays
 * until someone who can rule has looked at it.
 *
 * WHAT WAS BUILT TO EXCLUDE AN ASSIGNMENT (rcmp.py, relocations resolved):
 *   `Vec3f *target = NULL;`
 *       115 built, 114/114 LCS (one word long)
 *   `target = NULL;` after the message                      113 built, 111/114
 *   `target = &D_802902D8.unk34;` after the message         127 built, 107/114
 *   `return 0;` after the message                           115 built, 112/114
 * Any assignment costs an instruction or moves one; the ROM has none.
 *
 * MEASURED.  Linked, not only scored: with this body and the other four
 * held back for the same reason put in place of their pragmas (on top of
 * 490f9d1), `make verify` is byte-for-byte and coverage reads 35.34%.
 * Nothing but the five bodies differs from the committed tree in that
 * build; it is not committed.
 * To land it: replace the pragma with the function below (and its comment);
 * the types, prototypes and globals it uses are all in the file already.
 * The preamble here is src/code_80191120.c's as of 490f9d1, comments
 * stripped, so that this file scores on its own:
 *
 *   bash notes/code_8010E0D0/cc.sh notes/nearmiss/func_8019418C_114of114_NEEDS_RULING.c o.o
 *   python notes/code_8010E0D0/rcmp.py o.o func_8019418C
 */
#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"
typedef struct Spread {
     Vec3f base;
     Vec3f range;
} Spread;
typedef struct Instr {
     s16 unk00;
     s16 unk02;
     union {
                   Spread area;
                   Vec3f  ofs;
                   s32    flags;
               } unk04;
     union {
                   s32 i;
                   f32 f;
               } unk1C;
     u8  pad20[0x8];
     s32 unk28;
     u8  pad2C[0x1C];
} Instr;
typedef struct SfxSlot {
     s32 handle;
     u8  pad04[0x18];
} SfxSlot;
typedef struct NmeAi {
     Instr instr;
     s32   unk48;
     u8    unk4C[0xA0];
     u8    unkEC[0x78];
     s16   unk164;
     s16   unk166;
     s16   unk168;
     s16   unk16A;
     void *unk16C;
     u8    unk170;
     u8    unk171;
     u8    pad172[0x2];
     s32   unk174;
     s32   unk178;
     Vec3f unk17C;
     s32   unk188;
     f32   unk18C;
     f32   unk190;
     s16   unk194;
     s16   unk196;
     s32   unk198;
     s16   unk19C;
     u8    pad19E[0xA];
     f32   unk1A8;
     Spread unk1AC;
     f32   unk1C4;
     f32   unk1C8;
     f32   unk1CC;
     s16   unk1D0[3];
     u8    pad1D6[0x2];
     Vec3f unk1D8;
} NmeAi;
typedef struct ActBeh {
     u8  pad00[0x4];
     f32 unk04;
     u8  pad08[0x4];
     f32 unk0C;
     u8  pad10[0x34];
     s32 unk44;
     f32 unk48;
     u8  pad4C[0x4];
} UnkD0;
typedef struct ActStats {
     u8  unk00;
     u8  pad01;
     s8  unk02;
     u8  pad03;
     s16 unk04;
     u8  pad06[0x2];
     u8  unk08;
     u8  pad09[0xF];
     f32 unk18;
     u8  pad1C[0x14];
     s16 unk30;
} UnkD4;
typedef struct Plane {
     Vec3f unk00;
} Plane;
typedef struct Hit {
     Vec3f unk00;
     u8    pad0C[0x10];
     f32   unk1C;
     u8    pad20[0x2];
     u16   flags;
} Hit;
typedef struct ActCol {
     struct Plane *unk000[4];
     u8  pad010[0x48];
     Hit unk058[8];
     u8  pad178[0x10];
     u8  unk188;
     u8  pad189[0x2];
     u8  count;
} UnkD8;
typedef struct ActAnim {
     u8  pad00[0x2];
     s16 unk02;
     u8  pad04[0x4];
     s32 unk08;
     u8  pad0C[0x40];
     f32 unk4C;
} UnkDC;
typedef struct PrimObj {
     u8    pad00[0xC];
     Vec3f unk0C;
} PrimObj;
typedef struct Prim {
     u8   pad00[0x4];
     PrimObj *unk04;
     u8   pad08[0x10];
} Prim;
typedef struct MeshNode {
     u8   pad00[0x28];
     s32  count;
     Prim *unk2C[2];
     struct MeshNode *unk34;
     struct MeshNode *unk38;
     u8   pad3C[0x4];
} MeshNode;
typedef struct ActShad {
     f32   unk00;
     void *unk04;
     f32   unk08;
} UnkCC;
typedef struct ActSkel {
     u8 pad00[0xC];
     MeshNode *unk0C;
} UnkC8;
typedef struct Unk300 {
     u8   pad000[0x20];
     s16  unk020;
     s8   unk022;
     u8   pad023[0x5];
     u32  unk028;
     u8   pad02C[0x4];
     f32  unk030;
     Vec3f unk034;
     u8   pad040[0x18];
     Vec3f unk058;
     u8   pad064[0x10];
     f32  unk074;
     Vec3f unk078;
     Vec3f unk084;
     f32  unk090[0x3];
     Quat unk09C;
     Quat unk0AC;
     f32  unkBC;
     f32  unkC0;
     f32  unkC4;
     UnkC8 *unkC8;
     UnkCC *unkCC;
     UnkD0 *unkD0;
     UnkD4 *unkD4;
     UnkD8 *unkD8;
     UnkDC *unkDC;
     u8   pad0E0[4];
     NmeAi unkE4;
     SfxSlot unk2C8[2];
} Unk300;
typedef struct Unk5AC {
     s16    unk00;
     u8     pad002[0x14];
     s16    unk16;
     u8     pad018[0x6];
     s16    unk1E;
     u8     pad020[0x3];
     u8     unk23;
     u8     pad024[0x4CC];
     Actor *unk4F0;
     Vec3f  unk4F4;
     s16    unk500;
     s16    unk502;
     u8     pad504[0x42];
     s16    unk546;
     u8     pad548[0x64];
} Unk5AC;
typedef struct Eye {
     u8     pad000[0x100];
     Vec3f *unk100;
     u8     pad104[0x4];
     Vec3f *unk108;
     u8     pad10C[0x70];
} Eye;
extern Eye D_8028F9C8;
extern u8 D_802996A8[59];
extern Unk300 D_802996E8[];
typedef struct Unk164 {
     s32   unk00;
     Unk300 *unk04;
     Vec3f unk08;
     s16   unk14;
     s16   unk16;
     u8    pad018[0x6];
     s8    unk1E;
     s8    unk1F;
     u8    pad020[0xF0];
     Vec3f unk110;
     u8    pad11C[0x48];
} Unk164;
extern Unk5AC D_8028FBD8;
extern Unk164 D_8029F468;
extern UnkD0 D_801ED8F0[];
extern char D_80109D04[];
extern char D_80109D0C[];
extern s32   func_80148F10(Spread *box, Vec3f *p);
extern s32   func_80160E80(Unk300 *o, Vec3f *pos, f32 arg2);
extern s32   func_80193298(Unk300 *o, Vec3f *pos, f32 arg2, s32 flags);
extern s32   func_801936CC(Unk300 *o, Vec3f *pos, f32 arg2, s32 flags);
extern f32   sqrtf(f32 x);
extern void  func_80142928(Unk300 *o, u8 *name, f32 x, f32 y, f32 z, s32 arg5);
extern u8   *D_801F00A8[];
extern Actor D_802902D8;
extern Actor D_8029F978;
extern void  func_8016049C(Unk300 *o, f32 a, f32 b);
extern s32  sprintf(void *buf, void *fmt, ...);
extern void func_80133998(void *arg0, s32 arg1, u8 arg2, u8 arg3, f32 arg4);
extern void func_801B70F8(Vec3f *pos, s32 arg1, f32 arg2, f32 arg3);
extern struct Pcl *func_801B66D4(s32 arg0, Vec3f *arg1, Vec3f *arg2, s32 arg3, s32 arg4);
extern f32   D_801F01A0;
extern Vec3f D_801ED3C4;
extern void func_801A9054(Unk300 *o, s32 arg1, s32 arg2);
extern void func_80178760(SfxSlot *s);
extern void func_80160728(Unk300 *o, f32 arg1);
extern void func_8014932C(Vec3f *a, Vec3f *b);
extern void func_80178704(SfxSlot *s);
void func_80195794(Unk300 *o);
extern void func_8019A47C(Unk300 *o);
extern void func_8015CB44(Unk300 *o);
extern s32  func_80139CA0(u8 *name);
extern void func_80151FD0(UnkC8 **dst, s32 handle, u8 *name, s32 arg3);
extern void func_801B7764(Vec3f *pos, s32 arg1, s32 arg2);
extern f32  D_801EEB58;
extern f32  D_801F00A0;
extern UnkC8 *D_802996E4;
void func_80195CD4(Unk300 *o, s32 idx);
f32 func_8019655C(Unk300 *o);
extern f32  func_8015B524(Vec3f *pos, void **arg1, void **arg2, UnkD8 *col);
typedef struct NmeType {
     s32 unk00;
     f32 scale;
     s32 unk08;
} NmeType;
extern NmeType D_801EFDE4[];
typedef struct WidgetDesc {
     u8  pad00[0xC];
     u16 unk0C;
     u16 unk0E;
} WidgetDesc;
typedef struct Garib {
     u8    pad00[0x8];
     f32   unk08;
     u8    pad0C;
     s8    unk0D;
     u8    unk0E;
     u8    unk0F;
     f32   unk10;
     f32   unk14;
     u8    unk18[8];
     WidgetDesc *unk20;
     Vec3f unk24;
     u8    pad30[0x5];
     u8    unk35;
     u8    unk36;
     u8    unk37;
     u8    pad38;
     u8    unk39;
     s8    unk3A;
     s8    unk3B;
     u8    pad3C[0x14];
     f32   unk50;
     void *unk54;
     u8    pad58[0x58];
} Garib;
typedef struct GaribGp {
     u8    pad00[0x8];
     u8    unk08[0xB8];
     Vec3f unkC0;
     f32   unkCC;
     u8    unkD0;
     u8    unkD1;
     u8    padD2[0x6];
} GaribGp;
typedef struct Pcl {
     u8    pad000[0x24];
     s16   unk24;
     u8    pad026[0x2];
     s32   unk28;
     u8    pad02C[0x2C];
     Vec3f unk58;
     u8    pad064[0xC];
     f32   unk70;
     u8    pad074[0x72];
     s16   unkE6;
     u8    pad0E8[0x18];
     s16   unk100;
     s16   unk102;
     u8    pad104;
     u8    unk105;
     u8    unk106;
     u8    unk107;
     u8    pad108[0xC];
     u16   unk114;
     u16   unk116;
     u8    pad118[0x2];
     s16   unk11A;
     s16   unk11C;
} Pcl;
typedef struct NodeM {
     u8    pad00[0x2C];
     s16   unk2C;
     u8    pad2E[0xE];
     Vec3f unk3C;
     u8    pad48[0x5C];
     Quat  unkA4;
} NodeM;
extern GaribGp *D_801EFDD0;
extern WidgetDesc D_801EFD64[];
extern s32 D_80297BEC;
extern f32 D_801F1A6C;
extern void func_8018E260(s32 arg0);
extern void func_8018B3FC(GaribGp *g);
extern void func_8018B47C(void *arg0);
extern void func_8018B48C(GaribGp *gp, Garib *g);
extern void func_8014B7F0(void *self, WidgetDesc *desc, s16 arg2);
extern void func_8014AC1C(void *self, void *after);
extern NodeM *func_801AA5BC(s32 arg0);
extern void func_801A8E54(NodeM *n);
void func_80195224(s32 idx);
extern void func_8015D020(Unk300 *o);
extern void func_801AE0CC(Unk300 *o, s16 arg1);
extern void func_80198C20(Unk300 *o);
void func_801966D8(Unk300 *o);
void func_801971A8(Vec3f *pos);
void func_80196610(Unk300 *o);
extern s32 D_80290188[25];
extern void func_801ADDC4(Unk300 *o, s32 arg1, s32 arg2);
void func_80195D50(Unk300 *o);
extern f32  func_80147460(f32 y, f32 x);
extern void func_80133900(Unk300 *o);
extern void func_8015C840(Unk300 *o);
extern void func_801982F0(Unk300 *o);
extern void func_80197794(Unk300 *o, s32 arg1, s32 arg2);
extern void func_801764A8(void);
extern void func_80173F6C(s32 arg0);
extern void func_80167604(s32 arg0);
extern void func_80191284(Unk300 *o, s32 idx);
extern void func_801919F4(Unk300 *o, s32 idx);
void func_80191794(Unk300 *o, f32 x, f32 y, f32 z, s32 arg4, f32 arg5, s32 arg6);
void func_8019149C(MeshNode *n);

/* NME_FOLLOWPLAYER: walk (func_801936CC) or, for an enemy whose unkD4->unk08
 * is 1, fly (func_80193298) to the target's position plus the instruction's
 * offset.  The target is the player (flag 0x40), the ball (0x80) or the
 * nearer of the two (0x100); it gives up, returning 0, while the player or
 * the ball is in a state that cannot be followed, and when the enemy has a
 * home box (unk1AC, a size above zero) that the target is outside.
 *
 * Three things here are the ROM's and one is not:
 *  - `in` is a variable.  The ROM keeps o+0xE4 in $s2 from the top and reads
 *    the operands off it; with o->unkE4.instr written out at each use the
 *    function is 111 words for 114 (97/114 LCS).
 *  - The two "cannot be followed" tests are written in both places they
 *    apply; cross-jumping merges them, as it does the stores to `target`.
 *  - With no flag set `target` is used unassigned after the error message:
 *    0x80194274 falls into 0x80194294 with nothing having written $s0.  Same
 *    as func_80193FC8, whose comment has the alternatives that were built.
 *  - NOT decided: `r`.  "if (..) return f(); else return g();" in the form
 *    "if (!=) return g(); return f();" is byte-identical; the plain
 *    "if (==) return f(); return g();" puts the calls the other way round
 *   (111/114).
 *       The result variable keeps the if/else its two siblings have. */
s32 func_8019418C(Unk300 *o) {
    s32 r;
    Instr *in = &o->unkE4.instr;
    Vec3f *target;
    Vec3f v;

    if (in->unk28 & 0x40) {
        if (D_8028FBD8.unk1E != 0) {
            return 0;
        }
        if (D_802902D8.unkD4->unk04 == 0x1C) {
            return 0;
        }
        target = &D_802902D8.unk34;
    } else if (in->unk28 & 0x80) {
        if (D_8029F468.unk1E == 2) {
            return 0;
        }
        target = &D_8029F978.unk34;
    } else if (in->unk28 & 0x100) {
        if (func_80148EBC(&D_802902D8.unk34, &o->unk034) < func_80148EBC(&D_8029F978.unk34, &o->unk034)) {
            if (D_8028FBD8.unk1E != 0) {
                return 0;
            }
            if (D_802902D8.unkD4->unk04 == 0x1C) {
                return 0;
            }
            target = &D_802902D8.unk34;
        } else {
            if (D_8029F468.unk1E == 2) {
                return 0;
            }
            target = &D_8029F978.unk34;
        }
    } else {
        func_80139D70(sprintf(D_8025D578, "NME_FOLLOWPLAYER:error no player specified\n"));
    }
    if (o->unkE4.unk1AC.range.x > 0.0f) {
        if (!func_80148F10(&o->unkE4.unk1AC, target)) {
            return 0;
        }
    }
    v.x = target->x + in->unk04.ofs.x;
    v.y = target->y + in->unk04.ofs.y;
    v.z = target->z + in->unk04.ofs.z;
    if (o->unkD4->unk08 == 1) {
        r = func_80193298(o, &v, in->unk1C.f, in->unk28);
    } else {
        r = func_801936CC(o, &v, in->unk1C.f, in->unk28);
    }
    return r;
}
