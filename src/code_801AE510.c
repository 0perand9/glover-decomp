/*
 * code_801AE510 -- vram 0x801AE510-0x801B4010, 29 functions, 23296 bytes.
 *
 * Object 10 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 46, ROM 0xC570..0xCAC0
 * (vram 0x8010B570..0x8010BAC0).  notes/TU_MAP.md's stamp oracle says a
 * file's literals begin at its "$Revision:" pair + 0x24, and
 * 0x8010B594 is referenced by func_801AE510 -- the first
 * rodata-referencing function of this text range.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.
 *
 * LOWER SEAM 0x801AE510.  FILL -- 00000800 00000700 at 0x801AE508.
 *
 * UPPER SEAM 0x801B4010.  FLUSH, AND THE ONE BET IN THIS CARVE. See the note below.
 *
 * WHY FOURTEEN.  Fourteen rcsid runs sit between code_80188F90's (run 36) and
 * the first library rodata, and there are exactly fourteen object starts in
 * 0x8018A9D0-0x801BC710 -- twelve fill-proved, two forced by the runs.
 * Nothing is left over on either side.  A fifteenth game object hiding in
 * here would have to emit no stamp, and no stampless game object has ever
 * been demonstrated in this ROM.
 *
 * -O2, verified for the whole subsegment and not inferred from a neighbour:
 * there is not one "addu $fp, $sp, $zero" anywhere in main1f, so no function
 * builds an -O0 frame pointer; the 77 $fp mentions are ordinary callee-saved
 * uses.
 *
 * RODATA IS NOW OWNED.  Run 46 is declared as a ".rodata, code_801AE510"
 * subsegment in glover.yaml, so this object emits its own pool: a function
 * here writes its floating constants as ORDINARY C LITERALS and fixup_asm
 * appends them to the function's pool in first-use order with no alignment,
 * exactly as the period assembler did.  Never as an extern and never as a
 * const global -- that makes the constant a MEM instead of a CONST_DOUBLE and
 * moves it to a different callee-saved FP register.  func_801B1498's jump
 * table, jtbl_8010B880, is likewise inside the run and now nameable.
 *
 * The functions decompiled before the carve still name their pooled f32s as
 * externs (D_8010B8AC/B0/B4, D_8010BAA8).  That links and is byte-exact, but
 * it is not what the original source said, and each one costs a standalone
 * pragma plus a force_not_migration:True entry to keep its bytes in the run.
 *
 * The pre-carve note in this header said a pooled double "cannot be referenced
 * at all: every one of them sits at an address 4 mod 8 ... 113 distinct pooled
 * doubles and NOT ONE has a label at its own address".  The 113 is right and
 * the conclusion was right; the diagnosis was half wrong.  57 of the 113 are
 * 8-aligned, typed correctly by spimdisasm, and do carry a label at their own
 * address; the 56 that are 4 mod 8 are the unnameable ones, because from the
 * ROM's %lo(X+4) / %lo(X+8) pair spimdisasm types the 8-aligned word at X as
 * an f64 and swallows the real double's high word.  16 of the still-pragma'd
 * functions in the two objects load one.  See src/code_801A8E30.c's header and
 * notes/MAIN1F_CARVE.md for the mechanism and the traps.
 */
