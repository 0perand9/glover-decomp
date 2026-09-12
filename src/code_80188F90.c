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

/* The SDK light records the RSP consumes. D_80297C38 is 0xC80 bytes, exactly
 * 100 slots of two lights (one per viewport, indexed by D_801EC7F4); the next
 * symbol, D_802988B8, starts right after it. */
typedef struct {
    /* 0x00 */ u8 col[3];
    /* 0x03 */ s8 pad1;
    /* 0x04 */ u8 colc[3];
    /* 0x07 */ s8 pad2;
    /* 0x08 */ s8 dir[3];
    /* 0x0B */ s8 pad3;
} Light_t;

typedef union {
    Light_t l;
    s32 force_structure_alignment[4];
} Light;

typedef struct {
    /* 0x00 */ u8 col[3];
    /* 0x03 */ s8 pad1;
    /* 0x04 */ u8 colc[3];
    /* 0x07 */ s8 pad2;
} Ambient_t;

typedef union {
    Ambient_t l;
    s32 force_structure_alignment[2];
} Ambient;

/* The renderer object func_80189224 is called with; only the flag word at
 * +0x28 is used here. */
typedef struct Obj_80189224 {
    /* 0x00 */ u8 pad00[0x28];
    /* 0x28 */ s32 unk28;
} Obj_80189224;

typedef struct Gfx {
    /* 0x00 */ u32 w0;
    /* 0x04 */ u32 w1;
} Gfx;

/* Same layout the byte-exact code_801425D0.c and code_8014A5C0.c recovered.
 * The `enable` flag at +3 is what splat calls D_801ED403; spelling it as the
 * member is what the ROM's schedule requires -- a struct reference conflicts
 * with the display-list stores made through a Gfx *, so the load cannot float
 * above them the way a bare scalar's would. */
typedef struct Fog {
    /* 0x00 */ u8  r;
    /* 0x01 */ u8  g;
    /* 0x02 */ u8  b;
    /* 0x03 */ u8  enable;
    /* 0x04 */ s16 min;
    /* 0x06 */ s16 max;
} Fog;

typedef struct Unk80154300 Unk80154300;

extern List D_802988C8;
extern List D_802991A8;

extern Req D_802989D0[50];
extern Vec3 D_8028F914;
extern s16 D_801EC7DA;

extern u8 D_8025D578[];

extern Gfx *D_80202240;
/* The eight bytes Group reserves ahead of its list are this registry's ambient
 * light: func_80189224 hands &D_802991A0 straight to the RSP as the frame's
 * last gSPLight. */
extern Ambient D_802991A0;
extern Light D_80297C38[100][2];
extern s32 D_801EFD50;
extern u8 D_801EC7F4;
extern s32 D_80297C30;
extern Fog D_801ED400;
extern Unk80154300 *D_802988BC;

extern u8 D_802988B8;
extern u8 D_802988B9;
extern u8 D_802988BA;

extern s32 func_801D2150(void *buf, void *fmt, ...);
extern void func_80154300(Unk80154300 *arg0);
extern void func_8018A050(Vec3 *pos, Vec3 *dir, u8 arg2, u8 arg3, u8 arg4, s16 arg5, s16 arg6, f32 arg7, f32 arg8);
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

/* Emits this frame's lights. Each live registry entry becomes one 12-byte
 * Light in the D_80297C38 buffer plus a gSPLight referring to it, and the
 * ambient at &D_802991A0 closes the list. D_801EFD50 is the global light
 * counter, capped at 100 slots. The arg0->unk28 & 0x10000 arm skips entries
 * flagged unk09 == 2 and so emits count - unk5A lights, which is the count
 * func_8018978C maintains in unk5A.
 *
 * Three spellings the ROM's codegen pins down:
 *
 * - D_801EFD50 and D_801EC7F4 are read into locals *before* the six float
 *   conversions. The ROM's two loads sit in the loop body's first basic block
 *   while the shift-and-add forming the light address sits in the join block
 *   after the last conversion, and a single &D_80297C38[D_801EFD50][...]
 *   cannot straddle a basic-block boundary (fixuns_truncsfsi2 is a
 *   define_expand with real labels, so each conversion ends a block).
 *
 * - the light address adds the array base *last*, (idx*32 + sub*16) + base.
 *   &D_80297C38[idx][sub] folds the other way, to idx*32 + (sub*16 + base),
 *   and costs 42 words. The gSPLight argument below is written with the array
 *   form precisely because the ROM emits that second association there.
 *
 * - every local is function-scope, which is what stops sched1 from promoting
 *   the "l =" insn. With a block-scope Light *l the pseudo has a single set,
 *   adjust_priority plants it immediately before its first use, and the
 *   0x03000010 constant is pushed to the head of the block ahead of the
 *   address -- which then takes $a3 away from idx and rotates four more
 *   registers. */
