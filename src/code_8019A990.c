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
#include "structs.h"
#include "functions.h"
#include "variables.h"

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

/* Declared before UnkD8 because UnkD8 gained a Vec3 member (unk58). */
typedef struct Vec3 {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
} Vec3;

typedef struct UnkD8 {
    /* 0x000 */ u8  pad000[0x58];
    /* 0x058 */ Vec3 unk58;   /* func_801A6170 reads it as a whole Vec3 */
    /* 0x064 */ u8  pad064[0xC];
    /* 0x070 */ f32 unk70;
    /* 0x074 */ f32 unk74;
    /* 0x078 */ u8  pad078[0x26];
    /* 0x09E */ u16 unk9E;    /* func_8019A990's lhu/sh RMW at 0x9E */
    /* 0x0A0 */ u8  pad0A0[0xE8];
    /* 0x188 */ u8  unk188;
    /* 0x189 */ u8  unk189;
} UnkD8;

typedef struct SpanR {
    /* 0x00 */ u8  pad00[0x2];
    /* 0x02 */ s16 unk02;
    /* 0x04 */ s32 unk04;
    /* 0x08 */ u8  pad08[0x4];
    /* 0x0C */ f32 len;
    /* 0x10 */ s16 unk10;     /* func_8019A990's lh at 0x10 */
    /* 0x12 */ u8  pad12[0x36];
    /* 0x48 */ Vec3 *unk48;
    /* 0x4C */ f32 start;
} SpanR;

/* Sub-object views recovered by func_8019C020 / func_8019A990 / func_801A6170
 * (each noted at its use site below). */
typedef struct Unk130 {
    /* 0x00 */ u8  pad00[0x28];
    /* 0x28 */ s32 unk28;
} Unk130;

/* The 0xE4-based state block: func_8019C020 reaches its s16 at 0x278 as
 * 0x194 from a base of (o + 0xE4), which is what pins the base register. */
typedef struct StateE4 {
    /* 0x000 */ u8  pad000[0x194];
    /* 0x194 */ s16 unk194;
} StateE4;

/* The struct behind Unk300.unkC8: a pointer whose field at 0xC is read as an
 * s32 and handed to func_80152220 (func_801A6170). */
typedef struct UnkC8 {
    /* 0x00 */ u8  pad00[0xC];
    /* 0x0C */ s32 unk0C;
} UnkC8;

/* The 20-byte element behind SpanList.unk20; only offset 0x4 (an f32) is
 * touched, by func_801A6170's four decay/grow loops. */
typedef struct SpanElem {
    /* 0x00 */ u8  pad00[0x4];
    /* 0x04 */ f32 unk04;
    /* 0x08 */ u8  pad08[0xC];
} SpanElem;

/* The object D_8029F15C points at: a count at 0x10 and a pointer to an array
 * of 20-byte SpanElem at 0x20 (func_801A6170). */
typedef struct SpanList {
    /* 0x00 */ u8       pad00[0x10];
    /* 0x10 */ s16      unk10;
    /* 0x12 */ u8       pad12[0xE];
    /* 0x20 */ SpanElem *unk20;
} SpanList;

/* 4-byte element of D_801F21AC, indexed by the stage number for the
 * func_801785E0 call (func_801A6170). */
typedef struct PairAC {
    /* 0x00 */ s16 unkAC;
    /* 0x02 */ s16 unkAE;
} PairAC;

typedef struct Row44 { u8 unk[44]; } Row44;

/* Local launch-parameter block built by func_8019A990: a position Vec3 at +0
   and a velocity Vec3 at +0x10, 4 bytes of gap between.  &sp18.pos escapes
   into func_801B66D4, which is what keeps the velocity stores alive. */
typedef struct LaunchParams {
    /* 0x00 */ Vec3 pos;
    /* 0x0C */ u8   pad0C[0x4];
    /* 0x10 */ Vec3 vel;
} LaunchParams;

