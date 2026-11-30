/*
 * vram 0x8012C5E0-0x801326F0 (0x6110 bytes, 13 functions), -O2.
 *
 * The per-level frame code: func_8012C5E0 is called once a frame, runs the
 * current level's own function (its switch covers levels 0xD..0x2D; six of
 * them are in this file: the three boss fights func_8012D478, func_8012EFD0
 * and func_801308A4, the flying level func_80131424, the fly-through
 * func_801320E8 with its start func_80132648, and the small ones) and then
 * the level clock. All thirteen functions are C; the only pragma left is
 * the "$Revision:" pair. notes/code_8012C5E0_NOTES.md has what the object
 * taught.
 *
 * Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
 * had no translation unit at all. Method and oracles: notes/MAIN_CARVE.md.
 *
 * rodata run 12: 0x801019D0-0x80101F63, owned (glover.yaml,
 * `[0x29D0, .rodata, code_8012C5E0]`). The "$Revision:" pair at its head is
 * the D_801019D0 pragma below; behind it each function's literals follow in
 * function order: cc1's strings and func_8012C5E0's jump table, then the
 * floats and doubles the period assembler pooled, first use first, with no
 * alignment. Nothing outside 0x8012C5E0-0x801326F0 references into the run,
 * and no function in this object references outside it. The thirteen bytes
 * from 0x80101F63 to the next object's pair are debris, not this object's:
 * a bin subsegment of their own in glover.yaml.
 *
 * LOWER boundary 0x8012C5E0 -- FILL, the 0x00000177 word described as code_8012C2B0.c's upper seam.
 * Corroborated by optimisation level: -O0 below, -O2 here.
 *
 * UPPER boundary 0x801326F0 -- FILL. jr $ra at 0x801326DC, delay slot 0x801326E0, then three words at
 * 0x801326E4 -- 0x00000000 0x00000000 0x00000600. The last is not an
 * instruction, so this is FILL and not a two-word PAD.
 */
#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* The types below are this file's views of objects other files own; a member
 * is named when a function here touches it. */

/* An object's path (Obj+0x38), as src/code_80179810.c has it: a countdown,
 * the direction of travel, the stop being made for and the one last
 * reached. */
typedef struct AnimSeg {
    /* 0x00 */ s16 unk00;
    /* 0x02 */ s16 unk02;
    /* 0x04 */ f32 unk04;
    /* 0x08 */ u8  unk08[4];
} AnimSeg; /* 0x0C */

/* An object's own rotation (Obj+0x2C; src/code_80179810.c's Spin). */
typedef struct Spin {
    /* 0x00 */ u8    pad00[0x28];
    /* 0x28 */ f32   unk28;
    /* 0x2C */ u8    pad2C[0x28];
    /* 0x54 */ f32   unk54;
    /* 0x58 */ u8    pad58[0x14];
    /* 0x6C */ f32   unk6C;
} Spin;

typedef struct Stop {
    /* 0x00 */ Vec3f pos;
} Stop;

typedef struct Path {
    /* 0x00 */ Stop *stops[20];
    /* 0x50 */ s16   unk50;
    /* 0x52 */ u8    pad52[2];
    /* 0x54 */ s8    unk54;
    /* 0x55 */ u8    unk55;
    /* 0x56 */ u8    unk56;
    /* 0x57 */ u8    unk57;
    /* 0x58 */ f32   unk58;
} Path; /* 0x5C */

/* A moving object, the node of the list at 0x802904D4 (src/code_80179810.c's
 * Obj, 0x180 bytes there; it carries an actor at +0x80). */
typedef struct Plat {
    /* 0x000 */ struct Plat *prev;
    /* 0x004 */ struct Plat *next;
    /* 0x008 */ Vec3f unk08;
    /* 0x014 */ u32   unk14;
    /* 0x018 */ u8    pad018[0x14];
    /* 0x02C */ Spin *unk2C;
    /* 0x030 */ u8    pad030[8];
    /* 0x038 */ Path *unk38;
    /* 0x03C */ u8    pad03C[0x30];
    /* 0x06C */ s16   id;
    /* 0x06E */ u8    pad06E[0x12];
    /* 0x080 */ Actor act;
} Obj;


/* A body of water (src/code_801B4010.c's NodeJ): the height of its surface
 * is at +0x30. */
typedef struct NodeJ {
    /* 0x00 */ u8  pad00[0x30];
    /* 0x30 */ f32 unk30;
} NodeJ;

/* What D_80299244 points to: this file reads the float at +4 and stores
 * the one at +0x10. */
typedef struct Unk80299244 {
    /* 0x00 */ u8  pad00[4];
    /* 0x04 */ f32 unk04;
    /* 0x08 */ u8  pad08[8];
    /* 0x10 */ f32 unk10;
} Unk80299244;
extern Unk80299244 *D_80299244;

/* A save slot, six of them at 0x801EAA44 (src/code_80132940.c recovered it;
 * the two words are src/code_8011C7F0.c's). */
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
    /* 0x12 */ u8  pad12[0xA];
} SaveSlot; /* 0x1C */
extern SaveSlot D_801EAA44[];

/* An enemy's own state, the 0x1E4 bytes behind its actor record
 * (src/code_80191120.c's NmeAi, src/code_80197360.c's NmeCfg). */
typedef struct Instr {
    /* 0x00 */ s16 unk00;
    /* 0x02 */ u8  pad02[2];
    /* 0x04 */ Vec3f unk04;
    /* 0x10 */ u8  pad10[0xC];
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ u8  pad20[0x28];
} Instr; /* 0x48 */

typedef struct NmeAi {
    /* 0x000 [0x0E4] */ Instr instr;
    /* 0x048 [0x12C] */ u8    pad048[0x11C];
    /* 0x164 [0x248] */ s16   unk164;
    /* 0x166 [0x24A] */ u8    pad166[0xA];
    /* 0x170 [0x254] */ u8    unk170;
    /* 0x171 [0x255] */ u8    unk171;
    /* 0x172 [0x256] */ u8    pad172[2];
    /* 0x174 [0x258] */ s32   unk174;
    /* 0x178 [0x25C] */ s32   unk178;
    /* 0x17C [0x260] */ u8    pad17C[0xC];
    /* 0x188 [0x26C] */ s32   unk188;
    /* 0x18C [0x270] */ u8    pad18C[8];
    /* 0x194 [0x278] */ s16   unk194;
    /* 0x196 [0x27A] */ s16   unk196;
    /* 0x198 [0x27C] */ u8    pad198[0x38];
    /* 0x1D0 [0x2B4] */ s16   unk1D0[3];
    /* 0x1D6 [0x2BA] */ u8    pad1D6[0xE];
} NmeAi; /* 0x1E4 */

/* One enemy: the 0x300-byte records at 0x802996E8. */
typedef struct Unk300 {
    /* 0x000 */ Actor   actor;
    /* 0x0E4 */ NmeAi   ai;
    /* 0x2C8 */ SfxSlot sfx[2];
} Unk300; /* 0x300 */
extern Unk300 D_802996E8[];

extern Quat D_801E76E0;

/* An actor's model: the chain to the vertex colours of its first mesh
 * (src/code_8011C7F0.c's GfxA/GfxB/GfxC). */
typedef struct MeshC {
    /* 0x00 */ u8  pad00[0x18];
    /* 0x18 */ s8 *unk18;
} MeshC;

typedef struct MeshB {
    /* 0x00 */ u8     pad00[0x14];
    /* 0x14 */ MeshC *unk14;
    /* 0x18 */ u8     pad18[0x24];
    /* 0x3C */ Vec3f *unk3C;
} MeshB;

typedef struct ActSkel {
    /* 0x00 */ u8     pad00[0xC];
    /* 0x0C */ MeshB *unk0C;
} ActSkel;

/* A HUD widget (src/code_8014A5C0.c's Widget, 0x38 bytes) and the frame it
 * shows. */
typedef struct Src {
    /* 0x00 */ u8  pad00[0xC];
    /* 0x0C */ u16 unk0C;
    /* 0x0E */ u16 unk0E;
} Src;

typedef struct Widget {
    /* 0x00 */ struct Widget *prev;
    /* 0x04 */ struct Widget *next;
    /* 0x08 */ Src  *unk08;
    /* 0x0C */ Vec3f unk0C;
    /* 0x18 */ u8    pad18[5];
    /* 0x1D */ u8    unk1D;
    /* 0x1E */ u8    unk1E;
    /* 0x1F */ u8    unk1F;
    /* 0x20 */ u8    unk20;
    /* 0x21 */ u8    unk21;
    /* 0x22 */ s8    unk22;
    /* 0x23 */ s8    unk23;
    /* 0x24 */ u8    pad24[0x14];
} Widget; /* 0x38 */

extern Pad190 D_801FAA90[];

typedef struct Quake {
    /* 0x00 */ s32 unk00;
} Quake;
extern Quake D_802AA708;

extern Actor *D_80269F40[];
extern u8 D_801F0320[];
extern f32 D_801E772C;
extern f32 D_801E7730;
extern f32 D_801E7734;
extern f32 D_801E7738;
extern s32 D_801E773C;
extern f32 D_801E7740;
extern u8 D_801E7744;
extern f32 D_801E7748;
extern Vec3f D_801FA6C0;
extern Vec3f D_801FA6CC;
extern Vec3f D_801FA6D8;
extern Vec3f D_801FA6E4;
extern f32 D_801FA6F0[3];
extern s16 D_801E76F8;
extern u8 D_801E76FA;
extern u8 D_801E76FB;
extern u8 D_801E76FC;
extern u8 D_801E76FD;
extern s32 D_801E7700;
extern s32 D_801E7704;
extern u8 D_801E7708;
extern Obj *D_801FA6A4;
extern Vec3f D_801FA6A8;
extern Vec3f D_801FA6B4;
extern u8 D_801E76F0;
extern u8 D_801E76F1;
extern u8 D_801E76F2;
extern u8 D_801E76F3;
extern Vec3f D_8025D678;
extern Actor D_801FA758;
extern Actor D_801FA840;
extern Widget *D_801FA928[2];
extern Vec3f D_801FA930;
extern Widget D_802892D8;
extern s32 D_801FA6FC;
extern Widget D_801FA700;
extern u8 D_801FA738;
extern s32 D_801FA73C;
extern s32 D_801FA750;


/* One level's entry in the table at 0x801E6910 (src/code_8011C7F0.c's
 * Level): its name, an index into D_801E6790 and its time limit. */
typedef struct Level {
    /* 0x00 */ char name[0x2C];
    /* 0x2C */ s32  unk2C;
    /* 0x30 */ u8   pad30[6];
    /* 0x36 */ u16  unk36;
} Level; /* 0x38 */
extern Level D_801E6910[];

typedef struct LevelBest {
    /* 0x00 */ s16  score;
    /* 0x02 */ char name[4];
} LevelBest; /* 0x06 */
extern LevelBest D_801E6790[];

extern f32 D_801E76D0;
extern s16 D_801E76D4;
extern s16 D_801E76D6;
extern s16 D_801E76D8;
extern s16 D_801E76DA;
extern s16 D_801E76DC;
extern s16 D_801FA6A0;
extern s16 D_801FA754;
extern s16 D_801E7460;
extern s16 D_801E7620;
extern s32 D_801F7D84;
extern s32 D_801F7D88;
extern u8 D_801F92F8[];
extern char *D_801EAEF4[];
extern char *D_801EAB9C[];

/* One of an actor's collision records (ActCol+0x58, 0x24 bytes each;
 * src/code_80191120.c's Hit): a position, a radius and flags. */
typedef struct Hit {
    /* 0x00 */ Vec3f unk00;
    /* 0x0C */ u8    pad0C[0xC];
    /* 0x18 */ f32   unk18;
    /* 0x1C */ f32   unk1C;
    /* 0x20 */ u8    pad20[2];
    /* 0x22 */ u16   flags;
} Hit; /* 0x24 */

typedef struct ActCol {
    /* 0x000 */ u8  pad000[0x58];
    /* 0x058 */ Hit unk058[8];
    /* 0x178 */ Obj *unk178[4];
    /* 0x188 */ u8  unk188;
    /* 0x189 */ u8  unk189;
    /* 0x18A */ u8  pad18A;
    /* 0x18B */ u8  count;
} ActCol; /* 0x18C */

/* What func_801AA5BC and func_801A9054 hand out (src/code_801A8E30.c's Obj):
 * a list node carrying an actor record and two 0x38-byte sub-records. */
typedef struct ChunkSub {
    /* 0x00 */ u8  pad00[0x18];
    /* 0x18 */ s16 unk18;
    /* 0x1A */ s16 unk1A;
    /* 0x1C */ u8  pad1C[0x10];
    /* 0x2C */ s16 unk2C;
    /* 0x2E */ s16 unk2E;
    /* 0x30 */ u8  pad30[8];
} ChunkSub; /* 0x38 */

