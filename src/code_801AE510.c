/*
 * code_801AE510 -- vram 0x801AE510-0x801B4010, 29 functions, 23296 bytes.
 *
 * Object 10 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 46, ROM 0xC570..0xCAC0
 * (vram 0x8010B570..0x8010BAC0).  notes/TU_MAP.md's stamp oracle says a
 * file's literals begin at its "$Revision:" pair + 0x24, and
 * 0x8010B594 is referenced by func_801AE510 -- the first
 * rodata-referencing function of this text range.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.
 *
 * LOWER SEAM 0x801AE510.  FILL -- 00000800 00000700 at 0x801AE508.
 *
 * UPPER SEAM 0x801B4010.  FLUSH, AND THE ONE BET IN THIS CARVE. See the note below.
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
 * RODATA IS NOW OWNED.  Run 46 is declared as a ".rodata, code_801AE510"
 * subsegment in glover.yaml, so this object emits its own pool: a function
 * here writes its floating constants as ORDINARY C LITERALS and fixup_asm
 * appends them to the function's pool in first-use order with no alignment,
 * exactly as the period assembler did.  Never as an extern and never as a
 * const global -- that makes the constant a MEM instead of a CONST_DOUBLE and
 * moves it to a different callee-saved FP register.  func_801B1498's jump
 * table, jtbl_8010B880, is likewise inside the run and now nameable.
 *
 * (The functions decompiled before the carve used to name their pooled f32s
 * as externs -- D_8010B8AC/B0/B4, D_8010BAA8, the 0.7 double at 0x8010BAAC --
 * each at the cost of a standalone pragma.  They are literals now.)
 *
 * The pre-carve note in this header said a pooled double "cannot be referenced
 * at all: every one of them sits at an address 4 mod 8 ... 113 distinct pooled
 * doubles and NOT ONE has a label at its own address".  The 113 is right and
 * the conclusion was right; the diagnosis was half wrong.  57 of the 113 are
 * 8-aligned, typed correctly by spimdisasm, and do carry a label at their own
 * address; the 56 that are 4 mod 8 are the unnameable ones, because from the
 * ROM's %lo(X+4) / %lo(X+8) pair spimdisasm types the 8-aligned word at X as
 * an f64 and swallows the real double's high word.  16 of the still-pragma'd
 * functions in the two objects load one.  See src/code_801A8E30.c's header and
 * notes/MAIN1F_CARVE.md for the mechanism and the traps.
 */
/*
 * THE ONE BET IN THIS CARVE -- 0x801B4010 vs 0x801B4030.
 *
 * Run 46's last referencing function is func_801B3EF4 and run 47's first is
 * func_801B4078, which is 8 mod 16 and so cannot be an object start.  The
 * 16-byte-aligned function starts in the window are exactly two,
 * func_801B4010 and func_801B4030, and there is no fill at either: both are
 * flush.  check_boundaries.py reports SLOT for 0x801B4010.
 *
 * 0x801B4010 is chosen on the structure of the two functions.  They are the
 * init and the insert of one doubly-linked registry: func_801B4010 zeroes the
 * count at D_8029928C and points both D_80299250 and D_80299254 at the
 * sentinel, func_801B4030 increments that count and links a node in.  The
 * same init/insert pair opens object 1 of this very carve -- func_8018A9D0
 * (init of D_8029924C, setting D_80299244 and D_80299248) followed
 * immediately by func_8018A9F8 (insert) -- at the head of the object, and
 * that object's head is record-proved by "@streamb".  Below the window,
 * func_801B3EF4 is called only from 0x801AECB4, 0x801AED4C, 0x801AFB30 and
 * 0x801AFB68, every one of them inside code_801AE510, so the cut cannot go
 * any lower.
 *
 * WHAT WAS TRIED AND DID NOT SETTLE IT.  D_8029928C is referenced by both
 * candidates and by func_8011CD50 outside; D_80299250 by func_801B4030 and
 * three functions higher in code_801B4010, but also by func_801AC2F4 and
 * func_801ACDFC in code_801A8E30 and by two functions outside main1f.  Those
 * are .bss globals, so crossing an object seam proves nothing about it --
 * unlike a rodata literal.  The member-vs-scalar codegen oracle that settled
 * code_8014A5C0 cannot speak here either: func_801B4030 reaches D_80299250
 * both as -0x3C($v1) off a D_8029928C base and as a bare %lo, and for a
 * member at offset 0 those two spellings assemble to identical bytes.
 * func_801B4010's five callers are all in the `main` subsegment, so it is
 * non-static either way.
 *
 * WHY THE BET IS CHEAP.  Neither func_801B4010 nor func_801B4030 references
 * any rodata, so whichever way it falls the rodata ownership of both objects
 * is unchanged and no other function's spelling is affected.  The cost of
 * being wrong is one 0x20-byte function sitting in the wrong file.  If a
 * contradiction ever shows up in code_801AE510 or code_801B4010, come here
 * first.
 */

#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

struct ActCol;

/* 0x8029F46C..0x8029F487 is ONE object, and that is a codegen result rather
 * than an inference from adjacency.  func_801B1344 stores into +0x1A, +0x00,
 * +0x04 (a 12-byte copy) and +0x12 in that order, with the 12-byte copy sitting
 * BETWEEN the two scalar stores and the s16 store.  Declared as four separate
 * globals, sched1 pulls all three scalar stores past the copy to the end of the
 * block and every one of six source orderings comes out the same way -- gcc
 * 2.7's output_dependence tests aliasing, so stores to distinct SYMBOL_REFs are
 * free to reorder.  Declared as members of one object they stay put. */

/* 0x80290300..0x802903B3 is one object, and the proof is a pair of opposite
 * signs rather than adjacency.  func_801AAC30 in code_801A8E30.c reaches
 * 0x8029030C and 0x80290330 as +0xC and +0x30 off a register holding
 * 0x80290300; func_801B13CC here reaches the same two addresses as -0xA4 and
 * -0x80 off a register holding 0x802903B0.  Only one object spans both. */
typedef struct Blk {
    /* 0x000 */ u32 flags;
    /* 0x004 */ u8 unk004[8];
    /* 0x00C */ u8 unk00C[0x24];
    /* 0x030 */ u8 unk030[0x18];
    /* 0x048 */ f32 unk048;
    /* 0x04C */ u8 unk04C[4];
    /* 0x050 */ f32 unk050;
    /* 0x054 */ f32 unk054;
    /* 0x058 */ u8 unk058[0x4C];
    /* 0x0A4 */ ActShad *unk0A4;
    /* 0x0A8 */ u8 unk0A8[4];
    /* 0x0AC */ struct Mode *unk0AC;
    /* 0x0B0 */ u8 *unk0B0;
} Blk;

/* (The first of the two was `Hud D_8028FAC8`, now members unk100/unk108 of
 * the camera object, include/structs.h.  The second was `Timers D_8029F5C4`,
 * now members unk15C/unk160 of D_8029F468.)
 * Both of these are objects rather than bare scalars, and func_801B13CC
 * settles it by instruction count: it reads and writes each one, and the ROM
 * materialises the address into a register (`la` then 0($r)), which
 * MATCHING_GUIDE.md's table says a bare scalar never does -- a bare scalar
 * emits lui/lw for the read and lui/sw for the write every time.  For the
 * timer the difference is not even cosmetic: with the address in a
 * register the `D_8029F468.unk160 = 0` store is ONE instruction, so reorg can
 * annul it into the ROM's `bgtzl` delay slot; as a bare scalar it is two, the
 * slot cannot be filled, and the function comes out a word long. */


typedef struct Grid {
    /* 0x00 */ u8 unk00[0x1C];
    /* 0x1C */ u8 *cells;
    /* 0x20 */ u16 *unk20;
} Grid;


/* The surface an actor stands on, as src/code_80133E60.c has it: a material
 * byte at +0x74 indexing D_801ED74C. */
typedef struct ObjPlane {
    /* 0x00 */ Vec3f n;             /* the plane's normal (src/code_80179810.c): func_801B33A0
                                     * compares .y, lwc1 0x4 at 0x801B33D0 */
    /* 0x0C */ u8 pad0C[0x68];
    /* 0x74 */ u8 unk74;
} Plane;

/* unk000 and unk178 as src/code_80133E60.c and src/code_8015C350.c name them
 * (the touched surfaces, and the platform ridden). */
typedef struct ActCol {
    /* 0x000 */ Plane *unk000[4];
    /* 0x010 */ u8 unk010[0x44];
    /* 0x054 */ u8 unk054[4];       /* one per plane of unk000: func_801B2B58 indexes it,
                                     * lbu 0x54 at 0x801B2C44 */
    /* 0x058 */ Hit unk058[8];      /* the eight spheres. [0] is the ball's own (its radii at
                                     * +0x70 and +0x74); func_801AE510 sets [1]..[3] up, the
                                     * hands' (+0x7C..0x98, +0xA0..0xBC, +0xC4..0xE0), and
                                     * func_801AEE04 indexes them [i + 1] */
    /* 0x178 */ Plat *unk178[4];    /* four, as src/code_80165340.c and src/code_80179810.c
                                     * have them: func_801B2B58 reads [0], [1] and [2]
                                     * (lw 0x178, 0x17C, 0x180 at 0x801B2C5C, 0x801B2CA4,
                                     * 0x801B2C50) */
    /* 0x188 */ u8 unk188;
    /* 0x189 */ u8 unk189[2];
    /* 0x18B */ u8 unk18B;
} Spawn;

/* Plat.unk2C, "Plat_Spin"; +0x3C is its angle, as src/code_8011C7F0.c has it. */
typedef struct PlatSpin {
    /* 0x00 */ u8 pad00[0x3C];
    /* 0x3C */ f32 unk3C;
} PlatSpin;

/* One row of the surface-material table at 0x801ED74C, stride 0x1C, as
 * src/code_80133E60.c declares it (only unk00 is read here). */

/* D_801ED938 is an array of fixed 0x50-byte records; only the f32 at offset 0
 * is read here (the per-mode threshold distance).  The stride is a recovery:
 * func_801B3EF4 forms the element address as mode*0x50 via the
 * sll2/addu/sll4 chain cc1 strength-reduces *80 into, which an array of
 * 0x50-byte structs reproduces exactly. */
typedef struct Rank {
    /* 0x00 */ f32 unk00;
    /* 0x04 */ u8 unk04[0x4C];
} Rank;

typedef struct Mode {
    /* 0x00 */ u8 unk00[4];
    /* 0x04 */ s16 unk04;
} Mode;

extern Blk D_80290300;
extern Grid *D_8029F440[];
extern Quat D_8029FA14;
/* The spawn cursor at 0x8029FA50 is Actor.unk0D8, NOT a bare `Spawn *` global,
 * and func_801B3EF4 is what proves it (the member-vs-scalar oracle this file
 * uses throughout).  0x8029FA50 == &D_8029F978 + 0xD8, one word past unk0D0
 * (= D_8029FA48).  As a bare scalar pointer its load is a fixed scalar, which
 * gcc 2.7 exempts from the varying-struct stores through it, so cse hoists one
 * load and reuses it -- 35/71.  As Actor.unk0D8 the load carries
 * MEM_IN_STRUCT_P, the f32 stores through the cursor conflict with it, and the
 * pointer is reloaded before every dereference exactly as the ROM does -- 71/71.
 * func_801AEB0C's single use does not discriminate, so nothing contradicts it. */
extern Src *D_80297900;
/* FREE-STANDING EXCEPTION (notes/reconcile/EXCEPTIONS.md). 0x8029F487 is
 * D_8029F468.unk1F, and every other function of this file reads it as that
 * member (it was `Party.mode` here). func_801B3BB8 does not match with the
 * member, measured twice, the second time with every access in the file
 * going through D_8029F468: the ROM reads and writes the byte there with
 * four separate absolute accesses (lui/lb %lo three times, lui $at/sb once),
 * which is what a scalar global gives; as a member cc1 forms the address
 * once (`la $v0,D_8029F468+31`) and uses 0($v0) for the last load and the
 * store. Same length, 52 of 60 words equal in place: the load takes a word
 * more, the store a word fewer, and the words between sit one later. Four
 * spellings measured (notes/reconcile/EXCEPTIONS.md has the table):
 * `D_8029F468.unk1F` 52/60; `(&D_8029F468)->unk1F` 52/60, the same bytes;
 * the byte read into a local once and written back 33/60; a pointer local
 * to the member 12/60. So in that one function the
 * original did not reach the byte as a member of this object as declared
 * here; what it did instead (a second symbol, an accessor, a copy) the ROM
 * does not say. */
extern s8 D_8029F487;
extern s32 D_8029F5CC;
extern Rank D_801ED938[];
/* The save slots, 0x1C bytes each, as src/code_8011C7F0.c has them; this
 * file reads the byte at +0x11 of the one in use. */
extern s32 D_8029F460;
extern s32 D_8029FA60;

