/*
 * vram 0x8012C5E0-0x801326F0 (0x6110 bytes, 13 functions), -O2.
 *
 * Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
 * had no translation unit at all; nothing here is decompiled yet, so the
 * value of the file is the boundary. Method and oracles:
 * notes/MAIN_CARVE.md.
 *
 * rodata run 12: 0x801019D0-0x80101F63, owned (glover.yaml,
 * `[0x29D0, .rodata, code_8012C5E0]`). The "$Revision:" pair at its head is
 * the D_801019D0 pragma below; behind it each function's literals follow in
 * function order: cc1's strings and func_8012C5E0's jump table, then the
 * floats and doubles the period assembler pooled, first use first, with no
 * alignment. Nothing outside 0x8012C5E0-0x801326F0 references into the run,
 * and no function in this object references outside it. The thirteen bytes
 * from 0x80101F63 to the next object's pair are debris, not this object's:
 * a bin subsegment of their own in glover.yaml.
 *
 * LOWER boundary 0x8012C5E0 -- FILL, the 0x00000177 word described as code_8012C2B0.c's upper seam.
 * Corroborated by optimisation level: -O0 below, -O2 here.
 *
 * UPPER boundary 0x801326F0 -- FILL. jr $ra at 0x801326DC, delay slot 0x801326E0, then three words at
 * 0x801326E4 -- 0x00000000 0x00000000 0x00000600. The last is not an
 * instruction, so this is FILL and not a two-word PAD.
 */
#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* The types below are this file's views of objects other files own; a member
 * is named when a function here touches it. */

/* An object's path (Obj+0x38), as src/code_80179810.c has it: a countdown,
 * the direction of travel, the stop being made for and the one last
 * reached. */
typedef struct AnimSeg {
    /* 0x00 */ s16 unk00;
    /* 0x02 */ s16 unk02;
    /* 0x04 */ f32 unk04;
    /* 0x08 */ u8  unk08[4];
} AnimSeg; /* 0x0C */

/* An object's own rotation (Obj+0x2C; src/code_80179810.c's Spin). */
typedef struct Spin {
    /* 0x00 */ u8    pad00[0x28];
    /* 0x28 */ f32   unk28;
} Spin;

typedef struct Stop {
    /* 0x00 */ Vec3f pos;
} Stop;

typedef struct Path {
    /* 0x00 */ Stop *stops[20];
    /* 0x50 */ s16   unk50;
    /* 0x52 */ u8    pad52[2];
    /* 0x54 */ s8    unk54;
    /* 0x55 */ u8    unk55;
    /* 0x56 */ u8    unk56;
    /* 0x57 */ u8    unk57;
    /* 0x58 */ f32   unk58;
} Path; /* 0x5C */

/* A moving object, the node of the list at 0x802904D4 (src/code_80179810.c's
 * Obj, 0x180 bytes there; it carries an actor at +0x80). */
typedef struct Obj {
    /* 0x000 */ struct Obj *prev;
    /* 0x004 */ struct Obj *next;
    /* 0x008 */ u8    pad008[0x24];
    /* 0x02C */ Spin *unk2C;
    /* 0x030 */ u8    pad030[8];
    /* 0x038 */ Path *unk38;
    /* 0x03C */ u8    pad03C[0x44];
    /* 0x080 */ Actor act;
} Obj;

/* The camera object at 0x8028F9C8 (src/code_80162BE0.c's Camera has the
 * whole of it; an actor at +4). */
typedef struct Camera {
    /* 0x000 */ f32   unk000;
    /* 0x004 */ Actor unk004;
    /* 0x0E8 */ u8    pad0E8[0x48];
    /* 0x130 */ s32   unk130;
    /* 0x134 */ Vec3f unk134;
    /* 0x140 */ u8    pad140[0x20];
    /* 0x160 */ f32   unk160;
} Camera;
extern Camera D_8028F9C8;

/* A body of water (src/code_801B4010.c's NodeJ): the height of its surface
 * is at +0x30. */
typedef struct NodeJ {
    /* 0x00 */ u8  pad00[0x30];
    /* 0x30 */ f32 unk30;
} NodeJ;

/* What D_80299244 points to: this file reads the float at +4 and stores
 * the one at +0x10. */
