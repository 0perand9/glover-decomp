#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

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

/* One RSP vertex as func_8018A050 fills it (gbi Vtx_t: ob[3], flag, tc[2],
 * cn[4]); same layout as the Vtx in code_8014F400.c / code_80150110.c. */
typedef struct {
    /* 0x00 */ s16 x;
    /* 0x02 */ s16 y;
    /* 0x04 */ s16 z;
    /* 0x06 */ s16 flag;
    /* 0x08 */ s16 u;
    /* 0x0A */ s16 v;
    /* 0x0C */ u8 r;
    /* 0x0D */ u8 g;
    /* 0x0E */ u8 b;
    /* 0x0F */ u8 a;
} Vtx;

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

/* func_8018A050's vertex cursor (advanced by 2n+2 per ribbon), point-chain
 * scratch (n <= 13, 14 slots) and the angle the sideways offset is rotated by. */
extern Vtx *D_80269F3C;
extern Vec3 D_80298928[14];
extern f32 D_8028F95C;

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

extern s32 sprintf(void *buf, void *fmt, ...);
extern void func_80154300(Unk80154300 *arg0);
extern void func_8018A050(Vec3 *pos, Vec3 *dir, u8 arg2, u8 arg3, u8 arg4, s16 arg5, s16 arg6, f32 arg7, f32 arg8);

f32 sqrtf(f32 x);

void func_80189908(Node *n);
void func_80189A58(Node *n);
void func_80149568(Vec3 *v);
void func_80149398(Vec3 *dst, Vec3 *a, f32 wa, Vec3 *b, f32 wb);
f32 func_80148EBC(Vec3 *a, Vec3 *b);
/* u32 parameter: func_8018A050 passes (u32)step, whose float->unsigned
 * conversion (the 2147483648.0f fix-up, D_80109550) is part of the ROM. */
void func_801490AC(Vec3 *dst, Vec3 *src, f32 angle);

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
            func_80139D70(sprintf(D_8025D578, "new light direction %f %f\n", u, v));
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

