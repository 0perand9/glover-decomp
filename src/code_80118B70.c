/*
 * vram 0x80118B70-0x8011AB30 (0x1FC0 bytes, 10 functions), -O2.
 *
 * Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
 * had no translation unit at all. Method and oracles:
 * notes/MAIN_CARVE.md.
 *
 * rodata run 7: 0x80100A70-0x80100C30. First literal 0x80100A94 (= pair +
 * 0x24), last one referenced from this text range 0x80100C20. Nothing
 * outside 0x80118B70-0x8011AB30 references into the run, and no function in
 * this object references outside it. Claimed in glover.yaml as
 * [0x80100A70, 0x80100C24): the pair is the `#ident` lines below, and the
 * non-zero debris from 0x80100C24 to the next pair is an asm subsegment.
 *
 * LOWER boundary 0x80118B70 -- FILL, the "tcstok._" words described as code_80117020.c's upper seam.
 *
 * UPPER boundary 0x8011AB30 -- FILL. jr $ra at 0x8011AB1C, delay slot 0x8011AB20, then three words at
 * 0x8011AB24 -- 0x24350000 0x00000400 0x00000301, i.e. "$5" and then two
 * small non-instruction words: the tail of an ".idata$5" section name.
 */
#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"
#include "string.h"

/* The head of this object's .rodata run: the unreferenced "$Revision:"
 * pair every source file in this ROM emits, as the two `#ident` lines it
 * came from (see src/code_8010E0D0.c). They have to stay ahead of
 * everything in this file that emits rodata. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* An actor's graphics chain as src/code_8010E0D0.c spells it, down to the
 * flags func_8010EEF8 sets for a translucent model. */
typedef struct GfxB {
    /* 0x00 */ u8    pad00[0x32];
    /* 0x32 */ u16   unk32;
} GfxB;

typedef struct ActSkel {
    /* 0x00 */ u8    pad00[0xC];
    /* 0x0C */ GfxB *unk0C;
} GfxA;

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

/* The save slot, level record and level best-time record as
 * src/code_8011C7F0.c recovered them; see the comments there. */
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

typedef struct Level {
    /* 0x00 */ char name[0x28];
    /* 0x28 */ s32  unk28;
    /* 0x2C */ s32  unk2C;
    /* 0x30 */ s32  unk30;
    /* 0x34 */ u8   pad34;
    /* 0x35 */ u8   unk35;
    /* 0x36 */ u8   pad36[2];
} Level; /* 0x38 */

typedef struct LevelBest {
    /* 0x00 */ s16  score;
    /* 0x02 */ char name[4];
} LevelBest; /* 0x06 */

/* src/code_8011C7F0.c's sprite node, as far as this file reaches. */
typedef struct ObjB {
    /* 0x00 */ u8  pad00[0xC];
    /* 0x0C */ f32 unk0C;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ u8  pad14[0x60];
} ObjB; /* 0x74 */

extern s32       D_801E64C8;
extern SaveSlot  D_801EAA44[];
extern Level     D_801E6910[];
extern LevelBest D_801E6790[];
/* Three name bytes copied into a best-time record, read with lbu. */
extern u8        D_801E6700[];
extern u8  D_80092030[];
extern u8  D_800B7830[];
extern s32 D_801E5894;
extern s32 D_801E6720;
extern s32 D_801E65B0;
extern u32 D_801E6704;
extern u32 D_801E6708;
extern u32 D_801E670C;
extern u32 D_801E6710;
extern u32 D_801E6714;
extern u32 D_801E6718;
extern s32 D_801E671C;
extern s32 D_801E6724;
extern char D_801E66F4[];
extern char D_801E66F8[];
extern char D_801E66FC[];
extern char *D_801EAD44[];
extern char *D_801EAD98[];
extern ObjB D_801F9208;
extern s32 D_801E5898;
extern s32 D_801E650C[];
extern s32 D_801F6128[];
/* Four per-item floats, an array: func_80110598 and func_80112F80 store
 * D_801E6614[arg1->cur - 1] (%lo(D_801E6610) off cur * 4). */
