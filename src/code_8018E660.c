/*
 * code_8018E660 -- vram 0x8018E660-0x80191120, 15 functions, 10944 bytes.
 *
 * Object 4 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 40, ROM 0xA810..0xAA50
 * (vram 0x80109810..0x80109A50).  notes/TU_MAP.md's stamp oracle says a
 * file's literals begin at its "$Revision:" pair + 0x24, and
 * 0x80109834 is referenced by func_8018E738 -- the first
 * rodata-referencing function of this text range.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.
 *
 * LOWER SEAM 0x8018E660.  FILL -- "@QAEAAV1" at 0x8018E658.
 *
 * UPPER SEAM 0x80191120.  FILL -- "ackfail@stdi" at 0x80191114, 12 bytes.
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
 * Everything but func_8018E9AC and func_8018FF50 is decompiled.  The point of
 * the carve was that it could be: a function in an uncarved blob cannot be
 * worked at all, because its object's rodata ownership and its neighbours are
 * unknown.
 */

#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* Generic list links: these four take the list as a parameter rather than
 * naming a global, so the same pair of link functions serves two different
 * owning types -- ListF, whose count is at +0x10, and ListG, whose count is at
 * +0x28. The list's own first two words are the sentinel's links. */
typedef struct NodeF {
    /* 0x00 */ struct NodeF *prev;
    /* 0x04 */ struct NodeF *next;
} NodeF;

typedef struct ListF {
    /* 0x00 */ NodeF sentinel;
    /* 0x08 */ u8 unk08[8];
    /* 0x10 */ s32 count;
    /* 0x14 */ s16 unk14;
    /* 0x16 */ s16 unk16;
} ListF;

typedef struct ListG {
    /* 0x00 */ NodeF sentinel;
    /* 0x08 */ u8 unk08[0x20];
    /* 0x28 */ s32 count;
    /* 0x2C */ s32 unk2C;
} ListG;

/* What a ListG holds, as far as func_8018E888 and func_8018E914 read it: a
 * countdown at +0x08, reloaded from +0x0A (plus a random 0..5 step when flag
 * 0x200 is set) and fired through func_8018E9AC when it reaches zero; -1 is
 * idle. */
typedef struct NodeG {
    /* 0x00 */ NodeF links;
    /* 0x08 */ s16 unk08;
    /* 0x0A */ s16 unk0A;
    /* 0x0C */ u8 unk0C[0x14];
    /* 0x20 */ s32 unk20;
} NodeG;

/* A third registry, a file-scope one this time: node 0x50 bytes, count at
 * +0x50, plus the 100-entry table func_8018E6F8 clears alongside it.  Each
 * node is func_8018E738's "Puzzle" allocation and embeds one list of each
 * kind, initialised there exactly as func_8018E6D0 and func_8018E6E8 do. */
typedef struct NodeH {
    /* 0x00 */ struct NodeH *prev;
    /* 0x04 */ struct NodeH *next;
    /* 0x08 */ ListF unk08;
    /* 0x20 */ ListG unk20;
} NodeH;

typedef struct ListH {
    /* 0x00 */ NodeH sentinel;
    /* 0x50 */ s32 count;
} ListH;

/* One condition of a puzzle: a node of NodeH.unk08. unk08 is the kind of
 * test, unk09 what it is about (a platform id, a variable, a group, a
 * power-up) and unk0A the value expected; the three volume kinds carry a
 * shape in unk0C. func_8018FF50 evaluates one. */
typedef struct Cond {
    /* 0x00 */ NodeF links;
    /* 0x08 */ u8    unk08;
    /* 0x09 */ u8    unk09;
    /* 0x0A */ s16   unk0A;
    /* 0x0C */ void *unk0C;
} Cond;

/* The shapes behind Cond.unk0C: a box (kinds 26, 28, 30; func_80148F10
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

/* What func_8018FF50 reads of a platform's parts (include/structs.h has the
 * tags; the layouts are src/code_80179810.c's). */
typedef struct Stop {
    /* 0x00 */ Vec3f pos;
    /* 0x0C */ s16   unk0C;
} Stop;

