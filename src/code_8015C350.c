#include "common.h"

/* Object 0x8015C350-0x80162BE0 (rodata run 27, ROM 0x81C0..0x84A0).  Only the
 * first six functions are carved here; the rest of the object is still in
 * asm/main1d.
 *
 * The lower seam is the four-byte SN object record at 0x8015C34C (value
 * 0x00001700), which pads the previous object's .text up to the 16-byte
 * boundary at 0x8015C350; it lives in asm/main1c2.s because splat drops a
 * trailing data symbol that falls at the end of a `c` segment.  Two oracles
 * agree on that seam and neither was used to derive the other: run 26's
 * literals [0x80106EC4, 0x801071B4) are referenced only by functions below
 * 0x8015C34C, and run 27's first literal D_801071E4 = stamp + 0x24 exactly,
 * referenced by func_8015C350 -- the first function above the record.
 */

typedef struct {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;
} Vec3f;

typedef struct { f32 x, y, z, w; } Quat;

typedef struct Img {
    /* 0x00 */ u8   pad00[0xC];
    /* 0x0C */ u16  unk0C;
    /* 0x0E */ u16  unk0E;
} Img;

typedef struct Vec3 {
    /* 0x00 */ s32  unk00;
    /* 0x04 */ s32  unk04;
    /* 0x08 */ s32  unk08;
} Vec3;

typedef struct Spr {
    /* 0x00 */ u8   pad00[8];
    /* 0x08 */ Img *unk08;
    /* 0x0C */ Vec3 unk0C;
    /* 0x18 */ u8   pad18[5];
    /* 0x1D */ u8   unk1D;
    /* 0x1E */ u8   unk1E;
    /* 0x1F */ u8   unk1F;
    /* 0x20 */ u8   unk20;
    /* 0x21 */ u8   unk21;
    /* 0x22 */ s8   unk22;
    /* 0x23 */ s8   unk23;
    /* 0x24 */ u8   pad24[0x14];
} Spr;

typedef struct Elem {
    /* 0x00 */ Img *unk00;
    /* 0x04 */ Spr *unk04;
    /* 0x08 */ u8   pad08[6];
    /* 0x0E */ s16  unk0E;
    /* 0x10 */ s16  unk10;
    /* 0x12 */ u8   pad12[4];
    /* 0x16 */ u16  unk16;
} Elem;

/* The deform mesh a model node points at; only the buffer at +0x14 is touched
 * here (code_801425D0.c's `Mesh` has the rest). */
typedef struct Mesh {
    /* 0x00 */ u8    pad00[0x14];
    /* 0x14 */ void *unk14;
} Mesh;

/* One node of a model's binary tree: the same record code_801425D0.c walks
 * as `Node`.  unk04 is the node's name, printed with %s. */
typedef struct SceneObj {
    /* 0x00 */ u8   pad00[4];
    /* 0x04 */ char unk04[9];
    /* 0x0D */ u8   unk0D;
    /* 0x0E */ u8   pad0E[6];
    /* 0x14 */ Mesh *unk14;
    /* 0x18 */ u8   pad18[0x10];
    /* 0x28 */ s32  unk28;
    /* 0x2C */ Elem *unk2C;
    /* 0x30 */ u16  unk30;
    /* 0x32 */ u16  unk32;
    /* 0x34 */ struct SceneObj *unk34;
    /* 0x38 */ struct SceneObj *unk38;
} SceneObj;

typedef struct Holder {
    /* 0x00 */ u8   pad00[0xC];
    /* 0x0C */ SceneObj *unk0C;
} Holder;

/* One collision sphere of an actor's "ActCol" block, stride 0x24. */
typedef struct Unk58 {
    /* 0x00 */ Vec3f unk00;
    /* 0x0C */ u8    pad0C[0xC];
    /* 0x18 */ f32   unk18;
    /* 0x1C */ u8    pad1C[6];
    /* 0x22 */ u16   unk22;
} Unk58;

typedef struct UnkD8 {
    /* 0x000 */ u8    pad000[0x58];
    /* 0x058 */ Unk58 unk58[8];
    /* 0x178 */ u8    pad178[0x13];
    /* 0x18B */ u8    unk18B;
} UnkD8;

