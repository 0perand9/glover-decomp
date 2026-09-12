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
 * RODATA is still referenced as externs rather than owned: every float this
 * object's decompiled functions need (D_8010B38C, D_8010B544, ...) already has
 * a label in the split's data, so nothing here allocates a constant-pool
 * entry and the object still emits zero bytes of .rodata.  Run 45 will have to
 * be carved as a subsegment the first time a function here needs cc1 to pool a
 * literal of its own.
 */

#include "common.h"

/* The record every function in this object works on. It is also the node of
 * the registry below: func_801A8E54 links one of these into D_8029F210 and
 * the count sits immediately above the sentinel, so sizeof(Obj) is 0x184.
 *
 * The two float triples at 0x34 and 0x40 are the one declaration that fits
 * every reference: the ROM loads an f32 at 0x38 (func_801AE2E8) and at 0x40
 * (func_801AC2F4) and separately hands the addresses 0x34 and 0x40 to the
 * sound and effect helpers, which is what an array-of-three unifies. Their
 * length is not what the codegen pins -- only the f32 at 0x38 and 0x40 and
 * the two taken addresses are. */
typedef struct Obj {
    /* 0x000 */ struct Obj *prev;
    /* 0x004 */ struct Obj *next;
    /* 0x008 */ u8 unk008[0x1C];
    /* 0x024 */ s16 unk024;
    /* 0x026 */ s16 unk026;
    /* 0x028 */ u32 flags;
    /* 0x02C */ s16 unk02C;
    /* 0x02E */ u8 unk02E[6];
    /* 0x034 */ f32 unk034[3];
    /* 0x040 */ f32 unk040[3];
    /* 0x04C */ u8 unk04C[0x14];
    /* 0x060 */ f32 unk060;
    /* 0x064 */ u8 unk064[4];
    /* 0x068 */ f32 unk068;
    /* 0x06C */ u8 unk06C[4];
    /* 0x070 */ f32 unk070;
    /* 0x074 */ u8 unk074[0x6C];
    /* 0x0E0 */ struct Owner *unk0E0;
    /* 0x0E4 */ u8 unk0E4[2];
    /* 0x0E6 */ s16 unk0E6;
    /* 0x0E8 */ u8 unk0E8[0x18];
    /* 0x100 */ s16 unk100;
    /* 0x102 */ s16 unk102;
    /* 0x104 */ u8 unk104[0xD];
    /* 0x111 */ u8 unk111;
    /* 0x112 */ u8 unk112[2];
    /* 0x114 */ u16 unk114;
    /* 0x116 */ u16 unk116;
    /* 0x118 */ u8 unk118[2];
    /* 0x11A */ s16 unk11A;
    /* 0x11C */ s16 unk11C;
    /* 0x11E */ u8 unk11E[0x3E];
    /* 0x15C */ s16 unk15C;
    /* 0x15E */ u8 unk15E[3];
    /* 0x161 */ u8 kind;
    /* 0x162 */ u8 unk162[2];
    /* 0x164 */ void *unk164;
    /* 0x168 */ u8 unk168[4];
    /* 0x16C */ s32 unk16C;
    /* 0x170 */ u8 unk170[0x14];
} Obj;

typedef struct Owner {
    /* 0x000 */ u8 unk000[0x188];
    /* 0x188 */ u8 unk188;
    /* 0x189 */ u8 unk189;
} Owner;

/* Circular doubly-linked registry with an embedded sentinel, the shape the
 * whole main1f region is built out of -- (Obj *)&D_8029F210 is itself a usable
 * node, so the list is never null-checked.
 *
 * count is a member and not a free-standing global, and here that is settled
 * by codegen rather than by analogy: func_801A8E54 increments it, and the
 * member declaration reaches 41/41 while "extern s32 D_8029F394;" reaches
 * 33/41 -- as a non-struct scalar the load floats above the four link stores
 * made through the Obj pointer, which is exactly the MEM_IN_STRUCT_P rule. */
typedef struct ListM {
    /* 0x000 */ Obj sentinel;
    /* 0x184 */ s32 count;
} ListM;

/* One field of a 0xC0-byte per-kind record indexed by Obj.kind: the ROM's
 * index is kind * 0xC0 (sll 1 / addu / sll 6). Spelling it as
 * "extern f32 D_801F03B8[]" indexed [kind * 48] gives the same three
 * instructions but allocates 8 bytes of frame vars nothing reads, which is
 * 8 bytes more than func_801AAFC8's frame. */
typedef struct Kind {
    /* 0x00 */ f32 unk00;
    /* 0x04 */ u8 unk04[0xBC];
} Kind;

