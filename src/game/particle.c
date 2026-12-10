/*
 * particle.c -- vram 0x801B6370-0x801B7B40, 10 functions, 6096 bytes.
 *
 * Object 12 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 48, ROM 0xCCC0..0xCDB0
 * (vram 0x8010BCC0..0x8010BDB0).  notes/TU_MAP.md's stamp oracle says a
 * file's literals begin at its "$Revision:" pair + 0x24, and
 * 0x8010BCE4 is referenced by pclInit -- the first
 * rodata-referencing function of this text range.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.
 *
 * LOWER SEAM 0x801B6370.  FILL -- 12 bytes at 0x801B6364.
 *
 * UPPER SEAM 0x801B7B40.  FILL -- 12 bytes at 0x801B7B34, "ta$5" -- a ".idata$5" fragment.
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
 * This is the particle system: pclInit sets it up, pclSpawn makes
 * a particle, and the functions behind them throw rings and bursts of them.
 */

#include "common.h"
#include "types.h"
#include "actor.h"
#include "anim.h"
#include "bullet.h"
#include "camera.h"
#include "draw.h"
#include "game.h"
#include "jalloc.h"
#include "landload.h"
#include "light.h"
#include "maths.h"
#include "menu.h"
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
#include "worldobj.h"

/* The particle kinds, 0x14 bytes each, indexed by Pcl.unkE5 (pclSpawn
 * stores its first argument there, clamped to 0x17). pclSpawn reads the
 * first five members: +0x00 into act.unk28, +0x04 plus a randInt roll
 * of +0x06 into unkE6, +0x08 into act.unk30, +0x0C into the scale. +0x10 is
 * the kind a dying particle is replaced by (pclRetire); 0x18 means none. */
typedef struct PclKind {
    /* 0x00 */ u32 actFlags;
    /* 0x04 */ u16 life;
    /* 0x06 */ s16 lifeRand;
    /* 0x08 */ f32 radius;
    /* 0x0C */ f32 unk0C;
    /* 0x10 */ s32 next;
} PclKind; /* 0x14 */


/* THIS OBJECT OWNS ITS .rodata RUN -- rcsid run 48, ROM 0xCCC0..0xCDB0,
 * declared as a ".rodata, particle.c" subsegment in glover.yaml.  So a
 * function here writes its floating constants as ORDINARY C LITERALS and
 * fixup_asm appends them to that function's pool in first-use order with no
 * alignment, which is what the period assembler did; never as an extern,
 * which would make the constant a MEM instead of a CONST_DOUBLE and move it
 * to a different callee-saved FP register.  notes/MAIN1F_CARVE.md, "Carving
 * the rodata runs", has the mechanism.
 *
 * Inside an owned block the order of the units in this .c is the order of
 * the bytes: the functions are listed ASCENDING BY RODATA ADDRESS. There
 * is no GLOBAL_ASM left in this file.
 *
 * The head of the run is the unreferenced "$Revision:" pair every source file
 * in this ROM emits, written as the two `#ident` lines it came from: cc1 puts
 * them at the head of .rdata, unlabelled and unaligned, 0x24 bytes
 * (src/game/input.c has the measurement, notes/STITCH_FREE.md the recipe).
 * They have to stay ahead of everything in this file that emits rodata. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* One animated texture of the particle system: a base name, the number of
 * frames and the frames' pictures. 0x10 bytes, 38 of them at 0x801F1B24
 * (`slti $v0,$s5,0x26` at 0x801B6534). Two other files step over the table by
 * the same stride and hand &unk00 to jfree (their Unk801F1B24 names
 * only that member). */
typedef struct PclTex {
    /* 0x00 */ s32 *frames;          /* the frames: sw at 0x801B6470; indexed at 0x801B6508 */
    /* 0x04 */ s16  count;          /* how many: lh at 0x801B63D4, sh at 0x801B6438 */
    /* 0x06 */ s16  fixedCount;          /* set when unk04 is given and not to be counted: lh at 0x801B63C8 */
    /* 0x08 */ char name[8];       /* the base name, sprintf's %s: 0x801B63F8 */
} PclTex; /* 0x10 */

