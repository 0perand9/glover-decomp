/*
 * code_801B7B40 -- vram 0x801B7B40-0x801BB710, 35 functions, 15312 bytes.
 *
 * Object 13 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 49, ROM 0xCDB0..0xCF40
 * (vram 0x8010BDB0..0x8010BF40).  notes/TU_MAP.md's stamp oracle says a
 * file's literals begin at its "$Revision:" pair + 0x24, and
 * 0x8010BDD4 is referenced by func_801B7C0C -- the first
 * rodata-referencing function of this text range.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.
 *
 * LOWER SEAM 0x801B7B40.  FILL -- "ta$5" at 0x801B7B34.
 *
 * UPPER SEAM 0x801BB710.  FILL -- 12 bytes at 0x801BB704, 00000800 00000700 8C003F3F. The third
  word is "lw $zero, 0x3F3F($zero)".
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
 * All 35 functions are C.  func_801BA84C carries one store nothing reads,
 * landed under an owner ruling; the evidence is at the function.
 *
 * What lives here: the hint-givers (Tip) and their text panel, the beams
 * (NodeO), the launchers (NodeN), the screen shake (Quake), the blast, the
 * motion-blur trails (NodeQ, "Blur" to its allocator) and the weather.
 */

#include "common.h"


typedef struct Vec3 { f32 x; f32 y; f32 z; } Vec3;
typedef struct Quat { f32 unk00; f32 unk04; f32 unk08; f32 unk0C; } Quat;

/* src/code_8011C7F0.c's handle/volume record, with the member func_801B889C
 * writes at +0x10 named. */
typedef struct SfxSlot {
    /* 0x00 */ s32 handle;
    /* 0x04 */ s32 unk04;
    /* 0x08 */ s32 vol;
    /* 0x0C */ u8 pad0C[4];
    /* 0x10 */ s16 unk10;
    /* 0x12 */ s16 unk12;
    /* 0x14 */ u8 pad14[8];
} SfxSlot; /* 0x1C */

/* The platform a NodeN or a NodeO can ride on: the members of
 * src/code_80182090.c's Plat that func_801B889C and func_801B922C read, at
 * its offsets. unkD8 is inside that file's padC0. */
typedef struct Plat {
    /* 0x000 */ u8 pad000[0xB4];
    /* 0x0B4 */ Vec3 unkB4;
    /* 0x0C0 */ u8 padC0[0x18];
    /* 0x0D8 */ Vec3 unkD8;
    /* 0x0E4 */ u8 padE4[0x38];
    /* 0x11C */ Quat unk11C;
} Plat;

/* Four registries, all the circular-doubly-linked-with-embedded-sentinel shape
 * this whole region is built out of. They differ in the node's size and in
 * where the count sits past the sentinel, and each difference is visible in the
 * codegen, so they cannot share a type. */

/* A launcher: fires something of kind unk0C from unk38 along unk2C, on a
 * duty cycle of up to six on/off spans. The 0x70-byte layout is
 * src/code_8011C7F0.c's; the members are read off func_801B922C.
 *
 * unk0E and unk0F are two bytes -- func_801B922C tests and clears the first
 * with lbu/sb and divides by the second -- where both this file and that one
 * had carried a single unverified s16. */
typedef struct NodeN {
    /* 0x00 */ struct NodeN *prev;
    /* 0x04 */ struct NodeN *next;
    /* 0x08 */ s16 unk08;
    /* 0x0A */ s16 id;
    /* 0x0C */ u8 unk0C;
    /* 0x0D */ u8 unk0D;
    /* 0x0E */ u8 unk0E;
    /* 0x0F */ u8 unk0F;
    /* 0x10 */ u16 unk10[6];
    /* 0x1C */ u16 unk1C[6];
    /* 0x28 */ s16 unk28;
    /* 0x2A */ s16 unk2A;
    /* 0x2C */ Vec3 unk2C;
    /* 0x38 */ Vec3 unk38;
    /* 0x44 */ Plat *unk44;
    /* 0x48 */ SfxSlot sfx;
    /* 0x64 */ Vec3 unk64;
} NodeN; /* 0x70 */

typedef struct ListN {
    /* 0x00 */ NodeN sentinel;
    /* 0x70 */ s32 count;
} ListN;

extern ListN D_802AAF60;

/* The two actors at 0x802902D8 and 0x8029F978, which src/code_801425D0.c
 * declares as one type under this name, with Beh and Col (the allocator's own
 * tags, "ActBeh%d" and "ActCol%d") at 0xD0 and 0xD8. Only what this object
 * touches: a radius, a centre, a velocity. src/code_8011AB30.c carries the
 * same two vectors as Scene.unk034/unk058 and World.unk034/unk058. */
typedef struct Beh {
    /* 0x00 */ f32 unk00;
} Beh;

typedef struct Col {
    /* 0x000 */ u8 pad000[0x188];
    /* 0x188 */ u8 unk188;
} Col;

typedef struct Stats {
    /* 0x00 */ u8 pad00[4];
    /* 0x04 */ s16 unk04;
} Stats;

typedef struct Actor {
    /* 0x00 */ u8 pad00[0x22];
    /* 0x22 */ s8 unk22;
    /* 0x23 */ u8 pad23[5];
    /* 0x28 */ u32 unk28;
    /* 0x2C */ struct Actor *unk2C;
    /* 0x30 */ f32 unk30;
    /* 0x34 */ Vec3 unk34;
    /* 0x40 */ u8 pad40[0x18];
    /* 0x58 */ Vec3 unk58;
    /* 0x64 */ u8 pad64[0x20];
    /* 0x84 */ f32 unk84;
    /* 0x88 */ f32 unk88;
    /* 0x8C */ u8 pad8C[0x44];
    /* 0xD0 */ Beh *unkD0;
    /* 0xD4 */ Stats *unkD4;
    /* 0xD8 */ Col *unkD8;
} Actor;

extern Actor D_802902D8;
extern Actor D_8029F978;

/* An enemy: 0x300 bytes that open with an Actor (src/code_8019A990.c's Unk300
 * has the same unk022, flags, unk030 and unk034 at the same offsets). */
typedef struct Unk300 {
    /* 0x000 */ Actor actor;
    /* 0x0DC */ u8 pad0DC[0x224];
} Unk300; /* 0x300 */

extern Unk300 D_802996E8[];
extern s32 D_801F0198;
extern s16 D_8028FBF6;

/* The head of src/code_8011AB30.c's Aud. */
typedef struct Aud {
    /* 0x00 */ Vec3 pos;
} Aud;

extern Aud D_8028FA00;
extern Vec3 D_8028F914;
extern Vec3 D_8028F938;
extern Vec3 D_801EC7B0;
extern Vec3 D_801EC7BC;
extern f32 D_801F2110;
extern f32 D_801F2114;
extern f32 D_801F2118;
extern f32 D_801F211C;

/* The 0x80-byte layout is src/code_8011C7F0.c's (SfxSlot at 0x58); the members
 * between are read off func_801B8824 and func_801B889C. */
typedef struct NodeO {
    /* 0x00 */ struct NodeO *prev;
    /* 0x04 */ struct NodeO *next;
    /* 0x08 */ Vec3 unk08;
    /* 0x14 */ Vec3 unk14;
    /* 0x20 */ Plat *unk20;
    /* 0x24 */ Plat *unk24;
    /* 0x28 */ s16 unk28;
    /* 0x2A */ s16 id;
    /* 0x2C */ u8 unk2C;
    /* 0x2D */ u8 unk2D;
    /* 0x2E */ u8 unk2E;
    /* 0x2F */ u8 unk2F;
    /* 0x30 */ u8 unk30;
    /* 0x31 */ u8 unk31;
    /* 0x32 */ s16 unk32;
    /* 0x34 */ u16 unk34[6];
    /* 0x40 */ u16 unk40[6];
    /* 0x4C */ s16 unk4C;
    /* 0x4E */ s16 unk4E;
    /* 0x50 */ f32 unk50;
    /* 0x54 */ f32 unk54;
    /* 0x58 */ SfxSlot sfx;
    /* 0x74 */ Vec3 unk74;
} NodeO; /* 0x80 */

typedef struct ListO {
    /* 0x00 */ NodeO sentinel;
    /* 0x80 */ s32 count;
} ListO;

extern ListO D_802AA7A0;
extern s32 D_802AA794;

/* The timed shake func_801B9894 arms and func_801B9C44 runs. One object:
 * func_801B9C44 reads and decrements the countdown through a single
 * `la $v1` and 0($v1), three words, where a bare scalar -- which is how
 * src/code_8019A990.c, reading it once, has it -- costs four and never puts
 * its address in a register. */
typedef struct Quake {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ s16 unk04;
    /* 0x06 */ s16 unk06;
    /* 0x08 */ s32 unk08;
    /* 0x0C */ f32 unk0C;
    /* 0x10 */ s32 unk10;
} Quake;

extern Quake D_802AA708;

extern s32 D_801EC7F0;
/* The point func_801B9974 measures from. `void *` in src/code_8011C7F0.c and
 * `u8 *` in src/code_8019A990.c; here it goes straight to a Vec3 distance. */
extern Vec3 *D_8028FAC8;
extern s32 D_802004E0;

typedef struct NodeP {
    /* 0x00 */ struct NodeP *prev;
    /* 0x04 */ struct NodeP *next;
    /* 0x08 */ u8 unk08[0x42];
    /* 0x4A */ s16 id;
} NodeP;

/* What the registry at 0x802AA918 holds: a hint-giver, bobbing in place until
 * the player talks to it. src/code_80182090.c walks the same list as `Decal`
 * and names 0x08, 0x20 (an f32) and 0x24. It is NOT a NodeP, which the carve
 * had borrowed for it: 0x4A is not an id here. */
