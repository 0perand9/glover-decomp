/*
 * vram 0x8012C5E0-0x801326F0 (0x6110 bytes, 13 functions), -O2.
 *
 * Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
 * had no translation unit at all; nothing here is decompiled yet, so the
 * value of the file is the boundary. Method and oracles:
 * notes/MAIN_CARVE.md.
 *
 * rodata run 12: 0x801019D0-0x80101F70. First literal 0x801019F4 (= pair +
 * 0x24), last one referenced from this text range 0x80101F58. Nothing
 * outside 0x8012C5E0-0x801326F0 references into the run, and no function in
 * this object references outside it. NOT claimed in glover.yaml yet:
 * the run still sits in main_rdata, and the first function matched
 * here that needs a literal will have to split it out.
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
typedef struct Path {
    /* 0x00 */ u8    pad00[0x50];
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
    /* 0x008 */ u8    pad008[0x30];
    /* 0x038 */ Path *unk38;
    /* 0x03C */ u8    pad03C[0x44];
    /* 0x080 */ Actor act;
} Obj;

typedef struct ObjList {
    /* 0x00 */ s32 count;
    /* 0x04 */ Obj sentinel;
} ObjList;
extern ObjList D_802904D0;

Obj *func_8017DBD8(Obj *n, s32 id);
void func_80130620(Obj *o, s32 stop);

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012C5E0/func_8012C5E0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012C5E0/func_8012D22C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012C5E0/func_8012D3D4.s")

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

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012C5E0/func_8013067C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012C5E0/func_8013072C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012C5E0/func_801308A4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012C5E0/func_80131424.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012C5E0/func_801320E8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012C5E0/func_80132648.s")