/*
 * THE ONE BET IN THIS CARVE -- 0x801B4010 vs 0x801B4030.
 *
 * Run 46's last referencing function is func_801B3EF4 and run 47's first is
 * func_801B4078, which is 8 mod 16 and so cannot be an object start.  The
 * 16-byte-aligned function starts in the window are exactly two,
 * func_801B4010 and func_801B4030, and there is no fill at either: both are
 * flush.  check_boundaries.py reports SLOT for 0x801B4010.
 *
 * 0x801B4010 is chosen on the structure of the two functions.  They are the
 * init and the insert of one doubly-linked registry: func_801B4010 zeroes the
 * count at D_8029928C and points both D_80299250 and D_80299254 at the
 * sentinel, func_801B4030 increments that count and links a node in.  The
 * same init/insert pair opens object 1 of this very carve -- func_8018A9D0
 * (init of D_8029924C, setting D_80299244 and D_80299248) followed
 * immediately by func_8018A9F8 (insert) -- at the head of the object, and
 * that object's head is record-proved by "@streamb".  Below the window,
 * func_801B3EF4 is called only from 0x801AECB4, 0x801AED4C, 0x801AFB30 and
 * 0x801AFB68, every one of them inside code_801AE510, so the cut cannot go
 * any lower.
 *
 * WHAT WAS TRIED AND DID NOT SETTLE IT.  D_8029928C is referenced by both
 * candidates and by func_8011CD50 outside; D_80299250 by func_801B4030 and
 * three functions higher in code_801B4010, but also by func_801AC2F4 and
 * func_801ACDFC in code_801A8E30 and by two functions outside main1f.  Those
 * are .bss globals, so crossing an object seam proves nothing about it --
 * unlike a rodata literal.  The member-vs-scalar codegen oracle that settled
 * code_8014A5C0 cannot speak here either: func_801B4030 reaches D_80299250
 * both as -0x3C($v1) off a D_8029928C base and as a bare %lo, and for a
 * member at offset 0 those two spellings assemble to identical bytes.
 * func_801B4010's five callers are all in the `main` subsegment, so it is
 * non-static either way.
 *
 * WHY THE BET IS CHEAP.  Neither func_801B4010 nor func_801B4030 references
 * any rodata, so whichever way it falls the rodata ownership of both objects
 * is unchanged and no other function's spelling is affected.  The cost of
 * being wrong is one 0x20-byte function sitting in the wrong file.  If a
 * contradiction ever shows up in code_801AE510 or code_801B4010, come here
 * first.
 */

#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

struct Spawn;

typedef struct Vec3 {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
} Vec3;

/* 0x8029F46C..0x8029F487 is ONE object, and that is a codegen result rather
 * than an inference from adjacency.  func_801B1344 stores into +0x1A, +0x00,
 * +0x04 (a 12-byte copy) and +0x12 in that order, with the 12-byte copy sitting
 * BETWEEN the two scalar stores and the s16 store.  Declared as four separate
 * globals, sched1 pulls all three scalar stores past the copy to the end of the
 * block and every one of six source orderings comes out the same way -- gcc
 * 2.7's output_dependence tests aliasing, so stores to distinct SYMBOL_REFs are
 * free to reorder.  Declared as members of one object they stay put. */
typedef struct Party {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ Vec3 unk04;
    /* 0x10 */ u8 unk10[2];
    /* 0x12 */ s16 unk12;
    /* 0x14 */ u8 unk14[6];
    /* 0x1A */ u8 unk1A;
    /* 0x1B */ s8 mode;
} Party;

typedef struct Slot {
    /* 0x00 */ u8 unk00[0x44];
    /* 0x44 */ u32 unk44;
} Slot;

/* Same argument, one block further out: 0x8029F9A0, 0x8029F9D0 and 0x8029FA48
 * are one object.  With D_8029FA48 a separate global its load is the first
 * instruction of func_801B1344; as a member of the object the 12-byte copy
 * writes into, it lands where the ROM has it, immediately after that copy, and
 * the whole function falls into place.
 *
 * THE BASE IS 0x8029F978, not 0x8029F9A0.  func_801B3BB8 forms 0x8029F978 as
 * "addiu $s0,$v0,-0xC8" off a register holding 0x8029FA40, and cse's
 * use_related_value can only relate two values that share a symbol base -- it
 * has no way to subtract one global's address from another's.  So the object
 * starts at or below 0x8029F978 and 0x8029FA40 is its member at +0xC8.
 * 0x8029F978 is also what code_801A8E30.c's func_801AE244 compares an
 * Obj.unk164 against and what func_801B3EF4 passes to func_801B362C, so the
 * record at +0 is the part the rest of the game holds a pointer to. */
