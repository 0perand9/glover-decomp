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
 * This is the cheat-code object, and all seven functions are C: the buttons
 * are read and the entered code matched against the table (func_801BB710,
 * func_801BB8D4, func_801BB938), the matched cheat is thrown
 * (func_801BB9AC, gated by func_801BC5E4) and its name scrolled across the
 * screen (func_801BC240).  There is no GLOBAL_ASM left in this file.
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

/* The cheat-code table at 0x801F21BC: 26 records of 44 bytes
 * (src/code_8012C5E0.c's Unk801F21BC, which names the first two members).
 * func_801BB9AC is what shows the third: it tests the word at +0x28 against
 * 0 and 1 (lw at 0x801BBA0C, 0x801BC140) and hands the record's address to
 * sprintf's %s (0x801BC1A4).
 * This file used to declare the same bytes a second time as
 * `Row44 D_801F21DC[]`, an array of its own starting at the sequence of
 * record 0; func_801BB938 compiles to the same bytes off the member. */
typedef struct Cheat {
    /* 0x00 */ char unk00[0x20];    /* its name, shown as "<name> ON!" / "<name> OFF!" */
    /* 0x20 */ u8   unk20[8];       /* the button sequence func_801BB938 compares
                                     * D_801F2198 against */
    /* 0x28 */ s32  unk28;          /* 0: a switch, kept as bit n of D_80297BEC. 1: a
                                     * message only, shown as it stands */
} Cheat; /* 0x2C */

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

/* THIS OBJECT'S INITIALISED GLOBALS: its .data, vram [0x801F2190,
 * 0x801F263C), 0x4AC bytes, DEFINED here in the ROM's order (glover.yaml
 * carves the range out of the old main_data_r18c; the extent's evidence is in
 * notes/DATA_HIGH_EXTENTS.md, the rules in notes/STITCH_FREE.md). cc1 writes
 * an initialised global into .data where its definition stands, so the order
 * of these lines IS the layout. A variable holding zero is here, and not in
 * .bss, because the source gave it an explicit `= 0`.
 *
 * D_801F2190 is the playing note's sound handle and D_802AAFFC (.bss,
 * below) the frames until it is stopped. */
s32 D_801F2190 = 0;
/* How fast the scrolled code fades: alpha 0x1FE - frames * this
 * (func_801BC240). */
s32 D_801F2194 = 12;
/* The code entered so far, one button (func_801BB8D4's 0..3) per byte, 0xFF
 * where none has been entered yet; D_801F21A1 is how many. func_8012643C
 * (src/code_8011C7F0.c) puts it back to all 0xFF the same way. */
u8 D_801F2198[8] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
u8 D_801F21A0 = 0;
u8 D_801F21A1 = 0;
/* D_801F21A4 is the entry func_801BC240 scrolls, and D_801F21A8 the frames
 * it has been scrolling. */
Entry *D_801F21A4 = NULL;
s32 D_801F21A8 = 1;
/* The note each button of a code plays, indexed by func_801BB8D4's 0..3
 * (src/code_8019A990.c's view).  unkAE goes to func_801793DC as a u8, which
 * is why the ROM reads only its low byte (lbu at +3). */
PairAC D_801F21AC[4] = {
    { 0x49, 0x80 }, { 0x6F, 0x80 }, { 0x6E, 0x80 }, { 0x6D, 0x80 },
};
/* The codes. 26 records: 0x801F21BC + 26 * 0x2C is 0x801F2634, where the
 * next word begins. src/code_8019A990.c reaches record 0's sequence as a
 * symbol of its own, D_801F21DC, which linker_scripts/hardcoded_syms.txt
 * gives as an offset from this array. */
