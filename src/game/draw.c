/*
 * Actors' models and the draw pass. actorAllocParts gives an actor its
 * optional sub-records ("ActBeh%d", "ActCol%d", "Act_Anim", "Act_Shad",
 * "Act_Stats"); actorLoadModel binds a model from the object banks;
 * loadCommonModels loads the models every level uses. Every frame
 * buildStatMtx bakes the matrices of static actors, and drawScene ("NEAR")
 * draws the actor lists in passes (opaque, translucent, the third pass with
 * the shadows, footprints and ribbons, the overlay list) through actorDraw,
 * which animates the model (animStep) and draws its node tree
 * (mdlDrawNode: key tracks, matrices, display lists or meshes). meshWaveUv
 * and meshScrollUv animate a mesh's texture coordinates.
 *
 * Main records: MdlNode, ActSkel, ActCol, ActShad (include/draw.h).
 * Object boundaries, rodata ownership and measurements: notes/matching/draw.md.
 */
#include "common.h"
#include "types.h"
#include "PR/gbi.h"
#include "PR/os.h"
#include "actor.h"
#include "anim.h"
#include "ball.h"
#include "bullet.h"
#include "camera.h"
#include "crc.h"
#include "debug.h"
#include "draw.h"
#include "game.h"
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
#include "prof.h"
#include "records.h"
#include "screen.h"
#include "shadow.h"
#include "sound.h"
#include "texbank.h"
#include "text.h"
#include "wind.h"
#include "worldobj.h"

/* This object's .data, in the ROM's order. Pieces nothing references are
 * marked UNKNOWN; each is the smallest declaration that keeps the next
 * address. */
static s32 gActColCount = 0;
static s32 gActBehCount = 0;
s32 D_801EC818 = 0;
/* UNKNOWN: 0x44 zero bytes. */
static s32 D_801EC81C[17] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };
s32 gFgObjCount = 0;
/* UNKNOWN: two zero bytes; the u8 behind them would otherwise sit at
 * 0x801EC864. */
static s16 D_801EC864 = 0;
static u8 D_801EC866 = 0;
static s32 gMdlDepth = 0;
s32 gFrameMtxCount = 0;
static s32 gMtxLoadDepth = 0;
/* UNKNOWN: a zero word. */
static s32 D_801EC874 = 0;
s16 gDrawAlpha = 0x8F;
static s16 gDrawActorAlpha = 0;
static u8 D_801EC87C = 0;
/* UNKNOWN: two display lists nothing references by name, the first for a
 * fogged and the second for a plain shaded opaque surface, as words
 * (lib/libultra/include/PR/gbi.h has no gs* macros). */
static Gfx D_801EC880[6] = {
    { G_RDPPIPESYNC << 24, 0x00000000 }, /* gsDPPipeSync() */
    { (G_SETOTHERMODE_H << 24) | 0x001402, G_CYC_2CYCLE }, /* gsDPSetCycleType(G_CYC_2CYCLE) */
    { G_SETGEOMETRYMODE << 24, G_ZBUFFER | G_SHADE | G_SHADING_SMOOTH | G_CULL_BACK | G_FOG }, /* gsSPSetGeometryMode(G_ZBUFFER | G_SHADE | G_SHADING_SMOOTH | G_CULL_BACK | G_FOG) */
    { (G_SETOTHERMODE_L << 24) | 0x00031D, 0xC8112078 }, /* gsDPSetRenderMode(G_RM_FOG_SHADE_A, G_RM_AA_ZB_OPA_SURF2) */
    { (G_SETCOMBINE << 24) | 0xFFFE04, 0xFFFCF9FC }, /* G_SETCOMBINE */
    { G_ENDDL << 24, 0x00000000 }, /* gsSPEndDisplayList() */
};
static Gfx D_801EC8B0[6] = {
    { G_RDPPIPESYNC << 24, 0x00000000 }, /* gsDPPipeSync() */
    { (G_SETOTHERMODE_H << 24) | 0x001402, G_CYC_1CYCLE }, /* gsDPSetCycleType(G_CYC_1CYCLE) */
    { G_SETGEOMETRYMODE << 24, G_ZBUFFER | G_SHADE | G_SHADING_SMOOTH | G_CULL_BACK }, /* gsSPSetGeometryMode(G_ZBUFFER | G_SHADE | G_SHADING_SMOOTH | G_CULL_BACK) */
    { (G_SETOTHERMODE_L << 24) | 0x00031D, 0x00552078 }, /* gsDPSetRenderMode(G_RM_AA_ZB_OPA_SURF, G_RM_AA_ZB_OPA_SURF2) */
    { (G_SETCOMBINE << 24) | 0x127E24, 0xFF33F9FF }, /* G_SETCOMBINE */
    { G_ENDDL << 24, 0x00000000 }, /* gsSPEndDisplayList() */
};
/* UNKNOWN: a zero word. */
static s32 D_801EC8E0 = 0;
static u8 gDrawStateDirty = 1;
static f32 D_801EC8E8 = 1.0f;
static f32 D_801EC8EC = 0.5f;
static s32 D_801EC8F0 = 0;

/* run 20 opens with this pair; this object owns the run, so its float
 * constants are plain literals (notes/matching/draw.md) */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* The flags word at MdlNode+0x30 is tested both as a full word (& 0x82) and as
 * its high half (& 8, & 0x80): the ROM uses lw for one and lhu for the
 * other, which is what the union spells. */
typedef struct Anim {
    /* 0x00 */ u8   pad00[0x10];
    /* 0x10 */ s16  nPos;
    /* 0x12 */ s16  nRot;
    /* 0x14 */ u8   pad14[0xC];
    /* 0x20 */ MdlKey *pos;
    /* 0x24 */ MdlKey *rot;
} Anim;

typedef struct Elem {
    /* 0x000 */ s16 unk00;
    /* 0x002 */ u8  pad02[0x2FE];
} Elem;

/* The relocatable object the loader walks in func_801425D0: an s32 byte size
 * followed by the node itself, so the next object starts `size` bytes on.
 * RelocNode is MdlNode (include/draw.h) as the loader sees it before its pointers
 * are fixed up: every pointer an offset, a u32. */
typedef struct RelocNode {
    /* 0x00 */ u8   pad00[0x0C];
    /* 0x0C */ u8   unk0C;
    /* 0x0D */ u8   pad0D[0x7];
    /* 0x14 */ u32  unk14;
    /* 0x18 */ u32  pad18;
    /* 0x1C */ u32  unk1C;
    /* 0x20 */ u32  unk20;
    /* 0x24 */ u32  unk24;
    /* 0x28 */ u8   pad28[0xA];
    /* 0x32 */ s16  unk32;
    /* 0x34 */ struct RelocNode *unk34;
    /* 0x38 */ struct RelocNode *unk38;
} RelocNode;

