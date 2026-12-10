/*
 * cheat.c -- the cheat codes.
 *
 * The pause menu passes the four C buttons to cheatEnterUpdate, which collects
 * an eight-digit code, plays a note per digit and looks the code up in gCheats
 * (cheatMatch). cheatThrow applies a cheat: a switch flips its bit in
 * gCheatsOn, a one-shot acts once; then the cheat's name goes up, and
 * cheatNameScroll scrolls it away while the entered code fades upward.
 * cheatCodeDraw draws the entered code as C-button arrows.
 *
 * Records: Cheat gCheats[CHEAT_COUNT] (name, code, oneShot), CheatNote
 * gCheatNotes[4]. Entry points: cheatEnterUpdate, cheatThrow,
 * cheatNameScroll, cheatCodeDraw.
 *
 * How it was carved and matched: notes/matching/cheat.md.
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
#include "levplat.h"
#include "light.h"
#include "lzss.h"
#include "main.h"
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
#include "screen.h"
#include "shadow.h"
#include "sound.h"
#include "texbank.h"
#include "text.h"
#include "wind.h"
#include "string.h"

/* One record of the cheat table gCheats (0x801F21BC, 44 bytes each). */
typedef struct Cheat {
    /* 0x00 */ char name[0x20];    /* its name, shown as "<name> ON!" / "<name> OFF!" */
    /* 0x20 */ u8   code[8];       /* the button sequence cheatMatch compares
                                     * gCheatCode against */
    /* 0x28 */ s32  oneShot;          /* 0: a switch, kept as bit n of gCheatsOn. 1: a
                                     * message only, shown as it stands */
} Cheat; /* 0x2C */

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

/* This object's .data, in the ROM's order (the order of the definitions is
 * the layout). sCheatNoteHandle is the playing note's sound handle and
 * sCheatNoteFrames (.bss, below) the frames until it is stopped. */
static s32 sCheatNoteHandle = 0;
/* How fast the scrolled code fades: alpha 0x1FE - frames * this
 * (cheatNameScroll). */
static s32 sCheatFadeRate = 12;
/* The code entered so far, one button (cheatButtonDigit's 0..3) per byte, 0xFF
 * where none has been entered yet; gCheatCodeLen is how many. pauseMenuUpdate
 * (src/game/game.c) puts it back to all 0xFF the same way. */
u8 gCheatCode[8] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
u8 gCheatEnemyBall = 0;
u8 gCheatCodeLen = 0;
/* gCheatText is the entry cheatNameScroll scrolls, and gCheatTextTick the frames
 * it has been scrolling. */
TextEntry *gCheatText = NULL;
s32 gCheatTextTick = 1;
/* The note each button of a code plays, indexed by cheatButtonDigit's 0..3. */
CheatNote gCheatNotes[4] = {
    { 0x49, 0x80 }, { 0x6F, 0x80 }, { 0x6E, 0x80 }, { 0x6D, 0x80 },
};
/* The codes. src/game/nmetype.c reaches record 0's code as a symbol of its
 * own, D_801F21DC, which linker_scripts/hardcoded_syms.txt gives as an offset
 * from this array. */
