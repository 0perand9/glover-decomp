/*
 * nme.c -- the enemies: the roster gNmes[30] and the per-type constants
 * (gNmeTypes, gNmeModelNames); creation and instancing (nmeCreate, nmePlace,
 * nmeLoadType, nmeUniqueModel); the movement and targeting handlers the
 * instruction interpreter (nmeai.c) calls, nmeMoveTo to nmeGrab; the frame
 * (nmeUpdateAll, nmeUpdate); the three effects (stun, shrink, frog); death
 * (nmeKill, nmeHit).
 *
 * Records: Nme, NmeType (include/nme.h); NmeAi, Instr (include/nmeai.h).
 * Entry points: nmeClearTypeCounts and nmeCreate (the level loader),
 * nmeUpdateAll (levelUpdate), nmePlace (platform.c's reset), nmeKill, nmeHit.
 *
 * Object 5 of main1f's fourteen (notes/MAIN1F_CARVE.md): vram
 * 0x80191120-0x80197360, rcsid run 41, -O2. The matching notes that stood in
 * this file's comments are in notes/matching/nme.md.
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
#include "crc.h"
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
#include "screen.h"
#include "shadow.h"
#include "sound.h"
#include "texbank.h"
#include "text.h"
#include "wind.h"

/* A surface an actor is touching: its normal first (src/game/player.c
 * has more of it). */
typedef struct ObjPlane {
    /* 0x00 */ Vec3f n;
} Plane;

/* This object's .bss, in definition order (COMM_IN_ORDER; include/nme.h
 * declares all three): live enemies per type, the frog model, the thirty
 * enemies. */
u8 gNmeTypeCounts[NME_TYPE_COUNT];
struct ActSkel *gNmeFrogModel;
Nme gNmes[30];

extern f32   sqrtf(f32 x);

extern s32  sprintf(void *buf, void *fmt, ...);
static void nmeUpdateFrogged(Nme *o);
static f32 nmeHitTop(Nme *o);
extern f32  findFloor(Vec3f *pos, struct ObjPlane **arg1, void **arg2, ActCol *col);

static void nmeUpdate(s32 idx);
static void nmeShrinkRibbons(Nme *o);

extern MdlNode *mdlFindNode(MdlNode *arg0, s32 arg1);

/* Defined below; declared here because the inline body it wraps recurses
 * through it. */
static void nmeFreeMdlNode(MdlNode *n);

/* The head of this object's .rodata run (rcsid run 41, ROM 0xAA50..0xB480):
 * the unreferenced "$Revision:" pair every source file in this ROM emits,
 * written as the two `#ident` lines it came from. cc1 puts them at the head
 * of .rdata, unlabelled and unaligned (src/game/input.c has the
 * measurement, notes/STITCH_FREE.md the recipe). They have to stay ahead of
 * everything in this file that emits rodata. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* This object's .data, defined in the ROM's order: the definitions from here
 * to sNmeSpinPeriod are the layout. gNmeGaribGroup is the group killed
 * enemies' garibs go in (nmeKill); landload.c clears it. */
GaribGp *gNmeGaribGroup = NULL;
/* The colour, two more bytes and two floats nmeShrinkRibbons gives every bolt,
 * and the spread it randomises the colour by.  Eight separate variables
 * because that is all the ROM shows: each is read on its own, absolutely,
 * once per block, and nothing else in .text references any of them.  They look like
 * one record; no instruction relates two of them. */
static u8  sNmeRibbonR = 0xC8;
static u8  sNmeRibbonG = 0xC8;
static u8  sNmeRibbonB = 0xC8;
static u8  sNmeRibbonArg6 = 8;
static u8  sNmeRibbonArg7 = 1;
static u8  sNmeRibbonSpread = 60;
static f32 sNmeRibbonArg9 = 4.0f;
static f32 sNmeRibbonArg10 = 0.7f;
/* The enemy types' constants, one per model name: the initial ai flags, the
 * scale and the points for a kill. Other files reach scale members through
 * offsets in linker_scripts/hardcoded_syms.txt. */
NmeType gNmeTypes[NME_TYPE_COUNT] = {
    { 0, 0.0f, 0 }, /*  0 X */
    { 0, 0.05f, 0 }, /*  1 X */
    { 0, 0.05f, 0 }, /*  2 X */
    { 0, 0.0f, 0 }, /*  3 X */
    { 0, 0.0f, 0 }, /*  4 X */
    { 0, 0.0f, 0 }, /*  5 X */
    { 0, 0.05f, 0 }, /*  6 X */
    { 0, 0.05f, 1000 }, /*  7 bovva.ndo */
    { NME_FLAG_NO_BLOCK_CHECK, 0.05f, 500 }, /*  8 cannon.ndo */
    { NME_FLAG_NO_BLOCK_CHECK, 0.065f, 0 }, /*  9 samtex.ndo */
    { NME_FLAG_KILLABLE | NME_FLAG_NO_BLOCK_CHECK | NME_FLAG_HAS_GARIB | NME_FLAG_BALL_HITS, 0.05f, 200 }, /* 10 mallet.ndo */
    { NME_FLAG_BALL_HITS, 0.05f, 500 }, /* 11 generalw.ndo */
    { NME_FLAG_KILLABLE | NME_FLAG_NO_BLOCK_CHECK, 0.05f, 500 }, /* 12 lionfish.ndo */
    { NME_FLAG_NO_BLOCK_CHECK | NME_FLAG_BALL_HITS, 0.05f, 500 }, /* 13 chester.ndo */
    { NME_FLAG_NO_BLOCK_CHECK, 0.05f, 0 }, /* 14 keg.ndo */
    { NME_FLAG_KILLABLE | NME_FLAG_NO_BLOCK_CHECK | NME_FLAG_HAS_GARIB, 0.07f, 100 }, /* 15 reggie.ndo */
    { 0, 0.1f, 1000 }, /* 16 swish.ndo */
    { NME_FLAG_NO_BLOCK_CHECK, 0.05f, 500 }, /* 17 thrice.ndo */
    { NME_FLAG_NO_BLOCK_CHECK, 0.05f, 2000 }, /* 18 robes.ndo */
    { NME_FLAG_BALL_HITS, 0.05f, 500 }, /* 19 fumble.ndo */
    { 0, 0.05f, 1000 }, /* 20 mike.ndo */
    { 0, 0.075f, 500 }, /* 21 raptor.ndo */
    { NME_FLAG_NO_BLOCK_CHECK, 0.1f, 500 }, /* 22 crumpet.ndo */
    { 0, 0.05f, 1000 }, /* 23 tracey.ndo */
    { NME_FLAG_NO_BLOCK_CHECK, 0.05f, 1000 }, /* 24 yoofow.ndo */
    { NME_FLAG_NO_BLOCK_CHECK, 0.075f, 500 }, /* 25 opec.ndo */
    { NME_FLAG_BALL_HITS, 0.065f, 500 }, /* 26 cymon.ndo */
    { 0, 0.05f, 500 }, /* 27 sucker.ndo */
    { 0, 0.05f, 500 }, /* 28 bugle.ndo */
    { NME_FLAG_NO_BLOCK_CHECK, 0.05f, 200 }, /* 29 dennis.ndo */
    { 0, 0.05f, 500 }, /* 30 chuck.ndo */
    { NME_FLAG_NO_BLOCK_CHECK | NME_FLAG_NO_HIT, 0.15f, 500 }, /* 31 hubchicken1.ndo */
    { NME_FLAG_NO_BLOCK_CHECK | NME_FLAG_NO_HIT, 0.065f, 5000 }, /* 32 frankie2.ndo */
    { NME_FLAG_NO_BLOCK_CHECK | NME_FLAG_NO_HIT, 0.06f, 5000 }, /* 33 kloset.ndo */
    { NME_FLAG_NO_BLOCK_CHECK | NME_FLAG_NO_HIT, 0.375f, 0 }, /* 34 willy.ndo */
    { NME_FLAG_NO_BLOCK_CHECK | NME_FLAG_NO_HIT, 0.075f, 3000 }, /* 35 joff.ndo */
    { NME_FLAG_NO_HIT, 0.075f, 1000 }, /* 36 cancer.ndo */
    { NME_FLAG_NO_BLOCK_CHECK | NME_FLAG_NO_HIT, 0.075f, 1000 }, /* 37 kirk.ndo */
    { NME_FLAG_NO_BLOCK_CHECK | NME_FLAG_NO_HIT, 0.5f, 5000 }, /* 38 robot.ndo */
    { NME_FLAG_NO_BLOCK_CHECK | NME_FLAG_NO_HIT, 0.5f, 5000 }, /* 39 evilrobot.ndo */
    { NME_FLAG_NO_BLOCK_CHECK | NME_FLAG_NO_HIT, 0.08f, 5000 }, /* 40 spank.ndo */
    { NME_FLAG_BALL_HITS, 0.05f, 1000 }, /* 41 babyspk2.ndo */
    { 0, 0.07f, 0 }, /* 42 evilglove.ndo */
    { NME_FLAG_KILLABLE | NME_FLAG_NO_BLOCK_CHECK | NME_FLAG_HAS_GARIB, 0.125f, 100 }, /* 43 dibber.ndo */
    { NME_FLAG_NO_BLOCK_CHECK, 0.1f, 0 }, /* 44 brundle.ndo */
    { NME_FLAG_NO_BLOCK_CHECK, 0.065f, 0 }, /* 45 malcom.ndo */
    { NME_FLAG_NO_BLOCK_CHECK, 0.09f, 0 }, /* 46 spotty.ndo */
    { NME_FLAG_NO_BLOCK_CHECK, 0.08f, 0 }, /* 47 gordon.ndo */
    { 0, 0.05f, 0 }, /* 48 sidney.ndo */
    { 0, 0.05f, 0 }, /* 49 weevil.ndo */
    { NME_FLAG_NO_BLOCK_CHECK, 0.08f, 0 }, /* 50 chopstik.ndo */
    { NME_FLAG_NO_BLOCK_CHECK, 0.1f, 0 }, /* 51 butterfly.ndo */
    { NME_FLAG_NO_BLOCK_CHECK, 0.05f, 0 }, /* 52 spider.ndo */
    { NME_FLAG_NO_BLOCK_CHECK, 0.05f, 0 }, /* 53 bat.ndo */
    { 0, 0.1f, 0 }, /* 54 frog.ndo */
    { NME_FLAG_NO_BLOCK_CHECK, 0.05f, 0 }, /* 55 dragfly.ndo */
    { 0, 0.075f, 0 }, /* 56 boxthing.ndo */
    { 0, 0.065f, 0 }, /* 57 bug.ndo */
    { NME_FLAG_NO_BLOCK_CHECK, 0.15f, 500 }, /* 58 nmefrog.ndo */
};

/* The model file of each type: the type is the index. cc1 writes the strings
 * of this initialiser behind the rcsid pair in reverse order, where the ROM
 * has them. levplat.c and game.c reach [28] and [31] through offsets in
 * hardcoded_syms.txt. */
u8 *gNmeModelNames[NME_TYPE_COUNT] = {
    "X", "X", "X", "X",
    "X", "X", "X", "bovva.ndo",
    "cannon.ndo", "samtex.ndo", "mallet.ndo", "generalw.ndo",
    "lionfish.ndo", "chester.ndo", "keg.ndo", "reggie.ndo",
    "swish.ndo", "thrice.ndo", "robes.ndo", "fumble.ndo",
    "mike.ndo", "raptor.ndo", "crumpet.ndo", "tracey.ndo",
    "yoofow.ndo", "opec.ndo", "cymon.ndo", "sucker.ndo",
    "bugle.ndo", "dennis.ndo", "chuck.ndo", "hubchicken1.ndo",
    "frankie2.ndo", "kloset.ndo", "willy.ndo", "joff.ndo",
    "cancer.ndo", "kirk.ndo", "robot.ndo", "evilrobot.ndo",
    "spank.ndo", "babyspk2.ndo", "evilglove.ndo", "dibber.ndo",
    "brundle.ndo", "malcom.ndo", "spotty.ndo", "gordon.ndo",
    "sidney.ndo", "weevil.ndo", "chopstik.ndo", "butterfly.ndo",
    "spider.ndo", "bat.ndo", "frog.ndo", "dragfly.ndo",
    "boxthing.ndo", "bug.ndo", "nmefrog.ndo"
};
/* UNREFERENCED: no instruction reads it, but its value is the address of
 * the enemy array, &gNmes[0] (it was a raw word in the old blob). */
static Nme *sNmeArrayPtr = gNmes;
/* The next free slot of gNmes (nmeCreate's post-increment); eleven
 * files read it. include/nme.h declares it. */
s32 gNmeCount = 0;
/* UNKNOWN. Four bytes nothing in the ROM references, 0A 00 00 00. Defined
 * as bytes because sNmeSpinPeriod's address depends on them; the type is not
 * known. */
static u8 D_801F019C[4] = { 0x0A, 0x00, 0x00, 0x00 };
/* The period nmeSpinParticles hands sineWave (its bob). */
static f32 sNmeSpinPeriod = 2.0f;

