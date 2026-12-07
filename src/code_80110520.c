/*
 * vram 0x80110520-0x80112830 (0x2310 bytes, 5 functions), -O2.
 *
 * Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
 * had no translation unit at all. All five functions are C. Method and
 * oracles: notes/MAIN_CARVE.md.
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
    /* 0x00 */ s32 (*funcs[7])(MenuInput *, struct State *);
    /* 0x1C */ u32 cur;
    /* 0x20 */ s32 count;
    /* 0x24 */ MenuItem items[10];
} State; /* 0xEC */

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

extern s32      D_801E5894;
extern f32      D_801E58A0;
extern s32      D_801E58A4;
extern s32      D_801E64C8;
extern f32      D_801E6598;
extern s32      D_801E65A0;
extern s32      D_801E65A4;
extern s32      D_801E65A8;
extern s32      D_801E65AC;
extern s32      D_801E65B0;
extern s32      D_801E65B4;
extern s32      D_801E65B8;
extern f32      D_801E6614[4];
extern u8       D_801EC7A7;
extern f32      D_801F60A0[];
extern s32      D_801F6128[];
extern ObjB     D_801F65A8[];
extern s32      D_801F6860;
extern s16      D_801F6864;
extern s32      D_801F6C88;
extern ObjB     D_801F9208;
extern SaveSlot D_801EAA44[];
/* The name drawn on an empty slot, by language. */
extern char    *D_801EAD5C[];
/* The slot screen's texts, [text][language]. The ROM scales the two indices
 * separately (0x80111694), and cse reaches [11][lang] as -0xC off the
 * register holding &[12] (0x80110938) and [8][lang] as +0x18 off &[6]
 * (0x80111B14). */
extern char    *D_801EADF8[][3];
/* The four swing slots' kinds, src/code_8010E0D0.c's array. */
extern s32      D_801E650C[];

int  abs(int x);
s32  sprintf(char *s, const char *fmt, ...);
f32  sinf(f32 x);
void func_8010E400(void);
void func_8010E558(void);
void func_8010E560(void);
void func_8010F0B8(s32 n);
void func_8010F1AC(s32 n);
void func_8010F520(s32 n);
s32  func_801100B8(MenuInput *input, State *state);
s32  func_80112808(s32 slot);
void func_8012519C(void);
void *func_801469E4(s16 x, s16 y, u8 r, u8 g, u8 b, u8 a, f32 sx, f32 sy, u8 state, void *text, u8 centered);
void func_8014A50C(ObjB *o, char *name, s32 x, s32 y, s32 depth, s32 arg5);
void func_8010F23C(s32 n);
void func_8011FF08(ObjB *node);
s32  func_80110598(MenuInput *arg0, State *arg1);

/* Starts or ends a slot copy: the first press remembers the slot under the
 * cursor as the source, the second asks to overwrite if the cursor has moved.
 * It is a menu item's callback (D_801E58BC[2].items[3].unk0C, the word at
 * 0x801E5B00), and func_80110598's case 3 calls it: its body is in the ROM there, statement
 * for statement (0x801120D0), and nothing in the ROM jumps to it.
 *
 * `__inline`, without `static`, gives both copies with the object compiled
 * -O2 as the Makefile has it; without the keyword the call is a jal (1867 of
 * func_80110598's 1896 words). Compiled -O3 no keyword is needed: all five
 * functions are byte-identical with it and without it, and the object's
 * three other calls into itself are the ones -finline-functions leaves alone
 * (func_80112808, defined after its caller; func_80110598, 1896 words). So
 * the bytes do not say which of the two the original had. */
__inline void func_80110520(void) {
    if (D_801E65A0 == 0) {
        D_801F6864 = D_801EAB24;
    } else if (D_801EAB24 != D_801F6864) {
        D_801E65A4 = 1;
    }
    D_801E65A0 = D_801E65A0 == 0;
    D_801E58A8--;
}

