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
 * Fifteen of the sixteen functions are C.  func_801A7B8C is still
 * GLOBAL_ASM.
 */

#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"
#include "PR/gbi.h"


/* PtclList is in include/structs.h; the declaration is still here because
 * src/code_8011C7F0.c (held) declares this address as a 4-byte link of its
 * own, so include/variables.h cannot carry it yet. */
extern PtclList D_8029F170;

/* As src/code_8010E0D0.c and src/code_8011C7F0.c declare it. */

/* Actor.unkD8: its hit spheres, which func_801A8528 indexes 1-based by the
 * shadow's unk50 (0x34 + i*0x24 off the record), and the two ends
 * func_801A87CC reads (src/code_80165340.c's view has all four). */
struct ActCol {
    /* 0x000 */ struct ObjPlane *unk000[4]; /* what it touches; [0] is read at 0x801A8A10 */
    /* 0x010 */ u8  pad010[0x48];
    /* 0x058 */ Hit unk058[8];
    /* 0x178 */ Plat *unk178[4];            /* what it stands on; [0]: lw 0x178 at 0x801A8A98 */
};

/* The nested list at D_802993A0, as src/code_80182090.c walks it (`Group`,
 * `Node2`): an outer list whose nodes carry an inner list, sentinel at +8. */
typedef struct Node2 {
    /* 0x00 */ struct Node2 *prev;
    /* 0x04 */ struct Node2 *next;
    /* 0x08 */ u8    pad08[5];
    /* 0x0D */ s8    unk0D;
    /* 0x0E */ u8    pad0E;
    /* 0x0F */ u8    unk0F;
    /* 0x10 */ f32   unk10;
    /* 0x14 */ u8    pad14[0xC];
    /* 0x20 */ Src   *unk20;
    /* 0x24 */ Vec3f unk24;
    /* 0x30 */ u8    pad30[0x20];
    /* 0x50 */ f32   unk50;
    /* 0x54 */ struct ObjPlane *unk54;
    /* 0x58 */ u8    pad58[4];
    /* 0x5C */ u8    unk5C;
    /* 0x5D */ u8    unk5D;
    /* 0x5E */ u8    pad5E[0x4A];
    /* 0xA8 */ f32   unkA8;
} Node2;

typedef struct Group {
    /* 0x00 */ struct Group *prev;
    /* 0x04 */ struct Group *next;
    /* 0x08 */ Node2 *unk08;
    /* 0x0C */ Node2 *unk0C;
} Group;

/* What hangs off Plat+0x54 ("Plat_Rest"), as src/code_80182090.c and
 * src/code_80179810.c have it, plus the two members func_801A76CC reads: the
 * byte at +0x17 (lbu at 0x801A76E4) and the f32 at +0x10 (lwc1 at
 * 0x801A776C). */

/* One collision triangle, what func_8015B524 hands back: the plane's normal
 * first (src/code_80179810.c's Poly). */
struct ObjPlane {
    /* 0x00 */ Vec3f n;
    /* 0x0C */ f32   d;
    /* 0x10 */ Vec3f v[3];
    /* 0x34 */ u8    pad34[0x40];
    /* 0x74 */ u8    unk74;          /* the surface kind: lbu at 0x801A8A1C, 0x801A8A64 */
}; /* 0x78 */

/* Three of the pictures src/code_8011C7F0.c binds: "newshadow.bmp",
 * "blastring.bmp" and "gloveprnt.bmp". A record's unk08 is one of them. */
extern void *D_80297908;
extern void *D_80297910;
extern void *D_8029793C;
/* A footprint's opacity on the surfaces that take a full one, and the grey
 * it is drawn in there. This object's last .data, 0x801F0278 and 0x801F0279,
 * and NOT DEFINED: they end at 0x801F027A, off a word boundary, in front of
 * six bytes of fill, where a `data` filler cannot start; they stay in
 * main_data_r43z (the code_80182090 precedent). */
extern u8 D_801F0278;
extern u8 D_801F0279;

extern Gfx *D_80202240;
extern Fog  D_801ED400;
extern Group D_802993A0;

f32 func_8015B524(Vec3f *pos, struct ObjPlane **pl, void **plat, struct ActCol *col);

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

/* func_801A77D8's types and callees. Vtx is the SDK's Vtx_t shape, the
 * type of the four a Ptcl carries (include/structs.h), and Mtx the RSP
 * fixed-point matrix of include/PR/gu.h, declared here because gu.h's MtxF typedef collides with
 * structs.h's; the gu prototypes are spelled as code_80147000.c spells them.
 * D_801F0238 is the ShadQuad (include/structs.h) code_801425D0.c copies into
 * every new ActShad.unk10; the only use here is the address. */
typedef PtclVtx Vtx;

typedef union {
    s32 m[4][4];
    s16 i[16];
} Mtx;

/* THIS OBJECT'S INITIALISED GLOBALS: its .data, vram [0x801F0230,
 * 0x801F0278), DEFINED here in the ROM's order (glover.yaml;
 * notes/DATA_HIGH_EXTENTS.md has the extent's evidence, notes/STITCH_FREE.md
 * the rules). The order of these lines is the layout.
 *
 * UNKNOWN. Two zero bytes nothing in the ROM references; defined as bytes
 * because D_801F0232's address depends on them, the type is not known. */
