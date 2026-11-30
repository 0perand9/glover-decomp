#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* RUN 17'S OBJECT: vram [0x80133E60, 0x80139C34), 9 functions, 24020 bytes.
 * All nine are C.
 *
 * Shape: the controller layer and what the player does with it.
 * func_80133E60 starts the controllers up; func_80135568 is the per-frame
 * update of one port, which is func_8013407C (the read-back turned into the
 * game's Pad190: stick, dead zone, button edges and timers, and the demo
 * recorder) or, during a demo, the playback of a recorded button stream.
 * func_801366E8 is the player's controls for a frame, with the look-around
 * view (func_8013640C enters it, func_801364D0 leaves it) and the speed cap
 * func_80139ACC; func_8013990C / func_801399EC ask whether one of three
 * buttons is down / was just pressed. src/code_80139D70.c's main loop calls
 * the first, the per-frame pair and func_801366E8.
 *
 * notes/code_80133E60_NOTES.md has the frame tables, the Pad190 evidence
 * table and what -O0 does and does not let the ROM say about the source.
 *
 * This is one of the two seams notes/MAIN_CARVE.md investigated and DECLINED,
 * on the ground that "the two internal seams have NO fill at all" and each was
 * a ~78% FLUSH bet. That is still true of the fill; what has changed is that a
 * second mechanism is available.
 *
 * THE LOWER SEAM IS PROVED BY OPTIMISATION LEVEL, measured for both objects:
 *
 *   `addu $fp,$sp,$zero` (0x03A0F021, SN cc1's -O0 frame-pointer setup)
 *   occurs NINE times in [0x80133E60, 0x80139C34) -- at 0x80133E6C,
 *   0x8013408C, 0x80135578, 0x80136418, 0x801364E4, 0x80136714, 0x80139914,
 *   0x801399F4, 0x80139AD8 -- and NOT ONCE in [0x80133900, 0x80133E60).
 *
 * The nine are one per function, each inside its function's prologue. Below
 * the seam there is no frame pointer at all, and the two clearest cases
 * exclude -O0 outright rather than merely failing to show it: func_80133900's
 * FIRST instruction is `addu $a3,$a0,$zero`, with no stack adjustment
 * anywhere, and func_80133B90 is three instructions long
 * (lw 0xDC($a0) / jr $ra / move). At -O0 this cc1 allocates a frame and
 * spills every parameter to it before use, so neither shape is reachable at
 * -O0. A different optimisation level cannot be the same translation unit.
 *
 * BY FILL CLASS THE SEAM IS STILL FLUSH and nothing changes that:
 * func_80133E24's jr $ra is at 0x80133E58, its delay slot at 0x80133E5C, and
 * 0x80133E60 is `addiu $sp,$sp,-0x30` with no padding between. The fill
 * oracle is simply silent here; the opt-level argument is what makes the
 * boundary a proof, exactly as for code_8017F25C's head.
 *
 * THE UPPER SEAM IS FILL-PROVED: twelve non-zero bytes
 * "30C02E69 64617461 24340000" -- ASCII ".idata$4" -- at 0x80139C34, after
 * func_80139ACC's jr $ra at 0x80139C2C and its delay slot. Carved as
 * asm/main2z2; the object above it is src/code_80139C40.c.
 *
 * THE RCSID PARTITION AGREES, derived independently: run 17's 140 references
 * span instructions 0x8013647C..0x80139C0C, every one inside this range, and
 * run 16's single reference (-1.0f at 0x80105934) is at 0x80133D9C, below the
 * seam. No function references two runs.
 *
 * SPLAT MIS-SPLITS THIS OBJECT 9 -> 22. The extents are declared in
 * linker_scripts/symbol_addrs.txt; every merged address was checked three
 * ways and the function count is confirmed by the nine frame setups.
 *
 * RODATA: the object owns run 17, ROM 0x6940..0x6B9C (glover.yaml). It is
 * the period assembler's li.s/li.d pool and nothing else, per function in
 * first-use order, so the functions below write their constants as plain
 * literals and must stay in text order.
 */

/* The head of the run: the unreferenced "$Revision:" pair every source file
 * in this ROM emits. Nothing points at it, so splat cannot place it by
 * migration; it has to lead the file's rodata by hand or every later literal
 * in the run is emitted 0x24 bytes early. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_80133E60/D_80105940.s")

/* The actor sub-objects this file reaches (tags from include/structs.h). Each
 * is the union of what src/code_80165340.c and src/code_80162BE0.c name in
 * theirs, plus what this object shows; a member cites the instruction here
 * that reads or writes it at that width. */
typedef struct ActStats {                      /* Actor.unkD4 */
    /* 0x00 */ u8  unk00[2];
    /* 0x02 */ s8  unk02;
    /* 0x03 */ u8  unk03;
    /* 0x04 */ s16 unk04;      /* the actor's state. lh 0x4($v0) at 0x80136424 */
    /* 0x06 */ s16 unk06;
    /* 0x08 */ u8  unk08;
    /* 0x09 */ u8  unk09;      /* lbu 0x9($v0) at 0x801368C0 */
} Stats;

typedef struct ActShad {                       /* Actor.unkCC */
    /* 0x00 */ f32 unk00;      /* lwc1 0x0($v1) at 0x80138418 */
} Shad;

typedef struct ActBeh {                        /* Actor.unkD0 */
    /* 0x00 */ f32 unk00;      /* lwc1 at 0x80137DCC */
    /* 0x04 */ f32 unk04;      /* lwc1 at 0x80137DB4 */
    /* 0x08 */ f32 unk08;      /* passed as a float argument, lw $a1,0x8($v0) at 0x80139798 */
    /* 0x0C */ f32 unk0C;      /* lwc1 at 0x80138368 */
    /* 0x10 */ u8  pad10[8];
    /* 0x18 */ f32 unk18;
    /* 0x1C */ f32 unk1C;
    /* 0x20 */ f32 unk20;
    /* 0x24 */ u8  unk24;
    /* 0x25 */ s8  unk25;      /* lb 0x25($v0) at 0x80136950; sb at 0x80136474 */
    /* 0x26 */ u8  pad26[2];
    /* 0x28 */ f32 unk28;      /* swc1 at 0x80136A88 */
    /* 0x2C */ u8  pad2C[0x20];
    /* 0x4C */ f32 unk4C;
} Beh;

/* A surface an actor touches: the plane's normal, then (as
 * src/code_80165340.c has it) its constant and a material byte that indexes
 * D_801ED74C. */
typedef struct Plane {
    /* 0x00 */ Vec3f unk00;    /* lwc1 0x0 / 0x4 / 0x8 at 0x801373B8.. */
    /* 0x0C */ f32   unk0C;
    /* 0x10 */ u8    pad10[0x64];
    /* 0x74 */ u8    unk74;    /* lbu 0x74($v1) at 0x80138280 */
} Plane;

/* unk070 and unk074 are spelled as src/code_80162BE0.c spells them;
 * src/code_80165340.c reaches the same two floats as members of the first of
 * eight 0x24-byte records at +0x58. This object only stores one constant to
 * both and shows neither view. */
typedef struct ActCol {                        /* Actor.unkD8 */
    /* 0x000 */ Plane *unk000[4];  /* indexed 0..3 at 0x8013737C */
    /* 0x010 */ u8  pad010[0x60];
    /* 0x070 */ f32 unk070;
    /* 0x074 */ f32 unk074;
    /* 0x078 */ u8  pad078[0x110];
    /* 0x188 */ u8  unk188;        /* lbu 0x188($v0) at 0x80136838 */
    /* 0x189 */ u8  pad189[2];
    /* 0x18B */ u8  unk18B;
} Col;

/* The camera object at 0x8028F9C8, member for member as src/code_80162BE0.c
 * declares it (that file has the evidence for the base and for the actor
 * record at +4). One member is added: the word at +0x17C, inside what that
 * file carries as `u8 unk178[0x10]`, which func_801364D0 clears with
 * `sw $zero` (0x80136684). */
typedef struct Camera {
    /* 0x000 */ f32   unk000;
    /* 0x004 */ Actor unk004;
    /* 0x0E8 */ f32   unk0E8;
    /* 0x0EC */ f32   unk0EC;
    /* 0x0F0 */ f32   unk0F0;
    /* 0x0F4 */ f32   unk0F4;
    /* 0x0F8 */ s32   unk0F8;
    /* 0x0FC */ s32   unk0FC;
    /* 0x100 */ Vec3f *unk100;
    /* 0x104 */ Vec3f *unk104;
    /* 0x108 */ Vec3f *unk108;
    /* 0x10C */ Vec3f *unk10C;
    /* 0x110 */ Vec3f unk110;
    /* 0x11C */ s32   unk11C;
    /* 0x120 */ Vec3f unk120;
    /* 0x12C */ s32   unk12C;
    /* 0x130 */ s32   unk130;
    /* 0x134 */ Vec3f unk134;
    /* 0x140 */ Vec3f unk140;
    /* 0x14C */ s32   unk14C;
    /* 0x150 */ f32   unk150;
    /* 0x154 */ f32   unk154;
    /* 0x158 */ f32   unk158;
    /* 0x15C */ f32   unk15C;
    /* 0x160 */ f32   unk160;
    /* 0x164 */ f32   unk164;
    /* 0x168 */ f32   unk168;
    /* 0x16C */ f32   unk16C;
    /* 0x170 */ f32   unk170;
    /* 0x174 */ f32   unk174;
    /* 0x178 */ u8    unk178[4];
    /* 0x17C */ s32   unk17C;
    /* 0x180 */ u8    unk180[8];
    /* 0x188 */ f32   unk188[4];
    /* 0x198 */ f32   unk198;
    /* 0x19C */ f32   unk19C;
    /* 0x1A0 */ s32   unk1A0;
    /* 0x1A4 */ s32   unk1A4;
    /* 0x1A8 */ s32   unk1A8;
    /* 0x1AC */ s32   unk1AC;
    /* 0x1B0 */ s32   unk1B0;
    /* 0x1B4 */ s32   unk1B4;
    /* 0x1B8 */ s32   unk1B8;
    /* 0x1BC */ f32   unk1BC;
    /* 0x1C0 */ f32   unk1C0;
    /* 0x1C4 */ f32   unk1C4;
    /* 0x1C8 */ s16   unk1C8;
    /* 0x1CC */ s32   unk1CC;
} Camera;

/* One controller's state, 0x190 bytes: the stride is the ROM's own index
 * expansion, ((i * 3) << 3 + i) << 4. Four other files have a private view of
 * this record (src/code_80165340.c the fullest). The offsets agree with
 * theirs; the SPELLING does not, because this object, which fills the record
 * in, shows what they could not: the per-button members are arrays of
 * fourteen, one element per entry of the mask table D_801EC74C.
 *
 * Each array is shown by a site that forms its base in a register and adds a
 * variable index (func_8013407C; func_80135568 has the same loop):
 *   unk01A  u8   la D_801FAAAA at 0x801342E4, + i at 0x801342F4
 *   unk028  u8   la D_801FAAB8 at 0x801342B4, + i at 0x801342C4
 *   unk036  u8   la D_801FAAC6 at 0x8013434C, + i at 0x8013435C
 *   unk060  u8   la D_801FAAF0 at 0x801344A8, + i at 0x801344B8
 *   unk070  s32  la D_801FAB00 at 0x80134C64, + (i << 2) at 0x80134C70
 *   unk0A8  s32  la D_801FAB38 at 0x80134D24, + (i << 2) at 0x80134D30
 *   unk0E0  s32  la D_801FAB70 at 0x80134E14, + (i << 2) at 0x80134E20; also
 *                func_80133E60, 0x80133F6C
 * The loop bound is 14 everywhere (slti 0xE), and fourteen elements is the
 * distance from each array to the next: 0x1A, 0x28, 0x36; 0x60 to 0x6E; 0x70,
 * 0xA8, 0xE0, 0x118. Nothing in this object touches 0x44..0x5F.
 *
 * So src/code_80165340.c's unk036/unk037/unk038/unk039/unk03A/unk03B are
 * unk036[0..5], its unk01A/unk01B/unk01C are unk01A[0..2], unk01F is
 * unk01A[5], unk029 is unk028[1], unk060/unk061 are unk060[0..1], unk069 is
 * unk060[9] and its `s32 unk0E8` is unk0E0[2]; src/code_8011C7F0.c's
 * unk34..unk37 off D_801FAA92 are unk036[0..3]. A constant index assembles
 * to the same symbol+offset as a member of its own, so no other file's code
 * can tell. Its `f32 unk004` is the same member here. stickX/stickY are
 * src/code_8011AB30.c's names. */
typedef struct Pad190 {
    /* 0x000 */ s16 stickX;       /* sh 0x80134218; lh 0x801370F8; lhu, negu, sh 0x801377C4 */
    /* 0x002 */ s16 stickY;       /* sh 0x80134240; lh 0x80137158 */
    /* 0x004 */ f32 unk004;       /* the stick's length. swc1 0x801351E0; lwc1 0x8013772C */
    /* 0x008 */ f32 unk008;       /* its angle. swc1 0x801352B4, 0x80137878 */
    /* 0x00C */ f32 unk00C;       /* the three angles before it, newest first: */
    /* 0x010 */ f32 unk010;       /* lwc1/swc1 0x80134884..0x80134930 */
    /* 0x014 */ f32 unk014;
    /* 0x018 */ u8  pad018[2];
    /* 0x01A */ u8  unk01A[14];   /* button is down */
    /* 0x028 */ u8  unk028[14];   /* was down the frame before */
    /* 0x036 */ u8  unk036[14];   /* went down this frame */
    /* 0x044 */ u8  pad044[0x1C];
    /* 0x060 */ u8  unk060[14];   /* ignore it until it is let go */
    /* 0x06E */ u8  pad06E[2];
    /* 0x070 */ s32 unk070[14];   /* frames in its present state */
    /* 0x0A8 */ s32 unk0A8[14];   /* how long the state before lasted */
    /* 0x0E0 */ s32 unk0E0[14];   /* frames since it last went down */
    /* 0x118 */ s32 unk118;       /* a controller is plugged in. sw 0x80134008 */
    /* 0x11C */ u8  pad11C[0x6C];
    /* 0x188 */ f32 unk188;       /* unk004 a frame ago. lwc1 0x801340D4; swc1 0x80134130 */
    /* 0x18C */ f32 unk18C;       /* and two frames ago. swc1 0x801340E0; lwc1 0x801379F0 */
} Pad190; /* 0x190 */

/* The 0x5AC-byte object at 0x8028FBD8, as src/code_80165340.c establishes it
 * (base and size from func_801758D0's func_8013FBC0 call; see that file).
 * This is that file's declaration with three members named out of its
 * padding, each at the width this object reads it:
 *   +0x01C  s16     lh at 0x801367B8      (there: u8 unk1C[2])
 *   +0x4E4  Plane * lw at 0x801367E8, then lwc1 0x4 off it at 0x801367FC and
 *                   passed on as a plane at 0x80138698 (there: inside
 *                   u8 unk4D8[0x18])
 *   +0x570  s16     lh at 0x80137F4C      (there: u8 unk570[4]) */
typedef struct SfxSlot {
    /* 0x00 */ s32 handle;
    /* 0x04 */ s32 unk04;
    /* 0x08 */ s32 vol;
    /* 0x0C */ u8  pad0C[4];
    /* 0x10 */ s16 unk10;
    /* 0x12 */ u8  pad12[0xA];
} SfxSlot; /* 0x1C */

typedef struct Unk5AC {
    /* 0x000 */ s16    unk00;
    /* 0x002 */ s16    unk02;
    /* 0x004 */ s16    unk04;
    /* 0x006 */ u8     unk06[2];
    /* 0x008 */ s32    unk08;
    /* 0x00C */ s32    unk0C;
    /* 0x010 */ s16    unk10;
    /* 0x012 */ s16    unk12;
    /* 0x014 */ s8     unk14;
    /* 0x015 */ u8     unk15;
    /* 0x016 */ s16    unk16;
    /* 0x018 */ s32    unk18;
    /* 0x01C */ s16    unk1C;
    /* 0x01E */ s16    unk1E;
    /* 0x020 */ s16    unk20;
    /* 0x022 */ u8     unk22;
    /* 0x023 */ u8     unk23;
    /* 0x024 */ u8     unk24[2];
    /* 0x026 */ s16    unk26;
    /* 0x028 */ u8     unk28[4];
    /* 0x02C */ s32    unk2C;
    /* 0x030 */ Actor  unk030;
    /* 0x114 */ Actor  unk114;
    /* 0x1F8 */ u8     unk1F8[0x2AC];
    /* 0x4A4 */ f32    unk4A4;
    /* 0x4A8 */ Vec3f  unk4A8;     /* swc1 x3 at 0x80136E60; copied whole at 0x80138950 */
    /* 0x4B4 */ u8     unk4B4[8];
    /* 0x4BC */ void  *unk4BC;
    /* 0x4C0 */ u8     unk4C0[0x10];
    /* 0x4D0 */ void  *unk4D0;
    /* 0x4D4 */ f32   *unk4D4;
    /* 0x4D8 */ u8     unk4D8[0xC];
    /* 0x4E4 */ Plane *unk4E4;
    /* 0x4E8 */ u8     unk4E8[8];
    /* 0x4F0 */ Actor *unk4F0;     /* lw at 0x801383F8, then Actor members off it */
    /* 0x4F4 */ Vec3f  unk4F4;
    /* 0x500 */ s16    unk500;
    /* 0x502 */ u8     unk502[2];
    /* 0x504 */ s16    unk504;
    /* 0x506 */ u8     unk506[2];
    /* 0x508 */ struct Ply *unk508;
    /* 0x50C */ f32    unk50C;     /* lwc1 at 0x80138184 */
    /* 0x510 */ u8     unk510[8];
    /* 0x518 */ void  *unk518;
    /* 0x51C */ s16    unk51C;
    /* 0x51E */ u8     unk51E[0x12];
    /* 0x530 */ s16    unk530;     /* lh at 0x80137F3C */
    /* 0x532 */ u8     unk532[0x14];
    /* 0x546 */ s16    unk546;
    /* 0x548 */ u8     unk548[0xE];
    /* 0x556 */ s16    unk556;
    /* 0x558 */ u8     unk558[4];
    /* 0x55C */ s32    unk55C;
    /* 0x560 */ u8     unk560[4];
    /* 0x564 */ s32    unk564;
    /* 0x568 */ struct Prop *unk568[2];
    /* 0x570 */ s16    unk570;
    /* 0x572 */ u8     unk572[2];
    /* 0x574 */ SfxSlot unk574[2];
} Unk5AC; /* 0x5AC */

/* One row of the surface-material table at 0x801ED74C, stride 0x1C (the ROM
 * indexes it as ((i << 3) - i) << 2), as src/code_8015C350.c declares it. */
typedef struct SurfType {
    /* 0x00 */ f32 unk00;      /* lwc1 at 0x8013829C */
    /* 0x04 */ f32 unk04;
    /* 0x08 */ f32 unk08;
    /* 0x0C */ f32 unk0C;
    /* 0x10 */ f32 unk10;      /* lwc1 of D_801ED75C + index at 0x801386D4 */
    /* 0x14 */ f32 unk14;
    /* 0x18 */ f32 unk18;
} SurfType; /* 0x1C */

/* The 0x1C-byte save slot, as src/code_8011C7F0.c and src/code_80165340.c
 * declare it; this object reads unk11 of the current one (0x801396CC). */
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
    /* 0x14 */ u8  pad14[4];
    /* 0x18 */ s16 unk18;
    /* 0x1A */ s16 unk1A;
} SaveSlot; /* 0x1C */

