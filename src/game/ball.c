/*
 * ball.c -- vram 0x801AE510-0x801B4010, 29 functions, 23296 bytes.
 *
 * Object 10 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 46, ROM 0xC570..0xCAC0
 * (vram 0x8010B570..0x8010BAC0).  notes/TU_MAP.md's stamp oracle says a
 * file's literals begin at its "$Revision:" pair + 0x24, and
 * 0x8010B594 is referenced by ballInit -- the first
 * rodata-referencing function of this text range.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.
 *
 * LOWER SEAM 0x801AE510.  FILL -- 00000800 00000700 at 0x801AE508.
 *
 * UPPER SEAM 0x801B4010.  FLUSH, AND THE ONE BET IN THIS CARVE. See the note below.
 *
 * WHY FOURTEEN.  Fourteen rcsid runs sit between light.c's (run 36) and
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
 * RODATA IS NOW OWNED.  Run 46 is declared as a ".rodata, ball.c"
 * subsegment in glover.yaml, so this object emits its own pool: a function
 * here writes its floating constants as ORDINARY C LITERALS and fixup_asm
 * appends them to the function's pool in first-use order with no alignment,
 * exactly as the period assembler did.  Never as an extern and never as a
 * const global -- that makes the constant a MEM instead of a CONST_DOUBLE and
 * moves it to a different callee-saved FP register.  ballPushSpeed's jump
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
 * functions in the two objects load one.  See src/game/bullet.c's header and
 * notes/MAIN1F_CARVE.md for the mechanism and the traps.
 */
/*
 * THE ONE BET IN THIS CARVE -- 0x801B4010 vs 0x801B4030.
 *
 * Run 46's last referencing function is ballShrink and run 47's first is
 * waterActorUpdate, which is 8 mod 16 and so cannot be an object start.  The
 * 16-byte-aligned function starts in the window are exactly two,
 * waterListInit and waterAdd, and there is no fill at either: both are
 * flush.  check_boundaries.py reports SLOT for 0x801B4010.
 *
 * 0x801B4010 is chosen on the structure of the two functions.  They are the
 * init and the insert of one doubly-linked registry: waterListInit zeroes the
 * count at D_8029928C and points both gWaters and D_80299254 at the
 * sentinel, waterAdd increments that count and links a node in.  The
 * same init/insert pair opens object 1 of this very carve -- windListInit
 * (init of D_8029924C, setting D_80299244 and D_80299248) followed
 * immediately by windAdd (insert) -- at the head of the object, and
 * that object's head is record-proved by "@streamb".  Below the window,
 * ballShrink is called only from 0x801AECB4, 0x801AED4C, 0x801AFB30 and
 * 0x801AFB68, every one of them inside ball.c, so the cut cannot go
 * any lower.
 *
 * WHAT WAS TRIED AND DID NOT SETTLE IT.  D_8029928C is referenced by both
 * candidates and by freeLevel2 outside; gWaters by waterAdd and
 * three functions higher in water.c, but also by func_801AC2F4 and
 * bulletUpdateAll in bullet.c and by two functions outside main1f.  Those
 * are .bss globals, so crossing an object seam proves nothing about it --
 * unlike a rodata literal.  The member-vs-scalar codegen oracle that settled
 * screen.c cannot speak here either: waterAdd reaches gWaters
 * both as -0x3C($v1) off a D_8029928C base and as a bare %lo, and for a
 * member at offset 0 those two spellings assemble to identical bytes.
 * waterListInit's five callers are all in the `main` subsegment, so it is
 * non-static either way.
 *
 * WHY THE BET IS CHEAP.  Neither waterListInit nor waterAdd references
 * any rodata, so whichever way it falls the rodata ownership of both objects
 * is unchanged and no other function's spelling is affected.  The cost of
 * being wrong is one 0x20-byte function sitting in the wrong file.  If a
 * contradiction ever shows up in ball.c or water.c, come here
 * first.
 */

#include "common.h"
#include "types.h"
#include "actor.h"
#include "anim.h"
#include "ball.h"
#include "bullet.h"
#include "camera.h"
#include "cheat.h"
#include "collect.h"
#include "collide.h"
#include "debug.h"
#include "draw.h"
#include "game.h"
#include "input.h"
#include "landload.h"
#include "light.h"
#include "maths.h"
#include "menu.h"
#include "nme.h"
#include "nmeai.h"
#include "nmetype.h"
#include "objbank.h"
#include "particle.h"
#include "platform.h"
#include "player.h"
#include "records.h"
#include "savegame.h"
#include "screen.h"
#include "shadow.h"
#include "sound.h"
#include "texbank.h"
#include "text.h"
#include "wind.h"

/* THIS OBJECT'S UNINITIALISED GLOBALS: its .bss, vram [0x8029F430,
 * 0x8029FA64), in the order include/ball.h first declares them (one
 * run in address order; the Makefile's COMM_IN_ORDER keeps it). The ball's
 * state. Three gaps, at 0x8029F464, 0x8029F5D4 and 0x8029F974, are the
 * global ladder's padding ahead of an object of 8 bytes or more (the BallState,
 * the Actor array, the Actor); there is nothing else unreferenced inside
 * (notes/DATA_HIGH_EXTENTS.md).
 *
 * The hold height and its target (see below, ahead of playerScaleSize's
 * users), then the three model records of the ball kinds ("gball" et al.,
 * dlRelocate) and the textures of its seven looks, indexed by kind
 * (gBallTextures[0..6], bound by ballInit; game.c names [6] as
 * D_8029F458, an offset in linker_scripts/hardcoded_syms.txt). */
f32 gBallHoldOffset;
f32 gBallHoldTarget;
s32 *D_8029F438;
struct ActSkel *D_8029F43C;
Texture *gBallTextures[7];
s32 *D_8029F45C;
struct ActSkel *D_8029F460;
BallState gBallState;
struct ActSkel *D_8029F5CC;
s32 *D_8029F5D0;
/* Four actors: 0x8029F5D8 + 4 * 0xE4 is 0x8029F968, the next variable. */
Actor gBallHitMarks[4];
s32 *D_8029F968;
s32 *D_8029F96C;
struct ActSkel *D_8029F970;
/* The ball. */
Actor gBall;
s32 *D_8029FA5C;
struct ActSkel *D_8029FA60;

struct ActCol;

/* 0x8029F46C..0x8029F487 is ONE object, and that is a codegen result rather
 * than an inference from adjacency.  ballRelease stores into +0x1A, +0x00,
 * +0x04 (a 12-byte copy) and +0x12 in that order, with the 12-byte copy sitting
 * BETWEEN the two scalar stores and the s16 store.  Declared as four separate
 * globals, sched1 pulls all three scalar stores past the copy to the end of the
 * block and every one of six source orderings comes out the same way -- gcc
 * 2.7's output_dependence tests aliasing, so stores to distinct SYMBOL_REFs are
 * free to reorder.  Declared as members of one object they stay put. */

/* (The first of the two was `Hud D_8028FAC8`, now members unk100/unk108 of
 * the camera object, include/camera.h.  The second was `Timers D_8029F5C4`,
 * now members unk15C/unk160 of gBallState.)
 * Both of these are objects rather than bare scalars, and func_801B13CC
 * settles it by instruction count: it reads and writes each one, and the ROM
 * materialises the address into a register (`la` then 0($r)), which
 * MATCHING_GUIDE.md's table says a bare scalar never does -- a bare scalar
 * emits lui/lw for the read and lui/sw for the write every time.  For the
 * timer the difference is not even cosmetic: with the address in a
 * register the `gBallState.unk160 = 0` store is ONE instruction, so reorg can
 * annul it into the ROM's `bgtzl` delay slot; as a bare scalar it is two, the
 * slot cannot be filled, and the function comes out a word long. */



/* The surface an actor stands on, as src/game/input.c has it: a material
 * byte at +0x74 indexing gSurfTypes. */
typedef struct ObjPlane {
    /* 0x00 */ Vec3f n;             /* the plane's normal (src/game/platform.c): actorTopPlane
                                     * compares .y, lwc1 0x4 at 0x801B33D0 */
    /* 0x0C */ u8 pad0C[0x68];
    /* 0x74 */ u8 surf;
} Plane;

/* One row of the surface-material table at 0x801ED74C, stride 0x1C, as
 * src/game/input.c declares it (only unk00 is read here). */

/* gActBehRadius is an array of fixed 0x50-byte records; only the f32 at offset 0
 * is read here (the per-mode threshold distance).  The stride is a recovery:
 * ballShrink forms the element address as mode*0x50 via the
 * sll2/addu/sll4 chain cc1 strength-reduces *80 into, which an array of
 * 0x50-byte structs reproduces exactly. */
typedef struct Rank {
    /* 0x00 */ f32 sphereRadius;
    /* 0x04 */ u8 unk04[0x4C];
} Rank;

typedef struct Mode {
    /* 0x00 */ u8 unk00[4];
    /* 0x04 */ s16 unk04;
} Mode;

extern Quat D_8029FA14;
/* FREE-STANDING EXCEPTION (notes/reconcile/EXCEPTIONS.md). 0x8029F487 is
 * gBallState.kind, and every other function of this file reads it as that
 * member (it was `Party.mode` here). ballSetKind does not match with the
 * member, measured twice, the second time with every access in the file
 * going through gBallState: the ROM reads and writes the byte there with
 * four separate absolute accesses (lui/lb %lo three times, lui $at/sb once),
 * which is what a scalar global gives; as a member cc1 forms the address
 * once (`la $v0,gBallState+31`) and uses 0($v0) for the last load and the
 * store. Same length, 52 of 60 words equal in place: the load takes a word
 * more, the store a word fewer, and the words between sit one later. Four
 * spellings measured (notes/reconcile/EXCEPTIONS.md has the table):
 * `gBallState.kind` 52/60; `(&gBallState)->unk1F` 52/60, the same bytes;
 * the byte read into a local once and written back 33/60; a pointer local
 * to the member 12/60. So in that one function the
 * original did not reach the byte as a member of this object as declared
 * here; what it did instead (a second symbol, an accessor, a copy) the ROM
 * does not say. */
extern s8 gBallKind;
extern Rank gActBehRadius[];