Cheat gCheats[CHEAT_COUNT] = {
    { "LOCATE GARIBS", { 2, 1, 3, 0, 2, 1, 2, 2 }, 0 },
    { "CALL BALL", { 1, 2, 2, 1, 3, 2, 0, 1 }, 0 },
    { "CHECKPOINTS", { 0, 0, 3, 2, 1, 1, 0, 2 }, 0 },
    { "INFINITE LIVES", { 1, 1, 1, 1, 1, 3, 0, 3 }, 0 },
    { "POWERBALL", { 1, 0, 1, 0, 1, 0, 2, 1 }, 0 },
    { "CONTROL BALL", { 2, 3, 2, 3, 1, 0, 3, 3 }, 0 },
    { "INFINITE ENERGY", { 3, 3, 0, 3, 3, 3, 1, 2 }, 0 },
    { "ENEMY BALL", { 2, 0, 1, 3, 2, 2, 0, 0 }, 0 },
    { "LOW GRAVITY", { 2, 2, 1, 2, 3, 1, 1, 1 }, 0 },
    { "BIG BALL", { 0, 0, 1, 0, 0, 2, 3, 0 }, 0 },
    { "FISH EYE", { 2, 3, 2, 3, 2, 3, 2, 3 }, 0 },
    { "CAMERA ROTATE R", { 2, 3, 1, 1, 0, 3, 0, 3 }, 1 },
    { "CAMERA ROTATE L", { 3, 0, 3, 0, 1, 1, 3, 2 }, 1 },
    { "MAD GARIBS", { 0, 3, 0, 1, 2, 0, 2, 1 }, 0 },
    { "DEATH SPELL", { 1, 2, 2, 2, 2, 1, 3, 1 }, 0 },
    { "FROG SPELL", { 0, 2, 0, 0, 2, 0, 1, 2 }, 0 },
    { "HERCULES", { 0, 0, 0, 2, 2, 0, 3, 2 }, 0 },
    { "SPEEDUP", { 2, 2, 3, 1, 3, 2, 0, 0 }, 0 },
    { "BOOMERANG BALL", { 3, 1, 1, 1, 1, 2, 2, 0 }, 0 },
    { "VANISH BALL", { 0, 0, 2, 2, 1, 1, 0, 1 }, 0 },
    { "FROGGY", { 1, 3, 0, 3, 1, 2, 2, 1 }, 0 },
    { "SECRET CHEAT", { 0, 1, 3, 3, 0, 2, 3, 3 }, 0 },
    { "ALL CHEATS OFF!", { 0, 0, 0, 0, 0, 0, 0, 0 }, 1 },
    { "LEVEL SELECT", { 1, 1, 1, 2, 2, 3, 2, 3 }, 0 },
    { "OPEN PORTALS", { 1, 3, 3, 0, 2, 0, 1, 3 }, 0 },
    { "OPEN LEVELS", { 0, 0, 2, 1, 1, 1, 3, 0 }, 0 },
};
/* UNKNOWN: four bytes nothing references, kept for the address behind them. */
static u8 D_801F2634[4] = { 0x00, 0x0A, 0x00, 0x8E };
/* The frames the scrolled name holds before it leaves (cheatNameScroll). */
static s32 sCheatTextHold = 20;

/* This object's .bss, in first-declaration order (the .bss rule): the
 * entered code as glyphs (0xAA..0xAD, the C-button arrows) and its
 * terminator, the note's countdown, and the copy cheatNameScroll draws.
 * The array sizes are minima (notes/matching/cheat.md). */
u8  gCheatCodeGlyphs[9];
static s32 sCheatNoteFrames;
static u8  sCheatCodeShown[9];

/* What cheatThrow reaches of the things its switches act on. */

/* The ball kinds, 0x50 bytes each (src/game/ball.c's `Rank`, one word
 * further in): the actor flags a ball of that kind carries and its radius. */
typedef struct BallKind {
    /* 0x00 */ u32 flags;           /* into the ball's actor flags */
    /* 0x04 */ f32 radius;          /* its collision sphere's radius */
    /* 0x08 */ u8  pad08[0x48];
} BallKind; /* 0x50 */

extern BallKind gActBehFlags[];
/* gCheatsOn, the switches that are on (bit n for record n), is u32 for
 * this file's sake; include/debug.h has the evidence. */

/* The head of this object's .rodata run (notes/STITCH_FREE.md). */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

void sndStop(s32 arg0, s32 arg1);
static s32 cheatButtonDigit(void);
static s8 cheatMatch(void);
void cheatThrow(u8 id, u8 show);
static s32 cheatAllowed(s32 id);
s32  crcString(u8 *name);
void modelAllocSprites(void *arg0);
void modelUnlinkSprites(void *arg0, s32 arg1);
void powerUpStart(s16 arg0, s32 arg1);
void powerUpEnd(s32 arg0);
void gloverAddEffectTime(s16 arg0);
int  sprintf(char *dst, const char *fmt, ...);
TextEntry *textPrint(s16 x, s16 y, u8 r, u8 g, u8 b, u8 a, f32 sx, f32 sy, u8 state, void *text, u8 centered);
void textQueueRemove(TextEntry *entry);

/* The pause menu's per-tick call: on a C button, adds its digit to the code
 * and plays its note; throws the cheat once the code matches one. Returns 1
 * when a cheat was thrown. After eight digits, or button 2, the code starts
 * over. */
s32 cheatEnterUpdate(void) {
    s8 id;

    if (sCheatNoteFrames != 0) {
        if (--sCheatNoteFrames == 0) {
            sndStop(sCheatNoteHandle, 0);
        }
    }
    if (gPads[gPadPort].pressed[10] || gPads[gPadPort].pressed[11] ||
        gPads[gPadPort].pressed[12] || gPads[gPadPort].pressed[13]) {
        gCheatCode[gCheatCodeLen++] = cheatButtonDigit();
        sCheatNoteHandle = sfxPlay(gCheatNotes[gCheatCode[gCheatCodeLen - 1]].sfx, 100, 0x80,
                                   gCheatNotes[gCheatCode[gCheatCodeLen - 1]].pan);
        sCheatNoteFrames = 12;
        id = cheatMatch();
        if (id != -1) {
            cheatThrow(id, 1);
            return 1;
        }
    }
    if (gCheatCodeLen == 8 || gPads[gPadPort].pressed[2]) {
        gCheatCodeLen = 0;
        memFill(gCheatCode, 0xFF, 8);
    }
    return 0;
}