typedef struct Tip {
    /* 0x00 */ struct Tip *prev;
    /* 0x04 */ struct Tip *next;
    /* 0x08 */ Vec3 unk08;
    /* 0x14 */ u8 unk14;
    /* 0x15 */ u8 unk15;
    /* 0x16 */ s16 unk16;
    /* 0x18 */ s16 unk18;
    /* 0x1A */ u8 pad1A[0x12];
    /* 0x2C */ u8 unk2C;
    /* 0x2D */ u8 unk2D;
    /* 0x2E */ u8 pad2E[0x52];
    /* 0x80 */ void *unk80;
    /* 0x84 */ Vec3 unk84;
    /* 0x90 */ s16 unk90;
    /* 0x92 */ s16 unk92;
    /* 0x94 */ u8 pad94[4];
    /* 0x98 */ u8 unk98;
    /* 0x99 */ u8 pad99[0x17];
    /* 0xB0 */ s16 unkB0;
    /* 0xB2 */ u8 padB2[6];
} Tip; /* 0xB8 */

typedef struct ListP {
    /* 0x00 */ Tip sentinel;
    /* 0xB8 */ s32 count;
} ListP;

extern ListP D_802AA918;

/* src/code_8011C7F0.c's 0x60-byte record at 0x801E7530, at its offsets, with
 * the two more members this object reads named inside that file's padding:
 * unk12, and unk56, the language, which that file carries separately as
 * `extern s16 D_801E7586`. unk01 is the level. */
typedef struct Sub {
    /* 0x00 */ s8 unk00;
    /* 0x01 */ s8 unk01;
    /* 0x02 */ s8 unk02;
    /* 0x03 */ s8 unk03;
    /* 0x04 */ u8 unk04;
    /* 0x05 */ u8 unk05[7];
    /* 0x0C */ s16 unk0C;
    /* 0x0E */ s16 unk0E;
    /* 0x10 */ u8 unk10;
    /* 0x11 */ u8 pad11;
    /* 0x12 */ s16 unk12;
    /* 0x14 */ s32 pad14[0x10];
    /* 0x54 */ u8 unk54;
    /* 0x55 */ u8 pad55;
    /* 0x56 */ s16 unk56;
    /* 0x58 */ u8 pad58[4];
    /* 0x5C */ s16 unk5C;
    /* 0x5E */ s16 unk5E;
} Sub; /* 0x60 */

extern Sub D_801E7530[];

/* One entry of a cue table: a line of text and what follows it (0 another
 * line, 1 a new page, 2 the end). D_802AA9D8 is the table in use, one of
 * three by language. */
typedef struct Cue {
    /* 0x00 */ u8 *unk00;
    /* 0x04 */ s32 unk04;
} Cue;

extern Cue D_801EB538[];
extern Cue D_801EBB30[];
extern Cue D_801EC130[];
extern Cue *D_802AA9D8;

/* src/code_8011AB30.c's per-controller record, with three more of its bytes
 * named. */
typedef struct Pad190 {
    /* 0x000 */ s16 stickX;
    /* 0x002 */ s16 stickY;
    /* 0x004 */ u8 pad004[0x32];
    /* 0x036 */ u8 unk036;
    /* 0x037 */ u8 unk037;
    /* 0x038 */ u8 pad038[0x28];
    /* 0x060 */ u8 unk060;
    /* 0x061 */ u8 pad061[0x12F];
} Pad190; /* 0x190 */

extern Pad190 D_801FAA90[];

/* The head of src/code_8014A5C0.c's ObjB, the 0x74-byte screen sprite, at its
 * offsets and with its names. The hint panel is three of them. */
typedef struct ObjB {
    /* 0x00 */ struct ObjB *next;
    /* 0x04 */ struct ObjB *prev;
    /* 0x08 */ void *unk08;
    /* 0x0C */ f32 unk0C;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ s16 unk14;
    /* 0x16 */ s16 unk16;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ u8 unk20;
    /* 0x21 */ u8 unk21;
    /* 0x22 */ u8 unk22;
    /* 0x23 */ u8 unk23;
    /* 0x24 */ u8 pad24[0x50];
} ObjB; /* 0x74 */

extern ObjB D_802AA720;
extern ObjB D_802AA828;
extern ObjB D_802AA8A0;
extern s32 D_801F2104;
extern f32 D_801F2108;
extern u8 D_801F210C;
extern u8 *D_801EAB6C[];
extern u8 D_80202218;
extern u8 D_801EC7D2;
extern u8 D_801F20F0;
extern void *D_802AA798[2];
extern s16 D_802AA700;

/* A fourth sentinel of the same node type, this one not adjacent to a count
 * that any function here touches. */
extern NodeP D_802903C0;

typedef struct Gfx {
    /* 0x00 */ u32 w0;
    /* 0x04 */ u32 w1;
} Gfx;

/* gbi.h's vertex, union and all. The alignment member is not decoration here:
 * every copy of one in this file is four word moves, which move_by_pieces
 * only emits for an object aligned to 4 or more -- the members alone are
 * 2-aligned and would be copied as eight halfwords -- and NodeQ's first vertex
 * array sits at 0x1B0, four bytes past the end of the fifteen 0x1C-byte
 * segments ahead of it. */
typedef struct Vtx_t {
    /* 0x00 */ s16 ob[3];
    /* 0x06 */ u16 flag;
    /* 0x08 */ s16 tc[2];
    /* 0x0C */ u8 cn[4];
} Vtx_t;

typedef union Vtx {
    Vtx_t v;
    long long int force_structure_alignment;
} Vtx;

/* One cross-section of a trail: its two ends and their two alphas. */
typedef struct Seg {
    /* 0x00 */ Vec3 unk00;
    /* 0x0C */ Vec3 unk0C;
    /* 0x18 */ u8 unk18;
    /* 0x19 */ u8 unk19;
} Seg; /* 0x1C */

/* The motion-blur trail: src/code_80182090.c allocates one with the tag "Blur"
 * and calls it that. A ring of fifteen cross-sections and two buffers of the
 * thirty vertices they are drawn from. The two buffers are one [2][30] array:
 * func_801BA84C picks one with unk570 * 0x1E0, and func_801BA5BC fills both
 * the same way spelled either way.
 *
 * NOT RECONCILED with that file: its Blur is the 0x580 bytes it allocates, with
 * an f32 at 0x578, while the list head here is 0x578 bytes of node followed by
 * an s32 count at that same offset. Nothing in this object reads 0x578 off a
 * node, so the node type stops where the head's does. */
typedef struct NodeQ {
    /* 0x000 */ struct NodeQ *prev;
    /* 0x004 */ struct NodeQ *next;
    /* 0x008 */ Seg unk008[15];
    /* 0x1B0 */ Vtx unk1B0[2][30];
    /* 0x570 */ u8 unk570;
    /* 0x571 */ u8 unk571;
    /* 0x572 */ u8 unk572;
    /* 0x573 */ u8 unk573;
    /* 0x574 */ u8 unk574;
    /* 0x575 */ u8 unk575;
    /* 0x576 */ u8 unk576;
    /* 0x577 */ u8 unk577;
} NodeQ; /* 0x578 */

typedef struct ListQ {
    /* 0x000 */ NodeQ sentinel;
    /* 0x578 */ s32 count;
} ListQ;

extern ListQ D_802AA9E0;

extern Gfx *D_80202240;
extern Vtx D_801F2120;
extern Gfx D_801F2130[];

/* The emitter state func_801BB554 fills in and func_801BB1DC runs every frame.
 * One object, not thirteen scalars: func_801BB1DC's spawn loop reads nine of
 * these members off a single hoisted register (0x802AAFE8, offsets -0xE..+2). */
typedef struct Weather {
    /* 0x00 */ s16 unk00;
    /* 0x02 */ s16 unk02;
    /* 0x04 */ s16 unk04;
    /* 0x06 */ s16 unk06;
    /* 0x08 */ s32 unk08;
    /* 0x0C */ u8 unk0C;
    /* 0x0D */ u8 unk0D;
    /* 0x0E */ u8 unk0E;
    /* 0x0F */ u8 unk0F;
    /* 0x10 */ s8 unk10;
    /* 0x11 */ s8 unk11;
    /* 0x12 */ u8 unk12;
} Weather;

extern Weather D_802AAFD8;

/* What func_801B66D4 hands back, as far as this object writes it. unk24,
 * unk70 and the Mat at unkD0 are src/code_8011AB30.c's names for the same
 * three. */
typedef struct Mat {
    /* 0x00 */ u8 unk00[0x18];
    /* 0x18 */ f32 unk18;
} Mat;

typedef struct Pcl {
    /* 0x000 */ u8 pad000[0x24];
    /* 0x024 */ s16 unk24;
    /* 0x026 */ u8 pad026[0x4A];
    /* 0x070 */ f32 unk70;
    /* 0x074 */ u8 pad074[0x5C];
    /* 0x0D0 */ Mat *unkD0;
    /* 0x0D4 */ u8 pad0D4[0x2C];
    /* 0x100 */ s16 unk100;
    /* 0x102 */ s16 unk102;
    /* 0x104 */ u8 unk104;
    /* 0x105 */ u8 unk105;
    /* 0x106 */ u8 unk106;
    /* 0x107 */ u8 unk107;
    /* 0x108 */ u8 pad108[0xC];
    /* 0x114 */ u16 unk114;
    /* 0x116 */ u16 unk116;
} Pcl;

/* A projectile, src/code_801A8E30.c's Obj (0x184 bytes; src/code_8011C7F0.c
 * calls it NodeM): position, velocity, the two 0x38-byte sub-records at 0xEC
 * and two bytes. Of the four sub-record members func_801B922C doubles, the
 * first pair is read with lh and the second with lhu. */