typedef struct Unk80299244 {
    /* 0x00 */ u8  pad00[4];
    /* 0x04 */ f32 unk04;
    /* 0x08 */ u8  pad08[8];
    /* 0x10 */ f32 unk10;
} Unk80299244;
extern Unk80299244 *D_80299244;

/* A save slot, six of them at 0x801EAA44 (src/code_80132940.c recovered it;
 * the two words are src/code_8011C7F0.c's). */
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
    /* 0x12 */ u8  pad12[0xA];
} SaveSlot; /* 0x1C */
extern SaveSlot D_801EAA44[];

/* An enemy's own state, the 0x1E4 bytes behind its actor record
 * (src/code_80191120.c's NmeAi, src/code_80197360.c's NmeCfg). */
typedef struct Instr {
    /* 0x00 */ s16 unk00;
    /* 0x02 */ u8  pad02[0x46];
} Instr; /* 0x48 */

typedef struct NmeAi {
    /* 0x000 [0x0E4] */ Instr instr;
    /* 0x048 [0x12C] */ u8    pad048[0x11C];
    /* 0x164 [0x248] */ s16   unk164;
    /* 0x166 [0x24A] */ u8    pad166[0xA];
    /* 0x170 [0x254] */ u8    unk170;
    /* 0x171 [0x255] */ u8    pad171[3];
    /* 0x174 [0x258] */ s32   unk174;
    /* 0x178 [0x25C] */ u8    pad178[0x10];
    /* 0x188 [0x26C] */ s32   unk188;
    /* 0x18C [0x270] */ u8    pad18C[8];
    /* 0x194 [0x278] */ s16   unk194;
    /* 0x196 [0x27A] */ s16   unk196;
    /* 0x198 [0x27C] */ u8    pad198[0x4C];
} NmeAi; /* 0x1E4 */

/* One enemy: the 0x300-byte records at 0x802996E8. */
typedef struct Unk300 {
    /* 0x000 */ Actor   actor;
    /* 0x0E4 */ NmeAi   ai;
    /* 0x2C8 */ SfxSlot sfx[2];
} Unk300; /* 0x300 */
extern Unk300 D_802996E8[];

extern Quat D_801E76E0;

/* One of an actor's collision records (ActCol+0x58, 0x24 bytes each;
 * src/code_80191120.c's Hit): a position, a radius and flags. */
typedef struct Hit {
    /* 0x00 */ Vec3f unk00;
    /* 0x0C */ u8    pad0C[0xC];
    /* 0x18 */ f32   unk18;
    /* 0x1C */ f32   unk1C;
    /* 0x20 */ u8    pad20[2];
    /* 0x22 */ u16   flags;
} Hit; /* 0x24 */

typedef struct ActCol {
    /* 0x000 */ u8  pad000[0x58];
    /* 0x058 */ Hit unk058[8];
    /* 0x178 */ u8  pad178[0x14];
} ActCol; /* 0x18C */

/* What func_801AA5BC and func_801A9054 hand out (src/code_801A8E30.c's Obj):
 * a list node carrying an actor record and two 0x38-byte sub-records. */
typedef struct ChunkSub {
    /* 0x00 */ u8  pad00[0x18];
    /* 0x18 */ s16 unk18;
    /* 0x1A */ s16 unk1A;
    /* 0x1C */ u8  pad1C[0x10];
    /* 0x2C */ s16 unk2C;
    /* 0x2E */ s16 unk2E;
    /* 0x30 */ u8  pad30[8];
} ChunkSub; /* 0x38 */

typedef struct Chunk {
    /* 0x000 */ struct Chunk *prev;
    /* 0x004 */ struct Chunk *next;
    /* 0x008 */ Actor    act;
    /* 0x0EC */ ChunkSub sub[2];
} Chunk;

typedef struct Box {
    /* 0x00 */ Vec3f min;
    /* 0x0C */ Vec3f max;
} Box;

typedef struct Cut {
    /* 0x00 */ u8  pad00[8];
    /* 0x08 */ s32 unk08;
} Cut;
extern Cut *D_801F9628;

/* The 0x5AC-byte object at 0x8028FBD8 (src/code_80165340.c's Unk5AC) and the
 * 25 words behind it. */