/* Which of the four C buttons went down, as the digit 0..3 a code holds.
 * The fourth test is dead as compiled; the ROM needs it (owner ruling
 * 2026-12-01, notes/matching/cheat.md). */
static s32 cheatButtonDigit(void) {
    if (gPads[gPadPort].pressed[10]) {
        return 2;
    }
    if (gPads[gPadPort].pressed[11]) {
        return 3;
    }
    if (gPads[gPadPort].pressed[12]) {
        return 1;
    }
    if (gPads[gPadPort].pressed[13]) {
        return 0;
    }
    return 0;
}

/* The cheat whose code is the one entered, or -1. */
static s8 cheatMatch(void) {
    s32 id;
    s32 j;
    u8 same;

    for (id = 0; id < CHEAT_COUNT; id++) {
        same = 0;
        for (j = 0; j < 8; j++) {
            if (gCheatCode[j] == gCheats[id].code[j]) {
                same++;
            }
        }
        if (same == 8) {
            return id;
        }
    }
    return -1;
}

/* Throws cheat `id`, and with `show` says so on screen.
 * A record with oneShot == 0 is a switch: its bit in gCheatsOn is flipped and
 * `on` says which way. Then what the cheat does; DEATH SPELL to FROGGY are
 * not switches but grants (a power-up for 1000 frames, or taken away if it
 * is running) and set `on` themselves. ALL CHEATS OFF! throws every switch
 * that is on back off and puts the camera's up vector back. (`on` is a u8:
 * notes/matching/cheat.md.) */
