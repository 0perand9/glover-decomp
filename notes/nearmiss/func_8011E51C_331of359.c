/* func_8011E51C -- src/code_8011C7F0.c, the level-select screen.
 *
 * flat 63/359, LCS 331/359, built 365 instructions against the target's 359.
 * Scored with:
 *   SEGSCORE=1 AS_OPT=-O1 bash tools/try_match.sh \
 *       notes/nearmiss/func_8011E51C_331of359.c func_8011E51C '-O2 -G0'
 * AS_OPT=-O1 is mandatory for this TU (the Makefile pins it); do NOT pass
 * SDK=1, this is game code.
 *
 * WHAT IS WRONG, and it is a single thing. The ROM's frame saves NINE
 * callee-saved GPRs -- $fp among them, at 0x58($sp), with $ra at 0x5C -- and
 * this candidate saves EIGHT ($s0-$s7, $ra at 0x58). So the original holds one
 * more value live across the calls than this source does, and the whole
 * prologue/epilogue plus every later stack offset shifts by four, which is
 * what collapses the flat score to 63 while the LCS stays at 331. The six
 * extra instructions are the same story: one more quantity means one more
 * save/restore pair and a little more address arithmetic.
 *
 * So the remaining work is to find the missing live value, NOT to shuffle
 * statements. Look for something the ROM keeps in a register across the call
 * run that this version recomputes -- MATCHING_GUIDE's note that lengthening a
 * variable's live range can win the register fight is the relevant entry, and
 * `.lreg` will name the nine quantities the ROM must have had against this
 * candidate's eight.
 *
 * DO NOT re-derive the body from scratch; it is structurally right. Note that
 * this file predates two declaration corrections that landed afterwards in
 * src/code_8011C7F0.c and which it does NOT yet use:
 *   - D_801FAA92/D_801FAAC6 are ONE 0x190-byte record array based at
 *     0x801FAA92 (0x801FAAC6 is its +0x34), not two arrays.
 *   - D_8028D8B0 is not a global; it is D_8028D7E8.unkC8.
 *   - D_801E7584 is `u8 []`, D_801E753C is a two-halfword Fade pair, and the
 *     four level bytes at 0x801E7530 are unk00..unk03 of `Sub D_801E7530[]`.
 * The declarations below are the ones this candidate was measured with, kept
 * verbatim so the score reproduces. Reconcile them against the TU before
 * integrating.
 *
 * Recovered by a subagent that was killed by an API error before it could
 * report; preserved here with its body rather than rebuilt, per the contract.
 */

#include "common.h"

typedef struct Fog {
    /* 0x00 */ u8  r;
    /* 0x01 */ u8  g;
    /* 0x02 */ u8  b;
    /* 0x03 */ u8  enable;
    /* 0x04 */ s16 min;
    /* 0x06 */ s16 max;
} Fog;

typedef struct Sub {
    /* 0x00 */ s8  unk00;
    /* 0x01 */ s8  unk01;
    /* 0x02 */ s8  unk02;
    /* 0x03 */ s8  unk03;
    /* 0x04 */ u8  unk04;
    /* 0x05 */ u8  unk05[7];
    /* 0x0C */ s16 unk0C;
    /* 0x0E */ s16 unk0E;
    /* 0x10 */ u8  unk10;
    /* 0x11 */ u8  pad11[3];
    /* 0x14 */ s32 pad14[0x12];
    /* 0x5C */ s16 unk5C;
    /* 0x5E */ s16 unk5E;
} Sub; /* 0x60 */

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
    /* 0x14 */ u8  pad14[4];
    /* 0x18 */ s16 unk18;
    /* 0x1A */ s16 unk1A;
} SaveSlot; /* 0x1C */

typedef struct Pad190 {
    /* 0x000 */ s16 stick;
    /* 0x002 */ u8  pad02[0x32];
    /* 0x034 */ u8  unk34;
    /* 0x035 */ u8  unk35;
    /* 0x036 */ u8  unk36;
    /* 0x037 */ u8  unk37;
    /* 0x038 */ u8  pad38[0x158];
} Pad190; /* 0x190 */