/* Deep-copies a model node tree: the node as "UniqAct", each sprite as
 * "UniqSpr". Non-static __inline: nmeUniqueModel has it open-coded. The
 * parameter is reassigned to the copy because the open-coded copy needs it
 * (notes/matching/nme.md). */
__inline MdlNode *nmeCopyMdlNode(MdlNode *node) {
    MdlNode *src = node;
    MdlSpr **pp;
    MdlSpr *q;
    s32 i;

    node = jalloc(sizeof(MdlNode), 1, "UniqAct");
    *node = *src;
    if (src->nSub != 0) {
        for (i = 0; i < src->nSub; i++) {
            pp = &node->sub;
            pp += i;
            q = jalloc(sizeof(MdlSpr), 1, "UniqSpr");
            *q = **pp;
            *pp = q;
        }
    }
    if (node->child != NULL) {
        node->child = nmeCopyMdlNode(node->child);
    }
    if (node->next != NULL) {
        node->next = nmeCopyMdlNode(node->next);
    }
    return node;
}

/* The do/while with the decrement in the subscript is the ROM's loop
 * (notes/matching/nme.md). */
void nmeClearTypeCounts(void) {
    s32 i = NME_TYPE_COUNT - 1;

    do {
        gNmeTypeCounts[i--] = 0;
    } while (i >= 0);
}

/* Called when an enemy of a type already on the level is spawned
 * (gNmeTypeCounts[idx] counts instances per type): the new enemy gets a private
 * copy of the model record and of its node tree. It takes the Actor: draw.c
 * and player.c hand it ones that are not enemies. */
void nmeUniqueModel(Actor *actor, s32 type) {
    ActSkel *old;

    if (gNmeTypeCounts[type] != 0) {
        old = actor->model;
        actor->model = jalloc(sizeof(ActSkel), 1, "UniqObjC");
        *actor->model = *old;
        actor->model->root = nmeCopyMdlNode(actor->model->root);
        debugPrint(sprintf(gDebugBuf, "Found duplicate enemy %s\n", gNmeModelNames[type]));
    }
    gNmeTypeCounts[type]++;
}

/* Frees a node tree, nmeCopyMdlNode's inverse. It is an inline body under the
 * recursive nmeFreeMdlNode because nmeFreeModel open-codes it; `p` is the
 * address-taken copy jfree needs and `pp` is assigned twice per iteration,
 * both for the ROM's registers (notes/matching/nme.md). */
static __inline void releaseMeshNode(MdlNode *n) {
    MdlNode *p = n;
    MdlSpr **pp;
    s32 i;

    if (n->nSub != 0) {
        for (i = 0; i < n->nSub; i++) {
            pp = &n->sub;
            pp += i;
            jfree(&(*pp)->spr);
            jfree(pp);
        }
    }
    if (n->child != NULL) {
        nmeFreeMdlNode(n->child);
    }
    if (n->next != NULL) {
        nmeFreeMdlNode(n->next);
    }
    jfree(&p);
}

static void nmeFreeMdlNode(MdlNode *n) {
    releaseMeshNode(n);
}

/* Frees an enemy's own model and counts it off its type. Non-static __inline:
 * nmeUpdateFrogged open-codes it twice. */
__inline void nmeFreeModel(Actor *a, s32 type) {
    if (a->model != NULL) {
        if (a->model->root != NULL) {
            releaseMeshNode(a->model->root);
            jfree(&a->model);
            gNmeTypeCounts[type]--;
        }
    }
}

/* Makes the next free record of gNmes an enemy of `type` at (x, y, z): the
 * actor from the type's model, its index, empty programs, then nmePlace. The
 * s32 parameters and the one-statement `enemyIndex = gNmeCount++` are the
 * ROM's (notes/matching/nme.md). */
void nmeCreate(s32 type, f32 x, f32 y, f32 z, s32 id, f32 heading) {
    Nme *o = &gNmes[gNmeCount];

    memZero(o, 0xE4);
    memZero(o, sizeof(Nme));
    actorLoadModel(&o->actor, gNmeModelNames[type], x, y, z, 0x1E);
    o->actor.liveState = 0;
    eulerToQuat(&o->actor.orient, &o->actor.rot.x);
    o->actor.kind = type;
    o->actor.stats->enemyIndex = gNmeCount++;
    nmeUniqueModel(&o->actor, type);
    o->ai.numNormal = 0;
    o->ai.numConditional = 0;
    o->ai.numAttack = 0;
    nmePlace(o, x, y, z, id, heading, type);
}

/* Puts an enemy (back) at a position as `type`: the type's scale and
 * behaviour record, its home and first target, the heading (-1.0f for none),
 * and the program restarted. `p` is a second pointer to the record, which the
 * ROM's registers require (notes/matching/nme.md). */
void nmePlace(Nme *o, f32 x, f32 y, f32 z, s32 id, f32 heading, s32 type) {
    Nme *p = o;
    void *plat;
    s32 i;

    if (o->actor.kind == NME_SAMTEX) {
        if (o->sfx[0].handle != 0) {
            sfxSlotStop(&o->sfx[0]);
        }
        if (o->sfx[1].handle != 0) {
            sfxSlotStop(&o->sfx[1]);
        }
    }
    o->ai.flags &= ~NME_FLAG_CAPTURED;
    if (o->ai.flags & NME_FLAG_FROG) {
        o->ai.effectTime[NME_EFFECT_FROG] = 1;
        o->actor.scale.x = o->actor.scale.y = o->actor.scale.z = 0.0f;
        nmeUpdateFrogged(o);
    }
    for (i = 2; i >= 0; i--) {
        o->ai.effectTime[i] = 0;
    }
    p->actor.scale.x = p->actor.scale.y = p->actor.scale.z = gNmeTypes[type].scale;
    p->actor.beh = &gActBeh[type];
    p->actor.pos.x = o->ai.home.x = x;
    p->actor.pos.y = o->ai.home.y = y;
    p->actor.pos.z = o->ai.home.z = z;
    o->ai.target = p->actor.pos;
    o->ai.id = id;
    o->ai.heading = heading;
    if (heading == -1.0f && o->actor.liveState == 0) {
        p->actor.rot.y = p->actor.targetRot.y = 0.0f;
    } else {
        p->actor.liveState = 1;
        nmeLoadType(o, type);
        p->actor.rot.y = p->actor.targetRot.y = heading;
    }
    o->ai.step = 0;
    o->ai.attackTime = 0;
    o->ai.program = o->ai.normal;
    o->ai.inConditional = 0;
    if (gModeFrames != 0) {
        nmeSetStep(o, 0, 1);
    }
    if (gActBeh[o->actor.kind].flags & 0x200000) {
        o->actor.flags |= 0x200000;
        o->actor.shadow->groundDist = findFloor(&o->actor.pos, &o->actor.shadow->ground, &plat, o->actor.col);
    }
}

/* Zeroes a vector through its address; nmeCheckBlocked's code needs the
 * address form (notes/matching/nme.md). */
#define VEC_ZERO(v) ((v)->x = (v)->y = (v)->z = 0.0f)

/* Sets an enemy up as `type`: the defaults, then the type's hit spheres and
 * the model nodes they follow, its sounds, bobbing and turning; a type with
 * no case prints "This enemy has no load code". The cases are in the ROM's
 * order, and `o`/`p` (two pointers to one record) and the shared `n` are the
 * ROM's registers (notes/matching/nme.md). */
