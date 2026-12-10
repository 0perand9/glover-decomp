#ifndef COLLECT_H
#define COLLECT_H

/*
 * src/game/collect.c (world): collectAdd/collectiblesUpdate ("Collect"),
 * garibs, power-ups
 */

#include "types.h"
#include "actor.h"
#include "maths.h"
#include "screen.h"

/* A garib, the collectible: jalloc(0xB0, 1, "Garib") in
 * landload.c's loader. A node of its group's inner list, its fall
 * speed, a sprite (+0x18; so +0x20 is its picture and +0x24 its world
 * position, which two views named directly), the plane under it and a
 * squared distance from the camera (+0xA8, swc1 at 0x8018B744).
 * Ten views in nine files: Garib (three), Node2 (two), NodeCSub, INode,
 * GrpNode, CNode, SubG. The inner list's functions are collect.c's
 * (garibGpAdd, garibRingInit, garibGpAddGarib). */
struct Garib {
    /* 0x00 */ struct Garib *prev;
    /* 0x04 */ struct Garib *next;
    /* 0x08 */ f32   fallSpeed;          /* fall speed: lwc1/swc1 0x8 throughout garibsUpdate */
    /* 0x0C */ u8    unk0C;
    /* 0x0D */ s8    state;          /* stored from u8, re-read with lb */
    /* 0x0E */ u8    kind;          /* lbu at 0x801BBEC0 */
    /* 0x0F */ u8    unk0F;
    /* 0x10 */ f32   size;
    /* 0x14 */ f32   sizeTarget;
    /* 0x18 */ Spr   spr;          /* passed to sprAnimStart/AC1C */
    /* 0x50 */ f32   height;
    /* 0x54 */ struct ObjPlane *plane;
    /* 0x58 */ u8    pad58[4];
    /* 0x5C */ u8    unk5C;
    /* 0x5D */ u8    unk5D;
    /* 0x5E */ u8    pad5E[0x4A];
    /* 0xA8 */ f32   camDistSq;
    /* 0xAC */ u8    padAC[4];
}; /* 0xB0 */

/* Garib.state. A garib above 1 counts down to 1 (the loader gives a
 * group's garibs its own start value, GaribGp.unkD1). */
enum GaribState {
    GARIB_LANDED = -1, /* come to rest after its group fell; still collected */
    GARIB_HIDDEN = 0,  /* collected, or in a group not yet released: not drawn */
    GARIB_LIVE   = 1   /* drawn and collected on touch; falls while its group is loose */
};

/* Garib.kind (gGaribSprites[kind], gGaribRestHeight[kind]). */
enum GaribKind {
    GARIB_KIND_PLAIN   = 0, /* the combo garib: 10..500 points */
    GARIB_KIND_HEALING = 1, /* 500 points and one health (PSTAT_HEALTH) */
    GARIB_KIND_LIFE    = 2  /* also an extra life; not counted in gGaribTotal */
};

/* A group of garibs: jalloc(0xD8, 1, "GaribGp%d") in the level
 * loader, (0xD8, 1, "GaribGroup") for the one an enemy leaves behind
 * (nme.c's nmeKill). Its garibs, a list whose sentinel is a
 * Garib at +0x08 (so &g->list.sentinel is a usable node) with the count
 * behind it at +0xB8, a centre and a radius. A node of the group list at
 * 0x802993A0 (GaribList). Nine views in eight files: GaribGp (two), Group
 * (three), ONode, NodeC, NodeG, CGroup, GaribGroup; collect.c's list
 * functions had the inner list as a type of its own (Owner, ListD, NodeD:
 * garibGpAddGarib needs &o->list in a register before its test), which is
 * GaribRing; the others spelled it flat (unk08, unk0C, unkB8). */
struct GaribRing {
    /* 0x00 */ Garib sentinel;       /* .prev the last garib, .next the first */
    /* 0xB0 */ s32   count;
};

struct GaribGp {
    /* 0x00 */ struct GaribGp *prev;
    /* 0x04 */ struct GaribGp *next;
    /* 0x08 */ GaribRing list;
    /* 0xBC */ u8    padBC[4];
    /* 0xC0 */ Vec3f centre;          /* centre */
    /* 0xCC */ f32   radius;          /* radius */
    /* 0xD0 */ u8    held;
    /* 0xD1 */ u8    unkD1;
    /* 0xD2 */ s16   id;
    /* 0xD4 */ u8    padD4[4];
}; /* 0xD8 */

/* The garib groups' list at 0x802993A0, the count behind the sentinel. */
struct GaribList {
    /* 0x00 */ GaribGp sentinel;
    /* 0xD8 */ s32      count;
};