typedef struct Sub2 {
    /* 0x00 */ u8 unk00[0x18];
    /* 0x18 */ s16 unk18;
    /* 0x1A */ s16 unk1A;
    /* 0x1C */ u8 unk1C[0x10];
    /* 0x2C */ u16 unk2C;
    /* 0x2E */ u16 unk2E;
    /* 0x30 */ u8 unk30[8];
} Sub2; /* 0x38 */

typedef struct NodeM {
    /* 0x000 */ struct NodeM *prev;
    /* 0x004 */ struct NodeM *next;
    /* 0x008 */ u8 pad008[0x34];
    /* 0x03C */ Vec3 unk3C;
    /* 0x048 */ u8 pad048[0x18];
    /* 0x060 */ Vec3 unk60;
    /* 0x06C */ u8 pad06C[0x80];
    /* 0x0EC */ Sub2 sub[2];
    /* 0x15C */ u8 pad15C[6];
    /* 0x162 */ u8 unk162;
    /* 0x163 */ u8 unk163;
} NodeM;

extern Vec3 D_801ED3C4;

extern u8 D_801F20F4[][3];

/* src/code_8014A5C0.c's Slot, the debris sprite func_8014E9F4 hands out: the
 * members func_801BB1DC sets, at that file's offsets and types. */
typedef struct Slot {
    /* 0x00 */ u8 pad00[0x74];
    /* 0x74 */ f32 unk74;
    /* 0x78 */ f32 unk78;
    /* 0x7C */ u8 pad7C[4];
    /* 0x80 */ s16 unk80;
    /* 0x82 */ s16 unk82;
    /* 0x84 */ s16 unk84;
    /* 0x86 */ s16 unk86;
    /* 0x88 */ s16 unk88;
    /* 0x8A */ s16 unk8A;
} Slot;

extern u8 D_801F2180;

void func_8014D61C(u8 arg0, u8 arg1, u8 arg2, s16 arg3, s16 arg4);
Slot *func_8014E9F4(s32 x, s32 y, f32 arg2, f32 arg3, s32 kind, s32 force);
void func_801793DC(s32 arg0, u8 arg1, u8 arg2, u8 arg3);

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) < (b) ? (b) : (a))
#define LEN(v) sqrtf((v).x * (v).x + (v).y * (v).y + (v).z * (v).z)

f32 sqrtf(f32);
void func_80145680(u8 arg0);
void *func_801469E4(s16 x, s16 y, u8 r, u8 g, u8 b, u8 a, f32 sx, f32 sy, u8 state, u8 *text, u8 centered);
void func_8014AAB8(ObjB *node);
void func_8014AB20(ObjB *node);
void func_8012A738(u8 r, u8 g, u8 b);
void func_80189E78(Vec3 *pos, Vec3 *dir, u8 arg2, u8 arg3, u8 arg4, u8 arg5, u16 arg6, s16 arg7, f32 arg8, f32 arg9);
void func_801499A0(Vec3 *dst, Vec3 *src, Quat *q);
void func_801785E0(SfxSlot *slot, s32 arg1, s32 arg2, Vec3 *pos, s32 arg4);
void func_80178704(SfxSlot *slot);
void func_80178760(SfxSlot *slot);
void func_801A8E54(NodeM *b);
void func_801A96A8(NodeM *b, s32 arg1, s32 arg2);
NodeM *func_801AA5BC(s32 arg0);
f32 func_80147460(f32 y, f32 x);
void func_80148D0C(Vec3 *a, Vec3 *b, f32 s);
f32 func_801496C8(f32 a);
void func_80160728(Actor *a, f32 arg1);
void func_80167604(s32 arg0);
void func_80174058(s32 arg0);
void func_801743A8(s32 arg0, s32 arg1);
void func_80195D50(Unk300 *o);
void func_801B0DDC(void);
void func_801B13CC(void);
f32 func_80148E48(Vec3 *a, Vec3 *b);
void func_801490AC(Vec3 *dst, Vec3 *src, f32 angle);
void func_80178134(s32 arg0, Vec3 *arg1, s32 arg2, s32 arg3);
void func_801B80A4(Tip *p);
f32 func_80149724(f32 period, f32 offset, s32 t);
void func_8014915C(Vec3 *dst, Vec3 *src, f32 angle, s8 axis);
s32 func_80147000(s32 n);
Pcl *func_801B66D4(s32 arg0, Vec3 *arg1, Vec3 *arg2, s32 arg3, s32 arg4);
void func_80148CC8(Vec3 *dst, Vec3 *a, Vec3 *b, f32 s);

void func_801B889C(NodeO *n);
s32 func_801B8F84(Actor *a, Vec3 *p0, Vec3 *p1);
void func_801B922C(NodeN *n);
void func_801BA7B8(NodeQ *n);
void func_801BA84C(NodeQ *n);

/* Empties the registry and picks the cue table for the current language.
 * Chained, with `next` inner, as func_801B87C4 below. */
void func_801B7B40(void) {
    D_802AA918.sentinel.prev = D_802AA918.sentinel.next = &D_802AA918.sentinel;
    D_802AA918.count = 0;
    switch (D_801E7530[0].unk56) {
    case 0:
        D_802AA9D8 = D_801EB538;
        break;
    case 1:
        D_802AA9D8 = D_801EBB30;
        break;
    case 2:
        D_802AA9D8 = D_801EC130;
        break;
    }
}

/* The local `h`, read at four sites, is required, AND so is having the count be
 * a member of the same object as the sentinel. Both were established by
 * exclusion:
 *
 *  - with the head spelled out at each of its four uses, cc1 reloads it
 *    through a fresh lui/%lo every time, 0/15;
 *  - with the count as a free-standing "extern s32 D_802AA9D0" and the local
 *    kept, sched1 hoists the count's load into the middle of the link stores
 *    and reorg then fills the jr's delay slot with the last store, 14 words
 *    against the ROM's 15 (5/15). Statement order cannot override it -- count
 *    first, count last and an explicit "= count + 1" all give the identical
 *    14-word schedule, the same shape as func_80142A10's closed case.
 *
 * As a member the count's load carries MEM_IN_STRUCT_P and so conflicts with
 * the stores made through Tip *, which is what pins it after them. */
void func_801B7BD0(Tip *n) {
    Tip *h = D_802AA918.sentinel.prev;

    n->next = h;
    n->prev = h->prev;
    h->prev->next = n;
    h->prev = n;
    D_802AA918.count++;
}

/* THIS OBJECT NOW OWNS ITS .rodata RUN -- rcsid run 49, ROM 0xCDB0..0xCF40,
 * declared as a ".rodata, code_801B7B40" subsegment in glover.yaml.  So a
 * function here writes its floating constants as ORDINARY C LITERALS and
 * fixup_asm appends them to that function's pool in first-use order with no
 * alignment, which is what the period assembler did; never as an extern,
 * which would make the constant a MEM instead of a CONST_DOUBLE and move it
 * to a different callee-saved FP register.  notes/MAIN1F_CARVE.md, "Carving
 * the rodata runs", has the mechanism.
 *
 * The pragma below carries the unreferenced 0x24-byte "$Revision:" pair at the
 * head of the run.  Nothing points at it, so rodata migration cannot place it
 * and splat drops it wherever its own ordering falls; it has to lead the
 * file's rodata by hand or every literal in the run lands 0x24 bytes early.
 * It is the only standalone D_* unit left.  The other, the four bytes at
 * 0x8010BE10, was func_801B80A4's "\xA3" string and comes out of cc1 with
 * that function now.  Inside an owned block the order of the units in this .c
 * is the order of the bytes, so the functions stay in address order. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_801B7B40/D_8010BDB0.s")

/* The hint-givers' frame. One that is idle bobs (its two sprite sizes breathe
 * against each other round 48), sheds a spark every other frame and blinks
 * one frame in twenty; one already heard only pulses. Either opens when the
 * player is within 20 units with the button down, or on its own at two fixed
 * moments of two particular levels. An open one is handed to func_801B80A4.
 *
 * What the ROM decided:
 *  - `dir` is declared before `pos`. The first aggregate's address is never a
 *    pseudo and is formed again at each use (0x18($sp), three times); the
 *    second's is one, and lives in $s3 for the whole loop;
 *  - the level and the flag beside it are members of src/code_8011C7F0.c's
 *    Sub. Both are read off one hoisted register (0($s2), 0x11($s2)); as two
 *    scalars neither is hoisted and the function is two words short;
 *  - in the heard arm the image is assigned before the two bytes. The other
 *    way round the 0x8C is at the head of the block and is what reorg copies
 *    into the conversion's `j`, where the ROM has the unk98 store. */
