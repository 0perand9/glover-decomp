#include "common.h"
#include "types.h"
#include "actor.h"
#include "anim.h"
#include "ball.h"
#include "bullet.h"
#include "camera.h"
#include "collide.h"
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

/* Object 0x8015C350-0x80162BE0, built -O2 -G0 and assembled at -O1: the
 * actor layer -- list membership, motion, platform carrying, triggers and
 * teardown.  It owns rodata run 27 (ROM 0x81C0..0x8498), so every literal
 * below is written as a literal; the pool is the period assembler's, in
 * li.s/li.d order.  All 36 functions are C.
 *
 * Eight functions here are `__inline` -- eulerToQuat, playerHoldsBall,
 * modelUnlinkSprites, velAddPush, actorCapSpeed, actorCapGroundSpeed,
 * actorFreeBlocks and (static) modelFreeSprites.  Each exists out of line at its own address and is also
 * open-coded in a later function of this file, which is what a non-static
 * inline gives; none is open-coded in a function ABOVE its definition
 * (actorAccelFacing calls actorCapSpeed for real).
 *
 * The lower seam is the four-byte SN object record at 0x8015C34C (value
 * 0x00001700), which pads the previous object's .text up to the 16-byte
 * boundary at 0x8015C350; it lives in asm/main1c2.s because splat drops a
 * trailing data symbol that falls at the end of a `c` segment.  Two oracles
 * agree on that seam and neither was used to derive the other: run 26's
 * literals [0x80106EC4, 0x801071B4) are referenced only by functions below
 * 0x8015C34C, and run 27's first literal D_801071E4 = stamp + 0x24 exactly,
 * referenced by eulerToQuat -- the first function above the record.
 */

/* The deform mesh a model node points at; only the buffer at +0x14 is touched
 * here (draw.c's `MdlMesh` has the rest). */

/* One collision sphere of an actor's "ActCol" block, stride 0x24. */

/* The plane an actor rests against: unit normal, then the plane constant. */
typedef struct ObjPlane {
    /* 0x00 */ Vec3f n;
    /* 0x0C */ f32 d;
    /* 0x10 */ u8 pad10[0x64];
    /* 0x74 */ u8 surf;
} Floor;

/* What a collision surface's unk4C points at: the trigger a touching actor
 * may set off.  unk0C says which kinds of actor it applies to. */
typedef struct StatsTrig {
    /* 0x00 */ Vec3f pos;
    /* 0x0C */ u16   flags;
    /* 0x0E */ s16   live;
    /* 0x10 */ s16   shrinkFrames;
    /* 0x12 */ s16   growFrames;
    /* 0x14 */ Plat *plat;
} Trig;

/* Trig.flags: which actors it applies to (actorTouchWarp) and what it does
 * with them (actorWarpUpdate). */
#define TRIG_BALL         0x01
#define TRIG_GLOVER       0x02
#define TRIG_OTHERS       0x04 /* any actor of a kind other than 3 and 4 */
#define TRIG_BALL_IN_PLAY 0x08 /* the ball while Glover is in PLAYER_STATE_BALL */
#define TRIG_STOP         0x10 /* the velocity is zeroed at the move */
#define TRIG_ONTO_PLAT    0x20 /* stood on the destination platform */
#define TRIG_SWAP         0x40 /* Glover and the ball change places */

typedef struct Surf {
    /* 0x00 */ u8    pad00[0x4C];
    /* 0x4C */ Trig *unk4C;
} Surf;

/* One row of the surface-material table at 0x801ED74C, stride 0x1C. */

/* THIS OBJECT'S INITIALISED GLOBALS: its .data, vram [0x801ED8F0,
 * 0x801EEB6C), DEFINED here in the ROM's order (glover.yaml;
 * notes/DATA_HIGH_EXTENTS.md has the extent's evidence, notes/STITCH_FREE.md
 * the rules).
 *
 * OWNER BY POSITION ONLY (owner ruling: acceptable between seam records).
 * The block lies between two runs of linker fill ("ABV1@@Z\0?equ" at
 * 0x801ED8E4, behind src/game/collide.c's block, and "char" at 0x801EEB6C,
 * in front of src/game/camera.c's), so it is one object's whole .data, and
 * this is the only object with text between those two. Nothing else says it
 * is this file's: the table is read by eleven other objects, and only the
 * three words behind it are this object's alone.
 *
 * The actor behaviours, one 0x50-byte ActBeh per kind: 59 x 0x50 = 0x1270
 * ends exactly at the next variable. Every address another object reaches in
 * the block is a record or a member at a fixed index; the files that declare
 * one as a global of its own (gActBehFlags / gActBehRadius as views of +0x44 /
 * +0x48, D_801EE1F8.., D_801EE4D0, D_801EE8E4, D_801EEB10, D_801EEB58) link
 * to offsets from this definition (linker_scripts/hardcoded_syms.txt).
 * include/cameo.h declares it. */
