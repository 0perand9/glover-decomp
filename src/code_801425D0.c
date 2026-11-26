#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* Model/actor asset-loading and render-pass cluster, vram 0x801425D0-
 * 0x80145674, built -O2 -G0 and assembled at -O1.
 *
 * This object owns the .rodata block 0x80105F74-0x801060E3, declared in
 * glover.yaml. The ROM shows an assembler-built pool at its tail: 20.0f,
 * 8.0f, 300.0f, 2^31, 20.0f, a double, 25.0f, then 1.0f, 1.0f and the
 * double 0.1 -- the first-use order of func_80144F0C followed by
 * func_80145298, with two undeduplicated repeats and 0.1 landing at the
 * 4-byte-aligned 0x801060DC. Both are MATCHING_GUIDE's tells for a pool the
 * period assembler built rather than one cc1 emitted; fixup_asm.py's
 * li.s/li.d pooling rule reproduces it once those functions are C with
 * plain literals. The boundary converges: the cluster references an
 * unbroken run of labels from D_80105F74 to D_801060E0, and nothing outside
 * the cluster references anything inside that range.
 *
 * The block matters to the remaining GLOBAL_ASM functions. The 2^31 at
 * 0x801060C0 is emitted by cc1 itself to lower a float->unsigned
 * conversion, so no extern spelling can reproduce it (func_80144F0C stalls
 * at 209/211 without it). And a li.s is a const_double rather than a MEM,
 * so it escapes the unconditional call anti-dependence gcc 2.7's scheduler
 * places on every memory read -- an `extern const f32` load can never be
 * hoisted above a preceding call however it is spelled, which costs
 * func_80142A10 a 4-word shift at 329/415.
 *
 * Literals belonging to functions that were matched before ownership landed
 * stay externs (their bytes ride as standalone pragmas below, pinned by
 * force_not_migration in symbol_addrs.txt); functions decompiled after it
 * write theirs as plain literals. The block starts at 4 mod 8, so no unit
 * may emit an .align 3 into it -- symbol_addrs.txt types the two 8-byte
 * constants as f32 pairs to keep spimdisasm from doing so. */

typedef struct Vec4f {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
    /* 0x0C */ f32 w;
} Vec4f;

typedef struct Gfx {
    /* 0x00 */ u32 w0;
    /* 0x04 */ u32 w1;
} Gfx;

typedef struct Vec3f {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
} Vec3f;

/* One triangle of the deform mesh. The outer-loop giv advances by 6 bytes,
 * so the row is an object of its own rather than a flat s16 array; spelling
 * it as a struct is also what orders the two halves of the element address
 * the way the ROM has them. */
typedef struct Tri {
    /* 0x00 */ s16 v[3];
} Tri;

/* One vertex's wave pair. The table is addressed as an array of these, not as
 * a flat u16 array: func_80144AF8's fix-up loops walk it with a single giv
 * whose two accesses differ only by the +2 displacement, which is what the
 * struct spelling gives and the flat spelling does not. */
typedef struct Wave {
    /* 0x00 */ u16 a;
    /* 0x02 */ u16 b;
} Wave;

typedef struct Mesh {
    /* 0x00 */ s16    count;
    /* 0x02 */ u8     pad02[0x2];
    /* 0x04 */ Vec3f *verts;
    /* 0x08 */ Tri   *tris;
    /* 0x0C */ u8     pad0C[0x4];
    /* 0x10 */ Wave  *wave;
    /* 0x14 */ Wave  *base;
} Mesh;

/* The flags word at Mdl+0x30 is tested both as a full word (& 0x82) and as
 * its high half (& 8, & 0x80): the ROM uses lw for one and lhu for the
 * other, which is what the union spells. */
/* One keyframe of an animation track: a position (x,y,z) or a quaternion,
 * plus the tick it lands on. Both tracks share the 0x14-byte stride. */
typedef struct Key {
    /* 0x00 */ f32 v[4];
    /* 0x10 */ s32 t;
} Key;

typedef struct Anim {
    /* 0x00 */ u8   pad00[0x10];
    /* 0x10 */ s16  nPos;
    /* 0x12 */ s16  nRot;
    /* 0x14 */ u8   pad14[0xC];
    /* 0x20 */ Key *pos;
    /* 0x24 */ Key *rot;
} Anim;

typedef struct Mdl {
    /* 0x00 */ u8    pad00[0x14];
    /* 0x14 */ Mesh *unk14;
    /* 0x18 */ u8    pad18[0x18];
    /* 0x30 */ union { u32 w; struct { u16 h30; u16 h32; } h; } flags;
} Mdl;

typedef struct MtxF { f32 m[4][4]; } MtxF;

typedef struct Skel {
    /* 0x00 */ u8   pad00[0xC];
    /* 0x0C */ Mdl *unk0C;
    /* 0x10 */ u8   pad10[0x8];
    /* 0x18 */ s32  unk18;
} Skel;

/* The five sub-objects func_80142700 allocates, one per flag bit. The ROM
 * names them itself in the strings it passes to the allocator: "ActBeh%d",
 * "ActCol%d", "Act_Anim", "Act_Shad", "Act_Stats". */
typedef struct Beh {
    /* 0x00 */ u8  pad00[0x2C];
    /* 0x2C */ f32 unk2C;
} Beh;

typedef struct Shad {
    /* 0x00 */ u8   pad00[0xC];
    /* 0x0C */ u8   unk0C;
    /* 0x0D */ u8   unk0D;
    /* 0x0E */ u8   unk0E;
    /* 0x0F */ u8   pad0F[0x1];
    /* 0x10 */ MtxF unk10;
} Shad;

typedef struct Col {
    /* 0x000 */ s32 unk00[4];
    /* 0x010 */ u8  pad10[0x34];
    /* 0x044 */ s32 unk44[4];
    /* 0x054 */ u8  pad54[0x26];
    /* 0x07A */ s16 unk7A;
    /* 0x07C */ u8  pad7C[0x10F];
    /* 0x18B */ u8  unk18B;
} Col;

/* unk18 is written as an integer zero by func_80142700 and read as a float
 * by func_801437E4, so it has to be spelled as both: an f32 field would make
 * the store go through a float register, an s32 field would make the compare
 * an integer one. */
typedef struct Stats {
    /* 0x00 */ u8    pad00[0x2];
    /* 0x02 */ s8    unk02;
    /* 0x03 */ u8    pad03[0xD];
    /* 0x10 */ f32   unk10;
    /* 0x14 */ f32   unk14;
    /* 0x18 */ union { s32 i; f32 f; } unk18;
    /* 0x1C */ u8    pad1C[0x4];
    /* 0x20 */ Vec4f unk20;
} Stats;

typedef struct Morph {
    /* 0x00 */ u8  pad00[0x48];
    /* 0x48 */ s32 unk48;
    /* 0x4C */ f32 unk4C;
} Morph;

