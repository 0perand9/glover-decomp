#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* Model/actor asset-loading and render-pass cluster, vram 0x801425D0-
 * 0x80145674, built -O2 -G0 and assembled at -O1.
 *
 * This object owns the .rodata block 0x80105F50-0x801060E3, declared in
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
 * Every decompiled function writes its literals as plain literals; the
 * functions matched before ownership landed referenced theirs as externs
 * with the bytes in standalone pragmas, and were respelled byte-neutrally.
 * The first literal is at 4 mod 8 behind the 0x24-byte "$Revision:" pair, so
 * no unit may emit an .align 3 into the block -- symbol_addrs.txt types the
 * two 8-byte constants as f32 pairs to keep spimdisasm from doing so. */

/* The head of this object's .rodata run (rcsid run 20, ROM 0x6F50): the
 * unreferenced "$Revision:" pair every source file in this ROM emits, written
 * as the two `#ident` lines it came from. cc1 puts them at the head of .rdata,
 * unlabelled and unaligned: 0x24 bytes, the ROM's (src/code_80133E60.c has the
 * measurement, notes/STITCH_FREE.md the recipe). They have to stay ahead of
 * everything in this file that emits rodata. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

typedef struct Gfx {
    /* 0x00 */ u32 w0;
    /* 0x04 */ u32 w1;
} Gfx;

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
    /* 0x00 */ u8    pad00[0xD];
    /* 0x0D */ u8    unk0D;      /* alpha */
    /* 0x0E */ s16   nScale;     /* key counts of the three tracks */
    /* 0x10 */ s16   nPos;
    /* 0x12 */ s16   nRot;
    /* 0x14 */ Mesh *unk14;
    /* 0x18 */ Gfx  *unk18;      /* the node's own display list, if it has one */
    /* 0x1C */ Key  *scale;
    /* 0x20 */ Key  *pos;
    /* 0x24 */ Key  *rot;
    /* 0x28 */ s32   nSub;
    /* 0x2C */ struct Sub *sub;
    /* 0x30 */ union { u32 w; struct { u16 h30; u16 h32; } h; } flags;
    /* 0x34 */ struct Mdl *unk34;    /* first child */
    /* 0x38 */ struct Mdl *unk38;    /* next sibling */
    /* 0x3C */ struct Part *unk3C;
} Mdl;

typedef struct ActSkel {
    /* 0x00 */ u8   pad00[0xC];
    /* 0x0C */ Mdl *unk0C;
    /* 0x10 */ u8   pad10[0x8];
    /* 0x18 */ s32  unk18;
} Skel;

typedef struct ActCol {
    /* 0x000 */ s32 unk00[4];
    /* 0x010 */ u8  pad10[0x34];
    /* 0x044 */ s32 unk44[4];
    /* 0x054 */ u8  pad54[0x26];
    /* 0x07A */ s16 unk7A;
    /* 0x07C */ u8  pad7C[0x10F];
    /* 0x18B */ u8  unk18B;
} Col;

/* One entry of the 30-slot model table func_80142A10 fills: a name buffer
 * passed straight to the loader, the Skel * it loads into, and an s16 that
 * marks the slot as already loaded. Stride 0xC0. */
typedef struct Slot {
    /* 0x00 */ u8    unk00[0x10];
    /* 0x10 */ Skel *unk10;
    /* 0x14 */ s16   unk14;
    /* 0x16 */ u8    pad16[0xAA];
} Slot;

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

extern u8      D_8028F914[];
extern u8      D_8029F5C9;
/* D_80269F80, D_80269F84 and D_8026A054 are this object's fields at +0x10,
 * +0x14 and +0xE4. The target's `addiu $v0,$v0,-0xE4` is cc1's related-value
 * CSE, which only fires when the addresses share one symbol. */
extern s32     D_801EC86C;
extern u8      D_801EC866;
extern u8      D_801EC7D1;
extern u8      D_801EC7E4;
extern u8      D_80263AC0[];
extern u8     *D_80269F3C;
extern Fog     D_801ED400;
extern Gfx    *D_80202240;
extern s32     D_80289310;
extern Elem    D_8029999C[];
extern Vec3fG  D_80263AB0;
extern s32     D_80263ABC;
extern u8      D_801EC87C;
extern u8      D_8026A144;
extern s32     D_801EC8F0;
extern f32     D_801EC8E8;
extern f32     D_801EC8EC;
extern u8      D_80290374[];
extern s32     D_801EC870;
extern Vec3fG  D_80269EC0[];
extern s32     D_801EC868;
extern Actor  *D_80269F38;
extern s16     D_801EC87A;
extern s32     D_801EC810;
extern s32     D_801EC814;
extern MtxF    D_801F0238;
/* func_80142A10's globals. The model handles are Skel * because that is what
 * func_80151FD0 loads into (Actor.unkC8 is the same type). */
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
extern void func_801A7AC4(u8);
extern void func_801A7B8C(void);
extern void func_801A6C24(void);
extern void func_80133BD0(Actor *a);
extern void func_801C61A0(f32 *m, f32 x, f32 y, f32 z);
extern void func_801C5F20(f32 *m, f32 x, f32 y, f32 z);
extern void func_801484F0(Quat *q, f32 *m);
extern void func_801C5580(f32 *d, f32 *a, f32 *b);
/* Variadic, as every other TU declares it: func_80142A10 calls it with two
 * arguments. Checked: the cc1 -O2 -G0 output for the rest of this file is
 * byte-identical under this prototype, so func_80142700 is unaffected. */
