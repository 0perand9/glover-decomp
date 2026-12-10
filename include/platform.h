#ifndef PLATFORM_H
#define PLATFORM_H

/*
 * src/game/platform.c (world): plat*: platAdd, platMove, platPathUpdate,
 * platOrbitUpdate, platListInit
 */

#include "types.h"
#include "actor.h"
#include "maths.h"
#include "sound.h"

/* ---- the platform record --------------------------------------------------- */

/* A platform ("Platform", 0x180 bytes): the level's moving things that
 * actors stand on. Two links (unk00 runs oldest to newest from the
 * sentinel, unk04 the other way), a size, flags (PLAT_FLAG_*), the
 * optional behaviour blocks below, each named by its allocation tag, an id
 * the script and puzzles find it by, the stop words puzzles set, an Actor at
 * +0x80 (position act.pos, velocity act.vel, orientation act.orient, scale
 * act.scale, collision triangles act.planes) and its moving sound.
 * The evidence for the layout: notes/matching/platform.md. */
struct PlatDest;        /* +0x24  "Plat_Dest"  0x10  sw at 0x80188BEC. platform.c: Burst */
struct PlatOrbit;       /* +0x28  "Plat_Orbit" 0x4C  sw at 0x8018622C, 0x80187530 */
struct PlatSpin;        /* +0x2C  "Plat_Spin"  0x98  sw at 0x801855F8 and thirteen more */
struct PlatStr;         /* +0x30  "Plat_Str"   0x28  sw at 0x80188F00. platform.c: Drv */
struct PlatMvSpn;       /* +0x34  "Plat_MvSpn" 0x40  sw at 0x80185348 and four more. Gear, Rec40 */
struct PlatPath;        /* +0x38  "Plat_Path"  0x5C  sw at 0x80182FBC, 0x80188A18 */
struct PlatCrumb;       /* +0x3C  "Plat_Crumb" 0x34  sw at 0x80187144. Fall, Wave */
struct PlatPush;        /* +0x40  "Plat_Push"  8     sw at 0x8011C0B8, 0x80187308 */
struct PlatConf;        /* +0x44  "Plat_Conf"  0x18  sw at 0x801873E0. platform.c: Box */
struct PlatFan;         /* +0x48  "Plat_Fan" and "Plat_Magnet", 0x20 each: sw at 0x80186CB8, 0x80186D80 */
struct PlatTele;        /* +0x4C  "Plat_Tele"  0x18  allocated at 0x80186BEC; sw at 0x80186C68 */
struct PlatCat;         /* +0x50  "Plat_Cat"   0x24  sw at 0x80186A2C */
struct PlatRest;        /* +0x54  "Plat_Rest"  0x20  sw at 0x80186E64. platform.c: Port */
struct Blur;            /* +0x58  the motion-blur trail, "Blur" to its allocator
                         * (worldobj.c); Trail in platform.c. sw at 0x801883F8 */