void nmeLoadType(Nme *o, s32 type) {
    Nme *p = o;
    s32 i;
    MdlNode *n;
    u8 name[16];

    p->ai.shotMode = 1;
    p->ai.shotIndex = 0;
    p->ai.unk1A8 = -0.8f;
    p->actor.damping = (p->actor.beh->damping < 0.0f) ? 0.0f : p->actor.beh->damping;
    p->actor.flags = p->actor.beh->flags & ~0x100;
    p->actor.col->spheres[0].radius = p->actor.col->spheres[0].targetRadius = p->actor.beh->sphereRadius;
    p->actor.shadow->size = p->actor.col->spheres[0].radius * 0.8;
    p->actor.shadow->groundDist = -1.0f;
    if (p->ai.heading != -1.0f) {
        actorLink(&p->actor);
    }
    if (!(p->actor.flags & ACTOR_FLAG_GRAVITY)) {
        p->actor.stats->unk08 = 1;
    } else {
        p->actor.stats->unk08 = 0;
    }
    o->ai.unk1C8 = 1.0f;
    o->ai.unk1C4 = p->actor.col->spheres[0].targetRadius + 5.0f;
    o->ai.unk18C = 0.0f;
    o->ai.unk188 = 0;
    if (o->ai.flags & NME_FLAG_GARIB_DROPPED) {
        o->ai.flags = gNmeTypes[type].aiFlags | NME_FLAG_GARIB_DROPPED;
    } else {
        o->ai.flags = gNmeTypes[type].aiFlags;
    }
    if (o->sfx[0].handle != 0) {
        sfxSlotStop(&o->sfx[0]);
    }
    if (o->sfx[1].handle != 0) {
        sfxSlotStop(&o->sfx[1]);
    }
    o->actor.shadow->sphere = 0;
    VEC_ZERO(&o->actor.vel);

    switch (type) {
        case NME_FUMBLE:
            o->ai.unk1C4 = p->actor.col->spheres[0].targetRadius + 11.0f;
            p->actor.shadow->size = 10.0f;
            p->actor.col->spheres[0].pos.y = -6.0f;
            p->actor.col->spheres[0].flags &= ~HIT_CENTRED;
            p->actor.col->spheres[1].flags |= HIT_IGNORE_WORLD | HIT_SOFT | HIT_ABSOLUTE;
            p->actor.col->spheres[1].flags &= ~HIT_CENTRED;
            p->actor.col->spheres[1].pos = p->actor.pos;
            n = mdlFindNode(p->actor.model->root, crcString("ballheart"));
            n->hit = &p->actor.col->spheres[1];
            break;
        case NME_CHUCK:
            p->actor.col->spheres[0].flags &= ~HIT_CENTRED;
            p->actor.col->spheres[0].pos.y = -10.0f;
            o->ai.unk1C4 += 10.0f;
            n = mdlFindNode(p->actor.model->root, crcString("egg1"));
            sprAnimStart(n->sub->spr, &gBulletSprites[4], 0);
            n = mdlFindNode(p->actor.model->root, crcString("egg2"));
            sprAnimStart(n->sub->spr, &gBulletSprites[4], 0);
            n = mdlFindNode(p->actor.model->root, crcString("egg3"));
            sprAnimStart(n->sub->spr, &gBulletSprites[4], 0);
            n = mdlFindNode(p->actor.model->root, crcString("egg4"));
            sprAnimStart(n->sub->spr, &gBulletSprites[4], 0);
            break;
        case NME_RAPTOR:
            p->actor.shadow->size = 10.0f;
            break;
        case NME_CRUMPET:
            if (p->actor.liveState == 1) {
                sfxSlotStart(&o->sfx[0], 0x23, 0x64, &o->actor.pos, 0x80);
            }
            o->ai.bobPeriod = 5;
            o->ai.bobAmp = 0.2f;
            break;
        case NME_BOVVA:
            if (p->actor.liveState == 1) {
                sfxSlotStart(&o->sfx[0], 0x65, 0x50, &o->actor.pos, 0x28);
            }
            o->ai.bobPeriod = 20;
            o->ai.bobAmp = 0.05f;
            o->ai.unk1A8 = -0.5f;
            break;
        case NME_SWISH:
            p->actor.col->sphereCount = 2;
            n = mdlFindNode(p->actor.model->root, crcString("swishblade"));
            n->hit = &p->actor.col->spheres[1];
            p->actor.col->spheres[1].flags = HIT_IGNORE_WORLD | HIT_ABSOLUTE;
            p->actor.col->spheres[1].targetRadius = p->actor.col->spheres[1].radius = 5.0f;
            p->actor.col->spheres[0].flags = HIT_SOFT | HIT_CENTRED;
            n = mdlFindNode(p->actor.model->root, crcString("swishboty"));
            n->hit = &p->actor.col->spheres[2];
            break;
        case NME_SAMTEX:
            animPlay(&o->actor, 5, 0, 0, 0.0f);
            p->actor.col->spheres[0].pos.y = -5.0f;
            p->actor.col->spheres[0].flags &= ~HIT_CENTRED;
            o->ai.unk1C4 = p->actor.col->spheres[0].targetRadius + 10.0f;
            p->actor.col->spheres[1].pos.x = 0.0f;
            p->actor.col->spheres[1].pos.y = 10.0f;
            p->actor.col->spheres[1].pos.z = 0.0f;
            p->actor.col->spheres[1].targetRadius = p->actor.col->spheres[1].radius = 10.0f;
            p->actor.col->spheres[1].flags &= ~HIT_CENTRED;
            p->actor.col->sphereCount = 2;
            break;
        case NME_SUCKER:
            p->actor.col->spheres[1].radius = p->actor.col->spheres[1].targetRadius = 1.0f;
            p->actor.col->spheres[1].flags |= HIT_IGNORE_PLAYER | HIT_IGNORE_BALL | HIT_IGNORE_WORLD | HIT_ABSOLUTE;
            p->actor.col->spheres[1].flags &= ~HIT_CENTRED;
            p->actor.col->spheres[1].pos = p->actor.pos;
            p->actor.col->sphereCount = 2;
            n = mdlFindNode(p->actor.model->root, crcString("SukFan"));
            n->hit = &p->actor.col->spheres[1];
            n = mdlFindNode(p->actor.model->root, crcString("SukWhist"));
            n->hit = &p->actor.col->spheres[2];
            o->ai.unk1C4 = p->actor.col->spheres[0].targetRadius + 20.0f;
            break;
        case NME_CYMON:
            o->ai.unk1A8 = -1.5f;
            p->actor.col->spheres[0].pos.y = -10.0f;
            p->actor.col->spheres[0].flags &= ~HIT_CENTRED;
            o->ai.unk1C4 = p->actor.col->spheres[0].targetRadius + 15.0f;
            p->actor.col->spheres[1].pos.x = 0.0f;
            p->actor.col->spheres[1].pos.y = 25.0f;
            p->actor.col->spheres[1].pos.z = 0.0f;
            p->actor.col->spheres[1].targetRadius = p->actor.col->spheres[1].radius = 10.0f;
            p->actor.col->spheres[1].flags &= ~HIT_CENTRED;
            p->actor.col->spheres[2].targetRadius = p->actor.col->spheres[1].radius = 1.0f;
            p->actor.col->spheres[2].flags &= ~HIT_CENTRED;
            p->actor.col->spheres[2].flags |= HIT_IGNORE_PLAYER | HIT_IGNORE_BALL | HIT_IGNORE_WORLD | HIT_ABSOLUTE;
            n = mdlFindNode(p->actor.model->root, crcString("CyHandR"));
            n->hit = &p->actor.col->spheres[2];
            p->actor.col->sphereCount = 3;
            p->actor.shadow->size = 10.0f;
            break;
        case NME_OPEC:
            if (p->actor.liveState == 1) {
                sfxSlotStart(&o->sfx[0], 0x55, 0x64, &o->actor.pos, 0x80);
            }
            o->ai.bobPeriod = 10;
            o->ai.bobAmp = 0.05f;
            break;
        case NME_YOOFOW:
            if (p->actor.liveState == 1) {
                sfxSlotStart(&o->sfx[0], 0x53, 0x46, &o->actor.pos, 0x80);
            }
            p->actor.targetRot.y = 0.0f;
            o->ai.bobPeriod = 10;
            o->ai.bobAmp = 0.1f;
            o->actor.shadow->size = 15.0f;
            break;
        case NME_X5:
            o->ai.shotMode = 2;
            break;
        case NME_LIONFISH:
            animPlay(&p->actor, 5, 1, 0, 0.0f);
            break;
        case NME_GENERALW:
            p->actor.col->spheres[0].flags |= HIT_SOFT;
            p->actor.col->sphereCount = 2;
            p->actor.col->spheres[1].targetRadius = 25.0f;
            p->actor.col->spheres[1].radius = 25.0f;
            p->actor.col->spheres[1].flags |= HIT_IGNORE_WORLD | HIT_SOFT | HIT_ABSOLUTE;
            p->actor.col->spheres[1].flags &= ~HIT_CENTRED;
            n = mdlFindNode(p->actor.model->root, crcString("SkHead"));
            n->hit = &p->actor.col->spheres[1];
            animPlay(&p->actor, 0, 1, 0, 0.0f);
            break;
        case NME_MALLET:
            animPlay(&p->actor, 5, 1, 0, 0.0f);
            o->ai.unk1C4 = p->actor.col->spheres[0].targetRadius + 0.1;
            break;
        case NME_BUGLE:
            actorRandomSpinAxis(&p->actor);
            p->actor.spin.w = 0.5f;
            o->ai.bobPeriod = 10;
            o->ai.bobAmp = 0.05f;
            break;
        case NME_REGGIE:
            p->actor.col->sphereCount = 2;
            p->actor.col->spheres[0].radius = p->actor.col->spheres[0].targetRadius = 5.0f;
            p->actor.col->spheres[0].flags = HIT_IGNORE_PLAYER | HIT_IGNORE_BALL | HIT_CENTRED;
            p->actor.col->spheres[1].radius = p->actor.col->spheres[1].targetRadius = 12.0f;
            p->actor.col->spheres[1].flags = HIT_IGNORE_WORLD | HIT_CENTRED;
            p->actor.shadow->size = 10.0f;
            break;
        case NME_THRICE:
            p->actor.col->sphereCount = 2;
            p->actor.col->spheres[0].flags = HIT_SOFT | HIT_CENTRED;
            p->actor.col->spheres[0].radius = p->actor.col->spheres[0].targetRadius = 8.0f;
            p->actor.col->spheres[1].radius = p->actor.col->spheres[1].targetRadius = 10.0f;
            p->actor.col->spheres[1].flags |= HIT_IGNORE_WORLD | HIT_ABSOLUTE;
            p->actor.col->spheres[1].flags &= ~HIT_CENTRED;
            p->actor.col->spheres[1].pos = p->actor.pos;
            n = mdlFindNode(p->actor.model->root, crcString("spikeybit"));
            n->hit = &p->actor.col->spheres[1];
            break;
        case NME_MIKE:
            p->actor.col->sphereCount = 3;
            p->actor.col->spheres[0].flags = HIT_IGNORE_PLAYER | HIT_IGNORE_BALL | HIT_SOFT | HIT_CENTRED;
            p->actor.col->spheres[0].radius = p->actor.col->spheres[0].targetRadius = 8.0f;
            p->actor.col->spheres[1].radius = p->actor.col->spheres[1].targetRadius = 10.0f;
            p->actor.col->spheres[1].flags |= HIT_IGNORE_WORLD | HIT_ABSOLUTE;
            p->actor.col->spheres[1].flags &= ~HIT_CENTRED;
            p->actor.col->spheres[1].pos = p->actor.pos;
            n = mdlFindNode(p->actor.model->root, crcString("bootleft"));
            n->hit = &p->actor.col->spheres[1];
            p->actor.col->spheres[2].radius = p->actor.col->spheres[2].targetRadius = 10.0f;
            p->actor.col->spheres[2].flags |= HIT_IGNORE_WORLD | HIT_ABSOLUTE;
            p->actor.col->spheres[2].flags &= ~HIT_CENTRED;
            p->actor.col->spheres[2].pos = p->actor.pos;
            n = mdlFindNode(p->actor.model->root, crcString("bootright"));
            n->hit = &p->actor.col->spheres[2];
            p->actor.shadow->size = 20.0f;
            break;
        case NME_BRUNDLE:
            o->ai.bobPeriod = 10;
            o->ai.bobAmp = 1.0f / 15.0f;
            if (p->actor.liveState == 1) {
                sfxSlotStart(&o->sfx[0], 0x65, 0x28, &o->actor.pos, 0xA0);
            }
            break;
        case NME_SIDNEY:
        case NME_WEEVIL:
            o->ai.unk1C8 = -2.0f;
            o->ai.unk1C4 = p->actor.col->spheres[0].targetRadius + 15.0f;
            break;
        case NME_DRAGFLY:
            if (p->actor.liveState == 1) {
                sfxSlotStart(&o->sfx[0], 0x65, 0x1E, &o->actor.pos, 0xE6);
            }
            break;
        case NME_BUTTERFLY:
            o->ai.bobPeriod = 6;
            o->ai.bobAmp = 0.5f;
            break;
        case NME_BAT:
            o->ai.bobPeriod = 6;
            o->ai.bobAmp = 0.5f;
            break;
        case NME_FROG:
            p->actor.shadow->size = 5.0f;
            break;
        case NME_NMEFROG:
            p->actor.shadow->size = 8.0f;
            p->actor.col->sphereCount = 1;
            VEC_ZERO(&p->actor.col->spheres[0].pos);
            p->actor.col->spheres[0].flags = HIT_CENTRED;
            break;
        case NME_ROBES:
            o->ai.bobPeriod = 10;
            o->ai.bobAmp = 0.05f;
            break;
        case NME_FRANKIE:
            p->actor.col->sphereCount = 4;
            p->actor.col->spheres[0].flags = HIT_IGNORE_BALL | HIT_SOFT;
            p->actor.col->spheres[0].pos.y = -30.0f;
            n = mdlFindNode(p->actor.model->root, crcString("GrmHead"));
            n->hit = &p->actor.col->spheres[1];
            p->actor.col->spheres[1].radius = p->actor.col->spheres[1].targetRadius = 18.0f;
            p->actor.col->spheres[1].flags = HIT_SOFT | HIT_ABSOLUTE;
            n = mdlFindNode(p->actor.model->root, crcString("Ei_LegL2"));
            n->hit = &p->actor.col->spheres[2];
            p->actor.col->spheres[2].radius = p->actor.col->spheres[2].targetRadius = 20.0f;
            p->actor.col->spheres[2].flags = HIT_IGNORE_WORLD | HIT_ABSOLUTE;
            n = mdlFindNode(p->actor.model->root, crcString("Ei_LegR2"));
            n->hit = &p->actor.col->spheres[3];
            p->actor.col->spheres[3].radius = p->actor.col->spheres[3].targetRadius = 20.0f;
            p->actor.col->spheres[3].flags = HIT_IGNORE_WORLD | HIT_ABSOLUTE;
            break;
        case NME_HUBCHICKEN:
            sprintf(name, "HubChick%d", nmeHubChickIndex() + 1);
            n = mdlFindNode(p->actor.model->root, crcString(name));
            n->hit = &p->actor.col->spheres[0];
            p->actor.col->spheres[0].flags = HIT_ABSOLUTE;
            o->actor.shadow->sphere = 1;
            o->actor.shadow->size = 20.0f;
            break;
        case NME_KLOSET:
            p->actor.stats->health = 3;
            p->actor.col->sphereCount = 4;
            p->actor.col->spheres[0].flags = HIT_IGNORE_BALL | HIT_SOFT | HIT_CENTRED;
            p->actor.col->spheres[0].radius = p->actor.col->spheres[0].targetRadius = 40.0f;
            n = mdlFindNode(p->actor.model->root, crcString("KlosFingL"));
            n->hit = &p->actor.col->spheres[1];
            p->actor.col->spheres[1].radius = p->actor.col->spheres[1].targetRadius = 1.0f;
            p->actor.col->spheres[1].flags = HIT_SOFT | HIT_ABSOLUTE;
            n = mdlFindNode(p->actor.model->root, crcString("KloToeL"));
            n->hit = &p->actor.col->spheres[2];
            p->actor.col->spheres[2].radius = p->actor.col->spheres[2].targetRadius = 15.0f;
            p->actor.col->spheres[2].flags = HIT_IGNORE_WORLD | HIT_ABSOLUTE;
            n = mdlFindNode(p->actor.model->root, crcString("KloToeR"));
            n->hit = &p->actor.col->spheres[3];
            p->actor.col->spheres[3].radius = p->actor.col->spheres[3].targetRadius = 15.0f;
            p->actor.col->spheres[3].flags = HIT_IGNORE_WORLD | HIT_ABSOLUTE;
            break;
        case NME_WILLY:
            n = mdlFindNode(p->actor.model->root, crcString("RapFootR"));
            n->hit = &p->actor.col->spheres[1];
            p->actor.col->spheres[1].flags = HIT_IGNORE_WORLD | HIT_SOFT | HIT_ABSOLUTE;
            p->actor.col->spheres[1].targetRadius = 25.0f;
            n = mdlFindNode(p->actor.model->root, crcString("RapFootL"));
            n->hit = &p->actor.col->spheres[2];
            p->actor.col->spheres[2].flags = HIT_IGNORE_WORLD | HIT_SOFT | HIT_ABSOLUTE;
            p->actor.col->spheres[2].targetRadius = 25.0f;
            n = mdlFindNode(p->actor.model->root, crcString("RapHeart"));
            n->hit = &p->actor.col->spheres[3];
            p->actor.col->spheres[3].flags = HIT_IGNORE_WORLD | HIT_SOFT | HIT_ABSOLUTE;
            p->actor.col->spheres[3].targetRadius = 0.0f;
            o->actor.stats->health = 3;
            p->actor.col->sphereCount = 4;
            break;
        case NME_KIRK:
            o->actor.owner = &gNmes[1].actor;
            p->actor.col->sphereCount = 2;
            p->actor.col->spheres[1].radius = p->actor.col->spheres[1].targetRadius = 5.0f;
            p->actor.col->spheres[1].flags = HIT_IGNORE_PLAYER | HIT_IGNORE_BALL | HIT_SOFT | HIT_CENTRED;
            p->actor.col->spheres[0].flags = HIT_IGNORE_WORLD | HIT_CENTRED;
            break;
        case NME_CANCER:
            o->ai.shotMode = 2;
            o->actor.owner = &gNmes[0].actor;
            p->actor.col->sphereCount = 4;
            p->actor.col->spheres[0].flags = HIT_IGNORE_PLAYER | HIT_IGNORE_BALL | HIT_CENTRED;
            p->actor.col->spheres[1].radius = p->actor.col->spheres[1].targetRadius = 23.0f;
            p->actor.col->spheres[1].flags = HIT_IGNORE_WORLD | HIT_SOFT | HIT_CENTRED;
            n = mdlFindNode(p->actor.model->root, crcString("canlftlinkclaw"));
            n->hit = &p->actor.col->spheres[2];
            p->actor.col->spheres[2].radius = p->actor.col->spheres[2].targetRadius = 10.0f;
            p->actor.col->spheres[2].flags = HIT_IGNORE_WORLD | HIT_ABSOLUTE;
            n = mdlFindNode(p->actor.model->root, crcString("canrtlinkclaw"));
            n->hit = &p->actor.col->spheres[3];
            p->actor.col->spheres[3].radius = p->actor.col->spheres[3].targetRadius = 10.0f;
            p->actor.col->spheres[3].flags = HIT_IGNORE_WORLD | HIT_ABSOLUTE;
            p->actor.shadow->size = 15.0f;
            break;
        case NME_JOFF:
            if (gModeFrames == 0) {
                o->actor.stats->health = 5;
            }
            n = mdlFindNode(p->actor.model->root, crcString("cancerpolly"));
            n->hit = &p->actor.col->spheres[1];
            p->actor.col->spheres[1].flags = HIT_IGNORE_PLAYER | HIT_IGNORE_BALL | HIT_IGNORE_WORLD | HIT_ABSOLUTE;
            n = mdlFindNode(p->actor.model->root, crcString("kpolly"));
            n->hit = &p->actor.col->spheres[2];
            p->actor.col->spheres[2].flags = HIT_IGNORE_PLAYER | HIT_IGNORE_BALL | HIT_IGNORE_WORLD | HIT_ABSOLUTE;
            break;
        case NME_SPANK:
            if (gModeFrames == 0) {
                o->actor.stats->health = 3;
            }
            o->actor.shadow->sphere = 2;
            o->actor.col->sphereCount = 2;
            p->actor.col->spheres[0].flags |= HIT_IGNORE_PLAYER | HIT_IGNORE_BALL | HIT_SOFT;
            n = mdlFindNode(p->actor.model->root, crcString("SpkTorso"));
            n->hit = &p->actor.col->spheres[1];
            p->actor.col->spheres[1].flags = HIT_IGNORE_WORLD | HIT_ABSOLUTE;
            p->actor.col->spheres[1].targetRadius = 20.0f;
            break;
        case NME_BABYSPK:
            o->actor.shadow->sphere = 2;
            o->actor.col->sphereCount = 2;
            p->actor.col->spheres[0].flags |= HIT_IGNORE_PLAYER | HIT_IGNORE_BALL | HIT_SOFT;
            n = mdlFindNode(p->actor.model->root, crcString("SpJTorso"));
            n->hit = &p->actor.col->spheres[1];
            p->actor.col->spheres[1].flags = HIT_IGNORE_WORLD | HIT_ABSOLUTE;
            p->actor.col->spheres[1].targetRadius = 12.0f;
            n = mdlFindNode(p->actor.model->root, crcString("SpJBall"));
            n->hit = &p->actor.col->spheres[2];
            p->actor.col->spheres[2].flags = HIT_ABSOLUTE;
            break;
        case NME_EVILROBOT:
            if (gModeFrames == 0) {
                o->actor.stats->health = 3;
            }
            p->actor.col->sphereCount = 1;
            n = mdlFindNode(p->actor.model->root, crcString("roblsho"));
            n->hit = &p->actor.col->spheres[1];
            p->actor.col->spheres[1].flags = HIT_IGNORE_PLAYER | HIT_IGNORE_BALL | HIT_IGNORE_WORLD | HIT_ABSOLUTE;
            p->actor.col->spheres[1].radius = p->actor.col->spheres[1].targetRadius = 0.0f;
            p->actor.col->spheres[1].posPlat = p->actor.col->spheres[1].rotPlat = 1;
            n = mdlFindNode(p->actor.model->root, crcString("robrsho"));
            n->hit = &p->actor.col->spheres[2];
            p->actor.col->spheres[2].flags = HIT_IGNORE_PLAYER | HIT_IGNORE_BALL | HIT_IGNORE_WORLD | HIT_ABSOLUTE;
            p->actor.col->spheres[2].radius = p->actor.col->spheres[2].targetRadius = 0.0f;
            p->actor.col->spheres[2].posPlat = p->actor.col->spheres[2].rotPlat = 2;
            n = mdlFindNode(p->actor.model->root, crcString("robface"));
            n->hit = &p->actor.col->spheres[3];
            p->actor.col->spheres[3].flags = HIT_IGNORE_PLAYER | HIT_IGNORE_BALL | HIT_IGNORE_WORLD | HIT_ABSOLUTE;
            p->actor.col->spheres[3].radius = p->actor.col->spheres[3].targetRadius = 0.0f;
            n = mdlFindNode(p->actor.model->root, crcString("roblgun"));
            n->hit = &p->actor.col->spheres[4];
            p->actor.col->spheres[4].flags = HIT_IGNORE_PLAYER | HIT_IGNORE_BALL | HIT_IGNORE_WORLD | HIT_ABSOLUTE;
            p->actor.col->spheres[4].radius = p->actor.col->spheres[4].targetRadius = 0.0f;
            p->actor.col->spheres[4].posPlat = 4;
            n = mdlFindNode(p->actor.model->root, crcString("robrgun"));
            n->hit = &p->actor.col->spheres[5];
            p->actor.col->spheres[5].flags = HIT_IGNORE_PLAYER | HIT_IGNORE_BALL | HIT_IGNORE_WORLD | HIT_ABSOLUTE;
            p->actor.col->spheres[5].radius = p->actor.col->spheres[5].targetRadius = 0.0f;
            p->actor.col->spheres[5].posPlat = 5;
            break;
        case NME_ROBOT:
            o->actor.col->sphereCount = 4;
            if (p->actor.liveState == 1) {
                sfxSlotStart(&o->sfx[0], 0x64, 0x14, &o->actor.pos, 0x80);
            }
            if (gModeFrames == 0) {
                o->actor.stats->health = 3;
            }
            n = mdlFindNode(p->actor.model->root, crcString("bot_foot_R"));
            n->hit = &p->actor.col->spheres[1];
            p->actor.col->spheres[1].flags = HIT_IGNORE_PLAYER | HIT_IGNORE_BALL | HIT_IGNORE_WORLD | HIT_SOFT | HIT_ABSOLUTE;
            n = mdlFindNode(p->actor.model->root, crcString("bot_foot_L"));
            n->hit = &p->actor.col->spheres[2];
            p->actor.col->spheres[2].flags = HIT_IGNORE_PLAYER | HIT_IGNORE_BALL | HIT_IGNORE_WORLD | HIT_SOFT | HIT_ABSOLUTE;
            n = mdlFindNode(p->actor.model->root, crcString("bot_sac01"));
            n->hit = &p->actor.col->spheres[3];
            p->actor.col->spheres[3].flags = HIT_IGNORE_PLAYER | HIT_IGNORE_BALL | HIT_IGNORE_WORLD | HIT_SOFT | HIT_ABSOLUTE;
            n = mdlFindNode(p->actor.model->root, crcString("bot_eye_L"));
            n->hit = &p->actor.col->spheres[4];
            p->actor.col->spheres[4].flags = HIT_IGNORE_PLAYER | HIT_IGNORE_BALL | HIT_IGNORE_WORLD | HIT_SOFT | HIT_ABSOLUTE;
            n = mdlFindNode(p->actor.model->root, crcString("bot_eye_R"));
            n->hit = &p->actor.col->spheres[5];
            p->actor.col->spheres[5].flags = HIT_IGNORE_PLAYER | HIT_IGNORE_BALL | HIT_IGNORE_WORLD | HIT_SOFT | HIT_ABSOLUTE;
            n = mdlFindNode(p->actor.model->root, crcString("bot_hed_light"));
            n->flags.h.h32 |= 0x40;
            break;
        case NME_CANNON:
        case NME_CHESTER:
        case NME_KEG:
        case NME_DENNIS:
        case NME_EVILGLOVE:
        case NME_DIBBER:
        case NME_MALCOM:
        case NME_SPOTTY:
        case NME_GORDON:
        case NME_CHOPSTIK:
        case NME_SPIDER:
            break;
        default:
            debugPrint(sprintf(gDebugBuf, "This enemy has no load code\n"));
            break;
    }
    actorUpdateRadius(&p->actor);
    for (i = 0; i < p->actor.col->sphereCount; i++) {
        if (p->actor.col->spheres[i].flags & HIT_ABSOLUTE) {
            p->actor.col->spheres[i].pos = p->actor.pos;
        }
    }
    if (p->actor.beh->flags & 0x100) {
        p->actor.flags |= 0x100;
    }
    p->actor.liveState = 1;
}

