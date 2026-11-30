/*
 * vram 0x8011C7F0-0x8012ACC0 (0xE4D0 bytes, 48 functions), -O2.
 *
 * Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
 * had no translation unit at all. Method and oracles: notes/MAIN_CARVE.md.
 *
 * rodata run 9: 0x80100DC0-0x80101890. First literal 0x80100DE4 (= pair +
 * 0x24), last one referenced from this text range 0x8010188C. Nothing
 * outside 0x8011C7F0-0x8012ACC0 references into the run, and no function in
 * this object references outside it. CLAIMED in glover.yaml as a `.rodata`
 * subsegment at ROM 0x1DC0..0x2890, which is what unblocks any function here
 * that needs a literal -- and the run also holds this object's three switch
 * jump tables (jtbl_80100FC0, jtbl_801011D0, jtbl_80101528), so the functions
 * containing those switches were unreachable until it was claimed.
 *
 * Only one unit in this file carries rodata bytes of its own: the
 * unreferenced 0x24-byte $Revision: pair at the head of the run, which
 * nothing points at, so splat cannot place it by migration and it has to lead
 * the file by hand. Everything else in the run reaches its address through
 * `function_owner:` in linker_scripts/symbol_addrs.txt -- thirteen literals
 * splat's migration leaves behind, either because more than one function
 * references them or because they are strings and untyped words, which it
 * does not migrate. Carrying those as standalone GLOBAL_ASM units instead was
 * tried and is wrong: a standalone unit lands AHEAD of the whole chunk of the
 * function that follows it, so D_801011B4, whose address falls between
 * func_8011FF40's own D_80101148 and D_801011C8, inserted a four-byte pad at
 * 0x80101148 and shifted 109 bytes of strings. See that file for the
 * derivation of each owner.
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
 * literals, of which 374 are referenced from this text range.
 *
 * Three findings here generalise beyond this file:
 *
 *   - A NON-STATIC `__inline` function emits both copies and they are NOT
 *     identical. expand_inline_function skips expand_expr's force_reg of a
 *     COMPONENT_REF's constant address, so the inlined copy keeps the
 *     symbolic form and costs an extra word, and its locals get stack slots
 *     of their own rather than reusing the caller's. func_8011CAF8 went
 *     76/126 to 126/126 on that alone. If a stretch of a function looks like
 *     a verbatim copy of a sibling AND the frame is bigger than the locals
 *     explain, suspect an inlined call -- the two symptoms have one cause.
 *   - A chain of `if (x == k) return c;` statements followed by a value
 *     return puts the cross-jumped tail blocks in the wrong ORDER; cc1's own
 *     assembly shows the merged block placed after the value block. One
 *     `if/else if/.../else` chain assigning a single result variable fixes
 *     it (func_80124FF8, 11/18 to 18/18). And the single result variable is
 *     often required outright, where the ROM zeroes an accumulator in a
 *     branch's delay slot and returns it (func_80128F0C, 18/26 to 26/26).
 *     But do NOT collapse equality tests into one ||/&& chain when their
 *     constants are ADJACENT: fold's build_range_check merges them into one
 *     range test, so separate `beq`s mean separate tests in the source.
 *   - A standalone `D_*` GLOBAL_ASM unit lands AHEAD of the whole chunk of
 *     the function after it, so it is only correct for a literal below that
 *     function's own range. Use `function_owner:` for anything inside it.
 */
#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

/* The vector macros (structs.h) are required in func_80125794: the ball's
 * velocity (&D_8029F978.unk58) is set, measured and scaled through one
 * address, x at 0($s2) with y and z absolute and the position's x at
 * -0x24($s2) (0x80126064..0x80126124); with the same statements on the
 * members directly that function is 797 words for 810 (784/810 LCS).
 * Neutral in func_80128F74 and func_80129AFC. */

f32  sqrtf(f32 x);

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
    /* 0x04 */ u8     pad04[8];
    /* 0x0C */ f32    unk0C;
    /* 0x10 */ f32    unk10;
    /* 0x14 */ u8     pad14[4];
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

typedef struct ObjC {
    /* 0x00 */ struct ObjC *next;
    /* 0x04 */ u8   pad04[0x44];
    /* 0x48 */ struct Asset *unk48;
    /* 0x4C */ u8   pad4C[0xC];
    /* 0x58 */ s16  unk58;
    /* 0x5A */ s16  unk5A;
    /* 0x5C */ u8   pad5C[0x10];
    /* 0x6C */ u8   unk6C;
    /* 0x6D */ u8   unk6D;
    /* 0x6E */ u8   unk6E;
    /* 0x6F */ u8   unk6F;
} ObjC; /* 0x70 */

typedef struct ListB {
    /* 0x00 */ ObjB head;
    /* 0x74 */ s32  count;
} ListB;

typedef struct ListC {
    /* 0x00 */ ObjC head;
    /* 0x70 */ s32  count;
} ListC;

/* The three types src/code_8014FE88.c recovered for the scene-object table:
 * a 0x10-byte record per bank, holding the allocation to free, a live count,
 * and a pointer to 8-byte entries. Reproduced at its offsets. */
typedef struct Unk80150EA4Obj {
    /* 0x00 */ s32 pad00[3];
    /* 0x0C */ s32 unk0C;
    /* 0x10 */ s32 pad10[14];
} Unk80150EA4Obj;

typedef struct Unk80150EA4Elem {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ s32 unk04;
} Unk80150EA4Elem;

typedef struct Unk8028F82C {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ s32 unk04;
    /* 0x08 */ Unk80150EA4Elem *unk08;
    /* 0x0C */ s32 unk0C;
} Unk8028F82C;

/* Two further arrays of records whose first member is the allocation
 * func_80141720 frees. The strides are the ROM's own giv increments, 0xC and
 * 0x10; nothing else about either record is reached from here. */
typedef struct Unk8028F7DC {
    /* 0x00 */ void *unk00;
    /* 0x04 */ u8    pad04[8];
} Unk8028F7DC; /* 0xC */

typedef struct Unk801F1B24 {
    /* 0x00 */ void *unk00;
    /* 0x04 */ u8    pad04[0xC];
} Unk801F1B24; /* 0x10 */

extern ListC D_8028F350;
extern ListB D_8028D9C0;
extern Unk8028F82C D_8028F82C[];
extern Unk8028F7DC D_8028F7DC[];
extern Unk801F1B24 D_801F1B24[];

void func_80162694(void *arg0);
extern Fog   D_801ED400;
extern s32   D_801E7610;
extern s32   D_801E7614;

/* __inline in src/code_8014A5C0.c, which also emits the out-of-line copy this
 * object calls. */
void func_8014AAB8(ObjB *node);
void func_801C0A2C(s32 arg0, s32 arg1);
s32  func_801C0B00(s32 arg0);

/* Defined further down this same object. */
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
    /* 0x12 */ u8  unk12;
    /* 0x13 */ u8  unk13;
    /* 0x14 */ s32 unk14;
    /* 0x18 */ s16 unk18;
    /* 0x1A */ s16 unk1A;
} SaveSlot; /* 0x1C */

extern SaveSlot D_801EAA44[];
/* s32 in src/code_80180A80.c and src/code_80139D70.c, both of which also
 * mask single bits out of it. */
extern s32 D_80297BEC;
/* 0x18-byte per-world records: the object bank and the texture bank the
 * world's levels load (func_8011D88C hands unk00 to func_80150EA4 and unk01
 * to func_8014F510), then the first and last level index. The base is
 * 0x801E7390: func_8011D88C reads `lb` at 0x801E7390 + w * 0x18 (0x8011DD1C)
 * and at 0x801E7391 + w * 0x18 (0x8011DCF4). This file used to base a `Band`
 * at the low bound, 0x801E7392. */
typedef struct World {
    /* 0x00 */ s8 unk00;
    /* 0x01 */ s8 unk01;
    /* 0x02 */ s8 unk02[5];         /* levels: [0] the first and [2] the last of the world's own;
                                     * func_80123514 picks [unk11 - 16] and [4] as the next level */
    /* 0x07 */ u8 pad07;
    /* 0x08 */ char unk08[0x10];    /* a bitmap name: func_80121FF4 hands it to func_80139CA0 (0x80122238) */
} World; /* 0x18 */

extern World D_801E7390[];

/* 0x38-byte per-level records. The base is now PROVED at 0x801E6910, not at
 * the word this object first reached: func_8011E51C passes
 * D_801E6910 + i*0x38 to sprintf("%s", ...) (0x8011E74C..E758), so a
 * NUL-terminated name starts each record. The word used as a bit position,
 * formerly spelled as a separate array D_801E693C at +0, is therefore unk2C
 * (0x801E693C - 0x801E6910 = 0x2C), and func_8011E51C also reads the byte at
 * +0x35 (lbu of D_801E6945 at 0x8011E928). Re-basing is byte-neutral for the
 * D_801E693C users (func_8012801C, func_8012AC54): %lo(D_801E693C) and
 * %lo(D_801E6910 + 0x2C) assemble to the same word, and both spellings are
 * one symbol per access, so alias analysis sees nothing new -- the full build
 * re-verifies with the rename. The name's length is a ceiling (the next
 * thing proved is the word at +0x2C), not a measured string length. */
typedef struct Level {
    /* 0x00 */ char name[0x28];
    /* 0x28 */ s32  unk28;      /* an object bank: func_8011D88C, lw at 0x8011DE10 */
    /* 0x2C */ s32  unk2C;
    /* 0x30 */ s32  unk30;      /* func_8011FF40, lw at 0x8012014C */
    /* 0x34 */ u8   pad34;
    /* 0x35 */ u8   unk35;
    /* 0x36 */ u8   pad36[2];
} Level; /* 0x38 */

extern Level D_801E6910[];

/* The per-actor graphics chain. 0x8028D8B0 is NOT a global of its own -- it
 * is D_8028D7E8.unkC8, and 0x8028D9A0 is D_8028D8D8.unkC8. The codegen proves
 * it rather than merely allowing it: as a bare `extern GfxA *` a cached
 * pointer load is exempted by true_dependence's !MEM_IN_STRUCT_P clause, so
 * it survives the `sh ...,0x32($v1)` store and cse folds the second load
 * away, and func_80120A90 builds 156 instructions against the ROM's 162
 * (76/162). As a struct member the two loads per block come back and it is
 * 162/162. func_8012A738, the only other user, is byte-neutral under the
 * rewrite. */
typedef struct Src {
    /* 0x00 */ u8    pad00[0xC];
    /* 0x0C */ u16   unk0C;
    /* 0x0E */ u16   unk0E;
    /* 0x10 */ s16   unk10;
    /* 0x12 */ s16   unk12;
    /* 0x14 */ u8    pad14[4];
    /* 0x18 */ s16   unk18;
    /* 0x1A */ s16   unk1A;
    /* 0x1C */ void *unk1C;
    /* 0x20 */ s32   unk20;
} Src; /* 0x24 */

typedef struct GfxC {
    /* 0x00 */ s16   unk00;
    /* 0x02 */ u8    pad02[0x16];
    /* 0x18 */ u8   *unk18;
    /* 0x1C */ u8    pad1C[4];
    /* 0x20 */ Src **unk20;
} GfxC;

typedef struct GfxB {
    /* 0x00 */ u8    pad00[0x14];
    /* 0x14 */ GfxC *unk14;
    /* 0x18 */ u8    pad18[0x1A];
    /* 0x32 */ u16   unk32;
} GfxB;

typedef struct ActSkel {
    /* 0x00 */ u8    pad00[0xC];
    /* 0x0C */ GfxB *unk0C;
} GfxA;

/* src/code_801425D0.c's Actor, at its offsets, with unkC8 typed as the
 * graphics chain this object walks (that file leaves it a Skel *). */

/* 0x80 bytes of 0xFFFFFFFF in main_data -- an 8x8 white RGBA16 tile, which is
 * what the 8/8/3/3 dimensions stored into D_80297918[0] describe. */
extern u8    D_801E7480[];
/* One record, and the array spelling is required: D_80297918[0].unk1C makes
 * expand_expr rewrite the ARRAY_REF as *(&array + off), which force_regs the
 * constant address -- the ROM's `la $s2,D_80297934` / `sw $v0,0($s2)`, from
 * which cse then derives &D_80297918[0] as `addiu $s2,$s2,-0x1C` for the two
 * display-list stores. A plain `Src D_80297918;` emits the %lo macro store
 * and loses the shared address register. */
extern Src   D_80297918[];

/* The loaded-asset handle src/code_80145680.c recovered as
 * `struct Asset { u8 pad[0x1C]; s32 unk1C; }`. Same size and same unk1C; two
 * halfwords this object reads with `lhu` are named inside what that file left
 * as padding. */
typedef struct Asset {
    /* 0x00 */ u8  pad00[0xC];
    /* 0x0C */ u16 unk0C;
    /* 0x0E */ u16 unk0E;
    /* 0x10 */ u8  pad10[0xC];
    /* 0x1C */ u8 *unk1C;
} Asset; /* 0x20 */

/* SfxSlot (structs.h), the 0x1C-byte record the mixer wants, is embedded at
 * seven different offsets in the five owners below. */
typedef struct PlatOrbit {
    /* 0x00 */ u8      pad00[0x28];
    /* 0x28 */ SfxSlot sfx;
} Orbit;

typedef struct PlatSpin {
    /* 0x00 */ u8      pad00[0x3C];
    /* 0x3C */ f32     unk3C;
    /* 0x40 */ u8      pad40[0x34];
    /* 0x74 */ SfxSlot sfx;
    /* 0x90 */ u8      pad90[8];
} Orbit98; /* 0x98 */

typedef struct PlatCrumb {
    /* 0x00 */ u8      pad00[0x18];
    /* 0x18 */ SfxSlot sfx;
} Wave;

/* The moving object of the list at 0x802904D4: src/code_80179810.c's `Obj`
 * (and src/code_80182090.c's `Plat`), with the members this object reaches.
 * It carries an actor at +0x80, so what this file used to name unkA6 and
 * unkB4[3] are act.unk26 and act.unk34; the SfxSlot at 0x164 starts on the
 * byte the actor ends and is the struct's tail. unk18 is the kind
 * func_801246AC switches on (`lw 0x18($s2)`), unk38 a record whose s16 at
 * +0x50 that function sets (0x80124A58). */
typedef struct PlatPath {
    /* 0x00 */ u8  pad00[0x50];
    /* 0x50 */ s16 unk50;
} Path;

/* Reduced copies of three objects other files establish whole, with the
 * members this object reaches, under those files' names.
 *
 * The camera object at 0x8028F9C8 (src/code_80162BE0.c's `Camera`): its own
 * actor at +4, the position it follows at +0x100, and the fixed-shot members
 * func_801246AC sets. This file used to declare unk004, unk100, unk12C and
 * unk15C as symbols of their own (D_8028F9CC, D_8028FAC8, D_8028FAF4,
 * D_8028FB24); every function matched that way is byte-identical with the
 * members.
 *
 * The 0x5AC-byte object at 0x8028FBD8 and the 0x164-byte one at 0x8029F468
 * (src/code_80165340.c's `Unk5AC` and `Unk164`): unk20 was this file's
 * D_8028FBF8, unk574 its D_8029014C, unk124 its D_8029F58C. */

extern Camera D_8028F9C8;
extern Unk5AC D_8028FBD8;
extern Unk164 D_8029F468;

/* NodeO/ListO and NodeN/ListN are src/code_801B7B40.c's layouts with the
 * padding past what that file needed spelled out: its
 * `ListO { NodeO sentinel; u8 unk2C[0x54]; s32 count; }` is the same 0x84
 * bytes as a 0x80 NodeO followed by the count, and likewise ListN. NodeM is
 * src/code_801A8E30.c's 0x184. All three are walked backwards through
 * sentinel.prev, which is src/code_801B7B40.c's own idiom. */
typedef struct NodeO {
    /* 0x00 */ struct NodeO *prev;
    /* 0x04 */ struct NodeO *next;
    /* 0x08 */ u8      pad08[0x22];
    /* 0x2A */ s16     id;
    /* 0x2C */ u8      pad2C[0x2C];
    /* 0x58 */ SfxSlot sfx;
    /* 0x74 */ u8      pad74[0xC];
} NodeO; /* 0x80 */

typedef struct ListO {
    /* 0x00 */ NodeO sentinel;
    /* 0x80 */ s32   count;
} ListO;

typedef struct NodeN {
    /* 0x00 */ struct NodeN *prev;
    /* 0x04 */ struct NodeN *next;
    /* 0x08 */ s16     unk08;
    /* 0x0A */ s16     id;
    /* 0x0C */ u8      unk0C;
    /* 0x0D */ u8      unk0D;
    /* 0x0E */ s16     unk0E;
    /* 0x10 */ u8      pad10[0x38];
    /* 0x48 */ SfxSlot sfx;
    /* 0x64 */ u8      pad64[0xC];
} NodeN; /* 0x70 */

typedef struct ListN {
    /* 0x00 */ NodeN sentinel;
    /* 0x70 */ s32   count;
} ListN;

typedef struct NodeM {
    /* 0x000 */ struct NodeM *prev;
    /* 0x004 */ struct NodeM *next;
    /* 0x008 */ u8      pad008[0x24];
    /* 0x02C */ s16     unk2C;
    /* 0x02E */ u8      pad02E[0xE];
    /* 0x03C */ Vec3f   unk3C;
    /* 0x048 */ u8      pad048[0x18];
    /* 0x060 */ Vec3f   unk60;
    /* 0x06C */ u8      pad06C[0x38];
    /* 0x0A4 */ Quat   unkA4;
    /* 0x0B4 */ u8      pad0B4[0x55];
    /* 0x109 */ u8      unk109;
    /* 0x10A */ u8      unk10A;
    /* 0x10B */ u8      unk10B;
    /* 0x10C */ u8      pad10C[0xC];
    /* 0x118 */ s16     unk118;
    /* 0x11A */ s16     unk11A;
    /* 0x11C */ u8      pad11C[0x34];
    /* 0x150 */ s16     unk150;
    /* 0x152 */ s16     unk152;
    /* 0x154 */ u8      pad154[0xE];
    /* 0x162 */ s8      unk162;
    /* 0x163 */ s8      unk163;
    /* 0x164 */ u8      pad164[4];
    /* 0x168 */ SfxSlot sfx;
} NodeM; /* 0x184 */

typedef struct ListM {
    /* 0x000 */ NodeM sentinel;
    /* 0x184 */ s32   count;
} ListM;

/* The 0x300-byte enemy record: an actor, the 0x1E4-byte block
 * src/code_80191120.c calls NmeAi (three arrays of instruction pointers at
 * +0x4C, +0xC4 and +0xEC of it, as src/code_80197360.c's NmeCfg has them:
 * 30, 10 and 30 entries), then two sound slots. 0x2C8 + 2 * 0x1C is exactly
 * 0x300. func_8011CD50 forms &D_802996E8[0].ai and reaches the slots off it
 * (0x8011D148..0x8011D150), which is what makes `ai` a struct of its own. */
typedef struct NmeAi {
    /* 0x000 */ u8    pad000[0x4C];
    /* 0x04C */ void *unk4C[30];
    /* 0x0C4 */ void *unkC4[10];
    /* 0x0EC */ void *unkEC[30];
    /* 0x164 */ u8    pad164[0x80];
} NmeAi; /* 0x1E4 */

typedef struct Unk300 {
    /* 0x000 */ Actor   actor;
    /* 0x0E4 */ NmeAi   ai;
    /* 0x2C8 */ SfxSlot sfx[2];
} Unk300; /* 0x300 */

extern ListO   D_802AA7A0;
extern ListN   D_802AAF60;
extern ListM   D_8029F210;
extern Unk300  D_802996E8[];

void func_801C0C70(s32 arg0, s32 arg1);

extern s32 D_801E7478;
extern u8  D_801E760E;

/* Eleven arguments: four in registers and seven on the stack at
 * 0x10..0x28($sp), with the two floats at 0x18 and 0x1C. The RGBA quadruple
 * is args 2-5, which the two call sites show directly -- one passes
 * FF/FF/9B/FF and the other FF/FF/FF/FF. */
void *func_801469E4(s16 x, s16 y, u8 r, u8 g, u8 b, u8 a, f32 sx, f32 sy, u8 state, void *text, u8 centered);


/* 4-byte difficulty records at 0x801E7500. From the DATA: main_data.data.s
 * holds {0x0A,0x28,0x1388}, {0x05,0x32,0x2710}, {0x03,0x3C,0x3A98}, {0,0,0}.
 * Only unk00 is reached from here, by an `lbu` at index * 4. A plain
 * `u8 D_801E7500[][4]` is byte-identical, so the struct is the data's shape
 * rather than something the codegen proves. */
typedef struct Difficulty {
    /* 0x00 */ u8  unk00;
    /* 0x01 */ u8  unk01;
    /* 0x02 */ s16 unk02;
} Difficulty; /* 0x04 */

extern Difficulty D_801E7500[];
/* src/code_80182090.c's own spelling */
extern Vec3f D_801F83E4;
extern Vec3f D_801F83F0;
/* Float members here, where src/code_8015C350.c calls the same symbol a
 * three-word `Vec3` and copies it into a field of that type. The bytes cannot
 * discriminate: the object is all zeros and a 12-byte struct copy is the same
 * integer lw/sw pair either way. func_8011C870 below copies it into
 * D_802978E8's leading vector and then writes that vector's .y with `swc1`,
 * so within this object the members are floats. */
extern Vec3f D_801ED3C4;
extern s32   D_801E65C0;
extern s32   D_801E65C4;
extern f32   D_801E762C;

f32  sinf(f32 x);
/* Seven arguments, and the first three really are f32 reaching $a0-$a2 by
 * `lw`: plain o32 passes only the first two FP arguments in $f12/$f14. The
 * other call site, func_8011AB30, pins the tail (&D_801ED3C4, 0xA, 0). */
void func_80162EAC(f32 arg0, f32 arg1, f32 arg2, Vec3f *arg3, Vec3f *arg4,
                   s32 arg5, s32 arg6);

/* The title-screen camera: a leading position vector, then three floats
 * func_80180B78 also reaches with lwc1/swc1. Whether 0xC/0x10/0x14 are
 * members of this object or three separate f32 scalars is NOT decided by the
 * bytes -- %lo(sym+0xC) and %lo(sym_plus_C) assemble identically. */
typedef struct Cam {
    /* 0x00 */ Vec3f unk00;
    /* 0x0C */ f32   unk0C;
    /* 0x10 */ f32   unk10;
    /* 0x14 */ f32   unk14;
} Cam;

extern Cam   D_802978E8;
extern u8    D_801EC7EA;
/* The vector at 0x801E7630 is (0.0, 600.0, 900.0) in main_data and is a
 * SEPARATE object from the bare f32 at 0x801E762C: func_80125040 reaches
 * 0x801E762C with the fully symbolic lui/%lo form at all six of its
 * references, which a struct member sharing an address pseudo could not do.
 * splat emits no label at 0x801E7630 because nothing relocates against the
 * base -- the ROM materialises %lo(D_801E7634) and derives the base as
 * $s0 - 4 -- so it is declared in linker_scripts/symbol_addrs.txt.
 * %lo(D_801E7630 + 4) and %lo(D_801E7634) assemble identically. */
extern Vec3f D_801E7630;
extern Vec3f D_801E763C;
extern f32   D_801E7648;
extern Vec3f D_801F83FC;
extern Vec3f D_801F8408;
extern s32   D_801E746C;
/* s32, as src/code_8017F25C.c and src/code_80139D70.c already declare it. */


/* The controller table, 0x190 bytes per port: Pad190 (structs.h), as
 * src/code_80133E60.c fills it in. This file used to base the array two bytes
 * in, at 0x801FAA92, with the stick's y as its first member; func_8012860C
 * reads the stick's x (lh of D_801FAA90 + 400x at 0x8012892C), so the record
 * starts where that file says it does. Byte-identical for every function
 * that was matched under the old spelling. */
extern Pad190 D_801FAA90[];
extern s16 D_801E7668;
extern s16 D_801E766A;

int  abs(int x);

/* The text-entry record src/code_80145680.c recovered; func_80125294 writes
 * the `y` of two of them. */
typedef struct Entry {
    /* 0x00 */ struct Entry *next;
    /* 0x04 */ struct Entry *prev;
    /* 0x08 */ u8   text[0x40];
    /* 0x48 */ s32  x;
    /* 0x4C */ s32  y;
    /* 0x50 */ f32  scaleX;
    /* 0x54 */ f32  scaleY;
    /* 0x58 */ u8   r;
    /* 0x59 */ u8   g;
    /* 0x5A */ u8   b;
    /* 0x5B */ u8   a;
    /* 0x5C */ s32  state;
    /* 0x60 */ s32  unk60;
} Entry;

/* Both of these have to be AGGREGATE references, and the reason is cse, not
 * style. expand_expr forces an aggregate's base into a register at offset 0 --
 * the ROM's `la $a0,D_801F8420` with four `0($a0)` accesses -- and
 * MEM_IN_STRUCT_P sets cse's `in_struct`, so `note_mem_written` marks the
 * `D_801F8414[i]->y` stores `nonscalar` and `invalidate_memory` drops the
 * cached values. That is what produces the ROM's reloads. Spelled as four
 * bare scalars, cse keeps the stored values and folds `D_801F8420 + v` into
 * the already-computed sum: six instructions short for D_801F8420, and four
 * short plus a whole segment of wrong allocation for D_801F8414. By contrast
 * D_801F841C stays a bare f32 -- symbolic at all four references and never
 * invalidated, which an aggregate at offset 0 would have changed. */
extern Entry *D_801F8414[2];
extern f32    D_801F8420[2];
extern f32    D_801F841C;

/* the 16-byte quaternion code_801425D0.c recovered */
extern f32    D_801F1A6C;
extern s16    D_801E7468;   /* the summary screen's tick counter */
extern s16    D_801E7618;
extern s16    D_80299960;
extern u8     D_801E764C;
extern f32    D_801F83E0;   /* the summary screen's fade distance */
extern char  *D_801EAB54[];
extern char  *D_801EAB60[];
extern char  *D_801EAB78[];
extern char  *D_801EAB84[];

void   func_8012AD30(s32 arg0);
/* as src/code_8014A5C0.c */
NodeM *func_801AA5BC(s32 arg0);
void func_801A8E54(NodeM *node);
/* u8: two callers put `andi $a0,$a0,0xff` in the jal's delay slot. */
extern u8   D_801E7598;
extern u8   D_801E7599;
extern s32  D_801E7594;
extern s32  D_801F7D90[];
extern char *D_801EACE0;
extern char *D_801EAD20[][3];
/* func_8011E51C (the level-select screen). The cursor, the cursor value the
 * list was last built for (999 forces a rebuild) and the stick repeat delay:
 * all `lw`/`sw` words. D_801F7DC8 is the number of levels (42) and
 * D_801F7DCC the 14 sprite handles of this screen, both reached as plain
 * words and only from here, so they are declared as what this object sees
 * (they sit right after func_8011DF60's own D_801F7D90 handles, at [14] and
 * [15], but nothing in the code proves one aggregate). D_802846F8 is the
 * text buffer src/code_80180A80.c also sprintf()s into, declared the same
 * way. */
extern s32  D_801E75A0;
extern s32  D_801E75A4;
extern s32  D_801E75A8;
extern s32  D_801F7DC8;
extern s32  D_801F7DCC[];
extern char D_802846F8[];
/* Called only from func_8011E51C here; both still ship as assembly
 * elsewhere, so the prototypes are the call sites' own shapes: two
 * immediates in $a0/$a1 (0x8011E8D0/E8D8) and no arguments. */
void func_801C066C(s32 arg0, s32 arg1);

void func_8011D88C(s32 arg0);
void func_8012643C(void);
void func_80145CEC(void *node);
s32  func_801399EC(s32 arg0);
/* Required by func_801230A8. func_8014D61C's fifth parameter is SIGNED:
 * -30 reaches it as `addiu $v0,$zero,-0x1E`, which a u16 declaration cannot
 * emit. src/code_8014A5C0.c carried it as u16 -- the callee's own bytes do
 * not discriminate (an `sb` either way) -- and is corrected to s16 with
 * this landing; 0x801312D8 in func_801308A4 is the second contradicting
 * call site. func_8012A77C is defined further down this same object. */
void func_8012A77C(s32 score);
void func_80132648(void);

extern Asset *D_80297900;
extern Asset *D_80297904;
extern Asset *D_802988BC;

void func_801758D0(s32 arg0);
void func_801AE510(void);
void func_80133998(void *arg0, s32 arg1, s32 arg2, s32 arg3, f32 arg4);
void func_801A7360(void);
s32  func_80139CA0(char *name);

/* The parameter is s32 here, and that is forced rather than chosen.
 * src/code_80182090.c declares this callee `func_8017DBA0(s16)`, but
 * func_8011C8F4 passes an ordinary int loop counter with a bare
 * `addu $a0,$s0,$zero` and no truncation -- the s16 spelling makes cc1 insert
 * `sll 16 / sra 16` and the function comes out one instruction long (129/129
 * with s32, 51/129 with s16). The sibling is not contradicted: both of its
 * call sites pass a value loaded out of s16 storage, which emits the same
 * `lh` into $a0 whichever width the prototype has, so its own bytes do not
 * prove s16. */
Plat *func_8017DBA0(s32 arg0);

/* The six-entry high-score table. The layout comes from the DATA, not from
 * codegen: asm/data/main_data.data.s at 0x801EA9E4 holds six 8-byte records,
 * a descending score followed by three initials and a NUL at +4, and the
 * backup copy at D_801EAA14 is memcpy'd as 0x30 bytes in the already-matching
 * src/code_80139D70.c -- 6 * 8 = 0x30 exactly. src/code_80139D70.c and
 * src/code_80132940.c declare the same symbol `extern u8 D_801EA9E4[]`, which
 * is not a contradiction: they only hand it to memcpy and osEepromLongRead as
 * a byte blob, where both spellings are identical. */
typedef struct HiScore {
    /* 0x00 */ s32  score;
    /* 0x04 */ char name[4];
} HiScore; /* 0x08 */

extern HiScore D_801EA9E4[];

/* The entered initials. src/code_80139D70.c declares this as a bare
 * `extern u8 D_801FA9A8` because it only stores one byte into it, which at
 * offset 0 assembles identically; this object passes its ADDRESS, so the
 * array spelling is the one that reconciles both. */
extern u8 D_801FA9A8[];

/* The prototype src/code_8014F510.c already established. */
extern s32 sprintf(void *buf, void *fmt, ...);


/* The one-time and per-restart subsystem init runs. Every call site passes no
 * argument and ignores the result. */
void func_8012ACC0(void);




/* Per-level best time: a 6-byte record, the time at +0 and three entered
 * initials plus a NUL at +2. From the DATA, not codegen -- main_data.data.s
 * at 0x801E6790 holds thirty-two such records over the 0xC0 bytes
 * src/code_80132940.c checksums and EEPROM-writes as `extern u8
 * D_801E6790[]`. Not a contradiction: that file only hands the symbol over as
 * a length-counted blob, where both spellings are identical. */
typedef struct LevelBest {
    /* 0x00 */ s16  score;
    /* 0x02 */ char name[4];
} LevelBest; /* 0x06 */

extern LevelBest D_801E6790[];
/* An array, not a scalar. func_80128DF8 materialises the address once and
 * reaches it three times through the register; the scalar spelling builds 70
 * instructions against the ROM's 69 (6/69), because three references at
 * offset 0 cost lui+lbu, lui+sb, lui+sb where the ROM has lui+addiu and three
 * 0($a1). splat has separately referenced labels at 0x801E7585 and
 * 0x801E7586, so a byte array is a supported reading of the object rather
 * than a wrapper invented around one byte. The single-reference uses
 * elsewhere in this file and in src/code_80139D70.c are byte-identical either
 * way. */
extern f32 D_801F94CC;

/* Two adjacent word pairs. The AGGREGATE reference is proved and the shape is
 * not: as bare `extern s32` (the spelling src/code_80182090.c and
 * src/code_80132940.c use) the same true_dependence clause lets sched1 hoist
 * the second word's load above the store into D_801EAA44[i].unk04 and
 * func_8012801C reads 167/168; with both as aggregates it is 168/168.
 * %lo(sym+4) and %lo(sym_plus_4) assemble identically, so array-of-two versus
 * two members cannot be told apart -- the array reading is supported, not
 * proved, by func_8011F9F4 in this same object passing &D_80290188 with a
 * byte count. src/code_80132940.c carries the scalar spelling byte-exactly,
 * so this is a per-TU divergence like the D_801FA9A8 one above. */
extern s32 D_80290188[];
extern s32 D_80299394[];


/* Takes the level index as an ordinary int: the two callers below both load
 * the byte with a sign-extending `lb` and pass it with no mask, so the
 * parameter cannot be narrower than the sign-extended value. */
void func_8011FF40(s32 level);