/* libultra's controller status (src/libultra/io keeps its own copy in
 * controller.h, as src/code_8013FBC0.c does for OSContPad). This object shows
 * the 4-byte stride and the lbu at +3. */
typedef struct {
    /* 0x0 */ u16 type;
    /* 0x2 */ u8  status;
    /* 0x3 */ u8  errno;
} OSContStatus; /* 0x4 */

#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif
/* As src/code_80155B90.c, src/code_80179810.c and src/code_801B4010.c have
 * it. At -O0 the ROM's shape for it is: the operand computed once into the
 * result register, computed again for the test against zero, and negated in
 * place on the false side (0x80136FDC..0x80137018). */
#define ABS(x) ((x) > 0.0f ? (x) : -(x))

/* libultra's controller read-back, as src/code_8013FBC0.c declares it. This
 * object shows the 6-byte stride (index * 6, spelled ((i << 1) + i) << 1),
 * the lhu / sh at +0 (0x80134474, 0x801358E4) and the two stick bytes at +2
 * and +3 (0x80134628, 0x80134744). */
typedef struct {
    /* 0x0 */ u16 button;
    /* 0x2 */ s8  stick_x;
    /* 0x3 */ s8  stick_y;
    /* 0x4 */ u8  errno;
} OSContPad; /* 0x6 */

