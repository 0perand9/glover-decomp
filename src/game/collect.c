/*
 * collect.c -- vram 0x8018B310-0x8018E380, 20 functions, 12400 bytes.
 *
 * Object 2 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 38, ROM 0xA600..0xA7D0
 * (vram 0x80109600..0x801097D0).  notes/TU_MAP.md's stamp oracle says a
 * file's literals begin at its "$Revision:" pair + 0x24, and
 * 0x80109624 is referenced by garibGpRelease -- the first
 * rodata-referencing function of this text range.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.
 *
 * LOWER SEAM 0x8018B310.  FILL -- 0x5C8B0200 at 0x8018B30C, see wind.c.
  tools/find_boundaries.py does NOT report this boundary: its is_code()
  tests only the primary opcode, so a word with a legal opcode and an
  illegal reserved field reads as code and the fill is discarded. The
  measurement and the proposed fix are in notes/BOUNDARY_CANDIDATES.md.
  collectAdd and collectFree are declared by hand in
  linker_scripts/symbol_addrs.txt: because the fill word ahead of them is
  not an instruction, spimdisasm gave up on the whole stretch and emitted
  0x8018B30C..0x8018B3B8 as one data blob.
 *
 * UPPER SEAM 0x8018E380.  FILL -- the 4 bytes at 0x8018E37C are the SN record "?str".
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
 * Nothing here is decompiled yet.  The point of the carve is that it can be:
 * a function in an uncarved blob cannot be worked at all, because its object's
 * rodata ownership and its neighbours are unknown.
 */

#include "common.h"
#include "types.h"
#include "actor.h"
#include "anim.h"
#include "ball.h"
#include "bullet.h"
#include "camera.h"
#include "collect.h"
#include "collide.h"
#include "debug.h"
#include "draw.h"
#include "game.h"
#include "input.h"
#include "jalloc.h"
#include "landload.h"
#include "light.h"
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
#include "savegame.h"
#include "screen.h"
#include "shadow.h"
#include "sound.h"
#include "texbank.h"
#include "text.h"
#include "wind.h"

/* THIS OBJECT'S UNINITIALISED GLOBALS: its .bss, vram [0x80299290,
 * 0x8029947C), in the order include/collect.h declares them (address
 * order; COMM_IN_ORDER keeps it). Owner by position: the block lies between
 * wind.c's wind list and spike.c's spike list, and this is the
 * only object with text between those two (notes/DATA_HIGH_EXTENTS.md). The
 * collectibles (0x104 bytes) end at 0x80299394; the two words follow; the
 * garib list goes on 8 by the global ladder. src/game/game.c reads the
 * first word as D_80299394[], the second as a scalar of its own. */
CollectList gCollectList;
s32 D_80299394[1];
s32 gGaribTotal;
GaribList gGaribGpList;

static void garibsUpdate(void);
static void collectsUpdate(void);
s32  crcString(u8 *name);

extern u8 *gPowerUpModels[];
/* The particle textures (src/game/particle.c), as far as this file's sprite
 * table needs them: records of 0x10 bytes whose head is a WidgetSub. */
extern Unk801F1B24 gPclTex[];

/* THIS OBJECT'S INITIALISED GLOBALS: its .data, vram [0x801EFD60,
 * 0x801EFDB8), DEFINED here in the ROM's order (glover.yaml;
 * notes/DATA_HIGH_EXTENTS.md has the extent's evidence, notes/STITCH_FREE.md
 * the rules). The order of these lines is the layout.
 *
 * The particle kind a garib throws (pclSpawn's first argument, in
 * garibsUpdate and once more below) and the third argument of the
 * combo sound (garibCollected, beside the pitch; 0x8C in the plain call). */
static s16 gGaribSparkle = 6;
static s16 D_801EFD62 = 145;
/* The four garib kinds' sprites, indexed by kind (sprAnimStart copies one
 * into the garib's sprite): each names one of the particle textures through
 * a cast, as the ROM holds the record's address. include/screen.h
 * declares it. */
WidgetDesc gGaribSprites[4] = {
    { (WidgetSub *)&gPclTex[12], 0, 4, 150, 150, 64, 64, 0, 0 },
    { (WidgetSub *)&gPclTex[35], 0, 0, 255, 255, 64, 64, 0, 0 },
    { (WidgetSub *)&gPclTex[19], 0, 4, 255, 255, 64, 64, 0, 0 },
    { (WidgetSub *)&gPclTex[36], 32, 4, 150, 150, 64, 64, 0, 0 },
};
/* The rest height of each kind (garibsUpdate). Four, one per kind: the
 * fourth is 0.0. */
static f32 gGaribRestHeight[4] = { 10.0f, 13.0f, 13.0f, 0.0f };
/* The combo timer and the combo count (garibsUpdate). */
static s16 gComboTimer = 0;
static s16 gComboCount = 0;
/* The pitch step per combo (garibsUpdate). This object's last .data, and
 * NOT DEFINED: it ends at 0x801EFDBA, off a word boundary, in front of fill
 * ("@Z.?se"), where a `data` filler cannot start; it stays in
 * main_data_r39z (the landload.c precedent). */
extern s16 gComboPitchStep;
/* The HUD sprite src/game/screen.c and src/game/game.c call ScreenSpr
 * D_80289320; garibsUpdate reads its position's x and y (0x8028932C, +0xC). */
extern Spr D_80289320;
int abs(int x);
void debrisBurst(s32 arg0, s32 arg1, s32 count, s32 arg3);
void powerUpStart(s32 arg0, s32 arg1);
void pclBurst(Vec3f *pos, s32 arg1, s32 arg2);

/* A texture's two palette words, as src/game/game.c reads them
 * (Unk8029F458). */
/* Actor.unkD8 as far as this file reaches into it: the contact records at
 * +0x58, src/game/player.c's layout. */
/* the ball's textures, by ball kind */
extern Texture *gGloveTex[2];      /* Glover's two skin textures; `void *` in src/game/player.c */
/* the ball kinds' behaviour records */
void playerToIdle(void);
void ballSetKind(s32 arg0);
void func_801B760C(Vec3f *v);

/* src/game/game.c's layouts. gSaveSlots[gSaveSlotIndex] is the current save
 * slot, unk11 its difficulty; gDifficulties[] is indexed by difficulty and unk02
 * is the score per extra life. */

/* Three separate registries live in this object, all the same circular
 * doubly-linked shape light.c and wind.c recovered byte-exact:
 * the List's own first two words are the sentinel's links, so (Node *)&list
 * is a usable node and the list is never empty-pointer-checked.
 *
 * The sentinel has to be declared as the whole Node rather than a two-word
 * stub, because `count` sits at the far end of it and the ROM reaches the
 * sentinel address by subtracting the count's offset from the count's own
 * address -- the "-0x100" at 0x8018B33C and the "-0xD8" at 0x8018B3E0. That
 * negative addiu only appears if the two are members of one object, so that
 * cse can treat the sentinel's address as a related value of the count's. */