struct Plat {
    /* 0x000 */ struct Plat *unk00;  /* the links: see above. lw at 0x80179ECC, sw at 0x80179EF0 */
    /* 0x004 */ struct Plat *unk04;  /* sw at 0x80179EFC; lw at 0x80179F28 (platUnlink) */
    /* 0x008 */ Vec3f halfExt;         /* 80179810, 8012C5E0, 8019A990; read a float at a time (lwc1
                                      * at 0x80179A14); no whole copy found. 80182090 and
                                      * 80180A80 had an f32 at +0xC, its y */
    /* 0x014 */ u32   flags;         /* flag bits. CHOICE of sign (EXCEPTIONS.md): u32 in six
                                      * files, s32 in four; only masked. lw at 0x80179888;
                                      * playerCanEnterState tests 0x200 at 0x801666B8 */
    /* 0x018 */ s32   exitKind;         /* 80179810 (lw at 0x8017D060), 80182090, 80165340, 8011C7F0 */
    /* 0x01C */ f32   maxSpeed;         /* lwc1 at 0x8017AC90; swc1 at 0x8011C0C8 */
    /* 0x020 */ struct Plat *parent;  /* another platform (four files). sw at 0x8017A094, lw at
                                      * 0x8015FC2C */
    /* 0x024 */ struct PlatDest  *dest;  /* lw at 0x80179898 */
    /* 0x028 */ struct PlatOrbit *orbit;  /* lw at 0x80179BB4, 0x8012A954 */
    /* 0x02C */ struct PlatSpin  *spin;  /* lw at 0x80179E28, 0x8015CE78 */
    /* 0x030 */ struct PlatStr   *str;  /* lw at 0x8017A38C. `drv` in 80179810; an s32 in 80182090's
                                           * main view of the record */
    /* 0x034 */ struct PlatMvSpn *mvSpn;  /* lw at 0x8017AD50, 0x80174910 */
    /* 0x038 */ struct PlatPath  *path;  /* lw at 0x8017A700, 0x8012DE58 */
    /* 0x03C */ struct PlatCrumb *crumb;  /* lw at 0x80179D84 */
    /* 0x040 */ struct PlatPush  *push;  /* lw at 0x8017CFB0, 0x8011C2D8 */
    /* 0x044 */ struct PlatConf  *conf;  /* lw at 0x8017C074 */
    /* 0x048 */ struct PlatFan   *fan;  /* lw at 0x80186CD8 */
    /* 0x04C */ struct PlatTele  *tele;  /* sw at 0x8017AED8 */
    /* 0x050 */ struct PlatCat   *cat;  /* lw at 0x80186A90; an s32 in 8015C350 (lw at 0x8015FCA4),
                                           * which only tests it */
    /* 0x054 */ struct PlatRest  *rest;  /* lw at 0x8017A558, 0x8016A35C. 80165340 typed the pointee
                                           * ActAnim from an s16 at +2 of it; it is this block */
    /* 0x058 */ struct Blur      *blur;  /* lw at 0x8017C648, 0x80188404 */
    /* 0x05C */ Vec3f carry;         /* A Vec3f: platVelocityAt copies it whole (lw at 0x8015CE98,
                                      * 9C, A0). 80182090 had f32[3] and only takes its address;
                                      * 801B4010 reads x and z (lwc1 at 0x801B4D30, 0x801B4D2C) */
    /* 0x068 */ f32   pull;         /* 8015C350 (lwc1 at 0x8015CE5C), 801B4010, 80182090 */
    /* 0x06C */ s16   id;            /* the number a platform is found by (platFind and
                                      * platFindNext compare it: lh at 0x8017DBB8, 0x8017DBF0).
                                      * CHOICE of name: `id` in 80179810 and 8012C5E0, which
                                      * have nearly every use; unk06C in 8011AB30 */
    /* 0x06E */ u16   planesFrame;         /* lhu at 0x8017D040, 0x8015B778 */
    /* 0x070 */ f32   bounce;         /* swc1 at 0x80187D84; lwc1 at 0x80176C50 */
    /* 0x074 */ u8    bounceAxes[3];      /* one byte per axis: actorCollidePoly (80155B90) indexes it with
                                      * a variable, base first (addu $v0,$s5,$s0 at 0x80159E3C);
                                      * 80182090 stores [0], [1], [2] (sb at 0x80182EDC,
                                      * 0x80187264, 0x80187278) */
    /* 0x077 */ u8    pad77;
    /* 0x078 */ u16   pathStop;         /* lhu at 0x8017AAF8, 0x80174A18 */
    /* 0x07A */ u16   spinStop;         /* lhu at 0x8017B480 */
    /* 0x07C */ u16   orbitStop;         /* lhu at 0x8017BC00 */
    /* 0x07E */ u8    pad7E[2];
    /* 0x080 */ Actor act;           /* see above. CHOICE of name: `act` in four of the five files
                                      * that had it as an Actor */
    /* 0x164 */ SfxSlot sfx;      /* lw at 0x80179F78, 0x8012A8D8 */
}; /* 0x180 */

/* Plat.flags. Each is named for what the code does with it; 8 (set with
 * HARMFUL by script op 0x8E; collide.c marks the toucher's stats with it)
 * stays a number. */
