/*
 * wind.c -- vram 0x8018A9D0-0x8018B310, 5 functions, 2368 bytes.
 *
 * Object 1 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 37, ROM 0xA590..0xA600
 * (vram 0x80109590..0x80109600).  notes/TU_MAP.md's stamp oracle says a
 * file's literals begin at its "$Revision:" pair + 0x24, and
 * 0x801095B4 is referenced by platFanUpdate -- the first
 * rodata-referencing function of this text range.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.
 *
 * LOWER SEAM 0x8018A9D0.  FILL -- the 8 bytes at 0x8018A9C8 are the SN object record "@streamb",
  carved as the asm subsegment main1f. Same record family as the
  "_imp_??_" that closes light.c just below.
 *
 * UPPER SEAM 0x8018B310.  FILL -- one word 0x5C8B0200 at 0x8018B30C. Opcode 0x17 is BGTZL, which
  requires rt == 0, and this has rt = 11, so the word is not an
  instruction; spimdisasm agrees and emits it as a .word carrying its own
  "invalid instruction" comment. check_boundaries.py: FILL, proof.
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
 * The point of the carve is that these can be decompiled: a function in an
 * uncarved blob cannot be worked at all, because its object's rodata
 * ownership and its neighbours are unknown.
 */

#include "common.h"
#include "types.h"
#include "actor.h"
#include "anim.h"
#include "draw.h"
#include "game.h"
#include "landload.h"
#include "light.h"
#include "maths.h"
#include "menu.h"
#include "nmetype.h"
#include "objbank.h"
#include "particle.h"
#include "platform.h"
#include "records.h"
#include "screen.h"
#include "sound.h"
#include "texbank.h"
#include "text.h"
#include "wind.h"

/* THIS OBJECT'S UNINITIALISED GLOBAL: its .bss, the wind list at
 * [0x80299210, 0x80299250) (notes/DATA_HIGH_EXTENTS.md; include/variables.h
 * declares it). */
WindList gWindList;


/* Plat+0x48, "Plat_Fan": a direction that turns with the platform's spin,
 * an on flag, a strength (its sign picks which actors it moves, by flag
 * 0x800 or 0x400) and three factors platFanUpdate reads. */

f32 sqrtf(f32 x);

#define ABS(x) ((x) > 0.0f ? (x) : -(x))


void windListInit(void) {
    gWindList.count = 0;
    gWindList.sentinel.next = &gWindList.sentinel;
    gWindList.sentinel.prev = &gWindList.sentinel;
}

void windAdd(Wind *n) {
    if (n->prev == NULL) {
        gWindList.count++;
        n->next = &gWindList.sentinel;
        n->prev = gWindList.sentinel.prev;
        gWindList.sentinel.prev->next = n;
        gWindList.sentinel.prev = n;
        vec3Normalize(&n->dir);
    }
}

/* THIS OBJECT NOW OWNS ITS .rodata RUN -- rcsid run 37, ROM 0xA590..0xA600,
 * declared as a ".rodata, wind.c" subsegment in glover.yaml.  So a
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
 * Until this was done the pair was two GLOBAL_ASM pragmas (D_80109590 and the
 * four bytes splat cut off its tail as a float). */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

void platFanUpdate(Plat *o) {
    PlatFan *fan;
    PlatSpin *spin;
    Actor *a;
    Vec3f push;
    Vec3f d;
    Vec3f axis;
    f32 ang;
    f32 dot;
    f32 lim;
    f32 distSq;
    f32 dist;
    f32 f;
    f32 mass;
    f32 vy;

    if (o->fan == NULL) {
        return;
    }
    fan = o->fan;
    spin = o->spin;
    if (spin != NULL) {
        if ((ang = spin->angle.y - spin->prevAngle.y) != 0.0f) {
            vec3RotateY(&fan->dir, &fan->dir, ang);
        } else if ((ang = spin->angle.x - spin->prevAngle.x) != 0.0f) {
            vec3RotateAxis(&fan->dir, &fan->dir, ang, 0);
        } else if ((ang = spin->angle.z - spin->prevAngle.z) != 0.0f) {
            vec3RotateAxis(&fan->dir, &fan->dir, ang, 2);
        }
    }
    if (fan->on != 1) {
        return;
    }
    for (a = gActors.sentinel.next; a != &gActors.sentinel; a = a->next) {
        if ((fan->strength > 0.0f && (a->flags & 0x800)) || (fan->strength < 0.0f && (a->flags & 0x400))) {
            d.x = a->pos.x - o->act.pos.x;
            d.y = a->pos.y - o->act.pos.y;
            d.z = a->pos.z - o->act.pos.z;
            dot = d.x * fan->dir.x + d.y * fan->dir.y + d.z * fan->dir.z;
            if (dot <= 0.0f) {
                continue;
            }
            vec3AddScaled(&axis, &d, &fan->dir, fan->unk1C);
            vec3Normalize(&axis);
            lim = axis.x * fan->dir.x + axis.y * fan->dir.y + axis.z * fan->dir.z;
            if (fan->unk14 < lim) {
                distSq = d.x * d.x + d.y * d.y + d.z * d.z;
                dist = sqrtf(distSq);
                dot /= dist;
                if (dot <= 0.1 || distSq < a->radius * a->radius) {
                    continue;
                }
                f = fan->strength * (lim - fan->unk14) / (distSq * dot * dot * (1.0f - fan->unk14));
                mass = a->beh->mass > 0.1 ? a->beh->mass : 0.1f;
                f *= 10.0f / mass;
                if (ABS(f * (fan->unk18 + 1.0f)) > 0.01) {
                    vec3Combine(&push, &fan->dir, 1.0f - fan->unk18, &d, fan->unk18 / dist);
                    vec3AddScaled(&a->vel, &a->vel, &push, f);
                    vy = a->vel.y;
                    if (vy > 15.0) {
                        vy = 15.0f;
                    }
                    a->vel.y = vy;
                    a->flags |= 0x1000;
                }
            }
        }
    }
}