typedef struct RelocNodeSub {
    /* 0x00 */ u32 unk00;
    /* 0x04 */ u32 unk04;
    /* 0x08 */ u32 unk08;
} RelocNodeSub;

typedef struct Chunk {
    /* 0x00 */ s32  size;
    /* 0x04 */ RelocNode node;
} Chunk;

/* Three globals that have to be one struct, not three scalars. As separate
 * scalars gcc 2.7 proves the loads cannot alias the neighbouring struct
 * stores and hoists them; as struct members MEM_IN_STRUCT_P pins them where
 * the ROM has them. The same rule applies to the fog block below. */
typedef struct Vec3fG {
    /* 0x00 */ f32 unk00;
    /* 0x04 */ f32 unk04;
    /* 0x08 */ f32 unk08;
} Vec3fG;

extern Chunk  *D_80269F68;
extern RelocNode   *D_8026A140;

extern u8      D_8028F914[];
/* D_80269F80, D_80269F84 and D_8026A054 are this object's fields at +0x10,
 * +0x14 and +0xE4. The target's `addiu $v0,$v0,-0xE4` is cc1's related-value
 * CSE, which only fires when the addresses share one symbol. */
extern u8      gMicrocodeDefault;
extern u8      D_801EC7E4;
extern u8      gVtxBufs[];
extern u8     *gVtxHead;
extern Gfx    *gDisplayListHead;
extern s32     D_80289310;
extern Elem    D_8029999C[];
extern Vec3fG  gDrawScale;
extern Mtx    *gDrawStatMtx;
extern u8      gDrawUseStatMtx;
extern u8      D_80290374[];
extern Vec3fG  gMdlScale[];
extern Actor  *gDrawActor;

extern void func_801C61A0(f32 *m, f32 x, f32 y, f32 z);
extern void func_801C5F20(f32 *m, f32 x, f32 y, f32 z);
extern void quatToMtx(Quat *q, f32 *m);
extern void func_801C5580(f32 *d, f32 *a, f32 *b);
/* Variadic, as every other TU declares it: loadCommonModels calls it with two
 * arguments. Checked: the cc1 -O2 -G0 output for the rest of this file is
 * byte-identical under this prototype, so actorAllocParts is unaffected. */
extern s32  sprintf(void *buf, void *fmt, ...);
extern void quatSlerp(MdlKey *a, MdlKey *b, f32 t, Quat *out);
extern void func_801C5B90(f32 *m, f32 a, f32 x, f32 y, f32 z);
extern void mtxToQuat(f32 *m, u8 *name);
extern int  abs(int x);

/* Forward declarations for functions defined in this file,
 * generated from the definitions so they cannot drift. */
static s32 func_801425D0(RelocNode **pp, s16 arg);
static void mdlDrawNode(MdlNode *m, f32 t, s16 c, s16 d);
void func_80145298(Anim *o, f32 t, s16 lo, s16 hi, f32 dt);
static s32 actorInRange(Actor *a);

/* Relocation pass over one freshly DMA'd object and its two children.
 * D_80269F68 is the bump pointer into the staging buffer and the base every
 * stored offset is fixed up by; it advances past this object before the
 * recursion. Nothing calls it. (The spellings: notes/matching/draw.md.) */
static s32 func_801425D0(RelocNode **pp, s16 arg) {
    Chunk *c;
    s32 size;
    u32 base;

    c = D_80269F68;
    size = c->size;
    D_8026A140 = &c->node;
    *pp = &c->node;
    if (c->node.unk0C != 0) {
        return 0;
    }
    c->node.unk32 = arg;
    base = (u32)D_80269F68;
    (*pp)->unk14 = base + (*pp)->unk14;
    (*pp)->unk1C = base + (*pp)->unk1C;
    (*pp)->unk20 = base + (*pp)->unk20;
    (*pp)->unk24 = base + (*pp)->unk24;
    ((RelocNodeSub *)(*pp)->unk14)->unk04 = base + ((RelocNodeSub *)(*pp)->unk14)->unk04;
    ((RelocNodeSub *)(*pp)->unk14)->unk08 = base + ((RelocNodeSub *)(*pp)->unk14)->unk08;
    D_80269F68 = (Chunk *)(base + size);
    if ((*pp)->unk34 != NULL) {
        func_801425D0(&(*pp)->unk34, arg);
    }
    if ((*pp)->unk38 != NULL) {
        func_801425D0(&(*pp)->unk38, arg);
    }
    (*pp)->unk0C = 1;
    return size;
}

/* Attach an actor's optional sub-objects, one per flag bit. Each allocation
 * names itself: the "%d" ones format a running counter into a stack buffer
 * first, so gActBehCount and gActColCount are post-incremented in the call.
 *
 * Which stores are chained decides the register allocation. unkBC/unkC0/unkC4
 * and unk0C/unk0D are chained so each keeps one base register; the rest are
 * separate statements, and the ROM reloads the base for each one. */
void actorAllocParts(Actor *actor, s32 flags) {
    char buf[0x18];
    s32 i;

    actor->scale.x = actor->scale.y = actor->scale.z = 1.0f;
    if (flags & ACTOR_PART_BEH) {
        sprintf(buf, "ActBeh%d", gActBehCount++);
        actor->beh = jalloc(sizeof(ActBeh), 1, buf);
        actor->beh->unk2C = 2.5f;
    }
    if (flags & ACTOR_PART_COL) {
        sprintf(buf, "ActCol%d", gActColCount++);
        actor->col = jalloc(sizeof(ActCol), 1, buf);
        actor->col->sphereCount = 1;
        actor->col->spheres[0].flags = HIT_CENTRED;
        for (i = 0; i < 4; i++) {
            actor->col->planes[i] = 0;
            actor->col->contactFrames[i] = 0;
        }
    }
    if (flags & ACTOR_PART_ANIM) {
        if (actor->model != 0 && actor->model->anim != 0) {
            actor->anim = jalloc(sizeof(ActAnim), 1, "Act_Anim");
            animReset(actor);
        }
    }
    if (flags & ACTOR_PART_SHADOW) {
        actor->shadow = jalloc(sizeof(ActShad), 1, "Act_Shad");
        actor->shadow->quad = gShadQuad;
        actor->shadow->alpha = actor->shadow->alphaTo = 0xFF;
        actor->shadow->alphaStep = 0xA;
    }
    if (flags & ACTOR_PART_STATS) {
        actor->stats = jalloc(sizeof(ActStats), 1, "Act_Stats");
        actor->stats->enemyIndex = -1;
        actor->stats->squash.i = 0;
        actor->stats->stretchXZ = 1.0f;
        actor->stats->stretchY = 1.0f;
    }
    actor->unk22 = 1;
    actor->alpha = 0x64;
}

