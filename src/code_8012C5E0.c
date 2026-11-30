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

extern Vec3f D_801EE8E4;
extern u8 D_801EC748;

Obj *func_8017DBD8(Obj *n, s32 id);
void func_8011FF40(s32 level);
void func_80114740(void);
void func_80130620(Obj *o, s32 stop);

/* The unreferenced "$Revision: 1.17 $" / "$Revision: 1.49 $" pair that opens
 * the object's .rodata. Nothing points at it, so splat cannot migrate it
 * into a function and it leads the file by hand. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_8012C5E0/D_801019D0.s")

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

/* Start the fly-through of level 0x2D: tell the loader thread, reset the game
 * state's unk54, the two frame counters and the level, and double the x and
 * z of the vector at 0x801EE8E4.
 *
 * D_801EE8E4 is a Vec3f (or any struct with floats at +0 and +8): the ROM
 * forms its address once and reads and writes x through the register, while
 * z is two absolute accesses -- the anchor-and-refold shape of two members of
 * one object in a block. As two scalars both are absolute. */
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