/* THIS OBJECT'S INITIALISED GLOBALS: its .data, vram [0x801F1B20,
 * 0x801F20E4), DEFINED here in the ROM's order (glover.yaml carves the range
 * out of the old main_data_r18c; notes/DATA_HIGH_EXTENTS.md has the extent's
 * evidence, notes/STITCH_FREE.md the rules). The order of these lines is the
 * layout. A variable holding zero is in .data because the source gave it an
 * explicit `= 0`.
 *
 * Set to turn particles off: pclSpawn makes none. */
s32 gPclOff = 0;
/* The textures. The frames pointer is NULL in the ROM, and so is every
 * count but the one texture whose count is given (11: four frames of
 * "fardus", flagged in unk06 not to be counted); pclInit fills the rest
 * in at start-up. src/game/options.c points sprites at [33] and [34], and
 * src/game/menu.c and src/game/game.c release every [i].unk00. */
PclTex gPclTex[38] = {
    { NULL, 0, 0, "smoke" },
    { NULL, 0, 0, "smk" },
    { NULL, 0, 0, "plat" },
    { NULL, 0, 0, "ai_spl" },
    { NULL, 0, 0, "bstar" },
    { NULL, 0, 0, "glow" },
    { NULL, 0, 0, "newisp" },
    { NULL, 0, 0, "photon" },
    { NULL, 0, 0, "sfair" },
    { NULL, 0, 0, "fardus" },
    { NULL, 0, 0, "score" },
    { NULL, 4, 4, "fardus" },
    { NULL, 0, 0, "acard00" },
    { NULL, 0, 0, "ballg2" },
    { NULL, 0, 0, "popa" },
    { NULL, 0, 0, "popb" },
    { NULL, 0, 0, "egg" },
    { NULL, 0, 0, "tear" },
    { NULL, 0, 0, "p" },
    { NULL, 0, 0, "marble" },
    { NULL, 0, 0, "firea" },
    { NULL, 0, 0, "fireb" },
    { NULL, 0, 0, "splat" },
    { NULL, 0, 0, "heart" },
    { NULL, 0, 0, "star" },
    { NULL, 0, 0, "balls" },
    { NULL, 0, 0, "bubble" },
    { NULL, 0, 0, "glob" },
    { NULL, 0, 0, "eolgb" },
    { NULL, 0, 0, "eolcl" },
    { NULL, 0, 0, "trop00" },
    { NULL, 0, 0, "puff" },
    { NULL, 0, 0, "cross" },
    { NULL, 0, 0, "horn00" },
    { NULL, 0, 0, "note00" },
    { NULL, 0, 0, "ohno" },
    { NULL, 0, 0, "rgarib" },
    { NULL, 0, 0, "traj" },
};
/* What each kind's sprite animates from, indexed like gPclKinds
 * (`sll $v1,$a0,4` at 0x801B6920); it sits directly behind the 38 textures,
 * whose records its entries point at. The pointer is a WidgetSub * (a frames
 * pointer and a count, the head of a PclTex), so each entry names a texture
 * record through a cast: the ROM has the record's address, 0x801F1B24 +
 * k * 0x10, in the word (raw in the old blob; the four zero words of entry 4
 * are a kind with no sprite). */
