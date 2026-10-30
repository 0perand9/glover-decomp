/* func_8014D66C -- 692/1085 segment-aligned, 933/1085 LCS (re-measured
 * 2026-10-30, full dump in this session's scratchpad d66c_score.txt; the file
 * name's 1010 was the old pre-nop-localization LCS count). Exact-length route:
 * game object, as -O1. Per-seg map (SEGSCORE=1 AS_OPT=-O1
 * tools/try_match.sh <this> func_8014D66C '-O2 -G0'):
 *
 *   seg  vram       target built  note                seg  vram       target built  note
 *   0    8014D66C   16     15    *                 10    8014DEE8   77     24    -1 insn
 *   1    8014D6AC    8      7    *                 11    8014E01C   34     32    *
 *   2    8014D6CC  144     18    +6 insn           12    8014E0A4   19     15    *
 *   3    8014D90C  262    238    *                13    8014E0F0   46      0    +4 insn
 *   4    8014DD24   20     11    +1 insn          14    8014E1A8  165    138    *
 *   5    8014DD74   25     20    *                15    8014E43C   20     17    *
 *   6    8014DDD8   20     10    *                16    8014E48C    5      5    CLEAN
 *   7    8014DE28    5      0    -2 insn          17    8014E4A0  157    122    +1 insn
 *   8    8014DE3C    8      2    *                18    8014E714   19     18    *
 *   9    8014DE5C   35      0    +3 insn
 *
 * KEY FINDING (2026-10-30, count-matched): every length error here is MY BUILD
 * EMITTING AN EXTRA NOP. The full dump has exactly 31 rows where built=nop over
 * a truth insn vs 15 rows where truth has a nop mine lacks; the NET excess is
 * 15 words = 6(seg2)+1(seg4)+3(seg9)+4(seg13)+1(seg17) -- precisely the five
 * flagged length errors. The remaining 16 nop-rows are cascade artefacts of the
 * shifts. So 14D66C is not 10 structurally-wrong statement zones; it is ONE
 * scheduling law: sites where my cc1 inserts an FP-interlock/delay-slot nop that
 * SN's did not, cascading ~900 misaligned words.
 *
 * LOCALIZED FIRST SITE (seg2, exact mechanism candidate): truth
 *   D718 mtc1 $v0,$f4 / D71C cvt.s.w $f4,$f4  (ADJACENT)
 *   D724 trunc.w.s / D728 mfc1 $v0,$f2 / D72C bltzl + D730 negu IN ITS DELAY SLOT
 * mine emits the identical chain but with a nop between mtc1 and cvt (lands at
 * D71C) and consequently mfc1->nop->bltzl. Both put negu in bltzl's slot; the
 * only delta is the inserted nop after the FP move. Candidate text (lines
 * ~247) is already the exact statement structure (lh of D_801FAA90[idx].unk00
 * == 0 && abs((s32)([9].unk0C-[0].unk0C-(f32)D_801ED658)) < 2 with two chained
 * sub.s and the re-add store [0]+(f32)658) -- register-naming deltas at D6E8
 * ($at-as-shared-base vs my $v0-folded-pointer) ride on top of the shifts.
 * The two-view/single-load law zone (DDE8+): truth hoists the slot ADDRESS into
 * $s1 once (lui+addiu, walked +0x20 by the DECC loop) and derefs lw 0($s1) at
 * every use, while the derefed pointer re-materializes per strlen block (lw
 * 0x4E1C($s0)) and becomes the sb accumulator (addu $s0,$s0,$v0; sb *,8($s0)).
 *
 * REFINED MODEL (2026-10-30, post-V4/V5): truth has EXACTLY 18 nops; my
 *   baseline build = those 18 + 12 extra = the +12 length excess exactly. V4
 *   (nested-if short-circuit instead of &&) built 1078 (-7 vs target, -19 vs
 *   baseline); V5 (comma-operator eased-chain + x-based store) built 1104.
 *   A single condition re-shape moves the total by ~19 words -- the function's
 *   residual is ~50 branch-delay-slot FILL decisions whose outcome is
 *   global-liveness driven, NOT per-site expression text. And the D71C site
 *   (mtc1->nop->cvt where ROM has mtc1->cvt adjacent) was INVARIANT under
 *   every condition spelling tried -- the mtc1's SOURCE chain (which load
 *   feeds $v0, which pseudo is its home) is the untried lever: V4 also
 *   changed it (test reg became $a0/$v0-mixed) and stayed invariant, so the
 *   discriminating choice sits BELOW the condition, in the eased-chain
 *   liveness itself. Baseline 933/692 remains best; V2/V4/V5 all worse.
 *
 * EXPERIMENT LOG (2026-10-30): V2 (hoist the first if's eased chain into a
 *   declared float temp) scored WORSE (920 LCS/676 seg) and spilled mfc1 to
 *   $s6 -- single-expression in-place form confirmed closest. V3 (one shared
 *   `Stats *s = &D_801FAA90[D_80202218]` local feeding both derefs) scored
 *   IDENTICAL to baseline (933/692, D6E8 rows unchanged: $at-vs-$v0 persists).
 *   Read together with the spDraw sweep (every three-pointer spelling converged
 *   to 694@811; the fix came from REMOVE-liveness, not re-spelling), the
 *   surviving signal is: register-naming deltas here are register-PRESSURE
 *   artifacts, not spelling choices -- attack the liveness structure (loop-live
 *   temporaries), not the expression text, at the D6E8/DDE8 sites.
 *
 * The display-list macros below are the block-local-Gfx-law form (each declares
 * its own Gfx pointer; a shared function-wide one costs a copy per emit site).
 */