/* The actor record, the same 0xE8 node as `Ent` in code_80155B90.c and
 * `Actor` in code_801425D0.c: three intrusive list links, then the motion
 * state, then the five sub-blocks func_80142700 allocates. */
typedef struct Ent {
    /* 0x00 */ struct Ent *unk00;
    /* 0x04 */ struct Ent *unk04;
    /* 0x08 */ struct Ent *unk08;
    /* 0x0C */ struct Ent *unk0C;
    /* 0x10 */ struct Ent *unk10;
    /* 0x14 */ struct Ent *unk14;
    /* 0x18 */ f32         unk18;
    /* 0x1C */ void       *unk1C;
    /* 0x20 */ u8          pad20[8];
    /* 0x28 */ s32         unk28;
    /* 0x2C */ u8          pad2C[4];
    /* 0x30 */ f32         unk30;
    /* 0x34 */ Vec3f       unk34;
    /* 0x40 */ u8          pad40[0x18];
    /* 0x58 */ Vec3f       unk58;
    /* 0x64 */ u8          pad64[0x10];
    /* 0x74 */ f32         unk74;
    /* 0x78 */ f32         unk78;
    /* 0x7C */ f32         unk7C;
    /* 0x80 */ u8          pad80[0x1C];
    /* 0x9C */ Quat        unk9C;
    /* 0xAC */ Vec3f       unkAC;
    /* 0xB8 */ u8          padB8[0x10];
    /* 0xC8 */ Holder     *unkC8;
    /* 0xCC */ void       *unkCC;
    /* 0xD0 */ void       *unkD0;
    /* 0xD4 */ void       *unkD4;
    /* 0xD8 */ UnkD8      *unkD8;
    /* 0xDC */ void       *unkDC;
    /* 0xE0 */ void       *unkE0;
    /* 0xE4 */ s32         unkE4;
} Ent;

typedef Ent Node;

typedef struct Unk802903AC {
    /* 0x00 */ s16 unk00;
    /* 0x02 */ s16 unk02;
    /* 0x04 */ s16 unk04;
} Unk802903AC;

extern const f32 D_801071E4;
extern u8   D_801071E8[];
extern Quat D_801ED3D0;
extern Vec3 D_801ED3C4;
extern s8   D_801EFC80[];
extern u8   D_8028FBFB;
extern u8  *D_8029F9A4;
extern u8   D_802902D8[];
extern Unk802903AC *D_802903AC;
extern Node D_80269F70;
extern Node D_8026A148;
extern Ent  D_8026A058;

extern void  func_80148C3C(Quat *dst, Quat *src);
extern void  func_801488C0(Quat *dst, Quat *a, Quat *b);
extern void *func_8013FCDC(s32 size, s32 count, u8 *tag);
extern void  func_8014AC1C(Spr *arg0, s32 arg1);
extern void  func_8014ACB4(Spr *arg0);
extern void  func_80141720(void *arg0);
extern f32   sqrtf(f32 arg0);

/* Forward declarations for functions defined in this file,
 * generated from the definitions so they cannot drift. */
void func_8015C350(Quat *arg0, f32 *arg1);
s32 func_8015C4C8(void);
void func_8015C580(SceneObj *arg0);
void func_8015C758(void);
void func_8015C7C4(Node *arg0);
void func_8015C840(Node *arg0);
void func_8015C924(Ent *arg0);
__inline void func_8015CA7C(SceneObj *arg0, s32 arg1);
void func_8015CB44(Ent *arg0);
void func_8015CC70(f32 *arg0, f32 *arg1);
void func_8015CD4C(f32 *arg0, f32 *arg1);

void func_8015C350(Quat *arg0, f32 *arg1) {
    Quat sp10;
    Quat sp20;
    s32 i;

    *arg0 = D_801ED3D0;
    for (i = 0; i < 3; i++) {
        if (arg1[D_801EFC80[i]] != 0.0f) {
            switch (D_801EFC80[i]) {
            case 0:
                sp10.x = D_801071E4;
                sp10.y = 0.0f;
                sp10.z = 0.0f;
                break;
            case 1:
                sp10.x = 0.0f;
                sp10.y = D_801071E4;
                sp10.z = 0.0f;
                break;
            case 2:
                sp10.x = 0.0f;
                sp10.y = 0.0f;
                sp10.z = D_801071E4;
                break;
            }
            sp10.w = arg1[D_801EFC80[i]];
            func_80148C3C(&sp20, &sp10);
            func_801488C0(arg0, arg0, &sp20);
        }
    }
}

