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
 * Eight functions here are `__inline` -- eulerToQuat, func_8015C4C8,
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
f32 D_801EEB68 = 3.0f;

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
void modelAllocSprites(MdlNode *arg0);
__inline void modelUnlinkSprites(MdlNode *arg0, s32 arg1);
static void velRemovePush(f32 *arg0, f32 *arg1);
static s32 actorCollideAndFall(Actor *arg0);
static void actorMove(Actor *arg0);
static s32 actorWarpUpdate(Actor *arg0);
static void actorPushAlongHeadingXZ(Actor *arg0, Actor *arg1, f32 arg2, f32 arg3);
s32 actorTouchWarp(Actor *arg0, Surf *arg1);
void modelFreeDeform(MdlNode *arg0);
static __inline void modelFreeSprites(MdlNode *arg0);
static void actorAccelOnSurfaceQuat(Actor *arg0, Vec3f *arg1, f32 arg2, f32 arg3, Quat *arg4, s32 arg5);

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
__inline void eulerToQuat(Quat *arg0, f32 *arg1) {
    Quat sp10;
    Quat sp20;
    s32 i;

    *arg0 = D_801ED3D0;
    for (i = 0; i < 3; i++) {
        if (arg1[gEulerOrder[i]] != 0.0f) {
            switch (gEulerOrder[i]) {
            case 0:
                sp10.xyz.x = 1.0f;
                sp10.xyz.y = 0.0f;
                sp10.xyz.z = 0.0f;
                break;
            case 1:
                sp10.xyz.x = 0.0f;
                sp10.xyz.y = 1.0f;
                sp10.xyz.z = 0.0f;
                break;
            case 2:
                sp10.xyz.x = 0.0f;
                sp10.xyz.y = 0.0f;
                sp10.xyz.z = 1.0f;
                break;
            }
            sp10.w = arg1[gEulerOrder[i]];
            axisAngleToQuat(&sp20, &sp10);
            quatMul(arg0, arg0, &sp20);
        }
    }
}

/* Is Glover, with the ball in hand, in one of the states that hold him in
 * place?  `__inline` without `static`: out of line here and open-coded in
 * actorTouchWarp. */
__inline s32 func_8015C4C8(void) {
    s16 var;

    if (gPlayer.unk23 == 0 && gBall.owner == &gPlayerActor) {
        var = gPlayerActor.stats->state;
        if (var == PLAYER_STATE_BALL || var == 5) {
            return 1;
        }
        if (var == 11 || var == 12) {
            return 1;
        }
        if (var == 14 || var == 15) {
            return 1;
        }
        if (var == 16 || var == 43) {
            return 1;
        }
        if (var == 33) {
            return 1;
        }
    }
    return 0;
}

