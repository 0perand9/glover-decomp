/*
 * vram 0x80118B70-0x8011AB30 (0x1FC0 bytes, 10 functions), -O2.
 *
 * Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
 * had no translation unit at all. Method and oracles:
 * notes/MAIN_CARVE.md.
 *
 * rodata run 7: 0x80100A70-0x80100C30. First literal 0x80100A94 (= pair +
 * 0x24), last one referenced from this text range 0x80100C20. Nothing
 * outside 0x80118B70-0x8011AB30 references into the run, and no function in
 * this object references outside it. Claimed in glover.yaml as
 * [0x80100A70, 0x80100C24): the pair is the `#ident` lines below, and the
 * non-zero debris from 0x80100C24 to the next pair is an asm subsegment.
 *
 * LOWER boundary 0x80118B70 -- FILL, the "tcstok._" words described as code_80117020.c's upper seam.
 *
 * UPPER boundary 0x8011AB30 -- FILL. jr $ra at 0x8011AB1C, delay slot 0x8011AB20, then three words at
 * 0x8011AB24 -- 0x24350000 0x00000400 0x00000301, i.e. "$5" and then two
 * small non-instruction words: the tail of an ".idata$5" section name.
 */
#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"
#include "string.h"

/* The head of this object's .rodata run: the unreferenced "$Revision:"
 * pair every source file in this ROM emits, as the two `#ident` lines it
 * came from (see src/code_8010E0D0.c). They have to stay ahead of
 * everything in this file that emits rodata. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* An actor's graphics chain as src/code_8010E0D0.c spells it, down to the
 * flags func_8010EEF8 sets for a translucent model. */
typedef struct GfxB {
    /* 0x00 */ u8    pad00[0x32];
    /* 0x32 */ u16   unk32;
} GfxB;

typedef struct ActSkel {
    /* 0x00 */ u8    pad00[0xC];
    /* 0x0C */ GfxB *unk0C;
} GfxA;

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
    /* 0x00 */ s32 (*funcs[7])(s32 *, struct State *);
    /* 0x1C */ u32 cur;
    /* 0x20 */ s32 count;
    /* 0x24 */ MenuItem items[10];
} State; /* 0xEC */

/* The save slot, level record and level best-time record as
 * src/code_8011C7F0.c recovered them; see the comments there. */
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

typedef struct Level {
    /* 0x00 */ char name[0x28];
    /* 0x28 */ s32  unk28;
    /* 0x2C */ s32  unk2C;
    /* 0x30 */ s32  unk30;
    /* 0x34 */ u8   pad34;
    /* 0x35 */ u8   unk35;
    /* 0x36 */ u8   pad36[2];
} Level; /* 0x38 */

typedef struct LevelBest {
    /* 0x00 */ s16  score;
    /* 0x02 */ char name[4];
} LevelBest; /* 0x06 */

extern s32       D_801E64C8;
extern SaveSlot  D_801EAA44[];
extern Level     D_801E6910[];
extern LevelBest D_801E6790[];
/* Three name bytes copied into a best-time record, read with lbu. */
extern u8        D_801E6700[];
extern u8  D_80092030[];
extern u8  D_800B7830[];
extern s32 D_801E5894;
extern s32 D_801E6720;
extern s32 D_801E65B0;
extern s32 D_801E6704;
extern s32 D_801E6708;
extern s32 D_801E6724;
extern s32 D_801E5898;
extern s32 D_801E650C[];
/* Four per-item floats, an array: func_80110598 and func_80112F80 store
 * D_801E6614[arg1->cur - 1] (%lo(D_801E6610) off cur * 4). */
extern f32 D_801E6614[4];
extern s32 D_801F7D34;
extern char D_801E66C0[];
/* The live name: three bytes, copied into the current save slot. */
extern u8  D_801FA9A8[];

void func_8010E558(void);
void func_8010E560(void);
void func_8010F0B8(s32 n);
void func_8010EBE8(void);
void func_8010FB30(void);
void func_8010FB80(s32 arg0);
void func_8010F23C(s32 arg0);
void func_801190BC(s32 *arg0, State *arg1);
void func_801198D0(s32 *arg0, State *arg1);
/* Defined as (void) in src/code_8010E0D0.c, yet func_8011A6EC passes it its
 * own two arguments ($a0/$a1 reloaded from $s0/$s1 before the jal), so this
 * object saw no prototype for it. Admissible by owner ruling 2026-12-01: the
 * ROM passes arguments that the definition does not take. */
s32  func_8010E0D8();

s32 func_80118B70(s32 *arg0, State *arg1) {
    D_801E65B0 = 1;
    func_8010E560();
    func_80145680(0);
    D_801F7D34 = strlen(D_801E66C0) / D_801E6708;
    D_801E6704 = 0;
    D_801E6724 = 0;
    func_8010EEF8("titleboxb.ndo", 0.0f, -38.0f, 400.0f, 0.1f, 0.0f, 3.14f, 2.0f, 3.8f, 1.0f, 0xFF);
    func_8010EEF8("titleboxbf.ndo", 0.0f, -38.0f, 400.0f, 0.1f, 0.0f, 3.14f, 2.0f, 3.8f, 1.0f, 100);
    func_8010F0B8(2);
    func_8012C2B0(D_801E6700, 0, 4);
    func_80155AE4("initnamescr");
    func_801198D0(arg0, arg1);
    return 1;
}

/* Resets the four floats and puts up the two "newwave" actors, then goes on
 * as func_801190BC in state 6. The ROM reads D_801E6614[0] back once, just
 * after zeroing it, and keeps it in $f22 across both func_8010EEF8 calls,
 * so it is a local. */