/* Small view of the *D_802903AC mode object: only its s16 at 0x4 is read. */
typedef struct Mode {
    /* 0x00 */ u8  pad00[0x4];
    /* 0x04 */ s16 unk04;
} Mode;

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
    /* 0x040 */ f32 unk040;   /* func_8019C020 builds the launch position from */
    /* 0x044 */ f32 unk044;   /* these three (base-then-accumulate, see there)  */
    /* 0x048 */ f32 unk048;
    /* 0x04C */ u8  pad04C[0xC];
    /* 0x058 */ f32 unk058;
    /* 0x05C */ f32 unk05C;
    /* 0x060 */ f32 unk060;
    /* 0x064 */ f32 unk064;   /* func_8019A990's velocity-normalisation triple */
    /* 0x068 */ f32 unk068;
    /* 0x06C */ f32 unk06C;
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
    /* 0x0C8 */ UnkC8 *unkC8; /* func_801A6170 reads the pointer at 0xC8 */
    /* 0x0CC */ UnkCC *unkCC;
    /* 0x0D0 */ UnkD0 *unkD0;
    /* 0x0D4 */ UnkD4 *unkD4;
    /* 0x0D8 */ UnkD8 *unkD8;
    /* 0x0DC */ SpanR *unkDC;
    /* 0x0E0 */ u8  pad0E0[0x4];
    /* 0x0E4 */ s16 unkE4;
    /* 0x0E6 */ u8  pad0E6[0x4A];
    /* 0x130 */ Unk130 *unk130; /* func_8019C020's flag block (bit 8 tested) */
    /* 0x134 */ u8  pad134[0x114];
    /* 0x248 */ s16 unk248;
    /* 0x24A */ u8  pad24A[0xE];
    /* 0x258 */ s32 unk258;
    /* 0x25C */ s32 unk25C;
    /* 0x260 */ f32 unk260;   /* func_8019C020's fallback position x/z pair */
    /* 0x264 */ u8  pad264[0x4];
    /* 0x268 */ f32 unk268;
    /* 0x26C */ s32 unk26C;   /* countdown/timer: ==1 branch, >=2 decrement */
    /* 0x270 */ f32 unk270;   /* func_801A6170's per-stage parameter */
    /* 0x274 */ u8  pad274[0x4];
    /* 0x278 */ s16 unk278;
    /* 0x27A */ s16 unk27A;
    /* 0x27C */ u8  pad27C[0x6];
    /* 0x282 */ s16 unk282;   /* func_8019C020: lh, cast to f32 into func_80149724 */
    /* 0x284 */ f32 unk284;
    /* 0x288 */ u8  pad288[0x8];
    /* 0x290 */ Vec3 unk290;
    /* 0x29C */ Vec3 unk29C;
    /* 0x2A8 */ u8  pad2A8[0x8];
    /* 0x2B0 */ f32 unk2B0;   /* func_8019C020's else-arm unk088 fallback */
    /* 0x2B4 */ u8  pad2B4[0x14];
    /* 0x2C8 */ u8  unk2C8[0x38];
} Unk300;

/* The game-state block at 0x80290300 (extent 0x300..0x3B3, per sibling TU
   code_801A8E30.c).  Its first three words are the flags, the owning
   object pointer and a float threshold -- accessing them through one struct
   is why cc1 dismantles the shared base in cse2 (symbolic %lo per access)
   yet the MEM_IN_STRUCT_P flag still pins the flags RMW after the o->unk278/
   unk248 struct stores (no hoist).  Declared AFTER Unk300: member pointer. */
typedef struct Blk {
    /* 0x00 */ u32     flags;   /* was D_80290300 */
    /* 0x04 */ Unk300 *unk04;   /* was D_80290304 */
    /* 0x08 */ f32     unk08;   /* was D_80290308 */
} Blk;

extern Unk300 D_802996E8[];

/* 1.0f, and it is this object's own compiler pool entry -- 0x8010A8A0 is
 * inside rcsid run 43, which is this TU's run (see notes/MAIN1F_CARVE.md).
 * It has to be spelled as an extern for now because the run is not yet carved
 * as a .rodata subsegment, so cc1 cannot emit the pool. Whoever carves run 43
 * should turn this back into a plain 1.0f literal and check the run's size
 * does not change. Same convention as src/code_80139D70.c and five others. */
