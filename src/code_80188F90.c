#include "common.h"

typedef struct Vec3 {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
} Vec3;

/* One entry of either registry. The list links are the first two words, so
 * (Node *)&list is itself a usable sentinel node. */
typedef struct Node {
    /* 0x00 */ struct Node *next;
    /* 0x04 */ struct Node *prev;
    /* 0x08 */ u8 id;
    /* 0x09 */ u8 unk09;
    /* 0x0A */ s16 unk0A;
    /* 0x0C */ Vec3 unk0C;
    /* 0x18 */ f32 unk18;
    /* 0x1C */ f32 unk1C;
    /* 0x20 */ Vec3 cur;
    /* 0x2C */ Vec3 tgt;
    /* 0x38 */ f32 rate;
    /* 0x3C */ f32 uv[2];
    /* 0x44 */ f32 duv[2];
    /* 0x4C */ f32 unk4C[2];
    /* 0x54 */ f32 unk54;
} Node;

/* Circular doubly-linked registry. head doubles as the sentinel's "next" and
 * tail as its "prev", which is why func_80188F90 can hand (Node *)&list
 * straight to the link code.
 *
 * count has to be a member of this struct rather than a free-standing global:
 * gcc 2.7's alias rule (MEM_IN_STRUCT_P) lets a non-struct scalar load move
 * above stores made through a struct pointer, which reorders the
 * "n->id = count" load in func_80188FD8 and func_80189098. As a member it
 * conflicts with those stores and stays where the ROM has it. */
typedef struct List {
    /* 0x00 */ Node *head;
    /* 0x04 */ Node *tail;
    /* 0x08 */ u8 unk08[0x50];
    /* 0x58 */ s16 count;
    /* 0x5A */ s16 unk5A;
} List;

/* Both registries live 8 bytes into a larger header whose address is what the
 * rest of the game passes around (0x802991A0 and 0x802988C0). */
typedef struct Group {
    /* 0x00 */ u8 unk00[8];
    /* 0x08 */ List list;
} Group;

typedef struct Colour {
    /* 0x00 */ u8 r;
    /* 0x01 */ u8 g;
    /* 0x02 */ u8 b;
    /* 0x03 */ u8 a;
} Colour;

typedef struct Tint {
    /* 0x00 */ Colour cur;
    /* 0x04 */ Colour base;
    /* 0x08 */ Colour tgt;
} Tint;

/* One slot of the 50-entry request table at 0x802989D0. */
typedef struct Req {
    /* 0x00 */ Vec3 pos;
    /* 0x0C */ Vec3 dir;
    /* 0x18 */ u8 unk18;
    /* 0x19 */ u8 unk19;
    /* 0x1A */ u8 unk1A;
    /* 0x1B */ u8 unk1B;
    /* 0x1C */ s16 unk1C;
    /* 0x1E */ s16 unk1E;
    /* 0x20 */ f32 unk20;
    /* 0x24 */ f32 unk24;
} Req;

extern List D_802988C8;
extern List D_802991A8;

extern Req D_802989D0[50];
extern Vec3 D_8028F914;
extern s16 D_801EC7DA;

extern u8 D_8025D578[];

extern u8 D_802988B8;
extern u8 D_802988B9;
extern u8 D_802988BA;

extern s32 func_801D2150(void *buf, void *fmt, ...);
extern void func_80139D70(s32 arg0);

f32 sqrtf(f32 x);

void func_80141720(Node **n);
void func_80189908(Node *n);
void func_80189A58(Node *n);
void func_80149568(Vec3 *v);
f32 func_801496C8(f32 v);
void func_80149398(Vec3 *dst, Vec3 *a, f32 wa, Vec3 *b, f32 wb);
f32 func_80148EBC(Vec3 *a, Vec3 *b);

