#ifndef ACTOR_H
#define ACTOR_H

/*
 * src/game/actor.c (physics): the actor layer: actorListsInit, actorLink,
 * actorMove, actorFree, ...
 */

#include "types.h"
#include "maths.h"

/* ---- the actor record ---------------------------------------------------- */

/* The sub-objects actorAllocParts (draw.c) hangs off an actor, one per
 * flag bit. The ROM names them in the strings it passes to the allocator and
 * gives their sizes in the same calls:
 *
 *   +0xD0  "ActBeh%d"   0x50 bytes      +0xCC  "Act_Shad"   0x58 bytes
 *   +0xD8  "ActCol%d"   0x18C bytes     +0xD4  "Act_Stats"  0x34 bytes
 *   +0xDC  "Act_Anim"   0x50 bytes
 *
 * +0xC8 is the model handle; nothing in the ROM names it.
 *
 * The four below are merged from every file's own definition: a member is
 * named when some file's matched code reaches it, the files are listed
 * after it, and the size is the allocator's. No two files disagreed about a
 * member of these four except where noted. ActSkel and ActCol are completed
 * further down (with the model tree and the spheres they point to). */
struct ActSkel;
struct ActCol;

/* Types the four structs below point to that only one file describes. By tag
 * only, completed in that file; the tag names are ours. */
struct StatsTrig;       /* ActStats.unk0C, actor.c's `Trig` */

/* Actor.beh, "ActBeh%d". 0x50 bytes by the allocator call, and again by
 * nmeChangeType (nme.c), which points Actor.beh at &gActBeh[i] with
 * the index scaled i*5*16. */
struct ActBeh {
    /* 0x00 */ f32 mass;            /* 80165340, 801B7B40, 80133E60 (lwc1 at 0x80137DCC), 801B4010 */
    /* 0x04 */ f32 accel;           /* 80165340, 80180A80, 80133E60 (lwc1 at 0x80137DB4), 80191120, 80197360 */
    /* 0x08 */ f32 maxSpeed;        /* 80165340, 80162BE0, 80197360, 80133E60 (passed as a float
                                     * argument, lw $a1,0x8($v0) at 0x80139798) */
    /* 0x0C */ f32 moveSpeed;       /* 80165340, 80191120, 80197360, 80133E60 (lwc1 at 0x80138368) */
    /* 0x10 */ f32 minSpeed;        /* 80165340: playerInit sets it to 0.1, swc1 0x10($v0) at 0x80175B64 */
    /* 0x14 */ f32 slopeLimit;      /* 80165340: ... and this to 0.5, swc1 0x14($v0) at 0x80175B78 */
    /* 0x18 */ f32 damping;         /* 8015C350, 80133E60, 80162BE0, 80197360 */
    /* 0x1C */ f32 spinDamping;     /* 8015C350, 80133E60, 80162BE0 */
    /* 0x20 */ f32 bounce;          /* 80162BE0 (swc1 $f0,0x20($v0) at 0x80162DB0, camReset).
                                     * 80133E60 names it too; no instruction of its own */
    /* 0x24 */ s8  steer[3];        /* 8015C350 indexes it with a variable. 80133E60 and 80162BE0 named
                                     * [0] and [1] as members of their own (unk24 and unk25): [1] is read
                                     * with `lb 0x25($v0)` at 0x80136950 and stored at 0x80136474 */
    /* 0x27 */ u8  pad27;
    /* 0x28 */ f32 turnSpeed;       /* 8015C350, 80165340, 80162BE0, 80133E60 (swc1 at 0x80136A88) */
    /* 0x2C */ f32 unk2C;           /* 801425D0, 801B4010 */
    /* 0x30 */ f32 squashMax;       /* 80197360: passed on as a float argument,
                                     * lw $a3,0x30($v0) at 0x80199A38 (nmeUpdateDennis) */
    /* 0x34 */ f32 squashScale;     /* 801AE510: lwc1 0x34($v0) at 0x801B10F8 (actorSquash) */
    /* 0x38 */ f32 squashStop;      /* 801A8E30: swc1 0x38($v0) at 0x801A9FA8 (bulletSetup);
                                     * 8015C350: lwc1 0x38($v0) at 0x8015D2FC (actorUpdate) */
    /* 0x3C */ f32 squashFreq;      /* 801AE510: lwc1 0x3C($v0) at 0x801B2284 (actorSquash) */
    /* 0x40 */ f32 squashDecay;     /* 801A8E30: swc1 0x40($v0) at 0x801A9FC8 (bulletSetup);
                                     * 8015C350: lwc1 0x40($v0) at 0x8015D2C4 (actorUpdate) */
    /* 0x44 */ u32 flags;           /* 801AE510; s32 in 80191120 */
    /* 0x48 */ f32 sphereRadius;    /* 8019A990, through its private view (lwc1 0x48($v0) at 0x801A4130,
                                     * nmeUpdateKloset). 80191120 names it too; no instruction of its own */
    /* 0x4C */ f32 sphereRate;      /* 80165340, 80133E60 */
}; /* 0x50 */