/* The head of this object's .rodata run: the unreferenced 0x24-byte
 * "$Revision:" pair every source file in this ROM emits, written as the two
 * `#ident` lines it came from. cc1 puts them at the head of .rdata,
 * unlabelled and unaligned (src/code_80133E60.c has the measurement,
 * notes/STITCH_FREE.md the recipe). It is the lowest rodata address this
 * object owns, so the lines stay ahead of every function. Until this was done
 * the pair was a GLOBAL_ASM pragma for D_80100DC0.
 *
 * Unlike most runs, there is no 12-byte build stamp in front of this pair:
 * ROM 0x1DB0-0x1DBF is the previous object's own float pool (pi, 17.0, 4.0,
 * 0.3), so the cut is at the pair itself, which is 16-aligned at both ends of
 * the run. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

void func_8011C7F0(void) {
    func_8011C810();
}

/* Drains D_8028F350 and re-heads it. Two copies of this loop exist in the
 * ROM and they are NOT the same code, which is what forces the shape here:
 * this one is reached by `jal` and shares one address register for the head
 * load and the sentinel (three words), while the copy at the tail of
 * func_8011CAF8 is open-coded, keeps the symbolic form for the load and
 * materialises the sentinel separately (four words), and owns an extra stack
 * slot. That asymmetry is expand_inline_function: it does not go through
 * expand_expr's force_reg of a COMPONENT_REF's constant address, and an
 * inlined body's locals get slots of their own. Writing the loop out inside
 * func_8011CAF8 scores 76/126; inlining it scores 126/126.
 *
 * So the open-coded copy comes from the `static __inline` helper below, NOT
 * from declaring this function `__inline`. That was tried and is excluded:
 * with `__inline` on func_8011C810, cc1 also inlines the two calls in
 * func_8011DF60's switch arms, where the ROM has real `jal`s, and
 * func_8011DF60 comes out 0x624 against the ROM's 0x5BC -- 104 bytes and 26
 * instructions long. A static helper is invisible to those call sites because
 * nothing else calls it.
 *
 * `next` has to be read before the node is freed, and `n` is this function's
 * only address-taken local: it lands at frame-vars offset 0 (0x10($sp), just
 * above the four-word outgoing argument area), which is why its address is
 * rematerialised as `addiu $a0,$sp,0x10` rather than kept in a callee-saved
 * register -- for an object at vars+0 expand_expr's ADDR_EXPR case returns
 * the bare virtual-stack-vars REG and no pseudo is ever allocated. */
void func_8011C810(void) {
    ObjC *n;
    ObjC *next;

    for (n = D_8028F350.head.next; n != &D_8028F350.head; n = next) {
        next = n->next;
        func_80141720(&n);
    }
    func_8014A9FC();
}

/* The inlined twin of func_8011C810 above. It has no address of its own in
 * the ROM -- it is only ever open-coded, into func_8011CAF8 -- so the name is
 * descriptive rather than recovered. */
static __inline void drainSceneList(void) {
    ObjC *n;
    ObjC *next;

    for (n = D_8028F350.head.next; n != &D_8028F350.head; n = next) {
        next = n->next;
        func_80141720(&n);
    }
    func_8014A9FC();
}

/* The 12-byte `lw/lw/sw/sw/lw/sw` with both addresses held in pseudos is
 * move_by_pieces, i.e. a whole-struct assignment -- three scalar assignments
 * would address each word symbolically. cc1 pools the three 50.0f uses into
 * one entry, which is why the run has only two literals here.
 *
 * `__inline`, not static: the body exists here, reached by `jal` from other
 * objects, and open-coded in func_8011FF40 further down this file
 * (0x801201BC..0x80120224, with a -700.0f and a 50.0f of its own in that
 * function's pool). Written out there the bytes are the same, so the ROM
 * does not decide between the call and the copy. */
__inline void func_8011C870(void) {
    D_802978E8.unk00 = D_801ED3C4;
    D_801EC7EA = 2;
    D_802978E8.unk00.y = -700.0f;
    D_802978E8.unk0C = 50.0f;
    D_802978E8.unk10 = 50.0f;
    D_802978E8.unk14 = 50.0f;
    func_80141874();
}

/* Per-level setup. The first function in this object to need the .rodata run:
 * it owns four strings and the -5000.0f in the pool, and could not have been
 * written while the run sat in main_rdata.
 *
 * `p->act.unk34.y` is 0xB8, the y of the position of the actor at +0x80
 * recovered at 0xB4 -- no new member is needed for it. The shared
 * `addiu $a1,$zero,0x2A` in the `beq`'s delay slot is reorg hoisting the
 * argument both calls to func_80133998 need; it is not a source-level
 * hoist. */
void func_8011C8F4(s32 level) {
    s32 i;
    Plat *p;

    func_801758D0(1);
    func_801AE510();
    func_80162BE0();
    func_80139D70(sprintf(D_8025D578, "IMP:level:%d\n", level));
    func_8015C924(&D_802902D8);
    func_8015C924(&D_8029F978);
    D_801EC7DA = 1000;
    func_80182090(level);
    if (level == 8) {
        for (i = D_801EAA44[D_801EAB24].unk13 + 1; i < 8; i++) {
            p = func_8017DBA0(i);
            p->act.unk26 = 0;
            p->act.unk34.y = -5000.0f;
            p->unk14 &= 0xFFFDFFFF;
        }
    }
    if (D_801E7530[0].unk01 != 0x28) {
        func_80133998(&D_802902D8, 0x2A, 1, 0, 0);
    }
    func_80133998(&D_8029F978, 0x2A, 1, 0, 0);
    func_801A7360();
    func_8014FCF8(&D_80297900, func_80139CA0("restart.bmp"), 0);
    for (i = 0; i < 50; i++) {
        func_80181A40(D_80297900->unk1C, D_80297900->unk0C, D_80297900->unk0E);
    }
    func_8014FCF8(&D_80297904, func_80139CA0("bubble.bmp"), 0);
    func_8014FCF8(&D_802988BC, func_80139CA0("lightning.bmp"), 0);
}

/* Level teardown: stop the scene's sounds, free every bank's allocations and
 * the two object lists, then hand the whole upper region back to the heap.
 *
 * The 0x54 bound on the first loop is the giv's, not the source's: $s1 tracks
 * &D_8028F82C[i].unk04 and is compared against base+0x54, which is five
 * 0x10-byte records. `D_8028F82C[i].unk04` is reloaded after the call inside
 * the inner loop because the call invalidates the cached global.
 *
 * The heap hand-back is spelled exactly as src/code_80139D70.c already spells
 * the same call byte-exactly. */
void func_8011CAF8(void) {
    s32 i;
    s32 j;
    ObjB *b;
    ObjB *bnext;

    func_801C0A2C(3, 1);
    while (func_801C0B00(3) != 0) {
    }
    func_80155A44("freescn");
    func_80145E30();
    func_8014F38C();
    for (i = 0; i < 5; i++) {
        for (j = 0; j < D_8028F82C[i].unk04; j++) {
            func_80162694(((Unk80150EA4Obj *)D_8028F82C[i].unk08[j].unk04)->unk0C);
        }
        func_80141720(&D_8028F82C[i].unk00);
        D_8028F82C[i].unk04 = 0;
    }
    for (i = 0; i < 5; i++) {
        func_80141720(&D_8028F7DC[i].unk00);
    }
    for (i = 0; i < 38; i++) {
        func_80141720(&D_801F1B24[i].unk00);
    }
    for (b = D_8028D9C0.head.next; b != &D_8028D9C0.head; b = bnext) {
        bnext = b->next;
        func_80141720(&b);
    }
    func_8014A9D8();
    drainSceneList();
    func_801456DC();
    func_801627AC(&D_8028F8E0);
    func_801627AC(&D_8028F9C8.unk004);
    func_8013FC38(&D_802B0D10, 0x80400000 - (s32)&D_802B0D10);
    func_80150EA4(0);
    func_80162BE0();
}

/* The chained assignment is the ROM's own store order, not a choice: cc1
 * evaluates `a = b = c = 0` right to left, so the three `sb $zero` come out at
 * +2, +1, +0, which is what the ROM has. Three separate statements in source
 * order would emit r, g, b. */
void func_8011CCF0(void) {
    D_801ED400.r = D_801ED400.g = D_801ED400.b = 0;
    D_801E7530[0].unk0C = 300;
    func_801C0A2C(1, 1);
    while (func_801C0B00(1) != 0) {
    }
    func_8011CD50(1);
}

/* What func_8011D88C resets and loads. D_801EC7A4, D_801E7658, D_801EEB78,
 * D_801ED408, D_801F8BD0, D_802AA720/798/828 and D_801EC7A0 are declared as
 * the files that own or share them do (code_80139D70.c, code_8010E0D0.c,
 * code_80162BE0.c, code_8014A5C0.c, code_801B7B40.c, code_801B4010.c). The
 * five bitmap handles are handed to func_8014FCF8 by address and typed like
 * this file's D_80297900; code_801B4010.c has D_80297BF0 and D_8029790C as
 * s32. D_801EF494 and D_801EF894 are two of code_801779C0.c's cue tables,
 * passed by address only. */
extern u8     D_801EC7A4;
extern s16    D_801E7658;
extern s16    D_801EEB78;
extern u8     D_801ED408;
extern char  *D_801F0124;
extern s32    D_801E7590;
extern f32    D_801EC7A0;
extern ObjB   D_801F8BD0[];
extern ObjB   D_802AA720;
extern ObjB   D_802AA828;
extern void  *D_802AA798[2];
extern Asset *D_80297908;
extern Asset *D_8029790C;
extern Asset *D_80297910;
extern Asset *D_8029793C;
extern Asset *D_80297BF0;
extern u8     D_801EF494[];
extern u8     D_801EF894[];
s32  func_801A67E4(void);
void func_80191260(void);
void func_8014A460(ObjB *o, char *name, s32 x, s32 y, s32 depth, s32 arg5);
s32  func_80124F2C(s8 level);
void func_80179468(void *table);
void func_80142A10(void);
void func_8011C8F4(s32 level);

/* The lists func_8011CD50 empties. Each is declared with the node type of
 * the file that owns it where this file already had one (ListB, ListC,
 * ListM, ListN, ListO, Plat); for the rest only the links and the members the
 * teardown frees are named.
 *
 * Link: a node of which only the link at +0 is reached. The sentinels at
 * 0x8029F170 (src/code_801A6820.c's ListI), 0x802AA9E0 (ListQ), 0x802AA918
 * (ListP), 0x8029948C, 0x80299290, 0x80299250 (ListJ, with its count at
 * +0x3C), 0x802991A8 and 0x802892D8 (ListA) are walked that way. */
typedef struct Link {
    /* 0x00 */ struct Link *next;
} Link;

typedef struct LinkJ {
    /* 0x00 */ Link sentinel;
    /* 0x04 */ u8   pad04[0x38];
    /* 0x3C */ s32  count;
} LinkJ;

/* 0x802991A0: the two ambient colours (src/code_80188F90.c's Ambient) and,
 * at +8, the head of the list of scrolling-texture nodes. One object:
 * func_80129AFC loads the list's first node as `lw 0x8($v1)` off the
 * register holding &D_802991A0 (0x8012A1A0) and forms the sentinel's address
 * as that register + 8. Other files declare 0x802991A8 by itself. */
typedef struct NodeU {
    /* 0x00 */ struct NodeU *next;
    /* 0x04 */ u8  pad04[0x1C];
    /* 0x20 */ f32 unk20;
    /* 0x24 */ f32 unk24;
    /* 0x28 */ f32 unk28;
    /* 0x2C */ f32 unk2C;
    /* 0x30 */ f32 unk30;
    /* 0x34 */ f32 unk34;
} NodeU;

typedef struct Lights {
    /* 0x00 */ u8   col[3];
    /* 0x03 */ u8   pad03;
    /* 0x04 */ u8   colc[3];
    /* 0x07 */ u8   pad07;
    /* 0x08 */ Link list;
} Lights;

/* 0x802903C0: a sound slot behind the link. */
typedef struct NodeR {
    /* 0x00 */ struct NodeR *next;
    /* 0x04 */ u8      pad04[4];
    /* 0x08 */ SfxSlot sfx;
} NodeR;

/* 0x801F9628: a count at +0xC and that many allocations from +0x10. */
typedef struct NodeK {
    /* 0x00 */ struct NodeK *next;
    /* 0x04 */ u8    pad04[8];
    /* 0x0C */ s32   unk0C;
    /* 0x10 */ void *unk10[1];
} NodeK;

/* 0x802994B0 (src/code_8018E660.c's ListH, linked at +4): each node heads
 * two lists of its own, at +0x08 and +0x20, whose nodes are linked at +4 and
 * own an allocation at +0xC and +0x24. */
typedef struct SubA {
    /* 0x00 */ struct SubA *prev;
    /* 0x04 */ struct SubA *next;
    /* 0x08 */ u8    pad08[0x1C];
    /* 0x24 */ void *unk24;
} SubA;

typedef struct SubB {
    /* 0x00 */ struct SubB *prev;
    /* 0x04 */ struct SubB *next;
    /* 0x08 */ u8    pad08[4];
    /* 0x0C */ void *unk0C;
} SubB;

typedef struct NodeH {
    /* 0x00 */ struct NodeH *prev;
    /* 0x04 */ struct NodeH *next;
    /* 0x08 */ SubB *unk08;
    /* 0x0C */ SubB *unk0C;
    /* 0x10 */ u8    pad10[0x10];
    /* 0x20 */ SubA *unk20;
    /* 0x24 */ SubA *unk24;
} NodeH;

/* 0x802993A0 (linked at +4): each node heads one list at +8, linked at +4. */
typedef struct SubG {
    /* 0x00 */ struct SubG *prev;
    /* 0x04 */ struct SubG *next;
} SubG;

typedef struct NodeG {
    /* 0x00 */ struct NodeG *prev;
    /* 0x04 */ struct NodeG *next;
    /* 0x08 */ SubG *unk08;
    /* 0x0C */ SubG *unk0C;
} NodeG;

/* 0x80299210: linked at +0x34. */
typedef struct NodeF {
    /* 0x00 */ u8 pad00[0x34];
    /* 0x34 */ struct NodeF *next;
} NodeF;

/* The 0x120-byte records at 0x802A2000, each opening with an actor. */
typedef struct Rec120 {
    /* 0x000 */ Actor act;
    /* 0x0E4 */ u8    padE4[0x14];
    /* 0x0F8 */ f32   unkF8;
    /* 0x0FC */ u8    padFC[4];
    /* 0x100 */ s16   unk100;
    /* 0x102 */ s16   unk102;
    /* 0x104 */ u8    pad104;
    /* 0x105 */ u8    unk105;
    /* 0x106 */ u8    unk106;
    /* 0x107 */ u8    unk107;
    /* 0x108 */ u8    unk108;
    /* 0x109 */ u8    pad109[9];
    /* 0x112 */ u8    unk112;
    /* 0x113 */ u8    unk113;
    /* 0x114 */ u16   unk114;
    /* 0x116 */ u16   unk116;
    /* 0x118 */ u8    pad118[8];
} Rec120; /* 0x120 */

/* What D_801E76B0 points to: 0x24-byte records opening with two vectors
 * (func_80128F74 reads the first of records 0..8 and both of record 0). */
typedef struct Joint {
    /* 0x00 */ Vec3f unk00;
    /* 0x0C */ Vec3f unk0C;
    /* 0x18 */ u8    pad18[0xC];
} Joint; /* 0x24 */

typedef struct ObjA {
    /* 0x00 */ struct ObjA *next;
    /* 0x04 */ u8  pad04[0xC];
    /* 0x10 */ f32 unk10;
    /* 0x14 */ u8  pad14[0x24];
} ObjA; /* 0x38 */

typedef struct ListA {
    /* 0x00 */ ObjA head;
    /* 0x38 */ s32  count;
} ListA;

extern NodeH   D_802994B0;
extern Link    D_8029F170;
extern NodeR   D_802903C0;
extern Link    D_802AA9E0;
extern Link    D_802AA918;
extern NodeK   D_801F9628;
extern Link    D_8029948C;
extern Link    D_80299290;
extern LinkJ   D_80299250;
extern NodeG   D_802993A0;
extern NodeF   D_80299210;
extern Lights  D_802991A0;
extern ListA   D_802892D8;
extern ActorList D_8026A148;
extern Rec120  D_802A2000[];
extern Actor   D_8029F5D8[];
extern Joint  *D_801E76B0;
extern s32    *D_8028DA38;
extern s32     D_80284E98;
extern s32     D_80289398;
extern Vec3f   D_801EC7B0;
extern Vec3f   D_801EC7BC;
extern ObjB    D_80289320;
extern ObjB    D_8028F5A0;
extern ObjB    D_8028F618;
extern ObjB    D_8028F708;
extern ObjB    D_8028DA40[];
extern ObjB    D_8028F3D0[];
extern ObjB    D_802AA8A0;
extern ObjB    D_801F92F8;
void func_80178704(SfxSlot *s);
void func_80176AFC(void);
void func_8018DD18(void);
void func_80178E04(void);
void func_80191548(Actor *o, s32 idx);
void func_801A8EF8(NodeM *n);
void func_80179F5C(Plat *o, s32 arg1);
void func_8011FF08(ObjB *node);
void func_8011FE48(void);

/* Frees a level: stops the sounds, releases the HUD sprites, every bank's
 * allocations, the enemies, the 120 props, and empties each of the game's
 * lists in turn; then the subsystem init run (with func_8014A9FC when arg0 is
 * non-zero, which is also when the scene list and D_8028F7DC are freed) and
 * the heap hand-back, as func_8011CAF8 ends.
 *
 * What the ROM decided:
 *  - every list whose nodes are handed to func_80141720 by address has a
 *    variable of its own: the frame has one slot per list, 0x10..0x64, in the
 *    order the `&` first appear in the source (the two inner lists of
 *    0x802994B0 before the outer one, 0x802993A0's inner before its outer).
 *    0x58 is the inlined drainSceneList()'s own `n`, on an 8-byte boundary as
 *    in func_801282BC. The lists walked without `&` (0x8026A148, 0x8029F210,
 *    0x802904D4) keep their node in a register.
 *  - the enemy loop indexes D_802996E8[i].ai.unk4C[j] directly. With a local
 *    `NmeAi *ai = &D_802996E8[i].ai` loop.c reduces the local itself and the
 *    function needs one register fewer: arg0 then gets $fp where the ROM
 *    keeps it in a stack slot (0x6C, reloaded at 0x8011D0E8, 0x8011D61C and
 *    0x8011D808), 222/719.
 *  - the three instruction arrays are all freed for j < 30 although the
 *    second has ten entries; the third overlaps it from its eleventh on. That
 *    is the ROM (the three givs at 0x8011D164..0x8011D16C run together).
 *  - where `next` is read: ahead of the sound test for 0x802903C0
 *    (0x8011D344), behind it for 0x802AA7A0 and 0x802AAF60 (0x8011D3FC,
 *    0x8011D698).
 *  - D_8029F468.unk161 is cleared inside the four-actor loop (sb at
 *    0x8011CE80, once per pass). */
void func_8011CD50(s32 arg0) {
    s32 i;
    s32 j;
    SubA *a;
    SubA *anext;
    SubB *b;
    SubB *bnext;
    NodeH *h;
    NodeH *hnext;
    Link *l;
    Link *lnext;
    NodeR *r;
    NodeR *rnext;
    Link *q;
    Link *p;
    NodeO *o;
    NodeO *onext;
    NodeK *k;
    NodeK *knext;
    ObjB *ob;
    ObjB *obnext;
    Link *l2;
    Link *l3;
    Link *l4;
    SubG *e;
    SubG *enext;
    NodeG *g;
    NodeG *gnext;
    NodeF *f;
    NodeF *fnext;
    Link *l5;
    NodeN *n;
    NodeN *nnext;
    Actor *act;
    Actor *actnext;
    NodeM *m;
    NodeM *mnext;
    Plat *plat;
    Plat *platnext;
    ObjA *oa;
    ObjA *oanext;

    D_8028FBD8.unk1C = 0;
    D_801ED408 = 0;
    D_801E765A = 0;
    D_801E7658 = 0;
    func_801C066C(2, 0);
    func_801C066C(1, 0);
    for (i = 0; i < 2; i++) {
        if (D_8028FBD8.unk574[i].handle != 0) {
            func_80178704(&D_8028FBD8.unk574[i]);
        }
        if (D_8029F468.unk124[i].handle != 0) {
            func_80178704(&D_8029F468.unk124[i]);
        }
    }
    func_80155A44("freelevel2");
    D_801EC7D2 = 0;
    D_801EC7B0.x = 0.0f;
    D_801EC7B0.y = 1.0f;
    D_801EC7B0.z = 0.0f;
    D_801EC7BC.x = 0.0f;
    D_801EC7BC.y = 1.0f;
    D_801EC7BC.z = 0.0f;
    for (i = 0; i < 4; i++) {
        func_80141720(&D_8029F5D8[i].unkD4);
        D_8029F468.unk161 = 0;
    }
    func_8014F38C();
    D_801EC7E0 = 0x2D;
    D_801EC7DE = 0x2D;
    func_80141720(&D_801E76B0);
    D_8028F814 = 0;
    D_8028F9C8.unk12C = 0;
    if (D_8028FBD8.unk546 != 0) {
        func_80176AFC();
    }
    if (D_801EC7F4 != 0) {
        D_8028DA38 = &D_80284E98;
    } else {
        D_8028DA38 = &D_80289398;
    }
    func_8018DD18();
    func_80178E04();
    D_8028FBD8.unk1C = 0;
    D_801E7530[0].unk12 = 0;
    D_801E747C = 0;
    D_802004E0 = 0;
    func_80139D70(sprintf(D_8025D578, "\n\nLevel Cleared\n"));
    func_8013FBC0(D_8028F8E0.unkD8, 0x18C);
    func_80145E30();
    func_8011FF08(&D_80289320);
    func_8011FF08(&D_8028F5A0);
    func_8011FF08(&D_8028F618);
    func_8011FF08(&D_8028F708);
    for (i = 0; i < 5; i++) {
        func_8011FF08(&D_8028DA40[i]);
    }
    for (i = 0; i < 4; i++) {
        func_8011FF08(&D_8028F3D0[i]);
    }
    for (i = 0; i < 11; i++) {
        func_8011FF08(&D_801F8BD0[i]);
    }
    func_8011FF08(&D_802AA720);
    func_8011FF08(&D_802AA828);
    func_8011FF08(&D_802AA8A0);
    func_8011FF08(&D_801F92F8);
    func_8010F94C();
    for (i = 0; i < 5; i++) {
        for (j = 0; j < D_8028F82C[i].unk04; j++) {
            func_80162694(((Unk80150EA4Obj *)D_8028F82C[i].unk08[j].unk04)->unk0C);
        }
        func_80141720(&D_8028F82C[i].unk00);
        D_8028F82C[i].unk04 = 0;
    }
    if (arg0 != 0) {
        for (i = 0; i < 5; i++) {
            func_80141720(&D_8028F7DC[i].unk00);
        }
    }
    for (i = 0; i < 38; i++) {
        func_80141720(&D_801F1B24[i].unk00);
    }
    for (i = 0; i < D_801F0198; i++) {
        for (j = 0; j < 30; j++) {
            func_80141720(&D_802996E8[i].ai.unk4C[j]);
            func_80141720(&D_802996E8[i].ai.unkC4[j]);
            func_80141720(&D_802996E8[i].ai.unkEC[j]);
        }
        if (D_802996E8[i].sfx[0].handle != 0) {
            func_80178704(&D_802996E8[i].sfx[0]);
        }
        if (D_802996E8[i].sfx[1].handle != 0) {
            func_80178704(&D_802996E8[i].sfx[1]);
        }
        func_80191548(&D_802996E8[i].actor, D_802996E8[i].actor.unk20);
        func_801627AC(&D_802996E8[i].actor);
    }
    for (i = 0; i < 120; i++) {
        func_801625F0(&D_802A2000[i].act, -1);
    }
    for (h = D_802994B0.next; h != &D_802994B0; h = hnext) {
        a = h->unk24;
        hnext = h->next;
        for (; a != (SubA *)&h->unk20; a = anext) {
            anext = a->next;
            func_80141720(&a->unk24);
            func_80141720(&a);
        }
        for (b = h->unk0C; b != (SubB *)&h->unk08; b = bnext) {
            bnext = b->next;
            func_80141720(&b->unk0C);
            func_80141720(&b);
        }
        func_80141720(&h);
    }
    for (l = D_8029F170.next; l != &D_8029F170; l = lnext) {
        lnext = l->next;
        func_80141720(&l);
    }
    for (r = D_802903C0.next; r != &D_802903C0; r = rnext) {
        rnext = r->next;
        if (r->sfx.handle != 0) {
            func_80178704(&r->sfx);
        }
        func_80141720(&r);
    }
    for (q = D_802AA9E0.next; q != &D_802AA9E0; q = lnext) {
        lnext = q->next;
        func_80141720(&q);
    }
    for (p = D_802AA918.next; p != &D_802AA918; p = lnext) {
        lnext = p->next;
        func_80141720(&p);
    }
    for (o = D_802AA7A0.sentinel.prev; o != &D_802AA7A0.sentinel; o = onext) {
        if (o->sfx.handle != 0) {
            func_80178704(&o->sfx);
        }
        onext = o->prev;
        func_80141720(&o);
    }
    for (k = D_801F9628.next; k != &D_801F9628; k = knext) {
        knext = k->next;
        for (i = 0; i < k->unk0C; i++) {
            func_80141720(&k->unk10[i]);
        }
        func_80141720(&k);
    }
    for (ob = D_8028D9C0.head.next; ob != &D_8028D9C0.head; ob = obnext) {
        obnext = ob->next;
        func_8011FF08(ob);
        ob->next = NULL;
        func_80141720(&ob);
    }
    func_8014A9D8();
    for (l2 = D_8029948C.next; l2 != &D_8029948C; l2 = lnext) {
        lnext = l2->next;
        func_80141720(&l2);
    }
    for (l3 = D_80299290.next; l3 != &D_80299290; l3 = lnext) {
        lnext = l3->next;
        func_80141720(&l3);
    }
    for (l4 = D_80299250.sentinel.next; l4 != &D_80299250.sentinel; l4 = lnext) {
        lnext = l4->next;
        func_80141720(&l4);
    }
    D_80299250.count = 0;
    for (g = D_802993A0.next; g != &D_802993A0; g = gnext) {
        e = g->unk0C;
        gnext = g->next;
        for (; e != (SubG *)&g->unk08; e = enext) {
            enext = e->next;
            func_80141720(&e);
        }
        func_80141720(&g);
    }
    for (f = D_80299210.next; f != &D_80299210; f = fnext) {
        fnext = f->next;
        func_80141720(&f);
    }
    for (l5 = D_802991A0.list.next; l5 != &D_802991A0.list; l5 = lnext) {
        lnext = l5->next;
        func_80141720(&l5);
    }
    if (arg0 != 0) {
        drainSceneList();
    }
    for (n = D_802AAF60.sentinel.prev; n != &D_802AAF60.sentinel; n = nnext) {
        if (n->sfx.handle != 0) {
            func_80178704(&n->sfx);
        }
        nnext = n->prev;
        func_80141720(&n);
    }
    func_801627AC(&D_8028F8E0);
    func_801627AC(&D_8028F9C8.unk004);
    func_801627AC(&D_802902D8);
    func_801627AC(&D_8029F978);
    func_801627AC(&D_8028FBD8.unk030);
    func_801627AC(&D_8028FBD8.unk114);
    for (act = D_8026A148.sentinel.unk00; act != &D_8026A148.sentinel; act = actnext) {
        actnext = act->unk00;
        func_80191548(act, act->unk20);
        func_801627AC(act);
    }
    for (m = D_8029F210.sentinel.prev; m != &D_8029F210.sentinel; m = mnext) {
        mnext = m->prev;
        func_801A8EF8(m);
    }
    for (plat = D_802904D0.sentinel.unk00; plat != &D_802904D0.sentinel; plat = platnext) {
        platnext = plat->unk00;
        func_80179F5C(plat, 0);
    }
    for (oa = D_802892D8.head.next; oa != &D_802892D8.head; oa = oanext) {
        oanext = oa->next;
        func_80141720(&oa);
    }
    func_8014ABEC();
    func_80141874();
    func_801456DC();
    D_801E7530[0].unk54 &= ~1;
    func_80188F90();
    func_801A6820();
    D_801F0198 = 0;
    if (arg0 != 0) {
        func_8011FD80();
    } else {
        func_8011FE48();
    }
    func_8013FC38(&D_802B0D10, 0x80400000 - (s32)&D_802B0D10);
    func_80150EA4(0);
    func_80162BE0();
}



/* Loads a level: resets the per-level state, picks the texture and object
 * banks (the world's, from D_801E7390, and the level's own, Level.unk28),
 * loads the HUD and effect bitmaps -- with the eleven controller-diagram
 * sprites when D_801EC7F0 is 2 -- builds the scene (func_80142A10,
 * func_8011C8F4), starts the level's music and sets the squared draw
 * distance.
 *
 * What the ROM decided:
 *  - `if (level != 0x2C) ... else ...` that way round: the ROM lays the
 *    one-call arm first (beq / nop / j with `li $a0,1` in the slot at
 *    0x8011DDCC). With the test as `== 0x2C` it is a `bnel` and three words
 *    short (434/437 LCS).
 *  - the draw distance is a 46-way `switch (level)`, jtbl_80100FC0, with the
 *    squared D_801EC7DA under the case labels and 40000.0f as the default
 *    (anything from 46 up takes the 40000.0f arm).
 *  - D_801F0124 is a `char *`: the byte at [10] is set to '1' plus
 *    func_801A67E4()'s result, a digit in a file name.
 *  - 0x801FAB78 is D_801FAA90[port].unk0E0[2], "frames since the button last
 *    went down", set to 99999.
 * &D_801E7530[0].unk01 in $s3 from 0x8011D8D0 to 0x8011DD4C and again in $s0
 * from 0x8011DDF0 is cse sharing the member's address along each path; every
 * access is written D_801E7530[0].unk01. */
void func_8011D88C(s32 level) {
    D_801EC7D2 = 0;
    func_80155A44("loadlevel");
    D_801EC7A4 = 0;
    D_801E7468 = 0;
    D_80290188[1] = 0;
    D_8029F5D0 = 0;
    D_8029F968 = 0;
    D_801E7530[0].unk01 = level;
    D_80297BEC &= 0xFFEFF87F;
    D_801F0124[10] = func_801A67E4() + '1';
    D_801EFC92 = 3;
    D_801E765A = 0;
    D_801E7658 = 0;
    D_801EEB78 = 1;
    func_801C066C(2, 0);
    func_801C066C(1, 0);
    func_80139D70(sprintf(D_8025D578, "Loading Level: %s\n-----------------------------------------------\n", D_801E6910[level].name));
    D_801F0198 = 0;
    func_80191260();
    func_8014F510(2);
    D_801ED408 = 0;
    if (D_801EC7F0 == 2) {
        D_801ED408 = 1;
        func_8014F510(0x12);
        func_8014A460(&D_801F8BD0[0], "padnobut1.bmp", 0x2E, 0xB6, 0, 1);
        func_8014A460(&D_801F8BD0[1], "padnobut2.bmp", 0x5E, 0xB6, 0, 1);
        func_8014A460(&D_801F8BD0[2], "a_button.bmp", 0x5C, 0xAB, 0, 1);
        func_8014A460(&D_801F8BD0[3], "b_button.bmp", 0x55, 0xA4, 0, 1);
        func_8014A460(&D_801F8BD0[4], "z_button.bmp", 0x46, 0xC8, 0, 1);
        func_8014A460(&D_801F8BD0[5], "cu_button.bmp", 0x63, 0x98, 0, 1);
        func_8014A460(&D_801F8BD0[6], "cd_button.bmp", 0x63, 0xA4, 0, 1);
        func_8014A460(&D_801F8BD0[7], "cl_button.bmp", 0x5D, 0x9E, 0, 1);
        func_8014A460(&D_801F8BD0[8], "cr_button.bmp", 0x69, 0x9E, 0, 1);
        func_8014A460(&D_801F8BD0[9], "stick.bmp", 0xA0, 0x96, 0, 1);
        func_8014A460(&D_801F8BD0[10], "r_button.bmp", 0x67, 0x8E, 0, 1);
    }
    func_8014FCF8(&D_80297908, func_80139CA0("newshadow.bmp"), 1);
    func_8014FCF8(&D_80297BF0, func_80139CA0("ai_ripple.bmp"), 1);
    func_8014FCF8(&D_80297910, func_80139CA0("blastring.bmp"), 1);
    func_8014FCF8(&D_8029790C, func_80139CA0("ai_wake.bmp"), 1);
    func_8014FCF8(&D_802AA798[0], func_80139CA0("mrtip.bmp"), 1);
    func_8014FCF8(&D_802AA798[1], func_80139CA0("mrtip2.bmp"), 1);
    func_8014FCF8(&D_8029793C, func_80139CA0("gloveprnt.bmp"), 1);
    func_8014A460(&D_802AA720, "mrtip.bmp", 0, 0, 0, 1);
    func_8014A460(&D_802AA828, "tippane.bmp", 0, 0, 0, 1);
    D_801E7530[0].unk03 = func_80124F2C(D_801E7530[0].unk01);
    if (D_801E7530[0].unk01 < 0x2E) {
        if (D_801E7530[0].unk01 == 0x2A) {
            func_8014F510(D_801E7390[0].unk01);
        } else if (D_801E7530[0].unk01 == 0x2B) {
            func_8014F510(0xC);
        } else {
            func_8014F510(D_801E7390[D_801E7530[0].unk03].unk01);
        }
        func_80150EA4(D_801E7390[D_801E7530[0].unk03].unk00);
    } else {
        if (D_801E7530[0].unk01 == 0x2E) {
            func_80179468(D_801EF494);
        }
        if (D_801E7530[0].unk01 == 0x2F) {
            func_80179468(D_801EF894);
        }
        func_8014F510(0xB);
    }
    if (D_801E7530[0].unk01 == 0x13) {
        if (D_80297BEC & 0x200000) {
            D_801E7590 = 1 - D_801E7590;
            func_8014F510(D_801E7590 + 0x10);
        } else {
            func_8014F510(0xF);
        }
    }
    if (level != 0x2C) {
        func_80150EA4(1);
    } else {
        func_8014F510(0xD);
        func_80150EA4(0x45);
    }
    func_80150EA4(D_801E6910[D_801E7530[0].unk01].unk28);
    func_80142A10();
    func_8011C8F4(level);
    D_801EC7CC = 0;
    if (D_801E7530[0].unk01 == 0x2A) {
        func_80177A14(D_801E6910[D_801E7390[D_801E7530[0].unk03].unk02[0]].unk35);
    } else if (D_801EC7F0 != 2 || D_801E7530[0].unk01 == 0x27) {
        if (D_801E7530[0].unk00 == 0xF) {
            func_80177A14(0x19);
        } else {
            func_80177A14(D_801E6910[level].unk35);
        }
    }
    switch (level) {
    case 0: case 1: case 2: case 3: case 4: case 5: case 6: case 7: case 8:
    case 13: case 14:
    case 18: case 19:
    case 23: case 24:
    case 28: case 29:
    case 33: case 34:
    case 38:
    case 40: case 41: case 42: case 43: case 44: case 45:
        D_801EC7A0 = D_801EC7DA * D_801EC7DA;
        break;
    default:
        D_801EC7A0 = 40000.0f;
        break;
    }
    D_801FAA90[D_80202218].unk0E0[2] = 99999;
}