/* THIS OBJECT'S INITIALISED GLOBALS: its .data, vram [0x801F1A90,
 * 0x801F1AF8), DEFINED here in the ROM's order (glover.yaml;
 * notes/DATA_HIGH_EXTENTS.md has the extent's evidence, notes/STITCH_FREE.md
 * the rules). The order of these lines is the layout; the two bytes at
 * 0x801F1AA6 are cc1's `.align 2` ahead of an array.
 *
 * The ball's squash and the value it moves a quarter of the way to
 * (func_801AEE04); src/code_80133E60.c sets the second for the look-around
 * view. include/variables.h declares D_801F1A94 and D_801F1A98. */
f32 D_801F1A90 = 0.003f;
f32 D_801F1A94 = 0.003f;
/* Per ball kind (D_8029F468.unk1F); src/code_80165340.c copies an element
 * into two power-up timers. Six: the next symbol is twelve bytes on. */
s16 D_801F1A98[6] = { 7, 9, -1, 12, -1, -1 };
/* func_801AEE04 sets it to 8 or -1. */
s16 D_801F1AA4 = -1;
/* Two more per-kind tables, read by func_801AEE04 (added into the rolling
 * sound's unk10 from the first, a volume factor out of 256 from the second). Eight
 * each by their extent; the last element of each is zero and whether it is
 * an element or the two bytes of alignment ahead of the next array the ROM
 * cannot say. */
s16 D_801F1AA8[8] = { 60, -30, 70, 90, 28, 30, 28, 0 };
s16 D_801F1AB8[8] = { 0x14C, 0x1400, 0x14C, 0x100, 0, 0x100, 0, 0 };
/* The ball's tuning, all read by func_801AEE04: the growth per frame (0.05,
 * or 0.2 when func_801AEE04 sets it), the shrink divisor, the frames a
 * change of look runs, the period of the circling particle's spin. */
f32 D_801F1AC8 = 0.05f;
f32 D_801F1ACC = 1.0f;
f32 D_801F1AD0 = 20.0f;
f32 D_801F1AD4 = 2.0f;
/* The periods of the three colour channels of the circling particle. An
 * array of three and not three scalars: with three scalars the loads for
 * the first func_80149724 are scheduled above the four `sh` stores through
 * the particle and the last store lands in the call's delay slot; as
 * elements of one array they stay behind the stores, as in the ROM
 * (0x801AF4B8..0x801AF4E4).
 * RULING NEEDED: in form this is the contract's "declaring a scalar as an
 * array", the same question as D_8028FBB0[2] in include/variables.h.  What
 * the ROM shows is that the three loads are scheduled as an aggregate's
 * members are (as three scalars the function is 2032 of 2038 by LCS, the
 * same length).  What it does not show is the aggregate's extent: that it
 * is these three floats is read from their use, one per colour channel.
 * LARGER STRUCT? Checked 2026-12-09 (notes/BLANKET_REVISIT.md): the ROM
 * cannot show one. As a Vec3f the function is byte-exact, and so is the
 * whole run D_801F1AC8..D_801F1AE4 (the ball's other tuning words, all read
 * only by this function) declared as ONE struct with these three as a member
 * -- linked, `make verify` identical. As three scalars it is not. So an
 * aggregate is required and its extent is free between the three and the
 * whole run; the data shows no record (the run is scalars and the two s16
 * tables D_801F1AA8/D_801F1AB8, each with its own symbol in every
 * reference), and the values (2.1, 4.1, 6.1) are one set, used by index. */
f32 D_801F1AD8[3] = { 2.1f, 4.1f, 6.1f };
s32 D_801F1AE4 = 3;
/* The factor func_801B182C eases (the first) toward the second. */
f32 D_801F1AE8 = 0.3f;
f32 D_801F1AEC = 0.3f;
/* How far the ball is held above (or sunk below) the hand: D_801F1AF0 is
 * the full hold height, lower with the power-up D_80290188[9]; each frame
 * the hold moves at most D_801F1AF4 either way. */
f32 D_801F1AF0 = 16.5f;
f32 D_801F1AF4 = 6.0f;

s32 func_801B1B4C(Vec3f *arg0, Vec3f *arg1);
f32 sinf(f32 x);
f32 cosf(f32 x);
void func_8018C700(s16 arg0, s32 arg1);
void func_801B7764(Vec3f *arg0, s32 arg1, s32 arg2);
void func_801B362C(Actor *a, struct ActSkel *model, s32 n, f32 speed);
void func_8018D39C(s32 arg0);
void func_801B2B58(Actor *a, f32 b, f32 c);
void func_801B3408(void);
void func_801B0DDC(void);
void func_801B3EF4(f32 arg0, f32 arg1, f32 arg2);
int sprintf(char *dst, const char *fmt, ...);
s32 func_80139CA0(char *name);
void func_801489F0(Quat *dst, Quat *src);

#define ABS(x) ((x) > 0.0f ? (x) : -(x))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

/* THE HEAD OF THIS OBJECT'S OWN .rodata RUN (rcsid run 46, ROM
 * 0xC570..0xCAC0): the unreferenced 0x24-byte "$Revision:" pair every source
 * file in this ROM emits, written as the two `#ident` lines it came from. cc1
 * puts them at the head of .rdata, unlabelled and unaligned
 * (src/code_80133E60.c has the measurement, notes/STITCH_FREE.md the recipe);
 * they have to stay ahead of everything in this file that emits rodata, and
 * the first unit that does must be C: asm_processor splices a pragma's .s in
 * AHEAD of what cc1 wrote, so with func_801AE510 still a pragma the pair
 * landed behind its strings and the object came out 8 bytes long (tried).
 * Everything below is in ascending rodata order -- within an owned block the
 * order of the units in this .c IS the order of the bytes. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* Sets the ball up for a level: its kind from the save slot's difficulty
 * byte, the four trail actors unlinked and given their starting
 * orientations (each an axis and an angle, normalised and turned into a
 * quaternion), the seven ball textures bound, then the ball's actor itself
 * -- behaviour, radius 180 * D_801EEC40, the three extra collision spheres
 * with the positions the hands' actors start from, shadow size 0.85 of the
 * radius -- and the ball state cleared. From level 0x2E on the ball has no
 * flags.
 * The first five member stores are in the one order of the 120 that gives
 * the ROM's registers (unkD8 in $v1 and the flag word in $a1): cse and the
 * scheduler leave the stores to distinct members free to move, so the ROM's
 * order (unk70, unk34.x, unk20, unk28) is not the source's; unk20 comes
 * second, unk34.x and unk28 after it in either order (measured over all the
 * permutations). The spheres' paired radii are chained assignments (the
 * +0x1C store first). */
void func_801AE510(void) {
    char name[0x20];
    Quat q;
    s32 i;

    if (D_801EAA44[D_801EAB24].unk11 == 0) {
        D_8029F468.unk163 = 4;
    } else if (D_801EAA44[D_801EAB24].unk11 == 1) {
        D_8029F468.unk163 = 3;
    } else {
        D_8029F468.unk163 = 2;
    }
    for (i = 0; i < 4; i++) {
        func_8015CB44(&D_8029F5D8[i]);
    }
    D_8029F468.unk161 = 0;
    D_8029F5D8[0].unkAC.xyz.x = 0.201828f;
    D_8029F5D8[0].unkAC.xyz.y = -0.235466f;
    D_8029F5D8[0].unkAC.xyz.z = -0.235466f;
    D_8029F5D8[0].unkAC.w = 0.921074f;
    D_8029F5D8[1].unkAC.xyz.x = -0.409999f;
    D_8029F5D8[1].unkAC.xyz.y = 0.0585713f;
    D_8029F5D8[1].unkAC.xyz.z = -0.585713f;
    D_8029F5D8[1].unkAC.w = 0.696714f;
    D_8029F5D8[2].unkAC.xyz.x = 0.412968f;
    D_8029F5D8[2].unkAC.xyz.y = 0.132924f;
    D_8029F5D8[2].unkAC.xyz.z = 0.825935f;
    D_8029F5D8[2].unkAC.w = 0.360027f;
    D_8029F5D8[3].unkAC.xyz.x = -0.308204f;
    D_8029F5D8[3].unkAC.xyz.y = 0.0f;
    D_8029F5D8[3].unkAC.xyz.z = 0.308204f;
    D_8029F5D8[3].unkAC.w = 0.900012f;
    for (i = 0; i < 4; i++) {
        func_801489F0(&q, &D_8029F5D8[i].unkAC);
        func_80149568(&q.xyz);
        func_80148C3C(&D_8029F5D8[i].unkAC, &q);
    }
    sprintf(name, "newball2.bmp");
    func_8014FCF8((void **)&D_8029F440[0], func_80139CA0(name), 1);
    sprintf(name, "bowling.bmp");
    func_8014FCF8((void **)&D_8029F440[1], func_80139CA0(name), 1);
    sprintf(name, "power.bmp");
    func_8014FCF8((void **)&D_8029F440[2], func_80139CA0(name), 1);
    sprintf(name, "beach.bmp");
    func_8014FCF8((void **)&D_8029F440[4], func_80139CA0(name), 1);
    sprintf(name, "bearing.bmp");
    func_8014FCF8((void **)&D_8029F440[3], func_80139CA0(name), 1);
    sprintf(name, "snow2.bmp");
    func_8014FCF8((void **)&D_8029F440[5], func_80139CA0(name), 1);
    sprintf(name, "cball.bmp");
    func_8014FCF8((void **)&D_8029F440[6], func_80139CA0(name), 1);
    D_8029F978.unkD0 = D_801ED8F0;
    D_8029F978.unk70 = D_8029F978.unkD0->unk18;
    D_8029F978.unk20 = 2;
    D_8029F978.unk28 = 0x60493D;
    D_8029F978.unk34.x = 10.0f;
    D_8029F978.unkD8->unk058[0].unk18 = D_8029F978.unkD8->unk058[0].unk1C = D_801EEC40 * 9.0 / 0.05;
    D_8029F978.unkD8->unk058[1].unk18 = D_8029F978.unkD8->unk058[1].unk1C = 4.0f;
    D_8029F978.unkD8->unk058[1].unk00.y = 7.5f;
    D_8029F978.unkD8->unk058[1].unk1C = 5.6f;
    D_80297940[0].unk58 = D_8029F978.unkD8->unk058[1].unk00;
    D_8029F978.unkD8->unk058[2].unk18 = D_8029F978.unkD8->unk058[2].unk1C = 4.0f;
    D_8029F978.unkD8->unk058[2].unk00.x = 4.0f;
    D_8029F978.unkD8->unk058[2].unk00.y = -2.0f;
    D_8029F978.unkD8->unk058[2].unk00.z = 3.0f;
    D_8029F978.unkD8->unk058[2].unk1C = 5.7f;
    D_80297940[1].unk58 = D_8029F978.unkD8->unk058[2].unk00;
    D_8029F978.unkD8->unk058[3].unk18 = D_8029F978.unkD8->unk058[3].unk1C = 4.0f;
    D_8029F978.unkD8->unk058[3].unk00.x = -2.0f;
    D_8029F978.unkD8->unk058[3].unk00.y = 0.0f;
    D_8029F978.unkD8->unk058[3].unk00.z = -5.5f;
    D_8029F978.unkD8->unk058[3].unk1C = 6.5f;
    D_80297940[2].unk58 = D_8029F978.unkD8->unk058[3].unk00;
    D_8029F978.unkD8->unk18B = 1;
    D_8029F978.unkCC->unk08 = D_8029F978.unkD8->unk058[0].unk18 * 0.85;
    D_8029F978.unkCC->unk00 = -1.0f;
    D_8029F978.unk22 = 1;
    D_8029F468.unk1E = 0;
    D_8029F468.unk04 = 0;
    D_8029F468.unk15C = 0.0f;
    D_8029F468.unk104 = 0;
    D_8029F468.unk160 = 0;
    func_8015C924(&D_8029F978);
    D_8029F978.unk26 = 100;
    D_8029F978.unk58.x = D_8029F978.unk58.y = D_8029F978.unk58.z = 0.0f;
    if (D_801E7530[0].unk01 >= 0x2E) {
        D_8029F978.unk28 = 0;
    }
    D_8029F978.unk2C = NULL;
}

void func_801AEB0C(void *arg0) {
    s32 i;

    for (i = 0; i < 3; i++) {
        func_8015C840(&D_80297940[i]);
    }
    D_8029F468.unk104 = arg0;
    D_8029F468.unk108 = 0.0f;
    D_8029F978.unkD8->unk18B = 4;
    *D_8029F438 = D_80297900->unk1C;
    *D_8029F96C = D_80297900->unk20;
    *D_8029F45C = D_80297900->unk1C;
    *D_8029FA5C = D_80297900->unk20;
    *D_8029F968 = D_80297900->unk1C;
    *D_8029F5D0 = D_80297900->unk20;
}

