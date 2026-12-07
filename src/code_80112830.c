/*
 * vram 0x80112830-0x80114740 (0x1F10 bytes, 6 functions), -O2.
 *
 * Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
 * had no translation unit at all. Method and oracles:
 * notes/MAIN_CARVE.md.
 *
 * rodata run 4: 0x80100400-0x80100600. First literal 0x80100424 (= pair +
 * 0x24), last one referenced from this text range 0x801005DC. Nothing
 * outside 0x80112830-0x80114740 references into the run, and no function in
 * this object references outside it. Claimed in glover.yaml as
 * [0x80100400, 0x801005F8): the pair is the `#ident` lines below, and the
 * non-zero debris from 0x801005F8 to the next pair is an asm subsegment.
 *
 * LOWER boundary 0x80112830 -- FILL, the 0x0A00CCA8 word described as code_80110520.c's upper seam.
 *
 * UPPER boundary 0x80114740 -- FILL. jr $ra at 0x80114730, delay slot 0x80114734, then two words at
 * 0x80114738 reading "ength.__" -- the tail of _tcslen/wcslen next to
 * __imp_.
 */
#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* The head of this object's .rodata run: the unreferenced "$Revision:"
 * pair every source file in this ROM emits, as the two `#ident` lines it
 * came from (see src/code_8010E0D0.c). They have to stay ahead of
 * everything in this file that emits rodata. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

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

/* The actor's graphics chain, src/code_8010E0D0.c's spelling of it. */
typedef struct GfxB {
    /* 0x00 */ u8    pad00[0x32];
    /* 0x32 */ u16   unk32;
} GfxB;

typedef struct ActSkel {
    /* 0x00 */ u8    pad00[0xC];
    /* 0x0C */ GfxB *unk0C;
} GfxA;

/* The save slot as src/code_8011C7F0.c recovered it. */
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

extern u8       D_80092030[];
extern u8       D_800B7830[];
extern s32      D_801E5894;
extern s32      D_801E58A4;
extern s32      D_801E64C8;
extern s32      D_801E65B0;
extern s32      D_801E650C[];
extern f32      D_801E6598;
extern s32      D_801E660C;
extern f32      D_801E6614[4];
extern s32      D_801F6128[];
extern s32      D_801E6608;
extern u8       D_801E662C;
extern SaveSlot D_801EAA44[];
extern u8       D_801F1CD4[0x10];
extern s32      D_801F21A8;
extern s32      D_801F6C88;
extern ObjB     D_801F9208;

void func_8010E558(void);
void func_8010E560(void);
void func_8010F0B8(s32 n);
void func_8010EBE8(void);
void func_8010F23C(s32 n);
void func_8011F9F4(void);
void func_8011FF40(s32 level);
void func_8012BEE0(void);
void func_8014A50C(ObjB *o, char *name, s32 x, s32 y, s32 depth, s32 arg5);
void func_801BB9AC(s32 arg0, s32 arg1);
s32  func_80112F80(MenuInput *arg0, State *arg1);

void func_80112830(void) {
    func_80145680(0);
    D_801EC7F0 = 0;
    func_8014ABEC();
    if (D_801F9208.unk24 == NULL) {
        func_8014A50C(&D_801F9208, "glob01.bmp", 0x69, 0x3C, 0, 1);
        D_801F9208.unk70 = D_801F1CD4;
        D_801F9208.unk6C = 0;
    }
    D_801E65B0 = 1;
    D_801ED3BC = 1.0f;
}

/* Sets up the title screen: four "newwave.ndo" banners built by hand (the
 * calls func_8010EEF8 makes, with a name of their own for the allocation and
 * no quaternion pass), the glove as the fifth foreground actor, and the four
 * swing slots. The banners are shifted sideways by D_801E660C. */
