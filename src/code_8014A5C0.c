#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

typedef struct Gfx {
    /* 0x00 */ u32 w0;
    /* 0x04 */ u32 w1;
} Gfx;

/* One entry of the tile list func_8014A760 builds: source rect plus a pointer
 * into the image data. */
typedef struct Tile {
    /* 0x00 */ s16 unk00;
    /* 0x02 */ s16 unk02;
    /* 0x04 */ s16 unk04;
    /* 0x06 */ s16 unk06;
    /* 0x08 */ s32 unk08;
    /* 0x0C */ s16 unk0C;
    /* 0x0E */ s16 unk0E;
} Tile; /* 0x10 */

/* Texture/bitmap source descriptor handed to func_8014A5C0. unk18/unk1A are
 * signed: func_8014B4A4 passes them to a prototype-less callee, so the field's
 * own signedness picks lh over lhu. */
typedef struct Src {
    /* 0x00 */ u8  pad00[0xC];
    /* 0x0C */ u16 unk0C;
    /* 0x0E */ u16 unk0E;
    /* 0x10 */ u8  pad10[8];
    /* 0x18 */ s16 unk18;
    /* 0x1A */ s16 unk1A;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 unk20;
} Src;

/* The 0x18-byte primitive record func_801C6270 fills in. Its 0x14-byte payload
 * is written by that callee (sw 0x0, sw 0x4, sh 0x8/0xA/0xC, sb 0xE/0xF,
 * sh 0x10/0x12); the 0x18 stride comes from ObjC holding two of them, at
 * +0x18 and +0x30. */
typedef struct Prim {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ s32 unk04;
    /* 0x08 */ s16 unk08;
    /* 0x0A */ s16 unk0A;
    /* 0x0C */ s16 unk0C;
    /* 0x0E */ s8  unk0E;
    /* 0x0F */ s8  unk0F;
    /* 0x10 */ s16 unk10;
    /* 0x12 */ s16 unk12;
    /* 0x14 */ u8  pad14[4];
} Prim; /* 0x18 */

/* The 0x44-byte sprite record. D_801ED34C is the template that func_8014A5C0
 * struct-assigns into each new ObjB. */
typedef struct Sprite {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ s16 unk04;
    /* 0x06 */ s16 unk06;
    /* 0x08 */ u8  pad08[0x20];
    /* 0x28 */ s16 unk28;
    /* 0x2A */ s16 unk2A;
    /* 0x2C */ s16 unk2C;
    /* 0x2E */ s16 unk2E;
    /* 0x30 */ u8  unk30;
    /* 0x31 */ u8  unk31;
    /* 0x32 */ u8  pad32[2];
    /* 0x34 */ Tile *unk34;
    /* 0x38 */ u8  pad38[4];
    /* 0x3C */ Gfx *unk3C;        /* the display list spDraw builds into (sp.h's
                                   * rsp_dl_next); func_8014B110 points it at the
                                   * D_8028D9C0.unk78 cursor before spDraw and
                                   * reads the advanced value back after */
    /* 0x40 */ u8  pad40[4];
} Sprite; /* 0x44 */

typedef f32 Mtx4[4][4];

/* Exactly the layout src/code_801425D0.c already recovered and uses. */
typedef struct Fog {
    /* 0x00 */ u8  r;
    /* 0x01 */ u8  g;
    /* 0x02 */ u8  b;
    /* 0x03 */ u8  enable;
    /* 0x04 */ s16 min;
    /* 0x06 */ s16 max;
} Fog;

typedef struct Vec3f {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
} Vec3f;

/* Three circular doubly-linked lists. In each case the counter splat labelled
 * as a standalone global (D_80289310, D_8028DA34, D_8028F3C0) sits at
 * head + sizeof(element), so it is a member of the same object as the head --
 * func_8014B03C literally computes addiu $a0,$a1,-0x74 back from one of them.
 * The distinction is load-bearing, not cosmetic: a plain scalar counter is a
 * non-struct reference, which gcc 2.7's MEM_IN_STRUCT_P rule lets float above
 * the neighbouring link stores. As a member it stays where the ROM has it.
 *
 * D_8028D9C0's list is addressed in two visibly different shapes inside this
 * one file -- `la $r,SYM+off` + `0($r)` in func_8014A9D8/AAB8/AB20/AD0C/B03C,
 * bare %hi/%lo in func_8014E9F4/ED9C -- and that once looked like proof of two
 * declarations in two translation units, which is how this carve came to be
 * split at 0x8014E760 for a few hours. It is one declaration: func_8014AAB8
 * and func_8014AB20 are __inline and the upper two functions contain open-coded
 * copies of them, and expand_inline_function replays the callee's saved RTL
 * without ever reaching memory_address -> break_out_memory_refs -> force_reg,
 * so an inlined member reference keeps the constant address AND
 * MEM_IN_STRUCT_P at the same time. See notes/nearmiss/probe_member_vs_scalar4.py
 * and notes/nearmiss/README_split_code_8014A5C0.md section 5. */
typedef struct ObjA {
    /* 0x00 */ struct ObjA *next;
    /* 0x04 */ struct ObjA *prev;
    /* 0x08 */ Src *unk08;
    /* 0x0C */ Vec3f unk0C;      /* world position */
    /* 0x18 */ s16 unk18;        /* on-screen half-extents */
    /* 0x1A */ s16 unk1A;
    /* 0x1C */ u8 unk1C;
    /* 0x1D */ u8 unk1D;         /* the four prim-colour bytes */
    /* 0x1E */ u8 unk1E;
    /* 0x1F */ u8 unk1F;
    /* 0x20 */ u8 unk20;
    /* 0x21 */ u8 unk21;
    /* 0x22 */ s8 unk22;         /* lb, so signed */
    /* 0x23 */ s8 unk23;
    /* 0x24 */ u8 pad24[5];
    /* 0x29 */ u8 unk29;
    /* 0x2A */ u8 pad2A[0xE];
} ObjA; /* 0x38 */

typedef struct ListA {
    /* 0x00 */ ObjA head;
    /* 0x38 */ s32 count;
    /* 0x3C */ s32 unk3C;
    /* 0x40 */ Src *unk40;
} ListA;

typedef struct ObjB {
    /* 0x00 */ struct ObjB *next;
    /* 0x04 */ struct ObjB *prev;
    /* 0x08 */ Src *unk08;
    /* 0x0C */ f32 unk0C;      /* screen x / y (func_8014D66C writes both) */
    /* 0x10 */ f32 unk10;
    /* 0x14 */ s16 unk14;
    /* 0x16 */ s16 unk16;      /* current frame of unk70 (lh/lhu+sh in
                                * func_8014B110, wrapped at unk70->unk04) */
    /* 0x18 */ s32 unk18;      /* the two draw scales, 0x400 = 1.0 */
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ u8  unk20;
    /* 0x21 */ u8  unk21;
    /* 0x22 */ u8  unk22;
    /* 0x23 */ u8  unk23;
    /* 0x24 */ Tile *unk24;
    /* 0x28 */ Sprite unk28;
    /* 0x6C */ s32 unk6C;
    /* 0x70 */ struct WidgetSub *unk70; /* frame list, or NULL for a still
                                         * sprite: the same {Src **, s16 count}
                                         * record a Widget animates from */
} ObjB; /* 0x74 */

/* unk78 is the display-list cursor the sprite draws advance (splat's
 * D_8028DA38). It is a member, not a scalar: func_8014B110 reaches it both as
 * bare %hi/%lo (one use per block) and as an `la` held in $s1 across three
 * calls (two uses in one block), which is exactly what one member reference
 * compiles to; the object also provably extends past it (D_8028DA40 =
 * head + 0x80 is referenced). See notes/nearmiss/README_func_8014B110.md. */
typedef struct ListB {
    /* 0x00 */ ObjB head;
    /* 0x74 */ s32 count;
    /* 0x78 */ Gfx *unk78;
} ListB;

typedef struct ObjC {
    /* 0x00 */ struct ObjC *next;
    /* 0x04 */ struct ObjC *prev;
    /* 0x08 */ struct ObjC *unk08; /* parent, when this node is placed relative
                                    * to another */
    /* 0x0C */ f32 unk0C;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ u8  pad14[4];
    /* 0x18 */ Prim unk18;
    /* 0x30 */ Prim unk30;
    /* 0x48 */ Src *unk48;
    /* 0x4C */ s32 unk4C;
    /* 0x50 */ s32 unk50; /* a whole word: func_8014CF98 reads it with lwc1 for
                           * cvt.s.w and writes it with sw. func_8014B4A4 wants
                           * only its low halfword and spells that (u16)unk50,
                           * which gcc narrows to the big-endian lhu at +2 --
                           * the same idiom it already uses for (u16)unk4C. */
    /* 0x54 */ s32 unk54;
    /* 0x58 */ s16 unk58;
    /* 0x5A */ s16 unk5A;
    /* 0x5C */ u8  unk5C;
    /* 0x5D */ u8  unk5D;
    /* 0x5E */ u8  unk5E;
    /* 0x5F */ u8  unk5F;
    /* 0x60 */ s16 unk60;
    /* 0x62 */ s16 unk62;
    /* 0x64 */ s16 unk64;
    /* 0x66 */ s16 unk66;
    /* 0x68 */ s32 unk68;
    /* 0x6C */ u8  unk6C;
    /* 0x6D */ u8  unk6D;
    /* 0x6E */ u8  unk6E;
    /* 0x6F */ u8  unk6F;
} ObjC; /* 0x70 */

typedef struct ListC {
    /* 0x00 */ ObjC head;
    /* 0x70 */ s32 count;
} ListC;

/* One 0x60-byte block of per-player state. unk0C/unk0E and unk5C/unk5E are
 * paired timers; func_8014D60C tests the first pair for zero by reading both
 * halfwords as a single word. */
typedef struct Sub {
    /* 0x00 */ s8  unk00;
    /* 0x01 */ s8  unk01;
    /* 0x02 */ u8  pad02[0xA];
    /* 0x0C */ s16 unk0C;
    /* 0x0E */ s16 unk0E;
    /* 0x10 */ u8  unk10;
    /* The padding is split so the struct's alignment is 4 rather than 2. That is
     * load-bearing: func_8014AD0C's `unk00 == 4 && unk01 == 0x2C` is merged by
     * fold_truthop into one adjacent-field compare, and get_best_mode widens the
     * access up to the struct's alignment. At alignment 2 that is an `lhu`
     * against 0x42C; at alignment 4 it is the ROM's `lw` + `and 0xFFFF0000`
     * against 0x042C0000. Offsets and the 0x60 size are unchanged. */
    /* 0x11 */ u8  pad11[3];
    /* 0x14 */ s32 pad14[0x12];
    /* 0x5C */ s16 unk5C;
    /* 0x5E */ s16 unk5E;
} Sub; /* 0x60 */

/* 40-entry sprite/HUD slot table. D_8028DD58 and D_8028DD5A are not separate
 * arrays -- they are unk88/unk8A of this struct, which splat named after the
 * nearest label.
 *
 * The first 0x74 bytes are an ObjB: func_8014E9F4 hands a Slot * to
 * func_8014A5C0 and to the inlined func_8014AB20 through an (ObjB *) cast, so
 * a slot is simultaneously a draw-list node and the 0x1C bytes of debris state
 * at unk74..unk8F. */
