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
 * stNewLevel's own D_80101148 and D_801011C8, inserted a four-byte pad at
 * 0x80101148 and shifted 109 bytes of strings. See that file for the
 * derivation of each owner.
 *
 * LOWER boundary 0x8011C7F0 -- PAD. The RSP boot blob ends at 0x8011C7EC with one zero word of padding.
 * That word is NOT a delay slot -- 0x8011C7E4 is a `j` and 0x8011C7E8 is
 * its slot -- so check_boundaries.py's SLOT caveat does not apply.
 * Independently, the blob's end address is spelled out by matching C: see
 * levplat.c's upper-seam note.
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
 *     of their own rather than reusing the caller's. freeScn went
 *     76/126 to 126/126 on that alone. If a stretch of a function looks like
 *     a verbatim copy of a sibling AND the frame is bigger than the locals
 *     explain, suspect an inlined call -- the two symptoms have one cause.
 *   - A chain of `if (x == k) return c;` statements followed by a value
 *     return puts the cross-jumped tail blocks in the wrong ORDER; cc1's own
 *     assembly shows the merged block placed after the value block. One
 *     `if/else if/.../else` chain assigning a single result variable fixes
 *     it (gameModeHasWorld, 11/18 to 18/18). And the single result variable is
 *     often required outright, where the ROM zeroes an accumulator in a
 *     branch's delay slot and returns it (levelIsBonus, 18/26 to 26/26).
 *     But do NOT collapse equality tests into one ||/&& chain when their
 *     constants are ADJACENT: fold's build_range_check merges them into one
 *     range test, so separate `beq`s mean separate tests in the source.
 *   - A standalone `D_*` GLOBAL_ASM unit lands AHEAD of the whole chunk of
 *     the function after it, so it is only correct for a literal below that
 *     function's own range. Use `function_owner:` for anything inside it.
 */
#include "common.h"
#include "types.h"
#include "actor.h"
#include "anim.h"
#include "ball.h"
#include "bullet.h"
#include "cameo.h"
#include "camera.h"
#include "cheat.h"
#include "collect.h"
#include "collide.h"
#include "debug.h"
#include "draw.h"
#include "input.h"
#include "jalloc.h"
#include "landload.h"
#include "levelcode.h"
#include "libsn.h"
#include "light.h"
#include "lzss.h"
#include "main.h"
#include "maths.h"
#include "menu.h"
#include "messages.h"
#include "nme.h"
#include "nmeai.h"
#include "nmetype.h"
#include "objbank.h"
#include "particle.h"
#include "platform.h"
#include "player.h"
#include "puzzle.h"
#include "records.h"
#include "savegame.h"
#include "sched.h"
#include "screen.h"
#include "shadow.h"
#include "sound.h"
#include "spike.h"
#include "texbank.h"
#include "text.h"
#include "title.h"
#include "water.h"
#include "wind.h"
#include "worldobj.h"

/* THIS OBJECT'S .bss, vram 0x801F7D90..0x801F95BC, defined here at the top of
 * the file (notes/code_8011C7F0_DATA.md). The block is one list in the order
 * the file FIRST DECLARES its variables, and eight of them are `static`,
 * which a header cannot declare ahead of the definition; so it stands above
 * every other declaration of them, include/game.h included (include/game.h's second
 * way out of its .bss rule; the header declares none of this file's .bss).
 * The Slide type stands with it because gEolSlides needs it here.
 *
 * WHICH ARE static, and why: notes/BSS_ALIGNMENT.md. A global of eight bytes
 * or more lands on 8; a static on the largest power of two dividing its size,
 * at most 4. The eight below each sit at 4 mod 8 directly behind the end of
 * the object before it, which only a static's alignment allows, and each is
 * used by this file alone. Nothing says which of the others were static. */
typedef struct Slide {
    /* 0x00 */ f32   x;
    /* 0x04 */ f32   y;
    /* 0x08 */ f32   speed;
    /* 0x0C */ s32   unk0C;
    /* 0x10 */ f32   targetX;
    /* 0x14 */ ScreenSpr *spr;
    /* 0x18 */ s16   delay;
    /* 0x1A */ s16   moving;
    /* 0x1C */ s32   fromRight;
} Slide; /* 0x20 */

static s32 sTitleText[14];
static s32 sLevelSelectCount;
static s32 sLevelSelectText[14];
static s32 sTimeTrialChanged;
static s32 sTimeTrialPrompt;
static s32 sTimeTrialText[14][3];
static s32 sTimeTrialLevels[48];
static s32 sTimeTrialCount;
static s32 sTimeTrialFirst;
static s16 sEolHoldTimer;
static s32 sEolAllGaribs;
static s32 sEolPrevBest;
static f32 sEowLetterY[100];
static f32 sEowLetterSpeed[100];
static char sEowLetters[100];
static u8 sEowLetterCount;
static s16 sEowLetterBounces[100];
static Backdrop *sEowBackdrop;
/* UNKNOWN: four bytes nothing references. The f32 behind them would sit at
 * 0x801F83DC without them; s32 is the smallest declaration that keeps it at
 * 0x801F83E0, not a recovered type. */
s32 D_801F83DC;
static f32 sOutroSummarySlide;
static Vec3f sMenuCamEye;
static Vec3f sMenuCamLook;
static Vec3f sMenuOrbitEye;
static Vec3f sMenuOrbitLook;
static TextEntry *D_801F8414[2];
static f32 sGameOverSpeed;
static f32 sGameOverY[2];
static s32 sCavePlatsUp;
static SfxSlot D_801F842C;
static s32 sPauseCheckpoint;
static s32 sPauseCheckpointCount;
static s32 sPauseRepeat;
static Plat *sPauseCheckpointPlat;
static u8 sPauseLineOn[2];
static u8 sPauseLines[4];
static u8 sPauseLineCount;
/* UNKNOWN: three bytes nothing references, between two u8. Three u8 are the
 * smallest declarations that keep sPauseTitleY in place (a u8[3] global would
 * be 2-aligned); what they were is not shown. */
u8 D_801F8461;
u8 D_801F8462;
u8 D_801F8463;
static u8 sPauseTitleY;
static Bullet *sOutroFireball;
static Vec3f D_801F846C;
static Backdrop *sOutroBackdrop;
static TextEntry *sIntroCaption;
static Bullet *sIntroFireballs[3];
static s32 sIntroFireballCount;
/* UNKNOWN: 0x740 bytes nothing references, exactly sixteen ObjBs' worth,
 * directly in front of the ScreenSpr array gPadSprites. Whether they are ObjBs the
 * ROM does not show; u8 is the smallest claim. */
u8 D_801F8490[0x740];
ScreenSpr gPadSprites[11];
Slide gEolSlides[7];
static LightNode sEowLight;
/* Used only by menu.c, slotsel.c, title.c, records.c and
 * namescr.c, never by this file: OWNERSHIP IS BY POSITION ONLY, among
 * this file's ObjBs. */
ScreenSpr gMenuCursor;
ScreenSpr D_801F9280;
ScreenSpr D_801F92F8;
ScreenSpr D_801F9370[3];
static f32 sLevelTime;
static ScreenSpr sEolGaribSpr;
ScreenSpr D_801F9548;

#include "game.h"

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

/* The vector macros (include/maths.h) are required in caveUpdate: the ball's
 * velocity (&gBall.vel) is set, measured and scaled through one
 * address, x at 0($s2) with y and z absolute and the position's x at
 * -0x24($s2) (0x80126064..0x80126124); with the same statements on the
 * members directly that function is 797 words for 810 (784/810 LCS).
 * Neutral in outroUpdate and introUpdate. */

f32  sqrtf(f32 x);

/* The three types src/code_8014FE88.c recovered for the scene-object table:
 * a 0x10-byte record per bank, holding the allocation to free, a live count,
 * and a pointer to 8-byte entries. Reproduced at its offsets. */

/* Two further arrays of records whose first member is the allocation
 * jfree frees. The strides are the ROM's own giv increments, 0xC and
 * 0x10; nothing else about either record is reached from here. */

extern Unk801F1B24 gPclTex[];

void modelFreeDeform(void *arg0);
extern Fog   gFog;
static s32   sStarFadeStepUp;
static s32   sStarFadeStepDown;

/* __inline in src/game/screen.c, which also emits the out-of-line copy this
 * object calls. */
void screenSprUnlink(ScreenSpr *node);
void sndStopAll(s32 arg0, s32 arg1);
s32  sndCountPlaying(s32 arg0);

/* Defined further down this same object. */
static void freeLevel2(s32 arg0);

/* The 0x1C-byte save slot src/game/savegame.c recovered, six of them at
 * gSaveSlots. Every offset that file names is unchanged (unk00/01/02 at 0-2,
 * unk0C, unk10) and the size is still 0x1C; this object reaches three more
 * members inside what that file left as padding, so pad03[9] is split into
 * one filler byte plus the words at +4 and +8, and pad11[11] into unk11 plus
 * ten. Widths from the opcodes: `lw` and a signed `srav` on +4 and +8, `lbu`
 * on +0x11. The member offsets themselves are NOT proved by the codegen --
 * the ROM reaches them as %lo(gSaveSlots + k), which assembles identically
 * whether the source said a member or a separate scalar. */

/* s32 in src/game/debug.c and src/game/main.c, both of which also
 * mask single bits out of it. */
/* 0x18-byte per-world records: the object bank and the texture bank the
 * world's levels load (loadLevel hands unk00 to objBankLoad and unk01
 * to texBankLoad), then the first and last level index. The base is
 * 0x801E7390: loadLevel reads `lb` at 0x801E7390 + w * 0x18 (0x8011DD1C)
 * and at 0x801E7391 + w * 0x18 (0x8011DCF4). This file used to base a `Band`
 * at the low bound, 0x801E7392. */
typedef struct World {
    /* 0x00 */ s8 objBank;
    /* 0x01 */ s8 texBank;
    /* 0x02 */ s8 levels[5];         /* levels: [0] the first and [2] the last of the world's own;
                                     * levelTransition picks [exitReason - 16] and [4] as the next level */
    /* 0x07 */ u8 pad07;
    /* 0x08 */ char backdrop[0x10];    /* a bitmap name: eowScn hands it to crcString (0x80122238) */
} World; /* 0x18 */

static World sWorlds[7];

/* 0x38-byte per-level records. The base is now PROVED at 0x801E6910, not at
 * the word this object first reached: levelSelect passes
 * gLevels + i*0x38 to sprintf("%s", ...) (0x8011E74C..E758), so a
 * NUL-terminated name starts each record. The word used as a bit position,
 * formerly spelled as a separate array D_801E693C at +0, is therefore unk2C
 * (0x801E693C - 0x801E6910 = 0x2C), and levelSelect also reads the byte at
 * +0x35 (lbu of D_801E6945 at 0x8011E928). Re-basing is byte-neutral for the
 * D_801E693C users (levelEndSave, levelDoneAnySlot): %lo(D_801E693C) and
 * %lo(gLevels + 0x2C) assemble to the same word, and both spellings are
 * one symbol per access, so alias analysis sees nothing new -- the full build
 * re-verifies with the rename. The name's length is a ceiling (the next
 * thing proved is the word at +0x2C), not a measured string length. */

extern Level gLevels[];

/* The per-actor graphics chain. 0x8028D8B0 is NOT a global of its own -- it
 * is gFadePlane.model, and 0x8028D9A0 is gFadeStar.model. The codegen proves
 * it rather than merely allowing it: as a bare `extern ActSkel *` a cached
 * pointer load is exempted by true_dependence's !MEM_IN_STRUCT_P clause, so
 * it survives the `sh ...,0x32($v1)` store and cse folds the second load
 * away, and fadeCreate builds 156 instructions against the ROM's 162
 * (76/162). As a struct member the two loads per block come back and it is
 * 162/162. fadeSetRgb, the only other user, is byte-neutral under the
 * rewrite. */

/* src/game/draw.c's Actor, at its offsets, with unkC8 typed as the
 * graphics chain this object walks (that file leaves it a Skel *). */

/* 0x80 bytes of 0xFFFFFFFF in main_data -- an 8x8 white RGBA16 tile, which is
 * what the 8/8/3/3 dimensions stored into gFadeTex[0] describe. */
static u8    sFadeTexels[0x80];
/* One record, and the array spelling is required: gFadeTex[0].pixels makes
 * expand_expr rewrite the ARRAY_REF as *(&array + off), which force_regs the
 * constant address -- the ROM's `la $s2,D_80297934` / `sw $v0,0($s2)`, from
 * which cse then derives &gFadeTex[0] as `addiu $s2,$s2,-0x1C` for the two
 * display-list stores. A plain `Texture gFadeTex;` emits the %lo macro store
 * and loses the shared address register. */
extern Texture   gFadeTex[];

/* The moving object of the list at 0x802904D4: src/game/platform.c's `Obj`
 * (and src/game/landload.c's `Plat`), with the members this object reaches.
 * It carries an actor at +0x80, so what this file used to name unkA6 and
 * unkB4[3] are act.unk26 and act.unk34; the SfxSlot at 0x164 starts on the
 * byte the actor ends and is the struct's tail. unk18 is the kind
 * levelExitObjUpdate switches on (`lw 0x18($s2)`), unk38 a record whose s16 at
 * +0x50 that function sets (0x80124A58). */

/* Reduced copies of three objects other files establish whole, with the
 * members this object reaches, under those files' names.
 *
 * The camera object at 0x8028F9C8 (src/game/camera.c's `Camera`): its own
 * actor at +4, the position it follows at +0x100, and the fixed-shot members
 * levelExitObjUpdate sets. This file used to declare unk004, unk100, unk12C and
 * unk15C as symbols of their own (D_8028F9CC, D_8028FAC8, D_8028FAF4,
 * D_8028FB24); every function matched that way is byte-identical with the
 * members.
 *
 * The 0x5AC-byte object at 0x8028FBD8 and the 0x164-byte one at 0x8029F468
 * (src/game/player.c's `Player` and `BallState`): unk20 was this file's
 * D_8028FBF8, unk574 its D_8029014C, unk124 its D_8029F58C. */

extern Camera gCamera;

/* BuzzerNode/BuzzerList and VentNode/VentList are src/game/worldobj.c's layouts with the
 * padding past what that file needed spelled out: its
 * `BuzzerList { BuzzerNode sentinel; u8 unk2C[0x54]; s32 count; }` is the same 0x84
 * bytes as a 0x80 BuzzerNode followed by the count, and likewise VentList. These two
 * and the list of bullets (BulletList, include/bullet.h) are walked through
 * sentinel.prev, which is src/game/worldobj.c's own idiom. */


void sndSetVolume(s32 arg0, s32 arg1);

static s32 sErrorTick;
static u8  sErrorHoldOff;

/* Eleven arguments: four in registers and seven on the stack at
 * 0x10..0x28($sp), with the two floats at 0x18 and 0x1C. The RGBA quadruple
 * is args 2-5, which the two call sites show directly -- one passes
 * FF/FF/9B/FF and the other FF/FF/FF/FF. */
void *textPrint(s16 x, s16 y, u8 r, u8 g, u8 b, u8 a, f32 sx, f32 sy, u8 state, void *text, u8 centered);


/* 4-byte difficulty records at 0x801E7500. From the DATA: main_data.data.s
 * holds {0x0A,0x28,0x1388}, {0x05,0x32,0x2710}, {0x03,0x3C,0x3A98}, {0,0,0}.
 * Only unk00 is reached from here, by an `lbu` at index * 4. A plain
 * `u8 gDifficulties[][4]` is byte-identical, so the struct is the data's shape
 * rather than something the codegen proves. */

/* src/game/landload.c's own spelling */
static f32   sMenuCamAngle;

f32  sinf(f32 x);

extern u8    D_801EC7EA;
/* The vector at 0x801E7630 is (0.0, 600.0, 900.0) in main_data and is a
 * SEPARATE object from the bare f32 at 0x801E762C: menuCameraUpdate reaches
 * 0x801E762C with the fully symbolic lui/%lo form at all six of its
 * references, which a struct member sharing an address pseudo could not do.
 * splat emits no label at 0x801E7630 because nothing relocates against the
 * base -- the ROM materialises %lo(D_801E7634) and derives the base as
 * $s0 - 4 -- so it is declared in linker_scripts/symbol_addrs.txt.
 * %lo(sMenuOrbitEyeBase + 4) and %lo(D_801E7634) assemble identically. */
static Vec3f sMenuOrbitEyeBase;
static Vec3f sMenuOrbitLookBase;
static f32   sMenuOrbitAngle;
static s32   sEolTick;
/* s32, as src/game/sched.c and src/game/main.c already declare it. */


/* The controller table, 0x190 bytes per port: Pad (include/input.h), as
 * src/game/input.c fills it in. This file used to base the array two bytes
 * in, at 0x801FAA92, with the stick's y as its first member; selLang
 * reads the stick's x (lh of gPads + 400x at 0x8012892C), so the record
 * starts where that file says it does. Byte-identical for every function
 * that was matched under the old spelling. */
extern Pad gPads[];
static s16 D_801E7668;
static s16 D_801E766A;

int  abs(int x);

/* Both of these have to be AGGREGATE references, and the reason is cse, not
 * style. expand_expr forces an aggregate's base into a register at offset 0 --
 * the ROM's `la $a0,sGameOverY` with four `0($a0)` accesses -- and
 * MEM_IN_STRUCT_P sets cse's `in_struct`, so `note_mem_written` marks the
 * `D_801F8414[i]->y` stores `nonscalar` and `invalidate_memory` drops the
 * cached values. That is what produces the ROM's reloads. Spelled as four
 * bare scalars, cse keeps the stored values and folds `sGameOverY + v` into
 * the already-computed sum: six instructions short for sGameOverY, and four
 * short plus a whole segment of wrong allocation for D_801F8414. By contrast
 * sGameOverSpeed stays a bare f32 -- symbolic at all four references and never
 * invalidated, which an aggregate at offset 0 would have changed. */

/* the 16-byte quaternion draw.c recovered */
extern f32    D_801F1A6C;
static s16    D_801E7468;   /* the summary screen's tick counter */
static s16    sOutroSummaryHoldOff;
extern s16    D_80299960;
static u8     sGameOverHoldOff;
extern char  *D_801EAB54[];
extern char  *D_801EAB60[];
extern char  *D_801EAB78[][3];

void   cameoStart(s32 arg0);
/* u8: two callers put `andi $a0,$a0,0xff` in the jal's delay slot. */
static u8   sTitleCursor;
static u8   sTitleRepeat;
static s32  sTitleCursorShown;
extern char *D_801EACE0;
/* levelSelect (the level-select screen). The cursor, the cursor value the
 * list was last built for (999 forces a rebuild) and the stick repeat delay:
 * all `lw`/`sw` words. sLevelSelectCount is the number of levels (42) and
 * sLevelSelectText the 14 sprite handles of this screen, both reached as plain
 * words and only from here, so they are declared as what this object sees
 * (they sit right after titleScn's own sTitleText handles, at [14] and
 * [15], but nothing in the code proves one aggregate). D_802846F8 is the
 * text buffer src/game/debug.c also sprintf()s into, declared the same
 * way. */
static s32  sLevelSelectCursor;
static s32  sLevelSelectShown;
static s32  sLevelSelectRepeat;
extern char D_802846F8[];
/* Called only from levelSelect here; both still ship as assembly
 * elsewhere, so the prototypes are the call sites' own shapes: two
 * immediates in $a0/$a1 (0x8011E8D0/E8D8) and no arguments. */
void sndSetMasterVolume(s32 arg0, s32 arg1);

void textQueueRemove(void *node);
/* Required by outroSummary. screenFadeSet's fifth parameter is SIGNED:
 * -30 reaches it as `addiu $v0,$zero,-0x1E`, which a u16 declaration cannot
 * emit. src/game/screen.c carried it as u16 -- the callee's own bytes do
 * not discriminate (an `sb` either way) -- and is corrected to s16 with
 * this landing; 0x801312D8 in prehistBossUpdate is the second contradicting
 * call site. hiScoreInsert is defined further down this same object. */
static void hiScoreInsert(s32 score);


void ballInit(void);
void platShadowsCreate(void);
s32  crcString(char *name);

/* The six-entry high-score table. The layout comes from the DATA, not from
 * codegen: asm/data/main_data.data.s at 0x801EA9E4 holds six 8-byte records,
 * a descending score followed by three initials and a NUL at +4, and the
 * backup copy at gHiScoresDefault is memcpy'd as 0x30 bytes in the already-matching
 * src/game/main.c -- 6 * 8 = 0x30 exactly. src/game/savegame.c defines
 * it so; src/game/main.c declares `extern u8 gHiScores[]`, which is not
 * a contradiction: it only hands it to memcpy as a byte blob. */

extern HiScore gHiScores[];

/* The entered initials, gInitials[3], are savegame.c's and declared in
 * include/savegame.h. */

/* The prototype src/code_8014F510.c already established. */
extern s32 sprintf(void *buf, void *fmt, ...);


/* The one-time and per-restart subsystem init runs. Every call site passes no
 * argument and ignores the result. */
void cameoListInit(void);




/* Per-level best time: a 6-byte record, the time at +0 and three entered
 * initials plus a NUL at +2. From the DATA, not codegen -- main_data.data.s
 * at 0x801E6790 holds thirty-two such records over the 0xC0 bytes
 * src/game/savegame.c checksums and EEPROM-writes as `extern u8
 * gBestTimes[]`. Not a contradiction: that file only hands the symbol over as
 * a length-counted blob, where both spellings are identical. */

extern LevelBest gBestTimes[];
/* An array, not a scalar. levelExitRequest materialises the address once and
 * reaches it three times through the register; the scalar spelling builds 70
 * instructions against the ROM's 69 (6/69), because three references at
 * offset 0 cost lui+lbu, lui+sb, lui+sb where the ROM has lui+addiu and three
 * 0($a1). splat has separately referenced labels at 0x801E7585 and
 * 0x801E7586, so a byte array is a supported reading of the object rather
 * than a wrapper invented around one byte. The single-reference uses
 * elsewhere in this file and in src/game/main.c are byte-identical either
 * way. */

/* Two adjacent word pairs, gPlayerStats[0..1] (include/player.h) and these.
 * The AGGREGATE reference is proved and the shape is not: as bare
 * `extern s32` the same true_dependence clause lets sched1 hoist the second
 * word's load above the store into gSaveSlots[i].unk04 and levelEndSave
 * reads 167/168; with both as aggregates it is 168/168. %lo(sym+4) and
 * %lo(sym_plus_4) assemble identically, so array versus members cannot be
 * told apart -- the array reading is supported, not proved, by gameInitNew
 * in this same object passing &gPlayerStats with a byte count. */
extern s32 D_80299394[];


/* The head of this object's .rodata run: the unreferenced 0x24-byte
 * "$Revision:" pair every source file in this ROM emits, written as the two
 * `#ident` lines it came from. cc1 puts them at the head of .rdata,
 * unlabelled and unaligned (src/game/input.c has the measurement,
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
    freeBackdrops();
}

/* Drains gBackdrops and re-heads it. Two copies of this loop exist in the
 * ROM and they are NOT the same code, which is what forces the shape here:
 * this one is reached by `jal` and shares one address register for the head
 * load and the sentinel (three words), while the copy at the tail of
 * freeScn is open-coded, keeps the symbolic form for the load and
 * materialises the sentinel separately (four words), and owns an extra stack
 * slot. That asymmetry is expand_inline_function: it does not go through
 * expand_expr's force_reg of a COMPONENT_REF's constant address, and an
 * inlined body's locals get slots of their own. Writing the loop out inside
 * freeScn scores 76/126; inlining it scores 126/126.
 *
 * So the open-coded copy comes from the `static __inline` helper below, NOT
 * from declaring this function `__inline`. That was tried and is excluded:
 * with `__inline` on freeBackdrops, cc1 also inlines the two calls in
 * titleScn's switch arms, where the ROM has real `jal`s, and
 * titleScn comes out 0x624 against the ROM's 0x5BC -- 104 bytes and 26
 * instructions long. A static helper is invisible to those call sites because
 * nothing else calls it.
 *
 * `next` has to be read before the node is freed, and `n` is this function's
 * only address-taken local: it lands at frame-vars offset 0 (0x10($sp), just
 * above the four-word outgoing argument area), which is why its address is
 * rematerialised as `addiu $a0,$sp,0x10` rather than kept in a callee-saved
 * register -- for an object at vars+0 expand_expr's ADDR_EXPR case returns
 * the bare virtual-stack-vars REG and no pseudo is ever allocated. */
void freeBackdrops(void) {
    Backdrop *n;
    Backdrop *next;

    for (n = gBackdrops.sentinel.next; n != &gBackdrops.sentinel; n = next) {
        next = n->next;
        jfree(&n);
    }
    backdropListInit();
}

/* The inlined twin of freeBackdrops above. It has no address of its own in
 * the ROM -- it is only ever open-coded, into freeScn -- so the name is
 * descriptive rather than recovered. */
static __inline void drainSceneList(void) {
    Backdrop *n;
    Backdrop *next;

    for (n = gBackdrops.sentinel.next; n != &gBackdrops.sentinel; n = next) {
        next = n->next;
        jfree(&n);
    }
    backdropListInit();
}

/* The 12-byte `lw/lw/sw/sw/lw/sw` with both addresses held in pseudos is
 * move_by_pieces, i.e. a whole-struct assignment -- three scalar assignments
 * would address each word symbolically. cc1 pools the three 50.0f uses into
 * one entry, which is why the run has only two literals here.
 *
 * `__inline`, not static: the body exists here, reached by `jal` from other
 * objects, and open-coded in stNewLevel further down this file
 * (0x801201BC..0x80120224, with a -700.0f and a 50.0f of its own in that
 * function's pool). Written out there the bytes are the same, so the ROM
 * does not decide between the call and the copy. */
__inline void func_8011C870(void) {
    D_802978E8.unk00 = D_801ED3C4;
    D_801EC7EA = 2;
    D_802978E8.unk00.y = -700.0f;
    D_802978E8.unk0C.x = 50.0f;
    D_802978E8.unk0C.y = 50.0f;
    D_802978E8.unk0C.z = 50.0f;
    jallocDump();
}

/* Per-level setup. The first function in this object to need the .rodata run:
 * it owns four strings and the -5000.0f in the pool, and could not have been
 * written while the run sat in main_rdata.
 *
 * `p->act.unk34.y` is 0xB8, the y of the position of the actor at +0x80
 * recovered at 0xB4 -- no new member is needed for it. The shared
 * `addiu $a1,$zero,0x2A` in the `beq`'s delay slot is reorg hoisting the
 * argument both calls to animPlay need; it is not a source-level
 * hoist. */
static void levelSetup(s32 level) {
    s32 i;
    Plat *p;

    playerInit(1);
    ballInit();
    camInit();
    debugPrint(sprintf(gDebugBuf, "IMP:level:%d\n", level));
    actorUpdateRadius(&gPlayerActor);
    actorUpdateRadius(&gBall);
    gViewFar = 1000;
    landLoad(level);
    if (level == LEVEL_CAVE) {
        for (i = gSaveSlots[gSaveSlotIndex].unk13 + 1; i < 8; i++) {
            p = platFind(i);
            p->act.alpha = 0;
            p->act.pos.y = -5000.0f;
            p->flags &= 0xFFFDFFFF;
        }
    }
    if (gGameState[0].level != LEVEL_SPACE_BOSS_2) {
        animPlay(&gPlayerActor, 0x2A, 1, 0, 0);
    }
    animPlay(&gBall, 0x2A, 1, 0, 0);
    platShadowsCreate();
    texFind(&gTexRestart, crcString("restart.bmp"), 0);
    for (i = 0; i < 50; i++) {
        texBlur((u8 *)gTexRestart->pixels, gTexRestart->width, gTexRestart->height);
    }
    texFind(&gTexBubble, crcString("bubble.bmp"), 0);
    texFind(&gRibbonTex, crcString("lightning.bmp"), 0);
}

/* Level teardown: stop the scene's sounds, free every bank's allocations and
 * the two object lists, then hand the whole upper region back to the heap.
 *
 * The 0x54 bound on the first loop is the giv's, not the source's: $s1 tracks
 * &gObjBanks[i].count and is compared against 0x8028F82C+0x54
 * (&gObjBanks[5].count), which is five 0x10-byte records. `gObjBanks[i].count` is reloaded after the call inside
 * the inner loop because the call invalidates the cached global.
 *
 * The heap hand-back is spelled exactly as src/game/main.c already spells
 * the same call byte-exactly. */
static void freeScn(void) {
    s32 i;
    s32 j;
    ScreenSpr *b;
    ScreenSpr *bnext;

    sndStopAll(3, 1);
    while (sndCountPlaying(3) != 0) {
    }
    stopDrawing("freescn");
    textQueueClear();
    debrisFree();
    for (i = 0; i < 5; i++) {
        for (j = 0; j < gObjBanks[i].count; j++) {
            modelFreeDeform(gObjBanks[i].entries[j].obj->root);
        }
        jfree(&gObjBanks[i].data);
        gObjBanks[i].count = 0;
    }
    for (i = 0; i < 5; i++) {
        jfree(&D_8028F7DC[i].unk00);
    }
    for (i = 0; i < 38; i++) {
        jfree(&gPclTex[i].unk00);
    }
    for (b = gScreenSprs.sentinel.next; b != &gScreenSprs.sentinel; b = bnext) {
        bnext = b->next;
        jfree(&b);
    }
    screenSprListInit();
    drainSceneList();
    textLoadFonts();
    actorFree(&gCamEye);
    actorFree(&gCamera.lookAt);
    jallocInit(&D_802B0D10, 0x80400000 - (s32)&D_802B0D10);
    objBankLoad(0);
    camInit();
}

/* The chained assignment is the ROM's own store order, not a choice: cc1
 * evaluates `a = b = c = 0` right to left, so the three `sb $zero` come out at
 * +2, +1, +0, which is what the ROM has. Three separate statements in source
 * order would emit r, g, b. */
void levelQuit(void) {
    gFog.r = gFog.g = gFog.b = 0;
    gGameState[0].fade = 300;
    sndStopAll(1, 1);
    while (sndCountPlaying(1) != 0) {
    }
    freeLevel2(1);
}

/* What loadLevel resets and loads. D_801EC7A4, gMusicVolumeNow, gCamZoom,
 * gShowPadSprites, gPadSprites, D_802AA720/798/828 and gViewFarSq are declared as
 * the files that own or share them do (main.c, menu.c,
 * camera.c, screen.c, worldobj.c, water.c). The
 * five bitmap handles are handed to texFind by address and typed like
 * this file's gTexRestart; water.c has gTexAiRipple and gTexAiWake as
 * s32. D_801EF494 and D_801EF894 are two of sound.c's cue tables,
 * passed by address only. */
extern char  *D_801F0124;
static s32    sSecretBankToggle;
extern ScreenSpr   gPadSprites[];
extern Texture *gTexShadow;
extern Texture *gTexAiWake;
extern Texture *gTexBlastRing;
extern Texture *gTexGlovePrint;
extern Texture *gTexAiRipple;
extern u8     D_801EF494[];
extern u8     D_801EF894[];
void screenObjInit(ScreenSpr *o, char *name, s32 x, s32 y, s32 depth, s32 arg5);
static s32  levelGetWorld(s8 level);
void cueTableSet(void *table);
static void levelSetup(s32 level);

/* The lists freeLevel2 empties. Each is declared with the node type of
 * the file that owns it (ListB, ListC, BulletList, VentList, BuzzerList, TipList,
 * BlurList, FootprintList, WindList, CollectList, ListJ, GaribList, SpikeList,
 * PuzzleList, Lights, Plat). */

/* What gCamColSphs points to: 0x24-byte records opening with two vectors
 * (outroUpdate reads the first of records 0..8 and both of record 0). */

