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
 * Every function is decompiled.  The point of the carve was that it could
 * be: a function in an uncarved blob cannot be worked at all, because its
 * object's rodata ownership and its neighbours are unknown.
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

/* What a camera action carries (src/code_80182090.c allocates it, 0x18
 * bytes, "CamAction"): a position or a single value in its first word, and
 * a fourth float. Kind 40's first word is a picture's key instead. */
typedef struct CamAction {
    /* 0x00 */ Vec3f unk00;
    /* 0x0C */ f32   unk0C;
    /* 0x10 */ u8    pad10[8];
} CamAction;

/* What a ListG holds, one action of a puzzle: a countdown at +0x08, reloaded
 * from +0x0A (plus a random 0..5 step when flag 0x200 is set) and fired
 * through func_8018E9AC when it reaches zero; -1 is idle. The twelve bytes
 * at +0x14 are read both ways by func_8018E9AC -- as up to six halfwords
 * (lh at 0x8018ECB0..0x8018ECD4, lhu at 0x8018EC08) and as a vector (copied
 * whole at 0x8018F114, lwc1 at 0x8018FDC4) -- and the loader fills them
 * either way by kind, so they are a union. */
typedef struct NodeG {
    /* 0x00 */ NodeF links;
    /* 0x08 */ s16 unk08;
    /* 0x0A */ s16 unk0A;
    /* 0x0C */ s16 unk0C;
    /* 0x0E */ s16 unk0E;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ union {
        Vec3f vec;
        s16   w[6];
    } unk14;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ CamAction *unk24;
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
    /* 0x52 */ u8    pad52[2];
    /* 0x54 */ s8    unk54;
    /* 0x55 */ u8    unk55;
    /* 0x56 */ u8    unk56;
    /* 0x57 */ u8    unk57;
};

struct PlatSpin {
    /* 0x00 */ f32 unk00;
    /* 0x04 */ s8  unk04[3];
    /* 0x07 */ u8  pad07[3];
    /* 0x0A */ s16 unk0A;
    /* 0x0C */ u8  unk0C;
    /* 0x0D */ u8  unk0D;
    /* 0x0E */ s16 unk0E;
    /* 0x10 */ u8  pad10[0x40];
    /* 0x50 */ f32 unk50[3];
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
 * ListC), as far as func_8018FF50 walks them and func_8018E9AC sets up the
 * pickup func_8018DD54 hands back. */