/* Actor.stats, "Act_Stats".
 * squash (+0x18) is written as an integer zero by actorAllocParts and read as a float
 * by actorDraw (both draw.c), so it is spelled as both: an f32
 * member would make the store go through a float register, an s32 member
 * would make the compare an integer one. */
struct ActStats {
    /* 0x00 */ s8  health;          /* SIGNED: levelcode.c reads it with `lb` -- prehistBossUpdate at
                                     * 0x80130A74, 0x80130C70, 0x80130EFC, 0x80131000, 0x80131054 and
                                     * 0x80131124, and carnivalBossUpdate at eleven more sites,
                                     * 0x8012D4F4 the first. It was u8 from 80191120, whose only use is
                                     * `unk00--` (lbu/sb 0x0($v1) at 0x801961E4/EC, nmeKill): that is
                                     * lbu / addiu -1 / sb under either type, as is the same decrement in
                                     * prehistBossUpdate (0x80130C54) */
    /* 0x01 */ u8  damage;          /* 80155B90: lbu 0x1($v0) at 0x801562A0 (actorCollideActors) */
    /* 0x02 */ s8  enemyIndex;      /* 801425D0, 80165340, 80191120 */
    /* 0x03 */ s8  warpTimer;       /* 8015C350 */
    /* 0x04 */ s16 state;           /* the actor's state. 8011AB30, 8015C350, 80165340, 80180A80, 8019A990,
                                     * 801B7B40, 80191120, 801B4010, 80133E60 (lh 0x4($v0) at 0x80136424) */
    /* 0x06 */ s16 prevState;       /* 80165340 */
    /* 0x08 */ u8  unk08;           /* 80191120 (lbu $v0,0x8($v0) at 0x80193CA8, nmePickWanderPoint; again at
                                     * 0x80194C60). 80133E60 names it too; no instruction of its own */
    /* 0x09 */ u8  unk09;           /* 8011AB30, 80165340, 801779C0, 80197360, 80133E60 (lbu 0x9($v0) at
                                     * 0x801368C0), 801B4010: where the actor is against the surface, 1..4 */
    /* 0x0A */ u8  unk0A;           /* named by 801B4010 ("it has been under one"). 80165340 clears the
                                     * ball's: `sb $zero,0xA($v0)` at 0x80168950 and `sb $zero,0xA($t0)` at
                                     * 0x80169488 (playerSetState) */
    /* 0x0B */ u8  unk0B;           /* 80155B90: sb 0xB($v1) at 0x8015A6D8 (actorCollidePoly);
                                     * 8015C350: sb $zero,0xB($v0) at 0x8015E164 (actorCollideAndFall) */
    /* 0x0C */ struct StatsTrig *warp; /* 8015C350 */
    /* 0x10 */ f32 stretchXZ;       /* 801425D0 */
    /* 0x14 */ f32 stretchY;        /* 801425D0 */
    /* 0x18 */ union { s32 i; f32 f; } squash; /* 801425D0; 80191120 reads the float */
    /* 0x1C */ s16 squashFrame;     /* 801AE510: lh 0x1C($v1) at 0x801B1110, sh at 0x801B22C4 (actorSquash) */
    /* 0x1E */ u8  pad1E[0x2];
    /* 0x20 */ Quat squashRot;      /* 801425D0 */
    /* 0x30 */ s16 unk30;           /* 80191120 (lh/sh 0x30($a0) at 0x80195754/64, nmeUpdate;
                                     * sh at 0x801961FC, nmeKill) */
    /* 0x32 */ u8  pad32[0x2];
}; /* 0x34 */