/* Looks 20 units ahead along the horizontal velocity: if the floor there is
 * outside unk1C8..unk1C4, or a touched surface is steeper than 0.8, the enemy
 * stops (pushed off the surface), turns round and pauses 30 frames. Returns
 * whether it did (notes/matching/nme.md). */
static s32 nmeCheckBlocked(Nme *o) {
    Vec3f v;
    struct ObjPlane *poly;
    void *plat;
    s32 hit = 0;
    s32 i;
    f32 floorY;
    Plane *pl;

    if (o->ai.pause == 0) {
    if (o->ai.flags & NME_FLAG_NO_BLOCK_CHECK) {
        return 0;
    }
    v = o->actor.vel;
    v.y = 0.0f;
    vec3Normalize(&v);
    v.x *= 20.0f;
    v.z *= 20.0f;
    v.x = o->actor.pos.x + v.x;
    v.y = o->actor.pos.y + v.y;
    v.z = o->actor.pos.z + v.z;
    floorY = findFloor(&v, &poly, &plat, NULL);
    if (o->actor.col->onGround == 1) {
        if (o->ai.unk1C4 < floorY || floorY < o->ai.unk1C8) {
            if (o->actor.stats->unk08 == 0) {
                hit = 1;
                VEC_ZERO(&o->actor.vel);
            }
        }
    }
    for (i = 0; i < 4; i++) {
        pl = o->actor.col->planes[i];
        if (pl != NULL && pl->n.y < 0.8) {
            VEC_ZERO(&o->actor.vel);
            if (o->actor.kind == NME_BUGLE) {
                v = pl->n;
                v.x *= 2.0f;
                v.y *= 2.0f;
                v.z *= 2.0f;
                o->actor.vel = v;
            } else {
                vecXZAddTo(&o->actor.vel, &pl->n);
            }
            hit = 1;
            break;
        }
    }
    if (!hit) {
        return 0;
    }
    if (!(o->ai.instr.flags & 0x1000)) {
        if (angleDist(o->actor.targetRot.y, o->actor.rot.y) < 1.570796327) {
            o->actor.targetRot.y = o->actor.targetRot.y + 3.141592654;
        }
        o->actor.targetRot.y = angleWrap(o->actor.targetRot.y);
    }
    o->ai.pause = 0x1E;
    return 1;
    }
    return 0;
}

void nmeStartAttack(Nme *o) {
    if (o->ai.numAttack <= 0) {
        debugPrint(sprintf(gDebugBuf, "error:no attack instructions present\n"));
        return;
    }
    o->ai.attackTime++;
    if (o->ai.inConditional == 0) {
        o->ai.returnStep = o->ai.step + 1;
    }
    o->ai.step = 0;
    o->ai.inConditional = 0;
    o->ai.program = o->ai.attack;
}

/* One frame of flying towards `pos`, nmeMoveToXZ's 3D counterpart (same flags
 * and return); it brakes inside 1.3 * dist. `d / lim` written at each use and
 * the copy `p` are the ROM's registers (notes/matching/nme.md). */