WidgetDesc gPclSprites[24] = {
    { (WidgetSub *)&gPclTex[0], 0, 5, 160, 16, 32, 64, 1, 0 },
    { (WidgetSub *)&gPclTex[1], 32, 2, 160, 32, 96, 96, 1, 0 },
    { (WidgetSub *)&gPclTex[2], 0, 1, 128, 128, 32, 32, 0, 0 },
    { (WidgetSub *)&gPclTex[3], 0, 5, 248, 32, 54, 32, 1, 0 },
    { NULL, 0, 0, 0, 0, 0, 0, 0, 0 },
    { (WidgetSub *)&gPclTex[4], 0, 2, 255, 50, 96, 96, 1, 0 },
    { (WidgetSub *)&gPclTex[5], 16, 1, 255, 50, 96, 96, 1, 0 },
    { (WidgetSub *)&gPclTex[6], 16, 2, 255, 255, 64, 64, 1, 0 },
    { (WidgetSub *)&gPclTex[7], 0, 4, 255, 128, 80, 32, 1, 0 },
    { (WidgetSub *)&gPclTex[8], 0, 3, 255, 30, 128, 128, 1, 0 },
    { (WidgetSub *)&gPclTex[9], 32, 2, 200, 100, 112, 112, 1, 0 },
    { (WidgetSub *)&gPclTex[11], 0, 2, 255, 255, 96, 96, 1, 0 },
    { (WidgetSub *)&gPclTex[8], 0, 5, 255, 100, 128, 64, 1, 0 },
    { (WidgetSub *)&gPclTex[37], 0, 7, 128, 128, 32, 32, 1, 0 },
    { (WidgetSub *)&gPclTex[14], 0, 5, 255, 255, 64, 100, 0, 0 },
    { (WidgetSub *)&gPclTex[15], 0, 5, 255, 0, 2, 200, 1, 0 },
    { (WidgetSub *)&gPclTex[18], 0, 4, 255, 255, 64, 64, 1, 0 },
    { (WidgetSub *)&gPclTex[22], 16, 2, 255, 255, 64, 64, 0, 0 },
    { (WidgetSub *)&gPclTex[23], 16, 5, 255, 0, 64, 128, 1, 0 },
    { (WidgetSub *)&gPclTex[24], 0, 5, 255, 0, 64, 16, 1, 0 },
    { (WidgetSub *)&gPclTex[26], 0, 0, 155, 155, 32, 32, 1, 0 },
    { (WidgetSub *)&gPclTex[31], 0, 5, 255, 0, 48, 0, 1, 0 },
    { (WidgetSub *)&gPclTex[37], 0, 5, 255, 0, 32, 32, 1, 0 },
    { (WidgetSub *)&gPclTex[10], 0, 5, 255, 0, 64, 64, 1, 0 },
};
/* The kinds (see PclKind above). unk10 24 (0x18) is "none". */
PclKind gPclKinds[24] = {
    { 0x0, 20, 0, 5.0f, 0.7f, 24 },
    { 0x0, 0, 0, 5.0f, 0.9f, 24 },
    { 0x1, 20, 0, 5.0f, 0.8f, 24 },
    { 0x1, 20, 0, 5.0f, 0.8f, 24 },
    { 0x1, 13, 6, 5.0f, 0.87f, 24 },
    { 0x800000, 0, 0, 5.0f, 0.7f, 24 },
    { 0x0, 30, 8, 5.0f, 0.7f, 24 },
    { 0x0, 18, 8, 5.0f, 1.0f, 24 },
    { 0x40000091, 30, 10, 7.0f, 0.8f, 5 },
    { 0x0, 12, 0, 5.0f, 0.8f, 24 },
    { 0x0, 0, 0, 5.0f, 0.8f, 24 },
    { 0x0, 0, 0, 5.0f, 0.8f, 24 },
    { 0x800000, 6, 0, 5.0f, 1.0f, 24 },
    { 0x40000010, 60, 0, 5.0f, 1.0f, 5 },
    { 0x0, 3, 0, 0.0f, 1.0f, 24 },
    { 0x0, 4, 0, 0.0f, 1.0f, 24 },
    { 0x1000000, 20, 0, 0.0f, 1.0f, 24 },
    { 0x800000, 0, 0, 0.0f, 0.0f, 24 },
    { 0x0, 14, 10, 0.0f, 0.8f, 24 },
    { 0x800000, 8, 0, 0.0f, 0.0f, 24 },
    { 0x0, 1000, 5, 0.0f, 1.0f, 24 },
    { 0x0, 10, 5, 0.0f, 0.7f, 24 },
    { 0x0, 12, 0, 5.0f, 0.8f, 24 },
    { 0x0, 40, 0, 5.0f, 1.0f, 24 },
};

/* THIS OBJECT'S UNINITIALISED GLOBALS: its .bss, vram [0x8029FA80,
 * 0x802AA700), in the order include/variables.h declares them (address
 * order; the Makefile's COMM_IN_ORDER keeps it). The particles' ActBeh
 * records, one each: 120 * 0x50 bytes end where the pool begins, and the
 * pool, 120 * 0x120 bytes, ends at 0x802AA700 where worldobj.c's block
 * begins. */
ActBeh gPclBeh[120];
Pcl gPcls[120];

s32 crcString(char *name);
int sprintf(char *dst, const char *fmt, ...);

/* Sets the particle system up. Counts the frames of every texture whose
 * count is not given, by asking for "<name>01.bmp", "<name>02.bmp", ... until
 * one is missing; allocates one array for all the frames ("SFL_Tex") and
 * shares it out, binding each frame; then clears the 120 particles and gives
 * each its ActBeh.
 * `while (more == 1)`, not do-while: the 1 it is compared with is loaded in
 * the else arm (0x801B63E8), which is where loop.c leaves the invariant of a
 * loop entered at its test; a do-while's is hoisted to the top of the
 * function. The last loop counts in `n`: its counter is in $s1 like the two
 * frame counters, not in $s5 like `i`. */