void func_801B7C0C(void) {
    Tip *p;
    Vec3 dir;
    Vec3 pos;
    f32 bob;

    D_801F20F0 = 0;
    for (p = D_802AA918.sentinel.prev; p != &D_802AA918.sentinel; p = p->prev) {
        p->unkB0++;
        if (D_801EC7D2 == 0 && p->unk14 == 0) {
            if (p->unk15 == 0) {
                bob = func_80149724(5.0f, D_802004E0, 0) * 10.0f;
                p->unk90 = bob + 48.0f;
                p->unk92 = 48.0f - bob;
                bob = func_80149724(2.0f, p->unkB0 / 3.0f, 0);
                dir.x = 1.0f;
                dir.y = -0.5f;
                dir.z = 0.0f;
                func_801490AC(&dir, &dir, D_802004E0);
                pos = p->unk08;
                p->unk84.y = p->unk08.y + bob * 4.0f + 10.0f;
                pos.y += bob;
                if (D_802004E0 & 1) {
                    pos = p->unk84;
                    pos.x += func_80147000(7) - 3;
                    pos.y -= 5.0f;
                    pos.z += func_80147000(7) - 3;
                    func_801B66D4(7, &pos, &dir, 0, 0);
                }
                if (func_80147000(0x14) == 1) {
                    p->unk80 = D_802AA798[1];
                } else {
                    p->unk80 = D_802AA798[0];
                }
                p->unk98 = 0xF0;
            } else {
                bob = func_80149724(10.0f, D_802004E0, 0) * 10.0f;
                p->unk90 = bob + 48.0f;
                p->unk92 = 48.0f - bob;
                p->unk98 = (func_80149724(5.0f, p->unkB0 / 3.0f, 0) + 1.0f) * 30.0f + 60.0f;
                p->unk80 = D_802AA798[1];
                p->unk2C = 0x8C;
                p->unk2D = 0x8C;
            }
            if ((func_80148E48(&D_802902D8.unk34, &p->unk08) < 20.0f && D_801FAA90[D_80202218].unk037 != 0)
                || (D_801E7530[0].unk01 == 0 && p->unk18 == 0 && D_802004E0 == 0x14A && D_801E7530[0].unk12 != 0)
                || (D_801E7530[0].unk01 == 9 && p->unk18 == 0 && D_802004E0 == 0x43)) {
                func_80178134(0x3B, &p->unk08, 0x64, 0xBE);
                p->unk14 = 1;
                p->unk15 = 1;
                p->unk16 = 0;
                D_802AA700 = p->unk18;
            }
        }
        if (p->unk14 == 1) {
            D_801F20F0 = 1;
            func_801B80A4(p);
        }
        if (p->unk14 == 2) {
            p->unk14 = 0;
        }
    }
}

/* An open hint: the panel slides in over six frames and fades up over six
 * more, the text is drawn a page at a time (a cue of type 0 continues the
 * page, 1 ends it, 2 ends the hint), the button turns the page or, on the
 * last one, starts the fade and slide back out; at 1012 the hint-giver is
 * released. The pound sign at the foot blinks while there is more to read.
 *
 * What the ROM decided:
 *  - `i` is zeroed at its declaration. Zeroed in the for's own first clause
 *    the entry test is folded to `p->unk18 <= 0`; the ROM compares the
 *    register;
 *  - in the reset block the first panel's position is set before the second
 *    panel's is cleared, and the third's after: the ROM loads 80 and 60 into
 *    $f6/$f8 ahead of 180 and 160 in $f2/$f4, and of the 24 orders of those
 *    four statements only this one (with the flag anywhere) gives that;
 *  - the clear is chained, so that one 0.0 in $f0 feeds both stores; written
 *    twice it is two `sw $zero`;
 *  - the scale is written 0x40 and then 0x400. Both pairs of stores are in
 *    the ROM;
 *  - the page's lines count with `line++` inside the call's argument, which
 *    is what puts the y step at the top of the loop. */
void func_801B80A4(Tip *p) {
    s32 i = 0;
    s32 line;

    func_80145680(1);
    if (p->unk16 == 0) {
        D_801EC7D2 = 1;
        D_802AA720.unk0C = 80.0f;
        D_802AA720.unk10 = 60.0f;
        D_802AA828.unk0C = D_802AA828.unk10 = 0.0f;
        D_802AA8A0.unk0C = 180.0f;
        D_802AA8A0.unk10 = 160.0f;
        func_8014AB20(&D_802AA828);
        func_8014AB20(&D_802AA720);
        D_802AA720.unk18 = 0x40;
        D_802AA720.unk1C = 0x40;
        D_802AA720.unk18 = 0x400;
        D_802AA720.unk1C = 0x400;
        D_802AA720.unk23 = 0;
        D_802AA828.unk18 = 0;
        D_802AA828.unk1C = 0;
        D_802AA8A0.unk1C = 0;
        D_802AA8A0.unk18 = 0;
        D_802AA828.unk23 = 0xC8;
        D_802AA828.unk20 = 0xFF;
        D_802AA828.unk21 = 0xC8;
        D_802AA828.unk22 = 0xFF;
        D_801F210C = 0;
        D_801F2104 = 0;
        D_801F2108 = 1.0f;
        for (; i < p->unk18; i++) {
            while (D_802AA9D8[D_801F2104].unk04 != 2) {
                D_801F2104++;
            }
            D_801F2104++;
        }
    }
    if (p->unk16 < 6) {
        D_802AA828.unk0C += 26.0f;
        D_802AA828.unk10 += 20.0f;
        D_802AA828.unk18 += 0x42A;
        D_802AA828.unk1C += 0x341;
    } else if (p->unk16 < 12) {
        D_802AA828.unk18 = 0x1900;
        D_802AA828.unk1C = 0x1388;
        D_801F210C += 0x2A;
        D_802AA720.unk23 += 0x2A;
        D_802AA828.unk0C = 160.0f;
        D_802AA828.unk10 = 120.0f;
    }
    if (D_801FAA90[D_80202218].unk036 != 0 && p->unk16 >= 13 && p->unk16 < 1000) {
        func_80178134(0xB4, &p->unk08, 0x78, 0x78);
        i = D_801F2104;
        while (D_802AA9D8[i++].unk04 == 0) {
        }
        i--;
        if (D_802AA9D8[i].unk04 == 2) {
            p->unk16 = 1000;
        } else {
            while (D_802AA9D8[D_801F2104++].unk04 == 0) {
            }
        }
    }
    if (p->unk16 == 100) {
        D_802AA8A0.unk1C = 0x400;
        D_802AA8A0.unk18 = 0x400;
        if (D_802004E0 & 4) {
            D_802AA8A0.unk20 = D_802AA8A0.unk21 = D_802AA8A0.unk22 = 0xFF;
        } else {
            D_802AA8A0.unk20 = D_802AA8A0.unk21 = D_802AA8A0.unk22 = 0xC8;
        }
    } else {
        D_802AA8A0.unk1C = 0;
        D_802AA8A0.unk18 = 0;
    }
    if (!(p->unk16 >= 100 && p->unk16 < 1000)) {
        p->unk16++;
    }
    if (p->unk16 >= 1000 && p->unk16 < 1007) {
        D_801F210C -= 0x2A;
        D_802AA720.unk23 -= 0x2A;
    }
    if (p->unk16 >= 1007) {
        D_802AA828.unk0C += 26.0f;
        D_802AA828.unk10 += 20.0f;
        D_801F210C = 0;
        D_802AA828.unk18 -= 0x42A;
        D_802AA828.unk1C -= 0x341;
    }
    if (p->unk16 == 1012) {
        p->unk14 = 2;
        D_801EC7D2 = 0;
        D_801FAA90[D_80202218].unk060 = 1;
        func_8014AAB8(&D_802AA720);
        func_8014AAB8(&D_802AA828);
    }
    i = D_801F2104;
    line = 1;
    func_801469E4(0xA0, 0x41, 0xAA, 0xAA, 0xFF, D_801F210C, D_801F2108, D_801F2108, 1, D_801EAB6C[D_801E7530[0].unk56], 1);
    while (D_802AA9D8[i].unk04 == 0) {
        func_801469E4(0xA0, line++ * 0xF + 0x46, 0xFF, 0xFF, 0xFF, D_801F210C, D_801F2108, D_801F2108, 1, D_802AA9D8[i].unk00, 1);
        i++;
    }
    func_801469E4(0xA0, line * 0xF + 0x46, 0xFF, 0xFF, 0xFF, D_801F210C, D_801F2108, D_801F2108, 1, D_802AA9D8[i].unk00, 1);
    if (D_802004E0 & 8) {
        func_801469E4(0xF5, 0xBE, 0xFF, 0xFF, 0xFF, D_801F210C, D_801F2108, D_801F2108, 1, "\xA3", 1);
    }
    func_80145680(0);
}

/* Chained, with `next` inner: see the note on func_801A6820 in
 * src/code_801A6820.c. Two plain statements make cc1 address one member off
 * the other and the function comes out a word short. */
void func_801B87C4(void) {
    D_802AA7A0.sentinel.prev = D_802AA7A0.sentinel.next = &D_802AA7A0.sentinel;
    D_802AA7A0.count = 0;
}

void func_801B87E8(NodeO *n) {
    NodeO *h = D_802AA7A0.sentinel.prev;

    n->next = h;
    n->prev = h->prev;
    h->prev->next = n;
    h->prev = n;
    D_802AA7A0.count++;
}

/* Runs every enabled node, with D_802AA794 handing each one a phase 60 further
 * on than the last. */
void func_801B8824(void) {
    NodeO *p;

    D_802AA794 = 0;
    for (p = D_802AA7A0.sentinel.prev; p != &D_802AA7A0.sentinel; p = p->prev) {
        if (p->unk30 != 0) {
            func_801B889C(p);
        }
        D_802AA794 += 0x3C;
    }
}

/* A colour channel held to 0..255. The floor is applied to the s16 and the
 * ceiling to an int copy of it, and that split is what the ROM shows at each
 * of func_801B889C's three channels: mask the 16-bit value, sign-extend it
 * into a fresh register, compare and overwrite THAT. Both tests on the s16
 * itself give 324/442 there; on s16 temporaries, 435, three words long. An
 * int local in the caller per channel matches as well as this helper does;
 * the ROM does not say which it was. */
static __inline s32 clamp(s16 x) {
    s32 y;

    if (x < 0) {
        x = 0;
    }
    y = x;
    if (y > 0xFF) {
        y = 0xFF;
    }
    return y;
}

