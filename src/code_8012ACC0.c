/*
 * vram 0x8012ACC0-0x8012C2B0 (0x15F0 bytes, 10 functions), -O2.
 *
 * Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
 * had no translation unit at all. Method and oracles:
 * notes/MAIN_CARVE.md.
 *
 * rodata run 10: 0x80101890-0x80101998, owned (glover.yaml,
 * `[0x2890, .rodata, code_8012ACC0]`). First literal 0x801018B8 (= pair +
 * 0x28: the jump table is 8-aligned behind a zero word), last one
 * referenced from this text range 0x80101994. Nothing outside
 * 0x8012ACC0-0x8012C2B0 references into the run, and no function in this
 * object references outside it. The eight bytes from 0x80101998 to the next
 * object's pair are not this object's; they stay in main_rdata1b.
 *
 * LOWER boundary 0x8012ACC0 -- FILL, the "INK 4.20" banner described as code_8011C7F0.c's upper seam.
 *
 * UPPER boundary 0x8012C2B0 -- FILL. jr $ra at 0x8012C2A0, delay slot 0x8012C2A4, then two words at
 * 0x8012C2A8 -- 0x01000000 0x03002E74, the second of which is not an
 * instruction and ends in ".t", a section-name fragment.
 * Corroborated by optimisation level: the object above is -O0 (see
 * code_8012C2B0.c) and this one is -O2, and a different optimisation
 * level cannot be the same object.
 */
#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* The list headed at 0x801F9628 (code_8011C7F0.c's NodeK): a node is armed
 * through unk08, and holds unk0C steps from +0x10. */
typedef struct SeqStep {
    /* 0x00 */ s16 unk00;
    /* 0x02 */ s16 unk02;
    /* 0x04 */ s16 unk04;
    /* 0x06 */ s16 unk06;
    /* 0x08 */ s16 unk08;
} SeqStep;

typedef struct Seq {
    /* 0x00 */ struct Seq *next;
    /* 0x04 */ struct Seq *prev;
    /* 0x08 */ s32 unk08;
    /* 0x0C */ s32 unk0C;
    /* 0x10 */ SeqStep *unk10[1];
} Seq;

/* The head of this object's .rodata run: the unreferenced 0x24-byte
 * "$Revision:" pair, written as the two `#ident` lines it came from (see
 * src/code_8011C7F0.c and notes/STITCH_FREE.md). */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

extern Seq D_801F9628;
extern s32 D_801F9688;
extern Vec3f D_801EE8E4;
extern struct ObjB D_801F92F8;
/* Two text tables: a line per language at 0x801EAB30, and a three-line
 * message at 0x801EAB3C (D_801EAB48, src/code_8011C7F0.c, follows it). */
extern char *D_801EAB30[];
extern char *D_801EAB3C[];
extern void *D_801ED62C;
extern void *D_801ED630;
extern void *D_801ED634;

/* The collision sub-object at Actor+0xD8 (src/code_8011C7F0.c's ActCol). */
typedef struct ActCol {
    /* 0x000 */ u8  pad000[0x74];
    /* 0x074 */ f32 unk74;
} ActCol;

void func_8018C700(s16 arg0, s32 arg1);
void func_801B7764(Vec3f *pos, s32 arg1, s32 arg2);
void func_8014A50C(struct ObjB *o, char *name, s32 x, s32 y, s32 depth, s32 arg5);
void *func_801469E4(s16 x, s16 y, u8 r, u8 g, u8 b, u8 a, f32 sx, f32 sy, u8 state, void *text, u8 centered);

void func_8012AE8C(Seq *seq);
void func_8012B048(Seq *seq, SeqStep *step);

