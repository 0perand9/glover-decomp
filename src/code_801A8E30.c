/*
 * code_801A8E30 -- vram 0x801A8E30-0x801AE510, 43 functions, 22240 bytes.
 *
 * Object 9 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 45, ROM 0xC200..0xC570
 * (vram 0x8010B200..0x8010B570).  notes/TU_MAP.md's stamp oracle says a
 * file's literals begin at its "$Revision:" pair + 0x24, and
 * 0x8010B224 is referenced by func_801A9054 -- the first
 * rodata-referencing function of this text range.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.
 *
 * LOWER SEAM 0x801A8E30.  FILL -- " . `.ida" at 0x801A8E28.
 *
 * UPPER SEAM 0x801AE510.  FILL -- 8 bytes at 0x801AE508, the words 00000800 00000700. The second
  is "sll $zero, $zero, 28", which writes $zero with a nonzero shift
  amount; cc1 does not emit that. No jr $ra in the pair.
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
 * Nothing here is decompiled yet.  The point of the carve is that it can be:
 * a function in an uncarved blob cannot be worked at all, because its object's
 * rodata ownership and its neighbours are unknown.
 */

#include "common.h"

void func_801B7764(u8 *arg0, s32 arg1, s32 arg2);
void func_80178134(s32 arg0, u8 *arg1, s32 arg2, s32 arg3);

typedef struct ObjS {
    /* 0x00 */ u8 unk00[0x34];
    /* 0x34 */ u8 unk34[4];
} ObjS;

extern s32 D_8029F970;
extern s32 D_8029F43C;
extern s16 D_8029011E;

/* arg3 is an f32, and o32 puts the fourth argument in $a3 as a word, which is
 * why the ROM materialises the constant with lui (plus ori when the low half
 * is non-zero) instead of loading it from a pool. Getting the prototype lost
 * makes cc1 pass a double instead: two swc1 to the stack and a pooled
 * constant, 0/11. */
void func_801B70F8(u8 *arg0, s32 arg1, s32 arg2, f32 arg3);
void func_801B362C(void *arg0, s32 arg1, s32 arg2, f32 arg3);
void func_80176AFC(void);

typedef struct NodeM {
    /* 0x000 */ struct NodeM *prev;
    /* 0x004 */ struct NodeM *next;
    /* 0x008 */ u8 unk008[0x17C];
} NodeM;

typedef struct ListM {
    /* 0x000 */ NodeM sentinel;
    /* 0x184 */ s32 count;
} ListM;

extern ListM D_8029F210;

void func_801AA8D4(void);

/* Same forced chained assignment as func_801A6820; see the note there. */
void func_801A8E30(void) {
    D_8029F210.sentinel.prev = D_8029F210.sentinel.next = &D_8029F210.sentinel;
    D_8029F210.count = 0;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801A8E54.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801A8EF8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801A9054.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801A96A8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801AA5BC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801AA74C.s")

void func_801AA8A8(ObjS *o) {
    func_801B70F8(o->unk34, 3, 0, 5.0f);
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801AA8D4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801AAA98.s")

void func_801AAB10(void *arg0) {
    func_801B362C(arg0, D_8029F970, 5, 1.0f);
}

void func_801AAB3C(ObjS *o) {
    u8 *p = o->unk34;

    func_80178134(22, p, 100, 128);
    func_80178134(31, p, 50, 128);
}

void func_801AAB88(ObjS *o) {
    u8 *p = o->unk34;

    func_801B7764(p, 5, 19);
    func_80178134(31, p, 100, 128);
}

void func_801AABD0(void *arg0) {
    func_801B362C(arg0, D_8029F43C, 10, 1.8f);
}

/* Character-identical to func_801AABD0; they really are two functions. */
void func_801AAC00(void *arg0) {
    func_801B362C(arg0, D_8029F43C, 10, 1.8f);
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801AAC30.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801AACD4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801AAD50.s")

void func_801AADDC(void) {
    func_801AA8D4();
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801AADFC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801AAFC8.s")

s32 func_801AB0A4(void) {
    return 0;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801AB0AC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801AB140.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801AB2F0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801AB404.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801AB58C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801AB88C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801ABD38.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801AC2F4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801AC398.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801AC518.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801ACBD0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801ACDFC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801AD764.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801ADAF8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801ADDC4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801ADFC8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801AE0CC.s")

/* The parameter really is s16 here -- the ROM sign-extends it with sll/sra
 * before the compare. Contrast func_801B5458, where an s16 parameter is
 * excluded because the sign extension would steal a delay slot. */
void func_801AE204(s16 arg0) {
    if (arg0 == 2) {
        if (D_8029011E != 0) {
            func_80176AFC();
        }
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801AE244.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801AE2E8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801AE348.s")