/* One beam's frame: run its on/off cycle (starting and stopping its sound),
 * and while it is on find its two ends -- each either fixed or riding a
 * platform -- draw it twice in a colour that is the node's own, jittered, or
 * now and then a white flash, test both actors against the segment, and put
 * the sound at its midpoint.
 *
 * What the ROM decided:
 *  - the segment count is MIN(MAX(len / 10.0, 5.0), 13.0) with the length
 *    spelled out in the macro argument: the ROM takes the square root four
 *    times, once per expansion, and pools 10.0 and 5.0 twice;
 *  - the flash is one chained assignment, blue innermost;
 *  - func_80189E78's eighth parameter is signed here. unk28 goes to it through
 *    an lh; with the u16 of its definition in src/code_80188F90.c that load is
 *    an lhu. */
void func_801B889C(NodeO *n) {
    Vec3 a;
    Vec3 b;
    Vec3 d;
    s32 count;
    s16 i;
    s16 red;
    s16 green;
    s16 blue;

    if (n->unk4C > 0) {
        n->unk4C--;
        if (n->unk4C == 0) {
            if (n->unk31 != 0) {
                func_80178704(&n->sfx);
                n->unk31 = 0;
                n->unk4C = n->unk34[n->unk4E];
            } else {
                func_801785E0(&n->sfx, 0x3C, 0x3C, &n->unk74, 0x80);
                n->unk31 = 1;
                n->unk4C = n->unk40[n->unk4E];
                n->unk4E = (n->unk4E + 1) % n->unk32;
            }
        }
    }
    if (n->unk31 != 0 && D_802004E0 != 0) {
        if (n->unk20 != NULL) {
            func_801499A0(&a, &n->unk08, &n->unk20->unk11C);
            a.x += n->unk20->unkB4.x;
            a.y += n->unk20->unkB4.y;
            a.z += n->unk20->unkB4.z;
        } else {
            a = n->unk08;
        }
        if (n->unk24 != NULL) {
            func_801499A0(&b, &n->unk14, &n->unk24->unk11C);
            b.x += n->unk24->unkB4.x;
            b.y += n->unk24->unkB4.y;
            b.z += n->unk24->unkB4.z;
        } else {
            b = n->unk14;
        }
        d.x = a.x - b.x;
        d.y = a.y - b.y;
        d.z = a.z - b.z;
        count = MIN(MAX(LEN(d) / 10.0, 5.0), 13.0);
        for (i = 0; i < 2; i++) {
            if ((n->unk28 & 0x10) && func_80147000(10) < 3) {
                red = green = blue = 0xFF;
            } else if (n->unk2F != 0) {
                red = n->unk2C + func_80147000(n->unk2F * 2 + 1) - n->unk2F;
                green = n->unk2D + func_80147000(n->unk2F * 2 + 1) - n->unk2F;
                blue = n->unk2E + func_80147000(n->unk2F * 2 + 1) - n->unk2F;
                red = clamp(red);
                green = clamp(green);
                blue = clamp(blue);
            } else {
                red = n->unk2C;
                green = n->unk2D;
                blue = n->unk2E;
            }
            func_80189E78(&a, &b, red, green, blue, count, 1, n->unk28, n->unk50, n->unk54);
        }
        if ((D_802004E0 & 1) && (n->unk28 & 0x40)) {
            D_801E7530[0].unk0C = 0xEB;
            if (red == 0xFF && green == 0xFF && blue == 0xFF) {
                func_8012A738(0, 0, 0);
            } else {
                func_8012A738(0xD7, 0xD7, 0xFF);
            }
        }
        if (func_801B8F84(&D_802902D8, &a, &b)) {
            func_801743A8(0, 0);
        }
        if (func_801B8F84(&D_8029F978, &a, &b)) {
            func_801B0DDC();
        }
        n->unk74.x = a.x + b.x;
        n->unk74.y = a.y + b.y;
        n->unk74.z = a.z + b.z;
        n->unk74.x *= 0.5;
        n->unk74.y *= 0.5;
        n->unk74.z *= 0.5;
        func_80178760(&n->sfx);
        n->sfx.unk10 = func_80149724(30.0f, D_802004E0, D_802AA794) * 10.0f + 128.0f;
    }
}

/* Whether the actor's sphere touches the segment p0..p1: project its centre
 * onto the segment, reject a foot that falls off either end, and compare the
 * squared distance to the foot with the squared radius.
 *
 * `inv` and `t` are two variables. With the reciprocal kept in `t` until the
 * projection overwrites it the projection lands in $f0, not the ROM's $f4. */
s32 func_801B8F84(Actor *a, Vec3 *p0, Vec3 *p1) {
    Vec3 d;
    Vec3 q;
    f32 len;
    f32 inv;
    f32 t;

    d.x = p1->x - p0->x;
    d.y = p1->y - p0->y;
    d.z = p1->z - p0->z;
    len = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
    if (len == 0.0f) {
        return 0;
    }
    inv = 1.0f / len;
    d.x *= inv;
    d.y *= inv;
    d.z *= inv;
    t = (d.x * a->unk34.x + d.y * a->unk34.y + d.z * a->unk34.z) - (p0->x * d.x + p0->y * d.y + p0->z * d.z);
    if (t < 0.0f || len < t) {
        return 0;
    }
    func_80148CC8(&q, p0, &d, t);
    d.x = a->unk34.x - q.x;
    d.y = a->unk34.y - q.y;
    d.z = a->unk34.z - q.z;
    return d.x * d.x + d.y * d.y + d.z * d.z < a->unk30 * a->unk30;
}

void func_801B9140(void) {
    D_802AAF60.sentinel.prev = D_802AAF60.sentinel.next = &D_802AAF60.sentinel;
    D_802AAF60.count = 0;
}

void func_801B9164(NodeN *n) {
    NodeN *h = D_802AAF60.sentinel.prev;

    n->next = h;
    n->prev = h->prev;
    h->prev->next = n;
    h->prev = n;
    D_802AAF60.count++;
}

void func_801B91A0(NodeN *n) {
    n->next->prev = n->prev;
    n->prev->next = n->next;
    D_802AAF60.count--;
}

void func_801B91D0(void) {
    NodeN *p;

    for (p = D_802AAF60.sentinel.prev; p != &D_802AAF60.sentinel; p = p->prev) {
        if (p->unk0D != 0) {
            func_801B922C(p);
        }
    }
}

/* One launcher's frame: run the duty cycle, and while it is on (and the game
 * clock is running) fire. Kind 8 only sheds particles; the rest take a
 * projectile from func_801AA5BC, aim it -- through the platform's rotation if
 * the launcher rides one -- jitter it, and finish it by type. A launcher that
 * is off lets its sound decay.
 *
 * The ROM divides for the next span's index before it reads the current
 * span's length, which looks like a temporary and is not one: the three
 * statements in the obvious order, index advanced last, are what sched1 turns
 * into that (the same 368 words with or without a temporary, so there is
 * none). A zero-length "on" span restarts the cycle by calling this function
 * again, and returns without the tail call the other paths share. */
void func_801B922C(NodeN *n) {
    Vec3 dir;
    Vec3 pos;
    NodeM *b;
    Pcl *p;
    s32 i;

    if (n->unk28 > 0) {
        n->unk28--;
        if (n->unk28 == 0) {
            if (n->unk0E != 0) {
                n->unk0E = 0;
                n->unk28 = n->unk10[n->unk2A];
            } else {
                if (n->sfx.handle == 0 && n->sfx.unk12 != 0) {
                    func_801785E0(&n->sfx, n->sfx.unk12, 0x46, &n->unk64, n->sfx.unk10);
                }
                n->unk0E = 1;
                n->unk28 = n->unk1C[n->unk2A];
                n->unk2A = (n->unk2A + 1) % n->unk0F;
                if (n->unk28 == 0) {
                    n->unk0E = 0;
                    n->unk28 = 1;
                    func_801B922C(n);
                    return;
                }
            }
        }
    }
    if (n->unk0E != 0 && D_802004E0 != 0) {
        if (n->unk08 == 8) {
            if (func_80147000(10) < 5) {
                dir = n->unk2C;
                dir.y += 1.0f;
                pos = n->unk38;
                pos.x += func_80147000(10) - 5;
                pos.y += func_80147000(10) - 5;
                pos.z += func_80147000(10) - 5;
                func_801B66D4(0x14, &pos, &dir, 0, 0);
            }
        } else {
            b = func_801AA5BC(n->unk0C);
            if (n->unk44 != NULL) {
                func_801499A0(&b->unk60, &n->unk2C, &n->unk44->unk11C);
                func_801499A0(&b->unk3C, &n->unk38, &n->unk44->unk11C);
                b->unk60.x += n->unk44->unkD8.x;
                b->unk60.y += n->unk44->unkD8.y;
                b->unk60.z += n->unk44->unkD8.z;
                b->unk3C.x += n->unk44->unkB4.x;
                b->unk3C.y += n->unk44->unkB4.y;
                b->unk3C.z += n->unk44->unkB4.z;
            } else {
                b->unk3C = n->unk38;
                b->unk60 = n->unk2C;
            }
            if (n->unk0C != 0x12) {
                b->unk60.x += (func_80147000(11) - 5) / 20.0f;
                b->unk60.y += (func_80147000(11) - 5) / 20.0f;
                b->unk60.z += (func_80147000(11) - 5) / 20.0f;
            }
            func_801A96A8(b, 0, 0);
            if (n->unk0C == 4 && D_801E7530[0].unk01 == 0xF) {
                for (i = 0; i < 2; i++) {
                    b->sub[i].unk18 *= 2;
                    b->sub[i].unk1A *= 2;
                    b->sub[i].unk2C *= 2;
                    b->sub[i].unk2E *= 2;
                }
            } else if (n->unk0C == 0x18) {
                func_80178134(0x1B, &b->unk3C, 0x64, 0x64);
                func_801B66D4(0xF, &b->unk3C, &D_801ED3C4, 0, 0);
                for (i = 0; i < 5; i++) {
                    dir.x = b->unk60.x / 2.0f + func_80147000(7) - 3.0f;
                    dir.y = b->unk60.y / 2.0f + func_80147000(7) - 3.0f;
                    dir.z = b->unk60.z / 2.0f + func_80147000(7) - 3.0f;
                    p = func_801B66D4(0x10, &b->unk3C, &dir, 0, 0);
                    if (p != NULL) {
                        p->unk24 = 5;
                        p->unkD0->unk18 = 0.6f;
                        p->unk70 = 0.6f;
                    }
                }
            }
            func_801A8E54(b);
            n->unk64 = b->unk3C;
            b->unk163 = 0xF;
            b->unk162 = 0xF;
        }
    } else if (n->sfx.handle != 0 && D_801E7530[0].unk01 != 0xF) {
        n->sfx.unk04 -= 5;
        if (n->sfx.unk04 <= 0) {
            func_80178704(&n->sfx);
        }
    }
    func_80178760(&n->sfx);
}