extern f32 D_8010A8A0;
extern s32 D_802004E0;

/* Declared as an ARRAY (not a plain `s8`) on purpose.  It is the switch
 * selector func_801A6170 loads right AFTER its `o->unk26C = 1;` store.  gcc
 * 2.7's alias analysis EXEMPTS a fixed scalar from conflicting with a varying
 * struct store (fixed_scalar_and_varying_struct_p): as a plain `extern s8`,
 * its `lb` carries MEM_SCALAR_P, does NOT alias the struct store, and the
 * scheduler floats the load up to fill the load-delay slot -> `lb, sw, sltiu`.
 * The ROM emits `sw, lb, sltiu`.  An ARRAY_REF sets MEM_IN_STRUCT_P, the
 * exemption is gone, the load is pinned after the store -> the ROM's order.
 * Same recovered-source convention as matched sibling func_8019B3DC documents
 * for D_801F01B0.  Verified safe TU-wide: the only other reader, the
 * already-landed func_801A67E4 at the bottom of this file, still matches
 * 12/12 reading D_801E7531[0] (its three reads updated in the same commit). */
extern s8 D_801E7531[];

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
/* arg2 is an f32 (func_8019C020 passes 10.0f through it; the ROM's lwc1 +
 * swc1 0x10($sp) proves it, exactly as the func_80133998 note above).  The
 * already-landed caller passing 0 is unaffected: gcc 2.7's movsf stores the
 * CONST_DOUBLE 0.0 with `sw $zero` like an integer 0. */
extern void func_80193298(Unk300 *o, Vec3 *v, f32 f, s32 flags);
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

/* ---- data and callees recovered by func_8019A990, func_8019C020 and
 * func_801A6170.  The [1]-array spellings below (D_8028FBEE & co) are the
 * same MEM_IN_STRUCT_P pinning convention documented at D_801E7531: each is
 * written in a straight-line store run whose ROM order the scalar form would
 * let the scheduler reflow.  D_802902D8 is the global game-state block
 * (the workspace's Gbl); this TU only ever passes its ADDRESS around, so the
 * view does not matter to codegen -- u8[] is kept because func_8019A990 both
 * passes it and offsets it (+0x34).  D_80290300 is the Blk view of the block
 * at 0x80290300 (see the typedef). */
extern s8   D_8029F486;
extern u8   D_802902D8[];
extern Mode *D_802903AC;
extern Blk   D_80290300;
extern Unk300 *D_802900C8[];
extern s32  *D_8029F9A4;
extern f32   D_801EF444;
extern s16   D_8028FBEE[1];
extern s16   D_802900DA[1];
extern u8    D_8028FBFB[1];   /* u8 NOT s8: the ROM's read in func_8019C020 is lbu */
extern s16   D_802900D8[1];
extern s16   D_8028FBF6;
extern u8   *D_8028FAC8;
extern u8   *D_8028FAD0;
extern s32   D_8029F160;
extern s32   D_8029F158;
extern SpanList *D_8029F15C;
extern s16   D_801F0228[];
extern u8    D_80202218;
extern u8    D_801FAAC7[];
extern u8    D_801FAAAB[];
extern u8    D_801FAAF1[];
extern u8    D_801FAB74[];
extern s32   D_80290194;
extern s32   D_80284DF0;
extern Row44 D_801F21DC[];
extern PairAC D_801F21AC[];

/* Pool literals of this object's own rcsid run 43, interim externs exactly as
 * the blocks above (func_8019A990: A854..A89C, func_8019C020: A92C..A948,
 * func_801A6170: B064..B0D8).  The `const` ones set RTX_UNCHANGING_P so cc1
 * hoists the load into a callee-saved register (D_8010A898: CSE'd across the
 * two func_80160E00 calls; the B0BC..B0D0 sextet: the do-while re-test chain
 * reads each exactly once per pass).  D_8010A888 (0.8) and D_8010A93C are
 * f64s: A888 is 8-aligned and already carries a .double dlabel in the run-43
 * blob; A93C is 4-mod-8 (pair-of-lwc1) and needs a hardcoded_syms entry. */