/* The block whose base address func_801AAC30 keeps in one register.  Its
 * extent, 0x80290300..0x802903B3, is established in src/code_801AE510.c:
 * func_801AAC30 reaches +0xC and +0x30 off 0x80290300 and func_801B13CC
 * reaches the same two addresses as -0xA4 and -0x80 off 0x802903B0. */
typedef struct Blk {
    /* 0x000 */ u32 flags;
    /* 0x004 */ u8 unk004[8];
    /* 0x00C */ u8 unk00C[0x24];
    /* 0x030 */ u8 unk030[0x18];
    /* 0x048 */ f32 unk048;
    /* 0x04C */ u8 unk04C[0x58];
    /* 0x0A4 */ void *unk0A4;
    /* 0x0A8 */ u8 unk0A8[4];
    /* 0x0AC */ void *unk0AC;
    /* 0x0B0 */ u8 *unk0B0;
} Blk;

/* Not two bare pointers: func_801B13CC reads and writes unk00 and the ROM
 * materialises the address into a register, which a bare scalar never does.
 * See the note in src/code_801AE510.c. */
typedef struct Hud {
    /* 0x00 */ u8 *unk00;
    /* 0x04 */ u8 unk04[4];
    /* 0x08 */ u8 *unk08;
} Hud;

/* The registry code_801B4010 owns; func_801AC2F4 walks it. */
typedef struct NodeJ {
    /* 0x00 */ struct NodeJ *prev;
    /* 0x04 */ struct NodeJ *next;
    /* 0x08 */ u8 unk08[0x34];
} NodeJ;

typedef struct ListJ {
    /* 0x00 */ NodeJ sentinel;
    /* 0x3C */ s32 count;
} ListJ;

extern ListM D_8029F210;
extern ListJ D_80299250;
extern Blk D_80290300;
extern Kind D_801F03B8[];

extern Obj *D_802900C8;
extern Hud D_8028FAC8;
extern s32 D_8029F970;
extern s32 D_8029F43C;
extern s32 D_8029F460;
extern s16 D_8029011E;
extern s32 D_801F19B8;
extern s32 D_801F19BC;
extern s8 D_801E7531;
extern f32 D_801F1A78;
extern f32 D_8010B38C;
extern f32 D_8010B544;
extern u8 D_8029030C[];
extern u8 D_801ED3C4[];
extern u8 D_802902D8[];
extern u8 D_8029F978[];

void func_80173F6C(s32 arg0);
void func_801743A8(s32 arg0, s32 arg1);
s32 func_80147000(s32 arg0);
f32 func_80148EBC(u8 *arg0, f32 *arg1);
void func_80176AFC(void);
void func_80178134(s32 arg0, f32 *arg1, s32 arg2, s32 arg3);
void func_801B7344(f32 *arg0, s32 arg1, f32 arg2);
void func_801B7494(f32 *arg0, s32 arg1, f32 arg2);
void func_801B7764(f32 *arg0, s32 arg1, s32 arg2);
Obj *func_801B66D4(s32 arg0, f32 *arg1, u8 *arg2, s32 arg3, s32 arg4);
s32 func_801B5F74(void *arg0, NodeJ *arg1, s32 arg2);
f32 sqrtf(f32 x);

/* arg3 is an f32, and o32 puts the fourth argument in $a3 as a word, which is
 * why the ROM materialises the constant with lui (plus ori when the low half
 * is non-zero) instead of loading it from a pool. Getting the prototype lost
 * makes cc1 pass a double instead: two swc1 to the stack and a pooled
 * constant, 0/11. */
void func_801B70F8(f32 *arg0, s32 arg1, s32 arg2, f32 arg3);
void func_801B362C(Obj *arg0, s32 arg1, s32 arg2, f32 arg3);

void func_801AA8D4(void);
void func_801A8EF8(Obj *n);

/* Same forced chained assignment as func_801A6820; see the note there. */
void func_801A8E30(void) {
    D_8029F210.sentinel.prev = D_8029F210.sentinel.next = &D_8029F210.sentinel;
    D_8029F210.count = 0;
}

/* Appends ahead of the tail and then bumps one of two per-kind tallies. The
 * two equality tests per arm are both evaluated -- cc1's simple_operand_p
 * turns the "||" into a non-short-circuit TRUTH_OR, which is where the pair of
 * xori/sltiu/or comes from. */
