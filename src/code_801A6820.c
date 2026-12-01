/*
 * code_801A6820 -- vram 0x801A6820-0x801A8E30, 16 functions, 9744 bytes.
 *
 * Object 8 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 44, ROM 0xC0E0..0xC200
 * (vram 0x8010B0E0..0x8010B200).  notes/TU_MAP.md's stamp oracle says a
 * file's literals begin at its "$Revision:" pair + 0x24, and
 * 0x8010B104 is referenced by func_801A6844 -- the first
 * rodata-referencing function of this text range.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.
 *
 * LOWER SEAM 0x801A6820.  FILL -- 12 bytes at 0x801A6814.
 *
 * UPPER SEAM 0x801A8E30.  FILL -- 8 bytes at 0x801A8E28, " . `.ida" -- the tail of a PE ".idata"
  section name. Also labelled a function by splat and also containing no
  jr $ra.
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
 * Nothing here is decompiled yet.  The point of the carve is that it can be:
 * a function in an uncarved blob cannot be worked at all, because its object's
 * rodata ownership and its neighbours are unknown.
 */

#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"


/* PtclList is in include/structs.h; the declaration is still here because
 * src/code_8011C7F0.c (held) declares this address as a 4-byte link of its
 * own, so include/variables.h cannot carry it yet. */
extern PtclList D_8029F170;

typedef struct Gfx {
    /* 0x00 */ u32 w0;
    /* 0x04 */ u32 w1;
} Gfx;

/* As src/code_8010E0D0.c and src/code_8011C7F0.c declare it. */
typedef struct Fog {
    /* 0x00 */ u8  r;
    /* 0x01 */ u8  g;
    /* 0x02 */ u8  b;
    /* 0x03 */ u8  enable;
    /* 0x04 */ s16 min;
    /* 0x06 */ s16 max;
} Fog;

extern Gfx *D_80202240;
extern Fog  D_801ED400;

/* The display-list macros func_801A7AC4 uses, in the shape of
 * src/code_8014A5C0.c's: each declares its own block-local Gfx pointer, which
 * is what lets every command be addressed off the first one and the two arms
 * of the fog test be cross-jumped into one tail. */
#define gDPPipeSync(pkt)                                                    \
{                                                                           \
    Gfx *_g = (Gfx *)(pkt);                                                 \
    _g->w0 = 0xE7000000;                                                    \
    _g->w1 = 0;                                                             \
}

#define gDPSetRenderMode(pkt, mode)                                         \
{                                                                           \
    Gfx *_g = (Gfx *)(pkt);                                                 \
    _g->w0 = 0xB900031D;                                                    \
    _g->w1 = (u32)(mode);                                                   \
}

#define gDPSetCombine(pkt, muxs0, muxs1)                                    \
{                                                                           \
    Gfx *_g = (Gfx *)(pkt);                                                 \
    _g->w0 = 0xFC000000 | ((muxs0) & 0xFFFFFF);                             \
    _g->w1 = (u32)(muxs1);                                                  \
}

#define gDPSetPrimColor(pkt, m, l, r, g, b, a)                              \
{                                                                           \
    Gfx *_g = (Gfx *)(pkt);                                                 \
    _g->w0 = 0xFA000000 | (((m) & 0xFF) << 8) | ((l) & 0xFF);               \
    _g->w1 = (((r) & 0xFF) << 24) | (((g) & 0xFF) << 16) |                  \
             (((b) & 0xFF) << 8) | ((a) & 0xFF);                            \
}

/* The chained assignment with `next` inner is required. The value
 * &sentinel == &D_8029F170 goes into $v0 and is then both the value stored and
 * the base for the offset-0 store; the offset-4 store is a separate lui/%lo
 * macro that cse never relates to $v0. Two plain statements make cc1 anchor on
 * whichever member is written first and address the other off it, which is
 * seven instructions rather than the ROM's nine: prev-then-next 6/9,
 * next-then-prev 2/9, and putting the count first 2/9. */
void func_801A6820(void) {
    D_8029F170.sentinel.prev = D_8029F170.sentinel.next = &D_8029F170.sentinel;
    D_8029F170.count = 0;
}