#define PLAT_FLAG_DESTROY           0x00002 /* platsUpdate destroys it this frame, with its Plat_Dest burst */
#define PLAT_FLAG_INTANGIBLE        0x00004 /* no collision planes: crumbled, hidden by a puzzle, a spike, script ops 0x64/0xA8 */
#define PLAT_FLAG_TURN_CAPPED       0x00010 /* platTurn holds the turn within +-PlatSpin.maxTurn */
#define PLAT_FLAG_PATH_REVERSES     0x00020 /* platPathUpdate turns back at either end of the path */
#define PLAT_FLAG_TURNS_WITH_PARENT 0x00040 /* platFollowParent adds the parent's turn to its angles (op 0x7B) */
#define PLAT_FLAG_NO_MODEL          0x00080 /* made without a model (op 0x5D, atBonus): no planes built */
#define PLAT_FLAG_BREAKABLE         0x00100 /* collide.c destroys it when a fast actor (actor flag 0x200) hits it */
#define PLAT_FLAG_CARRIES           0x00200 /* moves what touches it at Plat.carry, or pulls it (Plat.pull): platVelocityAt */
#define PLAT_FLAG_LOOK_AT_HAND      0x00400 /* platTurn turns it to face Glover (script keyword LOOKATHAND) */
#define PLAT_FLAG_LOOK_AT_BALL      0x00800 /* ... to face the ball (LOOKATBALL) */
#define PLAT_FLAG_LOOK_AT_POINT     0x01000 /* ... to face its path's next stop (LOOKATPOINT) */
#define PLAT_FLAG_GO_FORWARDS       0x02000 /* flies along its own heading, banking into turns (GOFORWARDS) */
#define PLAT_FLAG_HARMFUL           0x04000 /* touching it hurts Glover and bursts the ball (collide.c) */
#define PLAT_FLAG_SELF_RIGHTING     0x10000 /* platSpinUpdate eases its orientation back to upright (op 0x9F) */
#define PLAT_FLAG_STATIC            0x20000 /* nothing moves it, so its planes are never rebuilt (landLoad sets it) */
#define PLAT_FLAG_BOWLING_BREAKS    0x40000 /* the ball as a bowling ball (kind 1) moving fast destroys it (collide.c) */
#define PLAT_FLAG_QUIET_DESTROY     0x80000 /* destroyed without the puff and the second kind of piece */

/* Plat.pathStop, spinStop and orbitStop, which puzzle actions set
 * (ACTION_FLAG_STOP_AT_*): stop at the first stop, or at the next one;
 * platPathUpdate marks a path that has stopped. */
#define PLAT_STOP_AT_FIRST 0x001
#define PLAT_STOP_AT_NEXT  0x002
#define PLAT_STOP_STOPPED  0x800

/* The list of platforms at 0x802904D0: the number linked, then a sentinel.
 *
 * THAT THE COUNT AND THE SENTINEL ARE ONE OBJECT is the ROM's: platListInit
 * forms the sentinel's address from the count's with one `addiu $v1,$v0,4`
 * (0x80179EB4), and platAdd the same way (0x80179EEC); cse can only
 * relate two addresses that share a symbol.
 *
 * What the ROM does NOT show is that the sentinel is a whole platform. Only
 * its two links are touched (0x802904D4 and 0x802904D8); it is compared with
 * and assigned to platform pointers, which is why it is one here, as with
 * ActorList. The split has no symbol from 0x802904DC up to 0x80292C10 (no
 * instruction forms an address there), so no other declaration competes for
 * the body. */
struct PlatList {
    /* 0x000 */ s32  count;
    /* 0x004 */ Plat sentinel;
}; /* 0x184 */

/* What hangs off Plat+0x24, "Plat_Dest" to its allocator (0x10 bytes): what
 * a platform leaves behind when it is destroyed -- how many pieces, the
 * model they use and a sound (its three sfxPlayAt arguments).
 * platform.c's Burst and the loader's Unk24 (landload.c). +0x08 is
 * a word: the loader stores an s16 into it with `sw`, platform.c passes
 * it to sfxPlayAt's s16 parameter, narrowed to `lh 0xA`, as Stop's +0x10.
 * The loader's u16 halves are stores. */
struct PlatDest {
    /* 0x00 */ s32   pieces;
    /* 0x04 */ struct ActSkel *model;
    /* 0x08 */ s32   unk08;
    /* 0x0C */ s16   unk0C;
    /* 0x0E */ s16   burstSfx;
}; /* 0x10 */

/* What hangs off Plat+0x28, "Plat_Orbit" (0x4C bytes): a platform swinging
 * round a centre. platform.c's Orbit names it whole; the loader
 * (landload.c) flattens the sound and indexes the centre as f32[3]
 * (here `(&v.x)[i]`, byte-identical); game.c and puzzle.c
 * name a few members. In platform.c's terms, those of a PlatSpin: a
 * speed, per-axis flags marking the axis the circle is about, a countdown
 * (unk0A, reloaded from unk08), stops round the circle or an arc (unk10
 * either side of unk14), the centre, the present angle, and the sounds.
 * +0x44 is a word, as PlatDest's +0x08 (platform.c reads `lh 0x46`). */