extern f32 D_801E6614[4];
extern u32 D_801F7D34;
extern char D_801E66C0[];
/* The live name: three bytes, copied into the current save slot. */
extern u8  D_801FA9A8[];
extern s32 D_801E58A4;
extern f32 D_801E58A0;
extern s32 D_801E64C0;
extern s32 D_801E672C;
extern f32 D_801F60A0[];
/* Menu text, one pointer per language. */
extern char *D_801EADB0[];
extern char *D_801EADBC[];
extern char *D_801EADE0[];
extern char *D_801EAE70[];
extern char *D_801EAEA0[];

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

void func_8010E558(void);
void func_8010E560(void);
void func_8010F0B8(s32 n);
void func_8010EBE8(void);
void func_8010FB30(void);
void func_8010FB80(s32 arg0);
void func_8010F23C(s32 arg0);
void func_8010E400(void);
void func_8010F1AC(s32 n);
void func_8010F520(s32 n);
s32  func_801100B8(MenuInput *input, State *state);
void *func_801469E4(s16 x, s16 y, u8 r, u8 g, u8 b, u8 a, f32 sx, f32 sy, u8 state, void *text, u8 centered);
s32  func_801190BC(MenuInput *arg0, State *arg1);
s32  func_801198D0(MenuInput *arg0, State *arg1);
void func_8012643C(void);
s32  abs(s32 x);
/* Defined as (void) in src/code_8010E0D0.c, yet func_8011A6EC passes it its
 * own two arguments ($a0/$a1 reloaded from $s0/$s1 before the jal), so this
 * object saw no prototype for it. Admissible by owner ruling 2026-12-01: the
 * ROM passes arguments that the definition does not take. */
s32  func_8010E0D8();

s32 func_80118B70(MenuInput *arg0, State *arg1) {
    D_801E65B0 = 1;
    func_8010E560();
    func_80145680(0);
    D_801F7D34 = strlen(D_801E66C0) / D_801E6708;
    D_801E6704 = 0;
    D_801E6724 = 0;
    func_8010EEF8("titleboxb.ndo", 0.0f, -38.0f, 400.0f, 0.1f, 0.0f, 3.14f, 2.0f, 3.8f, 1.0f, 0xFF);
    func_8010EEF8("titleboxbf.ndo", 0.0f, -38.0f, 400.0f, 0.1f, 0.0f, 3.14f, 2.0f, 3.8f, 1.0f, 100);
    func_8010F0B8(2);
    func_8012C2B0(D_801E6700, 0, 4);
    func_80155AE4("initnamescr");
    func_801198D0(arg0, arg1);
    return 1;
}

/* Resets the four floats and puts up the two "newwave" actors, then goes on
 * as func_801190BC in state 6. The ROM reads D_801E6614[0] back once, just
 * after zeroing it, and keeps it in $f22 across both func_8010EEF8 calls,
 * so it is a local. */
s32 func_80118D54(MenuInput *arg0, State *arg1) {
    f32 x;

    D_801E5898 = 0;
    func_8010E560();
    func_80145680(0);
    D_801E6614[0] = 0.0f;
    D_801E6614[1] = 0.0f;
    D_801E6614[2] = 0.0f;
    D_801E6614[3] = 0.0f;
    x = D_801E6614[0];
    func_8010EEF8("newwave.ndo", x, -30.0f, 400.0f, 0.1f, x, 3.14f, 1.0f, 1.0f, 1.0f, 0xFF);
    func_80142700(D_80269F40[0], 4);
    func_80133998(D_80269F40[0], 0, 1, 1, 1.0f);
    D_80269F40[0]->unkC8->unk0C->unk32 |= 2;
    func_8010EEF8("newwave.ndo", x, 25.0f, 400.0f, 0.1f, x, 3.14f, 1.0f, 1.0f, 1.0f, 0xFF);
    func_80142700(D_80269F40[1], 4);
    func_80133998(D_80269F40[1], 0, 1, 1, 0.9f);
    D_80269F40[1]->unkC8->unk0C->unk32 |= 2;
    D_801E6720 = 0;
    arg1->cur = 1;
    func_8010F0B8(2);
    D_801E650C[0] = 1;
    D_801E650C[1] = 3;
    D_801E650C[2] = 0;
    D_801E650C[3] = 2;
    arg0->code = 6;
    func_801190BC(arg0, arg1);
    return 1;
}