typedef struct Chunk {
    /* 0x000 */ struct Chunk *prev;
    /* 0x004 */ struct Chunk *next;
    /* 0x008 */ Actor    act;
    /* 0x0EC */ ChunkSub sub[2];
} Chunk;

typedef struct Box {
    /* 0x00 */ Vec3f min;
    /* 0x0C */ Vec3f max;
} Box;

typedef struct Cut {
    /* 0x00 */ u8  pad00[8];
    /* 0x08 */ s32 unk08;
} Cut;
extern Cut *D_801F9628;

extern s32 D_8029F460;
extern Vec3f D_801ED3C4;


/* The 26 records at 0x801F21BC, 0x2C bytes each: a line of text and the
 * eight bytes func_801320E8 copies to D_801F2198 beside it. */
typedef struct Unk801F21BC {
    /* 0x00 */ u8 unk00[0x20];
    /* 0x20 */ u8 unk20[0xC];
} Unk801F21BC; /* 0x2C */
extern Unk801F21BC D_801F21BC[];
extern u8 D_801F2198[];
extern u8 D_802AAFF0;

/* 8-byte records whose first word points to text. */
typedef struct Unk801EAF00 {
    /* 0x00 */ u8 *unk00;
    /* 0x04 */ u8  pad04[4];
} Unk801EAF00;
extern Unk801EAF00 D_801EAF00[];
extern s32 D_801F6CB0;

typedef struct OSContPad {
    /* 0x0 */ u16 button;
    /* 0x2 */ s8  stick_x;
    /* 0x3 */ s8  stick_y;
    /* 0x4 */ u8  errno;
} OSContPad; /* 0x6 */
extern OSContPad D_801FB280[];

extern s32 D_801FA740;
extern s32 D_801FA744;
extern f32 D_801FA748;
extern s32 D_801FA74C;

#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif


typedef struct ObjList {
    /* 0x00 */ s32 count;
    /* 0x04 */ Obj sentinel;
} ObjList;
extern ObjList D_802904D0;

extern Vec3f D_801EE8E4;

f32 sqrtf(f32 x);
s32 func_80139CA0(char *name);
void func_80178A58(s32 arg0, s32 arg1, s32 arg2);
void func_80196610(Unk300 *o);
void func_801743A8(s32 arg0, s32 arg1);
void func_801B0DDC(void);
s32 func_801A2944(f32 a, Actor *b);
void func_8019787C(Unk300 *o);
void func_801B70F8(Vec3f *pos, s32 arg1, f32 arg2, f32 arg3);
void func_80151FD0(struct ActSkel **dst, s32 handle, s32 arg2, s32 arg3);
void func_80133900(Actor *a);
MeshB *func_80152220(MeshB *arg0, s32 arg1);
void func_8015CC70(Vec3f *arg0, Vec3f *arg1);
void func_8015D020(Actor *a);
void func_801B7764(Vec3f *pos, s32 arg1, s32 arg2);
void func_80195D50(Unk300 *o);
void *func_801B66D4(s32 arg0, Vec3f *pos, Vec3f *vel, s32 arg3, s32 arg4);
void func_8010EEF8(char *name, f32 x, f32 y, f32 z, f32 rx, f32 ry, f32 rz, f32 sx, f32 sy, f32 sz, s32 alpha);
void func_8014B7F0(Widget *self, void *desc, s16 arg2);
void func_8014AC1C(void *node, void *after);
s32 sprintf(char *s, const char *fmt, ...);
void func_8011C36C(void);
void func_8011BDE0(void);
void func_8011AB30(void);
void func_8011BBD0(void);
void func_8011BB3C(void);
void func_8012BD44(void);
void func_8012C124(void);
void func_8012D22C(void);
void func_8012D478(void);
void func_8012EFD0(void);
void func_801308A4(void);
void func_8013067C(void);
void func_8013072C(void);
void func_80131424(void);
void func_801320E8(void);
void func_8014A50C(void *o, char *name, s32 x, s32 y, s32 depth, s32 arg5);
void func_80173CE8(s32 arg0);
s32 func_80148F10(Box *b, Vec3f *p);
void func_80167604(s32 a);
void func_8019321C(Unk300 *o);
void func_80197794(Unk300 *o, s16 i, s32 arg2);
void func_801982F0(Unk300 *o);
void func_80133998(void *o, s32 arg1, u8 arg2, u8 arg3, f32 arg4);
void func_801B362C(Actor *arg0, s32 arg1, s32 arg2, f32 arg3);
void func_8018D39C(s32 arg0);
void func_801B760C(Vec3f *v);
f32 func_80147460(f32 y, f32 x);
Chunk *func_801A9054(void *arg0, s32 arg1, s32 arg2);
Chunk *func_801AA5BC(s32 arg0);
void func_801A96A8(Chunk *c, s32 arg1, s32 arg2);
void func_801A8E54(Chunk *c);
void func_801785E0(SfxSlot *slot, s16 arg1, s16 arg2, Vec3f *pos, s16 arg4);
s32 func_80133E24(Actor *a, f32 arg1);
void func_80178704(SfxSlot *s);
void func_801BC43C(void);
void *func_801469E4(s16 x, s16 y, u8 r, u8 g, u8 b, u8 a, f32 sx, f32 sy, u8 state, void *text, u8 centered);
s32 func_801399EC(u8 pad);
void func_80114784(void);
Obj *func_8017DBA0(s32 id);
Obj *func_8017DBD8(Obj *n, s32 id);
void func_8011FF40(s32 level);
void func_80114740(void);
f32 func_8015B524(Vec3f *pos, struct ObjPlane **arg1, void **arg2, struct ActCol *col);
NodeJ *func_801B5458(s32 id);
void func_80130620(Obj *o, s32 stop);
void func_801305D8(s16 id, s16 stop);

/* The unreferenced "$Revision: 1.17 $" / "$Revision: 1.49 $" pair that opens
 * the object's .rodata. Nothing points at it, so splat cannot migrate it
 * into a function and it leads the file by hand. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_8012C5E0/D_801019D0.s")

/* The per-level frame: unless the level is over (D_801EC7D2), the level's own
 * frame function; then the level's clock. The clock starts D_801E76D4 seconds
 * in (a "second" is D_801FA6A0 frames, 20 or 17 by osTvType), counts
 * D_801FA754 down from the level table's limit with a tick sound, pulses the
 * digits for ten frames after each tick (D_801E76D0), and at zero ends the
 * level: D_801EC7D2 is set, "time up" grows in over ten frames and
 * func_80128DF8 is called when D_801E76DC has run down. A limit of -1 is no
 * clock, except that with save flag unk11 == 2 the level gets one anyway
 * (4 at frame 0, then the best time on record).
 *
 * What the ROM decided:
 *  - `case 0xD: break;` exists: the table's first entry is level 0xD
 *    (addiu -0xD, sltiu 0x21) and it leads to the default. Without it the
 *    table starts at 0xE. Where it stood among the cases is not shown.
 *  - D_801FA6A0 is set by if/else, not ?:. The ROM reloads the level and
 *    D_801FA754 behind it (0x8012C7F0, 0x8012C840): two stores in two arms
 *    end cse's block where a conditional expression does not (the ?: also
 *    comes out with the arms the other way round).
 *  - `D_801E76DA + 1 - D_801E76DC`: fold makes `a - (b - 1)` of it, which is
 *    what the ROM computes (addiu -1 on DC, then subu), and makes
 *    `(a + 1) - b` of `a - (b - 1)` written out.
 *  - the second "%d:%02d" passes s16 values (sll/sra 16 on quotient and
 *    remainder, 0x8012CF74, 0x8012CF8C); the first passes ints.
 *  - func_80128DF8 is called in both arms: with ?: in the argument the
 *    zero for $a1 is scheduled ahead of the test and fills the slot at
 *    0x8012D1D8, which the ROM leaves empty.
 *  - sp30 is eight bytes or fewer: the frame has 16 bytes of locals, and 8
 *    of them are a slot the compiler makes for itself. char[4], [6], [7]
 *    and [8] are byte-identical; [9] grows the frame by 8. CHOICE of 8.
 *  - the scalars at 0x801E76D0..DC, 0x801FA6A0 and 0x801FA754 are reached
 *    by absolute address at every reference, also where one is read and
 *    written back in a block (0x8012CEF4, 0x8012D1B4, 0x8012CB28).
 *
 * func_801469E4's alpha takes a float: the conversion is the unsigned kind
 * (the compare against 2^31 at 0x8012CC28, 0x8012CD84, 0x8012CE60). */
void func_8012C5E0(void) {
    char sp30[8];

    if (D_801EC7D2 == 0) {
        switch (D_801E7530[0].unk01) {
        case 0xD:
            break;
        case 0x27:
            func_8011C36C();
            break;
        case 0x12:
            func_8012D478();
            break;
        case 0x17:
            func_8012D22C();
            break;
        case 0x21:
            func_8012EFD0();
            break;
        case 0x1C:
            func_801308A4();
            break;
        case 0x28:
            func_80131424();
            break;
        case 0xE:
            func_8011BDE0();
            break;
        case 0x13:
            func_8011AB30();
            break;
        case 0x1D:
            func_8011BBD0();
            break;
        case 0x22:
            func_8011BB3C();
            break;
        case 0x18:
            func_8013067C();
            break;
        case 0x2A:
            func_8013072C();
            break;
        case 0x2B:
            func_8012BD44();
            break;
        case 0x2C:
            func_8012C124();
            break;
        case 0x2D:
            func_801320E8();
            break;
        }
    }
    func_80145680(0);
    if (D_801E7530[0].unk01 == 0x13) {
        sprintf(sp30, "%d/%d", D_801F7D88, D_801F7D84);
        func_801469E4(0xA0, 0xD2, 0xFF, 0xFF, 0xFF, 0xFF, 0.8f, 0.8f, 1, sp30, 1);
    }
    if (D_802004E0 == 0) {
        D_801E76DC = 0;
        D_801FA754 = D_801E6910[D_801E7530[0].unk01].unk36;
        if (D_80000300 == 0) {
            D_801FA6A0 = 17;
        } else {
            D_801FA6A0 = 20;
        }
        if (D_801FA754 == -1 && D_801EAA44[D_801EAB24].unk11 == 2 && D_801E7530[0].unk03 != 0 && D_801E7530[0].unk01 < 0x2E && D_801E7530[0].unk01 != 0x2A && D_801EC7F0 == 0) {
            D_801FA754 = D_801E76D4 = 4;
        } else if (D_801FA754 != -1) {
            D_801E76D4 = 0;
        }
    }
    if (D_802004E0 == D_801E76D4 * D_801FA6A0) {
        D_801FA754 = D_801E6910[D_801E7530[0].unk01].unk36;
        if (D_801FA754 == -1 && D_801EAA44[D_801EAB24].unk11 == 2 && D_801E7530[0].unk03 != 0 && D_801E7530[0].unk01 < 0x2E && D_801E7530[0].unk01 != 0x2A && D_801EC7F0 == 0) {
            D_801FA754 = D_801E6790[D_801E6910[D_801E7530[0].unk01].unk2C].score;
        }
        if (D_801FA754 == -1) {
            return;
        }
        func_8014A50C(&D_801F92F8, "clock.bmp", 0xA0, 0x1E, 2, 1);
    }
    if (D_801FA754 == -1) {
        return;
    }
    if (D_801E7530[0].unk54 & 1) {
        return;
    }
    if (D_801EC7D2 == 0 && D_802004E0 % D_801FA6A0 == 0 && D_802004E0 != 0 && D_801E7460 == 0 && D_801E7620 == 0 && D_801FA754 > 0) {
        if (D_801E76D4 != 0 && D_801E76D4 * D_801FA6A0 >= D_802004E0) {
            func_801793DC(D_801E76D6, 0xC8, 0x80, 0x80);
        } else if (D_802004E0 % (D_801FA6A0 * 2) != 0) {
            func_801793DC(D_801E76D8, 0x8C, 0x80, 0x82);
        } else {
            func_801793DC(D_801E76D8, 0x8C, 0x80, 0x6E);
        }
        D_801FA754--;
        D_801E76D0 = 10.0f;
        if (D_801FA754 == 0 && D_802004E0 >= D_801E76D4 * D_801FA6A0) {
            D_801EC7D2 = 1;
            D_801E76DC = D_801E76DA;
        }
    }
    if (D_801E76D0 != 0.0f) {
        if (D_802004E0 >= D_801E76D4 * D_801FA6A0 - 1) {
            if (D_801E76D4 != 0 && D_801E76D4 * D_801FA6A0 + 15 >= D_802004E0) {
                func_801469E4(0xA0, 0x6E, 0xFF, 0xFF, 0xFF, 255.0f - (11.0f - D_801E76D0) * 25.0f, ((10.0f - D_801E76D0) / 10.0f + 1.0f) * 2.0f, ((10.0f - D_801E76D0) / 10.0f + 1.0f) * 2.0f, 1, D_801EAEF4[D_801E7530[0].unk56], 1);
            }
            sprintf(sp30, "%d:%02d", (D_801FA754 + 1) / 60, (D_801FA754 + 1) % 60);
            func_801469E4(0xA0, 50.0f - (10.0f - D_801E76D0) * 4.0f, 0xFF, 0xFF, 0xFF, 255.0f - (11.0f - D_801E76D0) * 25.0f, (10.0f - D_801E76D0) / 10.0f + 0.8, (10.0f - D_801E76D0) / 10.0f + 0.8, 1, sp30, 1);
        } else {
            sprintf(sp30, "%d", D_801FA754);
            func_801469E4(0xA0, 0x6E, 0xFF, 0xFF, 0xFF, 255.0f - (11.0f - D_801E76D0) * 25.0f, ((10.0f - D_801E76D0) / 10.0f + 1.0f) * 2.0f, ((10.0f - D_801E76D0) / 10.0f + 1.0f) * 2.0f, 1, sp30, 1);
        }
        D_801E76D0 -= 1.0f;
    }
    if (D_802004E0 >= D_801E76D4 * D_801FA6A0) {
        sprintf(sp30, "%d:%02d", (s16)(D_801FA754 / 60), (s16)(D_801FA754 % 60));
        func_801469E4(0xA0, 0x32, 0xFF, 0xFF, 0xFF, 0xFF, 0.8f, 0.8f, 1, sp30, 1);
    } else {
        func_80173CE8(2);
        if (D_801FA754 == 1) {
            sprintf(sp30, D_801EAEF4[D_801E7530[0].unk56]);
        } else {
            sprintf(sp30, "%d", D_801FA754 - 1);
        }
        func_801469E4(0xA0, 0x6E, 0xFF, 0xFF, 0xFF, 0xFF, 2.0f, 2.0f, 1, sp30, 1);
    }
    if (D_801FA754 == 0 && D_802004E0 >= D_801E76D4 * D_801FA6A0) {
        if (D_80290428 != D_801E7530[0].unk03 * 4 + 0x1E) {
            func_80177A14(D_801E7530[0].unk03 * 4 + 0x1E);
        }
        func_801469E4(0xA0, 0x78, 0xFF, 0xFF, 0xFF, 0xFF, MIN((f32)(D_801E76DA + 1 - D_801E76DC) / 10.0, 1.0), MIN((f32)(D_801E76DA + 1 - D_801E76DC) / 10.0, 1.0), 1, D_801EAB9C[D_801E7530[0].unk56], 1);
    }
    if (D_801E76DC != 0) {
        D_801E76DC--;
        if (D_801E76DC == 0) {
            if (D_801EAA44[D_801EAB24].unk11 == 2) {
                func_80128DF8(0x17, 0, 0);
            } else {
                func_80128DF8(5, 0, 0);
            }
        }
    }
}