typedef struct Face {
    /* 0x00 */ u8 unk00[0xD];
    /* 0x0D */ u8 unk0D;
    /* 0x0E */ u8 unk0E;
} Face;

typedef struct World {
    /* 0x000 */ u8 unk000[0x28];
    /* 0x028 */ u32 flags;
    /* 0x02C */ s32 unk02C;
    /* 0x030 */ u8 unk030[4];
    /* 0x034 */ Vec3 unk034;
    /* 0x040 */ u8 unk040[0x18];
    /* 0x058 */ Vec3 unk058;
    /* 0x064 */ u8 unk064[0x48];
    /* 0x0AC */ Vec3 unk0AC;
    /* 0x0B8 */ f32 unk0B8;
    /* 0x0BC */ u8 unk0BC[0xC];
    /* 0x0C8 */ s32 unk0C8;
    /* 0x0CC */ Face *unk0CC;
    /* 0x0D0 */ Slot *unk0D0;
    /* 0x0D4 */ u8 unk0D4[4];
    /* 0x0D8 */ struct Spawn *unk0D8;
} World;

/* 0x80290300..0x802903B3 is one object, and the proof is a pair of opposite
 * signs rather than adjacency.  func_801AAC30 in code_801A8E30.c reaches
 * 0x8029030C and 0x80290330 as +0xC and +0x30 off a register holding
 * 0x80290300; func_801B13CC here reaches the same two addresses as -0xA4 and
 * -0x80 off a register holding 0x802903B0.  Only one object spans both. */
typedef struct Blk {
    /* 0x000 */ u32 flags;
    /* 0x004 */ u8 unk004[8];
    /* 0x00C */ u8 unk00C[0x24];
    /* 0x030 */ u8 unk030[0x18];
    /* 0x048 */ f32 unk048;
    /* 0x04C */ u8 unk04C[4];
    /* 0x050 */ f32 unk050;
    /* 0x054 */ f32 unk054;
    /* 0x058 */ u8 unk058[0x4C];
    /* 0x0A4 */ Face *unk0A4;
    /* 0x0A8 */ u8 unk0A8[4];
    /* 0x0AC */ struct Mode *unk0AC;
    /* 0x0B0 */ u8 *unk0B0;
} Blk;

/* Both of these are objects rather than bare scalars, and func_801B13CC
 * settles it by instruction count: it reads and writes each one, and the ROM
 * materialises the address into a register (`la` then 0($r)), which
 * MATCHING_GUIDE.md's table says a bare scalar never does -- a bare scalar
 * emits lui/lw for the read and lui/sw for the write every time.  For the
 * Timers case the difference is not even cosmetic: with the address in a
 * register the `D_8029F5C4.unk04 = 0` store is ONE instruction, so reorg can
 * annul it into the ROM's `bgtzl` delay slot; as a bare scalar it is two, the
 * slot cannot be filled, and the function comes out a word long. */
typedef struct Hud {
    /* 0x00 */ u8 *unk00;
    /* 0x04 */ u8 unk04[4];
    /* 0x08 */ u8 *unk08;
} Hud;

typedef struct Timers {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ s8 unk04;
} Timers;

typedef struct Grid {
    /* 0x00 */ u8 unk00[0x1C];
    /* 0x1C */ u8 *cells;
} Grid;

typedef struct Vec4 {
    /* 0x00 */ Vec3 xyz;
    /* 0x0C */ f32 w;
} Vec4;

/* 16 bytes, handed to func_80148C3C and func_801488C0 as an opaque unit. */
typedef struct Quat {
    /* 0x00 */ u8 unk00[0x10];
} Quat;

typedef struct Rec {
    /* 0x000 */ u8 unk000[0xE4];
} Rec;

