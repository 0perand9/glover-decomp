/*
 * vram 0x8011C7F0-0x8012ACC0 (0xE4D0 bytes, 48 functions), -O2.
 *
 * Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
 * had no translation unit at all; nothing here is decompiled yet, so the
 * value of the file is the boundary. Method and oracles:
 * notes/MAIN_CARVE.md.
 *
 * rodata run 9: 0x80100DC0-0x80101890. First literal 0x80100DE4 (= pair +
 * 0x24), last one referenced from this text range 0x8010188C. Nothing
 * outside 0x8011C7F0-0x8012ACC0 references into the run, and no function in
 * this object references outside it. NOT claimed in glover.yaml yet:
 * the run still sits in main_rdata, and the first function matched
 * here that needs a literal will have to split it out.
 *
 * LOWER boundary 0x8011C7F0 -- PAD. The RSP boot blob ends at 0x8011C7EC with one zero word of padding.
 * That word is NOT a delay slot -- 0x8011C7E4 is a `j` and 0x8011C7E8 is
 * its slot -- so check_boundaries.py's SLOT caveat does not apply.
 * Independently, the blob's end address is spelled out by matching C: see
 * code_8011AB30.c's upper-seam note.
 *
 * UPPER boundary 0x8012ACC0 -- FILL. jr $ra at 0x8012ACB0, delay slot 0x8012ACB4, then two words at
 * 0x8012ACB8 reading "INK 4.20" -- the LINK 4.20 version banner of the
 * Windows-hosted linker that laid this fill.
 *
 * The largest object in the blob: 0xE4D0 bytes, 48 functions. Run 9 is
 * correspondingly the largest run at 0xAD0 bytes and 416 distinct
 * literals.
 */
#include "common.h"

typedef struct Tile Tile;

/* Fog, Sprite, ObjB, ObjC and ListC are the layouts src/code_801425D0.c and
 * src/code_8014A5C0.c already recovered and match against; only the members
 * this object actually reaches are named here, the rest is padding at the
 * established offsets. Contradicting a sibling's layout is not an option, so
 * these are copied rather than re-derived. */
typedef struct Fog {
    /* 0x00 */ u8  r;
    /* 0x01 */ u8  g;
    /* 0x02 */ u8  b;
    /* 0x03 */ u8  enable;
    /* 0x04 */ s16 min;
    /* 0x06 */ s16 max;
} Fog;

typedef struct Sprite {
    /* 0x00 */ u8    pad00[0x34];
    /* 0x34 */ Tile *unk34;
    /* 0x38 */ u8    pad38[0xC];
} Sprite; /* 0x44 */

typedef struct ObjB {
    /* 0x00 */ struct ObjB *next;
    /* 0x04 */ u8     pad04[0x20];
    /* 0x24 */ Tile  *unk24;
    /* 0x28 */ Sprite unk28;
    /* 0x6C */ u8     pad6C[8];
} ObjB; /* 0x74 */

typedef struct ObjC {
    /* 0x00 */ struct ObjC *next;
    /* 0x04 */ u8 pad04[0x6C];
} ObjC; /* 0x70 */

typedef struct ListC {
    /* 0x00 */ ObjC head;
    /* 0x70 */ s32  count;
} ListC;

extern ListC D_8028F350;
extern Fog   D_801ED400;
extern s16   D_801E753C;

/* Unlinks the node, destroys its payload and frees it. Declared `void *` here
 * exactly as src/code_8014A5C0.c declares it, because this object passes it
 * two different pointer-to-pointer types. */
void func_80141720(void *p);
/* Resets D_8028F350 to an empty circular list; decompiled and byte-exact in
 * src/code_8014A5C0.c. */
void func_8014A9FC(void);
/* __inline in src/code_8014A5C0.c, which also emits the out-of-line copy this
 * object calls. */
void func_8014AAB8(ObjB *node);
void func_801C0A2C(s32 arg0, s32 arg1);
s32  func_801C0B00(s32 arg0);

/* Defined further down this same object. */
void func_8011C810(void);
void func_8011CD50(s32 arg0);