struct PlatOrbit {
    /* 0x00 */ f32   speed;
    /* 0x04 */ s8    axes[3];
    /* 0x07 */ u8    pad07;
    /* 0x08 */ s16   pause;
    /* 0x0A */ s16   wait;
    /* 0x0C */ u8    numStops;
    /* 0x0D */ u8    nextStop;
    /* 0x0E */ u8    pad0E[2];
    /* 0x10 */ f32   flip;
    /* 0x14 */ f32   startAngle;
    /* 0x18 */ Vec3f centre;
    /* 0x24 */ f32   angle;
    /* 0x28 */ SfxSlot sfx;
    /* 0x44 */ s32   unk44;
    /* 0x48 */ s16   unk48;
    /* 0x4A */ s16   stopSfx;
}; /* 0x4C */

/* What hangs off Plat+0x30, "Plat_Str" (0x28 bytes): two vectors and two
 * counters (platform.c's Drv, whose names these are): two corner
 * vectors, a frame count and a signed phase counter. The corners are Vec3f
 * because platSetupPlanes copies Plat+0x13C into the first as one aggregate;
 * platStrUpdate walks all three with an index. The loader
 * (landload.c's Unk30) memcpy's into +0x0C, +0x18, +0x1C and sets
 * +0x1A; actor.c and debug.c read the float at +0x04. */
struct PlatStr {
    /* 0x00 */ Vec3f a;
    /* 0x0C */ Vec3f b;
    /* 0x18 */ s16   steps;
    /* 0x1A */ s16   phase;
    /* 0x1C */ s16   hold;
    /* 0x1E */ u8    pad1E[0xA];
}; /* 0x28 */

/* What hangs off Plat+0x34, "Plat_MvSpn" (0x40 bytes): three couplings to
 * other platforms. Its turn times turnVelScale scales a velocity (vel
 * plus the driven platform's own velBias) given to the platforms with
 * turnVelId; its turn times turnSpinScale becomes the PlatSpin speed of
 * those with turnSpinId; its movement along moveAxis times moveSpinScale
 * the PlatSpin speed of those with moveSpinId. player.c gives vel to the
 * platforms with id standId[0] while Glover stands on this one. */
struct PlatMvSpn {
    /* 0x00 */ Vec3f vel;
    /* 0x0C */ s16   standId[2];
    /* 0x10 */ f32   turnVelScale;
    /* 0x14 */ s16   turnVelId;
    /* 0x16 */ u8    pad16[2];
    /* 0x18 */ f32   turnSpinScale;
    /* 0x1C */ s16   turnSpinId;
    /* 0x1E */ u8    pad1E[2];
    /* 0x20 */ f32   moveSpinScale;
    /* 0x24 */ s16   moveSpinId;
    /* 0x26 */ u8    pad26[2];
    /* 0x28 */ Vec3f moveAxis;
    /* 0x34 */ Vec3f velBias;
}; /* 0x40 */

/* What hangs off Plat+0x40, "Plat_Push" (8 bytes): per-axis flags and a
 * float. The flags are signed: as u8, actorCollidePoly (collide.c)
 * changes; the
 * loader (landload.c's Push) only sets them. levplat.c (its
 * Node) uses the float only. */
struct PlatPush {
    /* 0x00 */ s8  axes[3];
    /* 0x03 */ u8  pad03;
    /* 0x04 */ f32 unk04;
}; /* 0x08 */

/* What hangs off Plat+0x44, "Plat_Conf" (0x18 bytes): a box a platform is
 * confined to, three lower bounds and three extents, which platMove
 * (platform.c) walks an axis at a time. One array:
 * puzzle.c indexes all six with one variable (`[c->unk0A]` up to 5 and
 * `[c->unk0A - 3]`); platform.c and the loader had two f32[3] and read
 * the extents as `[3 + i]` here, byte-identical. Nothing shows it to be a
 * Box (RENAMES.md). */
struct PlatConf {
    /* 0x00 */ f32 bounds[6];
}; /* 0x18 */

/* What hangs off Plat+0x50, "Plat_Cat" (0x24 bytes): a catapult's arm.
 * Read off playerCatapultUpdate (player.c), the only function that looks
 * inside one: where the thing thrown is drawn to (relative to the platform),
 * the push and the upward speed it leaves with, an armed flag, two
 * countdowns and the arm's swing. Four views (ObjCat, the loader's Cat, two
 * bare completions); player.c's is the text. +0x20 is a word: as an
 * s16, playerCatapultUpdate changes; the loader memcpy's two bytes to its address,
 * which compiles the same either way. */