extern SaveSlot D_801EAA44[];
/* The port whose buttons are being recorded (compared with D_80202218 at
 * 0x8013534C and used as the index at 0x801353D4). */
extern s32 D_801EC744;
extern u8 D_801EC748;
extern u8 D_801EC749;
/* One mask per button, in the order of Pad190's arrays: la at 0x80134460,
 * + (i << 1) at 0x80134468. */
extern u16 D_801EC74C[14];
/* The demo's input record and the cursor into it: a run of (frame, buttons)
 * pairs of 16-bit words, closed by a frame of -1.
 * THE CURSOR IS A POINTER TO A 16-BIT TYPE: it is stepped by `lw / addiu 2 /
 * addu / sw` (0x801354C8, 0x801355EC, 0x801357B0, 0x801357DC), the extra
 * move being the post-increment's, where `+= 2` on a byte pointer has no
 * move (three instructions for the ROM's four, measured). The words go
 * through it with lhu / sh at 0x0. src/code_80180A80.c declares both `u8 *`
 * and casts; that object is -O2, where the two cannot be told apart. u16
 * against s16 is a CHOICE: every load through it is narrowed again by the
 * store that follows. The start pointer is declared the same type because
 * it is assigned to the cursor (0x801355D4); nothing here reads through it. */
extern u16 *D_801EC768;
/* The recorded port's buttons as a bit mask, this frame's and the frame
 * before's. CHOICE: one array of two. The ROM reads and writes 0x801EC76C and
 * 0x801EC76E as separate halfwords (0x801353A0, 0x801353A8) and nothing
 * relates them; two adjacent variables assemble identically. */
extern u16 D_801EC76C[2];
extern u16 D_801EC770;        /* lhu, addiu 1, sh at 0x80135538..0x80135548 */
extern s16 D_801EC772;        /* lh at 0x80135788; compared with -1 at 0x80135800 */
extern s16 D_801EC774;        /* lh at 0x80135818 */
extern f32 D_801EC778;
extern f32 D_801EC77C;
extern f32 D_801EC780;
extern f32 D_801EC784;
extern f32 D_801EC788;
extern s32 D_801EC78C;
extern f32 D_801EC794;
extern f32 D_801EC798;
extern f32 D_801EC79C;
extern u8 D_801EC7D3;
extern SurfType D_801ED74C[];
extern f32 D_801EEB84;
extern f32 D_801EF474;
extern f32 D_801F1A94;
extern u8 D_801F20F0;         /* as src/code_801B7B40.c */
extern s32 D_801FA9E0;
extern u16 D_801FA9E4;        /* sh at 0x801357AC; copied to OSContPad.button at 0x801358E4 */
extern s32 D_801FA9E8;
extern u8 D_801FA9F0[];
extern OSContStatus D_801FAA08[];
extern f32 D_801FAA1C;
extern u8 D_801FAA20[];
extern Pad190 D_801FAA90[];
extern u16 *D_801FB260;
extern u8 D_801FB264[];
extern u8 D_801FB268[];
extern OSContPad D_801FB280[];
extern Camera D_8028F9C8;
/* The word 4 bytes past the last member src/code_80162BE0.c's Camera names
 * (unk1CC at 0x8028FB94). No instruction this object has relates it to the
 * camera object, so it is declared on its own. */
extern s32 D_8028FB98;
/* Between the camera object and D_8028FBD8; src/code_801AE510.c declares it
 * the same way. */
extern f32 D_8028FBCC;
extern Unk5AC D_8028FBD8;
/* The 100 bytes behind D_8028FBD8, twenty-five words, as
 * src/code_80165340.c and src/code_8011C7F0.c declare them. */
extern s32 D_80290188[25];
extern Actor D_802902D8;
extern Actor D_8029F978;

int abs(int x);
f32 sqrtf(f32);
f32 sinf(f32);
f32 cosf(f32);
void osCreateMesgQueue(void *mq, void *msg, s32 count);
void osSetEventMesg(s32 e, void *mq, void *msg);
s32 osContInit(void *mq, u8 *bitpattern, OSContStatus *status);
/* Defined in C in other files, which have no caller outside themselves until
 * now and so are not in include/functions.h yet. func_801628F4 and
 * func_801B33A0 are declared there over private views of the actor record
 * (`Ent`, `ObjB`) and of the plane (`Vec3f`, `Cand`); the calls here pass
 * &D_802902D8 / &D_8029F978 and a contact plane. */
void func_80132DFC(s16 arg0);
void func_801492D4(Vec3f *v);
void func_80149350(Vec3f *a, Vec3f *b);
void func_801628F4(Actor *arg0, Vec3f *arg1, f32 arg2, f32 arg3, f32 arg4, s32 arg5);
void func_801B33A0(Actor *o, Plane **best, s32 *bestIdx);
/* Still assembly. */
f32 func_80147460(f32 y, f32 x);
void func_8016049C(Actor *a, f32 b, f32 c);
void func_80167604(s32 a);

void func_8013407C(s32 pad);
void func_80139ACC(Actor *a, f32 arg1, f32 arg2);

/* Vector operations over a `Vec3f *`.
 *
 * WHERE THE ROM REQUIRES THEM: func_80139ACC, three uses. At each of the
 * twelve component accesses they make to the velocity of the actor it is
 * handed, the ROM reloads the pointer and forms a + 0x58 in a register
 * (`lw` / `addiu 0x58`, at the addresses below), then loads or stores
 * 0x0 / 0x8 off it:
 *   VEC_LEN_XZ    0x80139AE8, 0x80139AF0 (x * x), 0x80139B04, 0x80139B0C
 *                 (z * z)
 *   VEC_SCALE_XZ  0x80139B64, 0x80139B6C (x: for the store, for the load)
 *                 and 0x80139B8C, 0x80139B94 (z) in one arm; 0x80139BBC,
 *                 0x80139BC4 and 0x80139BEC, 0x80139BF4 in the other
 * `a->unk58.x` does not do that (the offset folds into the load: 78
 * instructions for the ROM's 90, measured); a pointer expression does, and
 * at -O0 an inline function would be a call, so the pointer came from a
 * macro. What the ROM fixes is the order inside each: x * x before z * z,
 * each factor loaded through an address of its own; x scaled before z, the
 * factor evaluated again for z, the product taken vector first.
 * What it does not fix: whether the scale was `*=` or written out (both
 * re-form the address at -O0 and are byte-identical, measured), and whether
 * the macro was the operation or only the `&a->unk58` inside it.
 *
 * WHERE THEY ARE A CHOICE: func_801366E8, thirteen sites (nine VEC_LEN_XZ,
 * three VEC_LEN, one VEC_SCALE_XZ). Every vector there is a global's member
 * or a local, whose address is a constant or folds away, so the macro and
 * the plain members `v.x * v.x + v.z * v.z` are byte-identical (measured
 * both ways, 3209/3209). They use the macro so the file has one spelling:
 * func_80139ACC shows it existed in this source file. VEC_LEN is the same
 * expression with the y term between; no site in the ROM requires it.
 * notes/code_80133E60_NOTES.md has the table of every vector operation in
 * the object. */
#define VEC_LEN_XZ(v) sqrtf((v)->x * (v)->x + (v)->z * (v)->z)
#define VEC_LEN(v) sqrtf((v)->x * (v)->x + (v)->y * (v)->y + (v)->z * (v)->z)
#define VEC_SCALE_XZ(v, s) { (v)->x *= (s); (v)->z *= (s); }


/* Controller start-up: the SI message queue and its event, osContInit, a
 * second queue (the one the EEPROM layer in src/code_80132940.c uses), then
 * the per-port state. Every port's fourteen counters at +0xE0 start at
 * 999999, and each port that is plugged in and answering is marked present.
 *
 * The ports are walked from 3 down to 0, so `ret` ends as the LOWEST port
 * present, or -1 for none. The test that follows is `if (ret)`, which is true
 * for -1 as well (lw 0x1C($fp) / beqz at 0x8013402C): D_801EC749 is set only
 * when port 0 has a controller, cleared otherwise, and the function returns 0
 * on every path.
 *
 * `unused` is the frame's: the locals the code touches end at 0x1F($fp) and
 * the frame is 0x30, eight bytes more than those four locals make. Nothing
 * reads or writes 0x20..0x27($fp), so the source declared one more local
 * behind `ret` and did not use it; its type is not recoverable (anything from
 * one to eight bytes gives the same frame). */
s32 func_80133E60(void) {
    s32 i;
    s32 j;
    u8 pattern;
    s32 ret = -1;
    s32 unused;

    osCreateMesgQueue(D_801FA9F0, D_801FB264, 1);
    osSetEventMesg(5, D_801FA9F0, (void *)1);
    osContInit(D_801FA9F0, &pattern, D_801FAA08);
    osCreateMesgQueue(D_801FB268, D_801FAA20, 8);
    osSetEventMesg(5, D_801FB268, NULL);
    func_80132DFC(10000);
    for (i = 3; i >= 0; i--) {
        for (j = 0; j < 14; j++) {
            D_801FAA90[i].unk0E0[j] = 999999;
        }
        if (((pattern >> i) & 1) && !(D_801FAA08[i].errno & 8)) {
            D_801FAA90[i].unk118 = 1;
            ret = i;
        }
    }
    if (ret) {
        D_801EC749 = 0;
        ret = 0;
    } else {
        D_801EC749 = 1;
    }
    return ret;
}