struct PlatPath {
    /* 0x00 */ Stop *stops[20];
    /* 0x50 */ s16   unk50;
    /* 0x52 */ u8    pad52[5];
    /* 0x57 */ u8    unk57;
};

struct PlatSpin {
    /* 0x00 */ f32 unk00;
    /* 0x04 */ u8  pad04[6];
    /* 0x0A */ s16 unk0A;
    /* 0x0C */ u8  unk0C;
    /* 0x0D */ u8  unk0D;
    /* 0x0E */ s16 unk0E;
};

struct PlatOrbit {
    /* 0x00 */ f32 unk00;
    /* 0x04 */ u8  pad04[4];
    /* 0x08 */ s16 unk08;
    /* 0x0A */ s16 unk0A;
    /* 0x0C */ u8  unk0C;
    /* 0x0D */ u8  unk0D;
};

struct PlatConf {
    /* 0x00 */ f32 unk00[6];
};

/* Actor.unkD8: the four platforms an actor stands on or touches, as
 * src/code_80165340.c has them. */
struct ActCol {
    /* 0x000 */ u8    pad000[0x178];
    /* 0x178 */ Plat *unk178[4];
};

/* The pickup and garib registries of src/code_8018B310.c (its ListB and
 * ListC), as far as func_8018FF50 walks them. */
typedef struct Pickup {
    /* 0x00 */ struct Pickup *prev;
    /* 0x04 */ u8  pad04[0xFA];
    /* 0xFE */ s16 unkFE;
} Pickup;

typedef struct PickupList {
    /* 0x000 */ Pickup sentinel;
    /* 0x100 */ s32 count;
} PickupList;

typedef struct Garib {
    /* 0x00 */ struct Garib *prev;
    /* 0x04 */ struct Garib *next;
    /* 0x08 */ u8 pad08[5];
    /* 0x0D */ s8 unk0D;
} Garib;

typedef struct GaribGroup {
    /* 0x00 */ struct GaribGroup *prev;
    /* 0x04 */ struct GaribGroup *next;
    /* 0x08 */ Garib *unk08;
    /* 0x0C */ Garib *unk0C;
    /* 0x10 */ u8  pad10[0xC2];
    /* 0xD2 */ s16 unkD2;
    /* 0xD4 */ u8  padD4[4];
} GaribGroup;

typedef struct GaribList {
    /* 0x00 */ GaribGroup sentinel;
    /* 0xD8 */ s32 count;
} GaribList;

extern PickupList D_80299290;
extern GaribList D_802993A0;
f32 sqrtf(f32 x);

/* A Vec3f read as three floats by index. THE ROM NEEDS THE ARRAY, and
 * func_8018FF50 is where it shows: for `[i - 3]` on an array that is a
 * struct member, expand_expr adds the member's address FIRST
 * (`addu $v1,$s0,$v0` at 0x80190D5C, 0x80190DA4, 0x80190EE8, 0x80190F80),
 * because the index term (i * 4 - 12) is a sum and not a bare product when
 * it meets the base; through a pointer, as in `(&v.x)[i - 3]`, the C front
 * end has already moved the constant onto the pointer, the product stands
 * alone and goes first. Measured on that function: five pointer spellings
 * and a cast to `f32 (*)[3]` all give 1071/1077, an array member 1077.
 * So the original declared these three floats as an array, alone or beside
 * x/y/z. include/structs.h's Vec3f cannot say that (it is a plain struct
 * and the tree assigns it whole), so the array view is taken here; the note
 * at Actor.unk78 there lists this as open. */
typedef union Vec3fA {
    Vec3f xyz;
    f32   v[3];
} Vec3fA;
#define VEC_AT(vec, i) (((Vec3fA *)&(vec))->v[i])

#define ABS(x) ((x) > 0.0f ? (x) : -(x))

extern ListH D_802994B0;
extern s32 D_80299508[100];
extern u8 D_801EEBAC;

void func_8018E7A4(NodeH *n);
void func_8018E888(ListG *l);
void func_8018E914(ListG *l);
void func_8018E9AC(NodeG *n);
s32 func_8018FE98(ListF *l);
s32 func_8018FF50(Cond *c);

