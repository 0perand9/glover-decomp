#include "common.h"
#include "types.h"
#include "actor.h"
#include "anim.h"
#include "ball.h"
#include "bullet.h"
#include "camera.h"
#include "collect.h"
#include "collide.h"
#include "debug.h"
#include "draw.h"
#include "game.h"
#include "input.h"
#include "jalloc.h"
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
#include "savegame.h"
#include "screen.h"
#include "shadow.h"
#include "sound.h"
#include "texbank.h"
#include "text.h"
#include "wind.h"
#include "worldobj.h"

/* Object 0x80165340-0x801779BC, rodata run 29 (pair 0x80107710).  The largest
 * of the five objects carved out of the main1d blob -- 35 functions, 0x12680
 * bytes.  -O2, measured: no `addu $fp,$sp,$zero` anywhere in the object.
 *
 * Lower seam: FILL, eight bytes of ASCII "      0 " at 0x80165338, after
 * camFaceLookAt's jr $ra and its delay slot.  Upper seam: FILL, the one
 * non-zero word 0x00000300 at 0x801779BC.  Both are proofs; the derivation
 * and the rcsid-run partition behind them are in notes/MAIN1D_CARVE.md.
 */

/* 45 bytes per row.  The row scale is synthesized as (x*3)<<4 - (x*3), which
 * is how cc1 multiplies by 45; a 45-byte row is what makes arg0 the row. */
/* THIS OBJECT'S INITIALISED DATA: its .data, vram [0x801EEBD0,
 * 0x801EF47C), DEFINED here in the ROM's order (glover.yaml;
 * notes/DATA_HIGH_EXTENTS.md has the extent's evidence, notes/STITCH_FREE.md
 * the rules). The order of these lines is the layout; the three bytes at
 * 0x801EF42D and the two at 0x801EF472 are cc1's `.align 2` ahead of a
 * float. Defined here, ahead of everything, because the transition table
 * below is read by the first function. What no other file reads is static
 * (measured byte-identical, the unreferenced ones included).
 *
 * The motion-blur trail objects of the player's state handler (playerStateUpdate
 * allocates the first as "Blur"). */
static BlurTrail *sPlayerBlur = NULL;
static BlurTrail *sRideBlur = NULL;
/* The identity rotation. */
static Quat D_801EEBD8 = { 0.0f, 0.0f, 0.0f, 1.0f };
static f32 D_801EEBE8 = -0.4f;
static s32 sSoundCycle = 0;
/* UNKNOWN. Two zero bytes nothing in the ROM references; defined as bytes
 * because D_801EEBF2's address depends on them, the type is not known. */
static u8 D_801EEBF0[2] = { 0, 0 };
/* The sound and the range of a nmeAnimPassed test in playerStateUpdate. */
static s16 D_801EEBF2 = 257;
static s32 D_801EEBF4 = 275;
static f32 D_801EEBF8 = 7.0f;
static f32 D_801EEBFC = 7.0f;
static f32 D_801EEC00 = 8.0f;
static f32 D_801EEC04 = 10.0f;
/* UNKNOWN. Two words nothing references, 10.0f and 1.0f by their bytes,
 * defined as what the bytes say because D_801EEC10's address depends on
 * them (the D_801EC790 precedent in src/game/input.c). */
static f32 D_801EEC08 = 10.0f;
static f32 D_801EEC0C = 1.0f;
static u16 D_801EEC10 = 28;
static u16 D_801EEC12 = 48;
/* [0] is a reach two functions compare against (here and in
 * src/game/bullet.c); [1..10] the squash-and-stretch steps the player's
 * frame reads by gPlayer.unk510 (1..10). This file also reads [10] by a
 * name of its own, D_801EEC3C (an offset in
 * linker_scripts/hardcoded_syms.txt). Eleven: the next variable, read by
 * four objects, follows. include/player.h declares both. */
f32 D_801EEC14[11] = {
    10.0f, 0.07f, 0.082f, 0.09f, 0.082f, 0.07f,
    0.057f, 0.046f, 0.055f, 0.063f, 0.07f,
};
/* D_801EEC14[10] under the name this file reads it by (playerScaleSize). */
extern f32 D_801EEC3C;
f32 gPlayerSizeScale = 0.05f;
/* Which player state may follow which: row the current state, column the
 * next, 1 where the change is allowed (playerStateAllowed returns an element;
 * playerUpdate walks a row). 45 x 45 by the row stride (cc1's multiply by
 * 45) and the extent: 2025 bytes and the float pad end at 0x801EF430. */