/* Keep the player and the ball inside a circle of radius 1100 about the
 * origin (their positions are normalised and scaled back out to it), and
 * while enemy 0 is not in state 1 turn object 1: for the first 60 frames
 * (the enemy's unk188 counts them) about the axis at 0x801E76E0, by pi, and
 * after that not at all.
 *
 * The positions go through the vector macros (notes/code_80162BE0/README.md):
 * the ROM forms &actor.unk34 once in $s0, reads x at 0($s0) and z by absolute
 * address. With direct members cse relates the two and z is 8($s0): 104
 * instructions for 106. */
void func_8012D22C(void) {
    Obj *o;

    if (VEC_LEN_XZ(&D_802902D8.unk34) > 1100.0f) {
        func_80149604(&D_802902D8.unk34);
        VEC_SCALE_XZ(&D_802902D8.unk34, 1100.0f);
    }
    if (VEC_LEN_XZ(&D_8029F978.unk34) > 1100.0f) {
        func_80149604(&D_8029F978.unk34);
        VEC_SCALE_XZ(&D_8029F978.unk34, 1100.0f);
    }
    if (D_802996E8[0].actor.unk22 != 1) {
        o = func_8017DBA0(1);
        if (D_802996E8[0].ai.unk188++ < 60) {
            func_80149568((Vec3f *)&D_801E76E0);
            o->unk2C->unk28 = 3.1415927f;
            o->act.unk28 |= 0x4000;
            func_80148C3C(&o->act.unkAC, &D_801E76E0);
        } else {
            o->act.unkAC.w = 0.0f;
        }
    }
}


/* Set an actor's speed (ActBeh.unk0C, with unk04 at 0.8 of it) and the rate
 * of its animation segment 15 from one of three presets.
 *
 * `__inline`, not static: the ROM has it here out of line and open-coded
 * three times in func_8012D478 (0x8012D520, 0x8012E4B0, 0x8012EC98), each
 * copy with the same six constants pooled again.
 *
 * `speed` and `rate` are read unassigned when `kind` is not 1, 2 or 3, and
 * that is the ROM's: 0x8012D3F0 (kind < 1) and 0x8012D3FC (kind > 3) jump
 * straight to the stores at 0x8012D43C, which write $f0 and $f4 with nothing
 * on those paths having set either (the loads at 0x8012D408..0x8012D438 are
 * all skipped). Built with an assignment: initialisers at the declarations
 * 43 instructions for 41, a `default:` arm 45. */
__inline void func_8012D3D4(Actor *a, s32 kind) {
    f32 speed;
    f32 rate;

    switch (kind) {
    case 3:
        speed = rate = 1.0f;
        break;
    case 2:
        speed = 1.6f;
        rate = 1.4f;
        break;
    case 1:
        speed = 2.3f;
        rate = 2.0f;
        break;
    }
    a->unkD0->unk0C = speed;
    a->unkD0->unk04 = a->unkD0->unk0C * 0.8;
    a->unkDC->unk48[15].unk04 = rate;
}

/* The frame of level 0x12: the fight with enemy 0 and its boxing glove on a
 * spring (the actor at 0x801FA840, "spring.ndo", later "boxingg.ndo"), with
 * a second actor at 0x801FA758 ("klospie.ndo") that is put on the enemy's
 * collision record 1 while its animation 0 is between frames 41 and 51 and
 * thrown at the player after that. Frame 0 sets both up; every frame the
 * camera follows the player from half his position; the ball, rolling fast
 * enough over object 1, 2 or 6, sets the glove off (`hit`), and what the
 * glove then does depends on the hits the enemy has left (unkD4->unk00:
 * 3 it is launched, 2 it becomes the boxing glove, 1 it drops as a weight).
 * D_801E76F0 and F1 are its two fuses, F2 and F3 flags of the last phase.
 *
 * func_8012D3D4 IS AN `__inline`: it is open-coded here three times (frame
 * 0, 0x8012D4EC; after the second hit, 0x8012E488; after the bomb,
 * 0x8012EC74) and all three copies come out of the call, each with the six
 * constants pooled again and each with the ROM's registers: the copy at
 * 0x8012E488 keeps `speed`/`rate` in $f26/$f24 and the one at 0x8012EC74 in
 * $f30/$f28, and both read them unassigned on the default path exactly as
 * the out-of-line body does.
 *
 * What the ROM decided:
 *  - `hit` is an s16: the test at 0x8012E05C goes through a copy
 *    (`addu $v0,$s4,$zero` in four places) and the variable is allocated
 *    ahead of the block-local addresses ($s4). As an s32 it is tested in
 *    place and lands in $s5 (1717/1750 LCS).
 *  - in the two blocks that set it, the path's countdown is stored BEFORE
 *    `hit = 1` (its 1 is a constant of its own, 0x8012DE74) and the two
 *    stores behind it take their 1 from `hit`'s register.
 *  - three pointers to the enemy: `o` ($s3, the record: its ActStats, its
 *    instruction, its sound slot, the calls that take the record), `a`
 *    ($s2, the actor: unkD0, unkD8, unkDC, position, unk22) and `ai` ($s6,
 *    `&o->ai`, read only in the last test but one). One variable for the
 *    three does not give the ROM's `addu $s2,$s3,$zero` / `addiu
 *    $s6,$s3,0xE4`.
 *  - the camera block's order: the target's y is raised before
 *    D_8028F9C8.unk100 is pointed at it, and unk14C is set behind unk15C
 *    (the other way round, 1708/1750).
 *  - `sp28.y = 0.0f` and `sp18.y = 0.0f` stand IN FRONT of the calls that
 *    then fill those vectors (the stores are in the calls' delay slots,
 *    0x8012D7B4, 0x8012DBB0, 0x8012DFCC). They are live: func_80149318 and
 *    func_80149428 (src/code_80147000.c) write x and z only. Without the
 *    first the function is a word short.
 *  - `unk058[1].unk1C = unk058[1].unk18 = 20.0f` is a chain (one load of
 *    the pointer, 0x94 stored first); as two statements the pointer is
 *    loaded twice (1748/1750).
 *  - `unk78.y = unk84.y = func_80147460(...)`, `unkBC.x = .y = .z` and the
 *    velocity's `x = y = z = 0.0f` are chains (stores right to left).
 *  - `D_801FA840.unk34.y += (D_802004E0 & 1) * 5` stands ahead of the two
 *    unk90 stores: it is then the first address of the object in its block
 *    and stays in a register (`la $a0` / 0($a0), 0x8012EAB0).
 *  - `MIN(unk54 * 2.0f, 1.0f) * 1000.0f`: fold multiplies both arms, so the
 *    constant arm is the integer 1000 (0x8012EDD4).
 *  - 0x8012DB24 is func_80133E24's test written out
 *    (`unk4C >= 51.0f && unk4C < unk0C + 51.0f`); the same function is
 *    called at 0x8012E3E0 and 0x8012EF30.
 *  - VEC_LEN_XZ / VEC_SCALE_XZ on the ball's position at 0x8012D7E0 are
 *    REQUIRED (direct members: 1748 instructions for 1750). The other
 *    macro sites (VSCALE on D_801FA930 and on the two locals, VSUB, VADD,
 *    VEC_LEN_XZ on the ball's velocity) are byte-identical with direct
 *    members: CHOICE.
 *
 * func_80147000 is called once, with an integer constant. */
