/*
 * vram 0x80117020-0x80118B70 (0x1B50 bytes, 4 functions), -O2.
 *
 * Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
 * had no translation unit at all. Method and oracles: notes/MAIN_CARVE.md.
 *
 * rodata run 6: 0x80100840-0x80100A70. First literal 0x80100864 (= pair +
 * 0x24), last one referenced from this text range 0x80100A64. Nothing
 * outside 0x80117020-0x80118B70 references into the run, and no function in
 * this object references outside it. Claimed in glover.yaml as
 * [0x80100840, 0x80100A6C): the pair is the `#ident` lines below, and the
 * one word of non-zero debris at 0x80100A6C is an asm subsegment.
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

/* The head of this object's .rodata run: the unreferenced "$Revision:"
 * pair every source file in this ROM emits, as the two `#ident` lines it
 * came from (see src/code_8010E0D0.c). They have to stay ahead of
 * everything in this file that emits rodata. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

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

/* The front-end state record and its menu items, as src/code_8010E0D0.c
 * recovered them. */
typedef struct MenuItem {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ u32 unk04;
    /* 0x08 */ s32 unk08;
    /* 0x0C */ void (*unk0C)(void);
    /* 0x10 */ s32 unk10;
} MenuItem; /* 0x14 */

typedef struct State {
    /* 0x00 */ s32 (*funcs[7])(MenuInput *, struct State *);
    /* 0x1C */ u32 cur;
    /* 0x20 */ s32 count;
    /* 0x24 */ MenuItem items[10];
} State; /* 0xEC */

/* The sprite animation records, src/code_8010E0D0.c's table. */
typedef struct Unk801F1B24 {
    /* 0x00 */ void *unk00;
    /* 0x04 */ u8    pad04[0xC];
} Unk801F1B24; /* 0x10 */

extern s32  D_801E64C8;
extern s32  D_801E6608;
extern s32  D_801E650C[];
extern s32  D_801E65C0;
extern s32  D_801E65C4;
extern f32  D_801E6614[4];
extern Unk801F1B24 D_801F1B24[];
extern s32  D_801E64C0;
extern f32  D_801E58A0;
extern s32  D_801E66B4;
extern f32  D_801F60A0[];
extern s32  D_801F6128[];
extern char *D_801EAD38[];
extern char *D_801EAD8C[];
extern char *D_801EADEC[];
extern char *D_801EAE70[];
extern ObjB D_801F6DC0;
extern ObjB D_801F6E38[];
extern ObjB D_801F7578[];
extern ObjB D_801F7CB8;

void func_8011FF08(ObjB *node);
void func_8010F23C(s32 n);
void func_8010E558(void);
void func_8010E560(void);
void func_8010F0B8(s32 n);
void func_8014A50C(ObjB *o, char *name, s32 x, s32 y, s32 depth, s32 arg5);
s32  func_801170DC(MenuInput *arg0, State *arg1);
void func_8010E400(void);
void func_8010F1AC(s32 n);
void func_8010F520(s32 n);
void func_8012519C(void);
void func_8012643C(void);
s32  func_801100B8(MenuInput *input, State *state);
void func_801C08E4(s32 arg0, s32 arg1, s32 arg2, s32 arg3, s32 arg4);
void *func_801469E4(s16 x, s16 y, u8 r, u8 g, u8 b, u8 a, f32 sx, f32 sy, u8 state, void *text, u8 centered);
f32  sinf(f32 x);

