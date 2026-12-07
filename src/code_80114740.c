/*
 * vram 0x80114740-0x80117020 (0x28E0 bytes, 10 functions), -O2.
 *
 * Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
 * had no translation unit at all; nothing here is decompiled yet, so the
 * value of the file is the boundary. Method and oracles:
 * notes/MAIN_CARVE.md.
 *
 * rodata run 5: 0x80100600-0x80100840. First literal 0x80100624 (= pair +
 * 0x24), last one referenced from this text range 0x80100834. Nothing
 * outside 0x80114740-0x80117020 references into the run, and no function in
 * this object references outside it. Claimed in glover.yaml as
 * [0x80100600, 0x80100838): the pair is the `#ident` lines below, and the
 * non-zero debris from 0x80100838 to the next pair is an asm subsegment.
 *
 * LOWER boundary 0x80114740 -- FILL, the "ength.__" words described as code_80112830.c's upper seam.
 *
 * UPPER boundary 0x80117020 -- FILL. jr $ra at 0x80117010, delay slot 0x80117014, then two words at
 * 0x80117018 reading "cspbrk._" -- _tcscspn / _tcspbrk.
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

/* 8-byte records holding two text pointers; a record whose second string
 * starts with three spaces ends the table. */
typedef struct Unk801EAF00 {
    /* 0x00 */ u8 *unk00;
    /* 0x04 */ u8 *unk04;
} Unk801EAF00;

/* A level's best-time record, as src/code_8011C7F0.c recovered it. */
typedef struct LevelBest {
    /* 0x00 */ s16  score;
    /* 0x02 */ char name[4];
} LevelBest; /* 0x06 */

extern LevelBest   D_801E6790[];
/* The five rank labels, one pointer per language. */
extern char       *D_801EABF0[][3];
extern s32         D_801E5898;
extern s32         D_801E58A4;
extern s32         D_801E64C0;
extern f32         D_801E6638;
extern f32         D_801E663C;
extern s32         D_801E6644;
extern s32         D_801E6648;
extern s32         D_801E6690;
extern s32         D_801E6694;
extern f32         D_801E6698;
extern s32         D_801E669C;
extern s32         D_801F6C90;
extern s32         D_801F6C94;
extern s32         D_801F6CA4;
extern s32         D_801F6CA8;
extern s32         D_801F6CAC;
extern s32         D_801F6CC0;
extern s32         D_801F6CC4;
extern s32         D_801F6DB0;
extern s32         D_801E64C8;
extern s32         D_801E6680;
extern s32         D_801E668C;
extern Unk801EAF00 D_801EAF00[];
extern s32         D_801F6528;
extern u8          D_801F652B;
extern s32         D_801F6C9C;
extern s16         D_801F6CA0;
extern s32         D_801F6CB0;
extern f32         D_801F6CB4;
extern f32         D_801F6CB8;
extern ObjB        D_801F6CC8[];
/* The menu cursor sprite. */
extern ObjB        D_801F9208;

extern s32 sprintf(void *buf, void *fmt, ...);
void func_8010E400(void);
void func_8010E558(void);
void func_8010E560(void);
void func_8010F0B8(s32 n);
void func_8010F23C(s32 n);
void func_8011FF08(ObjB *node);
void func_80115CE4(s32 arg0, s32 arg1);
void func_8012519C(void);
s32  func_801100B8(s32 *input, State *state);
void func_80146CC8(u8 *str);
void func_8014A50C(ObjB *o, char *name, s32 x, s32 y, s32 depth, s32 arg5);
void *func_801469E4(s16 x, s16 y, u8 r, u8 g, u8 b, u8 a, f32 sx, f32 sy, u8 state, void *text, u8 centered);

void func_80114740(void) {
    D_801F6CB0 = 1;
    D_801F6C9C = 0;
    D_801F6CA0 = 0;
    D_801F6CB4 = -300.0f;
    D_801F6CB8 = 300.0f;
}

#define ABS(x) ((x) > 0 ? (x) : -(x))

/* Draws the story text one page at a time: record D_801F6CA0's second string
 * slides across the middle of the screen (x offset D_801F6CB4) while record
 * D_801F6CB0's first string rises underneath it (y offset D_801F6CB8), each
 * fading with its distance from rest. D_801F6C9C counts the frames a page
 * has been at rest; after 50 both lines move on, and once the line is 500
 * off screen the next record is taken.
 *
 * The two eased steps and the two alphas are each one expression per
 * variable: the ROM stores each eased value once behind the merge, and
 * computes 255 - |x| as `255 - x` in one arm and `x + 255` in the other,
 * which is the subtraction distributed over ABS's two arms. */
