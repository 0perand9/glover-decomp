#include "common.h"

/* Model/actor asset-loading cluster, vram 0x801425D0-0x80145674, -O2 -G0.
 * This object owns no .rodata, so every string, float and double it uses is
 * referenced as an extern symbol. */

typedef struct Model Model;

typedef struct Vec4f {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
    /* 0x0C */ f32 w;
} Vec4f;

typedef struct Actor {
    /* 0x00 */ u8    pad00[0x18];
    /* 0x18 */ f32   unk18;
    /* 0x1C */ u8    pad1C[0x14];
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
    /* 0xC8 */ Model *unkC8;
} Actor;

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

extern Chunk *D_80269F68;
extern Node  *D_8026A140;
extern Vec4f  D_801ED3D0;
extern f32    D_80105FBC;
extern s16    D_801EC7DA;

extern s32  func_80139CA0(u8 *name);
extern void func_80151FD0(Model **dst, s32 handle, u8 *name, s32 arg3);

/* Forward declarations for functions defined in this file,
 * generated from the definitions so they cannot drift. */
s32  func_801425D0(Node **pp, s16 arg);
void func_80142700(Actor *actor, s32 arg1);
void func_80142928(Actor *actor, u8 *name, f32 x, f32 y, f32 z, s32 arg5);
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

#pragma GLOBAL_ASM("asm/nonmatchings/code_801425D0/func_80142700.s")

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

#pragma GLOBAL_ASM("asm/nonmatchings/code_801425D0/func_80142A10.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801425D0/func_8014308C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801425D0/func_801431AC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801425D0/func_801437E4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801425D0/func_80143AFC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801425D0/func_80144AF8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801425D0/func_80144F0C.s")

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

#pragma GLOBAL_ASM("asm/nonmatchings/code_801425D0/func_80145298.s")