/* Each frame, every registry entry with unk24 == 1 does two things: every
 * other frame it emits particles along dir from its box (corner unk00,
 * size unk0C), and it pushes every actor with flag 0x800
 * along dir -- in full inside the box, falling off over unk2C outside it.
 *
 * `act` is the ROM's, not a lever: 0x8018B09C copies the walk pointer
 * ($s1) into a second callee-saved register ($s0), and everything after the
 * flag test but the box loop uses the copy. One pointer for both, the copy
 * at the top of the body or before the test, and the push as an inline
 * helper were each built and do not match; the helper also cannot share
 * the box loop's counter with the emitter's, which the ROM does ($s3). */
void windUpdate(void) {
    Wind *n;
    Actor *a;
    Actor *act;
    Pcl *p;
    s8 side[3];
    f32 d[3];
    Vec3f pos;
    s32 i;
    s32 j;
    s32 life;
    s32 out;
    f32 f;
    f32 mass;

    for (n = gWindList.sentinel.prev; n != &gWindList.sentinel; n = n->prev) {
        if (n->on != 1) {
            continue;
        }
        if (gModeFrames & 1) {
            for (i = 0; i < n->strength; i++) {
                f = n->strength * (randInt(10) / 4.0f + 12.0f);
                life = 0;
                for (j = 0; j < 3; j++) {
                    if ((&n->dir.x)[j] == 0.0f) {
                        (&pos.x)[j] = randInt(n->size[j]);
                    } else {
                        if (life < n->size[j] / f) {
                            life = n->size[j] / f;
                        }
                        if ((&n->dir.x)[j] < 0.0f) {
                            (&pos.x)[j] = n->size[j];
                        } else {
                            (&pos.x)[j] = 0.0f;
                        }
                    }
                    (&pos.x)[j] += n->corner[j];
                }
                p = pclSpawn(0x10, &pos, &n->dir, 0, 0);
                if (p != NULL) {
                    p->act.vel.x *= f;
                    p->act.vel.y *= f;
                    p->act.vel.z *= f;
                    p->act.timer = life;
                    if (randInt(2) == 0) {
                        p->spr.flags |= 2;
                    }
                }
            }
        }
        for (a = gActors.sentinel.next; a != &gActors.sentinel; a = a->next) {
            if (!(a->flags & 0x800)) {
                continue;
            }
            act = a;
            out = 3;
            mass = act->beh->mass > 0.1 ? act->beh->mass : 0.1f;
            for (i = 0; i < 3; i++) {
                if ((&act->pos.x)[i] < n->corner[i]) {
                    side[i] = -1;
                    out--;
                } else if (n->corner[i] + n->size[i] < (&act->pos.x)[i]) {
                    side[i] = 1;
                    out--;
                } else {
                    side[i] = 0;
                }
            }
            if (out == 3) {
                vec3AddScaled(&act->vel, &act->vel, &n->dir, n->strength * 10.0f / mass);
                act->flags |= 0x1000;
            } else if (out != 0) {
                for (j = 0; j < 3; j++) {
                    if (side[j] == 1) {
                        d[j] = (&act->pos.x)[j] - n->corner[j] - n->size[j];
                    } else if (side[j] == -1) {
                        d[j] = n->corner[j] - (&act->pos.x)[j];
                    } else {
                        d[j] = 0.0f;
                    }
                }
                f = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
                if (f < n->falloff) {
                    f = n->strength * (n->falloff - f) * 10.0f / (n->falloff * mass);
                    if (f > 0.01) {
                        vec3AddScaled(&act->vel, &act->vel, &n->dir, f);
                        act->flags |= 0x1000;
                    }
                }
            }
        }
    }
}

/* Walks the registry backwards from n->prev looking for a node whose id
 * matches. The "beql" at 0x8018B2E0 is forced rather than chosen: its delay
 * slot zeroes the return value, which on the fall-through path would clobber
 * the sentinel address that the very next instruction copies into $a0, so
 * reorg has to annul it. (Contrast buildStatMtx, where the ROM's beql is NOT
 * reachable from C because the slot register is reset by a jal's own delay
 * slot and cc1 can prove annulling unnecessary.) */
Wind *windFindNext(Wind *n, s32 id) {
    Wind *p;

    for (p = n->prev; p != &gWindList.sentinel; p = p->prev) {
        if (p->id == id) {
            return p;
        }
    }
    return NULL;
}