/* strncmp reduced to equal / not equal: 1 at the first differing byte, 0 if
 * the strings agree up to a terminator or for n bytes. */
s32 func_80118FA4(u8 *a, u8 *b, s32 n) {
    s32 i;

    for (i = 0; i < n; i++) {
        if (a[i] != b[i]) {
            return 1;
        }
        if (a[i] == 0) {
            return 0;
        }
    }
    return 0;
}

/* Copies the three name bytes at D_801E6700 into D_801FA9A8 and into the
 * current save slot, then func_801335A8(0) and level 0x2E. __inline and not
 * static: the ROM has this body out of line here and again inside
 * func_8011A99C, and -O2 does not inline on its own. */
__inline void func_80118FE4(void) {
    func_8010EBE8();
    func_80155A44("actstng");
    func_8011F9F4();
    D_801EAA44[D_801EAB24].unk00 = D_801FA9A8[0] = D_801E6700[0];
    D_801EAA44[D_801EAB24].unk01 = D_801FA9A8[1] = D_801E6700[1];
    D_801EAA44[D_801EAB24].unk02 = D_801FA9A8[2] = D_801E6700[2];
    func_801335A8(0);
    func_8011FF40(0x2E);
}

/* The two-choice screen func_80118D54 sets up, drawn and run every frame:
 * the heading, a line whose alpha D_801E672C rises while choice 0 is
 * selected and falls otherwise, and the two choices, the selected one at
 * full size and pulsing; the two banners sway. Input 5 backs out; input 4
 * clears the current save slot and sets its unk11 to the choice.
 *
 * `buf` is never used. The frame says it was declared: 0x30..0x38($sp), the
 * eight bytes between the outgoing arguments and the saved registers, belong
 * to nothing else, and func_801198D0 in this file keeps its text buffer
 * in the same place (0x30($sp)). It is not a dead spill slot
 * of reload's, the other thing that pads a frame: $s6, $s7 and $fp are free
 * here, so nothing was spilled. Its size is not recoverable beyond "eight
 * bytes or fewer".
 *
 * The switch is on a signed value and has a third case: the ROM tests
 * `cur == 1`, then `cur < 2` (slti) to leave, then `cur != 0`. That is the
 * decision tree of three labels with 1 in the middle -- two labels give
 * `beq 0 / beq 1` with no range test -- and the `bnez` behind the range test
 * is only needed when the index can be negative. The third label does
 * nothing; any value above 1 compiles to the same bytes, so the 2 is not
 * recovered, only that a label was there. */
