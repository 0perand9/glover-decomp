/*
 * code_80191120 -- vram 0x80191120-0x80197360, 35 functions, 25152 bytes.
 *
 * Object 5 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 41, ROM 0xAA50..0xB480
 * (vram 0x80109A50..0x8010A480), and glover.yaml declares it as this file's
 * `.rodata` subsegment, cut pair to pair.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.  The run opens with the pair and
 * the 55 model file names the .data table D_801F00A8 points at (0x80109A74..
 * 0x80109D04, referenced by no code), then holds each function's literals in
 * function order: strings are cc1's (one copy per file, in the chunk of the
 * first function that names it), floats and doubles were pooled by the period
 * assembler in first-use order with no alignment and no merging, which is why
 * most of the doubles sit at 4 mod 8.  So the C writes plain literals.
 *
 * LOWER SEAM 0x80191120.  FILL -- "ackfail@stdi" at 0x80191114.
 *
 * UPPER SEAM 0x80197360.  PAD -- two zero words at 0x80197358 and 0x8019735C. This is NOT
  check_boundaries' SLOT case: func_801971A8's "jr $ra" is at
  0x80197354 and its delay slot is the nop at 0x80197358, so the word at
  0x8019735C is a second zero word that no delay slot can account for.
  check_boundaries.py: PAD, proof.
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
 */