ActBeh gActBeh[59] = {
    /*  0 */ { 10.0f, 0.5f, 26.0f, 13.0f, 0.1f, 0.99f, 0.94f, 0.95f, 0.8f,
             { STEER_OFF, STEER_OFF, STEER_OFF }, 0, 1.0f, 1.5f, 0.4f, 0.9f, 0.1f, 10.0f, 0.88f,
             0x60493D, 9.0f, 4.0f },
    /*  1 */ { 14.0f, 0.26455027f, 26.0f, 13.0f, 0.1f, 0.99f, 0.97f, 0.97f, -1.0f,
             { STEER_OFF, STEER_OFF, STEER_OFF }, 0, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x40493D, 14.0f, 4.0f },
    /*  2 */ { 7.0f, 0.75f, 26.0f, 13.0f, 0.1f, 0.99f, 0.9f, 0.95f, 0.99f,
             { STEER_OFF, STEER_OFF, STEER_OFF }, 0, 1.0f, 1.2f, 0.45f, 1.2f, 0.12f, 8.0f, 0.88f,
             0x60493D, 6.0f, 4.0f },
    /*  3 */ { 10.0f, 0.5f, 36.4f, 18.2f, 0.1f, 0.99f, 0.95f, 0.95f, 0.6f,
             { STEER_OFF, STEER_OFF, STEER_OFF }, 0, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x404D3D, 6.0f, 4.0f },
    /*  4 */ { 3.0f, 0.5f, 26.0f, 13.0f, 0.1f, 0.99f, 0.7f, 0.9f, 0.7f,
             { STEER_OFF, STEER_OFF, STEER_OFF }, 0, 1.0f, 1.4f, 0.3f, 0.7f, 0.01f, -30.0f, 0.9f,
             0x60497D, 25.0f, 4.0f },
    /*  5 */ { 12.0f, 0.5f, 26.0f, 13.0f, 0.1f, 0.99f, 0.94f, 0.9f, 0.6f,
             { STEER_OFF, STEER_OFF, STEER_OFF }, 0, 1.0f, 1.0f, 0.1f, 0.7f, 0.01f, 10.0f, 0.88f,
             0x60493D, 9.0f, 4.0f },
    /*  6 */ { 9.0f, 0.5f, 36.4f, 18.2f, 0.1f, 0.99f, 0.94f, 0.95f, 0.6f,
             { STEER_OFF, STEER_OFF, STEER_OFF }, 0, 1.0f, 1.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x60493D, 9.0f, 4.0f },
    /*  7 */ { 100.0f, 1.0f, 20.0f, 3.0f, 0.0f, 0.0f, 0.6f, 0.8f, 0.1f,
             { STEER_HALF, STEER_HALF, STEER_HALF }, 0, 0.08f, 2.5f, 0.3f, 3.0f, 0.01f, -30.0f, 0.95f,
             0x840091C, 17.0f, 4.0f },
    /*  8 */ { 16.0f, 1.2f, 20.0f, 12.0f, 0.0f, 0.0f, 0.92f, 0.95f, 0.8f,
             { STEER_OFF, STEER_HALF, STEER_OFF }, 0, 0.2f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x840493D, 12.0f, 4.0f },
    /*  9 */ { 10.0f, 5.0f, 20.0f, 20.0f, 0.0f, 0.0f, 0.9f, 0.8f, 0.1f,
             { STEER_OFF, STEER_HALF, STEER_OFF }, 0, 0.2f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x40091D, 10.0f, 4.0f },
    /* 10 */ { 100.0f, 1.2f, 30.0f, 18.0f, 0.0f, 0.0f, 0.85f, 0.8f, 0.1f,
             { STEER_OFF, STEER_HALF, STEER_OFF }, 0, 0.1f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x46091D, 12.0f, 4.0f },
    /* 11 */ { 1000.0f, 0.8f, 10.0f, 4.0f, 0.0f, 0.0f, 0.8f, 0.8f, 0.1f,
             { STEER_OFF, STEER_HALF, STEER_OFF }, 0, 0.1f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x42081D, 15.0f, 4.0f },
    /* 12 */ { 999999.0f, 0.2f, 20.0f, 4.0f, 0.0f, 0.0f, 0.85f, 0.8f, 0.1f,
             { STEER_OFF, STEER_HALF, STEER_OFF }, 0, 0.1f, 2.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x1066090D, 15.0f, 4.0f },
    /* 13 */ { 10000.0f, 0.7f, 20.0f, 4.0f, 0.5f, 0.99f, 0.7f, 0.8f, 0.1f,
             { STEER_HALF, STEER_HALF, STEER_HALF }, 0, 0.6f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x40091D, 12.0f, 4.0f },
    /* 14 */ { 200.0f, 5.0f, 20.0f, 4.0f, 0.2f, 0.99f, 0.9f, 0.8f, 0.1f,
             { STEER_OFF, STEER_HALF, STEER_OFF }, 0, 0.1f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x42091D, 12.0f, 4.0f },
    /* 15 */ { 10.0f, 1.5f, 20.0f, 3.0f, 0.1f, 0.99f, 0.3f, 0.8f, 0.1f,
             { STEER_OFF, STEER_HALF, STEER_OFF }, 0, 0.25f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x46081D, 5.0f, 4.0f },
    /* 16 */ { 10.0f, 1.0f, 20.0f, 1.3f, 0.5f, 0.99f, 0.85f, 0.8f, 0.1f,
             { STEER_OFF, STEER_HALF, STEER_OFF }, 0, 0.25f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x46091D, 14.0f, 4.0f },
    /* 17 */ { 10000.0f, 5.0f, 20.0f, 4.0f, 0.0f, 0.0f, 0.3f, 0.8f, 0.1f,
             { STEER_OFF, STEER_HALF, STEER_OFF }, 0, 0.1f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x52080C, 10.0f, 4.0f },
    /* 18 */ { 10.0f, 0.1f, 20.0f, 3.0f, 0.0f, 0.0f, 0.9f, 0.8f, 0.1f,
             { STEER_OFF, STEER_HALF, STEER_OFF }, 0, 0.05f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x400104, 12.0f, 4.0f },
    /* 19 */ { 10.0f, 1.0f, 20.0f, 1.0f, 0.5f, 0.99f, 0.8f, 0.8f, 0.1f,
             { STEER_OFF, STEER_HALF, STEER_OFF }, 0, 0.1f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x42091D, 8.0f, 4.0f },
    /* 20 */ { 500.0f, 8.0f, 20.0f, 1.8f, 0.5f, 0.99f, 0.6f, 0.8f, 0.1f,
             { STEER_OFF, STEER_HALF, STEER_OFF }, 0, 0.1f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x52011D, 12.0f, 4.0f },
    /* 21 */ { 10.0f, 2.3f, 20.0f, 1.0f, 0.5f, 0.99f, 0.7f, 0.8f, 0.1f,
             { STEER_OFF, STEER_HALF, STEER_OFF }, 0, 0.1f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x46091D, 15.0f, 4.0f },
    /* 22 */ { 10000.0f, 16.0f, 20.0f, 20.0f, 0.0f, 0.0f, 0.1f, 0.8f, 0.1f,
             { STEER_FULL, STEER_FULL, STEER_OFF }, 0, 0.9f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x40090C, 10.0f, 4.0f },
    /* 23 */ { 1000.0f, 1.0f, 20.0f, 7.0f, 0.5f, 0.99f, 0.85f, 0.8f, 0.1f,
             { STEER_OFF, STEER_HALF, STEER_OFF }, 0, 0.1f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x8040091D, 30.0f, 4.0f },
    /* 24 */ { 10000.0f, 1.0f, 10.0f, 6.0f, 0.0f, 0.0f, 0.5f, 0.8f, 0.1f,
             { STEER_HALF, STEER_HALF, STEER_HALF }, 0, 0.3f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x400D0C, 14.0f, 4.0f },
    /* 25 */ { 100.0f, 1.0f, 20.0f, 5.0f, 0.0f, 0.99f, 0.8f, 0.8f, 0.1f,
             { STEER_OFF, STEER_HALF, STEER_HALF }, 0, 0.25f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x400D1C, 15.0f, 4.0f },
    /* 26 */ { 10.0f, 1.0f, 20.0f, 12.0f, 0.5f, 0.99f, 0.8f, 0.8f, 0.1f,
             { STEER_OFF, STEER_HALF, STEER_HALF }, 0, 0.25f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x400D1D, 9.0f, 4.0f },
    /* 27 */ { 10.0f, 1.0f, 20.0f, 2.0f, 0.5f, 0.99f, 0.8f, 0.8f, 0.1f,
             { STEER_OFF, STEER_HALF, STEER_OFF }, 0, 0.1f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x40091D, 12.0f, 4.0f },
    /* 28 */ { 100.0f, 0.08f, 20.0f, 3.0f, 0.0f, 0.0f, 0.93f, 0.8f, 0.99f,
             { STEER_HALF, STEER_HALF, STEER_HALF }, 0, 0.1f, 2.5f, 0.3f, 3.0f, 0.01f, -30.0f, 0.95f,
             0x40491C, 27.0f, 4.0f },
    /* 29 */ { 100.0f, 5.0f, 20.0f, 4.0f, 0.0f, 0.0f, 0.9f, 0.8f, 0.4f,
             { STEER_OFF, STEER_HALF, STEER_OFF }, 0, 0.4f, 2.5f, 0.3f, 1.0f, 0.02f, 10.0f, 0.88f,
             0xA40091D, 16.0f, 4.0f },
    /* 30 */ { 10.0f, 0.5f, 20.0f, 1.0f, 0.2f, 0.99f, 0.6f, 0.8f, 0.1f,
             { STEER_OFF, STEER_HALF, STEER_OFF }, 0, 0.4f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x40091D, 12.0f, 4.0f },
    /* 31 */ { 999999.0f, 0.5f, 20.0f, 1.0f, 0.2f, 0.99f, -3.0f, 0.8f, 0.1f,
             { STEER_OFF, STEER_HALF, STEER_OFF }, 0, 0.4f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x10C, 12.0f, 4.0f },
    /* 32 */ { 10000.0f, 2.2f, 20.0f, 1.2f, 0.0f, 0.0f, 0.9f, 0.8f, 0.0f,
             { STEER_OFF, STEER_HALF, STEER_OFF }, 0, 0.05f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x2001D, 15.0f, 4.0f },
    /* 33 */ { 10000.0f, 0.9f, 20.0f, 1.6f, 0.0f, 0.0f, 0.7f, 0.8f, 0.0f,
             { STEER_OFF, STEER_HALF, STEER_OFF }, 0, 0.08f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x2011D, 45.0f, 4.0f },
    /* 34 */ { 10000.0f, 4.6f, 40.0f, 2.0f, 0.0f, 0.0f, 0.7f, 0.8f, 0.1f,
             { STEER_OFF, STEER_HALF, STEER_OFF }, 0, 0.1f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x8091D, 75.0f, 4.0f },
    /* 35 */ { 10000.0f, 0.8f, 20.0f, 4.0f, 0.0f, 0.0f, 0.8f, 0.95f, 0.0f,
             { STEER_OFF, STEER_HALF, STEER_OFF }, 0, 0.07f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x8002011D, 38.0f, 4.0f },
    /* 36 */ { 10000.0f, 1.8f, 20.0f, 1.8f, 0.0f, 0.0f, 0.9f, 0.8f, 0.0f,
             { STEER_HALF, STEER_HALF, STEER_HALF }, 0, 0.08f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x6000C, 13.0f, 4.0f },
    /* 37 */ { 10.0f, 1.0f, 20.0f, 6.0f, 0.0f, 0.0f, 0.9f, 0.8f, 0.0f,
             { STEER_HALF, STEER_HALF, STEER_HALF }, 0, 0.15f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0xC, 25.0f, 4.0f },
    /* 38 */ { 10000.0f, 3.4f, 20.0f, 3.4f, 0.0f, 0.0f, -3.0f, 0.95f, 0.0f,
             { STEER_OFF, STEER_HALF, STEER_OFF }, 0, 0.07f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0xC, 250.0f, 4.0f },
    /* 39 */ { 10000.0f, 5.0f, 40.0f, 15.0f, 0.0f, 0.0f, 0.8f, 0.8f, 0.0f,
             { STEER_OFF, STEER_HALF, STEER_OFF }, 0, 0.12f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0xC, 250.0f, 4.0f },
    /* 40 */ { 10000.0f, 0.95f, 20.0f, 3.0f, 0.0f, 0.0f, 0.8f, 0.95f, 0.0f,
             { STEER_OFF, STEER_HALF, STEER_OFF }, 0, 0.11f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x2011D, 32.0f, 4.0f },
    /* 41 */ { 10.0f, 0.95f, 20.0f, 2.0f, 0.0f, 0.0f, 0.8f, 0.95f, 0.0f,
             { STEER_OFF, STEER_HALF, STEER_OFF }, 0, 0.2f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x11D, 20.0f, 4.0f },
    /* 42 */ { 10000.0f, 1.0f, 20.0f, 20.0f, 0.0f, 0.0f, 0.5f, 0.995f, 0.0f,
             { STEER_OFF, STEER_HALF, STEER_OFF }, 0, 0.3f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x104, 18.8f, 4.0f },
    /* 43 */ { 10000.0f, 1.0f, 20.0f, 6.0f, 0.0f, 0.0f, 0.5f, 0.8f, 0.0f,
             { STEER_OFF, STEER_HALF, STEER_OFF }, 0, 0.3f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x6010C, 7.0f, 4.0f },
    /* 44 */ { 10.0f, 4.0f, 20.0f, 8.0f, 0.0f, 0.0f, 0.6f, 0.8f, 0.1f,
             { STEER_OFF, STEER_HALF, STEER_HALF }, 0, 0.6f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x4, 6.0f, 4.0f },
    /* 45 */ { 10.0f, 0.1f, 20.0f, 0.3f, 0.0f, 0.0f, 0.8f, 0.8f, 0.1f,
             { STEER_OFF, STEER_HALF, STEER_OFF }, 0, 0.02f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x15, 5.0f, 4.0f },
    /* 46 */ { 10.0f, 0.2f, 20.0f, 3.0f, 0.0f, 0.0f, 0.9f, 0.8f, 0.1f,
             { STEER_OFF, STEER_HALF, STEER_OFF }, 0, 0.02f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x4, 6.0f, 4.0f },
    /* 47 */ { 10.0f, 0.2f, 20.0f, 2.5f, 0.0f, 0.0f, 0.9f, 0.8f, 0.3f,
             { STEER_OFF, STEER_HALF, STEER_OFF }, 0, 0.04f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x4, 6.0f, 4.0f },
    /* 48 */ { 10.0f, 3.0f, 20.0f, 6.0f, 0.0f, 0.0f, 0.8f, 0.8f, 0.1f,
             { STEER_OFF, STEER_HALF, STEER_OFF }, 0, 0.2f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x15, 3.0f, 4.0f },
    /* 49 */ { 10.0f, 3.0f, 20.0f, 6.0f, 0.0f, 0.0f, 0.8f, 0.8f, 0.1f,
             { STEER_OFF, STEER_HALF, STEER_OFF }, 0, 0.2f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x15, 3.0f, 4.0f },
    /* 50 */ { 10.0f, 0.2f, 20.0f, 0.4f, 0.0f, 0.0f, 0.5f, 0.8f, 0.1f,
             { STEER_OFF, STEER_HALF, STEER_OFF }, 0, 0.05f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x15, 1.5f, 4.0f },
    /* 51 */ { 10.0f, 1.0f, 20.0f, 3.0f, 0.0f, 0.0f, 0.8f, 0.8f, 0.1f,
             { STEER_OFF, STEER_HALF, STEER_HALF }, 0, 0.1f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x104, 8.0f, 4.0f },
    /* 52 */ { 10.0f, 0.05f, 20.0f, 0.5f, 0.0f, 0.0f, 0.8f, 0.8f, 0.1f,
             { STEER_OFF, STEER_HALF, STEER_OFF }, 0, 0.2f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x15, 3.0f, 4.0f },
    /* 53 */ { 10.0f, 1.0f, 20.0f, 3.0f, 0.0f, 0.0f, 0.8f, 0.8f, 0.1f,
             { STEER_OFF, STEER_HALF, STEER_HALF }, 0, 0.1f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x4, 8.0f, 4.0f },
    /* 54 */ { 10.0f, 0.05f, 20.0f, 0.5f, 0.0f, 0.0f, 0.9f, 0.8f, 0.0f,
             { STEER_OFF, STEER_HALF, STEER_OFF }, 0, 0.2f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x115, 5.0f, 4.0f },
    /* 55 */ { 10.0f, 10.0f, 20.0f, 10.0f, 0.0f, 0.0f, -1.0f, 0.8f, 0.1f,
             { STEER_OFF, STEER_HALF, STEER_OFF }, 0, 2.0f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x4, 8.0f, 4.0f },
    /* 56 */ { 10.0f, 0.8f, 20.0f, 5.0f, 0.0f, 0.0f, 0.85f, 0.8f, 0.1f,
             { STEER_OFF, STEER_HALF, STEER_OFF }, 0, 0.4f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x15, 3.0f, 4.0f },
    /* 57 */ { 10.0f, 0.8f, 20.0f, 1.0f, 0.0f, 0.0f, 0.85f, 0.8f, 0.1f,
             { STEER_OFF, STEER_HALF, STEER_OFF }, 0, 0.4f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x15, 3.0f, 4.0f },
    /* 58 */ { 10.0f, 0.05f, 20.0f, 0.5f, 0.0f, 0.0f, 0.9f, 0.8f, 0.0f,
             { STEER_OFF, STEER_HALF, STEER_OFF }, 0, 0.1f, 2.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
             0x11D, 7.0f, 4.0f },
};
/* The three words this object alone reads (D_801EEB64; the other two are
 * also read by src/game/collide.c, src/game/debug.c and
 * src/game/player.c and are in include/actor.h). */
u8 gPhysicsOn = 1;
static s32 D_801EEB64 = 1;
f32 gProbeHeight = 3.0f;

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define VCOPY(d, s) { *(d) = *(s); }
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define ABS(x) ((x) > 0.0f ? (x) : -(x))

extern f32   sqrtf(f32 arg0);
extern f32   sinf(f32 arg0);
extern f32   cosf(f32 arg0);
extern f32   atan2Table(f32 y, f32 x);
extern void  powerUpEnd(s32 arg0);
extern s32   sprintf(void *buf, void *fmt, ...);
extern s32   crcString(u8 *name);
extern void  nmeChangeType(Nme *o, s32 idx);

/* Forward declarations for functions defined in this file,
 * generated from the definitions so they cannot drift. */
void modelAllocSprites(MdlNode *node);
__inline void modelUnlinkSprites(MdlNode *node, s32 release);
static void velRemovePush(f32 *vel, f32 *push);
static s32 actorCollideAndFall(Actor *actor);
static void actorMove(Actor *actor);
static s32 actorWarpUpdate(Actor *actor);
static void actorPushAlongHeadingXZ(Actor *pusher, Actor *actor, f32 accel, f32 maxSpeed);
s32 actorTouchWarp(Actor *actor, Surf *surf);
void modelFreeDeform(MdlNode *node);
static __inline void modelFreeSprites(MdlNode *node);
static void actorAccelOnSurfaceQuat(Actor *actor, Vec3f *normal, f32 accel, f32 maxSpeed, Quat *orient, s32 cap3D);

/* The head of this object's .rodata run (rcsid run 27, ROM 0x81C0..0x8498):
 * the unreferenced "$Revision:" pair every source file in this ROM emits,
 * written as the two `#ident` lines it came from. cc1 puts them at the head
 * of .rdata, unlabelled and unaligned: 0x24 bytes, the ROM's
 * (src/game/input.c has the measurement, notes/STITCH_FREE.md the recipe).
 * They have to stay ahead of everything in this file that emits rodata. Until
 * this was done the pair was a GLOBAL_ASM pragma for D_801071C0. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* Euler angles to a quaternion, one axis at a time in gEulerOrder's order.
 * `__inline` without `static`: out of line here and open-coded at the end of
 * actorUpdate. */
__inline void eulerToQuat(Quat *q, f32 *angles) {
    Quat axis;
    Quat turn;
    s32 i;

    *q = D_801ED3D0;
    for (i = 0; i < 3; i++) {
        if (angles[gEulerOrder[i]] != 0.0f) {
            switch (gEulerOrder[i]) {
            case 0:
                axis.xyz.x = 1.0f;
                axis.xyz.y = 0.0f;
                axis.xyz.z = 0.0f;
                break;
            case 1:
                axis.xyz.x = 0.0f;
                axis.xyz.y = 1.0f;
                axis.xyz.z = 0.0f;
                break;
            case 2:
                axis.xyz.x = 0.0f;
                axis.xyz.y = 0.0f;
                axis.xyz.z = 1.0f;
                break;
            }
            axis.w = angles[gEulerOrder[i]];
            axisAngleToQuat(&turn, &axis);
            quatMul(q, q, &turn);
        }
    }
}

/* Is Glover, with the ball in hand, in one of the states that hold him in
 * place?  `__inline` without `static`: out of line here and open-coded in
 * actorTouchWarp. */
__inline s32 playerHoldsBall(void) {
    s16 state;

    if (gPlayer.unk23 == 0 && gBall.owner == &gPlayerActor) {
        state = gPlayerActor.stats->state;
        if (state == PLAYER_STATE_BALL || state == 5) {
            return 1;
        }
        if (state == 11 || state == 12) {
            return 1;
        }
        if (state == 14 || state == 15) {
            return 1;
        }
        if (state == 16 || state == 43) {
            return 1;
        }
        if (state == 33) {
            return 1;
        }
    }
    return 0;
}

void modelAllocSprites(MdlNode *node) {
    s32 i;
    Spr *spr;

    if (node->nSub > 0) {
        for (i = 0; i < node->nSub; i++) {
            spr = (Spr *)jalloc(0x38, 1, "Obj_Sprite");
            spr->pic = node->sub[i].unk00;
            spr->pos = D_801ED3C4;
            if ((node->sub[i].unk16 & 8) == 0) {
                node->sub[i].unk16 |= 8;
                if (spr->pic->width == 0x10) {
                    node->sub[i].unk0E = node->sub[i].unk0E * 2;
                }
                if (spr->pic->height == 0x10) {
                    node->sub[i].unk10 = node->sub[i].unk10 * 2;
                }
            }
            spr->b = 0xFF;
            spr->g = 0xFF;
            spr->r = 0xFF;
            spr->a = 0x80;
            if (node->alpha < 0xFF) {
                spr->flags = 1;
            } else {
                spr->flags = 0;
            }
            spr->offsetX = -spr->pic->width / 2;
            spr->offsetY = -spr->pic->height / 2;
            sprLink(spr, 0);
            node->sub[i].unk04 = spr;
        }
    }
    if (node->child != 0) {
        modelAllocSprites(node->child);
    }
    if (node->next != 0) {
        modelAllocSprites(node->next);
    }
}

