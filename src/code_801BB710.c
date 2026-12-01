/*
 * code_801BB710 -- vram 0x801BB710-0x801BC710, 7 functions, 4096 bytes.
 *
 * Object 14 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 50, ROM 0xCF40..0xD064
 * (vram 0x8010BF40..0x8010C064).  notes/TU_MAP.md's stamp oracle says a
 * file's literals begin at its "$Revision:" pair + 0x24, and
 * 0x8010BF64 is referenced by func_801BB9AC -- the first
 * rodata-referencing function of this text range.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.
 *
 * LOWER SEAM 0x801BB710.  FILL -- 12 bytes at 0x801BB704.
 *
 * UPPER SEAM 0x801BC710.  PAD -- one zero word at 0x801BC70C, and above it RSP microcode rather
  than CPU code (COP2 0x4Axxxxxx opcodes, the RSP's own branch
  encodings, and "functions" that never execute a jr $ra). So this is the
  last game object in main1f; 0x801BC710-0x801C4030 is carved as the asm
  subsegment main1f2 and is not decompilation work.
 *
 * WHY FOURTEEN.  Fourteen rcsid runs sit between code_80188F90's (run 36) and
 * the first library rodata, and there are exactly fourteen object starts in
 * 0x8018A9D0-0x801BC710 -- twelve fill-proved, two forced by the runs.
 * Nothing is left over on either side.  A fifteenth game object hiding in
 * here would have to emit no stamp, and no stampless game object has ever
 * been demonstrated in this ROM.
 *
 * -O2, verified for the whole subsegment and not inferred from a neighbour:
 * there is not one "addu $fp, $sp, $zero" anywhere in main1f, so no function
 * builds an -O0 frame pointer; the 77 $fp mentions are ordinary callee-saved
 * uses.
 *
 * The point of the carve is that this can be decompiled: a function in an
 * uncarved blob cannot be worked at all, because its object's rodata
 * ownership and its neighbours are unknown.
 *
 * The .rodata half is owned (glover.yaml, `[0xCF40, .rodata, code_801BB710]`),
 * cut at the pair and ending at 0x8010C064, the end of func_801BC5E4's jump
 * table jtbl_8010C018 -- the last literal anything here references.  The
 * twelve bytes above it stay in main_rdata2c2f with the library data.
 */

#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"
#include "string.h"

/* The cheat-code table: 26 rows of 44 bytes, the first eight of each the
 * button sequence func_801BB938 compares D_801F2198 against
 * (src/code_8019A990.c has the same view). */
typedef struct Row44 { u8 unk[44]; } Row44;

/* The note each button of a code plays, indexed by func_801BB8D4's 0..3
 * (src/code_8019A990.c's view).  unkAE goes to func_801793DC as a u8, which
 * is why the ROM reads only its low byte (lbu at +3). */
typedef struct PairAC {
    /* 0x00 */ s16 unkAC;
    /* 0x02 */ s16 unkAE;
} PairAC;

/* D_801F2198 is the code entered so far, D_801F21A1 how many buttons of it;
 * D_801F2190 is the playing note's sound handle and D_802AAFFC the frames
 * until it is stopped. */
extern u8     D_801F2198[8];
extern u8     D_801F21A1;
extern Row44  D_801F21DC[];
extern PairAC D_801F21AC[];
extern s32    D_801F2190;
extern s32    D_802AAFFC;

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

/* A queued text entry (src/code_80145680.c's view). */
typedef struct Entry {
    struct Entry *next;   /* 0x00 */
    struct Entry *prev;   /* 0x04 */
    u8   text[0x40];      /* 0x08 */
    s32  x;               /* 0x48 */
    s32  y;               /* 0x4C */
    f32  scaleX;          /* 0x50 */
    f32  scaleY;          /* 0x54 */
    u8   r;               /* 0x58 */
    u8   g;               /* 0x59 */
    u8   b;               /* 0x5A */
    u8   a;               /* 0x5B */
    s32  state;           /* 0x5C */
    s32  unk60;           /* 0x60 */
} Entry;

/* D_802AAFF0 is the entered code as glyphs (0xAA..0xAD the four C-button
 * arrows), D_802AB000 the copy func_801BC240 scrolls in D_801F21A4, and
 * D_801F21A8 the frames it has been scrolling. */
extern u8     D_802AB000[];
extern Entry *D_801F21A4;
extern s32    D_801F21A8;
extern s32    D_801F2638;
extern s32    D_801F2194;

/* The head of this object's .rodata run: the unreferenced 0x24-byte
 * "$Revision:" pair, written as the two `#ident` lines it came from (see
 * src/code_8011C7F0.c and notes/STITCH_FREE.md). */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

void func_801C0B70(s32 arg0, s32 arg1);
s32  func_801BB8D4(void);
s8   func_801BB938(void);
void func_801BB9AC(u8 arg0, s32 arg1);
Entry *func_801469E4(s16 x, s16 y, u8 r, u8 g, u8 b, u8 a, f32 sx, f32 sy, u8 state, void *text, u8 centered);
void func_80145CEC(Entry *entry);