/* Load a model by name into an actor and place it. The chained assignment on
 * unkBC/unkC0/unkC4 is required: it emits the stores in C4, C0, BC order off
 * one register, which three separate statements do not. */
void actorLoadModel(Actor *actor, u8 *name, f32 x, f32 y, f32 z, s32 arg5) {
    objFind(&actor->model, crcString(name), name, 1);
    if (actor->model != NULL) {
        actorAllocParts(actor, arg5);
        actor->pos.x = x;
        actor->pos.y = y;
        actor->pos.z = z;
        actor->scale.x = actor->scale.y = actor->scale.z = 1.0f;
        actor->orient = gQuatIdentity;
    }
}

/* Loads the models every level uses: Glover (or the robot or the hoop, by
 * level), the ball and the actors that share its model, the plasters, the
 * debris models and every bullet kind's model. (Measurements and the
 * literals' placement: notes/matching/draw.md.) */

static __inline void loadModel(Actor *a, u8 *name) {
    s32 handle;

    handle = crcString(name);
    objFind(&a->model, handle, name, 1);
}

void loadCommonModels(void) {
    u8 buf[0x10];
    Actor *p;
    s32 i;
    s32 handle;
    s8 type;

    p = &gPlayerActor;
    p->next = 0;
    p->flags |= ACTOR_FLAG_NO_PLANES;
    type = gGameState[0].level;
    if (type == LEVEL_SPACE_BOSS_2) {
        loadModel(p, "robot.ndo");
        if (p->model != NULL) {
            actorAllocParts(p, -1);
            p->pos.x = 0.0f;
            p->pos.y = 0.0f;
            p->pos.z = 0.0f;
            p->scale.x = p->scale.y = p->scale.z = 1.0f;
            p->orient = gQuatIdentity;
        }
        p->scale.x = p->scale.y = p->scale.z = 0.5f;
        nmeUniqueModel(p, 0x26);
    } else {
        if (type >= LEVEL_FLYTHRU && type <= LEVEL_FLYTHRU2) {
            loadModel(p, "hoop.ndo");
            if (p->model != NULL) {
                actorAllocParts(p, -1);
                p->pos.x = 0.0f;
                p->pos.y = 0.0f;
                p->pos.z = 0.0f;
                p->scale.x = p->scale.y = p->scale.z = 1.0f;
                p->orient = gQuatIdentity;
            }
        } else {
            loadModel(p, "goodglov.ndo");
            if (p->model != NULL) {
                actorAllocParts(p, -1);
                p->pos.x = 0.0f;
                p->pos.y = 0.0f;
                p->pos.z = 0.0f;
                p->scale.x = p->scale.y = p->scale.z = 1.0f;
                p->orient = gQuatIdentity;
            }
        }
        p->scale.x = p->scale.y = p->scale.z = 0.05f;
    }
    actorLink(p);

    p = &gBall;
    p->next = 0;
    p->flags |= ACTOR_FLAG_NO_PLANES;
    loadModel(p, "gball.ndo");
    if (p->model != NULL) {
        actorAllocParts(p, ACTOR_PART_COL | ACTOR_PART_SHADOW | ACTOR_PART_STATS);
        p->pos.x = 0.0f;
        p->pos.y = 0.0f;
        p->pos.z = 0.0f;
        p->scale.x = p->scale.y = p->scale.z = 1.0f;
        p->orient = gQuatIdentity;
    }
    actorLink(p);                              /* 0x80142D04 jal, a0=s0 in slot */
    /* 0x80142D2C lwc1 $f0,0.05 (pool 607C) ; 0x80142D3C/44/4C swc1 to
     * F978+C4,C0,BC via $at.  Chained (C4,C0,BC store order) as everywhere in
     * this TU.  This literal is NOT loop-invariant code: it is generated here,
     * below the a0/a1 setup sched1 hoists over it only because 988/990 (the
     * loop-1 invariants) carry higher LUIDs -- see header. */
    p->scale.x = p->scale.y = p->scale.z = 0.05f;

    sprintf(buf, "crystalball.ndo");
    handle = crcString(buf);
    objFind(&D_8029F5CC, handle, buf, 0);
    sprintf(buf, "ballbit.ndo");
    handle = crcString(buf);
    objFind(&D_8029FA60, handle, buf, 0);
    sprintf(buf, "snowbit.ndo");
    handle = crcString(buf);
    objFind(&D_8029F460, handle, buf, 0);
    sprintf(buf, "boulderbit.ndo");
    handle = crcString(buf);
    objFind(&D_8029F43C, handle, buf, 0);
    sprintf(buf, "frag.ndo");
    handle = crcString(buf);
    objFind(&D_8029F970, handle, buf, 0);
    sprintf(buf, "explosion.ndo");
    handle = crcString(buf);
    objFind(&D_8029F0F0, handle, buf, 0);
    sprintf(buf, "nmefrog.ndo");
    handle = crcString(buf);
    objFind(&gNmeFrogModel, handle, buf, 0);

    for (i = 0; i < 3; i++) {
        p = &D_80297940[i];
        p->next = 0;
        p->flags |= ACTOR_FLAG_NO_PLANES;
        loadModel(p, "gball.ndo");
        if (p->model != NULL) {
            actorAllocParts(p, 0);
            p->pos.x = 0.0f;
            p->pos.y = 0.0f;
            p->pos.z = 0.0f;
            /* a literal inside the loop: notes/matching/draw.md */
            p->scale.x = p->scale.y = p->scale.z = 1.0f;
            p->orient = gQuatIdentity;
        }
        /* 0x80142F20-28 swc1 $f20 (1/45 = 0x3CB60B61, pool 6078); hoisted the
         * same way, lands at 0x80142D24 right after the 1.0. */
        p->scale.x = p->scale.y = p->scale.z = 0.022222222f;
    }

    for (i = 0; i < 4; i++) {
        p = &gBallHitMarks[i];
        p->next = 0;
        p->flags |= ACTOR_FLAG_NO_PLANES;
        loadModel(p, "plaster.ndo");
        if (p->model != NULL) {
            actorAllocParts(p, ACTOR_PART_STATS);
            p->pos.x = 0.0f;
            p->pos.y = 0.0f;
            p->pos.z = 0.0f;
            p->scale.x = p->scale.y = p->scale.z = 1.0f;
            p->orient = gQuatIdentity;
        }
        p->scale.x = p->scale.y = p->scale.z = 0.05f;
    }

    for (i = 0; i < 30; i++) {
        if (gBulletKinds[i].count == 0) {
            handle = crcString(gBulletKinds[i].modelName);
            objFind(&gBulletKinds[i].model, handle, gBulletKinds[i].modelName, 0);
        }
    }
}