void actorListsInit(void) {
    gActors.count = 0;
    gActors.sentinel.next = gActors.sentinel.prev = &gActors.sentinel;
    gPlaneActorList.count = 0;
    gPlaneActorList.sentinel.planeNext = gPlaneActorList.sentinel.planePrev = &gPlaneActorList.sentinel;
    D_80269F70.count = 0;
    D_80269F70.sentinel.sortNext = D_80269F70.sentinel.sortPrev = &D_80269F70.sentinel;
    D_80269F70.sentinel.eyeDistSq = 0.0f;
}

void actorSortInsert(Actor *actor) {
    Actor *at;

    if (D_80269F70.count != 0) {
        for (at = &D_80269F70.sentinel; at != D_80269F70.sentinel.sortPrev; at = at->sortNext) {
            if (actor->eyeDistSq < at->eyeDistSq) {
                break;
            }
        }
    } else {
        at = &D_80269F70.sentinel;
    }
    D_80269F70.count += 1;
    actor->sortNext = at;
    actor->sortPrev = at->sortPrev;
    at->sortPrev->sortNext = actor;
    at->sortPrev = actor;
}

void actorLink(Actor *actor) {
    Actor *before;
    Actor *head;
    MdlNode *root;

    before = gActors.sentinel.next;
    if (actor->next == 0) {
        if ((actor->flags & ACTOR_FLAG_NO_PLANES) == 0) {
            head = gPlaneActorList.sentinel.planeNext;
            gPlaneActorList.count += 1;
            actor->planeNext = head;
            actor->planePrev = head->planePrev;
            head->planePrev->planeNext = actor;
            head->planePrev = actor;
        }
        if (actor->model != 0) {
            root = actor->model->root;
            if ((root->flags.h.h32 & 2) != 0) {
                before = &gActors.sentinel;
            }
            if (root != 0) {
                modelAllocSprites(root);
            }
        }
        gActors.count += 1;
        actor->next = before;
        actor->prev = before->prev;
        before->prev->next = actor;
        before->prev = actor;
    }
}

/* Recompute the actor's bounding radius from its collision spheres: the
 * farthest reach of any sphere, measured from the actor for spheres flagged
 * 0x10 (which are in world space) and from the origin for the rest.
 *
 * The subtraction goes through pointers to the two vectors, which is what the
 * ROM's operand order says: `&spheres[i].pos` is pointer arithmetic, so the
 * scaled index comes first in the address add (addu $v0,$s1,$v0), where a
 * plain spheres[i].pos.y puts the base first as the flag test above does.
 * The macro is VSUB, include/maths.h. */
void actorUpdateRadius(Actor *actor) {
    Vec3f offset;
    f32 max;
    f32 reach;
    s32 i;

    max = 0.0f;
    for (i = 0; i < actor->col->unk18B; i++) {
        if (actor->col->spheres[i].flags & 0x10) {
            VSUB(&offset, &actor->pos, &actor->col->spheres[i].unk00);
            reach = sqrtf(offset.x * offset.x + offset.y * offset.y + offset.z * offset.z);
        } else {
            reach = sqrtf(actor->col->spheres[i].unk00.x * actor->col->spheres[i].unk00.x +
                      actor->col->spheres[i].unk00.y * actor->col->spheres[i].unk00.y +
                      actor->col->spheres[i].unk00.z * actor->col->spheres[i].unk00.z);
        }
        reach += actor->col->spheres[i].unk18;
        if (max < reach) {
            max = reach;
        }
    }
    actor->radius = max;
}

/* Unlink every sprite of a model tree from the draw list, and with release set
 * free them too.  `__inline` without `static`: the ROM has this out of line
 * here and also open-coded once in actorUnlink, with the release test folded
 * away and the two recursive calls left as calls. */
__inline void modelUnlinkSprites(MdlNode *node, s32 release) {
    s32 i;

    if (node->sub != 0) {
        for (i = 0; i < node->nSub; i++) {
            if (node->sub[i].unk04 != 0) {
                sprUnlink(node->sub[i].unk04);
            }
            if (release != 0) {
                jfree(&node->sub[i].unk04);
            }
        }
    }
    if (node->child != 0) {
        modelUnlinkSprites(node->child, release);
    }
    if (node->next != 0) {
        modelUnlinkSprites(node->next, release);
    }
}

/* Take an actor off the two lists actorLink put it on and unlink its
 * model's sprites.  The counts are the sentinels' own unkE4, addressed as
 * members (one `la` and two uses at 0($v1)). */
void actorUnlink(Actor *actor) {
    if (actor->next != 0) {
        actor->prev->next = actor->next;
        actor->next->prev = actor->prev;
        gActors.count -= 1;
        actor->next = 0;
    }
    if (actor->planeNext != 0) {
        actor->planePrev->planeNext = actor->planeNext;
        actor->planeNext->planePrev = actor->planePrev;
        gPlaneActorList.count -= 1;
        actor->planeNext = 0;
    }
    if (actor->model != 0) {
        if (actor->model->root != 0) {
            modelUnlinkSprites(actor->model->root, 0);
        }
    }
}

/* Add push to vel where they oppose; otherwise take, per axis, whichever is
 * larger in push's direction.  The vectors are indexed as arrays: the ROM's
 * loop bound is a signed `slt` on the walking pointer, which is what loop.c
 * leaves of an `s32 i < 3` once the counter is eliminated.  `__inline`
 * without `static`: platCarry carries a copy. */
__inline void velAddPush(f32 *vel, f32 *push) {
    s32 i;

    if (vel[0] * push[0] + vel[1] * push[1] + vel[2] * push[2] < 0.0f) {
        vel[0] += push[0];
        vel[1] += push[1];
        vel[2] += push[2];
    } else {
        for (i = 0; i < 3; i++) {
            if ((0.0f < push[i] && vel[i] < push[i]) || (push[i] < 0.0f && push[i] < vel[i])) {
                vel[i] = push[i];
            }
        }
    }
}

/* The counterpart: subtract push from vel, cancelling any axis on which
 * vel already runs past push in push's direction. */
static void velRemovePush(f32 *vel, f32 *push) {
    s32 i;

    if (vel[0] * push[0] + vel[1] * push[1] + vel[2] * push[2] < 0.0f) {
        vel[0] -= push[0];
        vel[1] -= push[1];
        vel[2] -= push[2];
    } else {
        for (i = 0; i < 3; i++) {
            if ((0.0f < push[i] && vel[i] < push[i]) || (push[i] < 0.0f && push[i] < vel[i])) {
                vel[i] = 0.0f;
            } else {
                vel[i] -= push[i];
            }
        }
    }
}

/* The velocity a platform imparts to something at at, stored into out
 * (store) or added to it.  A platform with no pull just hands over its own
 * motion, turned by its orientation when it has a parent; one with a pull
 * (unk068) drags toward (positive) or away from its centre on the ground
 * plane, never faster than the pull and never past the centre. */
void platVelocityAt(Vec3f *out, Plat *plat, Vec3f *at, s32 store) {
    Vec3f v;
    f32 len;

    if (plat->unk68 == 0.0f) {
        if (plat->spin != 0) {
            vec3RotateQuat(&v, &plat->unk5C, &plat->act.orient);
        } else {
            v = plat->unk5C;
        }
    } else {
        vecXZAdd(&v, &plat->act.pos, &plat->unk5C);
        vecXZSub(&v, &v, at);
        len = sqrtf(v.x * v.x + v.z * v.z);
        if (len == 0.0f) {
            return;
        }
        v.x *= 1.0f / len;
        v.z *= 1.0f / len;
        if (0.0f < plat->unk68) {
            len = (plat->unk68 < len) ? plat->unk68 : len;
        } else {
            len = (plat->unk68 < -len) ? -len : plat->unk68;
        }
        v.x *= len;
        v.z *= len;
        v.y = 0.0f;
    }
    if (store != 0) {
        *out = v;
    } else {
        out->x += v.x;
        out->y += v.y;
        out->z += v.z;
    }
}

/* One frame of an actor's motion.  With unk22 == 2 the actor is unlinked
 * and, if it is an enemy whose unk1D0[2] is set, given its model and program
 * again; otherwise: the squash-and-stretch pulse, the speed
 * cap, the collision spheres easing to their target radius, the move itself
 * (platCarry), triggers, friction and gravity, the slide down a slope too
 * steep to stand on, whether it is on the ground, and for Glover the place he
 * last stood.  Last, the turn is rebuilt from the Euler angles.
 *
 *  - platCarry is called before anything has declared it, so its seventh
 *    argument goes over as the `lb` it was read with; with the prototype in
 *    scope it is converted to the parameter's u8 and the load is `lbu`
 *    (1055/1056).  So no header declares it, and
 *    player.c carries its own prototype.
 *  - the tail is eulerToQuat(&actor->unk9C, &actor->unk78.x) open-coded.
 *  - `len` first holds the pulse's sine and `j` counts both the settled
 *    scales and the spheres: one $f6 and one $a1 in the ROM for each pair.
 *  - `i = 0` stands before the test that guards the ground scan, so the
 *    scan's first `(floor != NULL) & (i < 4)` is computed, not folded: its
 *    label is reached from both arms of that test and cse stops there. */