Cheat D_801F21BC[26] = {
    { "LOCATE GARIBS", { 2, 1, 3, 0, 2, 1, 2, 2 }, 0 },
    { "CALL BALL", { 1, 2, 2, 1, 3, 2, 0, 1 }, 0 },
    { "CHECKPOINTS", { 0, 0, 3, 2, 1, 1, 0, 2 }, 0 },
    { "INFINITE LIVES", { 1, 1, 1, 1, 1, 3, 0, 3 }, 0 },
    { "POWERBALL", { 1, 0, 1, 0, 1, 0, 2, 1 }, 0 },
    { "CONTROL BALL", { 2, 3, 2, 3, 1, 0, 3, 3 }, 0 },
    { "INFINITE ENERGY", { 3, 3, 0, 3, 3, 3, 1, 2 }, 0 },
    { "ENEMY BALL", { 2, 0, 1, 3, 2, 2, 0, 0 }, 0 },
    { "LOW GRAVITY", { 2, 2, 1, 2, 3, 1, 1, 1 }, 0 },
    { "BIG BALL", { 0, 0, 1, 0, 0, 2, 3, 0 }, 0 },
    { "FISH EYE", { 2, 3, 2, 3, 2, 3, 2, 3 }, 0 },
    { "CAMERA ROTATE R", { 2, 3, 1, 1, 0, 3, 0, 3 }, 1 },
    { "CAMERA ROTATE L", { 3, 0, 3, 0, 1, 1, 3, 2 }, 1 },
    { "MAD GARIBS", { 0, 3, 0, 1, 2, 0, 2, 1 }, 0 },
    { "DEATH SPELL", { 1, 2, 2, 2, 2, 1, 3, 1 }, 0 },
    { "FROG SPELL", { 0, 2, 0, 0, 2, 0, 1, 2 }, 0 },
    { "HERCULES", { 0, 0, 0, 2, 2, 0, 3, 2 }, 0 },
    { "SPEEDUP", { 2, 2, 3, 1, 3, 2, 0, 0 }, 0 },
    { "BOOMERANG BALL", { 3, 1, 1, 1, 1, 2, 2, 0 }, 0 },
    { "VANISH BALL", { 0, 0, 2, 2, 1, 1, 0, 1 }, 0 },
    { "FROGGY", { 1, 3, 0, 3, 1, 2, 2, 1 }, 0 },
    { "SECRET CHEAT", { 0, 1, 3, 3, 0, 2, 3, 3 }, 0 },
    { "ALL CHEATS OFF!", { 0, 0, 0, 0, 0, 0, 0, 0 }, 1 },
    { "LEVEL SELECT", { 1, 1, 1, 2, 2, 3, 2, 3 }, 0 },
    { "OPEN PORTALS", { 1, 3, 3, 0, 2, 0, 1, 3 }, 0 },
    { "OPEN LEVELS", { 0, 0, 2, 1, 1, 1, 3, 0 }, 0 },
};
/* UNKNOWN. Four bytes nothing in the ROM references, 00 0A 00 8E; read as
 * halfwords they are 10 and 142, which says nothing certain. Defined as
 * bytes because D_801F2638's address depends on them; the type is not
 * known. */
u8 D_801F2634[4] = { 0x00, 0x0A, 0x00, 0x8E };
/* The frames the scrolled name holds before it leaves (func_801BC240). The
 * word behind it, 0x00004810 at 0x801F263C, is not claimed: it sits in front
 * of the microcode's data at the 16-byte boundary 0x801F2640 and reads as
 * the linker's unzeroed fill (0x801F218C, in front of this block, holds
 * 0x00004010). */
s32 D_801F2638 = 20;