extern f32  D_8010A854, D_8010A858, D_8010A85C, D_8010A860, D_8010A864;
extern f32  D_8010A868, D_8010A86C, D_8010A870, D_8010A874, D_8010A878;
extern f32  D_8010A87C, D_8010A880, D_8010A884, D_8010A890, D_8010A894;
extern f64  D_8010A888;
extern const f32 D_8010A898;
extern f32  D_8010A89C;
extern f32  D_8010A92C, D_8010A930, D_8010A934, D_8010A938;
extern f64  D_8010A93C;
extern f32  D_8010A944, D_8010A948;
extern u8   D_8010B064[];
extern f32  D_8010B070, D_8010B074, D_8010B078;
extern f32  D_8010B0A0, D_8010B0A4, D_8010B0A8, D_8010B0AC;
extern f32  D_8010B0B0, D_8010B0B4, D_8010B0B8;
extern const f32 D_8010B0BC, D_8010B0C0, D_8010B0C4;
extern const f32 D_8010B0C8, D_8010B0CC, D_8010B0D0;
extern f32  D_8010B0D4, D_8010B0D8;

extern void func_80148D50(Vec3 *a, Vec3 *b, f32 s);
extern f32  func_80148DB0(Vec3 *a, Vec3 *b);
extern f32  func_80149724(f32 phase, f32 arg, s32 table);
extern void func_80149568(Vec3 *v);
extern s32  func_8015C4C8(void);
extern s32  func_80160E00(void *a, void *b, f32 c);
extern void func_80167604(s32 arg0);
extern s32  func_801A67E4(void);
extern s32  sprintf(void *buf, void *fmt, ...);
extern s32  func_80139CA0(u8 *name);
extern SpanList *func_80152220(s32 arg0, s32 arg1);

/*
 * func_8019A990 - FULL MATCH (423/423 words, modulo relocs), first function
 * of the object, the per-object launch/state dispatcher.
 *
 * The matching decisions worth documenting (all verified against the ROM
 * disassembly and the already-matched siblings in this file):
 *
 *  - The three switch arms' threshold pairs and the range tests all read the
 *    run-43 pool through externs (see the extern block above) -- the object's
 *    own pool, so every literal is a single lwc1 of a labelled word.
 *
 *  - The velocity-normalisation triple (unk064/068/06C) is read three times
 *    with the identical sqrtf expression: cc1 CSEs the inner products but NOT
 *    the sqrtf calls, matching the ROM's three independent sqrt.s.
 *
 *  - D_8010A898 is `const f32` so RTX_UNCHANGING_P hoists the load once and
 *    CSEs it across the two func_80160E00 calls (the ROM reads it twice from
 *    the same hoisted register).
 *
 *  - The long && chain's final test reads D_80290300 through the Blk struct
 *    view; the trailing stores go through the [1]-array globals whose pinning
 *    effect is documented at the extern block.
 */
