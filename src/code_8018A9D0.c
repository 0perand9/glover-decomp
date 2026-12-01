/*
 * code_8018A9D0 -- vram 0x8018A9D0-0x8018B310, 5 functions, 2368 bytes.
 *
 * Object 1 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 37, ROM 0xA590..0xA600
 * (vram 0x80109590..0x80109600).  notes/TU_MAP.md's stamp oracle says a
 * file's literals begin at its "$Revision:" pair + 0x24, and
 * 0x801095B4 is referenced by func_8018AA60 -- the first
 * rodata-referencing function of this text range.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.
 *
 * LOWER SEAM 0x8018A9D0.  FILL -- the 8 bytes at 0x8018A9C8 are the SN object record "@streamb",
  carved as the asm subsegment main1f. Same record family as the
  "_imp_??_" that closes code_80188F90 just below.
 *
 * UPPER SEAM 0x8018B310.  FILL -- one word 0x5C8B0200 at 0x8018B30C. Opcode 0x17 is BGTZL, which
  requires rt == 0, and this has rt = 11, so the word is not an
  instruction; spimdisasm agrees and emits it as a .word carrying its own
  "invalid instruction" comment. check_boundaries.py: FILL, proof.
 *
 * WHY FOURTEEN.  Fourteen rcsid runs sit between code_80188F90's (run 36) and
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
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* One entry of the registry this object owns. The links are at +0x34/+0x38
 * rather than at the head of the record, which is why the sentinel below has
 * to be the whole Node and not a two-word stub: the list code dereferences
 * (Node *)&list, so &list must be 0x34 bytes BELOW the head pointer. That is
 * exactly the "-0x3C" in func_8018A9D0 and func_8018A9F8. */
typedef struct Node {
    /* 0x00 */ f32 unk00[3];
    /* 0x0C */ f32 unk0C[3];
    /* 0x18 */ Vec3f dir;
    /* 0x24 */ s32 unk24;
    /* 0x28 */ f32 unk28;
    /* 0x2C */ f32 unk2C;
    /* 0x30 */ s32 id;
    /* 0x34 */ struct Node *prev;
    /* 0x38 */ struct Node *next;
} Node;

/* Circular doubly-linked registry with an embedded sentinel, the same shape
 * code_80188F90 next door recovered byte-exact -- sentinel->next is the head
 * and sentinel->prev is the tail, so (Node *)&list is itself a usable node.
 *
 * count has to be a member rather than a free-standing global for the same
 * reason it does in code_80188F90: as a member its address is a related value
 * of the sentinel's, which is what lets cse form the sentinel pointer as
 * "&count - 0x3C" -- the negative addiu at 0x8018A9DC and 0x8018AA20. A bare
 * scalar gives a two-instruction lui/sw with no register to relate to and the
 * sentinel address is then materialised separately. */
typedef struct List {
    /* 0x00 */ Node sentinel;
    /* 0x3C */ s32 count;
} List;

extern List D_80299210;

/* The object's own rotation (Plat+0x2C; src/code_80179810.c's Spin): the
 * angles this frame and last. */
typedef struct PlatSpin {
    /* 0x00 */ u8    pad00[0x38];
    /* 0x38 */ Vec3f unk38;
    /* 0x44 */ Vec3f unk44;
} PlatSpin;

/* Plat+0x48, "Plat_Fan": a direction that turns with the platform's spin,
 * an on flag, a strength (its sign picks which actors it moves, by flag
 * 0x800 or 0x400) and three factors func_8018AA60 reads. */
typedef struct PlatFan {
    /* 0x00 */ Vec3f unk00;
    /* 0x0C */ s16   unk0C;
    /* 0x0E */ u8    pad0E[2];
    /* 0x10 */ f32   unk10;
    /* 0x14 */ f32   unk14;
    /* 0x18 */ f32   unk18;
    /* 0x1C */ f32   unk1C;
} PlatFan; /* 0x20 */

f32 sqrtf(f32 x);