void func_80114784(void) {
    s32 alpha;
    s32 alpha2;

    if (D_801F6CB4 > 500.0f) {
        D_801F6C9C = 0;
        D_801F6CB0++;
        D_801F6CB4 = -300.0f;
        D_801F6CB8 = 300.0f;
        if (D_801EAF00[D_801F6CB0].unk00[0] == 0) {
            D_801F6CA0 = D_801F6CB0;
            if (D_801EAF00[D_801F6CB0].unk04[0] != 0) {
                D_801F6CB0++;
            }
        }
    }
    if (D_801F6CB4 < -1.0f) {
        D_801F6CB8 += D_801F6CB4 / 3.0f;
        D_801F6CB4 -= D_801F6CB4 / 3.0f;
        if (D_801F6CB4 > -1.0f) {
            D_801F6CB4 = 0;
        }
    } else {
        D_801F6C9C++;
        if (D_801F6C9C > 50) {
            D_801F6CB8 += (D_801F6CB4 / 2.0f < 1.0f) ? 1.0f : D_801F6CB4 / 3.0f;
            D_801F6CB4 += (D_801F6CB4 / 2.0f < 1.0f) ? 1.0f : D_801F6CB4 / 3.0f;
        }
    }
    alpha = (255.0f - ABS(D_801F6CB4) < 0) ? 0 : 255.0f - ABS(D_801F6CB4);
    alpha2 = (255.0f - ABS(D_801F6CB4 * 2) < 0) ? 0 : 255.0f - ABS(D_801F6CB4 * 2);
    func_80145680(1);
    if ((D_801F6CA0 == D_801F6CB0 - 1 && D_801F6C9C < 51) || (D_801EAF00[D_801F6CB0 + 1].unk00[0] == 0 && D_801F6C9C > 50)) {
        func_801469E4((s32)D_801F6CB4 + 160, 180, 0xFF, 0xFF, 0, alpha, 1.0f, 1.0f, 1, D_801EAF00[D_801F6CA0].unk04, 1);
    } else {
        func_801469E4(160, 180, 0xFF, 0xFF, 0, 0xFF, 1.0f, 1.0f, 1, D_801EAF00[D_801F6CA0].unk04, 1);
    }
    func_801469E4(160, (s32)D_801F6CB8 / 3 + 200, 0xFF, 0xFF, 0xFF, alpha2, 1.0f, 1.0f, 1, D_801EAF00[D_801F6CB0].unk00, 1);
    func_80145680(0);
}

s32 func_80114C5C(void) {
    D_801E6680 = 0;
    D_801EFC92 = 3;
    D_801ED3BC = 1.0f;
    func_80145680(1);
    D_801E5898 = 1;
    func_8010E560();
    D_801F6528 = 0xFF;
    return 1;
}

s32 func_80114CC0(s32 *arg0, State *arg1) {
    s32 i;
    s32 y;

    D_801F9208.unk0C -= (D_801F9208.unk0C + 32.0f) / 4.0f;
    D_801E6680++;
    for (i = 0; D_801EAF00[i].unk04[0] != ' ' || D_801EAF00[i].unk04[1] != ' ' || D_801EAF00[i].unk04[2] != ' '; i++) {
        y = i * D_801E668C - D_801E6680 + 260;
        if (y > -20 && y < 260) {
            func_801469E4(0x37, y, 0xFF, 0xFF, 0xFF, D_801F652B, 1.0f, 1.0f, 1, D_801EAF00[i].unk00, 0);
            func_801469E4(0x24, y, 0xFF, 0x9B, 0x9B, D_801F652B, 1.0f, 1.0f, 1, D_801EAF00[i].unk04, 0);
        } else if (y < -19 && i > 0 && D_801EAF00[i + 1].unk04[0] == ' ' && D_801EAF00[i + 1].unk04[1] == ' ' && D_801EAF00[i + 1].unk04[2] == ' ') {
            D_801E58A4 = 1;
            func_8010E400();
            return 1;
        }
    }
    func_8012519C();
    func_801100B8(arg0, arg1);
    if (*arg0 == 4 || *arg0 == 5) {
        if (D_801E64C0 != 1 || D_801E64C8 != 0) {
            func_8010E400();
            D_801E58A4 = 3;
            return 1;
        }
    }
    return 0;
}