void pclInit(void) {
    char name[0x100];
    s32 pic;
    s32 i;
    s32 n;
    s32 total;
    s32 more;

    total = 0;
    for (i = 0; i < 0x26; i++) {
        more = 1;
        if (gPclTex[i].fixedCount != 0) {
            total += gPclTex[i].count;
        } else {
            n = 0;
            while (more == 1) {
                sprintf(name, "%s%02d.bmp", gPclTex[i].name, n + 1);
                texFind((void **)&pic, crcString(name), 0);
                if (pic == 0) {
                    more = 0;
                } else {
                    n++;
                }
            }
            gPclTex[i].count = n;
            total += n;
        }
    }
    gPclTex[0].frames = jalloc(total * 4, 0, "SFL_Tex");
    for (i = 0; i < 0x26; i++) {
        if (i != 0) {
            gPclTex[i].frames = gPclTex[i - 1].frames + gPclTex[i - 1].count;
        }
        if (gPclTex[i].count != 0) {
            for (n = 0; n < gPclTex[i].count; n++) {
                sprintf(name, "%s%02d.bmp", gPclTex[i].name, n + 1);
                texFind((void **)&pic, crcString(name), 1);
                gPclTex[i].frames[n] = pic;
            }
        }
    }
    for (n = 0; n < 120; n++) {
        gPcls[n].inUse = 0;
        memZero((u8 *)&gPcls[n].act, 0xE4);
        gPcls[n].act.beh = &gPclBeh[n];
        gPcls[n].act.kind = 3;
        gPcls[n].act.damping = 0.7f;
        gPcls[n].act.beh->spinDamping = 1.0f;
        gPcls[n].act.flags = 5;
        gPcls[n].act.beh->mass = 0.0f;
        gPcls[n].act.beh->maxSpeed = 10.0f;
        gPcls[n].act.beh->bounce = 0.9f;
        gPcls[n].act.beh->minSpeed = 0.2f;
        gPcls[n].act.beh->slopeLimit = 0.1f;
        gPcls[n].act.beh->damping = gPcls[n].act.damping;
        gPcls[n].act.beh->squashMax = 0.0f;
        gPcls[n].act.orient = D_801ED3D0;
        gPcls[n].act.scale.x = 1.0f;
        gPcls[n].act.scale.y = 1.0f;
        gPcls[n].act.scale.z = 1.0f;
        gPcls[n].spr.next = NULL;
    }
}

/* Makes a particle of the given kind at `pos`, moving by `vel`, and returns
 * it; NULL when particles are off, when the place is too far from the camera
 * (1500 units, except in level 0x28) or behind it, or when the pool is full.
 * `arg4` is a particle to reuse instead of taking a free one
 * (pclRetire passes the dying one); `arg3` is the sprite the new one is
 * linked behind. Kinds from 0x17 up are kind 0x17 drawn with frame
 * kind - 0x17.
 * The four chained assignments are the ROM's store order (right to left):
 * unkD0->unk18 before unk70, unkE4 before unk22, unkE6 before unk24, and
 * the collision radii +0x74 before +0x70. */