/* The draw/load view of an actor. func_801431AC walks the same objects
 * through the `Obj` view below; the two deliberately disagree at 0x18, which
 * the render pass stores as an s32 and the culling test reads as an f32.
 *
 * unk00 and unk28 are the words func_80142A10 clears and ORs 4 into (sw $zero
 * at +0 and an lw/ori/sw at +0x28, so both are full s32 words). Splitting
 * them out of the old u8 padding moves no offset and leaves the alignment at
 * 4 (the f32 members already force it), so no other function's code changes.
 * padE0 brings sizeof to 0xE4: func_80142A10 indexes D_80297940[] and
 * D_8029F5D8[] with that stride (`addiu $s0,$s0,0xE4` at 0x80142F38), and
 * nothing else in the TU takes sizeof(Actor) or indexes an Actor array. */
typedef struct Actor {
    /* 0x00 */ s32   unk00;
    /* 0x04 */ u8    pad04[0x14];
    /* 0x18 */ f32   unk18;
    /* 0x1C */ s32   unk1C;
    /* 0x20 */ u8    pad20[0x2];
    /* 0x22 */ u8    unk22;
    /* 0x23 */ u8    pad23[0x3];
    /* 0x26 */ s16   unk26;
    /* 0x28 */ s32   unk28;
    /* 0x2C */ u8    pad2C[0x4];
    /* 0x30 */ f32   unk30;
    /* 0x34 */ f32   unk34;
    /* 0x38 */ f32   unk38;
    /* 0x3C */ f32   unk3C;
    /* 0x40 */ u8    pad40[0x5C];
    /* 0x9C */ Vec4f unk9C;
    /* 0xAC */ u8    padAC[0x10];
    /* 0xBC */ f32   unkBC;
    /* 0xC0 */ f32   unkC0;
    /* 0xC4 */ f32   unkC4;
    /* 0xC8 */ Skel *unkC8;
    /* 0xCC */ Shad *unkCC;
    /* 0xD0 */ Beh  *unkD0;
    /* 0xD4 */ Stats *unkD4;
    /* 0xD8 */ Col  *unkD8;
    /* 0xDC */ Morph *unkDC;
    /* 0xE0 */ u8    padE0[0x4];
} Actor;

/* One entry of the 30-slot model table func_80142A10 fills: a name buffer
 * passed straight to the loader, the Skel * it loads into, and an s16 that
 * marks the slot as already loaded. Stride 0xC0. */
typedef struct Slot {
    /* 0x00 */ u8    unk00[0x10];
    /* 0x10 */ Skel *unk10;
    /* 0x14 */ s16   unk14;
    /* 0x16 */ u8    pad16[0xAA];
} Slot;

/* The render-list view of the same objects: intrusive prev/next links and
 * the 120-slot array's live flag. */
typedef struct Obj {
    /* 0x00 */ u8 pad00[0x10];
    /* 0x10 */ struct Obj *unk10;
    /* 0x14 */ struct Obj *unk14;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ u8 pad1C[0xB];
    /* 0x27 */ u8 unk27;
    /* 0x28 */ u8 pad28[0xA0];
    /* 0xC8 */ Skel *unkC8;
    /* 0xCC */ u8 padCC[0x18];
    /* 0xE4 */ union { u32 w; u8 b; } unkE4;
    /* 0xE8 */ u8 padE8[0x38];
} Obj;

typedef struct Obj2 {
    /* 0x00 */ struct Obj2 *unk00;
    /* 0x04 */ u8  pad04[0x14];
    /* 0x18 */ f32 unk18;
    /* 0x1C */ u8  pad1C[0x18];
    /* 0x34 */ u8  unk34[4];
} Obj2;

typedef struct Wrap {
    /* 0x00 */ struct Wrap *unk00;
    /* 0x04 */ s32 unk04;
    /* 0x08 */ Obj unk08;
} Wrap;

typedef struct List2 { Obj2 *next; } List2;
typedef struct ListW { struct Wrap *next; } ListW;

typedef struct Elem {
    /* 0x000 */ s16 unk00;
    /* 0x002 */ u8  pad02[0x2FE];
} Elem;

/* The relocatable object the loader walks in func_801425D0: an s32 byte size
 * followed by the node itself, so the next object starts `size` bytes on. */
typedef struct Node {
    /* 0x00 */ u8   pad00[0x0C];
    /* 0x0C */ u8   unk0C;
    /* 0x0D */ u8   pad0D[0x7];
    /* 0x14 */ u32  unk14;
    /* 0x18 */ u32  pad18;
    /* 0x1C */ u32  unk1C;
    /* 0x20 */ u32  unk20;
    /* 0x24 */ u32  unk24;
    /* 0x28 */ u8   pad28[0xA];
    /* 0x32 */ s16  unk32;
    /* 0x34 */ struct Node *unk34;
    /* 0x38 */ struct Node *unk38;
} Node;

typedef struct NodeSub {
    /* 0x00 */ u32 unk00;
    /* 0x04 */ u32 unk04;
    /* 0x08 */ u32 unk08;
} NodeSub;

typedef struct Chunk {
    /* 0x00 */ s32  size;
    /* 0x04 */ Node node;
} Chunk;

/* Three globals that have to be one struct, not three scalars. As separate
 * scalars gcc 2.7 proves the loads cannot alias the neighbouring struct
 * stores and hoists them; as struct members MEM_IN_STRUCT_P pins them where
 * the ROM has them. The same rule applies to the fog block below. */
typedef struct Vec3fG {
    /* 0x00 */ f32 unk00;
    /* 0x04 */ f32 unk04;
    /* 0x08 */ f32 unk08;
} Vec3fG;

typedef struct Fog {
    /* 0x00 */ u8  r;
    /* 0x01 */ u8  g;
    /* 0x02 */ u8  b;
    /* 0x03 */ u8  enable;
    /* 0x04 */ s16 min;
    /* 0x06 */ s16 max;
} Fog;

extern Chunk  *D_80269F68;
extern Node   *D_8026A140;
extern Vec4f   D_801ED3D0;
extern f32     D_80105FBC;
extern f32     D_80106098;
extern s16     D_801EC7DA;

extern u8      D_80106090[];
extern u8      D_8028F914[];
extern u8      D_8029F5C9;
extern List2   D_8026A148;
/* D_80269F80, D_80269F84 and D_8026A054 are this object's fields at +0x10,
 * +0x14 and +0xE4. The target's `addiu $v0,$v0,-0xE4` is cc1's related-value
 * CSE, which only fires when the addresses share one symbol. */