/* func_80189E78 -- queue a ribbon request (pos -> dir) in the first free slot
 * of D_802989D0[50], unless the segment midpoint is too far from the camera.
 * 118/118, byte-exact. Only caller: src/code_801A8E30.c.
 *
 * ROM map (vram):
 *   80189E78..80189EF4  prologue (arg4/arg5 lbu, arg6/arg7 lhu -- hence u8
 *                       and a 16-bit type in the definition; arg7's lhu does
 *                       NOT make it unsigned: it is only ever stored to the
 *                       16-bit unk1E, and with `s16 arg7` cc1 emits the same
 *                       lhu. Its sign is decided by the caller
 *                       func_801B889C in src/code_801B7B40.c, which loads
 *                       the argument with lh, so s16. arg6 is stored to
 *                       unk1C the same way and nothing decides its sign;
 *                       u16 is kept), func_80149398(&mid, pos, 0.5f,
 *                       dir, 0.5f); the two 0.5f are one pool entry
 *                       (D_80109540) -- identical f32 literals in one function
 *                       share a constant-pool slot.
 *   80189EF8..80189F04  func_80148EBC(&mid, &D_8028F914)
 *   80189F08..80189F2C  (f32)(D_801EC7DA * D_801EC7DA), c.lt.s, early return
 *   80189F30..80189F58  free-slot scan, unk1C (+0x1C) == 0, stride 0x28
 *   80189F5C            i == 50 -> return
 *   80189F64..80189F68  lui/addiu D_802989D0 into $a0 -- the standalone base
 *                       load that only `tbl = D_802989D0` produces (see 2.)
 *   80189F6C..80189F8C  i*40 expansion, row = $v0 + $a0, .pos 3-word copy
 *   80189F90..80189FAC  addiu $a0,$a0,0xC (D_802989D0+12 rewritten against the
 *                       live base), .dir 3-word copy
 *   80189FB0..8018A00C  unk18..unk1B sb, unk1E sh, unk20/unk24 swc1, unk1C sh
 *                       (symbol+%lo form: each store is its own D_802989D0[i]
 *                       reference, not through tbl)
 *
 * Two spellings are forced by the ROM and are not free choices:
 *
 *  1. The guard is written call-first:
 *         if (func_80148EBC(...) > (f32)(D_801EC7DA * D_801EC7DA))
 *     With the int->float conversion spelled first its cvt.s.w result is live
 *     across the call, takes callee-saved $f20, pushes arg8/arg9 up to
 *     $f22/$f24, adds a second swc1/lwc1 save pair and grows the frame by 8.
 *     Measured: that alternate is not length-exact.
 *
 *  2. `tbl` holds the table base and the .pos copy goes through it. This is
 *     the POSITIVE reconstruction of a pointer local, proven by the
 *     scalar-pointer-holding-address law (one load / one base register for
 *     consecutive writes exactly when the write goes through a scalar pointer
 *     variable that holds the address), the same law that closed spDraw at
 *     813/813:
 *       - The ROM materialises the table base (lui/addiu D_802989D0) into a
 *         register as a STANDALONE instruction before the i*40 expansion. An
 *         array reference can never do that: expand_expr's both_summands puts
 *         the MULT first in the address rtx ("put a multiplication first"),
 *         and force_operand expands operand 0 before forcing operand 1, so a
 *         plain D_802989D0[i] always emits the symbol's lui/addiu immediately
 *         before the addu. A base register born early IS the trace of a
 *         pointer variable assigned the array.
 *       - Measured alternates (this pass, SEGSCORE, -O2 -G0):
 *         all ten stores on D_802989D0[i] (no tbl) .......... 104/118
 *         `tbl = D_802989D0;` assigned but unused ............ 104/118
 *           (flow deletes the dead local -- it must be USED)
 *         .pos AND .dir through tbl[i] ...................... 116 insns
 *           (cse shares one row address and reaches .dir at +0xC off
 *            it; the ROM's separate addiu $a0,$a0,0xC + addu is gone)
 *         every store through tbl[i] ........................ 100 insns
 *           (the eight scalar stores lose their symbol+%lo form)
 *         this spelling ..................................... 118/118
 *       Only the .dir copy on the symbol gives D_802989D0+12 as a distinct
 *       constant, which cse then rewrites against the live base register
 *       as the ROM's `addiu $a0,$a0,0xC` (80189F90). The eight scalar
 *       stores keep the lui/addu $at/%lo form (80189FB0..) that only a
 *       symbol reference produces.
 *     cc1 -da `.sched` confirms sched1 reproduces generation order here
 *     (rank_for_schedule tie -> INSN_LUID), so the residual was a
 *     generation-order fact that only the pointer local supplies.
 *
 * unk1C is written LAST (8018A00C): func_80189C9C treats a non-zero unk1C
 * as "slot live", so this sh is the publish store; moving it changes the
 * store order the ROM pins (all ten stores conflict through one symbol). */
void func_80189E78(Vec3 *pos, Vec3 *dir, u8 arg2, u8 arg3, u8 arg4, u8 arg5, u16 arg6, s16 arg7, f32 arg8, f32 arg9) {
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
    tbl = D_802989D0;           /* standalone base-register load (see 2.) */
    tbl[i].pos = *pos;          /* row copy through the pointer local       */
    D_802989D0[i].dir = *dir;   /* symbol form: D_802989D0+12 -> addiu 0xC  */
    D_802989D0[i].unk18 = arg2;
    D_802989D0[i].unk19 = arg3;
    D_802989D0[i].unk1A = arg4;
    D_802989D0[i].unk1B = arg5;
    D_802989D0[i].unk1E = arg7;
    D_802989D0[i].unk20 = arg8;
    D_802989D0[i].unk24 = arg9;
    D_802989D0[i].unk1C = arg6; /* publish last: non-zero = slot live       */
}