/* The matrix stack of src/game/maths.c (its MtxStack, private to that
 * file; the layout is argued there). This file needs the current matrix,
 * the member at +0x504, which the disassembly labels D_80284D74. */


extern void mtxStackCopyTop(void);
extern void guMtxF2L(f32 mf[4][4], void *m);

/* Gives every actor of kind 0x3C in the gActors list a baked matrix:
 * statMtx is (re)allocated as a "statMtx" Mtx and filled with
 * translate * rotate * scale, built on the matrix stack and converted to
 * fixed point. Every other actor's statMtx is cleared. actorDraw builds
 * no transform for an actor that has one (while D_801EC87C is 0).
 *
 * (The `continue` in the else arm is the ROM's: notes/matching/draw.md.) */
void buildStatMtx(void) {
    f32 m0[16];
    f32 m1[16];
    f32 m2[16];
    ActorList *l;
    Actor *p;

    l = &gActors;
    for (p = l->sentinel.next; p != &gActors.sentinel; p = p->next) {
        if (p->kind == ACTOR_KIND_LAND) {
            if (p->model != NULL) {
                jfree((void **)&p->statMtx);
            }
            p->statMtx = jalloc(sizeof(Mtx), 1, "statMtx");
        } else {
            p->statMtx = NULL;
            continue;
        }
        func_801C61A0(m2, p->pos.x, p->pos.y, p->pos.z);
        mtxStackPush(m2);
        quatToMtx(&p->orient, m0);
        mtxStackPush(m0);
        func_801C5F20(m1, p->scale.x, p->scale.y, p->scale.z);
        mtxStackPush(m1);
        mtxStackCopyTop();
        guMtxF2L(gMtxStack.cur.m, p->statMtx);
        mtxStackPop();
        mtxStackPop();
        mtxStackPop();
    }
}

/* The frame's render-pass driver: opaque list, the 120-slot object array and
 * the wrapped list, then the same three again for the translucent pass, then
 * the reflection pass, then the sorted list. Emits the fog colour and
 * fog-position commands around the first pass and closes with a pipe sync and
 * a cycle-type SETOTHERMODE_H.
 *
 * (A Gfx * local per site and the list walks' form: notes/matching/draw.md.) */
void drawScene(void) {
    Actor *q;
    Actor *p;
    Bullet *w;
    Gfx *g;
    Gfx *g2;
    Gfx *g3;
    ActorList *l2;
    BulletList *lw;
    MdlNode *m;
    u16 fl;
    void *sp;
    s32 i;
    s32 d;

    profStart(PROF_NEAR, "NEAR");
    if (gBallState.hits != 0) {
        ballPlaceHitMarks();
    }
    D_80269F70.count = 0;
    D_80269F70.sentinel.sortPrev = &D_80269F70.sentinel;
    D_80269F70.sentinel.sortNext = &D_80269F70.sentinel;
    l2 = &gActors;
    for (p = l2->sentinel.next; p != &gActors.sentinel; p = p->next) {
        p->eyeDistSq = vec3DistSq(&p->pos, D_8028F914);
        actorSortInsert(p);
    }
    profStop(PROF_NEAR);
    gFrameMtxCount = 0;
    gRenderZBuffer = 1;
    D_801EC866 = 0;
    gVtxHead = gVtxBufs + gFrameIndex * 12800;
    profStart(PROF_NEAR, "NEAR");
    gMicrocode = gMicrocodeDefault;
    gfxInitState();
    gfxSetRenderMode();
    gfxSetupView();
    gfxLoadModelIdentity();
    if (gFog.enable != 0) {
        g = gDisplayListHead++;
        g->w0 = G_SETFOGCOLOR << 24;
        g->w1 = ((u32)gFog.r << 24) | ((u32)gFog.g << 16) | ((u32)gFog.b << 8) | 0xFF;
        g2 = gDisplayListHead++;
        g2->w0 = (G_MOVEWORD << 24) | 0x000008;
        d = gFog.max - gFog.min;
        g2->w1 = ((128000 / d) << 16) | (((500 - gFog.min) * 256 / d) & 0xFFFF);
    }
    for (q = D_80269F70.sentinel.sortNext; q != &D_80269F70.sentinel; q = q->sortNext) {
        m = q->model->root;
        if ((m->flags.w & (MDL_FLAG_TRANSLUCENT | MDL_FLAG_PASS3)) == 0) {
            if ((m->flags.h.h32 & MDL_FLAG_UNLIT) == 0) {
                lightsEmit(q);
            }
            actorDraw(q);
        }
    }
    for (i = 0; i < 120; i++) {
        if (gPcls[i].inUse != 0 && gPcls[i].act.model != 0) {
            lightsEmit(&gPcls[i].act);
            actorDraw(&gPcls[i].act);
        }
    }
    lw = &gBullets;
    for (w = lw->sentinel.prev; w != &gBullets.sentinel; w = w->prev) {
        if (w->act.model != 0 && (w->act.model->root->flags.h.h32 & MDL_FLAG_TRANSLUCENT) == 0) {
            lightsEmit(&w->act);
            actorDraw(&w->act);
        }
    }
    if (D_80289310 != 0) {
        sp = sprDrawList();
        gMicrocode = gMicrocodeDefault;
        g3 = gDisplayListHead++;
        g3->w0 = G_RDPPIPESYNC << 24;
        g3->w1 = 0;
        gfxInitState();
        gfxSetRenderMode();
        gfxSetupView();
        gfxLoadModelIdentity();
    }
    for (q = D_80269F70.sentinel.sortPrev; q != &D_80269F70.sentinel; q = q->sortPrev) {
        m = q->model->root;
        if ((m->flags.w & (MDL_FLAG_TRANSLUCENT | MDL_FLAG_PASS3)) == MDL_FLAG_TRANSLUCENT) {
            if ((m->flags.h.h32 & MDL_FLAG_UNLIT) == 0) {
                lightsEmit(q);
            }
            actorDraw(q);
        }
    }
    lw = &gBullets;
    for (w = lw->sentinel.prev; w != &gBullets.sentinel; w = w->prev) {
        if (w->act.model != 0 && (w->act.model->root->flags.h.h32 & MDL_FLAG_TRANSLUCENT) != 0) {
            lightsEmit(&w->act);
            actorDraw(&w->act);
        }
    }
    if (D_80289310 != 0) {
        sprDrawListFrom(sp);
    }
    if (gGameState[0].mode >= GAME_MODE_LEVEL && gGameState[0].mode <= GAME_MODE_CUTSCENE) {
        drawResetState();
        D_801EC7E4 = 1;
        for (q = D_80269F70.sentinel.sortNext; q != &D_80269F70.sentinel; q = q->sortNext) {
            fl = q->model->root->flags.h.h32;
            if ((fl & MDL_FLAG_PASS3) != 0) {
                if ((fl & MDL_FLAG_UNLIT) == 0) {
                    lightsEmit(q);
                }
                drawSetTranslucent(q->alpha);
                actorDraw(q);
            }
        }
        D_801EC7E4 = 0;
        D_801EC7EC = 1;
        shadowsDraw();
        footprintsDraw();
        ribbonsDraw();
        blursDraw();
        D_801EC7EC = 0;
    }
    gfxSetupViewOrigin();
    D_801EC866 = 1;
    gfxSetRenderMode();
    for (i = 0; i < gFgObjCount; i++) {
        gFgObjs[i]->eyeDistSq = 0;
        if ((gFgObjs[i]->model->root->flags.h.h32 & MDL_FLAG_UNLIT) == 0) {
            lightsEmit(gFgObjs[i]);
        }
        actorDraw(gFgObjs[i]);
    }
    gfxCloseTask(0, 0);
    profStop(PROF_NEAR);
    g = gDisplayListHead++;
    g->w0 = G_RDPPIPESYNC << 24;
    g->w1 = 0;
    g = gDisplayListHead++;
    g->w0 = (G_SETOTHERMODE_H << 24) | 0x001402;
    g->w1 = G_CYC_1CYCLE;
}