s32 nmeMoveTo(Nme *o, Vec3f *pos, f32 dist, s32 flags) {
    Nme *p = o;
    Vec3f v;
    f32 d;
    f32 lim;
    f32 t;

    if (nmeCheckBlocked(p)) {
        return 1;
    }
    if (vec3DistSq(&p->actor.pos, pos) < dist * dist) {
        if (p->actor.kind != NME_BUGLE) {
            if (p->actor.kind == NME_DIBBER) {
                p->actor.vel.x = p->actor.vel.x * 0.5;
                p->actor.vel.y = p->actor.vel.y * 0.5;
                p->actor.vel.z = p->actor.vel.z * 0.5;
            }
            p->actor.targetRot.z = 0.0f;
        }
        return 1;
    }
    v.x = p->actor.pos.x - pos->x;
    v.y = p->actor.pos.y - pos->y;
    v.z = p->actor.pos.z - pos->z;
    if (!(flags & 0x1000)) {
        p->actor.targetRot.y = angleWrap(atan2Table(v.x, v.z) + 3.141592654);
    }
    if (p->actor.kind == NME_ROBES) {
        if (p->actor.anim->seg == 0xF) {
            if (p->actor.anim->frame <= 103.0f || p->actor.anim->frame >= 134.0f) {
                return 0;
            }
        } else if (p->actor.anim->seg != 9) {
            return 0;
        }
    }
    vec3Normalize(&v);
    v.x *= p->actor.beh->accel;
    v.y *= p->actor.beh->accel;
    v.z *= p->actor.beh->accel;
    if (o->actor.kind != NME_BUGLE) {
        if (angleDist(p->actor.rot.y, p->actor.targetRot.y) > 3.141592654 / 3.0) {
            p->actor.vel.x = p->actor.vel.x * 0.8;
            p->actor.vel.y = p->actor.vel.y * 0.8;
            p->actor.vel.z = p->actor.vel.z * 0.8;
        }
    }
    if (!(flags & 4)) {
        d = vec3Dist(&p->actor.pos, pos);
        lim = dist * 1.3;
        if (d < lim) {
            p->actor.vel.x *= d / lim;
            p->actor.vel.y *= d / lim;
            p->actor.vel.z *= d / lim;
            v.x = v.x * 0.7;
            v.y = v.y * 0.7;
            v.z = v.z * 0.7;
        }
    }
    if (flags & 1) {
        actorAccelForward(&p->actor, sqrtf(v.x * v.x + v.z * v.z), p->actor.beh->moveSpeed);
    }
    if (flags & 2) {
        p->actor.vel.x -= v.x;
        p->actor.vel.z -= v.z;
    }
    p->actor.vel.y -= v.y;
    actorCapSpeed(&p->actor, p->actor.beh->moveSpeed);
    if (flags & 0x2000) {
        t = angleDiff(p->actor.targetRot.y, p->actor.rot.y) * o->ai.unk1A8;
        p->actor.targetRot.z = (((t > 0.0f) ? t : -t) > 0.08) ? angleWrap(t) : 0.0f;
    }
    return 0;
}

/* One frame of walking towards `pos`; returns 1 when within `dist` or
 * blocked. Flags: 1 head for it, 2 pull as an acceleration, 0x1000 keep the
 * facing, 0x2000 bank into the turn. `p` as in nmePlace. */
s32 nmeMoveToXZ(Nme *o, Vec3f *pos, f32 dist, s32 flags) {
    Nme *p = o;
    Vec3f v;
    f32 t;

    p->actor.targetRot.z = 0.0f;
    if (nmeCheckBlocked(p)) {
        return 1;
    }
    if (vecXZDist(&p->actor.pos, pos) < dist) {
        p->actor.vel.x = p->actor.vel.x * 0.5;
        p->actor.vel.z = p->actor.vel.z * 0.5;
        return 1;
    }
    if (flags & 1) {
        vecXZSub(&v, &p->actor.pos, pos);
        vecXZNormalize(&v);
        v.x *= p->actor.beh->accel;
        v.z *= p->actor.beh->accel;
        if (!(flags & 0x1000)) {
            p->actor.targetRot.y = angleWrap(atan2Table(v.x, v.z) + 3.141592654);
        }
        actorAccelForward(&p->actor, p->actor.beh->accel, p->actor.beh->moveSpeed);
    }
    if (flags & 2) {
        if (!(p->actor.flags & ACTOR_FLAG_NO_SPEED_CAP)) {
            if (sqrtf(p->actor.vel.x * p->actor.vel.x + p->actor.vel.z * p->actor.vel.z) >= p->actor.beh->moveSpeed) {
                return 0;
            }
        }
        v.x = p->actor.pos.x - pos->x;
        v.y = p->actor.pos.y - pos->y;
        v.z = p->actor.pos.z - pos->z;
        v.y = 0.0f;
        vec3Normalize(&v);
        v.x *= p->actor.beh->accel;
        v.y *= p->actor.beh->accel;
        v.z *= p->actor.beh->accel;
        p->actor.vel.x -= v.x;
        p->actor.vel.z -= v.z;
    }
    if (flags & 0x2000) {
        t = angleDiff(p->actor.targetRot.y, p->actor.rot.y) * o->ai.unk1A8;
        p->actor.targetRot.z = (((t > 0.0f) ? t : -t) > 0.08) ? t : 0.0f;
    }
    return 0;
}

/* NME_OP_ANIM_DUST: on the step's first frame animation 0xE (operand bit 1)
 * and/or 5; bit 0 raises dust for five frames, with a sound on the third. The
 * identical tails are written where they happen (cross-jumping merges them). */
void nmeAnimDust(Nme *o) {
    if (o->actor.kind == NME_DIBBER) {
        o->actor.vel.x = o->actor.vel.x * 0.5;
        o->actor.vel.y = o->actor.vel.y * 0.5;
        o->actor.vel.z = o->actor.vel.z * 0.5;
    }
    if (o->ai.stepTime == 0) {
        if (o->ai.instr.unk04.i & 2) {
            if (o->ai.instr.unk04.i & 4) {
                o->actor.anim->loop = 0;
                animPlay(&o->actor, 0xE, 0, 1, 0.0f);
            } else {
                animPlay(&o->actor, 0xE, 0, 0, 0.0f);
            }
            if (!(o->ai.instr.flags & 0x4000)) {
                animPlay(&o->actor, 5, o->ai.instr.unk1C.i, 1, 0.0f);
            }
        } else if (!(o->ai.instr.flags & 0x4000)) {
            if (o->ai.instr.unk04.i & 4) {
                o->actor.anim->loop = 0;
                animPlay(&o->actor, 5, o->ai.instr.unk1C.i, 1, 0.0f);
            } else {
                animPlay(&o->actor, 5, o->ai.instr.unk1C.i, 0, 0.0f);
            }
        }
    }
    if (o->ai.instr.unk04.i & 1) {
        if (o->ai.stepTime < 5) {
            if (o->ai.stepTime == 2) {
                sfxPlayAt(0x96, &o->actor.pos, 0x64, 0x80);
            }
            pclRingScaled(&o->actor.pos, 2, 0.0f, 0.8f);
        }
    }
}

/* Turns towards `pos` (or, with operand +0x1C set, a random heading) and
 * returns 1 once within 0.1. Non-static __inline: nmeFacePlayer open-codes
 * it. `o` and `p` are two pointers to one record, as the ROM keeps both
 * (notes/matching/nme.md). */
__inline s32 nmeTurnToward(Nme *o, Vec3f *pos) {
    Vec3f dir;
    Nme *p = o;

    if (!(p->ai.instr.flags & 0x4000)) {
        if (p->ai.stepTime == 0) {
            animPlay(&p->actor, 0xF, 1, 0, 0.0f);
        }
    }
    if (o->ai.instr.unk1C.i == 0) {
        dir.x = pos->x - p->actor.pos.x;
        dir.y = pos->y - p->actor.pos.y;
        dir.z = pos->z - p->actor.pos.z;
        p->actor.targetRot.y = angleWrap(atan2Table(dir.x, dir.z));
    } else if (o->ai.stepTime == 0) {
        p->actor.targetRot.y = randInt(0x274) / 100.0f;
    }
    if (angleDist(p->actor.targetRot.y, p->actor.rot.y) < 0.1) {
        return 1;
    }
    return 0;
}

/* Picks a random point in the instruction's box at least operand +0x1C from
 * the current target. Non-static __inline: nmeWander open-codes it. `minDist`
 * is a variable: the ROM keeps it in $f20 across the calls. */
__inline void nmePickWanderPoint(Nme *o) {
    Vec3f point;
    Box box;
    f32 minDist;

    box = o->ai.instr.unk04.box;
    minDist = o->ai.instr.unk1C.i;
    do {
        point.x = box.pos.x + randInt((s32)box.size.x);
        if (o->actor.stats->unk08 != 0) {
            point.y = box.pos.y + randInt((s32)box.size.y);
        } else {
            point.y = o->actor.pos.y;
        }
        point.z = box.pos.z + randInt((s32)box.size.z);
    } while (vec3DistSq(&o->ai.target, &point) < minDist * minDist);
    o->ai.target = point;
}

/* NME_OP_WANDER: moves to the picked point and picks another at the start or
 * on arrival; a yoofow that arrives restarts its program. `arrived` is read
 * unassigned on one path, as the ROM does (the owner's ruling on unassigned
 * reads the ROM performs; notes/matching/nme.md). */
void nmeWander(Nme *o) {
    Nme *p = o;
    f32 dist = o->actor.speed + 20.0f;
    s32 arrived;

    if (o->ai.stepTime > 0) {
        if (o->actor.stats->unk08 == 1) {
            arrived = nmeMoveTo(o, &o->ai.target, dist, o->ai.instr.flags);
        } else {
            arrived = nmeMoveToXZ(o, &o->ai.target, dist, o->ai.instr.flags);
        }
    } else if (!(o->ai.instr.flags & 0x4000)) {
        arrived = 0;
        if (o->actor.kind == NME_YOOFOW) {
            animPlay(&o->actor, 0xD, 0, 0, 0.0f);
            animPlay(&o->actor, 0xF, 1, 1, 0.0f);
        } else if (o->ai.instr.flags & 0x40000) {
            animPlay(&o->actor, 9, 1, 0, 0.0f);
        } else {
            animPlay(&o->actor, 0xF, 1, 0, 0.0f);
        }
    }
    if (o->ai.stepTime == 0 || arrived != 0) {
        nmePickWanderPoint(o);
        if (arrived != 0) {
            if (p->actor.kind == NME_YOOFOW) {
                if (o->ai.stepTime > 0) {
                    nmeSetStep(o, 1, 0);
                }
            }
        }
    }
}

/* NME_OP_FACE_PLAYER: nmeTurnToward the player (flag 0x40), the ball (0x80)
 * or the nearer (0x100). With none of them it prints the error and goes on
 * with `target` unassigned: the game's bug, kept under the owner's ruling on
 * unassigned reads the ROM performs. nmeFollowPlayer, nmeFleePlayer and
 * nmeCharge share it (notes/matching/nme.md has the paths). */
s32 nmeFacePlayer(Nme *o, s32 flags) {
    Vec3f *target;

    if (flags & INSTR_FLAG_AT_GLOVER) {
        target = &gPlayerActor.pos;
    } else if (flags & INSTR_FLAG_AT_BALL) {
        target = &gBall.pos;
    } else if (flags & INSTR_FLAG_AT_NEARER) {
        if (vec3DistSq(&gPlayerActor.pos, &o->actor.pos) < vec3DistSq(&gBall.pos, &o->actor.pos)) {
            target = &gPlayerActor.pos;
        } else {
            target = &gBall.pos;
        }
    } else {
        debugPrint(sprintf(gDebugBuf, "NME_FACEPLAYER:error no player specified\n"));
    }
    return nmeTurnToward(o, target);
}

/* NME_OP_FOLLOW_PLAYER: walks or flies to the target plus the operand offset,
 * giving up (0) while the target cannot be followed or is outside the enemy's
 * bounds. `target` as in nmeFacePlayer; `in` is a variable because the ROM
 * keeps o + 0xE4 in a register. */
s32 nmeFollowPlayer(Nme *o) {
    s32 r;
    Instr *in = &o->ai.instr;
    Vec3f *target;
    Vec3f v;

    if (in->flags & INSTR_FLAG_AT_GLOVER) {
        if (gPlayer.deathTimer != 0) {
            return 0;
        }
        if (gPlayerActor.stats->state == PLAYER_STATE_HURT) {
            return 0;
        }
        target = &gPlayerActor.pos;
    } else if (in->flags & INSTR_FLAG_AT_BALL) {
        if (gBallState.state == BALL_STATE_DESTROYED) {
            return 0;
        }
        target = &gBall.pos;
    } else if (in->flags & INSTR_FLAG_AT_NEARER) {
        if (vec3DistSq(&gPlayerActor.pos, &o->actor.pos) < vec3DistSq(&gBall.pos, &o->actor.pos)) {
            if (gPlayer.deathTimer != 0) {
                return 0;
            }
            if (gPlayerActor.stats->state == PLAYER_STATE_HURT) {
                return 0;
            }
            target = &gPlayerActor.pos;
        } else {
            if (gBallState.state == BALL_STATE_DESTROYED) {
                return 0;
            }
            target = &gBall.pos;
        }
    } else {
        debugPrint(sprintf(gDebugBuf, "NME_FOLLOWPLAYER:error no player specified\n"));
    }
    if (o->ai.bounds.size.x > 0.0f) {
        if (!boxContains(&o->ai.bounds, target)) {
            return 0;
        }
    }
    v.x = target->x + in->unk04.v.x;
    v.y = target->y + in->unk04.v.y;
    v.z = target->z + in->unk04.v.z;
    if (o->actor.stats->unk08 == 1) {
        r = nmeMoveTo(o, &v, in->unk1C.f, in->flags);
    } else {
        r = nmeMoveToXZ(o, &v, in->unk1C.f, in->flags);
    }
    return r;
}