void cheatThrow(u8 id, u8 show) {
    char buf[64];
    GaribGp *group;
    Garib *garib;
    s32 i;
    u8 on = 0;

    if (!cheatAllowed(id)) {
        return;
    }
    if (gCheats[id].oneShot == 0) {
        if (gCheatsOn & CHEAT_BIT(id)) {
            gCheatsOn &= ~CHEAT_BIT(id);
        } else {
            gCheatsOn |= CHEAT_BIT(id);
            on = 1;
        }
    }
    gCheatTextTick = 0;
    switch (id) {
    case CHEAT_POWERBALL:
        if (on) {
            powerUpStart(8, -1);
        } else {
            powerUpEnd(8);
        }
        break;
    case CHEAT_CONTROL_BALL:
        if (on) {
            D_801EFCFC = 0;
            gBall.flags = gActBehFlags[gBallState.kind].flags;
            gBall.pos = gPlayerActor.pos;
        } else {
            func_8011BD60();
        }
        break;
    case CHEAT_ENEMY_BALL:
        if (on) {
            switch (gGameState[0].world) {
            case WORLD_ATLANTIS:
                gCheatEnemyBall = 0xA;
                break;
            case WORLD_CARNIVAL:
                gCheatEnemyBall = 0x1C;
                break;
            case WORLD_PREHIST:
                gCheatEnemyBall = 7;
                break;
            case WORLD_FEAR:
                gCheatEnemyBall = 0x2B;
                break;
            case WORLD_SPACE:
                gCheatEnemyBall = 0x19;
                break;
            case WORLD_HUB:
            case WORLD_PIRATES:
                gCheatEnemyBall = 8;
                break;
            }
            powerUpEnd(0xC);
            powerUpEnd(0xB);
            objFind(&gBall.model, crcString(gNmeModelNames[gCheatEnemyBall]), gNmeModelNames[gCheatEnemyBall], 1);
            modelAllocSprites(gBall.model->root);
            gBall.scale.x = gBall.scale.y = gBall.scale.z =
                gBall.col->spheres[0].unk18 * D_801EFDE8[gCheatEnemyBall].x / gActBehFlags[gCheatEnemyBall].radius;
            gBall.col->spheres[0].unk1C = gActBehFlags[gCheatEnemyBall].radius;
            for (i = 0; i < 4; i++) {
                gBallHitMarks[i].alpha = 0;
            }
        } else {
            modelUnlinkSprites(gBall.model->root, 1);
            objFind(&gBall.model, crcString("gball.ndo"), "gball.ndo", 1);
            gBall.scale.x = gBall.scale.y = gBall.scale.z = gBall.col->spheres[0].unk18 * 0.05 / 9.0;
            gBall.col->spheres[0].unk1C = gActBehFlags[gBallState.kind].radius;
            for (i = 0; i < 4; i++) {
                gBallHitMarks[i].alpha = 100;
            }
        }
        break;
    case CHEAT_LOW_GRAVITY:
        if (on) {
            gGravity /= 2.0f;
        } else {
            gGravity *= 2.0f;
        }
        break;
    case CHEAT_BIG_BALL:
        if (!(gCheatsOn & CHEAT_BIT(CHEAT_ENEMY_BALL))) {
            if (on) {
                gBall.col->spheres[0].unk1C = 20.0f;
            } else {
                gBall.col->spheres[0].unk1C = gActBehFlags[gBallState.kind].radius;
            }
        }
        break;
    case CHEAT_FISH_EYE:
        if (on) {
            gViewFovTarget = 0x78;
        } else {
            gViewFovTarget = 0x2D;
        }
        break;
    case CHEAT_CAMERA_ROTATE_R:
        vec3RotateAxis(&gViewUpRest, &gViewUpRest, -0.7853982f, 2);
        break;
    case CHEAT_CAMERA_ROTATE_L:
        vec3RotateAxis(&gViewUpRest, &gViewUpRest, 0.7853982f, 2);
        break;
    case CHEAT_MAD_GARIBS:
        for (group = gGaribGpList.sentinel.next; group != &gGaribGpList.sentinel; group = group->next) {
            for (garib = group->list.sentinel.next; garib != &group->list.sentinel; garib = garib->next) {
                if (garib->kind == 0) {
                    if (on) {
                        sprAnimStart(&garib->spr, &gGaribSprites[3], 0);
                    } else {
                        sprAnimStart(&garib->spr, &gGaribSprites[0], 0);
                    }
                }
            }
        }
        break;
    case CHEAT_DEATH_SPELL:
        if (gPlayerStats[6] != 0) {
            on = 0;
            powerUpEnd(1);
        } else {
            on = 1;
            powerUpStart(1, 1000);
        }
        break;
    case CHEAT_FROG_SPELL:
        if (gPlayerStats[7] != 0) {
            on = 0;
            powerUpEnd(2);
        } else {
            on = 1;
            powerUpStart(2, 1000);
        }
        break;
    case CHEAT_HERCULES:
        if (gPlayerStats[9] != 0) {
            on = 0;
            powerUpEnd(4);
        } else {
            on = 1;
            powerUpStart(4, 1000);
        }
        break;
    case CHEAT_SPEEDUP:
        if (gPlayerStats[10] != 0) {
            on = 0;
            gPlayerStats[10] = 1;
        } else {
            on = 1;
            powerUpStart(5, 1000);
        }
        break;
    case CHEAT_BOOMERANG_BALL:
        if (gPlayerStats[18] != 0) {
            on = 0;
            powerUpEnd(0xD);
        } else {
            on = 1;
            powerUpStart(0xD, 1000);
        }
        break;
    case CHEAT_VANISH_BALL:
        if (gPlayerStats[19] != 0) {
            on = 0;
            powerUpEnd(0xE);
        } else {
            on = 1;
            powerUpStart(0xE, 1000);
        }
        break;
    case CHEAT_FROGGY:
        if (gPlayer.unk540[2] >= 0x33) {
            on = 0;
            gPlayer.unk540[2] = 0x32;
        } else {
            on = 1;
            gloverAddEffectTime(2);
            gPlayer.unk540[2] = 1000;
        }
        break;
    case CHEAT_ALL_CHEATS_OFF:
        for (i = 0; i < CHEAT_COUNT; i++) {
            if ((gCheatsOn & CHEAT_BIT(i)) && gCheats[i].oneShot == 0) {
                cheatThrow(i, 0);
            }
        }
        gViewUpRest.x = 0.0f;
        gViewUpRest.z = 0.0f;
        gViewUpRest.y = 1.0f;
        break;
    }
    screenFadeSet(0xFF, 0xFF, 0xFF, 0xFF, -0x1E);
    if (show) {
        if (gCheatText != NULL) {
            textQueueRemove(gCheatText);
        }
        textSetFont(0);
        if (gCheats[id].oneShot == 1) {
            gCheatText = textPrint(0x140, 0x78, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 0, gCheats[id].name, 0);
        } else {
            if (on) {
                sprintf(buf, "%s ON!", gCheats[id].name);
            } else {
                sprintf(buf, "%s OFF!", gCheats[id].name);
            }
            gCheatText = textPrint(0x140, 0x78, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 0, buf, 0);
        }
        sfxPlay(0x8E, 0x64, 0x80, 0x80);
    }
}

