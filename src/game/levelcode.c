/*
 * vram 0x8012C5E0-0x801326F0 (0x6110 bytes, 13 functions), -O2.
 *
 * The per-level frame code: levelCodeUpdate is called once a frame, runs the
 * current level's own function (its switch covers levels 0xD..0x2D; six of
 * them are in this file: the three boss fights carnivalBossUpdate, fearBossUpdate
 * and prehistBossUpdate, the flying level spaceBoss2Update, the fly-through
 * flythru2Update with its start setFlythr2, and the small ones) and then
 * the level clock. All thirteen functions are C; the only pragma left is
 * the "$Revision:" pair. notes/code_8012C5E0_NOTES.md has what the object
 * taught.
 *
 * Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
 * had no translation unit at all. Method and oracles: notes/MAIN_CARVE.md.
 *
 * rodata run 12: 0x801019D0-0x80101F63, owned (glover.yaml,
 * `[0x29D0, .rodata, levelcode.c]`). The "$Revision:" pair at its head is
 * the D_801019D0 pragma below; behind it each function's literals follow in
 * function order: cc1's strings and levelCodeUpdate's jump table, then the
 * floats and doubles the period assembler pooled, first use first, with no
 * alignment. Nothing outside 0x8012C5E0-0x801326F0 references into the run,
 * and no function in this object references outside it. The thirteen bytes
 * from 0x80101F63 to the next object's pair are debris, not this object's:
 * a bin subsegment of their own in glover.yaml.
 *
 * LOWER boundary 0x8012C5E0 -- FILL, the 0x00000177 word described as lzss.c's upper seam.
 * Corroborated by optimisation level: -O0 below, -O2 here.
 *
 * UPPER boundary 0x801326F0 -- FILL. jr $ra at 0x801326DC, delay slot 0x801326E0, then three words at
 * 0x801326E4 -- 0x00000000 0x00000000 0x00000600. The last is not an
 * instruction, so this is FILL and not a two-word PAD.
 */
#include "common.h"
#include "types.h"
#include "PR/os_cont.h"
#include "actor.h"
#include "anim.h"
#include "ball.h"
#include "bullet.h"
#include "cameo.h"
#include "camera.h"
#include "cheat.h"
#include "collide.h"
#include "draw.h"
#include "game.h"
#include "input.h"
#include "jalloc.h"
#include "levplat.h"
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
#include "records.h"
#include "savegame.h"
#include "screen.h"
#include "sound.h"
#include "texbank.h"
#include "text.h"
#include "water.h"
#include "worldobj.h"

/* THIS OBJECT'S .bss, vram 0x801FA6A0..0x801FA93C (notes/code_8012C5E0_DATA.md).
 * It stands ABOVE include/levelcode.h on purpose: the block is one list in the order
 * the file FIRST DECLARES its variables, and three of them are `static`,
 * which a header cannot declare ahead of the definition (include/levelcode.h's
 * second way out of its .bss rule). The header still declares every one of
 * the twenty globals.
 *
 * The three statics are what the ROM shows by alignment (the Makefile's
 * COMM_IN_ORDER has the rule and notes/BSS_ALIGNMENT.md the measurements):
 * a global of eight bytes or more lands on 8, a static on the largest power
 * of two dividing its size, and sFearBoltTo, sSpaceEyeOffset and sSpaceLookAt are
 * 12-byte Vec3fs at 4 mod 8 directly behind other 12-byte objects. All
 * three are used by this file alone. The others are global by default; the
 * ROM does not say which of them, if any, were static too, except that
 * gSpaceShield, gClock and gBossWeapon are used by other files. */
static s16 sClockFrames;
static Plat *sFearPlate;
static Vec3f sFearBoltFrom;
static Vec3f sFearBoltTo;
static Vec3f sSpaceLook;
static Vec3f sSpaceEyeOffset;
static Vec3f sSpaceEye;
static Vec3f sSpaceLookAt;
static f32 sSpaceAngles[3];
static s32 sSpaceFireTimer;
static Spr sSpaceSight;
static u8 sSpaceSightTarget;
static s32 sSpacePanelIn;
static s32 sCheatShowIndex;
static s32 sCheatShowAlpha;
static f32 sCheatShowSlide;
static s32 sCheatShowOff;
s32 gSpaceShield;
s16 gClock;
static Actor sBossProp;
Actor gBossWeapon;
Spr *gFearHands[2];
static Vec3f sBossCamFollow;

#include "levelcode.h"

/* The types below are this file's views of objects other files own; a member
 * is named when a function here touches it. */

/* An object's path (Plat+0x38), as src/game/platform.c has it: a countdown,
 * the direction of travel, the stop being made for and the one last
 * reached. */

/* A moving object, the node of the list at 0x802904D4 (src/game/platform.c's
 * Plat, 0x180 bytes there; it carries an actor at +0x80). */


/* A body of water (src/game/water.c's Water): the height of its surface
 * is at +0x30. */

/* What D_80299244 points to: this file reads the float at +4 and stores
 * the one at +0x10. */
typedef struct Unk80299244 {
    /* 0x00 */ u8  pad00[4];
    /* 0x04 */ f32 unk04;
    /* 0x08 */ u8  pad08[8];
    /* 0x10 */ f32 unk10;
} Unk80299244;
extern Unk80299244 *D_80299244;


/* An actor's model: the chain to the vertex colours of its first mesh
 * (src/game/game.c's GfxA/GfxB/GfxC). */

extern Pad gPads[];

/* THIS OBJECT'S DATA, defined here in the ROM's order; every value is the
 * ROM's. notes/code_8012C5E0_DATA.md has the extents and the evidence.
 *
 * .data, vram 0x801E76D0..0x801E774C (ROM 0xE86D0..0xE874C), between two
 * runs of linker debris ("p@locale" below, "ng@G" above). gClockDelay and
 * gTimeUpTimer are declared in include/levelcode.h (game.c reads
 * them). */
static f32 sClockPulse = 0.0f;
s16 gClockDelay = 4;
static s16 sClockStartSfx = 177;
static s16 sClockTickSfx = 180;
static s16 sTimeUpFrames = 60;
s16 gTimeUpTimer = 0;
static Quat sPiratesSpinAxis = { { 102.0f, -46.0f, 55.0f }, -0.057119865f };
static u8 sCarnivalBlastTimer = 0;
static u8 sCarnivalLaunchTimer = 0;
static u8 sCarnivalWeightFollow = 0;
static u8 sCarnivalFinalSpin = 0;
/* UNKNOWN: a word holding 1 that nothing in the ROM references. It is here
 * because the next address depends on it; s32 is the smallest declaration
 * that keeps sFearPlateTimer in place, not a recovered type. */
static s32 D_801E76F4 = 1;
static s16 sFearPlateTimer = 0;
static u8 sFearPlayerZap = 0;
static u8 sFearBallZap = 0;
static u8 D_801E76FC = 0;
static u8 sFearDeathTimer = 0;
static s32 sFearChargeSfx = 0;
static s32 sFearThunderDone = 0;
static u8 sFearBoltTimer = 0;
/* UNKNOWN: 0x20 bytes nothing references, word-aligned behind the byte above
 * (an array's alignment). Read as halfwords they are five (x, 122, z)
 * triples and a zero -- (-315, 122, -56), (-189, 122, -179), (0, 122, -222),
 * (0, 0, 0), (317, 122, -54) -- which is why s16 is the guess; the ROM does
 * not show the element type or the grouping. */
static s16 D_801E770C[16] = {
    -315, 122, -56, -189, 122, -179, 0, 122, -222, 0, 0, 0, 317, 122, -54, 0,
};
static f32 sSpaceEyeLag = 0.9f;
static f32 sSpaceLookLag = 0.8f;
static f32 sSpacePitchDiv = 2000.0f;
static f32 sSpaceYawDiv = 2000.0f;
static s32 sSpaceFireDelay = 15;
static f32 sSpacePitchStart = 6.25f;
static u8 sSpaceSightAlpha = 0xF0;
static f32 sSpacePanelRate = 7.0f;



extern WidgetDesc D_801F0320;


/* One level's entry in the table at 0x801E6910 (src/game/game.c's
 * Level): its name, an index into gBestTimes and its time limit. */
extern Level gLevels[];

extern LevelBest gBestTimes[];

extern u8 D_801F92F8[];
extern char *D_801EAEF4[];
extern char *D_801EAB9C[];




/* The 26 records at 0x801F21BC, 0x2C bytes each: a line of text and the
 * eight bytes flythru2Update copies to gCheatCode beside it. */
typedef struct Unk801F21BC {
    /* 0x00 */ u8 name[0x20];
    /* 0x20 */ u8 code[0xC];
} Unk801F21BC; /* 0x2C */
extern Unk801F21BC gCheats[];
extern u8 gCheatCode[];

extern OSContPad gContPads[];


#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif




f32 sqrtf(f32 x);
s32 crcString(char *name);
void ballDestroy(void);
void pclRingScaled(Vec3f *pos, s32 arg1, f32 arg2, f32 arg3);
MdlNode *mdlFindNode(MdlNode *arg0, s32 arg1);
void actorUpdate(Actor *a);
void pclBurst(Vec3f *pos, s32 arg1, s32 arg2);
s32 sprintf(char *s, const char *fmt, ...);
void presentUpdate(void);
void flythruUpdate(void);
static void piratesBossUpdate(void);
static void carnivalBossUpdate(void);
static void fearBossUpdate(void);
static void prehistBossUpdate(void);
static void piratesBonusUpdate(void);
static void wayroomUpdate(void);
static void spaceBoss2Update(void);
static void flythru2Update(void);
void screenObjAdd(void *o, char *name, s32 x, s32 y, s32 depth, s32 arg5);
void powerUpEnd(s32 arg0);
void func_801B760C(Vec3f *v);
f32 atan2Table(f32 y, f32 x);
void cheatCodeDraw(void);
void *textPrint(s16 x, s16 y, u8 r, u8 g, u8 b, u8 a, f32 sx, f32 sy, u8 state, void *text, u8 centered);
void creditsPageDraw(void);
void creditsPageInit(void);
f32 findFloor(Vec3f *pos, struct ObjPlane **arg1, void **arg2, struct ActCol *col);
Water *waterFind(s32 id);
static void platGoToStop(Plat *o, s32 stop);
static void platIdGoToStop(s16 id, s16 stop);