void func_8012D478(void) {
    s16 hit = 0;
    Unk300 *o = D_802996E8;
    NmeAi *ai = &o->ai;
    Actor *a = &o->actor;
    Obj *p;
    Chunk *c;
    Vec3f sp18;
    Vec3f sp28;

    if (D_802004E0 == 0) {
        func_8012D3D4(a, D_802996E8[0].actor.unkD4->unk00);
        D_801E76F1 = 0;
        D_801E76F0 = 0;
        D_801E76F2 = 0;
        D_801E76F3 = 0;
        D_801FA758.unk28 |= 4;
        func_80142928(&D_801FA758, "klospie.ndo", 0.0f, 600.0f, 0.0f, 0x11);
        D_801FA758.unkBC.x = 0.05f;
        D_801FA758.unkBC.y = 0.05f;
        D_801FA758.unkBC.z = 0.05f;
        func_8015C840(&D_801FA758);
        func_80142928(&D_801FA840, "spring.ndo", 0.0f, 0.0f, 0.0f, 0x17);
        D_801FA840.unkBC.x = 0.05f;
        D_801FA840.unkBC.y = 0.05f;
        D_801FA840.unkBC.z = 0.05f;
        D_801FA840.unk28 |= 4;
        func_8015C840(&D_801FA840);
        D_801FA840.unkD0->unk48 = 20.0f;
        D_801FA840.unkD0->unk18 = 0.9f;
        D_801FA840.unkD0->unk08 = 28.0f;
        D_801FA840.unkD0->unk0C = 28.0f;
        D_801FA840.unkD8->unk058[0].unk18 = 20.0f;
        D_801FA840.unkD0->unk20 = 0.5f;
        D_801FA840.unk70 = 0.9f;
        D_801FA840.unk78.x = 1.5707964f;
        func_801785E0(&o->sfx[0], 0x20, 0x64, &D_801ED3C4, 0x64);
    }
    func_8015D020(&D_801FA840);
    if (func_801A2944(228.0f, &o->actor)) {
        func_80178134(0xDB, &o->actor.unk34, 0x64, 0x80);
    }
    if (D_8029F978.unkD8->unk189 == 0 && D_8029F978.unkD8->unk178[2] != NULL && D_8029F978.unkD8->unk178[2]->id == 10) {
        p = func_8017DBD8(&D_802904D0.sentinel, 10);
        sp28.y = 0.0f;
        func_80149318(&sp18, &D_8029F978.unk34);
        func_801490AC(&sp18, &sp18, p->unk2C->unk54);
        func_80149428(&sp28, &sp18, &D_8029F978.unk34);
        VEC_SCALE_XZ(&sp28, VEC_LEN_XZ(&D_8029F978.unk34) / 300.0f);
        func_8015CC70(&D_8029F978.unk58, &sp28);
    }
    if (D_801F9628->unk08 == 0) {
        D_801FA930 = D_802902D8.unk34;
        VSCALE(&D_801FA930, 0.5);
        D_801FA930.y += VEC_LEN_XZ(&D_802902D8.unk34) / 6.0f;
        D_8028F9C8.unk100 = &D_801FA930;
        D_8028F9C8.unk160 = 100.0f - VEC_LEN_XZ(&D_802902D8.unk34) / 3.0f;
        D_8028F9C8.unk15C = VEC_LEN_XZ(&D_802902D8.unk34) * 0.9 + 100.0;
        D_8028F9C8.unk14C = 1;
        D_8028F9C8.unk150 = func_80147460(D_802902D8.unk34.x, D_802902D8.unk34.z);
        D_8028F9C8.unk154 = 1.3f;
    }
    if (o->ai.instr.unk00 == 7 && o->ai.instr.unk1C == 0 && a->unkDC->unk02 == 0xF) {
        func_8016049C(a, a->unkD0->unk04, a->unkD0->unk0C);
    }
    if (a->unkDC->unk02 == 0) {
        if (a->unkDC->unk4C >= 41.0f && a->unkDC->unk4C < 51.0f) {
            D_801FA758.unk34 = a->unkD8->unk058[1].unk00;
        } else {
            D_801FA758.unk34.y = -200.0f;
        }
        if (a->unkDC->unk4C >= 51.0f && a->unkDC->unk4C < a->unkDC->unk0C + 51.0f) {
            c = func_801A9054(o, 0x10, 0);
            c->act.unkAC.x = 1.0f;
            c->act.unkAC.y = 0.0f;
            c->act.unkAC.z = 0.0f;
            c->act.unkAC.w = 0.3f;
            c->act.unkD0->unk1C = 1.0f;
            sp18.y = 0.0f;
            func_80149428(&sp18, &D_802902D8.unk34, &c->act.unk34);
            sp28 = sp18;
            func_80149568(&sp18);
            VSCALE(&sp18, VEC_LEN_XZ(&sp28) / 12.0f);
            sp18.y = 8.0f;
            c->act.unk58 = sp18;
            VSUB(&sp28, &D_802902D8.unk34, &D_8025D678);
            VSCALE(&sp28, 1.5);
            VADD(&c->act.unk58, &c->act.unk58, &sp28);
            func_80178134(0xA7, &c->act.unk34, 0x64, 0x64);
        }
    }
    if (D_8029F978.unkD8->unk178[2] != NULL && (func_8015C4C8() == 0 || D_802902D8.unkD4->unk04 == 0x10) && VEC_LEN_XZ(&D_8029F978.unk58) > 3.0f) {
        if (D_8029F978.unkD8->unk178[2]->id == 1 && o->actor.unkD4->unk00 >= 2) {
            p = func_8017DBD8(&D_802904D0.sentinel, 4);
            if (p->unk38->unk50 == -0x65) {
                p->unk38->unk50 = 1;
                hit = 1;
                func_8017DBD8(&D_802904D0.sentinel, 1)->unk38->unk50 = 1;
                func_8017DBD8(&D_802904D0.sentinel, 2)->unk38->unk50 = 1;
            }
        }
        if (D_8029F978.unkD8->unk178[2]->id == 2 && o->actor.unkD4->unk00 >= 2) {
            p = func_8017DBD8(&D_802904D0.sentinel, 3);
            if (p->unk38->unk50 == -0x65) {
                p->unk38->unk50 = 1;
                hit = 1;
                func_8017DBD8(&D_802904D0.sentinel, 1)->unk38->unk50 = 1;
                func_8017DBD8(&D_802904D0.sentinel, 2)->unk38->unk50 = 1;
            }
        }
        if (D_8029F978.unkD8->unk178[2]->id == 6 && D_801E76F3 != 0 && o->actor.unkD4->unk00 == 1) {
            D_801FA840.unk9C = D_801ED3D0;
            D_801E76F2 = 1;
            p = func_8017DBD8(&D_802904D0.sentinel, 0x14);
            p->unk38->unk50 = 0x32;
            sp18.y = 0.0f;
            func_80149318(&sp18, &a->unk34);
            func_80149568(&sp18);
            func_801490AC(&sp18, &sp18, 3.1415927f);
            VEC_SCALE_XZ(&sp18, 100.0f);
            func_80149318(&p->unk38->stops[0]->pos, &sp18);
            func_80149318(&p->unk38->stops[1]->pos, &sp18);
            func_80149318(&p->unk38->stops[2]->pos, &sp18);
            hit = 1;
            func_80178134(0x5D, &D_8029F978.unk34, 0x96, 0x80);
        }
        if (hit) {
            switch (o->actor.unkD4->unk00) {
            case 3:
                D_801FA840.unk34 = D_8029F978.unkD8->unk178[2]->act.unk34;
                VEC_SCALE_XZ(&D_801FA840.unk34, 1.2);
                D_801FA840.unk34.y += 70.0f;
                D_801E76F1 = 20;
                break;
            case 2:
                func_80151FD0(&D_801FA840.unkC8, func_80139CA0("boxingg.ndo"), 0, 0);
                func_80133900(&D_801FA840);
                D_801FA840.unkD8->count = 2;
                func_80152220(D_801FA840.unkC8->unk0C, func_80139CA0("bglvh"))->unk3C = &D_801FA840.unkD8->unk058[1].unk00;
                D_801FA840.unkD8->unk058[1].flags = 0x14;
                D_801FA840.unkD8->unk058[1].unk1C = D_801FA840.unkD8->unk058[1].unk18 = 20.0f;
                D_801FA840.unk34 = D_8029F978.unkD8->unk178[2]->act.unk34;
                VSCALE(&D_801FA840.unk34, 1.4);
                D_801FA840.unk34.y += 70.0f;
                func_80133998(&D_801FA840, 0, 0, 0, 0.6f);
                func_80133998(&D_801FA840, 1, 0, 1, 0.6f);
                func_80178134(0xA9, &D_801FA840.unk34, 0x96, 0x80);
                sp18.x = D_801FA840.unk34.x - a->unk34.x;
                sp18.z = D_801FA840.unk34.z - a->unk34.z;
                D_801FA840.unk78.y = D_801FA840.unk84.y = func_80147460(sp18.x, sp18.z);
                D_801FA840.unk78.x = 6.05f;
                D_801FA840.unk28 &= ~1;
                D_801FA840.unkD0->unk1C = 0.0f;
                break;
            case 1:
                func_80149318(&D_801FA840.unk34, &a->unk34);
                D_801FA840.unkBC.x = D_801FA840.unkBC.y = D_801FA840.unkBC.z = 0.0001f;
                D_801FA840.unk34.y = 500.0f;
                D_801FA840.unkD8->unk058[0].unk18 = 90.0f;
                D_801FA840.unkD8->count = 1;
                D_801FA840.unkD0->unk48 = 90.0f;
                D_801FA840.unk70 = 1.0f;
                D_801FA840.unkD0->unk18 = 1.0f;
                D_801FA840.unk28 |= 1;
                break;
            }
        }
    }
    if (o->actor.unkD4->unk00 == 2) {
        if (func_80133E24(&D_801FA840, 10.0f)) {
            func_80178134(0x13, &D_801FA840.unk34, 0xAA, 0x80);
        }
        if (func_80148E48(&D_801FA840.unkD8->unk058[1].unk00, &a->unk34) < 50.0f) {
            func_80133998(a, 4, 0, 0, 0.0f);
            func_801B7764(&a->unk34, 5, 0x13);
            o->ai.unk194 = -1;
            o->ai.unk170 = 0xD;
            o->ai.unk196 = 1;
            o->actor.unkD4->unk00--;
            o->actor.unkD4->unk30 = 0x14;
            func_8012D3D4(a, o->actor.unkD4->unk00);
            func_80178134(0x21, &a->unk34, 0xA0, 0x80);
            func_8017DBD8(&D_802904D0.sentinel, 1)->unk38->stops[0]->pos.y -= 1000.0f;
            func_8017DBD8(&D_802904D0.sentinel, 2)->unk38->stops[0]->pos.y -= 1000.0f;
        }
    }
    if (o->actor.unkD4->unk00 == 1) {
        if (D_801E76F3 != 0) {
            p = func_8017DBD8(&D_802904D0.sentinel, 6);
            if (D_802004E0 & 8) {
                p->act.unk34.y = 151.0f;
            } else {
                p->act.unk34.y = 800.0f;
            }
            p = func_8017DBD8(p, 6);
            if (D_802004E0 & 8) {
                p->act.unk34.y = 800.0f;
            } else {
                p->act.unk34.y = 151.0f;
            }
        }
        p = func_8017DBD8(&D_802904D0.sentinel, 5);
        if (D_801E76F2 != 0) {
            func_80149318(&D_801FA840.unk34, &a->unk34);
            p->act.unk34 = D_801FA840.unk34;
            p->act.unk9C = D_801FA840.unk9C;
        }
        if (D_801FA840.unk34.y < 70.0f) {
            if (D_801FA840.unk58.y == -15.0) {
                func_80149318(&sp18, &a->unk34);
                sp18.y = 50.0f;
                func_801B70F8(&sp18, 6, 0.0f, 8.0f);
                func_801B70F8(&sp18, 4, 0.0f, 10.0f);
                func_801B9974(&sp18, 8, 2000.0f, 800.0f, 1, 2);
                a->unk34.y = -200.0f;
                o->actor.unkD4->unk00 = 0;
                if (a->unk22 != 2) {
                    func_80178134(0x82, &D_801FA840.unk34, 0x8C, 0x80);
                }
                func_80195D50(o);
                func_80177A14(D_801E7530[0].unk03 * 4 + 0x20 + func_80147000(2));
                func_8017DBD8(&D_802904D0.sentinel, 10)->unk2C->unk6C = 0.97f;
                func_8017DBA0(5)->unk14 &= ~4;
            } else {
                func_8017DBA0(5)->unk14 |= 4;
            }
            if (D_801FA840.unk58.y < -5.0f) {
                D_801FA840.unk34.y -= D_801FA840.unk58.y;
                D_801FA840.unk58.y = -D_801FA840.unk58.y * 0.3;
            } else {
                D_801FA840.unk58.x = D_801FA840.unk58.y = D_801FA840.unk58.z = 0.0f;
                D_801FA840.unk28 &= ~1;
                D_801FA840.unk34.y = 70.0f;
            }
        } else {
            func_8017DBA0(5)->unk14 |= 4;
        }
        if (D_801FA840.unkD0->unk48 == 90.0f && D_801FA840.unk58.y == -15.0) {
            D_801FA840.unk34.y -= 3.0f;
        }
    }
    if (o->actor.unkD4->unk00 == 3) {
        if (D_801FA840.unkD8->unk188 != 0) {
            D_801FA840.unkD0->unk1C = 0.0f;
            if (D_801FA840.unkD8->unk189 == 0) {
                func_80178134(0xBF, &D_801FA840.unk34, 0x64, 0x80);
            }
        } else {
            D_801FA840.unkD0->unk1C = 0.9f;
        }
    }
    if (D_801E76F1 != 0) {
        D_801E76F1--;
        if (D_801E76F1 == 0) {
            func_80149318(&D_801FA840.unk58, &D_801FA840.unk34);
            VEC_SCALE_XZ(&D_801FA840.unk58, 0.8);
            func_801490AC(&D_801FA840.unk58, &D_801FA840.unk58, 3.1415927f);
            D_801E76F0 = 0x50;
            D_801FA840.unk58.y = 13.0f;
            D_801FA840.unk28 |= 0x19;
            D_801FA840.unk90[0] = 0.1f;
            D_801FA840.unk90[1] = 0.2f;
            func_80178134(0xA9, &D_801FA840.unk34, 0x96, 0x80);
        }
    }
    if (D_801E76F0 != 0) {
        D_801E76F0--;
        if (D_801E76F0 < 20) {
            D_801FA840.unk34.y += (D_802004E0 & 1) * 5;
            D_801FA840.unk90[0] = 0.3f;
            D_801FA840.unk90[1] = 0.2f;
        }
        if (D_801E76F0 < 4) {
            func_8014D61C(0xFA, 0x78, 0x50, 0x104, -30);
        }
        if (D_801E76F0 == 0) {
            func_801B66D4(0xE, &D_801FA840.unk34, &D_801ED3C4, 0, 0);
            func_801B66D4(0xF, &D_801FA840.unk34, &D_801ED3C4, 0, 0);
            func_801B70F8(&D_801FA840.unk34, 6, 0.0f, 8.0f);
            func_801B70F8(&D_801FA840.unk34, 6, 8.0f, 2.0f);
            func_801B9974(&D_801FA840.unk34, 6, 1500.0f, 700.0f, 1, 2);
            D_801FA840.unk34.y = -200.0f;
            if (func_80148DB0(&a->unk34, &D_801FA840.unk34) < 100.0f) {
                func_80133998(a, 4, 0, 0, 0.0f);
                o->ai.unk194 = -1;
                o->ai.unk170 = 0;
                o->ai.unk196 = 1;
                D_801FA840.unk28 &= ~0x19;
                D_801FA840.unk34.y = 500.0f;
                o->actor.unkD4->unk00--;
                o->actor.unkD4->unk30 = 0x14;
                func_8012D3D4(a, o->actor.unkD4->unk00);
            }
            if (func_80148DB0(&D_802902D8.unk34, &D_801FA840.unk34) < 100.0f) {
                func_801743A8(0, 1);
            }
            if (func_80148DB0(&D_8029F978.unk34, &D_801FA840.unk34) < 100.0f) {
                func_801B0DDC();
            }
            func_80178134(0x22, &a->unk34, 0x96, 0x80);
        }
    }
    p = func_8017DBD8(&D_802904D0.sentinel, 10);
    o->sfx[0].unk10 = p->unk2C->unk54 * 1000.0f;
    o->sfx[0].unk04 = MIN(p->unk2C->unk54 * 2.0f, 1.0f) * 1000.0f;
    if (a->unkDC->unk02 == 1 && a->unkDC->unk4C >= 94.0f && a->unkDC->unk4C < 102.0f) {
        p = func_8017DBD8(&D_802904D0.sentinel, 10);
        if (o->actor.unkD4->unk00 == 1) {
            p->unk2C->unk54 += 0.004;
            D_801E76F3 = 1;
            p->unk2C->unk6C = 1.0f;
        } else {
            p->unk2C->unk54 += 0.008;
            p->unk2C->unk6C = 0.99f;
        }
    }
    if (a->unk22 == 1 && ai->instr.unk00 == 7 && ai->unk178 == 1 && ai->instr.unk1C == 5) {
        func_80178134(0x1C, &a->unk34, 0x82, 0x80);
    }
    if (a->unkDC->unk02 == 0xF && a->unk22 != 2) {
        if (func_80133E24(a, 16.0f)) {
            func_80178134(0x1D, &a->unk34, 0x78, 0x80);
        }
        if (func_80133E24(a, 32.0f)) {
            func_80178134(0x1E, &a->unk34, 0x78, 0x80);
        }
    }
}