extern Obj     D_80269F70;
extern u8      D_801EC7F4;
extern s32     D_801EC86C;
extern u8      D_801EC7E6;
extern u8      D_801EC866;
extern u8      D_801EC7D1;
extern u8      D_801EC7D2;
extern u8      D_801EC7EB;
extern u8      D_801EC7E4;
extern u8      D_801EC7EC;
extern u8      D_801E7530;
extern s32     D_801EC860;
extern u8      D_80263AC0[];
extern u8     *D_80269F3C;
extern Fog     D_801ED400;
extern Gfx    *D_80202240;
extern Obj     D_802A2000[];
extern ListW   D_8029F210;
extern s32     D_80289310;
extern Obj    *D_80269F40[];
extern Elem    D_8029999C[];
extern Vec3fG  D_80263AB0;
extern s32     D_80263ABC;
extern u8      D_801EC87C;
extern u8      D_8026A144;
extern s32     D_801EC8F0;
extern s32     D_802004E0;
extern f32     D_801EC8E8;
extern f32     D_801EC8EC;
extern u8      D_80290374[];
extern u8      D_8025D0B0;
extern s32     D_801EC870;
extern Vec3fG  D_80269EC0;
extern s32     D_801EC868;
extern Actor  *D_80269F38;
extern s16     D_801EC87A;
extern u8      D_80105F74[];
extern u8      D_80105F80[];
extern u8      D_80105F8C[];
extern u8      D_80105F98[];
extern u8      D_80105FA4[];
extern f32     D_80105FB0;
extern f32     D_80105FB4;
extern f32     D_80105FB8;
extern s32     D_801EC810;
extern s32     D_801EC814;
extern MtxF    D_801F0238;
/* func_80142A10's globals. The model handles are Skel * because that is what
 * func_80151FD0 loads into (Actor.unkC8 is the same type). */
extern s8      D_801E7531;
extern Actor   D_802902D8;
extern Actor   D_8029F978;
extern Actor   D_80297940[];
extern Actor   D_8029F5D8[];
extern Slot    D_801F0330[];
extern Skel   *D_8029F5CC;
extern Skel   *D_8029FA60;
extern Skel   *D_8029F460;
extern Skel   *D_8029F43C;
extern Skel   *D_8029F970;
extern Skel   *D_8029F0F0;
extern Skel   *D_802996E4;

extern s32  func_80139CA0(u8 *name);
extern void func_80151FD0(Skel **dst, s32 handle, u8 *name, s32 arg3);
extern void func_801804A0(s32, u8 *);
extern void func_80180534(s32);
extern void func_801B3D60(void);
extern f32  func_80148EBC(u8 *, u8 *);
extern void func_8015C7C4(Obj2 *);
extern void func_8013CEEC(void);
extern void func_8013A874(void);
extern void func_8013A284(void);
extern void func_8013A1F4(void);
extern void func_80189224(Obj *);
extern void *func_8014BB90(void);
extern void func_8014BE1C(void *);
extern void func_801A8794(void);
extern void func_801A7AC4(u8);
extern void func_801A7B8C(void);
extern void func_801A6C24(void);
extern void func_80189C9C(void);
extern void func_801BB0A4(void);
extern void func_8013A6B0(void);
extern void func_8013D624(s32, s32);
extern void func_80133BD0(Actor *a);
extern void func_801C61A0(f32 *m, f32 x, f32 y, f32 z);
extern void func_80149834(f32 *m);
extern void func_801C5F20(f32 *m, f32 x, f32 y, f32 z);
extern void func_801484F0(Vec4f *q, f32 *m);
extern void func_801C5580(f32 *d, f32 *a, f32 *b);
extern void func_801498CC(void);
extern void *func_8013FCDC(s32 size, s32 arg1, void *name);
/* Variadic, as every other TU declares it: func_80142A10 calls it with two
 * arguments. Checked: the cc1 -O2 -G0 output for the rest of this file is
 * byte-identical under this prototype, so func_80142700 is unaffected. */
extern s32  sprintf(void *buf, void *fmt, ...);
extern void func_80191284(Actor *actor, s32 arg1);
extern void func_8015C840(Actor *actor);
extern void func_80133900(Actor *a);
extern f32  func_80149724(f32 phase, f32 arg, s32 table);
extern void func_80147704(Key *a, Key *b, f32 t, Vec4f *out);
extern void func_801C5B90(f32 *m, f32 a, f32 x, f32 y, f32 z);
extern void func_80148654(f32 *m, u8 *name);
extern int  abs(int x);

/* Forward declarations for functions defined in this file,
 * generated from the definitions so they cannot drift. */
s32  func_801425D0(Node **pp, s16 arg);
void func_80142700(Actor *actor, s32 arg1);
void func_80142928(Actor *actor, u8 *name, f32 x, f32 y, f32 z, s32 arg5);
void func_80142A10(void);
void func_801431AC(void);
void func_801437E4(Actor *a);
void func_80143AFC(void *p, f32 v, s32 c, s32 d);
void func_80144F0C(Mdl *m);
void func_80145298(Anim *o, f32 t, s16 lo, s16 hi, f32 dt);
s32  func_80145258(Actor *a);

/* Relocation pass over one freshly DMA'd object and its two children.
 * D_80269F68 is the bump pointer into the staging buffer: it doubles as the
 * address the object was loaded at, so it is also the base every stored
 * offset is fixed up by, and it advances past this object before the
 * recursion so the children see their own base.
 *
 * Two spellings are load-bearing. The header accesses go through the local
 * `c`, which cc1 folds to chunk-relative offsets, while everything after the
 * `*pp` store goes through `(*pp)`, because that store aliases the global and
 * forces the reload the ROM shows. And the fixups are written `f = base + f`,
 * not `f += base`: only that order gives `addu $v0,$v1,$v0`, and with it the
 * ROM's register allocation. Spelled the other way the function scores 49/76.
 */
/* This object's .rodata starts here (0x80105F74). These literals belong to
 * functions that are already C and reference them as externs, so the bytes
 * come from standalone pragmas (force_not_migration in symbol_addrs.txt),
 * listed in address order ahead of the functions whose migrated chunks
 * follow them. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_801425D0/D_80105F74.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801425D0/D_80105F80.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801425D0/D_80105F8C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801425D0/D_80105F98.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801425D0/D_80105FA4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801425D0/D_80105FB0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801425D0/D_80105FB4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801425D0/D_80105FB8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801425D0/D_80105FBC.s")

s32 func_801425D0(Node **pp, s16 arg) {
    Chunk *c;
    s32 size;
    u32 base;

    c = D_80269F68;
    size = c->size;
    D_8026A140 = &c->node;
    *pp = &c->node;
    if (c->node.unk0C != 0) {
        return 0;
    }
    c->node.unk32 = arg;
    base = (u32)D_80269F68;
    (*pp)->unk14 = base + (*pp)->unk14;
    (*pp)->unk1C = base + (*pp)->unk1C;
    (*pp)->unk20 = base + (*pp)->unk20;
    (*pp)->unk24 = base + (*pp)->unk24;
    ((NodeSub *)(*pp)->unk14)->unk04 = base + ((NodeSub *)(*pp)->unk14)->unk04;
    ((NodeSub *)(*pp)->unk14)->unk08 = base + ((NodeSub *)(*pp)->unk14)->unk08;
    D_80269F68 = (Chunk *)(base + size);
    if ((*pp)->unk34 != NULL) {
        func_801425D0(&(*pp)->unk34, arg);
    }
    if ((*pp)->unk38 != NULL) {
        func_801425D0(&(*pp)->unk38, arg);
    }
    (*pp)->unk0C = 1;
    return size;
}

/* Attach an actor's optional sub-objects, one per flag bit. Each allocation
 * names itself: the "%d" ones format a running counter into a stack buffer
 * first, so D_801EC814 and D_801EC810 are post-incremented in the call.
 *
 * Which stores are chained decides the register allocation. unkBC/unkC0/unkC4
 * and unk0C/unk0D are chained so each keeps one base register; the rest are
 * separate statements, and the ROM reloads the base for each one. */