/* The title screen's menu. The three-way `switch` is the reason this object
 * needed its .rodata run: its jump table lives there. Each arm writes out the
 * whole shared prologue -- cc1's cross-jumping merges the identical tails
 * itself and produces the ROM's shared labels, which writing the sequence
 * once after the switch does not.
 *
 * `line * spacing` with both as locals is the ROM's own `li 25` / `mult`,
 * not a folded 25 constant. The two alpha ternaries are spelled in opposite
 * senses (`== 0 ? 0xFF : 100` and `!= 1 ? 150 : 0xFF`) because ternary arm
 * placement decides which value lands on the fall-through, and the ROM puts a
 * different one there each time. */
void func_8011DF60(void) {
    s32 i;
    s32 line = 1;
    s32 spacing = 25;

    D_801E7530[0].unk00 = 1;
    if (D_801E747C == 0) {
        func_80145680(0);
        D_801E7530[0].unk54 = 0;
        D_80201004 = 0;
        D_802004E0 = 0;
        D_801E7598 = 0;
        D_801E7599 = 0;
        func_8011FD80();
        D_8028F9C8.unk100 = &D_801ED3C4;
        func_8011D88C(7);
        D_801ED400.enable = 0;
        func_8014D548();
        for (i = 13; i >= 0; i--) {
            D_801F7D90[i] = 0;
        }
        D_801F7D90[13] = func_801469E4(0xA0, line * spacing, 0xFF, 0xFF, 0xFF, 0xFF,
                                       0.8f, 0.8f, 0, D_801EACE0, 1);
        D_801E7594 = 999;
    }
    if (D_802004E0 >= 26) {
        func_80155AE4("titlescn");
    }
    func_80125040();
    func_8012643C();
    if (D_801E7594 != D_801E7598) {
        D_801E7594 = D_801E7598;
        for (i = 0; i < 11; i++) {
            func_80145CEC(D_801F7D90[i]);
        }
        D_801F7D90[0] = func_801469E4(0xA0, 0x8C, 0xFF, 0xFF, 0xFF,
                                      (D_801E7598 == 0) ? 0xFF : 100,
                                      1.0f, 1.0f, 0, D_801EAD20[0][D_801E7530[0].unk56], 1);
        D_801F7D90[1] = func_801469E4(0xA0, 0xAA, 0xFF, 0xFF, 0xFF,
                                      (D_801E7598 != 1) ? 150 : 0xFF,
                                      1.0f, 1.0f, 0, D_801EAD20[1][D_801E7530[0].unk56], 1);
        D_801F7D90[2] = func_801469E4(0xA0, 0xC8, 0xFF, 0xFF, 0xFF,
                                      (D_801E7598 == 2) ? 0xFF : 150,
                                      1.0f, 1.0f, 0, D_801EAD20[2][D_801E7530[0].unk56], 1);
    }
    D_801E747C = D_801E747C + 1;
    if (D_801E7599 == 0) {
        if (func_801399EC(D_80202218) != 0) {
            func_8014D4D0();
            D_801E7599 = 200;
        }
    }
    if (D_801FAA90[D_80202218].stickY >= 51) {
        if (D_801E7599 == 0) {
            if (D_801E7598 != 0) {
                D_801E7598 = D_801E7598 - 1;
                D_801E7599 = 10;
            }
        }
    } else if (D_801FAA90[D_80202218].stickY < -50) {
        if (D_801E7599 == 0) {
            if (D_801E7598 < 2) {
                D_801E7598 = D_801E7598 + 1;
                D_801E7599 = 10;
            }
        }
    } else {
        D_801E7599 = 0;
    }
    if (D_801E7599 != 0) {
        D_801E7599 = D_801E7599 - 1;
    }
    if (func_8014D5E0() != 0) {
        D_801E7599 = 0;
        D_801E747C = 0;
        for (i = 0; i < 14; i++) {
            func_80145CEC(D_801F7D90[i]);
        }
        switch (D_801E7598) {
        case 0:
            func_8011C810();
            D_80201004 = 0;
            D_802004E0 = 0;
            D_801ED400.r = D_801ED400.g = D_801ED400.b = 0;
            D_801E7530[0].unk0C = 300;
            func_801C0A2C(1, 1);
            while (func_801C0B00(1) != 0) {
            }
            func_8011CD50(1);
            func_8011FB8C();
            func_80155A44("titlescn");
            func_8011FF40(D_801E7530[0].unk01);
            break;
        case 1:
            func_8011C810();
            D_80201004 = 0;
            D_802004E0 = 0;
            D_801ED400.r = D_801ED400.g = D_801ED400.b = 0;
            D_801E7530[0].unk0C = 300;
            func_801C0A2C(1, 1);
            while (func_801C0B00(1) != 0) {
            }
            func_8011CD50(1);
            func_8011F9F4();
            func_80155A44("titlescn");
            func_8011FF40(0x2E);
            break;
        case 2:
            D_801E7530[0].unk00 = 2;
            break;
        }
    }
}

/* The level-select screen (ROM 0x8011E51C..0x8011EAB4, 359 words; the debug
 * sibling of func_8011DF60's title menu above, and built the same way: one
 * text sprite per visible line via func_801469E4, handles kept in an s32
 * table, rebuilt only when the selection changes).
 *
 * What it does, per frame: force save slot 6 (clear it, mark unk11); on the
 * first frame load "levelselect", clear the 14 sprite handles and put up the
 * "SELECT LEVEL" banner; delete the old list when the cursor moved; draw the
 * seven entries cursor-3..cursor+3 -- the selected one pulsing at 1.4x, the
 * others at 1.0x, odd rows in blue-less yellow (b = 0); then handle stick
 * up/down with a repeat delay, preview the level's music on button unk36,
 * clamp the cursor, and on confirm tear the screen down and start the level.
 *
 * Scored with
 *   AS_OPT=-O1 SEGSCORE=1 tools/try_match.sh <extract> func_8011E51C '-O2 -G0'
 * (game code; notes/SDK_REGION_MAP.md puts 0x8011C7F0 in the game's own
 * -O1, non-SDK assembler region, so no SDK=1). 359/359.
 *
 * NOTE ON THE OLD NEAR-MISS. notes/nearmiss/func_8011E51C_331of359.c does not
 * hold this function: its body is a copy of func_8011DF60 (it re-scores 4/359
 * today, 238 words). Its "331/359, +6 words, one missing live value" numbers
 * are nonetheless exactly what the first faithful draft of THIS body scores,
 * so the diagnosis survived the bad preservation -- and it was right: the ROM
 * saves $fp (0x8011E530) and the draft did not. The missing live value is the
 * else-branch alpha, see point 4 below.
 *
 * The four places where the spelling is pinned, each by measurement:
 *
 * 1. `(line << 1) * spacing` for the banner's y (0x8011E5E8 sll $a1,$s2,1;
 *    0x8011E5F8 mult $a1,$s7). `line * 2 * spacing` and `2 * line * spacing`
 *    let fold re-associate the constant onto `spacing` (sll $a1,$s7,1;
 *    mult $s2,$a1); `line * spacing * 2`, `spacing * line * 2`,
 *    `spacing * 2 * line` and `spacing * (line * 2)` all put a different
 *    operand pair on the mult. `(line + line) * spacing` is byte-identical to
 *    the shift. `line`/`spacing` are locals with initialisers for the same
 *    reason as in func_8011DF60: the ROM materialises 1 and 17 into $s2/$s7
 *    (0x8011E5A0/E5A8) rather than folding a constant y.
 *
 * 2. The cursor clamp is ONE statement,
 *    `D_801E75A0 = D_801F7DC8 - 1 > MAX0 ? MAX0 : D_801F7DC8 - 1`
 *    with MAX0 = `(D_801E75A0 > 0 ? D_801E75A0 : 0)` written out twice. The
 *    ROM (0x8011E93C..0x8011E988) computes MAX0 with cc1's own branch-free
 *    nor/sra/and, tests `slt MAX0, count-1` with beqz, and on the taken arm
 *    RELOADS D_801E75A0 and recomputes MAX0 (0x8011E968..E978) -- the
 *    double evaluation of a macro-style MIN(MAX()). Measured spellings of the
 *    same value: `C < M ? C : M` (the textbook MIN) 354 words (the select
 *    turns into branches); `M > C ? C : M` and `M >= C ? C : M` 75/359 (the
 *    slt operands swap); MAX0 as `cur < 0 ? 0 : cur` inside the MIN 365
 *    words (branches again instead of nor/sra/and).
 *
 * 3. The list loop runs `i` over cursor-3..cursor+3 re-reading D_801E75A0 in
 *    the bound (0x8011E800, every iteration: the calls clobber it), with
 *    `line` restarted at 0 and pre-incremented at the top of the body. That
 *    is the shape loop.c strength-reduces into the ROM's three givs: $s3 =
 *    &D_801F7DCC[line-1] stepped by 4 (0x8011E718), $s2 = line*spacing+0x37
 *    stepped by spacing (0x8011E720), and $s4 = i*0x38 for the level record
 *    (0x8011E818). `line = 0` sits before func_80125040() and lands in that
 *    call's delay slot (0x8011E660). The `0 <= i && i < D_801F7DC8` guard,
 *    the odd-row b of `(i & 1) ? 0 : 0xFF` in a u8 (sltiu/negu at
 *    0x8011E738, re-extended with andi 0xFF at each use), the (s16) on y
 *    (sll/sra 16 at 0x8011E76C, 0x8011E7C4; dropping it loses those two pairs,
 *    357 words) and the (u8) on the pulse alpha (andi at 0x8011E7AC; dropping
 *    it, 358 words) are all read straight off the ROM. Spelling the handle
 *    store `(&D_801F7DC8)[line]` or the colour `(i & 1) == 0 ? 0xFF : 0` is
 *    byte-identical.
 *
 * 4. THE NINTH CALLEE-SAVED REGISTER: `alpha = 0xFF;` as the first statement
 *    of the else-if arm, passed as the call's alpha. The ROM holds that 0xFF in
 *    $fp across the whole loop (0x8011E6F0 addiu $fp,$zero,0xFF in the
 *    preheader, used at 0x8011E7DC sw $fp,0x14($sp)), which is the extra
 *    save/restore pair (0x8011E530/0x8011EA78) and the shift of $ra to
 *    0x5C($sp). Why a statement and not the literal: loop.c hoists an
 *    invariant `reg = const` only if threshold * uses * lifetime >=
 *    insn_count, and the `.loop` dump of the literal spelling shows it as
 *    `regno 163 (life 1), move-insn savings 1 not desirable` against an
 *    86-insn loop -- the stack-arg store forces the constant into a pseudo
 *    immediately before the `sw`, so its life is one insn. Set by a statement
 *    at the head of the arm, the pseudo lives across the other argument
 *    setups (life > 1) and passes; cse cannot fold it back into the store
 *    because `sw` has no immediate form. The POSITION is pinned too: hoisted
 *    movables are emitted in loop order, and the ROM's preheader has $fp
 *    between the 1 in $s5 (0x8011E6EC) and the 1.0f in $f20 (0x8011E6F4),
 *    i.e. exactly where the else arm's insns sit. Measured: alpha assigned
 *    just before the `for` 130/359 and at the top of the loop body 129/359
 *    (both get $fp but hoist it first, ahead of $s6, reordering the
 *    preheader); a u8 alpha 74/359; giving the selected arm its own
 *    `alpha = D_801E747C * 40` 74/359 (u8) / 360 words (s32 with the cast);
 *    the plain literal 0xFF 365 words (no $fp: the 331/359 near-miss).
 *
 * Everything else is ordinary: the slot reset passes &D_801EAA44[6] with the
 * index already constant (la of D_801EAA44+0xA8 at 0x8011E520) but indexes
 * unk11 through a reloaded D_801EAB24 (lh at 0x8011E578, after the call);
 * the stick tests are two independent `if`s inside the repeat-delay `else`
 * (0x8011E854..0x8011E8CC: the first decrements from the cursor value
 * already in $a0, the second reloads); D_801FAA90[..].unk036[2] is Pad190's
 * third "went down" byte (lbu of D_801FAA90+0x38 = 0x801FAAC8 at 0x8011E900); the
 * level record's +0x35 byte is Level.unk35 (0x8011E928); the teardown tail
 * repeats func_8011DF60's sequence including the right-to-left
 * `r = g = b = 0` chain (sb +2,+1,+0 at 0x8011EA04..EA14). */
void func_8011E51C(void) {
    s32 i;
    s32 line = 1;
    s32 spacing = 17;
    u8 col;
    s32 alpha;

    D_801EAB24 = 6;                                     /* 0x8011E568 sh */
    func_8013FBC0(&D_801EAA44[6], sizeof(SaveSlot));    /* 0x8011E56C, a1 = 0x1C */
    D_801EAA44[D_801EAB24].unk11 = 1;                   /* 0x8011E578..E594 */
    if (D_801E747C == 0) {                              /* 0x8011E5A4 */
        func_80155A44("levelselect");
        func_8014D548();
        for (i = 13; i >= 0; i--) {                     /* 0x8011E5CC, pointer walk down from [13] */
            D_801F7DCC[i] = 0;
        }
        D_801F7DCC[11] = func_801469E4(0xA0, (line << 1) * spacing, 0xFF, 0xFF, 0xFF, 0xFF,
                                       1.0f, 1.0f, 0, "SELECT LEVEL", 1);   /* 0x8011E624 */
        func_80155AE4("levelseect");                    /* sic: the ROM's own string */
        D_801E75A4 = 999;                               /* forces the first list build */
        D_801F7DC8 = 42;                                /* number of levels */
    }
    line = 0;                                           /* delay slot at 0x8011E660 */
    func_80125040();
    D_801E747C = D_801E747C + 1;                        /* 0x8011E67C..E684 */
    if (D_801E75A4 != D_801E75A0) {                     /* 0x8011E688 */
        for (i = 0; i < 11; i++) {                      /* 0x8011E698 */
            func_80145CEC(D_801F7DCC[i]);
        }
    }
    func_80145680(1);
    for (i = D_801E75A0 - 3; i <= D_801E75A0 + 3; i++) {   /* 0x8011E6C4 / exit test 0x8011E800 */
        line++;
        if (i >= 0 && i < D_801F7DC8) {                 /* 0x8011E71C, 0x8011E730 */
            col = (i & 1) ? 0 : 0xFF;                   /* 0x8011E734..E73C */
            sprintf(D_802846F8, "%s", D_801E6910[i].name);  /* 0x8011E754 */
            if (i == D_801E75A0) {                      /* 0x8011E764, reloaded after sprintf */
                D_801F7DCC[line - 1] = func_801469E4(0xA0, (s16)(line * spacing + 0x37), 0xFF, 0xFF, col,
                                                     (u8)(D_801E747C * 40), 1.4f, 1.4f, 1, D_802846F8, 1);
            } else if (D_801E75A4 != D_801E75A0) {      /* 0x8011E7C0 */
                alpha = 0xFF;                           /* see point 4: hoisted into $fp */
                D_801F7DCC[line - 1] = func_801469E4(0xA0, (s16)(line * spacing + 0x37), 0xFF, 0xFF, col,
                                                     alpha, 1.0f, 1.0f, 0, D_802846F8, 1);
            }                                           /* both calls cross-jump to 0x8011E7F4 */
        }
    }
    func_80145680(0);                                   /* 0x8011E81C */
    D_801E75A4 = D_801E75A0;                            /* 0x8011E838 */
    if (D_801E75A8 != 0) {                              /* 0x8011E83C: repeat delay */
        D_801E75A8--;
    } else {
        if (D_801FAA90[D_80202218].stickY >= 51) {       /* 0x8011E87C slti 0x33 */
            D_801E75A0--;
            D_801E75A8 = 1;
        }
        if (D_801FAA90[D_80202218].stickY < -50) {       /* 0x8011E8A8 slti -0x32 */
            D_801E75A8 = 1;
            D_801E75A0++;
        }
    }
    func_801C066C(2, 20000);                            /* 0x8011E8D4 */
    if (D_801FAA90[D_80202218].unk036[2] != 0) {            /* 0x8011E900 */
        func_80177A14(D_801E6910[D_801E75A0].unk35);    /* 0x8011E92C */
    }
    func_8010E6AC();
    D_801E75A0 = D_801F7DC8 - 1 > (D_801E75A0 > 0 ? D_801E75A0 : 0)
                     ? (D_801E75A0 > 0 ? D_801E75A0 : 0)
                     : D_801F7DC8 - 1;                  /* point 2: 0x8011E93C..E988 */
    if (D_801E75A8 == 0) {                              /* 0x8011E98C */
        if (func_801399EC(D_80202218) != 0) {
            func_8014D4D0();
            D_801E75A8 = 200;
        }
    }
    if (func_8014D5E0() != 0) {                         /* 0x8011E9C0: confirm */
        D_801E75A8 = 0;
        D_8028F9C8.unk12C = 0;
        func_8011C810();
        D_80201004 = 0;
        D_802004E0 = 0;
        D_801ED400.r = D_801ED400.g = D_801ED400.b = 0;
        D_801E7530[0].unk0C = 300;
        func_801C0A2C(1, 1);
        while (func_801C0B00(1) != 0) {                 /* 0x8011EA28 */
        }
        func_8011CD50(1);
        func_8011F9F4();
        func_80155A44("levelselec");                    /* sic */
        D_801EFD00 = -1;                                /* 0x8011EA68 */
        func_8011FF40(D_801E75A0);                      /* 0x8011EA6C */
    }
}


/* The time-trial screen's state (func_8011EAB8): whether a time was reset
 * and whether the "reset?" prompt is up; its text handles, three to a line;
 * the levels that have a best time to show (48 at most), how many, and the
 * first; the cursor, the cursor the list was last built for, and the stick's
 * repeat delay (whose sign also carries the choice out of the screen: 200
 * to play, -200 to leave). D_801EAE70 holds the screen's messages, three
 * languages each, indexed flat; the world names behind them are an array of
 * their own -- see the function. */
extern s32   D_801F7E04;
extern s32   D_801F7E08;
extern s32   D_801F7E0C[14][3];
extern s32   D_801F7EB4[48];
extern s32   D_801F7F74;
extern s32   D_801F7F78;
extern s32   D_801E75AC;
extern s32   D_801E75B0;
extern s32   D_801E75B4;
extern s32   D_801E58B4;
extern char *D_801EADA4[];
extern char *D_801EADC8[];
extern char *D_801EAE70[];
extern char *D_801EAEAC[][3];
void func_8011CD50(s32 arg0);
s16  func_80145928(u8 *str, f32 sx, f32 sy);

/* The time-trial screen: the levels with a best time, seven lines at a time
 * around the cursor ("world n", the time as m:ss, the initials), the
 * selected line pulsing; button 2 asks to reset the selected time to its
 * default (D_801E6850) and asks again; button 0 plays the level; button 1
 * backs out. Built like func_8011E51C above it.
 *
 * What the ROM decided:
 *  - the first line shown is `(cursor - 3 > count - 7) ? count - 7 :
 *    cursor - 3`, that way round: count - 7 is computed, copied to the
 *    variable, and replaced when the test fails (0x8011EE48..0x8011EE60).
 *    MIN(count - 7, cursor - 3), the test as `>=` with the arms swapped,
 *    MAX, and an assignment followed by an `if` or a conditional were built:
 *    969..972/975 LCS.
 *  - `buf` is 32 bytes (25..32; it rounds to 8): the frame is 0xA0 with it
 *    and 0xB0 with 48. The 0x18 bytes behind it are cc1's own, and one word
 *    of them is used: all nine call-saved registers are taken, so the
 *    second y giv lives at 0x64($sp), and 18, 0xFF, 1 and two addresses are
 *    materialised into $t1 at each use.
 *  - D_801EAE70[lang + 9] is one array with [lang]: with 0x801EAE94 as a
 *    symbol of its own the function is 973 words. 0x801EAEAC, the world
 *    names, is NOT part of it: as D_801EAE70[5 + world][lang] its address
 *    is related to the others and hoisted (954/975); the ROM forms it by
 *    itself inside the loop (0x8011EED8).
 *  - the times are `(s16)(t / 60)` and `(s16)(t % 60)` on the s16 member
 *    (the sll/sra pairs at 0x8011EFA8 and 0x8011EFC0).
 *  - the "no times" message is a three-way `switch` on the language with the
 *    call in every arm (1.0f for language 0, 0.8f for the others); its alpha
 *    is a u8 local assigned from the float (the unsigned conversion, then
 *    `andi 0xFF` at the merged call; 906/975 LCS as an s32).
 *  - the reset is a struct assignment between two LevelBest arrays (lwl/lwr
 *    and an lh: six bytes at alignment 2); D_801E6850 is `u8[]` in
 *    variables.h and is cast.
 *  - unlike func_8011E51C, a literal 0xFF for the unselected lines' alpha is
 *    byte-identical to a local here (there is no register left to hoist it
 *    into), so there is none. `spacing` is a local all the same: with a
 *    literal 18 the products are shifts and adds (934/975 LCS), where the
 *    ROM multiplies by a register.
 * "%d:%02d" is also func_80120D18's; cc1 pools it here, with the first
 * function that uses it. */
void func_8011EAB8(void) {
    char buf[32];
    s32 i;
    s32 j;
    s32 line = 1;
    s32 spacing = 18;
    u8 col;
    u8 fade;

    D_801EAB24 = 6;
    func_8013FBC0(&D_801EAA44[6], sizeof(SaveSlot));
    D_801EAA44[D_801EAB24].unk11 = 2;
    func_8012643C();
    D_801E7530[0].unk54 = 0;
    if (D_801E747C == 0) {
        func_80155A44("timetrial");
        D_801F7E04 = 0;
        D_801F7E08 = 0;
        func_8014D548();
        for (i = 0; i < 14; i++) {
            for (j = 2; j >= 0; j--) {
                D_801F7E0C[i][j] = 0;
            }
        }
        D_801F7E0C[11][0] = func_801469E4(0xA0, (line << 1) * spacing, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 0,
                                          D_801EADC8[D_801E7530[0].unk56], 1);
        D_801E75B4 = 0;
        D_801E75B0 = 999;
        D_801F7F74 = 0;
        for (j = 0; j < 48; j++) {
            if (func_8012ABFC(j) != 0 && func_8012AC54(j) != 0) {
                if (D_801F7F74 == 0) {
                    D_801F7F78 = j;
                }
                D_801F7EB4[D_801F7F74++] = j;
            }
        }
        func_80145680(1);
        D_801F7E0C[12][0] = func_801469E4((s16)(0x104 - func_80145928(D_801EAE70[D_801E7530[0].unk56], 1.0f, 1.0f) / 2),
                                          0xCA, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 0,
                                          D_801EAE70[D_801E7530[0].unk56], 0);
        if (D_801F7F74 != 0) {
            D_801F7E0C[13][0] = func_801469E4(0x28, 0xCA, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 0,
                                              D_801EAE70[D_801E7530[0].unk56 + 9], 0);
        }
        func_80145680(0);
        func_80155AE4("timetrial");
    }
    func_80125040();
    D_801E747C++;
    if (D_801E75B0 != D_801E75AC) {
        for (i = 0; i < 11; i++) {
            for (j = 0; j < 3; j++) {
                func_80145CEC(D_801F7E0C[i][j]);
            }
        }
    }
    func_80145680(1);
    line = 0;
    for (i = (D_801E75AC - 3 > D_801F7F74 - 7) ? D_801F7F74 - 7 : D_801E75AC - 3; i < D_801F7F74 && line < 7; i++) {
        if (i >= 0 && i < 48) {
            line++;
            col = (line & 1) ? 0 : 0xFF;
            sprintf(D_802846F8, "%s %d", D_801EAEAC[(D_801F7EB4[i] - 10) / 5][D_801E7530[0].unk56],
                    (D_801F7EB4[i] - 10) % 5 + 1);
            sprintf(buf, "%d:%02d", (s16)(D_801E6790[D_801E6910[D_801F7EB4[i]].unk2C].score / 60),
                    (s16)(D_801E6790[D_801E6910[D_801F7EB4[i]].unk2C].score % 60));
            if (i == D_801E75AC) {
                if (D_801F7E08 != 0) {
                    D_801F7E0C[line - 1][0] = func_801469E4(0x28, (s16)(line * spacing + 0x2A), 0xFF, 0xFF, 0xFF,
                                                            (u8)(D_801E747C * 40), 1.0f, 1.3f, 1,
                                                            D_801EAE70[D_801E7530[0].unk56 + 9], 0);
                    D_801F7E0C[line - 1][1] = func_801469E4(0xAA, (s16)(line * spacing + 0x2A), 0xFF, 0xFF, 0xFF,
                                                            (u8)(D_801E747C * 40), 1.0f, 1.3f, 1,
                                                            D_801EAE70[D_801E7530[0].unk56], 0);
                } else {
                    D_801F7E0C[line - 1][0] = func_801469E4(0x28, (s16)(line * spacing + 0x2A), 0xFF, 0xFF, col,
                                                            (u8)(D_801E747C * 40), 1.0f, 1.3f, 1, D_802846F8, 0);
                    D_801F7E0C[line - 1][1] = func_801469E4(0xAA, (s16)(line * spacing + 0x2A), 0xFF, 0xFF, col,
                                                            (u8)(D_801E747C * 40), 1.0f, 1.3f, 1, buf, 0);
                    D_801F7E0C[line - 1][2] = func_801469E4(0xFA, (s16)(line * spacing + 0x2A), 0xFF, 0xFF, col,
                                                            (u8)(D_801E747C * 40), 1.0f, 1.3f, 1,
                                                            D_801E6790[D_801E6910[D_801F7EB4[i]].unk2C].name, 0);
                }
            } else if (D_801E75B0 != D_801E75AC) {
                D_801F7E0C[line - 1][0] = func_801469E4(0x28, (s16)(line * spacing + 0x2D), 0xFF, 0xFF, col, 0xFF,
                                                        1.0f, 1.0f, 0, D_802846F8, 0);
                D_801F7E0C[line - 1][1] = func_801469E4(0xAA, (s16)(line * spacing + 0x2D), 0xFF, 0xFF, col, 0xFF,
                                                        1.0f, 1.0f, 0, buf, 0);
                D_801F7E0C[line - 1][2] = func_801469E4(0xFA, (s16)(line * spacing + 0x2D), 0xFF, 0xFF, col, 0xFF,
                                                        1.0f, 1.0f, 0,
                                                        D_801E6790[D_801E6910[D_801F7EB4[i]].unk2C].name, 0);
            }
        }
    }
    func_80145680(0);
    if (D_801F7F74 == 0) {
        switch (D_801E7530[0].unk56) {
        case 0:
            fade = func_80149724(5.0f, D_801E747C, 0) * 95.0f + 160.0f;
            func_801469E4(0xA0, 100, 0xFF, 0xFF, 0xFF, fade, 1.0f, 1.0f, 1, D_801EADA4[D_801E7530[0].unk56], 1);
            break;
        case 1:
            fade = func_80149724(5.0f, D_801E747C, 0) * 95.0f + 160.0f;
            func_801469E4(0xA0, 100, 0xFF, 0xFF, 0xFF, fade, 0.8f, 0.8f, 1, D_801EADA4[D_801E7530[0].unk56], 1);
            break;
        case 2:
            fade = func_80149724(5.0f, D_801E747C, 0) * 95.0f + 160.0f;
            func_801469E4(0xA0, 100, 0xFF, 0xFF, 0xFF, fade, 0.8f, 0.8f, 1, D_801EADA4[D_801E7530[0].unk56], 1);
            break;
        }
    }
    D_801E75B0 = D_801E75AC;
    if (D_801E75B4 != 0) {
        D_801E75B4--;
    } else if (D_801F7E08 == 0) {
        if (D_801FAA90[D_80202218].stickY >= 51) {
            if (D_801E75AC > 0) {
                func_801793DC(0xD4, 100, 0x80, 0x80);
                D_801E75AC--;
            }
            D_801E75B4 = 3;
        }
        if (D_801FAA90[D_80202218].stickY < -50) {
            if (D_801E75AC < D_801F7F74 - 1) {
                func_801793DC(0xD4, 100, 0x80, 0x80);
                D_801E75AC++;
            }
            D_801E75B4 = 3;
        }
    }
    func_8010E6AC();
    D_801E75AC = D_801F7F74 - 1 > (D_801E75AC > 0 ? D_801E75AC : 0)
                     ? (D_801E75AC > 0 ? D_801E75AC : 0)
                     : D_801F7F74 - 1;
    if (D_801E75B4 == 0) {
        if (D_801FAA90[D_80202218].unk036[2] != 0 && D_801F7F74 != 0) {
            if (D_801F7E08 == 0) {
                func_801793DC(0xD8, 100, 0x80, 0x80);
                D_801F7E08 = 1;
            } else {
                func_801793DC(0xD8, 100, 0x80, 0x80);
                D_801E6790[D_801E6910[D_801F7EB4[D_801E75AC]].unk2C] =
                    ((LevelBest *)D_801E6850)[D_801E6910[D_801F7EB4[D_801E75AC]].unk2C];
                D_801F7E04 = 1;
                D_801F7E08 = 0;
            }
        }
        if (D_801FAA90[D_80202218].unk036[0] != 0 && D_801F7F74 != 0) {
            func_801793DC(0xD8, 100, 0x80, 0x80);
            D_801EC7D2 = 1;
            func_8014D4D0();
            D_801E75B4 = 200;
        } else if (D_801FAA90[D_80202218].unk036[1] != 0 ||
                   (D_801FAA90[D_80202218].unk036[0] != 0 && D_801F7F74 == 0)) {
            func_801793DC(0xD9, 100, 0x80, 0x80);
            if (D_801F7E08 != 0) {
                D_801F7E08 = 0;
            } else {
                D_801EC7D2 = 1;
                func_8014D4D0();
                D_801E75B4 = -200;
            }
        }
    }
    if (func_8014D5E0() != 0) {
        func_80155A44("timetrial");
        D_8028F9C8.unk12C = 0;
        func_8011C810();
        D_801E747C = 0;
        D_80201004 = 0;
        D_802004E0 = 0;
        D_801ED400.r = D_801ED400.g = D_801ED400.b = 0;
        D_801E7530[0].unk0C = 300;
        func_801C0A2C(1, 1);
        while (func_801C0B00(1) != 0) {
        }
        func_8011CD50(1);
        if (D_801F7E04 != 0) {
            func_80132C04();
            func_80132DA8();
        }
        if (D_801E75B4 > 0) {
            func_8011F9F4();
            func_80155A44("timetrial");
            D_801E7530[0].unk00 = 4;
            D_801EFD00 = -1;
            func_8011FF40(D_801F7EB4[D_801E75AC]);
        } else {
            D_801E7530[0].unk00 = 1;
            D_801E58B4 = 1;
            D_801E58A8 = 0;
        }
    }
}

/* Starts a fresh run. Three spellings here are pinned by exclusion:
 *
 * The `unk04 = unk12 = 0` chain is required (89/102 as two statements). A
 * QImode store to a varying address sets cse's `writes_ptr->all` and kills
 * EVERY cached memory reference, scalars included, because ANSI lets char *
 * alias anything; an SImode store into a struct array only sets `nonscalar`.
 * So the `sb` at +0x12 kills the cached `lh D_801EAB24` and the `sw` at +0x04
 * does not. The ROM shares one index across +0x12 and +0x04 and reloads only
 * for +0x13, which happens only if the +0x04 address was computed before the
 * inner store was expanded -- that is the chain.
 *
 * The clearing loop walks a pointer and `i` is initialised FIRST. Indexing
 * (`D_801E7530[0].unk05[i] = 0`) keeps the symbolic `sb $0,SYM($a2)` form and
 * loses the ROM's pointer giv (67/102); declaring the pointer before the
 * `for` gives the right instructions but swaps $a2/$a3 (89/102), because
 * local-alloc breaks a tie on birth order and the pointer is then born first.
 *
 * unk05's base is proved at 0x801E7535 rather than 0x801E7534: func_8011FB8C
 * below reduces the same array to a giv starting at 0x801E7536 with the
 * counter at 1 and the bound `slti 0x7`, so base + 1 = 0x7536. A base at
 * 0x7534 would need `slti 0x8`.
 *
 * The Vec3f zeroing is again a right-to-left chain: the stores come out
 * 0xE0, 0xDC, 0xD8. */
void func_8011F9F4(void) {
    s32 i;
    s8 *p;

    D_801EFD00 = -1;
    D_80299398 = 0;
    D_801EFCD8.x = D_801EFCD8.y = D_801EFCD8.z = 0.0f;
    D_801EAA44[D_801EAB24].unk18 = D_801E65C0;
    D_801EAA44[D_801EAB24].unk1A = D_801E65C4;
    for (i = 6, p = &D_801E7530[0].unk05[6]; i >= 0; i--) {
        *p-- = 0;
    }
    D_801EAA44[D_801EAB24].unk04 = D_801EAA44[D_801EAB24].unk12 = 0;
    D_801EAA44[D_801EAB24].unk13 = 0;
    D_801E7530[0].unk04 = 0;
    D_801E7530[0].unk03 = 0;
    D_801E7530[0].unk54 = 0;
    D_8028FBD8.unk20 = 0;
    func_8013FBC0(D_80290188, 100);
    D_801EAA44[D_801EAB24].unk10 = D_80290188[2] =
        D_801E7500[D_801EAA44[D_801EAB24].unk11].unk00;
    D_80290188[3] = 3;
    D_80290188[22] = 15;
    D_8028F9C8.unk100 = &D_802902D8.unk34;
    D_8028F9C8.unk15C = 180.0f;
}