#include "common.h"

typedef struct Gfx {
    /* 0x00 */ u32 w0;
    /* 0x04 */ u32 w1;
} Gfx;

/* The display-list macros this file uses. Each one has to declare its own
 * block-local Gfx pointer rather than assign a shared one: with a single
 * function-wide `Gfx *gfx` the pseudo lives across every emit site and local
 * allocation inserts a copy at each one, where the ROM gets a fresh register
 * per macro body. */
#define gDPPipeSync(pkt)                                                    \
{                                                                           \
    Gfx *_g = (Gfx *)(pkt);                                                 \
    _g->w0 = 0xE7000000;                                                    \
    _g->w1 = 0;                                                             \
}

#define gDPSetRenderMode(pkt, mode)                                         \
{                                                                           \
    Gfx *_g = (Gfx *)(pkt);                                                 \
    _g->w0 = 0xB900031D;                                                    \
    _g->w1 = (u32)(mode);                                                   \
}

#define gDPSetCycleType(pkt, type)                                          \
{                                                                           \
    Gfx *_g = (Gfx *)(pkt);                                                 \
    _g->w0 = 0xBA001402;                                                    \
    _g->w1 = (u32)(type);                                                   \
}

#define gDPSetFillColor(pkt, d)                                             \
{                                                                           \
    Gfx *_g = (Gfx *)(pkt);                                                 \
    _g->w0 = 0xF7000000;                                                    \
    _g->w1 = (u32)(d);                                                      \
}

#define gDPFillRectangle(pkt, ulx, uly, lrx, lry)                           \
{                                                                           \
    Gfx *_g = (Gfx *)(pkt);                                                 \
    _g->w0 = 0xF6000000 | (((lrx) & 0x3FF) << 14) | (((lry) & 0x3FF) << 2); \
    _g->w1 = (((ulx) & 0x3FF) << 14) | (((uly) & 0x3FF) << 2);              \
}

#define gSPDisplayList(pkt, dl)                                             \
{                                                                           \
    Gfx *_g = (Gfx *)(pkt);                                                 \
    _g->w0 = 0x06000000;                                                    \
    _g->w1 = (u32)(dl);                                                     \
}

#define GPACK_RGBA5551(r, g, b, a) \
    ((((r) << 8) & 0xf800) | (((g) << 3) & 0x7c0) | (((b) >> 2) & 0x3e) | ((a) & 0x1))