/* The save-slot screen, drawn and run every frame: the heading, the six
 * slots with their names, and under them either the three buttons (start,
 * erase, copy) or, while D_801E65A4 is set, the two answers to the erase /
 * overwrite prompt. D_801E65A8 is the slot page (a button was chosen and the
 * cursor is on the slots; the chosen button is kept in D_801F6860 and the
 * slot's time and completion are shown), D_801E65A0 the copy in progress
 * (source slot D_801F6864) and D_801EAB24 the slot under the cursor.
 *
 * What the ROM decided, each with the alternative measured (words of 1896):
 *  - the third button's text row is `D_801E65A0 + 2 + (D_801E65A0 ?
 *    (D_801EAB24 == D_801F6864) : 0)`: copy, paste, and cancel on the source
 *    slot. The ROM (0x80111644) reads D_801E65A0 once, has `+ 2` in a
 *    register ahead of both tests, and multiplies by three in each arm on a
 *    different register (the + 3 arm and the + 2 arm) with only the `sll 2`
 *    shared. That is fold distributing `+` over a conditional operand, which
 *    wraps the other operand in a SAVE_EXPR, and then `* 12` over the result:
 *    (S, c1 ? (c2 ? (S + 1) * 12 : S * 12) : S * 12). fold does it for a
 *    `?:` or a comparison, not for `&&`: `+ (D_801E65A0 && ...)` is a
 *    store-flag (1869), and with the conditional around the whole row,
 *    `c ? D_801E65A0 + 3 : D_801E65A0 + 2` or `D_801E65A0 + (c ? 3 : 2)`,
 *    there is no SAVE_EXPR, the false arm reloads D_801E65A0 and jump2 merges
 *    the multiplies (1880; a conditional over the rows or over the strings
 *    1873, 1872). `(c2 ? 1 : 0)` inside and `!= 0` on the test are the same
 *    bytes as this.
 *  - `arg0->code = 6; D_801E65A8 = 0; arg1->cur = D_801F6860;` (B on the
 *    slot page, 0x80111CF8) loads D_801F6860 ahead of the store through
 *    arg0: the store is a member store. See MenuInput in include/structs.h.
 *  - three more counters than `i` and `j`: the completion count's loop has
 *    its own ($t2, with the five shift amounts in $a1-$a3/$t0/$t1) and so
 *    has the loop that sets the actors' unk26 ($v1). With `i` for the first
 *    the counter takes $s0; with one variable for the two of them the first
 *    loop's counter takes $a1 and its five givs each move up a register.
 *  - `count` is unsigned (multu/srl for `* 100 / 90` at 0x80110870) and is
 *    zeroed ahead of the `if`, between the two stores it sits between in
 *    the ROM (0x80110758).
 *  - the slot name's x is `i * 50 + (s16)(xoff + 35)`: the ROM adds 35 to
 *    the offset and then the i * 50 induction variable, which starts at 0
 *    (0x80110CF8, 0x80110DC0). Without the narrowing fold moves the 35 onto
 *    i * 50 whichever way the sum is associated (1892, 1889: the variable
 *    then starts at 0x23 and the addiu is gone); the cast around the whole
 *    sum or on the left (1892, 1889, 1894) and an s16 `xoff` (1886, 1885,
 *    1885, 1888) give other code. It is a cast to the parameter's own type
 *    and the only spelling found.
 *  - the erase prompt's second line is drawn by two calls, one per arm of
 *    `lang == 2` (0.8f wide in that language); the ROM has the argument
 *    stores in both arms (0x80111AB0, 0x80111ADC).
 *  - `D_80269F40[2]->unk26 = 0` twice in a row is the ROM's (0x801116E8,
 *    0x801116F4).
 *  - case 2 walks down with `i - 1` as the index (`for (i = 6; i > 0;
 *    i--)`): the ROM keeps i and i - 1 in two registers and does not reduce
 *    the index (0x80112210). `for (i = 5; i >= 0; i--)` is reduced to a
 *    walking offset.
 *  - the three `arg1->cur = 0; D_801F6860 = k; D_801E65A8 = 1;` tails are
 *    in that order (six orders measured; the others leave a store in the
 *    wrong place or the first tail merged into the other two).
 *  - case 3's toggle is a call of func_80110520, expanded in place (see
 *    there). Written out statement by statement it is the same bytes.
 *  - `(s32)arg1->cur` is tested signed throughout (bgtz/blez/slti at
 *    0x80111114, 0x80111138, 0x80111B4C, 0x80111D4C). */