void func_8012ACC0(void) {
    D_801F9628.next = D_801F9628.prev = &D_801F9628;
    D_801F9688 = 0;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012ACC0/func_8012ACE4.s")

void func_8012AD30(s32 arg0) {
    Seq *seq;
    s32 i;

    if (D_801E7530[0].unk01 == 0 && (D_801E7530[0].unk02 == 8 || D_801E7530[0].unk02 == 9)) {
        return;
    }
    if (D_801EC740 == 0) {
        func_801364D0();
    }
    seq = D_801F9628.next;
    for (i = 0; i < arg0; i++) {
        seq = seq->next;
    }
    seq->unk08 = 1;
    for (i = 0; i < seq->unk0C; i++) {
        seq->unk10[i]->unk02 = 0;
        if (seq->unk10[i]->unk06 == -1) {
            seq->unk10[i]->unk02 = 1;
        }
    }
}

void func_8012AE00(void) {
    Seq *seq;
    s32 n;

    n = 0;
    for (seq = D_801F9628.next; seq != &D_801F9628; seq = seq->next) {
        if (seq->unk08 != 0) {
            func_8012AE8C(seq);
            n++;
        }
    }
    if (n != 0) {
        D_801E7530[0].unk12 = 1;
    } else {
        D_801E7530[0].unk12 = 0;
    }
}

void func_8012AE8C(Seq *seq) {
    s32 i;
    s32 j;
    s32 k;
    s32 n;

    n = 0;
    for (i = 0; i < seq->unk0C; i++) {
        seq->unk10[i]->unk08 = 0;
        if (seq->unk10[i]->unk02 != 0) {
            func_8012B048(seq, seq->unk10[i]);
            if (seq->unk10[i]->unk08 == 0) {
                n++;
            } else if (D_801E7530[0].unk01 != 0x28) {
                for (j = 0; j < seq->unk0C; j++) {
                    k = seq->unk10[j]->unk06;
                    if ((k < -1 && k == -seq->unk08) || (k >= 0 && seq->unk10[k]->unk08 != 0)) {
                        seq->unk10[j]->unk02 = 1;
                        n++;
                    }
                }
            }
        }
    }
    for (j = 0; j < seq->unk0C; j++) {
        k = seq->unk10[j]->unk06;
        if ((k < -1 && k == -seq->unk08) || (k >= 0 && seq->unk10[k]->unk08 != 0)) {
            seq->unk10[j]->unk02 = 1;
            n++;
        }
    }
    if (n == 0) {
        seq->unk08 = 0;
    } else {
        seq->unk08++;
        func_80173CE8(2);
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8012ACC0/func_8012B048.s")

s32 func_8012BCA8(void) {
    func_80155A44("setpresent");
    func_80145680(0);
    D_801E7530[0].unk54 = 0;
    D_80201004 = 0;
    D_802004E0 = 0;
    func_8011FD80();
    D_801EAB24 = 6;
    func_8011F9F4();
    D_801EC7F0 = 2;
    func_8011FF40(0x2B);
    func_80177A14(0x3B);
    func_8014D548();
    D_801EC748 = 1;
    D_8028F9C8.unk1B4 = 0;
    return 1;
}

void func_8012BD44(void) {
    D_8028F9C8.unk1B4 = 0;
    if (D_802902D8.unkD4 != NULL) {
        if (D_802902D8.unkD4->unk04 == 0x13 && D_8028FBD8.unk12 == 8) {
            D_801EFCFC = 0;
            D_8029F978.unk34.x = D_802902D8.unk34.x;
            D_8029F978.unk34.y = D_802902D8.unk34.y - 0.5;
            D_8029F978.unk34.z = D_802902D8.unk34.z;
            D_8029F978.unk28 |= 0x19;
            func_80167604(0x14);
            func_801B7764(&D_802902D8.unk34, 6, 0x13);
            func_801B7764(&D_8029F978.unk34, 8, 0x15);
        } else if (D_802902D8.unkD4->unk04 == 0x14 && D_8028FBD8.unk12 == 10) {
            func_8018C700(-1, -1);
            D_8029F978.unkD8->unk74 = 15.0f;
        }
    }
    if (D_802004E0 == 199) {
        func_80149318(&D_802902D8.unk34, &D_8028F8E0.unk34);
    } else if (D_802004E0 == 100) {
        func_8018C700(7, -1);
        D_8029F978.unkD8->unk74 = 15.0f;
    }
}

void func_8012BEE0(void) {
    func_80155A44("setflythru");
    func_80145680(0);
    D_801E7530[0].unk54 = 0;
    D_80201004 = 0;
    D_802004E0 = 0;
    func_8011FD80();
    D_801EE8E4.x *= 2.0f;
    D_801EE8E4.z *= 2.0f;
    D_801EAB24 = 6;
    func_8011FF40(0x2C);
    func_8014A50C(&D_801F92F8, "glover.bmp", 0xA5, 0x28, 2, 0);
    if (D_801EC749 == 1) {
        D_801ED62C = func_801469E4(0xA0, 0xC8, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 0, D_801EAB30[D_801E7530[0].unk56], 1);
    } else {
        D_801ED62C = func_801469E4(0xA0, 0x96, 0xFF, 0xFF, 0xFF, 0xFF, 0.6f, 1.0f, 0, D_801EAB3C[0], 1);
        if (D_80000300 == 0) {
            D_801ED630 = func_801469E4(0xA0, 0xB4, 0xFF, 0xFF, 0xFF, 0xFF, 0.6f, 1.0f, 0, D_801EAB3C[1], 1);
            D_801ED634 = func_801469E4(0xA0, 0xD2, 0xFF, 0xFF, 0xFF, 0xFF, 0.6f, 1.0f, 0, D_801EAB3C[2], 1);
        }
    }
    func_8014D548();
    D_801EC748 = 1;
}

void func_8012C124(void) {
    D_8028F9C8.unk100 = &D_802996E8[0].actor.unk34;
    if (D_802996E8[0].actor.unkCC->unk00 < 20.0f && D_802996E8[0].actor.unkCC->unk00 != -1.0f) {
        D_802996E8[0].actor.unk58.y += 0.75;
    }
    if (D_802996E8[0].actor.unkCC->unk00 > 40.0f) {
        D_802996E8[0].actor.unk58.y -= 0.2;
    }
    if (D_801EC749 != 0) {
        if ((func_801399EC(D_80202218) != 0 && D_801E7530[0].unk5C == 0 && D_801E7530[0].unk0C == 0) || D_802004E0 == 0x929) {
            func_801793DC(0x3B, 100, 0x80, 0xBE);
            D_801EE8E4.x /= 2.0f;
            D_801EE8E4.z /= 2.0f;
            func_80128DF8(0xF, 1, 1);
        }
    }
}