/* The timer test and the distance test are one `&&`: when the distance test
 * fails the ROM falls into the mode block (bc1f to 0x801AECC4), and that block
 * tests the timer again (0x801AED1C), which an if/else on the timer would make
 * dead. */
void func_801AEC14(void) {
    if (D_8029F468.unk162 == 0) {
        if (D_8029F468.unk15C != 0.0f
            && D_8029F978.unkD8->unk058[0].unk18 > D_801ED938[D_8029F468.unk1F].unk00 + 0.7) {
            func_801B3EF4(1.0f, 3.0f, 1.5f);
        } else if (D_8029F468.unk1F != 1 && D_8029F468.unk1F != 3) {
            if (D_8029F468.unk161 == D_8029F468.unk163 || D_8029F468.unk1F == 6) {
                func_801B0DDC();
            } else {
                if (D_8029F468.unk15C != 0.0f) {
                    func_801B3EF4(1.0f, 3.0f, 1.5f);
                }
                func_80178134(0x8B, &D_8029F978.unk34, 100, 128);
                func_8015C840(&D_8029F5D8[D_8029F468.unk161++]);
                D_8029F468.unk162 = 60;
                if (func_8015C4C8() != 0) {
                    func_80167604(9);
                }
                func_801785E0(&D_8029F468.unk124[1], 0x5B, 100, &D_8029F978.unk34, 0xA0);
            }
        }
    }
}

void func_8017479C(void);
f32 sqrtf(f32 x);
void func_801B10B8(Actor *a, Vec3f *dir, f32 speed, f32 max);
extern u32 D_80297BEC;          /* u32, as src/code_801BB710.c has it */

#define CLAMP(x, lo, hi) MIN(MAX(lo, x), hi)
/* A vector copied through two addresses, as the header's vector macros take
 * theirs (src/code_8019A990.c and src/code_8012ACC0.c have the same macro).
 * Required at 0x801B0108: see func_801AEE04. */
#define VCOPY(d, s) { *(d) = *(s); }

/* The ball's frame, in the order it runs:
 *  - the squash D_801F1A90 moves a quarter of the way to D_801F1A94;
 *  - while a trail actor has just been shed (unk162 frames left) the ball
 *    throws a puff off the last one and is pushed back by it, with sparks on
 *    a behaviour that has them, and sound slot 1 follows the count;
 *  - the rolling sound (slot 0): its volume from the speed over gravity and
 *    its pitch from the ball's kind while the ball is on something, faded
 *    out by 30 a frame otherwise;
 *  - unk160 > 0 sheds a circling particle whose colour cycles; a negative
 *    one counts up to zero;
 *  - the change of look runs for D_801F1AD0 frames (func_801B39DC), unk11C
 *    counting them;
 *  - with D_801EFCFC set the ball is taken out of play and, without
 *    D_801EFCF8, parked at D_801EFCCC, which ends the frame;
 *  - on a surface of material 10 or 11, moving faster than 3 across it, the
 *    ball starts to grow (func_8018C700) or, once growing, its target radius
 *    rises by D_801F1AC8 a frame to 18 (40 in level 0x1C); while it is grown
 *    the look and the behaviour follow the radius, and it pops
 *    (func_801B3EF4) on flag 8 or a hard knock, and in level 0x1C outside
 *    z < -42 on a knock against a wall, where it is put back above the
 *    player;
 *  - its opacity, the timer that drops unk2C, the glow and sparks of kind 6;
 *  - while unk104 runs, the three spheres of the hands swell or shrink with
 *    unk108 and the hands' actors are carried on them; at its end the ball's
 *    textures are put back and the hands linked in;
 *  - the power-up it carries (unk020) circles it, or the player once the
 *    ball is gone, spins, shrinks over its last 30 frames and sparkles;
 *  - the ball's scale and shadow follow its radius;
 *  - from frame 0x32 of unk1A it is drawn to the player, its speed eased
 *    towards 0.6 by a tenth a frame at most;
 *  - bursting (unk1E == 2): the player is sent to state 0x2A, the ball
 *    scatters pieces every fourth frame of unk00, and func_8017479C ends it.
 *
 * What the ROM fixes that is not obvious:
 *  - THE VECTOR MACROS, at five places, each required. `&obj.member` is a sum
 *    under this cc1 (c-typeck.c builds base + offset for the address of a
 *    member), so `(&obj.vec)->y` is not folded back to `obj.vec.y`: the
 *    vector's address goes into a register and the component is an offset
 *    from it. That is what the ROM has, and include/structs.h has the
 *    macros and the other files that need them.
 *      . The speed clamp, VSCALE(&D_8029F978.unk58, MAX(0.9, lim / spd)),
 *        0x801B08FC..0x801B09D4. Per component the ROM divides afresh
 *        (div.s at 0x801B08FC, 0x801B0938, 0x801B0984), loads its own 0.9,
 *        loads the component by its own address (0x801B0954, 0x801B09A0) and
 *        stores it 0 / 4 / 8 off a register holding &unk58, which is built
 *        again for y and for z (la $v0 at 0x801B0960 and 0x801B09AC; for x
 *        it is the copy at 0x801B08F8 of the $s1 the `+=` above left). The
 *        macro gives all of it: the argument is expanded three times, the
 *        address is forced into a register once per statement, cse folds
 *        the load (it knows what the register holds) and cannot fold the
 *        store, which stands behind the join of the MAX's two arms. The
 *        members written out reach y and z by their own addresses (1999 of
 *        2038 instructions the ROM's); the scale held in a variable is one
 *        division (1982); a pointer local is one register for everything
 *        (1986); inline functions taking the vector, 1978.
 *      . VCOPY, VSCALE and the address handed to func_801499A0 in the hands'
 *        loop all take &unk058[i + 1].unk00: the address of an element is
 *        pointer arithmetic, where the front end multiplies the index and
 *        its constant term apart, so the ROM scales i there (0x801B00D4..DC,
 *        offsets 0x7C..0x84) while the radius, a member read directly,
 *        scales i + 1 (0x801B0094..A4, offsets 0x70 and 0x74). With the copy
 *        a plain assignment 2030 of 2038; with the scaling written on the
 *        members 2029.
 *      . VADD into the hand's position forms that address once and stores
 *        0 / 4 / 8 off it (0x801B01EC..0x801B0214); the members written out
 *        index each store separately (2042 instructions for 2038).
 *    VEC_LEN on either side of the clamp is a choice (the sums written out
 *    are byte-identical); it is the spelling src/code_8011C7F0.c uses for
 *    the same vector.
 *  - `lim` is a variable: the ROM loads the 0.6f once (0x801B08E8) and
 *    divides by it at three places behind joins, where cse cannot carry a
 *    constant. As a literal it is loaded three times and the pool has two
 *    more entries (2042 instructions).
 *  - the trail's index is a local of its own (`n`), not the loop counter:
 *    the ROM keeps n * 0xE4 in $s3 across four calls and the clamped index
 *    itself in a scratch register.
 *  - `unkD4->unk18.i = unkD4->unk1C = 0` is one chain: the pointer is loaded
 *    once (0x801AF770); as two statements it is reloaded behind the first
 *    store.
 *  - unk15C is `MAX(0.01, ...)` assigned straight to the member and passed
 *    on from it: one store, in the call's delay slot, of the argument
 *    register (sw $a2,0($a3) at 0x801AF9BC).
 *  - ActCol's eight spheres are one array at +0x58 (`unk058[i + 1]` above
 *    needs the index to count from the first).
 *  - func_80147000's argument at 0x801B0C08 is converted float to UNSIGNED
 *    (the 2^31 compare). It is a cast here; the parameter being unsigned
 *    would do the same.
 *  - the frame has 0x40 bytes between `w` and the saved registers that no
 *    instruction touches; the locals below give the ROM's frame (0xB0) as
 *    they are, so nothing is declared for them.
 *  - THE ASSEMBLER: the three `mul.d / j / nop / nop / mul.d` at 0x801B0924,
 *    0x801B0970 and 0x801B09BC are tools/fixup_asm.py's rule for a multiply
 *    behind a multiply hoisted out of a `j`'s slot (three of the ten sites
 *    in the ROM). */
