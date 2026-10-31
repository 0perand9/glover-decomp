/*
 * code_8019A990 -- vram 0x8019A990-0x801A6820, 36 functions, 48784 bytes.
 *
 * Object 7 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 43, ROM 0xB830..0xC0E0
 * (vram 0x8010A830..0x8010B0E0).  notes/TU_MAP.md's stamp oracle says a
 * file's literals begin at its "$Revision:" pair + 0x24, and
 * 0x8010A854 is referenced by func_8019A990 -- the first
 * rodata-referencing function of this text range.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.
 *
 * LOWER SEAM 0x8019A990.  FILL -- 8 bytes of 0000C800 00000000 at 0x8019A988; see code_80197360.
  check_boundaries.py sees only the second of the two words and reports
  "PAD, 1 zero word", which on its own would be a bet, not a proof. The
  proof is the first word: cc1's nop is always 0x00000000 and it has no
  reason to shift $zero into $t9.
 *
 * UPPER SEAM 0x801A6820.  FILL -- 12 bytes at 0x801A6814, "  `.L....3.1".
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

/* The five sub-objects this file's functions reach through Unk300's pointer
 * block at 0xCC..0xDC.  Only the fields that are touched are recovered, and
 * whether some of these are really one type seen through different slots is
 * NOT established -- UnkD0 is 0x50 bytes (src/code_80191120.c's func_80195CD4
 * sets unkD0 = &D_801ED8F0[i] and the ROM's index math is i*0x50) and SpanR
 * fits inside 0x50 too, but nothing yet forces them together, and UnkD4 reads
 * offset 2 with "lb" where SpanR reads it with "lh". */
typedef struct UnkCC {
    /* 0x00 */ u8  pad00[0x8];
    /* 0x08 */ f32 unk08;
} UnkCC;

typedef struct UnkD0 {
    /* 0x00 */ u8  pad00[0x18];
    /* 0x18 */ f32 unk18;
    /* 0x1C */ u8  pad1C[0x2C];
    /* 0x48 */ f32 unk48;
    /* 0x4C */ u8  pad4C[0x4];
} UnkD0;

typedef struct UnkD4 {
    /* 0x00 */ u8  pad00[0x2];
    /* 0x02 */ s8  unk02;
    /* 0x03 */ u8  pad03[0x2D];
    /* 0x30 */ s16 unk30;
} UnkD4;

typedef struct UnkD8 {
    /* 0x000 */ u8  pad000[0x70];
    /* 0x070 */ f32 unk70;
    /* 0x074 */ f32 unk74;
    /* 0x078 */ u8  pad078[0x110];
    /* 0x188 */ u8  unk188;
    /* 0x189 */ u8  unk189;
} UnkD8;

typedef struct Vec3 {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
} Vec3;

typedef struct SpanR {
    /* 0x00 */ u8  pad00[0x2];
    /* 0x02 */ s16 unk02;
    /* 0x04 */ s32 unk04;
    /* 0x08 */ u8  pad08[0x4];
    /* 0x0C */ f32 len;
    /* 0x10 */ u8  pad10[0x38];
    /* 0x48 */ Vec3 *unk48;
    /* 0x4C */ f32 start;
} SpanR;

/* The object this file is mostly about, 0x300 bytes.  Name and size from
 * src/code_80182090.c, which declares "extern Unk300 D_802996E8[]" and
 * "func_80197794(Unk300 *, s32, s32)".
 *
 * This replaces three overlapping partial views that were carried separately
 * (ObjT, ObjR, and src/code_80197360.c's ObjK).  They are one type, and the
 * chain that shows it is: func_801A28AC below passes &D_802996E8[i] to
 * func_8019321C, which writes 0x250/0x254/0x255/0x258; func_80198C20 in
 * code_80197360 passes ONE pointer to func_801A297C, func_801A40F4 and
 * func_801A446C while itself touching 0x248/0x24A/0x258/0x278/0xDC; and
 * code_80197360's already-matching func_801982F0 writes the same
 * 0x250/0x254/0x255/0x258 block.  So the 0x24x/0x25x state block and the
 * 0xCC..0xDC pointer block belong to the same object. */