typedef struct Unk5AC {
    /* 0x000 */ u8  pad000[0x1E];
    /* 0x01E */ s16 unk1E;
    /* 0x020 */ u8  pad020[0x58C];
} Unk5AC;
extern Unk5AC D_8028FBD8;
extern s32 D_80290188[25];
extern s32 D_8029F460;
extern Vec3f D_801ED3C4;

#define VSUB(d, a, b) { (d)->x = (a)->x - (b)->x; (d)->y = (a)->y - (b)->y; (d)->z = (a)->z - (b)->z; }

/* The 26 records at 0x801F21BC, 0x2C bytes each: a line of text and the
 * eight bytes func_801320E8 copies to D_801F2198 beside it. */
typedef struct Unk801F21BC {
    /* 0x00 */ u8 unk00[0x20];
    /* 0x20 */ u8 unk20[0xC];
} Unk801F21BC; /* 0x2C */
extern Unk801F21BC D_801F21BC[];
extern u8 D_801F2198[];
extern u8 D_802AAFF0;

/* 8-byte records whose first word points to text. */
typedef struct Unk801EAF00 {
    /* 0x00 */ u8 *unk00;
    /* 0x04 */ u8  pad04[4];
} Unk801EAF00;
extern Unk801EAF00 D_801EAF00[];
extern s32 D_801F6CB0;
extern u8 D_801EC749;

typedef struct OSContPad {
    /* 0x0 */ u16 button;
    /* 0x2 */ s8  stick_x;
    /* 0x3 */ s8  stick_y;
    /* 0x4 */ u8  errno;
} OSContPad; /* 0x6 */
extern OSContPad D_801FB280[];

extern s32 D_801FA740;
extern s32 D_801FA744;
extern f32 D_801FA748;
extern s32 D_801FA74C;

#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif

#define VEC_LEN_XZ(v) sqrtf((v)->x * (v)->x + (v)->z * (v)->z)
#define VEC_SCALE_XZ(v, s) { (v)->x *= (s); (v)->z *= (s); }

typedef struct ObjList {
    /* 0x00 */ s32 count;
    /* 0x04 */ Obj sentinel;
} ObjList;
extern ObjList D_802904D0;

extern Vec3f D_801EE8E4;
extern u8 D_801EC748;

f32 sqrtf(f32 x);
s32 func_80148F10(Box *b, Vec3f *p);
void func_80167604(s32 a);
void func_8019321C(Unk300 *o);
void func_80197794(Unk300 *o, s16 i, s32 arg2);
void func_801982F0(Unk300 *o);
void func_80133998(void *o, s32 arg1, u8 arg2, u8 arg3, f32 arg4);
void func_801B362C(Actor *arg0, s32 arg1, s32 arg2, f32 arg3);
void func_8018D39C(s32 arg0);
void func_801B760C(Vec3f *v);
f32 func_80147460(f32 y, f32 x);
Chunk *func_801A9054(void *arg0, s32 arg1, s32 arg2);
Chunk *func_801AA5BC(s32 arg0);
void func_801A96A8(Chunk *c, s32 arg1, s32 arg2);
void func_801A8E54(Chunk *c);
void func_801785E0(SfxSlot *slot, s16 arg1, s16 arg2, Vec3f *pos, s16 arg4);
s32 func_80133E24(Unk300 *o, f32 arg1);
void func_80178704(SfxSlot *s);
void func_801BC43C(void);
void *func_801469E4(s16 x, s16 y, u8 r, u8 g, u8 b, u8 a, f32 sx, f32 sy, u8 state, void *text, u8 centered);
s32 func_801399EC(u8 pad);
void func_80114784(void);
Obj *func_8017DBA0(s32 id);
Obj *func_8017DBD8(Obj *n, s32 id);
void func_8011FF40(s32 level);
void func_80114740(void);
f32 func_8015B524(Vec3f *pos, void **arg1, void **arg2, struct ActCol *col);
NodeJ *func_801B5458(s32 id);
void func_80130620(Obj *o, s32 stop);