void func_8019A990(Unk300 *o) {
    LaunchParams sp18;

    o->flags &= ~0x200;
    o->unkD8->unk9E |= 4;

    switch (o->unkDC->unk02) {
    case 9:
        if (func_801A2944(D_8010A854, o)) {
            func_80178134(0x46, &o->unk034, 0x64, 0x80);
        } else if (func_801A2944(D_8010A858, o)) {
            func_80178134(0x47, &o->unk034, 0x64, 0x80);
        }
        break;
    case 15:
        if (func_801A2944(D_8010A85C, o)) {
            func_80178134(0x46, &o->unk034, 0x64, 0x80);
        } else if (func_801A2944(D_8010A860, o)) {
            func_80178134(0x47, &o->unk034, 0x64, 0x80);
        }
        break;
    case 0:
        o->flags |= 0x200;
        o->unkD8->unk9E &= ~4;
        if (func_801A2944(D_8010A864, o)) {
            func_80178134(0x48, &o->unk034, 0x64, 0x80);
        } else if (func_801A2944(D_8010A868, o)) {
            func_80178134(0x48, &o->unk034, 0x64, 0x80);
        }
        break;
    }

    if (o->unkDC->unk02 == 3 || o->unkDC->unk10 == 3) {
        o->unk088 = func_801496C8(func_80147460(o->unk058, o->unk060));

        if (((o->unkDC->start >= D_8010A86C) & (o->unkDC->start <= D_8010A870)) ||
            ((o->unkDC->start >= D_8010A874) & (o->unkDC->start <= D_8010A878)) ||
            ((o->unkDC->start >= D_8010A87C) & (o->unkDC->start <= D_8010A880))) {
            func_80149318(&sp18.pos, &o->unk034);
            func_80148D50(&sp18.pos, (Vec3 *)&o->unk058, 0.9f);

            sp18.pos.x += func_80147000(5) - 2;
            sp18.pos.z += func_80147000(5) - 2;
            sp18.pos.y = o->unk034.y - o->unkD8->unk70 + D_8010A884;

            sp18.vel = *(Vec3 *)&o->unk058;
            sp18.vel.x = sp18.vel.x * D_8010A888;
            sp18.vel.z = sp18.vel.z * D_8010A888;

            sp18.pos.x += func_80147000(5) - 2;
            sp18.pos.z += func_80147000(5) - 2;
            sp18.pos.y += D_8010A890;

            func_801B66D4(0, &sp18.pos, (Vec3 *)&o->unk058, 0, 0);
        }

        func_80149568((Vec3 *)&o->unk058);
        o->unk058 = o->unk058 * sqrtf(o->unk064 * o->unk064 + o->unk068 * o->unk068 + o->unk06C * o->unk06C);
        o->unk05C = o->unk05C * sqrtf(o->unk064 * o->unk064 + o->unk068 * o->unk068 + o->unk06C * o->unk06C);
        o->unk060 = o->unk060 * sqrtf(o->unk064 * o->unk064 + o->unk068 * o->unk068 + o->unk06C * o->unk06C);
    }

    if (o->unkDC->unk02 == 14) {
        if (o->unkDC->start >= D_8010A894) {
            func_80149318((Vec3 *)&o->unk058, &D_801ED3C4);
        }
    }

    if (o->unkDC->unk02 == 9 || D_802900C8[0] == o) {
        o->flags |= 0x01000000;
    } else {
        o->flags &= ~0x01000000;
    }

    if (D_8029F486 != 2 && o->unk258 == 0 && func_8015C4C8() == 0 &&
        func_80160E00(D_802902D8, o, D_8010A898) != 0 &&
        func_80160E00(o, D_802902D8, D_8010A898) == 0 &&
        D_802903AC->unk04 != 0x1C && D_802903AC->unk04 != 9 &&
        D_802900C8[0] == 0 &&
        func_80148E48((Vec3 *)(D_802902D8 + 0x34), &o->unk034) <=
            D_80290300.unk08 + o->unkD8->unk70 + D_8010A89C) {
        D_8028FBEE[0] = 4;
        D_80290300.unk04 = o;
        D_802900DA[0] = 0;
        D_8028FBFB[0] = 0;
        D_802900C8[0] = o;
        D_802900D8[0] = 2;
        func_80133998(o, 0xF, 1, 0, ((Unk300 *)o->unkDC->unk48)->unkB8 * D_801EF444);
        o->unk278 = 0x7530;
        o->unk248 = 0x7530;
        D_80290300.flags &= ~1;
        func_80167604(0x28);
        D_8028FAC8 = (u8 *)&o->unk034;
        D_8028FAD0 = (u8 *)&o->unk058;
    }
}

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

