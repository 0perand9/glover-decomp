/*
 * vram 0x80114740-0x80117020 (0x28E0 bytes, 10 functions), -O2.
 *
 * Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
 * had no translation unit at all. All ten functions are C. Method and oracles:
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
#include "string.h"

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
    /* 0x00 */ s32 (*funcs[7])(MenuInput *, struct State *);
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
/* The six-entry high-score table, src/code_8011C7F0.c's record. */
typedef struct HiScore {
    /* 0x00 */ s32  score;
    /* 0x04 */ char name[4];
} HiScore; /* 0x08 */

extern HiScore     D_801EA9E4[];
/* The six best-times headings and the two page titles, one pointer per
 * language. */
extern char       *D_801EABA8[][3];
extern char       *D_801EAD80[];
extern char       *D_801EAD8C[];
extern char       *D_801EAE70[];
extern f32         D_801E58A0;
extern f32         D_801E6630;
extern f32         D_801E6634;
extern s32         D_801E6640;
extern s32         D_801E66A0;
extern f32         D_801F60A0[];
extern s32         D_801F6128[];
extern f32         D_801F6CBC;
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
extern f32         D_801E6694;
extern f32         D_801E6698;
extern f32         D_801E669C;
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
s32  func_80115CE4(MenuInput *arg0, State *arg1);
void func_8010F1AC(s32 n);
void func_8010F520(s32 n);
void func_8011541C(char *title, s32 first);
f32  sinf(f32 x);
s32  abs(s32 x);
void func_8012519C(void);
s32  func_801100B8(MenuInput *input, State *state);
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