extern s32    *D_8028DA38;
extern Vec3f   gViewUpRest;
extern Vec3f   gViewUp;
extern ScreenSpr    D_80289320;
extern ScreenSpr    D_8028F5A0;
extern ScreenSpr    D_8028F618;
extern ScreenSpr    D_8028F708;
extern ScreenSpr    D_8028DA40[];
extern ScreenSpr    D_8028F3D0[];
extern ScreenSpr    D_801F92F8;
void screenSprFree(ScreenSpr *node);
static void initLevelSystemsKeepBackdrops(void);

/* Frees a level: stops the sounds, releases the HUD sprites, every bank's
 * allocations, the enemies, the 120 props, and empties each of the game's
 * lists in turn; then the subsystem init run (with backdropListInit when arg0 is
 * non-zero, which is also when the scene list and D_8028F7DC are freed) and
 * the heap hand-back, as freeScn ends.
 *
 * What the ROM decided:
 *  - every list whose nodes are handed to jfree by address has a
 *    variable of its own: the frame has one slot per list, 0x10..0x64, in the
 *    order the `&` first appear in the source (the two inner lists of
 *    0x802994B0 before the outer one, 0x802993A0's inner before its outer).
 *    0x58 is the inlined drainSceneList()'s own `n`, on an 8-byte boundary as
 *    in func_801282BC. The lists walked without `&` (0x8026A148, 0x8029F210,
 *    0x802904D4) keep their node in a register.
 *  - the enemy loop indexes gNmes[i].ai.unk4C[j] directly. With a local
 *    `NmeAi *ai = &gNmes[i].ai` loop.c reduces the local itself and the
 *    function needs one register fewer: arg0 then gets $fp where the ROM
 *    keeps it in a stack slot (0x6C, reloaded at 0x8011D0E8, 0x8011D61C and
 *    0x8011D808), 222/719.
 *  - the three instruction arrays are all freed for j < 30 although the
 *    second has ten entries; the third overlaps it from its eleventh on. That
 *    is the ROM (the three givs at 0x8011D164..0x8011D16C run together).
 *  - where `next` is read: ahead of the sound test for 0x802903C0
 *    (0x8011D344), behind it for 0x802AA7A0 and 0x802AAF60 (0x8011D3FC,
 *    0x8011D698).
 *  - gBallState.hits is cleared inside the four-actor loop (sb at
 *    0x8011CE80, once per pass). */
static void freeLevel2(s32 arg0) {
    s32 i;
    s32 j;
    Action *a;
    Action *anext;
    Condition *b;
    Condition *bnext;
    Puzzle *h;
    Puzzle *hnext;
    Footprint *c;
    Footprint *cnext;
    AmbSnd *r;
    AmbSnd *rnext;
    BlurTrail *q;
    BlurTrail *qnext;
    Tip *p;
    Tip *pnext;
    BuzzerNode *o;
    BuzzerNode *onext;
    Seq *k;
    Seq *knext;
    ScreenSpr *ob;
    ScreenSpr *obnext;
    Spike *k2;
    Spike *k2next;
    Collect *c3;
    Collect *c3next;
    Water *j4;
    Water *j4next;
    Garib *e;
    Garib *enext;
    GaribGp *g;
    GaribGp *gnext;
    Wind *f;
    Wind *fnext;
    LightNode *l5;
    LightNode *l5next;
    VentNode *n;
    VentNode *nnext;
    Actor *act;
    Actor *actnext;
    Bullet *m;
    Bullet *mnext;
    Plat *plat;
    Plat *platnext;
    Spr *oa;
    Spr *oanext;

    gPlayer.inputLock = 0;
    gShowPadSprites = 0;
    gSfxVolumeNow = 0;
    gMusicVolumeNow = 0;
    sndSetMasterVolume(2, 0);
    sndSetMasterVolume(1, 0);
    for (i = 0; i < 2; i++) {
        if (gPlayer.sfx[i].handle != 0) {
            sfxSlotStop(&gPlayer.sfx[i]);
        }
        if (gBallState.sfx[i].handle != 0) {
            sfxSlotStop(&gBallState.sfx[i]);
        }
    }
    stopDrawing("freelevel2");
    gWorldFrozen = 0;
    gViewUpRest.x = 0.0f;
    gViewUpRest.y = 1.0f;
    gViewUpRest.z = 0.0f;
    gViewUp.x = 0.0f;
    gViewUp.y = 1.0f;
    gViewUp.z = 0.0f;
    for (i = 0; i < 4; i++) {
        jfree(&gBallHitMarks[i].stats);
        gBallState.hits = 0;
    }
    debrisFree();
    gViewFovTarget = 0x2D;
    gViewFov = 0x2D;
    jfree(&gCamColSphs);
    gPalAnimTexCount = 0;
    gCamera.shotTimer = 0;
    if (gPlayer.otherGlove != 0) {
        playerRestoreGlove();
    }
    if (gFrameIndex != 0) {
        D_8028DA38 = &D_80284E98;
    } else {
        D_8028DA38 = &D_80289398;
    }
    powerUpEndAll();
    ambSndStopAll();
    gPlayer.inputLock = 0;
    gGameState[0].cameoActive = 0;
    gScreenTick = 0;
    gModeFrames = 0;
    debugPrint(sprintf(gDebugBuf, "\n\nLevel Cleared\n"));
    memZero(gCamEye.col, 0x18C);
    textQueueClear();
    screenSprFree(&D_80289320);
    screenSprFree(&D_8028F5A0);
    screenSprFree(&D_8028F618);
    screenSprFree(&D_8028F708);
    for (i = 0; i < 5; i++) {
        screenSprFree(&D_8028DA40[i]);
    }
    for (i = 0; i < 4; i++) {
        screenSprFree(&D_8028F3D0[i]);
    }
    for (i = 0; i < 11; i++) {
        screenSprFree(&gPadSprites[i]);
    }
    screenSprFree(&D_802AA720);
    screenSprFree(&D_802AA828);
    screenSprFree(&D_802AA8A0);
    screenSprFree(&D_801F92F8);
    fgObjsFree();
    for (i = 0; i < 5; i++) {
        for (j = 0; j < gObjBanks[i].count; j++) {
            modelFreeDeform(gObjBanks[i].entries[j].obj->root);
        }
        jfree(&gObjBanks[i].data);
        gObjBanks[i].count = 0;
    }
    if (arg0 != 0) {
        for (i = 0; i < 5; i++) {
            jfree(&D_8028F7DC[i].unk00);
        }
    }
    for (i = 0; i < 38; i++) {
        jfree(&gPclTex[i].unk00);
    }
    for (i = 0; i < gNmeCount; i++) {
        for (j = 0; j < 30; j++) {
            jfree(&gNmes[i].ai.normal[j]);
            jfree(&gNmes[i].ai.conditional[j]);
            jfree(&gNmes[i].ai.attack[j]);
        }
        if (gNmes[i].sfx[0].handle != 0) {
            sfxSlotStop(&gNmes[i].sfx[0]);
        }
        if (gNmes[i].sfx[1].handle != 0) {
            sfxSlotStop(&gNmes[i].sfx[1]);
        }
        nmeFreeModel(&gNmes[i].actor, gNmes[i].actor.kind);
        actorFree(&gNmes[i].actor);
    }
    for (i = 0; i < 120; i++) {
        actorFreeBlocks(&gPcls[i].act, -1);
    }
    for (h = gPuzzleList.sentinel.next; h != &gPuzzleList.sentinel; h = hnext) {
        a = (Action *)h->actions.sentinel.next;
        hnext = h->next;
        for (; a != (Action *)&h->actions.sentinel; a = anext) {
            anext = (Action *)a->links.next;
            jfree(&a->cam);
            jfree(&a);
        }
        for (b = (Condition *)h->conds.sentinel.next; b != (Condition *)&h->conds.sentinel; b = bnext) {
            bnext = (Condition *)b->links.next;
            jfree(&b->volume);
            jfree(&b);
        }
        jfree(&h);
    }
    for (c = gFootprints.sentinel.prev; c != &gFootprints.sentinel; c = cnext) {
        cnext = c->prev;
        jfree(&c);
    }
    for (r = gAmbSnds.sentinel.prev; r != &gAmbSnds.sentinel; r = rnext) {
        rnext = r->prev;
        if (r->slot.handle != 0) {
            sfxSlotStop(&r->slot);
        }
        jfree(&r);
    }
    for (q = gBlurList.sentinel.prev; q != &gBlurList.sentinel; q = qnext) {
        qnext = q->prev;
        jfree(&q);
    }
    for (p = gTipList.sentinel.prev; p != &gTipList.sentinel; p = pnext) {
        pnext = p->prev;
        jfree(&p);
    }
    for (o = gBuzzerList.sentinel.prev; o != &gBuzzerList.sentinel; o = onext) {
        if (o->sfx.handle != 0) {
            sfxSlotStop(&o->sfx);
        }
        onext = o->prev;
        jfree(&o);
    }
    for (k = gCameos.head.next; k != &gCameos.head; k = knext) {
        knext = k->next;
        for (i = 0; i < k->count; i++) {
            jfree(&k->insts[i]);
        }
        jfree(&k);
    }
    for (ob = gScreenSprs.sentinel.next; ob != &gScreenSprs.sentinel; ob = obnext) {
        obnext = ob->next;
        screenSprFree(ob);
        ob->next = NULL;
        jfree(&ob);
    }
    screenSprListInit();
    for (k2 = gSpikeList.sentinel.prev; k2 != &gSpikeList.sentinel; k2 = k2next) {
        k2next = k2->prev;
        jfree(&k2);
    }
    for (c3 = gCollectList.sentinel.prev; c3 != &gCollectList.sentinel; c3 = c3next) {
        c3next = c3->prev;
        jfree(&c3);
    }
    for (j4 = gWaters.sentinel.prev; j4 != &gWaters.sentinel; j4 = j4next) {
        j4next = j4->prev;
        jfree(&j4);
    }
    gWaters.count = 0;
    for (g = gGaribGpList.sentinel.next; g != &gGaribGpList.sentinel; g = gnext) {
        e = g->list.sentinel.next;
        gnext = g->next;
        for (; e != &g->list.sentinel; e = enext) {
            enext = e->next;
            jfree(&e);
        }
        jfree(&g);
    }
    for (f = gWindList.sentinel.prev; f != &gWindList.sentinel; f = fnext) {
        fnext = f->prev;
        jfree(&f);
    }
    for (l5 = gLights.list.sentinel.next; l5 != &gLights.list.sentinel; l5 = l5next) {
        l5next = l5->next;
        jfree(&l5);
    }
    if (arg0 != 0) {
        drainSceneList();
    }
    for (n = gVentList.sentinel.prev; n != &gVentList.sentinel; n = nnext) {
        if (n->sfx.handle != 0) {
            sfxSlotStop(&n->sfx);
        }
        nnext = n->prev;
        jfree(&n);
    }
    actorFree(&gCamEye);
    actorFree(&gCamera.lookAt);
    actorFree(&gPlayerActor);
    actorFree(&gBall);
    actorFree(&gPlayer.unk030);
    actorFree(&gPlayer.probe);
    for (act = gActors.sentinel.next; act != &gActors.sentinel; act = actnext) {
        actnext = act->next;
        nmeFreeModel(act, act->kind);
        actorFree(act);
    }
    for (m = gBullets.sentinel.prev; m != &gBullets.sentinel; m = mnext) {
        mnext = m->prev;
        bulletFree(m);
    }
    for (plat = gPlatList.sentinel.unk00; plat != &gPlatList.sentinel; plat = platnext) {
        platnext = plat->unk00;
        platDestroy(plat, 0);
    }
    for (oa = gSprs.sentinel.next; oa != &gSprs.sentinel; oa = oanext) {
        oanext = oa->next;
        jfree(&oa);
    }
    sprListInit();
    jallocDump();
    textLoadFonts();
    gGameState[0].exitFlags &= ~1;
    lightsInit();
    footprintListInit();
    gNmeCount = 0;
    if (arg0 != 0) {
        initLevelSystems();
    } else {
        initLevelSystemsKeepBackdrops();
    }
    jallocInit(&D_802B0D10, 0x80400000 - (s32)&D_802B0D10);
    objBankLoad(0);
    camInit();
}



/* Loads a level: resets the per-level state, picks the texture and object
 * banks (the world's, from sWorlds, and the level's own, Level.objBank),
 * loads the HUD and effect bitmaps -- with the eleven controller-diagram
 * sprites when gDemoMode is 2 -- builds the scene (loadCommonModels,
 * levelSetup), starts the level's music and sets the squared draw
 * distance.
 *
 * What the ROM decided:
 *  - `if (level != 0x2C) ... else ...` that way round: the ROM lays the
 *    one-call arm first (beq / nop / j with `li $a0,1` in the slot at
 *    0x8011DDCC). With the test as `== 0x2C` it is a `bnel` and three words
 *    short (434/437 LCS).
 *  - the draw distance is a 46-way `switch (level)`, jtbl_80100FC0, with the
 *    squared gViewFar under the case labels and 40000.0f as the default
 *    (anything from 46 up takes the 40000.0f arm).
 *  - D_801F0124 is a `char *`: the byte at [10] is set to '1' plus
 *    nmeHubChickIndex()'s result, a digit in a file name.
 *  - 0x801FAB78 is gPads[port].sincePressed[2], "frames since the button last
 *    went down", set to 99999.
 * &gGameState[0].level in $s3 from 0x8011D8D0 to 0x8011DD4C and again in $s0
 * from 0x8011DDF0 is cse sharing the member's address along each path; every
 * access is written gGameState[0].level. */