/*
 * func_8019C020 - FULL MATCH (323/323 words, modulo relocs), NO_RODATA.
 *
 * Per-object update routine. The matching decisions worth documenting
 * (all verified against the ROM disassembly and the already-matched siblings
 * in this file):
 *
 *  - `sb` aliases o+0xE4 as its own base register. The ROM sets $s2 = o+0xE4
 *    in the delay slot of the first early-out and uses it ONLY for the final
 *    `sh ...,0x194($s2)` (== o+0x278 reached via that base). Writing the final
 *    flag through a separate StateE4* pointer (sb->unk194) reproduces the
 *    $s2-based `sh 0x194($s2)`; the EARLIER write stays a direct o->unk278
 *    (`sh 0x278($s1)`), matching that the ROM does NOT share a base there.
 *
 *  - `(D_8028FBF6 == 0) & (dist < K)` uses BITWISE & on purpose: the ROM ANDs
 *    the two comparison results and takes a SINGLE branch (branchless AND via
 *    `and $v0,$v0,$v1`). `&&` would short-circuit into two branches and add two
 *    instructions. Operand order (FBF6 test first) matches the ROM's `and`
 *    source order.
 *
 *  - `m = (d1 < dist) ? d1 : dist; if (m <= K)` stores the min into a variable
 *    FIRST. Comparing the ternary inline ( (c?a:b) <= K ) lets gcc fold the
 *    compare into both arms; the explicit temporary keeps the single trailing
 *    `c.le.s`.
 *
 *  - `d1`/`dist` reuse the SAME `dist` variable for the ==5 branch's second
 *    distance and the else-branch distance so gcc allocates the callee-saved
 *    f22/f23 pair (frame 0x58, not 0x50).
 */
