/*
 * vram 0x80110520-0x80112830 (0x2310 bytes, 5 functions), -O2.
 *
 * Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
 * had no translation unit at all. Only the functions that need no literal from
 * the unclaimed rodata run below are C so far. Method and oracles:
 * notes/MAIN_CARVE.md.
 *
 * rodata run 3: 0x80100220-0x80100400. First literal 0x80100244 (= pair +
 * 0x24), last one referenced from this text range 0x801003F0. Nothing
 * outside 0x80110520-0x80112830 references into the run, and no function in
 * this object references outside it. Claimed in glover.yaml as
 * [0x80100220, 0x801003FC): the pair is the `#ident` lines below, and the
 * non-zero debris from 0x801003FC to the next pair is an asm subsegment.
 *
 * LOWER boundary 0x80110520 -- FILL. jr $ra at 0x80110510, delay slot 0x80110514, then two words of
 * non-zero fill 0x80110518..0x80110520 reading "len\0__im" -- _tcslen next
 * to the PE import-thunk prefix __imp_. Not code, not program data.
 *
 * UPPER boundary 0x80112830 -- FILL. jr $ra at 0x80112824, delay slot 0x80112828 (sltiu $v0,$v0,1), then
 * one word 0x0A00CCA8 at 0x8011282C. find_boundaries.py does NOT report
 * this seam because that word decodes as a syntactically valid `j`; its
 * target is 0x800332A0, which is not in the ROM's address space, so it
 * cannot be an instruction that ever executes.
 */
#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* The head of this object's .rodata run: the unreferenced "$Revision:"
 * pair every source file in this ROM emits, as the two `#ident` lines it
 * came from (see src/code_8010E0D0.c). They have to stay ahead of
 * everything in this file that emits rodata. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* src/code_8011C7F0.c's save slot. */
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
    /* 0x14 */ s32 unk14;
    /* 0x18 */ s16 unk18;
    /* 0x1A */ s16 unk1A;
} SaveSlot; /* 0x1C */

/* The front-end state record and its menu items, as src/code_8010E0D0.c
 * recovered them. An item's unk0C is called when the state is left. */
typedef struct MenuItem {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ u32 unk04;
    /* 0x08 */ s32 unk08;
    /* 0x0C */ void (*unk0C)(void);
    /* 0x10 */ s32 unk10;
} MenuItem; /* 0x14 */

typedef struct State {
    /* 0x00 */ s32 (*funcs[7])(s32 *, struct State *);
    /* 0x1C */ u32 cur;
    /* 0x20 */ s32 count;
    /* 0x24 */ MenuItem items[10];
} State; /* 0xEC */

typedef struct ObjB {
    /* 0x00 */ u8 pad00[0x74];
} ObjB; /* 0x74 */

extern s32      D_801E58A4;
extern s32      D_801E64C8;
extern s32      D_801E65A0;
extern s32      D_801E65A4;
extern s32      D_801E65AC;
extern s32      D_801E65B0;
extern u8       D_801EC7A7;
extern ObjB     D_801F65A8[];
extern s32      D_801F6C88;
extern s16      D_801F6864;
extern SaveSlot D_801EAA44[];

void func_8010E558(void);
void func_8010F23C(s32 n);
void func_8011FF08(ObjB *node);
s32  func_80110598(s32 *arg0, State *arg1);

void func_80110520(void) {
    if (D_801E65A0 == 0) {
        D_801F6864 = D_801EAB24;
    } else if (D_801EAB24 != D_801F6864) {
        D_801E65A4 = 1;
    }
    D_801E65A0 = D_801E65A0 == 0;
    D_801E58A8--;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80110520/func_80110598.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80110520/func_80112338.s")

s32 func_801126C4(s32 *arg0, State *arg1) {
    if (D_801E64C8 == 0) {
        func_80110598(arg0, arg1);
        func_8010F23C(3);
        func_8010E558();
        return 0;
    }
    if (D_801E58A4 != 8) {
        D_801EC7A7 = 1;
    }
    func_80155A44("slotseldone");
    func_8011FF08(&D_801F65A8[0]);
    func_8011FF08(&D_801F65A8[1]);
    func_8011FF08(&D_801F65A8[2]);
    func_8011FF08(&D_801F65A8[3]);
    func_8011FF08(&D_801F65A8[4]);
    func_8011FF08(&D_801F65A8[5]);
    D_801E65A4 = 0;
    func_8010F94C();
    if (D_801E65AC == 0) {
        if (arg1->items[arg1->cur].unk0C != NULL) {
            D_801F6C88 = 1;
            arg1->items[arg1->cur].unk0C();
            return 0;
        }
    } else {
        D_801E65AC = 0;
    }
    D_801E65B0 = 0;
    return 1;
}

s32 func_80112808(s32 slot) {
    return D_801EAA44[slot].unk00 == 0xD;
}