s32 func_801128C8(MenuInput *arg0, State *arg1) {
    func_8010E560();
    D_801E65B0 = 1;
    arg1->cur = 1;
    D_801F6128[4] = 1;
    D_801E650C[0] = 1;
    D_801E650C[1] = 2;
    D_801E650C[2] = 0;
    D_801E650C[3] = 3;
    D_801E6614[0] = 0.0f;
    D_801E6614[1] = 0.0f;
    D_801E6614[2] = 0.0f;
    D_801E6614[3] = 0.0f;
    D_80269F40[0] = func_8013FCDC(0xE4, 1, "TitA1");
    func_80142928(D_80269F40[0], "newwave.ndo", -15.0f, -30.0f, 400.0f, 0);
    D_80269F40[0]->unk78.z = 3.14f;
    D_80269F40[0]->unk78.y = 0.0f;
    D_80269F40[0]->unk78.x = -0.2f;
    D_80269F40[0]->unk26 = 0xFF;
    D_80269F40[0]->unkC8->unk0C->unk32 |= 2;
    func_80142700(D_80269F40[0], 4);
    func_80133998(D_80269F40[0], 0, 1, 1, 1.0f);
    D_80269F40[1] = func_8013FCDC(0xE4, 1, "TitA1");
    func_80142928(D_80269F40[1], "newwave.ndo", -15.0f, 35.0f, 400.0f, 0);
    D_80269F40[1]->unk78.z = 3.14f;
    D_80269F40[1]->unk78.y = 0.0f;
    D_80269F40[1]->unk78.x = -0.2f;
    D_80269F40[1]->unkBC.y = 0.6f;
    D_80269F40[1]->unk26 = 0xFF;
    D_80269F40[1]->unkC8->unk0C->unk32 |= 2;
    func_80142700(D_80269F40[1], 4);
    func_80133998(D_80269F40[1], 0, 1, 1, 0.8f);
    D_80269F40[2] = func_8013FCDC(0xE4, 1, "TitA1");
    func_80142928(D_80269F40[2], "newwave.ndo", -15.0f, 95.0f, 400.0f, 0);
    D_80269F40[2]->unk78.z = 3.14f;
    D_80269F40[2]->unk78.y = 0.0f;
    D_80269F40[2]->unk26 = 0xFF;
    D_80269F40[2]->unkC8->unk0C->unk32 |= 2;
    func_80142700(D_80269F40[2], 4);
    func_80133998(D_80269F40[2], 0, 1, 1, 1.1f);
    D_80269F40[3] = func_8013FCDC(0xE4, 1, "TitA1");
    func_80142928(D_80269F40[3], "newwave.ndo", -15.0f, -90.0f, 400.0f, 0);
    D_80269F40[3]->unk78.z = 3.14f;
    D_80269F40[3]->unk78.y = 0.0f;
    D_80269F40[3]->unk26 = 0xFF;
    D_80269F40[3]->unkC8->unk0C->unk32 |= 2;
    func_80142700(D_80269F40[3], 4);
    func_80133998(D_80269F40[3], 0, 1, 1, 1.1f);
    D_801EC860 = 4;
    func_8010EEF8("newglove.ndo", 325.0f, 396.0f, 550.0f, 0.0f, 3.5f, 0.0f, 1.0f, 1.0f, 1.0f, 0xFF);
    func_80142700(D_80269F40[4], 4);
    func_80133998(D_80269F40[4], 0, 0, 0, 1.0f);
    func_80133998(D_80269F40[4], 3, 0, 1, 1.0f);
    func_80133998(D_80269F40[4], 2, 1, 1, 1.0f);
    D_80269F40[0]->unk34.x += D_801E660C;
    D_80269F40[1]->unk34.x += D_801E660C;
    D_80269F40[2]->unk34.x += D_801E660C;
    D_80269F40[3]->unk34.x += D_801E660C;
    func_8010F0B8(4);
    D_801E6598 = 0.0f;
    func_80112F80(arg0, arg1);
    func_8010E560();
    func_80155AE4("inittitlewait");
    return 1;
}

