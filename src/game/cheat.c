/*
 * cheat.c -- vram 0x801BB710-0x801BC710, 7 functions, 4096 bytes.
 *
 * Object 14 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 50, ROM 0xCF40..0xD064
 * (vram 0x8010BF40..0x8010C064).  notes/TU_MAP.md's stamp oracle says a
 * file's literals begin at its "$Revision:" pair + 0x24, and
 * 0x8010BF64 is referenced by cheatThrow -- the first
 * rodata-referencing function of this text range.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.
 *
 * LOWER SEAM 0x801BB710.  FILL -- 12 bytes at 0x801BB704.
 *
 * UPPER SEAM 0x801BC710.  PAD -- one zero word at 0x801BC70C, and above it RSP microcode rather
  than CPU code (COP2 0x4Axxxxxx opcodes, the RSP's own branch
  encodings, and "functions" that never execute a jr $ra). So this is the
  last game object in main1f; 0x801BC710-0x801C4030 is carved as the asm
  subsegment main1f2 and is not decompilation work.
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
 * This is the cheat-code object, and all seven functions are C: the buttons
 * are read and the entered code matched against the table (cheatEnterUpdate,
 * cheatButtonDigit, cheatMatch), the matched cheat is thrown
 * (cheatThrow, gated by cheatAllowed) and its name scrolled across the
 * screen (cheatNameScroll).  There is no GLOBAL_ASM left in this file.
 *
 * The .rodata half is owned (glover.yaml, `[0xCF40, .rodata, cheat.c]`),
 * cut at the pair and ending at 0x8010C064, the end of cheatAllowed's jump
 * table jtbl_8010C018 -- the last literal anything here references.  The
 * twelve bytes above it stay in main_rdata2c2f with the library data.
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

/* The cheat-code table at 0x801F21BC: 26 records of 44 bytes
 * (src/game/levelcode.c's Unk801F21BC, which names the first two members).
 * cheatThrow is what shows the third: it tests the word at +0x28 against
 * 0 and 1 (lw at 0x801BBA0C, 0x801BC140) and hands the record's address to
 * sprintf's %s (0x801BC1A4).
 * This file used to declare the same bytes a second time as
 * `Row44 D_801F21DC[]`, an array of its own starting at the sequence of
 * record 0; cheatMatch compiles to the same bytes off the member. */
typedef struct Cheat {
    /* 0x00 */ char name[0x20];    /* its name, shown as "<name> ON!" / "<name> OFF!" */
    /* 0x20 */ u8   code[8];       /* the button sequence cheatMatch compares
                                     * gCheatCode against */
    /* 0x28 */ s32  oneShot;          /* 0: a switch, kept as bit n of gCheatsOn. 1: a
                                     * message only, shown as it stands */
} Cheat; /* 0x2C */

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

/* THIS OBJECT'S INITIALISED GLOBALS: its .data, vram [0x801F2190,
 * 0x801F263C), 0x4AC bytes, DEFINED here in the ROM's order (glover.yaml
 * carves the range out of the old main_data_r18c; the extent's evidence is in
 * notes/DATA_HIGH_EXTENTS.md, the rules in notes/STITCH_FREE.md). cc1 writes
 * an initialised global into .data where its definition stands, so the order
 * of these lines IS the layout. A variable holding zero is here, and not in
 * .bss, because the source gave it an explicit `= 0`.
 *
 * sCheatNoteHandle is the playing note's sound handle and sCheatNoteFrames (.bss,
 * below) the frames until it is stopped. */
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
/* The note each button of a code plays, indexed by cheatButtonDigit's 0..3
 * (src/game/nmetype.c's view).  unkAE goes to sfxPlay as a u8, which
 * is why the ROM reads only its low byte (lbu at +3). */
CheatNote gCheatNotes[4] = {
    { 0x49, 0x80 }, { 0x6F, 0x80 }, { 0x6E, 0x80 }, { 0x6D, 0x80 },
};
/* The codes. 26 records: 0x801F21BC + 26 * 0x2C is 0x801F2634, where the
 * next word begins. src/game/nmetype.c reaches record 0's sequence as a
 * symbol of its own, D_801F21DC, which linker_scripts/hardcoded_syms.txt
 * gives as an offset from this array. */