/* NME_OP_FLEE_PLAYER: heads away from the target until it is further than the
 * operand, then returns 1. `target` as in nmeFacePlayer. */
s32 nmeFleePlayer(Nme *o) {
    Instr *in = &o->ai.instr;
    Vec3f *target;
    Vec3f v;

    if (in->flags & INSTR_FLAG_AT_GLOVER) {
        target = &gPlayerActor.pos;
    } else if (in->flags & INSTR_FLAG_AT_BALL) {
        target = &gBall.pos;
    } else if (in->flags & INSTR_FLAG_AT_NEARER) {
        if (vec3DistSq(&gPlayerActor.pos, &o->actor.pos) < vec3DistSq(&gBall.pos, &o->actor.pos)) {
            target = &gPlayerActor.pos;
        } else {
            target = &gBall.pos;
        }
    } else {
        debugPrint(sprintf(gDebugBuf, "NME_FLEEPLAYER:error no player specified\n"));
    }
    v.x = o->actor.pos.x - target->x;
    v.y = o->actor.pos.y - target->y;
    v.z = o->actor.pos.z - target->z;
    if (sqrtf(v.x * v.x + v.z * v.z) > in->unk04.i) {
        return 1;
    }
    v.x *= 256.0f;
    v.y *= 256.0f;
    v.z *= 256.0f;
    v.x = o->actor.pos.x + v.x;
    v.y = o->actor.pos.y + v.y;
    v.z = o->actor.pos.z + v.z;
    if (o->actor.stats->unk08 == 1) {
        nmeMoveTo(o, &v, 2.0f, in->flags);
    } else {
        nmeMoveToXZ(o, &v, 2.0f, in->flags);
    }
    return 0;
}

/* NME_OP_CHARGE: aims at a point far beyond the target until actorFacesPoint
 * says the way is clear, then keeps the aim (unk188). `in` and `ai` are two
 * pointers to one address, as the ROM has them; `target` as in nmeFacePlayer. */
void nmeCharge(Nme *o) {
    Instr *in = &o->ai.instr;
    NmeAi *ai = &o->ai;
    Vec3f *target;
    Vec3f v;

    if (in->flags & INSTR_FLAG_AT_GLOVER) {
        target = &gPlayerActor.pos;
    } else if (in->flags & INSTR_FLAG_AT_BALL) {
        target = &gBall.pos;
    } else if (in->flags & INSTR_FLAG_AT_NEARER) {
        if (vec3DistSq(&gPlayerActor.pos, &o->actor.pos) < vec3DistSq(&gBall.pos, &o->actor.pos)) {
            target = &gPlayerActor.pos;
        } else {
            target = &gBall.pos;
        }
    } else {
        debugPrint(sprintf(gDebugBuf, "NME_CHARGE:error no player specified\n"));
    }
    if (ai->stepTime == 0) {
        ai->unk188 = 0;
    }
    if (ai->unk188 == 0) {
        if (!actorFacesPoint(&o->actor, target, 1.0f) || ai->stepTime == 0) {
            v.x = o->actor.pos.x - target->x;
            v.y = o->actor.pos.y - target->y;
            v.z = o->actor.pos.z - target->z;
            v.x *= 256.0f;
            v.y *= 256.0f;
            v.z *= 256.0f;
            v.x = o->actor.pos.x - v.x;
            v.y = o->actor.pos.y - v.y;
            v.z = o->actor.pos.z - v.z;
            ai->target = v;
        } else {
            ai->unk188 = 1;
        }
    }
    if (o->actor.stats->unk08 == 1) {
        nmeMoveTo(o, &ai->target, 2.0f, in->flags);
    } else {
        nmeMoveToXZ(o, &ai->target, 2.0f, in->flags);
    }
}

/* NME_OP_JUMP: on the first frame the upward and forward speed from the
 * operand and animation 7; with flag 0x800000 it brakes near the player or
 * the ball. `dist` is read unassigned when neither 0x40 nor 0x80 comes with
 * that flag, as the ROM does (the ruling on unassigned reads;
 * notes/matching/nme.md). */
void nmeJump(Nme *o) {
    f32 dist;

    if (o->ai.stepTime == 0) {
        if (!(o->ai.instr.flags & 0x1)) {
            VEC_ZERO(&o->actor.vel);
        }
        o->actor.vel.y = o->ai.instr.unk04.box.pos.y;
        actorAccelForward(&o->actor, o->ai.instr.unk04.box.pos.z, 50.0f);
        if (!(o->ai.instr.flags & 0x4000)) {
            animPlay(&o->actor, 7, 0, 0, 0.0f);
        }
        if (o->actor.kind == NME_DENNIS) {
            sfxPlayAt(0x13, &o->actor.pos, 0x64, 0x80);
        }
    }
    if (o->ai.instr.flags & 0x800000) {
        if (o->ai.instr.flags & INSTR_FLAG_AT_GLOVER) {
            dist = vecXZDist(&o->actor.pos, &gPlayerActor.pos);
        } else if (o->ai.instr.flags & INSTR_FLAG_AT_BALL) {
            dist = vecXZDist(&o->actor.pos, &gBall.pos);
        }
        if (dist < 15.0f) {
            o->actor.vel.x = o->actor.vel.x * 0.5;
            o->actor.vel.z = o->actor.vel.z * 0.5;
            o->actor.vel.y = o->actor.vel.y - 0.8;
        }
    }
}

/* NME_OP_ORBIT: the target circles the operand centre at radius +0x1C about
 * the axis flags 8/0x10/0x20 choose, and the enemy follows it, without
 * banking when it falls behind. `ai` and `in` are both o + 0xE4, as in
 * nmeCharge. */
s32 nmeOrbit(Nme *o) {
    f32 k = 1.12f;
    s32 axis = 1;
    NmeAi *ai = &o->ai;
    Instr *in = &o->ai.instr;
    Vec3f v;
    s32 flags;

    if (o->actor.kind == NME_YOOFOW) {
        k = 0.7f;
    }
    if (o->ai.stepTime == 0) {
        if (o->ai.instr.flags & 0x400) {
            o->ai.unk18C = o->ai.unk190 = 3.141592654f;
        } else {
            o->ai.unk18C = o->ai.unk190 = 0.0f;
        }
    }
    flags = in->flags;
    if (vec3DistSq(&ai->target, &o->actor.pos) < 400.0f) {
        o->actor.vel.x = o->actor.vel.x * 0.9;
        o->actor.vel.y = o->actor.vel.y * 0.9;
        o->actor.vel.z = o->actor.vel.z * 0.9;
        if (ai->stepTime > 0) {
            if (ai->instr.flags & 0x400) {
                ai->unk18C = angleWrap(ai->unk18C - o->actor.beh->moveSpeed * k / in->unk1C.f);
            } else {
                ai->unk18C = angleWrap(ai->unk18C + o->actor.beh->moveSpeed * k / in->unk1C.f);
            }
            ai->unk190 = angleWrap(ai->unk190 + o->actor.beh->moveSpeed * k / in->unk1C.f);
        }
        if (in->flags & 0x20) {
            if (in->flags & 0x400) {
                o->actor.targetRot.y = 4.712388981f;
                o->actor.rot.x = angleWrap(ai->unk190 + 3.141592654);
            } else {
                o->actor.targetRot.y = 1.570796327f;
                o->actor.rot.x = angleWrap(ai->unk18C + 3.141592654);
            }
        } else if (in->flags & 8) {
            if (in->flags & 0x400) {
                o->actor.targetRot.y = 0.0f;
                o->actor.targetRot.x = angleWrap(ai->unk190 + 3.141592654);
            } else {
                o->actor.targetRot.y = 3.141592654f;
                o->actor.targetRot.x = angleWrap(ai->unk18C + 3.141592654);
            }
        }
    } else {
        o->actor.targetRot.x = 0.0f;
        if (ai->stepLeft > 0) {
            ai->stepLeft++;
        }
        if (flags & 0x200) {
            flags &= ~0x200;
        }
        if (flags & 0x1000) {
            flags &= ~0x1000;
        }
    }
    if (!(flags & 0x1000)) {
        if (flags & 0x10) {
            vecXZSub(&v, &ai->target, &o->actor.pos);
            vecXZNormalize(&v);
            o->actor.targetRot.y = angleWrap(atan2Table(v.x, v.z));
        }
    }
    VEC_ZERO(&v);
    if (in->flags & 8) {
        v.y = 1.0f;
        axis = 0;
    }
    if (in->flags & 0x10) {
        v.x = 1.0f;
        axis = 1;
    }
    if (in->flags & 0x20) {
        v.y = 1.0f;
        axis = 2;
    }
    vec3RotateAxis(&v, &v, ai->unk18C, axis);
    v.x *= in->unk1C.f;
    v.y *= in->unk1C.f;
    v.z *= in->unk1C.f;
    ai->target.x = v.x + in->unk04.v.x;
    ai->target.y = v.y + in->unk04.v.y;
    ai->target.z = v.z + in->unk04.v.z;
    if (o->actor.stats->unk08 == 1) {
        nmeMoveTo(o, &ai->target, -1.0f, flags);
    } else {
        nmeMoveToXZ(o, &ai->target, -1.0f, flags);
    }
    return 0;
}

/* NME_OP_ACTION(_NOWAIT): opec fires bullet kind 3, cymon plays animation 0
 * on frame 1. Three tests, not a switch: no case tree gives the ROM's test
 * sequence (notes/matching/nme.md). */
void nmeTypeAction(Nme *o) {
    if (o->actor.kind != NME_OPEC) {
        if (o->actor.kind > NME_OPEC) {
            if (o->actor.kind == NME_CYMON) {
                if (o->ai.stepTime == 1) {
                    animPlay(&o->actor, 0, 0, 0, 0);
                }
            }
        }
    } else {
        bulletFire(&o->actor, 3, 0);
    }
}

/* NME_OP_GRAB: the enemy takes hold of the ball (flag 0x80) or Glover (0x40)
 * at offset `pos`, on hit sphere `sphere` when flag 0x20000 is set; whatever
 * held them lets go first. Nothing while gControlMode is 2. */
void nmeGrab(Nme *o, Vec3f *pos, s32 sphere, s32 flags) {
    if (gControlMode == CONTROL_MODE_BALL_CAM) {
        return;
    }
    if (gCamera.follow == &gBall.pos) {
        gCamera.follow = &gPlayerActor.pos;
        gCamera.lead = &gPlayerActor.vel;
    }
    if (gBall.owner != NULL) {
        if (gBall.owner == &gPlayerActor) {
            gBall.owner = NULL;
            gPlayerActor.flags &= ~ACTOR_FLAG_HALF_GRAVITY;
            gBall.pos.x = gBall.pos.x + 0.1;
            if (gPlayerActor.stats->state != 0x21) {
                playerSetState(9);
                gPlayer.stateLock = 10;
            }
        } else {
            nmeReleaseBall();
        }
    }
    if (flags & INSTR_FLAG_AT_BALL) {
        if (gBallState.holder != NULL) {
            nmeReleaseBall();
        }
        gPlayer.letGoFrames = 0;
        gBall.owner = (Actor *)o;
        gBallState.state = BALL_STATE_HELD;
        gBallState.holder = o;
        gBallState.holdOffset = *pos;
        if (flags & 0x20000) {
            gBallState.holdSphere = sphere;
        } else {
            gBallState.holdSphere = -1;
        }
        gBallState.ownerTimer = 0;
        gPlayer.letGoFrames = 0;
        gBall.flags &= ~ACTOR_FLAG_GRAVITY;
        gBallState.holderRot = o->actor.rot;
    } else if (flags & INSTR_FLAG_AT_GLOVER) {
        if (gPlayer.ridden != NULL) {
            nmeReleaseGlover();
        }
        gPlayer.unk16 = 3;
        gPlayerActor.owner = (Actor *)o;
        gPlayer.releaseTimer = 0;
        gPlayer.letGoFrames = 0;
        gPlayer.ridden = (Actor *)o;
        if (flags & 0x20000) {
            gPlayer.rideSphere = sphere;
        } else {
            gPlayer.rideSphere = -1;
        }
        gPlayer.rideOffset = *pos;
        gPlayerActor.flags &= ~ACTOR_FLAG_GRAVITY;
    }
}

/* Once a frame: steps each enemy's sounds and runs it (nmeUpdate) when its
 * type always runs, on the first frame, while the ball holds it, near the
 * camera, or for a samtex with its sound on; otherwise its root sprites only
 * follow it. Written off gNmes[i], as the ROM indexes it. */