/* One actor: the player, the ball, the camera's and the scene's own records,
 * every enemy and prop. 0xE4 bytes: loadCommonModels (draw.c) steps
 * through D_80297940[] and gBallHitMarks[] with `addiu $s0,$s0,0xE4` at
 * 0x80142F38. The ROM calls it "Actor" (the strings at 0x80108E08).
 *
 * The files called it Actor (seven), Scene, World, Ent, Cam, Nme's first
 * 0xE4 bytes and more; notes/reconcile/inventory_classes.md has the list and
 * how each was linked. A member is named here when some file's matched code
 * reads or writes it, and the files after each member are the ones that do.
 * Bytes no matched function touches are padding. The member names and their
 * evidence are notes/names/physics.tsv's; the offset names they replaced
 * are the offsets each member's comment starts with.
 *
 * WHERE THE FILES DISAGREED:
 *  - next and flags are full words: loadCommonModels clears one with
 *    `sw $zero` and ORs 4 into the other with lw/ori/sw.
 *  - eyeDistSq is an f32 here (the culling test reads a float). drawScene
 *    in draw.c walks the same records through a second view, its
 *    local `Obj` (0x120 bytes), in which +0x18 is STORED as an s32 by the
 *    render pass. Both are matched code. Not reconciled: that view is still
 *    local to that file, and whether the original had a union there, a cast
 *    or two structs is open.
 *  - unk22 was u8 in draw.c and nme.c, which only store
 *    to it; s8 is from `lb 0x22($v0)` in playerStateUpdate.
 *  - flags was s32 in five files and u32 in five. u32: CHOICE, no matched
 *    function does anything to it that tells the two apart.
 *  - pos, vel and scale were three separate f32 in the files that only
 *    touch one axis at a time and a vector in the files that pass them to
 *    the vector functions; the vector is the wider claim and the proven one.
 *  - rot and targetRot (the three angles, current and target) are Vec3f
 *    structs THAT SOME CODE INDEXES. Each is copied whole somewhere, which
 *    only a struct can do: rot by nmeGrab (three words at
 *    0x80194EF8) and nmeUpdate in nme.c, targetRot by
 *    playerStateUpdate (three lw/sw, case 36). Each is also indexed with a
 *    variable in actor.c (actorSteerAngle; actorMove's loop over
 *    the three axes), and that code is byte-identical written
 *    `(&p->rot.x)[i]` on the struct. So the struct spelling serves every
 *    file and the array spelling cannot serve two of them. rot was
 *    `f32 unk78[3]` here until that was measured (notes/reconcile/
 *    RENAMES.md): with it a Vec3f and all fifteen files respelled, every
 *    object links to the same bytes, including fadeCreate
 *    (game.c), whose comment had the array as required against
 *    three SEPARATE scalars; a member of a nested struct does what the
 *    array element did there. eulerToQuat takes the angles as `f32 *`
 *    and indexes them through a table; its callers pass `&v.x`.
 *  - rotVel (what actorMove adds to rot each frame, per axis) is an
 *    array because the one file that reaches it indexes it and nothing
 *    copies it whole. By analogy with its neighbours it may be a Vec3f too;
 *    the ROM does not show it.
 *
 *  - spin is a Quat because actor.c reads .x/.y/.z/.w and hands
 *    it to axisAngleToQuat. CHOICE, with a known cost: it is used as an axis
 *    and an angle, not as a quaternion, and two matched files each need a
 *    cast to treat its first three floats as a vector (actor.c
 *    `(Vec3f *)&arg0->spin` to normalise it; ball.c, where the ROM
 *    copies those three floats as one aggregate and stores the fourth
 *    separately). The same is true of the global at 0x801ED3E0 it is copied
 *    from. A type shaped { Vec3f; f32 } would need neither cast. Whether
 *    that would be a second type or Quat itself is open: playerStateUpdate uses
 *    one 16-byte local (0x48 on its frame) as a quaternion in one case and
 *    fills it as an axis and an angle for axisAngleToQuat in another, which
 *    one type explains and two block-scoped locals sharing a slot would
 *    explain as well. Either way it is a rename of member accesses across
 *    the tree for the sake of two casts, and is not done.
 *
 * NOT ON THIS DEFINITION YET: the 0x300-byte record that opens with an actor
 * (`Nme`, `Rec`, `Stage`) and some per-function views in
 * landload.c. notes/reconcile/STATUS.md lists every file and
 * where it stands. */