s32 func_801190BC(MenuInput *arg0, State *arg1) {
    char buf[2];

    func_80145680(1);
    func_801469E4(260, D_801F60A0[0] / 4.0f + 227.0f, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 1, D_801EAE70[D_801E7530[0].unk56], 1);
    func_801469E4(D_801F60A0[0] + 160.0f, 190, 0xFF, 0xFF, 0xFF, D_801E672C, 1.0f, 1.0f, 1, D_801EAEA0[D_801E7530[0].unk56], 1);
    if (arg1->cur == 0) {
        D_801E672C = MIN(D_801E672C + 30, 255);
    } else {
        D_801E672C = MAX(D_801E672C - 30, 0);
    }
    func_80145680(0);
    func_801469E4(160, 30.0f - D_801F60A0[0], 0xFF, 0xFF, 55, 0xFF, 0.8f, 0.8f, 1, D_801EADE0[D_801E7530[0].unk56], 1);
    func_801469E4(D_801F60A0[1] + 160.0f, 100, 0xFF, 0xFF, 0xFF,
                  (arg1->cur == 0) ? sinf(D_801E58A0 * 0.65) * 90.0f + 128.0f + 38.0f : 0xFF,
                  (arg1->cur != 0) ? 0.8f : 1.0f, (arg1->cur != 0) ? 0.8f : 1.0f, 1,
                  D_801EADB0[D_801E7530[0].unk56], 1);
    func_801469E4(160.0f - D_801F60A0[0], 139, 0xFF, 0xFF, 0xFF,
                  (arg1->cur == 1) ? sinf(D_801E58A0 * 0.65) * 90.0f + 128.0f + 38.0f : 0xFF,
                  (arg1->cur != 1) ? 0.8f : 1.0f, (arg1->cur != 1) ? 0.8f : 1.0f, 1,
                  D_801EADBC[D_801E7530[0].unk56], 1);
    if (D_801E64C8 != 0) {
        func_801100B8(arg0, arg1);
    }
    D_80269F40[0]->unk78.x = D_801E6614[1];
    D_80269F40[0]->unk78.y = sinf(D_801E58A0 * 0.2) * 0.1 + 3.14;
    D_80269F40[0]->unk78.z = sinf(D_801E58A0 * 0.15) * 0.1;
    D_80269F40[1]->unk78.x = D_801E6614[0];
    D_80269F40[1]->unk78.y = sinf(D_801E58A0 * 0.3) * 0.1 + 3.14;
    D_80269F40[1]->unk78.z = sinf(D_801E58A0 * 0.15) * 0.1;
    if (arg0->code == 0 || arg0->code == 1) {
        D_801E6614[arg1->cur] = 6.28f;
    }
    D_801E6614[0] *= 0.9;
    D_801E6614[1] *= 0.9;
    D_801E6614[2] *= 0.9;
    D_801E6614[3] *= 0.9;
    if (arg0->code == 5) {
        D_801E58A4 = 5;
        D_801E6720 = 0;
        func_8010E400();
        func_8010F1AC(2);
        return 1;
    }
    if (arg0->code == 4) {
        if (D_801E64C0 == 1 && D_801E64C8 == 0) {
            return 0;
        }
        switch ((s32)arg1->cur) {
        case 0:
            func_8013FBC0(&D_801EAA44[D_801EAB24], 0x1C);
            D_801EAA44[D_801EAB24].unk11 = 0;
            D_801E6720 = 1;
            D_801E5894 = 1;
            break;
        case 1:
            func_8013FBC0(&D_801EAA44[D_801EAB24], 0x1C);
            D_801EAA44[D_801EAB24].unk11 = 1;
            D_801E6720 = 1;
            D_801E5894 = 1;
            break;
        case 2:
            break;
        }
        func_8010F1AC(2);
        func_8010E400();
        return 1;
    }
    func_8010F520(2);
    return 0;
}

/* The name entry screen, drawn and run every frame: the heading (unless the
 * save slot is in state 2), the two swaying boxes fading in, the grid of
 * D_801E6708 rows by D_801F7D34 characters out of D_801E66C0 with the one
 * under the cursor half as large again, the name so far, and a prompt. The
 * stick moves the cursor (D_801E6704, skipping '@' cells, with a seven-frame
 * repeat delay in D_801E671C); one button deletes; the other takes the
 * cell: '$' deletes, 0xA3 ends, anything else is appended, and the third
 * character moves the cursor to the last cell.
 *
 * What the ROM decided:
 *  - `buf` is a 20-byte array initialised from "M" inside the loop body: the
 *    ROM copies the literal's two bytes and clears the other 0x12 with
 *    memset (func_8012C2B0) on every pass, 0x80119C84..0x80119CA8.
 *  - the '@' cell is `memcpy(buf, " ", strlen(" "))` like the other three:
 *    the ROM loads the byte out of the literal " " (lbu at 0x80119D70)
 *    where an assignment of ' ' would be an immediate.
 *  - the second '@' skip of each direction stands BEHIND the if/else, not in
 *    its else-arm: the first arm's loop falls into it (j at 0x8011A1E8).
 *  - the append stores the terminator at strlen + 1, AFTER the character
 *    has made the string one longer (0x8011A618..0x8011A628): with two
 *    characters in, the third's terminator lands on D_801E6704's first
 *    byte, which the next statement rewrites.
 *  - the grid's cell positions go to float as UNSIGNED (cvt.d.w, a 2^32
 *    correction, cvt.s.d), and the row and column tests are sltu.
 *    D_801E6718 is u32 by its own conversion at 0x80119F54. For the rest
 *    the ROM asks only that one side be unsigned -- the six words from
 *    D_801E6704 or the loop counters; the globals are a CHOICE.
 *  - abs() and not a written-out test: bltzl / negu in place
 *    (0x8011A0FC) is the built-in's single insn. */
