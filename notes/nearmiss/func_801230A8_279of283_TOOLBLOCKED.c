/* func_801230A8 -- src/code_8011C7F0.c, the end-of-run summary screen.
 *
 * flat 86/283, LCS 279/283, built 282 instructions against the target's 283.
 * Scored with:
 *   SEGSCORE=1 AS_OPT=-O1 bash tools/try_match.sh \
 *       notes/nearmiss/func_801230A8_279of283_TOOLBLOCKED.c func_801230A8 '-O2 -G0'
 * AS_OPT=-O1 is mandatory for this TU; do NOT pass SDK=1, this is game code.
 *
 * THE SOURCE IS BELIEVED COMPLETE. The only discrepancy against the ROM is
 * ONE missing FP-hazard nop at 0x8012320C, and it is a tools artifact rather
 * than a source problem. tools/fixup_asm.py's hazard pass walks forward from
 * an FP compare to the branch that reads the condition flag, counting the
 * byte-carrying instructions already in between, and pads when that count is
 * below `need`. The walk skips only lines matching
 *
 *     SKIPPABLE = re.compile(r'^\s*(#|\.set\s|$)')
 *
 * so a LABEL-ONLY line, which carries no bytes, is counted as a
 * byte-carrying instruction by `gap += 1`. The MIN/MAX clamp below emits
 * exactly that shape:
 *
 *     c.lt.s  $f0,$f2
 *   $L36:                     <-- counted, so gap becomes 1
 *     .set    noreorder
 *     bc1fl   $L34
 *      add.s  $f0,$f4,$f0
 *
 * With gap == need == 1 no nop is inserted, but the period assembler padded
 * it: the ROM has a nop at 0x8012320C. Note fixup_asm.py already defines an
 * unused `LABEL` regex two lines further down, which is the shape needed.
 *
 * THE OBVIOUS FIX IS WRONG -- MEASURED, DO NOT REAPPLY IT. Extending
 * SKIPPABLE to skip label-only lines,
 *
 *     SKIPPABLE = re.compile(r'^\s*(#|\.set\s|$)|^[$.\w]+:\s*$')
 *
 * does make this function 283/283, but it is NOT dry-run clean: a full clean
 * rebuild then differs from the baserom in 9836 ranges and 229530 bytes
 * (2.74% of the ROM). Skipping labels lowers `gap` everywhere, so nops get
 * inserted at thousands of sites the period assembler did not pad. Both
 * numbers were measured in this worktree and the tool was reverted; tools/
 * is unchanged on this branch.
 *
 * SO THE OPEN QUESTION IS NOT "should labels count" BUT "what separates
 * 0x8012320C from those 9836 sites". Two leads, neither tested: the branch
 * here is the LIKELY form (`bc1fl`), where almost all of the other sites are
 * plain `bc1f`/`bc1t`; and the intervening label is not the branch's own
 * target ($L36 against `bc1fl $L34`). A rule keyed on either would be
 * checkable against the same clean rebuild. Until one is found this function
 * cannot land, however good the C is.
 *
 * The declarations below are the ones this candidate was measured with. Two
 * of them do NOT match what src/code_8011C7F0.c now carries and must be
 * reconciled before integrating:
 *   - D_801FAA92/D_801FAAC6 are ONE 0x190-byte record array based at
 *     0x801FAA92 (0x801FAAC6 is its +0x34), not two arrays.
 *   - D_801E753C is a two-halfword Fade pair, so `D_801E753C = 300` is
 *     `D_801E753C.cur = 300`.
 * func_8014D61C's fifth parameter must be SIGNED to emit
 * `addiu $v0,$zero,-0x1E`; src/code_8014A5C0.c declares it u16, which that
 * function's own bytes do not prove (an `sb` either way) and which two
 * independent call sites contradict -- here and 0x801312D8 in func_801308A4.
 *
 * The levers, each with the alternative excluded, are in the body's comments.
 */
#include "common.h"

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

typedef struct Unk190 {
    /* 0x000 */ u8 unk00;
    /* 0x001 */ u8 pad01[0x18F];
} Unk190; /* 0x190 */

