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
 * Nothing here is decompiled yet.  The point of the carve is that it can be:
 * a function in an uncarved blob cannot be worked at all, because its object's
 * rodata ownership and its neighbours are unknown.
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
 * the whole function falls into place. */
typedef struct World {
    /* 0x000 */ u32 flags;
    /* 0x004 */ u8 unk004[0x2C];
    /* 0x030 */ Vec3 unk030;
    /* 0x03C */ u8 unk03C[0x6C];
    /* 0x0A8 */ Slot *unk0A8;
} World;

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
extern World D_8029F9A0;
extern Mode *D_802903AC;
extern s32 D_801EFCFC;
extern s32 D_802901B0;
extern f32 D_8010B8AC;
extern f32 D_8010B8B0;
extern f32 D_8010B8B4;

void func_801B1B4C(u8 *arg0, OutQ *arg1);

#pragma GLOBAL_ASM("asm/nonmatchings/code_801AE510/func_801AE510.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801AE510/func_801AEB0C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801AE510/func_801AEC14.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801AE510/func_801AEE04.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801AE510/func_801B0DDC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801AE510/func_801B101C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801AE510/func_801B10B8.s")

void func_801B1344(s16 arg0) {
    D_8029F9A0.unk030 = D_801ED3C4;
    D_8029F46C.unk1A = 0;
    D_8029F46C.unk00 = 0;
    D_8029F46C.unk04 = D_801ED3C4;
    D_8029F46C.unk12 = arg0;
    D_8029F9A0.flags = D_8029F9A0.flags | D_8029F9A0.unk0A8->unk44;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801AE510/func_801B13CC.s")

/* Blocked on rodata ownership: the switch here is dense enough that cc1 emits
 * a jump table, jtbl_8010B880, which lives inside this object's own rcsid run
 * 46 (0x8010B570..0x8010BAC0). A TU that does not own a .rodata block cannot
 * emit the table, so this function cannot be decompiled until run 46 is carved
 * as a subsegment. Its sibling func_801B150C below switches on the same field
 * and is fine, because two case groups get a decision tree instead. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_801AE510/func_801B1498.s")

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

#pragma GLOBAL_ASM("asm/nonmatchings/code_801AE510/func_801B1580.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801AE510/func_801B182C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801AE510/func_801B1B4C.s")

void func_801B1E48(void) {
    OutQ sp10;

    func_801B1B4C(D_8029030C, &sp10);
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801AE510/func_801B1E70.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801AE510/func_801B2A1C.s")

/* ret is a real variable rather than two "return" constants: the ROM keeps it
 * in $a1 across the whole function and copies it to $v0 at both exits, which
 * "return 0"/"return 1" does not produce. */
s32 func_801B2AF0(void) {
    s16 t;
    s32 ret;

    ret = 0;
    if (D_801EFCFC == 0) {
        t = D_802903AC->unk04;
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

#pragma GLOBAL_ASM("asm/nonmatchings/code_801AE510/func_801B392C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801AE510/func_801B39DC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801AE510/func_801B3BB8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801AE510/func_801B3CA8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801AE510/func_801B3D60.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801AE510/func_801B3EF4.s")