struct Actor {
    /* 0x00 */ struct Actor *next;      /* gActors's links (actorLink, actorUnlink); */
    /* 0x04 */ struct Actor *prev;      /* 801425D0 clears next */
    /* 0x08 */ struct Actor *planeNext; /* gPlaneActorList's links: actors whose planes */
    /* 0x0C */ struct Actor *planePrev; /* are collided with (not flag 4) */
    /* 0x10 */ struct Actor *sortNext;  /* D_80269F70's links, kept sorted by eyeDistSq */
    /* 0x14 */ struct Actor *sortPrev;  /* (actorSortInsert) */
    /* 0x18 */ f32   eyeDistSq;         /* squared distance to the eye, set by the render pass.
                                         * 801425D0, 8015C350, 801A6820 */
    /* 0x1C */ s32   statMtx;           /* 801425D0: jalloc(0x40, 1, "statMtx"); a pointer in 8015C350 */
    /* 0x20 */ s16   kind;              /* 1 Glover, 2 the ball, 4 carried; an enemy's ActBeh index.
                                         * 8015C350, 80165340, 80182090, 80191120 */
    /* 0x22 */ s8    unk22;             /* 2: actorUpdate unlinks it. 801425D0, 80165340, 80191120,
                                         * 8019A990, 801B7B40 */
    /* 0x23 */ u8    unk23;             /* 80179810: `lbu 0xA3($s0)` at 0x8017D034, the actor at Obj+0x80.
                                         * 801B4010: `lbu $v1,0x23($s1)` at 0x801B4E18, a period in frames
                                         * (waterUpdate divides gModeFrames by it) */
    /* 0x24 */ s16   timer;             /* a countdown its owner steps (bullets', particles' life) */
    /* 0x26 */ s16   alpha;             /* opacity, 0 not drawn; 8010E0D0, 8011AB30, 8011C7F0, 801425D0 */
    /* 0x28 */ u32   flags;             /* ten files; notes/subsystems/physics.md lists the bits */
    /* 0x2C */ struct Actor *owner;     /* the holder / shooter; never collided with.
                                         * 8011AB30, 8015C350, 80165340, 801B7B40 */
    /* 0x30 */ f32   radius;            /* bounding radius (actorUpdateRadius). nine files */
    /* 0x34 */ Vec3f pos;               /* fourteen files */
    /* 0x40 */ Vec3f prevPos;           /* pos before actorMove's step. 8015C350, 80165340, 80180A80, 8019A990 */
    /* 0x4C */ Vec3f carryPos;          /* platCarry's second argument: pos carried round by the platform, before
                                         * its push. 80179810: platFollowParent copies pos here whole (lw/sw x3,
                                         * 0x8017AE34) */
    /* 0x58 */ Vec3f vel;               /* nine files */
    /* 0x64 */ Vec3f prevVel;           /* vel at the top of actorUpdate. A Vec3f: playerSetState copies it
                                         * whole into vel (lw/sw x3, 0x80167D5C..0x80167D74), and
                                         * main.c assigns the player's whole (it had it as a
                                         * Vec3f global of its own, D_8029F9DC). It was three floats,
                                         * unk64/unk68/unk6C, from 8019A990 and 80165340, which read them
                                         * one at a time */
    /* 0x70 */ f32   damping;           /* vel's factor per frame (from ActBeh.damping). 8015C350, 80165340,
                                         * 8019A990 */
    /* 0x74 */ f32   speed;             /* |vel|. 8015C350, 80165340 */
    /* 0x78 */ Vec3f rot;               /* Euler angles. fifteen files; copied whole at 0x80194EF8 */
    /* 0x84 */ Vec3f targetRot;         /* what actorSteerAngle turns rot toward. 8015C350, 80165340,
                                         * 8019A990, 801B7B40 */
    /* OPEN, not closed: rot and targetRot are INDEXED WITH A VARIABLE by
     * actorSteerAngle (the axis is its second argument: lwc1/swc1 0x78($s1) and
     * 0x84($s1) with $s1 = actor + axis * 4, 0x80160288..0x801602CC) and
     * rot by actorMove's loop over the three axes (0x78($s0) and
     * 0x90($s0) with $s0 stepping by 4, 0x8015F014..0x8015F04C). On a Vec3f
     * that is written `(&p->rot.x)[i]`, which matches and which nobody
     * would write by choice. The original may have had a union, or an array
     * of three with a struct view for the whole copies; the ROM shows a
     * struct copy and a variable index and nothing about how the source
     * spelled a member that allows both. THE SAME FOR pos, the position:
     * copied whole all over the tree, and landload.c indexes a
     * platform's (Plat.act.pos) with a variable at five places in two
     * functions, written `(&plat->act.pos.x)[i]` (that file had it as f32[3]). */
    /* 0x90 */ f32   rotVel[3];         /* added to rot per frame (actorMove). 8015C350 */
    /* 0x9C */ Quat  orient;            /* the orientation, from rot (eulerToQuat) or turned by spin. nine files */
    /* 0xAC */ Quat  spin;              /* an axis and an angle, under flag 0x4000. 8015C350, 8019A990, 801AE510 */
    /* 0xBC */ Vec3f scale;             /* eight files */
    /* 0xC8 */ struct ActSkel  *model;
    /* 0xCC */ struct ActShad  *shadow; /* "Act_Shad" */
    /* 0xD0 */ struct ActBeh   *beh;    /* "ActBeh%d", or an entry of gActBeh */
    /* 0xD4 */ struct ActStats *stats;  /* "Act_Stats" */
    /* 0xD8 */ struct ActCol   *col;    /* "ActCol%d" */
    /* 0xDC */ struct ActAnim  *anim;   /* "Act_Anim" */
    /* 0xE0 */ struct ObjPlane *planes; /* "Obj_Planes" / "Plat_Plane". 80155B90, 8015C350, 80182090 */
}; /* 0xE4 */

