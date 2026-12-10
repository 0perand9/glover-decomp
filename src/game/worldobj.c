/*
 * worldobj.c -- vram 0x801B7B40-0x801BB710, 35 functions, 15312 bytes.
 *
 * Object 13 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 49, ROM 0xCDB0..0xCF40
 * (vram 0x8010BDB0..0x8010BF40).  notes/TU_MAP.md's stamp oracle says a
 * file's literals begin at its "$Revision:" pair + 0x24, and
 * 0x8010BDD4 is referenced by tipsUpdate -- the first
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
 * All 35 functions are C.  blurDraw carries one store nothing reads,
 * landed under an owner ruling; the evidence is at the function.
 *
 * What lives here: the hint-givers (Tip) and their text panel, the beams
 * (BuzzerNode), the launchers (VentNode), the screen shake (Quake), the blast, the
 * motion-blur trails (BlurTrail, "Blur" to its allocator) and the weather.
 */

#include "common.h"
#include "types.h"
#include "PR/gbi.h"
#include "actor.h"
#include "anim.h"
#include "ball.h"
#include "bullet.h"
#include "camera.h"
#include "draw.h"
#include "game.h"
#include "input.h"
#include "landload.h"
#include "light.h"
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
#include "worldobj.h"
#include "PR/gbi.h"

/* Four registries, all the circular-doubly-linked-with-embedded-sentinel shape
 * this whole region is built out of. They differ in the node's size and in
 * where the count sits past the sentinel, and each difference is visible in the
 * codegen, so they cannot share a type. */

/* A launcher: fires something of kind unk0C from unk38 along unk2C, on a
 * duty cycle of up to six on/off spans. The 0x70-byte layout is
 * src/game/game.c's; the members are read off ventUpdate.
 *
 * unk0E and unk0F are two bytes -- ventUpdate tests and clears the first
 * with lbu/sb and divides by the second -- where both this file and that one
 * had carried a single unverified s16. */





extern Vec3f gViewUp;

/* The 0x80-byte layout is src/game/game.c's (SfxSlot at 0x58); the members
 * between are read off buzzersUpdate and buzzerUpdate. */

/* The timed shake quakeStart arms and quakeUpdate runs. One object:
 * quakeUpdate reads and decrements the countdown through a single
 * `la $v1` and 0($v1), three words, where a bare scalar -- which is how
 * src/game/nmetype.c, reading it once, has it -- costs four and never puts
 * its address in a register. */

/* The hint tables, one per language (messages.c). */
extern TipLine D_801EB538[];
extern TipLine D_801EBB30[];
extern TipLine D_801EC130[];

extern u8 *D_801EAB6C[];

/* gAmbSnds is sound.c's list of the same node type; this file
 * reaches its sentinel. */

extern Gfx *gDisplayListHead;

/* The emitter state weatherSet fills in and weatherUpdate runs every frame.
 * One object, not thirteen scalars: weatherUpdate's spawn loop reads nine of
 * these members off a single hoisted register (0x802AAFE8, offsets -0xE..+2). */




/* THIS OBJECT'S INITIALISED GLOBALS: its .data, vram [0x801F20F0,
 * 0x801F2180), DEFINED here in the ROM's order (glover.yaml carves the range
 * out of the old main_data_r18c; notes/DATA_HIGH_EXTENTS.md has the extent's
 * evidence, notes/STITCH_FREE.md the rules). The order of these lines is the
 * layout. A variable holding zero is in .data because the source gave it an
 * explicit `= 0`.
 *
 * Set while a hint is being read (tipsUpdate stores 1 and 0);
 * src/game/game.c and src/game/input.c hold the player still on it.
 * include/worldobj.h declares it. */
u8 gTipOpen = 0;
/* The weather drops' five colours, one RGB triple each (colourPuffSpawn
 * copies one into a drop's unkE8.unk1D..1F). */
static u8 gPuffColours[5][3] = {
    { 0xFD, 0xAD, 0x29 }, { 0xFF, 0xD2, 0x05 }, { 0xFE, 0x8D, 0x1E },
    { 0xFB, 0xE3, 0x15 }, { 0xFF, 0x6A, 0x11 },
};
/* The hint panel: the cue it has reached, its text scale and its alpha. */
static s32 gTipLine = 0;
static f32 gTipTextScale = 0.0f;
static u8 gTipAlpha = 0;
/* The screen shake's tuning (quakeUpdate). */
static f32 D_801F2110 = 10.0f;
static f32 D_801F2114 = 60.0f;
static f32 D_801F2118 = 0.1f;
static f32 D_801F211C = 0.05f;
/* The vertex every trail vertex starts as (blurClear): at the origin,
 * grey 0xC8 and transparent. */
static Vtx gBlurVtxTemplate = { { { 0, 0, 0 }, 0, { 0, 0 }, { 0xC8, 0xC8, 0xC8, 0x00 } } };
/* The trails' render state, which blursDraw calls (G_DL, 0x06) ahead of
 * drawing the trails. Written as the words, as include/PR/gbi.h asks (it has
 * no g* macros); each is annotated with the SDK command the words are,
 * decoded against F3D's encoding. */
static Gfx gBlurRenderDl[10] = {
    { 0xE7000000, 0x00000000 }, /* gsDPPipeSync() */
    { 0xB6000000, 0x001F3204 }, /* gsSPClearGeometryMode(G_SHADE | G_SHADING_SMOOTH | G_CULL_BOTH |
                                 *   G_FOG | G_LIGHTING | G_TEXTURE_GEN | G_TEXTURE_GEN_LINEAR | G_LOD) */
    { 0xBB000000, 0x00000000 }, /* gsSPTexture(0, 0, 0, 0, G_OFF) */
    { 0xFCFFFFFF, 0xFFFE793C }, /* gsDPSetCombineMode(G_CC_SHADE, G_CC_SHADE) */
    { 0xB900031D, 0x005049D8 }, /* gsDPSetRenderMode(G_RM_AA_ZB_XLU_SURF, G_RM_AA_ZB_XLU_SURF2) */
    { 0xB7000000, 0x00000205 }, /* gsSPSetGeometryMode(G_SHADE | G_SHADING_SMOOTH | G_ZBUFFER) */
    { 0xBA001402, 0x00000000 }, /* gsDPSetCycleType(G_CYC_1CYCLE) */
    { 0xBA001701, 0x00000000 }, /* gsDPPipelineMode(G_PM_NPRIMITIVE) */
    { 0xE7000000, 0x00000000 }, /* gsDPPipeSync() */
    { 0xB8000000, 0x00000000 }, /* gsSPEndDisplayList() */
};
/* Which of three sizes the next drop is (weatherUpdate). NOT DEFINED HERE:
 * it is a byte at 0x801F2180 and the next eleven bytes and the word behind
 * them (00004010, fill in front of cheat.c's .data at 0x801F2190) are
 * nobody's, and a `data` filler cannot start off a word boundary, so it stays
 * with them in main_data_r49z (as landload.c's s16 at 0x801EFD44 does). */