/* unk0C/unk10 are the on-screen position, unk18/unk1C the two scales and
 * unk20..23 the RGBA the sprite is drawn with. The named fields replace part of
 * the pad0C/pad16 runs in src/code_8014A5C0.c -- offsets and the 0x74 size are
 * unchanged. */
typedef struct ObjB {
    /* 0x00 */ struct ObjB *next;
    /* 0x04 */ struct ObjB *prev;
    /* 0x08 */ void *unk08;
    /* 0x0C */ f32 unk0C;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ s16 unk14;
    /* 0x16 */ u8  pad16[2];
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ u8  unk20;
    /* 0x21 */ u8  unk21;
    /* 0x22 */ u8  unk22;
    /* 0x23 */ u8  unk23;
    /* 0x24 */ void *unk24;
    /* 0x28 */ u8  pad28[0x44];
    /* 0x6C */ s32 unk6C;
    /* 0x70 */ u8  pad70[4];
} ObjB; /* 0x74 */

typedef struct Entry {
    /* 0x00 */ struct Entry *next;
    /* 0x04 */ struct Entry *prev;
    /* 0x08 */ u8  text[0x40];
    /* 0x48 */ s32 x;
    /* 0x4C */ s32 y;
    /* 0x50 */ f32 scaleX;
    /* 0x54 */ f32 scaleY;
    /* 0x58 */ u8  r;
    /* 0x59 */ u8  g;
    /* 0x5A */ u8  b;
    /* 0x5B */ u8  a;
    /* 0x5C */ s32 state;
    /* 0x60 */ s32 unk60;
} Entry; /* 0x64 */

/* One animated readout: a displayed value that eases halfway toward its target
 * every frame, a second such pair, and the queued text entry it drives. */
typedef struct Meter {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ s32 unk04;
    /* 0x08 */ s32 unk08;
    /* 0x0C */ s32 unk0C;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ Entry *unk14;
} Meter; /* 0x18 */

/* Per-player progress record, 0x190 bytes. unk1A[] is the "found" flag for each
 * pickup type and unkE0[] the level it first appears on; the two are indexed
 * together. */
typedef struct Stats {
    /* 0x000 */ s16 unk00;
    /* 0x002 */ s16 unk02;
    /* 0x004 */ u8  pad04[0x16];
    /* 0x01A */ u8  unk1A[0xE];
    /* 0x028 */ u8  pad28[0xB8];
    /* 0x0E0 */ s32 unkE0[0xE];
    /* 0x118 */ u8  pad118[0x78];
} Stats; /* 0x190 */

typedef struct Boss {
    /* 0x00 */ s8  unk00;
    /* 0x01 */ u8  pad01[0x2F];
    /* 0x30 */ s16 unk30;
} Boss;

typedef struct Rgb {
    /* 0x00 */ u8 r;
    /* 0x01 */ u8 g;
    /* 0x02 */ u8 b;
    /* 0x03 */ u8 pad03[5];
} Rgb; /* 0x08 */

typedef struct Sub {
    /* 0x00 */ s8  unk00;
    /* 0x01 */ s8  unk01;
    /* 0x02 */ u8  pad02[0xA];
    /* 0x0C */ s16 unk0C;
    /* 0x0E */ s16 unk0E;
    /* 0x10 */ u8  unk10;
    /* 0x11 */ u8  pad11[3];
    /* 0x14 */ s32 pad14[0x12];
    /* 0x5C */ s16 unk5C;
    /* 0x5E */ s16 unk5E;
} Sub; /* 0x60 */

extern Gfx  *D_80202240;
extern Sub   D_801E7530[];
extern s32   D_802004E0;

extern u8    D_801ED408;
extern u8    D_801ED430[];
extern u8    D_801ED4A8[];
extern s32   D_801ED640;
extern s32   D_801ED644;
extern s32   D_801ED648;
extern s32   D_801ED64C;
extern s16   D_801ED650;
extern f32   D_801ED654;
extern s16   D_801ED658;
extern s16   D_801ED65A;

