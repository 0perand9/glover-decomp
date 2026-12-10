/*
 * puzzle.c -- vram 0x8018E660-0x80191120, 15 functions, 10944 bytes.
 *
 * Object 4 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 40, ROM 0xA810..0xAA50
 * (vram 0x80109810..0x80109A50).  notes/TU_MAP.md's stamp oracle says a
 * file's literals begin at its "$Revision:" pair + 0x24, and
 * 0x80109834 is referenced by puzzleNew -- the first
 * rodata-referencing function of this text range.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.
 *
 * LOWER SEAM 0x8018E660.  FILL -- "@QAEAAV1" at 0x8018E658.
 *
 * UPPER SEAM 0x80191120.  FILL -- "ackfail@stdi" at 0x80191114, 12 bytes.
 *
 * WHY FOURTEEN.  Fourteen rcsid runs sit between light.c's (run 36) and
 * the first library rodata, and there are exactly fourteen object starts in
 * 0x8018A9D0-0x801BC710 -- twelve fill-proved, two forced by the runs.
 * Nothing is left over on either side.  A fifteenth game object hiding in
 * here would have to emit no stamp, and no stampless game object has ever
 * been demonstrated in this ROM.
 *
 * -O2, verified for the whole subsegment and not inferred from a neighbour:
 * there is not one "addu $fp, $sp, $zero" anywhere in main1f, so no function
 * builds an -O0 frame pointer; the 77 $fp mentions are ordinary callee-saved
 * uses.
 *
 * Every function is decompiled.  The point of the carve was that it could
 * be: a function in an uncarved blob cannot be worked at all, because its
 * object's rodata ownership and its neighbours are unknown.
 */

#include "common.h"
#include "types.h"
#include "actor.h"
#include "anim.h"
#include "ball.h"
#include "bullet.h"
#include "cameo.h"
#include "camera.h"
#include "collect.h"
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
#include "nmetype.h"
#include "objbank.h"
#include "particle.h"
#include "platform.h"
#include "player.h"
#include "puzzle.h"
#include "records.h"
#include "screen.h"
#include "shadow.h"
#include "sound.h"
#include "texbank.h"
#include "text.h"
#include "water.h"
#include "wind.h"
#include "worldobj.h"

/* THIS OBJECT'S UNINITIALISED GLOBALS: its .bss, vram [0x802994A0,
 * 0x80299698), in the order include/puzzle.h declares them (address
 * order; COMM_IN_ORDER keeps it). Every gap is the global ladder's: the
 * PuzzleList (0x54) ends at 0x80299504 and the array of a hundred words,
 * 8 bytes or more, goes on 8 (notes/DATA_HIGH_EXTENTS.md). */
Vec3f gPuzzleCamPos;
s32 gPuzzleCamFrame;
PuzzleList gPuzzleList;
s32 gPuzzleVars[100];

/* The shapes behind Condition.unk0C: a box (kinds 26, 28, 30; boxContains
 * takes it), the same record read as a centre and a radius at +0x18 (27,
 * 29, 31), and an upright cylinder (32). */
typedef struct CondSphere {
    /* 0x00 */ Box box;
    /* 0x18 */ f32 radius;
} CondSphere;

typedef struct CondCyl {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 z;
    /* 0x08 */ f32 radius;
    /* 0x0C */ f32 top;
    /* 0x10 */ f32 bottom;
} CondCyl;

/* What conditionTest reads of a platform's parts (include/platform.h has the
 * tags; the layouts are src/game/platform.c's). */

/* The pickup and garib registries of src/game/collect.c (its ListB and
 * ListC), as far as conditionTest walks them and actionDo sets up the
 * pickup collectNew hands back. */
f32 sqrtf(f32 x);

/* A Vec3f read as three floats by index. THE ROM NEEDS THE ARRAY, and
 * conditionTest is where it shows: for `[i - 3]` on an array that is a
 * struct member, expand_expr adds the member's address FIRST
 * (`addu $v1,$s0,$v0` at 0x80190D5C, 0x80190DA4, 0x80190EE8, 0x80190F80),
 * because the index term (i * 4 - 12) is a sum and not a bare product when
 * it meets the base; through a pointer, as in `(&v.x)[i - 3]`, the C front
 * end has already moved the constant onto the pointer, the product stands
 * alone and goes first. Measured on that function: five pointer spellings
 * and a cast to `f32 (*)[3]` all give 1071/1077, an array member 1077.
 * So the original declared these three floats as an array, alone or beside
 * x/y/z. include/maths.h's Vec3f cannot say that (it is a plain struct
 * and the tree assigns it whole), so the array view is taken here; the note
 * at Actor.unk78 there lists this as open. */
typedef union Vec3fA {
    Vec3f xyz;
    f32   v[3];
} Vec3fA;
#define VEC_AT(vec, i) (((Vec3fA *)&(vec))->v[i])

#define ABS(x) ((x) > 0.0f ? (x) : -(x))


static void puzzleAdd(Puzzle *n);
static void actionsStep(ActionList *l);
static void actionsStart(ActionList *l);
/* What actionDo reaches, each as far as it reads it. The registries
 * are the owning files' (the list types and their names are theirs:
 * src/game/worldobj.c's VentList and BuzzerList, src/game/sound.c's AmbSndList,
 * src/game/wind.c's List, src/game/game.c's ListC), cut down to the
 * members used here and padded to the owners' sizes. */
struct StatsTrig;




extern Fog gFog;
extern NmeType gNmeTypes[];
/* Where the camera was last sent by action 19, and the frame it was. */

Plat *platFind(s32 id);
void ambSndUnlink(AmbSnd *n);
void ambSndAddAt(s32 arg0, s32 arg1, Vec3f *arg2, s16 arg3, s16 arg4, s16 arg5, s16 arg6, s16 arg7, s16 arg8,
                   f32 arg9);
void pclBurst(Vec3f *pos, s32 arg1, s32 arg2);
void cameoStart(s32 arg0);
Water *waterFind(s32 id);
void nmeLoadType(Nme *o, s32 type);
f32 atan2Table(f32 y, f32 x);

static void actionDo(Action *a);
static s32 condListTest(CondList *l);
static s32 conditionTest(Condition *c);