/* THIS OBJECT'S INITIALISED GLOBALS: its .data, vram [0x801F1A90,
 * 0x801F1AF8), DEFINED here in the ROM's order (glover.yaml;
 * notes/DATA_HIGH_EXTENTS.md has the extent's evidence, notes/STITCH_FREE.md
 * the rules). The order of these lines is the layout; the two bytes at
 * 0x801F1AA6 are cc1's `.align 2` ahead of an array.
 *
 * The ball's squash and the value it moves a quarter of the way to
 * (ballUpdate); src/game/input.c sets the second for the look-around
 * view. include/ball.h declares gHitMarkScaleTarget and gBallKindPotion. */
static f32 sHitMarkScale = 0.003f;
f32 gHitMarkScaleTarget = 0.003f;
/* Per ball kind (gBallState.kind); src/game/player.c copies an element
 * into two power-up timers. Six: the next symbol is twelve bytes on. */
s16 gBallKindPotion[6] = { 7, 9, -1, 12, -1, -1 };
/* ballUpdate sets it to 8 or -1. */
static s16 D_801F1AA4 = -1;
/* Two more per-kind tables, read by ballUpdate (added into the rolling
 * sound's unk10 from the first, a volume factor out of 256 from the second). Eight
 * each by their extent; the last element of each is zero and whether it is
 * an element or the two bytes of alignment ahead of the next array the ROM
 * cannot say. */
static s16 sRollPitch[8] = { 60, -30, 70, 90, 28, 30, 28, 0 };
static s16 sRollVolume[8] = { 0x14C, 0x1400, 0x14C, 0x100, 0, 0x100, 0, 0 };
/* The ball's tuning, all read by ballUpdate: the growth per frame (0.05,
 * or 0.2 when ballUpdate sets it), the shrink divisor, the frames a
 * change of look runs, the period of the circling particle's spin. */
static f32 sGrowStep = 0.05f;
static f32 sGrowthScale = 1.0f;
static f32 sLookBlendFrames = 20.0f;
static f32 sSparkleTurnDiv = 2.0f;
/* The periods of the three colour channels of the circling particle. An
 * array of three and not three scalars: with three scalars the loads for
 * the first sineWave are scheduled above the four `sh` stores through
 * the particle and the last store lands in the call's delay slot; as
 * elements of one array they stay behind the stores, as in the ROM
 * (0x801AF4B8..0x801AF4E4).
 * RULING NEEDED: in form this is the contract's "declaring a scalar as an
 * array", the same question as D_8028FBB0[2] in include/player.h.  What
 * the ROM shows is that the three loads are scheduled as an aggregate's
 * members are (as three scalars the function is 2032 of 2038 by LCS, the
 * same length).  What it does not show is the aggregate's extent: that it
 * is these three floats is read from their use, one per colour channel.
 * LARGER STRUCT? Checked 2026-12-09 (notes/BLANKET_REVISIT.md): the ROM
 * cannot show one. As a Vec3f the function is byte-exact, and so is the
 * whole run sGrowStep..sPowerUpBobPeriod (the ball's other tuning words, all read
 * only by this function) declared as ONE struct with these three as a member
 * -- linked, `make verify` identical. As three scalars it is not. So an
 * aggregate is required and its extent is free between the three and the
 * whole run; the data shows no record (the run is scalars and the two s16
 * tables sRollPitch/sRollVolume, each with its own symbol in every
 * reference), and the values (2.1, 4.1, 6.1) are one set, used by index. */
static f32 sSparklePeriods[3] = { 2.1f, 4.1f, 6.1f };
static s32 sPowerUpBobPeriod = 3;
/* The factor playerEaseToPushSpot eases (the first) toward the second. */
static f32 sPushEase = 0.3f;
static f32 sPushEaseTarget = 0.3f;
/* How far the ball is held above (or sunk below) the hand: sBallHoldHeight is
 * the full hold height, lower with the power-up gPlayerStats[9]; each frame
 * the hold moves at most sBallHoldStep either way. */
static f32 sBallHoldHeight = 16.5f;
static f32 sBallHoldStep = 6.0f;

static s32 ballPushSpot(Vec3f *target, Vec3f *ahead);
f32 sinf(f32 x);
f32 cosf(f32 x);
void powerUpStart(s16 arg0, s32 arg1);
void pclBurst(Vec3f *arg0, s32 arg1, s32 arg2);
void powerUpEnd(s32 arg0);
static void ballShrink(f32 pieceSpeed, f32 targetStep, f32 radiusStep);
int sprintf(char *dst, const char *fmt, ...);
s32 crcString(char *name);
void quatToAxisAngle(Quat *dst, Quat *src);

#define ABS(x) ((x) > 0.0f ? (x) : -(x))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

/* THE HEAD OF THIS OBJECT'S OWN .rodata RUN (rcsid run 46, ROM
 * 0xC570..0xCAC0): the unreferenced 0x24-byte "$Revision:" pair every source
 * file in this ROM emits, written as the two `#ident` lines it came from. cc1
 * puts them at the head of .rdata, unlabelled and unaligned
 * (src/game/input.c has the measurement, notes/STITCH_FREE.md the recipe);
 * they have to stay ahead of everything in this file that emits rodata, and
 * the first unit that does must be C: asm_processor splices a pragma's .s in
 * AHEAD of what cc1 wrote, so with ballInit still a pragma the pair
 * landed behind its strings and the object came out 8 bytes long (tried).
 * Everything below is in ascending rodata order -- within an owned block the
 * order of the units in this .c IS the order of the bytes. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* Sets the ball up for a level: its kind from the save slot's difficulty
 * byte, the four trail actors unlinked and given their starting
 * orientations (each an axis and an angle, normalised and turned into a
 * quaternion), the seven ball textures bound, then the ball's actor itself
 * -- behaviour, radius 180 * gPlayerSizeScale, the three extra collision spheres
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
void ballInit(void) {
    char name[0x20];
    Quat q;
    s32 i;

    if (gSaveSlots[gSaveSlotIndex].unk11 == 0) {
        gBallState.maxHits = 4;
    } else if (gSaveSlots[gSaveSlotIndex].unk11 == 1) {
        gBallState.maxHits = 3;
    } else {
        gBallState.maxHits = 2;
    }
    for (i = 0; i < 4; i++) {
        actorUnlink(&gBallHitMarks[i]);
    }
    gBallState.hits = 0;
    gBallHitMarks[0].spin.xyz.x = 0.201828f;
    gBallHitMarks[0].spin.xyz.y = -0.235466f;
    gBallHitMarks[0].spin.xyz.z = -0.235466f;
    gBallHitMarks[0].spin.w = 0.921074f;
    gBallHitMarks[1].spin.xyz.x = -0.409999f;
    gBallHitMarks[1].spin.xyz.y = 0.0585713f;
    gBallHitMarks[1].spin.xyz.z = -0.585713f;
    gBallHitMarks[1].spin.w = 0.696714f;
    gBallHitMarks[2].spin.xyz.x = 0.412968f;
    gBallHitMarks[2].spin.xyz.y = 0.132924f;
    gBallHitMarks[2].spin.xyz.z = 0.825935f;
    gBallHitMarks[2].spin.w = 0.360027f;
    gBallHitMarks[3].spin.xyz.x = -0.308204f;
    gBallHitMarks[3].spin.xyz.y = 0.0f;
    gBallHitMarks[3].spin.xyz.z = 0.308204f;
    gBallHitMarks[3].spin.w = 0.900012f;
    for (i = 0; i < 4; i++) {
        quatToAxisAngle(&q, &gBallHitMarks[i].spin);
        vec3Normalize(&q.xyz);
        axisAngleToQuat(&gBallHitMarks[i].spin, &q);
    }
    sprintf(name, "newball2.bmp");
    texFind((void **)&gBallTextures[0], crcString(name), 1);
    sprintf(name, "bowling.bmp");
    texFind((void **)&gBallTextures[1], crcString(name), 1);
    sprintf(name, "power.bmp");
    texFind((void **)&gBallTextures[2], crcString(name), 1);
    sprintf(name, "beach.bmp");
    texFind((void **)&gBallTextures[4], crcString(name), 1);
    sprintf(name, "bearing.bmp");
    texFind((void **)&gBallTextures[3], crcString(name), 1);
    sprintf(name, "snow2.bmp");
    texFind((void **)&gBallTextures[5], crcString(name), 1);
    sprintf(name, "cball.bmp");
    texFind((void **)&gBallTextures[6], crcString(name), 1);
    gBall.beh = gActBeh;
    gBall.damping = gBall.beh->damping;
    gBall.kind = ACTOR_KIND_BALL;
    gBall.flags = 0x60493D;
    gBall.pos.x = 10.0f;
    gBall.col->spheres[0].unk18 = gBall.col->spheres[0].unk1C = gPlayerSizeScale * 9.0 / 0.05;
    gBall.col->spheres[1].unk18 = gBall.col->spheres[1].unk1C = 4.0f;
    gBall.col->spheres[1].unk00.y = 7.5f;
    gBall.col->spheres[1].unk1C = 5.6f;
    D_80297940[0].vel = gBall.col->spheres[1].unk00;
    gBall.col->spheres[2].unk18 = gBall.col->spheres[2].unk1C = 4.0f;
    gBall.col->spheres[2].unk00.x = 4.0f;
    gBall.col->spheres[2].unk00.y = -2.0f;
    gBall.col->spheres[2].unk00.z = 3.0f;
    gBall.col->spheres[2].unk1C = 5.7f;
    D_80297940[1].vel = gBall.col->spheres[2].unk00;
    gBall.col->spheres[3].unk18 = gBall.col->spheres[3].unk1C = 4.0f;
    gBall.col->spheres[3].unk00.x = -2.0f;
    gBall.col->spheres[3].unk00.y = 0.0f;
    gBall.col->spheres[3].unk00.z = -5.5f;
    gBall.col->spheres[3].unk1C = 6.5f;
    D_80297940[2].vel = gBall.col->spheres[3].unk00;
    gBall.col->unk18B = 1;
    gBall.shadow->size = gBall.col->spheres[0].unk18 * 0.85;
    gBall.shadow->groundDist = -1.0f;
    gBall.unk22 = 1;
    gBallState.state = BALL_STATE_FREE;
    gBallState.holder = 0;
    gBallState.growth = 0.0f;
    gBallState.unk104 = 0;
    gBallState.unk160 = 0;
    actorUpdateRadius(&gBall);
    gBall.alpha = 100;
    gBall.vel.x = gBall.vel.y = gBall.vel.z = 0.0f;
    if (gGameState[0].level >= 0x2E) {
        gBall.flags = 0;
    }
    gBall.owner = NULL;
}

void func_801AEB0C(void *frames) {
    s32 i;

    for (i = 0; i < 3; i++) {
        actorLink(&D_80297940[i]);
    }
    gBallState.unk104 = frames;
    gBallState.unk108 = 0.0f;
    gBall.col->unk18B = 4;
    *D_8029F438 = gTexRestart->pixels;
    *D_8029F96C = gTexRestart->palette;
    *D_8029F45C = gTexRestart->pixels;
    *D_8029FA5C = gTexRestart->palette;
    *D_8029F968 = gTexRestart->pixels;
    *D_8029F5D0 = gTexRestart->palette;
}

/* The timer test and the distance test are one `&&`: when the distance test
 * fails the ROM falls into the mode block (bc1f to 0x801AECC4), and that block
 * tests the timer again (0x801AED1C), which an if/else on the timer would make
 * dead. */