/* --- registry C: node 0xD8 bytes, count at +0xD8 ------------------------- */
/* The groups src/game/landload.c (Group/Node2) and src/game/player.c
 * (ONode/INode) walk: each carries an inner list whose sentinel is the two
 * words at +8, and every inner element holds a sprite whose position is the
 * element's position (+0x24 = unk18.unk0C). */

extern f32 findFloor(void *arg0, void *arg1, void *arg2, void *arg3);


/* Appends at the tail. These two are the functions spimdisasm could not find:
 * the four bytes of linker fill ahead of collectAdd are not an instruction,
 * so it gave up on the whole stretch and emitted 0x8018B30C..0x8018B3B8 as one
 * data blob. They are declared in linker_scripts/symbol_addrs.txt.
 * collectAdd is non-static __inline: collectNew ends with an open-coded
 * copy of its body (0x8018DED8..0x8018DF24). */
__inline void collectAdd(Collect *n) {
    if (n->prev == NULL) {
        gCollectList.count++;
        n->next = &gCollectList.sentinel;
        n->prev = gCollectList.sentinel.prev;
        gCollectList.sentinel.prev->next = n;
        gCollectList.sentinel.prev = n;
    }
}

/* Unlinks, destroys the payload and frees the node. Non-static __inline:
 * collectsUpdate has an open-coded copy of the body (0x8018C0DC..0x8018C120).
 * jfree takes the
 * ADDRESS of the caller's pointer -- which is why the parameter is spilled to
 * 0x18($sp) in the branch's delay slot at 0x8018B368 -- and is the same
 * free-and-clear helper light.c calls the same way. */
__inline void collectFree(Collect *n) {
    if (n->prev != NULL) {
        gCollectList.count--;
        n->prev->next = n->next;
        n->next->prev = n->prev;
        actorFree(&n->act);
        jfree(&n);
    }
}

void collectListInit(void) {
    gCollectList.count = 0;
    gCollectList.sentinel.next = &gCollectList.sentinel;
    gCollectList.sentinel.prev = &gCollectList.sentinel;
}

/* The chained assignment is REQUIRED by the ROM, not chosen for score. The
 * store to the member at offset 0 is "sw $v1, -0xD8($v0)", i.e. addressed off
 * the count's base, while the store to the member at offset 4 is a separate
 * lui/%lo macro -- and because a macro is two instructions that gas at -O1
 * will not split, it cannot fill the jr's delay slot, which is why the ROM's
 * delay slot here is empty and the function is nine words rather than seven.
 * All three plain two-statement orders were measured and all three give the
 * second store as "-0xD4($v0)", one instruction, which gas then moves into
 * the delay slot: count/prev/next 5/9, count/next/prev 4/9, prev/next/count
 * 5/9. In "a = b = v" the outer assignment consumes the inner one's result, so
 * the address of `a` is materialised outside the sequence cse relates to $v0.
 * (The alternative that also reaches 9/9 -- declaring the +4 word as a
 * free-standing "extern NodeC *D_802993A4" while +0 stays a member -- is
 * rejected: garibGpAdd is byte-exact with it as a member, and two
 * declarations of one object in one TU is the move that got other candidates
 * thrown out.) */
void garibGpListInit(void) {
    gGaribGpList.count = 0;
    gGaribGpList.sentinel.next = gGaribGpList.sentinel.prev = &gGaribGpList.sentinel;
}

/* Registry C inserts at the HEAD, where B appends at the tail. */
void garibGpAdd(GaribGp *n) {
    if (n->next == NULL) {
        gGaribGpList.count++;
        n->prev = &gGaribGpList.sentinel;
        n->next = gGaribGpList.sentinel.next;
        gGaribGpList.sentinel.next->prev = n;
        gGaribGpList.sentinel.next = n;
    }
}

void garibGpRemove(GaribGp *n) {
    n->prev->next = n->next;
    n->next->prev = n->prev;
    gGaribGpList.count--;
}

void garibRingInit(GaribRing *l) {
    l->count = 0;
    l->sentinel.prev = &l->sentinel;
    l->sentinel.next = &l->sentinel;
}

/* The list alias `l` is read at five sites, and the ROM requires it: the
 * address &o->list is computed BEFORE the test (it is what fills the branch's
 * delay slot at 0x8018B494), which only happens if the expression is evaluated
 * outside the if. Spelled with every access as o->list.* the addiu lands after
 * the count increment and the delay slot stays empty, 4/14. */
void garibGpAddGarib(GaribGp *o, Garib *n) {
    GaribRing *l = &o->list;

    if (n->next == NULL) {
        l->count++;
        n->prev = &l->sentinel;
        n->next = l->sentinel.next;
        l->sentinel.next->prev = n;
        l->sentinel.next = n;
    }
}

/* THIS OBJECT NOW OWNS ITS .rodata RUN -- rcsid run 38, ROM 0xA600..0xA7D0,
 * declared as a ".rodata, collect.c" subsegment in glover.yaml.  So a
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
 * Until this was done the pair was a GLOBAL_ASM pragma for D_80109600.  The
 * function pragmas that remain carry their own literals, and inside an owned
 * block the order of the units in this .c is the order of the bytes. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

void garibGpRelease(s16 id, f32 height) {
    GaribGp *n;
    Garib *s;
    void *plat;

    for (n = gGaribGpList.sentinel.next; n != &gGaribGpList.sentinel; n = n->next) {
        if (n->id == id && (height != 0.0f || n->held == 1)) {
            if (height != 0.0f) {
                n->centre.y = height;
            }
            n->held = 0;
            for (s = n->list.sentinel.next; s != &n->list.sentinel; s = s->next) {
                if (s->state == GARIB_HIDDEN) {
                    s->size = 1.0f;
                    s->sizeTarget = 1.0f;
                    s->fallSpeed = 0;
                    sprAnimStart(&s->spr, &gGaribSprites[s->kind], 0);
                    sprLink(&s->spr, NULL);
                    if (height != 0.0f) {
                        s->spr.pos.y = height;
                    }
                    s->state = GARIB_LIVE;
                    if (s->unk0F == 0) {
                        s->height = findFloor(&s->spr.pos, &s->plane, &plat, 0);
                    }
                }
            }
        }
    }
}

/* dst = a - b. A static inline, and not the three statements written out at
 * its two uses in garibsUpdate: there the ROM reads each component of the
 * ball's and the player's position by its own address (lui/lwc1 %lo, nine
 * loads from 0x8018BA58 on) and has no register holding the object's address,
 * which is what an inlined pointer parameter bound to a constant gives
 * (integrate substitutes the constant into every MEM). Written out as
 * gBall.pos.x and so on, cse shares one base register for the
 * object's members, loop.c hoists it and the function runs out of registers
 * (485/597 by LCS, `who` spilled to the stack); through a pointer variable
 * the x component stays on a register (564/597). Whether the inline also
 * returned the squared length the ROM does not say: that form is
 * byte-identical. It has no out-of-line copy in this object. */