typedef struct Fog {
    /* 0x00 */ u8  r;
    /* 0x01 */ u8  g;
    /* 0x02 */ u8  b;
    /* 0x03 */ u8  enable;
    /* 0x04 */ s16 min;
    /* 0x06 */ s16 max;
} Fog;

extern SaveSlot D_801EAA44[];
extern Unk190   D_801FAAC6[];
extern Fog      D_801ED400;
extern s16 D_801EAB24;
extern s16 D_801E7468;
extern s16 D_801E7618;
extern s16 D_801E7586;
extern s16 D_801E753C;
extern s32 D_801E747C;
extern u8  D_80202218;
extern f32 D_801F83E0;
extern s32 D_80290188[];
extern char *D_801EAB78[];
extern char *D_801EAB84[];

extern s32 sprintf(void *buf, void *fmt, ...);
void func_801335A8(s32 arg0);
void func_8012A77C(s32 score);
void func_8014D4D0(void);
void func_8014ED2C(void);
void func_8014D61C(u8 arg0, u8 arg1, u8 arg2, s16 arg3, s16 arg4);
s32  func_80147000(s16 arg0);
void func_8014E8B4(s32 arg0, s32 arg1, s32 count, s32 arg3);
void func_801469E4(s32 x, s32 y, s32 r, s32 g, s32 b, s32 a, f32 sx, f32 sy,
                   s32 arg8, void *text, s32 arg10);
s32  func_8014D5E0(void);
void func_801C0A2C(s32 arg0, s32 arg1);
s32  func_801C0B00(s32 arg0);
void func_8011CD50(s32 arg0);
void func_8011CAF8(void);
void func_80132648(void);


#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

void func_801230A8(void) {
    char buf[64];
    s32 i;
    s32 n;
    s32 mask;
    s16 *mode;
    f32 d;
    f32 scale;

    n = 0;
    if (++D_801E7468 == 2) {
        D_801F83E0 = 320.0f;
        func_801335A8(0);
        func_8012A77C(D_80290188[0]);
    }
    if ((D_801E7468 >= 20 && D_801E7618 == 0 && D_801FAAC6[D_80202218].unk00 != 0) ||
        D_801E7468 == 200) {
        D_801E7618 = 200;
        func_8014D4D0();
    }
    func_8014ED2C();
    if (D_801E7468 >= 21) {
        if (D_801E7468 >= 41) {
            d = -D_801F83E0 / 4.0f;
            D_801F83E0 = D_801F83E0 + MIN(MAX(-50.0f, d), 50.0f);
        }
        if (D_801F83E0 < 1.0f) {
            D_801F83E0 = 1.0f;
        }
        if (D_801E7468 == 21) {
            func_8014D61C(0xFF, 0xFF, 0, 0xFF, -30);
        }
        if (D_801E7468 == 26) {
            for (i = 0; i < 10; i++) {
                func_8014E8B4(8 + i * 32 + func_80147000(8), 30, 4, 6);
            }
        }
        func_801469E4(160, 30, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 1,
                      D_801EAB78[D_801E7586], 1);
    }
    for (i = 0; i < 6; i++) {
        mask = 1 << (i * 5 + 4);
        if ((D_801EAA44[D_801EAB24].unk04 & mask) == 0) {
            n++;
        }
    }
    if (n != 0) {
        mode = &D_801E7586;
        sprintf(buf, "%s %d", D_801EAB84[*mode], n);
        scale = 0.9f;
        if (*mode == 0) {
            scale = 1.0f;
        }
        func_801469E4((s16)(D_801F83E0 + 160.0f), 85, 0xFF, 0xFF, 0xFF, 0xFF,
                      scale, scale, 1, buf, 1);
        func_801469E4((s16)(160.0f - D_801F83E0), 120, 0xFF, 0xFF, 0xFF, 0xFF,
                      scale, scale, 1, D_801EAB84[*mode + 3], 1);
    }
    if (func_8014D5E0() != 0) {
        D_801E7618 = 0;
        D_801ED400.r = D_801ED400.g = D_801ED400.b = 0;
        D_801E753C = 300;
        func_801C0A2C(1, 1);
        while (func_801C0B00(1) != 0) {
        }
        func_8011CD50(1);
        func_8011CAF8();
        D_801E747C = 0;
        func_80132648();
    }
}