s32 func_80118D54(s32 *arg0, State *arg1) {
    f32 x;

    D_801E5898 = 0;
    func_8010E560();
    func_80145680(0);
    D_801E6614[0] = 0.0f;
    D_801E6614[1] = 0.0f;
    D_801E6614[2] = 0.0f;
    D_801E6614[3] = 0.0f;
    x = D_801E6614[0];
    func_8010EEF8("newwave.ndo", x, -30.0f, 400.0f, 0.1f, x, 3.14f, 1.0f, 1.0f, 1.0f, 0xFF);
    func_80142700(D_80269F40[0], 4);
    func_80133998(D_80269F40[0], 0, 1, 1, 1.0f);
    D_80269F40[0]->unkC8->unk0C->unk32 |= 2;
    func_8010EEF8("newwave.ndo", x, 25.0f, 400.0f, 0.1f, x, 3.14f, 1.0f, 1.0f, 1.0f, 0xFF);
    func_80142700(D_80269F40[1], 4);
    func_80133998(D_80269F40[1], 0, 1, 1, 0.9f);
    D_80269F40[1]->unkC8->unk0C->unk32 |= 2;
    D_801E6720 = 0;
    arg1->cur = 1;
    func_8010F0B8(2);
    D_801E650C[0] = 1;
    D_801E650C[1] = 3;
    D_801E650C[2] = 0;
    D_801E650C[3] = 2;
    *arg0 = 6;
    func_801190BC(arg0, arg1);
    return 1;
}

/* strncmp reduced to equal / not equal: 1 at the first differing byte, 0 if
 * the strings agree up to a terminator or for n bytes. */
s32 func_80118FA4(u8 *a, u8 *b, s32 n) {
    s32 i;

    for (i = 0; i < n; i++) {
        if (a[i] != b[i]) {
            return 1;
        }
        if (a[i] == 0) {
            return 0;
        }
    }
    return 0;
}

/* Copies the three name bytes at D_801E6700 into D_801FA9A8 and into the
 * current save slot, then func_801335A8(0) and level 0x2E. __inline and not
 * static: the ROM has this body out of line here and again inside
 * func_8011A99C, and -O2 does not inline on its own. */
__inline void func_80118FE4(void) {
    func_8010EBE8();
    func_80155A44("actstng");
    func_8011F9F4();
    D_801EAA44[D_801EAB24].unk00 = D_801FA9A8[0] = D_801E6700[0];
    D_801EAA44[D_801EAB24].unk01 = D_801FA9A8[1] = D_801E6700[1];
    D_801EAA44[D_801EAB24].unk02 = D_801FA9A8[2] = D_801E6700[2];
    func_801335A8(0);
    func_8011FF40(0x2E);
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80118B70/func_801190BC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80118B70/func_801198D0.s")

/* On leaving the fade with D_801E64C8 set, a save slot in state 2 writes the
 * name into the current level's best-time record and saves before going on
 * as func_8010E0D8. */
s32 func_8011A6EC(s32 *arg0, State *arg1) {
    if (D_801E64C8 == 0) {
        func_8010F23C(2);
        func_801198D0(arg0, arg1);
        func_8010E558();
        return 0;
    }
    func_8010F94C();
    if (D_801EAA44[D_801EAB24].unk11 == 2) {
        D_801E6790[D_801E6910[D_801E7530[0].unk02].unk2C].name[0] = D_801E6700[0];
        D_801E6790[D_801E6910[D_801E7530[0].unk02].unk2C].name[1] = D_801E6700[1];
        D_801E6790[D_801E6910[D_801E7530[0].unk02].unk2C].name[2] = D_801E6700[2];
        func_80132C04();
        func_80132DA8();
        func_8010E0D8(arg0, arg1);
    }
    return 1;
}

/* As func_8010E0D8 (code_8010E0D0.c), clearing D_801EC7A7 first and going
 * on through func_8010FB30. */
s32 func_8011A85C(void) {
    if (D_801E64C8 == 0) {
        func_8010E558();
        return 0;
    }
    D_801EC7A7 = 0;
    func_8012A738(0, 0, 0);
    D_801E7530[0].unk0C = 300;
    D_801E7530[0].unk0E = 300;
    func_80122F9C();
    func_8012C2B0(D_80092030, 0, 0x25800);
    func_8012C2B0(D_800B7830, 0, 0x25800);
    func_8010FB30();
    return 1;
}

/* As func_8010E0D8 (code_8010E0D0.c), into game mode 2. */
s32 func_8011A900(void) {
    if (D_801E64C8 == 0) {
        func_8010E558();
        return 0;
    }
    func_8012A738(0, 0, 0);
    D_801E7530[0].unk0C = 300;
    D_801E7530[0].unk0E = 300;
    func_80122F9C();
    func_8012C2B0(D_80092030, 0, 0x25800);
    func_8012C2B0(D_800B7830, 0, 0x25800);
    func_8010FB80(2);
    return 1;
}

/* With D_801E64C8 set and D_801E6720 set, resets the fade and both frame
 * buffers as func_8011A900 does and then calls func_80118FE4 (inlined). */
s32 func_8011A99C(s32 *arg0, State *arg1) {
    if (D_801E64C8 == 0) {
        func_801190BC(arg0, arg1);
        func_8010F23C(2);
        if (D_801E6720 != 0) {
            D_801E5894 = 1;
        }
        return 0;
    }
    func_8010F94C();
    if (D_801E6720 != 0) {
        func_8012A738(0, 0, 0);
        D_801E7530[0].unk0C = 300;
        D_801E7530[0].unk0E = 300;
        func_80122F9C();
        func_8012C2B0(D_80092030, 0, 0x25800);
        func_8012C2B0(D_800B7830, 0, 0x25800);
        func_80118FE4();
    }
    return 1;
}