static __inline void vecSub(Vec3f *d, Vec3f *a, Vec3f *b) {
    d->x = a->x - b->x;
    d->y = a->y - b->y;
    d->z = a->z - b->z;
}

/* The garibs' frame update, per group (registry C) and per garib in it.
 *
 * gComboTimer is the combo timer and gComboCount the combo count: the count is
 * dropped when the timer runs out.
 *
 * 1. Every live garib (unk0D != 0; values above 1 count down to 1) records
 *    its squared distance from the camera, falls and bounces while its group
 *    is loose (unkD0 == 0) until the bounce is under half a unit, when it
 *    comes to rest (unk0D = -1), eases its size, and, for kind 2, sheds a
 *    circling particle a frame. The first garib of a group that is still
 *    falling carries the group's centre (unkC0.y) with it.
 * 2. Unless both the player and the ball are further from the group's centre
 *    than unkCC, every garib at 1 or -1 is tested against the nearer of the
 *    ball (radius * 1.5, worth double with gBallState.kind == 6) and the
 *    player, and collected within radius + 15: the combo count goes up by
 *    one for the player and two for the ball, the score and the particle
 *    depend on the count (10, 20, 50, 100, then 500, times the multiplier),
 *    and a garib of kind 1 or 2 scores 500 and counts towards gPlayerStats[3].
 *
 * What the ROM fixes that is not obvious:
 *  - `r` is one variable: the rest height looked up in the first pass
 *    (gGaribRestHeight[kind]) and the collecting radius in the second are both in
 *    $f22, and with two variables the second lands elsewhere (588/597).
 *  - the fall speed is clamped in an expression and then stored: the ROM
 *    has the -15.0 twice, as a double for the test and as a float for the
 *    value (0x8018B784, 0x8018B798), which is fold moving the conversion
 *    into the arms of `a > -15.0 ? a : -15.0`, and one store behind the
 *    merge (0x8018B7B0), which needs the temporary `vel`; assigned straight
 *    to the member there is a store in each arm.
 *  - `q`, the first pass's particle, is not `p`: the ROM uses the call's
 *    result where it is ($v0, 0x8018B99C) while `p` lives in $s1 across the
 *    second pass's calls; one variable for both is copied into $s1 here too.
 *  - `rPlayer` is read ahead of the comparison: 0x8018BB50 loads the
 *    player's radius between the compare and its branch and the taken path
 *    only copies it (0x8018BB60). Read inside the if it is one instruction
 *    short (586/597).
 *  - `best` is computed first and copied to `dBall` (add.s into $f20 at
 *    0x8018BACC, mov.s $f28,$f20 in the slot at 0x8018BADC).
 *  - READS OF UNASSIGNED LOCALS, each one the ROM's own. With
 *    gBallState.lostTimer set the ball block (0x8018BA58..0x8018BAE0) is skipped
 *    and `dPlayer < dBall` at 0x8018BB48 reads $f28 as an earlier garib left
 *    it; with the player in state 3 as well (branch at 0x8018BAF4) the
 *    radius test at 0x8018BB7C reads `r` ($f22) as the first pass left it,
 *    and `who` and `mult` ($s6, $s3) at 0x8018BBC0 and 0x8018BC6C likewise;
 *    and the fifth-garib test `best == dPlayer` at 0x8018BE0C reads $f24
 *    when the player block was skipped. */