/* Scrolls the D_801EAF00 records up the screen, D_801E668C pixels apart,
 * drawing each one that is on screen as two lines of text. */
s32 func_80114F64(void) {
    s32 i;
    s32 y;

    D_801E6680++;
    if (D_801E64C8 == 0) {
        func_8010E558();
        for (i = 0; D_801EAF00[i].unk04[0] != ' ' || D_801EAF00[i].unk04[1] != ' ' || D_801EAF00[i].unk04[2] != ' '; i++) {
            y = i * D_801E668C - D_801E6680 + 260;
            if (y > -20 && y < 260) {
                func_801469E4(0x37, y, 0xFF, 0xFF, 0xFF, D_801F652B, 1.0f, 1.0f, 1, D_801EAF00[i].unk00, 0);
                func_801469E4(0x24, y, 0xFF, 0x9B, 0x9B, D_801F652B, 1.0f, 1.0f, 1, D_801EAF00[i].unk04, 0);
            }
        }
        return 0;
    }
    D_801EFC92 = 2;
    D_801ED3BC = 1.0f;
    return 1;
}

s32 func_80115144(s32 arg0, s32 arg1) {
    s32 ret;

    if (D_801E64C8 != 0) {
        func_8011FF08(&D_801F6CC8[0]);
        func_8011FF08(&D_801F6CC8[1]);
        func_8010F94C();
        ret = 1;
    } else {
        func_8010F23C(2);
        func_80115CE4(arg0, arg1);
        func_8010E558();
        ret = 0;
    }
    return ret;
}

s32 func_801151C8(s32 arg0, s32 arg1) {
    D_801F6C90 = 0xFF;
    D_801F6C94 = 0;
    D_801F6CA8 = 0xFF;
    D_801F6CAC = 0;
    D_801F6CC0 = 0;
    D_801F6CC4 = 0xFF;
    D_801F6DB0 = 0;
    D_801E6694 = 0;
    D_801E669C = 0;
    func_8010EEF8("titleboxb.ndo", 0.0f, -48.0f, 400.0f, 0.1f, 0.0f, 3.14f, 1.6f, 3.5f, 1.0f, 0xFF);
    func_8010EEF8("titleboxbf.ndo", 0.0f, -48.0f, 400.0f, 0.1f, 0.0f, 3.14f, 1.6f, 3.5f, 1.0f, 100);
    func_8014A50C(&D_801F6CC8[0], "arrow.bmp", 0xCD, 0xD2, 4, 1);
    func_8014A50C(&D_801F6CC8[1], "arrowrev.bmp", 0x7D, 0xD2, 4, 1);
    D_801F6CC8[1].unk23 = 0;
    D_801E6690 = 0;
    D_801E6644 = -1;
    D_801E6648 = -1;
    D_801E6638 = 1.0f;
    D_801E663C = 1.0f;
    func_8010E560();
    func_8010F0B8(2);
    D_801F6CA4 = 0;
    D_801E6698 = 250.0f;
    func_80115CE4(arg0, arg1);
    return 1;
}

/* Draws one best-times table: the title, then five rows of rank label, name
 * and m:ss time for records first..first+4, the rows sliding in from
 * alternate sides by D_801E6698. Five rows written out, not a loop: the ROM
 * has fifteen separate call sequences.
 *
 * buf's size is recovered only as 49..56 bytes (a BLK local rounds up to
 * 8): with 56 the frame is the ROM's 0xD0, the other 32 bytes of locals
 * being slots reload hands to pseudos that lose out once all nine
 * callee-saved registers are taken. */