/* One port's controller read-back turned into the game's Pad190: the stick
 * with its dead zone taken off, its length and angle, and for each of the
 * fourteen buttons whether it is down, was down, went down, and for how
 * long. The length two frames back is kept in unk188 / unk18C first.
 *
 * While D_8028FBD8.unk1C is set for the port in play (and the game is not in
 * mode 5, nothing in D_801F20F0 or D_801EC7D3, and either unk12 of the game
 * state is set or the level is not 0x2C, 0x2D, 0x13 or 0x28) the port reads
 * as idle: stick zeroed, every button up, and only button 3 still followed.
 * Otherwise:
 *   - each stick axis is clamped to +-0x4F and loses a dead zone of 5;
 *   - the angle history shifts and every button is updated: unk060 holds a
 *     button off until it has been let go once, unk036 is the press edge,
 *     unk070 counts frames in the present state (unk0A8 gets the count when
 *     it changes) and unk0E0 frames since the last press;
 *   - on the port in play, a centred stick takes the direction of buttons
 *     6..9 at full deflection;
 *   - unk004 is the stick's length and, if it is not zero, unk008 its angle;
 *   - while a demo is being recorded (D_801EC7F0 == 1) the recorded port's
 *     buttons are packed into a mask, and each frame the mask changes the
 *     pair (frame, raw buttons) is appended to the record.
 *
 * WHAT THE ROM DECIDED:
 *  - `v` is an int and each clamp is two statements: the byte is loaded,
 *    clamped below as a byte (lbu, then sll/sra 24 around the test,
 *    0x80134628..0x80134648) and stored to 0x14($fp); then reloaded and
 *    clamped above as a word (0x80134650..0x80134664). Each is the ROM's
 *    MAX / MIN shape: the operand moved to the result, one test, the bound
 *    moved over it.
 *  - `abs(v)` is the bgez / move / negu triple with the move in the delay
 *    slot (0x8013466C): cc1's own abs pattern, the only filled slot in the
 *    function.
 *  - `stickX = v - 5` reads v's low half (lhu 0x16($fp), 0x801346AC): the
 *    store narrows the load.
 *  - $s0 IS THE INDEX OF `unk004 = sqrtf(...)`. The ROM forms pad * 0x190
 *    before the call and keeps it in $s0 across it (0x8013510C, used at
 *    0x801351E0), where the next statement, `unk008 = func_80147460(...)`,
 *    forms its index after the call. sqrtf is a built-in to this cc1, and
 *    for a built-in the left side is expanded first; for an ordinary call
 *    the call comes first (measured on a two-line probe). No local is
 *    `register`.
 *  - `unk070[i]++` forms the element's address three times (0x80134C3C,
 *    0x80134C74, 0x80134CAC) and uses the last two: the statement's value,
 *    the store and the load each expand the reference.
 *  - The record's cursor is stepped in a statement of its own: the word is
 *    stored through it first (0x801354C4), then the cursor is reloaded and
 *    advanced. `*D_801FB260++ = x` advances first (1333 instructions for
 *    1339, measured).
 *  - `if (D_802004E0 == D_801FA9E0) return;` is a statement and not a fourth
 *    term of the condition above it: the ROM has bne over a jump
 *    (0x8013537C), where a last `&&` term is one branch.
 *  - The loop of the idle arm tests `i != 3` and repeats the two statements
 *    in both arms (0x80134298 and 0x80134370): they are written twice.
 *  - CHOICE, where the ROM cannot say: the idle arm ends in `return` (an
 *    else part holding the rest of the function puts the same jump at
 *    0x80134604). */
void func_8013407C(s32 pad) {
    s32 i;
    s32 v;

    D_801FAA90[pad].unk18C = D_801FAA90[pad].unk188;
    D_801FAA90[pad].unk188 = D_801FAA90[pad].unk004;
    if (D_801E7530[0].unk00 != 5 && D_801F20F0 == 0 && D_801EC7D3 == 0 && D_8028FBD8.unk1C != 0 && pad == D_80202218 &&
        (D_801E7530[0].unk12 != 0 || (D_801E7530[0].unk01 != 0x2C && D_801E7530[0].unk01 != 0x2D &&
                                      D_801E7530[0].unk01 != 0x13 && D_801E7530[0].unk01 != 0x28))) {
        D_801FAA90[pad].stickX = 0;
        D_801FAA90[pad].stickY = 0;
        D_801FAA90[pad].unk004 = 0.0f;
        for (i = 0; i < 14; i++) {
            if (i != 3) {
                D_801FAA90[pad].unk028[i] = D_801FAA90[pad].unk01A[i];
                D_801FAA90[pad].unk01A[i] = D_801FAA90[pad].unk036[i] = 0;
            } else {
                D_801FAA90[pad].unk028[i] = D_801FAA90[pad].unk01A[i];
                D_801FAA90[pad].unk01A[i] = D_801FAA90[pad].unk036[i] = 0;
                if (D_801FB280[pad].button & D_801EC74C[i]) {
                    if (D_801FAA90[pad].unk060[i] == 0) {
                        D_801FAA90[pad].unk01A[i] = 1;
                    }
                } else {
                    D_801FAA90[pad].unk060[i] = 0;
                }
                if (D_801FAA90[pad].unk01A[i] && D_801FAA90[pad].unk028[i] == 0) {
                    D_801FAA90[pad].unk036[i] = 1;
                }
            }
        }
        return;
    }
    v = MAX(D_801FB280[pad].stick_x, -0x4F);
    v = MIN(v, 0x4F);
    if (abs(v) > 5) {
        if (v > 0) {
            D_801FAA90[pad].stickX = v - 5;
        } else {
            D_801FAA90[pad].stickX = v + 5;
        }
    } else {
        D_801FAA90[pad].stickX = 0;
    }
    v = MAX(D_801FB280[pad].stick_y, -0x4F);
    v = MIN(v, 0x4F);
    if (abs(v) > 5) {
        if (v > 0) {
            D_801FAA90[pad].stickY = v - 5;
        } else {
            D_801FAA90[pad].stickY = v + 5;
        }
    } else {
        D_801FAA90[pad].stickY = 0;
    }
    D_801FAA90[pad].unk014 = D_801FAA90[pad].unk010;
    D_801FAA90[pad].unk010 = D_801FAA90[pad].unk00C;
    D_801FAA90[pad].unk00C = D_801FAA90[pad].unk008;
    for (i = 0; i < 14; i++) {
        D_801FAA90[pad].unk028[i] = D_801FAA90[pad].unk01A[i];
        D_801FAA90[pad].unk01A[i] = D_801FAA90[pad].unk036[i] = 0;
        if (D_801FB280[pad].button & D_801EC74C[i]) {
            if (D_801FAA90[pad].unk060[i] == 0) {
                D_801FAA90[pad].unk01A[i] = 1;
            }
        } else {
            D_801FAA90[pad].unk060[i] = 0;
        }
        if (D_801FAA90[pad].unk01A[i] && D_801FAA90[pad].unk028[i] == 0) {
            D_801FAA90[pad].unk036[i] = 1;
        }
        if (D_801FAA90[pad].unk028[i] == D_801FAA90[pad].unk01A[i]) {
            D_801FAA90[pad].unk070[i]++;
        } else {
            D_801FAA90[pad].unk0A8[i] = D_801FAA90[pad].unk070[i];
            D_801FAA90[pad].unk070[i] = 0;
        }
        if (D_801FAA90[pad].unk036[i]) {
            D_801FAA90[pad].unk0E0[i] = 0;
        } else {
            D_801FAA90[pad].unk0E0[i]++;
        }
    }
    if (pad == D_80202218 && D_801FAA90[pad].stickX == 0 && D_801FAA90[pad].stickY == 0) {
        if (D_801FAA90[pad].unk01A[8]) {
            D_801FAA90[pad].stickY = 0x4F;
        } else if (D_801FAA90[pad].unk01A[9]) {
            D_801FAA90[pad].stickY = -0x4F;
        }
        if (D_801FAA90[pad].unk01A[6]) {
            D_801FAA90[pad].stickX = -0x4F;
        } else if (D_801FAA90[pad].unk01A[7]) {
            D_801FAA90[pad].stickX = 0x4F;
        }
    }
    D_801FAA90[pad].unk004 = sqrtf(D_801FAA90[pad].stickX * D_801FAA90[pad].stickX + D_801FAA90[pad].stickY * D_801FAA90[pad].stickY);
    if (D_801FAA90[pad].unk004 > 0.0f) {
        D_801FAA90[pad].unk008 = func_80147460(D_801FAA90[pad].stickX, D_801FAA90[pad].stickY);
        D_801FAA90[pad].unk008 = func_801496C8(D_801FAA90[pad].unk008);
    }
    if (D_802004E0 < 10) {
        D_801EC770 = 0;
    }
    if (D_801EC7F0 == 1 && D_801EC744 == D_80202218 && D_802004E0 >= 10) {
        if (D_802004E0 == D_801FA9E0) {
            return;
        }
        D_801FA9E0 = D_802004E0;
        D_801EC76C[1] = D_801EC76C[0];
        D_801EC76C[0] = 0;
        for (i = 0; i < 14; i++) {
            if (D_801FAA90[D_801EC744].unk01A[i] || D_801FAA90[pad].unk036[i]) {
                D_801EC76C[0] |= 1 << i;
            }
        }
        if (D_801EC76C[1] != D_801EC76C[0]) {
            if (D_801EC768 != NULL) {
                *D_801FB260 = D_802004E0;
                D_801FB260++;
                *D_801FB260 = D_801FB280[pad].button;
                D_801FB260++;
            }
            D_801EC770 = 0;
        } else {
            D_801EC770++;
        }
    }
}

/* The per-frame controller update for one port. Outside a demo
 * (func_80124FF8() == 0) that is func_8013407C. During one, the port is fed
 * from the record instead: the cursor is set to the record's start while the
 * frame counter is below 9; each time the counter reaches the frame of the
 * next pair, that pair's buttons become current and the frame after it is
 * read; a frame of -1 ends the demo 0x14 frames later, and so does a press of
 * button 0, 1 or 3 on the real controller (only with D_801EC749 set, outside
 * level 0x27 and with no fade running). Ending it frees the record and calls
 * func_80128DF8. The current buttons are then written over the port's
 * read-back and run through the same button loop as func_8013407C, with the
 * stick held at zero, so the stick comes from buttons 6..9 alone.
 *
 * It is called once a frame at most: the frame it last ran in is kept in
 * D_801FA9E8 and a second call in the same frame returns.
 *
 * WHAT THE ROM DECIDED:
 *  - The three early exits are `return`s: each `j` to the epilogue is the
 *    whole of its arm (0x8013559C, 0x80135604) or is stepped over by a
 *    branch (0x8013561C over 0x80135624).
 *  - $s0 is the index of `unk004 = sqrtf(...)` again (0x801361EC, used at
 *    0x801362C0); see func_8013407C.
 *  - The frame is 0x28 with one local: 0x14($fp) is the rounding of the
 *    locals to 8 bytes, not a second variable (func_8013407C has its `v`
 *    there, and this function is 937 of 937 with `i` alone).
 *  - D_801EC774 is decremented with `--` and tested again from memory (lhu,
 *    addiu -1, addu, sh, then lh at 0x80135840). */