void func_801AEE04(void) {
    Vec3f v;
    Vec3f w;
    Pcl *p;
    s32 i;
    s32 n;
    f32 f;

    if (D_801F1A90 != D_801F1A94) {
        D_801F1A90 += (D_801F1A94 - D_801F1A90) / 4.0f;
    }
    if (D_80297BEC & 0x10) {
        D_801F1AA4 = 8;
    } else {
        D_801F1AA4 = -1;
    }
    if (D_8029F468.unk162 != 0) {
        D_8029F468.unk162--;
        if (D_8029F468.unk00 == 0) {
            v.x = 0.0f;
            v.y = -1.0f;
            v.z = 0.0f;
            n = MAX(D_8029F468.unk161 - 1, 0);
            func_801499A0(&v, &v, &D_8029F5D8[n].unk9C);
            v.x *= 4.0f;
            v.y *= 4.0f;
            v.z *= 4.0f;
            v.x += (f32)(func_80147000(0x65) - 0x32) / 50.0;
            v.y += (f32)(func_80147000(0x65) - 0x32) / 50.0;
            v.z += (f32)(func_80147000(0x65) - 0x32) / 50.0;
            func_80148CC8(&w, &D_8029F5D8[n].unk34, &v, D_8029F978.unk30 / sqrtf(v.x * v.x + v.y * v.y + v.z * v.z));
            p = func_801B66D4(0x10, &w, &v, 0, 0);
            if (p != NULL) {
                p->unkE8.unk20 = p->unkE8.unk24.desc.unk06 = D_8029F468.unk162 * 3 + 0x3C;
                p->unkE8.unk24.desc.unk07 = 0;
            }
            func_80148D0C(&D_8029F978.unk58, &v, -0.05f);
            if (D_8029F978.unkD0->unk30 != 0.0f && D_802004E0 % 3 == 0 && func_80147000(10) < 7) {
                func_80149568(&v);
                func_801B10B8(&D_8029F978, &v, (f32)func_80147000(7) * 0.01 + 0.07, D_8029F978.unkD0->unk30);
            }
            D_8029F468.unk124[1].unk04 = D_8029F468.unk162 * 3;
            D_8029F468.unk124[1].unk10 = D_8029F468.unk162 + 0xA0;
        } else {
            D_8029F468.unk124[1].unk04 = D_8029F468.unk162 * 1.6 + 80.0;
            D_8029F468.unk124[1].unk10 = (D_8029F468.unk162 >> 1) + 0xC8;
        }
        func_80178760(&D_8029F468.unk124[1]);
    } else if (D_8029F468.unk124[1].handle != 0) {
        func_80178704(&D_8029F468.unk124[1]);
    }
    if (D_8029F978.unkD8->unk188 != 0 && D_8029F978.unkD8->unk054[0] != 0) {
        D_8029F468.unk124[0].unk04 = CLAMP((D_8029F978.unk74 - D_801ED680) * 5.0f, 0, 100);
        if (D_8029F468.unk124[0].unk04 > 0) {
            D_8029F468.unk124[0].unk04 = MIN(D_8029F468.unk124[0].unk04 * D_801F1AB8[D_8029F468.unk1F] / 256, 100);
        }
        D_8029F468.unk124[0].unk10 = CLAMP(D_801F1AA8[D_8029F468.unk1F] + D_8029F978.unk74 * 30.0f, 0, 254);
        if (D_8029F468.unk124[0].handle == 0) {
            func_801785E0(&D_8029F468.unk124[0], 0x67, D_8029F468.unk124[0].unk04, &D_8029F978.unk34, D_8029F468.unk124[0].unk10);
        } else {
            func_80178760(&D_8029F468.unk124[0]);
        }
    } else if (D_8029F468.unk124[0].handle != 0) {
        D_8029F468.unk124[0].unk04 -= 0x1E;
        if (D_8029F468.unk124[0].unk04 <= 0) {
            func_80178704(&D_8029F468.unk124[0]);
        } else {
            func_80178760(&D_8029F468.unk124[0]);
        }
    }
    if (D_8029F468.unk160 != 0) {
        if (D_8029F468.unk160 > 0) {
            v.x = 0.0f;
            v.y = func_80149724(5.0f, 0.0f, D_802004E0) * 5.0f;
            v.z = D_8029F978.unk30 + 4.0f;
            func_801490AC(&v, &v, D_802004E0 / D_801F1AD4);
            v.x += D_8029F978.unk34.x;
            v.y += D_8029F978.unk34.y;
            v.z += D_8029F978.unk34.z;
            w.x = 0.0f;
            w.y = 5.0f;
            w.z = 0.0f;
            p = func_801B66D4(0x15, &v, &w, 0, 0);
            if (p != NULL) {
                p->unkE8.unk24.unk10 = 0x14;
                p->unkE8.unk24.desc.unk0E = 0x14;
                p->unkE6 = 0x14;
                p->act.unk24 = 0x14;
                p->unkE8.unk1D = func_80149724(D_801F1AD8[0], D_802004E0, 0) * 26.0f + 230.0f;
                p->unkE8.unk1E = func_80149724(D_801F1AD8[1], D_802004E0, 0) * 26.0f + 230.0f;
                p->unkE8.unk1F = func_80149724(D_801F1AD8[2], D_802004E0, 0) * 26.0f + 230.0f;
                p->act.unk28 &= ~0x800000;
                p->act.unk70 = p->act.unkD0->unk18 = 0.8f;
                p->unkE8.unk24.desc.unk07 = 0;
                p->unkE8.unk21 |= 1;
            }
        }
        if (D_8029F468.unk160 < 0) {
            D_8029F468.unk160++;
        }
    }
    if (D_801E7530[0].unk01 == 0x1C) {
        D_801F1AC8 = 0.2f;
    } else {
        D_801F1AC8 = 0.05f;
    }
    if (D_8029F468.unk15C == 0.0f && D_8029F468.unk11C <= D_801F1AD0) {
        func_801B39DC(D_8029F468.unk1F, D_8029F468.unk120, D_8029F468.unk11C / D_801F1AD0);
    }
    D_8029F468.unk11C++;
    if (D_801EFCFC != 0) {
        D_8029F978.unk28 &= ~0x19;
        if (D_801EFCF8 == 0) {
            D_8029F978.unk34 = D_801EFCCC;
            D_8029F978.unkD4->unk18.i = D_8029F978.unkD4->unk1C = 0;
            return;
        }
    }
    if (D_801F1AD0 < D_8029F468.unk11C && !(D_80297BEC & 0x80) && D_8029F468.unk160 == 0 && D_8029F468.unk1F != 6 &&
        D_8029F978.unkD8->unk000[0] != NULL &&
        (D_8029F978.unkD8->unk000[0]->unk74 == 10 || D_8029F978.unkD8->unk000[0]->unk74 == 11) &&
        sqrtf(D_8029F978.unk58.x * D_8029F978.unk58.x + D_8029F978.unk58.z * D_8029F978.unk58.z) > 3.0f) {
        if (D_8029F468.unk15C == 0.0f) {
            func_8018C700(0xB, 1);
        } else {
            D_8029F978.unkD8->unk058[0].unk1C =
                MIN(D_8029F978.unkD8->unk058[0].unk1C + D_801F1AC8, (D_801E7530[0].unk01 == 0x1C) ? 40.0f : 18.0f);
        }
    }
    if (D_8029F468.unk15C != 0.0f) {
        D_8029F468.unk15C =
            MAX(0.01, (D_8029F978.unkD8->unk058[0].unk18 - D_801ED938[D_8029F468.unk1F].unk00) / D_801F1ACC);
        func_801B39DC(5, D_8029F468.unk1F, D_8029F468.unk15C);
        D_8029F978.unkD0->unk00 = (D_8029F978.unkD8->unk058[0].unk18 - 9.0) * 10.0 / 18.0 + 10.0;
        D_8029F978.unkD0->unk04 = 4.5 / D_8029F978.unkD8->unk058[0].unk18;
        if (D_801E7530[0].unk01 != 0x1C || (D_802902D8.unk34.z < -42.0f && D_8029F978.unk34.z < -42.0f)) {
            if ((D_8029F468.unk10C & 8) ||
                (D_8029F978.unkD8->unk000[0] != NULL &&
                 sqrtf(D_8029F978.unk64.x * D_8029F978.unk64.x + D_8029F978.unk64.y * D_8029F978.unk64.y +
                       D_8029F978.unk64.z * D_8029F978.unk64.z) > 10.0f)) {
                func_801B3EF4(1.0f, 3.0f, 1.5f);
            }
        } else {
            if (D_8029F468.unk10C & 8) {
                func_801B3EF4(1.0f, 3.0f, 1.5f);
            }
            if (D_8029F978.unkD8->unk000[0] != NULL) {
                if (sqrtf(D_8029F978.unk64.x * D_8029F978.unk64.x + D_8029F978.unk64.y * D_8029F978.unk64.y +
                          D_8029F978.unk64.z * D_8029F978.unk64.z) > 5.0f &&
                    D_8029F978.unkD8->unk000[0]->n.y < 0.5) {
                    func_80178134(0xC6, &D_8029F978.unk34, 100, 0x80);
                    func_801B362C(&D_8029F978, D_8029F460, 8, 5.0f);
                    func_8018D39C(0xB);
                    D_8029F978.unk34 = D_802902D8.unk34;
                    D_8029F978.unk58.x = D_8029F978.unk58.y = D_8029F978.unk58.z = 0.0f;
                    D_8029F978.unk34 = D_802902D8.unk34;
                    D_8029F978.unk34.y += 100.0f;
                    func_801B760C(&D_8029F978.unk34);
                }
            }
        }
    }
    if ((D_802902D8.unkD4->unk04 == 3 || D_802902D8.unkD4->unk04 == 0x14) && D_801FAA90[D_80202218].unk004 == 0.0f) {
        D_8029F978.unk70 = MAX(0.0f, 1.0f - (1.0f - D_8029F978.unkD0->unk18) * 4.0f);
    } else {
        D_8029F978.unk70 = D_8029F978.unkD0->unk18;
    }
    if (D_8029F468.unk16 != 0) {
        D_8029F468.unk16--;
        if (D_8029F468.unk16 == 0) {
            D_8029F978.unk2C = NULL;
        }
    }
    if (D_8029F468.unk1F == 6 && D_8029F468.unk00 == 0) {
        D_8029F978.unk26 = func_80149724(5.0f, 0.0f, D_802004E0) * 30.0f + 110.0f;
        D_8029F978.unkCC->unk0C = D_8029F978.unkCC->unk0D = (f32)D_8029F978.unk26 * 1.8;
        if (D_8029F468.unk00 == 0 && D_802004E0 % 3 == 0) {
            v.x = D_8029F978.unk34.x + func_80147000(0xF) - 7.0f;
            v.y = D_8029F978.unk34.y + func_80147000(0xF) - 7.0f;
            v.z = D_8029F978.unk34.z + func_80147000(0xF) - 7.0f;
            func_80149318(&w, &D_8029F978.unk58);
            w.y = D_8029F978.unk58.y + D_801ED680;
            func_801B66D4(10, &v, &w, 0, 0);
        }
    }
    if (D_8029F468.unk104 != 0) {
        if (D_8029F468.unk104 < 0x28) {
            D_8029F468.unk108 = MAX(0, D_8029F468.unk108 - 0.025);
        } else {
            D_8029F468.unk108 = MIN(D_8029F468.unk108 + 0.05, 1.0);
        }
        for (i = 0; i < 3; i++) {
            D_8029F978.unkD8->unk058[i + 1].unk18 =
                (D_8029F978.unkD8->unk058[i + 1].unk1C + func_80149724(i / 2 + 3, i, D_802004E0) * 1.2) *
                D_8029F978.unkBC.x * D_8029F468.unk108 / 0.05;
            VCOPY(&D_8029F978.unkD8->unk058[i + 1].unk00, &D_80297940[i].unk58);
            VSCALE(&D_8029F978.unkD8->unk058[i + 1].unk00, D_8029F978.unkBC.x * D_8029F468.unk108 * 1.2 / 0.05);
            func_801499A0(&v, &D_8029F978.unkD8->unk058[i + 1].unk00, &D_8029F978.unk9C);
            VADD(&D_80297940[i].unk34, &D_8029F978.unk34, &v);
            D_80297940[i].unk9C = D_8029F978.unk9C;
            D_80297940[i].unkBC.x = D_80297940[i].unkBC.y = D_80297940[i].unkBC.z =
                D_8029F978.unkD8->unk058[i + 1].unk18 * 0.05 / 9.0;
        }
        D_8029F468.unk104--;
        if (D_8029F468.unk104 == 0) {
            *D_8029F438 = (s32)D_8029F440[D_8029F468.unk1F]->cells;
            *D_8029F96C = (s32)D_8029F440[D_8029F468.unk1F]->unk20;
            *D_8029F45C = (s32)D_8029F440[D_8029F468.unk1F]->cells;
            *D_8029FA5C = (s32)D_8029F440[D_8029F468.unk1F]->unk20;
            *D_8029F968 = (s32)D_8029F440[D_8029F468.unk1F]->cells;
            *D_8029F5D0 = (s32)D_8029F440[D_8029F468.unk1F]->unk20;
            D_8029F978.unkD8->unk18B = 1;
            for (i = 0; i < 3; i++) {
                func_8015CB44(&D_80297940[i]);
            }
        }
    }
    if (D_8029F468.unk020.unkC8 != NULL) {
        if (D_8029F468.unk020.unk20 - 1000 == 0xE) {
            v.x = D_802902D8.unk30 + 5.0f;
        } else {
            v.x = D_8029F978.unk30 + 6.0f;
        }
        v.y = func_80149724(D_801F1AE4, 0.0f, D_802004E0) * 4.0f;
        v.z = 0.0f;
        func_801490AC(&v, &v, -D_8029F468.unk020.unk78.y);
        if (D_8029F468.unk020.unk20 - 1000 == 0xE && D_8029F978.unk30 <= 0.1) {
            D_8029F468.unk020.unk34.x = D_802902D8.unk34.x + v.x;
            D_8029F468.unk020.unk34.y = D_802902D8.unk34.y + v.y;
            D_8029F468.unk020.unk34.z = D_802902D8.unk34.z + v.z;
        } else {
            D_8029F468.unk020.unk34.x = D_8029F978.unk34.x + v.x;
            D_8029F468.unk020.unk34.y = D_8029F978.unk34.y + v.y;
            D_8029F468.unk020.unk34.z = D_8029F978.unk34.z + v.z;
        }
        D_8029F468.unk020.unk78.y = func_801496C8(D_8029F468.unk020.unk78.y + 0.3);
        func_8015C350(&D_8029F468.unk020.unk9C, &D_8029F468.unk020.unk78.x);
        if (D_8028F1FC[D_8029F468.unk020.unk20] < 0x1E) {
            D_8029F468.unk020.unkBC.x -= 0.01;
            D_8029F468.unk020.unkBC.y -= 0.01;
            D_8029F468.unk020.unkBC.z -= 0.01;
        }
        if (D_8028F1FC[D_8029F468.unk020.unk20] >= 0x10 && !(D_802004E0 & 1)) {
            v.x = v.z = 0.0f;
            v.y = 5.0f;
            func_801AE2E8(6, &D_8029F468.unk020.unk34, &v, D_8029F468.unk020.unk20 - 1000);
        }
    }
    if (D_8029F978.unkD4->unk0C == NULL) {
        if (D_80297BEC & 0x80) {
            D_8029F978.unkBC.x = D_8029F978.unkBC.y = D_8029F978.unkBC.z =
                D_8029F978.unkD8->unk058[0].unk18 * D_801EFDE8[D_801F21A0].x / D_801ED938[D_801F21A0].unk00;
            if (D_8028FBD8.unk508->unk54->unk02 <= 0) {
                D_8029F978.unkD8->unk058[0].unk1C = D_801ED938[D_801F21A0].unk00;
            }
        } else {
            if ((D_80297BEC & 0x200) && D_8028FBD8.unk508->unk54->unk02 <= 0 && D_80290188[19] == 0) {
                D_8029F978.unkD8->unk058[0].unk1C = 20.0f;
            }
            D_8029F978.unkBC.x = D_8029F978.unkBC.y = D_8029F978.unkBC.z = D_8029F978.unkD8->unk058[0].unk18 * 0.05 / 9.0;
        }
    }
    D_8029F978.unkCC->unk08 = D_8029F978.unkD8->unk058[0].unk18 * 0.85;
    if (D_8029F468.unk1A > 0) {
        if (D_8029F468.unk1A >= 0x32) {
            f32 spd;
            f32 lim;

            func_801963AC();
            D_8029F978.unk28 &= ~1;
            v.x = D_802902D8.unk34.x - D_8029F978.unk34.x;
            v.y = D_802902D8.unk34.y - D_8029F978.unk34.y;
            v.z = D_802902D8.unk34.z - D_8029F978.unk34.z;
            func_80149568(&v);
            v.x *= 1.5;
            v.y *= 1.5;
            v.z *= 1.5;
            D_8029F978.unk58.x += v.x;
            D_8029F978.unk58.y += v.y;
            D_8029F978.unk58.z += v.z;
            spd = VEC_LEN(&D_8029F978.unk58);
            lim = 0.6f;
            if (spd > lim) {
                VSCALE(&D_8029F978.unk58, MAX(0.9, lim / spd));
            }
            D_8029F978.unk74 = VEC_LEN(&D_8029F978.unk58);
        } else {
            D_8029F468.unk1A++;
        }
    }
    if (D_8029F468.unk1E == 2) {
        if (D_8028FBD8.unk1E == 0 && D_801EC740 != 2) {
            if (D_802902D8.unkD4->unk04 != 0x2A) {
                func_80167604(0x2A);
            } else {
                func_8014B7F0(D_8028FBD8.unk568[1], &D_801EFD64[1], 0);
                D_8028FBD8.unk564 = 0;
            }
        }
        D_802902D8.unk58.y -= D_801ED680;
        if (D_8029F468.unk00 <= 0) {
            return;
        }
        D_8029F978.unk28 &= ~9;
        if (D_8029F978.unkD0->unk30 != 0.0f) {
            p = func_801B66D4(0x10, &D_8029F978.unk34, &D_8029F978.unk58, 0, 0);
            if (p != NULL) {
                p->unkE8.unk24.desc.unk07 = 0;
                func_801492D4(&p->act.unk58);
            }
            if ((D_8029F468.unk00 & 3) == 0) {
                v.x = func_80147000(10) - 5;
                v.y = func_80147000(10) - 5;
                v.z = func_80147000(10) - 5;
                func_80149568(&v);
                func_801B10B8(&D_8029F978, &v, (f32)(func_80147000(4) + 4) / 10.0, 10.0f);
                f = (0x50 - D_8029F468.unk00) * 10;
                v.x = (func_80147000((u32)f) - f / 2.0f) / 15.0f;
                v.z = (func_80147000((u32)f) - f / 2.0f) / 15.0f;
                v.y = func_80147000((u32)f) / 50.0f;
                D_8029F978.unk58 = v;
            }
        } else {
            D_8029F978.unk34 = D_8029F978.unk40;
        }
    }
    if (D_8029F468.unk00 > 0) {
        D_8029F468.unk00--;
        if (D_8029F468.unk00 == 0) {
            func_8017479C();
        }
    }
}