/* The frame of level 0x21: the fight with enemy 0 on a ring of eight
 * electric plates (objects 1..8). Frame 0 finds the two "frankhands.bmp"
 * widgets and sets up the actor at 0x801FA758 ("elecplat.ndo"). The camera
 * looks at a fifth of the player's position. When the player stands on a
 * plate that is down, the plate opposite goes down too and a bolt is drawn
 * between the two (D_801FA6A8, D_801FA6B4); the enemy is stunned if it is on
 * that line. While its animation 4 runs it charges (the screen flashes, bolts
 * to the nearest plate, D_801FA6A4); in animation 0 its hands arc and the
 * plate nearest the player is electrified for 0x140 frames (D_801E76F8).
 * Being near it eight frames running costs the player or the ball a life
 * (D_801E76FA, FB). When object 0x14 reaches stop 1 the enemy dies in a
 * 100-frame sequence (D_801E76FD).
 *
 * What the ROM decided:
 *  - the enemy is reached two ways, and they are two variables: `a`, the
 *    actor ($s5, live across the whole function, what func_80133E24 and
 *    func_801A2944 take), and `o`, the same address as an Unk300, used for
 *    the calls that take one and for the sound slot. With one variable the
 *    slot's address comes out as a constant (0x802999B0) where the ROM
 *    forms the record's base in $t1 and adds 0x2C8 (0x8012FA04, 0x8012FB44,
 *    0x801303B0), and the function is 6 instructions short.
 *    Every other access to the enemy's own state is D_802996E8[0].member
 *    by absolute address, as the ROM has it.
 *  - `p->id > 0` belongs to the outer condition and the two arms test
 *    `< 5` and `< 9`: written as two range tests each arm is one
 *    addiu/sltiu.
 *  - the two arms are written out in full (the ROM has both, merged by
 *    cross-jumping from the func_8017DBD8 call on, 0x8012F36C).
 *  - `if (unk178 >= 10) unk0C = 0x7D; else unk0C = 0xCD;` and not ?: (the
 *    ROM stores in the join and reloads through a second register).
 *  - `d` is one float for the two nearest-object searches, the 35.0f and
 *    the 111.0f / 70.0f limit: all are in $f20 with `best` in $f22.
 *  - the first random number (func_80147000(60)) is kept in `i` ($s0);
 *    in a variable of its own it takes $s2.
 *  - `k` is a u8 (andi 0xFF on the counter at 0x8012F564 and on the random
 *    number at 0x801300D4); the three bolts test it with three separate
 *    `if`s, not else-if (each falls into the next test).
 *  - VEC_SCALE_XZ(&sp28, 0.1) is a CHOICE: byte-identical with direct
 *    members.
 *  - the nop at 0x8012F6BC, between `unk0C * 0.5` (mul.d) and
 *    `D_802004E0 % 5` (mult), is the assembler's: tools/fixup_asm.py
 *    rule 7a.
 *
 * func_80147000 is called 21 times, always with an integer constant. */