extern u8 gWeatherDropSize;

/* THIS OBJECT'S UNINITIALISED GLOBALS: its .bss, vram [0x802AA700,
 * 0x802AAFEC), in the order include/worldobj.h first declares them (one
 * run in address order; the Makefile's COMM_IN_ORDER keeps it). Every gap
 * is the global ladder's (8 for 8 bytes or more, 4, 2) but one, at
 * 0x802AA9D4. */
s16 gTipHint;
Quake gQuake;
ScreenSpr D_802AA720;
s32 gBuzzerPhase;
Texture *gTipSprites[2];
BuzzerList gBuzzerList;
ScreenSpr D_802AA828;
ScreenSpr D_802AA8A0;
TipList gTipList;
/* UNKNOWN. The TipList above is 0xBC bytes and ends at 0x802AA9D4; the hint
 * table pointer behind it is at 0x802AA9D8, where the ladder (4 for a
 * pointer) would have put it at 0x802AA9D4. So four bytes nothing in the
 * ROM references lie between: an unused variable of four bytes or less, or
 * a TipList declared larger than its members (its type is shared and not this
 * file's to change). Defined as four bytes, the smaller claim; the type is
 * not known. */
u8 D_802AA9D4[4];
TipLine *gTipLines;
BlurList gBlurList;
VentList gVentList;
Weather gWeather;


#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) < (b) ? (b) : (a))
#define LEN(v) sqrtf((v).x * (v).x + (v).y * (v).y + (v).z * (v).z)

f32 sqrtf(f32);
void *textPrint(s16 x, s16 y, u8 r, u8 g, u8 b, u8 a, f32 sx, f32 sy, u8 state, u8 *text, u8 centered);
void screenSprUnlink(ScreenSpr *node);
void screenSprLink(ScreenSpr *node);
f32 atan2Table(f32 y, f32 x);
void ballDestroy(void);
static void tipPanelUpdate(Tip *p);

static void buzzerUpdate(BuzzerNode *n);
static s32 actorTouchesSegment(Actor *a, Vec3f *p0, Vec3f *p1);
void ventUpdate(VentNode *n);
static void blurFade(BlurTrail *n);
static void blurDraw(BlurTrail *n);

/* Empties the registry and picks the cue table for the current language.
 * Chained, with `next` inner, as buzzerListInit below. */