static void garibsUpdate(void) {
    GaribGp *n;
    Garib *s;
    Vec3f v;
    Pcl *p;
    Pcl *q;
    s32 first;
    s32 who;
    s32 mult;
    s32 pitch;
    f32 r;
    f32 best;
    f32 dBall;
    f32 dPlayer;
    f32 rPlayer;
    f32 vel;

    if (gComboTimer == 0 || --gComboTimer == 0) {
        gComboCount = 0;
    }
    for (n = gGaribGpList.sentinel.next; n != &gGaribGpList.sentinel; n = n->next) {
        first = 1;
        for (s = n->list.sentinel.next; s != &n->list.sentinel; s = s->next) {
            if (s->state != GARIB_HIDDEN) {
                if (s->state >= 2) {
                    s->state--;
                }
                s->camDistSq = vec3DistSq(&s->spr.pos, &gCamEye.pos);
                r = gGaribRestHeight[s->kind];
                if (n->held == 0 && s->state != GARIB_LANDED) {
                    vel = (s->fallSpeed - gGravity > -15.0) ? s->fallSpeed - gGravity : -15.0;
                    s->fallSpeed = vel;
                    s->spr.pos.y += s->fallSpeed;
                    if (first) {
                        n->centre.y += s->fallSpeed;
                    }
                    if (s->unk0F == 0) {
                        s->height += s->fallSpeed;
                    }
                    if (s->height < r && s->fallSpeed <= 0.0f) {
                        s->fallSpeed = -s->fallSpeed * 0.7;
                        s->spr.pos.y += s->fallSpeed;
                        if (first) {
                            n->centre.y += s->fallSpeed;
                        }
                        if (s->unk0F == 0) {
                            s->height += s->fallSpeed;
                        }
                        if (((s->fallSpeed > 0.0f) ? s->fallSpeed : -s->fallSpeed) < 0.5) {
                            s->state = GARIB_LANDED;
                        }
                    }
                    first = 0;
                }
                s->size = s->size - (s->size - s->sizeTarget) / 2.0f;
                s->spr.scaleY = s->spr.scaleX = s->size * 64.0f;
                if (s->kind == GARIB_KIND_LIFE) {
                    v.x = 0.0f;
                    v.y = sineWave(5.0f, 0.0f, gModeFrames) * 5.0f;
                    v.z = 10.0f;
                    vec3RotateY(&v, &v, (f32)gModeFrames / 3.0);
                    v.x += s->spr.pos.x;
                    v.y += s->spr.pos.y;
                    v.z += s->spr.pos.z;
                    q = pclSpawn(gGaribSparkle, &v, &D_801ED3C4, 0, 0);
                    if (q != NULL) {
                        q->act.timer = q->life = q->spr.anim.desc.life = q->spr.anim.life = 10;
                    }
                }
            }
        }
        if (vec3Dist(&n->centre, &gPlayerActor.pos) > n->radius &&
            vec3Dist(&n->centre, &gBall.pos) > n->radius) {
            continue;
        }
        for (s = n->list.sentinel.next; s != &n->list.sentinel; s = s->next) {
            if (abs(s->state) == 1) {
                best = 100000.0f;
                if (gBallState.lostTimer == 0) {
                    r = gBall.radius * 1.5;
                    vecSub(&v, &gBall.pos, &s->spr.pos);
                    best = v.x * v.x + v.y * v.y + v.z * v.z;
                    dBall = best;
                    who = 2;
                    mult = 1;
                    if (gBallState.kind == 6) {
                        mult = 2;
                    }
                }
                if (gPlayerActor.stats->state != 3) {
                    vecSub(&v, &gPlayerActor.pos, &s->spr.pos);
                    dPlayer = v.x * v.x + v.y * v.y + v.z * v.z;
                    rPlayer = gPlayerActor.radius;
                    if (dPlayer < dBall) {
                        r = rPlayer;
                        best = dPlayer;
                        who = 1;
                        mult = 1;
                    }
                }
                if (best < (r + 15.0) * (r + 15.0)) {
                    s->state = GARIB_HIDDEN;
                    sprUnlink(&s->spr);
                    pclSpawn(5, &s->spr.pos, &D_801ED3C4, 0, 0);
                    if (who == 1) {
                        if (gComboCount < 5) {
                            gComboCount++;
                        }
                    } else {
                        if (gComboCount < 6) {
                            gComboCount += 2;
                        }
                    }
                    gComboTimer = 20;
                    if (s->kind != GARIB_KIND_PLAIN) {
                        if (gPlayerStats[PSTAT_HEALTH] < 3) {
                            gPlayerStats[PSTAT_HEALTH]++;
                            gHudMeters[2].value = 0x800;
                        }
                        p = pclSpawn(0x1B, &s->spr.pos, &D_801ED3C4, 0, 0);
                        scoreAdd(mult * 500);
                        gHudMeters[0].value = 0x800;
                        debrisBurst(D_80289320.pos.x, D_80289320.pos.y, 6, 0);
                        if (s->kind == GARIB_KIND_LIFE) {
                            gainLife();
                        } else {
                            garibCollected(&s->spr.pos, 0x80, 0x8C);
                        }
                    } else {
                        debrisBurst(D_80289320.pos.x, D_80289320.pos.y, 6, 0);
                        pitch = (gComboCount - 1) * gComboPitchStep + 0x80;
                        switch (gComboCount) {
                        case 1:
                            p = pclSpawn(0x17, &s->spr.pos, &D_801ED3C4, 0, 0);
                            scoreAdd(mult * 10);
                            break;
                        case 2:
                            p = pclSpawn(0x18, &s->spr.pos, &D_801ED3C4, 0, 0);
                            scoreAdd(mult * 20);
                            break;
                        case 3:
                            p = pclSpawn(0x19, &s->spr.pos, &D_801ED3C4, 0, 0);
                            scoreAdd(mult * 50);
                            break;
                        case 4:
                            p = pclSpawn(0x1A, &s->spr.pos, &D_801ED3C4, 0, 0);
                            scoreAdd(mult * 100);
                            break;
                        default:
                            if (best == dPlayer) {
                                pitch -= gComboPitchStep;
                                p = pclSpawn(0x1A, &s->spr.pos, &D_801ED3C4, 0, 0);
                                scoreAdd(mult * 100);
                            } else {
                                p = pclSpawn(0x1B, &s->spr.pos, &D_801ED3C4, 0, 0);
                                scoreAdd(mult * 500);
                            }
                            break;
                        }
                        if (mult == 1) {
                            garibCollected(&s->spr.pos, pitch, 0x8C);
                        } else {
                            garibCollected(&s->spr.pos, pitch, D_801EFD62);
                        }
                    }
                    if (p != NULL) {
                        p->act.pos.y += 6.0f;
                    }
                    if (mult == 2) {
                        p = pclSpawn(0x1C, &s->spr.pos, &D_801ED3C4, 0, 0);
                        if (p != NULL) {
                            p->act.pos.y -= 2.0f;
                        }
                    }
                }
            }
        }
    }
}

/* The pickups' frame update, three passes.
 *
 * 1. Every pickup spins. unk10 is its timer: positive while it is being
 *    collected (it shrinks over ten frames, bursts, scores 300 and is freed,
 *    or, with a respawn time in unk12, starts counting up from -unk12), and
 *    negative while it is away (it grows back over the last ten frames and
 *    becomes collectable at zero; a pickup with no target size holds one
 *    frame short of that). A collectable one eases its size towards unkF8 and
 *    act.unk26 towards unkFC, by half the difference and at most 15 a frame,
 *    and sheds a particle a frame circling it.
 * 2. Every collectable pickup within its radius of the player is taken:
 *    powerUpStart applies it at once when one of six conditions holds,
 *    otherwise the player goes to state 0x20 with the pickup's unk0E parked
 *    in gPlayer.unk556.
 * 3. The fifteen power-up timers at gPlayerStats[5..19] run down, and
 *    powerUpEnd ends an effect when its timer reaches 1.
 *
 * What the ROM fixes that is not obvious:
 *  - collectFree is open-coded at 0x8018C0DC..0x8018C120, its parameter
 *    spilled to 0x28($sp) for jfree as in the out-of-line copy, so it
 *    is `__inline` (not static) above, like collectAdd.
 *  - `f` is one float scratch for all three size computations and the
 *    brightness step. It is a single pseudo, so it gets the one register free
 *    at all its sites: the eased size is built in it from a load
 *    (0x8018C1C4, $f2, with the quotient in $f0), and that is why the two
 *    timer-driven sizes convert into $f2 as well (cvt.s.d $f2,$f0 at
 *    0x8018C0A4 and 0x8018C18C). With the eased size written as one
 *    expression of n->act.unkBC.x, or chained into the three members, the
 *    timer sizes convert into $f0 (354/366 and 358/366).
 *  - the act.unk26 step is converted to float in a statement of its own:
 *    0x8018C214 converts the step before 0x8018C21C converts act.unk26, and
 *    in one expression (`unk26 = (f32)unk26 - (f32)d`, or `-= (f32)d`) the
 *    left operand goes first (353/366 against 358). Which float it was held
 *    in the ROM does not say; reusing `f` and a variable of its own are
 *    byte-identical.
 *  - in the second pass the player's position is read through a pointer set
 *    at the top of the loop body. The ROM holds &gPlayerActor.pos in $s3,
 *    loaded ahead of the loop (0x8018C358), reads x through it (0x8018C398)
 *    and reads y and z by their own addresses (0x8018C3A4, 0x8018C3BC): that
 *    is cse folding `reg + 4` and `reg + 8` back to symbols while it knows
 *    what the register holds, which it can only do for a pointer set in the
 *    same block, and loop.c then moves the set out, which it only does for
 *    one outside the if. Spelled gPlayerActor.pos.x/.y/.z all three go
 *    through the register (335/366); with the pointer set inside the if the
 *    set stays in the loop (328/366).
 *  - the three position components are stored to `v` although nothing reads
 *    them back (0x8018C3AC, C4, DC): the body of vec3DistSq, written out. */
