/*
 * vram 0x80112830-0x80114740 (0x1F10 bytes, 6 functions), -O2.
 *
 * Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
 * had no translation unit at all; nothing here is decompiled yet, so the
 * value of the file is the boundary. Method and oracles:
 * notes/MAIN_CARVE.md.
 *
 * rodata run 4: 0x80100400-0x80100600. First literal 0x80100424 (= pair +
 * 0x24), last one referenced from this text range 0x801005DC. Nothing
 * outside 0x80112830-0x80114740 references into the run, and no function in
 * this object references outside it. Claimed in glover.yaml as
 * [0x80100400, 0x801005F8): the pair is the `#ident` lines below, and the
 * non-zero debris from 0x801005F8 to the next pair is an asm subsegment.
 *
 * LOWER boundary 0x80112830 -- FILL, the 0x0A00CCA8 word described as code_80110520.c's upper seam.
 *
 * UPPER boundary 0x80114740 -- FILL. jr $ra at 0x80114730, delay slot 0x80114734, then two words at
 * 0x80114738 reading "ength.__" -- the tail of _tcslen/wcslen next to
 * __imp_.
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

/* The actor's graphics chain, src/code_8010E0D0.c's spelling of it. */
typedef struct GfxB {
    /* 0x00 */ u8    pad00[0x32];
    /* 0x32 */ u16   unk32;
} GfxB;

typedef struct ActSkel {
    /* 0x00 */ u8    pad00[0xC];
    /* 0x0C */ GfxB *unk0C;
} GfxA;

/* The save slot as src/code_8011C7F0.c recovered it. */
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

/* Sprite and ObjB as src/code_8014A5C0.c recovered them. */
typedef struct Tile Tile;

typedef struct Sprite {
    /* 0x00 */ u8    pad00[0x34];
    /* 0x34 */ Tile *unk34;
    /* 0x38 */ u8    pad38[0xC];
} Sprite; /* 0x44 */