void actorUpdate(Actor *actor) {
    f32 len;
    f32 lim;
    s32 i;
    s32 j;

    if (actor->pos.y < -10000.0f) {
        actor->pos.y = -10000.0f;
    }
    if (actor->unk22 == 2) {
        actor->unk22 = 0;
        actorUnlink(actor);
        if (actor->stats != NULL && actor->stats->enemyIndex != -1 &&
            gNmes[actor->stats->enemyIndex].ai.effectTime[2] != 0) {
            nmeFreeModel((Nme *)actor, 0x3A);
            objFind(&actor->model, crcString(gNmeModelNames[gNmes[actor->stats->enemyIndex].actor.kind]),
                          gNmeModelNames[gNmes[actor->stats->enemyIndex].actor.kind], 1);
            gNmes[actor->stats->enemyIndex].ai.flags &= ~0x10;
            nmeChangeType(&gNmes[actor->stats->enemyIndex], actor->kind);
            nmeSetStep(&gNmes[actor->stats->enemyIndex], 0, 1);
            actor->anim->frame = 1.0f;
            actor->unk22 = 0;
            actorUnlink(actor);
            gNmes[actor->stats->enemyIndex].ai.effectTime[2] = 0;
        }
        return;
    }
    if (actor->stats != NULL && actor->stats->squash.f != 0.0f) {
        if (actor->stats->squashFrame >= 0) {
            if (actor->beh->squashFreq > 0.0f) {
                len = sineWave(actor->beh->squashFreq, actor->beh->squashFreq * 1.570796327 + actor->stats->squashFrame * 10, 0);
            } else {
                len = sineWave(-actor->beh->squashFreq,
                                  actor->beh->squashFreq * -0.5235987756666667 + actor->stats->squashFrame * 10, 0);
            }
            actor->stats->squash.f *= actor->beh->squashDecay;
            if (actor->stats->squashFrame++ >= 5 && actor->stats->squash.f < actor->beh->squashStop) {
                actor->stats->squash.f = 0.0f;
                actor->stats->stretchXZ = 1.0f;
                actor->stats->stretchY = 1.0f;
            } else {
                len *= actor->stats->squash.f;
                actor->stats->stretchXZ = len + 1.0f;
                actor->stats->stretchY = 1.0f - len;
            }
        } else {
            j = 0;
            for (i = 0; i < 2; i++) {
                (&actor->stats->stretchXZ)[i] -= ((&actor->stats->stretchXZ)[i] - 1.0f) / 2.0f;
                if (ABS((&actor->stats->stretchXZ)[i] - 1.0f) < 0.01) {
                    j++;
                }
            }
            if (j == 2) {
                actor->stats->squash.f = 0.0f;
                actor->stats->stretchXZ = 1.0f;
                actor->stats->stretchY = 1.0f;
            }
        }
    }
    actor->prevVel = actor->vel;
    if ((actor->flags & ACTOR_FLAG_CAP_3D) || (!(actor->flags & ACTOR_FLAG_NO_SPEED_CAP) && actor->kind == ACTOR_KIND_PROJECTILE)) {
        len = sqrtf(actor->vel.x * actor->vel.x + actor->vel.y * actor->vel.y + actor->vel.z * actor->vel.z);
        if (actor->beh->maxSpeed < len) {
            actor->vel.x *= actor->beh->maxSpeed / len;
            actor->vel.y *= actor->beh->maxSpeed / len;
            actor->vel.z *= actor->beh->maxSpeed / len;
        }
    } else if (!(actor->flags & ACTOR_FLAG_NO_SPEED_CAP)) {
        len = sqrtf(actor->vel.x * actor->vel.x + actor->vel.z * actor->vel.z);
        if (actor->beh->maxSpeed < len) {
            actor->vel.x *= actor->beh->maxSpeed / len;
            actor->vel.z *= actor->beh->maxSpeed / len;
        }
    }
    if (actor->col != NULL) {
        for (j = 0; j < actor->col->unk18B; j++) {
            if (actor->col->spheres[j].unk1C != actor->col->spheres[j].unk18) {
                actor->col->spheres[j].unk18 +=
                    MIN(MAX(-actor->beh->sphereRate, (actor->col->spheres[j].unk1C - actor->col->spheres[j].unk18) / 4.0f),
                        actor->beh->sphereRate);
            }
        }
        platCarry(&actor->pos, &actor->carryPos, &actor->vel, &actor->rot, &actor->targetRot, &actor->orient,
                      actor->beh->steer[1], actor->flags, actor->col->plats[0], actor->col->plats[1]);
        actor->col->unk18A = 0;
    }
    if (actor->stats != NULL && actor->stats->warp != NULL && actor->kind != ACTOR_KIND_PROJECTILE && actorWarpUpdate(actor)) {
        return;
    }
    if (actor == &gPlayerActor && gPlayer.catapult != NULL && gPlayer.catapult->cat->unk1A > 0) {
        if (gPlayerActor.stats->state == PLAYER_STATE_BALL) {
            gBall.vel.x = gBall.vel.y = gBall.vel.z = 0.0f;
        } else {
            gPlayerActor.vel.x = gPlayerActor.vel.y = gPlayerActor.vel.z = 0.0f;
        }
    }
    actorMove(actor);
    actorCollideAndFall(actor);
    if ((actor->flags & ACTOR_FLAG_CAP_3D) || actor->kind == ACTOR_KIND_PROJECTILE) {
        len = sqrtf(actor->vel.x * actor->vel.x + actor->vel.y * actor->vel.y + actor->vel.z * actor->vel.z);
        if (!(actor->flags & ACTOR_FLAG_NO_SPEED_CAP) && actor->beh->maxSpeed < len) {
            actor->vel.x *= actor->beh->maxSpeed / len;
            actor->vel.y *= actor->beh->maxSpeed / len;
            actor->vel.z *= actor->beh->maxSpeed / len;
        }
    } else {
        len = sqrtf(actor->vel.x * actor->vel.x + actor->vel.z * actor->vel.z);
        if (!(actor->flags & ACTOR_FLAG_NO_SPEED_CAP) && actor->beh->maxSpeed < len) {
            actor->vel.x *= actor->beh->maxSpeed / len;
            actor->vel.z *= actor->beh->maxSpeed / len;
        }
    }
    if ((actor != &gPlayerActor || gPlayerActor.stats->state != PLAYER_STATE_SLIDE) && (actor->flags & ACTOR_FLAG_HIT_WORLD)) {
        if (len < actor->beh->minSpeed * 1.5 &&
            (len == 0.0f || actor->damping < actor->beh->damping ||
             (actor->col->planes[0] != NULL && gSurfTypes[actor->col->planes[0]->surf].slopeDiv != 1.0f &&
              actor != &gPlayerActor))) {
            if (actor->col->planes[0] != NULL) {
                lim = actor->beh->minSpeed / gSurfTypes[actor->col->planes[0]->surf].minSpeedDiv;
                if (len < lim * 1.5 &&
                    1.0f - (1.0f - actor->beh->slopeLimit) / gSurfTypes[actor->col->planes[0]->surf].slopeDiv <
                        actor->col->planes[0]->n.y &&
                    actor->col->unk054[0] == 1) {
                    if (len < lim) {
                        VSUB(&actor->vel, &D_801ED3C4, &actor->col->planes[0]->n);
                        VSCALE(&actor->vel, gGravity);
                    } else {
                        VSCALE(&actor->vel, 0.95);
                    }
                }
            }
        }
    }
    if (!(actor->flags & ACTOR_FLAG_NO_SPEED_CAP) && 15.0 < actor->vel.y) {
        actor->vel.y = 15.0f;
    }
    actor->speed = sqrtf(actor->vel.x * actor->vel.x + actor->vel.y * actor->vel.y + actor->vel.z * actor->vel.z);
    if (actor == &gPlayerActor && (gPlayerActor.flags & ACTOR_FLAG_CAP_3D) && gPlayerActor.col->planes[0] != NULL) {
        gPlayerActor.col->unk188 = 1;
    } else if (actor->col != NULL) {
        actor->col->unk189 = actor->col->unk188;
        if (actor->flags & ACTOR_FLAG_HIT_WORLD) {
            actor->col->unk188 = 0;
            i = 0;
            if (actor->col->planes[0] == NULL && (actor->col->unk18A & 2)) {
                actor->col->unk188 = 1;
            } else {
                while ((actor->col->planes[i] != NULL) & (i < 4)) {
                    if (actor->col->planes[i]->n.y < 0.75 &&
                        gSurfTypes[actor->col->planes[i]->surf].grip >= 1.0f) {
                        i++;
                    } else {
                        actor->col->unk188 = 1;
                        break;
                    }
                }
            }
            if (actor == &gPlayerActor) {
                if (((gPlayerActor.stats->state != PLAYER_STATE_SLIDE) & (gPlayerActor.stats->state != PLAYER_STATE_SKID)) && gPlayer.otherGlove == 0 &&
                    (gPlayerActor.col->planes[0] == NULL ||
                     gSurfTypes[gPlayerActor.col->planes[0]->surf].slip <= 1.0f)) {
                    gPlayerActor.damping *= 0.99;
                }
                if (gPlayerActor.col->unk188 == 0 && gPlayerActor.col->unk18A != 0 &&
                    vec3DistSq(&gPlayerActor.pos, &gPlayerActor.prevPos) < 0.01) {
                    gPlayerActor.col->unk188 = 1;
                }
            }
        } else {
            actor->col->unk188 = 0;
        }
    }
    if (actor->stats != NULL && actor->col != NULL && actor->stats->warp != NULL) {
        actor->col->unk188 = 0;
        actor->col->unk18A = 0;
    }
    if (actor == &gPlayerActor && gPlayerActor.stats->state != PLAYER_STATE_SLIDE && gPlayerActor.col->unk188 != 0) {
        if (gPlayerActor.col->planes[0] != NULL &&
            gPlayer.unk4A8.x * gPlayerActor.col->planes[0]->n.x +
                    gPlayer.unk4A8.z * gPlayerActor.col->planes[0]->n.z <
                0.0f) {
            vecXZAccScaled(&actor->vel, &gPlayerActor.col->planes[0]->n, -gGravity);
        }
        if (gPlayerActor.stats->state != PLAYER_STATE_HURT && gPlayer.stateFrames >= 3 && gPlayerActor.stats->unk0B == 0) {
            gPlayer.unk4CC = gPlayerActor.col->plats[0];
            if (gPlayerActor.col->plats[0] != NULL) {
                VSUB(&gPlayer.unk4C0, &gPlayerActor.pos, &gPlayerActor.col->plats[0]->act.pos);
            } else {
                gPlayer.unk4C0 = gPlayerActor.pos;
            }
        }
    }
    if (gPhysicsOn == 0) {
        actor->vel.x = actor->vel.y = actor->vel.z = 0.0f;
        actor->speed = 0.0f;
    }
    if (!(actor->flags & ACTOR_FLAG_SPIN)) {
        eulerToQuat(&actor->orient, &actor->rot.x);
    }
}
/* One frame of gravity and ground contact for an actor; returns 1 when it
 * slid on a slippery floor.  Under flag 0x18 it first re-finds what it stands
 * on; under flag 1 it falls, or is pushed out along the planes it touches.
 *
 * `d` is one variable with three jobs -- the drop passed to actorConfineToSphere
 * (built in two statements: the ROM's cvt.s.d and sub.s both write $f6), the
 * clamped fall speed of the two early exits, and the plane distance in the
 * last loop; written as temporaries the first lands in $f0 and the two
 * clamps under D_801EEB64 trade $f0/$f2 and cross-jump into one.  The three
 * vector lines that index unk010 and gSphereOffset go through VSUB/VADD: `&a[i]`
 * is pointer arithmetic, which puts the reduced index first in the addu.
 * The test that spares a thrown Glover or ball the half-gravity is the
 * positive one with nothing under it -- negated, fold turns its `|` into an
 * `&` of the opposite compares (sltu/and/bnez for the ROM's sltiu/or/beqz).
 * `pushOut` takes its first three terms as one `||` so that cse still follows
 * the Glover test into the third, which is why the ROM keeps the floor
 * pointer and its normal in registers there. */
static s32 actorCollideAndFall(Actor *actor) {
    Vec3f onPlane;
    Vec3f push;
    Vec3f v;
    s32 ret = 0;
    s32 pushes = 0;
    s32 i;
    s32 pushOut;
    f32 grav;
    f32 minY;
    f32 d;

    if (actor->flags & (ACTOR_FLAG_HIT_ACTORS | ACTOR_FLAG_HIT_WORLD)) {
        actor->speed = sqrtf(actor->vel.x * actor->vel.x + actor->vel.y * actor->vel.y + actor->vel.z * actor->vel.z);
        actor->col->plats[1] = actor->col->plats[0];
        actor->col->plats[0] = NULL;
        actor->col->plats[3] = actor->col->plats[2];
        actor->col->plats[2] = 0;
        if (actor->stats != NULL) {
            actor->stats->unk0B = 0;
        }
        actor->col->unk18A = 0;
        actorPlaceSpheres(actor);
        actorUpdateRadius(actor);
        if (actor->flags & ACTOR_FLAG_HIT_WORLD) {
            actorCollideWorld(actor);
        }
        if (actor->flags & ACTOR_FLAG_HIT_ACTORS) {
            actorCollideActors(actor);
        }
        if (actor->flags & ACTOR_FLAG_ROLL) {
            if (actor->kind == ACTOR_KIND_BALL) {
                if (gPlayer.catapult == NULL) {
                    if ((gPlayerActor.stats->state != 0xB) & (gPlayerActor.stats->state != PLAYER_STATE_ON_BALL)) {
                        if (actor->col->planes[0] != NULL) {
                            actorRoll(actor, 0.0f, 0.0f);
                        } else if (actor->col->unk18A != 0) {
                            actorRoll(actor, actor->vel.x, actor->vel.z);
                        }
                    }
                }
            } else {
                actorRollWithPlatform(actor);
            }
        }
        if (actor == &gPlayerActor) {
            if (gPlayer.catapult != NULL && gPlayer.catapult->cat->unk1A > 0) {
                if (gPlayerActor.stats->state == PLAYER_STATE_BALL) {
                    gBall.col->plats[0] = gPlayerActor.col->plats[0] = gPlayer.catapult;
                } else {
                    gPlayerActor.col->plats[0] = gPlayer.catapult;
                }
            }
            if (gPlayer.unk4BC != NULL) {
                gPlayerActor.col->plats[0] = gPlayer.unk4BC;
            }
            if (gPlayer.unk4D0 != NULL) {
                actor->col->plats[0] = gPlayer.unk4D0;
            }
        }
    }
    if (actor->flags & ACTOR_FLAG_GRAVITY) {
        if (gPhysicsOn != 1) {
            return ret;
        }
        if (actor->flags & ACTOR_FLAG_HALF_GRAVITY) {
            grav = gGravity / 2.0f;
        } else {
            grav = gGravity;
        }
        if (actor->flags & ACTOR_FLAG_NO_SPEED_CAP) {
            minY = -100000.0f;
        } else if (!(actor->flags & 0x200000) && actor->stats != NULL && actor->stats->unk09 != 0) {
            minY = -3.75f;
            grav /= 2.5;
        } else {
            minY = -15.0f;
        }
        if (actor == &gBall) {
            if (gBallState.state == BALL_STATE_INSIDE) {
                actorUpdateRadius(actor);
                actor->pos.x += actor->owner->pos.x;
                actor->pos.y += actor->owner->pos.y;
                actor->pos.z += actor->owner->pos.z;
                actor->pos.x -= actor->owner->prevPos.x;
                actor->pos.y -= actor->owner->prevPos.y;
                actor->pos.z -= actor->owner->prevPos.z;
                d = actor->owner->radius - 3.5;
                d -= actor->owner->stats->squash.f * 16.0f;
                actorConfineToSphere(actor, &actor->owner->pos,
                              d);
                actorRoll(actor, actor->vel.x, actor->vel.z);
            }
            for (i = 0; i < actor->col->unk18B; i++) {
                if (actor->col->planes[i] != NULL && actor->col->unk040[i] != 0) {
                    VSUB(&v, &actor->pos, &actor->col->unk010[i]);
                    if (actor->col->unk054[i] != 0) {
                        if (i == 0) {
                            v.x *= actor->col->planes[0]->n.y * gGravity / 15.0f;
                            v.y *= actor->col->planes[0]->n.y * gGravity / 15.0f;
                            v.z *= actor->col->planes[0]->n.y * gGravity / 15.0f;
                            vecXZAddTo(&actor->vel, &v);
                        }
                    } else {
                        v.x *= actor->speed * gGravity / 20.0f;
                        v.y *= actor->speed * gGravity / 20.0f;
                        v.z *= actor->speed * gGravity / 20.0f;
                        vecXZAddTo(&actor->vel, &v);
                        actorRoll(actor, actor->vel.x, actor->vel.z);
                    }
                }
            }
        }
        if (actor->col == NULL) {
            d = MAX(actor->vel.y - grav, minY);
            actor->vel.y = d;
            return 0;
        }
        for (i = 0; i < 4; i++) {
            if (actor->col->planes[i] != NULL && actor->col->planes[i]->n.y > 0.0f &&
                (actor->col->unk054[i] == 1 || actor->beh->bounce == 0.0f)) {
                break;
            }
        }
        if (actor == &gPlayerActor && (gPlayerActor.flags & ACTOR_FLAG_HIT_WORLD) && gPlayer.unk4E4 != NULL) {
            if (gPads[gPadPort].stickMag == 0.0f && gPlayerActor.col->planes[0] != NULL) {
                vec3AddScaled(&actor->vel, &D_801ED3C4, (Vec3f *)gPlayer.unk4E4, -gGravity);
                return ret;
            }
            vec3AccScaled(&gPlayerActor.vel, (Vec3f *)gPlayer.unk4E4, -gGravity);
        } else if (i == 4 || !(actor->flags & ACTOR_FLAG_HIT_WORLD)) {
            d = MAX(actor->vel.y - grav, minY);
            actor->vel.y = d;
        } else {
            if (D_801EEB64 != 0) {
                if (actor->col->planes[0] != NULL && gSurfTypes[actor->col->planes[0]->surf].grip < 1.0f) {
                    if (sqrtf(actor->vel.x * actor->vel.x + actor->vel.y * actor->vel.y + actor->vel.z * actor->vel.z) <
                        actor->beh->minSpeed) {
                        vec3AccScaled(&actor->vel, &actor->col->planes[0]->n, -grav);
                    }
                    ret = 1;
                    if ((actor == &gPlayerActor && gPads[gPadPort].stickMag != 0.0f) ||
                        (actor == &gBall &&
                         ((gPlayerActor.stats->state == PLAYER_STATE_BALL) | (gPlayerActor.stats->state == PLAYER_STATE_ON_BALL)) &&
                         gPads[gPadPort].stickMag != 0.0f)) {
                    } else {
                        actor->vel.y = MAX(actor->vel.y - grav / 2.0f, minY);
                    }
                } else {
                    actor->vel.y = MAX(actor->vel.y - grav, minY);
                }
            }
            push.x = push.y = push.z = 0.0f;
            for (i = 0; i < 4; i++) {
                if (actor->col->planes[i] != NULL && actor->col->planes[i]->n.y > 0.0f &&
                    (actor->col->unk054[i] == 1 || actor->beh->bounce == 0.0f)) {
                    if (gSurfTypes[actor->col->planes[i]->surf].grip < 1.0f ||
                        (actor == &gPlayerActor && gPlayerActor.stats->state == PLAYER_STATE_SLIDE) ||
                        actor->col->planes[i]->n.y <=
                            1.0f - (1.0f - actor->beh->slopeLimit) / gSurfTypes[actor->col->planes[i]->surf].slopeDiv) {
                        pushOut = 1;
                    } else if (actor->vel.y > 0.0f) {
                        pushOut = 1;
                    } else {
                        pushOut = 0;
                    }
                    if (pushOut) {
                        VADD(&v, &actor->pos, &gSphereOffset[actor->col->unk040[i]]);
                        d = -(v.x * actor->col->planes[i]->n.x +
                              (v.y - grav) * actor->col->planes[i]->n.y +
                              v.z * actor->col->planes[i]->n.z + actor->col->planes[i]->d);
                        onPlane.x = v.x + d * actor->col->planes[i]->n.x;
                        if ((actor == &gPlayerActor && gPads[gPadPort].stickMag != 0.0f &&
                             gPlayerActor.stats->state != PLAYER_STATE_SLIDE) ||
                            (actor == &gBall &&
                             ((gPlayerActor.stats->state == PLAYER_STATE_BALL) | (gPlayerActor.stats->state == PLAYER_STATE_ON_BALL)) &&
                             gPads[gPadPort].stickMag != 0.0f)) {
                            onPlane.y = v.y - grav * 0.65 * gSurfTypes[actor->col->planes[i]->surf].grip +
                                     d * actor->col->planes[i]->n.y;
                        } else {
                            onPlane.y = v.y - grav * gSurfTypes[actor->col->planes[i]->surf].grip +
                                     d * actor->col->planes[i]->n.y;
                        }
                        onPlane.z = v.z + d * actor->col->planes[i]->n.z;
                        VSUB(&v, &onPlane, &actor->col->unk010[i]);
                        if (v.y < 0.0f) {
                            pushes++;
                            push.x += v.x;
                            push.y += v.y;
                            push.z += v.z;
                        }
                    }
                }
            }
            if (pushes == 0) {
                return ret;
            }
            if (D_801EEB64 != 0) {
                vecXZAccScaled(&actor->vel, &push, 1.0 / (f32)pushes);
                return ret;
            }
            vec3AccScaled(&actor->vel, &push, 1.0 / (f32)pushes);
        }
    }
    return ret;
}
/* One tick of an actor's motion: move by the velocity, damp each axis, then
 * turn -- by the spin quaternion under flag 0x4000, otherwise each Euler
 * angle by its own rate, steering toward its target where the behaviour
 * block asks for it.
 *
 * The three position/velocity vectors are walked as arrays (the ROM's loop
 * is one pointer compared against actor + 0xC, and `i == 1` survives as a
 * compare against actor + 4).  The floor-friction term divides by
 * `(k < 1.0f) ? 1.0f : k`: fold distributes the divide over the ?: and
 * evaluates the dividend once, which is the ROM's sub.s in the branch's delay
 * slot with the div.s on one side only. */