extern s32  sprintf(void *buf, void *fmt, ...);
extern void func_80191284(Actor *actor, s32 arg1);
extern void func_80133900(Actor *a);
extern void func_80147704(Key *a, Key *b, f32 t, Quat *out);
extern void func_801C5B90(f32 *m, f32 a, f32 x, f32 y, f32 z);
extern void func_80148654(f32 *m, u8 *name);
extern int  abs(int x);

/* Forward declarations for functions defined in this file,
 * generated from the definitions so they cannot drift. */
s32  func_801425D0(Node **pp, s16 arg);
void func_80143AFC(Mdl *m, f32 t, s16 c, s16 d);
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

    actor->unkBC.x = actor->unkBC.y = actor->unkBC.z = 1.0f;
    if (flags & 1) {
        sprintf(buf, "ActBeh%d", D_801EC814++);
        actor->unkD0 = func_8013FCDC(0x50, 1, buf);
        actor->unkD0->unk2C = 2.5f;
    }
    if (flags & 2) {
        sprintf(buf, "ActCol%d", D_801EC810++);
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
            actor->unkDC = func_8013FCDC(0x50, 1, "Act_Anim");
            func_80133900(actor);
        }
    }
    if (flags & 8) {
        actor->unkCC = func_8013FCDC(0x58, 1, "Act_Shad");
        actor->unkCC->unk10 = D_801F0238;
        actor->unkCC->unk0C = actor->unkCC->unk0D = 0xFF;
        actor->unkCC->unk0E = 0xA;
    }
    if (flags & 0x10) {
        actor->unkD4 = func_8013FCDC(0x34, 1, "Act_Stats");
        actor->unkD4->unk02 = -1;
        actor->unkD4->unk18.i = 0;
        actor->unkD4->unk10 = 1.0f;
        actor->unkD4->unk14 = 1.0f;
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
        actor->unk34.x = x;
        actor->unk34.y = y;
        actor->unk34.z = z;
        actor->unkBC.x = actor->unkBC.y = actor->unkBC.z = 1.0f;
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
    type = D_801E7530[0].unk01;
    if (type == 0x28) {
        loadModel(p, "robot.ndo");
        if (p->unkC8 != NULL) {
            func_80142700(p, -1);
            p->unk34.x = 0.0f;
            p->unk34.y = 0.0f;
            p->unk34.z = 0.0f;
            p->unkBC.x = p->unkBC.y = p->unkBC.z = 1.0f;
            p->unk9C = D_801ED3D0;
        }
        p->unkBC.x = p->unkBC.y = p->unkBC.z = 0.5f;
        func_80191284(p, 0x26);
    } else {
        if (type >= 0x2C && type <= 0x2D) {
            loadModel(p, "hoop.ndo");
            if (p->unkC8 != NULL) {
                func_80142700(p, -1);
                p->unk34.x = 0.0f;
                p->unk34.y = 0.0f;
                p->unk34.z = 0.0f;
                p->unkBC.x = p->unkBC.y = p->unkBC.z = 1.0f;
                p->unk9C = D_801ED3D0;
            }
        } else {
            loadModel(p, "goodglov.ndo");
            if (p->unkC8 != NULL) {
                func_80142700(p, -1);
                p->unk34.x = 0.0f;
                p->unk34.y = 0.0f;
                p->unk34.z = 0.0f;
                p->unkBC.x = p->unkBC.y = p->unkBC.z = 1.0f;
                p->unk9C = D_801ED3D0;
            }
        }
        p->unkBC.x = p->unkBC.y = p->unkBC.z = 0.05f;
    }
    func_8015C840(p);

    p = &D_8029F978;
    p->unk00 = 0;
    p->unk28 |= 4;
    loadModel(p, "gball.ndo");
    if (p->unkC8 != NULL) {
        func_80142700(p, 0x1A);
        p->unk34.x = 0.0f;
        p->unk34.y = 0.0f;
        p->unk34.z = 0.0f;
        p->unkBC.x = p->unkBC.y = p->unkBC.z = 1.0f;
        p->unk9C = D_801ED3D0;
    }
    func_8015C840(p);                              /* 0x80142D04 jal, a0=s0 in slot */
    /* 0x80142D2C lwc1 $f0,0.05 (pool 607C) ; 0x80142D3C/44/4C swc1 to
     * F978+C4,C0,BC via $at.  Chained (C4,C0,BC store order) as everywhere in
     * this TU.  This literal is NOT loop-invariant code: it is generated here,
     * below the a0/a1 setup sched1 hoists over it only because 988/990 (the
     * loop-1 invariants) carry higher LUIDs -- see header. */
    p->unkBC.x = p->unkBC.y = p->unkBC.z = 0.05f;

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
            p->unk34.x = 0.0f;
            p->unk34.y = 0.0f;
            p->unk34.z = 0.0f;
            /* 0x80142EEC-F4 swc1 $f22 (1.0, pool 6074).  Written as a literal
             * INSIDE the loop on purpose: loop.c hoists it to the pre-header
             * as a dependency-free const_double set, which is what lets sched1
             * lift it above the eight calls to 0x80142D1C.  An
             * `extern const f32` (MEM) or a local assigned before the calls
             * cannot reproduce that position+order (old 412/403 candidates). */
            p->unkBC.x = p->unkBC.y = p->unkBC.z = 1.0f;
            p->unk9C = D_801ED3D0;
        }
        /* 0x80142F20-28 swc1 $f20 (1/45 = 0x3CB60B61, pool 6078); hoisted the
         * same way, lands at 0x80142D24 right after the 1.0. */
        p->unkBC.x = p->unkBC.y = p->unkBC.z = 0.022222222f;
    }

    for (i = 0; i < 4; i++) {
        p = &D_8029F5D8[i];
        p->unk00 = 0;
        p->unk28 |= 4;
        loadModel(p, "plaster.ndo");
        if (p->unkC8 != NULL) {
            func_80142700(p, 0x10);
            p->unk34.x = 0.0f;
            p->unk34.y = 0.0f;
            p->unk34.z = 0.0f;
            p->unkBC.x = p->unkBC.y = p->unkBC.z = 1.0f;
            p->unk9C = D_801ED3D0;
        }
        p->unkBC.x = p->unkBC.y = p->unkBC.z = 0.05f;
    }

    for (i = 0; i < 30; i++) {
        if (D_801F0330[i].unk14 == 0) {
            handle = func_80139CA0(D_801F0330[i].unk00);
            func_80151FD0(&D_801F0330[i].unk10, handle, D_801F0330[i].unk00, 0);
        }
    }
}