void func_8019C020(Unk300 *o) {
    f32 d1;
    f32 dist;
    f32 m;
    Vec3 sp18;
    Vec3 sp28;
    /* Separate base register for the 0xE4 state block (see header note). */
    StateE4 *sb = (StateE4 *)((u8 *)o + 0xE4);

    if (o->flags & 0x4000000) {
        if (D_8029F9A4 != (s32 *)D_802902D8 || D_8028FBFB[0] != 0) {
            func_80133998(o, 4, 0, 0, 0.0f);
            o->unk278 = -1;
        }
    }

    if (o->unkDC->unk02 == 5) {
        d1 = func_80148E48(&D_8029F9AC, &o->unk034);
        dist = func_80148E48(&D_8029030C, &o->unk034);
        m = (d1 < dist) ? d1 : dist;                     /* min into temp: keeps one c.le.s */
        if (m <= D_8010A92C) {
            func_80133998(o, 0xA, 0, 0, 0.0f);
        }
    } else if (o->unkDC->unk02 == 10) {
        if (o->unkDC->unk04 != 0) {
            func_80133998(o, 6, 1, 0, 0.0f);
            func_80197794(o, 1, 1);
        }
    }

    if ((D_802004E0 & 3) == 0) {
        /*
         * Build two stack vectors passed to func_801B66D4.
         *
         * sp18 (position+velocity) and sp28 (a {0,K934,0} up-vector + velocity)
         * are each written as base-then-accumulate. The base stores are DEAD
         * (addressable stack locals => no DSE), so both the base store and the
         * accumulated store survive, exactly as the ROM emits two swc1s per lane.
         *
         * Operand ORDER is load-bearing and asymmetric by necessity:
         *   - sp18 uses `+=` (field + velocity): the ROM keeps the running value
         *     in the destination reg (add.s fX,fX,f0). Reversing any sp18 lane
         *     regresses the match.
         *   - sp28 uses `velocity + field`: the ROM emits add.s f0,f0,fBASE,
         *     reusing the freshly-LOADED velocity reg as the destination. This is
         *     only observable on sp28.y, whose base reg (f4, recycled from sp18.x
         *     and holding the D_8010A934 constant) is dying at the add; writing it
         *     field-first (`+=`) would wrongly reuse f4 as the dest. sp28.x/sp28.z
         *     read the still-live 0.0 reg (f2) and compile identically either way,
         *     so all three sp28 lanes use the one form that sp28.y requires.
         *
         * sp28.y is assigned before the `sp28.x = sp28.z = 0.0f` chain so its
         * store comes first (ROM store order y,z,x), and the chain's right-to-left
         * evaluation yields the single `mtc1 $zero` shared by the x and z stores.
         */
        sp18.x = o->unk040;
        sp18.y = o->unk044 - D_8010A930;
        sp18.z = o->unk048;
        sp18.x += o->unk058;
        sp18.y += o->unk05C;
        sp18.z += o->unk060;
        sp28.y = D_8010A934;
        sp28.x = sp28.z = 0.0f;
        sp28.x = o->unk058 + sp28.x;
        sp28.y = o->unk05C + sp28.y;
        sp28.z = o->unk060 + sp28.z;
        func_801B66D4(1, &sp18, &sp28, 0, 0);
    }

    if (o->unkDC->unk02 == 4) {
        if (o->unkDC->unk04 != 0) {
            func_80133998(o, 6, 1, 0, 0.0f);
        }
    } else {
        dist = func_80148DB0(&D_8029030C, &o->unk034);
        /* Bitwise & => branchless AND, single branch (see header note). */
        if ((D_8028FBF6 == 0) & (dist < D_8010A938)) {
            if (o->unk282 != 0) {
                /* D_8010A93C is a pooled double (f64) kept as an extern so it is
                 * one li.d-style load, not a compiler-pooled literal. */
                o->unk05C = o->unk05C - (func_80149724((f32)o->unk282, 0.0f, D_802004E0) * o->unk284) * D_8010A93C;
            }
            sp18.y = D_8029030C.y + D_8010A944;
            if (o->unk130->unk28 & 8) {
                sp18.x = D_8029030C.x;
                sp18.z = o->unk268;
            } else {
                /* .z before .x: matches the ROM store order in this arm. */
                sp18.z = D_8029030C.z;
                sp18.x = o->unk260;
            }
            func_80193298(o, &sp18, 10.0f, 0x1006);
            sp18.x = D_8029030C.x - o->unk034.x;
            sp18.y = D_8029030C.y - o->unk034.y;
            sp18.z = D_8029030C.z - o->unk034.z;
            o->unk088 = func_801496C8(func_80147460(sp18.x, sp18.z));
            if (dist < D_8010A948) {
                if (o->unkDC->unk02 != 11 && o->unkDC->unk02 != 12) {
                    func_80133998(o, 0xC, 0, 0, 0.0f);
                    func_80133998(o, 0xB, 1, 1, 0.0f);
                }
            } else {
                if (o->unkDC->unk02 == 11) {
                    func_80133998(o, 3, 0, 0, 0.0f);
                    func_80133998(o, 6, 1, 1, 0.0f);
                    func_80197794(o, 1, 1);
                }
            }
            if (o->unkDC->unk02 == 11) {
                if ((D_802004E0 & 3) == 0) {
                    func_80178134(0x57, &o->unk034, 0x64, 0x80);
                }
                func_801A9054(o, 3, 0);
            }
            sb->unk194 = 1;                               /* sh 0x194($s2), $s2 = o+0xE4 */
        } else {
            o->unk088 = o->unk2B0;
            if (o->unkDC->unk02 == 11) {
                func_80133998(o, 3, 0, 0, 0.0f);
                func_80133998(o, 6, 1, 1, 0.0f);
                func_80197794(o, 1, 1);
            }
        }
    }
}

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

/*
 * func_801A6170 - FULL MATCH (413/413 words, modulo relocs), last function of
 * the object.  Span/launch state machine: allocates the span list on entry
 * (sprintf of the level name -> func_80139CA0 -> func_80152220), decays and
 * grows span elements through the SpanList/SpanElem views, and on completion
 * hands the stage's PairAC pair to func_801785E0.
 *
 * The matching decisions worth documenting:
 *
 *  - D_801E7531 is read through the ARRAY spelling (see its extern note): the
 *    selector load must stay pinned AFTER the o->unk26C = 1 store, exactly as
 *    the ROM's sw-then-lb.
 *  - The case-7 do-while re-tests the seven constants in the ROM's order; the
 *    six pooled ones are `const f32` externs so each is one lwc1 of a hoisted
 *    register, not a per-test lui/addiu pair.
 *  - `D_802004E0 % 20 == o->unkD4->unk02` keeps the remainder form (the %
 *    feeds a sltiu/div sequence; see the sibling func_801A297C note for the
 *    ==0 variant that folds).
 *  - The four 400-stride byte writes at the end are u8[] views; the last one
 *    stores the 5-byte constant 0xF423F through a *(s32 *) cast, matching the
 *    ROM's single sw.
 */