/* func_8018A050 -- draw one deferred request as a two-vertex-wide jagged
 * ribbon. 606/606, byte-exact. Only caller: func_80189C9C (once per live slot).
 *
 * Emits gDPSetPrimColor(r,g,b,0xFF), builds a chain of n+1 points from *pos to
 * *dir in D_80298928[14], jitters the interior points by a random amount
 * scaled by the segment length, converts each point plus a sideways offset
 * (rotated by the angle D_8028F95C) into a pair of Vtx in *D_80269F3C,
 * then emits gSPVertex(2n+2) and n pairs of G_TRI2 (0xB1) words.
 *
 * ROM map (vram; call-bounded segments as SEGSCORE splits them):
 *   8018A050..8018A1A8  prologue, PrimColor (0xFA000000), step = 1.0f / n
 *                       (D_80109544), chain ends, delta * step
 *   8018A1AC..8018A1FC  loop 1: dst/q element pointers (point chain)
 *   8018A200..8018A238  sqrtf (inline sqrt.s, NaN path calls func_801C4030)
 *   8018A23C..8018A270  step = |delta| * 1.4 * scale (double D_80109548)
 *   8018A274..8018A598  loop 2: jitter, flags & 4 / & 8 / else, nine
 *                       func_80147000 calls (2147483648.0f = the (u32) cast's
 *                       fix-up constant), i == 1 || i == n-1 halving by 0.5
 *   8018A59C..8018A85C  loop 3: the Vtx pairs; first vertex 8018A5E8..8018A690,
 *                       width table 8018A694..8018A754, func_801490AC at
 *                       8018A778, second vertex 8018A780..8018A850
 *   8018A860..8018A8B4  gSPVertex (0x04000000 | ...), D_80269F3C += i * 2
 *   8018A8B8..end       loop 4: two G_TRI2 words per segment
 *
 * The closing fact (this pass): the six coordinate stores are written
 * `= (s32)<float>`. Without the cast the function is 593/606 at exact length,
 * and the 13 words are one phenomenon at two sites (8018A5E8, 8018A7C0): the
 * Vtx element address `addu $a0,$s0,$v0` lands after the trunc.w.s/mfc1
 * instead of before it, which also renames the converted value $v0 -> $v1.
 * Read off cc1 -dS (x.i.sched), basic block of the first vertex:
 *   - Assigning a float straight to an s16 field expands fix_truncsfsi2 with
 *     destination (subreg:SI (reg:HI n) 0). sched.c's birthing_insn_p only
 *     recognises (set (reg ...)) -- a SUBREG destination is never a birth, so
 *     that insn keeps its plain priority.
 *   - The address insn (set (reg:SI A) (plus s0 base)) IS a birth (single
 *     set, live below), so adjust_priority raises it to max_priority =
 *     LAUNCH_PRIORITY when it becomes ready; scheduling bottom-up, it is taken
 *     first and planted directly above the sh -- our wrong order.
 *   - With `(s32)` the conversion is (set (reg:SI t) (fix:SI ...)) and the sh
 *     stores (subreg:HI t). Now the fix is a birth too, both ready insns tie
 *     at LAUNCH_PRIORITY, and rank_for_schedule's tie-breaks take the
 *     conversion first: the ROM's lw / lwc1 / addu / trunc / mfc1 / sh.
 * The cast is applied uniformly to all six coordinates (x/y/z of both
 * vertices) -- one consistent spelling, not a per-site patch. Measured: the
 * cast on x alone (both vertices) is also 606/606, because y/z already come
 * out in ROM order (their address is the cse-shared $a0, no new birth);
 * neither form changes any other word. The uniform form is the one landed
 * since it is the natural source (an (s32) of a float into a short field,
 * e.g. through an int-typed macro) and has no unexplained asymmetry.
 *
 * Everything else, each by measurement (carried from the 593/606 near-miss):
 *  - all three point-chain loops use element pointers, not array subscripts;
 *    the first loop needs its own pair (`dst`, `q`) because a pointer live
 *    after the loop is not loop.c-`replaceable` and costs an inserted
 *    move-insn (+2 words, and 449 -> 582 LCS across the three loops).
 *  - `step` and the jitter amplitude are ONE f32 local. Two separate locals
 *    put the reciprocal in caller-saved $f8; the ROM has both in $f20, which
 *    only happens if they are the same pseudo. Worth 38 words.
 *  - the index is cast: `(f32)i * (5.0 / n)`, giving cvt.s.w + cvt.d.s where
 *    a plain `i` gives one cvt.d.w. Three sites; the whole old length error.
 *  - the G_TRI2 word ORs the 0xB1000000 in LAST. Writing it first, as gbi.h's
 *    gSP2Triangles does, leaves the constant in the innermost `or`; fold's
 *    associate wants var-then-con and the ROM agrees. 10 words.
 *  - `1.4`, `0.5`, `3.0`, `5.0`, `10.0` are doubles (cvt.d.s / mul.d /
 *    cvt.s.d) and `1.0f`, `2.0f`, `8.0f` floats; the two undeduplicated
 *    `10.0` pool entries (D_80109570, D_80109578) are two source literals.
 *    Pool order D_80109544..D_80109580 = first-use order in this body.
 *  - the colour stores are four separate D_80269F3C[...] array references:
 *    the ROM reloads D_80269F3C before each sb (8018A654..8018A690) -- a QImode
 *    store may alias the pointer variable itself, so cse forgets it. A Vtx *
 *    local for the vertex (assigned per vertex) instead grows the function to
 *    611 and spills (measured 531/606 LCS), so the coordinate stores are
 *    array references too.
 *  - colour bytes are the constant 0xFF held in $s3 for the whole loop. */