/* Draw one actor: build its transform, push the animation blend matrices,
 * then hand the model to mdlDrawNode and pop back.
 *
 * (`t`, the scale records and the locals' order: notes/matching/draw.md.) */
void actorDraw(Actor *a) {
    f32 m0[16];
    f32 m1[16];
    f32 m2[16];
    Quat q;
    f32 val;
    ActStats *p;
    Mtx *t;

    val = 0.0f;
    t = a->statMtx;
    gDrawStatMtx = t;
    if (t != NULL && D_801EC87C == 0) {
        gDrawUseStatMtx = 1;
    } else {
        gDrawUseStatMtx = 0;
    }
    /* one test, not nested ifs: tools/asm_processor.py would take the call
     * in a lone `if` line for actorInRange's definition
     * (notes/matching/draw.md) */
    if (D_801EC866 == 0 && actorInRange(a) == 0) return;
    if (gWorldFrozen == 0 && gUpdatedSinceDraw != 0) {
        p = a->stats;
        if (p == NULL || p->enemyIndex == -1 || D_8029999C[p->enemyIndex].unk00 == 0) {
            animStep(a);
        }
    }
    if (a->alpha == 0) {
        return;
    }
    gMtxLoadDepth = 0;
    if (D_801EC87C == 1 || gDrawUseStatMtx == 0) {
        func_801C61A0(m2, a->pos.x, a->pos.y, a->pos.z);
        mtxStackPush(m2);
        p = a->stats;
        if (p != NULL && p->squash.f != 0.0f) {
            func_801C5F20(m1, p->stretchXZ, p->stretchY, p->stretchXZ);
            quatToMtx(&a->stats->squashRot, m0);
            func_801C5580(m1, m0, m1);
            mtxStackPush(m1);
            q = a->stats->squashRot;
            q.w = -q.w;
            quatToMtx(&q, m2);
            mtxStackPush(m2);
        }
        quatToMtx(&a->orient, m0);
        mtxStackPush(m0);
        gDrawScale.unk00 = a->scale.x;
        gDrawScale.unk04 = a->scale.y;
        gDrawScale.unk08 = a->scale.z;
        gMdlScale[0].unk00 = gMdlScale[0].unk04 = gMdlScale[0].unk08 = 1.0f;
        gMdlDepth = 0;
        val = 0.0f;
        if (a->anim != NULL && a->anim->segs != 0) {
            val = a->anim->frame;
        }
    }
    gDrawActor = a;
    gDrawActorAlpha = a->alpha;
    if (a->model->root != NULL) {
        mdlDrawNode(a->model->root, val, 0, 0);
    }
    if (D_801EC87C == 1 || gDrawUseStatMtx == 0) {
        mtxStackPop();
        mtxStackPop();
        if (a->stats != NULL && a->stats->squash.f != 0.0f) {
            mtxStackPop();
            mtxStackPop();
        }
    }
}

/* The matrix stack's current matrix: `cur` of the MtxStack that
 * src/game/maths.c declares at gMtxStack. */
extern MtxF    D_80284D74;

extern void mtxStackCopyTop(void);
extern void meshDrawColour2(MdlNode *m);
extern void meshDraw(MdlNode *m);
extern void guMtxXFMF(f32 mf[4][4], f32 x, f32 y, f32 z, f32 *ox, f32 *oy, f32 *oz);

/* Draws one node of an actor's model and recurses into its child (unk34) and
 * its sibling (unk38). The three key tracks are sampled at `t` -- position,
 * scale, rotation, each a binary search for the key followed by the linear
 * scan func_80145298 has on its own -- and composed into
 * translate * rotate * scale on the matrix stack. Then the render state the
 * node's flags ask for is brought up to date (or, in the reflection pass
 * D_801EC7E4, just the node's alpha set as the primitive colour), the matrix
 * is converted and loaded, and the node's display list or its deform mesh is
 * drawn. After that the points riding the node (Sub, unk3C) are given their
 * size, alpha and world position, and the matrix is popped again. With
 * gDrawUseStatMtx set (an actor that carries a ready-made matrix, gDrawStatMtx) no
 * matrix is built: that one is copied into the frame's matrix buffer instead.
 * (Measurements: notes/matching/draw.md.) */