/* THIS OBJECT NOW OWNS ITS .rodata RUN -- rcsid run 44, ROM 0xC0E0..0xC200,
 * declared as a ".rodata, code_801A6820" subsegment in glover.yaml.  So a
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
#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/D_8010B0E0.s")

s32 func_801A6844(Ptcl *p, Vec3f *pos, Vec3f *vel, f32 arg3, f32 arg4, s32 arg5, s32 arg6, s32 arg7) {
    Quat q;

    if (p->unk0C != NULL && vel == NULL) {
        return 0;
    }
    p->unk88 = arg7;
    p->unk08 = arg5;
    p->unk38 = arg3;
    p->unk3C = arg3;
    p->unk34 = 0.2f;
    p->unk14 = *pos;
    if (vel != NULL) {
        p->unk20 = *vel;
    } else {
        p->unk20.x = 0;
        p->unk20.y = 1.0f;
        p->unk20.z = 0;
    }
    p->unk31 = arg6;
    p->unk40 = arg4;
    p->unk42 = 0;
    p->unk8A = 5;
    if (p->unk31 & 4) {
        p->unk30 = 80;
    } else {
        p->unk30 = 250;
    }
    if (p->unk31 & 0x10) {
        p->unk2F = 0;
    } else {
        p->unk2F = p->unk30;
    }
    p->unk2C = 255;
    p->unk2D = 255;
    p->unk2E = 255;
    if (p->unk0C != NULL) {
        p->unk14.x -= p->unk0C->act.unk34.x;
        p->unk14.y -= p->unk0C->act.unk34.y;
        p->unk14.z -= p->unk0C->act.unk34.z;
        p->unk10 = vel;
        q.w = p->unk0C->act.unk9C.w;
        q.xyz.x = -p->unk0C->act.unk9C.xyz.x;
        q.xyz.y = -p->unk0C->act.unk9C.xyz.y;
        q.xyz.z = -p->unk0C->act.unk9C.xyz.z;
        func_801499A0(&p->unk14, &p->unk14, &q);
    }
    return 1;
}

void func_801A6FC0(Ptcl *o);

void func_801A69F8(Ptcl *p) {
    Ptcl *it;
    s32 best;

    best = 0;
    for (it = D_8029F170.sentinel.prev; it != &D_8029F170.sentinel; it = it->prev) {
        if (it->unk08 == p->unk08) {
            break;
        }
    }
    if (it == &D_8029F170.sentinel) {
        it = D_8029F170.sentinel.prev;
    }
    if (p->prev == NULL) {
        D_8029F170.count++;
        p->prev = it;
        p->next = it->next;
        it->next->prev = p;
        it->next = p;
        if (D_8029F170.count > 40) {
            for (it = D_8029F170.sentinel.prev; it != &D_8029F170.sentinel; it = it->prev) {
                if ((it->unk31 & 2) && best < it->unk42) {
                    best = it->unk42;
                    p = it;
                }
            }
            func_801A6FC0(p);
        }
    }
}

/* Unlinks a record and frees it. `inline`: func_801A6B5C carries a full copy
 * of this body, down to `p` being stored to a fresh stack slot (0x801A6BAC) so
 * that its address can go to func_80141720, and -O2 does not inline on its
 * own. */
inline void func_801A6AEC(Ptcl *p) {
    if (p->prev != NULL) {
        p->next->prev = p->prev;
        p->prev->next = p->next;
        D_8029F170.count--;
        p->prev = NULL;
    }
    if (p == D_8028FBD8.unk558) {
        D_8028FBD8.unk558 = NULL;
    }
    func_80141720(&p);
}

/* Counts down every record's +0x8B and frees the ones that reach zero. */
void func_801A6B5C(void) {
    Ptcl *p;
    Ptcl *next;

    for (p = D_8029F170.sentinel.prev; p != &D_8029F170.sentinel; p = next) {
        next = p->prev;
        if (p->unk8B != 0) {
            if (--p->unk8B == 0) {
                func_801A6AEC(p);
            }
        }
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/func_801A6C24.s")

void func_801A6FC0(Ptcl *o) {
    o->unk2F = 0;
    o->unk8B = 5;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/func_801A6FD0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/D_8010B114.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/func_801A7360.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/func_801A76CC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/func_801A77D8.s")

/* No andi on `alpha`: the parameter is a u8, which the callers have already
 * narrowed (an s16 member reaches it as `lbu` of its low byte). */
void func_801A7AC4(u8 alpha) {
    gDPPipeSync(D_80202240++);
    if (D_801ED400.enable) {
        gDPSetRenderMode(D_80202240++, 0xC8104B50);
        gDPSetCombine(D_80202240++, 0x1317FF, 0xFFFE7E38);
    } else {
        gDPSetRenderMode(D_80202240++, 0x00504B50);
        gDPSetCombine(D_80202240++, 0x119623, 0xFF2FFFFF);
    }
    gDPSetPrimColor(D_80202240++, 0, 0, 0xFF, 0xFF, 0xFF, alpha);
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/func_801A7B8C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/func_801A8528.s")

void func_801A8794(void) {
    func_8013CEEC();
    func_8013A874();
    func_8013A284();
    func_8013A1F4();
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/func_801A87CC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801A6820/D_8010B1F0.s")