void func_8012EFD0(void) {
    Obj *p = D_802902D8.unkD8->unk178[0];
    Actor *a = &D_802996E8[0].actor;
    Unk300 *o = D_802996E8;
    Widget *w;
    s32 i;
    s32 n;
    s32 r;
    u8 k;
    f32 d;
    f32 best;
    Vec3f sp28;
    Vec3f sp38;
    void *sp48;

    if (D_802004E0 == 0) {
        D_801E76FD = 0;
        n = 0;
        func_8014FCF8(&sp48, func_80139CA0("frankhands.bmp"), 1);
        for (w = D_802892D8.prev; w != &D_802892D8; w = w->prev) {
            if (w->unk08 == sp48) {
                D_801FA928[n] = w;
                n++;
            }
            if (n == 2) {
                break;
            }
        }
        func_80178A58(0x3F, 0x32, 0x80);
        D_801FA758.unk28 |= 4;
        func_80142928(&D_801FA758, "elecplat.ndo", 0.0f, -900.0f, 0.0f, 0x15);
        func_80133998(&D_801FA758, 0, 1, 0, 1.4f);
        D_801E76F8 = 0;
        D_801FA758.unkBC.x = 0.13f;
        D_801FA758.unkBC.y = 0.24f;
        D_801FA758.unkBC.z = 0.13f;
        func_8015C840(&D_801FA758);
        func_8019321C(o);
        D_802996E8[0].ai.unk170 = 2;
    }
    if (D_801F9628->unk08 == 0) {
        D_8028F9C8.unk100 = &D_801FA930;
        D_801FA930.x = D_802902D8.unk34.x / 5.0f;
        D_801FA930.y = D_802902D8.unk34.y;
        D_801FA930.z = D_802902D8.unk34.z / 5.0f;
    }
    D_8028F9C8.unk160 = 400.0f;
    D_8028F9C8.unk15C = 100.0f;
    if (D_802902D8.unk34.y > -100.0f) {
        D_801FA930.y += (D_802902D8.unk34.y - -100.0f) * 2.0f;
    }
    D_8028F9C8.unk14C = 1;
    D_8028F9C8.unk150 = func_80147460(D_802902D8.unk34.x, D_802902D8.unk34.z);
    D_8028F9C8.unk154 = 0.7f;
    if (p != NULL && D_802902D8.unkD8->unk189 == 0 && D_802902D8.unkD4->unk04 == 0x13 && D_8028FBD8.unk12 == 1 && p->unk38->unk57 < 4 && p->id > 0) {
        if (p->id < 5) {
            p->unk38->unk50 = 1;
            p->unk38->unk54 = 1;
            D_801FA6A8 = p->act.unk34;
            D_801FA6A8.y = -365.0f;
            p = func_8017DBD8(&D_802904D0.sentinel, p->id + 4);
            p->unk38->unk54 = -1;
            p->unk38->unk50 = 1;
            D_801FA6B4 = p->act.unk34;
            D_801FA6B4.y = -365.0f;
            func_80189E78(&D_801FA6B4, &D_801FA6A8, 0xCD, 0xCD, 0xFF, 10, 5, 6, 1.0f, 2.0f);
            func_80178134(0x3E, &a->unk34, 0x82, 0x80);
            D_801E7708 = 5;
        } else if (p->id < 9) {
            p->unk38->unk50 = 1;
            p->unk38->unk54 = 1;
            D_801FA6A8 = p->act.unk34;
            D_801FA6A8.y = -365.0f;
            p = func_8017DBD8(&D_802904D0.sentinel, p->id - 4);
            p->unk38->unk54 = -1;
            p->unk38->unk50 = 1;
            D_801FA6B4 = p->act.unk34;
            D_801FA6B4.y = -365.0f;
            func_80189E78(&D_801FA6B4, &D_801FA6A8, 0xCD, 0xCD, 0xFF, 10, 5, 6, 1.0f, 2.0f);
            func_80178134(0x3E, &a->unk34, 0x82, 0x80);
            D_801E7708 = 5;
        }
    }
    if (D_801E7708 != 0) {
        D_801E7708--;
        if (a->unkDC->unk02 != 4 && a->unkDC->unk02 != 0 && a->unkDC->unk02 != 3 && a->unkDC->unk02 != 9 && a->unkDC->unk02 != 12 && a->unkDC->unk02 != 10 && a->unkDC->unk02 != 11) {
            func_80149428(&sp28, &D_801FA6A8, &D_801FA6B4);
            VEC_SCALE_XZ(&sp28, 0.1);
            func_80149318(&sp38, &D_801FA6B4);
            for (k = 0; k < 10; k++) {
                if (func_80148DB0(&sp38, &a->unk34) < a->unkD8->unk058[0].unk18 * 2.0f) {
                    a->unk58.x = a->unk58.y = a->unk58.z = 0.0f;
                    a->unk84.y = a->unk78.y;
                    func_80196610(o);
                    func_80178134(0x42, &a->unk34, 0x6E, 0x80);
                }
                func_8014932C(&sp38, &sp28);
            }
        }
    }
    if (D_802996E8[0].ai.unk174 != 0) {
        D_802996E8[0].ai.unk171 = 4;
    }
    if (a->unkDC->unk02 == 4 && D_802996E8[0].ai.unk1D0[0] == 0) {
        if (D_801E7700 == 0 && func_80147000(20) == 0) {
            D_801E7700 = func_80178134(0x3E, &a->unk34, 0x82, 0x80);
        }
        best = 10000.0f;
        for (p = D_802904D0.sentinel.prev; p != &D_802904D0.sentinel; p = p->prev) {
            if (p->id >= 1 && p->id <= 8) {
                d = func_80148DB0(&D_802902D8.unk34, &p->act.unk34);
                if (d < best) {
                    best = d;
                    D_801FA6A4 = p;
                }
            }
        }
        D_801E7530[0].unk0C = 0;
        D_801E7530[0].unk0E = 0;
        if (D_802996E8[0].ai.unk178 >= 10) {
            D_801E7530[0].unk0C = 0x7D;
        } else {
            D_801E7530[0].unk0C = 0xCD;
        }
        D_801E7530[0].unk0C = D_801E7530[0].unk0C * 0.5;
        if (D_802004E0 % 5 == 0) {
            if (D_801E7704 == 0) {
                D_801E7704 = 1;
                func_801793DC(0xF8, func_80147000(20) + 150, 0x80, func_80147000(26) + 140);
            }
            D_801E7530[0].unk0C = 0xCD;
            sp28.x = sp28.z = 0.0f;
            sp28.y = 400.0f;
            if (func_80147000(10) & 1) {
                func_8012A738(0xF5, 0xF5, 0xFF);
            } else {
                func_8012A738(0, 0, 0);
            }
            for (i = 0; i < 2; i++) {
                sp38 = a->unk34;
                sp38.y += func_80147000(50);
                func_80189E78(&sp38, &sp28, 0xCD, 0xCD, 0xFF, 10, 1, 5, 1.0f, 2.0f);
            }
        }
    } else {
        D_801E7700 = 0;
        D_801E7704 = 0;
    }
    if (D_802996E8[0].ai.instr.unk00 == 9) {
        if (D_802996E8[0].ai.unk174 != 0) {
            D_802996E8[0].ai.instr.unk00 = 1;
            D_802996E8[0].ai.instr.unk04 = D_801FA6A4->act.unk34;
        }
        if (D_802996E8[0].ai.instr.unk00 == 9 && D_802996E8[0].ai.unk174 == 0) {
            D_802996E8[0].ai.instr.unk00 = 1;
            best = 10000.0f;
            for (p = D_802904D0.sentinel.prev; p != &D_802904D0.sentinel; p = p->prev) {
                if (p->id >= 1 && p->id <= 8) {
                    d = func_80148DB0(&D_802902D8.unk34, &p->act.unk34);
                    if (d < best) {
                        best = d;
                        D_801FA6A4 = p;
                    }
                }
            }
            D_802996E8[0].ai.instr.unk04 = D_801FA6A4->act.unk34;
        }
    }
    if (D_802996E8[0].ai.instr.unk00 == 1 && D_802996E8[0].ai.unk174 == 0 && a->unkD8->unk178[2] != NULL) {
        func_80197794(D_802996E8, 6, 0);
        func_8019787C(D_802996E8);
    }
    if (D_801E76F8 > 0) {
        D_801E76F8--;
        if (D_801E76F8 == 0) {
            for (i = 1; i < 9; i++) {
                D_801FA6A4 = func_8017DBD8(&D_802904D0.sentinel, i);
                D_801FA6A4->unk14 &= ~0x4000;
                D_801FA758.unk34.x = 0.0f;
                D_801FA758.unk34.y = -900.0f;
                D_801FA758.unk34.z = 0.0f;
            }
            func_80178704(&o->sfx[0]);
        }
    }
    if (D_8028FBD8.unk4D0 != NULL && (D_8028FBD8.unk4D0->unk14 & 0x4000)) {
        func_801743A8(1, 1);
    }
    if (D_802996E8[0].ai.instr.unk00 == 4 && D_802996E8[0].ai.unk178 == 1) {
        func_80178134(0x42, &a->unk34, 0x78, 0x80);
    }
    if (a->unkDC->unk02 == 0 && o->ai.unk1D0[0] == 0) {
        func_80189E78(&D_801FA928[0]->unk0C, &D_801FA928[1]->unk0C, 0x96, 0xB4, 0xFA, 8, 1, 2, 1.0f, 1.0f);
        if ((D_802004E0 & 1) && D_801E76F8 == 0 && func_80148DB0(&D_801FA6A4->act.unk34, &D_802996E8[0].actor.unk34) < 150.0f) {
            if (o->sfx[0].handle == 0) {
                func_801785E0(&o->sfx[0], 0x3C, 0x64, &D_801FA6A4->act.unk34, 0x80);
            }
            D_801FA758.unk34 = D_801FA6A4->act.unk34;
            D_801FA758.unk9C = D_801FA6A4->act.unk9C;
            D_801E76F8 = 0x140;
            D_801FA6A4->unk14 |= 0x4000;
        }
    }
    if (a->unkDC->unk02 == 4 || a->unkDC->unk02 == 9 || a->unkDC->unk02 == 12 || a->unkDC->unk02 == 0) {
        i = func_80147000(60);
        if (i < 3 && (D_802004E0 & 3)) {
            if (i == 0) {
                func_80178134(0x3D, &a->unk34, 0x3C, 0x80);
            } else if (i == 1) {
                func_80178134(0x3E, &a->unk34, 0x3C, 0x80);
            } else if (i == 2) {
                func_80178134(0x37, &a->unk34, 0x3C, 0x80);
            }
        }
        a->unk28 |= 0x100000;
        a->unkD8->unk058[2].unk1C = 35.0f;
        a->unkD8->unk058[3].unk1C = 35.0f;
        if (D_8029F978.unkD8->unk178[0] == NULL) {
            d = 35.0f;
            if (func_80148DB0(&a->unk34, &D_802902D8.unk34) < d) {
                D_801E76FA++;
                func_80189E78(&D_801FA928[func_80147000(10) % 2]->unk0C, &D_802902D8.unk34, 0xB4, 0xB4, 0xFA, 6, 1, 6, 1.0f, 1.0f);
                if (D_801E76FA == 8) {
                    func_801743A8(0, 1);
                    D_801E76FA = 0;
                }
            } else {
                D_801E76FA = 0;
            }
            d = 111.0f;
            if (D_801E76FC != 0) {
                d = 70.0f;
            }
            if (func_80148DB0(&a->unk34, &D_8029F978.unk34) < d) {
                D_801E76FB++;
                func_80189E78(&D_801FA928[func_80147000(10) % 2]->unk0C, &D_8029F978.unk34, 0xB4, 0xB4, 0xFA, 6, 1, 6, 1.0f, 1.0f);
                if (D_801E76FB == 8) {
                    func_801B0DDC();
                    D_801E76FB = 0;
                }
            } else {
                D_801E76FB = 0;
            }
        }
    } else {
        a->unk28 &= ~0x100000;
        a->unkD8->unk058[2].unk1C = 17.0f;
        a->unkD8->unk058[3].unk1C = 17.0f;
    }
    if (a->unkDC->unk02 == 1 && func_801A2944(229.0f, a) != 0) {
        func_801B9974(&a->unk34, 0xF, 2000.0f, 1000.0f, 1, 3);
        func_80178134(0x36, &a->unk34, 0x78, 0x80);
        if (D_802902D8.unkD8->unk188 != 0) {
            D_802902D8.unk58.y = 10.0f;
            D_802902D8.unk58.x = func_80147000(8) - 4;
            D_802902D8.unk58.z = func_80147000(8) - 4;
        }
        if (D_8029F978.unkD8->unk188 != 0) {
            D_8029F978.unk58.y = 10.0f;
            D_8029F978.unk58.x = func_80147000(8) - 4;
            D_8029F978.unk58.z = func_80147000(8) - 4;
        }
    }
    if (func_8017DBD8(&D_802904D0.sentinel, 0x14)->unk38->unk57 == 1) {
        if (D_801E76FD == 0) {
            D_802996E8[0].ai.unk194 = 15000;
            func_80133998(D_802996E8, 0xA, 0, 0, 0.0f);
            func_80133998(D_802996E8, 0xB, 1, 1, 0.0f);
            D_801E76FD = 100;
            func_801785E0(&o->sfx[0], 0x3C, 0xA0, &D_802902D8.unk34, 0x80);
        }
        if (D_801E76FD > 30) {
            for (i = 1; i < 9; i++) {
                p = func_8017DBD8(&D_802904D0.sentinel, i);
                sp28 = p->act.unk34;
                sp28.y += p->unk08.y;
                k = func_80147000(12);
                if (k != 0) {
                    r = func_80147000(35) - 36;
                    if (k == 1) {
                        func_80189E78(&sp28, &D_802996E8[0].actor.unkD8->unk058[1].unk00, 0x96, 0x96, r, 5, 1, 6, 1.4f, 2.0f);
                    }
                    if (k == 2) {
                        func_80189E78(&sp28, &D_801FA928[0]->unk0C, 0x96, 0x96, r, 5, 1, 6, 1.4f, 2.0f);
                    }
                    if (k == 3) {
                        func_80189E78(&sp28, &D_801FA928[1]->unk0C, 2, 0x96, r, 5, 1, 6, 1.4f, 2.0f);
                    }
                    if (D_802004E0 & 1) {
                        func_8014D61C(0x78, 0x78, 0xFF, 0xAA, -30);
                    } else {
                        func_8014D61C(0, 0, 0, 0x78, -30);
                    }
                    if (func_80147000(100) == 1) {
                        func_80178134(0x3D, &sp28, 0x78, 0x80);
                    }
                }
            }
        }
    }
    if (D_801E76FD > 1) {
        D_801E76FD--;
        if (D_801E76FD == 20) {
            D_802996E8[0].actor.unk58.x = D_802996E8[0].actor.unk58.y = D_802996E8[0].actor.unk58.z = 0.0f;
            D_802996E8[0].actor.unkDC->unk08 = 0;
            func_80133998(D_802996E8, 2, 0, 1, 0.0f);
            D_802996E8[0].actor.unk28 &= ~0x19;
            D_802996E8[0].actor.unkD8->unk058[1].flags |= 4;
            D_802996E8[0].actor.unkD8->unk058[2].flags |= 8;
            D_802996E8[0].actor.unkD8->unk058[3].flags |= 8;
            func_80178134(0x43, &D_802902D8.unk34, 0xC8, 0x80);
            func_8017DBD8(&D_802904D0.sentinel, 0x1E)->unk38->unk50 = 1;
        }
        if (D_801E76FD == 10) {
            func_80177A14(D_801E7530[0].unk03 * 4 + 0x20 + func_80147000(2));
        }
        if (D_801E76FD >= 25 && D_801E76FD <= 27) {
            func_8014D61C(0, 0, 0, 0xFF, -30);
        }
        if (D_801E76FD >= 21 && D_801E76FD <= 24) {
            func_8014D61C(0xB4, 0xB4, 0xFF, 0xFF, -30);
        }
        func_80178704(&o->sfx[0]);
    }
    p = func_8017DBD8(&D_802904D0.sentinel, 0x15);
    if (p->unk38->unk57 == 1 && p->unk38->unk50 == 2) {
        func_801305D8(1, 0);
        func_801305D8(2, 1);
        func_801305D8(3, 2);
        func_801305D8(4, 3);
        func_801305D8(5, 4);
        func_801305D8(6, 3);
        func_801305D8(7, 2);
        func_801305D8(8, 1);
    }
    for (i = 1; i < 9; i++) {
        p = func_8017DBD8(&D_802904D0.sentinel, i);
        if (p->act.unk74 != 0.0f && (D_802004E0 & 3) == 0 && func_80147000(10) < 5) {
            func_80149318(&sp28, &p->act.unk34);
            sp28.y = -390.0f;
            func_801B70F8(&sp28, 2, 0.0f, 4.0f);
        }
    }
    if (func_80133E24(a, 15.0f)) {
        func_80178134(0x40, &a->unk34, 0x64, 0x80);
    }
    if (func_80133E24(a, 34.0f)) {
        func_80178134(0x40, &a->unk34, 0x64, 0x80);
    }
    if (func_80133E24(a, 59.0f)) {
        func_80178134(0x40, &a->unk34, 0x64, 0x80);
    }
    if (func_80133E24(a, 89.0f)) {
        func_80178134(0x40, &a->unk34, 0x64, 0x80);
    }
    if (func_80133E24(a, 106.0f)) {
        func_80178134(0x41, &a->unk34, 0x64, 0x80);
    }
}

/* Send the first object with this id (src/code_80179810.c's search, started
 * from the list's sentinel) towards a stop of its path. No NULL check: the
 * ROM hands func_8017DBD8's result straight on. */
void func_801305D8(s16 id, s16 stop) {
    func_80130620(func_8017DBD8(&D_802904D0.sentinel, id), stop);
}

/* Make an object's Path head for stop `stop`: start its countdown, and aim one
 * short of the stop from below (direction 1) or one past it from above
 * (direction -1); nothing if it is the stop last reached.
 *
 * `stop` is an s32 compared as (s16): the ROM leaves the incoming $a1 alone
 * (it is what `stop - 1` / `stop + 1` add to) and sign-extends it into a
 * register of its own, $a3 through $v0. Declared s16, the parameter is
 * extended in place and the raw value copied to $a2 first: 24 instructions
 * for the ROM's 23. */
void func_80130620(Obj *o, s32 stop) {
    if (o->unk38->unk57 != (s16)stop) {
        o->unk38->unk50 = 1;
        if (o->unk38->unk57 < (s16)stop) {
            o->unk38->unk56 = stop - 1;
            o->unk38->unk54 = 1;
        } else {
            o->unk38->unk56 = stop + 1;
            o->unk38->unk54 = -1;
        }
    }
}

/* On frame 0 give every moving object a shadow record (func_80142700 with
 * flag 8) and the floor under it; then set the camera's unk160 and the
 * +0x10 of what D_80299244 points to, from the height of water 0x9F. */
void func_8013067C(void) {
    Obj *o;
    void *sp10;

    if (D_802004E0 == 0) {
        for (o = D_802904D0.sentinel.prev; o != &D_802904D0.sentinel; o = o->prev) {
            func_80142700(&o->act, 8);
            o->act.unkCC->unk00 = func_8015B524(&o->act.unk34, &o->act.unkCC->unk04, &sp10, NULL);
        }
    }
    D_8028F9C8.unk160 = 200.0f;
    D_80299244->unk10 = func_801B5458(0x9F)->unk30 - D_80299244->unk04;
}

/* On frame 0, for each of five bits of the save slot (bit i of unk08, or for
 * i == 3 bit 3 of unk04, each shifted up by five per world), exchange the
 * positions of objects 11 + i and 21 + i.
 *
 * The exchange is written out in both arms: cross-jumping merges them from
 * the second func_8017DBA0 call on (0x80130818), with only the two id
 * computations left apart. */
void func_8013072C(void) {
    s16 i;
    Obj *a;
    Obj *b;
    Vec3f tmp;

    if (D_802004E0 == 0) {
        for (i = 0; i < 5; i++) {
            if (i == 3) {
                if ((D_801EAA44[D_801EAB24].unk04 >> ((D_801E7530[0].unk03 - 1) * 5 + 3)) & 1) {
                    a = func_8017DBA0(0xE);
                    b = func_8017DBA0(0x18);
                    tmp = a->act.unk34;
                    a->act.unk34 = b->act.unk34;
                    b->act.unk34 = tmp;
                }
            } else {
                if ((D_801EAA44[D_801EAB24].unk08 >> ((D_801E7530[0].unk03 - 1) * 5 + i)) & 1) {
                    a = func_8017DBA0(i + 0xB);
                    b = func_8017DBA0(i + 0x15);
                    tmp = a->act.unk34;
                    a->act.unk34 = b->act.unk34;
                    b->act.unk34 = tmp;
                }
            }
        }
    }
}