/* Inserts at the head of the caller's list. */
void condListAdd(DLink *n, CondList *l) {
    if (n->next == NULL) {
        l->count++;
        n->prev = &l->sentinel;
        n->next = l->sentinel.next;
        l->sentinel.next->prev = n;
        l->sentinel.next = n;
    }
}

/* The mirror of condListAdd: appends at the tail, and on a list whose count
 * is at +0x28 rather than +0x10. */
void actionListAdd(DLink *n, ActionList *l) {
    if (n->next == NULL) {
        l->count++;
        n->next = &l->sentinel;
        n->prev = l->sentinel.prev;
        l->sentinel.prev->next = n;
        l->sentinel.prev = n;
    }
}

static void condListInit(CondList *l) {
    l->count = 0;
    l->sentinel.prev = &l->sentinel;
    l->sentinel.next = &l->sentinel;
    l->repeats = -1;
}

static void actionListInit(ActionList *l) {
    l->count = 0;
    l->sentinel.prev = &l->sentinel;
    l->sentinel.next = &l->sentinel;
}

/* Two things the ROM forces here, both established by exclusion rather than
 * chosen for score:
 *
 *  - the clearing loop must be a do/while with the index decremented INSIDE
 *    the subscript. The ROM carries two induction variables, the counter in
 *    $v1 and a pointer in $v0 stepping down by 4 in the branch's delay slot.
 *    "for (i = 99; i >= 0; i--) a[i] = 0;", the same as a while loop, the same
 *    with a separate pointer, and "do a[i] = 0; while (--i >= 0);" all give
 *    the indexed form "lui $at / addu $at,$at,$v0 / sw $zero,0($at)" with no
 *    giv at all: 2/9 each on the equivalent nmeClearTypeCounts.
 *  - the sentinel initialisation must be the chained assignment. The store to
 *    the member at offset 0 is addressed off the count's base (-0x50($v0))
 *    while the store to offset 4 is a separate lui/%lo macro, which gas at -O1
 *    will not split and so cannot move into the jr's delay slot -- hence the
 *    empty slot. Every plain two-statement order folds the second store into
 *    -0x4C($v0) and then into the slot. Same mechanism as garibGpListInit. */
void puzzleListInit(void) {
    s32 i = 99;

    do {
        gPuzzleVars[i--] = 0;
    } while (i >= 0);
    gPuzzleList.count = 0;
    gPuzzleList.sentinel.next = gPuzzleList.sentinel.prev = &gPuzzleList.sentinel;
}

/* THIS OBJECT NOW OWNS ITS .rodata RUN -- rcsid run 40, ROM 0xA810..0xAA50,
 * declared as a ".rodata, puzzle.c" subsegment in glover.yaml.  So a
 * function here writes its floating constants as ORDINARY C LITERALS and
 * fixup_asm appends them to that function's pool in first-use order with no
 * alignment, which is what the period assembler did; never as an extern,
 * which would make the constant a MEM instead of a CONST_DOUBLE and move it
 * to a different callee-saved FP register.  notes/MAIN1F_CARVE.md, "Carving
 * the rodata runs", has the mechanism.
 *
 * The two `#ident` lines below are the unreferenced 0x24-byte "$Revision:"
 * pair at the head of the run, the one every source file in this ROM emits.
 * cc1 puts them at the head of .rdata, unlabelled and unaligned
 * (src/game/input.c has the measurement, notes/STITCH_FREE.md the recipe),
 * so they have to stay ahead of everything in this file that emits rodata.
 * Until this was done the pair was a GLOBAL_ASM pragma for D_80109810.
 * Inside an owned block the order of the units in this .c is the order of
 * the bytes. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

Puzzle *puzzleNew(void) {
    Puzzle *n = jalloc(0x50, 1, "Puzzle");

    puzzleAdd(n);
    n->conds.count = 0;
    n->conds.sentinel.prev = &n->conds.sentinel;
    n->conds.sentinel.next = &n->conds.sentinel;
    n->conds.repeats = -1;
    n->actions.count = 0;
    n->actions.sentinel.prev = &n->actions.sentinel;
    n->actions.sentinel.next = &n->actions.sentinel;
    return n;
}

/* Inserts at the head of the file-scope registry puzzleListInit initialises. */
static void puzzleAdd(Puzzle *n) {
    if (n->next == NULL) {
        gPuzzleList.count++;
        n->prev = &gPuzzleList.sentinel;
        n->next = gPuzzleList.sentinel.next;
        gPuzzleList.sentinel.next->prev = n;
        gPuzzleList.sentinel.next = n;
    }
}

void puzzlesUpdate(void) {
    Puzzle *n;

    gCamZoomLocked = 0;
    for (n = gPuzzleList.sentinel.next; n != &gPuzzleList.sentinel; n = n->next) {
        if (n->conds.repeats != 0 && condListTest(&n->conds)) {
            n->conds.repeats--;
            actionsStart(&n->actions);
        }
        if (n->actions.running) {
            actionsStep(&n->actions);
        }
    }
}

static void actionsStep(ActionList *l) {
    Action *n;
    s32 done = 0;

    for (n = (Action *)l->sentinel.next; n != (Action *)&l->sentinel; n = (Action *)n->links.next) {
        if (n->timer != -1) {
            if (n->timer == 0) {
                actionDo(n);
            }
            n->timer--;
        } else {
            done++;
        }
    }
    if (done == l->count) {
        l->running = 0;
    }
}

static void actionsStart(ActionList *l) {
    Action *n;

    l->running = 1;
    for (n = (Action *)l->sentinel.next; n != (Action *)&l->sentinel; n = (Action *)n->links.next) {
        if (n->timer == -1) {
            if (n->flags & ACTION_FLAG_RANDOM_DELAY) {
                n->timer = n->delay + randInt(6) * 5;
            } else {
                n->timer = n->delay;
            }
        }
    }
}

