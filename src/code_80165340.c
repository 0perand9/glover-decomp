#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* Object 0x80165340-0x801779BC, rodata run 29 (pair 0x80107710).  The largest
 * of the five objects carved out of the main1d blob -- 35 functions, 0x12680
 * bytes.  -O2, measured: no `addu $fp,$sp,$zero` anywhere in the object.
 *
 * Lower seam: FILL, eight bytes of ASCII "      0 " at 0x80165338, after
 * func_80165230's jr $ra and its delay slot.  Upper seam: FILL, the one
 * non-zero word 0x00000300 at 0x801779BC.  Both are proofs; the derivation
 * and the rcsid-run partition behind them are in notes/MAIN1D_CARVE.md.
 */

/* 45 bytes per row.  The row scale is synthesized as (x*3)<<4 - (x*3), which
 * is how cc1 multiplies by 45; a 45-byte row is what makes arg0 the row. */
/* THIS OBJECT'S INITIALISED GLOBALS: its .data, vram [0x801EEBD0,
 * 0x801EF47C), DEFINED here in the ROM's order (glover.yaml;
 * notes/DATA_HIGH_EXTENTS.md has the extent's evidence, notes/STITCH_FREE.md
 * the rules). The order of these lines is the layout; the three bytes at
 * 0x801EF42D and the two at 0x801EF472 are cc1's `.align 2` ahead of a
 * float. Defined here, ahead of everything, because the transition table
 * below is read by the first function.
 *
 * The motion-blur trail objects of the player's state handler (playerStateUpdate
 * allocates the first as "Blur"). */
NodeQ *gPlayerBlur = NULL;
NodeQ *gRideBlur = NULL;
/* The identity rotation. */
Quat D_801EEBD8 = { 0.0f, 0.0f, 0.0f, 1.0f };
f32 D_801EEBE8 = -0.4f;
s32 D_801EEBEC = 0;
/* UNKNOWN. Two zero bytes nothing in the ROM references; defined as bytes
 * because D_801EEBF2's address depends on them, the type is not known. */
u8 D_801EEBF0[2] = { 0, 0 };
/* The sound and the range of a func_801A2944 test in playerStateUpdate. */
s16 D_801EEBF2 = 257;
s32 D_801EEBF4 = 275;
f32 D_801EEBF8 = 7.0f;
f32 D_801EEBFC = 7.0f;
f32 D_801EEC00 = 8.0f;
f32 D_801EEC04 = 10.0f;
/* UNKNOWN. Two words nothing references, 10.0f and 1.0f by their bytes,
 * defined as what the bytes say because D_801EEC10's address depends on
 * them (the D_801EC790 precedent in src/code_80133E60.c). */
f32 D_801EEC08 = 10.0f;
f32 D_801EEC0C = 1.0f;
u16 D_801EEC10 = 28;
u16 D_801EEC12 = 48;
/* [0] is a reach two functions compare against (here and in
 * src/code_801A8E30.c); [1..10] the squash-and-stretch steps the player's
 * frame reads by gPlayer.unk510 (1..10). This file also reads [10] by a
 * name of its own, D_801EEC3C (an offset in
 * linker_scripts/hardcoded_syms.txt). Eleven: the next variable, read by
 * four objects, follows. include/variables.h declares both. */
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
u8 gPlayerStateTable[45][45] = {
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
f32 D_801EF430 = 2.0f;
f32 D_801EF434 = 5.0f;
f32 D_801EF438 = 0.2f;
f32 D_801EF43C = 0.5f;
f32 D_801EF440 = 0.0f;
/* include/variables.h declares it. */
f32 D_801EF444 = 1.5f;
f32 D_801EF448 = 1.0f;
f32 D_801EF44C = 2.5f;
f32 D_801EF450 = 2.0f;
f32 D_801EF454 = 3.5f;
f32 D_801EF458 = 2.0f;
/* The frames of a blend (gPlayer.unk504 counts them down). */
s32 D_801EF45C = 20;
f32 D_801EF460 = 0.0f;
/* The period of the hover bob (sineWave). */
s32 D_801EF464 = 4;
s32 D_801EF468 = 1;
u8 D_801EF46C = 0xFF;
u8 D_801EF46D = 0x80;
u8 D_801EF46E = 0x00;
u8 D_801EF46F = 0xFF;
u8 D_801EF470 = 0xFF;
u8 D_801EF471 = 0xFF;
/* include/variables.h declares it. */
f32 D_801EF474 = 0.5f;
f32 D_801EF478 = 10.0f;

/* THIS OBJECT'S UNINITIALISED GLOBALS: its .bss, vram [0x8028FBA0,
 * 0x802903BC), in the order include/variables.h declares them (address
 * order; COMM_IN_ORDER keeps it). The player's state: a rotation, the shin
 * palettes and skins, a vector, the player record (Player, 0x5AC), the
 * power-up timers, the hold vectors and the bullet held, two tables of eight
 * vectors, two pointers and the player actor. Every gap is the global
 * ladder's (notes/DATA_HIGH_EXTENTS.md, which also has why the bases stay
 * where they are declared). */
Quat D_8028FBA0;
s32 *D_8028FBB0[2];
Src *gGloveTex[2];
Vec3f D_8028FBC0;
f32 D_8028FBCC;
s32 D_8028FBD0;
Player gPlayer;
s32 gPlayerStats[25];
Vec3f D_802901F0;
s32 D_802901FC;
Vec3f gPlayerEdgePoint;
Bullet *D_8029020C;
Vec3f D_80290210[8];
Vec3f D_80290270[8];
s32 *D_802902D0[2];
Actor gPlayerActor;

/* ---- playerStateUpdate: its types, the objects it touches, its prototypes ----
 * Only the members that function reads or writes are named.  Constructs that
 * are not recovered source are tagged ODDITY: and listed in its header.  The
 * objects it shares with other files are declared once, in
 * include/variables.h; the per-file views of the record types below are the
 * repository-wide struct work (notes/reconcile/UNIFY_LOG.md). */


/* A platform is `Plat` (include/structs.h, which has the whole record and the
 * evidence that an actor sits at +0x80).  What this file adds to that: here
 * func_801748D0 copies a vector into +0xD8 as one aggregate and adds to its
 * three floats, and playerStateUpdate reads the position at +0xB4, which are
 * that actor's unk58 and unk34.  The two views this file used to have (`Sub`,
 * with the float at +0x70, for ActCol.unk178, and an `Obj` of the list) were
 * one record: func_801748D0 hands &D_802904D4 and an ActCol.unk178 entry to
 * the same search function. */
/* Plat.unk54 ("Plat_Rest"): this file reads and writes only the s16 at +2
 * (it used ActAnim for the pointee, whose s16 at +2 gave the same code).
 * src/code_80179810.c and src/code_80182090.c have more of the block. */

/* The nested list walked by cases 42 and 44: an outer list at D_802993A0
 * whose nodes each carry an inner list (sentinel at +8, first element at
 * +0xC). */

/* A surface the object is in contact with: a plane (normal, then the
 * constant; case 34 evaluates n.p + d on both actors) and a kind byte.
 * vecXZCopy copies its first three floats as a Vec3f. */
typedef struct ObjPlane {
    /* 0x00 */ Vec3f unk00;     /* lwc1 0x0($v1) at 0x8016EBC8 */
    /* 0x0C */ f32  unk0C;
    /* 0x10 */ Vec3f unk10[3];  /* its corners: playerFindEdge walks them with a
                                 * 12-byte stride, 0x10($a2) / 0x18($a2) */
    /* 0x34 */ u8   unk34[0x24];
    /* 0x58 */ f32  unk58[3];   /* one per edge, -1 for an edge that is not
                                 * tested (playerFindEdge, lwc1 0x58($t0)) */
    /* 0x64 */ u8   unk64[0x10];
    /* 0x74 */ u8   unk74;
} Plane;

/* Every D_8029 03xx symbol this function touches is a member of this one
 * object, not a free-standing global -- 0x80290300 is flags, 0x8029030C is
 * unk034, 0x80290374 is unk09C, 0x802903AC is unk0D4. The ROM proves it:
 * at 0x801716F4 it holds &unk068 in $s0 and reaches the base as -0x68.
 * Offsets 0x028/0x034/0x09C/0x0D4/0x0D8 agree with the Actor already
 * recovered in src/code_8011AB30.c. */
/* Actor.unk0C8 and what hangs off it, as far as case 40 follows it.  The
 * names are src/code_801425D0.c's, which has the same +0xC step in its own
 * `ActSkel`; func_80145298, defined there, takes what +0x34 holds. */

/* The 0x1C-byte surface kinds a Plane's unk74 indexes, as
 * src/code_8015C350.c and src/code_80133E60.c declare them. */

/* The object src/code_8011AB30.c calls `Aud` and bases at 0x8028FA00.  That
 * file shows 0x8028FA00, 0x8028FAF4, 0x8028FAF8 and 0x8028FB7C to be one
 * symbol; the ROM shows the symbol starts lower, at 0x8028F9C8:
 *
 *   - func_80162FF8 holds &D_8028FAC0 in $a0 and reads 0x8028F9C8 as
 *     "lwc1 -0xF8($a0)" (0x80163588), so 0x8028F9C8 is inside it.
 *   - func_80162BE0 zeroes 0xE4 bytes at 0x8028F9CC with memZero and
 *     hands the address to func_80142700 (0x80162C1C..0x80162C34): an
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
 * The type is the shared `Camera` (include/structs.h, which has the members
 * and the same two-candidates statement about the base); this file's own
 * view of it, `Eye`, named the same members and is gone. */
extern Camera D_8028F9C8;


/* The 0x1C-byte save slot, as declared in src/code_8011C7F0.c (matched). */

extern s16      D_801E7462;
extern s32      D_801ED8D4;
extern s16      D_801F19B2;
/* The screen shake's record, as src/code_801B7B40.c defines it; this file
 * reads its first word. */
extern ActBeh   D_801EE4D0;
extern ActBeh   D_801EEB10;
extern Pad   gPads[];
extern s32      D_80284DF0;
extern f32      D_8028F714;
extern f32      D_8028F718;
extern Plat     D_802904D4;
extern Src *D_80297910;
extern Vec3f     D_8029F398[];

s32 crcString(char *name);
void func_80145298(void *o, f32 t, s16 lo, s16 hi, f32 dt);
f32 atan2Table(f32 a, f32 b);
void quatSlerp(Quat *a, Quat *b, f32 t, Quat *out);
void quatTurnTowardLong(Quat *a, Quat *b, f32 t, Quat *out);
void func_8014A040(Actor *a, Quat *out, Plane *pl);
void quatTurnToward(Quat *a, Quat *b, f32 c, Quat *d);
void quatToAxisAngle(Quat *a, Quat *b);
void vec3RotateAxisAngle(Vec3f *a, Vec3f *b, Quat *c);
MdlNode *func_80152220(MdlNode *root, s32 key);
s32 playerCanEnterState(s32 state);
void playerLoseLife(void);
void playerCatapultUpdate(void);
s32 playerFindEdge(Actor *a, Plane *pl);
void func_801748D0(void);
void playerCompanionsUpdate(void);
void playerCheckSlide(Plane *pl);
void playerGloveChangeUpdate(void);
void playerFootprintUpdate(void);
s32 playerCanTakeBall(void);
s32 playerBallInReach(void);
void func_8017541C(Actor *a);
void func_801754C0(Actor *a);
void func_80175560(void);
void playerLetGo(void);
void playerRideUpdate(void);
void playerLetGo(void);
void playerFootsteps(void);
void func_80177888(Vec3f *a);
void func_80177910(void);
void playerToIdle(void);
void func_8018D39C(s32 arg0);
void func_8018DF4C(void);
void func_80191284(Actor *o, s32 idx);
void func_801A87CC(s32 a);
s32 func_801B1580(void);
f32 func_8015B524(Vec3f *pos, Plane **pl, Plat **plat, struct ActCol *col);
void func_80157708(Actor *a);
void func_8015F910(Vec3f *arg0, Vec3f *arg1, Vec3f *arg2, Vec3f *arg3, Vec3f *arg4, Quat *arg5, u8 arg6, s32 arg7, Plat *arg8, Plat *arg9);
void func_801B10B8(Actor *a, Vec3f *dir, f32 arg2, f32 arg3);
s32 func_80176C3C(void);
void playerMakeFootprint(void);
void playerThoughtBubble(void *arg0);
/* The 0x58-byte light node of src/code_80188F90.c (`Node` there). */
void func_801890EC(LightNode *n, u8 r, u8 g, u8 b, u8 r2, u8 g2, u8 b2, f32 u, f32 v, f32 rate);
void func_80188FD8(LightNode *n);
void func_801B2B58(Actor *a, f32 b, f32 c);
void func_801B182C(void);
void func_801B33A0(Actor *a, Plane **best, s32 *bestIdx);
void func_801B7344(Vec3f *a, s32 b, f32 c);
void func_801BA644(void *a, Vec3f *b, Vec3f *c, u8 arg3, u8 arg4, u8 arg5, u8 arg6);
void func_801BA700(void *a, Vec3f *b, Vec3f *c);
void func_801BAF8C(void *a);
void func_801BB064(NodeQ *n);
f32 sqrtf(f32);
int abs(int x);
s32 sprintf(void *buf, void *fmt, ...);

/* The textbook pair, as code_8014A5C0.c / code_80150110.c already define it.
 * MIN(MAX(lo, x), hi) is the ROM's clamp shape (test x<lo, test x<hi, RE-test
 * x<lo): the outer condition is `(x<lo ? lo : x) < hi`, and the inner
 * conditional is expanded twice. */
/* Which side of plane `pl` the point at `v` is on: the plane's normal dotted
 * with it, plus the plane's constant.  `v` is an address, as the shared
 * vector macros take theirs (playerCanTakeBall's comment has the ROM's reason). */
#define PLANE_SIDE(pl, v) ((v)->x * (pl)->unk00.x + (v)->y * (pl)->unk00.y + (v)->z * (pl)->unk00.z + (pl)->unk0C)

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
 * unaligned: 0x24 bytes, the ROM's (src/code_80133E60.c has the measurement,
 * notes/STITCH_FREE.md the recipe). They have to stay ahead of everything in
 * this file that emits rodata. Until this was done the pair was a GLOBAL_ASM
 * pragma for D_80107710. That pragma
 * also carried the zero word behind the pair, which 8-aligns playerCanEnterState's
 * jump table; the table's own `.align 3` gives it now. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

u8 playerStateAllowed(s32 arg0, s32 arg1) {
    return gPlayerStateTable[arg0][arg1];
}

/* playerCanEnterState -- may the player go to state `state` now?
 *
 * WHAT IT DOES  playerUpdate walks the current state's row of gPlayerStateTable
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
 *           29 counts frames against a wall in unk4B4, 32 copies
 *           gPlayerStats[PSTAT_POTION] on, 42 clears unk564.  Case 3 asks about state
 *           0x14 by calling itself.  Case 25 moves the probe actor unk114
 *           18 units ahead, collides it (func_8015C1D4, func_80157708) with
 *           the collision scratch D_801ED68C / D_801ED6EC / D_801ED8D4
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
 *    call.  Kept in `d` with func_8015B524's result it is $f6 and the three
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
 *  - Player.unk15 is signed (lb at 0x80165D28), unk4B4 and unk532 are s16
 *    (0x80167138, 0x80165A58); the platform's unk014 is a flag word
 *    (0x200 tested at 0x801666BC and 0x8016693C).
 *  - randInt is not called.  The platform's +0x54 pointee is not
 *    read.
 */