void nmeUpdateAll(void) {
    s32 i;
    s32 j;

    for (i = 0; i < gNmeCount; i++) {
        sfxSlotUpdate(&gNmes[i].sfx[0]);
        sfxSlotUpdate(&gNmes[i].sfx[1]);
        if ((gActBeh[gNmes[i].actor.kind].flags & 0x200000) || gModeFrames == 0 ||
            gBallState.holder == &gNmes[i] ||
            vec3DistSq(&gNmes[i].actor.pos, &gCamEye.pos) <= gViewFar * gViewFar + 40000 ||
            (gNmes[i].actor.kind == NME_SAMTEX && gNmes[i].sfx[0].handle != 0)) {
            nmeUpdate(i);
        } else if (gNmes[i].actor.model->root->nSub > 0) {
            for (j = 0; j < gNmes[i].actor.model->root->nSub; j++) {
                if (gNmes[i].actor.model->root->sub[j].spr != NULL) {
                    gNmes[i].actor.model->root->sub[j].spr->pos = gNmes[i].actor.pos;
                }
            }
        }
        gNmes[i].ai.flags &= ~NME_FLAG_HIT;
        gNmes[i].actor.flags &= ~ACTOR_FLAG_TOUCHED_BALL;
    }
}

/* One enemy's frame: the effect countdowns (nmeEffectEnd at zero), the actor,
 * the ball's hit (nmeHit), then the effect in force or the AI (nmeRunAi); a
 * dennis close under Glover picks him up; a dead enemy only counts down.
 * Written off gNmes[idx], as the ROM indexes it (notes/matching/nme.md). */
static void nmeUpdate(s32 idx) {
    s32 i;
    Vec3f v;
    f32 distXZ;
    f32 dy;

    if (gNmes[idx].actor.liveState != 0 && !(gNmes[idx].ai.flags & NME_FLAG_HELD)) {
        if (gNmes[idx].actor.kind == NME_CANNON) {
            if (((gNmes[idx].actor.spin.w > 0.0f) ? gNmes[idx].actor.spin.w : -gNmes[idx].actor.spin.w) <= 0.05) {
                gNmes[idx].ai.effectTime[NME_EFFECT_STUN] = 1;
                gNmes[idx].ai.program = gNmes[idx].ai.normal;
                nmeSetStep(&gNmes[idx], 0, 1);
            }
        }
        for (i = 0; i < 3; i++) {
            if (gNmes[idx].ai.effectTime[i] > 0) {
                gNmes[idx].ai.effectTime[i]--;
                if (gNmes[idx].ai.effectTime[i] == 0) {
                    nmeEffectEnd(&gNmes[idx], i);
                }
            }
        }
        if (gBallState.holder == &gNmes[idx]) {
            gBallState.holderRot = gNmes[idx].actor.rot;
        }
        actorUpdate(&gNmes[idx].actor);
        if ((gNmes[idx].ai.flags & NME_FLAG_BALL_HITS) && (gNmes[idx].actor.flags & ACTOR_FLAG_TOUCHED_BALL)) {
            if (gBallState.kind == BALL_KIND_BOWLING) {
                if (gBall.speed > 5.0f) {
                    if (gBall.owner == NULL || (gPlayer.letGoFrames != 0 && gPlayerStats[PSTAT_HURT_FRAMES] == 0)) {
                        nmeHit(&gNmes[idx]);
                    }
                }
            }
        }
        if (gNmes[idx].actor.liveState != 0) {
            if (gNmes[idx].ai.effectTime[NME_EFFECT_SHRINK] != 0) {
                nmeShrinkRibbons(&gNmes[idx]);
            } else if (gNmes[idx].ai.effectTime[NME_EFFECT_STUN] == 0) {
                if (gNmes[idx].ai.effectTime[NME_EFFECT_FROG] == 0) {
                    nmeRunAi(&gNmes[idx]);
                } else {
                    nmeUpdateFrogged(&gNmes[idx]);
                }
            } else {
                vecXZCopy(&v, &gNmes[idx].actor.pos);
                v.y = gNmes[idx].actor.pos.y + gNmes[idx].actor.radius;
                if (gNmes[idx].actor.kind == NME_FRANKIE) {
                    v = gNmes[idx].actor.col->spheres[1].pos;
                    v.y += 20.0f;
                }
                nmeSpinParticles(&v);
            }
        } else {
            if (gNmes[idx].sfx[0].handle != 0) {
                sfxSlotStop(&gNmes[idx].sfx[0]);
            }
            if (gNmes[idx].sfx[1].handle != 0) {
                sfxSlotStop(&gNmes[idx].sfx[1]);
            }
        }
        if (gNmes[idx].actor.kind == NME_DENNIS && gPlayerActor.stats->state != PLAYER_STATE_LOCATE && !playerHoldsBall() &&
            gPlayerActor.stats->state != PLAYER_STATE_RIDE && gPlayerActor.stats->state != 9 &&
            gPlayerActor.stats->state != PLAYER_STATE_HURT && gPlayerActor.stats->state != PLAYER_STATE_POUND && gPlayer.otherGlove == 0) {
            distXZ = vecXZDist(&gPlayerActor.pos, &gNmes[idx].actor.pos);
            dy = gPlayerActor.pos.y - gNmes[idx].actor.pos.y;
            if (dy > 0.0f) {
                if (dy < 40.0f) {
                    if (distXZ < 20.0f) {
                        gPlayerActor.owner = (Actor *)&gNmes[idx];
                        gPlayer.releaseTimer = 0;
                        gPlayer.letGoFrames = 0;
                        playerSetState(PLAYER_STATE_RIDE);
                        animPlay(&gNmes[idx].actor, 5, 1, 0, 0.0f);
                        gNmes[idx].ai.effectTime[NME_EFFECT_STUN] = 0;
                    }
                }
            }
        }
    } else if (gNmes[idx].actor.stats->unk30 != 0) {
        gNmes[idx].actor.stats->unk30--;
    }
}

/* NME_EFFECT_FROG: the enemy shrinks, swaps its model for gNmeFrogModel (type
 * NME_NMEFROG) or back to its own, and grows back. nmeFreeModel is open-coded
 * in both swaps (notes/matching/nme.md). */
static void nmeUpdateFrogged(Nme *o) {
    s32 flags;

    nmeUpdateNmefrog(o);
    if (o->ai.flags & NME_FLAG_FROG) {
        if (o->ai.effectTime[NME_EFFECT_FROG] < 0x32) {
            o->actor.scale.x = o->actor.scale.x * 0.5;
            o->actor.scale.y = o->actor.scale.y * 0.5;
            o->actor.scale.z = o->actor.scale.z * 0.5;
            if (o->actor.scale.x <= 0.001) {
                actorUnlink(&o->actor);
                nmeFreeModel(&o->actor, NME_NMEFROG);
                objFind(&o->actor.model, crcString(gNmeModelNames[o->actor.kind]), gNmeModelNames[o->actor.kind], 1);
                o->ai.flags &= ~NME_FLAG_FROG;
                pclBurst(&o->actor.pos, 5, PCL_STAR);
                nmeChangeType(o, o->actor.kind);
                nmeSetStep(o, 0, 1);
                o->actor.anim->frame = 1.0f;
                o->actor.pos.y = o->actor.pos.y + (nmeHitTop(o) - gActBeh[58].sphereRadius);
            }
        } else if (o->actor.scale.x < gNmeTypes[58].scale - 0.001) {
            o->actor.scale.x = o->actor.scale.x + (gNmeTypes[58].scale - o->actor.scale.x) / 2.0f;
            o->actor.scale.y = o->actor.scale.x;
            o->actor.scale.z = o->actor.scale.x;
        } else {
            o->actor.scale.x = o->actor.scale.y = o->actor.scale.z = gNmeTypes[58].scale;
        }
    } else if (o->ai.effectTime[NME_EFFECT_FROG] < 0x32) {
        if (o->actor.scale.x < gNmeTypes[o->actor.kind].scale - 0.001) {
            o->actor.scale.x = o->actor.scale.x + (gNmeTypes[o->actor.kind].scale - o->actor.scale.x) / 2.0f;
            o->actor.scale.y = o->actor.scale.x;
            o->actor.scale.z = o->actor.scale.x;
        } else {
            o->actor.scale.x = o->actor.scale.y = o->actor.scale.z = gNmeTypes[o->actor.kind].scale;
            o->ai.effectTime[NME_EFFECT_FROG] = 1;
        }
    } else {
        o->actor.scale.x = o->actor.scale.x * 0.5;
        o->actor.scale.y = o->actor.scale.y * 0.5;
        o->actor.scale.z = o->actor.scale.z * 0.5;
        if (o->actor.scale.x <= 0.001) {
            actorUnlink(&o->actor);
            nmeFreeModel(&o->actor, o->actor.kind);
            o->actor.model = gNmeFrogModel;
            if (gGameState[0].level != LEVEL_PIRATES_BOSS) {
                screenFadeSet(0, 0xC8, 0, 0xFA, -0x1E);
            }
            flags = o->ai.flags;
            nmeChangeType(o, NME_NMEFROG);
            o->ai.flags |= NME_FLAG_FROG;
            pclBurst(&o->actor.pos, 5, PCL_STAR);
            if (flags & NME_FLAG_HAS_GARIB) {
                o->ai.flags |= NME_FLAG_HAS_GARIB;
            }
            if (flags & NME_FLAG_GARIB_DROPPED) {
                o->ai.flags |= NME_FLAG_GARIB_DROPPED;
            }
            if (gBallState.holder == o) {
                nmeReleaseBall();
            }
            if (gPlayer.ridden == (Actor *)o) {
                nmeReleaseGlover();
            }
            if (gGameState[0].level == LEVEL_PIRATES_BOSS) {
                o->ai.unk188 = o->actor.stats->enemyIndex;
            } else {
                o->ai.unk188 = 0;
            }
            o->actor.rot.x = o->actor.targetRot.x = o->actor.rot.z = o->actor.targetRot.z = 0.0f;
            o->actor.stats->squash.f = 0.0f;
            animPlay(&o->actor, 5, 0, 0, 0.0f);
        }
    }
}

/* The chain stores right to left, so the ROM's 0xC4,0xC0,0xBC order comes
 * from naming unkBC leftmost. */
void nmeChangeType(Nme *o, s32 type) {
    o->actor.beh = &gActBeh[type];
    nmeUniqueModel(&o->actor, type);
    animReset(&o->actor);
    actorLink(&o->actor);
    o->actor.scale.x = o->actor.scale.y = o->actor.scale.z = 0.0f;
    nmeLoadType(o, type);
}

/* An enemy dies: its points, a garib if it carries one (into gNmeGaribGroup,
 * made on first use), the ball let go, liveState = 2, and the type's death
 * effects. The switch's blocks and fall-through are in the ROM's order
 * (notes/matching/nme.md). */