/* The timer at 0x8029F5C4 is read here as the float it is,
 * D_8029F468.unk15C (lwc1, c.eq.s against zero); the rest of this file only
 * ever stores zero through it.  0.7, 0.5 and 0.4 are double
 * literals (cvt.d.s, add.d/mul.d, cvt.s.d) pooled at 0x8010B84C, 4 mod 8.
 * func_801B101C is defined below this function, so its call stays a `jal`. */
void func_801B0DDC(void) {
    if (D_8029F468.unk1E != 2) {
        if (D_8029F468.unk15C != 0.0f) {
            if (D_8029F978.unkD8->unk058[0].unk18 > D_801ED938[D_8029F468.unk1F].unk00 + 0.7) {
                func_801B362C(&D_8029F978, D_8029F460, 8, 1.0f);
            }
            func_8018D39C(0xB);
        }
        if (D_8029F468.unk1F == 6 || D_8029F468.unk1F == 1 || D_8029F468.unk1F == 3) {
            func_801B3408();
        } else {
            D_8029F468.unk1E = 2;
            D_8029F978.unk28 &= ~8;
            D_8029F978.unk58.y += 0.5;
            func_80178134(0x8B, &D_8029F978.unk34, 100, 128);
            func_801785E0(D_8028FBD8.unk574, 0x114, 100, &D_802902D8.unk34, 0x8C);
            func_801B101C(60);
            D_8028FBD8.unk564 = 0;
            if (D_8028FBD8.unk1E == 0 && D_801EC740 != 2) {
                func_80167604(0x2A);
            }
            D_802902D8.unk58.x *= 0.4;
            D_802902D8.unk58.y *= 0.4;
            D_802902D8.unk58.z *= 0.4;
            D_8029F468.unk162 = 60;
            func_801785E0(&D_8029F468.unk124[1], 0x5B, 100, &D_8029F978.unk34, 0xA0);
        }
    }
}

/* arg0 is s32, not s16: the ROM stores $a0 straight into the s16 at
 * D_802900DC and into the s32 at D_8029F468 with no sign extension between
 * them, and an s16 parameter assigned to an s32 costs the sll/sra pair.
 *
 * `__inline`, not static (the src/code_8010E0D0.c and src/code_8011C7F0.c
 * pattern): func_801B0DDC above reaches it by `jal`, and func_801B3408 below
 * has this whole body open-coded with 30 for arg0 -- the s16 and the s32
 * store share one register, which two separate stores of the constant do not
 * give (the second reloads it, 137 -> 138 words). */
__inline void func_801B101C(s32 arg0) {
    D_8028FBD8.unk504 = arg0;
    D_8029F468.unk00 = arg0;
    if (func_8015C4C8() == 1) {
        D_8028FBD8.unk00 = 10;
        func_80167604(9);
        D_80290300.flags = D_80290300.flags & ~0x40;
    }
    D_8029F978.unk2C = 0;
    if (D_8029F468.unk04 != 0) {
        func_801963AC();
    }
    if (D_8028FBD8.unk4F0 != NULL) {
        func_801964B0();
    }
}

/* Turns the actor toward `dir` at `speed`, clamped to `max` (a negative speed
 * sets the turn directly). When the actor is the one D_8029F978 is tied to
 * and is of kind 0x1C, D_8029F978 is also pushed along `dir`, upward by at
 * least 2. */
void func_801B10B8(Actor *a, Vec3f *dir, f32 speed, f32 max) {
    Quat q;

    if (speed >= 0.0f) {
        speed *= a->unkD0->unk34;
        if (a->unkD4->unk18.f == 0.0f || a->unkD4->unk1C >= 4) {
            if (D_8029F978.unk2C == a && a->unk20 == 0x1C && D_8029F468.unk1F != 1) {
                D_8029F978.unk58.x += speed * dir->x * 8.0f;
                D_8029F978.unk58.y += MAX(2.0f, ABS(speed * dir->y * 8.0f));
                D_8029F978.unk58.z += speed * dir->z * 8.0f;
            }
        }
        speed = MIN(speed, max);
        if (speed < ABS(a->unkD4->unk18.f)) {
            return;
        }
        if (a->unkD0->unk3C > 0.0f) {
            a->unkD4->unk10 = speed + 1.0f;
            a->unkD4->unk14 = 1.0f - speed;
        }
        a->unkD4->unk1C = 0;
    } else {
        a->unkD4->unk10 = max;
        speed = -speed;
        a->unkD4->unk14 = speed;
        a->unkD4->unk1C = -1;
    }
    func_801470F8(&q.xyz, dir);
    q.w = func_80147114(dir->y);
    func_80149568(&q.xyz);
    func_80148C3C(&a->unkD4->unk20, &q);
    a->unkD4->unk18.f = speed;
}

void func_801B1344(s16 arg0) {
    D_8029F978.unk58 = D_801ED3C4;
    D_8029F468.unk1E = 0;
    D_8029F468.unk04 = 0;
    D_8029F468.unk08 = D_801ED3C4;
    D_8029F468.unk16 = arg0;
    D_8029F978.unk28 = D_8029F978.unk28 | D_8029F978.unkD0->unk44;
}

void func_801B13CC(void) {
    D_80290300.unk0A4->unk0D = 0xFF;
    D_80290300.unk0A4->unk0E = 30;
    D_8029F978.unkCC->unk0D = 0xFF;
    D_8029F978.unkCC->unk0E = 30;
    func_80175388(D_80290300.unk0B0 + 0x74, 13.0f);
    D_8028FBD8.unk23 = 7;
    if (D_8028F9C8.unk100 == (u8 *)&D_8029F978.unk34) {
        D_8028F9C8.unk100 = D_80290300.unk00C;
        D_8028F9C8.unk108 = D_80290300.unk030;
    }
    D_80290300.unk048 = D_8028FBCC;
    if (D_8029F468.unk160 > 0) {
        D_8029F468.unk160 = 0;
    }
}

/* THE SWITCH HALF OF THE RODATA UNBLOCK, and the reason this function was the
 * one the pre-carve note singled out.  It was not blocked on a constant at all
 * but on its jump table: the switch is dense enough that cc1 emits one, the
 * table lives inside this object's own run 46 at 0x8010B880, and a TU that
 * owns no .rodata block cannot emit a table.  Now that the run is owned, cc1
 * emits the table and then the four floats behind it -- 0x1C bytes of table
 * then 7.0f, 6.0f, 5.0f, 8.0f at 0x8010B89C..0x8010B8AC, which is exactly what
 * the ROM has.  Its sibling func_801B150C below never needed this: two case
 * groups get a decision tree instead of a table.
 *
 * The case ORDER is a recovery, not a preference.  cc1 emits case bodies in
 * source order, and the ROM's bodies run 7.0f, 6.0f, 5.0f, 8.0f while its
 * table maps 0,2,5 -> 8.0f and 1,3 -> 7.0f.  So the source cannot have listed
 * the cases in numeric order: the 1/3 group came first and the 0/2/5 group
 * last.  The fall-through 0.0f is the mtc1 $zero the table's range check
 * branches to. */
f32 func_801B1498(void) {
    switch (D_8029F487) {
    case 1:
    case 3:
        return 7.0f;
    case 4:
        return 6.0f;
    case 6:
        return 5.0f;
    case 0:
    case 2:
    case 5:
        return 8.0f;
    }
    return 0.0f;
}

f32 func_801B150C(void) {
    if (D_80290188[10] != 0) {
        return 14.0f;
    }
    switch (D_8029F468.unk1F) {
    case 0:
    case 1:
    case 2:
    case 3:
    case 4:
    case 5:
        return 7.0f;
    case 6:
        return 8.4f;
    }
    return 0.0f;
}

/* 1 when D_802902D8 is close enough to D_8029F978 after a run of vetoes:
 * func_80148DB0 between them under 0.8 of the collision unk058[0].unk18, and the
 * height difference under unk30 + unk058[0].unk18 + 5 (+3 more when unk09 is set). */
s32 func_801B1580(void) {
    f32 r;
    f32 dy;

    if (D_8029F468.unk15C != 0.0f && D_802902D8.unkD4->unk04 == 0x12) {
        return 0;
    }
    if (D_801EFCFC != 0) {
        return 0;
    }
    if (!(D_8029F978.unk28 & 8)) {
        return 0;
    }
    if (D_8029F978.unk34.y + D_8029F978.unkD8->unk058[0].unk18 + D_802902D8.unk58.y > D_802902D8.unk34.y) {
        return 0;
    }
    if (D_80290188[19] != 0) {
        return 0;
    }
    if (D_8028FBD8.unk12 < 2) {
        return 0;
    }
    if (D_8029F978.unkD4->unk0C != NULL) {
        return 0;
    }
    if (D_802902D8.unkD4->unk0C != NULL) {
        return 0;
    }
    if (D_8029F468.unk1E == 1 || D_8029F468.unk1E == 5) {
        return 0;
    }
    if (D_802902D8.unk58.y > 0.0f && D_802902D8.unkD4->unk04 != 0x13 && D_8028FBD8.unk532 == 0) {
        return 0;
    }
    if (D_8029F978.unkD8->unk188 == 0 && D_8029F978.unkD4->unk09 == 0) {
        return 0;
    }
    if (!(func_80148DB0(&D_802902D8.unk34, &D_8029F978.unk34) < D_8029F978.unkD8->unk058[0].unk18 * 0.8)) {
        return 0;
    }
    if (D_8028FBD8.unk532 != 0
        && D_802902D8.unk34.y - D_802902D8.unk30 - D_802902D8.unk58.y > D_8029F978.unk34.y) {
        return 1;
    }
    r = D_802902D8.unk30 + D_8029F978.unkD8->unk058[0].unk18 + 5.0;
    dy = D_802902D8.unk34.y - D_8029F978.unk34.y;
    if (D_8029F978.unkD4->unk09 != 0) {
        r += 3.0;
    }
    if (ABS(dy) < r) {
        return 1;
    }
    return 0;
}

/* Eases D_802902D8 toward the position func_801B1B4C proposes (`a`) by a
 * factor kept in D_801F1AE8, which itself chases D_801F1AEC: 1 when the
 * other point (`b`) passes a test against D_8029F978's horizontal velocity
 * whose sense func_801B1B4C's result selects, else the stick length / 200,
 * at most 1.
 *
 * func_801B1B4C returns that flag in $v0 (`addu $a1,$v0,$zero` at
 * 0x801B1858), and both of its arguments are Vec3f: here the first is
 * copied 12 bytes into D_802902D8.unk34 and the second read as x/y/z, and
 * func_801B1E48 below passes D_802902D8.unk34 itself.
 *
 * The dot product is a local assigned in each arm, not the bare expression
 * in the comparison: written inline, the comparand's load outranks the sum
 * in local-alloc and the two trade $f0/$f2 (194/200). */