/* The matrix stack of src/code_80147000.c (its MtxStack, private to that
 * file; the layout is argued there). This file needs the current matrix,
 * the member at +0x504, which the disassembly labels D_80284D74. */
typedef struct MtxStack {
    /* 0x000 */ MtxF stack[20];
    /* 0x500 */ s16  top;
    /* 0x504 */ MtxF cur;
} MtxStack; /* 0x544 */

extern MtxStack D_80284870;

extern void func_80149940(void);
extern void guMtxF2L(f32 mf[4][4], void *m);

/* Gives every actor of kind 0x3C in the D_8026A148 list a baked matrix:
 * unk1C is (re)allocated as a 0x40-byte "statMtx" and filled with
 * translate * rotate * scale, built on the matrix stack and converted to
 * fixed point. Every other actor's unk1C is cleared. func_801437E4 builds
 * no transform for an actor that has one (while D_801EC87C is 0).
 *
 * The else arm leaves with `continue` and the matrix work stands behind the
 * if/else, not inside its first arm. The ROM shows which it was, four ways
 * (the whole body in the first arm is 73 instructions, 61 of them the
 * ROM's):
 *  - 0x801430D0 is `beql`. The slot holds the `li $a0,0x40` of the
 *    allocator call, and reorg annuls it unless it finds $a0 dead on the
 *    fall-through. Scanning forward from there (reorg.c
 *    mark_target_live_regs) it counts $a0 live once it reaches the matrix
 *    work: the `a0 = m2` it has already moved into guTranslateF's delay
 *    slot leaves a marker that says so. Only an unconditional jump on the
 *    way overrules that, by what is live at the jump's target. With the
 *    work inside the arm there is such a jump, the one round the else arm
 *    to the loop's bottom, where $a0 is dead: `beqz`. Here the only jump is
 *    the arm's own, onto the work.
 *  - 0x801430C4 is `bnel` with the clearing store in its slot: the else
 *    arm is still a block of its own that only this branch reaches, so the
 *    store is lifted out of it. Written `if (!= 0x3C) { clear; continue; }`
 *    ahead of everything, the store is the fall-through and the ROM's two
 *    words become four (`beq`, `nop`, `j`, store: 75 instructions).
 *  - 0x8014317C forms &D_8026A148 again at the bottom of every pass, while
 *    0x3C and the two matrix addresses sit in $s3/$s2/$s1. loop.c moves an
 *    invariant out when threshold * uses * lifetime >= the loop's insn
 *    count, and takes 3 off the threshold for each one moved: 61, 58, 55,
 *    then 52 for the address, the fourth. This body's loop is 53 insns,
 *    one jump more than with the work in the arm, where it is 52 and the
 *    address goes to a fourth callee-saved register.
 *  - 0x801430F4: the result is stored before guTranslateF's arguments are
 *    loaded, which is the order written. With the work in the arm the
 *    store shares a basic block with those loads, sched1 puts it behind
 *    them (the loads have to lead the call by their latency) and reorg
 *    takes it for the call's delay slot; here the join label is between.
 *
 * `l` is this file's list walk (func_801431AC has the note): the head is
 * read through the local, the end is compared with the constant address. */
