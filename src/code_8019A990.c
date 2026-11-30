/*
 * code_8019A990 -- vram 0x8019A990-0x801A6820, 36 functions, 48784 bytes.
 *
 * Object 7 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 43, ROM 0xB830..0xC0E0
 * (vram 0x8010A830..0x8010B0E0), and since the carve it is a .rodata
 * subsegment of this file (glover.yaml): every float, double, string and
 * jump table below is written as a literal or a switch and comes out of cc1
 * and the pooling in tools/fixup_asm.py in the ROM's order.  The cuts that
 * needed are at the end of linker_scripts/symbol_addrs.txt.  notes/TU_MAP.md's stamp oracle says a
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
 * State and findings: notes/code_8019A990_NOTES.md.
 */

#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* The head of this object's .rodata run (rcsid run 43): the unreferenced "$Revision:"
 * pair every source file in this ROM emits, written as the two `#ident`
 * lines it came from. cc1 puts them at the head of .rdata, unlabelled and
 * unaligned: 0x24 bytes, the ROM's (src/code_80133E60.c has the measurement,
 * notes/STITCH_FREE.md the recipe). They have to stay ahead of everything in
 * this file that emits rodata. Until this was done the pair was a GLOBAL_ASM
 * pragma for D_8010A830. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* The sub-objects an enemy's actor record points to are the shared ActShad
 * (0xCC), ActBeh (0xD0), ActStats (0xD4) and ActAnim (0xDC) of
 * include/structs.h.  The two whose tags the header leaves open are completed
 * here with the members this file's code touches. */

/* One of the collision record's spheres (0x24 bytes; src/code_80165340.c's
 * and src/code_80191120.c's Hit): a position, two radii and flags. */
typedef struct Hit {
    /* 0x00 */ Vec3f unk00;
    /* 0x0C */ u8    pad0C[0xC];
    /* 0x18 */ f32   unk18;
    /* 0x1C */ f32   unk1C;
    /* 0x20 */ u8    unk20;    /* func_801A44F8 clears both of two spheres (sb at 0x801A5134..38) */
    /* 0x21 */ u8    unk21;
    /* 0x22 */ u16   flags;    /* func_8019A990's lhu/sh RMW at record 1's (0x9E) */
} Hit; /* 0x24 */

/* The collision record, Actor.unkD8 ("ActCol%d"): the surfaces the actor is
 * touching, then its spheres from +0x58 (func_801A6170 reads record 0's
 * position as a whole Vec3f, func_8019F9F4 copies record 2's). */
struct ActCol {
    /* 0x000 */ struct ObjPlane *unk00[4];
    /* 0x010 */ u8   pad010[0x48];
    /* 0x058 */ Hit  unk58[8];
    /* 0x178 */ u8   pad178[0x8];
    /* 0x180 */ struct Plat *unk180;  /* the moving object stood on; func_801A0444 reads
                                       * its velocity (lwc1 0xDC at 0x801A0E48).  A u32
                                       * in src/code_80165340.c */
    /* 0x184 */ u8   pad184[0x4];
    /* 0x188 */ u8   unk188;
    /* 0x189 */ u8   unk189;
};

/* A surface an actor touches; its normal comes first (src/code_80155B90.c
 * has the rest). */
struct ObjPlane {
    /* 0x00 */ Vec3f unk00;
};

/* One entry of an animation's clip table, ActAnim.unk48[] (12 bytes).  unk04
 * is a float: func_8019B7AC doubles entry [unk02]'s into ActAnim.unk0C, and
 * func_8019A990 reads entry 15's (lwc1 0xB8 off the table) for the blend time
 * of animation 15. */
struct AnimSeg {
    /* 0x00 */ s16 unk00;
    /* 0x02 */ s16 unk02;
    /* 0x04 */ f32 unk04;
    /* 0x08 */ u8  pad08[0x4];
};

/* The model handle, Actor.unkC8: the word at 0xC is what func_801A6170 hands
 * to func_80152220 to look a bone up by name. */
struct ActSkel {
    /* 0x00 */ u8  pad00[0xC];
    /* 0x0C */ s32 unk0C;
};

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

/* Local launch-parameter block built by func_8019A990: a position Vec3f at +0
   and a velocity Vec3f at +0x10, 4 bytes of gap between.  &sp18.pos escapes
   into func_801B66D4, which is what keeps the velocity stores alive. */
typedef struct LaunchParams {
    /* 0x00 */ Vec3f pos;
    /* 0x0C */ u8   pad0C[0x4];
    /* 0x10 */ Vec3f vel;
} LaunchParams;

/* One instruction of an enemy's program (0x48 bytes; a copy of
 * src/code_80197360.c's declaration, which interprets them and has the
 * evidence for the two unions).  unk00 is the opcode, unk28 the flags. */
typedef struct Instr {
    /* 0x00 */ s16 unk00;
    /* 0x02 */ s16 unk02;
    /* 0x04 */ union {
                   s32   i;
                   Vec3f v;
               } unk04;
    /* 0x10 */ Vec3f unk10;
    /* 0x1C */ union {
                   s32 i;
                   f32 f;
               } unk1C;
    /* 0x20 */ u8  pad20[0x8];
    /* 0x28 */ u32 unk28;
    /* 0x2C */ s16 unk2C;
    /* 0x2E */ u8  pad2E[0x1A];
} Instr; /* 0x48 */

/* A box: a corner and its extent (func_80148F10's in src/code_80147000.c). */
typedef struct Box {
    /* 0x00 */ Vec3f pos;
    /* 0x0C */ Vec3f size;
} Box;

/* An enemy's own state: the 0x1E4 bytes behind the actor record in each
 * 0x300-byte element of D_802996E8.  src/code_80197360.c (NmeCfg) and
 * src/code_80191120.c (NmeAi) reach the same storage from the same base and
 * the member names here are theirs; each member's offset in the whole record
 * is in brackets, since that is what a `0x25C($s0)` in the ROM shows.
 *
 * That it is a struct of its own at +0xE4 is shown in this file twice:
 *  - func_8019C020 keeps o + 0xE4 in a register ($s2) and stores unk194
 *    through it (sh 0x194($s2));
 *  - func_801A21B8 forms &D_802996E8[i].ai.normal as (D_802996E8 + i*0x300)
 *    + 0x130 (addu / addiu at 0x801A23BC).  fold leaves the two constants of
 *    a doubly nested member apart, (sym + 0xE4 + i*0x300) + 0x4C, and combine
 *    merges the three additions into those two; with the table a direct
 *    member of the record fold makes it (sym + 0x130) + i*0x300 and nothing
 *    turns that round (443/445).
 * Only the members this file's functions touch are named. */
typedef struct NmeAi {
    /* 0x000 [0x0E4] */ Instr  instr;        /* the current instruction; .unk00 is its opcode */
    /* 0x048 [0x12C] */ s32    unk48;
    /* 0x04C [0x130] */ Instr *normal[0x1E]; /* the "normal" program */
    /* 0x0C4 [0x1A8] */ u8     padC4[0xA0];
    /* 0x164 [0x248] */ s16    unk164;
    /* 0x166 [0x24A] */ u8     pad166[0x6];
    /* 0x16C [0x250] */ Instr **unk16C;      /* the running program */
    /* 0x170 [0x254] */ u8     unk170;       /* its live step */
    /* 0x171 [0x255] */ u8     pad171[0x3];
    /* 0x174 [0x258] */ s32    unk174;
    /* 0x178 [0x25C] */ s32    unk178;
    /* 0x17C [0x260] */ Vec3f  unk17C;       /* func_8019C020's fallback position, x and z */
    /* 0x188 [0x26C] */ s32    unk188;       /* countdown/timer: ==1 branch, >=2 decrement */
    /* 0x18C [0x270] */ f32    unk18C;       /* func_801A6170's per-stage parameter */
    /* 0x190 [0x274] */ u8     pad190[0x4];
    /* 0x194 [0x278] */ s16    unk194;
    /* 0x196 [0x27A] */ s16    unk196;
    /* 0x198 [0x27C] */ s32    unk198;       /* flags; bit 8 tested by func_801A21B8 */
    /* 0x19C [0x280] */ u8     pad19C[0x2];
    /* 0x19E [0x282] */ s16    unk19E;       /* func_8019C020: lh, cast to f32 into func_80149724 */
    /* 0x1A0 [0x284] */ f32    unk1A0;
    /* 0x1A4 [0x288] */ u8     unk1A4;       /* func_801A44F8: sb at 0x801A5B80, 0x801A5D10.. */
    /* 0x1A5 [0x289] */ u8     unk1A5;
    /* 0x1A6 [0x28A] */ u8     pad1A6[0x6];
    /* 0x1AC [0x290] */ Box    unk1AC;
    /* 0x1C4 [0x2A8] */ u8     pad1C4[0x8];
    /* 0x1CC [0x2B0] */ f32    unk1CC;       /* func_8019C020's else-arm heading fallback */
    /* 0x1D0 [0x2B4] */ s16    unk1D0[3];
    /* 0x1D6 [0x2BA] */ u8     pad1D6[0xE];
} NmeAi; /* 0x1E4 */

/* The object this file is mostly about: one enemy, 0x300 bytes.  An actor
 * record, the enemy's own state and two sound slots.  The first seam is
 * shown at NmeAi above; the second is src/code_80191120.c's (func_80194FE8
 * anchors on &D_802996E8[0].unk2C8 itself, where a member of the struct at
 * +0xE4 would anchor on +0xE4). */
typedef struct Unk300 {
    /* 0x000 */ Actor   actor;
    /* 0x0E4 */ NmeAi   ai;
    /* 0x2C8 */ SfxSlot unk2C8[2];
} Unk300; /* 0x300 */

extern Unk300 D_802996E8[];

/* The enemy types' table (src/code_80191120.c's NmeType): flags, the model's
 * scale and a word, 12 bytes a type.  This file reads the scale of types 38,
 * 40 and 42 (0x801EFFB0, 0x801EFFC8, 0x801EFFE0); that they are elements of
 * the table and not floats of their own is func_801A1558's: it loads type
 * 40's twice round a store through the enemy (la / lwc1 0($a0) at
 * 0x801A1624 and 0x801A1674), where a float of its own is loaded once and
 * kept (773/792 aligned). */
typedef struct NmeType {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ f32 scale;
    /* 0x08 */ s32 unk08;
} NmeType; /* 0xC */
extern NmeType D_801EFDE4[];


/* arg1 is the object's own position, not a byte buffer: the ROM passes
 * &o->unk034, and func_80148EBC -- a Vec3f distance, per src/code_80188F90.c --
 * is called on that same address here. */
extern s32  func_80149044(Vec3f *a, Vec3f *b);
extern void func_801785E0(SfxSlot *arg0, s16 arg1, s16 arg2, Vec3f *arg3, s16 arg4);
extern void func_801BA0E0(Vec3f *p, f32 a, f32 b, void *o, f32 c, f32 d);
extern void func_80195D50(Unk300 *o);
extern f32  func_80147460(f32 y, f32 x);

/* The FIFTH argument is an f32, and func_8019B658 proves it: the ROM passes a
 * pooled float constant there (lwc1 of the 1.3f at 0x8010A8D0 / swc1 0x10($sp)).  Callers
 * that pass zero show `sw $zero,0x10($sp)` instead, which is not evidence of
 * an integer parameter -- gcc 2.7's movsf stores a CONST_DOUBLE 0.0 straight
 * to memory with `sw $0`.  src/code_80182090.c, src/code_80191120.c and
 * src/code_8014A5C0.c all declare arg4 as s32 and match because all of their
 * call sites pass 0; they should adopt f32. */
extern void func_80133998(void *o, s32 arg1, s32 arg2, s32 arg3, f32 arg4);
extern void func_8019321C(Unk300 *o);
extern void func_80197794(Unk300 *o, s32 arg1, s32 arg2);

/* func_8019DCE4's callees and data. */
extern f32  sqrtf(f32 x);
/* Both as src/code_80191120.c defines them: one frame of moving towards
 * `v`, returning whether the enemy has arrived inside `f`. */
extern s32  func_80193298(Unk300 *o, Vec3f *v, f32 f, s32 flags);
extern s32  func_801936CC(Unk300 *o, Vec3f *v, f32 f, s32 flags);

/* The node func_801AA5BC hands out and func_801A9054 returns
 * (src/code_801A8E30.c's Obj): two list links, then an actor record, then
 * the effect's own state. */
typedef struct Effect {
    /* 0x000 */ struct Effect *unk00;
    /* 0x004 */ struct Effect *unk04;
    /* 0x008 */ Actor actor;
    /* 0x0EC */ u8  pad0EC[0x18];
    /* 0x104 */ s16 unk104;
    /* 0x106 */ s16 unk106;
    /* 0x108 */ u8  pad108[0x10];
    /* 0x118 */ u16 unk118;
    /* 0x11A */ u16 unk11A;
    /* 0x11C */ u8  pad11C[0x2];
    /* 0x11E */ s16 unk11E;
    /* 0x120 */ s16 unk120;
    /* 0x122 */ u8  pad122[0x1A];
    /* 0x13C */ s16 unk13C;
    /* 0x13E */ s16 unk13E;
    /* 0x140 */ u8  pad140[0x10];
    /* 0x150 */ u16 unk150;
    /* 0x152 */ u16 unk152;
    /* 0x154 */ u8  pad154[0x8];
    /* 0x15C */ s16 unk15C;    /* sh at 0x8019CA04; src/code_801A8E30.c has a pointer here */
    /* 0x15E */ u8  pad15E[0x4];
    /* 0x162 */ u8  unk162;    /* func_801A29F0: sb at 0x801A3CA8 */
    /* 0x163 */ u8  unk163;    /* ... and 0x801A3CA4 */
    /* 0x164 */ Actor *unk164; /* whose it is: compared with the enemy and set to the player */
    /* 0x168 */ u8  pad168[0x1C];
} Effect; /* 0x184 */

/* The list of them (src/code_801A8E30.c's ListM): a sentinel node and a
 * count. */
typedef struct ListM {
    /* 0x000 */ Effect sentinel;
    /* 0x184 */ s32 count;
} ListM;
extern ListM D_8029F210;

/* What func_801B66D4 returns: a particle (src/code_80191120.c's Pcl, the
 * members this file touches). */
typedef struct Pcl {
    /* 0x000 */ u8    pad000[0x24];
    /* 0x024 */ s16   unk24;
    /* 0x026 */ u8    pad026[0x2];
    /* 0x028 */ s32   unk28;
    /* 0x02C */ u8    pad02C[0x44];
    /* 0x070 */ f32   unk70;   /* func_801A29F0: swc1 0x70($v1) at 0x801A36A8 */
    /* 0x074 */ u8    pad074[0x5C];
    /* 0x0D0 */ ActBeh *unkD0; /* ... lw 0xD0($v1) at 0x801A369C; the record opens with an actor */
    /* 0x0D4 */ u8    pad0D4[0x2C];
    /* 0x100 */ s16   unk100;
    /* 0x102 */ s16   unk102;
    /* 0x104 */ u8    pad104;
    /* 0x105 */ u8    unk105;
    /* 0x106 */ u8    unk106;
    /* 0x107 */ u8    unk107;
    /* 0x108 */ u8    unk108;
    /* 0x109 */ u8    unk109;
    /* 0x10A */ u8    pad10A[0x6];
    /* 0x110 */ u8    unk110;
    /* 0x111 */ u8    pad111;
    /* 0x112 */ u8    unk112;
    /* 0x113 */ u8    unk113;
    /* 0x114 */ u16   unk114;
    /* 0x116 */ u16   unk116;
    /* 0x118 */ u8    pad118[0x2];
    /* 0x11A */ s16   unk11A;
    /* 0x11C */ s16   unk11C;
} Pcl;

extern Effect *func_801A9054(Unk300 *o, s32 arg1, s32 arg2);

#define ABS(x) ((x) > 0.0f ? (x) : -(x))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

/* Callees of the enemy routines further down, as the files that define them
 * have them. */
extern f32 D_801F01EC;
void func_80194D30(Unk300 *o, Vec3f *v, s32 arg2, u32 flags);
void func_80133B9C(Unk300 *o);
void func_80133BD0(Unk300 *o);
void func_80160B6C(Actor *o, Actor *arg1, f32 arg2, f32 arg3);
void func_801982F0(Unk300 *o);
void func_801971A8(Vec3f *a);
void func_801B0DDC(void);
void func_801B614C(Vec3f *pos, Vec3f *vel, void *arg2, f32 y, f32 speed, Quat *q);
void func_801B9894(s16 arg0, s16 arg1, s16 arg2, s16 arg3, s32 flags);
extern f32 D_801F0DA0;

/* func_8019DEE8's callees. */
extern void func_80178704(SfxSlot *arg0);
extern Pcl *func_801B66D4(s32 arg0, Vec3f *arg1, Vec3f *arg2, s32 arg3, s32 arg4);
extern void func_801B7984(Vec3f *p, f32 a);
/* Defined lower in this file.  A prototype in scope is load-bearing: it takes
 * two trailing f32s, so default promotions would change the call. */
void func_801A02A0(Vec3f *p, s32 a, f32 b, f32 c);

/* func_8019D294's data. */
extern Vec3f D_801ED3C4;
extern Quat  D_801ED3E0;

/* Forward declaration for a function defined LOWER in this file than its
 * first caller.  It is load-bearing, not tidiness: without a prototype in
 * scope cc1 applies the default argument promotions, so the f32 goes out as a
 * double (cvt.d.s $f12,$f12) and the pointer lands in $a2 instead of $a1.
 * try_match cannot see this, because in a standalone candidate the callee is
 * an extern with a prototype -- it took a linked `make verify` to find. */
s32 func_801A2944(f32 x, Unk300 *o);

/* ---- the objects these functions reach.  Each is declared whole, with the
 * members this file reads (reduced copies of src/code_80191120.c's
 * declarations, which cite where src/code_80165340.c derives each base and
 * extent). ---- */

/* The 0x5AC-byte object at 0x8028FBD8.  unk4F0 is the enemy the player is
 * riding, if any. */
extern Unk5AC D_8028FBD8;
extern s32 D_80290188[25];

/* The camera object (include/structs.h); unk100 and unk108 are the position
 * and the velocity it follows. */
extern Camera D_8028F9C8;

/* The object at 0x8029F468.  unk04 is the enemy the player is holding on to,
 * if any. */
extern Unk164 D_8029F468;

/* The screen-shake state at 0x802AA708 (src/code_801B7B40.c's Quake);
 * unk00 is non-zero while one is running. */
typedef struct Quake {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ s16 unk04;
    /* 0x06 */ s16 unk06;
    /* 0x08 */ s32 unk08;
    /* 0x0C */ f32 unk0C;
    /* 0x10 */ s32 unk10;
} Quake;
extern Quake D_802AA708;

extern s32   D_8029F160;
extern s32   D_8029F158;
extern SpanList *D_8029F15C;
extern s16   D_801F0228[];
/* The controller state, one record a port (defined in src/code_80133E60.c;
 * the header leaves it to each file, see variables.h on the .bss rule). */
extern Pad190 D_801FAA90[];
/* The HUD's meters (src/code_8011C7F0.c's and src/code_8014A5C0.c's 0x18-byte
 * record).  func_801A6170 sets the first word of the third; that the word is
 * an element of the array is that function's: its store stays behind the
 * controller record's (0x801A65C4), which a global of its own does not once
 * that record is a struct (409/413). */
typedef struct Meter {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ s32 unk04;
    /* 0x08 */ s32 unk08;
    /* 0x0C */ s32 unk0C;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ void *unk14;
} Meter; /* 0x18 */
extern Meter D_80284DC0[];
extern Row44 D_801F21DC[];
extern PairAC D_801F21AC[];


extern void func_80167604(s32 arg0);
extern s32  func_801A67E4(void);
extern s32  sprintf(void *buf, void *fmt, ...);
extern s32  func_80139CA0(u8 *name);
extern SpanList *func_80152220(void *arg0, s32 arg1);

/*
 * func_8019A990 - FULL MATCH (423/423 words, modulo relocs), first function
 * of the object, the per-object launch/state dispatcher.
 *
 * The matching decisions worth documenting (all verified against the ROM
 * disassembly and the already-matched siblings in this file):
 *
 *  - The velocity-normalisation triple (unk064/068/06C) is read three times
 *    with the identical sqrtf expression: cc1 CSEs the inner products but NOT
 *    the sqrtf calls, matching the ROM's three independent sqrt.s.
 *
 *  - The 1.2f handed to both func_80160E00 calls is one pooled load into
 *    $f20 and an mfc1 to $a2 at each call: cse shares the CONST_DOUBLE, so a
 *    literal written twice is what the ROM has.
 *
 *  - Every global the tail touches is a member of the object that holds it
 *    (the player's actor, D_8028FBD8, the camera); their stores come out in
 *    the ROM's order as written.
 */
void func_8019A990(Unk300 *o) {
    LaunchParams sp18;

    o->actor.unk28 &= ~0x200;
    o->actor.unkD8->unk58[1].flags |= 4;

    switch (o->actor.unkDC->unk02) {
    case 9:
        if (func_801A2944(52.0f, o)) {
            func_80178134(0x46, &o->actor.unk34, 0x64, 0x80);
        } else if (func_801A2944(59.0f, o)) {
            func_80178134(0x47, &o->actor.unk34, 0x64, 0x80);
        }
        break;
    case 15:
        if (func_801A2944(11.0f, o)) {
            func_80178134(0x46, &o->actor.unk34, 0x64, 0x80);
        } else if (func_801A2944(24.0f, o)) {
            func_80178134(0x47, &o->actor.unk34, 0x64, 0x80);
        }
        break;
    case 0:
        o->actor.unk28 |= 0x200;
        o->actor.unkD8->unk58[1].flags &= ~4;
        if (func_801A2944(144.0f, o)) {
            func_80178134(0x48, &o->actor.unk34, 0x64, 0x80);
        } else if (func_801A2944(156.0f, o)) {
            func_80178134(0x48, &o->actor.unk34, 0x64, 0x80);
        }
        break;
    }

    if (o->actor.unkDC->unk02 == 3 || o->actor.unkDC->unk10 == 3) {
        o->actor.unk84.y = func_801496C8(func_80147460(o->actor.unk58.x, o->actor.unk58.z));

        if (((o->actor.unkDC->unk4C >= 75.0f) & (o->actor.unkDC->unk4C <= 80.0f)) ||
            ((o->actor.unkDC->unk4C >= 82.0f) & (o->actor.unkDC->unk4C <= 85.0f)) ||
            ((o->actor.unkDC->unk4C >= 88.0f) & (o->actor.unkDC->unk4C <= 91.0f))) {
            func_80149318(&sp18.pos, &o->actor.unk34);
            func_80148D50(&sp18.pos, &o->actor.unk58, 0.9f);

            sp18.pos.x += func_80147000(5) - 2;
            sp18.pos.z += func_80147000(5) - 2;
            sp18.pos.y = o->actor.unk34.y - o->actor.unkD8->unk58[0].unk18 + 3.0f;

            sp18.vel = *&o->actor.unk58;
            sp18.vel.x = sp18.vel.x * 0.8;
            sp18.vel.z = sp18.vel.z * 0.8;

            sp18.pos.x += func_80147000(5) - 2;
            sp18.pos.z += func_80147000(5) - 2;
            sp18.pos.y += 4.0f;

            func_801B66D4(0, &sp18.pos, &o->actor.unk58, 0, 0);
        }

        func_80149568(&o->actor.unk58);
        o->actor.unk58.x = o->actor.unk58.x * sqrtf(o->actor.unk64.x * o->actor.unk64.x + o->actor.unk64.y * o->actor.unk64.y + o->actor.unk64.z * o->actor.unk64.z);
        o->actor.unk58.y = o->actor.unk58.y * sqrtf(o->actor.unk64.x * o->actor.unk64.x + o->actor.unk64.y * o->actor.unk64.y + o->actor.unk64.z * o->actor.unk64.z);
        o->actor.unk58.z = o->actor.unk58.z * sqrtf(o->actor.unk64.x * o->actor.unk64.x + o->actor.unk64.y * o->actor.unk64.y + o->actor.unk64.z * o->actor.unk64.z);
    }

    if (o->actor.unkDC->unk02 == 14) {
        if (o->actor.unkDC->unk4C >= 104.0f) {
            func_80149318(&o->actor.unk58, &D_801ED3C4);
        }
    }

    if (o->actor.unkDC->unk02 == 9 || D_8028FBD8.unk4F0 == &o->actor) {
        o->actor.unk28 |= 0x01000000;
    } else {
        o->actor.unk28 &= ~0x01000000;
    }

    if (D_8029F468.unk1E != 2 && o->ai.unk174 == 0 && func_8015C4C8() == 0 &&
        func_80160E00(&D_802902D8, &o->actor, 1.2f) != 0 &&
        func_80160E00(&o->actor, &D_802902D8, 1.2f) == 0 &&
        D_802902D8.unkD4->unk04 != 0x1C && D_802902D8.unkD4->unk04 != 9 &&
        D_8028FBD8.unk4F0 == NULL &&
        func_80148E48(&D_802902D8.unk34, &o->actor.unk34) <=
            D_802902D8.unk30 + o->actor.unkD8->unk58[0].unk18 + 4.0f) {
        D_8028FBD8.unk16 = 4;
        D_802902D8.unk2C = &o->actor;
        D_8028FBD8.unk502 = 0;
        D_8028FBD8.unk23 = 0;
        D_8028FBD8.unk4F0 = &o->actor;
        D_8028FBD8.unk500 = 2;
        func_80133998(o, 0xF, 1, 0, o->actor.unkDC->unk48[15].unk04 * D_801EF444);
        o->ai.unk194 = 0x7530;
        o->ai.unk164 = 0x7530;
        D_802902D8.unk28 &= ~1;
        func_80167604(0x28);
        D_8028F9C8.unk100 = &o->actor.unk34;
        D_8028F9C8.unk108 = &o->actor.unk58;
    }
}

/* Starts an enemy spinning about its vertical axis at `v` a frame, one way on
 * even frames and the other on odd ones, and clears its "upright" flag.
 *
 * Non-static __inline: the function is at its own address and open-coded
 * twice in func_8019B3DC (0x8019B500 and 0x8019B570, each with its own pooled
 * 1.0f). */