/* Actor.kind. An enemy's kind is its type's index (nmeChangeType points
 * Actor.beh at gActBeh[kind]); these three are the ones physics tests. */
enum ActorKind {
    ACTOR_KIND_GLOVER     = 1, /* playerInit sets it on gPlayerActor */
    ACTOR_KIND_BALL       = 2, /* ballInit sets it on gBall */
    ACTOR_KIND_PROJECTILE = 4  /* bulletSetup gives every bullet's actor 4; actorUpdate caps its
                                * speed in 3D, actorCollideActors doubles its impulse, and
                                * actorCollidePoly makes an actor 4 when it knocks a path platform */
};

/* Actor.flags (ActBeh.flags is an actor's default word: ballInit stores
 * gActBeh[0]'s 0x60493D in the ball's). The bits named here are the ones
 * physics reads, each named for what the code does with it
 * (notes/subsystems/physics.md has the readers); the rest stay numbers. */
#define ACTOR_FLAG_GRAVITY          0x00000001 /* actorCollideAndFall applies gravity */
#define ACTOR_FLAG_NO_HEALTH        0x00000002 /* actorCollideActors sets it when health goes negative */
#define ACTOR_FLAG_NO_PLANES        0x00000004 /* actorLink keeps it off gPlaneActorList: its planes are not collided with */
#define ACTOR_FLAG_HIT_ACTORS       0x00000008 /* actorCollideAndFall runs actorCollideActors */
#define ACTOR_FLAG_HIT_WORLD        0x00000010 /* actorCollideAndFall runs actorCollideWorld; actorUpdate's ground test */
#define ACTOR_FLAG_ROLL             0x00000020 /* actorCollideAndFall rolls it from its motion (actorRoll) */
#define ACTOR_FLAG_HALF_GRAVITY     0x00000040 /* gravity halved */
#define ACTOR_FLAG_ONE_HIT          0x00000080 /* ends on contact (timer = 1): actorCollideActors, actorCollidePoly */
#define ACTOR_FLAG_SPIN             0x00004000 /* turned by spin/orient, not by rot (actorMove, actorRoll) */
#define ACTOR_FLAG_CAP_3D           0x00008000 /* speed capped in 3D and no vertical damping (actorUpdate, actorMove) */
#define ACTOR_FLAG_HURTS_PLAYER     0x00020000 /* touching Glover: playerDamage(0, 1) */
#define ACTOR_FLAG_HITS_BALL        0x00040000 /* touching the ball: ballHit */
#define ACTOR_FLAG_KILLS_PLAYER     0x00080000 /* touching Glover: playerDamage(0, -1), health to 0 */
#define ACTOR_FLAG_BURSTS_BALL      0x00100000 /* touching the ball: ballDestroy */
#define ACTOR_FLAG_DIES_ON_DEADLY   0x00400000 /* SURF_DEADLY ends it (actorCollidePoly) */
#define ACTOR_FLAG_NO_SPEED_CAP     0x01000000 /* no speed cap, no 15 cap on vel.y (actorCapSpeed, actorUpdate) */
#define ACTOR_FLAG_NO_BOUNCE_SQUASH 0x02000000 /* actorCollidePoly does not squash it on a bounce */
#define ACTOR_FLAG_TOUCHED_BALL     0x04000000 /* set by actorCollideActors on contact with the ball */
#define ACTOR_FLAG_CAMERA_PASSES    0x20000000 /* the camera's eye is not collided with it (actorCollideWorld) */
#define ACTOR_FLAG_TOUCHED_PLAYER   0x40000000 /* set by actorCollideActors on contact with Glover */
#define ACTOR_FLAG_CRUSHES          0x80000000 /* with KILLS_PLAYER: falling onto Glover is playerDamage(3, -1) */