void func_8014308C(void) {
    f32 m0[16];
    f32 m1[16];
    f32 m2[16];
    ActorList *l;
    Actor *p;

    l = &D_8026A148;
    for (p = l->sentinel.unk00; p != &D_8026A148.sentinel; p = p->unk00) {
        if (p->unk20 == 0x3C) {
            if (p->unkC8 != NULL) {
                func_80141720((void **)&p->unk1C);
            }
            p->unk1C = (s32)func_8013FCDC(0x40, 1, "statMtx");
        } else {
            p->unk1C = 0;
            continue;
        }
        func_801C61A0(m2, p->unk34.x, p->unk34.y, p->unk34.z);
        func_80149834(m2);
        func_801484F0(&p->unk9C, m0);
        func_80149834(m0);
        func_801C5F20(m1, p->unkBC.x, p->unkBC.y, p->unkBC.z);
        func_80149834(m1);
        func_80149940();
        guMtxF2L(D_80284870.cur.m, (void *)p->unk1C);
        func_801498CC();
        func_801498CC();
        func_801498CC();
    }
}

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
    Actor *q;
    Actor *p;
    Bullet *w;
    Gfx *g;
    Gfx *g2;
    Gfx *g3;
    ActorList *l2;
    BulletList *lw;
    Mdl *m;
    u16 fl;
    void *sp;
    s32 i;
    s32 d;

    func_801804A0(3, "NEAR");
    if (D_8029F5C9 != 0) {
        func_801B3D60();
    }
    D_80269F70.count = 0;
    D_80269F70.sentinel.unk14 = &D_80269F70.sentinel;
    D_80269F70.sentinel.unk10 = &D_80269F70.sentinel;
    l2 = &D_8026A148;
    for (p = l2->sentinel.unk00; p != &D_8026A148.sentinel; p = p->unk00) {
        p->unk18 = func_80148EBC(&p->unk34, D_8028F914);
        func_8015C7C4(p);
    }
    func_80180534(3);
    D_801EC86C = 0;
    D_801EC7E6 = 1;
    D_801EC866 = 0;
    D_80269F3C = D_80263AC0 + D_801EC7F4 * 12800;
    func_801804A0(3, "NEAR");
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
    for (q = D_80269F70.sentinel.unk10; q != &D_80269F70.sentinel; q = q->unk10) {
        m = q->unkC8->unk0C;
        if ((m->flags.w & 0x82) == 0) {
            if ((m->flags.h.h32 & 8) == 0) {
                func_80189224(q);
            }
            func_801437E4(q);
        }
    }
    for (i = 0; i < 120; i++) {
        if (D_802A2000[i].unkE4 != 0 && D_802A2000[i].act.unkC8 != 0) {
            func_80189224(&D_802A2000[i].act);
            func_801437E4(&D_802A2000[i].act);
        }
    }
    lw = &D_8029F210;
    for (w = lw->sentinel.prev; w != &D_8029F210.sentinel; w = w->prev) {
        if (w->act.unkC8 != 0 && (w->act.unkC8->unk0C->flags.h.h32 & 2) == 0) {
            func_80189224(&w->act);
            func_801437E4(&w->act);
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
    for (q = D_80269F70.sentinel.unk14; q != &D_80269F70.sentinel; q = q->unk14) {
        m = q->unkC8->unk0C;
        if ((m->flags.w & 0x82) == 2) {
            if ((m->flags.h.h32 & 8) == 0) {
                func_80189224(q);
            }
            func_801437E4(q);
        }
    }
    lw = &D_8029F210;
    for (w = lw->sentinel.prev; w != &D_8029F210.sentinel; w = w->prev) {
        if (w->act.unkC8 != 0 && (w->act.unkC8->unk0C->flags.h.h32 & 2) != 0) {
            func_80189224(&w->act);
            func_801437E4(&w->act);
        }
    }
    if (D_80289310 != 0) {
        func_8014BE1C(sp);
    }
    if (D_801E7530[0].unk00 >= 4 && D_801E7530[0].unk00 <= 5) {
        func_801A8794();
        D_801EC7E4 = 1;
        for (q = D_80269F70.sentinel.unk10; q != &D_80269F70.sentinel; q = q->unk10) {
            fl = q->unkC8->unk0C->flags.h.h32;
            if ((fl & 0x80) != 0) {
                if ((fl & 8) == 0) {
                    func_80189224(q);
                }
                func_801A7AC4(q->unk26);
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
    Quat q;
    f32 val;
    ActStats *p;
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
        func_801C61A0(m2, a->unk34.x, a->unk34.y, a->unk34.z);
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
        D_80263AB0.unk00 = a->unkBC.x;
        D_80263AB0.unk04 = a->unkBC.y;
        D_80263AB0.unk08 = a->unkBC.z;
        D_80269EC0[0].unk00 = D_80269EC0[0].unk04 = D_80269EC0[0].unk08 = 1.0f;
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

/* What a model node's unk3C and each of its Sub entries point at: a point
 * that rides the node. `cur` and `unk0C` are its position this frame and
 * last, unk18/unk1A a size, unk20 an alpha and unk21 flags. Through unk3C,
 * unk20 and unk21 are platform numbers instead (func_8017DBA0 looks them
 * up). One type for both because the members used agree; nothing here shows
 * whether the original had one record or two. */
typedef struct Part {
    /* 0x00 */ Vec3f cur;
    /* 0x0C */ Vec3f unk0C;
    /* 0x18 */ s16   unk18;
    /* 0x1A */ s16   unk1A;
    /* 0x1C */ u8    pad1C[0x4];
    /* 0x20 */ u8    unk20;
    /* 0x21 */ u8    unk21;
} Part;

typedef struct Sub {
    /* 0x00 */ u8    pad00[0x4];
    /* 0x04 */ Part *unk04;
    /* 0x08 */ s16   unk08;
    /* 0x0A */ s16   unk0A;
    /* 0x0C */ s16   unk0C;
    /* 0x0E */ s16   unk0E;
    /* 0x10 */ s16   unk10;
    /* 0x12 */ u8    pad12[0x6];
} Sub; /* 0x18 */

/* The SDK's fixed-point matrix, as far as this file needs it: 0x40 bytes
 * that are copied whole. */
typedef struct Mtx {
    /* 0x00 */ s32 m[4][4];
} Mtx;

extern u8      D_801EC7E2;
extern u8      D_801EC7E3;
extern u8      D_801EC8E4;
extern s16     D_801EC878;
/* The matrix stack's current matrix: `cur` of the MtxStack that
 * src/code_80147000.c declares at D_80284870. */
extern MtxF    D_80284D74;

extern void func_80149940(void);
extern void func_80153588(Mdl *m);
extern void func_801528E0(Mdl *m);
extern void guMtxF2L(f32 mf[4][4], Mtx *m);
extern void guMtxXFMF(f32 mf[4][4], f32 x, f32 y, f32 z, f32 *ox, f32 *oy, f32 *oz);

/* Draws one node of an actor's model and recurses into its child (unk34) and
 * its sibling (unk38). The three key tracks are sampled at `t` -- position,
 * scale, rotation, each a binary search for the key followed by the linear
 * scan func_80145298 has on its own -- and composed into
 * translate * rotate * scale on the matrix stack. Then the render state the
 * node's flags ask for is brought up to date (or, in the reflection pass
 * D_801EC7E4, just the node's alpha set as the primitive colour), the matrix
 * is converted and loaded, and the node's display list or its deform mesh is
 * drawn. After that the points riding the node (Sub, unk3C) are given their
 * size, alpha and world position, and the matrix is popped again. With
 * D_8026A144 set (an actor that carries a ready-made matrix, D_80263ABC) no
 * matrix is built: that one is copied into the frame's matrix buffer instead.
 *
 * The spellings the ROM requires:
 *
 * - The matrix load and the two counters behind it are written out in BOTH
 *   arms of the if/else that fills the matrix, not once after it. The ROM has
 *   one copy (0x801445F8) because jump2's cross-jumping merged two identical
 *   block tails, and what gives it away is that every display-list command
 *   after it loads D_80202240 afresh (0x80144668, 0x801446B4, 0x801446D0,
 *   0x8014470C, 0x80144728). Written once, the load-and-bump of D_80202240
 *   shares a cse block with those five sites, cse replaces all five loads
 *   with the register (as it does for consecutive commands everywhere else,
 *   func_801431AC above included), and the function is 14 instructions short.
 *   cse.c ends a block only at a CODE_LABEL, and the label that does it here
 *   is the join of the two arms, which exists through both cse passes and is
 *   deleted when the tails are merged. The tails have to match to the end for
 *   that: with `D_801EC870++` after the join instead, or D_801EC86C bumped in
 *   a statement of its own, the block comes out in another order (993/1023).
 * - `abs()` and then a second statement for the division, as func_80145298
 *   has it: abs is one insn (mips.md's abssi2), an `if` would end the block.
 * - sx, sy and sz get three assignments, not a chain; with the declaration
 *   order below that is what puts the six values in the ROM's $f22..$f30 and
 *   $s1.
 * - `frac` is the alpha's accumulator too, in two statements: the ROM divides
 *   and multiplies in one register.
 * - `pos` is a Vec3f whose members are handed to guMtxXFMF one by one and
 *   which is then assigned whole (three lw/sw pairs at 0x801448C8).
 * - The Sub entries' alpha is a variable of its own (`sa`, in $a0 where the
 *   display list's is in $a2), clamped in a conditional expression so that
 *   the pointer is fetched ahead of the test, and tested `>= 0xFF` with the
 *   clearing arm first.
 * - The guMtxXFMF call in the Sub loop reads `m->sub->unk08`, the first
 *   entry's, for every entry: the ROM does not add the loop's offset
 *   (0x80144870). That is how it is.
 * - D_80263ABC is the s32 func_801437E4 stores from the actor; here it is the
 *   address of a matrix. */
void func_80143AFC(Mdl *m, f32 t, s16 c, s16 d) {
    Quat q;
    f32 m0[16];
    f32 m1[16];
    f32 m2[16];
    Vec3f pos;
    f32 px, py, pz;
    f32 sx, sy, sz;
    f32 frac;
    s32 dt;
    s32 alpha;
    s32 sa;
    s32 k;
    s16 i0, i1;
    s16 lo, hi;
    Part *part;
    Plat *plat;

    i0 = -1;
    sx = 1.0f;
    sy = 1.0f;
    sz = 1.0f;
    if (D_801EC87C == 1 || D_8026A144 == 0) {
        i1 = -1;
        if (m->nPos >= 2) {
            lo = 0;
            hi = m->nPos - 1;
            while (lo <= hi) {
                k = (lo + hi) >> 1;
                if ((f32)m->pos[k].t == t) {
                    break;
                }
                if (t < (f32)m->pos[k].t) {
                    hi = k - 1;
                } else {
                    lo = k + 1;
                }
            }
            if (lo > 0) {
                lo = lo - 1;
            }
            for (k = lo; k < m->nPos; k++) {
                if (t < (f32)m->pos[k].t) {
                    i0 = k;
                    i1 = k - 1;
                    break;
                }
            }
            if (i1 != -1) {
                dt = m->pos[i0].t - m->pos[i1].t;
                frac = (f32)abs(dt);
                frac = (t - (f32)m->pos[i1].t) / frac;
            } else {
                i0 = m->nPos - 1;
                i1 = i0;
                frac = 1.0f;
            }
            pos.x = m->pos[i1].v[0] + (m->pos[i0].v[0] - m->pos[i1].v[0]) * frac;
            pos.y = m->pos[i1].v[1] + (m->pos[i0].v[1] - m->pos[i1].v[1]) * frac;
            pos.z = m->pos[i1].v[2] + (m->pos[i0].v[2] - m->pos[i1].v[2]) * frac;
            px = pos.x;
            py = pos.y;
            pz = pos.z;
        } else {
            px = m->pos[0].v[0];
            py = m->pos[0].v[1];
            pz = m->pos[0].v[2];
        }

        i0 = -1;
        if (m->nScale >= 2) {
            i1 = -1;
            lo = 0;
            hi = m->nScale - 1;
            while (lo <= hi) {
                k = (lo + hi) >> 1;
                if ((f32)m->scale[k].t == t) {
                    break;
                }
                if (t < (f32)m->scale[k].t) {
                    hi = k - 1;
                } else {
                    lo = k + 1;
                }
            }
            if (lo > 0) {
                lo = lo - 1;
            }
            for (k = lo; k < m->nScale; k++) {
                if (t < (f32)m->scale[k].t) {
                    i0 = k;
                    i1 = k - 1;
                    break;
                }
            }
            if (i1 != -1) {
                dt = m->scale[i0].t - m->scale[i1].t;
                frac = (f32)abs(dt);
                frac = (t - (f32)m->scale[i1].t) / frac;
            } else {
                i0 = m->nScale - 1;
                i1 = i0;
                frac = 1.0f;
            }
            pos.x = m->scale[i1].v[0] + (m->scale[i0].v[0] - m->scale[i1].v[0]) * frac;
            pos.y = m->scale[i1].v[1] + (m->scale[i0].v[1] - m->scale[i1].v[1]) * frac;
            pos.z = m->scale[i1].v[2] + (m->scale[i0].v[2] - m->scale[i1].v[2]) * frac;
            sx = pos.x;
            sy = pos.y;
            sz = pos.z;
        } else {
            sx = m->scale[0].v[0];
            sy = m->scale[0].v[1];
            sz = m->scale[0].v[2];
        }

        if (m->nRot >= 2) {
            if (m->flags.h.h32 & 0x40) {
                t = (f32)(D_802004E0 % 40 + 1);
            }
            i0 = -1;
            i1 = -1;
            lo = 0;
            hi = m->nRot - 1;
            while (lo <= hi) {
                k = (lo + hi) >> 1;
                if ((f32)m->rot[k].t == t) {
                    break;
                }
                if (t < (f32)m->rot[k].t) {
                    hi = k - 1;
                } else {
                    lo = k + 1;
                }
            }
            if (lo > 0) {
                lo = lo - 1;
            }
            for (k = lo; k < m->nRot; k++) {
                if (t < (f32)m->rot[k].t) {
                    i0 = k;
                    i1 = k - 1;
                    break;
                }
            }
            if (i1 != -1) {
                dt = m->rot[i0].t - m->rot[i1].t;
                frac = (f32)abs(dt);
                frac = (t - (f32)m->rot[i1].t) / frac;
            } else {
                i0 = m->nRot - 1;
                i1 = i0;
                frac = 1.0f;
            }
            func_80147704(&m->rot[i1], &m->rot[i0], frac, &q);
            func_801484F0(&q, m0);
            if (m->unk3C != NULL && m->unk3C->unk21 != 0) {
                func_801488C0(&func_8017DBA0(m->unk3C->unk21)->act.unk9C, &D_80269F38->unk9C, &q);
            }
        } else {
            func_801484F0((Quat *)m->rot, m0);
            if (m->unk3C != NULL && m->unk3C->unk21 != 0) {
                func_801488C0(&func_8017DBA0(m->unk3C->unk21)->act.unk9C, &D_80269F38->unk9C, (Quat *)m->rot);
            }
        }

        func_801C61A0(m2, px * D_80263AB0.unk00 * D_80269EC0[D_801EC868].unk00,
                          py * D_80263AB0.unk04 * D_80269EC0[D_801EC868].unk04,
                          pz * D_80263AB0.unk08 * D_80269EC0[D_801EC868].unk08);
        m0[12] = m2[12];
        m0[13] = m2[13];
        m0[14] = m2[14];
        m0[15] = m2[15];
        func_80149834(m0);
        func_801C5F20(m1, sx * D_80263AB0.unk00, sy * D_80263AB0.unk04, sz * D_80263AB0.unk08);
        func_80149834(m1);
    }

    D_801EC8E4 = 0;
    if (D_801EC7E4 == 0) {
        if (m->flags.h.h32 & 4) {
            if (D_801EC7E2 == 0) {
                D_801EC7E2 = 1;
                D_801EC8E4 = 1;
            }
        } else {
            if (D_801EC7E2 == 1) {
                D_801EC7E2 = 0;
                D_801EC8E4 = 1;
            }
        }
        if (m->flags.h.h32 & 2) {
            if (D_801EC7E3 == 0) {
                D_801EC7E3 = 1;
                D_801EC8E4 = 1;
            }
            if (m->unk18 == NULL) {
                D_801EC7E3 = 1;
            }
            frac = (f32)D_801EC87A / 100.0f;
            frac = frac * (f32)m->unk0D;
            if (255.0f < frac) {
                frac = 255.0f;
            }
            alpha = (s32)frac;
            if (alpha != D_801EC878) {
                D_801EC8E4 = 1;
            }
            D_801EC878 = alpha;
        } else {
            if (D_801EC7E3 == 1) {
                D_801EC7E3 = 0;
                D_801EC8E4 = 1;
            }
        }
        if (D_801EC8E4 != 0) {
            func_8013A874();
        }
    } else {
        Gfx *g = D_80202240++;
        g->w0 = 0xFA000000;
        g->w1 = m->unk0D | 0xFFFFFF00;
    }

    if (D_801EC87C == 1 || D_8026A144 == 0) {
        func_80149940();
        guMtxF2L(D_80284D74.m, (Mtx *)(D_8025D0C0 + 0x80) + D_801EC86C);
        if (D_801EC87C == 1 && D_80263ABC != 0) {
            guMtxF2L(D_80284D74.m, (Mtx *)D_80263ABC);
        }
        {
            Gfx *g = D_80202240++;
            g->w0 = 0x01040040;
            g->w1 = (u32)((Mtx *)(D_8025D0C0 + 0x80) + D_801EC86C++) - 0x80000000;
        }
        D_801EC870++;
    } else {
        ((Mtx *)(D_8025D0C0 + 0x80))[D_801EC86C] = *(Mtx *)D_80263ABC;
        {
            Gfx *g = D_80202240++;
            g->w0 = 0x01040040;
            g->w1 = (u32)((Mtx *)(D_8025D0C0 + 0x80) + D_801EC86C++) - 0x80000000;
        }
        D_801EC870++;
    }

    if (m->unk18 != NULL) {
        Gfx *g = D_80202240++;
        g->w0 = 0x06000000;
        g->w1 = (u32)m->unk18;
    } else if (m->unk14->count != 0) {
        if (m->flags.h.h32 & 1) {
            if ((m->flags.h.h32 & 8) == 0) {
                Gfx *g = D_80202240++;
                g->w0 = 0xB7000000;
                g->w1 = 0x00020000;
            } else {
                Gfx *g = D_80202240++;
                g->w0 = 0xB6000000;
                g->w1 = 0x00020000;
            }
            func_80153588(m);
        } else {
            if ((m->flags.h.h32 & 8) == 0) {
                Gfx *g = D_80202240++;
                g->w0 = 0xB7000000;
                g->w1 = 0x00020000;
            } else {
                Gfx *g = D_80202240++;
                g->w0 = 0xB6000000;
                g->w1 = 0x00020000;
            }
            func_801528E0(m);
        }
    }

    if (m->nSub > 0) {
        for (k = 0; k < m->nSub; k++) {
            part = m->sub[k].unk04;
            if (part != NULL) {
                part->unk18 = (s32)((f32)m->sub[k].unk0E * D_80263AB0.unk00 * sx);
                m->sub[k].unk04->unk1A = (s32)((f32)m->sub[k].unk10 * D_80263AB0.unk04 * sy);
                sa = m->unk0D * D_80269F38->unk26 / 100;
                m->sub[k].unk04->unk20 = (sa < 0x100) ? sa : 0xFF;
                if (sa >= 0xFF) {
                    m->sub[k].unk04->unk21 = m->sub[k].unk04->unk21 & 0xFE;
                } else {
                    m->sub[k].unk04->unk21 = m->sub[k].unk04->unk21 | 1;
                }
                guMtxXFMF(D_80284D74.m, (f32)m->sub->unk08, (f32)m->sub->unk0A, (f32)m->sub->unk0C,
                          &pos.x, &pos.y, &pos.z);
                part->unk0C = pos;
            }
        }
    }

    if (m->unk3C != NULL) {
        guMtxXFMF(D_80284D74.m, 0.0f, 0.0f, 0.0f, &pos.x, &pos.y, &pos.z);
        m->unk3C->unk0C = m->unk3C->cur;
        m->unk3C->cur = pos;
        if (m->unk3C->unk20 != 0) {
            plat = func_8017DBA0(m->unk3C->unk20);
            plat->act.unk34 = pos;
        }
    }

    {
        Gfx *g = D_80202240++;
        g->w0 = 0xBD000000;
        g->w1 = 0;
    }
    D_801EC870--;
    if (D_801EC87C == 1 || D_8026A144 == 0) {
        func_801498CC();
        if (m->unk34 != NULL) {
            D_801EC868++;
            D_80269EC0[D_801EC868].unk00 = sx;
            D_80269EC0[D_801EC868].unk04 = sy;
            D_80269EC0[D_801EC868].unk08 = sz;
            func_80143AFC(m->unk34, t, c, d);
            D_801EC868--;
        }
        func_801498CC();
        if (m->unk38 != NULL) {
            func_80143AFC(m->unk38, t, c, d);
        }
    }
}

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
        if (a->unkBC.x != 0.0f) {
            dx = (s32)((f32)dx * a->unkBC.x);
        }
        if (a->unkBC.z != 0.0f) {
            dz = (s32)((f32)dz * a->unkBC.z);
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
    Quat q;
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
        func_801484F0((Quat *)o->rot, m0);
    }

    func_801C61A0(m2, (f32)(px * 0.1), (f32)(py * 0.1), (f32)(pz * 0.1));
    func_801C5B90(m1, 180.0f, 0.0f, 1.0f, 0.0f);
    func_801C5580(m0, m1, m0);
    func_801C5580(m1, m0, m0);
    func_80148654(m0, D_80290374);
}