static void actorMove(Actor *actor) {
    Quat turn;
    s32 i;

    for (i = 0; i < 3; i++) {
        (&actor->prevPos.x)[i] = (&actor->pos.x)[i];
        (&actor->pos.x)[i] += (&actor->vel.x)[i];
        if (actor->col != 0 && actor->col->planes[0] == 0 &&
            (actor->kind != ACTOR_KIND_PROJECTILE || (actor->flags & 0x200000)) && actor->kind != 0) {
            (&actor->vel.x)[i] *= 1.0f - (1.0f - actor->beh->damping) / 4.0f;
        } else if (i == 1 && !(actor->flags & ACTOR_FLAG_CAP_3D)) {
            (&actor->vel.x)[i] *= actor->beh->damping;
        } else if (actor->col != 0 && actor->col->planes[0] != 0) {
            (&actor->vel.x)[i] *=
                1.0f - (1.0f - actor->damping) / ((gSurfTypes[actor->col->planes[0]->surf].slip < 1.0f)
                                                   ? 1.0f
                                                   : gSurfTypes[actor->col->planes[0]->surf].slip);
        } else {
            (&actor->vel.x)[i] *= actor->damping;
        }
    }
    if (actor->flags & ACTOR_FLAG_SPIN) {
        axisAngleToQuat(&turn, &actor->spin);
        quatMul(&actor->orient, &turn, &actor->orient);
        actor->spin.w *= actor->beh->spinDamping;
    } else {
        for (i = 0; i < 3; i++) {
            (&actor->rot.x)[i] += actor->rotVel[i];
            (&actor->rot.x)[i] = angleWrap((&actor->rot.x)[i]);
            if (actor->beh->steer[i] != STEER_OFF) {
                actorSteerAngle(actor, i);
            }
            actor->rotVel[i] *= actor->beh->spinDamping;
            if (gPhysicsOn == 0) {
                actor->rotVel[i] = 0.0f;
            }
        }
    }
}

/* An actor standing on an armed trigger (stats->unk0C) is teleported.
 * stats->unk03 counts the shrink down; at zero the actor is moved -- onto
 * the trigger's platform, swapped with the other of Glover and the ball, or
 * to the trigger's own point -- and the camera, if it follows this actor, is
 * dragged along by the same step; then unk03 counts the grow back up.
 * unkBC is the actor's scale; the ball's is derived from its first
 * collision sphere's radius, in double. Returns 1 while shrinking.
 *
 * WHY THIS SOURCE:
 * - THE SPARK LOOP IS A LOOP THAT RUNS ONCE, `for (i = 0; i < 1; i++)`: the
 *   ROM keeps its counter in $s1 (`addu $s1,$zero,$zero` at 8015F0C4,
 *   `addiu $s1,$s1,1` at 8015F120) and hoists &pos into $s2 ahead of it.
 * - THE THREE RANDOM OFFSETS GO THROUGH ONE VARIABLE, r. At the third the
 *   ROM has `addiu $v0,$v0,-15` AHEAD of the `lwc1` of pos.z and of the
 *   next call's `li $a0,5` (8015F130..38), where the first two have
 *   lwc1-then-addiu. sched1 puts an insn directly in front of its consumer
 *   when it is the one assignment of its pseudo (x.i.sched: priority
 *   7f000001); at the third site the subtraction then lands behind the
 *   `li`, which has the same priority and the later position. With r set
 *   three times the subtraction is not promoted and the tie goes the ROM's
 *   way. Written in the expression (`pos.z += randInt(31) - 15`),
 *   through three variables, or through a variable at the third site only,
 *   those two words are exchanged: 540/542 each.
 * - the camera block uses the shared objects' members (gCamera.follow is
 *   the point the camera follows, .unk004.unk34 its own position;
 *   gCamEye.pos the eye's): the eye's x keeps a register, everything of
 *   the camera's is absolute. With the camera's position at offset 0 of an
 *   object of its own, as an earlier layout had it, this block is eight
 *   words short.
 * - the chained scale assignments store z, y, x off one value.
 * Scored 542/542 FULL MATCH. */
static s32 actorWarpUpdate(Actor *actor) {
    Vec3f pos;
    Trig *trig;
    s32 i;
    s32 jitter;

    if (actor->stats == 0) {
        return 0;
    }
    if (actor->stats->warp != 0) {
        for (i = 0; i < 1; i++) {
            pos = actor->pos;
            jitter = randInt(31) - 15;
            pos.x += jitter;
            jitter = randInt(31) - 15;
            pos.y += jitter;
            jitter = randInt(31) - 15;
            pos.z += jitter;
            pclSpawn(5, &pos, &D_801ED3C4, 0, 0);
        }
        if (actor->stats->warpTimer == 0) {
            trig = actor->stats->warp;
            actor->stats->warpTimer = -trig->growFrames;
            if (actor->stats->warpTimer == 0) {
                if (actor == &gBall) {
                    gBall.scale.x = gBall.scale.y = gBall.scale.z =
                        gBall.col->spheres[0].unk18 * 0.05 / 9.0;
                } else {
                    actor->scale.x = actor->scale.y = actor->scale.z = 0.05f;
                }
                actor->stats->warp = 0;
            }
            if (trig->plat != 0) {
                if (trig->plat->spin != 0) {
                    if (trig->plat->spin->angle.y != 0.0f) {
                        vec3RotateY(&pos, &trig->pos, trig->plat->spin->angle.y);
                    } else if (trig->plat->spin->angle.x != 0.0f) {
                        vec3RotateAxis(&pos, &trig->pos, trig->plat->spin->angle.x, 0);
                    } else if (trig->plat->spin->angle.z != 0.0f) {
                        vec3RotateAxis(&pos, &trig->pos, trig->plat->spin->angle.z, 2);
                    }
                    actor->pos.x = pos.x + trig->plat->act.pos.x;
                    actor->pos.y = pos.y + trig->plat->act.pos.y;
                    actor->pos.z = pos.z + trig->plat->act.pos.z;
                } else {
                    actor->pos.x = trig->pos.x + trig->plat->act.pos.x;
                    actor->pos.y = trig->pos.y + trig->plat->act.pos.y;
                    actor->pos.z = trig->pos.z + trig->plat->act.pos.z;
                }
                if (trig->flags & TRIG_ONTO_PLAT) {
                    actor->col->plats[1] = actor->col->plats[0] = trig->plat;
                    if (trig->plat->str != 0) {
                        actor->pos.y = trig->plat->act.pos.y +
                                        trig->plat->halfExt.y * trig->plat->act.scale.y / trig->plat->str->a.y;
                    } else {
                        actor->pos.y = trig->plat->act.pos.y + trig->plat->halfExt.y;
                    }
                }
            } else if (trig->flags & TRIG_SWAP) {
                if (actor == &gPlayerActor) {
                    pos = gBall.pos;
                    gBall.pos = gPlayerActor.pos;
                    gPlayerActor.pos = pos;
                    gBall.stats->warpTimer = -trig->growFrames;
                    gBall.stats->warp = trig;
                    gBall.col->spheres[0].unk18 = gBall.col->spheres[0].unk1C = 0.0f;
                } else if (actor == &gBall) {
                    pos = gBall.pos;
                    gBall.pos = gPlayerActor.pos;
                    gPlayerActor.pos = pos;
                    gPlayerActor.stats->warpTimer = -trig->growFrames;
                    gPlayerActor.stats->warp = trig;
                    gPlayerActor.scale.x = gPlayerActor.scale.y = gPlayerActor.scale.z = 0.0f;
                }
            } else {
                actor->pos = trig->pos;
            }
            if (gCamera.follow == &actor->pos) {
                gCamEye.pos.x += actor->pos.x;
                gCamEye.pos.y += actor->pos.y;
                gCamEye.pos.z += actor->pos.z;
                gCamEye.pos.x -= actor->prevPos.x;
                gCamEye.pos.y -= actor->prevPos.y;
                gCamEye.pos.z -= actor->prevPos.z;
                gCamera.lookAt.pos.x += actor->pos.x;
                gCamera.lookAt.pos.y += actor->pos.y;
                gCamera.lookAt.pos.z += actor->pos.z;
                gCamera.lookAt.pos.x -= actor->prevPos.x;
                gCamera.lookAt.pos.y -= actor->prevPos.y;
                gCamera.lookAt.pos.z -= actor->prevPos.z;
            }
            if (trig->flags & TRIG_STOP) {
                actor->vel.x = actor->vel.y = actor->vel.z = 0.0f;
            }
            actor->pos.y += actor->radius;
            actor->prevPos = actor->pos;
            sfxPlayAt(0x13E, &actor->pos, 100, 0x80);
            if (actor == &gPlayerActor) {
                powerUpEnd(3);
            }
            return 0;
        }
        if (actor->stats->warpTimer > 0) {
            actor->stats->warpTimer--;
            if (actor == &gBall) {
                gBall.scale.x = gBall.scale.y = gBall.scale.z =
                    (f32)(gBall.stats->warpTimer * 0.05 * gBall.col->spheres[0].unk18) /
                    (gBall.stats->warp->shrinkFrames * 9.0);
            } else {
                actor->scale.x = actor->scale.y = actor->scale.z =
                    (f32)(actor->stats->warpTimer * 0.05) / actor->stats->warp->shrinkFrames;
            }
            return 1;
        }
        actor->stats->warpTimer++;
        if (actor == &gBall) {
            gBall.scale.x = gBall.scale.y = gBall.scale.z =
                (f32)((gBall.stats->warp->growFrames + gBall.stats->warpTimer) * 0.05 *
                      gBall.col->spheres[0].unk18) /
                (gBall.stats->warp->growFrames * 9.0);
        } else {
            actor->scale.x = actor->scale.y = actor->scale.z =
                (f32)(actor->stats->warp->growFrames + actor->stats->warpTimer) * 0.05 / actor->stats->warp->growFrames;
        }
        if (actor->stats->warpTimer == 0) {
            if (actor == &gBall) {
                gBall.scale.x = gBall.scale.y = gBall.scale.z =
                    gBall.col->spheres[0].unk18 * 0.05 / 9.0;
            } else {
                actor->scale.x = actor->scale.y = actor->scale.z = 0.05f;
            }
            actor->stats->warp = 0;
        }
    }
    return 0;
}