#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* A base point and a per-axis random range, copied out of Unk300 as one
 * 24-byte struct assignment (func_80193C2C's four-then-two lw/sw block move). */
typedef struct Spread {
    /* 0x00 */ Vec3f base;
    /* 0x0C */ Vec3f range;
} Spread;

/* The instruction an enemy is carrying out: the 0x48-byte record at
 * Unk300+0xE4 that func_80197794 copies the selected program step into
 * (src/code_80197360.c, which has the size from that copy and calls it Instr
 * too).  The base is the ROM's: func_8019418C and its three siblings hold
 * o+0xE4 in a register (`addiu $s2,$s1,0xE4`) and read +4/+8/+0xC, +0x1C and
 * +0x28 off it.
 *
 * +4..+0x1F are the operands, and each kind of instruction reads them its own
 * way: func_80193C2C copies +4..+0x1B out as one 24-byte Spread and converts
 * the word at +0x1C from int to float, func_8019418C adds +4/+8/+0xC to a
 * position and hands +0x1C on as a float, func_80193988 tests bits of the
 * word at +4.  The unions say that and no more; the members are named for
 * the functions that read them, not for instruction kinds. */
typedef struct Instr {
    /* 0x00 */ s16 unk00;
    /* 0x02 */ s16 unk02;
    /* 0x04 */ union {
                   Spread area;
                   Vec3f  ofs;
                   s32    flags;
               } unk04;
    /* 0x1C */ union {
                   s32 i;
                   f32 f;
               } unk1C;
    /* 0x20 */ u8  pad20[0x8];
    /* 0x28 */ s32 unk28;
    /* 0x2C */ u8  pad2C[0x1C];
} Instr; /* 0x48 */

/* An enemy's own state: the 0x1E4 bytes behind the actor record in each
 * 0x300-byte element of D_802996E8 (two sound slots follow it and close the
 * record; see Unk300).  That it is an object of its own, and
 * where it starts, is the ROM's: func_80194548 holds o+0xE4 in $s3 and
 * reads +0x178, +0x17C and +0x188 off it, beside a second register with the
 * same address for the instruction at its head.  src/code_80197360.c reaches
 * the same members from the same base (its NmeCfg) and the offsets and names
 * here follow that file's; each member's offset in the whole record is in
 * brackets, since that is what a `0x25C($s0)` in the ROM shows.
 *
 * Only the members this file's matched functions touch are named.  unkEC is
 * the third of three instruction tables (src/code_80197360.c: normal at
 * +0x4C, conditional at +0xC4, attack at +0xEC, their counts at +0x166 /
 * +0x168 / +0x16A); unk1AC is a box (func_80148F10's `Box` in
 * src/code_80147000.c, the same pair of vectors as Spread). */
typedef struct NmeAi {
    /* 0x000 [0x0E4] */ Instr instr;
    /* 0x048 [0x12C] */ s32   unk48;
    /* 0x04C [0x130] */ u8    unk4C[0xA0];
    /* 0x0EC [0x1D0] */ u8    unkEC[0x78];
    /* 0x164 [0x248] */ s16   unk164;
    /* 0x166 [0x24A] */ s16   unk166;
    /* 0x168 [0x24C] */ s16   unk168;
    /* 0x16A [0x24E] */ s16   unk16A;
    /* 0x16C [0x250] */ void *unk16C;
    /* 0x170 [0x254] */ u8    unk170;
    /* 0x171 [0x255] */ u8    unk171;
    /* 0x172 [0x256] */ u8    pad172[0x2];
    /* 0x174 [0x258] */ s32   unk174;
    /* 0x178 [0x25C] */ s32   unk178;
    /* 0x17C [0x260] */ Vec3f unk17C;
    /* 0x188 [0x26C] */ s32   unk188;
    /* 0x18C [0x270] */ f32   unk18C;
    /* 0x190 [0x274] */ f32   unk190;
    /* 0x194 [0x278] */ s16   unk194;   /* typed at func_801963AC's demand
                                           (sh $v0,0x278) */
    /* 0x196 [0x27A] */ s16   unk196;
    /* 0x198 [0x27C] */ s32   unk198;
    /* 0x19C [0x280] */ s16   unk19C;
    /* 0x19E [0x282] */ s16   unk19E;
    /* 0x1A0 [0x284] */ f32   unk1A0;
    /* 0x1A4 [0x288] */ u8    unk1A4;
    /* 0x1A5 [0x289] */ u8    unk1A5;
    /* 0x1A6 [0x28A] */ u8    pad1A6[0x2];
    /* 0x1A8 [0x28C] */ f32   unk1A8;
    /* 0x1AC [0x290] */ Spread unk1AC;
    /* 0x1C4 [0x2A8] */ f32   unk1C4;
    /* 0x1C8 [0x2AC] */ f32   unk1C8;
    /* 0x1CC [0x2B0] */ f32   unk1CC;
    /* 0x1D0 [0x2B4] */ s16   unk1D0[3];
    /* 0x1D6 [0x2BA] */ u8    pad1D6[0x2];
    /* 0x1D8 [0x2BC] */ Vec3f unk1D8;
} NmeAi; /* 0x1E4 */

/* The sub-objects Unk300's pointer block reaches, same partial recovery as
 * src/code_8019A990.c's.  They are the actor record's (include/structs.h
 * declares the tags and says which hangs where), so each is defined under
 * its tag and the two actors D_802902D8 and D_8029F978 reach the same types.
 * ActBeh is 0x50 bytes: func_80195CD4 below sets
 * unkD0 = &D_801ED8F0[i] and the ROM's index math is i*5*16. */

/* A surface an actor is touching: its normal first (src/code_80165340.c
 * has more of it). */
typedef struct Plane {
    /* 0x00 */ Vec3f unk00;
} Plane;

/* "ActCol": the four surfaces touched, then eight 0x24-byte collision
 * records and a count of the ones in use at 0x18B.  The records are
 * src/code_80165340.c's `Hit` and start at 0x58 with a position:
 * func_80195224 copies record 1's whole (three words from +0x7C), and the
 * giv func_8019655C walks them with steps 0x24.  Eight is what fits below
 * the next named member; the ROM does not state the number.
 *
 * `flags` is SIGNED.  func_801919F4 clears bit 0x20 of it in thirteen places
 * and the four cases that do it more than once keep the mask in a register
 * (`addiu $a0,$zero,-0x21` at 0x80191C10, then `and $v0,$v0,$a0` at
 * 0x80191C14 and 0x80191C34).  That is a short's `&= ~0x20`: the AND is
 * widened with the constant -33 and cse shares it; where there is one use
 * combine narrows it to `andi 0xFFDF` (0x80191C68).  As a u16 the tree is
 * already `& 0xFFDF` and every site is an andi (that function is then 1376
 * words for 1380).  Loads are `lhu` either way. */
typedef struct Hit {
    /* 0x00 */ Vec3f unk00;
    /* 0x0C */ u8    pad0C[0xC];
    /* 0x18 */ f32   unk18;
    /* 0x1C */ f32   unk1C;
    /* 0x20 */ u8    unk20;
    /* 0x21 */ u8    unk21;
    /* 0x22 */ s16   flags;
} Hit; /* 0x24 */

typedef struct ActCol {
    /* 0x000 */ struct Plane *unk000[4];   /* as in src/code_80165340.c's view */
    /* 0x010 */ u8  pad010[0x48];
    /* 0x058 */ Hit unk058[8];
    /* 0x178 */ u8  pad178[0x10];
    /* 0x188 */ u8  unk188;
    /* 0x189 */ u8  pad189[0x2];
    /* 0x18B */ u8  count;
} UnkD8;

/* The record an enemy's unkDC points to; only its
 * +0x08 word is ever written (func_801963AC's 0x29 block, via the sw pair at
 * 0xDC/0xE0), and the 8-byte lead-in before it is forced by that store's
 * address, exactly as UnkC8/ActBeh/ActStats/UnkD8 are typed by their own accessors. */

/* func_8019149C's tree node -- a different object from Unk300: it is walked
 * recursively through two child pointers and has an inline array of element
 * pointers between them. */
/* Both sizes come from func_80191120's own allocate-and-copy: it asks
 * func_8013FCDC for 0x40 bytes and copies 0x40, and 0x18 for each element.
 * The 4-byte padding member is what keeps Prim word-ALIGNED -- declared as a
 * bare u8[0x18] the struct's alignment is 1 and cc1 copies it with
 * lwl/lwr/swl/swr pairs, twelve instructions too many. */
typedef struct PrimObj {
    /* 0x00 */ u8    pad00[0xC];
    /* 0x0C */ Vec3f unk0C;
} PrimObj;

typedef struct Prim {
    /* 0x00 */ u8   pad00[0x4];
    /* 0x04 */ PrimObj *unk04;
    /* 0x08 */ u8   pad08[0x10];
} Prim;

typedef struct MeshNode {
    /* 0x00 */ u8   pad00[0x28];
    /* 0x28 */ s32  count;
    /* 0x2C */ Prim *unk2C[1];  /* an array for func_80191120's `pp = unk2C`;
                                   one element, because +0x32 is a word of
                                   its own (func_801919F4, 0x80192EA4) */
    /* 0x30 */ u8   pad30[0x2];
    /* 0x32 */ u16  unk32;      /* u16 or s16: lhu/ori/sh either way */
    /* 0x34 */ struct MeshNode *unk34;
    /* 0x38 */ struct MeshNode *unk38;
    /* 0x3C */ struct Hit *unk3C;   /* the collision record that follows
                                       this node (func_801919F4) */
} MeshNode;

typedef struct ActSkel {
    /* 0x00 */ u8 pad00[0xC];
    /* 0x0C */ MeshNode *unk0C;
} UnkC8;

/* The object this file is mostly about.  Its name and its size come from
 * src/code_80182090.c, which already declares the global array
 * "extern Unk300 D_802996E8[]" and the prototype
 * "func_80197794(Unk300 *, s32, s32)" -- one of the calls made from this
 * object's func_801A28AC neighbour.  0x300 bytes; only the fields the
 * decompiled functions below touch are named.  src/code_80197360.c recovered
 * an overlapping subset of the same layout under the local name ObjK. */
typedef struct Unk300 {
    /* 0x000 */ u8   pad000[0x20];
    /* 0x020 */ s16  unk020;
    /* 0x022 */ s8   unk022;
    /* 0x023 */ u8   pad023[0x5];
    /* 0x028 */ u32  unk028;
    /* 0x02C */ struct Unk300 *unk02C;  /* Actor's unk2C; types 36 and 37
                                           point it at enemy 0 and enemy 1 */
    /* 0x030 */ f32  unk030;
    /* 0x034 */ Vec3f unk034;
    /* 0x040 */ u8   pad040[0x18];
    /* 0x058 */ Vec3f unk058;   /* velocity; func_80192F84 copies it whole */
    /* 0x064 */ u8   pad064[0xC];
    /* 0x070 */ f32  unk070;
    /* 0x074 */ f32  unk074;
    /* 0x078 */ Vec3f unk078;   /* an aggregate: func_80194D30 copies it out
                                   as three words (0x80194EF8) */
    /* 0x084 */ Vec3f unk084;
    /* 0x090 */ f32  unk090[0x3];
    /* 0x09C */ Quat unk09C;
    /* 0x0AC */ Quat unk0AC;
    /* 0x0BC */ f32  unkBC;
    /* 0x0C0 */ f32  unkC0;
    /* 0x0C4 */ f32  unkC4;
    /* 0x0C8 */ UnkC8 *unkC8;
    /* 0x0CC */ ActShad *unkCC;
    /* 0x0D0 */ ActBeh *unkD0;
    /* 0x0D4 */ ActStats *unkD4;
    /* 0x0D8 */ UnkD8 *unkD8;
    /* 0x0DC */ ActAnim *unkDC;   /* typed at func_801963AC's demand: it stores
                                   0 through ->unk08 (sw $zero,0xDC /
                                   sw $v1,0xE0 pair form) */
    /* 0x0E0 */ u8   pad0E0[4];
    /* 0x0E4 */ NmeAi unkE4;
    /* 0x2C8 */ SfxSlot unk2C8[2];  /* NOT inside unkE4: func_80194FE8
                                       anchors its addresses on
                                       &D_802996E8[0].unk2C8 itself (lui/addiu
                                       0x802999B0); as a member of the struct
                                       at +0xE4 the anchor is +0xE4 and seven
                                       words differ */
} Unk300;

/* The 0x5AC-byte object at 0x8028FBD8, whose base and extent
 * src/code_80165340.c derives (func_801758D0 zeroes exactly that).  Only the
 * members this file reads are named; 0x802900C8 is +0x4F0. */
typedef struct Unk5AC {
    /* 0x000 */ s16    unk00;
    /* 0x002 */ u8     pad002[0x14];
    /* 0x016 */ s16    unk16;
    /* 0x018 */ u8     pad018[0x6];
    /* 0x01E */ s16    unk1E;
    /* 0x020 */ u8     pad020[0x3];
    /* 0x023 */ u8     unk23;
    /* 0x024 */ u8     pad024[0x4CC];
    /* 0x4F0 */ Actor *unk4F0;
    /* 0x4F4 */ Vec3f  unk4F4;
    /* 0x500 */ s16    unk500;
    /* 0x502 */ s16    unk502;
    /* 0x504 */ u8     pad504[0x42];
    /* 0x546 */ s16    unk546;
    /* 0x548 */ u8     pad548[0x64];
} Unk5AC;

/* The object at 0x8028F9C8 (src/code_80165340.c derives its start and calls
 * it Eye; src/code_8011AB30.c bases the same storage at 0x8028FA00).  The
 * two pointers func_80194D30 retargets are what it follows: a position and a
 * velocity. */
typedef struct Eye {
    /* 0x000 */ u8     pad000[0x100];
    /* 0x100 */ Vec3f *unk100;
    /* 0x104 */ u8     pad104[0x4];
    /* 0x108 */ Vec3f *unk108;
    /* 0x10C */ u8     pad10C[0x70];
} Eye;
extern Eye D_8028F9C8;

extern u8 D_802996A8[59];
extern Unk300 D_802996E8[];
/* The object at 0x8029F468 (src/code_80165340.c has the three results that
 * put it together, and the caveat about its first word).  Only the members
 * this file reads are named; both lie in 0x8029F46C..0x8029F487, the part
 * src/code_801AE510.c shows to be one object by its store order (its
 * `Party`, based at 0x8029F46C).  unk04 is the enemy the player is holding
 * on to, if any. */
typedef struct Unk164 {
    /* 0x000 */ s32   unk00;
    /* 0x004 */ Unk300 *unk04;
    /* 0x008 */ Vec3f unk08;
    /* 0x014 */ s16   unk14;
    /* 0x016 */ s16   unk16;
    /* 0x018 */ u8    pad018[0x6];
    /* 0x01E */ s8    unk1E;
    /* 0x01F */ s8    unk1F;
    /* 0x020 */ u8    pad020[0xF0];
    /* 0x110 */ Vec3f unk110;
    /* 0x11C */ u8    pad11C[0x48];
} Unk164;

extern Unk5AC D_8028FBD8;
extern Unk164 D_8029F468;
extern ActBeh D_801ED8F0[];

/* "UniqAct" and "UniqSpr", func_80191120's two allocation tags.  They are
 * externs only while func_80191284, which open-codes func_80191120 and so
 * names them too, is still assembly: its migrated .s carries the two strings
 * (function_owner entries in linker_scripts/symbol_addrs.txt). */
extern char D_80109D04[];
extern char D_80109D0C[];

extern s32   func_80148F10(Spread *box, Vec3f *p);
extern s32   func_80160E80(Unk300 *o, Vec3f *pos, f32 arg2);
extern s32   func_80193298(Unk300 *o, Vec3f *pos, f32 arg2, s32 flags);
extern s32   func_801936CC(Unk300 *o, Vec3f *pos, f32 arg2, s32 flags);
extern f32   sqrtf(f32 x);
extern void  func_80142928(Unk300 *o, u8 *name, f32 x, f32 y, f32 z, s32 arg5);

extern u8   *D_801F00A8[];
extern Actor D_802902D8;
extern Actor D_8029F978;

extern void  func_8016049C(Unk300 *o, f32 a, f32 b);

extern s32  sprintf(void *buf, void *fmt, ...);
/* arg4 is an f32; src/code_8019A990.c's func_8019B658 proves it by passing a
 * pooled float constant there.  Every call in this file passes zero, and
 * gcc 2.7's movsf stores a CONST_DOUBLE 0.0 to memory as `sw $0`, so the bytes
 * are the same either way here.  arg2 and arg3 are u8: see func_80193988. */
extern void func_80133998(void *arg0, s32 arg1, u8 arg2, u8 arg3, f32 arg4);
extern void func_801B70F8(Vec3f *pos, s32 arg1, f32 arg2, f32 arg3);
extern struct Pcl *func_801B66D4(s32 arg0, Vec3f *arg1, Vec3f *arg2, s32 arg3, s32 arg4);
extern f32   D_801F01A0;
extern Vec3f D_801ED3C4;
extern void func_801A9054(Unk300 *o, s32 arg1, s32 arg2);
extern void func_80178760(SfxSlot *s);
extern void func_8014932C(Vec3f *a, Vec3f *b);
extern void func_80178704(SfxSlot *s);
void func_80195794(Unk300 *o);
extern void func_8019A47C(Unk300 *o);
extern s32  func_80139CA0(u8 *name);
extern void func_80151FD0(UnkC8 **dst, s32 handle, u8 *name, s32 arg3);
extern void func_801B7764(Vec3f *pos, s32 arg1, s32 arg2);
extern f32  D_801EEB58;
extern f32  D_801F00A0;
extern UnkC8 *D_802996E4;
void func_80195CD4(Unk300 *o, s32 idx);
f32 func_8019655C(Unk300 *o);
extern f32  func_8015B524(Vec3f *pos, void **arg1, void **arg2, UnkD8 *col);
/* Twelve bytes per enemy type, from 0x801EFDE4: the flags its unk198 starts
 * with (func_801919F4 reads the word at 0x801EFDE4 off type*12: the
 * `lui $at` / `lw $v0,%lo(D_801EFDE4)($at)` pairs at 0x80191B3C and
 * 0x80191B5C), its scale (func_80191794 and func_80195794 read
 * the float at 0x801EFDE8 the same way) and a word func_80195D50 hands to
 * func_8018E260 when one dies (0x801EFDEC).  Three addresses one stride
 * apart, so one table of three-member records. */
typedef struct NmeType {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ f32 scale;
    /* 0x08 */ s32 unk08;
} NmeType;
extern NmeType D_801EFDE4[];

/* The collectible an enemy leaves behind and the group it is put in, as
 * src/code_80182090.c's func_80184FC0 builds them from a level script (same
 * two allocation sizes, 0xB0 "Garib" and 0xD8 "GaribGp%d"; same members).
 * The group opens with the list func_8018B3FC / func_8018B48C work on
 * (src/code_8018B310.c). */
typedef struct WidgetDesc {
    /* 0x00 */ u8  pad00[0xC];
    /* 0x0C */ u16 unk0C;
    /* 0x0E */ u16 unk0E;
} WidgetDesc; /* 0x10 */

typedef struct Garib {
    /* 0x00 */ u8    pad00[0x8];
    /* 0x08 */ f32   unk08;
    /* 0x0C */ u8    pad0C;
    /* 0x0D */ s8    unk0D;
    /* 0x0E */ u8    unk0E;
    /* 0x0F */ u8    unk0F;
    /* 0x10 */ f32   unk10;
    /* 0x14 */ f32   unk14;
    /* 0x18 */ u8    unk18[8];
    /* 0x20 */ WidgetDesc *unk20;
    /* 0x24 */ Vec3f unk24;
    /* 0x30 */ u8    pad30[0x5];
    /* 0x35 */ u8    unk35;
    /* 0x36 */ u8    unk36;
    /* 0x37 */ u8    unk37;
    /* 0x38 */ u8    pad38;
    /* 0x39 */ u8    unk39;
    /* 0x3A */ s8    unk3A;
    /* 0x3B */ s8    unk3B;
    /* 0x3C */ u8    pad3C[0x14];
    /* 0x50 */ f32   unk50;
    /* 0x54 */ void *unk54;
    /* 0x58 */ u8    pad58[0x58];
} Garib; /* 0xB0 */

typedef struct GaribGp {
    /* 0x00 */ u8    pad00[0x8];
    /* 0x08 */ u8    unk08[0xB8];
    /* 0xC0 */ Vec3f unkC0;
    /* 0xCC */ f32   unkCC;
    /* 0xD0 */ u8    unkD0;
    /* 0xD1 */ u8    unkD1;
    /* 0xD2 */ u8    padD2[0x6];
} GaribGp; /* 0xD8 */

/* What func_801B66D4 returns: a particle.  Members as func_80195D50 touches
 * them. */
typedef struct Pcl {
    /* 0x000 */ u8    pad000[0x24];
    /* 0x024 */ s16   unk24;
    /* 0x026 */ u8    pad026[0x2];
    /* 0x028 */ s32   unk28;
    /* 0x02C */ u8    pad02C[0x2C];
    /* 0x058 */ Vec3f unk58;
    /* 0x064 */ u8    pad064[0xC];
    /* 0x070 */ f32   unk70;
    /* 0x074 */ u8    pad074[0x72];
    /* 0x0E6 */ s16   unkE6;
    /* 0x0E8 */ u8    pad0E8[0x18];
    /* 0x100 */ s16   unk100;
    /* 0x102 */ s16   unk102;
    /* 0x104 */ u8    pad104;
    /* 0x105 */ u8    unk105;
    /* 0x106 */ u8    unk106;
    /* 0x107 */ u8    unk107;
    /* 0x108 */ u8    pad108[0xC];
    /* 0x114 */ u16   unk114;
    /* 0x116 */ u16   unk116;
    /* 0x118 */ u8    pad118[0x2];
    /* 0x11A */ s16   unk11A;
    /* 0x11C */ s16   unk11C;
} Pcl;

/* What func_801AA5BC returns (src/code_8011C7F0.c's NodeM). */
typedef struct NodeM {
    /* 0x00 */ u8    pad00[0x2C];
    /* 0x2C */ s16   unk2C;
    /* 0x2E */ u8    pad2E[0xE];
    /* 0x3C */ Vec3f unk3C;
    /* 0x48 */ u8    pad48[0x5C];
    /* 0xA4 */ Quat  unkA4;
} NodeM;

extern GaribGp *D_801EFDD0;
extern WidgetDesc D_801EFD64[];
extern s32 D_80297BEC;
extern f32 D_801F1A6C;
extern void func_8018E260(s32 arg0);
extern void func_8018B3FC(GaribGp *g);
extern void func_8018B47C(void *arg0);
extern void func_8018B48C(GaribGp *gp, Garib *g);
extern void func_8014B7F0(void *self, WidgetDesc *desc, s16 arg2);
extern void func_8014AC1C(void *self, void *after);
extern NodeM *func_801AA5BC(s32 arg0);
extern void func_801A8E54(NodeM *n);
void func_80195224(s32 idx);
extern void func_8015D020(Unk300 *o);
extern void func_801AE0CC(Unk300 *o, s16 arg1);
extern void func_80198C20(Unk300 *o);
void func_801966D8(Unk300 *o);
void func_801971A8(Vec3f *pos);
void func_80196610(Unk300 *o);
/* The 25 words behind D_8028FBD8 (src/code_8011C7F0.c zeroes exactly
 * that). */
extern s32 D_80290188[25];
extern void func_801ADDC4(Unk300 *o, s32 arg1, s32 arg2);
void func_80195D50(Unk300 *o);

/* s32 and not s16: func_80193C2C passes a trunc.w.s result straight into $a0
 * with no sign-extending sll/sra pair, which an s16 parameter would have
 * forced.  src/code_8014A5C0.c and src/code_8019A990.c declare it s16 and
 * match only because their call sites pass constants. */
extern f32  func_80147460(f32 y, f32 x);
extern void func_80133900(Unk300 *o);
extern void func_8015C840(Unk300 *o);
extern void func_801982F0(Unk300 *o);
extern void func_80197794(Unk300 *o, s32 arg1, s32 arg2);
extern void func_801764A8(void);
extern void func_80173F6C(s32 arg0);
extern void func_80167604(s32 arg0);

/* Still assembly in this file. */
extern void func_80191284(Unk300 *o, s32 idx);

void func_801919F4(Unk300 *o, s32 type);
extern MeshNode *func_80152220(MeshNode *arg0, s32 arg1);
extern void func_801785E0(SfxSlot *s, s16 arg1, s16 arg2, Vec3f *arg3, s16 arg4);
extern void func_80162B60(Unk300 *o);
extern s32  func_801A67E4(void);
extern WidgetDesc D_801F02C0;
void func_80191794(Unk300 *o, f32 x, f32 y, f32 z, s32 arg4, f32 arg5, s32 arg6);

/* Defined below; declared here because the inline body it wraps recurses
 * through it. */
void func_8019149C(MeshNode *n);

/* The head of this object's .rodata run (rcsid run 41, ROM 0xAA50..0xB480):
 * the unreferenced "$Revision:" pair every source file in this ROM emits,
 * and behind it the 55 model file names of the table at D_801F00A8, which is
 * this file's initialised data and still lives in the .data blob.  Nothing in
 * .text points at any of it, so splat cannot place it by migration; it has to
 * lead the file's rodata by hand. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_80191120/D_80109A50.s")

/* The deep-copy counterpart of func_8019149C below, and it uses the same
 * "pp = dst->unk2C; pp += i;" two-assignment idiom for the same reason -- see
 * that function's note.  The 0x40-byte "*dst = *src" comes out as a four-word
 * copy loop rather than straight-line code, which is cc1's movstrsi above its
 * unrolling threshold. */
MeshNode *func_80191120(MeshNode *src) {
    MeshNode *dst;
    Prim **pp;
    Prim *q;
    s32 i;

    dst = func_8013FCDC(sizeof(MeshNode), 1, D_80109D04);
    *dst = *src;
    if (src->count != 0) {
        for (i = 0; i < src->count; i++) {
            pp = dst->unk2C;
            pp += i;
            q = func_8013FCDC(sizeof(Prim), 1, D_80109D0C);
            *q = **pp;
            *pp = q;
        }
    }
    if (dst->unk34 != NULL) {
        dst->unk34 = func_80191120(dst->unk34);
    }
    if (dst->unk38 != NULL) {
        dst->unk38 = func_80191120(dst->unk38);
    }
    return dst;
}

/* The do/while with the decrement inside the subscript is required: it is what
 * makes cc1 strength-reduce the subscript into the descending pointer the ROM
 * keeps in $v0, stepped in the branch's delay slot. A for loop, a while loop,
 * a separate walking pointer and "do ...; while (--i >= 0)" all give the
 * indexed "lui $at / addu $at,$at,$v0 / sb $zero,0($at)" instead, 2/9. */
void func_80191260(void) {
    s32 i = 58;

    do {
        D_802996A8[i--] = 0;
    } while (i >= 0);
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80191120/func_80191284.s")

/* Three things here are forced by the ROM rather than chosen.
 *
 * (1) The addressable local `p`.  func_80141720 takes the ADDRESS of a
 * pointer, and the ROM stores the incoming argument to vars+0 once while
 * reading n->count, n->unk34 and n->unk38 straight out of $s2.  Taking
 * `&n` instead makes the parameter addressable, and then every dereference
 * goes through the stack slot -- measured, and it also drops $s2 and the
 * 0x30 frame.  So the original had a second pointer variable, assigned the
 * argument and only ever address-taken.
 *
 * (2) `pp = n->unk2C; pp += i;` and not `pp = &n->unk2C[i]`.  The subscript
 * form expands to n + (i*4 + 44), and loop.c reduces that giv: the .loop dump
 * says "giv at 36 reduced to (reg:SI 90)", which costs a fourth callee-saved
 * register and an `addiu $s3,$s3,4`.  Assigning pp twice per iteration leaves
 * the register set twice in the loop, so it is neither invariant nor a giv,
 * and the ROM's `addiu $s0,$s2,0x2C` / `sll $v0,$s1,2` / `addu $s0,$s0,$v0`
 * comes out.  Four spellings were measured: the subscript form 22/43, a
 * pointer temp `&n->unk2C[i]` 22/43, `n->unk2C + i` 22/43, this one 43/43.
 *
 * (3) The redundant `!= 0` guard ahead of the loop is the ROM's `beqz`
 * above the `for`'s own `blez`.
 *
 * The duplicated `addiu $s0,$s2,0x2C` either side of the loop label is one
 * instruction in the pre-reorg code: reorg stole the loop top into the
 * branch's annulled slot, which is what makes the branch `bnel`. */
/* The body is a separate inline function, and that is forced by the ROM
 * rather than a tidying choice.  func_80191548 below emits this whole body a
 * second time, so it was shared source; and in func_80191548 the ROM loads
 * the node into $s0 and then copies it to $s2, with every body reference
 * going through $s2 and $s0 dying immediately.  That copy is an inlined
 * function's PARAMETER pseudo: writing the body out again with a local
 * `n` coalesces the two and loses it, 57/62.  Called through the helper it is
 * 62/62, and func_8019149C itself stays 43/43 either way.
 *
 * It cannot be `static __inline void func_8019149C()` used directly, because
 * func_80195794 calls func_8019149C out of line four times and gcc 2.7 makes
 * the inline decision per function, not per call site.  So the original had a
 * global recursive entry point wrapping an inline body.  Both names here and
 * the struct names are ours; the ROM carries none. */
static __inline void releaseMeshNode(MeshNode *n) {
    MeshNode *p = n;
    Prim **pp;
    s32 i;

    if (n->count != 0) {
        for (i = 0; i < n->count; i++) {
            pp = n->unk2C;
            pp += i;
            func_80141720(&(*pp)->unk04);
            func_80141720(pp);
        }
    }
    if (n->unk34 != NULL) {
        func_8019149C(n->unk34);
    }
    if (n->unk38 != NULL) {
        func_8019149C(n->unk38);
    }
    func_80141720(&p);
}

void func_8019149C(MeshNode *n) {
    releaseMeshNode(n);
}

/* `__inline` without `static`: func_80195794 has this body open-coded twice.
 *
 * No intermediate `MeshNode *n` local: naming one makes its pseudo coalesce
 * with the inlined parameter and the ROM's "addu $s2,$s0,$zero" disappears
 * (57/62).  Reading o->unkC8->unk0C straight into the call keeps three
 * pseudos -- the cse'd o->unkC8 in a caller-saved $v0, the loaded node in
 * $s0, and the inline's parameter in $s2 -- which is what the ROM has. */
__inline void func_80191548(Unk300 *o, s32 idx) {
    if (o->unkC8 != NULL) {
        if (o->unkC8->unk0C != NULL) {
            releaseMeshNode(o->unkC8->unk0C);
            func_80141720(&o->unkC8);
            D_802996A8[idx]--;
        }
    }
}

/* arg0 and arg4 are s32, and the ROM says so twice: with either declared s16
 * cc1 inserts a sign-extending "sll 16 / sra 16" pair -- for arg0 ahead of the
 * D_801F00A8 index, for arg4 ahead of the store into func_80191794's fifth
 * argument slot -- and neither pair is in the ROM.  src/code_80182090.c
 * declares this function "func_80191640(s16 arg0, ..., s16 arg4, ...)" and is
 * byte-exact at its own call sites, which pass values already in range; the
 * definition is what discriminates.  Fixing the two types also settled the
 * $s1/$s2 assignment, which had been swapped.
 *
 * "o->unkD4->unk02 = D_801F0198++" and not two statements: stores never
 * reorder in sched1, so the ROM's order -- D_801F0198 stored BEFORE
 * unkD4->unk02 -- is source order, and the separate-statement spelling stores
 * the field first. */
void func_80191640(s32 arg0, f32 x, f32 y, f32 z, s32 arg4, f32 arg5) {
    Unk300 *o = &D_802996E8[D_801F0198];

    func_8013FBC0(o, 0xE4);
    func_8013FBC0(o, 0x300);
    func_80142928(o, D_801F00A8[arg0], x, y, z, 0x1E);
    o->unk022 = 0;
    func_8015C350(&o->unk09C, &o->unk078.x);
    o->unk020 = arg0;
    o->unkD4->unk02 = D_801F0198++;
    func_80191284(o, arg0);
    o->unkE4.unk166 = 0;
    o->unkE4.unk168 = 0;
    o->unkE4.unk16A = 0;
    func_80191794(o, x, y, z, arg4, arg5, arg0);
}

/* Puts an enemy (back) at a position as type arg6: stops a type 9's two
 * sounds, resets what func_80195794 undoes if flag 0x10 was up, takes the
 * type's behaviour record and scale, records the position as its home
 * (unk1D8) and its first target (unk17C), and starts its program.  arg5 is a
 * heading, or -1.0f for "none": with a heading, or for an enemy that has
 * been set up before (unk022), func_801919F4 loads the type.
 *
 * Two pointers again, as in func_80193B14, and for the same measured reason:
 * the ROM has `addu $s1,$s0,$zero` and reaches unkD0, the scale, the
 * position, unk078.y / unk084.y and the unk022 store through $s1, everything else
 * through $s0.  With one pointer the function is 150 words for 152.
 *
 * Statement order the ROM decided: the scale chain is written AHEAD of the
 * unkD0 store although the ROM stores unkD0 first (the other order pins the
 * D_801EFDE4 load behind the store, 145/152 LCS), and each position store is
 * a chain with the home copy innermost.  The countdown loop is byte-identical
 * as `do { ...[i--] = 0; } while (i >= 0)`. */
void func_80191794(Unk300 *o, f32 x, f32 y, f32 z, s32 arg4, f32 arg5, s32 arg6) {
    Unk300 *p = o;
    void *sp10;
    s32 i;

    if (o->unk020 == 9) {
        if (o->unk2C8[0].handle != 0) {
            func_80178704(&o->unk2C8[0]);
        }
        if (o->unk2C8[1].handle != 0) {
            func_80178704(&o->unk2C8[1]);
        }
    }
    o->unkE4.unk198 &= ~0x400;
    if (o->unkE4.unk198 & 0x10) {
        o->unkE4.unk1D0[2] = 1;
        o->unkBC = o->unkC0 = o->unkC4 = 0.0f;
        func_80195794(o);
    }
    for (i = 2; i >= 0; i--) {
        o->unkE4.unk1D0[i] = 0;
    }
    p->unkBC = p->unkC0 = p->unkC4 = D_801EFDE4[arg6].scale;
    p->unkD0 = &D_801ED8F0[arg6];
    p->unk034.x = o->unkE4.unk1D8.x = x;
    p->unk034.y = o->unkE4.unk1D8.y = y;
    p->unk034.z = o->unkE4.unk1D8.z = z;
    o->unkE4.unk17C = p->unk034;
    o->unkE4.unk19C = arg4;
    o->unkE4.unk1CC = arg5;
    if (arg5 == -1.0f && o->unk022 == 0) {
        p->unk078.y = p->unk084.y = 0.0f;
    } else {
        p->unk022 = 1;
        func_801919F4(o, arg6);
        p->unk078.y = p->unk084.y = arg5;
    }
    o->unkE4.unk170 = 0;
    o->unkE4.unk174 = 0;
    o->unkE4.unk16C = o->unkE4.unk4C;
    o->unkE4.unk48 = 0;
    if (D_802004E0 != 0) {
        func_80197794(o, 0, 1);
    }
    if (D_801ED8F0[o->unk020].unk44 & 0x200000) {
        o->unk028 |= 0x200000;
        o->unkCC->unk00 = func_8015B524(&o->unk034, &o->unkCC->unk04, &sp10, o->unkD8);
    }
}

/* Zeroing a vector through its address.  The game's vector operations are
 * macros that take addresses (src/code_80133E60.c and src/code_8015C350.c
 * have others), and func_80192F84 shows this one: written on the address,
 * `&o->unk058` is a pseudo of its own ahead of the three stores.  cse folds
 * the stores back to 0x58/0x5C/0x60 off `o` and hands the pseudo to the next
 * `&o->unk058` it meets, func_8014932C's argument in the other arm of an
 * `if`; with a label between its set and that use loop.c hoists it instead
 * of substituting it, which is the `addiu $a0,$s1,0x58` in that function's
 * loop pre-header.  On plain members there is no such pseudo and the address
 * is formed at the call (156 of 166 on an LCS).
 * The other four zeroings in this file are byte-identical either way
 * (measured one at a time and together) and use it so the file has one
 * spelling. */
#define VEC_ZERO(v) ((v)->x = (v)->y = (v)->z = 0.0f)

/* Sets an enemy up as a type: the defaults every type gets, then the type's
 * own collision records, the model nodes those records follow, its sounds
 * and its turning and hovering numbers, and last the records flagged 0x10
 * are put at the enemy's position.  The cases stand in the ROM's order of
 * address, which is the order cc1 met them in; 8, 13, 14, 29, 42, 43, 45,
 * 46, 47, 50 and 52 go straight to the common exit and 6, 23, 56 and 57 are
 * not named at all (the table sends them to the message).
 *
 * What the ROM decides here:
 *  - `o` and `p` are two variables for one pointer: $s1 is the argument and
 *    $s2 its copy (0x80191A04, 0x80191A0C), and each statement below reads
 *    through the one the ROM uses.  In case 39 $s1 is free behind
 *    `o->unkD4` and takes the constant 0x17 (0x80192C04).  All through `o`
 *    the function is 1375 words for 1380.
 *  - `n` is a variable that more than one case uses.  The last statement of
 *    case 38 copies func_80152220's result out of $v0 (0x80192EA0); written
 *    on the call's value, or with a variable no other block mentions, the
 *    load takes $v1 and the copy is gone (1379 words).  Three spellings are
 *    byte-identical: `n` in case 30 and there, `n` in every `->unk3C` line
 *    and there, and `n` in all of them, which is the one kept.  NOT decided
 *    beyond "somewhere else too".
 *  - Hit.flags is a signed short (see the struct).
 *  - `x.unk18 = x.unk1C = v;` is one statement where the ROM stores twice off
 *    one load of unkD8 and two where it loads again (case 11, 0x801921B0),
 *    and the order of the two stores gives which member is on the left.
 *    Case 26's `[2].unk1C = [1].unk18 = 1.0f` is the ROM's (0x80192074 stores
 *    +0x94, 0x80192078 +0xBC) and looks like a slip for record 2's own pair.
 *  - Cases 51 and 53 are two bodies with the same text (0x80192554 and
 *    0x80192564); under one pair of labels the function is 1376 words.
 *  - The head's two tests are if/else statements with the arms this way
 *    round: `p->unkD4->unk08 = !(...)` is 1374 words, a conditional
 *    expression for unk198 1372, the arms of the unk08 test exchanged
 *    1380 words with three out of place, and the clamp of unk070 as an
 *    if/else 1379.
 *  - Case 10 adds the double 0.1 (cvt.d.s / add.d at 0x80192254); 0.1f is
 *    1375 words.  Case 44's 1/15 is the float 0x3D888889, which no decimal
 *    shorter than 0.06666667 gives.
 *  - `name` is 9 to 16 bytes: the frame is 0x50 with any of those, 0x48
 *    with 8 and 0x58 with 20. */
void func_801919F4(Unk300 *o, s32 type) {
    Unk300 *p = o;
    s32 i;
    MeshNode *n;
    u8 name[16];

    p->unkE4.unk1A4 = 1;
    p->unkE4.unk1A5 = 0;
    p->unkE4.unk1A8 = -0.8f;
    p->unk070 = (p->unkD0->unk18 < 0.0f) ? 0.0f : p->unkD0->unk18;
    p->unk028 = p->unkD0->unk44 & ~0x100;
    p->unkD8->unk058[0].unk18 = p->unkD8->unk058[0].unk1C = p->unkD0->unk48;
    p->unkCC->unk08 = p->unkD8->unk058[0].unk18 * 0.8;
    p->unkCC->unk00 = -1.0f;
    if (p->unkE4.unk1CC != -1.0f) {
        func_8015C840(p);
    }
    if (!(p->unk028 & 1)) {
        p->unkD4->unk08 = 1;
    } else {
        p->unkD4->unk08 = 0;
    }
    o->unkE4.unk1C8 = 1.0f;
    o->unkE4.unk1C4 = p->unkD8->unk058[0].unk1C + 5.0f;
    o->unkE4.unk18C = 0.0f;
    o->unkE4.unk188 = 0;
    if (o->unkE4.unk198 & 0x80) {
        o->unkE4.unk198 = D_801EFDE4[type].unk00 | 0x80;
    } else {
        o->unkE4.unk198 = D_801EFDE4[type].unk00;
    }
    if (o->unk2C8[0].handle != 0) {
        func_80178704(&o->unk2C8[0]);
    }
    if (o->unk2C8[1].handle != 0) {
        func_80178704(&o->unk2C8[1]);
    }
    o->unkCC->unk50 = 0;
    VEC_ZERO(&o->unk058);

    switch (type) {
        case 19:
            o->unkE4.unk1C4 = p->unkD8->unk058[0].unk1C + 11.0f;
            p->unkCC->unk08 = 10.0f;
            p->unkD8->unk058[0].unk00.y = -6.0f;
            p->unkD8->unk058[0].flags &= ~0x20;
            p->unkD8->unk058[1].flags |= 0x1C;
            p->unkD8->unk058[1].flags &= ~0x20;
            p->unkD8->unk058[1].unk00 = p->unk034;
            n = func_80152220(p->unkC8->unk0C, func_80139CA0("ballheart"));
            n->unk3C = &p->unkD8->unk058[1];
            break;
        case 30:
            p->unkD8->unk058[0].flags &= ~0x20;
            p->unkD8->unk058[0].unk00.y = -10.0f;
            o->unkE4.unk1C4 += 10.0f;
            n = func_80152220(p->unkC8->unk0C, func_80139CA0("egg1"));
            func_8014B7F0(n->unk2C[0]->unk04, &D_801F02C0, 0);
            n = func_80152220(p->unkC8->unk0C, func_80139CA0("egg2"));
            func_8014B7F0(n->unk2C[0]->unk04, &D_801F02C0, 0);
            n = func_80152220(p->unkC8->unk0C, func_80139CA0("egg3"));
            func_8014B7F0(n->unk2C[0]->unk04, &D_801F02C0, 0);
            n = func_80152220(p->unkC8->unk0C, func_80139CA0("egg4"));
            func_8014B7F0(n->unk2C[0]->unk04, &D_801F02C0, 0);
            break;
        case 21:
            p->unkCC->unk08 = 10.0f;
            break;
        case 22:
            if (p->unk022 == 1) {
                func_801785E0(&o->unk2C8[0], 0x23, 0x64, &o->unk034, 0x80);
            }
            o->unkE4.unk19E = 5;
            o->unkE4.unk1A0 = 0.2f;
            break;
        case 7:
            if (p->unk022 == 1) {
                func_801785E0(&o->unk2C8[0], 0x65, 0x50, &o->unk034, 0x28);
            }
            o->unkE4.unk19E = 20;
            o->unkE4.unk1A0 = 0.05f;
            o->unkE4.unk1A8 = -0.5f;
            break;
        case 16:
            p->unkD8->count = 2;
            n = func_80152220(p->unkC8->unk0C, func_80139CA0("swishblade"));
            n->unk3C = &p->unkD8->unk058[1];
            p->unkD8->unk058[1].flags = 0x14;
            p->unkD8->unk058[1].unk1C = p->unkD8->unk058[1].unk18 = 5.0f;
            p->unkD8->unk058[0].flags = 0x28;
            n = func_80152220(p->unkC8->unk0C, func_80139CA0("swishboty"));
            n->unk3C = &p->unkD8->unk058[2];
            break;
        case 9:
            func_80133998(o, 5, 0, 0, 0.0f);
            p->unkD8->unk058[0].unk00.y = -5.0f;
            p->unkD8->unk058[0].flags &= ~0x20;
            o->unkE4.unk1C4 = p->unkD8->unk058[0].unk1C + 10.0f;
            p->unkD8->unk058[1].unk00.x = 0.0f;
            p->unkD8->unk058[1].unk00.y = 10.0f;
            p->unkD8->unk058[1].unk00.z = 0.0f;
            p->unkD8->unk058[1].unk1C = p->unkD8->unk058[1].unk18 = 10.0f;
            p->unkD8->unk058[1].flags &= ~0x20;
            p->unkD8->count = 2;
            break;
        case 27:
            p->unkD8->unk058[1].unk18 = p->unkD8->unk058[1].unk1C = 1.0f;
            p->unkD8->unk058[1].flags |= 0x17;
            p->unkD8->unk058[1].flags &= ~0x20;
            p->unkD8->unk058[1].unk00 = p->unk034;
            p->unkD8->count = 2;
            n = func_80152220(p->unkC8->unk0C, func_80139CA0("SukFan"));
            n->unk3C = &p->unkD8->unk058[1];
            n = func_80152220(p->unkC8->unk0C, func_80139CA0("SukWhist"));
            n->unk3C = &p->unkD8->unk058[2];
            o->unkE4.unk1C4 = p->unkD8->unk058[0].unk1C + 20.0f;
            break;
        case 26:
            o->unkE4.unk1A8 = -1.5f;
            p->unkD8->unk058[0].unk00.y = -10.0f;
            p->unkD8->unk058[0].flags &= ~0x20;
            o->unkE4.unk1C4 = p->unkD8->unk058[0].unk1C + 15.0f;
            p->unkD8->unk058[1].unk00.x = 0.0f;
            p->unkD8->unk058[1].unk00.y = 25.0f;
            p->unkD8->unk058[1].unk00.z = 0.0f;
            p->unkD8->unk058[1].unk1C = p->unkD8->unk058[1].unk18 = 10.0f;
            p->unkD8->unk058[1].flags &= ~0x20;
            p->unkD8->unk058[2].unk1C = p->unkD8->unk058[1].unk18 = 1.0f;
            p->unkD8->unk058[2].flags &= ~0x20;
            p->unkD8->unk058[2].flags |= 0x17;
            n = func_80152220(p->unkC8->unk0C, func_80139CA0("CyHandR"));
            n->unk3C = &p->unkD8->unk058[2];
            p->unkD8->count = 3;
            p->unkCC->unk08 = 10.0f;
            break;
        case 25:
            if (p->unk022 == 1) {
                func_801785E0(&o->unk2C8[0], 0x55, 0x64, &o->unk034, 0x80);
            }
            o->unkE4.unk19E = 10;
            o->unkE4.unk1A0 = 0.05f;
            break;
        case 24:
            if (p->unk022 == 1) {
                func_801785E0(&o->unk2C8[0], 0x53, 0x46, &o->unk034, 0x80);
            }
            p->unk084.y = 0.0f;
            o->unkE4.unk19E = 10;
            o->unkE4.unk1A0 = 0.1f;
            o->unkCC->unk08 = 15.0f;
            break;
        case 5:
            o->unkE4.unk1A4 = 2;
            break;
        case 12:
            func_80133998(p, 5, 1, 0, 0.0f);
            break;
        case 11:
            p->unkD8->unk058[0].flags |= 8;
            p->unkD8->count = 2;
            p->unkD8->unk058[1].unk1C = 25.0f;
            p->unkD8->unk058[1].unk18 = 25.0f;
            p->unkD8->unk058[1].flags |= 0x1C;
            p->unkD8->unk058[1].flags &= ~0x20;
            n = func_80152220(p->unkC8->unk0C, func_80139CA0("SkHead"));
            n->unk3C = &p->unkD8->unk058[1];
            func_80133998(p, 0, 1, 0, 0.0f);
            break;
        case 10:
            func_80133998(p, 5, 1, 0, 0.0f);
            o->unkE4.unk1C4 = p->unkD8->unk058[0].unk1C + 0.1;
            break;
        case 28:
            func_80162B60(p);
            p->unk0AC.w = 0.5f;
            o->unkE4.unk19E = 10;
            o->unkE4.unk1A0 = 0.05f;
            break;
        case 15:
            p->unkD8->count = 2;
            p->unkD8->unk058[0].unk18 = p->unkD8->unk058[0].unk1C = 5.0f;
            p->unkD8->unk058[0].flags = 0x23;
            p->unkD8->unk058[1].unk18 = p->unkD8->unk058[1].unk1C = 12.0f;
            p->unkD8->unk058[1].flags = 0x24;
            p->unkCC->unk08 = 10.0f;
            break;
        case 17:
            p->unkD8->count = 2;
            p->unkD8->unk058[0].flags = 0x28;
            p->unkD8->unk058[0].unk18 = p->unkD8->unk058[0].unk1C = 8.0f;
            p->unkD8->unk058[1].unk18 = p->unkD8->unk058[1].unk1C = 10.0f;
            p->unkD8->unk058[1].flags |= 0x14;
            p->unkD8->unk058[1].flags &= ~0x20;
            p->unkD8->unk058[1].unk00 = p->unk034;
            n = func_80152220(p->unkC8->unk0C, func_80139CA0("spikeybit"));
            n->unk3C = &p->unkD8->unk058[1];
            break;
        case 20:
            p->unkD8->count = 3;
            p->unkD8->unk058[0].flags = 0x2B;
            p->unkD8->unk058[0].unk18 = p->unkD8->unk058[0].unk1C = 8.0f;
            p->unkD8->unk058[1].unk18 = p->unkD8->unk058[1].unk1C = 10.0f;
            p->unkD8->unk058[1].flags |= 0x14;
            p->unkD8->unk058[1].flags &= ~0x20;
            p->unkD8->unk058[1].unk00 = p->unk034;
            n = func_80152220(p->unkC8->unk0C, func_80139CA0("bootleft"));
            n->unk3C = &p->unkD8->unk058[1];
            p->unkD8->unk058[2].unk18 = p->unkD8->unk058[2].unk1C = 10.0f;
            p->unkD8->unk058[2].flags |= 0x14;
            p->unkD8->unk058[2].flags &= ~0x20;
            p->unkD8->unk058[2].unk00 = p->unk034;
            n = func_80152220(p->unkC8->unk0C, func_80139CA0("bootright"));
            n->unk3C = &p->unkD8->unk058[2];
            p->unkCC->unk08 = 20.0f;
            break;
        case 44:
            o->unkE4.unk19E = 10;
            o->unkE4.unk1A0 = 1.0f / 15.0f;
            if (p->unk022 == 1) {
                func_801785E0(&o->unk2C8[0], 0x65, 0x28, &o->unk034, 0xA0);
            }
            break;
        case 48:
        case 49:
            o->unkE4.unk1C8 = -2.0f;
            o->unkE4.unk1C4 = p->unkD8->unk058[0].unk1C + 15.0f;
            break;
        case 55:
            if (p->unk022 == 1) {
                func_801785E0(&o->unk2C8[0], 0x65, 0x1E, &o->unk034, 0xE6);
            }
            break;
        case 51:
            o->unkE4.unk19E = 6;
            o->unkE4.unk1A0 = 0.5f;
            break;
        case 53:
            o->unkE4.unk19E = 6;
            o->unkE4.unk1A0 = 0.5f;
            break;
        case 54:
            p->unkCC->unk08 = 5.0f;
            break;
        case 58:
            p->unkCC->unk08 = 8.0f;
            p->unkD8->count = 1;
            VEC_ZERO(&p->unkD8->unk058[0].unk00);
            p->unkD8->unk058[0].flags = 0x20;
            break;
        case 18:
            o->unkE4.unk19E = 10;
            o->unkE4.unk1A0 = 0.05f;
            break;
        case 32:
            p->unkD8->count = 4;
            p->unkD8->unk058[0].flags = 0xA;
            p->unkD8->unk058[0].unk00.y = -30.0f;
            n = func_80152220(p->unkC8->unk0C, func_80139CA0("GrmHead"));
            n->unk3C = &p->unkD8->unk058[1];
            p->unkD8->unk058[1].unk18 = p->unkD8->unk058[1].unk1C = 18.0f;
            p->unkD8->unk058[1].flags = 0x18;
            n = func_80152220(p->unkC8->unk0C, func_80139CA0("Ei_LegL2"));
            n->unk3C = &p->unkD8->unk058[2];
            p->unkD8->unk058[2].unk18 = p->unkD8->unk058[2].unk1C = 20.0f;
            p->unkD8->unk058[2].flags = 0x14;
            n = func_80152220(p->unkC8->unk0C, func_80139CA0("Ei_LegR2"));
            n->unk3C = &p->unkD8->unk058[3];
            p->unkD8->unk058[3].unk18 = p->unkD8->unk058[3].unk1C = 20.0f;
            p->unkD8->unk058[3].flags = 0x14;
            break;
        case 31:
            sprintf(name, "HubChick%d", func_801A67E4() + 1);
            n = func_80152220(p->unkC8->unk0C, func_80139CA0(name));
            n->unk3C = &p->unkD8->unk058[0];
            p->unkD8->unk058[0].flags = 0x10;
            o->unkCC->unk50 = 1;
            o->unkCC->unk08 = 20.0f;
            break;
        case 33:
            p->unkD4->unk00 = 3;
            p->unkD8->count = 4;
            p->unkD8->unk058[0].flags = 0x2A;
            p->unkD8->unk058[0].unk18 = p->unkD8->unk058[0].unk1C = 40.0f;
            n = func_80152220(p->unkC8->unk0C, func_80139CA0("KlosFingL"));
            n->unk3C = &p->unkD8->unk058[1];
            p->unkD8->unk058[1].unk18 = p->unkD8->unk058[1].unk1C = 1.0f;
            p->unkD8->unk058[1].flags = 0x18;
            n = func_80152220(p->unkC8->unk0C, func_80139CA0("KloToeL"));
            n->unk3C = &p->unkD8->unk058[2];
            p->unkD8->unk058[2].unk18 = p->unkD8->unk058[2].unk1C = 15.0f;
            p->unkD8->unk058[2].flags = 0x14;
            n = func_80152220(p->unkC8->unk0C, func_80139CA0("KloToeR"));
            n->unk3C = &p->unkD8->unk058[3];
            p->unkD8->unk058[3].unk18 = p->unkD8->unk058[3].unk1C = 15.0f;
            p->unkD8->unk058[3].flags = 0x14;
            break;
        case 34:
            n = func_80152220(p->unkC8->unk0C, func_80139CA0("RapFootR"));
            n->unk3C = &p->unkD8->unk058[1];
            p->unkD8->unk058[1].flags = 0x1C;
            p->unkD8->unk058[1].unk1C = 25.0f;
            n = func_80152220(p->unkC8->unk0C, func_80139CA0("RapFootL"));
            n->unk3C = &p->unkD8->unk058[2];
            p->unkD8->unk058[2].flags = 0x1C;
            p->unkD8->unk058[2].unk1C = 25.0f;
            n = func_80152220(p->unkC8->unk0C, func_80139CA0("RapHeart"));
            n->unk3C = &p->unkD8->unk058[3];
            p->unkD8->unk058[3].flags = 0x1C;
            p->unkD8->unk058[3].unk1C = 0.0f;
            o->unkD4->unk00 = 3;
            p->unkD8->count = 4;
            break;
        case 37:
            o->unk02C = &D_802996E8[1];
            p->unkD8->count = 2;
            p->unkD8->unk058[1].unk18 = p->unkD8->unk058[1].unk1C = 5.0f;
            p->unkD8->unk058[1].flags = 0x2B;
            p->unkD8->unk058[0].flags = 0x24;
            break;
        case 36:
            o->unkE4.unk1A4 = 2;
            o->unk02C = &D_802996E8[0];
            p->unkD8->count = 4;
            p->unkD8->unk058[0].flags = 0x23;
            p->unkD8->unk058[1].unk18 = p->unkD8->unk058[1].unk1C = 23.0f;
            p->unkD8->unk058[1].flags = 0x2C;
            n = func_80152220(p->unkC8->unk0C, func_80139CA0("canlftlinkclaw"));
            n->unk3C = &p->unkD8->unk058[2];
            p->unkD8->unk058[2].unk18 = p->unkD8->unk058[2].unk1C = 10.0f;
            p->unkD8->unk058[2].flags = 0x14;
            n = func_80152220(p->unkC8->unk0C, func_80139CA0("canrtlinkclaw"));
            n->unk3C = &p->unkD8->unk058[3];
            p->unkD8->unk058[3].unk18 = p->unkD8->unk058[3].unk1C = 10.0f;
            p->unkD8->unk058[3].flags = 0x14;
            p->unkCC->unk08 = 15.0f;
            break;
        case 35:
            if (D_802004E0 == 0) {
                o->unkD4->unk00 = 5;
            }
            n = func_80152220(p->unkC8->unk0C, func_80139CA0("cancerpolly"));
            n->unk3C = &p->unkD8->unk058[1];
            p->unkD8->unk058[1].flags = 0x17;
            n = func_80152220(p->unkC8->unk0C, func_80139CA0("kpolly"));
            n->unk3C = &p->unkD8->unk058[2];
            p->unkD8->unk058[2].flags = 0x17;
            break;
        case 40:
            if (D_802004E0 == 0) {
                o->unkD4->unk00 = 3;
            }
            o->unkCC->unk50 = 2;
            o->unkD8->count = 2;
            p->unkD8->unk058[0].flags |= 0xB;
            n = func_80152220(p->unkC8->unk0C, func_80139CA0("SpkTorso"));
            n->unk3C = &p->unkD8->unk058[1];
            p->unkD8->unk058[1].flags = 0x14;
            p->unkD8->unk058[1].unk1C = 20.0f;
            break;
        case 41:
            o->unkCC->unk50 = 2;
            o->unkD8->count = 2;
            p->unkD8->unk058[0].flags |= 0xB;
            n = func_80152220(p->unkC8->unk0C, func_80139CA0("SpJTorso"));
            n->unk3C = &p->unkD8->unk058[1];
            p->unkD8->unk058[1].flags = 0x14;
            p->unkD8->unk058[1].unk1C = 12.0f;
            n = func_80152220(p->unkC8->unk0C, func_80139CA0("SpJBall"));
            n->unk3C = &p->unkD8->unk058[2];
            p->unkD8->unk058[2].flags = 0x10;
            break;
        case 39:
            if (D_802004E0 == 0) {
                o->unkD4->unk00 = 3;
            }
            p->unkD8->count = 1;
            n = func_80152220(p->unkC8->unk0C, func_80139CA0("roblsho"));
            n->unk3C = &p->unkD8->unk058[1];
            p->unkD8->unk058[1].flags = 0x17;
            p->unkD8->unk058[1].unk18 = p->unkD8->unk058[1].unk1C = 0.0f;
            p->unkD8->unk058[1].unk20 = p->unkD8->unk058[1].unk21 = 1;
            n = func_80152220(p->unkC8->unk0C, func_80139CA0("robrsho"));
            n->unk3C = &p->unkD8->unk058[2];
            p->unkD8->unk058[2].flags = 0x17;
            p->unkD8->unk058[2].unk18 = p->unkD8->unk058[2].unk1C = 0.0f;
            p->unkD8->unk058[2].unk20 = p->unkD8->unk058[2].unk21 = 2;
            n = func_80152220(p->unkC8->unk0C, func_80139CA0("robface"));
            n->unk3C = &p->unkD8->unk058[3];
            p->unkD8->unk058[3].flags = 0x17;
            p->unkD8->unk058[3].unk18 = p->unkD8->unk058[3].unk1C = 0.0f;
            n = func_80152220(p->unkC8->unk0C, func_80139CA0("roblgun"));
            n->unk3C = &p->unkD8->unk058[4];
            p->unkD8->unk058[4].flags = 0x17;
            p->unkD8->unk058[4].unk18 = p->unkD8->unk058[4].unk1C = 0.0f;
            p->unkD8->unk058[4].unk20 = 4;
            n = func_80152220(p->unkC8->unk0C, func_80139CA0("robrgun"));
            n->unk3C = &p->unkD8->unk058[5];
            p->unkD8->unk058[5].flags = 0x17;
            p->unkD8->unk058[5].unk18 = p->unkD8->unk058[5].unk1C = 0.0f;
            p->unkD8->unk058[5].unk20 = 5;
            break;
        case 38:
            o->unkD8->count = 4;
            if (p->unk022 == 1) {
                func_801785E0(&o->unk2C8[0], 0x64, 0x14, &o->unk034, 0x80);
            }
            if (D_802004E0 == 0) {
                o->unkD4->unk00 = 3;
            }
            n = func_80152220(p->unkC8->unk0C, func_80139CA0("bot_foot_R"));
            n->unk3C = &p->unkD8->unk058[1];
            p->unkD8->unk058[1].flags = 0x1F;
            n = func_80152220(p->unkC8->unk0C, func_80139CA0("bot_foot_L"));
            n->unk3C = &p->unkD8->unk058[2];
            p->unkD8->unk058[2].flags = 0x1F;
            n = func_80152220(p->unkC8->unk0C, func_80139CA0("bot_sac01"));
            n->unk3C = &p->unkD8->unk058[3];
            p->unkD8->unk058[3].flags = 0x1F;
            n = func_80152220(p->unkC8->unk0C, func_80139CA0("bot_eye_L"));
            n->unk3C = &p->unkD8->unk058[4];
            p->unkD8->unk058[4].flags = 0x1F;
            n = func_80152220(p->unkC8->unk0C, func_80139CA0("bot_eye_R"));
            n->unk3C = &p->unkD8->unk058[5];
            p->unkD8->unk058[5].flags = 0x1F;
            n = func_80152220(p->unkC8->unk0C, func_80139CA0("bot_hed_light"));
            n->unk32 |= 0x40;
            break;
        case 8:
        case 13:
        case 14:
        case 29:
        case 42:
        case 43:
        case 45:
        case 46:
        case 47:
        case 50:
        case 52:
            break;
        default:
            func_80139D70(sprintf(D_8025D578, "This enemy has no load code\n"));
            break;
    }
    func_8015C924(p);
    for (i = 0; i < p->unkD8->count; i++) {
        if (p->unkD8->unk058[i].flags & 0x10) {
            p->unkD8->unk058[i].unk00 = p->unk034;
        }
    }
    if (p->unkD0->unk44 & 0x100) {
        p->unk028 |= 0x100;
    }
    p->unk022 = 1;
}

/* An enemy on the move looks 20 units ahead along its horizontal velocity.
 * If the ground there (func_8015B524) is outside the band unk1C4..unk1C8 it
 * stops; if one of the four surfaces it is touching is steeper than 0.8 it
 * stops and is pushed off along that surface's normal (type 0x1C: twice the
 * normal; the others: the normal added to the velocity by func_8014932C).
 * When either happened it turns round (its heading + pi when it was heading
 * within pi/2 of where it faces) and arms a 0x1E-frame hold-off in unk194.
 * Returns whether it did.
 *
 * The loop's VEC_ZERO is what the ROM decides here (see the macro): it has
 * func_8014932C's first argument formed once ahead of the loop
 * (`addiu $a0,$s1,0x58` at 0x801930AC) and none at the call (0x80193158).
 * What was built for that argument, LCS / in place of 166 unless a length
 * is given:
 *   the zeroing in the loop on plain members                156 / 118
 *   VEC_ZERO in the loop                                    166 / 166
 *   VEC_ZERO at the first zeroing only                      156 / 118
 *   `*(&o->unk058) = v;` or `v = *(&o->unk058);`            156 / 118
 *   `Vec3f *vel = &o->unk058;` for the call, set
 *     ahead of the `for`                                    163 / 159
 *     in its declaration (and used for everything)    155 (145), 169 words
 *     ahead of the unk188 test, or of the first copy  153, 168; 156, 167
 *   `for (i = 0, vel = &o->unk058; i < 4; i++)`             165 / 162
 * The unk194 test is the enclosing `if` (an early return is 153), and
 * `hit = 1; break;` is written once behind both arms (131..150 otherwise).
 * The pooled doubles are pi/2 and pi to ten figures. */
s32 func_80192F84(Unk300 *o) {
    Vec3f v;
    void *sp20;
    void *sp24;
    s32 hit = 0;
    s32 i;
    f32 h;
    Plane *pl;

    if (o->unkE4.unk194 == 0) {
    if (o->unkE4.unk198 & 4) {
        return 0;
    }
    v = o->unk058;
    v.y = 0.0f;
    func_80149568(&v);
    v.x *= 20.0f;
    v.z *= 20.0f;
    v.x = o->unk034.x + v.x;
    v.y = o->unk034.y + v.y;
    v.z = o->unk034.z + v.z;
    h = func_8015B524(&v, &sp20, &sp24, NULL);
    if (o->unkD8->unk188 == 1) {
        if (o->unkE4.unk1C4 < h || h < o->unkE4.unk1C8) {
            if (o->unkD4->unk08 == 0) {
                hit = 1;
                VEC_ZERO(&o->unk058);
            }
        }
    }
    for (i = 0; i < 4; i++) {
        pl = o->unkD8->unk000[i];
        if (pl != NULL && pl->unk00.y < 0.8) {
            VEC_ZERO(&o->unk058);
            if (o->unk020 == 0x1C) {
                v = pl->unk00;
                v.x *= 2.0f;
                v.y *= 2.0f;
                v.z *= 2.0f;
                o->unk058 = v;
            } else {
                func_8014932C(&o->unk058, &pl->unk00);
            }
            hit = 1;
            break;
        }
    }
    if (!hit) {
        return 0;
    }
    if (!(o->unkE4.instr.unk28 & 0x1000)) {
        if (func_8014944C(o->unk084.y, o->unk078.y) < 1.570796327) {
            o->unk084.y = o->unk084.y + 3.141592654;
        }
        o->unk084.y = func_801496C8(o->unk084.y);
    }
    o->unkE4.unk194 = 0x1E;
    return 1;
    }
    return 0;
}

void func_8019321C(Unk300 *o) {
    if (o->unkE4.unk16A <= 0) {
        func_80139D70(sprintf(D_8025D578, "error:no attack instructions present\n"));
        return;
    }
    o->unkE4.unk174++;
    if (o->unkE4.unk48 == 0) {
        o->unkE4.unk171 = o->unkE4.unk170 + 1;
    }
    o->unkE4.unk170 = 0;
    o->unkE4.unk48 = 0;
    o->unkE4.unk16C = o->unkE4.unkEC;
}

/* One frame of flying towards `pos`: func_801936CC's counterpart for the
 * enemies that move in three dimensions (unkD4->unk08 == 1), with the same
 * flags and the same return.  It brakes inside 1.3 times `dist` in
 * proportion to the distance left, slows to 0.8 when it has more than a
 * sixth of a turn still to make, and a type 0x12 only moves during frames
 * 103..134 of animation 0xF, or during animation 9.
 *
 * Spellings the ROM decided:
 *  - `p` and `o` as in func_801936CC; here `o` also carries the second type
 *    test (0x8019346C reads 0x20 off $s3).
 *  - The braking factor is written out as `d / lim` at each of its three
 *    uses.  cse makes one division of it either way, but held in a variable
 *    the distance has to leave $f0 for it (`mov.s $f12,$f0`, 270 words; the
 *    same with `d` or `t` reused for it).  A scaling macro given the
 *    expression would look like this.
 *  - pi/3 is `3.141592654 / 3.0`: the pool has 0x3FF0C1523836D8E0, which is
 *    that quotient and no shorter decimal.
 *  - The last assignment is one conditional expression: the ROM stores in
 *    both arms (bc1fl with the zero's store in the slot). */
s32 func_80193298(Unk300 *o, Vec3f *pos, f32 dist, s32 flags) {
    Unk300 *p = o;
    Vec3f v;
    f32 d;
    f32 lim;
    f32 t;

    if (func_80192F84(p)) {
        return 1;
    }
    if (func_80148EBC(&p->unk034, pos) < dist * dist) {
        if (p->unk020 != 0x1C) {
            if (p->unk020 == 0x2B) {
                p->unk058.x = p->unk058.x * 0.5;
                p->unk058.y = p->unk058.y * 0.5;
                p->unk058.z = p->unk058.z * 0.5;
            }
            p->unk084.z = 0.0f;
        }
        return 1;
    }
    v.x = p->unk034.x - pos->x;
    v.y = p->unk034.y - pos->y;
    v.z = p->unk034.z - pos->z;
    if (!(flags & 0x1000)) {
        p->unk084.y = func_801496C8(func_80147460(v.x, v.z) + 3.141592654);
    }
    if (p->unk020 == 0x12) {
        if (p->unkDC->unk02 == 0xF) {
            if (p->unkDC->unk4C <= 103.0f || p->unkDC->unk4C >= 134.0f) {
                return 0;
            }
        } else if (p->unkDC->unk02 != 9) {
            return 0;
        }
    }
    func_80149568(&v);
    v.x *= p->unkD0->unk04;
    v.y *= p->unkD0->unk04;
    v.z *= p->unkD0->unk04;
    if (o->unk020 != 0x1C) {
        if (func_8014944C(p->unk078.y, p->unk084.y) > 3.141592654 / 3.0) {
            p->unk058.x = p->unk058.x * 0.8;
            p->unk058.y = p->unk058.y * 0.8;
            p->unk058.z = p->unk058.z * 0.8;
        }
    }
    if (!(flags & 4)) {
        d = func_80148E48(&p->unk034, pos);
        lim = dist * 1.3;
        if (d < lim) {
            p->unk058.x *= d / lim;
            p->unk058.y *= d / lim;
            p->unk058.z *= d / lim;
            v.x = v.x * 0.7;
            v.y = v.y * 0.7;
            v.z = v.z * 0.7;
        }
    }
    if (flags & 1) {
        func_8016049C(p, sqrtf(v.x * v.x + v.z * v.z), p->unkD0->unk0C);
    }
    if (flags & 2) {
        p->unk058.x -= v.x;
        p->unk058.z -= v.z;
    }
    p->unk058.y -= v.y;
    func_80160728(p, p->unkD0->unk0C);
    if (flags & 0x2000) {
        t = func_801494CC(p->unk084.y, p->unk078.y) * o->unkE4.unk1A8;
        p->unk084.z = (((t > 0.0f) ? t : -t) > 0.08) ? func_801496C8(t) : 0.0f;
    }
    return 0;
}

/* One frame of walking towards `pos`; returns 1 when the enemy is within
 * `dist` of it (and halves its speed) or when func_80192F84 has turned it
 * back, 0 while it is still on its way.  Flag 1 heads it at the target at
 * its type's speed (unkD0->unk04; flag 0x1000 keeps its facing), flag 2
 * adds the pull as an acceleration instead, until the speed reaches
 * unkD0->unk0C, and flag 0x2000 banks it into the turn (unk084.z) by the
 * difference between where it faces and where it is heading.
 *
 * `p` again (see func_80193B14): the ROM copies the argument to $s0 and uses
 * that for everything but the one read of unk1A8, which goes through $s4.
 * Written through one pointer, either one, it is 171 words for 175. */
s32 func_801936CC(Unk300 *o, Vec3f *pos, f32 dist, s32 flags) {
    Unk300 *p = o;
    Vec3f v;
    f32 t;

    p->unk084.z = 0.0f;
    if (func_80192F84(p)) {
        return 1;
    }
    if (func_80148DB0(&p->unk034, pos) < dist) {
        p->unk058.x = p->unk058.x * 0.5;
        p->unk058.z = p->unk058.z * 0.5;
        return 1;
    }
    if (flags & 1) {
        func_80149428(&v, &p->unk034, pos);
        func_80149604(&v);
        v.x *= p->unkD0->unk04;
        v.z *= p->unkD0->unk04;
        if (!(flags & 0x1000)) {
            p->unk084.y = func_801496C8(func_80147460(v.x, v.z) + 3.141592654);
        }
        func_8016049C(p, p->unkD0->unk04, p->unkD0->unk0C);
    }
    if (flags & 2) {
        if (!(p->unk028 & 0x1000000)) {
            if (sqrtf(p->unk058.x * p->unk058.x + p->unk058.z * p->unk058.z) >= p->unkD0->unk0C) {
                return 0;
            }
        }
        v.x = p->unk034.x - pos->x;
        v.y = p->unk034.y - pos->y;
        v.z = p->unk034.z - pos->z;
        v.y = 0.0f;
        func_80149568(&v);
        v.x *= p->unkD0->unk04;
        v.y *= p->unkD0->unk04;
        v.z *= p->unkD0->unk04;
        p->unk058.x -= v.x;
        p->unk058.z -= v.z;
    }
    if (flags & 0x2000) {
        t = func_801494CC(p->unk084.y, p->unk078.y) * o->unkE4.unk1A8;
        p->unk084.z = (((t > 0.0f) ? t : -t) > 0.08) ? t : 0.0f;
    }
    return 0;
}

/* The start of an instruction whose first operand is a flag word: on its
 * first frame (unk178 == 0) it starts animation 0xE if bit 1 is set and then,
 * unless the instruction's own flags have 0x4000, animation 5 with the byte
 * of operand +0x1C; bit 2 clears unkDC->unk08 first and passes 1 instead of
 * 0.  Bit 0 throws up dust (func_801B70F8) for the first five frames, with a
 * sound on the third.  Type 0x2B halves its velocity every frame.
 *
 * func_80133998's third and fourth parameters are u8: the callee masks both
 * with `andi 0xFF` (0x801339CC, 0x80133A2C), and it is what turns the s32
 * operand passed here into the ROM's `lbu 0x103`.  The three identical tails
 * are cross-jumping again; each call is written where it happens. */
void func_80193988(Unk300 *o) {
    if (o->unk020 == 0x2B) {
        o->unk058.x = o->unk058.x * 0.5;
        o->unk058.y = o->unk058.y * 0.5;
        o->unk058.z = o->unk058.z * 0.5;
    }
    if (o->unkE4.unk178 == 0) {
        if (o->unkE4.instr.unk04.flags & 2) {
            if (o->unkE4.instr.unk04.flags & 4) {
                o->unkDC->unk08 = 0;
                func_80133998(o, 0xE, 0, 1, 0.0f);
            } else {
                func_80133998(o, 0xE, 0, 0, 0.0f);
            }
            if (!(o->unkE4.instr.unk28 & 0x4000)) {
                func_80133998(o, 5, o->unkE4.instr.unk1C.i, 1, 0.0f);
            }
        } else if (!(o->unkE4.instr.unk28 & 0x4000)) {
            if (o->unkE4.instr.unk04.flags & 4) {
                o->unkDC->unk08 = 0;
                func_80133998(o, 5, o->unkE4.instr.unk1C.i, 1, 0.0f);
            } else {
                func_80133998(o, 5, o->unkE4.instr.unk1C.i, 0, 0.0f);
            }
        }
    }
    if (o->unkE4.instr.unk04.flags & 1) {
        if (o->unkE4.unk178 < 5) {
            if (o->unkE4.unk178 == 2) {
                func_80178134(0x96, &o->unk034, 0x64, 0x80);
            }
            func_801B70F8(&o->unk034, 2, 0.0f, 0.8f);
        }
    }
}

/* Two pointer variables, and the ROM requires both.  The object arrives in
 * $a0 and is carried in TWO callee-saved registers for the whole function:
 *
 *     addu $s1, $a0, $zero     ; `o`, the parameter
 *     addu $s0, $s1, $zero     ; `p`, a copy of it
 *
 * Exactly the two if-TESTS of the middle block (0x100, and the second 0x25C)
 * address through $s1; every other reference -- 0x10C, the first 0x25C, the
 * func_80133998 argument, 0x34/0x38/0x3C, both 0x88 stores, the return's
 * 0x88/0x7C -- goes through $s0.  Measured, not assumed (scratch sweep, 2026-10-30):
 *   - one pointer throughout (either name): 66 insn, the copy is coalesced
 *     away and $s2 disappears with it (53/70 LCS);
 *   - `p` everywhere and `o` on any SINGLE use: 59-60/70, or 1-3/70 for
 *     the block-1 / 0x7C uses -- both middle tests must be `o`, nothing else;
 *   - the four natural inline-helper splits (block 1, then-body, else-body,
 *     return expression), all 16 subsets, `static __inline` with `o` passed
 *     straight in: every one coalesces to 66 insn -- an inline parameter only
 *     survives as its own pseudo when the argument is a computed expression
 *     (func_80191548's case), not a plain parameter;
 *   - block-scoped `Unk300 *p = o;` per statement group: coalesced, 66 insn.
 * So no tidier spelling reproduces the register split; this one is 70/70.
 * Why it is correct and not merely allocator-fitting: two live user pseudos
 * across every call is the ONLY way gcc 2.7 keeps a reg-reg copy of a
 * parameter (there is no copy-coalescing in global-alloc when both are live),
 * and the per-use sweep shows the ROM's register for each reference is fixed
 * by which name the source used there.
 *
 * `d` is written and never read: gcc 2.7 keeps stack-MEM stores to a local
 * aggregate, which is why the three swc1 survive while the same values stay
 * in $f12/$f14 for func_80147460.  0x7C and 0x88 are unk078.y and unk084.y.
 * The compare is in double against 0.1, hence cvt.d.s + c.lt.d.
 *
 * `__inline` without `static`, because the ROM has this function twice: here
 * and open-coded at the end of func_80193FC8.  The open-coded copy is also
 * what decides the two return statements: with `return f() < 0.1;` this copy
 * is the same 70 words and func_80193FC8's ends "bc1t / li 1 / move 0" where
 * the ROM has "bc1f / move 0 / li 1" (110/113). */
__inline s32 func_80193B14(Unk300 *o, Vec3f *pos) {
    Vec3f d;
    Unk300 *p = o;

    if (!(p->unkE4.instr.unk28 & 0x4000)) {
        if (p->unkE4.unk178 == 0) {
            func_80133998(p, 0xF, 1, 0, 0.0f);
        }
    }
    if (o->unkE4.instr.unk1C.i == 0) {
        d.x = pos->x - p->unk034.x;
        d.y = pos->y - p->unk034.y;
        d.z = pos->z - p->unk034.z;
        p->unk084.y = func_801496C8(func_80147460(d.x, d.z));
    } else if (o->unkE4.unk178 == 0) {
        p->unk084.y = func_80147000(0x274) / 100.0f;
    }
    if (func_8014944C(p->unk084.y, p->unk078.y) < 0.1) {
        return 1;
    }
    return 0;
}

/* `r` has to be a named local rather than "(f32)o->unkE4.instr.unk1C.i" written inside the
 * loop condition: as an expression cc1 keeps the converted value in a
 * caller-saved register and recomputes it, and the function comes out four
 * instructions short -- exactly the $f20/$f21 save/restore pair and the 8
 * bytes of frame they need.  A variable makes the quantity live across the
 * three calls, which is what puts it in a callee-saved $f20.  It is a value
 * that is read, not a construct added for the allocator.
 *
 * `p` is declared before `s` because the ROM puts it at frame-vars offset 0:
 * a 12-byte Vec3f rounded to 16 at 0x10, then the 24-byte Spread at 0x20, over
 * a 16-byte argument area.
 *
 * `__inline` without `static`: nothing calls this copy, and the ROM has the
 * whole body open-coded in func_80193D60 at 0x80193E78..0x80193F74 (there
 * the two locals sit at 0x18 and 0x28, over that function's 24-byte argument
 * area).  This copy is 77/77 with or without the keyword. */
__inline void func_80193C2C(Unk300 *o) {
    Vec3f p;
    Spread s;
    f32 r;

    s = o->unkE4.instr.unk04.area;
    r = o->unkE4.instr.unk1C.i;
    do {
        p.x = s.base.x + func_80147000((s32)s.range.x);
        if (o->unkD4->unk08 != 0) {
            p.y = s.base.y + func_80147000((s32)s.range.y);
        } else {
            p.y = o->unk034.y;
        }
        p.z = s.base.z + func_80147000((s32)s.range.z);
    } while (func_80148EBC(&o->unkE4.unk17C, &p) < r * r);
    o->unkE4.unk17C = p;
}

/* The wandering instruction.  While its timer runs (unk178 > 0) the enemy
 * flies or walks to the point it picked, 20 above its unk074; on the frame
 * the timer starts it takes up its walking animation instead.  When it
 * starts, or when it has arrived, it picks a new point in the instruction's
 * area (func_80193C2C, open-coded here), and a type 0x18 that has arrived
 * restarts its program.
 *
 * `p` once more: the ROM copies the argument to $s2 and uses the copy for
 * exactly one read, the type test at 0x80193F80; through `o` the function is
 * 151 words for 154.
 *
 * `r` is read unassigned on one path, and that is the ROM's (kept under the
 * owner's standing decision; see the note above func_80193FC8).  `r` is
 * $s1.  The path: 0x80193D94 `blez $v0,0x80193DE0` (the timer is not
 * running), 0x80193DE8 `bnez $v0,0x80193E60` (flag 0x4000 set), then
 * 0x80193E64 `sltu $v1,$zero,$s1`.  The stores it skips are the two
 * `addu $s1,$v0,$zero` at 0x80193DC4 and 0x80193DDC and the
 * `addu $s1,$zero,$zero` at 0x80193DF8, which sits in the delay slot of the
 * branch AFTER the one that leaves.  In C the read only happens when the
 * timer is negative (`unk178 == 0 ||` short-circuits at zero); the machine
 * code reads the register whenever the path is taken.  Assignments built,
 * against 154:
 *   `s32 r = 0;` and none in the arm                154 built, 105 in place
 *   `else { r = 0; if (!(flags & 0x4000)) {...} }`  154 built, 138 in place */
void func_80193D60(Unk300 *o) {
    Unk300 *p = o;
    f32 h = o->unk074 + 20.0f;
    s32 r;

    if (o->unkE4.unk178 > 0) {
        if (o->unkD4->unk08 == 1) {
            r = func_80193298(o, &o->unkE4.unk17C, h, o->unkE4.instr.unk28);
        } else {
            r = func_801936CC(o, &o->unkE4.unk17C, h, o->unkE4.instr.unk28);
        }
    } else if (!(o->unkE4.instr.unk28 & 0x4000)) {
        r = 0;
        if (o->unk020 == 0x18) {
            func_80133998(o, 0xD, 0, 0, 0.0f);
            func_80133998(o, 0xF, 1, 1, 0.0f);
        } else if (o->unkE4.instr.unk28 & 0x40000) {
            func_80133998(o, 9, 1, 0, 0.0f);
        } else {
            func_80133998(o, 0xF, 1, 0, 0.0f);
        }
    }
    if (o->unkE4.unk178 == 0 || r != 0) {
        func_80193C2C(o);
        if (r != 0) {
            if (p->unk020 == 0x18) {
                if (o->unkE4.unk178 > 0) {
                    func_80197794(o, 1, 0);
                }
            }
        }
    }
}

/* THE FOUR INSTRUCTIONS THAT TAKE A PLAYER, AND THE BUG THEY SHARE.
 *
 * func_80193FC8, func_8019418C, func_80194354 and func_80194548 each choose
 * a target from the instruction's flags: the player (0x40), the ball (0x80)
 * or the nearer of the two (0x100).  With none of the three set each prints
 * "NME_xxx:error no player specified" -- and then carries on into the code
 * that uses `target`, which nothing has assigned.  That is the game's bug,
 * written four times, and the message is its own witness.  It is kept as
 * the ROM has it under the owner's standing decision that an unassigned
 * read the ROM itself performs is recovered source (as `pick` in
 * func_8016A058 and `sp50` in func_801648E0).
 *
 * What makes it the ROM's and not a spelling: on the error path the register
 * that holds `target` is read and no instruction on that path writes it.
 * Each function's comment gives the path, the read, the stores the path
 * skips, and what an assignment costs at each place one could stand
 * (rcmp.py, relocations resolved; "built" is the word count against the
 * ROM's).
 *
 * NME_FACEPLAYER: func_80193B14 with the target's position.
 *
 * `target` is $s1.  The path: 0x80193FEC and 0x80193FF8 (neither 0x40 nor
 * 0x80), 0x80194010 `beqz $v0,0x80194064` (not 0x100), 0x80194064..80 (the
 * message; the one register written is `addu $s0,$s2,$zero`), then
 * 0x80194084 on, where 0x801940C0 reads `lwc1 $f12,0x0($s1)`.  The stores
 * that path skips are the three `lui/addiu $s1` at 0x80194000, 0x8019402C
 * and 0x80194054.  Assignments built, against 113:
 *   `Vec3f *target = NULL;`                         114 built, 111 LCS
 *   `target = NULL;` after the message              114 built, 112 LCS
 *   `target = &D_802902D8.unk34;` after the message 114 built, 108 LCS
 *   `return 0;` after the message                   114 built, 103 LCS */
s32 func_80193FC8(Unk300 *o, s32 flags) {
    Vec3f *target;

    if (flags & 0x40) {
        target = &D_802902D8.unk34;
    } else if (flags & 0x80) {
        target = &D_8029F978.unk34;
    } else if (flags & 0x100) {
        if (func_80148EBC(&D_802902D8.unk34, &o->unk034) < func_80148EBC(&D_8029F978.unk34, &o->unk034)) {
            target = &D_802902D8.unk34;
        } else {
            target = &D_8029F978.unk34;
        }
    } else {
        func_80139D70(sprintf(D_8025D578, "NME_FACEPLAYER:error no player specified\n"));
    }
    return func_80193B14(o, target);
}

/* NME_FOLLOWPLAYER: walk (func_801936CC) or, for an enemy whose unkD4->unk08
 * is 1, fly (func_80193298) to the target's position plus the instruction's
 * offset.  The target is the player (flag 0x40), the ball (0x80) or the
 * nearer of the two (0x100); it gives up, returning 0, while the player or
 * the ball is in a state that cannot be followed, and when the enemy has a
 * home box (unk1AC, a size above zero) that the target is outside.
 *
 * Two things here are the ROM's and one is not:
 *  - `in` is a variable.  The ROM keeps o+0xE4 in $s2 from the top and reads
 *    the operands off it; with o->unkE4.instr written out at each use the
 *    function is 111 words for 114 (97/114 LCS).
 *  - The two "cannot be followed" tests are written in both places they
 *    apply; cross-jumping merges them, as it does the stores to `target`.
 *  - NOT decided: `r`.  "if (..) return f(); else return g();" in the form
 *    "if (!=) return g(); return f();" is byte-identical; the plain
 *    "if (==) return f(); return g();" puts the calls the other way round
 *    (111/114).  The result variable keeps the if/else its two siblings
 *    have.
 *
 * The unassigned read (see the note above func_80193FC8): `target` is $s0.
 * The path: 0x801941D0 `beqz $v0,0x80194274` (none of the three flags),
 * 0x80194274..90 (the message; nothing written but $a0, $a1 and $v0), then
 * 0x80194294 on, where 0x801942AC hands `addu $a1,$s0,$zero` to
 * func_80148F10 and 0x801942BC reads `lwc1 $f0,0x0($s0)`.  The stores it
 * skips are the `lui/addiu $s0` at 0x80194240 and 0x80194264.  Assignments
 * built, against 114:
 *   `Vec3f *target = NULL;`                         115 built
 *   `target = NULL;` after the message              113 built, 111 LCS
 *   `target = &D_802902D8.unk34;` after the message 127 built, 107 LCS
 *   `return 0;` after the message                   115 built, 112 LCS */
s32 func_8019418C(Unk300 *o) {
    s32 r;
    Instr *in = &o->unkE4.instr;
    Vec3f *target;
    Vec3f v;

    if (in->unk28 & 0x40) {
        if (D_8028FBD8.unk1E != 0) {
            return 0;
        }
        if (D_802902D8.unkD4->unk04 == 0x1C) {
            return 0;
        }
        target = &D_802902D8.unk34;
    } else if (in->unk28 & 0x80) {
        if (D_8029F468.unk1E == 2) {
            return 0;
        }
        target = &D_8029F978.unk34;
    } else if (in->unk28 & 0x100) {
        if (func_80148EBC(&D_802902D8.unk34, &o->unk034) < func_80148EBC(&D_8029F978.unk34, &o->unk034)) {
            if (D_8028FBD8.unk1E != 0) {
                return 0;
            }
            if (D_802902D8.unkD4->unk04 == 0x1C) {
                return 0;
            }
            target = &D_802902D8.unk34;
        } else {
            if (D_8029F468.unk1E == 2) {
                return 0;
            }
            target = &D_8029F978.unk34;
        }
    } else {
        func_80139D70(sprintf(D_8025D578, "NME_FOLLOWPLAYER:error no player specified\n"));
    }
    if (o->unkE4.unk1AC.range.x > 0.0f) {
        if (!func_80148F10(&o->unkE4.unk1AC, target)) {
            return 0;
        }
    }
    v.x = target->x + in->unk04.ofs.x;
    v.y = target->y + in->unk04.ofs.y;
    v.z = target->z + in->unk04.ofs.z;
    if (o->unkD4->unk08 == 1) {
        r = func_80193298(o, &v, in->unk1C.f, in->unk28);
    } else {
        r = func_801936CC(o, &v, in->unk1C.f, in->unk28);
    }
    return r;
}

/* NME_FLEEPLAYER: head for a point 256 times as far from the target as the
 * enemy is now, on the far side, until the horizontal distance exceeds the
 * instruction's first operand (an int here); returns 1 once it does.
 * `in` is required as in func_8019418C (122 words for 125 without).
 *
 * The unassigned read (see the note above func_80193FC8): `target` is $s1.
 * The path: 0x801943A8 `beqz $v0,0x801943FC` (none of the three flags),
 * 0x801943FC..0x80194418 (the message; sprintf's delay slot is a nop), then
 * 0x8019441C on, where 0x80194420 reads `lwc1 $f0,0x0($s1)`.  The stores it
 * skips are the `lui/addiu $s1` at 0x80194398, 0x801943C4 and 0x801943EC.
 * Assignments built, against 125:
 *   `Vec3f *target = NULL;`                         126 built
 *   `target = NULL;` after the message              125 built, 124 in place:
 *                                the store fills the delay slot the ROM has empty
 *   `target = &D_802902D8.unk34;` after the message 125 built, 109 in place
 *   `return 0;` after the message                   125 built, 97 in place */
s32 func_80194354(Unk300 *o) {
    Instr *in = &o->unkE4.instr;
    Vec3f *target;
    Vec3f v;

    if (in->unk28 & 0x40) {
        target = &D_802902D8.unk34;
    } else if (in->unk28 & 0x80) {
        target = &D_8029F978.unk34;
    } else if (in->unk28 & 0x100) {
        if (func_80148EBC(&D_802902D8.unk34, &o->unk034) < func_80148EBC(&D_8029F978.unk34, &o->unk034)) {
            target = &D_802902D8.unk34;
        } else {
            target = &D_8029F978.unk34;
        }
    } else {
        func_80139D70(sprintf(D_8025D578, "NME_FLEEPLAYER:error no player specified\n"));
    }
    v.x = o->unk034.x - target->x;
    v.y = o->unk034.y - target->y;
    v.z = o->unk034.z - target->z;
    if (sqrtf(v.x * v.x + v.z * v.z) > in->unk04.flags) {
        return 1;
    }
    v.x *= 256.0f;
    v.y *= 256.0f;
    v.z *= 256.0f;
    v.x = o->unk034.x + v.x;
    v.y = o->unk034.y + v.y;
    v.z = o->unk034.z + v.z;
    if (o->unkD4->unk08 == 1) {
        func_80193298(o, &v, 2.0f, in->unk28);
    } else {
        func_801936CC(o, &v, 2.0f, in->unk28);
    }
    return 0;
}

/* NME_CHARGE: on the instruction's first frame, and again whenever
 * func_80160E80 says the way to the target is not clear, aim at a point far
 * beyond the target (unk17C) and keep heading for it; once the way is clear
 * on a later frame the aim is frozen (unk188).
 *
 * Two pointers to one address, and the ROM has both: `addiu $s5,$s2,0xE4`
 * and `addu $s3,$s5,$zero`, with the instruction's flags read off $s5 and
 * unk178 / unk17C / unk188 off $s3.  One pointer for both is 128 words for
 * 131 whichever it is, and neither is 125.  That $s3 reaches +0x178 from
 * o+0xE4 is what shows the enemy's state to be one object based there.
 *
 * The unassigned read (see the note above func_80193FC8): `target` is $s1.
 * The path: 0x801945A4 `beqz $v0,0x801945F8` (none of the three flags),
 * 0x801945F8..0x80194614 (the message; sprintf's delay slot is a nop), then
 * 0x80194618 on, where 0x80194634 hands `addu $a1,$s1,$zero` to
 * func_80160E80 and 0x80194654 reads `lwc1 $f0,0x0($s1)`.  The stores it
 * skips are the `lui/addiu $s1` at 0x80194594, 0x801945C0 and 0x801945E8.
 * Assignments built, against 131:
 *   `Vec3f *target = NULL;`                         132 built
 *   `target = NULL;` after the message              131 built, 130 in place:
 *                                the store fills the delay slot the ROM has empty
 *   `target = &D_802902D8.unk34;` after the message 131 built, 115 in place
 *   `return;` after the message                     131 built, 103 in place */
void func_80194548(Unk300 *o) {
    Instr *in = &o->unkE4.instr;
    NmeAi *ai = &o->unkE4;
    Vec3f *target;
    Vec3f v;

    if (in->unk28 & 0x40) {
        target = &D_802902D8.unk34;
    } else if (in->unk28 & 0x80) {
        target = &D_8029F978.unk34;
    } else if (in->unk28 & 0x100) {
        if (func_80148EBC(&D_802902D8.unk34, &o->unk034) < func_80148EBC(&D_8029F978.unk34, &o->unk034)) {
            target = &D_802902D8.unk34;
        } else {
            target = &D_8029F978.unk34;
        }
    } else {
        func_80139D70(sprintf(D_8025D578, "NME_CHARGE:error no player specified\n"));
    }
    if (ai->unk178 == 0) {
        ai->unk188 = 0;
    }
    if (ai->unk188 == 0) {
        if (!func_80160E80(o, target, 1.0f) || ai->unk178 == 0) {
            v.x = o->unk034.x - target->x;
            v.y = o->unk034.y - target->y;
            v.z = o->unk034.z - target->z;
            v.x *= 256.0f;
            v.y *= 256.0f;
            v.z *= 256.0f;
            v.x = o->unk034.x - v.x;
            v.y = o->unk034.y - v.y;
            v.z = o->unk034.z - v.z;
            ai->unk17C = v;
        } else {
            ai->unk188 = 1;
        }
    }
    if (o->unkD4->unk08 == 1) {
        func_80193298(o, &ai->unk17C, 2.0f, in->unk28);
    } else {
        func_801936CC(o, &ai->unk17C, 2.0f, in->unk28);
    }
}

/* The three-store block at the bottom is in source order 058, 060, 05C even
 * though the ROM EMITS 05C, 058, 060.  sched1 reordered the stores: gcc 2.7's
 * memrefs_conflict_p proves three struct MEMs at distinct constant offsets off
 * one base cannot overlap, so they carry no dependency on each other and the
 * scheduler is free to move them.  All six orders were measured -- 93/93 for
 * this one, 89/93 for three of the others, 86/93 for the last two.  This is a
 * counter-example to the "stores never reorder among themselves in sched1"
 * rule in tools/MATCHING_GUIDE.md: that holds only where the addresses cannot
 * be distinguished.
 *
 * `d` is read unassigned when flag 0x800000 comes with neither 0x40 nor
 * 0x80, and that is the ROM's (kept under the owner's standing decision; see
 * the note above func_80193FC8).  `d` is $f20.  The path: 0x80194824
 * `beqz $v0,0x80194840` (0x80 clear, 0x40 found clear just before), then
 * 0x80194848 `c.lt.s $f20,$f0`.  The one store of $f20 in the function is
 * `mov.s $f20,$f0` at 0x8019483C, behind the call both flagged arms share,
 * and the path skips it.  The original evidently relied on one of the two
 * flags always accompanying 0x800000.  Assignments built, against 93:
 *   `f32 d = 0.0f;`                          93 built, 82 in place
 *   `else { d = 0.0f; }` as a third arm      91 built
 *   `else { return; }` as a third arm        89 built
 *
 * 50.0f reaches func_8016049C as a bare `lui $a2,0x4248`, not a pooled load:
 * an f32 argument past the first two goes in a GPR as a word under o32. */
void func_80194754(Unk300 *o) {
    f32 d;

    if (o->unkE4.unk178 == 0) {
        if (!(o->unkE4.instr.unk28 & 0x1)) {
            VEC_ZERO(&o->unk058);
        }
        o->unk058.y = o->unkE4.instr.unk04.area.base.y;
        func_8016049C(o, o->unkE4.instr.unk04.area.base.z, 50.0f);
        if (!(o->unkE4.instr.unk28 & 0x4000)) {
            func_80133998(o, 7, 0, 0, 0.0f);
        }
        if (o->unk020 == 0x1D) {
            func_80178134(0x13, &o->unk034, 0x64, 0x80);
        }
    }
    if (o->unkE4.instr.unk28 & 0x800000) {
        if (o->unkE4.instr.unk28 & 0x40) {
            d = func_80148DB0(&o->unk034, &D_802902D8.unk34);
        } else if (o->unkE4.instr.unk28 & 0x80) {
            d = func_80148DB0(&o->unk034, &D_8029F978.unk34);
        }
        if (d < 15.0f) {
            o->unk058.x = o->unk058.x * 0.5;
            o->unk058.z = o->unk058.z * 0.5;
            o->unk058.y = o->unk058.y - 0.8;
        }
    }
}

/* The circling instruction: the enemy's target (unk17C) is a point at the
 * instruction's radius (operand +0x1C) from its centre (+4..+0xC), carried
 * round by the angle unk18C about the axis flags 8 / 0x10 / 0x20 choose, and
 * it flies or walks after it.  While it keeps within 20 units of the point
 * the angle advances by speed * k / radius a frame (backwards with flag
 * 0x400), and unk084 / unk078 are set so that it faces along the circle;
 * when it has fallen behind, it stops banking and makes straight for the
 * point (flags 0x200 and 0x1000 are dropped for that frame).
 *
 * `ai` and `in` are both o+0xE4, as in func_80194548: $s1 for the state
 * (unk178 after the first test, unk17C, the two angles, unk196 and, once,
 * the instruction's flags), its copy $s2 for the operands.  The first-frame
 * block is written through `o`; that is where the ROM has 0x25C($s0),
 * 0x10C($s0) and 0x270/0x274($s0).  The three 1.0f are three literals: the
 * pool has three (0x8010A2B0..B8). */
s32 func_801948C8(Unk300 *o) {
    f32 k = 1.12f;
    s32 axis = 1;
    NmeAi *ai = &o->unkE4;
    Instr *in = &o->unkE4.instr;
    Vec3f v;
    s32 flags;

    if (o->unk020 == 0x18) {
        k = 0.7f;
    }
    if (o->unkE4.unk178 == 0) {
        if (o->unkE4.instr.unk28 & 0x400) {
            o->unkE4.unk18C = o->unkE4.unk190 = 3.141592654f;
        } else {
            o->unkE4.unk18C = o->unkE4.unk190 = 0.0f;
        }
    }
    flags = in->unk28;
    if (func_80148EBC(&ai->unk17C, &o->unk034) < 400.0f) {
        o->unk058.x = o->unk058.x * 0.9;
        o->unk058.y = o->unk058.y * 0.9;
        o->unk058.z = o->unk058.z * 0.9;
        if (ai->unk178 > 0) {
            if (ai->instr.unk28 & 0x400) {
                ai->unk18C = func_801496C8(ai->unk18C - o->unkD0->unk0C * k / in->unk1C.f);
            } else {
                ai->unk18C = func_801496C8(ai->unk18C + o->unkD0->unk0C * k / in->unk1C.f);
            }
            ai->unk190 = func_801496C8(ai->unk190 + o->unkD0->unk0C * k / in->unk1C.f);
        }
        if (in->unk28 & 0x20) {
            if (in->unk28 & 0x400) {
                o->unk084.y = 4.712388981f;
                o->unk078.x = func_801496C8(ai->unk190 + 3.141592654);
            } else {
                o->unk084.y = 1.570796327f;
                o->unk078.x = func_801496C8(ai->unk18C + 3.141592654);
            }
        } else if (in->unk28 & 8) {
            if (in->unk28 & 0x400) {
                o->unk084.y = 0.0f;
                o->unk084.x = func_801496C8(ai->unk190 + 3.141592654);
            } else {
                o->unk084.y = 3.141592654f;
                o->unk084.x = func_801496C8(ai->unk18C + 3.141592654);
            }
        }
    } else {
        o->unk084.x = 0.0f;
        if (ai->unk196 > 0) {
            ai->unk196++;
        }
        if (flags & 0x200) {
            flags &= ~0x200;
        }
        if (flags & 0x1000) {
            flags &= ~0x1000;
        }
    }
    if (!(flags & 0x1000)) {
        if (flags & 0x10) {
            func_80149428(&v, &ai->unk17C, &o->unk034);
            func_80149604(&v);
            o->unk084.y = func_801496C8(func_80147460(v.x, v.z));
        }
    }
    VEC_ZERO(&v);
    if (in->unk28 & 8) {
        v.y = 1.0f;
        axis = 0;
    }
    if (in->unk28 & 0x10) {
        v.x = 1.0f;
        axis = 1;
    }
    if (in->unk28 & 0x20) {
        v.y = 1.0f;
        axis = 2;
    }
    func_8014915C(&v, &v, ai->unk18C, axis);
    v.x *= in->unk1C.f;
    v.y *= in->unk1C.f;
    v.z *= in->unk1C.f;
    ai->unk17C.x = v.x + in->unk04.ofs.x;
    ai->unk17C.y = v.y + in->unk04.ofs.y;
    ai->unk17C.z = v.z + in->unk04.ofs.z;
    if (o->unkD4->unk08 == 1) {
        func_80193298(o, &ai->unk17C, -1.0f, flags);
    } else {
        func_801936CC(o, &ai->unk17C, -1.0f, flags);
    }
    return 0;
}

/* NOT a switch, and that is proved rather than guessed.  The ROM dispatches
 * "beq x,25" / "slti x,26 + bnez" / "bne x,26", i.e. an equality test against
 * 25 followed by a LOW-BOUND test against 26.  gcc 2.7.2.3's emit_case_nodes
 * (stmt.c:5600) emits a case node's own equality test BEFORE any bound test it
 * needs, and every bound test compares against that same node's own low/high
 * -- so "beq K" followed by a bound test against K+1 is unreachable from any
 * case tree.  Measured: the two-case switch spelling is 24/26, exactly the
 * "slti + bnez" pair short.  The three explicit comparisons are 26/26.
 *
 * The branch polarity fixes which arm was the "then": gcc's do_jump lays the
 * then-body inline and jumps forward on a false condition, and the ROM has the
 * unk178 path inline with "beq 25" jumping forward to the func_801A9054 call.
 * So the first test is "!= 25" with the else holding the 25 case; spelling it
 * "== 25" with an else puts the wrong body inline (measured).
 *
 * "o->unk020 >= 26" assembles identically to "> 25"; the bytes do not
 * discriminate and no claim is made about which the original used. */
void func_80194CC8(Unk300 *o) {
    if (o->unk020 != 25) {
        if (o->unk020 > 25) {
            if (o->unk020 == 26) {
                if (o->unkE4.unk178 == 1) {
                    func_80133998(o, 0, 0, 0, 0);
                }
            }
        }
    } else {
        func_801A9054(o, 3, 0);
    }
}

/* An enemy takes hold of the ball (flag 0x80) or of the player (0x40) at
 * `pos`; arg2 is recorded with it when flag 0x20000 is set, -1 otherwise.
 * First whatever is held already is let go: the player drops the ball if he
 * has it (with a 0.1 nudge along x, and out of state 0x21 through
 * func_80167604(9)), and an enemy holding either drops it (func_801963AC /
 * func_801964B0).  Nothing happens while D_801EC740 is 2.
 *
 * Every global here is a member of the object that owns it (the two actor
 * records, the 0x5AC-byte object at 0x8028FBD8, the one at 0x8029F468, the
 * one at 0x8028F9C8); the ROM's `la` + `0(reg)` pairs are the members
 * touched twice in a block, and `&D_802902D8.unk58` comes off
 * `&D_802902D8.unk34` as +0x24.
 *
 * In the drop, the flag clear is written ahead of the nudge: the ROM emits
 * the nudge's loads and the flag's in one run either way, but with the
 * nudge first the `unk2C = NULL` store sinks below them (162/174).
 * D_8028FBD8.unk23 is cleared twice on the ball path; that is the ROM's
 * (0x80194E64 and 0x80194EE0). */
void func_80194D30(Unk300 *o, Vec3f *pos, s32 arg2, s32 flags) {
    if (D_801EC740 == 2) {
        return;
    }
    if (D_8028F9C8.unk100 == &D_8029F978.unk34) {
        D_8028F9C8.unk100 = &D_802902D8.unk34;
        D_8028F9C8.unk108 = &D_802902D8.unk58;
    }
    if (D_8029F978.unk2C != NULL) {
        if (D_8029F978.unk2C == &D_802902D8) {
            D_8029F978.unk2C = NULL;
            D_802902D8.unk28 &= ~0x40;
            D_8029F978.unk34.x = D_8029F978.unk34.x + 0.1;
            if (D_802902D8.unkD4->unk04 != 0x21) {
                func_80167604(9);
                D_8028FBD8.unk00 = 10;
            }
        } else {
            func_801963AC();
        }
    }
    if (flags & 0x80) {
        if (D_8029F468.unk04 != NULL) {
            func_801963AC();
        }
        D_8028FBD8.unk23 = 0;
        D_8029F978.unk2C = (Actor *)o;
        D_8029F468.unk1E = 1;
        D_8029F468.unk04 = o;
        D_8029F468.unk08 = *pos;
        if (flags & 0x20000) {
            D_8029F468.unk14 = arg2;
        } else {
            D_8029F468.unk14 = -1;
        }
        D_8029F468.unk16 = 0;
        D_8028FBD8.unk23 = 0;
        D_8029F978.unk28 &= ~1;
        D_8029F468.unk110 = o->unk078;
    } else if (flags & 0x40) {
        if (D_8028FBD8.unk4F0 != NULL) {
            func_801964B0();
        }
        D_8028FBD8.unk16 = 3;
        D_802902D8.unk2C = (Actor *)o;
        D_8028FBD8.unk502 = 0;
        D_8028FBD8.unk23 = 0;
        D_8028FBD8.unk4F0 = (Actor *)o;
        if (flags & 0x20000) {
            D_8028FBD8.unk500 = arg2;
        } else {
            D_8028FBD8.unk500 = -1;
        }
        D_8028FBD8.unk4F4 = *pos;
        D_802902D8.unk28 &= ~1;
    }
}

/* Once a frame, over every enemy: keeps its two sounds going, then either
 * runs it (func_80195224) or, when it is asleep, only carries its position
 * to the sprites of its model's root node.  An enemy runs when its type has
 * flag 0x200000, when the frame counter is at zero, when it is the one the
 * player is holding, when it is within sqrt(D_801EC7DA^2 + 40000) of the
 * camera's actor D_8028F8E0, or when it is a type 9 with its first sound
 * playing.  Two flags are cleared for the next frame either way.
 *
 * Everything is written off D_802996E8[i]; there is no pointer to the
 * record.  The ROM keeps i*0x300 in $s0 and adds it to the symbol at each
 * read (`lui $at / addu $at,$at,$s0 / lh %lo(D_80299708)($at)`), which is
 * the array reference; the four walking pointers are loop.c's.  The
 * `count > 0` ahead of the inner loop is the ROM's second `blez`.
 *
 * The inner loop reads the node's first sprite pointer as an ARRAY of
 * 0x18-byte sprites (`unk2C[0][j]`, the giv steps 0x18), where
 * func_80191120 and func_8019149C treat unk2C[i] as `count` separate
 * pointers.  The two agree only for a count of 1; that is the ROM's, at
 * 0x80195148..0x801951A4. */
void func_80194FE8(void) {
    s32 i;
    s32 j;

    for (i = 0; i < D_801F0198; i++) {
        func_80178760(&D_802996E8[i].unk2C8[0]);
        func_80178760(&D_802996E8[i].unk2C8[1]);
        if ((D_801ED8F0[D_802996E8[i].unk020].unk44 & 0x200000) || D_802004E0 == 0 ||
            D_8029F468.unk04 == &D_802996E8[i] ||
            func_80148EBC(&D_802996E8[i].unk034, &D_8028F8E0.unk34) <= D_801EC7DA * D_801EC7DA + 40000 ||
            (D_802996E8[i].unk020 == 9 && D_802996E8[i].unk2C8[0].handle != 0)) {
            func_80195224(i);
        } else if (D_802996E8[i].unkC8->unk0C->count > 0) {
            for (j = 0; j < D_802996E8[i].unkC8->unk0C->count; j++) {
                if (D_802996E8[i].unkC8->unk0C->unk2C[0][j].unk04 != NULL) {
                    D_802996E8[i].unkC8->unk0C->unk2C[0][j].unk04->unk0C = D_802996E8[i].unk034;
                }
            }
        }
        D_802996E8[i].unkE4.unk198 &= ~8;
        D_802996E8[i].unk028 &= ~0x04000000;
    }
}

/* Runs enemy `idx` for a frame.  A live one (unk022, and not held off by
 * flag 0x100): a type 8 that has come upright restarts its program; the
 * three countdowns in unk1D0 tick and report to func_801AE0CC when they
 * reach zero; func_8015D020 moves it; it is told when the ball hits it
 * (func_80196610); then whichever of the countdowns is running decides what
 * it does -- func_801966D8, the 0x3A change (func_80195794), a pair of
 * sparkles over its head, or, with none running, its program
 * (func_80198C20).  A type 0x1D close under the player picks him up.  A
 * dead one only counts unkD4->unk30 down.
 *
 * Written off D_802996E8[idx] throughout, like func_80194FE8: the ROM
 * recomputes idx * 0x300 after every call and adds it to the member's own
 * address.  Where it wants the record's address it forms it from whichever
 * member address it already has in the block (&...unkE4 - 0xE4 at
 * 0x801952E4, &...unk1D0 - 0x2B4 at 0x80195324, &...unk034 - 0x34 at
 * 0x801956EC), which is cse relating addresses inside one symbol.
 *
 * The three float tests at the end are three nested `if`s: joined with &&
 * the first two are folded into one flag computation (345/348).  The
 * integer tests ahead of them compile the same joined or nested. */
void func_80195224(s32 idx) {
    s32 i;
    Vec3f v;
    f32 d;
    f32 dy;

    if (D_802996E8[idx].unk022 != 0 && !(D_802996E8[idx].unkE4.unk198 & 0x100)) {
        if (D_802996E8[idx].unk020 == 8) {
            if (((D_802996E8[idx].unk0AC.w > 0.0f) ? D_802996E8[idx].unk0AC.w : -D_802996E8[idx].unk0AC.w) <= 0.05) {
                D_802996E8[idx].unkE4.unk1D0[0] = 1;
                D_802996E8[idx].unkE4.unk16C = D_802996E8[idx].unkE4.unk4C;
                func_80197794(&D_802996E8[idx], 0, 1);
            }
        }
        for (i = 0; i < 3; i++) {
            if (D_802996E8[idx].unkE4.unk1D0[i] > 0) {
                D_802996E8[idx].unkE4.unk1D0[i]--;
                if (D_802996E8[idx].unkE4.unk1D0[i] == 0) {
                    func_801AE0CC(&D_802996E8[idx], i);
                }
            }
        }
        if (D_8029F468.unk04 == &D_802996E8[idx]) {
            D_8029F468.unk110 = D_802996E8[idx].unk078;
        }
        func_8015D020(&D_802996E8[idx]);
        if ((D_802996E8[idx].unkE4.unk198 & 0x200) && (D_802996E8[idx].unk028 & 0x4000000)) {
            if (D_8029F468.unk1F == 1) {
                if (D_8029F978.unk74 > 5.0f) {
                    if (D_8029F978.unk2C == NULL || (D_8028FBD8.unk23 != 0 && D_80290188[21] == 0)) {
                        func_80196610(&D_802996E8[idx]);
                    }
                }
            }
        }
        if (D_802996E8[idx].unk022 != 0) {
            if (D_802996E8[idx].unkE4.unk1D0[1] != 0) {
                func_801966D8(&D_802996E8[idx]);
            } else if (D_802996E8[idx].unkE4.unk1D0[0] == 0) {
                if (D_802996E8[idx].unkE4.unk1D0[2] == 0) {
                    func_80198C20(&D_802996E8[idx]);
                } else {
                    func_80195794(&D_802996E8[idx]);
                }
            } else {
                func_80149318(&v, &D_802996E8[idx].unk034);
                v.y = D_802996E8[idx].unk034.y + D_802996E8[idx].unk030;
                if (D_802996E8[idx].unk020 == 0x20) {
                    v = D_802996E8[idx].unkD8->unk058[1].unk00;
                    v.y += 20.0f;
                }
                func_801971A8(&v);
            }
        } else {
            if (D_802996E8[idx].unk2C8[0].handle != 0) {
                func_80178704(&D_802996E8[idx].unk2C8[0]);
            }
            if (D_802996E8[idx].unk2C8[1].handle != 0) {
                func_80178704(&D_802996E8[idx].unk2C8[1]);
            }
        }
        if (D_802996E8[idx].unk020 == 0x1D && D_802902D8.unkD4->unk04 != 0x2A && !func_8015C4C8() &&
            D_802902D8.unkD4->unk04 != 0x24 && D_802902D8.unkD4->unk04 != 9 &&
            D_802902D8.unkD4->unk04 != 0x1C && D_802902D8.unkD4->unk04 != 0x12 && D_8028FBD8.unk546 == 0) {
            d = func_80148DB0(&D_802902D8.unk34, &D_802996E8[idx].unk034);
            dy = D_802902D8.unk34.y - D_802996E8[idx].unk034.y;
            if (dy > 0.0f) {
                if (dy < 40.0f) {
                    if (d < 20.0f) {
                        D_802902D8.unk2C = (Actor *)&D_802996E8[idx];
                        D_8028FBD8.unk502 = 0;
                        D_8028FBD8.unk23 = 0;
                        func_80167604(0x24);
                        func_80133998(&D_802996E8[idx], 5, 1, 0, 0.0f);
                        D_802996E8[idx].unkE4.unk1D0[0] = 0;
                    }
                }
            }
        }
    } else if (D_802996E8[idx].unkD4->unk30 != 0) {
        D_802996E8[idx].unkD4->unk30--;
    }
}

/* Turns an enemy into a type 0x3A and back (flag 0x10 of unk198 says which
 * it is now; unk1D0[2] at 0x32 or more asks for a change).  Either way the
 * model halves in size each frame until it is under 0.001, is swapped --
 * its own model released and D_802996E4's shared one put in its place, or
 * its type's model loaded again -- and then grows back towards the size it
 * should have, half the remaining difference a frame.
 *
 * func_80191548 is `__inline`: both swaps have its body open-coded
 * (0x80195844.. with the count at the constant 0x802996E2, i.e.
 * D_802996A8[0x3A], and 0x80195AE4.. with the type in $s4), each with its
 * own copy of releaseMeshNode's address-taken pointer at 0x18($sp).
 *
 * What the ROM decided:
 *  - The scale is re-read after it is stored (`swc1 $f0,0xBC` /
 *    `lwc1 $f0,0xBC`) wherever another member store lies between in the
 *    source: a store through a pointer forgets every cached struct member in
 *    cse (note_mem_written sets `nonscalar`).  So the three halvings are
 *    three statements followed by a test of unkBC, and growing is
 *    `unkBC = ...; unkC0 = unkBC; unkC4 = unkBC;` -- the first copy still
 *    has the register, the second reloads.
 *  - The four angle zeroes at the end are one chain: the ROM stores them
 *    from one $f0 in the order 0x8C, 0x80, 0x84, 0x78, and the same register
 *    then serves unkD4->unk18 and func_80133998's float argument.  As four
 *    statements they are `sw $zero` each (329/336).  Whether unk18 was part
 *    of the chain the ROM does not say; both are byte-identical.
 *  - The two identical "grow" tails are cross-jumped; they are written out
 *    in both arms. */
void func_80195794(Unk300 *o) {
    s32 flags;

    func_8019A47C(o);
    if (o->unkE4.unk198 & 0x10) {
        if (o->unkE4.unk1D0[2] < 0x32) {
            o->unkBC = o->unkBC * 0.5;
            o->unkC0 = o->unkC0 * 0.5;
            o->unkC4 = o->unkC4 * 0.5;
            if (o->unkBC <= 0.001) {
                func_8015CB44(o);
                func_80191548(o, 0x3A);
                func_80151FD0(&o->unkC8, func_80139CA0(D_801F00A8[o->unk020]), D_801F00A8[o->unk020], 1);
                o->unkE4.unk198 &= ~0x10;
                func_801B7764(&o->unk034, 5, 0x13);
                func_80195CD4(o, o->unk020);
                func_80197794(o, 0, 1);
                o->unkDC->unk4C = 1.0f;
                o->unk034.y = o->unk034.y + (func_8019655C(o) - D_801EEB58);
            }
        } else if (o->unkBC < D_801F00A0 - 0.001) {
            o->unkBC = o->unkBC + (D_801F00A0 - o->unkBC) / 2.0f;
            o->unkC0 = o->unkBC;
            o->unkC4 = o->unkBC;
        } else {
            o->unkBC = o->unkC0 = o->unkC4 = D_801F00A0;
        }
    } else if (o->unkE4.unk1D0[2] < 0x32) {
        if (o->unkBC < D_801EFDE4[o->unk020].scale - 0.001) {
            o->unkBC = o->unkBC + (D_801EFDE4[o->unk020].scale - o->unkBC) / 2.0f;
            o->unkC0 = o->unkBC;
            o->unkC4 = o->unkBC;
        } else {
            o->unkBC = o->unkC0 = o->unkC4 = D_801EFDE4[o->unk020].scale;
            o->unkE4.unk1D0[2] = 1;
        }
    } else {
        o->unkBC = o->unkBC * 0.5;
        o->unkC0 = o->unkC0 * 0.5;
        o->unkC4 = o->unkC4 * 0.5;
        if (o->unkBC <= 0.001) {
            func_8015CB44(o);
            func_80191548(o, o->unk020);
            o->unkC8 = D_802996E4;
            if (D_801E7530[0].unk01 != 0x17) {
                func_8014D61C(0, 0xC8, 0, 0xFA, -0x1E);
            }
            flags = o->unkE4.unk198;
            func_80195CD4(o, 0x3A);
            o->unkE4.unk198 |= 0x10;
            func_801B7764(&o->unk034, 5, 0x13);
            if (flags & 0x40) {
                o->unkE4.unk198 |= 0x40;
            }
            if (flags & 0x80) {
                o->unkE4.unk198 |= 0x80;
            }
            if (D_8029F468.unk04 == o) {
                func_801963AC();
            }
            if (D_8028FBD8.unk4F0 == (Actor *)o) {
                func_801964B0();
            }
            if (D_801E7530[0].unk01 == 0x17) {
                o->unkE4.unk188 = o->unkD4->unk02;
            } else {
                o->unkE4.unk188 = 0;
            }
            o->unk078.x = o->unk084.x = o->unk078.z = o->unk084.z = 0.0f;
            o->unkD4->unk18.f = 0.0f;
            func_80133998(o, 5, 0, 0, 0.0f);
        }
    }
}

/* The chain stores right to left, so the ROM's 0xC4,0xC0,0xBC order comes
 * from naming unkBC leftmost. */
void func_80195CD4(Unk300 *o, s32 idx) {
    o->unkD0 = &D_801ED8F0[idx];
    func_80191284(o, idx);
    func_80133900(o);
    func_8015C840(o);
    o->unkBC = o->unkC0 = o->unkC4 = 0.0f;
    func_801919F4(o, idx);
}

/* An enemy dies.  Its sounds stop; if it was marked to leave a collectible
 * (flag 0x40 of unk198 and not yet 0x80) a "Garib" is made where it stood,
 * in a group created on first use; the ball lets go of it; and it goes out
 * with the effects of its type -- nothing more than a puff and a sound for
 * one that dies as a 0x3A.
 *
 * The switch is on the type and its blocks are in the order the ROM has
 * them, which is the source's (0x27, 0x28, 0x23, then 0x1C falling into 0x25
 * into 0x24 into 9, then the five that only make the sound).  The two
 * `!= 0x1C` tests inside the fall-through are the ROM's: 0x80196188 and
 * 0x801961BC each reload the type and skip.  The types that fall through
 * also take one off enemy 0's unkD4->unk00 and set its unk30 to 0x14: the
 * ROM addresses 0x802997BC absolutely there, twice.
 *
 * Order the ROM decided, each by building the alternatives:
 *  - the Garib's height is stored ahead of `unk0F = 0` (the other order
 *    puts the byte store ahead of the argument set-up, 399/407);
 *  - the three 0xFF are three statements (a chain shares the register
 *    differently, 405/407);
 *  - in the type-9 particle block all 720 orders of the six groups were
 *    built: 26 are byte-identical and they have in common that the four
 *    doublings come first, the 9s come after the bytes and after the
 *    velocity, and the flag is cleared before unk70 is set.  The order
 *    below is one of the 26.
 * The early `return` after the 0x3A case is byte-identical to an if/else. */
void func_80195D50(Unk300 *o) {
    Vec3f v;
    void *sp28;
    s32 i;
    Garib *g;
    Pcl *pc;
    NodeM *n;

    func_8018E260(D_801EFDE4[o->unk020].unk08);
    o->unkE4.unk198 &= ~0x400;
    if (o->unk2C8[0].handle != 0) {
        func_80178704(&o->unk2C8[0]);
    }
    if (o->unk2C8[1].handle != 0) {
        func_80178704(&o->unk2C8[1]);
    }
    if ((o->unkE4.unk198 & 0xC0) == 0x40) {
        o->unkE4.unk198 |= 0x80;
        if (D_801EFDD0 == NULL) {
            D_801EFDD0 = func_8013FCDC(sizeof(GaribGp), 1, "GaribGroup");
            func_8018B3FC(D_801EFDD0);
            func_8018B47C(D_801EFDD0->unk08);
            D_801EFDD0->unkD1 = 1;
            D_801EFDD0->unkC0 = o->unk034;
            D_801EFDD0->unkCC = 30000.0f;
        }
        D_801EFDD0->unkD0 = 0;
        g = func_8013FCDC(sizeof(Garib), 1, "Garib");
        func_8018B48C(D_801EFDD0, g);
        func_80149318(&g->unk24, &o->unk034);
        g->unk24.y = o->unk034.y + 3.0f;
        g->unk0F = 0;
        g->unk50 = func_8015B524(&g->unk24, &g->unk54, &sp28, NULL);
        g->unk0D = 0xC;
        g->unk14 = g->unk10 = 1.0f;
        if (D_80297BEC & 0x2000) {
            func_8014B7F0(g->unk18, &D_801EFD64[3], 0);
        } else {
            func_8014B7F0(g->unk18, &D_801EFD64[g->unk0E], 0);
        }
        g->unk39 = 0x20;
        g->unk35 = 0xFF;
        g->unk36 = 0xFF;
        g->unk37 = 0xFF;
        g->unk3A = -g->unk20->unk0C / 2;
        g->unk3B = -g->unk20->unk0E / 2;
        func_8014AC1C(g->unk18, NULL);
        g->unk08 = 12.0f;
    }
    if (D_8029F978.unk2C == (Actor *)o) {
        func_801B1344(5);
        D_8029F978.unk28 |= 0x18;
    }
    o->unk022 = 2;
    if (o->unkE4.unk1D0[2] != 0) {
        func_801B7764(&o->unk034, 5, 0x13);
        func_80178134(0x45, &o->unk034, 0x64, 0x80);
        return;
    }
    if (o->unk020 >= 0x2B) {
        func_801B66D4(5, &o->unk034, &D_801ED3C4, 0, 0);
    }
    func_801B7764(&o->unk034, 5, 0x13);
    switch (o->unk020) {
    case 0x27:
        func_80177A14(D_801E7530[0].unk03 * 4 + 0x20 + func_80147000(2));
        func_8010F94C();
        n = func_801AA5BC(0xF);
        n->unk3C = o->unk034;
        n->unkA4 = D_801ED3D0;
        n->unk2C = D_801F1A6C;
        func_801A8E54(n);
        break;
    case 0x28:
        func_80177A14(D_801E7530[0].unk03 * 4 + 0x20 + func_80147000(2));
        func_801B70F8(&o->unk034, 4, 0.0f, 5.0f);
        func_801B7764(&o->unk034, 5, 8);
        break;
    case 0x23:
        func_801B70F8(&o->unk034, 4, 0.0f, 5.0f);
        break;
    case 0x1C:
        func_80178134(0x1B, &o->unk034, 0x64, 0x80);
    case 0x25:
        if (o->unk020 != 0x1C) {
            func_80177A14(D_801E7530[0].unk03 * 4 + 0x20 + func_80147000(2));
        }
    case 0x24:
        if (o->unk020 != 0x1C) {
            func_80178134(0x45, &o->unk034, 0x64, 0x64);
        }
        D_802996E8[0].unkD4->unk00--;
        D_802996E8[0].unkD4->unk30 = 0x14;
    case 9:
        for (i = 0; i < 10; i++) {
            v.x = func_80147000(0x15) - 10;
            v.z = func_80147000(0x15) - 10;
            v.y = func_80147000(10) + 5;
            pc = func_801B66D4(2, &o->unk034, &v, 0, 0);
            if (o->unk020 == 9 && pc != NULL) {
                pc->unk100 *= 2;
                pc->unk102 *= 2;
                pc->unk114 *= 2;
                pc->unk116 *= 2;
                pc->unk58.x = pc->unk58.x * 1.6;
                pc->unk58.z = pc->unk58.z * 1.6;
                pc->unk105 = 0xFF;
                pc->unk106 = 0;
                pc->unk107 = 0;
                pc->unk24 = 9;
                pc->unkE6 = 9;
                pc->unk11C = 9;
                pc->unk11A = 9;
                pc->unk28 &= ~1;
                pc->unk70 = 1.0f;
            }
        }
        func_801B66D4(0xE, &o->unk034, &D_801ED3C4, 0, 0);
        func_801B66D4(0xF, &o->unk034, &D_801ED3C4, 0, 0);
        break;
    case 0xA:
    case 0xC:
    case 0xF:
    case 0x13:
    case 0x2B:
        func_80178134(0x45, &o->unk034, 0x64, 0x80);
        break;
    }
}


/* Lets go of the enemy the player is holding (D_8029F468.unk04): restarts
 * its program if it has one, puts a type-0x29 enemy back on its feet, and
 * gives it at least 0x3C frames (unk164) before func_801B1344 clears the
 * slot.
 *
 * The ROM loads the slot twice, once for the test and again for the chain,
 * four words where a shared load would be two.  That is what a member of an
 * aggregate gives and a pointer variable of its own does not: declared
 * `extern Unk300 *D_8029F46C` the function is 63 words whichever way the
 * guard is written (wrapping `if`, early return, a static __inline helper).
 * An earlier spelling got the second load by naming the word twice, as a
 * pointer and as a one-member struct under an alias symbol; the object's
 * real declaration needs neither. */
void func_801963AC(void) {
    Unk300 *o;

    if (D_8029F468.unk04 != NULL) {
        o = &D_802996E8[D_8029F468.unk04->unkD4->unk02];
        if (o->unkE4.unk174 != 0) {
            func_801982F0(o);
            func_80197794(o, o->unkE4.unk170, 0);
        }
        if (o->unk020 == 0x29) {
            o->unkDC->unk08 = 0;
            func_80133B9C(o);
            o->unkE4.unk194 = 0x28;
            func_80133998(o, 0xB, 0, 0, 0);
            func_80133998(o, 6, 0, 1, 0);
            func_80133998(o, 1, 0, 1, 0);
        }
        o->unkE4.unk164 = (o->unkE4.unk164 < 0x3C) ? 0x3C : o->unkE4.unk164;
        func_801B1344(1);
    }
}


void func_801964B0(void) {
    Unk300 *o = &D_802996E8[D_8028FBD8.unk4F0->unkD4->unk02];

    if (o->unkE4.unk174 != 0) {
        func_801982F0(o);
        func_80197794(o, o->unkE4.unk170, 0);
    }
    if (D_802902D8.unkD4->unk04 == 0x24 || D_802902D8.unkD4->unk04 == 0x28) {
        func_801764A8();
    } else {
        func_80173F6C(1);
    }
}

/* TWO locals, not one, and that is forced by cross-jumping.  The three arms
 * end in the same three-instruction tail (c.lt.s / bc1tl / mov.s), so if all
 * three write one variable jump.c's do_cross_jump merges all three tails into
 * a single compare site -- 40 instructions against the ROM's 45.  The ROM
 * merges only the first two and keeps a third compare whose value sits in $f2
 * instead of $f0, which is a different pseudo, so the else arm's value was a
 * different variable in the original.  Three block-scoped variables merge
 * nothing and give three sites; this pair is the only shape that gives two.
 *
 * There is NO redundant "count > 0" guard here, unlike func_8019149C above:
 * the ROM has a single `blez`, which is the for's own guard on a u8 promoted
 * to int.  Adding the guard costs an extra `beqz` (measured). */
f32 func_8019655C(Unk300 *o) {
    f32 best;
    f32 v;
    f32 w;
    s32 i;

    best = 0.0f;
    for (i = 0; i < o->unkD8->count; i++) {
        if (o->unkD8->unk058[i].flags & 0x20) {
            v = o->unkD8->unk058[i].unk1C;
            if (best < v) {
                best = v;
            }
        } else if (o->unkD8->unk058[i].flags & 0x10) {
            v = o->unk034.y - o->unkD8->unk058[i].unk00.y + o->unkD8->unk058[i].unk1C;
            if (best < v) {
                best = v;
            }
        } else {
            w = o->unkD8->unk058[i].unk1C - o->unkD8->unk058[i].unk00.y;
            if (best < w) {
                best = w;
            }
        }
    }
    return best;
}

/* An enemy's reaction to an event four callers raise (func_8012EFD0,
 * func_80155D54, func_80176E9C and this file's func_80195224, all still
 * assembly), by type: types 0x1E and 0x29 only raise bit 3 of unk198, 0x13
 * does so when unkD8->unk188 is set, 0x1B when it is the record the actor
 * D_8029F978 points at through unk2C; everything else with unkD8->unk188 set
 * (and type 0x11 always) clears unk1D0 and calls func_801ADDC4, or from type
 * 0x2C up is handed to func_80195D50.
 *
 * The three shared tails are cc1's cross-jumping, not gotos: the bit-3 store
 * is written in three arms, the func_801ADDC4 pair in two, and the table's
 * 0x2B slot points at the default arm's func_80195D50 call.  Which body of
 * each `if` comes first is the ROM's: with the default's test written
 * "< 0x2C" and case 0x1B's "!=", the calls change places (32/50). */
void func_80196610(Unk300 *o) {
    switch (o->unk020) {
    case 0x1B:
        if (D_8029F978.unk2C == (Actor *)o) {
            o->unkE4.unk198 |= 8;
        } else {
            o->unkE4.unk1D0[0] = 0;
            func_801ADDC4(o, 0, 100);
        }
        break;
    case 0x13:
        if (o->unkD8->unk188 != 0) {
            o->unkE4.unk198 |= 8;
        }
        break;
    case 0x1E:
    case 0x29:
        o->unkE4.unk198 |= 8;
        break;
    case 0x2B:
        func_80195D50(o);
        break;
    default:
        if (o->unkD8->unk188 != 0 || o->unk020 == 0x11) {
            if (o->unk020 >= 0x2C) {
                func_80195D50(o);
            } else {
                o->unkE4.unk1D0[0] = 0;
                func_801ADDC4(o, 0, 100);
            }
        }
        break;
    }
}

/* The colour, two more bytes and two floats func_801966D8 gives every bolt,
 * and the spread it randomises the colour by.  Eight separate symbols
 * because that is all the ROM shows: each is read on its own, absolutely,
 * once per block, and nothing else in .text references any of them (they
 * are initialised data between D_801EFDD0 and D_801EFDE4).  They look like
 * one record; no instruction relates two of them. */
extern u8  D_801EFDD4;
extern u8  D_801EFDD5;
extern u8  D_801EFDD6;
extern u8  D_801EFDD7;
extern u8  D_801EFDD8;
extern u8  D_801EFDD9;
extern f32 D_801EFDDC;
extern f32 D_801EFDE0;

/* One bolt between two points, in the base colour with each channel moved
 * by a random amount within +-D_801EFDD9 and clamped to a byte.  The ROM has
 * this six times over, open-coded, with the three channels in the same three
 * registers every time ($s1, $s0, $t1); whether the original pasted it or
 * had a macro the bytes cannot say.  It is not an inline function's
 * expansion in any case that can be shown: nothing else in the game reads
 * these globals. */
#define BOLT(from, to)                                                                        \
    r = D_801EFDD4 + func_80147000(D_801EFDD9 * 2 + 1) - D_801EFDD9;                          \
    g = D_801EFDD5 + func_80147000(D_801EFDD9 * 2 + 1) - D_801EFDD9;                          \
    b = D_801EFDD6 + func_80147000(D_801EFDD9 * 2 + 1) - D_801EFDD9;                          \
    if (r < 0) {                                                                              \
        r = 0;                                                                                \
    }                                                                                         \
    if (r > 0xFF) {                                                                           \
        r = 0xFF;                                                                             \
    }                                                                                         \
    if (g < 0) {                                                                              \
        g = 0;                                                                                \
    }                                                                                         \
    if (g > 0xFF) {                                                                           \
        g = 0xFF;                                                                             \
    }                                                                                         \
    if (b < 0) {                                                                              \
        b = 0;                                                                                \
    }                                                                                         \
    if (b > 0xFF) {                                                                           \
        b = 0xFF;                                                                             \
    }                                                                                         \
    func_80189E78(from, to, r, g, b, D_801EFDD7, D_801EFDD8, 6, D_801EFDDC, D_801EFDE0)

/* A frame of unk1D0[1]'s countdown: the enemy shrinks by 0.94 (its shadow
 * with it, and its collision records' unk1C by 0.96) while bolts run round
 * it -- three spokes, each from a point one unit out to a point 1.5 times
 * the enemy's unk030 out, the first turning about y, the second about x and
 * the third about z at different rates, and three more joining the outer
 * ends.
 *
 * The six points are one array: the ROM has them 12 bytes apart from
 * 0x28($sp), which six separate Vec3f (16 bytes each on this compiler's
 * frame) would not be.  1.0f and 1.5 stay in $f22 and $f20 across the calls
 * without being variables; -fcse-skip-blocks carries them over the clamps'
 * one-instruction arms. */
void func_801966D8(Unk300 *o) {
    Vec3f p[6];
    s32 i;
    s32 r;
    s32 g;
    s32 b;

    o->unkBC = o->unkBC * 0.94;
    o->unkC0 = o->unkC0 * 0.94;
    o->unkC4 = o->unkC4 * 0.94;
    if (o->unkCC != NULL) {
        o->unkCC->unk08 = o->unkCC->unk08 * 0.94;
    }
    for (i = 0; i < o->unkD8->count; i++) {
        o->unkD8->unk058[i].unk1C = o->unkD8->unk058[i].unk1C * 0.96;
    }

    p[0].x = 0.0f;
    p[0].y = 0.0f;
    p[0].z = 1.0f;
    func_801490AC(&p[0], &p[0], (f32)D_802004E0 / 6.0);
    p[1] = p[0];
    p[0].x += o->unk034.x;
    p[0].y += o->unk034.y;
    p[0].z += o->unk034.z;
    p[1].x *= o->unk030 * 1.5;
    p[1].y *= o->unk030 * 1.5;
    p[1].z *= o->unk030 * 1.5;
    p[1].x += o->unk034.x;
    p[1].y += o->unk034.y;
    p[1].z += o->unk034.z;
    BOLT(&p[1], &p[0]);

    p[2].x = 0.0f;
    p[2].y = 1.0f;
    p[2].z = 0.0f;
    func_8014915C(&p[2], &p[2], (f32)D_802004E0 / 4.0, 0);
    p[3] = p[2];
    p[2].x += o->unk034.x;
    p[2].y += o->unk034.y;
    p[2].z += o->unk034.z;
    p[3].x *= o->unk030 * 1.5;
    p[3].y *= o->unk030 * 1.5;
    p[3].z *= o->unk030 * 1.5;
    p[3].x += o->unk034.x;
    p[3].y += o->unk034.y;
    p[3].z += o->unk034.z;
    BOLT(&p[3], &p[2]);

    p[4].x = 1.0f;
    p[4].y = 0.0f;
    p[4].z = 0.0f;
    func_8014915C(&p[4], &p[4], (f32)D_802004E0 / 5.0, 2);
    p[5] = p[4];
    p[4].x += o->unk034.x;
    p[4].y += o->unk034.y;
    p[4].z += o->unk034.z;
    p[5].x *= o->unk030 * 1.5;
    p[5].y *= o->unk030 * 1.5;
    p[5].z *= o->unk030 * 1.5;
    p[5].x += o->unk034.x;
    p[5].y += o->unk034.y;
    p[5].z += o->unk034.z;
    BOLT(&p[5], &p[4]);

    BOLT(&p[5], &p[3]);
    BOLT(&p[3], &p[1]);
    BOLT(&p[5], &p[1]);
}

/* Two particles of kind 0x13 either side of `pos`, 15 units out, the pair
 * turning with the frame counter (a third of a radian a frame) and bobbing
 * in opposite phase.  The angle is float-then-double: the ROM converts the
 * counter with cvt.s.w and only then widens it for the divide. */
void func_801971A8(Vec3f *pos) {
    Vec3f v;

    v.x = 0.0f;
    v.z = 15.0f;
    v.y = func_80149724(D_801F01A0, D_802004E0, 0) * 5.0f;
    func_801490AC(&v, &v, (f32)D_802004E0 / 3.0);
    v.x += pos->x;
    v.y += pos->y;
    v.z += pos->z;
    func_801B66D4(0x13, &v, &D_801ED3C4, 0, 0);
    v.x = 0.0f;
    v.z = -15.0f;
    v.y = -func_80149724(D_801F01A0, D_802004E0, 0) * 5.0f;
    func_801490AC(&v, &v, (f32)D_802004E0 / 3.0);
    v.x += pos->x;
    v.y += pos->y;
    v.z += pos->z;
    func_801B66D4(0x13, &v, &D_801ED3C4, 0, 0);
}

/* The last word of the run, 0x00078404 at 0x8010A47C: debris between
 * func_801971A8's last literal and the next object's "$Revision:" pair.  No
 * code reads it and it is not this file's source; it is carried here so the
 * run keeps its length. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_80191120/D_8010A47C.s")
