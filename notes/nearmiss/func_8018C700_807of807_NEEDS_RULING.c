/* func_8018C700 (src/code_8018B310.c) -- BYTE-EXACT, HELD FOR A RULING.
 *
 * SCORE: tools/try_match.sh '-O2 -G0': 807/807, FULL MATCH. LINKED: with the
 * patch beside this file applied (both functions, the header and
 * src/code_80150110.c) `make verify` reports the ROM byte-for-byte and the
 * file has no pragma left.
 *
 * What it does: takes power-up `arg0` for `arg1` frames (see the comment the
 * patch puts at the function).

 * WHAT NEEDS THE RULING (the same two declarations for both functions of
 * this file that are still pragmas; the patch beside this file,
 * code_8018B310_two_functions_NEEDS_RULING.patch, is the whole change and
 * was linked on top of 8dc16ea: `make verify` IDENTICAL, and `make objcheck`
 * shows src/code_80150110.c's object unchanged):
 *
 *   include/variables.h   extern s32 *D_8028FBB0;  extern s32 *D_8028FBB4;
 *                     ->  extern s32 *D_8028FBB0[2];
 *                         extern s32 *D_802902D0;  extern s32 *D_802902D4;
 *                     ->  extern s32 *D_802902D0[2];
 *   src/code_80150110.c   the four assignments respelled [0]/[1] (-O0 file,
 *                         byte-neutral).
 *
 * They are the four places Glover's shin materials keep their palette words:
 * func_80150110 stores to the first of each pair for the material named
 * "GShinL" and to the second for "GShinR". In this file (X0 = the pair at
 * 0x802902D0, Y0 = the pair at 0x8028FBB0; local names only because the tree's
 * header still declares the four scalars):
 *
 * (1) D_802902D0 IS AT OFFSET 0 OF AN AGGREGATE. Two sites, func_8018D39C
 *     0x8018D698..0x8018D6DC and func_8018C700 0x8018C914..0x8018C958, are
 *         if (p0 != NULL) *p0 = v;   if (p1 != NULL) *p1 = v;
 *     and the ROM loads p0 TWICE (for the test and again for the store) and
 *     p1 once. With two pointer variables both loads of p0 are the same
 *     (mem (symbol_ref)), cse merges them, and the function is 605
 *     instructions for 607 (measured). With an array, expand_expr puts an
 *     element's address in a pseudo when the element is read for the test
 *     (memory_address) and not when the pointer is the target of a store
 *     (EXPAND_SUM); cse's find_best_addr folds an address back to the constant
 *     only `if (GET_CODE (addr) != REG ...)`, so the test's (mem (reg)) at
 *     offset 0 is never rewritten and never meets the store's
 *     (mem (symbol_ref)), while at offset 4 the address is (plus reg 4), is
 *     folded by cse2, and the two loads merge. Read from the .rtl/.cse dumps
 *     of this body. No store stands between the two loads of p0 (only a load
 *     of D_8028FBB8), so invalidation is excluded.
 * (2) D_8028FBB0 IS A MEMBER OF AN AGGREGATE (func_8018C700 only; this
 *     function is byte-identical either way). In case 3 the load of the
 *     pointer at 0x8018C8EC stands behind the store to D_802902D8.unk28 at
 *     0x8018C8E8. A scalar at a fixed address is exempt from a store to a
 *     structure member through a register (true_dependence) and sched1 moves
 *     its load to the head of the block: 801/807 in the best of all 24 orders
 *     of the case's four statements. An array element is not exempt: 807/807.
 * What the ROM does not show is the extent: that each aggregate is exactly
 * the pair. That is read from func_80150110 (L and R of one material) and
 * from src/code_80165340.c, where the two skin textures these words come
 * from are already `D_8028FBB8[2]`.
 *
 * This is the forbidden list's "declaring a scalar as an array" in form, so
 * it is held; in substance it is the SeqList case (a member shown by codegen
 * the scalar cannot give, the alternative mechanism excluded).
 *
 * ALSO IN THIS BODY, and in my reading not in need of a ruling, but named:
 *  - func_8018C584 becomes non-static `__inline` (it is `static __inline`
 *    below only so that this file scores one function): the ROM has it out
 *    of line at 0x8018C584 and open-coded here four times (0x8018C9F8,
 *    0x8018CB40, 0x8018CF0C / 0x8018D050, 0x8018D214).
 *  - its two turn-to-face arms store through `a->unk78.y` where the landed
 *    out-of-line body names the two globals: the open-coded copies cross-jump
 *    the arms' tails into one call and one store (0x8018CC3C), which two
 *    different lvalues do not allow (832 instructions for 807). The
 *    out-of-line copy is byte-identical with either (linked).
 *
 * MEASURED ALTERNATIVES (built / LCS of 807): the globals named in
 * func_8018C584's arms 832 / 786; `default` first 927 with the out-of-line
 * copy counted; D_8028FBB0/B4 as scalars 807 / 805 (801 words, every order
 * of case 3's statements).
 */