/* The 0x1C-byte save slot src/code_80132940.c recovered, six of them at
 * D_801EAA44. Every offset that file names is unchanged (unk00/01/02 at 0-2,
 * unk0C, unk10) and the size is still 0x1C; this object reaches three more
 * members inside what that file left as padding, so pad03[9] is split into
 * one filler byte plus the words at +4 and +8, and pad11[11] into unk11 plus
 * ten. Widths from the opcodes: `lw` and a signed `srav` on +4 and +8, `lbu`
 * on +0x11. The member offsets themselves are NOT proved by the codegen --
 * the ROM reaches them as %lo(D_801EAA44 + k), which assembles identically
 * whether the source said a member or a separate scalar. */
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
    /* 0x12 */ u8  pad12[10];
} SaveSlot; /* 0x1C */

extern SaveSlot D_801EAA44[];
/* s16 in src/code_80132940.c, which indexes the same array with it. */
extern s16 D_801EAB24;
/* s32 in src/code_80180A80.c and src/code_80139D70.c, both of which also
 * mask single bits out of it. */
extern s32 D_80297BEC;
/* `lb` at this object's reference. Across the ROM the symbol is reached by
 * lb, lbu and sb, which one s8 explains on its own -- force_to_mode rewrites
 * the sign-extend to a zero-extend wherever only the low bits survive -- so
 * there is no u8 alias to invent. */
extern s8 D_801E7533;

/* The one-time and per-restart subsystem init runs. Every call site passes no
 * argument and ignores the result. */
void func_8014A9D8(void);
void func_80188F90(void);
void func_80188FB4(void);
void func_801A6820(void);
void func_8014ABEC(void);
void func_8015C758(void);
void func_801A8E30(void);
void func_801B4010(void);
void func_8018A9D0(void);
void func_80179EAC(void);
void func_801B9140(void);
void func_8018E6F8(void);
void func_8018E5F0(void);
void func_8018B3D8(void);
void func_8012ACC0(void);
void func_8018B3B8(void);
void func_801BAF6C(void);
void func_801B87C4(void);
void func_801B7B40(void);
void func_801779F0(void);

/* Widths read off the opcodes at every reference in the ROM, not guessed:
 * D_8028FBF8 is only ever reached by `lh`/`sh` (6 stores, 2 loads) and
 * D_802901E0 only by `lw`/`sw` (7 references). */
extern s16 D_8028FBF8;
extern s32 D_802901E0;

/* The current level/stage index. `lb` at every reference, and already
 * declared s8 in code_80139D70.c and code_8019A990.c, which compare it
 * against 0x2E and 0x2F. */
extern s8 D_801E7531;

/* Takes the level index as an ordinary int: the two callers below both load
 * D_801E7531 with a sign-extending `lb` and pass it with no mask, so the
 * parameter cannot be narrower than the sign-extended value. */
void func_8011FF40(s32 level);

void func_8011C7F0(void) {
    func_8011C810();
}

/* Drains D_8028F350 and re-heads it. `next` has to be read before the node is
 * freed, and `n` is the object's only address-taken local: it lands at
 * frame-vars offset 0 (0x10($sp), immediately above the four-word outgoing
 * argument area), which is why its address is rematerialised as
 * `addiu $a0,$sp,0x10` rather than being kept in a callee-saved register --
 * for an object at vars+0 expand_expr's ADDR_EXPR case returns the bare
 * virtual-stack-vars REG and no pseudo is ever allocated. */
