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

/* The sound options screen's per-frame draw and input.
 *
 * ASSEMBLER RULE: byte-exact only with tools/fixup_asm.py's pass 0c (the pad
 * behind an emptied `bc1fl` slot).  At the four selected-slider alphas cc1
 * writes `bc1fl / mul.s (annulled slot) / j / mul.s (slot)` and the ROM has
 * `mul / bc1fl / nop / nop / mul / j / nop`; without the rule the function is
 * one `nop` short at each of 0x80117A54, 0x80117C14, 0x80117DD8 and
 * 0x801180C8 (1317 instructions for 1321).
 *
 * What the ROM decided:
 *  - FADE is one expression written out at each use: 255 at full, and
 *    (110 - x) * 255 / 110 clamped at 0 once x is under 111 (the first test
 *    is against 111, the value against 110; both are the ROM's). Multiplied
 *    by the pulse it is `k * (c ? a : b)`, the product in each arm, which is
 *    where the four bc1fl sites come from.
 *  - the sliders' loop has a counter of its own (`j`, in $a2: no call in the
 *    loop); the actor loop's is `i` ($s0).
 *  - `D_801F6DC0.unk0C` is set before `D_801F7CB8.unk0C`: the ROM anchors
 *    D_801F60A0's addresses on [2], the first one the block meets
 *    (la at 0x80117528, [1] and [0] at -4 and -8 off it in the loop).
 *  - the stick's step is narrowed to s16 before it is added (sll/sra 16 at
 *    0x80117458).
 *  - only slider 1 clicks (func_801C08E4 with a five-frame gap); case 0 has
 *    no such block in the ROM.
 *  - `(s32)arg1->cur >= 2` is a signed test (slti at 0x801184B4), as the
 *    switch in func_801190BC is.
 *  - no local buffer here: the frame's 8 bytes at 0x30($sp) are reload's
 *    (built without one the frame is the ROM's 0x70). */
#define FADE(x, full) \
    ((D_801F6128[4] < 2) \
        ? (((111.0f - (x)) * 255.0f / 110.0f > 255.0f) \
            ? (full) \
            : (((110.0f - (x)) * 255.0f / 110.0f < 0) ? 0 : (110.0f - (x)) * 255.0f / 110.0f)) \
        : (full))
#define FADE_HALF(x) \
    ((D_801F6128[4] < 2) \
        ? (((111.0f - (x)) * 255.0f / 110.0f > 255.0f) \
            ? 0x7F \
            : (((110.0f - (x)) * 255.0f / 110.0f < 0) ? 0 : (110.0f - (x)) * 255.0f / 110.0f / 2.0f)) \
        : 0x7F)
#define PULSE(k) (sinf(D_801E58A0 * (k)) * 90.0f + 128.0f + 38.0f)