Cheat gCheats[26] = {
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
/* UNKNOWN. Four bytes nothing in the ROM references, 00 0A 00 8E; read as
 * halfwords they are 10 and 142, which says nothing certain. Defined as
 * bytes because sCheatTextHold's address depends on them; the type is not
 * known. */
static u8 D_801F2634[4] = { 0x00, 0x0A, 0x00, 0x8E };
/* The frames the scrolled name holds before it leaves (cheatNameScroll). The
 * word behind it, 0x00004810 at 0x801F263C, is not claimed: it sits in front
 * of the microcode's data at the 16-byte boundary 0x801F2640 and reads as
 * the linker's unzeroed fill (0x801F218C, in front of this block, holds
 * 0x00004010). */
static s32 sCheatTextHold = 20;

/* THIS OBJECT'S UNINITIALISED GLOBALS: its .bss, vram [0x802AAFF0,
 * 0x802AB009), in the order include/cheat.h first declares them (which
 * is address order; the Makefile's COMM_IN_ORDER keeps that order).
 * gCheatCodeGlyphs is the entered code as glyphs (0xAA..0xAD the four C-button
 * arrows) with its terminator at [8] (cheatCodeDraw writes [0..8]), and
 * sCheatCodeShown the copy cheatNameScroll scrolls: memcpy'd eight bytes from
 * gCheatCodeGlyphs and drawn as a string, so its [8] is the zero the array never
 * has written into it.
 * THE SIZES ARE MINIMA. 9 for gCheatCodeGlyphs is what the code writes and any of
 * 9..12 puts sCheatNoteFrames where it is. Nothing past sCheatCodeShown[8] is
 * referenced up to the audio objects' .bss at 0x802AB010, so the ROM says
 * only that the buffer is 9 to 16 bytes; the rest stays in the filler. */
u8  gCheatCodeGlyphs[9];
static s32 sCheatNoteFrames;
static u8  sCheatCodeShown[9];

/* What cheatThrow reaches of the things its switches act on. */

/* The ball kinds, 0x50 bytes each (src/game/ball.c's `Rank`, one word
 * further in): the actor flags a ball of that kind carries and its radius. */
typedef struct BallKind {
    /* 0x00 */ u32 unk00;           /* lw at 0x801BBAD8, into the ball's unk28 */
    /* 0x04 */ f32 unk04;           /* lwc1 at 0x801BBC48, 0x801BBE18 */
    /* 0x08 */ u8  pad08[0x48];
} BallKind; /* 0x50 */

extern BallKind gActBehFlags[];
/* gCheatsOn, the switches that are on (bit n for record n), is u32 for
 * this file's sake; include/debug.h has the evidence. */

/* The head of this object's .rodata run: the unreferenced 0x24-byte
 * "$Revision:" pair, written as the two `#ident` lines it came from (see
 * src/game/game.c and notes/STITCH_FREE.md). */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

void sndStop(s32 arg0, s32 arg1);
static s32 cheatButtonDigit(void);
static s8 cheatMatch(void);
void cheatThrow(u8 id, u8 show);
static s32 cheatAllowed(s32 arg0);
s32  crcString(u8 *name);
void modelAllocSprites(void *arg0);
void modelUnlinkSprites(void *arg0, s32 arg1);
void powerUpStart(s16 arg0, s32 arg1);
void powerUpEnd(s32 arg0);
void gloverAddEffectTime(s16 arg0);
int  sprintf(char *dst, const char *fmt, ...);
TextEntry *textPrint(s16 x, s16 y, u8 r, u8 g, u8 b, u8 a, f32 sx, f32 sy, u8 state, void *text, u8 centered);
void textQueueRemove(TextEntry *entry);

s32 cheatEnterUpdate(void) {
    s8 code;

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
        code = cheatMatch();
        if (code != -1) {
            cheatThrow(code, 1);
            return 1;
        }
    }
    if (gCheatCodeLen == 8 || gPads[gPadPort].pressed[2]) {
        gCheatCodeLen = 0;
        memFill(gCheatCode, 0xFF, 8);
    }
    return 0;
}

/* Which of the four C buttons went down, as the 0..3 digit cheatEnterUpdate
 * stores (it calls this only when one of unk036[10..13] is set).
 *
 * The [13] test is dead as compiled: both outcomes return 0, so jump.c drops
 * its branch and its load (the ROM never reads +0x43 here, though
 * cheatEnterUpdate does). It is the fourth arm of the four-button mapping.
 * What the ROM shows is that `return 0` is reached from two places: its tail
 * is `bnez / li $v0,1` then `move $v0,$zero` (0x801BB924..0x801BB92C).
 * Without the fourth test jump.c folds the third into a store-flag sltu
 * (23 insns, 18/25). Landed by owner ruling 2026-12-01. */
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