void func_8018A050(Vec3 *pos, Vec3 *dir, u8 r, u8 g, u8 b, s16 n, s16 flags, f32 scale, f32 width) {
    Vec3 sp10;
    s32 i;
    f32 step;
    Vec3 *p;
    Vec3 *q;
    Vec3 *dst;

    { Gfx *gp = D_80202240++; gp->w0 = 0xFA000000; gp->w1 = (r << 24) | (g << 16) | (b << 8) | 0xFF; }
    step = 1.0f / n;
    D_80298928[0] = *pos;
    D_80298928[n] = *dir;
    sp10.x = dir->x - pos->x;
    sp10.y = dir->y - pos->y;
    sp10.z = dir->z - pos->z;
    sp10.x = sp10.x * step;
    sp10.y = sp10.y * step;
    sp10.z = sp10.z * step;
    for (i = 1; i < n + 1; i++) {
        dst = &D_80298928[i];
        q = &D_80298928[i - 1];
        dst->x = q->x + sp10.x;
        dst->y = q->y + sp10.y;
        dst->z = q->z + sp10.z;
    }
    step = sqrtf(sp10.x * sp10.x + sp10.y * sp10.y + sp10.z * sp10.z) * 1.4 * scale;
    for (i = 1; i < n; i++) {
        if (flags & 4) {
            sp10.x = func_80147000((u32)step) - step / 2.0f;
            sp10.y = func_80147000((u32)step) - step / 2.0f;
            sp10.z = func_80147000((u32)step) - step / 2.0f;
        } else if (flags & 8) {
            sp10.x = -func_80147000((u32)step);
            sp10.y = -func_80147000((u32)step);
            sp10.z = -func_80147000((u32)step);
        } else {
            sp10.x = func_80147000((u32)step);
            sp10.y = func_80147000((u32)step);
            sp10.z = func_80147000((u32)step);
        }
        if (i == 1 || i == n - 1) {
            sp10.x = sp10.x * 0.5;
            sp10.y = sp10.y * 0.5;
            sp10.z = sp10.z * 0.5;
        }
        p = &D_80298928[i];
        p->x = p->x + sp10.x;
        p->y = p->y + sp10.y;
        p->z = p->z + sp10.z;
    }
    for (i = 0; i < n + 1; i++) {
        D_80269F3C[i * 2].x = (s32)D_80298928[i].x;
        D_80269F3C[i * 2].y = (s32)D_80298928[i].y;
        D_80269F3C[i * 2].z = (s32)D_80298928[i].z;
        D_80269F3C[i * 2].flag = 0;
        D_80269F3C[i * 2].u = 0;
        D_80269F3C[i * 2].v = (i & 1) ? 0x200 : 0;
        D_80269F3C[i * 2].r = 0xFF;
        D_80269F3C[i * 2].g = 0xFF;
        D_80269F3C[i * 2].b = 0xFF;
        D_80269F3C[i * 2].a = 0xFF;
        if (flags & 1) {
            sp10.x = (f32)i * (5.0 / n) + 3.0;
        } else if (flags & 2) {
            if (i < n / 2) {
                sp10.x = (f32)i * (10.0 / n) + 3.0;
            } else {
                sp10.x = (f32)(n - i) * (10.0 / n) + 3.0;
            }
        } else {
            sp10.x = 8.0f;
        }
        sp10.x = sp10.x * width;
        sp10.y = 0.0f;
        sp10.z = 0.0f;
        func_801490AC(&sp10, &sp10, D_8028F95C);
        p = &D_80298928[i];
        sp10.x = sp10.x + p->x;
        sp10.y = sp10.y + p->y;
        sp10.z = sp10.z + p->z;
        D_80269F3C[i * 2 + 1].x = (s32)sp10.x;
        D_80269F3C[i * 2 + 1].y = (s32)sp10.y;
        D_80269F3C[i * 2 + 1].z = (s32)sp10.z;
        D_80269F3C[i * 2 + 1].flag = 0;
        D_80269F3C[i * 2 + 1].u = 0x200;
        D_80269F3C[i * 2 + 1].v = (i & 1) ? 0x200 : 0;
        D_80269F3C[i * 2 + 1].r = 0xFF;
        D_80269F3C[i * 2 + 1].g = 0xFF;
        D_80269F3C[i * 2 + 1].b = 0xFF;
        D_80269F3C[i * 2 + 1].a = 0xFF;
    }
    { Gfx *gp = D_80202240++;
      gp->w0 = 0x04000000 | ((((i * 2) << 10) | (16 * (i * 2) - 1)) & 0xFFFF);
      gp->w1 = (u32)D_80269F3C; }
    D_80269F3C += i * 2;
    for (i = 0; i < n; i++) {
        { Gfx *gp = D_80202240++;
          gp->w0 = ((((i * 2) * 2) & 0xFF) << 16)
                 | ((((i * 2 + 2) * 2) & 0xFF) << 8)
                 | (((i * 2 + 1) * 2) & 0xFF)
                 | 0xB1000000;
          gp->w1 = ((((i * 2 + 2) * 2) & 0xFF) << 16)
                 | ((((i * 2 + 3) * 2) & 0xFF) << 8)
                 | (((i * 2 + 1) * 2) & 0xFF); }
        { Gfx *gp = D_80202240++;
          gp->w0 = ((((i * 2) * 2) & 0xFF) << 16)
                 | ((((i * 2 + 1) * 2) & 0xFF) << 8)
                 | (((i * 2 + 2) * 2) & 0xFF)
                 | 0xB1000000;
          gp->w1 = ((((i * 2 + 2) * 2) & 0xFF) << 16)
                 | ((((i * 2 + 1) * 2) & 0xFF) << 8)
                 | (((i * 2 + 3) * 2) & 0xFF); }
    }
}