struct PlatCat {
    /* 0x00 */ Vec3f seat;
    /* 0x0C */ f32   throwSpeed;
    /* 0x10 */ f32   throwLift;
    /* 0x14 */ s16   on;
    /* 0x16 */ s16   unk16;
    /* 0x18 */ s16   settleTimer;
    /* 0x1A */ s16   launchTimer;
    /* 0x1C */ f32   swing;
    /* 0x20 */ s32   launchDelay;
}; /* 0x24 */

/* What hangs off Plat+0x2C, "Plat_Spin" (0x98 bytes): the platform's own
 * rotation. A speed, per-axis "this axis turns" flags, the angles this
 * frame and last and the turn applied to each, either equal stops round the
 * circle (numStops, nextStop) or an arc to swing through (flip either side
 * of unk30), a countdown that holds it at a stop (wait, reloaded from
 * pause), and its sounds. platTurn adds per-axis seeking of `goal` (seek)
 * with an acceleration and a speed limit, a spring back to zero, limits
 * either side of unk30 (limit, or fractions of unk24, chosen by unk10's
 * bits), damping and banking. The evidence for the layout:
 * notes/matching/platform.md. */
struct PlatSpin {
    /* 0x00 */ f32   speed;
    /* 0x04 */ Axes4 axes;
    /* 0x08 */ u8    snaps;          /* a byte: platTurn tests it >= 2 and divides pi by
                                      * it (lbu); the loader memcpy's two bytes to its address */
    /* 0x09 */ u8    pad09;
    /* 0x0A */ s16   pause;
    /* 0x0C */ u8    numStops;
    /* 0x0D */ u8    nextStop;
    /* 0x0E */ s16   wait;
    /* 0x10 */ u16   unk10;
    /* 0x12 */ u8    pad12[2];
    /* 0x14 */ f32   flip;
    /* 0x18 */ f32   spring;
    /* 0x1C */ f32   accel;
    /* 0x20 */ s32   unk20;
    /* 0x24 */ f32   unk24;
    /* 0x28 */ f32   limit;
    /* 0x2C */ f32   maxTurn;
    /* 0x30 */ f32   unk30;
    /* 0x34 */ f32   bank;
    /* 0x38 */ Vec3f angle;
    /* 0x44 */ Vec3f prevAngle;
    /* 0x50 */ Vec3f turn;
    /* 0x5C */ Vec3f goal;
    /* 0x68 */ s8    seek[3];
    /* 0x6B */ u8    pad6B;
    /* 0x6C */ f32   damping;          /* its damping; nmeUpdateEvilRobot sets 1.0f (swc1 at 0x801A51F4) */
    /* 0x70 */ f32   unk70;
    /* 0x74 */ SfxSlot sfx;
    /* 0x90 */ s32   unk90;
    /* 0x94 */ s16   unk94;
    /* 0x96 */ s16   stopSfx;
}; /* 0x98 */

/* What hangs off Plat+0x3C, "Plat_Crumb" to its allocator (0x34 bytes,
 * jalloc at 0x80187144's call): a platform that crumbles. A frame
 * counter and its two bounds, a float, a vector and the sound it plays.
 * Three views: platform.c's Fall (the counter and bounds, read), the
 * script loader's Crumb (landload.c, which only stores, the sound's
 * members flattened), game.c's Wave (the sound only). The bounds
 * are s16 as platform.c compares them; the loader's u16 stores are the
 * same `sh`.
 * CHOICE of names: the typedef after the allocation and the tag, as
 * PlatFan; `sfx` as game.c and BuzzerNode. */
struct PlatCrumb {
    /* 0x00 */ s16   timer;
    /* 0x02 */ s16   breakAt;
    /* 0x04 */ s16   fallAt;
    /* 0x06 */ u8    pad06[2];
    /* 0x08 */ f32   weight;
    /* 0x0C */ Vec3f home;
    /* 0x18 */ SfxSlot sfx;
}; /* 0x34 */

/* Stop: one point of a platform's path ("Path_Point", 0x18 bytes, allocated by
 * landload.c's loader, which called it PathPoint). Five files; the text
 * is src/game/platform.c's.
 * +0x10 is a word: landOpPlatPath (landload.c) stores an s16 into it
 * with `sw`; platPathUpdate (platform.c) passes it to sfxPlayAt's
 * s16 parameter, which cc1 narrows to `lh` of the low half (+0x12, at
 * 0x8017AA20). Both
 * objects are byte-identical so; the s16 at +0x12 they had before cannot
 * give the loader's store. */