void func_801A6170(Unk300 *o) {
    char sp18[16];
    s32 x;
    s32 i;
    s32 q;
    SpanList *p;

    if (D_802004E0 == 0) {
        D_8029F160 = 0;
        o->unk26C = 0;
        sprintf(sp18, D_8010B064, func_801A67E4() + 1);
        D_8029F15C = func_80152220(o->unkC8->unk0C, func_80139CA0(sp18));
    }

    x = func_801A67E4();

    if (D_8029F160 != 0 && --D_8029F160 == 0) {
        p = D_8029F15C;
        for (i = 0; i < p->unk10; i++) {
            p->unk20[i].unk04 -= D_8010B070;
        }
    }

    if (o->unk26C == 0) {
        if (D_802004E0 % 20 == o->unkD4->unk02) {
            if (func_80147000(100) < 5) {
                func_80178134((s16)(x + 0x6B), &o->unk034, 0x3C, 0x80);
                D_8029F160 = D_801F0228[x];
                p = D_8029F15C;
                for (i = 0; i < p->unk10; i++) {
                    p->unk20[i].unk04 += D_8010B074;
                }
            }
        }
    }

    if (o->unk26C == 0) {
        if (D_801FAAC7[D_80202218 * 400] != 0) {
            if (func_80148EBC(&D_8029030C, &o->unkD8->unk58) < D_8010B078) {
                o->unk26C = 1;
                switch (D_801E7531[0]) {
                case 0: o->unk270 = D_8010B0A0; break;
                case 1: o->unk270 = D_8010B0A4; break;
                case 2: o->unk270 = D_8010B0A8; break;
                case 3: o->unk270 = D_8010B0AC; break;
                case 4: o->unk270 = D_8010B0B0; break;
                case 5: o->unk270 = D_8010B0B4; break;
                case 6: o->unk270 = D_8010B0B8; break;
                case 7:
                    do {
                        o->unk270 = (f32) func_80147000(0x1A);
                    } while (o->unk270 == 7.0f ||
                             o->unk270 == D_8010B0BC ||
                             o->unk270 == D_8010B0C0 ||
                             o->unk270 == D_8010B0C4 ||
                             o->unk270 == D_8010B0C8 ||
                             o->unk270 == D_8010B0CC ||
                             o->unk270 == D_8010B0D0);
                    break;
                }
                D_801FAAC7[D_80202218 * 400] = 0;
                D_801FAAAB[D_80202218 * 400] = 0;
                D_801FAAF1[D_80202218 * 400] = 1;
                *(s32 *) &D_801FAB74[D_80202218 * 400] = 0xF423F;
                D_80290194 = 3;
                D_80284DF0 = 0x800;
            }
        }
    }

    if (o->unk26C != 0) {
        o->unk26C = o->unk26C + 1;
        if (o->unk26C % 15 == 2) {
            p = D_8029F15C;
            for (i = 0; i < p->unk10; i++) {
                p->unk20[i].unk04 += D_8010B0D4;
            }
        }
        q = o->unk26C / 15;
        if (o->unk26C % 15 == 3) {
            D_8029F158 = q;
            x = D_801F21DC[(s32) o->unk270].unk[q];
            func_801785E0(o->unk2C8, D_801F21AC[x].unkAC, 0x64, &o->unk034,
                          D_801F21AC[x].unkAE);
            p = D_8029F15C;
            for (i = 0; i < p->unk10; i++) {
                p->unk20[i].unk04 -= D_8010B0D8;
            }
        }
        if (o->unk26C % 15 == 14) {
            if (D_8029F158 == 7) {
                o->unk26C = 0;
            }
            func_80178704(o->unk2C8);
        }
    }
}

s32 func_801A67E4(void) {
    if (D_801E7531[0] >= 0) {
        if (D_801E7531[0] < 3) {
            return 2;
        }
        if (D_801E7531[0] < 5) {
            return 1;
        }
    }
    return 0;
}