extern Rgb   D_801F19C0[];
extern ObjB  D_801F8BD0[];
extern Stats D_801FAA90[];
extern u8    D_80202218;
extern Meter D_80284DC0[];
extern ObjB  D_80289320;
extern ObjB  D_8028DA40[];
extern ObjB  D_8028F3D0[];
extern ObjB  D_8028F5A0;
extern ObjB  D_8028F618;
extern ObjB  D_8028F708;
extern s32   D_80290188;
extern s32   D_8029018C;
extern s32   D_80290190;
extern s32   D_80290194;
extern s32   D_8029019C[];
extern s32   D_80299398;
extern Boss *D_802997BC;
extern s8    D_8029F5C8;

extern void func_80145680(s32 arg0);
extern s32  func_80147000(s16 arg0);
extern f32  func_80149724(f32 arg0, f32 arg1, s32 arg2);
extern s32  func_801D20F8(u8 *str);
extern s32  func_801D2150(void *buf, void *fmt, ...);

void func_8014B110(ObjB *arg0);
void func_8014D66C(void);

/* The whole per-frame HUD: the pause/inventory screen when D_801ED408 is set,
 * otherwise the in-game readouts -- the eased counters and their text, the
 * lives row, the boss health bar on boss levels, and the multi-bar gauge the
 * remaining modes draw with fill rectangles.
 *
 * The float constants are plain literals because this object owns its own
 * .rodata block; the two 2.0s are doubles, hence the cvt.d.s / div.d / cvt.s.d
 * around each smoothing divide, and they are not deduplicated because the
 * period assembler pooled each reference separately. */