typedef struct Unk300 {
    /* 0x000 */ u8  pad000[0x22];
    /* 0x022 */ s8  unk022;
    /* 0x023 */ u8  pad023[0x5];
    /* 0x028 */ s32 flags;
    /* 0x02C */ u8  pad02C[0x4];
    /* 0x030 */ f32 unk030;
    /* 0x034 */ Vec3 unk034;
    /* 0x040 */ u8  pad040[0x18];
    /* 0x058 */ f32 unk058;
    /* 0x05C */ f32 unk05C;
    /* 0x060 */ f32 unk060;
    /* 0x064 */ u8  pad064[0xC];
    /* 0x070 */ f32 unk070;
    /* 0x074 */ u8  pad074[0x8];
    /* 0x07C */ f32 unk07C;
    /* 0x080 */ u8  pad080[0x4];
    /* 0x084 */ f32 unk084;
    /* 0x088 */ f32 unk088;
    /* 0x08C */ f32 unk08C;   /* only ever written 0.0f (sw $zero); float by neighbourhood */
    /* 0x090 */ u8  pad090[0x1C];
    /* 0x0AC */ f32 unkAC;
    /* 0x0B0 */ f32 unkB0;
    /* 0x0B4 */ f32 unkB4;
    /* 0x0B8 */ f32 unkB8;
    /* 0x0BC */ f32 unkBC;
    /* 0x0C0 */ f32 unkC0;
    /* 0x0C4 */ f32 unkC4;
    /* 0x0C8 */ u8  pad0C8[0x4];
    /* 0x0CC */ UnkCC *unkCC;
    /* 0x0D0 */ UnkD0 *unkD0;
    /* 0x0D4 */ UnkD4 *unkD4;
    /* 0x0D8 */ UnkD8 *unkD8;
    /* 0x0DC */ SpanR *unkDC;
    /* 0x0E0 */ u8  pad0E0[0x4];
    /* 0x0E4 */ s16 unkE4;
    /* 0x0E6 */ u8  pad0E6[0x162];
    /* 0x248 */ s16 unk248;
    /* 0x24A */ u8  pad24A[0xE];
    /* 0x258 */ s32 unk258;
    /* 0x25C */ s32 unk25C;
    /* 0x260 */ u8  pad260[0xC];
    /* 0x26C */ s32 unk26C;   /* countdown/timer: ==1 branch, >=2 decrement */
    /* 0x270 */ u8  pad270[0x8];
    /* 0x278 */ s16 unk278;
    /* 0x27A */ s16 unk27A;
    /* 0x27C */ u8  pad27C[0x14];
    /* 0x290 */ Vec3 unk290;
    /* 0x29C */ Vec3 unk29C;
    /* 0x2A8 */ u8  pad2A8[0x20];
    /* 0x2C8 */ u8  unk2C8[0x38];
} Unk300;

extern Unk300 D_802996E8[];

/* 1.0f, and it is this object's own compiler pool entry -- 0x8010A8A0 is
 * inside rcsid run 43, which is this TU's run (see notes/MAIN1F_CARVE.md).
 * It has to be spelled as an extern for now because the run is not yet carved
 * as a .rodata subsegment, so cc1 cannot emit the pool. Whoever carves run 43
 * should turn this back into a plain 1.0f literal and check the run's size
 * does not change. Same convention as src/code_80139D70.c and five others. */
extern f32 D_8010A8A0;
extern s32 D_802004E0;

extern s8 D_801E7531;

/* Pool literals of this object's own rcsid run 43 (ROM 0xB830..0xC0E0), which
 * notes/MAIN1F_CARVE.md records but deliberately does not carve as a .rodata
 * subsegment.  Same interim convention as D_8010A8A0 above: extern now, plain
 * literals once the run is carved.  The 8-aligned ones needed no new symbol;
 * the 4-mod-8 doubles are declared in linker_scripts/hardcoded_syms.txt. */
extern f32 D_8010A91C;
extern f32 D_8010A920;
/* 0.7, at a 4-mod-8 address, which is why the ROM loads it as a pair of lwc1
 * and why splat never labelled it -- it is only reachable as
 * "D_8010A920 + 0x4".  Declared in linker_scripts/hardcoded_syms.txt. */
extern f64 D_8010A924;
extern f32 D_8010A8CC;
extern f32 D_8010A8D0;
extern f32 D_8010A8D4;
extern f32 D_8010AA1C;
extern f64 D_8010AA20;
extern f32 D_8010AA28;
extern f32 D_8010AEF0;
extern f32 D_8010AEF4;
extern f64 D_8010AEF8;
extern f32 D_801EFFC8;