s32 func_801198D0(MenuInput *arg0, State *arg1) {
    s32 n;
    s32 i;
    s32 j;
    s32 k;
    f32 scale;

    func_8010F520(2);
    func_80145680(1);
    n = 0;
    if (D_801EAA44[D_801EAB24].unk11 != 2) {
        func_801469E4(260, D_801F60A0[0] / 4.0f + 227.0f, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 1, D_801EAE70[D_801E7530[0].unk56], 1);
    }
    func_80145680(0);
    func_8012643C();
    D_80269F40[0]->unk34.x = 0.0f;
    D_80269F40[1]->unk34.x = 0.0f;
    D_80269F40[0]->unk34.y = -38.0f;
    D_80269F40[1]->unk34.y = -38.0f;
    D_80269F40[0]->unk78.x = 0.0f;
    D_80269F40[1]->unk78.x = 0.0f;
    D_80269F40[0]->unk78.y = 0.0f;
    D_80269F40[1]->unk78.y = 0.0f;
    D_80269F40[0]->unk78.z = sinf(D_801E58A0 / 7.0f) * 0.05 + 3.14;
    D_80269F40[1]->unk78.z = sinf(D_801E58A0 / 7.0f) * 0.05 + 3.14;
    D_80269F40[0]->unk26 = (D_801F6128[4] < 2)
        ? (((111.0f - D_801F60A0[0]) * 255.0f / 110.0f > 255.0f)
            ? 0xFF
            : (((110.0f - D_801F60A0[0]) * 255.0f / 110.0f < 0) ? 0 : (110.0f - D_801F60A0[0]) * 255.0f / 110.0f))
        : 0xFF;
    D_80269F40[1]->unk26 = (D_801F6128[4] < 2)
        ? (((111.0f - D_801F60A0[0]) * 255.0f / 110.0f > 255.0f)
            ? 0x7F
            : (((110.0f - D_801F60A0[0]) * 255.0f / 110.0f < 0) ? 0 : (110.0f - D_801F60A0[0]) * 255.0f / 110.0f / 2.0f))
        : 0x7F;
    for (k = 0; k < D_801EC860; k++) {
        func_8015C350(&D_80269F40[k]->unk9C, &D_80269F40[k]->unk78.x);
    }
    for (i = 0; i < D_801E6708; i++) {
        for (j = 0; j < D_801F7D34; j++) {
            char buf[20] = "M";

            buf[0] = D_801E66C0[n];
            scale = 0.8f;
            switch (D_801E66C0[n]) {
            case '$':
                memcpy(buf, D_801E66F4, strlen(D_801E66F4));
                break;
            case 0xA3:
                memcpy(buf, D_801E66FC, strlen(D_801E66FC));
                break;
            case ' ':
                memcpy(buf, D_801E66F8, strlen(D_801E66F8));
                break;
            case '@':
                memcpy(buf, " ", strlen(" "));
                break;
            }
            if (n == D_801E6704) {
                scale *= 1.5;
            }
            if (i & 1) {
                func_801469E4((D_801E670C + j * 20) - D_801F60A0[1], D_801E6710 + i * 20, 0xFF, 0xFF, 0xFF, 0xFF, scale, scale, 1, buf, 1);
            } else {
                func_801469E4((D_801E670C + j * 20) + D_801F60A0[1], D_801E6710 + i * 20, 0xFF, 0xFF, 0xFF, 0xFF, scale, scale, 1, buf, 1);
            }
            if (n == D_801E6704) {
                D_801F9208.unk0C -= (D_801F9208.unk0C - (D_801E670C + j * 20 - 10)) / 4.0f;
                D_801F9208.unk10 -= (D_801F9208.unk10 - (D_801E6710 + i * 20 - 10)) / 4.0f;
            }
            n++;
        }
    }
    func_801469E4(D_801E6714, D_801E6718 + D_801F60A0[0], 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 1, D_801E6700, 0);
    if (D_801EAA44[D_801EAB24].unk11 == 2) {
        func_801469E4(160, 30.0f - D_801F60A0[1] / 2.0f, 0xFF, 0xFF, 55, 0xFF, 0.8f, 0.8f, 1, D_801EAD98[D_801E7530[0].unk56], 1);
    } else {
        func_801469E4(160, 30.0f - D_801F60A0[1] / 2.0f, 0xFF, 0xFF, 55, 0xFF, 0.8f, 0.8f, 1, D_801EAD44[D_801E7530[0].unk56], 1);
    }
    if (abs(D_801FAA90[D_80202218].stickX) > 20 && D_801E671C == 0) {
        func_801793DC(0xD4, 100, 0x80, 0x80);
        if (D_801FAA90[D_80202218].stickX > 0) {
            if (D_801E6704 % D_801F7D34 == D_801F7D34 - 1) {
                D_801E6704 -= 9;
            } else {
                D_801E6704++;
            }
            while (D_801E66C0[D_801E6704] == '@') {
                D_801E6704++;
            }
        } else {
            if (D_801E6704 % D_801F7D34 == 0) {
                D_801E6704 += 9;
            } else {
                D_801E6704--;
            }
        }
        while (D_801E66C0[D_801E6704] == '@') {
            D_801E6704--;
        }
        D_801E671C = 7;
    }
    if (abs(D_801FAA90[D_80202218].stickY) > 20 && D_801E671C == 0) {
        func_801793DC(0xD4, 100, 0x80, 0x80);
        if (D_801FAA90[D_80202218].stickY > 0) {
            if (D_801E6704 >= D_801F7D34) {
                D_801E6704 -= D_801F7D34;
            } else {
                D_801E6704 += 40;
            }
            while (D_801E66C0[D_801E6704] == '@') {
                D_801E6704 -= D_801F7D34;
            }
        } else {
            if (D_801E6704 >= strlen(D_801E66C0) - D_801F7D34) {
                D_801E6704 -= 40;
            } else {
                D_801E6704 += D_801F7D34;
            }
        }
        while (D_801E66C0[D_801E6704] == '@') {
            D_801E6704++;
        }
        D_801E671C = 7;
    }
    if ((D_801E64C8 != 0 || D_801E64C0 != 1) && D_801E5898 != 0) {
        if (D_801FAA90[D_80202218].unk036[2] != 0 && strlen(D_801E6700) != 0) {
            D_801E6700[strlen(D_801E6700) - 1] = 0;
            func_801793DC(0xD9, 100, 0x80, 0x80);
        }
    }
    if (D_801E5898 != 0 && D_801FAA90[D_80202218].unk036[0] != 0 && D_801E6724 == 0) {
        func_801793DC(0xD8, 100, 0x80, 0x80);
        if (D_801E66C0[D_801E6704] == '$') {
            if (strlen(D_801E6700) != 0) {
                D_801E6700[strlen(D_801E6700) - 1] = 0;
            }
        } else if (D_801E66C0[D_801E6704] == 0xA3) {
            func_8010E400();
            D_801E58A4 = 10;
            func_8010F1AC(2);
            D_801E6724 = 1;
            return 1;
        } else {
            if (strlen(D_801E6700) < 3) {
                D_801E6700[strlen(D_801E6700)] = D_801E66C0[D_801E6704];
                D_801E6700[strlen(D_801E6700) + 1] = 0;
                if (strlen(D_801E6700) == 3) {
                    D_801E6704 = strlen(D_801E66C0) - 1;
                }
            } else {
                D_801E6704 = strlen(D_801E66C0) - 1;
            }
        }
    }
    if (D_801E671C != 0) {
        D_801E671C--;
    }
    if (arg0->code == 5) {
        if (D_801E58A4 != 2) {
            func_801793DC(0xD9, 100, 0x80, 0x80);
            D_801E58A4 = 2;
            func_8010E400();
            func_8010F1AC(2);
            return 1;
        }
    }
    return 0;
}