void func_80135568(s32 pad) {
    s32 i;

    if (!func_80124FF8()) {
        func_8013407C(pad);
        return;
    }
    if (D_802004E0 < 9) {
        if (D_801EC768 != NULL) {
            D_801FB260 = D_801EC768;
            D_801EC772 = *D_801FB260;
            D_801FB260++;
        }
        return;
    }
    if (D_802004E0 == D_801FA9E8) {
        return;
    }
    D_801FA9E8 = D_802004E0;
    if (D_801EC749 && D_801E7530[0].unk01 != 0x27 && D_801E7530[0].unk0C == 0 && D_801E7530[0].unk5C == 0 &&
        ((D_801FB280[D_80202218].button & D_801EC74C[0]) || (D_801FB280[D_80202218].button & D_801EC74C[1]) ||
         (D_801FB280[D_80202218].button & D_801EC74C[3]))) {
        func_80128DF8(0xF, 1, 0);
        func_80141720((void **)&D_801EC768);
        D_801FB260 = NULL;
        D_801EC7F0 = 0;
        D_801EC772 = -1;
        D_801FA9E4 = 0;
    }
    if (D_801EC772 == D_802004E0) {
        D_801FA9E4 = *D_801FB260;
        D_801FB260++;
        D_801EC772 = *D_801FB260;
        D_801FB260++;
        if (D_801EC772 == -1) {
            D_801EC774 = 0x14;
        }
    }
    if (D_801EC774 != 0) {
        D_801EC774--;
        if (D_801EC774 == 0) {
            if (D_801E7530[0].unk01 == 0x27) {
                func_80128DF8(2, 1, 0);
            } else {
                func_80128DF8(0xF, 1, 0);
            }
            func_80141720((void **)&D_801EC768);
            D_801FB260 = NULL;
            D_801EC7F0 = 0;
            D_801FA9E4 = 0;
            return;
        }
    }
    D_801FB280[pad].button = D_801FA9E4;
    D_801FAA90[pad].stickX = 0;
    D_801FAA90[pad].stickY = 0;
    D_801FAA90[pad].unk014 = D_801FAA90[pad].unk010;
    D_801FAA90[pad].unk010 = D_801FAA90[pad].unk00C;
    D_801FAA90[pad].unk00C = D_801FAA90[pad].unk008;
    for (i = 0; i < 14; i++) {
        D_801FAA90[pad].unk028[i] = D_801FAA90[pad].unk01A[i];
        D_801FAA90[pad].unk01A[i] = D_801FAA90[pad].unk036[i] = 0;
        if (D_801FB280[pad].button & D_801EC74C[i]) {
            if (D_801FAA90[pad].unk060[i] == 0) {
                D_801FAA90[pad].unk01A[i] = 1;
            }
        } else {
            D_801FAA90[pad].unk060[i] = 0;
        }
        if (D_801FAA90[pad].unk01A[i] && D_801FAA90[pad].unk028[i] == 0) {
            D_801FAA90[pad].unk036[i] = 1;
        }
        if (D_801FAA90[pad].unk028[i] == D_801FAA90[pad].unk01A[i]) {
            D_801FAA90[pad].unk070[i]++;
        } else {
            D_801FAA90[pad].unk0A8[i] = D_801FAA90[pad].unk070[i];
            D_801FAA90[pad].unk070[i] = 0;
        }
        if (D_801FAA90[pad].unk036[i]) {
            D_801FAA90[pad].unk0E0[i] = 0;
        } else {
            D_801FAA90[pad].unk0E0[i]++;
        }
    }
    if (D_801FAA90[pad].stickX == 0 && D_801FAA90[pad].stickY == 0) {
        if (D_801FAA90[pad].unk01A[8]) {
            D_801FAA90[pad].stickY = 0x4F;
        } else if (D_801FAA90[pad].unk01A[9]) {
            D_801FAA90[pad].stickY = -0x4F;
        }
        if (D_801FAA90[pad].unk01A[6]) {
            D_801FAA90[pad].stickX = -0x4F;
        } else if (D_801FAA90[pad].unk01A[7]) {
            D_801FAA90[pad].stickX = 0x4F;
        }
    }
    D_801FAA90[pad].unk004 = sqrtf(D_801FAA90[pad].stickX * D_801FAA90[pad].stickX + D_801FAA90[pad].stickY * D_801FAA90[pad].stickY);
    if (D_801FAA90[pad].unk004 > 0.0f) {
        D_801FAA90[pad].unk008 = func_80147460(D_801FAA90[pad].stickX, D_801FAA90[pad].stickY);
        D_801FAA90[pad].unk008 = func_801496C8(D_801FAA90[pad].unk008);
    }
}

/* Enters the look-around view: the player's state goes back to 0 if it was
 * 1, the mode D_801EC740 becomes 0 and the scene's eye shrinks to a radius of
 * 5 so that it can be flown to the player's head (func_801366E8 does the
 * flying; unkD0->unk25 is 1 while it is on its way and 2 once it is there).
 * The eye's yaw is remembered in D_801FAA1C for the way back.
 * The two radius members are one chained assignment: 0x74 is stored first,
 * 0x70 second, from one load of the constant. */
void func_8013640C(void) {
    if (D_802902D8.unkD4->unk04 == 1) {
        func_80167604(0);
    }
    D_801EC740 = 0;
    D_8028FB98 = 0;
    D_8028F9C8.unk1A4 = 0;
    D_8028F8E0.unk84.y = D_8028F8E0.unk78[1];
    D_8028F8E0.unkD0->unk25 = 1;
    D_801F1A94 = 0.002f;
    D_8028F8E0.unkD8->unk070 = D_8028F8E0.unkD8->unk074 = 5.0f;
    D_801FAA1C = D_8028F8E0.unk78[1];
}

/* Leaves the look-around view (and is the camera's reset: func_80162D18 in
 * src/code_80162BE0.c calls it): the camera's look-at point is put in front
 * of the scene's eye, D_801EC788 away scaled by the zoom D_801EEB84 clamped
 * to [0.5, 1], along the eye's pitch and yaw; the mode goes back to 1 and the
 * eye gets its radius of 40 back.
 * The clamp is the MIN(MAX()) pair and everything in it is double: the ROM
 * converts D_801EC788 once into $f20, holds it there across the three tests
 * and multiplies in each arm (fold distributes the product over the
 * conditional and saves the shared operand; the arm for 1.0 folds to a plain
 * move, 0x801365AC). */
void func_801364D0(void) {
    Vec3f sp10;

    sp10.z = D_801EC788 * MIN(MAX(0.5, D_801EEB84), 1.0);
    sp10.x = sp10.y = 0.0f;
    func_8014915C(&sp10, &sp10, -D_8028F8E0.unk78[0], 0);
    func_801490AC(&sp10, &sp10, D_8028F8E0.unk78[1]);
    D_8028F9C8.unk004.unk34.x = D_8028F8E0.unk34.x + sp10.x;
    D_8028F9C8.unk004.unk34.y = D_8028F8E0.unk34.y + sp10.y;
    D_8028F9C8.unk004.unk34.z = D_8028F8E0.unk34.z + sp10.z;
    D_801EC740 = 1;
    D_8028F9C8.unk1A4 = 1;
    D_8028F8E0.unkD0->unk25 = 0;
    D_8028F8E0.unkD0->unk28 = 0.05f;
    D_8028F9C8.unk17C = 0;
    D_8028F9C8.unk174 = 1.0f;
    D_801F1A94 = 0.003f;
    D_8028F8E0.unkD8->unk070 = D_8028F8E0.unkD8->unk074 = 40.0f;
}