s32 func_801BB710(void) {
    s8 code;

    if (D_802AAFFC != 0) {
        if (--D_802AAFFC == 0) {
            func_801C0B70(D_801F2190, 0);
        }
    }
    if (D_801FAA90[D_80202218].unk036[10] || D_801FAA90[D_80202218].unk036[11] ||
        D_801FAA90[D_80202218].unk036[12] || D_801FAA90[D_80202218].unk036[13]) {
        D_801F2198[D_801F21A1++] = func_801BB8D4();
        D_801F2190 = func_801793DC(D_801F21AC[D_801F2198[D_801F21A1 - 1]].unkAC, 100, 0x80,
                                   D_801F21AC[D_801F2198[D_801F21A1 - 1]].unkAE);
        D_802AAFFC = 12;
        code = func_801BB938();
        if (code != -1) {
            func_801BB9AC(code, 1);
            return 1;
        }
    }
    if (D_801F21A1 == 8 || D_801FAA90[D_80202218].unk036[2]) {
        D_801F21A1 = 0;
        func_8012C2B0(D_801F2198, 0xFF, 8);
    }
    return 0;
}

/* Which of the four C buttons went down, as the 0..3 digit func_801BB710
 * stores (it calls this only when one of unk036[10..13] is set).
 *
 * The [13] test is dead as compiled: both outcomes return 0, so jump.c drops
 * its branch and its load (the ROM never reads +0x43 here, though
 * func_801BB710 does). It is the fourth arm of the four-button mapping.
 * What the ROM shows is that `return 0` is reached from two places: its tail
 * is `bnez / li $v0,1` then `move $v0,$zero` (0x801BB924..0x801BB92C).
 * Without the fourth test jump.c folds the third into a store-flag sltu
 * (23 insns, 18/25). Landed by owner ruling 2026-12-01. */
s32 func_801BB8D4(void) {
    if (D_801FAA90[D_80202218].unk036[10]) {
        return 2;
    }
    if (D_801FAA90[D_80202218].unk036[11]) {
        return 3;
    }
    if (D_801FAA90[D_80202218].unk036[12]) {
        return 1;
    }
    if (D_801FAA90[D_80202218].unk036[13]) {
        return 0;
    }
    return 0;
}

s8 func_801BB938(void) {
    s32 i;
    s32 j;
    u8 n;

    for (i = 0; i < 26; i++) {
        n = 0;
        for (j = 0; j < 8; j++) {
            if (D_801F2198[j] == D_801F21DC[i].unk[j]) {
                n++;
            }
        }
        if (n == 8) {
            return i;
        }
    }
    return -1;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BB710/func_801BB9AC.s")

void func_801BC240(void) {
    s32 x;

    func_80145680(0);
    x = D_801F21A4->x + func_80145928(D_801F21A4->text, D_801F21A4->scaleX, D_801F21A4->scaleY) / 2;
    if (x > 160) {
        D_801F21A4->x -= MIN(MAX(1, (x - 160) / 2), 50);
    } else {
        if (D_801F21A8++ > D_801F2638) {
            D_801F21A4->x -= (D_801F21A8 - D_801F2638) * 3;
        }
        if (D_801F21A4->x < -480) {
            func_80145CEC(D_801F21A4);
            D_801F21A4 = NULL;
        }
    }
    func_80145680(1);
    func_801469E4(0x70, 200 - D_801F21A8 * 2, 0xFF, 0xFF, 0xFF, MIN(0x1FE - D_801F21A8 * D_801F2194, 255), 1.0f, 1.0f, 1,
                  D_802AB000, 0);
    if ((D_802004E0 & 1) && D_801F21A8 >= 3) {
        func_8014E8B4(func_80147000(60) + 130, 200 - D_801F21A8 * 2, 2, 0);
    }
}

void func_801BC43C(void) {
    s32 i = 0;

    if (D_801EC7D2 != 0 || D_801E7530[0].unk01 == 45) {
        for (; i < 8; i++) {
            switch (D_801F2198[i]) {
            case 2:
                D_802AAFF0[i] = 0xAA;
                break;
            case 3:
                D_802AAFF0[i] = 0xAB;
                break;
            case 1:
                D_802AAFF0[i] = 0xAC;
                break;
            case 0:
                D_802AAFF0[i] = 0xAD;
                break;
            default:
                D_802AAFF0[i] = ' ';
                break;
            }
        }
        D_802AAFF0[i] = '\0';
        if (D_801E7530[0].unk01 == 45) {
            return;
        }
    }
    if (D_801EC7D2 != 0) {
        func_80145680(1);
        func_801469E4(0x70, 0xC8, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 1, D_802AAFF0, 0);
    }
    if (D_801F21A8 == 0 && D_801F21A1 != 0) {
        D_801F21A1 = 0;
        memcpy(D_802AB000, D_802AAFF0, 8);
        func_8012C2B0(D_801F2198, 0xFF, 8);
    }
}

s32 func_801BC5E4(s32 arg0) {
    switch (arg0) {
    case 1:
        if (D_801E7530[0].unk01 == 8) {
            return 0;
        }
        break;
    case 5:
        if (D_8029F468.unk04 != NULL || D_8028FBD8.unk4F0 != NULL || D_801E7530[0].unk01 == 8 || D_801EFCFC != 0) {
            return 0;
        }
        break;
    case 18:
    case 19:
        if (D_801EFCFC != 0 || D_801EC740 == 2) {
            return 0;
        }
        break;
    case 14:
    case 15:
        if (D_801E7530[0].unk01 == 13 || D_801E7530[0].unk01 == 18 || D_801E7530[0].unk01 == 23 || D_801E7530[0].unk01 == 28 || D_801E7530[0].unk01 == 33 || D_801E7530[0].unk01 == 38 ||
            D_801E7530[0].unk01 == 40) {
            return 0;
        }
        break;
    }
    return 1;
}