/* Reloads a run from the save slot. Two levers, both with the alternative
 * excluded:
 *
 * The loop body is `if`/`else` with a store in each arm, not a ternary:
 * `x = cond ? 1 : 0` folds to the bare `(y >> s) & 1`, one `sb` and no
 * branch, and the address then has a single use so loop.c will not reduce it
 * to a pointer giv. Two stores give the ROM's `beql` with `sb $zero` in the
 * annulled slot AND the pointer giv, plus the hoisted 1 in $a3.
 *
 * `D_801E7530[0].unk01 = ...unk13;` sits where the LOAD is in the ROM, not
 * where the store is (102/118 if moved to the store's position). This
 * CORRECTS the store-order oracle as tools/MATCHING_GUIDE.md states it:
 * stores to DISTINCT FIXED globals have output_dependence 0, because two
 * different symbol_refs never conflict in memrefs_conflict_p, so sched1 does
 * reorder them freely. The oracle only holds for stores sched1 cannot prove
 * disjoint -- through a pointer, or into the same object. Same reason the
 * `?:` for D_80290188[2] has to precede the `[3]` store: written the other
 * way round the store is emitted ahead of the branch and in symbolic form,
 * 55/118.
 *
 * The camera's two members (0x8028FAC8, 0x8028FB24) are written after
 * `D_80290188[0] = ...unk0C`, as func_8011F9F4 has them behind its own
 * D_80290188 stores. While this file declared them as two scalars the
 * function matched with the camera pointer written ahead of that statement
 * (a scalar store floats past the varying load; a member's does not): with
 * the members, all 120 orders of the five statements from `[3] = 3` were
 * built and only this one and the one with the last two swapped are the
 * ROM's (107/118 for the old order). */
void func_8011FB8C(void) {
    s32 i;

    D_80299398 = 0;
    D_801E65C0 = D_801EAA44[D_801EAB24].unk18;
    D_801E65C4 = D_801EAA44[D_801EAB24].unk1A;
    for (i = 1; i < 7; i++) {
        if ((D_801EAA44[D_801EAB24].unk04 >> ((i - 1) * 5 + 3)) & 1) {
            D_801E7530[0].unk05[i] = 1;
        } else {
            D_801E7530[0].unk05[i] = 0;
        }
    }
    D_801E7530[0].unk04 = 0;
    D_801E7530[0].unk03 = 0;
    D_801E7530[0].unk01 = D_801EAA44[D_801EAB24].unk13;
    D_801E7530[0].unk54 = 0;
    D_801EFD00 = -1;
    D_8028FBD8.unk20 = 0;
    func_8013FBC0(D_80290188, 100);
    D_80290188[2] = (D_801EAA44[D_801EAB24].unk10 < 3)
                        ? 3
                        : D_801EAA44[D_801EAB24].unk10;
    D_80290188[3] = 3;
    D_80290188[22] = 15;
    D_80290188[0] = D_801EAA44[D_801EAB24].unk0C;
    D_8028F9C8.unk100 = &D_802902D8.unk34;
    D_8028F9C8.unk15C = 180.0f;
    D_801FA9A8[0] = D_801EAA44[D_801EAB24].unk00;
    D_801FA9A8[1] = D_801EAA44[D_801EAB24].unk01;
    D_801FA9A8[2] = D_801EAA44[D_801EAB24].unk02;
}

/* Resets two per-level counters. `__inline`, not static, on the same
 * evidence as func_8011C870: out of line here and open-coded in
 * func_8011FF40 (0x8012022C..0x80120238); written out there the bytes are the
 * same. */
__inline void func_8011FD64(void) {
    D_8028FBD8.unk20 = 0;
    D_80290188[22] = 15;
}

/* The same 21-call init run as func_8011FE48 below, with one extra call at
 * the end. The two are a genuine source duplicate pair rather than one
 * calling the other: both open-code the whole run, and the only difference in
 * the ROM is the trailing `jal func_8014A9FC`.
 *
 * `__inline`, not static: func_8011CD50 and func_8011DF60, above this
 * definition, reach it by `jal`; func_8011FF40 and func_801282BC, below it,
 * carry the 22 calls open-coded. (Written out in those two the bytes are the
 * same; this file used to write them out in func_801282BC.) */