__inline void func_8019B02C(Unk300 *o, f32 v) {
    o->actor.unkAC.x = 0.0f;
    o->actor.unkAC.z = 0.0f;
    o->actor.unkAC.y = 1.0f;
    if (D_802004E0 & 1) {
        o->actor.unkAC.w = v;
    } else {
        o->actor.unkAC.w = -v;
    }
    o->actor.unk28 &= ~0x20;
}

/* The frame of an enemy that spits at whichever of the player and the ball
 * is nearer.  Each step of its program starts an animation by opcode (0: 13
 * then 15, 2: 5, 4: sometimes a sound).  During the first half of animation
 * 13's clip it stands still.  In animation 12 it picks its target on the
 * step's first frame, turns and tips towards it, and 35 frames into the clip
 * starts its second sound slot and fires (func_801A9054's effect 6).
 *
 * The clip table is read as entries (13's first and last frame at 0x9C and
 * 0x9E, 12's first at 0x90); the midpoint is a signed halving.  The ROM
 * stores the choice from the registers that happen to hold 1 and 2 ($s2, the
 * step timer just compared with 1, and $s3, the 2 of the earlier test). */
void func_8019B078(Unk300 *o) {
    Vec3f sp18;

    if (o->ai.unk178 == 1) {
        if (o->ai.instr.unk00 == 0) {
            func_80133998(o, 0xD, 0, 0, 0.0f);
            func_80133998(o, 0xF, 1, 1, 0.0f);
        } else if (o->ai.instr.unk00 == 2) {
            func_80133998(o, 5, 1, 0, 0.0f);
        } else if (o->ai.instr.unk00 == 4) {
            if (func_80147000(10) < 5) {
                func_80178134(0x25, &o->actor.unk34, 0x64, 0x80);
            }
        }
    }

    if (o->actor.unkDC->unk02 == 0xD) {
        if (o->actor.unkDC->unk4C < (o->actor.unkDC->unk48[13].unk00 + o->actor.unkDC->unk48[13].unk02) / 2) {
            o->actor.unk58.x = o->actor.unk58.y = o->actor.unk58.z = 0.0f;
        }
    }

    if (o->ai.unk174 == 2) {
        func_80178134(0x25, &o->actor.unk34, 0x64, 0x80);
    }

    if (o->actor.unkDC->unk02 == 0xC) {
        if (o->ai.unk178 == 1) {
            if (func_80148EBC(&o->actor.unk34, &D_802902D8.unk34) < func_80148EBC(&o->actor.unk34, &D_8029F978.unk34)) {
                o->ai.unk188 = 1;
            } else {
                o->ai.unk188 = 2;
            }
        }
        if (o->ai.unk188 == 1) {
            sp18.x = o->actor.unk34.x - D_802902D8.unk34.x;
            sp18.y = o->actor.unk34.y - D_802902D8.unk34.y;
            sp18.z = o->actor.unk34.z - D_802902D8.unk34.z;
        } else {
            sp18.x = o->actor.unk34.x - D_8029F978.unk34.x;
            sp18.y = o->actor.unk34.y - D_8029F978.unk34.y;
            sp18.z = o->actor.unk34.z - D_8029F978.unk34.z;
        }
        o->actor.unk84.y = func_801496C8(func_80147460(sp18.x, sp18.z) + 3.141592654);
        o->actor.unk84.x = func_801496C8(func_80147460(sp18.y, sqrtf(sp18.x * sp18.x + sp18.z * sp18.z)) - 0.4);
        if (o->actor.unkDC->unk48[12].unk00 + 0x23 < o->actor.unkDC->unk4C) {
            if (o->unk2C8[1].handle == 0) {
                func_801785E0(&o->unk2C8[1], 0x24, 0x50, &o->actor.unk34, 0x80);
            }
            func_801A9054(o, 6, 0);
        }
    } else {
        if (o->unk2C8[1].handle != 0) {
            o->unk2C8[1].unk04 -= 5;
            if (o->unk2C8[1].unk04 <= 0) {
                func_80178704(&o->unk2C8[1]);
            }
        }
        o->actor.unk84.x = 0.0f;
    }
}

extern f32 D_801F01B0;
extern f32 D_801F01B4;
/* Still assembly in src/code_80147000.c.  From this call: two quaternions, a
 * weight passed in $a2 (0.8f as lui/ori) and a destination. */
void func_80148000(Quat *a, Quat *b, f32 t, Quat *dst);

/* The frame of an enemy that can be knocked spinning.  Upright (flag 0x20)
 * and slow, it turns towards the player and now and then (1 in 70) starts a
 * spin; on opcode 9 the spin comes with a hop.  Spinning, it comes upright
 * again when it is moving fast enough or the spin has died away.  Flag 8 of
 * unk198 (hit) spins it at 3 for 500 frames.
 *
 * The two spins are func_8019B02C open-coded (see there); the speed is a
 * variable ($f20 across every call); ABS() of the spin compares as a double
 * against 0.01. */
void func_8019B3DC(Unk300 *o) {
    Quat sp10;
    f32 speed;

    speed = sqrtf(o->actor.unk58.x * o->actor.unk58.x + o->actor.unk58.z * o->actor.unk58.z);
    if (o->ai.unk198 & 8) {
        func_80162B60(&o->actor);
        o->ai.unk1D0[0] = 500;
        o->actor.unkAC.w = 3.0f;
        o->actor.unk28 &= ~0x20;
    }
    if (o->actor.unk28 & 0x20) {
        if (o->ai.instr.unk00 != 9) {
            o->actor.unk28 &= ~0x08000000;
            if (speed < D_801F01B4) {
                D_801ED3E0.w = func_80147460(D_802902D8.unk34.x - o->actor.unk34.x, D_802902D8.unk34.z - o->actor.unk34.z);
                func_80148C3C(&sp10, &D_801ED3E0);
                func_80148000(&o->actor.unk9C, &sp10, 0.8f, &o->actor.unk9C);
                if (func_80147000(0x46) == 0) {
                    func_8019B02C(o, D_801F01B0);
                }
            }
        } else {
            o->actor.unk28 |= 0x08000000;
            if (o->ai.unk178 > 0x14) {
                if (func_80147000(0x46) == 0) {
                    func_8019B02C(o, D_801F01B0);
                    o->ai.unk1D0[0] = 0x32;
                    o->actor.unk58.y += 9.0f;
                }
            }
        }
    } else {
        if (D_801F01B4 <= speed || ABS(o->actor.unkAC.w) <= 0.01) {
            o->actor.unkAC.w = 0.0f;
            o->actor.unk28 |= 0x20;
        } else {
            o->ai.unk194 = 2;
        }
    }
}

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
    switch (o->actor.unkDC->unk02) {
    case 9:
    case 15:
        if (func_80148EBC(&o->actor.unk34, &D_802902D8.unk34) <= 3600.0f) {
            func_80133998(o, 5, 0, 0, 1.3f);
        }
        break;
    case 5:
        o->actor.unk58.x = o->actor.unk58.z = 0.0f;
        o->actor.unk84.y = o->actor.unk78.y;
        if (o->actor.unkDC->unk04 != 0) {
            if (3700.0f < func_80148EBC(&o->actor.unk34, &D_802902D8.unk34)) {
                func_80133998(o, 6, 0, 0, 0.0f);
                func_80133998(o, 15, 1, 1, 0.0f);
            }
        }
        break;
    case 6:
        o->actor.unk58.x = o->actor.unk58.z = 0.0f;
        o->actor.unk84.y = o->actor.unk78.y;
        break;
    }
}

void func_8019B7AC(Unk300 *o) {
    if (o->ai.instr.unk00 == 0x17 && o->ai.unk178 == 1 && o->actor.unkDC->unk02 != 0xC) {
        func_80178134(0x68, &o->actor.unk34, 0x64, 0x80);
    }
    if (o->ai.unk174 != 0) {
        if (o->ai.unk174 == 2) {
            func_801785E0(&o->unk2C8[0], 0x69, 0x64, &o->actor.unk34, 0x80);
        }
        o->actor.unkDC->unk0C = o->actor.unkDC->unk48[o->actor.unkDC->unk02].unk04 * 2.0f;
        if (o->ai.unk174 >= 0x64 && o->actor.unkDC->unk02 != 0xC) {
            func_80133998(o, 0xC, 0, 0, 0.0f);
            o->ai.unk194 = 0x64;
        }
    }
    if (o->actor.unk22 != 2 && o->actor.unkDC->unk02 == 0xC && o->actor.unkDC->unk04 != 0) {
        func_8014D61C(0xFF, 0xC8, 0x32, 0xFF, -0x14);
        func_801BA0E0(&o->actor.unk34, 60.0f, 180.0f, o, 30.0f, 0.5f);
        func_801B9974(&o->actor.unk34, 0xE, 2500.0f, 1250.0f, 1, 3);
        func_80178134(0x6A, &o->actor.unk34, 0xFF, 0x80);
        func_80195D50(o);
    }
}

void func_801B10B8(Actor *arg0, Vec3f *arg1, f32 arg2, f32 arg3);
/* A guess from the one call at 0x8019BBF8 (two integers); its body is still
 * assembly. */
void func_8018C700(s32 arg0, s32 arg1);

/* The frame of an enemy that sucks the ball in and spits it out.  It puffs
 * smoke from its third sphere every third frame.  Holding the ball
 * (D_8029F468.unk04) it plays animation 9; at the end of animation 10 it
 * fires the ball off (28 up, 2 back, turned to its heading).  In animation
 * 12 it faces the ball, drags it towards its second sphere harder the longer
 * the step has run (func_801B10B8), and from frame 10 of the clip pulls it
 * in 12 units a frame until it has it, then moves to its next step.
 *
 * What the ROM decided:
 *  - The ball's velocity is halved through $s0 (.x off the register, .z
 *    absolutely) and 150 instructions on the same register gives
 *    func_801B10B8 its actor (addiu $a0,$s0,-0x58): cse's, carried over the
 *    three skipped blocks in between.  VEC_SCALE_XZ and the two members
 *    written out are byte-identical here; the macro is a CHOICE.
 *  - The direction is normalised with the reciprocal written into the
 *    scaling (VSCALE(&sp18, 1.0f / d), one div.s into $f2); held in the
 *    local that then takes the pull it is in $f6 and the three products
 *    move down a register each (366/383).
 *  - The pull is assigned and then clamped in a second statement: the sum is
 *    narrowed to float before the comparison (cvt.s.d / c.lt.s).  Clamped in
 *    the one expression the comparison is done in double (363).
 *  - The two tests on the animation are one flag computation behind the
 *    first branch (xori / sltu / and at 0x8019BA78).
 *  - unk164 is written ahead of the last func_80178134, in its delay slot. */