typedef struct Spawn {
    /* 0x000 */ u8 unk000[0x70];
    /* 0x070 */ f32 unk070;
    /* 0x074 */ f32 unk074;
    /* 0x078 */ u8 unk078[0x113];
    /* 0x18B */ u8 unk18B;
} Spawn;

/* D_801ED938 is an array of fixed 0x50-byte records; only the f32 at offset 0
 * is read here (the per-mode threshold distance).  The stride is a recovery:
 * func_801B3EF4 forms the element address as mode*0x50 via the
 * sll2/addu/sll4 chain cc1 strength-reduces *80 into, which an array of
 * 0x50-byte structs reproduces exactly. */
typedef struct Rank {
    /* 0x00 */ f32 unk00;
    /* 0x04 */ u8 unk04[0x4C];
} Rank;

typedef struct Src {
    /* 0x00 */ u8 unk00[0x1C];
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 unk20;
} Src;

typedef struct Mode {
    /* 0x00 */ u8 unk00[4];
    /* 0x04 */ s16 unk04;
} Mode;

/* One of the four candidates func_801B33A0 picks the largest unk04 from. */
typedef struct Cand {
    /* 0x00 */ u8 unk00[4];
    /* 0x04 */ f32 unk04;
} Cand;

typedef struct ObjB {
    /* 0x000 */ u8 unk000[0xD8];
    /* 0x0D8 */ Cand **unk0D8;
} ObjB;

/* 16 bytes of output buffer; the type func_801B1B4C fills it with is not
 * recovered, only its size and 4-byte alignment, which is all the frame
 * layout depends on. */
typedef struct OutQ {
    /* 0x00 */ u8 unk00[0x10];
} OutQ;

extern u8 D_8029030C[];
extern Vec3 D_801ED3C4;
extern Party D_8029F46C;
extern World D_8029F978;
extern Blk D_80290300;
extern Hud D_8028FAC8;
extern Timers D_8029F5C4;
extern Grid *D_8029F440[];
extern Vec4 D_801ED3E0;
extern Quat D_8029FA14;
extern Rec D_80297940[];
/* The spawn cursor at 0x8029FA50 is World.unk0D8, NOT a bare `Spawn *` global,
 * and func_801B3EF4 is what proves it (the member-vs-scalar oracle this file
 * uses throughout).  0x8029FA50 == &D_8029F978 + 0xD8, one word past unk0D0
 * (= D_8029FA48).  As a bare scalar pointer its load is a fixed scalar, which
 * gcc 2.7 exempts from the varying-struct stores through it, so cse hoists one
 * load and reuses it -- 35/71.  As World.unk0D8 the load carries
 * MEM_IN_STRUCT_P, the f32 stores through the cursor conflict with it, and the
 * pointer is reloaded before every dereference exactly as the ROM does -- 71/71.
 * func_801AEB0C's single use does not discriminate, so nothing contradicts it. */
extern Src *D_80297900;
extern s8 D_8029F487;
extern s32 D_8029F5CC;
extern s32 D_8029F584;
extern s32 D_8029F588;
extern s32 D_802901B8[];
extern void *D_8029F56C;
extern s32 D_8029F570;
extern s32 *D_8029F438;
extern s32 *D_8029F96C;
extern s32 *D_8029F45C;
extern s32 *D_8029FA5C;
extern s32 *D_8029F968;
extern s32 *D_8029F5D0;
extern f32 D_802900F8;
extern f32 D_802900FC;
extern s16 D_801F1A98[];
extern s32 D_801EFCFC;
extern s32 D_802901B0;
extern s32 D_8029F468;
extern s16 D_802900DC;
extern s16 D_8028FBD8;
extern u8 D_8028FBFB;
extern void *D_802900C8;
extern f32 D_8028FBCC;
extern f32 D_8010B8AC;
extern f32 D_8010B8B0;
extern f32 D_8010B8B4;
extern f32 D_8010BAA8;
extern Rank D_801ED938[];
extern s32 D_8029F460;
extern f64 D_8010BAAC;