/* The head of this object's .rodata run (rcsid run 12, ROM 0x29D0..0x2F70): the unreferenced "$Revision:"
 * pair every source file in this ROM emits, written as the two `#ident`
 * lines it came from. cc1 puts them at the head of .rdata, unlabelled and
 * unaligned: 0x24 bytes, the ROM's (src/game/input.c has the measurement,
 * notes/STITCH_FREE.md the recipe). They have to stay ahead of everything in
 * this file that emits rodata. Until this was done the pair was a GLOBAL_ASM
 * pragma for D_801019D0. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* The per-level frame: unless the level is over (gWorldFrozen), the level's own
 * frame function; then the level's clock. The clock starts gClockDelay seconds
 * in (a "second" is sClockFrames frames, 20 or 17 by osTvType), counts
 * gClock down from the level table's limit with a tick sound, pulses the
 * digits for ten frames after each tick (sClockPulse), and at zero ends the
 * level: gWorldFrozen is set, "time up" grows in over ten frames and
 * levelExitRequest is called when gTimeUpTimer has run down. A limit of -1 is no
 * clock, except that with save flag unk11 == 2 the level gets one anyway
 * (4 at frame 0, then the best time on record).
 *
 * What the ROM decided:
 *  - `case 0xD: break;` exists: the table's first entry is level 0xD
 *    (addiu -0xD, sltiu 0x21) and it leads to the default. Without it the
 *    table starts at 0xE. Where it stood among the cases is not shown.
 *  - sClockFrames is set by if/else, not ?:. The ROM reloads the level and
 *    gClock behind it (0x8012C7F0, 0x8012C840): two stores in two arms
 *    end cse's block where a conditional expression does not (the ?: also
 *    comes out with the arms the other way round).
 *  - `sTimeUpFrames + 1 - gTimeUpTimer`: fold makes `a - (b - 1)` of it, which is
 *    what the ROM computes (addiu -1 on DC, then subu), and makes
 *    `(a + 1) - b` of `a - (b - 1)` written out.
 *  - the second "%d:%02d" passes s16 values (sll/sra 16 on quotient and
 *    remainder, 0x8012CF74, 0x8012CF8C); the first passes ints.
 *  - levelExitRequest is called in both arms: with ?: in the argument the
 *    zero for $a1 is scheduled ahead of the test and fills the slot at
 *    0x8012D1D8, which the ROM leaves empty.
 *  - sp30 is eight bytes or fewer: the frame has 16 bytes of locals, and 8
 *    of them are a slot the compiler makes for itself. char[4], [6], [7]
 *    and [8] are byte-identical; [9] grows the frame by 8. CHOICE of 8.
 *  - the scalars at 0x801E76D0..DC, 0x801FA6A0 and 0x801FA754 are reached
 *    by absolute address at every reference, also where one is read and
 *    written back in a block (0x8012CEF4, 0x8012D1B4, 0x8012CB28).
 *
 * textPrint's alpha takes a float: the conversion is the unsigned kind
 * (the compare against 2^31 at 0x8012CC28, 0x8012CD84, 0x8012CE60). */