void ballHit(void) {
    if (gBallState.hitGrace == 0) {
        if (gBallState.growth != 0.0f
            && gBall.col->spheres[0].unk18 > gActBehRadius[gBallState.kind].sphereRadius + 0.7) {
            ballShrink(1.0f, 3.0f, 1.5f);
        } else if (gBallState.kind != 1 && gBallState.kind != 3) {
            if (gBallState.hits == gBallState.maxHits || gBallState.kind == 6) {
                ballDestroy();
            } else {
                if (gBallState.growth != 0.0f) {
                    ballShrink(1.0f, 3.0f, 1.5f);
                }
                sfxPlayAt(0x8B, &gBall.pos, 100, 128);
                actorLink(&gBallHitMarks[gBallState.hits++]);
                gBallState.hitGrace = 60;
                if (playerHoldsBall() != 0) {
                    playerSetState(9);
                }
                sfxSlotStart(&gBallState.sfx[1], 0x5B, 100, &gBall.pos, 0xA0);
            }
        }
    }
}

void playerLoseLife(void);
f32 sqrtf(f32 x);

#define CLAMP(x, lo, hi) MIN(MAX(lo, x), hi)
/* A vector copied through two addresses, as the header's vector macros take
 * theirs (src/game/nmetype.c and src/game/cameo.c have the same macro).
 * Required at 0x801B0108: see ballUpdate. */
#define VCOPY(d, s) { *(d) = *(s); }

/* The ball's frame, in the order it runs:
 *  - the squash sHitMarkScale moves a quarter of the way to gHitMarkScaleTarget;
 *  - while a trail actor has just been shed (unk162 frames left) the ball
 *    throws a puff off the last one and is pushed back by it, with sparks on
 *    a behaviour that has them, and sound slot 1 follows the count;
 *  - the rolling sound (slot 0): its volume from the speed over gravity and
 *    its pitch from the ball's kind while the ball is on something, faded
 *    out by 30 a frame otherwise;
 *  - unk160 > 0 sheds a circling particle whose colour cycles; a negative
 *    one counts up to zero;
 *  - the change of look runs for sLookBlendFrames frames (ballBlendPalette), unk11C
 *    counting them;
 *  - with D_801EFCFC set the ball is taken out of play and, without
 *    D_801EFCF8, parked at gBallStart, which ends the frame;
 *  - on a surface of material 10 or 11, moving faster than 3 across it, the
 *    ball starts to grow (powerUpStart) or, once growing, its target radius
 *    rises by sGrowStep a frame to 18 (40 in level 0x1C); while it is grown
 *    the look and the behaviour follow the radius, and it pops
 *    (ballShrink) on flag 8 or a hard knock, and in level 0x1C outside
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
 *    scatters pieces every fourth frame of unk00, and playerLoseLife ends it.
 *
 * What the ROM fixes that is not obvious:
 *  - THE VECTOR MACROS, at five places, each required. `&obj.member` is a sum
 *    under this cc1 (c-typeck.c builds base + offset for the address of a
 *    member), so `(&obj.vec)->y` is not folded back to `obj.vec.y`: the
 *    vector's address goes into a register and the component is an offset
 *    from it. That is what the ROM has, and include/maths.h has the
 *    macros and the other files that need them.
 *      . The speed clamp, VSCALE(&gBall.vel, MAX(0.9, maxSpeed / speed)),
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
 *      . VCOPY, VSCALE and the address handed to vec3RotateQuat in the hands'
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
 *    are byte-identical); it is the spelling src/game/game.c uses for
 *    the same vector.
 *  - `maxSpeed` is a variable: the ROM loads the 0.6f once (0x801B08E8) and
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
 *  - randInt's argument at 0x801B0C08 is converted float to UNSIGNED
 *    (the 2^31 compare). It is a cast here; the parameter being unsigned
 *    would do the same.
 *  - the frame has 0x40 bytes between `w` and the saved registers that no
 *    instruction touches; the locals below give the ROM's frame (0xB0) as
 *    they are, so nothing is declared for them.
 *  - THE ASSEMBLER: the three `mul.d / j / nop / nop / mul.d` at 0x801B0924,
 *    0x801B0970 and 0x801B09BC are tools/fixup_asm.py's rule for a multiply
 *    behind a multiply hoisted out of a `j`'s slot (three of the ten sites
 *    in the ROM). */