void func_801B1B4C(u8 *arg0, OutQ *arg1);
f32 sinf(f32 x);
f32 cosf(f32 x);
void func_80148C3C(Quat *dst, Vec4 *src);
void func_801488C0(Quat *dst, Quat *a, Quat *b);
void func_8015C840(void *arg0);
void func_8015CB44(World *arg0);
void func_801B39DC(s8 arg0, s8 arg1, s32 arg2);
s32 func_8015C4C8(void);
void func_80167604(s32 arg0);
void func_80175388(u8 *arg0, f32 arg1);
void func_80178134(s32 arg0, Vec3 *arg1, s32 arg2, s32 arg3);
void func_8018C700(s16 arg0, s32 arg1);
void func_801963AC(void);
void func_801964B0(void);
void func_801B7764(Vec3 *arg0, s32 arg1, s32 arg2);
void func_801B362C(World *arg0, s32 arg1, s32 arg2, f32 arg3);
void func_8018D39C(s32 arg0);

/* THE HEAD OF THIS OBJECT'S OWN .rodata RUN (rcsid run 46, ROM
 * 0xC570..0xCAC0): the unreferenced 0x24-byte "$Revision:" pair.  Nothing
 * points at it, so rodata migration cannot place it and splat drops it
 * wherever its own ordering falls; it has to lead the file's rodata by hand or
 * every later literal lands 0x24 bytes early.  Everything below is in
 * ascending rodata order -- within an owned block the order of the units in
 * this .c IS the order of the bytes. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_801AE510/D_8010B570.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801AE510/func_801AE510.s")

void func_801AEB0C(void *arg0) {
    s32 i;

    for (i = 0; i < 3; i++) {
        func_8015C840(&D_80297940[i]);
    }
    D_8029F56C = arg0;
    D_8029F570 = 0;
    D_8029F978.unk0D8->unk18B = 4;
    *D_8029F438 = D_80297900->unk1C;
    *D_8029F96C = D_80297900->unk20;
    *D_8029F45C = D_80297900->unk1C;
    *D_8029FA5C = D_80297900->unk20;
    *D_8029F968 = D_80297900->unk1C;
    *D_8029F5D0 = D_80297900->unk20;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801AE510/func_801AEC14.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801AE510/func_801AEE04.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801AE510/func_801B0DDC.s")

/* arg0 is s32, not s16: the ROM stores $a0 straight into the s16 at
 * D_802900DC and into the s32 at D_8029F468 with no sign extension between
 * them, and an s16 parameter assigned to an s32 costs the sll/sra pair. */