/* The player's controls for one frame: the pause request, the look-around
 * view, and the stick turned into a heading and a push on whatever the
 * player is driving. D_802902D8 is the player, D_8029F978 the ball,
 * D_8028F8E0 the scene's eye; D_802902D8.unkD4->unk04 is the player's state
 * and decides nearly everything below.
 *
 *  1. Button 3 pressed with nothing else going on asks for the pause
 *     (func_801793DC, D_801EC7D3).
 *  2. Nothing more while D_8028FBD8.unk1C is set.
 *  3. In the ordinary view (D_801EC740 1 or 2), standing on something that
 *     allows it, button 12 enters the look-around view (func_8013640C).
 *     Once the eye has arrived there (its unkD0->unk25 is 2), buttons 13,
 *     12, 0, 1 and 2 ask to leave: D_8028FB98 is set and the presses are
 *     swallowed.
 *  4. The look-around view (D_801EC740 == 0): the eye's place is the point
 *     (0, 15, -20) turned by its pitch and yaw and added to the player. On
 *     the way in it is flown there; once there the stick turns the target
 *     angles (pitch kept out of the band between 0.6 and 4.962388981), and a
 *     turn that would push the eye into one of its contact planes is taken
 *     back. On the way out the angles go back to D_801EC794 and the yaw
 *     func_8013640C remembered, and func_801364D0 ends the view when they
 *     are within 0.1. Nothing else happens in this view.
 *  5. The stick (unk004 its length, unk008 its angle) sets the player's
 *     heading unk84.y against the eye's yaw, except in the states listed.
 *  6. The push. States 0x1F, 0x21, 1, 2, 0x1D, 0x23, 0x15, 0x24 and 0x12
 *     push the player along the heading; 3 and 0xE push the ball along the
 *     stick as the eye sees it; 0x14 does the same with other constants and
 *     pushes it the other way unless the save slot's unk11 is set. A push on
 *     something that stands on a plane goes through func_801628F4, and the
 *     change it makes to the velocity is left in D_8028FBD8.unk4A8. Each
 *     ends by capping the speed with func_80139ACC.
 *
 * WHAT THE ROM DECIDED. The object is -O0, so every statement compiles by
 * itself; the function came out 3209 of 3209 at the first complete build,
 * and what is below is the reading the instruction order gives, not a
 * search. The points where the ROM says something about the source:
 *
 *  - THE FRAME, 0x80: six outgoing argument words (func_801628F4 takes six),
 *    locals from 0x18($fp), $fp and $ra at 0x58, four call-saved FP pairs
 *    above. Every byte of the locals is accounted for:
 *      0x18 sp18   0x1C sp1C   0x20 sp20   0x24 sp24      four floats
 *      0x28 sp28   0x38 sp38   two Vec3f, each on an 8-byte boundary and
 *                              rounded up to 16 (0x34 and 0x44 are that
 *                              rounding, not locals)
 *      0x48 sp48   0x4C sp4C   0x50 sp50   0x54 sp54
 *    Declaration order is slot order.
 *  - sp18's initialiser is a dead store and is the ROM's: `sw $zero,
 *    0x18($fp)` is the function's first instruction (0x80136718) and all
 *    three later uses assign it first.
 *  - `sp20 = func_801494CC(...)` at 0x801370CC is also dead: the next
 *    statement but one overwrites sp20 with the pitch, and nothing reads it
 *    between. The call and its store are in the ROM.
 *  - $f20 AND $f22 ARE THE TWO `sp18 * 2.0f`. cc1 turns x * 2.0f into x + x
 *    and saves x; at -O0 a saved expression keeps its register to the end of
 *    the function, so each of the two gets a call-saved register of its own
 *    (0x80138824, 0x80139144) and neither is reused. $f24 and $f26 are
 *    ordinary temporaries: the double factor and the first sinf/cosf term,
 *    each alive across the second call of its statement (0x80138AA0,
 *    0x80138AF4 and three more times). No local is `register`.
 *  - A float met by an unsuffixed constant is computed in double: the 0.1,
 *    0.6, 0.8, 0.32 and 1.25 below, `/ 0.5 * ... * 10.0`, and
 *    `+ 1.570796327` inside the sinf/cosf arguments all show as cvt.d.s and
 *    an 8-byte pool entry. 2.8559933218181817 at 0x801059D0 is
 *    3.141592654 / 1.1 to the last bit, and 4.962388981 is that pi times 1.5
 *    plus 0.25; how the source spelled either is not recoverable (CHOICE: the
 *    quotient for the first, the value for the second).
 *  - The sum `unkD0->unk00 + ball->unkD0->unk00 / 2.0f` (0x801381E0) has the
 *    player's pointer loaded BEFORE the ball's although the ball's term is
 *    the add's first operand in the ROM: expand_binop swaps a commutative
 *    operation's operands when only the second is in a register, so the
 *    order of the pointer loads is the source order and the order of the
 *    operands is not. Written the other way round the ball's pointer is
 *    loaded first (16 instructions differ, measured).
 *  - `unkCC->unk00 >= unk30 + 8.0f` (0x80138434) is spelled that way round
 *    for the same reason: unkCC is loaded first, the sum second, and the
 *    compare is c.le.s sum, unk00. `unk30 + 8.0f <= unkCC->unk00` loads them
 *    in the other order (10 instructions differ, measured).
 *  - A plane is handed to func_80149318, func_801628F4 and func_80148D0C as
 *    its normal, `&p->unk00`; at offset 0 that is the pointer itself, so the
 *    ROM does not show whether the source took the member's address or cast.
 *  - The states are tested one `==` or `!=` at a time, re-reading
 *    unkD4->unk04 each time; there is no jump table and no `switch` (a
 *    switch reads its operand once).
 *  - `if (D_8028FBD8.unk1C != 0) return;` is a return and not a wrapped
 *    body: the ROM has a beqz (0x801367BC) over an unconditional jump to
 *    the epilogue (0x801367C4), where a wrapped body tests once. So is the exit at
 *    0x801384FC, which is followed by the dead jump over its else part
 *    (0x80138504), and the one inside the loop at 0x80137458.
 *  - CHOICE, where the ROM cannot say: the mode test at 0x801376D4 is
 *    written as a return, and the three states at the end as if / else if /
 *    else. A body wrapped in the first, or a `return` closing each arm of
 *    the second, puts the same jumps to the epilogue at the same addresses
 *    (0x801376FC; 0x80138A08, 0x8013939C, 0x80139874).
 *
 * Every vector here is a global's member or a local, so no access forms an
 * address in a register; the lengths and the one XZ scale are written with
 * the macros func_80139ACC requires, as a CHOICE (see the note at
 * VEC_LEN_XZ). */
