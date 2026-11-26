/*
 * code_801B7B40 -- vram 0x801B7B40-0x801BB710, 35 functions, 15312 bytes.
 *
 * Object 13 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 49, ROM 0xCDB0..0xCF40
 * (vram 0x8010BDB0..0x8010BF40).  notes/TU_MAP.md's stamp oracle says a
 * file's literals begin at its "$Revision:" pair + 0x24, and
 * 0x8010BDD4 is referenced by func_801B7C0C -- the first
 * rodata-referencing function of this text range.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.
 *
 * LOWER SEAM 0x801B7B40.  FILL -- "ta$5" at 0x801B7B34.
 *
 * UPPER SEAM 0x801BB710.  FILL -- 12 bytes at 0x801BB704, 00000800 00000700 8C003F3F. The third
  word is "lw $zero, 0x3F3F($zero)".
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


/* Four registries, all the circular-doubly-linked-with-embedded-sentinel shape
 * this whole region is built out of. They differ in the node's size and in
 * where the count sits past the sentinel, and each difference is visible in the
 * codegen, so they cannot share a type. */
typedef struct NodeN {
    /* 0x00 */ struct NodeN *prev;
    /* 0x04 */ struct NodeN *next;
    /* 0x08 */ s16 unk08;
    /* 0x0A */ s16 id;
    /* 0x0C */ u8 unk0C;
    /* 0x0D */ u8 unk0D;
    /* 0x0E */ s16 unk0E;
} NodeN;

typedef struct ListN {
    /* 0x00 */ NodeN sentinel;
    /* 0x10 */ u8 unk10[0x60];
    /* 0x70 */ s32 count;
} ListN;

extern ListN D_802AAF60;

typedef struct NodeO {
    /* 0x00 */ struct NodeO *prev;
    /* 0x04 */ struct NodeO *next;
    /* 0x08 */ u8 unk08[0x22];
    /* 0x2A */ s16 id;
} NodeO;

typedef struct ListO {
    /* 0x00 */ NodeO sentinel;
    /* 0x2C */ u8 unk2C[0x54];
    /* 0x80 */ s32 count;
} ListO;

extern ListO D_802AA7A0;

typedef struct NodeP {
    /* 0x00 */ struct NodeP *prev;
    /* 0x04 */ struct NodeP *next;
    /* 0x08 */ u8 unk08[0x42];
    /* 0x4A */ s16 id;
} NodeP;

typedef struct ListP {
    /* 0x00 */ NodeP sentinel;
    /* 0x4C */ u8 unk4C[0x6C];
    /* 0xB8 */ s32 count;
} ListP;

extern ListP D_802AA918;

/* A fourth sentinel of the same node type, this one not adjacent to a count
 * that any function here touches. */
extern NodeP D_802903C0;

typedef struct NodeQ {
    /* 0x00 */ struct NodeQ *prev;
    /* 0x04 */ struct NodeQ *next;
    /* 0x08 */ u8 unk08[0x42];
    /* 0x4A */ s16 id;
} NodeQ;

typedef struct ListQ {
    /* 0x000 */ NodeQ sentinel;
    /* 0x04C */ u8 unk4C[0x52C];
    /* 0x578 */ s32 count;
} ListQ;

extern ListQ D_802AA9E0;

/* The emitter state func_801BB554 fills in and func_801BB1DC runs every frame.
 * One object, not thirteen scalars: func_801BB1DC's spawn loop reads nine of
 * these members off a single hoisted register (0x802AAFE8, offsets -0xE..+2). */
typedef struct Weather {
    /* 0x00 */ s16 unk00;
    /* 0x02 */ s16 unk02;
    /* 0x04 */ s16 unk04;
    /* 0x06 */ s16 unk06;
    /* 0x08 */ s32 unk08;
    /* 0x0C */ u8 unk0C;
    /* 0x0D */ u8 unk0D;
    /* 0x0E */ u8 unk0E;
    /* 0x0F */ u8 unk0F;
    /* 0x10 */ s8 unk10;
    /* 0x11 */ s8 unk11;
    /* 0x12 */ u8 unk12;
} Weather;

extern Weather D_802AAFD8;

void func_801B922C(NodeN *n);

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801B7B40.s")

/* The local `h`, read at four sites, is required, AND so is having the count be
 * a member of the same object as the sentinel. Both were established by
 * exclusion:
 *
 *  - with the head spelled out at each of its four uses, cc1 reloads it
 *    through a fresh lui/%lo every time, 0/15;
 *  - with the count as a free-standing "extern s32 D_802AA9D0" and the local
 *    kept, sched1 hoists the count's load into the middle of the link stores
 *    and reorg then fills the jr's delay slot with the last store, 14 words
 *    against the ROM's 15 (5/15). Statement order cannot override it -- count
 *    first, count last and an explicit "= count + 1" all give the identical
 *    14-word schedule, the same shape as func_80142A10's closed case.
 *
 * As a member the count's load carries MEM_IN_STRUCT_P and so conflicts with
 * the stores made through NodeP *, which is what pins it after them. */
void func_801B7BD0(NodeP *n) {
    NodeP *h = D_802AA918.sentinel.prev;

    n->next = h;
    n->prev = h->prev;
    h->prev->next = n;
    h->prev = n;
    D_802AA918.count++;
}