Pcl *pclSpawn(s32 kind, Vec3f *pos, Vec3f *vel, s32 arg3, s32 arg4) {
    Pcl *p = (Pcl *)arg4;
    s32 i;

    if (gPclOff != 0) {
        return NULL;
    }
    if (gGameState[0].level != 0x28) {
        if (vec3DistSq(&gCamEye.pos, pos) > 2250000.0f) {
            return NULL;
        }
    }
    if (!actorFacesPoint(&gCamEye, pos, 3.1415927f)) {
        return NULL;
    }
    if (p == NULL) {
        i = 0;
        while (gPcls[i].inUse != 0) {
            i++;
        }
        if (i >= 0x78) {
            return NULL;
        }
        p = &gPcls[i];
    }
    p->act.vel = *vel;
    if (kind >= 0x17) {
        p->kind = 0x17;
        p->act.vel.y = 1.0f;
    } else {
        p->kind = kind;
        p->spr.anim.frame = 0;
    }
    p->act.model = NULL;
    p->act.rot.x = 0.0f;
    p->act.rot.y = 0.0f;
    p->act.rot.z = 0.0f;
    p->act.scale.x = 1.0f;
    p->act.scale.y = 1.0f;
    p->act.scale.z = 1.0f;
    p->act.radius = gPclKinds[p->kind].radius;
    p->act.flags = gPclKinds[p->kind].actFlags;
    p->act.damping = p->act.beh->damping = gPclKinds[p->kind].unk0C;
    p->act.pos = *pos;
    p->act.prevPos = *pos;
    p->act.unk22 = p->inUse = 1;
    p->act.timer = p->life = gPclKinds[p->kind].life + randInt(gPclKinds[p->kind].lifeRand);
    if (gPclSprites[p->kind].frames != NULL && gPclSprites[p->kind].frames->frames != NULL) {
        sprAnimStart(&p->spr, &gPclSprites[p->kind], p->life);
        if (kind >= 0x17) {
            p->spr.anim.frame = kind - 0x17;
            p->spr.pic = p->spr.anim.desc.frames->frames[p->spr.anim.frame];
        }
        p->spr.b = p->spr.g = p->spr.r = 0xFF;
        p->spr.offsetX = -p->spr.pic->width / 2;
        p->spr.offsetY = -p->spr.pic->height / 2;
        p->spr.pos = p->act.pos;
        sprLink(&p->spr, (Spr *)arg3);
    } else {
        p->spr.pic = NULL;
        p->spr.anim.desc.mode = 0;
        p->act.alpha = 0x64;
    }
    if (p->act.flags & 0x18) {
        actorAllocParts(&p->act, 2);
        p->act.col->spheres[0].unk18 = p->act.col->spheres[0].unk1C = p->act.radius;
    }
    if (p->kind == 0xD) {
        actorAllocParts(&p->act, 0x18);
    }
    return p;
}

/* Retires a particle: replaces it by its kind's successor (PclKind.unk10),
 * or frees it when there is none (0x18).
 * `__inline` without `static`: pclUpdateAll below has this body open-coded
 * twice (0x801B6C6C and 0x801B7000) and the ROM has the function itself here
 * as well. */
__inline void pclRetire(Pcl *p) {
    if (gPclKinds[p->kind].next != 0x18) {
        p->inUse = 0;
        sprUnlink(&p->spr);
        pclSpawn(gPclKinds[p->kind].next, &p->act.pos, &D_801ED3C4, 0, (s32)p);
    } else {
        sprUnlink(&p->spr);
        actorUnlink(&p->act);
        p->inUse = 0;
        if (p == gPlayer.unk518) {
            gPlayer.unk518 = NULL;
        }
        actorFreeBlocks(&p->act, 0x1E);
    }
}

void pclRing(Vec3f *pos, s32 n, f32 y);
void actorUpdate(Actor *a);

/* The particles' frame. For each one in use: a kind 0xD particle sheds a
 * kind 0x16 one of its own colour; a particle whose kind has frames but
 * which has no picture is retired at once; otherwise kind 4 shrinks, the
 * sprite follows the actor, the actor is moved (actorUpdate) unless flag
 * 0x800000 says not to, kind 0x14 pulses its size and wanders, and the
 * lifetime in act.unk24 counts down -- at zero kind 4 bursts (one kind 0
 * particle, or a ring of three and a double-size one) and the particle is
 * retired.
 * Retiring is pclRetire, open-coded at both places: it is `__inline`
 * above, and its out-of-line copy is still in the ROM for other files. */