/* Carry something along with the platform it stands on (standOn) or hangs from
 * (hangFrom): add the platform's pull (platVelocityAt), then its own movement
 * since last frame and that of every parent, then turn the position -- and
 * the velocity vel, and the facing rot/targetRot or the orientation orient --
 * about the platform's origin by however far each of its three angles
 * moved.  A platform with unk050 set or flags 0xA000 turns about all three
 * axes in turn; any other about the one axis that changed.
 *
 * What the ROM decided:
 *  - velAddPush is open-coded at 0x8015FABC while velRemovePush beside it
 *    is a call, so the first is `__inline` and the second is not.
 *  - `plat` is assigned in two arms, tested through standOn and hangFrom themselves
 *    (bnez $s0 / beqz $s4, with the copies in the delay slots).  Written
 *    `plat = standOn; if (plat == 0) ...` it shares standOn's register and the copy
 *    disappears (541/582 LCS).
 *  - the single-axis scan fills flat through an index, `flat[n++]`; a walking
 *    `f32 *p` is the same instructions with the three loop registers
 *    permuted (572/582).  flat's length is only known modulo 8 bytes.
 *  - the prototype above is kept on one line: tools/asm_processor.py takes
 *    the first line that names a function and does not end in `;` for its
 *    definition, and a wrapped prototype moved this function to the head of
 *    .text. */
void platCarry(Vec3f *pos, Vec3f *carryPos, Vec3f *vel, Vec3f *rot, Vec3f *targetRot, Quat *orient,
                   u8 steerY, s32 flags, Plat *standOn, Plat *hangFrom) {
    f32 flat[3];
    Quat turn;
    Vec3f rel;
    Vec3f push;
    Plat *plat;
    Plat *parent;
    f32 len;
    f32 ang;
    s32 n;
    s32 axis;
    s32 i;

    if (standOn != 0 && (standOn->flags & 0x200)) {
        if (standOn->spin != 0) {
            rel.x = pos->x - standOn->act.pos.x;
            rel.y = pos->y - standOn->act.pos.y;
            rel.z = pos->z - standOn->act.pos.z;
            vec3RotateY(&rel, &rel, standOn->spin->angle.y - standOn->spin->prevAngle.y);
            carryPos->x = rel.x + standOn->act.pos.x;
            carryPos->y = rel.y + standOn->act.pos.y;
            carryPos->z = rel.z + standOn->act.pos.z;
        } else {
            *carryPos = *pos;
        }
        platVelocityAt(&push, standOn, pos, 1);
        pos->x += push.x;
        pos->y += push.y;
        pos->z += push.z;
        if (hangFrom != standOn) {
            velRemovePush(&vel->x, &push.x);
        }
    }
    if (hangFrom != 0 && standOn != hangFrom && (hangFrom->flags & 0x200)) {
        platVelocityAt(&push, hangFrom, pos, 1);
        velAddPush(&vel->x, &push.x);
    }
    if (standOn != 0) {
        plat = standOn;
    } else if (hangFrom != 0) {
        plat = hangFrom;
    } else {
        return;
    }
    if (-10.0f < plat->act.pos.y - plat->act.prevPos.y) {
        pos->x += plat->act.pos.x;
        pos->y += plat->act.pos.y;
        pos->z += plat->act.pos.z;
        pos->x -= plat->act.prevPos.x;
        pos->y -= plat->act.prevPos.y;
        pos->z -= plat->act.prevPos.z;
        for (parent = plat->parent; parent != 0; parent = parent->parent) {
            pos->x += parent->act.pos.x;
            pos->y += parent->act.pos.y;
            pos->z += parent->act.pos.z;
            pos->x -= parent->act.prevPos.x;
            pos->y -= parent->act.prevPos.y;
            pos->z -= parent->act.prevPos.z;
        }
        if (plat->cat != 0 || (plat->flags & 0xA000)) {
            if (plat->spin->angle.y != plat->spin->prevAngle.y) {
                vec3RotateY(vel, vel, plat->spin->angle.y - plat->spin->prevAngle.y);
                if (!(flags & 0x20)) {
                    rot->y += plat->spin->angle.y - plat->spin->prevAngle.y;
                    targetRot->y += plat->spin->angle.y - plat->spin->prevAngle.y;
                }
                flat[0] = pos->x - plat->act.pos.x;
                flat[1] = pos->z - plat->act.pos.z;
                len = sqrtf(flat[0] * flat[0] + flat[1] * flat[1]);
                ang = angleWrap(atan2Table(flat[1], flat[0]) -
                                    (plat->spin->angle.y - plat->spin->prevAngle.y));
                flat[0] = len * cosf(ang);
                flat[1] = len * sinf(ang);
                pos->x = flat[0] + plat->act.pos.x;
                pos->z = flat[1] + plat->act.pos.z;
            }
            if (plat->spin->angle.x != plat->spin->prevAngle.x) {
                rel.x = pos->x - plat->act.pos.x;
                rel.y = pos->y - plat->act.pos.y;
                rel.z = pos->z - plat->act.pos.z;
                vec3RotateAxis(&rel, &rel, -plat->spin->angle.y, 1);
                flat[0] = rel.y;
                flat[1] = rel.z;
                len = sqrtf(flat[0] * flat[0] + flat[1] * flat[1]);
                ang = angleWrap(atan2Table(flat[1], flat[0]) +
                                    (plat->spin->angle.x - plat->spin->prevAngle.x));
                flat[0] = len * cosf(ang);
                flat[1] = len * sinf(ang);
                rel.y = flat[0];
                rel.z = flat[1];
                vec3RotateAxis(&rel, &rel, plat->spin->angle.y, 1);
                pos->x = plat->act.pos.x + rel.x;
                pos->y = plat->act.pos.y + rel.y;
                pos->z = plat->act.pos.z + rel.z;
            }
            if (plat->spin->angle.z != plat->spin->prevAngle.z) {
                rel.x = pos->x - plat->act.pos.x;
                rel.y = pos->y - plat->act.pos.y;
                rel.z = pos->z - plat->act.pos.z;
                vec3RotateAxis(&rel, &rel, -plat->spin->angle.y, 1);
                flat[0] = rel.x;
                flat[1] = rel.y;
                len = sqrtf(flat[0] * flat[0] + flat[1] * flat[1]);
                ang = angleWrap(atan2Table(flat[1], flat[0]) +
                                    (plat->spin->angle.z - plat->spin->prevAngle.z));
                flat[0] = len * cosf(ang);
                flat[1] = len * sinf(ang);
                rel.x = flat[0];
                rel.y = flat[1];
                vec3RotateAxis(&rel, &rel, plat->spin->angle.y, 1);
                pos->x = plat->act.pos.x + rel.x;
                pos->y = plat->act.pos.y + rel.y;
                pos->z = plat->act.pos.z + rel.z;
            }
        } else if (plat->spin != 0) {
            if (plat->spin->angle.y != plat->spin->prevAngle.y) {
                vec3RotateY(vel, vel, plat->spin->angle.y - plat->spin->prevAngle.y);
                if (flags & 0x4000) {
                    D_801ED3E0.w = plat->spin->angle.y - plat->spin->prevAngle.y;
                    axisAngleToQuat(&turn, &D_801ED3E0);
                    quatMul(orient, &turn, orient);
                } else if (steerY != 0) {
                    rot->y += plat->spin->angle.y - plat->spin->prevAngle.y;
                    targetRot->y += plat->spin->angle.y - plat->spin->prevAngle.y;
                }
            }
            axis = 10;
            n = 0;
            for (i = 0; i < 3; i++) {
                if ((&plat->spin->angle.x)[i] == (&plat->spin->prevAngle.x)[i]) {
                    flat[n++] = (&pos->x)[i] - (&plat->act.pos.x)[i];
                } else {
                    axis = i;
                }
            }
            if (axis != 10) {
                rel.x = pos->x - plat->act.pos.x;
                rel.y = pos->y - plat->act.pos.y;
                rel.z = pos->z - plat->act.pos.z;
                vec3RotateAxis(&rel, &rel, (&plat->spin->angle.x)[axis] - (&plat->spin->prevAngle.x)[axis], axis);
                pos->x = plat->act.pos.x + rel.x;
                pos->y = plat->act.pos.y + rel.y;
                pos->z = plat->act.pos.z + rel.z;
            }
        }
    }
}

/* Steer Euler angle axis toward its target the short way round, by at most
 * the behaviour block's turn rate and by the whole remaining difference
 * (halved for mode 1's divisor of 2) once that is smaller.
 *
 * Each step is one assignment with the choice inside it.  Written as an
 * if/else over two assignments the store address is not held in its own
 * register across the second angleDist call (the ROM's $s0 = $s3 copy in
 * the branch's delay slot) and the function comes out 4 words long. */
void actorSteerAngle(Actor *actor, s32 axis) {
    f32 div;
    f32 cur;

    div = 1.0f;
    if (actor->beh->steer[axis] == STEER_HALF) {
        div = 2.0f;
    }
    (&actor->targetRot.x)[axis] = angleWrap((&actor->targetRot.x)[axis]);
    if (angleDist((&actor->rot.x)[axis], (&actor->targetRot.x)[axis]) <= 0.01) {
        (&actor->rot.x)[axis] = (&actor->targetRot.x)[axis];
    } else {
        cur = (&actor->rot.x)[axis];
        if (cur < (&actor->targetRot.x)[axis]) {
            if ((&actor->targetRot.x)[axis] - cur > 3.141592654) {
                (&actor->rot.x)[axis] =
                    cur - ((actor->beh->turnSpeed > angleDist(cur, (&actor->targetRot.x)[axis]) / div)
                               ? angleDist((&actor->rot.x)[axis], (&actor->targetRot.x)[axis]) / div
                               : actor->beh->turnSpeed);
            } else {
                (&actor->rot.x)[axis] =
                    cur + ((actor->beh->turnSpeed > angleDist(cur, (&actor->targetRot.x)[axis]) / div)
                               ? angleDist((&actor->rot.x)[axis], (&actor->targetRot.x)[axis]) / div
                               : actor->beh->turnSpeed);
            }
        } else if ((&actor->targetRot.x)[axis] < cur) {
            if (cur - (&actor->targetRot.x)[axis] > 3.141592654) {
                (&actor->rot.x)[axis] =
                    cur + ((actor->beh->turnSpeed > angleDist(cur, (&actor->targetRot.x)[axis]) / div)
                               ? angleDist((&actor->rot.x)[axis], (&actor->targetRot.x)[axis]) / div
                               : actor->beh->turnSpeed);
            } else {
                (&actor->rot.x)[axis] =
                    cur - ((actor->beh->turnSpeed > angleDist(cur, (&actor->targetRot.x)[axis]) / div)
                               ? angleDist((&actor->rot.x)[axis], (&actor->targetRot.x)[axis]) / div
                               : actor->beh->turnSpeed);
            }
        }
    }
    (&actor->rot.x)[axis] = angleWrap((&actor->rot.x)[axis]);
}

/* Accelerate the actor by accel along its own heading and cap the ground
 * (XZ) speed at maxSpeed.
 *
 * The XZ length is written back into accel.  The ROM keeps it in $f22 -- a
 * callee-saved register although no call follows, and the one accel lived in
 * -- and a separate local lands in $f0 with the two parameters swapped
 * between $f20 and $f22 (36/93). */
void actorAccelForward(Actor *actor, f32 accel, f32 maxSpeed) {
    f32 yaw;

    yaw = actor->rot.y;
    actor->vel.x += accel * sinf(yaw);
    actor->vel.z += accel * cosf(yaw);
    actor->speed = sqrtf(actor->vel.x * actor->vel.x + actor->vel.y * actor->vel.y +
                        actor->vel.z * actor->vel.z);
    if (!(actor->flags & ACTOR_FLAG_NO_SPEED_CAP)) {
        accel = sqrtf(actor->vel.x * actor->vel.x + actor->vel.z * actor->vel.z);
        if (maxSpeed < accel) {
            actor->vel.x *= maxSpeed / accel;
            actor->vel.z *= maxSpeed / accel;
            actor->speed = sqrtf(actor->vel.x * actor->vel.x + actor->vel.y * actor->vel.y +
                                actor->vel.z * actor->vel.z);
        }
    }
}

/* Accelerate the actor by accel along the way it faces -- its quaternion when
 * flag 0x4000 says it has one, otherwise pitch then yaw -- and cap the speed
 * at maxSpeed.  actorCapSpeed is defined below this, so here it is a real call.
 *
 * `v.y = v.x = 0.0f`: the ROM stores the zero from an FP register, x first
 * (mtc1 $zero,$f0 / swc1 0x10 / swc1 0x14).  Two plain statements store
 * $zero directly, and the chain the other way round stores y first.  The yaw
 * is read before the pitch call and held in $f20 across it. */