typedef struct Pickup {
    /* 0x00 */ struct Pickup *prev;
    /* 0x04 */ u8  pad04[0x10];
    /* 0x14 */ Actor act;
    /* 0xF8 */ u8  padF8[6];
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
/* What func_8018E9AC reaches, each as far as it reads it. The registries
 * are the owning files' (the list types and their names are theirs:
 * src/code_801B7B40.c's ListN and ListO, src/code_801779C0.c's ListR,
 * src/code_8018A9D0.c's List, src/code_8011C7F0.c's ListC), cut down to the
 * members used here and padded to the owners' sizes. */
struct StatsTrig;

struct PlatRest {
    /* 0x00 */ u8  pad00[2];
    /* 0x02 */ s16 unk02;
};

struct PlatFan {
    /* 0x00 */ Vec3f unk00;
    /* 0x0C */ s16   unk0C;
    /* 0x0E */ u8    pad0E[2];
    /* 0x10 */ f32   unk10;
};

struct PlatTele {
    /* 0x00 */ Vec3f unk00;
    /* 0x0C */ s16   unk0C;
    /* 0x0E */ s16   unk0E;
};

struct PlatCat {
    /* 0x00 */ Vec3f unk00;
    /* 0x0C */ f32   unk0C;
    /* 0x10 */ f32   unk10;
    /* 0x14 */ s16   unk14;
};

typedef struct Fog {
    /* 0x00 */ u8  r;
    /* 0x01 */ u8  g;
    /* 0x02 */ u8  b;
    /* 0x03 */ u8  enable;
    /* 0x04 */ s16 min;
    /* 0x06 */ s16 max;
} Fog;

typedef struct NmeType {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ f32 scale;
    /* 0x08 */ s32 unk08;
} NmeType;

typedef struct NodeN {
    /* 0x00 */ struct NodeN *prev;
    /* 0x04 */ struct NodeN *next;
    /* 0x08 */ u8 pad08[5];
    /* 0x0D */ u8 unk0D;
    /* 0x0E */ u8 pad0E[0x3A];
    /* 0x48 */ SfxSlot sfx;
    /* 0x64 */ Vec3f unk64;
} NodeN; /* 0x70 */

typedef struct ListN {
    /* 0x00 */ NodeN sentinel;
    /* 0x70 */ s32 count;
} ListN;

typedef struct NodeO {
    /* 0x00 */ struct NodeO *prev;
    /* 0x04 */ struct NodeO *next;
    /* 0x08 */ u8 pad08[0x28];
    /* 0x30 */ u8 unk30;
    /* 0x31 */ u8 unk31;
    /* 0x32 */ u8 pad32[0x26];
    /* 0x58 */ SfxSlot sfx;
    /* 0x74 */ Vec3f unk74;
} NodeO; /* 0x80 */

typedef struct ListO {
    /* 0x00 */ NodeO sentinel;
    /* 0x80 */ s32 count;
} ListO;

typedef struct NodeP {
    /* 0x00 */ struct NodeP *prev;
    /* 0x04 */ struct NodeP *next;
    /* 0x08 */ SfxSlot slot;
    /* 0x24 */ u8 pad24[0x28];
} NodeP; /* 0x4C */

typedef struct ListR {
    /* 0x00 */ NodeP sentinel;
    /* 0x4C */ s32   count;
} ListR;

typedef struct Node {
    /* 0x00 */ u8  pad00[0x24];
    /* 0x24 */ s32 unk24;
    /* 0x28 */ u8  pad28[0x14];
} Node; /* 0x3C */

typedef struct List {
    /* 0x00 */ Node sentinel;
    /* 0x3C */ s32 count;
} List;

typedef struct Asset {
    /* 0x00 */ u8  pad00[0xE];
    /* 0x0E */ u16 unk0E;
} Asset;

typedef struct ObjC {
    /* 0x00 */ struct ObjC *next;
    /* 0x04 */ u8   pad04[0x44];
    /* 0x48 */ Asset *unk48;
    /* 0x4C */ u8   pad4C[0x24];
} ObjC; /* 0x70 */

typedef struct ListC {
    /* 0x00 */ ObjC head;
    /* 0x70 */ s32  count;
} ListC;

typedef struct NodeJ {
    /* 0x00 */ u8  pad00[0x34];
    /* 0x34 */ f32 unk34;
} NodeJ;

extern ListN D_802AAF60;
extern ListO D_802AA7A0;
extern ListR D_802903C0;
extern List D_80299210;
extern ListC D_8028F350;
extern Fog D_801ED400;
extern Fog D_8028D7E0;
extern NmeType D_801EFDE4[];
extern s32 D_801EEB70;
extern s32 D_801EEB74;
/* Where the camera was last sent by action 19, and the frame it was. */
extern Vec3f D_802994A0;
extern s32 D_802994AC;

s32 func_80191024(s16 a);
Plat *func_8017DBA0(s32 id);
NodeN *func_801B97EC(NodeN *n, s32 id);
NodeO *func_801B985C(NodeO *n, s32 id);
NodeP *func_801B9824(NodeP *n, s32 id);
void func_801779C0(NodeP *n);
void func_80178B6C(s32 arg0, s32 arg1, Vec3f *arg2, s16 arg3, s16 arg4, s16 arg5, s16 arg6, s16 arg7, s16 arg8,
                   f32 arg9);
void func_8018E260(s32 points);
Pickup *func_8018DD54(s16 type, Vec3f *pos, s16 arg2, s16 arg3);
void func_801B7764(Vec3f *pos, s32 arg1, s32 arg2);
void func_8012AD30(s32 arg0);
NodeJ *func_801B5458(s32 id);
void func_801919F4(Unk300 *o, s32 type);
Node *func_8018B2D4(Node *n, s32 id);
void func_8018B4C4(s16 id, f32 height);
f32 func_80147460(f32 y, f32 x);

void func_8018E9AC(NodeG *a);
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
 * Until this was done the pair was a GLOBAL_ASM pragma for D_80109810.
 * Inside an owned block the order of the units in this .c is the order of
 * the bytes. */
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

/* Carries out one action of a puzzle: a->unk0C is what to do, a->unk0E what
 * to do it to (a platform id, a variable, a group), a->unk10 the value and
 * a->unk20 flag bits; the camera kinds (func_80191024) carry a CamAction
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
 *    0x48($sp), whose address goes to func_80141720 (0x8018EE00); the loop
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
void func_8018E9AC(NodeG *a) {
    Vec3f v;
    Vec3f d;
    NodeP *q;
    Plat *it;
    Plat *p;
    NodeN *n;
    NodeO *o;
    NodeP *r;
    Node *b;
    Pickup *g;
    s32 i;

    if (func_80191024(a->unk0C)) {
        if (D_8028F9C8.unk16C != 0) {
            return;
        }
        D_8028F9C8.unk1A0 = 0;
    }
    if (a->unk0C == 0 && a->unk0E < 0) {
        p = func_8017DBA0(-a->unk0E);
        p->act.unk34.y += p->act.unk58.y = a->unk10;
        return;
    }
    if (a->unk0C == 7) {
        if (a->unk20 & 0x100) {
            n = &D_802AAF60.sentinel;
            do {
                n = func_801B97EC(n, a->unk0E);
                if (n != NULL) {
                    n->unk0D = a->unk10;
                    if (n->unk0D == 0 && n->sfx.handle != 0) {
                        func_80178704(&n->sfx);
                    }
                }
            } while (n != NULL);
        }
        if (a->unk20 & 0x400) {
            o = &D_802AA7A0.sentinel;
            do {
                o = func_801B985C(o, a->unk0E);
                if (o != NULL) {
                    o->unk30 = a->unk10;
                    if (o->unk30 == 0) {
                        if (o->sfx.handle != 0) {
                            func_80178704(&o->sfx);
                        }
                    } else if (o->unk31 != 0) {
                        func_801785E0(&o->sfx, 60, 100, &o->unk74, 0x80);
                    }
                }
            } while (o != NULL);
        }
    }
    switch (a->unk0C) {
    case 42:
        func_8018E260(a->unk10);
        break;
    case 41:
        D_801ED400.r = a->unk14.w[0];
        D_801ED400.g = a->unk14.w[1];
        D_801ED400.b = a->unk14.w[2];
        D_801ED400.min = a->unk14.w[3];
        D_801EC7DA = a->unk14.w[4];
        D_8028D7E0 = D_801ED400;
        break;
    case 40:
        func_8014FCF8((void **)&D_8028F350.head.next->unk48, *(s32 *)a->unk24, 1);
        D_8028F350.head.next->unk48->unk0E--;
        break;
    case 39:
        if (a->unk14.w[1] > 0) {
            func_80178B6C(a->unk14.w[0], a->unk14.w[1], &a->unk24->unk00, a->unk14.w[2], a->unk14.w[3], a->unk14.w[4],
                          a->unk14.w[5], a->unk10, a->unk0E, 0.0f);
        } else if (a->unk14.w[1] < 0) {
            if (a->unk10 != 0.0f) {
                p = func_8017DBA0(a->unk10);
                func_801499A0(&v, &a->unk24->unk00, &p->act.unk9C);
                v.x += p->act.unk34.x;
                v.y += p->act.unk34.y;
                v.z += p->act.unk34.z;
                func_80178134(a->unk14.w[0], &v, -a->unk14.w[1], a->unk14.w[2]);
            } else {
                func_80178134(a->unk14.w[0], &a->unk24->unk00, -a->unk14.w[1], a->unk14.w[2]);
            }
        } else {
            r = &D_802903C0.sentinel;
            do {
                r = func_801B9824(r, a->unk0E);
                q = r;
                if (q != NULL) {
                    if (q->slot.handle != 0) {
                        func_80178704(&q->slot);
                    }
                    func_801779C0(q);
                    func_80141720((void **)&q);
                }
            } while (r != NULL);
        }
        break;
    case 38:
        D_801EFCFC = 0;
        D_8029F978.unk28 |= 0x19;
        break;
    case 20:
        D_801EEB74 = a->unk10;
        if (D_801F9628.count != 0 && D_801F9628.head.next->unk08 != 0) {
            D_8028F9C8.unk000 = a->unk10;
        }
        break;
    case 21:
        D_801EEB70 = a->unk10;
        break;
    case 14:
        g = func_8018DD54(a->unk0E, &a->unk14.vec, 0, a->unk20);
        g->unkFE = a->unk10;
        g->act.unkBC.x = g->act.unkBC.y = g->act.unkBC.z = 0.0f;
        func_801B7764(&g->act.unk34, 6, 0x13);
        func_8014D61C(0, 0, 0xFF, 0xF5, -0x1E);
        break;
    case 36:
        func_8012AD30(a->unk0E);
        break;
    case 35:
        D_801ED680 = a->unk10;
        break;
    case 34:
        func_801B9894(a->unk14.w[0], a->unk14.w[1], a->unk14.w[2], a->unk14.w[3], 3);
        break;
    case 33:
        func_801B5458(a->unk0E)->unk34 = a->unk10;
        break;
    case 11:
        if (a->unk20 & 0x80) {
            D_80299508[a->unk0E] = D_80299508[(s32)a->unk10];
        } else {
            D_80299508[a->unk0E] = a->unk10;
        }
        break;
    case 12:
        if (a->unk20 & 0x80) {
            D_80299508[a->unk0E] += D_80299508[(s32)a->unk10];
        } else {
            D_80299508[a->unk0E] += a->unk10;
        }
        break;
    case 13:
        if (a->unk20 & 0x80) {
            D_80299508[a->unk0E] -= D_80299508[(s32)a->unk10];
        } else {
            D_80299508[a->unk0E] -= a->unk10;
        }
        break;
    case 19:
        if (D_802902D8.unkD4->unk0C == NULL && D_801EC740 != 0 && D_8028FBD8.unk508->unk54->unk02 == 0) {
            D_802994A0 = a->unk14.vec;
            D_801EEBAC = 1;
            D_802994AC = D_802004E0;
        }
        break;
    case 18:
        if (D_8028F9C8.unk12C == 0 && D_802902D8.unkD4->unk0C == NULL && D_801EC740 != 0 &&
            D_8028FBD8.unk508->unk54->unk02 == 0) {
            if (D_802004E0 == D_802994AC) {
                func_80162EAC(D_802994A0.x, D_802994A0.y, D_802994A0.z, &a->unk14.vec, &D_801ED3C4, a->unk10,
                              a->unk20);
            } else {
                func_80162EAC(D_8028F8E0.unk34.x, D_8028F8E0.unk34.y, D_8028F8E0.unk34.z, &a->unk14.vec, &D_801ED3C4,
                              a->unk10, a->unk20);
            }
            D_801EEBAC = 1;
        }
        break;
    case 22:
        for (i = 0; i < D_801F0198; i++) {
            if (D_802996E8[i].ai.unk19C == a->unk0E) {
                func_80197794(&D_802996E8[i], a->unk10, 1);
            }
        }
        break;
    case 15:
        for (i = 0; i < D_801F0198; i++) {
            if (D_802996E8[i].ai.unk19C == a->unk0E && D_802996E8[i].actor.unk22 == 0) {
                D_802996E8[i].actor.unk22 = 1;
                func_801919F4(&D_802996E8[i], D_802996E8[i].actor.unk20);
                D_802996E8[i].actor.unk34 = a->unk14.vec;
                D_802996E8[i].actor.unkBC.x = D_802996E8[i].actor.unkBC.y = D_802996E8[i].actor.unkBC.z =
                    D_801EFDE4[D_802996E8[i].actor.unk20].scale;
                func_8015C840(&D_802996E8[i].actor);
                func_801B7764(&D_802996E8[i].actor.unk34, 6, 0x13);
                if (D_801E7530[0].unk01 == 15) {
                    func_8014D61C(0xFF, 0, 0, 0xF5, -0x1E);
                }
            }
        }
        break;
    case 23:
        b = &D_80299210.sentinel;
        while ((b = func_8018B2D4(b, a->unk0E)) != NULL) {
            b->unk24 = a->unk10;
        }
        break;
    case 24:
        if (a->unk20 >= 0) {
            func_8018B4C4(a->unk0E, a->unk10);
            a->unk20--;
        }
        break;
    case 25:
        D_8028F9C8.unk160 = a->unk24->unk00.x;
        break;
    case 26:
        D_801EEBAC = 1;
        D_8028F9C8.unk15C = a->unk24->unk00.x;
        break;
    case 32:
        D_8028F9C8.unk130 = 1;
        D_801EEBAC = 1;
        if (a->unk24->unk00.z != 0.0f) {
            v.x = a->unk24->unk00.x;
            v.z = a->unk24->unk00.y;
            v.y = D_802902D8.unk34.y;
            d.x = D_802902D8.unk34.x - v.x;
            d.y = D_802902D8.unk34.y - v.y;
            d.z = D_802902D8.unk34.z - v.z;
            func_80149568(&d);
            d.x *= a->unk24->unk00.z;
            d.z *= a->unk24->unk00.z;
            func_80149428(&v, &v, &d);
        } else {
            v.x = a->unk24->unk00.x;
            v.z = a->unk24->unk00.y;
            v.y = D_802902D8.unk34.y;
            d.x = D_802902D8.unk34.x - v.x;
            d.y = D_802902D8.unk34.y - v.y;
            d.z = D_802902D8.unk34.z - v.z;
            func_80149568(&d);
            d.x *= D_8028F9C8.unk15C;
            d.z *= D_8028F9C8.unk15C;
            func_80149374(&v, &D_802902D8.unk34, &d);
        }
        v.y += D_8028F9C8.unk160;
        D_8028F9C8.unk134 = v;
        break;
    case 27:
        if (D_8028F9C8.unk1B0 != 1) {
            v.x = D_8028F9C8.unk100->x - D_8028F8E0.unk34.x;
            v.y = D_8028F9C8.unk100->y - D_8028F8E0.unk34.y;
            v.z = D_8028F9C8.unk100->z - D_8028F8E0.unk34.z;
            D_8028F9C8.unk158 = func_801496C8(func_80147460(v.x, v.z));
            D_8028F9C8.unk14C = 0;
        }
        D_8028F9C8.unk1AC = 1;
        break;
    case 29:
        if (a->unk24->unk0C < 0.0f) {
            D_8028F9C8.unk154 = -a->unk24->unk0C;
            D_8028F9C8.unk1B4 = 0;
        } else {
            D_8028F9C8.unk154 = a->unk24->unk0C;
        }
        D_8028F9C8.unk14C = 1;
        D_8028F9C8.unk150 = a->unk24->unk00.x;
        break;
    case 28:
        D_8028F9C8.unk130 = 1;
        D_8028F9C8.unk134 = a->unk24->unk00;
        D_801EEBAC = 1;
        break;
    case 31:
        D_8028F9C8.unk168 = 0;
        D_8028F9C8.unk134 = a->unk24->unk00;
        break;
    default:
        it = &D_802904D0.sentinel;
        do {
            it = func_8017DBD8(it, a->unk0E);
            if (it != NULL) {
                p = it;
                if (a->unk0C == 0 || a->unk0C == 3) {
                    it->unk78 = 0;
                    if (a->unk20 & 2) {
                        it->unk78 = 2;
                    } else if (a->unk20 & 1) {
                        it->unk78 = 1;
                    }
                } else if (a->unk0C == 2) {
                    it->unk7C = 0;
                    if (a->unk20 & 2) {
                        it->unk7C = 2;
                    } else if (a->unk20 & 1) {
                        it->unk7C = 1;
                    }
                } else if (a->unk0C == 1 || a->unk0C == 4) {
                    it->unk7A = 0;
                    if (a->unk20 & 2) {
                        it->unk7A = 2;
                    } else if (a->unk20 & 1) {
                        it->unk7A = 1;
                    }
                }
                switch (a->unk0C) {
                case 8:
                    p->unk5C = a->unk14.vec;
                    if (sqrtf(p->unk5C.x * p->unk5C.x + p->unk5C.y * p->unk5C.y + p->unk5C.z * p->unk5C.z) != 0.0f) {
                        p->unk14 |= 0x200;
                    } else {
                        p->unk14 &= ~0x200;
                    }
                    break;
                case 16:
                    p->act.unk58 = a->unk14.vec;
                    break;
                case 37:
                    p->unk38->unk54 = a->unk10;
                    break;
                case 0:
                    if (a->unk10 != 0.0f || (a->unk20 & 4)) {
                        if ((a->unk20 & 4) && a->unk10 != 0.0f && p->unk38->unk50 != 0) {
                            p->unk38->unk50 = 1;
                        }
                        if (a->unk10 != -1.0f) {
                            p->unk1C = a->unk10;
                        }
                        if ((a->unk20 & 4) && p->act.unk74 > p->unk1C) {
                            p->act.unk58.x *= p->unk1C / p->act.unk74;
                            p->act.unk58.y *= p->unk1C / p->act.unk74;
                            p->act.unk58.z *= p->unk1C / p->act.unk74;
                            p->act.unk74 = p->unk1C;
                        }
                    }
                    break;
                case 1:
                    if (a->unk10 != 0.0f || (a->unk20 & 4)) {
                        p->unk2C->unk00 = a->unk10;
                        if (a->unk20 & 4) {
                            if (a->unk10 != 0.0f && p->unk2C->unk0E != 0) {
                                p->unk2C->unk0E = 1;
                            }
                            for (i = 0; i < 3; i++) {
                                if (p->unk2C->unk04[i] != 0) {
                                    p->unk2C->unk50[i] = a->unk10;
                                }
                            }
                        }
                    }
                    break;
                case 5:
                    p->unk2C->unk0A = a->unk10;
                    if (a->unk10 == 0.0f) {
                        p->unk2C->unk0E = a->unk10;
                    }
                    break;
                case 2:
                    if (a->unk10 != 0.0f || (a->unk20 & 4)) {
                        p->unk28->unk00 = a->unk10;
                        if (p->unk28->unk00 == 0.0f) {
                            p->act.unk58 = D_801ED3C4;
                        }
                    }
                    break;
                case 3:
                    p->unk38->unk56 = (p->unk38->unk55 + (s32)a->unk10 - 1) % p->unk38->unk55;
                    p->unk38->unk50 = 1;
                    break;
                case 6:
                    p->unk2C->unk04[0] = p->unk2C->unk04[1] = p->unk2C->unk04[2] = 0;
                    p->unk2C->unk04[(s32)a->unk10] = 1;
                    break;
                case 4:
                    p->unk2C->unk0D = a->unk10;
                    break;
                case 7:
                    if (a->unk20 & 8) {
                        if (a->unk10 == 2.0f) {
                            p->unk48->unk0C = 1 - p->unk48->unk0C;
                        } else {
                            p->unk48->unk0C = a->unk10;
                        }
                        if (p->unk48->unk0C != 0 && p->unk48->unk10 < 0.0f) {
                            p->act.unk28 |= 0x400;
                        }
                    }
                    if (a->unk20 & 0x10) {
                        p->unk4C->unk0E = a->unk10;
                    }
                    if (a->unk20 & 0x20) {
                        p->unk50->unk14 = a->unk10;
                    }
                    if (a->unk20 & 0x40) {
                        if (a->unk10 != 0.0f) {
                            p->unk14 |= 0x4000;
                        } else {
                            p->unk14 &= ~0x4000;
                        }
                    }
                    break;
                case 9:
                    if (a->unk10 != 0.0f) {
                        p->act.unk26 = 100;
                        p->unk14 &= ~4;
                    } else {
                        if (p->unk164.handle != 0) {
                            func_80178704(&p->unk164);
                        }
                        if (p->unk24 != NULL) {
                            p->unk14 |= 2;
                        } else {
                            p->act.unk26 = 0;
                            p->unk14 |= 4;
                        }
                    }
                    break;
                case 10:
                    if (a->unk10 != 0.0f) {
                        p->act.unk28 |= 1;
                    } else {
                        p->act.unk28 &= ~1;
                    }
                    break;
                case 17:
                    if (D_8028F9C8.unk12C == 0) {
                        if (a->unk14.vec.x == 0.0f && a->unk14.vec.y == 0.0f && a->unk14.vec.z == 0.0f) {
                            func_80162EAC(D_8028F8E0.unk34.x, D_8028F8E0.unk34.y, D_8028F8E0.unk34.z, &p->act.unk34,
                                          &p->act.unk58, a->unk10, a->unk20);
                        } else {
                            func_80162EAC(a->unk14.vec.x, a->unk14.vec.y, a->unk14.vec.z, &p->act.unk34,
                                          &p->act.unk58, a->unk10, a->unk20);
                        }
                    }
                    break;
                }
            }
        } while (it != NULL);
        break;
    }
}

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