void func_801366E8(void) {
    f32 sp18 = 0.0f;
    f32 sp1C;
    f32 sp20;
    f32 sp24;
    Vec3f sp28;
    Vec3f sp38;
    Plane *sp48;
    s32 sp4C;
    s32 sp50;
    f32 sp54;

    if (D_801FAA90[D_80202218].unk036[3] && D_801EC7D3 == 0 && D_801E7530[0].unk0C == 0 && D_801E7470 == 0 && D_801EC748 == 0) {
        func_801793DC(0xB3, 0x78, 0x80, 0x80);
        D_801EC7D3 = 1;
    }
    if (D_8028FBD8.unk1C != 0) {
        return;
    }
    if (D_802902D8.unkD4->unk04 != 0x28 && (D_8028FBD8.unk4E4 == NULL || D_8028FBD8.unk4E4->unk00.y > 0.0f) &&
        D_801E7530[0].unk01 != 0x28 &&
        (D_802902D8.unkD8->unk188 || D_802902D8.unkD4->unk04 == 0x18 || D_802902D8.unkD4->unk04 == 0x19 ||
         (D_8029F978.unk2C == &D_802902D8 &&
          (D_8029F978.unkD8->unk188 || ((D_8029F978.unk28 & 0x200000) && D_8029F978.unkD4->unk09)))) &&
        (D_801EC740 == 1 || D_801EC740 == 2)) {
        if (D_801FAA90[D_80202218].unk036[12]) {
            func_8013640C();
        }
    } else if (D_8028F8E0.unkD0->unk25 == 2) {
        if (D_801FAA90[D_80202218].unk036[13] || D_801FAA90[D_80202218].unk036[12] || D_801FAA90[D_80202218].unk036[0] ||
            D_801FAA90[D_80202218].unk036[1] || D_801FAA90[D_80202218].unk036[2]) {
            D_8028FB98 = 1;
            D_8028F8E0.unkD0->unk28 = 0.5f;
            if (D_801FAA90[D_80202218].unk036[13]) {
                D_801FAA90[D_80202218].unk060[13] = 1;
                D_801FAA90[D_80202218].unk01A[13] = 0;
                D_801FAA90[D_80202218].unk036[13] = 0;
                D_801FAA90[D_80202218].unk0E0[13] = 999999;
            }
            if (D_801FAA90[D_80202218].unk036[0]) {
                D_801FAA90[D_80202218].unk060[0] = 1;
                D_801FAA90[D_80202218].unk01A[0] = 0;
                D_801FAA90[D_80202218].unk036[0] = 0;
                D_801FAA90[D_80202218].unk0E0[0] = 999999;
            }
            if (D_801FAA90[D_80202218].unk036[1]) {
                D_801FAA90[D_80202218].unk060[1] = 1;
                D_801FAA90[D_80202218].unk01A[1] = 0;
                D_801FAA90[D_80202218].unk036[1] = 0;
                D_801FAA90[D_80202218].unk0E0[1] = 999999;
            }
            if (D_801FAA90[D_80202218].unk036[2]) {
                D_801FAA90[D_80202218].unk060[2] = 1;
                D_801FAA90[D_80202218].unk01A[2] = 0;
                D_801FAA90[D_80202218].unk036[2] = 0;
                D_801FAA90[D_80202218].unk0E0[2] = 999999;
            }
        }
    }
    if (D_801EC740 == 0) {
        D_8028FBD8.unk4A8.x = D_8028FBD8.unk4A8.y = D_8028FBD8.unk4A8.z = 0.0f;
        sp38.z = -20.0f;
        sp38.x = 0.0f;
        sp38.y = 15.0f;
        func_8014915C(&sp28, &sp38, -D_8028F8E0.unk78[0], 0);
        func_801490AC(&sp38, &sp28, D_8028F8E0.unk78[1]);
        sp38.x += D_802902D8.unk34.x;
        sp38.y += D_802902D8.unk34.y;
        sp38.z += D_802902D8.unk34.z;
        sp28.x = sp38.x - D_8028F8E0.unk34.x;
        sp28.y = sp38.y - D_8028F8E0.unk34.y;
        sp28.z = sp38.z - D_8028F8E0.unk34.z;
        sp24 = VEC_LEN(&sp28);
        if (D_8028F8E0.unkD0->unk25 == 2) {
            if (D_8028FB98 != 0) {
                D_8028F8E0.unk84.x = D_801EC794;
                D_8028F8E0.unk84.y = D_801FAA1C;
                if (ABS(D_8028F8E0.unk78[0] - D_8028F8E0.unk84.x) < 0.1 && ABS(D_8028F8E0.unk78[1] - D_8028F8E0.unk84.y) < 0.1) {
                    func_801364D0();
                    D_8028FB98 = 0;
                }
            } else {
                sp20 = func_801494CC(D_8028F8E0.unk84.y, D_802902D8.unk78[1]);
                D_8028F8E0.unk84.y -= D_801FAA90[D_80202218].stickX / 800.0f;
                sp20 = D_8028F8E0.unk84.x;
                D_8028F8E0.unk84.x = func_801496C8(D_8028F8E0.unk84.x - D_801FAA90[D_80202218].stickY / 800.0f);
                if (D_8028F8E0.unk84.x > 0.6 && D_8028F8E0.unk84.x < 4.962388981) {
                    if (sp20 <= 3.141592654 / 1.1) {
                        D_8028F8E0.unk84.x = 0.6f;
                    } else {
                        D_8028F8E0.unk84.x = 4.962388981f;
                    }
                }
                if (D_8028FB98 == 0) {
                    sp38.z = -20.0f;
                    sp38.x = 0.0f;
                    sp38.y = 15.0f;
                    func_8014915C(&sp28, &sp38, -D_8028F8E0.unk84.x, 0);
                    func_801490AC(&sp38, &sp28, D_8028F8E0.unk84.y);
                    sp38.x += D_802902D8.unk34.x;
                    sp38.y += D_802902D8.unk34.y;
                    sp38.z += D_802902D8.unk34.z;
                    sp28.x = sp38.x - D_8028F8E0.unk34.x;
                    sp28.y = sp38.y - D_8028F8E0.unk34.y;
                    sp28.z = sp38.z - D_8028F8E0.unk34.z;
                    sp24 = VEC_LEN(&sp28);
                    for (sp50 = 0; sp50 < 4; sp50++) {
                        if (D_8028F8E0.unkD8->unk000[sp50] != NULL) {
                            if (sp28.x * D_8028F8E0.unkD8->unk000[sp50]->unk00.x + sp28.y * D_8028F8E0.unkD8->unk000[sp50]->unk00.y +
                                sp28.z * D_8028F8E0.unkD8->unk000[sp50]->unk00.z < -0.1) {
                                D_8028F8E0.unk84.x = D_8028F8E0.unk78[0];
                                D_8028F8E0.unk84.y = D_8028F8E0.unk78[1];
                                return;
                            }
                        }
                    }
                }
            }
        } else {
            if (sp24 > 20.0f) {
                D_8028F8E0.unk84.y = D_802902D8.unk78[1];
                D_8028F8E0.unk84.x = 6.07f;
                D_8028F8E0.unkD0->unk28 = MIN(20.0f / sp24, 0.2);
            } else {
                D_8028F8E0.unkD0->unk28 = 0.1f;
                D_8028F8E0.unkD0->unk25 = 2;
            }
        }
        sp38.z = -20.0f;
        sp38.x = 0.0f;
        sp38.y = 15.0f;
        func_8014915C(&sp28, &sp38, -D_8028F8E0.unk78[0], 0);
        func_801490AC(&sp38, &sp28, D_8028F8E0.unk78[1]);
        sp38.x += D_802902D8.unk34.x;
        sp38.y += D_802902D8.unk34.y;
        sp38.z += D_802902D8.unk34.z;
        sp28.x = sp38.x - D_8028F8E0.unk34.x;
        sp28.y = sp38.y - D_8028F8E0.unk34.y;
        sp28.z = sp38.z - D_8028F8E0.unk34.z;
        sp24 = VEC_LEN(&sp28);
        if (sp24 > D_801EC784) {
            func_80148D0C(&D_8028F8E0.unk34, &sp28, D_801EC784 / sp24);
        } else {
            D_8028F8E0.unk34 = sp38;
        }
    }
    if (D_801EC740 != 1 && D_801EC740 != 2) {
        return;
    }
    if (D_801FAA90[D_80202218].unk004 >= 5.0f) {
        if (D_8028FBD8.unk4E4 != NULL && D_8028FBD8.unk4E4->unk00.y == -1.0f) {
            D_801FAA90[D_80202218].stickX = -D_801FAA90[D_80202218].stickX;
            D_801FAA90[D_80202218].unk008 = func_80147460(D_801FAA90[D_80202218].stickX, D_801FAA90[D_80202218].stickY);
            D_801FAA90[D_80202218].unk008 = func_801496C8(D_801FAA90[D_80202218].unk008);
        }
        if (D_801EC78C == 1 && (D_802902D8.unkD4->unk04 == 5 || D_802902D8.unkD4->unk04 == 0xB)) {
            D_802902D8.unk84.y = func_801496C8(D_801FAA90[D_80202218].stickX / D_801EC780 + D_802902D8.unk84.y);
        } else if (((D_802902D8.unkD4->unk04 != 0xB && D_802902D8.unkD4->unk04 != 5) ||
                    (D_801FAA90[D_80202218].unk18C > D_801EC79C && D_801FAA90[D_80202218].unk004 > D_801EC79C)) &&
                   D_802902D8.unkD4->unk04 != 0x29 && D_802902D8.unkD4->unk04 != 0x1C &&
                   (D_802902D8.unkD4->unk04 != 0x26 || D_802902D8.unkD8->unk188) && D_802902D8.unkD4->unk04 != 8 &&
                   D_802902D8.unkD4->unk04 != 0x18 && D_802902D8.unkD4->unk04 != 0x19 && D_802902D8.unkD4->unk04 != 7 &&
                   D_802902D8.unkD4->unk04 != 0x23 && D_802902D8.unkD4->unk04 != 0x2C &&
                   (D_802902D8.unkD4->unk04 != 0x20 || D_80290188[23] != 0xF)) {
            D_802902D8.unk84.y = func_801496C8(-D_801FAA90[D_80202218].unk008 + D_8028F8E0.unk78[1]);
        }
        if (D_802902D8.unkD4->unk04 == 5 || D_802902D8.unkD4->unk04 == 0xB) {
            D_802902D8.unkD0->unk28 = D_801FAA90[D_80202218].unk004 / 80.0f * 0.6;
        }
        D_802902D8.unk70 = D_8028FBCC;
    } else {
        if (D_802902D8.unkD4->unk04 == 0xB || D_802902D8.unkD4->unk04 == 5) {
            D_802902D8.unk84.y = D_802902D8.unk78[1];
        }
    }
    if (D_802902D8.unkD4->unk04 == 0x1F || D_802902D8.unkD4->unk04 == 0x21 || D_802902D8.unkD4->unk04 == 1 ||
        D_802902D8.unkD4->unk04 == 2 || D_802902D8.unkD4->unk04 == 0x1D || D_802902D8.unkD4->unk04 == 0x23 ||
        D_802902D8.unkD4->unk04 == 0x15 || D_802902D8.unkD4->unk04 == 0x24 || D_802902D8.unkD4->unk04 == 0x12) {
        sp28.x = 0.0f;
        sp28.y = 0.0f;
        sp28.z = D_802902D8.unkD0->unk04 * 10.0f / D_802902D8.unkD0->unk00 * D_801FAA90[D_80202218].unk004 / 180.0f;
        sp18 = func_801496C8(D_8028F8E0.unk78[1] - D_801FAA90[D_80202218].unk008);
        func_801490AC(&sp28, &sp28, sp18);
        if (D_802902D8.unkD4->unk04 == 0x1F) {
            sp28.x *= 0.8;
            sp28.z *= 0.8;
        } else if (D_802902D8.unkD4->unk04 == 0x12) {
            sp28.x *= D_801EC798;
            sp28.z *= D_801EC798;
        } else if (D_802902D8.unkD4->unk04 == 0x23) {
            if ((D_8028FBD8.unk530 != 0 || D_8028FBD8.unk570 != 0) && D_802902D8.unkD8->unk000[0] != NULL) {
                func_80149318(&sp38, &D_802902D8.unkD8->unk000[0]->unk00);
            } else {
                func_80149318(&sp38, &D_802902D8.unk58);
            }
            func_80149604(&sp38);
            sp24 = sp28.x * sp38.x + sp28.z * sp38.z;
            if (sp24 > 0.0f) {
                sp28.x *= D_801EC778;
                sp28.z *= D_801EC778;
                sp38.x *= D_801EC778;
                sp38.z *= D_801EC778;
            } else {
                sp28.x *= 1.0f - (1.0f - D_801EC778) / 2.0f;
                sp28.z *= 1.0f - (1.0f - D_801EC778) / 2.0f;
                sp38.x *= 1.0f - (1.0f - D_801EC778) / 2.0f;
                sp38.z *= 1.0f - (1.0f - D_801EC778) / 2.0f;
            }
            sp38.x *= sp24;
            sp38.z *= sp24;
            func_80149350(&sp28, &sp38);
        }
        if (D_802902D8.unkD4->unk04 == 0x21) {
            sp28.x *= D_8028FBD8.unk50C / D_801ED680;
            sp28.z *= D_8028FBD8.unk50C / D_801ED680;
            if (D_8029F978.unk2C == &D_802902D8) {
                sp28.x *= D_802902D8.unkD0->unk00 / (D_802902D8.unkD0->unk00 + D_8029F978.unkD0->unk00 / 2.0f);
                sp28.z *= D_802902D8.unkD0->unk00 / (D_802902D8.unkD0->unk00 + D_8029F978.unkD0->unk00 / 2.0f);
            }
        }
        if (D_802902D8.unkD8->unk000[0] != NULL) {
            if (D_801ED74C[D_802902D8.unkD8->unk000[0]->unk74].unk00 > 1.0f) {
                sp28.x /= D_801ED74C[D_802902D8.unkD8->unk000[0]->unk74].unk00 / 2.0f;
                sp28.z /= D_801ED74C[D_802902D8.unkD8->unk000[0]->unk74].unk00 / 2.0f;
                sp1C = D_802902D8.unkD0->unk0C * D_801ED74C[D_802902D8.unkD8->unk000[0]->unk74].unk00 / 3.0f;
            } else {
                sp1C = D_802902D8.unkD0->unk0C * D_801ED74C[D_802902D8.unkD8->unk000[0]->unk74].unk00;
            }
        } else {
            if (D_802902D8.unkD4->unk04 == 0x24) {
                if (D_8028FBD8.unk4F0->unkD8->unk188 == 0) {
                    if (D_8028FBD8.unk4F0->unkCC->unk00 == -1.0f ||
                        D_8028FBD8.unk4F0->unkCC->unk00 >= D_8028FBD8.unk4F0->unk30 + 8.0f) {
                        sp28.x *= D_801EC77C;
                        sp28.y *= D_801EC77C;
                        sp28.z *= D_801EC77C;
                        func_8016049C(D_8028FBD8.unk4F0, VEC_LEN_XZ(&sp28), D_8028FBD8.unk4F0->unkD0->unk0C);
                    }
                }
                return;
            } else {
                sp1C = D_802902D8.unkD0->unk0C;
            }
        }
        sp20 = VEC_LEN_XZ(&D_802902D8.unk58);
        if (D_8028FBD8.unk4E4 != NULL) {
            sp48 = D_8028FBD8.unk4E4;
        } else {
            if (D_802902D8.unkD8->unk000[0] != NULL) {
                func_801B33A0(&D_802902D8, &sp48, &sp4C);
                if (sp48 != NULL && sp48->unk00.y <= D_801EF474) {
                    sp48 = NULL;
                }
            } else {
                sp48 = NULL;
            }
        }
        if (sp48 != NULL) {
            sp18 = VEC_LEN_XZ(&sp28);
            if (sp18 != 0.0f) {
                sp38 = D_802902D8.unk58;
                if (D_802902D8.unk28 & 0x8000) {
                    func_801628F4(&D_802902D8, &sp48->unk00, sp18, D_802902D8.unkD0->unk0C, D_802902D8.unk84.y, 1);
                } else {
                    if (D_801ED74C[sp48->unk74].unk10 == 1.0f) {
                        func_801628F4(&D_802902D8, &sp48->unk00,
                                      ((sp28.x * sp48->unk00.x + sp28.z * sp48->unk00.z) / (sp18 * 3.0f) + 1.0f) * sp18,
                                      D_802902D8.unkD0->unk0C,
                                      func_801496C8(-D_801FAA90[D_80202218].unk008 + D_8028F8E0.unk78[1]), 0);
                    } else {
                        func_801628F4(&D_802902D8, &sp48->unk00,
                                      ((sp28.x * sp48->unk00.x + sp28.z * sp48->unk00.z) / (sp18 * 2.0f) + 1.0f) * sp18,
                                      D_802902D8.unkD0->unk0C,
                                      func_801496C8(-D_801FAA90[D_80202218].unk008 + D_8028F8E0.unk78[1]), 0);
                        func_80148D0C(&D_802902D8.unk58, &sp48->unk00, -D_801ED680);
                    }
                }
                D_8028FBD8.unk4A8.x = D_802902D8.unk58.x - sp38.x;
                D_8028FBD8.unk4A8.y = D_802902D8.unk58.y - sp38.y;
                D_8028FBD8.unk4A8.z = D_802902D8.unk58.z - sp38.z;
            } else {
                D_8028FBD8.unk4A8.x = D_8028FBD8.unk4A8.y = D_8028FBD8.unk4A8.z = 0.0f;
            }
        } else {
            D_802902D8.unk58.x += sp28.x;
            D_802902D8.unk58.y += sp28.y;
            D_802902D8.unk58.z += sp28.z;
            D_8028FBD8.unk4A8 = sp28;
        }
        if (VEC_LEN_XZ(&sp28) != 0.0f) {
            D_802902D8.unk70 = D_8028FBCC;
        }
        if (D_802902D8.unkD4->unk04 != 0x23 && sp20 != 0.0f) {
            func_80139ACC(&D_802902D8, sp1C, sp20);
        }
    } else if (D_802902D8.unkD4->unk04 == 3 || D_802902D8.unkD4->unk04 == 0xE) {
        sp28.y = 0.0f;
        sp28.x = D_802902D8.unkD0->unk04 / 0.5 * D_8029F978.unkD0->unk04 * 10.0 / D_8029F978.unkD0->unk00 *
                 (sinf(D_8028F8E0.unk78[1]) * D_801FAA90[D_80202218].stickY / 120.0f - sinf(D_8028F8E0.unk78[1] + 1.570796327) * D_801FAA90[D_80202218].stickX / 120.0f);
        sp28.z = D_802902D8.unkD0->unk04 / 0.5 * D_8029F978.unkD0->unk04 * 10.0 / D_8029F978.unkD0->unk00 *
                 (cosf(D_8028F8E0.unk78[1]) * D_801FAA90[D_80202218].stickY / 120.0f - cosf(D_8028F8E0.unk78[1] + 1.570796327) * D_801FAA90[D_80202218].stickX / 120.0f);
        sp28.x *= 0.32;
        sp28.z *= 0.32;
        sp20 = VEC_LEN_XZ(&D_8029F978.unk58);
        if (sp20 <= 2.0f) {
            sp28.x *= 1.25;
            sp28.z *= 1.25;
        }
        if (D_8029F978.unkD8->unk000[0] != NULL) {
            if (D_801ED74C[D_8029F978.unkD8->unk000[0]->unk74].unk00 > 1.0f) {
                sp28.x /= D_801ED74C[D_8029F978.unkD8->unk000[0]->unk74].unk00 / 2.0f;
                sp28.z /= D_801ED74C[D_8029F978.unkD8->unk000[0]->unk74].unk00 / 2.0f;
                sp1C = D_8029F978.unkD0->unk0C * D_801ED74C[D_8029F978.unkD8->unk000[0]->unk74].unk00 / 3.0f;
            } else {
                sp1C = D_8029F978.unkD0->unk0C * D_801ED74C[D_8029F978.unkD8->unk000[0]->unk74].unk00;
            }
        } else {
            sp1C = D_8029F978.unkD0->unk0C;
        }
        if (D_802902D8.unkD4->unk04 == 3 && D_8029F978.unkD8->unk000[0] != NULL) {
            sp18 = VEC_LEN_XZ(&sp28);
            if (sp18 != 0.0f) {
                func_801B33A0(&D_8029F978, &sp48, &sp4C);
                if (sp48 != NULL && (sp48->unk00.y > 0.3 || D_801ED74C[sp48->unk74].unk10 < 1.0f)) {
                    D_8029F978.unk84.y = D_802902D8.unk84.y;
                    sp38 = D_8029F978.unk58;
                    if (D_801ED74C[sp48->unk74].unk10 == 1.0f) {
                        func_801628F4(&D_8029F978, &sp48->unk00,
                                      ((sp28.x * sp48->unk00.x + sp28.z * sp48->unk00.z) / (sp18 * 3.0f) + 1.0f) * sp18,
                                      D_8029F978.unkD0->unk0C * 10.0f, D_802902D8.unk84.y, 0);
                    } else {
                        func_801628F4(&D_8029F978, &sp48->unk00,
                                      ((sp28.x * sp48->unk00.x + sp28.z * sp48->unk00.z) / (sp18 * 2.0f) + 1.0f) * sp18,
                                      D_8029F978.unkD0->unk0C * 10.0f, D_802902D8.unk84.y, 0);
                        func_80148D0C(&D_8029F978.unk58, &sp48->unk00, -D_801ED680);
                    }
                    D_8028FBD8.unk4A8.x = D_8029F978.unk58.x - sp38.x;
                    D_8028FBD8.unk4A8.y = D_8029F978.unk58.y - sp38.y;
                    D_8028FBD8.unk4A8.z = D_8029F978.unk58.z - sp38.z;
                } else {
                    D_8029F978.unk58.x += sp28.x;
                    D_8029F978.unk58.y += sp28.y;
                    D_8029F978.unk58.z += sp28.z;
                    D_8028FBD8.unk4A8 = sp28;
                }
            } else {
                D_8028FBD8.unk4A8.x = D_8028FBD8.unk4A8.y = D_8028FBD8.unk4A8.z = 0.0f;
            }
        } else {
            D_8029F978.unk58.x += sp28.x;
            D_8029F978.unk58.y += sp28.y;
            D_8029F978.unk58.z += sp28.z;
            D_8028FBD8.unk4A8 = sp28;
        }
        if (VEC_LEN_XZ(&sp28) != 0.0f) {
            D_802902D8.unk70 = D_8028FBCC;
        }
        if (sp20 != 0.0f) {
            func_80139ACC(&D_8029F978, sp1C, sp20);
        }
    } else if (D_802902D8.unkD4->unk04 == 0x14) {
        sp28.y = 0.0f;
        sp28.x = D_802902D8.unkD0->unk04 / 0.5 * D_8029F978.unkD0->unk04 * 10.0 / D_8029F978.unkD0->unk00 *
                 (sinf(D_8028F8E0.unk78[1]) * D_801FAA90[D_80202218].stickY / 180.0f - sinf(D_8028F8E0.unk78[1] + 1.570796327) * D_801FAA90[D_80202218].stickX / 180.0f);
        sp28.z = D_802902D8.unkD0->unk04 / 0.5 * D_8029F978.unkD0->unk04 * 10.0 / D_8029F978.unkD0->unk00 *
                 (cosf(D_8028F8E0.unk78[1]) * D_801FAA90[D_80202218].stickY / 180.0f - cosf(D_8028F8E0.unk78[1] + 1.570796327) * D_801FAA90[D_80202218].stickX / 180.0f);
        sp28.x *= 0.32;
        sp28.z *= 0.32;
        func_801492D4(&sp28);
        sp20 = VEC_LEN_XZ(&D_8029F978.unk58);
        if (D_801EAA44[D_801EAB24].unk11 == 0) {
            D_8029F978.unk58.x -= sp28.x;
            D_8029F978.unk58.y -= sp28.y;
            D_8029F978.unk58.z -= sp28.z;
        } else {
            D_8029F978.unk58.x += sp28.x;
            D_8029F978.unk58.y += sp28.y;
            D_8029F978.unk58.z += sp28.z;
        }
        if (sp20 != 0.0f) {
            func_80139ACC(&D_8029F978, D_8029F978.unkD0->unk08, sp20);
        }
        if (sp20 <= D_8029F978.unkD0->unk0C) {
            sp54 = VEC_LEN_XZ(&D_8029F978.unk58);
            if (sp54 > D_8029F978.unkD0->unk0C) {
                VEC_SCALE_XZ(&D_8029F978.unk58, D_8029F978.unkD0->unk0C / sp54);
            }
        }
    } else {
        if (!(D_802902D8.unk28 & 0x1000000)) {
            func_80139ACC(&D_802902D8, D_802902D8.unkD0->unk0C, 10000.0f);
            D_8028FBD8.unk4A8.x = D_8028FBD8.unk4A8.y = D_8028FBD8.unk4A8.z = 0.0f;
        }
    }
}