/* THIS OBJECT NOW OWNS ITS .rodata RUN -- rcsid run 49, ROM 0xCDB0..0xCF40,
 * declared as a ".rodata, code_801B7B40" subsegment in glover.yaml.  So a
 * function here writes its floating constants as ORDINARY C LITERALS and
 * fixup_asm appends them to that function's pool in first-use order with no
 * alignment, which is what the period assembler did; never as an extern,
 * which would make the constant a MEM instead of a CONST_DOUBLE and move it
 * to a different callee-saved FP register.  notes/MAIN1F_CARVE.md, "Carving
 * the rodata runs", has the mechanism.
 *
 * The pragma below carries the unreferenced 0x24-byte "$Revision:" pair at the
 * head of the run.  Nothing points at it, so rodata migration cannot place it
 * and splat drops it wherever its own ordering falls; it has to lead the
 * file's rodata by hand or every literal in the run lands 0x24 bytes early.
 * Every standalone D_* pragma in this file is an unreferenced or shared pool
 * entry, and they are listed ASCENDING BY RODATA ADDRESS along with the
 * function pragmas -- inside an owned block the order of the units in this .c
 * is the order of the bytes. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/D_8010BDB0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801B7C0C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/D_8010BE10.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801B80A4.s")

/* Chained, with `next` inner: see the note on func_801A6820 in
 * src/code_801A6820.c. Two plain statements make cc1 address one member off
 * the other and the function comes out a word short. */
void func_801B87C4(void) {
    D_802AA7A0.sentinel.prev = D_802AA7A0.sentinel.next = &D_802AA7A0.sentinel;
    D_802AA7A0.count = 0;
}

void func_801B87E8(NodeO *n) {
    NodeO *h = D_802AA7A0.sentinel.prev;

    n->next = h;
    n->prev = h->prev;
    h->prev->next = n;
    h->prev = n;
    D_802AA7A0.count++;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801B8824.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801B889C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801B8F84.s")

void func_801B9140(void) {
    D_802AAF60.sentinel.prev = D_802AAF60.sentinel.next = &D_802AAF60.sentinel;
    D_802AAF60.count = 0;
}

void func_801B9164(NodeN *n) {
    NodeN *h = D_802AAF60.sentinel.prev;

    n->next = h;
    n->prev = h->prev;
    h->prev->next = n;
    h->prev = n;
    D_802AAF60.count++;
}

void func_801B91A0(NodeN *n) {
    n->next->prev = n->prev;
    n->prev->next = n->next;
    D_802AAF60.count--;
}

void func_801B91D0(void) {
    NodeN *p;

    for (p = D_802AAF60.sentinel.prev; p != &D_802AAF60.sentinel; p = p->prev) {
        if (p->unk0D != 0) {
            func_801B922C(p);
        }
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801B922C.s")

/* The three searches below all take an s32 key even though the field is s16,
 * for the reason given on func_801B5458 in src/code_801B4010.c: an s16
 * parameter forces a sign-extending sll into the loop-guard branch's delay
 * slot and the beql degrades to beq. */
NodeN *func_801B97EC(NodeN *n, s32 id) {
    NodeN *p;

    for (p = n->prev; p != &D_802AAF60.sentinel; p = p->prev) {
        if (p->id == id) {
            return p;
        }
    }
    return NULL;
}

NodeP *func_801B9824(NodeP *n, s32 id) {
    NodeP *p;

    for (p = n->prev; p != &D_802903C0; p = p->prev) {
        if (p->id == id) {
            return p;
        }
    }
    return NULL;
}

NodeO *func_801B985C(NodeO *n, s32 id) {
    NodeO *p;

    for (p = n->prev; p != &D_802AA7A0.sentinel; p = p->prev) {
        if (p->id == id) {
            return p;
        }
    }
    return NULL;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801B9894.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801B9974.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801B9C44.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801BA030.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801BA0E0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801BA5BC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801BA644.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801BA700.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801BA7B8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801BA84C.s")

void func_801BAF6C(void) {
    D_802AA9E0.count = 0;
    D_802AA9E0.sentinel.next = &D_802AA9E0.sentinel;
    D_802AA9E0.sentinel.prev = &D_802AA9E0.sentinel;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801BAF8C.s")

void func_801BB064(NodeQ *n) {
    if (n->prev != NULL) {
        n->next->prev = n->prev;
        n->prev->next = n->next;
        n->prev = NULL;
        D_802AA9E0.count--;
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801BB0A4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801BB128.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801BB1DC.s")

/* Configures the emitter. The members are written in parameter order, which is
 * not address order. */
void func_801BB554(s16 arg0, s16 arg1, s16 arg2, u8 arg3, u8 arg4, u8 arg5, s8 arg6, s8 arg7, u8 arg8, s16 arg9) {
    D_802AAFD8.unk06 = arg0;
    D_802AAFD8.unk00 = arg1;
    D_802AAFD8.unk02 = arg2;
    D_802AAFD8.unk0C = arg3;
    D_802AAFD8.unk0D = arg4;
    D_802AAFD8.unk0E = arg5;
    D_802AAFD8.unk10 = arg6;
    D_802AAFD8.unk11 = arg7;
    D_802AAFD8.unk12 = arg8;
    D_802AAFD8.unk04 = arg9;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/func_801BB5C4.s")