/* On leaving the fade with D_801E64C8 set, a save slot in state 2 writes the
 * name into the current level's best-time record and saves before going on
 * as func_8010E0D8. */
s32 func_8011A6EC(MenuInput *arg0, State *arg1) {
    if (D_801E64C8 == 0) {
        func_8010F23C(2);
        func_801198D0(arg0, arg1);
        func_8010E558();
        return 0;
    }
    func_8010F94C();
    if (D_801EAA44[D_801EAB24].unk11 == 2) {
        D_801E6790[D_801E6910[D_801E7530[0].unk02].unk2C].name[0] = D_801E6700[0];
        D_801E6790[D_801E6910[D_801E7530[0].unk02].unk2C].name[1] = D_801E6700[1];
        D_801E6790[D_801E6910[D_801E7530[0].unk02].unk2C].name[2] = D_801E6700[2];
        func_80132C04();
        func_80132DA8();
        func_8010E0D8(arg0, arg1);
    }
    return 1;
}

/* As func_8010E0D8 (code_8010E0D0.c), clearing D_801EC7A7 first and going
 * on through func_8010FB30. */
s32 func_8011A85C(void) {
    if (D_801E64C8 == 0) {
        func_8010E558();
        return 0;
    }
    D_801EC7A7 = 0;
    func_8012A738(0, 0, 0);
    D_801E7530[0].unk0C = 300;
    D_801E7530[0].unk0E = 300;
    func_80122F9C();
    func_8012C2B0(D_80092030, 0, 0x25800);
    func_8012C2B0(D_800B7830, 0, 0x25800);
    func_8010FB30();
    return 1;
}