extern Vec3 D_8029030C;

/* arg1 is the object's own position, not a byte buffer: the ROM passes
 * &o->unk034, and func_80148EBC -- a Vec3 distance, per src/code_80188F90.c --
 * is called on that same address here. */
extern void func_80178134(s32 arg0, Vec3 *arg1, s32 arg2, s32 arg3);
extern f32  func_80148EBC(Vec3 *a, Vec3 *b);
extern s32  func_80149044(Vec3 *a, Vec3 *b);
extern void func_801785E0(void *arg0, s32 arg1, s32 arg2, Vec3 *arg3, s32 arg4);
extern void func_8014D61C(s32 a, s32 b, s32 c, s32 d, s32 e);
extern void func_801BA0E0(Vec3 *p, f32 a, f32 b, void *o, f32 c, f32 d);
extern void func_801B9974(Vec3 *p, s32 a, f32 b, f32 c, s32 d, s32 e);
extern void func_80195D50(Unk300 *o);
extern f32  D_8010A8D8;
extern f32  D_8010A8DC;
extern void func_80149428(Vec3 *dst, Vec3 *a, Vec3 *b);
extern f32  func_80147460(f32 y, f32 x);
extern f32  func_801496C8(f32 a);

/* The FIFTH argument is an f32, and func_8019B658 proves it: the ROM passes a
 * pooled float constant there (lwc1 D_8010A8D0 / swc1 0x10($sp)).  Callers
 * that pass zero show `sw $zero,0x10($sp)` instead, which is not evidence of
 * an integer parameter -- gcc 2.7's movsf stores a CONST_DOUBLE 0.0 straight
 * to memory with `sw $0`.  src/code_80182090.c, src/code_80191120.c and
 * src/code_8014A5C0.c all declare arg4 as s32 and match because all of their
 * call sites pass 0; they should adopt f32. */
extern void func_80133998(void *o, s32 arg1, s32 arg2, s32 arg3, f32 arg4);
extern s32  func_80147000(s16 arg0);
extern void func_8019321C(Unk300 *o);
extern void func_80197794(Unk300 *o, s32 arg1, s32 arg2);

/* func_8019DCE4's callees and data. */
extern f32  sqrtf(f32 x);
extern Vec3 D_8029F9AC;
extern Vec3 D_8029F9D0;
/* Pool literal of this object's own rcsid run 43; interim extern like
 * D_8010A8A0 above -- becomes a plain float literal once run 43 is carved. */
extern f32  D_8010AA2C;
extern void func_80148D0C(Vec3 *a, Vec3 *b, f32 s);
extern f32  func_80148E48(Vec3 *a, Vec3 *b);
extern void func_80193298(Unk300 *o, Vec3 *v, s32 a2, s32 a3);
extern void func_80160228(Unk300 *o, s32 arg1);
extern void func_801A9054(Unk300 *o, s32 arg1, s32 arg2);

/* func_8019DEE8's callees and run-43 pool literals (all single-lwc1 -> f32). */
extern f32  D_8010AA30, D_8010AA34, D_8010AA38, D_8010AA3C, D_8010AA40;
extern f32  D_8010AA44, D_8010AA48, D_8010AA4C, D_8010AA50, D_8010AA54;
extern void func_801936CC(Unk300 *o, Vec3 *v, s32 arg2, s32 arg3);
extern void func_80178704(void *arg0);
extern void func_80149318(Vec3 *dst, Vec3 *src);
extern void func_801B66D4(s32 arg0, Vec3 *arg1, Vec3 *arg2, s32 arg3, s32 arg4);
extern void func_801B7984(Vec3 *p, f32 a);
/* Defined lower in this file (still a GLOBAL_ASM pragma).  A prototype in scope
 * is load-bearing: it takes two trailing f32s, so default promotions would
 * change the call. */
void func_801A02A0(Vec3 *p, s32 a, f32 b, f32 c);

/* func_8019D294's data and run-43 pool literals.  D_8010A9D8 (2.0f) is the one
 * reused across the two func_80147000 calls; "const" sets RTX_UNCHANGING_P so
 * cc1 hoists the single lwc1 into callee-saved $f20 instead of reloading it --
 * a plain extern stays memory-dependent and reloads, dropping $f20 and two
 * instructions.  No pool is emitted either way (the bytes live in run 43). */