static u8 sPlayerStateTable[45][45] = {
    /*  0 */ { 0, 1, 1, 1, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0, 1, 1, 0, 0, 0, 1, 0, 1, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0 },
    /*  1 */ { 1, 0, 1, 1, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0, 1, 1, 0, 0, 0, 1, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0 },
    /*  2 */ { 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 1, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0 },
    /*  3 */ { 0, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /*  4 */ { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /*  5 */ { 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /*  6 */ { 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /*  7 */ { 1, 1, 1, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0 },
    /*  8 */ { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /*  9 */ { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 10 */ { 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 11 */ { 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 12 */ { 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 13 */ { 1, 1, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 14 */ { 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 15 */ { 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 16 */ { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 17 */ { 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 18 */ { 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 19 */ { 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 20 */ { 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 21 */ { 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 22 */ { 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 23 */ { 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 24 */ { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 25 */ { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 26 */ { 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 27 */ { 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 28 */ { 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 29 */ { 1, 1, 1, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 30 */ { 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 31 */ { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 32 */ { 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 33 */ { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 34 */ { 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 35 */ { 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 36 */ { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 37 */ { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 1 },
    /* 38 */ { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0 },
    /* 39 */ { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0 },
    /* 40 */ { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 41 */ { 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 42 */ { 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 43 */ { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
    /* 44 */ { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
};
static f32 D_801EF430 = 2.0f;
static f32 D_801EF434 = 5.0f;
static f32 sCrawlDamping = 0.2f;
static f32 sLedgePull = 0.5f;
static f32 D_801EF440 = 0.0f;
/* include/player.h declares it. */
f32 D_801EF444 = 1.5f;
static f32 D_801EF448 = 1.0f;
static f32 D_801EF44C = 2.5f;
static f32 D_801EF450 = 2.0f;
static f32 D_801EF454 = 3.5f;
static f32 D_801EF458 = 2.0f;
/* The frames of a blend (gPlayer.unk504 counts them down). */
static s32 sBlendFrames = 20;
static f32 sLungePush = 0.0f;
/* The period of the hover bob (sineWave). */
static s32 sBobPeriod = 4;
static s32 D_801EF468 = 1;
static u8 sAimHighR = 0xFF;
static u8 sAimHighG = 0x80;
static u8 sAimHighB = 0x00;
static u8 sAimLongR = 0xFF;
static u8 sAimLongG = 0xFF;
static u8 sAimLongB = 0xFF;
/* include/player.h declares it. */
f32 D_801EF474 = 0.5f;
static f32 D_801EF478 = 10.0f;

/* THIS OBJECT'S UNINITIALISED GLOBALS: its .bss, vram [0x8028FBA0,
 * 0x802903BC), in the order include/player.h declares them (address
 * order; COMM_IN_ORDER keeps it). The player's state: a rotation, the shin
 * palettes and skins, a vector, the player record (Player, 0x5AC), the
 * power-up timers, the hold vectors and the bullet held, two tables of eight
 * vectors, two pointers and the player actor. Every gap is the global
 * ladder's (notes/DATA_HIGH_EXTENTS.md, which also has why the bases stay
 * where they are declared).
 * All of them stay global, even those only this file uses: the block needs
 * Player from include/player.h above it, and a static in it would need that
 * header below it (include/README.md, the .bss rule). The ROM shows
 * D_802901F0 is global: a static's alignment would put it at 0x802901EC
 * (notes/BSS_ALIGNMENT.md). */
Quat D_8028FBA0;
s32 *D_8028FBB0[2];
Texture *gGloveTex[2];
Vec3f D_8028FBC0;
f32 D_8028FBCC;
s32 gSavedContactCount;
Player gPlayer;
s32 gPlayerStats[25];
Vec3f D_802901F0;
s32 D_802901FC;
Vec3f gPlayerEdgePoint;
Bullet *D_8029020C;
Vec3f gSavedSpherePos[8];
Vec3f gSavedSphereOffset[8];
s32 *D_802902D0[2];
Actor gPlayerActor;

/* ---- playerStateUpdate: its types, the objects it touches, its prototypes ----
 * Only the members that function reads or writes are named.  Constructs that
 * are not recovered source are tagged ODDITY: and listed in its header.  The
 * objects it shares with other files are declared once, in
 * include/player.h; the per-file views of the record types below are the
 * repository-wide struct work (notes/reconcile/UNIFY_LOG.md). */


/* A platform is `Plat` (include/platform.h, which has the whole record and the
 * evidence that an actor sits at +0x80).  What this file adds to that: here
 * playerDrivePlats copies a vector into +0xD8 as one aggregate and adds to its
 * three floats, and playerStateUpdate reads the position at +0xB4, which are
 * that actor's unk58 and unk34.  The two views this file used to have (`Sub`,
 * with the float at +0x70, for ActCol.unk178, and an `Obj` of the list) were
 * one record: playerDrivePlats hands &D_802904D4 and an ActCol.unk178 entry to
 * the same search function. */
/* Plat.unk54 ("Plat_Rest"): this file reads and writes only the s16 at +2
 * (it used ActAnim for the pointee, whose s16 at +2 gave the same code).
 * src/game/platform.c and src/game/landload.c have more of the block. */

/* The nested list walked by cases 42 and 44: an outer list at gGaribGpList
 * whose nodes each carry an inner list (sentinel at +8, first element at
 * +0xC). */

/* A surface the object is in contact with: a plane (normal, then the
 * constant; case 34 evaluates n.p + d on both actors) and a kind byte.
 * vecXZCopy copies its first three floats as a Vec3f. */
typedef struct ObjPlane {
    /* 0x00 */ Vec3f n;     /* lwc1 0x0($v1) at 0x8016EBC8 */
    /* 0x0C */ f32  d;
    /* 0x10 */ Vec3f v[3];  /* its corners: playerFindEdge walks them with a
                                 * 12-byte stride, 0x10($a2) / 0x18($a2) */
    /* 0x34 */ u8   pad34[0x24];
    /* 0x58 */ f32  edgeLen[3];   /* one per edge, -1 for an edge that is not
                                 * tested (playerFindEdge, lwc1 0x58($t0)) */
    /* 0x64 */ u8   pad64[0x10];
    /* 0x74 */ u8   surf;
} Plane;

/* Every D_8029 03xx symbol this function touches is a member of this one
 * object, not a free-standing global -- 0x80290300 is flags, 0x8029030C is
 * unk034, 0x80290374 is unk09C, 0x802903AC is unk0D4. The ROM proves it:
 * at 0x801716F4 it holds &unk068 in $s0 and reaches the base as -0x68.
 * Offsets 0x028/0x034/0x09C/0x0D4/0x0D8 agree with the Actor already
 * recovered in src/game/levplat.c. */
/* Actor.unk0C8 and what hangs off it, as far as case 40 follows it.  The
 * names are src/game/draw.c's, which has the same +0xC step in its own
 * `ActSkel`; func_80145298, defined there, takes what +0x34 holds. */

/* The 0x1C-byte surface kinds a Plane's unk74 indexes, as
 * src/game/actor.c and src/game/input.c declare them. */

/* The object src/game/levplat.c calls `Aud` and bases at 0x8028FA00.  That
 * file shows 0x8028FA00, 0x8028FAF4, 0x8028FAF8 and 0x8028FB7C to be one
 * symbol; the ROM shows the symbol starts lower, at 0x8028F9C8:
 *
 *   - camUpdate holds &D_8028FAC0 in $a0 and reads 0x8028F9C8 as
 *     "lwc1 -0xF8($a0)" (0x80163588), so 0x8028F9C8 is inside it.
 *   - camInit zeroes 0xE4 bytes at 0x8028F9CC with memZero and
 *     hands the address to actorAllocParts (0x80162C1C..0x80162C34): an
 *     embedded actor record at +4, whose position (+0x34) is the
 *     0x8028FA00 the other file took for the start.
 *   - The same function has just done the same to 0x8028F8E0, a record that
 *     ends at 0x8028F9C4, and forms the two addresses separately (lui/addiu
 *     at 0x80162BE8 and again at 0x80162C1C) in one straight-line block.
 *     Had they shared a symbol cse would have derived the second from the
 *     first, as playerInit does for the records inside gPlayer.  So
 *     the lower record is another object and this one starts at or after
 *     its end, 0x8028F9C4.
 *
 * ODDITY: that leaves two candidates, 0x8028F9C4 and 0x8028F9C8.  It is
 * declared at 0x8028F9C8, the lowest address any instruction references;
 * nothing in .text touches 0x8028F9C4, so a first word there would be one
 * the ROM never uses.  The separation argument above is also an inference
 * from what cse would have done, not a measurement.
 *
 * The type is the shared `Camera` (include/camera.h, which has the members
 * and the same two-candidates statement about the base); this file's own
 * view of it, `Eye`, named the same members and is gone. */
extern Camera gCamera;


/* The 0x1C-byte save slot, as declared in src/game/game.c (matched). */

extern s16      D_801E7462;
extern s32      gContactCount;
extern s16      D_801F19B2;
/* The screen shake's record, as src/game/worldobj.c defines it; this file
 * reads its first word. */
extern ActBeh   D_801EE4D0;
extern ActBeh   D_801EEB10;
extern Pad   gPads[];
extern s32      D_80284DF0;
extern f32      D_8028F714;
extern f32      D_8028F718;
extern Plat     D_802904D4;
extern Texture *gTexBlastRing;
extern Vec3f     D_8029F398[];

s32 crcString(char *name);
void func_80145298(void *o, f32 t, s16 lo, s16 hi, f32 dt);
f32 atan2Table(f32 a, f32 b);
void quatSlerp(Quat *a, Quat *b, f32 t, Quat *out);
void quatTurnTowardLong(Quat *a, Quat *b, f32 t, Quat *out);
void quatFromYawAndNormal(Actor *a, Quat *out, Plane *pl);
void quatTurnToward(Quat *a, Quat *b, f32 c, Quat *d);
void quatToAxisAngle(Quat *a, Quat *b);
void vec3RotateAxisAngle(Vec3f *a, Vec3f *b, Quat *c);
MdlNode *mdlFindNode(MdlNode *root, s32 key);
void powerUpEnd(s32 arg0);
void gainLife(void);
void nmeUniqueModel(Actor *o, s32 idx);
void footprintStep(s32 a);
s32 ballPlayerOnTop(void);
f32 findFloor(Vec3f *pos, Plane **pl, Plat **plat, struct ActCol *col);
void actorCollideWorld(Actor *a);
void platCarry(Vec3f *arg0, Vec3f *arg1, Vec3f *arg2, Vec3f *arg3, Vec3f *arg4, Quat *arg5, u8 arg6, s32 arg7, Plat *arg8, Plat *arg9);
void actorSquash(Actor *a, Vec3f *dir, f32 arg2, f32 arg3);
/* The 0x58-byte light node of src/game/light.c (`Node` there). */
void lightSet(LightNode *n, u8 r, u8 g, u8 b, u8 r2, u8 g2, u8 b2, f32 u, f32 v, f32 rate);
void lightAdd(LightNode *n);
void actorRoll(Actor *a, f32 b, f32 c);
void func_801B182C(void);
void actorTopPlane(Actor *a, Plane **best, s32 *bestIdx);
void pclRing(Vec3f *a, s32 b, f32 c);
void blurStart(void *a, Vec3f *b, Vec3f *c, u8 arg3, u8 arg4, u8 arg5, u8 arg6);
void blurAddSeg(void *a, Vec3f *b, Vec3f *c);
void blurAdd(void *a);
void blurRemove(BlurTrail *n);
f32 sqrtf(f32);
int abs(int x);
s32 sprintf(void *buf, void *fmt, ...);

/* This file's own functions, in the order it defines them. */
static s32 playerCanEnterState(s32 state);
static void playerCatapultUpdate(void);
static s32 playerFindEdge(Actor *a, Plane *pl);
static void playerDrivePlats(void);
static s32 playerBallInReach(void);
static void playerCompanionsUpdate(void);
static void playerThrowHigh(Actor *a);
static void playerThrowLong(Actor *a);
static void playerMakeBallCopy(void);
static void playerCheckSlide(Plane *pl);
static void playerRideUpdate(void);
static void playerLetGo(void);
static void playerGloveChangeUpdate(void);
static s32 playerOnBouncyPlat(void);
static void playerMakeFootprint(void);
static void playerFootprintUpdate(void);
static s32 playerCanTakeBall(void);
static void playerThoughtBubble(void *widget);
static void playerFootsteps(void);
static void func_80177888(Vec3f *a);
static void playerSoundCycle(void);

/* The textbook pair, as screen.c / objbank.c already define it.
 * MIN(MAX(lo, x), hi) is the ROM's clamp shape (test x<lo, test x<hi, RE-test
 * x<lo): the outer condition is `(x<lo ? lo : x) < hi`, and the inner
 * conditional is expanded twice. */
/* Which side of plane `pl` the point at `v` is on: the plane's normal dotted
 * with it, plus the plane's constant.  `v` is an address, as the shared
 * vector macros take theirs (playerCanTakeBall's comment has the ROM's reason). */
#define PLANE_SIDE(pl, v) ((v)->x * (pl)->n.x + (v)->y * (pl)->n.y + (v)->z * (pl)->n.z + (pl)->d)

#ifndef ABS
#define ABS(x) ((x) > 0.0f ? (x) : -(x))
#endif
#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif
#ifndef MAX
#define MAX(a, b) ((a) > (b) ? (a) : (b))
#endif

/* The head of this object's .rodata run (rcsid run 29, ROM 0x8710..0x9570): the unreferenced "$Revision:"
 * pair every source file in this ROM emits, written as the two `#ident`
 * lines it came from. cc1 puts them at the head of .rdata, unlabelled and
 * unaligned: 0x24 bytes, the ROM's (src/game/input.c has the measurement,
 * notes/STITCH_FREE.md the recipe). They have to stay ahead of everything in
 * this file that emits rodata. Until this was done the pair was a GLOBAL_ASM
 * pragma for D_80107710. That pragma
 * also carried the zero word behind the pair, which 8-aligns playerCanEnterState's
 * jump table; the table's own `.align 3` gives it now. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

static u8 playerStateAllowed(s32 from, s32 to) {
    return sPlayerStateTable[from][to];
}

/* playerCanEnterState -- may the player go to state `state` now?
 *
 * WHAT IT DOES  playerUpdate walks the current state's row of sPlayerStateTable
 *           and asks this about each state the row allows; a 1 is followed
 *           by playerSetState(state).  One case per target state, each a
 *           list of conditions on the pad (stick deflection unk004 and
 *           heading unk008, buttons held unk01A[], pressed unk036[], and the
 *           hold and release counts unk070[] / unk0E0[]), on gControlMode, on
 *           the player (ground contact unk188, flags unk28, the state it is
 *           in and how long, unk12) and on the ball.  A few cases act as
 *           well as answer: 9 drops the player to the ball's height and
 *           plays a sound, 14 sets unk08, 24 and 25 turn the player and
 *           record the plane and platform found (unk4BC/unk4D4, unk4D0),
 *           29 counts frames against a wall in wallFrames, 32 copies
 *           gPlayerStats[PSTAT_POTION] on, 42 clears unk564.  Case 3 asks about state
 *           0x14 by calling itself.  Case 25 moves the probe actor unk114
 *           18 units ahead, collides it (actorPlaceSpheres, actorCollideWorld) with
 *           the collision scratch gSphereOffset / gSpherePos / gContactCount
 *           saved and restored around the second call, and refuses if any
 *           plane the probe touched lies between it and the player.
 *
 * WHAT THE ROM DECIDED
 *  - a failed condition is `break`, not `return 0`.  The two compile alike
 *    once jump2 has merged them, except where cse sees the difference: case
 *    0 loads the state once and compares $v1 with 0x29 and then 0x13
 *    (0x80165408..0x8016542C), which is cse following the branch around a
 *    block that falls through.  With `return 0` in those two tests the
 *    block ends in a jump and the second test reloads (2217 words for
 *    2214); with every `break` a `return 0` the function is 2215 words and
 *    2196 of 2214 align.  Case 16 with its one `return 0` is 2211: the
 *    tail merges into case 39's.  The `return 0`s that remain are inside
 *    loops (0x8016584C, and L801675C0 which restores the heading first).
 *  - case 15's height difference and case 25's saved heading are one
 *    variable, `f`: both are in $f20, and case 15's does not live across a
 *    call.  Kept in `d` with findFloor's result it is $f6 and the three
 *    of case 25 rotate (2198/2214).
 *  - cases 27 and 29 wrap their body in `if (unk004 != 0.0f) {`.  As a
 *    guard (`== 0.0f` and break) the constant 1 of the next test is loaded
 *    after gControlMode and not in the branch's slot (2215 words).
 *  - case 42's first condition is the positive one, the rest nested in it:
 *    `or` of the two equalities, `bnez` (0x801674F4..0x80167508).  Written
 *    as the negation with a break it is `and` of two inequalities and
 *    `beqz` (2210/2214).
 *  - case 19 is two ifs: the call's result goes to the shared tail at
 *    0x801675B0, the first two conditions return directly.  One condition
 *    of three is 2216 words.
 *  - case 2's last test matches either way round (`!= 0x12` return 1, or
 *    `== 0x12` break and return 1).
 *  - Player.unk15 is signed (lb at 0x80165D28), wallFrames and unk532 are s16
 *    (0x80167138, 0x80165A58); the platform's unk014 is a flag word
 *    (0x200 tested at 0x801666BC and 0x8016693C).
 *  - randInt is not called.  The platform's +0x54 pointee is not
 *    read.
 */
static s32 playerCanEnterState(s32 state) {
    Vec3f v;
    Vec3f pos;
    Vec3f off;
    Vec3f dir;
    Plane *pl = NULL;
    Plat *plat;
    s32 i;
    f32 d;
    f32 f;

    VSUB(&v, &gPlayerActor.pos, &gPlayerActor.prevPos);
    switch (state) {
    case PLAYER_STATE_IDLE:
        if (gPlayerActor.stats->state == 0x29 && gPlayerActor.owner != NULL) {
            break;
        }
        if (gPlayerActor.stats->state == PLAYER_STATE_POUND_LAND && ballPlayerOnTop() != 0) {
            break;
        }
        if (gPlayerActor.stats->state == PLAYER_STATE_CAST) {
            return 1;
        }
        if (gPads[gPadPort].stickMag == 0.0f) {
            if (gControlMode != 1) {
                break;
            }
            if (gPlayerActor.stats->unk09 != 0 && !(gPlayerActor.flags & 0x200000) &&
                (gPlayerActor.col->unk188 != 0 || (gPlayerActor.flags & 0x1000))) {
                if (VEC_LEN_XZ(&v) < 1.0f) {
                    return 1;
                }
            }
            if (gPlayerActor.stats->state == PLAYER_STATE_PUSH || gPlayerActor.stats->state == PLAYER_STATE_POUND_LAND) {
                return 1;
            }
            if (gPlayerActor.stats->state == PLAYER_STATE_SLIDE &&
                (gPlayerActor.col->unk188 != 0 || (gPlayerActor.flags & 0x1000))) {
                if (VEC_LEN_XZ(&v) < 1.5) {
                    return 1;
                }
                if (gQuake.timer != 0) {
                    return 1;
                }
            }
            if (VEC_LEN_XZ(&v) < 0.3 || gQuake.timer != 0) {
                if (gPlayerActor.col->unk188 != 0 || (gPlayerActor.flags & 0x1000)) {
                    if (gPlayerActor.stats->state != 9) {
                        return 1;
                    }
                    if (gPlayerActor.stats->prevState != PLAYER_STATE_ON_BALL && gPlayerActor.stats->prevState != PLAYER_STATE_RIDE) {
                        return 1;
                    }
                }
            }
        }
        break;
    case PLAYER_STATE_WALK:
        if (gPads[gPadPort].stickMag > 5.0f) {
            if (gControlMode != 1) {
                break;
            }
            if (!(gPlayerActor.flags & 0x1000) && gPlayerActor.col->unk188 == 0) {
                break;
            }
            if (gPlayerActor.stats->state == 0x29 && gPlayerActor.owner != NULL) {
                break;
            }
            if (gPlayerActor.stats->state == PLAYER_STATE_SLIDE && gPlayerActor.col->unk188 != 0 && gPlayerActor.speed < 0.25) {
                return 1;
            }
            if (gPlayerActor.stats->state != PLAYER_STATE_PUSH) {
                return 1;
            }
            v = gPlayer.unk4A8;
            vec3Normalize(&v);
            for (i = 0; i < 4; i++) {
                if (gPlayerActor.col->planes[i] != NULL && gPlayerActor.col->planes[i]->n.y < 0.5 &&
                    v.x * gPlayerActor.col->planes[i]->n.x + v.z * gPlayerActor.col->planes[i]->n.z <
                        -0.7) {
                    return 0;
                }
            }
            return 1;
        }
        break;
    case PLAYER_STATE_AIR:
        if (gPlayerActor.stats->state == PLAYER_STATE_POUND && ballPlayerOnTop() != 0) {
            return 1;
        }
        if (gPads[gPadPort].down[PAD_A] != 0) {
            if (gControlMode != 1) {
                break;
            }
            if (gPlayerActor.col->unk188 == 0 && gPlayerActor.stats->state != PLAYER_STATE_ON_BALL) {
                break;
            }
            if (gPlayerActor.flags & 0x8000) {
                break;
            }
            if (gPlayerActor.stats->state != PLAYER_STATE_POUND) {
                return 1;
            }
        }
        break;
    case PLAYER_STATE_BALL:
        if (D_801EFCFC != 0) {
            break;
        }
        if (gBallState.lostTimer != 0) {
            break;
        }
        if (gPlayerActor.stats->state == PLAYER_STATE_POUND_LAND && playerCanEnterState(PLAYER_STATE_ON_BALL) != 0) {
            break;
        }
        if (gPlayerActor.flags & 0x8000) {
            break;
        }
        if (gPlayerStats[19] != 0) {
            break;
        }
        if (gBall.stats->warpTimer > 0) {
            break;
        }
        if (gPlayerActor.stats->warpTimer > 0) {
            break;
        }
        if (gPlayer.unk504 != 0) {
            break;
        }
        if (gPlayerActor.stats->state == 0xF) {
            return 1;
        }
        if (gBall.owner != NULL) {
            break;
        }
        if (ABS(gPlayerActor.pos.y - gBall.pos.y) <= gPlayerActor.radius + gBall.radius) {
            if (gPlayer.unk532 != 0) {
                return 1;
            }
        }
        break;
    case PLAYER_STATE_AIM_HIGH:
        if (gPads[gPadPort].down[PAD_B] == 0) {
            break;
        }
        if (gPads[gPadPort].stateFrames[PAD_B] < 5) {
            break;
        }
        if (gControlMode != 1) {
            break;
        }
        if (ABS(gPlayerActor.pos.y - gBall.pos.y) < gBall.radius * 5.0f) {
            return 1;
        }
        break;
    case 12:
        if (gPads[gPadPort].pressed[PAD_Z] != 0 && gControlMode == 1) {
            return 1;
        }
        break;
    case PLAYER_STATE_THROW_HIGH:
        if (gPlayerActor.stats->prevState == 0x1F) {
            break;
        }
        if (gPads[gPadPort].down[PAD_B] == 0 && gControlMode == 1) {
            return 1;
        }
        break;
    case PLAYER_STATE_SKID:
        if (gPlayerActor.flags & 0x8000) {
            break;
        }
        if (gPlayerActor.stats->state == PLAYER_STATE_IDLE) {
            if (gPads[gPadPort].stickMag < 5.0f) {
                if (gControlMode != 1) {
                    break;
                }
                if (gPlayerActor.col->planes[0] == NULL) {
                    break;
                }
                if (gPlayerActor.col->planes[0]->n.y <=
                    1.0f - (1.0f - gPlayerActor.beh->slopeLimit) / gSurfTypes[gPlayerActor.col->planes[0]->surf].slopeDiv) {
                    if (VEC_LEN_XZ(&gPlayerActor.vel) > 0.6) {
                        return 1;
                    }
                }
            }
            break;
        }
        if (gPads[gPadPort].stickMag < 5.0f && gControlMode == 1 &&
            ((gPlayer.gaitPrev == 2 && gPlayer.stateFrames > 10) ||
             (gPlayerActor.col->planes[0] != NULL &&
              gSurfTypes[gPlayerActor.col->planes[0]->surf].slip > 1.0f && VEC_LEN_XZ(&gPlayerActor.vel) > 1.5))) {
            if (gPlayerActor.col->unk188 != 0) {
                return 1;
            }
            break;
        }
        if (gPlayerActor.col->unk188 != 0) {
            if (gControlMode != 1) {
                break;
            }
            if (gPlayerActor.stats->state != PLAYER_STATE_WALK) {
                break;
            }
            if (gPlayer.stateFrames < 3) {
                break;
            }
            if (angleDist(gPads[gPadPort].stickAngle3, gPads[gPadPort].stickAngle) > 2.5) {
                if (VEC_LEN_XZ(&gPlayerActor.vel) > 3.0) {
                    return 1;
                }
            }
        }
        break;
    case PLAYER_STATE_CRAWL:
        if (gPads[gPadPort].stickMag != 0.0f) {
            if (gControlMode != 1) {
                break;
            }
            if (gPlayer.stateFrames >= 5) {
                return 1;
            }
        }
        break;
    case PLAYER_STATE_CROUCH:
        if (gPlayerActor.col->unk188 != 0 && gPads[gPadPort].down[PAD_Z] != 0 && gControlMode == 1 &&
            !(gPlayerActor.flags & 0x8000) && gPads[gPadPort].stateFrames[PAD_Z] == 4 && gPlayerActor.stats->state != PLAYER_STATE_CRAWL) {
            return 1;
        }
        if (gPlayerActor.stats->state == PLAYER_STATE_CRAWL && gPads[gPadPort].stickMag == 0.0f && gControlMode == 1) {
            return 1;
        }
        break;
    case PLAYER_STATE_CROUCH_END:
        if (gPads[gPadPort].down[PAD_Z] == 0 && gControlMode == 1 && gPlayer.inputLock == 0) {
            return 1;
        }
        if (gPlayerActor.col->unk188 == 0 && gPlayerActor.stats->state == PLAYER_STATE_CROUCH) {
            return 1;
        }
        break;
    case PLAYER_STATE_AIM_LONG:
        if (gPads[gPadPort].down[PAD_A] != 0) {
            if (gControlMode != 1) {
                break;
            }
            if (gPads[gPadPort].stateFrames[PAD_A] >= 3) {
                return 1;
            }
        }
        break;
    case PLAYER_STATE_THROW_LONG:
        if (gPads[gPadPort].down[PAD_A] == 0 && gControlMode == 1) {
            return 1;
        }
        break;
    case 9:
        if (gPads[gPadPort].pressed[PAD_Z] != 0) {
            if (gControlMode != 1) {
                break;
            }
            if ((gPlayerStats[13] != 0 || gPlayerStats[14] != 0) && gPlayerStats[9] == 0) {
                gPlayerActor.pos.y = gBall.pos.y;
            }
            sfxPlayAt(0xA8, &gPlayerActor.pos, 0x64, 0x80);
            return 1;
        }
        break;
    case 13:
        if (gPlayer.fallFrames >= 3) {
            return 1;
        }
        break;
    case 14:
        if ((gControlMode == 2 && gPads[gPadPort].down[PAD_A] == 0 && gPads[gPadPort].sincePressed[PAD_A] < 6) ||
            (gPads[gPadPort].down[PAD_B] == 0 && gControlMode != 0 && gPads[gPadPort].sincePressed[PAD_B] < 6)) {
            gPlayer.unk08 = 1;
            return 1;
        }
        break;
    case 15:
        if (gPlayerActor.stats->state == 0xE && gPlayer.stateFrames < 2) {
            break;
        }
        f = gPlayerActor.pos.y - gBall.pos.y;
        if (f < gBall.col->spheres[0].unk18 - 9.0 + 5.0 &&
            gBall.shadow->groundDist < gBall.col->spheres[0].unk18 - 9.0 + 20.0 && gBall.vel.y < 0.0f) {
            return 1;
        }
        if (f < gBall.col->spheres[0].unk18 - 9.0 + 5.0 && gBall.stats->unk09 != 0 &&
            gBall.vel.y < 0.0f) {
            return 1;
        }
        if (gBall.shadow->groundDist < D_801EF434 && gBall.vel.y > 0.0f && gBall.vel.y < D_801EF430) {
            return 1;
        }
        break;
    case 16:
        if (gPads[gPadPort].down[PAD_A] != 0) {
            if (gControlMode != 1) {
                break;
            }
            if (gPlayerActor.pos.y - gBall.pos.y < gBall.radius * 1.5) {
                return 1;
            }
        }
        break;
    case PLAYER_STATE_LAND:
        if (gPlayerActor.col->unk188 == 1 || (gPlayerActor.flags & 0x1000)) {
            if (gPlayer.stateFrames < 2) {
                break;
            }
            if (gPlayer.catapult == NULL) {
                return 1;
            }
        }
        break;
    case PLAYER_STATE_POUND:
        if (gPads[gPadPort].pressed[PAD_Z] != 0) {
            if (gControlMode != 1) {
                break;
            }
            if (gPlayerActor.vel.y > -9.0f) {
                return 1;
            }
        }
        break;
    case PLAYER_STATE_POUND_LAND:
        if (gPlayerActor.col->unk188 == 1 || (gPlayerActor.flags & 0x1000)) {
            return 1;
        }
        if (ballPlayerOnTop() != 0) {
            return 1;
        }
        break;
    case PLAYER_STATE_ON_BALL:
        if (ballPlayerOnTop() != 0) {
            return 1;
        }
        break;
    case PLAYER_STATE_LUNGE:
        if (gPlayerActor.col->unk188 == 0) {
            break;
        }
        if (gPads[gPadPort].down[PAD_Z] != 0) {
            break;
        }
        if (gControlMode != 1) {
            break;
        }
        if (gPads[gPadPort].sincePressed[PAD_Z] > 0 && gPads[gPadPort].sincePressed[PAD_Z] < 6) {
            if (!(gPlayerActor.flags & 0x8000)) {
                return 1;
            }
        }
        break;
    case PLAYER_STATE_EDGE_HANG:
        if (gPlayerActor.col->unk188 == 0) {
            break;
        }
        if (gPlayerActor.col->plats[0] != NULL && (gPlayerActor.col->plats[0]->flags & 0x200)) {
            break;
        }
        if (gPlayerActor.flags & 0x8000) {
            break;
        }
        if (gPlayerActor.speed > 0.0f) {
            if ((gPlayerActor.speed < 3.0 && gPads[gPadPort].stickMag < 50.0f) || gPlayerActor.stats->state == PLAYER_STATE_SKID) {
                if (gControlMode != 1) {
                    break;
                }
                d = findFloor(&gPlayer.unk030.pos, &pl, &plat, NULL);
                if (gPlayerActor.shadow->ground == NULL) {
                    break;
                }
                if (gPlayerActor.shadow->ground->n.y > 0.92) {
                    if (d - gPlayerActor.shadow->groundDist > 30.0f || d < 0.0f) {
                        if (playerFindEdge(&gPlayer.unk030, gPlayerActor.shadow->ground) != 0) {
                            gPlayerActor.targetRot.y = gPlayerActor.rot.y = angleWrap(gPlayerActor.rot.y + 3.141592654);
                            gPlayer.unk4BC = gPlayerActor.col->plats[0];
                            gPlayer.unk4D4[0] = gPlayerActor.shadow->ground;
                            return 1;
                        }
                    }
                }
            }
        }
        break;
    case PLAYER_STATE_LEDGE_GRAB:
        if (gPlayerActor.col->unk188 != 0 && !(gPlayerActor.col->unk18A & 2)) {
            break;
        }
        if (gPlayerActor.flags & 0x8000) {
            break;
        }
        if (gPlayerActor.shadow->groundDist > 45.0f || gPlayerActor.shadow->groundDist < 0.0f) {
            d = findFloor(&gPlayer.probe.pos, &pl, &plat, NULL);
            if (pl != NULL && !(plat != NULL && (plat->flags & 0x200)) && pl->n.y > 0.92 &&
                (d < 12.0 && d > 0.0f)) {
                f = gPlayerActor.rot.y;
                gPlayer.ledgeDepth = d;
                if (playerFindEdge(&gPlayer.probe, pl) == 0) {
                    break;
                }
                off.x = 0.0f;
                off.z = 18.0f;
                off.y = D_801EEB68;
                vec3RotateY(&off, &off, f);
                VADD(&gPlayer.probe.pos, &gPlayerActor.pos, &off);
                pos = gPlayer.probe.pos;
                gPlayer.probe.prevPos = gPlayerActor.pos;
                actorPlaceSpheres(&gPlayer.probe);
                gSavedContactCount = gContactCount;
                for (i = 0; i < 8; i++) {
                    gSavedSphereOffset[i] = gSphereOffset[i];
                    gSavedSpherePos[i] = gSpherePos[i];
                }
                actorCollideWorld(&gPlayer.probe);
                gCollideRecordOnly = 0;
                for (i = 0; i < 8; i++) {
                    gSphereOffset[i] = gSavedSphereOffset[i];
                    gSpherePos[i] = gSavedSpherePos[i];
                }
                gPlayer.probe.pos = pos;
                gContactCount = gSavedContactCount;
                /* UNINITIALISED READ, the ROM's own: `dir` is written only when
                 * the probe's first plane is there.  With unk000[0] NULL and a
                 * later one set, `bnez $s1` at 0x80166BE8 skips the stores at
                 * 0x80166BFC..0x80166C04, 0x80166C24 and 0x80166C34, and
                 * vecXZAdd is handed &dir (0x80166C50) and reads it.
                 * Computed ahead of the loop instead the function is 2206
                 * words for 2214; inside the plane test but not under
                 * `i == 0` it is 2216. */
                for (i = 0; i < 4; i++) {
                    if (gPlayer.probe.col->planes[i] != NULL) {
                        if (i == 0) {
                            dir = off;
                            vecXZNormalize(&dir);
                            dir.x = dir.x * gPlayer.probe.col->spheres[0].unk18;
                            dir.z = dir.z * gPlayer.probe.col->spheres[0].unk18;
                        }
                        pl = gPlayer.probe.col->planes[i];
                        vecXZAdd(&off, &gPlayer.probe.pos, &dir);
                        off.y = gPlayer.probe.pos.y;
                        if (PLANE_SIDE(pl, &off) * PLANE_SIDE(pl, &gPlayerActor.pos) < 0.0f) {
                            gPlayerActor.rot.y = gPlayerActor.targetRot.y = f;
                            return 0;
                        }
                    }
                }
                gPlayer.unk4D0 = plat;
                return 1;
            }
            gPlayer.ledgeDepth = -1.0f;
        }
        break;
    case PLAYER_STATE_LEDGE_CLIMB:
        if (gPads[gPadPort].pressed[PAD_A] != 0 && gControlMode == 1) {
            return 1;
        }
        if (gPads[gPadPort].stickMag != 0.0f) {
            if (gControlMode != 1) {
                break;
            }
            if (angleDist(gPlayerActor.rot.y,
                              angleWrap(-gPads[gPadPort].stickAngle + 3.141592654 + gCamEye.rot.y)) >
                1.570796327) {
                return 1;
            }
        }
        break;
    case PLAYER_STATE_EDGE_CLIMB:
        if (gPads[gPadPort].pressed[PAD_A] != 0 && gControlMode == 1) {
            return 1;
        }
        if (gPads[gPadPort].stickMag != 0.0f) {
            if (gControlMode != 1) {
                break;
            }
            if (gPlayerActor.stats->state != PLAYER_STATE_EDGE_HANG) {
                break;
            }
            if (angleDist(gPlayerActor.rot.y,
                              angleWrap(-gPads[gPadPort].stickAngle + gCamEye.rot.y)) > 1.570796327) {
                return 1;
            }
        }
        break;
    case PLAYER_STATE_LEDGE_DROP:
        if (gPads[gPadPort].pressed[PAD_Z] != 0) {
            return 1;
        }
        if (gPads[gPadPort].stickMag != 0.0f) {
            if (gControlMode != 1) {
                break;
            }
            if (gPlayerActor.stats->state == PLAYER_STATE_EDGE_HANG) {
                if (angleDist(gPlayerActor.rot.y,
                                  angleWrap(-gPads[gPadPort].stickAngle + gCamEye.rot.y)) < 1.570796327) {
                    return 1;
                }
            } else {
                if (angleDist(gPlayerActor.rot.y,
                                  angleWrap(-gPads[gPadPort].stickAngle + 3.141592654 +
                                                gCamEye.rot.y)) < 1.570796327) {
                    return 1;
                }
            }
        }
        break;
    case PLAYER_STATE_PUSH:
        if (gPads[gPadPort].stickMag != 0.0f) {
            if (gControlMode != 1) {
                break;
            }
            if (gPlayerActor.col->unk188 == 0) {
                break;
            }
            if (gPlayerActor.flags & 0x8000) {
                break;
            }
            v = gPlayer.unk4A8;
            vec3Normalize(&v);
            for (i = 0; i < 4; i++) {
                if (gPlayerActor.col->planes[i] != NULL && gPlayerActor.col->planes[i]->n.y < 0.5 &&
                    v.x * gPlayerActor.col->planes[i]->n.x + v.z * gPlayerActor.col->planes[i]->n.z <
                        -0.7) {
                    if (gPlayer.wallFrames++ < 3) {
                        break;
                    }
                    gPlayerActor.targetRot.x = atan2Table(gPlayerActor.col->planes[i]->n.y,
                                                       VEC_LEN_XZ(&gPlayerActor.col->planes[i]->n));
                    return 1;
                }
            }
            if (i >= 4) {
                gPlayer.wallFrames = 0;
            }
        }
        break;
    case 30:
        if (gPads[gPadPort].down[PAD_A] != 0) {
            break;
        }
        if (gControlMode != 1) {
            break;
        }
        if (gPads[gPadPort].sincePressed[PAD_A] < 4) {
            return 1;
        }
        break;
    case 31:
        if (playerBallInReach() != 0) {
            return 1;
        }
        break;
    case PLAYER_STATE_CAST:
        if (gPlayer.unk04 != 0) {
            break;
        }
        if (gPads[gPadPort].down[PAD_R] != 0) {
            if (gControlMode != 1) {
                break;
            }
            if (gPlayerStats[PSTAT_POTION] == 0xF && !(gCheatsOn & 1) && D_801E7464 == 0) {
                break;
            }
            gPlayerStats[24] = gPlayerStats[PSTAT_CAST] = gPlayerStats[PSTAT_POTION];
            return 1;
        }
        break;
    case PLAYER_STATE_TAKE_BALL:
        if (gPads[gPadPort].pressed[PAD_B] != 0 ||
            (gPads[gPadPort].down[PAD_B] != 0 && gPlayerActor.stats->state == PLAYER_STATE_LOCATE && gPlayer.unk564 == 0)) {
            if (gControlMode != 1) {
                break;
            }
            if (gPlayerActor.flags & 0x8000) {
                break;
            }
            if (playerCanTakeBall() != 0) {
                return 1;
            }
        }
        break;
    case 37:
        if (gPlayerActor.col->unk188 != 0 ||
            (gPlayerActor.col->planes[0] != NULL && gPlayerActor.col->planes[0]->n.y > 0.0f)) {
            if (gPlayerActor.stats->state != 0x27) {
                return 1;
            }
            if (gPlayer.hopCount >= 2) {
                return 1;
            }
        }
        break;
    case 38:
        if (gPads[gPadPort].down[PAD_A] != 0) {
            if (gControlMode != 1) {
                break;
            }
            if (gPlayerActor.col->unk188 == 0) {
                break;
            }
            if (angleDist(gPlayerActor.rot.y, gPlayerActor.targetRot.y) < 0.1) {
                return 1;
            }
        }
        break;
    case 39:
        if (gControlMode != 1) {
            break;
        }
        if (gPads[gPadPort].down[PAD_B] == 0) {
            break;
        }
        if (gPlayerActor.col->unk188 == 0) {
            break;
        }
        if (angleDist(gPlayerActor.rot.y, gPlayerActor.targetRot.y) < 0.1) {
            return 1;
        }
        break;
    case PLAYER_STATE_LOCATE:
        if (D_801EFCFC != 2 || gGameState[0].level == 0x2A || gGameState[0].level == 8 ||
            (gGameState[0].level >= 0 && gGameState[0].level <= 6)) {
            if (gPads[gPadPort].down[PAD_B] == 0) {
                break;
            }
            if (playerCanTakeBall() != 0) {
                break;
            }
            if (gPlayerActor.vel.y > -9.0f) {
                gPlayer.unk564 = 0;
                return 1;
            }
        }
        break;
    case 44:
        if (gPads[gPadPort].down[PAD_Z] != 0) {
            return 1;
        }
        break;
    }
    return 0;
}

/* playerSetState -- puts the player into state `state`.
 *
 * WHAT IT DOES  playerCanEnterState says whether the player may go to a state;
 *           this enters it.  Ahead of the switch: powerUpEnd(6) on
 *           leaving state 0x21; the camera put back on the player if it
 *           was following D_8028FBC0; a return if unk00 is set and the game
 *           state's unk12 is; then the old state is kept in unkD4->unk06,
 *           the time in state (unk12) is zeroed after being read into
 *           `prev`, the ball's unkD0->unk0C is 13 and the probe actor's
 *           flag 0x10 is cleared.  Each case starts the state's clips
 *           (animPlay), sets unk00, scales the second size of the
 *           player's contact record (playerScaleSize: the value by
 *           gPlayerSizeScale, per frame) and does what the move needs: the
 *           jump's velocity from gPlayerSizeScale, a sound, the ball taken
 *           (its unk2C) or pushed, the camera's target.  Case 9 probes
 *           ahead as playerCanEnterState's case 25 does, with the probe's sizes
 *           set to 26 for the collision and restored, and pushes the ball
 *           or the player by what it finds.  Case 32 is the power-up in
 *           gPlayerStats[PSTAT_CAST]: a step sound, a clip and two lights; power-up
 *           15 instead goes to state 0x2A or becomes state 0x29.  Case 44
 *           makes the record D_8029020C and sizes its sprite.  Cases 17 and
 *           19 may go on to state 2, and case 32 to 0x2A, by calling this
 *           again.
 *
 * WHAT THE ROM DECIDED
 *  - `prev` is an int: `lh $s1` at 0x80167654, compared with `slti`.  As an
 *    s16 it is loaded with `lhu` and sign-extended at the compare (2711
 *    words for 2709).
 *  - `i` is in the frame (0x3C) for every loop: actorTopPlane takes its
 *    address in case 14.  `pl` likewise (0x38).  The eight bytes between
 *    them and the saved registers are not a local.
 *  - the 13.0f stored ahead of the switch is the pool's first word, in
 *    front of the jump table; "Light" is in front of both.
 *  - case 10: see the comment at the site.
 *  - case 30: unk00 is stored first.  Of the 120 orders of the five
 *    statements ahead of the call, two are these bytes (this one, and with
 *    the copy ahead of `unk108 =`); the rest move `addu $a2,$zero,$zero`
 *    or base the copy on &unk58 (2683 to 2706 words in place).
 *  - case 32: in the first and the last arm the count and the rate are
 *    assigned AFTER the two calls.  Neither assignment depends on a call
 *    (callee-saved register, constant source), so the scheduler moves them:
 *    `li $s5` ends in the first call's delay slot (0x80169554) and the load
 *    of $f20 between the argument moves of the second (0x8016956C).  With
 *    the count first and the rate last the function is 2707 words; with
 *    both ahead of the second call the load of $f20 comes four moves early
 *    (2701 of 2709 aligned).  The middle arm matches with the count first
 *    as well and is written like the other two.  The two orders of the
 *    pair are the same bytes.
 *  - case 36: unk2C->unk84.y is read ahead of `unk28 &= ~0x100`
 *    (0x80169AF4); written after it the load follows the store (2697
 *    words in place).
 *  - the inner switch's case 15 compares `gGaribTotal > gPlayerStats[1]`: that
 *    order of the two loads (0x801695DC).
 *  - case 14's divisor is MIN(MAX(x, 10.0f), 15.0) and case 20's is
 *    MAX(10.0f, x) * 1.5: the compares at 0x801688B8, 0x801688D8 and
 *    0x80168E94, the 1.5 folded into the constant arm (15.0).
 *  - the saved size of case 9, case 20's push and case 32's rate are three
 *    locals here and all in $f20; one local for the three is the same
 *    bytes.
 *  - the record at D_8029020C has a sprite (`Spr`) at +0xEC: its address
 *    goes to sprUnlink / sprLink and the four sizes are at +0x18,
 *    +0x1A, +0x2C, +0x2E of it (0x80169F94..0x80169FBC).  What
 *    playerStateUpdate wrote as unk0F8 is its position, unk0EC.unk0C.
 *  - gGaribSprites is an array of four 0x10-byte sprite sources (case 42
 *    passes [1], [2], [3] and [0]); src/game/landload.c indexes it too.
 *  - D_801ED3E0 is the axis-and-angle `Quat` of src/game/actor.c;
 *    actorSquash is handed its axis as a direction, hence the cast.
 *  - randInt is called five times, each with an integer: (2) at
 *    0x80167B94, (4) at 0x80169018, 0x80169118 and 0x801693AC, (0x32) at
 *    0x80169DE8.  No float is converted.
 */
void playerSetState(s32 state) {
    Vec3f v;
    Plane *pl;
    s32 i;
    s32 prev = gPlayer.stateFrames;
    s32 found;
    f32 rad;
    f32 kick;
    f32 rate;
    s32 count;
    LightNode *l;

    if (gPlayerActor.stats->state == 0x21) {
        powerUpEnd(6);
    }
    if (gCamera.follow == &D_8028FBC0) {
        gCamera.follow = &gPlayerActor.pos;
        gCamera.lead = &gPlayerActor.vel;
    }
    if (gPlayer.stateLock != 0 && gGameState[0].cameoActive != 0) {
        return;
    }
    if (state == 0x1C && func_8015C4C8() != 0) {
        func_801B13CC();
    }
    gPlayerActor.stats->prevState = gPlayerActor.stats->state;
    gPlayerActor.stats->state = state;
    gBall.beh->moveSpeed = 13.0f;
    gPlayer.stateFrames = 0;
    gPlayer.unk0C = 0;
    gPlayer.probe.flags &= ~0x10;
    actorUpdateRadius(&gPlayerActor);
    if (state != 0x19 && state != 0x1A) {
        gPlayer.unk4D0 = NULL;
    }
    switch (state) {
    case PLAYER_STATE_IDLE:
        if (gPlayerActor.anim->seg == 0x3D) {
            gPlayerActor.anim->speed = 0.666f;
            animPlay(&gPlayerActor, 0x2A, 1, 1, 0.0f);
        } else if (gPlayerActor.stats->prevState == PLAYER_STATE_PUSH) {
            animPlay(&gPlayerActor, 0x34, 0, 0, 0.0f);
            animPlay(&gPlayerActor, 0x2A, 1, 1, 0.0f);
        } else if (gPlayerActor.anim->qSeg[0] != 0x2A) {
            if (gPlayerActor.anim->seg == 7) {
                animClearQueue(&gPlayerActor);
                animPlay(&gPlayerActor, 0x2A, 1, 1, 0.0f);
            } else {
                animPlay(&gPlayerActor, 0x2A, 1, 0, 0.0f);
            }
        }
        playerScaleSize(&gPlayerActor.col->spheres[0].unk1C, 13.0f);
        break;
    case PLAYER_STATE_WALK:
        if (gPlayer.idleFrames > 400) {
            animPlay(&gPlayerActor, 7, 0, 0, 1.0f);
            animPlay(&gPlayerActor, 0x18, 1, 1, 0.0f);
            gPlayer.gait = 0;
        } else {
            if (gPlayerActor.stats->prevState == PLAYER_STATE_PUSH) {
                animPlay(&gPlayerActor, 0x34, 0, 0, 0.0f);
                gPlayerActor.anim->speed *= 2.0f;
                animPlay(&gPlayerActor, 0x18, 1, 1, 0.0f);
            } else {
                animPlay(&gPlayerActor, 0x18, 1, 0, 0.0f);
            }
            gPlayer.gait = -1;
        }
        playerScaleSize(&gPlayerActor.col->spheres[0].unk1C, 13.0f);
        break;
    case PLAYER_STATE_SKID:
        gPlayerActor.damping = 0.85f;
        playerLockInput(8);
        gPlayer.stateLock = 8;
        animPlay(&gPlayerActor, 0x3D, 0, 0, 0.0f);
        playerScaleSize(&gPlayerActor.col->spheres[0].unk1C, 13.0f);
        gPlayerActor.targetRot.y = gPlayerActor.rot.y;
        sfxPlayAt(0x96, &gPlayerActor.pos, 0x32, 0x80);
        break;
    case PLAYER_STATE_AIR:
        gPlayerActor.beh->moveSpeed = 7.0f;
        if (gPlayerActor.stats->prevState == PLAYER_STATE_ON_BALL) {
            gPlayer.unk04 = 5;
            if (gBall.stats->unk09 != 0) {
                gBall.vel.y = -5.0f;
            }
            func_801B13CC();
        }
        gPlayer.airJumpUsed = 0;
        animClearQueue(&gPlayerActor);
        animPlay(&gPlayerActor, 0x2C, 0, 0, 0.0f);
        if (gBall.beh->squashMax != 0.0f && gPlayerActor.stats->prevState == PLAYER_STATE_POUND && gPlayerActor.col->unk188 == 0) {
            actorSquash(&gBall, &D_801ED3E0.xyz, 10.0f, gBall.beh->squashMax);
            gPlayerActor.vel.y = gPlayerSizeScale * 15.0 / 0.05;
            sfxPlayAt(0x13, &gBall.pos, 0x64, 0x80);
        } else {
            gPlayerActor.vel.y = gPlayerSizeScale * 7.0 / 0.05;
        }
        playerScaleSize(&gPlayerActor.col->spheres[0].unk1C, 13.0f);
        sfxPlayAt(randInt(2) + 0xF9, &gPlayerActor.pos, 0x6E, 0x82);
        gPlayer.stateLock = 1;
        gPlayerActor.damping = D_8028FBCC;
        if (gPlayer.lastState == PLAYER_STATE_ON_BALL && gBall.beh->squashMax != 0.0f) {
            gPlayerActor.vel.x = gPlayerActor.vel.z = 0.0f;
            gPlayerActor.vel.y += (f32)gPlayer.hopCount * 1.2;
            if (gPlayer.hopCount < 3) {
                gPlayer.hopCount++;
            }
            sfxPlayAt(0x13, &gBall.pos, gPlayer.hopCount * 20 + 0x32, gPlayer.hopCount * 10 + 0x64);
        }
        if (gPlayerActor.col->plats[0] != NULL && gPlayerActor.col->plats[0]->unk70 != 0.0f) {
            gPlayerActor.vel.y += (f32)gPlayer.bounceCount * 2.0;
            if (gPlayer.bounceCount < 4) {
                gPlayer.bounceCount++;
            }
        }
        break;
    case PLAYER_STATE_BALL:
        D_801EFCF8 = 1;
        if (gPlayerActor.stats->prevState != 0xC && gPlayerActor.stats->prevState != 0xF) {
            /* Actor +0x64 is copied whole (three lw/sw, 0x80167D5C..0x80167D74):
             * it is a Vec3f, and include/maths.h has it as one since this copy. */
            gBall.vel = gBall.prevVel;
            func_801B182C();
            if (gPlayerStats[18] != 0 && gBallState.unk1A >= 0x32) {
                VSCALE(&gBall.vel, 0.35);
            }
            gPlayerActor.vel = gBall.vel;
            if (gPlayerActor.stats->prevState != PLAYER_STATE_TAKE_BALL) {
                animPlay(&gPlayerActor, 0x36, 0, 0, 0.0f);
            }
            gPlayer.stateLock = 4;
            gBall.owner = &gPlayerActor;
            /* Stored again below with nothing reading it between: the ROM has
             * both, `sb $zero` at 0x80167E74 and 0x80167EB4 (2707 words
             * without this one). */
            gPlayer.unk23 = 0;
            gBallState.ownerTimer = 0;
            gPlayerActor.shadow->alphaTo = 0;
            gPlayerActor.shadow->alphaStep = 0x14;
            gCamera.unk178 = 1;
            gCamera.unk174 = 0.0f;
        }
        gPlayer.unk23 = 0;
        gPlayerActor.col->spheres[0].unk1C = gBall.col->spheres[0].unk1C + 0.05;
        gBallState.unk1A = 0;
        gBall.flags |= 1;
        break;
    case PLAYER_STATE_AIM_LONG:
        animPlay(&gPlayerActor, 0x48, 0, 0, 1.0f);
        animPlay(&gPlayerActor, 0x49, 1, 1, 0.0f);
        playerScaleSize(&gPlayerActor.col->spheres[0].unk1C, 8.0f);
        break;
    case PLAYER_STATE_THROW_LONG:
        animPlay(&gPlayerActor, 0x47, 0, 0, 1.0f);
        gBall.rot = gPlayerActor.rot;
        gPlayer.stateLock = 3;
        gPlayer.actionDelay = 1;
        gPlayer.unk04 = 10;
        playerScaleSize(&gPlayerActor.col->spheres[0].unk1C, 13.0f);
        gPlayerActor.shadow->alphaTo = 0xFF;
        gPlayerActor.shadow->alphaStep = 0x1E;
        gBall.stats->unk0A = 0;
        break;
    case 9:
        gPlayerActor.damping = 0.8f;
        animPlay(&gPlayerActor, 0x35, 0, 0, 0.6f);
        gPlayer.stateLock = 5;
        gPlayer.probe.pos = gPlayerActor.pos;
        gPlayer.probe.prevPos = gPlayerActor.pos;
        rad = gPlayer.probe.col->spheres[0].unk18;
        gPlayer.probe.radius = gPlayer.probe.col->spheres[0].unk1C =
            gPlayer.probe.col->spheres[0].unk18 = 26.0f;
        actorPlaceSpheres(&gPlayer.probe);
        gSavedContactCount = gContactCount;
        for (i = 0; i < 8; i++) {
            gSavedSphereOffset[i] = gSphereOffset[i];
            gSavedSpherePos[i] = gSpherePos[i];
        }
        actorCollideWorld(&gPlayer.probe);
        gCollideRecordOnly = 0;
        for (i = 0; i < 8; i++) {
            gSphereOffset[i] = gSavedSphereOffset[i];
            gSpherePos[i] = gSavedSpherePos[i];
        }
        gPlayer.probe.pos = gPlayerActor.pos;
        gContactCount = gSavedContactCount;
        gPlayer.probe.radius = gPlayer.probe.col->spheres[0].unk1C =
            gPlayer.probe.col->spheres[0].unk18 = rad;
        found = 0;
        for (i = 0; i < 4; i++) {
            if (gPlayer.probe.col->planes[i] != NULL && gPlayer.probe.col->planes[i]->n.y < 0.7) {
                v.x = 0.0f;
                v.y = 0.0f;
                v.z = 1.0f;
                vec3RotateY(&v, &v, gPlayerActor.rot.y);
                if (VDOT(&v, &gPlayer.probe.col->planes[i]->n) > 0.2) {
                    found = 1;
                    break;
                }
            }
        }
        if (found) {
            actorPushAlongHeading(&gPlayerActor, &gBall, 4.0f, gBall.beh->maxSpeed);
        } else {
            actorAccelFacing(&gPlayerActor, -10.0f, gPlayerActor.beh->maxSpeed);
            gPlayerActor.vel.y += 1.0f;
        }
        func_801B13CC();
        gPlayer.unk04 = 10;
        break;
    case PLAYER_STATE_CROUCH:
        if (gPlayerActor.stats->prevState != PLAYER_STATE_CRAWL) {
            animPlay(&gPlayerActor, 0x24, 0, 0, 0.0f);
            playerScaleSize(&gPlayerActor.col->spheres[0].unk1C, 4.0f);
            gPlayerActor.col->spheres[0].unk18 = gPlayerActor.col->spheres[0].unk1C;
            gPlayer.stateLock = 0x40C;
            playerLockInput(8);
            gPlayerActor.beh->moveSpeed = 17.0f;
        } else {
            gPlayerActor.anim->loop = 0;
        }
        break;
    case PLAYER_STATE_CRAWL:
        animPlay(&gPlayerActor, 0x23, 1, 0, 0.0f);
        gPlayerActor.beh->damping = gPlayerActor.damping = sCrawlDamping;
        break;
    case PLAYER_STATE_CROUCH_END:
        /* The ROM tests the condition in the positive, `and` of the two
         * compares and `beqz` to the block (0x801684B8..0x801684E4).  Negated
         * and without the else, in either spelling, it is `or` of the two
         * negations and a word more (2710).  A flag local, a goto, a
         * conditional expression and `(a && b) == 0 || c` are the same bytes
         * as this. */
        if (gPlayerActor.stats->prevState == PLAYER_STATE_CROUCH && prev < 4 && gPlayerActor.anim->seg != 0x23) {
        } else {
            animPlay(&gPlayerActor, 0x25, 0, 0, 0.0f);
            animPlay(&gPlayerActor, 0x2A, 1, 1, 0.0f);
            gPlayerActor.vel.y += 4.0f;
            gPlayer.stateLock = 6;
            playerScaleSize(&gPlayerActor.col->spheres[0].unk18, 1.0f);
            playerScaleSize(&gPlayerActor.col->spheres[0].unk1C, 13.0f);
        }
        gPlayerActor.beh->moveSpeed = 7.0f;
        gPlayerActor.beh->damping = 0.8f;
        gPlayerActor.damping = D_8028FBCC;
        break;
    case 12:
        gPlayerActor.rot.x = gPlayerActor.targetRot.x = 0.0f;
        animPlay(&gPlayerActor, 0x4B, 0, 0, 0.0f);
        gPlayer.stateLock = 5;
        gPlayerActor.col->spheres[0].unk1C = gBall.col->spheres[0].unk1C + 0.05;
        break;
    case PLAYER_STATE_AIM_HIGH:
        if (gPlayerActor.stats->prevState == PLAYER_STATE_BALL) {
            animPlay(&gPlayerActor, 0x44, 0, 0, 0.7f);
        } else {
            animPlay(&gPlayerActor, 0x44, 0, 1, 2.0f);
            gPlayerActor.vel.x *= 0.3;
            gPlayerActor.vel.y = 0.0f;
            gPlayerActor.vel.z *= 0.3;
        }
        if (gPlayerActor.col->unk188 == 0) {
            gPlayerActor.flags &= ~1;
        }
        gPlayer.unk08 = 0;
        gPlayer.stateLock = 4;
        playerScaleSize(&gPlayerActor.col->spheres[0].unk1C, 19.0f);
        break;
    case PLAYER_STATE_THROW_HIGH:
        gPlayer.stateLock = 10;
        gPlayer.actionDelay = 1;
        gPlayerActor.shadow->alphaTo = 0xFF;
        gPlayerActor.shadow->alphaStep = 0x1E;
        gBall.stats->unk0A = 0;
        break;
    case 13:
        animPlay(&gPlayerActor, 0x2C, 0, 0, 0.0f);
        playerScaleSize(&gPlayerActor.col->spheres[0].unk1C, 13.0f);
        break;
    case 15:
        animPlay(&gPlayerActor, 0x1C, 0, 0, 0.7f);
        gPlayer.stateLock = 0x404;
        gPlayerActor.col->spheres[0].unk1C = gBall.col->spheres[0].unk1C + 0.05;
        break;
    case 14:
        gBall.owner = &gPlayerActor;
        gBallState.ownerTimer = 0;
        gPlayer.unk23 = 0;
        gPlayerActor.shadow->alphaTo = 0;
        gPlayerActor.shadow->alphaStep = 0x1E;
        animPlay(&gPlayerActor, 0x37, 0, 0, 0.0f);
        gPlayerActor.col->plats[0] = gPlayerActor.col->plats[1] = gPlayerActor.col->plats[2] =
            gPlayerActor.col->plats[3] = NULL;
        gPlayerActor.col->unk188 = 0;
        gPlayerActor.col->planes[0] = NULL;
        actorTopPlane(&gBall, &pl, &i);
        if (pl != NULL && pl->n.y > 0.1) {
            gBall.vel.y = gPlayerSizeScale * 84.0 / 0.05 / MIN(MAX(gBall.beh->mass, 10.0f), 15.0);
        }
        gBall.beh->moveSpeed = func_801B1498();
        playerScaleSize(&gPlayerActor.col->spheres[0].unk1C, 12.0f);
        gBall.stats->unk0A = 0;
        break;
    case 16:
        animPlay(&gPlayerActor, 0x47, 0, 0, 1.0f);
        gBall.rot = gPlayerActor.rot;
        gBall.pos = gPlayerActor.pos;
        gPlayer.stateLock = 9;
        gPlayer.actionDelay = 1;
        gPlayer.unk08 = 0;
        gPlayer.unk04 = 10;
        playerScaleSize(&gPlayerActor.col->spheres[0].unk1C, 13.0f);
        gPlayerActor.shadow->alphaTo = 0xFF;
        gPlayerActor.shadow->alphaStep = 0x1E;
        break;
    case PLAYER_STATE_LAND:
        /* Two calls, as the ROM has them (0x80168A10, 0x80168A20). */
        if (playerOnBouncyPlat() != 0 || (playerOnBouncyPlat() != 0 && gPlayerActor.prevVel.y < -12.0)) {
            playerSetState(PLAYER_STATE_AIR);
            break;
        }
        gPlayer.bounceCount = 0;
        gPads[gPadPort].sincePressed[PAD_Z] = 100;
        if (gPlayerActor.stats->prevState == 9) {
            sfxPlayAt(0x9A, &gPlayerActor.pos, 0x5A, 0x80);
        }
        animPlay(&gPlayerActor, 0x2D, 0, 0, 0.8f);
        animPlay(&gPlayerActor, 0x2A, 1, 1, 0.0f);
        if (gPads[gPadPort].down[PAD_A] == 0) {
            if (gPads[gPadPort].stickMag == 0.0f) {
                gPlayerActor.vel.x *= 0.7;
                gPlayerActor.vel.z *= 0.7;
            }
            gPlayer.stateLock = 3;
        }
        if (gPlayerActor.col->unk188 != 0) {
            footprintStep(4);
            footprintStep(-4);
        }
        break;
    case PLAYER_STATE_POUND:
        sfxPlayAt(0xA8, &gPlayerActor.pos, 0x64, 0x80);
        animPlay(&gPlayerActor, 0x3E, 0, 0, 2.0f);
        gPlayer.stateLock = 4;
        playerScaleSize(&gPlayerActor.col->spheres[0].unk1C, 16.0f);
        break;
    case PLAYER_STATE_POUND_LAND:
        if (gPlayerActor.col->unk188 != 0) {
            footprintStep(0);
        }
        v = gPlayerActor.pos;
        v.y -= 10.0f;
        gPlayer.stateLock = 3;
        if (gPlayer.unk55C & 1) {
            gPlayerActor.vel.y = 0.0f;
            break;
        }
        if (gPlayerActor.col->unk18A != 0) {
            sfxPlayAt(0xA6, &gPlayerActor.pos, 0x64, 0x80);
            pclRing(&v, 8, 4.0f);
            playerMakeFootprint();
            if (playerOnBouncyPlat() != 0) {
                playerSetState(PLAYER_STATE_AIR);
            }
        }
        break;
    case PLAYER_STATE_ON_BALL:
        kick = ABS(gPlayerActor.vel.y / 25.0f);
        if (gBall.beh->squashMax != 0.0f) {
            sfxPlayAt(0x13, &gBall.pos,
                          (-gPlayerActor.prevVel.y * 2.0f < 50.0f) ? 100 : -gPlayerActor.prevVel.y * 2.0f + 50.0f, 0x80);
            actorSquash(&gBall, &D_801ED3E0.xyz, kick, gBall.beh->squashMax);
        }
        if (gPlayerActor.stats->prevState != PLAYER_STATE_POUND_LAND) {
            animPlay(&gPlayerActor, 0x2D, 0, 0, 0.0f);
            animPlay(&gPlayerActor, 0x2A, 1, 1, 0.0f);
        }
        gBall.owner = &gPlayerActor;
        gBallState.ownerTimer = 0;
        gPlayer.unk23 = 0;
        gPlayer.gait = -1;
        if (gPlayerActor.stats->prevState != PLAYER_STATE_AIR) {
            gPlayer.stateLock = 0xF;
        }
        gPlayerActor.shadow->alphaTo = 0;
        gPlayerActor.shadow->alphaStep = 0x1E;
        vecXZAddScaled(&gBall.vel, &gBall.vel, &gPlayerActor.vel,
                      gPlayerActor.beh->mass / (MAX(10.0f, gBall.beh->mass) * 1.5));
        playerScaleSize(&gPlayerActor.col->spheres[0].unk1C, 13.0f);
        gPlayerActor.col->spheres[0].unk18 = gPlayerActor.col->spheres[0].unk1C;
        break;
    case PLAYER_STATE_LUNGE:
        animPlay(&gPlayerActor, 0x1D, 0, 0, 0.8f);
        gPlayer.stateLock = 0x405;
        playerScaleSize(&gPlayerActor.col->spheres[0].unk1C, 17.0f);
        gPlayerActor.vel.x = gPlayerActor.vel.y = gPlayerActor.vel.z = 0.0f;
        break;
    case PLAYER_STATE_EDGE_HANG:
        playerScaleSize(&gPlayerActor.col->spheres[0].unk1C, 2.0f);
        gPlayerActor.col->spheres[0].unk18 = gPlayerActor.col->spheres[0].unk1C;
        gPlayerActor.vel = D_801ED3C4;
        gPlayer.stateLock = 0x14;
        animPlay(&gPlayerActor, 0x3C, 0, 0, 0.0f);
        animPlay(&gPlayerActor, 0x12, 0, 1, 0.0f);
        gPlayerActor.shadow->alphaTo = 0;
        gPlayerActor.shadow->alphaStep = 0x1E;
        break;
    case PLAYER_STATE_LEDGE_GRAB:
        sfxPlayAt(randInt(4) + 0x101, &gPlayerActor.pos, 0x64, 0x80);
        playerScaleSize(&gPlayerActor.col->spheres[0].unk1C, 2.0f);
        gPlayerActor.col->spheres[0].unk18 = gPlayerActor.col->spheres[0].unk1C;
        gPlayer.probe.flags |= 0x10;
        animPlay(&gPlayerActor, 0x1F, 0, 0, 0.0f);
        animPlay(&gPlayerActor, 0x21, 1, 1, 0.0f);
        gPlayer.probe.rot.y = gPlayerActor.targetRot.y;
        gPlayerActor.vel = D_801ED3C4;
        gPlayer.stateLock = 0x14;
        vecXZCombine(&gPlayerEdgePoint, &gPlayerEdgePoint, 0.8f, &gPlayerActor.pos, 0.2f);
        break;
    case PLAYER_STATE_LEDGE_CLIMB:
        sfxPlayAt(randInt(4) + 0x101, &gPlayerActor.pos, 0x64, 0x80);
        animPlay(&gPlayerActor, 0x22, 0, 0, 0.0f);
        animPlay(&gPlayerActor, 0x2A, 1, 1, 0.0f);
        playerScaleSize(&gPlayerActor.col->spheres[0].unk1C, 13.0f);
        gPlayerEdgePoint = gPlayer.probe.pos;
        gPlayerEdgePoint.y += 16.0f;
        gPlayer.stateLock = 10;
        break;
    case PLAYER_STATE_EDGE_CLIMB:
        sfxPlayAt(0x98, &gPlayerActor.pos, 0x78, 0x80);
        animPlay(&gPlayerActor, 0x13, 0, 0, 0.0f);
        gPlayerActor.shadow->alphaTo = 0xFF;
        gPlayerActor.shadow->alphaStep = 0x1E;
        playerScaleSize(&gPlayerActor.col->spheres[0].unk1C, 13.0f);
        gPlayerActor.col->spheres[0].unk18 = gPlayerActor.col->spheres[0].unk1C;
        gPlayer.stateLock = 0x14;
        gPlayerActor.flags |= 1;
        playerLockInput(0x14);
        break;
    case PLAYER_STATE_LEDGE_DROP:
        gPlayerActor.shadow->alphaTo = 0xFF;
        gPlayerActor.shadow->alphaStep = 0x1E;
        gPlayer.unk4D0 = NULL;
        gPlayer.unk4BC = NULL;
        if (gPlayerActor.stats->prevState == PLAYER_STATE_EDGE_HANG) {
            actorAccelForward(&gPlayerActor, 4.0f, gPlayerActor.beh->maxSpeed);
            animPlay(&gPlayerActor, 0x11, 0, 0, 0.0f);
        } else {
            actorAccelForward(&gPlayerActor, -4.0f, gPlayerActor.beh->maxSpeed);
            animPlay(&gPlayerActor, 0x20, 0, 0, 0.0f);
        }
        break;
    case PLAYER_STATE_HURT:
        if (gBall.owner == &gPlayerActor) {
            func_801B13CC();
        }
        gPlayer.stateLock = 0x7D3;
        animPlay(&gPlayerActor, 0x29, 0, 0, 0.5f);
        gPlayerActor.shadow->alphaTo = 0xFF;
        gPlayerActor.shadow->alphaStep = 0x1E;
        break;
    case PLAYER_STATE_PUSH:
        sfxPlayAt(randInt(4) + 0x101, &gPlayerActor.pos, 0x64, 0x80);
        animPlay(&gPlayerActor, 0x2B, 0, 0, 0.0f);
        animPlay(&gPlayerActor, 0x33, 1, 1, 0.0f);
        gPlayer.stateLock = 0x40C;
        break;
    case 30:
        gPlayer.stateLock = 0x416;
        gCamera.follow = &gPlayerActor.pos;
        gCamera.lead = &gPlayerActor.vel;
        gBall.vel = gPlayerActor.vel;
        gBall.stats->unk0A = 0;
        animPlay(&gPlayerActor, 0x2E, 0, 0, 0.8f);
        break;
    case 31:
        animPlay(&gPlayerActor, 0x44, 0, 0, 2.0f);
        gPlayerActor.rot.x = gPlayerActor.targetRot.x = 0.5f;
        playerScaleSize(&gPlayerActor.col->spheres[0].unk1C, 19.0f);
        gPlayerActor.col->spheres[0].unk18 = gPlayerActor.radius;
        gBall.owner = &gPlayerActor;
        gBallState.ownerTimer = 0;
        gPlayer.unk23 = 0;
        break;
    case PLAYER_STATE_CAST:
        switch (gPlayerStats[PSTAT_CAST]) {
        case -1:
        case 7:
        case 8:
        case 9:
        case 10:
        case 11:
        case 12:
        case 13:
        case 14:
            playerSoundCycle();
            animPlay(&gPlayerActor, 0x19, 0, 0, 1.0f);
            count = 1;
            rate = 8.0f;
            break;
        case 0:
        case 1:
        case 2:
            playerSoundCycle();
            animPlay(&gPlayerActor, 0x2F, 0, 0, 0.0f);
            count = 10;
            rate = 8.0f;
            break;
        case 15:
            if (!(gCheatsOn & 1) && D_801E7464 == 0) {
                return;
            }
            if (gGaribTotal > gPlayerStats[PSTAT_GARIBS]) {
                gPlayer.unk564 = 1;
                playerSetState(PLAYER_STATE_LOCATE);
                return;
            }
            animPlay(&gPlayerActor, 0xD, 0, 0, 0.0f);
            gPlayerActor.targetRot.y = gCamEye.rot.y;
            gPlayerActor.stats->state = 0x29;
            gPlayer.stateLock = 0x3F5;
            playerLockInput(0x14);
            VSCALE(&gPlayerActor.vel, 0.5);
            return;
        default:
            playerSoundCycle();
            animPlay(&gPlayerActor, 0x3B, 0, 0, 0.6f);
            count = 0xF;
            rate = 4.0f;
            break;
        }
        gPlayer.stateLock = gPlayerActor.anim->seg + 1000;
        l = jalloc(0x58, 1, "Light");
        lightSet(l, 0xFF, 0x32, 0x32, 0xFF, 0x50, 0x50, 0.0f, 0.0f, rate);
        l->life = count;
        l->unk09 = 2;
        l->spinX = 0.7f;
        lightAdd(l);
        l = jalloc(0x58, 1, "Light");
        lightSet(l, 0x32, 0xFF, 0x32, 0x50, 0xFF, 0x50, 0.0f, 0.0f, rate);
        l->life = count;
        l->unk09 = 2;
        l->spinY = 1.0f;
        lightAdd(l);
        break;
    case 33:
        animPlay(&gPlayerActor, 0x44, 0, 0, 2.0f);
        gPlayerActor.col->spheres[0].flags &= ~0x20;
        gPlayerActor.col->spheres[0].unk00.y = -9.0f;
        gPlayerActor.rot.x = gPlayerActor.targetRot.x = 3.141592654f;
        gPlayerActor.pos.y -= 9.0f;
        eulerToQuat(&gPlayerActor.orient, &gPlayerActor.rot.x);
        sfxSlotStart(&gPlayer.sfx[1], 0x138, 0x28, &gPlayerActor.pos, 0x14);
        break;
    case PLAYER_STATE_TAKE_BALL:
        animPlay(&gPlayerActor, 8, 0, 0, 2.0f);
        sfxPlayAt(0xA7, &gPlayerActor.pos, 0x64, 0xA0);
        D_8028FBC0 = gPlayerActor.pos;
        gPlayerEdgePoint = gPlayerActor.pos;
        gBall.owner = &gPlayerActor;
        D_802901F0 = gBall.pos;
        gCamera.follow = &D_8028FBC0;
        gBallState.ownerTimer = 0;
        gPlayer.unk23 = 0;
        gCamera.lead = &D_801ED3C4;
        if (gBall.radius > 9.0) {
            D_802901F0.y += (gBall.radius - 9.0) * 2.0;
        }
        VSUB(&v, &gBall.pos, &gPlayerActor.pos);
        gPlayerActor.targetRot.y = angleWrap(atan2Table(v.x, v.z));
        gPads[gPadPort].ignore[PAD_B] = 1;
        gPlayer.unk4BC = gPlayerActor.col->plats[0];
        break;
    case PLAYER_STATE_SLIDE:
        if (gPlayer.deathTimer == 0 && !(gPlayerActor.flags & 0x2000) && gPlayer.unk530 == 0) {
            animPlay(&gPlayerActor, 0x3D, 0, 0, 0.0f);
        }
        gPlayer.stateLock = 10;
        break;
    case PLAYER_STATE_RIDE:
        animPlay(&gPlayerActor, 0xF, 1, 0, 0.7719f);
        gPlayer.ridden = gPlayerActor.owner;
        gPlayerActor.targetRot.y = gPlayerActor.owner->targetRot.y;
        gCamera.follow = &gPlayerActor.owner->pos;
        gPlayerActor.flags &= ~0x100;
        break;
    case 37:
        if (gBall.owner == &gPlayerActor) {
            func_801B13CC();
            actorAccelFacing(&gPlayerActor, -10.0f, gPlayerActor.beh->maxSpeed);
            gPlayer.unk23 = 0;
            gBall.owner = NULL;
            gPlayerActor.col->spheres[0].unk18 = gPlayerActor.col->spheres[0].unk1C = gPlayerActor.beh->sphereRadius;
        }
        gPlayerActor.damping = 0.9f;
        animPlay(&gPlayerActor, 5, 1, 1, 0.0f);
        break;
    case 39:
        gPlayerActor.damping = 0.9f;
        animPlay(&gPlayerActor, 0xF, 0, 0, 0.9f);
        gPlayer.hopCount = 0;
        break;
    case 38:
        gPlayerActor.damping = 0.9f;
        gPlayerActor.anim->seg = 0;
        animPlay(&gPlayerActor, 7, 0, 0, 0.0f);
        gPlayerActor.vel.y = D_801EEBFC;
        sfxPlayAt(0x68, &gPlayerActor.pos, 0x64, 0x76);
        actorAccelForward(&gPlayerActor, D_801EEBF8, gPlayerActor.beh->moveSpeed);
        gPlayer.stateLock = 5;
        if (gPlayerActor.col->plats[0] != NULL) {
            vecXZAddTo(&gPlayerActor.vel, &gPlayerActor.col->plats[0]->act.vel);
        }
        break;
    case 40:
        animPlay(&gPlayerActor, 9, 0, 0, 0.0f);
        break;
    case PLAYER_STATE_LOCATE:
        if (gPlayer.ridden != NULL) {
            nmeReleaseGlover();
        }
        animPlay(&gPlayerActor, 0x30, 0, 0, 0.0f);
        animPlay(&gPlayerActor, 0x31, 1, 1, 0.0f);
        D_8028FBA0 = gPlayerActor.orient;
        if (gPlayer.unk564 == 0) {
            if (gBallState.lostTimer != 0) {
                playerThoughtBubble(&gGaribSprites[1]);
            } else {
                playerThoughtBubble(&gGaribSprites[2]);
            }
        } else {
            if (gCheatsOn & 0x2000) {
                playerThoughtBubble(&gGaribSprites[3]);
            } else {
                playerThoughtBubble(&gGaribSprites[0]);
            }
        }
        break;
    case 43:
        if (gExitWalkTimer != 0 || randInt(0x32) < 0x14 || gBallState.unk160 != 0) {
            playerScaleSize(&gPlayerActor.col->spheres[0].unk1C, 19.0f);
            if (gBallState.unk160 != 0) {
                animPlay(&gPlayerActor, 0x38, 0, 0, 2.5f);
                animPlay(&gPlayerActor, 0x40, 1, 1, 2.5f);
            } else {
                animPlay(&gPlayerActor, 0x38, 0, 0, 0.0f);
                animPlay(&gPlayerActor, 0x40, 1, 1, 0.0f);
            }
        } else {
            playerScaleSize(&gPlayerActor.col->spheres[0].unk1C, 10.0f);
            animPlay(&gPlayerActor, 0x10, 0, 0, 0.0f);
            animPlay(&gPlayerActor, 0xE, 1, 1, 0.0f);
        }
        gPlayer.idleFrames = 0;
        break;
    case 44:
        sfxPlayAt(8, &gPlayerActor.pos, 0x64, 0x3C);
        D_8029020C = bulletFire(&gPlayerActor, 0x1D, 0);
        /* Read through before it is tested for NULL, as the ROM does: lw
         * 0x164($v0) at 0x80169F1C, the test at 0x80169F78. */
        if (D_8029020C->target != 0) {
            D_801EEC04 = D_801F19B0;
        } else {
            D_801EEC04 = D_801F19B2;
        }
        D_802901FC = 0;
        gPlayerActor.targetRot.y = gPlayerActor.rot.y;
        if (D_8029020C != NULL) {
            D_8029020C->sub[0].flags = 0;
            D_8029020C->sub[0].scaleX = D_801EEC12;
            D_8029020C->sub[0].scaleY = D_801EEC12;
            D_8029020C->sub[0].anim.desc.scaleStart = D_801EEC12;
            D_8029020C->sub[0].anim.desc.scaleEnd = D_801EEC12;
            sprUnlink(&D_8029020C->sub[0]);
            sprLink(&D_8029020C->sub[0], NULL);
            VSUB(&D_8029F398[0], &D_8029020C->act.pos, &gPlayerActor.pos);
        }
        break;
    }
}

/* playerStateUpdate -- 0x8016A058..0x80171924, 7,731 instructions, frame 0x120.
 * The largest function in the ROM: the per-frame state handler of the object
 * at 0x802902D8 (`Actor`; its partner is the one at 0x8029F978).
 *
 * SHAPE
 *   head    0x8016A058..0x8016A874.  Runs before every state: the "Blur"
 *           trail object in sPlayerBlur, the sound slot gPlayer.sfx[1], the
 *           flag bits, and the countdowns in gPlayer.
 *   switch  on gPlayerActor.unk0D4->unk04, states 0..44 through the 45-word
 *           jump table at 0x80107BA8.  39 bodies: 29 shares case 1's and 16
 *           case 6's; 10, 12, 13 and 15 have none.  The bodies are written
 *           in the ROM's physical order, not numeric order, because that is
 *           the order cc1 lays a switch out in.
 *   tail    0x80171480..0x80171924, reached by every `break`.
 *
 * WHAT THE ROM DECIDED (the non-obvious spellings; each has its evidence at
 * the site)
 *   - Every float and double is a plain literal.  The pool at
 *     0x80107B90..0x801081DC is this function's own, assembler-built in
 *     first-use order with no merging, "Blur" first; the C emits all of it.
 *   - Code shared between cases (0x8016CAA4, 0x8016D434, 0x801710C4,
 *     0x80170238, ...) is what jump2's cross-jumping leaves of statements
 *     written out in each case, not gotos; there is no goto in the function.
 *   - One float variable serves the whole function.  The head's jitter, case
 *     1's distance, the distances in cases 14, 20 and 31 and the tail's
 *     jitter are all in $f22, a call-saved register most of them
 *     never need; private variables give other registers.  It is called
 *     `fv` here.  Likewise case 2's quotient is case 42's `w` ($f14 for the
 *     sqrt temporary comes from w's use as a second argument there), and
 *     `prevGait`, `dy`, `quat`, `i`, `vec` and `vec2` are shared between cases.
 *   - Clamps are MIN(MAX()): three tests, the first repeated, is what the
 *     macro pair expands to.
 *   - Members and scalars compile differently: a member's address is a pseudo (cse relates sibling
 *     members to the first one seen in a block, `la` + 0($reg)), its loads
 *     do not move across varying stores, and it is reloaded after a call's
 *     argument stores; a scalar global is `(mem (symbol_ref))`, folded and
 *     cached.  Where the ROM reads `.x` through a register and `.y`/`.z`
 *     absolutely, the vector was an operand of one of the shared vector
 *     macros (VSUB, VADD, VDOT, VSCALE in include/maths.h), which take
 *     addresses: four sites, in cases 34, 35, 42 and 44.
 *   - Stack slots follow declaration order (vec 0x28, vec2 0x38, quat 0x48,
 *     quat2 0x58).
 *
 * KNOWN ODDITIES (landed under an owner ruling of 2026-11-26, to be resolved)
 * The ruling, verbatim: "for a function this large, its okay for now to have
 * some oddities in my opinion. i would say start an agent and start including
 * that in the build please".  It covers this function, for now, and is not
 * a precedent for another function.  Twenty entries landed; these are what
 * is left after the follow-ups, each with what the ROM shows and what it does
 * not.  Each is tagged `ODDITY:` at its site; an entry comes off this list
 * when it is resolved.  (The fifth, the other files' declarations of the
 * objects this function shares, came off on 2026-12-09: gPlayer,
 * gPlayerStats and gBallState are declared once, in include/ball.h, the
 * camera object is the shared Camera everywhere, and no matched file
 * declares an address inside one of them as a global of its own except
 * gBallKind in src/game/ball.c's ballSetKind, a measured
 * FREE-STANDING EXCEPTION of that function, notes/reconcile/EXCEPTIONS.md.)
 *
 *    1. Two object bases are inferred at their low end, not shown.
 *       `BallState gBallState`: from +4 on it is one object by two results (see
 *       its comment); that the word at +0 is its first member, and not a
 *       one-word aggregate of its own, rests on adjacency and alignment, and
 *       its end (+0x164) is the last related address rounded up.
 *       `Camera gCamera`: 0x8028F9C8 is inside it and the record ending at
 *       0x8028F9C4 is not, so the base is one of those two; the lower is never
 *       referenced.  This function matches either way in both cases.  Resolved
 *       by: an instruction relating the doubtful word to a neighbour;
 *       addrscan.py finds none in .text.
 *    2. `u8 sp68[0x18]`: 24 bytes of the frame that nothing touches.  The
 *       ROM's 0x68..0xCF is 104 untouched bytes; 80 are ten stack slots reload
 *       allocates for this source and abandons (shown in cc1's dump), 24 are
 *       unexplained: three more such slots, or an unused aggregate in the
 *       original.  Each of the ten is a pseudo whose only reference is a USE
 *       that combine left at a block head after folding its setter away (the
 *       sites are listed at the declaration).  Measured: unused scalars add
 *       nothing, `x--` / `x -= 1` spellings of the twelve increments change
 *       nothing.  Resolved by: a spelling, somewhere, that gives combine three
 *       more such folds without changing an instruction -- or never, if it
 *       was a declaration.
 *    3. Case 44 reads `pick` on a path where it was never assigned.  This is
 *       the ROM's: 0x8016F050 `bc1f 0x8016F16C`, 0x8016F174 `beqz $a2,
 *       0x8016F228`, and 0x8016F228 is `bltz $s6`, with $s6 written only at
 *       0x8016F160 and 0x8016F1B4, in the two arms that path skips.  Measured:
 *       `pick = -1` (or 0) ahead of the tests changes 4,239 words, an else arm
 *       assigning it changes 21.  The read is what the original source did; it
 *       is listed because the contract forbids the construct in general and
 *       the owner's ruling is what admits it here.
 *    4. Case 20's flag `chg`, assigned and tested once.  The ROM computes the
 *       comparison as a value (0x8016CD74 `xori $v0,$s0,3; beqz $v0`) where a
 *       test written in the `if` gives `li; beq` (as at 0x8016CD24).  Thirteen
 *       direct spellings of the test were measured and every one is the
 *       `li; beq` form, two words off.  So a value is the ROM's; a variable
 *       is the plainest thing that makes one.  Three spellings with a value
 *       are byte-identical and the ROM cannot choose among them.
 *
 * History, measurements and the exclusion scripts behind the statements
 * above: notes/playerStateUpdate/HANDOFF.md, LINKING.md and reports/.  This file
 * is the source of truth; that workspace is no longer in step with it.
 * notes/playerStateUpdate/objcheck.sh compares this file's object with the ROM;
 * addrscan.py and bzscan.py are the searches the object bases rest on.
 */
static void playerStateUpdate(void) {
    /* One set of locals for the head, all 39 bodies and the tail.  The order
     * is load-bearing twice over: stack slots follow it (vec, vec2, quat at
     * 0x48, quat2 at 0x58), and so do pseudo numbers, which break ties in
     * register allocation. */
    Actor *body;
    Vec3f vec;
    Vec3f vec2;
    f32 fv;
    Pcl *pcl;
    Plane *plane;
    s32 i;
    f32 ballRadius;
    f32 w;
    s32 mode;
    f32 dy;
    f32 pull;
    f32 speedScale;
    f64 slideScale;
    s32 prevGait;
    s32 chg;
    Quat quat;
    f32 stickScale;
    f32 reach;
    f64 ballSize;
    Plane **planeP;
    f32 lenSq;
    f32 nx;
    f32 nz;
    s32 pick;
    f32 g;
    f32 gc;
    f32 gb;
    f32 blend;
    f32 blendb;
    f32 hi;
    f32 lo;
    f64 dv;
    Quat quat2;
    Plat *plat;
    GaribGp *group;
    Garib *garib;
    Spr *bubble;
    Spr *bubble2;
    f32 nearest;
    f32 v;
    f32 animSpeed;
    f32 rate;
    s16 sprScale;
    s16 sprScale2;
    s32 dd;
    Garib *member;
    Bullet *bullet;
    f32 dist;
    f32 tb;
    f32 ta;
    f32 u;
    s32 j;
    /* ODDITY: 24 bytes at sp+0x68 that nothing reads or writes; without them
     * the frame is 0x108 instead of the ROM's 0x120.  Frame map (ROM):
     *   0x10..0x27  outgoing arguments 5..10
     *   0x28 vec, 0x38 vec2, 0x48 quat, 0x58 quat2   (every access is here)
     *   0x68..0xCF  never touched: 104 bytes
     *   0xD0..0xF3  $s0-$s7, $ra;   0xF8..0x11F  $f20-$f29
     * 80 of the 104 are the compiler's.  Without this array cc1 reports
     * `vars= 144` for the function: 64 for the four aggregates above and 80
     * of its own.  Its post-reload dump (-da, .greg) has ten
     * `(use (mem (plus sp N)))` insns, N = 132, 140, .. 204, and no
     * instruction that reads or writes those slots: ten 8-byte stack slots
     * at sp+0x80..0xCF that reload assigned and did not use in the end.
     * (The same dump has reload spilling $t8, $f28 and $f29; that this is
     * why the ROM saves $f28/$f29 without using them is a reading of the
     * dump, not traced.)
     * Where the ten come from (traced, 2026-12-09, in the .combine dump):
     * each USE is combine's, not reload's.  When combine folds away the insn
     * that set a pseudo and the pseudo's REG_DEAD note finds no insn to sit
     * on before the head of the block, distribute_notes (combine.c) parks it
     * on a new `(use (reg))` there.  That USE is then the pseudo's only
     * reference, global alloc gives it no register, reload gives it a slot,
     * and nothing touches the slot.  The ten pseudos, by kind:
     *   - four sign extensions, where an s16 member is tested and then
     *     decremented from the same load (`lh` is folded into the shift pair
     *     3->2, the HI copy kept for the store): the head's unk04 and
     *     unk504, and actionDelay in cases 6/16 and 4.  Case 36's actionDelay countdown
     *     makes none: an earlier test jumps into it, so the load is not
     *     reused and the fold is 3->1;
     *   - four entry tests of `for (i = 0; i < gNmeCount; i++)` (cases 44
     *     twice, 40, 42): loop copies the exit test, i = 0 turns `slt; beqz`
     *     into `blez`, and the slt's result is gone;
     *   - two element addresses in case 44, D_8029F398[unk12].x and .y, where
     *     the symbol is folded into the store's address (.z, where the
     *     symbol's register dies, makes none).
     * So three more slots need three more such folds in code that compiles
     * to the same instructions: a different RTL route to the same output,
     * not a different output.  None was found (unused scalars and the `--`
     * / `-=` spellings measured earlier add nothing; on probes, an inline
     * function with six scalar arguments adds no frame, and one with a
     * struct argument, a struct result or a local aggregate adds frame only
     * with stores into it).  The other 24
     * bytes are not accounted for.  Three more such slots would fill the gap
     * exactly (13 x 8 = 104), and so would an aggregate the original
     * declared and never used; the instructions are the same either way and
     * the ROM cannot say which.  Declared here as bytes, not as variables. */
    u8 sp68[0x18];

    /* ---- head: 0x8016A058..0x8016A874 ---- */
    if (gPlayerStats[10] >= 0x28) {
        vec.y = 0.0f;
        vec.z = 0.0f;
        vec.x = 8.0f;
        vec3RotateQuat(&vec2, &vec, &gPlayerActor.orient);
        vec.x = gPlayerActor.pos.x + vec2.x;
        vec.y = gPlayerActor.pos.y + vec2.y;
        vec.z = gPlayerActor.pos.z + vec2.z;
        vec2.x = gPlayerActor.pos.x - vec2.x;
        vec2.y = gPlayerActor.pos.y - vec2.y;
        vec2.z = gPlayerActor.pos.z - vec2.z;
        fv = (f32)(randInt(5) - 2);
        vec.y = vec.y + fv;
        vec2.y = vec2.y - fv;
        if (sPlayerBlur == NULL) {
            /* "Blur" is a string literal: cc1 emits it into .rodata ahead of
             * this function's float pool, which is the ROM's 0x80107B90
             * "Blur\0" + pad with the first pooled float at 0x80107B98. */
            sPlayerBlur = jalloc(0x578, 1, "Blur");
            blurAdd(sPlayerBlur);
            blurStart(sPlayerBlur, &vec, &vec2, 0xFF, 0xFF, 0x1E, 0x1E);
        } else {
            blurAddSeg(sPlayerBlur, &vec, &vec2);
        }
        if (gPlayerActor.anim->seg == 0x3A || gPlayerActor.anim->seg == 1) {
            gPlayer.sfx[1].level = 0x64;
            if (gPlayer.sfx[1].handle == 0) {
                sfxSlotStart(&gPlayer.sfx[1], 0x81, 0x64, &gPlayerActor.pos, 0xB4);
            } else if (gModeFrames % 10 == 0) {
                /* Four evaluations of the jittered value, tested <0xA0, <0xC8,
                 * <0xA0 (0x8016A278..0x8016A2F0): the macro clamp, as in case
                 * 33's writes to this slot.  All four reads are 0xC($s0) off the
                 * block's unk04 anchor; $s1 = $s0+0xC is the store address,
                 * made before the right-hand side is expanded. */
                gPlayer.sfx[1].pitch =
                    MIN(MAX(0xA0, gPlayer.sfx[1].pitch + randInt(0xD) - 6), 0xC8);
            }
        } else {
            /* 0x8016A2F4: the ROM forms &slot into $a0, reads the handle as
             * 0($a0) and folds the unk04 accesses that follow. */
            if (gPlayer.sfx[1].handle != 0) {
                gPlayer.sfx[1].level = gPlayer.sfx[1].level - 0xA;
                if (gPlayer.sfx[1].level <= 0) {
                    sfxSlotStop(&gPlayer.sfx[1]);
                }
            }
        }
    } else if (gPlayerStats[10] == 1 || gModeFrames == 1 ||
               (gPlayer.unk508 != NULL && gPlayer.unk508->rest->countdown != 0)) {
        if (sPlayerBlur != NULL) {
            blurRemove(sPlayerBlur);
            jfree(&sPlayerBlur);
        }
    }
    if (gModeFrames == 1) {
        if (sRideBlur != NULL) {
            blurRemove(sRideBlur);
            jfree(&sRideBlur);
        }
    }
    if ((gPlayerActor.stats->state == 0x29 && gExitWalkTimer == 0) ||
        ((gPlayerActor.stats->state == PLAYER_STATE_AIM_HIGH ||
          (gPlayerActor.stats->state == PLAYER_STATE_LOCATE && gPlayerActor.anim->seg != 0x32)) &&
         gPlayerActor.col->unk188 == 0)) {
        gPlayerActor.flags = gPlayerActor.flags & ~1;
    } else {
        gPlayerActor.flags = gPlayerActor.flags | 1;
    }
    if (gPlayerActor.stats->state != PLAYER_STATE_AIM_LONG && gPlayerActor.stats->state != PLAYER_STATE_AIM_HIGH) {
        if (gGameState[0].level == 0x28) {
            gPlayerActor.beh->turnSpeed = 0.5f;
        } else if (gPlayerActor.stats->state == 0x21) {
            gPlayerActor.beh->turnSpeed = 0.2f;
        } else {
            gPlayerActor.beh->turnSpeed = 0.6f;
        }
    }
    if (gPlayerActor.stats->state == 0xE || gPlayerActor.stats->state == 0x21) {
        gPlayerActor.flags = gPlayerActor.flags | 0x40;
    } else {
        gPlayerActor.flags = gPlayerActor.flags & ~0x40;
    }
    if (gPlayerActor.stats->state == PLAYER_STATE_POUND) {
        gPlayerActor.flags = gPlayerActor.flags | 0x200;
    } else {
        gPlayerActor.flags = gPlayerActor.flags & ~0x200;
    }
    if (gPlayerActor.stats->state != 0xE) {
        gPlayer.unk08 = 0;
    }
    if (gPlayer.unk04 > 0) {
        gPlayer.unk04 = gPlayer.unk04 - 1;
    }
    if (gPlayerActor.stats->state == PLAYER_STATE_BALL || gPlayerActor.stats->state == PLAYER_STATE_AIM_LONG ||
        gPlayerActor.stats->state == 0xE) {
        gPlayerActor.flags = gPlayerActor.flags & ~0x18;
        gPlayerActor.col->plats[0] = gBall.col->plats[0];
        gPlayerActor.col->plats[1] = gBall.col->plats[1];
        gPlayerActor.col->plats[2] = gBall.col->plats[2];
        gPlayerActor.col->plats[3] = gBall.col->plats[3];
        gPlayerActor.col->unk188 = gBall.col->unk188;
    } else if (gPlayer.deathTimer == 0 && gPlayerActor.stats->state != 0x29) {
        gPlayerActor.flags = gPlayerActor.flags | 0x18;
    }
    if (gPlayerActor.stats->state == PLAYER_STATE_BALL) {
        if ((gPlayerActor.flags & 0x2000) == 0) {
            gBall.flags = gBall.flags & ~0x1000000;
        }
        body = &gBall;
    } else {
        body = &gPlayerActor;
    }
    if (gPlayer.unk504 != 0) {
        gPlayer.unk504 = gPlayer.unk504 - 1;
    }
    if (func_8015C4C8() == 0 && gPlayerActor.stats->state != 0x21 &&
        gPads[gPadPort].down[PAD_B] != 0) {
        gPlayer.unk504 = gPlayer.unk504 + 1;
    }
    if (gPlayerActor.col->unk188 == 1 && gPlayerActor.stats->state != 0x27) {
        gPlayer.hopCount = 0;
        gPlayer.airJumpUsed = 0;
    }
    /* One store, no goto: hoisting the `unk23 != 0` test into both arms lets
     * the final else be the single `= 0`, which is what the ROM has (it folds
     * that store at 0x8016A844 while using the $a1 base at 0x8016A7F8/0x820). */
    if (gPlayer.unk23 != 0 && gBall.owner == &gPlayerActor) {
        gPlayer.unk23 = gPlayer.unk23 - 1;
        if (gPlayer.unk23 == 0) {
            gBall.owner = NULL;
        }
    } else if (gPlayer.unk23 != 0 && gPlayerActor.owner != 0) {
        gPlayer.unk23 = gPlayer.unk23 - 1;
        if (gPlayer.unk23 == 0) {
            gPlayerActor.owner = 0;
        }
    } else {
        gPlayer.unk23 = 0;
    }

    switch (gPlayerActor.stats->state) {
    case PLAYER_STATE_BALL:    /* 0x8016A874 */
        if ((gBall.stats->unk09 != 0 && (gBall.flags & 0x200000) != 0) &&
            gBall.shadow->groundDist > gBall.col->spheres[0].unk18 + 11.0) {
            func_801B13CC();
            playerSetState(PLAYER_STATE_ON_BALL);
            break;
        }
        if (gPads[gPadPort].pressed[PAD_L] != 0) {
            if (gControlMode == 1) {
                playerSetState(PLAYER_STATE_ON_BALL);
                break;
            }
        } else if (gControlMode == 1 && gPlayer.idleFrames == 400) {
            playerSetState(0x2B);
            break;
        }
        if ((gCheatsOn & 0x80) == 0 && gControlMode == 1 && gBallState.unk104 == 0 &&
            gBallState.growth <= 0.9 &&
            gPads[gPadPort].down[PAD_R] != 0 && gBallState.unk160 == 0) {
            gBallState.unk160 = 0x1E;
            playerSoundCycle();
            playerSetState(0x2B);
            break;
        }
        if (gPlayerActor.anim->ended != 0 && randInt(500) < 10) {
            animPlay(&gPlayerActor, 0x39, 0, 0, 0.0f);
        }
        gBall.beh->moveSpeed = func_801B150C();
        gPlayerActor.col->spheres[0].unk1C = gBall.col->spheres[0].unk1C + 0.05;
        if (gBallState.unk160 != 0 || gPlayer.stateFrames < 11 || gPlayerStats[19] != 0) { break; }
        if (gPlayer.unk508 != NULL && gPlayer.unk508->rest->countdown != 0) { break; }
        ballSize = gBall.col->spheres[0].unk18 - 9.0;
        reach = ballSize;
        if (reach > 0.0f) {
            /* MIN, not an if/else on a local: 0x8016AB34 divides into $f4 with
             * ballSize's $f2 free, and the 0.5 is in $f2.  fold distributes the add
             * over the conditional and converts h once ahead of the test, so the
             * conversion is live across it in $f0 and the quotient takes $f4. */
            reach = reach + MIN(ballSize / 2.0, 0.5);
        }
        if (D_801E7462 == 0) {
            if (vecXZDist(&gPlayerActor.pos, &gBall.pos) > reach + 13.0 &&
                gPlayerStats[10] == 0) {
                gPlayerActor.vel = gBall.vel;
                playerSetState(PLAYER_STATE_SKID);
                gPlayer.stateLock = 10;
                func_801B13CC();
            }
        }
        /* One expression.  With the height difference in a local and the rest
         * as here, five instructions differ; with the difference written out
         * and `9.0 - unk030` in a local, twenty-one (both measured). */
        if (gPlayerActor.pos.y - gBall.pos.y >
            gBall.col->spheres[0].unk18 + 5.0 + MAX(0.0, 9.0 - gBall.radius)) {
            playerSetState(0xE);
            gPlayerActor.vel.y = gBall.vel.y;
        }
        break;
    case PLAYER_STATE_IDLE:    /* 0x8016ACBC */
        if (gPlayer.idleFrames < 0x191 || gControlMode != 1) { break; }
        if (gPlayerActor.anim->seg == 0x2A) {
            if (randInt(0x32) < 0x19 || gPlayerStats[8] != 0) {
                animPlay(&gPlayerActor, 6, 0, 0, 1.0f);
                animPlay(&gPlayerActor, 0x1A, 0, 1, 0.0f);
            } else {
                animPlay(&gPlayerActor, 0xB, 0, 0, 0.0f);
                animPlay(&gPlayerActor, 0x46, 0, 1, 0.0f);
                animPlay(&gPlayerActor, 0xB, 0, 1, (-0.66f));
                animPlay(&gPlayerActor, 0x2A, 1, 1, 0.0f);
                gPlayerActor.targetRot.y = angleWrap((f32)(gCamEye.rot.y + 3.141592654));
                gPlayer.idleFrames = 0;
            }
        } else {
            if (600.0 < (f64)gPlayer.idleFrames) {
                animPlay(&gPlayerActor, 7, 0, 0, 0.0f);
                animPlay(&gPlayerActor, 0x2A, 1, 1, 0.0f);
                gPlayer.idleFrames = 0;
            }
            if (gPlayerActor.anim->seg == 0x1A &&
                nmeAnimPassed(328.0f, &gPlayerActor) != 0) {
                sfxPlayAt(0xA4, &gPlayerActor.pos, 0x5A,
                              (s16)(randInt(0x10) + 0x78));
            }
        }
        if (gModeFrames % 0x1E != 0 || randInt(10) > 3) { break; }
        animPlay(&gPlayerActor, 0x1A, 0, 1, 0.0f);
        animPlay(&gPlayerActor, 0x1A, 0, 1, 0.0f);
        if (randInt(10) > 4) { break; }
        animPlay(&gPlayerActor, 0x1A, 0, 1, 0.0f);
        break;
    case PLAYER_STATE_CRAWL:    /* 0x8016AF64 */
        if (nmeAnimPassed((f32)D_801EEBF4, &gPlayerActor) != 0) {
            sfxPlayAt(D_801EEBF2, &gPlayerActor.pos, 0x50,
                          (s16)(randInt(0x38) + 0x64));
        }
        break;
    case PLAYER_STATE_WALK:
    case PLAYER_STATE_PUSH:    /* 0x8016AFB8 */
        if (gPlayerActor.stats->prevState == PLAYER_STATE_SKID && gPlayer.stateFrames < 3) {
            gPlayerActor.rot.y = gPlayerActor.targetRot.y;
        }
        /* Two separate tests, not one || chain: 0x8016B008 branches to .L8016B024
         * (skipping the unk04 check) while 0x8016B01C returns, and the
         * D_8028FBEC read sits BETWEEN them at 0x8016B028. */
        if (gPlayerActor.anim->qSeg[0] != -1) {
            if (gPlayerActor.stats->state == PLAYER_STATE_WALK) {
                break;
            }
        }
        prevGait = gPlayer.gait;
        if (gPlayerActor.anim->seg == 0x50 || gPlayerActor.anim->seg == 0x34) {
            break;
        }
        vec.x = gPlayerActor.pos.x - gPlayerActor.prevPos.x;
        vec.y = gPlayerActor.pos.y - gPlayerActor.prevPos.y;
        vec.z = gPlayerActor.pos.z - gPlayerActor.prevPos.z;
        if ((gPlayerActor.flags & 0x8000) != 0) {
            gPlayerActor.beh->moveSpeed = 2.3333333f;
            lenSq = vec.x * vec.x + vec.y * vec.y + vec.z * vec.z;
        /* 0x8016B0C4 reads 0x188($v0), i.e. ActCol.unk188 -- not unk062 -- and the
         * ROM tests the positive form (`unk188 == 0 && flags & 0x1000`) falling
         * into the x^2+z^2 arm, so the arms go this way round. */
        } else if (gPlayerActor.col->unk188 == 0 &&
                   (gPlayerActor.flags & 0x1000) != 0) {
            gPlayerActor.beh->moveSpeed = 1.4f;
            lenSq = vec.x * vec.x + vec.z * vec.z;
        } else {
            gPlayerActor.beh->moveSpeed = 7.0f;
            lenSq = vec.x * vec.x + vec.y * vec.y + vec.z * vec.z;
        }
        fv = sqrtf(lenSq);
        if (gPlayerStats[10] != 0) { fv = (f32)(fv * 1.5); }
        /* One if / else-if chain, every arm storing gPlayer.gait itself.
         * The three arms that end with the store share one `sb $v0` at
         * 0x8016B2EC (cross-jumping), each with its `li $v0` in a delay slot
         * (0x8016B18C, 0x8016B2DC); the other two store first and jump past
         * it (0x8016B234, 0x8016B2CC `j 0x8016B2F0`).  With the store first in
         * the three as well the function changes length (measured).
         * The `fv == 0.0f` arm comes ahead of the range tests: 0x8016B2DC is
         * `li $v0,2` AHEAD of `sh $zero`, i.e. the last arm falls into the
         * shared store with no jump. */
        if ((gPlayer.unk55C & 1) != 0) {
            fv = 1.0f;
            gPlayer.gait = 2;
        } else if (fv == 0.0f) {
            gPlayer.gait = -1;
        } else if (fv < 1.6 || (gPlayerActor.flags & 0x8000) != 0) {
            gPlayer.gait = 0;
            gPlayer.unk26 = gPlayer.unk26 + 1;
            /* 0x8016B1F0..0x8016B230: the product is formed into $f6 and
             * 0x8016B218 does cvt.d.s on THAT before comparing; bc1tl with
             * mov.s in the annulled slot is a conditional expression. */
            fv = ((f32)(fv * 4.0f) < 2.8)
                    ? (f32)(fv * 4.0f) : 2.8f;
        /* 0x8016B248: `c.lt.d; bc1f skip` then `lbu unk09; beq 3, skip`: the
         * positive form, falling into this arm. */
        } else if (fv < 3.5 && gPlayerActor.stats->unk09 != 3) {
            gPlayer.gait = 1;
            /* 0x8016B2B8 increments the counter BEFORE the c.lt.d, so the
             * increment precedes the test. */
            gPlayer.unk26 = gPlayer.unk26 + 1;
            /* The arms compute into a temporary and `mov.s $f22,$f4` rides the
             * j's delay slot (0x8016B238/B2D0): the value tested and the value
             * assigned are one variable, the function-wide float. */
            fv = ((fv - 0.7) * 0.8 < 1.4) ? (f32)((fv - 0.7) * 0.8) : 1.4f;
        } else {
            gPlayer.unk26 = 0;
            fv = 1.0f;
            gPlayer.gait = 2;
        }
        if (gPlayerActor.stats->state == PLAYER_STATE_PUSH) {
            pick = -1;
            /* the running minimum is the function-wide float too (ROM $f22) */
            fv = 2.0f;
            /* 0x8016B390 advances the cursor by 4 in the loop's delay slot and
             * 0x8016B368 loads through it -- a walking pointer, not arr[i]. */
            /* Absolute gPlayerActor.unk0D8 here (ROM 0x8016B310 lui/lw), not body->;
             * and the assignment below re-reads the cursor (ROM 0x8016B368). */
            planeP = gPlayerActor.col->planes;
            for (i = 0; i < 4; i++, planeP++) {
                plane = *planeP;
                if (plane != NULL) {
                    /* 0x8016B330 tests 0.0f < b ONCE and branches to one of two
                     * compares (neg.s rides the annulled bc1fl slot at 0x8016B338);
                     * `pick = i` is in the bc1t delay slot at 0x8016B37C, so it
                     * lands BEFORE the negation. */
                    if ((0.0f < plane->n.y) ? (plane->n.y < fv) : (-plane->n.y < fv)) {
                        fv = (*planeP)->n.y;
                        pick = i;
                        if (!(0.0f < fv)) { fv = -fv; }
                    }
                }
            }
            /* The ROM re-indexes the plane at each use (0x8016B40C via body->unk0D8,
             * 0x8016B45C and 0x8016B4A0 via gPlayerActor.unk0D8) instead of caching
             * it, and passes the plane's normal to vecXZCopy (matched
             * prototype: vecXZCopy(Vec3f *dst, Vec3f *src)). */
            if (pick != -1) {
                fv = gPlayer.unk4A8.x * gPlayerActor.col->planes[pick]->n.x
                   + gPlayer.unk4A8.z * gPlayerActor.col->planes[pick]->n.z;
                /* The ROM keeps the SIGNED value in $f22 and scales unk058.x/.z
                 * by it (0x8016B42C/B438 `mul.s ..,$f22`); the fabs is only the
                 * test operand (0x8016B3E0 bc1t + mov.s/neg.s into $f0). */
                if (0.01 < ((0.0f < fv) ? fv : -fv)) {
                    vecXZCopy(&gPlayerActor.vel,
                                  &body->col->planes[pick]->n);
                    gPlayerActor.vel.x = gPlayerActor.vel.x * fv;
                    gPlayerActor.vel.z = gPlayerActor.vel.z * fv;
                    gPlayerActor.targetRot.y = angleWrap(atan2Table(
                        gPlayerActor.vel.x, gPlayerActor.vel.z));
                    nx = gPlayerActor.col->planes[pick]->n.x;
                    nz = gPlayerActor.col->planes[pick]->n.z;
                    gPlayerActor.targetRot.x = atan2Table(
                        gPlayerActor.col->planes[pick]->n.y,
                        sqrtf(nx * nx + nz * nz));
                }
            }
        } else {
            if (prevGait != gPlayer.gait && gPlayerActor.anim->qSeg[0] == -1) {
                switch (gPlayer.gait) {
                case 0:
                    animPlay(&gPlayerActor, 0x18, 1, 0, 0.0f);
                    break;
                case 1:
                    animPlay(&gPlayerActor, 0xC, 1, 0, 0.0f);
                    break;
                case 2:
                    animPlay(&gPlayerActor, 0x3A, 1, 0, 0.0f);
                    break;
                }
            }
            if (gPlayerStats[10] != 0) { fv = (f32)(fv * 1.5); }
            animSetSpeed(&gPlayerActor, fv);
        }
        playerFootsteps();
        break;
    case PLAYER_STATE_HURT:    /* 0x8016B5AC */
        if (gPlayerActor.anim->ended == 0x2A) { gPlayerActor.stats->state = PLAYER_STATE_AIR; }
        break;
    case PLAYER_STATE_CROUCH:    /* 0x8016B5CC */
        gPlayerActor.vel.x = gPlayerActor.vel.x * 0.8;
        gPlayerActor.vel.y = gPlayerActor.vel.y * 0.8;
        gPlayerActor.vel.z = gPlayerActor.vel.z * 0.8;
        break;
    case 9:    /* 0x8016B634 */
        gPlayerActor.damping = 0.8f;
        if (gPlayerActor.stats->prevState == 0xE) {
            /* The five factors are the pool doubles at 0x80107D38/40/50/58/60,
             * read in that order by the five arms: 1.05, 1.4, 1.1, 1.05, 1.1. */
            gPlayerActor.vel.x = gPlayerActor.vel.x * 1.05;
            gPlayerActor.vel.z = gPlayerActor.vel.z * 1.05;
        }
        if (gPlayerActor.stats->unk09 >= 2 && gPlayerActor.stats->unk09 <= 3) {
            gPlayerActor.vel.x = gPlayerActor.vel.x * 1.4;
            gPlayerActor.vel.z = gPlayerActor.vel.z * 1.4;
        }
        if (gPlayerStats[9] != 0 || 9.0 < gBall.radius) {
            gPlayerActor.vel.x = gPlayerActor.vel.x * 1.1;
            gPlayerActor.vel.z = gPlayerActor.vel.z * 1.1;
        }
        if (gPlayerStats[9] != 0 && gPlayerStats[15] != 0) {
            gPlayerActor.vel.x = gPlayerActor.vel.x * 1.05;
            gPlayerActor.vel.z = gPlayerActor.vel.z * 1.05;
        }
        if (gPlayerStats[15] != 0) {
            gPlayerActor.vel.x = gPlayerActor.vel.x * 1.1;
            gPlayerActor.vel.z = gPlayerActor.vel.z * 1.1;
        }
        if (gPlayerActor.stats->prevState == PLAYER_STATE_ON_BALL && 9.0 < gBall.radius) {
            gPlayerActor.vel.x = gPlayerActor.vel.x * 1.1;
            gPlayerActor.vel.z = gPlayerActor.vel.z * 1.1;
        }
        if ((gPlayerActor.flags & 0x1000) == 0) {
            if (gPlayerActor.stats->unk09 == 0) { break; }
        }
        if (gPlayer.stateLock != 0) { break; }
        /* .L8016B8E8 -- case 28 cross-jumps into this store */
        gPlayerActor.stats->state = PLAYER_STATE_AIR;
        break;
    case PLAYER_STATE_THROW_LONG:
    case 16:    /* 0x8016B8FC */
        /* The actionDelay == 0 arm is the else.  Cross-jumping merges its call into
         * case 42's `unk04 == 0x33` compare at 0x801710C4 with 0x48 in the j's
         * delay slot (the ROM's 0x8016B9C0 block), and as the else it lands at
         * the end of the case (ROM `beqz -> 0x8016B9C0`). */
        if (gPlayer.actionDelay != 0) {
            gPlayer.actionDelay = gPlayer.actionDelay - 1;
            gPlayerActor.vel.x = gPlayerActor.vel.y = gPlayerActor.vel.z = 0.0f;
            gBall.vel = gPlayerActor.vel;
            if (gPlayer.actionDelay != 0) { break; }
            playerThrowLong(&gBall);
            sfxPlayAt(0xAB, &gPlayerActor.pos, 0x64, 0x80);
            func_801B13CC();
            gPlayer.stateLock = 7;
            actorRoll(&gBall, gBall.vel.x, gBall.vel.z);
            gBallState.unk1D = 1;
            if (gPlayerStats[18] != 0) { gBallState.unk1A = 1; }
        } else {
            if (gPlayerActor.anim->ended == 0x48) { playerToIdle(); }
        }
        break;
    case PLAYER_STATE_AIM_LONG:    /* 0x8016B9D4 */
        if (gPads[gPadPort].down[PAD_Z] != 0 && gControlMode == 1) {
            gPads[gPadPort].ignore[PAD_A] = 1;
            playerSetState(PLAYER_STATE_BALL);
            animPlay(&gPlayerActor, 0x48, 0, 0, (-1.0f));
            break;
        }
        func_801B1E48();
        gPlayerActor.vel = D_801ED3C4;
        if (gPlayer.stateFrames < 0x15) { break; }
        if (gPlayer.unk518 != NULL) { break; }
        if (gPlayer.unk51C != 0) { break; }
        playerMakeBallCopy();
        if (gPlayer.unk518 == NULL) { break; }
        playerThrowLong(&gPlayer.unk518->act);
        break;
    case PLAYER_STATE_AIM_HIGH:    /* 0x8016BAD0 */
        gPlayerActor.vel.x = gPlayerActor.vel.x * 0.5;
        gPlayerActor.vel.y = gPlayerActor.vel.y * 0.5;
        gPlayerActor.vel.z = gPlayerActor.vel.z * 0.5;
        if (gPlayerActor.stats->prevState == 0x1F && gPlayer.stateFrames > 3) {
            playerSetState(PLAYER_STATE_BALL);
            animPlay(&gPlayerActor, 0x44, 0, 0, (-1.0f));
            break;
        }
        if (gPlayerActor.col->unk188 == 0 && (gModeFrames & 1) == 0) {
            vec.x = (f32)(randInt(0xB) - 5);
            vec.y = (-22.0f);
            vec.z = (f32)(randInt(0xB) - 5);
            vec.x = vec.x + gPlayerActor.pos.x;
            vec.y = vec.y + gPlayerActor.pos.y;
            vec.z = vec.z + gPlayerActor.pos.z;
            pcl = pclSpawn(7, &vec, &gPlayerActor.vel, 0, 0);
            if (pcl != NULL) {
                pcl->act.flags = pcl->act.flags | 0x41;
                pcl->act.beh->damping = 0.6f;
                pcl->act.damping = 0.6f;
            }
        }
        gPlayerActor.vel.y = 0.0f;
        if (gPads[gPadPort].down[PAD_Z] != 0 && gControlMode == 1) {
            gPads[gPadPort].ignore[PAD_B] = 1;
            playerSetState(PLAYER_STATE_BALL);
            animPlay(&gPlayerActor, 0x44, 0, 0, (-1.0f));
            break;
        }
        if (gPlayer.stateFrames > 0x14 && gPlayer.unk518 == NULL && gPlayer.unk51C == 0) {
            playerMakeBallCopy();
            if (gPlayer.unk518 != NULL) { playerThrowHigh(&gPlayer.unk518->act); }
        }
        break;
    case PLAYER_STATE_THROW_HIGH:    /* 0x8016BD34 */
        if (gPlayer.actionDelay == 0) { break; }
        gPlayer.actionDelay = gPlayer.actionDelay - 1;
        if (gPlayer.actionDelay != 0) { break; }
        animPlay(&gPlayerActor, 0x43, 0, 0, 0.5f);
        animPlay(&gPlayerActor, 0x2A, 1, 1, 0.0f);
        gPlayer.stateLock = 0xC;
        playerThrowHigh(&gBall);
        actorRoll(&gBall, gBall.vel.x, gBall.vel.z);
        gPlayerActor.vel.y = (f32)(gPlayerActor.vel.y + gGravity * 0.7 * 10.0);
        gPlayerActor.vel.y =
            gPlayerActor.vel.y * (gPlayerActor.beh->mass / 1.0e1f);
        func_801B13CC();
        sfxPlayAt(0xA7, &gPlayerActor.pos, 100, 0x80);
        if (gBallState.kind == 1) {
            sfxPlayAt(0x104, &gPlayerActor.pos, 100, 0x80);
        }
        /* 0x8016BE80..88: `beqz -> tail; li $v0,1; j 0x8016D894`, the store
         * case 30 makes under the same test: cross-jumping merges the two. */
        if (gPlayerStats[18] != 0) { gBallState.unk1A = 1; }
        break;
    case PLAYER_STATE_SKID:    /* 0x8016BE90 */
        gPlayerActor.damping = 0.85f;
        vec = gPlayerActor.pos;
        vec.y = vec.y - 1.0e1f;
        if ((gPlayer.unk55C & 1) == 0 && gPlayer.stateFrames < 4) {
            pclRing(&vec, 2, 0);
        }
        /* 0x8016BF0C is `bnez $v0 -> 0x8016CAA4`, case 20's `jal playerSetState`
         * with 3 in the delay slot, not the tail: this arm makes the call too. */
        if (playerCanEnterState(PLAYER_STATE_BALL) != 0) { playerSetState(PLAYER_STATE_BALL); break; }
        if (playerCanEnterState(PLAYER_STATE_AIR) != 0) { playerSetState(PLAYER_STATE_AIR); break; }
        /* 0x8016BF44 is `beq $v1,$v0 -> 0x8016D434`, case 17's jal, not the tail:
         * this arm calls playerToIdle.  With the call here jump2's cross-jumping
         * keeps case 17's copy and cases 31 and 42 lose theirs, as in the ROM. */
        if (gPlayerActor.anim->ended == 0x3E) { playerToIdle(); break; }
        if (playerCanEnterState(PLAYER_STATE_EDGE_HANG) != 0) { playerSetState(PLAYER_STATE_EDGE_HANG); }
        break;
    case 14:    /* 0x8016BF6C */
        if (gBall.stats->unk09 != 0 && (gBall.flags & 0x200000) != 0) {
            if (gBall.shadow->groundDist > gBall.col->spheres[0].unk18 + 11.0) {
                gBall.vel.x = gBall.vel.x * 0.4;
                gBall.vel.y = gBall.vel.y * 0.4;
                gBall.vel.z = gBall.vel.z * 0.4;
                playerSetState(PLAYER_STATE_ON_BALL);
            }
        }
        if (14.0 < gPlayerActor.pos.y - gBall.pos.y) {
            gPlayerActor.vel.y =
                (f32)(gPlayerActor.vel.y * 0.85 + gBall.vel.y * 0.15);
        }
        fv = vec3Dist(&gPlayerActor.pos, &gBall.pos);
        if (((gControlMode == 2 && gPlayer.unk08 != 0) ||
             /* unk01B / unk01A: ROM 0x8016C120 lbu +0x1B, 0x8016C158
              * lbu +0x1A */
             (gPlayer.unk08 != 0 && gPads[gPadPort].down[PAD_B] == 0 &&
              gControlMode != 0)) &&
            gPads[gPadPort].down[PAD_A] == 0) {
            if (fv < gBall.col->spheres[0].unk18 + gPlayerSizeScale * 7.0 / 0.05) {
                if (gBall.vel.y < gPlayerSizeScale / 0.05) {
                    if (gControlMode != 2) {
                        sfxPlayAt(0xAC, &gPlayerActor.pos, 100, 0x80);
                    }
                    if ((gBall.col->unk18A & 2) != 0) {
                        /* One store with a clamp for a divisor.  fold distributes
                         * the division into the conditional's arms (three div.d),
                         * evaluates the numerator once ahead of them (the div.d by
                         * $f20 in the delay slot at 0x8016C254), and the store's
                         * address pseudo, made before the right-hand side, is the
                         * `addu $v0,$s0,$zero` at 0x8016C24C: a copy of this
                         * block's unk058.y anchor that the join block stores
                         * through (0x8016C1B8..0x8016C2D8). */
                        gBall.vel.y = (f32)(gPlayerSizeScale * 84.0 / 0.05 /
                            MIN(MAX(gBall.beh->mass, 1.0e1f), 15.0));
                    } else {
                        /* -15.0f: pool word 0x80107E08 = 0xC1700000 */
                        gBall.vel.y = (f32)(gPlayerSizeScale * (-15.0f) / 0.05);
                    }
                    gPlayer.unk08 = 0;
                    gBall.prevVel.y = gBall.vel.y;
                    if (gPlayer.lastState == 0xE) {
                        if (3.0e1f < gBall.shadow->groundDist) {
                            animPlay(&gPlayerActor, 0x1B, 0, 0, 1.2f);
                        } else {
                            animPlay(&gPlayerActor, 0x1B, 0, 0, 2.2f);
                        }
                    }
                }
            }
        }
        /* unk036 / unk037 (ROM 0x8016C380 +0x36, 0x8016C394 +0x37), not
         * unk03A / unk03B. */
        if ((gPads[gPadPort].pressed[PAD_A] != 0 ||
             gPads[gPadPort].pressed[PAD_B] != 0) && gControlMode != 0) {
            /* 0x8016C3BC stores unk08 BETWEEN `lw unk0DC` and `lw 0x4($v0)`:
             * sched keeps a pointer load behind a store only when the store is
             * to a struct member (true_dependence); past a fixed scalar it moves
             * the load up. */
            gPlayer.unk08 = 1;
            if (gPlayerActor.anim->ended != 0 && gPlayer.unk0C == 0) {
                gPlayer.unk0C = 1;
            }
        }
        break;
    case PLAYER_STATE_POUND:    /* 0x8016C3EC */
        if (gPlayer.stateFrames < 3) { gPlayerActor.vel.y = 0.0f; }
        else                { gPlayerActor.vel.y = (-14.0f); }
        if ((gPlayerActor.flags & 0x2000) == 0) {
            gPlayerActor.vel.x = gPlayerActor.vel.x / 2.0f;
            gPlayerActor.vel.z = gPlayerActor.vel.z / 2.0f;
        }
        break;
    case PLAYER_STATE_POUND_LAND:    /* 0x8016C46C */
        if (gPlayer.stateFrames == 3) {
            animPlay(&gPlayerActor, 0x3F, 0, 0, 1.0f);
            animPlay(&gPlayerActor, 0x2A, 1, 1, 0.0f);
            gPlayer.stateLock = 6;
        }
        if (ballPlayerOnTop() != 0) { playerScaleSize(&gPlayerActor.col->spheres[0].unk1C, 11.0f); }
        else                      { playerScaleSize(&gPlayerActor.col->spheres[0].unk1C, 13.0f); }
        break;
    case PLAYER_STATE_AIR:    /* 0x8016C508 */
        if (gBall.owner == NULL && gPlayerActor.vel.y < 0.0f) {
            ballRadius = gBall.col->spheres[0].unk18;
            /* `<`, not `>`: 0x8016C578 is `c.lt.s diff,limit; bc1f out`, so the
             * arm runs when the height difference is BELOW r1 + 3 * r2; with the
             * next test it lies between r1 + r2 and r1 + 3 * r2. */
            if (gPlayerActor.pos.y - gBall.pos.y <
                    ballRadius + gPlayerActor.col->spheres[0].unk18 * 3.0f &&
                ballRadius + gPlayerActor.col->spheres[0].unk18 < gPlayerActor.pos.y - gBall.pos.y &&
                gPlayerActor.stats->prevState != PLAYER_STATE_ON_BALL) {
                if (vecXZDist(&gPlayerActor.pos, &gBall.pos) <
                    gBall.col->spheres[0].unk18 + 1.0e1f) {
                    vecXZSub(&vec, &gPlayerActor.pos, &gBall.pos);
                    /* 0.15: pool double at 0x80107E2C = 0x3FC3333333333333,
                     * loaded at 0x8016C600 */
                    vec.x = (f32)(vec.x * 0.15);
                    vec.z = (f32)(vec.z * 0.15);
                    vecXZSub(&gPlayerActor.vel, &gPlayerActor.vel, &vec);
                }
            }
        }
        if (gPlayer.stateFrames > 1 && gBall.owner == &gPlayerActor) { gBall.owner = NULL; }
        if (gPlayer.stateFrames >= 1 && gPlayer.stateFrames <= 4 && gPlayerActor.stats->prevState != PLAYER_STATE_POUND &&
            /* unk01A: ROM 0x8016C6C0 `lbu $v0,-0x5556($at)` is
             * gPads + 0x1A */
            gPads[gPadPort].down[PAD_A] != 0 && gControlMode == 1) {
            gPlayerActor.vel.y =
                (f32)(gPlayerActor.vel.y + gPlayerSizeScale * 1.2 / 0.05);
        }
        if (gPads[gPadPort].pressed[PAD_A] != 0 &&
            gPlayerActor.col->unk188 == 0 && gPlayer.stateFrames > 1) {
            /* The ROM keeps gControlMode in $s1 from here (0x8016C780) to the
             * store at the end of the block (0x8016C8B0 `sw $s1`).  Reading
             * the global again at the store reloads it after the calls and
             * is two instructions longer (measured). */
            mode = gControlMode;
            if (mode == 1 && gPlayer.airJumpUsed == 0 && (-13.0f) <= gPlayerActor.vel.y) {
                sfxPlayAt((s16)(randInt(4) + 0xFB), &gPlayerActor.pos,
                              100, 0x80);
                animPlay(&gPlayerActor, 0x42, 0, 0, 1.4f);
                /* The quotient is case 42's `w` (its horizontal length), not the
                 * function-wide `fv`.  0x8016C84C divides into $f22 and 0x8016C870
                 * negates it there with no call between, so the variable crosses a
                 * call somewhere else; fv, hi, nearest and w are the four in $f22.
                 * What picks w is the sqrt temporary: the ROM has it in $f14
                 * (0x8016C824), and it takes its preferences from the variable it
                 * is divided into (global.c expand_preferences).  Only w prefers
                 * $f14, from `atan2Table(vec.y, w)` at 0x80170FB8.  With fv or
                 * nearest the temporary is in $f2; with hi case 33 moves. */
                w = sqrtf(gPlayerActor.vel.x * gPlayerActor.vel.x +
                          gPlayerActor.vel.z * gPlayerActor.vel.z) / 4.0f;
                gPlayerActor.vel.x = gPlayerActor.vel.z = 0.0f;
                actorAccelForward(&gPlayerActor, -w, gPlayerActor.beh->maxSpeed);
                gPlayerActor.vel.y = (f32)(gPlayerSizeScale * 8.0 / 0.05);
                gPlayer.airJumpUsed = mode;
            }
        }
        break;
    case PLAYER_STATE_ON_BALL:    /* 0x8016C8C0 */
        /* the saved gPlayer.gait is case 1's `prevGait`: the ROM holds both in $s0 */
        if (nmeAnimPassed(934.1f, &gPlayerActor) != 0 ||
            nmeAnimPassed(942.0f, &gPlayerActor) != 0 ||
            nmeAnimPassed(9.5e2f, &gPlayerActor) != 0 ||
            nmeAnimPassed(1079.1f, &gPlayerActor) != 0 ||
            nmeAnimPassed(1084.0f, &gPlayerActor) != 0 ||
            nmeAnimPassed(1088.0f, &gPlayerActor) != 0) {
            sfxPlayAt(0x94, &gPlayerActor.pos, 0x78,
                          (s16)(randInt(0x28) + 0x6E));
        } else {
            if (nmeAnimPassed(937.0f, &gPlayerActor) != 0 ||
                nmeAnimPassed(946.0f, &gPlayerActor) != 0 ||
                nmeAnimPassed(954.0f, &gPlayerActor) != 0 ||
                nmeAnimPassed(1082.0f, &gPlayerActor) != 0 ||
                nmeAnimPassed(1086.0f, &gPlayerActor) != 0 ||
                nmeAnimPassed(1.09e3f, &gPlayerActor) != 0) {
                sfxPlayAt(0x95, &gPlayerActor.pos, 0x78,
                              (s16)(randInt(0x28) + 0x6E));
            }
        }
        gBall.beh->moveSpeed = gPlayerActor.beh->moveSpeed;
        /* 0x8016CAA4 -- case 7 cross-jumps into this call */
        if (((gBall.flags & 0x200000) == 0 || gBall.stats->unk09 == 0) &&
            gPads[gPadPort].pressed[PAD_L] != 0 && gControlMode == 1) {
            playerSetState(PLAYER_STATE_BALL);
            break;
        }
        if (gPads[gPadPort].down[PAD_Z] != 0 && gControlMode == 1) {
            playerLetGo();
            break;
        }
        if (gPads[gPadPort].down[PAD_A] == 0 && gControlMode == 1) {
            gPlayer.hopCount = 0;
        }
        if (gPlayer.stateLock == 0 &&
            ((gBall.flags & 0x200000) == 0 || gBall.stats->unk09 == 0) &&
            gPlayer.stateFrames > 1 &&
            (gPlayerActor.pos.y - gBall.pos.y >
                 gBall.radius + gPlayerActor.col->spheres[0].unk18 + 1.0f ||
             gGravity * 3.0f < gBall.vel.y)) {
            playerSetState(PLAYER_STATE_WALK);
            func_801B13CC();
            gBall.owner = NULL;
            gPlayerActor.vel.y = gBall.vel.y;
        }
        actorRoll(&gBall, gBall.vel.x, gBall.vel.z);
        if (0.1 < sqrtf(gBall.vel.x * gBall.vel.x +
                               gBall.vel.z * gBall.vel.z)) {
            gPlayerActor.targetRot.y = angleWrap(
                (f32)(atan2Table(gBall.vel.x, gBall.vel.z) + 3.141592654));
        }
        gPlayerActor.col->unk188 = 1;
        fv = vecXZDist(&gBall.pos, &gBall.prevPos);
        prevGait = gPlayer.gait;
        if (fv < 0.1) {
            if (prevGait != -1) {
                animPlay(&gPlayerActor, 2, 0, 0, 0.0f);
                animPlay(&gPlayerActor, 0x2A, 1, 1, 0.0f);
            }
            gPlayer.gait = -1;
            break;
        }
        gPlayer.gait = 3;
        /* ODDITY: single-use flag (accepted for now by the owner's ruling of
         * 2026-11-26).  0x8016CD74 is `xori $v0,$s0,3; beqz $v0`.  mips.c
         * gen_int_relational emits the XOR only when the comparison's VALUE is
         * wanted; a branch on reg != const is `li; beq`, as at 0x8016CD24 for
         * -1.  Measured as li/beq, two words off: `if (prevGait != 3)`,
         * `!(prevGait == 3)`, `3 != prevGait`, `prevGait - 3`, `prevGait ^ 3`,
         * `(s8)prevGait != 3`, `(prevGait != 3) != 0`, `(prevGait != 3) == 1`,
         * `(prevGait == 3) == 0`, `!!(prevGait != 3)`, `(prevGait != 3) & 1`,
         * `prevGait != 3 ? 1 : 0`, `prevGait != gPlayer.gait`.  Byte-identical to
         * this: the flag computed before the store, and
         * `(prevGait == 3) != (gPlayer.gait == 3)`.  The ROM requires a value;
         * which of those three spellings it was is not decided. */
        chg = prevGait != 3;
        if (chg) {
            if (gPlayerActor.anim->seg == 0x2A) {
                animPlay(&gPlayerActor, 2, 0, 0, (-0.6f));
                animPlay(&gPlayerActor, 0, 1, 1, 0.0f);
            } else {
                animPlay(&gPlayerActor, 0, 1, 0, 0.0f);
            }
        }
        if (gPlayerActor.anim->seg == 2) { break; }
        if (fv > D_801EF454 && gPlayerActor.anim->seg != 1) {
            animPlay(&gPlayerActor, 1, 1, 0, 0.0f);
        } else if (fv <= D_801EF454 && gPlayerActor.anim->seg != 0) {
            animPlay(&gPlayerActor, 0, 1, 0, 0.0f);
        }
        if (gPlayerActor.anim->seg == 0) {
            fv = (f32)(fv / D_801EF450);
        } else {
            fv = (f32)(fv / (D_801EF450 * 3.0f));
        }
        animSetSpeed(&gPlayerActor, fv);
        break;
    case PLAYER_STATE_LUNGE:    /* 0x8016CED0 */
        if (gPlayer.stateFrames == 3) {
            sLungePush = 3.5f;
            playerScaleSize(&gPlayerActor.col->spheres[0].unk1C, 6.5f);
        }
        if (gPlayer.stateFrames >= 4 && gPlayer.stateFrames <= 0x15) {
            gPlayerActor.beh->maxSpeed = 14.0f;
            actorAccelForward(&gPlayerActor, sLungePush, gPlayerActor.beh->maxSpeed);
            sLungePush = (f32)(sLungePush * 0.95);
            gPlayerActor.beh->maxSpeed = 35.0f;
        }
        if (gPlayer.stateFrames == 0x16) {
            playerScaleSize(&gPlayerActor.col->spheres[0].unk1C, 13.0f);
        }
        if (gPlayer.stateFrames == 4) {
            gPlayerActor.vel.y = (f32)(gPlayerActor.vel.y + 6.0);
            sfxPlayAt((s16)(randInt(2) + 0xFF), &gPlayerActor.pos,
                          100, 0x8A);
        }
        if (gPlayerActor.anim->ended != 0 && gPlayerActor.col->unk188 != 0) {
            gPlayerActor.rot.y = gPlayerActor.targetRot.y = gPlayerActor.rot.y;
        }
        break;
    case PLAYER_STATE_EDGE_CLIMB:    /* 0x8016D054 */
        if (gPlayer.stateFrames == 0xA) {
            gPlayerActor.targetRot.y = angleWrap(gPlayerActor.rot.y + 3.141592654);
        }
        /* -0.2f on the fall-through arm (0x8016D0B0 `lui $a1,0xBE4C`), +0.2f on
         * the else (0x8016D0C8, 0x3E4C) */
        if (gPlayer.stateFrames < 0xB) { actorAccelForward(&gPlayerActor, -0.2f, gPlayerActor.beh->maxSpeed); }
        else                  { actorAccelForward(&gPlayerActor, 0.2f, gPlayerActor.beh->maxSpeed); }
        if (gPlayerActor.anim->ended != 0) { playerToIdle(); }
        break;
    case PLAYER_STATE_EDGE_HANG:    /* 0x8016D0EC */
        gPlayerActor.vel = D_801ED3C4;
        vec.x = vec.y = vec.z = 0.0f;
        platCarry(&gPlayerEdgePoint, &vec, &D_801ED3C4, 0, 0, 0, 0, 0x20,
                      gPlayer.unk4BC, gPlayer.unk4BC);
        vecXZCombine(&gPlayerActor.pos, &gPlayerActor.pos, 0.5f,
                      &gPlayerEdgePoint, 0.5f);
        if (gPlayer.stateFrames > 0x14 && gPlayerActor.anim->ended == 0x13 &&
            randInt(200) < 10) {
            animPlay(&gPlayerActor, 0x12, 0, 0, 0.0f);
        }
        if (gPlayer.unk4D4[0]->n.y <= 0.92) { playerSetState(PLAYER_STATE_LEDGE_DROP); }
        gPlayerActor.col->unk188 = 1;
        break;
    case PLAYER_STATE_LEDGE_CLIMB:    /* 0x8016D224 */
        if (nmeAnimPassed(825.0f, &gPlayerActor) != 0) {
            sfxPlayAt(0x9A, &gPlayerActor.pos, 0x5A, 0x80);
        }
        vec.x = vec.y = vec.z = 0.0f;
        platCarry(&gPlayerEdgePoint, &vec, &D_801ED3C4, 0, 0, 0, 0, 0x20,
                      gPlayer.unk4D0, gPlayer.unk4D0);
        vec.x = gPlayerEdgePoint.x - gPlayerActor.pos.x;
        vec.y = gPlayerEdgePoint.y - gPlayerActor.pos.y;
        vec.z = gPlayerEdgePoint.z - gPlayerActor.pos.z;
        vec3AccScaled(&gPlayerActor.pos, &vec, 0.4f);
        if (gPlayerActor.anim->ended == 0x23) { playerToIdle(); }
        break;
    case PLAYER_STATE_LEDGE_GRAB:    /* 0x8016D318 */
        vec.x = vec.y = vec.z = 0.0f;
        platCarry(&gPlayerEdgePoint, &vec, &D_801ED3C4, 0, 0, 0, 0, 0x20,
                      gPlayer.unk4D0, gPlayer.unk4D0);
        gPlayer.probe.pos.y = gPlayer.probe.pos.y - gPlayer.ledgeDepth;
        gPlayerActor.vel.y = 0.0f;
        if (gPlayer.stateFrames < 0xB) {
            vecXZSub(&vec, &gPlayerEdgePoint, &gPlayerActor.pos);
            vec.x = vec.x * sLedgePull;
            vec.z = vec.z * sLedgePull;
            vec.y = (gPlayerEdgePoint.y + D_801EF440) - gPlayerActor.pos.y;
            vec3AccScaled(&gPlayerActor.pos, &vec, 0.4f);
        }
        break;
    case PLAYER_STATE_LAND:    /* 0x8016D420 */
        if (gPlayerActor.anim->ended != 0) {
            playerToIdle();
        }
        break;
    case PLAYER_STATE_LEDGE_DROP:    /* 0x8016D444 */
        if (gPlayer.stateFrames > 3) {
            /* One compound assignment with the macro clamp.  0x8016D474 copies
             * the compared unk070 ($f2) into the += operand ($f6), the three arms
             * add into a fresh $f0 and one store at 0x8016D528 goes through the
             * unk0D8 loaded for the test ($v1), while the clamp's second
             * evaluation reloads everything (0x8016D4D0). */
            if (gPlayerActor.col->spheres[0].unk1C != gPlayerActor.col->spheres[0].unk18) {
                gPlayerActor.col->spheres[0].unk18 += MIN(MAX(-gPlayerActor.beh->sphereRate,
                    (gPlayerActor.col->spheres[0].unk1C -
                     gPlayerActor.col->spheres[0].unk18) / 4.0f),
                    gPlayerActor.beh->sphereRate);
            }
            if (gPlayerActor.stats->prevState == PLAYER_STATE_EDGE_HANG && gPlayer.stateFrames < 6) {
                actorAccelForward(&gPlayerActor, 1.0f, gPlayerActor.beh->maxSpeed);
            }
        }
        if (gPlayer.stateFrames == 3) {
            playerScaleSize(&gPlayerActor.col->spheres[0].unk1C, 13.0f);
            gPlayerActor.flags = gPlayerActor.flags | 1;
            if (gPlayerActor.stats->prevState == PLAYER_STATE_EDGE_HANG) {
                actorAccelForward(&gPlayerActor, 4.0f, gPlayerActor.beh->maxSpeed);
            } else {
                actorAccelForward(&gPlayerActor, -4.0f, gPlayerActor.beh->maxSpeed);
            }
        }
        break;
    case 30:    /* 0x8016D604 */
        if (gPlayer.stateFrames < 5) {
            /* The += comes FIRST: ROM 0x8016D654 `la $a0,D_8029F9B0` + lwc1/swc1
             * 0($a0), with unk058.* and flags absolute.  cse1 anchors a symbol at
             * the first member address it sees in the block, so unk034.y has to
             * be the first gBall member referenced; written after the
             * zeroing it comes out absolute. */
            gBall.pos.y += D_801EF458;
            gBall.vel.x = gBall.vel.y = gBall.vel.z = 0.0f;
            gBall.flags = gBall.flags & ~1;
            gPlayerActor.vel.x = gPlayerActor.vel.x * 0.9;
            gPlayerActor.vel.y = gPlayerActor.vel.y * 0.9;
            gPlayerActor.vel.z = gPlayerActor.vel.z * 0.9;
            break;
        }
        if (gPlayer.stateFrames == 5) {
            gBall.flags = gBall.flags | 1;
            sfxPlayAt(0xA8, &gPlayerActor.pos, 100, 0x80);
            gBall.targetRot.y = gPlayerActor.rot.y;
            gBall.rot.y = gPlayerActor.rot.y;
            func_801B13CC();
            gBall.vel.y = (f32)(gPlayerActor.beh->mass * 13.5 /
                (5.0f < gBall.beh->mass
                     ? (f64)gBall.beh->mass : 5.0));
            gBall.vel.x = gBall.vel.z = 0.0f;
            gBall.col->planes[0] = NULL;
            actorAccelForward(&gBall,
                          (f32)(gPlayerActor.beh->mass * 3.0 / gBall.beh->mass),
                          gBall.beh->maxSpeed);
            actorRoll(&gBall, gBall.vel.x, gBall.vel.z);
            gPlayerActor.vel = D_801ED3C4;
            gPads[gPadPort].down[PAD_Z] = 0;
            gPads[gPadPort].sincePressed[PAD_Z] = 1000;
            gPlayer.unk504 = 10;
            if (gPlayerStats[18] != 0) {
                gBallState.unk1A = 1;
            }
            break;
        }
        /* 0x8016D8A4 */
        if (playerCanEnterState(PLAYER_STATE_WALK) != 0) { playerSetState(PLAYER_STATE_WALK); }
        break;
    case 31:    /* 0x8016D8C4 */
        if (gPlayerStats[19] != 0 || (gPlayerStats[18] != 0 && gBallState.unk1A > 0x31)) {
            vecXZSub(&vec, &gBall.pos, &gPlayerActor.pos);
            if (1.0e1f < sqrtf(vec.x * vec.x + vec.z * vec.z)) {
                gPlayerActor.targetRot.y = angleWrap(atan2Table(vec.x, vec.z));
            }
        }
        if (5.9 < gPlayerActor.rot.x || gPlayerActor.rot.x < 4.0f) {
            /* unk084.x is stored first (0x8016D9DC, absolute), unk078 second
             * (0x8016D9E0, through the $s0 the test loaded it with). */
            gPlayerActor.rot.x = gPlayerActor.targetRot.x =
                angleWrap((f32)(gPlayerActor.rot.x - 0.24));
        }
        dy = gBall.pos.y - gPlayerActor.pos.y;
        if (dy > 0.0f ? dy < 15.0f : -dy < 15.0f) {
            if (vecXZDist(&gBall.pos, &gPlayerActor.pos) <
                (gBall.col->spheres[0].unk18 + gPlayerActor.col->spheres[0].unk18) - 18.0f) {
                sfxPlayAt(0xAB, &gPlayerActor.pos, 0x46, 0x8A);
                gPlayerActor.stats->state = PLAYER_STATE_AIM_HIGH;
                gPlayerActor.stats->prevState = 0x1F;
                gBall.vel.x = gBall.vel.x * 0.0f;
                gBall.vel.y = gBall.vel.y * 0.0f;
                gBall.vel.z = gBall.vel.z * 0.0f;
                gPlayer.stateFrames = 0;
                break;
            }
        }
        if (playerBallInReach() == 0) {
            gBall.owner = NULL;
            playerToIdle();
            break;
        }
        /* The height difference and, below, the distance are ONE variable, and it
         * is not this case's own: the ROM keeps both in $f22 (0x8016DB4C,
         * 0x8016DCE8), a call-saved register, although neither value crosses a
         * call here, and copies the sqrt result into it (`mov.s $f22,$f2`) rather
         * than computing it there.  A variable of this case's own that holds only
         * the distance is tied to the sqrt temporary and the copy disappears (the
         * section is then a word short); one that holds both keeps the copy but
         * is given a call-clobbered register.  It is the function-wide float,
         * which crosses calls in cases 1 and 20.  With it in $f22 the coordinate
         * temporaries fall into the ROM's registers by themselves ($f20 z, $f24 x,
         * $f26 60.0). */
        fv = gBall.pos.y - gPlayerActor.pos.y;
        if (fv < 6.0e1f) {
            vec.x = gPlayerActor.pos.x - gBall.pos.x;
            vec.y = gPlayerActor.pos.y - gBall.pos.y;
            vec.z = gPlayerActor.pos.z - gBall.pos.z;
            if (vec.x * vec.x + vec.z * vec.z < 2.5e2f) {
                pull = (6.0e1f - fv) / 1.2e2f;
                /* Scale, double y, add to one actor, clear y, subtract from the
                 * other (0x8016DBCC..0x8016DC3C: vec.y is stored three times).
                 * The ROM fixes: z scaled last, the doubling straight after the
                 * scale, x and y added before z, every add before every subtract,
                 * x subtracted before z. */
                vec.x = vec.x * pull;
                vec.y = vec.y * pull;
                vec.z = vec.z * pull;
                vec.y = vec.y + vec.y;
                gBall.pos.x = gBall.pos.x + vec.x;
                gBall.pos.y = gBall.pos.y + vec.y;
                gBall.pos.z = gBall.pos.z + vec.z;
                vec.y = 0.0f;
                gPlayerActor.pos.x = gPlayerActor.pos.x - vec.x;
                gPlayerActor.pos.y = gPlayerActor.pos.y - vec.y;
                gPlayerActor.pos.z = gPlayerActor.pos.z - vec.z;
                if (gPlayer.unk508->act.scale.x <= 0.001) {
                    /* Member stores, and that is why the ROM RELOADS all six coords
                     * below (0x8016DC74..DCA4): a member's address is a pseudo set
                     * inside this block, so when cse skips the block
                     * (invalidate_skipped_set) the store's address "varies",
                     * nonscalar is promoted to all, and every memory value is
                     * dropped.  A scalar global store has a constant address and
                     * leaves them cached. */
                    gCamera.unk178 = 2;
                    gCamera.unk174 = 0.0f;
                }
                /* y LAST, z before x.  The .y addresses are the cse anchors (first
                 * referenced, in the 60.0 test: $a0/$v1 at 0x8016DB34).  When cse1
                 * rescans this join block on its own, a .y access re-teaches it the
                 * anchor's constant (REG_EQUAL on the fresh address pseudo) and any
                 * sibling read AFTER it is rewritten to the sibling's old address
                 * register -> 4($a0) instead of the ROM's absolute load; x,y,z and
                 * every other order with y early does that.  x,z,y keeps them
                 * absolute but swaps $f6/$f8 for the x and y differences. */
                vec.z = gPlayerActor.pos.z - gBall.pos.z;
                vec.x = gPlayerActor.pos.x - gBall.pos.x;
                vec.y = gPlayerActor.pos.y - gBall.pos.y;
                fv = sqrtf(vec.x * vec.x + vec.y * vec.y + vec.z * vec.z);
                if (fv < gBall.speed) {
                    /* The quotient is a value of its own: `div.s $f4,$f22,$f0`
                     * (0x8016DCFC) leaves the distance in $f22, and the scale k
                     * above was in $f2. */
                    speedScale = fv / gBall.speed;
                    gBall.vel.x = gBall.vel.x * speedScale;
                    gBall.vel.y = gBall.vel.y * speedScale;
                    gBall.vel.z = gBall.vel.z * speedScale;
                }
            }
        }
        break;
    case PLAYER_STATE_CAST:    /* 0x8016DD44 */
        if (gPlayerStats[PSTAT_CAST] != 0xF) {
            gPlayerActor.vel.x = gPlayerActor.vel.x * 0.6;
            gPlayerActor.vel.y = gPlayerActor.vel.y * 0.6;
            gPlayerActor.vel.z = gPlayerActor.vel.z * 0.6;
        }
        if (gPlayerActor.stats->prevState == PLAYER_STATE_AIR && gPlayer.stateFrames < 0x1E) {
            gPlayerActor.vel.y = 0.0f;
        }
        switch (gPlayerStats[PSTAT_CAST]) {
        case -1:
        case 7: case 8: case 9: case 10:
        case 11: case 12: case 13: case 14:
            if (gPlayer.stateFrames != 8) { break; }
            sfxPlayAt(0xB0, &gPlayerActor.pos, 0x64, 0x80);
            bulletFire(&gPlayerActor, 0, 1);
            gPlayerActor.targetRot.y = gPlayerActor.rot.y;
            break;
        case 0: case 1: case 2:
            if (gPlayer.stateFrames != 0xA) { break; }
            sfxPlayAt(0xB0, &gPlayerActor.pos, 0x64, 0x80);
            bulletFire(&gPlayerActor, 2, 1);
            gPlayerActor.targetRot.y = gPlayerActor.rot.y;
            break;
        case 3: case 4: case 5: case 6:
            if (nmeAnimPassed(561.0f, &gPlayerActor) == 0) { break; }
            sfxPlayAt(0xB0, &gPlayerActor.pos, 0x64, 0x80);
            bulletFire(&gPlayerActor, 1, 1);
            gPlayerActor.targetRot.y = gPlayerActor.rot.y;
            break;
        default:
            break;
        }
        break;
    case 33:    /* 0x8016DEE0 */
        /* No locals.  Each store's address pseudo is made before its right-hand
         * side (`la $a0` at 0x8016DF04, `addiu $a2,$a0,0xC` at 0x8016DF40, the
         * second related to the first by cse), and because the conditions read
         * gPlayer.unk50C from memory the conditional may not use the MEM as its
         * target (expr.c safe_from_p) -> one store per statement, after the join.
         * With unkE4 copied into a local first the MEM is the target and each arm
         * stores for itself (measured). */
        gPlayer.sfx[1].level = MIN(gPlayer.unk50C * 60.0f + 60.0f, 220.0f);
        gPlayer.sfx[1].pitch = MIN(MAX(10.0f, gPlayer.unk50C * 200.0f - 50.0f), 200.0f);
        gPlayer.unk50C = gPlayer.unk50C * 0.95;
        if (gPads[gPadPort].down[PAD_A] != 0 && gControlMode == 1) {
            dv = gPlayer.unk50C + gGravity * 0.06;
            if (gGravity * 1.001 < dv) { dv = gGravity * 1.001; }
            gPlayer.unk50C = dv;
        }
        g = gPlayer.unk50C;
        if (g < gGravity * 0.25) { g = gGravity * 0.25; }
        gPlayer.unk50C = g;
        if (gControlMode == 1) {
            if (gPads[gPadPort].down[PAD_B] != 0) {
                gb = gPads[gPadPort].stickMag / 300.0f;
                gPlayerActor.targetRot.x =
                    angleWrap(gb < 0.6 ? gb + 3.141592654 : 3.7415926f);
                gPlayerActor.vel.x = gPlayerActor.vel.x * 0.85;
                gPlayerActor.vel.z = gPlayerActor.vel.z * 0.85;
                gPlayerActor.beh->moveSpeed = 2.3333333f;
                gPlayerActor.flags = gPlayerActor.flags & ~1;
                gPlayerActor.vel.y = gPlayerActor.vel.y * 0.98;
                gPlayer.unk50C = gPlayer.unk50C * 0.8 + gGravity * 0.8 * 0.2;
            } else {
                gc = gPads[gPadPort].stickMag / 90.0f;
                gPlayerActor.targetRot.x =
                    /* 3.84159255f, NOT 3.8415927f: cc1n64 rounds "3.8415927f" to 0x4075DCA8,
                     * the ROM pool word at 0x80108018 is 0x4075DCA7 (pi+0.7 rounded in f32). */
                    angleWrap(gc < 0.7 ? gc + 3.141592654 : 3.84159255f);
                gPlayerActor.flags = gPlayerActor.flags | 1;
                if (gPads[gPadPort].downPrev[PAD_B] == 0) {
                    g = angleWrap(gPlayerActor.rot.x - 3.141592654);
                    gPlayerActor.vel.y = gPlayerActor.vel.y +
                        gPlayer.unk50C * (1.0 - g / 1.8);
                }
            }
        } else {
            gPlayerActor.targetRot.x = 3.1415927f;
        }
        if (gBallState.ownerTimer == 0 && gBall.owner == NULL &&
            (gBall.flags & 0x40000000) != 0) {
            gBall.owner = &gPlayerActor;
            gPlayer.unk23 = 0;
            gPlayer.unk504 = sBlendFrames - 1;
        }
        if (gBall.owner == &gPlayerActor && gBallState.ownerTimer == 0) {
            func_801B2A1C();
            hi = gGravity * 5.0f *
                 (gPlayerActor.beh->mass /
                  (gPlayerActor.beh->mass + gBall.beh->mass * 3.0f / 4.0f));
            gPlayerActor.beh->moveSpeed = hi;
            lo = -gGravity * 6.0f *
                 ((gPlayerActor.beh->mass + gBall.beh->mass / 2.0f) /
                  gPlayerActor.beh->mass);
            vec.x = 0.0f;
            vec.z = 0.0f;
            if (gBall.col->unk18A != 0) {
                gBall.flags = gBall.flags | 1;
                gBall.vel = gPlayerActor.vel;
                vec.y = gBall.col->spheres[0].unk18 + -9.0f;
                lo = -gGravity;
                vec3RotateAxis(&vec, &vec,
                              angleWrap(gPlayerActor.rot.x - 3.141592654), 0);
                vec3RotateY(&vec, &vec, gPlayerActor.rot.y);
                /* The two arms are separate copies down to the call; jump2 merges
                 * only the tail from `addu $a1,$a0` (0x8016E680), which is where
                 * arm 1's `j` lands.  One assignment per member, in x, y, z order:
                 * the ROM has a single `swc1 ,0x3C($sp)` on each path (0x8016E6A4),
                 * and flow.c drops a first store only when no MEM is read before
                 * the second (last_mem_set), so `vec2.y = a; vec2.y = vec2.y + b`
                 * leaves two.  The other five orders differ in registers.
                 * blend / blendb: `mtc1 $v0,$f8; cvt.s.w $f8,$f8; div.s $f8,$f8,$f0`
                 * in both arms is local-alloc tying the conversion to its
                 * destination, which needs a pseudo confined to one basic block.
                 * One variable set in both arms goes to global-alloc ($f10).  Two block-local variables and no variable at
                 * all (the quotient written twice in the call) give the same
                 * bytes. */
                blend = (f32)gPlayer.unk504 / (f32)sBlendFrames;
                vec2.x = gBall.pos.x + vec.x;
                vec2.y = gBall.pos.y + vec.y;
                vec2.z = gBall.pos.z + vec.z;
                vec3Combine(&gPlayerActor.pos, &gPlayerActor.pos, blend, &vec2,
                              1.0f - blend);
            } else {
                gBall.flags = gBall.flags & ~1;
                gBall.vel = gPlayerActor.vel;
                vec.y = -(gBall.col->spheres[0].unk18 + -9.0f);
                vec3RotateAxis(&vec, &vec,
                              angleWrap(gPlayerActor.rot.x - 3.141592654), 0);
                vec3RotateY(&vec, &vec, gPlayerActor.rot.y);
                blendb = (f32)gPlayer.unk504 / (f32)sBlendFrames;
                vec2.x = gPlayerActor.pos.x + vec.x;
                vec2.y = gPlayerActor.pos.y + vec.y;
                vec2.z = gPlayerActor.pos.z + vec.z;
                vec3Combine(&gBall.pos, &gBall.pos, blendb, &vec2,
                              1.0f - blendb);
            }
            if (gPads[gPadPort].down[PAD_Z] != 0 &&
                gBall.col->unk18A == 0) {
                gBallState.ownerTimer = 6;
                gCamera.follow = &gPlayerActor.pos;
                gCamera.lead = &gPlayerActor.vel;
                gBall.flags = gBall.flags | 1;
            }
        } else {
            hi = gGravity * 6.0f;
            lo = -gGravity * 5.0f;
        }
        if (gPlayerActor.vel.y < lo) {
            gPlayerActor.vel.y = lo;
        } else if (hi < gPlayerActor.vel.y) {
            gPlayerActor.vel.y = hi;
        }
        break;
    case PLAYER_STATE_TAKE_BALL:    /* 0x8016E790 */
        for (i = 0; i < 4; i++) {
            /* The two positions go to VDOT as addresses.  ROM 0x8016E794..A8
             * hoists &gBall.pos ($s0) and &gPlayerActor.pos ($a0, with
             * &gPlayerActor derived as $a0-0x34), reads .x through them and .y/.z
             * ABSOLUTELY inside the loop: an address taken explicitly is a pseudo
             * whose constant cse1 knows, so x stays (mem (reg p)) and y/z fold to
             * constant addresses in find_best_addr.  Direct members would read
             * 0/4/8 off one hoisted register.  (This site had two block-local
             * pointers until the shared macros existed; the bytes are the same.) */
            plane = gPlayerActor.col->planes[i];
            if (plane != NULL) {
                if ((VDOT(&gPlayerActor.pos, &plane->n) + plane->d) *
                    (VDOT(&gBall.pos, &plane->n) + plane->d) < 0.0f) {
                    playerToIdle();
                    if (gBall.owner == &gPlayerActor) { gBall.owner = NULL; }
                    break;
                }
            }
        }
        if (gPlayerActor.stats->state != PLAYER_STATE_TAKE_BALL) { break; }
        actorSteerAngle(&gPlayerActor, 1);
        gPlayerActor.col->spheres[0].unk1C = (f32)(gBall.col->spheres[0].unk1C + 0.05);
        platCarry(&gPlayerEdgePoint, &vec, &D_801ED3C4, 0, 0, 0, 0, 0x20,
                      gPlayer.unk4BC, gPlayer.unk4BC);
        if (gPlayerActor.anim->ended != 0) {
            gBall.pos = gPlayerEdgePoint;
            gBall.pos.y = (f32)(gBall.pos.y +
                (gBall.radius - gPlayerActor.scale.x * 13.0 / 0.05));
            playerSetState(PLAYER_STATE_BALL);
            break;
        }
        vec.x = D_802901F0.x - gPlayerEdgePoint.x;
        vec.y = D_802901F0.y - gPlayerEdgePoint.y;
        vec.z = D_802901F0.z - gPlayerEdgePoint.z;
        if ((f32)(gPlayerActor.anim->segs[8].first +
                  (gPlayerActor.anim->segs[8].last -
                   gPlayerActor.anim->segs[8].first) / 2) < gPlayerActor.anim->frame) {
            vec3AccScaled(&gPlayerActor.pos, &vec, -0.15f);
            gPlayerActor.pos.y = (gBall.pos.y + gPlayerActor.pos.y) / 2.0f;
            if (9.0 < gBall.radius) {
                gPlayerActor.pos.y = (f32)(gPlayerActor.pos.y + (gBall.radius - 9.0));
            }
            vecXZCopy(&gBall.pos, &gPlayerActor.pos);
        } else {
            vec3AccScaled(&gPlayerActor.pos, &vec, (f32)(0.4 / gPlayer.stateFrames));
        }
        D_8028FBC0.y = gPlayerActor.pos.y;
        break;
    case PLAYER_STATE_SLIDE:    /* 0x8016EAFC */
        if (playerCanEnterState(PLAYER_STATE_LEDGE_GRAB) != 0) {
            playerSetState(PLAYER_STATE_LEDGE_GRAB);
            break;
        }
        if (gPlayer.unk530 == 1) { break; }
        if (gPlayer.stateFrames == 4) { animSetSpeed(&gPlayerActor, 0); }
        /* The ROM's constant is the f64 at 0x80108094 (3FB999999999999A = 0.1);
         * splat labels 0x80108090 as a .double and 0x80108098 as a .float, so the
         * real literal straddles that boundary -- same class of rodata mis-split
         * as jtbl_80107BA8. Spelled as the literal here. */
        if (0.1 < sqrtf(gPlayerActor.vel.x * gPlayerActor.vel.x +
                        gPlayerActor.vel.z * gPlayerActor.vel.z)) {
            if (gPlayerActor.col->planes[0] != NULL &&
                gPlayerActor.col->unk188 == 0) {
                gPlayerActor.targetRot.y = angleWrap(
                    atan2Table(gPlayerActor.col->planes[0]->n.x,
                                  gPlayerActor.col->planes[0]->n.z));
                if (gPlayerActor.speed != 0.0f && gPlayerActor.speed < 5.0f) {
                    /* 2nd arg is unk084.y -- the angleWrap result just stored to it.  ROM
                     * 0x8016EBF0 `mov.s $f14,$f0` keeps that value in the arg register and
                     * stores it from $f14; the old `0.1` 2nd arg emitted a spurious extra pool
                     * literal (0.1f) and broke the pool order from 0x801080A0 on. */
                    if (angleDist(gPlayerActor.rot.y, gPlayerActor.targetRot.y) < 0.1) {
                        slideScale = (gPlayerActor.speed + 1.5) / gPlayerActor.speed;
                        /* VSCALE, with the vector's address as its operand: plain
                         * members cannot give the ROM's 0($s0) / absolute /
                         * absolute here (measured: the function changes length).
                         * .z already has an address pseudo from the sqrtf test,
                         * and when cse1 rescans from the label after that test a
                         * plain `.x` access ahead of it turns `.z` into 8($s0)
                         * (measured; z-first orders keep it absolute but emit z
                         * first).  Through the taken address no member address
                         * pseudo is created, so y and z fold to constants. */
                        VSCALE(&gPlayerActor.vel, slideScale);
                    }
                }
            } else {
                gPlayerActor.targetRot.y = angleWrap(
                    atan2Table(gPlayerActor.vel.x, gPlayerActor.vel.z));
            }
            /* inside the speed test: ROM 0x8016EBA0 `bc1f` goes to the tail,
             * not to the unk000 test at 0x8016ECDC */
            if (gPlayerActor.col->planes[0] != NULL) {
                vec3AddScaled(&vec, &gPlayerActor.pos, gPlayerActor.col->planes[0],
                              (f32)(-gPlayerActor.radius * 0.88));
                vec.x = vec.x + (f32)(randInt(7) - 3);
                vec.z = vec.z + (f32)(randInt(7) - 3);
                vec2.x = (f32)(gPlayerActor.vel.x / 1.4);
                vec2.y = 2.0f;
                vec2.z = (f32)(gPlayerActor.vel.z / 1.4);
                pclSpawn(0, &vec, &vec2, 0, 0);
            }
        }
        break;
    case PLAYER_STATE_RIDE:    /* 0x8016EDD0 */
        gPlayerActor.owner->targetRot = gPlayerActor.targetRot;
        actorSteerAngle(gPlayerActor.owner, 1);
        gNmes[gPlayerActor.owner->stats->enemyIndex].ai.pause = 10;
        if (gPads[gPadPort].down[PAD_A] == 0 && gControlMode == 1) {
            gPlayer.hopCount = 0;
        }
        playerRideUpdate();
        if (gPads[gPadPort].down[PAD_A] != 0 && gControlMode == 1 &&
            gPlayerActor.owner->col->unk188 != 0 && gPlayer.actionDelay == 0 &&
            gPlayer.stateFrames > 5) {
            if (gPlayer.hopCount == 0) {
                animPlay(gPlayerActor.owner, 10, 0, 0, 0.0f);
                animPlay(gPlayerActor.owner, 7, 0, 1, 0.0f);
                gPlayer.actionDelay = 5;
            } else {
                gPlayer.actionDelay = 1;
                animPlay(gPlayerActor.owner, 7, 0, 0, 0.0f);
                sfxPlayAt(0x13, &gPlayerActor.pos, 100, 0x80);
            }
        }
        /* 0x8016EF98 and 0x8016EFB8 both go to 0x80170238, the unk038 test, not to
         * the tail and not to the unk058.y store: the countdown block is nested,
         * the store belongs to the `== 0` arm, and the unk038 test always runs. */
        if (gPlayer.actionDelay != 0) {
            gPlayer.actionDelay = gPlayer.actionDelay - 1;
            if (gPlayer.actionDelay == 0) {
                sfxPlayAt(0x13, &gPlayerActor.pos, 100, 0x80);
                if (gPlayer.hopCount < 0xF) { gPlayer.hopCount = gPlayer.hopCount + 4; }
                gPlayerActor.owner->vel.x = gPlayerActor.owner->vel.y =
                    gPlayerActor.owner->vel.z = 0.0f;
                gPlayerActor.owner->vel.y = (f32)(gPlayer.hopCount + 8);
            }
        }
        /* the same statement ends case 40; jump2 cross-jumps the two copies and
         * keeps case 40's (0x80170238), so no goto is needed */
        if (gPads[gPadPort].pressed[PAD_Z] != 0 && gControlMode == 1) {
            playerLetGoRide();
        }
        break;
    case 44:    /* 0x8016F02C */
        if ((f32)gPlayer.stateFrames <= D_801EEC04) {
            D_8029F398[gPlayer.stateFrames].x = D_8029020C->act.pos.x - gPlayerActor.pos.x;
            D_8029F398[gPlayer.stateFrames].y = D_8029020C->act.pos.y - gPlayerActor.pos.y;
            D_8029F398[gPlayer.stateFrames].z = D_8029020C->act.pos.z - gPlayerActor.pos.z;
            /* Element unk12 + 1 through its address: indexed in place,
             * `D_8029F398[unk12 + 1].x`, this block is three instructions
             * longer (measured). */
            (&D_8029F398[gPlayer.stateFrames + 1])->x = D_8029020C->act.pos.x - gPlayerActor.pos.x;
            (&D_8029F398[gPlayer.stateFrames + 1])->y = D_8029020C->act.pos.y - gPlayerActor.pos.y;
            (&D_8029F398[gPlayer.stateFrames + 1])->z = D_8029020C->act.pos.z - gPlayerActor.pos.z;
            pick = gPlayer.stateFrames;
        } else if (D_8029020C != NULL) {
            D_8029020C->target = 0;
            D_8029020C->act.vel.x = D_8029020C->act.vel.y = D_8029020C->act.vel.z = 0.0f;
            pick = (s32)((D_801EEC04 + D_801EEC04) - (f32)gPlayer.stateFrames + 1.0f);
            if (pick >= 0) {
                /* The element through its address again.  0x8016F1BC: `la $v1`
                 * sits between the first shift and the rest of pick*12, and the
                 * three members are 0/4/8 off the sum.  As an lvalue the base
                 * is put in a register before the index is scaled;
                 * `p = &D_8029F398[pick]` scales first and sched1's LUID
                 * tie-break then emits the `la` last.  Plain
                 * `D_8029F398[pick].x` is three instructions longer (measured).
                 * Three sites in this function reach an array element this way
                 * (two here, one in case 40); a macro or inline taking the
                 * element's address would explain it, and the ROM cannot say
                 * which. */
                D_8029020C->act.pos.x = (&D_8029F398[pick])->x + gPlayerActor.pos.x;
                D_8029020C->act.pos.y = (&D_8029F398[pick])->y + gPlayerActor.pos.y;
                D_8029020C->act.pos.z = (&D_8029F398[pick])->z + gPlayerActor.pos.z;
                D_8029020C->sub[0].pos = D_8029020C->act.pos;
            }
        }
        /* ODDITY: `pick` IS READ UNASSIGNED on one path (accepted for now by the
         * owner's ruling of 2026-11-26).  When the first test above fails and
         * D_8029020C is NULL neither arm runs and nothing has assigned pick.  The
         * ROM does exactly that: 0x8016F050 `bc1f 0x8016F16C`, 0x8016F16C..74
         * `lw $a2,D_8029020C; beqz $a2,0x8016F228`, and 0x8016F228 is
         * `bltz $s6,0x8016F360`, the loop's entry test on pick's register.  $s6
         * is written at 0x8016F160 (first arm) and 0x8016F1B4 (second arm) and
         * nowhere else outside case 1; on this path it still holds whatever the
         * caller left in it.  An initialisation of either kind (`pick = -1` ahead
         * of the tests, or an else arm) puts an instruction where the ROM has
         * none.
         * No `if (pick >= 0)` around the loop either: 0x8016F1B8 branches to the
         * entry test at 0x8016F228 instead of past it, which thread_jumps would
         * have done had `i = 0` not stood between the label and the test. */
        for (i = 0; i <= pick; i++) {
            if (i < pick) {
                /* 0x8016F258..278: the entry copy of the test runs `mov.s $f0,$f22`
                 * and the body's division uses the test's own $f0/$f2 on both
                 * paths.  That is cse_around_loop, which needs the quotient to be
                 * the first thing in a loop whose test is at the bottom. */
                for (j = 0; (f32)j < D_801EEC00; j++) {
                    u = (f32)j / D_801EEC00;
                    vec3Combine(&vec, &D_8029F398[i], u,
                                  &D_8029F398[i + 1], 1.0f - u);
                    /* VADD with the player's position as an address, as in
                     * case 34 (the else arm below matches with plain members).
                     * ROM 0x8016F29C..2C0 reads all three player coords
                     * ABSOLUTELY inside this loop.  A taken address does that in
                     * a loop WITH a call: cse1 folds y and z to constant
                     * addresses, and loop.c's single-use replacement (loops with
                     * calls only) folds the one remaining use of the address
                     * into x.  Direct members would hoist the anchor and read
                     * 0/4/8 off it. */
                    VADD(&vec, &vec, &gPlayerActor.pos);
                    func_80177888(&vec);
                }
            } else {
                /* ROM 0x8016F308 walks the element address in $s3 (+0xC).  The
                 * element through its address, as above; indexed in place the
                 * function changes length (measured). */
                vec.x = (&D_8029F398[i])->x + gPlayerActor.pos.x;
                vec.y = (&D_8029F398[i])->y + gPlayerActor.pos.y;
                vec.z = (&D_8029F398[i])->z + gPlayerActor.pos.z;
                func_80177888(&vec);
            }
        }
        /* 0x8016F368/374 go to 0x8016F79C, the first of the two closing tests,
         * not to the tail: everything up to there is inside this `if`. */
        if (D_8029020C != NULL && D_8029020C->prev != 0) {
            /* 0x8016F3F0: every access refolds `lui 0x802A; addu $at,$at,$s0` with the
             * 0x80299700 base in the %lo, so $s0 is the byte INDEX, not a pointer --
             * the C indexes the array directly rather than walking a pointer. And
             * 0x8016F408 recomputes unk030 + 10.0 AFTER the call, so it is not a
             * named temp. */
            for (i = 0; i < gNmeCount; i++) {
                if (D_802901FC == 0 && gNmes[i].actor.unk22 == 1 &&
                    gNmes[i].actor.radius <= D_801EEC14[0]) {
                    if (vec3DistSq(&gNmes[i].actor.pos, &D_8029020C->act.pos) <
                        (gNmes[i].actor.radius + 1.0e1f) *
                        (gNmes[i].actor.radius + 1.0e1f)) {
                        gNmes[i].actor.unk22 = 10;
                        gNmes[i].ai.flags = gNmes[i].ai.flags | 0x400;
                        D_8029020C->target = 0;
                        if (D_801EEC04 >= (f32)gPlayer.stateFrames) {
                            D_801EEC04 = (f32)gPlayer.stateFrames;
                        }
                        D_802901FC = 1;
                    }
                }
                if ((gNmes[i].ai.flags & 0x400) != 0) {
                    ta = (f32)gPlayer.stateFrames / (D_801EEC04 + D_801EEC04);
                    vec3Combine(&gNmes[i].actor.pos, &D_8029020C->act.pos, ta,
                                  &gNmes[i].actor.pos, 1.0f - ta);
                }
            }
            for (group = gGaribGpList.sentinel.next; group != &gGaribGpList.sentinel; group = group->next) {
                for (garib = group->list.sentinel.next; garib != &group->list.sentinel; garib = garib->next) {
                    /* 0x8016F544/550 go to the `== 10` test at 0x8016F5C8, so that
                     * test is not inside this one. */
                    if (D_802901FC == 0 && garib->state != 0 && garib->unk0F != 10) {
                        if (vec3DistSq(&garib->spr.pos, &D_8029020C->act.pos) <
                            256.0f) {
                            garib->unk0F = 10;
                            if (D_801EEC04 >= (f32)gPlayer.stateFrames) {
                                D_801EEC04 = (f32)gPlayer.stateFrames;
                            }
                            D_802901FC = 1;
                        }
                    }
                    if (garib->unk0F == 10) {
                        tb = (f32)gPlayer.stateFrames / (D_801EEC04 + D_801EEC04);
                        vec3Combine(&garib->spr.pos, &D_8029020C->act.pos, tb, &garib->spr.pos,
                                      1.0f - tb);
                        group->centre.x = group->centre.y = group->centre.z = 0.0f;
                        for (member = group->list.sentinel.next; member != &group->list.sentinel; member = member->next) {
                            group->centre.x = group->centre.x + member->spr.pos.x;
                            group->centre.y = group->centre.y + member->spr.pos.y;
                            group->centre.z = group->centre.z + member->spr.pos.z;
                        }
                        group->centre.x = group->centre.x * (1.0f / (f32)group->list.count);
                        group->centre.y = group->centre.y * (1.0f / (f32)group->list.count);
                        group->centre.z = group->centre.z * (1.0f / (f32)group->list.count);
                        for (member = group->list.sentinel.next; member != &group->list.sentinel; member = member->next) {
                            dist = vec3Dist(&group->centre, &member->spr.pos);
                            if (group->radius < dist) { group->radius = dist; }
                        }
                        group->radius = group->radius + 3.0e1f;
                    }
                }
            }
            if (D_802901FC == 0 && D_8029020C->act.col != NULL &&
                D_8029020C->act.col->unk18A != 0) {
                D_8029020C->target = 0;
                D_8029020C->act.vel.x = D_8029020C->act.vel.y = D_8029020C->act.vel.z = 0.0f;
                if (D_801EEC04 >= (f32)gPlayer.stateFrames) { D_801EEC04 = (f32)gPlayer.stateFrames; }
                D_802901FC = 1;
            }
        }
        if (D_801EEC04 + D_801EEC04 + 1.0f <= (f32)gPlayer.stateFrames) {
            for (i = 0; i < gNmeCount; i++) {
                if ((gNmes[i].ai.flags & 0x400) != 0) {
                    nmeKill(&gNmes[i]);
                    gainLife();
                    sfxPlayAt(0x6F, &gPlayerActor.pos, 100, 0xA0);
                    gPlayerActor.scale.x = (f32)(gPlayerActor.scale.x * 1.4);
                    gPlayerActor.scale.y = (f32)(gPlayerActor.scale.y * 1.4);
                    gPlayerActor.scale.z = (f32)(gPlayerActor.scale.z * 1.4);
                }
            }
        }
        if (D_801EEC04 + D_801EEC04 + 2.0f <= (f32)gPlayer.stateFrames) {
            bullet = D_8029020C;
            D_8029020C = NULL;
            bullet->act.timer = 1;
            playerSetState(0x25);
        }
        break;
    case 37:    /* 0x8016F908 */
        if (nmeAnimPassed(35.0f, &gPlayerActor) != 0 && randInt(0x32) < 5) {
            sfxPlayAt(0xDA, &gPlayerActor.pos, 0x64, 0x76);
        }
        if (gPlayerActor.col->unk188 != 0 && gPlayerActor.col->unk189 == 0) {
            gPlayerActor.vel.x = gPlayerActor.vel.x * 0.25;
            gPlayerActor.vel.z = gPlayerActor.vel.z * 0.25;
        }
        break;
    case 38:    /* 0x8016F9B8 */
        gPlayerActor.damping = 0.9f;
        if (gPlayerActor.col->unk188 == 0) {
            if (gPlayerActor.anim->ended != 8) { break; }
            if (gPlayerActor.col->planes[0] == NULL) { break; }
            if (!(0.0f < gPlayerActor.col->planes[0]->n.y)) { break; }
        }
        if (gPlayerActor.anim->qSeg[0] != -1) { break; }
        if (gPlayerActor.anim->seg != 7) { break; }
        if (!((f32)(gPlayerActor.anim->segs[7].first + 5) <
              gPlayerActor.anim->frame)) { break; }
        sfxPlayAt(0xDA, &gPlayerActor.pos, 0x64, 0x76);
        animPlay(&gPlayerActor, 8, 0, 1, 0.0f);
        break;
    case 39:    /* 0x8016FA98 */
        gPlayerActor.damping = 0.9f;
        if (gPlayer.hopCount != 0) { gPlayer.hopCount = gPlayer.hopCount + 1; }
        if (gPlayerActor.col->unk188 != 0) {
            if (gPlayerActor.col->unk189 == 0) {
                gPlayerActor.vel.x = gPlayerActor.vel.x * 0.25;
                gPlayerActor.vel.z = gPlayerActor.vel.z * 0.25;
            }
            if (nmeAnimPassed(5.0f, &gPlayerActor) != 0) {
                sfxPlayAt(0xDA, &gPlayerActor.pos, 0x32, 0x76);
                gPlayerActor.vel.y = 3.0f;
                actorAccelFacing(&gPlayerActor, 4.0f, gPlayerActor.beh->moveSpeed);
                gPlayer.hopCount = 1;
            }
        }
        if (gPlayerActor.anim->ended != 0) {
            animPlay(&gPlayerActor, 0xF, 0, 0, -gPlayerActor.anim->speed);
        }
        break;
    case 40:    /* 0x8016FBC0 */
        /* The quaternion is the stack variable case 42 also uses: the ROM has it
         * at $sp+0x48 in both (0x8016FC64 `addiu $s1,$sp,0x48`), with case 42's
         * second one at $sp+0x58.  Slots follow declaration order. */
        /* No pointer local shared by this call and the test at 0x8016FFD8: the
         * ROM has unkDC in $a1 here and in $a0 there, and one variable is one
         * register (as one `cx` it conflicted with $v0..$a3 across both uses and
         * went to $t0).  Written in place at both, as case 41 writes the same
         * record; a local at either site alone is byte-identical. */
        func_80145298(gPlayer.ridden->model->root->child,
                      gPlayer.ridden->anim->frame,
                      gPlayer.ridden->anim->segs[gPlayer.ridden->anim->seg].first,
                      gPlayer.ridden->anim->segs[gPlayer.ridden->anim->seg].last,
                      gPlayer.ridden->anim->speed);
        vec.x = 0.0f;
        vec.y = 9.0f;
        vec.z = sqrtf(gPlayer.ridden->vel.x * gPlayer.ridden->vel.x +
                       gPlayer.ridden->vel.z * gPlayer.ridden->vel.z) - 8.0f;
        quatToAxisAngle(&quat, &gPlayerActor.orient);
        vec3RotateAxisAngle(&gPlayer.rideOffset, &vec, &quat);
        /* 0x8016FCAC..0x8016FCE4: the index is loaded first, scaled, the ActCol
         * pointer added to it, and three words copied from +0x58 off the sum.
         * That is the element reached through its address, as case 44 reaches
         * D_8029F398's; `unk058[gPlayer.rideSphere].unk00` adds the other way round and
         * ten instructions differ (measured). */
        gPlayerActor.pos = (&gPlayer.ridden->col->spheres[gPlayer.rideSphere])->unk00;
        vec3RotateQuat(&vec, &gPlayer.rideOffset, &gPlayer.ridden->orient);
        gPlayerActor.pos.x = gPlayerActor.pos.x + vec.x;
        gPlayerActor.pos.y = gPlayerActor.pos.y + vec.y;
        gPlayerActor.pos.z = gPlayerActor.pos.z + vec.z;
        gPlayer.ridden->targetRot.y = gPlayerActor.targetRot.y;
        gPlayerActor.targetRot.y = gPlayerActor.rot.y = gPlayer.ridden->rot.y;
        /* The macro clamp, with the lower bound added on the right: written
         * `D_801EF448 + MIN(..)` the add.s at 0x8016FE3C and 0x8016FE64 come
         * out with their operands exchanged (measured). */
        stickScale = MIN(MAX(gPads[gPadPort].stickMag / 24.0f, 0.0f),
                   D_801EF44C - D_801EF448) + D_801EF448;
        D_801EF444 = stickScale;
        if (gPlayer.ridden->anim->seg == 0xF) {
            /* 0x8016FEB0..0x8016FEFC: the flag is the ENT's unk28, not the Actor's,
             * and it is cleared around the call and set again after it. */
            gPlayer.ridden->anim->speed =
                (f32)(gPlayer.ridden->anim->segs[0xF].speed * stickScale);
            gPlayer.ridden->flags = gPlayer.ridden->flags & ~0x1000000;
            actorAccelForward(gPlayer.ridden, gPlayer.ridden->beh->accel,
                          (f32)(gPlayer.ridden->beh->moveSpeed * stickScale));
            gPlayer.ridden->flags = gPlayer.ridden->flags | 0x1000000;
        } else {
            gPlayerActor.flags &= ~8;
            if (131.0f <= gPlayer.ridden->anim->frame &&
                gPlayer.ridden->anim->frame <= 172.0f) {
                vec.x = gPlayer.ridden->col->spheres[1].unk00.x - gPlayer.ridden->pos.x;
                vec.y = gPlayer.ridden->col->spheres[1].unk00.y - gPlayer.ridden->pos.y;
                vec.z = gPlayer.ridden->col->spheres[1].unk00.z - gPlayer.ridden->pos.z;
                vec3Normalize(&vec);
                vec3AddScaled(&vec2, &gPlayer.ridden->pos, &vec, 13.0f);
                vec3AddScaled(&vec, &gPlayer.ridden->col->spheres[1].unk00, &vec, 13.0f);
                if (gPlayer.ridden->anim->frame <
                    gPlayer.ridden->anim->segs[gPlayer.ridden->anim->seg].speed + 131.0f) {
                    if (sRideBlur != NULL) {
                        if (sRideBlur->prev != NULL) {
                            blurRemove(sRideBlur);
                        }
                    } else {
                        sRideBlur = jalloc(0x578, 1, "Blur");
                    }
                    blurAdd(sRideBlur);
                    blurStart(sRideBlur, &vec, &vec2, 0xFF, 0, 0x1E, 0x1E);
                }
                blurAddSeg(sRideBlur, &vec, &vec2);
            }
            for (i = 0; i < gNmeCount; i++) {
                if (gNmes[i].actor.unk22 == 1 &&
                    &gNmes[i].actor != gPlayer.ridden) {
                    if (vec3Dist(&gNmes[i].actor.pos,
                                      &gPlayer.ridden->col->spheres[1].unk00) <=
                        gNmes[i].actor.radius +
                            gPlayer.ridden->col->spheres[1].unk18 + 5.0f) {
                        nmeKill(&gNmes[i]);
                    }
                }
            }
        }
        D_801ED3E0.w = gPlayerActor.rot.y;
        axisAngleToQuat(&quat, &D_801ED3E0);
        quatMul(&gPlayerActor.orient, &quat, &gPlayerActor.orient);
        /* unk036 (ROM 0x801701C0 lbu +0x36), not unk03A. */
        if (gPads[gPadPort].pressed[PAD_A] != 0 &&
            gPlayer.ridden->col->unk188 != 0) {
            animPlay(gPlayer.ridden, 0, 0, 0, 0.0f);
            animPlay(gPlayer.ridden, 0xF, 1, 1,
                          gPlayer.ridden->anim->segs[0xF].speed *
                              D_801EF444);
        }
        if (gPads[gPadPort].pressed[PAD_Z] != 0 && gControlMode == 1) {
            playerLetGoRide();
        }
        break;
    case 41:    /* 0x80170288 */
        playerFootsteps();
        if (gPlayerActor.anim->seg == 0xD || gPlayerActor.anim->seg == 0x17) {
            gPlayerActor.vel.x = gPlayerActor.vel.y = gPlayerActor.vel.z = 0.0f;
            /* indexed in place and with unk4C on the left: 0x801702EC adds
             * index*12 + base (a pointer local gives base + index) and 0x80170314
             * loads unk4C ahead of the int->double conversions */
            if (gPlayerActor.anim->frame >
                gPlayerActor.anim->segs[gPlayerActor.anim->seg].first +
                    (gPlayerActor.anim->segs[gPlayerActor.anim->seg].last -
                     gPlayerActor.anim->segs[gPlayerActor.anim->seg].first) * 0.6) {
                animPlay(&gPlayerActor, 0x2A, 1, 1, 0.0f);
                gPlayerActor.stats->state = PLAYER_STATE_IDLE;
            }
        }
        break;
    case PLAYER_STATE_LOCATE:    /* 0x8017035C */
        /* vec = the platform's position - the player's, by VSUB with both as
         * addresses: in the object loop the ROM hoists the ADDRESS of the
         * player's .x ($a3, `lwc1 0($a3)`) and the VALUES of .y/.z ($f4/$f6),
         * which a taken address gives and direct members do not.  It is
         * written out at every site of the loop (fifteen): the ROM's single
         * copies at 0x801709E4 / 0x80170D4C / 0x80170D98 are what
         * cross-jumping leaves of them. */
        vec.x = (-12.0f);
        vec.z = 0.0f;
        vec3RotateY(&vec, &vec, gCamEye.rot.y);
        for (i = 0; i < 2; i++) {
            if (gPlayer.thought[i] != NULL) {
                vecXZAdd(&gPlayer.thought[i]->pos, &gPlayerActor.pos, &vec);
                gPlayer.thought[i]->pos.y = gPlayerActor.pos.y + 20.0f;
            }
        }
        if (gPlayerActor.anim->seg >= 0x30 && gPlayerActor.anim->seg <= 0x31) {
            for (i = 0; i < 2; i++) {
                bubble = gPlayer.thought[i];
                if (bubble != NULL) {
                    /* 0x80170418..28: `lh unk18` after the multiply has
                     * started, `addiu -0x30` on it, then the subtraction.  The
                     * difference has to be a value of its own, made inside the
                     * expression: without the assignment fold reassociates it
                     * to `- unk18 + 0x30` (five instructions differ), and as a
                     * statement of its own the load comes first (eight).  dd is
                     * not read again; what the original had here (a variable
                     * used in code that was since removed, an inline) the ROM
                     * does not say. */
                    sprScale = bubble->anim.desc.scaleEnd +
                         (s16)(((1 - i) * 0x28 - (dd = bubble->scaleX - 0x30)) / 2);
                    bubble->anim.desc.scaleEnd = sprScale;
                    bubble->anim.desc.scaleStart = sprScale;
                    bubble->scaleY = sprScale;
                    bubble->scaleX = sprScale;
                }
            }
            if (gPlayer.unk564 == 0 && gBallState.lostTimer != 0) {
                /* One chained assignment of the macro MAX: the ROM makes the call
                 * twice (0x801704A4, 0x801704F4), once for the test and once
                 * for the value, and stores unk18 through one register and
                 * unk1A through a copy of it (0x801704D8 `move $s0,$s1`).
                 * 1.0 is in the variable that is $f20 everywhere in this case
                 * (`mov.s $f12,$f20` at both calls): with the literal at both
                 * calls the function is two instructions shorter (measured).
                 * 16.0f is a literal, shared by cse1 in a set-once temporary,
                 * which is why sched1 puts its load last before the first jal
                 * (0x8017049C).  With the chain the other way round
                 * (unk18 = unk1A = ..) two instructions differ (measured). */
                v = 1.0f;
                gPlayer.thought[1]->scaleY = gPlayer.thought[1]->scaleX =
                    MAX(0.0f, (f32)gPlayer.thought[1]->scaleX +
                              sineWave(v, (f32)gModeFrames, 0) * 16.0f);
            }
            if (nmeAnimPassed(776.0f, &gPlayerActor) != 0) {
                sfxPlayAt((s16)(0xB2 - gPlayer.unk564), &gPlayerActor.pos, 100, 0x80);
            }
            if (gPlayerActor.stats->prevState == PLAYER_STATE_AIR || gPlayerActor.stats->prevState == PLAYER_STATE_CAST) {
                gPlayerActor.vel.y = (f32)(gPlayerActor.vel.y * 0.5);
            }
            /* 0x801705BC..0x8017064C: .L80170650 is reached two ways -- either the
             * first conjunction holds, or (at .L8017060C) gPlayer.unk564 == 1 with
             * Pad.unk01A[5] == 0. The second arm was missing entirely. */
            if ((gPlayer.unk564 == 0 && gPads[gPadPort].down[PAD_B] == 0 &&
                 gBallState.state != 2) ||
                (gPlayer.unk564 == 1 && gPads[gPadPort].down[PAD_R] == 0)) {
                if (gPlayerActor.anim->seg == 0x31) {
                    gPlayerActor.anim->loop = 0;
                    animPlay(&gPlayerActor, 0x32, 0, 1, 1.0f);
                    animPlay(&gPlayerActor, 0x2A, 1, 1, 0.0f);
                }
            }
            if (gPlayer.unk564 == 1) {
                nearest = 1.0e7f;
                for (group = gGaribGpList.sentinel.next; group != &gGaribGpList.sentinel; group = group->next) {
                    for (garib = group->list.sentinel.next; garib != &group->list.sentinel; garib = garib->next) {
                        if (garib->state != 0 && garib->kind != 2) {
                            v = vec3Dist(&garib->spr.pos, &gPlayerActor.pos);
                            if (v < nearest) {
                                vec = garib->spr.pos;
                                nearest = v;
                            }
                        }
                    }
                }
                for (i = 0; i < gNmeCount; i++) {
                    if ((gNmes[i].ai.flags & 0x40) != 0 &&
                        (gNmes[i].ai.flags & 0x80) == 0) {
                        v = vec3Dist(&gNmes[i].actor.pos,
                                          &gPlayerActor.pos);
                        if (v < nearest) {
                            vec = gNmes[i].actor.pos;
                            nearest = v;
                        }
                    }
                }
                if (nearest < 1.0e7f) {
                    vec.x = vec.x - gPlayerActor.pos.x;
                    vec.y = vec.y - gPlayerActor.pos.y;
                    vec.z = vec.z - gPlayerActor.pos.z;
                } else {
                    vec.x = (f32)(randInt(20000) - 10000);
                    vec.y = (f32)(randInt(20000) - 10000);
                    vec.z = (f32)(randInt(20000) - 10000);
                }
            } else if (D_801EFCFC < 2) {
                vec.x = gBall.pos.x - gPlayerActor.pos.x;
                vec.y = gBall.pos.y - gPlayerActor.pos.y;
                vec.z = gBall.pos.z - gPlayerActor.pos.z;
                if ((gCheatsOn & 0x80) == 0 &&
                    gPads[gPadPort].pressed[PAD_R] != 0 &&
                    gBallState.growth <= 0.9 &&
                    (gBallState.holder == NULL ||
                     gBallState.holder->actor.kind == 0x1C ||
                     gBallState.holder->actor.kind == 0x1E)) {
                    /* 0x801709B0..D0: lh / sw [23] / lh again / sh unk556 /
                     * sw [24].  The table is read twice; one chained
                     * assignment reads it once and is shorter (measured). */
                    gPlayerStats[PSTAT_CAST] = D_801F1A98[gBallState.kind];
                    gPlayerStats[24] = D_801F1A98[gBallState.kind];
                    gPlayer.unk556 = -1;
                    playerSetState(PLAYER_STATE_CAST);
                    break;
                }
            } else {
                /* 0x80170A24..0x80170DD4.  An if / else-if chain on
                 * gGameState[0].level, the subtraction written out in every arm:
                 *  - the `else` label after `unk018 == 6 && unk01 == 1` has two uses,
                 *    so cse1 starts a new block at 0x80170BC0: unk01 and plat->unk018
                 *    are re-read there, and the two 6s stay separate constants;
                 *  - `unk01 >= 2 && unk01 <= 3` is a range test on the s8 itself
                 *    (fold's range_test): QImode load `lbu $a0`, `addiu -2 / sltiu`,
                 *    and `unk01 == 6` then sign-extends $a0 (sll/sra 24);
                 *  - the two leading tests are separate ifs: each body then follows
                 *    its own conditional jump, loop.c moves both out of the loop
                 *    (absolute loads) and jump2 merges them at 0x801709E4;
                 *  - gSaveSlots[gSaveSlotIndex].unk04 is the SaveSlot member: expand
                 *    gives (mem (plus sym+4 reg)) with no address insn to hoist, so
                 *    only the `lh gSaveSlotIndex` leaves the loop ($t4);
                 *  - the slot word is the shift operand itself, not a local: it is
                 *    loaded after the shift count is computed, which is the order
                 *    sched1 needs for 0x80170AE4..B00. */
                for (plat = D_802904D4.unk00; plat != &D_802904D4; plat = plat->unk00) {
                    if (gSavedBallLevel == 8 && plat->unk18 == 0xC) {
                        VSUB(&vec, &plat->act.pos, &gPlayerActor.pos);
                        break;
                    }
                    if (gSavedBallLevel == plat->unk18 + 0x24) {
                        VSUB(&vec, &plat->act.pos, &gPlayerActor.pos);
                        break;
                    }
                    if (gGameState[0].level == 8) {
                        if (plat->unk18 != 0) { VSUB(&vec, &plat->act.pos, &gPlayerActor.pos); }
                    } else if (gGameState[0].level == 0x2A) {
                        if (gSavedBallLevel >= 1 && gSavedBallLevel <= 6 && plat->unk18 == 0xD) {
                            VSUB(&vec, &plat->act.pos, &gPlayerActor.pos);
                            break;
                        }
                        if (((gSaveSlots[gSaveSlotIndex].unk04 >>
                              ((gGameState[0].world - 1) * 5)) & 1) == 0) {
                            if (plat->unk18 == 0x10) { VSUB(&vec, &plat->act.pos, &gPlayerActor.pos); }
                        } else if (((gSaveSlots[gSaveSlotIndex].unk04 >>
                                     ((gGameState[0].world - 1) * 5 + 1)) & 1) == 0) {
                            if (plat->unk18 == 0x11) { VSUB(&vec, &plat->act.pos, &gPlayerActor.pos); }
                        } else if (((gSaveSlots[gSaveSlotIndex].unk04 >>
                                     ((gGameState[0].world - 1) * 5 + 2)) & 1) == 0) {
                            if (plat->unk18 == 0x12) { VSUB(&vec, &plat->act.pos, &gPlayerActor.pos); }
                        } else if (((gSaveSlots[gSaveSlotIndex].unk04 >>
                                     ((gGameState[0].world - 1) * 5 + 3)) & 1) == 0) {
                            if (plat->unk18 == 0x13) { VSUB(&vec, &plat->act.pos, &gPlayerActor.pos); }
                        } else if (plat->unk18 == 0x14) {
                            VSUB(&vec, &plat->act.pos, &gPlayerActor.pos);
                        }
                    } else if (plat->unk18 == 6 && gGameState[0].level == 1) {
                        VSUB(&vec, &plat->act.pos, &gPlayerActor.pos);
                    } else if (gGameState[0].level >= 2 && gGameState[0].level <= 3) {
                        if (plat->unk18 == 8 &&
                            (gGameState[0].worldDone[2] != 0 ||
                             (gGameState[0].worldDone[3] == 0 &&
                              gPlayer.stateFrames % 0x3C > 0x1D))) {
                            VSUB(&vec, &plat->act.pos, &gPlayerActor.pos);
                            break;
                        }
                        if (plat->unk18 == 7 &&
                            (gGameState[0].worldDone[3] != 0 ||
                             (gGameState[0].worldDone[2] == 0 &&
                              gPlayer.stateFrames % 0x3C < 0x1E))) {
                            VSUB(&vec, &plat->act.pos, &gPlayerActor.pos);
                            break;
                        }
                    } else if (gGameState[0].level >= 4 && gGameState[0].level <= 5) {
                        if (plat->unk18 == 10 &&
                            (gGameState[0].worldDone[4] != 0 ||
                             (gGameState[0].worldDone[5] == 0 &&
                              gPlayer.stateFrames % 0x3C > 0x1D))) {
                            VSUB(&vec, &plat->act.pos, &gPlayerActor.pos);
                            break;
                        }
                        if (plat->unk18 == 9 &&
                            (gGameState[0].worldDone[5] != 0 ||
                             (gGameState[0].worldDone[4] == 0 &&
                              gPlayer.stateFrames % 0x3C < 0x1E))) {
                            VSUB(&vec, &plat->act.pos, &gPlayerActor.pos);
                            break;
                        }
                    } else if (plat->unk18 == 0xB && gGameState[0].level == 6) {
                        VSUB(&vec, &plat->act.pos, &gPlayerActor.pos);
                    }
                }
            }
            w = sqrtf(vec.x * vec.x + vec.z * vec.z);
            if (gPlayerActor.anim->seg == 0x31) {
                if ((gPlayer.unk564 == 1 && gPads[gPadPort].down[PAD_R] != 0) ||
                    ((gPads[gPadPort].down[PAD_B] != 0 || gBallState.state == 2) &&
                     gPlayer.unk564 == 0)) {
                    rate = 3.0e2f / sqrtf(vec.x * vec.x + vec.y * vec.y +
                                           vec.z * vec.z);
                    /* The macro clamp, stored through the member (0x80170F04..F60):
                     * unk0DC is loaded once ahead of the tests and each arm
                     * stores through it; the tests are rate<0.2, rate<3.0, rate<0.2
                     * again, in double, and the stored 0.2f and 3.0f follow the
                     * two doubles in the pool (0x80108168..0x8010817C).
                     * MAX(rate, 0.2) compares the other way round and does not
                     * match (measured). */
                    gPlayerActor.anim->speed = MIN(MAX(0.2, rate), 3.0);
                } else {
                    animSpeed = gPlayerActor.anim->segs[0x31].speed;
                    if (animSpeed < gPlayerActor.anim->speed) { animSpeed = gPlayerActor.anim->speed; }
                    gPlayerActor.anim->speed = animSpeed;
                }
            }
            /* 0x80170FA0 puts the div.s/atan2Table block FIRST and the constant
             * quaternion build second (0x80170FF4), so the test is `w != 0`. */
            if (w != 0.0f) {
                /* chained assignment: ROM stores unk084.y (0x80170FC0) BEFORE unk07C
                 * (0x80170FC8) and then vec2.y -- right-to-left evaluation of one chain,
                 * not `unk07C = f(); unk084.y = unk07C; vec2.y = unk07C;`. */
                vec2.y = gPlayerActor.rot.y = gPlayerActor.targetRot.y =
                    atan2Table(vec.x / w, vec.z / w);
                vec2.x = -atan2Table(vec.y, w);
                vec2.z = 0.0f;
                eulerToQuat(&quat2, &vec2.x);
            } else {
                quat.xyz.x = 1.0f;
                quat.xyz.z = quat.xyz.y = 0.0f;
                if (vec.y > 0.0f) {
                    quat.w = (-1.5707964f);
                } else {
                    quat.w = 1.5707964f;
                }
                axisAngleToQuat(&quat2, &quat);
            }
        } else {
            /* 0x8017103C: the pointer is $v1 and the halved value $v0 here, $a1
             * and $v1 in the first loop above -- one pseudo cannot be in two hard
             * registers, so these are not that loop's variables. */
            for (i = 0; i < 2; i++) {
                bubble2 = gPlayer.thought[i];
                if (bubble2 != NULL) {
                    sprScale2 = (s16)((u16)bubble2->anim.desc.scaleEnd >> 1);
                    bubble2->anim.desc.scaleEnd = sprScale2;
                    bubble2->anim.desc.scaleStart = sprScale2;
                    bubble2->scaleY = sprScale2;
                    bubble2->scaleX = sprScale2;
                }
            }
            D_801ED3E0.w = gPlayerActor.rot.y;
            axisAngleToQuat(&quat2, &D_801ED3E0);
        }
        quatTurnToward(&gPlayerActor.orient, &quat2, 0.15f, &gPlayerActor.orient);
        /* 0x801710C4 -- cases 6/16 and 26 are cross-jumped into this test */
        if (gPlayerActor.anim->ended == 0x33) {
            playerToIdle();
        }
        break;
    case 43:    /* 0x801710D4 */
        if ((gExitWalkTimer == 0 && gPlayerActor.anim->seg == 0x40 &&
             gBallState.unk160 > -0x10 && gPads[gPadPort].pressed[PAD_R] != 0) ||
            (gBallState.unk160 == 0 && gPads[gPadPort].down[PAD_R] != 0)) {
            ballEndGrowth();
            gPlayer.stateFrames = 0;
        }
        if (gPlayerActor.anim->loop != 0 &&
            (gPlayerActor.anim->seg == 0x40 || gPlayerActor.anim->seg == 0xE)) {
            if (gPlayer.stateFrames >= 0x3F ||
                !((gPads[gPadPort].stickMag == 0.0f ||
                   gPads[gPadPort].down[PAD_R] != 0 || gBallState.unk160 < -0x11) &&
                  (gExitWalkTimer == 0 || gPlayer.stateFrames < 0x1A))) {
                gPlayerActor.anim->loop = 0;
                if (gExitWalkTimer != 0) {
                    animPlay(&gPlayerActor, 3, 0, 1, 1.2f);
                } else {
                    if (gPlayerActor.anim->seg == 0x40) {
                        animPlay(&gPlayerActor, 0x41, 0, 0, 0.0f);
                    } else {
                        animPlay(&gPlayerActor, 0x10, 0, 0, (-0.66f));
                    }
                }
            }
        }
        if (gPlayerActor.anim->seg == 0x41 && gExitWalkTimer == 0) {
            playerScaleSize(&gPlayerActor.col->spheres[0].unk1C,
                          (f32)(gBall.col->spheres[0].unk1C + 0.05));
        }
        if (gPlayerActor.anim->ended == 0x42 ||
            (gPlayerActor.anim->ended == 0x11 && gPlayerActor.anim->seg != 0xE)) {
            gPlayerActor.stats->state = PLAYER_STATE_BALL;
            gPlayer.stateFrames = 0;
        }
        if (nmeAnimPassed(1289.0f, &gPlayerActor) != 0) {
            sfxPlayAt(0x94, &gPlayerActor.pos, 0x78,
                          (s16)(randInt(0x38) + 100));
        }
        if (nmeAnimPassed(1293.0f, &gPlayerActor) != 0) {
            sfxPlayAt(0x95, &gPlayerActor.pos, 0x78,
                          (s16)(randInt(0x38) + 100));
        }
        if (gPlayerActor.anim->seg == 0x41 &&
            5.0f < gPads[gPadPort].stickMag) {
            gPlayerActor.stats->state = PLAYER_STATE_BALL;
            gPlayer.stateFrames = 0;
        }
        break;
    case PLAYER_STATE_CROUCH_END:   /* straight to the tail */
    case 12:   /* straight to the tail */
    case 13:   /* straight to the tail */
    case 15:   /* straight to the tail */
    default:
        break;
    }

    /* ---- shared tail: 0x80171480..0x80171924 ---- */
    if (gPlayer.unk16 == 2) {
        vec = gPlayerActor.pos;
        /* The jitter goes through the function-wide float: 0x801714CC..D4 is
         * mtc1/cvt.s.w/div.s all into $f22, a callee-saved register the value
         * never needs (no call between its set and its use), as the head's
         * own jitter at 0x8016A14C.  Converted first, divided in place: with
         * `(f32)(..) / t` in one expression the conversion lands in $f0. */
        fv = (f32)(randInt(0x1E) - 0xF);
        fv = fv / 1.0e1f;
        vec.x = vec.x + fv;
        fv = (f32)(randInt(0x1E) - 0xF);
        fv = fv / 1.0e1f;
        vec.y = vec.y + fv;
        fv = (f32)(randInt(0x1E) - 0xF);
        fv = fv / 1.0e1f;
        vec.z = vec.z + fv;
        pclSpawn(6, &vec, &D_801ED3C4, 0, 0);
        gPlayerActor.timer = gPlayerActor.timer - 1;
        if (gPlayerActor.timer == 0) {
            gPlayer.unk16 = 0;
        }
    }
    /* `la $t0,gBallState.lostTimer` + lw / sw 0($t0) for the read and the first write
     * (0x80171568, 0x801715F4), a folded `lui $at / sw -0xB98($at)` for the
     * second (0x8017163C): three plain member accesses. */
    if (gBallState.lostTimer == 0) {
        if (gBallState.unk18 >= 0x13 && gBall.col->unk18A != 0 &&
            /* pool doubles: -14.25 here (0x801081AC); -7.0 (0x801081B4) and
             * -15.0 (0x801081BC) below are two distinct doubles, so the ==
             * test reloads; 0.8 (0x801081D0) at the end */
            gBall.col->unk18A != 8 && gBall.prevVel.y < -14.25) {
            gBallState.lostTimer = 0x1E;
            gBallState.state = 2;
            sfxSlotStart(gPlayer.sfx, 0x114, 0x64, &gPlayerActor.pos, 0x8C);
        }
        if (gBallState.unk18 >= 0x29) {
            gBallState.lostTimer = 0x1E;
            gBallState.state = 2;
            sfxSlotStart(gPlayer.sfx, 0x114, 0x64, &gPlayerActor.pos, 0x8C);
        }
    }
    if (gPlayerActor.col->unk188 == 1 && gPlayer.contactPrev == 0 &&
        func_8015C4C8() == 0 && gPlayer.otherGlove == 0) {
        if (gPlayerActor.prevVel.y < -7.0) {
            if (gPlayerActor.vel.y == -15.0) {
                animPlay(&gPlayerActor, 0x50, 0, 0, 0.0f);
                animPlay(&gPlayerActor, 0x2A, 1, 1, 0.0f);
                gPlayer.stateLock = 0x438;
            }
            vec = gPlayerActor.pos;
            vec.y = vec.y - 1.0e1f;
            if ((gPlayer.unk55C & 1) == 0) {
                pclRing(&vec, 4, 0);
            }
        }
        /* The macro clamp as the argument (0x80171790..0x801717E8): three
         * tests -- t<0 (bc1tl, 0), t<128 (bc1fl, 0x80), t<0 again (bc1t, 0) --
         * then the conversion, with 0.0 materialised once in $f4. */
        sfxPlayAt(0x9A, &gPlayerActor.pos,
                      (s16)MIN(MAX(0.0f, -gPlayerActor.prevVel.y * 15.0f), 128.0f), 0x80);
    }
    if (gBall.col->unk188 == 1 && gBallState.unk1C == 0 &&
        gBall.col->planes[0] != NULL && gBall.col->planes[0]->surf != 5) {
        vec = gBall.pos;
        vec.y = vec.y - gBall.col->spheres[0].unk18 * 0.8;
        if (gBall.prevVel.y < (-1.0e1f)) {
            pclSpawn(0, &vec, &D_801ED3C4, 0, 0);
        }
    }
}

/* playerUpdate -- 0x80171924..0x801735E4, 1841 instructions, frame 0x98.
 * The player's frame: everything around the state handler playerStateUpdate,
 * which it calls in the middle.
 *
 *   before  the turn while running (state 1) and the lean decay; the fall
 *           damage tests (gPlayer.fallFrames counts frames of falling); the
 *           two looping sounds; mass and flag 0x10000000 by level and
 *           state; a dozen countdowns in gPlayer; the squash-and-stretch
 *           table D_801EEC14[]; the invulnerable blink (unk1E, gPlayerStats[PSTAT_HURT_FRAMES]);
 *           the long-fall test on whichever actor is carrying the fall
 *           (`a`: the ball while it is held, else what the player is tied
 *           to, else the player), which ends in state 2 and the camera's
 *           unk1C8.  With unk1E still running the function stops here.
 *   middle  playerCatapultUpdate (catapults), playerDrivePlats (platforms),
 *           playerStateUpdate (the state), playerCompanionsUpdate (helpers); the ball
 *           while gPlayerStats[19] holds it to the player.
 *   after   the countdown in unk00 (1000 + animation while that animation
 *           runs; 2000 until landing); the orientation D_801EEBD8 the
 *           player is turned toward: upright on the plane under it in the
 *           rolling states, carried round with the platform's spin; in
 *           water (flag 0x8000) the plane most against the current
 *           (unk4A8) instead; otherwise landing on a slope
 *           (playerCheckSlide); the snap of the heading to eight directions
 *           on level 0xE; the next state by sPlayerStateTable[state][]
 *           (playerCanEnterState asks, playerSetState enters); and the frame's
 *           bookkeeping: idle time, last state, ground-contact run
 *           lengths, the walking speeds in unkD0 by power-up.
 *
 * WHAT THE ROM DECIDED
 *  - `i` is the loop counter of seven loops and lives in the frame (0x4C):
 *    its address is actorTopPlane's third argument.  `plane` likewise.  The
 *    0x30 bytes between them and the saved registers are slots reload
 *    allocates and abandons; no unused local is needed.
 *  - the squash value is stored by a chained assignment written in each arm
 *    of the test of unk514.  The three stores stand once, at the head of the
 *    join (0x80172090), which is where jump2 leaves stores it merges after
 *    scheduling; through a local they sink below the next load and the two
 *    FP registers of the else arm exchange (1822/1841), and as one chain
 *    with a conditional right-hand side the vector's address is formed
 *    (1843 words).
 *  - `a` is an if / else-if / else on unk2C: the ROM loads unk2C into $a0,
 *    copies it to $s0 in the branch's slot and overwrites it (0x801722C4).
 *    `a = unk2C; if (a == NULL)` and the conditional expression both load
 *    straight into $s0 with a `beql` (1840 words).
 *  - the landing test's inner loop is one condition, `p == plane || (p != NULL
 *    && dot > 0.95)`: the `found = 1` block stands once behind the second
 *    half (`j` with the store in its slot, 0x80172F04) and the first half's
 *    `beql` carries a copy.  Two ifs with a break each are 1840 words and
 *    keep `i` in a register across the body.
 *  - gPlayer.unk502 and unk1E and the three unk540[] are counted down by
 *    `--x` inside the test (the decremented register is compared).
 *  - `else if (unk1E == 0) { ... }` followed by `if (unk1E != 0) return;`:
 *    the first test's branch goes straight to the epilogue (0x8017244C),
 *    which is jump threading through the second.
 *  - D_801EEC14 is an array (indexed by unk510 at 0x8017204C); playerStateUpdate
 *    reads its [0].
 *  - ActShad.unk04 is assigned to plane, compared with the ActCol plane
 *    pointers and passed to playerCheckSlide: the same record as this file's
 *    `Plane`, which completes `struct ObjPlane` since that was seen.
 *  - bulletFire returns what it makes (0x80171E8C), the 8-byte-header
 *    record of D_8029020C.
 *  - randInt is called once, with an integer (0x23).
 */
void playerUpdate(void) {
    Quat target;
    Quat turn;
    Vec3f dir;
    Plane *plane;
    s32 i;
    /* The number of headings the turn at the foot is snapped to on level
     * 0xE.  A variable: the ROM loads 8 into $s2 in the first call's slot
     * (0x80171944) and converts it at run time, 1,700 instructions on
     * (`mtc1 $s2` / `cvt.d.w` / `div.d`, 0x80173038); written as a literal
     * the quotient folds and the function is 1829 words for 1841. */
    s32 n = 8;
    s32 j;
    s32 k;
    s32 step;
    s32 found;
    Actor *a;
    Bullet *p;
    Plane *prev;
    f32 f;
    f32 best;
    f32 d;
    s32 ang;

    playerFootprintUpdate();
    if (gPlayerActor.stats->state == PLAYER_STATE_WALK && gPlayerActor.speed > 2.5) {
        f = angleDiff(gPlayerActor.targetRot.y, gPlayerActor.rot.y) * D_801EEBE8;
        if (ABS(f) > 0.08) {
            gPlayerActor.targetRot.z = angleWrap(f);
        } else {
            gPlayerActor.targetRot.z = 0.0f;
        }
        gPlayerActor.beh->steer[2] = 1;
        actorSteerAngle(&gPlayerActor, 2);
        gPlayerActor.beh->steer[2] = 0;
    } else if (gPlayer.unk508->rest->countdown < 0xB) {
        gPlayerActor.rotVel[2] = gPlayerActor.rotVel[2] / 2.0f;
        gPlayerActor.targetRot.z = 0.0f;
        gPlayerActor.beh->steer[2] = 1;
        actorSteerAngle(&gPlayerActor, 2);
        gPlayerActor.beh->steer[2] = 0;
    }
    if (((gPlayerActor.flags & 0x8000) && gPlayerActor.prevVel.y < -10.5) || gPlayerActor.prevVel.y < -14.25) {
        if (gPlayerActor.col->unk18A != 0 && gPlayerActor.col->unk18A != 8) {
            if (gPlayer.fallFrames > 0x10) {
                if (playerOnBouncyPlat() == 0) {
                    playerDamage(2, -1);
                }
            } else if (gPlayer.fallFrames > 8) {
                if (playerOnBouncyPlat() == 0) {
                    playerDamage(2, 1);
                }
            }
        }
    }
    if (gPlayer.fallFrames > 0x10) {
        if (gPlayerActor.shadow->groundDist == -1.0f ||
            (gPlayerActor.owner != NULL && gPlayerActor.owner->shadow->groundDist == -1.0f)) {
            playerDie(2);
        }
    }
    for (i = 0; i < 2; i++) {
        if (gPlayer.sfx[i].handle != 0) {
            sfxSlotUpdate(&gPlayer.sfx[i]);
            if (i == 0) {
                if (gPlayer.sfx[0].sound == 0xA0) {
                    if (gPlayer.deathTimer == 0) {
                        if (gPlayerActor.stats->unk09 != 0 || gPlayerActor.col->unk188 != 0) {
                            sfxSlotStop(&gPlayer.sfx[0]);
                        }
                    }
                } else if (gPlayer.sfx[0].level != 0) {
                    gPlayer.sfx[0].level--;
                } else {
                    sfxSlotStop(&gPlayer.sfx[0]);
                }
            } else if (gPlayerActor.stats->state != 0x21 && gPlayerStats[10] == 0) {
                sfxSlotStop(&gPlayer.sfx[1]);
            }
        }
    }
    if (gGameState[0].level == 0x28 || gPlayerActor.stats->state == PLAYER_STATE_EDGE_HANG || gPlayerActor.stats->state == PLAYER_STATE_LEDGE_GRAB) {
        gPlayerActor.beh->mass = 999999.0f;
        gPlayerActor.flags |= 0x10000000;
    } else {
        gPlayerActor.flags &= ~0x10000000;
        if (gPlayerStats[9] != 0) {
            gPlayerActor.beh->mass = 18.0f;
        } else {
            gPlayerActor.beh->mass = 10.0f;
        }
    }
    if (gPlayerActor.stats->unk09 != 0 ||
        (gPlayerActor.col->planes[0] != NULL && gPlayerActor.col->planes[0]->surf == 5)) {
        gPlayer.unk572 = 0x64;
    } else if (gPlayer.unk572 != 0) {
        gPlayer.unk572--;
    }
    if (gPlayerActor.stats->state != PLAYER_STATE_LOCATE || gPlayer.deathTimer != 0) {
        for (i = 0; i < 2; i++) {
            if (gPlayer.thought[i] != NULL) {
                sprUnlink(gPlayer.thought[i]);
                jfree((void **)&gPlayer.thought[i]);
            }
        }
    }
    if (gPlayer.unk560 != 0) {
        gPlayer.unk560--;
        if (randInt(0x23) < 0xB) {
            p = bulletFire(&gPlayerActor, 0x11, 0);
            if (p != NULL) {
                p->act.vel.y = p->act.vel.y + 2.0f;
                /* dir.y is not set here: the ROM stores 0x38 and 0x40 only
                 * (0x80171EC8, 0x80171ED0) and hands the vector on.  With a
                 * store to y the function is one word long (1842). */
                dir.x = 0.0f;
                dir.z = -4.0f;
                vec3RotateY(&dir, &dir, gPlayerActor.rot.y);
                vecXZAddTo(&p->act.pos, &dir);
            }
        }
    }
    if (gPlayerActor.col->unk188 == 0 && !(gPlayerActor.flags & 0x2000) && gPlayerActor.stats->state != PLAYER_STATE_SLIDE &&
        gPlayer.otherGlove == 0) {
        if (VEC_LEN(&gPlayer.unk4A8) == 0.0f) {
            VEC_SCALE_XZ(&gPlayerActor.vel, 0.7);
        }
    }
    if (gPlayer.unk502 != 0) {
        if (--gPlayer.unk502 == 0) {
            gPlayerActor.owner = NULL;
        }
    }
    if (gPlayer.unk51C != 0) {
        gPlayer.unk51C--;
    }
    if (gPlayer.unk510 != 0) {
        if (gPlayer.unk514 == 0) {
            gPlayerActor.scale.x = gPlayerActor.scale.y = gPlayerActor.scale.z = D_801EEC14[gPlayer.unk510++];
        } else {
            gPlayerActor.scale.x = gPlayerActor.scale.y = gPlayerActor.scale.z = 0.12 - D_801EEC14[gPlayer.unk510++];
        }
        if (gPlayer.unk510 > 10) {
            gPlayer.unk510 = 0;
        }
        playerScaleSize(&gPlayerActor.col->spheres[0].unk1C, 13.0f);
        gPlayerActor.col->spheres[0].unk18 = gPlayerActor.col->spheres[0].unk1C;
        gPlayerActor.shadow->size = gPlayerActor.col->spheres[0].unk18 * 0.6;
    }
    if (gPlayer.deathTimer != 0) {
        if (((gPlayerActor.col->unk18A & 1) || (gPlayerActor.col->unk18A & 2)) && gPlayerActor.anim->seg == 5) {
            animPlay(&gPlayerActor, 0x26, 0, 0, 0.0f);
        }
        gPlayerStats[PSTAT_HURT_FRAMES] = 1;
        gPlayer.fallFrames = 0;
        if (--gPlayer.deathTimer == 0) {
            playerLoseLife();
        }
        playerCompanionsUpdate();
        if (gPlayerActor.col->planes[0] != NULL && gPlayer.deathTimer < 0x46) {
            actorTopPlane(&gPlayerActor, &plane, &i);
            gPlayerActor.flags |= 0x4000;
            quatFromYawAndNormal(&gPlayerActor, &target, plane);
            quatSlerp(&gPlayerActor.orient, &target, 0.1f, &gPlayerActor.orient);
        }
    }
    if (gPlayerStats[PSTAT_HURT_FRAMES] != 0) {
        gPlayerStats[PSTAT_HURT_FRAMES]--;
        if (gGameState[0].level != 0x28) {
            if (gPlayerStats[PSTAT_HURT_FRAMES] & 2) {
                gPlayerActor.alpha = 0;
            } else {
                gPlayerActor.alpha = 0x64;
            }
        }
    }
    if (gPlayer.inputLock != 0) {
        gPlayer.inputLock--;
    }
    if (func_8015C4C8() != 0) {
        a = &gBall;
    } else if (gPlayerActor.owner != NULL) {
        a = gPlayerActor.owner;
    } else {
        a = &gPlayerActor;
    }
    if ((gPlayerActor.stats->state != PLAYER_STATE_SLIDE || gPlayerActor.shadow->groundDist == -1.0f) && gPlayerActor.stats->state != 0x21 &&
        a->col->unk188 == 0 &&
        (((gPlayerActor.flags & 0x8000) && a->vel.y < -10.5) || a->vel.y < -14.25)) {
        gPlayer.fallFrames++;
        if (a == &gPlayerActor && gPlayer.fallFrames > 0xF) {
            if (gPlayer.sfx[0].handle == 0) {
                sfxSlotStart(&gPlayer.sfx[0], 0xA0, 0x64, &a->pos, 0x80);
            }
            if (gPlayer.otherGlove == 0) {
                animPlay(a, 5, 1, 0, 0.0f);
                gPlayer.airJumpUsed = 1;
                gPlayerActor.stats->state = PLAYER_STATE_AIR;
                gPlayer.gait = -1;
            }
            if (gCamera.unk1C8 == 0) {
                gCamera.unk1C8 = 1;
            }
        }
    } else if (gPlayer.deathTimer == 0) {
        gPlayer.fallFrames = 0;
        gCamera.unk1C8 = 0;
    }
    if (gPlayer.deathTimer != 0) {
        return;
    }
    for (i = 0; i < 3; i++) {
        if (gPlayer.unk540[i] != 0) {
            if (--gPlayer.unk540[i] == 0) {
                func_801AE204(i);
            }
        }
    }
    if (gPlayer.unk540[2] != 0) {
        playerGloveChangeUpdate();
    }
    if (gPlayerActor.stats->state != PLAYER_STATE_TAKE_BALL && gPlayerActor.stats->state != PLAYER_STATE_EDGE_HANG && gPlayerActor.stats->state != PLAYER_STATE_EDGE_CLIMB) {
        gPlayer.unk4BC = NULL;
    }
    playerCatapultUpdate();
    playerDrivePlats();
    playerStateUpdate();
    playerCompanionsUpdate();
    if (gPlayerStats[19] != 0) {
        gBall.owner = &gPlayerActor;
        gBallState.ownerTimer = 0;
        gPlayer.unk23 = 0;
        if (gBallState.unk1A == 0 && func_8015C4C8() != 0) {
            gBall.col->spheres[0].unk1C = 0.0f;
            func_801B13CC();
            playerToIdle();
        }
        if (gBall.radius <= 0.1) {
            gBall.pos.x = -10000.0f;
            gBall.pos.y = -10000.0f;
            gBall.pos.z = -10000.0f;
        } else if (gBall.col->spheres[0].unk1C == 0.0f) {
            gBall.pos = gPlayerActor.pos;
        }
    }
    if (gPlayer.stateLock >= 1000 && gPlayer.stateLock < 2000) {
        if (gPlayerActor.anim->seg != gPlayer.stateLock - 1000 || gPlayerActor.anim->ended != 0) {
            gPlayer.stateLock = 0;
        }
    } else if (gPlayer.stateLock > 2000) {
        gPlayer.stateLock--;
    } else if (gPlayer.stateLock == 2000) {
        if (gPlayerActor.col->unk188 == 1 || (gPlayerActor.flags & 0x1000)) {
            gPlayer.stateLock = 0;
        }
    } else if (gPlayer.stateLock != 0) {
        gPlayer.stateLock--;
    }
    if (gPlayerActor.stats->state == PLAYER_STATE_CROUCH || gPlayerActor.stats->state == PLAYER_STATE_CRAWL || gPlayerActor.stats->state == 0x28 ||
        gPlayerActor.stats->state == 0x29 || gPlayerActor.stats->state == PLAYER_STATE_BALL || gPlayerActor.stats->state == PLAYER_STATE_AIM_LONG ||
        (gPlayerActor.flags & 0x8000) || gPlayerActor.stats->state == PLAYER_STATE_LOCATE) {
        gPlayerActor.flags |= 0x4000;
        actorSteerAngle(&gPlayerActor, 1);
    } else {
        gPlayerActor.flags &= ~0x4000;
    }
    if (gPlayerActor.stats->state == PLAYER_STATE_CROUCH || gPlayerActor.stats->state == PLAYER_STATE_CRAWL || gPlayerActor.stats->state == PLAYER_STATE_BALL ||
        gPlayerActor.stats->state == PLAYER_STATE_AIM_LONG || (gPlayerActor.owner == NULL && gPlayerActor.stats->state == 0x29)) {
        if (gPlayerActor.col->plats[0] != NULL && gPlayerActor.col->plats[0]->spin != NULL) {
            gPlayerActor.rot.y = angleWrap(gPlayerActor.rot.y + gPlayerActor.col->plats[0]->spin->angle.y -
                                               gPlayerActor.col->plats[0]->spin->prevAngle.y);
            gPlayerActor.targetRot.y = angleWrap(gPlayerActor.targetRot.y + gPlayerActor.col->plats[0]->spin->angle.y -
                                               gPlayerActor.col->plats[0]->spin->prevAngle.y);
        }
        if (gPlayerActor.stats->state == PLAYER_STATE_CROUCH || gPlayerActor.stats->state == PLAYER_STATE_CRAWL) {
            actorTopPlane(&gPlayerActor, &plane, &i);
            k = gPlayerActor.col->unk044[i];
        } else {
            actorTopPlane(&gBall, &plane, &i);
            k = gBall.col->unk044[i];
        }
        if (plane != NULL && plane->n.y > 0.0f) {
            dir.x = 0.0f;
            dir.y = 0.0f;
            dir.z = 1.0f;
            vec3RotateY(&dir, &dir, gPlayerActor.rot.y);
            if (k >= 2) {
                gPlayerActor.targetRot.x =
                    angleWrap(1.570796327 - acosTable(dir.x * plane->n.x + dir.z * plane->n.z));
                actorSteerAngle(&gPlayerActor, 0);
                quatFromYawAndNormal(&gPlayerActor, &D_801EEBD8, plane);
            }
        } else {
            D_801ED3E0.w = gPlayerActor.rot.y;
            if (k >= 2) {
                axisAngleToQuat(&D_801EEBD8, &D_801ED3E0);
                gPlayerActor.targetRot.x = 0.0f;
                actorSteerAngle(&gPlayerActor, 0);
            }
        }
        if (gPlayerActor.col->plats[0] != NULL && gPlayerActor.col->plats[0]->spin != NULL) {
            D_801ED3E0.w = gPlayerActor.col->plats[0]->spin->angle.y - gPlayerActor.col->plats[0]->spin->prevAngle.y;
            axisAngleToQuat(&turn, &D_801ED3E0);
            quatMul(&D_801EEBD8, &turn, &D_801EEBD8);
        }
        quatTurnTowardLong(&gPlayerActor.orient, &D_801EEBD8, gPlayerActor.beh->turnSpeed * 1.5, &gPlayerActor.orient);
    } else {
        if (gPlayerActor.stats->state != PLAYER_STATE_PUSH && gPlayerActor.stats->state != 0x21 && gPlayerActor.stats->state != PLAYER_STATE_AIM_HIGH &&
            gPlayerActor.stats->state != 0x1F &&
            ((!(gPlayerActor.flags & 0x2000) && gPlayer.catapult == NULL) || gPlayerActor.stats->state == PLAYER_STATE_BALL)) {
            if (gPlayerStats[10] != 0 && gPlayerActor.anim->seg == 0x3A) {
                gPlayerActor.targetRot.x = 5.5f;
            } else {
                gPlayerActor.targetRot.x = 0.0f;
            }
        }
        D_801EEBD8 = gPlayerActor.orient;
    }
    if ((gPlayerActor.flags & 0x8000) && (gPlayerActor.stats->state != PLAYER_STATE_LOCATE || gPlayerActor.anim->seg == 0x32)) {
        best = 200000.0f;
        actorSteerAngle(&gPlayerActor, 1);
        prev = gPlayer.unk4E4;
        for (i = 0; i < 4; i++) {
            if (gPlayerActor.col->planes[i] != NULL) {
                d = VDOT(&gPlayer.unk4A8, &gPlayerActor.col->planes[i]->n);
                if (d <= best) {
                    gPlayer.unk4E4 = gPlayerActor.col->planes[i];
                    best = d;
                }
            }
        }
        if (prev == gPlayer.unk4E4) {
            gPlayer.unk4E8++;
        } else {
            gPlayer.unk4E8 = 0;
        }
        if (gPlayer.unk4EC == 6) {
            gPlayer.unk4E4 = NULL;
            gPlayer.unk4E8 = 0;
        }
        if (gPlayer.unk4E4 != NULL) {
            quatFromYawAndNormal(&gPlayerActor, &target, gPlayer.unk4E4);
        } else {
            D_801ED3E0.w = gPlayerActor.rot.y;
            axisAngleToQuat(&target, &D_801ED3E0);
        }
        quatSlerp(&gPlayerActor.orient, &target, MIN(gPlayer.unk4E8 * 0.16, 1.0), &gPlayerActor.orient);
        if (gPads[gPadPort].pressed[PAD_Z] != 0) {
            powerUpEnd(3);
            gPads[gPadPort].sincePressed[PAD_Z] = 6;
            gPads[gPadPort].ignore[PAD_Z] = 1;
        }
    } else if (gPlayerActor.stats->state != 0x21 && gPlayer.otherGlove == 0 && gPlayerActor.stats->unk09 == 0 &&
               func_8015C4C8() == 0 && playerCanEnterState(PLAYER_STATE_BALL) == 0 &&
               (gBall.owner != &gPlayerActor || gPlayer.unk23 != 0) && gPlayerActor.col->planes[0] != NULL) {
        if (gPlayerActor.shadow->ground != NULL && gPlayerActor.shadow->ground->n.y > 0.0f) {
            found = 0;
            plane = gPlayerActor.shadow->ground;
            for (i = 0; i < 4; i++) {
                if (gPlayerActor.col->planes[i] == plane ||
                    (gPlayerActor.col->planes[i] != NULL &&
                     VDOT(&gPlayerActor.shadow->ground->n, &gPlayerActor.col->planes[i]->n) > 0.95)) {
                    found = 1;
                    break;
                }
            }
            if (found) {
                playerCheckSlide(plane);
            }
        }
        if (gPlayerActor.stats->state == PLAYER_STATE_AIR && gPlayerActor.col->unk188 == 0 && gPlayer.contactFrames >= 3) {
            for (i = 0; i < 4; i++) {
                plane = gPlayerActor.col->planes[i];
                if (plane != NULL && plane->n.y > 0.0f && VDOT(&gPlayerActor.vel, &plane->n) < 0.0f) {
                    playerCheckSlide(plane);
                }
            }
        }
    }
    if (gGameState[0].level == 0xE) {
        /* In thousandths: 6283.185308 is 2000 pi.  The half step is added to
         * `ang` in a statement of its own ($a0 is added to in place,
         * 0x80173078); `(ang + step / 2) / step * step` is 1838/1841.  The
         * first two statements match in either order (CHOICE). */
        ang = gPlayerActor.targetRot.y * 1000.0f;
        step = 6283.185308 / n;
        ang += step / 2;
        ang = ang / step * step;
        gPlayerActor.targetRot.y = angleWrap((f32)ang / 1000.0);
    }
    if (gPlayer.stateLock == 0) {
        for (j = 0; j < 0x2D; j++) {
            if (sPlayerStateTable[gPlayerActor.stats->state][j] != 0 && playerCanEnterState(j) != 0 && gExitWalkTimer == 0) {
                playerSetState(j);
                break;
            }
        }
    }
    if (gPlayerActor.col->unk188 != 0 && gPads[gPadPort].stickMag == 0.0f &&
        gPads[gPadPort].down[PAD_B] == 0 && gPads[gPadPort].down[PAD_A] == 0 &&
        gPads[gPadPort].down[PAD_Z] == 0 && gPads[gPadPort].down[PAD_R] == 0 &&
        gPads[gPadPort].down[PAD_L] == 0 && gGameState[0].cameoActive == 0) {
        gPlayer.idleFrames++;
    } else {
        gPlayer.idleFrames = 0;
    }
    gPlayer.gaitPrev = gPlayer.gait;
    gPlayer.lastState = gPlayerActor.stats->state;
    if (gPlayer.contactPrev == gPlayerActor.col->unk188) {
        gPlayer.contactFrames++;
    } else {
        gPlayer.contactFrames = 0;
    }
    gPlayer.contactPrev = gPlayerActor.col->unk188;
    gBallState.unk1C = gBall.col->unk188;
    gPlayer.stateFrames++;
    if (gPlayerActor.flags & 0x8000) {
        if (gPlayerActor.col->planes[0] != NULL) {
            gPlayer.unk4EC = 0;
        } else {
            gPlayer.unk4EC++;
        }
    }
    if (gBall.owner != &gPlayerActor) {
        if (gBall.col->unk188 == 0 && gBall.vel.y < -14.25 && gBall.col->planes[0] == NULL) {
            gBallState.unk18++;
        } else {
            gBallState.unk18 = 0;
        }
    }
    gPlayerActor.beh->accel = 5.0f;
    gPlayerActor.beh->moveSpeed = 7.0f;
    if (gPlayerStats[9] != 0) {
        gPlayerActor.beh->accel = gPlayerActor.beh->accel * 2.8;
        gPlayerActor.beh->moveSpeed = 10.5f;
    }
    if (gPlayerStats[10] != 0) {
        gPlayerActor.beh->moveSpeed = 10.0f;
        gPlayerActor.beh->accel = gPlayerActor.beh->accel * 2.5;
    }
    if (gPlayerStats[8] != 0) {
        gPlayerActor.beh->moveSpeed = gPlayerActor.beh->moveSpeed / 3.0f;
    }
    if (gPlayerActor.stats->state == PLAYER_STATE_SLIDE) {
        gPlayerActor.beh->moveSpeed = gPlayerActor.beh->moveSpeed * 3.0f;
    }
    if (gPlayer.unk55C & 1) {
        gPlayerActor.beh->accel = gPlayerActor.beh->accel * 2.5;
    }
    if (gPlayerActor.stats->state == PLAYER_STATE_CRAWL) {
        if (gPlayerActor.anim->frame >= 270.0f && gPlayerActor.anim->frame <= 280.0f) {
            gPlayerActor.beh->moveSpeed = 1.0f;
        } else {
            gPlayerActor.beh->moveSpeed = gPlayerActor.beh->accel = 0.0f;
            VEC_SCALE_XZ(&gPlayerActor.vel, 0.5);
        }
    }
}

/* The catapults.  Three parts, in this order every frame:
 *  - a player (or, in state 3, the ball) that has been thrown (flag 0x2000)
 *    lands: the flag comes off when it touches something, and until then it
 *    is kept clear of the ground logic (flag 0x10);
 *  - the catapult at work, gPlayer.catapult: for unk18 frames the thing is
 *    drawn 0.2 of the way to the arm's cup each frame and held still; then
 *    the arm swings (its Spin's unk50.x) for unk1A frames, and at the end of
 *    that the thing is thrown with push unk0C and upward speed unk10; a
 *    negative unk1A counts the arm back down, after which the catapult is
 *    let go;
 *  - arming: standing on a platform with an armed arm (unk14) at rest, and
 *    within 10 of the cup (the ball: 100, squared), starts it.
 * What the ROM decided:
 *  - playerLockInput is CALLED here, twice (0x801736D8, 0x80173C8C), where the
 *    functions below it have it open-coded: it is defined below this
 *    function, and cc1 says so ("declared inline after being called");
 *  - `o` is assigned inside the test of unk4B8: the ROM tests the loaded
 *    value in $v0 and copies it to $s0 in the branch's slot.  Assigned ahead
 *    of the test it is loaded straight into $s0 (four words);
 *  - the two countdowns of unk1A are `--x` inside their tests: the ROM
 *    decrements the value the `> 0` test loaded, stores it and compares the
 *    register (0x801738B0..0x801738C0).  As a statement and a test the member
 *    is read back through the pointer (LCS 434/448);
 *  - in both throws the upward speed is assigned ahead of the flag (and of
 *    unk70): its load stands in front of the flag's store, 0x80173974 and
 *    0x801739F4, and a load through a pointer cannot be moved above a store.
 *    The stores themselves come out in the other order.  Flag first: 440/448;
 *  - the pull toward the cup is the call written in each arm of the state
 *    test; cross-jumping leaves one `jal vecXZCombine` behind a selected
 *    $a0 (0x80173788..0x801737B0);
 *  - the arming test reads `unk18 == 0 && unk1A == 0` as one word
 *    (`lw 0x18($a3)`, 0x80173A9C): fold merges two adjacent s16 tests;
 *  - `st == 3 && near` or `st != 3 && near`: the second half re-reads the
 *    state and compares it with the register the first read left ($s1,
 *    which cse knows to hold 3 on that path, 0x80173B74). */
static void playerCatapultUpdate(void) {
    Vec3f cup;
    Plat *o;

    if (gPlayerActor.flags & 0x2000) {
        if ((gPlayerActor.col->unk188 != 0 && gPlayerActor.stats->state != PLAYER_STATE_BALL) ||
            (gPlayerActor.stats->state == PLAYER_STATE_BALL && gBall.col->unk188 != 0)) {
            gPlayerActor.flags &= ~0x01002000;
            if (gPlayerActor.stats->state == PLAYER_STATE_BALL) {
                gBall.flags &= ~0x01000000;
            }
        } else {
            gPlayerActor.flags |= 0x10;
            gPlayerActor.damping = D_8028FBCC;
            playerLockInput(2);
        }
    }
    if (gPlayer.catapult != NULL) {
        o = gPlayer.catapult;
        gPlayerActor.damping = D_8028FBCC;
        if (o->cat->unk18 > 0) {
            cup = o->cat->unk00;
            if (o->spin != NULL) {
                vec3RotateY(&cup, &cup, o->spin->angle.y);
            }
            VADD(&cup, &o->act.pos, &cup);
            if (gPlayerActor.stats->state == PLAYER_STATE_BALL) {
                vecXZCombine(&gBall.pos, &gBall.pos, 0.8f, &cup, 0.2f);
            } else {
                vecXZCombine(&gPlayerActor.pos, &gPlayerActor.pos, 0.8f, &cup, 0.2f);
            }
            o->cat->unk18--;
            if (o->cat->unk18 == 0 && gPlayerActor.col->plats[0] == o && o->cat->unk1A == 0) {
                if (gPlayerActor.stats->state != PLAYER_STATE_BALL) {
                    gPlayerActor.targetRot.x = 1.5707964f;
                }
                gPlayerActor.col->plats[0]->spin->turn.x = -o->cat->unk1C;
                o->cat->unk1A = o->cat->unk20;
            }
            if (gPlayerActor.stats->state == PLAYER_STATE_BALL) {
                vecXZCopy(&gBall.vel, &D_801ED3C4);
                func_801B182C();
            } else {
                vecXZCopy(&gPlayerActor.vel, &D_801ED3C4);
            }
        }
        if (o->cat->unk1A > 0) {
            if (--o->cat->unk1A == 0) {
                o->spin->turn.x = -o->spin->turn.x / 4.0f;
                o->cat->unk1A = -1;
                gPlayerActor.flags = (gPlayerActor.flags | 0x2000) & ~0x10;
                if (gPlayerActor.stats->state == PLAYER_STATE_BALL) {
                    gBall.vel = D_801ED3C4;
                    actorPushAlongHeading(&gPlayerActor, &gBall, o->cat->unk0C, 100000.0f);
                    gBall.vel.y = o->cat->unk10;
                    gBall.flags |= 0x01000000;
                } else {
                    gPlayerActor.vel = D_801ED3C4;
                    playerSetState(PLAYER_STATE_AIR);
                    actorAccelForward(&gPlayerActor, gPlayer.catapult->cat->unk0C, 100000.0f);
                    gPlayerActor.vel.y = o->cat->unk10;
                    gPlayerActor.damping = D_8028FBCC;
                    gPlayerActor.flags |= 0x01000000;
                }
            }
        } else if (o->cat->unk1A != 0) {
            if (--o->cat->unk1A == (1 - o->cat->unk20) * 4) {
                gPlayer.catapult = NULL;
                o->spin->turn.x = 0.0f;
                o->spin->angle.x = 0.0f;
                o->cat->unk1A = 0;
            }
        }
    }
    if (gPlayerActor.col->plats[0] != NULL && gPlayerActor.col->plats[0]->cat != NULL &&
        gPlayerActor.col->plats[0]->cat->unk14 != 0 &&
        gPlayerActor.col->plats[0]->cat->unk18 == 0 && gPlayerActor.col->plats[0]->cat->unk1A == 0) {
        cup = gPlayerActor.col->plats[0]->cat->unk00;
        if (gPlayerActor.col->plats[0]->spin != NULL) {
            vec3RotateY(&cup, &cup, gPlayerActor.col->plats[0]->spin->angle.y);
        }
        VADD(&cup, &gPlayerActor.col->plats[0]->act.pos, &cup);
        if ((gPlayerActor.stats->state == PLAYER_STATE_BALL && vec3DistSq(&gBall.col->unk010[0], &cup) < 100.0f) ||
            (gPlayerActor.stats->state != PLAYER_STATE_BALL && vec3Dist(&gPlayerActor.col->unk010[0], &cup) < 10.0f)) {
            if (gPlayerActor.stats->state == PLAYER_STATE_BALL) {
                vecXZCopy(&gBall.vel, &D_801ED3C4);
                func_801B1E48();
                gBall.spin.w = 0.0f;
            } else {
                playerToIdle();
                vecXZCopy(&gPlayerActor.vel, &D_801ED3C4);
            }
            debugPrint(sprintf(gDebugBuf, "catapult activated\n"));
            gPlayer.catapult = gPlayerActor.col->plats[0];
            gPlayer.catapult->cat->unk18 = 10;
            gPlayer.catapult->cat->unk16 = 0;
            gPlayer.stateLock = gPlayer.catapult->cat->unk20 + 0xB;
            playerLockInput(gPlayer.stateLock);
            gPlayerActor.targetRot.y = angleWrap(gPlayerActor.col->plats[0]->spin->angle.y + 3.141592654);
        }
    }
}

/* Raises gPlayer.inputLock to at least `frames`, in game modes 4 and 5 only.
 * The parameter is s16: the compare narrows it (sll/sra 16) and the store
 * writes the register as it came.  unk1C is a member: the ROM forms its
 * address once and reads and writes 0($a1); as a global of its own both
 * references are absolute (notes/nearmiss had this at 4/16 for want of the
 * object, which playerInit gives).
 * Non-static __inline: func_80173F6C has a copy with 0x14 substituted. */
__inline void playerLockInput(s16 frames) {
    if (gGameState[0].mode == 4 || gGameState[0].mode == 5) {
        if (gPlayer.inputLock < frames) {
            gPlayer.inputLock = frames;
        }
    }
}

/* Whether the player and actor `a` are on opposite sides of an edge of plane
 * `pl`, in plan (x and z only).  Edges whose unk58 is -1 are not tested.  At
 * the first edge that separates them the player is turned to face along it,
 * gPlayerEdgePoint gets the point of the edge between its two corners in the ratio
 * of the player's distances to them, and the answer is 1.
 * edge is the edge turned a quarter (x = -dz, z = dx); rel is used three
 * times.  The skipped edge is a `continue`: with the body inside
 * `if (pl->unk58[i] != -1.0f)` the first branch is a plain `bc1t` with an
 * empty slot where the ROM has `bc1tl` and the loop's first increment in it
 * (144 words for 145).  d1 and d2 serve both the dot products and the two
 * lengths ($f20 and $f6 throughout). */
static s32 playerFindEdge(Actor *a, Plane *pl) {
    Vec3f edge;
    Vec3f rel;
    f32 d1;
    f32 d2;
    s32 i;
    s32 j;

    for (i = 0; i < 3; i++) {
        if (pl->edgeLen[i] == -1.0f) {
            continue;
        }
        j = (i + 1) % 3;
        edge.x = -pl->v[i].z + pl->v[j].z;
        edge.z = pl->v[i].x - pl->v[j].x;
        rel.x = gPlayerActor.pos.x - pl->v[j].x;
        rel.z = gPlayerActor.pos.z - pl->v[j].z;
        d1 = rel.x * edge.x + rel.z * edge.z;
        rel.x = a->pos.x - pl->v[j].x;
        rel.z = a->pos.z - pl->v[j].z;
        d2 = rel.x * edge.x + rel.z * edge.z;
        if (d1 * d2 < 0.0f) {
            gPlayerActor.rot.y = gPlayerActor.targetRot.y = angleWrap(atan2Table(edge.x, edge.z));
            vecXZSub(&edge, &gPlayerActor.pos, &pl->v[i]);
            vecXZSub(&rel, &gPlayerActor.pos, &pl->v[j]);
            d1 = VEC_LEN_XZ(&edge);
            d2 = VEC_LEN_XZ(&rel);
            vec3Combine(&gPlayerEdgePoint, &pl->v[i], d2 / (d1 + d2), &pl->v[j], d1 / (d1 + d2));
            return 1;
        }
    }
    return 0;
}

/* Starts the countdown in gPlayer.unk502: the player's velocity and the
 * held-actor fields are cleared, the hands go to state 2 and, unless a fixed
 * shot is running, the camera is pointed back at the player.
 * The range test on the game mode and the max-update of unk1C are
 * playerLockInput(0x14), open-coded: the 0x14 is in a register of its own ahead
 * of the test (0x80173FF0) and unk1C is addressed absolutely at both
 * references, where the same two statements written out here give
 * `slti`/`li` in place and are 56/59. */
void func_80173F6C(s16 frames) {
    gPlayerActor.vel = D_801ED3C4;
    gPlayer.unk16 = 0;
    gPlayer.ridden = NULL;
    gPlayer.rideOffset = D_801ED3C4;
    playerSetState(PLAYER_STATE_AIR);
    playerLockInput(0x14);
    gPlayer.unk502 = frames;
    if (gCamera.shotTimer == 0) {
        gCamera.follow = &gPlayerActor.pos;
        gCamera.lead = &gPlayerActor.vel;
    }
}

/* The player is hurt (`kind` says how: 2 knocked back, 3 burnt, anything else
 * plain).  Holding is cancelled, state 0x1C, the fifteen counters from
 * gPlayerStats[5] capped at 0x28; then, unless already invulnerable
 * (gPlayer.deathTimer), level 0x28 goes to the continue screen and every other
 * level gets the hurt animation and sound for `kind` and 0x50 frames of
 * invulnerability.
 * `kind` is s16 (sll/sra 16 at 0x80174188; src/game/worldobj.c declares it
 * s32 and passes a constant).  The max-update of unk1C in modes 4 and 5 is
 * playerLockInput(0x3C) open-coded, as in func_80173F6C.  The three ways are a
 * switch with the sound's call written in each: the ROM has the three
 * `jal sfxPlayAt` apart and the first arm's play-or-stop ahead of it. */
void playerDie(s16 kind) {
    s32 i;

    gPlayerStats[PSTAT_HEALTH] = 0;
    powerUpEnd(6);
    if (gPlayer.ridden != NULL) {
        nmeReleaseGlover();
    }
    if (gControlMode == 0) {
        lookViewExit();
    }
    gPlayerActor.flags = (gPlayerActor.flags & ~8) | 0x11;
    gPlayerActor.stats->state = PLAYER_STATE_HURT;
    for (i = 0; i < 15; i++) {
        if (gPlayerStats[5 + i] > 0x28) {
            gPlayerStats[5 + i] = 0x28;
        }
    }
    if (gPlayer.deathTimer == 0) {
        if (gGameState[0].level == 0x28) {
            playerLoseLife();
        } else {
            playerSetState(PLAYER_STATE_HURT);
            playerScaleSize(&gPlayerActor.col->spheres[0].unk1C, 13.0f);
            playerLockInput(0x3C);
            switch (kind) {
            case 2:
                if (gPlayerActor.col->unk18A != 0) {
                    if (gPlayer.sfx[0].handle != 0) {
                        sfxSlotStop(&gPlayer.sfx[0]);
                    }
                    sfxPlayAt(randInt(3) + 0x111, &gPlayerActor.pos, 0x64, 0x80);
                    if (gPlayer.otherGlove == 0) {
                        animPlay(&gPlayerActor, 0x26, 0, 0, 0.5f);
                    }
                } else {
                    if (gPlayer.sfx[0].handle == 0) {
                        sfxSlotStart(&gPlayer.sfx[0], 0xA0, 0x64, &gPlayerActor.pos, 0x80);
                    }
                    animPlay(&gPlayerActor, 5, 1, 0, 0.0f);
                    gPlayerActor.stats->state = PLAYER_STATE_AIR;
                    gPlayer.airJumpUsed = 1;
                    gPlayer.gait = -1;
                    if (gCamera.unk1C8 == 0) {
                        gCamera.unk1C8 = 1;
                    }
                }
                break;
            case 3:
                sfxPlayAt(randInt(3) + 0x111, &gPlayerActor.pos, 0x64, 0x80);
                animPlay(&gPlayerActor, 0x14, 0, 0, 0.0f);
                gPlayerActor.flags &= ~0x100;
                break;
            default:
                sfxPlayAt(randInt(3) + 0x111, &gPlayerActor.pos, 0x64, 0x80);
                animPlay(&gPlayerActor, 0x28, 0, 0, 0.6f);
                break;
            }
            gPlayer.deathTimer = 0x50;
            if (gBallState.lostTimer != 0) {
                gBallState.lostTimer = 0x51;
            }
            gPlayer.stateLock = 0x50;
        }
    }
}

/* The player takes `amount` points of damage (1 if 0 is passed; a negative
 * amount empties the meter) from a hit of kind `kind`.  Nothing happens while
 * paused (gControlMode == 2), invulnerable (gPlayer.deathTimer) or still in the
 * last hit's pause (gPlayerStats[PSTAT_HURT_FRAMES]).  The other glove is lost in place of
 * health.  Whatever is held is let go; with nothing left it is
 * playerDie(kind); otherwise a sound, 0x3C frames of pause, state 0x1C,
 * an upward speed of 9 and a push of 13: kind 1 away from gPlayer.unk4C0
 * (taken relative to the platform unk4CC if there is one), kind 0 straight
 * back.
 * What the ROM decided:
 *  - `kind` is s32 and `amount` s16: `kind` is compared as it comes and narrowed
 *    only where it is passed on (0x8017443C), `amount` is narrowed at each use.
 *    src/game/bullet.c and src/game/worldobj.c declare both s32 and pass
 *    constants;
 *  - `dmg` is a copy of amount ($s1 beside $s0) and `push` a variable set to
 *    13 at the top ($f20, loaded at 0x801743E4 ahead of the first test) and
 *    negated in each arm;
 *  - the switch has a third case with no code of its own, at 2 or above:
 *    the dispatch is `beq 1` / `slti 2` / `beql 0` (0x80174660), the tree
 *    cc1 builds for three values.  With cases 1 and 0 alone it is
 *    `beql 0` / `bne 1` and the function is 249 words for 253.  Which value
 *    the third case names the ROM cannot say; 2 is the next kind
 *    playerDie knows;
 *  - the max-update of unk1C is playerLockInput(0x14) open-coded once more. */
void playerDamage(s32 kind, s16 amount) {
    Vec3f away;
    s16 dmg = amount;
    f32 push = 13.0f;

    powerUpEnd(6);
    if (gControlMode == 2) {
        return;
    }
    if (gPlayer.deathTimer != 0) {
        return;
    }
    if (gPlayerStats[PSTAT_HURT_FRAMES] != 0) {
        return;
    }
    if (amount == 0) {
        dmg = 1;
    }
    if (gPlayer.otherGlove != 0) {
        playerRestoreGlove();
        playerDie(kind);
        gPlayer.deathTimer = 1;
        gBallState.lostTimer = 0;
        return;
    }
    playerScaleSize(&gPlayerActor.col->spheres[0].unk1C, push);
    gPlayerActor.damping = D_8028FBCC;
    if (dmg >= 0) {
        if (!(gCheatsOn & 0x40)) {
            gPlayerStats[PSTAT_HEALTH] -= dmg;
        }
    } else {
        gPlayerStats[PSTAT_HEALTH] = 0;
    }
    playerLockInput(0x14);
    if (func_8015C4C8() == 1) {
        playerSetState(9);
        gPlayerActor.vel = D_801ED3C4;
        gPlayerActor.flags |= 0x18;
    }
    if (gPlayerActor.stats->state == PLAYER_STATE_RIDE || gPlayerActor.stats->state == 0x28) {
        playerLetGoRide();
    }
    if (gPlayerActor.stats->state == PLAYER_STATE_ON_BALL) {
        playerLetGo();
    }
    if (gPlayerStats[PSTAT_HEALTH] <= 0) {
        if (gGameState[0].level == 0x28) {
            gPlayerStats[PSTAT_HURT_FRAMES] = 5;
        }
        playerDie(kind);
        return;
    }
    D_80284DF0 = 0x800;
    sfxPlayAt(randInt(4) + 0x105, &gPlayerActor.pos, 0x8C, 0x80);
    if (gGameState[0].level == 0x28) {
        gPlayerStats[PSTAT_HURT_FRAMES] = 5;
        return;
    }
    gPlayerStats[PSTAT_HURT_FRAMES] = 0x3C;
    playerSetState(PLAYER_STATE_HURT);
    gPlayerActor.vel.y = 9.0f;
    switch (kind) {
    case 1:
        if (gPlayer.unk4CC == NULL) {
            vecXZSub(&away, &gPlayerActor.pos, &gPlayer.unk4C0);
        } else {
            vecXZSub(&away, &gPlayerActor.pos, &gPlayer.unk4CC->act.pos);
            vecXZAdd(&away, &away, &gPlayer.unk4C0);
        }
        vecXZNormalize(&away);
        push = -push;
        away.x *= push;
        away.z *= push;
        if (VEC_LEN_XZ(&away) != 0.0f) {
            vecXZSub(&gPlayerActor.vel, &gPlayerActor.vel, &away);
        } else {
            actorAccelForward(&gPlayerActor, push, gPlayerActor.beh->maxSpeed);
        }
        break;
    case 0:
        push = -push;
        actorAccelForward(&gPlayerActor, push, gPlayerActor.beh->maxSpeed);
        break;
    case 2:
        break;
    }
}

/* The end of a death: playerUpdate calls it when gPlayer.deathTimer runs out
 * (playerDie at once on level 0x28).  If levelIsBonus() says so the health
 * is refilled and the level left with exit reason 5; otherwise a life is
 * taken (the HUD call, then the decrement, unless gCheatsOn & 8), at -1
 * lives gGameOverTick and gWorldFrozen are set, and the health is refilled.
 * Off level 0x28 a zero unk508->unk54->unk02 is set to 0x41.
 * The decrement and its test are two statements: the ROM forms &gPlayerStats[PSTAT_LIVES]
 * once for the pair (0x8017481C) and reads the element again, absolutely,
 * for the test behind the join (0x80174850).  `if (--gPlayerStats[PSTAT_LIVES] == -1)`
 * is one word short (76 for 77). */
void playerLoseLife(void) {
    if (levelIsBonus() != 0) {
        gPlayerStats[PSTAT_HEALTH] = 3;
        levelExitRequest(5, 1, 0);
        return;
    }
    if (!(gCheatsOn & 8)) {
        debrisSpawn(D_8028F714, D_8028F718, -4.0f, 12.0f, 1, 1);
        gPlayerStats[PSTAT_LIVES]--;
        if (gPlayerStats[PSTAT_LIVES] == -1) {
            gGameOverTick = 1;
            gWorldFrozen = 1;
        }
    }
    if (gPlayerStats[PSTAT_LIVES] != -1) {
        gPlayerStats[PSTAT_HEALTH] = 3;
    }
    if (gGameState[0].level != 0x28 && gPlayer.unk508 != NULL && gPlayer.unk508->rest->countdown == 0) {
        gPlayer.unk508->rest->countdown = 0x41;
    }
    if (gControlMode == 0) {
        lookViewExit();
    }
}

/* What the platform under the player drives.  If the first thing the player
 * stands on (unkD8->unk178[0]) has a path whose unk50 is -1 or -2: when it
 * also has a gear with an id list, every platform with that id
 * (platFindNext walks the list at D_802904D4) gets the gear's vector as its
 * velocity, plus its own gear's unk34; otherwise, in state 0x12, the path is
 * started (unk50 = 1) and, if it was at -1, the platform's flags get 2 and
 * lose 0x800.  Failing all that the same velocity pass is made for the
 * second thing stood on, if its path is at -1.
 * Everything is read through gPlayerActor.col each time; the ROM reloads the
 * chain after every call and at every join.  The gear's id list is an array:
 * the test at 0x80174918 is of its address (`addiu $v0,$v1,0xC` / `beqz`). */
static void playerDrivePlats(void) {
    Plat *q;

    if (gPlayerActor.col->plats[0] != NULL && gPlayerActor.col->plats[0]->path != NULL &&
        (gPlayerActor.col->plats[0]->path->wait == -1 || gPlayerActor.col->plats[0]->path->wait == -2)) {
        if (gPlayerActor.col->plats[0]->mvSpn != NULL && gPlayerActor.col->plats[0]->mvSpn->unk0C != NULL) {
            for (q = platFindNext(&D_802904D4, gPlayerActor.col->plats[0]->mvSpn->unk0C[0]); q != NULL;
                 q = platFindNext(q, gPlayerActor.col->plats[0]->mvSpn->unk0C[0])) {
                q->act.vel = gPlayerActor.col->plats[0]->mvSpn->unk00;
                if (q->mvSpn != NULL) {
                    q->act.vel.x += q->mvSpn->unk34.x;
                    q->act.vel.y += q->mvSpn->unk34.y;
                    q->act.vel.z += q->mvSpn->unk34.z;
                }
            }
        } else if (gPlayerActor.stats->state == PLAYER_STATE_POUND) {
            if (gPlayerActor.col->plats[0]->path->wait == -1) {
                gPlayerActor.col->plats[0]->pathStop |= 2;
                gPlayerActor.col->plats[0]->pathStop &= ~0x800;
            }
            gPlayerActor.col->plats[0]->path->wait = 1;
        }
    } else if (gPlayerActor.col->plats[1] != NULL && gPlayerActor.col->plats[1]->path != NULL &&
               gPlayerActor.col->plats[1]->path->wait == -1 &&
               gPlayerActor.col->plats[1]->mvSpn != NULL && gPlayerActor.col->plats[1]->mvSpn->unk0C != NULL) {
        for (q = platFindNext(&D_802904D4, gPlayerActor.col->plats[1]->mvSpn->unk0C[0]); q != NULL;
             q = platFindNext(q, gPlayerActor.col->plats[1]->mvSpn->unk0C[0])) {
            q->act.vel = gPlayerActor.col->plats[1]->mvSpn->unk00;
            if (q->mvSpn != NULL) {
                q->act.vel.x += q->mvSpn->unk34.x;
                q->act.vel.y += q->mvSpn->unk34.y;
                q->act.vel.z += q->mvSpn->unk34.z;
            }
        }
    }
}

/* Whether the player can reach the ball from where it is: not while someone
 * else holds the ball, not while gBallState says the player is busy (unk00,
 * unk1E 1 or 5), not with flag 0x8000, and for a ball flagged 0x200000 only
 * while it is free and the player is not in position 3.  Then either the
 * two are within their radii plus 2.5 * a (after 0x32 frames of unk1A), or
 * the ball is in the air, falling, more than b above the player and within
 * a of it in plan.  a and b are 0x1E and 0 in state 0x1F, 0x14 and 0x14
 * otherwise.  The `addiu $s0,$zero,0x14` in the slot of the state test is the
 * else arm's first statement, taken by reorg. */
static s32 playerBallInReach(void) {
    s32 a;
    s32 b;

    if (gBall.owner != NULL && gBall.owner != &gPlayerActor) {
        return 0;
    }
    if (gBallState.lostTimer != 0) {
        return 0;
    }
    if (gBallState.state == 1 || gBallState.state == 5) {
        return 0;
    }
    if (gPlayerActor.flags & 0x8000) {
        return 0;
    }
    if (gBall.flags & 0x200000) {
        if (gBall.stats->unk09 != 0) {
            return 0;
        }
        if (gPlayerActor.stats->unk09 == 3) {
            return 0;
        }
    }
    if (gPlayerActor.stats->state == 0x1F) {
        a = 0x1E;
        b = 0;
    } else {
        a = 0x14;
        b = 0x14;
    }
    if (gBallState.unk1A >= 0x32) {
        if (vec3Dist(&gPlayerActor.pos, &gBall.pos) < gBall.radius + gPlayerActor.radius + a * 2.5) {
            return 1;
        }
    }
    if (gBall.col->unk188 != 0) {
        return 0;
    }
    if (gBall.vel.y < 0.0f) {
        if (gBall.pos.y - gPlayerActor.pos.y > b) {
            if (vecXZDist(&gPlayerActor.pos, &gBall.pos) < a) {
                return 1;
            }
        }
    }
    return 0;
}

/* The three helpers that fly with the player, each an actor record inside
 * gPlayer and live while its model (unkC8) is set.
 * unk1F8 and unk2DC circle the player, 20 out, bobbing 3..8 above it on
 * sineWave, turning 0.3 a frame in opposite senses; while their timer
 * D_8028F1FC[unk20] runs they shrink (the first clamped at zero, the second
 * not) and every other frame from 0x10 on they leave a particle of kind 6.
 * unk3C0 hangs 22 off whatever it is tied to (unk2C: the player, or
 * something carried differently), spinning by gPlayer.unk50C, its
 * orientation composed from that actor's turn and tilt.
 * What the ROM decided:
 *  - off is set x, y, z with the call in y's right-hand side: x is stored
 *    in the call's slot, and the 0.0f passed as the phase and the z stored
 *    behind the call are one register ($f20).  With z ahead of the call cc1
 *    stores it and passes the slot's value back (391/399 LCS);
 *  - the first helper's shrink is MAX(0.0, x - 0.008) per axis, a double
 *    compare with each arm narrowed by itself (c.lt.d against two mtc1
 *    zeroes, 0x80174EAC); the second's is the plain difference;
 *  - func_801AE2E8 is called with FOUR arguments here: `addiu $a3,$a3,-0x3E8`
 *    (unk20 - 1000) at 0x80174FB4 and 0x80175178, as its definition in
 *    src/game/bullet.c declares (include/bullet.h);
 *  - axis's vector part is copied from off a float at a time
 *    (0x8017530C..0x80175328): a Quat's members from a Vec3f's. */
static void playerCompanionsUpdate(void) {
    Quat axis;
    Quat turn;
    Quat base;
    Vec3f off;
    Actor *t;

    if (gPlayer.unk1F8.model != NULL) {
        off.x = 20.0f;
        off.y = sineWave(sBobPeriod, 0.0f, gModeFrames) * 5.0f + 3.0f;
        off.z = 0.0f;
        vec3RotateY(&off, &off, -gPlayer.unk1F8.rot.y);
        VADD(&gPlayer.unk1F8.pos, &gPlayerActor.pos, &off);
        gPlayer.unk1F8.rot.y = angleWrap(gPlayer.unk1F8.rot.y + 0.3);
        eulerToQuat(&gPlayer.unk1F8.orient, &gPlayer.unk1F8.rot.x);
        if (D_8028F1FC[gPlayer.unk1F8.kind] < 0x19) {
            gPlayer.unk1F8.scale.x = MAX(0.0, gPlayer.unk1F8.scale.x - 0.008);
            gPlayer.unk1F8.scale.y = MAX(0.0, gPlayer.unk1F8.scale.y - 0.008);
            gPlayer.unk1F8.scale.z = MAX(0.0, gPlayer.unk1F8.scale.z - 0.008);
        }
        if (D_8028F1FC[gPlayer.unk1F8.kind] >= 0x10 && !(gModeFrames & 1)) {
            off.x = off.z = 0.0f;
            off.y = 5.0f;
            func_801AE2E8(6, &gPlayer.unk1F8.pos, &off, gPlayer.unk1F8.kind - 0x3E8);
        }
    }
    if (gPlayer.unk2DC.model != NULL) {
        off.x = 20.0f;
        off.y = sineWave(sBobPeriod, 0.0f, gModeFrames) * 5.0f + 3.0f;
        off.z = 0.0f;
        vec3RotateY(&off, &off, -gPlayer.unk2DC.rot.y);
        VADD(&gPlayer.unk2DC.pos, &gPlayerActor.pos, &off);
        gPlayer.unk2DC.rot.y = angleWrap(gPlayer.unk2DC.rot.y - 0.3);
        eulerToQuat(&gPlayer.unk2DC.orient, &gPlayer.unk2DC.rot.x);
        if (D_8028F1FC[gPlayer.unk2DC.kind] < 0x1E) {
            gPlayer.unk2DC.scale.x = gPlayer.unk2DC.scale.x - 0.01;
            gPlayer.unk2DC.scale.y = gPlayer.unk2DC.scale.y - 0.01;
            gPlayer.unk2DC.scale.z = gPlayer.unk2DC.scale.z - 0.01;
        }
        if (D_8028F1FC[gPlayer.unk2DC.kind] >= 0x10 && !(gModeFrames & 1)) {
            off.x = off.z = 0.0f;
            off.y = 5.0f;
            func_801AE2E8(6, &gPlayer.unk2DC.pos, &off, gPlayer.unk2DC.kind - 0x3E8);
        }
    }
    if (gPlayer.unk3C0.model != NULL) {
        t = gPlayer.unk3C0.owner;
        off.x = 0.0f;
        if (t == &gPlayerActor) {
            off.y = 1.0f;
            off.z = -0.13636364f;
        } else {
            off.y = -0.9f;
            off.z = -0.45f;
        }
        vec3RotateAxis(&off, &off, t->rot.x, 0);
        vec3RotateY(&off, &off, t->rot.y);
        vec3AddScaled(&gPlayer.unk3C0.pos, &t->pos, &off, -22.0f);
        gPlayer.unk3C0.rot.y = angleWrap(gPlayer.unk3C0.rot.y - gPlayer.unk50C);
        axis.xyz.x = 1.0f;
        axis.xyz.y = 0.0f;
        axis.xyz.z = 0.0f;
        if (t == &gPlayerActor) {
            axis.w = gPlayerActor.rot.x + 3.141592654;
        } else {
            axis.w = t->rot.x;
        }
        axisAngleToQuat(&turn, &axis);
        D_801ED3E0.w = t->rot.y;
        axisAngleToQuat(&axis, &D_801ED3E0);
        quatMul(&base, &axis, &turn);
        off.x = 0.0f;
        off.z = 0.0f;
        off.y = 1.0f;
        vec3RotateAxis(&off, &off, t->rot.x, 0);
        vec3RotateY(&off, &off, t->rot.y);
        axis.xyz.x = off.x;
        axis.xyz.y = off.y;
        axis.xyz.z = off.z;
        axis.w = gPlayer.unk3C0.rot.y - t->rot.y;
        axisAngleToQuat(&turn, &axis);
        quatMul(&gPlayer.unk3C0.orient, &turn, &base);
    }
}

/* *a = b scaled by gPlayerSizeScale, per frame (the 0.05); with gPlayerStats[9] set
 * it is scaled again by the player's x scale, or by D_801EEC3C when that is
 * zero.  Not on level 0x28.
 * The ROM keeps the 0.05 in $f6 from the first division to the second, across
 * the join behind the zero test.  cse carries a register over a block the
 * branch skips only when that block is an `if` with no else, so the default
 * is an `if` on a local; as a conditional expression the constant is loaded
 * a second time (41 words for 37). */
void playerScaleSize(f32 *a, f32 b) {
    f32 s;

    if (gGameState[0].level != 0x28) {
        *a = b * gPlayerSizeScale / 0.05;
        if (gPlayerStats[9] != 0) {
            s = gPlayerActor.scale.x;
            if (s == 0.0f) {
                s = D_801EEC3C;
            }
            *a = *a * (s / 0.05);
        }
    }
}

/* Throws `a` with the player's velocity: a push of 5.25 scaled by the ratio
 * of the two masses (beh->mass), and twice that as upward speed.
 * The constant is in the variable before the ratio is multiplied into it
 * (`lwc1 $f20` then `mul.s $f20,$f0,$f20`, 0x80175470): written as one
 * expression, in either operand order, or with the ratio assigned first, the
 * quotient takes $f20 and the constant $f0 (36/41, five spellings). */
static void playerThrowHigh(Actor *a) {
    f32 f = 5.25f;

    a->vel = gPlayerActor.vel;
    f *= gPlayerActor.beh->mass / a->beh->mass;
    actorPushAlongHeading(&gPlayerActor, a, f, a->beh->maxSpeed);
    a->vel.y = f * 2.0f;
    actorCapSpeed(a, a->beh->maxSpeed);
}

/* Throws `a` with the player's velocity: the same mass ratio as
 * playerThrowHigh, here in double, 5.25 of it upward and 14 as the push.
 * Both products are computed before the store to vel.y (one load of each
 * mass serves both), so they are two locals. */
static void playerThrowLong(Actor *a) {
    f32 y;
    f32 s;

    a->vel = gPlayerActor.vel;
    y = gPlayerActor.beh->mass * 5.25 / a->beh->mass;
    s = gPlayerActor.beh->mass * 14.0 / a->beh->mass;
    a->vel.y = y;
    actorPushAlongHeading(&gPlayerActor, a, s, a->beh->maxSpeed);
}

/* Makes the ball's stand-in (particle kind 0xD at the ball) and keeps it in
 * gPlayer.unk518: the ball's ActBeh copied whole, its flags (plus 0x80
 * when D_801EF468 is set, minus 8, plus 0x40000000), the player as owner,
 * the ball's radius pair and unk70, and one of two colours by the player's
 * state.
 * The pointer is a member and is read again from memory after every store
 * made through it.  The flags are an if/else: as a conditional expression
 * the two arms share one store and the function is six words short. */
static void playerMakeBallCopy(void) {
    gPlayer.unk518 = pclSpawn(0xD, &gBall.pos, &D_801ED3C4, 0, 0);
    if (gPlayer.unk518 != NULL) {
        *gPlayer.unk518->act.beh = *gBall.beh;
        if (D_801EF468 != 0) {
            gPlayer.unk518->act.flags = gBall.flags | 0x80;
        } else {
            gPlayer.unk518->act.flags = gBall.flags;
        }
        gPlayer.unk518->act.flags &= ~8;
        gPlayer.unk518->act.flags |= 0x40000000;
        gPlayer.unk518->act.owner = &gPlayerActor;
        gPlayer.unk518->act.col->spheres[0].unk18 = gBall.col->spheres[0].unk18;
        gPlayer.unk518->act.col->spheres[0].unk1C = gBall.col->spheres[0].unk1C;
        gPlayer.unk518->act.damping = gBall.damping;
        if (gPlayerActor.stats->state == PLAYER_STATE_AIM_HIGH) {
            gPlayer.unk518->spr.r = sAimHighR;
            gPlayer.unk518->spr.g = sAimHighG;
            gPlayer.unk518->spr.b = sAimHighB;
        } else {
            gPlayer.unk518->spr.r = sAimLongR;
            gPlayer.unk518->spr.g = sAimLongG;
            gPlayer.unk518->spr.b = sAimLongB;
        }
    }
}

/* The player has come down on plane `pl`: on a surface kind that allows it
 * (unk10 >= 1) and a slope flatter than 1 - 0.25 / unk18, either state 0x23
 * is confirmed (gPlayer.stateLock = 1) or it is entered, with unk570 and
 * unk530 recording how steep the plane is.
 * moved (position minus the position before, 0x801757A0..0x801757CC) is
 * computed and stored and nothing reads it; the three stores are the ROM's.
 * The last test is written `y > D_801EF474`: the plane's y is loaded first
 * (0x80175884); with the operands the other way round the two loads swap
 * (93/97). */
static void playerCheckSlide(Plane *pl) {
    Vec3f moved;

    if (gSurfTypes[pl->surf].grip < 1.0f) {
        return;
    }
    VSUB(&moved, &gPlayerActor.pos, &gPlayerActor.prevPos);
    if (pl->n.y <= (f32)(1.0 - 0.25 / gSurfTypes[pl->surf].unk18)) {
        if (gPlayerActor.stats->state == PLAYER_STATE_SLIDE) {
            gPlayer.stateLock = 1;
        } else {
            if (pl->n.y <= D_801EF474 / gSurfTypes[pl->surf].unk18) {
                gPlayer.unk570 = 0;
            } else {
                gPlayer.unk570 = 1;
            }
            if (pl->n.y > D_801EF474) {
                gPlayer.unk530 = 0;
            } else {
                gPlayer.unk530 = 1;
            }
            playerSetState(PLAYER_STATE_SLIDE);
        }
    }
}

/* Sets the player up as the plain glove: the two "white" textures, a fresh
 * ActBeh with the glove's constants, radius 13 at gPlayerSizeScale's scale (halved
 * on level 0x13), shadow, flags.  With `reset` set the object at gPlayer is
 * started over as well: the whole of it zeroed (0x5AC bytes; this call is
 * what gives the object its base and size, see Player) and its two embedded
 * actors made again.  On level 0x28 the player is the robot instead: the
 * behaviour D_801EE4D0, radius 180, state 0x29, and four of its model's
 * parts ("bot_foot_R" ...) tied to collision records 1..4.
 * What the ROM decided:
 *  - `name` is the sprintf buffer, sixteen bytes by the frame (0x10..0x1F
 *    under $s0; a BLK local's size is only known to the next multiple of 8);
 *  - gGloveTex is an array of two: the second texture goes to
 *    `addiu $a0,$s0,4` off the first (0x80175980);
 *  - the two radii of the second embedded actor are one chained assignment
 *    (one load of the pointer for both stores, 0x80175C10); as two statements
 *    the pointer is reloaded and the function is 382 words for 380.  The
 *    0.92 behind the robot's behaviour is three statements: as one chain the
 *    constant's load and the pointer's swap (376/380).  The other pairs and
 *    triples are chains by their store order (last named first);
 *  - one 10.0 serves unkD0->unk00 and the three stores behind the calls, in
 *    $f20: cse carries the register down the fall-through of `reset != 0`. */
void playerInit(s32 reset) {
    char name[16];

    D_801EEBD8 = D_801ED3D0;
    gPlayerActor.kind = 1;
    sPlayerBlur = NULL;
    sRideBlur = NULL;
    sprintf(name, "white.bmp");
    texFind((void **)&gGloveTex[0], crcString(name), 1);
    sprintf(name, "whitered.bmp");
    texFind((void **)&gGloveTex[1], crcString(name), 1);
    memZero((u8 *)gPlayerActor.beh, 0x50);
    gPlayerActor.damping = 0.6f;
    gPlayerActor.beh->unk2C = 1.0f;
    gPlayerActor.beh->spinDamping = 0.8f;
    gPlayerActor.beh->sphereRate = 10.0f;
    D_8028FBCC = 0.6f;
    gPlayerActor.beh->steer[1] = 1;
    gPlayerActor.beh->steer[0] = 1;
    gPlayerActor.flags = 0x40091D;
    gPlayerActor.rot.z = gPlayerActor.targetRot.z = 0.0f;
    gPlayerActor.rot.x = gPlayerActor.targetRot.x = 0.0f;
    if (gGameState[0].level == 0x13) {
        gPlayerSizeScale = 0.025f;
    } else {
        gPlayerSizeScale = 0.05f;
    }
    gPlayerActor.col->spheres[0].unk18 = gPlayerActor.col->spheres[0].unk1C = gPlayerSizeScale * 13.0 / 0.05;
    gPlayerActor.shadow->size = gPlayerActor.col->spheres[0].unk18 * 0.65;
    gPlayerActor.shadow->groundDist = -1.0f;
    gPlayerActor.beh->turnSpeed = 0.6f;
    gPlayerActor.beh->maxSpeed = 14.0f;
    gPlayerActor.beh->moveSpeed = 7.0f;
    gPlayerActor.beh->damping = 0.8f;
    gPlayerActor.beh->minSpeed = 0.1f;
    gPlayerActor.beh->slopeLimit = 0.5f;
    gPlayerActor.unk22 = 1;
    gPlayerActor.beh->mass = 10.0f;
    if (reset != 0) {
        gPlayer.thought[0] = NULL;
        gPlayer.thought[1] = NULL;
        gPlayerActor.stats->state = PLAYER_STATE_IDLE;
        gPlayerActor.stats->prevState = PLAYER_STATE_IDLE;
        memZero((u8 *)&gPlayer, 0x5AC);
        gPlayer.unk16 = 0;
        memZero((u8 *)&gPlayer.unk030, 0xE4);
        actorAllocParts(&gPlayer.unk030, 1);
        memZero((u8 *)&gPlayer.probe, 0xE4);
        actorAllocParts(&gPlayer.probe, 3);
        gPlayer.probe.col->spheres[0].unk1C = gPlayer.probe.col->spheres[0].unk18 = 10.0f;
        gPlayer.probe.radius = 10.0f;
        if (gGameState[0].level == 0x28) {
            playerSetState(0x29);
            *gPlayerActor.beh = D_801EE4D0;
            gPlayerActor.col->spheres[0].unk18 = gPlayerActor.col->spheres[0].unk1C = gPlayerActor.beh->sphereRadius = 180.0f;
            gPlayerActor.beh->mass = 999999.0f;
            gPlayer.unk16 = 5;
            D_8028FBCC = 0.92f;
            gPlayerActor.damping = 0.92f;
            gPlayerActor.beh->damping = 0.92f;
            mdlFindNode(gPlayerActor.model->root, crcString("bot_foot_R"))->hit = &gPlayerActor.col->spheres[1];
            gPlayerActor.col->spheres[1].flags = 0x1F;
            mdlFindNode(gPlayerActor.model->root, crcString("bot_foot_L"))->hit = &gPlayerActor.col->spheres[2];
            gPlayerActor.col->spheres[2].flags = 0x1F;
            mdlFindNode(gPlayerActor.model->root, crcString("bot_sac01"))->hit = &gPlayerActor.col->spheres[3];
            gPlayerActor.col->spheres[3].flags = 0x1F;
            mdlFindNode(gPlayerActor.model->root, crcString("bot_hed_UFO"))->hit = &gPlayerActor.col->spheres[4];
            gPlayerActor.col->spheres[4].flags = 0x1F;
            mdlFindNode(gPlayerActor.model->root, crcString("bot_hed_light"))->flags.h.h32 |= 0x40;
            gPlayerActor.flags = 0x4000;
            gPlayerActor.vel.x = gPlayerActor.vel.y = gPlayerActor.vel.z = 0.0f;
            gPlayerActor.rot.x = gPlayerActor.rot.y = gPlayerActor.rot.z = 0.0f;
            gPlayerActor.orient = D_801ED3D0;
        }
    }
    gPlayerStats[PSTAT_CAST] = gPlayerStats[24] = 0xF;
    eulerToQuat(&gPlayerActor.orient, &gPlayerActor.rot.x);
}

/* The player rides what it is tied to (gPlayerActor.owner): each frame it is
 * moved to a point on that actor's back, found by sampling the actor's
 * model animation at its clock (unkDC->unk4C + unk0C) -- the height from the
 * y of the position and scale tracks, the lean from the rotation track --
 * and takes the actor's velocity.  For the first five frames
 * (gPlayer.stateFrames) it goes half the way.
 * What the ROM decided:
 *  - the three tracks are searched as func_80145298 (src/game/draw.c)
 *    searches its two, in that function's idiom: `d = b - a;
 *    frac = (f32)abs(d); frac = (time - a) / frac;`.  i0 and i1 are s32 here
 *    (no sll/sra at their uses; as s16, 401 words);
 *  - the rotation track is first narrowed by a binary search whose bounds
 *    are s16 (sll/sra 16 at every use, 0x80176130..0x801761C0) and whose
 *    midpoint is the linear search's own counter `k` ($a0 for both; with a
 *    variable of its own three registers rotate, 18 words);
 *  - the height is an if/else with the whole statement in each arm.  jump2
 *    merges the two tails and leaves the load of 21.0 ahead of the test; as
 *    `sy * (c ? 4.0f : 21.0f) + py * 0.05`, or with the product in a local,
 *    the y store sinks into the call's slot and the product leaves $f0
 *    (LCS 368/378, four spellings);
 *  - the `mul.s` in front of the `beql` at 0x801762E4 with a nop in its slot
 *    is the assembler's: cc1 has the multiply in the annulled slot
 *    (tools/fixup_asm.py pass 0b; this function is that rule's measured
 *    site and is 377 words without it);
 *  - VADD / VSUB / VSCALE with addresses.  The else arm is
 *    VSCALE(&step, 1.0f): the ROM stores the three unscaled values to step
 *    a second time there (0x8017640C..0x80176414), which is `x = x * 1.0f`
 *    after fold.  A tuning constant that was 1 in the shipped build, by the
 *    look of it. */
static void playerRideUpdate(void) {
    Vec3f seat;
    Vec3f step;
    Quat trackRot;
    MdlNode *o;
    f32 time;
    f32 frac;
    f32 py;
    f32 sy;
    s32 d;
    s32 i0, i1;
    s16 lo, hi;
    s32 k;

    o = gPlayerActor.owner->model->root;
    i1 = -1;
    i0 = -1;
    time = gPlayerActor.owner->anim->frame + gPlayerActor.owner->anim->speed;
    if (o->nPos >= 2) {
        for (k = 0; k < o->nPos; k++) {
            if (time < (f32)o->pos[k].t) {
                i0 = k;
                i1 = k - 1;
                break;
            }
        }
        if (i1 != -1) {
            d = o->pos[i0].t - o->pos[i1].t;
            frac = (f32)abs(d);
            frac = (time - (f32)o->pos[i1].t) / frac;
        } else {
            i0 = o->nPos - 1;
            i1 = i0;
            frac = 1.0f;
        }
        py = o->pos[i1].v[1] + (o->pos[i0].v[1] - o->pos[i1].v[1]) * frac;
    } else {
        py = o->pos[0].v[1];
    }
    if (o->nScale >= 2) {
        i0 = -1;
        i1 = -1;
        for (k = 0; k < o->nScale; k++) {
            if (time < (f32)o->scale[k].t) {
                i0 = k;
                i1 = k - 1;
                break;
            }
        }
        if (i1 != -1) {
            d = o->scale[i0].t - o->scale[i1].t;
            frac = (f32)abs(d);
            frac = (time - (f32)o->scale[i1].t) / frac;
        } else {
            i0 = o->nScale - 1;
            i1 = i0;
            frac = 1.0f;
        }
        sy = o->scale[i1].v[1] + (o->scale[i0].v[1] - o->scale[i1].v[1]) * frac;
    } else {
        sy = o->scale[0].v[1];
    }
    if (o->nRot >= 2) {
        i0 = -1;
        i1 = -1;
        hi = o->nRot - 1;
        lo = 0;
        while (lo <= hi) {
            k = (lo + hi) >> 1;
            if ((f32)o->rot[k].t == time) {
                break;
            }
            if (time < (f32)o->rot[k].t) {
                hi = k - 1;
            } else {
                lo = k + 1;
            }
        }
        if (lo > 0) {
            lo--;
        }
        for (k = lo; k < o->nRot; k++) {
            if (time < (f32)o->rot[k].t) {
                i0 = k;
                i1 = k - 1;
                break;
            }
        }
        if (i1 != -1) {
            d = o->rot[i0].t - o->rot[i1].t;
            frac = (f32)abs(d);
            frac = (time - (f32)o->rot[i1].t) / frac;
        } else {
            i0 = o->nRot - 1;
            i1 = i0;
            frac = 1.0f;
        }
        quatSlerp((Quat *)o->rot[i1].v, (Quat *)o->rot[i0].v, frac, &trackRot);
    }
    /* trackRot IS READ UNASSIGNED when the rotation track has fewer than two keys
     * (the ROM's own; landed under the standing ruling on uninitialised reads
     * the ROM performs).  The path: `bnez $v0,0x801762B0` at 0x8017611C, taken
     * for unk12 < 2, lands behind the `jal quatSlerp` at 0x801762A8, the
     * only instruction that writes sp+0x30..0x3F; `addiu $a2,$sp,0x30` at
     * 0x80176330 then hands the slot to vec3RotateQuat.  func_80145298
     * (src/game/draw.c), the same search, has an else arm there that
     * uses the track's first key; this function has none.  Placements of an
     * assignment that were built, each against the ROM's 378 words:
     *   else { trackRot = <the first key's four floats>; }      389 words
     *   else { trackRot = D_801ED3D0; }  (the identity)         390
     *   trackRot = D_801ED3D0; at the top of the function       388
     *   trackRot.x = trackRot.y = trackRot.z = 0.0f; trackRot.w = 1.0f; at the top   384
     * Every one adds its own loads and stores; none can be free. */
    if (gNmes[gPlayerActor.owner->stats->enemyIndex].ai.flags & 0x10) {
        seat.y = sy * 4.0f + py * 0.05;
    } else {
        seat.y = sy * 21.0f + py * 0.05;
    }
    seat.x = 0.0f;
    seat.z = -5.0f;
    vec3RotateQuat(&seat, &seat, &trackRot);
    vec3RotateY(&seat, &seat, gPlayerActor.rot.y);
    VADD(&seat, &seat, &gPlayerActor.owner->pos);
    VSUB(&step, &seat, &gPlayerActor.pos);
    if (gPlayer.stateFrames < 5) {
        VSCALE(&step, 0.5);
    } else {
        VSCALE(&step, 1.0f);
    }
    VADD(&gPlayerActor.pos, &gPlayerActor.pos, &step);
    gPlayerActor.vel = gPlayerActor.owner->vel;
}

/* The player lets go of the enemy it holds (gPlayer.ridden, a record of
 * gNmes[] found by its unkD4->unk02): the enemy's program is restarted
 * at instruction 7 (kind 0x1D) or 1, its two counters set, its animation
 * rewound for kinds 0x10 and 0x1D; then the same release as playerLetGo,
 * the camera back on the player, an upward speed of 5 and flag 0x100.
 * unk4F0 is a member and so is everything read through it: the index is
 * recomputed from memory at each of the five uses.  The release is written
 * out, not a call of playerLetGo: that function lies above this one, and
 * here &unk58.y stays in $s0 for the store behind the call. */
void playerLetGoRide(void) {
    if (gNmes[gPlayer.ridden->stats->enemyIndex].actor.kind == 0x1D) {
        nmeSetStep(&gNmes[gPlayer.ridden->stats->enemyIndex], 7, 0);
    } else {
        nmeSetStep(&gNmes[gPlayer.ridden->stats->enemyIndex], 1, 0);
    }
    gNmes[gPlayer.ridden->stats->enemyIndex].ai.pause = 0;
    gNmes[gPlayer.ridden->stats->enemyIndex].ai.cooldown = 0x32;
    if (gPlayer.ridden->kind == 0x10) {
        if (gPlayer.ridden->anim->seg == 0xF) {
            gPlayer.ridden->anim->speed = gPlayer.ridden->anim->segs[15].speed;
        } else {
            gPlayer.ridden->anim->qSpeed[0] = gPlayer.ridden->anim->segs[15].speed;
        }
    } else if (gPlayer.ridden->kind == 0x1D) {
        animPlay(gPlayer.ridden, 5, 1, 0, 0.0f);
    }
    gPlayer.unk23 = 5;
    gPlayer.ridden = NULL;
    gPlayer.unk16 = 0;
    playerSetState(PLAYER_STATE_AIR);
    gPlayerActor.stats->state = 9;
    gPlayerActor.vel.y = gPlayerActor.vel.y * 0.5;
    actorAccelForward(&gPlayerActor, -10.0f, gPlayerActor.beh->maxSpeed);
    gPads[gPadPort].pressed[PAD_Z] = 0;
    gCamera.follow = &gPlayerActor.pos;
    gCamera.lead = &gPlayerActor.vel;
    gPlayerActor.vel.y = 5.0f;
    gPlayerActor.flags |= 0x100;
}

/* The player lets go: hands to state 2, state 9, half the vertical speed and
 * a push of -10, and the pad's third "pressed" flag cleared. */
static void playerLetGo(void) {
    playerSetState(PLAYER_STATE_AIR);
    gPlayerActor.stats->state = 9;
    gPlayerActor.vel.y = gPlayerActor.vel.y * 0.5;
    actorAccelForward(&gPlayerActor, -10.0f, gPlayerActor.beh->maxSpeed);
    gPads[gPadPort].pressed[PAD_Z] = 0;
}

/* The player's size, once a frame while it changes shape (gPlayer.otherGlove
 * says which glove it is, unk540[2] counts the frames).  Out of the other glove:
 * the scale is halved until it is under 0.001 and playerRestoreGlove puts the
 * plain glove back, or eased up to D_801F00A0.  Into it: eased up to 0.05
 * for the first 0x32 frames, then halved, and under 0.001 the actor is
 * rebuilt as the other glove (model gNmeFrogModel, behaviour D_801EEB10, model
 * slot 0x3A, state 0x25).
 * CHOICE, each measured byte-identical: the two halvings as VSCALE or as
 * three member statements; the eight zeroes behind actorLink as these
 * four statements, as one chain, or with unk84 and unk78 apart (one zero
 * register serves them all either way).  Decided by the ROM: the eased value
 * is one chain x, y, z from the left (x is stored in each arm and the y and
 * z stores are shared, 0x801768F8), and unk058[0].unk1C is stored ahead of
 * unk18. */
static void playerGloveChangeUpdate(void) {
    if (gPlayer.otherGlove != 0) {
        if (gPlayer.unk540[2] < 0x32) {
            VSCALE(&gPlayerActor.scale, 0.5);
            if (gPlayerActor.scale.x <= 0.001) {
                playerRestoreGlove();
            }
        } else {
            if (gPlayerActor.scale.x < D_801F00A0 - 0.001) {
                gPlayerActor.scale.z = gPlayerActor.scale.y = gPlayerActor.scale.x =
                    gPlayerActor.scale.x + (D_801F00A0 - gPlayerActor.scale.x) / 2.0f;
            } else {
                gPlayerActor.scale.x = gPlayerActor.scale.y = gPlayerActor.scale.z = D_801F00A0;
            }
        }
    } else {
        if (gPlayer.unk540[2] < 0x32) {
            if (gPlayerActor.scale.x < 0.049) {
                gPlayerActor.scale.z = gPlayerActor.scale.y = gPlayerActor.scale.x =
                    gPlayerActor.scale.x + (0.05 - gPlayerActor.scale.x) / 2.0;
            } else {
                gPlayer.unk540[2] = 1;
                gPlayerActor.scale.x = gPlayerActor.scale.y = gPlayerActor.scale.z = 0.05f;
            }
        } else {
            VSCALE(&gPlayerActor.scale, 0.5);
            if (gPlayerActor.scale.x <= 0.001) {
                actorUnlink(&gPlayerActor);
                gPlayer.otherGlove = 1;
                gPlayerActor.model = gNmeFrogModel;
                screenFadeSet(0, 0xC8, 0, 0xFA, -0x1E);
                *gPlayerActor.beh = D_801EEB10;
                gPlayerActor.damping = D_8028FBCC;
                gPlayerActor.flags = gPlayerActor.beh->flags;
                gPlayerActor.col->spheres[0].unk18 = gPlayerActor.col->spheres[0].unk1C = gPlayerActor.beh->sphereRadius;
                nmeUniqueModel(&gPlayerActor, 0x3A);
                animReset(&gPlayerActor);
                actorLink(&gPlayerActor);
                gPlayerActor.scale.x = gPlayerActor.scale.y = gPlayerActor.scale.z = 0.0f;
                gPlayerActor.rot.z = gPlayerActor.targetRot.z = 0.0f;
                gPlayerActor.rot.x = gPlayerActor.targetRot.x = 0.0f;
                gPlayerActor.stats->squash.f = 0.0f;
                gPlayer.stateLock = 0;
                playerSetState(0x25);
                gPlayerActor.shadow->size = 8.0f;
                gPlayer.stateLock = 0;
            }
        }
    }
}

/* Puts the player back into the plain glove: flag 0x100000 off, the actor
 * unlinked and its model slot 0x3A released, "goodglov.ndo" loaded in its
 * place, the object at gPlayer reset (playerInit), scale zeroed, state
 * 2.  Every enemy record loses flag 0x400 and goes from kind 10 back to 1,
 * and whatever D_8029020C pointed at is released.
 * The scale is one chained assignment: z is stored first and one zero serves
 * all three. */
void playerRestoreGlove(void) {
    s32 i;

    gCheatsOn &= ~0x100000;
    actorUnlink(&gPlayerActor);
    nmeFreeModel(&gPlayerActor, 0x3A);
    objFind(&gPlayerActor.model, crcString("goodglov.ndo"), "goodglov.ndo", 1);
    gPlayer.otherGlove = 0;
    playerInit(0);
    animReset(&gPlayerActor);
    actorLink(&gPlayerActor);
    gPlayerActor.scale.x = gPlayerActor.scale.y = gPlayerActor.scale.z = 0.0f;
    playerToIdle();
    for (i = 0; i < gNmeCount; i++) {
        gNmes[i].ai.flags &= ~0x400;
        if (gNmes[i].actor.unk22 == 10) {
            gNmes[i].actor.unk22 = 1;
        }
    }
    if (D_8029020C != NULL) {
        D_8029020C->act.timer = 1;
        D_8029020C = NULL;
    }
}

/* The `&&` is the ROM's own shape, not a stylistic choice: the "false" value
 * is materialised in the `beqz` delay slot, which is what short-circuit
 * evaluation of a boolean-valued expression produces.  The 0.0f comparand
 * comes from `mtc1 $zero` rather than from a pool literal, which is how cc1
 * spells the float constant zero. */
static s32 playerOnBouncyPlat(void) {
    Plat *s = gPlayerActor.col->plats[0];

    return (s != NULL) && (s->unk70 != 0.0f);
}

/* The player's ground marker: a "Footprnt" particle on the plane the player
 * stands on most squarely (actorTopPlane), lowered by the player's unk30
 * over 1.1, with the player's contact object as its unk0C.  Its size n is 15
 * with gPlayerStats[9] set and 10 without.  The particle, its position and n
 * are kept in gPlayer (unk558, unk548, unk554), and a sound is played
 * with n * 100 and n * 25 as its distances.
 * footprintInit returns a value here (`beqz $v0` at 0x80176D38);
 * src/game/water.c declares it void.
 * The five stores behind the call: all 120 orders were built and four are
 * byte-identical (the y first, unk8A last, unk2F not the last of the other
 * three); this is the first of them.  unk2F is read back from memory for the quotient
 * (`sb` then `lbu`, 0x80176D5C), and the quotient goes to a u8 through the
 * unsigned conversion. */
static void playerMakeFootprint(void) {
    Plane *plane;
    s32 planeIdx;
    Footprint *p;
    s32 n;

    actorTopPlane(&gPlayerActor, &plane, &planeIdx);
    p = jalloc(0x90, 1, "Footprnt");
    p->plat = gPlayerActor.col->plats[0];
    n = gPlayerStats[9] != 0 ? 15 : 10;
    if (footprintInit(p, &gPlayerActor.pos, &plane->n, n / 2 + 1, n, gTexBlastRing, 6, 0x800) != 0) {
        p->pos.y = p->pos.y - gPlayerActor.radius / 1.1;
        p->alpha = 0x96;
        p->alphaTo = 0;
        p->size = n / 10;
        p->alphaStep = (f32)p->alpha / n;
        p->r = 0xFF;
        p->g = 0xFF;
        p->b = 0xFF;
        footprintLink(p);
        gPlayer.footprint = p;
        gPlayer.footprintPos = p->pos;
        gPlayer.footprintFrames = n;
        quakeStartAt(&gPlayerActor.pos, 0xA, n * 100, n * 25, 1, 0xE);
    }
}

/* The ground marker's blast, each frame while gPlayer.footprintFrames counts down:
 * centred on the marker's kept position (carried along with the platform it
 * was made on, unk558->unk0C), with radii unk38 and unk3C times D_801EF478.
 * A ball lying within 10 of the centre's height and inside the inner radius
 * is thrown up, and every live enemy of kind 1 in the same slab (or, if it
 * is above the centre and not flagged 0x100, within 25 by its own unk30) and
 * inside the radius is handed to nmeHit.
 * What the ROM decided:
 *  - the enemy test is one condition, (A && B && C) || D, with one call
 *    behind it: three branches reach the `jal vecXZDist` at 0x801771C0,
 *    each with its own `addu $a0,$s2`.  Written as two ifs with the call in
 *    each it is not merged (239 words);
 *  - `y > centre.y`, not `centre.y < y`: the enemy's y is loaded first
 *    (0x80177110); the other way round the two loads swap (228/232);
 *  - both ABS are the macro on the whole expression.  fold distributes the
 *    comparison over it, which is the two `c.le.s` of D and of the ball's
 *    test; C's two arms end the same way and cross-jumping makes one of
 *    them again (`bc1fl` to the next instruction with the `neg.s` in its
 *    slot, 0x80177144).  A local for the ball's difference is the same
 *    bytes.
 *  - `* 10.0f / 10.0f`: the ROM multiplies and divides by one loaded 10.0
 *    (0x80177074..0x8017707C). */
static void playerFootprintUpdate(void) {
    Vec3f centre;
    f32 r2;
    f32 r1;
    s32 i;

    if (gPlayer.footprintFrames > 0 && gPlayer.footprint != NULL) {
        if (gPlayer.footprint->plat != NULL) {
            centre.x = gPlayer.footprintPos.x + gPlayer.footprint->plat->act.pos.x;
            centre.y = gPlayer.footprintPos.y + gPlayer.footprint->plat->act.pos.y;
            centre.z = gPlayer.footprintPos.z + gPlayer.footprint->plat->act.pos.z;
        } else {
            centre = gPlayer.footprintPos;
        }
        r2 = gPlayer.footprint->sizeTo * D_801EF478;
        r1 = gPlayer.footprint->size * D_801EF478;
        gPlayer.footprintFrames--;
        if (gBall.col->unk188 != 0 && gBall.col->planes[0] != NULL && gBall.col->unk054[0] != 0) {
            if (ABS(gBall.pos.y - centre.y - gBall.shadow->groundDist) <= 10.0f) {
                if (vecXZDist(&gBall.pos, &centre) <= r1) {
                    gBall.vel.y = ((r2 - r1) / 8.0f + 1.0f) * 10.0f / 10.0f;
                }
            }
        }
        for (i = 0; i < gNmeCount; i++) {
            if (!(gNmes[i].ai.flags & 0x20) && gNmes[i].actor.unk22 == 1) {
                if ((!(gNmes[i].actor.flags & 0x100) && gNmes[i].actor.pos.y > centre.y &&
                     ABS(gNmes[i].actor.pos.y - centre.y - gNmes[i].actor.radius) <= 25.0f) ||
                    ABS(gNmes[i].actor.pos.y - centre.y - gNmes[i].actor.shadow->groundDist) <= 10.0f) {
                    if (vecXZDist(&gNmes[i].actor.pos, &centre) <= r1) {
                        nmeHit(&gNmes[i]);
                    }
                }
            }
        }
    }
}

/* Whether the player may take the ball: nobody holds it, it is in contact
 * with something and so is the player, none of the player's (up to four)
 * contact planes lies between the two, and they are within 40 units
 * (vec3DistSq is the squared distance). */
/* The positions go to PLANE_SIDE as addresses: the ROM hoists &unk34 of each
 * actor out of the loop, reads x through it and y and z as values loaded
 * ahead of the loop from their absolute addresses (0x8017729C..0x801772C4),
 * the pointer-operand row of the table in notes/playerStateUpdate/HANDOFF.md.
 * playerStateUpdate's case 34 is the same test with two pointer locals. */
static s32 playerCanTakeBall(void) {
    s32 i;
    Plane *pl;

    if (gBall.owner != NULL) {
        return 0;
    }
    if (gBallState.state == 2) {
        return 0;
    }
    if (gBall.col->unk188 == 0) {
        return 0;
    }
    if (gPlayerActor.col->unk188 != 0) {
        for (i = 0; i < 4; i++) {
            pl = gPlayerActor.col->planes[i];
            if (pl != NULL) {
                if (PLANE_SIDE(pl, &gPlayerActor.pos) * PLANE_SIDE(pl, &gBall.pos) < 0.0f) {
                    return 0;
                }
            }
        }
        if (vec3DistSq(&gPlayerActor.pos, &gBall.pos) < 1600.0f) {
            return 1;
        }
    }
    return 0;
}

/* (Re)makes the two sprites of the thought bubble, gPlayer.thought[]: [0]
 * is "thought.bmp", centred on its own size; [1] is the widget described by
 * `widget`, offset (-14, -21).  Both white, opaque, zero-sized; [0] goes to
 * the head of the sprite list and [1] behind it.
 * The second sprite is written with the loop index although the arm is
 * `i == 1`: the ROM reaches it as 0x4($s1), off the array's hoisted address,
 * three times (0x80177408..0x80177420); with a literal [1] the second and
 * third reference are absolute (109 words for 107).  The `sll`/`addu` ahead
 * of the test is loop.c replacing `i == 1` by a compare of the reduced
 * pointer, with the 1 it shares with the store to unk21. */
static void playerThoughtBubble(void *widget) {
    s32 i;

    for (i = 0; i < 2; i++) {
        if (gPlayer.thought[i] != NULL) {
            sprUnlink(gPlayer.thought[i]);
            jfree((void **)&gPlayer.thought[i]);
        }
        gPlayer.thought[i] = jalloc(0x38, 1, "Spr");
        if (i == 1) {
            sprAnimStart(gPlayer.thought[i], widget, 0);
            gPlayer.thought[i]->offsetX = -0xE;
            gPlayer.thought[i]->offsetY = -0x15;
        } else {
            texFind((void **)&gPlayer.thought[i]->pic, crcString("thought.bmp"), 1);
            gPlayer.thought[i]->offsetX = -gPlayer.thought[i]->pic->width / 2;
            gPlayer.thought[i]->offsetY = -gPlayer.thought[i]->pic->height / 2;
        }
        gPlayer.thought[i]->a = 0xFF;
        gPlayer.thought[i]->flags = 1;
        gPlayer.thought[i]->r = 0xFF;
        gPlayer.thought[i]->g = 0xFF;
        gPlayer.thought[i]->b = 0xFF;
        gPlayer.thought[i]->scaleX = 0;
        gPlayer.thought[i]->scaleY = 0;
        gPlayer.thought[i]->anim.desc.scaleStart = 0;
        gPlayer.thought[i]->anim.desc.scaleEnd = 0;
    }
    sprLink(gPlayer.thought[0], NULL);
    sprLink(gPlayer.thought[1], gPlayer.thought[0]);
}

/* The player's footsteps, by animation frame.  Left foot at frames 27, 69
 * and 85, right at 58, 76 and 90: a splash (3) in water or on a plane of
 * kind 5, 0x139 with flag 0x8000, else the step sound 0x94 / 0x95, louder
 * with D_801E7462.  footprintStep(-4) and (4) at two more sets of frames.
 * Nothing while the player is in the air, unless D_801E7462 is set.
 * randInt is called with integers only here. */
static void playerFootsteps(void) {
    if (gPlayerActor.col->unk188 != 0 || D_801E7462 != 0) {
        if (animAtFrame(&gPlayerActor, 27.0f) || animAtFrame(&gPlayerActor, 69.0f) || animAtFrame(&gPlayerActor, 85.0f)) {
            if (gPlayerActor.stats->unk09 != 0 || (gPlayerActor.col->planes[0] != NULL && gPlayerActor.col->planes[0]->surf == 5)) {
                sfxPlayAt(3, &gPlayerActor.pos, 0x32, randInt(0x14) + 0x8C);
            } else if (gPlayerActor.flags & 0x8000) {
                sfxPlayAt(0x139, &gPlayerActor.pos, 0x82, 0x80);
            } else if (D_801E7462 != 0) {
                sfxPlayAt(0x94, &gPlayerActor.pos, D_801E7462 * 3 + 0x28, randInt(0x24) + 0x6E);
            } else {
                sfxPlayAt(0x94, &gPlayerActor.pos, 0x82, randInt(0x38) + 0x64);
            }
        }
        if (animAtFrame(&gPlayerActor, 58.0f) || animAtFrame(&gPlayerActor, 76.0f) || animAtFrame(&gPlayerActor, 90.0f)) {
            if (gPlayerActor.stats->unk09 != 0 || (gPlayerActor.col->planes[0] != NULL && gPlayerActor.col->planes[0]->surf == 5)) {
                sfxPlayAt(3, &gPlayerActor.pos, 0x32, randInt(0x14) + 0x8C);
            } else if (gPlayerActor.flags & 0x8000) {
                sfxPlayAt(0x139, &gPlayerActor.pos, 0x82, 0x80);
            } else if (D_801E7462 != 0) {
                sfxPlayAt(0x95, &gPlayerActor.pos, D_801E7462 * 3 + 0x28, randInt(0x24) + 0x6E);
            } else {
                sfxPlayAt(0x95, &gPlayerActor.pos, 0x82, randInt(0x38) + 0x64);
            }
        }
        if (animAtFrame(&gPlayerActor, 77.0f) || animAtFrame(&gPlayerActor, 15.0f) || animAtFrame(&gPlayerActor, 86.0f)) {
            footprintStep(-4);
        }
        if (animAtFrame(&gPlayerActor, 69.0f) || animAtFrame(&gPlayerActor, 44.0f) || animAtFrame(&gPlayerActor, 91.0f)) {
            footprintStep(4);
        }
    }
}

/* A particle of kind 0x16 at `a`, with its sprite sized from D_801EEC10 and
 * moved to the head of the sprite list (unlinked, then inserted with no
 * predecessor named).  The sprite's address is written at both calls: cse
 * shares it and it is formed in the `beqz`'s slot.  A pointer local assigned
 * ahead of the stores is 26/34 (the constant 1 and the size swap $v0/$v1). */
static void func_80177888(Vec3f *a) {
    Pcl *p;

    p = pclSpawn(0x16, a, &D_801ED3C4, 0, 0);
    if (p != NULL) {
        p->spr.g = 0;
        p->spr.b = 0;
        p->spr.flags = 0;
        p->act.timer = 1;
        p->spr.scaleX = D_801EEC10;
        p->spr.scaleY = D_801EEC10;
        p->spr.anim.desc.scaleStart = D_801EEC10;
        p->spr.anim.desc.scaleEnd = D_801EEC10;
        sprUnlink(&p->spr);
        sprLink(&p->spr, NULL);
    }
}

/* Plays the next of four step sounds (0x109..0x10C) at the player. */
static void playerSoundCycle(void) {
    sfxPlayAt(sSoundCycle + 0x109, &gPlayerActor.pos, 0x64, 0x8A);
    sSoundCycle = (sSoundCycle + 1) % 4;
}

/* Hands to state 0 and, unless the player is in contact with something
 * (unkD8->unk188), state 2. */
void playerToIdle(void) {
    playerSetState(PLAYER_STATE_IDLE);
    if (gPlayerActor.col->unk188 == 0) {
        gPlayerActor.stats->state = PLAYER_STATE_AIR;
    }
}