void func_8011541C(char *title, s32 first) {
    char buf[56];

    func_801469E4(40.0f - D_801E6698, 60, 0xFF, 0xFF, 0x80, 0xFF, 0.7f, 0.7f, 1, title, 0);
    func_80145680(1);
    sprintf(buf, "%6s", D_801EABF0[0][D_801E7530[0].unk56]);
    func_801469E4(D_801E6698 + 55.0f, 80, 0xFF, 0x9B, 0x9B, 0xFF, 1.0f, 1.0f, 1, buf, 0);
    sprintf(buf, "%3s", D_801E6790[first].name);
    func_801469E4(D_801E6698 + 170.0f, 80, 0xFF, 0x9B, 0x9B, 0xFF, 1.0f, 1.0f, 1, buf, 0);
    sprintf(buf, "%i:%02i", (s16)(D_801E6790[first].score / 60), (s16)(D_801E6790[first].score % 60));
    func_801469E4(D_801E6698 + 235.0f, 80, 0xFF, 0x9B, 0x9B, 0xFF, 1.0f, 1.0f, 1, buf, 0);
    sprintf(buf, "%6s", D_801EABF0[1][D_801E7530[0].unk56]);
    func_801469E4(55.0f - D_801E6698, 100, 0xFF, 0x9B, 0x9B, 0xFF, 1.0f, 1.0f, 1, buf, 0);
    sprintf(buf, "%3s", D_801E6790[first + 1].name);
    func_801469E4(170.0f - D_801E6698, 100, 0xFF, 0x9B, 0x9B, 0xFF, 1.0f, 1.0f, 1, buf, 0);
    sprintf(buf, "%i:%02i", (s16)(D_801E6790[first + 1].score / 60), (s16)(D_801E6790[first + 1].score % 60));
    func_801469E4(235.0f - D_801E6698, 100, 0xFF, 0x9B, 0x9B, 0xFF, 1.0f, 1.0f, 1, buf, 0);
    sprintf(buf, "%6s", D_801EABF0[2][D_801E7530[0].unk56]);
    func_801469E4(D_801E6698 + 55.0f, 120, 0xFF, 0x9B, 0x9B, 0xFF, 1.0f, 1.0f, 1, buf, 0);
    sprintf(buf, "%3s", D_801E6790[first + 2].name);
    func_801469E4(D_801E6698 + 170.0f, 120, 0xFF, 0x9B, 0x9B, 0xFF, 1.0f, 1.0f, 1, buf, 0);
    sprintf(buf, "%i:%02i", (s16)(D_801E6790[first + 2].score / 60), (s16)(D_801E6790[first + 2].score % 60));
    func_801469E4(D_801E6698 + 235.0f, 120, 0xFF, 0x9B, 0x9B, 0xFF, 1.0f, 1.0f, 1, buf, 0);
    sprintf(buf, "%6s", D_801EABF0[3][D_801E7530[0].unk56]);
    func_801469E4(55.0f - D_801E6698, 140, 0xFF, 0x9B, 0x9B, 0xFF, 1.0f, 1.0f, 1, buf, 0);
    sprintf(buf, "%3s", D_801E6790[first + 3].name);
    func_801469E4(170.0f - D_801E6698, 140, 0xFF, 0x9B, 0x9B, 0xFF, 1.0f, 1.0f, 1, buf, 0);
    sprintf(buf, "%i:%02i", (s16)(D_801E6790[first + 3].score / 60), (s16)(D_801E6790[first + 3].score % 60));
    func_801469E4(235.0f - D_801E6698, 140, 0xFF, 0x9B, 0x9B, 0xFF, 1.0f, 1.0f, 1, buf, 0);
    sprintf(buf, "%6s", D_801EABF0[4][D_801E7530[0].unk56]);
    func_801469E4(D_801E6698 + 55.0f, 160, 0xFF, 0x9B, 0x9B, 0xFF, 1.0f, 1.0f, 1, buf, 0);
    sprintf(buf, "%3s", D_801E6790[first + 4].name);
    func_801469E4(D_801E6698 + 170.0f, 160, 0xFF, 0x9B, 0x9B, 0xFF, 1.0f, 1.0f, 1, buf, 0);
    sprintf(buf, "%i:%02i", (s16)(D_801E6790[first + 4].score / 60), (s16)(D_801E6790[first + 4].score % 60));
    func_801469E4(D_801E6698 + 235.0f, 160, 0xFF, 0x9B, 0x9B, 0xFF, 1.0f, 1.0f, 1, buf, 0);
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80114740/func_80115CE4.s")

/* Converts both strings of every D_801EAF00 record to the large font's glyph
 * encoding. */
void func_80116F4C(void) {
    s16 i;

    for (i = 0; D_801EAF00[i].unk04[0] != ' ' || D_801EAF00[i].unk04[1] != ' ' || D_801EAF00[i].unk04[2] != ' '; i++) {
        func_80146CC8(D_801EAF00[i].unk00);
        func_80146CC8(D_801EAF00[i].unk04);
    }
}