void ballUpdate(void) {
    Vec3f v;
    Vec3f w;
    Pcl *pcl;
    s32 i;
    s32 mark;
    f32 spread;

    if (sHitMarkScale != gHitMarkScaleTarget) {
        sHitMarkScale += (gHitMarkScaleTarget - sHitMarkScale) / 4.0f;
    }
    if (gCheatsOn & 0x10) {
        D_801F1AA4 = 8;
    } else {
        D_801F1AA4 = -1;
    }
    if (gBallState.hitGrace != 0) {
        gBallState.hitGrace--;
        if (gBallState.lostTimer == 0) {
            v.x = 0.0f;
            v.y = -1.0f;
            v.z = 0.0f;
            mark = MAX(gBallState.hits - 1, 0);
            vec3RotateQuat(&v, &v, &gBallHitMarks[mark].orient);
            v.x *= 4.0f;
            v.y *= 4.0f;
            v.z *= 4.0f;
            v.x += (f32)(randInt(0x65) - 0x32) / 50.0;
            v.y += (f32)(randInt(0x65) - 0x32) / 50.0;
            v.z += (f32)(randInt(0x65) - 0x32) / 50.0;
            vec3AddScaled(&w, &gBallHitMarks[mark].pos, &v, gBall.radius / sqrtf(v.x * v.x + v.y * v.y + v.z * v.z));
            pcl = pclSpawn(0x10, &w, &v, 0, 0);
            if (pcl != NULL) {
                pcl->spr.a = pcl->spr.anim.desc.alphaStart = gBallState.hitGrace * 3 + 0x3C;
                pcl->spr.anim.desc.alphaEnd = 0;
            }
            vec3AccScaled(&gBall.vel, &v, -0.05f);
            if (gBall.beh->squashMax != 0.0f && gModeFrames % 3 == 0 && randInt(10) < 7) {
                vec3Normalize(&v);
                actorSquash(&gBall, &v, (f32)randInt(7) * 0.01 + 0.07, gBall.beh->squashMax);
            }
            gBallState.sfx[1].level = gBallState.hitGrace * 3;
            gBallState.sfx[1].pitch = gBallState.hitGrace + 0xA0;
        } else {
            gBallState.sfx[1].level = gBallState.hitGrace * 1.6 + 80.0;
            gBallState.sfx[1].pitch = (gBallState.hitGrace >> 1) + 0xC8;
        }
        sfxSlotUpdate(&gBallState.sfx[1]);
    } else if (gBallState.sfx[1].handle != 0) {
        sfxSlotStop(&gBallState.sfx[1]);
    }
    if (gBall.col->unk188 != 0 && gBall.col->unk054[0] != 0) {
        gBallState.sfx[0].level = CLAMP((gBall.speed - gGravity) * 5.0f, 0, 100);
        if (gBallState.sfx[0].level > 0) {
            gBallState.sfx[0].level = MIN(gBallState.sfx[0].level * sRollVolume[gBallState.kind] / 256, 100);
        }
        gBallState.sfx[0].pitch = CLAMP(sRollPitch[gBallState.kind] + gBall.speed * 30.0f, 0, 254);
        if (gBallState.sfx[0].handle == 0) {
            sfxSlotStart(&gBallState.sfx[0], 0x67, gBallState.sfx[0].level, &gBall.pos, gBallState.sfx[0].pitch);
        } else {
            sfxSlotUpdate(&gBallState.sfx[0]);
        }
    } else if (gBallState.sfx[0].handle != 0) {
        gBallState.sfx[0].level -= 0x1E;
        if (gBallState.sfx[0].level <= 0) {
            sfxSlotStop(&gBallState.sfx[0]);
        } else {
            sfxSlotUpdate(&gBallState.sfx[0]);
        }
    }
    if (gBallState.unk160 != 0) {
        if (gBallState.unk160 > 0) {
            v.x = 0.0f;
            v.y = sineWave(5.0f, 0.0f, gModeFrames) * 5.0f;
            v.z = gBall.radius + 4.0f;
            vec3RotateY(&v, &v, gModeFrames / sSparkleTurnDiv);
            v.x += gBall.pos.x;
            v.y += gBall.pos.y;
            v.z += gBall.pos.z;
            w.x = 0.0f;
            w.y = 5.0f;
            w.z = 0.0f;
            pcl = pclSpawn(0x15, &v, &w, 0, 0);
            if (pcl != NULL) {
                pcl->spr.anim.life = 0x14;
                pcl->spr.anim.desc.life = 0x14;
                pcl->life = 0x14;
                pcl->act.timer = 0x14;
                pcl->spr.r = sineWave(sSparklePeriods[0], gModeFrames, 0) * 26.0f + 230.0f;
                pcl->spr.g = sineWave(sSparklePeriods[1], gModeFrames, 0) * 26.0f + 230.0f;
                pcl->spr.b = sineWave(sSparklePeriods[2], gModeFrames, 0) * 26.0f + 230.0f;
                pcl->act.flags &= ~0x800000;
                pcl->act.damping = pcl->act.beh->damping = 0.8f;
                pcl->spr.anim.desc.alphaEnd = 0;
                pcl->spr.flags |= 1;
            }
        }
        if (gBallState.unk160 < 0) {
            gBallState.unk160++;
        }
    }
    if (gGameState[0].level == 0x1C) {
        sGrowStep = 0.2f;
    } else {
        sGrowStep = 0.05f;
    }
    if (gBallState.growth == 0.0f && gBallState.lookFrames <= sLookBlendFrames) {
        ballBlendPalette(gBallState.kind, gBallState.prevKind, gBallState.lookFrames / sLookBlendFrames);
    }
    gBallState.lookFrames++;
    if (D_801EFCFC != 0) {
        gBall.flags &= ~(ACTOR_FLAG_GRAVITY | ACTOR_FLAG_HIT_ACTORS | ACTOR_FLAG_HIT_WORLD);
        if (D_801EFCF8 == 0) {
            gBall.pos = gBallStart;
            gBall.stats->squash.i = gBall.stats->squashFrame = 0;
            return;
        }
    }
    if (sLookBlendFrames < gBallState.lookFrames && !(gCheatsOn & 0x80) && gBallState.unk160 == 0 && gBallState.kind != 6 &&
        gBall.col->planes[0] != NULL &&
        (gBall.col->planes[0]->surf == SURF_SNOW || gBall.col->planes[0]->surf == SURF_SNOW_SLIPPERY) &&
        sqrtf(gBall.vel.x * gBall.vel.x + gBall.vel.z * gBall.vel.z) > 3.0f) {
        if (gBallState.growth == 0.0f) {
            powerUpStart(0xB, 1);
        } else {
            gBall.col->spheres[0].unk1C =
                MIN(gBall.col->spheres[0].unk1C + sGrowStep, (gGameState[0].level == 0x1C) ? 40.0f : 18.0f);
        }
    }
    if (gBallState.growth != 0.0f) {
        gBallState.growth =
            MAX(0.01, (gBall.col->spheres[0].unk18 - gActBehRadius[gBallState.kind].sphereRadius) / sGrowthScale);
        ballBlendPalette(5, gBallState.kind, gBallState.growth);
        gBall.beh->mass = (gBall.col->spheres[0].unk18 - 9.0) * 10.0 / 18.0 + 10.0;
        gBall.beh->accel = 4.5 / gBall.col->spheres[0].unk18;
        if (gGameState[0].level != 0x1C || (gPlayerActor.pos.z < -42.0f && gBall.pos.z < -42.0f)) {
            if ((gBallState.unk10C & 8) ||
                (gBall.col->planes[0] != NULL &&
                 sqrtf(gBall.prevVel.x * gBall.prevVel.x + gBall.prevVel.y * gBall.prevVel.y +
                       gBall.prevVel.z * gBall.prevVel.z) > 10.0f)) {
                ballShrink(1.0f, 3.0f, 1.5f);
            }
        } else {
            if (gBallState.unk10C & 8) {
                ballShrink(1.0f, 3.0f, 1.5f);
            }
            if (gBall.col->planes[0] != NULL) {
                if (sqrtf(gBall.prevVel.x * gBall.prevVel.x + gBall.prevVel.y * gBall.prevVel.y +
                          gBall.prevVel.z * gBall.prevVel.z) > 5.0f &&
                    gBall.col->planes[0]->n.y < 0.5) {
                    sfxPlayAt(0xC6, &gBall.pos, 100, 0x80);
                    actorThrowPieces(&gBall, D_8029F460, 8, 5.0f);
                    powerUpEnd(0xB);
                    gBall.pos = gPlayerActor.pos;
                    gBall.vel.x = gBall.vel.y = gBall.vel.z = 0.0f;
                    gBall.pos = gPlayerActor.pos;
                    gBall.pos.y += 100.0f;
                    func_801B760C(&gBall.pos);
                }
            }
        }
    }
    if ((gPlayerActor.stats->state == PLAYER_STATE_BALL || gPlayerActor.stats->state == PLAYER_STATE_ON_BALL) && gPads[gPadPort].stickMag == 0.0f) {
        gBall.damping = MAX(0.0f, 1.0f - (1.0f - gBall.beh->damping) * 4.0f);
    } else {
        gBall.damping = gBall.beh->damping;
    }
    if (gBallState.ownerTimer != 0) {
        gBallState.ownerTimer--;
        if (gBallState.ownerTimer == 0) {
            gBall.owner = NULL;
        }
    }
    if (gBallState.kind == 6 && gBallState.lostTimer == 0) {
        gBall.alpha = sineWave(5.0f, 0.0f, gModeFrames) * 30.0f + 110.0f;
        gBall.shadow->alpha = gBall.shadow->alphaTo = (f32)gBall.alpha * 1.8;
        if (gBallState.lostTimer == 0 && gModeFrames % 3 == 0) {
            v.x = gBall.pos.x + randInt(0xF) - 7.0f;
            v.y = gBall.pos.y + randInt(0xF) - 7.0f;
            v.z = gBall.pos.z + randInt(0xF) - 7.0f;
            vecXZCopy(&w, &gBall.vel);
            w.y = gBall.vel.y + gGravity;
            pclSpawn(10, &v, &w, 0, 0);
        }
    }
    if (gBallState.unk104 != 0) {
        if (gBallState.unk104 < 0x28) {
            gBallState.unk108 = MAX(0, gBallState.unk108 - 0.025);
        } else {
            gBallState.unk108 = MIN(gBallState.unk108 + 0.05, 1.0);
        }
        for (i = 0; i < 3; i++) {
            gBall.col->spheres[i + 1].unk18 =
                (gBall.col->spheres[i + 1].unk1C + sineWave(i / 2 + 3, i, gModeFrames) * 1.2) *
                gBall.scale.x * gBallState.unk108 / 0.05;
            VCOPY(&gBall.col->spheres[i + 1].unk00, &D_80297940[i].vel);
            VSCALE(&gBall.col->spheres[i + 1].unk00, gBall.scale.x * gBallState.unk108 * 1.2 / 0.05);
            vec3RotateQuat(&v, &gBall.col->spheres[i + 1].unk00, &gBall.orient);
            VADD(&D_80297940[i].pos, &gBall.pos, &v);
            D_80297940[i].orient = gBall.orient;
            D_80297940[i].scale.x = D_80297940[i].scale.y = D_80297940[i].scale.z =
                gBall.col->spheres[i + 1].unk18 * 0.05 / 9.0;
        }
        gBallState.unk104--;
        if (gBallState.unk104 == 0) {
            *D_8029F438 = gBallTextures[gBallState.kind]->pixels;
            *D_8029F96C = gBallTextures[gBallState.kind]->palette;
            *D_8029F45C = gBallTextures[gBallState.kind]->pixels;
            *D_8029FA5C = gBallTextures[gBallState.kind]->palette;
            *D_8029F968 = gBallTextures[gBallState.kind]->pixels;
            *D_8029F5D0 = gBallTextures[gBallState.kind]->palette;
            gBall.col->unk18B = 1;
            for (i = 0; i < 3; i++) {
                actorUnlink(&D_80297940[i]);
            }
        }
    }
    if (gBallState.unk020.model != NULL) {
        if (gBallState.unk020.kind - 1000 == 0xE) {
            v.x = gPlayerActor.radius + 5.0f;
        } else {
            v.x = gBall.radius + 6.0f;
        }
        v.y = sineWave(sPowerUpBobPeriod, 0.0f, gModeFrames) * 4.0f;
        v.z = 0.0f;
        vec3RotateY(&v, &v, -gBallState.unk020.rot.y);
        if (gBallState.unk020.kind - 1000 == 0xE && gBall.radius <= 0.1) {
            gBallState.unk020.pos.x = gPlayerActor.pos.x + v.x;
            gBallState.unk020.pos.y = gPlayerActor.pos.y + v.y;
            gBallState.unk020.pos.z = gPlayerActor.pos.z + v.z;
        } else {
            gBallState.unk020.pos.x = gBall.pos.x + v.x;
            gBallState.unk020.pos.y = gBall.pos.y + v.y;
            gBallState.unk020.pos.z = gBall.pos.z + v.z;
        }
        gBallState.unk020.rot.y = angleWrap(gBallState.unk020.rot.y + 0.3);
        eulerToQuat(&gBallState.unk020.orient, &gBallState.unk020.rot.x);
        if (D_8028F1FC[gBallState.unk020.kind] < 0x1E) {
            gBallState.unk020.scale.x -= 0.01;
            gBallState.unk020.scale.y -= 0.01;
            gBallState.unk020.scale.z -= 0.01;
        }
        if (D_8028F1FC[gBallState.unk020.kind] >= 0x10 && !(gModeFrames & 1)) {
            v.x = v.z = 0.0f;
            v.y = 5.0f;
            func_801AE2E8(6, &gBallState.unk020.pos, &v, gBallState.unk020.kind - 1000);
        }
    }
    if (gBall.stats->warp == NULL) {
        if (gCheatsOn & 0x80) {
            gBall.scale.x = gBall.scale.y = gBall.scale.z =
                gBall.col->spheres[0].unk18 * D_801EFDE8[gCheatEnemyBall].x / gActBehRadius[gCheatEnemyBall].sphereRadius;
            if (gPlayer.unk508->rest->countdown <= 0) {
                gBall.col->spheres[0].unk1C = gActBehRadius[gCheatEnemyBall].sphereRadius;
            }
        } else {
            if ((gCheatsOn & 0x200) && gPlayer.unk508->rest->countdown <= 0 && gPlayerStats[19] == 0) {
                gBall.col->spheres[0].unk1C = 20.0f;
            }
            gBall.scale.x = gBall.scale.y = gBall.scale.z = gBall.col->spheres[0].unk18 * 0.05 / 9.0;
        }
    }
    gBall.shadow->size = gBall.col->spheres[0].unk18 * 0.85;
    if (gBallState.unk1A > 0) {
        if (gBallState.unk1A >= 0x32) {
            f32 speed;
            f32 maxSpeed;

            nmeReleaseBall();
            gBall.flags &= ~ACTOR_FLAG_GRAVITY;
            v.x = gPlayerActor.pos.x - gBall.pos.x;
            v.y = gPlayerActor.pos.y - gBall.pos.y;
            v.z = gPlayerActor.pos.z - gBall.pos.z;
            vec3Normalize(&v);
            v.x *= 1.5;
            v.y *= 1.5;
            v.z *= 1.5;
            gBall.vel.x += v.x;
            gBall.vel.y += v.y;
            gBall.vel.z += v.z;
            speed = VEC_LEN(&gBall.vel);
            maxSpeed = 0.6f;
            if (speed > maxSpeed) {
                VSCALE(&gBall.vel, MAX(0.9, maxSpeed / speed));
            }
            gBall.speed = VEC_LEN(&gBall.vel);
        } else {
            gBallState.unk1A++;
        }
    }
    if (gBallState.state == BALL_STATE_DESTROYED) {
        if (gPlayer.deathTimer == 0 && gControlMode != 2) {
            if (gPlayerActor.stats->state != PLAYER_STATE_LOCATE) {
                playerSetState(PLAYER_STATE_LOCATE);
            } else {
                sprAnimStart(gPlayer.thought[1], &gGaribSprites[1], 0);
                gPlayer.unk564 = 0;
            }
        }
        gPlayerActor.vel.y -= gGravity;
        if (gBallState.lostTimer <= 0) {
            return;
        }
        gBall.flags &= ~(ACTOR_FLAG_GRAVITY | ACTOR_FLAG_HIT_ACTORS);
        if (gBall.beh->squashMax != 0.0f) {
            pcl = pclSpawn(0x10, &gBall.pos, &gBall.vel, 0, 0);
            if (pcl != NULL) {
                pcl->spr.anim.desc.alphaEnd = 0;
                vec3Negate(&pcl->act.vel);
            }
            if ((gBallState.lostTimer & 3) == 0) {
                v.x = randInt(10) - 5;
                v.y = randInt(10) - 5;
                v.z = randInt(10) - 5;
                vec3Normalize(&v);
                actorSquash(&gBall, &v, (f32)(randInt(4) + 4) / 10.0, 10.0f);
                spread = (0x50 - gBallState.lostTimer) * 10;
                v.x = (randInt((u32)spread) - spread / 2.0f) / 15.0f;
                v.z = (randInt((u32)spread) - spread / 2.0f) / 15.0f;
                v.y = randInt((u32)spread) / 50.0f;
                gBall.vel = v;
            }
        } else {
            gBall.pos = gBall.prevPos;
        }
    }
    if (gBallState.lostTimer > 0) {
        gBallState.lostTimer--;
        if (gBallState.lostTimer == 0) {
            playerLoseLife();
        }
    }
}