/* The head of this object's .rodata run: the unreferenced rcsid pair every
 * source file in this ROM emits. Nothing points at it, so splat cannot place
 * it by migration and drops it wherever its own ordering happens to fall; it
 * has to lead the file by hand or every later literal in the run is emitted
 * 0x24 bytes early. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_80188F90/D_801094F0.s")

void func_80188F90(void) {
    Node *sentinel = (Node *)&D_802991A8;

    D_802991A8.tail = sentinel;
    sentinel->next = sentinel;
    D_802991A8.count = 0;
}

void func_80188FB4(void) {
    Node *sentinel = (Node *)&D_802988C8;

    D_802988C8.tail = sentinel;
    sentinel->next = sentinel;
    D_802988C8.count = 0;
}

void func_80188FD8(Node *n) {
    Node *head = D_802991A8.head;

    if (D_802991A8.count < 7 && n->next == NULL) {
        n->next = head;
        n->prev = head->prev;
        head->prev->next = n;
        head->prev = n;
        n->id = D_802991A8.count;
        D_802991A8.count = D_802991A8.count + 1;
    }
}

/* Declared inline, and genuinely inlined into func_8018978C below: that call
 * site has this whole body open-coded, down to spilling the parameter to its
 * own stack slot for func_80141720. A non-static "__inline" still emits the
 * out-of-line copy the rest of the game calls. */
__inline void func_80189040(Node *n) {
    if (n->next != NULL) {
        n->prev->next = n->next;
        n->next->prev = n->prev;
        D_802991A8.count = D_802991A8.count - 1;
        n->next = NULL;
    }
    func_80141720(&n);
}

void func_80189098(Node *n) {
    Node *head = D_802988C8.head;

    if (n->next == NULL) {
        n->next = head;
        n->prev = head->prev;
        head->prev->next = n;
        head->prev = n;
        n->id = D_802988C8.count;
        D_802988C8.count = D_802988C8.count + 1;
    }
}

/* Initialise one entry: the two colour triples arrive as u8 components and are
 * converted to float, the three UV copies all start at the same value. */
void func_801890EC(Node *n, u8 r, u8 g, u8 b, u8 r2, u8 g2, u8 b2, f32 u, f32 v, f32 rate) {
    n->cur.x = r;
    n->cur.y = g;
    n->cur.z = b;
    n->tgt.x = r2;
    n->tgt.y = g2;
    n->tgt.z = b2;
    n->rate = rate;
    n->uv[0] = u;
    n->duv[0] = u;
    n->uv[1] = v;
    n->duv[1] = v;
    n->unk4C[0] = u;
    n->unk4C[1] = v;
    func_80189908(n);
    n->unk09 = 0;
}

void func_801891A4(Tint *t, u8 r, u8 g, u8 b, u8 r2, u8 g2, u8 b2) {
    t->cur.r = r;
    t->cur.g = g;
    t->cur.b = b;
    t->cur.a = 0;
    t->base.r = r;
    t->base.g = g;
    t->base.b = b;
    t->base.a = 0;
    t->tgt.a = 0;
    t->tgt.r = r2;
    t->tgt.g = g2;
    t->tgt.b = b2;
}