s32 func_8015C4C8(void) {
    s16 var;

    if (D_8028FBFB == 0 && D_8029F9A4 == D_802902D8) {
        var = D_802903AC->unk04;
        if (var == 3 || var == 5) {
            return 1;
        }
        if (var == 11 || var == 12) {
            return 1;
        }
        if (var == 14 || var == 15) {
            return 1;
        }
        if (var == 16 || var == 43) {
            return 1;
        }
        if (var == 33) {
            return 1;
        }
    }
    return 0;
}

void func_8015C580(SceneObj *arg0) {
    s32 i;
    Spr *sp;

    if (arg0->unk28 > 0) {
        for (i = 0; i < arg0->unk28; i++) {
            sp = (Spr *)func_8013FCDC(0x38, 1, D_801071E8);
            sp->unk08 = arg0->unk2C[i].unk00;
            sp->unk0C = D_801ED3C4;
            if ((arg0->unk2C[i].unk16 & 8) == 0) {
                arg0->unk2C[i].unk16 |= 8;
                if (sp->unk08->unk0C == 0x10) {
                    arg0->unk2C[i].unk0E = arg0->unk2C[i].unk0E * 2;
                }
                if (sp->unk08->unk0E == 0x10) {
                    arg0->unk2C[i].unk10 = arg0->unk2C[i].unk10 * 2;
                }
            }
            sp->unk1F = 0xFF;
            sp->unk1E = 0xFF;
            sp->unk1D = 0xFF;
            sp->unk20 = 0x80;
            if (arg0->unk0D < 0xFF) {
                sp->unk21 = 1;
            } else {
                sp->unk21 = 0;
            }
            sp->unk22 = -sp->unk08->unk0C / 2;
            sp->unk23 = -sp->unk08->unk0E / 2;
            func_8014AC1C(sp, 0);
            arg0->unk2C[i].unk04 = sp;
        }
    }
    if (arg0->unk34 != 0) {
        func_8015C580(arg0->unk34);
    }
    if (arg0->unk38 != 0) {
        func_8015C580(arg0->unk38);
    }
}

void func_8015C758(void) {
    D_8026A148.unkE4 = 0;
    D_8026A148.unk00 = D_8026A148.unk04 = &D_8026A148;
    D_8026A058.unkE4 = 0;
    D_8026A058.unk08 = D_8026A058.unk0C = &D_8026A058;
    D_80269F70.unkE4 = 0;
    D_80269F70.unk10 = D_80269F70.unk14 = &D_80269F70;
    D_80269F70.unk18 = 0.0f;
}

void func_8015C7C4(Node *arg0) {
    Node *p;

    if (D_80269F70.unkE4 != 0) {
        for (p = &D_80269F70; p != D_80269F70.unk14; p = p->unk10) {
            if (arg0->unk18 < p->unk18) {
                break;
            }
        }
    } else {
        p = &D_80269F70;
    }
    D_80269F70.unkE4 += 1;
    arg0->unk10 = p;
    arg0->unk14 = p->unk14;
    p->unk14->unk10 = arg0;
    p->unk14 = arg0;
}

void func_8015C840(Node *arg0) {
    Node *p;
    Node *q;
    SceneObj *o;

    p = D_8026A148.unk00;
    if (arg0->unk00 == 0) {
        if ((arg0->unk28 & 4) == 0) {
            q = D_8026A058.unk08;
            D_8026A058.unkE4 += 1;
            arg0->unk08 = q;
            arg0->unk0C = q->unk0C;
            q->unk0C->unk08 = arg0;
            q->unk0C = arg0;
        }
        if (arg0->unkC8 != 0) {
            o = arg0->unkC8->unk0C;
            if ((o->unk32 & 2) != 0) {
                p = &D_8026A148;
            }
            if (o != 0) {
                func_8015C580(o);
            }
        }
        D_8026A148.unkE4 += 1;
        arg0->unk00 = p;
        arg0->unk04 = p->unk04;
        p->unk04->unk00 = arg0;
        p->unk04 = arg0;
    }
}