void modelAllocSprites(MdlNode *arg0) {
    s32 i;
    Spr *sp;

    if (arg0->nSub > 0) {
        for (i = 0; i < arg0->nSub; i++) {
            sp = (Spr *)jalloc(0x38, 1, "Obj_Sprite");
            sp->pic = arg0->sub[i].unk00;
            sp->pos = D_801ED3C4;
            if ((arg0->sub[i].unk16 & 8) == 0) {
                arg0->sub[i].unk16 |= 8;
                if (sp->pic->width == 0x10) {
                    arg0->sub[i].unk0E = arg0->sub[i].unk0E * 2;
                }
                if (sp->pic->height == 0x10) {
                    arg0->sub[i].unk10 = arg0->sub[i].unk10 * 2;
                }
            }
            sp->b = 0xFF;
            sp->g = 0xFF;
            sp->r = 0xFF;
            sp->a = 0x80;
            if (arg0->alpha < 0xFF) {
                sp->flags = 1;
            } else {
                sp->flags = 0;
            }
            sp->offsetX = -sp->pic->width / 2;
            sp->offsetY = -sp->pic->height / 2;
            sprLink(sp, 0);
            arg0->sub[i].unk04 = sp;
        }
    }
    if (arg0->child != 0) {
        modelAllocSprites(arg0->child);
    }
    if (arg0->next != 0) {
        modelAllocSprites(arg0->next);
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

void actorSortInsert(Actor *arg0) {
    Actor *p;

    if (D_80269F70.count != 0) {
        for (p = &D_80269F70.sentinel; p != D_80269F70.sentinel.sortPrev; p = p->sortNext) {
            if (arg0->eyeDistSq < p->eyeDistSq) {
                break;
            }
        }
    } else {
        p = &D_80269F70.sentinel;
    }
    D_80269F70.count += 1;
    arg0->sortNext = p;
    arg0->sortPrev = p->sortPrev;
    p->sortPrev->sortNext = arg0;
    p->sortPrev = arg0;
}

void actorLink(Actor *arg0) {
    Actor *p;
    Actor *q;
    MdlNode *o;

    p = gActors.sentinel.next;
    if (arg0->next == 0) {
        if ((arg0->flags & ACTOR_FLAG_NO_PLANES) == 0) {
            q = gPlaneActorList.sentinel.planeNext;
            gPlaneActorList.count += 1;
            arg0->planeNext = q;
            arg0->planePrev = q->planePrev;
            q->planePrev->planeNext = arg0;
            q->planePrev = arg0;
        }
        if (arg0->model != 0) {
            o = arg0->model->root;
            if ((o->flags.h.h32 & 2) != 0) {
                p = &gActors.sentinel;
            }
            if (o != 0) {
                modelAllocSprites(o);
            }
        }
        gActors.count += 1;
        arg0->next = p;
        arg0->prev = p->prev;
        p->prev->next = arg0;
        p->prev = arg0;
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
void actorUpdateRadius(Actor *arg0) {
    Vec3f d;
    f32 max;
    f32 r;
    s32 i;

    max = 0.0f;
    for (i = 0; i < arg0->col->unk18B; i++) {
        if (arg0->col->spheres[i].flags & 0x10) {
            VSUB(&d, &arg0->pos, &arg0->col->spheres[i].unk00);
            r = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
        } else {
            r = sqrtf(arg0->col->spheres[i].unk00.x * arg0->col->spheres[i].unk00.x +
                      arg0->col->spheres[i].unk00.y * arg0->col->spheres[i].unk00.y +
                      arg0->col->spheres[i].unk00.z * arg0->col->spheres[i].unk00.z);
        }
        r += arg0->col->spheres[i].unk18;
        if (max < r) {
            max = r;
        }
    }
    arg0->radius = max;
}

/* Unlink every sprite of a model tree from the draw list, and with arg1 set
 * free them too.  `__inline` without `static`: the ROM has this out of line
 * here and also open-coded once in actorUnlink, with the arg1 test folded
 * away and the two recursive calls left as calls. */
__inline void modelUnlinkSprites(MdlNode *arg0, s32 arg1) {
    s32 i;

    if (arg0->sub != 0) {
        for (i = 0; i < arg0->nSub; i++) {
            if (arg0->sub[i].unk04 != 0) {
                sprUnlink(arg0->sub[i].unk04);
            }
            if (arg1 != 0) {
                jfree(&arg0->sub[i].unk04);
            }
        }
    }
    if (arg0->child != 0) {
        modelUnlinkSprites(arg0->child, arg1);
    }
    if (arg0->next != 0) {
        modelUnlinkSprites(arg0->next, arg1);
    }
}

/* Take an actor off the two lists actorLink put it on and unlink its
 * model's sprites.  The counts are the sentinels' own unkE4, addressed as
 * members (one `la` and two uses at 0($v1)). */
void actorUnlink(Actor *arg0) {
    if (arg0->next != 0) {
        arg0->prev->next = arg0->next;
        arg0->next->prev = arg0->prev;
        gActors.count -= 1;
        arg0->next = 0;
    }
    if (arg0->planeNext != 0) {
        arg0->planePrev->planeNext = arg0->planeNext;
        arg0->planeNext->planePrev = arg0->planePrev;
        gPlaneActorList.count -= 1;
        arg0->planeNext = 0;
    }
    if (arg0->model != 0) {
        if (arg0->model->root != 0) {
            modelUnlinkSprites(arg0->model->root, 0);
        }
    }
}

/* Add arg1 to arg0 where they oppose; otherwise take, per axis, whichever is
 * larger in arg1's direction.  The vectors are indexed as arrays: the ROM's
 * loop bound is a signed `slt` on the walking pointer, which is what loop.c
 * leaves of an `s32 i < 3` once the counter is eliminated.  `__inline`
 * without `static`: platCarry carries a copy. */
__inline void velAddPush(f32 *arg0, f32 *arg1) {
    s32 i;

    if (arg0[0] * arg1[0] + arg0[1] * arg1[1] + arg0[2] * arg1[2] < 0.0f) {
        arg0[0] += arg1[0];
        arg0[1] += arg1[1];
        arg0[2] += arg1[2];
    } else {
        for (i = 0; i < 3; i++) {
            if ((0.0f < arg1[i] && arg0[i] < arg1[i]) || (arg1[i] < 0.0f && arg1[i] < arg0[i])) {
                arg0[i] = arg1[i];
            }
        }
    }
}

/* The counterpart: subtract arg1 from arg0, cancelling any axis on which
 * arg0 already runs past arg1 in arg1's direction. */
static void velRemovePush(f32 *arg0, f32 *arg1) {
    s32 i;

    if (arg0[0] * arg1[0] + arg0[1] * arg1[1] + arg0[2] * arg1[2] < 0.0f) {
        arg0[0] -= arg1[0];
        arg0[1] -= arg1[1];
        arg0[2] -= arg1[2];
    } else {
        for (i = 0; i < 3; i++) {
            if ((0.0f < arg1[i] && arg0[i] < arg1[i]) || (arg1[i] < 0.0f && arg1[i] < arg0[i])) {
                arg0[i] = 0.0f;
            } else {
                arg0[i] -= arg1[i];
            }
        }
    }
}

/* The velocity a platform imparts to something at arg2, stored into arg0
 * (arg3) or added to it.  A platform with no pull just hands over its own
 * motion, turned by its orientation when it has a parent; one with a pull
 * (unk068) drags toward (positive) or away from its centre on the ground
 * plane, never faster than the pull and never past the centre. */
void platVelocityAt(Vec3f *arg0, Plat *arg1, Vec3f *arg2, s32 arg3) {
    Vec3f v;
    f32 len;

    if (arg1->unk68 == 0.0f) {
        if (arg1->spin != 0) {
            vec3RotateQuat(&v, &arg1->unk5C, &arg1->act.orient);
        } else {
            v = arg1->unk5C;
        }
    } else {
        vecXZAdd(&v, &arg1->act.pos, &arg1->unk5C);
        vecXZSub(&v, &v, arg2);
        len = sqrtf(v.x * v.x + v.z * v.z);
        if (len == 0.0f) {
            return;
        }
        v.x *= 1.0f / len;
        v.z *= 1.0f / len;
        if (0.0f < arg1->unk68) {
            len = (arg1->unk68 < len) ? arg1->unk68 : len;
        } else {
            len = (arg1->unk68 < -len) ? -len : arg1->unk68;
        }
        v.x *= len;
        v.z *= len;
        v.y = 0.0f;
    }
    if (arg3 != 0) {
        *arg0 = v;
    } else {
        arg0->x += v.x;
        arg0->y += v.y;
        arg0->z += v.z;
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
 *  - the tail is eulerToQuat(&arg0->unk9C, &arg0->unk78.x) open-coded.
 *  - `len` first holds the pulse's sine and `j` counts both the settled
 *    scales and the spheres: one $f6 and one $a1 in the ROM for each pair.
 *  - `i = 0` stands before the test that guards the ground scan, so the
 *    scan's first `(floor != NULL) & (i < 4)` is computed, not folded: its
 *    label is reached from both arms of that test and cse stops there. */
void actorUpdate(Actor *arg0) {
    f32 len;
    f32 lim;
    s32 i;
    s32 j;

    if (arg0->pos.y < -10000.0f) {
        arg0->pos.y = -10000.0f;
    }
    if (arg0->unk22 == 2) {
        arg0->unk22 = 0;
        actorUnlink(arg0);
        if (arg0->stats != NULL && arg0->stats->enemyIndex != -1 &&
            gNmes[arg0->stats->enemyIndex].ai.effectTime[2] != 0) {
            nmeFreeModel((Nme *)arg0, 0x3A);
            objFind(&arg0->model, crcString(gNmeModelNames[gNmes[arg0->stats->enemyIndex].actor.kind]),
                          gNmeModelNames[gNmes[arg0->stats->enemyIndex].actor.kind], 1);
            gNmes[arg0->stats->enemyIndex].ai.flags &= ~0x10;
            nmeChangeType(&gNmes[arg0->stats->enemyIndex], arg0->kind);
            nmeSetStep(&gNmes[arg0->stats->enemyIndex], 0, 1);
            arg0->anim->frame = 1.0f;
            arg0->unk22 = 0;
            actorUnlink(arg0);
            gNmes[arg0->stats->enemyIndex].ai.effectTime[2] = 0;
        }
        return;
    }
    if (arg0->stats != NULL && arg0->stats->squash.f != 0.0f) {
        if (arg0->stats->squashFrame >= 0) {
            if (arg0->beh->squashFreq > 0.0f) {
                len = sineWave(arg0->beh->squashFreq, arg0->beh->squashFreq * 1.570796327 + arg0->stats->squashFrame * 10, 0);
            } else {
                len = sineWave(-arg0->beh->squashFreq,
                                  arg0->beh->squashFreq * -0.5235987756666667 + arg0->stats->squashFrame * 10, 0);
            }
            arg0->stats->squash.f *= arg0->beh->squashDecay;
            if (arg0->stats->squashFrame++ >= 5 && arg0->stats->squash.f < arg0->beh->squashStop) {
                arg0->stats->squash.f = 0.0f;
                arg0->stats->stretchXZ = 1.0f;
                arg0->stats->stretchY = 1.0f;
            } else {
                len *= arg0->stats->squash.f;
                arg0->stats->stretchXZ = len + 1.0f;
                arg0->stats->stretchY = 1.0f - len;
            }
        } else {
            j = 0;
            for (i = 0; i < 2; i++) {
                (&arg0->stats->stretchXZ)[i] -= ((&arg0->stats->stretchXZ)[i] - 1.0f) / 2.0f;
                if (ABS((&arg0->stats->stretchXZ)[i] - 1.0f) < 0.01) {
                    j++;
                }
            }
            if (j == 2) {
                arg0->stats->squash.f = 0.0f;
                arg0->stats->stretchXZ = 1.0f;
                arg0->stats->stretchY = 1.0f;
            }
        }
    }
    arg0->prevVel = arg0->vel;
    if ((arg0->flags & ACTOR_FLAG_CAP_3D) || (!(arg0->flags & ACTOR_FLAG_NO_SPEED_CAP) && arg0->kind == ACTOR_KIND_PROJECTILE)) {
        len = sqrtf(arg0->vel.x * arg0->vel.x + arg0->vel.y * arg0->vel.y + arg0->vel.z * arg0->vel.z);
        if (arg0->beh->maxSpeed < len) {
            arg0->vel.x *= arg0->beh->maxSpeed / len;
            arg0->vel.y *= arg0->beh->maxSpeed / len;
            arg0->vel.z *= arg0->beh->maxSpeed / len;
        }
    } else if (!(arg0->flags & ACTOR_FLAG_NO_SPEED_CAP)) {
        len = sqrtf(arg0->vel.x * arg0->vel.x + arg0->vel.z * arg0->vel.z);
        if (arg0->beh->maxSpeed < len) {
            arg0->vel.x *= arg0->beh->maxSpeed / len;
            arg0->vel.z *= arg0->beh->maxSpeed / len;
        }
    }
    if (arg0->col != NULL) {
        for (j = 0; j < arg0->col->unk18B; j++) {
            if (arg0->col->spheres[j].unk1C != arg0->col->spheres[j].unk18) {
                arg0->col->spheres[j].unk18 +=
                    MIN(MAX(-arg0->beh->sphereRate, (arg0->col->spheres[j].unk1C - arg0->col->spheres[j].unk18) / 4.0f),
                        arg0->beh->sphereRate);
            }
        }
        platCarry(&arg0->pos, &arg0->unk4C, &arg0->vel, &arg0->rot, &arg0->targetRot, &arg0->orient,
                      arg0->beh->steer[1], arg0->flags, arg0->col->plats[0], arg0->col->plats[1]);
        arg0->col->unk18A = 0;
    }
    if (arg0->stats != NULL && arg0->stats->warp != NULL && arg0->kind != ACTOR_KIND_PROJECTILE && actorWarpUpdate(arg0)) {
        return;
    }
    if (arg0 == &gPlayerActor && gPlayer.catapult != NULL && gPlayer.catapult->cat->unk1A > 0) {
        if (gPlayerActor.stats->state == PLAYER_STATE_BALL) {
            gBall.vel.x = gBall.vel.y = gBall.vel.z = 0.0f;
        } else {
            gPlayerActor.vel.x = gPlayerActor.vel.y = gPlayerActor.vel.z = 0.0f;
        }
    }
    actorMove(arg0);
    actorCollideAndFall(arg0);
    if ((arg0->flags & ACTOR_FLAG_CAP_3D) || arg0->kind == ACTOR_KIND_PROJECTILE) {
        len = sqrtf(arg0->vel.x * arg0->vel.x + arg0->vel.y * arg0->vel.y + arg0->vel.z * arg0->vel.z);
        if (!(arg0->flags & ACTOR_FLAG_NO_SPEED_CAP) && arg0->beh->maxSpeed < len) {
            arg0->vel.x *= arg0->beh->maxSpeed / len;
            arg0->vel.y *= arg0->beh->maxSpeed / len;
            arg0->vel.z *= arg0->beh->maxSpeed / len;
        }
    } else {
        len = sqrtf(arg0->vel.x * arg0->vel.x + arg0->vel.z * arg0->vel.z);
        if (!(arg0->flags & ACTOR_FLAG_NO_SPEED_CAP) && arg0->beh->maxSpeed < len) {
            arg0->vel.x *= arg0->beh->maxSpeed / len;
            arg0->vel.z *= arg0->beh->maxSpeed / len;
        }
    }
    if ((arg0 != &gPlayerActor || gPlayerActor.stats->state != PLAYER_STATE_SLIDE) && (arg0->flags & ACTOR_FLAG_HIT_WORLD)) {
        if (len < arg0->beh->minSpeed * 1.5 &&
            (len == 0.0f || arg0->damping < arg0->beh->damping ||
             (arg0->col->planes[0] != NULL && gSurfTypes[arg0->col->planes[0]->surf].slopeDiv != 1.0f &&
              arg0 != &gPlayerActor))) {
            if (arg0->col->planes[0] != NULL) {
                lim = arg0->beh->minSpeed / gSurfTypes[arg0->col->planes[0]->surf].minSpeedDiv;
                if (len < lim * 1.5 &&
                    1.0f - (1.0f - arg0->beh->slopeLimit) / gSurfTypes[arg0->col->planes[0]->surf].slopeDiv <
                        arg0->col->planes[0]->n.y &&
                    arg0->col->unk054[0] == 1) {
                    if (len < lim) {
                        VSUB(&arg0->vel, &D_801ED3C4, &arg0->col->planes[0]->n);
                        VSCALE(&arg0->vel, gGravity);
                    } else {
                        VSCALE(&arg0->vel, 0.95);
                    }
                }
            }
        }
    }
    if (!(arg0->flags & ACTOR_FLAG_NO_SPEED_CAP) && 15.0 < arg0->vel.y) {
        arg0->vel.y = 15.0f;
    }
    arg0->speed = sqrtf(arg0->vel.x * arg0->vel.x + arg0->vel.y * arg0->vel.y + arg0->vel.z * arg0->vel.z);
    if (arg0 == &gPlayerActor && (gPlayerActor.flags & ACTOR_FLAG_CAP_3D) && gPlayerActor.col->planes[0] != NULL) {
        gPlayerActor.col->unk188 = 1;
    } else if (arg0->col != NULL) {
        arg0->col->unk189 = arg0->col->unk188;
        if (arg0->flags & ACTOR_FLAG_HIT_WORLD) {
            arg0->col->unk188 = 0;
            i = 0;
            if (arg0->col->planes[0] == NULL && (arg0->col->unk18A & 2)) {
                arg0->col->unk188 = 1;
            } else {
                while ((arg0->col->planes[i] != NULL) & (i < 4)) {
                    if (arg0->col->planes[i]->n.y < 0.75 &&
                        gSurfTypes[arg0->col->planes[i]->surf].grip >= 1.0f) {
                        i++;
                    } else {
                        arg0->col->unk188 = 1;
                        break;
                    }
                }
            }
            if (arg0 == &gPlayerActor) {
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
            arg0->col->unk188 = 0;
        }
    }
    if (arg0->stats != NULL && arg0->col != NULL && arg0->stats->warp != NULL) {
        arg0->col->unk188 = 0;
        arg0->col->unk18A = 0;
    }
    if (arg0 == &gPlayerActor && gPlayerActor.stats->state != PLAYER_STATE_SLIDE && gPlayerActor.col->unk188 != 0) {
        if (gPlayerActor.col->planes[0] != NULL &&
            gPlayer.unk4A8.x * gPlayerActor.col->planes[0]->n.x +
                    gPlayer.unk4A8.z * gPlayerActor.col->planes[0]->n.z <
                0.0f) {
            vecXZAccScaled(&arg0->vel, &gPlayerActor.col->planes[0]->n, -gGravity);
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
        arg0->vel.x = arg0->vel.y = arg0->vel.z = 0.0f;
        arg0->speed = 0.0f;
    }
    if (!(arg0->flags & ACTOR_FLAG_SPIN)) {
        eulerToQuat(&arg0->orient, &arg0->rot.x);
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
 * `ok` takes its first three terms as one `||` so that cse still follows
 * the Glover test into the third, which is why the ROM keeps the floor
 * pointer and its normal in registers there. */
static s32 actorCollideAndFall(Actor *arg0) {
    Vec3f sp10;
    Vec3f sp20;
    Vec3f sp30;
    s32 ret = 0;
    s32 n = 0;
    s32 i;
    s32 ok;
    f32 grav;
    f32 minY;
    f32 d;

    if (arg0->flags & (ACTOR_FLAG_HIT_ACTORS | ACTOR_FLAG_HIT_WORLD)) {
        arg0->speed = sqrtf(arg0->vel.x * arg0->vel.x + arg0->vel.y * arg0->vel.y + arg0->vel.z * arg0->vel.z);
        arg0->col->plats[1] = arg0->col->plats[0];
        arg0->col->plats[0] = NULL;
        arg0->col->plats[3] = arg0->col->plats[2];
        arg0->col->plats[2] = 0;
        if (arg0->stats != NULL) {
            arg0->stats->unk0B = 0;
        }
        arg0->col->unk18A = 0;
        actorPlaceSpheres(arg0);
        actorUpdateRadius(arg0);
        if (arg0->flags & ACTOR_FLAG_HIT_WORLD) {
            actorCollideWorld(arg0);
        }
        if (arg0->flags & ACTOR_FLAG_HIT_ACTORS) {
            actorCollideActors(arg0);
        }
        if (arg0->flags & ACTOR_FLAG_ROLL) {
            if (arg0->kind == ACTOR_KIND_BALL) {
                if (gPlayer.catapult == NULL) {
                    if ((gPlayerActor.stats->state != 0xB) & (gPlayerActor.stats->state != PLAYER_STATE_ON_BALL)) {
                        if (arg0->col->planes[0] != NULL) {
                            actorRoll(arg0, 0.0f, 0.0f);
                        } else if (arg0->col->unk18A != 0) {
                            actorRoll(arg0, arg0->vel.x, arg0->vel.z);
                        }
                    }
                }
            } else {
                actorRollWithPlatform(arg0);
            }
        }
        if (arg0 == &gPlayerActor) {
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
                arg0->col->plats[0] = gPlayer.unk4D0;
            }
        }
    }
    if (arg0->flags & ACTOR_FLAG_GRAVITY) {
        if (gPhysicsOn != 1) {
            return ret;
        }
        if (arg0->flags & ACTOR_FLAG_HALF_GRAVITY) {
            grav = gGravity / 2.0f;
        } else {
            grav = gGravity;
        }
        if (arg0->flags & ACTOR_FLAG_NO_SPEED_CAP) {
            minY = -100000.0f;
        } else if (!(arg0->flags & 0x200000) && arg0->stats != NULL && arg0->stats->unk09 != 0) {
            minY = -3.75f;
            grav /= 2.5;
        } else {
            minY = -15.0f;
        }
        if (arg0 == &gBall) {
            if (gBallState.state == BALL_STATE_INSIDE) {
                actorUpdateRadius(arg0);
                arg0->pos.x += arg0->owner->pos.x;
                arg0->pos.y += arg0->owner->pos.y;
                arg0->pos.z += arg0->owner->pos.z;
                arg0->pos.x -= arg0->owner->prevPos.x;
                arg0->pos.y -= arg0->owner->prevPos.y;
                arg0->pos.z -= arg0->owner->prevPos.z;
                d = arg0->owner->radius - 3.5;
                d -= arg0->owner->stats->squash.f * 16.0f;
                actorConfineToSphere(arg0, &arg0->owner->pos,
                              d);
                actorRoll(arg0, arg0->vel.x, arg0->vel.z);
            }
            for (i = 0; i < arg0->col->unk18B; i++) {
                if (arg0->col->planes[i] != NULL && arg0->col->unk040[i] != 0) {
                    VSUB(&sp30, &arg0->pos, &arg0->col->unk010[i]);
                    if (arg0->col->unk054[i] != 0) {
                        if (i == 0) {
                            sp30.x *= arg0->col->planes[0]->n.y * gGravity / 15.0f;
                            sp30.y *= arg0->col->planes[0]->n.y * gGravity / 15.0f;
                            sp30.z *= arg0->col->planes[0]->n.y * gGravity / 15.0f;
                            vecXZAddTo(&arg0->vel, &sp30);
                        }
                    } else {
                        sp30.x *= arg0->speed * gGravity / 20.0f;
                        sp30.y *= arg0->speed * gGravity / 20.0f;
                        sp30.z *= arg0->speed * gGravity / 20.0f;
                        vecXZAddTo(&arg0->vel, &sp30);
                        actorRoll(arg0, arg0->vel.x, arg0->vel.z);
                    }
                }
            }
        }
        if (arg0->col == NULL) {
            d = MAX(arg0->vel.y - grav, minY);
            arg0->vel.y = d;
            return 0;
        }
        for (i = 0; i < 4; i++) {
            if (arg0->col->planes[i] != NULL && arg0->col->planes[i]->n.y > 0.0f &&
                (arg0->col->unk054[i] == 1 || arg0->beh->bounce == 0.0f)) {
                break;
            }
        }
        if (arg0 == &gPlayerActor && (gPlayerActor.flags & ACTOR_FLAG_HIT_WORLD) && gPlayer.unk4E4 != NULL) {
            if (gPads[gPadPort].stickMag == 0.0f && gPlayerActor.col->planes[0] != NULL) {
                vec3AddScaled(&arg0->vel, &D_801ED3C4, (Vec3f *)gPlayer.unk4E4, -gGravity);
                return ret;
            }
            vec3AccScaled(&gPlayerActor.vel, (Vec3f *)gPlayer.unk4E4, -gGravity);
        } else if (i == 4 || !(arg0->flags & ACTOR_FLAG_HIT_WORLD)) {
            d = MAX(arg0->vel.y - grav, minY);
            arg0->vel.y = d;
        } else {
            if (D_801EEB64 != 0) {
                if (arg0->col->planes[0] != NULL && gSurfTypes[arg0->col->planes[0]->surf].grip < 1.0f) {
                    if (sqrtf(arg0->vel.x * arg0->vel.x + arg0->vel.y * arg0->vel.y + arg0->vel.z * arg0->vel.z) <
                        arg0->beh->minSpeed) {
                        vec3AccScaled(&arg0->vel, &arg0->col->planes[0]->n, -grav);
                    }
                    ret = 1;
                    if ((arg0 == &gPlayerActor && gPads[gPadPort].stickMag != 0.0f) ||
                        (arg0 == &gBall &&
                         ((gPlayerActor.stats->state == PLAYER_STATE_BALL) | (gPlayerActor.stats->state == PLAYER_STATE_ON_BALL)) &&
                         gPads[gPadPort].stickMag != 0.0f)) {
                    } else {
                        arg0->vel.y = MAX(arg0->vel.y - grav / 2.0f, minY);
                    }
                } else {
                    arg0->vel.y = MAX(arg0->vel.y - grav, minY);
                }
            }
            sp20.x = sp20.y = sp20.z = 0.0f;
            for (i = 0; i < 4; i++) {
                if (arg0->col->planes[i] != NULL && arg0->col->planes[i]->n.y > 0.0f &&
                    (arg0->col->unk054[i] == 1 || arg0->beh->bounce == 0.0f)) {
                    if (gSurfTypes[arg0->col->planes[i]->surf].grip < 1.0f ||
                        (arg0 == &gPlayerActor && gPlayerActor.stats->state == PLAYER_STATE_SLIDE) ||
                        arg0->col->planes[i]->n.y <=
                            1.0f - (1.0f - arg0->beh->slopeLimit) / gSurfTypes[arg0->col->planes[i]->surf].slopeDiv) {
                        ok = 1;
                    } else if (arg0->vel.y > 0.0f) {
                        ok = 1;
                    } else {
                        ok = 0;
                    }
                    if (ok) {
                        VADD(&sp30, &arg0->pos, &gSphereOffset[arg0->col->unk040[i]]);
                        d = -(sp30.x * arg0->col->planes[i]->n.x +
                              (sp30.y - grav) * arg0->col->planes[i]->n.y +
                              sp30.z * arg0->col->planes[i]->n.z + arg0->col->planes[i]->d);
                        sp10.x = sp30.x + d * arg0->col->planes[i]->n.x;
                        if ((arg0 == &gPlayerActor && gPads[gPadPort].stickMag != 0.0f &&
                             gPlayerActor.stats->state != PLAYER_STATE_SLIDE) ||
                            (arg0 == &gBall &&
                             ((gPlayerActor.stats->state == PLAYER_STATE_BALL) | (gPlayerActor.stats->state == PLAYER_STATE_ON_BALL)) &&
                             gPads[gPadPort].stickMag != 0.0f)) {
                            sp10.y = sp30.y - grav * 0.65 * gSurfTypes[arg0->col->planes[i]->surf].grip +
                                     d * arg0->col->planes[i]->n.y;
                        } else {
                            sp10.y = sp30.y - grav * gSurfTypes[arg0->col->planes[i]->surf].grip +
                                     d * arg0->col->planes[i]->n.y;
                        }
                        sp10.z = sp30.z + d * arg0->col->planes[i]->n.z;
                        VSUB(&sp30, &sp10, &arg0->col->unk010[i]);
                        if (sp30.y < 0.0f) {
                            n++;
                            sp20.x += sp30.x;
                            sp20.y += sp30.y;
                            sp20.z += sp30.z;
                        }
                    }
                }
            }
            if (n == 0) {
                return ret;
            }
            if (D_801EEB64 != 0) {
                vecXZAccScaled(&arg0->vel, &sp20, 1.0 / (f32)n);
                return ret;
            }
            vec3AccScaled(&arg0->vel, &sp20, 1.0 / (f32)n);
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
 * is one pointer compared against arg0 + 0xC, and `i == 1` survives as a
 * compare against arg0 + 4).  The floor-friction term divides by
 * `(k < 1.0f) ? 1.0f : k`: fold distributes the divide over the ?: and
 * evaluates the dividend once, which is the ROM's sub.s in the branch's delay
 * slot with the div.s on one side only. */
static void actorMove(Actor *arg0) {
    Quat q;
    s32 i;

    for (i = 0; i < 3; i++) {
        (&arg0->prevPos.x)[i] = (&arg0->pos.x)[i];
        (&arg0->pos.x)[i] += (&arg0->vel.x)[i];
        if (arg0->col != 0 && arg0->col->planes[0] == 0 &&
            (arg0->kind != ACTOR_KIND_PROJECTILE || (arg0->flags & 0x200000)) && arg0->kind != 0) {
            (&arg0->vel.x)[i] *= 1.0f - (1.0f - arg0->beh->damping) / 4.0f;
        } else if (i == 1 && !(arg0->flags & ACTOR_FLAG_CAP_3D)) {
            (&arg0->vel.x)[i] *= arg0->beh->damping;
        } else if (arg0->col != 0 && arg0->col->planes[0] != 0) {
            (&arg0->vel.x)[i] *=
                1.0f - (1.0f - arg0->damping) / ((gSurfTypes[arg0->col->planes[0]->surf].slip < 1.0f)
                                                   ? 1.0f
                                                   : gSurfTypes[arg0->col->planes[0]->surf].slip);
        } else {
            (&arg0->vel.x)[i] *= arg0->damping;
        }
    }
    if (arg0->flags & ACTOR_FLAG_SPIN) {
        axisAngleToQuat(&q, &arg0->spin);
        quatMul(&arg0->orient, &q, &arg0->orient);
        arg0->spin.w *= arg0->beh->spinDamping;
    } else {
        for (i = 0; i < 3; i++) {
            (&arg0->rot.x)[i] += arg0->rotVel[i];
            (&arg0->rot.x)[i] = angleWrap((&arg0->rot.x)[i]);
            if (arg0->beh->steer[i] != STEER_OFF) {
                actorSteerAngle(arg0, i);
            }
            arg0->rotVel[i] *= arg0->beh->spinDamping;
            if (gPhysicsOn == 0) {
                arg0->rotVel[i] = 0.0f;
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
 *   `addiu $s1,$s1,1` at 8015F120) and hoists &sp18 into $s2 ahead of it.
 * - THE THREE RANDOM OFFSETS GO THROUGH ONE VARIABLE, r. At the third the
 *   ROM has `addiu $v0,$v0,-15` AHEAD of the `lwc1` of sp18.z and of the
 *   next call's `li $a0,5` (8015F130..38), where the first two have
 *   lwc1-then-addiu. sched1 puts an insn directly in front of its consumer
 *   when it is the one assignment of its pseudo (x.i.sched: priority
 *   7f000001); at the third site the subtraction then lands behind the
 *   `li`, which has the same priority and the later position. With r set
 *   three times the subtraction is not promoted and the tie goes the ROM's
 *   way. Written in the expression (`sp18.z += randInt(31) - 15`),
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
static s32 actorWarpUpdate(Actor *arg0) {
    Vec3f sp18;
    Trig *t;
    s32 i;
    s32 r;

    if (arg0->stats == 0) {
        return 0;
    }
    if (arg0->stats->warp != 0) {
        for (i = 0; i < 1; i++) {
            sp18 = arg0->pos;
            r = randInt(31) - 15;
            sp18.x += r;
            r = randInt(31) - 15;
            sp18.y += r;
            r = randInt(31) - 15;
            sp18.z += r;
            pclSpawn(5, &sp18, &D_801ED3C4, 0, 0);
        }
        if (arg0->stats->warpTimer == 0) {
            t = arg0->stats->warp;
            arg0->stats->warpTimer = -t->growFrames;
            if (arg0->stats->warpTimer == 0) {
                if (arg0 == &gBall) {
                    gBall.scale.x = gBall.scale.y = gBall.scale.z =
                        gBall.col->spheres[0].unk18 * 0.05 / 9.0;
                } else {
                    arg0->scale.x = arg0->scale.y = arg0->scale.z = 0.05f;
                }
                arg0->stats->warp = 0;
            }
            if (t->plat != 0) {
                if (t->plat->spin != 0) {
                    if (t->plat->spin->angle.y != 0.0f) {
                        vec3RotateY(&sp18, &t->pos, t->plat->spin->angle.y);
                    } else if (t->plat->spin->angle.x != 0.0f) {
                        vec3RotateAxis(&sp18, &t->pos, t->plat->spin->angle.x, 0);
                    } else if (t->plat->spin->angle.z != 0.0f) {
                        vec3RotateAxis(&sp18, &t->pos, t->plat->spin->angle.z, 2);
                    }
                    arg0->pos.x = sp18.x + t->plat->act.pos.x;
                    arg0->pos.y = sp18.y + t->plat->act.pos.y;
                    arg0->pos.z = sp18.z + t->plat->act.pos.z;
                } else {
                    arg0->pos.x = t->pos.x + t->plat->act.pos.x;
                    arg0->pos.y = t->pos.y + t->plat->act.pos.y;
                    arg0->pos.z = t->pos.z + t->plat->act.pos.z;
                }
                if (t->flags & TRIG_ONTO_PLAT) {
                    arg0->col->plats[1] = arg0->col->plats[0] = t->plat;
                    if (t->plat->str != 0) {
                        arg0->pos.y = t->plat->act.pos.y +
                                        t->plat->halfExt.y * t->plat->act.scale.y / t->plat->str->a.y;
                    } else {
                        arg0->pos.y = t->plat->act.pos.y + t->plat->halfExt.y;
                    }
                }
            } else if (t->flags & TRIG_SWAP) {
                if (arg0 == &gPlayerActor) {
                    sp18 = gBall.pos;
                    gBall.pos = gPlayerActor.pos;
                    gPlayerActor.pos = sp18;
                    gBall.stats->warpTimer = -t->growFrames;
                    gBall.stats->warp = t;
                    gBall.col->spheres[0].unk18 = gBall.col->spheres[0].unk1C = 0.0f;
                } else if (arg0 == &gBall) {
                    sp18 = gBall.pos;
                    gBall.pos = gPlayerActor.pos;
                    gPlayerActor.pos = sp18;
                    gPlayerActor.stats->warpTimer = -t->growFrames;
                    gPlayerActor.stats->warp = t;
                    gPlayerActor.scale.x = gPlayerActor.scale.y = gPlayerActor.scale.z = 0.0f;
                }
            } else {
                arg0->pos = t->pos;
            }
            if (gCamera.follow == &arg0->pos) {
                gCamEye.pos.x += arg0->pos.x;
                gCamEye.pos.y += arg0->pos.y;
                gCamEye.pos.z += arg0->pos.z;
                gCamEye.pos.x -= arg0->prevPos.x;
                gCamEye.pos.y -= arg0->prevPos.y;
                gCamEye.pos.z -= arg0->prevPos.z;
                gCamera.lookAt.pos.x += arg0->pos.x;
                gCamera.lookAt.pos.y += arg0->pos.y;
                gCamera.lookAt.pos.z += arg0->pos.z;
                gCamera.lookAt.pos.x -= arg0->prevPos.x;
                gCamera.lookAt.pos.y -= arg0->prevPos.y;
                gCamera.lookAt.pos.z -= arg0->prevPos.z;
            }
            if (t->flags & TRIG_STOP) {
                arg0->vel.x = arg0->vel.y = arg0->vel.z = 0.0f;
            }
            arg0->pos.y += arg0->radius;
            arg0->prevPos = arg0->pos;
            sfxPlayAt(0x13E, &arg0->pos, 100, 0x80);
            if (arg0 == &gPlayerActor) {
                powerUpEnd(3);
            }
            return 0;
        }
        if (arg0->stats->warpTimer > 0) {
            arg0->stats->warpTimer--;
            if (arg0 == &gBall) {
                gBall.scale.x = gBall.scale.y = gBall.scale.z =
                    (f32)(gBall.stats->warpTimer * 0.05 * gBall.col->spheres[0].unk18) /
                    (gBall.stats->warp->shrinkFrames * 9.0);
            } else {
                arg0->scale.x = arg0->scale.y = arg0->scale.z =
                    (f32)(arg0->stats->warpTimer * 0.05) / arg0->stats->warp->shrinkFrames;
            }
            return 1;
        }
        arg0->stats->warpTimer++;
        if (arg0 == &gBall) {
            gBall.scale.x = gBall.scale.y = gBall.scale.z =
                (f32)((gBall.stats->warp->growFrames + gBall.stats->warpTimer) * 0.05 *
                      gBall.col->spheres[0].unk18) /
                (gBall.stats->warp->growFrames * 9.0);
        } else {
            arg0->scale.x = arg0->scale.y = arg0->scale.z =
                (f32)(arg0->stats->warp->growFrames + arg0->stats->warpTimer) * 0.05 / arg0->stats->warp->growFrames;
        }
        if (arg0->stats->warpTimer == 0) {
            if (arg0 == &gBall) {
                gBall.scale.x = gBall.scale.y = gBall.scale.z =
                    gBall.col->spheres[0].unk18 * 0.05 / 9.0;
            } else {
                arg0->scale.x = arg0->scale.y = arg0->scale.z = 0.05f;
            }
            arg0->stats->warp = 0;
        }
    }
    return 0;
}

/* Carry something along with the platform it stands on (arg8) or hangs from
 * (arg9): add the platform's pull (platVelocityAt), then its own movement
 * since last frame and that of every parent, then turn the position -- and
 * the velocity arg2, and the facing arg3/arg4 or the orientation arg5 --
 * about the platform's origin by however far each of its three angles
 * moved.  A platform with unk050 set or flags 0xA000 turns about all three
 * axes in turn; any other about the one axis that changed.
 *
 * What the ROM decided:
 *  - velAddPush is open-coded at 0x8015FABC while velRemovePush beside it
 *    is a call, so the first is `__inline` and the second is not.
 *  - `pl` is assigned in two arms, tested through arg8 and arg9 themselves
 *    (bnez $s0 / beqz $s4, with the copies in the delay slots).  Written
 *    `pl = arg8; if (pl == 0) ...` it shares arg8's register and the copy
 *    disappears (541/582 LCS).
 *  - the single-axis scan fills sp10 through an index, `sp10[n++]`; a walking
 *    `f32 *p` is the same instructions with the three loop registers
 *    permuted (572/582).  sp10's length is only known modulo 8 bytes.
 *  - the prototype above is kept on one line: tools/asm_processor.py takes
 *    the first line that names a function and does not end in `;` for its
 *    definition, and a wrapped prototype moved this function to the head of
 *    .text. */
void platCarry(Vec3f *arg0, Vec3f *arg1, Vec3f *arg2, Vec3f *arg3, Vec3f *arg4, Quat *arg5,
                   u8 arg6, s32 arg7, Plat *arg8, Plat *arg9) {
    f32 sp10[3];
    Quat sp20;
    Vec3f sp30;
    Vec3f sp40;
    Plat *pl;
    Plat *up;
    f32 len;
    f32 ang;
    s32 n;
    s32 axis;
    s32 i;

    if (arg8 != 0 && (arg8->flags & 0x200)) {
        if (arg8->spin != 0) {
            sp30.x = arg0->x - arg8->act.pos.x;
            sp30.y = arg0->y - arg8->act.pos.y;
            sp30.z = arg0->z - arg8->act.pos.z;
            vec3RotateY(&sp30, &sp30, arg8->spin->angle.y - arg8->spin->prevAngle.y);
            arg1->x = sp30.x + arg8->act.pos.x;
            arg1->y = sp30.y + arg8->act.pos.y;
            arg1->z = sp30.z + arg8->act.pos.z;
        } else {
            *arg1 = *arg0;
        }
        platVelocityAt(&sp40, arg8, arg0, 1);
        arg0->x += sp40.x;
        arg0->y += sp40.y;
        arg0->z += sp40.z;
        if (arg9 != arg8) {
            velRemovePush(&arg2->x, &sp40.x);
        }
    }
    if (arg9 != 0 && arg8 != arg9 && (arg9->flags & 0x200)) {
        platVelocityAt(&sp40, arg9, arg0, 1);
        velAddPush(&arg2->x, &sp40.x);
    }
    if (arg8 != 0) {
        pl = arg8;
    } else if (arg9 != 0) {
        pl = arg9;
    } else {
        return;
    }
    if (-10.0f < pl->act.pos.y - pl->act.prevPos.y) {
        arg0->x += pl->act.pos.x;
        arg0->y += pl->act.pos.y;
        arg0->z += pl->act.pos.z;
        arg0->x -= pl->act.prevPos.x;
        arg0->y -= pl->act.prevPos.y;
        arg0->z -= pl->act.prevPos.z;
        for (up = pl->parent; up != 0; up = up->parent) {
            arg0->x += up->act.pos.x;
            arg0->y += up->act.pos.y;
            arg0->z += up->act.pos.z;
            arg0->x -= up->act.prevPos.x;
            arg0->y -= up->act.prevPos.y;
            arg0->z -= up->act.prevPos.z;
        }
        if (pl->cat != 0 || (pl->flags & 0xA000)) {
            if (pl->spin->angle.y != pl->spin->prevAngle.y) {
                vec3RotateY(arg2, arg2, pl->spin->angle.y - pl->spin->prevAngle.y);
                if (!(arg7 & 0x20)) {
                    arg3->y += pl->spin->angle.y - pl->spin->prevAngle.y;
                    arg4->y += pl->spin->angle.y - pl->spin->prevAngle.y;
                }
                sp10[0] = arg0->x - pl->act.pos.x;
                sp10[1] = arg0->z - pl->act.pos.z;
                len = sqrtf(sp10[0] * sp10[0] + sp10[1] * sp10[1]);
                ang = angleWrap(atan2Table(sp10[1], sp10[0]) -
                                    (pl->spin->angle.y - pl->spin->prevAngle.y));
                sp10[0] = len * cosf(ang);
                sp10[1] = len * sinf(ang);
                arg0->x = sp10[0] + pl->act.pos.x;
                arg0->z = sp10[1] + pl->act.pos.z;
            }
            if (pl->spin->angle.x != pl->spin->prevAngle.x) {
                sp30.x = arg0->x - pl->act.pos.x;
                sp30.y = arg0->y - pl->act.pos.y;
                sp30.z = arg0->z - pl->act.pos.z;
                vec3RotateAxis(&sp30, &sp30, -pl->spin->angle.y, 1);
                sp10[0] = sp30.y;
                sp10[1] = sp30.z;
                len = sqrtf(sp10[0] * sp10[0] + sp10[1] * sp10[1]);
                ang = angleWrap(atan2Table(sp10[1], sp10[0]) +
                                    (pl->spin->angle.x - pl->spin->prevAngle.x));
                sp10[0] = len * cosf(ang);
                sp10[1] = len * sinf(ang);
                sp30.y = sp10[0];
                sp30.z = sp10[1];
                vec3RotateAxis(&sp30, &sp30, pl->spin->angle.y, 1);
                arg0->x = pl->act.pos.x + sp30.x;
                arg0->y = pl->act.pos.y + sp30.y;
                arg0->z = pl->act.pos.z + sp30.z;
            }
            if (pl->spin->angle.z != pl->spin->prevAngle.z) {
                sp30.x = arg0->x - pl->act.pos.x;
                sp30.y = arg0->y - pl->act.pos.y;
                sp30.z = arg0->z - pl->act.pos.z;
                vec3RotateAxis(&sp30, &sp30, -pl->spin->angle.y, 1);
                sp10[0] = sp30.x;
                sp10[1] = sp30.y;
                len = sqrtf(sp10[0] * sp10[0] + sp10[1] * sp10[1]);
                ang = angleWrap(atan2Table(sp10[1], sp10[0]) +
                                    (pl->spin->angle.z - pl->spin->prevAngle.z));
                sp10[0] = len * cosf(ang);
                sp10[1] = len * sinf(ang);
                sp30.x = sp10[0];
                sp30.y = sp10[1];
                vec3RotateAxis(&sp30, &sp30, pl->spin->angle.y, 1);
                arg0->x = pl->act.pos.x + sp30.x;
                arg0->y = pl->act.pos.y + sp30.y;
                arg0->z = pl->act.pos.z + sp30.z;
            }
        } else if (pl->spin != 0) {
            if (pl->spin->angle.y != pl->spin->prevAngle.y) {
                vec3RotateY(arg2, arg2, pl->spin->angle.y - pl->spin->prevAngle.y);
                if (arg7 & 0x4000) {
                    D_801ED3E0.w = pl->spin->angle.y - pl->spin->prevAngle.y;
                    axisAngleToQuat(&sp20, &D_801ED3E0);
                    quatMul(arg5, &sp20, arg5);
                } else if (arg6 != 0) {
                    arg3->y += pl->spin->angle.y - pl->spin->prevAngle.y;
                    arg4->y += pl->spin->angle.y - pl->spin->prevAngle.y;
                }
            }
            axis = 10;
            n = 0;
            for (i = 0; i < 3; i++) {
                if ((&pl->spin->angle.x)[i] == (&pl->spin->prevAngle.x)[i]) {
                    sp10[n++] = (&arg0->x)[i] - (&pl->act.pos.x)[i];
                } else {
                    axis = i;
                }
            }
            if (axis != 10) {
                sp30.x = arg0->x - pl->act.pos.x;
                sp30.y = arg0->y - pl->act.pos.y;
                sp30.z = arg0->z - pl->act.pos.z;
                vec3RotateAxis(&sp30, &sp30, (&pl->spin->angle.x)[axis] - (&pl->spin->prevAngle.x)[axis], axis);
                arg0->x = pl->act.pos.x + sp30.x;
                arg0->y = pl->act.pos.y + sp30.y;
                arg0->z = pl->act.pos.z + sp30.z;
            }
        }
    }
}

/* Steer Euler angle arg1 toward its target the short way round, by at most
 * the behaviour block's turn rate and by the whole remaining difference
 * (halved for mode 1's divisor of 2) once that is smaller.
 *
 * Each step is one assignment with the choice inside it.  Written as an
 * if/else over two assignments the store address is not held in its own
 * register across the second angleDist call (the ROM's $s0 = $s3 copy in
 * the branch's delay slot) and the function comes out 4 words long. */
void actorSteerAngle(Actor *arg0, s32 arg1) {
    f32 div;
    f32 cur;

    div = 1.0f;
    if (arg0->beh->steer[arg1] == STEER_HALF) {
        div = 2.0f;
    }
    (&arg0->targetRot.x)[arg1] = angleWrap((&arg0->targetRot.x)[arg1]);
    if (angleDist((&arg0->rot.x)[arg1], (&arg0->targetRot.x)[arg1]) <= 0.01) {
        (&arg0->rot.x)[arg1] = (&arg0->targetRot.x)[arg1];
    } else {
        cur = (&arg0->rot.x)[arg1];
        if (cur < (&arg0->targetRot.x)[arg1]) {
            if ((&arg0->targetRot.x)[arg1] - cur > 3.141592654) {
                (&arg0->rot.x)[arg1] =
                    cur - ((arg0->beh->turnSpeed > angleDist(cur, (&arg0->targetRot.x)[arg1]) / div)
                               ? angleDist((&arg0->rot.x)[arg1], (&arg0->targetRot.x)[arg1]) / div
                               : arg0->beh->turnSpeed);
            } else {
                (&arg0->rot.x)[arg1] =
                    cur + ((arg0->beh->turnSpeed > angleDist(cur, (&arg0->targetRot.x)[arg1]) / div)
                               ? angleDist((&arg0->rot.x)[arg1], (&arg0->targetRot.x)[arg1]) / div
                               : arg0->beh->turnSpeed);
            }
        } else if ((&arg0->targetRot.x)[arg1] < cur) {
            if (cur - (&arg0->targetRot.x)[arg1] > 3.141592654) {
                (&arg0->rot.x)[arg1] =
                    cur + ((arg0->beh->turnSpeed > angleDist(cur, (&arg0->targetRot.x)[arg1]) / div)
                               ? angleDist((&arg0->rot.x)[arg1], (&arg0->targetRot.x)[arg1]) / div
                               : arg0->beh->turnSpeed);
            } else {
                (&arg0->rot.x)[arg1] =
                    cur - ((arg0->beh->turnSpeed > angleDist(cur, (&arg0->targetRot.x)[arg1]) / div)
                               ? angleDist((&arg0->rot.x)[arg1], (&arg0->targetRot.x)[arg1]) / div
                               : arg0->beh->turnSpeed);
            }
        }
    }
    (&arg0->rot.x)[arg1] = angleWrap((&arg0->rot.x)[arg1]);
}

/* Accelerate the actor by arg1 along its own heading and cap the ground
 * (XZ) speed at arg2.
 *
 * The XZ length is written back into arg1.  The ROM keeps it in $f22 -- a
 * callee-saved register although no call follows, and the one arg1 lived in
 * -- and a separate local lands in $f0 with the two parameters swapped
 * between $f20 and $f22 (36/93). */
void actorAccelForward(Actor *arg0, f32 arg1, f32 arg2) {
    f32 ang;

    ang = arg0->rot.y;
    arg0->vel.x += arg1 * sinf(ang);
    arg0->vel.z += arg1 * cosf(ang);
    arg0->speed = sqrtf(arg0->vel.x * arg0->vel.x + arg0->vel.y * arg0->vel.y +
                        arg0->vel.z * arg0->vel.z);
    if (!(arg0->flags & ACTOR_FLAG_NO_SPEED_CAP)) {
        arg1 = sqrtf(arg0->vel.x * arg0->vel.x + arg0->vel.z * arg0->vel.z);
        if (arg2 < arg1) {
            arg0->vel.x *= arg2 / arg1;
            arg0->vel.z *= arg2 / arg1;
            arg0->speed = sqrtf(arg0->vel.x * arg0->vel.x + arg0->vel.y * arg0->vel.y +
                                arg0->vel.z * arg0->vel.z);
        }
    }
}

/* Accelerate the actor by arg1 along the way it faces -- its quaternion when
 * flag 0x4000 says it has one, otherwise pitch then yaw -- and cap the speed
 * at arg2.  actorCapSpeed is defined below this, so here it is a real call.
 *
 * `v.y = v.x = 0.0f`: the ROM stores the zero from an FP register, x first
 * (mtc1 $zero,$f0 / swc1 0x10 / swc1 0x14).  Two plain statements store
 * $zero directly, and the chain the other way round stores y first.  The yaw
 * is read before the pitch call and held in $f20 across it. */
void actorAccelFacing(Actor *arg0, f32 arg1, f32 arg2) {
    Vec3f v;
    f32 ang;

    v.y = v.x = 0.0f;
    v.z = 1.0f;
    if (arg0->flags & ACTOR_FLAG_SPIN) {
        vec3RotateQuat(&v, &v, &arg0->orient);
    } else {
        ang = arg0->rot.y;
        vec3RotateAxis(&v, &v, arg0->rot.x, 0);
        vec3RotateY(&v, &v, ang);
    }
    v.x *= arg1;
    v.y *= arg1;
    v.z *= arg1;
    arg0->vel.x += v.x;
    arg0->vel.y += v.y;
    arg0->vel.z += v.z;
    actorCapSpeed(arg0, arg2);
}

/* Refresh the actor's speed (unk74) from its velocity and, unless flag
 * 0x1000000 exempts it, scale the velocity down to arg1.  The three divides
 * are written out: the ROM re-reads unk74 for the second and third.
 *
 * This and actorCapGroundSpeed are `__inline` without `static`: both exist here out
 * of line and are open-coded in actorAccelQuat, actorPushAlongHeading and
 * actorPushAlongHeadingXZ below, while actorAccelFacing above them makes a real call. */
__inline void actorCapSpeed(Actor *arg0, f32 arg1) {
    arg0->speed = sqrtf(arg0->vel.x * arg0->vel.x + arg0->vel.y * arg0->vel.y +
                        arg0->vel.z * arg0->vel.z);
    if (!(arg0->flags & ACTOR_FLAG_NO_SPEED_CAP) && arg1 < arg0->speed) {
        arg0->vel.x *= arg1 / arg0->speed;
        arg0->vel.y *= arg1 / arg0->speed;
        arg0->vel.z *= arg1 / arg0->speed;
        arg0->speed = sqrtf(arg0->vel.x * arg0->vel.x + arg0->vel.y * arg0->vel.y +
                            arg0->vel.z * arg0->vel.z);
    }
}

/* The ground-plane form: only the XZ speed is tested and only x and z are
 * scaled, by arg1 over the 3D speed already in unk74. */
__inline void actorCapGroundSpeed(Actor *arg0, f32 arg1) {
    if (!(arg0->flags & ACTOR_FLAG_NO_SPEED_CAP) &&
        arg1 < sqrtf(arg0->vel.x * arg0->vel.x + arg0->vel.z * arg0->vel.z)) {
        arg0->vel.x *= arg1 / arg0->speed;
        arg0->vel.z *= arg1 / arg0->speed;
        arg0->speed = sqrtf(arg0->vel.x * arg0->vel.x + arg0->vel.y * arg0->vel.y +
                            arg0->vel.z * arg0->vel.z);
    }
}

/* The same push along an arbitrary orientation, capped in 3D (arg4) or on
 * the ground plane; both caps are open-coded here. */
void actorAccelQuat(Actor *arg0, f32 arg1, f32 arg2, Quat *arg3, s32 arg4) {
    Vec3f v;

    v.y = v.x = 0.0f;
    v.z = 1.0f;
    vec3RotateQuat(&v, &v, arg3);
    v.x *= arg1;
    v.y *= arg1;
    v.z *= arg1;
    arg0->vel.x += v.x;
    arg0->vel.y += v.y;
    arg0->vel.z += v.z;
    if (arg4 != 0) {
        actorCapSpeed(arg0, arg2);
    } else {
        actorCapGroundSpeed(arg0, arg2);
    }
}

/* Push arg1 by arg2 along arg0's heading, capped at arg3 in 3D ... */
void actorPushAlongHeading(Actor *arg0, Actor *arg1, f32 arg2, f32 arg3) {
    arg1->vel.x += arg2 * sinf(arg0->rot.y);
    arg1->vel.z += arg2 * cosf(arg0->rot.y);
    actorCapSpeed(arg1, arg3);
}

/* ... and capped on the ground plane only. */
static void actorPushAlongHeadingXZ(Actor *arg0, Actor *arg1, f32 arg2, f32 arg3) {
    arg1->vel.x += arg2 * sinf(arg0->rot.y);
    arg1->vel.z += arg2 * cosf(arg0->rot.y);
    actorCapGroundSpeed(arg1, arg3);
}

/* Is arg1 within arg2 radians of straight ahead of arg0?  vecXZSub
 * leaves the XZ offset in d, atan2Table turns it into a bearing. */
s32 actorFacesActor(Actor *arg0, Actor *arg1, f32 arg2) {
    Vec3f d;

    vecXZSub(&d, &arg1->pos, &arg0->pos);
    if (angleDist(arg0->rot.y, angleWrap(atan2Table(d.x, d.z))) < arg2) {
        return 1;
    }
    return 0;
}

/* The same test against a bare position. */
s32 actorFacesPoint(Actor *arg0, Vec3f *arg1, f32 arg2) {
    Vec3f d;

    vecXZSub(&d, arg1, &arg0->pos);
    if (angleDist(arg0->rot.y, angleWrap(atan2Table(d.x, d.z))) < arg2) {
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
    Vec3f sp10;
    Vec3f sp20;
    Quat sp30;
    s32 i;
    f32 f;
    f32 d;
    f32 max;
    f32 len;

    gCamera.lookAt.prevPos = gCamera.lookAt.pos;
    if (gGameState[0].level >= 0x2E) {
        return;
    }
    sp10.x = sp10.y = 0.0f;
    sp10.z = 5.0f;
    vec3RotateY(&sp10, &sp10, gPlayerActor.rot.y);
    VADD(&gPlayer.unk030.pos, &gPlayerActor.pos, &sp10);
    sp10.x = 0.0f;
    sp10.z = 18.0f;
    sp10.y = D_801EEB68;
    vec3RotateY(&sp10, &sp10, gPlayerActor.rot.y);
    VADD(&gPlayer.probe.pos, &gPlayerActor.pos, &sp10);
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
                vec3RotateY(&sp20, &gBallState.holdOffset, gBallState.holder->actor.rot.y);
                VADD(&sp10, &gBallState.holder->actor.pos, &sp20);
                VSUB(&sp20, &gBall.pos, &sp10);
                VSCALE(&sp20, 0.5);
                VSUB(&gBall.pos, &gBall.pos, &sp20);
            }
        } else {
            VCOPY(&gBall.pos, &gBallState.holder->actor.col->spheres[gBallState.holdSphere].unk00);
            vec3RotateQuat(&sp10, &gBallState.holdOffset, &gBallState.holder->actor.orient);
            VADD(&gBall.pos, &gBall.pos, &sp10);
            VADD(&gBall.pos, &gBall.pos, &gBallState.holder->actor.vel);
        }
        if (gBallState.holder->actor.kind == 0x1C) {
            vec3Normalize(&sp20);
            actorSquash(&gBall, &sp20, -3.0f, 0.5f);
            if (vec3Dist(&gBall.pos, &gBallState.holder->actor.pos) <
                gBallState.holder->actor.radius - 4.0f) {
                gBallState.state = BALL_STATE_INSIDE;
                gBall.flags |= ACTOR_FLAG_GRAVITY;
                VSUB(&gBall.vel, &gBall.pos, &gBall.prevPos);
                gBall.flags &= ~(ACTOR_FLAG_HIT_ACTORS | ACTOR_FLAG_HIT_WORLD);
            }
        } else {
            D_801ED3E0.w = gBallState.holder->actor.rot.y - gBallState.holderRot.y;
            axisAngleToQuat(&sp30, &D_801ED3E0);
            quatMul(&gBall.orient, &sp30, &gBall.orient);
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
                vec3RotateQuat(&sp20, &gPlayer.rideOffset, &gPlayer.ridden->orient);
            } else {
                vec3RotateY(&sp20, &gPlayer.rideOffset, gPlayer.ridden->rot.y);
            }
            VADD(&sp10, &gPlayer.ridden->pos, &sp20);
            VSUB(&sp20, &gPlayerActor.pos, &sp10);
            if (gPlayer.unk16 != 4) {
                VSCALE(&sp20, 0.5);
            }
            VSUB(&gPlayerActor.pos, &gPlayerActor.pos, &sp20);
        } else {
            VCOPY(&gPlayerActor.pos, &gPlayer.ridden->col->spheres[gPlayer.rideSphere].unk00);
            vec3RotateQuat(&sp10, &gPlayer.rideOffset, &gPlayer.ridden->orient);
            VADD(&gPlayerActor.pos, &gPlayerActor.pos, &sp10);
        }
        gPlayerActor.vel = gPlayer.ridden->vel;
    }
    if (((gPlayerActor.stats->state == PLAYER_STATE_BALL) | (gPlayerActor.stats->state == 0xC)) || gPlayerActor.stats->state == 0xF) {
        func_801B182C();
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
            if (gCamera.follow == &gPlayerActor.pos && func_801B2AF0()) {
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
                sp10.x = gCamera.unk17C;
                sp10.y = 0.0f;
                sp10.z = 0.0f;
                vec3RotateY(&sp10, &sp10, gCamEye.rot.y);
            } else {
                sp10.x = sp10.y = sp10.z = 0.0f;
            }
        } else {
            sp10.x = sp10.y = sp10.z = 0.0f;
        }
        if (gCamera.unk1B8 == 0) {
            vecXZSub(&sp20, gCamera.follow, &gCamera.lookAt.pos);
            vecXZAddTo(&sp20, &sp10);
            if (gCamera.unk178 != 0) {
                gCamera.unk178--;
            } else if (gCamera.unk174 < 20.0f) {
                gCamera.unk174 += MIN((20.0f - gCamera.unk174) / 8.0f, 1.0f);
            }
            max = gCamera.unk174;
            len = sqrtf(sp20.x * sp20.x + sp20.z * sp20.z);
            if (max < len) {
                vecXZAccScaled(&gCamera.lookAt.pos, &sp20, max / len);
            } else {
                vecXZAddTo(&gCamera.lookAt.pos, &sp20);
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
 * func_8015C4C8 is open-coded at 0x801622A4. */
s32 actorTouchWarp(Actor *arg0, Surf *arg1) {
    Trig *t;

    if (arg1->unk4C != 0) {
        if (arg1->unk4C->live != 1) {
            return 0;
        }
        t = arg1->unk4C;
        if ((arg0->kind == ACTOR_KIND_GLOVER && (t->flags & TRIG_GLOVER) && !func_8015C4C8() &&
             gPlayerActor.stats->state != PLAYER_STATE_ON_BALL && gPlayerActor.stats->state != 6) ||
            (arg0->kind == ACTOR_KIND_BALL &&
             (((t->flags & TRIG_BALL) && gPlayerActor.stats->state != 5 && gPlayerActor.stats->state != PLAYER_STATE_BALL) ||
              (gPlayerActor.stats->state == PLAYER_STATE_BALL && (t->flags & TRIG_BALL_IN_PLAY)))) ||
            ((t->flags & TRIG_OTHERS) && arg0->kind != 3 && arg0->kind != ACTOR_KIND_PROJECTILE)) {
            if (arg0 == &gBall) {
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
            } else if (arg0 == &gPlayerActor) {
                gPlayerStats[PSTAT_HURT_FRAMES] = 0;
                gPlayerActor.alpha = 100;
            }
            if (gPlayerActor.stats->state == PLAYER_STATE_BALL && (arg0 == &gPlayerActor || arg0 == &gBall)) {
                if (gPlayerActor.stats->warp != 0) {
                    return 0;
                }
                if (gBall.stats->warp != 0) {
                    return 0;
                }
                gPlayerActor.stats->warp = t;
                gPlayerActor.stats->warpTimer = t->shrinkFrames;
                gBall.stats->warp = t;
                gBall.stats->warpTimer = t->shrinkFrames;
            } else {
                if (t->flags & TRIG_SWAP) {
                    gPlayer.unk504 = t->shrinkFrames + t->growFrames;
                    if (arg0 == &gPlayerActor) {
                        gBall.stats->warp = t;
                        gBall.stats->warpTimer = t->shrinkFrames + 1;
                    } else if (arg0 == &gBall) {
                        gPlayerActor.stats->warp = t;
                        gPlayerActor.stats->warpTimer = t->shrinkFrames + 1;
                    }
                }
                arg0->stats->warp = t;
                arg0->stats->warpTimer = t->shrinkFrames;
            }
            sfxPlayAt(0x13D, &arg0->pos, 100, 0x80);
            return 1;
        }
    }
    return 0;
}

/* Free the actor's sub-blocks selected by arg1, one bit each.  `__inline`
 * without `static`: actorFree carries a copy with arg1 = 0x1F folded
 * through, so all five frees there are unconditional. */
__inline void actorFreeBlocks(Actor *arg0, s32 arg1) {
    if (arg0->model != 0) {
        jfree(&arg0->statMtx);
    }
    if (arg1 & 1) {
        jfree(&arg0->beh);
    }
    if (arg1 & 2) {
        jfree(&arg0->col);
    }
    if (arg1 & 4) {
        jfree(&arg0->anim);
    }
    if (arg1 & 8) {
        jfree(&arg0->shadow);
    }
    if (arg1 & 0x10) {
        jfree(&arg0->stats);
    }
}

/* Free the deform buffer of every node in a model tree, children first. */
void modelFreeDeform(MdlNode *arg0) {
    if (arg0->child != 0) {
        modelFreeDeform(arg0->child);
    }
    if (arg0->next != 0) {
        modelFreeDeform(arg0->next);
    }
    jfree(&arg0->mesh->uvsSaved);
}

/* Free every sprite of a model tree, logging each.  `__inline`: actorFree
 * carries a copy, and the format string is emitted once, here; static,
 * since nothing outside this file calls it (byte-identical either way). */
static __inline void modelFreeSprites(MdlNode *arg0) {
    s32 i;

    if (arg0->sub != 0) {
        for (i = 0; i < arg0->nSub; i++) {
            jfree(&arg0->sub[i].unk04);
            debugPrint(sprintf(gDebugBuf, "Freeing sprite %d from %s\n", i, arg0->name));
        }
    }
    if (arg0->child != 0) {
        modelFreeSprites(arg0->child);
    }
    if (arg0->next != 0) {
        modelFreeSprites(arg0->next);
    }
}

/* Destroy an actor: unlink it, free all five sub-blocks, its model's sprites
 * and its unkE0 buffer, then the record itself.  arg0's address is taken for
 * that last free, so it lives in its home slot and is reloaded after every
 * call. */
void actorFree(Actor *arg0) {
    actorUnlink(arg0);
    actorFreeBlocks(arg0, 0x1F);
    if (arg0->model != 0) {
        if (arg0->model->root != 0) {
            modelFreeSprites(arg0->model->root);
        }
        jfree(&arg0->planes);
    }
    jfree(&arg0);
}

/* Push the actor by arg2 along the direction D_801ED3E0 (an axis and an
 * angle, the angle set here from arg4) tilted so that "up" is the surface
 * normal arg1.  A normal pointing straight down has no cross product to tilt
 * about, so it is a half turn about x with the angle mirrored.
 *
 * ax.w is assigned before ax.x: the period assembler pooled pi ahead of 1.0
 * (0x80107484, 0x80107488), and the order of the pool is the order of the
 * li.s macros in cc1's output. */
void actorAccelOnSurface(Actor *arg0, Vec3f *arg1, f32 arg2, f32 arg3, f32 arg4, s32 arg5) {
    Quat q;
    Quat r;
    Quat ax;

    if (arg1->y == -1.0f) {
        D_801ED3E0.w = angleWrap(6.283185308 - arg4);
        ax.w = 3.1415927f;
        ax.xyz.x = 1.0f;
        ax.xyz.y = 0.0f;
        ax.xyz.z = 0.0f;
    } else {
        D_801ED3E0.w = arg4;
        vecXZPerp((Vec3f *)&ax, arg1);
        vecXZNormalize((Vec3f *)&ax);
        ax.w = acosTable(arg1->y);
    }
    axisAngleToQuat(&q, &D_801ED3E0);
    axisAngleToQuat(&r, &ax);
    quatMul(&q, &r, &q);
    actorAccelQuat(arg0, arg2, arg3, &q, arg5);
}

/* The same with the caller's own orientation in place of D_801ED3E0. */
static void actorAccelOnSurfaceQuat(Actor *arg0, Vec3f *arg1, f32 arg2, f32 arg3, Quat *arg4, s32 arg5) {
    Quat q;
    Quat r;
    Quat ax;

    q = *arg4;
    if (arg1->y == -1.0f) {
        ax.w = 3.1415927f;
        ax.xyz.x = 1.0f;
        ax.xyz.y = 0.0f;
        ax.xyz.z = 0.0f;
    } else {
        vecXZPerp((Vec3f *)&ax, arg1);
        vecXZNormalize((Vec3f *)&ax);
        ax.w = acosTable(arg1->y);
    }
    axisAngleToQuat(&r, &ax);
    quatMul(&q, &r, &q);
    actorAccelQuat(arg0, arg2, arg3, &q, arg5);
}

/* Give the actor a random unit spin axis: three components in -10..10,
 * normalised by vec3Normalize. */
void actorRandomSpinAxis(Actor *arg0) {
    arg0->spin.xyz.x = randInt(21) - 10;
    arg0->spin.xyz.y = randInt(21) - 10;
    arg0->spin.xyz.z = randInt(21) - 10;
    vec3Normalize(&arg0->spin.xyz);
}