/* The timer at 0x8029F5C4 is read here as the float it is,
 * gBallState.growth (lwc1, c.eq.s against zero); the rest of this file only
 * ever stores zero through it.  0.7, 0.5 and 0.4 are double
 * literals (cvt.d.s, add.d/mul.d, cvt.s.d) pooled at 0x8010B84C, 4 mod 8.
 * ballSetLost is defined below this function, so its call stays a `jal`. */
void ballDestroy(void) {
    if (gBallState.state != BALL_STATE_DESTROYED) {
        if (gBallState.growth != 0.0f) {
            if (gBall.col->spheres[0].unk18 > gActBehRadius[gBallState.kind].sphereRadius + 0.7) {
                actorThrowPieces(&gBall, D_8029F460, 8, 1.0f);
            }
            powerUpEnd(0xB);
        }
        if (gBallState.kind == 6 || gBallState.kind == 1 || gBallState.kind == 3) {
            ballShatter();
        } else {
            gBallState.state = BALL_STATE_DESTROYED;
            gBall.flags &= ~ACTOR_FLAG_HIT_ACTORS;
            gBall.vel.y += 0.5;
            sfxPlayAt(0x8B, &gBall.pos, 100, 128);
            sfxSlotStart(gPlayer.sfx, 0x114, 100, &gPlayerActor.pos, 0x8C);
            ballSetLost(60);
            gPlayer.unk564 = 0;
            if (gPlayer.deathTimer == 0 && gControlMode != 2) {
                playerSetState(PLAYER_STATE_LOCATE);
            }
            gPlayerActor.vel.x *= 0.4;
            gPlayerActor.vel.y *= 0.4;
            gPlayerActor.vel.z *= 0.4;
            gBallState.hitGrace = 60;
            sfxSlotStart(&gBallState.sfx[1], 0x5B, 100, &gBall.pos, 0xA0);
        }
    }
}

/* frames is s32, not s16: the ROM stores $a0 straight into the s16 at
 * D_802900DC and into the s32 at gBallState with no sign extension between
 * them, and an s16 parameter assigned to an s32 costs the sll/sra pair.
 *
 * `__inline`, not static (the src/game/menu.c and src/game/game.c
 * pattern): ballDestroy above reaches it by `jal`, and ballShatter below
 * has this whole body open-coded with 30 for frames -- the s16 and the s32
 * store share one register, which two separate stores of the constant do not
 * give (the second reloads it, 137 -> 138 words). */
__inline void ballSetLost(s32 frames) {
    gPlayer.unk504 = frames;
    gBallState.lostTimer = frames;
    if (playerHoldsBall() == 1) {
        gPlayer.stateLock = 10;
        playerSetState(9);
        D_80290300.flags = D_80290300.flags & ~0x40;
    }
    gBall.owner = 0;
    if (gBallState.holder != 0) {
        nmeReleaseBall();
    }
    if (gPlayer.ridden != NULL) {
        nmeReleaseGlover();
    }
}

/* Turns the actor toward `dir` at `speed`, clamped to `max` (a negative speed
 * sets the turn directly). When the actor is the one gBall is tied to
 * and is of kind 0x1C, gBall is also pushed along `dir`, upward by at
 * least 2. */
void actorSquash(Actor *actor, Vec3f *dir, f32 speed, f32 max) {
    Quat axis;

    if (speed >= 0.0f) {
        speed *= actor->beh->squashScale;
        if (actor->stats->squash.f == 0.0f || actor->stats->squashFrame >= 4) {
            if (gBall.owner == actor && actor->kind == 0x1C && gBallState.kind != 1) {
                gBall.vel.x += speed * dir->x * 8.0f;
                gBall.vel.y += MAX(2.0f, ABS(speed * dir->y * 8.0f));
                gBall.vel.z += speed * dir->z * 8.0f;
            }
        }
        speed = MIN(speed, max);
        if (speed < ABS(actor->stats->squash.f)) {
            return;
        }
        if (actor->beh->squashFreq > 0.0f) {
            actor->stats->stretchXZ = speed + 1.0f;
            actor->stats->stretchY = 1.0f - speed;
        }
        actor->stats->squashFrame = 0;
    } else {
        actor->stats->stretchXZ = max;
        speed = -speed;
        actor->stats->stretchY = speed;
        actor->stats->squashFrame = -1;
    }
    vecXZPerp(&axis.xyz, dir);
    axis.w = acosTable(dir->y);
    vec3Normalize(&axis.xyz);
    axisAngleToQuat(&actor->stats->squashRot, &axis);
    actor->stats->squash.f = speed;
}

void ballRelease(s16 ownerFrames) {
    gBall.vel = D_801ED3C4;
    gBallState.state = BALL_STATE_FREE;
    gBallState.holder = 0;
    gBallState.holdOffset = D_801ED3C4;
    gBallState.ownerTimer = ownerFrames;
    gBall.flags = gBall.flags | gBall.beh->flags;
}