/* ------------------------------------------------------------------------
 * The rest of run 27's object, vram 0x8015C924-0x80162BD8.  These 30
 * functions were in asm/main1d until this carve; the segment now covers the
 * whole object its header always claimed.  Written by hand rather than by
 * splat, which never rewrites an existing .c -- a missing pragma here is a
 * silently dropped function, not a build error.
 * ------------------------------------------------------------------------ */
/* Recompute the actor's bounding radius from its collision spheres: the
 * farthest reach of any sphere, measured from the actor for spheres flagged
 * 0x10 (which are in world space) and from the origin for the rest.
 *
 * The subtraction goes through pointers to the two vectors, which is what the
 * ROM's operand order says: `&spheres[i].pos` is pointer arithmetic, so the
 * scaled index comes first in the address add (addu $v0,$s1,$v0), where a
 * plain spheres[i].pos.y puts the base first as the flag test above does. */
#define VEC3F_SUB(d, a, b) \
    ((d)->x = (a)->x - (b)->x, (d)->y = (a)->y - (b)->y, (d)->z = (a)->z - (b)->z)

void func_8015C924(Ent *arg0) {
    Vec3f d;
    f32 max;
    f32 r;
    s32 i;

    max = 0.0f;
    for (i = 0; i < arg0->unkD8->unk18B; i++) {
        if (arg0->unkD8->unk58[i].unk22 & 0x10) {
            VEC3F_SUB(&d, &arg0->unk34, &arg0->unkD8->unk58[i].unk00);
            r = sqrtf(d.x * d.x + d.y * d.y + d.z * d.z);
        } else {
            r = sqrtf(arg0->unkD8->unk58[i].unk00.x * arg0->unkD8->unk58[i].unk00.x +
                      arg0->unkD8->unk58[i].unk00.y * arg0->unkD8->unk58[i].unk00.y +
                      arg0->unkD8->unk58[i].unk00.z * arg0->unkD8->unk58[i].unk00.z);
        }
        r += arg0->unkD8->unk58[i].unk18;
        if (max < r) {
            max = r;
        }
    }
    arg0->unk30 = max;
}

/* Unlink every sprite of a model tree from the draw list, and with arg1 set
 * free them too.  `__inline` without `static`: the ROM has this out of line
 * here and also open-coded once in func_8015CB44, with the arg1 test folded
 * away and the two recursive calls left as calls. */
__inline void func_8015CA7C(SceneObj *arg0, s32 arg1) {
    s32 i;

    if (arg0->unk2C != 0) {
        for (i = 0; i < arg0->unk28; i++) {
            if (arg0->unk2C[i].unk04 != 0) {
                func_8014ACB4(arg0->unk2C[i].unk04);
            }
            if (arg1 != 0) {
                func_80141720(&arg0->unk2C[i].unk04);
            }
        }
    }
    if (arg0->unk34 != 0) {
        func_8015CA7C(arg0->unk34, arg1);
    }
    if (arg0->unk38 != 0) {
        func_8015CA7C(arg0->unk38, arg1);
    }
}

/* Take an actor off the two lists func_8015C840 put it on and unlink its
 * model's sprites.  The counts are the sentinels' own unkE4, addressed as
 * members (one `la` and two uses at 0($v1)). */
void func_8015CB44(Ent *arg0) {
    if (arg0->unk00 != 0) {
        arg0->unk04->unk00 = arg0->unk00;
        arg0->unk00->unk04 = arg0->unk04;
        D_8026A148.unkE4 -= 1;
        arg0->unk00 = 0;
    }
    if (arg0->unk08 != 0) {
        arg0->unk0C->unk08 = arg0->unk08;
        arg0->unk08->unk0C = arg0->unk0C;
        D_8026A058.unkE4 -= 1;
        arg0->unk08 = 0;
    }
    if (arg0->unkC8 != 0) {
        if (arg0->unkC8->unk0C != 0) {
            func_8015CA7C(arg0->unkC8->unk0C, 0);
        }
    }
}