/* ActBeh.steer[axis]: whether actorMove steers that Euler angle toward
 * Actor.targetRot (actorSteerAngle), and at what rate. */
enum ActSteer {
    STEER_OFF  = 0,
    STEER_HALF = 1, /* actorSteerAngle halves the step */
    STEER_FULL = 2
};

/* A list of actors: a sentinel actor and the number of actors linked to it.
 * There are three, each chained through a different pair of the link members
 * above: 0x8026A148 through next/prev, 0x8026A058 (gPlaneActorList) through
 * planeNext/planePrev and 0x80269F70 through sortNext/sortPrev (kept sorted by
 * eyeDistSq).
 *
 * THAT THE COUNT AND THE SENTINEL ARE ONE 0xE8 OBJECT is the ROM's: every
 * function that touches both forms the sentinel's address by subtracting
 * 0xE4 from the count's, off one register (cse's use_related_value can only
 * relate two addresses that share a symbol base):
 *   actorListsInit  0x8015C760 addiu $v1,$v0,-0xE4   &0x8026A22C -> 0x8026A148
 *                  0x8015C780 addiu $v0,$v0,-0xE4   &0x8026A13C -> 0x8026A058
 *                  0x8015C7A0 addiu $v0,$v0,-0xE4   &0x8026A054 -> 0x80269F70
 *   actorSortInsert  0x8015C7D4 addiu $a1,$v1,-0xE4   &0x8026A054 -> 0x80269F70
 *   drawScene  0x80143204 addiu $v0,$v0,-0xE4   &0x8026A054 -> 0x80269F70
 * (notes/playerStateUpdate/addrscan.py 0x80269F70 0x8026A240 lists them.)
 *
 * What the ROM does NOT show is that the first 0xE4 bytes are a whole Actor.
 * Only the link members and eyeDistSq of a sentinel are ever touched; it is
 * compared with and assigned to actor pointers, which is why it is one here.
 * The two files that own these lists used a single 0xE8 type, `Ent`, for
 * both the actors and the sentinels. An actor is 0xE4 (the array stride in
 * loadCommonModels), so that type was a sentinel's, and Actor is not grown to
 * hold the count. */