void func_80142700(Actor *actor, s32 flags) {
    char buf[0x18];
    s32 i;

    actor->unkBC = actor->unkC0 = actor->unkC4 = D_80105FB0;
    if (flags & 1) {
        sprintf(buf, D_80105F74, D_801EC814++);
        actor->unkD0 = func_8013FCDC(0x50, 1, buf);
        actor->unkD0->unk2C = D_80105FB4;
    }
    if (flags & 2) {
        sprintf(buf, D_80105F80, D_801EC810++);
        actor->unkD8 = func_8013FCDC(0x18C, 1, buf);
        actor->unkD8->unk18B = 1;
        actor->unkD8->unk7A = 0x20;
        for (i = 0; i < 4; i++) {
            actor->unkD8->unk00[i] = 0;
            actor->unkD8->unk44[i] = 0;
        }
    }
    if (flags & 4) {
        if (actor->unkC8 != 0 && actor->unkC8->unk18 != 0) {
            actor->unkDC = func_8013FCDC(0x50, 1, D_80105F8C);
            func_80133900(actor);
        }
    }
    if (flags & 8) {
        actor->unkCC = func_8013FCDC(0x58, 1, D_80105F98);
        actor->unkCC->unk10 = D_801F0238;
        actor->unkCC->unk0C = actor->unkCC->unk0D = 0xFF;
        actor->unkCC->unk0E = 0xA;
    }
    if (flags & 0x10) {
        actor->unkD4 = func_8013FCDC(0x34, 1, D_80105FA4);
        actor->unkD4->unk02 = -1;
        actor->unkD4->unk18.i = 0;
        actor->unkD4->unk10 = D_80105FB8;
        actor->unkD4->unk14 = D_80105FB8;
    }
    actor->unk22 = 1;
    actor->unk26 = 0x64;
}

/* Load a model by name into an actor and place it. The chained assignment on
 * unkBC/unkC0/unkC4 is required: it emits the stores in C4, C0, BC order off
 * one register, which three separate statements do not. */
void func_80142928(Actor *actor, u8 *name, f32 x, f32 y, f32 z, s32 arg5) {
    func_80151FD0(&actor->unkC8, func_80139CA0(name), name, 1);
    if (actor->unkC8 != NULL) {
        func_80142700(actor, arg5);
        actor->unk34 = x;
        actor->unk38 = y;
        actor->unk3C = z;
        actor->unkBC = actor->unkC0 = actor->unkC4 = D_80105FBC;
        actor->unk9C = D_801ED3D0;
    }
}

/* func_80142A10 -- 415/415 (seg 415, LCS 415), .rodata 0x80105FC0-0x80106087
 * byte-identical (200 bytes) from the same object.
 *
 * Score:  nix-shell shell.nix --run "AS_OPT=-O1 SEGSCORE=1 tools/try_match.sh \
 *             <this file> func_80142A10 '-O2 -G0'"
 * NOTE: SDK must be 0 (the default) for this TU.  SDK=1 selects the SDK
 * assembler (-march=mips2, s.d -> real sdc1), but the ROM prologue saves the
 * FP callee-saves as swc1 pairs (0x80142A30-3C: swc1 $f23/$f22/$f21/$f20), and
 * the Makefile builds code_801425D0.c.o with -march=vr4300 -O1.  Under SDK=1
 * even the old 412 candidate scores 402 with a -4 insn length error.
 *
 * WHY IT CLOSES -- the three residual words were never a scheduling law.
 * The old near-miss (412/415) and its README spelled every float constant as
 * an `extern [const] f32 D_801060xx`.  Those are MEMs.  gcc 2.7's sched.c
 * gives every MEM read an unconditional anti-dependence on the last call
 * (visible in x.i.sched as `insn_list:REG_DEP_ANTI 333` on every such load),
 * so a load can never cross a call, and the README's whole analysis (birthing
 * promotion, tail-group generation order, "order and position not
 * simultaneously reachable") was correct *for MEM loads* and irrelevant to
 * what the ROM was built from.
 *
 * The rodata block 0x80106060-0x80106084 is an ASSEMBLER-BUILT li.s pool:
 * 1.0, 0.5, 1.0, 0.05, 1.0, 1.0, 1/45, 0.05, 1.0, 0.05 -- undeduplicated
 * repeats, one entry per lwc1, in instruction order (lwc1 at 0x80142AAC,
 * B14, BBC, C24, CA0, D1C, D24, D2C, F44, F4C hit 6060..6084 in address
 * order).  That is fixup_asm.py rule 6's signature exactly, and this object
 * owns the block (src/code_801425D0.c header).  So the source wrote plain
 * float literals.
 *
 * A literal is (set (reg:SF) (const_double:SF ...)) -- no MEM, so no call
 * anti-dependence.  The first loop's 1.0f / 1/45 stores are loop-invariant;
 * loop.c hoists them into the loop pre-header (insns 988/990 in x.i.sched,
 * created AFTER everything else in the block, hence the highest LUIDs) right
 * at the end of the long call-free-for-sched basic block that starts at
 * .L80142D04 (calls do not end a basic block for gcc 2.7's scheduler).  With
 * no dependencies at all, sched1 lifts them over the eight sprintf/
 * func_80139CA0/func_80151FD0 calls to the top of the block, and their high
 * LUIDs order them AFTER the a0/a1 setup of the first sprintf (insns 349/351)
 * and BEFORE the 0.05f for the D_8029F978 stores (insn 336).  sched1 output is
 * therefore  a0, a1, 1.0, 1/45, 0.05, i=0, &D_80297940, swc1 x3, jal  and
 * sched2's LUID tie-break preserves it -- the ROM's 0x80142D0C-0x80142D54
 * exactly:
 *     addiu a0,sp,0x10 / la a1,"crystalball.ndo" / lwc1 $f22,1.0 (6074)
 *     lwc1 $f20,1/45 (6078) / lwc1 $f0,0.05 (607C) / la s0,D_80297940
 *     swc1 $f0 -> F978+C4,C0,BC / jal sprintf / [addu s3,zero,zero]
 * The second loop works the same way and was already right: its 1.0f/0.05f
 * are hoisted to the pre-header after i=0 (0x80142F3C addu s3 ; 0x80142F44
 * lwc1 $f22,6080 ; 0x80142F4C lwc1 $f20,6084), which is why the old
 * candidate's "read D_80106080/84 directly inside the loop" matched and its
 * "s1 = D_80106074 before the calls" had to be a hand-placed hoist.
 *
 * Minimal necessary change: only the FIRST loop's two constants need to be
 * literals for .text (variant lit_loop1 = 415/415).  All ten are written as
 * literals here because only then does the li.s pool reproduce the ROM's
 * .rodata: with literals everywhere the object's .rodata is the 12 strings
 * (cc1 string constants, first-use order, "gball.ndo" deduplicated) followed by
 * the 10-entry pool, and it compares equal to baserom 0x6FC0-0x7087.
 *
 * INTEGRATION (how this landed in the TU):
 *  - sprintf's prototype became `extern s32 sprintf(void *buf, void *fmt,
 *    ...);` (the old 3-arg form cannot take this function's 2-arg calls); the
 *    rest of the TU's cc1 output is byte-identical under it.
 *  - the pragma for this function carried its migrated .rodata
 *    (D_80105FC0..D_80106084); with it gone cc1 emits the strings and
 *    fixup_asm.py emits the pool ahead of this function's .ent, at the same
 *    place in the block. No other code references those labels.
 *  - the candidate's stand-in structs were dropped in favour of the TU's
 *    types: Actor gained unk00/unk28 and the 0xE4 tail pad (no offsets
 *    moved), the loader's `Model` is the TU's Skel, and Slot was added next
 *    to Actor.
 */