#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

void func_8018B650(void);
void func_8018BFA4(void);
void func_8018D39C(s32 arg0);
void func_8018E260(s32 points);
s32  func_80139CA0(u8 *name);
void func_80151FD0(struct ActSkel **dst, s32 handle, u8 *name, s32 arg3);

extern u8 *D_801EFD08[];
extern s16 D_801EFD60;
extern s16 D_801EFD62;
extern s16 D_801EFDB4;
extern s16 D_801EFDB6;
extern s16 D_801EFDB8;
extern f32 D_801EFDA4[];
/* The HUD sprite src/code_8014A5C0.c and src/code_8011C7F0.c call ObjB
 * D_80289320; func_8018B650 reads its position's x and y (0x8028932C, +0xC). */
extern Spr D_80289320;
int abs(int x);
void func_8014E8B4(s32 arg0, s32 arg1, s32 count, s32 arg3);
void func_8018DF4C(void);
void func_8018DFAC(Vec3f *pos, s16 arg1, s16 arg2);
void func_8018C700(s32 arg0, s32 arg1);
void func_801B7764(Vec3f *pos, s32 arg1, s32 arg2);

/* src/code_8011C7F0.c's layouts. D_801EAA44[D_801EAB24] is the current save
 * slot, unk11 its difficulty; D_801E7500[] is indexed by difficulty and unk02
 * is the score per extra life. */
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
    /* 0x14 */ s32 unk14;
    /* 0x18 */ s16 unk18;
    /* 0x1A */ s16 unk1A;
} SaveSlot; /* 0x1C */

typedef struct Difficulty {
    /* 0x00 */ u8  unk00;
    /* 0x01 */ u8  unk01;
    /* 0x02 */ s16 unk02;
} Difficulty; /* 0x04 */

/* The HUD meters of src/code_8014A5C0.c; [3] is the lives readout. */
typedef struct Meter {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ s32 unk04;
    /* 0x08 */ s32 unk08;
    /* 0x0C */ s32 unk0C;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ struct Entry *unk14;
} Meter; /* 0x18 */

extern SaveSlot   D_801EAA44[];
extern Difficulty D_801E7500[];
extern Meter      D_80284DC0[];

/* Three separate registries live in this object, all the same circular
 * doubly-linked shape code_80188F90 and code_8018A9D0 recovered byte-exact:
 * the List's own first two words are the sentinel's links, so (Node *)&list
 * is a usable node and the list is never empty-pointer-checked.
 *
 * The sentinel has to be declared as the whole Node rather than a two-word
 * stub, because `count` sits at the far end of it and the ROM reaches the
 * sentinel address by subtracting the count's offset from the count's own
 * address -- the "-0x100" at 0x8018B33C and the "-0xD8" at 0x8018B3E0. That
 * negative addiu only appears if the two are members of one object, so that
 * cse can treat the sentinel's address as a related value of the count's. */