/* Carries out one action of a puzzle: a->unk0C is what to do, a->unk0E what
 * to do it to (a platform id, a variable, a group), a->unk10 the value and
 * a->unk20 flag bits; the camera kinds (actionHasCamAction) carry a CamAction
 * instead. Kinds 11..42 other than 16, 17, 30 and 37 are things of their
 * own; everything else is done to every platform with that id.
 *
 * What the ROM fixes, each read off it and not chosen for score:
 *  - the cases stand in the order of their code (0x8018EBEC on for the
 *    outer switch, 0x8018F850 on for the inner), which is not numeric.
 *  - `it` and `p` are two variables: the platform is in $s3 for the walk
 *    and the three unk78/unk7A/unk7C arms and in $s0 for the inner switch,
 *    copied at 0x8018F788. One variable cannot be in both (measured:
 *    1317/1339, the 22 words being the $s0 uses).
 *  - `r` and `q` likewise: the sound's pointer is in $s0 and in the slot at
 *    0x48($sp), whose address goes to jfree (0x8018EE00); the loop
 *    is tested on $s0 after that call has cleared the slot.
 *  - kind 0 with a negative id: a->unk10 is loaded once (0x8018EA30),
 *    stored to the speed and added to the height, so the stored value is
 *    what is added -- the chained assignment. As two statements the value
 *    is loaded again behind the first store (1340 or 1341 words built).
 *  - statement orders, where a load cannot have crossed a store:
 *    case 41 reads unk14.w[4] ahead of the fog copy (0x8018EC3C) and stores
 *    it behind (0x8018EC6C) -- sched can sink the store to a third global
 *    past a copy between two others, but cannot lift a load through `a`
 *    over it; case 14 reads unk10 ahead of the three scale stores
 *    (0x8018EEAC); case 29 negates ahead of clearing unk1B4 (0x8018F680);
 *    case 32 fills v as x, z, y (the second read of a->unk24, 0x8018F49C,
 *    is behind the store of v.x and ahead of that of v.y; of the ninety
 *    orders of the six statements only x, z, y for v is exact).
 *  - the registry walks are do/while with the test inside (bottom `bnez`
 *    at 0x8018EAEC and 0x8018EBB4), case 23's is a while (no bottom test,
 *    0x8018F3EC), and case 1's three-element loop is a plain for (a
 *    do/while puts the shift in the branch's delay slot instead of the
 *    annulled increment, 0x8018FA64).
 * The object builds the same 1339 words at -O3. */