static void collectsUpdate(void) {
    Collect *n;
    Collect *next;
    Vec3f v;
    Pcl *p;
    f32 f;
    s32 d;
    s32 i;

    for (n = gCollectList.sentinel.prev; n != &gCollectList.sentinel; n = next) {
        next = n->prev;
        n->act.rot.y = angleWrap(n->act.rot.y - 0.2);
        eulerToQuat(&n->act.orient, &n->act.rot.x);
        if (n->timer > 0) {
            n->act.shadow->alphaTo = 0;
            n->timer--;
            f = (f32)n->timer * 0.7 / 10.0;
            n->act.scale.x = f;
            n->act.scale.y = f;
            n->act.scale.z = f;
            if (n->timer == 0) {
                pclBurst(&n->act.pos, 6, 0x13);
                scoreAdd(300);
                if (n->respawn == 0) {
                    collectFree(n);
                } else {
                    n->timer = -n->respawn;
                }
            }
        } else if (n->timer < 0) {
            n->timer++;
            if (-n->timer < 10) {
                if (n->size == 0.0f) {
                    n->timer--;
                } else {
                    f = (f32)(n->timer + 10) * 0.7 / 10.0;
                    n->act.scale.x = f;
                    n->act.scale.y = f;
                    n->act.scale.z = f;
                }
            }
            if (n->timer == 0) {
                n->active = 1;
                n->act.shadow->alphaTo = 0xFF;
            }
        }
        if (n->active != 0) {
            f = n->act.scale.x;
            f -= (f - n->size) / 2.0f;
            n->act.scale.x = f;
            n->act.scale.y = f;
            n->act.scale.z = f;
            d = (n->act.alpha - n->unkFC) / 2;
            if (d < -15) {
                d = -15;
            }
            if (d > 15) {
                d = 15;
            }
            f = d;
            n->act.alpha -= f;
            if (n->unkFC > 0) {
                v.x = 0.0f;
                v.y = sineWave(5.0f, 0.0f, gModeFrames) * 5.0f + randInt(5) - 2.0f;
                v.z = 14.0f;
                vec3RotateY(&v, &v, (f32)gModeFrames / 3.0);
                v.x += n->act.pos.x;
                v.y += n->act.pos.y;
                v.z += n->act.pos.z;
                p = pclSpawn(gGaribSparkle, &v, &D_801ED3C4, 0, 0);
                if (p != NULL) {
                    p->act.timer = p->life = p->spr.anim.desc.life = p->spr.anim.life = 10;
                }
            }
        }
    }
    for (n = gCollectList.sentinel.prev; n != &gCollectList.sentinel; n = n->prev) {
        Vec3f *pos = &gPlayerActor.pos;

        if (n->active == 1 && n->size != 0.0f && n->unkFC > 0) {
            v.x = pos->x - n->act.pos.x;
            v.y = pos->y - n->act.pos.y;
            v.z = pos->z - n->act.pos.z;
            if (v.x * v.x + v.y * v.y + v.z * v.z < n->radiusSq) {
                n->active = 0;
                n->timer = 10;
                n->act.shadow->alphaTo = 0;
                sfxPlayAt(0x93, &n->act.pos, 100, 0x80);
                gPlayerStats[PSTAT_CAST] = n->kind;
                gPlayerStats[24] = n->kind;
                if (gPlayer.otherGlove != 0 || gPlayerActor.stats->state == 0x21 || gBall.owner == &gPlayerActor ||
                    gGameState[0].level == 0x29 || n->kind == POWERUP_DEATH || n->kind == POWERUP_FROG || n->kind == POWERUP_RBLADES) {
                    powerUpStart(n->kind, n->time);
                } else {
                    playerSetState(0x20);
                    gPlayer.unk556 = n->time;
                }
            }
        }
    }
    for (i = 0; i < 15; i++) {
        if (gPlayerStats[5 + i] > 0) {
            if (gPlayerStats[5 + i] >= 2) {
                gPlayerStats[5 + i]--;
            } else {
                powerUpEnd(i);
            }
        }
    }
}

void collectiblesUpdate(void) {
    garibsUpdate();
    collectsUpdate();
}

/* Shape of actorLoadModel (draw.c). The second actor tested is
 * gBallState.unk020, which mirrors the player's gPlayer.unk1F8: the one
 * loaded second is turned to face away from the other. Non-static __inline:
 * powerUpStart has four open-coded copies, and they are why the turned
 * angle is stored through `a` (see there). The three unkBC
 * stores are separate statements: the ROM stores BC, C0, C4, and the chained
 * form gives C4, C0, BC. */
__inline void powerUpLoadModel(Actor *a, s32 idx, f32 scale) {
    if (a->model == NULL) {
        objFind(&a->model, crcString(gPowerUpModels[idx]), gPowerUpModels[idx], 1);
        actorAllocParts(a, 0);
        a->flags = 0x10004;
        a->kind = idx + 1000;
        a->orient = D_801ED3D0;
        a->scale.x = scale;
        a->scale.y = scale;
        a->scale.z = scale;
        if (a == &gPlayer.unk1F8 && gBallState.unk020.model != NULL) {
            a->rot.y = angleWrap(gBallState.unk020.rot.y + 3.141592654);
        } else if (a == &gBallState.unk020 && gPlayer.unk1F8.model != NULL) {
            a->rot.y = angleWrap(gPlayer.unk1F8.rot.y + 3.141592654);
        }
        actorLink(a);
    }
}