static s8 cheatMatch(void) {
    s32 i;
    s32 j;
    u8 n;

    for (i = 0; i < 26; i++) {
        n = 0;
        for (j = 0; j < 8; j++) {
            if (gCheatCode[j] == gCheats[i].code[j]) {
                n++;
            }
        }
        if (n == 8) {
            return i;
        }
    }
    return -1;
}

/* Throws cheat `id`, and with `show` says so on screen.
 * A record with oneShot == 0 is a switch: its bit in gCheatsOn is flipped and
 * `on` says which way. Then what the cheat does, by number; the ones from 14
 * to 20 are not switches but grants (a power-up for 1000 frames, or taken
 * away if it is running), and set `on` themselves. 22 throws every switch
 * that is on back off and puts gravity's direction back.
 * `on` is a u8 at function scope: the ROM keeps it in $s4 and masks it at
 * every test (`andi $v0,$s4,0xFF`), which is a QImode variable set on more
 * than one path. The two trail loops count up; loop.c turns them into the
 * ROM's walk down from 0x2AC (`bgez`), and written as a count down from 3
 * the counter survives beside the pointer. */
void cheatThrow(u8 id, u8 show) {
    char buf[64];
    GaribGp *g;
    Garib *n;
    s32 i;
    u8 on = 0;

    if (!cheatAllowed(id)) {
        return;
    }
    if (gCheats[id].oneShot == 0) {
        if (gCheatsOn & (1 << id)) {
            gCheatsOn &= ~(1 << id);
        } else {
            gCheatsOn |= 1 << id;
            on = 1;
        }
    }
    gCheatTextTick = 0;
    switch (id) {
    case 4: /* POWERBALL */
        if (on) {
            powerUpStart(8, -1);
        } else {
            powerUpEnd(8);
        }
        break;
    case 5: /* CONTROL BALL */
        if (on) {
            D_801EFCFC = 0;
            gBall.flags = gActBehFlags[gBallState.kind].unk00;
            gBall.pos = gPlayerActor.pos;
        } else {
            func_8011BD60();
        }
        break;
    case 7: /* ENEMY BALL */
        if (on) {
            switch (gGameState[0].world) {
            case 1:
                gCheatEnemyBall = 0xA;
                break;
            case 2:
                gCheatEnemyBall = 0x1C;
                break;
            case 4:
                gCheatEnemyBall = 7;
                break;
            case 5:
                gCheatEnemyBall = 0x2B;
                break;
            case 6:
                gCheatEnemyBall = 0x19;
                break;
            case 0:
            case 3:
                gCheatEnemyBall = 8;
                break;
            }
            powerUpEnd(0xC);
            powerUpEnd(0xB);
            objFind(&gBall.model, crcString(gNmeModelNames[gCheatEnemyBall]), gNmeModelNames[gCheatEnemyBall], 1);
            modelAllocSprites(gBall.model->root);
            gBall.scale.x = gBall.scale.y = gBall.scale.z =
                gBall.col->spheres[0].unk18 * D_801EFDE8[gCheatEnemyBall].x / gActBehFlags[gCheatEnemyBall].unk04;
            gBall.col->spheres[0].unk1C = gActBehFlags[gCheatEnemyBall].unk04;
            for (i = 0; i < 4; i++) {
                gBallHitMarks[i].alpha = 0;
            }
        } else {
            modelUnlinkSprites(gBall.model->root, 1);
            objFind(&gBall.model, crcString("gball.ndo"), "gball.ndo", 1);
            gBall.scale.x = gBall.scale.y = gBall.scale.z = gBall.col->spheres[0].unk18 * 0.05 / 9.0;
            gBall.col->spheres[0].unk1C = gActBehFlags[gBallState.kind].unk04;
            for (i = 0; i < 4; i++) {
                gBallHitMarks[i].alpha = 100;
            }
        }
        break;
    case 8: /* LOW GRAVITY */
        if (on) {
            gGravity /= 2.0f;
        } else {
            gGravity *= 2.0f;
        }
        break;
    case 9: /* BIG BALL */
        if (!(gCheatsOn & 0x80)) {
            if (on) {
                gBall.col->spheres[0].unk1C = 20.0f;
            } else {
                gBall.col->spheres[0].unk1C = gActBehFlags[gBallState.kind].unk04;
            }
        }
        break;
    case 10: /* FISH EYE */
        if (on) {
            gViewFovTarget = 0x78;
        } else {
            gViewFovTarget = 0x2D;
        }
        break;
    case 11: /* CAMERA ROTATE R */
        vec3RotateAxis(&gViewUpRest, &gViewUpRest, -0.7853982f, 2);
        break;
    case 12: /* CAMERA ROTATE L */
        vec3RotateAxis(&gViewUpRest, &gViewUpRest, 0.7853982f, 2);
        break;
    case 13: /* MAD GARIBS */
        for (g = gGaribGpList.sentinel.next; g != &gGaribGpList.sentinel; g = g->next) {
            for (n = g->list.sentinel.next; n != &g->list.sentinel; n = n->next) {
                if (n->kind == 0) {
                    if (on) {
                        sprAnimStart(&n->spr, &gGaribSprites[3], 0);
                    } else {
                        sprAnimStart(&n->spr, &gGaribSprites[0], 0);
                    }
                }
            }
        }
        break;
    case 14: /* DEATH SPELL */
        if (gPlayerStats[6] != 0) {
            on = 0;
            powerUpEnd(1);
        } else {
            on = 1;
            powerUpStart(1, 1000);
        }
        break;
    case 15: /* FROG SPELL */
        if (gPlayerStats[7] != 0) {
            on = 0;
            powerUpEnd(2);
        } else {
            on = 1;
            powerUpStart(2, 1000);
        }
        break;
    case 16: /* HERCULES */
        if (gPlayerStats[9] != 0) {
            on = 0;
            powerUpEnd(4);
        } else {
            on = 1;
            powerUpStart(4, 1000);
        }
        break;
    case 17: /* SPEEDUP */
        if (gPlayerStats[10] != 0) {
            on = 0;
            gPlayerStats[10] = 1;
        } else {
            on = 1;
            powerUpStart(5, 1000);
        }
        break;
    case 18: /* BOOMERANG BALL */
        if (gPlayerStats[18] != 0) {
            on = 0;
            powerUpEnd(0xD);
        } else {
            on = 1;
            powerUpStart(0xD, 1000);
        }
        break;
    case 19: /* VANISH BALL */
        if (gPlayerStats[19] != 0) {
            on = 0;
            powerUpEnd(0xE);
        } else {
            on = 1;
            powerUpStart(0xE, 1000);
        }
        break;
    case 20: /* FROGGY */
        if (gPlayer.unk540[2] >= 0x33) {
            on = 0;
            gPlayer.unk540[2] = 0x32;
        } else {
            on = 1;
            gloverAddEffectTime(2);
            gPlayer.unk540[2] = 1000;
        }
        break;
    case 22: /* ALL CHEATS OFF! */
        for (i = 0; i < 26; i++) {
            if ((gCheatsOn & (1 << i)) && gCheats[i].oneShot == 0) {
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

void cheatNameScroll(void) {
    s32 x;

    textSetFont(0);
    x = gCheatText->x + textWidth(gCheatText->text, gCheatText->scaleX, gCheatText->scaleY) / 2;
    if (x > 160) {
        gCheatText->x -= MIN(MAX(1, (x - 160) / 2), 50);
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

void cheatCodeDraw(void) {
    s32 i = 0;

    if (gWorldFrozen != 0 || gGameState[0].level == 45) {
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
        if (gGameState[0].level == 45) {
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

static s32 cheatAllowed(s32 arg0) {
    switch (arg0) {
    case 1: /* CALL BALL */
        if (gGameState[0].level == 8) {
            return 0;
        }
        break;
    case 5: /* CONTROL BALL */
        if (gBallState.holder != NULL || gPlayer.ridden != NULL || gGameState[0].level == 8 || D_801EFCFC != 0) {
            return 0;
        }
        break;
    case 18: /* BOOMERANG BALL */
    case 19: /* VANISH BALL */
        if (D_801EFCFC != 0 || gControlMode == 2) {
            return 0;
        }
        break;
    case 14: /* DEATH SPELL */
    case 15: /* FROG SPELL */
        if (gGameState[0].level == 13 || gGameState[0].level == 18 || gGameState[0].level == 23 || gGameState[0].level == 28 || gGameState[0].level == 33 || gGameState[0].level == 38 ||
            gGameState[0].level == 40) {
            return 0;
        }
        break;
    }
    return 1;
}