s32 func_80112E18(MenuInput *arg0, State *arg1) {
    if (D_801E64C8 == 0) {
        func_8010F23C(4);
        if (D_801E58A4 == 9 || D_801E58A4 == 12) {
            D_801E5894 = 1;
        }
        func_8010E558();
        func_80112F80(arg0, arg1);
        return 0;
    }
    /* Nested, not one && chain: fold would merge the 3 and 4 tests into a
     * range check, and the ROM compares 3, 4 and 2 one at a time. */
    if (D_801E58A4 != 3) {
        if (D_801E58A4 != 4) {
            if (D_801E58A4 != 2) {
                func_80155A44("donttitleweair");
                func_8012C2B0(D_80092030, 0, 0x25800);
                func_8012C2B0(D_800B7830, 0, 0x25800);
            }
        }
    }
    func_8010F94C();
    D_801E65B0 = 1;
    if (arg1->items[arg1->cur].unk0C != NULL && D_801F6C88 != 0) {
        arg1->items[arg1->cur].unk0C();
        return 0;
    }
    return 1;
}

s32 func_80112F58(void *arg0, void *arg1) {
    func_80112F80(arg0, arg1);
    D_801E6608 = 0;
    return 1;
}

/* The title menu's per-frame draw and input: the four entries, the banners'
 * sway, the idle timeout into the demo.
 *
 * ASSEMBLER RULES: byte-exact only with tools/fixup_asm.py's passes 0c and
 * 0d.  At each of the four selected-entry alphas cc1 writes
 *     bc1fl / mul.s A (annulled slot) / j / mul.s B (slot) / $L: mul.s C
 * and the ROM has
 *     mul A / bc1fl / nop / NOP / mul B / j / nop / $L: NOP / mul C
 * The first is pass 0c's pad behind the emptied `bc1fl` slot (0x801137E8,
 * 0x801139C8, 0x80113BAC, 0x80113D90), the second pass 0d's pad behind the
 * multiply hoisted out of the `j` (0x801137F8, 0x801139D8, 0x80113BBC,
 * 0x80113DA0).  Without either the function is 1409 instructions for 1417;
 * with pass 0c alone, 1413.
 *
 * What the ROM decided (each measured with the tool as it stands, LCS/1417):
 *  - the selected entry's brightness is `D_801E65D8[i] / 255` in all four
 *    arms, not `[0]`..`[3]`: 1374 against 1124. cse folds the index inside
 *    each `if (i == k)` (the ROM's absolute `lw %lo(D_801E65D8 + 4k)`), but
 *    the address pseudos they leave behind are loop.c movables: with them
 *    D_801E65D8's address has savings 5 and life 5, which at the threshold
 *    it meets (61 less 3 for each of the four moved before it) is
 *    49 * 25 = 1225 against the loop's 1191 insns, so it is moved and the
 *    clamps get the walking pointer in $s5. With constant indices it has
 *    savings 2 and stays. One more move is also what keeps 3.14 in the loop
 *    (life 88 at threshold 10 or 13); it is then loaded there into $f20,
 *    and the 0.0f sits in $s7 (`mtc1 $s7,$f14` at every compare with zero),
 *    as the ROM has both. (.loop: "Insn 447: regno 252 (life 5), move-insn
 *    savings 5 moved", "Insn 2611: regno 1192 (life 88) ... not desirable".)
 *  - every entry's y is `i * 35 + K` (53, 63, 73, 83), in the dim arms too:
 *    1382 against 1374 with the literals 53/98/143/188 there. In the dim
 *    arms cse folds all four sums to constants in pseudos. loop.c moves the
 *    first two out of the loop (life 79 at thresholds 43 and 19), where they
 *    get no register and are rebuilt at the call, last (`addiu $a1,$zero,
 *    0x35` at 0x8011335C, 0x62 at 0x80113480); by the last two the
 *    threshold is 13 (79 * 13 < 1191) and they stay where the sum was
 *    computed, ahead of the alpha (0x801134EC, 0x80113614). A literal is
 *    loaded last in all four. In the lit arms cse has lost `i` by then (its
 *    path is ten branches long) and the sum is the ROM's
 *    `addiu $a1,$t0,K` off the i * 35 induction variable.
 *  - the two clamps test `D_801E65C8[i] < D_801E65D8[i]` and `>` with the
 *    target on the left: 1395 against 1382. The later of the two loads is
 *    the giv loop.c reduces first, and the ROM steps D_801E65D8's pointer
 *    ahead of D_801E65C8's (0x801140E8, 0x80114108).
 *  - both clamps have an `else` that stores the target, so the second undoes
 *    the first's step: the ROM's own logic.
 *  - `(s32)arg1->cur > 0` is a signed test (blez at 0x801143A8), as
 *    func_801170DC's and func_801190BC's are.
 *  - D_801F69D0 is six ObjB directly ahead of D_801F6C88 (0x801F69D0 +
 *    6 * 0x74 = 0x801F6C88); the ROM walks their unk0C from 0x801F69DC in
 *    steps of 0x74. Nothing else in the ROM references them.
 *  - the cursor's easing in the `else` of `D_801E64C8 != 0` is the head of
 *    func_801100B8 (src/code_8010E0D0.c) written out again.
 *  - D_801E7584 is D_801E7530[0].unk54 and D_801FB108 is
 *    D_801FAA90[4].unk036[2] (notes/reconcile/BLOCKERS.md). */