void func_801B182C(void) {
    Vec3f d;
    Vec3f a;
    Vec3f b;
    Vec3f c;
    s32 v;
    s32 hit;
    f32 t;
    f32 dot;

    hit = 0;
    v = func_801B1B4C(&a, &b);
    D_802902D8.unk58.y = 0.0f;
    if ((D_80290300.flags & 0x2000) || D_8028FBD8.unk4B8 != NULL) {
        D_802902D8.unk34 = a;
        return;
    }
    c.x = b.x - D_802902D8.unk34.x;
    c.y = b.y - D_802902D8.unk34.y;
    c.z = b.z - D_802902D8.unk34.z;
    if (v != 0) {
        dot = c.x * D_8029F978.unk58.x + c.z * D_8029F978.unk58.z;
        if (dot < D_802902D8.unk58.y) {
            hit = 1;
            D_801F1AEC = 1.0f;
        }
    } else {
        dot = c.x * D_8029F978.unk58.x + c.z * D_8029F978.unk58.z;
        if (dot > D_802902D8.unk58.y) {
            hit = 1;
            D_801F1AEC = 1.0f;
        }
    }
    if (hit == 0) {
        D_801F1AEC = MIN(D_801FAA90[D_80202218].unk004 / 100.0f / 2.0f, 1.0f);
    }
    D_801F1AE8 += (D_801F1AEC - D_801F1AE8) / 4.0f;
    t = D_801F1AE8 < 0.3 ? 0.3f : D_801F1AE8;
    if (D_801FAA90[D_80202218].unk004 != 0.0f) {
        D_801F1AEC = t = D_801F1AE8 = 1.0f;
    }
    d.x = a.x - D_802902D8.unk34.x;
    d.y = a.y - D_802902D8.unk34.y;
    d.z = a.z - D_802902D8.unk34.z;
    d.x *= t;
    d.y *= t;
    d.z *= t;
    D_802902D8.unk34.x += d.x;
    D_802902D8.unk34.y += d.y;
    D_802902D8.unk34.z += d.z;
    if (D_802902D8.unkD4->unk04 == 3 && D_8029F978.unkD8->unk188 == 0
        && D_802902D8.unk34.y < D_8029F978.unk34.y && D_8029F468.unk1F != 4) {
        D_802902D8.unk34.y = D_8029F978.unk34.y;
    }
}

/* ASSEMBLER RULE: byte-exact only with tools/fixup_asm.py's pass 0c (the pad
 * behind an emptied `bc1fl` slot).  The one site, the MIN of the last factor
 * (0x801B1C0C):
 *     ROM   c.lt.d $f4,$f0 / nop / mul.d $f0,$f2,$f0 / bc1fl +3 / nop / nop / mul.d $f0,$f2,$f4
 *     cc1   c.lt.d $f4,$f0 / bc1fl L / mul.d $f0,$f2,$f0 (annulled slot) / mul.d $f0,$f2,$f4
 * Without the rule the function is one word short (190 for 191).
 *
 * Two things the ROM said that a first reading gets wrong:
 *  - the divisor is `(0.05 * 0.05)`, not 0.0025. The pool holds
 *    3F647AE1 47AE147C (0.0025000000000000005, one ulp above the literal's
 *    ...7B) and the folded -5.0 / that, C09F3FFF FFFFFFFE; cc1 folds
 *    0.05 * 0.05 to exactly those bits.
 *  - the result is one `if (A || B) return 1; return 0;`: both exits to 1
 *    share the epilogue with `li $v0,1` in the branch's delay slot. Two
 *    `if (...) return 1;` statements give `beqz / nop / j`.
 * The first operand of the product is MAX(-5.0, h - 9.0) / (0.05 * 0.05) *
 * D_801EEC40: fold distributes the divide and the multiply over the MAX's
 * two arms, which is the ROM's "one load of D_801EEC40 ahead of the branch,
 * the multiply in both arms". */
f32 func_80147460(f32 x, f32 z);

s32 func_801B1B4C(Vec3f *arg0, Vec3f *arg1) {
    Vec3f v;
    Vec3f w;
    f32 dx;
    f32 dz;
    f32 ang;

    v.x = 0.0f;
    v.y = 0.0f;
    v.z = MAX(-5.0, D_8029F978.unkD8->unk058[0].unk18 - 9.0) / (0.05 * 0.05) * D_801EEC40 * MIN(0.05, D_802902D8.unkBC.x);
    if (D_80290188[9] != 0) {
        if (D_8029F978.unkD8->unk058[0].unk18 < 9.0) {
            v.y = 9.0 - D_8029F978.unkD8->unk058[0].unk18;
        }
        v.z -= 2.0f;
    }
    func_8014915C(&v, &v, -D_802902D8.unk78.x, 0);
    w = v;
    func_801490AC(&v, &v, func_801496C8(D_802902D8.unk78.y + 3.141592654));
    arg0->x = D_8029F978.unk34.x + v.x;
    arg0->y = D_8029F978.unk34.y + v.y;
    arg0->z = D_8029F978.unk34.z + v.z;
    dx = D_8029F978.unk34.x - D_8029F978.unk40.x;
    dz = D_8029F978.unk34.z - D_8029F978.unk40.z;
    ang = func_801496C8(func_80147460(dx, dz));
    func_801490AC(&w, &w, ang);
    arg1->x = D_8029F978.unk34.x + w.x;
    arg1->y = D_8029F978.unk34.y + w.y;
    arg1->z = D_8029F978.unk34.z + w.z;
    if ((dx == 0.0f && dz == 0.0f) || func_8014944C(ang, D_802902D8.unk78.y) < 1.0f) {
        return 1;
    }
    return 0;
}

void func_801B1E48(void) {
    Vec3f sp10;

    func_801B1B4C(&D_802902D8.unk34, &sp10);
}

/* How far the ball is held above (or sunk below) the hand, now and where it
 * is heading; func_80175388 eases the second, and each frame the first
 * moves half the way to it, at most D_801F1AF4 either way. D_801F1AF0 is
 * the full hold height, lower with the power-up D_80290188[9]. */
extern f32 D_8029F430;
extern f32 D_8029F434;

#define CLAMP(x, lo, hi) MIN(MAX(lo, x), hi)

/* The ball while the player carries it: by the player's animation
 * (ActAnim.unk02) the hold height is steered -- raised for a throw (0x10,
 * with the ball's spin damped), dropped for a slam (0x38, 0x40), bounced
 * (0x41), sunk (3) -- and the ball is then put where the hand is: behind the
 * player at its radius when the offset is zero, otherwise straight below by
 * the offset. Cases 0x10 and 0x41 also run func_801B182C when the ball's
 * radius is not the stock 9, keeping the player's height and vertical speed
 * across it; then only the ball's height follows.
 * What the ROM decided:
 *  - D_801F1AF0 is set by an if/else, a store in each arm: the ROM reads it
 *    back from memory in every case (0x801B1FEC, 0x801B2540). As
 *    `D_801F1AF0 = c ? 14.5f : 16.5f` both constants are loaded and the
 *    value is kept in $f4.
 *  - the step is `+= CLAMP(...)`, MIN over MAX: fold distributes the sum
 *    over both conditionals, which is the ROM's three arms (D + t, D - lim,
 *    D + lim) with the half-difference computed twice.
 *  - the last test has its short arm first (`bc1t` over a `j`, 0x801B2884):
 *    `if (D_8029F430 != 0.0f) v.z = 0.0f; else ...`. The ROM compares with
 *    v.y read back from the frame and stores that register to v.z; that is
 *    cse (v.y has just been set to the same 0.0f), not a spelling -- written
 *    `!= v.y` / `v.z = v.y` the bytes are the same.
 *  - case 0xE leaves v as (1, 0, 0) for the tail; so does the ROM. */
void func_801B1E70(void) {
    Vec3f v;
    s32 moved;
    f32 y;
    f32 vy;
    f32 t;

    moved = 0;
    v.x = 0.0f;
    if (D_80290188[9] != 0) {
        D_801F1AF0 = 14.5f;
    } else {
        D_801F1AF0 = 16.5f;
    }
    switch (D_802902D8.unkDC->unk02) {
    case 0x10:
        D_8029F978.unkAC.w *= 0.8;
        if (D_802902D8.unkDC->unk0C > 0.0f && func_801A2944(1285.0f, (Unk300 *)&D_802902D8)) {
            D_8029F430 = 0.0f;
            func_80175388(&D_8029F434, (D_801F1AF0 - 3.0f) + (D_8029F978.unkD8->unk058[0].unk18 - D_801EEC40 * 9.0 / 0.05) * 0.9);
        } else if (D_802902D8.unkDC->unk0C < 0.0f && D_802902D8.unkDC->unk4C <= 1286.0f &&
                   D_802902D8.unkDC->unk0C + 1286.0f < D_802902D8.unkDC->unk4C) {
            D_8029F434 = 0.0f;
            func_80175388(&D_802902D8.unkD8->unk058[0].unk1C, D_8029F978.unkD8->unk058[0].unk1C + 0.05);
        }
        if (ABS(D_8029F978.unk30 - 9.0) > 0.2) {
            y = D_802902D8.unk34.y;
            vy = D_802902D8.unk58.y;
            func_801B182C();
            moved = 1;
            D_802902D8.unk34.y = y;
            D_802902D8.unk58.y = vy;
        }
        D_8029F430 += CLAMP((D_8029F434 - D_8029F430) / 2.0f, -D_801F1AF4, D_801F1AF4);
        break;
    case 0xE:
        v.x = 1.0f;
        v.y = 0.0f;
        v.z = 0.0f;
        func_801490AC(&D_8029F978.unkAC.xyz, &v, D_802902D8.unk78.y);
        D_8029F978.unkAC.w = -4.05 / D_8029F978.unk30;
        D_8029F430 += CLAMP((D_8029F434 - D_8029F430) / 2.0f, -D_801F1AF4, D_801F1AF4);
        break;
    case 0x41:
        D_8029F434 = 0.0f;
        func_80175388(&D_802902D8.unkD8->unk058[0].unk1C, D_8029F978.unkD8->unk058[0].unk1C + 0.05);
        if (D_8029F430 != D_8029F434) {
            D_8029F430 += CLAMP((D_8029F434 - D_8029F430) / 2.0f, -D_801F1AF4, D_801F1AF4);
        }
        if (ABS(D_8029F978.unk30 - 9.0) > 0.2) {
            y = D_802902D8.unk34.y;
            vy = D_802902D8.unk58.y;
            func_801B182C();
            moved = 1;
            D_802902D8.unk34.y = y;
            D_802902D8.unk58.y = vy;
        }
        break;
    case 0x38:
        if (D_802902D8.unkDC->unk4C < 413.0f) {
            D_8029F430 = 0.0f;
            func_80175388(&D_8029F434, D_801F1AF0 + (D_8029F978.unkD8->unk058[0].unk18 - D_801EEC40 * 9.0 / 0.05) * 0.85);
        } else if (D_8029F430 != D_8029F434) {
            D_8029F430 += CLAMP((D_8029F434 - D_8029F430) / 2.0f, -D_801F1AF4, D_801F1AF4);
            D_8029F978.unkAC.xyz = D_801ED3E0.xyz;
            t = ABS(D_8029F978.unkAC.w);
            if (t <= 0.01) {
                func_80178134(0xA8, &D_8029F978.unk34, 100, 0x80);
            }
            D_8029F978.unkAC.w = 2.0f;
        }
        break;
    case 0x40:
        if (D_8029F468.unk160 > 0) {
            func_801B3CA8();
        }
        func_80175388(&D_8029F434, D_801F1AF0 + (D_8029F978.unkD8->unk058[0].unk18 - D_801EEC40 * 9.0 / 0.05) * 0.85);
        if (D_8029F430 != D_8029F434) {
            D_8029F430 += CLAMP((D_8029F434 - D_8029F430) / 2.0f, -D_801F1AF4, D_801F1AF4);
        }
        break;
    case 3:
        D_8029F430 -= 0.5;
        break;
    default:
        D_8029F430 = 0.0f;
        break;
    }
    v.y = 0.0f;
    if (D_8029F430 != 0.0f) {
        v.z = 0.0f;
    } else {
        v.z = D_8029F978.unkD8->unk058[0].unk18 - D_801EEC40 * 9.0 / 0.05;
        if (D_80290188[9] != 0) {
            v.z -= 2.0f;
        }
        func_8014915C(&v, &v, 1.0f - D_802902D8.unk78.x, 0);
        func_801490AC(&v, &v, func_801496C8(D_802902D8.unk78.y + 3.141592654));
    }
    v.y -= D_8029F430;
    if (moved) {
        D_8029F978.unk34.y = D_802902D8.unk34.y - v.y;
    } else {
        D_8029F978.unk34.x = D_802902D8.unk34.x - v.x;
        D_8029F978.unk34.y = D_802902D8.unk34.y - v.y;
        D_8029F978.unk34.z = D_802902D8.unk34.z - v.z;
    }
    func_801B2A1C();
    if (D_802902D8.unkD4->unk04 != 0x2B) {
        D_8029F978.unkAC.w = 0.0f;
    }
}