/* The selected item's alpha, swinging between 76 and 256; a button's alpha
 * (pulsing if it is the current item, halved or dimmed while a copy is in
 * progress) and its scale. Each use in the ROM is the expression in full. */
#define PULSE(k) (sinf(D_801E58A0 * (k)) * 90.0f + 128.0f + 38.0f)
#define ITEM_ALPHA(n) \
    ((arg1->cur == (n)) ? ((D_801E65A0 != 0) ? pulse / 2.0f : pulse) : ((D_801E65A0 != 0) ? 0x80 : 0xFF))
#define ITEM_SCALE(n) ((arg1->cur == (n)) ? 1.0f : 0.8f)

s32 func_80110598(MenuInput *arg0, State *arg1) {
    char buf[256];
    s32 i;
    s32 j;
    s32 k;
    s32 m;
    u32 count;
    s32 xoff;
    f32 pulse;
    s32 saved;

    func_80145680(1);
    func_801469E4(260, D_801F60A0[0] / 4.0f + 227.0f, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 1, D_801EADF8[10][D_801E7530[0].unk56], 1);
    func_80145680(0);
    D_801F65A8[0].unk0C = 35.0f - D_801F60A0[2];
    D_801F65A8[1].unk0C = 85.0f - D_801F60A0[1];
    D_801F65A8[2].unk0C = 135.0f - D_801F60A0[0];
    D_801F65A8[3].unk0C = D_801F60A0[0] + 185.0f;
    D_801F65A8[4].unk0C = D_801F60A0[1] + 235.0f;
    D_801F65A8[5].unk0C = D_801F60A0[2] + 285.0f;
    D_80269F40[0]->unkBC.x = 1.5f;
    D_80269F40[1]->unkBC.x = 1.5f;
    D_80269F40[2]->unkBC.x = 1.5f;
    D_80269F40[2]->unkBC.y = 1.0f;
    count = 0;
    D_801F6128[4] = 1;
    D_80269F40[2]->unkBC.z = 1.0f;
    if (D_801E65A8 != 0) {
        for (k = 0; k < 6; k++) {
            if ((D_801EAA44[D_801EAB24].unk04 >> (k * 5)) & 1) {
                count += 2;
            }
            if ((D_801EAA44[D_801EAB24].unk04 >> (k * 5 + 1)) & 1) {
                count += 2;
            }
            if ((D_801EAA44[D_801EAB24].unk04 >> (k * 5 + 2)) & 1) {
                count += 2;
            }
            if ((D_801EAA44[D_801EAB24].unk04 >> (k * 5 + 3)) & 1) {
                count += 3;
            }
            if ((D_801EAA44[D_801EAB24].unk04 >> (k * 5 + 4)) & 1) {
                count += 2;
            }
            count += (D_801EAA44[D_801EAB24].unk08 >> (k * 5)) & 1;
            count += (D_801EAA44[D_801EAB24].unk08 >> (k * 5 + 1)) & 1;
            count += (D_801EAA44[D_801EAB24].unk08 >> (k * 5 + 2)) & 1;
            count += (D_801EAA44[D_801EAB24].unk08 >> (k * 5 + 4)) & 1;
        }
        count = count * 100 / 90;
        func_80145680(1);
        sprintf(buf, D_801EADF8[12][D_801E7530[0].unk56], D_801EAA44[D_801EAB24].unk0C,
                (D_801EAA44[D_801EAB24].unk10 < 3) ? 3 : D_801EAA44[D_801EAB24].unk10);
        func_801469E4(160, 80, 0xFF, 0xFF, 0, 0xFF, 0.8f, 0.8f, 1, buf, 1);
        sprintf(buf, D_801EADF8[11][D_801E7530[0].unk56], count);
        func_801469E4(160, 90, 0xFF, 0xFF, 0, 0xFF, 0.8f, 0.8f, 1, buf, 1);
        func_80145680(0);
    }
    if (D_801E65A4 != 0) {
        D_80269F40[0]->unkBC.x = 0.9f;
        D_80269F40[1]->unkBC.x = 0.9f;
        D_80269F40[2]->unkBC.x = 0.0f;
        D_80269F40[2]->unkBC.y = 0.0f;
        D_801F6128[4] = 2;
        D_801F6128[5] = 3;
        D_80269F40[2]->unkBC.z = 0.0f;
    }
    for (i = 0; i < 6; i++) {
        if (i == D_801EAB24 && (D_801E65A8 != 0 || D_801E65A0 != 0)) {
            D_801F65A8[i].unk20 = 0xFF;
            D_801F65A8[i].unk21 = 0xFF;
            D_801F65A8[i].unk22 = 0xFF;
            D_801F65A8[i].unk23 = (arg1->cur == 0) ? PULSE(0.65) : 0xFF;
            D_801F65A8[i].unk18 = 1500;
            D_801F65A8[i].unk1C = 1500;
        } else if (D_801E65A0 != 0 && i == D_801F6864) {
            D_801F65A8[i].unk20 = 0xFF;
            D_801F65A8[i].unk21 = 100;
            D_801F65A8[i].unk22 = 100;
            D_801F65A8[i].unk23 = 0xFF;
            D_801F65A8[i].unk18 = 1400;
            D_801F65A8[i].unk1C = 1400;
        } else {
            D_801F65A8[i].unk20 = 155;
            D_801F65A8[i].unk21 = 155;
            D_801F65A8[i].unk22 = 155;
            D_801F65A8[i].unk23 = 0xFF;
            D_801F65A8[i].unk18 = 0x400;
            D_801F65A8[i].unk1C = 0x400;
        }
    }
    if (arg1->cur == 0 || D_801E65A0 != 0) {
        if (D_801E65B0 != 0 && D_801E65A4 == 0 && D_801E64C8 != 0) {
            if (abs(D_801FAA90[D_80202218].stickX) > 20) {
                if (D_801E65B8 == 0) {
                    if (D_801FAA90[D_80202218].stickX > 0) {
                        if (D_801EAB24 < 5) {
                            D_801EAB24++;
                            func_801793DC(0xD4, 100, 0x80, 0x80);
                        }
                    } else if (D_801EAB24 > 0) {
                        func_801793DC(0xD4, 100, 0x80, 0x80);
                        D_801EAB24--;
                    }
                    D_801E65B8 = 8;
                }
            }
        }
        if (D_801E65B8 != 0) {
            D_801E65B8--;
        }
    } else {
        D_801E65B8 = 8;
    }
    func_80145680(1);
    for (i = 0; i < 6; i++) {
        switch (i) {
        case 0:
            xoff = -D_801F60A0[2];
            break;
        case 1:
            xoff = -D_801F60A0[1];
            break;
        case 2:
            xoff = -D_801F60A0[0];
            break;
        case 3:
            xoff = D_801F60A0[0];
            break;
        case 4:
            xoff = D_801F60A0[1];
            break;
        case 5:
            xoff = D_801F60A0[2];
            break;
        }
        func_80145680(1);
        if (func_80112808(i)) {
            func_801469E4(i * 50 + (s16)(xoff + 35), D_801E65B4 + 30, 0xFF, 0xFF, 0, 0xFF, 0.8f, 0.8f, 1, D_801EAD5C[D_801E7530[0].unk56], 1);
        } else {
            func_801469E4(i * 50 + (s16)(xoff + 35), D_801E65B4 + 30, 0xFF, 0xFF, 0xFF, 0xFF, 0.8f, 0.8f, 1, &D_801EAA44[i], 1);
        }
        func_80145680(0);
    }
    func_80145680(0);
    func_8012519C();
    pulse = PULSE(0.65);
    D_80269F40[0]->unk78.x = D_801E6614[2];
    D_80269F40[0]->unk78.y = sinf(D_801E58A0 * 0.2) * 0.1 + 3.14;
    D_80269F40[0]->unk78.z = sinf(D_801E58A0 * 0.15) * 0.1;
    D_80269F40[1]->unk78.x = D_801E6614[1];
    D_80269F40[1]->unk78.y = sinf(D_801E58A0 * 0.3) * 0.1 + 3.14;
    D_80269F40[1]->unk78.z = sinf(D_801E58A0 * 0.15) * 0.1;
    D_80269F40[2]->unk78.x = D_801E6614[0];
    D_80269F40[2]->unk78.y = sinf(D_801E58A0 * 0.1) * 0.1 + 3.14;
    D_80269F40[2]->unk78.z = sinf(D_801E58A0 * 0.15) * 0.1;
    for (j = 0; j < D_801EC860; j++) {
        func_8015C350(&D_80269F40[j]->unk9C, &D_80269F40[j]->unk78.x);
    }
    if (D_801E65A0 == 0) {
        if (arg1->cur == 0) {
            arg1->items[0].unk04 = D_801EAB24 * 50 + 35;
        }
        if (D_801E65B0 != 0) {
            func_801100B8(arg0, arg1);
        }
        if ((s32)arg1->cur <= 0) {
            if (D_801E65A8 == 0) {
                arg1->cur = 1;
            }
        }
        if ((s32)arg1->cur > 0) {
            if (D_801E65A8 != 0) {
                arg1->cur = 0;
            }
        }
    } else {
        D_801F9208.unk0C -= (D_801F9208.unk0C - (f32)(D_801EAB24 * 50 + 35)) / 3.0f;
        D_801F9208.unk10 -= (D_801F9208.unk10 - 60.0f) / 3.0f;
    }
    if (D_801E65A4 == 0) {
        for (m = 0; m < D_801EC860; m++) {
            D_80269F40[m]->unk26 = 0xFF;
        }
        saved = arg1->cur;
        if (D_801E65A8 != 0) {
            arg1->cur = D_801F6860;
        }
        func_801469E4(D_801F60A0[0] + 160.0f, D_801E65B4 + 95, 0xFF, 0xFF, 0xFF, ITEM_ALPHA(1), ITEM_SCALE(1), ITEM_SCALE(1), 1, D_801EADF8[0][D_801E7530[0].unk56], 1);
        func_801469E4(160.0f - D_801F60A0[1], D_801E65B4 + 126, 0xFF, 0xFF, 0xFF, ITEM_ALPHA(2), ITEM_SCALE(2), ITEM_SCALE(2), 1, D_801EADF8[1][D_801E7530[0].unk56], 1);
        func_801469E4(D_801F60A0[2] + 160.0f, D_801E65B4 + 159, 0xFF, 0xFF, 0xFF, (arg1->cur == 3) ? pulse : 0xFF, ITEM_SCALE(3), ITEM_SCALE(3), 1,
                      D_801EADF8[D_801E65A0 + 2 + (D_801E65A0 ? (D_801EAB24 == D_801F6864) : 0)][D_801E7530[0].unk56], 1);
        arg1->cur = saved;
    } else {
        D_80269F40[2]->unk26 = 0;
        D_80269F40[2]->unk26 = 0;
        func_801469E4(D_801F60A0[0] + 160.0f, D_801E65B4 + 124, 0xFF, 0xFF, 0xFF, ITEM_ALPHA(2), ITEM_SCALE(2), ITEM_SCALE(2), 1, D_801EADF8[5][D_801E7530[0].unk56], 1);
        func_801469E4(160.0f - D_801F60A0[0], D_801E65B4 + 159, 0xFF, 0xFF, 0xFF, ITEM_ALPHA(3), ITEM_SCALE(3), ITEM_SCALE(3), 1, D_801EADF8[6][D_801E7530[0].unk56], 1);
        func_80145680(1);
        func_801469E4(D_801F60A0[0] + 160.0f, D_801E65B4 + 78, 0xFF, 50, 50, 0xFF, 1.0f, 1.0f, 1, D_801EADF8[7][D_801E7530[0].unk56], 1);
        if (D_801E7530[0].unk56 == 2) {
            func_801469E4(160.0f - D_801F60A0[0], D_801E65B4 + 93, 0xFF, 50, 50, 0xFF, 0.8f, 1.0f, 1, D_801EADF8[8][D_801E7530[0].unk56], 1);
        } else {
            func_801469E4(160.0f - D_801F60A0[0], D_801E65B4 + 93, 0xFF, 50, 50, 0xFF, 1.0f, 1.0f, 1, D_801EADF8[8][D_801E7530[0].unk56], 1);
        }
        func_80145680(0);
        if ((s32)arg1->cur < 2) {
            arg1->cur = 2;
        }
        if ((s32)arg1->cur > 3) {
            arg1->cur = 3;
        }
        if (arg0->code == 4) {
            arg0->code = 6;
            if (arg1->cur == 2) {
                if (D_801E65A4 == 2) {
                    arg0->code = 4;
                    D_801E65B0 = 0;
                    arg1->cur = 1;
                    D_801E65A4 = 3;
                } else {
                    D_801EAA44[D_801EAB24] = D_801EAA44[D_801F6864];
                    func_80132CAC();
                    func_80132DA8();
                    D_801E65A4 = 0;
                    arg1->cur = 3;
                }
            } else {
                if (D_801E65A4 == 2) {
                    arg1->cur = 2;
                }
                D_801E65A4 = 0;
            }
        }
    }
    if (D_801FAA90[D_80202218].unk036[1] != 0) {
        if (D_801E65A0 != 0) {
            D_801EAB24 = D_801F6864;
        } else if (D_801E65A8 != 0) {
            arg0->code = 6;
            D_801E65A8 = 0;
            arg1->cur = D_801F6860;
        }
    }
    if (D_801E65A8 != 0) {
        D_801F6128[5] = 0;
    }
    if (arg0->code == 0 || arg0->code == 1) {
        if ((s32)arg1->cur > 0) {
            D_801E6614[arg1->cur - 1] = 6.28f;
        }
    }
    D_801E6614[0] *= 0.9;
    D_801E6614[1] *= 0.9;
    D_801E6614[2] *= 0.9;
    if (arg0->code == 5) {
        if (D_801E65A4 == 0) {
            D_801E58A4 = 1;
            D_801E65A8 = 0;
            func_8010E400();
            D_801E65A0 = 0;
            D_801E65A4 = 0;
            func_8010F1AC(3);
            D_801E65AC = 1;
            D_801E65B0 = 0;
            return 1;
        }
        D_801E65A8 = 0;
        D_801E65A4 = 0;
    }
    if (D_801E65A4 != 0) {
        D_801E6598 = 40.0f;
    } else {
        D_801E6598 = 0.0f;
    }
    if (arg0->code == 4) {
        if (D_801E65A0 != 0) {
            func_801793DC(0xD8, 100, 0x80, 0x80);
        }
        switch (arg1->cur) {
        case 0:
            switch (D_801F6860) {
            case 1:
                if (D_801EAA44[D_801EAB24].unk00 == 0xD) {
                    arg1->cur = 2;
                    D_801E58A4 = 5;
                    D_801E65A8 = 0;
                    func_8010E400();
                    D_801E65B0 = 0;
                    func_8010F1AC(3);
                } else {
                    D_801E65B0 = 0;
                    D_801E5894 = 1;
                    func_8010E400();
                    D_801E65A8 = 0;
                    func_8010F1AC(3);
                }
                return 1;
            case 2:
                if (D_801EAA44[D_801EAB24].unk00 == 0xD) {
                    arg1->cur = 2;
                    D_801E65A8 = 0;
                    func_8010E400();
                    func_8010F1AC(3);
                    D_801E65B0 = 0;
                    return 1;
                }
                D_801E65A4 = 2;
                D_801E65A8 = 0;
                arg1->cur = 2;
                break;
            case 3:
                if (func_80112808(D_801EAB24)) {
                    if (D_801E65A0 != 0) {
                        D_801EAA44[D_801EAB24] = D_801EAA44[D_801F6864];
                        func_80132CAC();
                        func_80132DA8();
                        D_801E65A4 = 0;
                        D_801E65A8 = 0;
                        D_801E65A0 = 0;
                        arg1->cur = 3;
                        break;
                    }
                }
                func_80110520();
                if (D_801E65A0 == 0) {
                    D_801E65A8 = 0;
                    arg1->cur = 3;
                }
                break;
            }
            break;
        case 1:
            if (D_801E65A4 == 3) {
                func_8010E400();
                D_801E65A8 = 0;
                arg1->cur = 2;
                func_8010F1AC(3);
                D_801E65B0 = 0;
                return 1;
            }
            D_801EAB24 = 0;
            for (i = 0; i < 6; i++) {
                if (D_801EAA44[i].unk00 != 0xD) {
                    D_801EAB24 = i;
                }
            }
            arg1->cur = 0;
            D_801F6860 = 1;
            D_801E65A8 = 1;
            break;
        case 2:
            for (i = 6; i > 0; i--) {
                if (D_801EAA44[i - 1].unk00 == 0xD) {
                    D_801EAB24 = i - 1;
                }
            }
            arg1->cur = 0;
            D_801F6860 = 2;
            D_801E65A8 = 1;
            break;
        case 3:
            D_801EAB24 = 0;
            for (i = 0; i < 6; i++) {
                if (D_801EAA44[i].unk00 != 0xD) {
                    D_801EAB24 = i;
                }
            }
            arg1->cur = 0;
            D_801F6860 = 3;
            D_801E65A8 = 1;
            break;
        case 4:
            func_8010E400();
            func_8010F1AC(3);
            D_801E65B0 = 0;
            return 1;
        }
    }
    func_8010F520(3);
    return 0;
}