struct Stop {
    /* 0x00 */ Vec3f pos;
    /* 0x0C */ s16   wait;
    /* 0x0E */ u8    pad0E[2];
    /* 0x10 */ s32   unk10;
    /* 0x14 */ s16   unk14;
    /* 0x16 */ s16   arriveSfx;
};

/* What hangs off Plat+0x38, "Plat_Path" to its allocator (0x5C bytes,
 * platAddPathPoint in landload.c): up to twenty stops, a countdown, the
 * direction of travel, how many stops there are, the stop being made for and
 * the one last reached, and the speed (the loader sets it: swc1 at
 * 0x80185F7C).
 * Nine views in nine files (Path in four, Anim, ObjPath, PlatPath, two bare
 * completions of the tag); they agree at every offset any of them reaches.
 * unk54 is signed: platform.c adds it into a modulus; the loader's u8
 * is a store of 1.
 * CHOICE of names: `stops`, four files' (`points` in the loader, which
 * allocates them; levplat.c named the first two); `numPoints`, the
 * loader's, which counts them up to 20 (`unk55` in four files). */
struct PlatPath {
    /* 0x00 */ Stop *stops[20];
    /* 0x50 */ s16   wait;          /* the countdown; nmeUpdateEvilRobot: lh at 0x801A4EF4, sh at
                                      * 0x801A4EC4; levelExitObjUpdate sets it (0x80124A58) */
    /* 0x52 */ u8    pad52[2];
    /* 0x54 */ s8    dir;
    /* 0x55 */ u8    numPoints;
    /* 0x56 */ u8    target;
    /* 0x57 */ u8    reached;
    /* 0x58 */ f32   accel;
}; /* 0x5C */

/* Chain: platform.c's, and landload.c's rope records (it was
 * that file's PlatRec, the same four members). Ten runs of objects with consecutive ids whose rotations are coupled
 * (platChainsUpdate); a zero stiffness ends the table.  The table stops on the
 * byte gPlatList starts.  landload.c fills one per rope
 * (opcode 0x8D: the ids of its first and last plank, the float the script
 * gives it) and clears ten. */
struct Chain {
    /* 0x00 */ s32 first;
    /* 0x04 */ s32 last;
    /* 0x08 */ f32 stiffness;
    /* 0x0C */ s32 unk0C;
}; /* 0x10 */

/* ObjRest: one definition for 7 files (80165340, 8011C7F0, 80179810, 80182090, 8018E660, 801A6820, 801AE510). Merged by notes/reconcile/unify.py from the members each file's code reaches; each member names the first file that does. */
struct PlatRest {
    /* 0x00 */ u8 pad00[0x2];
    /* 0x02 */ s16 countdown; /* 80165340 */
    /* 0x04 */ Vec3f camPos; /* 8011C7F0 */
    /* 0x10 */ f32 unk10; /* 801A6820 */
    /* 0x14 */ s16 armed; /* 8011C7F0 */
    /* 0x16 */ u8 pad16[0x1];
    /* 0x17 */ u8 unk17; /* 80182090 */
    /* 0x18 */ f32 sizeTarget; /* 80179810 */
    /* 0x1C */ f32 facing; /* 80179810 */
}; /* 0x20 */

void platsUpdate(void);
void platListInit(void);
void platAdd(Plat *n);
void platDestroy(Plat *o, s32 children);
void platUpdate(Plat *o);
void platSetupPlanes(Plat *o, f32 lift);
void platUpdatePlanes(Plat *o);
/* The id is s32, not s16: the ROM's callers pass an int unnarrowed
 * (notes/matching/platform.md). */
Plat *platFind(s32 id);
Plat *platFindNext(Plat *n, s32 id);
void platRestSequence(void);

extern s8 gEulerOrder[];

/* platform.c's .bss: the rope table and the list of platforms. */
extern Chain gPlatChains[10];
/* The list of platforms: see PlatList in include/platform.h for why the count
 * and the sentinel are one object. Two held files still name the sentinel
 * as a symbol of its own, D_802904D4 (notes/reconcile/BLOCKERS.md). */
extern PlatList gPlatList;

#endif /* PLATFORM_H */