/* The three reads of D_80290300.unk054 are what puts its address in a
 * callee-saved register; as a bare "extern f32 D_80290354" each read is its own
 * lui/lwc1 pair, the function is a word short and every saved register rotates.
 *
 * The member stores come out in the order z, x, y, w, which is the ROM's
 * emitted store order and therefore the source's: the -sinf result is stored
 * in the cosf call's delay slot, before cosf has returned, so it cannot be
 * later than the x store. */
void func_801B2A1C(void) {
    Quat sp10;
    Quat sp20;

    D_801ED3E0.w = D_80290300.unk054 - D_8028FBD8.unk520.y;
    func_80148C3C(&sp20, &D_801ED3E0);
    func_801488C0(&D_8029FA14, &sp20, &D_8029FA14);
    sp10.xyz.z = -sinf(D_80290300.unk054);
    sp10.xyz.x = cosf(D_80290300.unk054);
    sp10.xyz.y = 0.0f;
    sp10.w = D_80290300.unk050 - D_8028FBD8.unk520.x;
    func_80148C3C(&sp20, &sp10);
    func_801488C0(&D_8029FA14, &sp20, &D_8029FA14);
}

/* ret is a real variable rather than two "return" constants: the ROM keeps it
 * in $a1 across the whole function and copies it to $v0 at both exits, which
 * "return 0"/"return 1" does not produce. */
s32 func_801B2AF0(void) {
    s16 t;
    s32 ret;

    ret = 0;
    if (D_801EFCFC == 0) {
        t = D_80290300.unk0AC->unk04;
        if (t == 3 || t == 5 || t == 14 || t == 15) {
            ret = 1;
        }
    }
    return ret;
}

void func_801B33A0(Actor *o, Plane **best, s32 *bestIdx);
void func_80147704(Quat *from, Quat *to, f32 t, Quat *res);
f32 sqrtf(f32 x);

/* The ball's spin from its motion (dx, dz). A rolling ball (flag 0x4000)
 * touching a surface turns about the axis plane x direction, by distance /
 * radius, where the distance is its movement relative to the platform it
 * stands on, with the component along the surface normal taken out and
 * scaled down on slippery surface kinds; the new rotation is blended into
 * the old on those. In the air it spins about the horizontal axis across its
 * path. Without the flag it turns its heading instead.
 *
 * RULING NEEDED: the second `if (k >= 0.0f)`, marked below.  It is dead as
 * compiled: the test directly above it has just succeeded.  THE ROM SHOWS A
 * SECOND TEST; ITS ORIGINAL SPELLING IS NOT RECOVERED.
 *
 * WHAT THE ROM SHOWS (0x801B2C20..0x801B2C38):
 *
 *     801B2C20  c.le.s $f26,$f2        0.0f <= k
 *     801B2C28  bc1f   0x801B2C38      not so: go on
 *     801B2C30  bc1t   0x801B3168      so: return
 *     801B2C38  ...
 *
 * Two conditional branches on ONE compare, the first to the instruction
 * behind the second. This is the only place in the whole ROM with that shape
 * (scanned: bc1f/bc1t +3, nop, the opposite branch, nop -- one hit).
 *
 * WHY THAT IS TWO TESTS IN THE SOURCE. A single `if (k >= 0.0f) return;`
 * expands to "if (!c) goto L; goto RET; L:", which jump.c inverts into one
 * `bc1t RET` -- measured: that body is 402 instructions, and every one of
 * them is the ROM's; the only difference is the missing `bc1f` and its nop.
 * For the first branch to survive, something conditional has to stand
 * between it and the `goto RET` when jump.c looks, and by the end it has to
 * be a branch on the same condition code with no compare of its own: a
 * second test of the same comparison, whose compare cse deletes as a no-op
 * (the fcc already holds it) but whose jump it cannot fold (on the
 * fall-through of an FP branch cse records nothing about the fcc).
 * Measured, all else equal:
 *
 *   one test, `if (A) { k = dot; if (k >= 0) return; }`          402 insns, 2 short
 *   one test, `if (A && dot >= 0) return;` (no variable)          402, and the dot in $f0 for $f2
 *   the nested pair below                                         404/404
 *   `if (A && dot >= 0 && dot >= 0) return;` (no variable)        404 insns, 402/404 (dot in $f6)
 *   the result through a flag, `ok = A && B; if (ok) return;`     404 insns, 386: `bc1tl / li 1 / bnez`
 *   an inline predicate returning 1 or 0                          the same as the flag
 *   `while (A && B) return;`                                      387 LCS
 *
 * So the ROM requires a repeated test of the one comparison.  What it cannot
 * show is what the source's second test was, or why it was there: the nested
 * pair below is the spelling that gives the ROM's bytes, not a recovered
 * statement.  It reads like a leftover (a second condition that was once
 * different, or a statement between the two that is gone).  Same class as
 * func_801BB8D4's fourth button (ruled in 2026-12-01), with less of a story:
 * there the dead test completed an enumeration, here it repeats its
 * neighbour.
 *
 * WHAT ELSE THE ROM DECIDED (none of it needs a ruling):
 *
 *  - the two slowdowns are `m = 1.0f; m /= MAX(1.0f, x);`. The ROM sets m
 *    to 1.0f ahead of the compare and divides M by x in the not-less arm
 *    (`mov.s $f20,$f8` / `c.lt.s` / `bc1fl` / `div.s $f20,$f20,$f2`): fold
 *    distributes the division over the MAX's two arms and drops the
 *    division by 1.0f. `m = 1.0f / MAX(1.0f, x)` and the if/else forms put
 *    the constant in the divide (a word long, and dx in $f22 for $f20).
 *    The first takes its x through `k`, the second has the expression in
 *    the macro: with `k` there too the product and its copy swap $f0/$f2.
 *  - `plane` is assigned NULL first (sw $zero,0x60($sp) in the entry block),
 *    and is the first scalar on the frame;
 *  - the zeroed rotation is one chain, w = x = y = z (stores z, y, x, w);
 *  - sqrtf's argument is MAX(0.0f, ...): the clamp's zero lives in $f20
 *    across the NaN call;
 *  - `dx == 0.0f && dz == 0.0f` and `unk04 == 0x14 && len != 0.0f` are the
 *    ROM's two-flags-and-an-`and` (fold makes simple operands
 *    non-short-circuit);
 *  - the multiply in the `beql`'s slot at 0x801B2BBC is hoisted by
 *    fixup_asm's pass 0b (the rule that is in the tool).
 */
void func_801B2B58(Actor *a, f32 dx, f32 dz) {
    Vec3f d;
    Vec3f t;
    Quat q;
    Quat qa;
    Quat qb;
    Plane *plane;
    s32 idx;
    Plat *plat;
    f32 len;
    f32 k;
    f32 m;

    plane = NULL;
    if (a->unk30 == 0.0f) {
        return;
    }
    if (a->unk28 & 0x4000) {
        if (a->unkD8->unk000[0] != NULL) {
            func_801B33A0(a, &plane, &idx);
            if (plane->n.y <= 0.0f) {
                k = a->unk58.x * plane->n.x + a->unk58.y * plane->n.y + a->unk58.z * plane->n.z;
                if (k >= 0.0f) {
                    if (k >= 0.0f) {       /* RULING NEEDED: the repeated test, see above */
                        return;
                    }
                }
            }
            if (a->unkD8->unk054[idx] == 0) {
                plat = a->unkD8->unk178[2];
            } else {
                plat = a->unkD8->unk178[0];
            }
            if (dx == 0.0f && dz == 0.0f) {
                if (a->unkD8 != NULL && a->unkD8->unk178[1] != NULL && (a->unkD8->unk178[1]->unk14 & 0x200)) {
                    d.x = a->unk34.x - a->unk4C.x;
                    d.y = a->unk34.y - a->unk4C.y;
                    d.z = a->unk34.z - a->unk4C.z;
                } else {
                    d.x = a->unk34.x - a->unk40.x;
                    d.y = a->unk34.y - a->unk40.y;
                    d.z = a->unk34.z - a->unk40.z;
                }
            } else {
                d.x = dx;
                d.y = 0.0f;
                d.z = dz;
            }
            if (plat != NULL && (plat->unk14 & 0x200) && plat->unk68 == 0.0f) {
                if (plat->unk2C != NULL) {
                    func_801499A0(&t, &plat->unk5C, &plat->act.unk9C);
                    d.x -= t.x;
                    d.y -= t.y;
                    d.z -= t.z;
                } else {
                    d.x -= plat->unk5C.x;
                    d.y -= plat->unk5C.y;
                    d.z -= plat->unk5C.z;
                }
            }
            k = d.x * plane->n.x + d.y * plane->n.y + d.z * plane->n.z;
            len = sqrtf(MAX(0.0f, d.x * d.x + d.y * d.y + d.z * d.z - k * k));
            if (len != 0.0f) {
                d.x *= 1.0f / len;
                d.y *= 1.0f / len;
                d.z *= 1.0f / len;
                k = D_801ED74C[plane->unk74].unk00 / 3.0f;
                m = 1.0f;
                m /= MAX(1.0f, k);
                len *= m;
                func_80147094(&q.xyz, &plane->n, &d);
                q.w = len / a->unk30;
            } else {
                q.w = q.xyz.x = q.xyz.y = q.xyz.z = 0.0f;
            }
            m = 1.0f;
            m /= MAX(1.0f, (D_801ED74C[plane->unk74].unk00 - 1.0f) * 3.0f);
            if (m == 1.0f) {
                a->unkAC = q;
                return;
            }
            func_80148C3C(&qb, &q);
            func_80148C3C(&qa, &a->unkAC);
            func_80147704(&qa, &qb, m, &q);
            if (len == 0.0f && q.w >= 0.999) {
                q = D_801ED3D0;
            }
            func_801489F0(&a->unkAC, &q);
        } else {
            len = sqrtf(dx * dx + dz * dz);
            a->unkAC.w = len / a->unk30;
            if (len != 0.0f) {
                a->unkAC.xyz.x = dz / len;
                a->unkAC.xyz.y = 0.0f;
                a->unkAC.xyz.z = -dx / len;
            }
        }
    } else {
        len = sqrtf(dx * dx + dz * dz);
        a->unk78.x = func_801496C8(a->unk78.x + len / a->unk30);
        if (len > 0.1 || (a == &D_8029F978 && D_802902D8.unkD4->unk04 == 0x14 && len != 0.0f)) {
            a->unk84.y = func_801496C8(func_80147460(dz, -dx) + 4.712388981);
        }
    }
}

/* Pushes the actor by the platform it rides (the platform's velocity, rotated
 * by a spinning platform's angle) less its own last move, scaled down on soft
 * surfaces.  The divisor is clamped to at least 1 per use: the ROM tests
 * f < 1.0 twice and divides on the false arm each time. */
void func_801B31A8(Actor *a) {
    Plat *p = a->unkD8->unk178[0];
    f32 x;
    f32 z;
    f32 ang;
    f32 vx;
    f32 vz;

    if ((a->unk28 & 0x4000) && a->unkD8->unk000[0] != NULL) {
        func_801B2B58(a, 0.0f, 0.0f);
        return;
    }
    if (p != NULL && (p->unk14 & 0x200) && p->unk68 == 0.0f) {
        if (p->unk2C != NULL) {
            ang = -p->unk2C->unk3C;
            vx = -p->unk5C.x;
            vz = -p->unk5C.z;
            x = cosf(ang) * vx - sinf(ang) * vz;
            z = cosf(ang) * vz + sinf(ang) * vx;
        } else {
            x = -p->unk5C.x;
            z = -p->unk5C.z;
        }
        x -= a->unk40.x - a->unk34.x;
        z -= a->unk40.z - a->unk34.z;
    } else {
        x = a->unk34.x - a->unk40.x;
        z = a->unk34.z - a->unk40.z;
    }
    if (a->unkD8->unk000[0] != NULL && D_801ED74C[a->unkD8->unk000[0]->unk74].unk00 > 1.0f) {
        f32 f = D_801ED74C[a->unkD8->unk000[0]->unk74].unk00 / 2.0f;

        x /= (f < 1.0f) ? 1.0f : f;
        z /= (f < 1.0f) ? 1.0f : f;
    }
    func_801B2B58(a, x, z);
}

/* Picks, of the (up to) four planes the actor touches, the one whose normal
 * points most upward, and says which.
 * The comparison is spelled c-first: with "(*best)->n.y < c->n.y" the two
 * lwc1 come out in the other order and the fcmp operands swap, 23/26.
 * It used to take views of its own (`ObjB`, `Cand`) of the actor and the
 * plane; the same bytes off Actor.unkD8 and the plane's normal. */
void func_801B33A0(Actor *o, Plane **best, s32 *bestIdx) {
    s32 i;

    *best = o->unkD8->unk000[0];
    *bestIdx = 0;
    for (i = 1; i < 4; i++) {
        Plane *c = o->unkD8->unk000[i];

        if (c != NULL) {
            if (c->n.y > (*best)->n.y) {
                *best = c;
                *bestIdx = i;
            }
        }
    }
}