static void actionDo(Action *a) {
    Vec3f v;
    Vec3f d;
    AmbSnd *q;
    Plat *it;
    Plat *p;
    VentNode *n;
    BuzzerNode *o;
    AmbSnd *r;
    Wind *b;
    Collect *g;
    s32 i;

    if (actionHasCamAction(a->kind)) {
        if (gCamera.turnTimer != 0) {
            return;
        }
        gCamera.unk1A0 = 0;
    }
    if (a->kind == ACTION_PATH_SPEED && a->target < 0) {
        p = platFind(-a->target);
        p->act.pos.y += p->act.vel.y = a->value;
        return;
    }
    if (a->kind == ACTION_SWITCH) {
        if (a->flags & ACTION_FLAG_VENTS) {
            n = &gVentList.sentinel;
            do {
                n = ventFindNext(n, a->target);
                if (n != NULL) {
                    n->on = a->value;
                    if (n->on == 0 && n->sfx.handle != 0) {
                        sfxSlotStop(&n->sfx);
                    }
                }
            } while (n != NULL);
        }
        if (a->flags & ACTION_FLAG_BUZZERS) {
            o = &gBuzzerList.sentinel;
            do {
                o = buzzerFindNext(o, a->target);
                if (o != NULL) {
                    o->on = a->value;
                    if (o->on == 0) {
                        if (o->sfx.handle != 0) {
                            sfxSlotStop(&o->sfx);
                        }
                    } else if (o->lit != 0) {
                        sfxSlotStart(&o->sfx, 60, 100, &o->mid, 0x80);
                    }
                }
            } while (o != NULL);
        }
    }
    switch (a->kind) {
    case ACTION_SCORE:
        scoreAdd(a->value);
        break;
    case ACTION_FOG:
        gFog.r = a->args.w[0];
        gFog.g = a->args.w[1];
        gFog.b = a->args.w[2];
        gFog.min = a->args.w[3];
        gViewFar = a->args.w[4];
        D_8028D7E0 = gFog;
        break;
    case ACTION_BACKDROP:
        texFind((void **)&gBackdrops.sentinel.next->tex, *(s32 *)a->cam, 1);
        gBackdrops.sentinel.next->tex->height--;
        break;
    case ACTION_SOUND:
        if (a->args.w[1] > 0) {
            ambSndAddAt(a->args.w[0], a->args.w[1], &a->cam->unk00, a->args.w[2], a->args.w[3], a->args.w[4],
                          a->args.w[5], a->value, a->target, 0.0f);
        } else if (a->args.w[1] < 0) {
            if (a->value != 0.0f) {
                p = platFind(a->value);
                vec3RotateQuat(&v, &a->cam->unk00, &p->act.orient);
                v.x += p->act.pos.x;
                v.y += p->act.pos.y;
                v.z += p->act.pos.z;
                sfxPlayAt(a->args.w[0], &v, -a->args.w[1], a->args.w[2]);
            } else {
                sfxPlayAt(a->args.w[0], &a->cam->unk00, -a->args.w[1], a->args.w[2]);
            }
        } else {
            r = &gAmbSnds.sentinel;
            do {
                r = ambSndFindNext(r, a->target);
                q = r;
                if (q != NULL) {
                    if (q->slot.handle != 0) {
                        sfxSlotStop(&q->slot);
                    }
                    ambSndUnlink(q);
                    jfree((void **)&q);
                }
            } while (r != NULL);
        }
        break;
    case 38:
        D_801EFCFC = 0;
        gBall.flags |= 0x19;
        break;
    case ACTION_CAM_DIST:
        gCamDist = a->value;
        if (gCameos.count != 0 && gCameos.head.next->frame != 0) {
            gCamera.dist = a->value;
        }
        break;
    case ACTION_CAM_HEIGHT:
        gCamHeight = a->value;
        break;
    case ACTION_PICKUP:
        g = collectNew(a->target, &a->args.vec, 0, a->flags);
        g->tag = a->value;
        g->act.scale.x = g->act.scale.y = g->act.scale.z = 0.0f;
        pclBurst(&g->act.pos, 6, 0x13);
        screenFadeSet(0, 0, 0xFF, 0xF5, -0x1E);
        break;
    case ACTION_CAMEO:
        cameoStart(a->target);
        break;
    case ACTION_GRAVITY:
        gGravity = a->value;
        break;
    case ACTION_QUAKE:
        quakeStart(a->args.w[0], a->args.w[1], a->args.w[2], a->args.w[3], 3);
        break;
    case ACTION_WATER_LEVEL:
        waterFind(a->target)->levelTo = a->value;
        break;
    case ACTION_VAR_SET:
        if (a->flags & ACTION_FLAG_VALUE_IS_VAR) {
            gPuzzleVars[a->target] = gPuzzleVars[(s32)a->value];
        } else {
            gPuzzleVars[a->target] = a->value;
        }
        break;
    case ACTION_VAR_ADD:
        if (a->flags & ACTION_FLAG_VALUE_IS_VAR) {
            gPuzzleVars[a->target] += gPuzzleVars[(s32)a->value];
        } else {
            gPuzzleVars[a->target] += a->value;
        }
        break;
    case ACTION_VAR_SUB:
        if (a->flags & ACTION_FLAG_VALUE_IS_VAR) {
            gPuzzleVars[a->target] -= gPuzzleVars[(s32)a->value];
        } else {
            gPuzzleVars[a->target] -= a->value;
        }
        break;
    case ACTION_CAM_MARK:
        if (gPlayerActor.stats->warp == NULL && gControlMode != 0 && gPlayer.unk508->rest->countdown == 0) {
            gPuzzleCamPos = a->args.vec;
            gCamZoomLocked = 1;
            gPuzzleCamFrame = gModeFrames;
        }
        break;
    case ACTION_CAM_SHOT:
        if (gCamera.shotTimer == 0 && gPlayerActor.stats->warp == NULL && gControlMode != 0 &&
            gPlayer.unk508->rest->countdown == 0) {
            if (gModeFrames == gPuzzleCamFrame) {
                camFixedShot(gPuzzleCamPos.x, gPuzzleCamPos.y, gPuzzleCamPos.z, &a->args.vec, &D_801ED3C4, a->value,
                              a->flags);
            } else {
                camFixedShot(gCamEye.pos.x, gCamEye.pos.y, gCamEye.pos.z, &a->args.vec, &D_801ED3C4,
                              a->value, a->flags);
            }
            gCamZoomLocked = 1;
        }
        break;
    case ACTION_NME_STEP:
        for (i = 0; i < gNmeCount; i++) {
            if (gNmes[i].ai.unk19C == a->target) {
                nmeSetStep(&gNmes[i], a->value, 1);
            }
        }
        break;
    case ACTION_NME_APPEAR:
        for (i = 0; i < gNmeCount; i++) {
            if (gNmes[i].ai.unk19C == a->target && gNmes[i].actor.unk22 == 0) {
                gNmes[i].actor.unk22 = 1;
                nmeLoadType(&gNmes[i], gNmes[i].actor.kind);
                gNmes[i].actor.pos = a->args.vec;
                gNmes[i].actor.scale.x = gNmes[i].actor.scale.y = gNmes[i].actor.scale.z =
                    gNmeTypes[gNmes[i].actor.kind].scale;
                actorLink(&gNmes[i].actor);
                pclBurst(&gNmes[i].actor.pos, 6, 0x13);
                if (gGameState[0].level == 15) {
                    screenFadeSet(0xFF, 0, 0, 0xF5, -0x1E);
                }
            }
        }
        break;
    case ACTION_WIND:
        b = &gWindList.sentinel;
        while ((b = windFindNext(b, a->target)) != NULL) {
            b->on = a->value;
        }
        break;
    case ACTION_GARIB_RELEASE:
        if (a->flags >= 0) {
            garibGpRelease(a->target, a->value);
            a->flags--;
        }
        break;
    case ACTION_CAM_BASE_HEIGHT:
        gCamera.baseHeight = a->cam->unk00.x;
        break;
    case ACTION_CAM_WANT_DIST:
        gCamZoomLocked = 1;
        gCamera.wantDist = a->cam->unk00.x;
        break;
    case 32:
        gCamera.mode = 1;
        gCamZoomLocked = 1;
        if (a->cam->unk00.z != 0.0f) {
            v.x = a->cam->unk00.x;
            v.z = a->cam->unk00.y;
            v.y = gPlayerActor.pos.y;
            d.x = gPlayerActor.pos.x - v.x;
            d.y = gPlayerActor.pos.y - v.y;
            d.z = gPlayerActor.pos.z - v.z;
            vec3Normalize(&d);
            d.x *= a->cam->unk00.z;
            d.z *= a->cam->unk00.z;
            vecXZSub(&v, &v, &d);
        } else {
            v.x = a->cam->unk00.x;
            v.z = a->cam->unk00.y;
            v.y = gPlayerActor.pos.y;
            d.x = gPlayerActor.pos.x - v.x;
            d.y = gPlayerActor.pos.y - v.y;
            d.z = gPlayerActor.pos.z - v.z;
            vec3Normalize(&d);
            d.x *= gCamera.wantDist;
            d.z *= gCamera.wantDist;
            vecXZAdd(&v, &gPlayerActor.pos, &d);
        }
        v.y += gCamera.baseHeight;
        gCamera.glideTo = v;
        break;
    case 27:
        if (gCamera.unk1B0 != 1) {
            v.x = gCamera.follow->x - gCamEye.pos.x;
            v.y = gCamera.follow->y - gCamEye.pos.y;
            v.z = gCamera.follow->z - gCamEye.pos.z;
            gCamera.unk158 = angleWrap(atan2Table(v.x, v.z));
            gCamera.unk14C = 0;
        }
        gCamera.unk1AC = 1;
        break;
    case 29:
        if (a->cam->unk0C < 0.0f) {
            gCamera.unk154 = -a->cam->unk0C;
            gCamera.unk1B4 = 0;
        } else {
            gCamera.unk154 = a->cam->unk0C;
        }
        gCamera.unk14C = 1;
        gCamera.unk150 = a->cam->unk00.x;
        break;
    case ACTION_CAM_GLIDE:
        gCamera.mode = 1;
        gCamera.glideTo = a->cam->unk00;
        gCamZoomLocked = 1;
        break;
    case 31:
        gCamera.unk168 = 0;
        gCamera.glideTo = a->cam->unk00;
        break;
    default:
        it = &gPlatList.sentinel;
        do {
            it = platFindNext(it, a->target);
            if (it != NULL) {
                p = it;
                if (a->kind == ACTION_PATH_SPEED || a->kind == ACTION_PATH_GOTO) {
                    it->pathStop = 0;
                    if (a->flags & ACTION_FLAG_STOP_AT_NEXT) {
                        it->pathStop = PLAT_STOP_AT_NEXT;
                    } else if (a->flags & ACTION_FLAG_STOP_AT_FIRST) {
                        it->pathStop = PLAT_STOP_AT_FIRST;
                    }
                } else if (a->kind == ACTION_ORBIT_SPEED) {
                    it->orbitStop = 0;
                    if (a->flags & ACTION_FLAG_STOP_AT_NEXT) {
                        it->orbitStop = PLAT_STOP_AT_NEXT;
                    } else if (a->flags & ACTION_FLAG_STOP_AT_FIRST) {
                        it->orbitStop = PLAT_STOP_AT_FIRST;
                    }
                } else if (a->kind == ACTION_SPIN_SPEED || a->kind == ACTION_SPIN_GOTO) {
                    it->spinStop = 0;
                    if (a->flags & ACTION_FLAG_STOP_AT_NEXT) {
                        it->spinStop = PLAT_STOP_AT_NEXT;
                    } else if (a->flags & ACTION_FLAG_STOP_AT_FIRST) {
                        it->spinStop = PLAT_STOP_AT_FIRST;
                    }
                }
                switch (a->kind) {
                case ACTION_CARRY:
                    p->unk5C = a->args.vec;
                    if (sqrtf(p->unk5C.x * p->unk5C.x + p->unk5C.y * p->unk5C.y + p->unk5C.z * p->unk5C.z) != 0.0f) {
                        p->flags |= PLAT_FLAG_CARRIES;
                    } else {
                        p->flags &= ~PLAT_FLAG_CARRIES;
                    }
                    break;
                case ACTION_VELOCITY:
                    p->act.vel = a->args.vec;
                    break;
                case ACTION_PATH_DIR:
                    p->path->dir = a->value;
                    break;
                case ACTION_PATH_SPEED:
                    if (a->value != 0.0f || (a->flags & ACTION_FLAG_NOW)) {
                        if ((a->flags & ACTION_FLAG_NOW) && a->value != 0.0f && p->path->wait != 0) {
                            p->path->wait = 1;
                        }
                        if (a->value != -1.0f) {
                            p->maxSpeed = a->value;
                        }
                        if ((a->flags & 4) && p->act.speed > p->maxSpeed) {
                            p->act.vel.x *= p->maxSpeed / p->act.speed;
                            p->act.vel.y *= p->maxSpeed / p->act.speed;
                            p->act.vel.z *= p->maxSpeed / p->act.speed;
                            p->act.speed = p->maxSpeed;
                        }
                    }
                    break;
                case ACTION_SPIN_SPEED:
                    if (a->value != 0.0f || (a->flags & ACTION_FLAG_NOW)) {
                        p->spin->speed = a->value;
                        if (a->flags & ACTION_FLAG_NOW) {
                            if (a->value != 0.0f && p->spin->wait != 0) {
                                p->spin->wait = 1;
                            }
                            for (i = 0; i < 3; i++) {
                                if (p->spin->axes.b[i] != 0) {
                                    (&p->spin->turn.x)[i] = a->value;
                                }
                            }
                        }
                    }
                    break;
                case ACTION_SPIN_PAUSE:
                    p->spin->pause = a->value;
                    if (a->value == 0.0f) {
                        p->spin->wait = a->value;
                    }
                    break;
                case ACTION_ORBIT_SPEED:
                    if (a->value != 0.0f || (a->flags & ACTION_FLAG_NOW)) {
                        p->orbit->speed = a->value;
                        if (p->orbit->speed == 0.0f) {
                            p->act.vel = D_801ED3C4;
                        }
                    }
                    break;
                case ACTION_PATH_GOTO:
                    p->path->target = (p->path->numPoints + (s32)a->value - 1) % p->path->numPoints;
                    p->path->wait = 1;
                    break;
                case ACTION_SPIN_AXIS:
                    p->spin->axes.b[0] = p->spin->axes.b[1] = p->spin->axes.b[2] = 0;
                    p->spin->axes.b[(s32)a->value] = 1;
                    break;
                case ACTION_SPIN_GOTO:
                    p->spin->nextStop = a->value;
                    break;
                case ACTION_SWITCH:
                    if (a->flags & ACTION_FLAG_FAN) {
                        if (a->value == 2.0f) {
                            p->fan->on = 1 - p->fan->on;
                        } else {
                            p->fan->on = a->value;
                        }
                        if (p->fan->on != 0 && p->fan->strength < 0.0f) {
                            p->act.flags |= 0x400;
                        }
                    }
                    if (a->flags & ACTION_FLAG_TELEPORT) {
                        p->tele->on = a->value;
                    }
                    if (a->flags & ACTION_FLAG_CATAPULT) {
                        p->cat->unk14 = a->value;
                    }
                    if (a->flags & ACTION_FLAG_HARMFUL) {
                        if (a->value != 0.0f) {
                            p->flags |= PLAT_FLAG_HARMFUL;
                        } else {
                            p->flags &= ~PLAT_FLAG_HARMFUL;
                        }
                    }
                    break;
                case ACTION_SHOW:
                    if (a->value != 0.0f) {
                        p->act.alpha = 100;
                        p->flags &= ~PLAT_FLAG_INTANGIBLE;
                    } else {
                        if (p->sfx.handle != 0) {
                            sfxSlotStop(&p->sfx);
                        }
                        if (p->dest != NULL) {
                            p->flags |= PLAT_FLAG_DESTROY;
                        } else {
                            p->act.alpha = 0;
                            p->flags |= PLAT_FLAG_INTANGIBLE;
                        }
                    }
                    break;
                case ACTION_FALLS:
                    if (a->value != 0.0f) {
                        p->act.flags |= 1;
                    } else {
                        p->act.flags &= ~1;
                    }
                    break;
                case ACTION_CAM_SHOT_PLAT:
                    if (gCamera.shotTimer == 0) {
                        if (a->args.vec.x == 0.0f && a->args.vec.y == 0.0f && a->args.vec.z == 0.0f) {
                            camFixedShot(gCamEye.pos.x, gCamEye.pos.y, gCamEye.pos.z, &p->act.pos,
                                          &p->act.vel, a->value, a->flags);
                        } else {
                            camFixedShot(a->args.vec.x, a->args.vec.y, a->args.vec.z, &p->act.pos,
                                          &p->act.vel, a->value, a->flags);
                        }
                    }
                    break;
                }
            }
        } while (it != NULL);
        break;
    }
}

