/*
 * spike.c -- vram 0x8018E380-0x8018E660, 3 functions, 736 bytes.
 *
 * Object 3 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 39, ROM 0xA7D0..0xA810
 * (vram 0x801097D0..0x80109810).  notes/TU_MAP.md's stamp oracle says a
 * file's literals begin at its "$Revision:" pair + 0x24, and
 * 0x801097F4 is referenced by spikesUpdate -- the first
 * rodata-referencing function of this text range.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.
 *
 * LOWER SEAM 0x8018E380.  FILL -- "?str" at 0x8018E37C.
 *
 * UPPER SEAM 0x8018E660.  FILL -- "@QAEAAV1" at 0x8018E658, MSVC name mangling out of the
  Windows-hosted linker's own image.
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
#include "draw.h"
#include "game.h"
#include "landload.h"
#include "light.h"
#include "maths.h"
#include "menu.h"
#include "nme.h"
#include "nmeai.h"
#include "objbank.h"
#include "particle.h"
#include "platform.h"
#include "player.h"
#include "records.h"
#include "screen.h"
#include "shadow.h"
#include "sound.h"
#include "spike.h"
#include "texbank.h"
#include "text.h"
#include "wind.h"

/* THIS OBJECT'S UNINITIALISED GLOBAL: its .bss, the spike list at
 * [0x80299488, 0x80299498) (notes/DATA_HIGH_EXTENTS.md; include/variables.h
 * declares it). */
SpikeList gSpikeList;


void ballDestroy(void);
f32 sqrtf(f32 x);

/* THIS OBJECT NOW OWNS ITS .rodata RUN -- rcsid run 39, ROM 0xA7D0..0xA810,
 * declared as a ".rodata, spike.c" subsegment in glover.yaml.  So a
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
 * Until this was done the pair was two GLOBAL_ASM pragmas (D_801097D0 and the
 * four bytes splat cut off its tail as a float). */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* THIS OBJECT'S INITIALISED GLOBAL: its .data, the one word at 0x801EFDC0
 * (glover.yaml; notes/DATA_HIGH_EXTENTS.md). The reach spikesUpdate adds to
 * the player's radius; src/game/game.c reads it too. include/variables.h
 * declares it. */
s32 gSpikeReach = 20;

void spikesUpdate(void) {
    Spike *n;
    Actor *a;
    Vec3f pos;

    for (n = gSpikeList.sentinel.prev; n != &gSpikeList.sentinel; n = n->prev) {
        pos = n->plat->act.pos;
        for (a = gActors.sentinel.next; a != &gActors.sentinel; a = a->next) {
            if (a == &gPlayerActor) {
                if (VEC_LEN_XZ(&gPlayerActor.vel) > 1.6
                    || gPlayerActor.col->unk188 == 0) {
                    if (vec3Dist(&a->pos, &pos) < gPlayerActor.col->spheres[0].unk18 + 1.0 + gSpikeReach) {
                        playerDamage(0, 1);
                    }
                }
            } else if (a == &gBall) {
                if (gBallState.state != 2) {
                    if (vec3Dist(&a->pos, &pos) < gBall.radius + 1.0 + gSpikeReach) {
                        ballDestroy();
                    }
                }
            } else if (a->kind == 0x1C) {
                if (vec3Dist(&a->pos, &pos) < a->col->spheres[0].unk18 + 4.0 + gSpikeReach) {
                    nmeKill(&gNmes[a->stats->enemyIndex]);
                }
            }
        }
    }
}

void spikeListInit(void) {
    gSpikeList.count = 0;
    gSpikeList.sentinel.next = &gSpikeList.sentinel;
    gSpikeList.sentinel.prev = &gSpikeList.sentinel;
}

/* Appends at the tail. sentinel.prev is the tail and sentinel.next the head,
 * so (Spike *)&sentinel is itself a usable node and the list is never
 * null-checked. */
void spikeAdd(Spike *n) {
    if (n->prev == NULL) {
        gSpikeList.count++;
        n->next = &gSpikeList.sentinel;
        n->prev = gSpikeList.sentinel.prev;
        gSpikeList.sentinel.prev->next = n;
        gSpikeList.sentinel.prev = n;
    }
}