/* The cases are in the ROM's body order (6, 1, 3), which is source order;
 * the zeroing chains store innermost first, as the ROM does (unk058[0].unk1C before
 * unk058[0].unk18, z before y before x). */
void func_801B3408(void) {
    s32 i;

    D_8029F978.unkD8->unk058[0].unk18 = D_8029F978.unkD8->unk058[0].unk1C = 0.0f;
    D_8029F978.unk26 = 0;
    D_8029F978.unkBC.x = D_8029F978.unkBC.y = D_8029F978.unkBC.z = 0.0f;
    switch (D_8029F468.unk1F) {
    case 6:
        func_80178134(0x8A, &D_8029F978.unk34, 100, 128);
        func_801B362C(&D_8029F978, D_8029FA60, 10, 1.0f);
        break;
    case 1:
        func_80178134(0x13A, &D_8029F978.unk34, 100, 128);
        func_801B362C(&D_8029F978, D_8029FA60, 10, 1.2f);
        break;
    case 3:
        func_80178134(0x8A, &D_8029F978.unk34, 100, 150);
        func_801B362C(&D_8029F978, D_8029FA60, 8, 0.8f);
        break;
    }
    func_801B101C(30);
    D_8029F978.unk28 &= ~0x10;
    for (i = 0; i < 4; i++) {
        D_8029F978.unkD8->unk000[i] = NULL;
    }
    D_8029F978.unkD8->unk188 = 0;
    D_8029F468.unk1E = 2;
    D_8029F468.unk160 = 0;
    func_801785E0(D_8028FBD8.unk574, 0x114, 100, &D_802902D8.unk34, 0x8C);
}

/* Throws n particles out of the actor in a ring: each one starts at the
 * actor, flies up and out at a random height, turned about y by a step of
 * 2pi/n from pi with a little jitter, and is scaled by `speed`.  The mode-6
 * test is inverted against intuition but is the ROM's: the non-player case
 * and mode 6 both get 100. */
void func_801B362C(Actor *a, struct ActSkel *model, s32 n, f32 speed);
void func_8018D39C(s32 arg0);
void func_801B2B58(Actor *a, f32 b, f32 c);
void func_801B3408(void);
void func_801B0DDC(void);
void func_801B3EF4(f32 arg0, f32 arg1, f32 arg2);
int sprintf(char *dst, const char *fmt, ...);
s32 func_80139CA0(char *name);
void func_801489F0(Quat *dst, Quat *src);

#define ABS(x) ((x) > 0.0f ? (x) : -(x))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

void func_801B362C(Actor *a, struct ActSkel *model, s32 n, f32 speed) {
    s32 i;
    f32 step;
    f32 ang;
    Pcl *p;
    Vec3f dir;
    Vec3f pos;

    step = 6.283185308 / n;
    ang = 3.1415927f;
    for (i = 0; i < n; i++) {
        pos = a->unk34;
        dir.x = 0.0f;
        dir.y = func_80147000(8) + 10;
        dir.z = func_80147000(6) + 5;
        dir.x *= 0.7;
        dir.y *= 0.7;
        dir.z *= 0.7;
        func_801490AC(&dir, &dir, ang + (func_80147000(11) - 5) / 20.0f);
        ang += step;
        p = func_801B66D4(4, &pos, &dir, 0, 0);
        if (p != NULL) {
            p->act.unkC8 = model;
            p->act.unk24 = p->unkE6 -= 4;
            p->act.unk70 = 0.92f;
            p->act.unk28 = (p->act.unk28 | 0x12000) & ~0x10;
            p->act.unkBC.x *= (func_80147000(6) + 6) / 35.0f * speed;
            p->act.unkBC.y *= (func_80147000(6) + 6) / 35.0f * speed;
            p->act.unkBC.z *= (func_80147000(6) + 6) / 35.0f * speed;
            if (a == &D_8029F978 && D_8029F468.unk1F != 6) {
                p->act.unk26 = 0xFF;
            } else {
                p->act.unk26 = 100;
            }
            p->act.unk90[0] = func_80147000(10) / 5.0f;
            p->act.unk90[1] = func_80147000(10) / 5.0f;
        }
    }
}

/* The clamp is a ternary INSIDE the assignment, not "if (v >= 16) v = 15;"
 * before it.  The ROM fills the clamp branch's delay slot with the third
 * access's address computation (addu $a2,$v1,$a3), which means that
 * computation is in the block ahead of the branch.  A separate if-statement
 * splits the block, leaves the address computation behind the merge label,
 * and reorg annuls the "v = 15" into a beql instead: 17/44 flat, 24/44 LCS.
 * With the ternary the target address is expanded before the COND_EXPR and
 * the whole function matches. */
void func_801B392C(s32 arg0) {
    s32 j;
    s32 i;

    for (j = 0; j < 16; j++) {
        for (i = 0; i < 16; i++) {
            s32 k = i * 16 + j;
            s32 v;

            D_8029F440[arg0]->cells[k] = D_8029F440[arg0]->cells[k] & 0xF;
            v = (D_8029F440[D_8029F468.unk1F]->cells[k] & 0xF) + 1;
            D_8029F440[arg0]->cells[k] =
                D_8029F440[arg0]->cells[k] + ((v < 16 ? v : 15) << 4);
        }
    }
}

/* The arguments are ints: neither index is extended before it is scaled
 * (0x801B3A08, 0x801B3A10), where s8 parameters are re-extended at every use.
 * The 0.99 test branches straight to the blend loop and the 2.0 test guards
 * only the copy loop. The blend is assigned back into `c0`: the ROM keeps the
 * result in the register that held the first pixel. */
void func_801B39DC(s32 arg0, s32 arg1, f32 arg2) {
    s32 i;
    s32 j;

    for (i = 0; i < 16; i++) {
        if (arg2 >= 0.99) {
            if (arg2 <= 2.0f) {
                for (j = 1; j < 16; j++) {
                    D_8029F440[arg0]->unk20[j * 16 + i] = D_8029F440[arg0]->unk20[i];
                }
            }
        } else {
            for (j = 1; j < 16; j++) {
                u16 c0 = D_8029F440[arg0]->unk20[i];
                u16 c1 = D_8029F440[arg1]->unk20[j - 1];
                f32 r = (c0 >> 11) * arg2 + (c1 >> 11) * (1.0f - arg2);
                f32 g = ((c0 & 0x7C0) >> 6) * arg2 + ((c1 & 0x7C0) >> 6) * (1.0f - arg2);
                f32 b = ((c0 & 0x3E) >> 1) * arg2 + ((c1 & 0x3E) >> 1) * (1.0f - arg2);

                c0 = (((s32)r << 11) + ((s32)g << 6) + ((s32)b << 1)) | 1;
                D_8029F440[arg0]->unk20[j * 16 + i] = c0;
            }
        }
    }
}

/* Runs the swap when exactly one of arg0 and the current mode is 6.  `old` is
 * s32, not s8: the ROM's `lb` already sign-extends and stores the result
 * straight into the s32 at 0x8029F588 (unk120), whereas an s8 local costs an lbu plus
 * an sll/sra pair to widen it again.
 *
 * D_8029F5CC is genuinely a bare scalar, and here that is measurable rather
 * than assumed: it is read and written in one basic block, and the ROM keeps
 * the folded lui/lw and lui/sw form instead of materialising the address. It
 * is D_8029F468's first byte past its end (+0x164), so this is what bounds
 * that object.
 *
 * The new mode goes to func_801B39DC as D_8029F487, read back after the
 * store, as func_801AEE04 passes it at both its calls: the ROM narrows it at
 * the call (sll/sra 24 at 0x801B3C68), and func_801B39DC takes ints. */
void func_801B3BB8(s32 arg0) {
    s32 i;
    s32 old;

    if ((arg0 == 6 && D_8029F487 != arg0) || (D_8029F487 == 6 && arg0 != 6)) {
        s32 t = D_8029F5CC;

        D_8029F5CC = D_8029F978.unkC8;
        D_8029F978.unkC8 = t;
        func_8015CB44(&D_8029F978);
        func_8015C840(&D_8029F978);
    }
    for (i = 1; i < 7; i++) {
        if (i != arg0) {
            /* the fifteen words from D_80290188[5] (code_801A8E30.c's
             * func_801ADFC8 walks them), entries 7..12 here */
            D_80290188[i + 11] = 0;
        }
    }
    old = D_8029F487;
    D_8029F468.unk11C = 0;
    D_8029F487 = arg0;
    D_8029F468.unk120 = old;
    func_801B39DC(D_8029F487, old, 0);
}

/* The two timer stores being members of one object is what puts the
 * D_8029F468.unk15C store into the two idle cycles of the mode load's latency,
 * where the ROM has it.  As two separate globals they do not conflict, sched1
 * sinks the store past the table load, and seven source orderings all come
 * out 40/46.  The merge was forced independently by func_801B13CC. */
void func_801B3CA8(void) {
    func_80178134(0xB0, &D_8029F978.unk34, 100, 128);
    D_8029F468.unk15C = 0.0f;
    func_8018C700(D_801F1A98[D_8029F468.unk1F], -1);
    /* The ROM copies three floats here as one aggregate (three lw/sw) and
     * stores the fourth separately: an axis and an angle (func_80148C3C
     * takes them as such). This is one of the sites that gave Quat its
     * Vec3f first member (include/structs.h). */
    D_8029F978.unkAC.xyz = D_801ED3E0.xyz;
    D_8029F468.unk160 = -20;
    D_8029F978.unkAC.w = 2.0f;
    func_801B7764(&D_8029F978.unk34, 5, 0x13);
}

void func_801B3D60(void) {
    s32 i;

    for (i = 0; i < D_8029F468.unk161; i++) {
        D_8029F5D8[i].unk34 = D_8029F978.unk34;
        D_8029F5D8[i].unkBC = D_8029F978.unkBC;
        D_8029F5D8[i].unkBC.x += D_801F1A90;
        D_8029F5D8[i].unkBC.y += D_801F1A90;
        D_8029F5D8[i].unkBC.z += D_801F1A90;
        func_801488C0(&D_8029F5D8[i].unk9C, &D_8029F978.unk9C, &D_8029F5D8[i].unkAC);
        *D_8029F5D8[i].unkD4 = *D_8029F978.unkD4;
    }
}

/* Advances the spawn cursor (Actor.unk0D8) toward the per-mode target distance
 * and fires two one-shot events.
 *
 * SPELLINGS forced by the ROM (both are this file's standing oracles):
 *  - the cursor is Actor.unk0D8, not a bare `Spawn *` -- see the note at its
 *    declaration; the member form reloads the pointer per statement (71/71), the
 *    scalar form hoists one load (35/71).
 *  - the mode is D_8029F468.unk1F, not the bare s8 D_8029F487: the member access
 *    register-izes its address into the callee-saved $s0 (la $s0,D_8029F468+0x1F)
 *    because the two reads straddle the call, which the bare scalar does not do.
 *  - the compare is written cursor-first (unk058[0].unk18 > rank+0.7); the other order
 *    swaps the two cvt.d.s operands and the c.lt.d register pair.
 *
 * ARGUMENTS.  (f32 arg0, f32 arg1, f32 arg2): arg0/arg1 arrive in $f12/$f14 as
 * the first two FP args, and arg2 -- the third FP arg -- has no FP arg register
 * left under o32 so it comes in the GPR $a2 and is moved into $f22 with mtc1.
 * arg1 and arg2 are live across the func_801B362C call, which is why cc1 holds
 * them in the callee-saved $f20/$f22; arg0 is only forwarded to the call (as
 * $a3 via mfc1) so it never needs saving.
 *
 * THE 0.7 IS A DOUBLE.  The first comparison is done in double precision: the
 * ROM cvt.d.s both sides and adds the double literal 0.7 (0x3FE666666666666...,
 * pooled at 0x8010BAAC, 4 mod 8), written as the ordinary double literal it
 * was: fixup_asm pools it unaligned behind func_801B3CA8's 2.0f, where the
 * ROM has it.
 *
 * The second comparison is single precision (c.le.s): the per-mode threshold is
 * compared against the cursor's own unk058[0].unk1C with no conversion. */
void func_801B3EF4(f32 arg0, f32 arg1, f32 arg2) {
    if ((f64) D_8029F978.unkD8->unk058[0].unk18 > (f64) D_801ED938[D_8029F468.unk1F].unk00 + 0.7) {
        func_801B362C(&D_8029F978, D_8029F460, 8, arg0);
    }
    D_8029F978.unkD8->unk058[0].unk1C -= arg1;
    D_8029F978.unkD8->unk058[0].unk18 -= arg2;
    if (D_8029F978.unkD8->unk058[0].unk1C <= D_801ED938[D_8029F468.unk1F].unk00) {
        func_8018D39C(0xB);
    }
}