/* Whether any of three of the port's buttons is down (func_801399EC: was
 * pressed this frame). The explicit `else` is the ROM's: the `return 1` is
 * followed by a second jump to the epilogue (0x801399C4), the one an if/else
 * emits to step over its else part.
 * The parameter is a u8: it is copied to a byte slot of the function's own,
 * 0x0($fp), and read back with lbu. */
s32 func_8013990C(u8 pad) {
    if (D_801FAA90[pad].unk01A[0] || D_801FAA90[pad].unk01A[1] || D_801FAA90[pad].unk01A[3]) {
        return 1;
    } else {
        return 0;
    }
}

s32 func_801399EC(u8 pad) {
    if (D_801FAA90[pad].unk036[0] || D_801FAA90[pad].unk036[1] || D_801FAA90[pad].unk036[3]) {
        return 1;
    } else {
        return 0;
    }
}

/* Caps an actor's horizontal speed: above arg1 the x and z velocity are
 * scaled back to arg1 if arg2 <= arg1, and eased by 0.9 a call otherwise
 * (in double: the constant has no suffix).
 * The velocity is reached through its address at every access, which is
 * what requires the two macros; see the note at VEC_LEN_XZ. */
void func_80139ACC(Actor *a, f32 arg1, f32 arg2) {
    f32 len;

    len = VEC_LEN_XZ(&a->unk58);
    if (len > arg1) {
        if (arg2 <= arg1) {
            VEC_SCALE_XZ(&a->unk58, arg1 / len);
        } else {
            VEC_SCALE_XZ(&a->unk58, 0.9);
        }
    }
}