/* Inserts at the head of the caller's list. */
void func_8018E660(NodeF *n, ListF *l) {
    if (n->next == NULL) {
        l->count++;
        n->prev = &l->sentinel;
        n->next = l->sentinel.next;
        l->sentinel.next->prev = n;
        l->sentinel.next = n;
    }
}

/* The mirror of func_8018E660: appends at the tail, and on a list whose count
 * is at +0x28 rather than +0x10. */
void func_8018E698(NodeF *n, ListG *l) {
    if (n->next == NULL) {
        l->count++;
        n->next = &l->sentinel;
        n->prev = l->sentinel.prev;
        l->sentinel.prev->next = n;
        l->sentinel.prev = n;
    }
}

void func_8018E6D0(ListF *l) {
    l->count = 0;
    l->sentinel.prev = &l->sentinel;
    l->sentinel.next = &l->sentinel;
    l->unk16 = -1;
}

void func_8018E6E8(ListG *l) {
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
 *    giv at all: 2/9 each on the equivalent func_80191260.
 *  - the sentinel initialisation must be the chained assignment. The store to
 *    the member at offset 0 is addressed off the count's base (-0x50($v0))
 *    while the store to offset 4 is a separate lui/%lo macro, which gas at -O1
 *    will not split and so cannot move into the jr's delay slot -- hence the
 *    empty slot. Every plain two-statement order folds the second store into
 *    -0x4C($v0) and then into the slot. Same mechanism as func_8018B3D8. */
void func_8018E6F8(void) {
    s32 i = 99;

    do {
        D_80299508[i--] = 0;
    } while (i >= 0);
    D_802994B0.count = 0;
    D_802994B0.sentinel.next = D_802994B0.sentinel.prev = &D_802994B0.sentinel;
}

/* THIS OBJECT NOW OWNS ITS .rodata RUN -- rcsid run 40, ROM 0xA810..0xAA50,
 * declared as a ".rodata, code_8018E660" subsegment in glover.yaml.  So a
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
 * (src/code_80133E60.c has the measurement, notes/STITCH_FREE.md the recipe),
 * so they have to stay ahead of everything in this file that emits rodata.
 * Until this was done the pair was a GLOBAL_ASM pragma for D_80109810.  The
 * function pragmas that remain carry their own literals, and inside an owned
 * block the order of the units in this .c is the order of the bytes. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

NodeH *func_8018E738(void) {
    NodeH *n = func_8013FCDC(0x50, 1, "Puzzle");

    func_8018E7A4(n);
    n->unk08.count = 0;
    n->unk08.sentinel.prev = &n->unk08.sentinel;
    n->unk08.sentinel.next = &n->unk08.sentinel;
    n->unk08.unk16 = -1;
    n->unk20.count = 0;
    n->unk20.sentinel.prev = &n->unk20.sentinel;
    n->unk20.sentinel.next = &n->unk20.sentinel;
    return n;
}

/* Inserts at the head of the file-scope registry func_8018E6F8 initialises. */
void func_8018E7A4(NodeH *n) {
    if (n->next == NULL) {
        D_802994B0.count++;
        n->prev = &D_802994B0.sentinel;
        n->next = D_802994B0.sentinel.next;
        D_802994B0.sentinel.next->prev = n;
        D_802994B0.sentinel.next = n;
    }
}

void func_8018E7F4(void) {
    NodeH *n;

    D_801EEBAC = 0;
    for (n = D_802994B0.sentinel.next; n != &D_802994B0.sentinel; n = n->next) {
        if (n->unk08.unk16 != 0 && func_8018FE98(&n->unk08)) {
            n->unk08.unk16--;
            func_8018E914(&n->unk20);
        }
        if (n->unk20.unk2C) {
            func_8018E888(&n->unk20);
        }
    }
}

void func_8018E888(ListG *l) {
    NodeG *n;
    s32 done = 0;

    for (n = (NodeG *)l->sentinel.next; n != (NodeG *)&l->sentinel; n = (NodeG *)n->links.next) {
        if (n->unk08 != -1) {
            if (n->unk08 == 0) {
                func_8018E9AC(n);
            }
            n->unk08--;
        } else {
            done++;
        }
    }
    if (done == l->count) {
        l->unk2C = 0;
    }
}

void func_8018E914(ListG *l) {
    NodeG *n;

    l->unk2C = 1;
    for (n = (NodeG *)l->sentinel.next; n != (NodeG *)&l->sentinel; n = (NodeG *)n->links.next) {
        if (n->unk08 == -1) {
            if (n->unk20 & 0x200) {
                n->unk08 = n->unk0A + func_80147000(6) * 5;
            } else {
                n->unk08 = n->unk0A;
            }
        }
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018E660/func_8018E9AC.s")

s32 func_8018FE98(ListF *l) {
    NodeF *n;
    s32 i;

    if (l->unk14 == 0) {
        for (n = l->sentinel.next; n != &l->sentinel; n = n->next) {
            if (!func_8018FF50((Cond *)n)) {
                return 0;
            }
        }
        return 1;
    }
    i = 0;
    for (n = l->sentinel.next; n != &l->sentinel; n = n->next) {
        if (func_8018FF50((Cond *)n) == 1) {
            i++;
            if (i == l->unk14) {
                return 1;
            }
        }
    }
    return 0;
}

/* Evaluates one condition. Kinds 18..35 are about the world: a script
 * variable against a value or against another variable (18..21; an id of
 * 100 or more means D_80299508[id - 100] against D_80299508[value]), the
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
s32 func_8018FF50(Cond *c) {
    Vec3f v;
    Plat *p;
    Plat *it;
    Pickup *n;
    GaribGroup *g;
    Garib *s;
    s32 i;

    switch (c->unk08) {
    case 35:
        if (c->unk0A != 0) {
            return D_80290188[5 + c->unk09] > 0;
        }
        return D_80290188[5 + c->unk09] == 0;
    case 34:
        switch (c->unk0A) {
        case 0:
            for (n = D_80299290.sentinel.prev; n != &D_80299290.sentinel; n = n->prev) {
                if (n->unkFE == c->unk09) {
                    return 1;
                }
            }
            return 0;
        case 1:
            for (n = D_80299290.sentinel.prev; n != &D_80299290.sentinel; n = n->prev) {
                if (n->unkFE == c->unk09) {
                    return 0;
                }
            }
            return 1;
        case 2:
            for (g = D_802993A0.sentinel.next; g != &D_802993A0.sentinel; g = g->next) {
                if (g->unkD2 == c->unk09) {
                    for (s = g->unk0C; s != (Garib *)&g->unk08; s = s->next) {
                        if (s->unk0D != 0) {
                            return 1;
                        }
                    }
                }
            }
            return 0;
        case 3:
            for (g = D_802993A0.sentinel.next; g != &D_802993A0.sentinel; g = g->next) {
                if (g->unkD2 == c->unk09) {
                    for (s = g->unk0C; s != (Garib *)&g->unk08; s = s->next) {
                        if (s->unk0D != 0) {
                            return 0;
                        }
                    }
                }
            }
            return 1;
        }
    case 18:
        if (c->unk09 >= 100) {
            return D_80299508[c->unk09 - 100] == D_80299508[c->unk0A];
        }
        return D_80299508[c->unk09] == c->unk0A;
    case 19:
        if (c->unk09 >= 100) {
            return D_80299508[c->unk09 - 100] != D_80299508[c->unk0A];
        }
        return D_80299508[c->unk09] != c->unk0A;
    case 20:
        if (c->unk09 >= 100) {
            return D_80299508[c->unk09 - 100] > D_80299508[c->unk0A];
        }
        return D_80299508[c->unk09] > c->unk0A;
    case 21:
        if (c->unk09 >= 100) {
            return D_80299508[c->unk09 - 100] < D_80299508[c->unk0A];
        }
        return D_80299508[c->unk09] < c->unk0A;
    case 24:
        if (c->unk0A != 0) {
            for (i = 0; i < D_801F0198; i++) {
                if (D_802996E8[i].ai.unk19C == c->unk09 && D_802996E8[i].actor.unk22 != 0) {
                    return 0;
                }
            }
            return 1;
        }
        for (i = 0; i < D_801F0198; i++) {
            if (D_802996E8[i].ai.unk19C == c->unk09 && D_802996E8[i].actor.unk22 != 0) {
                return 1;
            }
        }
        return 0;
    case 25:
        return 1;
    case 26:
        return func_80148F10(c->unk0C, &D_802902D8.unk34);
    case 32:
        v.x = ((CondCyl *)c->unk0C)->x;
        v.z = ((CondCyl *)c->unk0C)->z;
        if (func_80148DB0(&v, &D_802902D8.unk34) < ((CondCyl *)c->unk0C)->radius &&
                D_802902D8.unk34.y <= ((CondCyl *)c->unk0C)->top &&
            ((CondCyl *)c->unk0C)->bottom <= D_802902D8.unk34.y) {
            return 1;
        }
        return 0;
    case 27:
        return func_80148EBC(&D_802902D8.unk34, c->unk0C) < ((CondSphere *)c->unk0C)->radius * ((CondSphere *)c->unk0C)->radius;
    case 28:
        return func_80148F10(c->unk0C, &D_8029F978.unk34);
    case 29:
        return func_80148EBC(&D_8029F978.unk34, c->unk0C) < ((CondSphere *)c->unk0C)->radius * ((CondSphere *)c->unk0C)->radius;
    case 30:
        return func_80148F10(c->unk0C, &D_8028F8E0.unk34);
    case 31:
        return func_80148EBC(&D_8028F8E0.unk34, c->unk0C) < ((CondSphere *)c->unk0C)->radius * ((CondSphere *)c->unk0C)->radius;
    default:
        break;
    }
    it = &D_802904D0.sentinel;
    do {
        it = func_8017DBD8(it, c->unk09);
        if (it != NULL) {
            p = it;
            switch (c->unk08) {
            case 0:
                if (p->unk38->unk57 != c->unk0A) {
                    return 0;
                }
                if (p->act.unk74 != 0.0f) {
                    return 0;
                }
                break;
            case 3:
                if (c->unk0A == -1) {
                    if (p->act.unk74 == 0.0f) {
                        return 0;
                    }
                    v.x = p->act.unk34.x - p->unk38->stops[p->unk38->unk57]->pos.x;
                    v.y = p->act.unk34.y - p->unk38->stops[p->unk38->unk57]->pos.y;
                    v.z = p->act.unk34.z - p->unk38->stops[p->unk38->unk57]->pos.z;
                    if (p->act.unk74 <= sqrtf(v.x * v.x + v.y * v.y + v.z * v.z)) {
                        return 1;
                    }
                    return 0;
                }
                if (p->unk38->unk57 != c->unk0A ||
                    p->unk38->unk50 != p->unk38->stops[p->unk38->unk57]->unk0C) {
                    return 0;
                }
                break;
            case 1:
                if (c->unk0A == -1) {
                    if (p->unk2C->unk00 != 0.0f) {
                        return 0;
                    }
                } else {
                    if (((p->unk2C->unk0D + p->unk2C->unk0C - 1) % p->unk2C->unk0C != c->unk0A)) {
                        return 0;
                    }
                    if (p->unk2C->unk00 != 0.0f) {
                        return 0;
                    }
                }
                break;
            case 4:
                if (((p->unk2C->unk0D + p->unk2C->unk0C - 1) % p->unk2C->unk0C != c->unk0A) ||
                    p->unk2C->unk0E != p->unk2C->unk0A) {
                    return 0;
                }
                break;
            case 2:
                if (((p->unk28->unk0D + p->unk28->unk0C - 1) % p->unk28->unk0C != c->unk0A) ||
                    p->unk28->unk0A == 0) {
                    return 0;
                }
                break;
            case 5:
                if (((p->unk28->unk0D + p->unk28->unk0C - 1) % p->unk28->unk0C != c->unk0A) ||
                    p->unk28->unk0A != p->unk28->unk08) {
                    return 0;
                }
                break;
            case 6:
                if ((D_802902D8.unkD8->unk178[0] == p && c->unk0A != 0) ||
                    (D_802902D8.unkD8->unk178[0] != p && c->unk0A == 0)) {
                    return 1;
                }
                return 0;
            case 7:
                if ((c->unk0A == 0 && D_802902D8.unkD8->unk178[1] == p && D_802902D8.unkD8->unk178[0] != p) ||
                    (D_802902D8.unkD8->unk178[0] == p && D_802902D8.unkD8->unk178[1] != p &&
                     (c->unk0A == 1 ||
                         (c->unk0A == 2 && D_8028FBD8.unk12 < 3 && D_802902D8.unkD4->unk04 == 0x13)))) {
                    return 1;
                }
                return 0;
            case 8:
                if ((D_8029F978.unkD8->unk178[0] == p && c->unk0A != 0) ||
                    (D_8029F978.unkD8->unk178[0] != p && c->unk0A == 0)) {
                    return 1;
                }
                return 0;
            case 9:
                if ((c->unk0A != 0 && D_8029F978.unkD8->unk178[0] == p && D_8029F978.unkD8->unk178[1] != p) ||
                    (c->unk0A == 0 && D_8029F978.unkD8->unk178[1] == p && D_8029F978.unkD8->unk178[0] != p)) {
                    return 1;
                }
                return 0;
            case 10:
                if (c->unk0A != 0) {
                    for (i = 0; i < D_801F0198; i++) {
                        if (D_802996E8[i].actor.unkD8->unk178[0] == p) {
                            return 1;
                        }
                    }
                    return 0;
                }
                for (i = 0; i < D_801F0198; i++) {
                    if (D_802996E8[i].actor.unkD8->unk178[0] == p) {
                        break;
                    }
                }
                if (i != D_801F0198) {
                    return 0;
                }
                break;
            case 11:
                if (c->unk0A != 0) {
                    for (i = 0; i < D_801F0198; i++) {
                        if (D_802996E8[i].actor.unkD8->unk178[0] == p &&
                                D_802996E8[i].actor.unkD8->unk178[1] != p) {
                            return 1;
                        }
                    }
                    return 0;
                }
                for (i = 0; i < D_801F0198; i++) {
                    if (D_802996E8[i].actor.unkD8->unk178[1] == p && D_802996E8[i].actor.unkD8->unk178[0] !=
                            p) {
                        return 1;
                    }
                }
                return 0;
            case 12:
                if ((D_802902D8.unkD8->unk178[2] == p && c->unk0A != 0) ||
                    (D_802902D8.unkD8->unk178[2] != p && c->unk0A == 0)) {
                    return 1;
                }
                return 0;
            case 13:
                if ((c->unk0A != 0 && D_802902D8.unkD8->unk178[2] == p && D_802902D8.unkD8->unk178[3] != p) ||
                    (c->unk0A == 0 && D_802902D8.unkD8->unk178[3] == p && D_802902D8.unkD8->unk178[2] != p)) {
                    return 1;
                }
                return 0;
            case 14:
                if ((D_8029F978.unkD8->unk178[2] == p && c->unk0A != 0) ||
                    (D_8029F978.unkD8->unk178[2] != p && c->unk0A == 0)) {
                    return 1;
                }
                return 0;
            case 15:
                if ((c->unk0A != 0 && D_8029F978.unkD8->unk178[2] == p && D_8029F978.unkD8->unk178[3] != p) ||
                    (c->unk0A == 0 && D_8029F978.unkD8->unk178[3] == p && D_8029F978.unkD8->unk178[2] != p)) {
                    return 1;
                }
                return 0;
            case 16:
                if (c->unk0A != 0) {
                    for (i = 0; i < D_801F0198; i++) {
                        if (D_802996E8[i].actor.unkD8->unk178[2] == p) {
                            return 1;
                        }
                    }
                    return 0;
                }
                for (i = 0; i < D_801F0198; i++) {
                    if (D_802996E8[i].actor.unkD8->unk178[2] == p) {
                        break;
                    }
                }
                if (i != D_801F0198) {
                    return 0;
                }
                break;
            case 17:
                if (c->unk0A != 0) {
                    for (i = 0; i < D_801F0198; i++) {
                        if (D_802996E8[i].actor.unkD8->unk178[2] == p &&
                                D_802996E8[i].actor.unkD8->unk178[3] != p) {
                            return 1;
                        }
                    }
                    return 0;
                }
                for (i = 0; i < D_801F0198; i++) {
                    if (D_802996E8[i].actor.unkD8->unk178[3] == p && D_802996E8[i].actor.unkD8->unk178[2] !=
                            p) {
                        return 1;
                    }
                }
                return 0;
            case 22:
                if (c->unk0A < 3) {
                    if (p->unk20 != NULL) {
                        if (VEC_AT(p->act.unk34, c->unk0A) - VEC_AT(p->unk20->act.unk34, c->unk0A) !=
                                p->unk44->unk00[c->unk0A]) {
                            return 0;
                        }
                    } else {
                        if (VEC_AT(p->act.unk34, c->unk0A) != p->unk44->unk00[c->unk0A]) {
                            return 0;
                        }
                    }
                } else {
                    if (p->unk20 != NULL) {
                        if (VEC_AT(p->act.unk34, c->unk0A - 3) - VEC_AT(p->unk20->act.unk34, c->unk0A - 3) !=
                                p->unk44->unk00[c->unk0A - 3] + p->unk44->unk00[c->unk0A]) {
                            return 0;
                        }
                    } else {
                        if (VEC_AT(p->act.unk34, c->unk0A - 3) != p->unk44->unk00[c->unk0A - 3] +
                                p->unk44->unk00[c->unk0A]) {
                            return 0;
                        }
                    }
                }
                break;
            case 23:
                if (c->unk0A < 3) {
                    if (p->unk20 != NULL) {
                        if (ABS(VEC_AT(p->act.unk34, c->unk0A) - VEC_AT(p->unk20->act.unk34, c->unk0A) -
                                p->unk44->unk00[c->unk0A]) > 0.0001 ||
                            ABS(VEC_AT(p->act.unk4C, c->unk0A) - VEC_AT(p->unk20->act.unk4C, c->unk0A) -
                                p->unk44->unk00[c->unk0A]) <= 0.0001) {
                            return 0;
                        }
                    } else {
                        if (ABS(VEC_AT(p->act.unk34, c->unk0A) - p->unk44->unk00[c->unk0A]) > 0.0001 ||
                            ABS(VEC_AT(p->act.unk40, c->unk0A) - p->unk44->unk00[c->unk0A]) <= 0.0001) {
                            return 0;
                        }
                    }
                } else {
                    if (p->unk20 != NULL) {
                        if (ABS(VEC_AT(p->act.unk34, c->unk0A - 3) - VEC_AT(p->unk20->act.unk34, c->unk0A -
                                3) - p->unk44->unk00[c->unk0A - 3] - p->unk44->unk00[c->unk0A]) > 0.0001 ||
                            ABS(VEC_AT(p->act.unk4C, c->unk0A - 3) - VEC_AT(p->unk20->act.unk4C, c->unk0A -
                                3) - p->unk44->unk00[c->unk0A - 3] - p->unk44->unk00[c->unk0A]) <= 0.0001) {
                            return 0;
                        }
                    } else {
                        if (ABS(VEC_AT(p->act.unk34, c->unk0A - 3) - p->unk44->unk00[c->unk0A - 3] -
                                p->unk44->unk00[c->unk0A]) > 0.0001 ||
                            ABS(VEC_AT(p->act.unk40, c->unk0A - 3) - p->unk44->unk00[c->unk0A - 3] -
                                p->unk44->unk00[c->unk0A]) <= 0.0001) {
                            return 0;
                        }
                    }
                }
                break;
            case 33:
                return 0;
            }
        }
    } while (it != NULL);
    return 1;
}

s32 func_80191024(s16 a) {
    s32 r = 0;

    if (a == 25 || a == 26 || a == 27 || a == 28 || a == 29 || a == 30 ||
        a == 31 || a == 32 || a == 41 || a == 39 || a == 40) {
        r = 1;
    }
    return r;
}

s32 func_801910AC(s16 a) {
    s32 r = 0;

    if (a == 25 || a == 26 || a == 27 || a == 28 || a == 29 || a == 30 ||
        a == 31 || a == 32) {
        r = 1;
    }
    return r;
}