__inline void func_8011FD80(void) {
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


/* func_801246AC's timers (the warp lock, the hub exit's repeat delay, the
 * goal's; func_8011FF40 clears the first and the last) and the angle and step of its sparks; D_801E7460 is s16 in
 * src/code_80165340.c too. */
extern s16 D_801E7460;
extern s16 D_801E7466;
extern s16 D_801E7620;
extern f32 D_801E7624;
extern f32 D_801E7628;

/* What func_8011FF40 sets up. Meter is src/code_8014A5C0.c's 0x18-byte
 * record (nine of them end exactly at 0x80284E98); the demo cursor pair is
 * src/code_80133E60.c's (`u16 *`: the second is the first plus four bytes at
 * 0x80120190). D_801F1BE4 is stored by address only. */
typedef struct Meter {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ s32 unk04;
    /* 0x08 */ s32 unk08;
    /* 0x0C */ s32 unk0C;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ void *unk14;
} Meter; /* 0x18 */

extern Meter  D_80284DC0[];
extern u16   *D_801EC768;
extern u16   *D_801FB260;
extern s32    D_801EF480;
extern s32    D_801EF484;
extern s32    D_801EFDC0;
extern s16    D_801E7464;
extern s16    D_802AAFDC;
extern u8     D_801F1BE4[];
void func_8014707C(void);
void func_8014E760(void);
void func_801BB554(s16 arg0, s16 arg1, s16 arg2, u8 arg3, u8 arg4, u8 arg5, s8 arg6, s8 arg7, u8 arg8, s16 arg9);
void func_80178A58(s32 arg0, s32 arg1, s32 arg2);
s32  func_80128D34(void);

/* Starts a level: the per-run flags, the subsystem init run, the level's
 * load (func_8011D88C), then the HUD -- the two health sprites, the boss's
 * five-segment hit bar with its colours by boss level or the four test
 * tubes, the lives and card sprites, the nine meters and their three text
 * entries -- and the game mode (4 for a level, 5 for the levels from 0x2E).
 *
 * What the ROM decided:
 *  - D_801EF484 is assigned the value of the `||` chain itself. As an
 *    if/else storing 1 and 0 the function is three words long (718/724 LCS);
 *    the ROM zeroes $a1 in the first test's slot and stores it once
 *    (0x801203A0, 0x801203D8).
 *  - the hit bar's colours: the chained assignments are read off the store
 *    order (right to left): bars 4,3,2 share one in case 0xD (stored 2,3,4),
 *    bars 0,1,2 in cases 0x17 and 0x1C (stored 2,1,0); cases 0x12 and 0x28
 *    are nine plain statements.
 *  - the switch is on the level byte itself: `lbu`, -0xD, sign-extended from
 *    eight bits, 28 entries (jtbl_801011D0).
 *  - the second text entry is meter 3's (0x80284E1C) and reads meter 3's
 *    alpha; the harness scored the function FULL with meter 2 there, only
 *    the resolved comparison showed the wrong addend.
 *  - the empty string is a literal: one copy, pooled behind this function's
 *    other strings (0x801011B4).
 * func_8011FD80, func_8011C870 and func_8011FD64 are open-coded here; see
 * their comments. */
void func_8011FF40(s32 level) {
    s32 i;

    if (level == 0x27) {
        D_801EC7F0 = 2;
    }
    D_801ED670 = 0;
    if (D_801EAA44[D_801EAB24].unk11 == 0) {
        D_80297BEC |= 1;
    }
    if (D_801EAA44[D_801EAB24].unk11 == 0 || D_801EAA44[D_801EAB24].unk13 == 7) {
        D_801E7464 = 1;
    } else {
        D_801E7464 = 0;
    }
    if (level == 0x22) {
        D_801EFDC0 = 0xF;
    } else {
        D_801EFDC0 = 0x14;
    }
    D_8028F814 = 0;
    D_801E7620 = 0;
    D_801E7460 = 0;
    func_8014707C();
    D_8028F9C8.unk100 = &D_802902D8.unk34;
    D_80201004 = 0;
    D_802004E0 = 0;
    D_801EC7CC = 0;
    D_801ED680 = 1.2f;
    func_80155A44("stnewlevel");
    func_80145E30();
    func_8011FD80();
    D_801EF480 = D_801E6910[level].unk30;
    if (D_801EC7F0 == 1) {
        D_801EC768 = func_8013FCDC(0x2800, 0, "reckey");
        D_801FB260 = D_801EC768 + 2;
    } else if (D_801EC7F0 == 2) {
        D_801EC768 = (u16 *)func_801526C4(level);
    }
    func_8011C870();
    func_8011FD64();
    func_8011D88C(level);
    if (level == 0x2A) {
        for (i = 1; i < 4; i++) {
            if ((D_80297BEC & 0x2000000) ||
                ((D_801EAA44[D_801EAB24].unk04 >> ((D_801E7530[0].unk03 - 1) * 5 + i - 1)) & 1) ||
                ((D_801EAA44[D_801EAB24].unk04 >> ((D_801E7530[0].unk03 - 1) * 5 + i)) & 1)) {
                func_8017DBA0(i)->act.unk34.y = -5000.0f;
            }
        }
        if (func_80128D34() != 0) {
            func_8017DBA0(4)->act.unk34.y = -5000.0f;
        }
    }
    D_801E7530[0].unk0C = 300;
    D_801E7530[0].unk54 &= ~3;
    func_8014E760();
    D_802AAFDC = 0;
    func_8014A460(&D_8028F5A0, "health01.bmp", 0x28, 0xD2, 1, 0);
    func_8014A460(&D_8028F618, "health02.bmp", 0x28, 0xD2, 1, 0);
    D_801EF484 = (D_801E7530[0].unk01 == 0x18 || D_801E7530[0].unk01 == 8 || D_801E7530[0].unk01 == 0x1D ||
                  D_801E7530[0].unk01 == 9 || D_801E7530[0].unk01 == 0x2A);
    if (D_801E7530[0].unk01 == 0x28 || D_801E7530[0].unk01 == 0xD || D_801E7530[0].unk01 == 0x12 ||
        D_801E7530[0].unk01 == 0x17 || D_801E7530[0].unk01 == 0x1C) {
        func_8014A460(&D_8028DA40[0], "hitbar2.bmp", 0x78, 0x20, 1, 1);
        func_8014A460(&D_8028DA40[1], "hitbar2.bmp", 0x78, 0x20, 1, 1);
        func_8014A460(&D_8028DA40[2], "hitbar2.bmp", 0x78, 0x20, 1, 1);
        func_8014A460(&D_8028DA40[3], "hitbar2.bmp", 0x78, 0x20, 1, 1);
        func_8014A460(&D_8028DA40[4], "hitbar2.bmp", 0x78, 0x20, 1, 1);
        switch (D_801E7530[0].unk01) {
        case 0xD:
            D_8028DA40[4].unk20 = D_8028DA40[3].unk20 = D_8028DA40[2].unk20 = 0x56;
            D_8028DA40[4].unk21 = D_8028DA40[3].unk21 = D_8028DA40[2].unk21 = 0xA7;
            D_8028DA40[4].unk22 = D_8028DA40[3].unk22 = D_8028DA40[2].unk22 = 0xDD;
            D_8028DA40[1].unk20 = 0xE3;
            D_8028DA40[1].unk21 = 0x2B;
            D_8028DA40[1].unk22 = 0x2B;
            D_8028DA40[0].unk20 = 0xFF;
            D_8028DA40[0].unk21 = 0x6F;
            D_8028DA40[0].unk22 = 0;
            break;
        case 0x17:
            D_8028DA40[0].unk20 = D_8028DA40[1].unk20 = D_8028DA40[2].unk20 = 0xCC;
            D_8028DA40[0].unk21 = D_8028DA40[1].unk21 = D_8028DA40[2].unk21 = 0x60;
            D_8028DA40[0].unk22 = D_8028DA40[1].unk22 = D_8028DA40[2].unk22 = 0;
            break;
        case 0x1C:
            D_8028DA40[0].unk20 = D_8028DA40[1].unk20 = D_8028DA40[2].unk20 = 0;
            D_8028DA40[0].unk21 = D_8028DA40[1].unk21 = D_8028DA40[2].unk21 = 0x60;
            D_8028DA40[0].unk22 = D_8028DA40[1].unk22 = D_8028DA40[2].unk22 = 0xC8;
            break;
        case 0x28:
            D_8028DA40[0].unk20 = 0x98;
            D_8028DA40[0].unk21 = 0;
            D_8028DA40[0].unk22 = 0xA4;
            D_8028DA40[1].unk20 = 0xFF;
            D_8028DA40[1].unk21 = 0x8B;
            D_8028DA40[1].unk22 = 7;
            D_8028DA40[2].unk20 = 0xFF;
            D_8028DA40[2].unk21 = 0x8B;
            D_8028DA40[2].unk22 = 7;
            break;
        case 0x12:
            D_8028DA40[0].unk20 = 0xFF;
            D_8028DA40[0].unk21 = 0;
            D_8028DA40[0].unk22 = 0;
            D_8028DA40[1].unk20 = 0;
            D_8028DA40[1].unk21 = 0xFF;
            D_8028DA40[1].unk22 = 0;
            D_8028DA40[2].unk20 = 0;
            D_8028DA40[2].unk21 = 0;
            D_8028DA40[2].unk22 = 0xFF;
            break;
        }
    } else {
        for (i = 0; i < 4; i++) {
            func_8014A460(&D_8028F3D0[i], "testube.bmp", (i % 2) * 0x104 + 0x22, (i / 2) * 0x50 + 0x50, 1, 1);
            D_8028F3D0[i].unk23 = 0xB4;
        }
    }
    func_8014A460(&D_8028F708, "numlives01.bmp", 0x10E, 0xD2, 1, 0);
    func_8014A460(&D_80289320, "acard0001.bmp", 0x23, 0x1B, 5, 0);
    D_80289320.unk70 = D_801F1BE4;
    for (i = 0; i < 9; i++) {
        D_80284DC0[i].unk04 = 0x400;
        D_80284DC0[i].unk0C = 0xFF;
    }
    D_80284DC0[1].unk14 = func_801469E4(0xB4, 0x12, 0xFF, 0xFF, 0xFF, D_80284DC0[1].unk08, 1.0f, 1.0f, 0, "", 0);
    D_80284DC0[3].unk14 = func_801469E4(0xDC, 0xC7, 0xFF, 0xFF, 0xFF, D_80284DC0[3].unk08, 1.0f, 1.0f, 0, "", 0);
    D_80284DC0[0].unk14 = func_801469E4(0x36, 0x12, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 0, "", 0);
    D_80290188[4] = 0;
    if (D_801E7530[0].unk00 != 0xD) {
        if (D_801E7530[0].unk01 < 0x2E) {
            D_801E7530[0].unk00 = 4;
            D_801EC7E0 = 0x2D;
            D_801EC7DE = 0x2D;
        } else {
            D_801E7530[0].unk00 = 5;
            D_801EC7E0 = 0x23;
            D_801EC7DE = 0x23;
        }
    }
    if (D_801E7530[0].unk01 == 0x19 || D_801E7530[0].unk01 == 0x1C) {
        func_801BB554(3, 0x40, 1, 0xDC, 0x96, 0x50, 0, -8, 0x64, -1);
    }
    if (D_801E7530[0].unk01 == 0x1E || D_801E7530[0].unk01 == 0x20) {
        func_801BB554(2, 0x40, 5, 0x78, 0x50, 0x3C, -8, -0x1E, 7, -1);
        func_80178A58(0xF6, 0x46, 0x80);
    }
    D_801EAA44[D_801EAB24].unk14 |= 1 << D_801E6910[level].unk2C;
    func_8014D548();
}

/* Builds the two fade actors. The store-order oracle does NOT apply to the
 * runs of stores here: they are (mem (const (plus (symbol_ref D_8028D7E8)
 * N))) at distinct N, so memrefs_conflict_p proves them disjoint and sched1
 * reorders them freely. Writing the statements in the natural order -- scale,
 * then the three rotation components -- gives the ROM's emitted order AND its
 * literal pool order at once; assuming the oracle and reordering to match the
 * stores got the stores right and the pool wrong, 159/162.
 *
 * unk78 has to be an aggregate member rather than three separate scalars:
 * the force_reg that the D_80297918 note above describes is what makes
 * unk78.x come out as `swc1 $f2,0x78($s0)` while the members around it stay
 * symbolic. (It was `f32 unk78[3]` when this was written; as the Vec3f the
 * shared Actor has now, the function is byte-identical.) */
void func_80120A90(void) {
    s16 i;

    D_80297918[0].unk1C = D_801E7480;
    D_80297918[0].unk0C = D_80297918[0].unk0E = 8;
    D_80297918[0].unk10 = 3;
    D_80297918[0].unk12 = 3;
    D_80297918[0].unk1A = 2;
    D_80297918[0].unk18 = 0;

    func_80142928(&D_8028D7E8, "fadeplane.ndo", 0.0f, 0.0f, 400.0f, 0);
    D_8028D7E8.unkBC.x = 1.0f;
    D_8028D7E8.unkBC.y = 1.0f;
    D_8028D7E8.unkBC.z = 1.0f;
    D_8028D7E8.unk78.x = -1.57f;
    D_8028D7E8.unk78.y = 0.0f;
    D_8028D7E8.unk78.z = 1.57f;
    D_8028D7E8.unkC8->unk0C->unk32 |= 2;
    D_8028D7E8.unk26 = 0x80;
    D_8028D7E8.unkC8->unk0C->unk14->unk20[0] = D_80297918;
    func_8015C350(&D_8028D7E8.unk9C, &D_8028D7E8.unk78.x);

    func_80142928(&D_8028D8D8, "fadestar.ndo", 0.0f, 0.0f, 400.0f, 0);
    D_8028D8D8.unk78.x = 1.57f;
    D_8028D8D8.unk78.y = 0.0f;
    D_8028D8D8.unk78.z = 0.0f;
    D_8028D8D8.unkBC.x = 0.2f;
    D_8028D8D8.unkBC.y = 0.2f;
    D_8028D8D8.unkBC.z = 0.2f;
    D_8028D8D8.unk34.x = 0.0f;
    D_8028D8D8.unk34.y = 0.0f;
    D_8028D8D8.unk34.z = 13.0f;
    D_8028D8D8.unkC8->unk0C->unk32 |= 2;
    D_8028D8D8.unk26 = 0x80;
    for (i = 0; i < D_8028D8D8.unkC8->unk0C->unk14->unk00; i++) {
        D_8028D8D8.unkC8->unk0C->unk14->unk20[i] = D_80297918;
    }
    func_8015C350(&D_8028D8D8.unk9C, &D_8028D8D8.unk78.x);
}


/* The end-of-level screen's sliding lines (func_80120D18): seven records,
 * each a position that eases to a target x from one side (unk1C: 0 from the
 * left, 1 from the right) after a delay, overshoots and settles; unk14 is the
 * sprite it carries, if any, and the lines without one turn a pair of the
 * title-box actors instead. D_801E75B8 holds the six target x. The three
 * sprites and the trophy's (D_801F9548) are separate ObjB globals 0x78 apart
 * (an ObjB is 0x74); D_801F1CE4 is 0x10-byte records stored by address
 * (+0, +0x10, +0x20). D_801F7F7C is the screen's hold-off timer (-1 until
 * the score has counted down), D_801F7F80 what func_8012801C returned, and
 * D_801F7F84 the level's best time before this run. */
typedef struct Slide {
    /* 0x00 */ f32   unk00;
    /* 0x04 */ f32   unk04;
    /* 0x08 */ f32   unk08;
    /* 0x0C */ s32   unk0C;
    /* 0x10 */ f32   unk10;
    /* 0x14 */ ObjB *unk14;
    /* 0x18 */ s16   unk18;
    /* 0x1A */ s16   unk1A;
    /* 0x1C */ s32   unk1C;
} Slide; /* 0x20 */

extern Slide  D_801F90D0[7];
extern ObjB   D_801F9280;
extern ObjB   D_801F94D0;
extern ObjB   D_801F9548;
extern u8     D_801F1CE4[][0x10];
extern s16    D_801E75B8[6];
extern u8     D_801E75C4;
extern s16    D_801F7F7C;
extern s32    D_801F7F80;
extern s32    D_801F7F84;
extern Actor *D_80269F40[];
void func_8014A50C(ObjB *o, char *name, s32 x, s32 y, s32 depth, s32 arg5);
void func_8018E260(s32 arg0);
void func_8010EEF8(char *name, f32 x, f32 y, f32 z, f32 rx, f32 ry, f32 rz, f32 sx, f32 sy, f32 sz, s32 alpha);
void func_8014AA20(ObjC *node);
s32  func_8012801C(void);

/* The end-of-level screen. The first tick does the level-end bookkeeping
 * (func_8012801C), loads the backdrop, the three sprites and four pairs of
 * title boxes, and sets the seven Slide records; then, every tick: the lines
 * slide in, the boxes turn with them, the trophy fades and shrinks in, the
 * bonus counts down into the score two frames at a time, the four numbers
 * are printed, stars are thrown while a new best time stands, and a press
 * (or the hold-off) starts the fade to the next level.
 *
 * What the ROM decided:
 *  - the slide loop walks one pointer ($v1, 0x00..0x1C off it) which is a
 *    REDUCED giv of `s = &D_801F90D0[i]`, not a pointer of its own: with
 *    `i++, s++` loop.c splits the accesses over two address givs
 *    (1145/1197). Whether loop.c hoists the array's address, and with it
 *    reduces `s` at all, turned on the loop's LENGTH (the .loop dump): at
 *    124 insns the move is "not desirable" and `s` is recomputed with
 *    sll/addu each pass; at 121 it is moved, first in the list. The three
 *    insns were the next point.
 *  - the boxes' angle is `a->y = b->y = d = MIN(MAX(-1.64, d), 1.5)` in one
 *    chain: both actor pointers are loaded ahead of the tests (0x80121634)
 *    and the result is stored once to each behind the join. With the
 *    conditional as the chain's value it is stored in every arm and read
 *    back (1188); computed into a variable first, the pointers load behind
 *    the join (1154).
 *  - `s = &D_801F90D0[6];` behind the loops: the trophy's record is reached
 *    through the pointer with its value known, so every access is absolute
 *    and none shares a register (lw D_801F91A4 three times, lh/sh
 *    D_801F91A8). Written D_801F90D0[6].unk18 the two accesses share an
 *    address register (1193).
 *  - `s->unk18--; if (s->unk18 == 0)` as two statements: the test re-reads
 *    the member, which is what lets jump threading skip the `if (s->unk18
 *    == 0)` behind it; with `--s->unk18 == 0` that test is compiled (three
 *    words long).
 *  - of the sixty-odd record stores of the set-up the ROM's order is the
 *    source's record by record, field by field, except that record 6's
 *    delay is written ahead of its sprite (0x801213AC).
 *  - `t` is a float local holding `(s32)(... * 20.0f)`, as in
 *    func_80121FF4 (1188 inline).
 *  - 2.0f for the last pair of boxes is a stack argument built in a GPR
 *    (lui $s4,0x4000): cc1's doing, the source is 2.0f.
 * Byte-identical: `b` as s32; `r = g = ...` as two statements.
 *
 * func_80147000: two calls, integer constants. */
void func_80120D18(void) {
    ObjC *bg;
    Slide *s;
    s32 i;
    s32 j;
    u8 r;
    u8 g;
    u8 b;
    f32 t;
    f32 d;

    if (D_801E7530[0].unk54 & 1) {
        return;
    }
    func_8012643C();
    if (D_801E746C == 0) {
        D_801F7F84 = D_801E6790[D_801E6910[D_801E7530[0].unk02].unk2C].score;
        D_801F7F80 = func_8012801C();
        D_801EFC92 = 2;
        D_801F7F7C = -1;
        D_801E7530[0].unk0C = 300;
        D_801ED400.r = 0;
        D_801ED400.b = 0;
        D_801ED400.g = 0;
        D_801ED400.enable = 0;
        D_801EC7DA = 1000;
        D_802978E8.unk00.x = 5000.0f;
        if (D_801E7530[0].unk03 < 4) {
            func_8014F510(1);
        } else {
            func_8014F510(0xE);
        }
        func_80150EA4(0x46);
        func_8014D548();
        bg = func_8013FCDC(0x70, 1, "Backdrop");
        func_8014AA20(bg);
        func_8014FCF8(&bg->unk48, func_80139CA0(D_801E7390[D_801E7530[0].unk03].unk08), 1);
        bg->unk6C = bg->unk6D = bg->unk6E = bg->unk6F = 0xFF;
        bg->unk58 = 0x400;
        bg->unk5A = 0x400;
        func_801B6370();
        func_8014A50C(&D_801F92F8, "eolcl01.bmp", D_801E75B8[0] - 210, 0x3C, 2, 1);
        func_8014A50C(&D_801F9280, "trop0001.bmp", D_801E75B8[2] + 210, 0x6E, 2, 1);
        func_8014A50C(&D_801F94D0, "eolgb01.bmp", D_801E75B8[4] - 210, 0xA0, 2, 1);
        D_801F94D0.unk70 = D_801F1CE4[0];
        D_801F92F8.unk70 = D_801F1CE4[1];
        D_801F9280.unk70 = D_801F1CE4[2];
        for (i = 0; i < 7; i++) {
            D_801F90D0[i].unk08 = 0.0f;
            D_801F90D0[i].unk0C = 0;
            D_801F90D0[i].unk1A = 1;
        }
        func_8010EEF8("titleboxb.ndo", -110.0f, 150.0f, 500.0f, 0.0f, 1.5f, 0.0f, 1.4f, 1.4f, 1.4f, 0xFF);
        func_8010EEF8("titleboxbf.ndo", -110.0f, 150.0f, 500.0f, 0.0f, 1.5f, 0.0f, 1.4f, 1.4f, 1.4f, 0x80);
        func_8010EEF8("titleboxb.ndo", 100.0f, 20.0f, 500.0f, 0.0f, -1.64f, 0.0f, 1.4f, 1.4f, 1.4f, 0xFF);
        func_8010EEF8("titleboxbf.ndo", 100.0f, 20.0f, 500.0f, 0.0f, -1.64f, 0.0f, 1.4f, 1.4f, 1.4f, 0x80);
        func_8010EEF8("titleboxb.ndo", -120.0f, -60.0f, 500.0f, 0.0f, 1.5f, 0.0f, 1.4f, 1.4f, 1.4f, 0xFF);
        func_8010EEF8("titleboxbf.ndo", -120.0f, -60.0f, 500.0f, 0.0f, 1.5f, 0.0f, 1.4f, 1.4f, 1.4f, 0x80);
        func_8010EEF8("titleboxb.ndo", 0.0f, -160.0f, 500.0f, 0.0f, 0.0f, 0.0f, 2.0f, 1.4f, 1.4f, 0xFF);
        func_8010EEF8("titleboxbf.ndo", 0.0f, -160.0f, 500.0f, 0.0f, 0.0f, 0.0f, 2.0f, 1.4f, 1.4f, 0x80);
        D_801F90D0[0].unk00 = D_801E75B8[0] - 200;
        D_801F90D0[0].unk04 = 52.0f;
        D_801F90D0[0].unk10 = D_801E75B8[0];
        D_801F90D0[0].unk14 = &D_801F92F8;
        D_801F90D0[0].unk18 = 1;
        D_801F90D0[0].unk1C = 0;
        D_801F90D0[1].unk00 = D_801E75B8[1] + 200;
        D_801F90D0[1].unk04 = 52.0f;
        D_801F90D0[1].unk10 = D_801E75B8[1];
        D_801F90D0[1].unk14 = NULL;
        D_801F90D0[1].unk18 = 1;
        D_801F90D0[1].unk1C = 1;
        D_801F90D0[2].unk00 = D_801E75B8[2] + 200;
        D_801F90D0[2].unk04 = 110.0f;
        D_801F90D0[2].unk10 = D_801E75B8[2];
        D_801F90D0[2].unk14 = &D_801F9280;
        D_801F90D0[2].unk18 = 15;
        D_801F90D0[2].unk1C = 1;
        D_801F90D0[3].unk00 = D_801E75B8[3] - 200;
        D_801F90D0[3].unk04 = 118.0f;
        D_801F90D0[3].unk10 = D_801E75B8[3];
        D_801F90D0[3].unk14 = NULL;
        D_801F90D0[3].unk18 = 15;
        D_801F90D0[3].unk1C = 0;
        D_801F90D0[4].unk00 = D_801E75B8[4] - 200;
        D_801F90D0[4].unk04 = 165.0f;
        D_801F90D0[4].unk10 = D_801E75B8[4];
        D_801F90D0[4].unk14 = &D_801F94D0;
        D_801F90D0[4].unk18 = 30;
        D_801F90D0[4].unk1C = 0;
        D_801F90D0[5].unk00 = D_801E75B8[5] + 200;
        D_801F90D0[5].unk04 = 158.0f;
        D_801F90D0[5].unk10 = D_801E75B8[5];
        D_801F90D0[5].unk14 = NULL;
        D_801F90D0[5].unk18 = 30;
        D_801F90D0[5].unk1C = 1;
        D_801F90D0[6].unk00 = 160.0f;
        D_801F90D0[6].unk04 = 210.0f;
        D_801F90D0[6].unk18 = 60;
        D_801F90D0[6].unk14 = &D_801F9548;
        D_801F9548.unk18 = 0x2000;
        D_801F9548.unk1C = 0x2000;
        D_801F9548.unk23 = 0;
        func_8014E760();
        func_80177A14(0x3B);
        D_801E7530[0].unk54 &= ~1;
        func_80155AE4("eolscn");
    }
    if (D_801F7F7C > 0) {
        D_801F7F7C--;
    }
    func_8014ED2C();
    for (i = 0; i < 6; i++) {
        s = &D_801F90D0[i];
        if (s->unk1A != 0) {
            if (s->unk18 != 0) {
                s->unk18--;
            } else {
                if (s->unk1C == 0) {
                    if (s->unk08 < 20.0f) {
                        s->unk08 += 0.6;
                    }
                    s->unk00 += s->unk08;
                    if (s->unk00 > s->unk10) {
                        if (s->unk08 < 5.0f) {
                            s->unk1A = 0;
                            s->unk00 = s->unk10;
                        }
                        s->unk00 = s->unk10;
                        s->unk08 = -s->unk08 * 0.3;
                    }
                } else {
                    if (s->unk08 > -20.0f) {
                        s->unk08 -= 0.6;
                    }
                    s->unk00 += s->unk08;
                    if (s->unk00 < s->unk10) {
                        if (s->unk08 > -5.0f) {
                            s->unk1A = 0;
                            s->unk00 = s->unk10;
                        }
                        s->unk00 = s->unk10;
                        s->unk08 = -s->unk08 * 0.3;
                    }
                }
                if (s->unk14 != NULL) {
                    s->unk14->unk0C = s->unk00;
                    s->unk14->unk10 = s->unk04;
                } else {
                    d = (s->unk00 - s->unk10) / 100.0f;
                    D_80269F40[i]->unk78.y = D_80269F40[i - 1]->unk78.y = d = MIN(MAX(-1.64, d), 1.5);
                }
            }
        }
    }
    for (i = 0; i < 8; i++) {
        if (D_80269F40[i]->unk78.y <= -1.63 || D_80269F40[i]->unk78.y >= 1.49) {
            D_80269F40[i]->unk26 = 0;
        } else {
            D_80269F40[i]->unk26 = 0xFF - (i % 2) * 0x7F;
        }
        D_80269F40[i]->unk78.z = func_80149724(15.0f, D_801E746C, (i / 2) * 60) / 9.0f;
    }
    for (j = 0; j < D_801EC860; j++) {
        func_8015C350(&D_80269F40[j]->unk9C, &D_80269F40[j]->unk78.x);
    }
    s = &D_801F90D0[6];
    D_80269F40[6]->unkBC.x = D_80269F40[7]->unkBC.x = (f32)(MIN(s->unk14->unk23 * 2, 0xFF) * 2) / 255.0;
    D_80269F40[6]->unkBC.y = D_80269F40[7]->unkBC.y = (f32)(MIN(s->unk14->unk23 * 2, 0xFF) * 1.4) / 255.0;
    D_80269F40[6]->unkBC.z = D_80269F40[7]->unkBC.z = (f32)(MIN(s->unk14->unk23 * 2, 0xFF) * 1.4) / 255.0;
    if (s->unk18 != 0) {
        s->unk18--;
        if (s->unk18 == 0) {
            D_801F9548.unk23 = 5;
        }
    }
    if (s->unk18 == 0) {
        D_801F9548.unk18 -= (D_801F9548.unk18 - 0x400) / 3;
        D_801F9548.unk1C -= (D_801F9548.unk1C - 0x400) / 3;
        if (D_801F9548.unk23 < 0xFF) {
            D_801F9548.unk23 += 10;
        }
    }
    if (D_801E746C > 150) {
        if (D_80290188[1] != 0) {
            if (D_801E746C & 1) {
                D_80290188[1]--;
                func_801793DC(0x8C, 100, 0x80, 0x80);
                func_8018E260(10);
            }
        }
        if (D_80290188[1] == 0 && D_801F7F7C == -1) {
            D_801F7F7C = 60;
        }
    }
    if (D_801E746C > 0) {
        if (D_801E7530[0].unk54 & 2) {
            sprintf(D_802846F8, "%d:%02d", (s16)((s16)D_801F94CC / 60), (s16)((s16)D_801F94CC % 60));
        } else {
            sprintf(D_802846F8, "---");
        }
        func_801469E4((s16)D_801F90D0[1].unk00, (s16)D_801F90D0[1].unk04, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 1,
                      D_802846F8, 1);
        sprintf(D_802846F8, "%d:%02d", (s16)(D_801E6790[D_801E6910[D_801E7530[0].unk02].unk2C].score / 60),
                (s16)(D_801E6790[D_801E6910[D_801E7530[0].unk02].unk2C].score % 60));
        func_801469E4((s16)D_801F90D0[3].unk00, (s16)D_801F90D0[3].unk04, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 1,
                      D_802846F8, 1);
        if (D_801F7F80 != 0) {
            b = 0x80;
            r = g = func_80149724(4.0f, D_801E746C, 0) * 64.0f + 127.0f + 64.0f;
        } else {
            b = 0xFF;
            g = 0xFF;
            r = 0xFF;
        }
        sprintf(D_802846F8, "%4d/%d", D_80290188[1], D_80299394[0]);
        func_801469E4((s16)D_801F90D0[5].unk00, (s16)D_801F90D0[5].unk04, r, g, b, 0xFF, 1.0f, 1.0f, 1, D_802846F8, 1);
        sprintf(D_802846F8, "%6d", D_80290188[0]);
        func_801469E4((s16)D_801F90D0[6].unk00, (s16)D_801F90D0[6].unk04, 0xFF, 0xFF, 0xFF, D_801F9548.unk23, 1.0f,
                      1.0f, 1, D_802846F8, 1);
    }
    if (D_801F7F84 >= (s32)D_801F94CC && (D_801E7530[0].unk54 & 2) && (D_801E746C & 1)) {
        t = (s32)(func_80149724(15.0f, D_801E746C, 0) * 20.0f);
        func_8014E8B4(D_801F90D0[1].unk00 + t, D_801F90D0[1].unk04 + func_80147000(11) - 5.0f, func_80147000(3) + 3, 6);
    }
    D_801E746C++;
    if ((D_801E75C4 == 0 && D_801FAA90[D_80202218].unk036[0] != 0) || D_801F7F7C == 0) {
        D_801F7F7C = -1;
        D_801E75C4 = 200;
        func_8014D4D0();
        D_801EC7D2 = 1;
    }
    if (func_8014D5E0() != 0) {
        D_801E75C4 = 0;
        D_801EFC92 = 3;
        func_8014AAB8(&D_801F94D0);
        func_8014AAB8(&D_801F92F8);
        func_8014AAB8(&D_801F9280);
        D_801E746C = 0;
        func_8010F94C();
        func_8011CAF8();
        func_8018E260(D_80290188[1] * 10);
        func_8011FF40(D_801E7530[0].unk01);
    }
}

void func_80121FCC(void) {
    func_8011FF40(D_801E7530[0].unk01);
}


/* The foreground actors and the backdrop node, as src/code_8010E0D0.c
 * declares them (func_8010EEF8 there appends to D_80269F40 and counts in
 * D_801EC860). D_801F9370 is three 0x74-byte sprites: the ROM hands
 * base + i * 0x74 to func_8014AAB8 (0x80128C88..0x80128CA4). */
extern ObjC  *D_801F6098;
extern ObjB   D_801F9370[];
/* The language screen's own state: its tick counter (1000 once a choice is
 * made), the stick's repeat delay, and the period and divisor of the selected
 * flag's swing. Each is reached only by func_8012860C, fully symbolically. */
extern s32    D_801E7678;
extern u8     D_801E7674;
extern f32    D_801E766C;
extern f32    D_801E7670;
/* u8 in src/code_80133E60.c, which owns it. */
extern u8     D_801EC749;
void func_8012BEE0(void);

/* What func_80121FF4 (the end-of-world screen) keeps: its tick counter and
 * hold-off timer; two (position, speed, bounce count) triples for the
 * headings and the trophy and a hundred of the same for the letters, each as
 * the ROM addresses them (fully symbolic, or three walking pointers); the
 * world's name one character to a two-byte string; the three sine
 * parameters of the letters' wave; and the text tables by language.
 * Node is src/code_80188F90.c's
 * 0x58-byte light node. */
typedef struct Node {
    /* 0x00 */ struct Node *next;
    /* 0x04 */ u8 pad04[0x54];
} Node; /* 0x58 */

extern s32    D_801E7474;
extern s16    D_801E75F4;
extern f32    D_801E75F8;
extern f32    D_801E75FC;
extern s16    D_801E7600;
extern f32    D_801E7604;
extern f32    D_801E7608;
extern s16    D_801E760C;
extern f32    D_801E75D0;
extern f32    D_801E75D4;
extern f32    D_801E75D8;
extern s32    D_801E75DC[];
extern s32    D_801E75E8[];
extern f32    D_801F7F88[100];
extern f32    D_801F8118[100];
extern s16    D_801F8310[100];
extern char   D_801F82A8[];
extern u8     D_801F830C;
extern ObjC  *D_801F83D8;
extern Node   D_801F91B0;
extern char  *D_801EAB9C[][3];
extern char  *D_801EAC2C[];
extern char  *D_801EAC38[];
extern char  *D_801EAC50[];
u32  strlen(const char *s);
void func_801890EC(Node *n, u8 r, u8 g, u8 b, u8 r2, u8 g2, u8 b2, f32 u, f32 v, f32 rate);
void func_80188FD8(Node *n);
void func_801891E4(Lights *t, u8 r, u8 g, u8 b);

/* The end-of-world screen. Tick 1 builds it (the level-end bookkeeping, the
 * world's name split into letters, the backdrop, the two title boxes and the
 * trophy); every tick the two headings slide in from the sides, the letters
 * drop in one after another on a sine wave and bounce (twice, half as high
 * each time), stars are thrown from tick 0x47 on, and a press or 500 ticks
 * starts the fade to the next level.
 *
 * What the ROM decided:
 *  - the width of the name goes into `k`, the copy loop's counter:
 *    `sra $a0,$v0,16` / `mtc1 $a0` at 0x801226A4, and `k` is in $a0 in that
 *    loop (0x80122144). In an expression, or in a local of its own (s16,
 *    s32, f32 were built), it is in $v0 (823/861).
 *  - `t` is a float local assigned `(s32)(... * 40.0f)`: the ROM converts
 *    back to float ahead of the two func_80147000 calls and adds the 160.0f
 *    behind them, in place ($f20, 0x801224D8 and 0x801224FC). Written inside
 *    the argument the whole sum is evaluated first (862 words, 853/861 LCS).
 *  - the texture bank is an if/else with the call in each arm: as
 *    `func_8014F510(c ? 1 : 0xE)` the two reads of unk04 on either side
 *    share an address register (821/861 LCS).
 *  - the name is copied with a read index and a write index stepping by two
 *    (`i` in $s1, zeroed in strlen's slot); `[i++]` twice becomes a walking
 *    pointer (860 words).
 *  - each bounce is `if (n < 2) { n++; v *= -0.5; } else { v *= 0.0f; }`
 *    with the gravity a double (1.3; 1.1 for the trophy).
 *  - `x` is unsigned: the conversion from double is the 2147483648.0 kind.
 *
 * AN UNUSED LOCAL THE FRAME REQUIRES: `sp30`. The frame is 0xB8. The code
 * touches 0x10..0x2B($sp) (outgoing arguments) and the saved registers from
 * 0x70($sp) up; 0x30..0x6F, 0x40 bytes, are never read or written. cc1
 * accounts for 0x38 of them by itself: seven pseudos end up without a
 * register and are given a slot each that reload then never uses (the -da
 * dumps show them: each is left behind by combine as a `(use)` at a label --
 * the three loop entry tests that become `blez`, the D_801EAC38 address
 * whose `la` stays behind its folded first use, and the three bounce
 * counters' sign extensions). Without a declaration the function is 859/861:
 * `addiu $sp,-0xB0`. An 8-byte aggregate makes it 0xB8 and every word match;
 * its type and what it was for the ROM cannot show. Built without it and
 * still 0xB0: the width in a local of each type, the unsigned result as
 * s16/u16/s32, the conditional-expression form of the bank, three places for
 * `i = 0`.
 *
 * func_80147000: two calls, integer constants. */
void func_80121FF4(void) {
    u8 sp30[8];
    s32 i;
    s32 j;
    s32 k;
    u32 x;
    f32 t;

    D_801E7474++;
    if (D_801E7474 == 1) {
        func_80155A44("eowscn");
        D_801E75F4 = 0;
        func_8012801C();
        D_801E7604 = 200.0f;
        D_801E7608 = -1.0f;
        D_801E760C = 0;
        for (i = 0; i < 100; i++) {
            D_801F7F88[i] = i * 10 + 200;
            D_801F8118[i] = -1.0f;
            D_801F8310[i] = 0;
        }
        i = 0;
        D_801F830C = strlen(D_801EAB9C[D_801E7530[0].unk04][D_801E7530[0].unk56]);
        for (k = 0; k < D_801F830C; k++) {
            D_801F82A8[i] = D_801EAB9C[D_801E7530[0].unk04][D_801E7530[0].unk56][k];
            D_801F82A8[i + 1] = 0;
            i += 2;
        }
        D_801ED400.r = 0;
        D_801ED400.b = 0;
        D_801ED400.g = 0;
        D_802978E8.unk00.x = 5000.0f;
        if (D_801E7530[0].unk04 < 4) {
            func_8014F510(1);
        } else {
            func_8014F510(0xE);
        }
        func_80150EA4(0x46);
        D_801F83D8 = func_8013FCDC(0x70, 1, "Backdrop");
        func_8014AA20(D_801F83D8);
        func_8014FCF8(&D_801F83D8->unk48, func_80139CA0(D_801E7390[D_801E7530[0].unk04].unk08), 1);
        D_801F83D8->unk6C = D_801F83D8->unk6D = D_801F83D8->unk6E = D_801F83D8->unk6F = 0xFF;
        D_801F83D8->unk58 = 0x400;
        D_801F83D8->unk5A = 0x400;
        func_8010EEF8("titleboxb.ndo", 1000.0f, -50.0f, 500.0f, 0.0f, 0.0f, 0.0f, 2.0f, 2.3f, 1.4f, 0xFF);
        func_8010EEF8("titleboxbf.ndo", 1000.0f, -50.0f, 500.0f, 0.0f, 0.0f, 0.0f, 2.0f, 2.3f, 1.4f, 0x80);
        func_8010EEF8("newwave.ndo", 0.0f, 87.0f, 500.0f, 0.0f, 0.0f, 0.0f, 1.4f, 1.4f, 1.4f, 0xFF);
        func_80142700(D_80269F40[2], 4);
        func_80133998(D_80269F40[2], 0, 1, 1, 0.8f);
        D_80269F40[2]->unkBC.x = 2.0f;
        D_80269F40[2]->unkBC.y = 1.5f;
        D_801EC7DA = 10000;
        func_801890EC(&D_801F91B0, 0xFF, 0x82, 0xFF, 0xFF, 0x82, 0xFF, 4.0f, 1.0f, 0.0f);
        D_801F91B0.next = NULL;
        func_80188FD8(&D_801F91B0);
        func_801891E4(&D_802991A0, 100, 0x50, 0x50);
        func_8012A738(0, 0, 0);
        func_8014E760();
        func_80177A14(0x3B);
        D_801EFC92 = 2;
        D_801E7530[0].unk54 &= ~1;
        func_8014D548();
        func_80155AE4("eowscn");
    }
    func_8012643C();
    if (D_801E7474 >= 0x47 && (D_801E7474 & 1)) {
        t = (s32)(func_80149724(5.0f, D_801E7474, 0) * 40.0f);
        func_8014E8B4(t + 160.0f, func_80147000(11) + 0x41, func_80147000(3) + 3, 6);
    }
    func_8014ED2C();
    if (D_801E7474 < 20) {
        D_801E75F8 = 200.0f;
        D_801E75FC = -1.0f;
        D_801E7600 = 0;
    }
    func_801469E4((s16)(D_801E75DC[D_801E7530[0].unk56] - D_801E75F8), 0x46, 0xFF, 0xFF, 0xFF, 0xFF, 0.8f, 0.8f, 1,
                  D_801EAC2C[D_801E7530[0].unk56], 1);
    func_801469E4((s16)(D_801E75E8[D_801E7530[0].unk56] + D_801E75F8), 0x46, 0xFF, 0xFF, 0xFF, 0xFF, 0.8f, 0.8f, 1,
                  D_801EAC50[D_801E7530[0].unk56], 1);
    k = func_80145928(D_801EAB9C[D_801E7530[0].unk04][D_801E7530[0].unk56], 1.0f, 1.0f);
    x = 160.0 - (f32)k / 2.0;
    for (i = 0; i < D_801F830C; i++) {
        func_801469E4(x, (s16)(D_801F7F88[i] + 130.0f + sinf(D_801E7474 / D_801E75D0 + i / D_801E75D4) * D_801E75D8),
                      0xFF, 0xFF, 0, 0xFF, 1.0f, 1.0f, 1, &D_801F82A8[i * 2], 0);
        x += func_80145928(&D_801F82A8[i * 2], 1.0f, 1.0f) - 3;
    }
    func_801469E4((s16)(160.0f - D_801F7F88[19]), 0xB4, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 1,
                  D_801EAC38[D_801E7530[0].unk56], 1);
    if (func_80128D34() != 0) {
        func_801469E4((s16)(D_801F7F88[15] + 160.0f), 0xD2, 0xFF, 0xFF, 0, 0xFF, 0.8f, 0.8f, 1,
                      D_801EAC38[D_801E7530[0].unk56 + 3], 1);
    } else {
        func_80145680(1);
        func_801469E4((s16)(D_801F7F88[15] + 160.0f), 0xD2, 0xFF, 0xFF, 0, 0xFF, 0.8f, 0.8f, 1,
                      D_801EAC38[D_801E7530[0].unk56 + 9], 1);
        func_80145680(0);
    }
    D_80269F40[2]->unk34.y = D_801E7604 * 1.7 + 87.0;
    D_80269F40[2]->unk78.x = D_801E7604 * 6.28 / 200.0;
    for (i = 0; i < 100; i++) {
        D_801F7F88[i] += D_801F8118[i];
        D_801F8118[i] -= 1.3;
        if (D_801F7F88[i] <= 0.0f) {
            D_801F7F88[i] = 0.0f;
            if (D_801F8310[i] < 2) {
                D_801F8310[i]++;
                D_801F8118[i] *= -0.5;
            } else {
                D_801F8118[i] *= 0.0f;
            }
        }
    }
    D_801E75F8 += D_801E75FC;
    D_801E75FC -= 1.3;
    D_801E7604 += D_801E7608;
    D_801E7608 -= 1.1;
    if (D_801E75F8 <= 0.0f) {
        D_801E75F8 = 0.0f;
        if (D_801E7600 < 2) {
            D_801E7600++;
            D_801E75FC *= -0.5;
        } else {
            D_801E75FC *= 0.0f;
        }
    }
    if (D_801E7604 <= 0.0f) {
        D_801E7604 = 0.0f;
        if (D_801E760C < 2) {
            D_801E760C++;
            D_801E7608 *= -0.5;
        } else {
            D_801E7608 *= 0.0f;
        }
    }
    for (j = 0; j < D_801EC860; j++) {
        func_8015C350(&D_80269F40[j]->unk9C, &D_80269F40[j]->unk78.x);
    }
    if (D_801E75F4 == 0 && D_801E7474 > 500) {
        D_801E75F4 = 200;
        func_8014D4D0();
        D_801EC7D2 = 1;
    }
    if (D_801E75F4 == 0 && func_801399EC(D_80202218) != 0) {
        D_801E75F4 = 200;
        func_8014D4D0();
        D_801EC7D2 = 1;
    }
    if (func_8014D5E0() != 0) {
        D_801EFC92 = 3;
        func_8010F94C();
        func_8011CAF8();
        func_8011FF40(D_801E7530[0].unk01);
        D_801E7474 = 0;
        D_801E75F4 = 0;
    }
}

/* Byte-for-byte the same body as func_80121FCC above; two distinct entry
 * points onto the same one-line call exist in the ROM. */
void func_80122D68(void) {
    func_8011FF40(D_801E7530[0].unk01);
}

/* The error screen: put it up on the first tick, then wait for a press.
 * D_801E7478 is the tick counter, D_801E760E a hold-off timer. */
void func_80122D90(void) {
    func_80145680(1);
    D_801E7478 = D_801E7478 + 1;
    if (D_801E7478 == 1) {
        func_80145E30();
        D_801ED400.r = D_801ED400.g = D_801ED400.b = 0;
        D_801E7530[0].unk0C = 300;
        func_801C0A2C(1, 1);
        while (func_801C0B00(1) != 0) {
        }
        func_8011CD50(1);
        func_8014D548();
        func_80155AE4("errorscn");
        func_801469E4(0xA0, 0x3C, 0xFF, 0xFF, 0x9B, 0xFF, 1.0f, 1.0f, 0,
                      D_801E7544, 1);
        func_801469E4(0xA0, 0x64, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 0,
                      "PRESS A TO CONTINUE", 1);
    }
    if (D_801E760E == 0) {
        if (D_801FAA90[D_80202218].unk036[0] != 0) {
            D_801E760E = 0xC8;
            func_8014D4D0();
        }
    }
    if (func_8014D5E0() != 0) {
        D_801E7530[0].unk00 = 1;
        D_801E7478 = 0;
        D_801ED400.r = D_801ED400.g = D_801ED400.b = 0;
        D_801E7530[0].unk0C = 300;
        func_801C0A2C(1, 1);
        while (func_801C0B00(1) != 0) {
        }
        func_8011CD50(1);
        D_801E760E = 0;
    }
    func_80145680(0);
}

/* Two fades approaching their targets: the first geometrically, the second by
 * a fixed step per direction. Four spellings are forced, each with the
 * alternative measured:
 *
 * `(f32)(target - cur)` needs the explicit cast. Without it the frame is
 * vars=16 instead of 24 and the two `addiu $sp` words are wrong (65/67). The
 * cast is invisible in the instruction stream -- cvt.s.w happens either way
 * -- but RTL expansion allocates one more discarded 8-byte stack temp.
 *
 * `(cur >= 0) ? cur : 0` likewise costs one more temp than
 * `(cur < 0) ? 0 : cur`, same nor/sra/and.
 *
 * `(x - k < 0) ? 0 : (x - k)` keeps a generic COND_EXPR -- two subus, the
 * move copy, bltz/j/move 0 -- while `(x - k >= 0) ? (x - k) : 0` folds to
 * MAX_EXPR and comes out branchless. Symmetrically the second arm needs
 * `(x + k >= t) ? t : (x + k)`; the inverted spelling folds to MIN_EXPR and
 * emits the short bnel/move form.
 *
 * The snap test is `< 10`, not `>= 10`: the ROM's `bnel` runs its annulled
 * `sh $zero` when taken, i.e. when `slti 0xA` is true. And `if (v > 255)` is
 * a statement (slti 0x100 + beql), not a ternary. */
void func_80122F9C(void) {
    s32 v;

    if (D_801E7530[0].unk0C != D_801E7530[0].unk0E) {
        D_801E7530[0].unk0C = D_801E7530[0].unk0C + (f32)(D_801E7530[0].unk0E - D_801E7530[0].unk0C) / 6.0f;
        if (D_801E7530[0].unk0E == 0) {
            if (D_801E7530[0].unk0C < 10) {
                D_801E7530[0].unk0C = 0;
            }
        }
    }

    if (D_801E7530[0].unk5C != D_801E7530[0].unk5E) {
        if (D_801E7530[0].unk5C > D_801E7530[0].unk5E) {
            D_801E7530[0].unk5C = (D_801E7530[0].unk5C - D_801E7614 < 0) ? 0 : (D_801E7530[0].unk5C - D_801E7614);
        } else {
            D_801E7530[0].unk5C = (D_801E7530[0].unk5C + D_801E7610 >= D_801E7530[0].unk5E) ? D_801E7530[0].unk5E : (D_801E7530[0].unk5C + D_801E7610);
        }
    }

    v = (D_801E7530[0].unk0C >= 0) ? D_801E7530[0].unk0C : 0;
    if (v > 255) {
        v = 255;
    }
    D_8028D7E8.unk26 = v;
}

/* The end-of-run summary screen. Its tick counter runs to 2 and that is when
 * the level-end handlers run; from 21 the fade-in begins (the d/4 ramp,
 * clamped to [-50,50] and to a floor of 1.0f), the banner row is drawn once,
 * and at 26 the slot boxes are laid out 32px apart from func_80147000's
 * origin. The "%s %d" row is assembled into a stack buffer with sprintf and
 * drawn twice, left and right, both scaled 0.9f except in mode 0. */
void func_801230A8(void) {
    char buf[64];
    s32 i;
    s32 n;
    s32 mask;
    s16 *mode;
    f32 d;
    f32 scale;

    n = 0;
    if (++D_801E7468 == 2) {
        D_801F83E0 = 320.0f;
        func_801335A8(0);
        func_8012A77C(D_80290188[0]);
    }
    if ((D_801E7468 >= 20 && D_801E7618 == 0 && D_801FAA90[D_80202218].unk036[0] != 0) ||
        D_801E7468 == 200) {
        D_801E7618 = 200;
        func_8014D4D0();
    }
    func_8014ED2C();
    if (D_801E7468 >= 21) {
        if (D_801E7468 >= 41) {
            d = -D_801F83E0 / 4.0f;
            D_801F83E0 = D_801F83E0 + MIN(MAX(-50.0f, d), 50.0f);
        }
        if (D_801F83E0 < 1.0f) {
            D_801F83E0 = 1.0f;
        }
        if (D_801E7468 == 21) {
            func_8014D61C(0xFF, 0xFF, 0, 0xFF, -30);
        }
        if (D_801E7468 == 26) {
            for (i = 0; i < 10; i++) {
                func_8014E8B4(8 + i * 32 + func_80147000(8), 30, 4, 6);
            }
        }
        func_801469E4(160, 30, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 1,
                      D_801EAB78[D_801E7530[0].unk56], 1);
    }
    for (i = 0; i < 6; i++) {
        mask = 1 << (i * 5 + 4);
        if ((D_801EAA44[D_801EAB24].unk04 & mask) == 0) {
            n++;
        }
    }
    if (n != 0) {
        mode = &D_801E7530[0].unk56;
        sprintf(buf, "%s %d", D_801EAB84[*mode], n);
        scale = 0.9f;
        if (*mode == 0) {
            scale = 1.0f;
        }
        func_801469E4((s16)(D_801F83E0 + 160.0f), 85, 0xFF, 0xFF, 0xFF, 0xFF,
                      scale, scale, 1, buf, 1);
        func_801469E4((s16)(160.0f - D_801F83E0), 120, 0xFF, 0xFF, 0xFF, 0xFF,
                      scale, scale, 1, D_801EAB84[*mode + 3], 1);
    }
    if (func_8014D5E0() != 0) {
        D_801E7618 = 0;
        D_801ED400.r = D_801ED400.g = D_801ED400.b = 0;
        D_801E7530[0].unk0C = 300;
        func_801C0A2C(1, 1);
        while (func_801C0B00(1) != 0) {
        }
        func_8011CD50(1);
        func_8011CAF8();
        D_801E747C = 0;
        func_80132648();
    }
}


extern s32 D_801E589C;
extern s32 D_801E58B8;
extern s16 D_801E76D4;
void func_8010D5FC(s32 fd);
s32  func_801A2944(f32 x, Actor *a);
void func_80179524(void);
void func_80125794(void);
void func_80128F74(void);
void func_80129AFC(void);
s32  func_80128D34(void);

/* The game's per-frame step while a level is being played (modes 4 and 5).
 *
 * Unless the pause menu is up, one of four countdowns runs: the delay in
 * front of a level change (D_801E7466), the walk into a level's exit
 * (D_801E7460: both characters are drawn to the exit object, the glove's
 * animation is watched for three frames of it, and the end of the animation,
 * the count or the A button makes the change), the warp (D_801E7620, with
 * its two sounds), or simply the level's clock, D_80290188[4]. Then the
 * three levels with a frame of their own (8 the hub, 0x2F the ending, 0x2E
 * the hub's cutscene). When the fade is over and a change is pending, the
 * level is timed, freed (func_8011CD50) and the switch on the reason,
 * D_801E7530[0].unk11, sets the next level and mode.
 *
 * What the ROM decided:
 *  - unk11 is an s8 (include/structs.h): `lb` at 0x80123588, 0x801237F4,
 *    0x80123B48 and 0x801244C8, and the switch sign-extends it from eight
 *    bits (0x80123A80). As a u8, 1116/1126 LCS.
 *  - which member's address is formed in a register tells the first
 *    statement of each case: cse1 anchors every D_801E7530 member address
 *    of an extended block on the first one it meets, cse2 turns the others
 *    back into constants and leaves the anchor a register if it is used
 *    twice. So cases 6..11, 12 and 13's tail open with `unk00 = ...` (all
 *    symbolic in the ROM; opened with `unk02 = unk01` it is 1073/1126,
 *    &unk02 in $a2 seven times), and cases 2, 3 and 14 open with a test of
 *    unk01 (&unk01 in $a1 / $s0 / $a1).
 *  - the next level's unk01 in cases 3 and 13 is an if/else with a store in
 *    each arm (one `sb` behind the join, `li $v0,7` in the branch's slot);
 *    as `unk01 = c ? 7 : slot.unk13` the address is formed ahead of the test
 *    and stored in both arms.
 *  - in cases 6..12 the position is copied BEFORE `D_801EFD00 = unk02`; the
 *    other way round cross-jumping merges all six cases (1010 words).
 *  - cases 6..11 are six written-out copies differing in one constant.
 *  - the switch's arms are in the order 22, 21, 16..19 (falling into) 20,
 *    24, 15, 14, 1, 2, 3, 4, 5, 12, 13, 6..11: the order of the blocks.
 *  - the level table's index in cases 16..20 is `unk11 - 16`, which cc1
 *    folds into the symbol (`lbu $3,D_801E7390-14($2)`, 0x80123B68); the
 *    period assembler's $at there is tools/fixup_asm.py's SYMBASE rule.
 *  - D_80290188[4] is incremented through its address (`la` + lw/sw
 *    0($v1), 0x80123934).
 *
 * func_80147000: one call, an integer constant. */
void func_80123514(void) {
    if (D_801E7530[0].unk00 < 4 || D_801E7530[0].unk00 > 5) {
        return;
    }
    if (D_801EC7D2 == 0) {
        if (D_801E7466 != 0) {
            if (--D_801E7466 == 0) {
                func_80128DF8(D_801E7530[0].unk11, 1, 1);
            }
        } else if (D_801E7460 != 0) {
            func_801493EC(&D_8029F978.unk34, &D_8029F978.unk34, 0.8f, &((Plat *)D_801E7530[0].unk58)->act.unk34, 0.2f);
            func_801493EC(&D_802902D8.unk34, &D_802902D8.unk34, 0.8f, &((Plat *)D_801E7530[0].unk58)->act.unk34, 0.2f);
            func_80160228(&D_802902D8, 1);
            if (D_802902D8.unkDC->unk02 == 3) {
                if (func_801A2944(1163.0f, &D_802902D8) != 0) {
                    D_802902D8.unkD4->unk04 = 0x29;
                    D_8029F978.unk58.y = 9.0f;
                }
                if (func_801A2944(1177.0f, &D_802902D8) != 0) {
                    func_80177A14(D_801E7530[0].unk03 * 4 + 0x20 + func_80147000(2));
                    func_80178134(0xA5, &D_802902D8.unk34, 100, 0x8C);
                    func_801B7764(&D_8029F978.unk34, 5, 0x13);
                    D_8029F978.unk26 = 0;
                    func_801B13CC();
                    D_8029F978.unk34.y = -8000.0f;
                    D_8029F978.unk28 &= ~1;
                }
                if (D_802902D8.unkDC->unk4C > 1275.0f) {
                    VSCALE(&D_802902D8.unkBC, 0.8);
                }
            }
            if (D_801EC7D2 == 0 && (D_802902D8.unkDC->unk04 == 4 || --D_801E7460 == 0 ||
                                    (D_801FB280[D_80202218].button & 0x8000))) {
                func_80128DF8(D_801E7530[0].unk11, 1, 1);
            }
        } else if (D_801E7620 != 0) {
            if (D_801E7530[0].unk58 != NULL) {
                func_801493EC(&D_8029F978.unk34, &D_8029F978.unk34, 0.8f, &((Plat *)D_801E7530[0].unk58)->act.unk34, 0.2f);
                D_8029F978.unk34.y = ((Plat *)D_801E7530[0].unk58)->act.unk34.y + 6.0f + D_8029F978.unk30;
                D_802902D8.unkD4->unk04 = 3;
            }
            if (--D_801E7620 == 40) {
                func_80178134(0x14E, &D_802902D8.unk34, 100, 0x9B);
            }
            if (D_801E7620 == 20) {
                func_80178134(0x14E, &D_802902D8.unk34, 100, 0xB4);
            }
            if (D_801E7620 == 0) {
                func_80128DF8(3, 0, 1);
            }
        } else if (D_802004E0 > D_801E76D4 * 20) {
            D_80290188[4]++;
        }
    }
    if (D_801E7530[0].unk01 == 8) {
        func_80125794();
    } else if (D_801E7530[0].unk01 == 0x2F) {
        func_80128F74();
        func_80179524();
    } else if (D_801E7530[0].unk01 == 0x2E) {
        func_80129AFC();
        func_80179524();
    }
    if (func_8014D5E0() != 0 && (D_801E7530[0].unk54 & 1)) {
        if (D_801EC7F0 == 1) {
            func_8010D5FC(D_801FAA18);
        }
        if (D_80000300 == 0) {
            D_801F94CC = (f32)D_80290188[4] / 16.666666666666668;
        } else {
            D_801F94CC = (f32)D_80290188[4] / 20.0f;
        }
        D_801ED400.r = D_801ED400.g = D_801ED400.b = 0;
        D_801E7530[0].unk0C = 300;
        func_801C0A2C(1, 1);
        while (func_801C0B00(1) != 0) {
        }
        func_8011CD50(1);
        switch (D_801E7530[0].unk11) {
        case 22:
            D_801E7530[0].unk02 = D_801E7530[0].unk01;
            D_801E7530[0].unk01 = 0x2F;
            D_801E7530[0].unk00 = 8;
            break;
        case 21:
            D_801E7530[0].unk02 = D_801E7530[0].unk01;
            D_801E7530[0].unk04 = D_801E7530[0].unk03;
            D_801E7530[0].unk01 = 9;
            D_801E7530[0].unk03 = 0;
            D_801E7530[0].unk00 = 8;
            break;
        case 16:
        case 17:
        case 18:
        case 19:
            D_801EFD00 = -1;
        case 20:
            D_801E7530[0].unk02 = D_801E7530[0].unk01;
            D_801E7530[0].unk01 = D_801E7390[D_801E7530[0].unk03].unk02[D_801E7530[0].unk11 - 16];
            D_801E7530[0].unk00 = 8;
            break;
        case 24:
            D_801E7530[0].unk00 = 8;
            break;
        case 15:
            D_801E747C = 0;
            D_802004E0 = 0;
            D_801E7530[0].unk00 = 1;
            break;
        case 14:
            if (D_801E7530[0].unk01 == 0x2E) {
                D_801E7530[0].unk00 = 8;
                D_801E7530[0].unk02 = D_801E7530[0].unk01;
                D_801E7530[0].unk01 = 0;
                D_801E7530[0].unk04 = D_801E7530[0].unk03;
                D_801E7530[0].unk03 = 0;
            }
            break;
        case 1:
            D_801EFD00 = -1;
            D_801E7530[0].unk00 = 7;
            D_801E7530[0].unk02 = D_801E7530[0].unk01;
            D_801E7530[0].unk01++;
            break;
        case 2:
            if (D_801E7530[0].unk01 == 0x26) {
                D_801EC7F0 = 2;
            }
            D_801EFD00 = -1;
            D_801E7530[0].unk00 = 8;
            D_801E7530[0].unk02 = D_801E7530[0].unk01;
            D_801E7530[0].unk01++;
            break;
        case 3:
            if (((D_801EAA44[D_801EAB24].unk04 >> D_801E6910[D_801E7530[0].unk01].unk2C) & 1) == 0) {
                D_801EAA44[D_801EAB24].unk12++;
            }
            D_801E7530[0].unk05[D_801E7530[0].unk03] = 1;
            D_801EFD00 = -1;
            D_801E7530[0].unk02 = D_801E7530[0].unk01;
            D_801E7530[0].unk04 = D_801E7530[0].unk03;
            if (func_80128D34() != 0) {
                D_801E7530[0].unk01 = 0x2A;
            } else {
                if (D_80297BEC & 0x1000000) {
                    D_801E7530[0].unk01 = 7;
                } else {
                    D_801E7530[0].unk01 = D_801EAA44[D_801EAB24].unk13;
                }
                D_801E7530[0].unk03 = 0;
            }
            D_801E7530[0].unk00 = 9;
            break;
        case 4:
            D_801EFD00 = -1;
            D_801E7530[0].unk00 = 7;
            D_801E7530[0].unk02 = D_801E7530[0].unk01;
            D_801E7530[0].unk01 = D_801E7390[D_801E7530[0].unk03].unk02[4];
            break;
        case 5:
            D_801EFD00 = -1;
            D_801E7530[0].unk00 = 7;
            D_801E7530[0].unk02 = D_801E7530[0].unk01;
            D_801E7530[0].unk01 = 0x2A;
            break;
        case 12:
            D_801E7530[0].unk00 = 8;
            D_801E7530[0].unk02 = D_801E7530[0].unk01;
            D_801E7530[0].unk01 = 8;
            D_801E7530[0].unk04 = 0;
            if (D_801EAA44[D_801EAB24].unk12 == 0) {
                D_801EAA44[D_801EAB24].unk12 = 1;
            }
            if (D_8029F978.unk2C != &D_802902D8 && D_801EFCFC == 0) {
                D_801EFCD8 = D_8029F978.unk34;
                D_801EFD00 = D_801E7530[0].unk02;
            } else {
                D_801EFD00 = -1;
            }
            break;
        case 13:
            if (D_801E7530[0].unk01 == 0x2A) {
                if (D_8029F978.unk2C != &D_802902D8) {
                    if (D_801EFCFC == 0) {
                        D_801EFD00 = 0x2A;
                        D_801EFCD8 = D_8029F978.unk34;
                    }
                } else if (D_801EFCFC == 0) {
                    D_801EFD00 = -1;
                }
            }
            D_801E7530[0].unk00 = 8;
            D_80299398 = 0;
            D_801E7530[0].unk02 = D_801E7530[0].unk01;
            if (D_80297BEC & 0x1000000) {
                D_801E7530[0].unk01 = 7;
            } else {
                D_801E7530[0].unk01 = D_801EAA44[D_801EAB24].unk13;
            }
            D_801E7530[0].unk04 = D_801E7530[0].unk03;
            D_801E7530[0].unk03 = 0;
            func_8012801C();
            if (D_801E589C != 0) {
                D_801E7530[0].unk00 = 1;
            }
            break;
        case 6:
            D_801E7530[0].unk00 = 10;
            D_801E7530[0].unk02 = D_801E7530[0].unk01;
            D_801E7530[0].unk04 = D_801E7530[0].unk03;
            D_801E7530[0].unk01 = 0x2A;
            D_801E7530[0].unk03 = 1;
            if (D_8029F978.unk2C != &D_802902D8 && D_801EFCFC == 0) {
                D_801EFCD8 = D_8029F978.unk34;
                D_801EFD00 = D_801E7530[0].unk02;
            } else if (D_801EFD00 != 0x2A) {
                D_801EFD00 = -1;
            }
            break;
        case 7:
            D_801E7530[0].unk00 = 10;
            D_801E7530[0].unk02 = D_801E7530[0].unk01;
            D_801E7530[0].unk04 = D_801E7530[0].unk03;
            D_801E7530[0].unk01 = 0x2A;
            D_801E7530[0].unk03 = 2;
            if (D_8029F978.unk2C != &D_802902D8 && D_801EFCFC == 0) {
                D_801EFCD8 = D_8029F978.unk34;
                D_801EFD00 = D_801E7530[0].unk02;
            } else if (D_801EFD00 != 0x2A) {
                D_801EFD00 = -1;
            }
            break;
        case 8:
            D_801E7530[0].unk00 = 10;
            D_801E7530[0].unk02 = D_801E7530[0].unk01;
            D_801E7530[0].unk04 = D_801E7530[0].unk03;
            D_801E7530[0].unk01 = 0x2A;
            D_801E7530[0].unk03 = 3;
            if (D_8029F978.unk2C != &D_802902D8 && D_801EFCFC == 0) {
                D_801EFCD8 = D_8029F978.unk34;
                D_801EFD00 = D_801E7530[0].unk02;
            } else if (D_801EFD00 != 0x2A) {
                D_801EFD00 = -1;
            }
            break;
        case 9:
            D_801E7530[0].unk00 = 10;
            D_801E7530[0].unk02 = D_801E7530[0].unk01;
            D_801E7530[0].unk04 = D_801E7530[0].unk03;
            D_801E7530[0].unk01 = 0x2A;
            D_801E7530[0].unk03 = 4;
            if (D_8029F978.unk2C != &D_802902D8 && D_801EFCFC == 0) {
                D_801EFCD8 = D_8029F978.unk34;
                D_801EFD00 = D_801E7530[0].unk02;
            } else if (D_801EFD00 != 0x2A) {
                D_801EFD00 = -1;
            }
            break;
        case 10:
            D_801E7530[0].unk00 = 10;
            D_801E7530[0].unk02 = D_801E7530[0].unk01;
            D_801E7530[0].unk04 = D_801E7530[0].unk03;
            D_801E7530[0].unk01 = 0x2A;
            D_801E7530[0].unk03 = 5;
            if (D_8029F978.unk2C != &D_802902D8 && D_801EFCFC == 0) {
                D_801EFCD8 = D_8029F978.unk34;
                D_801EFD00 = D_801E7530[0].unk02;
            } else if (D_801EFD00 != 0x2A) {
                D_801EFD00 = -1;
            }
            break;
        case 11:
            D_801E7530[0].unk00 = 10;
            D_801E7530[0].unk02 = D_801E7530[0].unk01;
            D_801E7530[0].unk04 = D_801E7530[0].unk03;
            D_801E7530[0].unk01 = 0x2A;
            D_801E7530[0].unk03 = 6;
            if (D_8029F978.unk2C != &D_802902D8 && D_801EFCFC == 0) {
                D_801EFCD8 = D_8029F978.unk34;
                D_801EFD00 = D_801E7530[0].unk02;
            } else if (D_801EFD00 != 0x2A) {
                D_801EFD00 = -1;
            }
            break;
        }
        if (D_801E7530[0].unk01 >= 0x2C && D_801E7530[0].unk01 <= 0x2D) {
            D_801E7530[0].unk00 = 1;
            D_801E58B4 = 1;
            D_801E58B8 = 0;
            D_801EC748 = 0;
        }
        if (D_801E7530[0].unk01 == 0x2B) {
            D_801E7530[0].unk00 = 0xE;
            D_802004E0 = 0;
        }
        if (D_801EAA44[D_801EAB24].unk11 == 2 && D_801E7530[0].unk11 != 0xF && D_801E7530[0].unk11 != 0x18) {
            D_801E747C = 0;
            D_802004E0 = 0;
            if ((D_801E7530[0].unk54 & 2) &&
                D_801F94CC < D_801E6790[D_801E6910[D_801E7530[0].unk02].unk2C].score) {
                D_801E6790[D_801E6910[D_801E7530[0].unk02].unk2C].score = D_801F94CC;
                D_801E7530[0].unk00 = 1;
                D_801E58B4 = 5;
                D_801E58A8 = 0;
                D_802004E0 = 0;
                D_801E747C = 0;
                func_80177A14(0x19);
            } else {
                func_8011FD80();
                D_801E7530[0].unk00 = 0xF;
                func_8011D88C(1);
            }
        }
    }
}


/* The collision sub-object ("ActCol", 0x18C bytes): only the object the
 * actor stands on, +0x178, is reached from here (src/code_80179810.c has
 * four `Obj *` there). */
typedef struct ActCol {
    /* 0x000 */ s32   unk00;
    /* 0x004 */ u8    pad004[0x70];
    /* 0x074 */ f32   unk74;
    /* 0x078 */ u8    pad078[0x100];
    /* 0x178 */ Plat *unk178;
    /* 0x17C */ u8    pad17C[0xC];
    /* 0x188 */ u8    unk188;
} ActCol;

void func_80148D80(Vec3f *dst, Vec3f *a, Vec3f *b, f32 s);
void func_801492FC(Vec3f *v);
void func_80173CE8(s32 arg0);
void func_80167604(s32 arg0);
void func_8018D39C(s32 arg0);
Rec120 *func_801B66D4(s32 arg0, Vec3f *arg1, Vec3f *arg2, s32 arg3, s32 arg4);
void func_801B7764(Vec3f *pos, s32 arg1, s32 arg2);

/* A level exit, called every frame for a moving object whose unk18 (its
 * kind) is non-zero. In game mode 4 only: on odd frames kinds 1 and 3 (and
 * anything on level 9) throw two sparks off a point circling the object;
 * `pos` is the player's position or the ball's, by kind and level; then, by
 * kind: 3 is the ball's goal (the ball has to be resting on the object),
 * 6..12 and the hub levels end the level when `pos` is within act.unk30 of
 * the object, the rest start the warp (a ten-thousand-tick lock, the player
 * turned to face away from the camera). The tail drops the ball out of the
 * world (y = -5000) when it reaches an exit of kind 6..12 without the
 * player.
 *
 * What the ROM decided:
 *  - D_801EFD00's value is an if/else with a store in each arm (bne with
 *    `addiu $v0,$a0,0x24` in the slot, then `li $v0,8`, 0x80124EE4). As a
 *    conditional expression, either way round, the two constants swap and
 *    the value is in $v1 (540/544).
 *  - the order of the terms in each `||` chain is the order fold pairs them
 *    in: (0xC, 0x15) (6, 8) (7, 9) (10, 11) at 0x801248A4, and (0xC, 6)
 *    (7, 8) (9, 10) 11 at 0x80124AC8 and 0x80124E08.
 *  - the two slot bytes are compared `unk12 != unk13` at 0x80124854 and
 *    `unk13 == unk12` at 0x80124C3C (the order of the two lbu).
 *  - the branches into the tail at 0x80124DF4, past its first test, are jump
 *    threading: `... || D_8029F978.unk2C == &D_802902D8` failing is the
 *    tail's own first condition already decided.
 *  - 0x801E7530 + kind (the lb at 0x80124894, formed off &unk03) is
 *    unk05[kind - 5].
 * Not decided: the kind-0xD term of the warp test is byte-identical as
 * `k == 0xD ? (a || b) : (c || d)`. */
void func_801246AC(Plat *o) {
    Vec3f sp18;
    Vec3f sp28;
    Vec3f *pos;

    if (D_801E7530[0].unk00 != 4) {
        return;
    }
    if (D_802004E0 & 1) {
        if (o->unk18 == 1 || o->unk18 == 3 || D_801E7530[0].unk01 == 9) {
            sp18.x = 2.0f;
            sp18.y = 12.0f;
            sp18.z = 0.0f;
            func_801490AC(&sp18, &sp18, D_801E7628);
            D_801E7628 += D_801E7624;
            func_80148D80(&sp28, &o->act.unk34, &sp18, 9.0f);
            sp28.y = o->act.unk34.y + 4.0f;
            func_801BB5C4(&sp28, &sp18, 1.0f);
            func_801492FC(&sp18);
            func_80148D80(&sp28, &o->act.unk34, &sp18, 9.0f);
            sp28.y = o->act.unk34.y + 4.0f;
            func_801BB5C4(&sp28, &sp18, 1.0f);
        }
    }
    if (D_801EFCFC == 0 && D_801E7530[0].unk03 == 0 && D_801E7530[0].unk01 != 8 && D_801E7530[0].unk01 != 9 &&
        D_801EAA44[D_801EAB24].unk12 != D_801EAA44[D_801EAB24].unk13 && o->unk18 != 0xC && o->unk18 != 0x15 &&
        D_801E7530[0].unk05[o->unk18 - 5] == 0) {
        return;
    }
    if (o->unk18 == 0xC || o->unk18 == 0x15 || o->unk18 == 6 || o->unk18 == 8 || o->unk18 == 7 ||
        o->unk18 == 9 || o->unk18 == 10 || o->unk18 == 11 ||
        (o->unk18 == 0xD && D_801E7530[0].unk01 != 9) || D_801E7530[0].unk01 == 0x2A ||
        D_801E7530[0].unk01 == 0xE || D_801E7530[0].unk01 == 0xC || D_801E7530[0].unk01 == 0xF) {
        pos = &D_802902D8.unk34;
    } else {
        pos = &D_8029F978.unk34;
    }
    if (o->unk18 == 3) {
        if (D_8029F978.unkD8->unk178 == o && func_8015C4C8() != 0) {
            func_80173CE8(500);
            D_8029F978.unk58.x = D_8029F978.unk58.y = D_8029F978.unk58.z = 0.0f;
            if (D_801E7620 == 0 && (D_801E7530[0].unk54 & 1) == 0) {
                if (D_802902D8.unkD4->unk04 != 3) {
                    func_80167604(3);
                    D_8029F468.unk160 = 0;
                }
                D_8028F9C8.unk130 = 1;
                D_8028F9C8.unk134 = D_8028F8E0.unk34;
                D_801E7620 = 60;
                o->unk38->unk50 = 30;
                func_80178134(func_80147000(4) + 0x10D, &D_802902D8.unk34, 100, 0x80);
                func_80178134(0x14E, &D_802902D8.unk34, 100, 0x82);
                D_801E7530[0].unk58 = o;
            }
        }
    } else if (D_801E7530[0].unk01 == 0x2A || D_801E7530[0].unk01 == 8 || o->unk18 == 0xC || o->unk18 == 6 ||
               o->unk18 == 7 || o->unk18 == 8 || o->unk18 == 9 || o->unk18 == 10 || o->unk18 == 11 ||
               D_801E7530[0].unk01 == 0xC || D_801E7530[0].unk01 == 0xF) {
        if ((D_801E7530[0].unk54 & 1) == 0 && func_80148E48(pos, &o->act.unk34) < o->act.unk30) {
            if (D_801E7530[0].unk01 == 0xC || D_801E7530[0].unk01 == 0xF) {
                if (D_801E7466 == 0) {
                    D_801E7466 = 50;
                    func_80177A14(D_801E7530[0].unk03 * 4 + 0x20 + func_80147000(2));
                    D_801E7530[0].unk11 = o->unk18;
                }
            } else {
                func_80128DF8(o->unk18, 1, 1);
            }
        }
    } else if (D_801E7460 == 0 && (D_801E7530[0].unk54 & 1) == 0 &&
               func_80148E48(pos, &o->act.unk34) < o->act.unk30) {
        if (o->unk18 == 0x15 || D_801E7530[0].unk01 == 0x2A || D_801E7530[0].unk01 == 0xE ||
            (o->unk18 == 0xD && (D_801EAA44[D_801EAB24].unk13 == D_801EAA44[D_801EAB24].unk12 || D_801EFCFC != 0)) ||
            (o->unk18 != 0xD && (func_8015C4C8() != 0 || D_8029F978.unk2C == &D_802902D8))) {
            if ((o->unk18 == 1 || D_801E7530[0].unk01 == 9) && D_801E7530[0].unk01 != 0x26 &&
                D_801E7530[0].unk01 != 0xC && D_801E7530[0].unk01 != 0xF) {
                if (D_801E7530[0].unk01 != 9 || func_8015C4C8() != 0 || D_8029F978.unk2C == &D_802902D8) {
                    func_80178134(func_80147000(4) + 0x10D, &D_802902D8.unk34, 100, 0x80);
                    D_801E7460 = 10000;
                    func_8018D39C(4);
                    D_801E7530[0].unk58 = o;
                    func_80173CE8(10000);
                    D_8028FBD8.unk00 = 10000;
                    func_80167604(0x2B);
                    D_802902D8.unk84.y = func_801496C8(D_8028F8E0.unk78.y + 3.141592654);
                    D_8029F978.unk28 &= ~0x18;
                    D_801E7530[0].unk11 = o->unk18;
                }
            } else {
                func_80128DF8(o->unk18, 1, 1);
            }
        }
    }
    if (D_8029F978.unk2C != &D_802902D8 && func_8015C4C8() == 0) {
        if ((o->unk18 == 0xC || o->unk18 == 6 || o->unk18 == 7 || o->unk18 == 8 || o->unk18 == 9 ||
             o->unk18 == 10 || o->unk18 == 11) &&
            (D_801E7530[0].unk54 & 1) == 0 && D_801EFCFC != 2 &&
            func_80148E48(&D_8029F978.unk34, &o->act.unk34) < o->act.unk30) {
            func_801B66D4(0xF, &D_8029F978.unk34, &D_801ED3C4, 0, 0);
            func_801B7764(&D_8029F978.unk34, 5, 0x13);
            D_8029F978.unk34.x = 0.0f;
            D_8029F978.unk34.y = -5000.0f;
            D_8029F978.unk34.z = 0.0f;
            D_801EFCFC = 2;
            if (o->unk18 == 0xC) {
                D_801EFD00 = 8;
            } else {
                D_801EFD00 = o->unk18 + 0x24;
            }
        }
    }
}

/* Maps a level index onto its world. The parameter is s8, which is what
 * produces the ROM's two different extensions of $a0: fold's
 * build_range_check rewrites each two-sided `level >= lo && level <= hi` into
 * `(unsigned char)(level - lo) <= hi - lo`, giving `addiu -lo / andi 0xFF /
 * sltiu n+1`, while the equality tests need the QImode subreg widened, which
 * is the one-off `sll 24 / sra 24` cse'd into $a1 for the whole body.
 *
 * The ranges have to be written two-sided. A one-sided `level < 10` makes
 * build_range_check emit a signed `slti` against 9; the ROM's
 * `andi 0xFF / sltiu 0xA` is only reachable with the `>= 0` bound present, so
 * the low bound was in the original.
 *
 * `level == 0x2D` is a separate `if` rather than a third arm of the first
 * chain: folded in, cc1 emits `beq $a1,$v0` straight to the epilogue with the
 * zero in the delay slot, one word shorter than the ROM's
 * `bne $a1,$v0` + `j`, which is the jump-if-false shape of a standalone `if`.
 *
 * The tail is a ternary, not two returns: `xori 1 / negu / andi 7 / ori 6` is
 * cc1's branchless COND_EXPR expansion for two constants differing in one low
 * bit, and the `if` form emits a branch instead. */
s32 func_80124F2C(s8 level) {
    if ((level >= 0 && level <= 9) || level == 0x2C) {
        return 0;
    }
    if (level == 0x2D) {
        return 0;
    }
    if (level >= 10 && level <= 14) {
        return 1;
    }
    if (level >= 15 && level <= 19) {
        return 2;
    }
    if (level >= 20 && level <= 24) {
        return 3;
    }
    if (level >= 25 && level <= 29) {
        return 4;
    }
    if (level >= 30 && level <= 34) {
        return 5;
    }
    if (level == 0x2A) {
        return D_801E7530[0].unk03;
    }
    return (level < 0x2E) ? 6 : 7;
}

/* The else-if chain and the single result variable are both forced. Six
 * separate `if (x == k) return 0;` statements followed by `return x != 13;`
 * produce every one of these instructions in the right order but lay the two
 * tail blocks out the other way round -- cc1's own output puts `$L6: move
 * $2,$0` AFTER the value block, so the five branch displacements come out two
 * words long and the last two words are swapped, 11/18. Writing it as one
 * chain assigning a result puts the shared zero block where the ROM has it.
 *
 * The tests cannot be one `||` or `&&` chain either: fold's
 * build_range_check merges the adjacent constants 1, 2 and 3 into
 * `(unsigned)(x - 1) <= 2`, and the ROM has three separate `beq`. */
s32 func_80124FF8(void) {
    s32 ret;

    if (D_801E7530[0].unk00 == 1) {
        ret = 0;
    } else if (D_801E7530[0].unk00 == 2) {
        ret = 0;
    } else if (D_801E7530[0].unk00 == 3) {
        ret = 0;
    } else if (D_801E7530[0].unk00 == 7) {
        ret = 0;
    } else if (D_801E7530[0].unk00 == 11) {
        ret = 0;
    } else {
        ret = D_801E7530[0].unk00 != 13;
    }
    return ret;
}

/* Drives the title-screen camera along two sine paths. `2.4` and `0.005` are
 * bare doubles, not floats: the ROM has cvt.d.s / mul.d / cvt.s.d and
 * cvt.d.s / add.d / cvt.s.d around them, where the f suffix would give mul.s
 * and add.s and 4-byte constants.
 *
 * `D_801F83F0.x = D_801F83F0.z = 0.0f;` is one chain, not two statements: the
 * ROM stores .z at 0x801F83F8 BEFORE .x, which is the right-to-left order a
 * chained assignment gives. */
void func_80125040(void) {
    D_801F83E4.x = 0.0f;
    D_801F83E4.y = sinf(D_801E762C * 3.0f) * 300.0f + 400.0f;
    D_801F83E4.z = sinf(D_801E762C * 2.4) * 400.0f + 1000.0f;
    func_801490AC(&D_801F83E4, &D_801F83E4, D_801E762C);
    D_801F83F0.x = D_801F83F0.z = 0.0f;
    D_801F83F0.y = sinf(D_801E762C) * 400.0f + 400.0f;
    D_801E762C += 0.005;
    func_80162EAC(D_801F83E4.x, D_801F83E4.y, D_801F83E4.z, &D_801F83F0,
                  &D_801ED3C4, 5, 0);
}

/* Both constants are bare doubles: the ROM has cvt.d.s / mul.d / cvt.s.d and
 * cvt.d.s / add.d / cvt.s.d around them, where the f suffix would give mul.s
 * and add.s. `lw $a2,%lo(D_801E7648)` for the third argument is plain o32 --
 * only the first two FP arguments travel in $f12/$f14. */
void func_8012519C(void) {
    D_801E7630.y = D_801E7630.y + sinf(D_801E7648 * 2.4);
    func_801490AC(&D_801F83FC, &D_801E7630, D_801E7648);
    func_801490AC(&D_801F8408, &D_801E763C, D_801E7648);
    D_801E7648 = D_801E7648 + 0.005;
    func_80162EAC(D_801F83FC.x, D_801F83FC.y, D_801F83FC.z, &D_801F8408, &D_801ED3C4, 5, 0);
}

/* The end-of-level flyby. Two spellings are forced and both are about cse
 * invalidation rather than arithmetic -- see the D_801F8414 note above.
 *
 * The `>= 104.0f` test is a NESTED `if`, not `&&`: with `&&` fold turns
 * TRUTH_ANDIF into TRUTH_AND (both operands cheap, no side effects) and
 * do_jump evaluates both as values, giving bc1t/addiu/addu twice plus an
 * `and` and a `beqz` -- nothing like the ROM's two `bc1f`s.
 *
 * `D_801E7530[0].unk54 |= 1` has to be the member and cannot be a bare
 * `extern u8 D_801E7584` (which this file once carried beside it): the
 * COMPONENT_REF at a constant address is force_reg'd, giving the ROM's
 * `la $v1` + `lbu 0($v1)` + `ori` + `sb 0($v1)`, where a scalar emits two
 * symbolic macros instead.
 *
 * `1.5` and `0.7` are bare doubles (cvt.d.s / add.d / mul.d / cvt.s.d). Note
 * spimdisasm mis-groups this pool: 0x801015E0 is a .float and the .double 1.5
 * sits at 0x801015E4, 4 mod 8, because this cc1 does not 8-align its pooled
 * doubles. */
void func_80125294(void) {
    NodeM *node;
    f32 v;

    if (D_801E7530[0].unk01 == 40) {
        if (D_801E7470 == 1) {
            func_8010F94C();
            D_801EC7D2 = 0;
            func_8012AD30(2);
            D_802902D8.unk26 = 100;
            D_80299960 = 200;
        } else if (D_801E7470 < 20) {
            D_802902D8.unk34.x = func_80147000(21) - 10;
            D_802902D8.unk34.y = func_80147000(21) + 240;
            D_802902D8.unk34.z = func_80147000(21) - 10;
            D_801E7470++;
            return;
        } else if (D_801E7470 == 20) {
            D_802902D8.unk26 = 0;
            node = func_801AA5BC(15);
            node->unk3C = D_802902D8.unk34;
            node->unkA4 = D_801ED3D0;
            node->unk2C = D_801F1A6C;
            func_801A8E54(node);
        } else if (D_801E7470 < 40) {
            D_801E7470++;
            return;
        }
    }
    if (D_801E7470 == 1) {
        func_80177A14(D_801E7530[0].unk03 * 4 + 30 + func_80147000(2));
        func_80145680(0);
        D_801F8414[0] = (Entry *)func_801469E4(160, -32, 0xFF, 0xFF, 0xFF, 0xFF,
                                      1.0f, 1.0f, 0, D_801EAB54[D_801E7530[0].unk56], 1);
        D_801F8414[1] = (Entry *)func_801469E4(160, 288, 0xFF, 0xFF, 0xFF, 0xFF,
                                      1.0f, 1.0f, 0, D_801EAB60[D_801E7530[0].unk56], 1);
        D_801F841C = 0.0f;
        D_801F8420[0] = -32.0f;
        D_801F8420[1] = 288.0f;
        func_8012A77C(D_80290188[0]);
    }
    v = D_801F841C + 1.5;
    D_801F8420[0] = D_801F8420[0] + v;
    D_801F8420[1] = D_801F8420[1] - v;
    D_801F8414[0]->y = D_801F8420[0];
    D_801F8414[1]->y = D_801F8420[1];
    D_801F841C = v;
    D_801E7470++;
    if (D_801F8420[0] + v >= 104.0f) {
        if (v > 0.0f) {
            D_801F8414[0]->y = 104;
            D_801F8420[0] = 104.0f;
            D_801F8414[1]->y = 120;
            D_801F8420[1] = 120.0f;
            if (v < 5.0f) {
                D_801F841C = 0.0f;
            } else {
                D_801F841C = -v * 0.7;
            }
        }
    }
    if ((D_801E764C == 0 && D_801FAA90[D_80202218].unk036[0] != 0 && D_801E7470 >= 20) ||
        D_801E7470 == 100) {
        D_801E764C = 200;
        func_8014D4D0();
        D_801E7530[0].unk54 |= 1;
    }
    if (func_8014D5E0() != 0) {
        D_801E7470 = 0;
        D_801E764C = 0;
        D_801EC7D2 = 0;
        D_801ED400.r = D_801ED400.g = D_801ED400.b = 0;
        D_801E7530[0].unk0C = 300;
        func_801C0A2C(1, 1);
        while (func_801C0B00(1) != 0) {
        }
        func_8011CD50(1);
        func_8011CAF8();
        D_801E7530[0].unk00 = 1;
    }
}


/* What func_80125794 reaches. D_8029F458 points at a record whose words at
 * +0x1C and +0x20 are copied through D_8029F45C and D_8029FA5C every frame;
 * D_801F8428 is how many hub platforms are up, D_801F842C the sound of the
 * ball being carried to the next one (its unk04 fades by 5 a frame),
 * D_801E761C the speed the ball is carried at. func_801B39DC's third
 * parameter is a float: the callee opens with `mtc1 $a2,$f14` (0x801B3A28);
 * src/code_801AE510.c declares it (s8, s8, s32) and passes 0. */
typedef struct Unk8029F458 {
    /* 0x00 */ u8  pad00[0x1C];
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 unk20;
} Unk8029F458;

extern Unk8029F458 *D_8029F458;
extern s32    *D_8029FA5C;
extern s32     D_801EEB74;
extern s32     D_801F8428;
extern SfxSlot D_801F842C;
extern Vec3f   D_801EFCCC;
extern s32     D_801EFCF8;
extern f32     D_801E761C;
void func_801B392C(s32 arg0);
void func_801B39DC(s32 arg0, s32 arg1, f32 arg2);
f32  func_801570AC(GfxC *arg0, Vec3f *arg1, struct ObjPlane *arg2, Vec3f *arg3, Quat *arg4, s32 arg5);
void func_801785E0(SfxSlot *s, s16 arg1, s16 arg2, Vec3f *arg3, s16 arg4);
void func_8018C700(s16 arg0, s32 arg1);

/* The hub, one call a frame. With all seven crystals in (slot unk13 == 7)
 * the platforms rise in turn, drift to (0, 70, 925) and on past z = 1200,
 * where the seventh ends the game mode. Otherwise the platforms already up
 * pulse, and while the slot has a crystal to place (unk13 < unk12) the ball
 * is taken from the player (step 0), carried under the next platform with
 * two bolts a frame crackling from platform 10 (step 1), and on arrival
 * either the player is turned to watch (step 2) or the ball is put away and
 * the platform counted (step 3 -> 0).
 *
 * What the ROM decided:
 *  - the colour clamp is `r = MIN(MAX(r, 0), 255)` on s16 locals, after all
 *    three random draws: the result is built in a scratch register (the
 *    call's own $a2/$a3 for r and g) and copied to the variable at the join
 *    (0x80125D78..0x80125DFC). As `if (r < 0) r = 0; if (r > 255) r = 255;`
 *    the function is 770/810 LCS.
 *  - the vector macros on &D_8029F978.unk58 (see their definition).
 *  - the rise counter is `(D - k < 0) ? 0 : D - k` (two subu and a bgez,
 *    0x8012591C), into an s16.
 *  - `D_801F8428 = ...unk13` is written ahead of the two clears beside it
 *    (the lbu at 0x80125AF8 precedes both stores), and the pulse loop has no
 *    local for func_8017DBA0's result (its copy to $s1 at 0x80125B54 follows
 *    the next call's argument loads); with the other order and a local, 4
 *    words differ.
 *  - `unk78.y = unk84.y = pi` is a chain (0x80290360 stored first).
 * The frame's 0x14 untouched bytes at 0x44($sp) are there without any
 * declaration.
 *
 * func_80147000: nine calls, all with integer constants. */
void func_80125794(void) {
    Vec3f sp28;
    Vec3f sp38;
    s32 i;
    s16 n;
    Plat *p;
    s16 r;
    s16 g;
    s16 b;
    f32 len;

    if (D_802004E0 == 1) {
        D_801E7468 = 0;
        D_802902D8.unk78.y = D_802902D8.unk84.y = 3.141592654f;
    }
    func_801B392C(6);
    func_801B39DC(6, 0, 1.0f);
    *D_8029F45C = D_8029F458->unk1C;
    *D_8029FA5C = D_8029F458->unk20;
    if (D_802902D8.unkDC->unk02 == 0x17) {
        func_80160228(&D_802902D8, 1);
        func_8015C350(&D_802902D8.unk9C, &D_802902D8.unk78.x);
    }
    if (D_801EAA44[D_801EAB24].unk13 == 7) {
        if (D_801E7468 == 0) {
            func_8012AD30(0);
            D_801EEB74 = 150;
        }
        D_801E7468++;
        func_80173CE8(2);
        for (i = 1; i < 8; i++) {
            n = (D_801E7468 - (i - 1) * 10 < 0) ? 0 : D_801E7468 - (i - 1) * 10;
            if (n != 0) {
                p = func_8017DBA0(i);
                if (p->act.unk34.y < 30.0f) {
                    p->act.unk34.y += 1.0f;
                } else if (p->act.unk34.z > 1200.0f) {
                    p->unk1C = 0.0f;
                    p->act.unk58.x = p->act.unk58.y = p->act.unk58.z = 0.0f;
                    if (i == 7) {
                        func_80128DF8(0x16, 1, 1);
                        return;
                    }
                } else if (p->act.unk34.z < 925.0f) {
                    p->unk1C = 20.0f;
                    sp38.x = 0.0f;
                    sp38.y = 70.0f;
                    sp38.z = 925.0f;
                    VSUB(&sp28, &sp38, &p->act.unk34);
                    func_80149568(&sp28);
                    func_80148D0C(&p->act.unk58, &sp28, 0.5f);
                }
                p->act.unk78.y += n / 200.0f;
                func_8015C350(&p->act.unk9C, &p->act.unk78.x);
                func_801570AC(p->act.unkC8->unk0C->unk14, &p->act.unk34, p->act.unkE0, &p->act.unkBC, &p->act.unk9C, 1);
            }
        }
    } else {
        D_801E7468 = 0;
    }
    if (D_80290188[17] != 0) {
        D_80290188[17] = 2;
    }
    if (D_801F842C.handle != 0) {
        func_80178760(&D_801F842C);
    }
    if (D_802004E0 == 1) {
        D_801F8428 = D_801EAA44[D_801EAB24].unk13;
        D_801F842C.handle = 0;
        D_801E7530[0].unk55 = 0;
    }
    for (i = 0; i < D_801F8428; i++) {
        func_8017DBA0(i + 1)->act.unk26 = func_80149724(5.0f, i * 10, D_802004E0) * 30.0f + 110.0f;
    }
    if (D_801EAA44[D_801EAB24].unk13 < D_801EAA44[D_801EAB24].unk12) {
        if (D_8029F978.unk34.z < 500.0f || D_802004E0 >= 0x47) {
            if (D_801EFCFC == 0) {
                if (D_801E7530[0].unk55 == 0) {
                    D_801E7530[0].unk55 = 1;
                    D_8029F978.unk28 &= ~0x19;
                    D_8029F978.unkD8->unk188 = 0;
                    D_8029F978.unkD8->unk00 = 0;
                    if (D_8029F978.unk2C == &D_802902D8) {
                        func_80167604(9);
                    }
                    D_8029F978.unk2C = &D_802902D8;
                    D_8028FBD8.unk23 = 0;
                    D_8029F468.unk16 = 0;
                } else {
                    func_80173CE8(2000);
                    if (D_801EAA44[D_801EAB24].unk13 != D_801EAA44[D_801EAB24].unk12 && func_80147000(10) < 8) {
                        sp28.x = 25.0f;
                        sp28.y = 0.0f;
                        sp28.z = 0.0f;
                        func_801490AC(&sp28, &sp28, func_8017DBA0(10)->unk2C->unk3C);
                        if (D_801F842C.handle == 0) {
                            func_801785E0(&D_801F842C, 0x3C, 100, &D_801ED3C4, 0x80);
                        } else {
                            D_801F842C.unk04 = 100;
                        }
                        r = func_80147000(0xA0) + 0x28;
                        g = func_80147000(0x78) + 0xC3;
                        b = func_80147000(0xA0) + 0x28;
                        r = MIN(MAX(r, 0), 255);
                        g = MIN(MAX(g, 0), 255);
                        b = MIN(MAX(b, 0), 255);
                        sp38.x = sp28.x + func_8017DBA0(10)->act.unk34.x;
                        sp38.y = sp28.y + func_8017DBA0(10)->act.unk34.y;
                        sp38.z = sp28.z + func_8017DBA0(10)->act.unk34.z;
                        func_80189E78(&sp38, &D_8029F978.unk34, r, g, b, 8, 1, 6, 0.5f, 1.0f);
                        r = func_80147000(0xA0) + 0x28;
                        g = func_80147000(0x78) + 0xC3;
                        b = func_80147000(0xA0) + 0x28;
                        r = MIN(MAX(r, 0), 255);
                        g = MIN(MAX(g, 0), 255);
                        b = MIN(MAX(b, 0), 255);
                        sp38.x = func_8017DBA0(10)->act.unk34.x - sp28.x;
                        sp38.y = func_8017DBA0(10)->act.unk34.y - sp28.y;
                        sp38.z = func_8017DBA0(10)->act.unk34.z - sp28.z;
                        func_80189E78(&sp38, &D_8029F978.unk34, r, g, b, 8, 1, 6, 0.5f, 1.0f);
                    } else if (D_801F842C.handle != 0) {
                        D_801F842C.unk04 -= 5;
                        if (D_801F842C.unk04 <= 0) {
                            func_80178704(&D_801F842C);
                        }
                    }
                    func_80149318(&sp28, &func_8017DBA0(D_801EAA44[D_801EAB24].unk12)->act.unk34);
                    if (D_801E7530[0].unk55 == 1) {
                        sp28.y = 50.0f;
                    } else {
                        sp28.y = -30.0f;
                    }
                    VSUB(&D_8029F978.unk58, &sp28, &D_8029F978.unk34);
                    len = VEC_LEN(&D_8029F978.unk58);
                    if (len > D_801E761C) {
                        VSCALE(&D_8029F978.unk58, D_801E761C / len);
                    } else {
                        D_801E7530[0].unk55++;
                        if (D_801E7530[0].unk55 == 2) {
                            func_80178134(func_80147000(4) + 0x10D, &D_802902D8.unk34, 100, 0x80);
                            func_80133998(&D_802902D8, 0x17, 0, 0, 0);
                            D_802902D8.unk84.y = func_801496C8(D_8028F8E0.unk78.y - 1.570796327);
                            D_802902D8.unkD4->unk04 = 0x29;
                            D_8028FBD8.unk00 = 0x3FF;
                            func_80173CE8(20);
                            D_8029F978.unk34 = sp28;
                            func_80178134(0x61, &D_8029F978.unk34, 100, 0x80);
                            func_8018C700(0xC, 2);
                            func_8014D61C(0, 0xC8, 0, 0x118, -30);
                            D_8029F978.unk28 &= ~0x19;
                        } else {
                            D_8029F978.unk34 = sp28;
                            D_801E7530[0].unk55 = 0;
                            D_801EAA44[D_801EAB24].unk13++;
                            D_8029F978.unk58.x = D_8029F978.unk58.y = D_8029F978.unk58.z = 0.0f;
                            D_8029F978.unkD8->unk74 *= 2.0f;
                            D_801EFCF8 = 0;
                            D_8029F978.unk34.x = 0.0f;
                            D_8029F978.unk34.y = -5000.0f;
                            D_8029F978.unk34.z = 300.0f;
                            D_8029F978.unk2C = NULL;
                            p = func_8017DBA0(D_801EAA44[D_801EAB24].unk13);
                            p->act.unk34.y = -30.0f;
                            D_801EFCCC = D_8029F978.unk34;
                            D_801EFCFC = 2;
                            D_801F8428++;
                            func_801570AC(p->act.unkC8->unk0C->unk14, &p->act.unk34, p->act.unkE0, &p->act.unkBC, &p->act.unk9C, 1);
                            D_8028FBD8.unk1C = 1;
                        }
                    }
                }
            }
        }
    } else if (D_801F842C.handle != 0) {
        D_801F842C.unk04 -= 5;
        if (D_801F842C.unk04 <= 0) {
            func_80178704(&D_801F842C);
        }
    }
}

/* What hangs off Plat+0x54, as src/code_80179810.c has it, with the members
 * func_8012643C reaches. */
struct PlatRest {
    /* 0x00 */ u8    pad00[2];
    /* 0x02 */ s16   unk02;
    /* 0x04 */ Vec3f unk04;
    /* 0x10 */ u8    pad10[4];
    /* 0x14 */ s16   unk14;
};

/* The pause menu (func_8012643C).
 *
 * D_801E765C is its clock: 0 builds it, 1..5 the two panels (D_802AA720 and
 * D_802AA828, ObjB sprites) grow in, 6..11 the text fades up, then it holds
 * at 100; 1000 is "closing" (the text fades for seven ticks, the panels
 * shrink for five) and 1012 puts everything away. D_801F845C lists the lines
 * the menu has this time (0 the one that is always first, 3 the one that is
 * always last, 1 and 2 as D_801F8458[0] and [1] allow), D_801F8460 counts
 * them and D_801F8464 is the y the title is drawn at for that count.
 * D_801E7664..7 are four u8 of their own -- the text's alpha, the line the
 * cursor is on, "the stick has not been let go" and the yes/no prompt (0
 * closed, 1 and 2 its two answers): the ROM never reaches two of them
 * through one address register, which members of a struct or elements of an
 * array get when one of them is read and written in a block (1744 LCS with
 * a struct; `la $a0,D_801E7667` at 0x80127F40 where the ROM has two %lo).
 * D_801F21A1 likewise is not D_801F2198[9] (1737). D_801E7650 and
 * D_801E7654 are the prompt's two sprites (what func_8014E9F4 returns: its
 * Slot, of which this file reaches three members). D_801F844C counts the
 * platforms line 1 can pick among, D_801F8448 is the one picked, D_801F8454
 * its node and D_801F8450 the stick's repeat delay. D_801EACE4 is five rows
 * of three languages (it ends where D_801EAD20 begins), read as [k][lang]
 * with k a variable at 0x801271B4. */
typedef struct Slot {
    /* 0x00 */ u8  pad00[0xC];
    /* 0x0C */ f32 unk0C;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ u8  pad14[0x79];
    /* 0x8D */ u8  unk8D;
} Slot;

extern u8     D_801E7664;
extern u8     D_801E7665;
extern u8     D_801E7666;
extern u8     D_801E7667;
extern u8     D_801F21A1;
extern Slot  *D_801E7650;
extern Slot  *D_801E7654;
extern s32    D_801E765C;
extern f32    D_801E7660;
extern s16    D_801E76DC;
extern s16    D_801FA754;
extern s32    D_801E589C;
extern s32    D_801F8448;
extern s32    D_801F844C;
extern s32    D_801F8450;
extern Plat  *D_801F8454;
extern u8     D_801F8458[2];
extern u8     D_801F845C[4];
extern u8     D_801F8460;
extern u8     D_801F8464;
extern u8     D_801F2198[];
extern char  *D_801EAB48[];
extern char  *D_801EACE4[5][3];

void  func_8014ED9C(Slot *arg0);
Slot *func_8014E9F4(s32 x, s32 y, f32 arg2, f32 arg3, s32 kind, s32 force);
void  func_8014AB20(ObjB *node);
u8    func_801BB710(void);

/* Every frame: the two volumes, then the pause menu if it is up.
 *
 * While the menu is up (or D_801E7530[0].unk54 bit 0) both volumes decay by a
 * tenth a frame; otherwise they ease a tenth of the way to what the options
 * ask for. The menu: build the list on tick 0, let a controller event or B
 * close it, left/right pick a platform on line 1, draw the title and the
 * lines (the one under the cursor at full size and flashing), A acts on the
 * cursor's line -- three of them through a yes/no prompt -- then run the
 * clock and the cursor.
 *
 * What the ROM decided:
 *  - `t1`/`t2`, the two targets, ahead of the two `+=`: the first read of
 *    D_801E765A is then the one in the subtraction, behind both multiplies
 *    (0x801265AC). Inline the `+=` reads it first (1754); `x = (..) * 0.1 +
 *    x` has the read in place and the add.d's operands swapped (1755).
 *  - the four zero floats of the set-up are one chain,
 *    `828.unk0C = 828.unk10 = 720.unk0C = 720.unk10 = 0.0f`: the value is in
 *    $f0 (four `sw $zero` as four statements, 1778 LCS) and the first address formed
 *    is 828's unk0C, off which `&D_802AA828` is taken (`addiu $a0,$v1,-0xC`,
 *    0x80126964).
 *  - the panels are moved a sprite at a time, x, y, w, h (unk0C, unk10,
 *    unk18, unk1C): the ROM's address registers are the two unk0C. With the
 *    two unk18 first the registers are theirs.
 *  - the prompt is `if (D_801E7667 != 0) { if (== 1) yes; else no; } else
 *    open;` three times over: `beqz` to the opening, which is laid out
 *    behind the answer (0x8012776C). As `if (== 0) .. else if (== 1) ..` the
 *    opening comes first. The three openings share a tail and the three
 *    "no" are one copy, both cross-jumping's doing.
 *  - `D_80290188[2] = ...; D_80290188[3] = 3;` in that order at 0x80127784:
 *    the other way round the `[3]` store is in front of the loads.
 *  - `if (D_801F844C >= 2 && k == 1)`: the two tests are and-ed as values in
 *    that order (0x80127158..68); swapped, 1757.
 *  - `y` is an s16 (sll/sra at each use behind the first, 0x80127038); as an
 *    s32 1766 LCS. func_801BB710 returns a u8 (`andi $v0,$v0,0xff` at
 *    0x80126AEC).
 *  - `buf` is 24 bytes or fewer: cc1 keeps 16 bytes more of frame than the
 *    function ever touches (they go if either the platform walk or the A
 *    button's switch is taken out), and the ROM's locals are 40 in all with
 *    buf lowest, at 0x30. Sizes 17 to 24 are one frame; 24 is a CHOICE.
 * Byte-identical: `(u8)D_801E7530[0].unk01 >= 8` for the level test (the ROM
 * reads it lbu/sltiu there, 0x80126894; `> 7` alone is lb/slti, 1782);
 * `alpha` as an s32. */
void func_8012643C(void) {
    char buf[24];
    Plat *p;
    s32 i;
    s32 k;
    s32 t1;
    s32 t2;
    s16 y;
    u8 alpha;

    if (D_801EC7D2 != 0 || (D_801E7530[0].unk54 & 1)) {
        if (D_801E76DC == 0 && D_801F20F0 == 0 && D_801E7470 == 0 &&
            (D_801EAA44[D_801EAB24].unk11 != 2 || D_801FA754 != 0)) {
            D_801E7658 *= 0.9;
        }
        D_801E765A *= 0.9;
        func_801C066C(2, D_801E7658);
        func_8012A850();
    } else {
        t1 = D_801E65C0 * 0x7FFF / 160;
        t2 = D_801E65C4 * 0x7FFF / 160;
        D_801E765A += (t1 - D_801E765A) * 0.1;
        D_801E7658 += (t2 - D_801E7658) * 0.1;
        func_801C066C(2, D_801E7658);
        func_801C066C(1, D_801E765A);
    }
    if (D_801EC7D3 == 0) {
        return;
    }
    func_80145680(1);
    if (D_801E7650 != NULL) {
        func_8014ED9C(D_801E7650);
    }
    if (D_801E7654 != NULL) {
        func_8014ED9C(D_801E7654);
    }
    if (D_801E765C == 0) {
        func_8012C2B0(D_801F2198, 0xFF, 8);
        D_801F21A1 = 0;
        D_801E7654 = NULL;
        D_801E7650 = NULL;
        D_801F8460 = 1;
        D_801F845C[0] = 0;
        if (D_801EAA44[D_801EAB24].unk11 == 2 ||
            (D_801E7530[0].unk01 != 13 && D_801E7530[0].unk01 != 18 && D_801E7530[0].unk01 != 23 &&
             D_801E7530[0].unk01 != 28 && D_801E7530[0].unk01 != 33 && D_801E7530[0].unk12 == 0 &&
             D_801E7530[0].unk01 != 14 && D_801E7530[0].unk01 != 19 && D_801E7530[0].unk01 != 24 &&
             D_801E7530[0].unk01 != 29 && D_801E7530[0].unk01 != 34 && D_801E7530[0].unk01 != 41 &&
             (D_802902D8.unkD8->unk188 != 0 || D_8029F978.unk2C == &D_802902D8) &&
             D_8028FBD8.unk1E == 0 && D_8029F468.unk00 == 0 &&
             (D_801EFCFC != 0 || D_8029F978.unkD8->unk188 != 0 ||
              ((D_8029F978.unk28 & 0x200000) && D_8029F978.unkD4->unk09 != 0)))) {
            D_801F8458[0] = 1;
            D_801F845C[D_801F8460++] = 1;
        } else {
            D_801F8458[0] = 0;
        }
        if (D_801E589C == 0 && (D_801E7530[0].unk01 < 0 || D_801E7530[0].unk01 >= 8)) {
            D_801F8458[1] = 1;
            D_801F845C[D_801F8460++] = 2;
        } else {
            D_801F8458[1] = 0;
        }
        D_801F845C[D_801F8460++] = 3;
        switch (D_801F8460) {
        case 2:
            D_801F8464 = 90;
            break;
        case 3:
            D_801F8464 = 80;
            break;
        case 4:
            D_801F8464 = 70;
            break;
        }
        D_801E7667 = 0;
        D_801EC7D2 = 1;
        D_801E7665 = 0;
        D_802AA828.unk0C = D_802AA828.unk10 = D_802AA720.unk0C = D_802AA720.unk10 = 0.0f;
        func_8014AB20(&D_802AA828);
        D_802AA720.unk18 = 0;
        D_802AA720.unk1C = 0;
        D_802AA828.unk18 = 0;
        D_802AA828.unk1C = 0;
        D_802AA828.unk23 = 200;
        D_802AA828.unk20 = 0;
        D_802AA828.unk21 = 200;
        D_802AA828.unk22 = 0;
        D_801E7664 = 0;
        D_801F844C = 0;
        D_801E7660 = 0.5f;
        for (p = D_802904D0.sentinel.unk00; p != &D_802904D0.sentinel; p = p->unk00) {
            if (p->unk54 != NULL && (p->unk54->unk14 == 0 || (D_80297BEC & 4))) {
                if (D_8028FBD8.unk508 == p) {
                    D_801F8448 = D_801F844C;
                }
                D_801F844C++;
            }
        }
        D_801F8450 = 0;
        D_801F8454 = D_8028FBD8.unk508;
    }
    if (D_801E765C > 6 && D_801E765C < 1000 && func_80128F0C() == 0 && D_801E7530[0].unk01 != 40 &&
        func_801BB710() != 0) {
        D_801E765C = 1000;
        if (D_801E7650 != NULL) {
            D_801E7650->unk8D &= ~8;
        }
        if (D_801E7654 != NULL) {
            D_801E7654->unk8D &= ~8;
        }
        D_801E7667 = 0;
    }
    if (D_801F8450 == 0) {
        if (D_801E7665 == 1 && D_801F844C >= 2 && D_801EAA44[D_801EAB24].unk11 != 2) {
            if (D_801FAA90[D_80202218].stickX >= 40) {
                func_801793DC(0xB4, 100, 0x80, 0x80);
                D_801F8448 = (D_801F8448 + 1) % D_801F844C;
                D_801F8450 = 5;
                p = &D_802904D0.sentinel;
                for (i = 0; i < D_801F8448 + 1; i++) {
                    for (p = p->unk00; p != &D_802904D0.sentinel; p = p->unk00) {
                        if (p->unk54 != NULL && (p->unk54->unk14 == 0 || (D_80297BEC & 4))) {
                            break;
                        }
                    }
                }
                D_801F8454 = p;
            }
            if (D_801FAA90[D_80202218].stickX < -39) {
                func_801793DC(0xB4, 100, 0x80, 0x80);
                D_801F8448 = (D_801F8448 + D_801F844C - 1) % D_801F844C;
                D_801F8450 = 5;
                p = &D_802904D0.sentinel;
                for (i = 0; i < D_801F8448 + 1; i++) {
                    for (p = p->unk00; p != &D_802904D0.sentinel; p = p->unk00) {
                        if (p->unk54 != NULL && (p->unk54->unk14 == 0 || (D_80297BEC & 4))) {
                            break;
                        }
                    }
                }
                D_801F8454 = p;
            }
        }
    }
    if (D_801F8450 > 0) {
        D_801F8450--;
    }
    if (D_801E765C < 6) {
        D_802AA720.unk0C += 26.0f;
        D_802AA720.unk10 += 18.0f;
        D_802AA720.unk18 += 0xE9;
        D_802AA720.unk1C += (D_801F8460 * 0x80 + 0x200) / 6;
        D_802AA828.unk0C += 26.0f;
        D_802AA828.unk10 += 18.0f;
        D_802AA828.unk18 += 0x3A5;
        D_802AA828.unk1C += (D_801F8460 * 0x80 + 0x200) * 4 / 6;
    } else if (D_801E765C < 12) {
        D_801E7664 += 0x2A;
        D_802AA720.unk0C = 160.0f;
        D_802AA720.unk10 = 110.0f;
        D_802AA720.unk18 = 0x578;
        D_802AA720.unk1C = D_801F8460 * 0x80 + 0x200;
        D_802AA828.unk0C = 160.0f;
        D_802AA828.unk10 = 110.0f;
        D_802AA828.unk18 = 0x15E0;
        D_802AA828.unk1C = (D_801F8460 * 0x80 + 0x200) * 4;
    }
    y = D_801F8464;
    func_80145680(0);
    func_801469E4(0xA0, y, 0xFF, 0xFF, 0xFF, D_801E7664, 1.0f, 1.0f, 1, D_801EAB48[D_801E7530[0].unk56], 1);
    func_80145680(1);
    y += 30;
    if (D_801E7665 == 0 && !(D_80201004 & 4)) {
        alpha = D_801E7664 >> 1;
    } else {
        alpha = D_801E7664;
    }
    func_801469E4(0xA0, y, 0xFF, 0xFF, 0xFF, alpha, (D_801E7665 == 0) ? 1.0f : 0.8f,
                  (D_801E7665 == 0) ? 1.0f : 0.8f, 1, D_801EACE4[0][D_801E7530[0].unk56], 1);
    y += 20;
    if (D_801F8458[0] != 0) {
        if (D_801F845C[D_801E7665] == 1 && !(D_80201004 & 4)) {
            alpha = D_801E7664 >> 1;
        } else {
            alpha = D_801E7664;
        }
        k = (D_801EAA44[D_801EAB24].unk11 == 2) ? 4 : 1;
        if (D_801F844C >= 2 && k == 1) {
            sprintf(buf, "%s %d/%d", D_801EACE4[1][D_801E7530[0].unk56], D_801F8448 + 1, D_801F844C);
        } else {
            sprintf(buf, "%s", D_801EACE4[k][D_801E7530[0].unk56]);
        }
        func_801469E4(0xA0, y, 0xFF, 0xFF, 0xFF, alpha, (D_801F845C[D_801E7665] == 1) ? 1.0f : 0.8f,
                      (D_801F845C[D_801E7665] == 1) ? 1.0f : 0.8f, 1, buf, 1);
        y += 20;
    }
    if (D_801F8458[1] != 0) {
        if (D_801F845C[D_801E7665] == 2 && !(D_80201004 & 4)) {
            alpha = D_801E7664 >> 1;
        } else {
            alpha = D_801E7664;
        }
        if (D_801EAA44[D_801EAB24].unk11 == 2) {
            func_801469E4(0xA0, y, 0xFF, 0xFF, 0xFF, alpha, (D_801F845C[D_801E7665] == 2) ? 1.0f : 0.8f,
                          (D_801F845C[D_801E7665] == 2) ? 1.0f : 0.8f, 1, D_801EADC8[D_801E7530[0].unk56],
                          1);
        } else {
            func_801469E4(0xA0, y, 0xFF, 0xFF, 0xFF, alpha, (D_801F845C[D_801E7665] == 2) ? 1.0f : 0.8f,
                          (D_801F845C[D_801E7665] == 2) ? 1.0f : 0.8f, 1,
                          D_801EACE4[2][D_801E7530[0].unk56], 1);
        }
        y += 20;
    }
    if (D_801F845C[D_801E7665] == 3 && !(D_80201004 & 4)) {
        alpha = D_801E7664 >> 1;
    } else {
        alpha = D_801E7664;
    }
    func_801469E4(0xA0, y, 0xFF, 0xFF, 0xFF, alpha, (D_801F845C[D_801E7665] == 3) ? 1.0f : 0.8f,
                  (D_801F845C[D_801E7665] == 3) ? 1.0f : 0.8f, 1, D_801EACE4[3][D_801E7530[0].unk56], 1);
    if (D_801FAA90[D_80202218].unk036[3] != 0 && D_801E765C > 12 && D_801E765C < 1000) {
        D_801E765C = 1000;
        D_801E7667 = 0;
        if (D_801E7650 != NULL) {
            D_801E7650->unk8D &= ~8;
        }
        if (D_801E7654 != NULL) {
            D_801E7654->unk8D &= ~8;
        }
    }
    if (D_801FAA90[D_80202218].unk036[0] != 0 && D_801E765C > 12 && D_801E765C < 1000) {
        func_801793DC(0xB5, 100, 0x80, 0x80);
        D_801FAA90[D_80202218].unk060[0] = 1;
        D_801E7666 = 0;
        D_801FAA90[D_80202218].unk0E0[0] = 99999;
        switch (D_801F845C[D_801E7665]) {
        case 0:
            D_801E765C = 1000;
            break;
        case 1:
            if (D_801EAA44[D_801EAB24].unk11 == 2) {
                if (D_801E7667 != 0) {
                    if (D_801E7667 == 1) {
                        D_801E765C = 1000;
                        D_80290188[2] = D_801E7500[D_801EAA44[D_801EAB24].unk11].unk00;
                        D_80290188[3] = 3;
                        func_80128DF8(0x18, 1, 0);
                        D_80299398 = 0;
                        D_80290188[0] = 0;
                        D_801E7667 = 0;
                    } else {
                        D_801E7667 = 0;
                        if (D_801E7650 != NULL) {
                            D_801E7650->unk8D &= ~8;
                        }
                        if (D_801E7654 != NULL) {
                            D_801E7654->unk8D &= ~8;
                        }
                    }
                } else {
                    D_801E7650 = func_8014E9F4(120, y - 40, 0.0f, 0.0f, 4, 1);
                    D_801E7654 = func_8014E9F4(200, y - 40, 0.0f, 0.0f, 5, 1);
                    D_801E7667 = 1;
                }
            } else {
                D_8028FBD8.unk508 = D_801F8454;
                D_8028FBD8.unk508->unk54->unk02 = 0x41;
                if (D_801F8454->unk54->unk14 != 0) {
                    D_801F8454->unk54->unk04 = D_801F8454->act.unk34;
                    D_801F8454->unk54->unk04.z += 100.0f;
                }
                D_801E765C = 1000;
            }
            break;
        case 2:
            if (D_801E7667 != 0) {
                if (D_801E7667 == 1) {
                    D_801E765C = 1000;
                    func_80128DF8(0xD, 1, 0);
                    D_80290188[3] = 3;
                    D_801E7667 = 0;
                } else {
                    D_801E7667 = 0;
                    if (D_801E7650 != NULL) {
                        D_801E7650->unk8D &= ~8;
                    }
                    if (D_801E7654 != NULL) {
                        D_801E7654->unk8D &= ~8;
                    }
                }
            } else {
                D_801E7650 = func_8014E9F4(120, y - 20, 0.0f, 0.0f, 4, 1);
                D_801E7654 = func_8014E9F4(200, y - 20, 0.0f, 0.0f, 5, 1);
                D_801E7667 = 1;
            }
            break;
        case 3:
            if (D_801E7667 != 0) {
                if (D_801E7667 == 1) {
                    D_801E765C = 1000;
                    func_80128DF8(0xF, 1, 0);
                    D_801E765C = 0;
                    D_801EC7D3 = 0;
                    D_801EC7D2 = 0;
                    D_801E7667 = 0;
                    D_802004E0 = 0;
                    D_801E747C = 0;
                    return;
                } else {
                    D_801E7667 = 0;
                    if (D_801E7650 != NULL) {
                        D_801E7650->unk8D &= ~8;
                    }
                    if (D_801E7654 != NULL) {
                        D_801E7654->unk8D &= ~8;
                    }
                }
            } else {
                D_801E7650 = func_8014E9F4(100, y, 0.0f, 0.0f, 4, 1);
                D_801E7654 = func_8014E9F4(220, y, 0.0f, 0.0f, 5, 1);
                D_801E7667 = 1;
            }
            break;
        }
    }
    if (!(D_801E765C >= 100 && D_801E765C < 1000)) {
        D_801E765C++;
    }
    if (D_801E765C >= 1000 && D_801E765C < 1007) {
        D_801E7664 -= 0x2A;
    }
    if (D_801E765C >= 1007) {
        D_802AA720.unk0C += 26.0f;
        D_802AA720.unk10 += 20.0f;
        D_802AA720.unk18 -= 0xE9;
        D_802AA720.unk1C -= (D_801F8460 * 0x80 + 0x200) / 6;
        D_802AA828.unk0C += 26.0f;
        D_802AA828.unk10 += 20.0f;
        D_802AA828.unk18 -= 0x3A5;
        D_802AA828.unk1C -= (D_801F8460 * 0x80 + 0x200) * 4 / 6;
        D_801E7664 = 0;
        D_801F21A1 = 0;
        func_8012C2B0(D_801F2198, 0xFF, 8);
    }
    if (D_801E765C == 1012) {
        D_801EC7D3 = 0;
        D_801EC7D2 = 0;
        func_8014AAB8(&D_802AA720);
        func_8014AAB8(&D_802AA828);
        D_801E765C = 0;
    }
    if (D_801E7667 == 0) {
        if (D_801FAA90[D_80202218].stickY > 50) {
            if (D_801E7666 == 0) {
                if (D_801E7665 != 0) {
                    D_801E7665--;
                    func_801793DC(0xB3, 100, 0x80, 0x80);
                }
            }
            D_801E7666 = 1;
        } else if (D_801FAA90[D_80202218].stickY < -50) {
            if (D_801E7666 == 0) {
                if (D_801E7665 < D_801F8460 - 1) {
                    D_801E7665++;
                    func_801793DC(0xB3, 100, 0x80, 0x80);
                }
            }
            D_801E7666 = 1;
        } else {
            D_801E7666 = 0;
        }
    } else {
        if (D_801E7650 != NULL) {
            D_801E7650->unk10 = y + func_80149724(1.0f, D_80201004 / 2, 0) * 6.0f;
        }
        if (D_801E7654 != NULL) {
            D_801E7654->unk10 = y + func_80149724(1.0f, D_80201004 / 2, 0) * 6.0f;
        }
        if (D_801F845C[D_801E7665] == 2) {
            if (D_801E7650 != NULL) {
                D_801E7650->unk10 -= 20.0f;
            }
            if (D_801E7654 != NULL) {
                D_801E7654->unk10 -= 20.0f;
            }
        }
        if (D_801F845C[D_801E7665] == 1) {
            if (D_801E7650 != NULL) {
                D_801E7650->unk10 -= 40.0f;
            }
            if (D_801E7654 != NULL) {
                D_801E7654->unk10 -= 40.0f;
            }
        }
        if (D_801E7667 == 2) {
            if (D_801E7650 != NULL) {
                D_801E7650->unk0C = 400.0f;
            }
            if (D_801E7654 != NULL) {
                D_801E7654->unk0C = 220.0f;
            }
        }
        if (D_801E7667 == 1) {
            if (D_801E7650 != NULL) {
                D_801E7650->unk0C = 220.0f;
            }
            if (D_801E7654 != NULL) {
                D_801E7654->unk0C = 400.0f;
            }
        }
        if ((D_801FAA90[D_80202218].stickX > 50 || D_801FAA90[D_80202218].stickY < -50) &&
            D_801E7667 == 1) {
            D_801E7667 = 2;
            func_801793DC(0xB3, 100, 0x80, 0x80);
        }
        if ((D_801FAA90[D_80202218].stickX < -50 || D_801FAA90[D_80202218].stickY > 50) &&
            D_801E7667 == 2) {
            D_801E7667 = 1;
            func_801793DC(0xB3, 100, 0x80, 0x80);
        }
    }
    func_80145680(0);
}

/* End-of-level bookkeeping: beat the level's best time if the run counts,
 * mark the level (and its no-death variant) complete in the save slot, then
 * roll the run counters and commit. */
s32 func_8012801C(void) {
    s32 ret;

    ret = 0;
    if (D_801F94CC < D_801E6790[D_801E6910[D_801E7530[0].unk02].unk2C].score) {
        if (D_801E7530[0].unk54 & 2) {
            D_801E6790[D_801E6910[D_801E7530[0].unk02].unk2C].score = D_801F94CC;
            D_801E6790[D_801E6910[D_801E7530[0].unk02].unk2C].name[0] = D_801FA9A8[0];
            D_801E6790[D_801E6910[D_801E7530[0].unk02].unk2C].name[1] = D_801FA9A8[1];
            D_801E6790[D_801E6910[D_801E7530[0].unk02].unk2C].name[2] = D_801FA9A8[2];
        }
    }
    if (D_801E7530[0].unk54 & 2) {
        D_801EAA44[D_801EAB24].unk04 |= 1 << D_801E6910[D_801E7530[0].unk02].unk2C;
        if (D_80290188[1] >= D_80299394[1] && D_80299394[1] > 0) {
            D_801EAA44[D_801EAB24].unk08 |= 1 << D_801E6910[D_801E7530[0].unk02].unk2C;
            ret = 1;
        }
    }
    D_80299394[0] = D_80299394[1];
    D_80299394[1] = 0;
    D_801EAA44[D_801EAB24].unk0C = D_80290188[0] + D_80290188[1] * 10;
    func_801335A8(ret);
    func_80132C04();
    func_80132B5C();
    func_80132DA8();
    return ret;
}

/* The language/mode select screen. Three things are pinned:
 *
 * The 22 init calls are func_8011FD80, `__inline` above (written out, as
 * this function used to have them, the bytes are the same).
 *
 * The D_8028F350 drain is the inlined helper, not a written-out loop -- the
 * four words `lui`/`lw %lo` plus a separate `la` are the open-coded
 * signature, and the inline's own `n` is why cc1 reports vars=0x18 with `n`
 * at 0x10($sp) and `mode` at 0x18($sp).
 *
 * `if (D_801E766A == 0) { ... } else { D_801E766A--; }` is that way round.
 * The natural `if (!= 0) decrement; else ...` lays the decrement arm inline
 * where the ROM has it last: 184/212 against 212/212, the whole difference
 * being `bnez` for `beqz` at 0x80128574 and 28 words of downstream layout.
 *
 * `mode = 6` genuinely appears twice. Both stores are in the ROM -- one in
 * the first branch's delay slot at 0x801282DC and one at 0x801284E0 -- and
 * the first is dead on every path but cannot be deleted because `mode`'s
 * address escapes to func_8010F9C0.
 *
 * D_801FAA90[D_80202218] is written out at each use rather than cached in a
 * local: that is what re-loads D_80202218 and re-computes the 400x index
 * after the `mode = 4` store, which is what the ROM does. */
void func_801282BC(void) {
    s32 mode;

    mode = 6;
    if (D_801E747C == 0) {
        D_80201004 = 0;
        D_802004E0 = 0;
        func_8011FD80();
        D_8028F9C8.unk100 = &D_801ED3C4;
        func_8011D88C(1);
        D_801ED400.enable = 0;
        func_8014D548();
    }
    if (D_802004E0 >= 0x1A) {
        func_80155AE4("u3dtg");
    }
    func_80125040();
    if (D_801E747C == 0) {
        D_801E7668 = D_801EC7DE;
        D_801EC7E0 = 0x2D;
        D_801EC7DE = 0x2D;
        D_801ED400.r = 0x82;
        D_801ED400.g = 0x82;
        D_801ED400.b = 0xC8;
        D_801ED400.enable = 1;
        D_801EC7DA = 0x9C4;
        func_8014F510(0);
        drainSceneList();
        func_8014D548();
        func_80145680(1);
    }
    D_801E747C = D_801E747C + 1;
    if (D_801EC7D8 == 0) {
        mode = 6;
        if (D_801FAA90[D_80202218].unk036[0] != 0 || D_801FAA90[D_80202218].unk036[1] != 0 ||
            D_801FAA90[D_80202218].unk036[3] != 0) {
            mode = 4;
        }
        if (D_801FAA90[D_80202218].unk036[2] != 0) {
            mode = 5;
        }
        if (D_801E766A == 0) {
            if (D_801FAA90[D_80202218].stickY != 0) {
                if (abs(D_801FAA90[D_80202218].stickY) >= 0x29) {
                    D_801E766A = 2;
                }
                if (D_801FAA90[D_80202218].stickY >= 0x29) {
                    mode = 1;
                } else if (D_801FAA90[D_80202218].stickY < -0x28) {
                    mode = 0;
                }
            }
        } else {
            D_801E766A = D_801E766A - 1;
        }
        func_8010F9C0(&mode);
    }
}



/* The language select screen (three flags; D_801E7530[0].unk56 is the
 * language). With osTvType non-zero it picks language 0 and leaves at once.
 * Otherwise the first tick loads the three flag models and the backdrop;
 * left/right move the selection with a five-tick repeat delay; the selected
 * flag swings (func_80149724) and the others ease their z rotation back to 0
 * by at most 0.1 a tick, the short way round; a press, or 400 ticks, starts
 * the ten-tick exit.
 *
 * Matched at the first build, so little here was decided by exclusion:
 *  - the stick is Pad190's x, at +0 of the record based at 0x801FAA90 (lh at
 *    0x8012892C). That is what re-based this file's Pad190 from 0x801FAA92.
 *  - the easing is `x = x -/+ MIN(f() / 2.0f, 0.1)` with the macro's double
 *    evaluation: the ROM calls func_8014944C in the test and again in the
 *    taken arm (0x80128B38, 0x80128B98), loads x once ahead of the compare
 *    and has the add/sub in both arms. Cross-jumping merges the four
 *    statements into the two tails at 0x80128B14 and 0x80128B94.
 *  - `a` is a local: with D_80269F40[i]->unk78.z written out at each use the
 *    function is 466 words for 458 (the pointer is reloaded behind each call).
 *  - the quaternion loop has a counter of its own (`j`, $s0 at 0x80128BD0);
 *    reusing `i` puts it in $s2 (451/458).
 *  - the frame's 0x18 untouched bytes at 0x30($sp) are cc1's own temporaries;
 *    they are there without any declaration. */
void func_8012860C(void) {
    s32 i;
    s32 j;
    Actor *a;

    if (D_80000300 != 0) {
        D_801E7530[0].unk56 = 0;
        D_801E7530[0].unk00 = 1;
        D_80201004 = 0;
        D_802004E0 = 0;
        func_8012BEE0();
        return;
    }
    if (D_802004E0 == 0) {
        D_801E7678 = 0;
        D_801E7530[0].unk56 = 0;
        func_80155A44("sellang");
        func_8014F510(0);
        func_8014F510(2);
        func_8014E760();
        func_8014D548();
        func_80150EA4(0x46);
        func_8010EEF8("flaguk.ndo", 400.0f, -200.0f, 1000.0f, 0.0f, 3.141592654f, 0.0f, 1.6f, 1.6f, 1.6f, 0xFF);
        func_8010EEF8("flagfr.ndo", 100.0f, -200.0f, 1000.0f, 0.0f, 3.141592654f, 0.0f, 1.6f, 1.6f, 1.6f, 0xFF);
        func_8010EEF8("flagge.ndo", -200.0f, -200.0f, 1000.0f, 0.0f, 3.141592654f, 0.0f, 1.6f, 1.6f, 1.6f, 0xFF);
        for (i = 0; i < 3; i++) {
            func_80142700(D_80269F40[i], 4);
            D_80269F40[i]->unkBC.x = 1.6f;
            D_80269F40[i]->unkBC.y = 1.6f;
            D_80269F40[i]->unkBC.z = 1.6f;
            func_80133998(D_80269F40[i], 0, 1, 0, 0);
            D_80269F40[i]->unkDC->unk4C = i * 10;
        }
        D_801F6098 = func_8013FCDC(0x70, 1, "Backdrop");
        D_801F6098->unk6C = D_801F6098->unk6D = D_801F6098->unk6E = D_801F6098->unk6F = 0xFF;
        func_8014AA20(D_801F6098);
        func_8014FCF8(&D_801F6098->unk48, func_80139CA0("backgr.bmp"), 1);
        D_801F6098->unk58 = 0x400;
        D_801F6098->unk5A = 0x400;
        D_801ED400.r = 0;
        D_801ED400.g = 0;
        D_801ED400.b = 0;
        func_80155AE4("sellang");
        func_801C066C(1, 22000);
    }
    func_8014ED2C();
    if (D_801E7678 < 1000) {
        if (D_802004E0 > 400 || func_801399EC(D_80202218) != 0) {
            D_801E7678 = 1000;
            func_8014D4D0();
            func_801793DC(0xD8, 0x80, 0x78, 0x78);
        }
    }
    if (D_801FAA90[D_80202218].stickX >= 51) {
        if (D_801E7674 == 0) {
            D_801E7674 = 5;
            if (D_801E7530[0].unk56 < 2) {
                D_801E7530[0].unk56++;
                func_801793DC(0xD4, 0x80, 0x78, 0x78);
            }
        }
    } else if (D_801FAA90[D_80202218].stickX < -50) {
        if (D_801E7674 == 0) {
            D_801E7674 = 5;
            if (D_801E7530[0].unk56 > 0) {
                D_801E7530[0].unk56--;
                func_801793DC(0xD4, 0x80, 0x78, 0x78);
            }
        }
    } else {
        D_801E7674 = 0;
    }
    if (D_801E7674 != 0) {
        D_801E7674--;
    }
    for (i = 0; i < 3; i++) {
        if (i == D_801E7530[0].unk56) {
            D_80269F40[i]->unk26 = 100;
            D_80269F40[i]->unk78.z = func_80149724(D_801E766C, D_802004E0, 0) / D_801E7670;
        } else {
            D_80269F40[i]->unk26 = 50;
            a = D_80269F40[i];
            if (func_8014944C(a->unk78.z, 0.0f) <= 0.01) {
                a->unk78.z = 0.0f;
            } else if (a->unk78.z < 0.0f) {
                if (-a->unk78.z > 3.141592654) {
                    a->unk78.z = a->unk78.z - MIN(func_8014944C(a->unk78.z, 0.0f) / 2.0f, 0.1);
                } else {
                    a->unk78.z = a->unk78.z + MIN(func_8014944C(a->unk78.z, 0.0f) / 2.0f, 0.1);
                }
            } else if (a->unk78.z > 0.0f) {
                if (a->unk78.z > 3.141592654) {
                    a->unk78.z = a->unk78.z + MIN(func_8014944C(a->unk78.z, 0.0f) / 2.0f, 0.1);
                } else {
                    a->unk78.z = a->unk78.z - MIN(func_8014944C(a->unk78.z, 0.0f) / 2.0f, 0.1);
                }
            }
        }
    }
    for (j = 0; j < D_801EC860; j++) {
        func_8015C350(&D_80269F40[j]->unk9C, &D_80269F40[j]->unk78.x);
    }
    D_802004E0++;
    D_80201004++;
    if (D_801E7678 < 100 || D_801E7678 >= 1000) {
        D_801E7678++;
    }
    if (D_801E7678 == 1010 || D_801EC749 == 0) {
        if (D_80000300 != 0) {
            D_801E7530[0].unk56 = 0;
        }
        for (i = 0; i < 3; i++) {
            func_8014AAB8(&D_801F9370[i]);
        }
        func_8010F94C();
        func_8011CAF8();
        func_80141720(&D_801F6098);
        D_801E7530[0].unk00 = 1;
        D_80201004 = 0;
        D_802004E0 = 0;
        func_8012BEE0();
    }
}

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
        shift = (D_801E7530[0].unk03 - 1) * 5;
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

/* Ends a run. `(f32)D_80290198` is an explicit cast: the ROM does cvt.s.w
 * then cvt.d.s, where `int / double` would be a single cvt.d.w. The two
 * divisors really are typed differently -- div.d against the 60Hz frame time
 * and div.s against 20.0f -- so one is a double literal and the other an
 * f32. The single `swc1` at the merge is jump.c cross-jumping the two arms'
 * identical two-word tails, so the if/else with a store per arm is right and
 * a ternary is not needed. `|= 2` and `|= 3` are indistinguishable here,
 * since combine folds (x|1)|2 to ori x,3. */
void func_80128DF8(s32 arg0, s32 arg1, s32 arg2) {
    if ((D_801E7530[0].unk54 & 1) == 0 || arg0 == 15) {
        D_801E7530[0].unk54 |= 1;
        if (arg2 != 0) {
            D_801E7530[0].unk54 |= 2;
        }
        D_801E7530[0].unk11 = arg0;
        if (D_801E7530[0].unk0E == 0) {
            func_8014D4D0();
        }
        D_801E746C = 0;
        if (D_80000300 == 0) {
            D_801F94CC = (f32)D_80290188[4] / 16.666666666666668;
        } else {
            D_801F94CC = (f32)D_80290188[4] / 20.0f;
        }
        if (arg1 != 0) {
            D_801EC7D2 = 1;
        }
        if (arg0 == 15) {
            func_8012A77C(D_80290188[0]);
        }
    }
}

/* The single result variable is required, not cosmetic: the ROM initialises
 * $a1 with `addu $a1,$zero,$zero` in the first branch's delay slot and
 * returns it with `addu $v0,$a1,$zero`. Spelled with `return 1` / `return 0`
 * the same logic scores 18/26 -- it puts the constant in $v0 at each exit and
 * emits `bnez` with a bare nop where the ROM has `bnel`. The six constants
 * are far enough apart that fold's build_range_check finds nothing to merge,
 * which is why one `||` chain survives here as six separate compares. */
s32 func_80128F0C(void) {
    s32 ret = 0;

    if (D_801E7530[0].unk01 == 0xE || D_801E7530[0].unk01 == 0x13 || D_801E7530[0].unk01 == 0x18 ||
        D_801E7530[0].unk01 == 0x1D || D_801E7530[0].unk01 == 0x22 || D_801E7530[0].unk01 == 0x29) {
        ret = 1;
    }
    return ret;
}



/* The ending's own state: the wizard's fireball (a NodeM from
 * func_801AA5BC) and where it circles, the backdrop it fades to, the fade
 * counter, the frame of the throw and the fireball's speeds. All reached
 * only by func_80128F74. D_8028D7E0 is the level's own fog
 * (src/code_801B4010.c). */
extern NodeM *D_801F8468;
extern Vec3f  D_801F846C;
extern ObjC  *D_801F8478;
extern Fog    D_8028D7E0;
extern s16    D_801E767C;
extern f32    D_801E7680;
extern f32    D_801E7684;
extern f32    D_801E7688;
extern s32    D_801E768C;
void func_801A41B4(Vec3f *arg0, Vec3f *arg1, s16 arg2, f32 arg3, f32 arg4);
void func_801B70F8(Vec3f *pos, s32 arg1, f32 arg2, f32 arg3);
void func_801A96A8(NodeM *b, s32 arg1, s32 arg2);
void func_801AE348(Vec3f *pos);
void func_801499EC(Vec3f *dst, Vec3f *src, Quat *q);

/* The ending, one call a frame, keyed on the animation time `t` of the first
 * actor in the list (its ActAnim.unk4C). When that animation reports done
 * the screen whites out over three calls, every actor but the scene's is
 * dropped to y = -8000, the "wizend2" backdrop replaces the scene and fades
 * in; when it is opaque D_801E7468 hands over to the summary screen
 * (func_801230A8). Before that: sparks along the staff (t in 200..260,
 * 450..500 and below 200), a flash at 428, the fireball thrown at frame
 * D_801E767C and steered round D_801E76B0's first joint until it comes
 * within D_801E7684, and smoke shrunk by 0.6 from 520 to 570.
 *
 * Matched at the first build. What the ROM shows that the source follows:
 *  - `t` is a local: $f22 across every call from 0x80129204.
 *  - the three range tests on constants are `a && b` (two flags and an
 *    `and`, 0x80129208..0x80129238); the one against the s16 D_801E767C is
 *    two branches by itself (0x80129418, 0x80129430).
 *  - the alpha is `MIN(n * 30, 0xFF)` (beql with the 0xFF in the slot).
 *  - `(f32)p->unk114 * 0.6` with the cast: cvt.s.w then cvt.d.s; the u16
 *    targets take the unsigned conversion (the 2147483648.0 at 0x80101800
 *    and 0x80101810), the s16 ones a bare trunc.w.d.
 *  - the scene list's drain is drainSceneList(): the four-word head at
 *    0x801290E4 and the slot at 0x38($sp).
 *  - sp28 is a Quat: its w (0x34($sp)) is the angle func_801499EC turns
 *    sp18 by.
 * The read of D_8026A148.sentinel.unk00->unkDC at 0x801291F8 is reached with a
 * null head when the list is empty; the test above it guards only the
 * white-out (the ROM: `beqz $v0` at 0x80129194 lands on the `lw 0xDC($v0)`).
 *
 * func_80147000: seven calls, all with integer constants (30, 9, 19). */
void func_80128F74(void) {
    Vec3f sp18;
    Quat sp28;
    Actor *a;
    Rec120 *pcl;
    f32 t;
    s32 i;

    if (D_801E7468 != 0) {
        func_801230A8();
        return;
    }
    if (D_802004E0 == 1) {
        D_801F8468 = NULL;
        D_801E768C = 0;
    }
    if (D_801E768C != 0) {
        D_801E768C++;
        if (D_801E768C < 4) {
            D_801ED400.r = D_801ED400.g = D_801ED400.b = 0xFF;
            D_8028D7E0.r = D_8028D7E0.g = D_8028D7E0.b = 0xFF;
            for (a = D_8026A148.sentinel.unk00; a != &D_8026A148.sentinel; a = a->unk00) {
                if (a != &D_8028F8E0) {
                    a->unk34.y = -8000.0f;
                }
            }
            D_802892D8.head.next->unk10 = -8000.0f;
            D_801F8478 = func_8013FCDC(0x70, 1, "Backdrop");
            func_8014FCF8(&D_801F8478->unk48, func_80139CA0("wizend2.bmp"), 1);
            D_801F8478->unk6C = D_801F8478->unk6D = D_801F8478->unk6E = 0xFF;
            D_801F8478->unk58 = 0x400;
            D_801F8478->unk5A = 0x400;
            drainSceneList();
            func_8014AA20(D_801F8478);
        }
        D_801F8478->unk6F = MIN(D_801E768C * 30, 0xFF);
        if (D_801F8478->unk6F == 0xFF) {
            D_801E7468 = 1;
            D_801E768C = 0;
        }
        return;
    }
    if (D_8026A148.sentinel.unk00 != NULL && D_8026A148.sentinel.unk00->unkDC != NULL &&
        D_8026A148.sentinel.unk00->unkDC->unk04 != 0) {
        D_801E768C = 1;
        D_801ED400.r = D_801ED400.g = D_801ED400.b = 0xFF;
        D_8028D7E0.r = D_8028D7E0.g = D_8028D7E0.b = 0xFF;
    }
    t = D_8026A148.sentinel.unk00->unkDC->unk4C;
    if (t > 200.0f && t < 260.0f) {
        VSUB(&sp18, &D_801E76B0[0].unk0C, &D_801E76B0[0].unk00);
        if (func_80147000(30) < 20) {
            func_801A41B4(&D_801E76B0[0].unk00, &sp18, 6, 3.0f, 2.0f);
        } else {
            func_801A41B4(&D_801E76B0[0].unk00, &sp18, 0x11, 2.0f, 1.5f);
        }
    }
    if (t >= 428.0f && t < 429.0f) {
        func_801B70F8(&D_801E76B0[0].unk00, 4, 0.0f, 2.0f);
    }
    if (t > 450.0f && t < 500.0f) {
        if (D_802004E0 & 1) {
            sp18 = D_801E76B0[0].unk00;
            sp18.y -= 14.0f;
            sp18.x += func_80147000(9) - 4;
            sp18.z += func_80147000(9) - 4;
            func_801B66D4(0, &sp18, &D_801ED3C4, 0, 0);
        }
    }
    if (t >= D_801E767C && t < D_801E767C + 1) {
        func_8014D61C(0xFF, 0xFF, 0, 0xFF, -30);
        D_801F8468 = func_801AA5BC(7);
        D_801F8468->unk3C = D_801E76B0[1].unk00;
        VSUB(&D_801F8468->unk60, &D_801E76B0[0].unk00, &D_801F8468->unk3C);
        func_80149568(&D_801F8468->unk60);
        VSCALE(&D_801F8468->unk60, 7.0f);
        func_801A96A8(D_801F8468, 0, 0);
        D_801F8468->unk109 = 0xFF;
        D_801F8468->unk10A = 0x32;
        D_801F8468->unk10B = 0x32;
        func_801A8E54(D_801F8468);
        VADD(&sp18, &D_801F8468->unk3C, &D_801F8468->unk60);
        func_801AE348(&sp18);
        D_801F8468->unk60.x = D_801F8468->unk60.y = D_801F8468->unk60.z = 0.0f;
        D_801F846C = D_801F8468->unk3C;
    }
    if (D_801F8468 != NULL) {
        VSUB(&sp28, &D_801E76B0[0].unk00, &D_801F846C);
        if (VEC_LEN(&sp28) < D_801E7684) {
            func_801B66D4(0xF, &D_801F8468->unk3C, &D_801ED3C4, 0, 0);
            func_801B7764(&D_801F8468->unk3C, 5, 0x13);
            func_801A8EF8(D_801F8468);
            D_801F8468 = NULL;
        } else {
            func_80149568(&sp28);
            sp28.w = D_802004E0 / D_801E7680;
            sp18.x = 6.0f;
            sp18.y = 0.0f;
            sp18.z = 0.0f;
            func_801499EC(&sp18, &sp18, &sp28);
            VSCALE(&sp28, D_801E7684);
            VADD(&D_801F846C, &D_801F846C, &sp28);
            VADD(&D_801F8468->unk3C, &D_801F846C, &sp18);
        }
    }
    if (t > 520.0f && t < 570.0f) {
        if ((D_802004E0 & 1) == 0) {
            if (t < 555.0f) {
                sp18.x = (func_80147000(9) - 4) / 5.0f;
                sp18.y = 2.0f;
                sp18.z = (func_80147000(9) - 4) / 5.0f;
            } else {
                sp18.x = -1.5f;
                sp18.y = 0.2f;
                sp18.z = (func_80147000(9) - 4) / 7.0f;
            }
            pcl = func_801B66D4(1, &D_801E76B0[1].unk00, &sp18, 0, 0);
            if (pcl != NULL) {
                pcl->act.unk34.y += D_801E7688;
                pcl->unkF8 += D_801E7688;
                pcl->unk114 = (f32)pcl->unk114 * 0.6;
                pcl->unk116 = (f32)pcl->unk116 * 0.6;
                pcl->unk100 = (f32)pcl->unk100 * 0.6;
                pcl->unk102 = (f32)pcl->unk102 * 0.6;
                pcl->unk105 = 0xFF;
                pcl->unk106 = 0xFF;
                pcl->unk107 = 0xFF;
                pcl->unk108 = 0xFF;
                pcl->unk112 = 0xFF;
                pcl->unk113 = 0x40;
            }
        }
    }
    if (t < 200.0f) {
        for (i = 2; i < 9; i++) {
            if (D_802004E0 & 1) {
                sp18.x = D_801E76B0[i].unk00.x + func_80147000(19) - 9.0f;
                sp18.y = D_801E76B0[i].unk00.y + func_80147000(19) - 9.0f;
                sp18.z = D_801E76B0[i].unk00.z + func_80147000(19) - 9.0f;
                func_801B66D4(10, &sp18, &D_801ED3C4, 0, 0);
            }
        }
    }
}


/* The hub cutscene's captions: the animation frame each goes up on and how
 * long it stays, ended by a zero frame; D_801EAC68 has the three languages'
 * text for each. Rgb is src/code_8014A5C0.c's 8-byte palette entry
 * (D_801F19C0); the three bytes at 0x801E76A0 are read the same way. */
typedef struct Caption {
    /* 0x00 */ s16 unk00;
    /* 0x02 */ s16 unk02;
} Caption;

typedef struct Rgb {
    /* 0x00 */ u8 r;
    /* 0x01 */ u8 g;
    /* 0x02 */ u8 b;
    /* 0x03 */ u8 pad03[5];
} Rgb; /* 0x08 */

extern Caption D_801E743C[];
extern char   *D_801EAC68[][3];
extern Entry  *D_801F847C;
extern NodeM  *D_801F8480[3];
extern s32     D_801F848C;
extern s16     D_801E76A4;
extern Rgb     D_801E76A0;
extern s32     D_801E7690;
extern s32     D_801E7694;
extern f32     D_801E7698;
extern u8      D_802988B8;
extern u8      D_802988B9;
extern u8      D_802988BA;
extern Rgb     D_801F19C0[];
s32  func_801A2944(f32 x, Actor *a);
void func_801B7344(Vec3f *a, s32 b, f32 c);

/* The hub's cutscene (the one that swaps in "hubevil.bmp"), one call a
 * frame, keyed on the frame counter D_802004E0 and on the animation of the
 * first actor in the list (func_801A2944 answers "did it reach frame x this
 * tick"): captions from D_801E743C, flashes at 777..779, the fog and the
 * backdrop changed at 779, smoke between 0x152 and 0x1A4, a burst of twelve
 * at 0x1BD, the lights dimmed by D_801E7698 a frame between D_801E7690 and
 * D_801E7694, three fireballs at 831, 841 and 851 (released at 0x36C), and
 * sparks along joints 3..9.
 *
 * What the ROM decided:
 *  - the two smoke sizes are `(D_802004E0 * 3 - K + func_80147000(0x38)) / 2`
 *    in that order of terms. Five orders were built: with the call first, or
 *    the constant last, fold moves the constant onto the other operand
 *    (767..777/783).
 *  - 0x802991A8, the list of scrolling textures, is a member of the object
 *    at 0x802991A0: `lw $a0,0x8($v1)` at 0x8012A1A0 with $v1 = &D_802991A0.
 *    As a symbol of its own it is 745/783.
 *  - the colour statements are chains ending in the D_802988B8.. scalar
 *    (stored first), and the list's are `unk20 = unk2C = v` (0x2C stored
 *    first).
 *  - `if (--D_801E76A4 == 0)`: the decremented value is tested in the
 *    register it was stored from (0x80129BA0..0x80129BAC).
 *  - the three-fireball block re-reads D_801F8480[D_801F848C] at every use;
 *    the ROM reloads the pointer behind each float store (0x8012A4C4,
 *    0x8012A4D8, 0x8012A4EC, ...).
 *  - `a` is read once, at the top, and kept ($s5 from 0x80129B0C).
 * Byte-identical either way: the last test as two nested `if`s; the vector
 * macros against direct members.
 *
 * The frame has 0x18 untouched bytes at 0x40($sp); they are there without any
 * declaration (slots cc1 allocates itself).
 *
 * func_80147000: twenty calls, all with integer constants. */
void func_80129AFC(void) {
    Vec3f sp30;
    Actor *a = D_8026A148.sentinel.unk00;
    NodeM *m;
    NodeU *n;
    Rec120 *pcl;
    s32 i;

    if (D_802004E0 < 2) {
        D_801E76A4 = 0;
        D_801F8480[0] = D_801F8480[1] = D_801F8480[2] = NULL;
        D_801F848C = 0;
    }
    if (D_801E76A4 != 0) {
        if (D_801E76A4 < 10) {
            D_801F847C->a -= 25;
        }
        if (--D_801E76A4 == 0) {
            func_80145CEC(D_801F847C);
            return;
        }
    } else {
        for (i = 0; D_801E743C[i].unk00 != 0; i++) {
            if (func_801A2944(D_801E743C[i].unk00, a) != 0) {
                func_8014D61C(0xFF, 0xFF, 0xFF, 0x118, 1);
                D_801F847C = func_801469E4(0xA0, 0xC8, 0xFF, 0xFF, 0xFF, 0xFF, 0.8f, 0.8f, 0,
                                           D_801EAC68[i][D_801E7530[0].unk56], 1);
                D_801E76A4 = D_801E743C[i].unk02 + 10;
            }
        }
    }
    if (func_801A2944(777.0f, a) != 0 || func_801A2944(778.0f, a) != 0 || func_801A2944(779.0f, a) != 0) {
        func_8014D61C(0xFF, 0, 0, 0xFF, 0);
    }
    if (func_801A2944(779.0f, a) != 0) {
        D_801ED400.r = 0xA4;
        D_801ED400.g = 0x10;
        D_801ED400.b = 2;
        D_801ED400.min = 0x3D4;
        D_8028D7E0 = D_801ED400;
        D_801EC7DA = 3000;
        func_8014FCF8(&D_8028F350.head.next->unk48, func_80139CA0("hubevil.bmp"), 1);
        D_8028F350.head.next->unk48->unk0E--;
    }
    if (D_802004E0 >= 0x35C && D_802004E0 <= 0x36C) {
        if (D_802004E0 == 0x36C) {
            for (i = 0; i < 3; i++) {
                func_801A8EF8(D_801F8480[i]);
            }
        } else {
            sp30.x = 0.707f;
            sp30.y = -0.707f;
            sp30.z = 0.0f;
            func_80148CC8(&D_801F8480[0]->unk3C, &D_801E76B0[2].unk00, &sp30, (0x36B - D_802004E0) * 4);
        }
    }
    if (D_802004E0 >= 0x152 && D_802004E0 <= 0x1A4) {
        if ((D_802004E0 & 1) == 0) {
            m = func_801AA5BC(0x11);
            m->unk3C.x = -25.0f;
            m->unk3C.y = -40.0f;
            m->unk3C.z = 0.0f;
            m->unk3C.x += func_80147000(0x19) - 12;
            m->unk3C.z += func_80147000(0x19) - 12;
            m->unk60.x = 0.0f;
            m->unk60.y = func_80147000(4) + 4;
            m->unk60.z = 0.0f;
            func_801A96A8(m, 0, 0);
            m->unk118 = (D_802004E0 * 3 - 0x3DE + func_80147000(0x38)) / 2;
            m->unk11A = (D_802004E0 * 3 - 0x366 + func_80147000(0x38)) / 2;
            m->unk109 = D_801E76A0.r + func_80147000(0x28);
            m->unk10A = D_801E76A0.g;
            m->unk10B = D_801E76A0.b + func_80147000(0x28);
            func_801A8E54(m);
        }
    }
    if (D_802004E0 == 0x280) {
        func_801B7344(&D_801E76B0[1].unk00, 5, 1.0f);
    }
    if (D_802004E0 == 0x284) {
        func_801B7344(&D_801E76B0[1].unk00, 3, 1.0f);
    }
    if (D_802004E0 == 0x1BD) {
        func_8014D61C(0xFF, 0x80, 0, 0xC8, 0);
        for (i = 0; i < 12; i++) {
            m = func_801AA5BC(4);
            m->unk3C.x = -25.0f;
            m->unk3C.y = -40.0f;
            m->unk3C.z = 0.0f;
            m->unk60.x = func_80147000(10) - 5;
            m->unk60.y = func_80147000(4) + 7;
            m->unk60.z = func_80147000(10) - 5;
            func_801A96A8(m, 0, 0);
            m->unk118 = (func_80147000(0x100) + 0xD4) / 3;
            m->unk11A = (func_80147000(0x38) + 0x100) / 3;
            m->unk150 = (func_80147000(0x100) + 0xD4) / 3;
            m->unk152 = (func_80147000(0x38) + 0x100) / 3;
            func_801A8E54(m);
        }
    }
    if (D_802004E0 > D_801E7690 && D_802004E0 <= D_801E7694) {
        if (D_802004E0 == D_801E7694) {
            D_802991A0.col[0] = D_802991A0.colc[0] = D_802988B8 = 0x6E;
            D_802991A0.col[1] = D_802991A0.colc[1] = D_802988B9 = 0x6E;
            D_802991A0.col[2] = D_802991A0.colc[2] = D_802988BA = 0x96;
            i = 0;
            for (n = (NodeU *)D_802991A0.list.next; n != (NodeU *)&D_802991A0.list; n = n->next) {
                n->unk20 = n->unk2C = 160.0f;
                n->unk24 = n->unk30 = 160.0f;
                n->unk28 = n->unk34 = i * 60 + 160;
                i++;
            }
        } else {
            D_802991A0.col[0] = D_802991A0.colc[0] = D_802988B8 = D_802991A0.col[0] * D_801E7698;
            D_802991A0.col[1] = D_802991A0.colc[1] = D_802988B9 = D_802991A0.col[1] * D_801E7698;
            D_802991A0.col[2] = D_802991A0.colc[2] = D_802988BA = D_802991A0.col[2] * D_801E7698;
            for (n = (NodeU *)D_802991A0.list.next; n != (NodeU *)&D_802991A0.list; n = n->next) {
                n->unk20 = n->unk2C = n->unk20 * D_801E7698;
                n->unk24 = n->unk30 = n->unk24 * D_801E7698;
                n->unk28 = n->unk34 = n->unk28 * D_801E7698;
            }
        }
    }
    if (func_801A2944(831.0f, a) != 0 || func_801A2944(841.0f, a) != 0 || func_801A2944(851.0f, a) != 0) {
        D_801F8480[D_801F848C] = func_801AA5BC(0);
        D_801F8480[D_801F848C]->unk162 = -1;
        D_801F8480[D_801F848C]->unk163 = -1;
        D_801F8480[D_801F848C]->unk3C = D_801E76B0[0].unk00;
        VSUB(&D_801F8480[D_801F848C]->unk60, &D_801E76B0[0].unk00, &D_801E76B0[1].unk00);
        VADD(&D_801F8480[D_801F848C]->unk3C, &D_801F8480[D_801F848C]->unk3C, &D_801F8480[D_801F848C]->unk60);
        func_801AE348(&D_801F8480[D_801F848C]->unk3C);
        func_801A96A8(D_801F8480[D_801F848C], 0, 0);
        D_801F8480[D_801F848C]->unk109 = D_801F19C0[0].r;
        D_801F8480[D_801F848C]->unk10A = D_801F19C0[0].g;
        D_801F8480[D_801F848C]->unk10B = D_801F19C0[0].b;
        func_801A8E54(D_801F8480[D_801F848C]);
        D_801F848C++;
    }
    for (i = 3; i < 10; i++) {
        if (D_802004E0 & 1) {
            sp30.x = D_801E76B0[i].unk00.x + func_80147000(19) - 9.0f;
            sp30.y = D_801E76B0[i].unk00.y + func_80147000(19) - 9.0f;
            sp30.z = D_801E76B0[i].unk00.z + func_80147000(19) - 9.0f;
            pcl = func_801B66D4(10, &sp30, &D_801ED3C4, 0, 0);
            if (pcl != NULL) {
                if (a->unkDC->unk4C > 373.0f && a->unkDC->unk4C < 424.0f) {
                    pcl->act.unk58.y = 8.0f;
                }
            }
        }
    }
}

/* Paints one RGB triple into all four bytes-of-4 slots of a quad. The two
 * induction variables in the ROM -- one at the base and one at base+2, which
 * serves p[2] at 0 and p[1] at -1 -- are loop.c combining the p+1 giv into
 * the p+2 one, not two source pointers. */
void func_8012A738(u8 r, u8 g, u8 b) {
    u8 *p;
    s32 i;

    p = D_8028D7E8.unkC8->unk0C->unk14->unk18;
    for (i = 0; i < 4; i++) {
        p[0] = r;
        p[1] = g;
        p[2] = b;
        p += 4;
    }
}

/* Inserts a run into the high-score table. Three things are read off the ROM
 * rather than chosen:
 *
 * The struct assignment in the shift loop is `lw 0 / lw 4 / sw 0 / sw 4` with
 * both pointers stepping -8, which a byte-blob spelling cannot produce.
 *
 * `rank`'s sentinel is 7 and the guard is `<`, not `!=`: the ROM has
 * `slti $v0,$t1,0x7`, where a `!=` test would load 7 into a register and
 * `bne`. The shift loop starts at 5, not 6 -- $t0 is base+0x28 and $a3 is
 * base+0x20 -- so the sixth record is the one discarded, and the `rank < 5`
 * test is cc1's rotation of the loop's own first `i > rank`, not a source
 * condition.
 *
 * `i` is reused for both loops: the ROM puts the search counter and the shift
 * counter in the same $a2. A separate second counter changes the allocation. */
void func_8012A77C(s32 score) {
    s32 i;
    s32 rank = 7;

    for (i = 0; i < 6; i++) {
        if (score >= D_801EA9E4[i].score) {
            rank = i;
            break;
        }
    }

    if (rank < 7) {
        for (i = 5; i > rank; i--) {
            D_801EA9E4[i] = D_801EA9E4[i - 1];
        }
        D_801EA9E4[rank].score = score;
        sprintf(D_801EA9E4[rank].name, D_801FA9A8);
        func_80132B5C();
        func_80132DA8();
    }
}

/* Re-scales every live sound's volume by the master level. The block appears
 * ten times in the ROM, verbatim, and it CANNOT be a helper taking a
 * SfxSlot *: `static __inline void f(SfxSlot *s)` comes out the right length
 * and matches all four pointer-based sites, but on the two array-based loops
 * the inlined address temp survives -- two givs plus the symbol hoisted into
 * a callee-saved register, and a 0x38 frame where the ROM has 0x30 -- for
 * 10/235. The ROM has one giv holding the byte offset and two independent
 * symbolic accesses, which is what direct field access gives. So the original
 * either wrote the ten blocks out or used a macro; the two are byte-identical
 * here, so this choice carries no claim.
 *
 * `mult` / `mflo` / `bltzl +1` / `addiu 0x7FFF` / `sra 15` is `/ 0x8000`, not
 * `>> 15`: a shift is a bare `sra`, while the bltzl-guarded bias is
 * expand_divmod's signed-divide-by-2^k. */
#define RESCALE_SFX(s)                                                  \
    if ((s).handle != 0 && (s).vol > 0) {                               \
        func_801C0C70((s).handle, (s).vol * D_801E765A / 0x8000);       \
    }

/* The last loop reuses `i` rather than declaring a third counter. That is the
 * ROM's own allocation: with a separate `k` it lands in the previous loop's
 * register, reorg then steals the sentinel `addu` from the fall-through and
 * emits a plain `beq` where the ROM has `beql` with the counter init in the
 * annulled slot -- 165/235. Reusing `i` puts it back and closes the
 * function. */
void func_8012A850(void) {
    NodeO *o;
    NodeN *n;
    NodeM *m;
    Plat *plat;
    s32 i;
    s32 j;

    for (o = D_802AA7A0.sentinel.prev; o != &D_802AA7A0.sentinel; o = o->prev) {
        RESCALE_SFX(o->sfx);
    }
    for (plat = D_802904D0.sentinel.unk00; plat != &D_802904D0.sentinel; plat = plat->unk00) {
        RESCALE_SFX(plat->unk164);
        if (plat->unk2C != NULL) {
            RESCALE_SFX(plat->unk2C->sfx);
        }
        if (plat->unk28 != NULL) {
            RESCALE_SFX(plat->unk28->sfx);
        }
        if (plat->unk3C != NULL) {
            RESCALE_SFX(plat->unk3C->sfx);
        }
    }
    for (i = 0; i < D_801F0198; i++) {
        for (j = 0; j < 2; j++) {
            RESCALE_SFX(D_802996E8[i].sfx[j]);
        }
    }
    for (n = D_802AAF60.sentinel.prev; n != &D_802AAF60.sentinel; n = n->prev) {
        RESCALE_SFX(n->sfx);
    }
    for (m = D_8029F210.sentinel.prev; m != &D_8029F210.sentinel; m = m->prev) {
        RESCALE_SFX(m->sfx);
    }
    for (i = 0; i < 2; i++) {
        RESCALE_SFX(D_8028FBD8.unk574[i]);
        RESCALE_SFX(D_8029F468.unk124[i]);
    }
}

/* Records 1 through 6 only -- the giv starts at 0x18, one record in. */
s32 func_8012ABFC(s32 v) {
    s32 i;

    for (i = 1; i < 7; i++) {
        if (v >= D_801E7390[i].unk02[0] && v <= D_801E7390[i].unk02[2]) {
            return 1;
        }
    }
    return 0;
}

/* Both the `level == 10` test and the D_801E6910[level].unk2C load are loop-invariant and
 * both stay inside the loop in the ROM. The load is not hoisted because a
 * conditional exit precedes it, so loop.c cannot prove it executes on every
 * iteration; only the invariant 0x38 index arithmetic (spelled
 * ((level << 3) - level) << 3) is moved above the loop. */
s32 func_8012AC54(s32 level) {
    s32 i;

    for (i = 0; i < 6; i++) {
        if (level == 10) {
            return 1;
        }
        if ((D_801EAA44[i].unk04 >> D_801E6910[level].unk2C) & 1) {
            return 1;
        }
    }
    return 0;
}