/* Takes power-up `kind` for `time` frames (the timers collectsUpdate runs
 * down are gPlayerStats[5 + kind]): a negative time is set as it is, a
 * positive one is added to a timer already running, and only a fresh timer
 * goes on to switch the effect on. Kinds 0..2 swap the model Glover carries
 * (gPlayer.unk1F8) and are remembered in gPlayerStats[22]; 3 recolours his
 * skin from the second texture; 4..6 change how he moves, 5 and 6 with a
 * model of their own (unk2DC, unk3C0); 7..12 change the ball's kind
 * (gActBeh[kind - 6], its textures and its four trail actors), 11 only
 * arming it the first time; 13 and 14 put the model on the ball's partner
 * actor (gBallState.unk020). -1 ends 7..12.
 *
 * What the ROM fixes that is not obvious:
 *  - powerUpLoadModel is open-coded four times (0x8018C9F8, 0x8018CB40,
 *    0x8018CF0C / 0x8018D050 cross-jumped, 0x8018D214), so it is `__inline`
 *    above, and its two turn-to-face arms store through `a`: here the arms'
 *    tails are cross-jumped into one call and one store (0x8018CC3C), which
 *    two different global lvalues do not allow (832 instructions for 807).
 *  - the pick-up effect `func_801B760C(pos); sfxPlayAt(0x92, pos, 100,
 *    200);` is written in each of cases 3..6; jump2 merges the four tails
 *    (0x8018CCE0).
 *  - `default` shares the block of kinds 0..2 and stands last: the block is
 *    the last in the ROM (0x8018D1DC), behind case 14.
 *  - D_8028FBB0 and D_802902D0 are arrays of two (include/player.h has
 *    the evidence, which is this function's and powerUpEnd's). */
void powerUpStart(s32 kind, s32 time) {
    s32 i;

    if (kind == 11 && gBallState.growth == 0.0f) {
        func_801B392C(5);
        *D_8029F438 = gBallTextures[5]->pixels;
        *D_8029F96C = gBallTextures[5]->palette;
        *D_8029F45C = gBallTextures[5]->pixels;
        *D_8029FA5C = gBallTextures[5]->palette;
        *D_8029F968 = gBallTextures[5]->pixels;
        *D_8029F5D0 = gBallTextures[5]->palette;
        gBallState.growth = 1.0f;
        gBall.beh = &gActBeh[5];
        for (i = 0; i < 4; i++) {
            gBallHitMarks[i].alpha = 0;
        }
        return;
    }
    if (kind > 0) {
        if (time < 0) {
            gPlayerStats[5 + kind] = time;
        } else if (gPlayerStats[5 + kind] != 0) {
            gPlayerStats[5 + kind] += time;
            return;
        } else {
            gPlayerStats[5 + kind] = time;
        }
    }
    switch (kind) {
    case -1:
        gBall.shadow->alphaTo = 0xFF;
        for (i = 7; i < 13; i++) {
            powerUpEnd(i);
        }
        break;
    case POWERUP_STICKY:
        gPlayer.unk4E8 = 0;
        gPlayerActor.flags |= 0xC000;
        *D_8028FBB0[0] = gGloveTex[1]->pixels;
        *D_8028FBB0[1] = gGloveTex[1]->pixels;
        if (D_802902D0[0] != NULL) {
            *D_802902D0[0] = gGloveTex[1]->palette;
        }
        if (D_802902D0[1] != NULL) {
            *D_802902D0[1] = gGloveTex[1]->palette;
        }
        func_801B760C(&gPlayerActor.pos);
        sfxPlayAt(0x92, &gPlayerActor.pos, 100, 200);
        break;
    case POWERUP_HERCULES:
        gPlayer.unk510 = 1;
        gPlayer.unk514 = 0;
        gPlayer.stateLock = 10;
        gPlayerActor.beh->mass = 18.0f;
        playerScaleSize(&gPlayerActor.col->spheres[0].unk1C, 13.0f);
        gPlayerActor.col->spheres[0].unk18 = gPlayerActor.col->spheres[0].unk1C;
        func_801B760C(&gPlayerActor.pos);
        sfxPlayAt(0x92, &gPlayerActor.pos, 100, 200);
        break;
    case POWERUP_FAST:
        gPlayerActor.beh->accel = 10.0f;
        gPlayerActor.beh->moveSpeed = 10.0f;
        powerUpLoadModel(&gPlayer.unk2DC, kind, 0.2f);
        func_801B760C(&gPlayerActor.pos);
        sfxPlayAt(0x92, &gPlayerActor.pos, 100, 200);
        break;
    case POWERUP_BLADES:
        powerUpEnd(POWERUP_STICKY);
        powerUpEnd(POWERUP_HERCULES);
        powerUpEnd(POWERUP_FAST);
        playerSetState(0x21);
        gPlayer.unk50C = 0;
        gPlayerActor.beh->accel = gPlayerActor.beh->accel * 0.2;
        powerUpLoadModel(&gPlayer.unk3C0, 0, 0.2f);
        gPlayer.unk3C0.owner = &gPlayerActor;
        gPlayer.unk3C0.scale.x = 0.15f;
        gPlayer.unk3C0.scale.y = 0.05f;
        gPlayer.unk3C0.scale.z = 0.15f;
        func_801B760C(&gPlayerActor.pos);
        sfxPlayAt(0x92, &gPlayerActor.pos, 100, 200);
        break;
    case 12:
        if (gBallState.growth != 0.0f) {
            actorThrowPieces(&gBall, D_8029F460, 8, 1.0f);
        }
        gCheatsOn &= ~0x80;
    case POWERUP_BOWLING:
    case POWERUP_POWER:
    case POWERUP_BEARING:
    case POWERUP_BEACH:
        powerUpEnd(11);
    case 11:
        if (gBallState.unk104 == 0) {
            func_801B392C(kind - 6);
            *D_8029F438 = gBallTextures[kind - 6]->pixels;
            *D_8029F96C = gBallTextures[kind - 6]->palette;
            *D_8029F45C = gBallTextures[kind - 6]->pixels;
            *D_8029FA5C = gBallTextures[kind - 6]->palette;
            *D_8029F968 = gBallTextures[kind - 6]->pixels;
            *D_8029F5D0 = gBallTextures[kind - 6]->palette;
        }
        gBall.flags &= ~gBall.beh->flags;
        gBall.beh = &gActBeh[kind - 6];
        gBall.flags |= gBall.beh->flags;
        gBall.col->spheres[0].unk1C = gBall.beh->sphereRadius;
        gBall.shadow->alphaTo = 0xFF;
        ballSetKind(kind - 6);
        if (gGameState[0].level == 0x1C) {
            gBall.damping = 1.0f;
        } else {
            gBall.damping = gBall.beh->damping;
        }
        if (kind == 12) {
            for (i = 0; i < 4; i++) {
                gBallHitMarks[i].alpha = 0;
            }
        } else {
            for (i = 0; i < 4; i++) {
                gBallHitMarks[i].alpha = 100;
            }
        }
        break;
    case POWERUP_BOOMER:
        nmeReleaseBall();
        D_801EFCFC = 0;
        gBall.flags = gActBeh[gBallState.kind].flags;
        powerUpEnd(POWERUP_VANISH);
        if (func_8015C4C8() == 0) {
            gBallState.unk1A = 50;
        }
        powerUpLoadModel(&gBallState.unk020, kind, 0.2f);
        break;
    case POWERUP_VANISH:
        nmeReleaseBall();
        D_801EFCFC = 0;
        gBall.flags = gActBeh[gBallState.kind].flags;
        powerUpEnd(POWERUP_BOOMER);
        if (func_8015C4C8() == 0) {
            gBallState.unk1A = 50;
        }
        powerUpLoadModel(&gBallState.unk020, kind, 0.2f);
        break;
    case POWERUP_RBLADES:
    case POWERUP_DEATH:
    case POWERUP_FROG:
    default:
        for (i = 0; i < 3; i++) {
            if (i != kind) {
                powerUpEnd(i);
            }
        }
        if (kind != 0) {
            powerUpLoadModel(&gPlayer.unk1F8, kind, 0.2f);
        }
        gPlayerStats[PSTAT_POTION] = kind;
        break;
    }
    if (gBall.beh->squashMax == 0.0f) {
        gBall.stats->squash.f = 0.0f;
    }
}