void loadLevel(s32 level) {
    gWorldFrozen = 0;
    stopDrawing("loadlevel");
    D_801EC7A4 = 0;
    D_801E7468 = 0;
    gPlayerStats[1] = 0;
    D_8029F5D0 = 0;
    D_8029F968 = 0;
    gGameState[0].level = level;
    gCheatsOn &= ~(CHEAT_BIT(CHEAT_ENEMY_BALL) | CHEAT_BIT(CHEAT_LOW_GRAVITY) | CHEAT_BIT(CHEAT_BIG_BALL) |
                   CHEAT_BIT(CHEAT_FISH_EYE) | CHEAT_BIT(CHEAT_FROGGY));
    D_801F0124[10] = nmeHubChickIndex() + '1';
    gFrameInterval = 3;
    gSfxVolumeNow = 0;
    gMusicVolumeNow = 0;
    gCamZoom = 1;
    sndSetMasterVolume(2, 0);
    sndSetMasterVolume(1, 0);
    debugPrint(sprintf(gDebugBuf, "Loading Level: %s\n-----------------------------------------------\n", gLevels[level].name));
    gNmeCount = 0;
    nmeClearTypeCounts();
    texBankLoad(2);
    gShowPadSprites = 0;
    if (gDemoMode == 2) {
        gShowPadSprites = 1;
        texBankLoad(0x12);
        screenObjInit(&gPadSprites[0], "padnobut1.bmp", 0x2E, 0xB6, 0, 1);
        screenObjInit(&gPadSprites[1], "padnobut2.bmp", 0x5E, 0xB6, 0, 1);
        screenObjInit(&gPadSprites[2], "a_button.bmp", 0x5C, 0xAB, 0, 1);
        screenObjInit(&gPadSprites[3], "b_button.bmp", 0x55, 0xA4, 0, 1);
        screenObjInit(&gPadSprites[4], "z_button.bmp", 0x46, 0xC8, 0, 1);
        screenObjInit(&gPadSprites[5], "cu_button.bmp", 0x63, 0x98, 0, 1);
        screenObjInit(&gPadSprites[6], "cd_button.bmp", 0x63, 0xA4, 0, 1);
        screenObjInit(&gPadSprites[7], "cl_button.bmp", 0x5D, 0x9E, 0, 1);
        screenObjInit(&gPadSprites[8], "cr_button.bmp", 0x69, 0x9E, 0, 1);
        screenObjInit(&gPadSprites[9], "stick.bmp", 0xA0, 0x96, 0, 1);
        screenObjInit(&gPadSprites[10], "r_button.bmp", 0x67, 0x8E, 0, 1);
    }
    texFind(&gTexShadow, crcString("newshadow.bmp"), 1);
    texFind(&gTexAiRipple, crcString("ai_ripple.bmp"), 1);
    texFind(&gTexBlastRing, crcString("blastring.bmp"), 1);
    texFind(&gTexAiWake, crcString("ai_wake.bmp"), 1);
    texFind(&gTipSprites[0], crcString("mrtip.bmp"), 1);
    texFind(&gTipSprites[1], crcString("mrtip2.bmp"), 1);
    texFind(&gTexGlovePrint, crcString("gloveprnt.bmp"), 1);
    screenObjInit(&D_802AA720, "mrtip.bmp", 0, 0, 0, 1);
    screenObjInit(&D_802AA828, "tippane.bmp", 0, 0, 0, 1);
    gGameState[0].world = levelGetWorld(gGameState[0].level);
    if (gGameState[0].level < LEVEL_INTRO) {
        if (gGameState[0].level == LEVEL_WAYROOM) {
            texBankLoad(sWorlds[0].texBank);
        } else if (gGameState[0].level == LEVEL_PRESENT) {
            texBankLoad(0xC);
        } else {
            texBankLoad(sWorlds[gGameState[0].world].texBank);
        }
        objBankLoad(sWorlds[gGameState[0].world].objBank);
    } else {
        if (gGameState[0].level == LEVEL_INTRO) {
            cueTableSet(D_801EF494);
        }
        if (gGameState[0].level == LEVEL_OUTRO) {
            cueTableSet(D_801EF894);
        }
        texBankLoad(0xB);
    }
    if (gGameState[0].level == LEVEL_CARNIVAL_BONUS) {
        if (gCheatsOn & CHEAT_BIT(CHEAT_SECRET_CHEAT)) {
            sSecretBankToggle = 1 - sSecretBankToggle;
            texBankLoad(sSecretBankToggle + 0x10);
        } else {
            texBankLoad(0xF);
        }
    }
    if (level != LEVEL_FLYTHRU) {
        objBankLoad(1);
    } else {
        texBankLoad(0xD);
        objBankLoad(0x45);
    }
    objBankLoad(gLevels[gGameState[0].level].objBank);
    loadCommonModels();
    levelSetup(level);
    gGfxFrameCount = 0;
    if (gGameState[0].level == LEVEL_WAYROOM) {
        musicPlay(gLevels[sWorlds[gGameState[0].world].levels[0]].song);
    } else if (gDemoMode != 2 || gGameState[0].level == LEVEL_SPBTWEEN) {
        if (gGameState[0].mode == GAME_MODE_TIME_TRIAL) {
            musicPlay(0x19);
        } else {
            musicPlay(gLevels[level].song);
        }
    }
    switch (level) {
    case LEVEL_HUB_1: case LEVEL_HUB_2: case LEVEL_HUB_3: case LEVEL_HUB_4:
    case LEVEL_HUB_5: case LEVEL_HUB_6: case LEVEL_HUB_7: case LEVEL_HUB_8:
    case LEVEL_CAVE:
    case LEVEL_ATLANTIS_BOSS: case LEVEL_ATLANTIS_BONUS:
    case LEVEL_CARNIVAL_BOSS: case LEVEL_CARNIVAL_BONUS:
    case LEVEL_PIRATES_BOSS: case LEVEL_PIRATES_BONUS:
    case LEVEL_PREHIST_BOSS: case LEVEL_PREHIST_BONUS:
    case LEVEL_FEAR_BOSS: case LEVEL_FEAR_BONUS:
    case LEVEL_SPACE_BOSS_1:
    case LEVEL_SPACE_BOSS_2: case LEVEL_SPACE_BONUS: case LEVEL_WAYROOM: case LEVEL_PRESENT:
    case LEVEL_FLYTHRU: case LEVEL_FLYTHRU2:
        gViewFarSq = gViewFar * gViewFar;
        break;
    default:
        gViewFarSq = 40000.0f;
        break;
    }
    gPads[gPadPort].sincePressed[2] = 99999;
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
void titleScn(void) {
    s32 i;
    s32 line = 1;
    s32 spacing = 25;

    gGameState[0].mode = GAME_MODE_MENU;
    if (gScreenTick == 0) {
        textSetFont(0);
        gGameState[0].exitFlags = 0;
        D_80201004 = 0;
        gModeFrames = 0;
        sTitleCursor = 0;
        sTitleRepeat = 0;
        initLevelSystems();
        gCamera.follow = &D_801ED3C4;
        loadLevel(LEVEL_HUB_8);
        gFog.enable = 0;
        screenFadeIn();
        for (i = 13; i >= 0; i--) {
            sTitleText[i] = 0;
        }
        sTitleText[13] = textPrint(0xA0, line * spacing, 0xFF, 0xFF, 0xFF, 0xFF,
                                       0.8f, 0.8f, 0, D_801EACE0, 1);
        sTitleCursorShown = 999;
    }
    if (gModeFrames >= 26) {
        startDrawing("titlescn");
    }
    menuCameraUpdate();
    pauseMenuUpdate();
    if (sTitleCursorShown != sTitleCursor) {
        sTitleCursorShown = sTitleCursor;
        for (i = 0; i < 11; i++) {
            textQueueRemove(sTitleText[i]);
        }
        sTitleText[0] = textPrint(0xA0, 0x8C, 0xFF, 0xFF, 0xFF,
                                      (sTitleCursor == 0) ? 0xFF : 100,
                                      1.0f, 1.0f, 0, D_801EAD20[0][gGameState[0].language], 1);
        sTitleText[1] = textPrint(0xA0, 0xAA, 0xFF, 0xFF, 0xFF,
                                      (sTitleCursor != 1) ? 150 : 0xFF,
                                      1.0f, 1.0f, 0, D_801EAD20[1][gGameState[0].language], 1);
        sTitleText[2] = textPrint(0xA0, 0xC8, 0xFF, 0xFF, 0xFF,
                                      (sTitleCursor == 2) ? 0xFF : 150,
                                      1.0f, 1.0f, 0, D_801EAD20[2][gGameState[0].language], 1);
    }
    gScreenTick = gScreenTick + 1;
    if (sTitleRepeat == 0) {
        if (padABStartPressed(gPadPort) != 0) {
            screenFadeOut();
            sTitleRepeat = 200;
        }
    }
    if (gPads[gPadPort].stickY >= 51) {
        if (sTitleRepeat == 0) {
            if (sTitleCursor != 0) {
                sTitleCursor = sTitleCursor - 1;
                sTitleRepeat = 10;
            }
        }
    } else if (gPads[gPadPort].stickY < -50) {
        if (sTitleRepeat == 0) {
            if (sTitleCursor < 2) {
                sTitleCursor = sTitleCursor + 1;
                sTitleRepeat = 10;
            }
        }
    } else {
        sTitleRepeat = 0;
    }
    if (sTitleRepeat != 0) {
        sTitleRepeat = sTitleRepeat - 1;
    }
    if (screenFadeIsOut() != 0) {
        sTitleRepeat = 0;
        gScreenTick = 0;
        for (i = 0; i < 14; i++) {
            textQueueRemove(sTitleText[i]);
        }
        switch (sTitleCursor) {
        case 0:
            freeBackdrops();
            D_80201004 = 0;
            gModeFrames = 0;
            gFog.r = gFog.g = gFog.b = 0;
            gGameState[0].fade = 300;
            sndStopAll(1, 1);
            while (sndCountPlaying(1) != 0) {
            }
            freeLevel2(1);
            gameInitFromSlot();
            stopDrawing("titlescn");
            stNewLevel(gGameState[0].level);
            break;
        case 1:
            freeBackdrops();
            D_80201004 = 0;
            gModeFrames = 0;
            gFog.r = gFog.g = gFog.b = 0;
            gGameState[0].fade = 300;
            sndStopAll(1, 1);
            while (sndCountPlaying(1) != 0) {
            }
            freeLevel2(1);
            gameInitNew();
            stopDrawing("titlescn");
            stNewLevel(LEVEL_INTRO);
            break;
        case 2:
            gGameState[0].mode = GAME_MODE_LEVEL_SELECT;
            break;
        }
    }
}

/* The level-select screen (ROM 0x8011E51C..0x8011EAB4, 359 words; the debug
 * sibling of titleScn's title menu above, and built the same way: one
 * text sprite per visible line via textPrint, handles kept in an s32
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
 *   AS_OPT=-O1 SEGSCORE=1 tools/try_match.sh <extract> levelSelect '-O2 -G0'
 * (game code; notes/SDK_REGION_MAP.md puts 0x8011C7F0 in the game's own
 * -O1, non-SDK assembler region, so no SDK=1). 359/359.
 *
 * NOTE ON THE OLD NEAR-MISS. notes/nearmiss/func_8011E51C_331of359.c does not
 * hold this function: its body is a copy of titleScn (it re-scores 4/359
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
 *    reason as in titleScn: the ROM materialises 1 and 17 into $s2/$s7
 *    (0x8011E5A0/E5A8) rather than folding a constant y.
 *
 * 2. The cursor clamp is ONE statement,
 *    `sLevelSelectCursor = sLevelSelectCount - 1 > MAX0 ? MAX0 : sLevelSelectCount - 1`
 *    with MAX0 = `(sLevelSelectCursor > 0 ? sLevelSelectCursor : 0)` written out twice. The
 *    ROM (0x8011E93C..0x8011E988) computes MAX0 with cc1's own branch-free
 *    nor/sra/and, tests `slt MAX0, count-1` with beqz, and on the taken arm
 *    RELOADS sLevelSelectCursor and recomputes MAX0 (0x8011E968..E978) -- the
 *    double evaluation of a macro-style MIN(MAX()). Measured spellings of the
 *    same value: `C < M ? C : M` (the textbook MIN) 354 words (the select
 *    turns into branches); `M > C ? C : M` and `M >= C ? C : M` 75/359 (the
 *    slt operands swap); MAX0 as `cur < 0 ? 0 : cur` inside the MIN 365
 *    words (branches again instead of nor/sra/and).
 *
 * 3. The list loop runs `i` over cursor-3..cursor+3 re-reading sLevelSelectCursor in
 *    the bound (0x8011E800, every iteration: the calls clobber it), with
 *    `line` restarted at 0 and pre-incremented at the top of the body. That
 *    is the shape loop.c strength-reduces into the ROM's three givs: $s3 =
 *    &sLevelSelectText[line-1] stepped by 4 (0x8011E718), $s2 = line*spacing+0x37
 *    stepped by spacing (0x8011E720), and $s4 = i*0x38 for the level record
 *    (0x8011E818). `line = 0` sits before menuCameraUpdate() and lands in that
 *    call's delay slot (0x8011E660). The `0 <= i && i < sLevelSelectCount` guard,
 *    the odd-row b of `(i & 1) ? 0 : 0xFF` in a u8 (sltiu/negu at
 *    0x8011E738, re-extended with andi 0xFF at each use), the (s16) on y
 *    (sll/sra 16 at 0x8011E76C, 0x8011E7C4; dropping it loses those two pairs,
 *    357 words) and the (u8) on the pulse alpha (andi at 0x8011E7AC; dropping
 *    it, 358 words) are all read straight off the ROM. Spelling the handle
 *    store `(&sLevelSelectCount)[line]` or the colour `(i & 1) == 0 ? 0xFF : 0` is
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
 *    `alpha = gScreenTick * 40` 74/359 (u8) / 360 words (s32 with the cast);
 *    the plain literal 0xFF 365 words (no $fp: the 331/359 near-miss).
 *
 * Everything else is ordinary: the slot reset passes &gSaveSlots[6] with the
 * index already constant (la of gSaveSlots+0xA8 at 0x8011E520) but indexes
 * unk11 through a reloaded gSaveSlotIndex (lh at 0x8011E578, after the call);
 * the stick tests are two independent `if`s inside the repeat-delay `else`
 * (0x8011E854..0x8011E8CC: the first decrements from the cursor value
 * already in $a0, the second reloads); gPads[..].pressed[2] is Pad's
 * third "went down" byte (lbu of gPads+0x38 = 0x801FAAC8 at 0x8011E900); the
 * level record's +0x35 byte is Level.song (0x8011E928); the teardown tail
 * repeats titleScn's sequence including the right-to-left
 * `r = g = b = 0` chain (sb +2,+1,+0 at 0x8011EA04..EA14). */
void levelSelect(void) {
    s32 i;
    s32 line = 1;
    s32 spacing = 17;
    u8 col;
    s32 alpha;

    gSaveSlotIndex = 6;                                     /* 0x8011E568 sh */
    memZero(&gSaveSlots[6], sizeof(SaveSlot));    /* 0x8011E56C, a1 = 0x1C */
    gSaveSlots[gSaveSlotIndex].unk11 = DIFFICULTY_NORMAL;                   /* 0x8011E578..E594 */
    if (gScreenTick == 0) {                              /* 0x8011E5A4 */
        stopDrawing("levelselect");
        screenFadeIn();
        for (i = 13; i >= 0; i--) {                     /* 0x8011E5CC, pointer walk down from [13] */
            sLevelSelectText[i] = 0;
        }
        sLevelSelectText[11] = textPrint(0xA0, (line << 1) * spacing, 0xFF, 0xFF, 0xFF, 0xFF,
                                       1.0f, 1.0f, 0, "SELECT LEVEL", 1);   /* 0x8011E624 */
        startDrawing("levelseect");                    /* sic: the ROM's own string */
        sLevelSelectShown = 999;                               /* forces the first list build */
        sLevelSelectCount = 42;                                /* number of levels */
    }
    line = 0;                                           /* delay slot at 0x8011E660 */
    menuCameraUpdate();
    gScreenTick = gScreenTick + 1;                        /* 0x8011E67C..E684 */
    if (sLevelSelectShown != sLevelSelectCursor) {                     /* 0x8011E688 */
        for (i = 0; i < 11; i++) {                      /* 0x8011E698 */
            textQueueRemove(sLevelSelectText[i]);
        }
    }
    textSetFont(1);
    for (i = sLevelSelectCursor - 3; i <= sLevelSelectCursor + 3; i++) {   /* 0x8011E6C4 / exit test 0x8011E800 */
        line++;
        if (i >= 0 && i < sLevelSelectCount) {                 /* 0x8011E71C, 0x8011E730 */
            col = (i & 1) ? 0 : 0xFF;                   /* 0x8011E734..E73C */
            sprintf(D_802846F8, "%s", gLevels[i].name);  /* 0x8011E754 */
            if (i == sLevelSelectCursor) {                      /* 0x8011E764, reloaded after sprintf */
                sLevelSelectText[line - 1] = textPrint(0xA0, (s16)(line * spacing + 0x37), 0xFF, 0xFF, col,
                                                     (u8)(gScreenTick * 40), 1.4f, 1.4f, 1, D_802846F8, 1);
            } else if (sLevelSelectShown != sLevelSelectCursor) {      /* 0x8011E7C0 */
                alpha = 0xFF;                           /* see point 4: hoisted into $fp */
                sLevelSelectText[line - 1] = textPrint(0xA0, (s16)(line * spacing + 0x37), 0xFF, 0xFF, col,
                                                     alpha, 1.0f, 1.0f, 0, D_802846F8, 1);
            }                                           /* both calls cross-jump to 0x8011E7F4 */
        }
    }
    textSetFont(0);                                   /* 0x8011E81C */
    sLevelSelectShown = sLevelSelectCursor;                            /* 0x8011E838 */
    if (sLevelSelectRepeat != 0) {                              /* 0x8011E83C: repeat delay */
        sLevelSelectRepeat--;
    } else {
        if (gPads[gPadPort].stickY >= 51) {       /* 0x8011E87C slti 0x33 */
            sLevelSelectCursor--;
            sLevelSelectRepeat = 1;
        }
        if (gPads[gPadPort].stickY < -50) {       /* 0x8011E8A8 slti -0x32 */
            sLevelSelectRepeat = 1;
            sLevelSelectCursor++;
        }
    }
    sndSetMasterVolume(2, 20000);                            /* 0x8011E8D4 */
    if (gPads[gPadPort].pressed[2] != 0) {            /* 0x8011E900 */
        musicPlay(gLevels[sLevelSelectCursor].song);    /* 0x8011E92C */
    }
    menuFadeUpdate();
    sLevelSelectCursor = sLevelSelectCount - 1 > (sLevelSelectCursor > 0 ? sLevelSelectCursor : 0)
                     ? (sLevelSelectCursor > 0 ? sLevelSelectCursor : 0)
                     : sLevelSelectCount - 1;                  /* point 2: 0x8011E93C..E988 */
    if (sLevelSelectRepeat == 0) {                              /* 0x8011E98C */
        if (padABStartPressed(gPadPort) != 0) {
            screenFadeOut();
            sLevelSelectRepeat = 200;
        }
    }
    if (screenFadeIsOut() != 0) {                         /* 0x8011E9C0: confirm */
        sLevelSelectRepeat = 0;
        gCamera.shotTimer = 0;
        freeBackdrops();
        D_80201004 = 0;
        gModeFrames = 0;
        gFog.r = gFog.g = gFog.b = 0;
        gGameState[0].fade = 300;
        sndStopAll(1, 1);
        while (sndCountPlaying(1) != 0) {                 /* 0x8011EA28 */
        }
        freeLevel2(1);
        gameInitNew();
        stopDrawing("levelselec");                    /* sic */
        gSavedBallLevel = -1;                                /* 0x8011EA68 */
        stNewLevel(sLevelSelectCursor);                      /* 0x8011EA6C */
    }
}


/* The time-trial screen's state (timeTrial): whether a time was reset
 * and whether the "reset?" prompt is up; its text handles, three to a line;
 * the levels that have a best time to show (48 at most), how many, and the
 * first; the cursor, the cursor the list was last built for, and the stick's
 * repeat delay (whose sign also carries the choice out of the screen: 200
 * to play, -200 to leave). D_801EAE70 holds the screen's messages, three
 * languages each, indexed flat; the world names behind them are an array of
 * their own -- see the function. */
static s32   sTimeTrialCursor;
static s32   sTimeTrialShown;
static s32   sTimeTrialRepeat;
extern char *D_801EAEAC[][3];
static void freeLevel2(s32 arg0);

/* The time-trial screen: the levels with a best time, seven lines at a time
 * around the cursor ("world n", the time as m:ss, the initials), the
 * selected line pulsing; button 2 asks to reset the selected time to its
 * default (gBestTimesDefault) and asks again; button 0 plays the level; button 1
 * backs out. Built like levelSelect above it.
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
 *  - D_801EADF8[13][lang] is one array with [10][lang]: with 0x801EAE94 as a
 *    symbol of its own the function is 973 words. 0x801EAEAC, the world
 *    names, is NOT part of it: as D_801EADF8[15 + world][lang] its address
 *    is related to the others and hoisted (954/975); the ROM forms it by
 *    itself inside the loop (0x8011EED8).
 *  - the times are `(s16)(t / 60)` and `(s16)(t % 60)` on the s16 member
 *    (the sll/sra pairs at 0x8011EFA8 and 0x8011EFC0).
 *  - the "no times" message is a three-way `switch` on the language with the
 *    call in every arm (1.0f for language 0, 0.8f for the others); its alpha
 *    is a u8 local assigned from the float (the unsigned conversion, then
 *    `andi 0xFF` at the merged call; 906/975 LCS as an s32).
 *  - the reset is a struct assignment between two LevelBest arrays (lwl/lwr
 *    and an lh: six bytes at alignment 2); gBestTimesDefault is `u8[]` in
 *    include/game.h and is cast.
 *  - unlike levelSelect, a literal 0xFF for the unselected lines' alpha is
 *    byte-identical to a local here (there is no register left to hoist it
 *    into), so there is none. `spacing` is a local all the same: with a
 *    literal 18 the products are shifts and adds (934/975 LCS), where the
 *    ROM multiplies by a register.
 * "%d:%02d" is also eolScn's; cc1 pools it here, with the first
 * function that uses it. */
void timeTrial(void) {
    char buf[32];
    s32 i;
    s32 j;
    s32 line = 1;
    s32 spacing = 18;
    u8 col;
    u8 fade;

    gSaveSlotIndex = 6;
    memZero(&gSaveSlots[6], sizeof(SaveSlot));
    gSaveSlots[gSaveSlotIndex].unk11 = DIFFICULTY_TIME_TRIAL;
    pauseMenuUpdate();
    gGameState[0].exitFlags = 0;
    if (gScreenTick == 0) {
        stopDrawing("timetrial");
        sTimeTrialChanged = 0;
        sTimeTrialPrompt = 0;
        screenFadeIn();
        for (i = 0; i < 14; i++) {
            for (j = 2; j >= 0; j--) {
                sTimeTrialText[i][j] = 0;
            }
        }
        sTimeTrialText[11][0] = textPrint(0xA0, (line << 1) * spacing, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 0,
                                          D_801EADB0[2][gGameState[0].language], 1);
        sTimeTrialRepeat = 0;
        sTimeTrialShown = 999;
        sTimeTrialCount = 0;
        for (j = 0; j < 48; j++) {
            if (levelIsStage(j) != 0 && levelDoneAnySlot(j) != 0) {
                if (sTimeTrialCount == 0) {
                    sTimeTrialFirst = j;
                }
                sTimeTrialLevels[sTimeTrialCount++] = j;
            }
        }
        textSetFont(1);
        sTimeTrialText[12][0] = textPrint((s16)(0x104 - textWidth(D_801EADF8[10][gGameState[0].language], 1.0f, 1.0f) / 2),
                                          0xCA, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 0,
                                          D_801EADF8[10][gGameState[0].language], 0);
        if (sTimeTrialCount != 0) {
            sTimeTrialText[13][0] = textPrint(0x28, 0xCA, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 0,
                                              D_801EADF8[13][gGameState[0].language], 0);
        }
        textSetFont(0);
        startDrawing("timetrial");
    }
    menuCameraUpdate();
    gScreenTick++;
    if (sTimeTrialShown != sTimeTrialCursor) {
        for (i = 0; i < 11; i++) {
            for (j = 0; j < 3; j++) {
                textQueueRemove(sTimeTrialText[i][j]);
            }
        }
    }
    textSetFont(1);
    line = 0;
    for (i = (sTimeTrialCursor - 3 > sTimeTrialCount - 7) ? sTimeTrialCount - 7 : sTimeTrialCursor - 3; i < sTimeTrialCount && line < 7; i++) {
        if (i >= 0 && i < 48) {
            line++;
            col = (line & 1) ? 0 : 0xFF;
            sprintf(D_802846F8, "%s %d", D_801EAEAC[(sTimeTrialLevels[i] - 10) / 5][gGameState[0].language],
                    (sTimeTrialLevels[i] - 10) % 5 + 1);
            sprintf(buf, "%d:%02d", (s16)(gBestTimes[gLevels[sTimeTrialLevels[i]].progressIndex].score / 60),
                    (s16)(gBestTimes[gLevels[sTimeTrialLevels[i]].progressIndex].score % 60));
            if (i == sTimeTrialCursor) {
                if (sTimeTrialPrompt != 0) {
                    sTimeTrialText[line - 1][0] = textPrint(0x28, (s16)(line * spacing + 0x2A), 0xFF, 0xFF, 0xFF,
                                                            (u8)(gScreenTick * 40), 1.0f, 1.3f, 1,
                                                            D_801EADF8[13][gGameState[0].language], 0);
                    sTimeTrialText[line - 1][1] = textPrint(0xAA, (s16)(line * spacing + 0x2A), 0xFF, 0xFF, 0xFF,
                                                            (u8)(gScreenTick * 40), 1.0f, 1.3f, 1,
                                                            D_801EADF8[10][gGameState[0].language], 0);
                } else {
                    sTimeTrialText[line - 1][0] = textPrint(0x28, (s16)(line * spacing + 0x2A), 0xFF, 0xFF, col,
                                                            (u8)(gScreenTick * 40), 1.0f, 1.3f, 1, D_802846F8, 0);
                    sTimeTrialText[line - 1][1] = textPrint(0xAA, (s16)(line * spacing + 0x2A), 0xFF, 0xFF, col,
                                                            (u8)(gScreenTick * 40), 1.0f, 1.3f, 1, buf, 0);
                    sTimeTrialText[line - 1][2] = textPrint(0xFA, (s16)(line * spacing + 0x2A), 0xFF, 0xFF, col,
                                                            (u8)(gScreenTick * 40), 1.0f, 1.3f, 1,
                                                            gBestTimes[gLevels[sTimeTrialLevels[i]].progressIndex].name, 0);
                }
            } else if (sTimeTrialShown != sTimeTrialCursor) {
                sTimeTrialText[line - 1][0] = textPrint(0x28, (s16)(line * spacing + 0x2D), 0xFF, 0xFF, col, 0xFF,
                                                        1.0f, 1.0f, 0, D_802846F8, 0);
                sTimeTrialText[line - 1][1] = textPrint(0xAA, (s16)(line * spacing + 0x2D), 0xFF, 0xFF, col, 0xFF,
                                                        1.0f, 1.0f, 0, buf, 0);
                sTimeTrialText[line - 1][2] = textPrint(0xFA, (s16)(line * spacing + 0x2D), 0xFF, 0xFF, col, 0xFF,
                                                        1.0f, 1.0f, 0,
                                                        gBestTimes[gLevels[sTimeTrialLevels[i]].progressIndex].name, 0);
            }
        }
    }
    textSetFont(0);
    if (sTimeTrialCount == 0) {
        switch (gGameState[0].language) {
        case LANGUAGE_ENGLISH:
            fade = sineWave(5.0f, gScreenTick, 0) * 95.0f + 160.0f;
            textPrint(0xA0, 100, 0xFF, 0xFF, 0xFF, fade, 1.0f, 1.0f, 1, D_801EAD20[11][gGameState[0].language], 1);
            break;
        case LANGUAGE_FRENCH:
            fade = sineWave(5.0f, gScreenTick, 0) * 95.0f + 160.0f;
            textPrint(0xA0, 100, 0xFF, 0xFF, 0xFF, fade, 0.8f, 0.8f, 1, D_801EAD20[11][gGameState[0].language], 1);
            break;
        case LANGUAGE_GERMAN:
            fade = sineWave(5.0f, gScreenTick, 0) * 95.0f + 160.0f;
            textPrint(0xA0, 100, 0xFF, 0xFF, 0xFF, fade, 0.8f, 0.8f, 1, D_801EAD20[11][gGameState[0].language], 1);
            break;
        }
    }
    sTimeTrialShown = sTimeTrialCursor;
    if (sTimeTrialRepeat != 0) {
        sTimeTrialRepeat--;
    } else if (sTimeTrialPrompt == 0) {
        if (gPads[gPadPort].stickY >= 51) {
            if (sTimeTrialCursor > 0) {
                sfxPlay(0xD4, 100, 0x80, 0x80);
                sTimeTrialCursor--;
            }
            sTimeTrialRepeat = 3;
        }
        if (gPads[gPadPort].stickY < -50) {
            if (sTimeTrialCursor < sTimeTrialCount - 1) {
                sfxPlay(0xD4, 100, 0x80, 0x80);
                sTimeTrialCursor++;
            }
            sTimeTrialRepeat = 3;
        }
    }
    menuFadeUpdate();
    sTimeTrialCursor = sTimeTrialCount - 1 > (sTimeTrialCursor > 0 ? sTimeTrialCursor : 0)
                     ? (sTimeTrialCursor > 0 ? sTimeTrialCursor : 0)
                     : sTimeTrialCount - 1;
    if (sTimeTrialRepeat == 0) {
        if (gPads[gPadPort].pressed[2] != 0 && sTimeTrialCount != 0) {
            if (sTimeTrialPrompt == 0) {
                sfxPlay(0xD8, 100, 0x80, 0x80);
                sTimeTrialPrompt = 1;
            } else {
                sfxPlay(0xD8, 100, 0x80, 0x80);
                gBestTimes[gLevels[sTimeTrialLevels[sTimeTrialCursor]].progressIndex] =
                    ((LevelBest *)gBestTimesDefault)[gLevels[sTimeTrialLevels[sTimeTrialCursor]].progressIndex];
                sTimeTrialChanged = 1;
                sTimeTrialPrompt = 0;
            }
        }
        if (gPads[gPadPort].pressed[0] != 0 && sTimeTrialCount != 0) {
            sfxPlay(0xD8, 100, 0x80, 0x80);
            gWorldFrozen = 1;
            screenFadeOut();
            sTimeTrialRepeat = 200;
        } else if (gPads[gPadPort].pressed[1] != 0 ||
                   (gPads[gPadPort].pressed[0] != 0 && sTimeTrialCount == 0)) {
            sfxPlay(0xD9, 100, 0x80, 0x80);
            if (sTimeTrialPrompt != 0) {
                sTimeTrialPrompt = 0;
            } else {
                gWorldFrozen = 1;
                screenFadeOut();
                sTimeTrialRepeat = -200;
            }
        }
    }
    if (screenFadeIsOut() != 0) {
        stopDrawing("timetrial");
        gCamera.shotTimer = 0;
        freeBackdrops();
        gScreenTick = 0;
        D_80201004 = 0;
        gModeFrames = 0;
        gFog.r = gFog.g = gFog.b = 0;
        gGameState[0].fade = 300;
        sndStopAll(1, 1);
        while (sndCountPlaying(1) != 0) {
        }
        freeLevel2(1);
        if (sTimeTrialChanged != 0) {
            saveStoreTimes();
            saveStoreChecksums();
        }
        if (sTimeTrialRepeat > 0) {
            gameInitNew();
            stopDrawing("timetrial");
            gGameState[0].mode = GAME_MODE_LEVEL;
            gSavedBallLevel = -1;
            stNewLevel(sTimeTrialLevels[sTimeTrialCursor]);
        } else {
            gGameState[0].mode = GAME_MODE_MENU;
            gMenuState = 1;
            gMenuStep = 0;
        }
    }
}

/* Starts a fresh run. Three spellings here are pinned by exclusion:
 *
 * The `unk04 = unk12 = 0` chain is required (89/102 as two statements). A
 * QImode store to a varying address sets cse's `writes_ptr->all` and kills
 * EVERY cached memory reference, scalars included, because ANSI lets char *
 * alias anything; an SImode store into a struct array only sets `nonscalar`.
 * So the `sb` at +0x12 kills the cached `lh gSaveSlotIndex` and the `sw` at +0x04
 * does not. The ROM shares one index across +0x12 and +0x04 and reloads only
 * for +0x13, which happens only if the +0x04 address was computed before the
 * inner store was expanded -- that is the chain.
 *
 * The clearing loop walks a pointer and `i` is initialised FIRST. Indexing
 * (`gGameState[0].worldDone[i] = 0`) keeps the symbolic `sb $0,SYM($a2)` form and
 * loses the ROM's pointer giv (67/102); declaring the pointer before the
 * `for` gives the right instructions but swaps $a2/$a3 (89/102), because
 * local-alloc breaks a tie on birth order and the pointer is then born first.
 *
 * unk05's base is proved at 0x801E7535 rather than 0x801E7534: gameInitFromSlot
 * below reduces the same array to a giv starting at 0x801E7536 with the
 * counter at 1 and the bound `slti 0x7`, so base + 1 = 0x7536. A base at
 * 0x7534 would need `slti 0x8`.
 *
 * The Vec3f zeroing is again a right-to-left chain: the stores come out
 * 0xE0, 0xDC, 0xD8. */
void gameInitNew(void) {
    s32 i;
    s8 *p;

    gSavedBallLevel = -1;
    gGaribTotal = 0;
    gSavedBallPos.x = gSavedBallPos.y = gSavedBallPos.z = 0.0f;
    gSaveSlots[gSaveSlotIndex].unk18 = gSfxVolume;
    gSaveSlots[gSaveSlotIndex].unk1A = gMusicVolume;
    for (i = 6, p = &gGameState[0].worldDone[6]; i >= 0; i--) {
        *p-- = 0;
    }
    gSaveSlots[gSaveSlotIndex].unk04 = gSaveSlots[gSaveSlotIndex].unk12 = 0;
    gSaveSlots[gSaveSlotIndex].unk13 = 0;
    gGameState[0].prevWorld = WORLD_HUB;
    gGameState[0].world = WORLD_HUB;
    gGameState[0].exitFlags = 0;
    gPlayer.idleFrames = 0;
    memZero(gPlayerStats, 100);
    gSaveSlots[gSaveSlotIndex].unk10 = gPlayerStats[2] =
        gDifficulties[gSaveSlots[gSaveSlotIndex].unk11].lives;
    gPlayerStats[3] = 3;
    gPlayerStats[22] = 15;
    gCamera.follow = &gPlayerActor.pos;
    gCamera.wantDist = 180.0f;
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
 * `gGameState[0].level = ...unk13;` sits where the LOAD is in the ROM, not
 * where the store is (102/118 if moved to the store's position). This
 * CORRECTS the store-order oracle as tools/MATCHING_GUIDE.md states it:
 * stores to DISTINCT FIXED globals have output_dependence 0, because two
 * different symbol_refs never conflict in memrefs_conflict_p, so sched1 does
 * reorder them freely. The oracle only holds for stores sched1 cannot prove
 * disjoint -- through a pointer, or into the same object. Same reason the
 * `?:` for gPlayerStats[2] has to precede the `[3]` store: written the other
 * way round the store is emitted ahead of the branch and in symbolic form,
 * 55/118.
 *
 * The camera's two members (0x8028FAC8, 0x8028FB24) are written after
 * `gPlayerStats[0] = ...unk0C`, as gameInitNew has them behind its own
 * gPlayerStats stores. While this file declared them as two scalars the
 * function matched with the camera pointer written ahead of that statement
 * (a scalar store floats past the varying load; a member's does not): with
 * the members, all 120 orders of the five statements from `[3] = 3` were
 * built and only this one and the one with the last two swapped are the
 * ROM's (107/118 for the old order). */
void gameInitFromSlot(void) {
    s32 i;

    gGaribTotal = 0;
    gSfxVolume = gSaveSlots[gSaveSlotIndex].unk18;
    gMusicVolume = gSaveSlots[gSaveSlotIndex].unk1A;
    for (i = 1; i < 7; i++) {
        if ((gSaveSlots[gSaveSlotIndex].unk04 >> ((i - 1) * 5 + 3)) & 1) {
            gGameState[0].worldDone[i] = 1;
        } else {
            gGameState[0].worldDone[i] = 0;
        }
    }
    gGameState[0].prevWorld = WORLD_HUB;
    gGameState[0].world = WORLD_HUB;
    gGameState[0].level = gSaveSlots[gSaveSlotIndex].unk13;
    gGameState[0].exitFlags = 0;
    gSavedBallLevel = -1;
    gPlayer.idleFrames = 0;
    memZero(gPlayerStats, 100);
    gPlayerStats[2] = (gSaveSlots[gSaveSlotIndex].unk10 < 3)
                        ? 3
                        : gSaveSlots[gSaveSlotIndex].unk10;
    gPlayerStats[3] = 3;
    gPlayerStats[22] = 15;
    gPlayerStats[0] = gSaveSlots[gSaveSlotIndex].unk0C;
    gCamera.follow = &gPlayerActor.pos;
    gCamera.wantDist = 180.0f;
    gInitials[0] = gSaveSlots[gSaveSlotIndex].unk00;
    gInitials[1] = gSaveSlots[gSaveSlotIndex].unk01;
    gInitials[2] = gSaveSlots[gSaveSlotIndex].unk02;
}

/* Resets two per-level counters. `__inline`, not static, on the same
 * evidence as func_8011C870: out of line here and open-coded in
 * stNewLevel (0x8012022C..0x80120238); written out there the bytes are the
 * same. */
__inline void func_8011FD64(void) {
    gPlayer.idleFrames = 0;
    gPlayerStats[22] = 15;
}

/* The same 21-call init run as initLevelSystemsKeepBackdrops below, with one extra call at
 * the end. The two are a genuine source duplicate pair rather than one
 * calling the other: both open-code the whole run, and the only difference in
 * the ROM is the trailing `jal backdropListInit`.
 *
 * `__inline`, not static: freeLevel2 and titleScn, above this
 * definition, reach it by `jal`; stNewLevel and func_801282BC, below it,
 * carry the 22 calls open-coded. (Written out in those two the bytes are the
 * same; this file used to write them out in func_801282BC.) */
__inline void initLevelSystems(void) {
    screenSprListInit();
    lightsInit();
    func_80188FB4();
    footprintListInit();
    sprListInit();
    actorListsInit();
    bulletListInit();
    waterListInit();
    windListInit();
    platListInit();
    ventListInit();
    platListInit();
    puzzleListInit();
    spikeListInit();
    garibGpListInit();
    cameoListInit();
    collectListInit();
    blurListInit();
    buzzerListInit();
    tipListInit();
    ambSndInit();
    backdropListInit();
}

static void initLevelSystemsKeepBackdrops(void) {
    screenSprListInit();
    lightsInit();
    func_80188FB4();
    footprintListInit();
    sprListInit();
    actorListsInit();
    bulletListInit();
    waterListInit();
    windListInit();
    platListInit();
    ventListInit();
    platListInit();
    puzzleListInit();
    spikeListInit();
    garibGpListInit();
    cameoListInit();
    collectListInit();
    blurListInit();
    buzzerListInit();
    tipListInit();
    ambSndInit();
}

/* 0x5C is the sprite's own tile pointer -- ScreenSpr's Sprite sits at 0x28 and its
 * bitmap at 0x34 -- so this drops the sprite's tiles and then the node's. */
void screenSprFree(ScreenSpr *node) {
    screenSprUnlink(node);
    jfree(&node->sprite.bitmap);
    jfree(&node->tiles);
}


/* levelExitObjUpdate's timers (the warp lock, the hub exit's repeat delay, the
 * goal's; stNewLevel clears the first and the last) and the angle and step of its sparks; gExitWalkTimer is s16 in
 * src/game/player.c too. */
static s16 sExitDelay;
static f32 sExitSparkStep;
static f32 sExitSparkAngle;

/* What stNewLevel sets up. Meter is src/game/screen.c's 0x18-byte
 * record (nine of them end exactly at 0x80284E98); the demo cursor pair is
 * src/game/input.c's (`u16 *`: the second is the first plus four bytes at
 * 0x80120190). D_801F1BE4 is stored by address only. */
extern u8     D_801F1BE4[];
static s32  bonusLevelOpen(void);

/* Starts a level: the per-run flags, the subsystem init run, the level's
 * load (loadLevel), then the HUD -- the two health sprites, the boss's
 * five-segment hit bar with its colours by boss level or the four test
 * tubes, the lives and card sprites, the nine meters and their three text
 * entries -- and the game mode (4 for a level, 5 for the levels from 0x2E).
 *
 * What the ROM decided:
 *  - gSfxReverb is assigned the value of the `||` chain itself. As an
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
 * initLevelSystems, func_8011C870 and func_8011FD64 are open-coded here; see
 * their comments. */
void stNewLevel(s32 level) {
    s32 i;

    if (level == LEVEL_SPBTWEEN) {
        gDemoMode = 2;
    }
    gOftcCount = 0;
    if (gSaveSlots[gSaveSlotIndex].unk11 == DIFFICULTY_EASY) {
        gCheatsOn |= CHEAT_BIT(CHEAT_LOCATE_GARIBS);
    }
    if (gSaveSlots[gSaveSlotIndex].unk11 == DIFFICULTY_EASY || gSaveSlots[gSaveSlotIndex].unk13 == 7) {
        D_801E7464 = 1;
    } else {
        D_801E7464 = 0;
    }
    if (level == LEVEL_FEAR_BONUS) {
        gSpikeReach = 0xF;
    } else {
        gSpikeReach = 0x14;
    }
    gPalAnimTexCount = 0;
    gWarpTimer = 0;
    gExitWalkTimer = 0;
    randReset();
    gCamera.follow = &gPlayerActor.pos;
    D_80201004 = 0;
    gModeFrames = 0;
    gGfxFrameCount = 0;
    gGravity = 1.2f;
    stopDrawing("stnewlevel");
    textQueueClear();
    initLevelSystems();
    gSfxRange = gLevels[level].sfxRange;
    if (gDemoMode == 1) {
        gDemoRecord = jalloc(0x2800, 0, "reckey");
        gDemoCursor = gDemoRecord + 2;
    } else if (gDemoMode == 2) {
        gDemoRecord = (s16 *)loadRecord(level);
    }
    func_8011C870();
    func_8011FD64();
    loadLevel(level);
    if (level == LEVEL_WAYROOM) {
        for (i = 1; i < 4; i++) {
            if ((gCheatsOn & CHEAT_BIT(CHEAT_OPEN_LEVELS)) ||
                ((gSaveSlots[gSaveSlotIndex].unk04 >> ((gGameState[0].world - 1) * 5 + i - 1)) & 1) ||
                ((gSaveSlots[gSaveSlotIndex].unk04 >> ((gGameState[0].world - 1) * 5 + i)) & 1)) {
                platFind(i)->act.pos.y = -5000.0f;
            }
        }
        if (bonusLevelOpen() != 0) {
            platFind(4)->act.pos.y = -5000.0f;
        }
    }
    gGameState[0].fade = 300;
    gGameState[0].exitFlags &= ~3;
    debrisInit();
    gWeather.unk04 = 0;
    screenObjInit(&D_8028F5A0, "health01.bmp", 0x28, 0xD2, 1, 0);
    screenObjInit(&D_8028F618, "health02.bmp", 0x28, 0xD2, 1, 0);
    gSfxReverb = (gGameState[0].level == LEVEL_PIRATES_BONUS || gGameState[0].level == LEVEL_CAVE || gGameState[0].level == LEVEL_PREHIST_BONUS ||
                  gGameState[0].level == LEVEL_ASSAULT_COURSE || gGameState[0].level == LEVEL_WAYROOM);
    if (gGameState[0].level == LEVEL_SPACE_BOSS_2 || gGameState[0].level == LEVEL_ATLANTIS_BOSS || gGameState[0].level == LEVEL_CARNIVAL_BOSS ||
        gGameState[0].level == LEVEL_PIRATES_BOSS || gGameState[0].level == LEVEL_PREHIST_BOSS) {
        screenObjInit(&D_8028DA40[0], "hitbar2.bmp", 0x78, 0x20, 1, 1);
        screenObjInit(&D_8028DA40[1], "hitbar2.bmp", 0x78, 0x20, 1, 1);
        screenObjInit(&D_8028DA40[2], "hitbar2.bmp", 0x78, 0x20, 1, 1);
        screenObjInit(&D_8028DA40[3], "hitbar2.bmp", 0x78, 0x20, 1, 1);
        screenObjInit(&D_8028DA40[4], "hitbar2.bmp", 0x78, 0x20, 1, 1);
        switch (gGameState[0].level) {
        case LEVEL_ATLANTIS_BOSS:
            D_8028DA40[4].r = D_8028DA40[3].r = D_8028DA40[2].r = 0x56;
            D_8028DA40[4].g = D_8028DA40[3].g = D_8028DA40[2].g = 0xA7;
            D_8028DA40[4].b = D_8028DA40[3].b = D_8028DA40[2].b = 0xDD;
            D_8028DA40[1].r = 0xE3;
            D_8028DA40[1].g = 0x2B;
            D_8028DA40[1].b = 0x2B;
            D_8028DA40[0].r = 0xFF;
            D_8028DA40[0].g = 0x6F;
            D_8028DA40[0].b = 0;
            break;
        case LEVEL_PIRATES_BOSS:
            D_8028DA40[0].r = D_8028DA40[1].r = D_8028DA40[2].r = 0xCC;
            D_8028DA40[0].g = D_8028DA40[1].g = D_8028DA40[2].g = 0x60;
            D_8028DA40[0].b = D_8028DA40[1].b = D_8028DA40[2].b = 0;
            break;
        case LEVEL_PREHIST_BOSS:
            D_8028DA40[0].r = D_8028DA40[1].r = D_8028DA40[2].r = 0;
            D_8028DA40[0].g = D_8028DA40[1].g = D_8028DA40[2].g = 0x60;
            D_8028DA40[0].b = D_8028DA40[1].b = D_8028DA40[2].b = 0xC8;
            break;
        case LEVEL_SPACE_BOSS_2:
            D_8028DA40[0].r = 0x98;
            D_8028DA40[0].g = 0;
            D_8028DA40[0].b = 0xA4;
            D_8028DA40[1].r = 0xFF;
            D_8028DA40[1].g = 0x8B;
            D_8028DA40[1].b = 7;
            D_8028DA40[2].r = 0xFF;
            D_8028DA40[2].g = 0x8B;
            D_8028DA40[2].b = 7;
            break;
        case LEVEL_CARNIVAL_BOSS:
            D_8028DA40[0].r = 0xFF;
            D_8028DA40[0].g = 0;
            D_8028DA40[0].b = 0;
            D_8028DA40[1].r = 0;
            D_8028DA40[1].g = 0xFF;
            D_8028DA40[1].b = 0;
            D_8028DA40[2].r = 0;
            D_8028DA40[2].g = 0;
            D_8028DA40[2].b = 0xFF;
            break;
        }
    } else {
        for (i = 0; i < 4; i++) {
            screenObjInit(&D_8028F3D0[i], "testube.bmp", (i % 2) * 0x104 + 0x22, (i / 2) * 0x50 + 0x50, 1, 1);
            D_8028F3D0[i].a = 0xB4;
        }
    }
    screenObjInit(&D_8028F708, "numlives01.bmp", 0x10E, 0xD2, 1, 0);
    screenObjInit(&D_80289320, "acard0001.bmp", 0x23, 0x1B, 5, 0);
    D_80289320.frames = D_801F1BE4;
    for (i = 0; i < 9; i++) {
        gHudMeters[i].target = 0x400;
        gHudMeters[i].alphaTarget = 0xFF;
    }
    gHudMeters[1].text = textPrint(0xB4, 0x12, 0xFF, 0xFF, 0xFF, gHudMeters[1].alpha, 1.0f, 1.0f, 0, "", 0);
    gHudMeters[3].text = textPrint(0xDC, 0xC7, 0xFF, 0xFF, 0xFF, gHudMeters[3].alpha, 1.0f, 1.0f, 0, "", 0);
    gHudMeters[0].text = textPrint(0x36, 0x12, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 0, "", 0);
    gPlayerStats[4] = 0;
    if (gGameState[0].mode != GAME_MODE_ERROR) {
        if (gGameState[0].level < LEVEL_INTRO) {
            gGameState[0].mode = GAME_MODE_LEVEL;
            gViewFovTarget = 0x2D;
            gViewFov = 0x2D;
        } else {
            gGameState[0].mode = GAME_MODE_CUTSCENE;
            gViewFovTarget = 0x23;
            gViewFov = 0x23;
        }
    }
    if (gGameState[0].level == LEVEL_PREHIST_1 || gGameState[0].level == LEVEL_PREHIST_BOSS) {
        weatherSet(3, 0x40, 1, 0xDC, 0x96, 0x50, 0, -8, 0x64, -1);
    }
    if (gGameState[0].level == LEVEL_FEAR_1 || gGameState[0].level == LEVEL_FEAR_3) {
        weatherSet(2, 0x40, 5, 0x78, 0x50, 0x3C, -8, -0x1E, 7, -1);
        ambSndAdd(0xF6, 0x46, 0x80);
    }
    gSaveSlots[gSaveSlotIndex].unk14 |= 1 << gLevels[level].progressIndex;
    screenFadeIn();
}

/* Builds the two fade actors. The store-order oracle does NOT apply to the
 * runs of stores here: they are (mem (const (plus (symbol_ref gFadePlane)
 * N))) at distinct N, so memrefs_conflict_p proves them disjoint and sched1
 * reorders them freely. Writing the statements in the natural order -- scale,
 * then the three rotation components -- gives the ROM's emitted order AND its
 * literal pool order at once; assuming the oracle and reordering to match the
 * stores got the stores right and the pool wrong, 159/162.
 *
 * unk78 has to be an aggregate member rather than three separate scalars:
 * the force_reg that the gFadeTex note above describes is what makes
 * unk78.x come out as `swc1 $f2,0x78($s0)` while the members around it stay
 * symbolic. (It was `f32 unk78[3]` when this was written; as the Vec3f the
 * shared Actor has now, the function is byte-identical.) */
void fadeCreate(void) {
    s16 i;

    gFadeTex[0].pixels = sFadeTexels;
    gFadeTex[0].width = gFadeTex[0].height = 8;
    gFadeTex[0].masks = 3;
    gFadeTex[0].maskt = 3;
    gFadeTex[0].siz = 2;
    gFadeTex[0].fmt = 0;

    actorLoadModel(&gFadePlane, "fadeplane.ndo", 0.0f, 0.0f, 400.0f, 0);
    gFadePlane.scale.x = 1.0f;
    gFadePlane.scale.y = 1.0f;
    gFadePlane.scale.z = 1.0f;
    gFadePlane.rot.x = -1.57f;
    gFadePlane.rot.y = 0.0f;
    gFadePlane.rot.z = 1.57f;
    gFadePlane.model->root->flags.h.h32 |= 2;
    gFadePlane.alpha = 0x80;
    gFadePlane.model->root->mesh->textures[0] = gFadeTex;
    eulerToQuat(&gFadePlane.orient, &gFadePlane.rot.x);

    actorLoadModel(&gFadeStar, "fadestar.ndo", 0.0f, 0.0f, 400.0f, 0);
    gFadeStar.rot.x = 1.57f;
    gFadeStar.rot.y = 0.0f;
    gFadeStar.rot.z = 0.0f;
    gFadeStar.scale.x = 0.2f;
    gFadeStar.scale.y = 0.2f;
    gFadeStar.scale.z = 0.2f;
    gFadeStar.pos.x = 0.0f;
    gFadeStar.pos.y = 0.0f;
    gFadeStar.pos.z = 13.0f;
    gFadeStar.model->root->flags.h.h32 |= 2;
    gFadeStar.alpha = 0x80;
    for (i = 0; i < gFadeStar.model->root->mesh->count; i++) {
        gFadeStar.model->root->mesh->textures[i] = gFadeTex;
    }
    eulerToQuat(&gFadeStar.orient, &gFadeStar.rot.x);
}


/* The end-of-level screen's sliding lines (eolScn): seven records,
 * each a position that eases to a target x from one side (unk1C: 0 from the
 * left, 1 from the right) after a delay, overshoots and settles; unk14 is the
 * sprite it carries, if any, and the lines without one turn a pair of the
 * title-box actors instead. sEolSlideX holds the six target x. The three
 * sprites and the trophy's (D_801F9548) are separate ScreenSpr globals 0x78 apart
 * (an ScreenSpr is 0x74); D_801F1CE4 is 0x10-byte records stored by address
 * (+0, +0x10, +0x20). sEolHoldTimer is the screen's hold-off timer (-1 until
 * the score has counted down), sEolAllGaribs what levelEndSave returned, and
 * sEolPrevBest the level's best time before this run. */
/* (Slide itself is defined at the top of the file, with the .bss that uses it.) */

extern Slide  gEolSlides[7];
extern ScreenSpr   D_801F9280;
extern ScreenSpr   D_801F9548;
extern u8     D_801F1CE4[][0x10];
static s16    sEolSlideX[6];
static u8     sEolHoldOff;
void screenObjAdd(ScreenSpr *o, char *name, s32 x, s32 y, s32 depth, s32 arg5);
void scoreAdd(s32 arg0);
void backdropLink(Backdrop *node);
static s32  levelEndSave(void);

/* The end-of-level screen. The first tick does the level-end bookkeeping
 * (levelEndSave), loads the backdrop, the three sprites and four pairs of
 * title boxes, and sets the seven Slide records; then, every tick: the lines
 * slide in, the boxes turn with them, the trophy fades and shrinks in, the
 * bonus counts down into the score two frames at a time, the four numbers
 * are printed, stars are thrown while a new best time stands, and a press
 * (or the hold-off) starts the fade to the next level.
 *
 * What the ROM decided:
 *  - the slide loop walks one pointer ($v1, 0x00..0x1C off it) which is a
 *    REDUCED giv of `s = &gEolSlides[i]`, not a pointer of its own: with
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
 *  - `s = &gEolSlides[6];` behind the loops: the trophy's record is reached
 *    through the pointer with its value known, so every access is absolute
 *    and none shares a register (lw D_801F91A4 three times, lh/sh
 *    D_801F91A8). Written gEolSlides[6].unk18 the two accesses share an
 *    address register (1193).
 *  - `s->unk18--; if (s->unk18 == 0)` as two statements: the test re-reads
 *    the member, which is what lets jump threading skip the `if (s->unk18
 *    == 0)` behind it; with `--s->unk18 == 0` that test is compiled (three
 *    words long).
 *  - of the sixty-odd record stores of the set-up the ROM's order is the
 *    source's record by record, field by field, except that record 6's
 *    delay is written ahead of its sprite (0x801213AC).
 *  - `t` is a float local holding `(s32)(... * 20.0f)`, as in
 *    eowScn (1188 inline).
 *  - 2.0f for the last pair of boxes is a stack argument built in a GPR
 *    (lui $s4,0x4000): cc1's doing, the source is 2.0f.
 * Byte-identical: `b` as s32; `r = g = ...` as two statements.
 *
 * randInt: two calls, integer constants. */
void eolScn(void) {
    Backdrop *bg;
    Slide *s;
    s32 i;
    s32 j;
    u8 r;
    u8 g;
    u8 b;
    f32 t;
    f32 d;

    if (gGameState[0].exitFlags & 1) {
        return;
    }
    pauseMenuUpdate();
    if (sEolTick == 0) {
        sEolPrevBest = gBestTimes[gLevels[gGameState[0].prevLevel].progressIndex].score;
        sEolAllGaribs = levelEndSave();
        gFrameInterval = 2;
        sEolHoldTimer = -1;
        gGameState[0].fade = 300;
        gFog.r = 0;
        gFog.b = 0;
        gFog.g = 0;
        gFog.enable = 0;
        gViewFar = 1000;
        D_802978E8.unk00.x = 5000.0f;
        if (gGameState[0].world < WORLD_PREHIST) {
            texBankLoad(1);
        } else {
            texBankLoad(0xE);
        }
        objBankLoad(0x46);
        screenFadeIn();
        bg = jalloc(0x70, 1, "Backdrop");
        backdropLink(bg);
        texFind(&bg->tex, crcString(sWorlds[gGameState[0].world].backdrop), 1);
        bg->unk6C = bg->unk6D = bg->unk6E = bg->alpha = 0xFF;
        bg->unk58 = 0x400;
        bg->unk5A = 0x400;
        pclInit();
        screenObjAdd(&D_801F92F8, "eolcl01.bmp", sEolSlideX[0] - 210, 0x3C, 2, 1);
        screenObjAdd(&D_801F9280, "trop0001.bmp", sEolSlideX[2] + 210, 0x6E, 2, 1);
        screenObjAdd(&sEolGaribSpr, "eolgb01.bmp", sEolSlideX[4] - 210, 0xA0, 2, 1);
        sEolGaribSpr.frames = D_801F1CE4[0];
        D_801F92F8.frames = D_801F1CE4[1];
        D_801F9280.frames = D_801F1CE4[2];
        for (i = 0; i < 7; i++) {
            gEolSlides[i].speed = 0.0f;
            gEolSlides[i].unk0C = 0;
            gEolSlides[i].moving = 1;
        }
        fgObjCreate("titleboxb.ndo", -110.0f, 150.0f, 500.0f, 0.0f, 1.5f, 0.0f, 1.4f, 1.4f, 1.4f, 0xFF);
        fgObjCreate("titleboxbf.ndo", -110.0f, 150.0f, 500.0f, 0.0f, 1.5f, 0.0f, 1.4f, 1.4f, 1.4f, 0x80);
        fgObjCreate("titleboxb.ndo", 100.0f, 20.0f, 500.0f, 0.0f, -1.64f, 0.0f, 1.4f, 1.4f, 1.4f, 0xFF);
        fgObjCreate("titleboxbf.ndo", 100.0f, 20.0f, 500.0f, 0.0f, -1.64f, 0.0f, 1.4f, 1.4f, 1.4f, 0x80);
        fgObjCreate("titleboxb.ndo", -120.0f, -60.0f, 500.0f, 0.0f, 1.5f, 0.0f, 1.4f, 1.4f, 1.4f, 0xFF);
        fgObjCreate("titleboxbf.ndo", -120.0f, -60.0f, 500.0f, 0.0f, 1.5f, 0.0f, 1.4f, 1.4f, 1.4f, 0x80);
        fgObjCreate("titleboxb.ndo", 0.0f, -160.0f, 500.0f, 0.0f, 0.0f, 0.0f, 2.0f, 1.4f, 1.4f, 0xFF);
        fgObjCreate("titleboxbf.ndo", 0.0f, -160.0f, 500.0f, 0.0f, 0.0f, 0.0f, 2.0f, 1.4f, 1.4f, 0x80);
        gEolSlides[0].x = sEolSlideX[0] - 200;
        gEolSlides[0].y = 52.0f;
        gEolSlides[0].targetX = sEolSlideX[0];
        gEolSlides[0].spr = &D_801F92F8;
        gEolSlides[0].delay = 1;
        gEolSlides[0].fromRight = 0;
        gEolSlides[1].x = sEolSlideX[1] + 200;
        gEolSlides[1].y = 52.0f;
        gEolSlides[1].targetX = sEolSlideX[1];
        gEolSlides[1].spr = NULL;
        gEolSlides[1].delay = 1;
        gEolSlides[1].fromRight = 1;
        gEolSlides[2].x = sEolSlideX[2] + 200;
        gEolSlides[2].y = 110.0f;
        gEolSlides[2].targetX = sEolSlideX[2];
        gEolSlides[2].spr = &D_801F9280;
        gEolSlides[2].delay = 15;
        gEolSlides[2].fromRight = 1;
        gEolSlides[3].x = sEolSlideX[3] - 200;
        gEolSlides[3].y = 118.0f;
        gEolSlides[3].targetX = sEolSlideX[3];
        gEolSlides[3].spr = NULL;
        gEolSlides[3].delay = 15;
        gEolSlides[3].fromRight = 0;
        gEolSlides[4].x = sEolSlideX[4] - 200;
        gEolSlides[4].y = 165.0f;
        gEolSlides[4].targetX = sEolSlideX[4];
        gEolSlides[4].spr = &sEolGaribSpr;
        gEolSlides[4].delay = 30;
        gEolSlides[4].fromRight = 0;
        gEolSlides[5].x = sEolSlideX[5] + 200;
        gEolSlides[5].y = 158.0f;
        gEolSlides[5].targetX = sEolSlideX[5];
        gEolSlides[5].spr = NULL;
        gEolSlides[5].delay = 30;
        gEolSlides[5].fromRight = 1;
        gEolSlides[6].x = 160.0f;
        gEolSlides[6].y = 210.0f;
        gEolSlides[6].delay = 60;
        gEolSlides[6].spr = &D_801F9548;
        D_801F9548.scaleX = 0x2000;
        D_801F9548.scaleY = 0x2000;
        D_801F9548.a = 0;
        debrisInit();
        musicPlay(0x3B);
        gGameState[0].exitFlags &= ~1;
        startDrawing("eolscn");
    }
    if (sEolHoldTimer > 0) {
        sEolHoldTimer--;
    }
    debrisUpdateAll();
    for (i = 0; i < 6; i++) {
        s = &gEolSlides[i];
        if (s->moving != 0) {
            if (s->delay != 0) {
                s->delay--;
            } else {
                if (s->fromRight == 0) {
                    if (s->speed < 20.0f) {
                        s->speed += 0.6;
                    }
                    s->x += s->speed;
                    if (s->x > s->targetX) {
                        if (s->speed < 5.0f) {
                            s->moving = 0;
                            s->x = s->targetX;
                        }
                        s->x = s->targetX;
                        s->speed = -s->speed * 0.3;
                    }
                } else {
                    if (s->speed > -20.0f) {
                        s->speed -= 0.6;
                    }
                    s->x += s->speed;
                    if (s->x < s->targetX) {
                        if (s->speed > -5.0f) {
                            s->moving = 0;
                            s->x = s->targetX;
                        }
                        s->x = s->targetX;
                        s->speed = -s->speed * 0.3;
                    }
                }
                if (s->spr != NULL) {
                    s->spr->x = s->x;
                    s->spr->y = s->y;
                } else {
                    d = (s->x - s->targetX) / 100.0f;
                    gFgObjs[i]->rot.y = gFgObjs[i - 1]->rot.y = d = MIN(MAX(-1.64, d), 1.5);
                }
            }
        }
    }
    for (i = 0; i < 8; i++) {
        if (gFgObjs[i]->rot.y <= -1.63 || gFgObjs[i]->rot.y >= 1.49) {
            gFgObjs[i]->alpha = 0;
        } else {
            gFgObjs[i]->alpha = 0xFF - (i % 2) * 0x7F;
        }
        gFgObjs[i]->rot.z = sineWave(15.0f, sEolTick, (i / 2) * 60) / 9.0f;
    }
    for (j = 0; j < D_801EC860; j++) {
        eulerToQuat(&gFgObjs[j]->orient, &gFgObjs[j]->rot.x);
    }
    s = &gEolSlides[6];
    gFgObjs[6]->scale.x = gFgObjs[7]->scale.x = (f32)(MIN(s->spr->a * 2, 0xFF) * 2) / 255.0;
    gFgObjs[6]->scale.y = gFgObjs[7]->scale.y = (f32)(MIN(s->spr->a * 2, 0xFF) * 1.4) / 255.0;
    gFgObjs[6]->scale.z = gFgObjs[7]->scale.z = (f32)(MIN(s->spr->a * 2, 0xFF) * 1.4) / 255.0;
    if (s->delay != 0) {
        s->delay--;
        if (s->delay == 0) {
            D_801F9548.a = 5;
        }
    }
    if (s->delay == 0) {
        D_801F9548.scaleX -= (D_801F9548.scaleX - 0x400) / 3;
        D_801F9548.scaleY -= (D_801F9548.scaleY - 0x400) / 3;
        if (D_801F9548.a < 0xFF) {
            D_801F9548.a += 10;
        }
    }
    if (sEolTick > 150) {
        if (gPlayerStats[1] != 0) {
            if (sEolTick & 1) {
                gPlayerStats[1]--;
                sfxPlay(0x8C, 100, 0x80, 0x80);
                scoreAdd(10);
            }
        }
        if (gPlayerStats[1] == 0 && sEolHoldTimer == -1) {
            sEolHoldTimer = 60;
        }
    }
    if (sEolTick > 0) {
        if (gGameState[0].exitFlags & 2) {
            sprintf(D_802846F8, "%d:%02d", (s16)((s16)sLevelTime / 60), (s16)((s16)sLevelTime % 60));
        } else {
            sprintf(D_802846F8, "---");
        }
        textPrint((s16)gEolSlides[1].x, (s16)gEolSlides[1].y, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 1,
                      D_802846F8, 1);
        sprintf(D_802846F8, "%d:%02d", (s16)(gBestTimes[gLevels[gGameState[0].prevLevel].progressIndex].score / 60),
                (s16)(gBestTimes[gLevels[gGameState[0].prevLevel].progressIndex].score % 60));
        textPrint((s16)gEolSlides[3].x, (s16)gEolSlides[3].y, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 1,
                      D_802846F8, 1);
        if (sEolAllGaribs != 0) {
            b = 0x80;
            r = g = sineWave(4.0f, sEolTick, 0) * 64.0f + 127.0f + 64.0f;
        } else {
            b = 0xFF;
            g = 0xFF;
            r = 0xFF;
        }
        sprintf(D_802846F8, "%4d/%d", gPlayerStats[1], D_80299394[0]);
        textPrint((s16)gEolSlides[5].x, (s16)gEolSlides[5].y, r, g, b, 0xFF, 1.0f, 1.0f, 1, D_802846F8, 1);
        sprintf(D_802846F8, "%6d", gPlayerStats[0]);
        textPrint((s16)gEolSlides[6].x, (s16)gEolSlides[6].y, 0xFF, 0xFF, 0xFF, D_801F9548.a, 1.0f,
                      1.0f, 1, D_802846F8, 1);
    }
    if (sEolPrevBest >= (s32)sLevelTime && (gGameState[0].exitFlags & 2) && (sEolTick & 1)) {
        t = (s32)(sineWave(15.0f, sEolTick, 0) * 20.0f);
        debrisBurst(gEolSlides[1].x + t, gEolSlides[1].y + randInt(11) - 5.0f, randInt(3) + 3, 6);
    }
    sEolTick++;
    if ((sEolHoldOff == 0 && gPads[gPadPort].pressed[0] != 0) || sEolHoldTimer == 0) {
        sEolHoldTimer = -1;
        sEolHoldOff = 200;
        screenFadeOut();
        gWorldFrozen = 1;
    }
    if (screenFadeIsOut() != 0) {
        sEolHoldOff = 0;
        gFrameInterval = 3;
        screenSprUnlink(&sEolGaribSpr);
        screenSprUnlink(&D_801F92F8);
        screenSprUnlink(&D_801F9280);
        sEolTick = 0;
        fgObjsFree();
        freeScn();
        scoreAdd(gPlayerStats[1] * 10);
        stNewLevel(gGameState[0].level);
    }
}

void nextLevelStart(void) {
    stNewLevel(gGameState[0].level);
}


/* The foreground actors and the backdrop node, as src/game/menu.c
 * declares them (fgObjCreate there appends to gFgObjs and counts in
 * D_801EC860). D_801F9370 is three 0x74-byte sprites: the ROM hands
 * base + i * 0x74 to screenSprUnlink (0x80128C88..0x80128CA4). */
extern ScreenSpr   D_801F9370[];
/* The language screen's own state: its tick counter (1000 once a choice is
 * made), the stick's repeat delay, and the period and divisor of the selected
 * flag's swing. Each is reached only by selLang, fully symbolically. */
static s32    sLangTick;
static u8     sLangRepeat;
static f32    sLangFlagPeriod;
static f32    sLangFlagDiv;
/* u8 in src/game/input.c, which owns it. */
extern u8     gPad0Present;
void setFlythru(void);

/* What eowScn (the end-of-world screen) keeps: its tick counter and
 * hold-off timer; two (position, speed, bounce count) triples for the
 * headings and the trophy and a hundred of the same for the letters, each as
 * the ROM addresses them (fully symbolic, or three walking pointers); the
 * world's name one character to a two-byte string; the three sine
 * parameters of the letters' wave; and the text tables by language. */

static s32    sEowTick;
static s16    sEowHoldOff;
static f32    sEowHeadingX;
static f32    sEowHeadingSpeed;
static s16    sEowHeadingBounces;
static f32    sEowWaveY;
static f32    sEowWaveSpeed;
static s16    sEowWaveBounces;
static f32    sEowWavePeriod;
static f32    sEowWaveSpread;
static f32    sEowWaveHeight;
static s32    sEowWellX[3];
static s32    sEowDoneX[3];
extern char  *D_801EAB9C[][3];
extern char  *D_801EAC2C[][3];
u32  strlen(const char *s);
void lightSet(LightNode *n, u8 r, u8 g, u8 b, u8 r2, u8 g2, u8 b2, f32 u, f32 v, f32 rate);
void lightAdd(LightNode *n);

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
 *    back to float ahead of the two randInt calls and adds the 160.0f
 *    behind them, in place ($f20, 0x801224D8 and 0x801224FC). Written inside
 *    the argument the whole sum is evaluated first (862 words, 853/861 LCS).
 *  - the texture bank is an if/else with the call in each arm: as
 *    `texBankLoad(c ? 1 : 0xE)` the two reads of unk04 on either side
 *    share an address register (821/861 LCS).
 *  - the name is copied with a read index and a write index stepping by two
 *    (`i` in $s1, zeroed in strlen's slot); `[i++]` twice becomes a walking
 *    pointer (860 words).
 *  - each bounce is `if (n < 2) { n++; v *= -0.5; } else { v *= 0.0f; }`
 *    with the gravity a double (1.3; 1.1 for the trophy).
 *  - `x` is unsigned: the conversion from double is the 2147483648.0 kind.
 *
 * THE FRAME. It is 0xB8. The code touches 0x10..0x2B($sp) (outgoing
 * arguments) and the saved registers from 0x70($sp) up; 0x30..0x6F, 0x40
 * bytes, are never read or written. They are all cc1's: pseudos that end up
 * without a register get a slot each that reload then never uses (the -da
 * dumps show them, each left behind by combine as a `(use)` at a label --
 * the three loop entry tests that become `blez`, the address of the
 * messages table whose `la` stays behind its folded first use, the three
 * bounce counters' sign extensions, and one more address of that table).
 * While "WELL", "COMPLETE" and "DONE!" were three symbols (D_801EAC2C,
 * D_801EAC38, D_801EAC50) cc1 made seven such slots, the frame came out
 * 0xB0 (859/861), and the function carried an unused `u8 sp30[8]` to reach
 * 0xB8. As rows of the one table the ROM's string order shows they are
 * (src/game/messages.c), cc1 makes the eighth slot itself and the local is
 * gone, byte-identical.
 *
 * randInt: two calls, integer constants. */
void eowScn(void) {
    s32 i;
    s32 j;
    s32 k;
    u32 x;
    f32 t;

    sEowTick++;
    if (sEowTick == 1) {
        stopDrawing("eowscn");
        sEowHoldOff = 0;
        levelEndSave();
        sEowWaveY = 200.0f;
        sEowWaveSpeed = -1.0f;
        sEowWaveBounces = 0;
        for (i = 0; i < 100; i++) {
            sEowLetterY[i] = i * 10 + 200;
            sEowLetterSpeed[i] = -1.0f;
            sEowLetterBounces[i] = 0;
        }
        i = 0;
        sEowLetterCount = strlen(D_801EAB9C[gGameState[0].prevWorld][gGameState[0].language]);
        for (k = 0; k < sEowLetterCount; k++) {
            sEowLetters[i] = D_801EAB9C[gGameState[0].prevWorld][gGameState[0].language][k];
            sEowLetters[i + 1] = 0;
            i += 2;
        }
        gFog.r = 0;
        gFog.b = 0;
        gFog.g = 0;
        D_802978E8.unk00.x = 5000.0f;
        if (gGameState[0].prevWorld < WORLD_PREHIST) {
            texBankLoad(1);
        } else {
            texBankLoad(0xE);
        }
        objBankLoad(0x46);
        sEowBackdrop = jalloc(0x70, 1, "Backdrop");
        backdropLink(sEowBackdrop);
        texFind(&sEowBackdrop->tex, crcString(sWorlds[gGameState[0].prevWorld].backdrop), 1);
        sEowBackdrop->unk6C = sEowBackdrop->unk6D = sEowBackdrop->unk6E = sEowBackdrop->alpha = 0xFF;
        sEowBackdrop->unk58 = 0x400;
        sEowBackdrop->unk5A = 0x400;
        fgObjCreate("titleboxb.ndo", 1000.0f, -50.0f, 500.0f, 0.0f, 0.0f, 0.0f, 2.0f, 2.3f, 1.4f, 0xFF);
        fgObjCreate("titleboxbf.ndo", 1000.0f, -50.0f, 500.0f, 0.0f, 0.0f, 0.0f, 2.0f, 2.3f, 1.4f, 0x80);
        fgObjCreate("newwave.ndo", 0.0f, 87.0f, 500.0f, 0.0f, 0.0f, 0.0f, 1.4f, 1.4f, 1.4f, 0xFF);
        actorAllocParts(gFgObjs[2], 4);
        animPlay(gFgObjs[2], 0, 1, 1, 0.8f);
        gFgObjs[2]->scale.x = 2.0f;
        gFgObjs[2]->scale.y = 1.5f;
        gViewFar = 10000;
        lightSet(&sEowLight, 0xFF, 0x82, 0xFF, 0xFF, 0x82, 0xFF, 4.0f, 1.0f, 0.0f);
        sEowLight.next = NULL;
        lightAdd(&sEowLight);
        lightsSetAmbient(&gLights, 100, 0x50, 0x50);
        fadeSetRgb(0, 0, 0);
        debrisInit();
        musicPlay(0x3B);
        gFrameInterval = 2;
        gGameState[0].exitFlags &= ~1;
        screenFadeIn();
        startDrawing("eowscn");
    }
    pauseMenuUpdate();
    if (sEowTick >= 0x47 && (sEowTick & 1)) {
        t = (s32)(sineWave(5.0f, sEowTick, 0) * 40.0f);
        debrisBurst(t + 160.0f, randInt(11) + 0x41, randInt(3) + 3, 6);
    }
    debrisUpdateAll();
    if (sEowTick < 20) {
        sEowHeadingX = 200.0f;
        sEowHeadingSpeed = -1.0f;
        sEowHeadingBounces = 0;
    }
    textPrint((s16)(sEowWellX[gGameState[0].language] - sEowHeadingX), 0x46, 0xFF, 0xFF, 0xFF, 0xFF, 0.8f, 0.8f, 1,
                  D_801EAC2C[0][gGameState[0].language], 1);
    textPrint((s16)(sEowDoneX[gGameState[0].language] + sEowHeadingX), 0x46, 0xFF, 0xFF, 0xFF, 0xFF, 0.8f, 0.8f, 1,
                  D_801EAC2C[3][gGameState[0].language], 1);
    k = textWidth(D_801EAB9C[gGameState[0].prevWorld][gGameState[0].language], 1.0f, 1.0f);
    x = 160.0 - (f32)k / 2.0;
    for (i = 0; i < sEowLetterCount; i++) {
        textPrint(x, (s16)(sEowLetterY[i] + 130.0f + sinf(sEowTick / sEowWavePeriod + i / sEowWaveSpread) * sEowWaveHeight),
                      0xFF, 0xFF, 0, 0xFF, 1.0f, 1.0f, 1, &sEowLetters[i * 2], 0);
        x += textWidth(&sEowLetters[i * 2], 1.0f, 1.0f) - 3;
    }
    textPrint((s16)(160.0f - sEowLetterY[19]), 0xB4, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 1,
                  D_801EAC2C[1][gGameState[0].language], 1);
    if (bonusLevelOpen() != 0) {
        textPrint((s16)(sEowLetterY[15] + 160.0f), 0xD2, 0xFF, 0xFF, 0, 0xFF, 0.8f, 0.8f, 1,
                      D_801EAC2C[2][gGameState[0].language], 1);
    } else {
        textSetFont(1);
        textPrint((s16)(sEowLetterY[15] + 160.0f), 0xD2, 0xFF, 0xFF, 0, 0xFF, 0.8f, 0.8f, 1,
                      D_801EAC2C[4][gGameState[0].language], 1);
        textSetFont(0);
    }
    gFgObjs[2]->pos.y = sEowWaveY * 1.7 + 87.0;
    gFgObjs[2]->rot.x = sEowWaveY * 6.28 / 200.0;
    for (i = 0; i < 100; i++) {
        sEowLetterY[i] += sEowLetterSpeed[i];
        sEowLetterSpeed[i] -= 1.3;
        if (sEowLetterY[i] <= 0.0f) {
            sEowLetterY[i] = 0.0f;
            if (sEowLetterBounces[i] < 2) {
                sEowLetterBounces[i]++;
                sEowLetterSpeed[i] *= -0.5;
            } else {
                sEowLetterSpeed[i] *= 0.0f;
            }
        }
    }
    sEowHeadingX += sEowHeadingSpeed;
    sEowHeadingSpeed -= 1.3;
    sEowWaveY += sEowWaveSpeed;
    sEowWaveSpeed -= 1.1;
    if (sEowHeadingX <= 0.0f) {
        sEowHeadingX = 0.0f;
        if (sEowHeadingBounces < 2) {
            sEowHeadingBounces++;
            sEowHeadingSpeed *= -0.5;
        } else {
            sEowHeadingSpeed *= 0.0f;
        }
    }
    if (sEowWaveY <= 0.0f) {
        sEowWaveY = 0.0f;
        if (sEowWaveBounces < 2) {
            sEowWaveBounces++;
            sEowWaveSpeed *= -0.5;
        } else {
            sEowWaveSpeed *= 0.0f;
        }
    }
    for (j = 0; j < D_801EC860; j++) {
        eulerToQuat(&gFgObjs[j]->orient, &gFgObjs[j]->rot.x);
    }
    if (sEowHoldOff == 0 && sEowTick > 500) {
        sEowHoldOff = 200;
        screenFadeOut();
        gWorldFrozen = 1;
    }
    if (sEowHoldOff == 0 && padABStartPressed(gPadPort) != 0) {
        sEowHoldOff = 200;
        screenFadeOut();
        gWorldFrozen = 1;
    }
    if (screenFadeIsOut() != 0) {
        gFrameInterval = 3;
        fgObjsFree();
        freeScn();
        stNewLevel(gGameState[0].level);
        sEowTick = 0;
        sEowHoldOff = 0;
    }
}

/* Byte-for-byte the same body as nextLevelStart above; two distinct entry
 * points onto the same one-line call exist in the ROM. */
void wayroomStart(void) {
    stNewLevel(gGameState[0].level);
}

/* The error screen: put it up on the first tick, then wait for a press.
 * sErrorTick is the tick counter, sErrorHoldOff a hold-off timer. */
void errorScn(void) {
    textSetFont(1);
    sErrorTick = sErrorTick + 1;
    if (sErrorTick == 1) {
        textQueueClear();
        gFog.r = gFog.g = gFog.b = 0;
        gGameState[0].fade = 300;
        sndStopAll(1, 1);
        while (sndCountPlaying(1) != 0) {
        }
        freeLevel2(1);
        screenFadeIn();
        startDrawing("errorscn");
        textPrint(0xA0, 0x3C, 0xFF, 0xFF, 0x9B, 0xFF, 1.0f, 1.0f, 0,
                      gGameState[0].errorText, 1);
        textPrint(0xA0, 0x64, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 0,
                      "PRESS A TO CONTINUE", 1);
    }
    if (sErrorHoldOff == 0) {
        if (gPads[gPadPort].pressed[0] != 0) {
            sErrorHoldOff = 0xC8;
            screenFadeOut();
        }
    }
    if (screenFadeIsOut() != 0) {
        gGameState[0].mode = GAME_MODE_MENU;
        sErrorTick = 0;
        gFog.r = gFog.g = gFog.b = 0;
        gGameState[0].fade = 300;
        sndStopAll(1, 1);
        while (sndCountPlaying(1) != 0) {
        }
        freeLevel2(1);
        sErrorHoldOff = 0;
    }
    textSetFont(0);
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
void screenFadeUpdate(void) {
    s32 v;

    if (gGameState[0].fade != gGameState[0].fadeTarget) {
        gGameState[0].fade = gGameState[0].fade + (f32)(gGameState[0].fadeTarget - gGameState[0].fade) / 6.0f;
        if (gGameState[0].fadeTarget == 0) {
            if (gGameState[0].fade < 10) {
                gGameState[0].fade = 0;
            }
        }
    }

    if (gGameState[0].starFade != gGameState[0].starFadeTarget) {
        if (gGameState[0].starFade > gGameState[0].starFadeTarget) {
            gGameState[0].starFade = (gGameState[0].starFade - sStarFadeStepDown < 0) ? 0 : (gGameState[0].starFade - sStarFadeStepDown);
        } else {
            gGameState[0].starFade = (gGameState[0].starFade + sStarFadeStepUp >= gGameState[0].starFadeTarget) ? gGameState[0].starFadeTarget : (gGameState[0].starFade + sStarFadeStepUp);
        }
    }

    v = (gGameState[0].fade >= 0) ? gGameState[0].fade : 0;
    if (v > 255) {
        v = 255;
    }
    gFadePlane.alpha = v;
}

/* The end-of-run summary screen. Its tick counter runs to 2 and that is when
 * the level-end handlers run; from 21 the fade-in begins (the d/4 ramp,
 * clamped to [-50,50] and to a floor of 1.0f), the banner row is drawn once,
 * and at 26 the slot boxes are laid out 32px apart from randInt's
 * origin. The "%s %d" row is assembled into a stack buffer with sprintf and
 * drawn twice, left and right, both scaled 0.9f except in mode 0. */
static void outroSummary(void) {
    char buf[64];
    s32 i;
    s32 n;
    s32 mask;
    s16 *mode;
    f32 d;
    f32 scale;

    n = 0;
    if (++D_801E7468 == 2) {
        sOutroSummarySlide = 320.0f;
        saveRecordSlot(0);
        hiScoreInsert(gPlayerStats[0]);
    }
    if ((D_801E7468 >= 20 && sOutroSummaryHoldOff == 0 && gPads[gPadPort].pressed[0] != 0) ||
        D_801E7468 == 200) {
        sOutroSummaryHoldOff = 200;
        screenFadeOut();
    }
    debrisUpdateAll();
    if (D_801E7468 >= 21) {
        if (D_801E7468 >= 41) {
            d = -sOutroSummarySlide / 4.0f;
            sOutroSummarySlide = sOutroSummarySlide + MIN(MAX(-50.0f, d), 50.0f);
        }
        if (sOutroSummarySlide < 1.0f) {
            sOutroSummarySlide = 1.0f;
        }
        if (D_801E7468 == 21) {
            screenFadeSet(0xFF, 0xFF, 0, 0xFF, -30);
        }
        if (D_801E7468 == 26) {
            for (i = 0; i < 10; i++) {
                debrisBurst(8 + i * 32 + randInt(8), 30, 4, 6);
            }
        }
        textPrint(160, 30, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 1,
                      D_801EAB78[0][gGameState[0].language], 1);
    }
    for (i = 0; i < 6; i++) {
        mask = 1 << (i * 5 + 4);
        if ((gSaveSlots[gSaveSlotIndex].unk04 & mask) == 0) {
            n++;
        }
    }
    if (n != 0) {
        mode = &gGameState[0].language;
        sprintf(buf, "%s %d", D_801EAB78[1][*mode], n);
        scale = 0.9f;
        if (*mode == LANGUAGE_ENGLISH) {
            scale = 1.0f;
        }
        textPrint((s16)(sOutroSummarySlide + 160.0f), 85, 0xFF, 0xFF, 0xFF, 0xFF,
                      scale, scale, 1, buf, 1);
        textPrint((s16)(160.0f - sOutroSummarySlide), 120, 0xFF, 0xFF, 0xFF, 0xFF,
                      scale, scale, 1, D_801EAB78[2][*mode], 1);
    }
    if (screenFadeIsOut() != 0) {
        sOutroSummaryHoldOff = 0;
        gFog.r = gFog.g = gFog.b = 0;
        gGameState[0].fade = 300;
        sndStopAll(1, 1);
        while (sndCountPlaying(1) != 0) {
        }
        freeLevel2(1);
        freeScn();
        gScreenTick = 0;
        setFlythr2();
    }
}


static void caveUpdate(void);
static void outroUpdate(void);
static void introUpdate(void);
static s32  bonusLevelOpen(void);

/* The game's per-frame step while a level is being played (modes 4 and 5).
 *
 * Unless the pause menu is up, one of four countdowns runs: the delay in
 * front of a level change (sExitDelay), the walk into a level's exit
 * (gExitWalkTimer: both characters are drawn to the exit object, the glove's
 * animation is watched for three frames of it, and the end of the animation,
 * the count or the A button makes the change), the warp (gWarpTimer, with
 * its two sounds), or simply the level's clock, gPlayerStats[4]. Then the
 * three levels with a frame of their own (8 "CAVE", 0x2F "OUTRO", 0x2E
 * "INTRO"). When the fade is over and a change is pending, the
 * level is timed, freed (freeLevel2) and the switch on the reason,
 * gGameState[0].exitReason, sets the next level and mode.
 *
 * What the ROM decided:
 *  - exitReason is an s8 (include/game.h): `lb` at 0x80123588, 0x801237F4,
 *    0x80123B48 and 0x801244C8, and the switch sign-extends it from eight
 *    bits (0x80123A80). As a u8, 1116/1126 LCS.
 *  - which member's address is formed in a register tells the first
 *    statement of each case: cse1 anchors every gGameState member address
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
 *  - in cases 6..12 the position is copied BEFORE `gSavedBallLevel = unk02`; the
 *    other way round cross-jumping merges all six cases (1010 words).
 *  - cases 6..11 are six written-out copies differing in one constant.
 *  - the switch's arms are in the order 22, 21, 16..19 (falling into) 20,
 *    24, 15, 14, 1, 2, 3, 4, 5, 12, 13, 6..11: the order of the blocks.
 *  - the level table's index in cases 16..20 is `exitReason - 16`, which cc1
 *    folds into the symbol (`lbu $3,sWorlds-14($2)`, 0x80123B68); the
 *    period assembler's $at there is tools/fixup_asm.py's SYMBASE rule.
 *  - gPlayerStats[4] is incremented through its address (`la` + lw/sw
 *    0($v1), 0x80123934).
 *
 * randInt: one call, an integer constant. */
void levelTransition(void) {
    if (gGameState[0].mode < GAME_MODE_LEVEL || gGameState[0].mode > GAME_MODE_CUTSCENE) {
        return;
    }
    if (gWorldFrozen == 0) {
        if (sExitDelay != 0) {
            if (--sExitDelay == 0) {
                levelExitRequest(gGameState[0].exitReason, 1, 1);
            }
        } else if (gExitWalkTimer != 0) {
            vecXZCombine(&gBall.pos, &gBall.pos, 0.8f, &((Plat *)gGameState[0].exitObj)->act.pos, 0.2f);
            vecXZCombine(&gPlayerActor.pos, &gPlayerActor.pos, 0.8f, &((Plat *)gGameState[0].exitObj)->act.pos, 0.2f);
            actorSteerAngle(&gPlayerActor, 1);
            if (gPlayerActor.anim->seg == 3) {
                if (nmeAnimPassed(1163.0f, &gPlayerActor) != 0) {
                    gPlayerActor.stats->state = 0x29;
                    gBall.vel.y = 9.0f;
                }
                if (nmeAnimPassed(1177.0f, &gPlayerActor) != 0) {
                    musicPlay(gGameState[0].world * 4 + 0x20 + randInt(2));
                    sfxPlayAt(0xA5, &gPlayerActor.pos, 100, 0x8C);
                    pclBurst(&gBall.pos, 5, 0x13);
                    gBall.alpha = 0;
                    func_801B13CC();
                    gBall.pos.y = -8000.0f;
                    gBall.flags &= ~1;
                }
                if (gPlayerActor.anim->frame > 1275.0f) {
                    VSCALE(&gPlayerActor.scale, 0.8);
                }
            }
            if (gWorldFrozen == 0 && (gPlayerActor.anim->ended == 4 || --gExitWalkTimer == 0 ||
                                    (gContPads[gPadPort].button & 0x8000))) {
                levelExitRequest(gGameState[0].exitReason, 1, 1);
            }
        } else if (gWarpTimer != 0) {
            if (gGameState[0].exitObj != NULL) {
                vecXZCombine(&gBall.pos, &gBall.pos, 0.8f, &((Plat *)gGameState[0].exitObj)->act.pos, 0.2f);
                gBall.pos.y = ((Plat *)gGameState[0].exitObj)->act.pos.y + 6.0f + gBall.radius;
                gPlayerActor.stats->state = 3;
            }
            if (--gWarpTimer == 40) {
                sfxPlayAt(0x14E, &gPlayerActor.pos, 100, 0x9B);
            }
            if (gWarpTimer == 20) {
                sfxPlayAt(0x14E, &gPlayerActor.pos, 100, 0xB4);
            }
            if (gWarpTimer == 0) {
                levelExitRequest(EXIT_WORLD_DONE, 0, 1);
            }
        } else if (gModeFrames > gClockDelay * 20) {
            gPlayerStats[4]++;
        }
    }
    if (gGameState[0].level == LEVEL_CAVE) {
        caveUpdate();
    } else if (gGameState[0].level == LEVEL_OUTRO) {
        outroUpdate();
        cueUpdate();
    } else if (gGameState[0].level == LEVEL_INTRO) {
        introUpdate();
        cueUpdate();
    }
    if (screenFadeIsOut() != 0 && (gGameState[0].exitFlags & 1)) {
        if (gDemoMode == 1) {
            PCclose(D_801FAA18);
        }
        if (D_80000300 == 0) {
            sLevelTime = (f32)gPlayerStats[4] / 16.666666666666668;
        } else {
            sLevelTime = (f32)gPlayerStats[4] / 20.0f;
        }
        gFog.r = gFog.g = gFog.b = 0;
        gGameState[0].fade = 300;
        sndStopAll(1, 1);
        while (sndCountPlaying(1) != 0) {
        }
        freeLevel2(1);
        switch (gGameState[0].exitReason) {
        case EXIT_TO_OUTRO:
            gGameState[0].prevLevel = gGameState[0].level;
            gGameState[0].level = LEVEL_OUTRO;
            gGameState[0].mode = GAME_MODE_NEXT_LEVEL;
            break;
        case EXIT_TO_ASSAULT_COURSE:
            gGameState[0].prevLevel = gGameState[0].level;
            gGameState[0].prevWorld = gGameState[0].world;
            gGameState[0].level = LEVEL_ASSAULT_COURSE;
            gGameState[0].world = WORLD_HUB;
            gGameState[0].mode = GAME_MODE_NEXT_LEVEL;
            break;
        case EXIT_TO_STAGE_1:
        case EXIT_TO_STAGE_2:
        case EXIT_TO_STAGE_3:
        case EXIT_TO_BOSS:
            gSavedBallLevel = -1;
        case EXIT_TO_BONUS:
            gGameState[0].prevLevel = gGameState[0].level;
            gGameState[0].level = sWorlds[gGameState[0].world].levels[gGameState[0].exitReason - EXIT_TO_STAGE_1];
            gGameState[0].mode = GAME_MODE_NEXT_LEVEL;
            break;
        case EXIT_RESTART:
            gGameState[0].mode = GAME_MODE_NEXT_LEVEL;
            break;
        case EXIT_QUIT:
            gScreenTick = 0;
            gModeFrames = 0;
            gGameState[0].mode = GAME_MODE_MENU;
            break;
        case EXIT_SKIP_INTRO:
            if (gGameState[0].level == LEVEL_INTRO) {
                gGameState[0].mode = GAME_MODE_NEXT_LEVEL;
                gGameState[0].prevLevel = gGameState[0].level;
                gGameState[0].level = LEVEL_HUB_1;
                gGameState[0].prevWorld = gGameState[0].world;
                gGameState[0].world = WORLD_HUB;
            }
            break;
        case EXIT_LEVEL_DONE:
            gSavedBallLevel = -1;
            gGameState[0].mode = GAME_MODE_END_OF_LEVEL;
            gGameState[0].prevLevel = gGameState[0].level;
            gGameState[0].level++;
            break;
        case EXIT_NEXT_LEVEL:
            if (gGameState[0].level == LEVEL_SPACE_BOSS_1) {
                gDemoMode = 2;
            }
            gSavedBallLevel = -1;
            gGameState[0].mode = GAME_MODE_NEXT_LEVEL;
            gGameState[0].prevLevel = gGameState[0].level;
            gGameState[0].level++;
            break;
        case EXIT_WORLD_DONE:
            if (((gSaveSlots[gSaveSlotIndex].unk04 >> gLevels[gGameState[0].level].progressIndex) & 1) == 0) {
                gSaveSlots[gSaveSlotIndex].unk12++;
            }
            gGameState[0].worldDone[gGameState[0].world] = 1;
            gSavedBallLevel = -1;
            gGameState[0].prevLevel = gGameState[0].level;
            gGameState[0].prevWorld = gGameState[0].world;
            if (bonusLevelOpen() != 0) {
                gGameState[0].level = LEVEL_WAYROOM;
            } else {
                if (gCheatsOn & CHEAT_BIT(CHEAT_OPEN_PORTALS)) {
                    gGameState[0].level = LEVEL_HUB_8;
                } else {
                    gGameState[0].level = gSaveSlots[gSaveSlotIndex].unk13;
                }
                gGameState[0].world = WORLD_HUB;
            }
            gGameState[0].mode = GAME_MODE_END_OF_WORLD;
            break;
        case EXIT_DONE_TO_BONUS:
            gSavedBallLevel = -1;
            gGameState[0].mode = GAME_MODE_END_OF_LEVEL;
            gGameState[0].prevLevel = gGameState[0].level;
            gGameState[0].level = sWorlds[gGameState[0].world].levels[4];
            break;
        case EXIT_TIME_UP:
            gSavedBallLevel = -1;
            gGameState[0].mode = GAME_MODE_END_OF_LEVEL;
            gGameState[0].prevLevel = gGameState[0].level;
            gGameState[0].level = LEVEL_WAYROOM;
            break;
        case EXIT_TO_CAVE:
            gGameState[0].mode = GAME_MODE_NEXT_LEVEL;
            gGameState[0].prevLevel = gGameState[0].level;
            gGameState[0].level = LEVEL_CAVE;
            gGameState[0].prevWorld = WORLD_HUB;
            if (gSaveSlots[gSaveSlotIndex].unk12 == 0) {
                gSaveSlots[gSaveSlotIndex].unk12 = 1;
            }
            if (gBall.owner != &gPlayerActor && D_801EFCFC == 0) {
                gSavedBallPos = gBall.pos;
                gSavedBallLevel = gGameState[0].prevLevel;
            } else {
                gSavedBallLevel = -1;
            }
            break;
        case EXIT_TO_HUB:
            if (gGameState[0].level == LEVEL_WAYROOM) {
                if (gBall.owner != &gPlayerActor) {
                    if (D_801EFCFC == 0) {
                        gSavedBallLevel = LEVEL_WAYROOM;
                        gSavedBallPos = gBall.pos;
                    }
                } else if (D_801EFCFC == 0) {
                    gSavedBallLevel = -1;
                }
            }
            gGameState[0].mode = GAME_MODE_NEXT_LEVEL;
            gGaribTotal = 0;
            gGameState[0].prevLevel = gGameState[0].level;
            if (gCheatsOn & CHEAT_BIT(CHEAT_OPEN_PORTALS)) {
                gGameState[0].level = LEVEL_HUB_8;
            } else {
                gGameState[0].level = gSaveSlots[gSaveSlotIndex].unk13;
            }
            gGameState[0].prevWorld = gGameState[0].world;
            gGameState[0].world = WORLD_HUB;
            levelEndSave();
            if (gPracticeMode != 0) {
                gGameState[0].mode = GAME_MODE_MENU;
            }
            break;
        case EXIT_PORTAL_ATLANTIS:
            gGameState[0].mode = GAME_MODE_TO_WAYROOM;
            gGameState[0].prevLevel = gGameState[0].level;
            gGameState[0].prevWorld = gGameState[0].world;
            gGameState[0].level = LEVEL_WAYROOM;
            gGameState[0].world = WORLD_ATLANTIS;
            if (gBall.owner != &gPlayerActor && D_801EFCFC == 0) {
                gSavedBallPos = gBall.pos;
                gSavedBallLevel = gGameState[0].prevLevel;
            } else if (gSavedBallLevel != LEVEL_WAYROOM) {
                gSavedBallLevel = -1;
            }
            break;
        case EXIT_PORTAL_CARNIVAL:
            gGameState[0].mode = GAME_MODE_TO_WAYROOM;
            gGameState[0].prevLevel = gGameState[0].level;
            gGameState[0].prevWorld = gGameState[0].world;
            gGameState[0].level = LEVEL_WAYROOM;
            gGameState[0].world = WORLD_CARNIVAL;
            if (gBall.owner != &gPlayerActor && D_801EFCFC == 0) {
                gSavedBallPos = gBall.pos;
                gSavedBallLevel = gGameState[0].prevLevel;
            } else if (gSavedBallLevel != LEVEL_WAYROOM) {
                gSavedBallLevel = -1;
            }
            break;
        case EXIT_PORTAL_PIRATES:
            gGameState[0].mode = GAME_MODE_TO_WAYROOM;
            gGameState[0].prevLevel = gGameState[0].level;
            gGameState[0].prevWorld = gGameState[0].world;
            gGameState[0].level = LEVEL_WAYROOM;
            gGameState[0].world = WORLD_PIRATES;
            if (gBall.owner != &gPlayerActor && D_801EFCFC == 0) {
                gSavedBallPos = gBall.pos;
                gSavedBallLevel = gGameState[0].prevLevel;
            } else if (gSavedBallLevel != LEVEL_WAYROOM) {
                gSavedBallLevel = -1;
            }
            break;
        case EXIT_PORTAL_PREHIST:
            gGameState[0].mode = GAME_MODE_TO_WAYROOM;
            gGameState[0].prevLevel = gGameState[0].level;
            gGameState[0].prevWorld = gGameState[0].world;
            gGameState[0].level = LEVEL_WAYROOM;
            gGameState[0].world = WORLD_PREHIST;
            if (gBall.owner != &gPlayerActor && D_801EFCFC == 0) {
                gSavedBallPos = gBall.pos;
                gSavedBallLevel = gGameState[0].prevLevel;
            } else if (gSavedBallLevel != LEVEL_WAYROOM) {
                gSavedBallLevel = -1;
            }
            break;
        case EXIT_PORTAL_FEAR:
            gGameState[0].mode = GAME_MODE_TO_WAYROOM;
            gGameState[0].prevLevel = gGameState[0].level;
            gGameState[0].prevWorld = gGameState[0].world;
            gGameState[0].level = LEVEL_WAYROOM;
            gGameState[0].world = WORLD_FEAR;
            if (gBall.owner != &gPlayerActor && D_801EFCFC == 0) {
                gSavedBallPos = gBall.pos;
                gSavedBallLevel = gGameState[0].prevLevel;
            } else if (gSavedBallLevel != LEVEL_WAYROOM) {
                gSavedBallLevel = -1;
            }
            break;
        case EXIT_PORTAL_SPACE:
            gGameState[0].mode = GAME_MODE_TO_WAYROOM;
            gGameState[0].prevLevel = gGameState[0].level;
            gGameState[0].prevWorld = gGameState[0].world;
            gGameState[0].level = LEVEL_WAYROOM;
            gGameState[0].world = WORLD_SPACE;
            if (gBall.owner != &gPlayerActor && D_801EFCFC == 0) {
                gSavedBallPos = gBall.pos;
                gSavedBallLevel = gGameState[0].prevLevel;
            } else if (gSavedBallLevel != LEVEL_WAYROOM) {
                gSavedBallLevel = -1;
            }
            break;
        }
        if (gGameState[0].level >= LEVEL_FLYTHRU && gGameState[0].level <= LEVEL_FLYTHRU2) {
            gGameState[0].mode = GAME_MODE_MENU;
            gMenuState = 1;
            D_801E58B8 = 0;
            gPauseBlocked = 0;
        }
        if (gGameState[0].level == LEVEL_PRESENT) {
            gGameState[0].mode = GAME_MODE_LANGUAGE;
            gModeFrames = 0;
        }
        if (gSaveSlots[gSaveSlotIndex].unk11 == DIFFICULTY_TIME_TRIAL && gGameState[0].exitReason != EXIT_QUIT && gGameState[0].exitReason != EXIT_RESTART) {
            gScreenTick = 0;
            gModeFrames = 0;
            if ((gGameState[0].exitFlags & 2) &&
                sLevelTime < gBestTimes[gLevels[gGameState[0].prevLevel].progressIndex].score) {
                gBestTimes[gLevels[gGameState[0].prevLevel].progressIndex].score = sLevelTime;
                gGameState[0].mode = GAME_MODE_MENU;
                gMenuState = 5;
                gMenuStep = 0;
                gModeFrames = 0;
                gScreenTick = 0;
                musicPlay(0x19);
            } else {
                initLevelSystems();
                gGameState[0].mode = GAME_MODE_TIME_TRIAL;
                loadLevel(LEVEL_HUB_2);
            }
        }
    }
}


void powerUpEnd(s32 arg0);
void pclBurst(Vec3f *pos, s32 arg1, s32 arg2);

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
 *  - gSavedBallLevel's value is an if/else with a store in each arm (bne with
 *    `addiu $v0,$a0,0x24` in the slot, then `li $v0,8`, 0x80124EE4). As a
 *    conditional expression, either way round, the two constants swap and
 *    the value is in $v1 (540/544).
 *  - the order of the terms in each `||` chain is the order fold pairs them
 *    in: (0xC, 0x15) (6, 8) (7, 9) (10, 11) at 0x801248A4, and (0xC, 6)
 *    (7, 8) (9, 10) 11 at 0x80124AC8 and 0x80124E08.
 *  - the two slot bytes are compared `unk12 != unk13` at 0x80124854 and
 *    `unk13 == unk12` at 0x80124C3C (the order of the two lbu).
 *  - the branches into the tail at 0x80124DF4, past its first test, are jump
 *    threading: `... || gBall.owner == &gPlayerActor` failing is the
 *    tail's own first condition already decided.
 *  - 0x801E7530 + kind (the lb at 0x80124894, formed off &unk03) is
 *    unk05[kind - 5].
 * Not decided: the kind-0xD term of the warp test is byte-identical as
 * `k == 0xD ? (a || b) : (c || d)`. */
void levelExitObjUpdate(Plat *o) {
    Vec3f sp18;
    Vec3f sp28;
    Vec3f *pos;

    if (gGameState[0].mode != GAME_MODE_LEVEL) {
        return;
    }
    if (gModeFrames & 1) {
        if (o->unk18 == EXIT_LEVEL_DONE || o->unk18 == EXIT_WORLD_DONE || gGameState[0].level == LEVEL_ASSAULT_COURSE) {
            sp18.x = 2.0f;
            sp18.y = 12.0f;
            sp18.z = 0.0f;
            vec3RotateY(&sp18, &sp18, sExitSparkAngle);
            sExitSparkAngle += sExitSparkStep;
            vecXZAddScaled(&sp28, &o->act.pos, &sp18, 9.0f);
            sp28.y = o->act.pos.y + 4.0f;
            colourPuffSpawn(&sp28, &sp18, 1.0f);
            vecXZNegate(&sp18);
            vecXZAddScaled(&sp28, &o->act.pos, &sp18, 9.0f);
            sp28.y = o->act.pos.y + 4.0f;
            colourPuffSpawn(&sp28, &sp18, 1.0f);
        }
    }
    if (D_801EFCFC == 0 && gGameState[0].world == WORLD_HUB && gGameState[0].level != LEVEL_CAVE && gGameState[0].level != LEVEL_ASSAULT_COURSE &&
        gSaveSlots[gSaveSlotIndex].unk12 != gSaveSlots[gSaveSlotIndex].unk13 && o->unk18 != EXIT_TO_CAVE && o->unk18 != EXIT_TO_ASSAULT_COURSE &&
        gGameState[0].worldDone[o->unk18 - 5] == 0) {
        return;
    }
    if (o->unk18 == EXIT_TO_CAVE || o->unk18 == EXIT_TO_ASSAULT_COURSE || o->unk18 == EXIT_PORTAL_ATLANTIS || o->unk18 == EXIT_PORTAL_PIRATES || o->unk18 == EXIT_PORTAL_CARNIVAL ||
        o->unk18 == EXIT_PORTAL_PREHIST || o->unk18 == EXIT_PORTAL_FEAR || o->unk18 == EXIT_PORTAL_SPACE ||
        (o->unk18 == EXIT_TO_HUB && gGameState[0].level != LEVEL_ASSAULT_COURSE) || gGameState[0].level == LEVEL_WAYROOM ||
        gGameState[0].level == LEVEL_ATLANTIS_BONUS || gGameState[0].level == LEVEL_ATLANTIS_3 || gGameState[0].level == LEVEL_CARNIVAL_1) {
        pos = &gPlayerActor.pos;
    } else {
        pos = &gBall.pos;
    }
    if (o->unk18 == EXIT_WORLD_DONE) {
        if (gBall.col->plats[0] == o && func_8015C4C8() != 0) {
            playerLockInput(500);
            gBall.vel.x = gBall.vel.y = gBall.vel.z = 0.0f;
            if (gWarpTimer == 0 && (gGameState[0].exitFlags & 1) == 0) {
                if (gPlayerActor.stats->state != 3) {
                    playerSetState(3);
                    gBallState.unk160 = 0;
                }
                gCamera.mode = 1;
                gCamera.glideTo = gCamEye.pos;
                gWarpTimer = 60;
                o->path->wait = 30;
                sfxPlayAt(randInt(4) + 0x10D, &gPlayerActor.pos, 100, 0x80);
                sfxPlayAt(0x14E, &gPlayerActor.pos, 100, 0x82);
                gGameState[0].exitObj = o;
            }
        }
    } else if (gGameState[0].level == LEVEL_WAYROOM || gGameState[0].level == LEVEL_CAVE || o->unk18 == EXIT_TO_CAVE || o->unk18 == EXIT_PORTAL_ATLANTIS ||
               o->unk18 == EXIT_PORTAL_CARNIVAL || o->unk18 == EXIT_PORTAL_PIRATES || o->unk18 == EXIT_PORTAL_PREHIST || o->unk18 == EXIT_PORTAL_FEAR || o->unk18 == EXIT_PORTAL_SPACE ||
               gGameState[0].level == LEVEL_ATLANTIS_3 || gGameState[0].level == LEVEL_CARNIVAL_1) {
        if ((gGameState[0].exitFlags & 1) == 0 && vec3Dist(pos, &o->act.pos) < o->act.radius) {
            if (gGameState[0].level == LEVEL_ATLANTIS_3 || gGameState[0].level == LEVEL_CARNIVAL_1) {
                if (sExitDelay == 0) {
                    sExitDelay = 50;
                    musicPlay(gGameState[0].world * 4 + 0x20 + randInt(2));
                    gGameState[0].exitReason = o->unk18;
                }
            } else {
                levelExitRequest(o->unk18, 1, 1);
            }
        }
    } else if (gExitWalkTimer == 0 && (gGameState[0].exitFlags & 1) == 0 &&
               vec3Dist(pos, &o->act.pos) < o->act.radius) {
        if (o->unk18 == EXIT_TO_ASSAULT_COURSE || gGameState[0].level == LEVEL_WAYROOM || gGameState[0].level == LEVEL_ATLANTIS_BONUS ||
            (o->unk18 == EXIT_TO_HUB && (gSaveSlots[gSaveSlotIndex].unk13 == gSaveSlots[gSaveSlotIndex].unk12 || D_801EFCFC != 0)) ||
            (o->unk18 != EXIT_TO_HUB && (func_8015C4C8() != 0 || gBall.owner == &gPlayerActor))) {
            if ((o->unk18 == EXIT_LEVEL_DONE || gGameState[0].level == LEVEL_ASSAULT_COURSE) && gGameState[0].level != LEVEL_SPACE_BOSS_1 &&
                gGameState[0].level != LEVEL_ATLANTIS_3 && gGameState[0].level != LEVEL_CARNIVAL_1) {
                if (gGameState[0].level != LEVEL_ASSAULT_COURSE || func_8015C4C8() != 0 || gBall.owner == &gPlayerActor) {
                    sfxPlayAt(randInt(4) + 0x10D, &gPlayerActor.pos, 100, 0x80);
                    gExitWalkTimer = 10000;
                    powerUpEnd(4);
                    gGameState[0].exitObj = o;
                    playerLockInput(10000);
                    gPlayer.stateLock = 10000;
                    playerSetState(0x2B);
                    gPlayerActor.targetRot.y = angleWrap(gCamEye.rot.y + 3.141592654);
                    gBall.flags &= ~0x18;
                    gGameState[0].exitReason = o->unk18;
                }
            } else {
                levelExitRequest(o->unk18, 1, 1);
            }
        }
    }
    if (gBall.owner != &gPlayerActor && func_8015C4C8() == 0) {
        if ((o->unk18 == EXIT_TO_CAVE || o->unk18 == EXIT_PORTAL_ATLANTIS || o->unk18 == EXIT_PORTAL_CARNIVAL || o->unk18 == EXIT_PORTAL_PIRATES || o->unk18 == EXIT_PORTAL_PREHIST ||
             o->unk18 == EXIT_PORTAL_FEAR || o->unk18 == EXIT_PORTAL_SPACE) &&
            (gGameState[0].exitFlags & 1) == 0 && D_801EFCFC != 2 &&
            vec3Dist(&gBall.pos, &o->act.pos) < o->act.radius) {
            pclSpawn(0xF, &gBall.pos, &D_801ED3C4, 0, 0);
            pclBurst(&gBall.pos, 5, 0x13);
            gBall.pos.x = 0.0f;
            gBall.pos.y = -5000.0f;
            gBall.pos.z = 0.0f;
            D_801EFCFC = 2;
            if (o->unk18 == EXIT_TO_CAVE) {
                gSavedBallLevel = LEVEL_CAVE;
            } else {
                gSavedBallLevel = o->unk18 + 0x24;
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
static s32 levelGetWorld(s8 level) {
    if ((level >= LEVEL_HUB_1 && level <= LEVEL_ASSAULT_COURSE) || level == LEVEL_FLYTHRU) {
        return WORLD_HUB;
    }
    if (level == LEVEL_FLYTHRU2) {
        return WORLD_HUB;
    }
    if (level >= LEVEL_ATLANTIS_1 && level <= LEVEL_ATLANTIS_BONUS) {
        return WORLD_ATLANTIS;
    }
    if (level >= LEVEL_CARNIVAL_1 && level <= LEVEL_CARNIVAL_BONUS) {
        return WORLD_CARNIVAL;
    }
    if (level >= LEVEL_PIRATES_1 && level <= LEVEL_PIRATES_BONUS) {
        return WORLD_PIRATES;
    }
    if (level >= LEVEL_PREHIST_1 && level <= LEVEL_PREHIST_BONUS) {
        return WORLD_PREHIST;
    }
    if (level >= LEVEL_FEAR_1 && level <= LEVEL_FEAR_BONUS) {
        return WORLD_FEAR;
    }
    if (level == LEVEL_WAYROOM) {
        return gGameState[0].world;
    }
    return (level < LEVEL_INTRO) ? WORLD_SPACE : 7;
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
s32 gameModeHasWorld(void) {
    s32 ret;

    if (gGameState[0].mode == GAME_MODE_MENU) {
        ret = 0;
    } else if (gGameState[0].mode == GAME_MODE_LEVEL_SELECT) {
        ret = 0;
    } else if (gGameState[0].mode == 3) {
        ret = 0;
    } else if (gGameState[0].mode == GAME_MODE_END_OF_LEVEL) {
        ret = 0;
    } else if (gGameState[0].mode == 11) {
        ret = 0;
    } else {
        ret = gGameState[0].mode != GAME_MODE_ERROR;
    }
    return ret;
}

/* Drives the title-screen camera along two sine paths. `2.4` and `0.005` are
 * bare doubles, not floats: the ROM has cvt.d.s / mul.d / cvt.s.d and
 * cvt.d.s / add.d / cvt.s.d around them, where the f suffix would give mul.s
 * and add.s and 4-byte constants.
 *
 * `sMenuCamLook.x = sMenuCamLook.z = 0.0f;` is one chain, not two statements: the
 * ROM stores .z at 0x801F83F8 BEFORE .x, which is the right-to-left order a
 * chained assignment gives. */
void menuCameraUpdate(void) {
    sMenuCamEye.x = 0.0f;
    sMenuCamEye.y = sinf(sMenuCamAngle * 3.0f) * 300.0f + 400.0f;
    sMenuCamEye.z = sinf(sMenuCamAngle * 2.4) * 400.0f + 1000.0f;
    vec3RotateY(&sMenuCamEye, &sMenuCamEye, sMenuCamAngle);
    sMenuCamLook.x = sMenuCamLook.z = 0.0f;
    sMenuCamLook.y = sinf(sMenuCamAngle) * 400.0f + 400.0f;
    sMenuCamAngle += 0.005;
    camFixedShot(sMenuCamEye.x, sMenuCamEye.y, sMenuCamEye.z, &sMenuCamLook,
                  &D_801ED3C4, 5, 0);
}

/* Both constants are bare doubles: the ROM has cvt.d.s / mul.d / cvt.s.d and
 * cvt.d.s / add.d / cvt.s.d around them, where the f suffix would give mul.s
 * and add.s. `lw $a2,%lo(sMenuOrbitAngle)` for the third argument is plain o32 --
 * only the first two FP arguments travel in $f12/$f14. */
void menuCameraOrbitUpdate(void) {
    sMenuOrbitEyeBase.y = sMenuOrbitEyeBase.y + sinf(sMenuOrbitAngle * 2.4);
    vec3RotateY(&sMenuOrbitEye, &sMenuOrbitEyeBase, sMenuOrbitAngle);
    vec3RotateY(&sMenuOrbitLook, &sMenuOrbitLookBase, sMenuOrbitAngle);
    sMenuOrbitAngle = sMenuOrbitAngle + 0.005;
    camFixedShot(sMenuOrbitEye.x, sMenuOrbitEye.y, sMenuOrbitEye.z, &sMenuOrbitLook, &D_801ED3C4, 5, 0);
}

/* The end-of-level flyby. Two spellings are forced and both are about cse
 * invalidation rather than arithmetic -- see the D_801F8414 note above.
 *
 * The `>= 104.0f` test is a NESTED `if`, not `&&`: with `&&` fold turns
 * TRUTH_ANDIF into TRUTH_AND (both operands cheap, no side effects) and
 * do_jump evaluates both as values, giving bc1t/addiu/addu twice plus an
 * `and` and a `beqz` -- nothing like the ROM's two `bc1f`s.
 *
 * `gGameState[0].exitFlags |= 1` has to be the member and cannot be a bare
 * `extern u8 D_801E7584` (which this file once carried beside it): the
 * COMPONENT_REF at a constant address is force_reg'd, giving the ROM's
 * `la $v1` + `lbu 0($v1)` + `ori` + `sb 0($v1)`, where a scalar emits two
 * symbolic macros instead.
 *
 * `1.5` and `0.7` are bare doubles (cvt.d.s / add.d / mul.d / cvt.s.d). Note
 * spimdisasm mis-groups this pool: 0x801015E0 is a .float and the .double 1.5
 * sits at 0x801015E4, 4 mod 8, because this cc1 does not 8-align its pooled
 * doubles. */
void gameOverUpdate(void) {
    Bullet *node;
    f32 v;

    if (gGameState[0].level == LEVEL_SPACE_BOSS_2) {
        if (gGameOverTick == 1) {
            fgObjsFree();
            gWorldFrozen = 0;
            cameoStart(2);
            gPlayerActor.alpha = 100;
            D_80299960 = 200;
        } else if (gGameOverTick < 20) {
            gPlayerActor.pos.x = randInt(21) - 10;
            gPlayerActor.pos.y = randInt(21) + 240;
            gPlayerActor.pos.z = randInt(21) - 10;
            gGameOverTick++;
            return;
        } else if (gGameOverTick == 20) {
            gPlayerActor.alpha = 0;
            node = bulletNew(15);
            node->act.pos = gPlayerActor.pos;
            node->act.orient = D_801ED3D0;
            node->act.timer = D_801F1A6C;
            bulletLink(node);
        } else if (gGameOverTick < 40) {
            gGameOverTick++;
            return;
        }
    }
    if (gGameOverTick == 1) {
        musicPlay(gGameState[0].world * 4 + 30 + randInt(2));
        textSetFont(0);
        D_801F8414[0] = (TextEntry *)textPrint(160, -32, 0xFF, 0xFF, 0xFF, 0xFF,
                                      1.0f, 1.0f, 0, D_801EAB54[gGameState[0].language], 1);
        D_801F8414[1] = (TextEntry *)textPrint(160, 288, 0xFF, 0xFF, 0xFF, 0xFF,
                                      1.0f, 1.0f, 0, D_801EAB60[gGameState[0].language], 1);
        sGameOverSpeed = 0.0f;
        sGameOverY[0] = -32.0f;
        sGameOverY[1] = 288.0f;
        hiScoreInsert(gPlayerStats[0]);
    }
    v = sGameOverSpeed + 1.5;
    sGameOverY[0] = sGameOverY[0] + v;
    sGameOverY[1] = sGameOverY[1] - v;
    D_801F8414[0]->y = sGameOverY[0];
    D_801F8414[1]->y = sGameOverY[1];
    sGameOverSpeed = v;
    gGameOverTick++;
    if (sGameOverY[0] + v >= 104.0f) {
        if (v > 0.0f) {
            D_801F8414[0]->y = 104;
            sGameOverY[0] = 104.0f;
            D_801F8414[1]->y = 120;
            sGameOverY[1] = 120.0f;
            if (v < 5.0f) {
                sGameOverSpeed = 0.0f;
            } else {
                sGameOverSpeed = -v * 0.7;
            }
        }
    }
    if ((sGameOverHoldOff == 0 && gPads[gPadPort].pressed[0] != 0 && gGameOverTick >= 20) ||
        gGameOverTick == 100) {
        sGameOverHoldOff = 200;
        screenFadeOut();
        gGameState[0].exitFlags |= 1;
    }
    if (screenFadeIsOut() != 0) {
        gGameOverTick = 0;
        sGameOverHoldOff = 0;
        gWorldFrozen = 0;
        gFog.r = gFog.g = gFog.b = 0;
        gGameState[0].fade = 300;
        sndStopAll(1, 1);
        while (sndCountPlaying(1) != 0) {
        }
        freeLevel2(1);
        freeScn();
        gGameState[0].mode = GAME_MODE_MENU;
    }
}


/* What caveUpdate reaches. D_8029F458 points at a record whose words at
 * +0x1C and +0x20 are copied through D_8029F45C and D_8029FA5C every frame;
 * sCavePlatsUp is how many hub platforms are up, D_801F842C the sound of the
 * ball being carried to the next one (its unk04 fades by 5 a frame),
 * sCaveBallSpeed the speed the ball is carried at. ballBlendPalette's third
 * parameter is a float: the callee opens with `mtc1 $a2,$f14` (0x801B3A28);
 * src/game/ball.c declares it (s8, s8, s32) and passes 0. */
typedef struct Unk8029F458 {
    /* 0x00 */ u8  pad00[0x1C];
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 unk20;
} Unk8029F458;

extern Unk8029F458 *D_8029F458;
extern s32    *D_8029FA5C;
extern s32     D_801EFCF8;
static f32     sCaveBallSpeed;
f32  polysFromMesh(MdlMesh *arg0, Vec3f *arg1, struct ObjPlane *arg2, Vec3f *arg3, Quat *arg4, s32 arg5);
void powerUpStart(s16 arg0, s32 arg1);

/* The cave (level 8, "CAVE"), one call a frame. With all seven crystals in (slot unk13 == 7)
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
 *  - the vector macros on &gBall.vel (see their definition).
 *  - the rise counter is `(D - k < 0) ? 0 : D - k` (two subu and a bgez,
 *    0x8012591C), into an s16.
 *  - `sCavePlatsUp = ...unk13` is written ahead of the two clears beside it
 *    (the lbu at 0x80125AF8 precedes both stores), and the pulse loop has no
 *    local for platFind's result (its copy to $s1 at 0x80125B54 follows
 *    the next call's argument loads); with the other order and a local, 4
 *    words differ.
 *  - `unk78.y = unk84.y = pi` is a chain (0x80290360 stored first).
 * The frame's 0x14 untouched bytes at 0x44($sp) are there without any
 * declaration.
 *
 * randInt: nine calls, all with integer constants. */
static void caveUpdate(void) {
    Vec3f sp28;
    Vec3f sp38;
    s32 i;
    s16 n;
    Plat *p;
    s16 r;
    s16 g;
    s16 b;
    f32 len;

    if (gModeFrames == 1) {
        D_801E7468 = 0;
        gPlayerActor.rot.y = gPlayerActor.targetRot.y = 3.141592654f;
    }
    func_801B392C(6);
    ballBlendPalette(6, 0, 1.0f);
    *D_8029F45C = D_8029F458->unk1C;
    *D_8029FA5C = D_8029F458->unk20;
    if (gPlayerActor.anim->seg == 0x17) {
        actorSteerAngle(&gPlayerActor, 1);
        eulerToQuat(&gPlayerActor.orient, &gPlayerActor.rot.x);
    }
    if (gSaveSlots[gSaveSlotIndex].unk13 == 7) {
        if (D_801E7468 == 0) {
            cameoStart(0);
            gCamDist = 150;
        }
        D_801E7468++;
        playerLockInput(2);
        for (i = 1; i < 8; i++) {
            n = (D_801E7468 - (i - 1) * 10 < 0) ? 0 : D_801E7468 - (i - 1) * 10;
            if (n != 0) {
                p = platFind(i);
                if (p->act.pos.y < 30.0f) {
                    p->act.pos.y += 1.0f;
                } else if (p->act.pos.z > 1200.0f) {
                    p->maxSpeed = 0.0f;
                    p->act.vel.x = p->act.vel.y = p->act.vel.z = 0.0f;
                    if (i == 7) {
                        levelExitRequest(EXIT_TO_OUTRO, 1, 1);
                        return;
                    }
                } else if (p->act.pos.z < 925.0f) {
                    p->maxSpeed = 20.0f;
                    sp38.x = 0.0f;
                    sp38.y = 70.0f;
                    sp38.z = 925.0f;
                    VSUB(&sp28, &sp38, &p->act.pos);
                    vec3Normalize(&sp28);
                    vec3AccScaled(&p->act.vel, &sp28, 0.5f);
                }
                p->act.rot.y += n / 200.0f;
                eulerToQuat(&p->act.orient, &p->act.rot.x);
                polysFromMesh(p->act.model->root->mesh, &p->act.pos, p->act.planes, &p->act.scale, &p->act.orient, 1);
            }
        }
    } else {
        D_801E7468 = 0;
    }
    if (gPlayerStats[17] != 0) {
        gPlayerStats[17] = 2;
    }
    if (D_801F842C.handle != 0) {
        sfxSlotUpdate(&D_801F842C);
    }
    if (gModeFrames == 1) {
        sCavePlatsUp = gSaveSlots[gSaveSlotIndex].unk13;
        D_801F842C.handle = 0;
        gGameState[0].caveStep = 0;
    }
    for (i = 0; i < sCavePlatsUp; i++) {
        platFind(i + 1)->act.alpha = sineWave(5.0f, i * 10, gModeFrames) * 30.0f + 110.0f;
    }
    if (gSaveSlots[gSaveSlotIndex].unk13 < gSaveSlots[gSaveSlotIndex].unk12) {
        if (gBall.pos.z < 500.0f || gModeFrames >= 0x47) {
            if (D_801EFCFC == 0) {
                if (gGameState[0].caveStep == 0) {
                    gGameState[0].caveStep = 1;
                    gBall.flags &= ~0x19;
                    gBall.col->unk188 = 0;
                    gBall.col->planes[0] = 0;
                    if (gBall.owner == &gPlayerActor) {
                        playerSetState(9);
                    }
                    gBall.owner = &gPlayerActor;
                    gPlayer.unk23 = 0;
                    gBallState.ownerTimer = 0;
                } else {
                    playerLockInput(2000);
                    if (gSaveSlots[gSaveSlotIndex].unk13 != gSaveSlots[gSaveSlotIndex].unk12 && randInt(10) < 8) {
                        sp28.x = 25.0f;
                        sp28.y = 0.0f;
                        sp28.z = 0.0f;
                        vec3RotateY(&sp28, &sp28, platFind(10)->spin->angle.y);
                        if (D_801F842C.handle == 0) {
                            sfxSlotStart(&D_801F842C, 0x3C, 100, &D_801ED3C4, 0x80);
                        } else {
                            D_801F842C.level = 100;
                        }
                        r = randInt(0xA0) + 0x28;
                        g = randInt(0x78) + 0xC3;
                        b = randInt(0xA0) + 0x28;
                        r = MIN(MAX(r, 0), 255);
                        g = MIN(MAX(g, 0), 255);
                        b = MIN(MAX(b, 0), 255);
                        sp38.x = sp28.x + platFind(10)->act.pos.x;
                        sp38.y = sp28.y + platFind(10)->act.pos.y;
                        sp38.z = sp28.z + platFind(10)->act.pos.z;
                        ribbonQueue(&sp38, &gBall.pos, r, g, b, 8, 1, 6, 0.5f, 1.0f);
                        r = randInt(0xA0) + 0x28;
                        g = randInt(0x78) + 0xC3;
                        b = randInt(0xA0) + 0x28;
                        r = MIN(MAX(r, 0), 255);
                        g = MIN(MAX(g, 0), 255);
                        b = MIN(MAX(b, 0), 255);
                        sp38.x = platFind(10)->act.pos.x - sp28.x;
                        sp38.y = platFind(10)->act.pos.y - sp28.y;
                        sp38.z = platFind(10)->act.pos.z - sp28.z;
                        ribbonQueue(&sp38, &gBall.pos, r, g, b, 8, 1, 6, 0.5f, 1.0f);
                    } else if (D_801F842C.handle != 0) {
                        D_801F842C.level -= 5;
                        if (D_801F842C.level <= 0) {
                            sfxSlotStop(&D_801F842C);
                        }
                    }
                    vecXZCopy(&sp28, &platFind(gSaveSlots[gSaveSlotIndex].unk12)->act.pos);
                    if (gGameState[0].caveStep == 1) {
                        sp28.y = 50.0f;
                    } else {
                        sp28.y = -30.0f;
                    }
                    VSUB(&gBall.vel, &sp28, &gBall.pos);
                    len = VEC_LEN(&gBall.vel);
                    if (len > sCaveBallSpeed) {
                        VSCALE(&gBall.vel, sCaveBallSpeed / len);
                    } else {
                        gGameState[0].caveStep++;
                        if (gGameState[0].caveStep == 2) {
                            sfxPlayAt(randInt(4) + 0x10D, &gPlayerActor.pos, 100, 0x80);
                            animPlay(&gPlayerActor, 0x17, 0, 0, 0);
                            gPlayerActor.targetRot.y = angleWrap(gCamEye.rot.y - 1.570796327);
                            gPlayerActor.stats->state = 0x29;
                            gPlayer.stateLock = 0x3FF;
                            playerLockInput(20);
                            gBall.pos = sp28;
                            sfxPlayAt(0x61, &gBall.pos, 100, 0x80);
                            powerUpStart(0xC, 2);
                            screenFadeSet(0, 0xC8, 0, 0x118, -30);
                            gBall.flags &= ~0x19;
                        } else {
                            gBall.pos = sp28;
                            gGameState[0].caveStep = 0;
                            gSaveSlots[gSaveSlotIndex].unk13++;
                            gBall.vel.x = gBall.vel.y = gBall.vel.z = 0.0f;
                            gBall.col->spheres[0].unk1C *= 2.0f;
                            D_801EFCF8 = 0;
                            gBall.pos.x = 0.0f;
                            gBall.pos.y = -5000.0f;
                            gBall.pos.z = 300.0f;
                            gBall.owner = NULL;
                            p = platFind(gSaveSlots[gSaveSlotIndex].unk13);
                            p->act.pos.y = -30.0f;
                            gBallStart = gBall.pos;
                            D_801EFCFC = 2;
                            sCavePlatsUp++;
                            polysFromMesh(p->act.model->root->mesh, &p->act.pos, p->act.planes, &p->act.scale, &p->act.orient, 1);
                            gPlayer.inputLock = 1;
                        }
                    }
                }
            }
        }
    } else if (D_801F842C.handle != 0) {
        D_801F842C.level -= 5;
        if (D_801F842C.level <= 0) {
            sfxSlotStop(&D_801F842C);
        }
    }
}

/* What hangs off Plat+0x54, as src/game/platform.c has it, with the members
 * pauseMenuUpdate reaches. */

/* The pause menu (pauseMenuUpdate).
 *
 * sPauseTick is its clock: 0 builds it, 1..5 the two panels (D_802AA720 and
 * D_802AA828, ScreenSpr sprites) grow in, 6..11 the text fades up, then it holds
 * at 100; 1000 is "closing" (the text fades for seven ticks, the panels
 * shrink for five) and 1012 puts everything away. sPauseLines lists the lines
 * the menu has this time (0 the one that is always first, 3 the one that is
 * always last, 1 and 2 as sPauseLineOn[0] and [1] allow), sPauseLineCount counts
 * them and sPauseTitleY is the y the title is drawn at for that count.
 * sPauseAlpha..7 are four u8 of their own -- the text's alpha, the line the
 * cursor is on, "the stick has not been let go" and the yes/no prompt (0
 * closed, 1 and 2 its two answers): the ROM never reaches two of them
 * through one address register, which members of a struct or elements of an
 * array get when one of them is read and written in a block (1744 LCS with
 * a struct; `la $a0,sPausePrompt` at 0x80127F40 where the ROM has two %lo).
 * gCheatCodeLen likewise is not gCheatCode[9] (1737). sPausePromptL and
 * sPausePromptR are the prompt's two sprites (what debrisSpawn returns: its
 * ScreenDebris, of which this file reaches three members). sPauseCheckpointCount counts the
 * platforms line 1 can pick among, sPauseCheckpoint is the one picked, sPauseCheckpointPlat
 * its node and sPauseRepeat the stick's repeat delay. D_801EACE4 is five rows
 * of three languages (it ends where D_801EAD20 begins), read as [k][lang]
 * with k a variable at 0x801271B4. */
static u8     sPauseAlpha;
static u8     sPauseCursor;
static u8     sPauseStickHeld;
static u8     sPausePrompt;
static ScreenDebris  *sPausePromptL;
static ScreenDebris  *sPausePromptR;
static s32    sPauseTick;
static f32    D_801E7660;
extern u8     gCheatCode[];
extern char  *D_801EAB48[];
extern char  *D_801EACE4[5][3];

void  screenSprLink(ScreenSpr *node);
u8    cheatEnterUpdate(void);

/* Every frame: the two volumes, then the pause menu if it is up.
 *
 * While the menu is up (or gGameState[0].exitFlags bit 0) both volumes decay by a
 * tenth a frame; otherwise they ease a tenth of the way to what the options
 * ask for. The menu: build the list on tick 0, let a controller event or B
 * close it, left/right pick a platform on line 1, draw the title and the
 * lines (the one under the cursor at full size and flashing), A acts on the
 * cursor's line -- three of them through a yes/no prompt -- then run the
 * clock and the cursor.
 *
 * What the ROM decided:
 *  - `t1`/`t2`, the two targets, ahead of the two `+=`: the first read of
 *    gSfxVolumeNow is then the one in the subtraction, behind both multiplies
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
 *  - the prompt is `if (sPausePrompt != 0) { if (== 1) yes; else no; } else
 *    open;` three times over: `beqz` to the opening, which is laid out
 *    behind the answer (0x8012776C). As `if (== 0) .. else if (== 1) ..` the
 *    opening comes first. The three openings share a tail and the three
 *    "no" are one copy, both cross-jumping's doing.
 *  - `gPlayerStats[2] = ...; gPlayerStats[3] = 3;` in that order at 0x80127784:
 *    the other way round the `[3]` store is in front of the loads.
 *  - `if (sPauseCheckpointCount >= 2 && k == 1)`: the two tests are and-ed as values in
 *    that order (0x80127158..68); swapped, 1757.
 *  - `y` is an s16 (sll/sra at each use behind the first, 0x80127038); as an
 *    s32 1766 LCS. cheatEnterUpdate returns a u8 (`andi $v0,$v0,0xff` at
 *    0x80126AEC).
 *  - `buf` is 24 bytes or fewer: cc1 keeps 16 bytes more of frame than the
 *    function ever touches (they go if either the platform walk or the A
 *    button's switch is taken out), and the ROM's locals are 40 in all with
 *    buf lowest, at 0x30. Sizes 17 to 24 are one frame; 24 is a CHOICE.
 * Byte-identical: `(u8)gGameState[0].level >= 8` for the level test (the ROM
 * reads it lbu/sltiu there, 0x80126894; `> 7` alone is lb/slti, 1782);
 * `alpha` as an s32. */
void pauseMenuUpdate(void) {
    char buf[24];
    Plat *p;
    s32 i;
    s32 k;
    s32 t1;
    s32 t2;
    s16 y;
    u8 alpha;

    if (gWorldFrozen != 0 || (gGameState[0].exitFlags & 1)) {
        if (gTimeUpTimer == 0 && gTipOpen == 0 && gGameOverTick == 0 &&
            (gSaveSlots[gSaveSlotIndex].unk11 != DIFFICULTY_TIME_TRIAL || gClock != 0)) {
            gMusicVolumeNow *= 0.9;
        }
        gSfxVolumeNow *= 0.9;
        sndSetMasterVolume(2, gMusicVolumeNow);
        sfxApplyVolume();
    } else {
        t1 = gSfxVolume * 0x7FFF / 160;
        t2 = gMusicVolume * 0x7FFF / 160;
        gSfxVolumeNow += (t1 - gSfxVolumeNow) * 0.1;
        gMusicVolumeNow += (t2 - gMusicVolumeNow) * 0.1;
        sndSetMasterVolume(2, gMusicVolumeNow);
        sndSetMasterVolume(1, gSfxVolumeNow);
    }
    if (gPaused == 0) {
        return;
    }
    textSetFont(1);
    if (sPausePromptL != NULL) {
        debrisUpdate(sPausePromptL);
    }
    if (sPausePromptR != NULL) {
        debrisUpdate(sPausePromptR);
    }
    if (sPauseTick == 0) {
        memFill(gCheatCode, 0xFF, 8);
        gCheatCodeLen = 0;
        sPausePromptR = NULL;
        sPausePromptL = NULL;
        sPauseLineCount = 1;
        sPauseLines[0] = 0;
        if (gSaveSlots[gSaveSlotIndex].unk11 == DIFFICULTY_TIME_TRIAL ||
            (gGameState[0].level != LEVEL_ATLANTIS_BOSS && gGameState[0].level != LEVEL_CARNIVAL_BOSS && gGameState[0].level != LEVEL_PIRATES_BOSS &&
             gGameState[0].level != LEVEL_PREHIST_BOSS && gGameState[0].level != LEVEL_FEAR_BOSS && gGameState[0].cameoActive == 0 &&
             gGameState[0].level != LEVEL_ATLANTIS_BONUS && gGameState[0].level != LEVEL_CARNIVAL_BONUS && gGameState[0].level != LEVEL_PIRATES_BONUS &&
             gGameState[0].level != LEVEL_PREHIST_BONUS && gGameState[0].level != LEVEL_FEAR_BONUS && gGameState[0].level != LEVEL_SPACE_BONUS &&
             (gPlayerActor.col->unk188 != 0 || gBall.owner == &gPlayerActor) &&
             gPlayer.deathTimer == 0 && gBallState.lostTimer == 0 &&
             (D_801EFCFC != 0 || gBall.col->unk188 != 0 ||
              ((gBall.flags & 0x200000) && gBall.stats->unk09 != 0)))) {
            sPauseLineOn[0] = 1;
            sPauseLines[sPauseLineCount++] = 1;
        } else {
            sPauseLineOn[0] = 0;
        }
        if (gPracticeMode == 0 && (gGameState[0].level < 0 || gGameState[0].level >= LEVEL_CAVE)) {
            sPauseLineOn[1] = 1;
            sPauseLines[sPauseLineCount++] = 2;
        } else {
            sPauseLineOn[1] = 0;
        }
        sPauseLines[sPauseLineCount++] = 3;
        switch (sPauseLineCount) {
        case 2:
            sPauseTitleY = 90;
            break;
        case 3:
            sPauseTitleY = 80;
            break;
        case 4:
            sPauseTitleY = 70;
            break;
        }
        sPausePrompt = 0;
        gWorldFrozen = 1;
        sPauseCursor = 0;
        D_802AA828.x = D_802AA828.y = D_802AA720.x = D_802AA720.y = 0.0f;
        screenSprLink(&D_802AA828);
        D_802AA720.scaleX = 0;
        D_802AA720.scaleY = 0;
        D_802AA828.scaleX = 0;
        D_802AA828.scaleY = 0;
        D_802AA828.a = 200;
        D_802AA828.r = 0;
        D_802AA828.g = 200;
        D_802AA828.b = 0;
        sPauseAlpha = 0;
        sPauseCheckpointCount = 0;
        D_801E7660 = 0.5f;
        for (p = gPlatList.sentinel.unk00; p != &gPlatList.sentinel; p = p->unk00) {
            if (p->rest != NULL && (p->rest->armed == 0 || (gCheatsOn & CHEAT_BIT(CHEAT_CHECKPOINTS)))) {
                if (gPlayer.unk508 == p) {
                    sPauseCheckpoint = sPauseCheckpointCount;
                }
                sPauseCheckpointCount++;
            }
        }
        sPauseRepeat = 0;
        sPauseCheckpointPlat = gPlayer.unk508;
    }
    if (sPauseTick > 6 && sPauseTick < 1000 && levelIsBonus() == 0 && gGameState[0].level != LEVEL_SPACE_BOSS_2 &&
        cheatEnterUpdate() != 0) {
        sPauseTick = 1000;
        if (sPausePromptL != NULL) {
            sPausePromptL->flags &= ~8;
        }
        if (sPausePromptR != NULL) {
            sPausePromptR->flags &= ~8;
        }
        sPausePrompt = 0;
    }
    if (sPauseRepeat == 0) {
        if (sPauseCursor == 1 && sPauseCheckpointCount >= 2 && gSaveSlots[gSaveSlotIndex].unk11 != DIFFICULTY_TIME_TRIAL) {
            if (gPads[gPadPort].stickX >= 40) {
                sfxPlay(0xB4, 100, 0x80, 0x80);
                sPauseCheckpoint = (sPauseCheckpoint + 1) % sPauseCheckpointCount;
                sPauseRepeat = 5;
                p = &gPlatList.sentinel;
                for (i = 0; i < sPauseCheckpoint + 1; i++) {
                    for (p = p->unk00; p != &gPlatList.sentinel; p = p->unk00) {
                        if (p->rest != NULL && (p->rest->armed == 0 || (gCheatsOn & CHEAT_BIT(CHEAT_CHECKPOINTS)))) {
                            break;
                        }
                    }
                }
                sPauseCheckpointPlat = p;
            }
            if (gPads[gPadPort].stickX < -39) {
                sfxPlay(0xB4, 100, 0x80, 0x80);
                sPauseCheckpoint = (sPauseCheckpoint + sPauseCheckpointCount - 1) % sPauseCheckpointCount;
                sPauseRepeat = 5;
                p = &gPlatList.sentinel;
                for (i = 0; i < sPauseCheckpoint + 1; i++) {
                    for (p = p->unk00; p != &gPlatList.sentinel; p = p->unk00) {
                        if (p->rest != NULL && (p->rest->armed == 0 || (gCheatsOn & CHEAT_BIT(CHEAT_CHECKPOINTS)))) {
                            break;
                        }
                    }
                }
                sPauseCheckpointPlat = p;
            }
        }
    }
    if (sPauseRepeat > 0) {
        sPauseRepeat--;
    }
    if (sPauseTick < 6) {
        D_802AA720.x += 26.0f;
        D_802AA720.y += 18.0f;
        D_802AA720.scaleX += 0xE9;
        D_802AA720.scaleY += (sPauseLineCount * 0x80 + 0x200) / 6;
        D_802AA828.x += 26.0f;
        D_802AA828.y += 18.0f;
        D_802AA828.scaleX += 0x3A5;
        D_802AA828.scaleY += (sPauseLineCount * 0x80 + 0x200) * 4 / 6;
    } else if (sPauseTick < 12) {
        sPauseAlpha += 0x2A;
        D_802AA720.x = 160.0f;
        D_802AA720.y = 110.0f;
        D_802AA720.scaleX = 0x578;
        D_802AA720.scaleY = sPauseLineCount * 0x80 + 0x200;
        D_802AA828.x = 160.0f;
        D_802AA828.y = 110.0f;
        D_802AA828.scaleX = 0x15E0;
        D_802AA828.scaleY = (sPauseLineCount * 0x80 + 0x200) * 4;
    }
    y = sPauseTitleY;
    textSetFont(0);
    textPrint(0xA0, y, 0xFF, 0xFF, 0xFF, sPauseAlpha, 1.0f, 1.0f, 1, D_801EAB48[gGameState[0].language], 1);
    textSetFont(1);
    y += 30;
    if (sPauseCursor == 0 && !(D_80201004 & 4)) {
        alpha = sPauseAlpha >> 1;
    } else {
        alpha = sPauseAlpha;
    }
    textPrint(0xA0, y, 0xFF, 0xFF, 0xFF, alpha, (sPauseCursor == 0) ? 1.0f : 0.8f,
                  (sPauseCursor == 0) ? 1.0f : 0.8f, 1, D_801EACE4[0][gGameState[0].language], 1);
    y += 20;
    if (sPauseLineOn[0] != 0) {
        if (sPauseLines[sPauseCursor] == 1 && !(D_80201004 & 4)) {
            alpha = sPauseAlpha >> 1;
        } else {
            alpha = sPauseAlpha;
        }
        k = (gSaveSlots[gSaveSlotIndex].unk11 == DIFFICULTY_TIME_TRIAL) ? 4 : 1;
        if (sPauseCheckpointCount >= 2 && k == 1) {
            sprintf(buf, "%s %d/%d", D_801EACE4[1][gGameState[0].language], sPauseCheckpoint + 1, sPauseCheckpointCount);
        } else {
            sprintf(buf, "%s", D_801EACE4[k][gGameState[0].language]);
        }
        textPrint(0xA0, y, 0xFF, 0xFF, 0xFF, alpha, (sPauseLines[sPauseCursor] == 1) ? 1.0f : 0.8f,
                      (sPauseLines[sPauseCursor] == 1) ? 1.0f : 0.8f, 1, buf, 1);
        y += 20;
    }
    if (sPauseLineOn[1] != 0) {
        if (sPauseLines[sPauseCursor] == 2 && !(D_80201004 & 4)) {
            alpha = sPauseAlpha >> 1;
        } else {
            alpha = sPauseAlpha;
        }
        if (gSaveSlots[gSaveSlotIndex].unk11 == DIFFICULTY_TIME_TRIAL) {
            textPrint(0xA0, y, 0xFF, 0xFF, 0xFF, alpha, (sPauseLines[sPauseCursor] == 2) ? 1.0f : 0.8f,
                          (sPauseLines[sPauseCursor] == 2) ? 1.0f : 0.8f, 1, D_801EADB0[2][gGameState[0].language],
                          1);
        } else {
            textPrint(0xA0, y, 0xFF, 0xFF, 0xFF, alpha, (sPauseLines[sPauseCursor] == 2) ? 1.0f : 0.8f,
                          (sPauseLines[sPauseCursor] == 2) ? 1.0f : 0.8f, 1,
                          D_801EACE4[2][gGameState[0].language], 1);
        }
        y += 20;
    }
    if (sPauseLines[sPauseCursor] == 3 && !(D_80201004 & 4)) {
        alpha = sPauseAlpha >> 1;
    } else {
        alpha = sPauseAlpha;
    }
    textPrint(0xA0, y, 0xFF, 0xFF, 0xFF, alpha, (sPauseLines[sPauseCursor] == 3) ? 1.0f : 0.8f,
                  (sPauseLines[sPauseCursor] == 3) ? 1.0f : 0.8f, 1, D_801EACE4[3][gGameState[0].language], 1);
    if (gPads[gPadPort].pressed[3] != 0 && sPauseTick > 12 && sPauseTick < 1000) {
        sPauseTick = 1000;
        sPausePrompt = 0;
        if (sPausePromptL != NULL) {
            sPausePromptL->flags &= ~8;
        }
        if (sPausePromptR != NULL) {
            sPausePromptR->flags &= ~8;
        }
    }
    if (gPads[gPadPort].pressed[0] != 0 && sPauseTick > 12 && sPauseTick < 1000) {
        sfxPlay(0xB5, 100, 0x80, 0x80);
        gPads[gPadPort].ignore[0] = 1;
        sPauseStickHeld = 0;
        gPads[gPadPort].sincePressed[0] = 99999;
        switch (sPauseLines[sPauseCursor]) {
        case 0:
            sPauseTick = 1000;
            break;
        case 1:
            if (gSaveSlots[gSaveSlotIndex].unk11 == DIFFICULTY_TIME_TRIAL) {
                if (sPausePrompt != 0) {
                    if (sPausePrompt == 1) {
                        sPauseTick = 1000;
                        gPlayerStats[2] = gDifficulties[gSaveSlots[gSaveSlotIndex].unk11].lives;
                        gPlayerStats[3] = 3;
                        levelExitRequest(EXIT_RESTART, 1, 0);
                        gGaribTotal = 0;
                        gPlayerStats[0] = 0;
                        sPausePrompt = 0;
                    } else {
                        sPausePrompt = 0;
                        if (sPausePromptL != NULL) {
                            sPausePromptL->flags &= ~8;
                        }
                        if (sPausePromptR != NULL) {
                            sPausePromptR->flags &= ~8;
                        }
                    }
                } else {
                    sPausePromptL = debrisSpawn(120, y - 40, 0.0f, 0.0f, 4, 1);
                    sPausePromptR = debrisSpawn(200, y - 40, 0.0f, 0.0f, 5, 1);
                    sPausePrompt = 1;
                }
            } else {
                gPlayer.unk508 = sPauseCheckpointPlat;
                gPlayer.unk508->rest->countdown = 0x41;
                if (sPauseCheckpointPlat->rest->armed != 0) {
                    sPauseCheckpointPlat->rest->camPos = sPauseCheckpointPlat->act.pos;
                    sPauseCheckpointPlat->rest->camPos.z += 100.0f;
                }
                sPauseTick = 1000;
            }
            break;
        case 2:
            if (sPausePrompt != 0) {
                if (sPausePrompt == 1) {
                    sPauseTick = 1000;
                    levelExitRequest(EXIT_TO_HUB, 1, 0);
                    gPlayerStats[3] = 3;
                    sPausePrompt = 0;
                } else {
                    sPausePrompt = 0;
                    if (sPausePromptL != NULL) {
                        sPausePromptL->flags &= ~8;
                    }
                    if (sPausePromptR != NULL) {
                        sPausePromptR->flags &= ~8;
                    }
                }
            } else {
                sPausePromptL = debrisSpawn(120, y - 20, 0.0f, 0.0f, 4, 1);
                sPausePromptR = debrisSpawn(200, y - 20, 0.0f, 0.0f, 5, 1);
                sPausePrompt = 1;
            }
            break;
        case 3:
            if (sPausePrompt != 0) {
                if (sPausePrompt == 1) {
                    sPauseTick = 1000;
                    levelExitRequest(EXIT_QUIT, 1, 0);
                    sPauseTick = 0;
                    gPaused = 0;
                    gWorldFrozen = 0;
                    sPausePrompt = 0;
                    gModeFrames = 0;
                    gScreenTick = 0;
                    return;
                } else {
                    sPausePrompt = 0;
                    if (sPausePromptL != NULL) {
                        sPausePromptL->flags &= ~8;
                    }
                    if (sPausePromptR != NULL) {
                        sPausePromptR->flags &= ~8;
                    }
                }
            } else {
                sPausePromptL = debrisSpawn(100, y, 0.0f, 0.0f, 4, 1);
                sPausePromptR = debrisSpawn(220, y, 0.0f, 0.0f, 5, 1);
                sPausePrompt = 1;
            }
            break;
        }
    }
    if (!(sPauseTick >= 100 && sPauseTick < 1000)) {
        sPauseTick++;
    }
    if (sPauseTick >= 1000 && sPauseTick < 1007) {
        sPauseAlpha -= 0x2A;
    }
    if (sPauseTick >= 1007) {
        D_802AA720.x += 26.0f;
        D_802AA720.y += 20.0f;
        D_802AA720.scaleX -= 0xE9;
        D_802AA720.scaleY -= (sPauseLineCount * 0x80 + 0x200) / 6;
        D_802AA828.x += 26.0f;
        D_802AA828.y += 20.0f;
        D_802AA828.scaleX -= 0x3A5;
        D_802AA828.scaleY -= (sPauseLineCount * 0x80 + 0x200) * 4 / 6;
        sPauseAlpha = 0;
        gCheatCodeLen = 0;
        memFill(gCheatCode, 0xFF, 8);
    }
    if (sPauseTick == 1012) {
        gPaused = 0;
        gWorldFrozen = 0;
        screenSprUnlink(&D_802AA720);
        screenSprUnlink(&D_802AA828);
        sPauseTick = 0;
    }
    if (sPausePrompt == 0) {
        if (gPads[gPadPort].stickY > 50) {
            if (sPauseStickHeld == 0) {
                if (sPauseCursor != 0) {
                    sPauseCursor--;
                    sfxPlay(0xB3, 100, 0x80, 0x80);
                }
            }
            sPauseStickHeld = 1;
        } else if (gPads[gPadPort].stickY < -50) {
            if (sPauseStickHeld == 0) {
                if (sPauseCursor < sPauseLineCount - 1) {
                    sPauseCursor++;
                    sfxPlay(0xB3, 100, 0x80, 0x80);
                }
            }
            sPauseStickHeld = 1;
        } else {
            sPauseStickHeld = 0;
        }
    } else {
        if (sPausePromptL != NULL) {
            sPausePromptL->y = y + sineWave(1.0f, D_80201004 / 2, 0) * 6.0f;
        }
        if (sPausePromptR != NULL) {
            sPausePromptR->y = y + sineWave(1.0f, D_80201004 / 2, 0) * 6.0f;
        }
        if (sPauseLines[sPauseCursor] == 2) {
            if (sPausePromptL != NULL) {
                sPausePromptL->y -= 20.0f;
            }
            if (sPausePromptR != NULL) {
                sPausePromptR->y -= 20.0f;
            }
        }
        if (sPauseLines[sPauseCursor] == 1) {
            if (sPausePromptL != NULL) {
                sPausePromptL->y -= 40.0f;
            }
            if (sPausePromptR != NULL) {
                sPausePromptR->y -= 40.0f;
            }
        }
        if (sPausePrompt == 2) {
            if (sPausePromptL != NULL) {
                sPausePromptL->x = 400.0f;
            }
            if (sPausePromptR != NULL) {
                sPausePromptR->x = 220.0f;
            }
        }
        if (sPausePrompt == 1) {
            if (sPausePromptL != NULL) {
                sPausePromptL->x = 220.0f;
            }
            if (sPausePromptR != NULL) {
                sPausePromptR->x = 400.0f;
            }
        }
        if ((gPads[gPadPort].stickX > 50 || gPads[gPadPort].stickY < -50) &&
            sPausePrompt == 1) {
            sPausePrompt = 2;
            sfxPlay(0xB3, 100, 0x80, 0x80);
        }
        if ((gPads[gPadPort].stickX < -50 || gPads[gPadPort].stickY > 50) &&
            sPausePrompt == 2) {
            sPausePrompt = 1;
            sfxPlay(0xB3, 100, 0x80, 0x80);
        }
    }
    textSetFont(0);
}

/* End-of-level bookkeeping: beat the level's best time if the run counts,
 * mark the level (and its no-death variant) complete in the save slot, then
 * roll the run counters and commit. */
static s32 levelEndSave(void) {
    s32 ret;

    ret = 0;
    if (sLevelTime < gBestTimes[gLevels[gGameState[0].prevLevel].progressIndex].score) {
        if (gGameState[0].exitFlags & 2) {
            gBestTimes[gLevels[gGameState[0].prevLevel].progressIndex].score = sLevelTime;
            gBestTimes[gLevels[gGameState[0].prevLevel].progressIndex].name[0] = gInitials[0];
            gBestTimes[gLevels[gGameState[0].prevLevel].progressIndex].name[1] = gInitials[1];
            gBestTimes[gLevels[gGameState[0].prevLevel].progressIndex].name[2] = gInitials[2];
        }
    }
    if (gGameState[0].exitFlags & 2) {
        gSaveSlots[gSaveSlotIndex].unk04 |= 1 << gLevels[gGameState[0].prevLevel].progressIndex;
        if (gPlayerStats[1] >= D_80299394[1] && D_80299394[1] > 0) {
            gSaveSlots[gSaveSlotIndex].unk08 |= 1 << gLevels[gGameState[0].prevLevel].progressIndex;
            ret = 1;
        }
    }
    D_80299394[0] = D_80299394[1];
    D_80299394[1] = 0;
    gSaveSlots[gSaveSlotIndex].unk0C = gPlayerStats[0] + gPlayerStats[1] * 10;
    saveRecordSlot(ret);
    saveStoreTimes();
    saveStoreScores();
    saveStoreChecksums();
    return ret;
}

/* The language/mode select screen. Three things are pinned:
 *
 * The 22 init calls are initLevelSystems, `__inline` above (written out, as
 * this function used to have them, the bytes are the same).
 *
 * The gBackdrops drain is the inlined helper, not a written-out loop -- the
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
 * address escapes to menuRunState.
 *
 * gPads[gPadPort] is written out at each use rather than cached in a
 * local: that is what re-loads gPadPort and re-computes the 400x index
 * after the `mode = 4` store, which is what the ROM does. */
void func_801282BC(void) {
    MenuInput mode;

    mode.code = 6;
    if (gScreenTick == 0) {
        D_80201004 = 0;
        gModeFrames = 0;
        initLevelSystems();
        gCamera.follow = &D_801ED3C4;
        loadLevel(LEVEL_HUB_2);
        gFog.enable = 0;
        screenFadeIn();
    }
    if (gModeFrames >= 0x1A) {
        startDrawing("u3dtg");
    }
    menuCameraUpdate();
    if (gScreenTick == 0) {
        D_801E7668 = gViewFov;
        gViewFovTarget = 0x2D;
        gViewFov = 0x2D;
        gFog.r = 0x82;
        gFog.g = 0x82;
        gFog.b = 0xC8;
        gFog.enable = 1;
        gViewFar = 0x9C4;
        texBankLoad(0);
        drainSceneList();
        screenFadeIn();
        textSetFont(1);
    }
    gScreenTick = gScreenTick + 1;
    if (gDrawStopped == 0) {
        mode.code = 6;
        if (gPads[gPadPort].pressed[0] != 0 || gPads[gPadPort].pressed[1] != 0 ||
            gPads[gPadPort].pressed[3] != 0) {
            mode.code = 4;
        }
        if (gPads[gPadPort].pressed[2] != 0) {
            mode.code = 5;
        }
        if (D_801E766A == 0) {
            if (gPads[gPadPort].stickY != 0) {
                if (abs(gPads[gPadPort].stickY) >= 0x29) {
                    D_801E766A = 2;
                }
                if (gPads[gPadPort].stickY >= 0x29) {
                    mode.code = 1;
                } else if (gPads[gPadPort].stickY < -0x28) {
                    mode.code = 0;
                }
            }
        } else {
            D_801E766A = D_801E766A - 1;
        }
        menuRunState(&mode);
    }
}



/* The language select screen (three flags; gGameState[0].language is the
 * language). With osTvType non-zero it picks language 0 and leaves at once.
 * Otherwise the first tick loads the three flag models and the backdrop;
 * left/right move the selection with a five-tick repeat delay; the selected
 * flag swings (sineWave) and the others ease their z rotation back to 0
 * by at most 0.1 a tick, the short way round; a press, or 400 ticks, starts
 * the ten-tick exit.
 *
 * Matched at the first build, so little here was decided by exclusion:
 *  - the stick is Pad's x, at +0 of the record based at 0x801FAA90 (lh at
 *    0x8012892C). That is what re-based this file's Pad from 0x801FAA92.
 *  - the easing is `x = x -/+ MIN(f() / 2.0f, 0.1)` with the macro's double
 *    evaluation: the ROM calls angleDist in the test and again in the
 *    taken arm (0x80128B38, 0x80128B98), loads x once ahead of the compare
 *    and has the add/sub in both arms. Cross-jumping merges the four
 *    statements into the two tails at 0x80128B14 and 0x80128B94.
 *  - `a` is a local: with gFgObjs[i]->rot.z written out at each use the
 *    function is 466 words for 458 (the pointer is reloaded behind each call).
 *  - the quaternion loop has a counter of its own (`j`, $s0 at 0x80128BD0);
 *    reusing `i` puts it in $s2 (451/458).
 *  - the frame's 0x18 untouched bytes at 0x30($sp) are cc1's own temporaries;
 *    they are there without any declaration. */
void selLang(void) {
    s32 i;
    s32 j;
    Actor *a;

    if (D_80000300 != 0) {
        gGameState[0].language = LANGUAGE_ENGLISH;
        gGameState[0].mode = GAME_MODE_MENU;
        D_80201004 = 0;
        gModeFrames = 0;
        setFlythru();
        return;
    }
    if (gModeFrames == 0) {
        sLangTick = 0;
        gGameState[0].language = LANGUAGE_ENGLISH;
        stopDrawing("sellang");
        texBankLoad(0);
        texBankLoad(2);
        debrisInit();
        screenFadeIn();
        objBankLoad(0x46);
        fgObjCreate("flaguk.ndo", 400.0f, -200.0f, 1000.0f, 0.0f, 3.141592654f, 0.0f, 1.6f, 1.6f, 1.6f, 0xFF);
        fgObjCreate("flagfr.ndo", 100.0f, -200.0f, 1000.0f, 0.0f, 3.141592654f, 0.0f, 1.6f, 1.6f, 1.6f, 0xFF);
        fgObjCreate("flagge.ndo", -200.0f, -200.0f, 1000.0f, 0.0f, 3.141592654f, 0.0f, 1.6f, 1.6f, 1.6f, 0xFF);
        for (i = 0; i < 3; i++) {
            actorAllocParts(gFgObjs[i], 4);
            gFgObjs[i]->scale.x = 1.6f;
            gFgObjs[i]->scale.y = 1.6f;
            gFgObjs[i]->scale.z = 1.6f;
            animPlay(gFgObjs[i], 0, 1, 0, 0);
            gFgObjs[i]->anim->frame = i * 10;
        }
        gMenuBackdrop = jalloc(0x70, 1, "Backdrop");
        gMenuBackdrop->unk6C = gMenuBackdrop->unk6D = gMenuBackdrop->unk6E = gMenuBackdrop->alpha = 0xFF;
        backdropLink(gMenuBackdrop);
        texFind(&gMenuBackdrop->tex, crcString("backgr.bmp"), 1);
        gMenuBackdrop->unk58 = 0x400;
        gMenuBackdrop->unk5A = 0x400;
        gFog.r = 0;
        gFog.g = 0;
        gFog.b = 0;
        startDrawing("sellang");
        sndSetMasterVolume(1, 22000);
    }
    debrisUpdateAll();
    if (sLangTick < 1000) {
        if (gModeFrames > 400 || padABStartPressed(gPadPort) != 0) {
            sLangTick = 1000;
            screenFadeOut();
            sfxPlay(0xD8, 0x80, 0x78, 0x78);
        }
    }
    if (gPads[gPadPort].stickX >= 51) {
        if (sLangRepeat == 0) {
            sLangRepeat = 5;
            if (gGameState[0].language < LANGUAGE_GERMAN) {
                gGameState[0].language++;
                sfxPlay(0xD4, 0x80, 0x78, 0x78);
            }
        }
    } else if (gPads[gPadPort].stickX < -50) {
        if (sLangRepeat == 0) {
            sLangRepeat = 5;
            if (gGameState[0].language > LANGUAGE_ENGLISH) {
                gGameState[0].language--;
                sfxPlay(0xD4, 0x80, 0x78, 0x78);
            }
        }
    } else {
        sLangRepeat = 0;
    }
    if (sLangRepeat != 0) {
        sLangRepeat--;
    }
    for (i = 0; i < 3; i++) {
        if (i == gGameState[0].language) {
            gFgObjs[i]->alpha = 100;
            gFgObjs[i]->rot.z = sineWave(sLangFlagPeriod, gModeFrames, 0) / sLangFlagDiv;
        } else {
            gFgObjs[i]->alpha = 50;
            a = gFgObjs[i];
            if (angleDist(a->rot.z, 0.0f) <= 0.01) {
                a->rot.z = 0.0f;
            } else if (a->rot.z < 0.0f) {
                if (-a->rot.z > 3.141592654) {
                    a->rot.z = a->rot.z - MIN(angleDist(a->rot.z, 0.0f) / 2.0f, 0.1);
                } else {
                    a->rot.z = a->rot.z + MIN(angleDist(a->rot.z, 0.0f) / 2.0f, 0.1);
                }
            } else if (a->rot.z > 0.0f) {
                if (a->rot.z > 3.141592654) {
                    a->rot.z = a->rot.z + MIN(angleDist(a->rot.z, 0.0f) / 2.0f, 0.1);
                } else {
                    a->rot.z = a->rot.z - MIN(angleDist(a->rot.z, 0.0f) / 2.0f, 0.1);
                }
            }
        }
    }
    for (j = 0; j < D_801EC860; j++) {
        eulerToQuat(&gFgObjs[j]->orient, &gFgObjs[j]->rot.x);
    }
    gModeFrames++;
    D_80201004++;
    if (sLangTick < 100 || sLangTick >= 1000) {
        sLangTick++;
    }
    if (sLangTick == 1010 || gPad0Present == 0) {
        if (D_80000300 != 0) {
            gGameState[0].language = LANGUAGE_ENGLISH;
        }
        for (i = 0; i < 3; i++) {
            screenSprUnlink(&D_801F9370[i]);
        }
        fgObjsFree();
        freeScn();
        jfree(&gMenuBackdrop);
        gGameState[0].mode = GAME_MODE_MENU;
        D_80201004 = 0;
        gModeFrames = 0;
        setFlythru();
    }
}

/* A gate on the currently selected save slot. The single result variable is
 * the ROM's own shape, not a convenience: $a2 is zeroed once in the delay
 * slot of the first branch, every failure path reaches one `jr $ra` /
 * `addu $v0,$a2,$zero`, and the two success points only set $a2 to 1. The
 * 0x1C stride appears as the ((i << 3) - i) << 2 that src/game/savegame.c
 * already proved for this array. */
static s32 bonusLevelOpen(void) {
    s32 ret;
    s32 shift;

    ret = 0;
    if (gCheatsOn & CHEAT_BIT(CHEAT_OPEN_LEVELS)) {
        ret = 1;
    } else if (gSaveSlots[gSaveSlotIndex].unk11 != DIFFICULTY_EASY) {
        shift = (gGameState[0].world - 1) * 5;
        if ((gSaveSlots[gSaveSlotIndex].unk04 >> (shift + 4)) & 1) {
            ret = 1;
        } else if (((gSaveSlots[gSaveSlotIndex].unk08 >> shift) & 1) &&
                   ((gSaveSlots[gSaveSlotIndex].unk08 >> (shift + 1)) & 1) &&
                   ((gSaveSlots[gSaveSlotIndex].unk08 >> (shift + 2)) & 1)) {
            ret = 1;
        }
    }
    return ret;
}

/* (reason, freeze, counts): asks levelTransition for exit `reason` once the
 * fade is done; `counts` sets exitFlags bit 1 (the exit counts for the best
 * time and the level's completion). The reasons are listed in
 * notes/subsystems/flow.md.
 *
 * `(f32)D_80290198` is an explicit cast: the ROM does cvt.s.w
 * then cvt.d.s, where `int / double` would be a single cvt.d.w. The two
 * divisors really are typed differently -- div.d against the 60Hz frame time
 * and div.s against 20.0f -- so one is a double literal and the other an
 * f32. The single `swc1` at the merge is jump.c cross-jumping the two arms'
 * identical two-word tails, so the if/else with a store per arm is right and
 * a ternary is not needed. `|= 2` and `|= 3` are indistinguishable here,
 * since combine folds (x|1)|2 to ori x,3. */
void levelExitRequest(s32 reason, s32 freeze, s32 counts) {
    if ((gGameState[0].exitFlags & 1) == 0 || reason == EXIT_QUIT) {
        gGameState[0].exitFlags |= 1;
        if (counts != 0) {
            gGameState[0].exitFlags |= 2;
        }
        gGameState[0].exitReason = reason;
        if (gGameState[0].fadeTarget == 0) {
            screenFadeOut();
        }
        sEolTick = 0;
        if (D_80000300 == 0) {
            sLevelTime = (f32)gPlayerStats[4] / 16.666666666666668;
        } else {
            sLevelTime = (f32)gPlayerStats[4] / 20.0f;
        }
        if (freeze != 0) {
            gWorldFrozen = 1;
        }
        if (reason == EXIT_QUIT) {
            hiScoreInsert(gPlayerStats[0]);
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
s32 levelIsBonus(void) {
    s32 ret = 0;

    if (gGameState[0].level == LEVEL_ATLANTIS_BONUS || gGameState[0].level == LEVEL_CARNIVAL_BONUS || gGameState[0].level == LEVEL_PIRATES_BONUS ||
        gGameState[0].level == LEVEL_PREHIST_BONUS || gGameState[0].level == LEVEL_FEAR_BONUS || gGameState[0].level == LEVEL_SPACE_BONUS) {
        ret = 1;
    }
    return ret;
}



/* The ending's own state: the wizard's fireball (a Bullet from
 * bulletNew) and where it circles, the backdrop it fades to, the fade
 * counter, the frame of the throw and the fireball's speeds. All reached
 * only by outroUpdate. D_8028D7E0 is the level's own fog
 * (src/game/water.c). */
static s16    sOutroThrowFrame;
static f32    sOutroCircleRate;
static f32    sOutroFireballSpeed;
static f32    sOutroSmokeRise;
static s32    sOutroWhiteout;
void pclRingScaled(Vec3f *pos, s32 arg1, f32 arg2, f32 arg3);
void bulletFlash(Vec3f *pos);
void vec3RotateAxisAngle(Vec3f *dst, Vec3f *src, Quat *q);

/* The outro (level 0x2F, "OUTRO"), one call a frame, keyed on the animation time `t` of the first
 * actor in the list (its ActAnim.unk4C). When that animation reports done
 * the screen whites out over three calls, every actor but the scene's is
 * dropped to y = -8000, the "wizend2" backdrop replaces the scene and fades
 * in; when it is opaque D_801E7468 hands over to the summary screen
 * (outroSummary). Before that: sparks along the staff (t in 200..260,
 * 450..500 and below 200), a flash at 428, the fireball thrown at frame
 * sOutroThrowFrame and steered round gCamColSphs's first joint until it comes
 * within sOutroFireballSpeed, and smoke shrunk by 0.6 from 520 to 570.
 *
 * Matched at the first build. What the ROM shows that the source follows:
 *  - `t` is a local: $f22 across every call from 0x80129204.
 *  - the three range tests on constants are `a && b` (two flags and an
 *    `and`, 0x80129208..0x80129238); the one against the s16 sOutroThrowFrame is
 *    two branches by itself (0x80129418, 0x80129430).
 *  - the alpha is `MIN(n * 30, 0xFF)` (beql with the 0xFF in the slot).
 *  - `(f32)p->unk114 * 0.6` with the cast: cvt.s.w then cvt.d.s; the u16
 *    targets take the unsigned conversion (the 2147483648.0 at 0x80101800
 *    and 0x80101810), the s16 ones a bare trunc.w.d.
 *  - the scene list's drain is drainSceneList(): the four-word head at
 *    0x801290E4 and the slot at 0x38($sp).
 *  - sp28 is a Quat: its w (0x34($sp)) is the angle vec3RotateAxisAngle turns
 *    sp18 by.
 * The read of gActors.sentinel.unk00->unkDC at 0x801291F8 is reached with a
 * null head when the list is empty; the test above it guards only the
 * white-out (the ROM: `beqz $v0` at 0x80129194 lands on the `lw 0xDC($v0)`).
 *
 * randInt: seven calls, all with integer constants (30, 9, 19). */
static void outroUpdate(void) {
    Vec3f sp18;
    Quat sp28;
    Actor *a;
    Pcl *pcl;
    f32 t;
    s32 i;

    if (D_801E7468 != 0) {
        outroSummary();
        return;
    }
    if (gModeFrames == 1) {
        sOutroFireball = NULL;
        sOutroWhiteout = 0;
    }
    if (sOutroWhiteout != 0) {
        sOutroWhiteout++;
        if (sOutroWhiteout < 4) {
            gFog.r = gFog.g = gFog.b = 0xFF;
            D_8028D7E0.r = D_8028D7E0.g = D_8028D7E0.b = 0xFF;
            for (a = gActors.sentinel.next; a != &gActors.sentinel; a = a->next) {
                if (a != &gCamEye) {
                    a->pos.y = -8000.0f;
                }
            }
            gSprs.sentinel.next->pos.y = -8000.0f;
            sOutroBackdrop = jalloc(0x70, 1, "Backdrop");
            texFind(&sOutroBackdrop->tex, crcString("wizend2.bmp"), 1);
            sOutroBackdrop->unk6C = sOutroBackdrop->unk6D = sOutroBackdrop->unk6E = 0xFF;
            sOutroBackdrop->unk58 = 0x400;
            sOutroBackdrop->unk5A = 0x400;
            drainSceneList();
            backdropLink(sOutroBackdrop);
        }
        sOutroBackdrop->alpha = MIN(sOutroWhiteout * 30, 0xFF);
        if (sOutroBackdrop->alpha == 0xFF) {
            D_801E7468 = 1;
            sOutroWhiteout = 0;
        }
        return;
    }
    if (gActors.sentinel.next != NULL && gActors.sentinel.next->anim != NULL &&
        gActors.sentinel.next->anim->ended != 0) {
        sOutroWhiteout = 1;
        gFog.r = gFog.g = gFog.b = 0xFF;
        D_8028D7E0.r = D_8028D7E0.g = D_8028D7E0.b = 0xFF;
    }
    t = gActors.sentinel.next->anim->frame;
    if (t > 200.0f && t < 260.0f) {
        VSUB(&sp18, &gCamColSphs[0].unk0C, &gCamColSphs[0].unk00);
        if (randInt(30) < 20) {
            bulletSpawnScaled(&gCamColSphs[0].unk00, &sp18, 6, 3.0f, 2.0f);
        } else {
            bulletSpawnScaled(&gCamColSphs[0].unk00, &sp18, 0x11, 2.0f, 1.5f);
        }
    }
    if (t >= 428.0f && t < 429.0f) {
        pclRingScaled(&gCamColSphs[0].unk00, 4, 0.0f, 2.0f);
    }
    if (t > 450.0f && t < 500.0f) {
        if (gModeFrames & 1) {
            sp18 = gCamColSphs[0].unk00;
            sp18.y -= 14.0f;
            sp18.x += randInt(9) - 4;
            sp18.z += randInt(9) - 4;
            pclSpawn(0, &sp18, &D_801ED3C4, 0, 0);
        }
    }
    if (t >= sOutroThrowFrame && t < sOutroThrowFrame + 1) {
        screenFadeSet(0xFF, 0xFF, 0, 0xFF, -30);
        sOutroFireball = bulletNew(7);
        sOutroFireball->act.pos = gCamColSphs[1].unk00;
        VSUB(&sOutroFireball->act.vel, &gCamColSphs[0].unk00, &sOutroFireball->act.pos);
        vec3Normalize(&sOutroFireball->act.vel);
        VSCALE(&sOutroFireball->act.vel, 7.0f);
        bulletSetup(sOutroFireball, 0, 0);
        sOutroFireball->sub[0].r = 0xFF;
        sOutroFireball->sub[0].g = 0x32;
        sOutroFireball->sub[0].b = 0x32;
        bulletLink(sOutroFireball);
        VADD(&sp18, &sOutroFireball->act.pos, &sOutroFireball->act.vel);
        bulletFlash(&sp18);
        sOutroFireball->act.vel.x = sOutroFireball->act.vel.y = sOutroFireball->act.vel.z = 0.0f;
        D_801F846C = sOutroFireball->act.pos;
    }
    if (sOutroFireball != NULL) {
        VSUB(&sp28.xyz, &gCamColSphs[0].unk00, &D_801F846C);
        if (VEC_LEN(&sp28.xyz) < sOutroFireballSpeed) {
            pclSpawn(0xF, &sOutroFireball->act.pos, &D_801ED3C4, 0, 0);
            pclBurst(&sOutroFireball->act.pos, 5, 0x13);
            bulletFree(sOutroFireball);
            sOutroFireball = NULL;
        } else {
            vec3Normalize(&sp28.xyz);
            sp28.w = gModeFrames / sOutroCircleRate;
            sp18.x = 6.0f;
            sp18.y = 0.0f;
            sp18.z = 0.0f;
            vec3RotateAxisAngle(&sp18, &sp18, &sp28);
            VSCALE(&sp28.xyz, sOutroFireballSpeed);
            VADD(&D_801F846C, &D_801F846C, &sp28.xyz);
            VADD(&sOutroFireball->act.pos, &D_801F846C, &sp18);
        }
    }
    if (t > 520.0f && t < 570.0f) {
        if ((gModeFrames & 1) == 0) {
            if (t < 555.0f) {
                sp18.x = (randInt(9) - 4) / 5.0f;
                sp18.y = 2.0f;
                sp18.z = (randInt(9) - 4) / 5.0f;
            } else {
                sp18.x = -1.5f;
                sp18.y = 0.2f;
                sp18.z = (randInt(9) - 4) / 7.0f;
            }
            pcl = pclSpawn(1, &gCamColSphs[1].unk00, &sp18, 0, 0);
            if (pcl != NULL) {
                pcl->act.pos.y += sOutroSmokeRise;
                pcl->spr.pos.y += sOutroSmokeRise;
                pcl->spr.anim.desc.scaleStart = (f32)pcl->spr.anim.desc.scaleStart * 0.6;
                pcl->spr.anim.desc.scaleEnd = (f32)pcl->spr.anim.desc.scaleEnd * 0.6;
                pcl->spr.scaleX = (f32)pcl->spr.scaleX * 0.6;
                pcl->spr.scaleY = (f32)pcl->spr.scaleY * 0.6;
                pcl->spr.r = 0xFF;
                pcl->spr.g = 0xFF;
                pcl->spr.b = 0xFF;
                pcl->spr.a = 0xFF;
                pcl->spr.anim.desc.alphaStart = 0xFF;
                pcl->spr.anim.desc.alphaEnd = 0x40;
            }
        }
    }
    if (t < 200.0f) {
        for (i = 2; i < 9; i++) {
            if (gModeFrames & 1) {
                sp18.x = gCamColSphs[i].unk00.x + randInt(19) - 9.0f;
                sp18.y = gCamColSphs[i].unk00.y + randInt(19) - 9.0f;
                sp18.z = gCamColSphs[i].unk00.z + randInt(19) - 9.0f;
                pclSpawn(10, &sp18, &D_801ED3C4, 0, 0);
            }
        }
    }
}


/* The hub cutscene's captions: the animation frame each goes up on and how
 * long it stays, ended by a zero frame; D_801EAC68 has the three languages'
 * text for each. The three bytes at 0x801E76A0 are a colour read r, g, b;
 * they are u8[3] and not src/game/screen.c's 8-byte Rgb, because the s16
 * sIntroCaptionTimer sits four bytes in. */
typedef struct Caption {
    /* 0x00 */ s16 frame;
    /* 0x02 */ s16 duration;
} Caption;

static Caption sIntroCaptions[9];
extern char   *D_801EAC68[][3];
static s16     sIntroCaptionTimer;
static u8      sIntroSmokeRgb[3];
static s32     sIntroDimStart;
static s32     sIntroDimEnd;
static f32     sIntroDimFactor;
extern u8      gAmbientR;
extern u8      gAmbientG;
extern u8      gAmbientB;
void pclRing(Vec3f *a, s32 b, f32 c);

/* THIS OBJECT'S .data, defined here in the ROM's order: vram 0x801E6790..
 * 0x801E76A6 (ROM 0xE7790..0xE86A6), every value the ROM's.
 * notes/code_8011C7F0_DATA.md has the extent and the evidence. The block
 * stands here, below the Caption type it needs; the externs above (and in
 * include/game.h) are what the code ahead of it sees. Pieces nothing
 * references are marked UNKNOWN where they stand.
 *
 * The best times by level, five a world, and the defaults they are reset
 * to (records.c, savegame.c and main.c reach them too). */
LevelBest gBestTimes[32] = {
    { 90, "WUK" },
    { 150, "CAD" },
    { 270, "MAT" },
    { 135, "DIB" },
    { 245, "STE" },
    { 450, "KEV" },
    { 360, "NIK" },
    { 330, "ALX" },
    { 120, "FLN" },
    { 110, "JIM" },
    { 500, "TDY" },
    { 315, "JOF" },
    { 360, "TOM" },
    { 160, "XRS" },
    { 190, "JON" },
    { 180, "RIK" },
    { 450, "TNY" },
    { 450, "ASH" },
    { 145, "DAZ" },
    { 85, "PST" },
    { 315, "ROB" },
    { 225, "GRM" },
    { 315, "GDY" },
    { 280, "SCT" },
    { 40, "JSE" },
    { 315, "TEE" },
    { 180, "IAN" },
    { 600, "MIK" },
    { 360, "BEN" },
    { 190, "SAT" },
    { 15, "BUM" },
    { 15, "BUM" },
};
LevelBest gBestTimesDefault[32] = {
    { 90, "WUK" },
    { 150, "CAD" },
    { 270, "MAT" },
    { 135, "DIB" },
    { 225, "STE" },
    { 450, "KEV" },
    { 360, "NIK" },
    { 330, "ALX" },
    { 120, "FLN" },
    { 110, "JIM" },
    { 500, "TDY" },
    { 315, "JOF" },
    { 360, "TOM" },
    { 150, "XRS" },
    { 190, "JON" },
    { 180, "RIK" },
    { 450, "TNY" },
    { 450, "ASH" },
    { 135, "DAZ" },
    { 85, "PST" },
    { 315, "ROB" },
    { 225, "GRM" },
    { 315, "GDY" },
    { 270, "SCT" },
    { 40, "JSE" },
    { 315, "TEE" },
    { 180, "IAN" },
    { 600, "MIK" },
    { 360, "BEN" },
    { 190, "SAT" },
    { 15, "BUM" },
    { 15, "BUM" },
};

/* The levels, 48 of them, 0x38 bytes each: the name the debug menu and the
 * level select print, then the members include/game.h's Level gives.
 * Several name buffers hold bytes after their NUL ("50%", "90%" and the like,
 * at +0x18): the ROM has them, so the initialisers spell them, as string
 * literals with the NULs written out. */
Level gLevels[48] = {
    { "HUB 1", 2, 30, 1000, { 0 }, 28, 0xFFFF },
    { "HUB 2", 3, 30, 1000, { 0 }, 28, 0xFFFF },
    { "HUB 3\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0" "50%", 4, 30, 1000, { 0 }, 29, 0xFFFF },
    { "HUB 4\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0" "50%", 5, 30, 1000, { 0 }, 30, 0xFFFF },
    { "HUB 5\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0" "50%", 6, 30, 1000, { 0 }, 31, 0xFFFF },
    { "HUB 6\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0" "50%", 7, 30, 1000, { 0 }, 32, 0xFFFF },
    { "HUB 7\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0" "50%", 8, 30, 1000, { 0 }, 32, 0xFFFF },
    { "HUB 8\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0" "50%", 9, 30, 1000, { 0 }, 33, 0xFFFF },
    { "CAVE\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\090%", 10, 30, 2000, { 0 }, 0, 0xFFFF },
    { "ASSAULT COURSE\0\0\0\0\0\0\0\0\0\090%", 11, 30, 1000, { 0 }, 25, 0xFFFF },
    { "ATLANTIS 1\0\0\0\0\0\0\0\0\0\0\0\0\0\095%", 13, 0, 800, { 0 }, 1, 0xFFFF },
    { "ATLANTIS 2\0\0\0\0\0\0\0\0\0\0\0\0\0\090%", 14, 1, 1000, { 0 }, 2, 0xFFFF },
    { "ATLANTIS 3\0\0\0\0\0\0\0\0\0\0\0\0\0\090%", 15, 2, 1000, { 0 }, 3, 0xFFFF },
    { "ATLANTIS BOSS\0\0\0\0\0\0\0\0\0\0\095%", 17, 3, 1500, { 0 }, 4, 0xFFFF },
    { "ATLANTIS BONUS\0\0\0\0\0\0\0\0\0\0" "0%", 18, 4, 1100, { 0 }, 58, 0x168 },
    { "CARNIVAL 1\0\0\0\0\0\0\0\0\0\0\0\0\0\090%", 20, 5, 1000, { 0 }, 5, 0xFFFF },
    { "CARNIVAL 2\0\0\0\0\0\0\0\0\0\0\0\0\0\080%", 21, 6, 1000, { 0 }, 6, 0xFFFF },
    { "CARNIVAL 3\0\0\0\0\0\0\0\0\0\0\0\0\0\080%", 23, 7, 1000, { 0 }, 7, 0xFFFF },
    { "CARNIVAL BOSS\0\0\0\0\0\0\0\0\0\0\095%", 25, 8, 1800, { 0 }, 8, 0xFFFF },
    { "CARNIVAL BONUS\0\0\0\0\0\0\0\0\0\080%", 26, 9, 1200, { 0 }, 58, 0x5A },
    { "PIRATES 1\0\0\0\0\0\0\0\0\0\0\0\0\0\0\080%", 39, 10, 1000, { 0 }, 9, 0xFFFF },
    { "PIRATES 2\0\0\0\0\0\0\0\0\0\0\0\0\0\0\090%", 40, 11, 1000, { 0 }, 10, 0xFFFF },
    { "PIRATES 3\0\0\0\0\0\0\0\0\0\0\0\0\0\0\080%", 43, 12, 1000, { 0 }, 11, 0xFFFF },
    { "PIRATES BOSS\0\0\0\0\0\0\0\0\0\0\0\095%", 44, 13, 1200, { 0 }, 12, 0xFFFF },
    { "PIRATES BONUS\0\0\0\0\0\0\0\0\0\0\0" "0%", 45, 14, 800, { 0 }, 58, 0xB4 },
    { "PREHIST 1\0\0\0\0\0\0\0\0\0\0\0\0\0\0\080%", 47, 15, 1000, { 0 }, 13, 0xFFFF },
    { "PREHIST 2\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0" "60%", 49, 16, 1000, { 0 }, 14, 0xFFFF },
    { "PREHIST 3\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0" "60%", 52, 17, 1000, { 0 }, 15, 0xFFFF },
    { "PREHIST BOSS\0\0\0\0\0\0\0\0\0\0\0\0" "60%", 53, 18, 3000, { 0 }, 16, 0xFFFF },
    { "PREHIST BONUS\0\0\0\0\0\0\0\0\0\0\0" "0%", 54, 19, 1200, { 0 }, 58, 0x3C },
    { "FEAR 1\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\080%", 56, 20, 1000, { 0 }, 17, 0xFFFF },
    { "FEAR 2\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\080%", 58, 21, 1000, { 0 }, 18, 0xFFFF },
    { "FEAR 3\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0" "70%", 61, 22, 1000, { 0 }, 19, 0xFFFF },
    { "FEAR BOSS\0\0\0\0\0\0\0\0\0\0\0\0\0\0\095%", 62, 23, 1800, { 0 }, 20, 0xFFFF },
    { "FEAR BONUS\0\0\0\0\0\0\0\0\0\0\0\0\0\0" "0%", 63, 24, 800, { 0 }, 58, 0x5A },
    { "SPACE 1\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0" "70%", 29, 25, 1000, { 0 }, 21, 0xFFFF },
    { "SPACE 2\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0" "0%", 30, 26, 1000, { 0 }, 22, 0xFFFF },
    { "SPACE 3\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0" "50%", 31, 27, 1000, { 0 }, 23, 0xFFFF },
    { "SPACE BOSS 1\0\0\0\0\0\0\0\0\0\0\0\080%", 33, 28, 3750, { 0 }, 24, 0xFFFF },
    { "SPBTWEEN\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0" "0%", 71, 30, 800, { 0 }, 24, 0xFFFF },
    { "SPACE BOSS 2\0\0\0\0\0\0\0\0\0\0\0\0" "50%", 33, 28, 5000, { 0 }, 24, 0xFFFF },
    { "SPACE BONUS\0\0\0\0\0\0\0\0\0\0\0\0\0" "0%", 35, 29, 1000, { 0 }, 58, 0x96 },
    { "WAYROOM\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0" "0%", 67, 30, 800, { 0 }, 0, 0xFFFF },
    { "PRESENT\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0" "0%", 68, 30, 800, { 0 }, 59, 0xFFFF },
    { "FLYTHRU\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0" "0%", 9, 30, 800, { 0 }, 33, 0xFFFF },
    { "FLYTHRU2\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0" "0%", 9, 30, 800, { 0 }, 33, 0xFFFF },
    { "INTRO\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0" "0%", 65, 30, 800, { 0 }, 26, 0xFFFF },
    { "OUTRO\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0\0" "0%", 66, 30, 800, { 0 }, 27, 0xFFFF },
};

/* The worlds' records (World, above). */
static World sWorlds[7] = {
    { 64, 9, { 0, 0, 0, 0, 0 }, 0, "endlev2.bmp" },
    { 12, 3, { 10, 11, 12, 13, 14 }, 12, "atlantis.bmp" },
    { 19, 4, { 15, 16, 17, 18, 19 }, 17, "carnivbg.bmp" },
    { 38, 6, { 20, 21, 22, 23, 24 }, 22, "pirmoon.bmp" },
    { 46, 7, { 25, 26, 27, 28, 29 }, 27, "prehist.bmp" },
    { 55, 8, { 30, 31, 32, 33, 34 }, 32, "fearme.bmp" },
    { 27, 5, { 35, 36, 37, 38, 41 }, 37, "space2.bmp" },
};
/* UNKNOWN: a word holding 1, behind the last World, that nothing
 * references. s32 is the smallest declaration that keeps the captions at
 * 0x801E743C; it is not a recovered type. */
static s32 D_801E7438 = 1;

/* The hub cutscene's captions (Caption, above): seven, the zero frame that
 * ends them, and one more record the loop never reaches. */
static Caption sIntroCaptions[9] = {
    { 88, 30 }, { 268, 30 }, { 473, 30 }, { 756, 30 }, { 873, 30 }, { 1018, 30 }, { 1139, 30 }, { 0, 0 }, { 0, 30 },
};
s16 gExitWalkTimer = 0;
s16 D_801E7462 = 0;
s16 D_801E7464 = 0;
static s16 sExitDelay = 0;
static s16 D_801E7468 = 0;
static s32 sEolTick = 0;
s32 gGameOverTick = 0;
static s32 sEowTick = 0;
static s32 sErrorTick = 0;
s32 gScreenTick = 0;

/* 0x80 bytes of 0xFF, and the descriptor-like words below hold its address. */
static u8 sFadeTexels[0x80] = {
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
    0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF,
};

/* The three difficulties (collect.c reads them too). */
Difficulty gDifficulties[3] = {
    { 10, 40, 5000 }, { 5, 50, 10000 }, { 3, 60, 15000 },
};
/* UNKNOWN, all eight: 0x24 bytes behind the difficulties that nothing
 * references by name -- three zero words, the halfwords 8, 8, 4, 4, then
 * 0x80, 2, the ADDRESS of sFadeTexels (the 0x80-byte buffer above: 0x80 is
 * its size) and a zero. They read like one descriptor of that buffer, but
 * no code shows its shape, so each piece is its own smallest declaration;
 * the pointer is written as the address it is, which the ROM held as a raw
 * word. */
static s32 D_801E750C[3] = { 0, 0, 0 };
static s16 D_801E7518[4] = { 8, 8, 4, 4 };
static s32 D_801E7520 = 0x80;
static s32 D_801E7524 = 2;
static u8 *D_801E7528 = sFadeTexels;
static s32 D_801E752C = 0;

/* The game's state record, read by some thirty files (include/game.h's
 * GameState): mode 1 at start. */
GameState gGameState[1] = {
    { 1, -1, -1, 0, 0, { 0, 0, 0, 0, 0, 0, 0 }, 0, 0, 0, 0, 0,
      "",
      0, 0, 0, 0, 0, 0 },
};

static s32 sSecretBankToggle = 0;
static s32 sTitleCursorShown = 999;
static u8 sTitleCursor = 0;
static u8 sTitleRepeat = 0;
static s32 D_801E759C = 0;
static s32 sLevelSelectCursor = 0;
static s32 sLevelSelectShown = 999;
static s32 sLevelSelectRepeat = 0;
static s32 sTimeTrialCursor = 0;
static s32 sTimeTrialShown = 999;
static s32 sTimeTrialRepeat = 0;

static s16 sEolSlideX[6] = { 110, 220, 210, 110, 120, 195 };
static u8 sEolHoldOff = 0;
static s32 D_801E75C8 = 10;
static s32 D_801E75CC = 17;
static f32 sEowWavePeriod = 4.0f;
static f32 sEowWaveSpread = 3.0f;
static f32 sEowWaveHeight = 10.0f;

static s32 sEowWellX[3] = { 130, 130, 110 };
static s32 sEowDoneX[3] = { 190, 190, 185 };
static s16 sEowHoldOff = 0;
static f32 sEowHeadingX = 0.0f;
static f32 sEowHeadingSpeed = 1.0f;
static s16 sEowHeadingBounces = 0;
static f32 sEowWaveY = 0.0f;
static f32 sEowWaveSpeed = 1.0f;
static s16 sEowWaveBounces = 0;
static u8 sErrorHoldOff = 0;
static s32 sStarFadeStepUp = 50;
static s32 sStarFadeStepDown = 20;
static s16 sOutroSummaryHoldOff = 0;
static f32 sCaveBallSpeed = 7.0f;
s16 gWarpTimer = 0;
static f32 sExitSparkStep = 0.4f;
static f32 sExitSparkAngle = 0.0f;
static f32 sMenuCamAngle = 0.0f;

static Vec3f sMenuOrbitEyeBase = { 0.0f, 600.0f, 900.0f };
static Vec3f sMenuOrbitLookBase = { -160.0f, 300.0f, 200.0f };
static f32 sMenuOrbitAngle = 0.0f;
static u8 sGameOverHoldOff = 0;
static ScreenDebris *sPausePromptL = 0;
static ScreenDebris *sPausePromptR = 0;

s16 gMusicVolumeNow = 0;
s16 gSfxVolumeNow = 0;
static s32 sPauseTick = 0;
static f32 D_801E7660 = 0.0f;
static u8 sPauseAlpha = 0;
static u8 sPauseCursor = 0;
static u8 sPauseStickHeld = 1;
static u8 sPausePrompt = 0;
static s16 D_801E7668 = 0;
static s16 D_801E766A = 0;
static f32 sLangFlagPeriod = 5.0f;
static f32 sLangFlagDiv = 2.0f;
static u8 sLangRepeat = 0;
static s32 sLangTick = 0;
static s16 sOutroThrowFrame = 456;
static f32 sOutroCircleRate = 1.5f;
static f32 sOutroFireballSpeed = 8.0f;
static f32 sOutroSmokeRise = 6.0f;
static s32 sOutroWhiteout = 0;
static s32 sIntroDimStart = 530;
static s32 sIntroDimEnd = 551;
static f32 sIntroDimFactor = 0.85f;
static s32 D_801E769C = 3;

static u8 sIntroSmokeRgb[3] = { 0x82, 0xFF, 0x14 };
static s16 sIntroCaptionTimer = 0;

/* The intro (level 0x2E, "INTRO"; it swaps in "hubevil.bmp"), one call a
 * frame, keyed on the frame counter gModeFrames and on the animation of the
 * first actor in the list (nmeAnimPassed answers "did it reach frame x this
 * tick"): captions from sIntroCaptions, flashes at 777..779, the fog and the
 * backdrop changed at 779, smoke between 0x152 and 0x1A4, a burst of twelve
 * at 0x1BD, the lights dimmed by sIntroDimFactor a frame between sIntroDimStart and
 * sIntroDimEnd, three fireballs at 831, 841 and 851 (released at 0x36C), and
 * sparks along joints 3..9.
 *
 * What the ROM decided:
 *  - the two smoke sizes are `(gModeFrames * 3 - K + randInt(0x38)) / 2`
 *    in that order of terms. Five orders were built: with the call first, or
 *    the constant last, fold moves the constant onto the other operand
 *    (767..777/783).
 *  - 0x802991A8, the list of scrolling textures, is a member of the object
 *    at 0x802991A0: `lw $a0,0x8($v1)` at 0x8012A1A0 with $v1 = &gLights.
 *    As a symbol of its own it is 745/783.
 *  - the colour statements are chains ending in the gAmbientR.. scalar
 *    (stored first), and the list's are `unk20 = unk2C = v` (0x2C stored
 *    first).
 *  - `if (--sIntroCaptionTimer == 0)`: the decremented value is tested in the
 *    register it was stored from (0x80129BA0..0x80129BAC).
 *  - the three-fireball block re-reads sIntroFireballs[sIntroFireballCount] at every use;
 *    the ROM reloads the pointer behind each float store (0x8012A4C4,
 *    0x8012A4D8, 0x8012A4EC, ...).
 *  - `a` is read once, at the top, and kept ($s5 from 0x80129B0C).
 * Byte-identical either way: the last test as two nested `if`s; the vector
 * macros against direct members.
 *
 * The frame has 0x18 untouched bytes at 0x40($sp); they are there without any
 * declaration (slots cc1 allocates itself).
 *
 * randInt: twenty calls, all with integer constants. */
static void introUpdate(void) {
    Vec3f sp30;
    Actor *a = gActors.sentinel.next;
    Bullet *m;
    LightNode *n;
    Pcl *pcl;
    s32 i;

    if (gModeFrames < 2) {
        sIntroCaptionTimer = 0;
        sIntroFireballs[0] = sIntroFireballs[1] = sIntroFireballs[2] = NULL;
        sIntroFireballCount = 0;
    }
    if (sIntroCaptionTimer != 0) {
        if (sIntroCaptionTimer < 10) {
            sIntroCaption->a -= 25;
        }
        if (--sIntroCaptionTimer == 0) {
            textQueueRemove(sIntroCaption);
            return;
        }
    } else {
        for (i = 0; sIntroCaptions[i].frame != 0; i++) {
            if (nmeAnimPassed(sIntroCaptions[i].frame, a) != 0) {
                screenFadeSet(0xFF, 0xFF, 0xFF, 0x118, 1);
                sIntroCaption = textPrint(0xA0, 0xC8, 0xFF, 0xFF, 0xFF, 0xFF, 0.8f, 0.8f, 0,
                                           D_801EAC68[i][gGameState[0].language], 1);
                sIntroCaptionTimer = sIntroCaptions[i].duration + 10;
            }
        }
    }
    if (nmeAnimPassed(777.0f, a) != 0 || nmeAnimPassed(778.0f, a) != 0 || nmeAnimPassed(779.0f, a) != 0) {
        screenFadeSet(0xFF, 0, 0, 0xFF, 0);
    }
    if (nmeAnimPassed(779.0f, a) != 0) {
        gFog.r = 0xA4;
        gFog.g = 0x10;
        gFog.b = 2;
        gFog.min = 0x3D4;
        D_8028D7E0 = gFog;
        gViewFar = 3000;
        texFind(&gBackdrops.sentinel.next->tex, crcString("hubevil.bmp"), 1);
        gBackdrops.sentinel.next->tex->height--;
    }
    if (gModeFrames >= 0x35C && gModeFrames <= 0x36C) {
        if (gModeFrames == 0x36C) {
            for (i = 0; i < 3; i++) {
                bulletFree(sIntroFireballs[i]);
            }
        } else {
            sp30.x = 0.707f;
            sp30.y = -0.707f;
            sp30.z = 0.0f;
            vec3AddScaled(&sIntroFireballs[0]->act.pos, &gCamColSphs[2].unk00, &sp30, (0x36B - gModeFrames) * 4);
        }
    }
    if (gModeFrames >= 0x152 && gModeFrames <= 0x1A4) {
        if ((gModeFrames & 1) == 0) {
            m = bulletNew(0x11);
            m->act.pos.x = -25.0f;
            m->act.pos.y = -40.0f;
            m->act.pos.z = 0.0f;
            m->act.pos.x += randInt(0x19) - 12;
            m->act.pos.z += randInt(0x19) - 12;
            m->act.vel.x = 0.0f;
            m->act.vel.y = randInt(4) + 4;
            m->act.vel.z = 0.0f;
            bulletSetup(m, 0, 0);
            m->sub[0].anim.desc.scaleStart = (gModeFrames * 3 - 0x3DE + randInt(0x38)) / 2;
            m->sub[0].anim.desc.scaleEnd = (gModeFrames * 3 - 0x366 + randInt(0x38)) / 2;
            m->sub[0].r = sIntroSmokeRgb[0] + randInt(0x28);
            m->sub[0].g = sIntroSmokeRgb[1];
            m->sub[0].b = sIntroSmokeRgb[2] + randInt(0x28);
            bulletLink(m);
        }
    }
    if (gModeFrames == 0x280) {
        pclRing(&gCamColSphs[1].unk00, 5, 1.0f);
    }
    if (gModeFrames == 0x284) {
        pclRing(&gCamColSphs[1].unk00, 3, 1.0f);
    }
    if (gModeFrames == 0x1BD) {
        screenFadeSet(0xFF, 0x80, 0, 0xC8, 0);
        for (i = 0; i < 12; i++) {
            m = bulletNew(4);
            m->act.pos.x = -25.0f;
            m->act.pos.y = -40.0f;
            m->act.pos.z = 0.0f;
            m->act.vel.x = randInt(10) - 5;
            m->act.vel.y = randInt(4) + 7;
            m->act.vel.z = randInt(10) - 5;
            bulletSetup(m, 0, 0);
            m->sub[0].anim.desc.scaleStart = (randInt(0x100) + 0xD4) / 3;
            m->sub[0].anim.desc.scaleEnd = (randInt(0x38) + 0x100) / 3;
            m->sub[1].anim.desc.scaleStart = (randInt(0x100) + 0xD4) / 3;
            m->sub[1].anim.desc.scaleEnd = (randInt(0x38) + 0x100) / 3;
            bulletLink(m);
        }
    }
    if (gModeFrames > sIntroDimStart && gModeFrames <= sIntroDimEnd) {
        if (gModeFrames == sIntroDimEnd) {
            gLights.a.l.col[0] = gLights.a.l.colc[0] = gAmbientR = 0x6E;
            gLights.a.l.col[1] = gLights.a.l.colc[1] = gAmbientG = 0x6E;
            gLights.a.l.col[2] = gLights.a.l.colc[2] = gAmbientB = 0x96;
            i = 0;
            for (n = gLights.list.sentinel.next; n != &gLights.list.sentinel; n = n->next) {
                n->cur.x = n->tgt.x = 160.0f;
                n->cur.y = n->tgt.y = 160.0f;
                n->cur.z = n->tgt.z = i * 60 + 160;
                i++;
            }
        } else {
            gLights.a.l.col[0] = gLights.a.l.colc[0] = gAmbientR = gLights.a.l.col[0] * sIntroDimFactor;
            gLights.a.l.col[1] = gLights.a.l.colc[1] = gAmbientG = gLights.a.l.col[1] * sIntroDimFactor;
            gLights.a.l.col[2] = gLights.a.l.colc[2] = gAmbientB = gLights.a.l.col[2] * sIntroDimFactor;
            for (n = gLights.list.sentinel.next; n != &gLights.list.sentinel; n = n->next) {
                n->cur.x = n->tgt.x = n->cur.x * sIntroDimFactor;
                n->cur.y = n->tgt.y = n->cur.y * sIntroDimFactor;
                n->cur.z = n->tgt.z = n->cur.z * sIntroDimFactor;
            }
        }
    }
    if (nmeAnimPassed(831.0f, a) != 0 || nmeAnimPassed(841.0f, a) != 0 || nmeAnimPassed(851.0f, a) != 0) {
        sIntroFireballs[sIntroFireballCount] = bulletNew(0);
        sIntroFireballs[sIntroFireballCount]->effect = -1;
        sIntroFireballs[sIntroFireballCount]->unk163 = -1;
        sIntroFireballs[sIntroFireballCount]->act.pos = gCamColSphs[0].unk00;
        VSUB(&sIntroFireballs[sIntroFireballCount]->act.vel, &gCamColSphs[0].unk00, &gCamColSphs[1].unk00);
        VADD(&sIntroFireballs[sIntroFireballCount]->act.pos, &sIntroFireballs[sIntroFireballCount]->act.pos, &sIntroFireballs[sIntroFireballCount]->act.vel);
        bulletFlash(&sIntroFireballs[sIntroFireballCount]->act.pos);
        bulletSetup(sIntroFireballs[sIntroFireballCount], 0, 0);
        sIntroFireballs[sIntroFireballCount]->sub[0].r = D_801F19C0[0].r;
        sIntroFireballs[sIntroFireballCount]->sub[0].g = D_801F19C0[0].g;
        sIntroFireballs[sIntroFireballCount]->sub[0].b = D_801F19C0[0].b;
        bulletLink(sIntroFireballs[sIntroFireballCount]);
        sIntroFireballCount++;
    }
    for (i = 3; i < 10; i++) {
        if (gModeFrames & 1) {
            sp30.x = gCamColSphs[i].unk00.x + randInt(19) - 9.0f;
            sp30.y = gCamColSphs[i].unk00.y + randInt(19) - 9.0f;
            sp30.z = gCamColSphs[i].unk00.z + randInt(19) - 9.0f;
            pcl = pclSpawn(10, &sp30, &D_801ED3C4, 0, 0);
            if (pcl != NULL) {
                if (a->anim->frame > 373.0f && a->anim->frame < 424.0f) {
                    pcl->act.vel.y = 8.0f;
                }
            }
        }
    }
}

/* Paints one RGB triple into all four bytes-of-4 slots of a quad. The two
 * induction variables in the ROM -- one at the base and one at base+2, which
 * serves p[2] at 0 and p[1] at -1 -- are loop.c combining the p+1 giv into
 * the p+2 one, not two source pointers. */
void fadeSetRgb(u8 r, u8 g, u8 b) {
    u8 *p;
    s32 i;

    p = (u8 *)gFadePlane.model->root->mesh->colours2;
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
static void hiScoreInsert(s32 score) {
    s32 i;
    s32 rank = 7;

    for (i = 0; i < 6; i++) {
        if (score >= gHiScores[i].score) {
            rank = i;
            break;
        }
    }

    if (rank < 7) {
        for (i = 5; i > rank; i--) {
            gHiScores[i] = gHiScores[i - 1];
        }
        gHiScores[rank].score = score;
        sprintf(gHiScores[rank].name, gInitials);
        saveStoreScores();
        saveStoreChecksums();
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
        sndSetVolume((s).handle, (s).vol * gSfxVolumeNow / 0x8000);       \
    }

/* The last loop reuses `i` rather than declaring a third counter. That is the
 * ROM's own allocation: with a separate `k` it lands in the previous loop's
 * register, reorg then steals the sentinel `addu` from the fall-through and
 * emits a plain `beq` where the ROM has `beql` with the counter init in the
 * annulled slot -- 165/235. Reusing `i` puts it back and closes the
 * function. */
void sfxApplyVolume(void) {
    BuzzerNode *o;
    VentNode *n;
    Bullet *m;
    Plat *plat;
    s32 i;
    s32 j;

    for (o = gBuzzerList.sentinel.prev; o != &gBuzzerList.sentinel; o = o->prev) {
        RESCALE_SFX(o->sfx);
    }
    for (plat = gPlatList.sentinel.unk00; plat != &gPlatList.sentinel; plat = plat->unk00) {
        RESCALE_SFX(plat->sfx);
        if (plat->spin != NULL) {
            RESCALE_SFX(plat->spin->sfx);
        }
        if (plat->orbit != NULL) {
            RESCALE_SFX(plat->orbit->sfx);
        }
        if (plat->crumb != NULL) {
            RESCALE_SFX(plat->crumb->sfx);
        }
    }
    for (i = 0; i < gNmeCount; i++) {
        for (j = 0; j < 2; j++) {
            RESCALE_SFX(gNmes[i].sfx[j]);
        }
    }
    for (n = gVentList.sentinel.prev; n != &gVentList.sentinel; n = n->prev) {
        RESCALE_SFX(n->sfx);
    }
    for (m = gBullets.sentinel.prev; m != &gBullets.sentinel; m = m->prev) {
        RESCALE_SFX(m->sfx);
    }
    for (i = 0; i < 2; i++) {
        RESCALE_SFX(gPlayer.sfx[i]);
        RESCALE_SFX(gBallState.sfx[i]);
    }
}

/* Records 1 through 6 only -- the giv starts at 0x18, one record in. */
s32 levelIsStage(s32 v) {
    s32 i;

    for (i = 1; i < 7; i++) {
        if (v >= sWorlds[i].levels[0] && v <= sWorlds[i].levels[2]) {
            return 1;
        }
    }
    return 0;
}

/* Both the `level == 10` test and the gLevels[level].unk2C load are loop-invariant and
 * both stay inside the loop in the ROM. The load is not hoisted because a
 * conditional exit precedes it, so loop.c cannot prove it executes on every
 * iteration; only the invariant 0x38 index arithmetic (spelled
 * ((level << 3) - level) << 3) is moved above the loop. */
s32 levelDoneAnySlot(s32 level) {
    s32 i;

    for (i = 0; i < 6; i++) {
        if (level == LEVEL_ATLANTIS_1) {
            return 1;
        }
        if ((gSaveSlots[i].unk04 >> gLevels[level].progressIndex) & 1) {
            return 1;
        }
    }
    return 0;
}