extern s32      D_801E589C;
extern f32      D_801E58A0;
extern s32      D_801E64C0;
extern s32      D_801E65C8[4];
extern s32      D_801E65D8[4];
extern f32      D_801E65E8[4];
extern f32      D_801E65F8[4];
extern u8       D_801E6624;
extern u8       D_801E6625;
extern u8       D_801E6626;
extern s32      D_801E6628;
extern char    *D_801EAD20[][3];
extern char    *D_801EADC8[];
extern f32      D_801F60A0[];
extern s32      D_801F63FC;
extern s32      D_801F6400;
extern ObjB     D_801F69D0[];
extern s32      D_80297BEC;

void func_8010E400(void);
void func_8010F1AC(s32 n);
void func_8010F520(s32 n);
s32  func_801100B8(MenuInput *input, State *state);
void func_8012519C(void);
void func_80180644(void);
void *func_801469E4(s16 x, s16 y, u8 r, u8 g, u8 b, u8 a, f32 sx, f32 sy, u8 state, void *text, u8 centered);
f32  sinf(f32 x);

#define ABS(x) ((x) > 0 ? (x) : -(x))
#define FADE(x, full) \
    ((D_801F6128[4] < 2) \
        ? (((111.0f - (x)) * 255.0f / 110.0f > 255.0f) \
            ? (full) \
            : (((110.0f - (x)) * 255.0f / 110.0f < 0) ? 0 : (110.0f - (x)) * 255.0f / 110.0f)) \
        : (full))
#define PULSE(k) (sinf(D_801E58A0 * (k)) * 90.0f + 128.0f + 38.0f)