void nmeKill(Nme *o) {
    Vec3f v;
    void *plat;
    s32 i;
    Garib *g;
    Pcl *pc;
    Bullet *bomb;

    scoreAdd(gNmeTypes[o->actor.kind].points);
    o->ai.flags &= ~NME_FLAG_CAPTURED;
    if (o->sfx[0].handle != 0) {
        sfxSlotStop(&o->sfx[0]);
    }
    if (o->sfx[1].handle != 0) {
        sfxSlotStop(&o->sfx[1]);
    }
    if ((o->ai.flags & (NME_FLAG_HAS_GARIB | NME_FLAG_GARIB_DROPPED)) == NME_FLAG_HAS_GARIB) {
        o->ai.flags |= NME_FLAG_GARIB_DROPPED;
        if (gNmeGaribGroup == NULL) {
            gNmeGaribGroup = jalloc(sizeof(GaribGp), 1, "GaribGroup");
            garibGpAdd(gNmeGaribGroup);
            garibRingInit(&gNmeGaribGroup->list);
            gNmeGaribGroup->unkD1 = 1;
            gNmeGaribGroup->centre = o->actor.pos;
            gNmeGaribGroup->radius = 30000.0f;
        }
        gNmeGaribGroup->held = 0;
        g = jalloc(sizeof(Garib), 1, "Garib");
        garibGpAddGarib(gNmeGaribGroup, g);
        vecXZCopy(&g->spr.pos, &o->actor.pos);
        g->spr.pos.y = o->actor.pos.y + 3.0f;
        g->unk0F = 0;
        g->height = findFloor(&g->spr.pos, &g->plane, &plat, NULL);
        g->state = 0xC;
        g->sizeTarget = g->size = 1.0f;
        if (gCheatsOn & CHEAT_BIT(CHEAT_MAD_GARIBS)) {
            sprAnimStart(&g->spr, &gGaribSprites[3], 0);
        } else {
            sprAnimStart(&g->spr, &gGaribSprites[g->kind], 0);
        }
        g->spr.flags = 0x20;
        g->spr.r = 0xFF;
        g->spr.g = 0xFF;
        g->spr.b = 0xFF;
        g->spr.offsetX = -g->spr.pic->width / 2;
        g->spr.offsetY = -g->spr.pic->height / 2;
        sprLink(&g->spr, NULL);
        g->fallSpeed = 12.0f;
    }
    if (gBall.owner == (Actor *)o) {
        ballRelease(5);
        gBall.flags |= ACTOR_FLAG_HIT_ACTORS | ACTOR_FLAG_HIT_WORLD;
    }
    o->actor.liveState = 2;
    if (o->ai.effectTime[NME_EFFECT_FROG] != 0) {
        pclBurst(&o->actor.pos, 5, PCL_STAR);
        sfxPlayAt(0x45, &o->actor.pos, 0x64, 0x80);
        return;
    }
    if (o->actor.kind >= NME_DIBBER) {
        pclSpawn(PCL_BSTAR, &o->actor.pos, &gVec3Zero, 0, 0);
    }
    pclBurst(&o->actor.pos, 5, PCL_STAR);
    switch (o->actor.kind) {
    case NME_EVILROBOT:
        musicPlay(gGameState[0].world * 4 + 0x20 + randInt(2));
        fgObjsFree();
        bomb = bulletNew(BULLET_BOMB);
        bomb->act.pos = o->actor.pos;
        bomb->act.orient = gQuatIdentity;
        bomb->act.timer = gBombBlastFrames;
        bulletLink(bomb);
        break;
    case NME_SPANK:
        musicPlay(gGameState[0].world * 4 + 0x20 + randInt(2));
        pclRingScaled(&o->actor.pos, 4, 0.0f, 5.0f);
        pclBurst(&o->actor.pos, 5, PCL_PHOTON);
        break;
    case NME_JOFF:
        pclRingScaled(&o->actor.pos, 4, 0.0f, 5.0f);
        break;
    case NME_BUGLE:
        sfxPlayAt(0x1B, &o->actor.pos, 0x64, 0x80);
    case NME_KIRK:
        if (o->actor.kind != NME_BUGLE) {
            musicPlay(gGameState[0].world * 4 + 0x20 + randInt(2));
        }
    case NME_CANCER:
        if (o->actor.kind != NME_BUGLE) {
            sfxPlayAt(0x45, &o->actor.pos, 0x64, 0x64);
        }
        gNmes[0].actor.stats->health--;
        gNmes[0].actor.stats->unk30 = 0x14;
    case NME_SAMTEX:
        for (i = 0; i < 10; i++) {
            v.x = randInt(0x15) - 10;
            v.z = randInt(0x15) - 10;
            v.y = randInt(10) + 5;
            pc = pclSpawn(PCL_PLAT, &o->actor.pos, &v, 0, 0);
            if (o->actor.kind == NME_SAMTEX && pc != NULL) {
                pc->spr.scaleX *= 2;
                pc->spr.scaleY *= 2;
                pc->spr.anim.desc.scaleStart *= 2;
                pc->spr.anim.desc.scaleEnd *= 2;
                pc->act.vel.x = pc->act.vel.x * 1.6;
                pc->act.vel.z = pc->act.vel.z * 1.6;
                pc->spr.r = 0xFF;
                pc->spr.g = 0;
                pc->spr.b = 0;
                pc->act.timer = 9;
                pc->life = 9;
                pc->spr.anim.life = 9;
                pc->spr.anim.desc.life = 9;
                pc->act.flags &= ~ACTOR_FLAG_GRAVITY;
                pc->act.damping = 1.0f;
            }
        }
        pclSpawn(PCL_POPA, &o->actor.pos, &gVec3Zero, 0, 0);
        pclSpawn(PCL_POPB, &o->actor.pos, &gVec3Zero, 0, 0);
        break;
    case NME_MALLET:
    case NME_LIONFISH:
    case NME_REGGIE:
    case NME_FUMBLE:
    case NME_DIBBER:
        sfxPlayAt(0x45, &o->actor.pos, 0x64, 0x80);
        break;
    }
}

/* The enemy holding the ball lets go: its attack ends, a babyspk gets back
 * up, its cooldown becomes at least 60, then ballRelease. */
void nmeReleaseBall(void) {
    Nme *o;

    if (gBallState.holder != NULL) {
        o = &gNmes[gBallState.holder->actor.stats->enemyIndex];
        if (o->ai.attackTime != 0) {
            nmeEndAttack(o);
            nmeSetStep(o, o->ai.step, 0);
        }
        if (o->actor.kind == NME_BABYSPK) {
            o->actor.anim->loop = 0;
            animClearQueue(&o->actor);
            o->ai.pause = 0x28;
            animPlay(&o->actor, 0xB, 0, 0, 0);
            animPlay(&o->actor, 6, 0, 1, 0);
            animPlay(&o->actor, 1, 0, 1, 0);
        }
        o->ai.cooldown = (o->ai.cooldown < 0x3C) ? 0x3C : o->ai.cooldown;
        ballRelease(1);
    }
}

void nmeReleaseGlover(void) {
    Nme *o = &gNmes[gPlayer.ridden->stats->enemyIndex];

    if (o->ai.attackTime != 0) {
        nmeEndAttack(o);
        nmeSetStep(o, o->ai.step, 0);
    }
    if (gPlayerActor.stats->state == PLAYER_STATE_RIDE || gPlayerActor.stats->state == 0x28) {
        playerLetGoRide();
    } else {
        playerRelease(1);
    }
}

/* The highest top of the enemy's hit spheres. Two locals for the three arms,
 * as the ROM's cross-jumped tails show (notes/matching/nme.md). */
static f32 nmeHitTop(Nme *o) {
    f32 best;
    f32 v;
    f32 w;
    s32 i;

    best = 0.0f;
    for (i = 0; i < o->actor.col->sphereCount; i++) {
        if (o->actor.col->spheres[i].flags & HIT_CENTRED) {
            v = o->actor.col->spheres[i].targetRadius;
            if (best < v) {
                best = v;
            }
        } else if (o->actor.col->spheres[i].flags & HIT_ABSOLUTE) {
            v = o->actor.pos.y - o->actor.col->spheres[i].pos.y + o->actor.col->spheres[i].targetRadius;
            if (best < v) {
                best = v;
            }
        } else {
            w = o->actor.col->spheres[i].targetRadius - o->actor.col->spheres[i].pos.y;
            if (best < w) {
                best = w;
            }
        }
    }
    return best;
}

/* The enemy's reaction to a hit, by type: NME_FLAG_HIT only, stunned
 * (NME_EFFECT_STUN for 100 frames) or killed. The shared tails are cc1's
 * cross-jumping. */
void nmeHit(Nme *o) {
    switch (o->actor.kind) {
    case NME_SUCKER:
        if (gBall.owner == (Actor *)o) {
            o->ai.flags |= NME_FLAG_HIT;
        } else {
            o->ai.effectTime[NME_EFFECT_STUN] = 0;
            nmeAddEffectTime(&o->actor, NME_EFFECT_STUN, 100);
        }
        break;
    case NME_FUMBLE:
        if (o->actor.col->onGround != 0) {
            o->ai.flags |= NME_FLAG_HIT;
        }
        break;
    case NME_CHUCK:
    case NME_BABYSPK:
        o->ai.flags |= NME_FLAG_HIT;
        break;
    case NME_DIBBER:
        nmeKill(o);
        break;
    default:
        if (o->actor.col->onGround != 0 || o->actor.kind == NME_THRICE) {
            if (o->actor.kind >= NME_BRUNDLE) {
                nmeKill(o);
            } else {
                o->ai.effectTime[NME_EFFECT_STUN] = 0;
                nmeAddEffectTime(&o->actor, NME_EFFECT_STUN, 100);
            }
        }
        break;
    }
}

/* One ribbon between two points in the base colour, each channel moved at
 * random within sNmeRibbonSpread and clamped. The ROM has it open-coded six
 * times. */
#define BOLT(from, to)                                                                        \
    r = sNmeRibbonR + randInt(sNmeRibbonSpread * 2 + 1) - sNmeRibbonSpread;                          \
    g = sNmeRibbonG + randInt(sNmeRibbonSpread * 2 + 1) - sNmeRibbonSpread;                          \
    b = sNmeRibbonB + randInt(sNmeRibbonSpread * 2 + 1) - sNmeRibbonSpread;                          \
    if (r < 0) {                                                                              \
        r = 0;                                                                                \
    }                                                                                         \
    if (r > 0xFF) {                                                                           \
        r = 0xFF;                                                                             \
    }                                                                                         \
    if (g < 0) {                                                                              \
        g = 0;                                                                                \
    }                                                                                         \
    if (g > 0xFF) {                                                                           \
        g = 0xFF;                                                                             \
    }                                                                                         \
    if (b < 0) {                                                                              \
        b = 0;                                                                                \
    }                                                                                         \
    if (b > 0xFF) {                                                                           \
        b = 0xFF;                                                                             \
    }                                                                                         \
    ribbonQueue(from, to, r, g, b, sNmeRibbonArg6, sNmeRibbonArg7, 6, sNmeRibbonArg9, sNmeRibbonArg10)

/* NME_EFFECT_SHRINK: the enemy and its hit spheres shrink each frame inside
 * six ribbons between points turning about it. The points are one array: the
 * ROM has them 12 bytes apart. */
static void nmeShrinkRibbons(Nme *o) {
    Vec3f p[6];
    s32 i;
    s32 r;
    s32 g;
    s32 b;

    o->actor.scale.x = o->actor.scale.x * 0.94;
    o->actor.scale.y = o->actor.scale.y * 0.94;
    o->actor.scale.z = o->actor.scale.z * 0.94;
    if (o->actor.shadow != NULL) {
        o->actor.shadow->size = o->actor.shadow->size * 0.94;
    }
    for (i = 0; i < o->actor.col->sphereCount; i++) {
        o->actor.col->spheres[i].targetRadius = o->actor.col->spheres[i].targetRadius * 0.96;
    }

    p[0].x = 0.0f;
    p[0].y = 0.0f;
    p[0].z = 1.0f;
    vec3RotateY(&p[0], &p[0], (f32)gModeFrames / 6.0);
    p[1] = p[0];
    p[0].x += o->actor.pos.x;
    p[0].y += o->actor.pos.y;
    p[0].z += o->actor.pos.z;
    p[1].x *= o->actor.radius * 1.5;
    p[1].y *= o->actor.radius * 1.5;
    p[1].z *= o->actor.radius * 1.5;
    p[1].x += o->actor.pos.x;
    p[1].y += o->actor.pos.y;
    p[1].z += o->actor.pos.z;
    BOLT(&p[1], &p[0]);

    p[2].x = 0.0f;
    p[2].y = 1.0f;
    p[2].z = 0.0f;
    vec3RotateAxis(&p[2], &p[2], (f32)gModeFrames / 4.0, AXIS_X);
    p[3] = p[2];
    p[2].x += o->actor.pos.x;
    p[2].y += o->actor.pos.y;
    p[2].z += o->actor.pos.z;
    p[3].x *= o->actor.radius * 1.5;
    p[3].y *= o->actor.radius * 1.5;
    p[3].z *= o->actor.radius * 1.5;
    p[3].x += o->actor.pos.x;
    p[3].y += o->actor.pos.y;
    p[3].z += o->actor.pos.z;
    BOLT(&p[3], &p[2]);

    p[4].x = 1.0f;
    p[4].y = 0.0f;
    p[4].z = 0.0f;
    vec3RotateAxis(&p[4], &p[4], (f32)gModeFrames / 5.0, AXIS_Z);
    p[5] = p[4];
    p[4].x += o->actor.pos.x;
    p[4].y += o->actor.pos.y;
    p[4].z += o->actor.pos.z;
    p[5].x *= o->actor.radius * 1.5;
    p[5].y *= o->actor.radius * 1.5;
    p[5].z *= o->actor.radius * 1.5;
    p[5].x += o->actor.pos.x;
    p[5].y += o->actor.pos.y;
    p[5].z += o->actor.pos.z;
    BOLT(&p[5], &p[4]);

    BOLT(&p[5], &p[3]);
    BOLT(&p[3], &p[1]);
    BOLT(&p[5], &p[1]);
}

/* Two particles of kind 0x13 either side of `pos`, 15 units out, the pair
 * turning with the frame counter (a third of a radian a frame) and bobbing
 * in opposite phase.  The angle is float-then-double: the ROM converts the
 * counter with cvt.s.w and only then widens it for the divide. */
void nmeSpinParticles(Vec3f *pos) {
    Vec3f v;

    v.x = 0.0f;
    v.z = 15.0f;
    v.y = sineWave(sNmeSpinPeriod, gModeFrames, 0) * 5.0f;
    vec3RotateY(&v, &v, (f32)gModeFrames / 3.0);
    v.x += pos->x;
    v.y += pos->y;
    v.z += pos->z;
    pclSpawn(PCL_STAR, &v, &gVec3Zero, 0, 0);
    v.x = 0.0f;
    v.z = -15.0f;
    v.y = -sineWave(sNmeSpinPeriod, gModeFrames, 0) * 5.0f;
    vec3RotateY(&v, &v, (f32)gModeFrames / 3.0);
    v.x += pos->x;
    v.y += pos->y;
    v.z += pos->z;
    pclSpawn(PCL_STAR, &v, &gVec3Zero, 0, 0);
}