static void mdlDrawNode(MdlNode *m, f32 t, s16 c, s16 d) {
    Quat q;
    f32 m0[16];
    f32 m1[16];
    f32 m2[16];
    Vec3f pos;
    f32 px, py, pz;
    f32 sx, sy, sz;
    f32 frac;
    s32 dt;
    s32 alpha;
    s32 sa;
    s32 k;
    s16 i0, i1;
    s16 lo, hi;
    Spr *part;
    Plat *plat;

    i0 = -1;
    sx = 1.0f;
    sy = 1.0f;
    sz = 1.0f;
    if (D_801EC87C == 1 || gDrawUseStatMtx == 0) {
        i1 = -1;
        if (m->nPos >= 2) {
            lo = 0;
            hi = m->nPos - 1;
            while (lo <= hi) {
                k = (lo + hi) >> 1;
                if ((f32)m->pos[k].t == t) {
                    break;
                }
                if (t < (f32)m->pos[k].t) {
                    hi = k - 1;
                } else {
                    lo = k + 1;
                }
            }
            if (lo > 0) {
                lo = lo - 1;
            }
            for (k = lo; k < m->nPos; k++) {
                if (t < (f32)m->pos[k].t) {
                    i0 = k;
                    i1 = k - 1;
                    break;
                }
            }
            if (i1 != -1) {
                dt = m->pos[i0].t - m->pos[i1].t;
                frac = (f32)abs(dt);
                frac = (t - (f32)m->pos[i1].t) / frac;
            } else {
                i0 = m->nPos - 1;
                i1 = i0;
                frac = 1.0f;
            }
            pos.x = m->pos[i1].v[0] + (m->pos[i0].v[0] - m->pos[i1].v[0]) * frac;
            pos.y = m->pos[i1].v[1] + (m->pos[i0].v[1] - m->pos[i1].v[1]) * frac;
            pos.z = m->pos[i1].v[2] + (m->pos[i0].v[2] - m->pos[i1].v[2]) * frac;
            px = pos.x;
            py = pos.y;
            pz = pos.z;
        } else {
            px = m->pos[0].v[0];
            py = m->pos[0].v[1];
            pz = m->pos[0].v[2];
        }

        i0 = -1;
        if (m->nScale >= 2) {
            i1 = -1;
            lo = 0;
            hi = m->nScale - 1;
            while (lo <= hi) {
                k = (lo + hi) >> 1;
                if ((f32)m->scale[k].t == t) {
                    break;
                }
                if (t < (f32)m->scale[k].t) {
                    hi = k - 1;
                } else {
                    lo = k + 1;
                }
            }
            if (lo > 0) {
                lo = lo - 1;
            }
            for (k = lo; k < m->nScale; k++) {
                if (t < (f32)m->scale[k].t) {
                    i0 = k;
                    i1 = k - 1;
                    break;
                }
            }
            if (i1 != -1) {
                dt = m->scale[i0].t - m->scale[i1].t;
                frac = (f32)abs(dt);
                frac = (t - (f32)m->scale[i1].t) / frac;
            } else {
                i0 = m->nScale - 1;
                i1 = i0;
                frac = 1.0f;
            }
            pos.x = m->scale[i1].v[0] + (m->scale[i0].v[0] - m->scale[i1].v[0]) * frac;
            pos.y = m->scale[i1].v[1] + (m->scale[i0].v[1] - m->scale[i1].v[1]) * frac;
            pos.z = m->scale[i1].v[2] + (m->scale[i0].v[2] - m->scale[i1].v[2]) * frac;
            sx = pos.x;
            sy = pos.y;
            sz = pos.z;
        } else {
            sx = m->scale[0].v[0];
            sy = m->scale[0].v[1];
            sz = m->scale[0].v[2];
        }

        if (m->nRot >= 2) {
            if (m->flags.h.h32 & MDL_FLAG_SPIN) {
                t = (f32)(gModeFrames % 40 + 1);
            }
            i0 = -1;
            i1 = -1;
            lo = 0;
            hi = m->nRot - 1;
            while (lo <= hi) {
                k = (lo + hi) >> 1;
                if ((f32)m->rot[k].t == t) {
                    break;
                }
                if (t < (f32)m->rot[k].t) {
                    hi = k - 1;
                } else {
                    lo = k + 1;
                }
            }
            if (lo > 0) {
                lo = lo - 1;
            }
            for (k = lo; k < m->nRot; k++) {
                if (t < (f32)m->rot[k].t) {
                    i0 = k;
                    i1 = k - 1;
                    break;
                }
            }
            if (i1 != -1) {
                dt = m->rot[i0].t - m->rot[i1].t;
                frac = (f32)abs(dt);
                frac = (t - (f32)m->rot[i1].t) / frac;
            } else {
                i0 = m->nRot - 1;
                i1 = i0;
                frac = 1.0f;
            }
            quatSlerp(&m->rot[i1], &m->rot[i0], frac, &q);
            quatToMtx(&q, m0);
            if (m->hit != NULL && m->hit->unk21 != 0) {
                quatMul(&platFind(m->hit->unk21)->act.orient, &gDrawActor->orient, &q);
            }
        } else {
            quatToMtx((Quat *)m->rot, m0);
            if (m->hit != NULL && m->hit->unk21 != 0) {
                quatMul(&platFind(m->hit->unk21)->act.orient, &gDrawActor->orient, (Quat *)m->rot);
            }
        }

        func_801C61A0(m2, px * gDrawScale.unk00 * gMdlScale[gMdlDepth].unk00,
                          py * gDrawScale.unk04 * gMdlScale[gMdlDepth].unk04,
                          pz * gDrawScale.unk08 * gMdlScale[gMdlDepth].unk08);
        m0[12] = m2[12];
        m0[13] = m2[13];
        m0[14] = m2[14];
        m0[15] = m2[15];
        mtxStackPush(m0);
        func_801C5F20(m1, sx * gDrawScale.unk00, sy * gDrawScale.unk04, sz * gDrawScale.unk08);
        mtxStackPush(m1);
    }

    gDrawStateDirty = 0;
    if (D_801EC7E4 == 0) {
        if (m->flags.h.h32 & MDL_FLAG_TOGGLE4) {
            if (gRenderTexEdge == 0) {
                gRenderTexEdge = 1;
                gDrawStateDirty = 1;
            }
        } else {
            if (gRenderTexEdge == 1) {
                gRenderTexEdge = 0;
                gDrawStateDirty = 1;
            }
        }
        if (m->flags.h.h32 & MDL_FLAG_TRANSLUCENT) {
            if (gRenderXlu == 0) {
                gRenderXlu = 1;
                gDrawStateDirty = 1;
            }
            if (m->dl == NULL) {
                gRenderXlu = 1;
            }
            frac = (f32)gDrawActorAlpha / 100.0f;
            frac = frac * (f32)m->alpha;
            if (255.0f < frac) {
                frac = 255.0f;
            }
            alpha = (s32)frac;
            if (alpha != gDrawAlpha) {
                gDrawStateDirty = 1;
            }
            gDrawAlpha = alpha;
        } else {
            if (gRenderXlu == 1) {
                gRenderXlu = 0;
                gDrawStateDirty = 1;
            }
        }
        if (gDrawStateDirty != 0) {
            gfxSetRenderMode();
        }
    } else {
        Gfx *g = gDisplayListHead++;
        g->w0 = G_SETPRIMCOLOR << 24;
        g->w1 = m->alpha | 0xFFFFFF00;
    }

    if (D_801EC87C == 1 || gDrawUseStatMtx == 0) {
        mtxStackCopyTop();
        guMtxF2L(D_80284D74.m, (Mtx *)(gGfxFrame + 0x80) + gFrameMtxCount);
        if (D_801EC87C == 1 && gDrawStatMtx != NULL) {
            guMtxF2L(D_80284D74.m, gDrawStatMtx);
        }
        {
            Gfx *g = gDisplayListHead++;
            g->w0 = (G_MTX << 24) | 0x040040;
            g->w1 = OS_K0_TO_PHYSICAL((Mtx *)(gGfxFrame + 0x80) + gFrameMtxCount++);
        }
        gMtxLoadDepth++;
    } else {
        ((Mtx *)(gGfxFrame + 0x80))[gFrameMtxCount] = *gDrawStatMtx;
        {
            Gfx *g = gDisplayListHead++;
            g->w0 = (G_MTX << 24) | 0x040040;
            g->w1 = OS_K0_TO_PHYSICAL((Mtx *)(gGfxFrame + 0x80) + gFrameMtxCount++);
        }
        gMtxLoadDepth++;
    }

    if (m->dl != NULL) {
        Gfx *g = gDisplayListHead++;
        g->w0 = G_DL << 24;
        g->w1 = (u32)m->dl;
    } else if (m->mesh->count != 0) {
        if (m->flags.h.h32 & MDL_FLAG_COLOUR2) {
            if ((m->flags.h.h32 & MDL_FLAG_UNLIT) == 0) {
                Gfx *g = gDisplayListHead++;
                g->w0 = G_SETGEOMETRYMODE << 24;
                g->w1 = G_LIGHTING;
            } else {
                Gfx *g = gDisplayListHead++;
                g->w0 = G_CLEARGEOMETRYMODE << 24;
                g->w1 = G_LIGHTING;
            }
            meshDrawColour2(m);
        } else {
            if ((m->flags.h.h32 & MDL_FLAG_UNLIT) == 0) {
                Gfx *g = gDisplayListHead++;
                g->w0 = G_SETGEOMETRYMODE << 24;
                g->w1 = G_LIGHTING;
            } else {
                Gfx *g = gDisplayListHead++;
                g->w0 = G_CLEARGEOMETRYMODE << 24;
                g->w1 = G_LIGHTING;
            }
            meshDraw(m);
        }
    }

    if (m->nSub > 0) {
        for (k = 0; k < m->nSub; k++) {
            part = m->sub[k].unk04;
            if (part != NULL) {
                part->scaleX = (s32)((f32)m->sub[k].unk0E * gDrawScale.unk00 * sx);
                m->sub[k].unk04->scaleY = (s32)((f32)m->sub[k].unk10 * gDrawScale.unk04 * sy);
                sa = m->alpha * gDrawActor->alpha / 100;
                m->sub[k].unk04->a = (sa < 0x100) ? sa : 0xFF;
                if (sa >= 0xFF) {
                    m->sub[k].unk04->flags = m->sub[k].unk04->flags & ~SPR_FLAG_LATE;
                } else {
                    m->sub[k].unk04->flags = m->sub[k].unk04->flags | SPR_FLAG_LATE;
                }
                guMtxXFMF(D_80284D74.m, (f32)m->sub->unk08, (f32)m->sub->unk0A, (f32)m->sub->unk0C,
                          &pos.x, &pos.y, &pos.z);
                part->pos = pos;
            }
        }
    }

    if (m->hit != NULL) {
        guMtxXFMF(D_80284D74.m, 0.0f, 0.0f, 0.0f, &pos.x, &pos.y, &pos.z);
        m->hit->unk0C = m->hit->unk00;
        m->hit->unk00 = pos;
        if (m->hit->unk20 != 0) {
            plat = platFind(m->hit->unk20);
            plat->act.pos = pos;
        }
    }

    {
        Gfx *g = gDisplayListHead++;
        g->w0 = G_POPMTX << 24;
        g->w1 = 0;
    }
    gMtxLoadDepth--;
    if (D_801EC87C == 1 || gDrawUseStatMtx == 0) {
        mtxStackPop();
        if (m->child != NULL) {
            gMdlDepth++;
            gMdlScale[gMdlDepth].unk00 = sx;
            gMdlScale[gMdlDepth].unk04 = sy;
            gMdlScale[gMdlDepth].unk08 = sz;
            mdlDrawNode(m->child, t, c, d);
            gMdlDepth--;
        }
        mtxStackPop();
        if (m->next != NULL) {
            mdlDrawNode(m->next, t, c, d);
        }
    }
}