/* Ends power-up `kind`: the pickups of that kind that are away come back
 * in ten frames, its timer is cleared and what powerUpStart switched on is
 * undone. BulletKind 11 with the ball already armed (gBallState.growth) only puts
 * the ball back to the kind it had.
 *
 * What the ROM fixes that is not obvious:
 *  - case 6, `col`: the ROM loads gPlayerActor.col once (0x8018D914), stores
 *    zero through it and loads the float straight back through the same
 *    register (0x8018D91C, 0x8018D920). That is a pointer held in a variable
 *    and the ROM shows it apart from any score: written
 *    `gPlayerActor.col->... = 0.0f;` and then read through
 *    `gPlayerActor.col->...` again the pointer is loaded twice (609
 *    instructions for 607), because a store through a pointer drops every
 *    structure member cse has in its table, gPlayerActor.col with it -- as
 *    the ROM itself does three instructions earlier, where the `sh` to the
 *    flags makes it reload the same pointer; and as the innermost link of the
 *    chain the zero is one register and nothing is read back (605/607 by
 *    LCS). The store-then-load is src/game/platform.c's `act.unk74 = 0.0f;`
 *    idiom (platPathUpdate), where the base is a parameter. What the ROM does
 *    not show is the variable's type: an `f32 *` to the member is
 *    byte-identical.
 *  - the trail actors are reset with an ascending loop; loop.c reverses it
 *    (0x8018D544). Written descending the counter and the offset are two
 *    registers.
 *  - cases 3 and 4: the order of the stores to unrelated objects is not the
 *    ROM's order of statements; these are the orders, of 12 and 120 built,
 *    that give it. */
void powerUpEnd(s32 kind) {
    Vec3f pos;
    struct ActCol *col;
    Collect *n;
    s32 i;

    if (kind == 11 && gBallState.growth != 0.0f) {
        gBallState.growth = 0.0f;
        *D_8029F438 = gBallTextures[gBallState.kind]->pixels;
        *D_8029F96C = gBallTextures[gBallState.kind]->palette;
        *D_8029F45C = gBallTextures[gBallState.kind]->pixels;
        *D_8029FA5C = gBallTextures[gBallState.kind]->palette;
        *D_8029F968 = gBallTextures[gBallState.kind]->pixels;
        *D_8029F5D0 = gBallTextures[gBallState.kind]->palette;
        gBall.col->spheres[0].unk18 = gBall.col->spheres[0].unk1C = gActBeh[gBallState.kind].sphereRadius;
        gBall.beh = &gActBeh[gBallState.kind];
        if (gBall.beh->squashMax == 0.0f) {
            gBall.stats->squash.f = 0.0f;
        }
        for (i = 0; i < 4; i++) {
            gBallHitMarks[i].alpha = 100;
        }
        return;
    }
    if (gPlayerStats[5 + kind] != 0) {
        for (n = gCollectList.sentinel.prev; n != &gCollectList.sentinel; n = n->prev) {
            if (n->kind == kind && n->timer < 0) {
                n->timer = -11;
            }
        }
        gPlayerStats[5 + kind] = 0;
        switch (kind) {
        case POWERUP_DEATH:
            gPlayerStats[PSTAT_POTION] = POWERUP_NONE;
            gCheatsOn &= ~0x4000;
            gPlayer.unk1F8.model = NULL;
            actorUnlink(&gPlayer.unk1F8);
            break;
        case POWERUP_FROG:
            gPlayerStats[PSTAT_POTION] = POWERUP_NONE;
            gCheatsOn &= ~0x8000;
            gPlayer.unk1F8.model = NULL;
            actorUnlink(&gPlayer.unk1F8);
            break;
        case POWERUP_STICKY:
            *D_8028FBB0[0] = gGloveTex[0]->pixels;
            *D_8028FBB0[1] = gGloveTex[0]->pixels;
            if (D_802902D0[0] != NULL) {
                *D_802902D0[0] = gGloveTex[0]->palette;
            }
            if (D_802902D0[1] != NULL) {
                *D_802902D0[1] = gGloveTex[0]->palette;
            }
            gPlayerActor.flags &= ~0xC000;
            gPlayer.unk4E4 = 0;
            gPlayerActor.targetRot.z = gPlayerActor.rot.z = 0.0f;
            func_801B760C(&gPlayerActor.pos);
            break;
        case POWERUP_HERCULES:
            gPlayer.unk510 = 1;
            gPlayer.unk514 = 1;
            gPlayer.stateLock = 10;
            gPlayerActor.beh->mass = 10.0f;
            gPlayerActor.beh->accel = 5.0f;
            playerScaleSize(&gPlayerActor.col->spheres[0].unk1C, 13.0f);
            gPlayerActor.col->spheres[0].unk18 = gPlayerActor.col->spheres[0].unk1C;
            gPlayerActor.beh->moveSpeed = 7.0f;
            gPlayerActor.damping = 0.6f;
            D_8028FBCC = 0.6f;
            gCheatsOn &= ~0x10000;
            func_801B760C(&gPlayerActor.pos);
            break;
        case POWERUP_FAST:
            gPlayerActor.beh->moveSpeed = 7.0f;
            gCheatsOn &= ~0x20000;
            gPlayerActor.beh->accel = 5.0f;
            gPlayer.unk2DC.model = NULL;
            actorUnlink(&gPlayer.unk2DC);
            func_801B760C(&gPlayerActor.pos);
            break;
        case POWERUP_BLADES:
            if (gPlayer.deathTimer == 0) {
                if (gBall.owner == &gPlayerActor) {
                    playerSetState(3);
                } else {
                    playerToIdle();
                }
            }
            gPlayerActor.beh->accel = gPlayerActor.beh->accel / 0.2;
            gPlayer.unk3C0.model = NULL;
            actorUnlink(&gPlayer.unk3C0);
            gPlayerActor.flags |= 1;
            gBall.flags |= 1;
            gPlayerActor.col->spheres[0].flags |= 0x20;
            col = gPlayerActor.col;
            col->spheres[0].unk00.y = 0.0f;
            gPlayerActor.rot.x = gPlayerActor.targetRot.x = col->spheres[0].unk00.y;
            eulerToQuat(&gPlayerActor.orient, &gPlayerActor.rot.x);
            pos = gPlayerActor.pos;
            pos.y += 10.0f;
            func_801B760C(&pos);
            gPads[gPadPort].ignore[0] = 1;
            gPads[gPadPort].ignore[1] = 1;
            break;
        case POWERUP_BOWLING:
        case POWERUP_POWER:
        case POWERUP_BEARING:
        case POWERUP_BEACH:
        case 11:
        case 12:
            if (gBallState.unk104 == 0) {
                func_801B392C(0);
                *D_8029F438 = gBallTextures[0]->pixels;
                *D_8029F96C = gBallTextures[0]->palette;
                *D_8029F45C = gBallTextures[6]->pixels;
                *D_8029FA5C = gBallTextures[6]->palette;
                *D_8029F968 = gBallTextures[0]->pixels;
                *D_8029F5D0 = gBallTextures[0]->palette;
            }
            ballSetKind(0);
            gBall.flags &= ~gBall.beh->flags;
            gBall.beh = &gActBeh[0];
            gBall.flags |= gBall.beh->flags;
            gBall.col->spheres[0].unk1C = 9.0f;
            gBall.damping = gBall.beh->damping;
            for (i = 0; i < 4; i++) {
                gBallHitMarks[i].alpha = 100;
            }
            break;
        case POWERUP_BOOMER:
            gBallState.unk020.model = NULL;
            gCheatsOn &= ~0x40000;
            actorUnlink(&gBallState.unk020);
            gBallState.unk1A = 0;
            gBall.flags |= 1;
            break;
        case POWERUP_VANISH:
            gBallState.unk020.model = NULL;
            gCheatsOn &= ~0x80000;
            actorUnlink(&gBallState.unk020);
            if (gBall.radius <= 0.1 && gPlayer.deathTimer == 0) {
                powerUpEnd(POWERUP_POWER);
                powerUpEnd(POWERUP_BOWLING);
                powerUpEnd(POWERUP_BEACH);
                powerUpEnd(11);
                powerUpEnd(12);
                powerUpEnd(POWERUP_BEARING);
                gBall.col->spheres[0].unk1C = 9.0f;
                gBall.vel = D_801ED3C4;
                gBall.prevVel = D_801ED3C4;
                if (gPlayerStats[5 + POWERUP_BLADES] != 0) {
                    gBall.owner = &gPlayerActor;
                    gPlayer.unk23 = 0;
                    gBallState.ownerTimer = 0;
                } else {
                    gBall.pos = gPlayerActor.pos;
                    gBall.prevPos = gPlayerActor.pos;
                    gBall.unk4C = gPlayerActor.pos;
                    playerSetState(3);
                }
            }
            break;
        }
    }
}