/* This object's trailing .rodata alignment pad, ROM 0xA584..0xA58F (vram
 * 0x80109584..0x8010958F, three zero words). WHY IT IS NEEDED: func_8018A050's
 * pool is the last literal run in the object and ends at 0x80109584 (8.0f at
 * D_80109580); the next object's .rodata starts at the 16-aligned 0x80109590.
 * The original linker produced the gap from that object's 16-byte section
 * alignment; splat's script has SUBALIGN(1), which discards it, so while
 * func_8018A050 was GLOBAL_ASM the three zero words came from its migrated .s
 * (the `.float 0` x3 after D_80109580). Now that it is C nothing emits them --
 * measured: without this line the whole ROM above shifts down 12 bytes
 * (every jump-table/pointer into main reads 0xC low).
 * An `.align 4` in .rdata is CONTENT, not an attribute, so gas lays the fill
 * into the section and it survives SUBALIGN(1) -- the same in-file mechanism
 * as code_80180A80.c's pad after func_80181DC8 (equivalent to fixup_asm's
 * --pad-rodata16), so the landing needs no Makefile change. WHY HERE: it must
 * follow the last pooling function (func_8018A050 is the object's last
 * function); the object's rodata starts at 0x801094F0, 16-aligned, so aligning
 * the running offset to 16 is exactly aligning the address to 0x80109590. */
asm(".rdata\n\t.align\t4\n\t.text");