void pclUpdateAll(void) {
    Vec3f v;
    Pcl *q;
    s32 i;
    f32 f;
    Vec3f *s;

    for (i = 0; i < 120; i++) {
        if (gPcls[i].inUse) {
            if (gPcls[i].kind == 0xD) {
                q = pclSpawn(0x16, &gPcls[i].act.pos, &D_801ED3C4, 0, 0);
                if (q != NULL) {
                    q->spr.r = gPcls[i].spr.r;
                    q->spr.g = gPcls[i].spr.g;
                    q->spr.b = gPcls[i].spr.b;
                }
            }
            if (gPclSprites[gPcls[i].kind].frames != NULL && gPclSprites[gPcls[i].kind].frames->frames != NULL &&
                gPcls[i].spr.pic == NULL) {
                pclRetire(&gPcls[i]);
            } else {
                if (gPcls[i].kind == 4) {
                    /* Through a pointer: the ROM forms the scale's address once
                     * (lui/addiu/addu $v0 at 0x801B6D24) and reads and writes
                     * 0/4/8 off it. Spelled gPcls[i].act.unkBC.x like the
                     * velocity below, each of the six accesses is its own
                     * symbol-plus-index, nine words longer. */
                    s = &gPcls[i].act.scale;
                    s->x *= 0.94;
                    s->y *= 0.94;
                    s->z *= 0.94;
                }
                if (gPcls[i].spr.pic != NULL) {
                    gPcls[i].spr.pos = gPcls[i].act.pos;
                }
                if (!(gPcls[i].act.flags & 0x800000)) {
                    actorUpdate(&gPcls[i].act);
                }
                if (gPcls[i].kind == 0x14) {
                    f = sineWave(10.0f, gPcls[i].act.timer * 6, 0) * 7.0f;
                    gPcls[i].spr.scaleX = f + 32.0f;
                    gPcls[i].spr.scaleY = 32.0f - f;
                    if (randInt(3) == 1) {
                        v.x = 0.7f;
                        v.z = 0.0f;
                        vec3RotateY(&v, &v, gModeFrames);
                        gPcls[i].act.vel.x *= 0.5;
                        gPcls[i].act.vel.z *= 0.5;
                        gPcls[i].act.vel.x += v.x;
                        gPcls[i].act.vel.z += v.z;
                    }
                }
                if (gPcls[i].act.timer > 0) {
                    gPcls[i].act.timer--;
                    if (gPcls[i].act.timer == 0) {
                        if (gPcls[i].kind == 4) {
                            if (gPcls[i].act.flags & 0x2000) {
                                pclSpawn(0, &gPcls[i].act.pos, &D_801ED3C4, 0, 0);
                            } else {
                                pclRing(&gPcls[i].act.pos, 3, 5.0f);
                                q = pclSpawn(0, &gPcls[i].act.pos, &D_801ED3C4, 0, 0);
                                if (q != NULL) {
                                    q->spr.scaleX *= 2;
                                    q->spr.scaleY *= 2;
                                    q->spr.anim.desc.scaleStart *= 2;
                                    q->spr.anim.desc.scaleEnd *= 2;
                                }
                            }
                        }
                        pclRetire(&gPcls[i]);
                    }
                }
            }
        }
    }
}

void pclRingScaled(Vec3f *pos, s32 n, f32 y, f32 scale) {
    Vec3f v;
    f32 step;
    f32 ang;
    s32 i;
    f32 r;
    Pcl *p;

    step = 6.283185308 / n;
    ang = randInt(6);
    /* A variable, not a literal in the loop: the ROM loads the 4.0f (D_8010BD44, before blez $s2 at 0x801B718C)
     * BEFORE the duplicated loop-entry test, where loop.c never hoists a
     * literal.  Landed by owner ruling 2026-12-01. */
    r = 4.0f;
    for (i = 0; i < n; i++) {
        v = D_801ED3C4;
        v.x = r * scale;
        vec3RotateY(&v, &v, ang);
        v.y = y;
        ang = angleWrap(ang + step);
        p = pclSpawn(0, pos, &v, 0, 0);
        if (p != NULL) {
            if (i & 1) {
                p->spr.flags |= 4;
            }
            p->spr.scaleX *= scale;
            p->spr.scaleY *= scale;
            p->spr.anim.desc.scaleEnd *= scale;
            p->spr.anim.desc.scaleStart *= scale;
        }
    }
}

void pclRing(Vec3f *pos, s32 n, f32 y) {
    Vec3f v;
    f32 step;
    f32 ang;
    s32 i;
    f32 r;
    Pcl *p;

    step = 6.283185308 / n;
    ang = randInt(6);
    /* A variable, not a literal in the loop: the ROM loads the 4.0f (D_8010BD54, before blez $s2 at 0x801B73C0)
     * BEFORE the duplicated loop-entry test, where loop.c never hoists a
     * literal.  Landed by owner ruling 2026-12-01. */
    r = 4.0f;
    for (i = 0; i < n; i++) {
        v = D_801ED3C4;
        v.x = r;
        vec3RotateY(&v, &v, ang);
        v.y = y;
        ang = angleWrap(ang + step);
        p = pclSpawn(0, pos, &v, 0, 0);
        if (p != NULL && (i & 1)) {
            p->spr.flags |= 4;
        }
    }
}