/* --- registry B: node 0x100 bytes, count at +0x100 ----------------------- */
typedef struct NodeB {
    /* 0x000 */ struct NodeB *prev;
    /* 0x004 */ struct NodeB *next;
    /* 0x008 */ f32 unk08;
    /* 0x00C */ u8  unk0C;          /* index into D_801EFD08 */
    /* 0x00D */ u8  unk0D;
    /* 0x00E */ s16 unk0E;
    /* 0x010 */ s16 unk10;          /* collect/respawn timer, func_8018BFA4 */
    /* 0x012 */ s16 unk12;
    /* 0x014 */ Actor act;          /* func_801627AC is its destructor */
    /* 0x0F8 */ f32 unkF8;
    /* 0x0FC */ s16 unkFC;
    /* 0x0FE */ u8  padFE[2];
} NodeB; /* 0x100: the func_8013FCDC size, func_8018DD54 */

typedef struct ListB {
    /* 0x000 */ NodeB sentinel;
    /* 0x100 */ s32 count;
} ListB;

extern ListB D_80299290;

/* --- registry C: node 0xD8 bytes, count at +0xD8 ------------------------- */
/* The groups src/code_80182090.c (Group/Node2) and src/code_80165340.c
 * (ONode/INode) walk: each carries an inner list whose sentinel is the two
 * words at +8, and every inner element holds a sprite whose position is the
 * element's position (+0x24 = unk18.unk0C). */
typedef struct NodeCSub {
    /* 0x00 */ struct NodeCSub *prev;
    /* 0x04 */ struct NodeCSub *next;
    /* 0x08 */ f32 unk08;           /* fall speed: lwc1/swc1 0x8 throughout func_8018B650 */
    /* 0x0C */ u8  pad0C;
    /* 0x0D */ s8  unk0D;
    /* 0x0E */ u8  unk0E;
    /* 0x0F */ u8  unk0F;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ f32 unk14;
    /* 0x18 */ Spr unk18;
    /* 0x50 */ f32 unk50;
    /* 0x54 */ u8  unk54[0x54];
    /* 0xA8 */ f32 unkA8;           /* squared distance from the camera, swc1 at 0x8018B744 */
} NodeCSub;

typedef struct NodeC {
    /* 0x00 */ struct NodeC *prev;
    /* 0x04 */ struct NodeC *next;
    /* 0x08 */ NodeCSub *unk08;
    /* 0x0C */ NodeCSub *unk0C;
    /* 0x10 */ u8  pad10[0xB0];
    /* 0xC0 */ Vec3f unkC0;
    /* 0xCC */ f32 unkCC;
    /* 0xD0 */ u8  unkD0;
    /* 0xD1 */ u8  padD1;
    /* 0xD2 */ s16 unkD2;
    /* 0xD4 */ u8  padD4[4];
} NodeC;

typedef struct ListC {
    /* 0x00 */ NodeC sentinel;
    /* 0xD8 */ s32 count;
} ListC;

extern ListC D_802993A0;
extern WidgetDesc D_801EFD64[];
extern f32 func_8015B524(void *arg0, void *arg1, void *arg2, void *arg3);

/* --- registry D: node 0xB0 bytes, embedded in a bigger object at +8 ------ */
typedef struct NodeD {
    /* 0x00 */ struct NodeD *prev;
    /* 0x04 */ struct NodeD *next;
    /* 0x08 */ u8 unk08[0xA8];
} NodeD;

typedef struct ListD {
    /* 0x00 */ NodeD sentinel;
    /* 0xB0 */ s32 count;
} ListD;

typedef struct Owner {
    /* 0x00 */ u8 unk00[8];
    /* 0x08 */ ListD list;
} Owner;



typedef struct Pal {
    /* 0x00 */ u8  pad00[0x1C];
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 unk20;
} Pal;
struct ActCol {
    /* 0x000 */ u8  pad000[0x58];
    /* 0x058 */ Hit unk058[8];
};
extern Pal *D_8029F440[];
extern Pal *D_8028FBB8[2];
extern s32 *X0[2];
extern s32 *Y0[2];
extern ActBeh D_801ED8F0[];
extern Actor D_8029F5D8[];
extern s32 D_80297BEC;
extern s32 D_8029F460;
void func_8017797C(void);
void func_801B3BB8(s32 arg0);
void func_801B760C(Vec3f *v);
void func_801B362C(Actor *arg0, s32 arg1, s32 arg2, f32 arg3);