/* Add arg1 to arg0 where they oppose; otherwise take, per axis, whichever is
 * larger in arg1's direction.  The vectors are indexed as arrays: the ROM's
 * loop bound is a signed `slt` on the walking pointer, which is what loop.c
 * leaves of an `s32 i < 3` once the counter is eliminated. */
void func_8015CC70(f32 *arg0, f32 *arg1) {
    s32 i;

    if (arg0[0] * arg1[0] + arg0[1] * arg1[1] + arg0[2] * arg1[2] < 0.0f) {
        arg0[0] += arg1[0];
        arg0[1] += arg1[1];
        arg0[2] += arg1[2];
    } else {
        for (i = 0; i < 3; i++) {
            if ((0.0f < arg1[i] && arg0[i] < arg1[i]) || (arg1[i] < 0.0f && arg1[i] < arg0[i])) {
                arg0[i] = arg1[i];
            }
        }
    }
}

/* The counterpart: subtract arg1 from arg0, cancelling any axis on which
 * arg0 already runs past arg1 in arg1's direction. */
void func_8015CD4C(f32 *arg0, f32 *arg1) {
    s32 i;

    if (arg0[0] * arg1[0] + arg0[1] * arg1[1] + arg0[2] * arg1[2] < 0.0f) {
        arg0[0] -= arg1[0];
        arg0[1] -= arg1[1];
        arg0[2] -= arg1[2];
    } else {
        for (i = 0; i < 3; i++) {
            if ((0.0f < arg1[i] && arg0[i] < arg1[i]) || (arg1[i] < 0.0f && arg1[i] < arg0[i])) {
                arg0[i] = 0.0f;
            } else {
                arg0[i] -= arg1[i];
            }
        }
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8015C350/func_8015CE38.s")
#pragma GLOBAL_ASM("asm/nonmatchings/code_8015C350/func_8015D020.s")
#pragma GLOBAL_ASM("asm/nonmatchings/code_8015C350/func_8015E0A0.s")
#pragma GLOBAL_ASM("asm/nonmatchings/code_8015C350/func_8015EE6C.s")
#pragma GLOBAL_ASM("asm/nonmatchings/code_8015C350/func_8015F098.s")
#pragma GLOBAL_ASM("asm/nonmatchings/code_8015C350/func_8015F910.s")
#pragma GLOBAL_ASM("asm/nonmatchings/code_8015C350/func_80160228.s")
#pragma GLOBAL_ASM("asm/nonmatchings/code_8015C350/func_8016049C.s")
#pragma GLOBAL_ASM("asm/nonmatchings/code_8015C350/func_80160610.s")
#pragma GLOBAL_ASM("asm/nonmatchings/code_8015C350/func_80160728.s")
#pragma GLOBAL_ASM("asm/nonmatchings/code_8015C350/func_80160830.s")
#pragma GLOBAL_ASM("asm/nonmatchings/code_8015C350/func_80160920.s")
#pragma GLOBAL_ASM("asm/nonmatchings/code_8015C350/func_80160B6C.s")
#pragma GLOBAL_ASM("asm/nonmatchings/code_8015C350/func_80160CC4.s")
#pragma GLOBAL_ASM("asm/nonmatchings/code_8015C350/func_80160E00.s")
#pragma GLOBAL_ASM("asm/nonmatchings/code_8015C350/func_80160E80.s")
#pragma GLOBAL_ASM("asm/nonmatchings/code_8015C350/func_80160EFC.s")
#pragma GLOBAL_ASM("asm/nonmatchings/code_8015C350/func_8016225C.s")
#pragma GLOBAL_ASM("asm/nonmatchings/code_8015C350/func_801625F0.s")
#pragma GLOBAL_ASM("asm/nonmatchings/code_8015C350/func_80162694.s")
#pragma GLOBAL_ASM("asm/nonmatchings/code_8015C350/func_801626EC.s")
#pragma GLOBAL_ASM("asm/nonmatchings/code_8015C350/func_801627AC.s")
#pragma GLOBAL_ASM("asm/nonmatchings/code_8015C350/func_801628F4.s")
#pragma GLOBAL_ASM("asm/nonmatchings/code_8015C350/func_80162A38.s")
#pragma GLOBAL_ASM("asm/nonmatchings/code_8015C350/func_80162B60.s")