void pclRingRandom(Vec3f *pos, s32 n, f32 y) {
    Vec3f v;
    f32 step;
    f32 ang;
    s32 i;
    f32 r;
    Pcl *p;

    step = 6.283185308 / n;
    ang = randInt(6);
    /* A variable, not a literal in the loop: the ROM loads the 4.0f (D_8010BD60, before blez $s2 at 0x801B7510)
     * BEFORE the duplicated loop-entry test, where loop.c never hoists a
     * literal.  Landed by owner ruling 2026-12-01. */
    r = 4.0f;
    for (i = 0; i < n; i++) {
        v = D_801ED3C4;
        v.x = r + randInt(3);
        vec3RotateY(&v, &v, ang);
        v.y = y + randInt(9);
        ang = angleWrap(ang + step);
        p = pclSpawn(3, pos, &v, 0, 0);
        if ((i & 1) && p != NULL) {
            p->spr.flags |= 2;
        }
    }
}

void func_801B760C(Vec3f *pos) {
    Vec3f v;
    Vec3f d;
    s32 i;

    d.x = gCamEye.pos.x - pos->x;
    d.y = gCamEye.pos.y - pos->y;
    d.z = gCamEye.pos.z - pos->z;
    vec3Normalize(&d);
    d.x *= 5.0f;
    d.y *= 5.0f;
    d.z *= 5.0f;
    d.x += pos->x;
    d.y += pos->y;
    d.z += pos->z;
    for (i = 0; i < 6; i++) {
        v = D_801ED3C4;
        v.x = 6.0f;
        v.y = 3.0f;
        vec3RotateY(&v, &v, i);
        colourPuffSpawn(&d, &v, 4.0f);
    }
}

void pclBurst(Vec3f *pos, s32 n, s16 kind) {
    Vec3f v;
    f32 step;
    f32 ang;
    s32 i;
    f32 r;
    Pcl *p;

    step = 6.283185308 / n;
    ang = (f32)randInt(0x3E) / 10.0;
    /* A variable, not a literal in the loop: the ROM loads the 4.0f (D_8010BD80, before blez $s3 at 0x801B77FC)
     * BEFORE the duplicated loop-entry test, where loop.c never hoists a
     * literal.  Landed by owner ruling 2026-12-01. */
    r = 4.0f;
    for (i = 0; i < n; i++) {
        v = D_801ED3C4;
        v.x = r;
        vec3RotateY(&v, &v, ang);
        v.y = (randInt(10) / 40.0f + 1.0f) * 10.0f;
        ang += step;
        p = pclSpawn(kind, pos, &v, 0, 0);
        if (kind == 0x13 && p != NULL) {
            p->act.flags &= ~0x800000;
            p->act.damping = 0.9f;
            p->act.beh->damping = 0.9f;
            p->act.vel.y = 8.0f;
            p->act.vel.x *= 2;
            p->act.vel.z *= 2;
            p->spr.anim.desc.scaleStart *= 2;
            p->spr.anim.desc.scaleEnd *= 2;
            p->spr.scaleX *= 2;
            p->spr.scaleY *= 2;
        }
    }
}

void pclRing5(Vec3f *pos, f32 y) {
    Vec3f v;
    Vec3f dir;
    f32 step;
    f32 ang;
    s32 i;
    Pcl *p;

    step = 6.283185308 / 5;
    ang = randInt(6);
    for (i = 0; i < 5; i++) {
        v.x = 16.0f;
        v.z = 0.0f;
        vec3RotateY(&v, &v, ang);
        v.y = y;
        vecXZCopy(&dir, &v);
        dir.x *= 0.2;
        dir.y = 0.0f;
        dir.z *= 0.2;
        v.x += pos->x;
        v.y += pos->y;
        v.z += pos->z;
        ang += step;
        p = pclSpawn(0, &v, &dir, 0, 0);
        if (p != NULL) {
            if (i & 1) {
                p->spr.flags |= 2;
            }
            p->spr.scaleX *= 2;
            p->spr.scaleY *= 2;
            p->spr.anim.desc.scaleEnd *= 2;
            p->spr.anim.desc.scaleStart *= 2;
        }
    }
}