s32 func_80114CC0(MenuInput *arg0, State *arg1) {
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
    if (arg0->code == 4 || arg0->code == 5) {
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

s32 func_80115144(MenuInput *arg0, State *arg1) {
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

s32 func_801151C8(MenuInput *arg0, State *arg1) {
    D_801F6C90 = 0xFF;
    D_801F6C94 = 0;
    D_801F6CA8 = 0xFF;
    D_801F6CAC = 0;
    D_801F6CC0 = 0;
    D_801F6CC4 = 0xFF;
    D_801F6DB0 = 0;
    D_801E6694 = 0.0f;
    D_801E669C = 0.0f;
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

/* The records screen, drawn and run every frame: the heading, the two boxes
 * fading in and breathing with D_801E6638, the two arrows, and the page
 * D_801E6644 -- -1 the high-score table, 0..5 a level's five best times
 * (func_8011541C). The stick turns the page: the old page drops away under
 * D_801E669C until it has gone 250 down, the new one (D_801E6648) bounces
 * in. With D_801E6640 set the screen is asking whether to reset the page
 * shown: input 4 copies the defaults over it, 4 or 5 ends the question.
 *
 * What the ROM decided:
 *  - the two tables are reset with memcpy between TYPED arrays: an inline
 *    word loop for the high scores (0x80116AC0) and lwl/lwr words with an
 *    `lh` tail for a level's five times (0x80116B08..0x80116B7C). cc1
 *    takes memcpy's alignment from the declarations and from nothing else
 *    (a cast leaves it at the bytes' 1; measured), so D_801EAA14 and
 *    D_801E6850 are records in include/variables.h.
 *  - the arrows' frames: the first arrow's eased size is updated BEFORE its
 *    position is set, and the second's after. cse bases every address of
 *    one object on the first it meets in the block, and the ROM holds
 *    &D_801F6CC8[0].unk1C in a register (0x80116520) but reaches
 *    D_801F6CC8[1]'s by absolute address. `D_801E669C -= 1.0f` stands
 *    between them: of the thirty orders that keep those two facts, only
 *    this one gives the ROM's three float registers ($f14, $f12, $f10).
 *  - `D_801E669C = -(D_801E669C * 0.2)` is ahead of `D_801E6694 += 1.0f`:
 *    the ROM converts the old speed to double before it loads the bounce
 *    count (0x80116424, 0x8011642C).
 *  - the leave test is `if (D_801E64C0 == 1 && D_801E64C8 == 0) return 0;`
 *    inside `arg0->code == 5`, as func_801190BC has it: written as one
 *    condition around the body, cse carries the compared 1 across the two
 *    calls in a saved register and stores it to D_801F6CA4; the ROM loads a
 *    fresh one (0x80116EE4).
 *  - the high-score loop has a counter of its own (`j`, $s4): sharing `i`
 *    with the two actor loops ($s0) trades their registers.
 *  - buf is recovered as 57..64 bytes (a BLK local rounds up to 8; the
 *    frame's other 16 bytes of locals are reload's). */
s32 func_80115CE4(MenuInput *arg0, State *arg1) {
    char buf[64];
    s32 i;
    s32 j;

    func_80145680(1);
    func_801469E4(260, D_801F60A0[0] / 4.0f + 227.0f, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 1, D_801EAE70[D_801E7530[0].unk56], 1);
    func_80145680(0);
    D_801F6CC8[0].unk18 = 0x400;
    D_801F6CC8[0].unk1C = 0x400;
    D_801F6CC8[1].unk18 = 0x400;
    D_801F6CC8[1].unk1C = 0x400;
    if (D_801E6644 == -1) {
        D_801F6CC0 = 0;
    } else {
        D_801F6CC0 = 0xFF;
    }
    if (D_801E6644 == 5) {
        D_801F6CC4 = 0;
    } else {
        D_801F6CC4 = 0xFF;
    }
    D_801F6CBC = (D_801F6128[4] < 2)
        ? (((111.0f - D_801F60A0[0]) * 255.0f / 110.0f > 255.0f)
            ? 255.0f
            : (((110.0f - D_801F60A0[0]) * 255.0f / 110.0f < 0) ? 0 : (110.0f - D_801F60A0[0]) * 255.0f / 110.0f))
        : 255.0f;
    if (D_801E6640 != 0) {
        D_801F6CC0 = 0;
        D_801F6CC4 = 0;
        D_801F6CBC = 0.0f;
    }
    D_801F6DB0++;
    D_801E6630 = 1024.0f;
    D_801E6634 = 1024.0f;
    D_801F6CC8[1].unk23 -= (D_801F6CC8[1].unk23 - D_801F6CC0) / 6;
    D_801F6CC8[0].unk23 -= (D_801F6CC8[0].unk23 - D_801F6CC4) / 6;
    func_8010F520(2);
    D_80269F40[0]->unk34.x = 0.0f;
    D_80269F40[1]->unk34.x = 0.0f;
    D_80269F40[0]->unk34.y = -48.0f;
    D_80269F40[1]->unk34.y = -48.0f;
    D_80269F40[0]->unk78.y = 0.0f;
    D_80269F40[1]->unk78.y = 0.0f;
    D_80269F40[0]->unk78.x = 0.0f;
    D_80269F40[1]->unk78.x = 0.0f;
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
    for (i = 0; i < D_801EC860; i++) {
        func_8015C350(&D_80269F40[i]->unk9C, &D_80269F40[i]->unk78.x);
    }
    D_801E6638 += (D_801E663C - D_801E6638) / 3.0f;
    D_80269F40[0]->unkBC.y = D_801E6638 * 3.5;
    D_80269F40[0]->unkBC.x = D_801E6638 * 1.6;
    D_80269F40[1]->unkBC.y = D_801E6638 * 3.5;
    D_80269F40[1]->unkBC.x = D_801E6638 * 1.6;
    if (D_801E5898 != 0 && D_801E6640 == 0) {
        if (abs(D_801FAA90[D_80202218].stickX) > 20) {
            if (D_801FAA90[D_80202218].stickX > 0) {
                if (D_801E6644 < 5) {
                    D_801F9208.unk0C = 210.0f;
                    D_801E6630 = 600.0f;
                    if (D_801E66A0 == 0) {
                        D_801E6648 = D_801E6644 + 1;
                        D_801E663C = 1.2f;
                        func_801793DC(0xD4, 100, 0x80, 0x80);
                        D_801E66A0 = 40;
                        D_801E6694 = 0.0f;
                        D_801E6690 = 0;
                        D_801E669C = 53.0f;
                    }
                }
            } else if (D_801E6644 >= 0) {
                D_801F9208.unk0C = 110.0f;
                D_801E6634 = 600.0f;
                if (D_801E66A0 == 0) {
                    D_801E6648 = D_801E6644 - 1;
                    D_801E663C = 1.2f;
                    func_801793DC(0xD4, 100, 0x80, 0x80);
                    D_801E66A0 = 40;
                    D_801E6694 = 0.0f;
                    D_801E6690 = 0;
                    D_801E669C = 53.0f;
                }
            }
        }
    }
    if (D_801E6638 > 1.14) {
        D_801E663C = 1.0f;
    }
    D_801E6698 += D_801E669C;
    if (D_801E6698 < 0.0f) {
        D_801E669C = -(D_801E669C * 0.2);
        D_801E6694 += 1.0f;
    }
    if (D_801E6694 > 2.0f) {
        D_801E669C = 0.0f;
        D_801E6698 = 0.0f;
    }
    if (D_801F6CA4 == 0 && D_801E6698 > 250.0f) {
        D_801E6644 = D_801E6648;
        D_801E669C = -(D_801E669C * 0.4);
    }
    if (D_801E6698 < 0.0f) {
        D_801E6698 = 0.0f;
    }
    D_801F6CC8[0].unk1C -= (D_801F6CC8[0].unk1C - D_801E6630) / 3.0f;
    D_801F6CC8[0].unk18 = D_801F6CC8[0].unk1C;
    D_801E669C -= 1.0f;
    D_801F6CC8[0].unk0C = D_801F60A0[0] + 205.0f;
    D_801F6CC8[1].unk0C = 125.0f - D_801F60A0[0];
    D_801F6CC8[1].unk1C -= (D_801F6CC8[1].unk1C - D_801E6634) / 3.0f;
    D_801F6CC8[1].unk18 = D_801F6CC8[1].unk1C;
    if (D_801E6690 < 255) {
        D_801E6690 += (255 - D_801E6690) / 3;
    }
    if (D_801E6690 > 255) {
        D_801E6690 = 255;
    }
    if (D_801E66A0 != 0) {
        D_801E66A0--;
    }
    for (i = 0; i < D_801EC860; i++) {
        func_8015C350(&D_80269F40[i]->unk9C, &D_80269F40[i]->unk78.x);
    }
    func_80145680(0);
    if (D_801E6644 == -1) {
        D_801F6CA8 = 0xFF;
        D_801F6CAC = 0;
    } else {
        D_801F6CAC = 0xFF;
        D_801F6CA8 = 0;
    }
    D_801F6C90 -= (D_801F6C90 - D_801F6CA8) / 5;
    D_801F6C94 -= (D_801F6C94 - D_801F6CAC) / 5;
    func_801469E4(160, 30.0f - D_801F60A0[0] / 4.0f, 0xFF, 0xFF, 0xFF, D_801F6C90, 1.0f, 1.0f, 1, D_801EAD8C[D_801E7530[0].unk56], 1);
    func_801469E4(160, 30.0f - D_801F60A0[0] / 4.0f, 0xFF, 0xFF, 0xFF, D_801F6C94, 1.0f, 1.0f, 1, D_801EAD80[D_801E7530[0].unk56], 1);
    switch (D_801E6644) {
    case -1:
        func_80145680(1);
        for (j = 0; j < 6; j++) {
            D_801EA9E4[j].name[3] = 0;
            func_801469E4(120.0f - D_801E6698, j * 20 + 80, 0xFF, 0x9B, 0x9B, 0xFF, 1.0f, 1.0f, 1, D_801EA9E4[j].name, 1);
            sprintf(buf, "%lu", D_801EA9E4[j].score);
            func_801469E4(D_801E6698 + 200.0f, j * 20 + 80, 0xFF, 0x9B, 0x9B, 0xFF, 1.0f, 1.0f, 1, buf, 1);
        }
        break;
    case 0:
        func_8011541C(D_801EABA8[0][D_801E7530[0].unk56], 0);
        break;
    case 1:
        func_8011541C(D_801EABA8[1][D_801E7530[0].unk56], 5);
        break;
    case 2:
        func_8011541C(D_801EABA8[2][D_801E7530[0].unk56], 10);
        break;
    case 3:
        func_8011541C(D_801EABA8[3][D_801E7530[0].unk56], 15);
        break;
    case 4:
        func_8011541C(D_801EABA8[4][D_801E7530[0].unk56], 20);
        break;
    case 5:
        func_8011541C(D_801EABA8[5][D_801E7530[0].unk56], 25);
        break;
    }
    func_801100B8(arg0, arg1);
    if (D_801E6640 != 0) {
        D_801F9208.unk0C = 560.0f;
        if (arg0->code == 4) {
            switch (D_801E6644) {
            case -1:
                memcpy(D_801EA9E4, D_801EAA14, 6 * sizeof(HiScore));
                break;
            case 0:
                memcpy(&D_801E6790[0], &D_801E6850[0], 5 * sizeof(LevelBest));
                break;
            case 1:
                memcpy(&D_801E6790[5], &D_801E6850[5], 5 * sizeof(LevelBest));
                break;
            case 2:
                memcpy(&D_801E6790[10], &D_801E6850[10], 5 * sizeof(LevelBest));
                break;
            case 3:
                memcpy(&D_801E6790[15], &D_801E6850[15], 5 * sizeof(LevelBest));
                break;
            case 4:
                memcpy(&D_801E6790[20], &D_801E6850[20], 5 * sizeof(LevelBest));
                break;
            case 5:
                memcpy(&D_801E6790[25], &D_801E6850[25], 5 * sizeof(LevelBest));
                break;
            }
            arg0->code = 6;
            D_801E6640 = 0;
        }
        if (arg0->code == 5) {
            D_801E6640 = 0;
            arg0->code = 6;
        }
    }
    if (arg0->code == 5) {
        if (D_801E64C0 == 1 && D_801E64C8 == 0) {
            return 0;
        }
        func_8010E400();
        D_801E6694 = 0.0f;
        D_801E6690 = 0;
        D_801E669C = 53.0f;
        func_8010F1AC(2);
        D_801F6CA4 = 1;
        D_801E58A4 = 3;
        return 1;
    }
    return 0;
}

/* Converts both strings of every D_801EAF00 record to the large font's glyph
 * encoding. */
void func_80116F4C(void) {
    s16 i;

    for (i = 0; D_801EAF00[i].unk04[0] != ' ' || D_801EAF00[i].unk04[1] != ' ' || D_801EAF00[i].unk04[2] != ' '; i++) {
        func_80146CC8(D_801EAF00[i].unk00);
        func_80146CC8(D_801EAF00[i].unk04);
    }
}