void func_8014D66C(void) {
    s16 sp10[4];
    Gfx *gfx;
    ObjB *o;
    Meter *m;
    s32 i;
    s32 j;
    s32 k;
    s32 t;
    s32 x;
    s32 y;
    s32 h;
    s32 xx;
    s32 d;
    u8 r;
    u8 g;
    u8 b;

    if (D_802004E0 <= 0) {
        return;
    }
    func_80145680(0);

    if (D_801ED408 != 0) {
        /* Inventory screen: ease the cursor toward the selected cell, snapping
         * when it is within a pixel, then draw the eleven panels and grey out
         * the entries whose pickup has not been found yet. */
        func_8014B110(&D_801F8BD0[0]);
        if (D_801FAA90[D_80202218].unk00 == 0 &&
            abs((s32)(D_801F8BD0[9].unk0C - D_801F8BD0[0].unk0C - (f32)D_801ED658)) < 2) {
            D_801F8BD0[9].unk0C = D_801F8BD0[0].unk0C + (f32)D_801ED658;
        } else {
            D_801F8BD0[9].unk0C = D_801F8BD0[9].unk0C +
                (D_801F8BD0[0].unk0C + (f32)D_801ED658 +
                 (f32)D_801FAA90[D_80202218].unk00 / D_801ED654 - D_801F8BD0[9].unk0C) / 2.0;
        }
        if (D_801FAA90[D_80202218].unk02 == 0 &&
            abs((s32)(D_801F8BD0[9].unk10 - D_801F8BD0[0].unk10 - (f32)D_801ED65A)) < 2) {
            D_801F8BD0[9].unk10 = D_801F8BD0[0].unk10 + (f32)D_801ED65A;
        } else {
            D_801F8BD0[9].unk10 = D_801F8BD0[9].unk10 +
                (D_801F8BD0[0].unk10 + (f32)D_801ED65A -
                 (f32)D_801FAA90[D_80202218].unk02 / D_801ED654 - D_801F8BD0[9].unk10) / 2.0;
        }
        for (i = 0; i < 11; i++) {
            func_8014B110(&D_801F8BD0[i]);
        }

        /* Each tint is written out rather than shared through a helper: with a
         * single `u8 c` holding the result, jump.c collapses the inner test
         * into a branchless xori/negu/ori the ROM does not have. */
        if (D_801FAA90[D_80202218].unk1A[0] == 0 && D_801ED650 < D_801FAA90[D_80202218].unkE0[0]) {
            D_801F8BD0[2].unk20 = D_801F8BD0[2].unk21 = D_801F8BD0[2].unk22 = 0x64;
        } else {
            D_801F8BD0[2].unk20 = D_801F8BD0[2].unk21 = D_801F8BD0[2].unk22 = 0xFF;
        }
        if (D_801FAA90[D_80202218].unk1A[1] == 0 && D_801ED650 < D_801FAA90[D_80202218].unkE0[1]) {
            D_801F8BD0[3].unk20 = D_801F8BD0[3].unk21 = D_801F8BD0[3].unk22 = 0x64;
        } else {
            D_801F8BD0[3].unk20 = D_801F8BD0[3].unk21 = D_801F8BD0[3].unk22 = 0xFF;
        }
        if (D_801FAA90[D_80202218].unk1A[2] == 0 && D_801ED650 < D_801FAA90[D_80202218].unkE0[2]) {
            D_801F8BD0[4].unk20 = D_801F8BD0[4].unk21 = D_801F8BD0[4].unk22 = 0x64;
        } else {
            D_801F8BD0[4].unk20 = D_801F8BD0[4].unk21 = D_801F8BD0[4].unk22 = 0xFF;
        }
        if (D_801FAA90[D_80202218].unk1A[12] == 0 && D_801ED650 < D_801FAA90[D_80202218].unkE0[12]) {
            D_801F8BD0[5].unk20 = D_801F8BD0[5].unk21 = D_801F8BD0[5].unk22 = 0x64;
        } else {
            D_801F8BD0[5].unk20 = D_801F8BD0[5].unk21 = D_801F8BD0[5].unk22 = 0xFF;
        }
        if (D_801FAA90[D_80202218].unk1A[13] == 0 && D_801ED650 < D_801FAA90[D_80202218].unkE0[13]) {
            D_801F8BD0[6].unk20 = D_801F8BD0[6].unk21 = D_801F8BD0[6].unk22 = 0x64;
        } else {
            D_801F8BD0[6].unk20 = D_801F8BD0[6].unk21 = D_801F8BD0[6].unk22 = 0xFF;
        }
        if (D_801FAA90[D_80202218].unk1A[10] == 0 && D_801ED650 < D_801FAA90[D_80202218].unkE0[10]) {
            D_801F8BD0[7].unk20 = D_801F8BD0[7].unk21 = D_801F8BD0[7].unk22 = 0x64;
        } else {
            D_801F8BD0[7].unk20 = D_801F8BD0[7].unk21 = D_801F8BD0[7].unk22 = 0xFF;
        }
        if (D_801FAA90[D_80202218].unk1A[11] == 0 && D_801ED650 < D_801FAA90[D_80202218].unkE0[11]) {
            D_801F8BD0[8].unk20 = D_801F8BD0[8].unk21 = D_801F8BD0[8].unk22 = 0x64;
        } else {
            D_801F8BD0[8].unk20 = D_801F8BD0[8].unk21 = D_801F8BD0[8].unk22 = 0xFF;
        }
        if (D_801FAA90[D_80202218].unk1A[5] == 0 && D_801ED650 < D_801FAA90[D_80202218].unkE0[5]) {
            D_801F8BD0[10].unk20 = D_801F8BD0[10].unk21 = D_801F8BD0[10].unk22 = 0x64;
        } else {
            D_801F8BD0[10].unk20 = D_801F8BD0[10].unk21 = D_801F8BD0[10].unk22 = 0xFF;
        }
        return;
    }

    /* Every readout halves the distance to its target, and the second pair
     * doubles as the alpha of the entry's queued text. */
    for (i = 0; i < 9; i++) {
        m = &D_80284DC0[i];
        if (m->unk04 != m->unk00) {
            m->unk00 = m->unk00 + (m->unk04 - m->unk00) / 2;
        }
        if (m->unk0C != m->unk08) {
            m->unk08 = m->unk08 + (m->unk0C - m->unk08) / 2;
        }
        if (m->unk14 != NULL) {
            m->unk14->a = m->unk08;
        }
    }

    func_801D2150(D_80284DC0[1].unk14->text, "%8d", D_80290188);

    /* Three lives pips, filled or empty, drawn from the same two templates. */
    for (i = 0; i < 3; i++) {
        o = (i < D_80290194) ? &D_8028F5A0 : &D_8028F618;
        o->unk18 = o->unk1C = D_80284DC0[2].unk00;
        o->unk23 = D_80284DC0[2].unk08;
        o->unk0C = (f32)(i * 0x10 + 0x20);
        func_8014B110(o);
    }

    D_8028F708.unk10 = 210.0f;
    D_8028F708.unk18 = D_8028F708.unk1C = D_80284DC0[3].unk00;
    D_8028F708.unk23 = D_80284DC0[3].unk08;
    D_8028F708.unk0C = 280.0f;
    func_8014B110(&D_8028F708);

    for (i = 0; i < 4; i++) {
        D_80284DC0[3].unk14->text[i] = 0;
    }
    /* Clamped to zero without a branch, the way the ROM computes it. */
    func_801D2150(D_80284DC0[3].unk14->text, "%2d", D_80290190 & (~D_80290190 >> 31));
    D_80284DC0[3].unk14->text[func_801D20F8(D_80284DC0[3].unk14->text)] = '*';
    D_80284DC0[3].unk14->text[func_801D20F8(D_80284DC0[3].unk14->text) + 1] = 0;

    if (D_801E7530[0].unk01 == 13 || D_801E7530[0].unk01 == 18 || D_801E7530[0].unk01 == 23 ||
        D_801E7530[0].unk01 == 40 || D_801E7530[0].unk01 == 28) {
        /* Boss levels: one panel per full boss-bar segment, then the partly
         * drained segment, forced white while the boss flashes. */
        for (i = 0; i < D_802997BC->unk00; i++) {
            D_8028DA40[i].unk0C = (f32)(i * 0x20 + 0x2C);
            func_8014B110(&D_8028DA40[i]);
        }
        if (D_802997BC->unk30 == 0) {
            return;
        }
        D_8028DA40[i].unk1C = D_8028DA40[i].unk18 = ((0x14 - D_802997BC->unk30) << 7) + 0x400;
        D_8028DA40[i].unk0C = (f32)(i * 0x20 + 0x40);
        D_8028DA40[i].unk23 = D_802997BC->unk30 * 255 / 20;
        if (D_802997BC->unk30 >= 0x14) {
            r = D_8028DA40[i].unk20;
            g = D_8028DA40[i].unk21;
            b = D_8028DA40[i].unk22;
            D_8028DA40[i].unk20 = 0xFF;
            D_8028DA40[i].unk21 = 0xFF;
            D_8028DA40[i].unk22 = 0xFF;
        }
        func_8014B110(&D_8028DA40[i]);
        if (D_802997BC->unk30 < 0x14) {
            return;
        }
        D_8028DA40[i].unk20 = r;
        D_8028DA40[i].unk21 = g;
        D_8028DA40[i].unk22 = b;
        return;
    }

    if (D_80299398 != 0) {
        D_80289320.unk23 = D_80284DC0[0].unk08;
        D_80289320.unk18 = D_80289320.unk1C = D_80284DC0[0].unk00;
        func_8014B110(&D_80289320);
        if (D_8029018C >= D_80299398 && D_80299398 > 0) {
            /* All collected: pulse the label. The 2147483648.0f in the pool is
             * gcc's float-to-unsigned bias for the u8 store, not a constant the
             * author wrote. */
            D_80284DC0[0].unk14->b = 0x80;
            D_80284DC0[0].unk14->g = D_80284DC0[0].unk14->r =
                func_80149724(3.0f, (f32)D_802004E0, 0) * 64.0f + 127.0f + 64.0f;
        } else {
            D_80284DC0[0].unk14->b = 0;
            D_80284DC0[0].unk14->g = D_80284DC0[0].unk14->r = 0xFF;
        }
        func_801D2150(D_80284DC0[0].unk14->text, "%d/%d", D_8029018C, D_80299398);
    }

    gDPPipeSync(D_80202240++);
    gDPSetRenderMode(D_80202240++, 0x0F0A4000);
    gDPPipeSync(D_80202240++);
    gDPSetCycleType(D_80202240++, 0x00300000);

    /* Up to five bars in a two-column grid, each with a wobbling tip made of
     * one-pixel rectangles. The skip test is spelled positively -- three ors
     * around the body rather than a negated `continue` guard -- because fold
     * merges the first two terms into the ROM's single bitwise test. */
    for (i = 0, j = 0; i < 15; i++) {
        if (D_8029019C[i] < 3) {
            continue;
        }
        if (D_8029F5C8 == 0 || i < 7 || i >= 13) {
            gDPSetFillColor(D_80202240++,
                            (GPACK_RGBA5551(D_801F19C0[i + 1].r, D_801F19C0[i + 1].g,
                                            D_801F19C0[i + 1].b, 1) << 16) |
                            GPACK_RGBA5551(D_801F19C0[i + 1].r, D_801F19C0[i + 1].g,
                                           D_801F19C0[i + 1].b, 1));
            if (D_8029019C[i] < 10) {
                t = (D_8029019C[i] - 10) * 3;
                sp10[j] = ((j & 1) != 0) ? -t : t;
            } else {
                sp10[j] = 0;
            }
            x = (j % 2) * 260 + D_801ED648 + sp10[j];
            y = (j / 2) * D_801ED640 + D_801ED644;
            gfx = D_80202240++;
            gfx->w0 = 0xF6000000 | (((x + 8) & 0x3FF) << 14) | ((y & 0x3FF) << 2);
            h = D_8029019C[i] / 18;
            if (h > 0x38) {
                h = 0x38;
            }
            gfx->w1 = ((x & 0x3FF) << 14) | (((y - h) & 0x3FF) << 2);
            if (D_8029019C[i] >= 10) {
                for (k = 0; k < D_801ED64C; k++) {
                    if (k < D_801ED64C / 2) {
                        xx = x + func_80147000(8) + sp10[j];
                        h = D_8029019C[i] / 18;
                        if (h > 0x38) {
                            h = 0x38;
                        }
                        d = h + 1;
                        gDPFillRectangle(D_80202240++, xx, y - d, xx + 1, y - d + 1);
                    } else {
                        xx = x + func_80147000(8) + sp10[j];
                        if (func_80147000(2) == 1) {
                            h = D_8029019C[i] / 18;
                            if (h > 0x38) {
                                h = 0x38;
                            }
                            d = h + 3;
                            gDPFillRectangle(D_80202240++, xx, y - d, xx, y - d);
                        } else {
                            h = D_8029019C[i] / 18;
                            if (h > 0x38) {
                                h = 0x38;
                            }
                            d = h + 2;
                            gDPFillRectangle(D_80202240++, xx, y - d, xx + 1, y - d + 1);
                        }
                    }
                }
            }
            gDPPipeSync(D_80202240++);
            j++;
            if (j == 5) {
                break;
            }
        }
    }

    gDPPipeSync(D_80202240++);
    gSPDisplayList(D_80202240++, D_801ED4A8);
    gSPDisplayList(D_80202240++, D_801ED430);

    /* Second pass over the same bars, placing the sprite that caps each one. */
    for (i = 0, j = 0; i < 15; i++) {
        if (D_8029019C[i] < 3) {
            continue;
        }
        if (D_8029F5C8 == 0 || i < 7 || i >= 13) {
            D_8028F3D0[j].unk0C = (f32)((j % 2) * 260 + (sp10[j] + 0x22));
            func_8014B110(&D_8028F3D0[j]);
            j++;
            if (j == 5) {
                break;
            }
        }
    }
}