struct ActorList {
    /* 0x00 */ Actor sentinel;   /* `head` until notes/reconcile/RENAMES.md: `sentinel` is what the
                                  * tree calls this member of its other lists (21 declarations
                                  * in 13 files against 9 of `head`); the ROM names neither */
    /* 0xE4 */ s32   count;
}; /* 0xE8 */

void eulerToQuat(Quat *q, f32 *angles);
s32 playerHoldsBall(void);
void actorListsInit(void);
void actorSortInsert(Actor *actor);
void actorLink(Actor *actor);
void actorUpdateRadius(Actor *actor);
void actorUnlink(Actor *actor);
void velAddPush(f32 *vel, f32 *push);
void platVelocityAt(Vec3f *out, Plat *plat, Vec3f *at, s32 store);
void actorSteerAngle(Actor *actor, s32 axis);
void actorAccelForward(Actor *actor, f32 accel, f32 maxSpeed);
void actorAccelFacing(Actor *actor, f32 accel, f32 maxSpeed);
void actorCapSpeed(Actor *actor, f32 maxSpeed);
void actorCapGroundSpeed(Actor *actor, f32 maxSpeed);
void actorAccelQuat(Actor *actor, f32 accel, f32 maxSpeed, Quat *orient, s32 cap3D);
void actorPushAlongHeading(Actor *pusher, Actor *actor, f32 accel, f32 maxSpeed);
s32 actorFacesActor(Actor *actor, Actor *other, f32 maxAngle);
s32 actorFacesPoint(Actor *actor, Vec3f *point, f32 maxAngle);
void physicsLateUpdate(void);
void actorFreeBlocks(Actor *actor, s32 blocks);
void actorFree(Actor *actor);
void actorAccelOnSurface(Actor *actor, Vec3f *normal, f32 accel, f32 maxSpeed, f32 angle, s32 cap3D);
void actorRandomSpinAxis(Actor *actor);

/* The ball's ActBeh (src/game/nme.c points other actors at elements of
 * the same array). (ball.c) */
extern ActBeh gActBeh[];
extern u8 gPhysicsOn;
extern f32 gProbeHeight;

#endif /* ACTOR_H */