static s32 condListTest(CondList *l) {
    DLink *n;
    s32 i;

    if (l->needed == COND_NEEDED_ALL) {
        for (n = l->sentinel.next; n != &l->sentinel; n = n->next) {
            if (!conditionTest((Condition *)n)) {
                return 0;
            }
        }
        return 1;
    }
    i = 0;
    for (n = l->sentinel.next; n != &l->sentinel; n = n->next) {
        if (conditionTest((Condition *)n) == 1) {
            i++;
            if (i == l->needed) {
                return 1;
            }
        }
    }
    return 0;
}

/* Evaluates one condition. Kinds 18..35 are about the world: a script
 * variable against a value or against another variable (18..21; an id of
 * 100 or more means gPuzzleVars[id - 100] against gPuzzleVars[value]), the
 * enemies of a group all dead or not (24), the player, the ball or the
 * camera inside a box or a sphere (26..31), the player inside a cylinder
 * (32), a pickup or a live garib of a group present or not (34), a power-up
 * running or not (35). Every other kind is about the platforms with the id
 * unk09, all of which have to pass: where a platform is on its path (0, 3),
 * how far a spinner or an orbiter has turned (1, 2, 4, 5), who stands on it
 * or touches it (6..17: the player, the ball, any enemy; each alone or
 * "this and not that"), and where it sits against its limits (22, 23).
 *
 * What the ROM fixes that is not obvious:
 *  - `it` AND `p` are two variables. The ROM keeps the platform in $a2 for
 *    the call and the loop test and copies it to $s0 for the cases
 *    (0x801904BC, 0x801904D4, 0x80190FF0). With one variable there is one
 *    register (1076 instructions for 1077, in a do loop or a while loop).
 *    `while ((it = ...) != NULL) { p = it; ... }` is 1065/1077; testing
 *    `it == NULL` and returning at the top is byte-identical to this.
 *  - WHICH tests are joined with || and which are statements of their own is
 *    read off the ROM. A `return 0` reached by a jump shares the function's
 *    one `v0 = 0; j ret` block (0x80190430), and jump.c cannot merge the
 *    jumps to that block with each other afterwards, because the block's
 *    label did not exist when it listed the jumps: the ROM has such a tail as
 *    `b.. cont / move v0,zero / j ret / nop` per case (0x80190614,
 *    0x801906F4, 0x80190754, 0x801907B8, 0x80190E58...). A `return 0`
 *    falling out of its own `if` is an original jump, and identical ones are
 *    merged: cases 0, 1 and 22 share theirs (0x80190DB0). The same rule
 *    separates `if (a || b) return 1; return 0;` in cases 6..9 and 12..15,
 *    which the ROM keeps apart case by case, from nested ifs with a return
 *    in each arm, which jump.c merges across the cases (measured on a
 *    four-case reduction and on the first candidate here, 997 instructions
 *    for the ROM's 1077).
 *  - case 34 runs on into case 18 when its value is not 0..3: the inner
 *    switch's default is a jump to 0x80190158.
 *  - cases 22 and 23 index the positions through VEC_AT (see there). In
 *    case 22 the operand order of each of the four `!=` is the ROM's: all
 *    sixteen combinations were built and only this one is exact (c.eq.s
 *    comes out with the operands swapped for the two `[i]` tests and in
 *    source order for the two `[i - 3]` ones, 0x80190D84, 0x80190DB0). */