void func_80189224(Obj_80189224 *arg0) {
    Node *n;
    s32 num;
    Light *l;
    s32 idx;
    s32 sub;
    u8 r;
    u8 g;
    u8 b;
    u8 dx;
    u8 dy;
    u8 dz;

    num = 1;
    if (D_801EFD50 >= 100) {
        return;
    }
    if (arg0->unk28 & 0x10000) {
        { Gfx *g = D_80202240; g->w0 = 0xBC000002; g->w1 = (D_802991A8.count - D_802991A8.unk5A + 1) * 32 - 0x80000000; D_80202240 = g + 1; }
        for (n = D_802991A8.head; n != (Node *)&D_802991A8; n = n->next) {
            if (n->unk09 != 2) {
                idx = D_801EFD50;
                sub = D_801EC7F4;
                r = n->cur.x;
                g = n->cur.y;
                b = n->cur.z;
                dx = n->unk0C.x;
                dy = n->unk0C.y;
                dz = n->unk0C.z;
                l = (Light *)((u8 *)D_80297C38 + (idx * 32 + sub * 16));

                l->l.col[0] = r;
                l->l.col[1] = g;
                l->l.col[2] = b;
                l->l.pad1 = 0;
                l->l.colc[0] = r;
                l->l.colc[1] = g;
                l->l.colc[2] = b;
                l->l.pad2 = 0;
                l->l.pad3 = 0;
                l->l.dir[0] = dx;
                l->l.dir[1] = dy;
                l->l.dir[2] = dz;
                { Gfx *g2 = D_80202240++; g2->w0 = 0x03000010 | (((0x86 + (num - 1) * 2) & 0xFF) << 16); g2->w1 = (u32)&D_80297C38[D_801EFD50][D_801EC7F4]; }
                num++;
                D_801EFD50 = D_801EFD50 + 1;
                if (D_801EFD50 >= 100) {
                    return;
                }
            }
        }
    } else {
        { Gfx *g = D_80202240; g->w0 = 0xBC000002; g->w1 = (D_802991A8.count + 1) * 32 - 0x80000000; D_80202240 = g + 1; }
        for (n = D_802991A8.head; n != (Node *)&D_802991A8; n = n->next) {
            idx = D_801EFD50;
            sub = D_801EC7F4;
            r = n->cur.x;
            g = n->cur.y;
            b = n->cur.z;
            dx = n->unk0C.x;
            dy = n->unk0C.y;
            dz = n->unk0C.z;
            l = (Light *)((u8 *)D_80297C38 + (idx * 32 + sub * 16));

            l->l.col[0] = r;
            l->l.col[1] = g;
            l->l.col[2] = b;
            l->l.pad1 = 0;
            l->l.colc[0] = r;
            l->l.colc[1] = g;
            l->l.colc[2] = b;
            l->l.pad2 = 0;
            l->l.pad3 = 0;
            l->l.dir[0] = dx;
            l->l.dir[1] = dy;
            l->l.dir[2] = dz;
            { Gfx *g2 = D_80202240++; g2->w0 = 0x03000010 | (((0x86 + (num - 1) * 2) & 0xFF) << 16); g2->w1 = (u32)&D_80297C38[D_801EFD50][D_801EC7F4]; }
            num++;
            D_801EFD50 = D_801EFD50 + 1;
            if (D_801EFD50 >= 100) {
                return;
            }
        }
    }
    { Gfx *g = D_80202240; g->w0 = 0x03000010 | (((0x84 + num * 2) & 0xFF) << 16); g->w1 = (u32)&D_802991A0; D_80202240 = g + 1; }
    D_80297C30 = arg0->unk28;
}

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

/* Emit the deferred effect requests. The whole display-list preamble is issued
 * once, on the first live slot found, which is what the `started` flag is for;
 * each live slot then ages by one frame. */
void func_80189C9C(void) {
    s32 i;
    s32 started;

    started = 0;
    for (i = 0; i < 50; i++) {
        if (D_802989D0[i].unk1C != 0) {
            if (started == 0) {
                { Gfx *g = D_80202240; g->w0 = 0xB6000000; g->w1 = 0x00020000; D_80202240 = g + 1; }
                if (D_801ED400.enable != 0) {
                    { Gfx *g = D_80202240++; g->w0 = 0xB900031D; g->w1 = 0xC8104B50; }
                    { Gfx *g = D_80202240++; g->w0 = 0xFC1197FF; g->w1 = 0xFFFFFE38; }
                } else {
                    { Gfx *g = D_80202240++; g->w0 = 0xB900031D; g->w1 = 0x00504B50; }
                    { Gfx *g = D_80202240++; g->w0 = 0xFC119623; g->w1 = 0xFF2FFFFF; }
                }
                func_80154300(D_802988BC);
                started = 1;
            }
            func_8018A050(&D_802989D0[i].pos, &D_802989D0[i].dir,
                          D_802989D0[i].unk18, D_802989D0[i].unk19,
                          D_802989D0[i].unk1A, D_802989D0[i].unk1B,
                          D_802989D0[i].unk1E, D_802989D0[i].unk20,
                          D_802989D0[i].unk24);
            D_802989D0[i].unk1C--;
        }
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_80188F90/func_80189E78.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_80188F90/func_8018A050.s")