void func_801A8E54(Obj *n) {
    Obj *tail = D_8029F210.sentinel.prev;

    n->next = tail;
    n->prev = tail->prev;
    tail->prev->next = n;
    tail->prev = n;
    D_8029F210.count++;
    if (n->kind == 0xB || n->kind == 0x19) {
        D_801F19B8++;
    } else if (n->kind == 0xC || n->kind == 0x1C) {
        D_801F19BC++;
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801A8EF8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801A9054.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801A96A8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801AA5BC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801AA74C.s")

void func_801AA8A8(Obj *o) {
    func_801B70F8(o->unk034, 3, 0, 5.0f);
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801AA8D4.s")

void func_801AAA98(Obj *o) {
    f32 *pos = o->unk034;

    func_80178134(0x6A, pos, 100, 128);
    func_801B7344(pos, 5, 1.0f);
    if (func_80148EBC(D_8029030C, pos) < D_8010B38C) {
        func_801743A8(2, 1);
    }
}

void func_801AAB10(Obj *o) {
    func_801B362C(o, D_8029F970, 5, 1.0f);
}

void func_801AAB3C(Obj *o) {
    f32 *pos = o->unk034;

    func_80178134(22, pos, 100, 128);
    func_80178134(31, pos, 50, 128);
}

void func_801AAB88(Obj *o) {
    f32 *pos = o->unk034;

    func_801B7764(pos, 5, 19);
    func_80178134(31, pos, 100, 128);
}

void func_801AABD0(Obj *o) {
    func_801B362C(o, D_8029F43C, 10, 1.8f);
}

/* Character-identical to func_801AABD0; they really are two functions. */
void func_801AAC00(Obj *o) {
    func_801B362C(o, D_8029F43C, 10, 1.8f);
}

/* b is a real local: the ROM keeps &D_80290300 in one register and reaches
 * flags, +0xC and +0x30 off it. Spelling the three references straight off the
 * symbol folds each %lo back into its own instruction and comes out one word
 * long, because combine only declines the fold when a single pseudo has more
 * than one use -- and three references to three different members are three
 * pseudos with one use each. */
void func_801AAC30(Obj *o) {
    Blk *b;

    if (D_802900C8 == o) {
        func_80173F6C(1);
        b = &D_80290300;
        D_8028FAC8.unk00 = b->unk00C;
        D_8028FAC8.unk08 = b->unk030;
        b->flags = b->flags & ~0x4000;
        func_801743A8(2, 1);
    }
    func_801B362C(o, D_8029F460, 10, 1.8f);
    func_80178134(0x88, o->unk034, 0xFF, 0x28);
}

void func_801AACD4(Obj *o) {
    if (func_80147000(10) < 5) {
        if (D_801E7531 == 13) {
            if (func_80147000(10) < 5) {
                func_80178134(2, o->unk034, 0x50, 0x96);
            }
        }
        func_801B7494(o->unk034, 1, 2.0f);
    }
}

void func_801AAD50(Obj *o) {
    Obj *p = func_801B66D4(0xB, o->unk040, D_801ED3C4, 0, 0);

    if (p != NULL) {
        p->unk111 = 2;
        p->unk100 = p->unk100 * 3;
        p->unk102 = p->unk102 * 3;
        p->unk024 = 0;
        p->unk0E6 = 0;
        p->unk116 = p->unk116 * 3;
        p->unk114 = p->unk114 * 3;
    }
}

void func_801AADDC(void) {
    func_801AA8D4();
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801AADFC.s")

s32 func_801AAFC8(Obj *o) {
    f32 len;

    if (o->unk164 == NULL) {
        len = sqrtf(o->unk060 * o->unk060 + o->unk068 * o->unk068);
        if (len != 0.0f) {
            o->unk060 = o->unk060 * ((len + D_801F03B8[o->kind].unk00) / len);
            o->unk068 = o->unk068 * ((len + D_801F03B8[o->kind].unk00) / len);
        }
    }
    return 0;
}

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

s32 func_801AC2F4(Obj *o) {
    NodeJ *p;

    if (D_801E7531 == 13) {
        if (o->unk040[0] < D_801F1A78) {
            o->unk02C = 1;
        }
    }
    for (p = D_80299250.sentinel.prev; p != &D_80299250.sentinel; p = p->prev) {
        if (func_801B5F74(o->unk008, p, 0) != 0) {
            return 1;
        }
    }
    return 0;
}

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

/* n->unk164 is loaded once and compared against both addresses, which are
 * hoisted into $s4/$s3 because the loop contains a call. */
void func_801AE244(void) {
    Obj *n;
    Obj *next;

    for (n = D_8029F210.sentinel.prev; n != &D_8029F210.sentinel; n = next) {
        next = n->prev;
        if (n->unk164 == D_802902D8 || n->unk164 == D_8029F978 ||
            D_801E7531 == 0x1C) {
            func_801A8EF8(n);
        }
    }
}

void func_801AE2E8(s16 arg0, f32 *arg1, u8 *arg2) {
    Obj *p = func_801B66D4(arg0, arg1, arg2, 0, 0);

    if (p != NULL) {
        p->unk11C = 0xF;
        p->unk11A = 0xF;
        p->flags = p->flags | 1;
        p->unk034[1] = p->unk034[1] - D_8010B544;
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A8E30/func_801AE348.s")