void func_8019B968(Unk300 *o) {
    Vec3f sp18;
    Vec3f sp28;
    f32 d;
    f32 t;

    if (func_80147000(500) < 5) {
        func_80178134((s16)(func_80147000(3) + 0x5E), &o->actor.unk34, 0x64, 0x80);
    }
    if (D_802004E0 % 3 == 0) {
        sp18.x = o->actor.unkD8->unk58[2].unk00.x;
        sp18.y = o->actor.unkD8->unk58[2].unk00.y + 8.0f;
        sp18.z = o->actor.unkD8->unk58[2].unk00.z;
        sp28.x = sp28.z = 0.0f;
        sp28.y = 3.0f;
        func_80148D0C(&sp28, &o->actor.unk58, 0.8f);
        func_801B66D4(1, &sp18, &sp28, 0, 0);
    }

    if (D_8029F468.unk04 == o && o->actor.unkDC->unk02 != 10 && o->actor.unkDC->unk02 != 3) {
        func_80133998(o, 9, 1, 0, 0.0f);
        o->actor.unk28 |= 0x1000000;
        if (o->ai.unk198 & 8) {
            o->actor.unk84.y = o->actor.unk78.y;
            func_80133998(o, 10, 0, 0, 0.0f);
            o->ai.unk194 = 0x1E;
        }
    } else {
        o->actor.unk28 &= ~0x1000000;
        if (o->actor.unkDC->unk02 == 10 && o->actor.unkDC->unk04 != 0) {
            func_801B1344(5);
            sp18.x = 0.0f;
            sp18.y = 28.0f;
            sp18.z = -2.0f;
            func_801490AC(&D_8029F978.unk58, &sp18, o->actor.unk78.y);
            D_8029F978.unk28 |= 0x1000018;
            func_80133998(o, 0xB, 0, 0, 0.0f);
            func_80133998(o, 0xF, 1, 1, 0.0f);
            o->ai.unk164 = 0x96;
            func_80178134(0x5D, &o->actor.unk34, 0xC8, 0x80);
        }
    }

    if (D_8029F468.unk04 == o) {
        if (D_8029F468.unk1F != 6) {
            func_80178134(0x61, &o->actor.unk34, 0x64, 0x80);
            func_8018C700(0xC, -1);
            D_8029F978.unk28 &= ~0x18;
        }
        D_80290188[17] = -1;
    }

    if (o->actor.unkDC->unk02 == 0xC) {
        if (o->unk2C8[0].handle == 0) {
            func_801785E0(&o->unk2C8[0], 0x5B, 0x64, &o->actor.unk34, 0x80);
        }
        VEC_SCALE_XZ(&D_8029F978.unk58, 0.5);
        sp18.x = D_8029F978.unk34.x - o->actor.unk34.x;
        sp18.y = D_8029F978.unk34.y - o->actor.unk34.y;
        sp18.z = D_8029F978.unk34.z - o->actor.unk34.z;
        o->actor.unk84.y = func_801496C8(func_80147460(sp18.x, sp18.z));
        func_80160228(&o->actor, 1);
        func_80160228(&o->actor, 1);
        sp18.x = D_8029F978.unk34.x - o->actor.unkD8->unk58[1].unk00.x;
        sp18.y = D_8029F978.unk34.y - o->actor.unkD8->unk58[1].unk00.y;
        sp18.z = D_8029F978.unk34.z - o->actor.unkD8->unk58[1].unk00.z;
        d = sqrtf(sp18.x * sp18.x + sp18.y * sp18.y + sp18.z * sp18.z);
        if (d != 0.0f) {
            VSCALE(&sp18, 1.0f / d);
        }
        t = (f32)o->ai.unk178 * 2.0 / 10.0 + 1.0;
        t = MIN(3.0f, t);
        func_801B10B8(&D_8029F978, &sp18, -t, 1.0f - t / 6.0f);
        if (o->actor.unkDC->unk48[12].unk00 + 10 <= o->actor.unkDC->unk4C) {
            D_8029F978.unk28 &= ~0x18;
            if (D_8029F978.unk2C == &D_802902D8 && D_8028FBD8.unk23 == 0) {
                func_80167604(9);
            }
            if (d <= 12.0f) {
                func_80148D0C(&D_8029F978.unk34, &sp18, -d);
                func_80197794(o, o->ai.unk170 + 1, 1);
            } else {
                func_80148D0C(&D_8029F978.unk34, &sp18, -12.0f);
            }
        }
    } else {
        if (o->unk2C8[0].handle != 0) {
            o->unk2C8[0].unk04 -= 10;
            if (o->unk2C8[0].unk04 <= 0) {
                func_80178704(&o->unk2C8[0]);
            }
        }
    }
}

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
    if (o->actor.unkDC->unk02 == 15) {
        if (o->actor.unkDC->unk4C < 20.0f) {
            o->actor.unk58.x = o->actor.unk58.y = o->actor.unk58.z = 0.0f;
        }
        if (o->actor.unkDC->unk02 == 15) {
            if (o->actor.unkDC->unk4C > 36.0f) {
                o->actor.unk58.x = o->actor.unk58.x * 0.7;
                o->actor.unk58.y = o->actor.unk58.y * 0.7;
                o->actor.unk58.z = o->actor.unk58.z * 0.7;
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
 *  - `c` is &o->ai, a pointer of its own.  The ROM sets $s2 = o+0xE4 in the
 *    delay slot of the first early-out and uses it ONLY for the final
 *    `sh ...,0x194($s2)`; the EARLIER write of the same member is spelled
 *    o->ai.unk194 (`sh 0x278($s1)`), since the ROM does not share a base
 *    there.  src/code_80197360.c's func_80197794 has the same pair.
 *
 *  - `(D_8028FBD8.unk1E == 0) & (dist < K)` uses BITWISE & on purpose: the ROM ANDs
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
    Vec3f sp18;
    Vec3f sp28;
    NmeAi *c = &o->ai;

    if (o->actor.unk28 & 0x4000000) {
        if (D_8029F978.unk2C != &D_802902D8 || D_8028FBD8.unk23 != 0) {
            func_80133998(o, 4, 0, 0, 0.0f);
            o->ai.unk194 = -1;
        }
    }

    if (o->actor.unkDC->unk02 == 5) {
        d1 = func_80148E48(&D_8029F978.unk34, &o->actor.unk34);
        dist = func_80148E48(&D_802902D8.unk34, &o->actor.unk34);
        m = (d1 < dist) ? d1 : dist;                     /* min into temp: keeps one c.le.s */
        if (m <= 160.0f) {
            func_80133998(o, 0xA, 0, 0, 0.0f);
        }
    } else if (o->actor.unkDC->unk02 == 10) {
        if (o->actor.unkDC->unk04 != 0) {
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
         *     and holding the -1.0f constant) is dying at the add; writing it
         *     field-first (`+=`) would wrongly reuse f4 as the dest. sp28.x/sp28.z
         *     read the still-live 0.0 reg (f2) and compile identically either way,
         *     so all three sp28 lanes use the one form that sp28.y requires.
         *
         * sp28.y is assigned before the `sp28.x = sp28.z = 0.0f` chain so its
         * store comes first (ROM store order y,z,x), and the chain's right-to-left
         * evaluation yields the single `mtc1 $zero` shared by the x and z stores.
         */
        sp18.x = o->actor.unk40.x;
        sp18.y = o->actor.unk40.y - 17.0f;
        sp18.z = o->actor.unk40.z;
        sp18.x += o->actor.unk58.x;
        sp18.y += o->actor.unk58.y;
        sp18.z += o->actor.unk58.z;
        sp28.y = -1.0f;
        sp28.x = sp28.z = 0.0f;
        sp28.x = o->actor.unk58.x + sp28.x;
        sp28.y = o->actor.unk58.y + sp28.y;
        sp28.z = o->actor.unk58.z + sp28.z;
        func_801B66D4(1, &sp18, &sp28, 0, 0);
    }

    if (o->actor.unkDC->unk02 == 4) {
        if (o->actor.unkDC->unk04 != 0) {
            func_80133998(o, 6, 1, 0, 0.0f);
        }
    } else {
        dist = func_80148DB0(&D_802902D8.unk34, &o->actor.unk34);
        /* Bitwise & => branchless AND, single branch (see header note). */
        if ((D_8028FBD8.unk1E == 0) & (dist < 100.0f)) {
            if (o->ai.unk19E != 0) {
                o->actor.unk58.y = o->actor.unk58.y - (func_80149724((f32)o->ai.unk19E, 0.0f, D_802004E0) * o->ai.unk1A0) * 0.5;
            }
            sp18.y = D_802902D8.unk34.y + 15.0f;
            if (o->ai.normal[0]->unk28 & 8) {
                sp18.x = D_802902D8.unk34.x;
                sp18.z = o->ai.unk17C.z;
            } else {
                /* .z before .x: matches the ROM store order in this arm. */
                sp18.z = D_802902D8.unk34.z;
                sp18.x = o->ai.unk17C.x;
            }
            func_80193298(o, &sp18, 10.0f, 0x1006);
            sp18.x = D_802902D8.unk34.x - o->actor.unk34.x;
            sp18.y = D_802902D8.unk34.y - o->actor.unk34.y;
            sp18.z = D_802902D8.unk34.z - o->actor.unk34.z;
            o->actor.unk84.y = func_801496C8(func_80147460(sp18.x, sp18.z));
            if (dist < 65.0f) {
                if (o->actor.unkDC->unk02 != 11 && o->actor.unkDC->unk02 != 12) {
                    func_80133998(o, 0xC, 0, 0, 0.0f);
                    func_80133998(o, 0xB, 1, 1, 0.0f);
                }
            } else {
                if (o->actor.unkDC->unk02 == 11) {
                    func_80133998(o, 3, 0, 0, 0.0f);
                    func_80133998(o, 6, 1, 1, 0.0f);
                    func_80197794(o, 1, 1);
                }
            }
            if (o->actor.unkDC->unk02 == 11) {
                if ((D_802004E0 & 3) == 0) {
                    func_80178134(0x57, &o->actor.unk34, 0x64, 0x80);
                }
                func_801A9054(o, 3, 0);
            }
            c->unk194 = 1;                               /* sh 0x194($s2), $s2 = &o->ai */
        } else {
            o->actor.unk84.y = o->ai.unk1CC;
            if (o->actor.unkDC->unk02 == 11) {
                func_80133998(o, 3, 0, 0, 0.0f);
                func_80133998(o, 6, 1, 1, 0.0f);
                func_80197794(o, 1, 1);
            }
        }
    }
}

extern s16 D_801F01B8;
extern s16 D_801F01BA;
extern s16 D_801F01BC;
extern s16 D_801F01BE;
extern f32 D_801F01C0;
void func_80160920(Actor *arg0, f32 arg1, f32 arg2, Quat *arg3, s32 arg4);
/* Both still assembly in src/code_801AE510.c (func_801AEB0C is C there with a
 * pointer parameter and is called here with 500); guesses from these calls. */
void func_801AEC14(void);
void func_801AEB0C(s32 arg0);

/* The frame of an enemy that catches thrown things and throws them back, and
 * swallows the ball.  It trails a particle every D_801F01BA frames (the four
 * D_801F01B8.. words are set per level on frame 0).  For the first effect
 * node that is its own and inside 250 it either turns to the node and steps
 * (`mode` 2), or plays animation 4 and, by frame, holds the node still (0),
 * swings (1) or lets it go at the player.  Opcode 7 with no operand is the
 * lunge at the ball: on frames 181..186 of its animation, if the ball is in
 * its mouth, it bursts into ten particles and the ball is taken away.
 *
 * What the ROM decided, in the particle block at 0x8019C69C:
 *  - The lifetime is stored first (it is the call and the float -> u8
 *    conversion that open the block), then the four sizes are tripled, then
 *    two bytes are cleared, then the three copies of D_801F01B8, and LAST
 *    `unk108 = unk112`.  That order is forced by two things the ROM shows:
 *    the byte is read back straight behind its store and kept in $a1 to the
 *    end (lbu at 0x8019C7B0, sb 0x108 at 0x8019C7FC), and the load of
 *    D_801F01B8 stands in front of that last byte store (a byte store may
 *    alias anything, so sched cannot move a later load of a global above
 *    it).  About 200 orders with the copy ahead of the three were built
 *    (every place for it, for the byte clears and for the lifetime's store
 *    among the four sizes); the best of them is 850/858.
 *  - `k`, the size factor of a burst particle, is a local (read four times):
 *    written out at each use the first size is loaded ahead of the divide
 *    (857/858).
 *  - `found` is set ahead of `mode` (857/858 the other way).
 *  - The node's vector to the enemy and its dot product with the node's
 *    velocity are VSUB / VDOT; written out they are byte-identical (CHOICE).
 *  - Leaving the search with `break` after the three outcomes, not `return`:
 *    the tail runs either way (j 0x8019CBE8). */
void func_8019C52C(Unk300 *o) {
    Vec3f sp18;
    Vec3f sp28;
    Pcl *p;
    Effect *n;
    s32 mode;
    s32 i;
    s32 found;
    f32 d;
    f32 dot;

    o->actor.unk26 = func_80149724(8.0f, 0.0f, D_802004E0) * 40.0f + 80.0f;
    found = 0;
    if (D_802004E0 == 0) {
        if (D_801E7530[0].unk01 == 0x1E) {
            D_801F01B8 = 0x28;
            D_801F01BA = 3;
            D_801F01BC = 0x3C;
            D_801F01BE = 10;
        } else {
            D_801F01B8 = 1;
            D_801F01BA = 1;
            D_801F01BC = 0x78;
            D_801F01BE = 0x1E;
        }
    }
    if (D_802004E0 % D_801F01BA == 0) {
        p = func_801B66D4(0xC, &o->actor.unk34, &D_801ED3C4, 0, 0);
        if (p != NULL) {
            p->unk105 = 0xB4;
            p->unk106 = 0xFF;
            p->unk107 = 0x14;
            p->unk112 = D_801F01BC + func_80149724(10.0f, 0.0f, D_802004E0) * D_801F01BE;
            p->unk114 *= 3;
            p->unk116 *= 3;
            p->unk100 *= 3;
            p->unk102 *= 3;
            p->unk113 = 0;
            p->unk110 = 0;
            p->unk11A = p->unk11C = p->unk24 = D_801F01B8;
            p->unk108 = p->unk112;
        }
    }

    if (o->ai.unk178 == 1 && o->ai.instr.unk00 == 4) {
        if (func_80147000(10) < 5) {
            func_80178134(0x39, &o->actor.unk34, 0x64, 0x80);
        }
    }

    for (n = D_8029F210.sentinel.unk00; n != &D_8029F210.sentinel; n = n->unk00) {
        if (n->unk164 == &o->actor) {
            d = func_80148E48(&n->actor.unk34, &o->actor.unk34);
            if (d <= 250.0f) {
                found = 1;
                mode = 2;
                VSUB(&sp18, &n->actor.unk34, &o->actor.unk34);
                dot = VDOT(&sp18, &n->actor.unk58);
                if (d < 150.0f && dot < 0.0f) {
                    if (o->actor.unkDC->unk02 != 4) {
                        func_80133998(o, 4, 0, 0, 0.0f);
                        func_80133998(o, 5, 1, 1, 0.0f);
                    }
                }
                if (o->actor.unkDC->unk02 == 4) {
                    if (345.0f <= o->actor.unkDC->unk4C) {
                        if (0.0f < dot) {
                            mode = 1;
                        }
                        if (o->actor.unkDC->unk4C < 348.0f) {
                            if (d <= 26.0f) {
                                mode = 0;
                                n->actor.unk58.x = n->actor.unk58.y = n->actor.unk58.z = 0.0f;
                                n->unk15C = -2;
                            } else {
                                o->actor.unkDC->unk0C = 0.0f;
                            }
                        } else if (o->actor.unkDC->unk4C < 351.0f) {
                            func_80160920(&n->actor, 1.5f, 100.0f, &o->actor.unk9C, 1);
                            mode = 1;
                        } else {
                            func_80160920(&n->actor, 8.0f, 100.0f, &o->actor.unk9C, 1);
                            n->unk164 = &D_802902D8;
                            n->actor.unk24 = 100;
                            n->unk15C = 0;
                            n->actor.unk2C = &o->actor;
                            if (o->ai.unk174 != 0) {
                                func_801982F0(o);
                                o->ai.unk164 = 0x32;
                            }
                            func_80197794(o, 1, 1);
                            o->ai.unk178 = 2;
                        }
                    }
                }
                if (mode == 2) {
                    VSUB(&sp18, &n->actor.unk34, &o->actor.unk34);
                    o->actor.unk84.y = func_801496C8(func_80147460(sp18.x, sp18.z));
                    o->actor.unkD0->unk28 *= 6.0f;
                    func_80160228(&o->actor, 1);
                    o->actor.unkD0->unk28 /= 6.0f;
                    break;
                }
                VSUB(&sp18, &D_802902D8.unk34, &o->actor.unk34);
                o->actor.unk84.y = func_801496C8(func_80147460(sp18.x, sp18.z));
                o->actor.unkD0->unk28 *= 6.0f;
                func_80160228(&o->actor, 1);
                o->actor.unkD0->unk28 /= 6.0f;
                if (mode != 0) {
                    break;
                }
                func_801493EC(&n->actor.unk34, &n->actor.unk34, 0.5f, &o->actor.unk34, 0.5f);
                n->actor.unk34.y = n->actor.unk34.y + MIN(MAX(-6.0f, (o->actor.unk34.y + 15.0f - n->actor.unk34.y) / 2.0f), 6.0f);
                if (func_80160E00(&o->actor, &D_802902D8, 0.3f)) {
                    o->actor.unkDC->unk0C = o->actor.unkDC->unk48[4].unk04;
                }
                break;
            }
        }
    }
    if (!found) {
        if (o->actor.unkDC->unk02 == 4) {
            o->actor.unkDC->unk0C = o->actor.unkDC->unk48[4].unk04;
        }
    }

    if (o->ai.instr.unk00 == 4) {
        if (o->ai.unk178 == 1) {
            func_80133998(o, 0xE, 0, 1, 0.0f);
            func_80133998(o, 5, 1, 1, 0.0f);
            o->actor.unkDC->unk08 = 0;
        }
    } else if (o->ai.instr.unk00 == 3) {
        if (o->actor.unkDC->unk02 != 15 && o->ai.unk178 == 1) {
            func_80133998(o, 0xD, 0, 1, 0.0f);
            func_80133998(o, 0xF, 1, 1, 0.0f);
            o->actor.unkDC->unk08 = 0;
        }
    } else if (o->ai.instr.unk00 == 7 && o->ai.instr.unk1C.i == 0) {
        VSCALE(&o->actor.unk58, 0.5);
        if (D_8029F468.unk162 == 0 && D_8029F468.unk1F != 6 && D_8029F468.unk104 == 0) {
            if (181.0f <= o->actor.unkDC->unk4C && o->actor.unkDC->unk4C <= 186.0f) {
                sp18.x = 0.0f;
                sp18.y = 45.0f;
                sp18.z = -47.0f;
                func_801490AC(&sp18, &sp18, o->actor.unk78.y);
                VSUB(&sp28, &o->actor.unk34, &sp18);
                if (func_80148E48(&sp28, &D_8029F978.unk34) <= D_8029F978.unk30 + D_8029F978.unk30) {
                    for (i = 0; i < 10; i++) {
                        sp18 = D_8029F978.unk34;
                        sp18.x += (func_80147000(11) - 5) * 3;
                        sp18.y += (func_80147000(11) - 5) * 3;
                        sp18.z += (func_80147000(11) - 5) * 3;
                        p = func_801B66D4(0xB, &sp18, &D_801ED3C4, 0, 0);
                        if (p != NULL) {
                            s32 k = i % 3 + 3;
                            p->unk100 *= k;
                            p->unk102 *= k;
                            p->unk116 *= k;
                            p->unk114 *= k;
                        }
                    }
                    func_80178134(0x39, &o->actor.unk34, 0x64, 0x80);
                    func_80178134(0x3B, &o->actor.unk34, 0x64, 0x80);
                    if (D_801E7530[0].unk01 == 0x22) {
                        func_801AEC14();
                    } else if (func_80147000(100) < 0x32) {
                        func_8018C700(0xC, -1);
                        func_8014D61C(0, 0xC8, 0, 0xF0, -0x1E);
                    } else {
                        func_801AEB0C(500);
                        func_8014D61C(0xC8, 0, 0, 0xF0, -0x1E);
                    }
                }
            }
        }
        if (o->actor.unkDC->unk4C <= 186.0f) {
            func_80149428(&sp18, &o->actor.unk34, &D_8029F978.unk34);
            func_80149604(&sp18);
            VEC_SCALE_XZ(&sp18, 47.0f);
            func_8014932C(&sp18, &D_8029F978.unk34);
            sp18.y = D_8029F978.unk34.y + 45.0f;
            VSUB(&sp28, &o->actor.unk34, &sp18);
            d = sqrtf(sp28.x * sp28.x + sp28.y * sp28.y + sp28.z * sp28.z);
            if (D_801F01C0 < d) {
                VSCALE(&sp28, D_801F01C0 / d);
                VSUB(&o->actor.unk34, &o->actor.unk34, &sp28);
            } else {
                o->actor.unk34 = sp18;
            }
            VSUB(&sp18, &D_8029F978.unk34, &o->actor.unk34);
            o->actor.unk84.y = func_801496C8(func_80147460(sp18.x, sp18.z));
        }
    } else if (o->actor.unkDC->unk02 == 1) {
        if (o->ai.unk178 == 1) {
            func_80178134(0x3A, &o->actor.unk34, 0x64, 0x80);
        }
        VSUB(&sp18, &D_802902D8.unk34, &o->actor.unk34);
        o->actor.unk84.y = func_801496C8(func_80147460(sp18.x, sp18.z));
        if (o->ai.unk178 == 0x18) {
            func_801A9054(o, 7, 0);
            func_80178134(0x3B, &o->actor.unk34, 0x64, 0x80);
        }
    }
}

/* Reaction handler keyed on the span type unkDC->unk02, in four blocks.
 *
 * A real switch (cases 15, 9, 5, 0xC) whose bodies come out in source order;
 * case 9 uses "||" short-circuit pairs, cases 15/5/0xC a single test.  Then
 * three independent re-reads of unkDC->unk02: ==9 toggles flag bit 0x1000000;
 * ==0xC spawns a jittered Vec3f via func_801B66D4 and sets unk070 to 0.96, else
 * copies unkD0->unk18 into unk070; ==5 gates a func_801B9974 on a start range.
 *
 * FP compares are spelled field-first ("start > K") per the func_8019BF64
 * idiom.  The 2.0f is one load into $f20, reused across both func_80147000
 * calls. */
void func_8019D294(Unk300 *o) {
    Vec3f sp18;

    switch (o->actor.unkDC->unk02) {
    case 15:
        if (func_801A2944(1.0f, o)) {
            func_80178134(0x2E, &o->actor.unk34, 0xA, 0x80);
        } else if (func_801A2944(14.0f, o)) {
            func_80178134(0x2F, &o->actor.unk34, 0xA, 0x80);
        }
        break;
    case 9:
        if (func_801A2944(28.0f, o) || func_801A2944(36.0f, o)) {
            func_80178134(0x2E, &o->actor.unk34, 0xA, 0x80);
        } else if (func_801A2944(32.0f, o) || func_801A2944(40.0f, o)) {
            func_80178134(0x2F, &o->actor.unk34, 0xA, 0x80);
        }
        break;
    case 5:
        if (func_801A2944(84.0f, o)) {
            func_80178134(0x2C, &o->actor.unk34, 0xFF, 0x80);
        }
        break;
    case 0xC:
        if (func_801A2944(56.0f, o)) {
            func_80178134(0x2D, &o->actor.unk34, 0x64, 0x80);
        }
        break;
    }

    if (o->actor.unkDC->unk02 == 9) {
        o->actor.unk28 |= 0x1000000;
    } else {
        o->actor.unk28 &= ~0x1000000;
    }

    if (o->actor.unkDC->unk02 == 0xC) {
        if (o->actor.unkDC->unk4C > 48.0f) {
            sp18.x = o->actor.unk34.x + (f32)func_80147000(5) - 2.0f;
            sp18.y = o->actor.unk34.y - o->actor.unk30 + 3.0f;
            sp18.z = o->actor.unk34.z + (f32)func_80147000(5) - 2.0f;
            func_801B66D4(0, &sp18, &D_801ED3C4, 0, 0);
        }
        o->actor.unk70 = 0.96f;
    } else {
        o->actor.unk70 = o->actor.unkD0->unk18;
    }

    if (o->actor.unkDC->unk02 == 5) {
        if (o->actor.unkDC->unk4C > 83.0f && o->actor.unkDC->unk4C < 90.0f) {
            if (D_802AA708.unk00 == 0) {
                func_801B9974(&o->actor.unk34, 0x32, 700.0f, 350.0f, 1, 2);
            }
        }
    }
}

/* The frame of an enemy that carries the ball off.  While it holds the ball
 * (D_8029F468.unk04 is this enemy) its looping sound plays; an animation-7
 * step with flag 0x80 flies it onto the ball -- 4 units a frame towards a
 * point above the ball's top, snapping when inside 4 -- and takes hold.
 * Otherwise it startles when the player comes inside 150.  It lets go (the
 * ball is thrown, func_8016049C) when hit, when the player's flag 8 is up or
 * when the ball is 50 above its shadow.
 *
 * What the ROM decided:
 *  - `there` is a variable: $s1 is cleared before the first distance, set
 *    in both arms and tested after the join (beqz $s1 at 0x8019D81C).
 *  - The ball's velocity, position, flags and collision record are members
 *    of D_8029F978, the held enemy and the offset vector members of
 *    D_8029F468.
 *  - The instruction's operands go to func_80194D30 as the address of the
 *    vector view of unk04 and the integer view of unk1C (addiu $a1,$s0,0xE8
 *    / lw $a2,0x100($s0)). */
void func_8019D58C(Unk300 *o) {
    Vec3f sp18;
    Vec3f sp28;
    s32 there;
    f32 d;

    if (D_8029F468.unk04 == o) {
        if (o->unk2C8[0].handle == 0) {
            func_801785E0(&o->unk2C8[0], 0x17, 0x64, &o->actor.unk34, 0x80);
        }
        o->actor.unk28 |= 0x1000000;
        if (D_8029F468.unk1F == 1) {
            o->actor.unk58.x = o->actor.unk58.x * 0.8;
            o->actor.unk58.z = o->actor.unk58.z * 0.8;
        }
    } else {
        if (o->unk2C8[0].handle != 0) {
            o->unk2C8[0].unk04 = o->unk2C8[0].unk04 - 5;
            if (o->unk2C8[0].unk04 <= 0) {
                func_80178704(&o->unk2C8[0]);
            }
        }
        o->actor.unk28 &= ~0x1000000;
    }

    if (o->actor.unkDC->unk02 == 7 && (o->ai.instr.unk28 & 0x80)) {
        if (func_8015C4C8() == 0) {
            D_8029F978.unk58.x = D_8029F978.unk58.x * 0.7;
            D_8029F978.unk58.z = D_8029F978.unk58.z * 0.7;
        }
        sp18 = D_8029F978.unk34;
        sp18.y = sp18.y + (D_8029F978.unkD8->unk58[0].unk18 + o->actor.unk30);
        sp28.x = sp18.x - o->actor.unk34.x;
        sp28.y = sp18.y - o->actor.unk34.y;
        sp28.z = sp18.z - o->actor.unk34.z;
        there = 0;
        d = sqrtf(sp28.x * sp28.x + sp28.y * sp28.y + sp28.z * sp28.z);
        if (d <= 4.0f) {
            there = 1;
        } else {
            func_80148D0C(&o->actor.unk34, &sp28, 4.0f / d);
            sp28.x = sp18.x - o->actor.unk34.x;
            sp28.y = sp18.y - o->actor.unk34.y;
            sp28.z = sp18.z - o->actor.unk34.z;
            d = sqrtf(sp28.x * sp28.x + sp28.y * sp28.y + sp28.z * sp28.z);
            if (d <= 4.0f) {
                there = 1;
            }
        }
        if (there) {
            o->actor.unk34 = sp18;
            func_80194D30(o, &o->ai.instr.unk04.v, o->ai.instr.unk1C.i, o->ai.instr.unk28);
            D_8029F978.unk28 |= 1;
            func_80133998(o, 9, 1, 1, 0.0f);
            o->actor.unk58 = D_8029F978.unk58;
            D_8029F468.unk08.x = D_8029F978.unk34.x - o->actor.unk34.x;
            D_8029F468.unk08.y = D_8029F978.unk34.y - o->actor.unk34.y;
            D_8029F468.unk08.z = D_8029F978.unk34.z - o->actor.unk34.z;
            func_80197794(o, o->ai.unk170 + 1, 1);
        }
    } else {
        if (o->ai.instr.unk00 != 0x17 && o->ai.instr.unk00 != 9 && o->actor.unkDC->unk02 != 0xA &&
            o->actor.unkDC->unk02 != 8 && o->ai.unk188 == 0 &&
            func_80160E00(&o->actor, &D_802902D8, 0.6f) != 0 &&
            func_80148DB0(&o->actor.unk34, &D_802902D8.unk34) <= 150.0f) {
            func_80178134(0x15, &o->actor.unk34, 0x64, 0x80);
            func_801A9054(o, 9, 0);
            o->ai.unk188 = 0x32;
        } else if (o->ai.unk188 != 0) {
            o->ai.unk188 = o->ai.unk188 - 1;
        }
    }

    if (o->ai.instr.unk00 == 3 && D_8029F978.unk2C == &o->actor) {
        o->actor.unk84.y =
            func_801496C8(func_80147460(o->actor.unk58.x, o->actor.unk58.z) + 3.141592654);
    }

    if ((o->ai.unk198 & 8) || (D_8029F468.unk10C & 8) || D_8029F978.unkCC->unk00 == -1.0f ||
        D_8029F978.unk30 + 50.0f < D_8029F978.unkCC->unk00) {
        if (D_8029F468.unk04 == o) {
            func_80178134(0x7C, &o->actor.unk34, 0x64, 0x87);
            func_801B1344(5);
            func_801982F0(o);
            func_80133998(o, 0xF, 1, 1, 0.0f);
            func_80197794(o, o->ai.unk170, 0);
            o->actor.unk58.y = o->actor.unk58.y + 8.0f;
            func_8016049C(&o->actor, -3.0f, 20.0f);
            o->ai.unk164 = 0x46;
            o->ai.unk188 = 0x46;
        } else {
            if (o->actor.unkD8->unk188 != 0 && (o->ai.unk198 & 8)) {
                func_80178134(0x6D, &o->actor.unk34, 0x64, 0x87);
                o->actor.unk58.y = 5.0f;
            }
        }
    }
}

/* sp10 is declared before sp20 because the ROM puts it at frame-vars offset 0
 * (BLK locals get their slots in declaration order, 12 bytes each rounded to
 * 16, so 0x10 and 0x20 with a 16-byte argument area below).
 *
 * sp20.y is deliberately never written -- the ROM writes only 0x20 and 0x28 of
 * that slot.  Nothing here READS it; func_80149428 receives the address, so
 * this reproduces the original's behaviour rather than relying on an
 * uninitialised value. */
void func_8019DB7C(Unk300 *o) {
    Vec3f sp10;
    Vec3f sp20;

    if (o->ai.instr.unk00 == 0x17 && o->ai.unk178 == 2) {
        func_80178134(0x68, &o->actor.unk34, 0x32, 0x8C);
    }
    if (o->actor.unkD8->unk188 != 0) {
        if (o->actor.unkDC->unk02 != 7) {
            if (func_801A2944(35.0f, o) != 0) {
                func_80178134(0xDA, &o->actor.unk34, 0x32, 0x80);
            }
            o->actor.unk58.x = o->actor.unk58.x * 0.6;
            o->actor.unk58.z = o->actor.unk58.z * 0.6;
        }
        if (o->ai.unk164 == 0) {
            if (func_80149044(&o->ai.unk1AC.pos, &o->actor.unk34) == 0) {
                sp20.x = o->ai.unk1AC.pos.x + o->ai.unk1AC.size.x / 2.0f;
                sp20.z = o->ai.unk1AC.pos.z + o->ai.unk1AC.size.z / 2.0f;
                func_80149428(&sp10, &sp20, &o->actor.unk34);
                o->actor.unk84.y = func_801496C8(func_80147460(sp10.x, sp10.z));
                func_80197794(o, 1, 0);
                o->ai.unk164 = 0x50;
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
 * 3. The unkDC->unk02 == 0xC facing block: subtract the global target Vec3f
 *    D_8029030C component-wise into a scratch Vec3f, then two atan2/asin-style
 *    angle computations.  The sqrt.s + NaN-path "jal func_801C4030" is cc1's
 *    own inline expansion of the declared sqrtf(); func_801C4030 is sqrtf's
 *    address, aliased in hardcoded_syms.txt, and is NOT a source-level call.
 * 4. The unkDC->unk02 == 3 && unk25C == 1 block.
 *
 * (Vec3f *)&o->unk058 is this object's own three scalar f32s 0x58/0x5C/0x60
 * (used as scalars in sibling func_8019B658) handed to func_80148D0C as a
 * Vec3f*. */
void func_8019DCE4(Unk300 *o) {
    Vec3f sp10;

    if (o->ai.unk188 == 1 && o->ai.unk194 == 0) {
        if (o->actor.unk28 & 0x4000000) {
            o->ai.unk188 = 0x14;
            func_80148D0C(&D_8029F978.unk58, &o->actor.unk58, 3.0f);
        }
        if (o->ai.unk164 == 0) {
            o->ai.unk164 = 0x64;
            o->ai.unk188 = 0;
        }
        func_80193298(o, &D_8029F978.unk34, 0.0f, 0x2001);
    } else if (o->ai.unk188 >= 2) {
        o->ai.unk188 = o->ai.unk188 - 1;
    }

    if (o->ai.unk174 == 0 && o->ai.unk164 == 0) {
        if (func_80148E48(&o->actor.unk34, &D_8029F978.unk34) <= 130.0f) {
            o->ai.unk164 = 0x96;
            o->ai.unk188 = 1;
        }
    }

    if (o->actor.unkDC->unk02 == 0xC) {
        sp10.x = o->actor.unk34.x - D_802902D8.unk34.x;
        sp10.y = o->actor.unk34.y - D_802902D8.unk34.y;
        sp10.z = o->actor.unk34.z - D_802902D8.unk34.z;
        o->actor.unk84.y = func_801496C8(func_80147460(sp10.x, sp10.z));
        o->actor.unk84.x = func_801496C8(func_80147460(-sp10.y, sqrtf(sp10.x * sp10.x + sp10.z * sp10.z)));
        o->actor.unk84.z = 0.0f;
        func_80160228(&o->actor, 1);
        func_80160228(&o->actor, 0);
    }

    if (o->actor.unkDC->unk02 == 3 && o->ai.unk178 == 1) {
        func_80178134(0x66, &o->actor.unk34, 0x64, 0x80);
        func_801A9054(o, 0xA, 0);
        o->actor.unk84.x = 0.0f;
    }
}

/* Larger reaction handler, four independent "if (unkDC->unk02 == K)" blocks
 * (K = 11, 5, 9, 10) each re-loading unkDC->unk02 -- NOT a switch -- plus a
 * final unkE4 == 0x17 block.
 *
 * unk2C8[0] is the enemy's first sound slot: its handle says whether the
 * effect is playing, and unk04 is counted down by 5 until <= 0, when
 * func_80178704 stops it.
 *
 * sp18/sp28 field order is x, z, y: the .y assignment is last in source for
 * both (writing x,y,z scores 177/216).  flags
 * gets |= 0x80080000 in the unkE4 branch, &= ~0x80000 in its else.  The shared
 * literal 2 (unk25C == 2 and func_801B9974's last arg) stays in one register. */
void func_8019DEE8(Unk300 *o) {
    Vec3f sp18;
    Vec3f sp28;

    if (o->actor.unkDC->unk02 == 11) {
        func_801936CC(o, &D_802902D8.unk34, 0.0f, 1);
    }
    if (o->actor.unkDC->unk02 == 5) {
        if (o->unk2C8[0].handle == 0) {
            func_801785E0(&o->unk2C8[0], 0x26, 0x64, &o->actor.unk34, 0x80);
        }
        if (func_801A2944(15.0f, o)) {
            func_80178134(0x28, &o->actor.unk34, 0x32, 0x80);
        } else if (func_801A2944(47.0f, o)) {
            func_80178134(0x28, &o->actor.unk34, 0x32, 0x80);
        } else if (func_801A2944(31.0f, o)) {
            func_80178134(0x29, &o->actor.unk34, 0x32, 0x80);
        } else if (func_801A2944(63.0f, o)) {
            func_80178134(0x29, &o->actor.unk34, 0x32, 0x80);
        }
    } else {
        if (o->unk2C8[0].handle != 0) {
            o->unk2C8[0].unk04 -= 5;
            if (o->unk2C8[0].unk04 <= 0) {
                func_80178704(&o->unk2C8[0]);
            }
        }
    }
    if (o->actor.unkDC->unk02 == 9) {
        if (func_801A2944(122.0f, o)) {
            func_80178134(0x28, &o->actor.unk34, 0x64, 0x80);
        } else if (func_801A2944(128.0f, o)) {
            func_80178134(0x29, &o->actor.unk34, 0x64, 0x80);
        }
    }
    if (o->actor.unkDC->unk02 == 10) {
        if (func_801A2944(94.0f, o)) {
            func_80178134(0x27, &o->actor.unk34, 0x64, 0x80);
        } else if (func_801A2944(105.0f, o)) {
            func_80178134(0x27, &o->actor.unk34, 0x64, 0x80);
        }
        if (D_802004E0 & 1) {
            func_80149318(&sp18, &o->actor.unk34);
            sp18.x = sp18.x + (func_80147000(11) - 5);
            sp18.z = sp18.z + (func_80147000(11) - 5);
            sp18.y = o->actor.unk34.y + 25.0f;
            sp28.x = func_80147000(5) - 2;
            sp28.z = func_80147000(5) - 2;
            sp28.y = 4.0f;
            func_801B66D4(0x12, &sp18, &sp28, 0, 0);
        }
    }
    if (o->ai.instr.unk00 == 0x17) {
        if (o->ai.unk178 == 2) {
            func_80178134(0x7D, &o->actor.unk34, 0x64, 0x80);
        }
        o->actor.unk28 |= 0x80080000;
        if (o->actor.unkD8->unk188 != 0 && o->actor.unkD8->unk189 == 0) {
            func_80178134(0x2A, &o->actor.unk34, 0xC8, 0x80);
            func_801B9974(&o->actor.unk34, 6, 2000.0f, 1000.0f, 1, 2);
            func_801B7984(&o->actor.unk34, -20.0f);
            func_801A02A0(&o->actor.unk34, 0x14, -28.5f, 0.3f);
        }
    } else {
        o->actor.unk28 &= ~0x80000;
    }
}

/* The frame of a flying enemy with two looping sounds (its wings, slots 0 and
 * 1, played while animation 15, 13 or 9 runs and stopped otherwise).  On
 * opcode 9 it starts animation 9 when the step begins; on opcode 2 it turns,
 * starts animation 10 once its heading is within 0.4 of a quarter turn from
 * the target heading, and when that ends snaps to it and goes back to
 * animation 5.  Being hit (flag 0x04000000) tips it over for 70 frames.
 *
 * What the ROM decided:
 *  - Three pointers set in the prologue and used only by the opcode block
 *    (0x8019E334..0x8019E470): `c` is &o->ai ($s4, addiu), `p` a copy of the
 *    parameter ($s3, addu) and `in` the instruction at the head of `c` ($s5,
 *    addu from $s4).  The opcode is read as 0($s5), the step timer as
 *    0x178($s4), the actor's members as 0x88($s3); everything before and
 *    after goes through $s2.  They are src/code_80197360.c's `c`, `in` and
 *    its parameter copy.  Through `o` alone the block is one base register
 *    (180/188 aligned); two views of one address in two registers are two
 *    variables.
 *  - Their declaration order is the prologue's order (c, p, in); with p
 *    first the two initialisers swap (186/188).
 *  - The first test is 0xE4($s2) whether it is spelled through `in` or
 *    through `o`: inside the first extended block cse rewrites a read through
 *    a copy back to the original.
 *  - ABS() of a double local: the comparison is distributed into both arms
 *    (two pooled 0.4, 0x8010AA60 and 0x8010AA68) and the call's first store
 *    is shared between them (bc1tl with `sw $zero,0x10($sp)` in the slot,
 *    bc1f / nop / the same store).  Written as if / else statements each arm
 *    keeps its own call (184 words).
 *  - 0x8010AA70 is 4.712389f, three quarters of a turn. */
void func_8019E248(Unk300 *o) {
    NmeAi *c = &o->ai;
    Unk300 *p = o;
    Instr *in = &c->instr;
    s32 fade;
    f64 d;

    if (in->unk00 != 9) {
        o->actor.unk84.z = 0.0f;
    }
    if (o->ai.unk174 == 2) {
        func_80178134(0x58, &o->actor.unk34, 0x64, 0x80);
    }
    if (o->actor.unkDC->unk02 == 15 || o->actor.unkDC->unk02 == 13 || o->actor.unkDC->unk02 == 9) {
        fade = (o->actor.unkDC->unk02 == 9) ? 0x96 : 0x78;
        if (o->unk2C8[0].handle == 0) {
            func_801785E0(&o->unk2C8[0], 0x59, 0x64, &o->actor.unk34, fade);
            func_801785E0(&o->unk2C8[1], 0x5A, 0x64, &o->actor.unk34, fade);
        }
    } else {
        func_80178704(&o->unk2C8[0]);
        func_80178704(&o->unk2C8[1]);
    }
    if (in->unk00 == 9) {
        if (c->unk178 == 1) {
            func_80133998(p, 9, 1, 0, 0.0f);
        }
    }
    if (in->unk00 == 2) {
        if (c->unk178 == 1) {
            d = func_801494CC(p->actor.unk84.y, p->actor.unk78.y) - 1.570796327;
            if (ABS(d) < 0.4) {
                func_80133998(p, 0xA, 0, 0, 0.0f);
            }
        }
        if (p->actor.unkDC->unk02 == 0xA) {
            if (p->actor.unkDC->unk04 == 0) {
                p->actor.unk84.y = p->actor.unk78.y;
            } else {
                p->actor.unk78.y = p->actor.unk84.y;
                func_8015C350(&p->actor.unk9C, &p->actor.unk78.x);
                func_80133998(p, 5, 1, 0, 0.0f);
                func_80133BD0(p);
            }
        }
    }
    if ((o->actor.unk28 & 0x04000000) && o->ai.unk174 == 0) {
        o->ai.unk188 = 0x46;
        o->ai.unk194 = 0x46;
        o->actor.unk84.x = 4.712389f;
        o->ai.unk198 |= 1;
        o->actor.unkDC->unk0C = 0.0f;
    }
    if (o->ai.unk188 > 0) {
        o->ai.unk188 = o->ai.unk188 - 1;
        if (o->ai.unk188 == 0xA) {
            o->actor.unk84.x = 0.0f;
            o->ai.unk198 &= ~1;
            o->actor.unkDC->unk0C = o->actor.unkDC->unk48[o->actor.unkDC->unk02].unk04;
        }
    }
}

/* The frame of an enemy that grabs the ball: footstep and grunt sounds by
 * animation frame (a real switch: 15, 9, 10, 4 in the ROM's block order),
 * a wake-up when the player or the ball comes inside 100 while it idles
 * (animation 5), and, hit (flag 8) while it is not already down, a knock-back
 * that makes it drop the ball and restart its normal program at step 3.
 *
 * `if (unk174 != 0) unk174 = 0;` is the ROM's (lw / beqz / sw $zero at
 * 0x8019E754); the 100.0f is one load in $f20 for both distance tests. */
void func_8019E538(Unk300 *o) {
    if (o->actor.unkDC->unk02 == 6) {
        o->ai.unk198 |= 1;
    } else {
        o->ai.unk198 &= ~1;
    }

    switch (o->actor.unkDC->unk02) {
    case 15:
        if (func_801A2944(69.0f, o)) {
            func_80178134(0x38, &o->actor.unk34, 0x64, 0x80);
        } else if (func_801A2944(84.0f, o)) {
            func_80178134(0x38, &o->actor.unk34, 0x64, 0x80);
        }
        break;
    case 9:
        if (func_801A2944(119.0f, o)) {
            func_80178134(0x38, &o->actor.unk34, 0x64, 0x80);
        } else if (func_801A2944(123.0f, o)) {
            func_80178134(0x38, &o->actor.unk34, 0x64, 0x80);
        }
        break;
    case 10:
        if (func_801A2944(87.0f, o)) {
            func_80178134(0x7F, &o->actor.unk34, 0x64, 0x80);
        }
        break;
    case 4:
        if (func_801A2944(136.0f, o)) {
            func_80178134(0x80, &o->actor.unk34, 0x64, 0x80);
        }
        break;
    }

    if (o->actor.unkDC->unk02 == 5) {
        if (func_80148E48(&D_802902D8.unk34, &o->actor.unk34) <= 100.0f ||
            func_80148E48(&D_8029F978.unk34, &o->actor.unk34) <= 100.0f) {
            o->ai.unk196 = 1;
        }
    } else if (o->actor.unkDC->unk02 == 15) {
        o->ai.unk188 = 0;
        o->ai.unk164 = 0;
    }

    if (o->actor.unkDC->unk02 == 9) {
        o->actor.unk28 |= 0x1000000;
    } else {
        o->actor.unk28 &= ~0x1000000;
    }

    if ((o->ai.unk198 & 8) && o->ai.unk188 == 0) {
        o->actor.unk84.y = o->actor.unk78.y;
        func_80160610(&o->actor, -3.0f, 20.0f);
        o->ai.unk188 = 1;
        o->ai.unk164 = 2000;
        if (o->ai.unk174 != 0) {
            o->ai.unk174 = 0;
        }
        if (D_8029F468.unk04 == o) {
            func_801963AC();
            D_8029F978.unk58.y = 9.0f;
            func_80160B6C(&o->actor, &D_8029F978, 5.0f, 30.0f);
        }
        o->ai.unk16C = o->ai.normal;
        func_80197794(o, 3, 1);
    }
}

/* The frame of the big enemy the pair of func_801A21B8 attends.  It leaves
 * footprints and dust while it is on the ground, throws something on frames
 * 135..146 of animation 12 (the thing is func_801A9054's effect 13, given a
 * collision record and a size here), and lands from a jump (animation 8)
 * with a footprint, a shake and a ring of five puffs.  The ball hitting it
 * costs a hit point; at two left it knocks the ball away, sends records 1
 * and 2 off on step 1 and starts spinning (unk188 == 2) until it is 470 from
 * the middle, where it dies.
 *
 * What the ROM decided:
 *  - `step` is a local initialised at its declaration (see there).
 *  - `n`, the state read for the last block, is a variable of its own: the
 *    ROM keeps it in $s0 across func_80178134 for func_801B9894's last
 *    argument.  Read twice from the record it is reloaded (one word long);
 *    with the loop counter reused it takes $s2, with `hp` 540/564.
 *  - The two stores written ahead of calls (unkD4->unk30 before
 *    func_80178134, the flags before func_80149428) are in those calls'
 *    delay slots.
 *  - The thrown thing's three sizes are one chained assignment (stores
 *    0x38, 0x74, 0x70 off one loaded pointer).
 *  - The particle's first two sizes are signed (lh), the other two unsigned.
 *  - The puff's velocity is scaled x then z; the ROM's loads come out z
 *    first. */
void func_8019E7E8(Unk300 *o) {
    Vec3f sp18;
    Vec3f sp28;
    s32 hp;
    s32 i;
    s32 n;
    f32 angle;
    /* A fifth of a turn, 2*pi/5 (0x3FA0D97C), added to `angle` once per puff
     * in the loop below.  That it is a local initialised here, and not a
     * literal at its one use, is where the ROM loads it: into $f24 in the
     * function's first block (0x8019E828), 300 instructions above the loop,
     * and as the FIRST entry of the function's pool (0x8010AA94, ahead of
     * the 4.0f the second statement uses).  loop.c hoists a constant to the
     * loop's own pre-header and no further.  Built:
     *   the literal in the loop      562 words, 504/564 aligned: loaded
     *                                inside the loop into $f2, $f24/$f25
     *                                not saved, frame 0x68
     *   the local assigned just      564 words, 548/564 aligned: $f24, but
     *   ahead of the loop            loaded in the pre-header, and the pool
     *                                entry is not the first
     * How the original wrote the initialiser (this literal, or an expression
     * the compiler folded to it) is not recoverable.  Landed on the driver's
     * reading of the contract: the variable is shown by the ROM, not by a
     * score. */
    f32 step = 1.2566371f;
    Pcl *pcl;
    Effect *part;

    if (o->actor.unkD4->unk30 != 0) {
        o->actor.unkD4->unk30 = o->actor.unkD4->unk30 - 1;
    }

    if (o->actor.unkD8->unk188 != 0 && o->actor.unkCC->unk00 <= o->actor.unk30 + 4.0f) {
        o->actor.unk28 &= ~0x80000;
    } else {
        o->actor.unk28 |= 0x80000;
    }

    if (o->actor.unkDC->unk02 == 0xF) {
        if (func_801A2944(33.0f, o) != 0) {
            func_80178134(0xE, &o->actor.unk34, 0x64, 0x80);
        } else if (func_801A2944(43.0f, o) != 0) {
            func_80178134(0xF, &o->actor.unk34, 0x64, 0x80);
        }
    }

    if (o->actor.unkD4->unk09 != 0) {
        sp18.x = 0.0f;
        sp18.z = -55.0f;
        func_801490AC(&sp18, &sp18, o->actor.unk78.y);
        func_8014932C(&sp18, &o->actor.unk34);
        sp18.y = o->actor.unk34.y;
        func_801B614C(&sp18, &o->actor.unk58, 0, -7.5f, 5.0f, &D_801ED3E0);
        if ((o->actor.unk90[1] != 0.0f && D_802004E0 % 3 == 0) || D_802004E0 % 10 == 0) {
            sp28.x = func_80147000(5) - 2;
            sp28.y = func_80147000(9) + 4;
            sp28.z = func_80147000(5) - 2;
            sp18.y = sp18.y - 15.0f;
            pcl = func_801B66D4(3, &sp18, &sp28, 0, 0);
            if (pcl != 0) {
                if (func_80147000(0xA) < 5) {
                    pcl->unk109 |= 2;
                }
            }
        }
    }

    if (o->ai.unk188 != 2) {
        if (ABS(o->actor.unk90[1]) < 0.05) {
            o->ai.unk194 = 0;
            o->actor.unkD0->unk24[1] = 1;
            o->actor.unk90[1] = 0.0f;
        }
    }

    if (o->actor.unkDC->unk02 == 0xC) {
        if (135.0f <= o->actor.unkDC->unk4C && o->actor.unkDC->unk4C <= 146.0f) {
            if (o->unk2C8[0].handle == 0) {
                func_801785E0(&o->unk2C8[0], 0xC, 0x64, &o->actor.unk34, 0x80);
            }
            part = func_801A9054(o, 0xD, 0);
            if (part != 0) {
                part->actor.unk28 |= 8;
                part->unk120 = 0xB;
                part->unk11E = 0xB;
                func_80142700(&part->actor, 2);
                part->actor.unkD8->unk58[0].unk18 = part->actor.unkD8->unk58[0].unk1C = part->actor.unk30 = D_801F0DA0;
            }
        }
    } else {
        if (o->unk2C8[0].handle != 0) {
            o->unk2C8[0].unk04 = o->unk2C8[0].unk04 - 5;
            if (o->unk2C8[0].unk04 <= 0) {
                func_80178704(&o->unk2C8[0]);
            }
        }
    }

    if (o->actor.unkDC->unk02 == 8 && o->actor.unkD8->unk188 != 0 && o->actor.unkD8->unk189 == 0) {
        func_80178134(0xD, &o->actor.unk34, 0xFF, 0x80);
        func_801A02A0(&o->actor.unk34, 0x15, -o->actor.unk30 / 1.1, -0.7f);
        func_801B9974(&o->actor.unk34, 5, 5000.0f, 2500.0f, 1, 3);
        angle = (f32)func_80147000(6);
        for (i = 0; i < 5; i++) {
            sp18.x = 25.0f;
            sp18.z = 0.0f;
            func_801490AC(&sp18, &sp18, angle);
            sp18.y = -20.0f;
            func_80149318(&sp28, &sp18);
            sp28.x *= 0.2;
            sp28.z *= 0.2;
            sp28.y = 0.0f;
            sp18.x = sp18.x + o->actor.unk34.x;
            sp18.y = sp18.y + o->actor.unk34.y;
            sp18.z = sp18.z + o->actor.unk34.z;
            angle = angle + step;
            pcl = func_801B66D4(0, &sp18, &sp28, 0, 0);
            if (pcl != 0) {
                if (i & 1) {
                    pcl->unk109 |= 2;
                }
                pcl->unk100 *= 2;
                pcl->unk102 *= 2;
                pcl->unk116 = pcl->unk116 << 1;
                pcl->unk114 = pcl->unk114 << 1;
            }
        }
    }

    if ((o->actor.unk28 & 0x4000000) && o->ai.unk194 == 0 && D_8029F978.unkD8->unk188 == 0 &&
        D_8028FBD8.unk1E == 0 && (D_8029F978.unk2C == NULL || D_8028FBD8.unk23 != 0)) {
        o->actor.unkD4->unk30 = 0x14;
        func_80178134(0x75, &o->actor.unk34, 0x64, 0x46);
        hp = (s8)--o->actor.unkD4->unk00;
        if (hp == 2) {
            o->actor.unk28 &= ~0x19;
            func_80149428(&sp18, &D_8029F978.unk34, &o->actor.unk34);
            func_80149604(&sp18);
            func_80148D50(&D_8029F978.unk34, &sp18, 2.0f);
            func_80148D50(&D_8029F978.unk58, &sp18, 2.0f);
            func_80148D50(&o->actor.unk58, &sp18, -15.0f);
            o->actor.unk28 &= ~1;
            o->actor.unkD0->unk18 = 1.0f;
            o->actor.unk70 = 1.0f;
            o->ai.unk188 = hp;
            o->actor.unkD0->unk28 = 0.45f;
            o->ai.unk194 = 0x2710;
            o->ai.unk164 = 0x2710;
            func_80197794(&D_802996E8[1], 1, 1);
            D_802996E8[1].actor.unk28 |= 0x111;
            D_802996E8[1].ai.unk188 = 1;
            D_802996E8[1].actor.unkD4->unk08 = 0;
            func_80197794(&D_802996E8[2], 1, 1);
            D_802996E8[2].actor.unk28 |= 0x110;
            D_802996E8[2].ai.unk188 = 1;
            D_802996E8[2].ai.unk164 = 0x96;
        } else {
            o->ai.unk194 = 0x2710;
            if (D_802004E0 & 1) {
                o->actor.unk90[1] = 0.6f;
            } else {
                o->actor.unk90[1] = -0.6f;
            }
            o->actor.unkD0->unk24[1] = 0;
        }
    }

    n = o->ai.unk188;
    if (n == 2) {
        f32 len;
        o->actor.unk84.y = o->actor.unk78.y = func_801496C8(o->actor.unk78.y + 0.45);
        o->actor.unk58.y = 0.0f;
        len = sqrtf(o->actor.unk34.x * o->actor.unk34.x + o->actor.unk34.z * o->actor.unk34.z);
        if (470.0f < len) {
            func_80178134(0xD, &o->actor.unk34, 0xFF, 0x80);
            func_801B9894(6, 1000, 500, 1, n);
            o->actor.unkD0->unk18 = 0.9f;
            o->actor.unkD0->unk28 = 0.07f;
            func_80195D50(o);
        }
    }
}

extern f32 D_8028FBCC;
extern s32 D_801EEB70;
void func_80160830(Actor *arg0, f32 arg1);

/* The frame of the second rider on enemy record 0 (func_8019F9F4 is the
 * first): until it is let go it sits on that record's second sphere.  It
 * first puts a point for the camera to look at, 70 above a spot pushed out
 * from the player towards itself, while that spot is inside 500 of the
 * middle.  Loose, it walks at the player or circles the ball, and jumps on
 * animation 7.  Hit by the ball going faster than 7 (or with flag 8) it
 * either gives up (func_80167604) or throws the player off and counts 250
 * frames down, at the end of which, hit again, it dies and sends record 2
 * off on step 0.
 *
 * What the ROM decided:
 *  - The look-at point is built x, z, y: with the y assignment last the
 *    ROM's schedule falls out (the x store ahead of the y load, the y
 *    difference `sub.s $f8,$f0,$f0`); x, y, z is 582/591 with the same
 *    words in another order.
 *  - Record 0's sphere, heading and animation, record 2's state, the
 *    camera's point and the player's velocity are members of the objects
 *    they lie in.
 *  - In the throw the player's velocity is doubled before unk70 and the
 *    flags are written: the first member of D_802902D8 the block names is
 *    the one cse keeps in a register (la 0x80290330 at 0x8019F5D8, the
 *    others absolute).  With unk70 first every access is absolute (582).
 *  - The heading is assigned in each of the four arms, func_801496C8
 *    included; cross-jumping leaves one call (0x8019F7D0) and each arm
 *    computes straight into $f12.  With the angle in a local and one call
 *    behind the arms the two additions are merged as well (588 words).
 *  - `sp10.z = unkD0->unk04` is written ahead of `sp10.x = 0.0f`
 *    (0x8019F7E4); the other order is 590/591.
 *  - func_80197794's first argument at 0x8019F4D4 is &D_802996E8[2]. */
void func_8019F0B8(Unk300 *o) {
    Vec3f sp10;
    Vec3f sp20;
    f32 dist;

    sp10.x = o->actor.unk34.x;
    sp10.z = o->actor.unk34.z;
    sp10.y = D_802902D8.unk34.y;
    sp20.x = D_802902D8.unk34.x - sp10.x;
    sp20.y = D_802902D8.unk34.y - sp10.y;
    sp20.z = D_802902D8.unk34.z - sp10.z;
    func_80149568(&sp20);
    sp20.x = sp20.x * D_8028F9C8.unk15C;
    sp20.z = sp20.z * D_8028F9C8.unk15C;
    func_80149374(&sp10, &D_802902D8.unk34, &sp20);
    sp10.y = sp10.y + 70.0f;
    if (sqrtf(sp10.x * sp10.x + sp10.z * sp10.z) < 500.0f) {
        D_8028F9C8.unk130 = 1;
        D_8028F9C8.unk134 = sp10;
    }

    if (o->ai.unk188 == 0) {
        o->actor.unkDC->unk0C = D_802996E8[0].actor.unkDC->unk0C;
        if (func_801A2944(14.0f, o) || func_801A2944(31.0f, o) ||
            func_801A2944(41.0f, o) || func_801A2944(48.0f, o) ||
            func_801A2944(58.0f, o) || func_801A2944(68.0f, o) ||
            func_801A2944(80.0f, o) || func_801A2944(90.0f, o) ||
            func_801A2944(100.0f, o)) {
            func_80178134(0x10, &o->actor.unk34, 0x64, 0x80);
        }
        o->actor.unk34 = D_802996E8[0].actor.unkD8->unk58[1].unk00;
        o->actor.unk84.y = o->actor.unk78.y = D_802996E8[0].actor.unk78.y;
        o->actor.unkDC->unk0C = 0.0f;
        o->actor.unkDC->unk4C = D_802996E8[0].actor.unkDC->unk4C;
        return;
    }

    if (o->actor.unkDC->unk02 == 15) {
        if (func_801A2944(283.0f, o) || func_801A2944(298.0f, o) ||
            func_801A2944(311.0f, o) || func_801A2944(326.0f, o)) {
            func_80178134(0x10, &o->actor.unk34, 0x64, 0x80);
        }
    }

    if (o->ai.unk188 >= 10) {
        o->actor.unkD0->unk28 = o->actor.unkD0->unk28 * 4.0f;
        func_80160228(&o->actor, 2);
        o->actor.unkD0->unk28 = o->actor.unkD0->unk28 / 4.0f;
        o->ai.unk164 = 2;
        o->ai.unk188 = o->ai.unk188 - 1;
        if (o->ai.unk188 < 31) {
            o->actor.unk84.z = 0.0f;
            o->actor.unk84.x = 0.0f;
            if (o->ai.unk188 == 30) {
                o->actor.unk58.y = 10.0f;
                o->actor.unkD8->unk58[0].unk1C = o->actor.unkD8->unk58[0].unk1C - 6.0f;
            }
            if (o->ai.unk188 == 9) {
                o->ai.unk188 = 1;
            }
            return;
        }
        if ((o->ai.unk198 & 8) ||
            ((o->actor.unk28 & 0x04000000) && D_8029F468.unk1F == 1 && D_8029F978.unk74 > 7.0f)) {
            func_80195D50(o);
            D_801EEB70 = 300;
            func_80197794(&D_802996E8[2], 0, 1);
            D_802996E8[2].ai.unk188 = 2;
            D_802996E8[2].ai.unk174 = 0;
            D_802996E8[2].ai.unk164 = 0;
        }
        return;
    }

    o->actor.unk78.x = 0.0f;
    if ((o->ai.unk198 & 8) ||
        ((o->actor.unk28 & 0x04000000) && D_8029F468.unk1F == 1 && D_8029F978.unk74 > 7.0f)) {
        if ((D_8028FBD8.unk55C & 1) || o->actor.unkDC->unk02 != 15) {
            func_80167604(0x13);
        } else {
            o->ai.unk188 = 250;
            func_80167604(0x13);
            o->actor.unk84.z = 3.141592654f;
            o->actor.unk84.x = 0.4f;
            o->actor.unk58.y = 10.0f;
            o->actor.unkD8->unk58[0].unk1C = o->actor.unkD8->unk58[0].unk1C + 6.0f;
            D_802902D8.unk58.x *= 2.0f;
            D_802902D8.unk58.z *= 2.0f;
            D_802902D8.unk70 = D_8028FBCC;
            D_802902D8.unk28 |= 0x01002000;
        }
    } else {
        if (o->ai.unk174 == 0) {
            if (o->actor.unkD8->unk188 != 0 && o->actor.unkDC->unk02 == 15 && D_8029F468.unk1E != 2) {
                if (func_80148E48(&o->actor.unk34, &D_802902D8.unk34) < 100.0f &&
                    func_80160E00(&o->actor, &D_802902D8, 1.0f)) {
                    sp10.x = D_802902D8.unk34.x - o->actor.unk34.x;
                    sp10.y = D_802902D8.unk34.y - o->actor.unk34.y;
                    sp10.z = D_802902D8.unk34.z - o->actor.unk34.z;
                    o->actor.unk84.y = func_801496C8(func_80147460(sp10.x, sp10.z));
                } else {
                    sp10.x = D_8029F978.unk34.x - o->actor.unk34.x;
                    sp10.y = D_8029F978.unk34.y - o->actor.unk34.y;
                    sp10.z = D_8029F978.unk34.z - o->actor.unk34.z;
                    dist = func_80148DB0(&D_8029F978.unk34, &o->actor.unk34);
                    if (200.0f < dist) {
                        o->actor.unk84.y = func_801496C8(func_80147460(sp10.x, sp10.z) + 4.712388981);
                    } else if (dist < 100.0f) {
                        o->actor.unk84.y = func_801496C8(func_80147460(sp10.x, sp10.z) + 1.570796327);
                    } else {
                        o->actor.unk84.y = func_801496C8(func_80147460(sp10.x, sp10.z));
                    }
                }
                sp10.z = o->actor.unkD0->unk04;
                sp10.x = 0.0f;
                func_801490AC(&sp10, &sp10, o->actor.unk78.y + 1.570796327);
                func_8014932C(&o->actor.unk58, &sp10);
            }
        } else {
            o->actor.unk58.x = o->actor.unk58.x * 0.7;
            o->actor.unk58.z = o->actor.unk58.z * 0.7;
        }

        if (o->actor.unkDC->unk02 == 7) {
            if (o->actor.unkDC->unk4C < o->actor.unkDC->unk0C + 377.0f) {
                sp10.x = o->actor.unk34.x - D_8029F978.unk34.x;
                sp10.y = o->actor.unk34.y - D_8029F978.unk34.y;
                sp10.z = o->actor.unk34.z - D_8029F978.unk34.z;
                o->actor.unk78.x = func_801496C8(func_80147460(sp10.y, sqrtf(sp10.x * sp10.x + sp10.z * sp10.z)) - 0.12);
                func_8015C350(&o->actor.unk9C, &o->actor.unk78.x);
            }
            if (358.0f <= o->actor.unkDC->unk4C) {
                if (o->actor.unkDC->unk4C <= 361.0f) {
                    o->actor.unk58.y = 0.0f;
                }
            }
            if (o->ai.unk164 == 0) {
                if (358.0f <= o->actor.unkDC->unk4C && o->actor.unkDC->unk4C < o->actor.unkDC->unk0C + 358.0f) {
                    func_801A9054(o, 0xE, 0);
                    o->ai.unk164 = 0xA;
                }
            }
        }
    }

    func_80160830(&o->actor, o->actor.unkD0->unk0C);
}

/* The frame of an enemy that rides on enemy record 0 (D_802996E8[0]) until
 * it is let go: while unk188 is 0 it sits 8 below that record's third
 * collision sphere, faces the way it faces and plays its animation frame for
 * frame.  Loose (unk188 == 1) it waits to be picked up; otherwise it circles
 * 70 out from the player, climbing, until it is 250 above him, then drops,
 * and on landing leaves a footprint and shakes the camera.
 *
 * What the ROM decided:
 *  - Record 0's sphere, heading and animation are read as members of
 *    D_802996E8[0] (0x802997C0, 0x80299764, 0x802997C4).  As members each
 *    load stays behind the store before it and the animation pointer is
 *    loaded again for the second copy (lui/lw 0x802997C4 twice, 0x8019FA64
 *    and 0x8019FA78); declared as three globals of their own the loads float
 *    to the top of the block and one is shared (385/412 aligned, four words
 *    short).
 *  - The chained `unk84.y = unk78[1] = ...` stores 0x7C first.
 *  - The landing arm ends in its own `return`; so do the two braking arms. */
void func_8019F9F4(Unk300 *o) {
    Vec3f sp18;

    if (o->ai.unk188 == 0) {
        o->actor.unk34 = D_802996E8[0].actor.unkD8->unk58[2].unk00;
        o->actor.unk34.y -= 8.0f;
        o->actor.unk84.y = o->actor.unk78.y = D_802996E8[0].actor.unk78.y;
        o->actor.unkDC->unk0C = D_802996E8[0].actor.unkDC->unk0C;
        o->actor.unkDC->unk4C = D_802996E8[0].actor.unkDC->unk4C;
        if (137.0f <= o->actor.unkDC->unk4C) {
            if (o->actor.unkDC->unk4C < D_802996E8[0].actor.unkDC->unk0C + 137.0f) {
                func_801A9054(o, 0xC, 0);
            }
        }
        return;
    }

    if (450.0f < sqrtf(o->actor.unk34.x * o->actor.unk34.x + o->actor.unk34.z * o->actor.unk34.z)) {
        func_80149604(&o->actor.unk34);
        o->actor.unk34.x = o->actor.unk34.x * 450.0f;
        o->actor.unk34.z = o->actor.unk34.z * 450.0f;
    }

    if (o->actor.unkDC->unk02 == 15) {
        if (func_801A2944(179.0f, o) != 0) {
            func_80178134(0x11, &o->actor.unk34, 0x64, 0x80);
        }
    }

    if (o->actor.unkDC->unk04 == 0xD) {
        if (D_801F19B8 != 0 && (D_801F19B8 >= 3 || func_80147000(0xA) < 7)) {
            if (D_801F19BC < 5) {
                func_801A9054(o, 0xC, 0);
            }
        } else {
            func_801A9054(o, 0xB, 0);
        }
        func_80133998(o, 0xF, 1, 1, 0.0f);
    }

    if (o->ai.unk188 == 1) {
        o->actor.unkD0->unk04 = 0.05f;
        o->actor.unkD0->unk28 = 0.05f;
        if (o->ai.unk164 != 0) {
            return;
        }
        if (o->ai.unk188 != 0) {
            if (func_80160E00(&o->actor, &D_802902D8, 0.4f) == 0) {
                return;
            }
        }
        o->ai.unk194 = 0x1E;
        o->ai.unk164 = 0x96;
        o->actor.unkDC->unk08 = 0;
        func_80133B9C(o);
        func_80133998(o, 0xC, 0, 1, 0.0f);
        func_80133998(o, 3, 0, 1, 0.0f);
        return;
    }

    o->actor.unkD0->unk04 = 1.0f;
    o->actor.unkD0->unk28 = 0.1f;
    if (o->ai.unk174 != 0) {
        if (o->actor.unk28 & 0x01000000) {
            if (o->actor.unkD8->unk00[0] != NULL) {
                func_80178134(0xD, &o->actor.unk34, 0xFF, 0x80);
                func_80133998(o, 4, 0, 0, 0.0f);
                func_801A02A0(&o->actor.unk34, 0x1E, -o->actor.unk30 / 1.1, -0.7f);
                func_801B9974(&o->actor.unk34, 5, 5000.0f, 2500.0f, 1, 3);
                o->ai.unk164 = 0x7D0;
                o->ai.unk174 = 0;
                o->ai.unk198 |= 1;
                o->actor.unk28 &= 0xFEF3FFFF;
                return;
            }
            if (o->ai.unk164 == 0) {
                o->actor.unkDC->unk08 = 0;
                func_80133998(o, 0, 0, 1, 0.0f);
                if (o->actor.unkDC->unk02 == 0) {
                    o->actor.unk58.y = o->actor.unk58.y - 2.0f;
                }
                o->actor.unk58.x = o->actor.unk58.x * 0.8;
                o->actor.unk58.z = o->actor.unk58.z * 0.8;
                return;
            }
            o->actor.unk58.x = o->actor.unk58.x * 0.8;
            o->actor.unk58.y = o->actor.unk58.y * 0.8;
            o->actor.unk58.z = o->actor.unk58.z * 0.8;
            o->actor.unk84.z = 0.0f;
            return;
        }
        sp18.x = 0.0f;
        sp18.z = 70.0f;
        func_801490AC(&sp18, &sp18, (f32)o->ai.unk174 / 15.0f);
        func_8014932C(&sp18, &D_802902D8.unk34);
        func_801936CC(o, &sp18, 0.0f, 0x2001);
        o->actor.unk58.y = o->actor.unk58.y + 0.05;
        if (D_802902D8.unk34.y + 250.0f <= o->actor.unk34.y) {
            if (100.0f < o->actor.unkCC->unk00) {
                o->ai.unk164 = 0x19;
                o->actor.unk28 |= 0x010C0000;
            }
        }
        return;
    }

    if (o->actor.unkDC->unk02 == 4) {
        o->actor.unk58.x = o->actor.unk58.y = o->actor.unk58.z = 0.0f;
    } else if (o->actor.unkDC->unk02 == 0xA) {
        o->actor.unk58.y = o->actor.unk58.y * 0.7;
    }
    if (o->actor.unkDC->unk04 == 5) {
        func_80133998(o, 0xA, 0, 0, 0.0f);
        func_80133998(o, 0xF, 1, 1, 0.0f);
        o->actor.unk58.y = 12.0f;
    }
    if (o->actor.unkDC->unk04 == 0xB) {
        o->ai.unk164 = 0;
    }
    if (o->ai.unk164 != 0) {
        return;
    }
    o->ai.unk174 = 1;
    o->ai.unk198 &= ~1;
}

void func_801743A8(s32 arg0, s32 arg1);

/* The frame of a shock-wave particle: once it has more than 20 frames behind
 * it, whoever stands on the ground inside its ring (between 7.5 and 10 times
 * its size out for the player, 7 and 10 for the ball) is thrown outwards and
 * up.  The player only when he can be (not riding, no cutscene).
 *
 * The distance is in $f22 across the calls, a variable.  The ball's 6.0f is
 * one load for the push and the lift (0x801A025C); the player's push is 8
 * over the distance, so his 6.0f has an entry of its own. */
void func_801A0064(Ptcl *p) {
    Vec3f sp10;
    f32 d;

    if (p->unk2F > 0x14) {
        if (D_802902D8.unkD8->unk188 != 0 && !(D_8028FBD8.unk55C & 1) && D_80290188[21] == 0 && D_8028FBD8.unk1E == 0) {
            func_80149428(&sp10, &D_802902D8.unk34, &p->unk14);
            d = sqrtf(sp10.x * sp10.x + sp10.z * sp10.z);
            if (d < p->unk38 * 10.0f && p->unk38 * 7.5 < d) {
                func_801743A8(2, 1);
                func_80148D50(&D_802902D8.unk58, &sp10, 8.0f / d);
                D_802902D8.unk28 |= 0x2000;
                D_802902D8.unk58.y = 6.0f;
            }
        }
        if (D_8029F978.unkD8->unk188 != 0) {
            func_80149428(&sp10, &D_8029F978.unk34, &p->unk14);
            d = sqrtf(sp10.x * sp10.x + sp10.z * sp10.z);
            if (d < p->unk38 * 10.0f && p->unk38 * 7.0f < d) {
                func_80148D50(&D_8029F978.unk58, &sp10, 6.0f / d);
                D_8029F978.unk58.y = 6.0f;
            }
        }
    }
}

extern s32 D_80297910;
s32 func_801A6844(Ptcl *p, Vec3f *pos, Vec3f *vel, f32 arg3, f32 arg4, s32 arg5, s32 arg6, s16 arg7);
void func_801A69F8(Ptcl *p);

/* Leaves a footprint particle at `pos`: n frames long, raised by `a`, of size
 * `b`.  On level 13 it is kept at least 0.5 up.
 *
 * What the ROM decided:
 *  - The level is the member D_801E7530[0].unk01: its load stays behind the
 *    store of unk14.y (swc1 0x18 / lui / lb at 0x801A0350), which leaves the
 *    `li 0x96` for the branch's slot and the unk2F store to be annulled into
 *    the bc1fl.  A bare `s8` global floats above the store (99/105 aligned).
 *  - unk8A is a u8 and the quotient a float: the compare against
 *    2147483648.0f and the `or 0x80000000` are cc1's float -> unsigned
 *    conversion, not source.
 *  - n / 2 is a signed divide (srl 31 / addu / sra 1).
 *  - func_801A6844 returns a value (beqz $v0 at 0x801A0340);
 *    src/code_801B4010.c declares it void and ignores it.
 *  - D_801ED3E0 is a Quat (an axis and an angle) of which the axis is copied
 *    as an aggregate, three words (0x801A03F4); src/code_801B4010.c's
 *    func_801B614C takes the same three through its `Quat *` the same way. */
void func_801A02A0(Vec3f *pos, s32 n, f32 a, f32 b) {
    Ptcl *p;

    p = func_8013FCDC(sizeof(Ptcl), 1, "Footprnt");
    if (func_801A6844(p, pos, NULL, n / 2 + 1, n, D_80297910, 6, 0x800) != 0) {
        p->unk14.y = p->unk14.y + a;
        if (D_801E7530[0].unk01 == 0xD) {
            if (p->unk14.y < 0.5) {
                p->unk14.y = 0.5f;
            }
        }
        p->unk2F = 0x96;
        p->unk38 = 0.0f;
        p->unk30 = 0;
        p->unk8A = p->unk2F / (f32)n;
        p->unk20 = *(Vec3f *)&D_801ED3E0;
        p->unk34 = b;
        func_801A69F8(p);
    }
}

/* A moving object of the level (the shared Plat, which func_8017DBA0 finds by
 * id): two of its sub-blocks, as far as func_801A0444 and func_801A44F8 touch
 * them (src/code_80179810.c has both whole). */
typedef struct PlatSpin {
    /* 0x00 */ u8    pad00[0x38];
    /* 0x38 */ Vec3f unk38;
    /* 0x44 */ u8    pad44[0x28];
    /* 0x6C */ f32   unk6C;    /* its damping; func_801A44F8 sets 1.0f (swc1 at 0x801A51F4) */
} PlatSpin;

typedef struct PlatPath {
    /* 0x00 */ u8    pad00[0x50];
    /* 0x50 */ s16   unk50;    /* its countdown; func_801A44F8: lh at 0x801A4EF4, sh at 0x801A4EC4 */
} PlatPath;

Plat *func_8017DBA0(s32 id);
/* Assembly in src/code_80165340.c; guesses from the calls here. */
void func_80173CE8(s32 arg0);
void func_80174058(s32 arg0);
void func_80165140(Vec3f *arg0);
extern s16 D_801E7460;
extern f32 D_801F01C4;
extern s32 D_801F01C8;
extern s32 D_801F01CC;

/* Zeroes a vector through its address, as the header's vector macros do
 * theirs; this one is this file's.  Required at 0x801A0EDC: see
 * func_801A0444. */
#define VZERO(v) { (v)->x = (v)->y = (v)->z = 0.0f; }

/* The frame of the boss that carries three moving objects of the level: its
 * hands (objects 1 and 2, kept at its second and third spheres, offset
 * sideways by its scale) and a third (object 3).  It scales with its size as
 * func_801A1558's does (type 38's scale).  When the player has carried the
 * ball onto object 2 the fight ends: everything is stopped and the ball is
 * drawn to object 3, then the level's ending starts.  Otherwise it circles,
 * slams its hands (animations 11/12, `landed` when a hand meets its rest
 * height) and chases.  Anyone standing under a descending hand is squashed
 * (func_80174058, func_801B0DDC).
 *
 * What the ROM decided:
 *  - func_8017DBA0 is called again for every member it is asked for: three
 *    calls for one chained zeroing of a velocity (0x801A057C..0x801A05B0),
 *    two for one comparison.  Only the three long blocks keep the result
 *    (`pl`, $s3).
 *  - VZERO(&D_802902D8.unk58) in the squash loop: the three stores are
 *    absolute (0x801A0EDC) while the flags beside them go through a hoisted
 *    register.  Written as members (x = y = z = 0.0f on the object) the
 *    velocity's address is formed off the flags' register and the stores go
 *    through it: 1091 words, 1074/1093 aligned.  This is the one site in the
 *    object where an address-taking macro is required.
 *  - VSUB / VADD / VEC_LEN, the header's, at the other eleven vector sites:
 *    written out as members all of them are byte-identical (CHOICE).
 *  - `landed = 1` is written behind func_801B9974: the call's fifth argument
 *    is its own `li $v0,1` (0x801A0A3C).  Ahead of the call the argument is
 *    the variable's register.
 *  - The player's height is MAX(5.0f, y) and the hand's blend
 *    MAX(sp18.y, clip * t): sp18.y, just set to 0.0f, is what the ROM loads
 *    for the bound (lwc1 $f6,0x1C($sp) at 0x801A118C) and $f6 then serves
 *    the 0.0f of the next test and of func_801936CC's argument.
 *  - The camera's target is chosen by an if / else with a call in each arm,
 *    `count == 0` first: beqz with `addu $a0,$s0` in a plain slot
 *    (0x801A1014).  With the arms the other way round the slot is annulled
 *    (1092/1093); as a conditional expression the node pointer is loaded
 *    into $v0 (1090).
 *  - sp18's three stores at 0x801A116C are x, y, z in the source, then `t`.
 *  - D_801E7530[0].unk58 takes object 3 (see the member in structs.h). */
void func_801A0444(Unk300 *o) {
    Vec3f sp18;
    Plat *pl;
    s32 i;
    s32 j;
    s32 landed;
    f32 d;
    f32 t;

    landed = 0;
    if (D_802004E0 == 0) {
        D_801F01CC = 0;
    }
    if (D_801F01CC != 0 || (D_8029F978.unk2C == &D_802902D8 && func_8017DBA0(2)->act.unk34.y < func_8017DBA0(2)->unk08.y + 10.0f)) {
        pl = func_8017DBA0(3);
        VSUB(&sp18, &pl->act.unk34, &D_8029F978.unk34);
        d = VEC_LEN(&sp18);
        if (D_801F01CC != 0) {
            func_8017DBA0(1)->act.unk58.x = func_8017DBA0(1)->act.unk58.y = func_8017DBA0(1)->act.unk58.z = 0.0f;
            func_8017DBA0(2)->act.unk58.x = func_8017DBA0(2)->act.unk58.y = func_8017DBA0(2)->act.unk58.z = 0.0f;
            func_8017DBA0(3)->act.unk58.x = func_8017DBA0(3)->act.unk58.y = func_8017DBA0(3)->act.unk58.z = 0.0f;
            o->actor.unk58.x = o->actor.unk58.y = o->actor.unk58.z = 0.0f;
            func_80149568(&sp18);
            if (d < 5.0f || D_801E7460 != 0) {
                if (D_801E7460 == 0) {
                    D_801E7460 = 10000;
                    func_80178134((s16)(func_80147000(4) + 0x10D), &D_802902D8.unk34, 0x64, 0x80);
                    D_801E7530[0].unk58 = pl;
                    func_80173CE8(10000);
                    D_8028FBD8.unk00 = 10000;
                    func_80167604(0x2B);
                    D_802902D8.unk84.y = func_801496C8(D_8028F8E0.unk78.y + 3.141592654);
                    D_801E7530[0].unk11 = 2;
                    D_8029F978.unk28 &= ~0x18;
                }
            } else {
                func_80148D0C(&D_8029F978.unk34, &sp18, 5.0f);
            }
            return;
        }
        if (d < 50.0f) {
            D_801F01CC = 1;
            o->ai.unk164 = o->ai.unk194 = 0x7530;
            o->ai.unk188 = 1000;
            o->actor.unkDC->unk0C = 0.0f;
            func_8017DBA0(1)->act.unk58.x = func_8017DBA0(1)->act.unk58.y = func_8017DBA0(1)->act.unk58.z = 0.0f;
            func_8017DBA0(2)->act.unk58.x = func_8017DBA0(2)->act.unk58.y = func_8017DBA0(2)->act.unk58.z = 0.0f;
            func_8017DBA0(3)->act.unk58.x = func_8017DBA0(3)->act.unk58.y = func_8017DBA0(3)->act.unk58.z = 0.0f;
            o->actor.unk58.x = o->actor.unk58.y = o->actor.unk58.z = 0.0f;
            func_80173CE8(900);
            D_8028FBD8.unk00 = 900;
        }
    }

    o->unk2C8[0].unk04 = MAX(70.0, o->actor.unkBC.x * 100.0 / D_801EFDE4[38].scale);
    o->unk2C8[0].unk10 = (D_801EFDE4[38].scale - o->actor.unkBC.x) * 200.0 + 128.0;

    pl = func_8017DBA0(1);
    VSUB(&sp18, &o->actor.unkD8->unk58[1].unk00, &o->actor.unk34);
    func_801490AC(&sp18, &sp18, -o->actor.unk78.y);
    sp18.x += o->actor.unkBC.x * 170.0f / D_801EFDE4[38].scale;
    sp18.z += o->actor.unkBC.x * -50.0f / D_801EFDE4[38].scale;
    func_801490AC(&sp18, &sp18, o->actor.unk78.y);
    VADD(&pl->act.unk34, &o->actor.unk34, &sp18);
    pl->unk2C->unk38 = o->actor.unk78;
    VSUB(&pl->act.unk58, &pl->act.unk34, &pl->act.unk40);
    if (D_802004E0 > 10 && o->actor.unkDC->unk0C != 0.0f) {
        if (pl->act.unk34.y - pl->unk08.y <= 0.0f && 0.0f < pl->act.unk40.y - pl->unk08.y) {
            func_80178134(0x62, &pl->act.unk34, 0xFF, 0x80);
            func_801B9974(&pl->act.unk34, 0xA, 1000.0f, 500.0f, 1, 0xE);
            landed = 1;
        } else if (0.0f <= pl->act.unk34.y - pl->unk08.y && pl->act.unk40.y - pl->unk08.y < 0.0f) {
            func_80178134(0x79, &pl->act.unk34, 0xFF, 0x3C);
        }
    }
    pl->act.unkBC = o->actor.unkBC;

    pl = func_8017DBA0(2);
    VSUB(&sp18, &o->actor.unkD8->unk58[2].unk00, &o->actor.unk34);
    func_801490AC(&sp18, &sp18, -o->actor.unk78.y);
    sp18.x -= o->actor.unkBC.x * 170.0f / D_801EFDE4[38].scale;
    sp18.z -= o->actor.unkBC.x * -50.0f / D_801EFDE4[38].scale;
    func_801490AC(&sp18, &sp18, o->actor.unk78.y);
    VADD(&pl->act.unk34, &o->actor.unk34, &sp18);
    pl->unk2C->unk38 = o->actor.unk78;
    VSUB(&pl->act.unk58, &pl->act.unk34, &pl->act.unk40);
    if (D_802004E0 > 10 && o->actor.unkDC->unk0C != 0.0f) {
        if (pl->act.unk34.y - pl->unk08.y <= 0.0f && 0.0f < pl->act.unk40.y - pl->unk08.y) {
            func_80178134(0x62, &pl->act.unk34, 0xFF, 0x80);
            func_801B9974(&pl->act.unk34, 0xA, 1000.0f, 500.0f, 1, 0xE);
            landed = 1;
        } else if (0.0f <= pl->act.unk34.y - pl->unk08.y && pl->act.unk40.y - pl->unk08.y < 0.0f) {
            func_80178134(0x79, &pl->act.unk34, 0xFF, 0x3C);
        }
    }
    pl->act.unkBC = o->actor.unkBC;

    if (D_802004E0 == 0) {
        o->actor.unkD8->unk58[0].unk18 = o->actor.unkD8->unk58[0].unk1C = o->actor.unkD0->unk48 / 20.0f;
        D_801F01CC = 0;
        D_801F01C8 = 0;
        D_8028F8E0.unk28 = 0;
        D_8028F8E0.unkD8->unk00[0] = NULL;
        o->ai.unk18C = 3.0f;
        o->ai.unk188 = 0;
    }
    o->actor.unkBC.y = o->actor.unkBC.z = o->actor.unkBC.x = o->actor.unkD8->unk58[0].unk18 / o->actor.unkD0->unk48 * D_801EFDE4[38].scale;
    o->actor.unkCC->unk08 = o->actor.unkD8->unk58[0].unk18 * 0.8;
    o->actor.unkD0->unk04 = o->actor.unkBC.x * 3.4 / D_801EFDE4[38].scale;
    o->actor.unkD0->unk0C = o->actor.unkBC.x * 3.4 / D_801EFDE4[38].scale;
    o->actor.unk34.y = o->actor.unkBC.x * 250.0f / D_801EFDE4[38].scale;
    o->actor.unk58.y = 0.0f;
    o->actor.unkD4->unk08 = 0;

    if (D_802902D8.unkD8->unk188 != 0 && D_802902D8.unkD8->unk180 != NULL && D_802902D8.unkD8->unk180->act.unk58.y < 0.0f) {
        for (i = 0; i < 4; i++) {
            if (D_802902D8.unkD8->unk00[i] != NULL && D_802902D8.unkD8->unk00[i]->unk00.y < 0.0f) {
                func_80174058(3);
                D_802902D8.unk28 &= ~0x11;
                for (j = 0; j < 4; j++) {
                    D_802902D8.unkD8->unk00[j] = NULL;
                }
                VZERO(&D_802902D8.unk58);
            }
        }
    }
    if (D_8028FBD8.unk1E != 0) {
        D_802902D8.unk34.y = MAX(5.0f, D_802902D8.unk34.y);
        D_802902D8.unk58.x = D_802902D8.unk58.y = D_802902D8.unk58.z = 0.0f;
        D_802902D8.unk28 &= ~0x11;
    }
    if (D_8029F978.unkD8->unk188 != 0 && D_8029F978.unkD8->unk180 != NULL && D_8029F978.unkD8->unk180->act.unk58.y < 0.0f) {
        for (i = 0; i < 4; i++) {
            if (D_8029F978.unkD8->unk00[i] != NULL && D_8029F978.unkD8->unk00[i]->unk00.y < 0.0f) {
                func_801B0DDC();
            }
        }
    }

    if (200.0f < func_80148DB0(&o->actor.unk34, &D_802902D8.unk34)) {
        if (D_8029F210.count == 0) {
            func_80165140(&o->actor.unk34);
        } else {
            func_80165140(&D_8029F210.sentinel.unk00->actor.unk34);
        }
        D_801EEB70 = 20;
    } else {
        D_801EEB70 = 0;
    }

    pl = func_8017DBA0(3);
    VSUB(&sp18, &o->actor.unkD8->unk58[2].unk00, &o->actor.unk34);
    func_801490AC(&sp18, &sp18, -o->actor.unk78.y);
    pl->act.unk26 = 0;
    sp18.x -= 310.0f;
    sp18.y -= 180.0f;
    func_801490AC(&sp18, &sp18, o->actor.unk78.y);
    VADD(&pl->act.unk34, &o->actor.unk34, &sp18);

    if (o->ai.unk170 == 0) {
        if (o->actor.unkDC->unk04 == 0) {
            sp18.x = 2000.0f;
            sp18.y = 0.0f;
            sp18.z = 2600.0f;
            t = (f32)(100 - D_802004E0) / 25.0;
            o->actor.unkDC->unk0C = MAX(sp18.y, o->actor.unkDC->unk48[15].unk04 * t);
            o->actor.unkD0->unk04 *= t;
            o->actor.unkD0->unk0C *= t;
            if (0.0f < o->actor.unkD0->unk04) {
                func_801936CC(o, &sp18, 0.0f, 2);
            }
        }
        if (o->ai.unk170 == 0) {
            return;
        }
    }

    if (o->ai.unk188 == 0) {
        o->actor.unkDC->unk0C = o->actor.unkDC->unk48[15].unk04;
        o->actor.unk28 &= ~8;
        if (D_802004E0 % 800 == 550) {
            o->actor.unkDC->unk08 = 0;
            func_80133998(o, 10, 0, 1, 0.0f);
        }
        sp18.x = 0.0f;
        sp18.y = 0.0f;
        sp18.z = D_801F01C4;
        func_801490AC(&sp18, &sp18, o->ai.unk18C * o->actor.unkD0->unk0C / D_801F01C4);
        sp18.z += 1600.0f;
        o->ai.unk18C += 1.0f;
        if (o->actor.unkDC->unk02 == 15) {
            func_801936CC(o, &sp18, 0.0f, 1);
        }
        if (func_801A2944(43.0f, o)) {
            func_80178134(0x77, &o->actor.unk34, 0xFF, 0);
        }
        if (o->actor.unkDC->unk04 == 0xB) {
            func_80133998(o, 0xB, 0, 0, 0.0f);
            func_801A9054(o, 0xF, 0);
            o->ai.unk17C = o->actor.unk34;
            func_80178134(0x77, &o->actor.unk34, 0xFF, 0);
        } else if (o->actor.unkDC->unk04 == 0xC) {
            o->ai.unk188 = 0x4B;
            func_80133998(o, 0xF, 1, 0, 0.0f);
            o->actor.unkDC->unk0C = -o->actor.unkDC->unk0C * 2.0f;
        }
    } else if (o->ai.unk188 > 0) {
        if (D_801F01C8 != 0) {
            if (landed) {
                o->actor.unkDC->unk0C = 0.0f;
            }
            if (o->actor.unkDC->unk0C == 0.0f) {
                o->ai.unk188--;
                if (o->ai.unk188 == 0) {
                    D_801F01C8 = 0;
                    o->actor.unkDC->unk0C = o->actor.unkDC->unk48[15].unk04;
                    o->ai.unk188 = -1;
                }
                return;
            }
        }
        sp18.x = 0.0f;
        sp18.y = 0.0f;
        sp18.z = -D_801F01C4;
        func_801490AC(&sp18, &sp18, o->actor.unk78.y);
        VADD(&sp18, &sp18, &o->actor.unk34);
        func_801936CC(o, &sp18, 0.0f, 0x1002);
        o->actor.unk58.x += o->actor.unk58.x;
        o->actor.unk58.y += o->actor.unk58.y;
        o->actor.unk58.z += o->actor.unk58.z;
        o->ai.unk188--;
        if (o->ai.unk188 == 0) {
            D_801F01C8 = 1;
            o->ai.unk188 = 180;
        }
    } else {
        if (func_801936CC(o, &o->ai.unk17C, 10.0f, 1)) {
            o->ai.unk188 = 0;
        }
    }
}

extern f32 D_801F01D0;
extern f32 D_801F01D4;
extern f32 D_801F01D8;
extern f32 D_801F01DC;
extern f32 D_801F01E0;
extern f32 D_801F01E4;
extern f32 D_801F01E8;

/* The frame of a boss that shrinks when it is hurt.  Its size (the last
 * sphere's radius) eases towards its target a step of at most 1 a frame and
 * drives its scale, its shadow and its height off the ground.  Then by
 * animation: 10 stops and braces; 5 sits buried until the ball hits it hard
 * enough (then it winds up, unk18C counting); 11 is the jump out and the
 * landing; 12 turns on the player and charges; 6 is the stunned state, in
 * which a hit costs a hit point and a quarter of its size and throws the
 * player off; 7 walks back to its hole; 9 chases the player until he is past
 * it or far enough away.
 *
 * What the ROM decided:
 *  - The scale is D_801EFDE4[40].scale (see NmeType).
 *  - The easing step is MIN(MAX(-1.0f, d / 4.0f), 1.0f) added in one
 *    statement: three comparisons, the lower bound tested again in the arm
 *    where the upper one holds (0x801A15B0, 0x801A15C8, 0x801A15D8).
 *  - The two flag clears at 0x801A1768 and the two sets at 0x801A1C04 are two
 *    statements each (two `and`s, two `or`s with their own masks).
 *  - Three chained zeroings of the velocity (stores 0x60, 0x5C, 0x58).
 *  - The heading of the charge is stored ahead of func_80148D50, in its
 *    delay slot; the angle is a variable ($f20 across three calls).
 *  - The animation is read again at each test of the second chain; a local
 *    holding it is byte-identical.  The registers that keep 1, 6 and 9
 *    across calls ($s3, $s2, $s0) are cse's: a value just compared equal to
 *    a constant stands in for it later (sw $s3,0x26C at 0x801A1E90).
 *  - sp18.y is not written before func_80148DB0 (a distance in x and z)
 *    reads the vector in the last arm; the ROM stores 0x18 and 0x20 only. */
void func_801A1558(Unk300 *o) {
    Vec3f sp18;
    f32 d;

    if (o->actor.unkD8->unk58[7].unk1C != o->actor.unkD8->unk58[7].unk18) {
        o->actor.unkD8->unk58[7].unk18 = o->actor.unkD8->unk58[7].unk18 + MIN(MAX(-1.0f, (o->actor.unkD8->unk58[7].unk1C - o->actor.unkD8->unk58[7].unk18) / 4.0f), 1.0f);
    }
    if (D_802004E0 == 1) {
        o->actor.unkD8->unk58[7].unk18 = o->actor.unkD8->unk58[7].unk1C = o->actor.unkD0->unk48 / 2.0f;
    }
    o->ai.unk17C.y = (D_801EFDE4[40].scale - o->actor.unkBC.y) * 35.0f / 0.04;
    o->actor.unkBC.y = o->actor.unkBC.z = o->actor.unkBC.x = o->actor.unkD8->unk58[7].unk18 / o->actor.unkD0->unk48 * D_801EFDE4[40].scale;
    o->actor.unkCC->unk08 = o->actor.unkD8->unk58[7].unk18 * 0.8;
    o->actor.unkD8->unk58[1].unk1C = o->actor.unkD8->unk58[7].unk1C * 20.0f / o->actor.unkD0->unk48;
    if (o->actor.unkD4->unk30 != 0) {
        o->actor.unkD4->unk30 = o->actor.unkD4->unk30 - 1;
    }
    if (D_802004E0 % 50 == 0) {
        if (func_80147000(20) < 5) {
            func_80178134((s16)(func_80147000(2) + 0x73), &o->actor.unk34, 0x64, 0x80);
        }
    }
    o->actor.unk28 &= ~0x1000000;
    o->actor.unk28 &= ~0x180000;
    if (o->actor.unkDC->unk02 == 8) {
        if (func_801A2944(172.0f, o)) {
            func_80178134(0x52, &o->actor.unk34, 0x96, 0x80);
        }
    }

    if (o->actor.unkDC->unk02 == 10) {
        o->actor.unk58.x = o->actor.unk58.y = o->actor.unk58.z = 0.0f;
        func_8016049C(&o->actor, 2.0f, 20.0f);
    } else if (o->actor.unkDC->unk02 == 5) {
        o->actor.unk34.y = (D_801EFDE4[40].scale - o->actor.unkBC.y) * 35.0f / 0.04;
        if (func_801A2944(67.0f, o) || func_801A2944(79.0f, o)) {
            func_80178134(0x50, &o->actor.unk34, 0x32, 0x80);
        }
        o->actor.unk58.y = 0.0f;
        o->actor.unk28 &= ~0x11;
        o->actor.unkD8->unk188 = 0;
        o->actor.unkD8->unk00[0] = NULL;
        if (o->ai.unk18C == 0.0f && (o->actor.unk28 & 0x4000000)) {
            if (D_801F01E0 < sqrtf(D_8029F978.unk58.x * D_8029F978.unk58.x + D_8029F978.unk58.y * D_8029F978.unk58.y + D_8029F978.unk58.z * D_8029F978.unk58.z)) {
                if (D_8029F978.unk2C == NULL || D_8028FBD8.unk23 != 0) {
                    func_80178134(0x75, &o->actor.unk34, 0x64, 0x80);
                    o->ai.unk164 = -300;
                    o->actor.unkDC->unk08 = 0;
                    o->ai.unk18C = D_801F01DC;
                    func_80133998(o, 0xB, 0, 0, 0.0f);
                    o->actor.unkDC->unk0C = 0.0f;
                    o->actor.unkDC->unk4C = 103.0f;
                }
            }
        }
    } else if (o->actor.unkDC->unk02 == 0xB) {
        if (o->ai.unk18C <= 15.0f) {
            o->actor.unk28 |= 0x1000000;
            if (o->ai.unk18C == 15.0f) {
                o->actor.unk58.y = D_801F01E4;
                o->actor.unk58.z = D_801F01E8;
                o->actor.unkDC->unk4C = 113.2f;
                o->ai.unk18C = 1.0f;
                o->actor.unk28 |= 1;
                o->actor.unkD8->unk58[0].unk1C = o->actor.unkD8->unk58[7].unk1C * 25.0f / o->actor.unkD0->unk48;
            }
            if (o->actor.unk58.y < 0.0f) {
                o->actor.unk28 |= 0x10;
            }
            if (func_801A2944(116.0f, o)) {
                func_80178134(0x52, &o->actor.unk34, 0xFF, 0x80);
                func_801B9974(&o->actor.unk34, 0xA, 2000.0f, 1000.0f, 1, 2);
                func_801B7984(&o->actor.unk34, -25.0f);
            }
            if (o->actor.unkD8->unk188 != 0 && (o->actor.unk28 & 0x10)) {
                o->actor.unkDC->unk0C = o->actor.unkDC->unk48[11].unk04;
                func_80133998(o, 6, 1, 1, 0.0f);
                o->ai.unk18C = 0.0f;
            }
        } else {
            d = MIN(o->ai.unk18C / D_801F01D8, D_801F01D4);
            o->ai.unk18C = o->ai.unk18C - 1.0f;
            o->actor.unkDC->unk4C += d;
            if (106.0f < o->actor.unkDC->unk4C) {
                func_80178134(0x50, &o->actor.unk34, 0x32, 0x80);
                o->actor.unkDC->unk4C -= 3.0f;
            }
        }
    } else {
        o->actor.unk28 |= 0x11;
        if (o->actor.unkDC->unk02 == 1) {
            o->actor.unkD8->unk58[0].unk1C = o->actor.unkD8->unk58[7].unk1C * 32.0f / o->actor.unkD0->unk48;
        } else if (o->actor.unkDC->unk02 == 0xC) {
            o->actor.unk28 |= 0x1000000;
            o->actor.unk28 |= 0x180000;
            func_80149428(&sp18, &D_802902D8.unk34, &o->actor.unkD8->unk58[1].unk00);
            d = func_801496C8(func_80147460(sp18.x, sp18.z));
            if (func_8014944C(o->actor.unk78.y, d) < 1.570796327) {
                func_80149604(&sp18);
                o->actor.unk84.y = d;
                func_80148D50(&o->actor.unk58, &sp18, 2.0f);
                func_80149568(&o->actor.unk58);
                o->actor.unk58.x = o->actor.unk58.x * (o->actor.unk74 + o->actor.unkD0->unk04 * 1.1);
                o->actor.unk58.y = o->actor.unk58.y * (o->actor.unk74 + o->actor.unkD0->unk04 * 1.1);
                o->actor.unk58.z = o->actor.unk58.z * (o->actor.unk74 + o->actor.unkD0->unk04 * 1.1);
            } else {
                func_8016049C(&o->actor, o->actor.unkD0->unk04, 30.0f);
            }
            if (185.0f <= o->actor.unkDC->unk4C && o->actor.unkDC->unk4C < o->actor.unkDC->unk0C + 185.0f) {
                func_80178134(0x52, &o->actor.unk34, 0xFF, 0x80);
                func_801B9974(&o->actor.unk34, 0xA, 2000.0f, 1000.0f, 1, 2);
                func_801B7984(&o->actor.unk34, -25.0f);
            }
        } else if (o->actor.unkDC->unk02 == 6) {
            o->ai.unk188 = o->ai.unk188 + 1;
            if (o->ai.unk188 == 0x50) {
                o->ai.unk188 = 0;
                func_80133B9C(o);
                o->ai.unk16C = o->ai.normal;
                func_80197794(o, 1, 1);
                func_801A28AC();
            }
            if (o->ai.unk198 & 8) {
                func_80178134(0x75, &o->actor.unk34, 0x64, 0x80);
                o->actor.unkD4->unk00--;
                o->actor.unkD8->unk58[7].unk1C -= o->actor.unkD0->unk48 / 4.0f;
                o->actor.unkD4->unk30 = 0x14;
                if ((s8)o->actor.unkD4->unk00 == 0) {
                    func_80195D50(o);
                    o->ai.unk188 = 1;
                } else {
                    o->ai.unk188 = 0;
                    o->ai.unk16C = o->ai.normal;
                    func_80133998(o, 4, 0, 0, 0.0f);
                    func_80197794(o, 1, 1);
                    D_802902D8.unk58.y = 7.0f;
                    D_802902D8.unk58.z = 6.0f;
                    D_802902D8.unk28 |= 0x1002000;
                    D_802902D8.unk70 = D_8028FBCC;
                    func_801A28AC();
                }
            }
        } else if (o->actor.unkDC->unk02 == 7) {
            o->actor.unk28 &= ~0x10;
            o->actor.unkD8->unk188 = 0;
            o->actor.unkD8->unk00[0] = NULL;
            o->actor.unk84.y = 0.0f;
            sp18.x = o->ai.unk17C.x - o->actor.unk34.x;
            sp18.y = o->ai.unk17C.y - o->actor.unk34.y;
            sp18.z = o->ai.unk17C.z - o->actor.unk34.z;
            d = sqrtf(sp18.x * sp18.x + sp18.y * sp18.y + sp18.z * sp18.z);
            D_801F01D0 = (D_801EFDE4[40].scale - o->actor.unkBC.x) * 30.0f + 4.0f;
            if (d <= D_801F01D0) {
                o->actor.unk58.x = o->actor.unk58.y = o->actor.unk58.z = 0.0f;
                o->actor.unk34 = o->ai.unk17C;
                if (o->actor.unkDC->unk04 != 0) {
                    o->ai.unk196 = 1;
                }
            } else {
                o->actor.unk58.x = o->actor.unk58.y = o->actor.unk58.z = 0.0f;
                func_80148D0C(&o->actor.unk34, &sp18, D_801F01D0 / d);
            }
        } else if (o->actor.unkDC->unk02 == 9) {
            if (func_801A2944(32.0f, o)) {
                func_80178134(0x52, &o->actor.unk34, 0x32, 0x80);
            }
            o->actor.unk28 |= 0x1000000;
            if (o->ai.instr.unk00 != 9) {
                func_801936CC(o, &D_802902D8.unk34, 0.0f, 1);
            }
            sp18.x = 0.0f;
            sp18.z = 140.0f;
            if (D_802902D8.unk34.z < o->ai.unk17C.z - 10.0f ||
                (o->ai.unk178 > 30 && -100.0f < o->actor.unk34.z && o->ai.unk170 != 6 && 180.0f < func_80148DB0(&sp18, &o->actor.unk34))) {
                o->actor.unkDC->unk08 = 0;
                func_80133B9C(o);
                func_80133998(o, 0xD, 0, 1, 0.0f);
                func_80133998(o, 0xF, 1, 1, 0.0f);
                func_80197794(o, 6, 1);
            }
        }
    }
}

/* The frame of one of a pair of enemies (records 1 and 2 of D_802996E8; the
 * other of the pair is record 3 - unkD4->unk02).  Whichever of them the ball
 * (D_8029F978.unk2C) is with runs its normal program from step 1 and hands
 * over after a while; the other chases the ball (func_801936CC), and when its
 * animation 10 ends it sends its partner off on step 4.  Flag 8 of unk198
 * knocks the holder down (the ball is thrown, func_80160B6C) or stuns the
 * other; animation 6 is the stunned state with stars over the head
 * (func_801971A8) and a countdown in unk18C.
 *
 * What the ROM decided:
 *  - &D_802996E8[i].ai.normal at 0x801A23BC is (D_802996E8 + i*0x300) +
 *    0x130, which is what decided NmeAi's nesting (see the type): 443/445
 *    with the table a direct member of the record.
 *  - The partner's index is assigned in two statements in all three blocks:
 *    the byte is loaded into the variable's own register ($v1) and then
 *    subtracted from 3 (lb $v1 / li $v0,3 / subu $v1,$v0,$v1).  Written
 *    `i = 3 - o->actor.unkD4->unk02` the 3 takes $v1 and the byte $v0
 *    (429/445 aligned, one word short).
 *  - The partner is D_802996E8[i] at every use; the record's address goes
 *    into a register only for the comparison and the calls.
 *  - 0x801A2648 passes the ball as `&D_8029F978`, formed from the member
 *    address cse already holds (addiu $a1,$s2,-0x2C). */
void func_801A21B8(Unk300 *o) {
    Vec3f sp18;

    if (D_802004E0 == 1) {
        o->ai.unk1D0[2] = 10000;
        o->ai.unk188 = o->actor.unkD4->unk02;
    }
    if (o->ai.unk1D0[2] != 0) {
        return;
    }
    if (D_802004E0 < 500) {
        if (o->ai.instr.unk00 == 9) {
            o->ai.unk196 = 1;
        }
    }
    if (D_802004E0 % 50 == 0) {
        if (func_80147000(20) < 5) {
            func_80178134((s16)(func_80147000(2) + 0x4E), &o->actor.unk34, 0x64, 0x80);
        }
    }
    if (o->ai.unk174 != 0 && o->ai.instr.unk00 == 7 && o->ai.unk196 == -1 && o->actor.unkDC->unk08 != 0) {
        o->actor.unkDC->unk08 = 0;
        if (o->actor.unkDC->unk44 == 0) {
            func_80133998(o, 9, 1, 1, 0.0f);
        }
    }
    if (o->ai.unk164 < 2) {
        if (func_8015C4C8()) {
            o->ai.unk164 = 2;
        }
    }
    if (o->actor.unkDC->unk02 == 10) {
        if (D_8029F978.unk2C != &o->actor) {
            if ((o->actor.unkDC->unk0C + 75.0f) >= o->actor.unkDC->unk4C) {
                s32 i = o->actor.unkD4->unk02;
                i = 3 - i;
                D_802996E8[i].ai.unk188 = 1;
                D_802996E8[i].ai.unk164 = 0x46;
                if (&D_802996E8[i].actor == D_8029F978.unk2C) {
                    D_802996E8[i].ai.unk16C = D_802996E8[i].ai.normal;
                    func_80197794(&D_802996E8[i], 4, 1);
                }
                func_80194D30(o, &D_801ED3C4, 2, 0x20080);
            }
        }
        func_8016049C(&o->actor, o->actor.unkD0->unk04, o->actor.unkD0->unk0C);
        o->actor.unkD8->unk58[1].unk1C = 0.0f;
    } else {
        o->actor.unkD8->unk58[1].unk1C = 15.0f;
    }
    if (D_8029F978.unk2C == &o->actor) {
        if (o->ai.unk164 == 0x10) {
            o->ai.unk16C = o->ai.normal;
            func_80197794(o, 1, 1);
        } else {
            if ((f32)o->ai.unk178 >= D_801F01EC) {
                if (func_80147000(5) == 0) {
                    o->actor.unkDC->unk08 = 0;
                    func_80133B9C(o);
                    o->ai.unk194 = 0x50;
                    func_80133998(o, 0xC, 0, 1, 0.0f);
                    func_80133998(o, 0, 0, 1, 0.0f);
                    func_80133998(o, 9, 1, 1, 0.0f);
                    {
                        s32 i = o->actor.unkD4->unk02;
                        i = 3 - i;
                        o->ai.unk188 = 0;
                        D_802996E8[i].ai.unk188 = 0;
                    }
                    o->ai.unk16C = o->ai.normal;
                    func_80197794(o, 1, 1);
                    o->ai.unk164 = 0x46;
                    o->ai.unk194 = 2;
                }
            }
        }
    } else {
        if (o->ai.unk188 == 1) {
            if (o->ai.unk194 == 0) {
                func_801936CC(o, &D_8029F978.unk34, 0, 1);
            }
        } else if (o->ai.instr.unk00 == 4) {
            o->ai.unk16C = o->ai.normal;
            func_80197794(o, 1, 1);
        }
    }
    if ((o->ai.unk198 & 8) && o->actor.unkDC->unk02 != 6 && o->actor.unkDC->unk02 != 4) {
        if (D_8029F978.unk2C == &o->actor) {
            s32 i = o->actor.unkD4->unk02;
            i = 3 - i;
            o->ai.unk188 = 0;
            D_802996E8[i].ai.unk188 = 0;
            func_801963AC();
            if (D_802996E8[i].ai.unk174 == 0) {
                func_80197794(&D_802996E8[i], 1, 1);
            }
            D_8029F978.unk58.y = 7.0f;
            func_80160B6C(&o->actor, &D_8029F978, -3.0f, 30.0f);
        } else {
            o->ai.unk164 = 0xAA;
            func_80133B9C(o);
            o->actor.unkDC->unk08 = 0;
            func_80133998(o, 0xB, 0, 0, 0.0f);
            func_80133998(o, 6, 1, 1, 0.0f);
            func_80133998(o, 1, 0, 1, 0.0f);
            o->ai.unk18C = 100.0f;
        }
    }
    if (o->actor.unkDC->unk02 == 0xB || o->actor.unkDC->unk02 == 1 || o->actor.unkDC->unk02 == 6) {
        if (o->actor.unkDC->unk04 == 2) {
            func_80133998(o, 9, 1, 0, 0.0f);
        }
        o->ai.unk194 = 2;
    } else if (o->actor.unkDC->unk02 == 0xC) {
        if (o->actor.unkDC->unk4C > 88.0f) {
            if (D_8029F468.unk1E != 2) {
                D_8029F978.unk2C = 0;
                D_8029F468.unk04 = 0;
                func_80178134(0x51, &o->actor.unk34, 0x96, 0x80);
                func_801B0DDC();
            }
        }
    }
    if (o->actor.unkDC->unk02 == 6) {
        sp18.x = 0.0f;
        sp18.z = -12.0f;
        func_801490AC(&sp18, &sp18, o->actor.unk78.y);
        func_8014932C(&sp18, &o->actor.unk34);
        sp18.y = o->actor.unk34.y + 5.0f;
        func_801971A8(&sp18);
        if (o->ai.unk18C != 0.0f) {
            o->ai.unk18C = o->ai.unk18C - 1.0f;
            if (o->ai.unk18C == 0.0f) {
                o->actor.unkDC->unk08 = 0;
            }
        }
        if (o->ai.unk198 & 8) {
            if (o->ai.unk174 != 0) {
                func_801982F0(o);
                func_80197794(o, o->ai.unk170, 0);
            }
            func_80133998(o, 4, 0, 0, 0.0f);
            func_80133998(o, 6, 1, 1, 0.0f);
            func_80133998(o, 1, 0, 1, 0.0f);
            o->ai.unk18C = 200.0f;
        }
    }
}

/* Two givs, and they are what the source shape has to produce: the field
 * accesses go through the symbol indexed by i*0x300 ($s0), while &arr[i] gets
 * its own walking pointer ($s1).  That is the array-form/pointer-form split in
 * tools/MATCHING_GUIDE.md -- writing D_802996E8[i] for the fields and taking
 * &D_802996E8[i] for the calls gives exactly the ROM's pair. */
void func_801A28AC(void) {
    s32 i;

    for (i = 1; i < 3; i++) {
        if (D_802996E8[i].ai.unk174 == 0) {
            func_8019321C(&D_802996E8[i]);
            func_80197794(&D_802996E8[i], 2, 1);
            D_802996E8[i].ai.unk196 = 300;
        }
    }
}

/* "does [x, x + len) contain start". The ROM's single nop after each FP
 * compare is the game assembler's hazard rule, not something the C controls.
 *
 * Non-static __inline: the function is at its own address (src/code_8011C7F0.c
 * and src/code_8012C5E0.c call it, and func_801A0444 above its definition)
 * and open-coded three times in func_801A29F0, at 0x801A32AC, 0x801A3BFC and
 * 0x801A3C4C (c.le.s / add.s / c.lt.s into a 0/1 in $v1). */
__inline s32 func_801A2944(f32 x, Unk300 *o) {
    ActAnim *s = o->actor.unkDC;

    if ((x <= s->unk4C) && (s->unk4C < (x + s->unk0C))) {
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
    if (o->actor.unkDC->unk02 == 15) {
        if (D_802004E0 % 10 == 0) {
            func_80178134(0x44, &o->actor.unk34, 0x32, 0x80);
        }
    }
}

/* The list at 0x801F9628 (src/code_8011C7F0.c's NodeK, which frees it: a
 * sentinel, each node a count at +0xC and that many allocations from +0x10).
 * func_801A29F0 reads three of the first node's allocations, halfwords at +2
 * and +8.  src/code_8011AB30.c and src/code_8012C5E0.c declare the same word
 * `Cut *D_801F9628` and read the first node's +8; func_801A29F0 is
 * byte-identical with it a pointer of its own (CHOICE: the sentinel is the
 * declaration that serves all four files). */
typedef struct NodeKItem {
    /* 0x00 */ s16 unk00;
    /* 0x02 */ s16 unk02;
    /* 0x04 */ u8  pad04[0x4];
    /* 0x08 */ s16 unk08;
} NodeKItem;

typedef struct NodeK {
    /* 0x00 */ struct NodeK *next;
    /* 0x04 */ u8    pad04[0x8];
    /* 0x0C */ s32   unk0C;
    /* 0x10 */ NodeKItem *unk10[10];
} NodeK;
extern NodeK D_801F9628;

/* func_801A29F0's own state.  Each is reached absolutely at every site, two
 * and three times in one block (lw / addiu / sw of 0x8029F13C at 0x801A2EC0),
 * which is a scalar global's addressing and not a member's; the two vectors
 * are indexed off their own symbol (0x801A2C94, 0x801A30B8). */
extern s32    D_8029F110;      /* the dying sound has been started */
extern s32    D_8029F114;      /* the animation-4 sound is running */
extern s32    D_8029F118;
extern s32    D_8029F11C;      /* effects spawned in animation 2 */
extern Actor *D_8029F120;      /* level 0x12: the actor of kind 0x3F */
extern Vec3f  D_8029F124[2];   /* level 0x28: its last two positions, D_801F0208 the newer */
extern s32    D_8029F13C;      /* level 0x28: a countdown from 0x4E */
extern f32 D_801F01F0;
extern f32 D_801F01F4;
extern s32 D_801F01F8;
extern f32 D_801F0204;
extern s32 D_801F0208;
/* The actor at 0x801FA840, as src/code_8012C5E0.c has it (its "spring.ndo";
 * here the bomb of level 0x12). */
extern Actor D_801FA840;
extern f32 D_801ED680;
/* Assembly in src/code_8018B310.c; from the call at 0x801A2AE4, whose third
 * argument is the 0.2f also stored into the enemy (mfc1 $a2). */
void func_8018C584(Actor *a, s32 kind, f32 scale);
void func_80179F5C(Plat *o, s32 arg1);
/* Defined lower in this file; both take or return what default promotions
 * would change. */
void func_801A41B4(Vec3f *arg0, Vec3f *arg1, s16 arg2, f32 arg3, f32 arg4);
void func_801A5EDC(Unk300 *o, Vec3f *vel);
extern Effect *func_801AA5BC(s32 arg0);
extern void func_801A96A8(Effect *o, s32 arg1, s32 arg2);
extern void func_801A8E54(Effect *o);

/* The frame of the boss type that six levels share (0xD, 0xE, 0x12, 0x17,
 * 0x21, 0x26 in the switch at the end) and of the set pieces of three more:
 *  - level 0x26 carries a second model on D_8028FBD8.unk3C0, started on
 *    frame 0 and dropped when the boss dies;
 *  - level 0x27 trails two particles a frame (func_801A5EDC);
 *  - level 0x28 flies: it banks through func_80160610 with the axis table
 *    D_801EFC80 turned for the call, keeps its last two positions for the
 *    smoke it leaves (func_801A41B4), and when the tenth entry of the list
 *    at 0x801F9628 comes up and it is above 270 runs a 0x4E-frame countdown
 *    that shakes enemy 0 in three bursts and sounds 0x94/0x95, 0x152 and
 *    0x153;
 *  - level 0x12 has a bomb (D_801FA840) that goes off on frame D_801F01F8;
 *    from then on the boss grows to type 42's scale and bobs on it, the
 *    bomb's z scale a decaying sine.
 * Common to all: the sounds of animations 4, 6 and 2, death in animation 6
 * state 7, and what it fires in animation 0.
 *
 * What the ROM decided:
 *  - The bob's amplitude is MAX(D_801F01F8 + 0x82 - D_802004E0, 15): the
 *    ROM takes 0x82 from the frame and that from the start
 *    (addiu -0x82 / subu at 0x801A3794), which is what fold's `associate`
 *    makes of (a + c) - b.  Written a - (b - c) it is addiu a,0x82 / subu
 *    (1442 of 1458 in the scratch harness, where the function's last fifteen
 *    pool loads are 4 bytes off until it is linked).
 *  - MAX with the expression FIRST: it is then a MAX_EXPR (slti / beqz /
 *    li 15 at 0x801A379C) and the product behind it one multiply.
 *    MAX(15, expr) stays a conditional and the multiply is distributed over
 *    its arms (1500 words).
 *  - ABS() of the whole product: three calls of func_80149724
 *    (0x801A377C, 0x801A37E0, 0x801A3838).
 *  - `sp28.x = sp28.z = 0.0f` chained ahead of the bob's second
 *    func_80149724: the zero is in $f20 and serves D_801FA840.unk78.y behind
 *    the call (0x801A38D0, 0x801A3910).  As two statements each is a
 *    `sw $zero` (1429).  The store to unk78.y follows the one to unk78.z in
 *    the source (1448 the other way round).
 *  - `o->actor.unk34.y > o->actor.unk40.y`, the new height first: $f4 and
 *    $f0 at 0x801A3944 (1455 as unk40.y < unk34.y).
 *  - In animation 0 the effect's flag is cleared AHEAD of its two byte
 *    stores: the ROM loads the flags again in case 0x17 (0x801A3D00), which
 *    it does because a byte store through a pointer empties cse's table;
 *    sched then moves the bytes up (1433 with them first).
 *  - The inner switch's cases are laid out 0x17, 0xE, 0x12/0x26
 *    (0x801A3D00, 0x801A3D58, 0x801A3D68) and the outer's 0xE.. ahead of
 *    0xD/0x21.
 *  - `D_8029F11C++ > 10` in the test (1455 with the increment a statement of
 *    its own); func_8017DBA0(1) once per use, as in func_801A0444, with a
 *    local where the result is both tested and passed on (1442 with two
 *    calls).
 *  - Three scale stores to the bomb, not a chain (1456).
 *  - CHOICE, byte-identical alternatives: the two flag statements on the
 *    bomb as one expression; `unk84.y = unk78.y = 0.0f` as a chain; sp28's
 *    stores at 0x801A2BE4 are x, z, y in the ROM under either source order;
 *    an `else` round the particle behind the death block's return.
 *  - CHOICE: 11.0 / 70.0 is 0x3FC41D41D41D41D4 (0x8010AE44).  5.5 / 35.0
 *    and 0.15714285714285714 are the same double; 1.1 / 7.0 is one bit off.
 */
void func_801A29F0(Unk300 *o) {
    Vec3f sp28;
    Vec3f sp38;
    Vec3f sp48;
    Effect *e;
    Pcl *p;
    Plat *pl;
    s32 i;
    f32 yaw;

    if (D_802004E0 == 0) {
        D_8029F118 = 1;
        D_8029F11C = 0;
        D_8029F114 = 0;
        if (D_801E7530[0].unk01 == 0x12) {
            for (D_8029F120 = D_8026A148.sentinel.unk00; D_8029F120 != &D_8026A148.sentinel; D_8029F120 = D_8029F120->unk00) {
                if (D_8029F120->unk20 == 0x3F) {
                    break;
                }
            }
        }
        if (D_801E7530[0].unk01 == 0x26) {
            o->ai.unk19E = 5;
            o->ai.unk1A0 = 0.2f;
            func_8018C584(&D_8028FBD8.unk3C0, 0, 0.2f);
            D_8028FBD8.unk3C0.unk34.x = D_8028FBD8.unk3C0.unk34.y = D_8028FBD8.unk3C0.unk34.z = 0.0f;
            func_801785E0(&o->unk2C8[1], 0x138, 0x3C, &D_8028FBD8.unk3C0.unk34, 0xCD);
            D_8028FBD8.unk3C0.unk2C = &o->actor;
            D_8028FBD8.unk3C0.unkBC.x = 0.15f;
            D_8028FBD8.unk3C0.unkBC.y = 0.05f;
            D_8028FBD8.unk3C0.unkBC.z = 0.15f;
            D_8028FBD8.unk50C = D_801ED680;
        }
        if (D_801E7530[0].unk01 == 0x28) {
            D_8029F13C = 0;
            o->actor.unk78.x = o->actor.unk84.x = 1.5707964f;
            func_801785E0(&o->unk2C8[0], 0x156, 0x28, &o->actor.unk34, 0x50);
        } else if (D_801E7530[0].unk01 == 0x27) {
            func_801785E0(&o->unk2C8[1], 0x156, 0x28, &o->actor.unk34, 0x50);
        }
    }
    if (D_801E7530[0].unk01 == 0x27) {
        sp28.x = 0.0f;
        sp28.y = -7.0f;
        sp28.z = 0.0f;
        VADD(&sp28, &o->actor.unk58, &sp28);
        func_801A5EDC(o, &sp28);
        if (o->actor.unkDC->unk02 != 4 && o->ai.unk170 == 5) {
            func_80133998(o, 4, 0, 0, 1.5f);
        }
    }
    if (D_801E7530[0].unk01 == 0x28) {
        D_8029F124[D_801F0208] = o->actor.unk34;
        D_8028F9C8.unk1B4 = 0;
        D_801F0208 = 1 - D_801F0208;
        if (D_801F9628.next->unk10[0]->unk08 != 0) {
            D_8029F118 = 0;
        }
        if (D_801F9628.next->unk10[4]->unk02 > 0) {
            D_8029F118 = 1;
        }
        if (D_8029F118 == 0) {
            D_801EFC80[0] = 2;
            D_801EFC80[1] = 0;
            D_801EFC80[2] = 1;
            o->actor.unk78.x = func_801496C8(o->actor.unk78.x - D_801F0204 - 1.570796327);
            yaw = o->actor.unk78.y;
            o->actor.unk58.x = o->actor.unk58.y = o->actor.unk58.z = 0.0f;
            o->actor.unk78.y = 0.0f;
            o->actor.unk84.y = 0.0f;
            o->actor.unk28 &= ~0x4000;
            func_80160610(&o->actor, 15.0f, 15.0f);
            o->actor.unk28 |= 0x4000;
            o->actor.unk78.x = func_801496C8(o->actor.unk78.x + 1.570796327);
            o->actor.unk84.y = o->actor.unk78.y = func_801496C8(yaw + D_801F0204 * 2.0f);
            func_8015C350(&o->actor.unk9C, &o->actor.unk78.x);
            D_801EFC80[0] = 1;
            D_801EFC80[1] = 2;
            D_801EFC80[2] = 0;
        } else if (D_802996E8[0].actor.unkD4->unk00 == 0) {
            o->actor.unk28 |= 0x4000;
        } else {
            o->actor.unk28 &= ~0x4000;
        }
        if (D_801E7530[0].unk12 != 0) {
            if (D_801F9628.next->unk10[9]->unk02 != 0 && 270.0f < o->actor.unk34.y && D_8029F13C == 0) {
                func_80178704(&o->unk2C8[0]);
                D_8029F13C = 0x4E;
            }
            if (D_8029F13C != 0) {
                D_8029F13C--;
                if (D_8029F13C > 0x32) {
                    if (D_802004E0 % 4 == 0) {
                        func_80178134(0x94, &D_802996E8[0].actor.unk34, 0xC8, 0xDC - (D_8029F13C - 0x39) * 5);
                    } else if (D_802004E0 % 4 == 2) {
                        func_80178134(0x95, &D_802996E8[0].actor.unk34, 0xC8, 0xDC - (D_8029F13C - 0x39) * 5);
                    }
                } else {
                    if (D_8029F13C < 11 || D_8029F13C > 40 || (D_8029F13C > 20 && D_8029F13C <= 30)) {
                        D_802996E8[0].actor.unk34.x += func_80147000(0x15) - 10;
                        D_802996E8[0].actor.unk34.y += func_80147000(0x15) - 10;
                        D_802996E8[0].actor.unk34.z += func_80147000(0x15) - 10;
                    }
                    if (D_8029F13C == 0x32 || D_8029F13C == 0x1E) {
                        func_80178134(0x152, &D_802996E8[0].actor.unk34, 0xC8, 0x50);
                    } else if (D_8029F13C == 10) {
                        func_801785E0(&D_802996E8[0].unk2C8[0], 0x153, 0xA0, &D_802996E8[0].actor.unk34, 0x50);
                    }
                }
            }
            if (D_802996E8[0].actor.unkD4->unk00 == 0) {
                if (o->unk2C8[0].handle == 0 && 4000.0f < o->actor.unk34.y) {
                    func_801785E0(&o->unk2C8[0], 0x147, 0x64, &o->actor.unk34, 0x64);
                }
                if (-5000.0f < o->actor.unk34.y) {
                    VSUB(&sp28, &D_8029F124[1 - D_801F0208], &D_8029F124[D_801F0208]);
                    func_801A41B4(&o->actor.unk34, &sp28, 6, 3.0f, 2.0f);
                } else {
                    func_80162B60(&o->actor);
                    func_80148C3C(&o->actor.unk9C, &o->actor.unkAC);
                    func_80162B60(&o->actor);
                    o->actor.unkAC.w = 1.2f;
                    o->actor.unk34 = D_802996E8[0].actor.unk34;
                    o->actor.unk34.y += 100.0f;
                    D_802902D8.unk26 = 100;
                }
            } else if (-5000.0f < o->actor.unk34.y) {
                func_801A5EDC(o, &D_801ED3C4);
            }
        }
    }

    if (o->actor.unkDC->unk02 == 4 && o->unk2C8[0].handle == 0) {
        func_801785E0(&o->unk2C8[0], 0x1C, 0x64, &o->actor.unk34, 0x14);
        D_8029F114 = 1;
    }
    if (D_8029F114 != 0 && o->unk2C8[0].unk04 != 0) {
        if (150.0f < o->actor.unkDC->unk4C || o->actor.unkDC->unk02 != 4) {
            o->unk2C8[0].unk04 -= 2;
        }
    }
    if (o->actor.unkDC->unk02 == 6) {
        if (D_8029F110 == 0) {
            func_80178134(0xB0, &o->actor.unk34, 0x64, 0x80);
            D_8029F110 = 1;
        }
        if (func_801A2944(218.0f, o)) {
            func_80178134(0xA5, &o->actor.unk34, 0x64, 0x8C);
        }
        if (o->actor.unkDC->unk04 == 7) {
            func_8014D61C(0xFF, 0, 0, 0x12C, 0);
            func_80195D50(o);
            if (D_801E7530[0].unk01 == 0x12) {
                func_80142928(&D_801FA840, "bomb.ndo", 0.0f, 300.0f, 0.0f, 0);
                func_801B7764(&D_8029F120->unk34, 5, 0x13);
                func_801B66D4(0xF, &D_8029F120->unk34, &D_801ED3C4, 0, 0);
                func_801627AC(D_8029F120);
                D_801FA840.unk28 |= 4;
                D_801FA840.unk28 &= ~1;
                D_801FA840.unkBC.x = 0.05f;
                D_801FA840.unkBC.y = 0.05f;
                D_801FA840.unkBC.z = 0.05f;
                func_8015C840(&D_801FA840);
                D_801FA840.unkD0->unk48 = 20.0f;
                D_801FA840.unkD0->unk18 = 0.9f;
                D_801FA840.unkD0->unk08 = 28.0f;
                D_801FA840.unkD0->unk0C = 28.0f;
                D_801FA840.unkD8->unk58[0].unk18 = 20.0f;
                D_801FA840.unkD0->unk20 = 0.5f;
                D_801FA840.unk70 = 0.9f;
                D_801FA840.unk34.y = -5000.0f;
            } else if (D_801E7530[0].unk01 == 0x26) {
                func_80178704(&o->unk2C8[1]);
                D_8028FBD8.unk3C0.unkC8 = NULL;
                func_8015CB44(&D_8028FBD8.unk3C0);
            }
            return;
        }
        sp28.x = func_80147000(0x19) - 12;
        sp28.y = func_80147000(0x19) - 12;
        sp28.z = func_80147000(0x19) - 12;
        VADD(&sp28, &sp28, &o->actor.unk34);
        func_801B66D4(6, &sp28, &D_801ED3C4, 0, 0);
    } else {
        D_8029F110 = 0;
    }

    if (D_801E7530[0].unk01 == 0x12) {
        D_8029F120->unkDC->unk0C = 0.87f;
        D_801FA840.unk34.y = 39.0f;
        D_801FA840.unk28 = 4;
        o->actor.unk28 &= ~0x100;
        if (D_802004E0 >= D_801F01F8) {
            if (D_802004E0 == D_801F01F8) {
                func_80178134(0x1B, &D_801ED3C4, 0x64, 0x78);
                func_80178134(0x68, &D_801ED3C4, 0x64, 0x78);
                func_801B7764(&o->actor.unk34, 5, 0x13);
                func_801B66D4(0xF, &o->actor.unk34, &D_801ED3C4, 0, 0);
                for (i = 0; i < 10; i++) {
                    sp28.x = func_80147000(0xB) - 5;
                    sp28.z = func_80147000(0xB) - 5;
                    sp28.y = func_80147000(6) + 3;
                    p = func_801B66D4(0x10, &o->actor.unk34, &sp28, 0, 0);
                    if (p != NULL) {
                        p->unk24 = 5;
                        p->unkD0->unk18 = 0.6f;
                        p->unk70 = 0.6f;
                    }
                }
            }
            o->actor.unkBC.y = o->actor.unkBC.z = o->actor.unkBC.x = D_801EFDE4[42].scale * 0.1 + o->actor.unkBC.x * 0.9;
            D_801FA840.unkBC.y = o->actor.unkBC.x * 0.05 / D_801EFDE4[42].scale;
            D_801FA840.unkBC.x = D_801FA840.unkBC.y * 0.6;
            D_801FA840.unkBC.z = ABS(func_80149724(6.0f, D_802004E0, -D_801F01F8) * MAX(D_801F01F8 + 0x82 - D_802004E0, 15) * D_801F01F4) + 0.035;
            sp28.x = sp28.z = 0.0f;
            sp28.y = D_801F01F0 * D_801FA840.unkBC.z;
            D_801FA840.unk78.z = func_80149724(8.0f, D_802004E0, -D_801F01F8) * 0.3;
            D_801FA840.unk78.y = 0.0f;
            func_8014915C(&sp28, &sp28, D_801FA840.unk78.z, 2);
            func_80149318(&o->actor.unk34, &sp28);
            o->actor.unk34.y = sp28.y + D_801FA840.unk34.y;
            o->actor.unk78.z = D_801FA840.unk78.z;
            if (o->actor.unk34.y > o->actor.unk40.y) {
                if (D_8029F118 == 0) {
                    func_80178134(0x68, &D_801ED3C4, MIN(MAX(0x32, 0xDC - D_802004E0), 0x64), func_80147000(0x1F) + 0x69);
                    D_8029F118 = 1;
                }
            } else {
                D_8029F118 = 0;
            }
        } else {
            o->actor.unkBC.x = o->actor.unkBC.y = o->actor.unkBC.z = 0.0f;
            D_801FA840.unkBC.z = 0.0f;
        }
    }

    if (o->actor.unkDC->unk02 == 2) {
        if (o->unk2C8[1].handle == 0) {
            func_801785E0(&o->unk2C8[1], 0x24, 0x64, &o->actor.unk34, 0x80);
        }
        e = func_801AA5BC(6);
        e->actor.unk34 = o->actor.unk34;
        e->actor.unk34.z -= 8.0f;
        e->actor.unk58.x = func_80147000(9) - 4;
        e->actor.unk58.y = func_80147000(5) - 2;
        e->actor.unk58.z = -8 - func_80147000(3);
        func_801A96A8(e, 0, 0);
        e->unk118 *= 3;
        e->unk150 *= 3;
        e->unk11A *= 3;
        e->unk152 *= 3;
        func_801A8E54(e);
        if (D_8029F11C++ > 10) {
            func_8017DBA0(1)->act.unkBC.y -= 11.0 / 70.0;
        }
    } else if (D_801E7530[0].unk01 == 0x1C) {
        if (o->unk2C8[1].handle != 0) {
            pl = func_8017DBA0(1);
            if (pl != NULL) {
                func_80179F5C(pl, 0);
            }
            o->unk2C8[1].unk04 -= 5;
            if (o->unk2C8[1].unk04 <= 0) {
                func_80178704(&o->unk2C8[1]);
            }
        }
    }

    if (o->actor.unkDC->unk02 == 0) {
        switch (D_801E7530[0].unk01) {
        case 0xE:
        case 0x12:
        case 0x17:
        case 0x26:
            if (func_801A2944(86.0f, o)) {
                func_80178134(0xAF, &o->actor.unk34, 0x64, 0x80);
            }
            if (func_801A2944(89.0f, o)) {
                e = func_801A9054(o, 2, 1);
                e->actor.unk28 &= ~0x10;
                e->unk162 = e->unk163 = 2;
                switch (D_801E7530[0].unk01) {
                case 0x17:
                    e->actor.unk28 &= ~8;
                    if (D_802996E8[1].ai.unk1D0[2] > 0x32) {
                        e->unk164 = &D_802996E8[1].actor;
                    } else if (D_802996E8[2].ai.unk1D0[2] > 0x32) {
                        e->unk164 = &D_802996E8[2].actor;
                    } else {
                        e->unk164 = &D_802996E8[0].actor;
                    }
                    break;
                case 0xE:
                    e->unk164 = &D_802902D8;
                    break;
                case 0x12:
                case 0x26:
                    e->unk164 = &D_802996E8[0].actor;
                    break;
                }
            }
            break;
        case 0xD:
        case 0x21:
            if (89.0f <= o->actor.unkDC->unk4C && o->actor.unkDC->unk4C <= 100.0f) {
                if (o->unk2C8[0].handle == 0) {
                    func_801785E0(&o->unk2C8[0], 0x3E, 0x64, &o->actor.unk34, 0x80);
                }
                if (D_801E7530[0].unk01 == 0xD) {
                    sp28.x = sp28.z = 0.0f;
                    if (500.0f < D_802996E8[0].actor.unk34.y) {
                        sp28.y = 36.0f;
                    } else if (500.0f < D_802996E8[1].actor.unk40.y) {
                        sp28.y = 84.0f;
                    } else {
                        sp28.y = 120.0f;
                    }
                    if (D_802004E0 % 3 == 0) {
                        func_801B7764(&sp28, 5, 0x13);
                    }
                } else if (D_801E7530[0].unk01 == 0x21) {
                    sp28.x = sp28.z = 0.0f;
                    sp28.y = 400.0f;
                }
                sp38.x = 8.0f;
                sp38.y = 10.0f;
                sp38.z = 10.0f;
                func_801490AC(&sp38, &sp38, o->actor.unk78.y);
                sp48.x = -8.0f;
                sp48.y = 10.0f;
                sp48.z = 10.0f;
                func_801490AC(&sp48, &sp48, o->actor.unk78.y);
                VADD(&sp38, &sp38, &o->actor.unk34);
                VADD(&sp48, &sp48, &o->actor.unk34);
                if (func_80147000(10) < 4) {
                    func_80189E78(&sp38, &sp28, 0, 0, 0, 10, 1, 6, 1.0f, 1.0f);
                    func_80189E78(&sp48, &sp28, 0, 0, 0, 10, 1, 6, 1.0f, 1.0f);
                    if (D_802004E0 & 1) {
                        func_8012A738(0xFF, 0xFF, 0xFF);
                        D_801E7530[0].unk0C = 0xEB;
                    }
                } else {
                    func_80189E78(&sp38, &sp28, 0xFF, 0xFF, 0xFF, 10, 1, 6, 1.0f, 1.0f);
                    func_80189E78(&sp48, &sp28, 0xFF, 0xFF, 0xFF, 10, 1, 6, 1.0f, 1.0f);
                    if (D_802004E0 & 1) {
                        func_8012A738(0, 0, 0);
                        D_801E7530[0].unk0C = 0xEB;
                    }
                }
            } else if (o->unk2C8[0].handle != 0) {
                func_80178704(&o->unk2C8[0]);
            }
            break;
        }
    }
}

/* Both chained assignments are ordered by the ROM's store order, which is
 * source order reversed: cc1 evaluates a chain right to left, so the emitted
 * sequence 0x74,0x70 comes from "unk70 = unk74 = v" and 0xBC,0xC4,0xC0 from
 * "unkC0 = unkC4 = unkBC = v".  Writing either chain the other way round
 * swaps the stores (measured). */
void func_801A40F4(Unk300 *o) {
    if (o->actor.unkD4->unk30 != 0) {
        o->actor.unkD4->unk30 = o->actor.unkD4->unk30 - 1;
    }
    if (D_802004E0 == 1) {
        o->actor.unkD8->unk58[0].unk18 = o->actor.unkD8->unk58[0].unk1C = o->actor.unkD0->unk48 / 2.0f;
        o->actor.unkDC->unk4C = 1.0f;
    }
    o->actor.unkBC.y = o->actor.unkBC.z = o->actor.unkBC.x =
        o->actor.unkD8->unk58[0].unk18 / o->actor.unkD0->unk48 * D_801EFDE4[40].scale;
    o->actor.unkCC->unk08 = o->actor.unkD8->unk58[0].unk18 * 0.8;
}

/* Spawns one effect node of kind arg2 at *arg0 (jittered by -10..10 on each
 * axis) moving with *arg1, and scales its two size pairs: 0x118/0x150 and the
 * four signed halfwords by arg3, 0x11A/0x152 by arg4.
 *
 * The four unsigned halfwords go through cc1's float -> unsigned expansion,
 * which is what pools 2147483648.0f four times (0x8010AF00..0x8010AF0C): the
 * signed four are a bare trunc.w.s.  That pool is why the function waited for
 * the object to own its rodata run. */
void func_801A41B4(Vec3f *arg0, Vec3f *arg1, s16 arg2, f32 arg3, f32 arg4) {
    Effect *e = func_801AA5BC(arg2);

    e->actor.unk34 = *arg0;
    e->actor.unk34.x = e->actor.unk34.x + (f32)(func_80147000(0x15) - 0xA);
    e->actor.unk34.z = e->actor.unk34.z + (f32)(func_80147000(0x15) - 0xA);
    e->actor.unk34.y = e->actor.unk34.y + (f32)(func_80147000(0x15) - 0xA);
    e->actor.unk58 = *arg1;
    func_801A96A8(e, 0, 0);
    e->unk118 = e->unk118 * arg3;
    e->unk150 = e->unk150 * arg3;
    e->unk11A = e->unk11A * arg4;
    e->unk152 = e->unk152 * arg4;
    e->unk104 = e->unk104 * arg3;
    e->unk106 = e->unk106 * arg3;
    e->unk13C = e->unk13C * arg3;
    e->unk13E = e->unk13E * arg3;
    func_801A8E54(e);
}

void func_801A446C(Unk300 *o) {
    if (D_802004E0 % 20 == o->actor.unkD4->unk02) {
        if (func_80147000(100) < 20) {
            func_80178134(0xEB, &o->actor.unk34, 0x3C, 0x80);
        }
    }
}

/* One of the colour-cycling records D_8028F780[] lists (src/code_8014F400.c's
 * Obj_8014FE88, which steps them); unk08 is its speed.  The shared array is
 * s32[20], hence the cast in func_801A44F8. */
typedef struct CycleNode {
    /* 0x00 */ u8  pad00[0x8];
    /* 0x08 */ s16 unk08;
} CycleNode;

/* func_801A44F8's own state.  The two byte arrays are indexed off their own
 * symbols (0x801A4C28, 0x801A4E94) and their elements reached through a
 * register where one is read and written (la at 0x801A4628, 0x801A4678); the
 * words are absolute everywhere.  Three elements each is the loop's bound
 * (slti 3 at 0x801A4D40); the byte behind each is not touched. */
extern u8  D_8029F140[3];   /* what each of its three parts can still take (3 to start) */
extern u8  D_8029F144[3];   /* frames before each can be hit again */
extern u8  D_8029F148;      /* the counter of the loop over its two arms, a global */
extern s32 D_8029F14C;      /* frames, for the bob; zeroed at each descent */
extern s32 D_8029F150;
extern s32 D_8029F154;      /* the frame it last fired on */
extern u8  D_801F020C[5][3];  /* five colours for its exhaust */
extern s32 D_801F021C;
extern s32 D_801F0220;
extern f32 D_801F0224;
/* As src/code_8010E0D0.c defines it. */
void func_8010EEF8(char *name, f32 x, f32 y, f32 z, f32 rx, f32 ry, f32 rz, f32 sx, f32 sy, f32 sz, s32 alpha);

/* Copies a vector through two addresses, as the header's vector macros take
 * theirs; this one is this file's.  Required at 0x801A4C7C: see
 * func_801A44F8. */
#define VCOPY(d, s) { *(d) = *(s); }

/* The frame of the boss with two arms, each a pair of the level's moving
 * objects (ids n + 1 and n + 4, spheres n + 1 and n + 4 of its own).  The
 * player's radius is 180 while it lives.  D_8029F140 is what the two arms
 * and the body can still take: an arm is hit when either of its objects'
 * path countdowns is running, the body (once both arms are gone and
 * unkD4->unk00 is 1) when its flag 0x4000000 is up.  A hit turns the boss
 * 0.35 away and starts a 20-frame guard; an arm's third hit throws its two
 * objects off spinning, with ten sparks.  Damaged parts smoke.  With the
 * body's third hit unkD4->unk00 is 0: it sinks, smoking and bursting, and
 * dies below three quarters of its unk30.
 * Alive it bobs (func_80149724), leaves two coloured particles every other
 * frame, rises to 2000 and comes down to 350 on the timer unk188, turns to
 * the player, and in animations 5 and 6 picks its next attack (10 both
 * arms, 0 and 1 one each, 11 and 12 the body's); animations 11, 12, 10, 0
 * and 1 fire func_801A9054's effects at a clip frame each.
 *
 * func_80147000 is passed a FLOAT at 0x801A486C, 0x801A48F8 and 0x801A4984,
 * converted UNSIGNED (c.le.s against 2147483648.0f round each trunc.w.s):
 * the (u32) casts.
 *
 * What the ROM decided:
 *  - VCOPY(&e->actor.unk34, &...->unk58[i + 1].unk00) in the smoke loop: the
 *    ROM adds i * 0x24 to the pointer and reads at 0x7C, index first
 *    (addu $v1,$s3,$v1 / lw 0x7C at 0x801A4C7C), with i itself kept ($s4).
 *    That is the element's ADDRESS taken: &a[i + 1] is a + (i + 1) to the
 *    front end, which adds the constant apart.  Assigned as a member,
 *    `= ...->unk58[i + 1].unk00`, the index is (i + 1) * 0x24 at 0x58 and
 *    i + 1 replaces i as the loop's counter (1660 words, 1628 aligned);
 *    (unk58 + 1)[i], (&unk58[1])[i] and (unk58 + i + 1)-> are the same
 *    bytes as the macro.  The twin of that block above the loop (sphere 3)
 *    is written the same way; there the two spellings are byte-identical.
 *    The plain index is what the ROM has where a member of a sphere is
 *    stored: (n + 1) * 0x24 at 0x78 (0x801A5120).
 *  - One chain for the three 180.0f at the top, the behaviour's first
 *    (stores 0x48, 0x74, 0x70 behind both pointer loads); as two statements
 *    the second pointer is loaded behind the first store (1650).
 *  - Two loop counters: the six bursts count in $s1 (0x801A49F4), the other
 *    two loops in $s4 (1651 with one).
 *  - `--D_8029F140[D_8029F148] == 0` in the test: the ROM tests the value it
 *    stored (andi at 0x801A4FBC); decremented in a statement of its own the
 *    counter and the byte are read again (1661 words).  The body's at
 *    0x801A4678 is byte-identical either way and written the same.
 *  - `u8 c` for the colour: andi 0xFF behind func_80147000(5) (0x801A5404);
 *    an s32 has none (1655 words).
 *  - MAX(0x14, unk04 - 2) with the constant first and MIN(unk04 + 2, 0xA0)
 *    with it second: li / slti / bnez / move at 0x801A55AC against
 *    slti / beql / li at 0x801A5624 (1652 and 1642 the other way round).
 *  - The sinking block's statements in the order written (0x801A4AF8;
 *    1655 with unk58.z ahead of unk78.z or with unk194 first).
 *  - The switch's arms are laid out 5/6, 11, 12, 10, 0, 1.
 *  - CHOICE, byte-identical: `unk02 >= 5 && unk02 <= 6` for the two
 *    comparisons; `unk1A5 = unk1A4 = 1` as a chain in case 1;
 *    `D_801F0224 += 0.4` ahead of the two VADDs; `(D_802004E0 & 7) == 0`.
 *  - The frame has 8 bytes at 0x50 that nothing touches; cc1 makes them
 *    (vars= 40 with the two vectors declared), no local is needed.
 */
void func_801A44F8(Unk300 *o) {
    Vec3f sp30;
    Vec3f sp40;
    Effect *e;
    Pcl *p;
    Plat *pl1;
    Plat *pl2;
    s32 i;
    s32 j;
    u8 c;

    D_802902D8.unkD8->unk58[0].unk18 = D_802902D8.unkD8->unk58[0].unk1C = D_802902D8.unkD0->unk48 = 180.0f;
    D_8029F14C++;
    if (o->actor.unkD4->unk30 != 0) {
        o->actor.unkD4->unk30 = o->actor.unkD4->unk30 - 1;
    }
    if (D_802004E0 == 1) {
        D_8029F140[0] = D_8029F140[1] = D_8029F140[2] = 3;
        if (D_8028F780[D_801F0220] != 0) {
            ((CycleNode *)D_8028F780[D_801F0220])->unk08 = 8;
        }
    }
    if (o->actor.unkD4->unk00 == 1) {
        if (D_8028F780[D_801F0220] != 0) {
            ((CycleNode *)D_8028F780[D_801F0220])->unk08 = 8;
        }
        if ((o->actor.unk28 & 0x4000000) && D_8029F144[2] == 0) {
            func_80178134(0x79, &o->actor.unk34, 0xDC, 0x3C);
            D_8029F144[2] = 0x14;
            if (o->ai.unk188 < D_801F021C / 2) {
                o->ai.unk18C = 0.0f;
            }
            if (--D_8029F140[2] == 0) {
                o->actor.unkD4->unk00 = 0;
                o->actor.unkD4->unk30 = 0x14;
                o->actor.unk58.x *= 0.6;
                o->actor.unk58.z *= 0.6;
                if (o->actor.unk58.y < 0.0f) {
                    o->actor.unk58.y = 0.0f;
                }
                return;
            }
        }
    }
    if (o->actor.unkD4->unk00 == 0) {
        e = func_801AA5BC(0x11);
        VCOPY(&e->actor.unk34, &o->actor.unkD8->unk58[3].unk00);
        e->actor.unk34.y += 90.0f;
        e->actor.unk58.x = o->actor.unk58.x + (func_80147000(4) - 2) * 2;
        e->actor.unk58.z = o->actor.unk58.z + (func_80147000(4) - 4);
        e->actor.unk58.y = o->actor.unk58.y + 12.0f;
        func_801A96A8(e, 0, 0);
        e->unk104 = e->unk106 = e->unk118 = e->unk11A = (func_80147000(0x38) + 0x9C) * 3;
        func_801A8E54(e);
        if (D_802004E0 % 8 == 0 && func_80147000(10) < 6) {
            func_80178134(0x6A, &o->actor.unk34, 0x96, func_80147000(0x3C) + 0x50);
            sp30.x = o->actor.unk30 / 3.0f + func_80147000((u32)(o->actor.unk30 / 2.0f));
            if (func_80147000(2)) {
                sp30.x = -sp30.x;
            }
            sp30.y = o->actor.unk30 / 3.0f + func_80147000((u32)(o->actor.unk30 / 2.0f));
            if (func_80147000(2)) {
                sp30.y = -sp30.y;
            }
            sp30.z = o->actor.unk30 / 3.0f + func_80147000((u32)(o->actor.unk30 / 2.0f));
            if (func_80147000(2)) {
                sp30.z = -sp30.z;
            }
            VADD(&sp40, &o->actor.unk34, &sp30);
            for (j = 0; j < 6; j++) {
                sp30.x = func_80147000(0x15) - 10;
                sp30.y = func_80147000(0x15) - 10;
                sp30.z = func_80147000(0x15) - 10;
                e = func_801AA5BC(4);
                e->actor.unk34 = sp40;
                e->actor.unk58 = sp30;
                func_801A96A8(e, 0, 0);
                func_801A8E54(e);
                e->unk118 = func_80147000(0x100) + 0x138;
                e->unk11A = func_80147000(0x38) + 0x164;
                e->unk150 = func_80147000(0x100) + 0x138;
                e->unk152 = func_80147000(0x38) + 0x164;
                e->actor.unk28 &= ~0x20000;
            }
        }
        o->actor.unk58.y -= D_801ED680 / 10.0f;
        o->actor.unk58.x *= 0.6;
        o->actor.unk78.z += 0.01;
        o->actor.unk58.z *= 0.6;
        o->ai.unk194 = 5;
        if (o->unk2C8[0].handle != 0) {
            if (func_80147000(0x28) < 4) {
                func_80178704(&o->unk2C8[0]);
            }
        } else if (func_80147000(0x28) < 4) {
            func_801785E0(&o->unk2C8[0], 0x153, 0xA0, &o->actor.unk34, 0x50);
        }
        if (o->actor.unk34.y <= o->actor.unk30 * 3.0f / 4.0f) {
            func_80195D50(o);
        }
        return;
    }
    for (i = 0; i < 3; i++) {
        if (D_8029F144[i] != 0) {
            D_8029F144[i]--;
        }
        if (D_8029F140[i] != 0 && D_8029F140[i] < 3) {
            if (D_8029F140[i] == 1 || func_80147000(0x14) < 7) {
                e = func_801AA5BC(0x11);
                VCOPY(&e->actor.unk34, &o->actor.unkD8->unk58[i + 1].unk00);
                e->actor.unk34.y += 90.0f;
                e->actor.unk58.x = o->actor.unk58.x + (func_80147000(4) - 2) * 2;
                e->actor.unk58.z = o->actor.unk58.z + (func_80147000(4) - 4);
                e->actor.unk58.y = o->actor.unk58.y + 12.0f;
                func_801A96A8(e, 0, 0);
                e->unk104 = e->unk106 = e->unk118 = e->unk11A = (func_80147000(0x38) + 0x9C) * 3;
                func_801A8E54(e);
            }
        }
    }
    if (o->ai.unk19E != 0) {
        o->actor.unk58.y += func_80149724(o->ai.unk19E, 0.0f, D_8029F14C);
    }
    if (o->ai.unk170 == 1) {
        if (o->ai.unk19E == 0) {
            func_8010EEF8("panel.ndo", 0.0f, 0.0f, -300.0f, 0.0f, 3.1415927f, 0.0f, 1.0f, 1.0f, 1.0f, 0xFF);
            o->ai.unk19E = 8;
            D_8029F14C = 0;
            D_8029F150 = 0;
            D_8029F154 = 0;
            o->ai.unk18C = 5.0f;
        }
        D_8029F150++;
        D_802996E8[0].actor.unkDC->unk0C = MIN(D_8029F150 / 40.0f, D_802996E8[0].actor.unkDC->unk48[5].unk04);
    }
    for (D_8029F148 = 0; D_8029F148 < 2; D_8029F148++) {
        if (D_8029F144[D_8029F148] != 0) {
            func_8017DBA0(D_8029F148 + 1)->unk38->unk50 = -3;
            func_8017DBA0(D_8029F148 + 4)->unk38->unk50 = -3;
        } else {
            pl1 = func_8017DBA0(D_8029F148 + 1);
            pl2 = func_8017DBA0(D_8029F148 + 4);
            if (pl1->unk38->unk50 > 0 || pl2->unk38->unk50 > 0) {
                pl1->unk38->unk50 = -3;
                pl2->unk38->unk50 = -3;
                D_8029F144[D_8029F148] = 0x14;
                if (D_8029F148 == 0) {
                    o->actor.unk90[1] = 0.3f;
                    o->actor.unk78.y = func_801496C8(o->actor.unk78.y + 0.35);
                } else {
                    o->actor.unk90[1] = -0.3f;
                    o->actor.unk78.y = func_801496C8(o->actor.unk78.y - 0.35);
                }
                if (--D_8029F140[D_8029F148] == 0) {
                    if ((o->actor.unkDC->unk02 == 5 || o->actor.unkDC->unk02 == 6) && o->actor.unkDC->unk08 == 0) {
                        o->actor.unkDC->unk08 = 1;
                    }
                    for (i = 0; i < 10; i++) {
                        e = func_801AA5BC(4);
                        e->actor.unk34 = pl1->act.unk34;
                        e->actor.unk58.x = (pl1->act.unk34.x - o->actor.unk34.x) / 8.0f + func_80147000(0x1F) - 15.0f;
                        e->actor.unk58.y = func_80147000(0x1F) - 15;
                        e->actor.unk58.z = func_80147000(0x1F) - 15;
                        func_801A96A8(e, 0, 0);
                        func_801A8E54(e);
                        e->unk118 = func_80147000(0x100) + 0x138;
                        e->unk11A = func_80147000(0x38) + 0x164;
                        e->unk150 = func_80147000(0x100) + 0x138;
                        e->unk152 = func_80147000(0x38) + 0x164;
                        e->actor.unk28 &= ~0x20000;
                    }
                    func_80178134(0x6A, &pl1->act.unk34, 0x64, 0x80);
                    o->actor.unkD8->unk58[D_8029F148 + 1].unk20 = o->actor.unkD8->unk58[D_8029F148 + 1].unk21 = 0;
                    o->actor.unkD8->unk58[D_8029F148 + 4].unk20 = o->actor.unkD8->unk58[D_8029F148 + 4].unk21 = 0;
                    VSUB(&pl1->act.unk58, &pl1->act.unk34, &o->actor.unk34);
                    VSCALE(&pl1->act.unk58, 0.2);
                    pl1->act.unk58.y += 10.0f;
                    func_80162B60(&pl1->act);
                    pl1->act.unkAC.w = 0.4f;
                    pl1->unk2C->unk6C = 1.0f;
                    VSUB(&pl2->act.unk58, &pl2->act.unk34, &o->actor.unk34);
                    VSCALE(&pl2->act.unk58, 0.18);
                    pl2->act.unk58.y += 6.0f;
                    func_80162B60(&pl2->act);
                    pl2->act.unkAC.w = 0.4f;
                    pl2->unk2C->unk6C = 1.0f;
                    o->actor.unkD4->unk30 = 0x14;
                    o->actor.unkD4->unk00--;
                    func_80178134(0x63, &pl1->act.unk34, 0xB4, 0xC8);
                } else {
                    func_80178134(0x79, &pl1->act.unk34, 0xDC, 0x3C);
                }
            }
        }
    }
    if (o->ai.unk19E != 0 && (D_802004E0 & 1)) {
        sp30.x = 80.0f;
        sp30.y = -100.0f;
        sp30.z = 0.0f;
        func_801490AC(&sp30, &sp30, D_801F0224);
        sp40.x = 0.0f;
        sp40.y = -20.0f;
        sp40.z = 0.0f;
        VADD(&sp30, &sp30, &o->actor.unk34);
        VADD(&sp40, &o->actor.unk58, &sp40);
        D_801F0224 += 0.4;
        p = func_801B66D4(0x15, &sp30, &sp40, 0, 0);
        if (p != NULL) {
            c = func_80147000(5);
            p->unk105 = D_801F020C[c][0];
            p->unk106 = D_801F020C[c][1];
            p->unk107 = D_801F020C[c][2];
            p->unk114 *= 5;
            p->unk116 *= 5;
            p->unk100 *= 5;
            p->unk102 *= 5;
        }
        sp30.x = -80.0f;
        sp30.y = -100.0f;
        sp30.z = 0.0f;
        func_801490AC(&sp30, &sp30, D_801F0224);
        VADD(&sp30, &sp30, &o->actor.unk34);
        p = func_801B66D4(0x15, &sp30, &sp40, 0, 0);
        if (p != NULL) {
            c = func_80147000(5);
            p->unk105 = D_801F020C[c][0];
            p->unk106 = D_801F020C[c][1];
            p->unk107 = D_801F020C[c][2];
            p->unk114 *= 5;
            p->unk116 *= 5;
            p->unk100 *= 5;
            p->unk102 *= 5;
        }
    }
    if (o->ai.unk188 != 0) {
        o->ai.unk194 = 3;
        if (o->ai.unk188 <= D_801F021C) {
            if (o->ai.unk188 >= 0x8D) {
                o->ai.unk18C = 5.0f;
                o->unk2C8[0].unk04 = MAX(0x14, o->unk2C8[0].unk04 - 2);
                o->actor.unk28 |= 0x1000000;
                sp30.x = o->actor.unk34.x;
                sp30.y = 2000.0f;
                sp30.z = o->actor.unk34.z;
                func_80193298(o, &sp30, 100.0f, 2);
            } else {
                o->unk2C8[0].unk04 = MIN(o->unk2C8[0].unk04 + 2, 0xA0);
                o->actor.unkD0->unk04 = 10.0f;
                o->actor.unk28 &= ~0x1000000;
                sp30.x = o->actor.unk34.x;
                sp30.y = 350.0f;
                sp30.z = o->actor.unk34.z;
                if (func_80193298(o, &sp30, 100.0f, 2)) {
                    o->ai.unk188 = 1;
                }
                D_8029F14C = 0;
            }
        }
        o->ai.unk188--;
        if (o->ai.unk188 == 0) {
            o->actor.unkD0->unk04 = 5.0f;
        }
    }
    if (o->ai.unk188 >= 0x3C) {
        return;
    }
    if (o->ai.unk194 != 0) {
        VSUB(&sp30, &D_802902D8.unk34, &o->actor.unk34);
        o->actor.unk84.y = func_801496C8(func_80147460(sp30.x, sp30.z));
    }
    if (D_801E7530[0].unk12 != 0) {
        return;
    }
    switch (o->actor.unkDC->unk02) {
    case 5:
    case 6:
        if (o->actor.unkDC->unk08 == 1) {
            if ((o->actor.unkD4->unk00 == 1 && (D_802004E0 & 1) == 0) || o->actor.unkDC->unk0C == 0.0f || (D_802004E0 % 20 == 0 && func_80147000(0x32) < 0x28)) {
                o->actor.unkDC->unk08 = 0;
                if (o->actor.unkD4->unk00 == 1 || func_80147000(10) < 5) {
                    o->ai.unk1A5 = 0;
                    if (o->actor.unkD4->unk00 == 1 && o->ai.unk18C == 0.0f) {
                        func_80133998(o, 0xB, 0, 0.0f < o->actor.unkDC->unk0C, 0.0f);
                        func_80133998(o, func_80147000(2) + 5, 1, 1, 0.0f);
                    } else {
                        if (o->ai.unk18C != 0.0f) {
                            o->ai.unk18C -= 1.0f;
                        }
                        func_80133998(o, 0xC, 0, 0.0f < o->actor.unkDC->unk0C, 0.0f);
                        if (o->actor.unkD4->unk00 >= 2 && func_80147000(10) < 6) {
                            func_80133998(o, func_80147000(2) + 5, 1, 1, 0.0f);
                        }
                    }
                } else if (func_80147000(10) < 5 && D_8029F140[0] != 0 && D_8029F140[1] != 0) {
                    func_80133998(o, 0xA, 0, 0.0f < o->actor.unkDC->unk0C, 0.0f);
                    func_80133998(o, func_80147000(2) + 5, 1, 1, 0.0f);
                } else {
                    if (D_8029F140[0] != 0) {
                        func_80133998(o, 0, 0, 0.0f < o->actor.unkDC->unk0C, 0.0f);
                    }
                    if (D_8029F140[1] != 0) {
                        func_80133998(o, 1, 0, 0.0f < o->actor.unkDC->unk0C || D_8029F140[0] != 0, 0.0f);
                    }
                    func_80133998(o, func_80147000(2) + 5, 1, 1, 0.0f);
                }
            }
        }
        break;
    case 11:
        if (func_801A2944(178.0f, o)) {
            func_80178134(0x78, &o->actor.unk34, 0x8C, 0x32);
        }
        if (func_801A2944(210.0f, o)) {
            func_80178134(0x78, &o->actor.unk34, 0x8C, 0x32);
            o->ai.unk188 = D_801F021C + 1;
        }
        if (func_801A2944(198.0f, o) && D_8029F154 + 5 < D_802004E0) {
            D_8029F154 = D_802004E0;
            o->ai.unk1A4 = 2;
            func_801A9054(o, 0x1C, 0);
            func_80178134(0x5D, &o->actor.unk34, 0x8C, 0x32);
        }
        break;
    case 12:
        if (func_801A2944(156.0f, o) && D_8029F154 + 5 < D_802004E0) {
            D_8029F154 = D_802004E0;
            o->ai.unk1A4 = 1;
            func_801A9054(o, 0x1B, 0);
            func_80178134(0x54, &o->actor.unk34, 0x8C, 0x32);
        }
        if (o->actor.unkDC->unk10 == -1) {
            if (o->actor.unkDC->unk04 == 0xD || 175.5 <= o->actor.unkDC->unk4C) {
                o->actor.unkDC->unk02 = 5;
                o->actor.unkDC->unk0C = 0.0f;
                o->actor.unkDC->unk08 = 1;
            }
        }
        break;
    case 10:
        if (func_801A2944(65.0f, o) && D_8029F154 + 5 < D_802004E0) {
            D_8029F154 = D_802004E0;
            if (D_8029F140[0] != 0 && D_8029F140[1] != 0) {
                o->ai.unk1A4 = 2;
                o->ai.unk1A5 = 0;
            } else {
                o->ai.unk1A4 = 1;
                if (D_8029F140[0] != 0) {
                    o->ai.unk1A5 = 0;
                } else {
                    o->ai.unk1A5 = 1;
                }
            }
            func_801A9054(o, 0x1A, 0);
            func_80178134(0x6A, &o->actor.unk34, 0xFA, 0x50);
        }
        break;
    case 0:
        if (func_801A2944(93.0f, o) && D_8029F154 + 5 < D_802004E0) {
            D_8029F154 = D_802004E0;
            if (D_8029F140[0] != 0) {
                o->ai.unk1A4 = 1;
                o->ai.unk1A5 = 0;
                func_801A9054(o, 0x1A, 0);
                func_80178134(0x6A, &o->actor.unk34, 0x8C, 0x50);
            }
        }
        break;
    case 1:
        if (func_801A2944(121.0f, o) && D_8029F154 + 5 < D_802004E0) {
            D_8029F154 = D_802004E0;
            if (D_8029F140[1] != 0) {
                o->ai.unk1A4 = 1;
                o->ai.unk1A5 = 1;
                func_801A9054(o, 0x1A, 0);
                func_80178134(0x6A, &o->actor.unk34, 0x8C, 0x50);
            }
        }
        break;
    }
}

extern f32 D_801F01FC;
extern f32 D_801F0200;

/* Two particles of kind 12 with velocity `vel`, one from each side of the
 * enemy: the offset (+-D_801F01FC, D_801F0200, 4) turned by its orientation.
 * Each has flag 0x800000 cleared and its three sizes jittered by the same
 * -55..54.
 *
 * The jitter is a float variable ($f6, converted once and added three
 * times); the first two sizes are signed (a bare trunc.w.s), the third
 * unsigned (cc1's compare against 2147483648.0f, pooled once per block). */
void func_801A5EDC(Unk300 *o, Vec3f *vel) {
    Vec3f sp18;
    Pcl *p;
    f32 r;

    sp18.x = D_801F01FC;
    sp18.y = D_801F0200;
    sp18.z = 4.0f;
    func_801499A0(&sp18, &sp18, &o->actor.unk9C);
    sp18.x += o->actor.unk34.x;
    sp18.y += o->actor.unk34.y;
    sp18.z += o->actor.unk34.z;
    p = func_801B66D4(0xC, &sp18, vel, 0, 0);
    if (p != NULL) {
        p->unk28 &= ~0x800000;
        r = func_80147000(0x6E) - 0x37;
        p->unk100 = p->unk100 + r;
        p->unk102 = p->unk102 + r;
        p->unk114 = p->unk114 + r;
    }
    sp18.x = -D_801F01FC;
    sp18.y = D_801F0200;
    sp18.z = 4.0f;
    func_801499A0(&sp18, &sp18, &o->actor.unk9C);
    sp18.x += o->actor.unk34.x;
    sp18.y += o->actor.unk34.y;
    sp18.z += o->actor.unk34.z;
    p = func_801B66D4(0xC, &sp18, vel, 0, 0);
    if (p != NULL) {
        p->unk28 &= ~0x800000;
        r = func_80147000(0x6E) - 0x37;
        p->unk100 = p->unk100 + r;
        p->unk102 = p->unk102 + r;
        p->unk114 = p->unk114 + r;
    }
}

/*
 * func_801A6170 - FULL MATCH (413/413 words, modulo relocs), last function of
 * the object.  Span/launch state machine: allocates the span list on entry
 * (sprintf of the level name -> func_80139CA0 -> func_80152220), decays and
 * grows span elements through the SpanList/SpanElem views, and on completion
 * hands the stage's PairAC pair to func_801785E0.
 *
 * The matching decisions worth documenting:
 *
 *  - The level is read as the member D_801E7530[0].unk01, not as a scalar
 *    global: the selector load must stay pinned AFTER the o->unk26C = 1
 *    store, exactly as the ROM's sw-then-lb, and only a MEM_IN_STRUCT_P load
 *    is (a bare `s8` floats up into the load-delay slot: lb, sw, sltiu).
 *  - The case-7 do-while re-tests the seven constants in the ROM's order; six
 *    are hoisted into $f20..$f30 and the seventh, for which no call-saved FP
 *    register is left, into $s1 as its bit pattern (lui 0x40E0, then mtc1
 *    inside the loop), which is why the pool has no second 7.0f.
 *  - `D_802004E0 % 20 == o->unkD4->unk02` keeps the remainder form (the %
 *    feeds a sltiu/div sequence; see the sibling func_801A297C note for the
 *    ==0 variant that folds).
 *  - The four stores at the end are to the current port's controller
 *    record: button 1 is made to read as not pressed, not down, to be
 *    ignored until let go, and last pressed 999999 frames ago.
 */
void func_801A6170(Unk300 *o) {
    char sp18[16];
    s32 x;
    s32 i;
    s32 q;
    SpanList *p;

    if (D_802004E0 == 0) {
        D_8029F160 = 0;
        o->ai.unk188 = 0;
        sprintf(sp18, "HubChick%d", func_801A67E4() + 1);
        D_8029F15C = func_80152220(o->actor.unkC8->unk0C, func_80139CA0(sp18));
    }

    x = func_801A67E4();

    if (D_8029F160 != 0 && --D_8029F160 == 0) {
        p = D_8029F15C;
        for (i = 0; i < p->unk10; i++) {
            p->unk20[i].unk04 -= 20.0f;
        }
    }

    if (o->ai.unk188 == 0) {
        if (D_802004E0 % 20 == o->actor.unkD4->unk02) {
            if (func_80147000(100) < 5) {
                func_80178134((s16)(x + 0x6B), &o->actor.unk34, 0x3C, 0x80);
                D_8029F160 = D_801F0228[x];
                p = D_8029F15C;
                for (i = 0; i < p->unk10; i++) {
                    p->unk20[i].unk04 += 20.0f;
                }
            }
        }
    }

    if (o->ai.unk188 == 0) {
        if (D_801FAA90[D_80202218].unk036[1] != 0) {
            if (func_80148EBC(&D_802902D8.unk34, &o->actor.unkD8->unk58[0].unk00) < 6400.0f) {
                o->ai.unk188 = 1;
                switch (D_801E7530[0].unk01) {
                case 0: o->ai.unk18C = 7.0f; break;
                case 1: o->ai.unk18C = 10.0f; break;
                case 2: o->ai.unk18C = 11.0f; break;
                case 3: o->ai.unk18C = 13.0f; break;
                case 4: o->ai.unk18C = 20.0f; break;
                case 5: o->ai.unk18C = 21.0f; break;
                case 6: o->ai.unk18C = 5.0f; break;
                case 7:
                    do {
                        o->ai.unk18C = (f32) func_80147000(0x1A);
                    } while (o->ai.unk18C == 7.0f ||
                             o->ai.unk18C == 10.0f ||
                             o->ai.unk18C == 11.0f ||
                             o->ai.unk18C == 13.0f ||
                             o->ai.unk18C == 20.0f ||
                             o->ai.unk18C == 21.0f ||
                             o->ai.unk18C == 5.0f);
                    break;
                }
                D_801FAA90[D_80202218].unk036[1] = 0;
                D_801FAA90[D_80202218].unk01A[1] = 0;
                D_801FAA90[D_80202218].unk060[1] = 1;
                D_801FAA90[D_80202218].unk0E0[1] = 0xF423F;
                D_80290188[3] = 3;
                D_80284DC0[2].unk00 = 0x800;
            }
        }
    }

    if (o->ai.unk188 != 0) {
        o->ai.unk188 = o->ai.unk188 + 1;
        if (o->ai.unk188 % 15 == 2) {
            p = D_8029F15C;
            for (i = 0; i < p->unk10; i++) {
                p->unk20[i].unk04 += 20.0f;
            }
        }
        q = o->ai.unk188 / 15;
        if (o->ai.unk188 % 15 == 3) {
            D_8029F158 = q;
            x = D_801F21DC[(s32) o->ai.unk18C].unk[q];
            func_801785E0(&o->unk2C8[0], D_801F21AC[x].unkAC, 0x64, &o->actor.unk34,
                          D_801F21AC[x].unkAE);
            p = D_8029F15C;
            for (i = 0; i < p->unk10; i++) {
                p->unk20[i].unk04 -= 20.0f;
            }
        }
        if (o->ai.unk188 % 15 == 14) {
            if (D_8029F158 == 7) {
                o->ai.unk188 = 0;
            }
            func_80178704(&o->unk2C8[0]);
        }
    }
}

s32 func_801A67E4(void) {
    if (D_801E7530[0].unk01 >= 0) {
        if (D_801E7530[0].unk01 < 3) {
            return 2;
        }
        if (D_801E7530[0].unk01 < 5) {
            return 1;
        }
    }
    return 0;
}

/* The run's last word, 0x0002178A at 0x8010B0DC: debris between
 * func_801A6170's last 20.0f and the next object's "$Revision:" pair.  Nothing
 * reads it; it has a symbol of its own (linker_scripts/symbol_addrs.txt) so it
 * does not ride on a literal. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_8019A990/D_8010B0DC.s")