extern Pad190   D_801FAA92[];
extern Sub      D_801E7530[];
extern SaveSlot D_801EAA44[];
extern s16      D_801EAB24;
extern Fog      D_801ED400;
extern s16      D_801E753C;
extern s32      D_801E747C;
extern u8       D_801E7584;
extern s32      D_80201004;
extern s32      D_802004E0;
extern u8       D_801E7598;
extern u8       D_801E7599;
extern s32      D_801E7594;
extern void    *D_8028FAC8;
extern u8       D_801ED3C4[];
extern s32      D_801F7D90[];
extern s16      D_801E7586;
extern u8       D_80202218;
extern u8       D_801EACE0[];
extern u8       D_801E65C0;

void func_80145680(u8 arg0);
void func_8011FD80(void);
void func_8011D88C(s32 arg0);
void func_8014D548(void);
s32  func_801469E4(s32 x, s32 y, s32 r, s32 g, s32 b, s32 a, f32 sx, f32 sy,
                   s32 arg8, void *text, s32 arg10);
void func_80155AE4(char *s);
void func_80155A44(char *s);
void func_80125040(void);
void func_8012643C(void);
void func_80145CEC(s32 arg0);
s32  func_801399EC(s32 arg0);
void func_8014D4D0(void);
s32  func_8014D5E0(void);
void func_8011C810(void);
void func_801C0A2C(s32 arg0, s32 arg1);
s32  func_801C0B00(s32 arg0);
void func_8011CD50(s32 arg0);
void func_8011FB8C(void);
void func_8011F9F4(void);
void func_8011FF40(s32 level);
void func_8013FBC0(void *p, s32 size);
void func_801C066C(s32 arg0, s32 arg1);
void func_80177A14(s32 arg0);
void func_8010E6AC(void);
extern s32 sprintf(void *buf, void *fmt, ...);

void func_8011E51C(void) {
    s32 i;
    s32 line;
    s32 spacing;

    line = 1;
    spacing = 25;
    D_801E753C = 6;
    if (D_801E747C == 0) {
        func_80145680(0);
        D_801E7584 = 0;
        D_80201004 = 0;
        D_802004E0 = 0;
        D_801E7598 = 0;
        D_801E7599 = 0;
        func_8013FBC0(D_801E7530, 0x60);
        func_80155A44("levelselect");
        func_8014D548();
        func_80155AE4("SELECT LEVEL");
        D_8028FAC8 = D_801ED3C4;
        func_8011D88C(7);
        D_801ED400.enable = 0;
        for (i = 13; i >= 0; i--) {
            D_801F7D90[i] = 0;
        }
        D_801F7D90[13] = func_801469E4(0xA0, line * spacing, 0xFF, 0xFF, 0xFF,
                                       0xFF, 0.8f, 0.8f, 0, D_801EACE0, 1);
        D_801E7594 = 999;
    }
    if (D_802004E0 >= 26) {
        func_80155AE4("levelseect");
    }
    func_80125040();
    func_8012643C();
    if (D_801E7594 != D_801E7598) {
        D_801E7594 = D_801E7598;
        for (i = 0; i < 11; i++) {
            func_80145CEC(D_801F7D90[i]);
        }
    }
    D_801E747C = D_801E747C + 1;
    if (D_801E7599 == 0) {
        if (func_801399EC(D_80202218) != 0) {
            func_8014D4D0();
            D_801E7599 = 200;
        }
    }
    if (D_801FAA92[D_80202218].stick >= 51) {
        if (D_801E7599 == 0) {
            if (D_801E7598 != 0) {
                D_801E7598 = D_801E7598 - 1;
                D_801E7599 = 10;
            }
        }
    } else if (D_801FAA92[D_80202218].stick < -50) {
        if (D_801E7599 == 0) {
            if (D_801E7598 < 2) {
                D_801E7598 = D_801E7598 + 1;
                D_801E7599 = 10;
            }
        }
    } else {
        D_801E7599 = 0;
    }
    if (D_801E7599 != 0) {
        D_801E7599 = D_801E7599 - 1;
    }
    if (func_8014D5E0() != 0) {
        D_801E7599 = 0;
        D_801E747C = 0;
        for (i = 0; i < 14; i++) {
            func_80145CEC(D_801F7D90[i]);
        }
        func_8011C810();
        D_80201004 = 0;
        D_802004E0 = 0;
        D_801ED400.r = D_801ED400.g = D_801ED400.b = 0;
        D_801E753C = 300;
        func_801C0A2C(1, 1);
        while (func_801C0B00(1) != 0) {
        }
        func_8011CD50(1);
        func_8011F9F4();
        func_80155A44("levelselec");
        func_8011FF40(D_801E7530[0].unk01);
    }
}