/* The three searches below all take an s32 key even though the field is s16,
 * for the reason given on func_801B5458 in src/code_801B4010.c: an s16
 * parameter forces a sign-extending sll into the loop-guard branch's delay
 * slot and the beql degrades to beq. */
NodeN *func_801B97EC(NodeN *n, s32 id) {
    NodeN *p;

    for (p = n->prev; p != &D_802AAF60.sentinel; p = p->prev) {
        if (p->id == id) {
            return p;
        }
    }
    return NULL;
}

NodeP *func_801B9824(NodeP *n, s32 id) {
    NodeP *p;

    for (p = n->prev; p != &D_802903C0; p = p->prev) {
        if (p->id == id) {
            return p;
        }
    }
    return NULL;
}

NodeO *func_801B985C(NodeO *n, s32 id) {
    NodeO *p;

    for (p = n->prev; p != &D_802AA7A0.sentinel; p = p->prev) {
        if (p->id == id) {
            return p;
        }
    }
    return NULL;
}

/* Arms the timed effect at 0x802AA708: a duration (halved, plus one, under
 * flag 4), the rate that carries a phase through arg3 turns in that time, and
 * a start time back-dated so the phase begins at 3*pi/2. Does nothing while
 * D_801EC7F0 is set.
 *
 * __inline and not static, as func_801BA5BC: it is open-coded at the end of
 * func_801B9974. The three doubles are its own pool, at 4 mod 8, and are
 * written as the decimal literals they round from (2*pi and 3*pi to ten
 * figures); 2.0 really is pooled and divided by. */
__inline void func_801B9894(s16 arg0, s16 arg1, s16 arg2, s16 arg3, s32 flags) {
    if (D_801EC7F0 == 0) {
        if (flags & 4) {
            D_802AA708.unk00 = arg0 / 2 + 1;
        } else {
            D_802AA708.unk00 = arg0;
        }
        D_802AA708.unk0C = D_802AA708.unk00 / (f32)(arg3 * 6.283185308);
        D_802AA708.unk08 = D_802AA708.unk0C * 9.424777962 / 2.0 - D_802004E0;
        D_802AA708.unk06 = arg2;
        D_802AA708.unk04 = arg1;
        D_802AA708.unk10 = flags;
    }
}

/* Arms the shake from a distance: nothing beyond `near` of *D_8028FAC8
 * (except on level 0x26, which always shakes), a length and a strength that
 * fall off with distance at a fifth per unit and are capped at 1000, and on
 * level 0x26 five times that, held to 50..800 and 25..400. A shake already
 * running is only replaced from inside its own radius.
 *
 * What the ROM decided:
 *  - `lo = near - d; lo *= 0.2;` is two statements. As one expression the
 *    difference stays in $f0 and the distance goes to $f10; the ROM has the
 *    difference in the variable's own register and the distance in $f12
 *    (168/180 against 180/180);
 *  - the clamps are MIN(MAX(x, lo), hi), both macros on `<`. fold distributes
 *    the outer comparison over the inner ?:, which is the ROM's second test
 *    of `x < lo` after `x < hi` has passed (0x801B9AA8, 0x801B9AEC);
 *  - the tail is func_801B9894 open-coded.
 *
 * This was one word short until tools/fixup_asm.py's pass 0a: `hi *= 5.0f`
 * lands in the delay slot of the first clamp's bc1t, the assembler hoists it,
 * and the ROM has the compare's nop ahead of it (0x801B9A80). */
void func_801B9974(Vec3 *pos, s16 arg1, f32 near, f32 far, s16 arg4, s32 flags) {
    f32 d;
    f32 lo;
    f32 hi;

    if (D_801EC7F0 == 2) {
        return;
    }
    d = func_80148E48(D_8028FAC8, pos);
    if (!(d < near) && D_801E7530[0].unk01 != 0x26) {
        return;
    }
    lo = near - d;
    lo *= 0.2;
    lo = MIN(lo, 1000.0f);
    hi = far - d;
    hi *= 0.2;
    hi = MIN(hi, 1000.0f);
    if (D_801E7530[0].unk01 == 0x26) {
        lo *= 5.0f;
        hi *= 5.0f;
        lo = MIN(MAX(lo, 50.0f), 800.0f);
        hi = MIN(MAX(hi, 25.0f), 400.0f);
    }
    if (D_802AA708.unk00 != 0 && !(D_802AA708.unk04 < d)) {
        return;
    }
    func_801B9894(arg1, lo, hi, arg4, flags);
}

/* Runs the shake: a countdown whose strength eases from unk06 to unk04 along
 * a cosine, spent on whichever of three things the flags ask for -- rolling
 * and jolting the camera (2; 8 makes the jolt a vertical judder that
 * alternates by frame), and kicking the two actors sideways (1).
 *
 * What the ROM decided:
 *  - `v` is never used. The frame is 0x30 where the code accounts for 0x20,
 *    and an aggregate local is given its slot when it is declared, used or
 *    not; what it was, beyond 9 to 16 bytes, is not recoverable;
 *  - func_80147000 takes a SIGNED int in this object: `amp` reaches it through
 *    a bare trunc.w.s, where the u32 of its definition in src/code_80147000.c
 *    makes cc1 expand the float-to-unsigned sequence (13 words longer);
 *  - a vector is indexed by a random axis through the address of its first
 *    member, the struct form being what every other file matches these same
 *    objects with. */
void func_801B9C44(void) {
    Vec3 v;
    f32 amp;
    f32 t;
    s32 axis;

    if (D_802AA708.unk00 > 0) {
        D_802AA708.unk00--;
        t = (func_80149724(D_802AA708.unk0C, D_802AA708.unk08, D_802004E0) + 1.0) / 2.0;
        amp = t * D_802AA708.unk04 + (1.0f - t) * D_802AA708.unk06;
        if (D_802AA708.unk10 & 2) {
            func_8014915C(&D_801EC7BC, &D_801EC7B0, func_80149724(D_801F2118, D_802004E0, 0) * (D_801F211C * MIN(amp, 500.0f)) / 200.0f, 2);
            if (D_802AA708.unk10 & 8) {
                if (D_802AA708.unk00 & 1) {
                    D_8028F914.y += amp / (D_801F2110 * 2.0f);
                    D_8028FA00.pos.y += amp / (D_801F2110 * 2.0f);
                } else {
                    D_8028F914.y -= amp / (D_801F2110 * 2.0f);
                    D_8028FA00.pos.y -= amp / (D_801F2110 * 2.0f);
                }
            } else {
                if (func_80147000(10) < 5) {
                    (&D_8028F938.x)[func_80147000(3)] += amp / (D_801F2110 * 2.0f);
                } else {
                    (&D_8028F938.x)[func_80147000(3)] -= amp / (D_801F2110 * 2.0f);
                }
                if (func_80147000(10) < 5) {
                    (&D_8028FA00.pos.x)[func_80147000(3)] += amp / (D_801F2110 * 4.0f);
                } else {
                    (&D_8028FA00.pos.x)[func_80147000(3)] -= amp / (D_801F2110 * 4.0f);
                }
            }
        }
        amp = (func_80147000(amp) - amp / 2.0f) / D_801F2114;
        axis = func_80147000(2);
        if (axis == 1) {
            axis = 2;
        }
        if (D_802AA708.unk10 & 1) {
            if (D_802902D8.unkD8->unk188 != 0) {
                (&D_802902D8.unk58.x)[axis] += amp * 10.0f / D_802902D8.unkD0->unk00;
            }
            if (D_8029F978.unkD8->unk188 != 0) {
                (&D_8029F978.unk58.x)[axis] += amp * 10.0f / D_8029F978.unkD0->unk00;
            }
        }
    }
}

/* Offset and distance from `pos` to the actor; true when within `range`.
 *
 * __inline and not static: func_801BA0E0 has it open-coded three times. Those
 * copies are also what decide how the result is spelled. `return *dist <=
 * range;` matches here just as well (44/44 either way), but inlined it builds
 * the flag in a scratch register and copies it, `bc1t` over a `li 1`/`li 0`
 * pair, where the ROM sets the caller's variable directly, `bc1f` over
 * `li 0`/`li 1`. */
__inline s32 func_801BA030(Actor *a, Vec3 *pos, f32 range, Vec3 *d, f32 *dist) {
    d->x = a->unk34.x - pos->x;
    d->y = a->unk34.y - pos->y;
    d->z = a->unk34.z - pos->z;
    *dist = sqrtf(d->x * d->x + d->y * d->y + d->z * d->z);
    if (*dist <= range) {
        return 1;
    }
    return 0;
}