static __inline void func_8018C584(Actor *a, s32 idx, f32 scale) {
    if (a->unkC8 == NULL) {
        func_80151FD0(&a->unkC8, func_80139CA0(D_801EFD08[idx]), D_801EFD08[idx], 1);
        func_80142700(a, 0);
        a->unk28 = 0x10004;
        a->unk20 = idx + 1000;
        a->unk9C = D_801ED3D0;
        a->unkBC.x = scale;
        a->unkBC.y = scale;
        a->unkBC.z = scale;
        if (a == &D_8028FBD8.unk1F8 && D_8029F468.unk020.unkC8 != NULL) {
            a->unk78.y = func_801496C8(D_8029F468.unk020.unk78.y + 3.141592654);
        } else if (a == &D_8029F468.unk020 && D_8028FBD8.unk1F8.unkC8 != NULL) {
            a->unk78.y = func_801496C8(D_8028FBD8.unk1F8.unk78.y + 3.141592654);
        }
        func_8015C840(a);
    }
}

void func_8018C700(s32 arg0, s32 arg1) {
    s32 i;

    if (arg0 == 11 && D_8029F468.unk15C == 0.0f) {
        func_801B392C(5);
        *D_8029F438 = D_8029F440[5]->unk1C;
        *D_8029F96C = D_8029F440[5]->unk20;
        *D_8029F45C = D_8029F440[5]->unk1C;
        *D_8029FA5C = D_8029F440[5]->unk20;
        *D_8029F968 = D_8029F440[5]->unk1C;
        *D_8029F5D0 = D_8029F440[5]->unk20;
        D_8029F468.unk15C = 1.0f;
        D_8029F978.unkD0 = &D_801ED8F0[5];
        for (i = 0; i < 4; i++) {
            D_8029F5D8[i].unk26 = 0;
        }
        return;
    }
    if (arg0 > 0) {
        if (arg1 < 0) {
            D_80290188[5 + arg0] = arg1;
        } else if (D_80290188[5 + arg0] != 0) {
            D_80290188[5 + arg0] += arg1;
            return;
        } else {
            D_80290188[5 + arg0] = arg1;
        }
    }
    switch (arg0) {
    case -1:
        D_8029F978.unkCC->unk0D = 0xFF;
        for (i = 7; i < 13; i++) {
            func_8018D39C(i);
        }
        break;
    case 3:
        D_8028FBD8.unk4E8 = 0;
        D_802902D8.unk28 |= 0xC000;
        *Y0[0] = D_8028FBB8[1]->unk1C;
        *Y0[1] = D_8028FBB8[1]->unk1C;
        if (X0[0] != NULL) {
            *X0[0] = D_8028FBB8[1]->unk20;
        }
        if (X0[1] != NULL) {
            *X0[1] = D_8028FBB8[1]->unk20;
        }
        func_801B760C(&D_802902D8.unk34);
        func_80178134(0x92, &D_802902D8.unk34, 100, 200);
        break;
    case 4:
        D_8028FBD8.unk510 = 1;
        D_8028FBD8.unk514 = 0;
        D_8028FBD8.unk00 = 10;
        D_802902D8.unkD0->unk00 = 18.0f;
        func_80175388(&D_802902D8.unkD8->unk058[0].unk1C, 13.0f);
        D_802902D8.unkD8->unk058[0].unk18 = D_802902D8.unkD8->unk058[0].unk1C;
        func_801B760C(&D_802902D8.unk34);
        func_80178134(0x92, &D_802902D8.unk34, 100, 200);
        break;
    case 5:
        D_802902D8.unkD0->unk04 = 10.0f;
        D_802902D8.unkD0->unk0C = 10.0f;
        func_8018C584(&D_8028FBD8.unk2DC, arg0, 0.2f);
        func_801B760C(&D_802902D8.unk34);
        func_80178134(0x92, &D_802902D8.unk34, 100, 200);
        break;
    case 6:
        func_8018D39C(3);
        func_8018D39C(4);
        func_8018D39C(5);
        func_80167604(0x21);
        D_8028FBD8.unk50C = 0;
        D_802902D8.unkD0->unk04 = D_802902D8.unkD0->unk04 * 0.2;
        func_8018C584(&D_8028FBD8.unk3C0, 0, 0.2f);
        D_8028FBD8.unk3C0.unk2C = &D_802902D8;
        D_8028FBD8.unk3C0.unkBC.x = 0.15f;
        D_8028FBD8.unk3C0.unkBC.y = 0.05f;
        D_8028FBD8.unk3C0.unkBC.z = 0.15f;
        func_801B760C(&D_802902D8.unk34);
        func_80178134(0x92, &D_802902D8.unk34, 100, 200);
        break;
    case 12:
        if (D_8029F468.unk15C != 0.0f) {
            func_801B362C(&D_8029F978, D_8029F460, 8, 1.0f);
        }
        D_80297BEC &= ~0x80;
    case 7:
    case 8:
    case 9:
    case 10:
        func_8018D39C(11);
    case 11:
        if (D_8029F468.unk104 == 0) {
            func_801B392C(arg0 - 6);
            *D_8029F438 = D_8029F440[arg0 - 6]->unk1C;
            *D_8029F96C = D_8029F440[arg0 - 6]->unk20;
            *D_8029F45C = D_8029F440[arg0 - 6]->unk1C;
            *D_8029FA5C = D_8029F440[arg0 - 6]->unk20;
            *D_8029F968 = D_8029F440[arg0 - 6]->unk1C;
            *D_8029F5D0 = D_8029F440[arg0 - 6]->unk20;
        }
        D_8029F978.unk28 &= ~D_8029F978.unkD0->unk44;
        D_8029F978.unkD0 = &D_801ED8F0[arg0 - 6];
        D_8029F978.unk28 |= D_8029F978.unkD0->unk44;
        D_8029F978.unkD8->unk058[0].unk1C = D_8029F978.unkD0->unk48;
        D_8029F978.unkCC->unk0D = 0xFF;
        func_801B3BB8(arg0 - 6);
        if (D_801E7530[0].unk01 == 0x1C) {
            D_8029F978.unk70 = 1.0f;
        } else {
            D_8029F978.unk70 = D_8029F978.unkD0->unk18;
        }
        if (arg0 == 12) {
            for (i = 0; i < 4; i++) {
                D_8029F5D8[i].unk26 = 0;
            }
        } else {
            for (i = 0; i < 4; i++) {
                D_8029F5D8[i].unk26 = 100;
            }
        }
        break;
    case 13:
        func_801963AC();
        D_801EFCFC = 0;
        D_8029F978.unk28 = D_801ED8F0[D_8029F468.unk1F].unk44;
        func_8018D39C(14);
        if (func_8015C4C8() == 0) {
            D_8029F468.unk1A = 50;
        }
        func_8018C584(&D_8029F468.unk020, arg0, 0.2f);
        break;
    case 14:
        func_801963AC();
        D_801EFCFC = 0;
        D_8029F978.unk28 = D_801ED8F0[D_8029F468.unk1F].unk44;
        func_8018D39C(13);
        if (func_8015C4C8() == 0) {
            D_8029F468.unk1A = 50;
        }
        func_8018C584(&D_8029F468.unk020, arg0, 0.2f);
        break;
    case 0:
    case 1:
    case 2:
    default:
        for (i = 0; i < 3; i++) {
            if (i != arg0) {
                func_8018D39C(i);
            }
        }
        if (arg0 != 0) {
            func_8018C584(&D_8028FBD8.unk1F8, arg0, 0.2f);
        }
        D_80290188[22] = arg0;
        break;
    }
    if (D_8029F978.unkD0->unk30 == 0.0f) {
        D_8029F978.unkD4->unk18.f = 0.0f;
    }
}