u8 D_801F0230[2] = { 0, 0 };
/* func_801A6FD0 stores the picture's unk18 here. The four zero bytes behind
 * it are cc1's `.align 3` ahead of the 8-aligned quad. */
s16 D_801F0232 = 0;
/* The shadow quad every ActShad starts from: the square with corners at
 * +-1 in x and z (y 0), texture coordinates 0 and 0x400 (32 texels in
 * 10.5), and in cn[] the normal (0, 127, 0), straight up, with alpha 0xFF.
 * include/variables.h declares it. */
ShadQuad D_801F0238 = { {
    { { { 1, 0, 1 }, 0, { 0, 0 }, { 0x00, 0x7F, 0x00, 0xFF } } },
    { { { 1, 0, -1 }, 0, { 0, 0x400 }, { 0x00, 0x7F, 0x00, 0xFF } } },
    { { { -1, 0, -1 }, 0, { 0x400, 0x400 }, { 0x00, 0x7F, 0x00, 0xFF } } },
    { { { -1, 0, 1 }, 0, { 0x400, 0 }, { 0x00, 0x7F, 0x00, 0xFF } } },
} };

f32 sqrtf(f32 x);
void func_80149C4C(Quat *q, Vec3f *dir);
void func_801484F0(Quat *q, MtxF *m);
void guTranslateF(f32 mf[4][4], f32 x, f32 y, f32 z);
void guScaleF(f32 mf[4][4], f32 x, f32 y, f32 z);
void guMtxCatF(f32 m[4][4], f32 n[4][4], f32 res[4][4]);
void guMtxF2L(f32 mf[4][4], Mtx *m);

#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define MAX(a, b) ((a) > (b) ? (a) : (b))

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

/* THIS OBJECT OWNS ITS .rodata RUN -- rcsid run 44, ROM 0xC0E0..0xC200,
 * declared as a ".rodata, code_801A6820" subsegment in glover.yaml.  So a
 * function here writes its floating constants as ORDINARY C LITERALS and
 * fixup_asm appends them to that function's pool in first-use order with no
 * alignment, which is what the period assembler did; never as an extern,
 * which would make the constant a MEM instead of a CONST_DOUBLE and move it
 * to a different callee-saved FP register.  notes/MAIN1F_CARVE.md, "Carving
 * the rodata runs", has the mechanism.
 *
 * Inside an owned block the order of the units in this .c is the order of
 * the bytes: the functions and the one pragma left (func_801A7B8C) are
 * listed ASCENDING BY RODATA ADDRESS.
 *
 * The head of the run is the unreferenced "$Revision:" pair every source file
 * in this ROM emits, written as the two `#ident` lines it came from: cc1 puts
 * them at the head of .rdata, unlabelled and unaligned, 0x24 bytes
 * (src/code_80133E60.c has the measurement, notes/STITCH_FREE.md the recipe).
 * They have to stay ahead of everything in this file that emits rodata. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

/* Fills a record in. `inline`, like func_801A6AEC below: func_801A7360 and
 * func_801A87CC each carry this whole body, the Quat on their own frames
 * (0x28($sp) and 0x38($sp)), and neither calls it. */