void tipListInit(void) {
    gTipList.sentinel.prev = gTipList.sentinel.next = &gTipList.sentinel;
    gTipList.count = 0;
    switch (gGameState[0].language) {
    case 0:
        gTipLines = D_801EB538;
        break;
    case 1:
        gTipLines = D_801EBB30;
        break;
    case 2:
        gTipLines = D_801EC130;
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
 *    14-word schedule, the same shape as loadCommonModels's closed case.
 *
 * As a member the count's load carries MEM_IN_STRUCT_P and so conflicts with
 * the stores made through Tip *, which is what pins it after them. */
void tipAdd(Tip *n) {
    Tip *h = gTipList.sentinel.prev;

    n->next = h;
    n->prev = h->prev;
    h->prev->next = n;
    h->prev = n;
    gTipList.count++;
}

/* THIS OBJECT NOW OWNS ITS .rodata RUN -- rcsid run 49, ROM 0xCDB0..0xCF40,
 * declared as a ".rodata, worldobj.c" subsegment in glover.yaml.  So a
 * function here writes its floating constants as ORDINARY C LITERALS and
 * fixup_asm appends them to that function's pool in first-use order with no
 * alignment, which is what the period assembler did; never as an extern,
 * which would make the constant a MEM instead of a CONST_DOUBLE and move it
 * to a different callee-saved FP register.  notes/MAIN1F_CARVE.md, "Carving
 * the rodata runs", has the mechanism.
 *
 * The two `#ident` lines below are the unreferenced 0x24-byte "$Revision:"
 * pair at the head of the run (cc1 puts them at the head of .rdata,
 * unlabelled and unaligned; src/game/input.c has the measurement). They
 * were a GLOBAL_ASM pragma for D_8010BDB0, the last standalone D_* unit this
 * file had; the other, the four bytes at 0x8010BE10, was tipPanelUpdate's
 * "\xA3" string and comes out of cc1 with that function.  Inside an owned
 * block the order of the units in this .c is the order of the bytes, so the
 * functions stay in address order, and the pair stays ahead of them. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* The hint-givers' frame. One that is idle bobs (its two sprite sizes breathe
 * against each other round 48), sheds a spark every other frame and blinks
 * one frame in twenty; one already heard only pulses. Either opens when the
 * player is within 20 units with the button down, or on its own at two fixed
 * moments of two particular levels. An open one is handed to tipPanelUpdate.
 *
 * What the ROM decided:
 *  - `dir` is declared before `pos`. The first aggregate's address is never a
 *    pseudo and is formed again at each use (0x18($sp), three times); the
 *    second's is one, and lives in $s3 for the whole loop;
 *  - the level and the flag beside it are members of src/game/game.c's
 *    GameState. Both are read off one hoisted register (0($s2), 0x11($s2)); as two
 *    scalars neither is hoisted and the function is two words short;
 *  - in the heard arm the image is assigned before the two bytes. The other
 *    way round the 0x8C is at the head of the block and is what reorg copies
 *    into the conversion's `j`, where the ROM has the unk98 store. */
void tipsUpdate(void) {
    Tip *p;
    Vec3f dir;
    Vec3f pos;
    f32 bob;

    gTipOpen = 0;
    for (p = gTipList.sentinel.prev; p != &gTipList.sentinel; p = p->prev) {
        p->unkB0++;
        if (gWorldFrozen == 0 && p->state == 0) {
            if (p->heard == 0) {
                bob = sineWave(5.0f, gModeFrames, 0) * 10.0f;
                p->spr.scaleX = bob + 48.0f;
                p->spr.scaleY = 48.0f - bob;
                bob = sineWave(2.0f, p->unkB0 / 3.0f, 0);
                dir.x = 1.0f;
                dir.y = -0.5f;
                dir.z = 0.0f;
                vec3RotateY(&dir, &dir, gModeFrames);
                pos = p->pos;
                p->spr.pos.y = p->pos.y + bob * 4.0f + 10.0f;
                pos.y += bob;
                if (gModeFrames & 1) {
                    pos = p->spr.pos;
                    pos.x += randInt(7) - 3;
                    pos.y -= 5.0f;
                    pos.z += randInt(7) - 3;
                    pclSpawn(7, &pos, &dir, 0, 0);
                }
                if (randInt(0x14) == 1) {
                    p->spr.pic = gTipSprites[1];
                } else {
                    p->spr.pic = gTipSprites[0];
                }
                p->spr.a = 0xF0;
            } else {
                bob = sineWave(10.0f, gModeFrames, 0) * 10.0f;
                p->spr.scaleX = bob + 48.0f;
                p->spr.scaleY = 48.0f - bob;
                p->spr.a = (sineWave(5.0f, p->unkB0 / 3.0f, 0) + 1.0f) * 30.0f + 60.0f;
                p->spr.pic = gTipSprites[1];
                p->unk2C = 0x8C;
                p->unk2D = 0x8C;
            }
            if ((vec3Dist(&gPlayerActor.pos, &p->pos) < 20.0f && gPads[gPadPort].pressed[1] != 0)
                || (gGameState[0].level == 0 && p->hint == 0 && gModeFrames == 0x14A && gGameState[0].cameoActive != 0)
                || (gGameState[0].level == 9 && p->hint == 0 && gModeFrames == 0x43)) {
                sfxPlayAt(0x3B, &p->pos, 0x64, 0xBE);
                p->state = 1;
                p->heard = 1;
                p->timer = 0;
                gTipHint = p->hint;
            }
        }
        if (p->state == 1) {
            gTipOpen = 1;
            tipPanelUpdate(p);
        }
        if (p->state == 2) {
            p->state = 0;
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
static void tipPanelUpdate(Tip *p) {
    s32 i = 0;
    s32 line;

    textSetFont(1);
    if (p->timer == 0) {
        gWorldFrozen = 1;
        D_802AA720.x = 80.0f;
        D_802AA720.y = 60.0f;
        D_802AA828.x = D_802AA828.y = 0.0f;
        D_802AA8A0.x = 180.0f;
        D_802AA8A0.y = 160.0f;
        screenSprLink(&D_802AA828);
        screenSprLink(&D_802AA720);
        D_802AA720.scaleX = 0x40;
        D_802AA720.scaleY = 0x40;
        D_802AA720.scaleX = 0x400;
        D_802AA720.scaleY = 0x400;
        D_802AA720.a = 0;
        D_802AA828.scaleX = 0;
        D_802AA828.scaleY = 0;
        D_802AA8A0.scaleY = 0;
        D_802AA8A0.scaleX = 0;
        D_802AA828.a = 0xC8;
        D_802AA828.r = 0xFF;
        D_802AA828.g = 0xC8;
        D_802AA828.b = 0xFF;
        gTipAlpha = 0;
        gTipLine = 0;
        gTipTextScale = 1.0f;
        for (; i < p->hint; i++) {
            while (gTipLines[gTipLine].end != 2) {
                gTipLine++;
            }
            gTipLine++;
        }
    }
    if (p->timer < 6) {
        D_802AA828.x += 26.0f;
        D_802AA828.y += 20.0f;
        D_802AA828.scaleX += 0x42A;
        D_802AA828.scaleY += 0x341;
    } else if (p->timer < 12) {
        D_802AA828.scaleX = 0x1900;
        D_802AA828.scaleY = 0x1388;
        gTipAlpha += 0x2A;
        D_802AA720.a += 0x2A;
        D_802AA828.x = 160.0f;
        D_802AA828.y = 120.0f;
    }
    if (gPads[gPadPort].pressed[0] != 0 && p->timer >= 13 && p->timer < 1000) {
        sfxPlayAt(0xB4, &p->pos, 0x78, 0x78);
        i = gTipLine;
        while (gTipLines[i++].end == 0) {
        }
        i--;
        if (gTipLines[i].end == 2) {
            p->timer = 1000;
        } else {
            while (gTipLines[gTipLine++].end == 0) {
            }
        }
    }
    if (p->timer == 100) {
        D_802AA8A0.scaleY = 0x400;
        D_802AA8A0.scaleX = 0x400;
        if (gModeFrames & 4) {
            D_802AA8A0.r = D_802AA8A0.g = D_802AA8A0.b = 0xFF;
        } else {
            D_802AA8A0.r = D_802AA8A0.g = D_802AA8A0.b = 0xC8;
        }
    } else {
        D_802AA8A0.scaleY = 0;
        D_802AA8A0.scaleX = 0;
    }
    if (!(p->timer >= 100 && p->timer < 1000)) {
        p->timer++;
    }
    if (p->timer >= 1000 && p->timer < 1007) {
        gTipAlpha -= 0x2A;
        D_802AA720.a -= 0x2A;
    }
    if (p->timer >= 1007) {
        D_802AA828.x += 26.0f;
        D_802AA828.y += 20.0f;
        gTipAlpha = 0;
        D_802AA828.scaleX -= 0x42A;
        D_802AA828.scaleY -= 0x341;
    }
    if (p->timer == 1012) {
        p->state = 2;
        gWorldFrozen = 0;
        gPads[gPadPort].ignore[0] = 1;
        screenSprUnlink(&D_802AA720);
        screenSprUnlink(&D_802AA828);
    }
    i = gTipLine;
    line = 1;
    textPrint(0xA0, 0x41, 0xAA, 0xAA, 0xFF, gTipAlpha, gTipTextScale, gTipTextScale, 1, D_801EAB6C[gGameState[0].language], 1);
    while (gTipLines[i].end == 0) {
        textPrint(0xA0, line++ * 0xF + 0x46, 0xFF, 0xFF, 0xFF, gTipAlpha, gTipTextScale, gTipTextScale, 1, gTipLines[i].text, 1);
        i++;
    }
    textPrint(0xA0, line * 0xF + 0x46, 0xFF, 0xFF, 0xFF, gTipAlpha, gTipTextScale, gTipTextScale, 1, gTipLines[i].text, 1);
    if (gModeFrames & 8) {
        textPrint(0xF5, 0xBE, 0xFF, 0xFF, 0xFF, gTipAlpha, gTipTextScale, gTipTextScale, 1, "\xA3", 1);
    }
    textSetFont(0);
}

/* Chained, with `next` inner: see the note on footprintListInit in
 * src/game/shadow.c. Two plain statements make cc1 address one member off
 * the other and the function comes out a word short. */
void buzzerListInit(void) {
    gBuzzerList.sentinel.prev = gBuzzerList.sentinel.next = &gBuzzerList.sentinel;
    gBuzzerList.count = 0;
}

void buzzerAdd(BuzzerNode *n) {
    BuzzerNode *h = gBuzzerList.sentinel.prev;

    n->next = h;
    n->prev = h->prev;
    h->prev->next = n;
    h->prev = n;
    gBuzzerList.count++;
}

/* Runs every enabled node, with gBuzzerPhase handing each one a phase 60 further
 * on than the last. */
void buzzersUpdate(void) {
    BuzzerNode *p;

    gBuzzerPhase = 0;
    for (p = gBuzzerList.sentinel.prev; p != &gBuzzerList.sentinel; p = p->prev) {
        if (p->on != 0) {
            buzzerUpdate(p);
        }
        gBuzzerPhase += 0x3C;
    }
}

/* A colour channel held to 0..255. The floor is applied to the s16 and the
 * ceiling to an int copy of it, and that split is what the ROM shows at each
 * of buzzerUpdate's three channels: mask the 16-bit value, sign-extend it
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
 *  - ribbonQueue's eighth parameter is signed. unk28 goes to it through an
 *    lh; with a u16 parameter that load is an lhu. The definition in
 *    src/game/light.c used to say u16 and now says s16: its own code only
 *    stores the value into a 16-bit member and is the same either way. */
static void buzzerUpdate(BuzzerNode *n) {
    Vec3f a;
    Vec3f b;
    Vec3f d;
    s32 count;
    s16 i;
    s16 red;
    s16 green;
    s16 blue;

    if (n->timer > 0) {
        n->timer--;
        if (n->timer == 0) {
            if (n->lit != 0) {
                sfxSlotStop(&n->sfx);
                n->lit = 0;
                n->timer = n->offTimes[n->span];
            } else {
                sfxSlotStart(&n->sfx, 0x3C, 0x3C, &n->mid, 0x80);
                n->lit = 1;
                n->timer = n->onTimes[n->span];
                n->span = (n->span + 1) % n->numSpans;
            }
        }
    }
    if (n->lit != 0 && gModeFrames != 0) {
        if (n->plat0 != NULL) {
            vec3RotateQuat(&a, &n->p0, &n->plat0->act.orient);
            a.x += n->plat0->act.pos.x;
            a.y += n->plat0->act.pos.y;
            a.z += n->plat0->act.pos.z;
        } else {
            a = n->p0;
        }
        if (n->plat1 != NULL) {
            vec3RotateQuat(&b, &n->p1, &n->plat1->act.orient);
            b.x += n->plat1->act.pos.x;
            b.y += n->plat1->act.pos.y;
            b.z += n->plat1->act.pos.z;
        } else {
            b = n->p1;
        }
        d.x = a.x - b.x;
        d.y = a.y - b.y;
        d.z = a.z - b.z;
        count = MIN(MAX(LEN(d) / 10.0, 5.0), 13.0);
        for (i = 0; i < 2; i++) {
            if ((n->flags & 0x10) && randInt(10) < 3) {
                red = green = blue = 0xFF;
            } else if (n->jitter != 0) {
                red = n->r + randInt(n->jitter * 2 + 1) - n->jitter;
                green = n->g + randInt(n->jitter * 2 + 1) - n->jitter;
                blue = n->b + randInt(n->jitter * 2 + 1) - n->jitter;
                red = clamp(red);
                green = clamp(green);
                blue = clamp(blue);
            } else {
                red = n->r;
                green = n->g;
                blue = n->b;
            }
            ribbonQueue(&a, &b, red, green, blue, count, 1, n->flags, n->unk50, n->unk54);
        }
        if ((gModeFrames & 1) && (n->flags & 0x40)) {
            gGameState[0].fade = 0xEB;
            if (red == 0xFF && green == 0xFF && blue == 0xFF) {
                fadeSetRgb(0, 0, 0);
            } else {
                fadeSetRgb(0xD7, 0xD7, 0xFF);
            }
        }
        if (actorTouchesSegment(&gPlayerActor, &a, &b)) {
            playerDamage(0, 0);
        }
        if (actorTouchesSegment(&gBall, &a, &b)) {
            ballDestroy();
        }
        n->mid.x = a.x + b.x;
        n->mid.y = a.y + b.y;
        n->mid.z = a.z + b.z;
        n->mid.x *= 0.5;
        n->mid.y *= 0.5;
        n->mid.z *= 0.5;
        sfxSlotUpdate(&n->sfx);
        n->sfx.pitch = sineWave(30.0f, gModeFrames, gBuzzerPhase) * 10.0f + 128.0f;
    }
}

/* Whether the actor's sphere touches the segment p0..p1: project its centre
 * onto the segment, reject a foot that falls off either end, and compare the
 * squared distance to the foot with the squared radius.
 *
 * `inv` and `t` are two variables. With the reciprocal kept in `t` until the
 * projection overwrites it the projection lands in $f0, not the ROM's $f4. */
static s32 actorTouchesSegment(Actor *a, Vec3f *p0, Vec3f *p1) {
    Vec3f d;
    Vec3f q;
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
    t = (d.x * a->pos.x + d.y * a->pos.y + d.z * a->pos.z) - (p0->x * d.x + p0->y * d.y + p0->z * d.z);
    if (t < 0.0f || len < t) {
        return 0;
    }
    vec3AddScaled(&q, p0, &d, t);
    d.x = a->pos.x - q.x;
    d.y = a->pos.y - q.y;
    d.z = a->pos.z - q.z;
    return d.x * d.x + d.y * d.y + d.z * d.z < a->radius * a->radius;
}

void ventListInit(void) {
    gVentList.sentinel.prev = gVentList.sentinel.next = &gVentList.sentinel;
    gVentList.count = 0;
}

void ventAdd(VentNode *n) {
    VentNode *h = gVentList.sentinel.prev;

    n->next = h;
    n->prev = h->prev;
    h->prev->next = n;
    h->prev = n;
    gVentList.count++;
}

static void ventRemove(VentNode *n) {
    n->next->prev = n->prev;
    n->prev->next = n->next;
    gVentList.count--;
}

void ventsUpdate(void) {
    VentNode *p;

    for (p = gVentList.sentinel.prev; p != &gVentList.sentinel; p = p->prev) {
        if (p->on != 0) {
            ventUpdate(p);
        }
    }
}

/* One launcher's frame: run the duty cycle, and while it is on (and the game
 * clock is running) fire. BulletKind 8 only sheds particles; the rest take a
 * projectile from bulletNew, aim it -- through the platform's rotation if
 * the launcher rides one -- jitter it, and finish it by type. A launcher that
 * is off lets its sound decay.
 *
 * The ROM divides for the next span's index before it reads the current
 * span's length, which looks like a temporary and is not one: the three
 * statements in the obvious order, index advanced last, are what sched1 turns
 * into that (the same 368 words with or without a temporary, so there is
 * none). A zero-length "on" span restarts the cycle by calling this function
 * again, and returns without the tail call the other paths share. */
void ventUpdate(VentNode *n) {
    Vec3f dir;
    Vec3f pos;
    Bullet *b;
    Pcl *p;
    s32 i;

    if (n->timer > 0) {
        n->timer--;
        if (n->timer == 0) {
            if (n->firing != 0) {
                n->firing = 0;
                n->timer = n->offTimes[n->span];
            } else {
                if (n->sfx.handle == 0 && n->sfx.sound != 0) {
                    sfxSlotStart(&n->sfx, n->sfx.sound, 0x46, &n->sfxPos, n->sfx.pitch);
                }
                n->firing = 1;
                n->timer = n->onTimes[n->span];
                n->span = (n->span + 1) % n->numSpans;
                if (n->timer == 0) {
                    n->firing = 0;
                    n->timer = 1;
                    ventUpdate(n);
                    return;
                }
            }
        }
    }
    if (n->firing != 0 && gModeFrames != 0) {
        if (n->type == 8) {
            if (randInt(10) < 5) {
                dir = n->dir;
                dir.y += 1.0f;
                pos = n->pos;
                pos.x += randInt(10) - 5;
                pos.y += randInt(10) - 5;
                pos.z += randInt(10) - 5;
                pclSpawn(0x14, &pos, &dir, 0, 0);
            }
        } else {
            b = bulletNew(n->bulletKind);
            if (n->plat != NULL) {
                vec3RotateQuat(&b->act.vel, &n->dir, &n->plat->act.orient);
                vec3RotateQuat(&b->act.pos, &n->pos, &n->plat->act.orient);
                b->act.vel.x += n->plat->act.vel.x;
                b->act.vel.y += n->plat->act.vel.y;
                b->act.vel.z += n->plat->act.vel.z;
                b->act.pos.x += n->plat->act.pos.x;
                b->act.pos.y += n->plat->act.pos.y;
                b->act.pos.z += n->plat->act.pos.z;
            } else {
                b->act.pos = n->pos;
                b->act.vel = n->dir;
            }
            if (n->bulletKind != 0x12) {
                b->act.vel.x += (randInt(11) - 5) / 20.0f;
                b->act.vel.y += (randInt(11) - 5) / 20.0f;
                b->act.vel.z += (randInt(11) - 5) / 20.0f;
            }
            bulletSetup(b, 0, 0);
            if (n->bulletKind == 4 && gGameState[0].level == 0xF) {
                for (i = 0; i < 2; i++) {
                    b->sub[i].scaleX *= 2;
                    b->sub[i].scaleY *= 2;
                    b->sub[i].anim.desc.scaleStart *= 2;
                    b->sub[i].anim.desc.scaleEnd *= 2;
                }
            } else if (n->bulletKind == 0x18) {
                sfxPlayAt(0x1B, &b->act.pos, 0x64, 0x64);
                pclSpawn(0xF, &b->act.pos, &D_801ED3C4, 0, 0);
                for (i = 0; i < 5; i++) {
                    dir.x = b->act.vel.x / 2.0f + randInt(7) - 3.0f;
                    dir.y = b->act.vel.y / 2.0f + randInt(7) - 3.0f;
                    dir.z = b->act.vel.z / 2.0f + randInt(7) - 3.0f;
                    p = pclSpawn(0x10, &b->act.pos, &dir, 0, 0);
                    if (p != NULL) {
                        p->act.timer = 5;
                        p->act.beh->damping = 0.6f;
                        p->act.damping = 0.6f;
                    }
                }
            }
            bulletLink(b);
            n->sfxPos = b->act.pos;
            b->unk163 = 0xF;
            b->effect = 0xF;
        }
    } else if (n->sfx.handle != 0 && gGameState[0].level != 0xF) {
        n->sfx.level -= 5;
        if (n->sfx.level <= 0) {
            sfxSlotStop(&n->sfx);
        }
    }
    sfxSlotUpdate(&n->sfx);
}

/* The three searches below all take an s32 key even though the field is s16,
 * for the reason given on waterFind in src/game/water.c: an s16
 * parameter forces a sign-extending sll into the loop-guard branch's delay
 * slot and the beql degrades to beq. */
VentNode *ventFindNext(VentNode *n, s32 id) {
    VentNode *p;

    for (p = n->prev; p != &gVentList.sentinel; p = p->prev) {
        if (p->id == id) {
            return p;
        }
    }
    return NULL;
}

AmbSnd *ambSndFindNext(AmbSnd *n, s32 id) {
    AmbSnd *p;

    for (p = n->prev; p != &gAmbSnds.sentinel; p = p->prev) {
        if (p->unk4A == id) {
            return p;
        }
    }
    return NULL;
}

BuzzerNode *buzzerFindNext(BuzzerNode *n, s32 id) {
    BuzzerNode *p;

    for (p = n->prev; p != &gBuzzerList.sentinel; p = p->prev) {
        if (p->id == id) {
            return p;
        }
    }
    return NULL;
}

/* Arms the timed effect at 0x802AA708: a duration (halved, plus one, under
 * flag 4), the rate that carries a phase through cycles turns in that time, and
 * a start time back-dated so the phase begins at 3*pi/2. Does nothing while
 * gDemoMode is set.
 *
 * __inline and not static, as blurClear: it is open-coded at the end of
 * quakeStartAt. The three doubles are its own pool, at 4 mod 8, and are
 * written as the decimal literals they round from (2*pi and 3*pi to ten
 * figures); 2.0 really is pooled and divided by. */
__inline void quakeStart(s16 frames, s16 ampEnd, s16 ampStart, s16 cycles, s32 flags) {
    if (gDemoMode == 0) {
        if (flags & 4) {
            gQuake.timer = frames / 2 + 1;
        } else {
            gQuake.timer = frames;
        }
        gQuake.rate = gQuake.timer / (f32)(cycles * 6.283185308);
        gQuake.phase = gQuake.rate * 9.424777962 / 2.0 - gModeFrames;
        gQuake.unk06 = ampStart;
        gQuake.unk04 = ampEnd;
        gQuake.flags = flags;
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
 *  - the tail is quakeStart open-coded.
 *
 * This was one word short until tools/fixup_asm.py's pass 0a: `hi *= 5.0f`
 * lands in the delay slot of the first clamp's bc1t, the assembler hoists it,
 * and the ROM has the compare's nop ahead of it (0x801B9A80). */
void quakeStartAt(Vec3f *pos, s16 frames, f32 near, f32 far, s16 cycles, s32 flags) {
    f32 d;
    f32 lo;
    f32 hi;

    if (gDemoMode == 2) {
        return;
    }
    d = vec3Dist(gCamera.follow, pos);
    if (!(d < near) && gGameState[0].level != 0x26) {
        return;
    }
    lo = near - d;
    lo *= 0.2;
    lo = MIN(lo, 1000.0f);
    hi = far - d;
    hi *= 0.2;
    hi = MIN(hi, 1000.0f);
    if (gGameState[0].level == 0x26) {
        lo *= 5.0f;
        hi *= 5.0f;
        lo = MIN(MAX(lo, 50.0f), 800.0f);
        hi = MIN(MAX(hi, 25.0f), 400.0f);
    }
    if (gQuake.timer != 0 && !(gQuake.unk04 < d)) {
        return;
    }
    quakeStart(frames, lo, hi, cycles, flags);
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
 *  - randInt takes a SIGNED int in this object: `amp` reaches it through
 *    a bare trunc.w.s, where the u32 of its definition in src/game/maths.c
 *    makes cc1 expand the float-to-unsigned sequence (13 words longer);
 *  - a vector is indexed by a random axis through the address of its first
 *    member, the struct form being what every other file matches these same
 *    objects with. */
void quakeUpdate(void) {
    Vec3f v;
    f32 amp;
    f32 t;
    s32 axis;

    if (gQuake.timer > 0) {
        gQuake.timer--;
        t = (sineWave(gQuake.rate, gQuake.phase, gModeFrames) + 1.0) / 2.0;
        amp = t * gQuake.unk04 + (1.0f - t) * gQuake.unk06;
        if (gQuake.flags & 2) {
            vec3RotateAxis(&gViewUp, &gViewUpRest, sineWave(D_801F2118, gModeFrames, 0) * (D_801F211C * MIN(amp, 500.0f)) / 200.0f, 2);
            if (gQuake.flags & 8) {
                if (gQuake.timer & 1) {
                    gCamEye.pos.y += amp / (D_801F2110 * 2.0f);
                    gCamera.lookAt.pos.y += amp / (D_801F2110 * 2.0f);
                } else {
                    gCamEye.pos.y -= amp / (D_801F2110 * 2.0f);
                    gCamera.lookAt.pos.y -= amp / (D_801F2110 * 2.0f);
                }
            } else {
                if (randInt(10) < 5) {
                    (&gCamEye.vel.x)[randInt(3)] += amp / (D_801F2110 * 2.0f);
                } else {
                    (&gCamEye.vel.x)[randInt(3)] -= amp / (D_801F2110 * 2.0f);
                }
                if (randInt(10) < 5) {
                    (&gCamera.lookAt.pos.x)[randInt(3)] += amp / (D_801F2110 * 4.0f);
                } else {
                    (&gCamera.lookAt.pos.x)[randInt(3)] -= amp / (D_801F2110 * 4.0f);
                }
            }
        }
        amp = (randInt(amp) - amp / 2.0f) / D_801F2114;
        axis = randInt(2);
        if (axis == 1) {
            axis = 2;
        }
        if (gQuake.flags & 1) {
            if (gPlayerActor.col->unk188 != 0) {
                (&gPlayerActor.vel.x)[axis] += amp * 10.0f / gPlayerActor.beh->mass;
            }
            if (gBall.col->unk188 != 0) {
                (&gBall.vel.x)[axis] += amp * 10.0f / gBall.beh->mass;
            }
        }
    }
}

/* Offset and distance from `pos` to the actor; true when within `range`.
 *
 * __inline and not static: blastAt has it open-coded three times. Those
 * copies are also what decide how the result is spelled. `return *dist <=
 * range;` matches here just as well (44/44 either way), but inlined it builds
 * the flag in a scratch register and copies it, `bc1t` over a `li 1`/`li 0`
 * pair, where the ROM sets the caller's variable directly, `bc1f` over
 * `li 0`/`li 1`. */
__inline s32 actorWithin(Actor *a, Vec3f *pos, f32 range, Vec3f *d, f32 *dist) {
    d->x = a->pos.x - pos->x;
    d->y = a->pos.y - pos->y;
    d->z = a->pos.z - pos->z;
    *dist = sqrtf(d->x * d->x + d->y * d->y + d->z * d->z);
    if (*dist <= range) {
        return 1;
    }
    return 0;
}

/* A blast at `pos`. Every live enemy within pushRange except `skip` is told
 * (nmeKill); each of the two actors within pushRange is thrown away from
 * the centre in proportion to how far inside it is, with at least 8 of lift
 * up to 12, and each within hitRange takes the hit.
 *
 * What the ROM decided:
 *  - the three distance tests are actorWithin open-coded, so that function
 *    is __inline, and its result is `if (...) return 1; return 0;` -- see
 *    there;
 *  - the first actor's velocity is cleared through a pointer. Cleared as three
 *    members of gPlayerActor, the y store comes out as 4($s0) off the register
 *    the x store uses; the ROM has y and z absolute and only x through the
 *    register, which is what cse leaves of `v->y` when it knows what `v` is;
 *  - "in neither mode 8 nor 0x15" is `(a == 8 || a == 0x15) == 0`. Spelled `!(...)`, fold
 *    turns it into `a != 8 && a != 0x15` and the two sltiu/or/bnez become
 *    sltu/and/beqz. An inline predicate would do as well; the ROM does not
 *    say which. */
void blastAt(Vec3f *pos, f32 hitRange, f32 pushRange, Nme *skip, f32 maxSpeed, f32 force) {
    Vec3f d;
    f32 dist;
    s32 i;
    s32 hit;
    Vec3f *v;

    for (i = 0; i < gNmeCount; i++) {
        if (gNmes[i].actor.unk22 != 0 && &gNmes[i] != skip) {
            if (actorWithin(&gNmes[i].actor, pos, pushRange, &d, &dist)) {
                nmeKill(&gNmes[i]);
            }
        }
    }
    hit = actorWithin(&gPlayerActor, pos, hitRange, &d, &dist);
    if (dist < pushRange) {
        if ((gPlayerActor.stats->state == 8 || gPlayerActor.stats->state == 0x15) == 0 && gPlayer.deathTimer == 0) {
            playerSetState(2);
        }
        v = &gPlayerActor.vel;
        v->x = v->y = v->z = 0.0f;
        vec3AccScaled(v, &d, (pushRange - dist) * force);
        actorCapSpeed(&gPlayerActor, maxSpeed);
        if (gPlayerActor.vel.y < 12.0f) {
            gPlayerActor.vel.y = MIN(gPlayerActor.vel.y + 8.0f, 12.0f);
            actorCapSpeed(&gPlayerActor, maxSpeed);
        }
        if (gBall.owner == &gPlayerActor) {
            func_801B13CC();
        }
        if ((gPlayerActor.stats->state == 8 || gPlayerActor.stats->state == 0x15) == 0) {
            gPlayerActor.flags |= 0x1002000;
            gPlayerActor.targetRot.x = 1.5707964f;
            gPlayerActor.targetRot.y = angleWrap(atan2Table(gPlayerActor.vel.x, gPlayerActor.vel.z));
            gPlayerActor.col->unk188 = 0;
        }
    }
    if (hit) {
        if (gPlayerActor.stats->state == 8 || gPlayerActor.stats->state == 0x15) {
            playerDamage(0, 1);
        } else {
            playerDie(0);
        }
    }
    hit = actorWithin(&gBall, pos, hitRange, &d, &dist);
    if (dist < pushRange) {
        vec3AccScaled(&gBall.vel, &d, (pushRange - dist) * force);
        actorCapSpeed(&gBall, maxSpeed);
        if (gBall.vel.y < 12.0f) {
            gBall.vel.y = MIN(gBall.vel.y + 8.0f, 12.0f);
            actorCapSpeed(&gBall, maxSpeed);
        }
        gBall.col->unk188 = 0;
    }
    if (hit) {
        ballDestroy();
    }
}

/* Clears a trail: no segment visible, every vertex the template. __inline
 * and not static: it exists at its own address and is also open-coded in
 * blurAdd, where the template is read through four absolute loads
 * instead of the hoisted register it gets here. */
__inline void blurClear(BlurTrail *n) {
    s32 i;

    for (i = 0; i < 15; i++) {
        n->unk008[i].unk18 = 0;
        n->unk008[i].unk19 = 0;
    }
    for (i = 0; i < 30; i++) {
        n->unk1B0[0][i] = gBlurVtxTemplate;
        n->unk1B0[1][i] = gBlurVtxTemplate;
    }
}

/* Starts a trail at its first cross-section. */
void blurStart(BlurTrail *n, Vec3f *a, Vec3f *b, u8 alphaA, u8 alphaB, u8 fadeA, u8 fadeB) {
    n->unk575 = 0;
    n->unk576 = 0;
    n->unk571 = alphaA;
    n->unk572 = alphaB;
    n->unk573 = fadeA;
    n->unk574 = fadeB;
    n->unk008[n->unk575].unk00 = *a;
    n->unk008[n->unk575].unk0C = *b;
    n->unk008[n->unk575].unk18 = alphaA;
    n->unk008[n->unk575].unk19 = alphaB;
    n->unk575++;
}

/* Appends a cross-section at the ring's write index. */
void blurAddSeg(BlurTrail *n, Vec3f *a, Vec3f *b) {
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
static void blurFade(BlurTrail *n) {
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

/* The display-list macros blurDraw is written with. gSPVertex is the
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
 * 15 (blurStart, blurAddSeg and SEG wrap them), so at most fourteen
 * cross-sections and twenty-eight vertices are collected and `nv > 30` is
 * never true. It is in the ROM all the same (its 27-step loop tests at
 * 0x801BAE4C, `slti $v0,$a3,0x1B`). */
static void blurDraw(BlurTrail *n) {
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
            gSPVertex(gDisplayListHead++, &n->unk1B0[n->unk570][i], 30, 0);
            for (k = 0; k < 27; k += 2) {
                gSP2Triangles(gDisplayListHead++, k, k + 2, k + 1, 0, k + 1, k + 2, k + 3, 0);
            }
            i += 28;
            nv -= 28;
        } else {
            if (nv != 0) {
                gSPVertex(gDisplayListHead++, &n->unk1B0[n->unk570][i], nv, 0);
                i += nv;
                count = ((nv - 4) / 2 + 1) * 2;
                for (k = 0; k < count; k += 2) {
                    gSP2Triangles(gDisplayListHead++, k, k + 2, k + 1, 0, k + 1, k + 2, k + 3, 0);
                }
            }
            break;
        }
    }
    n->unk570 = 1 - n->unk570;
}

void blurListInit(void) {
    gBlurList.count = 0;
    gBlurList.sentinel.next = &gBlurList.sentinel;
    gBlurList.sentinel.prev = &gBlurList.sentinel;
}

/* Clears a trail and links it in. The head is read at the declaration: the
 * ROM loads it ahead of the open-coded blurClear. */
void blurAdd(BlurTrail *n) {
    BlurTrail *h = gBlurList.sentinel.prev;

    blurClear(n);
    n->unk577 = 0;
    n->next = h;
    n->prev = h->prev;
    h->prev->next = n;
    h->prev = n;
    gBlurList.count++;
}

/* __inline for the same reason as blurClear: blursUpdate has it
 * open-coded. */
__inline void blurRemove(BlurTrail *n) {
    if (n->prev != NULL) {
        n->next->prev = n->prev;
        n->prev->next = n->next;
        n->prev = NULL;
        gBlurList.count--;
    }
}

/* Draws every trail, behind one G_DL to the shared render state. */
void blursDraw(void) {
    BlurTrail *p;

    if (gBlurList.count != 0) {
        Gfx *g = gDisplayListHead++;

        g->w0 = 0x06000000;
        g->w1 = (u32)gBlurRenderDl;
        for (p = gBlurList.sentinel.prev; p != &gBlurList.sentinel; p = p->prev) {
            blurDraw(p);
        }
    }
}

/* Fades every trail, and unlinks one whose unk577 has run past 10 (0xFF marks
 * one that is still being fed). The unlink is blurRemove open-coded: written
 * out here instead, loop.c hoists the count's address into a fourth
 * callee-saved register and the function comes out a word long. */
void blursUpdate(void) {
    BlurTrail *p;
    BlurTrail *next;

    for (p = gBlurList.sentinel.prev; p != &gBlurList.sentinel; p = next) {
        next = p->prev;
        blurFade(p);
        if (p->unk577 != 0xFF && p->unk577 > 10) {
            blurRemove(p);
        }
    }
}

/* The emitter's frame: flash the screen while a lightning strike is still
 * counting down, then (while the emitter is on) roll for a new strike if it
 * is the stormy kind, and turn the accumulated rate into drops, unk02 of them
 * per 0x40 of unk08. Drops cycle through three sizes, gWeatherDropSize keeping the
 * place.
 *
 * What the ROM decided:
 *  - each pair of equal s16 stores is one chained assignment, upper member
 *    inner. Four plain statements reload the colour byte for the second store,
 *    and it is the chain's extra reference to 0x400 that gets that constant,
 *    alone of the three sizes, hoisted into $s3;
 *  - in the two smaller sizes the scale follows the stores. Scale first, and
 *    sched1 interleaves the second multiply ahead of the first store. */
void weatherUpdate(void) {
    ScreenDebris *s;
    s16 i;

    if ((gModeFrames & 1) && gWeather.unk0F != 0) {
        gWeather.unk0F--;
        if (randInt(10) & 1) {
            screenFadeSet(0xDC, 0xDC, 0xFF, 0xE6, -0x1E);
        } else {
            screenFadeSet(0, 0, 0, 0xE6, -0x1E);
        }
    }
    if (gWeather.unk04 == 0) {
        return;
    }
    if (gWeather.unk04 > 0) {
        gWeather.unk04--;
    }
    if (gWeather.kind == 2 && gWeather.unk0F == 0) {
        if (randInt(2000) < 5) {
            gWeather.unk0F = randInt(5) + 5;
            sfxPlay(0xF8, randInt(0x28) + 0x50, 0x80, randInt(0x38) + 0x64);
        }
    }
    gWeather.accum += gWeather.rate;
    while (gWeather.accum > 0x40) {
        for (i = 0; i < gWeather.perBatch; i++) {
            s = debrisSpawn(randInt(0x15E), 0, gWeather.unk10, gWeather.unk11, gWeather.kind, 0);
            if (s == NULL) {
                gWeather.accum %= 0x40;
                return;
            }
            if (gWeatherDropSize == 0) {
                s->scale = s->scaleTarget = 0x400;
                s->alpha = s->alphaTarget = gWeather.unk0C;
            }
            if (gWeatherDropSize == 1) {
                s->scale = s->scaleTarget = 0x300;
                s->alpha = s->alphaTarget = gWeather.unk0D;
                s->velX *= 0.75;
                s->velY *= 0.75;
            }
            if (gWeatherDropSize == 2) {
                s->scale = s->scaleTarget = 0x200;
                s->alpha = s->alphaTarget = gWeather.unk0E;
                s->velX *= 0.5;
                s->velY *= 0.5;
            }
            s->life = (s8)gWeather.life + randInt(2);
            gWeatherDropSize++;
            if (gWeatherDropSize == 3) {
                gWeatherDropSize = 0;
            }
        }
        gWeather.accum -= 0x40;
    }
}

/* Configures the emitter. The members are written in parameter order, which is
 * not address order. */
void weatherSet(s16 kind, s16 rate, s16 perBatch, u8 alphaLarge, u8 alphaMedium, u8 alphaSmall, s8 velX, s8 velY, u8 life, s16 timer) {
    gWeather.kind = kind;
    gWeather.rate = rate;
    gWeather.perBatch = perBatch;
    gWeather.unk0C = alphaLarge;
    gWeather.unk0D = alphaMedium;
    gWeather.unk0E = alphaSmall;
    gWeather.unk10 = velX;
    gWeather.unk11 = velY;
    gWeather.life = life;
    gWeather.unk04 = timer;
}

/* Spawns a type-0x15 particle in one of five colours and scales its two
 * sizes. The pair of 2147483648.0f the pool ends on are cc1's own, one per
 * float-to-u16 conversion. */
void colourPuffSpawn(Vec3f *pos, Vec3f *vel, f32 scale) {
    Pcl *p = pclSpawn(0x15, pos, vel, 0, 0);

    if (p != NULL) {
        u8 i = randInt(5);

        p->spr.r = gPuffColours[i][0];
        p->spr.g = gPuffColours[i][1];
        p->spr.b = gPuffColours[i][2];
        p->spr.scaleY = 0;
        p->spr.scaleX = 0;
        p->spr.anim.desc.scaleStart = p->spr.anim.desc.scaleStart * scale;
        p->spr.anim.desc.scaleEnd = p->spr.anim.desc.scaleEnd * scale;
    }
}