typedef struct Slot {
    /* 0x00 */ struct Slot *unk00;
    /* 0x04 */ struct Slot *unk04;
    /* 0x08 */ Src *unk08;
    /* 0x0C */ f32 unk0C;      /* screen x / y */
    /* 0x10 */ f32 unk10;
    /* 0x14 */ s16 unk14;
    /* 0x16 */ s16 unk16;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ u8  unk20[3];
    /* 0x23 */ u8  unk23;
    /* 0x24 */ u8  unk24[0x48];
    /* 0x6C */ s32 unk6C;
    /* 0x70 */ u8  pad70[4];
    /* 0x74 */ f32 unk74;      /* per-frame x / y velocity */
    /* 0x78 */ f32 unk78;
    /* 0x7C */ u8  pad7C[4];
    /* 0x80 */ s16 unk80;
    /* 0x82 */ s16 unk82;
    /* 0x84 */ s16 unk84;
    /* 0x86 */ s16 unk86;
    /* 0x88 */ s16 unk88;      /* in use */
    /* 0x8A */ s16 unk8A;      /* frames to live */
    /* 0x8C */ u8  unk8C;
    /* 0x8D */ u8  unk8D;      /* behaviour flags */
    /* 0x8E */ u8  unk8E;
    /* 0x8F */ u8  unk8F;
} Slot; /* 0x90 */

/* A frame list: unk00[0..unk04-1] are the frames. Src ** rather than s32 *
 * because ObjB.unk70 points at the same record and func_8014B110 stores a
 * frame straight into ObjB.unk08 (Src *) and reads ->unk1C through it; for
 * func_8014B7F0 the change is type-only (the same lw/sw either way). */
typedef struct WidgetSub {
    /* 0x00 */ Src **unk00;
    /* 0x04 */ s16 unk04;
    /* 0x06 */ u8  pad06[2];
} WidgetSub;

typedef struct WidgetDesc {
    /* 0x00 */ WidgetSub *unk00;
    /* 0x04 */ u8  pad04[1];
    /* 0x05 */ u8  unk05;
    /* 0x06 */ u8  unk06;
    /* 0x07 */ u8  pad07[1];
    /* 0x08 */ u16 unk08;
    /* 0x0A */ u16 unk0A;
    /* 0x0C */ u16 unk0C;
    /* 0x0E */ s16 unk0E;
} WidgetDesc; /* 0x10 */

/* The queued-text record owned by code_80145680.c. func_8014AD0C touches only
 * its alpha byte; the three globals below are assigned from func_801469E4. */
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

/* The HUD types of func_8014D66C.
 *
 * Meter: one animated readout -- a displayed value (unk00) that eases halfway
 * toward its target (unk04) every frame, a second such pair (unk08/unk0C)
 * that doubles as the alpha of the queued text entry it drives (unk14).
 * D_80284DC0 is nine of them; [3].unk14 is the lives text, which is why
 * 0x80284DC0 + 3*0x18 + 0x14 = 0x80284E1C shows up as the hoisted slot
 * address in that function. */
typedef struct Meter {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ s32 unk04;
    /* 0x08 */ s32 unk08;
    /* 0x0C */ s32 unk0C;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ Entry *unk14;
} Meter; /* 0x18 */

/* Per-player progress record, 0x190 bytes (code_8011AB30.c calls the same
 * object Pad190). unk1A[] is the "found" flag for each pickup type and unkE0[]
 * the level it first appears on; the two are indexed together. */
typedef struct Stats {
    /* 0x000 */ s16 unk00;
    /* 0x002 */ s16 unk02;
    /* 0x004 */ u8  pad04[0x16];
    /* 0x01A */ u8  unk1A[0xE];
    /* 0x028 */ u8  pad28[0xB8];
    /* 0x0E0 */ s32 unkE0[0xE];
    /* 0x118 */ u8  pad118[0x78];
} Stats; /* 0x190 */

/* Only the two boss fields the HUD reads: the number of full health-bar
 * segments (lb, so signed) and the partial segment's fill, 0..20. */
typedef struct Boss {
    /* 0x00 */ s8  unk00;
    /* 0x01 */ u8  pad01[0x2F];
    /* 0x30 */ s16 unk30;
} Boss;

/* One colour of the bar palette at D_801F19C0, 8-byte stride. */
typedef struct Rgb {
    /* 0x00 */ u8 r;
    /* 0x01 */ u8 g;
    /* 0x02 */ u8 b;
    /* 0x03 */ u8 pad03[5];
} Rgb; /* 0x08 */

/* Shared with src/code_801425D0.c, which owns the fuller view of this object
 * (func_801437E4 takes it). Only the fields func_8014D3AC touches are named
 * here: unk3C, the three-float rotation at unk78 that func_8015C350 reads, and
 * the quaternion at unk9C it writes. */
typedef struct Vec4f {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
    /* 0x0C */ f32 w;
} Vec4f;

typedef struct Actor {
    /* 0x00 */ u8    pad00[0x3C];
    /* 0x3C */ f32   unk3C;
    /* 0x40 */ u8    pad40[0x38];
    /* 0x78 */ f32   unk78[3];
    /* 0x84 */ u8    pad84[0x18];
    /* 0x9C */ Vec4f unk9C;
    /* 0xAC */ u8    padAC[0x34];
} Actor; /* 0xE0 */


typedef struct Widget {
    /* 0x00 */ u8  pad00[8];
    /* 0x08 */ Src *unk08;     /* current frame; was s32 -- see WidgetSub */
    /* 0x0C */ u8  pad0C[0xC];
    /* 0x18 */ s16 unk18;
    /* 0x1A */ s16 unk1A;
    /* 0x1C */ u8  pad1C[4];
    /* 0x20 */ u8  unk20;
    /* 0x21 */ u8  unk21;
    /* 0x22 */ u8  pad22[2];
    /* 0x24 */ WidgetDesc unk24;
    /* 0x34 */ s16 unk34;
    /* 0x36 */ u8  unk36;
    /* 0x37 */ u8  unk37;
} Widget;

extern ListA D_802892D8;
extern ListB D_8028D9C0;
extern ListC D_8028F350;
extern Sub   D_801E7530[];
extern Slot  D_8028DCD0[];
extern Gfx  *D_80202240;

extern Sprite D_801ED34C;
extern s32 D_801ED628;
extern u8  D_801ED403;
extern s16 D_801ED404[];
extern u8  D_801EC7D2;
extern u8  D_801EC7D9;
extern f32 D_8028DCC8;
extern u8 *D_8025D0C0;
extern s32 D_802004E0;
extern s32 D_801EC818;
extern s16 D_801EC7DE;
extern s16 D_801E758C;
extern u8 *D_80269F3C;
extern Actor D_8028D7E8;
extern Actor D_8028D8D8;
extern s32 D_801ED638;
extern Fog D_801ED400;
extern s16 D_801EC7DA;
extern s16 D_801EC7DC;
extern s16 D_801EC7DE;
/* The viewport: vscale x/y/z at 0x70/0x72/0x74, vtrans x/y/z at 0x78/0x7A/0x7C. */
extern s16 D_80202270;
extern s16 D_80202272;
extern s16 D_80202274;
extern s16 D_80202278;
extern s16 D_8020227A;
extern s16 D_8020227C;
/* The camera eye and target. Six separate f32 scalars rather than two Vec3f:
 * as structs, loop-invariant motion hoists the two base addresses into
 * callee-saved registers and grows func_8014CF98's frame, where the ROM keeps
 * the lui/%lo symbolic form on every load. */
extern f32 D_8028F914;
extern f32 D_8028F918;
extern f32 D_8028F91C;
extern f32 D_8028F958[];
extern f32 D_8028FA00;
extern f32 D_8028FA04;
extern f32 D_8028FA08;
extern Entry *D_801ED62C;
extern Entry *D_801ED630;
extern Entry *D_801ED634;

extern Gfx D_801ED558[];
extern Gfx D_801ED578[];
extern Gfx D_801ED5E8[];
extern u8  D_801ED430[];
extern u8  D_801ED4A8[];
extern u8  D_801ED4C0[];
extern u8  D_801ED538[];
extern Mtx4 D_8028DC88;
extern u8  D_8025D578[];

extern char D_80106464[];
extern char D_8010646C[];
extern char D_80106548[];
extern char D_80106554[];
extern char D_80106564[];
extern char D_80106574[];
extern char D_80106580[];
extern char D_80106588[];

/* The six texture-bank handles. They are Src * variables, not byte arrays:
 * func_8014E9F4 assigns one of them straight into a slot's unk08 (an lw of the
 * variable's value) and func_8014ED9C compares against two of them, while
 * func_8014E760 hands their ADDRESSES to func_8014FCF8, which is the loader
 * that fills them in. */
extern Src *D_8028D8CC;
extern Src *D_80289394;
extern Src *D_8028D7D8;
extern Src *D_8028D8D0;
extern Src *D_8028D8D4;
extern Src *D_8028F3C8;
/* D_8028DCF8 is D_8028DCD0 + 0x28; kept under its own name because that is the
 * relocation the ROM uses here. */
extern u8 D_8028DCF8[];

extern void func_80141720(void *arg0);
extern void func_8012A738(s32 arg0, s32 arg1, s32 arg2);
extern void func_80139D70(s32 arg0);
extern s32  func_80139CA0(char *arg0);
extern s32  sprintf(void *buf, void *fmt, ...);
extern Tile *func_8013FCDC(s32 arg0, s32 arg1, char *arg2);
extern s32  func_80147000(s16 arg0);
extern void func_8014FCF8(void *arg0, s32 arg1, s32 arg2);
extern void func_801C6270(Prim *dst, s32 arg1, s32 arg2, u16 arg3, u16 arg4, u16 arg5, s16 arg6, s16 arg7, s32 arg8, s32 arg9);
extern void func_801C5710(u8 *arg0, u8 *arg1, f32 *arg2);
/* Rotates src about Y by -angle into dst; the two may be the same vector. The
 * angle is the third argument, so o32 hands it over in $a2 as a GPR. */
extern void func_801490AC(Vec3f *dst, Vec3f *src, f32 angle);
extern void func_801C5398(Mtx4 arg0, f32 *arg1);
extern f32  func_80149724(f32 arg0, f32 arg1, s32 arg2);
extern void func_80149568(Vec3f *arg0);
extern f32  sqrtf(f32 arg0);
/* Returns the squared distance between the two points. */
extern f32  func_80148EBC(f32 *arg0, f32 *arg1);
extern f32  func_80147460(f32 y, f32 x);
extern void func_8013CEEC(void);
extern void func_8013A284(void);
extern void func_8013A1F4(void);
extern void func_8013A6B0(void);
extern void func_801437E4(Actor *a);
extern void func_8015C350(Vec4f *arg0, f32 *arg1);

/* func_8014D66C's globals. None of these is referenced anywhere else in this
 * file. */
extern u8    D_801ED408;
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
extern Boss *D_802997BC[];
extern s8    D_8029F5C8;
extern void  func_80145680(u8 arg0);
/* The standard prototype on purpose -- the opposite of code_80145680.c. This
 * must be the compiler's BUILTIN strlen (sizetype return, const char *
 * argument, so duplicate_decls keeps DECL_BUILT_IN): preexpand_calls skips
 * builtin callees, and func_8014D66C's `text[strlen(text)] = c` stores need
 * the base pointer loaded before the call, which only the non-pre-expanded
 * order gives. It still compiles to `jal strlen` (no strlensi on MIPS); the
 * symbol is strlen = 0x801D20F8 in linker_scripts/symbol_addrs.txt. */
extern unsigned int strlen(const char *);

/* func_8014B110's globals. D_801EC7F4 selects which of the two frame buffers'
 * display-list ends (D_80289218 / D_8028D718, compared only by address) bounds
 * the D_8028D9C0.unk78 cursor. */