s32 func_801170DC(MenuInput *arg0, State *arg1) {
    s32 i;
    s32 j;

    func_80145680(1);
    func_801469E4(260, D_801F60A0[0] / 4.0f + 227.0f, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 1, D_801EAE70[D_801E7530[0].unk56], 1);
    func_80145680(0);
    if (D_801E6608 == 0) {
        D_80269F40[0]->unk78.x = D_801E6614[1];
        D_80269F40[0]->unk78.y = sinf(D_801E58A0 * 0.2) * 0.1 + 3.14;
        D_80269F40[0]->unk78.z = sinf(D_801E58A0 * 0.15) * 0.1;
        D_80269F40[1]->unk78.x = D_801E6614[0];
        D_80269F40[1]->unk78.y = sinf(D_801E58A0 * 0.3) * 0.1 + 3.14;
        D_80269F40[1]->unk78.z = sinf(D_801E58A0 * 0.15) * 0.1;
        D_80269F40[2]->unk78.x = D_801E6614[3];
        D_80269F40[2]->unk78.y = sinf(D_801E58A0 * 0.15) * 0.1 + 3.14;
        D_80269F40[2]->unk78.z = sinf(D_801E58A0 * 0.2) * 0.1;
        D_80269F40[3]->unk78.x = D_801E6614[2];
        D_80269F40[3]->unk78.y = sinf(D_801E58A0 * 0.19) * 0.1 + 3.14;
        D_80269F40[3]->unk78.z = sinf(D_801E58A0 * 0.2) * 0.1;
    }
    switch (arg1->cur) {
    case 0:
        D_801E65C4 += (s16)(D_801FAA90[D_80202218].stickX / 30);
        break;
    case 1:
        D_801E65C0 += (s16)(D_801FAA90[D_80202218].stickX / 30);
        if (D_801FAA90[D_80202218].stickX != 0) {
            if (D_801E66B4 == 0) {
                func_801C08E4(0x83, 100, 0x80, 0, -1);
                D_801E66B4 = 5;
            } else {
                D_801E66B4--;
            }
        }
        break;
    }
    D_801F6DC0.unk0C = 2.0f * D_801F60A0[2] + 260.0f;
    D_801F7CB8.unk0C = 270.0f - D_801F60A0[1];
    if (D_801E65C0 < 0) {
        D_801E65C0 = 0;
    }
    if (D_801E65C0 > 160) {
        D_801E65C0 = 160;
    }
    if (D_801E65C4 < 0) {
        D_801E65C4 = 0;
    }
    if (D_801E65C4 > 160) {
        D_801E65C4 = 160;
    }
    for (j = 0; j < 16; j++) {
        D_801F6E38[j].unk0C = (j * 6 + 135) + D_801F60A0[2];
        D_801F6E38[j].unk23 = FADE(D_801F60A0[0], 0xFF);
        D_801F7578[j].unk0C = (j * 6 + 135) - 2.0f * D_801F60A0[1];
        D_801F7578[j].unk23 = FADE(D_801F60A0[0], 0xFF);
        if ((f32)(D_801E65C4 - 5) / 10.0 < j) {
            D_801F6E38[j].unk23 = FADE_HALF(D_801F60A0[0]);
        }
        if ((f32)(D_801E65C0 - 5) / 10.0 < j) {
            D_801F7578[j].unk23 = FADE_HALF(D_801F60A0[0]);
        }
    }
    func_8012643C();
    for (i = 0; i < D_801EC860; i++) {
        func_8015C350(&D_80269F40[i]->unk9C, &D_80269F40[i]->unk78.x);
    }
    if (arg1->cur == 1) {
        D_801F7CB8.unk23 = FADE(D_801F60A0[0], 255.0f) * PULSE(0.65) / 255.0f;
    } else {
        D_801F7CB8.unk23 = FADE(D_801F60A0[0], 0xFF);
    }
    if (arg1->cur == 0) {
        D_801F6DC0.unk23 = FADE(D_801F60A0[0], 255.0f) * PULSE(0.65) / 255.0f;
    } else {
        D_801F6DC0.unk23 = FADE(D_801F60A0[0], 0xFF);
    }
    if (arg1->cur == 2) {
        func_801469E4(D_801F60A0[0] + 173.0f, 161, 0xFF, 0xFF, 0xFF, FADE(D_801F60A0[0], 255.0f) * PULSE(0.65) / 255.0f, 1.0f, 1.0f, 1, D_801EADEC[D_801E7530[0].unk56], 1);
    } else {
        func_801469E4(D_801F60A0[0] + 173.0f, 161, 0xFF, 0xFF, 0xFF, FADE(D_801F60A0[0], 0xFF), 0.8f, 0.8f, 1, D_801EADEC[D_801E7530[0].unk56], 1);
    }
    if (arg1->cur == 3) {
        func_801469E4(175, D_801F60A0[1] + 193.0f, 0xFF, 0xFF, 0xFF, FADE(D_801F60A0[0], 255.0f) * PULSE(0.65) / 255.0f, 1.0f, 1.0f, 1, D_801EAD8C[D_801E7530[0].unk56], 1);
    } else {
        func_801469E4(175, D_801F60A0[1] + 193.0f, 0xFF, 0xFF, 0xFF, FADE(D_801F60A0[0], 0xFF), 0.8f, 0.8f, 1, D_801EAD8C[D_801E7530[0].unk56], 1);
    }
    func_801469E4(160, 30, 0xFF, 0xFF, 0xFF, FADE(D_801F60A0[0], 0xFF), 0.8f, 0.8f, 1, D_801EAD38[D_801E7530[0].unk56], 1);
    func_8012519C();
    func_801100B8(arg0, arg1);
    if (arg0->code == 0 || arg0->code == 1) {
        D_801E6614[arg1->cur] = 6.28f;
    }
    D_801E6614[0] *= 0.9;
    D_801E6614[1] *= 0.9;
    D_801E6614[2] *= 0.9;
    D_801E6614[3] *= 0.9;
    if (arg0->code == 4 || arg0->code == 5) {
        if ((s32)arg1->cur >= 2 || arg0->code == 5) {
            if (D_801E64C0 == 1 && D_801E64C8 == 0) {
                return 0;
            }
            func_8010E400();
            func_8010F1AC(4);
            D_80269F40[4]->unkDC->unk08 = 0;
            func_80133998(D_80269F40[4], 1, 0, 0, 0.7f);
            return 1;
        }
    }
    func_8010F520(4);
    return 0;
}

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