/* A pickup's kind (Collect.kind) and the power-up it gives: powerUpStart
 * and powerUpEnd, the timers gPlayerStats[5 + kind]. Each is named after the
 * model the pickup shows (gPowerUpModels[kind], landload.c); 11 and 12 have
 * none and stay numbers. 0..2 are carried and cast (PSTAT_POTION), 3..6
 * change Glover, 7..12 the ball's kind (kind - 6), 13 and 14 put a model on
 * the ball. */
enum PowerUpKind {
    POWERUP_RBLADES  = 0,
    POWERUP_DEATH    = 1,
    POWERUP_FROG     = 2,  /* "frogspell.ndo" */
    POWERUP_STICKY   = 3,
    POWERUP_HERCULES = 4,
    POWERUP_FAST     = 5,
    POWERUP_BLADES   = 6,
    POWERUP_BOWLING  = 7,
    POWERUP_POWER    = 8,
    POWERUP_BEARING  = 9,
    POWERUP_BEACH    = 10,
    POWERUP_BOOMER   = 13,
    POWERUP_VANISH   = 14,
    POWERUP_NONE     = 15  /* PSTAT_POTION with nothing carried */
};

/* A pickup, "Collect" to its allocator (jalloc(0x100, 1, "Collect"),
 * collect.c, which owns the registry at 0x80299290, CollectList): a
 * respawn timer and an actor at +0x14. Four views: collect.c's (the
 * text), puzzle.c's Pickup, landload.c's Shadow (which had the
 * actor flattened: its +0x48 is act.unk34, and its +0xE0, a "PolyInfo *"
 * whose +0x00 and +0x04 it hands to findFloor as the height and the
 * plane **, is act.unkCC, the ActShad that has exactly those), and
 * game.c's bare link. The count is a member: the ROM reaches the
 * sentinel by subtracting from the count's address (-0x100 at 0x8018B33C). */
struct Collect {
    /* 0x000 */ struct Collect *prev;
    /* 0x004 */ struct Collect *next;
    /* 0x008 */ f32 radiusSq;
    /* 0x00C */ u8  kind;          /* index into gPowerUpModels */
    /* 0x00D */ u8  active;
    /* 0x00E */ s16 time;
    /* 0x010 */ s16 timer;          /* collect/respawn timer, collectsUpdate */
    /* 0x012 */ s16 respawn;
    /* 0x014 */ Actor act;          /* actorFree is its destructor */
    /* 0x0F8 */ f32 size;
    /* 0x0FC */ s16 unkFC;
    /* 0x0FE */ s16 tag;          /* puzzle.c */
}; /* 0x100: the jalloc size, collectNew */

struct CollectList {
    /* 0x000 */ Collect sentinel;
    /* 0x100 */ s32 count;
};

void collectListInit(void);
void garibGpListInit(void);
void garibRingInit(GaribRing *l);
void garibGpAddGarib(GaribGp *o, Garib *n);
void garibGpAdd(GaribGp *n);
void garibGpRemove(GaribGp *n);
void garibGpRelease(s16 id, f32 height);
void collectiblesUpdate(void);
void powerUpLoadModel(Actor *a, s32 idx, f32 scale);
void powerUpEnd(s32 kind);
void powerUpEndAll(void);
Collect *collectNew(s16 kind, Vec3f *pos, s16 respawn, s16 time);
void gainLife(void);
void garibCollected(Vec3f *pos, s16 pitch, s16 sound);
void scoreAdd(s32 points);
/* powerUpStart(s32, s32) is not declared here: its six callers in other
 * files declare it (s16, s32) for themselves. */

/* The HUD meters of src/game/screen.c; [3] is the lives readout. (collect.c) */
extern Meter gHudMeters[];

/* What the game's stock sprites animate from: sprAnimStart is given an
 * element (three files; one had declared them as pictures). */
extern WidgetDesc gGaribSprites[];

/* collect.c's .bss, in its order: the collectibles, two words, the
 * garibs. */
extern CollectList gCollectList;
extern s32 D_80299394[];
/* A BARE SCALAR here, not D_80299394[1], even though the two are adjacent
 * words and levelEndSave needs the aggregate for its own neighbour. Spelling
 * this store as an array element costs gameInitFromSlot 14 words (104/118):
 * expand_expr sets MEM_IN_STRUCT_P on an ARRAY_REF, which defeats the
 * true_dependence exemption and lets sched1 pull the store above the two `lh`
 * loads. Different symbols at different addresses, so this is not a
 * contradiction -- the same per-TU divergence the file already records for
 * gInitials. (game.c) */
extern s32 gGaribTotal;
extern GaribList gGaribGpList;

#endif /* COLLECT_H */
