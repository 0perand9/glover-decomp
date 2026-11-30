/* func_80193D60 (src/code_80191120.c) -- BYTE-EXACT, 154/154, AND NOT LANDED:
 * it needs the owner's ruling.
 *
 * THE QUESTION.  The only spelling found that reproduces the ROM reads the
 * local `r` on a path where nothing has assigned it, because the ROM
 * reads $s1 on a path where nothing has written it:
 *
 *   0x80193D94 `blez $v0,0x80193DE0` (unk178 <= 0), 0x80193DE8 `bnez
 *   $v0,0x80193E60` (flag 0x4000 set; the `addu $s1,$zero,$zero` that zeroes
 *   it sits two instructions further on, in the delay slot of the NEXT
 *   branch), then 0x80193E64 `sltu $v1,$zero,$s1`.  In C terms the read only
 *   happens when unk178 is negative (`unk178 == 0 || r != 0` short-circuits
 *   at zero); the machine code reads the register whenever the path is
 *   taken.
 *
 * Reading a variable that was never assigned is on the contract's forbidden
 * list, and where the ROM itself requires it the rule is to keep the pragma
 * and ask.  So: the body below is what the ROM has, and the pragma stays
 * until someone who can rule has looked at it.
 *
 * WHAT WAS BUILT TO EXCLUDE AN ASSIGNMENT (rcmp.py, relocations resolved):
 *   `s32 r = 0;` and no assignment in the arm
 *       154 built, 105/154 positional, 151/154 LCS
 *   `else { r = 0; if (!(flags & 0x4000)) { ... } }`
 *       154 built, 138/154 positional, 151/154 LCS
 *   no second pointer `p` (the last test through `o`)
 *       151 built, 150/154 LCS
 * Any assignment costs an instruction or moves one; the ROM has none.
 *
 * MEASURED.  The body was verified in place: with it in src/code_80191120.c
 * instead of the pragma, `make verify` was byte-for-byte (measured in the
 * working tree together
 * with the four NME_* functions held back for the same reason; not committed).
 * To land it: replace the pragma with the function below (and its comment);
 * the types, prototypes and globals it uses are all in the file already.
 * The preamble here is src/code_80191120.c's as of 4828731, comments
 * stripped, so that this file scores on its own:
 *
 *   bash notes/code_8010E0D0/cc.sh notes/nearmiss/func_80193D60_154of154_NEEDS_RULING.c o.o
 *   python notes/code_8010E0D0/rcmp.py o.o func_80193D60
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
     u8    pad18C[0x8];
     s16   unk194;
     u8    pad196[0x2];
     s32   unk198;
     s16   unk19C;
     u8    pad19E[0xE];
     Spread unk1AC;
     u8    pad1C4[0x8];
     f32   unk1CC;
     s16   unk1D0[3];
     u8    pad1D6[0x2];
     Vec3f unk1D8;
} NmeAi;
typedef struct ActBeh {
     u8  pad00[0x44];
     s32 unk44;
     f32 unk48;
     u8  pad4C[0x4];
} UnkD0;
typedef struct ActStats {
     u8  pad00[0x2];
     s8  unk02;
     u8  pad03;
     s16 unk04;
     u8  pad06[0x2];
     u8  unk08;
     u8  pad09[0x27];
     s16 unk30;
} UnkD4;
typedef struct UnkD8Elem {
     f32 unk00;
     u8  pad04[0x14];
     f32 unk18;
     u8  pad1C[0x2];
     u16 flags;
     u8  pad20[0x4];
} UnkD8Elem;
typedef struct ActCol {
     u8 pad000[0x5C];
     UnkD8Elem arr[8];
     u8 pad17C[0xC];
     u8 unk188;
     u8 pad189[0x2];
     u8 count;
} UnkD8;
typedef struct ActAnim {
     u8  pad00[0x8];
     s32 unk08;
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
     u8   pad02C[0x8];
     Vec3f unk034;
     u8   pad040[0x18];
     f32  unk058;
     f32  unk05C;
     f32  unk060;
     u8   pad064[0x10];
     f32  unk074;
     f32  unk078[0x9];
     Quat unk09C;
     u8   pad0AC[0x10];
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
     u8     pad000[0x1E];
     s16    unk1E;
     u8     pad020[0x4D0];
     Actor *unk4F0;
     u8     pad4F4[0xB8];
} Unk5AC;
extern u8 D_802996A8[59];
extern Unk300 D_802996E8[];
typedef struct Unk164 {
     s32   unk00;
     Unk300 *unk04;
     u8    pad008[0x16];
     s8    unk1E;
     u8    pad01F[0x145];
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
extern void *func_801B66D4(s32 arg0, Vec3f *arg1, Vec3f *arg2, s32 arg3, s32 arg4);
extern f32   D_801F01A0;
extern Vec3f D_801ED3C4;
extern void func_801A9054(Unk300 *o, s32 arg1, s32 arg2);
extern void func_80178760(SfxSlot *s);
extern void func_80178704(SfxSlot *s);
extern void func_80195794(Unk300 *o);
extern f32  func_8015B524(Vec3f *pos, void **arg1, void **arg2, UnkD8 *col);
extern Vec3f D_801EFDE8[];
extern void func_80195224(s32 idx);
extern void func_801ADDC4(Unk300 *o, s32 arg1, s32 arg2);
extern void func_80195D50(Unk300 *o);
extern f32  func_80147460(f32 y, f32 x);
extern void func_80133900(Unk300 *o);
extern void func_8015C840(Unk300 *o);
extern void func_801982F0(Unk300 *o);
extern void func_80197794(Unk300 *o, s32 arg1, s32 arg2);
extern void func_801764A8(void);
extern void func_80173F6C(s32 arg0);
extern void func_80191284(Unk300 *o, s32 idx);
extern void func_801919F4(Unk300 *o, s32 idx);
void func_80191794(Unk300 *o, f32 x, f32 y, f32 z, s32 arg4, f32 arg5, s32 arg6);
void func_8019149C(MeshNode *n);

__inline void func_80193C2C(Unk300 *o) {
    Vec3f p;
    Spread s;
    f32 r;

    s = o->unkE4.instr.unk04.area;
    r = o->unkE4.instr.unk1C.i;
    do {
        p.x = s.base.x + func_80147000((s32)s.range.x);
        if (o->unkD4->unk08 != 0) {
            p.y = s.base.y + func_80147000((s32)s.range.y);
        } else {
            p.y = o->unk034.y;
        }
        p.z = s.base.z + func_80147000((s32)s.range.z);
    } while (func_80148EBC(&o->unkE4.unk17C, &p) < r * r);
    o->unkE4.unk17C = p;
}

void func_80193D60(Unk300 *o) {
    Unk300 *p = o;
    f32 h = o->unk074 + 20.0f;
    s32 r;

    if (o->unkE4.unk178 > 0) {
        if (o->unkD4->unk08 == 1) {
            r = func_80193298(o, &o->unkE4.unk17C, h, o->unkE4.instr.unk28);
        } else {
            r = func_801936CC(o, &o->unkE4.unk17C, h, o->unkE4.instr.unk28);
        }
    } else if (!(o->unkE4.instr.unk28 & 0x4000)) {
        r = 0;
        if (o->unk020 == 0x18) {
            func_80133998(o, 0xD, 0, 0, 0.0f);
            func_80133998(o, 0xF, 1, 1, 0.0f);
        } else if (o->unkE4.instr.unk28 & 0x40000) {
            func_80133998(o, 9, 1, 0, 0.0f);
        } else {
            func_80133998(o, 0xF, 1, 0, 0.0f);
        }
    }
    if (o->unkE4.unk178 == 0 || r != 0) {
        func_80193C2C(o);
        if (r != 0) {
            if (p->unk020 == 0x18) {
                if (o->unkE4.unk178 > 0) {
                    func_80197794(o, 1, 0);
                }
            }
        }
    }
}