void func_801B101C(s32 arg0) {
    D_802900DC = arg0;
    D_8029F468 = arg0;
    if (func_8015C4C8() == 1) {
        D_8028FBD8 = 10;
        func_80167604(9);
        D_80290300.flags = D_80290300.flags & ~0x40;
    }
    D_8029F978.unk02C = 0;
    if (D_8029F46C.unk00 != 0) {
        func_801963AC();
    }
    if (D_802900C8 != NULL) {
        func_801964B0();
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801AE510/func_801B10B8.s")

void func_801B1344(s16 arg0) {
    D_8029F978.unk058 = D_801ED3C4;
    D_8029F46C.unk1A = 0;
    D_8029F46C.unk00 = 0;
    D_8029F46C.unk04 = D_801ED3C4;
    D_8029F46C.unk12 = arg0;
    D_8029F978.flags = D_8029F978.flags | D_8029F978.unk0D0->unk44;
}

void func_801B13CC(void) {
    D_80290300.unk0A4->unk0D = 0xFF;
    D_80290300.unk0A4->unk0E = 30;
    D_8029F978.unk0CC->unk0D = 0xFF;
    D_8029F978.unk0CC->unk0E = 30;
    func_80175388(D_80290300.unk0B0 + 0x74, 13.0f);
    D_8028FBFB = 7;
    if (D_8028FAC8.unk00 == (u8 *)&D_8029F978.unk034) {
        D_8028FAC8.unk00 = D_80290300.unk00C;
        D_8028FAC8.unk08 = D_80290300.unk030;
    }
    D_80290300.unk048 = D_8028FBCC;
    if (D_8029F5C4.unk04 > 0) {
        D_8029F5C4.unk04 = 0;
    }
}

/* THE SWITCH HALF OF THE RODATA UNBLOCK, and the reason this function was the
 * one the pre-carve note singled out.  It was not blocked on a constant at all
 * but on its jump table: the switch is dense enough that cc1 emits one, the
 * table lives inside this object's own run 46 at 0x8010B880, and a TU that
 * owns no .rodata block cannot emit a table.  Now that the run is owned, cc1
 * emits the table and then the four floats behind it -- 0x1C bytes of table
 * then 7.0f, 6.0f, 5.0f, 8.0f at 0x8010B89C..0x8010B8AC, which is exactly what
 * the ROM has.  Its sibling func_801B150C below never needed this: two case
 * groups get a decision tree instead of a table.
 *
 * The case ORDER is a recovery, not a preference.  cc1 emits case bodies in
 * source order, and the ROM's bodies run 7.0f, 6.0f, 5.0f, 8.0f while its
 * table maps 0,2,5 -> 8.0f and 1,3 -> 7.0f.  So the source cannot have listed
 * the cases in numeric order: the 1/3 group came first and the 0/2/5 group
 * last.  The fall-through 0.0f is the mtc1 $zero the table's range check
 * branches to. */
f32 func_801B1498(void) {
    switch (D_8029F487) {
    case 1:
    case 3:
        return 7.0f;
    case 4:
        return 6.0f;
    case 6:
        return 5.0f;
    case 0:
    case 2:
    case 5:
        return 8.0f;
    }
    return 0.0f;
}

f32 func_801B150C(void) {
    if (D_802901B0 != 0) {
        return D_8010B8AC;
    }
    switch (D_8029F46C.mode) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        return D_8010B8B0;
    case 6:
        return D_8010B8B4;
    }
    return 0.0f;
}

/* func_801B150C's three pooled floats, the ones the function just above reads
 * as externs.  It is already C, so there is no .s for them to ride along in
 * and migration would drop them; symbol_addrs.txt blocks migration and they
 * come in here, at the addresses they occupy in the run. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_801AE510/D_8010B8AC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801AE510/D_8010B8B0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801AE510/D_8010B8B4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801AE510/func_801B1580.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801AE510/func_801B182C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801AE510/func_801B1B4C.s")

void func_801B1E48(void) {
    OutQ sp10;

    func_801B1B4C(D_8029030C, &sp10);
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801AE510/func_801B1E70.s")

/* The three reads of D_80290300.unk054 are what puts its address in a
 * callee-saved register; as a bare "extern f32 D_80290354" each read is its own
 * lui/lwc1 pair, the function is a word short and every saved register rotates.
 *
 * The member stores come out in the order z, x, y, w, which is the ROM's
 * emitted store order and therefore the source's: the -sinf result is stored
 * in the cosf call's delay slot, before cosf has returned, so it cannot be
 * later than the x store. */
void func_801B2A1C(void) {
    Vec4 sp10;
    Quat sp20;

    D_801ED3E0.w = D_80290300.unk054 - D_802900FC;
    func_80148C3C(&sp20, &D_801ED3E0);
    func_801488C0(&D_8029FA14, &sp20, &D_8029FA14);
    sp10.xyz.z = -sinf(D_80290300.unk054);
    sp10.xyz.x = cosf(D_80290300.unk054);
    sp10.xyz.y = 0.0f;
    sp10.w = D_80290300.unk050 - D_802900F8;
    func_80148C3C(&sp20, &sp10);
    func_801488C0(&D_8029FA14, &sp20, &D_8029FA14);
}

/* ret is a real variable rather than two "return" constants: the ROM keeps it
 * in $a1 across the whole function and copies it to $v0 at both exits, which
 * "return 0"/"return 1" does not produce. */
s32 func_801B2AF0(void) {
    s16 t;
    s32 ret;

    ret = 0;
    if (D_801EFCFC == 0) {
        t = D_80290300.unk0AC->unk04;
        if (t == 3 || t == 5 || t == 14 || t == 15) {
            ret = 1;
        }
    }
    return ret;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801AE510/func_801B2B58.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801AE510/func_801B31A8.s")

/* The comparison is spelled c-first: with "(*best)->unk04 < c->unk04" the two
 * lwc1 come out in the other order and the fcmp operands swap, 23/26. */
void func_801B33A0(ObjB *o, Cand **best, s32 *bestIdx) {
    s32 i;

    *best = o->unk0D8[0];
    *bestIdx = 0;
    for (i = 1; i < 4; i++) {
        Cand *c = o->unk0D8[i];

        if (c != NULL) {
            if (c->unk04 > (*best)->unk04) {
                *best = c;
                *bestIdx = i;
            }
        }
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801AE510/func_801B3408.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801AE510/func_801B362C.s")

/* The clamp is a ternary INSIDE the assignment, not "if (v >= 16) v = 15;"
 * before it.  The ROM fills the clamp branch's delay slot with the third
 * access's address computation (addu $a2,$v1,$a3), which means that
 * computation is in the block ahead of the branch.  A separate if-statement
 * splits the block, leaves the address computation behind the merge label,
 * and reorg annuls the "v = 15" into a beql instead: 17/44 flat, 24/44 LCS.
 * With the ternary the target address is expanded before the COND_EXPR and
 * the whole function matches. */
void func_801B392C(s32 arg0) {
    s32 j;
    s32 i;

    for (j = 0; j < 16; j++) {
        for (i = 0; i < 16; i++) {
            s32 k = i * 16 + j;
            s32 v;

            D_8029F440[arg0]->cells[k] = D_8029F440[arg0]->cells[k] & 0xF;
            v = (D_8029F440[D_8029F46C.mode]->cells[k] & 0xF) + 1;
            D_8029F440[arg0]->cells[k] =
                D_8029F440[arg0]->cells[k] + ((v < 16 ? v : 15) << 4);
        }
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801AE510/func_801B39DC.s")

/* The tail of run 46.  D_8010BAA8 is func_801B3CA8's pooled entry (that
 * function is C, so migration is blocked in symbol_addrs.txt); D_8010BAB0
 * carries the low half of the 0.7 double at 0x8010BAAC -- 4 mod 8, so
 * spimdisasm can only attribute its high word -- followed by the twelve bytes
 * of linker debris ("?\?0__non_rtt") that pad the object up to the next run's
 * 16-byte line.  Those twelve bytes are NOT this object's data; they are the
 * fill between sections and are carried here only because a run has to be
 * emitted whole. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_801AE510/D_8010BAA8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801AE510/D_8010BAB0.s")

/* Runs the swap when exactly one of arg0 and the current mode is 6.  `old` is
 * s32, not s8: the ROM's `lb` already sign-extends and stores the result
 * straight into the s32 at 0x8029F588, whereas an s8 local costs an lbu plus
 * an sll/sra pair to widen it again.
 *
 * D_8029F5CC is genuinely a bare scalar, and here that is measurable rather
 * than assumed: it is read and written in one basic block, and the ROM keeps
 * the folded lui/lw and lui/sw form instead of materialising the address. It
 * is 8 bytes above D_8029F5C4, so this is what bounds the Timers object. */
void func_801B3BB8(s32 arg0) {
    s32 i;
    s32 old;

    if ((arg0 == 6 && D_8029F487 != arg0) || (D_8029F487 == 6 && arg0 != 6)) {
        s32 t = D_8029F5CC;

        D_8029F5CC = D_8029F978.unk0C8;
        D_8029F978.unk0C8 = t;
        func_8015CB44(&D_8029F978);
        func_8015C840(&D_8029F978);
    }
    for (i = 1; i < 7; i++) {
        if (i != arg0) {
            D_802901B8[i - 1] = 0;
        }
    }
    old = D_8029F487;
    D_8029F584 = 0;
    D_8029F487 = arg0;
    D_8029F588 = old;
    func_801B39DC(arg0, old, 0);
}

/* The two Timers stores being members of one object is what puts the
 * D_8029F5C4.unk00 store into the two idle cycles of the mode load's latency,
 * where the ROM has it.  As two separate globals they do not conflict, sched1
 * sinks the store past the table load, and seven source orderings all come
 * out 40/46.  The merge was forced independently by func_801B13CC. */
void func_801B3CA8(void) {
    func_80178134(0xB0, &D_8029F978.unk034, 100, 128);
    D_8029F5C4.unk00 = 0;
    func_8018C700(D_801F1A98[D_8029F46C.mode], -1);
    D_8029F978.unk0AC = D_801ED3E0.xyz;
    D_8029F5C4.unk04 = -20;
    D_8029F978.unk0B8 = D_8010BAA8;
    func_801B7764(&D_8029F978.unk034, 5, 0x13);
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801AE510/func_801B3D60.s")

/* Advances the spawn cursor (World.unk0D8) toward the per-mode target distance
 * and fires two one-shot events.
 *
 * SPELLINGS forced by the ROM (both are this file's standing oracles):
 *  - the cursor is World.unk0D8, not a bare `Spawn *` -- see the note at its
 *    declaration; the member form reloads the pointer per statement (71/71), the
 *    scalar form hoists one load (35/71).
 *  - the mode is D_8029F46C.mode, not the bare s8 D_8029F487: the member access
 *    register-izes its address into the callee-saved $s0 (la $s0,D_8029F46C+0x1B)
 *    because the two reads straddle the call, which the bare scalar does not do.
 *  - the compare is written cursor-first (unk070 > rank+0.7); the other order
 *    swaps the two cvt.d.s operands and the c.lt.d register pair.
 *
 * ARGUMENTS.  (f32 arg0, f32 arg1, f32 arg2): arg0/arg1 arrive in $f12/$f14 as
 * the first two FP args, and arg2 -- the third FP arg -- has no FP arg register
 * left under o32 so it comes in the GPR $a2 and is moved into $f22 with mtc1.
 * arg1 and arg2 are live across the func_801B362C call, which is why cc1 holds
 * them in the callee-saved $f20/$f22; arg0 is only forwarded to the call (as
 * $a3 via mfc1) so it never needs saving.
 *
 * THE 0.7 IS A DOUBLE.  The first comparison is done in double precision: the
 * ROM cvt.d.s both sides and adds the double literal 0.7 (0x3FE666666666666...,
 * pooled at 0x8010BAAC, 4 mod 8).  Writing 0.7 as an ordinary double literal is
 * the honest spelling; because that address is 4 mod 8 the constant is carried
 * by the D_8010BAA8/D_8010BAB0 data pragmas and reached through the extern
 * double D_8010BAAC rather than re-pooled, which keeps run 46 byte-identical.
 *
 * The second comparison is single precision (c.le.s): the per-mode threshold is
 * compared against the cursor's own unk074 with no conversion. */
void func_801B3EF4(f32 arg0, f32 arg1, f32 arg2) {
    if ((f64) D_8029F978.unk0D8->unk070 > (f64) D_801ED938[D_8029F46C.mode].unk00 + D_8010BAAC) {
        func_801B362C(&D_8029F978, D_8029F460, 8, arg0);
    }
    D_8029F978.unk0D8->unk074 -= arg1;
    D_8029F978.unk0D8->unk070 -= arg2;
    if (D_8029F978.unk0D8->unk074 <= D_801ED938[D_8029F46C.mode].unk00) {
        func_8018D39C(0xB);
    }
}