/* The frame of level 0x1C: the fight with enemy 0, whose hits are counted
 * down in its ActStats.unk00 (three of them). The camera is pinned
 * (unk130/unk134) and the eye moved when the player is inside a box; while
 * the enemy has hits left it starts its attack when the player comes near
 * and takes a hit when the ball, moving faster than 3 and bigger than 9,
 * touches it (flag 0x4000000): the ball is then thrown back to the player.
 * With no hits left it sheds sparks from its collision records, and once
 * its animation has run out, bursts: a sound, a fanfare, the screen
 * flash, object 0x14 sent on its path and twenty more chunks.
 *
 * `i` IS READ UNASSIGNED at 0x801311B8 (`sll $v0,$s3,2`, the chunk's x
 * offset `i * 10`), and that is the ROM's: $s3 is written only at
 * 0x80130F24 (the two-spark loop of the else arm), 0x80131020/0x80131030
 * (the loop behind it) and 0x80131304 (the last loop, later). With
 * unk00 == 0 and unkDC->unk04 == 0 none of the first three runs: 0x80130A78
 * to 0x80130E7C, 0x80130F10 `beqz` to 0x80130FFC, 0x80131008/0x80131028 to
 * 0x80131120, and on to the read. Built with an assignment:
 *   `s32 i = 0;` at the declaration        737 instructions for 736
 *   `i = 0;` ahead of func_801AA5BC(4)     733 (the product folds away)
 *   `i = 0;` at the head of that block     736, 663/736
 *   `i = 0;` at the head of the else arm   736, 735/736
 *   no `+ i * 10` there at all             728
 *
 * What else the ROM decided:
 *  - the sparks' record is `(&unk058[1])[i]`: `unk058[i + 1]` starts the
 *    reduced pointer at 0x24 with offset 0x58 where the ROM has 0 and 0x7C
 *    (725/736). CHOICE against `(unk058 + i + 1)->`, byte-identical.
 *  - the s16 pairs are chained `unk18 = unk1A = ...` (0x106 stored first),
 *    the ball's velocity `x = y = z = 0.0f` (z first).
 *  - VSUB and VEC_LEN_XZ are a CHOICE here: both sites are byte-identical
 *    with direct members.
 *
 * func_80147000 is called 24 times, always with an integer constant. */
void func_801308A4(void) {
    Unk300 *o = &D_802996E8[0];
    Chunk *c;
    Obj *p;
    s32 i;
    Box box;
    Vec3f sp30;

    if (D_801F9628->unk08 != 0) {
        return;
    }
    D_8028F9C8.unk130 = 1;
    D_8028F9C8.unk134.x = D_802902D8.unk34.x;
    D_8028F9C8.unk134.y = 250.0f;
    D_8028F9C8.unk134.z = 830.0f;
    box.min.x = -316.0f;
    box.min.y = -370.0f;
    box.min.z = -611.0f;
    box.max.x = 690.0f;
    box.max.y = 480.0f;
    box.max.z = 920.0f;
    if (func_80148F10(&box, &D_802902D8.unk34) && D_801EC740 != 0) {
        D_8028F8E0.unk34.x = -250.0f;
        D_8028F8E0.unk34.y = 260.0f;
        D_8028F8E0.unk34.z = -309.0f;
    }
    box.min.x = -320.0f;
    box.min.y = -250.0f;
    box.min.z = 200.0f;
    box.max.x = 630.0f;
    box.max.y = 370.0f;
    box.max.z = 300.0f;
    if (func_80148F10(&box, &D_802902D8.unk34)) {
        if (func_8015C4C8() == 1 || D_802902D8.unkD4->unk04 == 0x14) {
            func_80167604(9);
        }
    }
    if (o->actor.unkD4->unk30 != 0) {
        o->actor.unkD4->unk30--;
    }
    if (o->actor.unkD4->unk00 != 0) {
        if (D_802902D8.unk34.z < 55.0f && o->ai.unk174 == 0 && D_8028FBD8.unk1E == 0 && o->ai.unk164 == 0) {
            func_8019321C(o);
            func_80197794(o, 0, 0);
        }
        if (o->ai.unk174 != 0 && (D_8028FBD8.unk1E != 0 || D_80290188[21] != 0)) {
            func_801982F0(o);
            o->ai.unk164 = 400;
            func_80197794(o, o->ai.unk170, 0);
        }
        if (o->actor.unk28 & 0x4000000) {
            if (o->actor.unkDC->unk02 != 12 && o->actor.unkDC->unk02 != 3 && VEC_LEN_XZ(&D_8029F978.unk58) > 3.0f && D_8029F978.unkD8->unk058[0].unk18 > 9.0) {
                func_80178134(0x75, &o->actor.unk34, 0x64, 0x46);
                o->ai.instr.unk00 = 4;
                func_80133998(o, 0xC, 0, 0, 0.0f);
                func_80133998(o, 3, 0, 1, 0.0f);
                func_80133998(o, 5, 0, 1, 0.0f);
                o->ai.unk196 = 0x78;
                o->actor.unkD4->unk00--;
                o->actor.unkD4->unk30 = 0x14;
                if (o->actor.unkD4->unk00 == 0) {
                    func_80178134(0x37, &o->actor.unk34, 0x64, 0x80);
                    func_80133998(o, 0xC, 0, 0, 0.0f);
                    func_80133998(o, 2, 0, 1, 0.0f);
                    o->ai.unk194 = 200;
                }
            }
            func_80178134(0xC6, &D_8029F978.unk34, 0x64, 0x80);
            func_801B362C(&D_8029F978, D_8029F460, 8, 5.0f);
            func_8018D39C(0xB);
            D_8029F978.unk34 = D_802902D8.unk34;
            D_8029F978.unk34.y += 100.0f;
            D_8029F978.unk58.x = D_8029F978.unk58.y = D_8029F978.unk58.z = 0.0f;
            func_801B760C(&D_8029F978.unk34);
        }
        if (D_802902D8.unk34.z > 400.0f && o->actor.unkDC->unk02 == 5) {
            VSUB(&sp30, &o->actor.unk34, &D_802902D8.unk34);
            o->actor.unk84.y = func_80147460(sp30.x, sp30.z) + 3.141592654;
            if (o->actor.unkDC->unk4C > 83.0f && o->actor.unkDC->unk4C < 90.0f && D_802004E0 % 5 == 0) {
                c = func_801A9054(o, 0x17, 0);
                c->act.unkBC.x = 0.5f;
                c->act.unkBC.y = 0.5f;
                c->act.unkBC.z = 0.5f;
            }
        }
    } else {
        if (D_8029F978.unk34.z > 480.0f && D_802902D8.unk34.z <= 0.0f && D_8029F978.unk58.z > -2.0f) {
            D_8029F978.unk58.z -= 0.5;
        }
        if (o->actor.unkD4->unk00 == 0 && o->actor.unkDC->unk04 != 0) {
            o->ai.unk194 = 200;
            o->actor.unkD8->unk058[0].flags |= 3;
            for (i = 0; i < 2; i++) {
                if (func_80147000(2) != 0) {
                    c = func_801AA5BC(0x11);
                    c->act.unk34 = (&o->actor.unkD8->unk058[1])[i].unk00;
                    c->act.unk34.y += 10.0f;
                    c->act.unk58.x = func_80147000(4) - 2;
                    c->act.unk58.z = func_80147000(4) - 2;
                    c->act.unk58.y = 6.0f;
                    func_801A96A8(c, 0, 0);
                    func_801A8E54(c);
                    c->sub[0].unk18 = c->sub[0].unk1A = func_80147000(0x38) + 0x9C;
                }
            }
        }
    }
    if ((o->actor.unkD4->unk00 == 2 && (D_802004E0 & 1)) || o->actor.unkD4->unk00 == 1) {
        for (i = 0; i < 2; i++) {
            if (i == 1 && o->actor.unkD4->unk00 == 2) {
                continue;
            }
            c = func_801AA5BC(0x11);
            c->act.unk34 = o->actor.unkD8->unk058[3].unk00;
            c->act.unk34.y += 10.0f;
            c->act.unk34.x += i * 10;
            c->act.unk58.x = func_80147000(4) - 2;
            c->act.unk58.z = func_80147000(4) - 2;
            c->act.unk58.y = 6.0f;
            func_801A96A8(c, 0, 0);
            func_801A8E54(c);
            c->sub[0].unk18 = c->sub[0].unk1A = func_80147000(0x38) + 0x9C;
        }
    }
    if (o->actor.unkD4->unk00 == 0 && o->actor.unkDC->unk04 == 0) {
        if (o->sfx[0].handle == 0 && o->actor.unkDC->unk4C < 207.0f) {
            func_801785E0(&o->sfx[0], 0x24, 0x46, &D_801ED3C4, 0x46);
        }
        c = func_801AA5BC(4);
        c->act.unk34 = o->actor.unkD8->unk058[3].unk00;
        c->act.unk34.y += 10.0f;
        c->act.unk34.x += i * 10;
        c->act.unk58.x = func_80147000(8) - 2;
        c->act.unk58.z = func_80147000(8) - 2;
        c->act.unk58.y = func_80147000(6) + 4;
        func_801A96A8(c, 0, 0);
        func_801A8E54(c);
        c->sub[0].unk18 = c->sub[0].unk1A = func_80147000(0x38) + 0x100;
        c->sub[0].unk2C = func_80147000(0x38) + 0x100;
        c->sub[0].unk2E = func_80147000(0x38) + 0x100;
        if (func_80133E24(&o->actor, 207.0f) != 0) {
            func_80178704(&o->sfx[0]);
            func_80178134(0x6A, &o->actor.unk34, 0x82, 0x80);
            func_80177A14(D_801E7530[0].unk03 * 4 + 0x20 + func_80147000(2));
            func_8014D61C(0xC8, 0x32, 0x32, 0xC8, -0x1E);
            p = func_8017DBD8(&D_802904D0.sentinel, 0x14);
            p->unk38->stops[0]->pos.x = 0.0f;
            p->act.unk34.x = 0.0f;
            p->unk38->unk50 = 5;
            for (i = 0; i < 20; i++) {
                c = func_801AA5BC(4);
                c->act.unk34 = o->actor.unkD8->unk058[3].unk00;
                c->act.unk58.x = func_80147000(0x28) - 0x14;
                c->act.unk58.y = func_80147000(0x28) - 0x14;
                c->act.unk58.z = func_80147000(0x28) - 0x14;
                func_801A96A8(c, 0, 0);
                func_801A8E54(c);
                c->sub[0].unk2C = func_80147000(0x100) + 0xD4;
                c->sub[0].unk2E = func_80147000(0x38) + 0x100;
                c->sub[1].unk2C = func_80147000(0x100) + 0xD4;
                c->sub[1].unk2E = func_80147000(0x38) + 0x100;
            }
        }
    }
}

/* The frame of level 0x28, where the player flies. Frame 0 sets up the eye's
 * offset, the three angles and the panel behind the craft (foreground actor
 * 1, "panelback.ndo", which then slides in to z = 300). Every frame the
 * player is put where object *D_8028FBD8.unk508 is and objects 4 and 5 take
 * the rotation of objects 1 and 2. From frame 11 on (and while the game
 * state's unk12 is clear): a HUD widget fades towards D_801FA738, the stick
 * turns the craft within limits, the eye follows 40 ahead and D_801FA6CC
 * behind, button 2 opens the throttle (foreground actor 0's unk26 eases
 * towards 100 and its seven vertex colours pulse) and button 0 fires
 * (func_801A9054 with 0x19, at most every D_801E773C frames).
 *
 * What the ROM decided:
 *  - the body is the THEN arm: `if (unk12 == 0 && D_802004E0 > 10) { ... }
 *    else { D_80290188[21] = 3; }` puts the store last, at 0x801320A4.
 *  - frame 0: D_801FA6CC.y and .z are stored directly ahead of the three
 *    angles and behind the two counters and the flag (four orders of the
 *    six statements with that property are byte-identical; with the vector
 *    first, 787/817). The angles' 0.0f is read back from D_801FA6CC.x
 *    (lwc1 at 0x8013149C): cse's doing, the source has the literal.
 *  - the angles are an f32[3] (func_8015C350's second parameter): [0]
 *    through a register, [1] through one where it is read and written in a
 *    block (0x80131984).
 *  - the two angle clamps and the fade are MIN(MAX(lo, x), hi) in double
 *    with the result narrowed in each arm; the fade's operands are
 *    converted to float one by one ((f32)a - (f32)b: two cvt.s.w and a
 *    sub.s) and its sum goes to the u8 through the unsigned conversion,
 *    once per arm (three copies of 2^31 in the pool).
 *  - the vertex colours are signed bytes: each float is stored through a
 *    bare trunc.w.s. Through a `u8 *` every one of the eleven takes the
 *    unsigned conversion (984 instructions for 817).
 *  - VADD is a CHOICE here: both sites are byte-identical with direct
 *    members. */