/* Clamps the deform mesh's wave table back after meshWaveUv has pushed it.
 * For each triangle it measures the widest spread of the three vertices' wave
 * pairs, converts that against the triangle's largest extent in x and in z
 * (scaled by the actor's unkBC/unkC4 when those are set), adds the resulting
 * per-vertex step to all three pairs, and walks the three back down again by
 * the measured spread if any of them crossed 0x7FFF.
 *
 * (Its two cursors over one table: notes/matching/draw.md.) */
void meshScrollUv(Actor *a, f32 sx, f32 sz) {
    Vec3f *p[3];
    MdlNode *mdl;
    Uv *w;
    Uv *wv;
    f32 t;
    s32 i;
    s32 j;
    s32 dx;
    s32 dz;
    s32 ax;
    s32 az;
    s32 f0;
    s32 f1;
    u16 e0;
    u16 e1;
    u16 e;

    mdl = a->model->root;
    w = mdl->mesh->uvs;
    if (w == NULL) {
        return;
    }
    wv = w;
    for (i = 0; i < mdl->mesh->count; i++) {
        p[0] = &mdl->mesh->verts[mdl->mesh->tris[i].v[0]];
        p[1] = &mdl->mesh->verts[mdl->mesh->tris[i].v[1]];
        p[2] = &mdl->mesh->verts[mdl->mesh->tris[i].v[2]];
        e0 = abs(wv[0].u - wv[1].u);
        e = abs(wv[0].u - wv[2].u);
        if (e > e0) {
            e0 = e;
        }
        e1 = abs(wv[0].v - wv[1].v);
        e = abs(wv[0].v - wv[2].v);
        if (e > e1) {
            e1 = e;
        }
        wv += 3;
        t = p[0]->x - p[1]->x;
        dx = (0.0f < t) ? (s32)t : (s32)(-t);
        t = p[0]->x - p[2]->x;
        ax = (0.0f < t) ? (s32)t : (s32)(-t);
        if (dx < ax) {
            dx = ax;
        }
        t = p[0]->z - p[1]->z;
        dz = (0.0f < t) ? (s32)t : (s32)(-t);
        t = p[0]->z - p[2]->z;
        az = (0.0f < t) ? (s32)t : (s32)(-t);
        if (dz < az) {
            dz = az;
        }
        if (a->scale.x != 0.0f) {
            dx = (s32)((f32)dx * a->scale.x);
        }
        if (a->scale.z != 0.0f) {
            dz = (s32)((f32)dz * a->scale.z);
        }
        if (dz != 0) {
            ax = (s32)(sx * (f32)e0 / (f32)dz);
        }
        if (dx != 0) {
            az = (s32)(sz * (f32)e1 / (f32)dx);
        }
        f0 = 0;
        f1 = 0;
        for (j = 0; j < 3; j++) {
            w->u += ax;
            if (w->u > 0x7FFF) {
                f0 = 1;
            }
            w->v += az;
            if (w->v > 0x7FFF) {
                f1 = 1;
            }
            w++;
        }
        if (f0 != 0) {
            if (ax > 0) {
                for (j = 1; j < 4; j++) {
                    w[-j].u -= e0;
                }
            } else {
                for (j = 1; j < 4; j++) {
                    w[-j].u += e0;
                }
            }
        }
        if (f1 != 0) {
            if (az > 0) {
                for (j = 1; j < 4; j++) {
                    w[-j].v -= e1;
                }
            } else {
                for (j = 1; j < 4; j++) {
                    w[-j].v += e1;
                }
            }
        }
    }
}