/* A blast at `pos`. Every live enemy within pushRange except `skip` is told
 * (func_80195D50); each of the two actors within pushRange is thrown away from
 * the centre in proportion to how far inside it is, with at least 8 of lift
 * up to 12, and each within hitRange takes the hit.
 *
 * What the ROM decided:
 *  - the three distance tests are func_801BA030 open-coded, so that function
 *    is __inline, and its result is `if (...) return 1; return 0;` -- see
 *    there;
 *  - the first actor's velocity is cleared through a pointer. Cleared as three
 *    members of D_802902D8, the y store comes out as 4($s0) off the register
 *    the x store uses; the ROM has y and z absolute and only x through the
 *    register, which is what cse leaves of `v->y` when it knows what `v` is;
 *  - "in neither mode 8 nor 0x15" is `(a == 8 || a == 0x15) == 0`. Spelled `!(...)`, fold
 *    turns it into `a != 8 && a != 0x15` and the two sltiu/or/bnez become
 *    sltu/and/beqz. An inline predicate would do as well; the ROM does not
 *    say which. */
void func_801BA0E0(Vec3 *pos, f32 hitRange, f32 pushRange, Unk300 *skip, f32 arg4, f32 force) {
    Vec3 d;
    f32 dist;
    s32 i;
    s32 hit;
    Vec3 *v;

    for (i = 0; i < D_801F0198; i++) {
        if (D_802996E8[i].actor.unk22 != 0 && &D_802996E8[i] != skip) {
            if (func_801BA030(&D_802996E8[i].actor, pos, pushRange, &d, &dist)) {
                func_80195D50(&D_802996E8[i]);
            }
        }
    }
    hit = func_801BA030(&D_802902D8, pos, hitRange, &d, &dist);
    if (dist < pushRange) {
        if ((D_802902D8.unkD4->unk04 == 8 || D_802902D8.unkD4->unk04 == 0x15) == 0 && D_8028FBF6 == 0) {
            func_80167604(2);
        }
        v = &D_802902D8.unk58;
        v->x = v->y = v->z = 0.0f;
        func_80148D0C(v, &d, (pushRange - dist) * force);
        func_80160728(&D_802902D8, arg4);
        if (D_802902D8.unk58.y < 12.0f) {
            D_802902D8.unk58.y = MIN(D_802902D8.unk58.y + 8.0f, 12.0f);
            func_80160728(&D_802902D8, arg4);
        }
        if (D_8029F978.unk2C == &D_802902D8) {
            func_801B13CC();
        }
        if ((D_802902D8.unkD4->unk04 == 8 || D_802902D8.unkD4->unk04 == 0x15) == 0) {
            D_802902D8.unk28 |= 0x1002000;
            D_802902D8.unk84 = 1.5707964f;
            D_802902D8.unk88 = func_801496C8(func_80147460(D_802902D8.unk58.x, D_802902D8.unk58.z));
            D_802902D8.unkD8->unk188 = 0;
        }
    }
    if (hit) {
        if (D_802902D8.unkD4->unk04 == 8 || D_802902D8.unkD4->unk04 == 0x15) {
            func_801743A8(0, 1);
        } else {
            func_80174058(0);
        }
    }
    hit = func_801BA030(&D_8029F978, pos, hitRange, &d, &dist);
    if (dist < pushRange) {
        func_80148D0C(&D_8029F978.unk58, &d, (pushRange - dist) * force);
        func_80160728(&D_8029F978, arg4);
        if (D_8029F978.unk58.y < 12.0f) {
            D_8029F978.unk58.y = MIN(D_8029F978.unk58.y + 8.0f, 12.0f);
            func_80160728(&D_8029F978, arg4);
        }
        D_8029F978.unkD8->unk188 = 0;
    }
    if (hit) {
        func_801B0DDC();
    }
}

/* Clears a trail: no segment visible, every vertex the template. __inline
 * and not static: it exists at its own address and is also open-coded in
 * func_801BAF8C, where the template is read through four absolute loads
 * instead of the hoisted register it gets here. */
__inline void func_801BA5BC(NodeQ *n) {
    s32 i;

    for (i = 0; i < 15; i++) {
        n->unk008[i].unk18 = 0;
        n->unk008[i].unk19 = 0;
    }
    for (i = 0; i < 30; i++) {
        n->unk1B0[0][i] = D_801F2120;
        n->unk1B0[1][i] = D_801F2120;
    }
}

/* Starts a trail at its first cross-section. */
void func_801BA644(NodeQ *n, Vec3 *a, Vec3 *b, u8 arg3, u8 arg4, u8 arg5, u8 arg6) {
    n->unk575 = 0;
    n->unk576 = 0;
    n->unk571 = arg3;
    n->unk572 = arg4;
    n->unk573 = arg5;
    n->unk574 = arg6;
    n->unk008[n->unk575].unk00 = *a;
    n->unk008[n->unk575].unk0C = *b;
    n->unk008[n->unk575].unk18 = arg3;
    n->unk008[n->unk575].unk19 = arg4;
    n->unk575++;
}

/* Appends a cross-section at the ring's write index. */
void func_801BA700(NodeQ *n, Vec3 *a, Vec3 *b) {
    n->unk008[n->unk575].unk00 = *a;
    n->unk008[n->unk575].unk0C = *b;
    n->unk008[n->unk575].unk18 = n->unk571;
    n->unk008[n->unk575].unk19 = n->unk572;
    n->unk575++;
    if (n->unk575 == 15) {
        n->unk575 = 0;
    }
}

/* Fades every cross-section by the trail's two rates. An alpha of 1 is the
 * floor for a live segment; from there the next step takes it to 0. */
void func_801BA7B8(NodeQ *n) {
    s32 i;

    for (i = 0; i < 15; i++) {
        if (n->unk008[i].unk18 < 2) {
            n->unk008[i].unk18 = 0;
        } else if (n->unk573 < n->unk008[i].unk18) {
            n->unk008[i].unk18 -= n->unk573;
        } else {
            n->unk008[i].unk18 = 1;
        }
        if (n->unk008[i].unk19 < 2) {
            n->unk008[i].unk19 = 0;
        } else if (n->unk574 < n->unk008[i].unk19) {
            n->unk008[i].unk19 -= n->unk574;
        } else {
            n->unk008[i].unk19 = 1;
        }
    }
}

/* The display-list macros func_801BA84C is written with. gSPVertex is the
 * F3DEX one, through gDma1p: the ROM builds `(n << 10) | (16n - 1)` and masks
 * it ONCE to 16 bits (`andi 0xFFFF`). The later form masks the count to 6
 * bits and the size to 10 separately, which is not what the ROM has. */
#define G_VTX 0x04
#define G_TRI2 0xB1
#define _SHIFTL(v, s, w) ((u32)(((u32)(v) & ((0x01 << (w)) - 1)) << (s)))
#define gDma1p(pkt, c, s, l, p) \
    { \
        Gfx *_g = (Gfx *)(pkt); \
        _g->w0 = (_SHIFTL((c), 24, 8) | _SHIFTL((p), 16, 8) | _SHIFTL((l), 0, 16)); \
        _g->w1 = (u32)(s); \
    }
#define gSPVertex(pkt, v, n, v0) gDma1p(pkt, G_VTX, v, ((n) << 10) | (sizeof(Vtx) * (n) - 1), (v0) * 2)
#define __gsSP1Triangle_w1(v0, v1, v2) (_SHIFTL((v0) * 2, 16, 8) | _SHIFTL((v1) * 2, 8, 8) | _SHIFTL((v2) * 2, 0, 8))
#define __gsSP1Triangle_w1f(v0, v1, v2, flag) \
    (((flag) == 0) ? __gsSP1Triangle_w1(v0, v1, v2) : ((flag) == 1) ? __gsSP1Triangle_w1(v1, v2, v0) : __gsSP1Triangle_w1(v2, v0, v1))
#define gSP2Triangles(pkt, v00, v01, v02, flag0, v10, v11, v12, flag1) \
    { \
        Gfx *_g = (Gfx *)(pkt); \
        _g->w0 = (_SHIFTL(G_TRI2, 24, 8) | __gsSP1Triangle_w1f(v00, v01, v02, flag0)); \
        _g->w1 = __gsSP1Triangle_w1f(v10, v11, v12, flag1); \
    }

/* One cross-section into the vertex buffer: nothing for a dead one (which
 * also advances the ring's tail), two vertices otherwise. The three
 * collection loops below are this one body written three times. */
#define SEG() \
    if (n->unk008[i].unk18 == 0 && n->unk008[i].unk19 == 0) { \
        n->unk576++; \
        if (n->unk576 == 15) { \
            n->unk576 = 0; \
        } \
    } else { \
        n->unk1B0[n->unk570][nv].v.ob[0] = n->unk008[i].unk00.x; \
        n->unk1B0[n->unk570][nv].v.ob[1] = n->unk008[i].unk00.y; \
        n->unk1B0[n->unk570][nv].v.ob[2] = n->unk008[i].unk00.z; \
        n->unk1B0[n->unk570][nv].v.cn[3] = n->unk008[i].unk18; \
        nv++; \
        n->unk1B0[n->unk570][nv].v.ob[0] = n->unk008[i].unk0C.x; \
        n->unk1B0[n->unk570][nv].v.ob[1] = n->unk008[i].unk0C.y; \
        n->unk1B0[n->unk570][nv].v.ob[2] = n->unk008[i].unk0C.z; \
        n->unk1B0[n->unk570][nv].v.cn[3] = n->unk008[i].unk19; \
        nv++; \
    }