static s32 conditionTest(Condition *c) {
    Vec3f v;
    Plat *p;
    Plat *it;
    Collect *n;
    GaribGp *g;
    Garib *s;
    s32 i;

    switch (c->kind) {
    case COND_POWERUP:
        if (c->value != 0) {
            return gPlayerStats[5 + c->subject] > 0;
        }
        return gPlayerStats[5 + c->subject] == 0;
    case COND_COLLECTIBLE:
        switch (c->value) {
        case 0:
            for (n = gCollectList.sentinel.prev; n != &gCollectList.sentinel; n = n->prev) {
                if (n->tag == c->subject) {
                    return 1;
                }
            }
            return 0;
        case 1:
            for (n = gCollectList.sentinel.prev; n != &gCollectList.sentinel; n = n->prev) {
                if (n->tag == c->subject) {
                    return 0;
                }
            }
            return 1;
        case 2:
            for (g = gGaribGpList.sentinel.next; g != &gGaribGpList.sentinel; g = g->next) {
                if (g->id == c->subject) {
                    for (s = g->list.sentinel.next; s != &g->list.sentinel; s = s->next) {
                        if (s->state != GARIB_HIDDEN) {
                            return 1;
                        }
                    }
                }
            }
            return 0;
        case 3:
            for (g = gGaribGpList.sentinel.next; g != &gGaribGpList.sentinel; g = g->next) {
                if (g->id == c->subject) {
                    for (s = g->list.sentinel.next; s != &g->list.sentinel; s = s->next) {
                        if (s->state != GARIB_HIDDEN) {
                            return 0;
                        }
                    }
                }
            }
            return 1;
        }
    case COND_VAR_EQ:
        if (c->subject >= 100) {
            return gPuzzleVars[c->subject - 100] == gPuzzleVars[c->value];
        }
        return gPuzzleVars[c->subject] == c->value;
    case COND_VAR_NE:
        if (c->subject >= 100) {
            return gPuzzleVars[c->subject - 100] != gPuzzleVars[c->value];
        }
        return gPuzzleVars[c->subject] != c->value;
    case COND_VAR_GT:
        if (c->subject >= 100) {
            return gPuzzleVars[c->subject - 100] > gPuzzleVars[c->value];
        }
        return gPuzzleVars[c->subject] > c->value;
    case COND_VAR_LT:
        if (c->subject >= 100) {
            return gPuzzleVars[c->subject - 100] < gPuzzleVars[c->value];
        }
        return gPuzzleVars[c->subject] < c->value;
    case COND_NMES_DEAD:
        if (c->value != 0) {
            for (i = 0; i < gNmeCount; i++) {
                if (gNmes[i].ai.unk19C == c->subject && gNmes[i].actor.unk22 != 0) {
                    return 0;
                }
            }
            return 1;
        }
        for (i = 0; i < gNmeCount; i++) {
            if (gNmes[i].ai.unk19C == c->subject && gNmes[i].actor.unk22 != 0) {
                return 1;
            }
        }
        return 0;
    case COND_ALWAYS:
        return 1;
    case COND_PLAYER_IN_BOX:
        return boxContains(c->volume, &gPlayerActor.pos);
    case COND_PLAYER_IN_CYLINDER:
        v.x = ((CondCyl *)c->volume)->x;
        v.z = ((CondCyl *)c->volume)->z;
        if (vecXZDist(&v, &gPlayerActor.pos) < ((CondCyl *)c->volume)->radius &&
                gPlayerActor.pos.y <= ((CondCyl *)c->volume)->top &&
            ((CondCyl *)c->volume)->bottom <= gPlayerActor.pos.y) {
            return 1;
        }
        return 0;
    case COND_PLAYER_IN_SPHERE:
        return vec3DistSq(&gPlayerActor.pos, c->volume) < ((CondSphere *)c->volume)->radius * ((CondSphere *)c->volume)->radius;
    case COND_BALL_IN_BOX:
        return boxContains(c->volume, &gBall.pos);
    case COND_BALL_IN_SPHERE:
        return vec3DistSq(&gBall.pos, c->volume) < ((CondSphere *)c->volume)->radius * ((CondSphere *)c->volume)->radius;
    case COND_CAMERA_IN_BOX:
        return boxContains(c->volume, &gCamEye.pos);
    case COND_CAMERA_IN_SPHERE:
        return vec3DistSq(&gCamEye.pos, c->volume) < ((CondSphere *)c->volume)->radius * ((CondSphere *)c->volume)->radius;
    default:
        break;
    }
    it = &gPlatList.sentinel;
    do {
        it = platFindNext(it, c->subject);
        if (it != NULL) {
            p = it;
            switch (c->kind) {
            case COND_PATH_STOPPED_AT:
                if (p->path->reached != c->value) {
                    return 0;
                }
                if (p->act.speed != 0.0f) {
                    return 0;
                }
                break;
            case COND_PATH_ARRIVES:
                if (c->value == -1) {
                    if (p->act.speed == 0.0f) {
                        return 0;
                    }
                    v.x = p->act.pos.x - p->path->stops[p->path->reached]->pos.x;
                    v.y = p->act.pos.y - p->path->stops[p->path->reached]->pos.y;
                    v.z = p->act.pos.z - p->path->stops[p->path->reached]->pos.z;
                    if (p->act.speed <= sqrtf(v.x * v.x + v.y * v.y + v.z * v.z)) {
                        return 1;
                    }
                    return 0;
                }
                if (p->path->reached != c->value ||
                    p->path->wait != p->path->stops[p->path->reached]->wait) {
                    return 0;
                }
                break;
            case COND_SPIN_STOPPED_AT:
                if (c->value == -1) {
                    if (p->spin->speed != 0.0f) {
                        return 0;
                    }
                } else {
                    if (((p->spin->nextStop + p->spin->numStops - 1) % p->spin->numStops != c->value)) {
                        return 0;
                    }
                    if (p->spin->speed != 0.0f) {
                        return 0;
                    }
                }
                break;
            case COND_SPIN_ARRIVES:
                if (((p->spin->nextStop + p->spin->numStops - 1) % p->spin->numStops != c->value) ||
                    p->spin->wait != p->spin->pause) {
                    return 0;
                }
                break;
            case COND_ORBIT_WAITING_AT:
                if (((p->orbit->nextStop + p->orbit->numStops - 1) % p->orbit->numStops != c->value) ||
                    p->orbit->wait == 0) {
                    return 0;
                }
                break;
            case COND_ORBIT_ARRIVES:
                if (((p->orbit->nextStop + p->orbit->numStops - 1) % p->orbit->numStops != c->value) ||
                    p->orbit->wait != p->orbit->pause) {
                    return 0;
                }
                break;
            case COND_PLAYER_ON:
                if ((gPlayerActor.col->plats[0] == p && c->value != 0) ||
                    (gPlayerActor.col->plats[0] != p && c->value == 0)) {
                    return 1;
                }
                return 0;
            case COND_PLAYER_ON_CHANGE:
                if ((c->value == 0 && gPlayerActor.col->plats[1] == p && gPlayerActor.col->plats[0] != p) ||
                    (gPlayerActor.col->plats[0] == p && gPlayerActor.col->plats[1] != p &&
                     (c->value == 1 ||
                         (c->value == 2 && gPlayer.stateFrames < 3 && gPlayerActor.stats->state == 0x13)))) {
                    return 1;
                }
                return 0;
            case COND_BALL_ON:
                if ((gBall.col->plats[0] == p && c->value != 0) ||
                    (gBall.col->plats[0] != p && c->value == 0)) {
                    return 1;
                }
                return 0;
            case COND_BALL_ON_CHANGE:
                if ((c->value != 0 && gBall.col->plats[0] == p && gBall.col->plats[1] != p) ||
                    (c->value == 0 && gBall.col->plats[1] == p && gBall.col->plats[0] != p)) {
                    return 1;
                }
                return 0;
            case COND_NME_ON:
                if (c->value != 0) {
                    for (i = 0; i < gNmeCount; i++) {
                        if (gNmes[i].actor.col->plats[0] == p) {
                            return 1;
                        }
                    }
                    return 0;
                }
                for (i = 0; i < gNmeCount; i++) {
                    if (gNmes[i].actor.col->plats[0] == p) {
                        break;
                    }
                }
                if (i != gNmeCount) {
                    return 0;
                }
                break;
            case COND_NME_ON_CHANGE:
                if (c->value != 0) {
                    for (i = 0; i < gNmeCount; i++) {
                        if (gNmes[i].actor.col->plats[0] == p &&
                                gNmes[i].actor.col->plats[1] != p) {
                            return 1;
                        }
                    }
                    return 0;
                }
                for (i = 0; i < gNmeCount; i++) {
                    if (gNmes[i].actor.col->plats[1] == p && gNmes[i].actor.col->plats[0] !=
                            p) {
                        return 1;
                    }
                }
                return 0;
            case COND_PLAYER_TOUCHES:
                if ((gPlayerActor.col->plats[2] == p && c->value != 0) ||
                    (gPlayerActor.col->plats[2] != p && c->value == 0)) {
                    return 1;
                }
                return 0;
            case COND_PLAYER_TOUCH_CHANGE:
                if ((c->value != 0 && gPlayerActor.col->plats[2] == p && gPlayerActor.col->plats[3] != p) ||
                    (c->value == 0 && gPlayerActor.col->plats[3] == p && gPlayerActor.col->plats[2] != p)) {
                    return 1;
                }
                return 0;
            case COND_BALL_TOUCHES:
                if ((gBall.col->plats[2] == p && c->value != 0) ||
                    (gBall.col->plats[2] != p && c->value == 0)) {
                    return 1;
                }
                return 0;
            case COND_BALL_TOUCH_CHANGE:
                if ((c->value != 0 && gBall.col->plats[2] == p && gBall.col->plats[3] != p) ||
                    (c->value == 0 && gBall.col->plats[3] == p && gBall.col->plats[2] != p)) {
                    return 1;
                }
                return 0;
            case COND_NME_TOUCHES:
                if (c->value != 0) {
                    for (i = 0; i < gNmeCount; i++) {
                        if (gNmes[i].actor.col->plats[2] == p) {
                            return 1;
                        }
                    }
                    return 0;
                }
                for (i = 0; i < gNmeCount; i++) {
                    if (gNmes[i].actor.col->plats[2] == p) {
                        break;
                    }
                }
                if (i != gNmeCount) {
                    return 0;
                }
                break;
            case COND_NME_TOUCH_CHANGE:
                if (c->value != 0) {
                    for (i = 0; i < gNmeCount; i++) {
                        if (gNmes[i].actor.col->plats[2] == p &&
                                gNmes[i].actor.col->plats[3] != p) {
                            return 1;
                        }
                    }
                    return 0;
                }
                for (i = 0; i < gNmeCount; i++) {
                    if (gNmes[i].actor.col->plats[3] == p && gNmes[i].actor.col->plats[2] !=
                            p) {
                        return 1;
                    }
                }
                return 0;
            case COND_AT_BOUND:
                if (c->value < 3) {
                    if (p->parent != NULL) {
                        if (VEC_AT(p->act.pos, c->value) - VEC_AT(p->parent->act.pos, c->value) !=
                                p->conf->bounds[c->value]) {
                            return 0;
                        }
                    } else {
                        if (VEC_AT(p->act.pos, c->value) != p->conf->bounds[c->value]) {
                            return 0;
                        }
                    }
                } else {
                    if (p->parent != NULL) {
                        if (VEC_AT(p->act.pos, c->value - 3) - VEC_AT(p->parent->act.pos, c->value - 3) !=
                                p->conf->bounds[c->value - 3] + p->conf->bounds[c->value]) {
                            return 0;
                        }
                    } else {
                        if (VEC_AT(p->act.pos, c->value - 3) != p->conf->bounds[c->value - 3] +
                                p->conf->bounds[c->value]) {
                            return 0;
                        }
                    }
                }
                break;
            case COND_REACHES_BOUND:
                if (c->value < 3) {
                    if (p->parent != NULL) {
                        if (ABS(VEC_AT(p->act.pos, c->value) - VEC_AT(p->parent->act.pos, c->value) -
                                p->conf->bounds[c->value]) > 0.0001 ||
                            ABS(VEC_AT(p->act.unk4C, c->value) - VEC_AT(p->parent->act.unk4C, c->value) -
                                p->conf->bounds[c->value]) <= 0.0001) {
                            return 0;
                        }
                    } else {
                        if (ABS(VEC_AT(p->act.pos, c->value) - p->conf->bounds[c->value]) > 0.0001 ||
                            ABS(VEC_AT(p->act.prevPos, c->value) - p->conf->bounds[c->value]) <= 0.0001) {
                            return 0;
                        }
                    }
                } else {
                    if (p->parent != NULL) {
                        if (ABS(VEC_AT(p->act.pos, c->value - 3) - VEC_AT(p->parent->act.pos, c->value -
                                3) - p->conf->bounds[c->value - 3] - p->conf->bounds[c->value]) > 0.0001 ||
                            ABS(VEC_AT(p->act.unk4C, c->value - 3) - VEC_AT(p->parent->act.unk4C, c->value -
                                3) - p->conf->bounds[c->value - 3] - p->conf->bounds[c->value]) <= 0.0001) {
                            return 0;
                        }
                    } else {
                        if (ABS(VEC_AT(p->act.pos, c->value - 3) - p->conf->bounds[c->value - 3] -
                                p->conf->bounds[c->value]) > 0.0001 ||
                            ABS(VEC_AT(p->act.prevPos, c->value - 3) - p->conf->bounds[c->value - 3] -
                                p->conf->bounds[c->value]) <= 0.0001) {
                            return 0;
                        }
                    }
                }
                break;
            case COND_NEVER:
                return 0;
            }
        }
    } while (it != NULL);
    return 1;
}

s32 actionHasCamAction(s16 a) {
    s32 r = 0;

    if (a == ACTION_CAM_BASE_HEIGHT || a == ACTION_CAM_WANT_DIST || a == 27 || a == ACTION_CAM_GLIDE || a == 29 || a == 30 ||
        a == 31 || a == 32 || a == ACTION_FOG || a == ACTION_SOUND || a == ACTION_BACKDROP) {
        r = 1;
    }
    return r;
}

s32 condHasCamCond(s16 a) {
    s32 r = 0;

    if (a == COND_ALWAYS || a == COND_PLAYER_IN_BOX || a == COND_PLAYER_IN_SPHERE || a == COND_BALL_IN_BOX || a == COND_BALL_IN_SPHERE || a == COND_CAMERA_IN_BOX ||
        a == COND_CAMERA_IN_SPHERE || a == COND_PLAYER_IN_CYLINDER) {
        r = 1;
    }
    return r;
}