inline s32 func_801A6844(Ptcl *p, Vec3f *pos, Vec3f *vel, f32 arg3, f32 arg4, s32 arg5, s32 arg6, s32 arg7) {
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

/* Links a record in behind the last one that draws the same picture, and
 * retires the oldest fading one when there are more than 40. `inline` for
 * the same reason: both functions that make a footprint have this body
 * open-coded (0x801A75B0 and 0x801A8D18). */
inline void func_801A69F8(Ptcl *p) {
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

void func_801A6FD0(Ptcl *p);
void func_801A76CC(Ptcl *p);

/* The records' frame: draws them, then ages them.
 * Drawing sets the render state once (with or without fog) and walks the
 * list, loading a picture (func_80154300) only when it differs from the one
 * before -- which is why func_801A69F8 keeps records of one picture
 * together.
 * Ageing, per record: counts unk42 up; retires one that has faded out;
 * counts the lifetime unk40 down and at zero starts the fade (flag 8) or
 * retires it; steps the alpha unk2F towards unk30 by unk8A; sizes it --
 * func_801A76CC for one on a platform with a rest block, otherwise towards
 * unk3C by the fraction unk34, or (unk34 not positive) by a clamped step;
 * and hands a flat blast ring that is not the player's to func_801A0064
 * (not in level 0x28).
 * `last` is initialised where it is declared: the ROM clears it ahead of the
 * fog test (the `beqz`'s delay slot at 0x801A6C88), not at the loop. */
void func_801A6C24(void) {
    Ptcl *p;
    Ptcl *next;
    void *last = NULL;

    {
        Gfx *_g = D_80202240++;
        _g->w0 = 0xB6000000;
        _g->w1 = 0x00020000;
    }
    gDPPipeSync(D_80202240++);
    if (D_801ED400.enable) {
        gDPSetRenderMode(D_80202240++, 0xC8104B50);
        gDPSetCombine(D_80202240++, 0x1197FF, 0xFFFFFE38);
    } else {
        gDPSetRenderMode(D_80202240++, 0x00504B50);
        gDPSetCombine(D_80202240++, 0x119623, 0xFF2FFFFF);
    }
    for (p = D_8029F170.sentinel.prev; p != &D_8029F170.sentinel; p = p->prev) {
        if (p->unk08 != NULL && p->unk8B == 0 && p->unk2F != 0) {
            if (p->unk08 != last) {
                func_80154300(p->unk08);
            }
            last = p->unk08;
            func_801A6FD0(p);
        }
    }
    for (p = D_8029F170.sentinel.prev; p != &D_8029F170.sentinel; p = next) {
        next = p->prev;
        p->unk42++;
        if (p->unk30 == 0 && p->unk2F == 0 && p->unk8B == 0) {
            func_801A6FC0(p);
        }
        if (p->unk40 > 0) {
            p->unk40--;
            if (p->unk40 == 0) {
                if (p->unk31 & 8) {
                    p->unk30 = 0;
                } else {
                    func_801A6FC0(p);
                }
            }
        }
        if (p->unk2F < p->unk30) {
            p->unk2F += p->unk8A;
        } else if (p->unk2F > p->unk30) {
            p->unk2F -= p->unk8A;
        }
        if (p->unk0C != NULL && p->unk0C->unk54 != NULL) {
            func_801A76CC(p);
        } else if (p->unk34 > 0.0f) {
            p->unk38 += (p->unk3C - p->unk38) * p->unk34;
        } else {
            p->unk38 -= MIN(MAX(-p->unk34, (p->unk3C - p->unk38) / 2.0f), p->unk34);
        }
        if (D_801E7530[0].unk01 != 0x28 && p->unk08 == D_80297910 && p != D_8028FBD8.unk558 && p->unk20.y == 1.0f) {
            func_801A0064(p);
        }
    }
}

void func_801A6FC0(Ptcl *o) {
    o->unk2F = 0;
    o->unk8B = 5;
}

/* Draws a record: a textured quad of half-size 10 lying in the plane of its
 * normal, scaled by unk38, tinted by its colour and alpha. One riding a
 * platform that has no rest block is carried by it (its offset turned by
 * the platform's rotation and added to its position, and the stored normal
 * pointer used); the platform's collision is rebuilt first if it is stale.
 * The four vertices are the record's own and are filled in here every time,
 * in the order written: with more than 32 stores pending sched1 gives up
 * tracking them, which is what scatters the ROM's order (0x801A71F0..
 * 0x801A72D0). unk88 is the texture's extent in s and t. The second triangle
 * is drawn only for flag 0x20. */
void func_801A6FD0(Ptcl *p) {
    Quat q;
    MtxF rot;
    MtxF scale;
    MtxF trans;
    MtxF m;
    Vec3f pos;
    Vec3f *dir;

    D_801F0232 = ((Src *)p->unk08)->unk18;
    gDPSetPrimColor(D_80202240++, 0, 0, p->unk2C, p->unk2D, p->unk2E, p->unk2F);
    dir = &p->unk20;
    if (p->unk0C != NULL && p->unk0C->unk54 == NULL) {
        func_801499A0(&pos, &p->unk14, &p->unk0C->act.unk9C);
        pos.x += p->unk0C->act.unk34.x;
        pos.y += p->unk0C->act.unk34.y;
        pos.z += p->unk0C->act.unk34.z;
        if (p->unk0C->unk6E < D_802004E0) {
            func_8017D7B8(p->unk0C);
        }
        dir = p->unk10;
    } else {
        pos = p->unk14;
    }
    func_80149C4C(&q, dir);
    func_801484F0(&q, &rot);
    guTranslateF(trans.m, pos.x, pos.y, pos.z);
    guScaleF(scale.m, p->unk38, 1.0f, p->unk38);
    guMtxCatF(rot.m, trans.m, m.m);
    guMtxCatF(scale.m, m.m, m.m);
    guMtxF2L(m.m, (Mtx *)(D_8025D0C0 + 0x80) + D_801EC86C);
    {
        Gfx *_g = D_80202240++;
        _g->w0 = 0x01040040;
        _g->w1 = (u32)((Mtx *)(D_8025D0C0 + 0x80) + D_801EC86C++) - 0x80000000;
    }
    p->unk48[0].ob[0] = 10;
    p->unk48[0].ob[1] = 0;
    p->unk48[0].ob[2] = 10;
    p->unk48[0].flag = 0;
    p->unk48[0].tc[0] = 0;
    p->unk48[0].tc[1] = 0;
    p->unk48[0].cn[0] = 0xFF;
    p->unk48[0].cn[1] = 0xFF;
    p->unk48[0].cn[2] = 0xFF;
    p->unk48[0].cn[3] = p->unk2F;
    p->unk48[1].ob[0] = 10;
    p->unk48[1].ob[1] = 0;
    p->unk48[1].ob[2] = -10;
    p->unk48[1].flag = 0;
    p->unk48[1].tc[0] = 0;
    p->unk48[1].tc[1] = p->unk88;
    p->unk48[1].cn[0] = 0xFF;
    p->unk48[1].cn[1] = 0xFF;
    p->unk48[1].cn[2] = 0xFF;
    p->unk48[1].cn[3] = p->unk2F;
    p->unk48[2].ob[0] = -10;
    p->unk48[2].ob[1] = 0;
    p->unk48[2].ob[2] = -10;
    p->unk48[2].flag = 0;
    p->unk48[2].tc[0] = p->unk88;
    p->unk48[2].tc[1] = p->unk88;
    p->unk48[2].cn[0] = 0xFF;
    p->unk48[2].cn[1] = 0xFF;
    p->unk48[2].cn[2] = 0xFF;
    p->unk48[2].cn[3] = p->unk2F;
    p->unk48[3].ob[0] = -10;
    p->unk48[3].ob[1] = 0;
    p->unk48[3].ob[2] = 10;
    p->unk48[3].flag = 0;
    p->unk48[3].tc[0] = p->unk88;
    p->unk48[3].tc[1] = 0;
    p->unk48[3].cn[0] = 0xFF;
    p->unk48[3].cn[1] = 0xFF;
    p->unk48[3].cn[2] = 0xFF;
    p->unk48[3].cn[3] = p->unk2F;
    {
        Gfx *_g = D_80202240++;
        _g->w0 = 0x0400103F;
        _g->w1 = (u32)p->unk48;
    }
    {
        Gfx *_g = D_80202240++;
        _g->w0 = 0xB1040002;
        _g->w1 = 0x00060004;
    }
    if (p->unk31 & 0x20) {
        Gfx *_g = D_80202240++;
        _g->w0 = 0xB1000402;
        _g->w1 = 0x00040006;
    }
    {
        Gfx *_g = D_80202240++;
        _g->w0 = 0xBD000000;
        _g->w1 = 0;
    }
}

/* Gives every platform that has a rest block a shadow: a "Footprint" record
 * on the ground below it (the name is the ROM's, and it is one string for
 * this function and func_801A87CC), black, riding the platform.
 * func_801A6844 and func_801A69F8 are open-coded here. */
void func_801A7360(void) {
    Vec3f pos;
    struct ObjPlane *poly;
    void *plat;
    Plat *p;
    Ptcl *q;

    for (p = D_802904D0.sentinel.unk00; p != &D_802904D0.sentinel; p = p->unk00) {
        if (p->unk54 != NULL) {
            pos = p->act.unk34;
            pos.y -= func_8015B524(&pos, &poly, &plat, NULL) - 1.5;
            q = func_8013FCDC(0x90, 1, "Footprint");
            func_801A6844(q, &pos, &poly->n, 20.0f, -1.0f, (s32)D_80297908, 5, 0x400);
            q->unk0C = p;
            q->unk2F = q->unk30 = 200;
            q->unk2C = q->unk2D = q->unk2E = 0;
            func_801A69F8(q);
        }
    }
}

/* Sizes the shadow of a record that rides a platform (unk0C): 3 * (150 - h)
 * / 150 of the platform's scale, at least half, where h is the height above
 * the ground -- probed now, with the record moved down onto the ground and
 * turned to its normal, when the platform's rest block says so (+0x17), and
 * the rest block's stored one (+0x10) otherwise.
 * The clamp is MAX() with the expression as an argument, so written twice:
 * the ROM keeps the quotient in $f2 from the divide through the compare and
 * on to the multiply while the 0.5 it is compared with goes to $f4, which is
 * a block-local quotient copied into `s` behind the compare -- what cse
 * leaves of the macro's second copy. With the quotient assigned to `s` and
 * clamped by an `if`, or by MAX(0.5, s), `s` is one pseudo across the branch
 * and lands in $f6 (59 and 58 of the 67 words). */
void func_801A76CC(Ptcl *p) {
    struct ObjPlane *poly;
    void *plat;
    f32 h;
    f32 s;

    if (p->unk0C->unk54->unk17) {
        h = func_8015B524(&p->unk0C->act.unk34, &poly, &plat, NULL);
        p->unk14 = p->unk0C->act.unk34;
        p->unk14.y -= h - 1.5;
        p->unk20 = poly->n;
    } else {
        h = p->unk0C->unk54->unk10;
    }
    s = MAX(0.5, (150.0f - h) * 3.0f / 150.0f);
    p->unk38 = p->unk0C->act.unkBC.x * s;
}

void func_801A77D8(Vec3f *pos, Vec3f *dir, f32 size, f32 dist, u16 alpha, Vtx *vtx, Vec3f *off) {
    Quat q;
    MtxF rot;
    MtxF scale;
    MtxF trans;
    MtxF m;
    Vec3f p;
    f32 s;
    s32 i;

    if (dir == NULL || dist <= 0.0f) {
        return;
    }
    s = (MIN(size * sqrtf(size / dist), size) * 7.0f + size) / 8.0f;
    gDPSetPrimColor(D_80202240++, 0, 0, 0, 0, 0, alpha);
    if (vtx != (Vtx *)&D_801F0238) {
        for (i = 0; i < 4; i++) {
            vtx[i].cn[3] = alpha;
        }
    }
    func_80149C4C(&q, dir);
    func_801484F0(&q, &rot);
    func_80148CC8(&p, pos, off, 1.5 - dist);
    guTranslateF(trans.m, p.x, p.y, p.z);
    guScaleF(scale.m, s, 1.0f, s);
    guMtxCatF(rot.m, trans.m, m.m);
    guMtxCatF(scale.m, m.m, m.m);
    guMtxF2L(m.m, (Mtx *)(D_8025D0C0 + 0x80) + D_801EC86C);
    {
        Gfx *_g = D_80202240++;
        _g->w0 = 0x01040040;
        _g->w1 = (u32)((Mtx *)(D_8025D0C0 + 0x80) + D_801EC86C++) - 0x80000000;
    }
    {
        Gfx *_g = D_80202240++;
        _g->w0 = 0x0400103F;
        _g->w1 = (u32)vtx;
    }
    {
        Gfx *_g = D_80202240++;
        _g->w0 = 0xB1040002;
        _g->w1 = 0x00060004;
    }
    {
        Gfx *_g = D_80202240++;
        _g->w0 = 0xBD000000;
        _g->w1 = 0;
    }
}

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

/* A water surface, src/code_801B4010.c's NodeJ as far as this file reads it:
 * the actor it moves with. func_801B5458 finds one by id. */
typedef struct Pool {
    /* 0x00 */ struct Pool *prev;
    /* 0x04 */ struct Pool *next;
    /* 0x08 */ Actor *unk08;
} Pool;
Pool *func_801B5458(s32 id);

/* A record of the list at D_802AA918 (src/code_80182090.c's Decal, whose
 * shadows these are): a position, a height, the normal it lies on and an
 * opacity. */
typedef struct Tip {
    /* 0x00 */ struct Tip *prev;
    /* 0x04 */ struct Tip *next;
    /* 0x08 */ Vec3f unk08;
    /* 0x14 */ u8    pad14[0xC];
    /* 0x20 */ f32   unk20;
    /* 0x24 */ Vec3f *unk24;
    /* 0x28 */ u8    pad28[4];
    /* 0x2C */ u8    unk2C;         /* lbu at 0x801A84D8 */
} Tip;
extern Tip D_802AA918;

/* The shadow pass: binds the shadow picture (D_80297908, an IA16 block
 * load) and draws a shadow quad with func_801A77D8 under every bullet, every
 * actor, the player's water-level shadow and the platforms above the water
 * in level 0x18, every blob node, the actor at D_8028FBD8.unk518 and every
 * record of D_802AA918. A shadow's opacity (unk0C) moves towards its target
 * (unk0D) by unk0E a frame, the nodes' by 10; actors of kinds 3..0x3A and
 * the nodes lose their shadow beyond 570 units (324900 is 570 squared) and
 * nothing further than 600 is drawn, the player and the ball excepted. The
 * player's own shadow lies on the plane D_8028FBD8.unk4E4 when there is one,
 * and an actor whose shadow names a hit sphere (unk50) has it under that.
 *
 * What the ROM fixes that is not obvious:
 *  - The fade, three times:
 *        if (cur > target)      cur = MAX(target, cur - step);
 *        else if (cur < target) cur = (cur + step < target) ? (u8)(cur + step) : target;
 *    The first arm is a MAX_EXPR with the TARGET first (move res,target /
 *    slt / bnel / move res,diff); MAX(cur - step, target) is the mirror
 *    image. The second is NOT a MIN_EXPR: the ROM compares the int sum and
 *    then picks between the BYTE sum of the raw loaded bytes and the raw
 *    target (addu $v0,$t0,$a1 / addu $v0,$a3,$zero), a conditional whose arm
 *    is not the compared operand -- the (u8) cast. MIN(cur + step, target)
 *    loses the two `andi 0xFF`; an if/else of two assignments is two stores.
 *  - func_801A77D8's register arguments are expanded before the stack ones,
 *    which is why the shadow pointer is reloaded once, for the vertices.
 *  - `up` is assigned and never read; the ROM stores it (0x801A8240..4C).
 *    The zero goes through an FP register, so x and z are one chain.
 *  - The picture is bound with the SDK's gDPLoadTextureBlock, spelled like
 *    src/code_80150110.c's (MIN and MAX in the LoadBlock word).
 *  - Hit.pad0C is a sphere's second vector (the actor loop passes it).
 *  - `pl`. Two things in the ROM, one variable:
 *    (1) the actor loop. At 0x801A80C0 the actor is compared with a
 *        register holding &D_802902D8 ($s3, loaded ahead of the loop at
 *        0x801A7F94) and on the equal path its members are still read off
 *        the loop pointer (lw 0xCC($s0), lw 0x30($s0), addiu $a0,$s0,0x34).
 *        Compared with the address itself, cse records a == &D_802902D8 at
 *        the jump and folds every a->member behind it into an absolute
 *        address (589 of the 615 instructions). So what `a` is compared with
 *        was a register whose value cse did not know there: a variable, set
 *        in an earlier block. It is set in the loop's body and not ahead of
 *        the loop, since the load stands behind the loop's entry test, where
 *        loop.c puts what it moves (set in the for's first clause: 599).
 *        Unparenthesised in the first test, `a == pl` is two simple operands
 *        and fold makes the OR unconditional (606).
 *    (2) the bullet loop. It rebuilds all four of its constants every pass
 *        (360000.0f at 0x801A7EA0, -1.0f at 0x801A7F1C, &D_801ED3E0 at
 *        0x801A7F44, the list's head at 0x801A7F70). loop.c moves a constant
 *        out of a loop that calls while 61 - 3 * (already moved) >= the
 *        loop's instruction count, and this loop has 59 without the
 *        assignment: the 360000.0f is then moved to $f20 (605 of 615, a
 *        frame 8 bytes larger). With `pl` assigned first in the body the
 *        assignment is what loop.c moves (60 instructions; then 58 < 60 for
 *        the rest), and flow deletes it, nothing in or behind the loop
 *        reading it before the actor loop assigns it again. Assigned inside
 *        the `if` it is not moved and the constant is (605).
 *    Revisited 2026-12-09, still open: an inline fade helper, `a = &b->act`
 *    heading the bullet loop, `continue` forms of its test, `pl` initialised
 *    in its declaration or assigned once ahead of the bullet loop -- none
 *    exact (notes/BLANKET_REVISIT.md has the counts). */
void func_801A7B8C(void) {
    Vec3f up;
    Bullet *b;
    Actor *a;
    Pool *e;
    Plat *p;
    Group *g;
    Node2 *n;
    Tip *t;
    Actor *pl;

    if (D_801ED400.enable) {
        gDPSetRenderMode(D_80202240++, 0xC8104B50);
        gDPSetCombine(D_80202240++, 0x1197FF, 0xFFFFFE38);
    } else {
        gDPSetRenderMode(D_80202240++, 0x00504B50);
        gDPSetCombine(D_80202240++, 0x119623, 0xFF2FFFFF);
    }
    {
        Gfx *_g = D_80202240++;
        _g->w0 = 0xBA000E02;
        _g->w1 = 0;
    }
    {
        Gfx *_g = D_80202240++;
        _g->w0 = 0xFD700000;
        _g->w1 = ((Src *)D_80297908)->unk1C;
    }
    {
        Gfx *_g = D_80202240++;
        _g->w0 = 0xF5700000;
        _g->w1 = 0x07000000 | 0 | (2 << 18) | ((((Src *)D_80297908)->unk12 & 0xF) << 14) | 0 | (2 << 8) |
                 ((((Src *)D_80297908)->unk10 & 0xF) << 4) | 0;
    }
    {
        Gfx *_g = D_80202240++;
        _g->w0 = 0xE6000000;
        _g->w1 = 0;
    }
    {
        Gfx *_g = D_80202240++;
        _g->w0 = 0xF3000000;
        _g->w1 = 0x07000000 | ((MIN(((Src *)D_80297908)->unk0C * ((Src *)D_80297908)->unk0E - 1, 0x7FF)) & 0xFFF) << 12 |
                 (((0x800 + MAX(1, ((Src *)D_80297908)->unk0C * 2 / 8) - 1) / MAX(1, ((Src *)D_80297908)->unk0C * 2 / 8)) & 0xFFF);
    }
    {
        Gfx *_g = D_80202240++;
        _g->w0 = 0xE7000000;
        _g->w1 = 0;
    }
    {
        Gfx *_g = D_80202240++;
        _g->w0 = 0xF5700000 | (((((Src *)D_80297908)->unk0C * 2 + 7) >> 3) & 0x1FF) << 9 | 0;
        _g->w1 = 0 | 0 | (2 << 18) | ((((Src *)D_80297908)->unk12 & 0xF) << 14) | 0 | (2 << 8) |
                 ((((Src *)D_80297908)->unk10 & 0xF) << 4) | 0;
    }
    {
        Gfx *_g = D_80202240++;
        _g->w0 = 0xF2000000;
        _g->w1 = 0 | (((((Src *)D_80297908)->unk0C - 1) << 2) & 0xFFF) << 12 | (((((Src *)D_80297908)->unk0E - 1) << 2) & 0xFFF);
    }
    for (b = D_8029F210.sentinel.prev; b != &D_8029F210.sentinel; b = b->prev) {
        pl = &D_802902D8;
        if ((b->act.unk28 & 0x100) && b->act.unk18 < 360000.0f) {
            if (b->act.unkCC->unk0C > b->act.unkCC->unk0D) {
                b->act.unkCC->unk0C = MAX(b->act.unkCC->unk0D, b->act.unkCC->unk0C - b->act.unkCC->unk0E);
            } else if (b->act.unkCC->unk0C < b->act.unkCC->unk0D) {
                b->act.unkCC->unk0C = (b->act.unkCC->unk0C + b->act.unkCC->unk0E < b->act.unkCC->unk0D) ? (u8)(b->act.unkCC->unk0C + b->act.unkCC->unk0E) : b->act.unkCC->unk0D;
            }
            if (b->act.unkCC->unk00 != -1.0f) {
                func_801A77D8(&b->act.unk34, &b->act.unkCC->unk04->n, b->act.unkCC->unk08, b->act.unkCC->unk00,
                              b->act.unkCC->unk0C, (Vtx *)&b->act.unkCC->unk10, &D_801ED3E0.xyz);
            }
        }
    }
    for (a = D_8026A148.sentinel.unk00; a != &D_8026A148.sentinel; a = a->unk00) {
        pl = &D_802902D8;
        if ((a->unk28 & 0x100) && (a->unk18 < 360000.0f || (a == pl || a == &D_8029F978))) {
            if (a->unk20 >= 3 && a->unk20 <= 0x3A) {
                if (a->unk18 > 324900.0f) {
                    a->unkCC->unk0D = 0;
                } else {
                    a->unkCC->unk0D = 0xFF;
                }
            }
            if (a->unkCC->unk0C > a->unkCC->unk0D) {
                a->unkCC->unk0C = MAX(a->unkCC->unk0D, a->unkCC->unk0C - a->unkCC->unk0E);
            } else if (a->unkCC->unk0C < a->unkCC->unk0D) {
                a->unkCC->unk0C = (a->unkCC->unk0C + a->unkCC->unk0E < a->unkCC->unk0D) ? (u8)(a->unkCC->unk0C + a->unkCC->unk0E) : a->unkCC->unk0D;
            }
            if (a->unkCC->unk00 != -1.0f && a->unkCC->unk0C != 0) {
                if (a == pl && D_8028FBD8.unk4E4 != NULL) {
                    func_801A77D8(&a->unk34, &D_8028FBD8.unk4E4->n, D_802902D8.unkCC->unk08, a->unk30,
                                  D_802902D8.unkCC->unk0C, (Vtx *)&a->unkCC->unk10, &D_8028FBD8.unk4E4->n);
                } else if (a->unkCC->unk50 == 0) {
                    func_801A77D8(&a->unk34, &a->unkCC->unk04->n, a->unkCC->unk08, a->unkCC->unk00, a->unkCC->unk0C,
                                  (Vtx *)&a->unkCC->unk10, &D_801ED3E0.xyz);
                } else {
                    func_801A77D8((Vec3f *)a->unkD8->unk058[a->unkCC->unk50 - 1].pad0C, &a->unkCC->unk04->n,
                                  a->unkCC->unk08, a->unkCC->unk00, a->unkCC->unk0C, (Vtx *)&a->unkCC->unk10,
                                  &D_801ED3E0.xyz);
                }
            }
        }
    }
    if (D_801E7530[0].unk01 == 0x18) {
        e = func_801B5458(0x9F);
        func_801A77D8(&D_802902D8.unk34, &D_802902D8.unkCC->unk04->n, D_802902D8.unkCC->unk08,
                      D_802902D8.unk34.y - e->unk08->unk34.y, D_802902D8.unkCC->unk0C,
                      (Vtx *)&D_802902D8.unkCC->unk10, &D_801ED3E0.xyz);
        if (D_802004E0 > 0) {
            up.x = up.z = 0.0f;
            up.y = 1.0f;
            for (p = D_802904D0.sentinel.unk00; p != &D_802904D0.sentinel; p = p->unk00) {
                if (p->act.unk34.y > e->unk08->unk34.y) {
                    func_801A77D8(&p->act.unk34, &p->act.unkCC->unk04->n, 30.0f, p->act.unk34.y - e->unk08->unk34.y, 200,
                                  (Vtx *)&p->act.unkCC->unk10, &D_801ED3E0.xyz);
                }
            }
        }
    }
    for (g = D_802993A0.next; g != &D_802993A0; g = g->next) {
        for (n = g->unk0C; n != (Node2 *)&g->unk08; n = n->next) {
            if (!(n->unkA8 > 360000.0f)) {
                if (n->unk5C > n->unk5D) {
                    n->unk5C = MAX(n->unk5D, n->unk5C - 10);
                } else if (n->unk5C < n->unk5D) {
                    n->unk5C = (n->unk5C + 10 < n->unk5D) ? (u8)(n->unk5C + 10) : n->unk5D;
                }
                if (n->unk0D != 0 && n->unk50 != -1.0f) {
                    if (n->unkA8 > 324900.0f) {
                        n->unk5D = 0;
                    } else {
                        n->unk5D = 0xFF;
                    }
                    func_801A77D8(&n->unk24, &n->unk54->n, n->unk10 * n->unk20->unk0C * 0.25, n->unk50, n->unk5C,
                                  (Vtx *)&D_801F0238, &D_801ED3E0.xyz);
                }
            }
        }
    }
    if (D_8028FBD8.unk518 != NULL) {
        if (D_8028FBD8.unk518->act.unkCC->unk00 != -1.0f) {
            func_801A77D8(&D_8028FBD8.unk518->act.unk34, &D_8028FBD8.unk518->act.unkCC->unk04->n, D_8029F978.unk30 * 0.85,
                          D_8028FBD8.unk518->act.unkCC->unk00, 0xFF, (Vtx *)&D_801F0238, &D_801ED3E0.xyz);
        }
    }
    for (t = D_802AA918.prev; t != &D_802AA918; t = t->prev) {
        func_801A77D8(&t->unk08, t->unk24, 10.0f, t->unk20, t->unk2C, (Vtx *)&D_801F0238, &D_801ED3E0.xyz);
    }
}


/* Re-probes the ground under everything near enough to matter (360000 is
 * 600 squared): bullets, actors (the two players always), the blob nodes, and
 * the actor at D_8028FBD8.unk518. Skipped from level 0x2E on. */
void func_801A8528(void) {
    Bullet *b;
    Actor *a;
    Group *g;
    Node2 *n;
    void *plat;

    if (D_801E7530[0].unk01 >= 0x2E) {
        return;
    }
    for (b = D_8029F210.sentinel.prev; b != &D_8029F210.sentinel; b = b->prev) {
        if ((b->act.unk28 & 0x100) && b->act.unk18 < 360000.0f) {
            b->act.unkCC->unk00 = func_8015B524(&b->act.unk34, &b->act.unkCC->unk04, &plat, NULL);
        }
    }
    for (a = D_8026A148.sentinel.unk00; a != &D_8026A148.sentinel; a = a->unk00) {
        if (a->unk20 != 0x3D && (a->unk28 & 0x100) &&
            (a->unk18 < 360000.0f || a == &D_802902D8 || a == &D_8029F978)) {
            if (a->unkCC->unk50 == 0) {
                a->unkCC->unk00 = func_8015B524(&a->unk34, &a->unkCC->unk04, &plat, a->unkD8);
            } else {
                a->unkCC->unk00 = func_8015B524(&a->unkD8->unk058[a->unkCC->unk50 - 1].unk00,
                                                &a->unkCC->unk04, &plat, a->unkD8);
            }
        }
    }
    for (g = D_802993A0.next; g != &D_802993A0; g = g->next) {
        for (n = g->unk0C; n != (Node2 *)&g->unk08; n = n->next) {
            if (!(n->unkA8 > 360000.0f) && n->unk0D != 0 && n->unk0F == 1) {
                n->unk50 = func_8015B524(&n->unk24, &n->unk54, &plat, NULL);
            }
        }
    }
    if (D_8028FBD8.unk518 != NULL) {
        D_8028FBD8.unk518->act.unkCC->unk00 =
            func_8015B524(&D_8028FBD8.unk518->act.unk34, &D_8028FBD8.unk518->act.unkCC->unk04, &plat, NULL);
    }
}

void func_801A8794(void) {
    func_8013CEEC();
    func_8013A874();
    func_8013A284();
    func_8013A1F4();
}

/* The player's step, `arg0` to the side of it. In water (ActStats.unk09 1
 * or 2) it throws a kind 3 particle, half size, up and along the player's
 * velocity. On the ground (0) it leaves a footprint: as dark as
 * D_8028FBD8.unk572 says, up to 40, or D_801F0278 on surface kinds 10 and 11
 * and none elsewhere; never on kind 5.
 * The record's colour is set before its unk8A (the ROM reads D_801F0279
 * ahead of the `sb` at 0x801A8D00, and a byte store through a pointer pins
 * every later load behind it). */
void func_801A87CC(s16 arg0) {
    Vec3f v;
    Vec3f w;
    Pcl *q;
    Ptcl *f;
    s16 alpha;
    f32 size;

    if (D_802902D8.unkD4->unk09 == 1 || D_802902D8.unkD4->unk09 == 2) {
        v.x = arg0;
        v.y = 0.0f;
        v.z = 0.0f;
        func_801490AC(&v, &v, D_802902D8.unk78.y);
        v.x += D_802902D8.unk34.x;
        v.y += D_802902D8.unk34.y;
        v.z += D_802902D8.unk34.z;
        v.y += 3.0f;
        w.x = D_802902D8.unk58.x / 1.5;
        w.y = MIN(D_802902D8.unk74 * 2, 6.0f);
        w.z = D_802902D8.unk58.z / 1.5;
        q = func_801B66D4(3, &v, &w, 0, 0);
        if (q != NULL) {
            q->unkE8.unk24.desc.unk08 *= 0.5;
            q->unkE8.unk24.desc.unk0A *= 0.5;
            if (func_80147000(10) < 5) {
                q->unkE8.unk21 |= 2;
            }
        }
    } else if (D_802902D8.unkD4->unk09 == 0) {
        if (D_8028FBD8.unk572 == 0) {
            if (D_802902D8.unkD8->unk000[0] == NULL) {
                return;
            }
            if (D_802902D8.unkD8->unk000[0]->unk74 != 10 && D_802902D8.unkD8->unk000[0]->unk74 != 11) {
                return;
            }
            alpha = D_801F0278;
        } else {
            alpha = MIN(D_8028FBD8.unk572, 40);
        }
        if (D_802902D8.unkD8->unk000[0] != NULL && D_802902D8.unkD8->unk000[0]->unk74 == 5) {
            return;
        }
        f = func_8013FCDC(0x90, 1, "Footprint");
        f->unk0C = D_802902D8.unkD8->unk178[0];
        v.x = arg0;
        v.y = -(D_802902D8.unk30 - 2.0f);
        v.z = 0.0f;
        func_801490AC(&v, &v, D_802902D8.unk78.y);
        v.x = D_802902D8.unk34.x + v.x;
        v.y = D_802902D8.unk34.y + v.y;
        v.z = D_802902D8.unk34.z + v.z;
        size = 0.3f;
        if (arg0 == 0) {
            size = 0.6f;
        }
        if (func_801A6844(f, &v, &D_802902D8.unkD8->unk000[0]->n, size, 60.0f, (s32)D_8029793C, 0xE, 0x200)) {
            f->unk2F = f->unk30 = alpha;
            if (alpha == D_801F0278) {
                f->unk2C = f->unk2D = f->unk2E = D_801F0279;
                f->unk8A = 2;
            } else {
                f->unk8A = 1;
            }
            func_801A69F8(f);
        }
    }
}