void actorAccelFacing(Actor *actor, f32 accel, f32 maxSpeed) {
    Vec3f dir;
    f32 yaw;

    dir.y = dir.x = 0.0f;
    dir.z = 1.0f;
    if (actor->flags & ACTOR_FLAG_SPIN) {
        vec3RotateQuat(&dir, &dir, &actor->orient);
    } else {
        yaw = actor->rot.y;
        vec3RotateAxis(&dir, &dir, actor->rot.x, 0);
        vec3RotateY(&dir, &dir, yaw);
    }
    dir.x *= accel;
    dir.y *= accel;
    dir.z *= accel;
    actor->vel.x += dir.x;
    actor->vel.y += dir.y;
    actor->vel.z += dir.z;
    actorCapSpeed(actor, maxSpeed);
}

/* Refresh the actor's speed (unk74) from its velocity and, unless flag
 * 0x1000000 exempts it, scale the velocity down to maxSpeed.  The three divides
 * are written out: the ROM re-reads unk74 for the second and third.
 *
 * This and actorCapGroundSpeed are `__inline` without `static`: both exist here out
 * of line and are open-coded in actorAccelQuat, actorPushAlongHeading and
 * actorPushAlongHeadingXZ below, while actorAccelFacing above them makes a real call. */
__inline void actorCapSpeed(Actor *actor, f32 maxSpeed) {
    actor->speed = sqrtf(actor->vel.x * actor->vel.x + actor->vel.y * actor->vel.y +
                        actor->vel.z * actor->vel.z);
    if (!(actor->flags & ACTOR_FLAG_NO_SPEED_CAP) && maxSpeed < actor->speed) {
        actor->vel.x *= maxSpeed / actor->speed;
        actor->vel.y *= maxSpeed / actor->speed;
        actor->vel.z *= maxSpeed / actor->speed;
        actor->speed = sqrtf(actor->vel.x * actor->vel.x + actor->vel.y * actor->vel.y +
                            actor->vel.z * actor->vel.z);
    }
}

/* The ground-plane form: only the XZ speed is tested and only x and z are
 * scaled, by maxSpeed over the 3D speed already in unk74. */
__inline void actorCapGroundSpeed(Actor *actor, f32 maxSpeed) {
    if (!(actor->flags & ACTOR_FLAG_NO_SPEED_CAP) &&
        maxSpeed < sqrtf(actor->vel.x * actor->vel.x + actor->vel.z * actor->vel.z)) {
        actor->vel.x *= maxSpeed / actor->speed;
        actor->vel.z *= maxSpeed / actor->speed;
        actor->speed = sqrtf(actor->vel.x * actor->vel.x + actor->vel.y * actor->vel.y +
                            actor->vel.z * actor->vel.z);
    }
}

/* The same push along an arbitrary orientation, capped in 3D (cap3D) or on
 * the ground plane; both caps are open-coded here. */
void actorAccelQuat(Actor *actor, f32 accel, f32 maxSpeed, Quat *orient, s32 cap3D) {
    Vec3f dir;

    dir.y = dir.x = 0.0f;
    dir.z = 1.0f;
    vec3RotateQuat(&dir, &dir, orient);
    dir.x *= accel;
    dir.y *= accel;
    dir.z *= accel;
    actor->vel.x += dir.x;
    actor->vel.y += dir.y;
    actor->vel.z += dir.z;
    if (cap3D != 0) {
        actorCapSpeed(actor, maxSpeed);
    } else {
        actorCapGroundSpeed(actor, maxSpeed);
    }
}

/* Push actor by accel along pusher's heading, capped at maxSpeed in 3D ... */
void actorPushAlongHeading(Actor *pusher, Actor *actor, f32 accel, f32 maxSpeed) {
    actor->vel.x += accel * sinf(pusher->rot.y);
    actor->vel.z += accel * cosf(pusher->rot.y);
    actorCapSpeed(actor, maxSpeed);
}

/* ... and capped on the ground plane only. */
static void actorPushAlongHeadingXZ(Actor *pusher, Actor *actor, f32 accel, f32 maxSpeed) {
    actor->vel.x += accel * sinf(pusher->rot.y);
    actor->vel.z += accel * cosf(pusher->rot.y);
    actorCapGroundSpeed(actor, maxSpeed);
}

/* Is other within maxAngle radians of straight ahead of actor?  vecXZSub
 * leaves the XZ offset in d, atan2Table turns it into a bearing. */
s32 actorFacesActor(Actor *actor, Actor *other, f32 maxAngle) {
    Vec3f offset;

    vecXZSub(&offset, &other->pos, &actor->pos);
    if (angleDist(actor->rot.y, angleWrap(atan2Table(offset.x, offset.z))) < maxAngle) {
        return 1;
    }
    return 0;
}

/* The same test against a bare position. */
s32 actorFacesPoint(Actor *actor, Vec3f *point, f32 maxAngle) {
    Vec3f offset;

    vecXZSub(&offset, point, &actor->pos);
    if (angleDist(actor->rot.y, angleWrap(atan2Table(offset.x, offset.z))) < maxAngle) {
        return 1;
    }
    return 0;
}

/* Once a frame, after the actors have moved: Glover's two feelers, the
 * states in which Glover and the ball are tied to each other or to what holds
 * them, the ball's drag on a floor, and the camera's target, height and
 * sideways lead.
 *
 * ASSEMBLER RULE: byte-exact only with tools/fixup_asm.py's pass 0d (the pad
 * behind a multiply hoisted out of a `j`).  Both sites are in the ball's
 * drag, one per axis of VEC_SCALE_XZ(&gBall.vel, MIN(1.6 - d, 0.9)):
 *
 *     80161B08  mul.d  $f6,$f0,$f2        80161B60  mul.d  $f0,$f0,$f2
 *     80161B0C  j      0x80161B1C         80161B64  j      0x80161B74
 *     80161B10   nop                      80161B68   nop
 *     80161B14  nop      <- the pad       80161B6C  nop      <- the pad
 *     80161B18  mul.d  $f6,$f0,$f8        80161B70  mul.d  $f0,$f0,$f4
 *
 * Without the rule the function is two words short (1238 for 1240).
 *
 *  - two scratch floats: `f` ($f6: the stacking height, then the camera's
 *    angle off the back) and `d` ($f4: everything else).  The ball's drag
 *    takes ABS() of the dot product itself, so the ?: writes `d` in place
 *    (neg.s $f4,$f4); through a variable it goes by way of $f0.
 *  - `|= 1`, the VSUB, `&= ~0x18` in that order: flow drops the first of two
 *    stores to one address unless a load stands between them, and the ROM
 *    has both.
 *  - VCOPY of `&...unk58[i].unk00`, and VEC_SCALE_XZ for the two x/z scales:
 *    index first in the addu, and the x address held in a register.
 *  - the camera's two height steps compare `half > step`, so half is
 *    evaluated first; the second tests `y > unk0EC`, which is why y's
 *    address and not unk0EC's is the one formed there. */
void physicsLateUpdate(void) {
    Vec3f v;
    Vec3f w;
    Quat turn;
    s32 i;
    f32 f;
    f32 d;
    f32 max;
    f32 len;

    gCamera.lookAt.prevPos = gCamera.lookAt.pos;
    if (gGameState[0].level >= 0x2E) {
        return;
    }
    v.x = v.y = 0.0f;
    v.z = 5.0f;
    vec3RotateY(&v, &v, gPlayerActor.rot.y);
    VADD(&gPlayer.unk030.pos, &gPlayerActor.pos, &v);
    v.x = 0.0f;
    v.z = 18.0f;
    v.y = gProbeHeight;
    vec3RotateY(&v, &v, gPlayerActor.rot.y);
    VADD(&gPlayer.probe.pos, &gPlayerActor.pos, &v);
    if (gPlayerActor.stats->state == PLAYER_STATE_LEDGE_GRAB) {
        if (gPlayer.stateFrames < 0xC) {
            for (i = 0; i < 4; i++) {
                gPlayer.unk4D4[i] = gPlayerActor.col->planes[i];
            }
        } else {
            for (i = 0; i < 4; i++) {
                if (gPlayerActor.col->planes[i] != NULL && gPlayerActor.col->planes[i] != gPlayer.unk4D4[i]) {
                    playerSetState(PLAYER_STATE_LEDGE_DROP);
                    break;
                }
            }
        }
        gPlayerActor.vel.x = gPlayerActor.vel.y = gPlayerActor.vel.z = 0.0f;
    }
    if (gPlayerActor.stats->state == PLAYER_STATE_ON_BALL) {
        vecXZCopy(&gPlayerActor.pos, &gBall.pos);
        f = gBall.col->spheres[0].unk18 + gPlayerActor.col->spheres[0].unk18 + 2.0;
        if (gPlayerActor.pos.y - gBall.pos.y < f) {
            gPlayerActor.pos.y = gBall.pos.y + f - 5.0;
            if (gBall.vel.y > 0.0f) {
                gPlayerActor.vel.y = gBall.vel.y * 1.2;
            } else {
                gPlayerActor.vel.y = 0.0f;
            }
        }
    }
    if (gBallState.state == BALL_STATE_HELD) {
        gBallState.unk18 = 0;
        if (gBallState.holdSphere == -1) {
            if (gBallState.holder->actor.kind == 0x1E) {
                vecXZCopy(&gBallState.holder->actor.pos, &gBall.pos);
                vecXZCopy(&gBall.vel, &gBallState.holder->actor.vel);
                gBallState.holder->actor.vel.y = gBall.vel.y;
                gBallState.holder->actor.pos.y =
                    gBall.pos.y + gBall.col->spheres[0].unk18 +
                    gBallState.holder->actor.col->spheres[0].unk18 - gBallState.holder->actor.col->spheres[0].unk00.y - 5.0f;
            } else {
                vec3RotateY(&w, &gBallState.holdOffset, gBallState.holder->actor.rot.y);
                VADD(&v, &gBallState.holder->actor.pos, &w);
                VSUB(&w, &gBall.pos, &v);
                VSCALE(&w, 0.5);
                VSUB(&gBall.pos, &gBall.pos, &w);
            }
        } else {
            VCOPY(&gBall.pos, &gBallState.holder->actor.col->spheres[gBallState.holdSphere].unk00);
            vec3RotateQuat(&v, &gBallState.holdOffset, &gBallState.holder->actor.orient);
            VADD(&gBall.pos, &gBall.pos, &v);
            VADD(&gBall.pos, &gBall.pos, &gBallState.holder->actor.vel);
        }
        if (gBallState.holder->actor.kind == 0x1C) {
            vec3Normalize(&w);
            actorSquash(&gBall, &w, -3.0f, 0.5f);
            if (vec3Dist(&gBall.pos, &gBallState.holder->actor.pos) <
                gBallState.holder->actor.radius - 4.0f) {
                gBallState.state = BALL_STATE_INSIDE;
                gBall.flags |= ACTOR_FLAG_GRAVITY;
                VSUB(&gBall.vel, &gBall.pos, &gBall.prevPos);
                gBall.flags &= ~(ACTOR_FLAG_HIT_ACTORS | ACTOR_FLAG_HIT_WORLD);
            }
        } else {
            D_801ED3E0.w = gBallState.holder->actor.rot.y - gBallState.holderRot.y;
            axisAngleToQuat(&turn, &D_801ED3E0);
            quatMul(&gBall.orient, &turn, &gBall.orient);
        }
    }
    if (gPlayer.unk16 == 3 || gPlayer.unk16 == 4) {
        if (gPlayer.unk16 == 3) {
            playerLockInput(2);
            gPlayer.stateLock = 2;
            gPlayerActor.targetRot.y = gPlayer.ridden->rot.y;
        }
        if (gPlayer.rideSphere == -1) {
            if (gPlayer.ridden->flags & ACTOR_FLAG_SPIN) {
                vec3RotateQuat(&w, &gPlayer.rideOffset, &gPlayer.ridden->orient);
            } else {
                vec3RotateY(&w, &gPlayer.rideOffset, gPlayer.ridden->rot.y);
            }
            VADD(&v, &gPlayer.ridden->pos, &w);
            VSUB(&w, &gPlayerActor.pos, &v);
            if (gPlayer.unk16 != 4) {
                VSCALE(&w, 0.5);
            }
            VSUB(&gPlayerActor.pos, &gPlayerActor.pos, &w);
        } else {
            VCOPY(&gPlayerActor.pos, &gPlayer.ridden->col->spheres[gPlayer.rideSphere].unk00);
            vec3RotateQuat(&v, &gPlayer.rideOffset, &gPlayer.ridden->orient);
            VADD(&gPlayerActor.pos, &gPlayerActor.pos, &v);
        }
        gPlayerActor.vel = gPlayer.ridden->vel;
    }
    if (((gPlayerActor.stats->state == PLAYER_STATE_BALL) | (gPlayerActor.stats->state == 0xC)) || gPlayerActor.stats->state == 0xF) {
        playerEaseToPushSpot();
    }
    if ((gPlayerActor.stats->state == 0xB) | (gPlayerActor.stats->state == 0x2B)) {
        ballCarry();
        gBall.vel = gPlayerActor.vel;
    }
    if (gPlayerActor.stats->state == 0xE) {
        vecXZCopy(&gPlayerActor.pos, &gBall.pos);
        vecXZCopy(&gPlayerActor.vel, &gBall.vel);
        if (gBallState.unk104 == 0 && gPads[gPadPort].stickMag < 5.0f) {
            VEC_SCALE_XZ(&gBall.vel, 0.7);
        }
        d = gBall.pos.y - 6.0 + gBall.col->spheres[0].unk18;
        if (gPlayerActor.pos.y < d) {
            gPlayerActor.pos.y = d;
            if (gPlayerActor.vel.y < 0.0f) {
                gPlayerActor.vel.y = 0.0f;
            }
        }
    } else if (gCamera.unk1A4 != 0 &&
               (gCamera.follow != &gPlayerActor.pos || gPlayerActor.stats->state != 0xB)) {
        vec3AccScaled(&gCamera.lookAt.pos, gCamera.lead, 0.4f);
    }
    if (gBall.speed != 0.0f && gBall.col->unk189 == 0 &&
        ((gPlayerActor.stats->state != PLAYER_STATE_BALL) & (gPlayerActor.stats->state != 0xE)) && gBall.col->unk188 != 0 &&
        gBall.col->planes[0] != NULL && gBall.col->planes[0]->n.y > 0.9) {
        d = ABS(VDOT(&gBall.vel, &gBall.col->planes[0]->n));
        d /= gBall.speed;
        VEC_SCALE_XZ(&gBall.vel, MIN(1.6 - d, 0.9));
    }
    if (gCamera.unk1A4 != 0) {
        camFaceLookAt();
        if (gCamera.shotTimer == 0 && gCamera.unk1B8 == 0) {
            if (gCamera.follow == &gPlayerActor.pos && ballCameraWanted()) {
                gCamera.follow = &gBall.pos;
                gCamera.lead = &gBall.vel;
            } else if (gCamera.follow == &gBall.pos &&
                       ((gPlayerActor.stats->state == 0xB) | (gPlayerActor.stats->state == 0x10))) {
                gCamera.follow = &gPlayerActor.pos;
                gCamera.lead = &gPlayerActor.vel;
            }
            if ((gCamera.follow == &gPlayerActor.pos || gCamera.follow == &gBall.pos) &&
                gPlayerActor.stats->state == 0xE) {
                gCamera.unk0EC = gBall.pos.y + (gPlayerActor.pos.y - gBall.pos.y) / 2.0f;
            } else {
                gCamera.unk0EC = gCamera.follow->y + gCamera.unk0E8;
            }
            gCamera.unk0E8 = gCamera.dist / 11.0f;
            if (gCamera.lookAt.pos.y < gCamera.unk0EC) {
                gCamera.lookAt.pos.y +=
                    (gCamera.unk174 / 2.0f > (gCamera.unk0EC - gCamera.lookAt.pos.y) / 3.0f)
                        ? (gCamera.unk0EC - gCamera.lookAt.pos.y) / 3.0f
                        : gCamera.unk174 / 2.0f;
            }
            if (gCamera.lookAt.pos.y > gCamera.unk0EC) {
                gCamera.lookAt.pos.y -=
                    (gCamera.unk174 / 2.0f > (gCamera.lookAt.pos.y - gCamera.unk0EC) / 3.0f)
                        ? (gCamera.lookAt.pos.y - gCamera.unk0EC) / 3.0f
                        : gCamera.unk174 / 2.0f;
            }
            gCamEye.vel.y *= 0.8;
            if (gCamera.unk1B4 != 0 && gGameState[0].cameoActive == 0) {
                if (gPlayerActor.stats->state != PLAYER_STATE_ON_BALL) {
                    d = angleDiff(gCamEye.rot.y, angleWrap(gPlayerActor.rot.y + 3.141592654));
                } else {
                    d = angleDiff(gCamEye.rot.y, gPlayerActor.rot.y);
                }
                f = ABS(3.141592654 - ABS(d));
                if (f < 0.4 || f > 2.741592654) {
                    gCamera.unk180 = 0.0f;
                } else if ((f > 0.5 && f < 2.641592654) || (f < 2.641592654 && f > 0.5)) {
                    if (d > 0.0f) {
                        gCamera.unk180 = MIN(gCamera.dist / 10.0f, 40.0f);
                    } else {
                        gCamera.unk180 = MAX(-40.0f, -gCamera.dist / 10.0f);
                    }
                }
                d = (gCamera.unk180 - gCamera.unk17C) / 10.0f;
                if (d > 0.0f) {
                    d = MIN(d, 0.5);
                } else {
                    d = MAX(-0.5, d);
                }
                gCamera.unk184 = (gCamera.unk184 + d) * 0.6;
                gCamera.unk17C += gCamera.unk184;
                v.x = gCamera.unk17C;
                v.y = 0.0f;
                v.z = 0.0f;
                vec3RotateY(&v, &v, gCamEye.rot.y);
            } else {
                v.x = v.y = v.z = 0.0f;
            }
        } else {
            v.x = v.y = v.z = 0.0f;
        }
        if (gCamera.unk1B8 == 0) {
            vecXZSub(&w, gCamera.follow, &gCamera.lookAt.pos);
            vecXZAddTo(&w, &v);
            if (gCamera.unk178 != 0) {
                gCamera.unk178--;
            } else if (gCamera.unk174 < 20.0f) {
                gCamera.unk174 += MIN((20.0f - gCamera.unk174) / 8.0f, 1.0f);
            }
            max = gCamera.unk174;
            len = sqrtf(w.x * w.x + w.z * w.z);
            if (max < len) {
                vecXZAccScaled(&gCamera.lookAt.pos, &w, max / len);
            } else {
                vecXZAddTo(&gCamera.lookAt.pos, &w);
            }
        }
        gCamera.unk1B4 = 1;
    }
}