s32 func_80117020(MenuInput *arg0, State *arg1) {
    s32 i;

    if (D_801E64C8 == 0) {
        func_801170DC(arg0, arg1);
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

/* Sets up the sound options screen: two 16-segment sliders, one for each of
 * the two volume levels (D_801E65C4 on the upper row, D_801E65C0 on the
 * lower; a segment past (level - 5) / 10 is dimmed to 0x5A), four banners,
 * the glove, and the horn and note sprites with their animation records. */
s32 func_80118590(MenuInput *arg0, State *arg1) {
    s32 i;

    func_8010E560();
    D_801E6614[0] = 0.0f;
    D_801E6614[1] = 0.0f;
    D_801E6614[2] = 0.0f;
    D_801E6614[3] = 0.0f;
    func_80145680(0);
    for (i = 0; i < 16; i++) {
        func_8014A50C(&D_801F6E38[i], "sliderbit.bmp", i * 6 + 155, 80, 0, 1);
        D_801F6E38[i].unk23 = 0xFF;
        D_801F6E38[i].unk20 = 0xFF;
        D_801F6E38[i].unk21 = 0x50;
        D_801F6E38[i].unk22 = 0xFF;
        D_801F6E38[i].unk18 = 990;
        D_801F6E38[i].unk1C = 1450 - (16 - i) * 60;
        if ((f32)(D_801E65C4 - 5) / 10.0 < i) {
            D_801F6E38[i].unk23 = 0x5A;
        }
        func_8014A50C(&D_801F7578[i], "sliderbit.bmp", i * 6 + 155, 110, 0, 1);
        D_801F7578[i].unk23 = 0xFF;
        D_801F7578[i].unk20 = 0x50;
        D_801F7578[i].unk21 = 0xFF;
        D_801F7578[i].unk22 = 0x50;
        D_801F7578[i].unk18 = 990;
        D_801F7578[i].unk1C = 1450 - (16 - i) * 60;
        if ((f32)(D_801E65C0 - 5) / 10.0 < i) {
            D_801F7578[i].unk23 = 0x5A;
        }
    }
    func_8010EEF8("newwave.ndo", -25.0f, 18.0f, 500.0f, 0.1f, 0.0f, 3.14f, 1.2f, 0.7f, 1.0f, 0xFF);
    func_80142700(D_80269F40[0], 4);
    func_80133998(D_80269F40[0], 0, 1, 1, 1.0f);
    D_80269F40[0]->unkBC.x = 1.3f;
    func_8010EEF8("newwave.ndo", -25.0f, 70.0f, 500.0f, 0.1f, 0.0f, 3.14f, 1.0f, 0.7f, 1.0f, 0xFF);
    func_80142700(D_80269F40[1], 4);
    func_80133998(D_80269F40[1], 0, 1, 1, 1.1f);
    D_80269F40[1]->unkBC.x = 1.3f;
    func_8010EEF8("newwave.ndo", -25.0f, -125.0f, 500.0f, 0.1f, 0.0f, 3.14f, 0.9f, 0.9f, 1.0f, 0xFF);
    func_80142700(D_80269F40[2], 4);
    func_80133998(D_80269F40[2], 0, 1, 1, 0.9f);
    D_80269F40[2]->unkBC.x = 1.3f;
    func_8010EEF8("newwave.ndo", -25.0f, -70.0f, 500.0f, 0.1f, 0.0f, 3.14f, 0.9f, 0.9f, 1.0f, 0xFF);
    func_80142700(D_80269F40[3], 4);
    func_80133998(D_80269F40[3], 0, 1, 1, 0.9f);
    D_80269F40[3]->unkBC.x = 1.3f;
    func_8010EEF8("newglove.ndo", 360.0f, 396.0f, 550.0f, 0.0f, 3.5f, 0.0f, 1.0f, 1.0f, 1.0f, 0xFF);
    func_80142700(D_80269F40[4], 4);
    func_80133998(D_80269F40[4], 0, 0, 0, 1.0f);
    func_80133998(D_80269F40[4], 2, 1, 1, 1.0f);
    func_8014A50C(&D_801F7CB8, "horn0001.bmp", 270, 112, 0, 1);
    D_801F7CB8.unk70 = &D_801F1B24[33];
    D_801F7CB8.unk6C = 0;
    func_8014A50C(&D_801F6DC0, "note0001.bmp", 260, 70, 0, 1);
    D_801F6DC0.unk70 = &D_801F1B24[34];
    D_801F6DC0.unk6C = 0;
    func_8010F0B8(4);
    D_801E650C[0] = 3;
    D_801E650C[1] = 0;
    D_801E650C[2] = 1;
    D_801E650C[3] = 2;
    func_801170DC(arg0, arg1);
    return 1;
}
