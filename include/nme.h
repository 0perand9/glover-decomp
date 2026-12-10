#ifndef NME_H
#define NME_H

/*
 * src/game/nme.c (enemies): nmeCreate/nmeKill/nmeLoadType: the roster and
 * instancing ("UniqAct", "Found duplicate enemy %s")
 */

#include "types.h"
#include "actor.h"
#include "maths.h"
#include "nmeai.h"
#include "sound.h"

/* The enemy types. A type is the index of its model in gNmeModelNames
 * (nmeCreate loads gNmeModelNames[type] and stores the type in actor.kind),
 * so each is named after its model file; 0..6 are the seven "X" entries,
 * which have no model of their own. */
enum NmeTypeId {
    NME_X0, NME_X1, NME_X2, NME_X3, NME_X4, NME_X5, NME_X6,
    NME_BOVVA,       /*  7 */
    NME_CANNON,      /*  8 */
    NME_SAMTEX,      /*  9 */
    NME_MALLET,      /* 10 */
    NME_GENERALW,    /* 11 */
    NME_LIONFISH,    /* 12 */
    NME_CHESTER,     /* 13 */
    NME_KEG,         /* 14 */
    NME_REGGIE,      /* 15 */
    NME_SWISH,       /* 16 */
    NME_THRICE,      /* 17 */
    NME_ROBES,       /* 18 */
    NME_FUMBLE,      /* 19 */
    NME_MIKE,        /* 20 */
    NME_RAPTOR,      /* 21 */
    NME_CRUMPET,     /* 22 */
    NME_TRACEY,      /* 23 */
    NME_YOOFOW,      /* 24 */
    NME_OPEC,        /* 25 */
    NME_CYMON,       /* 26 */
    NME_SUCKER,      /* 27 */
    NME_BUGLE,       /* 28 */
    NME_DENNIS,      /* 29 */
    NME_CHUCK,       /* 30 */
    NME_HUBCHICKEN,  /* 31 "hubchicken1.ndo" */
    NME_FRANKIE,     /* 32 "frankie2.ndo" */
    NME_KLOSET,      /* 33 */
    NME_WILLY,       /* 34 */
    NME_JOFF,        /* 35 */
    NME_CANCER,      /* 36 */
    NME_KIRK,        /* 37 */
    NME_ROBOT,       /* 38 */
    NME_EVILROBOT,   /* 39 */
    NME_SPANK,       /* 40 */
    NME_BABYSPK,     /* 41 "babyspk2.ndo" */
    NME_EVILGLOVE,   /* 42 */
    NME_DIBBER,      /* 43 */
    NME_BRUNDLE,     /* 44 */
    NME_MALCOM,      /* 45 */
    NME_SPOTTY,      /* 46 */
    NME_GORDON,      /* 47 */
    NME_SIDNEY,      /* 48 */
    NME_WEEVIL,      /* 49 */
    NME_CHOPSTIK,    /* 50 */
    NME_BUTTERFLY,   /* 51 */
    NME_SPIDER,      /* 52 */
    NME_BAT,         /* 53 */
    NME_FROG,        /* 54 */
    NME_DRAGFLY,     /* 55 */
    NME_BOXTHING,    /* 56 */
    NME_BUG,         /* 57 */
    NME_NMEFROG,     /* 58: what the frog effect turns an enemy into */
    NME_TYPE_COUNT   /* 59 */
};

/* One enemy: an actor, the enemy's own state and two sound slots, 0x300
 * bytes (0x2C8 + 2 * 0x1C exactly); the records of the array at 0x802996E8,
 * which the ROM forms as `lui 0x802A / addiu -0x6918` and reaches the Vec3f
 * at +0x34 off (0x8016F7FC, 0x801700C0). A record's address is compared with
 * an actor pointer (0x801700EC), and the array is indexed with an actor's
 * unkD4->unk02. Eight files had a view.
 *
 * THE SOUND SLOTS ARE NOT INSIDE `ai`: nmeUpdateAll (nme.c)
 * anchors its addresses on &gNmes[0].unk2C8 itself (lui/addiu
 * 0x802999B0); as members of the struct at +0xE4 the anchor is +0xE4 and
 * seven words differ. nmeai.c had them inside its NmeCfg.
 *
 * CHOICE of name: Nme in seven of the eight files (Rec in the other);
 * the ROM's word for the thing is "enemy" ("Found duplicate enemy %s", and
 * the NME of its stream keywords). The members' names are the ones most
 * files used. */
struct Nme {
    /* 0x000 */ Actor   actor;
    /* 0x0E4 */ NmeAi   ai;
    /* 0x2C8 */ SfxSlot sfx[2];   /* `sfx` in two files */
}; /* 0x300 */

/* One enemy type's constants, gNmeTypes[type] (nme.c has the table). */
struct NmeType {
    /* 0x00 */ s32 aiFlags;  /* what NmeAi.flags starts as */
    /* 0x04 */ f32 scale;
    /* 0x08 */ s32 points;   /* the score for a kill */
};

/* Creation and placement (the level loader, platform.c's reset). */
void nmeClearTypeCounts(void);
void nmeFreeModel(Nme *o, s32 type);
void nmeCreate(s32 type, f32 x, f32 y, f32 z, s32 arg4, f32 heading);
void nmePlace(Nme *o, f32 x, f32 y, f32 z, s32 arg4, f32 heading, s32 type);
/* The instruction handlers nmeExecInstruction (nmeai.c) calls. nmeMoveTo
 * and nmeMoveToXZ make one frame of moving towards `pos` and return whether
 * the enemy has arrived within `dist`. */
void nmeStartAttack(Nme *o);
s32 nmeMoveTo(Nme *o, Vec3f *pos, f32 dist, s32 flags);
s32 nmeMoveToXZ(Nme *o, Vec3f *pos, f32 dist, s32 flags);
void func_80193988(Nme *o);
s32 nmeTurnToward(Nme *o, Vec3f *pos);
void nmeWander(Nme *o);
s32 nmeFacePlayer(Nme *o, s32 flags);
s32 nmeFollowPlayer(Nme *o);
s32 nmeFleePlayer(Nme *o);
void nmeCharge(Nme *o);
void nmeJump(Nme *o);
s32 nmeOrbit(Nme *o);
void func_80194CC8(Nme *o);
void nmeGrab(Nme *o, Vec3f *pos, s32 sphere, s32 flags);
/* The frame, death and the grab's undoing. */
void nmeUpdateAll(void);
void nmeKill(Nme *o);
void nmeReleaseBall(void);
void nmeReleaseGlover(void);
void nmeHit(Nme *o);
void nmeSpinParticles(Vec3f *pos);

/* gNmeTypes[0].scale seen as a Vec3f array (an offset in
 * linker_scripts/hardcoded_syms.txt; puzzle.c, ball.c and cheat.c use it). */
extern Vec3f D_801EFDE8[];
extern u8 *gNmeModelNames[];   /* the model file per type; the type IS the index */
extern s32 gNmeCount;          /* gNmes in use */

/* nme.c's .bss, all of it in its order (the .bss rule, include/README.md):
 * live enemies per type, the frog model, the enemies. */
extern u8 gNmeTypeCounts[NME_TYPE_COUNT];
extern struct ActSkel *gNmeFrogModel;
/* The enemies, at 0x802996E8. The ROM also forms 0x802993E8, one record
 * lower, in three places: gNmes[n - 1] with the -1 folded into the address. */
extern Nme gNmes[];

#endif /* NME_H */