/* THIS OBJECT'S UNINITIALISED GLOBALS: its .bss, vram [0x802AAFF0,
 * 0x802AB009), in the order include/variables.h first declares them (which
 * is address order; the Makefile's COMM_IN_ORDER keeps that order).
 * D_802AAFF0 is the entered code as glyphs (0xAA..0xAD the four C-button
 * arrows) with its terminator at [8] (func_801BC43C writes [0..8]), and
 * D_802AB000 the copy func_801BC240 scrolls: memcpy'd eight bytes from
 * D_802AAFF0 and drawn as a string, so its [8] is the zero the array never
 * has written into it.
 * THE SIZES ARE MINIMA. 9 for D_802AAFF0 is what the code writes and any of
 * 9..12 puts D_802AAFFC where it is. Nothing past D_802AB000[8] is
 * referenced up to the audio objects' .bss at 0x802AB010, so the ROM says
 * only that the buffer is 9 to 16 bytes; the rest stays in the filler. */
u8  D_802AAFF0[9];
s32 D_802AAFFC;
u8  D_802AB000[9];

/* What func_801BB9AC reaches of the things its switches act on. */

/* The ball kinds, 0x50 bytes each (src/code_801AE510.c's `Rank`, one word
 * further in): the actor flags a ball of that kind carries and its radius. */
typedef struct BallKind {
    /* 0x00 */ u32 unk00;           /* lw at 0x801BBAD8, into the ball's unk28 */
    /* 0x04 */ f32 unk04;           /* lwc1 at 0x801BBC48, 0x801BBE18 */
    /* 0x08 */ u8  pad08[0x48];
} BallKind; /* 0x50 */

/* A model: only the mesh pointer at +0xC, as three other files have it. */
struct ActSkel {
    /* 0x00 */ u8    pad00[0xC];
    /* 0x0C */ void *unk0C;
};

/* An actor's collision block: the two radii of its first sphere. */
struct ActCol {
    /* 0x00 */ u8  pad00[0x70];
    /* 0x70 */ f32 unk70;
    /* 0x74 */ f32 unk74;
};

/* The nested list at 0x802993A0 (src/code_80182090.c's Group and Node2): an
 * inner node's kind byte at +0xE and its sprite at +0x18. */
typedef struct CNode {
    /* 0x00 */ struct CNode *prev;
    /* 0x04 */ struct CNode *next;
    /* 0x08 */ u8  pad08[6];
    /* 0x0E */ u8  unk0E;           /* lbu at 0x801BBEC0 */
    /* 0x0F */ u8  pad0F[9];
    /* 0x18 */ Spr unk18;           /* addiu 0x18 at 0x801BBED0 */
} CNode;

typedef struct CGroup {
    /* 0x00 */ struct CGroup *prev;
    /* 0x04 */ struct CGroup *next;
    /* 0x08 */ CNode *unk08;
    /* 0x0C */ CNode *unk0C;
} CGroup;

extern BallKind D_801ED934[];
extern CGroup D_802993A0;
/* The switches that are on, bit n for record n. UNSIGNED, and the ROM
 * decides it: func_801BB9AC tests `D_80297BEC & (1 << n)` by building the
 * mask (`sllv` / `and`, 0x801BBA20 and 0x801BC078). On an s32 fold rewrites
 * that test as `(D_80297BEC >> n) & 1` (`srav` / `andi 1`). Two other files
 * have it u32, seven s32; theirs are tests against constant masks. */
extern u32    D_80297BEC;

/* The head of this object's .rodata run: the unreferenced 0x24-byte
 * "$Revision:" pair, written as the two `#ident` lines it came from (see
 * src/code_8011C7F0.c and notes/STITCH_FREE.md). */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

void func_801C0B70(s32 arg0, s32 arg1);
s32  func_801BB8D4(void);
s8   func_801BB938(void);
void func_801BB9AC(u8 id, u8 show);
s32  func_801BC5E4(s32 arg0);
s32  func_80139CA0(u8 *name);
void func_80151FD0(struct ActSkel **dst, s32 handle, u8 *name, s32 arg3);
void func_8015C580(void *arg0);
void func_8015CA7C(void *arg0, s32 arg1);
void func_8018C700(s16 arg0, s32 arg1);
void func_8018D39C(s32 arg0);
void func_801ADFC8(s16 arg0);
int  sprintf(char *dst, const char *fmt, ...);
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
            if (D_801F2198[j] == D_801F21BC[i].unk20[j]) {
                n++;
            }
        }
        if (n == 8) {
            return i;
        }
    }
    return -1;
}