void func_801B13CC(void) {
    D_80290300.unk0A4->alphaTo = 0xFF;
    D_80290300.unk0A4->alphaStep = 30;
    gBall.shadow->alphaTo = 0xFF;
    gBall.shadow->alphaStep = 30;
    playerScaleSize(D_80290300.unk0B0 + 0x74, 13.0f);
    gPlayer.unk23 = 7;
    if (gCamera.follow == (u8 *)&gBall.pos) {
        gCamera.follow = &D_80290300.unk00C;
        gCamera.lead = D_80290300.unk030;
    }
    D_80290300.unk048 = D_8028FBCC;
    if (gBallState.unk160 > 0) {
        gBallState.unk160 = 0;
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
f32 ballPushSpeed(void) {
    switch (gBallKind) {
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
    if (gPlayerStats[10] != 0) {
        return 14.0f;
    }
    switch (gBallState.kind) {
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

/* 1 when gPlayerActor is close enough to gBall after a run of vetoes:
 * vecXZDist between them under 0.8 of the collision unk058[0].unk18, and the
 * height difference under unk30 + unk058[0].unk18 + 5 (+3 more when unk09 is set). */
s32 ballPlayerOnTop(void) {
    f32 reach;
    f32 dy;

    if (gBallState.growth != 0.0f && gPlayerActor.stats->state == PLAYER_STATE_POUND) {
        return 0;
    }
    if (D_801EFCFC != 0) {
        return 0;
    }
    if (!(gBall.flags & ACTOR_FLAG_HIT_ACTORS)) {
        return 0;
    }
    if (gBall.pos.y + gBall.col->spheres[0].unk18 + gPlayerActor.vel.y > gPlayerActor.pos.y) {
        return 0;
    }
    if (gPlayerStats[19] != 0) {
        return 0;
    }
    if (gPlayer.stateFrames < 2) {
        return 0;
    }
    if (gBall.stats->warp != NULL) {
        return 0;
    }
    if (gPlayerActor.stats->warp != NULL) {
        return 0;
    }
    if (gBallState.state == BALL_STATE_HELD || gBallState.state == BALL_STATE_INSIDE) {
        return 0;
    }
    if (gPlayerActor.vel.y > 0.0f && gPlayerActor.stats->state != PLAYER_STATE_POUND_LAND && gPlayer.unk532 == 0) {
        return 0;
    }
    if (gBall.col->unk188 == 0 && gBall.stats->unk09 == 0) {
        return 0;
    }
    if (!(vecXZDist(&gPlayerActor.pos, &gBall.pos) < gBall.col->spheres[0].unk18 * 0.8)) {
        return 0;
    }
    if (gPlayer.unk532 != 0
        && gPlayerActor.pos.y - gPlayerActor.radius - gPlayerActor.vel.y > gBall.pos.y) {
        return 1;
    }
    reach = gPlayerActor.radius + gBall.col->spheres[0].unk18 + 5.0;
    dy = gPlayerActor.pos.y - gBall.pos.y;
    if (gBall.stats->unk09 != 0) {
        reach += 3.0;
    }
    if (ABS(dy) < reach) {
        return 1;
    }
    return 0;
}

/* Eases gPlayerActor toward the position ballPushSpot proposes (`a`) by a
 * factor kept in sPushEase, which itself chases sPushEaseTarget: 1 when the
 * other point (`b`) passes a test against gBall's horizontal velocity
 * whose sense ballPushSpot's result selects, else the stick length / 200,
 * at most 1.
 *
 * ballPushSpot returns that flag in $v0 (`addu $a1,$v0,$zero` at
 * 0x801B1858), and both of its arguments are Vec3f: here the first is
 * copied 12 bytes into gPlayerActor.pos and the second read as x/y/z, and
 * playerSnapToPushSpot below passes gPlayerActor.pos itself.
 *
 * The dot product is a local assigned in each arm, not the bare expression
 * in the comparison: written inline, the comparand's load outranks the sum
 * in local-alloc and the two trade $f0/$f2 (194/200). */
void playerEaseToPushSpot(void) {
    Vec3f step;
    Vec3f target;
    Vec3f ahead;
    Vec3f toAhead;
    s32 aligned;
    s32 snap;
    f32 ease;
    f32 dot;

    snap = 0;
    aligned = ballPushSpot(&target, &ahead);
    gPlayerActor.vel.y = 0.0f;
    if ((D_80290300.flags & 0x2000) || gPlayer.catapult != NULL) {
        gPlayerActor.pos = target;
        return;
    }
    toAhead.x = ahead.x - gPlayerActor.pos.x;
    toAhead.y = ahead.y - gPlayerActor.pos.y;
    toAhead.z = ahead.z - gPlayerActor.pos.z;
    if (aligned != 0) {
        dot = toAhead.x * gBall.vel.x + toAhead.z * gBall.vel.z;
        if (dot < gPlayerActor.vel.y) {
            snap = 1;
            sPushEaseTarget = 1.0f;
        }
    } else {
        dot = toAhead.x * gBall.vel.x + toAhead.z * gBall.vel.z;
        if (dot > gPlayerActor.vel.y) {
            snap = 1;
            sPushEaseTarget = 1.0f;
        }
    }
    if (snap == 0) {
        sPushEaseTarget = MIN(gPads[gPadPort].stickMag / 100.0f / 2.0f, 1.0f);
    }
    sPushEase += (sPushEaseTarget - sPushEase) / 4.0f;
    ease = sPushEase < 0.3 ? 0.3f : sPushEase;
    if (gPads[gPadPort].stickMag != 0.0f) {
        sPushEaseTarget = ease = sPushEase = 1.0f;
    }
    step.x = target.x - gPlayerActor.pos.x;
    step.y = target.y - gPlayerActor.pos.y;
    step.z = target.z - gPlayerActor.pos.z;
    step.x *= ease;
    step.y *= ease;
    step.z *= ease;
    gPlayerActor.pos.x += step.x;
    gPlayerActor.pos.y += step.y;
    gPlayerActor.pos.z += step.z;
    if (gPlayerActor.stats->state == PLAYER_STATE_BALL && gBall.col->unk188 == 0
        && gPlayerActor.pos.y < gBall.pos.y && gBallState.kind != 4) {
        gPlayerActor.pos.y = gBall.pos.y;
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
 * gPlayerSizeScale: fold distributes the divide and the multiply over the MAX's
 * two arms, which is the ROM's "one load of gPlayerSizeScale ahead of the branch,
 * the multiply in both arms". */
f32 atan2Table(f32 x, f32 z);

static s32 ballPushSpot(Vec3f *target, Vec3f *ahead) {
    Vec3f off;
    Vec3f offAhead;
    f32 dx;
    f32 dz;
    f32 heading;

    off.x = 0.0f;
    off.y = 0.0f;
    off.z = MAX(-5.0, gBall.col->spheres[0].unk18 - 9.0) / (0.05 * 0.05) * gPlayerSizeScale * MIN(0.05, gPlayerActor.scale.x);
    if (gPlayerStats[9] != 0) {
        if (gBall.col->spheres[0].unk18 < 9.0) {
            off.y = 9.0 - gBall.col->spheres[0].unk18;
        }
        off.z -= 2.0f;
    }
    vec3RotateAxis(&off, &off, -gPlayerActor.rot.x, 0);
    offAhead = off;
    vec3RotateY(&off, &off, angleWrap(gPlayerActor.rot.y + 3.141592654));
    target->x = gBall.pos.x + off.x;
    target->y = gBall.pos.y + off.y;
    target->z = gBall.pos.z + off.z;
    dx = gBall.pos.x - gBall.prevPos.x;
    dz = gBall.pos.z - gBall.prevPos.z;
    heading = angleWrap(atan2Table(dx, dz));
    vec3RotateY(&offAhead, &offAhead, heading);
    ahead->x = gBall.pos.x + offAhead.x;
    ahead->y = gBall.pos.y + offAhead.y;
    ahead->z = gBall.pos.z + offAhead.z;
    if ((dx == 0.0f && dz == 0.0f) || angleDist(heading, gPlayerActor.rot.y) < 1.0f) {
        return 1;
    }
    return 0;
}

void playerSnapToPushSpot(void) {
    Vec3f ahead;

    ballPushSpot(&gPlayerActor.pos, &ahead);
}

/* The ball while the player carries it: by the player's animation
 * (ActAnim.unk02) the hold height is steered -- raised for a throw (0x10,
 * with the ball's spin damped), dropped for a slam (0x38, 0x40), bounced
 * (0x41), sunk (3) -- and the ball is then put where the hand is: behind the
 * player at its radius when the offset is zero, otherwise straight below by
 * the offset. Cases 0x10 and 0x41 also run playerEaseToPushSpot when the ball's
 * radius is not the stock 9, keeping the player's height and vertical speed
 * across it; then only the ball's height follows.
 * What the ROM decided:
 *  - sBallHoldHeight is set by an if/else, a store in each arm: the ROM reads it
 *    back from memory in every case (0x801B1FEC, 0x801B2540). As
 *    `sBallHoldHeight = c ? 14.5f : 16.5f` both constants are loaded and the
 *    value is kept in $f4.
 *  - the step is `+= CLAMP(...)`, MIN over MAX: fold distributes the sum
 *    over both conditionals, which is the ROM's three arms (D + t, D - lim,
 *    D + lim) with the half-difference computed twice.
 *  - the last test has its short arm first (`bc1t` over a `j`, 0x801B2884):
 *    `if (gBallHoldOffset != 0.0f) v.z = 0.0f; else ...`. The ROM compares with
 *    v.y read back from the frame and stores that register to v.z; that is
 *    cse (v.y has just been set to the same 0.0f), not a spelling -- written
 *    `!= v.y` / `v.z = v.y` the bytes are the same.
 *  - case 0xE leaves v as (1, 0, 0) for the tail; so does the ROM. */
void ballCarry(void) {
    Vec3f v;
    s32 moved;
    f32 y;
    f32 vy;
    f32 t;

    moved = 0;
    v.x = 0.0f;
    if (gPlayerStats[9] != 0) {
        sBallHoldHeight = 14.5f;
    } else {
        sBallHoldHeight = 16.5f;
    }
    switch (gPlayerActor.anim->seg) {
    case 0x10:
        gBall.spin.w *= 0.8;
        if (gPlayerActor.anim->speed > 0.0f && nmeAnimPassed(1285.0f, (Nme *)&gPlayerActor)) {
            gBallHoldOffset = 0.0f;
            playerScaleSize(&gBallHoldTarget, (sBallHoldHeight - 3.0f) + (gBall.col->spheres[0].unk18 - gPlayerSizeScale * 9.0 / 0.05) * 0.9);
        } else if (gPlayerActor.anim->speed < 0.0f && gPlayerActor.anim->frame <= 1286.0f &&
                   gPlayerActor.anim->speed + 1286.0f < gPlayerActor.anim->frame) {
            gBallHoldTarget = 0.0f;
            playerScaleSize(&gPlayerActor.col->spheres[0].unk1C, gBall.col->spheres[0].unk1C + 0.05);
        }
        if (ABS(gBall.radius - 9.0) > 0.2) {
            y = gPlayerActor.pos.y;
            vy = gPlayerActor.vel.y;
            playerEaseToPushSpot();
            moved = 1;
            gPlayerActor.pos.y = y;
            gPlayerActor.vel.y = vy;
        }
        gBallHoldOffset += CLAMP((gBallHoldTarget - gBallHoldOffset) / 2.0f, -sBallHoldStep, sBallHoldStep);
        break;
    case 0xE:
        v.x = 1.0f;
        v.y = 0.0f;
        v.z = 0.0f;
        vec3RotateY(&gBall.spin.xyz, &v, gPlayerActor.rot.y);
        gBall.spin.w = -4.05 / gBall.radius;
        gBallHoldOffset += CLAMP((gBallHoldTarget - gBallHoldOffset) / 2.0f, -sBallHoldStep, sBallHoldStep);
        break;
    case 0x41:
        gBallHoldTarget = 0.0f;
        playerScaleSize(&gPlayerActor.col->spheres[0].unk1C, gBall.col->spheres[0].unk1C + 0.05);
        if (gBallHoldOffset != gBallHoldTarget) {
            gBallHoldOffset += CLAMP((gBallHoldTarget - gBallHoldOffset) / 2.0f, -sBallHoldStep, sBallHoldStep);
        }
        if (ABS(gBall.radius - 9.0) > 0.2) {
            y = gPlayerActor.pos.y;
            vy = gPlayerActor.vel.y;
            playerEaseToPushSpot();
            moved = 1;
            gPlayerActor.pos.y = y;
            gPlayerActor.vel.y = vy;
        }
        break;
    case 0x38:
        if (gPlayerActor.anim->frame < 413.0f) {
            gBallHoldOffset = 0.0f;
            playerScaleSize(&gBallHoldTarget, sBallHoldHeight + (gBall.col->spheres[0].unk18 - gPlayerSizeScale * 9.0 / 0.05) * 0.85);
        } else if (gBallHoldOffset != gBallHoldTarget) {
            gBallHoldOffset += CLAMP((gBallHoldTarget - gBallHoldOffset) / 2.0f, -sBallHoldStep, sBallHoldStep);
            gBall.spin.xyz = D_801ED3E0.xyz;
            t = ABS(gBall.spin.w);
            if (t <= 0.01) {
                sfxPlayAt(0xA8, &gBall.pos, 100, 0x80);
            }
            gBall.spin.w = 2.0f;
        }
        break;
    case 0x40:
        if (gBallState.unk160 > 0) {
            ballEndGrowth();
        }
        playerScaleSize(&gBallHoldTarget, sBallHoldHeight + (gBall.col->spheres[0].unk18 - gPlayerSizeScale * 9.0 / 0.05) * 0.85);
        if (gBallHoldOffset != gBallHoldTarget) {
            gBallHoldOffset += CLAMP((gBallHoldTarget - gBallHoldOffset) / 2.0f, -sBallHoldStep, sBallHoldStep);
        }
        break;
    case 3:
        gBallHoldOffset -= 0.5;
        break;
    default:
        gBallHoldOffset = 0.0f;
        break;
    }
    v.y = 0.0f;
    if (gBallHoldOffset != 0.0f) {
        v.z = 0.0f;
    } else {
        v.z = gBall.col->spheres[0].unk18 - gPlayerSizeScale * 9.0 / 0.05;
        if (gPlayerStats[9] != 0) {
            v.z -= 2.0f;
        }
        vec3RotateAxis(&v, &v, 1.0f - gPlayerActor.rot.x, 0);
        vec3RotateY(&v, &v, angleWrap(gPlayerActor.rot.y + 3.141592654));
    }
    v.y -= gBallHoldOffset;
    if (moved) {
        gBall.pos.y = gPlayerActor.pos.y - v.y;
    } else {
        gBall.pos.x = gPlayerActor.pos.x - v.x;
        gBall.pos.y = gPlayerActor.pos.y - v.y;
        gBall.pos.z = gPlayerActor.pos.z - v.z;
    }
    ballTurnWithPlayer();
    if (gPlayerActor.stats->state != 0x2B) {
        gBall.spin.w = 0.0f;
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
void ballTurnWithPlayer(void) {
    Quat pitchAxis;
    Quat turn;

    D_801ED3E0.w = D_80290300.unk054 - gPlayer.unk520.y;
    axisAngleToQuat(&turn, &D_801ED3E0);
    quatMul(&D_8029FA14, &turn, &D_8029FA14);
    pitchAxis.xyz.z = -sinf(D_80290300.unk054);
    pitchAxis.xyz.x = cosf(D_80290300.unk054);
    pitchAxis.xyz.y = 0.0f;
    pitchAxis.w = D_80290300.unk050 - gPlayer.unk520.x;
    axisAngleToQuat(&turn, &pitchAxis);
    quatMul(&D_8029FA14, &turn, &D_8029FA14);
}

/* ret is a real variable rather than two "return" constants: the ROM keeps it
 * in $a1 across the whole function and copies it to $v0 at both exits, which
 * "return 0"/"return 1" does not produce. */
s32 ballCameraWanted(void) {
    s16 state;
    s32 ret;

    ret = 0;
    if (D_801EFCFC == 0) {
        state = D_80290300.unk0AC->unk04;
        if (state == 3 || state == 5 || state == 14 || state == 15) {
            ret = 1;
        }
    }
    return ret;
}

void actorTopPlane(Actor *actor, Plane **best, s32 *bestIdx);
void quatSlerp(Quat *from, Quat *to, f32 t, Quat *res);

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
 * cheatButtonDigit's fourth button (ruled in 2026-12-01), with less of a story:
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
void actorRoll(Actor *actor, f32 dx, f32 dz) {
    Vec3f move;
    Vec3f platMove;
    Quat spin;
    Quat from;
    Quat to;
    Plane *plane;
    s32 idx;
    Plat *plat;
    f32 len;
    f32 k;
    f32 slow;

    plane = NULL;
    if (actor->radius == 0.0f) {
        return;
    }
    if (actor->flags & ACTOR_FLAG_SPIN) {
        if (actor->col->planes[0] != NULL) {
            actorTopPlane(actor, &plane, &idx);
            if (plane->n.y <= 0.0f) {
                k = actor->vel.x * plane->n.x + actor->vel.y * plane->n.y + actor->vel.z * plane->n.z;
                if (k >= 0.0f) {
                    if (k >= 0.0f) {       /* RULING NEEDED: the repeated test, see above */
                        return;
                    }
                }
            }
            if (actor->col->unk054[idx] == 0) {
                plat = actor->col->plats[2];
            } else {
                plat = actor->col->plats[0];
            }
            if (dx == 0.0f && dz == 0.0f) {
                if (actor->col != NULL && actor->col->plats[1] != NULL && (actor->col->plats[1]->flags & 0x200)) {
                    move.x = actor->pos.x - actor->carryPos.x;
                    move.y = actor->pos.y - actor->carryPos.y;
                    move.z = actor->pos.z - actor->carryPos.z;
                } else {
                    move.x = actor->pos.x - actor->prevPos.x;
                    move.y = actor->pos.y - actor->prevPos.y;
                    move.z = actor->pos.z - actor->prevPos.z;
                }
            } else {
                move.x = dx;
                move.y = 0.0f;
                move.z = dz;
            }
            if (plat != NULL && (plat->flags & 0x200) && plat->unk68 == 0.0f) {
                if (plat->spin != NULL) {
                    vec3RotateQuat(&platMove, &plat->unk5C, &plat->act.orient);
                    move.x -= platMove.x;
                    move.y -= platMove.y;
                    move.z -= platMove.z;
                } else {
                    move.x -= plat->unk5C.x;
                    move.y -= plat->unk5C.y;
                    move.z -= plat->unk5C.z;
                }
            }
            k = move.x * plane->n.x + move.y * plane->n.y + move.z * plane->n.z;
            len = sqrtf(MAX(0.0f, move.x * move.x + move.y * move.y + move.z * move.z - k * k));
            if (len != 0.0f) {
                move.x *= 1.0f / len;
                move.y *= 1.0f / len;
                move.z *= 1.0f / len;
                k = gSurfTypes[plane->surf].slip / 3.0f;
                slow = 1.0f;
                slow /= MAX(1.0f, k);
                len *= slow;
                vec3Cross(&spin.xyz, &plane->n, &move);
                spin.w = len / actor->radius;
            } else {
                spin.w = spin.xyz.x = spin.xyz.y = spin.xyz.z = 0.0f;
            }
            slow = 1.0f;
            slow /= MAX(1.0f, (gSurfTypes[plane->surf].slip - 1.0f) * 3.0f);
            if (slow == 1.0f) {
                actor->spin = spin;
                return;
            }
            axisAngleToQuat(&to, &spin);
            axisAngleToQuat(&from, &actor->spin);
            quatSlerp(&from, &to, slow, &spin);
            if (len == 0.0f && spin.w >= 0.999) {
                spin = D_801ED3D0;
            }
            quatToAxisAngle(&actor->spin, &spin);
        } else {
            len = sqrtf(dx * dx + dz * dz);
            actor->spin.w = len / actor->radius;
            if (len != 0.0f) {
                actor->spin.xyz.x = dz / len;
                actor->spin.xyz.y = 0.0f;
                actor->spin.xyz.z = -dx / len;
            }
        }
    } else {
        len = sqrtf(dx * dx + dz * dz);
        actor->rot.x = angleWrap(actor->rot.x + len / actor->radius);
        if (len > 0.1 || (actor == &gBall && gPlayerActor.stats->state == PLAYER_STATE_ON_BALL && len != 0.0f)) {
            actor->targetRot.y = angleWrap(atan2Table(dz, -dx) + 4.712388981);
        }
    }
}

/* Pushes the actor by the platform it rides (the platform's velocity, rotated
 * by a spinning platform's angle) less its own last move, scaled down on soft
 * surfaces.  The divisor is clamped to at least 1 per use: the ROM tests
 * f < 1.0 twice and divides on the false arm each time. */
void actorRollWithPlatform(Actor *actor) {
    Plat *plat = actor->col->plats[0];
    f32 x;
    f32 z;
    f32 ang;
    f32 vx;
    f32 vz;

    if ((actor->flags & ACTOR_FLAG_SPIN) && actor->col->planes[0] != NULL) {
        actorRoll(actor, 0.0f, 0.0f);
        return;
    }
    if (plat != NULL && (plat->flags & 0x200) && plat->unk68 == 0.0f) {
        if (plat->spin != NULL) {
            ang = -plat->spin->angle.y;
            vx = -plat->unk5C.x;
            vz = -plat->unk5C.z;
            x = cosf(ang) * vx - sinf(ang) * vz;
            z = cosf(ang) * vz + sinf(ang) * vx;
        } else {
            x = -plat->unk5C.x;
            z = -plat->unk5C.z;
        }
        x -= actor->prevPos.x - actor->pos.x;
        z -= actor->prevPos.z - actor->pos.z;
    } else {
        x = actor->pos.x - actor->prevPos.x;
        z = actor->pos.z - actor->prevPos.z;
    }
    if (actor->col->planes[0] != NULL && gSurfTypes[actor->col->planes[0]->surf].slip > 1.0f) {
        f32 f = gSurfTypes[actor->col->planes[0]->surf].slip / 2.0f;

        x /= (f < 1.0f) ? 1.0f : f;
        z /= (f < 1.0f) ? 1.0f : f;
    }
    actorRoll(actor, x, z);
}

/* Picks, of the (up to) four planes the actor touches, the one whose normal
 * points most upward, and says which.
 * The comparison is spelled c-first: with "(*best)->n.y < c->n.y" the two
 * lwc1 come out in the other order and the fcmp operands swap, 23/26.
 * It used to take views of its own (`ScreenSpr`, `Cand`) of the actor and the
 * plane; the same bytes off Actor.unkD8 and the plane's normal. */
void actorTopPlane(Actor *actor, Plane **best, s32 *bestIdx) {
    s32 i;

    *best = actor->col->planes[0];
    *bestIdx = 0;
    for (i = 1; i < 4; i++) {
        Plane *plane = actor->col->planes[i];

        if (plane != NULL) {
            if (plane->n.y > (*best)->n.y) {
                *best = plane;
                *bestIdx = i;
            }
        }
    }
}

/* The cases are in the ROM's body order (6, 1, 3), which is source order;
 * the zeroing chains store innermost first, as the ROM does (unk058[0].unk1C before
 * unk058[0].unk18, z before y before x). */
void ballShatter(void) {
    s32 i;

    gBall.col->spheres[0].unk18 = gBall.col->spheres[0].unk1C = 0.0f;
    gBall.alpha = 0;
    gBall.scale.x = gBall.scale.y = gBall.scale.z = 0.0f;
    switch (gBallState.kind) {
    case 6:
        sfxPlayAt(0x8A, &gBall.pos, 100, 128);
        actorThrowPieces(&gBall, D_8029FA60, 10, 1.0f);
        break;
    case 1:
        sfxPlayAt(0x13A, &gBall.pos, 100, 128);
        actorThrowPieces(&gBall, D_8029FA60, 10, 1.2f);
        break;
    case 3:
        sfxPlayAt(0x8A, &gBall.pos, 100, 150);
        actorThrowPieces(&gBall, D_8029FA60, 8, 0.8f);
        break;
    }
    ballSetLost(30);
    gBall.flags &= ~ACTOR_FLAG_HIT_WORLD;
    for (i = 0; i < 4; i++) {
        gBall.col->planes[i] = NULL;
    }
    gBall.col->unk188 = 0;
    gBallState.state = BALL_STATE_DESTROYED;
    gBallState.unk160 = 0;
    sfxSlotStart(gPlayer.sfx, 0x114, 100, &gPlayerActor.pos, 0x8C);
}

/* Throws n particles out of the actor in a ring: each one starts at the
 * actor, flies up and out at a random height, turned about y by a step of
 * 2pi/n from pi with a little jitter, and is scaled by `speed`.  The mode-6
 * test is inverted against intuition but is the ROM's: the non-player case
 * and mode 6 both get 100. */
void actorThrowPieces(Actor *actor, struct ActSkel *model, s32 n, f32 speed) {
    s32 i;
    f32 step;
    f32 ang;
    Pcl *pcl;
    Vec3f dir;
    Vec3f pos;

    step = 6.283185308 / n;
    ang = 3.1415927f;
    for (i = 0; i < n; i++) {
        pos = actor->pos;
        dir.x = 0.0f;
        dir.y = randInt(8) + 10;
        dir.z = randInt(6) + 5;
        dir.x *= 0.7;
        dir.y *= 0.7;
        dir.z *= 0.7;
        vec3RotateY(&dir, &dir, ang + (randInt(11) - 5) / 20.0f);
        ang += step;
        pcl = pclSpawn(4, &pos, &dir, 0, 0);
        if (pcl != NULL) {
            pcl->act.model = model;
            pcl->act.timer = pcl->life -= 4;
            pcl->act.damping = 0.92f;
            pcl->act.flags = (pcl->act.flags | 0x12000) & ~ACTOR_FLAG_HIT_WORLD;
            pcl->act.scale.x *= (randInt(6) + 6) / 35.0f * speed;
            pcl->act.scale.y *= (randInt(6) + 6) / 35.0f * speed;
            pcl->act.scale.z *= (randInt(6) + 6) / 35.0f * speed;
            if (actor == &gBall && gBallState.kind != 6) {
                pcl->act.alpha = 0xFF;
            } else {
                pcl->act.alpha = 100;
            }
            pcl->act.rotVel[0] = randInt(10) / 5.0f;
            pcl->act.rotVel[1] = randInt(10) / 5.0f;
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
void ballTextureMixKind(s32 tex) {
    s32 j;
    s32 i;

    for (j = 0; j < 16; j++) {
        for (i = 0; i < 16; i++) {
            s32 px = i * 16 + j;
            s32 shade;

            ((u8 *)gBallTextures[tex]->pixels)[px] = ((u8 *)gBallTextures[tex]->pixels)[px] & 0xF;
            shade = (((u8 *)gBallTextures[gBallState.kind]->pixels)[px] & 0xF) + 1;
            ((u8 *)gBallTextures[tex]->pixels)[px] =
                ((u8 *)gBallTextures[tex]->pixels)[px] + ((shade < 16 ? shade : 15) << 4);
        }
    }
}

/* The arguments are ints: neither index is extended before it is scaled
 * (0x801B3A08, 0x801B3A10), where s8 parameters are re-extended at every use.
 * The 0.99 test branches straight to the blend loop and the 2.0 test guards
 * only the copy loop. The blend is assigned back into `c0`: the ROM keeps the
 * result in the register that held the first pixel. */
void ballBlendPalette(s32 dst, s32 src, f32 t) {
    s32 i;
    s32 j;

    for (i = 0; i < 16; i++) {
        if (t >= 0.99) {
            if (t <= 2.0f) {
                for (j = 1; j < 16; j++) {
                    ((u16 *)gBallTextures[dst]->palette)[j * 16 + i] = ((u16 *)gBallTextures[dst]->palette)[i];
                }
            }
        } else {
            for (j = 1; j < 16; j++) {
                u16 c0 = ((u16 *)gBallTextures[dst]->palette)[i];
                u16 c1 = ((u16 *)gBallTextures[src]->palette)[j - 1];
                f32 r = (c0 >> 11) * t + (c1 >> 11) * (1.0f - t);
                f32 g = ((c0 & 0x7C0) >> 6) * t + ((c1 & 0x7C0) >> 6) * (1.0f - t);
                f32 b = ((c0 & 0x3E) >> 1) * t + ((c1 & 0x3E) >> 1) * (1.0f - t);

                c0 = (((s32)r << 11) + ((s32)g << 6) + ((s32)b << 1)) | 1;
                ((u16 *)gBallTextures[dst]->palette)[j * 16 + i] = c0;
            }
        }
    }
}

/* Runs the swap when exactly one of kind and the current mode is 6.  `old` is
 * s32, not s8: the ROM's `lb` already sign-extends and stores the result
 * straight into the s32 at 0x8029F588 (unk120), whereas an s8 local costs an lbu plus
 * an sll/sra pair to widen it again.
 *
 * D_8029F5CC is genuinely a bare scalar, and here that is measurable rather
 * than assumed: it is read and written in one basic block, and the ROM keeps
 * the folded lui/lw and lui/sw form instead of materialising the address. It
 * is gBallState's first byte past its end (+0x164), so this is what bounds
 * that object.
 *
 * The new mode goes to ballBlendPalette as gBallKind, read back after the
 * store, as ballUpdate passes it at both its calls: the ROM narrows it at
 * the call (sll/sra 24 at 0x801B3C68), and ballBlendPalette takes ints. */
void ballSetKind(s32 kind) {
    s32 i;
    s32 old;

    if ((kind == 6 && gBallKind != kind) || (gBallKind == 6 && kind != 6)) {
        struct ActSkel *model = D_8029F5CC;

        D_8029F5CC = gBall.model;
        gBall.model = model;
        actorUnlink(&gBall);
        actorLink(&gBall);
    }
    for (i = 1; i < 7; i++) {
        if (i != kind) {
            /* the fifteen words from gPlayerStats[5] (bullet.c's
             * gloverAddEffectTime walks them), entries 7..12 here */
            gPlayerStats[i + 11] = 0;
        }
    }
    old = gBallKind;
    gBallState.lookFrames = 0;
    gBallKind = kind;
    gBallState.prevKind = old;
    ballBlendPalette(gBallKind, old, 0);
}

/* The two timer stores being members of one object is what puts the
 * gBallState.growth store into the two idle cycles of the mode load's latency,
 * where the ROM has it.  As two separate globals they do not conflict, sched1
 * sinks the store past the table load, and seven source orderings all come
 * out 40/46.  The merge was forced independently by func_801B13CC. */
void ballEndGrowth(void) {
    sfxPlayAt(0xB0, &gBall.pos, 100, 128);
    gBallState.growth = 0.0f;
    powerUpStart(gBallKindPotion[gBallState.kind], -1);
    /* The ROM copies three floats here as one aggregate (three lw/sw) and
     * stores the fourth separately: an axis and an angle (axisAngleToQuat
     * takes them as such). This is one of the sites that gave Quat its
     * Vec3f first member (include/maths.h). */
    gBall.spin.xyz = D_801ED3E0.xyz;
    gBallState.unk160 = -20;
    gBall.spin.w = 2.0f;
    pclBurst(&gBall.pos, 5, 0x13);
}

void ballPlaceHitMarks(void) {
    s32 i;

    for (i = 0; i < gBallState.hits; i++) {
        gBallHitMarks[i].pos = gBall.pos;
        gBallHitMarks[i].scale = gBall.scale;
        gBallHitMarks[i].scale.x += sHitMarkScale;
        gBallHitMarks[i].scale.y += sHitMarkScale;
        gBallHitMarks[i].scale.z += sHitMarkScale;
        quatMul(&gBallHitMarks[i].orient, &gBall.orient, &gBallHitMarks[i].spin);
        *gBallHitMarks[i].stats = *gBall.stats;
    }
}

/* Advances the spawn cursor (Actor.unk0D8) toward the per-mode target distance
 * and fires two one-shot events.
 *
 * SPELLINGS forced by the ROM (both are this file's standing oracles):
 *  - the cursor is Actor.unk0D8, not a bare `ActCol *` -- see the note at its
 *    declaration; the member form reloads the pointer per statement (71/71), the
 *    scalar form hoists one load (35/71).
 *  - the mode is gBallState.kind, not the bare s8 gBallKind: the member access
 *    register-izes its address into the callee-saved $s0 (la $s0,gBallState+0x1F)
 *    because the two reads straddle the call, which the bare scalar does not do.
 *  - the compare is written cursor-first (unk058[0].unk18 > rank+0.7); the other order
 *    swaps the two cvt.d.s operands and the c.lt.d register pair.
 *
 * ARGUMENTS.  (f32 pieceSpeed, f32 targetStep, f32 radiusStep): pieceSpeed/targetStep arrive in $f12/$f14 as
 * the first two FP args, and radiusStep -- the third FP arg -- has no FP arg register
 * left under o32 so it comes in the GPR $a2 and is moved into $f22 with mtc1.
 * targetStep and radiusStep are live across the actorThrowPieces call, which is why cc1 holds
 * them in the callee-saved $f20/$f22; pieceSpeed is only forwarded to the call (as
 * $a3 via mfc1) so it never needs saving.
 *
 * THE 0.7 IS A DOUBLE.  The first comparison is done in double precision: the
 * ROM cvt.d.s both sides and adds the double literal 0.7 (0x3FE666666666666...,
 * pooled at 0x8010BAAC, 4 mod 8), written as the ordinary double literal it
 * was: fixup_asm pools it unaligned behind ballEndGrowth's 2.0f, where the
 * ROM has it.
 *
 * The second comparison is single precision (c.le.s): the per-mode threshold is
 * compared against the cursor's own unk058[0].unk1C with no conversion. */
static void ballShrink(f32 pieceSpeed, f32 targetStep, f32 radiusStep) {
    if ((f64) gBall.col->spheres[0].unk18 > (f64) gActBehRadius[gBallState.kind].sphereRadius + 0.7) {
        actorThrowPieces(&gBall, D_8029F460, 8, pieceSpeed);
    }
    gBall.col->spheres[0].unk1C -= targetStep;
    gBall.col->spheres[0].unk18 -= radiusStep;
    if (gBall.col->spheres[0].unk1C <= gActBehRadius[gBallState.kind].sphereRadius) {
        powerUpEnd(0xB);
    }
}