void func_801891E4(Tint *t, u8 r, u8 g, u8 b) {
    t->cur.r = r;
    t->cur.g = g;
    t->cur.b = b;
    t->cur.a = 0;
    t->base.r = r;
    t->base.g = g;
    t->base.b = b;
    t->base.a = 0;
    D_802988B8 = r;
    D_802988B9 = g;
    D_802988BA = b;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80188F90/func_80189224.s")

/* Per-frame update over the whole registry: age each entry out, drop the ones
 * whose colour has faded to nothing, and re-evaluate the rest. */
void func_8018978C(void) {
    Node *n;
    Node *next;

    D_802991A8.unk5A = 0;
    for (n = D_802991A8.head; n != (Node *)&D_802991A8; n = next) {
        next = n->next;
        if (n->unk0A > 0) {
            n->unk0A = n->unk0A - 1;
            if (n->unk0A == 0) {
                n->tgt.x = n->tgt.y = n->tgt.z = 0.0f;
            }
        } else if (n->unk0A == 0) {
            if (sqrtf(n->cur.x * n->cur.x + n->cur.y * n->cur.y + n->cur.z * n->cur.z) < 1.0f) {
                func_80189040(n);
                continue;
            }
        }
        if (n->unk09 == 2) {
            D_802991A8.unk5A = D_802991A8.unk5A + 1;
        }
        func_80189908(n);
        func_80189A58(n);
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80188F90/func_80189908.s")

/* Step cur toward tgt by rate along the unit vector between them, clamping
 * each component at zero. */
void func_80189A58(Node *n) {
    Vec3 d;

    d.x = n->tgt.x - n->cur.x;
    d.y = n->tgt.y - n->cur.y;
    d.z = n->tgt.z - n->cur.z;
    func_80149568(&d);
    d.x = d.x * n->rate;
    d.y = d.y * n->rate;
    d.z = d.z * n->rate;
    n->cur.x = n->cur.x + d.x;
    n->cur.y = n->cur.y + d.y;
    n->cur.z = n->cur.z + d.z;
    if (n->cur.x < 0.0f) {
        n->cur.x = 0.0f;
    }
    if (n->cur.y < 0.0f) {
        n->cur.y = 0.0f;
    }
    if (n->cur.z < 0.0f) {
        n->cur.z = 0.0f;
    }
}

void func_80189B50(Group *g, s32 id, f32 u, f32 v, f32 w) {
    Node *n;

    for (n = g->list.head; n != (Node *)&g->list; n = n->next) {
        if (n->id == id) {
            n->duv[0] = u;
            n->duv[1] = v;
            n->unk54 = w;
            func_80139D70(func_801D2150(D_8025D578, "new light direction %f %f\n", u, v));
            return;
        }
    }
}

void func_80189BE8(Group *g, s32 id, f32 du, f32 dv) {
    Node *n;

    for (n = g->list.head; n != (Node *)&g->list; n = n->next) {
        if (n->id == id) {
            n->duv[0] += du;
            n->uv[0] += du;
            n->duv[1] += dv;
            n->uv[1] += dv;
            n->duv[0] = func_801496C8(n->duv[0]);
            n->uv[0] = func_801496C8(n->uv[0]);
            n->duv[1] = func_801496C8(n->duv[1]);
            n->uv[1] = func_801496C8(n->uv[1]);
            return;
        }
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80188F90/func_80189C9C.s")

/* Queue a request in the first free slot of the table, if the midpoint of the
 * segment is close enough to the camera.
 *
 * Two spellings here are forced by the ROM's codegen and are not free choices:
 *
 *  - The comparison is written with the call first. Putting the int->float
 *    conversion first makes its result live across func_80148EBC, so it takes
 *    a callee-saved $f20, which pushes arg8/arg9 up to $f22/$f24, adds a
 *    second pair of swc1/lwc1 saves and grows the frame by 8.
 *
 *  - "tbl" holds the table base and the .pos copy goes through it, while the
 *    .dir copy goes through the array symbol. The ROM materialises the base
 *    into a register as a standalone instruction *before* the i*40 expansion,
 *    which an array reference can never do: expand_expr's both_summands puts
 *    the MULT first in the address rtx, and force_operand then always expands
 *    it before forcing the symbol. So the base was a variable in the original.
 *    It also has to be the .pos copy that uses it and the .dir copy that does
 *    not: with both spelled tbl[i], cse shares one row address and reaches
 *    .dir at 0xC off it, two instructions short of the ROM. Off the symbol,
 *    D_802989D0+12 is a distinct constant, and cse rewrites it against the
 *    base register as the ROM's "addiu $a0,$a0,0xC". */
void func_80189E78(Vec3 *pos, Vec3 *dir, u8 arg2, u8 arg3, u8 arg4, u8 arg5, u16 arg6,
                   u16 arg7, f32 arg8, f32 arg9) {
    Vec3 mid;
    Req *tbl;
    s32 i;

    func_80149398(&mid, pos, 0.5f, dir, 0.5f);
    if (func_80148EBC(&mid, &D_8028F914) > (f32)(D_801EC7DA * D_801EC7DA)) {
        return;
    }
    for (i = 0; i < 50; i++) {
        if (D_802989D0[i].unk1C == 0) {
            break;
        }
    }
    if (i == 50) {
        return;
    }
    tbl = D_802989D0;
    tbl[i].pos = *pos;
    D_802989D0[i].dir = *dir;
    D_802989D0[i].unk18 = arg2;
    D_802989D0[i].unk19 = arg3;
    D_802989D0[i].unk1A = arg4;
    D_802989D0[i].unk1B = arg5;
    D_802989D0[i].unk1E = arg7;
    D_802989D0[i].unk20 = arg8;
    D_802989D0[i].unk24 = arg9;
    D_802989D0[i].unk1C = arg6;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80188F90/func_8018A050.s")