extern u8 D_801EC7F4;
extern u8 D_80289218[];
extern u8 D_8028D718[];
/* The libultra sprite calls (src/sp/sprite.c; names from symbol_addrs.txt).
 * Typed for this file's Sprite; spColor's components are passed as s32 here,
 * which is what the ROM's caller does (lbu, then a plain register/stack
 * pass). spDraw returns the start of the list it built. */
extern void spInit(Gfx **glistp);
extern void spMove(Sprite *sp, s32 x, s32 y);
extern void spColor(Sprite *sp, s32 r, s32 g, s32 b, s32 a);
extern void spScale(Sprite *sp, f32 sx, f32 sy);
extern Gfx *spDraw(Sprite *sp);
extern void spFinish(Gfx **glistp);

/* Plain textbook min/max, used by func_8014C6B0. gcc 2.7 turns MAX(v, 0) on
 * an int into the nor/sra 31/and mask and MIN(v, 0) into slti/negu/and -- the
 * exact sequences the ROM has -- so no hand-written mask is needed. */
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))

void func_8014A760(ObjB *arg0);
void func_8014B110(ObjB *arg0);
void func_8014B4A4(ObjC *arg0);
void func_8014B8F8(ObjA *arg0);
void func_8014C054(ObjA *arg0);
void func_8014ED9C(Slot *arg0);
void func_8014D66C(void);
void func_8014C6B0(Gfx **arg0, ObjA *arg1, f32 arg2, f32 arg3, s32 arg4, s32 arg5, s32 arg6);
/* Returns the slot it claimed, or NULL when all 40 are busy. */
Slot *func_8014E9F4(s32 arg0, s32 arg1, f32 arg2, f32 arg3, s32 arg4, s32 arg5);

static __inline s32 ceildiv(s32 n, s32 d) {
    return n / d + (n % d != 0);
}

/* This object owns ROM 0x7434..0x75F4 of .rodata, so every byte of that run has
 * to be emitted from this file, in ascending rodata address order. Three kinds
 * of unit carry bytes: a function pragma carries the literals splat migrated
 * into its .s, a decompiled function carries whatever cc1 pools for it, and a
 * standalone D_*.s pragma carries what neither can. These three are the third
 * kind -- the object's own unreferenced 12-byte build stamp and "$Revision:"
 * rcsid pair that open the run, and the two strings whose only referents
 * (func_8014A5C0 and func_8014AB20) are already C and name them as externs.
 * Note splat only writes a standalone D_*.s if this file already names it in a
 * pragma, so these lines have to exist before the split that produces them. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/D_80106434.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/D_80106464.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/D_8010646C.s")

void func_8014A5C0(ObjB *arg0) {
    char sp10[16];
    Src *p = arg0->unk08;
    s32 dw;
    s32 dh;
    s32 n;

    dw = 0x20;
    dh = 0x20;
    if (p->unk0C >= 0x41) {
        dw = 0x10;
    }
    if (p->unk0C >= 0x81) {
        dw = 8;
    }
    n = ceildiv(p->unk0C, dh) * ceildiv(p->unk0E, dw);

    sprintf(sp10, D_80106464, D_801ED628++);
    arg0->unk24 = func_8013FCDC(n << 4, 1, sp10);
    arg0->unk22 = 0xFF;
    arg0->unk21 = 0xFF;
    arg0->unk20 = 0xFF;
    arg0->unk23 = 0x7F;
    arg0->unk28 = D_801ED34C;
    arg0->unk28.unk30 = p->unk18;
    arg0->unk28.unk31 = p->unk1A;
    arg0->unk28.unk04 = p->unk0C;
    arg0->unk28.unk06 = p->unk0E;
    arg0->unk6C = 1;
    func_8014A760(arg0);
}

void func_8014A760(ObjB *obj) {
    Src *img;
    Tile *p;
    s32 w;
    s32 h;
    s32 tw;
    s32 th;
    s32 nx;
    s32 ny;
    s32 i;
    s32 j;
    s32 total;
    s32 rem;
    s32 rem2;
    s32 t;

    img = obj->unk08;
    th = 0x20;
    w = img->unk0C;
    h = img->unk0E;
    tw = 0x20;
    if (w >= 0x41) {
        th = 0x10;
    }
    if (w >= 0x81) {
        th = 8;
    }
    nx = w / tw;
    ny = h / th;
    nx += (w % tw != 0);
    ny += (h % th != 0);
    p = obj->unk24;
    total = nx * ny;
    for (j = 0; j < ny; j++) {
        for (i = 0; i < nx; i++) {
            p->unk04 = i * tw;
            p->unk06 = 0;
            if (w < 0x20) {
                p->unk00 = w;
            } else if (i == nx - 1 && i > 0) {
                rem = w % tw;
                p->unk00 = rem;
                if (rem == 0) {
                    p->unk00 = tw;
                }
            } else {
                p->unk00 = tw;
            }
            p->unk02 = w;
            p->unk08 = img->unk1C + j * th * w * 2;
            if (h < th) {
                p->unk0C = h;
            } else if (j == ny - 1 && j > 0) {
                rem2 = h % th;
                p->unk0C = rem2;
                if (rem2 == 0) {
                    p->unk0C = th;
                }
            } else {
                p->unk0C = th;
            }
            p->unk0E = 0;
            p++;
        }
    }
    t = img->unk0E;
    if (th < t) {
        t = th;
    }
    obj->unk28.unk2C = t;
    t = img->unk0E;
    if (th < t) {
        t = th;
    }
    obj->unk28.unk2E = t;
    obj->unk28.unk28 = total;
    obj->unk28.unk2A = total * 12 + 0x18;
    obj->unk28.unk34 = obj->unk24;
}


void func_8014A9D8(void) {
    D_8028D9C0.head.next = D_8028D9C0.head.prev = &D_8028D9C0.head;
    D_8028D9C0.count = 0;
}

void func_8014A9FC(void) {
    D_8028F350.head.next = D_8028F350.head.prev = &D_8028F350.head;
    D_8028F350.count = 0;
}

void func_8014AA20(ObjC *node) {
    ObjC *p;

    if (node->next == NULL) {
        for (p = D_8028F350.head.next; p != &D_8028F350.head; p = p->next) {
            if (p->unk54 < node->unk54) {
                break;
            }
            if (p->unk48 == node->unk48 && p->unk54 == node->unk54) {
                break;
            }
        }
        node->next = p;
        node->prev = p->prev;
        p->prev->next = node;
        p->prev = node;
        D_8028F350.count++;
        node->unk60 = 1;
    }
}

/* __inline, and not static: this TU emits the out-of-line copy here *and*
 * open-codes the body into func_8014E9F4 / func_8014ED9C. The two copies look
 * like two different declarations of D_8028D9C0 -- `la` + `0(reg)` here, bare
 * %hi/%lo there -- because expand_inline_function does not go through
 * expand_expr's force_reg of a COMPONENT_REF's constant address, so the
 * inlined MEM keeps both the symbolic address and MEM_IN_STRUCT_P. It is one
 * declaration. See notes/nearmiss/README_split_code_8014A5C0.md section 5 and
 * probe_member_vs_scalar4.py. */
__inline void func_8014AAB8(ObjB *node) {
    if (node->next != NULL) {
        func_80141720(&node->unk24);
        node->prev->next = node->next;
        node->next->prev = node->prev;
        node->next = NULL;
        D_8028D9C0.count--;
    }
}

/* See the note on func_8014AAB8. */
__inline void func_8014AB20(ObjB *node) {
    ObjB *p;

    if (node->next != NULL) {
        return;
    }
    p = D_8028D9C0.head.next;
    while (p != &D_8028D9C0.head) {
        if (p == NULL) {
            func_80139D70(sprintf(D_8025D578, D_8010646C));
        }
        if (p->unk14 < node->unk14) {
            break;
        }
        p = p->next;
    }
    node->next = p;
    node->prev = p->prev;
    p->prev->next = node;
    p->prev = node;
    D_8028D9C0.count++;
}

void func_8014ABEC(void) {
    D_802892D8.head.next = D_802892D8.head.prev = &D_802892D8.head;
    D_802892D8.count = 0;
    D_802892D8.head.unk21 = 1;
}

void func_8014AC1C(ObjA *node, ObjA *after) {
    if (node->next != NULL) {
        return;
    }
    if (after == NULL) {
        after = &D_802892D8.head;
        while (after != D_802892D8.head.prev) {
            if (!(node->unk21 & 1) && (after->next->unk21 & 1)) {
                break;
            }
            after = after->next;
        }
    }
    node->prev = after;
    node->next = after->next;
    after->next->prev = node;
    after->next = node;
    D_802892D8.count++;
    node->unk1C = 0;
}

void func_8014ACB4(ObjA *node) {
    if (node->next != NULL) {
        node->unk29 = 0;
        node->prev->next = node->next;
        node->next->prev = node->prev;
        if (node->unk1C == 0) {
            node->next->unk1C = 0;
        }
        node->next = NULL;
        D_802892D8.count--;
    }
}

/* Per-frame HUD pass: emit the sprite-bank setup, walk the sprite list, run the
 * mode-specific HUD, then pulse the alpha of the three queued text entries.
 *
 * The three 2147483648.0f entries this function's literal pool ends up holding
 * are gcc's float-to-unsigned bias for the implicit f32 -> u8 alpha store, not
 * constants the author wrote. */
void func_8014AD0C(void) {
    Gfx *gfx;
    ObjB *p;

    gfx = D_80202240++;
    gfx->w0 = 0xE7000000;
    gfx->w1 = 0;
    gfx = D_80202240++;
    gfx->w0 = 0x06000000;
    gfx->w1 = (u32)D_801ED4A8;
    gfx = D_80202240++;
    gfx->w0 = 0x06000000;
    gfx->w1 = (u32)D_801ED430;

    if (D_8028D9C0.count != 0 && D_801EC7D9 != 0) {
        p = D_8028D9C0.head.next;
        while (p != &D_8028D9C0.head) {
            if (p->unk6C != 0) {
                func_8014B110(p);
            }
            p = p->next;
        }
    }

    /* The four-way test has to nest under the `== 4` rather than join it as a
     * fifth && term: left-associated && would fold the first two into the
     * bitwise form and lose the ROM's separate bne. */
    if (D_801E7530[0].unk00 == 4) {
        if (D_801E7530[0].unk01 != 0x2B && D_801E7530[0].unk01 != 0x27 &&
            D_801E7530[0].unk01 != 0x2C && D_801E7530[0].unk01 != 0x2D) {
            func_8014D66C();
        }
    }

    if (D_801E7530[0].unk00 == 4 && D_801E7530[0].unk01 == 0x2C) {
        if (D_801ED62C != NULL) {
            D_801ED62C->a = (func_80149724(2.0f, D_802004E0 / 3.0f, 0) + 1.0f) * 60.0f + 45.0f;
        }
        if (D_801ED630 != NULL) {
            D_801ED630->a = (func_80149724(2.0f, (D_802004E0 + 5) / 3.0f, 0) + 1.0f) * 60.0f + 45.0f;
        }
        if (D_801ED634 != NULL) {
            D_801ED634->a = (func_80149724(2.0f, (D_802004E0 + 10) / 3.0f, 0) + 1.0f) * 60.0f + 45.0f;
        }
    }
}

void func_8014B03C(void) {
    Gfx *gfx;
    ObjB *p;

    gfx = D_80202240++;
    gfx->w0 = 0xE7000000;
    gfx->w1 = 0;
    gfx = D_80202240++;
    gfx->w0 = 0x06000000;
    gfx->w1 = (u32)D_801ED4A8;
    gfx = D_80202240++;
    gfx->w0 = 0x06000000;
    gfx->w1 = (u32)D_801ED430;

    if (D_8028D9C0.count != 0 && D_801EC7D9 != 0) {
        p = D_8028D9C0.head.next;
        while (p != &D_8028D9C0.head) {
            if (p->unk6C == 0) {
                func_8014B110(p);
            }
            p = p->next;
        }
    }
}