void func_8011C810(void) {
    ObjC *n;
    ObjC *next;

    for (n = D_8028F350.head.next; n != &D_8028F350.head; n = next) {
        next = n->next;
        func_80141720(&n);
    }
    func_8014A9FC();
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8011C870.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8011C8F4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8011CAF8.s")

/* The chained assignment is the ROM's own store order, not a choice: cc1
 * evaluates `a = b = c = 0` right to left, so the three `sb $zero` come out at
 * +2, +1, +0, which is what the ROM has. Three separate statements in source
 * order would emit r, g, b. */
void func_8011CCF0(void) {
    D_801ED400.r = D_801ED400.g = D_801ED400.b = 0;
    D_801E753C = 300;
    func_801C0A2C(1, 1);
    while (func_801C0B00(1) != 0) {
    }
    func_8011CD50(1);
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8011CD50.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8011D88C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8011DF60.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8011E51C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8011EAB8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8011F9F4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8011FB8C.s")

/* Store order is not a guess: sched1 makes every memory write depend on every
 * pending read and write with no aliasing test, so stores never reorder among
 * themselves and the emitted `sh` before `sw` is the original's order. */
void func_8011FD64(void) {
    D_8028FBF8 = 0;
    D_802901E0 = 15;
}

/* The same 21-call init run as func_8011FE48 below, with one extra call at
 * the end. The two are a genuine source duplicate pair rather than one
 * calling the other: both open-code the whole run, and the only difference in
 * the ROM is the trailing `jal func_8014A9FC`. */
void func_8011FD80(void) {
    func_8014A9D8();
    func_80188F90();
    func_80188FB4();
    func_801A6820();
    func_8014ABEC();
    func_8015C758();
    func_801A8E30();
    func_801B4010();
    func_8018A9D0();
    func_80179EAC();
    func_801B9140();
    func_80179EAC();
    func_8018E6F8();
    func_8018E5F0();
    func_8018B3D8();
    func_8012ACC0();
    func_8018B3B8();
    func_801BAF6C();
    func_801B87C4();
    func_801B7B40();
    func_801779F0();
    func_8014A9FC();
}

void func_8011FE48(void) {
    func_8014A9D8();
    func_80188F90();
    func_80188FB4();
    func_801A6820();
    func_8014ABEC();
    func_8015C758();
    func_801A8E30();
    func_801B4010();
    func_8018A9D0();
    func_80179EAC();
    func_801B9140();
    func_80179EAC();
    func_8018E6F8();
    func_8018E5F0();
    func_8018B3D8();
    func_8012ACC0();
    func_8018B3B8();
    func_801BAF6C();
    func_801B87C4();
    func_801B7B40();
    func_801779F0();
}

/* 0x5C is the sprite's own tile pointer -- ObjB's Sprite sits at 0x28 and its
 * Tile * at 0x34 -- so this drops the sprite's tile and then the node's. */
void func_8011FF08(ObjB *node) {
    func_8014AAB8(node);
    func_80141720(&node->unk28.unk34);
    func_80141720(&node->unk24);
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8011FF40.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_80120A90.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_80120D18.s")

void func_80121FCC(void) {
    func_8011FF40(D_801E7531);
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_80121FF4.s")

/* Byte-for-byte the same body as func_80121FCC above; two distinct entry
 * points onto the same one-line call exist in the ROM. */
void func_80122D68(void) {
    func_8011FF40(D_801E7531);
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_80122D90.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_80122F9C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_801230A8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_80123514.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_801246AC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_80124F2C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_80124FF8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_80125040.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8012519C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_80125294.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_80125794.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8012643C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8012801C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_801282BC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8012860C.s")

/* A gate on the currently selected save slot. The single result variable is
 * the ROM's own shape, not a convenience: $a2 is zeroed once in the delay
 * slot of the first branch, every failure path reaches one `jr $ra` /
 * `addu $v0,$a2,$zero`, and the two success points only set $a2 to 1. The
 * 0x1C stride appears as the ((i << 3) - i) << 2 that src/code_80132940.c
 * already proved for this array. */
s32 func_80128D34(void) {
    s32 ret;
    s32 shift;

    ret = 0;
    if (D_80297BEC & 0x2000000) {
        ret = 1;
    } else if (D_801EAA44[D_801EAB24].unk11 != 0) {
        shift = (D_801E7533 - 1) * 5;
        if ((D_801EAA44[D_801EAB24].unk04 >> (shift + 4)) & 1) {
            ret = 1;
        } else if (((D_801EAA44[D_801EAB24].unk08 >> shift) & 1) &&
                   ((D_801EAA44[D_801EAB24].unk08 >> (shift + 1)) & 1) &&
                   ((D_801EAA44[D_801EAB24].unk08 >> (shift + 2)) & 1)) {
            ret = 1;
        }
    }
    return ret;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_80128DF8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_80128F0C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_80128F74.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_80129AFC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8012A738.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8012A77C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8012A850.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8012ABFC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8011C7F0/func_8012AC54.s")
