/*
 * vram 0x80117020-0x80118B70 (0x1B50 bytes, 4 functions), -O2.
 *
 * Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
 * had no translation unit at all. Only the functions that need no literal from
 * the unclaimed rodata run below are C so far. Method and oracles:
 * notes/MAIN_CARVE.md.
 *
 * rodata run 6: 0x80100840-0x80100A70. First literal 0x80100864 (= pair +
 * 0x24), last one referenced from this text range 0x80100A64. Nothing
 * outside 0x80117020-0x80118B70 references into the run, and no function in
 * this object references outside it. NOT claimed in glover.yaml yet:
 * the run still sits in main_rdata, and the first function matched
 * here that needs a literal will have to split it out.
 *
 * LOWER boundary 0x80117020 -- FILL, the "cspbrk._" words described as code_80114740.c's upper seam.
 *
 * UPPER boundary 0x80118B70 -- FILL. jr $ra at 0x80118B60, delay slot 0x80118B64, then two words at
 * 0x80118B68 reading "tcstok._" -- _tcstok.
 *
 * Run 6 is referenced by 116 distinct literals from this text range and by
 * nothing outside it. Corroborating the seam from the rodata side: the 8 bytes
 * at 0x80100838, immediately before run 6's pair, read "char_tra" -- MSVC's
 * char_traits. The rodata inter-section padding is not zeroed any more than
 * the .text fill is; see notes/MAIN_CARVE.md for the same check on all 18
 * runs, and for why "pair - 0xC" must not be treated as a build stamp here.
 */
#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* src/code_8011C7F0.c's sprite node. */
typedef struct Tile Tile;

typedef struct Sprite {
    /* 0x00 */ u8    pad00[0x34];
    /* 0x34 */ Tile *unk34;
    /* 0x38 */ u8    pad38[0xC];
} Sprite; /* 0x44 */

typedef struct ObjB {
    /* 0x00 */ struct ObjB *next;
    /* 0x04 */ u8     pad04[8];
    /* 0x0C */ f32    unk0C;
    /* 0x10 */ f32    unk10;
    /* 0x14 */ u8     pad14[4];
    /* 0x18 */ s32    unk18;
    /* 0x1C */ s32    unk1C;
    /* 0x20 */ u8     unk20;
    /* 0x21 */ u8     unk21;
    /* 0x22 */ u8     unk22;
    /* 0x23 */ u8     unk23;
    /* 0x24 */ Tile  *unk24;
    /* 0x28 */ Sprite unk28;
    /* 0x6C */ s32    unk6C;
    /* 0x70 */ void  *unk70;
} ObjB; /* 0x74 */

extern s32  D_801E64C8;
extern s32  D_801E6608;
extern ObjB D_801F6DC0;
extern ObjB D_801F6E38[];
extern ObjB D_801F7578[];
extern ObjB D_801F7CB8;

void func_8011FF08(ObjB *node);
void func_8010F23C(s32 n);
void func_8010E558(void);
void func_801170DC(void);

s32 func_80117020(void) {
    s32 i;

    if (D_801E64C8 == 0) {
        func_801170DC();
        func_8010F23C(4);
        func_8010E558();
        return 0;
    }
    func_8010F94C();
    for (i = 0; i < 16; i++) {
        func_8011FF08(&D_801F6E38[i]);
        func_8011FF08(&D_801F7578[i]);
    }
    func_8011FF08(&D_801F6DC0);
    func_8011FF08(&D_801F7CB8);
    return 1;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80117020/func_801170DC.s")

s32 func_80118580(void) {
    D_801E6608 = 0;
    return 1;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80117020/func_80118590.s")