/* Animates a deform mesh: for each triangle and each of its three vertices,
 * feeds the vertex through the wave table and accumulates the result into
 * that vertex's u16 pair. D_801EC8F0 selects between the additive "ripple"
 * pass and the absolute "flow" pass, which rebases each pair off the stored
 * base pair instead of adding to it. */
void meshWaveUv(MdlNode *m) {
    Uv *wave;
    Uv *base;
    s32 i;
    s32 j;
    s32 d;
    Vec3f *v;

    wave = m->mesh->uvs;
    base = m->mesh->uvsSaved;
    if (D_801EC8F0 == 0) {
        for (i = 0; i < m->mesh->count; i++) {
            for (j = 0; j < 3; j++) {
                v = &m->mesh->verts[m->mesh->tris[i].v[j]];
                d = (s32)(sineWave(20.0f, (f32)(s16)(v->x + v->y + v->z), gModeFrames) * 8.0f);
                wave->u += d;
                d = (s32)(sineWave(20.0f, (f32)((s16)(v->x + v->y + v->z) / 2), gModeFrames) * 8.0f);
                wave->v += d;
                wave++;
            }
        }
    } else {
        for (i = 0; i < m->mesh->count; i++) {
            for (j = 0; j < 3; j++) {
                v = &m->mesh->verts[m->mesh->tris[i].v[j]];
                wave->u = (u32)((f32)base->u + sineWave(20.0f, (v->x + v->z) / D_801EC8E8, gModeFrames) * 300.0f);
                wave->v = (u32)((f32)base->v + sineWave(25.0f, (v->x + v->z) / D_801EC8EC + 37.699111848, gModeFrames) * 300.0f);
                wave++;
                base++;
            }
        }
    }
}

/* Is the actor within its radius plus the draw distance of the camera? The
 * frame holds a local array the body never reads (notes/matching/draw.md). */
static s32 actorInRange(Actor *a) {
    f32 scratch[16];
    f32 d;

    d = a->radius + (f32)gViewFar;
    if (d * d < a->eyeDistSq) {
        return 0;
    }
    return 1;
}

/* Samples an animation's position and rotation tracks at `t + dt`, wrapping
 * back to `lo` once the clock passes `lo`..`hi`. Each track is searched for
 * the first key past the clock; the pair around it is interpolated (linearly
 * for position, through quatSlerp for the quaternion) and the result is
 * composed into the matrix mtxToQuat publishes. A track with fewer than
 * two keys just uses its first key. */
void func_80145298(Anim *o, f32 t, s16 lo, s16 hi, f32 dt) {
    Quat q;
    f32 m0[16];
    f32 m1[16];
    f32 m2[16];
    f32 pos[3];
    f32 px, py, pz;
    f32 time;
    f32 frac;
    s32 d;
    s16 i0, i1;
    s32 k;

    i1 = -1;
    i0 = -1;
    time = t + dt;
    if ((f32)hi < time) {
        time = (f32)lo;
    }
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
        pos[0] = o->pos[i1].v[0] + (o->pos[i0].v[0] - o->pos[i1].v[0]) * frac;
        pos[1] = o->pos[i1].v[1] + (o->pos[i0].v[1] - o->pos[i1].v[1]) * frac;
        pos[2] = o->pos[i1].v[2] + (o->pos[i0].v[2] - o->pos[i1].v[2]) * frac;
        px = pos[0];
        py = pos[1];
        pz = pos[2];
    } else {
        px = o->pos[0].v[0];
        py = o->pos[0].v[1];
        pz = o->pos[0].v[2];
    }

    if (o->nRot >= 2) {
        i0 = -1;
        i1 = -1;
        for (k = 0; k < o->nRot; k++) {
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
        quatSlerp(&o->rot[i1], &o->rot[i0], frac, &q);
        quatToMtx(&q, m0);
    } else {
        quatToMtx((Quat *)o->rot, m0);
    }

    func_801C61A0(m2, (f32)(px * 0.1), (f32)(py * 0.1), (f32)(pz * 0.1));
    func_801C5B90(m1, 180.0f, 0.0f, 1.0f, 0.0f);
    func_801C5580(m0, m1, m0);
    func_801C5580(m1, m0, m0);
    mtxToQuat(m0, D_80290374);
}