/* Draws one trail: collects the live cross-sections of the ring, tail to
 * head, into this frame's vertex buffer, then emits them as a triangle strip
 * in batches of thirty vertices that overlap by two.
 *
 * What the ROM decides:
 *
 *  * The batch loop is for (;;) with the test first; a `while (nv > 30)` is
 *    rotated and tests at the foot.
 *  * `i`, the collection loops' index, is the batch index too ($t2
 *    throughout). A separate variable for the batch base scores 430/456.
 *  * The remainder block is INSIDE the loop: moved out behind it, cc1 loses
 *    the strength-reduced `nv * 16 - 1` ($t3) and the one 0xB1000000 the two
 *    triangle loops share, 441/456.
 *
 * `i += nv;` in the remainder arm is a store nothing reads. It is here
 * because the ROM keeps `i` as a plain counter (`addiu $t2,$t2,0x1C` at
 * 0x801BAE5C) and scales it at each use (`sll $v1,$t2,4` at 0x801BADE0 and
 * 0x801BAEB4), where cc1 otherwise strength-reduces it into a byte offset
 * stepped by 0x1C0 (430/456). loop.c leaves an induction variable alone only
 * if it is set a second time in the loop, has two increments there, or has
 * one of its two uses outside it; the last is the 441 variant above, and a
 * second increment of 28 changes the immediate (455/456). So the original
 * assigned `i` once more inside the loop. WHICH statement did it the ROM
 * cannot say -- flow deletes the dead store before any code is emitted -- and
 * advancing the cursor past the vertices just loaded, as the other arm does
 * with `i += 28;`, is the reading taken. Owner ruling, 2026-11-26: "i += nv;
 * does seem like it would be added by a developer". Ten alternatives are
 * scored in notes/code_801B7B40_NOTES.md.
 *
 * The first arm looks unreachable: this object keeps both ring indices below
 * 15 (func_801BA644, func_801BA700 and SEG wrap them), so at most fourteen
 * cross-sections and twenty-eight vertices are collected and `nv > 30` is
 * never true. It is in the ROM all the same (its 27-step loop tests at
 * 0x801BAE4C, `slti $v0,$a3,0x1B`). */
void func_801BA84C(NodeQ *n) {
    s32 i;
    s32 nv = 0;
    s32 k;
    s32 count;

    if (n->unk575 < n->unk576) {
        for (i = n->unk576; i < 15; i++) {
            SEG();
        }
        for (i = 0; i < n->unk575; i++) {
            SEG();
        }
    } else {
        for (i = n->unk576; i < n->unk575; i++) {
            SEG();
        }
    }
    i = 0;
    if (nv < 4) {
        if (n->unk577 != 0xFF) {
            n->unk577++;
        }
        return;
    }
    for (;;) {
        if (nv > 30) {
            gSPVertex(D_80202240++, &n->unk1B0[n->unk570][i], 30, 0);
            for (k = 0; k < 27; k += 2) {
                gSP2Triangles(D_80202240++, k, k + 2, k + 1, 0, k + 1, k + 2, k + 3, 0);
            }
            i += 28;
            nv -= 28;
        } else {
            if (nv != 0) {
                gSPVertex(D_80202240++, &n->unk1B0[n->unk570][i], nv, 0);
                i += nv;
                count = ((nv - 4) / 2 + 1) * 2;
                for (k = 0; k < count; k += 2) {
                    gSP2Triangles(D_80202240++, k, k + 2, k + 1, 0, k + 1, k + 2, k + 3, 0);
                }
            }
            break;
        }
    }
    n->unk570 = 1 - n->unk570;
}

void func_801BAF6C(void) {
    D_802AA9E0.count = 0;
    D_802AA9E0.sentinel.next = &D_802AA9E0.sentinel;
    D_802AA9E0.sentinel.prev = &D_802AA9E0.sentinel;
}

/* Clears a trail and links it in. The head is read at the declaration: the
 * ROM loads it ahead of the open-coded func_801BA5BC. */
void func_801BAF8C(NodeQ *n) {
    NodeQ *h = D_802AA9E0.sentinel.prev;

    func_801BA5BC(n);
    n->unk577 = 0;
    n->next = h;
    n->prev = h->prev;
    h->prev->next = n;
    h->prev = n;
    D_802AA9E0.count++;
}

/* __inline for the same reason as func_801BA5BC: func_801BB128 has it
 * open-coded. */
__inline void func_801BB064(NodeQ *n) {
    if (n->prev != NULL) {
        n->next->prev = n->prev;
        n->prev->next = n->next;
        n->prev = NULL;
        D_802AA9E0.count--;
    }
}

/* Draws every trail, behind one G_DL to the shared render state. */
void func_801BB0A4(void) {
    NodeQ *p;

    if (D_802AA9E0.count != 0) {
        Gfx *g = D_80202240++;

        g->w0 = 0x06000000;
        g->w1 = (u32)D_801F2130;
        for (p = D_802AA9E0.sentinel.prev; p != &D_802AA9E0.sentinel; p = p->prev) {
            func_801BA84C(p);
        }
    }
}

/* Fades every trail, and unlinks one whose unk577 has run past 10 (0xFF marks
 * one that is still being fed). The unlink is func_801BB064 open-coded: written
 * out here instead, loop.c hoists the count's address into a fourth
 * callee-saved register and the function comes out a word long. */
void func_801BB128(void) {
    NodeQ *p;
    NodeQ *next;

    for (p = D_802AA9E0.sentinel.prev; p != &D_802AA9E0.sentinel; p = next) {
        next = p->prev;
        func_801BA7B8(p);
        if (p->unk577 != 0xFF && p->unk577 > 10) {
            func_801BB064(p);
        }
    }
}

/* The emitter's frame: flash the screen while a lightning strike is still
 * counting down, then (while the emitter is on) roll for a new strike if it
 * is the stormy kind, and turn the accumulated rate into drops, unk02 of them
 * per 0x40 of unk08. Drops cycle through three sizes, D_801F2180 keeping the
 * place.
 *
 * What the ROM decided:
 *  - each pair of equal s16 stores is one chained assignment, upper member
 *    inner. Four plain statements reload the colour byte for the second store,
 *    and it is the chain's extra reference to 0x400 that gets that constant,
 *    alone of the three sizes, hoisted into $s3;
 *  - in the two smaller sizes the scale follows the stores. Scale first, and
 *    sched1 interleaves the second multiply ahead of the first store. */
void func_801BB1DC(void) {
    Slot *s;
    s16 i;

    if ((D_802004E0 & 1) && D_802AAFD8.unk0F != 0) {
        D_802AAFD8.unk0F--;
        if (func_80147000(10) & 1) {
            func_8014D61C(0xDC, 0xDC, 0xFF, 0xE6, -0x1E);
        } else {
            func_8014D61C(0, 0, 0, 0xE6, -0x1E);
        }
    }
    if (D_802AAFD8.unk04 == 0) {
        return;
    }
    if (D_802AAFD8.unk04 > 0) {
        D_802AAFD8.unk04--;
    }
    if (D_802AAFD8.unk06 == 2 && D_802AAFD8.unk0F == 0) {
        if (func_80147000(2000) < 5) {
            D_802AAFD8.unk0F = func_80147000(5) + 5;
            func_801793DC(0xF8, func_80147000(0x28) + 0x50, 0x80, func_80147000(0x38) + 0x64);
        }
    }
    D_802AAFD8.unk08 += D_802AAFD8.unk00;
    while (D_802AAFD8.unk08 > 0x40) {
        for (i = 0; i < D_802AAFD8.unk02; i++) {
            s = func_8014E9F4(func_80147000(0x15E), 0, D_802AAFD8.unk10, D_802AAFD8.unk11, D_802AAFD8.unk06, 0);
            if (s == NULL) {
                D_802AAFD8.unk08 %= 0x40;
                return;
            }
            if (D_801F2180 == 0) {
                s->unk84 = s->unk86 = 0x400;
                s->unk80 = s->unk82 = D_802AAFD8.unk0C;
            }
            if (D_801F2180 == 1) {
                s->unk84 = s->unk86 = 0x300;
                s->unk80 = s->unk82 = D_802AAFD8.unk0D;
                s->unk74 *= 0.75;
                s->unk78 *= 0.75;
            }
            if (D_801F2180 == 2) {
                s->unk84 = s->unk86 = 0x200;
                s->unk80 = s->unk82 = D_802AAFD8.unk0E;
                s->unk74 *= 0.5;
                s->unk78 *= 0.5;
            }
            s->unk8A = (s8)D_802AAFD8.unk12 + func_80147000(2);
            D_801F2180++;
            if (D_801F2180 == 3) {
                D_801F2180 = 0;
            }
        }
        D_802AAFD8.unk08 -= 0x40;
    }
}

/* Configures the emitter. The members are written in parameter order, which is
 * not address order. */
void func_801BB554(s16 arg0, s16 arg1, s16 arg2, u8 arg3, u8 arg4, u8 arg5, s8 arg6, s8 arg7, u8 arg8, s16 arg9) {
    D_802AAFD8.unk06 = arg0;
    D_802AAFD8.unk00 = arg1;
    D_802AAFD8.unk02 = arg2;
    D_802AAFD8.unk0C = arg3;
    D_802AAFD8.unk0D = arg4;
    D_802AAFD8.unk0E = arg5;
    D_802AAFD8.unk10 = arg6;
    D_802AAFD8.unk11 = arg7;
    D_802AAFD8.unk12 = arg8;
    D_802AAFD8.unk04 = arg9;
}

/* Spawns a type-0x15 particle in one of five colours and scales its two
 * sizes. The pair of 2147483648.0f the pool ends on are cc1's own, one per
 * float-to-u16 conversion. */
void func_801BB5C4(Vec3 *pos, Vec3 *vel, f32 scale) {
    Pcl *p = func_801B66D4(0x15, pos, vel, 0, 0);

    if (p != NULL) {
        u8 i = func_80147000(5);

        p->unk105 = D_801F20F4[i][0];
        p->unk106 = D_801F20F4[i][1];
        p->unk107 = D_801F20F4[i][2];
        p->unk102 = 0;
        p->unk100 = 0;
        p->unk114 = p->unk114 * scale;
        p->unk116 = p->unk116 * scale;
    }
}