s32 func_80112338(MenuInput *arg0, State *arg1) {
    func_8010E560();
    D_801EAB24 = 0;
    arg1->cur = 1;
    func_8010EEF8("newwave.ndo", 0.0f, -125.0f, 500.0f, 3.14f, 0.0f, 0.0f, 3.3f, 1.2f, 1.0f, 255);
    func_80142700(D_80269F40[0], 4);
    func_80133998(D_80269F40[0], 0, 1, 1, 0.8f);
    D_80269F40[0]->unkBC.x = 1.5f;
    func_8010EEF8("newwave.ndo", 0.0f, -70.0f, 500.0f, 3.14f, 0.0f, 3.14f, 3.3f, 1.2f, 1.0f, 255);
    func_80142700(D_80269F40[1], 4);
    func_80133998(D_80269F40[1], 0, 1, 1, 1.1f);
    D_80269F40[1]->unkBC.x = 1.5f;
    func_8010EEF8("newwave.ndo", 0.0f, -15.0f, 500.0f, 3.14f, 0.0f, 0.0f, 3.6f, 1.2f, 1.0f, 255);
    func_80142700(D_80269F40[2], 4);
    func_80133998(D_80269F40[2], 0, 1, 1, 1.0f);
    D_80269F40[2]->unkBC.x = 1.5f;
    func_8014A50C(&D_801F65A8[0], "saveslot.bmp", 0x3C, D_801E65B4 + 5, 0, 1);
    func_8014A50C(&D_801F65A8[1], "saveslot.bmp", 0x64, D_801E65B4 + 5, 0, 1);
    func_8014A50C(&D_801F65A8[2], "saveslot.bmp", 0x8C, D_801E65B4 + 5, 0, 1);
    func_8014A50C(&D_801F65A8[3], "saveslot.bmp", 0xB4, D_801E65B4 + 5, 0, 1);
    func_8014A50C(&D_801F65A8[4], "saveslot.bmp", 0xDC, D_801E65B4 + 5, 0, 1);
    func_8014A50C(&D_801F65A8[5], "saveslot.bmp", 0x104, D_801E65B4 + 5, 0, 1);
    func_8010F0B8(3);
    D_801E650C[0] = 1;
    D_801E650C[1] = 2;
    D_801E650C[2] = 3;
    D_801E650C[3] = 0;
    func_80110598(arg0, arg1);
    D_801E65AC = 0;
    return 1;
}

s32 func_801126C4(MenuInput *arg0, State *arg1) {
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