/* An actor has touched a surface: if the surface carries a live trigger that
 * applies to this kind of actor in Glover's current state, arm it in the
 * actor's stats block (and in Glover's and the ball's when one stands in for
 * the other) and play the trigger sound.  Returns whether it fired.
 *
 * Glover is gPlayerActor and the ball gBall, both actor records, and the
 * ROM says the words this function reaches are their members rather than
 * free-standing globals: `gPlayerActor.flags &= ~ACTOR_FLAG_HALF_GRAVITY` forms the address once
 * and uses 0($v0) twice, and gPlayerActor.stats is re-read after the word
 * store through it at 0x801624F0, which a bare scalar pointer would survive.
 * playerHoldsBall is open-coded at 0x801622A4. */
s32 actorTouchWarp(Actor *actor, Surf *surf) {
    Trig *trig;

    if (surf->unk4C != 0) {
        if (surf->unk4C->live != 1) {
            return 0;
        }
        trig = surf->unk4C;
        if ((actor->kind == ACTOR_KIND_GLOVER && (trig->flags & TRIG_GLOVER) && !playerHoldsBall() &&
             gPlayerActor.stats->state != PLAYER_STATE_ON_BALL && gPlayerActor.stats->state != 6) ||
            (actor->kind == ACTOR_KIND_BALL &&
             (((trig->flags & TRIG_BALL) && gPlayerActor.stats->state != 5 && gPlayerActor.stats->state != PLAYER_STATE_BALL) ||
              (gPlayerActor.stats->state == PLAYER_STATE_BALL && (trig->flags & TRIG_BALL_IN_PLAY)))) ||
            ((trig->flags & TRIG_OTHERS) && actor->kind != 3 && actor->kind != ACTOR_KIND_PROJECTILE)) {
            if (actor == &gBall) {
                switch (gPlayerActor.stats->state) {
                case 0xE:
                    playerSetState(9);
                    gPlayerActor.flags &= ~ACTOR_FLAG_HALF_GRAVITY;
                    break;
                case PLAYER_STATE_ON_BALL:
                    playerSetState(PLAYER_STATE_WALK);
                    gBall.owner = 0;
                    break;
                }
            } else if (actor == &gPlayerActor) {
                gPlayerStats[PSTAT_HURT_FRAMES] = 0;
                gPlayerActor.alpha = 100;
            }
            if (gPlayerActor.stats->state == PLAYER_STATE_BALL && (actor == &gPlayerActor || actor == &gBall)) {
                if (gPlayerActor.stats->warp != 0) {
                    return 0;
                }
                if (gBall.stats->warp != 0) {
                    return 0;
                }
                gPlayerActor.stats->warp = trig;
                gPlayerActor.stats->warpTimer = trig->shrinkFrames;
                gBall.stats->warp = trig;
                gBall.stats->warpTimer = trig->shrinkFrames;
            } else {
                if (trig->flags & TRIG_SWAP) {
                    gPlayer.unk504 = trig->shrinkFrames + trig->growFrames;
                    if (actor == &gPlayerActor) {
                        gBall.stats->warp = trig;
                        gBall.stats->warpTimer = trig->shrinkFrames + 1;
                    } else if (actor == &gBall) {
                        gPlayerActor.stats->warp = trig;
                        gPlayerActor.stats->warpTimer = trig->shrinkFrames + 1;
                    }
                }
                actor->stats->warp = trig;
                actor->stats->warpTimer = trig->shrinkFrames;
            }
            sfxPlayAt(0x13D, &actor->pos, 100, 0x80);
            return 1;
        }
    }
    return 0;
}

/* Free the actor's sub-blocks selected by blocks, one bit each.  `__inline`
 * without `static`: actorFree carries a copy with blocks = 0x1F folded
 * through, so all five frees there are unconditional. */
__inline void actorFreeBlocks(Actor *actor, s32 blocks) {
    if (actor->model != 0) {
        jfree(&actor->statMtx);
    }
    if (blocks & 1) {
        jfree(&actor->beh);
    }
    if (blocks & 2) {
        jfree(&actor->col);
    }
    if (blocks & 4) {
        jfree(&actor->anim);
    }
    if (blocks & 8) {
        jfree(&actor->shadow);
    }
    if (blocks & 0x10) {
        jfree(&actor->stats);
    }
}

/* Free the deform buffer of every node in a model tree, children first. */
void modelFreeDeform(MdlNode *node) {
    if (node->child != 0) {
        modelFreeDeform(node->child);
    }
    if (node->next != 0) {
        modelFreeDeform(node->next);
    }
    jfree(&node->mesh->uvsSaved);
}

/* Free every sprite of a model tree, logging each.  `__inline`: actorFree
 * carries a copy, and the format string is emitted once, here; static,
 * since nothing outside this file calls it (byte-identical either way). */
static __inline void modelFreeSprites(MdlNode *node) {
    s32 i;

    if (node->sub != 0) {
        for (i = 0; i < node->nSub; i++) {
            jfree(&node->sub[i].unk04);
            debugPrint(sprintf(gDebugBuf, "Freeing sprite %d from %s\n", i, node->name));
        }
    }
    if (node->child != 0) {
        modelFreeSprites(node->child);
    }
    if (node->next != 0) {
        modelFreeSprites(node->next);
    }
}

/* Destroy an actor: unlink it, free all five sub-blocks, its model's sprites
 * and its unkE0 buffer, then the record itself.  actor's address is taken for
 * that last free, so it lives in its home slot and is reloaded after every
 * call. */
void actorFree(Actor *actor) {
    actorUnlink(actor);
    actorFreeBlocks(actor, 0x1F);
    if (actor->model != 0) {
        if (actor->model->root != 0) {
            modelFreeSprites(actor->model->root);
        }
        jfree(&actor->planes);
    }
    jfree(&actor);
}

/* Push the actor by accel along the direction D_801ED3E0 (an axis and an
 * angle, the angle set here from angle) tilted so that "up" is the surface
 * normal normal.  A normal pointing straight down has no cross product to tilt
 * about, so it is a half turn about x with the angle mirrored.
 *
 * tiltAxis.w is assigned before tiltAxis.x: the period assembler pooled pi ahead of 1.0
 * (0x80107484, 0x80107488), and the order of the pool is the order of the
 * li.s macros in cc1's output. */
void actorAccelOnSurface(Actor *actor, Vec3f *normal, f32 accel, f32 maxSpeed, f32 angle, s32 cap3D) {
    Quat dir;
    Quat tilt;
    Quat tiltAxis;

    if (normal->y == -1.0f) {
        D_801ED3E0.w = angleWrap(6.283185308 - angle);
        tiltAxis.w = 3.1415927f;
        tiltAxis.xyz.x = 1.0f;
        tiltAxis.xyz.y = 0.0f;
        tiltAxis.xyz.z = 0.0f;
    } else {
        D_801ED3E0.w = angle;
        vecXZPerp((Vec3f *)&tiltAxis, normal);
        vecXZNormalize((Vec3f *)&tiltAxis);
        tiltAxis.w = acosTable(normal->y);
    }
    axisAngleToQuat(&dir, &D_801ED3E0);
    axisAngleToQuat(&tilt, &tiltAxis);
    quatMul(&dir, &tilt, &dir);
    actorAccelQuat(actor, accel, maxSpeed, &dir, cap3D);
}

/* The same with the caller's own orientation in place of D_801ED3E0. */
static void actorAccelOnSurfaceQuat(Actor *actor, Vec3f *normal, f32 accel, f32 maxSpeed, Quat *orient, s32 cap3D) {
    Quat dir;
    Quat tilt;
    Quat tiltAxis;

    dir = *orient;
    if (normal->y == -1.0f) {
        tiltAxis.w = 3.1415927f;
        tiltAxis.xyz.x = 1.0f;
        tiltAxis.xyz.y = 0.0f;
        tiltAxis.xyz.z = 0.0f;
    } else {
        vecXZPerp((Vec3f *)&tiltAxis, normal);
        vecXZNormalize((Vec3f *)&tiltAxis);
        tiltAxis.w = acosTable(normal->y);
    }
    axisAngleToQuat(&tilt, &tiltAxis);
    quatMul(&dir, &tilt, &dir);
    actorAccelQuat(actor, accel, maxSpeed, &dir, cap3D);
}

/* Give the actor a random unit spin axis: three components in -10..10,
 * normalised by vec3Normalize. */
void actorRandomSpinAxis(Actor *actor) {
    actor->spin.xyz.x = randInt(21) - 10;
    actor->spin.xyz.y = randInt(21) - 10;
    actor->spin.xyz.z = randInt(21) - 10;
    vec3Normalize(&actor->spin.xyz);
}