s32 playerCanEnterState(s32 state) {
    Vec3f v;
    Vec3f pos;
    Vec3f off;
    Vec3f dir;
    Plane *pl = NULL;
    Plat *plat;
    s32 i;
    f32 d;
    f32 f;

    VSUB(&v, &gPlayerActor.unk34, &gPlayerActor.unk40);
    switch (state) {
    case PLAYER_STATE_IDLE:
        if (gPlayerActor.unkD4->unk04 == 0x29 && gPlayerActor.unk2C != NULL) {
            break;
        }
        if (gPlayerActor.unkD4->unk04 == PLAYER_STATE_POUND_LAND && func_801B1580() != 0) {
            break;
        }
        if (gPlayerActor.unkD4->unk04 == PLAYER_STATE_CAST) {
            return 1;
        }
        if (gPads[D_80202218].stickMag == 0.0f) {
            if (gControlMode != 1) {
                break;
            }
            if (gPlayerActor.unkD4->unk09 != 0 && !(gPlayerActor.unk28 & 0x200000) &&
                (gPlayerActor.unkD8->unk188 != 0 || (gPlayerActor.unk28 & 0x1000))) {
                if (VEC_LEN_XZ(&v) < 1.0f) {
                    return 1;
                }
            }
            if (gPlayerActor.unkD4->unk04 == PLAYER_STATE_PUSH || gPlayerActor.unkD4->unk04 == PLAYER_STATE_POUND_LAND) {
                return 1;
            }
            if (gPlayerActor.unkD4->unk04 == PLAYER_STATE_SLIDE &&
                (gPlayerActor.unkD8->unk188 != 0 || (gPlayerActor.unk28 & 0x1000))) {
                if (VEC_LEN_XZ(&v) < 1.5) {
                    return 1;
                }
                if (D_802AA708.unk00 != 0) {
                    return 1;
                }
            }
            if (VEC_LEN_XZ(&v) < 0.3 || D_802AA708.unk00 != 0) {
                if (gPlayerActor.unkD8->unk188 != 0 || (gPlayerActor.unk28 & 0x1000)) {
                    if (gPlayerActor.unkD4->unk04 != 9) {
                        return 1;
                    }
                    if (gPlayerActor.unkD4->unk06 != PLAYER_STATE_ON_BALL && gPlayerActor.unkD4->unk06 != PLAYER_STATE_RIDE) {
                        return 1;
                    }
                }
            }
        }
        break;
    case PLAYER_STATE_WALK:
        if (gPads[D_80202218].stickMag > 5.0f) {
            if (gControlMode != 1) {
                break;
            }
            if (!(gPlayerActor.unk28 & 0x1000) && gPlayerActor.unkD8->unk188 == 0) {
                break;
            }
            if (gPlayerActor.unkD4->unk04 == 0x29 && gPlayerActor.unk2C != NULL) {
                break;
            }
            if (gPlayerActor.unkD4->unk04 == PLAYER_STATE_SLIDE && gPlayerActor.unkD8->unk188 != 0 && gPlayerActor.unk74 < 0.25) {
                return 1;
            }
            if (gPlayerActor.unkD4->unk04 != PLAYER_STATE_PUSH) {
                return 1;
            }
            v = gPlayer.unk4A8;
            vec3Normalize(&v);
            for (i = 0; i < 4; i++) {
                if (gPlayerActor.unkD8->unk000[i] != NULL && gPlayerActor.unkD8->unk000[i]->unk00.y < 0.5 &&
                    v.x * gPlayerActor.unkD8->unk000[i]->unk00.x + v.z * gPlayerActor.unkD8->unk000[i]->unk00.z <
                        -0.7) {
                    return 0;
                }
            }
            return 1;
        }
        break;
    case PLAYER_STATE_AIR:
        if (gPlayerActor.unkD4->unk04 == PLAYER_STATE_POUND && func_801B1580() != 0) {
            return 1;
        }
        if (gPads[D_80202218].down[PAD_A] != 0) {
            if (gControlMode != 1) {
                break;
            }
            if (gPlayerActor.unkD8->unk188 == 0 && gPlayerActor.unkD4->unk04 != PLAYER_STATE_ON_BALL) {
                break;
            }
            if (gPlayerActor.unk28 & 0x8000) {
                break;
            }
            if (gPlayerActor.unkD4->unk04 != PLAYER_STATE_POUND) {
                return 1;
            }
        }
        break;
    case PLAYER_STATE_BALL:
        if (D_801EFCFC != 0) {
            break;
        }
        if (D_8029F468.unk00 != 0) {
            break;
        }
        if (gPlayerActor.unkD4->unk04 == PLAYER_STATE_POUND_LAND && playerCanEnterState(PLAYER_STATE_ON_BALL) != 0) {
            break;
        }
        if (gPlayerActor.unk28 & 0x8000) {
            break;
        }
        if (gPlayerStats[19] != 0) {
            break;
        }
        if (D_8029F978.unkD4->unk03 > 0) {
            break;
        }
        if (gPlayerActor.unkD4->unk03 > 0) {
            break;
        }
        if (gPlayer.unk504 != 0) {
            break;
        }
        if (gPlayerActor.unkD4->unk04 == 0xF) {
            return 1;
        }
        if (D_8029F978.unk2C != NULL) {
            break;
        }
        if (ABS(gPlayerActor.unk34.y - D_8029F978.unk34.y) <= gPlayerActor.unk30 + D_8029F978.unk30) {
            if (gPlayer.unk532 != 0) {
                return 1;
            }
        }
        break;
    case 11:
        if (gPads[D_80202218].down[PAD_B] == 0) {
            break;
        }
        if (gPads[D_80202218].stateFrames[PAD_B] < 5) {
            break;
        }
        if (gControlMode != 1) {
            break;
        }
        if (ABS(gPlayerActor.unk34.y - D_8029F978.unk34.y) < D_8029F978.unk30 * 5.0f) {
            return 1;
        }
        break;
    case 12:
        if (gPads[D_80202218].pressed[PAD_Z] != 0 && gControlMode == 1) {
            return 1;
        }
        break;
    case 4:
        if (gPlayerActor.unkD4->unk06 == 0x1F) {
            break;
        }
        if (gPads[D_80202218].down[PAD_B] == 0 && gControlMode == 1) {
            return 1;
        }
        break;
    case PLAYER_STATE_SKID:
        if (gPlayerActor.unk28 & 0x8000) {
            break;
        }
        if (gPlayerActor.unkD4->unk04 == PLAYER_STATE_IDLE) {
            if (gPads[D_80202218].stickMag < 5.0f) {
                if (gControlMode != 1) {
                    break;
                }
                if (gPlayerActor.unkD8->unk000[0] == NULL) {
                    break;
                }
                if (gPlayerActor.unkD8->unk000[0]->unk00.y <=
                    1.0f - (1.0f - gPlayerActor.unkD0->unk14) / D_801ED74C[gPlayerActor.unkD8->unk000[0]->unk74].unk0C) {
                    if (VEC_LEN_XZ(&gPlayerActor.unk58) > 0.6) {
                        return 1;
                    }
                }
            }
            break;
        }
        if (gPads[D_80202218].stickMag < 5.0f && gControlMode == 1 &&
            ((gPlayer.gaitPrev == 2 && gPlayer.stateFrames > 10) ||
             (gPlayerActor.unkD8->unk000[0] != NULL &&
              D_801ED74C[gPlayerActor.unkD8->unk000[0]->unk74].unk00 > 1.0f && VEC_LEN_XZ(&gPlayerActor.unk58) > 1.5))) {
            if (gPlayerActor.unkD8->unk188 != 0) {
                return 1;
            }
            break;
        }
        if (gPlayerActor.unkD8->unk188 != 0) {
            if (gControlMode != 1) {
                break;
            }
            if (gPlayerActor.unkD4->unk04 != PLAYER_STATE_WALK) {
                break;
            }
            if (gPlayer.stateFrames < 3) {
                break;
            }
            if (angleDist(gPads[D_80202218].stickAngle3, gPads[D_80202218].stickAngle) > 2.5) {
                if (VEC_LEN_XZ(&gPlayerActor.unk58) > 3.0) {
                    return 1;
                }
            }
        }
        break;
    case PLAYER_STATE_CRAWL:
        if (gPads[D_80202218].stickMag != 0.0f) {
            if (gControlMode != 1) {
                break;
            }
            if (gPlayer.stateFrames >= 5) {
                return 1;
            }
        }
        break;
    case PLAYER_STATE_CROUCH:
        if (gPlayerActor.unkD8->unk188 != 0 && gPads[D_80202218].down[PAD_Z] != 0 && gControlMode == 1 &&
            !(gPlayerActor.unk28 & 0x8000) && gPads[D_80202218].stateFrames[PAD_Z] == 4 && gPlayerActor.unkD4->unk04 != PLAYER_STATE_CRAWL) {
            return 1;
        }
        if (gPlayerActor.unkD4->unk04 == PLAYER_STATE_CRAWL && gPads[D_80202218].stickMag == 0.0f && gControlMode == 1) {
            return 1;
        }
        break;
    case PLAYER_STATE_CROUCH_END:
        if (gPads[D_80202218].down[PAD_Z] == 0 && gControlMode == 1 && gPlayer.inputLock == 0) {
            return 1;
        }
        if (gPlayerActor.unkD8->unk188 == 0 && gPlayerActor.unkD4->unk04 == PLAYER_STATE_CROUCH) {
            return 1;
        }
        break;
    case 5:
        if (gPads[D_80202218].down[PAD_A] != 0) {
            if (gControlMode != 1) {
                break;
            }
            if (gPads[D_80202218].stateFrames[PAD_A] >= 3) {
                return 1;
            }
        }
        break;
    case 6:
        if (gPads[D_80202218].down[PAD_A] == 0 && gControlMode == 1) {
            return 1;
        }
        break;
    case 9:
        if (gPads[D_80202218].pressed[PAD_Z] != 0) {
            if (gControlMode != 1) {
                break;
            }
            if ((gPlayerStats[13] != 0 || gPlayerStats[14] != 0) && gPlayerStats[9] == 0) {
                gPlayerActor.unk34.y = D_8029F978.unk34.y;
            }
            func_80178134(0xA8, &gPlayerActor.unk34, 0x64, 0x80);
            return 1;
        }
        break;
    case 13:
        if (gPlayer.fallFrames >= 3) {
            return 1;
        }
        break;
    case 14:
        if ((gControlMode == 2 && gPads[D_80202218].down[PAD_A] == 0 && gPads[D_80202218].sincePressed[PAD_A] < 6) ||
            (gPads[D_80202218].down[PAD_B] == 0 && gControlMode != 0 && gPads[D_80202218].sincePressed[PAD_B] < 6)) {
            gPlayer.unk08 = 1;
            return 1;
        }
        break;
    case 15:
        if (gPlayerActor.unkD4->unk04 == 0xE && gPlayer.stateFrames < 2) {
            break;
        }
        f = gPlayerActor.unk34.y - D_8029F978.unk34.y;
        if (f < D_8029F978.unkD8->unk058[0].unk18 - 9.0 + 5.0 &&
            D_8029F978.unkCC->unk00 < D_8029F978.unkD8->unk058[0].unk18 - 9.0 + 20.0 && D_8029F978.unk58.y < 0.0f) {
            return 1;
        }
        if (f < D_8029F978.unkD8->unk058[0].unk18 - 9.0 + 5.0 && D_8029F978.unkD4->unk09 != 0 &&
            D_8029F978.unk58.y < 0.0f) {
            return 1;
        }
        if (D_8029F978.unkCC->unk00 < D_801EF434 && D_8029F978.unk58.y > 0.0f && D_8029F978.unk58.y < D_801EF430) {
            return 1;
        }
        break;
    case 16:
        if (gPads[D_80202218].down[PAD_A] != 0) {
            if (gControlMode != 1) {
                break;
            }
            if (gPlayerActor.unk34.y - D_8029F978.unk34.y < D_8029F978.unk30 * 1.5) {
                return 1;
            }
        }
        break;
    case PLAYER_STATE_LAND:
        if (gPlayerActor.unkD8->unk188 == 1 || (gPlayerActor.unk28 & 0x1000)) {
            if (gPlayer.stateFrames < 2) {
                break;
            }
            if (gPlayer.catapult == NULL) {
                return 1;
            }
        }
        break;
    case PLAYER_STATE_POUND:
        if (gPads[D_80202218].pressed[PAD_Z] != 0) {
            if (gControlMode != 1) {
                break;
            }
            if (gPlayerActor.unk58.y > -9.0f) {
                return 1;
            }
        }
        break;
    case PLAYER_STATE_POUND_LAND:
        if (gPlayerActor.unkD8->unk188 == 1 || (gPlayerActor.unk28 & 0x1000)) {
            return 1;
        }
        if (func_801B1580() != 0) {
            return 1;
        }
        break;
    case PLAYER_STATE_ON_BALL:
        if (func_801B1580() != 0) {
            return 1;
        }
        break;
    case 22:
        if (gPlayerActor.unkD8->unk188 == 0) {
            break;
        }
        if (gPads[D_80202218].down[PAD_Z] != 0) {
            break;
        }
        if (gControlMode != 1) {
            break;
        }
        if (gPads[D_80202218].sincePressed[PAD_Z] > 0 && gPads[D_80202218].sincePressed[PAD_Z] < 6) {
            if (!(gPlayerActor.unk28 & 0x8000)) {
                return 1;
            }
        }
        break;
    case PLAYER_STATE_EDGE_HANG:
        if (gPlayerActor.unkD8->unk188 == 0) {
            break;
        }
        if (gPlayerActor.unkD8->unk178[0] != NULL && (gPlayerActor.unkD8->unk178[0]->unk14 & 0x200)) {
            break;
        }
        if (gPlayerActor.unk28 & 0x8000) {
            break;
        }
        if (gPlayerActor.unk74 > 0.0f) {
            if ((gPlayerActor.unk74 < 3.0 && gPads[D_80202218].stickMag < 50.0f) || gPlayerActor.unkD4->unk04 == PLAYER_STATE_SKID) {
                if (gControlMode != 1) {
                    break;
                }
                d = func_8015B524(&gPlayer.unk030.unk34, &pl, &plat, NULL);
                if (gPlayerActor.unkCC->unk04 == NULL) {
                    break;
                }
                if (gPlayerActor.unkCC->unk04->unk00.y > 0.92) {
                    if (d - gPlayerActor.unkCC->unk00 > 30.0f || d < 0.0f) {
                        if (playerFindEdge(&gPlayer.unk030, gPlayerActor.unkCC->unk04) != 0) {
                            gPlayerActor.unk84.y = gPlayerActor.unk78.y = angleWrap(gPlayerActor.unk78.y + 3.141592654);
                            gPlayer.unk4BC = gPlayerActor.unkD8->unk178[0];
                            gPlayer.unk4D4[0] = gPlayerActor.unkCC->unk04;
                            return 1;
                        }
                    }
                }
            }
        }
        break;
    case PLAYER_STATE_LEDGE_GRAB:
        if (gPlayerActor.unkD8->unk188 != 0 && !(gPlayerActor.unkD8->unk18A & 2)) {
            break;
        }
        if (gPlayerActor.unk28 & 0x8000) {
            break;
        }
        if (gPlayerActor.unkCC->unk00 > 45.0f || gPlayerActor.unkCC->unk00 < 0.0f) {
            d = func_8015B524(&gPlayer.probe.unk34, &pl, &plat, NULL);
            if (pl != NULL && !(plat != NULL && (plat->unk14 & 0x200)) && pl->unk00.y > 0.92 &&
                (d < 12.0 && d > 0.0f)) {
                f = gPlayerActor.unk78.y;
                gPlayer.unk4A4 = d;
                if (playerFindEdge(&gPlayer.probe, pl) == 0) {
                    break;
                }
                off.x = 0.0f;
                off.z = 18.0f;
                off.y = D_801EEB68;
                vec3RotateY(&off, &off, f);
                VADD(&gPlayer.probe.unk34, &gPlayerActor.unk34, &off);
                pos = gPlayer.probe.unk34;
                gPlayer.probe.unk40 = gPlayerActor.unk34;
                func_8015C1D4(&gPlayer.probe);
                D_8028FBD0 = D_801ED8D4;
                for (i = 0; i < 8; i++) {
                    D_80290270[i] = D_801ED68C[i];
                    D_80290210[i] = D_801ED6EC[i];
                }
                func_80157708(&gPlayer.probe);
                D_801ED684 = 0;
                for (i = 0; i < 8; i++) {
                    D_801ED68C[i] = D_80290270[i];
                    D_801ED6EC[i] = D_80290210[i];
                }
                gPlayer.probe.unk34 = pos;
                D_801ED8D4 = D_8028FBD0;
                /* UNINITIALISED READ, the ROM's own: `dir` is written only when
                 * the probe's first plane is there.  With unk000[0] NULL and a
                 * later one set, `bnez $s1` at 0x80166BE8 skips the stores at
                 * 0x80166BFC..0x80166C04, 0x80166C24 and 0x80166C34, and
                 * vecXZAdd is handed &dir (0x80166C50) and reads it.
                 * Computed ahead of the loop instead the function is 2206
                 * words for 2214; inside the plane test but not under
                 * `i == 0` it is 2216. */
                for (i = 0; i < 4; i++) {
                    if (gPlayer.probe.unkD8->unk000[i] != NULL) {
                        if (i == 0) {
                            dir = off;
                            vecXZNormalize(&dir);
                            dir.x = dir.x * gPlayer.probe.unkD8->unk058[0].unk18;
                            dir.z = dir.z * gPlayer.probe.unkD8->unk058[0].unk18;
                        }
                        pl = gPlayer.probe.unkD8->unk000[i];
                        vecXZAdd(&off, &gPlayer.probe.unk34, &dir);
                        off.y = gPlayer.probe.unk34.y;
                        if (PLANE_SIDE(pl, &off) * PLANE_SIDE(pl, &gPlayerActor.unk34) < 0.0f) {
                            gPlayerActor.unk78.y = gPlayerActor.unk84.y = f;
                            return 0;
                        }
                    }
                }
                gPlayer.unk4D0 = plat;
                return 1;
            }
            gPlayer.unk4A4 = -1.0f;
        }
        break;
    case PLAYER_STATE_LEDGE_CLIMB:
        if (gPads[D_80202218].pressed[PAD_A] != 0 && gControlMode == 1) {
            return 1;
        }
        if (gPads[D_80202218].stickMag != 0.0f) {
            if (gControlMode != 1) {
                break;
            }
            if (angleDist(gPlayerActor.unk78.y,
                              angleWrap(-gPads[D_80202218].stickAngle + 3.141592654 + D_8028F8E0.unk78.y)) >
                1.570796327) {
                return 1;
            }
        }
        break;
    case PLAYER_STATE_EDGE_CLIMB:
        if (gPads[D_80202218].pressed[PAD_A] != 0 && gControlMode == 1) {
            return 1;
        }
        if (gPads[D_80202218].stickMag != 0.0f) {
            if (gControlMode != 1) {
                break;
            }
            if (gPlayerActor.unkD4->unk04 != PLAYER_STATE_EDGE_HANG) {
                break;
            }
            if (angleDist(gPlayerActor.unk78.y,
                              angleWrap(-gPads[D_80202218].stickAngle + D_8028F8E0.unk78.y)) > 1.570796327) {
                return 1;
            }
        }
        break;
    case PLAYER_STATE_LEDGE_DROP:
        if (gPads[D_80202218].pressed[PAD_Z] != 0) {
            return 1;
        }
        if (gPads[D_80202218].stickMag != 0.0f) {
            if (gControlMode != 1) {
                break;
            }
            if (gPlayerActor.unkD4->unk04 == PLAYER_STATE_EDGE_HANG) {
                if (angleDist(gPlayerActor.unk78.y,
                                  angleWrap(-gPads[D_80202218].stickAngle + D_8028F8E0.unk78.y)) < 1.570796327) {
                    return 1;
                }
            } else {
                if (angleDist(gPlayerActor.unk78.y,
                                  angleWrap(-gPads[D_80202218].stickAngle + 3.141592654 +
                                                D_8028F8E0.unk78.y)) < 1.570796327) {
                    return 1;
                }
            }
        }
        break;
    case PLAYER_STATE_PUSH:
        if (gPads[D_80202218].stickMag != 0.0f) {
            if (gControlMode != 1) {
                break;
            }
            if (gPlayerActor.unkD8->unk188 == 0) {
                break;
            }
            if (gPlayerActor.unk28 & 0x8000) {
                break;
            }
            v = gPlayer.unk4A8;
            vec3Normalize(&v);
            for (i = 0; i < 4; i++) {
                if (gPlayerActor.unkD8->unk000[i] != NULL && gPlayerActor.unkD8->unk000[i]->unk00.y < 0.5 &&
                    v.x * gPlayerActor.unkD8->unk000[i]->unk00.x + v.z * gPlayerActor.unkD8->unk000[i]->unk00.z <
                        -0.7) {
                    if (gPlayer.unk4B4++ < 3) {
                        break;
                    }
                    gPlayerActor.unk84.x = atan2Table(gPlayerActor.unkD8->unk000[i]->unk00.y,
                                                       VEC_LEN_XZ(&gPlayerActor.unkD8->unk000[i]->unk00));
                    return 1;
                }
            }
            if (i >= 4) {
                gPlayer.unk4B4 = 0;
            }
        }
        break;
    case 30:
        if (gPads[D_80202218].down[PAD_A] != 0) {
            break;
        }
        if (gControlMode != 1) {
            break;
        }
        if (gPads[D_80202218].sincePressed[PAD_A] < 4) {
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
        if (gPads[D_80202218].down[PAD_R] != 0) {
            if (gControlMode != 1) {
                break;
            }
            if (gPlayerStats[PSTAT_POTION] == 0xF && !(D_80297BEC & 1) && D_801E7464 == 0) {
                break;
            }
            gPlayerStats[24] = gPlayerStats[PSTAT_CAST] = gPlayerStats[PSTAT_POTION];
            return 1;
        }
        break;
    case PLAYER_STATE_TAKE_BALL:
        if (gPads[D_80202218].pressed[PAD_B] != 0 ||
            (gPads[D_80202218].down[PAD_B] != 0 && gPlayerActor.unkD4->unk04 == PLAYER_STATE_LOCATE && gPlayer.unk564 == 0)) {
            if (gControlMode != 1) {
                break;
            }
            if (gPlayerActor.unk28 & 0x8000) {
                break;
            }
            if (playerCanTakeBall() != 0) {
                return 1;
            }
        }
        break;
    case 37:
        if (gPlayerActor.unkD8->unk188 != 0 ||
            (gPlayerActor.unkD8->unk000[0] != NULL && gPlayerActor.unkD8->unk000[0]->unk00.y > 0.0f)) {
            if (gPlayerActor.unkD4->unk04 != 0x27) {
                return 1;
            }
            if (gPlayer.unk22 >= 2) {
                return 1;
            }
        }
        break;
    case 38:
        if (gPads[D_80202218].down[PAD_A] != 0) {
            if (gControlMode != 1) {
                break;
            }
            if (gPlayerActor.unkD8->unk188 == 0) {
                break;
            }
            if (angleDist(gPlayerActor.unk78.y, gPlayerActor.unk84.y) < 0.1) {
                return 1;
            }
        }
        break;
    case 39:
        if (gControlMode != 1) {
            break;
        }
        if (gPads[D_80202218].down[PAD_B] == 0) {
            break;
        }
        if (gPlayerActor.unkD8->unk188 == 0) {
            break;
        }
        if (angleDist(gPlayerActor.unk78.y, gPlayerActor.unk84.y) < 0.1) {
            return 1;
        }
        break;
    case PLAYER_STATE_LOCATE:
        if (D_801EFCFC != 2 || gGameState[0].level == 0x2A || gGameState[0].level == 8 ||
            (gGameState[0].level >= 0 && gGameState[0].level <= 6)) {
            if (gPads[D_80202218].down[PAD_B] == 0) {
                break;
            }
            if (playerCanTakeBall() != 0) {
                break;
            }
            if (gPlayerActor.unk58.y > -9.0f) {
                gPlayer.unk564 = 0;
                return 1;
            }
        }
        break;
    case 44:
        if (gPads[D_80202218].down[PAD_Z] != 0) {
            return 1;
        }
        break;
    }
    return 0;
}

/* playerSetState -- puts the player into state `state`.
 *
 * WHAT IT DOES  playerCanEnterState says whether the player may go to a state;
 *           this enters it.  Ahead of the switch: func_8018D39C(6) on
 *           leaving state 0x21; the camera put back on the player if it
 *           was following D_8028FBC0; a return if unk00 is set and the game
 *           state's unk12 is; then the old state is kept in unkD4->unk06,
 *           the time in state (unk12) is zeroed after being read into
 *           `prev`, the ball's unkD0->unk0C is 13 and the probe actor's
 *           flag 0x10 is cleared.  Each case starts the state's clips
 *           (func_80133998), sets unk00, scales the second size of the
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
 *  - `i` is in the frame (0x3C) for every loop: func_801B33A0 takes its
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
 *  - the inner switch's case 15 compares `D_80299398 > gPlayerStats[1]`: that
 *    order of the two loads (0x801695DC).
 *  - case 14's divisor is MIN(MAX(x, 10.0f), 15.0) and case 20's is
 *    MAX(10.0f, x) * 1.5: the compares at 0x801688B8, 0x801688D8 and
 *    0x80168E94, the 1.5 folded into the constant arm (15.0).
 *  - the saved size of case 9, case 20's push and case 32's rate are three
 *    locals here and all in $f20; one local for the three is the same
 *    bytes.
 *  - the record at D_8029020C has a sprite (`Spr`) at +0xEC: its address
 *    goes to func_8014ACB4 / func_8014AC1C and the four sizes are at +0x18,
 *    +0x1A, +0x2C, +0x2E of it (0x80169F94..0x80169FBC).  What
 *    playerStateUpdate wrote as unk0F8 is its position, unk0EC.unk0C.
 *  - D_801EFD64 is an array of four 0x10-byte sprite sources (case 42
 *    passes [1], [2], [3] and [0]); src/code_80182090.c indexes it too.
 *  - D_801ED3E0 is the axis-and-angle `Quat` of src/code_8015C350.c;
 *    func_801B10B8 is handed its axis as a direction, hence the cast.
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

    if (gPlayerActor.unkD4->unk04 == 0x21) {
        func_8018D39C(6);
    }
    if (D_8028F9C8.unk100 == &D_8028FBC0) {
        D_8028F9C8.unk100 = &gPlayerActor.unk34;
        D_8028F9C8.unk108 = &gPlayerActor.unk58;
    }
    if (gPlayer.stateLock != 0 && gGameState[0].unk12 != 0) {
        return;
    }
    if (state == 0x1C && func_8015C4C8() != 0) {
        func_801B13CC();
    }
    gPlayerActor.unkD4->unk06 = gPlayerActor.unkD4->unk04;
    gPlayerActor.unkD4->unk04 = state;
    D_8029F978.unkD0->unk0C = 13.0f;
    gPlayer.stateFrames = 0;
    gPlayer.unk0C = 0;
    gPlayer.probe.unk28 &= ~0x10;
    func_8015C924(&gPlayerActor);
    if (state != 0x19 && state != 0x1A) {
        gPlayer.unk4D0 = NULL;
    }
    switch (state) {
    case PLAYER_STATE_IDLE:
        if (gPlayerActor.unkDC->unk02 == 0x3D) {
            gPlayerActor.unkDC->unk0C = 0.666f;
            func_80133998(&gPlayerActor, 0x2A, 1, 1, 0.0f);
        } else if (gPlayerActor.unkD4->unk06 == PLAYER_STATE_PUSH) {
            func_80133998(&gPlayerActor, 0x34, 0, 0, 0.0f);
            func_80133998(&gPlayerActor, 0x2A, 1, 1, 0.0f);
        } else if (gPlayerActor.unkDC->unk10[0] != 0x2A) {
            if (gPlayerActor.unkDC->unk02 == 7) {
                func_80133B9C(&gPlayerActor);
                func_80133998(&gPlayerActor, 0x2A, 1, 1, 0.0f);
            } else {
                func_80133998(&gPlayerActor, 0x2A, 1, 0, 0.0f);
            }
        }
        playerScaleSize(&gPlayerActor.unkD8->unk058[0].unk1C, 13.0f);
        break;
    case PLAYER_STATE_WALK:
        if (gPlayer.idleFrames > 400) {
            func_80133998(&gPlayerActor, 7, 0, 0, 1.0f);
            func_80133998(&gPlayerActor, 0x18, 1, 1, 0.0f);
            gPlayer.gait = 0;
        } else {
            if (gPlayerActor.unkD4->unk06 == PLAYER_STATE_PUSH) {
                func_80133998(&gPlayerActor, 0x34, 0, 0, 0.0f);
                gPlayerActor.unkDC->unk0C *= 2.0f;
                func_80133998(&gPlayerActor, 0x18, 1, 1, 0.0f);
            } else {
                func_80133998(&gPlayerActor, 0x18, 1, 0, 0.0f);
            }
            gPlayer.gait = -1;
        }
        playerScaleSize(&gPlayerActor.unkD8->unk058[0].unk1C, 13.0f);
        break;
    case PLAYER_STATE_SKID:
        gPlayerActor.unk70 = 0.85f;
        playerLockInput(8);
        gPlayer.stateLock = 8;
        func_80133998(&gPlayerActor, 0x3D, 0, 0, 0.0f);
        playerScaleSize(&gPlayerActor.unkD8->unk058[0].unk1C, 13.0f);
        gPlayerActor.unk84.y = gPlayerActor.unk78.y;
        func_80178134(0x96, &gPlayerActor.unk34, 0x32, 0x80);
        break;
    case PLAYER_STATE_AIR:
        gPlayerActor.unkD0->unk0C = 7.0f;
        if (gPlayerActor.unkD4->unk06 == PLAYER_STATE_ON_BALL) {
            gPlayer.unk04 = 5;
            if (D_8029F978.unkD4->unk09 != 0) {
                D_8029F978.unk58.y = -5.0f;
            }
            func_801B13CC();
        }
        gPlayer.airJumpUsed = 0;
        func_80133B9C(&gPlayerActor);
        func_80133998(&gPlayerActor, 0x2C, 0, 0, 0.0f);
        if (D_8029F978.unkD0->unk30 != 0.0f && gPlayerActor.unkD4->unk06 == PLAYER_STATE_POUND && gPlayerActor.unkD8->unk188 == 0) {
            func_801B10B8(&D_8029F978, &D_801ED3E0.xyz, 10.0f, D_8029F978.unkD0->unk30);
            gPlayerActor.unk58.y = gPlayerSizeScale * 15.0 / 0.05;
            func_80178134(0x13, &D_8029F978.unk34, 0x64, 0x80);
        } else {
            gPlayerActor.unk58.y = gPlayerSizeScale * 7.0 / 0.05;
        }
        playerScaleSize(&gPlayerActor.unkD8->unk058[0].unk1C, 13.0f);
        func_80178134(randInt(2) + 0xF9, &gPlayerActor.unk34, 0x6E, 0x82);
        gPlayer.stateLock = 1;
        gPlayerActor.unk70 = D_8028FBCC;
        if (gPlayer.lastState == PLAYER_STATE_ON_BALL && D_8029F978.unkD0->unk30 != 0.0f) {
            gPlayerActor.unk58.x = gPlayerActor.unk58.z = 0.0f;
            gPlayerActor.unk58.y += (f32)gPlayer.unk22 * 1.2;
            if (gPlayer.unk22 < 3) {
                gPlayer.unk22++;
            }
            func_80178134(0x13, &D_8029F978.unk34, gPlayer.unk22 * 20 + 0x32, gPlayer.unk22 * 10 + 0x64);
        }
        if (gPlayerActor.unkD8->unk178[0] != NULL && gPlayerActor.unkD8->unk178[0]->unk70 != 0.0f) {
            gPlayerActor.unk58.y += (f32)gPlayer.unk24 * 2.0;
            if (gPlayer.unk24 < 4) {
                gPlayer.unk24++;
            }
        }
        break;
    case PLAYER_STATE_BALL:
        D_801EFCF8 = 1;
        if (gPlayerActor.unkD4->unk06 != 0xC && gPlayerActor.unkD4->unk06 != 0xF) {
            /* Actor +0x64 is copied whole (three lw/sw, 0x80167D5C..0x80167D74):
             * it is a Vec3f, and structs.h has it as one since this copy. */
            D_8029F978.unk58 = D_8029F978.unk64;
            func_801B182C();
            if (gPlayerStats[18] != 0 && D_8029F468.unk1A >= 0x32) {
                VSCALE(&D_8029F978.unk58, 0.35);
            }
            gPlayerActor.unk58 = D_8029F978.unk58;
            if (gPlayerActor.unkD4->unk06 != PLAYER_STATE_TAKE_BALL) {
                func_80133998(&gPlayerActor, 0x36, 0, 0, 0.0f);
            }
            gPlayer.stateLock = 4;
            D_8029F978.unk2C = &gPlayerActor;
            /* Stored again below with nothing reading it between: the ROM has
             * both, `sb $zero` at 0x80167E74 and 0x80167EB4 (2707 words
             * without this one). */
            gPlayer.unk23 = 0;
            D_8029F468.unk16 = 0;
            gPlayerActor.unkCC->unk0D = 0;
            gPlayerActor.unkCC->unk0E = 0x14;
            D_8028F9C8.unk178 = 1;
            D_8028F9C8.unk174 = 0.0f;
        }
        gPlayer.unk23 = 0;
        gPlayerActor.unkD8->unk058[0].unk1C = D_8029F978.unkD8->unk058[0].unk1C + 0.05;
        D_8029F468.unk1A = 0;
        D_8029F978.unk28 |= 1;
        break;
    case 5:
        func_80133998(&gPlayerActor, 0x48, 0, 0, 1.0f);
        func_80133998(&gPlayerActor, 0x49, 1, 1, 0.0f);
        playerScaleSize(&gPlayerActor.unkD8->unk058[0].unk1C, 8.0f);
        break;
    case 6:
        func_80133998(&gPlayerActor, 0x47, 0, 0, 1.0f);
        D_8029F978.unk78 = gPlayerActor.unk78;
        gPlayer.stateLock = 3;
        gPlayer.unk02 = 1;
        gPlayer.unk04 = 10;
        playerScaleSize(&gPlayerActor.unkD8->unk058[0].unk1C, 13.0f);
        gPlayerActor.unkCC->unk0D = 0xFF;
        gPlayerActor.unkCC->unk0E = 0x1E;
        D_8029F978.unkD4->unk0A = 0;
        break;
    case 9:
        gPlayerActor.unk70 = 0.8f;
        func_80133998(&gPlayerActor, 0x35, 0, 0, 0.6f);
        gPlayer.stateLock = 5;
        gPlayer.probe.unk34 = gPlayerActor.unk34;
        gPlayer.probe.unk40 = gPlayerActor.unk34;
        rad = gPlayer.probe.unkD8->unk058[0].unk18;
        gPlayer.probe.unk30 = gPlayer.probe.unkD8->unk058[0].unk1C =
            gPlayer.probe.unkD8->unk058[0].unk18 = 26.0f;
        func_8015C1D4(&gPlayer.probe);
        D_8028FBD0 = D_801ED8D4;
        for (i = 0; i < 8; i++) {
            D_80290270[i] = D_801ED68C[i];
            D_80290210[i] = D_801ED6EC[i];
        }
        func_80157708(&gPlayer.probe);
        D_801ED684 = 0;
        for (i = 0; i < 8; i++) {
            D_801ED68C[i] = D_80290270[i];
            D_801ED6EC[i] = D_80290210[i];
        }
        gPlayer.probe.unk34 = gPlayerActor.unk34;
        D_801ED8D4 = D_8028FBD0;
        gPlayer.probe.unk30 = gPlayer.probe.unkD8->unk058[0].unk1C =
            gPlayer.probe.unkD8->unk058[0].unk18 = rad;
        found = 0;
        for (i = 0; i < 4; i++) {
            if (gPlayer.probe.unkD8->unk000[i] != NULL && gPlayer.probe.unkD8->unk000[i]->unk00.y < 0.7) {
                v.x = 0.0f;
                v.y = 0.0f;
                v.z = 1.0f;
                vec3RotateY(&v, &v, gPlayerActor.unk78.y);
                if (VDOT(&v, &gPlayer.probe.unkD8->unk000[i]->unk00) > 0.2) {
                    found = 1;
                    break;
                }
            }
        }
        if (found) {
            func_80160B6C(&gPlayerActor, &D_8029F978, 4.0f, D_8029F978.unkD0->unk08);
        } else {
            func_80160610(&gPlayerActor, -10.0f, gPlayerActor.unkD0->unk08);
            gPlayerActor.unk58.y += 1.0f;
        }
        func_801B13CC();
        gPlayer.unk04 = 10;
        break;
    case PLAYER_STATE_CROUCH:
        if (gPlayerActor.unkD4->unk06 != PLAYER_STATE_CRAWL) {
            func_80133998(&gPlayerActor, 0x24, 0, 0, 0.0f);
            playerScaleSize(&gPlayerActor.unkD8->unk058[0].unk1C, 4.0f);
            gPlayerActor.unkD8->unk058[0].unk18 = gPlayerActor.unkD8->unk058[0].unk1C;
            gPlayer.stateLock = 0x40C;
            playerLockInput(8);
            gPlayerActor.unkD0->unk0C = 17.0f;
        } else {
            gPlayerActor.unkDC->unk08 = 0;
        }
        break;
    case PLAYER_STATE_CRAWL:
        func_80133998(&gPlayerActor, 0x23, 1, 0, 0.0f);
        gPlayerActor.unkD0->unk18 = gPlayerActor.unk70 = D_801EF438;
        break;
    case PLAYER_STATE_CROUCH_END:
        /* The ROM tests the condition in the positive, `and` of the two
         * compares and `beqz` to the block (0x801684B8..0x801684E4).  Negated
         * and without the else, in either spelling, it is `or` of the two
         * negations and a word more (2710).  A flag local, a goto, a
         * conditional expression and `(a && b) == 0 || c` are the same bytes
         * as this. */
        if (gPlayerActor.unkD4->unk06 == PLAYER_STATE_CROUCH && prev < 4 && gPlayerActor.unkDC->unk02 != 0x23) {
        } else {
            func_80133998(&gPlayerActor, 0x25, 0, 0, 0.0f);
            func_80133998(&gPlayerActor, 0x2A, 1, 1, 0.0f);
            gPlayerActor.unk58.y += 4.0f;
            gPlayer.stateLock = 6;
            playerScaleSize(&gPlayerActor.unkD8->unk058[0].unk18, 1.0f);
            playerScaleSize(&gPlayerActor.unkD8->unk058[0].unk1C, 13.0f);
        }
        gPlayerActor.unkD0->unk0C = 7.0f;
        gPlayerActor.unkD0->unk18 = 0.8f;
        gPlayerActor.unk70 = D_8028FBCC;
        break;
    case 12:
        gPlayerActor.unk78.x = gPlayerActor.unk84.x = 0.0f;
        func_80133998(&gPlayerActor, 0x4B, 0, 0, 0.0f);
        gPlayer.stateLock = 5;
        gPlayerActor.unkD8->unk058[0].unk1C = D_8029F978.unkD8->unk058[0].unk1C + 0.05;
        break;
    case 11:
        if (gPlayerActor.unkD4->unk06 == PLAYER_STATE_BALL) {
            func_80133998(&gPlayerActor, 0x44, 0, 0, 0.7f);
        } else {
            func_80133998(&gPlayerActor, 0x44, 0, 1, 2.0f);
            gPlayerActor.unk58.x *= 0.3;
            gPlayerActor.unk58.y = 0.0f;
            gPlayerActor.unk58.z *= 0.3;
        }
        if (gPlayerActor.unkD8->unk188 == 0) {
            gPlayerActor.unk28 &= ~1;
        }
        gPlayer.unk08 = 0;
        gPlayer.stateLock = 4;
        playerScaleSize(&gPlayerActor.unkD8->unk058[0].unk1C, 19.0f);
        break;
    case 4:
        gPlayer.stateLock = 10;
        gPlayer.unk02 = 1;
        gPlayerActor.unkCC->unk0D = 0xFF;
        gPlayerActor.unkCC->unk0E = 0x1E;
        D_8029F978.unkD4->unk0A = 0;
        break;
    case 13:
        func_80133998(&gPlayerActor, 0x2C, 0, 0, 0.0f);
        playerScaleSize(&gPlayerActor.unkD8->unk058[0].unk1C, 13.0f);
        break;
    case 15:
        func_80133998(&gPlayerActor, 0x1C, 0, 0, 0.7f);
        gPlayer.stateLock = 0x404;
        gPlayerActor.unkD8->unk058[0].unk1C = D_8029F978.unkD8->unk058[0].unk1C + 0.05;
        break;
    case 14:
        D_8029F978.unk2C = &gPlayerActor;
        D_8029F468.unk16 = 0;
        gPlayer.unk23 = 0;
        gPlayerActor.unkCC->unk0D = 0;
        gPlayerActor.unkCC->unk0E = 0x1E;
        func_80133998(&gPlayerActor, 0x37, 0, 0, 0.0f);
        gPlayerActor.unkD8->unk178[0] = gPlayerActor.unkD8->unk178[1] = gPlayerActor.unkD8->unk178[2] =
            gPlayerActor.unkD8->unk178[3] = NULL;
        gPlayerActor.unkD8->unk188 = 0;
        gPlayerActor.unkD8->unk000[0] = NULL;
        func_801B33A0(&D_8029F978, &pl, &i);
        if (pl != NULL && pl->unk00.y > 0.1) {
            D_8029F978.unk58.y = gPlayerSizeScale * 84.0 / 0.05 / MIN(MAX(D_8029F978.unkD0->unk00, 10.0f), 15.0);
        }
        D_8029F978.unkD0->unk0C = func_801B1498();
        playerScaleSize(&gPlayerActor.unkD8->unk058[0].unk1C, 12.0f);
        D_8029F978.unkD4->unk0A = 0;
        break;
    case 16:
        func_80133998(&gPlayerActor, 0x47, 0, 0, 1.0f);
        D_8029F978.unk78 = gPlayerActor.unk78;
        D_8029F978.unk34 = gPlayerActor.unk34;
        gPlayer.stateLock = 9;
        gPlayer.unk02 = 1;
        gPlayer.unk08 = 0;
        gPlayer.unk04 = 10;
        playerScaleSize(&gPlayerActor.unkD8->unk058[0].unk1C, 13.0f);
        gPlayerActor.unkCC->unk0D = 0xFF;
        gPlayerActor.unkCC->unk0E = 0x1E;
        break;
    case PLAYER_STATE_LAND:
        /* Two calls, as the ROM has them (0x80168A10, 0x80168A20). */
        if (func_80176C3C() != 0 || (func_80176C3C() != 0 && gPlayerActor.unk64.y < -12.0)) {
            playerSetState(PLAYER_STATE_AIR);
            break;
        }
        gPlayer.unk24 = 0;
        gPads[D_80202218].sincePressed[PAD_Z] = 100;
        if (gPlayerActor.unkD4->unk06 == 9) {
            func_80178134(0x9A, &gPlayerActor.unk34, 0x5A, 0x80);
        }
        func_80133998(&gPlayerActor, 0x2D, 0, 0, 0.8f);
        func_80133998(&gPlayerActor, 0x2A, 1, 1, 0.0f);
        if (gPads[D_80202218].down[PAD_A] == 0) {
            if (gPads[D_80202218].stickMag == 0.0f) {
                gPlayerActor.unk58.x *= 0.7;
                gPlayerActor.unk58.z *= 0.7;
            }
            gPlayer.stateLock = 3;
        }
        if (gPlayerActor.unkD8->unk188 != 0) {
            func_801A87CC(4);
            func_801A87CC(-4);
        }
        break;
    case PLAYER_STATE_POUND:
        func_80178134(0xA8, &gPlayerActor.unk34, 0x64, 0x80);
        func_80133998(&gPlayerActor, 0x3E, 0, 0, 2.0f);
        gPlayer.stateLock = 4;
        playerScaleSize(&gPlayerActor.unkD8->unk058[0].unk1C, 16.0f);
        break;
    case PLAYER_STATE_POUND_LAND:
        if (gPlayerActor.unkD8->unk188 != 0) {
            func_801A87CC(0);
        }
        v = gPlayerActor.unk34;
        v.y -= 10.0f;
        gPlayer.stateLock = 3;
        if (gPlayer.unk55C & 1) {
            gPlayerActor.unk58.y = 0.0f;
            break;
        }
        if (gPlayerActor.unkD8->unk18A != 0) {
            func_80178134(0xA6, &gPlayerActor.unk34, 0x64, 0x80);
            func_801B7344(&v, 8, 4.0f);
            playerMakeFootprint();
            if (func_80176C3C() != 0) {
                playerSetState(PLAYER_STATE_AIR);
            }
        }
        break;
    case PLAYER_STATE_ON_BALL:
        kick = ABS(gPlayerActor.unk58.y / 25.0f);
        if (D_8029F978.unkD0->unk30 != 0.0f) {
            func_80178134(0x13, &D_8029F978.unk34,
                          (-gPlayerActor.unk64.y * 2.0f < 50.0f) ? 100 : -gPlayerActor.unk64.y * 2.0f + 50.0f, 0x80);
            func_801B10B8(&D_8029F978, &D_801ED3E0.xyz, kick, D_8029F978.unkD0->unk30);
        }
        if (gPlayerActor.unkD4->unk06 != PLAYER_STATE_POUND_LAND) {
            func_80133998(&gPlayerActor, 0x2D, 0, 0, 0.0f);
            func_80133998(&gPlayerActor, 0x2A, 1, 1, 0.0f);
        }
        D_8029F978.unk2C = &gPlayerActor;
        D_8029F468.unk16 = 0;
        gPlayer.unk23 = 0;
        gPlayer.gait = -1;
        if (gPlayerActor.unkD4->unk06 != PLAYER_STATE_AIR) {
            gPlayer.stateLock = 0xF;
        }
        gPlayerActor.unkCC->unk0D = 0;
        gPlayerActor.unkCC->unk0E = 0x1E;
        vecXZAddScaled(&D_8029F978.unk58, &D_8029F978.unk58, &gPlayerActor.unk58,
                      gPlayerActor.unkD0->unk00 / (MAX(10.0f, D_8029F978.unkD0->unk00) * 1.5));
        playerScaleSize(&gPlayerActor.unkD8->unk058[0].unk1C, 13.0f);
        gPlayerActor.unkD8->unk058[0].unk18 = gPlayerActor.unkD8->unk058[0].unk1C;
        break;
    case 22:
        func_80133998(&gPlayerActor, 0x1D, 0, 0, 0.8f);
        gPlayer.stateLock = 0x405;
        playerScaleSize(&gPlayerActor.unkD8->unk058[0].unk1C, 17.0f);
        gPlayerActor.unk58.x = gPlayerActor.unk58.y = gPlayerActor.unk58.z = 0.0f;
        break;
    case PLAYER_STATE_EDGE_HANG:
        playerScaleSize(&gPlayerActor.unkD8->unk058[0].unk1C, 2.0f);
        gPlayerActor.unkD8->unk058[0].unk18 = gPlayerActor.unkD8->unk058[0].unk1C;
        gPlayerActor.unk58 = D_801ED3C4;
        gPlayer.stateLock = 0x14;
        func_80133998(&gPlayerActor, 0x3C, 0, 0, 0.0f);
        func_80133998(&gPlayerActor, 0x12, 0, 1, 0.0f);
        gPlayerActor.unkCC->unk0D = 0;
        gPlayerActor.unkCC->unk0E = 0x1E;
        break;
    case PLAYER_STATE_LEDGE_GRAB:
        func_80178134(randInt(4) + 0x101, &gPlayerActor.unk34, 0x64, 0x80);
        playerScaleSize(&gPlayerActor.unkD8->unk058[0].unk1C, 2.0f);
        gPlayerActor.unkD8->unk058[0].unk18 = gPlayerActor.unkD8->unk058[0].unk1C;
        gPlayer.probe.unk28 |= 0x10;
        func_80133998(&gPlayerActor, 0x1F, 0, 0, 0.0f);
        func_80133998(&gPlayerActor, 0x21, 1, 1, 0.0f);
        gPlayer.probe.unk78.y = gPlayerActor.unk84.y;
        gPlayerActor.unk58 = D_801ED3C4;
        gPlayer.stateLock = 0x14;
        vecXZCombine(&gPlayerEdgePoint, &gPlayerEdgePoint, 0.8f, &gPlayerActor.unk34, 0.2f);
        break;
    case PLAYER_STATE_LEDGE_CLIMB:
        func_80178134(randInt(4) + 0x101, &gPlayerActor.unk34, 0x64, 0x80);
        func_80133998(&gPlayerActor, 0x22, 0, 0, 0.0f);
        func_80133998(&gPlayerActor, 0x2A, 1, 1, 0.0f);
        playerScaleSize(&gPlayerActor.unkD8->unk058[0].unk1C, 13.0f);
        gPlayerEdgePoint = gPlayer.probe.unk34;
        gPlayerEdgePoint.y += 16.0f;
        gPlayer.stateLock = 10;
        break;
    case PLAYER_STATE_EDGE_CLIMB:
        func_80178134(0x98, &gPlayerActor.unk34, 0x78, 0x80);
        func_80133998(&gPlayerActor, 0x13, 0, 0, 0.0f);
        gPlayerActor.unkCC->unk0D = 0xFF;
        gPlayerActor.unkCC->unk0E = 0x1E;
        playerScaleSize(&gPlayerActor.unkD8->unk058[0].unk1C, 13.0f);
        gPlayerActor.unkD8->unk058[0].unk18 = gPlayerActor.unkD8->unk058[0].unk1C;
        gPlayer.stateLock = 0x14;
        gPlayerActor.unk28 |= 1;
        playerLockInput(0x14);
        break;
    case PLAYER_STATE_LEDGE_DROP:
        gPlayerActor.unkCC->unk0D = 0xFF;
        gPlayerActor.unkCC->unk0E = 0x1E;
        gPlayer.unk4D0 = NULL;
        gPlayer.unk4BC = NULL;
        if (gPlayerActor.unkD4->unk06 == PLAYER_STATE_EDGE_HANG) {
            func_8016049C(&gPlayerActor, 4.0f, gPlayerActor.unkD0->unk08);
            func_80133998(&gPlayerActor, 0x11, 0, 0, 0.0f);
        } else {
            func_8016049C(&gPlayerActor, -4.0f, gPlayerActor.unkD0->unk08);
            func_80133998(&gPlayerActor, 0x20, 0, 0, 0.0f);
        }
        break;
    case PLAYER_STATE_HURT:
        if (D_8029F978.unk2C == &gPlayerActor) {
            func_801B13CC();
        }
        gPlayer.stateLock = 0x7D3;
        func_80133998(&gPlayerActor, 0x29, 0, 0, 0.5f);
        gPlayerActor.unkCC->unk0D = 0xFF;
        gPlayerActor.unkCC->unk0E = 0x1E;
        break;
    case PLAYER_STATE_PUSH:
        func_80178134(randInt(4) + 0x101, &gPlayerActor.unk34, 0x64, 0x80);
        func_80133998(&gPlayerActor, 0x2B, 0, 0, 0.0f);
        func_80133998(&gPlayerActor, 0x33, 1, 1, 0.0f);
        gPlayer.stateLock = 0x40C;
        break;
    case 30:
        gPlayer.stateLock = 0x416;
        D_8028F9C8.unk100 = &gPlayerActor.unk34;
        D_8028F9C8.unk108 = &gPlayerActor.unk58;
        D_8029F978.unk58 = gPlayerActor.unk58;
        D_8029F978.unkD4->unk0A = 0;
        func_80133998(&gPlayerActor, 0x2E, 0, 0, 0.8f);
        break;
    case 31:
        func_80133998(&gPlayerActor, 0x44, 0, 0, 2.0f);
        gPlayerActor.unk78.x = gPlayerActor.unk84.x = 0.5f;
        playerScaleSize(&gPlayerActor.unkD8->unk058[0].unk1C, 19.0f);
        gPlayerActor.unkD8->unk058[0].unk18 = gPlayerActor.unk30;
        D_8029F978.unk2C = &gPlayerActor;
        D_8029F468.unk16 = 0;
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
            func_80177910();
            func_80133998(&gPlayerActor, 0x19, 0, 0, 1.0f);
            count = 1;
            rate = 8.0f;
            break;
        case 0:
        case 1:
        case 2:
            func_80177910();
            func_80133998(&gPlayerActor, 0x2F, 0, 0, 0.0f);
            count = 10;
            rate = 8.0f;
            break;
        case 15:
            if (!(D_80297BEC & 1) && D_801E7464 == 0) {
                return;
            }
            if (D_80299398 > gPlayerStats[1]) {
                gPlayer.unk564 = 1;
                playerSetState(PLAYER_STATE_LOCATE);
                return;
            }
            func_80133998(&gPlayerActor, 0xD, 0, 0, 0.0f);
            gPlayerActor.unk84.y = D_8028F8E0.unk78.y;
            gPlayerActor.unkD4->unk04 = 0x29;
            gPlayer.stateLock = 0x3F5;
            playerLockInput(0x14);
            VSCALE(&gPlayerActor.unk58, 0.5);
            return;
        default:
            func_80177910();
            func_80133998(&gPlayerActor, 0x3B, 0, 0, 0.6f);
            count = 0xF;
            rate = 4.0f;
            break;
        }
        gPlayer.stateLock = gPlayerActor.unkDC->unk02 + 1000;
        l = jalloc(0x58, 1, "Light");
        func_801890EC(l, 0xFF, 0x32, 0x32, 0xFF, 0x50, 0x50, 0.0f, 0.0f, rate);
        l->unk0A = count;
        l->unk09 = 2;
        l->unk18 = 0.7f;
        func_80188FD8(l);
        l = jalloc(0x58, 1, "Light");
        func_801890EC(l, 0x32, 0xFF, 0x32, 0x50, 0xFF, 0x50, 0.0f, 0.0f, rate);
        l->unk0A = count;
        l->unk09 = 2;
        l->unk1C = 1.0f;
        func_80188FD8(l);
        break;
    case 33:
        func_80133998(&gPlayerActor, 0x44, 0, 0, 2.0f);
        gPlayerActor.unkD8->unk058[0].flags &= ~0x20;
        gPlayerActor.unkD8->unk058[0].unk00.y = -9.0f;
        gPlayerActor.unk78.x = gPlayerActor.unk84.x = 3.141592654f;
        gPlayerActor.unk34.y -= 9.0f;
        func_8015C350(&gPlayerActor.unk9C, &gPlayerActor.unk78.x);
        func_801785E0(&gPlayer.sfx[1], 0x138, 0x28, &gPlayerActor.unk34, 0x14);
        break;
    case PLAYER_STATE_TAKE_BALL:
        func_80133998(&gPlayerActor, 8, 0, 0, 2.0f);
        func_80178134(0xA7, &gPlayerActor.unk34, 0x64, 0xA0);
        D_8028FBC0 = gPlayerActor.unk34;
        gPlayerEdgePoint = gPlayerActor.unk34;
        D_8029F978.unk2C = &gPlayerActor;
        D_802901F0 = D_8029F978.unk34;
        D_8028F9C8.unk100 = &D_8028FBC0;
        D_8029F468.unk16 = 0;
        gPlayer.unk23 = 0;
        D_8028F9C8.unk108 = &D_801ED3C4;
        if (D_8029F978.unk30 > 9.0) {
            D_802901F0.y += (D_8029F978.unk30 - 9.0) * 2.0;
        }
        VSUB(&v, &D_8029F978.unk34, &gPlayerActor.unk34);
        gPlayerActor.unk84.y = angleWrap(atan2Table(v.x, v.z));
        gPads[D_80202218].ignore[PAD_B] = 1;
        gPlayer.unk4BC = gPlayerActor.unkD8->unk178[0];
        break;
    case PLAYER_STATE_SLIDE:
        if (gPlayer.deathTimer == 0 && !(gPlayerActor.unk28 & 0x2000) && gPlayer.unk530 == 0) {
            func_80133998(&gPlayerActor, 0x3D, 0, 0, 0.0f);
        }
        gPlayer.stateLock = 10;
        break;
    case PLAYER_STATE_RIDE:
        func_80133998(&gPlayerActor, 0xF, 1, 0, 0.7719f);
        gPlayer.ridden = gPlayerActor.unk2C;
        gPlayerActor.unk84.y = gPlayerActor.unk2C->unk84.y;
        D_8028F9C8.unk100 = &gPlayerActor.unk2C->unk34;
        gPlayerActor.unk28 &= ~0x100;
        break;
    case 37:
        if (D_8029F978.unk2C == &gPlayerActor) {
            func_801B13CC();
            func_80160610(&gPlayerActor, -10.0f, gPlayerActor.unkD0->unk08);
            gPlayer.unk23 = 0;
            D_8029F978.unk2C = NULL;
            gPlayerActor.unkD8->unk058[0].unk18 = gPlayerActor.unkD8->unk058[0].unk1C = gPlayerActor.unkD0->unk48;
        }
        gPlayerActor.unk70 = 0.9f;
        func_80133998(&gPlayerActor, 5, 1, 1, 0.0f);
        break;
    case 39:
        gPlayerActor.unk70 = 0.9f;
        func_80133998(&gPlayerActor, 0xF, 0, 0, 0.9f);
        gPlayer.unk22 = 0;
        break;
    case 38:
        gPlayerActor.unk70 = 0.9f;
        gPlayerActor.unkDC->unk02 = 0;
        func_80133998(&gPlayerActor, 7, 0, 0, 0.0f);
        gPlayerActor.unk58.y = D_801EEBFC;
        func_80178134(0x68, &gPlayerActor.unk34, 0x64, 0x76);
        func_8016049C(&gPlayerActor, D_801EEBF8, gPlayerActor.unkD0->unk0C);
        gPlayer.stateLock = 5;
        if (gPlayerActor.unkD8->unk178[0] != NULL) {
            vecXZAddTo(&gPlayerActor.unk58, &gPlayerActor.unkD8->unk178[0]->act.unk58);
        }
        break;
    case 40:
        func_80133998(&gPlayerActor, 9, 0, 0, 0.0f);
        break;
    case PLAYER_STATE_LOCATE:
        if (gPlayer.ridden != NULL) {
            func_801964B0();
        }
        func_80133998(&gPlayerActor, 0x30, 0, 0, 0.0f);
        func_80133998(&gPlayerActor, 0x31, 1, 1, 0.0f);
        D_8028FBA0 = gPlayerActor.unk9C;
        if (gPlayer.unk564 == 0) {
            if (D_8029F468.unk00 != 0) {
                playerThoughtBubble(&D_801EFD64[1]);
            } else {
                playerThoughtBubble(&D_801EFD64[2]);
            }
        } else {
            if (D_80297BEC & 0x2000) {
                playerThoughtBubble(&D_801EFD64[3]);
            } else {
                playerThoughtBubble(&D_801EFD64[0]);
            }
        }
        break;
    case 43:
        if (D_801E7460 != 0 || randInt(0x32) < 0x14 || D_8029F468.unk160 != 0) {
            playerScaleSize(&gPlayerActor.unkD8->unk058[0].unk1C, 19.0f);
            if (D_8029F468.unk160 != 0) {
                func_80133998(&gPlayerActor, 0x38, 0, 0, 2.5f);
                func_80133998(&gPlayerActor, 0x40, 1, 1, 2.5f);
            } else {
                func_80133998(&gPlayerActor, 0x38, 0, 0, 0.0f);
                func_80133998(&gPlayerActor, 0x40, 1, 1, 0.0f);
            }
        } else {
            playerScaleSize(&gPlayerActor.unkD8->unk058[0].unk1C, 10.0f);
            func_80133998(&gPlayerActor, 0x10, 0, 0, 0.0f);
            func_80133998(&gPlayerActor, 0xE, 1, 1, 0.0f);
        }
        gPlayer.idleFrames = 0;
        break;
    case 44:
        func_80178134(8, &gPlayerActor.unk34, 0x64, 0x3C);
        D_8029020C = func_801A9054(&gPlayerActor, 0x1D, 0);
        /* Read through before it is tested for NULL, as the ROM does: lw
         * 0x164($v0) at 0x80169F1C, the test at 0x80169F78. */
        if (D_8029020C->unk164 != 0) {
            D_801EEC04 = D_801F19B0;
        } else {
            D_801EEC04 = D_801F19B2;
        }
        D_802901FC = 0;
        gPlayerActor.unk84.y = gPlayerActor.unk78.y;
        if (D_8029020C != NULL) {
            D_8029020C->sub[0].unk21 = 0;
            D_8029020C->sub[0].unk18 = D_801EEC12;
            D_8029020C->sub[0].unk1A = D_801EEC12;
            D_8029020C->sub[0].unk24.desc.unk08 = D_801EEC12;
            D_8029020C->sub[0].unk24.desc.unk0A = D_801EEC12;
            func_8014ACB4(&D_8029020C->sub[0]);
            func_8014AC1C(&D_8029020C->sub[0], NULL);
            VSUB(&D_8029F398[0], &D_8029020C->act.unk34, &gPlayerActor.unk34);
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
 *           trail object in gPlayerBlur, the sound slot gPlayer.sfx[1], the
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
 *     `prev`, `dy`, `q48`, `i`, `sp28` and `sp38` are shared between cases.
 *   - Clamps are MIN(MAX()): three tests, the first repeated, is what the
 *     macro pair expands to.
 *   - Members and scalars compile differently: a member's address is a pseudo (cse relates sibling
 *     members to the first one seen in a block, `la` + 0($reg)), its loads
 *     do not move across varying stores, and it is reloaded after a call's
 *     argument stores; a scalar global is `(mem (symbol_ref))`, folded and
 *     cached.  Where the ROM reads `.x` through a register and `.y`/`.z`
 *     absolutely, the vector was an operand of one of the shared vector
 *     macros (VSUB, VADD, VDOT, VSCALE in include/structs.h), which take
 *     addresses: four sites, in cases 34, 35, 42 and 44.
 *   - Stack slots follow declaration order (sp28 0x28, sp38 0x38, q48 0x48,
 *     spD8 0x58).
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
 * gPlayerStats and D_8029F468 are declared once, in include/variables.h, the
 * camera object is the shared Camera everywhere, and no matched file
 * declares an address inside one of them as a global of its own except
 * D_8029F487 in src/code_801AE510.c's func_801B3BB8, a measured
 * FREE-STANDING EXCEPTION of that function, notes/reconcile/EXCEPTIONS.md.)
 *
 *    1. Two object bases are inferred at their low end, not shown.
 *       `Unk164 D_8029F468`: from +4 on it is one object by two results (see
 *       its comment); that the word at +0 is its first member, and not a
 *       one-word aggregate of its own, rests on adjacency and alignment, and
 *       its end (+0x164) is the last related address rounded up.
 *       `Camera D_8028F9C8`: 0x8028F9C8 is inside it and the record ending at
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
void playerStateUpdate(void) {
    /* One set of locals for the head, all 39 bodies and the tail.  The order
     * is load-bearing twice over: stack slots follow it (sp28, sp38, q48 at
     * 0x48, spD8 at 0x58), and so do pseudo numbers, which break ties in
     * register allocation. */
    Actor *sc;
    Vec3f sp28;
    Vec3f sp38;
    f32 fv;
    Pcl *pc;
    Plane *pl;
    s32 i;
    f32 rb;
    f32 w;
    s32 ec;
    f32 dy;
    f32 k;
    f32 kd;
    f64 dk;
    s32 prev;
    s32 chg;
    Quat q48;
    f32 m;
    f32 h;
    f64 td;
    Plane **ppl;
    f32 sq;
    f32 axb;
    f32 az;
    s32 pick;
    f32 g;
    f32 gc;
    f32 gb;
    f32 blend;
    f32 blendb;
    f32 hi;
    f32 lo;
    f64 dv;
    Quat spD8;
    Plat *ob;
    GaribGp *on;
    Garib *in;
    Spr *pp;
    Spr *pq;
    f32 v2;
    f32 v;
    f32 vf;
    f32 vq;
    s16 sva;
    s16 svb;
    s32 dd;
    Garib *q;
    Bullet *ac;
    f32 tc;
    f32 tb;
    f32 ta;
    f32 u;
    s32 j;
    /* ODDITY: 24 bytes at sp+0x68 that nothing reads or writes; without them
     * the frame is 0x108 instead of the ROM's 0x120.  Frame map (ROM):
     *   0x10..0x27  outgoing arguments 5..10
     *   0x28 sp28, 0x38 sp38, 0x48 q48, 0x58 spD8   (every access is here)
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
     *     unk504, and unk02 in cases 6/16 and 4.  Case 36's unk02 countdown
     *     makes none: an earlier test jumps into it, so the load is not
     *     reused and the fold is 3->1;
     *   - four entry tests of `for (i = 0; i < D_801F0198; i++)` (cases 44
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
        sp28.y = 0.0f;
        sp28.z = 0.0f;
        sp28.x = 8.0f;
        vec3RotateQuat(&sp38, &sp28, &gPlayerActor.unk9C);
        sp28.x = gPlayerActor.unk34.x + sp38.x;
        sp28.y = gPlayerActor.unk34.y + sp38.y;
        sp28.z = gPlayerActor.unk34.z + sp38.z;
        sp38.x = gPlayerActor.unk34.x - sp38.x;
        sp38.y = gPlayerActor.unk34.y - sp38.y;
        sp38.z = gPlayerActor.unk34.z - sp38.z;
        fv = (f32)(randInt(5) - 2);
        sp28.y = sp28.y + fv;
        sp38.y = sp38.y - fv;
        if (gPlayerBlur == NULL) {
            /* "Blur" is a string literal: cc1 emits it into .rodata ahead of
             * this function's float pool, which is the ROM's 0x80107B90
             * "Blur\0" + pad with the first pooled float at 0x80107B98. */
            gPlayerBlur = jalloc(0x578, 1, "Blur");
            func_801BAF8C(gPlayerBlur);
            func_801BA644(gPlayerBlur, &sp28, &sp38, 0xFF, 0xFF, 0x1E, 0x1E);
        } else {
            func_801BA700(gPlayerBlur, &sp28, &sp38);
        }
        if (gPlayerActor.unkDC->unk02 == 0x3A || gPlayerActor.unkDC->unk02 == 1) {
            gPlayer.sfx[1].unk04 = 0x64;
            if (gPlayer.sfx[1].handle == 0) {
                func_801785E0(&gPlayer.sfx[1], 0x81, 0x64, &gPlayerActor.unk34, 0xB4);
            } else if (D_802004E0 % 10 == 0) {
                /* Four evaluations of the jittered value, tested <0xA0, <0xC8,
                 * <0xA0 (0x8016A278..0x8016A2F0): the macro clamp, as in case
                 * 33's writes to this slot.  All four reads are 0xC($s0) off the
                 * block's unk04 anchor; $s1 = $s0+0xC is the store address,
                 * made before the right-hand side is expanded. */
                gPlayer.sfx[1].unk10 =
                    MIN(MAX(0xA0, gPlayer.sfx[1].unk10 + randInt(0xD) - 6), 0xC8);
            }
        } else {
            /* 0x8016A2F4: the ROM forms &slot into $a0, reads the handle as
             * 0($a0) and folds the unk04 accesses that follow. */
            if (gPlayer.sfx[1].handle != 0) {
                gPlayer.sfx[1].unk04 = gPlayer.sfx[1].unk04 - 0xA;
                if (gPlayer.sfx[1].unk04 <= 0) {
                    func_80178704(&gPlayer.sfx[1]);
                }
            }
        }
    } else if (gPlayerStats[10] == 1 || D_802004E0 == 1 ||
               (gPlayer.unk508 != NULL && gPlayer.unk508->unk54->unk02 != 0)) {
        if (gPlayerBlur != NULL) {
            func_801BB064(gPlayerBlur);
            jfree(&gPlayerBlur);
        }
    }
    if (D_802004E0 == 1) {
        if (gRideBlur != NULL) {
            func_801BB064(gRideBlur);
            jfree(&gRideBlur);
        }
    }
    if ((gPlayerActor.unkD4->unk04 == 0x29 && D_801E7460 == 0) ||
        ((gPlayerActor.unkD4->unk04 == 0xB ||
          (gPlayerActor.unkD4->unk04 == PLAYER_STATE_LOCATE && gPlayerActor.unkDC->unk02 != 0x32)) &&
         gPlayerActor.unkD8->unk188 == 0)) {
        gPlayerActor.unk28 = gPlayerActor.unk28 & ~1;
    } else {
        gPlayerActor.unk28 = gPlayerActor.unk28 | 1;
    }
    if (gPlayerActor.unkD4->unk04 != 5 && gPlayerActor.unkD4->unk04 != 0xB) {
        if (gGameState[0].level == 0x28) {
            gPlayerActor.unkD0->unk28 = 0.5f;
        } else if (gPlayerActor.unkD4->unk04 == 0x21) {
            gPlayerActor.unkD0->unk28 = 0.2f;
        } else {
            gPlayerActor.unkD0->unk28 = 0.6f;
        }
    }
    if (gPlayerActor.unkD4->unk04 == 0xE || gPlayerActor.unkD4->unk04 == 0x21) {
        gPlayerActor.unk28 = gPlayerActor.unk28 | 0x40;
    } else {
        gPlayerActor.unk28 = gPlayerActor.unk28 & ~0x40;
    }
    if (gPlayerActor.unkD4->unk04 == PLAYER_STATE_POUND) {
        gPlayerActor.unk28 = gPlayerActor.unk28 | 0x200;
    } else {
        gPlayerActor.unk28 = gPlayerActor.unk28 & ~0x200;
    }
    if (gPlayerActor.unkD4->unk04 != 0xE) {
        gPlayer.unk08 = 0;
    }
    if (gPlayer.unk04 > 0) {
        gPlayer.unk04 = gPlayer.unk04 - 1;
    }
    if (gPlayerActor.unkD4->unk04 == PLAYER_STATE_BALL || gPlayerActor.unkD4->unk04 == 5 ||
        gPlayerActor.unkD4->unk04 == 0xE) {
        gPlayerActor.unk28 = gPlayerActor.unk28 & ~0x18;
        gPlayerActor.unkD8->unk178[0] = D_8029F978.unkD8->unk178[0];
        gPlayerActor.unkD8->unk178[1] = D_8029F978.unkD8->unk178[1];
        gPlayerActor.unkD8->unk178[2] = D_8029F978.unkD8->unk178[2];
        gPlayerActor.unkD8->unk178[3] = D_8029F978.unkD8->unk178[3];
        gPlayerActor.unkD8->unk188 = D_8029F978.unkD8->unk188;
    } else if (gPlayer.deathTimer == 0 && gPlayerActor.unkD4->unk04 != 0x29) {
        gPlayerActor.unk28 = gPlayerActor.unk28 | 0x18;
    }
    if (gPlayerActor.unkD4->unk04 == PLAYER_STATE_BALL) {
        if ((gPlayerActor.unk28 & 0x2000) == 0) {
            D_8029F978.unk28 = D_8029F978.unk28 & ~0x1000000;
        }
        sc = &D_8029F978;
    } else {
        sc = &gPlayerActor;
    }
    if (gPlayer.unk504 != 0) {
        gPlayer.unk504 = gPlayer.unk504 - 1;
    }
    if (func_8015C4C8() == 0 && gPlayerActor.unkD4->unk04 != 0x21 &&
        gPads[D_80202218].down[PAD_B] != 0) {
        gPlayer.unk504 = gPlayer.unk504 + 1;
    }
    if (gPlayerActor.unkD8->unk188 == 1 && gPlayerActor.unkD4->unk04 != 0x27) {
        gPlayer.unk22 = 0;
        gPlayer.airJumpUsed = 0;
    }
    /* One store, no goto: hoisting the `unk23 != 0` test into both arms lets
     * the final else be the single `= 0`, which is what the ROM has (it folds
     * that store at 0x8016A844 while using the $a1 base at 0x8016A7F8/0x820). */
    if (gPlayer.unk23 != 0 && D_8029F978.unk2C == &gPlayerActor) {
        gPlayer.unk23 = gPlayer.unk23 - 1;
        if (gPlayer.unk23 == 0) {
            D_8029F978.unk2C = NULL;
        }
    } else if (gPlayer.unk23 != 0 && gPlayerActor.unk2C != 0) {
        gPlayer.unk23 = gPlayer.unk23 - 1;
        if (gPlayer.unk23 == 0) {
            gPlayerActor.unk2C = 0;
        }
    } else {
        gPlayer.unk23 = 0;
    }

    switch (gPlayerActor.unkD4->unk04) {
    case PLAYER_STATE_BALL:    /* 0x8016A874 */
        if ((D_8029F978.unkD4->unk09 != 0 && (D_8029F978.unk28 & 0x200000) != 0) &&
            D_8029F978.unkCC->unk00 > D_8029F978.unkD8->unk058[0].unk18 + 11.0) {
            func_801B13CC();
            playerSetState(PLAYER_STATE_ON_BALL);
            break;
        }
        if (gPads[D_80202218].pressed[PAD_L] != 0) {
            if (gControlMode == 1) {
                playerSetState(PLAYER_STATE_ON_BALL);
                break;
            }
        } else if (gControlMode == 1 && gPlayer.idleFrames == 400) {
            playerSetState(0x2B);
            break;
        }
        if ((D_80297BEC & 0x80) == 0 && gControlMode == 1 && D_8029F468.unk104 == 0 &&
            D_8029F468.unk15C <= 0.9 &&
            gPads[D_80202218].down[PAD_R] != 0 && D_8029F468.unk160 == 0) {
            D_8029F468.unk160 = 0x1E;
            func_80177910();
            playerSetState(0x2B);
            break;
        }
        if (gPlayerActor.unkDC->unk04 != 0 && randInt(500) < 10) {
            func_80133998(&gPlayerActor, 0x39, 0, 0, 0.0f);
        }
        D_8029F978.unkD0->unk0C = func_801B150C();
        gPlayerActor.unkD8->unk058[0].unk1C = D_8029F978.unkD8->unk058[0].unk1C + 0.05;
        if (D_8029F468.unk160 != 0 || gPlayer.stateFrames < 11 || gPlayerStats[19] != 0) { break; }
        if (gPlayer.unk508 != NULL && gPlayer.unk508->unk54->unk02 != 0) { break; }
        td = D_8029F978.unkD8->unk058[0].unk18 - 9.0;
        h = td;
        if (h > 0.0f) {
            /* MIN, not an if/else on a local: 0x8016AB34 divides into $f4 with
             * td's $f2 free, and the 0.5 is in $f2.  fold distributes the add
             * over the conditional and converts h once ahead of the test, so the
             * conversion is live across it in $f0 and the quotient takes $f4. */
            h = h + MIN(td / 2.0, 0.5);
        }
        if (D_801E7462 == 0) {
            if (vecXZDist(&gPlayerActor.unk34, &D_8029F978.unk34) > h + 13.0 &&
                gPlayerStats[10] == 0) {
                gPlayerActor.unk58 = D_8029F978.unk58;
                playerSetState(PLAYER_STATE_SKID);
                gPlayer.stateLock = 10;
                func_801B13CC();
            }
        }
        /* One expression.  With the height difference in a local and the rest
         * as here, five instructions differ; with the difference written out
         * and `9.0 - unk030` in a local, twenty-one (both measured). */
        if (gPlayerActor.unk34.y - D_8029F978.unk34.y >
            D_8029F978.unkD8->unk058[0].unk18 + 5.0 + MAX(0.0, 9.0 - D_8029F978.unk30)) {
            playerSetState(0xE);
            gPlayerActor.unk58.y = D_8029F978.unk58.y;
        }
        break;
    case PLAYER_STATE_IDLE:    /* 0x8016ACBC */
        if (gPlayer.idleFrames < 0x191 || gControlMode != 1) { break; }
        if (gPlayerActor.unkDC->unk02 == 0x2A) {
            if (randInt(0x32) < 0x19 || gPlayerStats[8] != 0) {
                func_80133998(&gPlayerActor, 6, 0, 0, 1.0f);
                func_80133998(&gPlayerActor, 0x1A, 0, 1, 0.0f);
            } else {
                func_80133998(&gPlayerActor, 0xB, 0, 0, 0.0f);
                func_80133998(&gPlayerActor, 0x46, 0, 1, 0.0f);
                func_80133998(&gPlayerActor, 0xB, 0, 1, (-0.66f));
                func_80133998(&gPlayerActor, 0x2A, 1, 1, 0.0f);
                gPlayerActor.unk84.y = angleWrap((f32)(D_8028F8E0.unk78.y + 3.141592654));
                gPlayer.idleFrames = 0;
            }
        } else {
            if (600.0 < (f64)gPlayer.idleFrames) {
                func_80133998(&gPlayerActor, 7, 0, 0, 0.0f);
                func_80133998(&gPlayerActor, 0x2A, 1, 1, 0.0f);
                gPlayer.idleFrames = 0;
            }
            if (gPlayerActor.unkDC->unk02 == 0x1A &&
                func_801A2944(328.0f, &gPlayerActor) != 0) {
                func_80178134(0xA4, &gPlayerActor.unk34, 0x5A,
                              (s16)(randInt(0x10) + 0x78));
            }
        }
        if (D_802004E0 % 0x1E != 0 || randInt(10) > 3) { break; }
        func_80133998(&gPlayerActor, 0x1A, 0, 1, 0.0f);
        func_80133998(&gPlayerActor, 0x1A, 0, 1, 0.0f);
        if (randInt(10) > 4) { break; }
        func_80133998(&gPlayerActor, 0x1A, 0, 1, 0.0f);
        break;
    case PLAYER_STATE_CRAWL:    /* 0x8016AF64 */
        if (func_801A2944((f32)D_801EEBF4, &gPlayerActor) != 0) {
            func_80178134(D_801EEBF2, &gPlayerActor.unk34, 0x50,
                          (s16)(randInt(0x38) + 0x64));
        }
        break;
    case PLAYER_STATE_WALK:
    case PLAYER_STATE_PUSH:    /* 0x8016AFB8 */
        if (gPlayerActor.unkD4->unk06 == PLAYER_STATE_SKID && gPlayer.stateFrames < 3) {
            gPlayerActor.unk78.y = gPlayerActor.unk84.y;
        }
        /* Two separate tests, not one || chain: 0x8016B008 branches to .L8016B024
         * (skipping the unk04 check) while 0x8016B01C returns, and the
         * D_8028FBEC read sits BETWEEN them at 0x8016B028. */
        if (gPlayerActor.unkDC->unk10[0] != -1) {
            if (gPlayerActor.unkD4->unk04 == PLAYER_STATE_WALK) {
                break;
            }
        }
        prev = gPlayer.gait;
        if (gPlayerActor.unkDC->unk02 == 0x50 || gPlayerActor.unkDC->unk02 == 0x34) {
            break;
        }
        sp28.x = gPlayerActor.unk34.x - gPlayerActor.unk40.x;
        sp28.y = gPlayerActor.unk34.y - gPlayerActor.unk40.y;
        sp28.z = gPlayerActor.unk34.z - gPlayerActor.unk40.z;
        if ((gPlayerActor.unk28 & 0x8000) != 0) {
            gPlayerActor.unkD0->unk0C = 2.3333333f;
            sq = sp28.x * sp28.x + sp28.y * sp28.y + sp28.z * sp28.z;
        /* 0x8016B0C4 reads 0x188($v0), i.e. ActCol.unk188 -- not unk062 -- and the
         * ROM tests the positive form (`unk188 == 0 && flags & 0x1000`) falling
         * into the x^2+z^2 arm, so the arms go this way round. */
        } else if (gPlayerActor.unkD8->unk188 == 0 &&
                   (gPlayerActor.unk28 & 0x1000) != 0) {
            gPlayerActor.unkD0->unk0C = 1.4f;
            sq = sp28.x * sp28.x + sp28.z * sp28.z;
        } else {
            gPlayerActor.unkD0->unk0C = 7.0f;
            sq = sp28.x * sp28.x + sp28.y * sp28.y + sp28.z * sp28.z;
        }
        fv = sqrtf(sq);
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
        } else if (fv < 1.6 || (gPlayerActor.unk28 & 0x8000) != 0) {
            gPlayer.gait = 0;
            gPlayer.unk26 = gPlayer.unk26 + 1;
            /* 0x8016B1F0..0x8016B230: the product is formed into $f6 and
             * 0x8016B218 does cvt.d.s on THAT before comparing; bc1tl with
             * mov.s in the annulled slot is a conditional expression. */
            fv = ((f32)(fv * 4.0f) < 2.8)
                    ? (f32)(fv * 4.0f) : 2.8f;
        /* 0x8016B248: `c.lt.d; bc1f skip` then `lbu unk09; beq 3, skip`: the
         * positive form, falling into this arm. */
        } else if (fv < 3.5 && gPlayerActor.unkD4->unk09 != 3) {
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
        if (gPlayerActor.unkD4->unk04 == PLAYER_STATE_PUSH) {
            pick = -1;
            /* the running minimum is the function-wide float too (ROM $f22) */
            fv = 2.0f;
            /* 0x8016B390 advances the cursor by 4 in the loop's delay slot and
             * 0x8016B368 loads through it -- a walking pointer, not arr[i]. */
            /* Absolute gPlayerActor.unk0D8 here (ROM 0x8016B310 lui/lw), not sc->;
             * and the assignment below re-reads the cursor (ROM 0x8016B368). */
            ppl = gPlayerActor.unkD8->unk000;
            for (i = 0; i < 4; i++, ppl++) {
                pl = *ppl;
                if (pl != NULL) {
                    /* 0x8016B330 tests 0.0f < b ONCE and branches to one of two
                     * compares (neg.s rides the annulled bc1fl slot at 0x8016B338);
                     * `pick = i` is in the bc1t delay slot at 0x8016B37C, so it
                     * lands BEFORE the negation. */
                    if ((0.0f < pl->unk00.y) ? (pl->unk00.y < fv) : (-pl->unk00.y < fv)) {
                        fv = (*ppl)->unk00.y;
                        pick = i;
                        if (!(0.0f < fv)) { fv = -fv; }
                    }
                }
            }
            /* The ROM re-indexes the plane at each use (0x8016B40C via sc->unk0D8,
             * 0x8016B45C and 0x8016B4A0 via gPlayerActor.unk0D8) instead of caching
             * it, and passes the plane's normal to vecXZCopy (matched
             * prototype: vecXZCopy(Vec3f *dst, Vec3f *src)). */
            if (pick != -1) {
                fv = gPlayer.unk4A8.x * gPlayerActor.unkD8->unk000[pick]->unk00.x
                   + gPlayer.unk4A8.z * gPlayerActor.unkD8->unk000[pick]->unk00.z;
                /* The ROM keeps the SIGNED value in $f22 and scales unk058.x/.z
                 * by it (0x8016B42C/B438 `mul.s ..,$f22`); the fabs is only the
                 * test operand (0x8016B3E0 bc1t + mov.s/neg.s into $f0). */
                if (0.01 < ((0.0f < fv) ? fv : -fv)) {
                    vecXZCopy(&gPlayerActor.unk58,
                                  &sc->unkD8->unk000[pick]->unk00);
                    gPlayerActor.unk58.x = gPlayerActor.unk58.x * fv;
                    gPlayerActor.unk58.z = gPlayerActor.unk58.z * fv;
                    gPlayerActor.unk84.y = angleWrap(atan2Table(
                        gPlayerActor.unk58.x, gPlayerActor.unk58.z));
                    axb = gPlayerActor.unkD8->unk000[pick]->unk00.x;
                    az = gPlayerActor.unkD8->unk000[pick]->unk00.z;
                    gPlayerActor.unk84.x = atan2Table(
                        gPlayerActor.unkD8->unk000[pick]->unk00.y,
                        sqrtf(axb * axb + az * az));
                }
            }
        } else {
            if (prev != gPlayer.gait && gPlayerActor.unkDC->unk10[0] == -1) {
                switch (gPlayer.gait) {
                case 0:
                    func_80133998(&gPlayerActor, 0x18, 1, 0, 0.0f);
                    break;
                case 1:
                    func_80133998(&gPlayerActor, 0xC, 1, 0, 0.0f);
                    break;
                case 2:
                    func_80133998(&gPlayerActor, 0x3A, 1, 0, 0.0f);
                    break;
                }
            }
            if (gPlayerStats[10] != 0) { fv = (f32)(fv * 1.5); }
            func_80133B90(&gPlayerActor, fv);
        }
        playerFootsteps();
        break;
    case PLAYER_STATE_HURT:    /* 0x8016B5AC */
        if (gPlayerActor.unkDC->unk04 == 0x2A) { gPlayerActor.unkD4->unk04 = PLAYER_STATE_AIR; }
        break;
    case PLAYER_STATE_CROUCH:    /* 0x8016B5CC */
        gPlayerActor.unk58.x = gPlayerActor.unk58.x * 0.8;
        gPlayerActor.unk58.y = gPlayerActor.unk58.y * 0.8;
        gPlayerActor.unk58.z = gPlayerActor.unk58.z * 0.8;
        break;
    case 9:    /* 0x8016B634 */
        gPlayerActor.unk70 = 0.8f;
        if (gPlayerActor.unkD4->unk06 == 0xE) {
            /* The five factors are the pool doubles at 0x80107D38/40/50/58/60,
             * read in that order by the five arms: 1.05, 1.4, 1.1, 1.05, 1.1. */
            gPlayerActor.unk58.x = gPlayerActor.unk58.x * 1.05;
            gPlayerActor.unk58.z = gPlayerActor.unk58.z * 1.05;
        }
        if (gPlayerActor.unkD4->unk09 >= 2 && gPlayerActor.unkD4->unk09 <= 3) {
            gPlayerActor.unk58.x = gPlayerActor.unk58.x * 1.4;
            gPlayerActor.unk58.z = gPlayerActor.unk58.z * 1.4;
        }
        if (gPlayerStats[9] != 0 || 9.0 < D_8029F978.unk30) {
            gPlayerActor.unk58.x = gPlayerActor.unk58.x * 1.1;
            gPlayerActor.unk58.z = gPlayerActor.unk58.z * 1.1;
        }
        if (gPlayerStats[9] != 0 && gPlayerStats[15] != 0) {
            gPlayerActor.unk58.x = gPlayerActor.unk58.x * 1.05;
            gPlayerActor.unk58.z = gPlayerActor.unk58.z * 1.05;
        }
        if (gPlayerStats[15] != 0) {
            gPlayerActor.unk58.x = gPlayerActor.unk58.x * 1.1;
            gPlayerActor.unk58.z = gPlayerActor.unk58.z * 1.1;
        }
        if (gPlayerActor.unkD4->unk06 == PLAYER_STATE_ON_BALL && 9.0 < D_8029F978.unk30) {
            gPlayerActor.unk58.x = gPlayerActor.unk58.x * 1.1;
            gPlayerActor.unk58.z = gPlayerActor.unk58.z * 1.1;
        }
        if ((gPlayerActor.unk28 & 0x1000) == 0) {
            if (gPlayerActor.unkD4->unk09 == 0) { break; }
        }
        if (gPlayer.stateLock != 0) { break; }
        /* .L8016B8E8 -- case 28 cross-jumps into this store */
        gPlayerActor.unkD4->unk04 = PLAYER_STATE_AIR;
        break;
    case 6:
    case 16:    /* 0x8016B8FC */
        /* The unk02 == 0 arm is the else.  Cross-jumping merges its call into
         * case 42's `unk04 == 0x33` compare at 0x801710C4 with 0x48 in the j's
         * delay slot (the ROM's 0x8016B9C0 block), and as the else it lands at
         * the end of the case (ROM `beqz -> 0x8016B9C0`). */
        if (gPlayer.unk02 != 0) {
            gPlayer.unk02 = gPlayer.unk02 - 1;
            gPlayerActor.unk58.x = gPlayerActor.unk58.y = gPlayerActor.unk58.z = 0.0f;
            D_8029F978.unk58 = gPlayerActor.unk58;
            if (gPlayer.unk02 != 0) { break; }
            func_801754C0(&D_8029F978);
            func_80178134(0xAB, &gPlayerActor.unk34, 0x64, 0x80);
            func_801B13CC();
            gPlayer.stateLock = 7;
            func_801B2B58(&D_8029F978, D_8029F978.unk58.x, D_8029F978.unk58.z);
            D_8029F468.unk1D = 1;
            if (gPlayerStats[18] != 0) { D_8029F468.unk1A = 1; }
        } else {
            if (gPlayerActor.unkDC->unk04 == 0x48) { playerToIdle(); }
        }
        break;
    case 5:    /* 0x8016B9D4 */
        if (gPads[D_80202218].down[PAD_Z] != 0 && gControlMode == 1) {
            gPads[D_80202218].ignore[PAD_A] = 1;
            playerSetState(PLAYER_STATE_BALL);
            func_80133998(&gPlayerActor, 0x48, 0, 0, (-1.0f));
            break;
        }
        func_801B1E48();
        gPlayerActor.unk58 = D_801ED3C4;
        if (gPlayer.stateFrames < 0x15) { break; }
        if (gPlayer.unk518 != NULL) { break; }
        if (gPlayer.unk51C != 0) { break; }
        func_80175560();
        if (gPlayer.unk518 == NULL) { break; }
        func_801754C0(&gPlayer.unk518->act);
        break;
    case 11:    /* 0x8016BAD0 */
        gPlayerActor.unk58.x = gPlayerActor.unk58.x * 0.5;
        gPlayerActor.unk58.y = gPlayerActor.unk58.y * 0.5;
        gPlayerActor.unk58.z = gPlayerActor.unk58.z * 0.5;
        if (gPlayerActor.unkD4->unk06 == 0x1F && gPlayer.stateFrames > 3) {
            playerSetState(PLAYER_STATE_BALL);
            func_80133998(&gPlayerActor, 0x44, 0, 0, (-1.0f));
            break;
        }
        if (gPlayerActor.unkD8->unk188 == 0 && (D_802004E0 & 1) == 0) {
            sp28.x = (f32)(randInt(0xB) - 5);
            sp28.y = (-22.0f);
            sp28.z = (f32)(randInt(0xB) - 5);
            sp28.x = sp28.x + gPlayerActor.unk34.x;
            sp28.y = sp28.y + gPlayerActor.unk34.y;
            sp28.z = sp28.z + gPlayerActor.unk34.z;
            pc = func_801B66D4(7, &sp28, &gPlayerActor.unk58, 0, 0);
            if (pc != NULL) {
                pc->act.unk28 = pc->act.unk28 | 0x41;
                pc->act.unkD0->unk18 = 0.6f;
                pc->act.unk70 = 0.6f;
            }
        }
        gPlayerActor.unk58.y = 0.0f;
        if (gPads[D_80202218].down[PAD_Z] != 0 && gControlMode == 1) {
            gPads[D_80202218].ignore[PAD_B] = 1;
            playerSetState(PLAYER_STATE_BALL);
            func_80133998(&gPlayerActor, 0x44, 0, 0, (-1.0f));
            break;
        }
        if (gPlayer.stateFrames > 0x14 && gPlayer.unk518 == NULL && gPlayer.unk51C == 0) {
            func_80175560();
            if (gPlayer.unk518 != NULL) { func_8017541C(&gPlayer.unk518->act); }
        }
        break;
    case 4:    /* 0x8016BD34 */
        if (gPlayer.unk02 == 0) { break; }
        gPlayer.unk02 = gPlayer.unk02 - 1;
        if (gPlayer.unk02 != 0) { break; }
        func_80133998(&gPlayerActor, 0x43, 0, 0, 0.5f);
        func_80133998(&gPlayerActor, 0x2A, 1, 1, 0.0f);
        gPlayer.stateLock = 0xC;
        func_8017541C(&D_8029F978);
        func_801B2B58(&D_8029F978, D_8029F978.unk58.x, D_8029F978.unk58.z);
        gPlayerActor.unk58.y = (f32)(gPlayerActor.unk58.y + D_801ED680 * 0.7 * 10.0);
        gPlayerActor.unk58.y =
            gPlayerActor.unk58.y * (gPlayerActor.unkD0->unk00 / 1.0e1f);
        func_801B13CC();
        func_80178134(0xA7, &gPlayerActor.unk34, 100, 0x80);
        if (D_8029F468.unk1F == 1) {
            func_80178134(0x104, &gPlayerActor.unk34, 100, 0x80);
        }
        /* 0x8016BE80..88: `beqz -> tail; li $v0,1; j 0x8016D894`, the store
         * case 30 makes under the same test: cross-jumping merges the two. */
        if (gPlayerStats[18] != 0) { D_8029F468.unk1A = 1; }
        break;
    case PLAYER_STATE_SKID:    /* 0x8016BE90 */
        gPlayerActor.unk70 = 0.85f;
        sp28 = gPlayerActor.unk34;
        sp28.y = sp28.y - 1.0e1f;
        if ((gPlayer.unk55C & 1) == 0 && gPlayer.stateFrames < 4) {
            func_801B7344(&sp28, 2, 0);
        }
        /* 0x8016BF0C is `bnez $v0 -> 0x8016CAA4`, case 20's `jal playerSetState`
         * with 3 in the delay slot, not the tail: this arm makes the call too. */
        if (playerCanEnterState(PLAYER_STATE_BALL) != 0) { playerSetState(PLAYER_STATE_BALL); break; }
        if (playerCanEnterState(PLAYER_STATE_AIR) != 0) { playerSetState(PLAYER_STATE_AIR); break; }
        /* 0x8016BF44 is `beq $v1,$v0 -> 0x8016D434`, case 17's jal, not the tail:
         * this arm calls playerToIdle.  With the call here jump2's cross-jumping
         * keeps case 17's copy and cases 31 and 42 lose theirs, as in the ROM. */
        if (gPlayerActor.unkDC->unk04 == 0x3E) { playerToIdle(); break; }
        if (playerCanEnterState(PLAYER_STATE_EDGE_HANG) != 0) { playerSetState(PLAYER_STATE_EDGE_HANG); }
        break;
    case 14:    /* 0x8016BF6C */
        if (D_8029F978.unkD4->unk09 != 0 && (D_8029F978.unk28 & 0x200000) != 0) {
            if (D_8029F978.unkCC->unk00 > D_8029F978.unkD8->unk058[0].unk18 + 11.0) {
                D_8029F978.unk58.x = D_8029F978.unk58.x * 0.4;
                D_8029F978.unk58.y = D_8029F978.unk58.y * 0.4;
                D_8029F978.unk58.z = D_8029F978.unk58.z * 0.4;
                playerSetState(PLAYER_STATE_ON_BALL);
            }
        }
        if (14.0 < gPlayerActor.unk34.y - D_8029F978.unk34.y) {
            gPlayerActor.unk58.y =
                (f32)(gPlayerActor.unk58.y * 0.85 + D_8029F978.unk58.y * 0.15);
        }
        fv = vec3Dist(&gPlayerActor.unk34, &D_8029F978.unk34);
        if (((gControlMode == 2 && gPlayer.unk08 != 0) ||
             /* unk01B / unk01A: ROM 0x8016C120 lbu +0x1B, 0x8016C158
              * lbu +0x1A */
             (gPlayer.unk08 != 0 && gPads[D_80202218].down[PAD_B] == 0 &&
              gControlMode != 0)) &&
            gPads[D_80202218].down[PAD_A] == 0) {
            if (fv < D_8029F978.unkD8->unk058[0].unk18 + gPlayerSizeScale * 7.0 / 0.05) {
                if (D_8029F978.unk58.y < gPlayerSizeScale / 0.05) {
                    if (gControlMode != 2) {
                        func_80178134(0xAC, &gPlayerActor.unk34, 100, 0x80);
                    }
                    if ((D_8029F978.unkD8->unk18A & 2) != 0) {
                        /* One store with a clamp for a divisor.  fold distributes
                         * the division into the conditional's arms (three div.d),
                         * evaluates the numerator once ahead of them (the div.d by
                         * $f20 in the delay slot at 0x8016C254), and the store's
                         * address pseudo, made before the right-hand side, is the
                         * `addu $v0,$s0,$zero` at 0x8016C24C: a copy of this
                         * block's unk058.y anchor that the join block stores
                         * through (0x8016C1B8..0x8016C2D8). */
                        D_8029F978.unk58.y = (f32)(gPlayerSizeScale * 84.0 / 0.05 /
                            MIN(MAX(D_8029F978.unkD0->unk00, 1.0e1f), 15.0));
                    } else {
                        /* -15.0f: pool word 0x80107E08 = 0xC1700000 */
                        D_8029F978.unk58.y = (f32)(gPlayerSizeScale * (-15.0f) / 0.05);
                    }
                    gPlayer.unk08 = 0;
                    D_8029F978.unk64.y = D_8029F978.unk58.y;
                    if (gPlayer.lastState == 0xE) {
                        if (3.0e1f < D_8029F978.unkCC->unk00) {
                            func_80133998(&gPlayerActor, 0x1B, 0, 0, 1.2f);
                        } else {
                            func_80133998(&gPlayerActor, 0x1B, 0, 0, 2.2f);
                        }
                    }
                }
            }
        }
        /* unk036 / unk037 (ROM 0x8016C380 +0x36, 0x8016C394 +0x37), not
         * unk03A / unk03B. */
        if ((gPads[D_80202218].pressed[PAD_A] != 0 ||
             gPads[D_80202218].pressed[PAD_B] != 0) && gControlMode != 0) {
            /* 0x8016C3BC stores unk08 BETWEEN `lw unk0DC` and `lw 0x4($v0)`:
             * sched keeps a pointer load behind a store only when the store is
             * to a struct member (true_dependence); past a fixed scalar it moves
             * the load up. */
            gPlayer.unk08 = 1;
            if (gPlayerActor.unkDC->unk04 != 0 && gPlayer.unk0C == 0) {
                gPlayer.unk0C = 1;
            }
        }
        break;
    case PLAYER_STATE_POUND:    /* 0x8016C3EC */
        if (gPlayer.stateFrames < 3) { gPlayerActor.unk58.y = 0.0f; }
        else                { gPlayerActor.unk58.y = (-14.0f); }
        if ((gPlayerActor.unk28 & 0x2000) == 0) {
            gPlayerActor.unk58.x = gPlayerActor.unk58.x / 2.0f;
            gPlayerActor.unk58.z = gPlayerActor.unk58.z / 2.0f;
        }
        break;
    case PLAYER_STATE_POUND_LAND:    /* 0x8016C46C */
        if (gPlayer.stateFrames == 3) {
            func_80133998(&gPlayerActor, 0x3F, 0, 0, 1.0f);
            func_80133998(&gPlayerActor, 0x2A, 1, 1, 0.0f);
            gPlayer.stateLock = 6;
        }
        if (func_801B1580() != 0) { playerScaleSize(&gPlayerActor.unkD8->unk058[0].unk1C, 11.0f); }
        else                      { playerScaleSize(&gPlayerActor.unkD8->unk058[0].unk1C, 13.0f); }
        break;
    case PLAYER_STATE_AIR:    /* 0x8016C508 */
        if (D_8029F978.unk2C == NULL && gPlayerActor.unk58.y < 0.0f) {
            rb = D_8029F978.unkD8->unk058[0].unk18;
            /* `<`, not `>`: 0x8016C578 is `c.lt.s diff,limit; bc1f out`, so the
             * arm runs when the height difference is BELOW r1 + 3 * r2; with the
             * next test it lies between r1 + r2 and r1 + 3 * r2. */
            if (gPlayerActor.unk34.y - D_8029F978.unk34.y <
                    rb + gPlayerActor.unkD8->unk058[0].unk18 * 3.0f &&
                rb + gPlayerActor.unkD8->unk058[0].unk18 < gPlayerActor.unk34.y - D_8029F978.unk34.y &&
                gPlayerActor.unkD4->unk06 != PLAYER_STATE_ON_BALL) {
                if (vecXZDist(&gPlayerActor.unk34, &D_8029F978.unk34) <
                    D_8029F978.unkD8->unk058[0].unk18 + 1.0e1f) {
                    vecXZSub(&sp28, &gPlayerActor.unk34, &D_8029F978.unk34);
                    /* 0.15: pool double at 0x80107E2C = 0x3FC3333333333333,
                     * loaded at 0x8016C600 */
                    sp28.x = (f32)(sp28.x * 0.15);
                    sp28.z = (f32)(sp28.z * 0.15);
                    vecXZSub(&gPlayerActor.unk58, &gPlayerActor.unk58, &sp28);
                }
            }
        }
        if (gPlayer.stateFrames > 1 && D_8029F978.unk2C == &gPlayerActor) { D_8029F978.unk2C = NULL; }
        if (gPlayer.stateFrames >= 1 && gPlayer.stateFrames <= 4 && gPlayerActor.unkD4->unk06 != PLAYER_STATE_POUND &&
            /* unk01A: ROM 0x8016C6C0 `lbu $v0,-0x5556($at)` is
             * gPads + 0x1A */
            gPads[D_80202218].down[PAD_A] != 0 && gControlMode == 1) {
            gPlayerActor.unk58.y =
                (f32)(gPlayerActor.unk58.y + gPlayerSizeScale * 1.2 / 0.05);
        }
        if (gPads[D_80202218].pressed[PAD_A] != 0 &&
            gPlayerActor.unkD8->unk188 == 0 && gPlayer.stateFrames > 1) {
            /* The ROM keeps gControlMode in $s1 from here (0x8016C780) to the
             * store at the end of the block (0x8016C8B0 `sw $s1`).  Reading
             * the global again at the store reloads it after the calls and
             * is two instructions longer (measured). */
            ec = gControlMode;
            if (ec == 1 && gPlayer.airJumpUsed == 0 && (-13.0f) <= gPlayerActor.unk58.y) {
                func_80178134((s16)(randInt(4) + 0xFB), &gPlayerActor.unk34,
                              100, 0x80);
                func_80133998(&gPlayerActor, 0x42, 0, 0, 1.4f);
                /* The quotient is case 42's `w` (its horizontal length), not the
                 * function-wide `fv`.  0x8016C84C divides into $f22 and 0x8016C870
                 * negates it there with no call between, so the variable crosses a
                 * call somewhere else; fv, hi, v2 and w are the four in $f22.
                 * What picks w is the sqrt temporary: the ROM has it in $f14
                 * (0x8016C824), and it takes its preferences from the variable it
                 * is divided into (global.c expand_preferences).  Only w prefers
                 * $f14, from `atan2Table(sp28.y, w)` at 0x80170FB8.  With fv or
                 * v2 the temporary is in $f2; with hi case 33 moves. */
                w = sqrtf(gPlayerActor.unk58.x * gPlayerActor.unk58.x +
                          gPlayerActor.unk58.z * gPlayerActor.unk58.z) / 4.0f;
                gPlayerActor.unk58.x = gPlayerActor.unk58.z = 0.0f;
                func_8016049C(&gPlayerActor, -w, gPlayerActor.unkD0->unk08);
                gPlayerActor.unk58.y = (f32)(gPlayerSizeScale * 8.0 / 0.05);
                gPlayer.airJumpUsed = ec;
            }
        }
        break;
    case PLAYER_STATE_ON_BALL:    /* 0x8016C8C0 */
        /* the saved gPlayer.gait is case 1's `prev`: the ROM holds both in $s0 */
        if (func_801A2944(934.1f, &gPlayerActor) != 0 ||
            func_801A2944(942.0f, &gPlayerActor) != 0 ||
            func_801A2944(9.5e2f, &gPlayerActor) != 0 ||
            func_801A2944(1079.1f, &gPlayerActor) != 0 ||
            func_801A2944(1084.0f, &gPlayerActor) != 0 ||
            func_801A2944(1088.0f, &gPlayerActor) != 0) {
            func_80178134(0x94, &gPlayerActor.unk34, 0x78,
                          (s16)(randInt(0x28) + 0x6E));
        } else {
            if (func_801A2944(937.0f, &gPlayerActor) != 0 ||
                func_801A2944(946.0f, &gPlayerActor) != 0 ||
                func_801A2944(954.0f, &gPlayerActor) != 0 ||
                func_801A2944(1082.0f, &gPlayerActor) != 0 ||
                func_801A2944(1086.0f, &gPlayerActor) != 0 ||
                func_801A2944(1.09e3f, &gPlayerActor) != 0) {
                func_80178134(0x95, &gPlayerActor.unk34, 0x78,
                              (s16)(randInt(0x28) + 0x6E));
            }
        }
        D_8029F978.unkD0->unk0C = gPlayerActor.unkD0->unk0C;
        /* 0x8016CAA4 -- case 7 cross-jumps into this call */
        if (((D_8029F978.unk28 & 0x200000) == 0 || D_8029F978.unkD4->unk09 == 0) &&
            gPads[D_80202218].pressed[PAD_L] != 0 && gControlMode == 1) {
            playerSetState(PLAYER_STATE_BALL);
            break;
        }
        if (gPads[D_80202218].down[PAD_Z] != 0 && gControlMode == 1) {
            playerLetGo();
            break;
        }
        if (gPads[D_80202218].down[PAD_A] == 0 && gControlMode == 1) {
            gPlayer.unk22 = 0;
        }
        if (gPlayer.stateLock == 0 &&
            ((D_8029F978.unk28 & 0x200000) == 0 || D_8029F978.unkD4->unk09 == 0) &&
            gPlayer.stateFrames > 1 &&
            (gPlayerActor.unk34.y - D_8029F978.unk34.y >
                 D_8029F978.unk30 + gPlayerActor.unkD8->unk058[0].unk18 + 1.0f ||
             D_801ED680 * 3.0f < D_8029F978.unk58.y)) {
            playerSetState(PLAYER_STATE_WALK);
            func_801B13CC();
            D_8029F978.unk2C = NULL;
            gPlayerActor.unk58.y = D_8029F978.unk58.y;
        }
        func_801B2B58(&D_8029F978, D_8029F978.unk58.x, D_8029F978.unk58.z);
        if (0.1 < sqrtf(D_8029F978.unk58.x * D_8029F978.unk58.x +
                               D_8029F978.unk58.z * D_8029F978.unk58.z)) {
            gPlayerActor.unk84.y = angleWrap(
                (f32)(atan2Table(D_8029F978.unk58.x, D_8029F978.unk58.z) + 3.141592654));
        }
        gPlayerActor.unkD8->unk188 = 1;
        fv = vecXZDist(&D_8029F978.unk34, &D_8029F978.unk40);
        prev = gPlayer.gait;
        if (fv < 0.1) {
            if (prev != -1) {
                func_80133998(&gPlayerActor, 2, 0, 0, 0.0f);
                func_80133998(&gPlayerActor, 0x2A, 1, 1, 0.0f);
            }
            gPlayer.gait = -1;
            break;
        }
        gPlayer.gait = 3;
        /* ODDITY: single-use flag (accepted for now by the owner's ruling of
         * 2026-11-26).  0x8016CD74 is `xori $v0,$s0,3; beqz $v0`.  mips.c
         * gen_int_relational emits the XOR only when the comparison's VALUE is
         * wanted; a branch on reg != const is `li; beq`, as at 0x8016CD24 for
         * -1.  Measured as li/beq, two words off: `if (prev != 3)`,
         * `!(prev == 3)`, `3 != prev`, `prev - 3`, `prev ^ 3`,
         * `(s8)prev != 3`, `(prev != 3) != 0`, `(prev != 3) == 1`,
         * `(prev == 3) == 0`, `!!(prev != 3)`, `(prev != 3) & 1`,
         * `prev != 3 ? 1 : 0`, `prev != gPlayer.gait`.  Byte-identical to
         * this: the flag computed before the store, and
         * `(prev == 3) != (gPlayer.gait == 3)`.  The ROM requires a value;
         * which of those three spellings it was is not decided. */
        chg = prev != 3;
        if (chg) {
            if (gPlayerActor.unkDC->unk02 == 0x2A) {
                func_80133998(&gPlayerActor, 2, 0, 0, (-0.6f));
                func_80133998(&gPlayerActor, 0, 1, 1, 0.0f);
            } else {
                func_80133998(&gPlayerActor, 0, 1, 0, 0.0f);
            }
        }
        if (gPlayerActor.unkDC->unk02 == 2) { break; }
        if (fv > D_801EF454 && gPlayerActor.unkDC->unk02 != 1) {
            func_80133998(&gPlayerActor, 1, 1, 0, 0.0f);
        } else if (fv <= D_801EF454 && gPlayerActor.unkDC->unk02 != 0) {
            func_80133998(&gPlayerActor, 0, 1, 0, 0.0f);
        }
        if (gPlayerActor.unkDC->unk02 == 0) {
            fv = (f32)(fv / D_801EF450);
        } else {
            fv = (f32)(fv / (D_801EF450 * 3.0f));
        }
        func_80133B90(&gPlayerActor, fv);
        break;
    case 22:    /* 0x8016CED0 */
        if (gPlayer.stateFrames == 3) {
            D_801EF460 = 3.5f;
            playerScaleSize(&gPlayerActor.unkD8->unk058[0].unk1C, 6.5f);
        }
        if (gPlayer.stateFrames >= 4 && gPlayer.stateFrames <= 0x15) {
            gPlayerActor.unkD0->unk08 = 14.0f;
            func_8016049C(&gPlayerActor, D_801EF460, gPlayerActor.unkD0->unk08);
            D_801EF460 = (f32)(D_801EF460 * 0.95);
            gPlayerActor.unkD0->unk08 = 35.0f;
        }
        if (gPlayer.stateFrames == 0x16) {
            playerScaleSize(&gPlayerActor.unkD8->unk058[0].unk1C, 13.0f);
        }
        if (gPlayer.stateFrames == 4) {
            gPlayerActor.unk58.y = (f32)(gPlayerActor.unk58.y + 6.0);
            func_80178134((s16)(randInt(2) + 0xFF), &gPlayerActor.unk34,
                          100, 0x8A);
        }
        if (gPlayerActor.unkDC->unk04 != 0 && gPlayerActor.unkD8->unk188 != 0) {
            gPlayerActor.unk78.y = gPlayerActor.unk84.y = gPlayerActor.unk78.y;
        }
        break;
    case PLAYER_STATE_EDGE_CLIMB:    /* 0x8016D054 */
        if (gPlayer.stateFrames == 0xA) {
            gPlayerActor.unk84.y = angleWrap(gPlayerActor.unk78.y + 3.141592654);
        }
        /* -0.2f on the fall-through arm (0x8016D0B0 `lui $a1,0xBE4C`), +0.2f on
         * the else (0x8016D0C8, 0x3E4C) */
        if (gPlayer.stateFrames < 0xB) { func_8016049C(&gPlayerActor, -0.2f, gPlayerActor.unkD0->unk08); }
        else                  { func_8016049C(&gPlayerActor, 0.2f, gPlayerActor.unkD0->unk08); }
        if (gPlayerActor.unkDC->unk04 != 0) { playerToIdle(); }
        break;
    case PLAYER_STATE_EDGE_HANG:    /* 0x8016D0EC */
        gPlayerActor.unk58 = D_801ED3C4;
        sp28.x = sp28.y = sp28.z = 0.0f;
        func_8015F910(&gPlayerEdgePoint, &sp28, &D_801ED3C4, 0, 0, 0, 0, 0x20,
                      gPlayer.unk4BC, gPlayer.unk4BC);
        vecXZCombine(&gPlayerActor.unk34, &gPlayerActor.unk34, 0.5f,
                      &gPlayerEdgePoint, 0.5f);
        if (gPlayer.stateFrames > 0x14 && gPlayerActor.unkDC->unk04 == 0x13 &&
            randInt(200) < 10) {
            func_80133998(&gPlayerActor, 0x12, 0, 0, 0.0f);
        }
        if (gPlayer.unk4D4[0]->unk00.y <= 0.92) { playerSetState(PLAYER_STATE_LEDGE_DROP); }
        gPlayerActor.unkD8->unk188 = 1;
        break;
    case PLAYER_STATE_LEDGE_CLIMB:    /* 0x8016D224 */
        if (func_801A2944(825.0f, &gPlayerActor) != 0) {
            func_80178134(0x9A, &gPlayerActor.unk34, 0x5A, 0x80);
        }
        sp28.x = sp28.y = sp28.z = 0.0f;
        func_8015F910(&gPlayerEdgePoint, &sp28, &D_801ED3C4, 0, 0, 0, 0, 0x20,
                      gPlayer.unk4D0, gPlayer.unk4D0);
        sp28.x = gPlayerEdgePoint.x - gPlayerActor.unk34.x;
        sp28.y = gPlayerEdgePoint.y - gPlayerActor.unk34.y;
        sp28.z = gPlayerEdgePoint.z - gPlayerActor.unk34.z;
        vec3AccScaled(&gPlayerActor.unk34, &sp28, 0.4f);
        if (gPlayerActor.unkDC->unk04 == 0x23) { playerToIdle(); }
        break;
    case PLAYER_STATE_LEDGE_GRAB:    /* 0x8016D318 */
        sp28.x = sp28.y = sp28.z = 0.0f;
        func_8015F910(&gPlayerEdgePoint, &sp28, &D_801ED3C4, 0, 0, 0, 0, 0x20,
                      gPlayer.unk4D0, gPlayer.unk4D0);
        gPlayer.probe.unk34.y = gPlayer.probe.unk34.y - gPlayer.unk4A4;
        gPlayerActor.unk58.y = 0.0f;
        if (gPlayer.stateFrames < 0xB) {
            vecXZSub(&sp28, &gPlayerEdgePoint, &gPlayerActor.unk34);
            sp28.x = sp28.x * D_801EF43C;
            sp28.z = sp28.z * D_801EF43C;
            sp28.y = (gPlayerEdgePoint.y + D_801EF440) - gPlayerActor.unk34.y;
            vec3AccScaled(&gPlayerActor.unk34, &sp28, 0.4f);
        }
        break;
    case PLAYER_STATE_LAND:    /* 0x8016D420 */
        if (gPlayerActor.unkDC->unk04 != 0) {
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
            if (gPlayerActor.unkD8->unk058[0].unk1C != gPlayerActor.unkD8->unk058[0].unk18) {
                gPlayerActor.unkD8->unk058[0].unk18 += MIN(MAX(-gPlayerActor.unkD0->unk4C,
                    (gPlayerActor.unkD8->unk058[0].unk1C -
                     gPlayerActor.unkD8->unk058[0].unk18) / 4.0f),
                    gPlayerActor.unkD0->unk4C);
            }
            if (gPlayerActor.unkD4->unk06 == PLAYER_STATE_EDGE_HANG && gPlayer.stateFrames < 6) {
                func_8016049C(&gPlayerActor, 1.0f, gPlayerActor.unkD0->unk08);
            }
        }
        if (gPlayer.stateFrames == 3) {
            playerScaleSize(&gPlayerActor.unkD8->unk058[0].unk1C, 13.0f);
            gPlayerActor.unk28 = gPlayerActor.unk28 | 1;
            if (gPlayerActor.unkD4->unk06 == PLAYER_STATE_EDGE_HANG) {
                func_8016049C(&gPlayerActor, 4.0f, gPlayerActor.unkD0->unk08);
            } else {
                func_8016049C(&gPlayerActor, -4.0f, gPlayerActor.unkD0->unk08);
            }
        }
        break;
    case 30:    /* 0x8016D604 */
        if (gPlayer.stateFrames < 5) {
            /* The += comes FIRST: ROM 0x8016D654 `la $a0,D_8029F9B0` + lwc1/swc1
             * 0($a0), with unk058.* and flags absolute.  cse1 anchors a symbol at
             * the first member address it sees in the block, so unk034.y has to
             * be the first D_8029F978 member referenced; written after the
             * zeroing it comes out absolute. */
            D_8029F978.unk34.y += D_801EF458;
            D_8029F978.unk58.x = D_8029F978.unk58.y = D_8029F978.unk58.z = 0.0f;
            D_8029F978.unk28 = D_8029F978.unk28 & ~1;
            gPlayerActor.unk58.x = gPlayerActor.unk58.x * 0.9;
            gPlayerActor.unk58.y = gPlayerActor.unk58.y * 0.9;
            gPlayerActor.unk58.z = gPlayerActor.unk58.z * 0.9;
            break;
        }
        if (gPlayer.stateFrames == 5) {
            D_8029F978.unk28 = D_8029F978.unk28 | 1;
            func_80178134(0xA8, &gPlayerActor.unk34, 100, 0x80);
            D_8029F978.unk84.y = gPlayerActor.unk78.y;
            D_8029F978.unk78.y = gPlayerActor.unk78.y;
            func_801B13CC();
            D_8029F978.unk58.y = (f32)(gPlayerActor.unkD0->unk00 * 13.5 /
                (5.0f < D_8029F978.unkD0->unk00
                     ? (f64)D_8029F978.unkD0->unk00 : 5.0));
            D_8029F978.unk58.x = D_8029F978.unk58.z = 0.0f;
            D_8029F978.unkD8->unk000[0] = NULL;
            func_8016049C(&D_8029F978,
                          (f32)(gPlayerActor.unkD0->unk00 * 3.0 / D_8029F978.unkD0->unk00),
                          D_8029F978.unkD0->unk08);
            func_801B2B58(&D_8029F978, D_8029F978.unk58.x, D_8029F978.unk58.z);
            gPlayerActor.unk58 = D_801ED3C4;
            gPads[D_80202218].down[PAD_Z] = 0;
            gPads[D_80202218].sincePressed[PAD_Z] = 1000;
            gPlayer.unk504 = 10;
            if (gPlayerStats[18] != 0) {
                D_8029F468.unk1A = 1;
            }
            break;
        }
        /* 0x8016D8A4 */
        if (playerCanEnterState(PLAYER_STATE_WALK) != 0) { playerSetState(PLAYER_STATE_WALK); }
        break;
    case 31:    /* 0x8016D8C4 */
        if (gPlayerStats[19] != 0 || (gPlayerStats[18] != 0 && D_8029F468.unk1A > 0x31)) {
            vecXZSub(&sp28, &D_8029F978.unk34, &gPlayerActor.unk34);
            if (1.0e1f < sqrtf(sp28.x * sp28.x + sp28.z * sp28.z)) {
                gPlayerActor.unk84.y = angleWrap(atan2Table(sp28.x, sp28.z));
            }
        }
        if (5.9 < gPlayerActor.unk78.x || gPlayerActor.unk78.x < 4.0f) {
            /* unk084.x is stored first (0x8016D9DC, absolute), unk078 second
             * (0x8016D9E0, through the $s0 the test loaded it with). */
            gPlayerActor.unk78.x = gPlayerActor.unk84.x =
                angleWrap((f32)(gPlayerActor.unk78.x - 0.24));
        }
        dy = D_8029F978.unk34.y - gPlayerActor.unk34.y;
        if (dy > 0.0f ? dy < 15.0f : -dy < 15.0f) {
            if (vecXZDist(&D_8029F978.unk34, &gPlayerActor.unk34) <
                (D_8029F978.unkD8->unk058[0].unk18 + gPlayerActor.unkD8->unk058[0].unk18) - 18.0f) {
                func_80178134(0xAB, &gPlayerActor.unk34, 0x46, 0x8A);
                gPlayerActor.unkD4->unk04 = 0xB;
                gPlayerActor.unkD4->unk06 = 0x1F;
                D_8029F978.unk58.x = D_8029F978.unk58.x * 0.0f;
                D_8029F978.unk58.y = D_8029F978.unk58.y * 0.0f;
                D_8029F978.unk58.z = D_8029F978.unk58.z * 0.0f;
                gPlayer.stateFrames = 0;
                break;
            }
        }
        if (playerBallInReach() == 0) {
            D_8029F978.unk2C = NULL;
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
        fv = D_8029F978.unk34.y - gPlayerActor.unk34.y;
        if (fv < 6.0e1f) {
            sp28.x = gPlayerActor.unk34.x - D_8029F978.unk34.x;
            sp28.y = gPlayerActor.unk34.y - D_8029F978.unk34.y;
            sp28.z = gPlayerActor.unk34.z - D_8029F978.unk34.z;
            if (sp28.x * sp28.x + sp28.z * sp28.z < 2.5e2f) {
                k = (6.0e1f - fv) / 1.2e2f;
                /* Scale, double y, add to one actor, clear y, subtract from the
                 * other (0x8016DBCC..0x8016DC3C: sp28.y is stored three times).
                 * The ROM fixes: z scaled last, the doubling straight after the
                 * scale, x and y added before z, every add before every subtract,
                 * x subtracted before z. */
                sp28.x = sp28.x * k;
                sp28.y = sp28.y * k;
                sp28.z = sp28.z * k;
                sp28.y = sp28.y + sp28.y;
                D_8029F978.unk34.x = D_8029F978.unk34.x + sp28.x;
                D_8029F978.unk34.y = D_8029F978.unk34.y + sp28.y;
                D_8029F978.unk34.z = D_8029F978.unk34.z + sp28.z;
                sp28.y = 0.0f;
                gPlayerActor.unk34.x = gPlayerActor.unk34.x - sp28.x;
                gPlayerActor.unk34.y = gPlayerActor.unk34.y - sp28.y;
                gPlayerActor.unk34.z = gPlayerActor.unk34.z - sp28.z;
                if (gPlayer.unk508->act.unkBC.x <= 0.001) {
                    /* Member stores, and that is why the ROM RELOADS all six coords
                     * below (0x8016DC74..DCA4): a member's address is a pseudo set
                     * inside this block, so when cse skips the block
                     * (invalidate_skipped_set) the store's address "varies",
                     * nonscalar is promoted to all, and every memory value is
                     * dropped.  A scalar global store has a constant address and
                     * leaves them cached. */
                    D_8028F9C8.unk178 = 2;
                    D_8028F9C8.unk174 = 0.0f;
                }
                /* y LAST, z before x.  The .y addresses are the cse anchors (first
                 * referenced, in the 60.0 test: $a0/$v1 at 0x8016DB34).  When cse1
                 * rescans this join block on its own, a .y access re-teaches it the
                 * anchor's constant (REG_EQUAL on the fresh address pseudo) and any
                 * sibling read AFTER it is rewritten to the sibling's old address
                 * register -> 4($a0) instead of the ROM's absolute load; x,y,z and
                 * every other order with y early does that.  x,z,y keeps them
                 * absolute but swaps $f6/$f8 for the x and y differences. */
                sp28.z = gPlayerActor.unk34.z - D_8029F978.unk34.z;
                sp28.x = gPlayerActor.unk34.x - D_8029F978.unk34.x;
                sp28.y = gPlayerActor.unk34.y - D_8029F978.unk34.y;
                fv = sqrtf(sp28.x * sp28.x + sp28.y * sp28.y + sp28.z * sp28.z);
                if (fv < D_8029F978.unk74) {
                    /* The quotient is a value of its own: `div.s $f4,$f22,$f0`
                     * (0x8016DCFC) leaves the distance in $f22, and the scale k
                     * above was in $f2. */
                    kd = fv / D_8029F978.unk74;
                    D_8029F978.unk58.x = D_8029F978.unk58.x * kd;
                    D_8029F978.unk58.y = D_8029F978.unk58.y * kd;
                    D_8029F978.unk58.z = D_8029F978.unk58.z * kd;
                }
            }
        }
        break;
    case PLAYER_STATE_CAST:    /* 0x8016DD44 */
        if (gPlayerStats[PSTAT_CAST] != 0xF) {
            gPlayerActor.unk58.x = gPlayerActor.unk58.x * 0.6;
            gPlayerActor.unk58.y = gPlayerActor.unk58.y * 0.6;
            gPlayerActor.unk58.z = gPlayerActor.unk58.z * 0.6;
        }
        if (gPlayerActor.unkD4->unk06 == PLAYER_STATE_AIR && gPlayer.stateFrames < 0x1E) {
            gPlayerActor.unk58.y = 0.0f;
        }
        switch (gPlayerStats[PSTAT_CAST]) {
        case -1:
        case 7: case 8: case 9: case 10:
        case 11: case 12: case 13: case 14:
            if (gPlayer.stateFrames != 8) { break; }
            func_80178134(0xB0, &gPlayerActor.unk34, 0x64, 0x80);
            func_801A9054(&gPlayerActor, 0, 1);
            gPlayerActor.unk84.y = gPlayerActor.unk78.y;
            break;
        case 0: case 1: case 2:
            if (gPlayer.stateFrames != 0xA) { break; }
            func_80178134(0xB0, &gPlayerActor.unk34, 0x64, 0x80);
            func_801A9054(&gPlayerActor, 2, 1);
            gPlayerActor.unk84.y = gPlayerActor.unk78.y;
            break;
        case 3: case 4: case 5: case 6:
            if (func_801A2944(561.0f, &gPlayerActor) == 0) { break; }
            func_80178134(0xB0, &gPlayerActor.unk34, 0x64, 0x80);
            func_801A9054(&gPlayerActor, 1, 1);
            gPlayerActor.unk84.y = gPlayerActor.unk78.y;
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
        gPlayer.sfx[1].unk04 = MIN(gPlayer.unk50C * 60.0f + 60.0f, 220.0f);
        gPlayer.sfx[1].unk10 = MIN(MAX(10.0f, gPlayer.unk50C * 200.0f - 50.0f), 200.0f);
        gPlayer.unk50C = gPlayer.unk50C * 0.95;
        if (gPads[D_80202218].down[PAD_A] != 0 && gControlMode == 1) {
            dv = gPlayer.unk50C + D_801ED680 * 0.06;
            if (D_801ED680 * 1.001 < dv) { dv = D_801ED680 * 1.001; }
            gPlayer.unk50C = dv;
        }
        g = gPlayer.unk50C;
        if (g < D_801ED680 * 0.25) { g = D_801ED680 * 0.25; }
        gPlayer.unk50C = g;
        if (gControlMode == 1) {
            if (gPads[D_80202218].down[PAD_B] != 0) {
                gb = gPads[D_80202218].stickMag / 300.0f;
                gPlayerActor.unk84.x =
                    angleWrap(gb < 0.6 ? gb + 3.141592654 : 3.7415926f);
                gPlayerActor.unk58.x = gPlayerActor.unk58.x * 0.85;
                gPlayerActor.unk58.z = gPlayerActor.unk58.z * 0.85;
                gPlayerActor.unkD0->unk0C = 2.3333333f;
                gPlayerActor.unk28 = gPlayerActor.unk28 & ~1;
                gPlayerActor.unk58.y = gPlayerActor.unk58.y * 0.98;
                gPlayer.unk50C = gPlayer.unk50C * 0.8 + D_801ED680 * 0.8 * 0.2;
            } else {
                gc = gPads[D_80202218].stickMag / 90.0f;
                gPlayerActor.unk84.x =
                    /* 3.84159255f, NOT 3.8415927f: cc1n64 rounds "3.8415927f" to 0x4075DCA8,
                     * the ROM pool word at 0x80108018 is 0x4075DCA7 (pi+0.7 rounded in f32). */
                    angleWrap(gc < 0.7 ? gc + 3.141592654 : 3.84159255f);
                gPlayerActor.unk28 = gPlayerActor.unk28 | 1;
                if (gPads[D_80202218].downPrev[PAD_B] == 0) {
                    g = angleWrap(gPlayerActor.unk78.x - 3.141592654);
                    gPlayerActor.unk58.y = gPlayerActor.unk58.y +
                        gPlayer.unk50C * (1.0 - g / 1.8);
                }
            }
        } else {
            gPlayerActor.unk84.x = 3.1415927f;
        }
        if (D_8029F468.unk16 == 0 && D_8029F978.unk2C == NULL &&
            (D_8029F978.unk28 & 0x40000000) != 0) {
            D_8029F978.unk2C = &gPlayerActor;
            gPlayer.unk23 = 0;
            gPlayer.unk504 = D_801EF45C - 1;
        }
        if (D_8029F978.unk2C == &gPlayerActor && D_8029F468.unk16 == 0) {
            func_801B2A1C();
            hi = D_801ED680 * 5.0f *
                 (gPlayerActor.unkD0->unk00 /
                  (gPlayerActor.unkD0->unk00 + D_8029F978.unkD0->unk00 * 3.0f / 4.0f));
            gPlayerActor.unkD0->unk0C = hi;
            lo = -D_801ED680 * 6.0f *
                 ((gPlayerActor.unkD0->unk00 + D_8029F978.unkD0->unk00 / 2.0f) /
                  gPlayerActor.unkD0->unk00);
            sp28.x = 0.0f;
            sp28.z = 0.0f;
            if (D_8029F978.unkD8->unk18A != 0) {
                D_8029F978.unk28 = D_8029F978.unk28 | 1;
                D_8029F978.unk58 = gPlayerActor.unk58;
                sp28.y = D_8029F978.unkD8->unk058[0].unk18 + -9.0f;
                lo = -D_801ED680;
                vec3RotateAxis(&sp28, &sp28,
                              angleWrap(gPlayerActor.unk78.x - 3.141592654), 0);
                vec3RotateY(&sp28, &sp28, gPlayerActor.unk78.y);
                /* The two arms are separate copies down to the call; jump2 merges
                 * only the tail from `addu $a1,$a0` (0x8016E680), which is where
                 * arm 1's `j` lands.  One assignment per member, in x, y, z order:
                 * the ROM has a single `swc1 ,0x3C($sp)` on each path (0x8016E6A4),
                 * and flow.c drops a first store only when no MEM is read before
                 * the second (last_mem_set), so `sp38.y = a; sp38.y = sp38.y + b`
                 * leaves two.  The other five orders differ in registers.
                 * blend / blendb: `mtc1 $v0,$f8; cvt.s.w $f8,$f8; div.s $f8,$f8,$f0`
                 * in both arms is local-alloc tying the conversion to its
                 * destination, which needs a pseudo confined to one basic block.
                 * One variable set in both arms goes to global-alloc ($f10).  Two block-local variables and no variable at
                 * all (the quotient written twice in the call) give the same
                 * bytes. */
                blend = (f32)gPlayer.unk504 / (f32)D_801EF45C;
                sp38.x = D_8029F978.unk34.x + sp28.x;
                sp38.y = D_8029F978.unk34.y + sp28.y;
                sp38.z = D_8029F978.unk34.z + sp28.z;
                vec3Combine(&gPlayerActor.unk34, &gPlayerActor.unk34, blend, &sp38,
                              1.0f - blend);
            } else {
                D_8029F978.unk28 = D_8029F978.unk28 & ~1;
                D_8029F978.unk58 = gPlayerActor.unk58;
                sp28.y = -(D_8029F978.unkD8->unk058[0].unk18 + -9.0f);
                vec3RotateAxis(&sp28, &sp28,
                              angleWrap(gPlayerActor.unk78.x - 3.141592654), 0);
                vec3RotateY(&sp28, &sp28, gPlayerActor.unk78.y);
                blendb = (f32)gPlayer.unk504 / (f32)D_801EF45C;
                sp38.x = gPlayerActor.unk34.x + sp28.x;
                sp38.y = gPlayerActor.unk34.y + sp28.y;
                sp38.z = gPlayerActor.unk34.z + sp28.z;
                vec3Combine(&D_8029F978.unk34, &D_8029F978.unk34, blendb, &sp38,
                              1.0f - blendb);
            }
            if (gPads[D_80202218].down[PAD_Z] != 0 &&
                D_8029F978.unkD8->unk18A == 0) {
                D_8029F468.unk16 = 6;
                D_8028F9C8.unk100 = &gPlayerActor.unk34;
                D_8028F9C8.unk108 = &gPlayerActor.unk58;
                D_8029F978.unk28 = D_8029F978.unk28 | 1;
            }
        } else {
            hi = D_801ED680 * 6.0f;
            lo = -D_801ED680 * 5.0f;
        }
        if (gPlayerActor.unk58.y < lo) {
            gPlayerActor.unk58.y = lo;
        } else if (hi < gPlayerActor.unk58.y) {
            gPlayerActor.unk58.y = hi;
        }
        break;
    case PLAYER_STATE_TAKE_BALL:    /* 0x8016E790 */
        for (i = 0; i < 4; i++) {
            /* The two positions go to VDOT as addresses.  ROM 0x8016E794..A8
             * hoists &D_8029F978.unk34 ($s0) and &gPlayerActor.unk34 ($a0, with
             * &gPlayerActor derived as $a0-0x34), reads .x through them and .y/.z
             * ABSOLUTELY inside the loop: an address taken explicitly is a pseudo
             * whose constant cse1 knows, so x stays (mem (reg p)) and y/z fold to
             * constant addresses in find_best_addr.  Direct members would read
             * 0/4/8 off one hoisted register.  (This site had two block-local
             * pointers until the shared macros existed; the bytes are the same.) */
            pl = gPlayerActor.unkD8->unk000[i];
            if (pl != NULL) {
                if ((VDOT(&gPlayerActor.unk34, &pl->unk00) + pl->unk0C) *
                    (VDOT(&D_8029F978.unk34, &pl->unk00) + pl->unk0C) < 0.0f) {
                    playerToIdle();
                    if (D_8029F978.unk2C == &gPlayerActor) { D_8029F978.unk2C = NULL; }
                    break;
                }
            }
        }
        if (gPlayerActor.unkD4->unk04 != PLAYER_STATE_TAKE_BALL) { break; }
        func_80160228(&gPlayerActor, 1);
        gPlayerActor.unkD8->unk058[0].unk1C = (f32)(D_8029F978.unkD8->unk058[0].unk1C + 0.05);
        func_8015F910(&gPlayerEdgePoint, &sp28, &D_801ED3C4, 0, 0, 0, 0, 0x20,
                      gPlayer.unk4BC, gPlayer.unk4BC);
        if (gPlayerActor.unkDC->unk04 != 0) {
            D_8029F978.unk34 = gPlayerEdgePoint;
            D_8029F978.unk34.y = (f32)(D_8029F978.unk34.y +
                (D_8029F978.unk30 - gPlayerActor.unkBC.x * 13.0 / 0.05));
            playerSetState(PLAYER_STATE_BALL);
            break;
        }
        sp28.x = D_802901F0.x - gPlayerEdgePoint.x;
        sp28.y = D_802901F0.y - gPlayerEdgePoint.y;
        sp28.z = D_802901F0.z - gPlayerEdgePoint.z;
        if ((f32)(gPlayerActor.unkDC->unk48[8].unk00 +
                  (gPlayerActor.unkDC->unk48[8].unk02 -
                   gPlayerActor.unkDC->unk48[8].unk00) / 2) < gPlayerActor.unkDC->unk4C) {
            vec3AccScaled(&gPlayerActor.unk34, &sp28, -0.15f);
            gPlayerActor.unk34.y = (D_8029F978.unk34.y + gPlayerActor.unk34.y) / 2.0f;
            if (9.0 < D_8029F978.unk30) {
                gPlayerActor.unk34.y = (f32)(gPlayerActor.unk34.y + (D_8029F978.unk30 - 9.0));
            }
            vecXZCopy(&D_8029F978.unk34, &gPlayerActor.unk34);
        } else {
            vec3AccScaled(&gPlayerActor.unk34, &sp28, (f32)(0.4 / gPlayer.stateFrames));
        }
        D_8028FBC0.y = gPlayerActor.unk34.y;
        break;
    case PLAYER_STATE_SLIDE:    /* 0x8016EAFC */
        if (playerCanEnterState(PLAYER_STATE_LEDGE_GRAB) != 0) {
            playerSetState(PLAYER_STATE_LEDGE_GRAB);
            break;
        }
        if (gPlayer.unk530 == 1) { break; }
        if (gPlayer.stateFrames == 4) { func_80133B90(&gPlayerActor, 0); }
        /* The ROM's constant is the f64 at 0x80108094 (3FB999999999999A = 0.1);
         * splat labels 0x80108090 as a .double and 0x80108098 as a .float, so the
         * real literal straddles that boundary -- same class of rodata mis-split
         * as jtbl_80107BA8. Spelled as the literal here. */
        if (0.1 < sqrtf(gPlayerActor.unk58.x * gPlayerActor.unk58.x +
                        gPlayerActor.unk58.z * gPlayerActor.unk58.z)) {
            if (gPlayerActor.unkD8->unk000[0] != NULL &&
                gPlayerActor.unkD8->unk188 == 0) {
                gPlayerActor.unk84.y = angleWrap(
                    atan2Table(gPlayerActor.unkD8->unk000[0]->unk00.x,
                                  gPlayerActor.unkD8->unk000[0]->unk00.z));
                if (gPlayerActor.unk74 != 0.0f && gPlayerActor.unk74 < 5.0f) {
                    /* 2nd arg is unk084.y -- the angleWrap result just stored to it.  ROM
                     * 0x8016EBF0 `mov.s $f14,$f0` keeps that value in the arg register and
                     * stores it from $f14; the old `0.1` 2nd arg emitted a spurious extra pool
                     * literal (0.1f) and broke the pool order from 0x801080A0 on. */
                    if (angleDist(gPlayerActor.unk78.y, gPlayerActor.unk84.y) < 0.1) {
                        dk = (gPlayerActor.unk74 + 1.5) / gPlayerActor.unk74;
                        /* VSCALE, with the vector's address as its operand: plain
                         * members cannot give the ROM's 0($s0) / absolute /
                         * absolute here (measured: the function changes length).
                         * .z already has an address pseudo from the sqrtf test,
                         * and when cse1 rescans from the label after that test a
                         * plain `.x` access ahead of it turns `.z` into 8($s0)
                         * (measured; z-first orders keep it absolute but emit z
                         * first).  Through the taken address no member address
                         * pseudo is created, so y and z fold to constants. */
                        VSCALE(&gPlayerActor.unk58, dk);
                    }
                }
            } else {
                gPlayerActor.unk84.y = angleWrap(
                    atan2Table(gPlayerActor.unk58.x, gPlayerActor.unk58.z));
            }
            /* inside the speed test: ROM 0x8016EBA0 `bc1f` goes to the tail,
             * not to the unk000 test at 0x8016ECDC */
            if (gPlayerActor.unkD8->unk000[0] != NULL) {
                vec3AddScaled(&sp28, &gPlayerActor.unk34, gPlayerActor.unkD8->unk000[0],
                              (f32)(-gPlayerActor.unk30 * 0.88));
                sp28.x = sp28.x + (f32)(randInt(7) - 3);
                sp28.z = sp28.z + (f32)(randInt(7) - 3);
                sp38.x = (f32)(gPlayerActor.unk58.x / 1.4);
                sp38.y = 2.0f;
                sp38.z = (f32)(gPlayerActor.unk58.z / 1.4);
                func_801B66D4(0, &sp28, &sp38, 0, 0);
            }
        }
        break;
    case PLAYER_STATE_RIDE:    /* 0x8016EDD0 */
        gPlayerActor.unk2C->unk84 = gPlayerActor.unk84;
        func_80160228(gPlayerActor.unk2C, 1);
        D_802996E8[gPlayerActor.unk2C->unkD4->unk02].ai.unk194 = 10;
        if (gPads[D_80202218].down[PAD_A] == 0 && gControlMode == 1) {
            gPlayer.unk22 = 0;
        }
        playerRideUpdate();
        if (gPads[D_80202218].down[PAD_A] != 0 && gControlMode == 1 &&
            gPlayerActor.unk2C->unkD8->unk188 != 0 && gPlayer.unk02 == 0 &&
            gPlayer.stateFrames > 5) {
            if (gPlayer.unk22 == 0) {
                func_80133998(gPlayerActor.unk2C, 10, 0, 0, 0.0f);
                func_80133998(gPlayerActor.unk2C, 7, 0, 1, 0.0f);
                gPlayer.unk02 = 5;
            } else {
                gPlayer.unk02 = 1;
                func_80133998(gPlayerActor.unk2C, 7, 0, 0, 0.0f);
                func_80178134(0x13, &gPlayerActor.unk34, 100, 0x80);
            }
        }
        /* 0x8016EF98 and 0x8016EFB8 both go to 0x80170238, the unk038 test, not to
         * the tail and not to the unk058.y store: the countdown block is nested,
         * the store belongs to the `== 0` arm, and the unk038 test always runs. */
        if (gPlayer.unk02 != 0) {
            gPlayer.unk02 = gPlayer.unk02 - 1;
            if (gPlayer.unk02 == 0) {
                func_80178134(0x13, &gPlayerActor.unk34, 100, 0x80);
                if (gPlayer.unk22 < 0xF) { gPlayer.unk22 = gPlayer.unk22 + 4; }
                gPlayerActor.unk2C->unk58.x = gPlayerActor.unk2C->unk58.y =
                    gPlayerActor.unk2C->unk58.z = 0.0f;
                gPlayerActor.unk2C->unk58.y = (f32)(gPlayer.unk22 + 8);
            }
        }
        /* the same statement ends case 40; jump2 cross-jumps the two copies and
         * keeps case 40's (0x80170238), so no goto is needed */
        if (gPads[D_80202218].pressed[PAD_Z] != 0 && gControlMode == 1) {
            playerLetGoRide();
        }
        break;
    case 44:    /* 0x8016F02C */
        if ((f32)gPlayer.stateFrames <= D_801EEC04) {
            D_8029F398[gPlayer.stateFrames].x = D_8029020C->act.unk34.x - gPlayerActor.unk34.x;
            D_8029F398[gPlayer.stateFrames].y = D_8029020C->act.unk34.y - gPlayerActor.unk34.y;
            D_8029F398[gPlayer.stateFrames].z = D_8029020C->act.unk34.z - gPlayerActor.unk34.z;
            /* Element unk12 + 1 through its address: indexed in place,
             * `D_8029F398[unk12 + 1].x`, this block is three instructions
             * longer (measured). */
            (&D_8029F398[gPlayer.stateFrames + 1])->x = D_8029020C->act.unk34.x - gPlayerActor.unk34.x;
            (&D_8029F398[gPlayer.stateFrames + 1])->y = D_8029020C->act.unk34.y - gPlayerActor.unk34.y;
            (&D_8029F398[gPlayer.stateFrames + 1])->z = D_8029020C->act.unk34.z - gPlayerActor.unk34.z;
            pick = gPlayer.stateFrames;
        } else if (D_8029020C != NULL) {
            D_8029020C->unk164 = 0;
            D_8029020C->act.unk58.x = D_8029020C->act.unk58.y = D_8029020C->act.unk58.z = 0.0f;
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
                D_8029020C->act.unk34.x = (&D_8029F398[pick])->x + gPlayerActor.unk34.x;
                D_8029020C->act.unk34.y = (&D_8029F398[pick])->y + gPlayerActor.unk34.y;
                D_8029020C->act.unk34.z = (&D_8029F398[pick])->z + gPlayerActor.unk34.z;
                D_8029020C->sub[0].unk0C = D_8029020C->act.unk34;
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
                    vec3Combine(&sp28, &D_8029F398[i], u,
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
                    VADD(&sp28, &sp28, &gPlayerActor.unk34);
                    func_80177888(&sp28);
                }
            } else {
                /* ROM 0x8016F308 walks the element address in $s3 (+0xC).  The
                 * element through its address, as above; indexed in place the
                 * function changes length (measured). */
                sp28.x = (&D_8029F398[i])->x + gPlayerActor.unk34.x;
                sp28.y = (&D_8029F398[i])->y + gPlayerActor.unk34.y;
                sp28.z = (&D_8029F398[i])->z + gPlayerActor.unk34.z;
                func_80177888(&sp28);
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
            for (i = 0; i < D_801F0198; i++) {
                if (D_802901FC == 0 && D_802996E8[i].actor.unk22 == 1 &&
                    D_802996E8[i].actor.unk30 <= D_801EEC14[0]) {
                    if (vec3DistSq(&D_802996E8[i].actor.unk34, &D_8029020C->act.unk34) <
                        (D_802996E8[i].actor.unk30 + 1.0e1f) *
                        (D_802996E8[i].actor.unk30 + 1.0e1f)) {
                        D_802996E8[i].actor.unk22 = 10;
                        D_802996E8[i].ai.unk198 = D_802996E8[i].ai.unk198 | 0x400;
                        D_8029020C->unk164 = 0;
                        if (D_801EEC04 >= (f32)gPlayer.stateFrames) {
                            D_801EEC04 = (f32)gPlayer.stateFrames;
                        }
                        D_802901FC = 1;
                    }
                }
                if ((D_802996E8[i].ai.unk198 & 0x400) != 0) {
                    ta = (f32)gPlayer.stateFrames / (D_801EEC04 + D_801EEC04);
                    vec3Combine(&D_802996E8[i].actor.unk34, &D_8029020C->act.unk34, ta,
                                  &D_802996E8[i].actor.unk34, 1.0f - ta);
                }
            }
            for (on = D_802993A0.sentinel.next; on != &D_802993A0.sentinel; on = on->next) {
                for (in = on->list.sentinel.next; in != &on->list.sentinel; in = in->next) {
                    /* 0x8016F544/550 go to the `== 10` test at 0x8016F5C8, so that
                     * test is not inside this one. */
                    if (D_802901FC == 0 && in->unk0D != 0 && in->unk0F != 10) {
                        if (vec3DistSq(&in->unk18.unk0C, &D_8029020C->act.unk34) <
                            256.0f) {
                            in->unk0F = 10;
                            if (D_801EEC04 >= (f32)gPlayer.stateFrames) {
                                D_801EEC04 = (f32)gPlayer.stateFrames;
                            }
                            D_802901FC = 1;
                        }
                    }
                    if (in->unk0F == 10) {
                        tb = (f32)gPlayer.stateFrames / (D_801EEC04 + D_801EEC04);
                        vec3Combine(&in->unk18.unk0C, &D_8029020C->act.unk34, tb, &in->unk18.unk0C,
                                      1.0f - tb);
                        on->unkC0.x = on->unkC0.y = on->unkC0.z = 0.0f;
                        for (q = on->list.sentinel.next; q != &on->list.sentinel; q = q->next) {
                            on->unkC0.x = on->unkC0.x + q->unk18.unk0C.x;
                            on->unkC0.y = on->unkC0.y + q->unk18.unk0C.y;
                            on->unkC0.z = on->unkC0.z + q->unk18.unk0C.z;
                        }
                        on->unkC0.x = on->unkC0.x * (1.0f / (f32)on->list.count);
                        on->unkC0.y = on->unkC0.y * (1.0f / (f32)on->list.count);
                        on->unkC0.z = on->unkC0.z * (1.0f / (f32)on->list.count);
                        for (q = on->list.sentinel.next; q != &on->list.sentinel; q = q->next) {
                            tc = vec3Dist(&on->unkC0, &q->unk18.unk0C);
                            if (on->unkCC < tc) { on->unkCC = tc; }
                        }
                        on->unkCC = on->unkCC + 3.0e1f;
                    }
                }
            }
            if (D_802901FC == 0 && D_8029020C->act.unkD8 != NULL &&
                D_8029020C->act.unkD8->unk18A != 0) {
                D_8029020C->unk164 = 0;
                D_8029020C->act.unk58.x = D_8029020C->act.unk58.y = D_8029020C->act.unk58.z = 0.0f;
                if (D_801EEC04 >= (f32)gPlayer.stateFrames) { D_801EEC04 = (f32)gPlayer.stateFrames; }
                D_802901FC = 1;
            }
        }
        if (D_801EEC04 + D_801EEC04 + 1.0f <= (f32)gPlayer.stateFrames) {
            for (i = 0; i < D_801F0198; i++) {
                if ((D_802996E8[i].ai.unk198 & 0x400) != 0) {
                    func_80195D50(&D_802996E8[i]);
                    func_8018DF4C();
                    func_80178134(0x6F, &gPlayerActor.unk34, 100, 0xA0);
                    gPlayerActor.unkBC.x = (f32)(gPlayerActor.unkBC.x * 1.4);
                    gPlayerActor.unkBC.y = (f32)(gPlayerActor.unkBC.y * 1.4);
                    gPlayerActor.unkBC.z = (f32)(gPlayerActor.unkBC.z * 1.4);
                }
            }
        }
        if (D_801EEC04 + D_801EEC04 + 2.0f <= (f32)gPlayer.stateFrames) {
            ac = D_8029020C;
            D_8029020C = NULL;
            ac->act.unk24 = 1;
            playerSetState(0x25);
        }
        break;
    case 37:    /* 0x8016F908 */
        if (func_801A2944(35.0f, &gPlayerActor) != 0 && randInt(0x32) < 5) {
            func_80178134(0xDA, &gPlayerActor.unk34, 0x64, 0x76);
        }
        if (gPlayerActor.unkD8->unk188 != 0 && gPlayerActor.unkD8->unk189 == 0) {
            gPlayerActor.unk58.x = gPlayerActor.unk58.x * 0.25;
            gPlayerActor.unk58.z = gPlayerActor.unk58.z * 0.25;
        }
        break;
    case 38:    /* 0x8016F9B8 */
        gPlayerActor.unk70 = 0.9f;
        if (gPlayerActor.unkD8->unk188 == 0) {
            if (gPlayerActor.unkDC->unk04 != 8) { break; }
            if (gPlayerActor.unkD8->unk000[0] == NULL) { break; }
            if (!(0.0f < gPlayerActor.unkD8->unk000[0]->unk00.y)) { break; }
        }
        if (gPlayerActor.unkDC->unk10[0] != -1) { break; }
        if (gPlayerActor.unkDC->unk02 != 7) { break; }
        if (!((f32)(gPlayerActor.unkDC->unk48[7].unk00 + 5) <
              gPlayerActor.unkDC->unk4C)) { break; }
        func_80178134(0xDA, &gPlayerActor.unk34, 0x64, 0x76);
        func_80133998(&gPlayerActor, 8, 0, 1, 0.0f);
        break;
    case 39:    /* 0x8016FA98 */
        gPlayerActor.unk70 = 0.9f;
        if (gPlayer.unk22 != 0) { gPlayer.unk22 = gPlayer.unk22 + 1; }
        if (gPlayerActor.unkD8->unk188 != 0) {
            if (gPlayerActor.unkD8->unk189 == 0) {
                gPlayerActor.unk58.x = gPlayerActor.unk58.x * 0.25;
                gPlayerActor.unk58.z = gPlayerActor.unk58.z * 0.25;
            }
            if (func_801A2944(5.0f, &gPlayerActor) != 0) {
                func_80178134(0xDA, &gPlayerActor.unk34, 0x32, 0x76);
                gPlayerActor.unk58.y = 3.0f;
                func_80160610(&gPlayerActor, 4.0f, gPlayerActor.unkD0->unk0C);
                gPlayer.unk22 = 1;
            }
        }
        if (gPlayerActor.unkDC->unk04 != 0) {
            func_80133998(&gPlayerActor, 0xF, 0, 0, -gPlayerActor.unkDC->unk0C);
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
        func_80145298(gPlayer.ridden->unkC8->unk0C->unk34,
                      gPlayer.ridden->unkDC->unk4C,
                      gPlayer.ridden->unkDC->unk48[gPlayer.ridden->unkDC->unk02].unk00,
                      gPlayer.ridden->unkDC->unk48[gPlayer.ridden->unkDC->unk02].unk02,
                      gPlayer.ridden->unkDC->unk0C);
        sp28.x = 0.0f;
        sp28.y = 9.0f;
        sp28.z = sqrtf(gPlayer.ridden->unk58.x * gPlayer.ridden->unk58.x +
                       gPlayer.ridden->unk58.z * gPlayer.ridden->unk58.z) - 8.0f;
        quatToAxisAngle(&q48, &gPlayerActor.unk9C);
        vec3RotateAxisAngle(&gPlayer.rideOffset, &sp28, &q48);
        /* 0x8016FCAC..0x8016FCE4: the index is loaded first, scaled, the ActCol
         * pointer added to it, and three words copied from +0x58 off the sum.
         * That is the element reached through its address, as case 44 reaches
         * D_8029F398's; `unk058[gPlayer.rideSphere].unk00` adds the other way round and
         * ten instructions differ (measured). */
        gPlayerActor.unk34 = (&gPlayer.ridden->unkD8->unk058[gPlayer.rideSphere])->unk00;
        vec3RotateQuat(&sp28, &gPlayer.rideOffset, &gPlayer.ridden->unk9C);
        gPlayerActor.unk34.x = gPlayerActor.unk34.x + sp28.x;
        gPlayerActor.unk34.y = gPlayerActor.unk34.y + sp28.y;
        gPlayerActor.unk34.z = gPlayerActor.unk34.z + sp28.z;
        gPlayer.ridden->unk84.y = gPlayerActor.unk84.y;
        gPlayerActor.unk84.y = gPlayerActor.unk78.y = gPlayer.ridden->unk78.y;
        /* The macro clamp, with the lower bound added on the right: written
         * `D_801EF448 + MIN(..)` the add.s at 0x8016FE3C and 0x8016FE64 come
         * out with their operands exchanged (measured). */
        m = MIN(MAX(gPads[D_80202218].stickMag / 24.0f, 0.0f),
                   D_801EF44C - D_801EF448) + D_801EF448;
        D_801EF444 = m;
        if (gPlayer.ridden->unkDC->unk02 == 0xF) {
            /* 0x8016FEB0..0x8016FEFC: the flag is the ENT's unk28, not the Actor's,
             * and it is cleared around the call and set again after it. */
            gPlayer.ridden->unkDC->unk0C =
                (f32)(gPlayer.ridden->unkDC->unk48[0xF].unk04 * m);
            gPlayer.ridden->unk28 = gPlayer.ridden->unk28 & ~0x1000000;
            func_8016049C(gPlayer.ridden, gPlayer.ridden->unkD0->unk04,
                          (f32)(gPlayer.ridden->unkD0->unk0C * m));
            gPlayer.ridden->unk28 = gPlayer.ridden->unk28 | 0x1000000;
        } else {
            gPlayerActor.unk28 &= ~8;
            if (131.0f <= gPlayer.ridden->unkDC->unk4C &&
                gPlayer.ridden->unkDC->unk4C <= 172.0f) {
                sp28.x = gPlayer.ridden->unkD8->unk058[1].unk00.x - gPlayer.ridden->unk34.x;
                sp28.y = gPlayer.ridden->unkD8->unk058[1].unk00.y - gPlayer.ridden->unk34.y;
                sp28.z = gPlayer.ridden->unkD8->unk058[1].unk00.z - gPlayer.ridden->unk34.z;
                vec3Normalize(&sp28);
                vec3AddScaled(&sp38, &gPlayer.ridden->unk34, &sp28, 13.0f);
                vec3AddScaled(&sp28, &gPlayer.ridden->unkD8->unk058[1].unk00, &sp28, 13.0f);
                if (gPlayer.ridden->unkDC->unk4C <
                    gPlayer.ridden->unkDC->unk48[gPlayer.ridden->unkDC->unk02].unk04 + 131.0f) {
                    if (gRideBlur != NULL) {
                        if (gRideBlur->prev != NULL) {
                            func_801BB064(gRideBlur);
                        }
                    } else {
                        gRideBlur = jalloc(0x578, 1, "Blur");
                    }
                    func_801BAF8C(gRideBlur);
                    func_801BA644(gRideBlur, &sp28, &sp38, 0xFF, 0, 0x1E, 0x1E);
                }
                func_801BA700(gRideBlur, &sp28, &sp38);
            }
            for (i = 0; i < D_801F0198; i++) {
                if (D_802996E8[i].actor.unk22 == 1 &&
                    &D_802996E8[i].actor != gPlayer.ridden) {
                    if (vec3Dist(&D_802996E8[i].actor.unk34,
                                      &gPlayer.ridden->unkD8->unk058[1].unk00) <=
                        D_802996E8[i].actor.unk30 +
                            gPlayer.ridden->unkD8->unk058[1].unk18 + 5.0f) {
                        func_80195D50(&D_802996E8[i]);
                    }
                }
            }
        }
        D_801ED3E0.w = gPlayerActor.unk78.y;
        axisAngleToQuat(&q48, &D_801ED3E0);
        quatMul(&gPlayerActor.unk9C, &q48, &gPlayerActor.unk9C);
        /* unk036 (ROM 0x801701C0 lbu +0x36), not unk03A. */
        if (gPads[D_80202218].pressed[PAD_A] != 0 &&
            gPlayer.ridden->unkD8->unk188 != 0) {
            func_80133998(gPlayer.ridden, 0, 0, 0, 0.0f);
            func_80133998(gPlayer.ridden, 0xF, 1, 1,
                          gPlayer.ridden->unkDC->unk48[0xF].unk04 *
                              D_801EF444);
        }
        if (gPads[D_80202218].pressed[PAD_Z] != 0 && gControlMode == 1) {
            playerLetGoRide();
        }
        break;
    case 41:    /* 0x80170288 */
        playerFootsteps();
        if (gPlayerActor.unkDC->unk02 == 0xD || gPlayerActor.unkDC->unk02 == 0x17) {
            gPlayerActor.unk58.x = gPlayerActor.unk58.y = gPlayerActor.unk58.z = 0.0f;
            /* indexed in place and with unk4C on the left: 0x801702EC adds
             * index*12 + base (a pointer local gives base + index) and 0x80170314
             * loads unk4C ahead of the int->double conversions */
            if (gPlayerActor.unkDC->unk4C >
                gPlayerActor.unkDC->unk48[gPlayerActor.unkDC->unk02].unk00 +
                    (gPlayerActor.unkDC->unk48[gPlayerActor.unkDC->unk02].unk02 -
                     gPlayerActor.unkDC->unk48[gPlayerActor.unkDC->unk02].unk00) * 0.6) {
                func_80133998(&gPlayerActor, 0x2A, 1, 1, 0.0f);
                gPlayerActor.unkD4->unk04 = PLAYER_STATE_IDLE;
            }
        }
        break;
    case PLAYER_STATE_LOCATE:    /* 0x8017035C */
        /* sp28 = the platform's position - the player's, by VSUB with both as
         * addresses: in the object loop the ROM hoists the ADDRESS of the
         * player's .x ($a3, `lwc1 0($a3)`) and the VALUES of .y/.z ($f4/$f6),
         * which a taken address gives and direct members do not.  It is
         * written out at every site of the loop (fifteen): the ROM's single
         * copies at 0x801709E4 / 0x80170D4C / 0x80170D98 are what
         * cross-jumping leaves of them. */
        sp28.x = (-12.0f);
        sp28.z = 0.0f;
        vec3RotateY(&sp28, &sp28, D_8028F8E0.unk78.y);
        for (i = 0; i < 2; i++) {
            if (gPlayer.thought[i] != NULL) {
                vecXZAdd(&gPlayer.thought[i]->unk0C, &gPlayerActor.unk34, &sp28);
                gPlayer.thought[i]->unk0C.y = gPlayerActor.unk34.y + 20.0f;
            }
        }
        if (gPlayerActor.unkDC->unk02 >= 0x30 && gPlayerActor.unkDC->unk02 <= 0x31) {
            for (i = 0; i < 2; i++) {
                pp = gPlayer.thought[i];
                if (pp != NULL) {
                    /* 0x80170418..28: `lh unk18` after the multiply has
                     * started, `addiu -0x30` on it, then the subtraction.  The
                     * difference has to be a value of its own, made inside the
                     * expression: without the assignment fold reassociates it
                     * to `- unk18 + 0x30` (five instructions differ), and as a
                     * statement of its own the load comes first (eight).  dd is
                     * not read again; what the original had here (a variable
                     * used in code that was since removed, an inline) the ROM
                     * does not say. */
                    sva = pp->unk24.desc.unk0A +
                         (s16)(((1 - i) * 0x28 - (dd = pp->unk18 - 0x30)) / 2);
                    pp->unk24.desc.unk0A = sva;
                    pp->unk24.desc.unk08 = sva;
                    pp->unk1A = sva;
                    pp->unk18 = sva;
                }
            }
            if (gPlayer.unk564 == 0 && D_8029F468.unk00 != 0) {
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
                gPlayer.thought[1]->unk1A = gPlayer.thought[1]->unk18 =
                    MAX(0.0f, (f32)gPlayer.thought[1]->unk18 +
                              sineWave(v, (f32)D_802004E0, 0) * 16.0f);
            }
            if (func_801A2944(776.0f, &gPlayerActor) != 0) {
                func_80178134((s16)(0xB2 - gPlayer.unk564), &gPlayerActor.unk34, 100, 0x80);
            }
            if (gPlayerActor.unkD4->unk06 == PLAYER_STATE_AIR || gPlayerActor.unkD4->unk06 == PLAYER_STATE_CAST) {
                gPlayerActor.unk58.y = (f32)(gPlayerActor.unk58.y * 0.5);
            }
            /* 0x801705BC..0x8017064C: .L80170650 is reached two ways -- either the
             * first conjunction holds, or (at .L8017060C) gPlayer.unk564 == 1 with
             * Pad.unk01A[5] == 0. The second arm was missing entirely. */
            if ((gPlayer.unk564 == 0 && gPads[D_80202218].down[PAD_B] == 0 &&
                 D_8029F468.unk1E != 2) ||
                (gPlayer.unk564 == 1 && gPads[D_80202218].down[PAD_R] == 0)) {
                if (gPlayerActor.unkDC->unk02 == 0x31) {
                    gPlayerActor.unkDC->unk08 = 0;
                    func_80133998(&gPlayerActor, 0x32, 0, 1, 1.0f);
                    func_80133998(&gPlayerActor, 0x2A, 1, 1, 0.0f);
                }
            }
            if (gPlayer.unk564 == 1) {
                v2 = 1.0e7f;
                for (on = D_802993A0.sentinel.next; on != &D_802993A0.sentinel; on = on->next) {
                    for (in = on->list.sentinel.next; in != &on->list.sentinel; in = in->next) {
                        if (in->unk0D != 0 && in->unk0E != 2) {
                            v = vec3Dist(&in->unk18.unk0C, &gPlayerActor.unk34);
                            if (v < v2) {
                                sp28 = in->unk18.unk0C;
                                v2 = v;
                            }
                        }
                    }
                }
                for (i = 0; i < D_801F0198; i++) {
                    if ((D_802996E8[i].ai.unk198 & 0x40) != 0 &&
                        (D_802996E8[i].ai.unk198 & 0x80) == 0) {
                        v = vec3Dist(&D_802996E8[i].actor.unk34,
                                          &gPlayerActor.unk34);
                        if (v < v2) {
                            sp28 = D_802996E8[i].actor.unk34;
                            v2 = v;
                        }
                    }
                }
                if (v2 < 1.0e7f) {
                    sp28.x = sp28.x - gPlayerActor.unk34.x;
                    sp28.y = sp28.y - gPlayerActor.unk34.y;
                    sp28.z = sp28.z - gPlayerActor.unk34.z;
                } else {
                    sp28.x = (f32)(randInt(20000) - 10000);
                    sp28.y = (f32)(randInt(20000) - 10000);
                    sp28.z = (f32)(randInt(20000) - 10000);
                }
            } else if (D_801EFCFC < 2) {
                sp28.x = D_8029F978.unk34.x - gPlayerActor.unk34.x;
                sp28.y = D_8029F978.unk34.y - gPlayerActor.unk34.y;
                sp28.z = D_8029F978.unk34.z - gPlayerActor.unk34.z;
                if ((D_80297BEC & 0x80) == 0 &&
                    gPads[D_80202218].pressed[PAD_R] != 0 &&
                    D_8029F468.unk15C <= 0.9 &&
                    (D_8029F468.unk04 == NULL ||
                     D_8029F468.unk04->actor.unk20 == 0x1C ||
                     D_8029F468.unk04->actor.unk20 == 0x1E)) {
                    /* 0x801709B0..D0: lh / sw [23] / lh again / sh unk556 /
                     * sw [24].  The table is read twice; one chained
                     * assignment reads it once and is shorter (measured). */
                    gPlayerStats[PSTAT_CAST] = D_801F1A98[D_8029F468.unk1F];
                    gPlayerStats[24] = D_801F1A98[D_8029F468.unk1F];
                    gPlayer.unk556 = -1;
                    playerSetState(PLAYER_STATE_CAST);
                    break;
                }
            } else {
                /* 0x80170A24..0x80170DD4.  An if / else-if chain on
                 * gGameState[0].level, the subtraction written out in every arm:
                 *  - the `else` label after `unk018 == 6 && unk01 == 1` has two uses,
                 *    so cse1 starts a new block at 0x80170BC0: unk01 and ob->unk018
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
                for (ob = D_802904D4.unk00; ob != &D_802904D4; ob = ob->unk00) {
                    if (D_801EFD00 == 8 && ob->unk18 == 0xC) {
                        VSUB(&sp28, &ob->act.unk34, &gPlayerActor.unk34);
                        break;
                    }
                    if (D_801EFD00 == ob->unk18 + 0x24) {
                        VSUB(&sp28, &ob->act.unk34, &gPlayerActor.unk34);
                        break;
                    }
                    if (gGameState[0].level == 8) {
                        if (ob->unk18 != 0) { VSUB(&sp28, &ob->act.unk34, &gPlayerActor.unk34); }
                    } else if (gGameState[0].level == 0x2A) {
                        if (D_801EFD00 >= 1 && D_801EFD00 <= 6 && ob->unk18 == 0xD) {
                            VSUB(&sp28, &ob->act.unk34, &gPlayerActor.unk34);
                            break;
                        }
                        if (((gSaveSlots[gSaveSlotIndex].unk04 >>
                              ((gGameState[0].unk03 - 1) * 5)) & 1) == 0) {
                            if (ob->unk18 == 0x10) { VSUB(&sp28, &ob->act.unk34, &gPlayerActor.unk34); }
                        } else if (((gSaveSlots[gSaveSlotIndex].unk04 >>
                                     ((gGameState[0].unk03 - 1) * 5 + 1)) & 1) == 0) {
                            if (ob->unk18 == 0x11) { VSUB(&sp28, &ob->act.unk34, &gPlayerActor.unk34); }
                        } else if (((gSaveSlots[gSaveSlotIndex].unk04 >>
                                     ((gGameState[0].unk03 - 1) * 5 + 2)) & 1) == 0) {
                            if (ob->unk18 == 0x12) { VSUB(&sp28, &ob->act.unk34, &gPlayerActor.unk34); }
                        } else if (((gSaveSlots[gSaveSlotIndex].unk04 >>
                                     ((gGameState[0].unk03 - 1) * 5 + 3)) & 1) == 0) {
                            if (ob->unk18 == 0x13) { VSUB(&sp28, &ob->act.unk34, &gPlayerActor.unk34); }
                        } else if (ob->unk18 == 0x14) {
                            VSUB(&sp28, &ob->act.unk34, &gPlayerActor.unk34);
                        }
                    } else if (ob->unk18 == 6 && gGameState[0].level == 1) {
                        VSUB(&sp28, &ob->act.unk34, &gPlayerActor.unk34);
                    } else if (gGameState[0].level >= 2 && gGameState[0].level <= 3) {
                        if (ob->unk18 == 8 &&
                            (gGameState[0].unk05[2] != 0 ||
                             (gGameState[0].unk05[3] == 0 &&
                              gPlayer.stateFrames % 0x3C > 0x1D))) {
                            VSUB(&sp28, &ob->act.unk34, &gPlayerActor.unk34);
                            break;
                        }
                        if (ob->unk18 == 7 &&
                            (gGameState[0].unk05[3] != 0 ||
                             (gGameState[0].unk05[2] == 0 &&
                              gPlayer.stateFrames % 0x3C < 0x1E))) {
                            VSUB(&sp28, &ob->act.unk34, &gPlayerActor.unk34);
                            break;
                        }
                    } else if (gGameState[0].level >= 4 && gGameState[0].level <= 5) {
                        if (ob->unk18 == 10 &&
                            (gGameState[0].unk05[4] != 0 ||
                             (gGameState[0].unk05[5] == 0 &&
                              gPlayer.stateFrames % 0x3C > 0x1D))) {
                            VSUB(&sp28, &ob->act.unk34, &gPlayerActor.unk34);
                            break;
                        }
                        if (ob->unk18 == 9 &&
                            (gGameState[0].unk05[5] != 0 ||
                             (gGameState[0].unk05[4] == 0 &&
                              gPlayer.stateFrames % 0x3C < 0x1E))) {
                            VSUB(&sp28, &ob->act.unk34, &gPlayerActor.unk34);
                            break;
                        }
                    } else if (ob->unk18 == 0xB && gGameState[0].level == 6) {
                        VSUB(&sp28, &ob->act.unk34, &gPlayerActor.unk34);
                    }
                }
            }
            w = sqrtf(sp28.x * sp28.x + sp28.z * sp28.z);
            if (gPlayerActor.unkDC->unk02 == 0x31) {
                if ((gPlayer.unk564 == 1 && gPads[D_80202218].down[PAD_R] != 0) ||
                    ((gPads[D_80202218].down[PAD_B] != 0 || D_8029F468.unk1E == 2) &&
                     gPlayer.unk564 == 0)) {
                    vq = 3.0e2f / sqrtf(sp28.x * sp28.x + sp28.y * sp28.y +
                                           sp28.z * sp28.z);
                    /* The macro clamp, stored through the member (0x80170F04..F60):
                     * unk0DC is loaded once ahead of the tests and each arm
                     * stores through it; the tests are vq<0.2, vq<3.0, vq<0.2
                     * again, in double, and the stored 0.2f and 3.0f follow the
                     * two doubles in the pool (0x80108168..0x8010817C).
                     * MAX(vq, 0.2) compares the other way round and does not
                     * match (measured). */
                    gPlayerActor.unkDC->unk0C = MIN(MAX(0.2, vq), 3.0);
                } else {
                    vf = gPlayerActor.unkDC->unk48[0x31].unk04;
                    if (vf < gPlayerActor.unkDC->unk0C) { vf = gPlayerActor.unkDC->unk0C; }
                    gPlayerActor.unkDC->unk0C = vf;
                }
            }
            /* 0x80170FA0 puts the div.s/atan2Table block FIRST and the constant
             * quaternion build second (0x80170FF4), so the test is `w != 0`. */
            if (w != 0.0f) {
                /* chained assignment: ROM stores unk084.y (0x80170FC0) BEFORE unk07C
                 * (0x80170FC8) and then sp38.y -- right-to-left evaluation of one chain,
                 * not `unk07C = f(); unk084.y = unk07C; sp38.y = unk07C;`. */
                sp38.y = gPlayerActor.unk78.y = gPlayerActor.unk84.y =
                    atan2Table(sp28.x / w, sp28.z / w);
                sp38.x = -atan2Table(sp28.y, w);
                sp38.z = 0.0f;
                func_8015C350(&spD8, &sp38.x);
            } else {
                q48.xyz.x = 1.0f;
                q48.xyz.z = q48.xyz.y = 0.0f;
                if (sp28.y > 0.0f) {
                    q48.w = (-1.5707964f);
                } else {
                    q48.w = 1.5707964f;
                }
                axisAngleToQuat(&spD8, &q48);
            }
        } else {
            /* 0x8017103C: the pointer is $v1 and the halved value $v0 here, $a1
             * and $v1 in the first loop above -- one pseudo cannot be in two hard
             * registers, so these are not that loop's variables. */
            for (i = 0; i < 2; i++) {
                pq = gPlayer.thought[i];
                if (pq != NULL) {
                    svb = (s16)((u16)pq->unk24.desc.unk0A >> 1);
                    pq->unk24.desc.unk0A = svb;
                    pq->unk24.desc.unk08 = svb;
                    pq->unk1A = svb;
                    pq->unk18 = svb;
                }
            }
            D_801ED3E0.w = gPlayerActor.unk78.y;
            axisAngleToQuat(&spD8, &D_801ED3E0);
        }
        quatTurnToward(&gPlayerActor.unk9C, &spD8, 0.15f, &gPlayerActor.unk9C);
        /* 0x801710C4 -- cases 6/16 and 26 are cross-jumped into this test */
        if (gPlayerActor.unkDC->unk04 == 0x33) {
            playerToIdle();
        }
        break;
    case 43:    /* 0x801710D4 */
        if ((D_801E7460 == 0 && gPlayerActor.unkDC->unk02 == 0x40 &&
             D_8029F468.unk160 > -0x10 && gPads[D_80202218].pressed[PAD_R] != 0) ||
            (D_8029F468.unk160 == 0 && gPads[D_80202218].down[PAD_R] != 0)) {
            func_801B3CA8();
            gPlayer.stateFrames = 0;
        }
        if (gPlayerActor.unkDC->unk08 != 0 &&
            (gPlayerActor.unkDC->unk02 == 0x40 || gPlayerActor.unkDC->unk02 == 0xE)) {
            if (gPlayer.stateFrames >= 0x3F ||
                !((gPads[D_80202218].stickMag == 0.0f ||
                   gPads[D_80202218].down[PAD_R] != 0 || D_8029F468.unk160 < -0x11) &&
                  (D_801E7460 == 0 || gPlayer.stateFrames < 0x1A))) {
                gPlayerActor.unkDC->unk08 = 0;
                if (D_801E7460 != 0) {
                    func_80133998(&gPlayerActor, 3, 0, 1, 1.2f);
                } else {
                    if (gPlayerActor.unkDC->unk02 == 0x40) {
                        func_80133998(&gPlayerActor, 0x41, 0, 0, 0.0f);
                    } else {
                        func_80133998(&gPlayerActor, 0x10, 0, 0, (-0.66f));
                    }
                }
            }
        }
        if (gPlayerActor.unkDC->unk02 == 0x41 && D_801E7460 == 0) {
            playerScaleSize(&gPlayerActor.unkD8->unk058[0].unk1C,
                          (f32)(D_8029F978.unkD8->unk058[0].unk1C + 0.05));
        }
        if (gPlayerActor.unkDC->unk04 == 0x42 ||
            (gPlayerActor.unkDC->unk04 == 0x11 && gPlayerActor.unkDC->unk02 != 0xE)) {
            gPlayerActor.unkD4->unk04 = PLAYER_STATE_BALL;
            gPlayer.stateFrames = 0;
        }
        if (func_801A2944(1289.0f, &gPlayerActor) != 0) {
            func_80178134(0x94, &gPlayerActor.unk34, 0x78,
                          (s16)(randInt(0x38) + 100));
        }
        if (func_801A2944(1293.0f, &gPlayerActor) != 0) {
            func_80178134(0x95, &gPlayerActor.unk34, 0x78,
                          (s16)(randInt(0x38) + 100));
        }
        if (gPlayerActor.unkDC->unk02 == 0x41 &&
            5.0f < gPads[D_80202218].stickMag) {
            gPlayerActor.unkD4->unk04 = PLAYER_STATE_BALL;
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
        sp28 = gPlayerActor.unk34;
        /* The jitter goes through the function-wide float: 0x801714CC..D4 is
         * mtc1/cvt.s.w/div.s all into $f22, a callee-saved register the value
         * never needs (no call between its set and its use), as the head's
         * own jitter at 0x8016A14C.  Converted first, divided in place: with
         * `(f32)(..) / t` in one expression the conversion lands in $f0. */
        fv = (f32)(randInt(0x1E) - 0xF);
        fv = fv / 1.0e1f;
        sp28.x = sp28.x + fv;
        fv = (f32)(randInt(0x1E) - 0xF);
        fv = fv / 1.0e1f;
        sp28.y = sp28.y + fv;
        fv = (f32)(randInt(0x1E) - 0xF);
        fv = fv / 1.0e1f;
        sp28.z = sp28.z + fv;
        func_801B66D4(6, &sp28, &D_801ED3C4, 0, 0);
        gPlayerActor.unk24 = gPlayerActor.unk24 - 1;
        if (gPlayerActor.unk24 == 0) {
            gPlayer.unk16 = 0;
        }
    }
    /* `la $t0,D_8029F468.unk00` + lw / sw 0($t0) for the read and the first write
     * (0x80171568, 0x801715F4), a folded `lui $at / sw -0xB98($at)` for the
     * second (0x8017163C): three plain member accesses. */
    if (D_8029F468.unk00 == 0) {
        if (D_8029F468.unk18 >= 0x13 && D_8029F978.unkD8->unk18A != 0 &&
            /* pool doubles: -14.25 here (0x801081AC); -7.0 (0x801081B4) and
             * -15.0 (0x801081BC) below are two distinct doubles, so the ==
             * test reloads; 0.8 (0x801081D0) at the end */
            D_8029F978.unkD8->unk18A != 8 && D_8029F978.unk64.y < -14.25) {
            D_8029F468.unk00 = 0x1E;
            D_8029F468.unk1E = 2;
            func_801785E0(gPlayer.sfx, 0x114, 0x64, &gPlayerActor.unk34, 0x8C);
        }
        if (D_8029F468.unk18 >= 0x29) {
            D_8029F468.unk00 = 0x1E;
            D_8029F468.unk1E = 2;
            func_801785E0(gPlayer.sfx, 0x114, 0x64, &gPlayerActor.unk34, 0x8C);
        }
    }
    if (gPlayerActor.unkD8->unk188 == 1 && gPlayer.contactPrev == 0 &&
        func_8015C4C8() == 0 && gPlayer.otherGlove == 0) {
        if (gPlayerActor.unk64.y < -7.0) {
            if (gPlayerActor.unk58.y == -15.0) {
                func_80133998(&gPlayerActor, 0x50, 0, 0, 0.0f);
                func_80133998(&gPlayerActor, 0x2A, 1, 1, 0.0f);
                gPlayer.stateLock = 0x438;
            }
            sp28 = gPlayerActor.unk34;
            sp28.y = sp28.y - 1.0e1f;
            if ((gPlayer.unk55C & 1) == 0) {
                func_801B7344(&sp28, 4, 0);
            }
        }
        /* The macro clamp as the argument (0x80171790..0x801717E8): three
         * tests -- t<0 (bc1tl, 0), t<128 (bc1fl, 0x80), t<0 again (bc1t, 0) --
         * then the conversion, with 0.0 materialised once in $f4. */
        func_80178134(0x9A, &gPlayerActor.unk34,
                      (s16)MIN(MAX(0.0f, -gPlayerActor.unk64.y * 15.0f), 128.0f), 0x80);
    }
    if (D_8029F978.unkD8->unk188 == 1 && D_8029F468.unk1C == 0 &&
        D_8029F978.unkD8->unk000[0] != NULL && D_8029F978.unkD8->unk000[0]->unk74 != 5) {
        sp28 = D_8029F978.unk34;
        sp28.y = sp28.y - D_8029F978.unkD8->unk058[0].unk18 * 0.8;
        if (D_8029F978.unk64.y < (-1.0e1f)) {
            func_801B66D4(0, &sp28, &D_801ED3C4, 0, 0);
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
 *   middle  playerCatapultUpdate (catapults), func_801748D0 (platforms),
 *           playerStateUpdate (the state), playerCompanionsUpdate (helpers); the ball
 *           while gPlayerStats[19] holds it to the player.
 *   after   the countdown in unk00 (1000 + animation while that animation
 *           runs; 2000 until landing); the orientation D_801EEBD8 the
 *           player is turned toward: upright on the plane under it in the
 *           rolling states, carried round with the platform's spin; in
 *           water (flag 0x8000) the plane most against the current
 *           (unk4A8) instead; otherwise landing on a slope
 *           (playerCheckSlide); the snap of the heading to eight directions
 *           on level 0xE; the next state by gPlayerStateTable[state][]
 *           (playerCanEnterState asks, playerSetState enters); and the frame's
 *           bookkeeping: idle time, last state, ground-contact run
 *           lengths, the walking speeds in unkD0 by power-up.
 *
 * WHAT THE ROM DECIDED
 *  - `i` is the loop counter of seven loops and lives in the frame (0x4C):
 *    its address is func_801B33A0's third argument.  `sp48` likewise.  The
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
 *  - the landing test's inner loop is one condition, `p == sp48 || (p != NULL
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
 *  - ActShad.unk04 is assigned to sp48, compared with the ActCol plane
 *    pointers and passed to playerCheckSlide: the same record as this file's
 *    `Plane`, which completes `struct ObjPlane` since that was seen.
 *  - func_801A9054 returns what it makes (0x80171E8C), the 8-byte-header
 *    record of D_8029020C.
 *  - randInt is called once, with an integer (0x23).
 */
void playerUpdate(void) {
    Quat sp18;
    Quat sp28;
    Vec3f sp38;
    Plane *sp48;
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
    if (gPlayerActor.unkD4->unk04 == PLAYER_STATE_WALK && gPlayerActor.unk74 > 2.5) {
        f = angleDiff(gPlayerActor.unk84.y, gPlayerActor.unk78.y) * D_801EEBE8;
        if (ABS(f) > 0.08) {
            gPlayerActor.unk84.z = angleWrap(f);
        } else {
            gPlayerActor.unk84.z = 0.0f;
        }
        gPlayerActor.unkD0->unk24[2] = 1;
        func_80160228(&gPlayerActor, 2);
        gPlayerActor.unkD0->unk24[2] = 0;
    } else if (gPlayer.unk508->unk54->unk02 < 0xB) {
        gPlayerActor.unk90[2] = gPlayerActor.unk90[2] / 2.0f;
        gPlayerActor.unk84.z = 0.0f;
        gPlayerActor.unkD0->unk24[2] = 1;
        func_80160228(&gPlayerActor, 2);
        gPlayerActor.unkD0->unk24[2] = 0;
    }
    if (((gPlayerActor.unk28 & 0x8000) && gPlayerActor.unk64.y < -10.5) || gPlayerActor.unk64.y < -14.25) {
        if (gPlayerActor.unkD8->unk18A != 0 && gPlayerActor.unkD8->unk18A != 8) {
            if (gPlayer.fallFrames > 0x10) {
                if (func_80176C3C() == 0) {
                    playerDamage(2, -1);
                }
            } else if (gPlayer.fallFrames > 8) {
                if (func_80176C3C() == 0) {
                    playerDamage(2, 1);
                }
            }
        }
    }
    if (gPlayer.fallFrames > 0x10) {
        if (gPlayerActor.unkCC->unk00 == -1.0f ||
            (gPlayerActor.unk2C != NULL && gPlayerActor.unk2C->unkCC->unk00 == -1.0f)) {
            playerDie(2);
        }
    }
    for (i = 0; i < 2; i++) {
        if (gPlayer.sfx[i].handle != 0) {
            func_80178760(&gPlayer.sfx[i]);
            if (i == 0) {
                if (gPlayer.sfx[0].unk12 == 0xA0) {
                    if (gPlayer.deathTimer == 0) {
                        if (gPlayerActor.unkD4->unk09 != 0 || gPlayerActor.unkD8->unk188 != 0) {
                            func_80178704(&gPlayer.sfx[0]);
                        }
                    }
                } else if (gPlayer.sfx[0].unk04 != 0) {
                    gPlayer.sfx[0].unk04--;
                } else {
                    func_80178704(&gPlayer.sfx[0]);
                }
            } else if (gPlayerActor.unkD4->unk04 != 0x21 && gPlayerStats[10] == 0) {
                func_80178704(&gPlayer.sfx[1]);
            }
        }
    }
    if (gGameState[0].level == 0x28 || gPlayerActor.unkD4->unk04 == PLAYER_STATE_EDGE_HANG || gPlayerActor.unkD4->unk04 == PLAYER_STATE_LEDGE_GRAB) {
        gPlayerActor.unkD0->unk00 = 999999.0f;
        gPlayerActor.unk28 |= 0x10000000;
    } else {
        gPlayerActor.unk28 &= ~0x10000000;
        if (gPlayerStats[9] != 0) {
            gPlayerActor.unkD0->unk00 = 18.0f;
        } else {
            gPlayerActor.unkD0->unk00 = 10.0f;
        }
    }
    if (gPlayerActor.unkD4->unk09 != 0 ||
        (gPlayerActor.unkD8->unk000[0] != NULL && gPlayerActor.unkD8->unk000[0]->unk74 == 5)) {
        gPlayer.unk572 = 0x64;
    } else if (gPlayer.unk572 != 0) {
        gPlayer.unk572--;
    }
    if (gPlayerActor.unkD4->unk04 != PLAYER_STATE_LOCATE || gPlayer.deathTimer != 0) {
        for (i = 0; i < 2; i++) {
            if (gPlayer.thought[i] != NULL) {
                func_8014ACB4(gPlayer.thought[i]);
                jfree((void **)&gPlayer.thought[i]);
            }
        }
    }
    if (gPlayer.unk560 != 0) {
        gPlayer.unk560--;
        if (randInt(0x23) < 0xB) {
            p = func_801A9054(&gPlayerActor, 0x11, 0);
            if (p != NULL) {
                p->act.unk58.y = p->act.unk58.y + 2.0f;
                /* sp38.y is not set here: the ROM stores 0x38 and 0x40 only
                 * (0x80171EC8, 0x80171ED0) and hands the vector on.  With a
                 * store to y the function is one word long (1842). */
                sp38.x = 0.0f;
                sp38.z = -4.0f;
                vec3RotateY(&sp38, &sp38, gPlayerActor.unk78.y);
                vecXZAddTo(&p->act.unk34, &sp38);
            }
        }
    }
    if (gPlayerActor.unkD8->unk188 == 0 && !(gPlayerActor.unk28 & 0x2000) && gPlayerActor.unkD4->unk04 != PLAYER_STATE_SLIDE &&
        gPlayer.otherGlove == 0) {
        if (VEC_LEN(&gPlayer.unk4A8) == 0.0f) {
            VEC_SCALE_XZ(&gPlayerActor.unk58, 0.7);
        }
    }
    if (gPlayer.unk502 != 0) {
        if (--gPlayer.unk502 == 0) {
            gPlayerActor.unk2C = NULL;
        }
    }
    if (gPlayer.unk51C != 0) {
        gPlayer.unk51C--;
    }
    if (gPlayer.unk510 != 0) {
        if (gPlayer.unk514 == 0) {
            gPlayerActor.unkBC.x = gPlayerActor.unkBC.y = gPlayerActor.unkBC.z = D_801EEC14[gPlayer.unk510++];
        } else {
            gPlayerActor.unkBC.x = gPlayerActor.unkBC.y = gPlayerActor.unkBC.z = 0.12 - D_801EEC14[gPlayer.unk510++];
        }
        if (gPlayer.unk510 > 10) {
            gPlayer.unk510 = 0;
        }
        playerScaleSize(&gPlayerActor.unkD8->unk058[0].unk1C, 13.0f);
        gPlayerActor.unkD8->unk058[0].unk18 = gPlayerActor.unkD8->unk058[0].unk1C;
        gPlayerActor.unkCC->unk08 = gPlayerActor.unkD8->unk058[0].unk18 * 0.6;
    }
    if (gPlayer.deathTimer != 0) {
        if (((gPlayerActor.unkD8->unk18A & 1) || (gPlayerActor.unkD8->unk18A & 2)) && gPlayerActor.unkDC->unk02 == 5) {
            func_80133998(&gPlayerActor, 0x26, 0, 0, 0.0f);
        }
        gPlayerStats[PSTAT_HURT_FRAMES] = 1;
        gPlayer.fallFrames = 0;
        if (--gPlayer.deathTimer == 0) {
            playerLoseLife();
        }
        playerCompanionsUpdate();
        if (gPlayerActor.unkD8->unk000[0] != NULL && gPlayer.deathTimer < 0x46) {
            func_801B33A0(&gPlayerActor, &sp48, &i);
            gPlayerActor.unk28 |= 0x4000;
            func_8014A040(&gPlayerActor, &sp18, sp48);
            quatSlerp(&gPlayerActor.unk9C, &sp18, 0.1f, &gPlayerActor.unk9C);
        }
    }
    if (gPlayerStats[PSTAT_HURT_FRAMES] != 0) {
        gPlayerStats[PSTAT_HURT_FRAMES]--;
        if (gGameState[0].level != 0x28) {
            if (gPlayerStats[PSTAT_HURT_FRAMES] & 2) {
                gPlayerActor.unk26 = 0;
            } else {
                gPlayerActor.unk26 = 0x64;
            }
        }
    }
    if (gPlayer.inputLock != 0) {
        gPlayer.inputLock--;
    }
    if (func_8015C4C8() != 0) {
        a = &D_8029F978;
    } else if (gPlayerActor.unk2C != NULL) {
        a = gPlayerActor.unk2C;
    } else {
        a = &gPlayerActor;
    }
    if ((gPlayerActor.unkD4->unk04 != PLAYER_STATE_SLIDE || gPlayerActor.unkCC->unk00 == -1.0f) && gPlayerActor.unkD4->unk04 != 0x21 &&
        a->unkD8->unk188 == 0 &&
        (((gPlayerActor.unk28 & 0x8000) && a->unk58.y < -10.5) || a->unk58.y < -14.25)) {
        gPlayer.fallFrames++;
        if (a == &gPlayerActor && gPlayer.fallFrames > 0xF) {
            if (gPlayer.sfx[0].handle == 0) {
                func_801785E0(&gPlayer.sfx[0], 0xA0, 0x64, &a->unk34, 0x80);
            }
            if (gPlayer.otherGlove == 0) {
                func_80133998(a, 5, 1, 0, 0.0f);
                gPlayer.airJumpUsed = 1;
                gPlayerActor.unkD4->unk04 = PLAYER_STATE_AIR;
                gPlayer.gait = -1;
            }
            if (D_8028F9C8.unk1C8 == 0) {
                D_8028F9C8.unk1C8 = 1;
            }
        }
    } else if (gPlayer.deathTimer == 0) {
        gPlayer.fallFrames = 0;
        D_8028F9C8.unk1C8 = 0;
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
    if (gPlayerActor.unkD4->unk04 != PLAYER_STATE_TAKE_BALL && gPlayerActor.unkD4->unk04 != PLAYER_STATE_EDGE_HANG && gPlayerActor.unkD4->unk04 != PLAYER_STATE_EDGE_CLIMB) {
        gPlayer.unk4BC = NULL;
    }
    playerCatapultUpdate();
    func_801748D0();
    playerStateUpdate();
    playerCompanionsUpdate();
    if (gPlayerStats[19] != 0) {
        D_8029F978.unk2C = &gPlayerActor;
        D_8029F468.unk16 = 0;
        gPlayer.unk23 = 0;
        if (D_8029F468.unk1A == 0 && func_8015C4C8() != 0) {
            D_8029F978.unkD8->unk058[0].unk1C = 0.0f;
            func_801B13CC();
            playerToIdle();
        }
        if (D_8029F978.unk30 <= 0.1) {
            D_8029F978.unk34.x = -10000.0f;
            D_8029F978.unk34.y = -10000.0f;
            D_8029F978.unk34.z = -10000.0f;
        } else if (D_8029F978.unkD8->unk058[0].unk1C == 0.0f) {
            D_8029F978.unk34 = gPlayerActor.unk34;
        }
    }
    if (gPlayer.stateLock >= 1000 && gPlayer.stateLock < 2000) {
        if (gPlayerActor.unkDC->unk02 != gPlayer.stateLock - 1000 || gPlayerActor.unkDC->unk04 != 0) {
            gPlayer.stateLock = 0;
        }
    } else if (gPlayer.stateLock > 2000) {
        gPlayer.stateLock--;
    } else if (gPlayer.stateLock == 2000) {
        if (gPlayerActor.unkD8->unk188 == 1 || (gPlayerActor.unk28 & 0x1000)) {
            gPlayer.stateLock = 0;
        }
    } else if (gPlayer.stateLock != 0) {
        gPlayer.stateLock--;
    }
    if (gPlayerActor.unkD4->unk04 == PLAYER_STATE_CROUCH || gPlayerActor.unkD4->unk04 == PLAYER_STATE_CRAWL || gPlayerActor.unkD4->unk04 == 0x28 ||
        gPlayerActor.unkD4->unk04 == 0x29 || gPlayerActor.unkD4->unk04 == PLAYER_STATE_BALL || gPlayerActor.unkD4->unk04 == 5 ||
        (gPlayerActor.unk28 & 0x8000) || gPlayerActor.unkD4->unk04 == PLAYER_STATE_LOCATE) {
        gPlayerActor.unk28 |= 0x4000;
        func_80160228(&gPlayerActor, 1);
    } else {
        gPlayerActor.unk28 &= ~0x4000;
    }
    if (gPlayerActor.unkD4->unk04 == PLAYER_STATE_CROUCH || gPlayerActor.unkD4->unk04 == PLAYER_STATE_CRAWL || gPlayerActor.unkD4->unk04 == PLAYER_STATE_BALL ||
        gPlayerActor.unkD4->unk04 == 5 || (gPlayerActor.unk2C == NULL && gPlayerActor.unkD4->unk04 == 0x29)) {
        if (gPlayerActor.unkD8->unk178[0] != NULL && gPlayerActor.unkD8->unk178[0]->unk2C != NULL) {
            gPlayerActor.unk78.y = angleWrap(gPlayerActor.unk78.y + gPlayerActor.unkD8->unk178[0]->unk2C->unk38.y -
                                               gPlayerActor.unkD8->unk178[0]->unk2C->unk44.y);
            gPlayerActor.unk84.y = angleWrap(gPlayerActor.unk84.y + gPlayerActor.unkD8->unk178[0]->unk2C->unk38.y -
                                               gPlayerActor.unkD8->unk178[0]->unk2C->unk44.y);
        }
        if (gPlayerActor.unkD4->unk04 == PLAYER_STATE_CROUCH || gPlayerActor.unkD4->unk04 == PLAYER_STATE_CRAWL) {
            func_801B33A0(&gPlayerActor, &sp48, &i);
            k = gPlayerActor.unkD8->unk044[i];
        } else {
            func_801B33A0(&D_8029F978, &sp48, &i);
            k = D_8029F978.unkD8->unk044[i];
        }
        if (sp48 != NULL && sp48->unk00.y > 0.0f) {
            sp38.x = 0.0f;
            sp38.y = 0.0f;
            sp38.z = 1.0f;
            vec3RotateY(&sp38, &sp38, gPlayerActor.unk78.y);
            if (k >= 2) {
                gPlayerActor.unk84.x =
                    angleWrap(1.570796327 - acosTable(sp38.x * sp48->unk00.x + sp38.z * sp48->unk00.z));
                func_80160228(&gPlayerActor, 0);
                func_8014A040(&gPlayerActor, &D_801EEBD8, sp48);
            }
        } else {
            D_801ED3E0.w = gPlayerActor.unk78.y;
            if (k >= 2) {
                axisAngleToQuat(&D_801EEBD8, &D_801ED3E0);
                gPlayerActor.unk84.x = 0.0f;
                func_80160228(&gPlayerActor, 0);
            }
        }
        if (gPlayerActor.unkD8->unk178[0] != NULL && gPlayerActor.unkD8->unk178[0]->unk2C != NULL) {
            D_801ED3E0.w = gPlayerActor.unkD8->unk178[0]->unk2C->unk38.y - gPlayerActor.unkD8->unk178[0]->unk2C->unk44.y;
            axisAngleToQuat(&sp28, &D_801ED3E0);
            quatMul(&D_801EEBD8, &sp28, &D_801EEBD8);
        }
        quatTurnTowardLong(&gPlayerActor.unk9C, &D_801EEBD8, gPlayerActor.unkD0->unk28 * 1.5, &gPlayerActor.unk9C);
    } else {
        if (gPlayerActor.unkD4->unk04 != PLAYER_STATE_PUSH && gPlayerActor.unkD4->unk04 != 0x21 && gPlayerActor.unkD4->unk04 != 0xB &&
            gPlayerActor.unkD4->unk04 != 0x1F &&
            ((!(gPlayerActor.unk28 & 0x2000) && gPlayer.catapult == NULL) || gPlayerActor.unkD4->unk04 == PLAYER_STATE_BALL)) {
            if (gPlayerStats[10] != 0 && gPlayerActor.unkDC->unk02 == 0x3A) {
                gPlayerActor.unk84.x = 5.5f;
            } else {
                gPlayerActor.unk84.x = 0.0f;
            }
        }
        D_801EEBD8 = gPlayerActor.unk9C;
    }
    if ((gPlayerActor.unk28 & 0x8000) && (gPlayerActor.unkD4->unk04 != PLAYER_STATE_LOCATE || gPlayerActor.unkDC->unk02 == 0x32)) {
        best = 200000.0f;
        func_80160228(&gPlayerActor, 1);
        prev = gPlayer.unk4E4;
        for (i = 0; i < 4; i++) {
            if (gPlayerActor.unkD8->unk000[i] != NULL) {
                d = VDOT(&gPlayer.unk4A8, &gPlayerActor.unkD8->unk000[i]->unk00);
                if (d <= best) {
                    gPlayer.unk4E4 = gPlayerActor.unkD8->unk000[i];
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
            func_8014A040(&gPlayerActor, &sp18, gPlayer.unk4E4);
        } else {
            D_801ED3E0.w = gPlayerActor.unk78.y;
            axisAngleToQuat(&sp18, &D_801ED3E0);
        }
        quatSlerp(&gPlayerActor.unk9C, &sp18, MIN(gPlayer.unk4E8 * 0.16, 1.0), &gPlayerActor.unk9C);
        if (gPads[D_80202218].pressed[PAD_Z] != 0) {
            func_8018D39C(3);
            gPads[D_80202218].sincePressed[PAD_Z] = 6;
            gPads[D_80202218].ignore[PAD_Z] = 1;
        }
    } else if (gPlayerActor.unkD4->unk04 != 0x21 && gPlayer.otherGlove == 0 && gPlayerActor.unkD4->unk09 == 0 &&
               func_8015C4C8() == 0 && playerCanEnterState(PLAYER_STATE_BALL) == 0 &&
               (D_8029F978.unk2C != &gPlayerActor || gPlayer.unk23 != 0) && gPlayerActor.unkD8->unk000[0] != NULL) {
        if (gPlayerActor.unkCC->unk04 != NULL && gPlayerActor.unkCC->unk04->unk00.y > 0.0f) {
            found = 0;
            sp48 = gPlayerActor.unkCC->unk04;
            for (i = 0; i < 4; i++) {
                if (gPlayerActor.unkD8->unk000[i] == sp48 ||
                    (gPlayerActor.unkD8->unk000[i] != NULL &&
                     VDOT(&gPlayerActor.unkCC->unk04->unk00, &gPlayerActor.unkD8->unk000[i]->unk00) > 0.95)) {
                    found = 1;
                    break;
                }
            }
            if (found) {
                playerCheckSlide(sp48);
            }
        }
        if (gPlayerActor.unkD4->unk04 == PLAYER_STATE_AIR && gPlayerActor.unkD8->unk188 == 0 && gPlayer.contactFrames >= 3) {
            for (i = 0; i < 4; i++) {
                sp48 = gPlayerActor.unkD8->unk000[i];
                if (sp48 != NULL && sp48->unk00.y > 0.0f && VDOT(&gPlayerActor.unk58, &sp48->unk00) < 0.0f) {
                    playerCheckSlide(sp48);
                }
            }
        }
    }
    if (gGameState[0].level == 0xE) {
        /* In thousandths: 6283.185308 is 2000 pi.  The half step is added to
         * `ang` in a statement of its own ($a0 is added to in place,
         * 0x80173078); `(ang + step / 2) / step * step` is 1838/1841.  The
         * first two statements match in either order (CHOICE). */
        ang = gPlayerActor.unk84.y * 1000.0f;
        step = 6283.185308 / n;
        ang += step / 2;
        ang = ang / step * step;
        gPlayerActor.unk84.y = angleWrap((f32)ang / 1000.0);
    }
    if (gPlayer.stateLock == 0) {
        for (j = 0; j < 0x2D; j++) {
            if (gPlayerStateTable[gPlayerActor.unkD4->unk04][j] != 0 && playerCanEnterState(j) != 0 && D_801E7460 == 0) {
                playerSetState(j);
                break;
            }
        }
    }
    if (gPlayerActor.unkD8->unk188 != 0 && gPads[D_80202218].stickMag == 0.0f &&
        gPads[D_80202218].down[PAD_B] == 0 && gPads[D_80202218].down[PAD_A] == 0 &&
        gPads[D_80202218].down[PAD_Z] == 0 && gPads[D_80202218].down[PAD_R] == 0 &&
        gPads[D_80202218].down[PAD_L] == 0 && gGameState[0].unk12 == 0) {
        gPlayer.idleFrames++;
    } else {
        gPlayer.idleFrames = 0;
    }
    gPlayer.gaitPrev = gPlayer.gait;
    gPlayer.lastState = gPlayerActor.unkD4->unk04;
    if (gPlayer.contactPrev == gPlayerActor.unkD8->unk188) {
        gPlayer.contactFrames++;
    } else {
        gPlayer.contactFrames = 0;
    }
    gPlayer.contactPrev = gPlayerActor.unkD8->unk188;
    D_8029F468.unk1C = D_8029F978.unkD8->unk188;
    gPlayer.stateFrames++;
    if (gPlayerActor.unk28 & 0x8000) {
        if (gPlayerActor.unkD8->unk000[0] != NULL) {
            gPlayer.unk4EC = 0;
        } else {
            gPlayer.unk4EC++;
        }
    }
    if (D_8029F978.unk2C != &gPlayerActor) {
        if (D_8029F978.unkD8->unk188 == 0 && D_8029F978.unk58.y < -14.25 && D_8029F978.unkD8->unk000[0] == NULL) {
            D_8029F468.unk18++;
        } else {
            D_8029F468.unk18 = 0;
        }
    }
    gPlayerActor.unkD0->unk04 = 5.0f;
    gPlayerActor.unkD0->unk0C = 7.0f;
    if (gPlayerStats[9] != 0) {
        gPlayerActor.unkD0->unk04 = gPlayerActor.unkD0->unk04 * 2.8;
        gPlayerActor.unkD0->unk0C = 10.5f;
    }
    if (gPlayerStats[10] != 0) {
        gPlayerActor.unkD0->unk0C = 10.0f;
        gPlayerActor.unkD0->unk04 = gPlayerActor.unkD0->unk04 * 2.5;
    }
    if (gPlayerStats[8] != 0) {
        gPlayerActor.unkD0->unk0C = gPlayerActor.unkD0->unk0C / 3.0f;
    }
    if (gPlayerActor.unkD4->unk04 == PLAYER_STATE_SLIDE) {
        gPlayerActor.unkD0->unk0C = gPlayerActor.unkD0->unk0C * 3.0f;
    }
    if (gPlayer.unk55C & 1) {
        gPlayerActor.unkD0->unk04 = gPlayerActor.unkD0->unk04 * 2.5;
    }
    if (gPlayerActor.unkD4->unk04 == PLAYER_STATE_CRAWL) {
        if (gPlayerActor.unkDC->unk4C >= 270.0f && gPlayerActor.unkDC->unk4C <= 280.0f) {
            gPlayerActor.unkD0->unk0C = 1.0f;
        } else {
            gPlayerActor.unkD0->unk0C = gPlayerActor.unkD0->unk04 = 0.0f;
            VEC_SCALE_XZ(&gPlayerActor.unk58, 0.5);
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
void playerCatapultUpdate(void) {
    Vec3f sp18;
    Plat *o;

    if (gPlayerActor.unk28 & 0x2000) {
        if ((gPlayerActor.unkD8->unk188 != 0 && gPlayerActor.unkD4->unk04 != PLAYER_STATE_BALL) ||
            (gPlayerActor.unkD4->unk04 == PLAYER_STATE_BALL && D_8029F978.unkD8->unk188 != 0)) {
            gPlayerActor.unk28 &= ~0x01002000;
            if (gPlayerActor.unkD4->unk04 == PLAYER_STATE_BALL) {
                D_8029F978.unk28 &= ~0x01000000;
            }
        } else {
            gPlayerActor.unk28 |= 0x10;
            gPlayerActor.unk70 = D_8028FBCC;
            playerLockInput(2);
        }
    }
    if (gPlayer.catapult != NULL) {
        o = gPlayer.catapult;
        gPlayerActor.unk70 = D_8028FBCC;
        if (o->unk50->unk18 > 0) {
            sp18 = o->unk50->unk00;
            if (o->unk2C != NULL) {
                vec3RotateY(&sp18, &sp18, o->unk2C->unk38.y);
            }
            VADD(&sp18, &o->act.unk34, &sp18);
            if (gPlayerActor.unkD4->unk04 == PLAYER_STATE_BALL) {
                vecXZCombine(&D_8029F978.unk34, &D_8029F978.unk34, 0.8f, &sp18, 0.2f);
            } else {
                vecXZCombine(&gPlayerActor.unk34, &gPlayerActor.unk34, 0.8f, &sp18, 0.2f);
            }
            o->unk50->unk18--;
            if (o->unk50->unk18 == 0 && gPlayerActor.unkD8->unk178[0] == o && o->unk50->unk1A == 0) {
                if (gPlayerActor.unkD4->unk04 != PLAYER_STATE_BALL) {
                    gPlayerActor.unk84.x = 1.5707964f;
                }
                gPlayerActor.unkD8->unk178[0]->unk2C->unk50.x = -o->unk50->unk1C;
                o->unk50->unk1A = o->unk50->unk20;
            }
            if (gPlayerActor.unkD4->unk04 == PLAYER_STATE_BALL) {
                vecXZCopy(&D_8029F978.unk58, &D_801ED3C4);
                func_801B182C();
            } else {
                vecXZCopy(&gPlayerActor.unk58, &D_801ED3C4);
            }
        }
        if (o->unk50->unk1A > 0) {
            if (--o->unk50->unk1A == 0) {
                o->unk2C->unk50.x = -o->unk2C->unk50.x / 4.0f;
                o->unk50->unk1A = -1;
                gPlayerActor.unk28 = (gPlayerActor.unk28 | 0x2000) & ~0x10;
                if (gPlayerActor.unkD4->unk04 == PLAYER_STATE_BALL) {
                    D_8029F978.unk58 = D_801ED3C4;
                    func_80160B6C(&gPlayerActor, &D_8029F978, o->unk50->unk0C, 100000.0f);
                    D_8029F978.unk58.y = o->unk50->unk10;
                    D_8029F978.unk28 |= 0x01000000;
                } else {
                    gPlayerActor.unk58 = D_801ED3C4;
                    playerSetState(PLAYER_STATE_AIR);
                    func_8016049C(&gPlayerActor, gPlayer.catapult->unk50->unk0C, 100000.0f);
                    gPlayerActor.unk58.y = o->unk50->unk10;
                    gPlayerActor.unk70 = D_8028FBCC;
                    gPlayerActor.unk28 |= 0x01000000;
                }
            }
        } else if (o->unk50->unk1A != 0) {
            if (--o->unk50->unk1A == (1 - o->unk50->unk20) * 4) {
                gPlayer.catapult = NULL;
                o->unk2C->unk50.x = 0.0f;
                o->unk2C->unk38.x = 0.0f;
                o->unk50->unk1A = 0;
            }
        }
    }
    if (gPlayerActor.unkD8->unk178[0] != NULL && gPlayerActor.unkD8->unk178[0]->unk50 != NULL &&
        gPlayerActor.unkD8->unk178[0]->unk50->unk14 != 0 &&
        gPlayerActor.unkD8->unk178[0]->unk50->unk18 == 0 && gPlayerActor.unkD8->unk178[0]->unk50->unk1A == 0) {
        sp18 = gPlayerActor.unkD8->unk178[0]->unk50->unk00;
        if (gPlayerActor.unkD8->unk178[0]->unk2C != NULL) {
            vec3RotateY(&sp18, &sp18, gPlayerActor.unkD8->unk178[0]->unk2C->unk38.y);
        }
        VADD(&sp18, &gPlayerActor.unkD8->unk178[0]->act.unk34, &sp18);
        if ((gPlayerActor.unkD4->unk04 == PLAYER_STATE_BALL && vec3DistSq(&D_8029F978.unkD8->unk010[0], &sp18) < 100.0f) ||
            (gPlayerActor.unkD4->unk04 != PLAYER_STATE_BALL && vec3Dist(&gPlayerActor.unkD8->unk010[0], &sp18) < 10.0f)) {
            if (gPlayerActor.unkD4->unk04 == PLAYER_STATE_BALL) {
                vecXZCopy(&D_8029F978.unk58, &D_801ED3C4);
                func_801B1E48();
                D_8029F978.unkAC.w = 0.0f;
            } else {
                playerToIdle();
                vecXZCopy(&gPlayerActor.unk58, &D_801ED3C4);
            }
            debugPrint(sprintf(gDebugBuf, "catapult activated\n"));
            gPlayer.catapult = gPlayerActor.unkD8->unk178[0];
            gPlayer.catapult->unk50->unk18 = 10;
            gPlayer.catapult->unk50->unk16 = 0;
            gPlayer.stateLock = gPlayer.catapult->unk50->unk20 + 0xB;
            playerLockInput(gPlayer.stateLock);
            gPlayerActor.unk84.y = angleWrap(gPlayerActor.unkD8->unk178[0]->unk2C->unk38.y + 3.141592654);
        }
    }
}

/* Raises gPlayer.inputLock to at least arg0, in game modes 4 and 5 only.
 * The parameter is s16: the compare narrows it (sll/sra 16) and the store
 * writes the register as it came.  unk1C is a member: the ROM forms its
 * address once and reads and writes 0($a1); as a global of its own both
 * references are absolute (notes/nearmiss had this at 4/16 for want of the
 * object, which playerInit gives).
 * Non-static __inline: func_80173F6C has a copy with 0x14 substituted. */
__inline void playerLockInput(s16 arg0) {
    if (gGameState[0].mode == 4 || gGameState[0].mode == 5) {
        if (gPlayer.inputLock < arg0) {
            gPlayer.inputLock = arg0;
        }
    }
}

/* Whether the player and actor `a` are on opposite sides of an edge of plane
 * `pl`, in plan (x and z only).  Edges whose unk58 is -1 are not tested.  At
 * the first edge that separates them the player is turned to face along it,
 * gPlayerEdgePoint gets the point of the edge between its two corners in the ratio
 * of the player's distances to them, and the answer is 1.
 * sp18 is the edge turned a quarter (x = -dz, z = dx); sp28 is used three
 * times.  The skipped edge is a `continue`: with the body inside
 * `if (pl->unk58[i] != -1.0f)` the first branch is a plain `bc1t` with an
 * empty slot where the ROM has `bc1tl` and the loop's first increment in it
 * (144 words for 145).  d1 and d2 serve both the dot products and the two
 * lengths ($f20 and $f6 throughout). */
s32 playerFindEdge(Actor *a, Plane *pl) {
    Vec3f sp18;
    Vec3f sp28;
    f32 d1;
    f32 d2;
    s32 i;
    s32 j;

    for (i = 0; i < 3; i++) {
        if (pl->unk58[i] == -1.0f) {
            continue;
        }
        j = (i + 1) % 3;
        sp18.x = -pl->unk10[i].z + pl->unk10[j].z;
        sp18.z = pl->unk10[i].x - pl->unk10[j].x;
        sp28.x = gPlayerActor.unk34.x - pl->unk10[j].x;
        sp28.z = gPlayerActor.unk34.z - pl->unk10[j].z;
        d1 = sp28.x * sp18.x + sp28.z * sp18.z;
        sp28.x = a->unk34.x - pl->unk10[j].x;
        sp28.z = a->unk34.z - pl->unk10[j].z;
        d2 = sp28.x * sp18.x + sp28.z * sp18.z;
        if (d1 * d2 < 0.0f) {
            gPlayerActor.unk78.y = gPlayerActor.unk84.y = angleWrap(atan2Table(sp18.x, sp18.z));
            vecXZSub(&sp18, &gPlayerActor.unk34, &pl->unk10[i]);
            vecXZSub(&sp28, &gPlayerActor.unk34, &pl->unk10[j]);
            d1 = VEC_LEN_XZ(&sp18);
            d2 = VEC_LEN_XZ(&sp28);
            vec3Combine(&gPlayerEdgePoint, &pl->unk10[i], d2 / (d1 + d2), &pl->unk10[j], d1 / (d1 + d2));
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
void func_80173F6C(s16 arg0) {
    gPlayerActor.unk58 = D_801ED3C4;
    gPlayer.unk16 = 0;
    gPlayer.ridden = NULL;
    gPlayer.rideOffset = D_801ED3C4;
    playerSetState(PLAYER_STATE_AIR);
    playerLockInput(0x14);
    gPlayer.unk502 = arg0;
    if (D_8028F9C8.unk12C == 0) {
        D_8028F9C8.unk100 = &gPlayerActor.unk34;
        D_8028F9C8.unk108 = &gPlayerActor.unk58;
    }
}

/* The player is hurt (arg0 says how: 2 knocked back, 3 burnt, anything else
 * plain).  Holding is cancelled, state 0x1C, the fifteen counters from
 * gPlayerStats[5] capped at 0x28; then, unless already invulnerable
 * (gPlayer.deathTimer), level 0x28 goes to the continue screen and every other
 * level gets the hurt animation and sound for arg0 and 0x50 frames of
 * invulnerability.
 * arg0 is s16 (sll/sra 16 at 0x80174188; src/code_801B7B40.c declares it
 * s32 and passes a constant).  The max-update of unk1C in modes 4 and 5 is
 * playerLockInput(0x3C) open-coded, as in func_80173F6C.  The three ways are a
 * switch with the sound's call written in each: the ROM has the three
 * `jal func_80178134` apart and the first arm's play-or-stop ahead of it. */
void playerDie(s16 arg0) {
    s32 i;

    gPlayerStats[PSTAT_HEALTH] = 0;
    func_8018D39C(6);
    if (gPlayer.ridden != NULL) {
        func_801964B0();
    }
    if (gControlMode == 0) {
        lookViewExit();
    }
    gPlayerActor.unk28 = (gPlayerActor.unk28 & ~8) | 0x11;
    gPlayerActor.unkD4->unk04 = PLAYER_STATE_HURT;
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
            playerScaleSize(&gPlayerActor.unkD8->unk058[0].unk1C, 13.0f);
            playerLockInput(0x3C);
            switch (arg0) {
            case 2:
                if (gPlayerActor.unkD8->unk18A != 0) {
                    if (gPlayer.sfx[0].handle != 0) {
                        func_80178704(&gPlayer.sfx[0]);
                    }
                    func_80178134(randInt(3) + 0x111, &gPlayerActor.unk34, 0x64, 0x80);
                    if (gPlayer.otherGlove == 0) {
                        func_80133998(&gPlayerActor, 0x26, 0, 0, 0.5f);
                    }
                } else {
                    if (gPlayer.sfx[0].handle == 0) {
                        func_801785E0(&gPlayer.sfx[0], 0xA0, 0x64, &gPlayerActor.unk34, 0x80);
                    }
                    func_80133998(&gPlayerActor, 5, 1, 0, 0.0f);
                    gPlayerActor.unkD4->unk04 = PLAYER_STATE_AIR;
                    gPlayer.airJumpUsed = 1;
                    gPlayer.gait = -1;
                    if (D_8028F9C8.unk1C8 == 0) {
                        D_8028F9C8.unk1C8 = 1;
                    }
                }
                break;
            case 3:
                func_80178134(randInt(3) + 0x111, &gPlayerActor.unk34, 0x64, 0x80);
                func_80133998(&gPlayerActor, 0x14, 0, 0, 0.0f);
                gPlayerActor.unk28 &= ~0x100;
                break;
            default:
                func_80178134(randInt(3) + 0x111, &gPlayerActor.unk34, 0x64, 0x80);
                func_80133998(&gPlayerActor, 0x28, 0, 0, 0.6f);
                break;
            }
            gPlayer.deathTimer = 0x50;
            if (D_8029F468.unk00 != 0) {
                D_8029F468.unk00 = 0x51;
            }
            gPlayer.stateLock = 0x50;
        }
    }
}

/* The player takes arg1 points of damage (1 if 0 is passed; a negative
 * amount empties the meter) from a hit of kind arg0.  Nothing happens while
 * paused (gControlMode == 2), invulnerable (gPlayer.deathTimer) or still in the
 * last hit's pause (gPlayerStats[PSTAT_HURT_FRAMES]).  The other glove is lost in place of
 * health.  Whatever is held is let go; with nothing left it is
 * playerDie(arg0); otherwise a sound, 0x3C frames of pause, state 0x1C,
 * an upward speed of 9 and a push of 13: kind 1 away from gPlayer.unk4C0
 * (taken relative to the platform unk4CC if there is one), kind 0 straight
 * back.
 * What the ROM decided:
 *  - arg0 is s32 and arg1 s16: arg0 is compared as it comes and narrowed
 *    only where it is passed on (0x8017443C), arg1 is narrowed at each use.
 *    src/code_801A8E30.c and src/code_801B7B40.c declare both s32 and pass
 *    constants;
 *  - `dmg` is a copy of arg1 ($s1 beside $s0) and `push` a variable set to
 *    13 at the top ($f20, loaded at 0x801743E4 ahead of the first test) and
 *    negated in each arm;
 *  - the switch has a third case with no code of its own, at 2 or above:
 *    the dispatch is `beq 1` / `slti 2` / `beql 0` (0x80174660), the tree
 *    cc1 builds for three values.  With cases 1 and 0 alone it is
 *    `beql 0` / `bne 1` and the function is 249 words for 253.  Which value
 *    the third case names the ROM cannot say; 2 is the next kind
 *    playerDie knows;
 *  - the max-update of unk1C is playerLockInput(0x14) open-coded once more. */
void playerDamage(s32 arg0, s16 arg1) {
    Vec3f sp10;
    s16 dmg = arg1;
    f32 push = 13.0f;

    func_8018D39C(6);
    if (gControlMode == 2) {
        return;
    }
    if (gPlayer.deathTimer != 0) {
        return;
    }
    if (gPlayerStats[PSTAT_HURT_FRAMES] != 0) {
        return;
    }
    if (arg1 == 0) {
        dmg = 1;
    }
    if (gPlayer.otherGlove != 0) {
        playerRestoreGlove();
        playerDie(arg0);
        gPlayer.deathTimer = 1;
        D_8029F468.unk00 = 0;
        return;
    }
    playerScaleSize(&gPlayerActor.unkD8->unk058[0].unk1C, push);
    gPlayerActor.unk70 = D_8028FBCC;
    if (dmg >= 0) {
        if (!(D_80297BEC & 0x40)) {
            gPlayerStats[PSTAT_HEALTH] -= dmg;
        }
    } else {
        gPlayerStats[PSTAT_HEALTH] = 0;
    }
    playerLockInput(0x14);
    if (func_8015C4C8() == 1) {
        playerSetState(9);
        gPlayerActor.unk58 = D_801ED3C4;
        gPlayerActor.unk28 |= 0x18;
    }
    if (gPlayerActor.unkD4->unk04 == PLAYER_STATE_RIDE || gPlayerActor.unkD4->unk04 == 0x28) {
        playerLetGoRide();
    }
    if (gPlayerActor.unkD4->unk04 == PLAYER_STATE_ON_BALL) {
        playerLetGo();
    }
    if (gPlayerStats[PSTAT_HEALTH] <= 0) {
        if (gGameState[0].level == 0x28) {
            gPlayerStats[PSTAT_HURT_FRAMES] = 5;
        }
        playerDie(arg0);
        return;
    }
    D_80284DF0 = 0x800;
    func_80178134(randInt(4) + 0x105, &gPlayerActor.unk34, 0x8C, 0x80);
    if (gGameState[0].level == 0x28) {
        gPlayerStats[PSTAT_HURT_FRAMES] = 5;
        return;
    }
    gPlayerStats[PSTAT_HURT_FRAMES] = 0x3C;
    playerSetState(PLAYER_STATE_HURT);
    gPlayerActor.unk58.y = 9.0f;
    switch (arg0) {
    case 1:
        if (gPlayer.unk4CC == NULL) {
            vecXZSub(&sp10, &gPlayerActor.unk34, &gPlayer.unk4C0);
        } else {
            vecXZSub(&sp10, &gPlayerActor.unk34, &gPlayer.unk4CC->act.unk34);
            vecXZAdd(&sp10, &sp10, &gPlayer.unk4C0);
        }
        vecXZNormalize(&sp10);
        push = -push;
        sp10.x *= push;
        sp10.z *= push;
        if (VEC_LEN_XZ(&sp10) != 0.0f) {
            vecXZSub(&gPlayerActor.unk58, &gPlayerActor.unk58, &sp10);
        } else {
            func_8016049C(&gPlayerActor, push, gPlayerActor.unkD0->unk08);
        }
        break;
    case 0:
        push = -push;
        func_8016049C(&gPlayerActor, push, gPlayerActor.unkD0->unk08);
        break;
    case 2:
        break;
    }
}

/* The end of a death: playerUpdate calls it when gPlayer.deathTimer runs out
 * (playerDie at once on level 0x28).  If func_80128F0C() says so the health
 * is refilled and the level left with exit reason 5; otherwise a life is
 * taken (the HUD call, then the decrement, unless D_80297BEC & 8), at -1
 * lives D_801E7470 and D_801EC7D2 are set, and the health is refilled.
 * Off level 0x28 a zero unk508->unk54->unk02 is set to 0x41.
 * The decrement and its test are two statements: the ROM forms &gPlayerStats[PSTAT_LIVES]
 * once for the pair (0x8017481C) and reads the element again, absolutely,
 * for the test behind the join (0x80174850).  `if (--gPlayerStats[PSTAT_LIVES] == -1)`
 * is one word short (76 for 77). */
void playerLoseLife(void) {
    if (func_80128F0C() != 0) {
        gPlayerStats[PSTAT_HEALTH] = 3;
        levelExitRequest(5, 1, 0);
        return;
    }
    if (!(D_80297BEC & 8)) {
        func_8014E9F4(D_8028F714, D_8028F718, -4.0f, 12.0f, 1, 1);
        gPlayerStats[PSTAT_LIVES]--;
        if (gPlayerStats[PSTAT_LIVES] == -1) {
            D_801E7470 = 1;
            D_801EC7D2 = 1;
        }
    }
    if (gPlayerStats[PSTAT_LIVES] != -1) {
        gPlayerStats[PSTAT_HEALTH] = 3;
    }
    if (gGameState[0].level != 0x28 && gPlayer.unk508 != NULL && gPlayer.unk508->unk54->unk02 == 0) {
        gPlayer.unk508->unk54->unk02 = 0x41;
    }
    if (gControlMode == 0) {
        lookViewExit();
    }
}

/* What the platform under the player drives.  If the first thing the player
 * stands on (unkD8->unk178[0]) has a path whose unk50 is -1 or -2: when it
 * also has a gear with an id list, every platform with that id
 * (func_8017DBD8 walks the list at D_802904D4) gets the gear's vector as its
 * velocity, plus its own gear's unk34; otherwise, in state 0x12, the path is
 * started (unk50 = 1) and, if it was at -1, the platform's flags get 2 and
 * lose 0x800.  Failing all that the same velocity pass is made for the
 * second thing stood on, if its path is at -1.
 * Everything is read through gPlayerActor.unkD8 each time; the ROM reloads the
 * chain after every call and at every join.  The gear's id list is an array:
 * the test at 0x80174918 is of its address (`addiu $v0,$v1,0xC` / `beqz`). */
void func_801748D0(void) {
    Plat *q;

    if (gPlayerActor.unkD8->unk178[0] != NULL && gPlayerActor.unkD8->unk178[0]->unk38 != NULL &&
        (gPlayerActor.unkD8->unk178[0]->unk38->unk50 == -1 || gPlayerActor.unkD8->unk178[0]->unk38->unk50 == -2)) {
        if (gPlayerActor.unkD8->unk178[0]->unk34 != NULL && gPlayerActor.unkD8->unk178[0]->unk34->unk0C != NULL) {
            for (q = func_8017DBD8(&D_802904D4, gPlayerActor.unkD8->unk178[0]->unk34->unk0C[0]); q != NULL;
                 q = func_8017DBD8(q, gPlayerActor.unkD8->unk178[0]->unk34->unk0C[0])) {
                q->act.unk58 = gPlayerActor.unkD8->unk178[0]->unk34->unk00;
                if (q->unk34 != NULL) {
                    q->act.unk58.x += q->unk34->unk34.x;
                    q->act.unk58.y += q->unk34->unk34.y;
                    q->act.unk58.z += q->unk34->unk34.z;
                }
            }
        } else if (gPlayerActor.unkD4->unk04 == PLAYER_STATE_POUND) {
            if (gPlayerActor.unkD8->unk178[0]->unk38->unk50 == -1) {
                gPlayerActor.unkD8->unk178[0]->unk78 |= 2;
                gPlayerActor.unkD8->unk178[0]->unk78 &= ~0x800;
            }
            gPlayerActor.unkD8->unk178[0]->unk38->unk50 = 1;
        }
    } else if (gPlayerActor.unkD8->unk178[1] != NULL && gPlayerActor.unkD8->unk178[1]->unk38 != NULL &&
               gPlayerActor.unkD8->unk178[1]->unk38->unk50 == -1 &&
               gPlayerActor.unkD8->unk178[1]->unk34 != NULL && gPlayerActor.unkD8->unk178[1]->unk34->unk0C != NULL) {
        for (q = func_8017DBD8(&D_802904D4, gPlayerActor.unkD8->unk178[1]->unk34->unk0C[0]); q != NULL;
             q = func_8017DBD8(q, gPlayerActor.unkD8->unk178[1]->unk34->unk0C[0])) {
            q->act.unk58 = gPlayerActor.unkD8->unk178[1]->unk34->unk00;
            if (q->unk34 != NULL) {
                q->act.unk58.x += q->unk34->unk34.x;
                q->act.unk58.y += q->unk34->unk34.y;
                q->act.unk58.z += q->unk34->unk34.z;
            }
        }
    }
}

/* Whether the player can reach the ball from where it is: not while someone
 * else holds the ball, not while D_8029F468 says the player is busy (unk00,
 * unk1E 1 or 5), not with flag 0x8000, and for a ball flagged 0x200000 only
 * while it is free and the player is not in position 3.  Then either the
 * two are within their radii plus 2.5 * a (after 0x32 frames of unk1A), or
 * the ball is in the air, falling, more than b above the player and within
 * a of it in plan.  a and b are 0x1E and 0 in state 0x1F, 0x14 and 0x14
 * otherwise.  The `addiu $s0,$zero,0x14` in the slot of the state test is the
 * else arm's first statement, taken by reorg. */
s32 playerBallInReach(void) {
    s32 a;
    s32 b;

    if (D_8029F978.unk2C != NULL && D_8029F978.unk2C != &gPlayerActor) {
        return 0;
    }
    if (D_8029F468.unk00 != 0) {
        return 0;
    }
    if (D_8029F468.unk1E == 1 || D_8029F468.unk1E == 5) {
        return 0;
    }
    if (gPlayerActor.unk28 & 0x8000) {
        return 0;
    }
    if (D_8029F978.unk28 & 0x200000) {
        if (D_8029F978.unkD4->unk09 != 0) {
            return 0;
        }
        if (gPlayerActor.unkD4->unk09 == 3) {
            return 0;
        }
    }
    if (gPlayerActor.unkD4->unk04 == 0x1F) {
        a = 0x1E;
        b = 0;
    } else {
        a = 0x14;
        b = 0x14;
    }
    if (D_8029F468.unk1A >= 0x32) {
        if (vec3Dist(&gPlayerActor.unk34, &D_8029F978.unk34) < D_8029F978.unk30 + gPlayerActor.unk30 + a * 2.5) {
            return 1;
        }
    }
    if (D_8029F978.unkD8->unk188 != 0) {
        return 0;
    }
    if (D_8029F978.unk58.y < 0.0f) {
        if (D_8029F978.unk34.y - gPlayerActor.unk34.y > b) {
            if (vecXZDist(&gPlayerActor.unk34, &D_8029F978.unk34) < a) {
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
 *  - sp40 is set x, y, z with the call in y's right-hand side: x is stored
 *    in the call's slot, and the 0.0f passed as the phase and the z stored
 *    behind the call are one register ($f20).  With z ahead of the call cc1
 *    stores it and passes the slot's value back (391/399 LCS);
 *  - the first helper's shrink is MAX(0.0, x - 0.008) per axis, a double
 *    compare with each arm narrowed by itself (c.lt.d against two mtc1
 *    zeroes, 0x80174EAC); the second's is the plain difference;
 *  - func_801AE2E8 is called with FOUR arguments here: `addiu $a3,$a3,-0x3E8`
 *    (unk20 - 1000) at 0x80174FB4 and 0x80175178, as its definition in
 *    src/code_801A8E30.c declares (functions.h);
 *  - sp10's vector part is copied from sp40 a float at a time
 *    (0x8017530C..0x80175328): a Quat's members from a Vec3f's. */
void playerCompanionsUpdate(void) {
    Quat sp10;
    Quat sp20;
    Quat sp30;
    Vec3f sp40;
    Actor *t;

    if (gPlayer.unk1F8.unkC8 != NULL) {
        sp40.x = 20.0f;
        sp40.y = sineWave(D_801EF464, 0.0f, D_802004E0) * 5.0f + 3.0f;
        sp40.z = 0.0f;
        vec3RotateY(&sp40, &sp40, -gPlayer.unk1F8.unk78.y);
        VADD(&gPlayer.unk1F8.unk34, &gPlayerActor.unk34, &sp40);
        gPlayer.unk1F8.unk78.y = angleWrap(gPlayer.unk1F8.unk78.y + 0.3);
        func_8015C350(&gPlayer.unk1F8.unk9C, &gPlayer.unk1F8.unk78.x);
        if (D_8028F1FC[gPlayer.unk1F8.unk20] < 0x19) {
            gPlayer.unk1F8.unkBC.x = MAX(0.0, gPlayer.unk1F8.unkBC.x - 0.008);
            gPlayer.unk1F8.unkBC.y = MAX(0.0, gPlayer.unk1F8.unkBC.y - 0.008);
            gPlayer.unk1F8.unkBC.z = MAX(0.0, gPlayer.unk1F8.unkBC.z - 0.008);
        }
        if (D_8028F1FC[gPlayer.unk1F8.unk20] >= 0x10 && !(D_802004E0 & 1)) {
            sp40.x = sp40.z = 0.0f;
            sp40.y = 5.0f;
            func_801AE2E8(6, &gPlayer.unk1F8.unk34, &sp40, gPlayer.unk1F8.unk20 - 0x3E8);
        }
    }
    if (gPlayer.unk2DC.unkC8 != NULL) {
        sp40.x = 20.0f;
        sp40.y = sineWave(D_801EF464, 0.0f, D_802004E0) * 5.0f + 3.0f;
        sp40.z = 0.0f;
        vec3RotateY(&sp40, &sp40, -gPlayer.unk2DC.unk78.y);
        VADD(&gPlayer.unk2DC.unk34, &gPlayerActor.unk34, &sp40);
        gPlayer.unk2DC.unk78.y = angleWrap(gPlayer.unk2DC.unk78.y - 0.3);
        func_8015C350(&gPlayer.unk2DC.unk9C, &gPlayer.unk2DC.unk78.x);
        if (D_8028F1FC[gPlayer.unk2DC.unk20] < 0x1E) {
            gPlayer.unk2DC.unkBC.x = gPlayer.unk2DC.unkBC.x - 0.01;
            gPlayer.unk2DC.unkBC.y = gPlayer.unk2DC.unkBC.y - 0.01;
            gPlayer.unk2DC.unkBC.z = gPlayer.unk2DC.unkBC.z - 0.01;
        }
        if (D_8028F1FC[gPlayer.unk2DC.unk20] >= 0x10 && !(D_802004E0 & 1)) {
            sp40.x = sp40.z = 0.0f;
            sp40.y = 5.0f;
            func_801AE2E8(6, &gPlayer.unk2DC.unk34, &sp40, gPlayer.unk2DC.unk20 - 0x3E8);
        }
    }
    if (gPlayer.unk3C0.unkC8 != NULL) {
        t = gPlayer.unk3C0.unk2C;
        sp40.x = 0.0f;
        if (t == &gPlayerActor) {
            sp40.y = 1.0f;
            sp40.z = -0.13636364f;
        } else {
            sp40.y = -0.9f;
            sp40.z = -0.45f;
        }
        vec3RotateAxis(&sp40, &sp40, t->unk78.x, 0);
        vec3RotateY(&sp40, &sp40, t->unk78.y);
        vec3AddScaled(&gPlayer.unk3C0.unk34, &t->unk34, &sp40, -22.0f);
        gPlayer.unk3C0.unk78.y = angleWrap(gPlayer.unk3C0.unk78.y - gPlayer.unk50C);
        sp10.xyz.x = 1.0f;
        sp10.xyz.y = 0.0f;
        sp10.xyz.z = 0.0f;
        if (t == &gPlayerActor) {
            sp10.w = gPlayerActor.unk78.x + 3.141592654;
        } else {
            sp10.w = t->unk78.x;
        }
        axisAngleToQuat(&sp20, &sp10);
        D_801ED3E0.w = t->unk78.y;
        axisAngleToQuat(&sp10, &D_801ED3E0);
        quatMul(&sp30, &sp10, &sp20);
        sp40.x = 0.0f;
        sp40.z = 0.0f;
        sp40.y = 1.0f;
        vec3RotateAxis(&sp40, &sp40, t->unk78.x, 0);
        vec3RotateY(&sp40, &sp40, t->unk78.y);
        sp10.xyz.x = sp40.x;
        sp10.xyz.y = sp40.y;
        sp10.xyz.z = sp40.z;
        sp10.w = gPlayer.unk3C0.unk78.y - t->unk78.y;
        axisAngleToQuat(&sp20, &sp10);
        quatMul(&gPlayer.unk3C0.unk9C, &sp20, &sp30);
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
            s = gPlayerActor.unkBC.x;
            if (s == 0.0f) {
                s = D_801EEC3C;
            }
            *a = *a * (s / 0.05);
        }
    }
}

/* Throws `a` with the player's velocity: a push of 5.25 scaled by the ratio
 * of the two masses (unkD0->unk00), and twice that as upward speed.
 * The constant is in the variable before the ratio is multiplied into it
 * (`lwc1 $f20` then `mul.s $f20,$f0,$f20`, 0x80175470): written as one
 * expression, in either operand order, or with the ratio assigned first, the
 * quotient takes $f20 and the constant $f0 (36/41, five spellings). */
void func_8017541C(Actor *a) {
    f32 f = 5.25f;

    a->unk58 = gPlayerActor.unk58;
    f *= gPlayerActor.unkD0->unk00 / a->unkD0->unk00;
    func_80160B6C(&gPlayerActor, a, f, a->unkD0->unk08);
    a->unk58.y = f * 2.0f;
    func_80160728(a, a->unkD0->unk08);
}

/* Drops `a` with the player's velocity: the same mass ratio as
 * func_8017541C, here in double, 5.25 of it upward and 14 as the push.
 * Both products are computed before the store to unk58.y (one load of each
 * mass serves both), so they are two locals. */
void func_801754C0(Actor *a) {
    f32 y;
    f32 s;

    a->unk58 = gPlayerActor.unk58;
    y = gPlayerActor.unkD0->unk00 * 5.25 / a->unkD0->unk00;
    s = gPlayerActor.unkD0->unk00 * 14.0 / a->unkD0->unk00;
    a->unk58.y = y;
    func_80160B6C(&gPlayerActor, a, s, a->unkD0->unk08);
}

/* Makes the ball's stand-in (particle kind 0xD at the ball) and keeps it in
 * gPlayer.unk518: the ball's ActBeh copied whole, its flags (plus 0x80
 * when D_801EF468 is set, minus 8, plus 0x40000000), the player as owner,
 * the ball's radius pair and unk70, and one of two colours by the player's
 * state.
 * The pointer is a member and is read again from memory after every store
 * made through it.  The flags are an if/else: as a conditional expression
 * the two arms share one store and the function is six words short. */
void func_80175560(void) {
    gPlayer.unk518 = func_801B66D4(0xD, &D_8029F978.unk34, &D_801ED3C4, 0, 0);
    if (gPlayer.unk518 != NULL) {
        *gPlayer.unk518->act.unkD0 = *D_8029F978.unkD0;
        if (D_801EF468 != 0) {
            gPlayer.unk518->act.unk28 = D_8029F978.unk28 | 0x80;
        } else {
            gPlayer.unk518->act.unk28 = D_8029F978.unk28;
        }
        gPlayer.unk518->act.unk28 &= ~8;
        gPlayer.unk518->act.unk28 |= 0x40000000;
        gPlayer.unk518->act.unk2C = &gPlayerActor;
        gPlayer.unk518->act.unkD8->unk058[0].unk18 = D_8029F978.unkD8->unk058[0].unk18;
        gPlayer.unk518->act.unkD8->unk058[0].unk1C = D_8029F978.unkD8->unk058[0].unk1C;
        gPlayer.unk518->act.unk70 = D_8029F978.unk70;
        if (gPlayerActor.unkD4->unk04 == 0xB) {
            gPlayer.unk518->unkE8.unk1D = D_801EF46C;
            gPlayer.unk518->unkE8.unk1E = D_801EF46D;
            gPlayer.unk518->unkE8.unk1F = D_801EF46E;
        } else {
            gPlayer.unk518->unkE8.unk1D = D_801EF46F;
            gPlayer.unk518->unkE8.unk1E = D_801EF470;
            gPlayer.unk518->unkE8.unk1F = D_801EF471;
        }
    }
}

/* The player has come down on plane `pl`: on a surface kind that allows it
 * (unk10 >= 1) and a slope flatter than 1 - 0.25 / unk18, either state 0x23
 * is confirmed (gPlayer.stateLock = 1) or it is entered, with unk570 and
 * unk530 recording how steep the plane is.
 * sp10 (position minus the position before, 0x801757A0..0x801757CC) is
 * computed and stored and nothing reads it; the three stores are the ROM's.
 * The last test is written `y > D_801EF474`: the plane's y is loaded first
 * (0x80175884); with the operands the other way round the two loads swap
 * (93/97). */
void playerCheckSlide(Plane *pl) {
    Vec3f sp10;

    if (D_801ED74C[pl->unk74].unk10 < 1.0f) {
        return;
    }
    VSUB(&sp10, &gPlayerActor.unk34, &gPlayerActor.unk40);
    if (pl->unk00.y <= (f32)(1.0 - 0.25 / D_801ED74C[pl->unk74].unk18)) {
        if (gPlayerActor.unkD4->unk04 == PLAYER_STATE_SLIDE) {
            gPlayer.stateLock = 1;
        } else {
            if (pl->unk00.y <= D_801EF474 / D_801ED74C[pl->unk74].unk18) {
                gPlayer.unk570 = 0;
            } else {
                gPlayer.unk570 = 1;
            }
            if (pl->unk00.y > D_801EF474) {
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
 * on level 0x13), shadow, flags.  With arg0 set the object at gPlayer is
 * started over as well: the whole of it zeroed (0x5AC bytes; this call is
 * what gives the object its base and size, see Player) and its two embedded
 * actors made again.  On level 0x28 the player is the robot instead: the
 * behaviour D_801EE4D0, radius 180, state 0x29, and four of its model's
 * parts ("bot_foot_R" ...) tied to collision records 1..4.
 * What the ROM decided:
 *  - `sp10` is the sprintf buffer, sixteen bytes by the frame (0x10..0x1F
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
 *    $f20: cse carries the register down the fall-through of `arg0 != 0`. */
void playerInit(s32 arg0) {
    char sp10[16];

    D_801EEBD8 = D_801ED3D0;
    gPlayerActor.unk20 = 1;
    gPlayerBlur = NULL;
    gRideBlur = NULL;
    sprintf(sp10, "white.bmp");
    func_8014FCF8((void **)&gGloveTex[0], crcString(sp10), 1);
    sprintf(sp10, "whitered.bmp");
    func_8014FCF8((void **)&gGloveTex[1], crcString(sp10), 1);
    memZero((u8 *)gPlayerActor.unkD0, 0x50);
    gPlayerActor.unk70 = 0.6f;
    gPlayerActor.unkD0->unk2C = 1.0f;
    gPlayerActor.unkD0->unk1C = 0.8f;
    gPlayerActor.unkD0->unk4C = 10.0f;
    D_8028FBCC = 0.6f;
    gPlayerActor.unkD0->unk24[1] = 1;
    gPlayerActor.unkD0->unk24[0] = 1;
    gPlayerActor.unk28 = 0x40091D;
    gPlayerActor.unk78.z = gPlayerActor.unk84.z = 0.0f;
    gPlayerActor.unk78.x = gPlayerActor.unk84.x = 0.0f;
    if (gGameState[0].level == 0x13) {
        gPlayerSizeScale = 0.025f;
    } else {
        gPlayerSizeScale = 0.05f;
    }
    gPlayerActor.unkD8->unk058[0].unk18 = gPlayerActor.unkD8->unk058[0].unk1C = gPlayerSizeScale * 13.0 / 0.05;
    gPlayerActor.unkCC->unk08 = gPlayerActor.unkD8->unk058[0].unk18 * 0.65;
    gPlayerActor.unkCC->unk00 = -1.0f;
    gPlayerActor.unkD0->unk28 = 0.6f;
    gPlayerActor.unkD0->unk08 = 14.0f;
    gPlayerActor.unkD0->unk0C = 7.0f;
    gPlayerActor.unkD0->unk18 = 0.8f;
    gPlayerActor.unkD0->unk10 = 0.1f;
    gPlayerActor.unkD0->unk14 = 0.5f;
    gPlayerActor.unk22 = 1;
    gPlayerActor.unkD0->unk00 = 10.0f;
    if (arg0 != 0) {
        gPlayer.thought[0] = NULL;
        gPlayer.thought[1] = NULL;
        gPlayerActor.unkD4->unk04 = PLAYER_STATE_IDLE;
        gPlayerActor.unkD4->unk06 = PLAYER_STATE_IDLE;
        memZero((u8 *)&gPlayer, 0x5AC);
        gPlayer.unk16 = 0;
        memZero((u8 *)&gPlayer.unk030, 0xE4);
        func_80142700(&gPlayer.unk030, 1);
        memZero((u8 *)&gPlayer.probe, 0xE4);
        func_80142700(&gPlayer.probe, 3);
        gPlayer.probe.unkD8->unk058[0].unk1C = gPlayer.probe.unkD8->unk058[0].unk18 = 10.0f;
        gPlayer.probe.unk30 = 10.0f;
        if (gGameState[0].level == 0x28) {
            playerSetState(0x29);
            *gPlayerActor.unkD0 = D_801EE4D0;
            gPlayerActor.unkD8->unk058[0].unk18 = gPlayerActor.unkD8->unk058[0].unk1C = gPlayerActor.unkD0->unk48 = 180.0f;
            gPlayerActor.unkD0->unk00 = 999999.0f;
            gPlayer.unk16 = 5;
            D_8028FBCC = 0.92f;
            gPlayerActor.unk70 = 0.92f;
            gPlayerActor.unkD0->unk18 = 0.92f;
            func_80152220(gPlayerActor.unkC8->unk0C, crcString("bot_foot_R"))->unk3C = &gPlayerActor.unkD8->unk058[1];
            gPlayerActor.unkD8->unk058[1].flags = 0x1F;
            func_80152220(gPlayerActor.unkC8->unk0C, crcString("bot_foot_L"))->unk3C = &gPlayerActor.unkD8->unk058[2];
            gPlayerActor.unkD8->unk058[2].flags = 0x1F;
            func_80152220(gPlayerActor.unkC8->unk0C, crcString("bot_sac01"))->unk3C = &gPlayerActor.unkD8->unk058[3];
            gPlayerActor.unkD8->unk058[3].flags = 0x1F;
            func_80152220(gPlayerActor.unkC8->unk0C, crcString("bot_hed_UFO"))->unk3C = &gPlayerActor.unkD8->unk058[4];
            gPlayerActor.unkD8->unk058[4].flags = 0x1F;
            func_80152220(gPlayerActor.unkC8->unk0C, crcString("bot_hed_light"))->flags.h.h32 |= 0x40;
            gPlayerActor.unk28 = 0x4000;
            gPlayerActor.unk58.x = gPlayerActor.unk58.y = gPlayerActor.unk58.z = 0.0f;
            gPlayerActor.unk78.x = gPlayerActor.unk78.y = gPlayerActor.unk78.z = 0.0f;
            gPlayerActor.unk9C = D_801ED3D0;
        }
    }
    gPlayerStats[PSTAT_CAST] = gPlayerStats[24] = 0xF;
    func_8015C350(&gPlayerActor.unk9C, &gPlayerActor.unk78.x);
}

/* The player rides what it is tied to (gPlayerActor.unk2C): each frame it is
 * moved to a point on that actor's back, found by sampling the actor's
 * model animation at its clock (unkDC->unk4C + unk0C) -- the height from the
 * y of the position and scale tracks, the lean from the rotation track --
 * and takes the actor's velocity.  For the first five frames
 * (gPlayer.stateFrames) it goes half the way.
 * What the ROM decided:
 *  - the three tracks are searched as func_80145298 (src/code_801425D0.c)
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
 *    VSCALE(&sp20, 1.0f): the ROM stores the three unscaled values to sp20
 *    a second time there (0x8017640C..0x80176414), which is `x = x * 1.0f`
 *    after fold.  A tuning constant that was 1 in the shipped build, by the
 *    look of it. */
void playerRideUpdate(void) {
    Vec3f sp10;
    Vec3f sp20;
    Quat sp30;
    MdlNode *o;
    f32 time;
    f32 frac;
    f32 py;
    f32 sy;
    s32 d;
    s32 i0, i1;
    s16 lo, hi;
    s32 k;

    o = gPlayerActor.unk2C->unkC8->unk0C;
    i1 = -1;
    i0 = -1;
    time = gPlayerActor.unk2C->unkDC->unk4C + gPlayerActor.unk2C->unkDC->unk0C;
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
        quatSlerp((Quat *)o->rot[i1].v, (Quat *)o->rot[i0].v, frac, &sp30);
    }
    /* sp30 IS READ UNASSIGNED when the rotation track has fewer than two keys
     * (the ROM's own; landed under the standing ruling on uninitialised reads
     * the ROM performs).  The path: `bnez $v0,0x801762B0` at 0x8017611C, taken
     * for unk12 < 2, lands behind the `jal quatSlerp` at 0x801762A8, the
     * only instruction that writes sp+0x30..0x3F; `addiu $a2,$sp,0x30` at
     * 0x80176330 then hands the slot to vec3RotateQuat.  func_80145298
     * (src/code_801425D0.c), the same search, has an else arm there that
     * uses the track's first key; this function has none.  Placements of an
     * assignment that were built, each against the ROM's 378 words:
     *   else { sp30 = <the first key's four floats>; }      389 words
     *   else { sp30 = D_801ED3D0; }  (the identity)         390
     *   sp30 = D_801ED3D0; at the top of the function       388
     *   sp30.x = sp30.y = sp30.z = 0.0f; sp30.w = 1.0f; at the top   384
     * Every one adds its own loads and stores; none can be free. */
    if (D_802996E8[gPlayerActor.unk2C->unkD4->unk02].ai.unk198 & 0x10) {
        sp10.y = sy * 4.0f + py * 0.05;
    } else {
        sp10.y = sy * 21.0f + py * 0.05;
    }
    sp10.x = 0.0f;
    sp10.z = -5.0f;
    vec3RotateQuat(&sp10, &sp10, &sp30);
    vec3RotateY(&sp10, &sp10, gPlayerActor.unk78.y);
    VADD(&sp10, &sp10, &gPlayerActor.unk2C->unk34);
    VSUB(&sp20, &sp10, &gPlayerActor.unk34);
    if (gPlayer.stateFrames < 5) {
        VSCALE(&sp20, 0.5);
    } else {
        VSCALE(&sp20, 1.0f);
    }
    VADD(&gPlayerActor.unk34, &gPlayerActor.unk34, &sp20);
    gPlayerActor.unk58 = gPlayerActor.unk2C->unk58;
}

/* The player lets go of the enemy it holds (gPlayer.ridden, a record of
 * D_802996E8[] found by its unkD4->unk02): the enemy's program is restarted
 * at instruction 7 (kind 0x1D) or 1, its two counters set, its animation
 * rewound for kinds 0x10 and 0x1D; then the same release as playerLetGo,
 * the camera back on the player, an upward speed of 5 and flag 0x100.
 * unk4F0 is a member and so is everything read through it: the index is
 * recomputed from memory at each of the five uses.  The release is written
 * out, not a call of playerLetGo: that function lies above this one, and
 * here &unk58.y stays in $s0 for the store behind the call. */
void playerLetGoRide(void) {
    if (D_802996E8[gPlayer.ridden->unkD4->unk02].actor.unk20 == 0x1D) {
        func_80197794(&D_802996E8[gPlayer.ridden->unkD4->unk02], 7, 0);
    } else {
        func_80197794(&D_802996E8[gPlayer.ridden->unkD4->unk02], 1, 0);
    }
    D_802996E8[gPlayer.ridden->unkD4->unk02].ai.unk194 = 0;
    D_802996E8[gPlayer.ridden->unkD4->unk02].ai.unk164 = 0x32;
    if (gPlayer.ridden->unk20 == 0x10) {
        if (gPlayer.ridden->unkDC->unk02 == 0xF) {
            gPlayer.ridden->unkDC->unk0C = gPlayer.ridden->unkDC->unk48[15].unk04;
        } else {
            gPlayer.ridden->unkDC->unk30[0] = gPlayer.ridden->unkDC->unk48[15].unk04;
        }
    } else if (gPlayer.ridden->unk20 == 0x1D) {
        func_80133998(gPlayer.ridden, 5, 1, 0, 0.0f);
    }
    gPlayer.unk23 = 5;
    gPlayer.ridden = NULL;
    gPlayer.unk16 = 0;
    playerSetState(PLAYER_STATE_AIR);
    gPlayerActor.unkD4->unk04 = 9;
    gPlayerActor.unk58.y = gPlayerActor.unk58.y * 0.5;
    func_8016049C(&gPlayerActor, -10.0f, gPlayerActor.unkD0->unk08);
    gPads[D_80202218].pressed[PAD_Z] = 0;
    D_8028F9C8.unk100 = &gPlayerActor.unk34;
    D_8028F9C8.unk108 = &gPlayerActor.unk58;
    gPlayerActor.unk58.y = 5.0f;
    gPlayerActor.unk28 |= 0x100;
}

/* The player lets go: hands to state 2, state 9, half the vertical speed and
 * a push of -10, and the pad's third "pressed" flag cleared. */
void playerLetGo(void) {
    playerSetState(PLAYER_STATE_AIR);
    gPlayerActor.unkD4->unk04 = 9;
    gPlayerActor.unk58.y = gPlayerActor.unk58.y * 0.5;
    func_8016049C(&gPlayerActor, -10.0f, gPlayerActor.unkD0->unk08);
    gPads[D_80202218].pressed[PAD_Z] = 0;
}

/* The player's size, once a frame while it changes shape (gPlayer.otherGlove
 * says which glove it is, unk540[2] counts the frames).  Out of the other glove:
 * the scale is halved until it is under 0.001 and playerRestoreGlove puts the
 * plain glove back, or eased up to D_801F00A0.  Into it: eased up to 0.05
 * for the first 0x32 frames, then halved, and under 0.001 the actor is
 * rebuilt as the other glove (model D_802996E4, behaviour D_801EEB10, model
 * slot 0x3A, state 0x25).
 * CHOICE, each measured byte-identical: the two halvings as VSCALE or as
 * three member statements; the eight zeroes behind func_8015C840 as these
 * four statements, as one chain, or with unk84 and unk78 apart (one zero
 * register serves them all either way).  Decided by the ROM: the eased value
 * is one chain x, y, z from the left (x is stored in each arm and the y and
 * z stores are shared, 0x801768F8), and unk058[0].unk1C is stored ahead of
 * unk18. */
void playerGloveChangeUpdate(void) {
    if (gPlayer.otherGlove != 0) {
        if (gPlayer.unk540[2] < 0x32) {
            VSCALE(&gPlayerActor.unkBC, 0.5);
            if (gPlayerActor.unkBC.x <= 0.001) {
                playerRestoreGlove();
            }
        } else {
            if (gPlayerActor.unkBC.x < D_801F00A0 - 0.001) {
                gPlayerActor.unkBC.z = gPlayerActor.unkBC.y = gPlayerActor.unkBC.x =
                    gPlayerActor.unkBC.x + (D_801F00A0 - gPlayerActor.unkBC.x) / 2.0f;
            } else {
                gPlayerActor.unkBC.x = gPlayerActor.unkBC.y = gPlayerActor.unkBC.z = D_801F00A0;
            }
        }
    } else {
        if (gPlayer.unk540[2] < 0x32) {
            if (gPlayerActor.unkBC.x < 0.049) {
                gPlayerActor.unkBC.z = gPlayerActor.unkBC.y = gPlayerActor.unkBC.x =
                    gPlayerActor.unkBC.x + (0.05 - gPlayerActor.unkBC.x) / 2.0;
            } else {
                gPlayer.unk540[2] = 1;
                gPlayerActor.unkBC.x = gPlayerActor.unkBC.y = gPlayerActor.unkBC.z = 0.05f;
            }
        } else {
            VSCALE(&gPlayerActor.unkBC, 0.5);
            if (gPlayerActor.unkBC.x <= 0.001) {
                func_8015CB44(&gPlayerActor);
                gPlayer.otherGlove = 1;
                gPlayerActor.unkC8 = D_802996E4;
                func_8014D61C(0, 0xC8, 0, 0xFA, -0x1E);
                *gPlayerActor.unkD0 = D_801EEB10;
                gPlayerActor.unk70 = D_8028FBCC;
                gPlayerActor.unk28 = gPlayerActor.unkD0->unk44;
                gPlayerActor.unkD8->unk058[0].unk18 = gPlayerActor.unkD8->unk058[0].unk1C = gPlayerActor.unkD0->unk48;
                func_80191284(&gPlayerActor, 0x3A);
                func_80133900(&gPlayerActor);
                func_8015C840(&gPlayerActor);
                gPlayerActor.unkBC.x = gPlayerActor.unkBC.y = gPlayerActor.unkBC.z = 0.0f;
                gPlayerActor.unk78.z = gPlayerActor.unk84.z = 0.0f;
                gPlayerActor.unk78.x = gPlayerActor.unk84.x = 0.0f;
                gPlayerActor.unkD4->unk18.f = 0.0f;
                gPlayer.stateLock = 0;
                playerSetState(0x25);
                gPlayerActor.unkCC->unk08 = 8.0f;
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

    D_80297BEC &= ~0x100000;
    func_8015CB44(&gPlayerActor);
    func_80191548(&gPlayerActor, 0x3A);
    func_80151FD0(&gPlayerActor.unkC8, crcString("goodglov.ndo"), "goodglov.ndo", 1);
    gPlayer.otherGlove = 0;
    playerInit(0);
    func_80133900(&gPlayerActor);
    func_8015C840(&gPlayerActor);
    gPlayerActor.unkBC.x = gPlayerActor.unkBC.y = gPlayerActor.unkBC.z = 0.0f;
    playerToIdle();
    for (i = 0; i < D_801F0198; i++) {
        D_802996E8[i].ai.unk198 &= ~0x400;
        if (D_802996E8[i].actor.unk22 == 10) {
            D_802996E8[i].actor.unk22 = 1;
        }
    }
    if (D_8029020C != NULL) {
        D_8029020C->act.unk24 = 1;
        D_8029020C = NULL;
    }
}

/* The `&&` is the ROM's own shape, not a stylistic choice: the "false" value
 * is materialised in the `beqz` delay slot, which is what short-circuit
 * evaluation of a boolean-valued expression produces.  The 0.0f comparand
 * comes from `mtc1 $zero` rather than from a pool literal, which is how cc1
 * spells the float constant zero. */
s32 func_80176C3C(void) {
    Plat *s = gPlayerActor.unkD8->unk178[0];

    return (s != NULL) && (s->unk70 != 0.0f);
}

/* The player's ground marker: a "Footprnt" particle on the plane the player
 * stands on most squarely (func_801B33A0), lowered by the player's unk30
 * over 1.1, with the player's contact object as its unk0C.  Its size n is 15
 * with gPlayerStats[9] set and 10 without.  The particle, its position and n
 * are kept in gPlayer (unk558, unk548, unk554), and a sound is played
 * with n * 100 and n * 25 as its distances.
 * func_801A6844 returns a value here (`beqz $v0` at 0x80176D38);
 * src/code_801B4010.c declares it void.
 * The five stores behind the call: all 120 orders were built and four are
 * byte-identical (the y first, unk8A last, unk2F not the last of the other
 * three); this is the first of them.  unk2F is read back from memory for the quotient
 * (`sb` then `lbu`, 0x80176D5C), and the quotient goes to a u8 through the
 * unsigned conversion. */
void playerMakeFootprint(void) {
    Plane *sp20;
    s32 sp24;
    Ptcl *p;
    s32 n;

    func_801B33A0(&gPlayerActor, &sp20, &sp24);
    p = jalloc(0x90, 1, "Footprnt");
    p->unk0C = gPlayerActor.unkD8->unk178[0];
    n = gPlayerStats[9] != 0 ? 15 : 10;
    if (func_801A6844(p, &gPlayerActor.unk34, &sp20->unk00, n / 2 + 1, n, D_80297910, 6, 0x800) != 0) {
        p->unk14.y = p->unk14.y - gPlayerActor.unk30 / 1.1;
        p->unk2F = 0x96;
        p->unk30 = 0;
        p->unk38 = n / 10;
        p->unk8A = (f32)p->unk2F / n;
        p->unk2C = 0xFF;
        p->unk2D = 0xFF;
        p->unk2E = 0xFF;
        func_801A69F8(p);
        gPlayer.footprint = p;
        gPlayer.footprintPos = p->unk14;
        gPlayer.footprintFrames = n;
        func_801B9974(&gPlayerActor.unk34, 0xA, n * 100, n * 25, 1, 0xE);
    }
}

/* The ground marker's blast, each frame while gPlayer.footprintFrames counts down:
 * centred on the marker's kept position (carried along with the platform it
 * was made on, unk558->unk0C), with radii unk38 and unk3C times D_801EF478.
 * A ball lying within 10 of the centre's height and inside the inner radius
 * is thrown up, and every live enemy of kind 1 in the same slab (or, if it
 * is above the centre and not flagged 0x100, within 25 by its own unk30) and
 * inside the radius is handed to func_80196610.
 * What the ROM decided:
 *  - the enemy test is one condition, (A && B && C) || D, with one call
 *    behind it: three branches reach the `jal vecXZDist` at 0x801771C0,
 *    each with its own `addu $a0,$s2`.  Written as two ifs with the call in
 *    each it is not merged (239 words);
 *  - `y > sp10.y`, not `sp10.y < y`: the enemy's y is loaded first
 *    (0x80177110); the other way round the two loads swap (228/232);
 *  - both ABS are the macro on the whole expression.  fold distributes the
 *    comparison over it, which is the two `c.le.s` of D and of the ball's
 *    test; C's two arms end the same way and cross-jumping makes one of
 *    them again (`bc1fl` to the next instruction with the `neg.s` in its
 *    slot, 0x80177144).  A local for the ball's difference is the same
 *    bytes.
 *  - `* 10.0f / 10.0f`: the ROM multiplies and divides by one loaded 10.0
 *    (0x80177074..0x8017707C). */
void playerFootprintUpdate(void) {
    Vec3f sp10;
    f32 r2;
    f32 r1;
    s32 i;

    if (gPlayer.footprintFrames > 0 && gPlayer.footprint != NULL) {
        if (gPlayer.footprint->unk0C != NULL) {
            sp10.x = gPlayer.footprintPos.x + gPlayer.footprint->unk0C->act.unk34.x;
            sp10.y = gPlayer.footprintPos.y + gPlayer.footprint->unk0C->act.unk34.y;
            sp10.z = gPlayer.footprintPos.z + gPlayer.footprint->unk0C->act.unk34.z;
        } else {
            sp10 = gPlayer.footprintPos;
        }
        r2 = gPlayer.footprint->unk3C * D_801EF478;
        r1 = gPlayer.footprint->unk38 * D_801EF478;
        gPlayer.footprintFrames--;
        if (D_8029F978.unkD8->unk188 != 0 && D_8029F978.unkD8->unk000[0] != NULL && D_8029F978.unkD8->unk054[0] != 0) {
            if (ABS(D_8029F978.unk34.y - sp10.y - D_8029F978.unkCC->unk00) <= 10.0f) {
                if (vecXZDist(&D_8029F978.unk34, &sp10) <= r1) {
                    D_8029F978.unk58.y = ((r2 - r1) / 8.0f + 1.0f) * 10.0f / 10.0f;
                }
            }
        }
        for (i = 0; i < D_801F0198; i++) {
            if (!(D_802996E8[i].ai.unk198 & 0x20) && D_802996E8[i].actor.unk22 == 1) {
                if ((!(D_802996E8[i].actor.unk28 & 0x100) && D_802996E8[i].actor.unk34.y > sp10.y &&
                     ABS(D_802996E8[i].actor.unk34.y - sp10.y - D_802996E8[i].actor.unk30) <= 25.0f) ||
                    ABS(D_802996E8[i].actor.unk34.y - sp10.y - D_802996E8[i].actor.unkCC->unk00) <= 10.0f) {
                    if (vecXZDist(&D_802996E8[i].actor.unk34, &sp10) <= r1) {
                        func_80196610(&D_802996E8[i]);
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
s32 playerCanTakeBall(void) {
    s32 i;
    Plane *pl;

    if (D_8029F978.unk2C != NULL) {
        return 0;
    }
    if (D_8029F468.unk1E == 2) {
        return 0;
    }
    if (D_8029F978.unkD8->unk188 == 0) {
        return 0;
    }
    if (gPlayerActor.unkD8->unk188 != 0) {
        for (i = 0; i < 4; i++) {
            pl = gPlayerActor.unkD8->unk000[i];
            if (pl != NULL) {
                if (PLANE_SIDE(pl, &gPlayerActor.unk34) * PLANE_SIDE(pl, &D_8029F978.unk34) < 0.0f) {
                    return 0;
                }
            }
        }
        if (vec3DistSq(&gPlayerActor.unk34, &D_8029F978.unk34) < 1600.0f) {
            return 1;
        }
    }
    return 0;
}

/* (Re)makes the two sprites of the thought bubble, gPlayer.thought[]: [0]
 * is "thought.bmp", centred on its own size; [1] is the widget described by
 * `arg0`, offset (-14, -21).  Both white, opaque, zero-sized; [0] goes to
 * the head of the sprite list and [1] behind it.
 * The second sprite is written with the loop index although the arm is
 * `i == 1`: the ROM reaches it as 0x4($s1), off the array's hoisted address,
 * three times (0x80177408..0x80177420); with a literal [1] the second and
 * third reference are absolute (109 words for 107).  The `sll`/`addu` ahead
 * of the test is loop.c replacing `i == 1` by a compare of the reduced
 * pointer, with the 1 it shares with the store to unk21. */
void playerThoughtBubble(void *arg0) {
    s32 i;

    for (i = 0; i < 2; i++) {
        if (gPlayer.thought[i] != NULL) {
            func_8014ACB4(gPlayer.thought[i]);
            jfree((void **)&gPlayer.thought[i]);
        }
        gPlayer.thought[i] = jalloc(0x38, 1, "Spr");
        if (i == 1) {
            func_8014B7F0(gPlayer.thought[i], arg0, 0);
            gPlayer.thought[i]->unk22 = -0xE;
            gPlayer.thought[i]->unk23 = -0x15;
        } else {
            func_8014FCF8((void **)&gPlayer.thought[i]->unk08, crcString("thought.bmp"), 1);
            gPlayer.thought[i]->unk22 = -gPlayer.thought[i]->unk08->unk0C / 2;
            gPlayer.thought[i]->unk23 = -gPlayer.thought[i]->unk08->unk0E / 2;
        }
        gPlayer.thought[i]->unk20 = 0xFF;
        gPlayer.thought[i]->unk21 = 1;
        gPlayer.thought[i]->unk1D = 0xFF;
        gPlayer.thought[i]->unk1E = 0xFF;
        gPlayer.thought[i]->unk1F = 0xFF;
        gPlayer.thought[i]->unk18 = 0;
        gPlayer.thought[i]->unk1A = 0;
        gPlayer.thought[i]->unk24.desc.unk08 = 0;
        gPlayer.thought[i]->unk24.desc.unk0A = 0;
    }
    func_8014AC1C(gPlayer.thought[0], NULL);
    func_8014AC1C(gPlayer.thought[1], gPlayer.thought[0]);
}

/* The player's footsteps, by animation frame.  Left foot at frames 27, 69
 * and 85, right at 58, 76 and 90: a splash (3) in water or on a plane of
 * kind 5, 0x139 with flag 0x8000, else the step sound 0x94 / 0x95, louder
 * with D_801E7462.  func_801A87CC(-4) and (4) at two more sets of frames.
 * Nothing while the player is in the air, unless D_801E7462 is set.
 * randInt is called with integers only here. */
void playerFootsteps(void) {
    if (gPlayerActor.unkD8->unk188 != 0 || D_801E7462 != 0) {
        if (func_80133E24(&gPlayerActor, 27.0f) || func_80133E24(&gPlayerActor, 69.0f) || func_80133E24(&gPlayerActor, 85.0f)) {
            if (gPlayerActor.unkD4->unk09 != 0 || (gPlayerActor.unkD8->unk000[0] != NULL && gPlayerActor.unkD8->unk000[0]->unk74 == 5)) {
                func_80178134(3, &gPlayerActor.unk34, 0x32, randInt(0x14) + 0x8C);
            } else if (gPlayerActor.unk28 & 0x8000) {
                func_80178134(0x139, &gPlayerActor.unk34, 0x82, 0x80);
            } else if (D_801E7462 != 0) {
                func_80178134(0x94, &gPlayerActor.unk34, D_801E7462 * 3 + 0x28, randInt(0x24) + 0x6E);
            } else {
                func_80178134(0x94, &gPlayerActor.unk34, 0x82, randInt(0x38) + 0x64);
            }
        }
        if (func_80133E24(&gPlayerActor, 58.0f) || func_80133E24(&gPlayerActor, 76.0f) || func_80133E24(&gPlayerActor, 90.0f)) {
            if (gPlayerActor.unkD4->unk09 != 0 || (gPlayerActor.unkD8->unk000[0] != NULL && gPlayerActor.unkD8->unk000[0]->unk74 == 5)) {
                func_80178134(3, &gPlayerActor.unk34, 0x32, randInt(0x14) + 0x8C);
            } else if (gPlayerActor.unk28 & 0x8000) {
                func_80178134(0x139, &gPlayerActor.unk34, 0x82, 0x80);
            } else if (D_801E7462 != 0) {
                func_80178134(0x95, &gPlayerActor.unk34, D_801E7462 * 3 + 0x28, randInt(0x24) + 0x6E);
            } else {
                func_80178134(0x95, &gPlayerActor.unk34, 0x82, randInt(0x38) + 0x64);
            }
        }
        if (func_80133E24(&gPlayerActor, 77.0f) || func_80133E24(&gPlayerActor, 15.0f) || func_80133E24(&gPlayerActor, 86.0f)) {
            func_801A87CC(-4);
        }
        if (func_80133E24(&gPlayerActor, 69.0f) || func_80133E24(&gPlayerActor, 44.0f) || func_80133E24(&gPlayerActor, 91.0f)) {
            func_801A87CC(4);
        }
    }
}

/* A particle of kind 0x16 at `a`, with its sprite sized from D_801EEC10 and
 * moved to the head of the sprite list (unlinked, then inserted with no
 * predecessor named).  The sprite's address is written at both calls: cse
 * shares it and it is formed in the `beqz`'s slot.  A pointer local assigned
 * ahead of the stores is 26/34 (the constant 1 and the size swap $v0/$v1). */
void func_80177888(Vec3f *a) {
    Pcl *p;

    p = func_801B66D4(0x16, a, &D_801ED3C4, 0, 0);
    if (p != NULL) {
        p->unkE8.unk1E = 0;
        p->unkE8.unk1F = 0;
        p->unkE8.unk21 = 0;
        p->act.unk24 = 1;
        p->unkE8.unk18 = D_801EEC10;
        p->unkE8.unk1A = D_801EEC10;
        p->unkE8.unk24.desc.unk08 = D_801EEC10;
        p->unkE8.unk24.desc.unk0A = D_801EEC10;
        func_8014ACB4(&p->unkE8);
        func_8014AC1C(&p->unkE8, NULL);
    }
}

/* Plays the next of four step sounds (0x109..0x10C) at the player. */
void func_80177910(void) {
    func_80178134(D_801EEBEC + 0x109, &gPlayerActor.unk34, 0x64, 0x8A);
    D_801EEBEC = (D_801EEBEC + 1) % 4;
}

/* Hands to state 0 and, unless the player is in contact with something
 * (unkD8->unk188), state 2. */
void playerToIdle(void) {
    playerSetState(PLAYER_STATE_IDLE);
    if (gPlayerActor.unkD8->unk188 == 0) {
        gPlayerActor.unkD4->unk04 = PLAYER_STATE_AIR;
    }
}