/* As func_8010E0D8 (code_8010E0D0.c), into game mode 2. */
s32 func_8011A900(void) {
    if (D_801E64C8 == 0) {
        func_8010E558();
        return 0;
    }
    func_8012A738(0, 0, 0);
    D_801E7530[0].unk0C = 300;
    D_801E7530[0].unk0E = 300;
    func_80122F9C();
    func_8012C2B0(D_80092030, 0, 0x25800);
    func_8012C2B0(D_800B7830, 0, 0x25800);
    func_8010FB80(2);
    return 1;
}

/* With D_801E64C8 set and D_801E6720 set, resets the fade and both frame
 * buffers as func_8011A900 does and then calls func_80118FE4 (inlined). */
s32 func_8011A99C(MenuInput *arg0, State *arg1) {
    if (D_801E64C8 == 0) {
        func_801190BC(arg0, arg1);
        func_8010F23C(2);
        if (D_801E6720 != 0) {
            D_801E5894 = 1;
        }
        return 0;
    }
    func_8010F94C();
    if (D_801E6720 != 0) {
        func_8012A738(0, 0, 0);
        D_801E7530[0].unk0C = 300;
        D_801E7530[0].unk0E = 300;
        func_80122F9C();
        func_8012C2B0(D_80092030, 0, 0x25800);
        func_8012C2B0(D_800B7830, 0, 0x25800);
        func_80118FE4();
    }
    return 1;
}