s32 func_80112F80(MenuInput *arg0, State *arg1) {
    s32 i;
    s32 j;

    D_801E589C = 0;
    func_8012643C();
    if (arg0->code != 6) {
        D_801E6628 = 600;
    }
    for (i = 0; i < 6; i++) {
        if (D_801F69D0[i].unk0C < 44.0f) {
            D_801F69D0[i].unk0C += 2.0f;
        }
    }
    for (i = 0; i < 4; i++) {
        if (arg1->cur == i + 1) {
            D_801E65C8[i] = 0xFF;
            D_801E65E8[i] = 0.25f;
        } else {
            D_801E65C8[i] = 0xB4;
            D_801E65E8[i] = 0.1f;
        }
        if (D_801E65E8[i] < D_801E65F8[i]) {
            if (ABS(D_801E65E8[i] - D_801E65F8[i]) > 0.04) {
                D_801E65F8[i] -= 0.01;
            } else {
                D_801E65F8[i] = D_801E65E8[i];
            }
        }
        if (D_801E65E8[i] > D_801E65F8[i]) {
            if (ABS(D_801E65E8[i] - D_801E65F8[i]) > 0.04) {
                D_801E65F8[i] += 0.01;
            } else {
                D_801E65F8[i] = D_801E65E8[i];
            }
        }
        if (D_801E65C8[i] < D_801E65D8[i]) {
            D_801E65D8[i] -= 2;
        } else {
            D_801E65D8[i] = D_801E65C8[i];
        }
        if (D_801E65C8[i] > D_801E65D8[i]) {
            D_801E65D8[i] += 2;
        } else {
            D_801E65D8[i] = D_801E65C8[i];
        }
        if (arg1->cur != i + 1) {
            if (i == 0) {
                func_801469E4(D_801F60A0[1] + 199.0f, i * 35 + 53, D_801E6624, D_801E6625, D_801E6626, FADE(D_801F60A0[0], 0xFF), 0.8f, 0.8f, 1, D_801EAD20[i][D_801E7530[0].unk56], 1);
            }
            if (i == 1) {
                func_801469E4(199.0f - D_801F60A0[0], i * 35 + 63, D_801E6624, D_801E6625, D_801E6626, FADE(D_801F60A0[0], 0xFF), 0.8f, 0.8f, 1, D_801EAD20[i][D_801E7530[0].unk56], 1);
            }
            if (i == 2) {
                func_801469E4(D_801F60A0[2] + 199.0f, i * 35 + 73, D_801E6624, D_801E6625, D_801E6626, FADE(D_801F60A0[0], 0xFF), 0.8f, 0.8f, 1, D_801EAD20[i][D_801E7530[0].unk56], 1);
            }
            if (i == 3) {
                func_801469E4(D_801F60A0[2] + 199.0f, i * 35 + 83, D_801E6624, D_801E6625, D_801E6626, FADE(D_801F60A0[0], 0xFF), 0.8f, 0.8f, 1, D_801EADC8[D_801E7530[0].unk56], 1);
            }
        } else {
            if (i == 0) {
                func_801469E4(D_801F60A0[1] + 199.0f, i * 35 + 53, D_801E6624, D_801E6625, D_801E6626, FADE(D_801F60A0[0], 255.0f) * PULSE(0.65) * (D_801E65D8[i] / 255) / 255.0f, 1.0f, 1.0f, 1, D_801EAD20[i][D_801E7530[0].unk56], 1);
            }
            if (i == 1) {
                func_801469E4(199.0f - D_801F60A0[0], i * 35 + 63, D_801E6624, D_801E6625, D_801E6626, FADE(D_801F60A0[0], 255.0f) * PULSE(0.65) * (D_801E65D8[i] / 255) / 255.0f, 1.0f, 1.0f, 1, D_801EAD20[i][D_801E7530[0].unk56], 1);
            }
            if (i == 2) {
                func_801469E4(D_801F60A0[2] + 199.0f, i * 35 + 73, D_801E6624, D_801E6625, D_801E6626, FADE(D_801F60A0[0], 255.0f) * PULSE(0.65) * (D_801E65D8[i] / 255) / 255.0f, 1.0f, 1.0f, 1, D_801EAD20[i][D_801E7530[0].unk56], 1);
            }
            if (i == 3) {
                func_801469E4(D_801F60A0[2] + 199.0f, i * 35 + 83, D_801E6624, D_801E6625, D_801E6626, FADE(D_801F60A0[0], 255.0f) * PULSE(0.65) * (D_801E65D8[i] / 255) / 255.0f, 1.0f, 1.0f, 1, D_801EADC8[D_801E7530[0].unk56], 1);
            }
        }
        if (D_801E6608 == 0) {
            D_80269F40[0]->unk78.x = D_801E6614[2];
            D_80269F40[0]->unk78.y = sinf(D_801E58A0 * 0.2) * 0.1 + 3.14;
            D_80269F40[0]->unk78.z = sinf(D_801E58A0 * 0.15) * 0.1;
            D_80269F40[1]->unk78.x = D_801E6614[1];
            D_80269F40[1]->unk78.y = sinf(D_801E58A0 * 0.3) * 0.1 + 3.14;
            D_80269F40[1]->unk78.z = sinf(D_801E58A0 * 0.15) * 0.1;
            D_80269F40[2]->unk78.x = D_801E6614[0];
            D_80269F40[2]->unk78.y = sinf(D_801E58A0 * 0.1) * 0.1 + 3.14;
            D_80269F40[2]->unk78.z = sinf(D_801E58A0 * 0.15) * 0.1;
            D_80269F40[3]->unk78.x = D_801E6614[3];
            D_80269F40[3]->unk78.y = sinf(D_801E58A0 * 0.18) * 0.1 + 3.14;
            D_80269F40[3]->unk78.z = sinf(D_801E58A0 * 0.15) * 0.1;
        }
        for (j = 0; j < D_801EC860; j++) {
            func_8015C350(&D_80269F40[j]->unk9C, &D_80269F40[j]->unk78.x);
        }
    }
    D_801F6C88 = 1;
    func_8012519C();
    if (func_80147000(200) == 15) {
        if (D_80269F40[4]->unkDC->unk02 == 2 && D_80269F40[4]->unkDC->unk08 != 0) {
            D_80269F40[4]->unkDC->unk08 = 0;
            func_80133998(D_80269F40[4], 3, 0, 1, 1.0f);
            func_80133998(D_80269F40[4], 2, 1, 1, 1.0f);
        }
    }
    D_801E6628--;
    if (D_801E6628 == 0) {
        D_801E58A4 = 7;
        D_801E6608 = 31;
        D_801E6628 = 600;
        D_801EAB24 = 6;
        D_801F6C88 = 0;
        D_801E5894 = 1;
        D_801E7530[0].unk54 |= 1;
        func_8010E400();
        return 1;
    }
    if (D_801FAA90[4].unk036[2] != 0) {
        D_801EC7F0++;
        if (D_801EC7F0 >= 3) {
            D_801EC7F0 = 0;
        }
    }
    D_801F6128[4] = 1;
    if (D_801E64C8 != 0) {
        func_801100B8(arg0, arg1);
    } else {
        D_801F63FC = (f32)arg1->items[arg1->cur].unk04 + D_801E6598;
        D_801F6400 = arg1->items[arg1->cur].unk08;
        D_801F9208.unk0C -= (D_801F9208.unk0C - (f32)D_801F63FC) / 3.0f;
        D_801F9208.unk10 -= (D_801F9208.unk10 - (f32)D_801F6400) / 3.0f;
    }
    if (arg1->cur == 0 && !(D_80297BEC & 0x800000)) {
        arg1->cur = 1;
    }
    if (arg0->code == 0 || arg0->code == 1) {
        if ((s32)arg1->cur > 0) {
            D_801E6614[arg1->cur - 1] = 6.28f;
        }
    }
    D_801E6614[0] *= 0.9;
    D_801E6614[1] *= 0.9;
    D_801E6614[2] *= 0.9;
    D_801E6614[3] *= 0.9;
    if (arg0->code == 4 || arg0->code == 5) {
        if (D_801E64C0 == 1 && D_801E64C8 == 0) {
            return 0;
        }
        if (D_801E58A4 == 9 || D_801E58A4 == 12) {
            D_801E5894 = 1;
            D_801E7530[0].unk54 |= 1;
        }
        D_801E5894 = 0;
        if (arg1->cur == 2) {
            D_801E5894 = 1;
        }
        func_8010E400();
        func_8010F1AC(4);
        D_80269F40[4]->unkDC->unk08 = 0;
        func_80133998(D_80269F40[4], 1, 0, 0, 0.7f);
        return 1;
    }
    func_80180644();
    func_8010F520(4);
    return 0;
}

/* cse folds the save-table index to the 6 just stored, as in
 * src/code_8010E0D0.c's func_8010E174. */
s32 func_801145A4(void) {
    func_80155A44("dkr");
    func_8012C2B0(D_80092030, 0, 0x25800);
    func_8012C2B0(D_800B7830, 0, 0x25800);
    func_8010EBE8();
    D_801ED3BC = 1.0f;
    func_80155A44("dkr");
    D_801E5894 = 1;
    D_801EAB24 = 6;
    D_801EAA44[D_801EAB24].unk11 = 1;
    func_801BB9AC(0x16, 0);
    D_801F21A8 = 1;
    func_8011F9F4();
    D_801EC7F0 = 2;
    switch (D_801E662C) {
    case 0:
        func_8011FF40(10);
        break;
    case 1:
        func_8011FF40(16);
        break;
    case 2:
        func_8011FF40(20);
        break;
    case 3:
        func_8011FF40(25);
        break;
    case 4:
        func_8011FF40(30);
        break;
    case 5:
        D_801EC7F0 = 0;
        func_8012BEE0();
        break;
    }
    D_801E662C = (D_801E662C + 1) % 6;
    return 0;
}