static __inline void loadModel(Actor *a, u8 *name) {
    s32 handle;

    handle = func_80139CA0(name);
    func_80151FD0(&a->unkC8, handle, name, 1);
}

void func_80142A10(void) {
    u8 buf[0x10];
    Actor *p;
    s32 i;
    s32 handle;
    s8 type;

    p = &D_802902D8;
    p->unk00 = 0;
    p->unk28 |= 4;
    type = D_801E7531;
    if (type == 0x28) {
        loadModel(p, "robot.ndo");
        if (p->unkC8 != NULL) {
            func_80142700(p, -1);
            p->unk34 = 0.0f;
            p->unk38 = 0.0f;
            p->unk3C = 0.0f;
            p->unkBC = p->unkC0 = p->unkC4 = 1.0f;
            p->unk9C = D_801ED3D0;
        }
        p->unkBC = p->unkC0 = p->unkC4 = 0.5f;
        func_80191284(p, 0x26);
    } else {
        if (type >= 0x2C && type <= 0x2D) {
            loadModel(p, "hoop.ndo");
            if (p->unkC8 != NULL) {
                func_80142700(p, -1);
                p->unk34 = 0.0f;
                p->unk38 = 0.0f;
                p->unk3C = 0.0f;
                p->unkBC = p->unkC0 = p->unkC4 = 1.0f;
                p->unk9C = D_801ED3D0;
            }
        } else {
            loadModel(p, "goodglov.ndo");
            if (p->unkC8 != NULL) {
                func_80142700(p, -1);
                p->unk34 = 0.0f;
                p->unk38 = 0.0f;
                p->unk3C = 0.0f;
                p->unkBC = p->unkC0 = p->unkC4 = 1.0f;
                p->unk9C = D_801ED3D0;
            }
        }
        p->unkBC = p->unkC0 = p->unkC4 = 0.05f;
    }
    func_8015C840(p);

    p = &D_8029F978;
    p->unk00 = 0;
    p->unk28 |= 4;
    loadModel(p, "gball.ndo");
    if (p->unkC8 != NULL) {
        func_80142700(p, 0x1A);
        p->unk34 = 0.0f;
        p->unk38 = 0.0f;
        p->unk3C = 0.0f;
        p->unkBC = p->unkC0 = p->unkC4 = 1.0f;
        p->unk9C = D_801ED3D0;
    }
    func_8015C840(p);                              /* 0x80142D04 jal, a0=s0 in slot */
    /* 0x80142D2C lwc1 $f0,0.05 (pool 607C) ; 0x80142D3C/44/4C swc1 to
     * F978+C4,C0,BC via $at.  Chained (C4,C0,BC store order) as everywhere in
     * this TU.  This literal is NOT loop-invariant code: it is generated here,
     * below the a0/a1 setup sched1 hoists over it only because 988/990 (the
     * loop-1 invariants) carry higher LUIDs -- see header. */
    p->unkBC = p->unkC0 = p->unkC4 = 0.05f;

    sprintf(buf, "crystalball.ndo");
    handle = func_80139CA0(buf);
    func_80151FD0(&D_8029F5CC, handle, buf, 0);
    sprintf(buf, "ballbit.ndo");
    handle = func_80139CA0(buf);
    func_80151FD0(&D_8029FA60, handle, buf, 0);
    sprintf(buf, "snowbit.ndo");
    handle = func_80139CA0(buf);
    func_80151FD0(&D_8029F460, handle, buf, 0);
    sprintf(buf, "boulderbit.ndo");
    handle = func_80139CA0(buf);
    func_80151FD0(&D_8029F43C, handle, buf, 0);
    sprintf(buf, "frag.ndo");
    handle = func_80139CA0(buf);
    func_80151FD0(&D_8029F970, handle, buf, 0);
    sprintf(buf, "explosion.ndo");
    handle = func_80139CA0(buf);
    func_80151FD0(&D_8029F0F0, handle, buf, 0);
    sprintf(buf, "nmefrog.ndo");
    handle = func_80139CA0(buf);
    func_80151FD0(&D_802996E4, handle, buf, 0);

    for (i = 0; i < 3; i++) {
        p = &D_80297940[i];
        p->unk00 = 0;
        p->unk28 |= 4;
        loadModel(p, "gball.ndo");
        if (p->unkC8 != NULL) {
            func_80142700(p, 0);
            p->unk34 = 0.0f;
            p->unk38 = 0.0f;
            p->unk3C = 0.0f;
            /* 0x80142EEC-F4 swc1 $f22 (1.0, pool 6074).  Written as a literal
             * INSIDE the loop on purpose: loop.c hoists it to the pre-header
             * as a dependency-free const_double set, which is what lets sched1
             * lift it above the eight calls to 0x80142D1C.  An
             * `extern const f32` (MEM) or a local assigned before the calls
             * cannot reproduce that position+order (old 412/403 candidates). */
            p->unkBC = p->unkC0 = p->unkC4 = 1.0f;
            p->unk9C = D_801ED3D0;
        }
        /* 0x80142F20-28 swc1 $f20 (1/45 = 0x3CB60B61, pool 6078); hoisted the
         * same way, lands at 0x80142D24 right after the 1.0. */
        p->unkBC = p->unkC0 = p->unkC4 = 0.022222222f;
    }

    for (i = 0; i < 4; i++) {
        p = &D_8029F5D8[i];
        p->unk00 = 0;
        p->unk28 |= 4;
        loadModel(p, "plaster.ndo");
        if (p->unkC8 != NULL) {
            func_80142700(p, 0x10);
            p->unk34 = 0.0f;
            p->unk38 = 0.0f;
            p->unk3C = 0.0f;
            p->unkBC = p->unkC0 = p->unkC4 = 1.0f;
            p->unk9C = D_801ED3D0;
        }
        p->unkBC = p->unkC0 = p->unkC4 = 0.05f;
    }

    for (i = 0; i < 30; i++) {
        if (D_801F0330[i].unk14 == 0) {
            handle = func_80139CA0(D_801F0330[i].unk00);
            func_80151FD0(&D_801F0330[i].unk10, handle, D_801F0330[i].unk00, 0);
        }
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801425D0/func_8014308C.s")

/* "NEAR" and the 1.0f after it are referenced from C below as externs, so
 * their bytes ride as standalone pragmas, kept in the block's address order
 * (after func_8014308C's "statMtx", before func_80143AFC's floats). */
#pragma GLOBAL_ASM("asm/nonmatchings/code_801425D0/D_80106090.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801425D0/D_80106098.s")

/* The frame's render-pass driver: opaque list, the 120-slot object array and
 * the wrapped list, then the same three again for the translucent pass, then
 * the reflection pass, then the sorted list. Emits the fog colour and
 * fog-position commands around the first pass and closes with a pipe sync and
 * a cycle-type SETOTHERMODE_H.
 *
 * Each display-list site needs its own Gfx * local. Reusing one across the
 * three blocks makes cc1 insert a `move` at two of them.
 *
 * The two list walks load through a local head pointer but compare against
 * the constant address of the list head. Spelling the initialiser as the
 * global directly gives a symbolic lw plus a second address materialisation
 * (one word too many); routing the comparison through the pointer too
 * coalesces them (one word too few). The ROM has the mix. */
void func_801431AC(void) {
    Obj *q;
    Obj2 *p;
    Wrap *w;
    Gfx *g;
    Gfx *g2;
    Gfx *g3;
    List2 *l2;
    ListW *lw;
    Mdl *m;
    u16 fl;
    void *sp;
    s32 i;
    s32 d;

    func_801804A0(3, D_80106090);
    if (D_8029F5C9 != 0) {
        func_801B3D60();
    }
    D_80269F70.unkE4.w = 0;
    D_80269F70.unk14 = &D_80269F70;
    D_80269F70.unk10 = &D_80269F70;
    l2 = &D_8026A148;
    for (p = l2->next; p != (Obj2 *)&D_8026A148; p = p->unk00) {
        p->unk18 = func_80148EBC(p->unk34, D_8028F914);
        func_8015C7C4(p);
    }
    func_80180534(3);
    D_801EC86C = 0;
    D_801EC7E6 = 1;
    D_801EC866 = 0;
    D_80269F3C = D_80263AC0 + D_801EC7F4 * 12800;
    func_801804A0(3, D_80106090);
    D_801EC7EB = D_801EC7D1;
    func_8013CEEC();
    func_8013A874();
    func_8013A284();
    func_8013A1F4();
    if (D_801ED400.enable != 0) {
        g = D_80202240++;
        g->w0 = 0xF8000000;
        g->w1 = ((u32)D_801ED400.r << 24) | ((u32)D_801ED400.g << 16) | ((u32)D_801ED400.b << 8) | 0xFF;
        g2 = D_80202240++;
        g2->w0 = 0xBC000008;
        d = D_801ED400.max - D_801ED400.min;
        g2->w1 = ((128000 / d) << 16) | (((500 - D_801ED400.min) * 256 / d) & 0xFFFF);
    }
    for (q = D_80269F70.unk10; q != &D_80269F70; q = q->unk10) {
        m = q->unkC8->unk0C;
        if ((m->flags.w & 0x82) == 0) {
            if ((m->flags.h.h32 & 8) == 0) {
                func_80189224(q);
            }
            func_801437E4(q);
        }
    }
    for (i = 0; i < 120; i++) {
        if (D_802A2000[i].unkE4.b != 0 && D_802A2000[i].unkC8 != 0) {
            func_80189224(&D_802A2000[i]);
            func_801437E4(&D_802A2000[i]);
        }
    }
    lw = &D_8029F210;
    for (w = lw->next; w != (Wrap *)&D_8029F210; w = w->unk00) {
        if (w->unk08.unkC8 != 0 && (w->unk08.unkC8->unk0C->flags.h.h32 & 2) == 0) {
            func_80189224(&w->unk08);
            func_801437E4(&w->unk08);
        }
    }
    if (D_80289310 != 0) {
        sp = func_8014BB90();
        D_801EC7EB = D_801EC7D1;
        g3 = D_80202240++;
        g3->w0 = 0xE7000000;
        g3->w1 = 0;
        func_8013CEEC();
        func_8013A874();
        func_8013A284();
        func_8013A1F4();
    }
    for (q = D_80269F70.unk14; q != &D_80269F70; q = q->unk14) {
        m = q->unkC8->unk0C;
        if ((m->flags.w & 0x82) == 2) {
            if ((m->flags.h.h32 & 8) == 0) {
                func_80189224(q);
            }
            func_801437E4(q);
        }
    }
    lw = &D_8029F210;
    for (w = lw->next; w != (Wrap *)&D_8029F210; w = w->unk00) {
        if (w->unk08.unkC8 != 0 && (w->unk08.unkC8->unk0C->flags.h.h32 & 2) != 0) {
            func_80189224(&w->unk08);
            func_801437E4(&w->unk08);
        }
    }
    if (D_80289310 != 0) {
        func_8014BE1C(sp);
    }
    if (D_801E7530 >= 4 && D_801E7530 <= 5) {
        func_801A8794();
        D_801EC7E4 = 1;
        for (q = D_80269F70.unk10; q != &D_80269F70; q = q->unk10) {
            fl = q->unkC8->unk0C->flags.h.h32;
            if ((fl & 0x80) != 0) {
                if ((fl & 8) == 0) {
                    func_80189224(q);
                }
                func_801A7AC4(q->unk27);
                func_801437E4(q);
            }
        }
        D_801EC7E4 = 0;
        D_801EC7EC = 1;
        func_801A7B8C();
        func_801A6C24();
        func_80189C9C();
        func_801BB0A4();
        D_801EC7EC = 0;
    }
    func_8013A6B0();
    D_801EC866 = 1;
    func_8013A874();
    for (i = 0; i < D_801EC860; i++) {
        D_80269F40[i]->unk18 = 0;
        if ((D_80269F40[i]->unkC8->unk0C->flags.h.h32 & 8) == 0) {
            func_80189224(D_80269F40[i]);
        }
        func_801437E4(D_80269F40[i]);
    }
    func_8013D624(0, 0);
    func_80180534(3);
    g = D_80202240++;
    g->w0 = 0xE7000000;
    g->w1 = 0;
    g = D_80202240++;
    g->w0 = 0xBA001402;
    g->w1 = 0;
}

/* Draw one actor: build its transform, push the animation blend matrices,
 * then hand the model to func_80143AFC and pop back.
 *
 * Three spellings decided this one. The `t` temp is needed because
 * `D_80263ABC = a->unk1C` followed by `if (a->unk1C != 0)` emits two loads
 * where the ROM has one. D_80263AB0 and D_80269EC0 must be struct members
 * rather than scalars so their accesses conflict with the actor's under
 * MEM_IN_STRUCT_P, which is what pins the ROM's load/store interleave; as
 * scalars the scheduler hoists all three loads to the top of the block. And
 * the D_80269EC0 stores are chained so they come out EC8, EC4, EC0 off a
 * single load, as the ROM has them.
 *
 * The frame is 0xF8: 0x10 of outgoing args, then m0/m1/m2 at sp+0x10, +0x50
 * and +0x90 and the quaternion at +0xD0. cc1 lays BLKmode locals out in
 * declaration order at -O2, so that order is what reproduces the layout. */
void func_801437E4(Actor *a) {
    f32 m0[16];
    f32 m1[16];
    f32 m2[16];
    Vec4f q;
    f32 val;
    Stats *p;
    s32 t;

    val = 0.0f;
    t = a->unk1C;
    D_80263ABC = t;
    if (t != 0 && D_801EC87C == 0) {
        D_8026A144 = 1;
    } else {
        D_8026A144 = 0;
    }
    /* Written as one short-circuit test, not nested ifs, because
     * tools/asm_processor.py locates a compiled function's definition by the
     * first line matching "name(" that does not end in a semicolon -- a call
     * in an `if` condition looks exactly like a definition to it, and the
     * function then gets emitted here instead of at its real position. See
     * the note in the commit message. */
    if (D_801EC866 == 0 && func_80145258(a) == 0) return;
    if (D_801EC7D2 == 0 && D_8025D0B0 != 0) {
        p = a->unkD4;
        if (p == NULL || p->unk02 == -1 || D_8029999C[p->unk02].unk00 == 0) {
            func_80133BD0(a);
        }
    }
    if (a->unk26 == 0) {
        return;
    }
    D_801EC870 = 0;
    if (D_801EC87C == 1 || D_8026A144 == 0) {
        func_801C61A0(m2, a->unk34, a->unk38, a->unk3C);
        func_80149834(m2);
        p = a->unkD4;
        if (p != NULL && p->unk18.f != 0.0f) {
            func_801C5F20(m1, p->unk10, p->unk14, p->unk10);
            func_801484F0(&a->unkD4->unk20, m0);
            func_801C5580(m1, m0, m1);
            func_80149834(m1);
            q = a->unkD4->unk20;
            q.w = -q.w;
            func_801484F0(&q, m2);
            func_80149834(m2);
        }
        func_801484F0(&a->unk9C, m0);
        func_80149834(m0);
        D_80263AB0.unk00 = a->unkBC;
        D_80263AB0.unk04 = a->unkC0;
        D_80263AB0.unk08 = a->unkC4;
        D_80269EC0.unk00 = D_80269EC0.unk04 = D_80269EC0.unk08 = D_80106098;
        D_801EC868 = 0;
        val = 0.0f;
        if (a->unkDC != NULL && a->unkDC->unk48 != 0) {
            val = a->unkDC->unk4C;
        }
    }
    D_80269F38 = a;
    D_801EC87A = a->unk26;
    if (a->unkC8->unk0C != NULL) {
        func_80143AFC(a->unkC8->unk0C, val, 0, 0);
    }
    if (D_801EC87C == 1 || D_8026A144 == 0) {
        func_801498CC();
        func_801498CC();
        if (a->unkD4 != NULL && a->unkD4->unk18.f != 0.0f) {
            func_801498CC();
            func_801498CC();
        }
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_801425D0/func_80143AFC.s")

/* Clamps the deform mesh's wave table back after func_80144F0C has pushed it.
 * For each triangle it measures the widest spread of the three vertices' wave
 * pairs, converts that against the triangle's largest extent in x and in z
 * (scaled by the actor's unkBC/unkC4 when those are set), adds the resulting
 * per-vertex step to all three pairs, and walks the three back down again by
 * the measured spread if any of them crossed 0x7FFF.
 *
 * `wv` and `w` walk the same table one triangle apart in time: `wv` is the
 * read cursor for the triangle being measured and advances in one step, `w`
 * is the write cursor the update loop leaves pointing past the triangle, so
 * the fix-up loops address it as w[-1..-3]. Keeping them separate is what
 * gives the ROM's two loop registers for the reads plus the running one. */
void func_80144AF8(Actor *a, f32 sx, f32 sz) {
    Vec3f *p[3];
    Mdl *mdl;
    Wave *w;
    Wave *wv;
    f32 t;
    s32 i;
    s32 j;
    s32 dx;
    s32 dz;
    s32 ax;
    s32 az;
    s32 f0;
    s32 f1;
    u16 e0;
    u16 e1;
    u16 e;

    mdl = a->unkC8->unk0C;
    w = mdl->unk14->wave;
    if (w == NULL) {
        return;
    }
    wv = w;
    for (i = 0; i < mdl->unk14->count; i++) {
        p[0] = &mdl->unk14->verts[mdl->unk14->tris[i].v[0]];
        p[1] = &mdl->unk14->verts[mdl->unk14->tris[i].v[1]];
        p[2] = &mdl->unk14->verts[mdl->unk14->tris[i].v[2]];
        e0 = abs(wv[0].a - wv[1].a);
        e = abs(wv[0].a - wv[2].a);
        if (e > e0) {
            e0 = e;
        }
        e1 = abs(wv[0].b - wv[1].b);
        e = abs(wv[0].b - wv[2].b);
        if (e > e1) {
            e1 = e;
        }
        wv += 3;
        t = p[0]->x - p[1]->x;
        dx = (0.0f < t) ? (s32)t : (s32)(-t);
        t = p[0]->x - p[2]->x;
        ax = (0.0f < t) ? (s32)t : (s32)(-t);
        if (dx < ax) {
            dx = ax;
        }
        t = p[0]->z - p[1]->z;
        dz = (0.0f < t) ? (s32)t : (s32)(-t);
        t = p[0]->z - p[2]->z;
        az = (0.0f < t) ? (s32)t : (s32)(-t);
        if (dz < az) {
            dz = az;
        }
        if (a->unkBC != 0.0f) {
            dx = (s32)((f32)dx * a->unkBC);
        }
        if (a->unkC4 != 0.0f) {
            dz = (s32)((f32)dz * a->unkC4);
        }
        if (dz != 0) {
            ax = (s32)(sx * (f32)e0 / (f32)dz);
        }
        if (dx != 0) {
            az = (s32)(sz * (f32)e1 / (f32)dx);
        }
        f0 = 0;
        f1 = 0;
        for (j = 0; j < 3; j++) {
            w->a += ax;
            if (w->a > 0x7FFF) {
                f0 = 1;
            }
            w->b += az;
            if (w->b > 0x7FFF) {
                f1 = 1;
            }
            w++;
        }
        if (f0 != 0) {
            if (ax > 0) {
                for (j = 1; j < 4; j++) {
                    w[-j].a -= e0;
                }
            } else {
                for (j = 1; j < 4; j++) {
                    w[-j].a += e0;
                }
            }
        }
        if (f1 != 0) {
            if (az > 0) {
                for (j = 1; j < 4; j++) {
                    w[-j].b -= e1;
                }
            } else {
                for (j = 1; j < 4; j++) {
                    w[-j].b += e1;
                }
            }
        }
    }
}

/* Animates a deform mesh: for each triangle and each of its three vertices,
 * feeds the vertex through the wave table and accumulates the result into
 * that vertex's u16 pair. D_801EC8F0 selects between the additive "ripple"
 * pass and the absolute "flow" pass, which rebases each pair off the stored
 * base pair instead of adding to it. */
void func_80144F0C(Mdl *m) {
    Wave *wave;
    Wave *base;
    s32 i;
    s32 j;
    s32 d;
    Vec3f *v;

    wave = m->unk14->wave;
    base = m->unk14->base;
    if (D_801EC8F0 == 0) {
        for (i = 0; i < m->unk14->count; i++) {
            for (j = 0; j < 3; j++) {
                v = &m->unk14->verts[m->unk14->tris[i].v[j]];
                d = (s32)(func_80149724(20.0f, (f32)(s16)(v->x + v->y + v->z), D_802004E0) * 8.0f);
                wave->a += d;
                d = (s32)(func_80149724(20.0f, (f32)((s16)(v->x + v->y + v->z) / 2), D_802004E0) * 8.0f);
                wave->b += d;
                wave++;
            }
        }
    } else {
        for (i = 0; i < m->unk14->count; i++) {
            for (j = 0; j < 3; j++) {
                v = &m->unk14->verts[m->unk14->tris[i].v[j]];
                wave->a = (u32)((f32)base->a + func_80149724(20.0f, (v->x + v->z) / D_801EC8E8, D_802004E0) * 300.0f);
                wave->b = (u32)((f32)base->b + func_80149724(25.0f, (v->x + v->z) / D_801EC8EC + 37.699111848, D_802004E0) * 300.0f);
                wave++;
                base++;
            }
        }
    }
}

/* Distance test against a per-object threshold. The 0x40-byte frame holds a
 * local array the body never reads -- cc1 still assigns BLKmode locals their
 * slot at -O2, so the declaration has to stay for the frame to come out the
 * ROM's size. */
s32 func_80145258(Actor *a) {
    f32 scratch[16];
    f32 d;

    d = a->unk30 + (f32)D_801EC7DA;
    if (d * d < a->unk18) {
        return 0;
    }
    return 1;
}

/* Samples an animation's position and rotation tracks at `t + dt`, wrapping
 * back to `lo` once the clock passes `lo`..`hi`. Each track is searched for
 * the first key past the clock; the pair around it is interpolated (linearly
 * for position, through func_80147704 for the quaternion) and the result is
 * composed into the matrix func_80148654 publishes. A track with fewer than
 * two keys just uses its first key. */
void func_80145298(Anim *o, f32 t, s16 lo, s16 hi, f32 dt) {
    Vec4f q;
    f32 m0[16];
    f32 m1[16];
    f32 m2[16];
    f32 pos[3];
    f32 px, py, pz;
    f32 time;
    f32 frac;
    s32 d;
    s16 i0, i1;
    s32 k;

    i1 = -1;
    i0 = -1;
    time = t + dt;
    if ((f32)hi < time) {
        time = (f32)lo;
    }
    if (o->nPos >= 2) {
        for (k = 0; k < o->nPos; k++) {
            if (time < (f32)o->pos[k].t) {
                i0 = k;
                i1 = k - 1;
                break;
            }
        }
        if (i1 != -1) {
            d = o->pos[i0].t - o->pos[i1].t;
            frac = (f32)abs(d);
            frac = (time - (f32)o->pos[i1].t) / frac;
        } else {
            i0 = o->nPos - 1;
            i1 = i0;
            frac = 1.0f;
        }
        pos[0] = o->pos[i1].v[0] + (o->pos[i0].v[0] - o->pos[i1].v[0]) * frac;
        pos[1] = o->pos[i1].v[1] + (o->pos[i0].v[1] - o->pos[i1].v[1]) * frac;
        pos[2] = o->pos[i1].v[2] + (o->pos[i0].v[2] - o->pos[i1].v[2]) * frac;
        px = pos[0];
        py = pos[1];
        pz = pos[2];
    } else {
        px = o->pos[0].v[0];
        py = o->pos[0].v[1];
        pz = o->pos[0].v[2];
    }

    if (o->nRot >= 2) {
        i0 = -1;
        i1 = -1;
        for (k = 0; k < o->nRot; k++) {
            if (time < (f32)o->rot[k].t) {
                i0 = k;
                i1 = k - 1;
                break;
            }
        }
        if (i1 != -1) {
            d = o->rot[i0].t - o->rot[i1].t;
            frac = (f32)abs(d);
            frac = (time - (f32)o->rot[i1].t) / frac;
        } else {
            i0 = o->nRot - 1;
            i1 = i0;
            frac = 1.0f;
        }
        func_80147704(&o->rot[i1], &o->rot[i0], frac, &q);
        func_801484F0(&q, m0);
    } else {
        func_801484F0((Vec4f *)o->rot, m0);
    }

    func_801C61A0(m2, (f32)(px * 0.1), (f32)(py * 0.1), (f32)(pz * 0.1));
    func_801C5B90(m1, 180.0f, 0.0f, 1.0f, 0.0f);
    func_801C5580(m0, m1, m0);
    func_801C5580(m1, m0, m0);
    func_80148654(m0, D_80290374);
}