typedef struct ObjB {
    /* 0x00 */ struct ObjB *next;
    /* 0x04 */ struct ObjB *prev;
    /* 0x08 */ void  *unk08;
    /* 0x0C */ f32    unk0C;
    /* 0x10 */ f32    unk10;
    /* 0x14 */ s16    unk14;
    /* 0x16 */ s16    unk16;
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

extern u8       D_80092030[];
extern u8       D_800B7830[];
extern s32      D_801E5894;
extern s32      D_801E58A4;
extern s32      D_801E64C8;
extern s32      D_801E65B0;
extern s32      D_801E650C[];
extern f32      D_801E6598;
extern s32      D_801E660C;
extern f32      D_801E6614[4];
extern s32      D_801F6128[];
extern s32      D_801E6608;
extern u8       D_801E662C;
extern SaveSlot D_801EAA44[];
extern u8       D_801F1CD4[0x10];
extern s32      D_801F21A8;
extern s32      D_801F6C88;
extern ObjB     D_801F9208;

void func_8010E558(void);
void func_8010E560(void);
void func_8010F0B8(s32 n);
void func_8010EBE8(void);
void func_8010F23C(s32 n);
void func_8011F9F4(void);
void func_8011FF40(s32 level);
void func_8012BEE0(void);
void func_8014A50C(ObjB *o, char *name, s32 x, s32 y, s32 depth, s32 arg5);
void func_801BB9AC(s32 arg0, s32 arg1);
s32  func_80112F80(void *arg0, void *arg1);

void func_80112830(void) {
    func_80145680(0);
    D_801EC7F0 = 0;
    func_8014ABEC();
    if (D_801F9208.unk24 == NULL) {
        func_8014A50C(&D_801F9208, "glob01.bmp", 0x69, 0x3C, 0, 1);
        D_801F9208.unk70 = D_801F1CD4;
        D_801F9208.unk6C = 0;
    }
    D_801E65B0 = 1;
    D_801ED3BC = 1.0f;
}

/* Sets up the title screen: four "newwave.ndo" banners built by hand (the
 * calls func_8010EEF8 makes, with a name of their own for the allocation and
 * no quaternion pass), the glove as the fifth foreground actor, and the four
 * swing slots. The banners are shifted sideways by D_801E660C. */
s32 func_801128C8(s32 *arg0, State *arg1) {
    func_8010E560();
    D_801E65B0 = 1;
    arg1->cur = 1;
    D_801F6128[4] = 1;
    D_801E650C[0] = 1;
    D_801E650C[1] = 2;
    D_801E650C[2] = 0;
    D_801E650C[3] = 3;
    D_801E6614[0] = 0.0f;
    D_801E6614[1] = 0.0f;
    D_801E6614[2] = 0.0f;
    D_801E6614[3] = 0.0f;
    D_80269F40[0] = func_8013FCDC(0xE4, 1, "TitA1");
    func_80142928(D_80269F40[0], "newwave.ndo", -15.0f, -30.0f, 400.0f, 0);
    D_80269F40[0]->unk78.z = 3.14f;
    D_80269F40[0]->unk78.y = 0.0f;
    D_80269F40[0]->unk78.x = -0.2f;
    D_80269F40[0]->unk26 = 0xFF;
    D_80269F40[0]->unkC8->unk0C->unk32 |= 2;
    func_80142700(D_80269F40[0], 4);
    func_80133998(D_80269F40[0], 0, 1, 1, 1.0f);
    D_80269F40[1] = func_8013FCDC(0xE4, 1, "TitA1");
    func_80142928(D_80269F40[1], "newwave.ndo", -15.0f, 35.0f, 400.0f, 0);
    D_80269F40[1]->unk78.z = 3.14f;
    D_80269F40[1]->unk78.y = 0.0f;
    D_80269F40[1]->unk78.x = -0.2f;
    D_80269F40[1]->unkBC.y = 0.6f;
    D_80269F40[1]->unk26 = 0xFF;
    D_80269F40[1]->unkC8->unk0C->unk32 |= 2;
    func_80142700(D_80269F40[1], 4);
    func_80133998(D_80269F40[1], 0, 1, 1, 0.8f);
    D_80269F40[2] = func_8013FCDC(0xE4, 1, "TitA1");
    func_80142928(D_80269F40[2], "newwave.ndo", -15.0f, 95.0f, 400.0f, 0);
    D_80269F40[2]->unk78.z = 3.14f;
    D_80269F40[2]->unk78.y = 0.0f;
    D_80269F40[2]->unk26 = 0xFF;
    D_80269F40[2]->unkC8->unk0C->unk32 |= 2;
    func_80142700(D_80269F40[2], 4);
    func_80133998(D_80269F40[2], 0, 1, 1, 1.1f);
    D_80269F40[3] = func_8013FCDC(0xE4, 1, "TitA1");
    func_80142928(D_80269F40[3], "newwave.ndo", -15.0f, -90.0f, 400.0f, 0);
    D_80269F40[3]->unk78.z = 3.14f;
    D_80269F40[3]->unk78.y = 0.0f;
    D_80269F40[3]->unk26 = 0xFF;
    D_80269F40[3]->unkC8->unk0C->unk32 |= 2;
    func_80142700(D_80269F40[3], 4);
    func_80133998(D_80269F40[3], 0, 1, 1, 1.1f);
    D_801EC860 = 4;
    func_8010EEF8("newglove.ndo", 325.0f, 396.0f, 550.0f, 0.0f, 3.5f, 0.0f, 1.0f, 1.0f, 1.0f, 0xFF);
    func_80142700(D_80269F40[4], 4);
    func_80133998(D_80269F40[4], 0, 0, 0, 1.0f);
    func_80133998(D_80269F40[4], 3, 0, 1, 1.0f);
    func_80133998(D_80269F40[4], 2, 1, 1, 1.0f);
    D_80269F40[0]->unk34.x += D_801E660C;
    D_80269F40[1]->unk34.x += D_801E660C;
    D_80269F40[2]->unk34.x += D_801E660C;
    D_80269F40[3]->unk34.x += D_801E660C;
    func_8010F0B8(4);
    D_801E6598 = 0.0f;
    func_80112F80(arg0, arg1);
    func_8010E560();
    func_80155AE4("inittitlewait");
    return 1;
}

s32 func_80112E18(s32 *arg0, State *arg1) {
    if (D_801E64C8 == 0) {
        func_8010F23C(4);
        if (D_801E58A4 == 9 || D_801E58A4 == 12) {
            D_801E5894 = 1;
        }
        func_8010E558();
        func_80112F80(arg0, arg1);
        return 0;
    }
    /* Nested, not one && chain: fold would merge the 3 and 4 tests into a
     * range check, and the ROM compares 3, 4 and 2 one at a time. */
    if (D_801E58A4 != 3) {
        if (D_801E58A4 != 4) {
            if (D_801E58A4 != 2) {
                func_80155A44("donttitleweair");
                func_8012C2B0(D_80092030, 0, 0x25800);
                func_8012C2B0(D_800B7830, 0, 0x25800);
            }
        }
    }
    func_8010F94C();
    D_801E65B0 = 1;
    if (arg1->items[arg1->cur].unk0C != NULL && D_801F6C88 != 0) {
        arg1->items[arg1->cur].unk0C();
        return 0;
    }
    return 1;
}

s32 func_80112F58(void *arg0, void *arg1) {
    func_80112F80(arg0, arg1);
    D_801E6608 = 0;
    return 1;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80112830/func_80112F80.s")

/* cse folds the save-table index to the 6 just stored, as in
 * src/code_8010E0D0.c's func_8010E174. */
s32 func_801145A4(void) {
    func_80155A44("dkr");
    func_8012C2B0(D_80092030, 0, 0x25800);
    func_8012C2B0(D_800B7830, 0, 0x25800);
    func_8010EBE8();
    D_801ED3BC = 1.0f;
    func_80155A44("dkr");
    D_801E5894 = 1;
    D_801EAB24 = 6;
    D_801EAA44[D_801EAB24].unk11 = 1;
    func_801BB9AC(0x16, 0);
    D_801F21A8 = 1;
    func_8011F9F4();
    D_801EC7F0 = 2;
    switch (D_801E662C) {
    case 0:
        func_8011FF40(10);
        break;
    case 1:
        func_8011FF40(16);
        break;
    case 2:
        func_8011FF40(20);
        break;
    case 3:
        func_8011FF40(25);
        break;
    case 4:
        func_8011FF40(30);
        break;
    case 5:
        D_801EC7F0 = 0;
        func_8012BEE0();
        break;
    }
    D_801E662C = (D_801E662C + 1) % 6;
    return 0;
}