extern Vec3 D_801ED3C4;
extern s32  D_802AA708;
extern f32  D_8010A9B4, D_8010A9B8, D_8010A9BC, D_8010A9C0, D_8010A9C4;
extern f32  D_8010A9C8, D_8010A9CC, D_8010A9D0, D_8010A9D4;
extern const f32 D_8010A9D8;
extern f32  D_8010A9DC, D_8010A9E0, D_8010A9E4, D_8010A9E8;

/* Forward declaration for a function defined LOWER in this file than its
 * first caller.  It is load-bearing, not tidiness: without a prototype in
 * scope cc1 applies the default argument promotions, so the f32 goes out as a
 * double (cvt.d.s $f12,$f12) and the pointer lands in $a2 instead of $a1.
 * try_match cannot see this, because in a standalone candidate the callee is
 * an extern with a prototype -- it took a linked `make verify` to find. */
s32 func_801A2944(f32 x, Unk300 *o);

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_8019A990.s")

void func_8019B02C(Unk300 *o, f32 v) {
    o->unkAC = 0.0f;
    o->unkB4 = 0.0f;
    o->unkB0 = D_8010A8A0;
    if (D_802004E0 & 1) {
        o->unkB8 = v;
    } else {
        o->unkB8 = -v;
    }
    o->flags &= ~0x20;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_8019B078.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_8019B3DC.s")

/* A real switch, unlike func_80194CC8's next door.  Four single-valued cases
 * balance to a root of 6 with {5} on the left and {9,15} on the right, which
 * is where the ROM's "beq 6 / slti 7 + beqz / beq 5" tree comes from; 9 and
 * 15 are not contiguous so group_case_nodes leaves them two nodes sharing one
 * label.  The case bodies come out in source order, so the ROM's layout fixes
 * the order below as 9/15, then 5, then 6.
 *
 * $f20 holds the 0.0f in case 5 because it has to survive two calls, and
 * case 6 gets $f0 because it has none; $f21 is saved only because gcc saves
 * callee-saved FP registers in even/odd pairs. */
void func_8019B658(Unk300 *o) {
    switch (o->unkDC->unk02) {
    case 9:
    case 15:
        if (func_80148EBC(&o->unk034, &D_8029030C) <= D_8010A8CC) {
            func_80133998(o, 5, 0, 0, D_8010A8D0);
        }
        break;
    case 5:
        o->unk058 = o->unk060 = 0.0f;
        o->unk088 = o->unk07C;
        if (o->unkDC->unk04 != 0) {
            if (D_8010A8D4 < func_80148EBC(&o->unk034, &D_8029030C)) {
                func_80133998(o, 6, 0, 0, 0.0f);
                func_80133998(o, 15, 1, 1, 0.0f);
            }
        }
        break;
    case 6:
        o->unk058 = o->unk060 = 0.0f;
        o->unk088 = o->unk07C;
        break;
    }
}

void func_8019B7AC(Unk300 *o) {
    if (o->unkE4 == 0x17 && o->unk25C == 1 && o->unkDC->unk02 != 0xC) {
        func_80178134(0x68, &o->unk034, 0x64, 0x80);
    }
    if (o->unk258 != 0) {
        if (o->unk258 == 2) {
            func_801785E0(o->unk2C8, 0x69, 0x64, &o->unk034, 0x80);
        }
        o->unkDC->len = o->unkDC->unk48[o->unkDC->unk02].y * 2.0f;
        if (o->unk258 >= 0x64 && o->unkDC->unk02 != 0xC) {
            func_80133998(o, 0xC, 0, 0, 0.0f);
            o->unk278 = 0x64;
        }
    }
    if (o->unk022 != 2 && o->unkDC->unk02 == 0xC && o->unkDC->unk04 != 0) {
        func_8014D61C(0xFF, 0xC8, 0x32, 0xFF, -0x14);
        func_801BA0E0(&o->unk034, 60.0f, 180.0f, o, D_8010A8D8, D_8010A8DC);
        func_801B9974(&o->unk034, 0xE, 2500.0f, 1250.0f, 1, 3);
        func_80178134(0x6A, &o->unk034, 0xFF, 0x80);
        func_80195D50(o);
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_8019B968.s")

/* The second comparison is spelled field-first ("start > K") and not
 * constant-first ("K < start"), and the ROM discriminates: cc1 generates the
 * two operand loads in source order, so the constant-first spelling loads K
 * into $f2 and the field into $f0 and emits "c.lt.s $f2,$f0".  The ROM loads
 * the field first and compares "c.lt.s $f0,$f2" -- 43/47 against 47/47, four
 * words, no length change.  The first comparison is already field-first.
 *
 * The "lw $v1,0xDC($a0)" at the end of the first if-body is not a second
 * source-level read: the three stores invalidate the cached load (both are
 * struct MEMs, so they alias in gcc 2.7), and the fall-through path keeps the
 * original. */
void func_8019BF64(Unk300 *o) {
    if (o->unkDC->unk02 == 15) {
        if (o->unkDC->start < D_8010A91C) {
            o->unk058 = o->unk05C = o->unk060 = 0.0f;
        }
        if (o->unkDC->unk02 == 15) {
            if (o->unkDC->start > D_8010A920) {
                o->unk058 = o->unk058 * D_8010A924;
                o->unk05C = o->unk05C * D_8010A924;
                o->unk060 = o->unk060 * D_8010A924;
            }
        }
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_8019C020.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_8019C52C.s")

/* Reaction handler keyed on the span type unkDC->unk02, in four blocks.
 *
 * A real switch (cases 15, 9, 5, 0xC) whose bodies come out in source order;
 * case 9 uses "||" short-circuit pairs, cases 15/5/0xC a single test.  Then
 * three independent re-reads of unkDC->unk02: ==9 toggles flag bit 0x1000000;
 * ==0xC spawns a jittered Vec3 via func_801B66D4 and sets unk070 to 0.96, else
 * copies unkD0->unk18 into unk070; ==5 gates a func_801B9974 on a start range.
 *
 * FP compares are spelled field-first ("start > K") per the func_8019BF64
 * idiom.  The run-43 pool constants are externs (see the block above), which
 * reproduces the ROM's lwc1-from-pool loads without cc1 emitting a duplicate
 * pool; 2.0f (D_8010A9D8) is extern const so it hoists into $f20 and is reused
 * across both func_80147000 calls, matching the ROM's single load. */
void func_8019D294(Unk300 *o) {
    Vec3 sp18;

    switch (o->unkDC->unk02) {
    case 15:
        if (func_801A2944(D_8010A9B4, o)) {
            func_80178134(0x2E, &o->unk034, 0xA, 0x80);
        } else if (func_801A2944(D_8010A9B8, o)) {
            func_80178134(0x2F, &o->unk034, 0xA, 0x80);
        }
        break;
    case 9:
        if (func_801A2944(D_8010A9BC, o) || func_801A2944(D_8010A9C0, o)) {
            func_80178134(0x2E, &o->unk034, 0xA, 0x80);
        } else if (func_801A2944(D_8010A9C4, o) || func_801A2944(D_8010A9C8, o)) {
            func_80178134(0x2F, &o->unk034, 0xA, 0x80);
        }
        break;
    case 5:
        if (func_801A2944(D_8010A9CC, o)) {
            func_80178134(0x2C, &o->unk034, 0xFF, 0x80);
        }
        break;
    case 0xC:
        if (func_801A2944(D_8010A9D0, o)) {
            func_80178134(0x2D, &o->unk034, 0x64, 0x80);
        }
        break;
    }

    if (o->unkDC->unk02 == 9) {
        o->flags |= 0x1000000;
    } else {
        o->flags &= ~0x1000000;
    }

    if (o->unkDC->unk02 == 0xC) {
        if (o->unkDC->start > D_8010A9D4) {
            sp18.x = o->unk034.x + (f32)func_80147000(5) - D_8010A9D8;
            sp18.y = o->unk034.y - o->unk030 + D_8010A9DC;
            sp18.z = o->unk034.z + (f32)func_80147000(5) - D_8010A9D8;
            func_801B66D4(0, &sp18, &D_801ED3C4, 0, 0);
        }
        o->unk070 = D_8010A9E0;
    } else {
        o->unk070 = o->unkD0->unk18;
    }

    if (o->unkDC->unk02 == 5) {
        if (o->unkDC->start > D_8010A9E4 && o->unkDC->start < D_8010A9E8) {
            if (D_802AA708 == 0) {
                func_801B9974(&o->unk034, 0x32, 700.0f, 350.0f, 1, 2);
            }
        }
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_8019D58C.s")

/* sp10 is declared before sp20 because the ROM puts it at frame-vars offset 0
 * (BLK locals get their slots in declaration order, 12 bytes each rounded to
 * 16, so 0x10 and 0x20 with a 16-byte argument area below).
 *
 * sp20.y is deliberately never written -- the ROM writes only 0x20 and 0x28 of
 * that slot.  Nothing here READS it; func_80149428 receives the address, so
 * this reproduces the original's behaviour rather than relying on an
 * uninitialised value. */
void func_8019DB7C(Unk300 *o) {
    Vec3 sp10;
    Vec3 sp20;

    if (o->unkE4 == 0x17 && o->unk25C == 2) {
        func_80178134(0x68, &o->unk034, 0x32, 0x8C);
    }
    if (o->unkD8->unk188 != 0) {
        if (o->unkDC->unk02 != 7) {
            if (func_801A2944(D_8010AA1C, o) != 0) {
                func_80178134(0xDA, &o->unk034, 0x32, 0x80);
            }
            o->unk058 = o->unk058 * D_8010AA20;
            o->unk060 = o->unk060 * D_8010AA20;
        }
        if (o->unk248 == 0) {
            if (func_80149044(&o->unk290, &o->unk034) == 0) {
                sp20.x = o->unk290.x + o->unk29C.x / D_8010AA28;
                sp20.z = o->unk290.z + o->unk29C.z / D_8010AA28;
                func_80149428(&sp10, &sp20, &o->unk034);
                o->unk088 = func_801496C8(func_80147460(sp10.x, sp10.z));
                func_80197794(o, 1, 0);
                o->unk248 = 0x50;
            }
        }
    }
}

/* Per-frame update for a burrowing/charge behaviour.  Four independent blocks:
 *
 * 1. The unk26C timer.  "unk26C == 1 && unk278 == 0" then an else-if "unk26C
 *    >= 2" decrement: cc1 keeps $v1 (the loaded timer) live and hoists the
 *    else's "< 2" slti into both branch delay slots, which is why the ROM
 *    shows "slti $v0,$v1,0x2" twice with no separate reload.  "o->unk26C =
 *    0x14;" is a statement before the func_80148D0C call -- reorg drops its
 *    "sw $v0" (v0 still holding 0x14) into the jal's delay slot.
 * 2. The acquire block: a distance test func_80148E48(&pos,&target) <= K, with
 *    the result-first operand order the ROM's "c.le.s $f0,$f2" demands.
 * 3. The unkDC->unk02 == 0xC facing block: subtract the global target Vec3
 *    D_8029030C component-wise into a scratch Vec3, then two atan2/asin-style
 *    angle computations.  The sqrt.s + NaN-path "jal func_801C4030" is cc1's
 *    own inline expansion of the declared sqrtf(); func_801C4030 is sqrtf's
 *    address, aliased in hardcoded_syms.txt, and is NOT a source-level call.
 * 4. The unkDC->unk02 == 3 && unk25C == 1 block.
 *
 * (Vec3 *)&o->unk058 is this object's own three scalar f32s 0x58/0x5C/0x60
 * (used as scalars in sibling func_8019B658) handed to func_80148D0C as a
 * Vec3*. */
void func_8019DCE4(Unk300 *o) {
    Vec3 sp10;

    if (o->unk26C == 1 && o->unk278 == 0) {
        if (o->flags & 0x4000000) {
            o->unk26C = 0x14;
            func_80148D0C(&D_8029F9D0, (Vec3 *)&o->unk058, 3.0f);
        }
        if (o->unk248 == 0) {
            o->unk248 = 0x64;
            o->unk26C = 0;
        }
        func_80193298(o, &D_8029F9AC, 0, 0x2001);
    } else if (o->unk26C >= 2) {
        o->unk26C = o->unk26C - 1;
    }

    if (o->unk258 == 0 && o->unk248 == 0) {
        if (func_80148E48(&o->unk034, &D_8029F9AC) <= D_8010AA2C) {
            o->unk248 = 0x96;
            o->unk26C = 1;
        }
    }

    if (o->unkDC->unk02 == 0xC) {
        sp10.x = o->unk034.x - D_8029030C.x;
        sp10.y = o->unk034.y - D_8029030C.y;
        sp10.z = o->unk034.z - D_8029030C.z;
        o->unk088 = func_801496C8(func_80147460(sp10.x, sp10.z));
        o->unk084 = func_801496C8(func_80147460(-sp10.y, sqrtf(sp10.x * sp10.x + sp10.z * sp10.z)));
        o->unk08C = 0.0f;
        func_80160228(o, 1);
        func_80160228(o, 0);
    }

    if (o->unkDC->unk02 == 3 && o->unk25C == 1) {
        func_80178134(0x66, &o->unk034, 0x64, 0x80);
        func_801A9054(o, 0xA, 0);
        o->unk084 = 0.0f;
    }
}

/* Larger reaction handler, four independent "if (unkDC->unk02 == K)" blocks
 * (K = 11, 5, 9, 10) each re-loading unkDC->unk02 -- NOT a switch -- plus a
 * final unkE4 == 0x17 block.
 *
 * unk2C8 is read in place through the existing u8[0x38] buffer: word 0
 * (*(s32*)o->unk2C8) is the active-effect handle, word 1 a countdown
 * decremented by 5 until <= 0, then func_80178704 stops it.  Kept as the array
 * so sibling func_8019B7AC's "func_801785E0(o->unk2C8, ...)" (array decay) is
 * undisturbed.
 *
 * sp18/sp28 field order is x, z, y: the .y assignment is last in source for
 * both (writing x,y,z scores 177/216).  The run-43 pool floats D_8010AA30..54
 * are externs (single lwc1 each, no reuse, so no "const" needed).  flags
 * gets |= 0x80080000 in the unkE4 branch, &= ~0x80000 in its else.  The shared
 * literal 2 (unk25C == 2 and func_801B9974's last arg) stays in one register. */
void func_8019DEE8(Unk300 *o) {
    Vec3 sp18;
    Vec3 sp28;

    if (o->unkDC->unk02 == 11) {
        func_801936CC(o, &D_8029030C, 0, 1);
    }
    if (o->unkDC->unk02 == 5) {
        if (*(s32 *)o->unk2C8 == 0) {
            func_801785E0(o->unk2C8, 0x26, 0x64, &o->unk034, 0x80);
        }
        if (func_801A2944(D_8010AA30, o)) {
            func_80178134(0x28, &o->unk034, 0x32, 0x80);
        } else if (func_801A2944(D_8010AA34, o)) {
            func_80178134(0x28, &o->unk034, 0x32, 0x80);
        } else if (func_801A2944(D_8010AA38, o)) {
            func_80178134(0x29, &o->unk034, 0x32, 0x80);
        } else if (func_801A2944(D_8010AA3C, o)) {
            func_80178134(0x29, &o->unk034, 0x32, 0x80);
        }
    } else {
        if (*(s32 *)o->unk2C8 != 0) {
            *(s32 *)(o->unk2C8 + 4) -= 5;
            if (*(s32 *)(o->unk2C8 + 4) <= 0) {
                func_80178704(o->unk2C8);
            }
        }
    }
    if (o->unkDC->unk02 == 9) {
        if (func_801A2944(D_8010AA40, o)) {
            func_80178134(0x28, &o->unk034, 0x64, 0x80);
        } else if (func_801A2944(D_8010AA44, o)) {
            func_80178134(0x29, &o->unk034, 0x64, 0x80);
        }
    }
    if (o->unkDC->unk02 == 10) {
        if (func_801A2944(D_8010AA48, o)) {
            func_80178134(0x27, &o->unk034, 0x64, 0x80);
        } else if (func_801A2944(D_8010AA4C, o)) {
            func_80178134(0x27, &o->unk034, 0x64, 0x80);
        }
        if (D_802004E0 & 1) {
            func_80149318(&sp18, &o->unk034);
            sp18.x = sp18.x + (func_80147000(11) - 5);
            sp18.z = sp18.z + (func_80147000(11) - 5);
            sp18.y = o->unk034.y + D_8010AA50;
            sp28.x = func_80147000(5) - 2;
            sp28.z = func_80147000(5) - 2;
            sp28.y = D_8010AA54;
            func_801B66D4(0x12, &sp18, &sp28, 0, 0);
        }
    }
    if (o->unkE4 == 0x17) {
        if (o->unk25C == 2) {
            func_80178134(0x7D, &o->unk034, 0x64, 0x80);
        }
        o->flags |= 0x80080000;
        if (o->unkD8->unk188 != 0 && o->unkD8->unk189 == 0) {
            func_80178134(0x2A, &o->unk034, 0xC8, 0x80);
            func_801B9974(&o->unk034, 6, 2000.0f, 1000.0f, 1, 2);
            func_801B7984(&o->unk034, -20.0f);
            func_801A02A0(&o->unk034, 0x14, -28.5f, 0.3f);
        }
    } else {
        o->flags &= ~0x80000;
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_8019E248.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_8019E538.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_8019E7E8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_8019F0B8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_8019F9F4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_801A0064.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_801A02A0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_801A0444.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_801A1558.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_801A21B8.s")

/* Two givs, and they are what the source shape has to produce: the field
 * accesses go through the symbol indexed by i*0x300 ($s0), while &arr[i] gets
 * its own walking pointer ($s1).  That is the array-form/pointer-form split in
 * tools/MATCHING_GUIDE.md -- writing D_802996E8[i] for the fields and taking
 * &D_802996E8[i] for the calls gives exactly the ROM's pair. */
void func_801A28AC(void) {
    s32 i;

    for (i = 1; i < 3; i++) {
        if (D_802996E8[i].unk258 == 0) {
            func_8019321C(&D_802996E8[i]);
            func_80197794(&D_802996E8[i], 2, 1);
            D_802996E8[i].unk27A = 300;
        }
    }
}

/* "does [x, x + len) contain start". The ROM's single nop after each FP
 * compare is the game assembler's hazard rule, not something the C controls. */
s32 func_801A2944(f32 x, Unk300 *o) {
    SpanR *s = o->unkDC;

    if ((x <= s->start) && (s->start < (x + s->len))) {
        return 1;
    }
    return 0;
}

/* "D_802004E0 % 10 == 0" and not "== D_802004E0 / 10 * 10": the ROM's
 * "bne $a0, $v0" with no subtract is combine folding "(x - y) == 0" into
 * "x == y", which is what the remainder spelling gives.  The sibling
 * func_801A446C below keeps its "subu" because the remainder is compared
 * against something other than zero -- the two together are what fix the
 * spelling. */
void func_801A297C(Unk300 *o) {
    if (o->unkDC->unk02 == 15) {
        if (D_802004E0 % 10 == 0) {
            func_80178134(0x44, &o->unk034, 0x32, 0x80);
        }
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_801A29F0.s")

/* Both chained assignments are ordered by the ROM's store order, which is
 * source order reversed: cc1 evaluates a chain right to left, so the emitted
 * sequence 0x74,0x70 comes from "unk70 = unk74 = v" and 0xBC,0xC4,0xC0 from
 * "unkC0 = unkC4 = unkBC = v".  Writing either chain the other way round
 * swaps the stores (measured). */
void func_801A40F4(Unk300 *o) {
    if (o->unkD4->unk30 != 0) {
        o->unkD4->unk30 = o->unkD4->unk30 - 1;
    }
    if (D_802004E0 == 1) {
        o->unkD8->unk70 = o->unkD8->unk74 = o->unkD0->unk48 / D_8010AEF0;
        o->unkDC->start = D_8010AEF4;
    }
    o->unkC0 = o->unkC4 = o->unkBC =
        o->unkD8->unk70 / o->unkD0->unk48 * D_801EFFC8;
    o->unkCC->unk08 = o->unkD8->unk70 * D_8010AEF8;
}

/* func_801A41B4: byte-exact in .text (174/174) but BLOCKED on run-43 rodata
 * ownership -- it compiler-pools four fixunssfsi 2^31 constants
 * (D_8010AF00..D_8010AF0C), which live in this TU's verbatim-linked run 43.
 * Since no currently-matched function in this TU emits any compiler .rodata,
 * emitting these would duplicate the ROM's bytes and shift the image.  It can
 * only land once run 43 is carved as a ".rodata, code_8019A990" subsegment,
 * which requires the whole TU decompiled so the pools tile the run exactly.
 * Candidate + diagnosis queued in notes/nearmiss/func_801A41B4_174of174_rodata_blocked.c. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_801A41B4.s")

void func_801A446C(Unk300 *o) {
    if (D_802004E0 % 20 == o->unkD4->unk02) {
        if (func_80147000(100) < 20) {
            func_80178134(0xEB, &o->unk034, 0x3C, 0x80);
        }
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_801A44F8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_801A5EDC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/func_801A6170.s")

s32 func_801A67E4(void) {
    if (D_801E7531 >= 0) {
        if (D_801E7531 < 3) {
            return 2;
        }
        if (D_801E7531 < 5) {
            return 1;
        }
    }
    return 0;
}