void func_80131424(void) {
    s32 i;
    s8 *col;

    if (D_802004E0 == 0) {
        D_801FA73C = 0;
        D_801FA6FC = 0;
        D_8028F8E0.unk28 &= ~0x10;
        D_801FA6CC.x = 0.0f;
        D_801FA6CC.y = 150.0f;
        D_801FA6CC.z = -50.0f;
        D_801FA6F0[0] = D_801FA6F0[1] = D_801FA6F0[2] = 0.0f;
        D_801FA6F0[0] = D_801E7740;
        D_801FA6F0[1] = 6.2831855f;
        func_8013FBC0((u8 *)&D_801FA700, 0x38);
        D_801FA738 = 0;
        for (i = 1; i < 6; i++) {
            if (i != 3) {
                func_8017DBA0(i)->act.unk28 |= 0x4000;
            }
        }
        func_8010EEF8("panelback.ndo", 0.0f, 0.0f, 300.0f, 0.0f, 3.1415927f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
    }
    if (D_802004E0 == 300) {
        D_802902D8.unk26 = 0;
    }
    if (D_80269F40[1] != NULL && D_801FA73C == 0) {
        D_80269F40[1]->unk34.z = MIN((D_802902D8.unk34.z - D_8028F8E0.unk34.z) * D_801E7748, 300.0f);
        if (D_80269F40[1]->unk34.z >= 299.0f) {
            D_801FA73C = 1;
        }
    }
    D_802902D8.unkDC->unk0C = 0.0f;
    D_802902D8.unkDC->unk4C = 0.0f;
    for (i = 0; i < D_801EC860; i++) {
        func_8015C350(&D_80269F40[i]->unk9C, &D_80269F40[i]->unk78.x);
    }
    D_802902D8.unk58.x = D_802902D8.unk58.y = D_802902D8.unk58.z = 0.0f;
    D_802902D8.unk34 = D_8028FBD8.unk508->act.unk34;
    func_8017DBA0(4)->act.unk9C = func_8017DBA0(1)->act.unk9C;
    func_8017DBA0(5)->act.unk9C = func_8017DBA0(2)->act.unk9C;
    if (D_801E7530[0].unk12 == 0 && D_802004E0 > 10) {
        if (D_801FA700.prev == NULL) {
            func_8014B7F0(&D_801FA700, &D_801F0320, 0);
            D_801FA700.unk1D = 0xFF;
            D_801FA700.unk1E = 0xFF;
            D_801FA700.unk1F = 0xFF;
            D_801FA700.unk20 = 0;
            D_801FA700.unk22 = -D_801FA700.unk08->unk0C / 2;
            D_801FA738 = D_801E7744;
            D_801FA700.unk23 = -D_801FA700.unk08->unk0E / 2;
            func_8014AC1C(&D_801FA700, NULL);
        }
        D_801FA700.unk20 = D_801FA700.unk20 + MIN(MAX(-20.0, ((f32)D_801FA738 - (f32)D_801FA700.unk20) / 4.0), 20.0);
        if (D_801FA6FC != 0) {
            D_801FA6FC--;
        }
        D_802902D8.unkD4->unk04 = 0x29;
        if (D_801EC7D2 == 0) {
            D_801FA6F0[1] -= D_801FAA90[D_80202218].stickX / D_801E7738;
            D_801FA6F0[1] = MIN(MAX(4.712388981, D_801FA6F0[1]), 7.853981635);
            D_801FA6F0[0] += D_801FAA90[D_80202218].stickY / D_801E7734;
            D_801FA6F0[0] = MIN(MAX(5.89048622625, D_801FA6F0[0]), 7.0685834715);
            func_8015C350(&D_802902D8.unk9C, D_801FA6F0);
        }
        D_801FA6C0.x = D_801FA6C0.y = 0.0f;
        D_801FA6C0.z = 40.0f;
        func_801499A0(&D_801FA6C0, &D_801FA6C0, &D_802902D8.unk9C);
        func_801499A0(&D_801FA6D8, &D_801FA6CC, &D_802902D8.unk9C);
        VADD(&D_801FA6D8, &D_801FA6D8, &D_802902D8.unk34);
        func_80149398(&D_8028F8E0.unk34, &D_8028F8E0.unk34, D_801E772C, &D_801FA6D8, 1.0f - D_801E772C);
        VADD(&D_801FA6C0, &D_801FA6C0, &D_8028F8E0.unk34);
        D_801FA700.unk0C = D_801FA6C0;
        if (D_802AA708.unk00 < 3) {
            func_80149398(&D_801FA6C0, D_8028F9C8.unk100, D_801E7730, &D_801FA6C0, 1.0f - D_801E7730);
            D_801FA6E4 = D_801FA6C0;
            func_80162EAC(D_8028F8E0.unk34.x, D_8028F8E0.unk34.y, D_8028F8E0.unk34.z, &D_801FA6E4, &D_801ED3C4, 10, 0);
            func_80165230();
        }
        if (D_801FAA90[D_80202218].unk01A[2] != 0) {
            D_801FA750 = 1;
            D_801FA738 = 0;
        } else {
            D_801FA750 = 0;
            D_801FA738 = D_801E7744;
        }
        if (D_80269F40[0] != NULL) {
            if (D_801FA750 != 0) {
                D_80269F40[0]->unk26 = D_80269F40[0]->unk26 + MIN(MAX(-20, (100 - D_80269F40[0]->unk26) / 4), 20);
                col = D_80269F40[0]->unkC8->unk0C->unk14->unk18;
                col[0] = func_80149724(5.0f, D_802004E0, 0) * 63.0f + 192.0f;
                col[1] = 0;
                col[2] = 0;
                col += 4;
                col[0] = func_80149724(5.0f, D_802004E0, 0) * 63.0f + 192.0f;
                col[1] = 0;
                col[2] = 192.0f - func_80149724(6.0f, D_802004E0, 0) * 63.0f;
                col += 4;
                col[0] = func_80149724(5.0f, D_802004E0, 60) * 63.0f + 192.0f;
                col[1] = 192.0f - func_80149724(6.0f, D_802004E0, 80) * 63.0f;
                col[2] = 0;
                col += 4;
                col[0] = 0;
                col[1] = func_80149724(5.0f, D_802004E0, 20) * 63.0f + 192.0f;
                col[2] = 0;
                col += 4;
                col[0] = 0;
                col[1] = 0;
                col[2] = func_80149724(5.0f, D_802004E0, 40) * 63.0f + 192.0f;
                col += 4;
                col[0] = func_80149724(5.0f, D_802004E0, 60) * 63.0f + 192.0f;
                col[1] = func_80149724(5.0f, D_802004E0, 80) * 63.0f + 192.0f;
                col[2] = 0;
                col += 4;
                col[0] = 0;
                col[1] = func_80149724(5.0f, D_802004E0, 80) * 63.0f + 192.0f;
                col[2] = 192.0f - func_80149724(6.0f, D_802004E0, 60) * 63.0f;
            } else {
                D_80269F40[0]->unk26 = D_80269F40[0]->unk26 * 5 / 6;
            }
        }
        if (D_801FA750 == 0 && D_801F19B8 < 8 && D_801FA6FC == 0 && D_801FAA90[D_80202218].unk036[0] != 0) {
            D_801FA6FC = D_801E773C;
            func_801A9054(&D_802902D8, 0x19, 0);
        }
    } else {
        D_80290188[21] = 3;
    }
}

/* The frame of the fly-through func_80132648 starts. In its first ten frames
 * it looks at bit 4 + 5 * i of the save slot's unk08 for six worlds
 * (D_801FA74C is left saying whether the LAST of them is clear: it is zeroed
 * on every pass of the loop). If that leaves D_801FA74C zero, from frame 1300
 * on it shows the 26 records at 0x801F21BC one after another, a new one every
 * 100 frames: the record's eight bytes copied to D_801F2198 and drawn as a
 * line sliding in from the right, its text sliding in from the left, both
 * fading over the last 20 frames. Then enemy 0 is held between 20 and 40
 * above its floor, and a button (or a text record that opens with a space)
 * ends the fly-through.
 *
 * What the ROM decided:
 *  - `t` is a variable: the remainder is computed once (0x80132198) and its
 *    register read again behind the join at 0x80132240. Written out twice it
 *    is computed twice (358 instructions for 344).
 *  - `mask` is a variable, as in func_801230A8's copy of this loop in
 *    src/code_8011C7F0.c. Written into the test, `x & (1 << n)` is turned by
 *    fold into `(x >> n) & 1` (the srav/andi func_8013072C has, 342/344);
 *    the ROM has `sllv` / `and`. The member stays s32 as every file has it:
 *    no reference in the ROM shifts it unsigned. (A (u32) cast on either
 *    operand also stops fold and is byte-identical; the variable is the
 *    sibling's spelling and needs no claim about signedness.)
 *  - the slide is `x + MIN(MAX(-50.0f, -x / 4.0f), 50.0f)`: the tests come
 *    out in the ROM's order (below -50, below 50, below -50 again) only with
 *    the constant first in the MAX.
 *  - D_801FA740/44/48/4C are scalars: each is reached by absolute address
 *    at every reference, with two or more in a block. The alpha is the low
 *    byte of the s32 D_801FA744 (lbu D_801FA747). */
void func_801320E8(void) {
    s32 i;
    s32 t;
    s32 mask;

    if (D_802004E0 < 10) {
        D_801FA740 = 0;
        for (i = 0; i < 6; i++) {
            D_801FA74C = 0;
            mask = 1 << (i * 5 + 4);
            if ((D_801EAA44[D_801EAB24].unk08 & mask) == 0) {
                D_801FA74C = 1;
            }
        }
    }
    if (D_801FA74C == 0) {
        t = D_802004E0 % 100;
        if (t == 0 && D_802004E0 > 1300) {
            D_801FA744 = 0xFF;
            D_801FA748 = 320.0f;
            D_801FA740 = (D_801FA740 + 1) % 26;
        }
        if (t > 80) {
            D_801FA744 -= 15;
            if (D_801FA744 < 0) {
                D_801FA744 = 0;
            }
        }
        if (D_802004E0 >= 1300) {
            D_801FA748 = D_801FA748 + MIN(MAX(-50.0f, -D_801FA748 / 4.0f), 50.0f);
            if (D_801FA748 < 1.0f) {
                D_801FA748 = 1.0f;
            }
            for (i = 0; i < 8; i++) {
                D_801F2198[i] = D_801F21BC[D_801FA740].unk20[i];
            }
            func_801BC43C();
            func_8012C2B0(D_801F2198, 0xFF, 8);
            func_80145680(1);
            func_801469E4(D_801FA748 + 160.0f, 0x6E, 0xFF, 0xFF, 0xFF, D_801FA744, 1.0f, 1.0f, 1, &D_802AAFF0, 1);
            func_80145680(0);
            func_801469E4(160.0f - D_801FA748, 0x87, 0xFF, 0xFF, 0xFF, D_801FA744, 1.0f, 1.0f, 1, D_801F21BC[D_801FA740].unk00, 1);
        }
    }
    if (D_802996E8[0].actor.unkCC->unk00 < 20.0f && D_802996E8[0].actor.unkCC->unk00 != -1.0f) {
        D_802996E8[0].actor.unk58.y += 0.75;
    }
    if (D_802996E8[0].actor.unkCC->unk00 > 40.0f) {
        D_802996E8[0].actor.unk58.y -= 0.2;
    }
    if (*D_801EAF00[D_801F6CB0].unk00 == ' ' || (D_801EC749 != 0 && !(D_801E7530[0].unk54 & 1) && D_801E7530[0].unk5C == 0 && D_801E7530[0].unk0C == 0 && (func_801399EC(D_80202218) != 0 || (D_801FB280[D_80202218].button & 0x8000) || (D_801FB280[D_80202218].button & 0x4000)))) {
        D_801EE8E4.x /= 2.0f;
        D_801EE8E4.z /= 2.0f;
        func_80128DF8(0xF, 1, 1);
    }
    if (D_802004E0 > 20) {
        func_80114784();
    }
}

/* Start the fly-through of level 0x2D: tell the loader thread, reset the game
 * state's unk54, the two frame counters and the level, and double the x and
 * z of the vector at 0x801EE8E4.
 *
 * D_801EE8E4 is a Vec3f (or any struct with floats at +0 and +8): the ROM
 * forms its address once and reads and writes x through the register, while
 * z is two absolute accesses -- the anchor-and-refold shape of two members of
 * one object in a block. As two scalars both are absolute.
 *
 * IF THIS FUNCTION IS EVER RETURNED TO A PRAGMA, the bin subsegment at 0x2F63
 * in glover.yaml must go: its string is the last literal of the object's
 * .rodata and the bin carries the debris behind it; see the comment there. */
void func_80132648(void) {
    func_80155A44("setflythr2");
    func_80145680(0);
    D_801E7530[0].unk54 = 0;
    D_80201004 = 0;
    D_802004E0 = 0;
    func_8011FD80();
    D_801EE8E4.x *= 2.0f;
    D_801EE8E4.z *= 2.0f;
    func_8011FF40(0x2D);
    func_80114740();
    func_8014D548();
    D_801EC748 = 1;
}