#define ABS(x) ((x) > 0.0f ? (x) : -(x))


void func_8018A9D0(void) {
    D_80299210.count = 0;
    D_80299210.sentinel.next = &D_80299210.sentinel;
    D_80299210.sentinel.prev = &D_80299210.sentinel;
}

void func_8018A9F8(Node *n) {
    if (n->prev == NULL) {
        D_80299210.count++;
        n->next = &D_80299210.sentinel;
        n->prev = D_80299210.sentinel.prev;
        D_80299210.sentinel.prev->next = n;
        D_80299210.sentinel.prev = n;
        func_80149568(&n->dir);
    }
}

/* THIS OBJECT NOW OWNS ITS .rodata RUN -- rcsid run 37, ROM 0xA590..0xA600,
 * declared as a ".rodata, code_8018A9D0" subsegment in glover.yaml.  So a
 * function here writes its floating constants as ORDINARY C LITERALS and
 * fixup_asm appends them to that function's pool in first-use order with no
 * alignment, which is what the period assembler did; never as an extern,
 * which would make the constant a MEM instead of a CONST_DOUBLE and move it
 * to a different callee-saved FP register.  notes/MAIN1F_CARVE.md, "Carving
 * the rodata runs", has the mechanism.
 *
 * The pragma below carries the unreferenced 0x24-byte "$Revision:" pair at the
 * head of the run.  Nothing points at it, so rodata migration cannot place it
 * and splat drops it wherever its own ordering falls; it has to lead the
 * file's rodata by hand or every literal in the run lands 0x24 bytes early.
 * Every standalone D_* pragma in this file is an unreferenced or shared pool
 * entry, and they are listed ASCENDING BY RODATA ADDRESS along with the
 * function pragmas -- inside an owned block the order of the units in this .c
 * is the order of the bytes. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_8018A9D0/D_80109590.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018A9D0/D_801095B0.s")

void func_8018AA60(Plat *o) {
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

    if (o->unk48 == NULL) {
        return;
    }
    fan = o->unk48;
    spin = o->unk2C;
    if (spin != NULL) {
        if ((ang = spin->unk38.y - spin->unk44.y) != 0.0f) {
            func_801490AC(&fan->unk00, &fan->unk00, ang);
        } else if ((ang = spin->unk38.x - spin->unk44.x) != 0.0f) {
            func_8014915C(&fan->unk00, &fan->unk00, ang, 0);
        } else if ((ang = spin->unk38.z - spin->unk44.z) != 0.0f) {
            func_8014915C(&fan->unk00, &fan->unk00, ang, 2);
        }
    }
    if (fan->unk0C != 1) {
        return;
    }
    for (a = D_8026A148.sentinel.unk00; a != &D_8026A148.sentinel; a = a->unk00) {
        if ((fan->unk10 > 0.0f && (a->unk28 & 0x800)) || (fan->unk10 < 0.0f && (a->unk28 & 0x400))) {
            d.x = a->unk34.x - o->act.unk34.x;
            d.y = a->unk34.y - o->act.unk34.y;
            d.z = a->unk34.z - o->act.unk34.z;
            dot = d.x * fan->unk00.x + d.y * fan->unk00.y + d.z * fan->unk00.z;
            if (dot <= 0.0f) {
                continue;
            }
            func_80148CC8(&axis, &d, &fan->unk00, fan->unk1C);
            func_80149568(&axis);
            lim = axis.x * fan->unk00.x + axis.y * fan->unk00.y + axis.z * fan->unk00.z;
            if (fan->unk14 < lim) {
                distSq = d.x * d.x + d.y * d.y + d.z * d.z;
                dist = sqrtf(distSq);
                dot /= dist;
                if (dot <= 0.1 || distSq < a->unk30 * a->unk30) {
                    continue;
                }
                f = fan->unk10 * (lim - fan->unk14) / (distSq * dot * dot * (1.0f - fan->unk14));
                mass = a->unkD0->unk00 > 0.1 ? a->unkD0->unk00 : 0.1f;
                f *= 10.0f / mass;
                if (ABS(f * (fan->unk18 + 1.0f)) > 0.01) {
                    func_80149398(&push, &fan->unk00, 1.0f - fan->unk18, &d, fan->unk18 / dist);
                    func_80148CC8(&a->unk58, &a->unk58, &push, f);
                    vy = a->unk58.y;
                    if (vy > 15.0) {
                        vy = 15.0f;
                    }
                    a->unk58.y = vy;
                    a->unk28 |= 0x1000;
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
void func_8018AE5C(void) {
    Node *n;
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

    for (n = D_80299210.sentinel.prev; n != &D_80299210.sentinel; n = n->prev) {
        if (n->unk24 != 1) {
            continue;
        }
        if (D_802004E0 & 1) {
            for (i = 0; i < n->unk28; i++) {
                f = n->unk28 * (func_80147000(10) / 4.0f + 12.0f);
                life = 0;
                for (j = 0; j < 3; j++) {
                    if ((&n->dir.x)[j] == 0.0f) {
                        (&pos.x)[j] = func_80147000(n->unk0C[j]);
                    } else {
                        if (life < n->unk0C[j] / f) {
                            life = n->unk0C[j] / f;
                        }
                        if ((&n->dir.x)[j] < 0.0f) {
                            (&pos.x)[j] = n->unk0C[j];
                        } else {
                            (&pos.x)[j] = 0.0f;
                        }
                    }
                    (&pos.x)[j] += n->unk00[j];
                }
                p = func_801B66D4(0x10, &pos, &n->dir, 0, 0);
                if (p != NULL) {
                    p->act.unk58.x *= f;
                    p->act.unk58.y *= f;
                    p->act.unk58.z *= f;
                    p->act.unk24 = life;
                    if (func_80147000(2) == 0) {
                        p->unkE8.unk21 |= 2;
                    }
                }
            }
        }
        for (a = D_8026A148.sentinel.unk00; a != &D_8026A148.sentinel; a = a->unk00) {
            if (!(a->unk28 & 0x800)) {
                continue;
            }
            act = a;
            out = 3;
            mass = act->unkD0->unk00 > 0.1 ? act->unkD0->unk00 : 0.1f;
            for (i = 0; i < 3; i++) {
                if ((&act->unk34.x)[i] < n->unk00[i]) {
                    side[i] = -1;
                    out--;
                } else if (n->unk00[i] + n->unk0C[i] < (&act->unk34.x)[i]) {
                    side[i] = 1;
                    out--;
                } else {
                    side[i] = 0;
                }
            }
            if (out == 3) {
                func_80148CC8(&act->unk58, &act->unk58, &n->dir, n->unk28 * 10.0f / mass);
                act->unk28 |= 0x1000;
            } else if (out != 0) {
                for (j = 0; j < 3; j++) {
                    if (side[j] == 1) {
                        d[j] = (&act->unk34.x)[j] - n->unk00[j] - n->unk0C[j];
                    } else if (side[j] == -1) {
                        d[j] = n->unk00[j] - (&act->unk34.x)[j];
                    } else {
                        d[j] = 0.0f;
                    }
                }
                f = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
                if (f < n->unk2C) {
                    f = n->unk28 * (n->unk2C - f) * 10.0f / (n->unk2C * mass);
                    if (f > 0.01) {
                        func_80148CC8(&act->unk58, &act->unk58, &n->dir, f);
                        act->unk28 |= 0x1000;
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
 * reorg has to annul it. (Contrast func_8014308C, where the ROM's beql is NOT
 * reachable from C because the slot register is reset by a jal's own delay
 * slot and cc1 can prove annulling unnecessary.) */
Node *func_8018B2D4(Node *n, s32 id) {
    Node *p;

    for (p = n->prev; p != &D_80299210.sentinel; p = p->prev) {
        if (p->id == id) {
            return p;
        }
    }
    return NULL;
}