/* Draws one ListB node as a libultra sprite (func_8014B03C walks the list and
 * calls this for every node whose unk6C is clear).
 *
 * Shape, in ROM order: bail out if the display-list cursor D_8028D9C0.unk78
 * has already run past this frame's buffer end (D_80289218 / D_8028D718 are
 * the two double-buffered ends, picked by D_801EC7F4), or if either scale is
 * zero; step the node's animation (unk70 / unk16); then spInit, point the
 * sprite's display list at the cursor, spMove/spColor/spScale, emit a
 * G_DL (0x06) branch to the list spDraw returns, write the advanced cursor
 * back, spFinish, and leave D_80202240 at the last Gfx written.
 *
 * WHY each spelling is the one that matches (148/148, measured with
 * try_match.sh -O2 -G0, AS_OPT=-O1, game assembler):
 *
 * - D_8028D9C0.unk78, not a scalar extern D_8028DA38. It is ListB's member at
 *   +0x78 (see ListB). The ROM addresses it three ways inside this one
 *   function -- %hi/%lo at each of the two entry tests (single use per arm),
 *   and `la $s1` held in a callee-saved register across three calls for the
 *   read at 0x8014B230 and the write at 0x8014B328 -- and a member reference
 *   reproduces all three, because cse shares the member's constant address
 *   only between uses in one extended block.
 *
 * - `sp` is &obj->unk28 held in its own variable ($s2), but the animation
 *   branch reaches Sprite+0x28 / +0x34 through `obj` (0x50($s0), 0x5C($s0))
 *   while the draw half reaches Sprite+0x3C through `sp` (0x3C($s2)). Spelling
 *   the first two as sp-> costs two words.
 *
 * - 1024.0f and 2.0f are plain literals: this object owns its .rodata, and the
 *   ROM's D_801064C0 (1024.0) / D_801064C4 (2.0) are cc1's own pool entries in
 *   first-use order. As literals, 1024.0 is a single pseudo that crosses the
 *   three calls and lands in $f20 (the only FP callee-saved pair this
 *   function saves); as `extern f32` it would be a MEM reloaded after each
 *   call.
 *
 * - The spMove position is built in FOUR statements with hw/hh first and
 *   px/py each assigned twice. This is the load-bearing part:
 *     * px/py being set twice makes them non-local (global.c) pseudos, so the
 *       `obj->x - px` subtract is NOT tied to the obj->x load: obj->x lands in
 *       $f0 and the result reuses the product's register, giving the ROM's
 *       `sub.s $f6,$f0,$f6` / `sub.s $f4,$f0,$f4`. The one-expression form
 *       ties the result to obj->x instead, which frees $f0 early, lets sched2
 *       fill the mul.s->mul.s gap with that lwc1, and loses the assembler's
 *       hazard nop at 0x8014B288 -- that is the old 147-vs-148 length error.
 *     * hw and hh computed first, before either scale divide, is what gives
 *       local-alloc the ROM's quantity priorities (sx/1024 -> $f2,
 *       unk0C/2 -> $f6, unk0E/2 -> $f4, sy/1024 -> $f0). Every other
 *       interleaving of the six statements was measured: those starting
 *       hw,hh score 148, everything else 136-140.
 *
 * - spScale recomputes obj->unk18 / 1024.0f instead of reusing the spMove
 *   scale: the ROM reloads and redivides after the two intervening calls
 *   (memory is clobbered by a call, and only the constant survives in $f20).
 *
 * - `g = gfx++` then two stores through g: the block-local Gfx pointer per
 *   macro site (gSPDisplayList), matching the post-increment the ROM does on
 *   the stack slot. */
void func_8014B110(ObjB *obj) {
    Sprite *sp = &obj->unk28;
    Gfx *gfx;
    Gfx *g;
    Src *img;
    f32 hw;
    f32 hh;
    f32 px;
    f32 py;

    if (D_801EC7F4) {
        if ((u32)D_80289218 < (u32)D_8028D9C0.unk78) {
            return;
        }
    } else {
        if ((u32)D_8028D718 < (u32)D_8028D9C0.unk78) {
            return;
        }
    }
    if (obj->unk18 == 0) {
        return;
    }
    if (obj->unk1C == 0) {
        return;
    }
    if (obj->unk70 != 0) {
        /* A multi-tile sprite (unk28 >= 2) is rebuilt from the new frame by
         * func_8014A760; a single-tile one just repoints its one tile. */
        if (obj->unk28.unk28 >= 2) {
            obj->unk08 = obj->unk70->unk00[obj->unk16];
            func_8014A760(obj);
        } else {
            obj->unk28.unk34->unk08 = obj->unk70->unk00[obj->unk16]->unk1C;
        }
        obj->unk16++;
        if (obj->unk16 >= obj->unk70->unk04) {
            obj->unk16 = 0;
        }
    }

    gfx = D_80202240;
    spInit(&gfx);
    sp->unk3C = D_8028D9C0.unk78;
    img = obj->unk08;
    hw = img->unk0C / 2.0f;
    hh = img->unk0E / 2.0f;
    px = hw * (obj->unk18 / 1024.0f);
    px = obj->unk0C - px;
    py = hh * (obj->unk1C / 1024.0f);
    py = obj->unk10 - py;
    spMove(sp, (s32)px, (s32)py);
    spColor(sp, obj->unk20, obj->unk21, obj->unk22, obj->unk23);
    spScale(sp, obj->unk18 / 1024.0f, obj->unk1C / 1024.0f);
    g = gfx++;
    g->w0 = 0x06000000;
    g->w1 = (u32)spDraw(sp);
    D_8028D9C0.unk78 = sp->unk3C;
    spFinish(&gfx);
    D_80202240 = gfx - 1;
}

void func_8014B360(void) {
    ObjC *n;

    if (D_8028F350.count != 0) {
        {
            Gfx *g = D_80202240++;
            g->w0 = 0xE7000000;
            g->w1 = 0;
        }
        {
            Gfx *g = D_80202240++;
            g->w0 = 0x06000000;
            g->w1 = (u32)D_801ED4C0;
        }
        {
            Gfx *g = D_80202240++;
            g->w0 = 0x06000000;
            g->w1 = (u32)D_801ED538;
        }

        for (n = D_8028F350.head.next; n != &D_8028F350.head; n = n->next) {
            if (n->unk60 != 0 && n->unk48 != 0) {
                Gfx *g = D_80202240++;
                g->w0 = 0xFA000000;
                g->w1 = (n->unk6C << 24) | (n->unk6D << 16) | (n->unk6E << 8) | n->unk6F;
                func_8014B4A4(n);
            }
        }
    }

    {
        Gfx *g = D_80202240++;
        g->w0 = 0xE7000000;
        g->w1 = 0;
    }
}

/* Emits the node's primitive record plus its colour and position commands,
 * then a second copy at +0x30 when unk62 is set -- the wrapped-around half of
 * a scrolling element, kept on screen by the unk4C sign test. */
void func_8014B4A4(ObjC *n) {
    Gfx *g;

    func_801C6270(&n->unk18, n->unk48->unk1C, n->unk48->unk20, n->unk48->unk0C,
                  n->unk48->unk0C, n->unk48->unk0E, n->unk48->unk18,
                  n->unk48->unk1A, 0, 0);
    g = D_80202240++;
    g->w0 = 0x09000018;
    g->w1 = (u32)&n->unk18 - 0x80000000;
    g = D_80202240++;
    g->w0 = 0xBE000000 | (n->unk5D << 8) | n->unk5F;
    g->w1 = ((0x100000 / n->unk58) << 16) | (u16)(0x100000 / n->unk5A);
    g = D_80202240++;
    g->w0 = 0xBD000000;
    g->w1 = ((u16)n->unk4C << 16) | (u16)n->unk50;

    if (n->unk62 != 0) {
        func_801C6270(&n->unk30, n->unk48->unk1C, n->unk48->unk20, n->unk48->unk0C,
                      n->unk48->unk0C, n->unk48->unk0E, n->unk48->unk18,
                      n->unk48->unk1A, 0, 0);
        g = D_80202240++;
        g->w0 = 0x09000018;
        g->w1 = (u32)&n->unk30 - 0x80000000;
        g = D_80202240++;
        g->w0 = 0xBE000000 | (n->unk5D << 8) | n->unk5F;
        g->w1 = ((0x100000 / n->unk58) << 16) | (u16)(0x100000 / n->unk5A);
        if (n->unk4C < 0) {
            if (n->unk4C + (n->unk48->unk0C * n->unk58 >> 8) < 0x500) {
                g = D_80202240++;
                g->w0 = 0xBD000000;
                g->w1 = ((n->unk4C + (n->unk48->unk0C * n->unk58 >> 8)) << 16) | (u16)n->unk50;
            }
        } else if (n->unk4C > 0) {
            g = D_80202240++;
            g->w0 = 0xBD000000;
            g->w1 = ((n->unk4C - (n->unk48->unk0C * n->unk58 >> 8)) << 16) | (u16)n->unk50;
        }
    }
}