void levelCodeUpdate(void) {
    char sp30[8];

    if (gWorldFrozen == 0) {
        switch (gGameState[0].level) {
        case 0xD:
            break;
        case 0x27:
            func_8011C36C();
            break;
        case 0x12:
            carnivalBossUpdate();
            break;
        case 0x17:
            piratesBossUpdate();
            break;
        case 0x21:
            fearBossUpdate();
            break;
        case 0x1C:
            prehistBossUpdate();
            break;
        case 0x28:
            spaceBoss2Update();
            break;
        case 0xE:
            atBonus();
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
            piratesBonusUpdate();
            break;
        case 0x2A:
            wayroomUpdate();
            break;
        case 0x2B:
            presentUpdate();
            break;
        case 0x2C:
            flythruUpdate();
            break;
        case 0x2D:
            flythru2Update();
            break;
        }
    }
    textSetFont(0);
    if (gGameState[0].level == 0x13) {
        sprintf(sp30, "%d/%d", D_801F7D88, D_801F7D84);
        textPrint(0xA0, 0xD2, 0xFF, 0xFF, 0xFF, 0xFF, 0.8f, 0.8f, 1, sp30, 1);
    }
    if (gModeFrames == 0) {
        gTimeUpTimer = 0;
        gClock = gLevels[gGameState[0].level].timeLimit;
        if (D_80000300 == 0) {
            sClockFrames = 17;
        } else {
            sClockFrames = 20;
        }
        if (gClock == -1 && gSaveSlots[gSaveSlotIndex].unk11 == 2 && gGameState[0].world != 0 && gGameState[0].level < 0x2E && gGameState[0].level != 0x2A && gDemoMode == 0) {
            gClock = gClockDelay = 4;
        } else if (gClock != -1) {
            gClockDelay = 0;
        }
    }
    if (gModeFrames == gClockDelay * sClockFrames) {
        gClock = gLevels[gGameState[0].level].timeLimit;
        if (gClock == -1 && gSaveSlots[gSaveSlotIndex].unk11 == 2 && gGameState[0].world != 0 && gGameState[0].level < 0x2E && gGameState[0].level != 0x2A && gDemoMode == 0) {
            gClock = gBestTimes[gLevels[gGameState[0].level].progressIndex].score;
        }
        if (gClock == -1) {
            return;
        }
        screenObjAdd(&D_801F92F8, "clock.bmp", 0xA0, 0x1E, 2, 1);
    }
    if (gClock == -1) {
        return;
    }
    if (gGameState[0].exitFlags & 1) {
        return;
    }
    if (gWorldFrozen == 0 && gModeFrames % sClockFrames == 0 && gModeFrames != 0 && gExitWalkTimer == 0 && gWarpTimer == 0 && gClock > 0) {
        if (gClockDelay != 0 && gClockDelay * sClockFrames >= gModeFrames) {
            sfxPlay(sClockStartSfx, 0xC8, 0x80, 0x80);
        } else if (gModeFrames % (sClockFrames * 2) != 0) {
            sfxPlay(sClockTickSfx, 0x8C, 0x80, 0x82);
        } else {
            sfxPlay(sClockTickSfx, 0x8C, 0x80, 0x6E);
        }
        gClock--;
        sClockPulse = 10.0f;
        if (gClock == 0 && gModeFrames >= gClockDelay * sClockFrames) {
            gWorldFrozen = 1;
            gTimeUpTimer = sTimeUpFrames;
        }
    }
    if (sClockPulse != 0.0f) {
        if (gModeFrames >= gClockDelay * sClockFrames - 1) {
            if (gClockDelay != 0 && gClockDelay * sClockFrames + 15 >= gModeFrames) {
                textPrint(0xA0, 0x6E, 0xFF, 0xFF, 0xFF, 255.0f - (11.0f - sClockPulse) * 25.0f, ((10.0f - sClockPulse) / 10.0f + 1.0f) * 2.0f, ((10.0f - sClockPulse) / 10.0f + 1.0f) * 2.0f, 1, D_801EAEF4[gGameState[0].language], 1);
            }
            sprintf(sp30, "%d:%02d", (gClock + 1) / 60, (gClock + 1) % 60);
            textPrint(0xA0, 50.0f - (10.0f - sClockPulse) * 4.0f, 0xFF, 0xFF, 0xFF, 255.0f - (11.0f - sClockPulse) * 25.0f, (10.0f - sClockPulse) / 10.0f + 0.8, (10.0f - sClockPulse) / 10.0f + 0.8, 1, sp30, 1);
        } else {
            sprintf(sp30, "%d", gClock);
            textPrint(0xA0, 0x6E, 0xFF, 0xFF, 0xFF, 255.0f - (11.0f - sClockPulse) * 25.0f, ((10.0f - sClockPulse) / 10.0f + 1.0f) * 2.0f, ((10.0f - sClockPulse) / 10.0f + 1.0f) * 2.0f, 1, sp30, 1);
        }
        sClockPulse -= 1.0f;
    }
    if (gModeFrames >= gClockDelay * sClockFrames) {
        sprintf(sp30, "%d:%02d", (s16)(gClock / 60), (s16)(gClock % 60));
        textPrint(0xA0, 0x32, 0xFF, 0xFF, 0xFF, 0xFF, 0.8f, 0.8f, 1, sp30, 1);
    } else {
        playerLockInput(2);
        if (gClock == 1) {
            sprintf(sp30, D_801EAEF4[gGameState[0].language]);
        } else {
            sprintf(sp30, "%d", gClock - 1);
        }
        textPrint(0xA0, 0x6E, 0xFF, 0xFF, 0xFF, 0xFF, 2.0f, 2.0f, 1, sp30, 1);
    }
    if (gClock == 0 && gModeFrames >= gClockDelay * sClockFrames) {
        if (gMusicSong != gGameState[0].world * 4 + 0x1E) {
            musicPlay(gGameState[0].world * 4 + 0x1E);
        }
        textPrint(0xA0, 0x78, 0xFF, 0xFF, 0xFF, 0xFF, MIN((f32)(sTimeUpFrames + 1 - gTimeUpTimer) / 10.0, 1.0), MIN((f32)(sTimeUpFrames + 1 - gTimeUpTimer) / 10.0, 1.0), 1, D_801EAB9C[gGameState[0].language], 1);
    }
    if (gTimeUpTimer != 0) {
        gTimeUpTimer--;
        if (gTimeUpTimer == 0) {
            if (gSaveSlots[gSaveSlotIndex].unk11 == 2) {
                levelExitRequest(0x17, 0, 0);
            } else {
                levelExitRequest(5, 0, 0);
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
static void piratesBossUpdate(void) {
    Plat *o;

    if (VEC_LEN_XZ(&gPlayerActor.pos) > 1100.0f) {
        vecXZNormalize(&gPlayerActor.pos);
        VEC_SCALE_XZ(&gPlayerActor.pos, 1100.0f);
    }
    if (VEC_LEN_XZ(&gBall.pos) > 1100.0f) {
        vecXZNormalize(&gBall.pos);
        VEC_SCALE_XZ(&gBall.pos, 1100.0f);
    }
    if (gNmes[0].actor.unk22 != 1) {
        o = platFind(1);
        if (gNmes[0].ai.unk188++ < 60) {
            vec3Normalize((Vec3f *)&sPiratesSpinAxis);
            o->spin->limit = 3.1415927f;
            o->act.flags |= 0x4000;
            axisAngleToQuat(&o->act.spin, &sPiratesSpinAxis);
        } else {
            o->act.spin.w = 0.0f;
        }
    }
}


/* Set an actor's speed (ActBeh.unk0C, with unk04 at 0.8 of it) and the rate
 * of its animation segment 15 from one of three presets.
 *
 * `__inline`, not static: the ROM has it here out of line and open-coded
 * three times in carnivalBossUpdate (0x8012D520, 0x8012E4B0, 0x8012EC98), each
 * copy with the same six constants pooled again.
 *
 * `speed` and `rate` are read unassigned when `kind` is not 1, 2 or 3, and
 * that is the ROM's: 0x8012D3F0 (kind < 1) and 0x8012D3FC (kind > 3) jump
 * straight to the stores at 0x8012D43C, which write $f0 and $f4 with nothing
 * on those paths having set either (the loads at 0x8012D408..0x8012D438 are
 * all skipped). Built with an assignment: initialisers at the declarations
 * 43 instructions for 41, a `default:` arm 45. */
__inline void carnivalBossSetSpeed(Actor *a, s32 kind) {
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
    a->beh->moveSpeed = speed;
    a->beh->accel = a->beh->moveSpeed * 0.8;
    a->anim->segs[15].speed = rate;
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
 * sCarnivalBlastTimer and F1 are its two fuses, F2 and F3 flags of the last phase.
 *
 * carnivalBossSetSpeed IS AN `__inline`: it is open-coded here three times (frame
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
 *    gCamera.follow is pointed at it, and unk14C is set behind unk15C
 *    (the other way round, 1708/1750).
 *  - `sp28.y = 0.0f` and `sp18.y = 0.0f` stand IN FRONT of the calls that
 *    then fill those vectors (the stores are in the calls' delay slots,
 *    0x8012D7B4, 0x8012DBB0, 0x8012DFCC). They are live: vecXZCopy and
 *    vecXZSub (src/game/maths.c) write x and z only. Without the
 *    first the function is a word short.
 *  - `unk058[1].unk1C = unk058[1].unk18 = 20.0f` is a chain (one load of
 *    the pointer, 0x94 stored first); as two statements the pointer is
 *    loaded twice (1748/1750).
 *  - `unk78.y = unk84.y = atan2Table(...)`, `unkBC.x = .y = .z` and the
 *    velocity's `x = y = z = 0.0f` are chains (stores right to left).
 *  - `gBossWeapon.pos.y += (gModeFrames & 1) * 5` stands ahead of the two
 *    unk90 stores: it is then the first address of the object in its block
 *    and stays in a register (`la $a0` / 0($a0), 0x8012EAB0).
 *  - `MIN(unk54 * 2.0f, 1.0f) * 1000.0f`: fold multiplies both arms, so the
 *    constant arm is the integer 1000 (0x8012EDD4).
 *  - 0x8012DB24 is animAtFrame's test written out
 *    (`unk4C >= 51.0f && unk4C < unk0C + 51.0f`); the same function is
 *    called at 0x8012E3E0 and 0x8012EF30.
 *  - VEC_LEN_XZ / VEC_SCALE_XZ on the ball's position at 0x8012D7E0 are
 *    REQUIRED (direct members: 1748 instructions for 1750). The other
 *    macro sites (VSCALE on sBossCamFollow and on the two locals, VSUB, VADD,
 *    VEC_LEN_XZ on the ball's velocity) are byte-identical with direct
 *    members: CHOICE.
 *
 * randInt is called once, with an integer constant. */
static void carnivalBossUpdate(void) {
    s16 hit = 0;
    Nme *o = gNmes;
    NmeAi *ai = &o->ai;
    Actor *a = &o->actor;
    Plat *p;
    Bullet *c;
    Vec3f sp18;
    Vec3f sp28;

    if (gModeFrames == 0) {
        carnivalBossSetSpeed(a, gNmes[0].actor.stats->health);
        sCarnivalLaunchTimer = 0;
        sCarnivalBlastTimer = 0;
        sCarnivalWeightFollow = 0;
        sCarnivalFinalSpin = 0;
        sBossProp.flags |= 4;
        actorLoadModel(&sBossProp, "klospie.ndo", 0.0f, 600.0f, 0.0f, 0x11);
        sBossProp.scale.x = 0.05f;
        sBossProp.scale.y = 0.05f;
        sBossProp.scale.z = 0.05f;
        actorLink(&sBossProp);
        actorLoadModel(&gBossWeapon, "spring.ndo", 0.0f, 0.0f, 0.0f, 0x17);
        gBossWeapon.scale.x = 0.05f;
        gBossWeapon.scale.y = 0.05f;
        gBossWeapon.scale.z = 0.05f;
        gBossWeapon.flags |= 4;
        actorLink(&gBossWeapon);
        gBossWeapon.beh->sphereRadius = 20.0f;
        gBossWeapon.beh->damping = 0.9f;
        gBossWeapon.beh->maxSpeed = 28.0f;
        gBossWeapon.beh->moveSpeed = 28.0f;
        gBossWeapon.col->spheres[0].unk18 = 20.0f;
        gBossWeapon.beh->bounce = 0.5f;
        gBossWeapon.damping = 0.9f;
        gBossWeapon.rot.x = 1.5707964f;
        sfxSlotStart(&o->sfx[0], 0x20, 0x64, &D_801ED3C4, 0x64);
    }
    actorUpdate(&gBossWeapon);
    if (nmeAnimPassed(228.0f, &o->actor)) {
        sfxPlayAt(0xDB, &o->actor.pos, 0x64, 0x80);
    }
    if (gBall.col->unk189 == 0 && gBall.col->plats[2] != NULL && gBall.col->plats[2]->id == 10) {
        p = platFindNext(&gPlatList.sentinel, 10);
        sp28.y = 0.0f;
        vecXZCopy(&sp18, &gBall.pos);
        vec3RotateY(&sp18, &sp18, p->spin->turn.y);
        vecXZSub(&sp28, &sp18, &gBall.pos);
        VEC_SCALE_XZ(&sp28, VEC_LEN_XZ(&gBall.pos) / 300.0f);
        velAddPush(&gBall.vel, &sp28);
    }
    if (gCameos.head.next->frame == 0) {
        sBossCamFollow = gPlayerActor.pos;
        VSCALE(&sBossCamFollow, 0.5);
        sBossCamFollow.y += VEC_LEN_XZ(&gPlayerActor.pos) / 6.0f;
        gCamera.follow = &sBossCamFollow;
        gCamera.baseHeight = 100.0f - VEC_LEN_XZ(&gPlayerActor.pos) / 3.0f;
        gCamera.wantDist = VEC_LEN_XZ(&gPlayerActor.pos) * 0.9 + 100.0;
        gCamera.unk14C = 1;
        gCamera.unk150 = atan2Table(gPlayerActor.pos.x, gPlayerActor.pos.z);
        gCamera.unk154 = 1.3f;
    }
    if (o->ai.instr.op == 7 && o->ai.instr.unk1C.i == 0 && a->anim->seg == 0xF) {
        actorAccelForward(a, a->beh->accel, a->beh->moveSpeed);
    }
    if (a->anim->seg == 0) {
        if (a->anim->frame >= 41.0f && a->anim->frame < 51.0f) {
            sBossProp.pos = a->col->spheres[1].unk00;
        } else {
            sBossProp.pos.y = -200.0f;
        }
        if (a->anim->frame >= 51.0f && a->anim->frame < a->anim->speed + 51.0f) {
            c = bulletFire(&o->actor, 0x10, 0);
            c->act.spin.xyz.x = 1.0f;
            c->act.spin.xyz.y = 0.0f;
            c->act.spin.xyz.z = 0.0f;
            c->act.spin.w = 0.3f;
            c->act.beh->spinDamping = 1.0f;
            sp18.y = 0.0f;
            vecXZSub(&sp18, &gPlayerActor.pos, &c->act.pos);
            sp28 = sp18;
            vec3Normalize(&sp18);
            VSCALE(&sp18, VEC_LEN_XZ(&sp28) / 12.0f);
            sp18.y = 8.0f;
            c->act.vel = sp18;
            VSUB(&sp28, &gPlayerActor.pos, &D_8025D678);
            VSCALE(&sp28, 1.5);
            VADD(&c->act.vel, &c->act.vel, &sp28);
            sfxPlayAt(0xA7, &c->act.pos, 0x64, 0x64);
        }
    }
    if (gBall.col->plats[2] != NULL && (func_8015C4C8() == 0 || gPlayerActor.stats->state == 0x10) && VEC_LEN_XZ(&gBall.vel) > 3.0f) {
        if (gBall.col->plats[2]->id == 1 && o->actor.stats->health >= 2) {
            p = platFindNext(&gPlatList.sentinel, 4);
            if (p->path->wait == -0x65) {
                p->path->wait = 1;
                hit = 1;
                platFindNext(&gPlatList.sentinel, 1)->path->wait = 1;
                platFindNext(&gPlatList.sentinel, 2)->path->wait = 1;
            }
        }
        if (gBall.col->plats[2]->id == 2 && o->actor.stats->health >= 2) {
            p = platFindNext(&gPlatList.sentinel, 3);
            if (p->path->wait == -0x65) {
                p->path->wait = 1;
                hit = 1;
                platFindNext(&gPlatList.sentinel, 1)->path->wait = 1;
                platFindNext(&gPlatList.sentinel, 2)->path->wait = 1;
            }
        }
        if (gBall.col->plats[2]->id == 6 && sCarnivalFinalSpin != 0 && o->actor.stats->health == 1) {
            gBossWeapon.orient = D_801ED3D0;
            sCarnivalWeightFollow = 1;
            p = platFindNext(&gPlatList.sentinel, 0x14);
            p->path->wait = 0x32;
            sp18.y = 0.0f;
            vecXZCopy(&sp18, &a->pos);
            vec3Normalize(&sp18);
            vec3RotateY(&sp18, &sp18, 3.1415927f);
            VEC_SCALE_XZ(&sp18, 100.0f);
            vecXZCopy(&p->path->stops[0]->pos, &sp18);
            vecXZCopy(&p->path->stops[1]->pos, &sp18);
            vecXZCopy(&p->path->stops[2]->pos, &sp18);
            hit = 1;
            sfxPlayAt(0x5D, &gBall.pos, 0x96, 0x80);
        }
        if (hit) {
            switch (o->actor.stats->health) {
            case 3:
                gBossWeapon.pos = gBall.col->plats[2]->act.pos;
                VEC_SCALE_XZ(&gBossWeapon.pos, 1.2);
                gBossWeapon.pos.y += 70.0f;
                sCarnivalLaunchTimer = 20;
                break;
            case 2:
                objFind(&gBossWeapon.model, crcString("boxingg.ndo"), 0, 0);
                animReset(&gBossWeapon);
                gBossWeapon.col->unk18B = 2;
                mdlFindNode(gBossWeapon.model->root, crcString("bglvh"))->hit = &gBossWeapon.col->spheres[1].unk00;
                gBossWeapon.col->spheres[1].flags = 0x14;
                gBossWeapon.col->spheres[1].unk1C = gBossWeapon.col->spheres[1].unk18 = 20.0f;
                gBossWeapon.pos = gBall.col->plats[2]->act.pos;
                VSCALE(&gBossWeapon.pos, 1.4);
                gBossWeapon.pos.y += 70.0f;
                animPlay(&gBossWeapon, 0, 0, 0, 0.6f);
                animPlay(&gBossWeapon, 1, 0, 1, 0.6f);
                sfxPlayAt(0xA9, &gBossWeapon.pos, 0x96, 0x80);
                sp18.x = gBossWeapon.pos.x - a->pos.x;
                sp18.z = gBossWeapon.pos.z - a->pos.z;
                gBossWeapon.rot.y = gBossWeapon.targetRot.y = atan2Table(sp18.x, sp18.z);
                gBossWeapon.rot.x = 6.05f;
                gBossWeapon.flags &= ~1;
                gBossWeapon.beh->spinDamping = 0.0f;
                break;
            case 1:
                vecXZCopy(&gBossWeapon.pos, &a->pos);
                gBossWeapon.scale.x = gBossWeapon.scale.y = gBossWeapon.scale.z = 0.0001f;
                gBossWeapon.pos.y = 500.0f;
                gBossWeapon.col->spheres[0].unk18 = 90.0f;
                gBossWeapon.col->unk18B = 1;
                gBossWeapon.beh->sphereRadius = 90.0f;
                gBossWeapon.damping = 1.0f;
                gBossWeapon.beh->damping = 1.0f;
                gBossWeapon.flags |= 1;
                break;
            }
        }
    }
    if (o->actor.stats->health == 2) {
        if (animAtFrame(&gBossWeapon, 10.0f)) {
            sfxPlayAt(0x13, &gBossWeapon.pos, 0xAA, 0x80);
        }
        if (vec3Dist(&gBossWeapon.col->spheres[1].unk00, &a->pos) < 50.0f) {
            animPlay(a, 4, 0, 0, 0.0f);
            pclBurst(&a->pos, 5, 0x13);
            o->ai.pause = -1;
            o->ai.step = 0xD;
            o->ai.stepLeft = 1;
            o->actor.stats->health--;
            o->actor.stats->unk30 = 0x14;
            carnivalBossSetSpeed(a, o->actor.stats->health);
            sfxPlayAt(0x21, &a->pos, 0xA0, 0x80);
            platFindNext(&gPlatList.sentinel, 1)->path->stops[0]->pos.y -= 1000.0f;
            platFindNext(&gPlatList.sentinel, 2)->path->stops[0]->pos.y -= 1000.0f;
        }
    }
    if (o->actor.stats->health == 1) {
        if (sCarnivalFinalSpin != 0) {
            p = platFindNext(&gPlatList.sentinel, 6);
            if (gModeFrames & 8) {
                p->act.pos.y = 151.0f;
            } else {
                p->act.pos.y = 800.0f;
            }
            p = platFindNext(p, 6);
            if (gModeFrames & 8) {
                p->act.pos.y = 800.0f;
            } else {
                p->act.pos.y = 151.0f;
            }
        }
        p = platFindNext(&gPlatList.sentinel, 5);
        if (sCarnivalWeightFollow != 0) {
            vecXZCopy(&gBossWeapon.pos, &a->pos);
            p->act.pos = gBossWeapon.pos;
            p->act.orient = gBossWeapon.orient;
        }
        if (gBossWeapon.pos.y < 70.0f) {
            if (gBossWeapon.vel.y == -15.0) {
                vecXZCopy(&sp18, &a->pos);
                sp18.y = 50.0f;
                pclRingScaled(&sp18, 6, 0.0f, 8.0f);
                pclRingScaled(&sp18, 4, 0.0f, 10.0f);
                quakeStartAt(&sp18, 8, 2000.0f, 800.0f, 1, 2);
                a->pos.y = -200.0f;
                o->actor.stats->health = 0;
                if (a->unk22 != 2) {
                    sfxPlayAt(0x82, &gBossWeapon.pos, 0x8C, 0x80);
                }
                nmeKill(o);
                musicPlay(gGameState[0].world * 4 + 0x20 + randInt(2));
                platFindNext(&gPlatList.sentinel, 10)->spin->damping = 0.97f;
                platFind(5)->flags &= ~4;
            } else {
                platFind(5)->flags |= 4;
            }
            if (gBossWeapon.vel.y < -5.0f) {
                gBossWeapon.pos.y -= gBossWeapon.vel.y;
                gBossWeapon.vel.y = -gBossWeapon.vel.y * 0.3;
            } else {
                gBossWeapon.vel.x = gBossWeapon.vel.y = gBossWeapon.vel.z = 0.0f;
                gBossWeapon.flags &= ~1;
                gBossWeapon.pos.y = 70.0f;
            }
        } else {
            platFind(5)->flags |= 4;
        }
        if (gBossWeapon.beh->sphereRadius == 90.0f && gBossWeapon.vel.y == -15.0) {
            gBossWeapon.pos.y -= 3.0f;
        }
    }
    if (o->actor.stats->health == 3) {
        if (gBossWeapon.col->unk188 != 0) {
            gBossWeapon.beh->spinDamping = 0.0f;
            if (gBossWeapon.col->unk189 == 0) {
                sfxPlayAt(0xBF, &gBossWeapon.pos, 0x64, 0x80);
            }
        } else {
            gBossWeapon.beh->spinDamping = 0.9f;
        }
    }
    if (sCarnivalLaunchTimer != 0) {
        sCarnivalLaunchTimer--;
        if (sCarnivalLaunchTimer == 0) {
            vecXZCopy(&gBossWeapon.vel, &gBossWeapon.pos);
            VEC_SCALE_XZ(&gBossWeapon.vel, 0.8);
            vec3RotateY(&gBossWeapon.vel, &gBossWeapon.vel, 3.1415927f);
            sCarnivalBlastTimer = 0x50;
            gBossWeapon.vel.y = 13.0f;
            gBossWeapon.flags |= 0x19;
            gBossWeapon.rotVel[0] = 0.1f;
            gBossWeapon.rotVel[1] = 0.2f;
            sfxPlayAt(0xA9, &gBossWeapon.pos, 0x96, 0x80);
        }
    }
    if (sCarnivalBlastTimer != 0) {
        sCarnivalBlastTimer--;
        if (sCarnivalBlastTimer < 20) {
            gBossWeapon.pos.y += (gModeFrames & 1) * 5;
            gBossWeapon.rotVel[0] = 0.3f;
            gBossWeapon.rotVel[1] = 0.2f;
        }
        if (sCarnivalBlastTimer < 4) {
            screenFadeSet(0xFA, 0x78, 0x50, 0x104, -30);
        }
        if (sCarnivalBlastTimer == 0) {
            pclSpawn(0xE, &gBossWeapon.pos, &D_801ED3C4, 0, 0);
            pclSpawn(0xF, &gBossWeapon.pos, &D_801ED3C4, 0, 0);
            pclRingScaled(&gBossWeapon.pos, 6, 0.0f, 8.0f);
            pclRingScaled(&gBossWeapon.pos, 6, 8.0f, 2.0f);
            quakeStartAt(&gBossWeapon.pos, 6, 1500.0f, 700.0f, 1, 2);
            gBossWeapon.pos.y = -200.0f;
            if (vecXZDist(&a->pos, &gBossWeapon.pos) < 100.0f) {
                animPlay(a, 4, 0, 0, 0.0f);
                o->ai.pause = -1;
                o->ai.step = 0;
                o->ai.stepLeft = 1;
                gBossWeapon.flags &= ~0x19;
                gBossWeapon.pos.y = 500.0f;
                o->actor.stats->health--;
                o->actor.stats->unk30 = 0x14;
                carnivalBossSetSpeed(a, o->actor.stats->health);
            }
            if (vecXZDist(&gPlayerActor.pos, &gBossWeapon.pos) < 100.0f) {
                playerDamage(0, 1);
            }
            if (vecXZDist(&gBall.pos, &gBossWeapon.pos) < 100.0f) {
                ballDestroy();
            }
            sfxPlayAt(0x22, &a->pos, 0x96, 0x80);
        }
    }
    p = platFindNext(&gPlatList.sentinel, 10);
    o->sfx[0].pitch = p->spin->turn.y * 1000.0f;
    o->sfx[0].level = MIN(p->spin->turn.y * 2.0f, 1.0f) * 1000.0f;
    if (a->anim->seg == 1 && a->anim->frame >= 94.0f && a->anim->frame < 102.0f) {
        p = platFindNext(&gPlatList.sentinel, 10);
        if (o->actor.stats->health == 1) {
            p->spin->turn.y += 0.004;
            sCarnivalFinalSpin = 1;
            p->spin->damping = 1.0f;
        } else {
            p->spin->turn.y += 0.008;
            p->spin->damping = 0.99f;
        }
    }
    if (a->unk22 == 1 && ai->instr.op == 7 && ai->stepTime == 1 && ai->instr.unk1C.i == 5) {
        sfxPlayAt(0x1C, &a->pos, 0x82, 0x80);
    }
    if (a->anim->seg == 0xF && a->unk22 != 2) {
        if (animAtFrame(a, 16.0f)) {
            sfxPlayAt(0x1D, &a->pos, 0x78, 0x80);
        }
        if (animAtFrame(a, 32.0f)) {
            sfxPlayAt(0x1E, &a->pos, 0x78, 0x80);
        }
    }
}

/* The frame of level 0x21: the fight with enemy 0 on a ring of eight
 * electric plates (objects 1..8). Frame 0 finds the two "frankhands.bmp"
 * widgets and sets up the actor at 0x801FA758 ("elecplat.ndo"). The camera
 * looks at a fifth of the player's position. When the player stands on a
 * plate that is down, the plate opposite goes down too and a bolt is drawn
 * between the two (sFearBoltFrom, sFearBoltTo); the enemy is stunned if it is on
 * that line. While its animation 4 runs it charges (the screen flashes, bolts
 * to the nearest plate, sFearPlate); in animation 0 its hands arc and the
 * plate nearest the player is electrified for 0x140 frames (sFearPlateTimer).
 * Being near it eight frames running costs the player or the ball a life
 * (sFearPlayerZap, FB). When object 0x14 reaches stop 1 the enemy dies in a
 * 100-frame sequence (sFearDeathTimer).
 *
 * What the ROM decided:
 *  - the enemy is reached two ways, and they are two variables: `a`, the
 *    actor ($s5, live across the whole function, what animAtFrame and
 *    nmeAnimPassed take), and `o`, the same address as an Nme, used for
 *    the calls that take one and for the sound slot. With one variable the
 *    slot's address comes out as a constant (0x802999B0) where the ROM
 *    forms the record's base in $t1 and adds 0x2C8 (0x8012FA04, 0x8012FB44,
 *    0x801303B0), and the function is 6 instructions short.
 *    Every other access to the enemy's own state is gNmes[0].member
 *    by absolute address, as the ROM has it.
 *  - `p->id > 0` belongs to the outer condition and the two arms test
 *    `< 5` and `< 9`: written as two range tests each arm is one
 *    addiu/sltiu.
 *  - the two arms are written out in full (the ROM has both, merged by
 *    cross-jumping from the platFindNext call on, 0x8012F36C).
 *  - `if (unk178 >= 10) unk0C = 0x7D; else unk0C = 0xCD;` and not ?: (the
 *    ROM stores in the join and reloads through a second register).
 *  - `d` is one float for the two nearest-object searches, the 35.0f and
 *    the 111.0f / 70.0f limit: all are in $f20 with `best` in $f22.
 *  - the first random number (randInt(60)) is kept in `i` ($s0);
 *    in a variable of its own it takes $s2.
 *  - `k` is a u8 (andi 0xFF on the counter at 0x8012F564 and on the random
 *    number at 0x801300D4); the three bolts test it with three separate
 *    `if`s, not else-if (each falls into the next test).
 *  - VEC_SCALE_XZ(&sp28, 0.1) is a CHOICE: byte-identical with direct
 *    members.
 *  - the nop at 0x8012F6BC, between `unk0C * 0.5` (mul.d) and
 *    `gModeFrames % 5` (mult), is the assembler's: tools/fixup_asm.py
 *    rule 7a.
 *
 * randInt is called 21 times, always with an integer constant. */
static void fearBossUpdate(void) {
    Plat *p = gPlayerActor.col->plats[0];
    Actor *a = &gNmes[0].actor;
    Nme *o = gNmes;
    Spr *w;
    s32 i;
    s32 n;
    s32 r;
    u8 k;
    f32 d;
    f32 best;
    Vec3f sp28;
    Vec3f sp38;
    void *sp48;

    if (gModeFrames == 0) {
        sFearDeathTimer = 0;
        n = 0;
        texFind(&sp48, crcString("frankhands.bmp"), 1);
        for (w = gSprs.sentinel.next; w != &gSprs.sentinel; w = w->next) {
            if (w->pic == sp48) {
                gFearHands[n] = w;
                n++;
            }
            if (n == 2) {
                break;
            }
        }
        ambSndAdd(0x3F, 0x32, 0x80);
        sBossProp.flags |= 4;
        actorLoadModel(&sBossProp, "elecplat.ndo", 0.0f, -900.0f, 0.0f, 0x15);
        animPlay(&sBossProp, 0, 1, 0, 1.4f);
        sFearPlateTimer = 0;
        sBossProp.scale.x = 0.13f;
        sBossProp.scale.y = 0.24f;
        sBossProp.scale.z = 0.13f;
        actorLink(&sBossProp);
        nmeStartAttack(o);
        gNmes[0].ai.step = 2;
    }
    if (gCameos.head.next->frame == 0) {
        gCamera.follow = &sBossCamFollow;
        sBossCamFollow.x = gPlayerActor.pos.x / 5.0f;
        sBossCamFollow.y = gPlayerActor.pos.y;
        sBossCamFollow.z = gPlayerActor.pos.z / 5.0f;
    }
    gCamera.baseHeight = 400.0f;
    gCamera.wantDist = 100.0f;
    if (gPlayerActor.pos.y > -100.0f) {
        sBossCamFollow.y += (gPlayerActor.pos.y - -100.0f) * 2.0f;
    }
    gCamera.unk14C = 1;
    gCamera.unk150 = atan2Table(gPlayerActor.pos.x, gPlayerActor.pos.z);
    gCamera.unk154 = 0.7f;
    if (p != NULL && gPlayerActor.col->unk189 == 0 && gPlayerActor.stats->state == 0x13 && gPlayer.stateFrames == 1 && p->path->reached < 4 && p->id > 0) {
        if (p->id < 5) {
            p->path->wait = 1;
            p->path->dir = 1;
            sFearBoltFrom = p->act.pos;
            sFearBoltFrom.y = -365.0f;
            p = platFindNext(&gPlatList.sentinel, p->id + 4);
            p->path->dir = -1;
            p->path->wait = 1;
            sFearBoltTo = p->act.pos;
            sFearBoltTo.y = -365.0f;
            ribbonQueue(&sFearBoltTo, &sFearBoltFrom, 0xCD, 0xCD, 0xFF, 10, 5, 6, 1.0f, 2.0f);
            sfxPlayAt(0x3E, &a->pos, 0x82, 0x80);
            sFearBoltTimer = 5;
        } else if (p->id < 9) {
            p->path->wait = 1;
            p->path->dir = 1;
            sFearBoltFrom = p->act.pos;
            sFearBoltFrom.y = -365.0f;
            p = platFindNext(&gPlatList.sentinel, p->id - 4);
            p->path->dir = -1;
            p->path->wait = 1;
            sFearBoltTo = p->act.pos;
            sFearBoltTo.y = -365.0f;
            ribbonQueue(&sFearBoltTo, &sFearBoltFrom, 0xCD, 0xCD, 0xFF, 10, 5, 6, 1.0f, 2.0f);
            sfxPlayAt(0x3E, &a->pos, 0x82, 0x80);
            sFearBoltTimer = 5;
        }
    }
    if (sFearBoltTimer != 0) {
        sFearBoltTimer--;
        if (a->anim->seg != 4 && a->anim->seg != 0 && a->anim->seg != 3 && a->anim->seg != 9 && a->anim->seg != 12 && a->anim->seg != 10 && a->anim->seg != 11) {
            vecXZSub(&sp28, &sFearBoltFrom, &sFearBoltTo);
            VEC_SCALE_XZ(&sp28, 0.1);
            vecXZCopy(&sp38, &sFearBoltTo);
            for (k = 0; k < 10; k++) {
                if (vecXZDist(&sp38, &a->pos) < a->col->spheres[0].unk18 * 2.0f) {
                    a->vel.x = a->vel.y = a->vel.z = 0.0f;
                    a->targetRot.y = a->rot.y;
                    nmeHit(o);
                    sfxPlayAt(0x42, &a->pos, 0x6E, 0x80);
                }
                vecXZAddTo(&sp38, &sp28);
            }
        }
    }
    if (gNmes[0].ai.attackTime != 0) {
        gNmes[0].ai.returnStep = 4;
    }
    if (a->anim->seg == 4 && gNmes[0].ai.effectTime[0] == 0) {
        if (sFearChargeSfx == 0 && randInt(20) == 0) {
            sFearChargeSfx = sfxPlayAt(0x3E, &a->pos, 0x82, 0x80);
        }
        best = 10000.0f;
        for (p = gPlatList.sentinel.unk00; p != &gPlatList.sentinel; p = p->unk00) {
            if (p->id >= 1 && p->id <= 8) {
                d = vecXZDist(&gPlayerActor.pos, &p->act.pos);
                if (d < best) {
                    best = d;
                    sFearPlate = p;
                }
            }
        }
        gGameState[0].fade = 0;
        gGameState[0].fadeTarget = 0;
        if (gNmes[0].ai.stepTime >= 10) {
            gGameState[0].fade = 0x7D;
        } else {
            gGameState[0].fade = 0xCD;
        }
        gGameState[0].fade = gGameState[0].fade * 0.5;
        if (gModeFrames % 5 == 0) {
            if (sFearThunderDone == 0) {
                sFearThunderDone = 1;
                sfxPlay(0xF8, randInt(20) + 150, 0x80, randInt(26) + 140);
            }
            gGameState[0].fade = 0xCD;
            sp28.x = sp28.z = 0.0f;
            sp28.y = 400.0f;
            if (randInt(10) & 1) {
                fadeSetRgb(0xF5, 0xF5, 0xFF);
            } else {
                fadeSetRgb(0, 0, 0);
            }
            for (i = 0; i < 2; i++) {
                sp38 = a->pos;
                sp38.y += randInt(50);
                ribbonQueue(&sp38, &sp28, 0xCD, 0xCD, 0xFF, 10, 1, 5, 1.0f, 2.0f);
            }
        }
    } else {
        sFearChargeSfx = 0;
        sFearThunderDone = 0;
    }
    if (gNmes[0].ai.instr.op == 9) {
        if (gNmes[0].ai.attackTime != 0) {
            gNmes[0].ai.instr.op = 1;
            gNmes[0].ai.instr.unk04.v = sFearPlate->act.pos;
        }
        if (gNmes[0].ai.instr.op == 9 && gNmes[0].ai.attackTime == 0) {
            gNmes[0].ai.instr.op = 1;
            best = 10000.0f;
            for (p = gPlatList.sentinel.unk00; p != &gPlatList.sentinel; p = p->unk00) {
                if (p->id >= 1 && p->id <= 8) {
                    d = vecXZDist(&gPlayerActor.pos, &p->act.pos);
                    if (d < best) {
                        best = d;
                        sFearPlate = p;
                    }
                }
            }
            gNmes[0].ai.instr.unk04.v = sFearPlate->act.pos;
        }
    }
    if (gNmes[0].ai.instr.op == 1 && gNmes[0].ai.attackTime == 0 && a->col->plats[2] != NULL) {
        nmeSetStep(gNmes, 6, 0);
        nmeExecInstruction(gNmes);
    }
    if (sFearPlateTimer > 0) {
        sFearPlateTimer--;
        if (sFearPlateTimer == 0) {
            for (i = 1; i < 9; i++) {
                sFearPlate = platFindNext(&gPlatList.sentinel, i);
                sFearPlate->flags &= ~0x4000;
                sBossProp.pos.x = 0.0f;
                sBossProp.pos.y = -900.0f;
                sBossProp.pos.z = 0.0f;
            }
            sfxSlotStop(&o->sfx[0]);
        }
    }
    if (gPlayer.unk4D0 != NULL && (gPlayer.unk4D0->flags & 0x4000)) {
        playerDamage(1, 1);
    }
    if (gNmes[0].ai.instr.op == 4 && gNmes[0].ai.stepTime == 1) {
        sfxPlayAt(0x42, &a->pos, 0x78, 0x80);
    }
    if (a->anim->seg == 0 && o->ai.effectTime[0] == 0) {
        ribbonQueue(&gFearHands[0]->pos, &gFearHands[1]->pos, 0x96, 0xB4, 0xFA, 8, 1, 2, 1.0f, 1.0f);
        if ((gModeFrames & 1) && sFearPlateTimer == 0 && vecXZDist(&sFearPlate->act.pos, &gNmes[0].actor.pos) < 150.0f) {
            if (o->sfx[0].handle == 0) {
                sfxSlotStart(&o->sfx[0], 0x3C, 0x64, &sFearPlate->act.pos, 0x80);
            }
            sBossProp.pos = sFearPlate->act.pos;
            sBossProp.orient = sFearPlate->act.orient;
            sFearPlateTimer = 0x140;
            sFearPlate->flags |= 0x4000;
        }
    }
    if (a->anim->seg == 4 || a->anim->seg == 9 || a->anim->seg == 12 || a->anim->seg == 0) {
        i = randInt(60);
        if (i < 3 && (gModeFrames & 3)) {
            if (i == 0) {
                sfxPlayAt(0x3D, &a->pos, 0x3C, 0x80);
            } else if (i == 1) {
                sfxPlayAt(0x3E, &a->pos, 0x3C, 0x80);
            } else if (i == 2) {
                sfxPlayAt(0x37, &a->pos, 0x3C, 0x80);
            }
        }
        a->flags |= 0x100000;
        a->col->spheres[2].unk1C = 35.0f;
        a->col->spheres[3].unk1C = 35.0f;
        if (gBall.col->plats[0] == NULL) {
            d = 35.0f;
            if (vecXZDist(&a->pos, &gPlayerActor.pos) < d) {
                sFearPlayerZap++;
                ribbonQueue(&gFearHands[randInt(10) % 2]->pos, &gPlayerActor.pos, 0xB4, 0xB4, 0xFA, 6, 1, 6, 1.0f, 1.0f);
                if (sFearPlayerZap == 8) {
                    playerDamage(0, 1);
                    sFearPlayerZap = 0;
                }
            } else {
                sFearPlayerZap = 0;
            }
            d = 111.0f;
            if (D_801E76FC != 0) {
                d = 70.0f;
            }
            if (vecXZDist(&a->pos, &gBall.pos) < d) {
                sFearBallZap++;
                ribbonQueue(&gFearHands[randInt(10) % 2]->pos, &gBall.pos, 0xB4, 0xB4, 0xFA, 6, 1, 6, 1.0f, 1.0f);
                if (sFearBallZap == 8) {
                    ballDestroy();
                    sFearBallZap = 0;
                }
            } else {
                sFearBallZap = 0;
            }
        }
    } else {
        a->flags &= ~0x100000;
        a->col->spheres[2].unk1C = 17.0f;
        a->col->spheres[3].unk1C = 17.0f;
    }
    if (a->anim->seg == 1 && nmeAnimPassed(229.0f, a) != 0) {
        quakeStartAt(&a->pos, 0xF, 2000.0f, 1000.0f, 1, 3);
        sfxPlayAt(0x36, &a->pos, 0x78, 0x80);
        if (gPlayerActor.col->unk188 != 0) {
            gPlayerActor.vel.y = 10.0f;
            gPlayerActor.vel.x = randInt(8) - 4;
            gPlayerActor.vel.z = randInt(8) - 4;
        }
        if (gBall.col->unk188 != 0) {
            gBall.vel.y = 10.0f;
            gBall.vel.x = randInt(8) - 4;
            gBall.vel.z = randInt(8) - 4;
        }
    }
    if (platFindNext(&gPlatList.sentinel, 0x14)->path->reached == 1) {
        if (sFearDeathTimer == 0) {
            gNmes[0].ai.pause = 15000;
            animPlay(&gNmes[0].actor, 0xA, 0, 0, 0.0f);
            animPlay(&gNmes[0].actor, 0xB, 1, 1, 0.0f);
            sFearDeathTimer = 100;
            sfxSlotStart(&o->sfx[0], 0x3C, 0xA0, &gPlayerActor.pos, 0x80);
        }
        if (sFearDeathTimer > 30) {
            for (i = 1; i < 9; i++) {
                p = platFindNext(&gPlatList.sentinel, i);
                sp28 = p->act.pos;
                sp28.y += p->halfExt.y;
                k = randInt(12);
                if (k != 0) {
                    r = randInt(35) - 36;
                    if (k == 1) {
                        ribbonQueue(&sp28, &gNmes[0].actor.col->spheres[1].unk00, 0x96, 0x96, r, 5, 1, 6, 1.4f, 2.0f);
                    }
                    if (k == 2) {
                        ribbonQueue(&sp28, &gFearHands[0]->pos, 0x96, 0x96, r, 5, 1, 6, 1.4f, 2.0f);
                    }
                    if (k == 3) {
                        ribbonQueue(&sp28, &gFearHands[1]->pos, 2, 0x96, r, 5, 1, 6, 1.4f, 2.0f);
                    }
                    if (gModeFrames & 1) {
                        screenFadeSet(0x78, 0x78, 0xFF, 0xAA, -30);
                    } else {
                        screenFadeSet(0, 0, 0, 0x78, -30);
                    }
                    if (randInt(100) == 1) {
                        sfxPlayAt(0x3D, &sp28, 0x78, 0x80);
                    }
                }
            }
        }
    }
    if (sFearDeathTimer > 1) {
        sFearDeathTimer--;
        if (sFearDeathTimer == 20) {
            gNmes[0].actor.vel.x = gNmes[0].actor.vel.y = gNmes[0].actor.vel.z = 0.0f;
            gNmes[0].actor.anim->loop = 0;
            animPlay(&gNmes[0].actor, 2, 0, 1, 0.0f);
            gNmes[0].actor.flags &= ~0x19;
            gNmes[0].actor.col->spheres[1].flags |= 4;
            gNmes[0].actor.col->spheres[2].flags |= 8;
            gNmes[0].actor.col->spheres[3].flags |= 8;
            sfxPlayAt(0x43, &gPlayerActor.pos, 0xC8, 0x80);
            platFindNext(&gPlatList.sentinel, 0x1E)->path->wait = 1;
        }
        if (sFearDeathTimer == 10) {
            musicPlay(gGameState[0].world * 4 + 0x20 + randInt(2));
        }
        if (sFearDeathTimer >= 25 && sFearDeathTimer <= 27) {
            screenFadeSet(0, 0, 0, 0xFF, -30);
        }
        if (sFearDeathTimer >= 21 && sFearDeathTimer <= 24) {
            screenFadeSet(0xB4, 0xB4, 0xFF, 0xFF, -30);
        }
        sfxSlotStop(&o->sfx[0]);
    }
    p = platFindNext(&gPlatList.sentinel, 0x15);
    if (p->path->reached == 1 && p->path->wait == 2) {
        platIdGoToStop(1, 0);
        platIdGoToStop(2, 1);
        platIdGoToStop(3, 2);
        platIdGoToStop(4, 3);
        platIdGoToStop(5, 4);
        platIdGoToStop(6, 3);
        platIdGoToStop(7, 2);
        platIdGoToStop(8, 1);
    }
    for (i = 1; i < 9; i++) {
        p = platFindNext(&gPlatList.sentinel, i);
        if (p->act.speed != 0.0f && (gModeFrames & 3) == 0 && randInt(10) < 5) {
            vecXZCopy(&sp28, &p->act.pos);
            sp28.y = -390.0f;
            pclRingScaled(&sp28, 2, 0.0f, 4.0f);
        }
    }
    if (animAtFrame(a, 15.0f)) {
        sfxPlayAt(0x40, &a->pos, 0x64, 0x80);
    }
    if (animAtFrame(a, 34.0f)) {
        sfxPlayAt(0x40, &a->pos, 0x64, 0x80);
    }
    if (animAtFrame(a, 59.0f)) {
        sfxPlayAt(0x40, &a->pos, 0x64, 0x80);
    }
    if (animAtFrame(a, 89.0f)) {
        sfxPlayAt(0x40, &a->pos, 0x64, 0x80);
    }
    if (animAtFrame(a, 106.0f)) {
        sfxPlayAt(0x41, &a->pos, 0x64, 0x80);
    }
}

/* Send the first object with this id (src/game/platform.c's search, started
 * from the list's sentinel) towards a stop of its path. No NULL check: the
 * ROM hands platFindNext's result straight on. */
static void platIdGoToStop(s16 id, s16 stop) {
    platGoToStop(platFindNext(&gPlatList.sentinel, id), stop);
}

/* Make an object's PlatPath head for stop `stop`: start its countdown, and aim one
 * short of the stop from below (direction 1) or one past it from above
 * (direction -1); nothing if it is the stop last reached.
 *
 * `stop` is an s32 compared as (s16): the ROM leaves the incoming $a1 alone
 * (it is what `stop - 1` / `stop + 1` add to) and sign-extends it into a
 * register of its own, $a3 through $v0. Declared s16, the parameter is
 * extended in place and the raw value copied to $a2 first: 24 instructions
 * for the ROM's 23. */
static void platGoToStop(Plat *o, s32 stop) {
    if (o->path->reached != (s16)stop) {
        o->path->wait = 1;
        if (o->path->reached < (s16)stop) {
            o->path->target = stop - 1;
            o->path->dir = 1;
        } else {
            o->path->target = stop + 1;
            o->path->dir = -1;
        }
    }
}

/* On frame 0 give every moving object a shadow record (actorAllocParts with
 * flag 8) and the floor under it; then set the camera's unk160 and the
 * +0x10 of what D_80299244 points to, from the height of water 0x9F. */
static void piratesBonusUpdate(void) {
    Plat *o;
    void *sp10;

    if (gModeFrames == 0) {
        for (o = gPlatList.sentinel.unk00; o != &gPlatList.sentinel; o = o->unk00) {
            actorAllocParts(&o->act, 8);
            o->act.shadow->groundDist = findFloor(&o->act.pos, &o->act.shadow->ground, &sp10, NULL);
        }
    }
    gCamera.baseHeight = 200.0f;
    D_80299244->unk10 = waterFind(0x9F)->level - D_80299244->unk04;
}

/* On frame 0, for each of five bits of the save slot (bit i of unk08, or for
 * i == 3 bit 3 of unk04, each shifted up by five per world), exchange the
 * positions of objects 11 + i and 21 + i.
 *
 * The exchange is written out in both arms: cross-jumping merges them from
 * the second platFind call on (0x80130818), with only the two id
 * computations left apart. */
static void wayroomUpdate(void) {
    s16 i;
    Plat *a;
    Plat *b;
    Vec3f tmp;

    if (gModeFrames == 0) {
        for (i = 0; i < 5; i++) {
            if (i == 3) {
                if ((gSaveSlots[gSaveSlotIndex].unk04 >> ((gGameState[0].world - 1) * 5 + 3)) & 1) {
                    a = platFind(0xE);
                    b = platFind(0x18);
                    tmp = a->act.pos;
                    a->act.pos = b->act.pos;
                    b->act.pos = tmp;
                }
            } else {
                if ((gSaveSlots[gSaveSlotIndex].unk08 >> ((gGameState[0].world - 1) * 5 + i)) & 1) {
                    a = platFind(i + 0xB);
                    b = platFind(i + 0x15);
                    tmp = a->act.pos;
                    a->act.pos = b->act.pos;
                    b->act.pos = tmp;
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
 *   `i = 0;` ahead of bulletNew(4)     733 (the product folds away)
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
 * randInt is called 24 times, always with an integer constant. */
static void prehistBossUpdate(void) {
    Nme *o = &gNmes[0];
    Bullet *c;
    Plat *p;
    s32 i;
    Box box;
    Vec3f sp30;

    if (gCameos.head.next->frame != 0) {
        return;
    }
    gCamera.mode = 1;
    gCamera.glideTo.x = gPlayerActor.pos.x;
    gCamera.glideTo.y = 250.0f;
    gCamera.glideTo.z = 830.0f;
    box.pos.x = -316.0f;
    box.pos.y = -370.0f;
    box.pos.z = -611.0f;
    box.size.x = 690.0f;
    box.size.y = 480.0f;
    box.size.z = 920.0f;
    if (boxContains(&box, &gPlayerActor.pos) && gControlMode != 0) {
        gCamEye.pos.x = -250.0f;
        gCamEye.pos.y = 260.0f;
        gCamEye.pos.z = -309.0f;
    }
    box.pos.x = -320.0f;
    box.pos.y = -250.0f;
    box.pos.z = 200.0f;
    box.size.x = 630.0f;
    box.size.y = 370.0f;
    box.size.z = 300.0f;
    if (boxContains(&box, &gPlayerActor.pos)) {
        if (func_8015C4C8() == 1 || gPlayerActor.stats->state == 0x14) {
            playerSetState(9);
        }
    }
    if (o->actor.stats->unk30 != 0) {
        o->actor.stats->unk30--;
    }
    if (o->actor.stats->health != 0) {
        if (gPlayerActor.pos.z < 55.0f && o->ai.attackTime == 0 && gPlayer.deathTimer == 0 && o->ai.cooldown == 0) {
            nmeStartAttack(o);
            nmeSetStep(o, 0, 0);
        }
        if (o->ai.attackTime != 0 && (gPlayer.deathTimer != 0 || gPlayerStats[21] != 0)) {
            nmeEndAttack(o);
            o->ai.cooldown = 400;
            nmeSetStep(o, o->ai.step, 0);
        }
        if (o->actor.flags & 0x4000000) {
            if (o->actor.anim->seg != 12 && o->actor.anim->seg != 3 && VEC_LEN_XZ(&gBall.vel) > 3.0f && gBall.col->spheres[0].unk18 > 9.0) {
                sfxPlayAt(0x75, &o->actor.pos, 0x64, 0x46);
                o->ai.instr.op = 4;
                animPlay(&o->actor, 0xC, 0, 0, 0.0f);
                animPlay(&o->actor, 3, 0, 1, 0.0f);
                animPlay(&o->actor, 5, 0, 1, 0.0f);
                o->ai.stepLeft = 0x78;
                o->actor.stats->health--;
                o->actor.stats->unk30 = 0x14;
                if (o->actor.stats->health == 0) {
                    sfxPlayAt(0x37, &o->actor.pos, 0x64, 0x80);
                    animPlay(&o->actor, 0xC, 0, 0, 0.0f);
                    animPlay(&o->actor, 2, 0, 1, 0.0f);
                    o->ai.pause = 200;
                }
            }
            sfxPlayAt(0xC6, &gBall.pos, 0x64, 0x80);
            actorThrowPieces(&gBall, D_8029F460, 8, 5.0f);
            powerUpEnd(0xB);
            gBall.pos = gPlayerActor.pos;
            gBall.pos.y += 100.0f;
            gBall.vel.x = gBall.vel.y = gBall.vel.z = 0.0f;
            func_801B760C(&gBall.pos);
        }
        if (gPlayerActor.pos.z > 400.0f && o->actor.anim->seg == 5) {
            VSUB(&sp30, &o->actor.pos, &gPlayerActor.pos);
            o->actor.targetRot.y = atan2Table(sp30.x, sp30.z) + 3.141592654;
            if (o->actor.anim->frame > 83.0f && o->actor.anim->frame < 90.0f && gModeFrames % 5 == 0) {
                c = bulletFire(&o->actor, 0x17, 0);
                c->act.scale.x = 0.5f;
                c->act.scale.y = 0.5f;
                c->act.scale.z = 0.5f;
            }
        }
    } else {
        if (gBall.pos.z > 480.0f && gPlayerActor.pos.z <= 0.0f && gBall.vel.z > -2.0f) {
            gBall.vel.z -= 0.5;
        }
        if (o->actor.stats->health == 0 && o->actor.anim->ended != 0) {
            o->ai.pause = 200;
            o->actor.col->spheres[0].flags |= 3;
            for (i = 0; i < 2; i++) {
                if (randInt(2) != 0) {
                    c = bulletNew(0x11);
                    c->act.pos = (&o->actor.col->spheres[1])[i].unk00;
                    c->act.pos.y += 10.0f;
                    c->act.vel.x = randInt(4) - 2;
                    c->act.vel.z = randInt(4) - 2;
                    c->act.vel.y = 6.0f;
                    bulletSetup(c, 0, 0);
                    bulletLink(c);
                    c->sub[0].scaleX = c->sub[0].scaleY = randInt(0x38) + 0x9C;
                }
            }
        }
    }
    if ((o->actor.stats->health == 2 && (gModeFrames & 1)) || o->actor.stats->health == 1) {
        for (i = 0; i < 2; i++) {
            if (i == 1 && o->actor.stats->health == 2) {
                continue;
            }
            c = bulletNew(0x11);
            c->act.pos = o->actor.col->spheres[3].unk00;
            c->act.pos.y += 10.0f;
            c->act.pos.x += i * 10;
            c->act.vel.x = randInt(4) - 2;
            c->act.vel.z = randInt(4) - 2;
            c->act.vel.y = 6.0f;
            bulletSetup(c, 0, 0);
            bulletLink(c);
            c->sub[0].scaleX = c->sub[0].scaleY = randInt(0x38) + 0x9C;
        }
    }
    if (o->actor.stats->health == 0 && o->actor.anim->ended == 0) {
        if (o->sfx[0].handle == 0 && o->actor.anim->frame < 207.0f) {
            sfxSlotStart(&o->sfx[0], 0x24, 0x46, &D_801ED3C4, 0x46);
        }
        c = bulletNew(4);
        c->act.pos = o->actor.col->spheres[3].unk00;
        c->act.pos.y += 10.0f;
        c->act.pos.x += i * 10;
        c->act.vel.x = randInt(8) - 2;
        c->act.vel.z = randInt(8) - 2;
        c->act.vel.y = randInt(6) + 4;
        bulletSetup(c, 0, 0);
        bulletLink(c);
        c->sub[0].scaleX = c->sub[0].scaleY = randInt(0x38) + 0x100;
        c->sub[0].anim.desc.scaleStart = randInt(0x38) + 0x100;
        c->sub[0].anim.desc.scaleEnd = randInt(0x38) + 0x100;
        if (animAtFrame(&o->actor, 207.0f) != 0) {
            sfxSlotStop(&o->sfx[0]);
            sfxPlayAt(0x6A, &o->actor.pos, 0x82, 0x80);
            musicPlay(gGameState[0].world * 4 + 0x20 + randInt(2));
            screenFadeSet(0xC8, 0x32, 0x32, 0xC8, -0x1E);
            p = platFindNext(&gPlatList.sentinel, 0x14);
            p->path->stops[0]->pos.x = 0.0f;
            p->act.pos.x = 0.0f;
            p->path->wait = 5;
            for (i = 0; i < 20; i++) {
                c = bulletNew(4);
                c->act.pos = o->actor.col->spheres[3].unk00;
                c->act.vel.x = randInt(0x28) - 0x14;
                c->act.vel.y = randInt(0x28) - 0x14;
                c->act.vel.z = randInt(0x28) - 0x14;
                bulletSetup(c, 0, 0);
                bulletLink(c);
                c->sub[0].anim.desc.scaleStart = randInt(0x100) + 0xD4;
                c->sub[0].anim.desc.scaleEnd = randInt(0x38) + 0x100;
                c->sub[1].anim.desc.scaleStart = randInt(0x100) + 0xD4;
                c->sub[1].anim.desc.scaleEnd = randInt(0x38) + 0x100;
            }
        }
    }
}

/* The frame of level 0x28, where the player flies. Frame 0 sets up the eye's
 * offset, the three angles and the panel behind the craft (foreground actor
 * 1, "panelback.ndo", which then slides in to z = 300). Every frame the
 * player is put where object *gPlayer.unk508 is and objects 4 and 5 take
 * the rotation of objects 1 and 2. From frame 11 on (and while the game
 * state's unk12 is clear): a HUD widget fades towards sSpaceSightTarget, the stick
 * turns the craft within limits, the eye follows 40 ahead and sSpaceEyeOffset
 * behind, button 2 opens the throttle (foreground actor 0's unk26 eases
 * towards 100 and its seven vertex colours pulse) and button 0 fires
 * (bulletFire with 0x19, at most every sSpaceFireDelay frames).
 *
 * What the ROM decided:
 *  - the body is the THEN arm: `if (unk12 == 0 && gModeFrames > 10) { ... }
 *    else { gPlayerStats[21] = 3; }` puts the store last, at 0x801320A4.
 *  - frame 0: sSpaceEyeOffset.y and .z are stored directly ahead of the three
 *    angles and behind the two counters and the flag (four orders of the
 *    six statements with that property are byte-identical; with the vector
 *    first, 787/817). The angles' 0.0f is read back from sSpaceEyeOffset.x
 *    (lwc1 at 0x8013149C): cse's doing, the source has the literal.
 *  - the angles are an f32[3] (eulerToQuat's second parameter): [0]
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
static void spaceBoss2Update(void) {
    s32 i;
    s8 *col;

    if (gModeFrames == 0) {
        sSpacePanelIn = 0;
        sSpaceFireTimer = 0;
        gCamEye.flags &= ~0x10;
        sSpaceEyeOffset.x = 0.0f;
        sSpaceEyeOffset.y = 150.0f;
        sSpaceEyeOffset.z = -50.0f;
        sSpaceAngles[0] = sSpaceAngles[1] = sSpaceAngles[2] = 0.0f;
        sSpaceAngles[0] = sSpacePitchStart;
        sSpaceAngles[1] = 6.2831855f;
        memZero((u8 *)&sSpaceSight, 0x38);
        sSpaceSightTarget = 0;
        for (i = 1; i < 6; i++) {
            if (i != 3) {
                platFind(i)->act.flags |= 0x4000;
            }
        }
        fgObjCreate("panelback.ndo", 0.0f, 0.0f, 300.0f, 0.0f, 3.1415927f, 0.0f, 1.0f, 1.0f, 1.0f, 0);
    }
    if (gModeFrames == 300) {
        gPlayerActor.alpha = 0;
    }
    if (gFgObjs[1] != NULL && sSpacePanelIn == 0) {
        gFgObjs[1]->pos.z = MIN((gPlayerActor.pos.z - gCamEye.pos.z) * sSpacePanelRate, 300.0f);
        if (gFgObjs[1]->pos.z >= 299.0f) {
            sSpacePanelIn = 1;
        }
    }
    gPlayerActor.anim->speed = 0.0f;
    gPlayerActor.anim->frame = 0.0f;
    for (i = 0; i < D_801EC860; i++) {
        eulerToQuat(&gFgObjs[i]->orient, &gFgObjs[i]->rot.x);
    }
    gPlayerActor.vel.x = gPlayerActor.vel.y = gPlayerActor.vel.z = 0.0f;
    gPlayerActor.pos = gPlayer.unk508->act.pos;
    platFind(4)->act.orient = platFind(1)->act.orient;
    platFind(5)->act.orient = platFind(2)->act.orient;
    if (gGameState[0].cameoActive == 0 && gModeFrames > 10) {
        if (sSpaceSight.next == NULL) {
            sprAnimStart(&sSpaceSight, &D_801F0320, 0);
            sSpaceSight.r = 0xFF;
            sSpaceSight.g = 0xFF;
            sSpaceSight.b = 0xFF;
            sSpaceSight.a = 0;
            sSpaceSight.offsetX = -sSpaceSight.pic->width / 2;
            sSpaceSightTarget = sSpaceSightAlpha;
            sSpaceSight.offsetY = -sSpaceSight.pic->height / 2;
            sprLink(&sSpaceSight, NULL);
        }
        sSpaceSight.a = sSpaceSight.a + MIN(MAX(-20.0, ((f32)sSpaceSightTarget - (f32)sSpaceSight.a) / 4.0), 20.0);
        if (sSpaceFireTimer != 0) {
            sSpaceFireTimer--;
        }
        gPlayerActor.stats->state = 0x29;
        if (gWorldFrozen == 0) {
            sSpaceAngles[1] -= gPads[gPadPort].stickX / sSpaceYawDiv;
            sSpaceAngles[1] = MIN(MAX(4.712388981, sSpaceAngles[1]), 7.853981635);
            sSpaceAngles[0] += gPads[gPadPort].stickY / sSpacePitchDiv;
            sSpaceAngles[0] = MIN(MAX(5.89048622625, sSpaceAngles[0]), 7.0685834715);
            eulerToQuat(&gPlayerActor.orient, sSpaceAngles);
        }
        sSpaceLook.x = sSpaceLook.y = 0.0f;
        sSpaceLook.z = 40.0f;
        vec3RotateQuat(&sSpaceLook, &sSpaceLook, &gPlayerActor.orient);
        vec3RotateQuat(&sSpaceEye, &sSpaceEyeOffset, &gPlayerActor.orient);
        VADD(&sSpaceEye, &sSpaceEye, &gPlayerActor.pos);
        vec3Combine(&gCamEye.pos, &gCamEye.pos, sSpaceEyeLag, &sSpaceEye, 1.0f - sSpaceEyeLag);
        VADD(&sSpaceLook, &sSpaceLook, &gCamEye.pos);
        sSpaceSight.pos = sSpaceLook;
        if (gQuake.timer < 3) {
            vec3Combine(&sSpaceLook, gCamera.follow, sSpaceLookLag, &sSpaceLook, 1.0f - sSpaceLookLag);
            sSpaceLookAt = sSpaceLook;
            camFixedShot(gCamEye.pos.x, gCamEye.pos.y, gCamEye.pos.z, &sSpaceLookAt, &D_801ED3C4, 10, 0);
            camFaceLookAt();
        }
        if (gPads[gPadPort].down[2] != 0) {
            gSpaceShield = 1;
            sSpaceSightTarget = 0;
        } else {
            gSpaceShield = 0;
            sSpaceSightTarget = sSpaceSightAlpha;
        }
        if (gFgObjs[0] != NULL) {
            if (gSpaceShield != 0) {
                gFgObjs[0]->alpha = gFgObjs[0]->alpha + MIN(MAX(-20, (100 - gFgObjs[0]->alpha) / 4), 20);
                col = (s8 *)gFgObjs[0]->model->root->mesh->colours2;
                col[0] = sineWave(5.0f, gModeFrames, 0) * 63.0f + 192.0f;
                col[1] = 0;
                col[2] = 0;
                col += 4;
                col[0] = sineWave(5.0f, gModeFrames, 0) * 63.0f + 192.0f;
                col[1] = 0;
                col[2] = 192.0f - sineWave(6.0f, gModeFrames, 0) * 63.0f;
                col += 4;
                col[0] = sineWave(5.0f, gModeFrames, 60) * 63.0f + 192.0f;
                col[1] = 192.0f - sineWave(6.0f, gModeFrames, 80) * 63.0f;
                col[2] = 0;
                col += 4;
                col[0] = 0;
                col[1] = sineWave(5.0f, gModeFrames, 20) * 63.0f + 192.0f;
                col[2] = 0;
                col += 4;
                col[0] = 0;
                col[1] = 0;
                col[2] = sineWave(5.0f, gModeFrames, 40) * 63.0f + 192.0f;
                col += 4;
                col[0] = sineWave(5.0f, gModeFrames, 60) * 63.0f + 192.0f;
                col[1] = sineWave(5.0f, gModeFrames, 80) * 63.0f + 192.0f;
                col[2] = 0;
                col += 4;
                col[0] = 0;
                col[1] = sineWave(5.0f, gModeFrames, 80) * 63.0f + 192.0f;
                col[2] = 192.0f - sineWave(6.0f, gModeFrames, 60) * 63.0f;
            } else {
                gFgObjs[0]->alpha = gFgObjs[0]->alpha * 5 / 6;
            }
        }
        if (gSpaceShield == 0 && D_801F19B8 < 8 && sSpaceFireTimer == 0 && gPads[gPadPort].pressed[0] != 0) {
            sSpaceFireTimer = sSpaceFireDelay;
            bulletFire(&gPlayerActor, 0x19, 0);
        }
    } else {
        gPlayerStats[21] = 3;
    }
}

/* The frame of the fly-through setFlythr2 starts. In its first ten frames
 * it looks at bit 4 + 5 * i of the save slot's unk08 for six worlds
 * (sCheatShowOff is left saying whether the LAST of them is clear: it is zeroed
 * on every pass of the loop). If that leaves sCheatShowOff zero, from frame 1300
 * on it shows the 26 records at 0x801F21BC one after another, a new one every
 * 100 frames: the record's eight bytes copied to gCheatCode and drawn as a
 * line sliding in from the right, its text sliding in from the left, both
 * fading over the last 20 frames. Then enemy 0 is held between 20 and 40
 * above its floor, and a button (or a text record that opens with a space)
 * ends the fly-through.
 *
 * What the ROM decided:
 *  - `t` is a variable: the remainder is computed once (0x80132198) and its
 *    register read again behind the join at 0x80132240. Written out twice it
 *    is computed twice (358 instructions for 344).
 *  - `mask` is a variable, as in outroSummary's copy of this loop in
 *    src/game/game.c. Written into the test, `x & (1 << n)` is turned by
 *    fold into `(x >> n) & 1` (the srav/andi wayroomUpdate has, 342/344);
 *    the ROM has `sllv` / `and`. The member stays s32 as every file has it:
 *    no reference in the ROM shifts it unsigned. (A (u32) cast on either
 *    operand also stops fold and is byte-identical; the variable is the
 *    sibling's spelling and needs no claim about signedness.)
 *  - the slide is `x + MIN(MAX(-50.0f, -x / 4.0f), 50.0f)`: the tests come
 *    out in the ROM's order (below -50, below 50, below -50 again) only with
 *    the constant first in the MAX.
 *  - sCheatShowIndex/44/48/4C are scalars: each is reached by absolute address
 *    at every reference, with two or more in a block. The alpha is the low
 *    byte of the s32 sCheatShowAlpha (lbu D_801FA747). */
static void flythru2Update(void) {
    s32 i;
    s32 t;
    s32 mask;

    if (gModeFrames < 10) {
        sCheatShowIndex = 0;
        for (i = 0; i < 6; i++) {
            sCheatShowOff = 0;
            mask = 1 << (i * 5 + 4);
            if ((gSaveSlots[gSaveSlotIndex].unk08 & mask) == 0) {
                sCheatShowOff = 1;
            }
        }
    }
    if (sCheatShowOff == 0) {
        t = gModeFrames % 100;
        if (t == 0 && gModeFrames > 1300) {
            sCheatShowAlpha = 0xFF;
            sCheatShowSlide = 320.0f;
            sCheatShowIndex = (sCheatShowIndex + 1) % 26;
        }
        if (t > 80) {
            sCheatShowAlpha -= 15;
            if (sCheatShowAlpha < 0) {
                sCheatShowAlpha = 0;
            }
        }
        if (gModeFrames >= 1300) {
            sCheatShowSlide = sCheatShowSlide + MIN(MAX(-50.0f, -sCheatShowSlide / 4.0f), 50.0f);
            if (sCheatShowSlide < 1.0f) {
                sCheatShowSlide = 1.0f;
            }
            for (i = 0; i < 8; i++) {
                gCheatCode[i] = gCheats[sCheatShowIndex].code[i];
            }
            cheatCodeDraw();
            memFill(gCheatCode, 0xFF, 8);
            textSetFont(1);
            textPrint(sCheatShowSlide + 160.0f, 0x6E, 0xFF, 0xFF, 0xFF, sCheatShowAlpha, 1.0f, 1.0f, 1, gCheatCodeGlyphs, 1);
            textSetFont(0);
            textPrint(160.0f - sCheatShowSlide, 0x87, 0xFF, 0xFF, 0xFF, sCheatShowAlpha, 1.0f, 1.0f, 1, gCheats[sCheatShowIndex].name, 1);
        }
    }
    if (gNmes[0].actor.shadow->groundDist < 20.0f && gNmes[0].actor.shadow->groundDist != -1.0f) {
        gNmes[0].actor.vel.y += 0.75;
    }
    if (gNmes[0].actor.shadow->groundDist > 40.0f) {
        gNmes[0].actor.vel.y -= 0.2;
    }
    if (*D_801EAF00[D_801F6CB0].name == ' ' || (gPad0Present != 0 && !(gGameState[0].exitFlags & 1) && gGameState[0].starFade == 0 && gGameState[0].fade == 0 && (padABStartPressed(gPadPort) != 0 || (gContPads[gPadPort].button & 0x8000) || (gContPads[gPadPort].button & 0x4000)))) {
        D_801EE8E4.x /= 2.0f;
        D_801EE8E4.z /= 2.0f;
        levelExitRequest(0xF, 1, 1);
    }
    if (gModeFrames > 20) {
        creditsPageDraw();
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
void setFlythr2(void) {
    stopDrawing("setflythr2");
    textSetFont(0);
    gGameState[0].exitFlags = 0;
    D_80201004 = 0;
    gModeFrames = 0;
    initLevelSystems();
    D_801EE8E4.x *= 2.0f;
    D_801EE8E4.z *= 2.0f;
    stNewLevel(0x2D);
    creditsPageInit();
    screenFadeIn();
    gPauseBlocked = 1;
}