void powerUpEndAll(void) {
    s32 i;

    for (i = 0; i < 15; i++) {
        powerUpEnd(i);
    }
}

Collect *collectNew(s16 kind, Vec3f *pos, s16 respawn, s16 time) {
    Collect *n;
    void *plat;

    n = jalloc(0x100, 1, "Collect");
    n->kind = kind;
    n->act.pos = *pos;
    n->respawn = respawn;
    n->time = time;
    objFind(&n->act.model, crcString(gPowerUpModels[n->kind]), NULL, 1);
    actorAllocParts(&n->act, 0xC);
    animPlay(&n->act, 0, 1, 0, 0.0f);
    n->size = 0.4f;
    n->act.scale.x = n->size;
    n->act.scale.y = n->size;
    n->act.scale.z = n->size;
    n->unkFC = 0x65;
    n->act.kind = 0x3D;
    n->act.orient = D_801ED3D0;
    n->radiusSq = 400.0f;
    n->active = 1;
    n->act.flags = 0x10104;
    n->act.shadow->groundDist = findFloor(&n->act.pos, &n->act.shadow->ground, &plat, 0);
    n->act.shadow->size = 10.0f;
    n->act.shadow->alphaTo = 0xFF;
    n->act.shadow->alphaStep = 0x1E;
    actorLink(&n->act);
    collectAdd(n);
    return n;
}

/* Extra life: lives up, flash the lives meter, two jingles. Non-static
 * __inline: scoreAdd open-codes it (with the lives address as a plain
 * %hi/%lo rather than the base register used here), and playerStateUpdate calls
 * this copy. */
__inline void gainLife(void) {
    gPlayerStats[PSTAT_LIVES]++;
    gHudMeters[3].value = 0x800;
    sfxPlay(0x8F, 100, 0x80, 0x80);
    sfxPlay(0x10D, 100, 0x80, 0x80);
}

void garibCollected(Vec3f *pos, s16 pitch, s16 sound) {
    sfxPlayAt(sound, pos, 100, pitch);
    if (++gPlayerStats[1] % 10 == 0 && gPlayerStats[PSTAT_HEALTH] < 3) {
        gPlayerStats[PSTAT_HEALTH]++;
        gHudMeters[2].value = 0x800;
    }
    if (gPlayerStats[1] % gDifficulties[gSaveSlots[gSaveSlotIndex].unk11].garibsPerLife == 0) {
        gainLife();
    }
    gHudMeters[0].value = 0x800;
    if (gPlayerStats[1] == gGaribTotal) {
        scoreAdd(5000);
        sfxPlayAt(0x110, &gPlayerActor.pos, 100, 0x80);
        if (gPlayer.otherGlove == 0 && gGameState[0].level != 0x13
            && gPlayerActor.stats->state != 0x14 && gPlayerActor.stats->state != 0x21
            && func_8015C4C8() == 0 && gPlayerActor.owner == NULL) {
            animPlay(&gPlayerActor, 0xD, 0, 0, 0.0f);
            gPlayerActor.targetRot.y = gCamEye.rot.y;
            gPlayerActor.stats->state = 0x29;
            gPlayer.stateLock = 0x3F5;
            playerLockInput(0x14);
            gPlayerActor.vel.x *= 0.5;
            gPlayerActor.vel.y *= 0.5;
            gPlayerActor.vel.z *= 0.5;
        }
    }
}

/* Adds to the score and awards a life each time it crosses a multiple of the
 * difficulty's interval. */
void scoreAdd(s32 points) {
    s32 interval;
    s32 score;

    interval = gDifficulties[gSaveSlots[gSaveSlotIndex].unk11].scorePerLife;
    score = gPlayerStats[0] + points;
    if (score / interval > gPlayerStats[0] / interval) {
        gainLife();
    }
    gPlayerStats[0] = score;
}