void func_8014B7F0(Widget *self, WidgetDesc *desc, s16 arg2) {
    self->unk24 = *desc;
    self->unk21 = self->unk24.unk0C;
    self->unk37 = 0;
    self->unk20 = self->unk24.unk06;
    if (self->unk24.unk05 == 6) {
        self->unk36 = self->unk24.unk00->unk04 - 1;
        self->unk18 = self->unk1A = self->unk24.unk0A;
        self->unk21 |= 0x10;
    } else {
        self->unk36 = 0;
        self->unk18 = self->unk1A = self->unk24.unk08;
        self->unk21 &= 0xEF;
    }
    self->unk34 = self->unk24.unk0E = arg2;
    if (self->unk24.unk05 == 4) {
        self->unk36 = func_80147000(self->unk24.unk00->unk04);
        self->unk24.unk05 = 1;
    }
    self->unk08 = desc->unk00->unk00[self->unk36];
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014B8F8.s")

/* Draws the ListA chain from the head until it reaches a node flagged
 * unk21 & 1, and hands that node back; func_8014BE1C is the same walk resumed
 * from a given node. The `addu $v0,$s0,$zero` in every branch delay slot is
 * that live return value -- src/code_801425D0.c stores the result and passes
 * it on. */
ObjA *func_8014BB90(void) {
    f32 sp10[16];
    ObjA *p;

    D_802892D8.unk40 = 0;
    { Gfx *g = D_80202240++; g->w0 = 0x06000000; g->w1 = (u32)D_801ED558; }
    { Gfx *g = D_80202240++; g->w0 = 0x06000000; g->w1 = (u32)D_801ED578; }
    D_8028DCC8 = 0x1F400 / (D_801ED404[1] - D_801ED404[0]);
    if (D_801ED403 != 0) {
        Gfx *g = D_80202240++; g->w0 = 0x06000000; g->w1 = (u32)D_801ED5E8;
    }
    func_801C5710(D_8025D0C0 + 0x4080, D_8025D0C0, sp10);
    func_801C5398(D_8028DC88, sp10);
    D_802892D8.unk3C = 0;
    if (D_801ED403 != 0) {
        { Gfx *g = D_80202240++; g->w0 = 0xB900031D; g->w1 = 0xC4113078; }
        { Gfx *g = D_80202240++; g->w0 = 0xFC1197FF; g->w1 = 0xFFFFFE38; }
    } else {
        { Gfx *g = D_80202240++; g->w0 = 0xB900031D; g->w1 = 0x00553078; }
        { Gfx *g = D_80202240++; g->w0 = 0xFC119623; g->w1 = 0xFF2FFFFF; }
    }
    if (D_801EC7D2 != 0) {
        p = D_802892D8.head.next;
        while (p != &D_802892D8.head && (p->unk21 & 1) == 0) {
            func_8014C054(p);
            p = p->next;
        }
    } else {
        p = D_802892D8.head.next;
        while (p != &D_802892D8.head && (p->unk21 & 1) == 0) {
            func_8014C054(p);
            if (p->unk29 != 0) {
                func_8014B8F8(p);
            }
            p = p->next;
        }
    }
    return p;
}

void func_8014BE1C(ObjA *arg0) {
    f32 sp10[16];
    ObjA *p;

    D_802892D8.unk40 = 0;
    { Gfx *g = D_80202240++; g->w0 = 0x06000000; g->w1 = (u32)D_801ED558; }
    { Gfx *g = D_80202240++; g->w0 = 0x06000000; g->w1 = (u32)D_801ED578; }
    D_8028DCC8 = 0x1F400 / (D_801ED404[1] - D_801ED404[0]);
    if (D_801ED403 != 0) {
        Gfx *g = D_80202240++; g->w0 = 0x06000000; g->w1 = (u32)D_801ED5E8;
    }
    func_801C5710(D_8025D0C0 + 0x4080, D_8025D0C0, sp10);
    func_801C5398(D_8028DC88, sp10);
    if (D_801ED403 != 0) {
        { Gfx *g = D_80202240++; g->w0 = 0xB900031D; g->w1 = 0xC4113078; }
        { Gfx *g = D_80202240++; g->w0 = 0xFC1197FF; g->w1 = 0xFFFFFE38; }
    } else {
        { Gfx *g = D_80202240++; g->w0 = 0xB900031D; g->w1 = 0x00553078; }
        { Gfx *g = D_80202240++; g->w0 = 0xFC119623; g->w1 = 0xFF2FFFFF; }
    }
    p = arg0;
    if (D_801EC7D2 != 0) {
        while (p != &D_802892D8.head) {
            func_8014C054(p);
            p = p->next;
        }
    } else {
        while (p != &D_802892D8.head) {
            func_8014C054(p);
            if (p->unk29 != 0) {
                func_8014B8F8(p);
            }
            p = p->next;
        }
    }
}

/* Projects one billboard, culls it against the near/far radii, the frustum and
 * the screen rectangle, then emits its prim/fog colour and hands the rest to
 * func_8014C6B0.
 *
 * Two shapes here are load-bearing rather than cosmetic. The fade is clamped
 * with a conditional expression because the ROM keeps the unclamped value and
 * the clamped one in separate registers (`mov.s $f24,$f4` ahead of the branch),
 * which `if (a < 0.0f) a = 0.0f;` on a single variable does not produce. And
 * the two texture scales start from a copy of one another: spelled as two
 * independent `((s32)(d * D_801EC7DE) << 8) / ...` expressions cse folds the
 * two shifts into one and the function comes out a word short. */
void func_8014C054(ObjA *arg0) {
    f32 d;
    f32 pw;
    f32 sx;
    f32 sy;
    f32 sz;
    f32 a;
    f32 t;
    s32 w;
    s32 h;
    s32 sscale;
    s32 tscale;

    if (arg0->unk08 == NULL) {
        return;
    }
    if (arg0->unk18 == 0) {
        return;
    }
    if (arg0->unk1A == 0) {
        return;
    }

    d = func_80148EBC(&D_8028F914, &arg0->unk0C.x);
    if (d > (f32)(D_801EC7DA * D_801EC7DA)) {
        return;
    }
    if (d < (f32)(D_801EC7DC * D_801EC7DC)) {
        return;
    }

    pw = D_8028DC88[0][3] * arg0->unk0C.x + D_8028DC88[1][3] * arg0->unk0C.y + D_8028DC88[2][3] * arg0->unk0C.z + D_8028DC88[3][3];
    if (pw <= 0.0f) {
        return;
    }
    sz = D_8028DC88[0][2] * arg0->unk0C.x + D_8028DC88[1][2] * arg0->unk0C.y + D_8028DC88[2][2] * arg0->unk0C.z + D_8028DC88[3][2];
    if (sz < 0.0f) {
        return;
    }
    sx = D_8028DC88[0][0] * arg0->unk0C.x + D_8028DC88[1][0] * arg0->unk0C.y + D_8028DC88[2][0] * arg0->unk0C.z + D_8028DC88[3][0];
    sx = sx * D_80202270 / pw + D_80202278;
    sz = (sz * D_80202274 / pw + D_8020227C) * 32.0f;
    sy = D_8028DC88[0][1] * arg0->unk0C.x + D_8028DC88[1][1] * arg0->unk0C.y + D_8028DC88[2][1] * arg0->unk0C.z + D_8028DC88[3][1];
    sy = sy * D_80202272 / pw + D_8020227A;

    t = (sz - 16360.0f) / 16360.0f * D_8028DCC8 + 255.0f - D_8028DCC8;
    a = (t < 0.0f) ? 0.0f : t;
    if (a >= 255.0f) {
        return;
    }

    sy = 960.0f - sy;
    d = sqrtf(d);

    w = arg0->unk18 * 33;
    sx = sx + (f32)((arg0->unk22 * w) << 4) / (d * D_801EC7DE);
    if (sx > 1280.0f) {
        return;
    }
    if (sx + (f32)((arg0->unk08->unk0C * w) << 4) / (d * D_801EC7DE) <= 0.0f) {
        return;
    }
    h = arg0->unk1A * 33;
    sy = sy + (f32)((arg0->unk23 * h) << 4) / (d * D_801EC7DE);
    if (sy > 960.0f) {
        return;
    }
    if (sy + (f32)((arg0->unk08->unk0E * h) << 4) / (d * D_801EC7DE) <= 0.0f) {
        return;
    }

    if (D_802892D8.unk3C == 0 && (arg0->unk21 & 1)) {
        D_802892D8.unk3C = 1;
        if (D_801ED403 != 0) {
            Gfx *g = D_80202240++; g->w0 = 0xB900031D; g->w1 = 0xC4104B50;
        } else {
            Gfx *g = D_80202240++; g->w0 = 0xB900031D; g->w1 = 0x00504B50;
        }
    }
    if (D_801ED403 != 0) {
        Gfx *g = D_80202240++;
        g->w0 = 0xF8000000;
        g->w1 = (D_801ED400.r << 24) | (D_801ED400.g << 16) | (D_801ED400.b << 8) | ((u32)a & 0xFF);
    }
    {
        Gfx *g = D_80202240++;
        g->w0 = 0xFA000000;
        g->w1 = (arg0->unk1D << 24) | (arg0->unk1E << 16) | (arg0->unk1F << 8) | arg0->unk20;
    }
    sscale = (s32)(d * D_801EC7DE);
    tscale = sscale;
    sscale = (sscale << 8) / (arg0->unk18 * 33);
    tscale = (tscale << 8) / (arg0->unk1A * 33);
    func_8014C6B0(&D_80202240, arg0, sx, sy, (s32)sz, sscale, tscale);
    {
        Gfx *g = D_80202240++;
        g->w0 = 0xE7000000;
        g->w1 = 0;
    }
    D_802892D8.unk40 = arg0->unk08;
}


/* Emits one ListA node's textured rectangle (func_8014C054 is the only
 * caller): G_SETPRIMDEPTH from arg4, then -- only when the node's Src differs
 * from the one last loaded, D_802892D8.unk40, which the caller updates right
 * after this returns -- the TLUT/tile load chosen by Src.unk1A (0 = CI4,
 * 1 = CI8, 2 = 16b, 3 = 32b), then G_TEXRECT + G_RDPHALF_1 + G_RDPHALF_2.
 * arg5/arg6 are the s/t scales (dsdx/dtdy, 1<<10 = 1:1) the caller derived
 * from the node's size; unk21 bits 2 and 4 mirror the rectangle in s and t.
 *
 * WHY each spelling is the one that matches (570/570, try_match.sh -O2 -G0,
 * AS_OPT=-O1, game assembler):
 *
 * - dtdy/dsdx are s32 locals, declared dtdy FIRST, and every signed use is
 *   spelled (s16)dsdx / (s16)dtdy.
 *     * s32, because with s16 locals `dsdx = arg5` is a subreg copy and cse
 *       rewrites the later `-dsdx` as `-arg5`: that is `negu $t7,$t8` instead
 *       of the ROM's `addu $t7,$t8,$zero` / `negu $t7,$t7`, and the extra
 *       reference of arg5/arg6 reorders global.c's allocno priorities (the
 *       old prologue diff: dlp in $s0 and arg6 in $t9, ROM has dlp in $t9,
 *       arg6 in $s1, the -16 in $s0). With s32 copies arg6 has exactly 3
 *       references and the ROM's order falls out.
 *     * (s16) at the uses, because the ROM sign-extends at each use
 *       (`sll 16 / sra 16` before the bgez tests and the multiplies), which
 *       is what a 16-bit view of a 32-bit variable costs.
 *     * dtdy declared first: the two have the same integer allocno priority
 *       (5 refs over 637 vs 641 insns), so global.c breaks the tie by pseudo
 *       number, i.e. declaration order; dtdy must win to take $t6 (ROM) and
 *       leave $t7 to dsdx.
 *
 * - arg4 is s32 (the prototype func_8014C054 is compiled against) and is
 *   narrowed with (u16) at its one use; the ROM reads only the low half of
 *   the stack slot (`lhu 0x1A($sp)`), and the cast gives exactly that.
 *
 * - D_802892D8.unk40, not a scalar D_80289318: same address (ListA head +
 *   0x40), and func_8014C054 already stores the node's Src there under this
 *   name; a single use per block compiles to the same bare %hi/%lo load
 *   either way.
 *
 * - Each Gfx command is a block-local `Gfx *g = dl++;` (one per macro site),
 *   as everywhere else in this file.
 *
 * - lrx/lry are built in place, one operation per statement, starting from
 *   the integer (unk0C - 1). Because each is assigned four times it is a
 *   global.c pseudo from the very first statement, so the int->float
 *   convert, the multiply, the divide and the add all target lrx/lry
 *   directly and there is no block-local quantity for the chain. That leaves
 *   only the 4096.0f pseudo and the two int->float conversions of arg5/arg6
 *   for local-alloc, which then gives the literal $f2 (ROM). In the
 *   one-expression form the two chains are local quantities of 6 refs each
 *   and outrank the 3-ref literal, which drops to $f6 -- 8 words of FP
 *   register swap. 4096.0f is a plain literal for the same pool-ownership
 *   reason as in func_8014B110 (this object owns D_801064E0).
 *
 * - The G_RDPHALF_1 word is ONE expression with the s and t selections as
 *   nested conditionals -- the gSPTextureRectangle shape, where s and t are
 *   macro arguments. fold distributes the `<< 16` and `& 0xFFFF` into the
 *   conditional arms, so every arm carries its own shift/mask exactly as the
 *   ROM does. Written as if/else statements into s and t instead, the two
 *   dtdy arms end in the same and/subu/andi triple and jump2's cross-jumping
 *   merges them (-3 words; the ROM keeps both copies), and sched1 also hoists
 *   the next `dl++` above the w1 store. As one expression the arms' RTL is
 *   not identical at jump2 time and the store order stays as in the ROM. */
void func_8014C6B0(Gfx **dlp, ObjA *w, f32 x, f32 y, s32 arg4, s32 arg5, s32 arg6) {
    Gfx *dl = *dlp;
    s32 dtdy;
    s32 dsdx;
    s32 xoff;
    s32 yoff;
    s32 uls;
    s32 ult;
    f32 lrx;
    f32 lry;

    {
        Gfx *g = dl++;
        g->w0 = 0xEE000000;
        g->w1 = (u16)arg4 << 16;
    }

    dsdx = arg5;
    if (w->unk21 & 2) {
        dsdx = -dsdx;
    }
    dtdy = arg6;
    if (w->unk21 & 4) {
        dtdy = -dtdy;
    }

    /* -16 is -0.5 texel in the S10.5 s/t format; for arg5 >= 0x200 the t
     * origin is pulled back a further 8 per unit of ((s32)y & 3). */
    yoff = -16;
    if (arg5 >= 0x200) {
        yoff -= ((s32) y & 3) * 8;
    }
    xoff = -16;

    if (w->unk08 != D_802892D8.unk40) {
        switch (w->unk08->unk1A) {
        case 0:
            {
                Gfx *g = dl++;
                g->w0 = 0xBA000E02;
                g->w1 = 0x8000;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xFD100000;
                g->w1 = w->unk08->unk20;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE8000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF5000100;
                g->w1 = 0x07000000;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE6000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF0000000;
                g->w1 = 0x0703C000;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE7000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xFD080000 | ((w->unk08->unk18 & 7) << 21) | (((w->unk08->unk0C >> 1) - 1) & 0xFFF);
                g->w1 = w->unk08->unk1C;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF5080000 | ((w->unk08->unk18 & 7) << 21) | ((((w->unk08->unk0C >> 1) + 7) >> 3 & 0x1FF) << 9);
                g->w1 = 0x07080200;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE6000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF4000000;
                g->w1 = 0x07000000 | (((w->unk08->unk0C - 1) * 2 & 0xFFF) << 12) | ((w->unk08->unk0E - 1) * 4 & 0xFFF);
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE7000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF5000000 | ((w->unk08->unk18 & 7) << 21) | ((((w->unk08->unk0C >> 1) + 7) >> 3 & 0x1FF) << 9);
                g->w1 = 0x00080200;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF2000000;
                g->w1 = (((w->unk08->unk0C - 1) * 4 & 0xFFF) << 12) | ((w->unk08->unk0E - 1) * 4 & 0xFFF);
            }
            break;
        case 1:
            {
                Gfx *g = dl++;
                g->w0 = 0xBA000E02;
                g->w1 = 0x8000;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xFD100000;
                g->w1 = w->unk08->unk20;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE8000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF5000100;
                g->w1 = 0x07000000;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE6000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF0000000;
                g->w1 = 0x073FC000;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE7000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xFD080000 | ((w->unk08->unk18 & 7) << 21) | ((w->unk08->unk0C - 1) & 0xFFF);
                g->w1 = w->unk08->unk1C;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF5080000 | ((w->unk08->unk18 & 7) << 21) | (((w->unk08->unk0C + 7) >> 3 & 0x1FF) << 9);
                g->w1 = 0x07080200;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE6000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF4000000;
                g->w1 = 0x07000000 | (((w->unk08->unk0C - 1) * 4 & 0xFFF) << 12) | ((w->unk08->unk0E - 1) * 4 & 0xFFF);
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE7000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF5080000 | ((w->unk08->unk18 & 7) << 21) | (((w->unk08->unk0C + 7) >> 3 & 0x1FF) << 9);
                g->w1 = 0x00080200;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF2000000;
                g->w1 = (((w->unk08->unk0C - 1) * 4 & 0xFFF) << 12) | ((w->unk08->unk0E - 1) * 4 & 0xFFF);
            }
            break;
        case 2:
            {
                Gfx *g = dl++;
                g->w0 = 0xBA000E02;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xFD100000 | ((w->unk08->unk18 & 7) << 21) | ((w->unk08->unk0C - 1) & 0xFFF);
                g->w1 = w->unk08->unk1C;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF5100000 | ((w->unk08->unk18 & 7) << 21) | (((w->unk08->unk0C * 2 + 7) >> 3 & 0x1FF) << 9);
                g->w1 = 0x07080200;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE6000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF4000000;
                g->w1 = 0x07000000 | (((w->unk08->unk0C - 1) * 4 & 0xFFF) << 12) | ((w->unk08->unk0E - 1) * 4 & 0xFFF);
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE7000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF5100000 | ((w->unk08->unk18 & 7) << 21) | (((w->unk08->unk0C * 2 + 7) >> 3 & 0x1FF) << 9);
                g->w1 = 0x00080200;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF2000000;
                g->w1 = (((w->unk08->unk0C - 1) * 4 & 0xFFF) << 12) | ((w->unk08->unk0E - 1) * 4 & 0xFFF);
            }
            break;
        case 3:
            {
                Gfx *g = dl++;
                g->w0 = 0xFD180000 | ((w->unk08->unk18 & 7) << 21) | ((w->unk08->unk0C - 1) & 0xFFF);
                g->w1 = w->unk08->unk1C;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF5180000 | ((w->unk08->unk18 & 7) << 21) | (((w->unk08->unk0C * 2 + 7) >> 3 & 0x1FF) << 9);
                g->w1 = 0x07080200;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE6000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF4000000;
                g->w1 = 0x07000000 | (((w->unk08->unk0C - 1) * 4 & 0xFFF) << 12) | ((w->unk08->unk0E - 1) * 4 & 0xFFF);
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xE7000000;
                g->w1 = 0;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF5180000 | ((w->unk08->unk18 & 7) << 21) | (((w->unk08->unk0C * 2 + 7) >> 3 & 0x1FF) << 9);
                g->w1 = 0x00080200;
            }
            {
                Gfx *g = dl++;
                g->w0 = 0xF2000000;
                g->w1 = (((w->unk08->unk0C - 1) * 4 & 0xFFF) << 12) | ((w->unk08->unk0E - 1) * 4 & 0xFFF);
            }
            break;
        }
    }

    lrx = w->unk08->unk0C - 1;
    lrx *= 4096.0f;
    lrx /= arg5;
    lrx += x;
    lry = w->unk08->unk0E - 1;
    lry *= 4096.0f;
    lry /= arg6;
    lry += y;

    if (w->unk21 & 2) {
        uls = w->unk08->unk0C * 32 - xoff - 32;
    } else {
        uls = xoff;
    }
    if (w->unk21 & 4) {
        ult = w->unk08->unk0E * 32 - yoff - 32;
    } else {
        ult = yoff;
    }

    {
        Gfx *g = dl++;

        g->w0 = 0xE4000000 | ((MAX((s16) lrx, 0) & 0xFFF) << 12) | (MAX((s16) lry, 0) & 0xFFF);
        g->w1 = ((MAX((s16) x, 0) & 0xFFF) << 12) | (MAX((s16) y, 0) & 0xFFF);
    }
    {
        Gfx *g2 = dl++;

        g2->w0 = 0xB4000000;
        g2->w1 = (((s16) x < 0 ? ((s16) dsdx < 0 ? uls - MAX(((s16) x * (s16) dsdx) >> 7, 0)
                                                : uls - MIN(((s16) x * (s16) dsdx) >> 7, 0))
                               : uls) << 16)
               | ((y < 0.0f ? ((s16) dtdy < 0 ? ult - MAX(((s16) y * (s16) dtdy) >> 7, 0)
                                              : ult - MIN(((s16) y * (s16) dtdy) >> 7, 0))
                            : ult) & 0xFFFF);
    }
    {
        Gfx *g = dl++;
        g->w0 = 0xB3000000;
        g->w1 = (dsdx << 16) | (u16) dtdy;
    }
    *dlp = dl;
}

/* Per-frame placement pass over the ListC chain. A node with unk62 set is a
 * cylindrical scroller: its horizontal position comes from the bearing of the
 * camera-to-target vector, wrapped into +-one strip width, and its vertical
 * position from the camera pitch vector rotated by D_8028F958, clamped so it
 * never sinks below hh + D_801ED638. A node with a parent (unk08) is placed
 * relative to the parent's already-computed unk68/unk50 and culled against the
 * 1280x960 screen box. unk60 is the "draw me" flag func_8014B360 tests.
 *
 * The float constants are written as plain literals because this object owns
 * its own .rodata block (ROM 0x7434..0x75F4); as externs they become MEMs and
 * the global allocator ranks them differently. 3.141592654 is a double, hence
 * the cvt.d.s / div.d / cvt.s.d around the divide. */
void func_8014CF98(void) {
    u8 sp10[0x40];
    f32 sp50[16];
    Vec3f sp90;
    Vec3f spA0;
    ObjC *n;
    ObjC *par;
    s32 hw;
    s32 hh;
    f32 x;
    f32 y;
    f32 t;

    func_801C5710(D_8025D0C0 + 0x4080, D_8025D0C0, sp50);
    func_801C5398(sp10, sp50);

    for (n = D_8028F350.head.next; n != &D_8028F350.head; n = n->next) {
        if (n->unk62 != 0) {
            sp90.x = D_8028FA00 - D_8028F914;
            sp90.y = D_8028FA04 - D_8028F918;
            sp90.z = D_8028FA08 - D_8028F91C;
            func_80149568(&sp90);
            hw = (n->unk48->unk0C * n->unk58) >> 9;
            hh = (n->unk48->unk0E * n->unk5A) >> 9;
            x = -(func_80147460(sp90.z, sp90.x) * n->unk62 * hw) / 3.141592654;
            n->unk68 = x + hw * n->unk62;
            while (x < -(hw << 1)) {
                x = x + (hw << 1);
            }
            while (x > (hw << 1)) {
                x = x - (hw << 1);
            }
            spA0.x = 0.0f;
            spA0.z = 500.0f;
            func_801490AC(&spA0, &spA0, D_8028F958[0]);
            t = (spA0.x + n->unk66) / 2.0f + 136.0f;
            y = (t < (f32)(hh + D_801ED638)) ? t : (f32)(hh + D_801ED638);
        } else if (n->unk08 == NULL) {
            hw = (n->unk48->unk0C * n->unk58) >> 9;
            hh = (n->unk48->unk0E * n->unk5A) >> 9;
            x = hw;
            y = hh;
        } else {
            par = n->unk08;
            hw = (par->unk48->unk0C * par->unk58) >> 9;
            hw = hw * par->unk62;
            x = par->unk68 + n->unk0C * 4.0f;
            if (x > hw) {
                x = x - hw * 2;
            }
            hw = (n->unk48->unk0C * n->unk58) >> 9;
            if (x - hw > 1280.0f) {
                n->unk60 = 0;
                continue;
            }
            if (x + hw < 0.0f) {
                n->unk60 = 0;
                continue;
            }
            hh = (n->unk48->unk0E * n->unk5A) >> 9;
            y = par->unk50 + n->unk10 * 4.0f;
            if (y - hh > 960.0f) {
                n->unk60 = 0;
                continue;
            }
            if (y + hh < 0.0f) {
                n->unk60 = 0;
                continue;
            }
        }
        n->unk60 = 1;
        n->unk4C = (s32)x - hw;
        n->unk50 = (s32)y - hh;
    }
}


/* Renders the pause/menu view: the HUD flag is cleared for the duration and
 * restored on the way out.
 *
 * Two spellings here are load-bearing and were read back off the ROM.
 *
 * The flag is taken through a pointer. With the plain `saved = D_801ED403;
 * D_801ED403 = 0;` the two accesses are bare-symbol macros, each two words,
 * and a two-word store cannot fill the jal's delay slot -- the function comes
 * out 74 instructions with a nop there. The ROM materialises the address once
 * (`la $v0`) and fills the slot with `sb $zero,0($v0)`, which is what the
 * pointer gives. The restore is spelled as the symbol again, and that is not
 * an inconsistency in the recovery: writing `*flag = saved;` keeps the pointer
 * live across all six calls, costing a second callee-saved register.
 *
 * unk3C is assigned separately in each arm of the outer test rather than
 * through one store after it. The ROM has a single `swc1` ahead of the
 * `la $s0`, which is a cross-jumped tail: cross-jumping runs after reload, so
 * the merged store lands in front of the address load that the scheduler had
 * already placed first in that block. Written as one store after the if/else
 * the store is in the block from the start, the scheduler ranks the address
 * load above it (its result feeds the call argument, the store's only
 * successor is the call itself, an anti-dependence of cost zero), and the two
 * come out in the opposite order. */
void func_8014D3AC(void) {
    u8 *flag;
    u8 saved;
    f32 t;

    flag = &D_801ED403;
    saved = *flag;
    *flag = 0;
    func_8013CEEC();
    D_801EC818 = 1;
    func_8013A284();
    func_8013A1F4();
    func_8013A6B0();
    if (D_80269F3C != NULL) {
        func_801437E4(&D_8028D7E8);
        if (D_801EC7DE >= 0x47) {
            t = 150.0f;
            if (D_801E758C < 0x97) {
                t = D_801E758C;
            }
            D_8028D8D8.unk3C = t;
        } else {
            D_8028D8D8.unk3C = D_801E758C;
        }
        func_801437E4(&D_8028D8D8);
        D_8028D8D8.unk78[2] = D_8028D8D8.unk78[2] + 0.12;
        func_8015C350(&D_8028D8D8.unk9C, D_8028D8D8.unk78);
    }
    D_801ED403 = saved;
}


void func_8014D4D0(void) {
    func_8012A738(0, 0, 0);
    D_801E7530[0].unk0C = 0;
    D_801E7530[0].unk0E = 300;
    D_801E7530[0].unk5C = 0;
    if (D_801E7530[0].unk00 == 4 || D_801E7530[0].unk00 == 1) {
        D_801E7530[0].unk5E = 600;
    } else {
        D_801E7530[0].unk5E = 0;
    }
}

void func_8014D548(void) {
    func_8012A738(0, 0, 0);
    D_801E7530[0].unk0C = 300;
    D_801E7530[0].unk0E = 0;
    D_801E7530[0].unk5E = 0;
    if (D_801E7530[0].unk00 == 4 || D_801E7530[0].unk00 == 1 || D_801E7530[0].unk00 == 9 || D_801E7530[0].unk00 == 7) {
        D_801E7530[0].unk5C = 600;
    } else {
        D_801E7530[0].unk5C = 0;
    }
}

s32 func_8014D5E0(void) {
    if (D_801E7530[0].unk0C >= 0x114 && D_801E7530[0].unk0E >= 0x114) {
        return 1;
    }
    return 0;
}

s32 func_8014D60C(void) {
    return *(s32 *)&D_801E7530[0].unk0C == 0;
}

/* arg4 is s16, not u16: the call sites in src/code_8011C7F0.c (func_801230A8)
 * and at 0x801312D8 (func_801308A4, still assembly) pass -30/-20 and reach the
 * callee as `addiu $v0,$zero,-0x1E`/`-0x14`, which only a signed declaration
 * emits. This function's own bytes do not prove either width (an `sb` stores
 * the low half either way). */
void func_8014D61C(u8 arg0, u8 arg1, u8 arg2, s16 arg3, s16 arg4) {
    func_8012A738(arg0, arg1, arg2);
    D_801E7530[0].unk0C = arg3;
    D_801E7530[0].unk10 = arg4;
}

/* The display-list macros func_8014D66C uses. Each one declares its own
 * block-local Gfx pointer rather than assigning a shared one: with a single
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

/* The whole per-frame HUD: the pause/inventory screen when D_801ED408 is set,
 * otherwise the in-game readouts -- the eased counters and their text, the
 * lives row, the boss health bar on boss levels, and the multi-bar gauge the
 * remaining modes draw with fill rectangles. 1085/1085 (0x8014D66C-0x8014E760).
 *
 * The float constants are plain literals: this function's .rodata ("%8d",
 * "%2d", "%d/%d" at 0x80106510..) and .late_rodata (from 0x80106520) are its
 * own, emitted in reference order. The two 2.0s are doubles, hence the
 * cvt.d.s / div.d / cvt.s.d around each smoothing divide, and they are not
 * deduplicated because the period assembler pooled each reference
 * separately. The 2147483648.0f in the pool is gcc's float-to-unsigned bias
 * for the u8 colour store, not a constant the author wrote.
 *
 * The decisive late fixes (notes/nearmiss/func_8014D66C_933of1085.c has the
 * earlier history): strlen as the compiler builtin (1068 -> 1079), the
 * second-pass x expression's grouping (-> 1080) and the conditional spelling
 * of the lives clamp (-> 1085). Each is explained at its statement. */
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
    s32 yy;     /* y - d of the current tip pixel, one per draw site */
    u32 xs;     /* the bar's left-edge field, (x & 0x3FF) << 14 */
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

    sprintf(D_80284DC0[1].unk14->text, "%8d", D_80290188);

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
    /* The lives count, clamped at zero, then a '*' appended by hand.
     *
     * The clamp is a plain conditional. The ROM's branchless nor/sra/and is
     * what cc1 itself makes of `x < 0 ? 0 : x`; writing the mask out by hand
     * (`x & (~x >> 31)`) yields the same three ALU ops but in a different RTL
     * order, and sched1 then emits the fmt ($a1) setup after the text-pointer
     * load instead of first: 1080/1085 against 1085/1085 for this spelling.
     * `x > 0 ? x : 0` and `x >= 0 ? x : 0` also match; `x <= 0 ? 0 : x`
     * does not (1079).
     *
     * strlen must be the compiler BUILTIN (see its prototype above the
     * function). The ROM loads each store's base pointer (lui/lw 0x4E1C into
     * $s0) BEFORE the jal and carries it across the call in a callee-saved
     * register, while the call's own argument is re-read through the hoisted
     * slot address in $s1. That order exists only if the call is not
     * pre-expanded: expand_expr's MODIFY_EXPR case runs preexpand_calls() over
     * the statement, which hoists an ordinary CALL_EXPR in front of the
     * lvalue's base, but explicitly skips DECL_BUILT_IN callees. With the
     * builtin, expand_assignment expands the ARRAY_REF base first and the
     * strlen second (still an out-of-line library call -- MIPS has no
     * strlensi pattern, and the argument is not a constant string). With
     * code_80145680.c's builtin-conflicting `s32 strlen(u8 *)`, or with a
     * plain func_801D20F8 extern, the base is fetched after the jal into $v1
     * and the function drops to 1072/1068. */
    sprintf(D_80284DC0[3].unk14->text, "%2d", D_80290190 < 0 ? 0 : D_80290190);
    D_80284DC0[3].unk14->text[strlen(D_80284DC0[3].unk14->text)] = '*';
    D_80284DC0[3].unk14->text[strlen(D_80284DC0[3].unk14->text) + 1] = 0;

    if (D_801E7530[0].unk01 == 13 || D_801E7530[0].unk01 == 18 || D_801E7530[0].unk01 == 23 ||
        D_801E7530[0].unk01 == 40 || D_801E7530[0].unk01 == 28) {
        /* Boss levels: one panel per full boss-bar segment, then the partly
         * drained segment, forced white while the boss flashes.
         *
         * Two measured choices (ablations against the 1085/1085 text):
         * D_802997BC is declared and read as element [0] of an array of Boss
         * pointers -- as a scalar `Boss *` the function drops to 1064 -- and
         * the alpha (unk23) is stored before the x position (unk0C), which is
         * the ROM's store order; swapping the two statements gives 1073. */
        for (i = 0; i < D_802997BC[0]->unk00; i++) {
            D_8028DA40[i].unk0C = (f32)(i * 0x20 + 0x2C);
            func_8014B110(&D_8028DA40[i]);
        }
        if (D_802997BC[0]->unk30 == 0) {
            return;
        }
        D_8028DA40[i].unk1C = D_8028DA40[i].unk18 = ((0x14 - D_802997BC[0]->unk30) << 7) + 0x400;
        D_8028DA40[i].unk23 = D_802997BC[0]->unk30 * 255 / 20;
        D_8028DA40[i].unk0C = (f32)(i * 0x20 + 0x40);
        if (D_802997BC[0]->unk30 >= 0x14) {
            r = D_8028DA40[i].unk20;
            g = D_8028DA40[i].unk21;
            b = D_8028DA40[i].unk22;
            D_8028DA40[i].unk20 = 0xFF;
            D_8028DA40[i].unk21 = 0xFF;
            D_8028DA40[i].unk22 = 0xFF;
        }
        func_8014B110(&D_8028DA40[i]);
        if (D_802997BC[0]->unk30 < 0x14) {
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
            /* Both colour chains are written r = g = value: the ROM stores g
             * first, then r. The reversed chain costs a row at each of the
             * two sites (1083 / 1084). */
            D_80284DC0[0].unk14->r = D_80284DC0[0].unk14->g =
                func_80149724(3.0f, (f32)D_802004E0, 0) * 64.0f + 127.0f + 64.0f;
        } else {
            D_80284DC0[0].unk14->b = 0;
            D_80284DC0[0].unk14->r = D_80284DC0[0].unk14->g = 0xFF;
        }
        sprintf(D_80284DC0[0].unk14->text, "%d/%d", D_8029018C, D_80299398);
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
            /* The bar's rectangle is emitted by hand rather than through
             * gDPFillRectangle because its height depends on the clamp:
             * w0 is stored first, then h is computed and clamped, then w1.
             * xs (the left-edge field) must be its own statement above the
             * clamp -- folding it into the w1 expression gives 1074. */
            gfx = D_80202240++;
            gfx->w0 = 0xF6000000 | (((x + 8) & 0x3FF) << 14) | ((y & 0x3FF) << 2);
            h = D_8029019C[i] / 18;
            xs = (x & 0x3FF) << 14;
            if (h > 0x38) {
                h = 0x38;
            }
            gfx->w1 = xs | (((y - h) & 0x3FF) << 2);
            if (D_8029019C[i] >= 10) {
                for (k = 0; k < D_801ED64C; k++) {
                    if (k < D_801ED64C / 2) {
                        xx = x + func_80147000(8) + sp10[j];
                        h = D_8029019C[i] / 18;
                        if (h > 0x38) {
                            h = 0x38;
                        }
                        d = h + 1;
                        /* Every tip site takes y - d once into yy and uses
                         * it for both corners; spelling y - d inline at each
                         * operand gives 1059. */
                        yy = y - d;
                        gDPFillRectangle(D_80202240++, xx, yy, xx + 1, yy + 1);
                    } else {
                        xx = x + func_80147000(8) + sp10[j];
                        if (func_80147000(2) == 1) {
                            h = D_8029019C[i] / 18;
                            if (h > 0x38) {
                                h = 0x38;
                            }
                            d = h + 3;
                            yy = y - d;
                            gDPFillRectangle(D_80202240++, xx, yy, xx, yy);
                        } else {
                            h = D_8029019C[i] / 18;
                            if (h > 0x38) {
                                h = 0x38;
                            }
                            d = h + 2;
                            yy = y - d;
                            gDPFillRectangle(D_80202240++, xx, yy, xx + 1, yy + 1);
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
            /* Same left-to-right shape as the first pass's
             * `(j % 2) * 260 + D_801ED648 + sp10[j]`, with the constant in
             * the middle. The ROM adds 0x22 to the lh'd sp10[j] ($a1) and then
             * adds the column product to that; the grouping
             * `(j % 2) * 260 + (sp10[j] + 0x22)` lets fold reassociate 0x22
             * onto the product (addiu on $v0, 1079), and a separate temporary
             * for sp10[j] + 0x22 perturbs allocation across the loop (1074). */
            D_8028F3D0[j].unk0C = (f32)((j % 2) * 260 + 0x22 + sp10[j]);
            func_8014B110(&D_8028F3D0[j]);
            j++;
            if (j == 5) {
                break;
            }
        }
    }
}

/* The six texture-bank filenames, sitting in the run between func_8014D66C's
 * literals and func_8014E8B4's. Their only referent is func_8014E760 below,
 * which is already C, so they are standalone pragmas for the same reason as the
 * three at the head of the file. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/D_80106548.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/D_80106554.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/D_80106564.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/D_80106574.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/D_80106580.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/D_80106588.s")

void func_8014E760(void) {
    Slot *p;
    s32 i;

    for (i = 0; i < 0x28; i++) {
        p = &D_8028DCD0[i];
        D_8028DCD0[i].unk88 = 0;
        D_8028DCD0[i].unk8A = 0;
        p->unk18 = p->unk1C = 0x400;
        p->unk0C = 0;
        p->unk10 = 0;
        p->unk14 = 1;
        p->unk23 = 0xFF;
        p->unk00 = 0;
    }

    func_8014FCF8(&D_8028D8CC, func_80139CA0(D_80106548), 0);
    func_8014FCF8(&D_80289394, func_80139CA0(D_80106554), 0);
    func_8014FCF8(&D_8028D7D8, func_80139CA0(D_80106564), 0);
    func_8014FCF8(&D_8028D8D0, func_80139CA0(D_80106574), 0);
    func_8014FCF8(&D_8028D8D4, func_80139CA0(D_80106580), 0);
    func_8014FCF8(&D_8028F3C8, func_80139CA0(D_80106588), 0);
}

/* Spreads `count` debris sprites evenly around a circle, one call to
 * func_8014E9F4 each. `v` is only ever read back through .x and .z, which is
 * why .y is never initialised -- func_801490AC copies it through untouched and
 * nothing downstream looks at it.
 *
 * The three constants here are this object's own literals rather than externs,
 * and that is load-bearing rather than cosmetic: as `extern const` they are
 * MEMs, which ranks them differently in the global allocator and exchanges
 * $f24 and $f26 between `step` and the hoisted 3.0f. See glover.yaml. */
void func_8014E8B4(s32 arg0, s32 arg1, s32 count, s32 arg3) {
    Vec3f v;
    s32 i;
    f32 step;
    f32 ang;

    step = 6.28 / count;
    ang = func_80147000(6);
    ang = ang / 3.0f;
    for (i = 0; i < count; i++) {
        v.z = 3.0f;
        v.x = 0.0f;
        func_801490AC(&v, &v, ang);
        if (arg3 == 0) {
            v.z = v.z + 1.2;
        }
        func_8014E9F4(arg0, arg1, v.x, v.z, arg3, 0);
        ang = ang + step;
    }
}

/* func_8014E9F4 landed 2026-10-30. The list insert is the inlined copy of
 * this TU's own __inline func_8014AB20 (line 633) -- which is why the counter
 * update comes out symbolic and struct-pinned here (see the D_8028D9C0 note).
 * The kind==0/6 arm is a FLAG OR: p->unk8D = 5 THEN |= 2 (kind 0) / |= 0x10
 * (kind 6); cse folds 5|2/5|0x15 to the constants, but the |= keeps the equiv
 * note off the second setter's pseudo, which is what lets jump2 cross-jump the
 * two sb stores and drop the j. A register local instead reaches the ROM load
 * order but 190/206; every plain-store spelling keeps the j. */
Slot *func_8014E9F4(s32 x, s32 y, f32 arg2, f32 arg3, s32 kind, s32 force) {
    Slot *p;
    s32 i;

    for (i = 0; i < 40; i++) {
        if (D_8028DCD0[i].unk88 == 0) {
            break;
        }
    }
    if (i == 39) {
        if (force == 0) {
            return NULL;
        }
        i = kind;
    }
    p = &D_8028DCD0[i];
    p->unk18 = p->unk1C = 0x400;
    if (kind == 0 || kind == 6) {
        p->unk84 = 0x400;
        p->unk86 = 0x2000;
        p->unk80 = 0xFF;
        p->unk8E = 0xF;
        p->unk8A = 0x14;
        p->unk82 = 0;
        p->unk8D = 5;
        if (kind == 0) { p->unk8D |= 2; } else { p->unk8D |= 0x10; }
        p->unk08 = D_8028D8CC;
    } else if (kind == 1) {
        p->unk8E = 0xF;
        p->unk8D = 7;
        p->unk84 = 0x400;
        p->unk86 = 0xBB8;
        p->unk80 = 0xFF;
        p->unk82 = 0;
        p->unk8A = 0x3C;
        p->unk08 = D_80289394;
    } else if (kind == 2) {
        p->unk8E = 0xF;
        p->unk8D = 0;
        p->unk84 = 0x400;
        p->unk86 = 0x400;
        p->unk80 = 0x64;
        p->unk82 = 0x64;
        p->unk8A = 0x3C;
        p->unk08 = D_8028D7D8;
    } else if (kind == 3) {
        p->unk8E = 0xF;
        p->unk8D = 0;
        p->unk84 = 0x400;
        p->unk86 = 0x400;
        p->unk80 = 0x64;
        p->unk82 = 0x64;
        p->unk8A = 0x3C;
        p->unk08 = D_8028D8D0;
    } else if (kind == 4 || kind == 5) {
        p->unk8E = 0;
        p->unk8D = 8;
        p->unk84 = 0x400;
        p->unk86 = 0x400;
        p->unk80 = 0xFF;
        p->unk82 = 0xFF;
        p->unk8A = 2;
        p->unk08 = D_8028D8D4;
        if (kind == 5) {
            p->unk08 = D_8028F3C8;
        }
    } else {
        func_80139D94("SCREEN DEBRIS");
    }
    func_8014A5C0((ObjB *)p);
    p->unk88 = 1;
    p->unk0C = x;
    p->unk10 = y;
    p->unk14 = 0;
    p->unk74 = arg2;
    p->unk78 = arg3;
    p->unk8C = 0;
    p->unk8F = func_80147000(50);
    func_8014AB20((ObjB *)p);
    p->unk6C = 0;
    return p;
}


void func_8014ED2C(void) {
    s32 i;

    for (i = 0; i < 40; i++) {
        if (D_8028DCD0[i].unk88 != 0) {
            func_8014ED9C(&D_8028DCD0[i]);
        }
    }
}

extern f32 D_8028F938;
extern f32 D_8028F940;
extern f32 D_8028FB84[];
extern f32 D_801ED65C;
extern f32 D_801ED660;
extern f32 D_801ED664;
extern f32 D_801ED668;
typedef struct Env {
    /* 0x00 */ u8 pad00[6];
    /* 0x06 */ u8 unk06;
    /* 0x07 */ u8 pad07[2];
    /* 0x09 */ s8 unk09;
    /* 0x0A */ u8 unk0A;
} Env;
extern Env D_802AAFE0;
extern f32  func_801494CC(f32 a, f32 b);
extern f32  func_801C6000(f32 a);

void func_8014ED9C(Slot *p) {
    Vec3f v;
    f32 ang;
    f32 base;
    s32 m;
    f32 t;
    s32 n;

    if (p->unk08 == D_8028D8D0 || p->unk08 == D_8028D7D8) {
        v.x = 1.0f;
        v.z = 0.0f;
        func_801490AC(&v, &v, D_8028F958[1]);
        p->unk0C = p->unk0C - (v.x * D_8028F938 + v.z * D_8028F940) * (f32)p->unk84 * (f32)p->unk84 / D_801ED65C;
        p->unk0C = p->unk0C + func_801494CC(D_8028FB84[1], D_8028F958[1]) * (f32)p->unk84 * (f32)p->unk84 / D_801ED660;
        if (p->unk0C > 360.0f) {
            p->unk0C = p->unk0C - 400.0f;
        } else if (p->unk0C < -40.0f) {
            p->unk0C = p->unk0C + 400.0f;
        }
        if (p->unk08 == D_8028D8D0) {
            p->unk74 = func_80149724(10.0f, (f32)p->unk8A, 0) * (f32)p->unk84 / 256.0;
            func_801490AC(&v, &v, 1.5707964f);
            t = v.x * D_8028F938 + v.z * D_8028F940;
            p->unk84 = p->unk86 = (f32)p->unk86 + t * D_801ED664;
            if ((f32)p->unk86 > D_801ED668 || p->unk86 < 100) {
                p->unk84 = p->unk86 = D_801ED668;
            }
            n = D_802AAFE0.unk06 >> 1;
            p->unk80 = p->unk82 = (f32)n + (f32)((255 - n) * p->unk84) / D_801ED668;
            p->unk78 = D_802AAFE0.unk09 * 0.25 + (f32)(D_802AAFE0.unk09 * p->unk84) / D_801ED668;
        }
    }

    if (p->unk84 < p->unk86) {
        s32 d = (p->unk86 - p->unk84) / 2;
        if (d > 100) {
            d = 100;
        }
        p->unk84 = p->unk84 + d;
    } else {
        s32 d = (p->unk84 - p->unk86) / 2;
        s32 v;
        if (d < -100) {
            v = p->unk84 + 100;
        } else {
            v = p->unk84 - d;
        }
        p->unk84 = v;
    }

    if (p->unk8E != 0) {
        p->unk8E = p->unk8E - 1;
    } else if (p->unk8A & 1) {
        if (p->unk80 < p->unk82) {
            s32 d = (p->unk82 - p->unk80) / 2;
            if (d > 1) {
                d = 1;
            }
            p->unk80 = p->unk80 + d;
        } else {
            s32 d = (p->unk80 - p->unk82) / 2;
            s32 v;
            if (d < -1) {
                v = p->unk80 + 1;
            } else {
                v = p->unk80 - d;
            }
            p->unk80 = v;
        }
    }

    p->unk23 = p->unk80;
    p->unk18 = p->unk1C = p->unk84;
    if (!(p->unk8D & 8)) {
        p->unk8A = p->unk8A - 1;
    }

    if (p->unk8A == 0 ||
        ((p->unk08 == D_8028D7D8 || p->unk08 == D_8028D8D0) && p->unk10 > 240.0f)) {
        p->unk88 = 0;
        p->unk8C = 0;
        func_8014AAB8((ObjB *)p);
    }

    p->unk0C = p->unk0C + p->unk74;
    p->unk10 = p->unk10 - p->unk78;
    if (p->unk8D & 1) {
        p->unk74 = p->unk74 * 0.9;
        if (p->unk78 > 0.0f || (p->unk8D & 0x10)) {
            p->unk78 = p->unk78 * 0.9;
        }
    }
    if (p->unk8D & 2) {
        p->unk78 = p->unk78 - 0.5;
    }
    if (p->unk8D & 4) {
        t = (f32)p->unk8F;
        ang = t / 2.0f;
        base = (f32)p->unk18;
        if (func_801C6000(ang) > 0.0f) {
            m = (s32)(base * func_801C6000(ang));
        } else {
            m = (s32)(base * -func_801C6000(ang));
        }
        p->unk18 = m + 1;
    }
    p->unk8C = p->unk8C + 1;
    p->unk8F = p->unk8F + 1;
}

void func_8014F38C(void) {
    s32 i;
    u8 *base;
    u8 *p;
    u8 *q;

    i = 0;
    base = D_8028DCF8;
    q = base - 4;
    p = base;
    while (i < 40) {
        func_80141720(p + 0x34);
        func_80141720(q);
        q += 0x90;
        p += 0x90;
        i++;
    }
}