/* Throws cheat `id`, and with `show` says so on screen.
 * A record with unk28 == 0 is a switch: its bit in D_80297BEC is flipped and
 * `on` says which way. Then what the cheat does, by number; the ones from 14
 * to 20 are not switches but grants (a power-up for 1000 frames, or taken
 * away if it is running), and set `on` themselves. 22 throws every switch
 * that is on back off and puts gravity's direction back.
 * `on` is a u8 at function scope: the ROM keeps it in $s4 and masks it at
 * every test (`andi $v0,$s4,0xFF`), which is a QImode variable set on more
 * than one path. The two trail loops count up; loop.c turns them into the
 * ROM's walk down from 0x2AC (`bgez`), and written as a count down from 3
 * the counter survives beside the pointer. */
void func_801BB9AC(u8 id, u8 show) {
    char buf[64];
    CGroup *g;
    CNode *n;
    s32 i;
    u8 on = 0;

    if (!func_801BC5E4(id)) {
        return;
    }
    if (D_801F21BC[id].unk28 == 0) {
        if (D_80297BEC & (1 << id)) {
            D_80297BEC &= ~(1 << id);
        } else {
            D_80297BEC |= 1 << id;
            on = 1;
        }
    }
    D_801F21A8 = 0;
    switch (id) {
    case 4:
        if (on) {
            func_8018C700(8, -1);
        } else {
            func_8018D39C(8);
        }
        break;
    case 5:
        if (on) {
            D_801EFCFC = 0;
            D_8029F978.unk28 = D_801ED934[D_8029F468.unk1F].unk00;
            D_8029F978.unk34 = D_802902D8.unk34;
        } else {
            func_8011BD60();
        }
        break;
    case 7:
        if (on) {
            switch (D_801E7530[0].unk03) {
            case 1:
                D_801F21A0 = 0xA;
                break;
            case 2:
                D_801F21A0 = 0x1C;
                break;
            case 4:
                D_801F21A0 = 7;
                break;
            case 5:
                D_801F21A0 = 0x2B;
                break;
            case 6:
                D_801F21A0 = 0x19;
                break;
            case 0:
            case 3:
                D_801F21A0 = 8;
                break;
            }
            func_8018D39C(0xC);
            func_8018D39C(0xB);
            func_80151FD0(&D_8029F978.unkC8, func_80139CA0(D_801F00A8[D_801F21A0]), D_801F00A8[D_801F21A0], 1);
            func_8015C580(D_8029F978.unkC8->unk0C);
            D_8029F978.unkBC.x = D_8029F978.unkBC.y = D_8029F978.unkBC.z =
                D_8029F978.unkD8->unk70 * D_801EFDE8[D_801F21A0].x / D_801ED934[D_801F21A0].unk04;
            D_8029F978.unkD8->unk74 = D_801ED934[D_801F21A0].unk04;
            for (i = 0; i < 4; i++) {
                D_8029F5D8[i].unk26 = 0;
            }
        } else {
            func_8015CA7C(D_8029F978.unkC8->unk0C, 1);
            func_80151FD0(&D_8029F978.unkC8, func_80139CA0("gball.ndo"), "gball.ndo", 1);
            D_8029F978.unkBC.x = D_8029F978.unkBC.y = D_8029F978.unkBC.z = D_8029F978.unkD8->unk70 * 0.05 / 9.0;
            D_8029F978.unkD8->unk74 = D_801ED934[D_8029F468.unk1F].unk04;
            for (i = 0; i < 4; i++) {
                D_8029F5D8[i].unk26 = 100;
            }
        }
        break;
    case 8:
        if (on) {
            D_801ED680 /= 2.0f;
        } else {
            D_801ED680 *= 2.0f;
        }
        break;
    case 9:
        if (!(D_80297BEC & 0x80)) {
            if (on) {
                D_8029F978.unkD8->unk74 = 20.0f;
            } else {
                D_8029F978.unkD8->unk74 = D_801ED934[D_8029F468.unk1F].unk04;
            }
        }
        break;
    case 10:
        if (on) {
            D_801EC7E0 = 0x78;
        } else {
            D_801EC7E0 = 0x2D;
        }
        break;
    case 11:
        func_8014915C(&D_801EC7B0, &D_801EC7B0, -0.7853982f, 2);
        break;
    case 12:
        func_8014915C(&D_801EC7B0, &D_801EC7B0, 0.7853982f, 2);
        break;
    case 13:
        for (g = D_802993A0.next; g != &D_802993A0; g = g->next) {
            for (n = g->unk0C; n != (CNode *)&g->unk08; n = n->next) {
                if (n->unk0E == 0) {
                    if (on) {
                        func_8014B7F0(&n->unk18, &D_801EFD64[3], 0);
                    } else {
                        func_8014B7F0(&n->unk18, &D_801EFD64[0], 0);
                    }
                }
            }
        }
        break;
    case 14:
        if (D_80290188[6] != 0) {
            on = 0;
            func_8018D39C(1);
        } else {
            on = 1;
            func_8018C700(1, 1000);
        }
        break;
    case 15:
        if (D_80290188[7] != 0) {
            on = 0;
            func_8018D39C(2);
        } else {
            on = 1;
            func_8018C700(2, 1000);
        }
        break;
    case 16:
        if (D_80290188[9] != 0) {
            on = 0;
            func_8018D39C(4);
        } else {
            on = 1;
            func_8018C700(4, 1000);
        }
        break;
    case 17:
        if (D_80290188[10] != 0) {
            on = 0;
            D_80290188[10] = 1;
        } else {
            on = 1;
            func_8018C700(5, 1000);
        }
        break;
    case 18:
        if (D_80290188[18] != 0) {
            on = 0;
            func_8018D39C(0xD);
        } else {
            on = 1;
            func_8018C700(0xD, 1000);
        }
        break;
    case 19:
        if (D_80290188[19] != 0) {
            on = 0;
            func_8018D39C(0xE);
        } else {
            on = 1;
            func_8018C700(0xE, 1000);
        }
        break;
    case 20:
        if (D_8028FBD8.unk540[2] >= 0x33) {
            on = 0;
            D_8028FBD8.unk540[2] = 0x32;
        } else {
            on = 1;
            func_801ADFC8(2);
            D_8028FBD8.unk540[2] = 1000;
        }
        break;
    case 22:
        for (i = 0; i < 26; i++) {
            if ((D_80297BEC & (1 << i)) && D_801F21BC[i].unk28 == 0) {
                func_801BB9AC(i, 0);
            }
        }
        D_801EC7B0.x = 0.0f;
        D_801EC7B0.z = 0.0f;
        D_801EC7B0.y = 1.0f;
        break;
    }
    func_8014D61C(0xFF, 0xFF, 0xFF, 0xFF, -0x1E);
    if (show) {
        if (D_801F21A4 != NULL) {
            func_80145CEC(D_801F21A4);
        }
        func_80145680(0);
        if (D_801F21BC[id].unk28 == 1) {
            D_801F21A4 = func_801469E4(0x140, 0x78, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 0, D_801F21BC[id].unk00, 0);
        } else {
            if (on) {
                sprintf(buf, "%s ON!", D_801F21BC[id].unk00);
            } else {
                sprintf(buf, "%s OFF!", D_801F21BC[id].unk00);
            }
            D_801F21A4 = func_801469E4(0x140, 0x78, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 0, buf, 0);
        }
        func_801793DC(0x8E, 0x64, 0x80, 0x80);
    }
}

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