/* The unreferenced "$Revision: 1.17 $" / "$Revision: 1.49 $" pair that opens
 * the object's .rodata. Nothing points at it, so splat cannot migrate it
 * into a function and it leads the file by hand. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_8012C5E0/D_801019D0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012C5E0/func_8012C5E0.s")

/* Keep the player and the ball inside a circle of radius 1100 about the
 * origin (their positions are normalised and scaled back out to it), and
 * while enemy 0 is not in state 1 turn object 1: for the first 60 frames
 * (the enemy's unk188 counts them) about the axis at 0x801E76E0, by pi, and
 * after that not at all.
 *
 * The positions go through the vector macros (notes/code_80162BE0/README.md):
 * the ROM forms &actor.unk34 once in $s0, reads x at 0($s0) and z by absolute
 * address. With direct members cse relates the two and z is 8($s0): 104
 * instructions for 106. */
void func_8012D22C(void) {
    Obj *o;

    if (VEC_LEN_XZ(&D_802902D8.unk34) > 1100.0f) {
        func_80149604(&D_802902D8.unk34);
        VEC_SCALE_XZ(&D_802902D8.unk34, 1100.0f);
    }
    if (VEC_LEN_XZ(&D_8029F978.unk34) > 1100.0f) {
        func_80149604(&D_8029F978.unk34);
        VEC_SCALE_XZ(&D_8029F978.unk34, 1100.0f);
    }
    if (D_802996E8[0].actor.unk22 != 1) {
        o = func_8017DBA0(1);
        if (D_802996E8[0].ai.unk188++ < 60) {
            func_80149568((Vec3f *)&D_801E76E0);
            o->unk2C->unk28 = 3.1415927f;
            o->act.unk28 |= 0x4000;
            func_80148C3C(&o->act.unkAC, &D_801E76E0);
        } else {
            o->act.unkAC.w = 0.0f;
        }
    }
}

/* Set an actor's speed (ActBeh.unk0C, with unk04 at 0.8 of it) and the rate
 * of its animation segment 15 from one of three presets.
 *
 * `__inline`, not static: the ROM has it here out of line and open-coded
 * three times in func_8012D478 (0x8012D520, 0x8012E4B0, 0x8012EC98), each
 * copy with the same six constants pooled again.
 *
 * `speed` and `rate` are read unassigned when `kind` is not 1, 2 or 3, and
 * that is the ROM's: 0x8012D3F0 (kind < 1) and 0x8012D3FC (kind > 3) jump
 * straight to the stores at 0x8012D43C, which write $f0 and $f4 with nothing
 * on those paths having set either (the loads at 0x8012D408..0x8012D438 are
 * all skipped). Built with an assignment: initialisers at the declarations
 * 43 instructions for 41, a `default:` arm 45. */