/* Each frame while the thrown cheat's name is up: it slides to the middle,
 * holds sCheatTextHold frames and leaves to the left; the code entered drifts
 * up and fades, throwing sparks. */
void cheatNameScroll(void) {
    s32 centre;

    textSetFont(0);
    centre = gCheatText->x + textWidth(gCheatText->text, gCheatText->scaleX, gCheatText->scaleY) / 2;
    if (centre > 160) {
        gCheatText->x -= MIN(MAX(1, (centre - 160) / 2), 50);
    } else {
        if (gCheatTextTick++ > sCheatTextHold) {
            gCheatText->x -= (gCheatTextTick - sCheatTextHold) * 3;
        }
        if (gCheatText->x < -480) {
            textQueueRemove(gCheatText);
            gCheatText = NULL;
        }
    }
    textSetFont(1);
    textPrint(0x70, 200 - gCheatTextTick * 2, 0xFF, 0xFF, 0xFF, MIN(0x1FE - gCheatTextTick * sCheatFadeRate, 255), 1.0f, 1.0f, 1,
                  sCheatCodeShown, 0);
    if ((gModeFrames & 1) && gCheatTextTick >= 3) {
        debrisBurst(randInt(60) + 130, 200 - gCheatTextTick * 2, 2, 0);
    }
}

/* Turns the entered code into C-button glyphs, drawn while the level is
 * frozen (the pause menu); on LEVEL_FLYTHRU2 only the glyphs are made
 * (flythru2Update draws them). Once the thrown cheat's name is up the code
 * is copied for cheatNameScroll and cleared. */
void cheatCodeDraw(void) {
    s32 i = 0;

    if (gWorldFrozen != 0 || gGameState[0].level == LEVEL_FLYTHRU2) {
        for (; i < 8; i++) {
            switch (gCheatCode[i]) {
            case 2:
                gCheatCodeGlyphs[i] = 0xAA;
                break;
            case 3:
                gCheatCodeGlyphs[i] = 0xAB;
                break;
            case 1:
                gCheatCodeGlyphs[i] = 0xAC;
                break;
            case 0:
                gCheatCodeGlyphs[i] = 0xAD;
                break;
            default:
                gCheatCodeGlyphs[i] = ' ';
                break;
            }
        }
        gCheatCodeGlyphs[i] = '\0';
        if (gGameState[0].level == LEVEL_FLYTHRU2) {
            return;
        }
    }
    if (gWorldFrozen != 0) {
        textSetFont(1);
        textPrint(0x70, 0xC8, 0xFF, 0xFF, 0xFF, 0xFF, 1.0f, 1.0f, 1, gCheatCodeGlyphs, 0);
    }
    if (gCheatTextTick == 0 && gCheatCodeLen != 0) {
        gCheatCodeLen = 0;
        memcpy(sCheatCodeShown, gCheatCodeGlyphs, 8);
        memFill(gCheatCode, 0xFF, 8);
    }
}

/* Whether cheat `id` may be thrown now. */
static s32 cheatAllowed(s32 id) {
    switch (id) {
    case CHEAT_CALL_BALL:
        if (gGameState[0].level == LEVEL_CAVE) {
            return 0;
        }
        break;
    case CHEAT_CONTROL_BALL:
        if (gBallState.holder != NULL || gPlayer.ridden != NULL || gGameState[0].level == LEVEL_CAVE || D_801EFCFC != 0) {
            return 0;
        }
        break;
    case CHEAT_BOOMERANG_BALL:
    case CHEAT_VANISH_BALL:
        if (D_801EFCFC != 0 || gControlMode == 2) {
            return 0;
        }
        break;
    case CHEAT_DEATH_SPELL:
    case CHEAT_FROG_SPELL:
        if (gGameState[0].level == LEVEL_ATLANTIS_BOSS || gGameState[0].level == LEVEL_CARNIVAL_BOSS ||
            gGameState[0].level == LEVEL_PIRATES_BOSS || gGameState[0].level == LEVEL_PREHIST_BOSS ||
            gGameState[0].level == LEVEL_FEAR_BOSS || gGameState[0].level == LEVEL_SPACE_BOSS_1 ||
            gGameState[0].level == LEVEL_SPACE_BOSS_2) {
            return 0;
        }
        break;
    }
    return 1;
}