__inline void func_8012D3D4(Actor *a, s32 kind) {
    f32 speed;
    f32 rate;

    switch (kind) {
    case 3:
        speed = rate = 1.0f;
        break;
    case 2:
        speed = 1.6f;
        rate = 1.4f;
        break;
    case 1:
        speed = 2.3f;
        rate = 2.0f;
        break;
    }
    a->unkD0->unk0C = speed;
    a->unkD0->unk04 = a->unkD0->unk0C * 0.8;
    a->unkDC->unk48[15].unk04 = rate;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012C5E0/func_8012D478.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012C5E0/func_8012EFD0.s")

/* Send the first object with this id (src/code_80179810.c's search, started
 * from the list's sentinel) towards a stop of its path. No NULL check: the
 * ROM hands func_8017DBD8's result straight on. */
void func_801305D8(s16 id, s16 stop) {
    func_80130620(func_8017DBD8(&D_802904D0.sentinel, id), stop);
}

/* Make an object's Path head for stop `stop`: start its countdown, and aim one
 * short of the stop from below (direction 1) or one past it from above
 * (direction -1); nothing if it is the stop last reached.
 *
 * `stop` is an s32 compared as (s16): the ROM leaves the incoming $a1 alone
 * (it is what `stop - 1` / `stop + 1` add to) and sign-extends it into a
 * register of its own, $a3 through $v0. Declared s16, the parameter is
 * extended in place and the raw value copied to $a2 first: 24 instructions
 * for the ROM's 23. */
void func_80130620(Obj *o, s32 stop) {
    if (o->unk38->unk57 != (s16)stop) {
        o->unk38->unk50 = 1;
        if (o->unk38->unk57 < (s16)stop) {
            o->unk38->unk56 = stop - 1;
            o->unk38->unk54 = 1;
        } else {
            o->unk38->unk56 = stop + 1;
            o->unk38->unk54 = -1;
        }
    }
}

/* On frame 0 give every moving object a shadow record (func_80142700 with
 * flag 8) and the floor under it; then set the camera's unk160 and the
 * +0x10 of what D_80299244 points to, from the height of water 0x9F. */
void func_8013067C(void) {
    Obj *o;
    void *sp10;

    if (D_802004E0 == 0) {
        for (o = D_802904D0.sentinel.prev; o != &D_802904D0.sentinel; o = o->prev) {
            func_80142700(&o->act, 8);
            o->act.unkCC->unk00 = func_8015B524(&o->act.unk34, &o->act.unkCC->unk04, &sp10, NULL);
        }
    }
    D_8028F9C8.unk160 = 200.0f;
    D_80299244->unk10 = func_801B5458(0x9F)->unk30 - D_80299244->unk04;
}

/* On frame 0, for each of five bits of the save slot (bit i of unk08, or for
 * i == 3 bit 3 of unk04, each shifted up by five per world), exchange the
 * positions of objects 11 + i and 21 + i.
 *
 * The exchange is written out in both arms: cross-jumping merges them from
 * the second func_8017DBA0 call on (0x80130818), with only the two id
 * computations left apart. */
void func_8013072C(void) {
    s16 i;
    Obj *a;
    Obj *b;
    Vec3f tmp;

    if (D_802004E0 == 0) {
        for (i = 0; i < 5; i++) {
            if (i == 3) {
                if ((D_801EAA44[D_801EAB24].unk04 >> ((D_801E7530[0].unk03 - 1) * 5 + 3)) & 1) {
                    a = func_8017DBA0(0xE);
                    b = func_8017DBA0(0x18);
                    tmp = a->act.unk34;
                    a->act.unk34 = b->act.unk34;
                    b->act.unk34 = tmp;
                }
            } else {
                if ((D_801EAA44[D_801EAB24].unk08 >> ((D_801E7530[0].unk03 - 1) * 5 + i)) & 1) {
                    a = func_8017DBA0(i + 0xB);
                    b = func_8017DBA0(i + 0x15);
                    tmp = a->act.unk34;
                    a->act.unk34 = b->act.unk34;
                    b->act.unk34 = tmp;
                }
            }
        }
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012C5E0/func_801308A4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012C5E0/func_80131424.s")

/* The frame of the fly-through func_80132648 starts. In its first ten frames
 * it looks at bit 4 + 5 * i of the save slot's unk08 for six worlds
 * (D_801FA74C is left saying whether the LAST of them is clear: it is zeroed
 * on every pass of the loop). If that leaves D_801FA74C zero, from frame 1300
 * on it shows the 26 records at 0x801F21BC one after another, a new one every
 * 100 frames: the record's eight bytes copied to D_801F2198 and drawn as a
 * line sliding in from the right, its text sliding in from the left, both
 * fading over the last 20 frames. Then enemy 0 is held between 20 and 40
 * above its floor, and a button (or a text record that opens with a space)
 * ends the fly-through.
 *
 * What the ROM decided:
 *  - `t` is a variable: the remainder is computed once (0x80132198) and its
 *    register read again behind the join at 0x80132240. Written out twice it
 *    is computed twice (358 instructions for 344).
 *  - `mask` is a variable, as in func_801230A8's copy of this loop in
 *    src/code_8011C7F0.c. Written into the test, `x & (1 << n)` is turned by
 *    fold into `(x >> n) & 1` (the srav/andi func_8013072C has, 342/344);
 *    the ROM has `sllv` / `and`. The member stays s32 as every file has it:
 *    no reference in the ROM shifts it unsigned. (A (u32) cast on either
 *    operand also stops fold and is byte-identical; the variable is the
 *    sibling's spelling and needs no claim about signedness.)
 *  - the slide is `x + MIN(MAX(-50.0f, -x / 4.0f), 50.0f)`: the tests come
 *    out in the ROM's order (below -50, below 50, below -50 again) only with
 *    the constant first in the MAX.
 *  - D_801FA740/44/48/4C are scalars: each is reached by absolute address
 *    at every reference, with two or more in a block. The alpha is the low
 *    byte of the s32 D_801FA744 (lbu D_801FA747). */
void func_801320E8(void) {
    s32 i;
    s32 t;
    s32 mask;

    if (D_802004E0 < 10) {
        D_801FA740 = 0;
        for (i = 0; i < 6; i++) {
            D_801FA74C = 0;
            mask = 1 << (i * 5 + 4);
            if ((D_801EAA44[D_801EAB24].unk08 & mask) == 0) {
                D_801FA74C = 1;
            }
        }
    }
    if (D_801FA74C == 0) {
        t = D_802004E0 % 100;
        if (t == 0 && D_802004E0 > 1300) {
            D_801FA744 = 0xFF;
            D_801FA748 = 320.0f;
            D_801FA740 = (D_801FA740 + 1) % 26;
        }
        if (t > 80) {
            D_801FA744 -= 15;
            if (D_801FA744 < 0) {
                D_801FA744 = 0;
            }
        }
        if (D_802004E0 >= 1300) {
            D_801FA748 = D_801FA748 + MIN(MAX(-50.0f, -D_801FA748 / 4.0f), 50.0f);
            if (D_801FA748 < 1.0f) {
                D_801FA748 = 1.0f;
            }
            for (i = 0; i < 8; i++) {
                D_801F2198[i] = D_801F21BC[D_801FA740].unk20[i];
            }
            func_801BC43C();
            func_8012C2B0(D_801F2198, 0xFF, 8);
            func_80145680(1);
            func_801469E4(D_801FA748 + 160.0f, 0x6E, 0xFF, 0xFF, 0xFF, D_801FA744, 1.0f, 1.0f, 1, &D_802AAFF0, 1);
            func_80145680(0);
            func_801469E4(160.0f - D_801FA748, 0x87, 0xFF, 0xFF, 0xFF, D_801FA744, 1.0f, 1.0f, 1, D_801F21BC[D_801FA740].unk00, 1);
        }
    }
    if (D_802996E8[0].actor.unkCC->unk00 < 20.0f && D_802996E8[0].actor.unkCC->unk00 != -1.0f) {
        D_802996E8[0].actor.unk58.y += 0.75;
    }
    if (D_802996E8[0].actor.unkCC->unk00 > 40.0f) {
        D_802996E8[0].actor.unk58.y -= 0.2;
    }
    if (*D_801EAF00[D_801F6CB0].unk00 == ' ' || (D_801EC749 != 0 && !(D_801E7530[0].unk54 & 1) && D_801E7530[0].unk5C == 0 && D_801E7530[0].unk0C == 0 && (func_801399EC(D_80202218) != 0 || (D_801FB280[D_80202218].button & 0x8000) || (D_801FB280[D_80202218].button & 0x4000)))) {
        D_801EE8E4.x /= 2.0f;
        D_801EE8E4.z /= 2.0f;
        func_80128DF8(0xF, 1, 1);
    }
    if (D_802004E0 > 20) {
        func_80114784();
    }
}

/* Start the fly-through of level 0x2D: tell the loader thread, reset the game
 * state's unk54, the two frame counters and the level, and double the x and
 * z of the vector at 0x801EE8E4.
 *
 * D_801EE8E4 is a Vec3f (or any struct with floats at +0 and +8): the ROM
 * forms its address once and reads and writes x through the register, while
 * z is two absolute accesses -- the anchor-and-refold shape of two members of
 * one object in a block. As two scalars both are absolute.
 *
 * IF THIS FUNCTION IS EVER RETURNED TO A PRAGMA, the bin subsegment at 0x2F63
 * in glover.yaml must go: its string is the last literal of the object's
 * .rodata and the bin carries the debris behind it; see the comment there. */
void func_80132648(void) {
    func_80155A44("setflythr2");
    func_80145680(0);
    D_801E7530[0].unk54 = 0;
    D_80201004 = 0;
    D_802004E0 = 0;
    func_8011FD80();
    D_801EE8E4.x *= 2.0f;
    D_801EE8E4.z *= 2.0f;
    func_8011FF40(0x2D);
    func_80114740();
    func_8014D548();
    D_801EC748 = 1;
}

