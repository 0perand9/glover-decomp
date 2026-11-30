/*
 * code_801B4010 -- vram 0x801B4010-0x801B6370, 12 functions, 9056 bytes.
 *
 * Object 11 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 47, ROM 0xCAC0..0xCCC0
 * (vram 0x8010BAC0..0x8010BCC0).  notes/TU_MAP.md's stamp oracle says a
 * file's literals begin at its "$Revision:" pair + 0x24, and
 * 0x8010BAE4 is referenced by func_801B4078 -- the first
 * rodata-referencing function of this text range.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.
 *
 * LOWER SEAM 0x801B4010.  FLUSH, AND THE ONE BET IN THIS CARVE. See the note below.
 *
 * UPPER SEAM 0x801B6370.  FILL -- 12 bytes at 0x801B6364.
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
 * STATE: notes/code_801B4010_NOTES.md.  Eleven of the twelve functions are
 * C; func_801B4078 is still assembly, with its byte-exact body waiting for a
 * ruling in notes/nearmiss/.
 */
/*
 * THE ONE BET IN THIS CARVE -- 0x801B4010 vs 0x801B4030.
 *
 * Run 46's last referencing function is func_801B3EF4 and run 47's first is
 * func_801B4078, which is 8 mod 16 and so cannot be an object start.  The
 * 16-byte-aligned function starts in the window are exactly two,
 * func_801B4010 and func_801B4030, and there is no fill at either: both are
 * flush.  check_boundaries.py reports SLOT for 0x801B4010.
 *
 * 0x801B4010 is chosen on the structure of the two functions.  They are the
 * init and the insert of one doubly-linked registry: func_801B4010 zeroes the
 * count at D_8029928C and points both D_80299250 and D_80299254 at the
 * sentinel, func_801B4030 increments that count and links a node in.  The
 * same init/insert pair opens object 1 of this very carve -- func_8018A9D0
 * (init of D_8029924C, setting D_80299244 and D_80299248) followed
 * immediately by func_8018A9F8 (insert) -- at the head of the object, and
 * that object's head is record-proved by "@streamb".  Below the window,
 * func_801B3EF4 is called only from 0x801AECB4, 0x801AED4C, 0x801AFB30 and
 * 0x801AFB68, every one of them inside code_801AE510, so the cut cannot go
 * any lower.
 *
 * WHAT WAS TRIED AND DID NOT SETTLE IT.  D_8029928C is referenced by both
 * candidates and by func_8011CD50 outside; D_80299250 by func_801B4030 and
 * three functions higher in code_801B4010, but also by func_801AC2F4 and
 * func_801ACDFC in code_801A8E30 and by two functions outside main1f.  Those
 * are .bss globals, so crossing an object seam proves nothing about it --
 * unlike a rodata literal.  The member-vs-scalar codegen oracle that settled
 * code_8014A5C0 cannot speak here either: func_801B4030 reaches D_80299250
 * both as -0x3C($v1) off a D_8029928C base and as a bare %lo, and for a
 * member at offset 0 those two spellings assemble to identical bytes.
 * func_801B4010's five callers are all in the `main` subsegment, so it is
 * non-static either way.
 *
 * WHY THE BET IS CHEAP.  Neither func_801B4010 nor func_801B4030 references
 * any rodata, so whichever way it falls the rodata ownership of both objects
 * is unchanged and no other function's spelling is affected.  The cost of
 * being wrong is one 0x20-byte function sitting in the wrong file.  If a
 * contradiction ever shows up in code_801AE510 or code_801B4010, come here
 * first.
 */

#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

/* An axis-aligned box, min corner plus extents: src/code_80147000.c's type
 * (private there), the one func_80148FA8 tests a point against. */
typedef struct Box {
    /* 0x00 */ Vec3f pos;
    /* 0x0C */ Vec3f size;
} Box;

/* This object's registry. Note the layout differs from the one
 * src/code_8018A9D0.c owns even though both Lists are 0x40 bytes with the
 * count at sentinel+0x3C: there the node's links are at +0x34/+0x38, here they
 * are at +0x00/+0x04. They are separate record types in separate modules. */
typedef struct NodeJ {
    /* 0x00 */ struct NodeJ *prev;
    /* 0x04 */ struct NodeJ *next;
    /* 0x08 */ Actor *unk08;    /* moved with the surface (func_801B4D90) */
    /* 0x0C */ Box box;         /* func_801B5F74 hands it to func_80148FA8 */
    /* 0x24 */ Vec3f unk24;     /* its current, added to what floats in it */
    /* 0x30 */ f32 unk30;       /* the height of the surface inside the box */
    /* 0x34 */ f32 unk34;       /* the height it is moving to */
    /* 0x38 */ s16 id;
    /* 0x3A */ s16 unk3A;
} NodeJ;

typedef struct ListJ {
    /* 0x00 */ NodeJ sentinel;
    /* 0x3C */ s32 count;
} ListJ;

extern ListJ D_80299250;

/* The 0x90-byte particle func_8013FCDC hands out under the name "Footprint",
 * which func_801A6844 fills in and func_801A69F8 links into the list at
 * D_8029F170 (src/code_801A6820.c walks the same records as NodeI/ObjL). */
typedef struct Ptcl {
    /* 0x00 */ u8 unk00[0xC];
    /* 0x0C */ s32 unk0C;
    /* 0x10 */ u8 unk10[0x1C];
    /* 0x2C */ u8 unk2C;
    /* 0x2D */ u8 unk2D;
    /* 0x2E */ u8 unk2E;
    /* 0x2F */ u8 unk2F;
    /* 0x30 */ u8 unk30;
    /* 0x31 */ u8 unk31[0x7];
    /* 0x38 */ f32 unk38;
    /* 0x3C */ u8 unk3C[0x4E];
    /* 0x8A */ u8 unk8A;
    /* 0x8B */ u8 unk8B[0x5];
} Ptcl; /* 0x90 */

typedef struct ActShad {
    /* 0x00 */ f32 unk00;
} Shad;

typedef struct ActBeh {
    /* 0x00 */ f32 unk00;
    /* 0x04 */ u8 unk04[0x28];
    /* 0x2C */ f32 unk2C;
} Beh;

typedef struct ActStats {
    /* 0x00 */ u8 unk00[0x4];
    /* 0x04 */ s16 unk04;
    /* 0x06 */ u8 unk06[0x3];
    /* 0x09 */ u8 unk09;        /* where the actor is against the surface, 1..4 (func_801B4078) */
    /* 0x0A */ u8 unk0A;        /* it has been under one */
} Stats;

typedef struct ActCol {
    /* 0x000 */ Vec3f *unk000[4];   /* the planes it rests on (func_801B33A0, src/code_801AE510.c) */
    /* 0x010 */ u8 unk010[0x168];
    /* 0x178 */ void *unk178;
    /* 0x17C */ u8 unk17C[0xC];
    /* 0x188 */ u8 unk188;
} Col;

/* What Actor.unkC8->unk0C points at: src/code_801425D0.c's Mdl, the deforming
 * mesh func_80144F0C and func_80144AF8 work on. */
typedef struct Mesh {
    /* 0x00 */ s16 count;
} Mesh;

typedef struct Mdl {
    /* 0x00 */ s32 unk00;       /* the frame func_801B4BBC last deformed it on */
    /* 0x04 */ u8 unk04[0x10];
    /* 0x14 */ Mesh *unk14;
    /* 0x18 */ u8 unk18[0x1A];
    /* 0x32 */ u16 unk32;
} Mdl;

typedef struct ActSkel {
    /* 0x00 */ u8 unk00[0xC];
    /* 0x0C */ Mdl *unk0C;
} Skel;

/* One of the 0x78-byte records Actor.unkE0 points at ("Obj_Planes",
 * src/code_80182090.c's PolyInfo). */
typedef struct Poly {
    /* 0x00 */ u8 unk00[0x10];
    /* 0x10 */ f32 unk10[21];   /* opens with its three corners, x y z each */
    /* 0x64 */ u8 unk64[0x10];
    /* 0x74 */ u8 unk74;
    /* 0x75 */ u8 unk75[0x3];
} Poly;

/* The actor list at 0x8026A148: a sentinel actor with the count behind it
 * (func_8015C758 in src/code_8015C350.c sets unk00 = unk04 = &sentinel and
 * zeroes +0xE4). */
typedef struct ActList {
    /* 0x00 */ Actor sentinel;
    /* 0xE4 */ s32 count;
} ActList;

/* A node of the registry at 0x802904D0 (src/code_80179810.c's NodeS and Obj:
 * the count comes first there, the sentinel at +4), which carries an actor at
 * +0x80. */
typedef struct NodeS {
    /* 0x00 */ struct NodeS *prev;
    /* 0x04 */ struct NodeS *next;
    /* 0x08 */ u8 unk08[0xC];
    /* 0x14 */ u32 unk14;
    /* 0x18 */ u8 unk18[0x44];
    /* 0x5C */ f32 unk5C;
    /* 0x60 */ u8 unk60[0x4];
    /* 0x64 */ f32 unk64;
    /* 0x68 */ f32 unk68;
    /* 0x6C */ u8 unk6C[0x14];
    /* 0x80 */ Actor actor;
} NodeS;

typedef struct ListS {
    /* 0x00 */ s32 count;
    /* 0x04 */ NodeS sentinel;
} ListS;

/* One of the 120 records at 0x802A2000, 0x120 bytes each, which open with an
 * actor (src/code_801425D0.c walks the same table as `Obj`, live flag at
 * +0xE4). */
typedef struct Obj120 {
    /* 0x000 */ Actor actor;
    /* 0x0E4 */ u8 unkE4;       /* in use */
    /* 0x0E5 */ u8 unkE5;       /* kind */
    /* 0x0E6 */ u8 unkE6[0x3A];
} Obj120;

/* What func_801B66D4 returns. */
typedef struct Pcl {
    /* 0x000 */ u8 unk000[0x110];
    /* 0x110 */ u8 unk110;
} Pcl;

/* The fog the display lists are built with (src/code_80188F90.c and four
 * other files have the same record under the same name), and the level's own
 * at 0x8028D7E0 in the same layout. */
typedef struct Fog {
    /* 0x00 */ u8 r;
    /* 0x01 */ u8 g;
    /* 0x02 */ u8 b;
    /* 0x03 */ u8 enable;
    /* 0x04 */ s16 min;
    /* 0x06 */ s16 max;
} Fog;

/* The two ambient colours at 0x802991A0 (src/code_80188F90.c's Ambient). */
typedef struct Ambient {
    /* 0x00 */ u8 col[3];
    /* 0x03 */ s8 pad1;
    /* 0x04 */ u8 colc[3];
    /* 0x07 */ s8 pad2;
} Ambient;

/* A node of the list at 0x802991A8 (src/code_80188F90.c's Node: a scrolling
 * texture, uv step at +0x44 and its resting value at +0x4C). */
typedef struct NodeU {
    /* 0x00 */ struct NodeU *next;
    /* 0x04 */ struct NodeU *prev;
    /* 0x08 */ u8 unk08[0x3C];
    /* 0x44 */ f32 duv[2];
    /* 0x4C */ f32 unk4C[2];
} NodeU;

/* The HUD list at 0x8028F350 (src/code_8014A5C0.c's ListC: a 0x70-byte
 * sentinel and the count behind it). */
typedef struct ObjC {
    /* 0x00 */ struct ObjC *next;
    /* 0x04 */ u8 unk04[0x6B];
    /* 0x6F */ u8 unk6F;
} ObjC;

typedef struct ListC {
    /* 0x00 */ ObjC head;
    /* 0x70 */ s32 count;
} ListC;

/* The music player's song (src/code_801779C0.c's Song). */
typedef struct Song {
    /* 0x00 */ u8 *data;
    /* 0x04 */ s32 handle;
} Song;

extern Fog D_801ED400;
extern Fog D_8028D7E0;
extern u8 D_801ED427;
extern u16 D_801F1B10;
extern s32 D_801F1B14;
extern ListC D_8028F350;
extern Song D_80290420;
extern s32 D_80297BEC;
extern Vec3f D_801EC7B0;
extern Vec3f D_801EC7BC;
extern Ambient D_802991A0;
extern NodeU D_802991A8;
extern u8 D_802988B8;
extern u8 D_802988B9;
extern u8 D_802988BA;
extern s32 D_8029FA70;
extern ActList D_8026A148;
extern Obj120 D_802A2000[120];
extern Actor *D_802900F0;
extern s32 D_801F1B04;
extern f32 D_801F1B08;
extern Vec3f D_801ED3C4;
extern Actor *D_80269F40[];
extern ListS D_802904D0;
extern Actor D_802902D8;
extern Actor D_8029F978;
extern f32 D_801F1B00;
extern Quat D_801ED3E0;
extern s32 D_80297BF0;
extern s32 D_8029790C;
extern f32 D_801EC7A0;

#define MAX(a, b) ((a) > (b) ? (a) : (b))
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#define ABS(x) ((x) > 0.0f ? (x) : -(x))

f32 sqrtf(f32 x);
s32 func_80148F10(Box *b, Vec3f *p);
s32 func_80148FA8(Box *b, Vec3f *p, f32 extra);
void func_80144AF8(Actor *a, f32 sx, f32 sz);
void func_80144F0C(Mdl *m);
void func_80167604(s32 arg0);
void func_801A6844(Ptcl *p, Vec3f *pos, Vec3f *vel, f32 arg3, f32 arg4, s32 arg5, s32 arg6, s16 arg7);
void func_801A69F8(Ptcl *p);
void func_801B33A0(Actor *a, Vec3f **best, s32 *bestIdx);
void func_801B4078(NodeJ *n, Actor *a, s32 arg2);
void func_801B48DC(f32 y, Actor *a, Vec3f *dir, s16 flag);
void func_801B52BC(f32 x, f32 y, f32 z, f32 arg3, s32 count, Vec3f *dir, s32 arg6, s16 arg7);
void func_801B5490(void);
Pcl *func_801B66D4(s32 arg0, Vec3f *arg1, Vec3f *arg2, s32 arg3, s32 arg4);
void func_801B6A78(Obj120 *e);
void func_801B7494(Vec3f *pos, s32 arg1, f32 arg2);
void func_801BB1DC(void);
void func_801C0C70(s32 arg0, s32 arg1);
void func_801C0E3C(s32 arg0, s32 arg1);
void func_801B614C(Vec3f *pos, Vec3f *vel, void *arg2, f32 y, f32 speed, Quat *q);

void func_801B4010(void) {
    D_80299250.count = 0;
    D_80299250.sentinel.next = &D_80299250.sentinel;
    D_80299250.sentinel.prev = &D_80299250.sentinel;
}

/* Appends at the tail. This is the second of the two functions the object's
 * lower seam sits between -- see the bet note at the top of the file; it is
 * the pair (init, insert) being one registry's that makes 0x801B4010 rather
 * than 0x801B4030 the object start. */
void func_801B4030(NodeJ *n) {
    if (n->prev == NULL) {
        D_80299250.count++;
        n->next = &D_80299250.sentinel;
        n->prev = D_80299250.sentinel.prev;
        D_80299250.sentinel.prev->next = n;
        D_80299250.sentinel.prev = n;
    }
}

/* THIS OBJECT NOW OWNS ITS .rodata RUN -- rcsid run 47, ROM 0xCAC0..0xCCC0,
 * declared as a ".rodata, code_801B4010" subsegment in glover.yaml.  So a
 * function here writes its floating constants as ORDINARY C LITERALS and
 * fixup_asm appends them to that function's pool in first-use order with no
 * alignment, which is what the period assembler did; never as an extern,
 * which would make the constant a MEM instead of a CONST_DOUBLE and move it
 * to a different callee-saved FP register.  notes/MAIN1F_CARVE.md, "Carving
 * the rodata runs", has the mechanism.
 *
 * The pragma below carries the unreferenced 0x24-byte "$Revision:" pair at the
 * head of the run.  Nothing points at it, so rodata migration cannot place it
 * and splat drops it wherever its own ordering falls; it has to lead the
 * file's rodata by hand or every literal in the run lands 0x24 bytes early.
 * Every standalone D_* pragma in this file is an unreferenced or shared pool
 * entry, and they are listed ASCENDING BY RODATA ADDRESS along with the
 * function pragmas -- inside an owned block the order of the units in this .c
 * is the order of the bytes. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_801B4010/D_8010BAC0.s")

/* What a surface does to an actor inside its box. Still assembly: the body in
 * notes/nearmiss/func_801B4078_535of535_NEEDS_RULING.c is byte-exact through
 * a linked build, but only with one statement the ROM requires in kind and
 * does not identify; the same body without it is 531/535. */
#pragma GLOBAL_ASM("asm/nonmatchings/code_801B4010/func_801B4078.s")

/* Empty, and nothing calls it: two words at 0x801B48D4 between func_801B4078
 * and func_801B48DC. A stub whose body was compiled out, by the look of it;
 * what it was for the ROM does not say. */
void func_801B48D4(void) {
}

/* The splash an actor makes crossing the surface at height y (func_801B5F74
 * calls it on the frame an edge of the actor passes through): "Footprint"
 * particles from func_801B52BC at the actor's x and z, sized by its speed
 * unk68 clamped to 1..5, a sound for all but type 4 when that is 2 or more,
 * and func_801B7494 when it is 3 or more. An actor whose unkCC says -1 makes
 * none. A type-3 actor's size is half its speed; any other's is scaled by
 * unkD0's first float, at most 10, over 15.
 *
 * What the ROM decided:
 *  - ABS is the macro, with the whole expression as its argument
 *    (src/code_80155B90.c has the same one): the ROM tests `0 < v` and
 *    negates in the slot of a bc1fl (0x801B4968, 0x801B4A3C). `v = ABS(v)`
 *    as a second statement is six words longer;
 *  - the first arm passes the clamped value without storing it, so the test
 *    at the foot sees the unclamped one there ($f0 into $a3 at 0x801B49E4,
 *    $f20 untouched) and the clamped one from the second arm;
 *  - `t` is not `w`: with one variable for both, five words differ. And the
 *    MIN is a statement of its own: written inside ABS's argument it is
 *    expanded twice (221 words);
 *  - pos is stored x, z, y: the ROM loads z ahead of the store of y
 *    (0x801B4930); x, y, z puts three words elsewhere;
 *  - `v + 0.0f`: the ROM adds a zero it has just built (mtc1 $zero,$f0;
 *    add.s $f2,$f20,$f0 at 0x801B4B60) and cc1 may not fold that away for a
 *    float. Without it the function is two words short. A tuning constant
 *    that was 0 in the shipped build is the likely source;
 *  - the foot is two nested ifs: `flag && v >= 3.0f` is two words longer. */
void func_801B48DC(f32 y, Actor *a, Vec3f *dir, s16 flag) {
    Vec3f pos;
    f32 v;
    f32 w;
    f32 t;

    if (a->unkCC != NULL && a->unkCC->unk00 == -1.0f) {
        return;
    }
    pos.x = a->unk34.x;
    pos.z = a->unk34.z;
    pos.y = y;
    if (a->unk20 == 3) {
        if (flag) {
            v = ABS(a->unk68 / 2.0f);
            func_801B52BC(pos.x, pos.y, pos.z, MIN(MAX(v, 1.0f), 5.0f), 1, dir, D_80297BF0, 0x400);
        }
    } else if (flag) {
        t = MIN(10.0f, a->unkD0->unk00);
        v = ABS(a->unk68 * t / 15.0f);
        v = MIN(MAX(v, 1.0f), 5.0f);
        w = v * 20.0f;
        func_801B52BC(pos.x, pos.y, pos.z, v, 1, dir, D_80297BF0, 0x400);
        if (a->unk20 != 4 && w >= 40.0f) {
            func_80178134(a->unk58.y > 0.0f ? 3 : 2, &a->unk34, w, 0x80);
        }
    }
    if (flag) {
        if (v >= 3.0f) {
            func_801B7494(&pos, MIN(v + 0.0f, 5.0f), v);
        }
    }
}

/* Once a frame (src/code_80139D70.c calls it): every actor of the list at
 * 0x8026A148 standing on a type-12 plane has its unk26 eased toward 0x50 by
 * a factor of 2.5; every deforming mesh (Mdl flag 0x20), in that list and in
 * the table D_80269F40, is advanced with func_80144F0C; and each registry
 * node with flag 0x200 and unk68 at rest pushes its own mesh back with
 * func_80144AF8, once per frame (the Mdl's first word is the frame stamp).
 *
 * The 2.5 is a double at 0x8010BBAC, 4 mod 8, straddling what spimdisasm
 * reads as func_801B48DC's last "double" (see symbol_addrs.txt). */
void func_801B4BBC(void) {
    Actor *a;
    NodeS *o;
    s32 i;

    for (a = D_8026A148.sentinel.unk00; a != &D_8026A148.sentinel; a = a->unk00) {
        if (a->unkE0 != NULL && ((Poly *)a->unkE0)->unk74 == 12) {
            a->unk26 = a->unk26 - (a->unk26 - 0x50) / 2.5;
        }
        if (a->unkC8->unk0C->unk32 & 0x20) {
            func_80144F0C(a->unkC8->unk0C);
        }
    }
    for (i = 0; i < D_801EC860; i++) {
        a = D_80269F40[i];
        if (a->unkC8->unk0C->unk32 & 0x20) {
            func_80144F0C(a->unkC8->unk0C);
        }
    }
    for (o = D_802904D0.sentinel.prev; o != &D_802904D0.sentinel; o = o->prev) {
        if ((o->unk14 & 0x200) && o->unk68 == 0.0f) {
            if (D_802004E0 < 12 || o->actor.unkC8->unk0C->unk00 < D_802004E0) {
                func_80144AF8(&o->actor, -o->unk64, -o->unk5C);
                o->actor.unkC8->unk0C->unk00 = D_802004E0;
            }
        }
    }
}

/* The per-frame pass over the water (src/code_80139D70.c calls it): runs the
 * emitter (func_801BB1DC) and func_801B5490, then
 *  - every actor of the list at 0x8026A148 with planes and a period unk23
 *    throws, every unk23 frames, one particle from a random corner of a
 *    random plane, pushed out from the eye at 0x8028F8E0 by D_801F1B08;
 *    and every actor's "wet" flag (stats unk09, which func_801B5F74 reads
 *    back) is cleared, D_802900F0's too;
 *  - every surface of the registry moves its level toward unk34 by a quarter
 *    of the difference, at most 1 a frame, keeps its box 25 either side of
 *    it and carries unk08 along; is tested against every listed actor that
 *    has flag 0x200010 and not 0x10000 (func_801B5F74); and against each of
 *    the 120 records at 0x802A2000 that is in use and not of kind 0 or 0x15:
 *    kind 0xD is flagged (unk24 = 1) when it sinks through and always gets
 *    func_801B4078; any other gets the splash and func_801B6A78 on the frame
 *    it crosses, kind 0x10 silently, and kind 0x14 func_801B6A78 for as long
 *    as it is above the level.
 *
 * What the ROM decided:
 *  - the random plane index is not a function-scope variable: the ROM keeps
 *    it in $s0 across the second call while the actor is in $s1, which is
 *    local-alloc handing a block-local value the first callee-saved register
 *    before global-alloc sees the actor. Assigned to the `i` the last loop
 *    counts with, the actor takes $s0 (274/331);
 *  - a corner is reached through the flat float array the plane record has
 *    in src/code_80155B90.c (`f32 unk10[21]`): j * 12 is added to the
 *    record's address and the 0x10 rides on the loads. As `Vec3f unk10[3]`
 *    indexed [j] the 0x10 is folded into the index (323/331);
 *  - the two splash calls are written out in each arm, as in func_801B5F74,
 *    and differ only in the last argument: the ROM has one `jal` reached
 *    with $a3 = 0 or 1 from four places;
 *  - `e->actor.unk34.y > n->unk30`, that way round (0x801B5178 loads the
 *    record's y first);
 *  - the table's in-use byte is read off the table itself and everything
 *    else through `e`: the ROM has `lbu D_802A20E4($s1)` with the index
 *    scaled into $s1, then forms `e` in $s0. With `e` formed first the
 *    function is two words short; and the two guards are `continue`s, where
 *    one nested `if` over `!= 0 && != 0x15` tests them with and/beqz
 *    (327/331). */
void func_801B4D90(void) {
    Vec3f pos;
    Vec3f dir;
    Actor *a;
    NodeJ *n;
    Obj120 *e;
    Pcl *p;
    f32 d;
    s32 i;

    func_801BB1DC();
    func_801B5490();
    if (D_802004E0 == 0) {
        return;
    }
    for (a = D_8026A148.sentinel.unk00; a != &D_8026A148.sentinel; a = a->unk00) {
        if (a->unkE0 != NULL && a->unk23 != 0 && D_802004E0 % a->unk23 == 0) {
            /* Through a pointer, and that is the ROM's: the three loads are
             * absolute (lui/lwc1 at 0x801B4EA0, 0x801B4ED4, 0x801B4EE4)
             * inside a loop that has calls in it. The direct members give
             * 0/4/8 off one register hoisted out of the loop (330 words).
             * Same reading, and the same spelling, as func_8014CF98's site
             * in src/code_8014A5C0.c; a block-local pointer cannot be told
             * from a macro or an inline taking `Vec3f *`. */
            Vec3f *eye = &D_8028F8E0.unk34;

            pos = *(Vec3f *)&((Poly *)a->unkE0)[func_80147000(a->unkC8->unk0C->unk14->count)].unk10[func_80147000(3) * 3];
            dir.x = pos.x - eye->x;
            dir.y = pos.y - eye->y;
            dir.z = pos.z - eye->z;
            func_80149568(&dir);
            func_80148D0C(&pos, &dir, D_801F1B08);
            p = func_801B66D4(D_801F1B04, &pos, &D_801ED3C4, 0, 0);
            if (p != NULL) {
                p->unk110 = 0;
            }
        }
        if (a->unkD4 != NULL) {
            a->unkD4->unk09 = 0;
        }
    }
    if (D_802900F0 != NULL) {
        D_802900F0->unkD4->unk09 = 0;
    }
    for (n = D_80299250.sentinel.prev; n != &D_80299250.sentinel; n = n->prev) {
        if (n->unk30 != n->unk34) {
            d = (n->unk30 - n->unk34) / 4.0f;
            d = MIN(MAX(d, -1.0f), 1.0f);
            n->unk30 = n->unk30 - d;
            if (n->unk30 - 25.0f < n->box.pos.y) {
                n->box.pos.y = n->unk30 - 25.0f;
            }
            n->box.size.y = n->unk30 + 25.0f - n->box.pos.y;
            if (n->unk08 != NULL) {
                n->unk08->unk34.y -= d;
            }
        }
        for (a = D_8026A148.sentinel.unk00; a != &D_8026A148.sentinel; a = a->unk00) {
            if (!(a->unk28 & 0x10000) && (a->unk28 & 0x200010)) {
                func_801B5F74(a, n, 1);
            }
        }
        for (i = 0; i < 120; i++) {
            if (D_802A2000[i].unkE4 == 0) {
                continue;
            }
            e = &D_802A2000[i];
            if (e->unkE5 == 0 || e->unkE5 == 0x15) {
                continue;
            }
            if (func_80148F10(&n->box, &e->actor.unk34)) {
                if (e->unkE5 == 0xD) {
                    if ((e->actor.unk28 & 0x200080) == 0x200080 && n->unk30 <= e->actor.unk34.y + e->actor.unk30 && e->actor.unk40.y + e->actor.unk30 < n->unk30) {
                        e->actor.unk24 = 1;
                    }
                    func_801B4078(n, &e->actor, 0);
                } else {
                    if (e->unkE5 == 0x14 && e->actor.unk34.y > n->unk30) {
                        func_801B6A78(e);
                    }
                    if (n->unk30 <= e->actor.unk34.y + e->actor.unk30 && e->actor.unk40.y + e->actor.unk30 < n->unk30) {
                        if (e->unkE5 == 0x10) {
                            func_801B48DC(n->unk30, &e->actor, NULL, 0);
                        } else {
                            func_801B48DC(n->unk30, &e->actor, NULL, 1);
                        }
                        func_801B6A78(e);
                    } else if (e->actor.unk34.y - e->actor.unk30 < n->unk30 && n->unk30 <= e->actor.unk40.y - e->actor.unk30) {
                        if (e->unkE5 == 0x10) {
                            func_801B48DC(n->unk30, &e->actor, NULL, 0);
                        } else {
                            func_801B48DC(n->unk30, &e->actor, NULL, 1);
                        }
                        func_801B6A78(e);
                    }
                }
            }
        }
    }
}

/* Throws `count` "Footprint" particles up from (x, y, z), the i-th at
 * i * arg3 / 2 -- along `dir`, or straight up when the caller passes none.
 * What func_801A6844's last five arguments mean is that function's to say
 * (src/code_801A6820.c, still assembly); arg6 is compared with D_80297BF0
 * and handed on, arg7 goes through sign-extended.
 *
 * What the ROM decided:
 *  - the string leads this function's pool (0x8010BBC4, ahead of the 2.0f at
 *    0x8010BBD0): cc1 emits a string with the first function to use it, so
 *    func_801B614C's "Footprint" is this one;
 *  - `buf` is never used. The frame is 0xE8 and has 0x68 bytes nothing
 *    touches between `vel` (sp+0x20) and `pos` (sp+0x98); an aggregate local
 *    gets its slot when it is declared, used or not, in declaration order
 *    (func_80145258 and func_801B9C44 are the precedents). Its size is
 *    recoverable only as 0x61..0x68 and what it was is not. func_801B614C
 *    has the same 0x68 bytes, behind its two vectors;
 *  - `vel.x = vel.z = 0.0f`: the chain stores z first and from one register
 *    (swc1 $f22 at 0x801B538C/90, the zero hoisted out of the loop). Three
 *    statements give two `sw $zero` and no $f22, so the frame is 0xE0. */
void func_801B52BC(f32 x, f32 y, f32 z, f32 arg3, s32 count, Vec3f *dir, s32 arg6, s16 arg7) {
    Vec3f vel;
    u8 buf[0x68];
    Vec3f pos;
    Ptcl *p;
    s32 i;

    pos.x = x;
    pos.y = y;
    pos.z = z;
    for (i = 1; i <= count; i++) {
        p = func_8013FCDC(0x90, 1, "Footprint");
        p->unk0C = 0;
        if (dir == NULL) {
            vel.x = vel.z = 0.0f;
            vel.y = 1.0f;
            func_801A6844(p, &pos, &vel, (i * arg3) / 2.0f, 80.0f, arg6, 0x26, arg7);
        } else {
            func_801A6844(p, &pos, dir, (i * arg3) / 2.0f, 80.0f, arg6, 6, arg7);
        }
        p->unk30 = 0;
        p->unk38 = 0.0f;
        if (arg6 == D_80297BF0) {
            p->unk2F = 0xC8;
        }
        p->unk8A = 10;
        func_801A69F8(p);
    }
}

/* The parameter is s32, not s16, and the ROM proves it: with an s16 parameter
 * cc1 has to sign-extend it (sll/sra), the sll takes the delay slot of the
 * loop-guard branch, and the branch comes out "beq" instead of the ROM's
 * "beql" -- 4/14. With s32 the slot carries the zeroed return value, which on
 * the fall-through path would clobber the sentinel address the next
 * instruction copies into $a1, so reorg must annul and the beql appears.
 * Same mechanism as func_8018B2D4 in src/code_8018A9D0.c. */
NodeJ *func_801B5458(s32 id) {
    NodeJ *p;

    for (p = D_80299250.sentinel.prev; p != &D_80299250.sentinel; p = p->prev) {
        if (p->id == id) {
            return p;
        }
    }
    return NULL;
}

/* The underwater look, once a frame (func_801B4D90 calls it). The eye at
 * 0x8028F8E0 is under water when it is inside a surface's box and below its
 * level; that is D_801F1B14, and the eye's own stats unk09 at the end. From
 * it: the fog colour, its near distance and the HUD's alpha are eased a
 * quarter of the way to the underwater values or back to the level's own
 * (D_8028D7E0); the music is ducked and filtered (func_801C0E3C,
 * func_801C0C70), the player now and then makes one of five bubble sounds
 * while under, the vector D_801EC7BC sways about D_801EC7B0 on a 20-frame
 * wave started when the eye went under, the scrolling textures of the list
 * at 0x802991A8 are driven or put back to rest, and the two ambient colours
 * at 0x802991A0 are eased like the fog.
 *
 * What the ROM decided:
 *  - every easing step is `d = cur - target; if (ABS(d) > 1.0f) { d = d /
 *    4.0f; cur = cur - d; }` with the ABS of func_801B48DC: the ROM tests
 *    `0 < d` and compares d or -d with its own 1.0f in each arm (two 1.0f in
 *    the pool per step). `d > 1.0f || d < -1.0f` is 666/697. `d / 4.0f` is
 *    assigned back first: divided in the subtraction the quotient is in
 *    another register (693/697), and the ambient steps use it twice;
 *  - the u8 members are converted from float as unsigned (the compare with
 *    2147483648.0f around trunc.w.s), the s16 fog distance as signed;
 *  - `dist` is an s16 local: loaded lhu and sign-extended where it is used
 *    (sll/sra at 0x801B580C). As an s32 the load is the extending one and
 *    the function is two words short. r, g and b are the same bytes as s32
 *    and as u8;
 *  - `D_8028F8E0.unk34.y - 0.0f`: a zero the ROM subtracts (sub.s $f0,$f0,
 *    $f20 at 0x801B5510, the zero hoisted out of the loop), as func_801B48DC
 *    adds one. Without it the function is two words short;
 *  - the bubble sound is a switch with the call written in every case: one
 *    `jal` behind five `addiu $a0` (0x801B5A00..0x801B5A24). An id set in
 *    the switch and one call after it is three words longer;
 *  - the music level for the dry case is an if/else with a store in each
 *    arm; as a conditional expression the value is in $v1 and the test is
 *    the other way round (693/697);
 *  - `v` is never used: the frame is 0x58 and the code accounts for 0x48.
 *    An aggregate local of 9 to 16 bytes, as in func_801B9C44
 *    (src/code_801B7B40.c); what it was is not recoverable;
 *  - the jump table sits in the middle of this function's pool, at
 *    0x8010BC28, behind the literals used ahead of the switch: the order of
 *    use, as the guide says for cc1's `.rdata`. */
void func_801B5490(void) {
    Vec3f v;
    NodeJ *n;
    NodeU *p;
    s32 was;
    s32 r;
    s32 g;
    s32 b;
    s32 alpha;
    s16 dist;
    f32 d;

    was = D_801F1B14;
    D_801F1B14 = 0;
    for (n = D_80299250.sentinel.prev; n != &D_80299250.sentinel; n = n->prev) {
        if (func_80148F10(&n->box, &D_8028F8E0.unk34) && D_8028F8E0.unk34.y - 0.0f < n->unk30) {
            D_801F1B14 = 1;
        }
    }
    if (D_801F1B14) {
        r = (D_801E7530[0].unk01 == 0x18) ? 0x15 : 0x2B;
        g = (D_801E7530[0].unk01 == 0x18) ? 0x68 : 0xD0;
        b = (D_801E7530[0].unk01 == 0x18) ? 0x4C : 0x99;
        dist = D_801F1B10;
        alpha = 0;
    } else {
        r = D_8028D7E0.r;
        g = D_8028D7E0.g;
        b = D_8028D7E0.b;
        dist = D_8028D7E0.min;
        alpha = (D_801E7530[0].unk01 == 6) ? D_801ED427 : 0xFF;
    }
    d = D_801ED400.r - r;
    if (ABS(d) > 1.0f) {
        d = d / 4.0f;
        D_801ED400.r = D_801ED400.r - d;
    }
    d = D_801ED400.g - g;
    if (ABS(d) > 1.0f) {
        d = d / 4.0f;
        D_801ED400.g = D_801ED400.g - d;
    }
    d = D_801ED400.b - b;
    if (ABS(d) > 1.0f) {
        d = d / 4.0f;
        D_801ED400.b = D_801ED400.b - d;
    }
    d = D_801ED400.min - dist;
    if (ABS(d) > 1.0f) {
        d = d / 4.0f;
        D_801ED400.min = D_801ED400.min - d;
    }
    if (D_8028F350.count != 0) {
        d = D_8028F350.head.next->unk6F - alpha;
        if (ABS(d) > 1.0f) {
            d = d / 4.0f;
            D_8028F350.head.next->unk6F = D_8028F350.head.next->unk6F - d;
        }
    }
    if (D_801F1B14) {
        func_801C0E3C(D_80290420.handle, 0x3C);
        func_801C0C70(D_80290420.handle, 0x37);
        if (!(D_80297BEC & 0x400)) {
            D_801EC7E0 = 0x46;
        }
        if (D_802902D8.unkD4->unk09 == 3) {
            switch (func_80147000(100)) {
            case 1:
                func_80178134(0x115, &D_8028F8E0.unk34, 0x3C, 0x80);
                break;
            case 2:
                func_80178134(0x116, &D_8028F8E0.unk34, 0x3C, 0x80);
                break;
            case 3:
                func_80178134(0x117, &D_8028F8E0.unk34, 0x3C, 0x80);
                break;
            case 4:
                func_80178134(0xE8, &D_8028F8E0.unk34, 0x3C, 0x80);
                break;
            case 5:
                func_80178134(0xE9, &D_8028F8E0.unk34, 0x3C, 0x80);
                break;
            }
        }
        r = 0x21;
        g = 0xB2;
        b = 0x7B;
        if (!was) {
            D_8029FA70 = -D_802004E0;
        }
        func_8014915C(&D_801EC7BC, &D_801EC7B0, func_80149724(20.0f, D_802004E0, D_8029FA70) / 10.0f, 2);
        for (p = D_802991A8.next; p != &D_802991A8; p = p->next) {
            p->duv[0] = func_801496C8(p->duv[1] + 0.05);
            p->duv[1] = func_801496C8(p->duv[1] + 0.1);
        }
    } else {
        func_801C0E3C(D_80290420.handle, 0);
        func_801C0C70(D_80290420.handle, 0x50);
        if (!(D_80297BEC & 0x400)) {
            if (D_801E7530[0].unk01 < 0x2E) {
                D_801EC7E0 = 0x2D;
            } else {
                D_801EC7E0 = 0x23;
            }
        }
        r = D_802988B8;
        g = D_802988B9;
        b = D_802988BA;
        func_80149398(&D_801EC7BC, &D_801EC7BC, 0.49f, &D_801EC7B0, 0.51f);
        func_80149568(&D_801EC7BC);
        for (p = D_802991A8.next; p != &D_802991A8; p = p->next) {
            p->duv[0] = p->unk4C[0];
            p->duv[1] = p->unk4C[1];
        }
    }
    d = D_802991A0.col[0] - r;
    if (ABS(d) > 1.0f) {
        d = d / 4.0f;
        D_802991A0.col[0] = D_802991A0.col[0] - d;
        D_802991A0.colc[0] = D_802991A0.colc[0] - d;
    }
    d = D_802991A0.col[1] - g;
    if (ABS(d) > 1.0f) {
        d = d / 4.0f;
        D_802991A0.col[1] = D_802991A0.col[1] - d;
        D_802991A0.colc[1] = D_802991A0.colc[1] - d;
    }
    d = D_802991A0.col[2] - b;
    if (ABS(d) > 1.0f) {
        d = d / 4.0f;
        D_802991A0.col[2] = D_802991A0.col[2] - d;
        D_802991A0.colc[2] = D_802991A0.colc[2] - d;
    }
    D_8028F8E0.unkD4->unk09 = D_801F1B14;
}

/* One actor against one node of the registry: a box with a level surface at
 * height unk30 inside it (the callers walk D_80299250 with every actor that
 * can get wet -- func_801AC2F4 in src/code_801A8E30.c, func_8017D0FC in
 * src/code_80179810.c). Inside the box the actor gets func_801B4078 every
 * frame, func_801B48DC on the frame its top or bottom edge crosses the
 * surface, and, if the caller asks (arg2), func_801B614C while it straddles
 * it. Returns whether any of that happened or the actor's stats say so.
 *
 * What the ROM decided:
 *  - func_801B48DC's first argument is the surface height, a float: the ROM
 *    never loads $a0 for that call, puts the actor in $a1, and keeps
 *    n->unk30 in $f12 through both compares of each arm;
 *  - the two crossing tests are an if / else-if with the call written in
 *    each arm. Each arm reloads y, the radius and the height (0x801B6014),
 *    which one `(A && B) || (C && D)` does not: cse follows the fall-through
 *    into the second half and shares all three (84/118). Cross-jumping then
 *    merges the two calls into the one the ROM has;
 *  - the early return is `return 0`, not `return ret`: the ROM zeroes $v0 in
 *    the delay slot at 0x801B5FD8 instead of copying $s1. */
s32 func_801B5F74(Actor *a, NodeJ *n, s32 arg2) {
    s32 ret = 0;

    if (func_80148FA8(&n->box, &a->unk34, a->unk30)) {
        if (a == &D_802902D8 && D_802902D8.unkD4->unk04 == 3) {
            return 0;
        }
        if (n->unk30 <= a->unk34.y + a->unk30 && a->unk40.y + a->unk30 < n->unk30) {
            func_801B48DC(n->unk30, a, NULL, 1);
            ret = 1;
        } else if (a->unk34.y - a->unk30 < n->unk30 && n->unk30 <= a->unk40.y - a->unk30) {
            func_801B48DC(n->unk30, a, NULL, 1);
            ret = 1;
        }
        func_801B4078(n, a, !(a->unk28 & 0x10000000));
        if (arg2 && a->unk34.y - a->unk30 < n->unk30 && n->unk30 <= a->unk34.y + a->unk30) {
            func_801B614C(&a->unk34, &a->unk58, a->unkD8->unk178, n->unk30, sqrtf(a->unk58.x * a->unk58.x + a->unk58.z * a->unk58.z), &D_801ED3E0);
            ret = 1;
        }
    }
    if (a->unkD4 != NULL && a->unkD4->unk09 != 0) {
        ret = 1;
    }
    return ret;
}

/* The ripple an actor leaves while it straddles a surface: every third
 * frame, and only within twice D_801EC7A0 of the actor at 0x8028F8E0, one
 * "Footprint" particle at pos + vel, lifted to the surface height y, sized by
 * the actor's horizontal speed clamped to 1.5..2.0, and fainter (0x32 against
 * 0x5A) when the actor is nearly still. Called only by func_801B5F74, which
 * passes D_801ED3E0 for q; arg2 is not used.
 *
 * What the ROM decided:
 *  - the clamp is assigned back to the parameter. A parameter that arrives on
 *    the stack and is set once carries a REG_EQUIV note, and local-alloc
 *    doubles the live length of such a register (update_equiv_regs), which
 *    drops `speed` behind `y` in global-alloc's order: y in $f22, speed in
 *    $f24, nine words. The ROM has them the other way round, so `speed` is
 *    set twice. A separate local for the clamped value is 125/134;
 *  - `slow` is a signed char: the ROM copies it out of $s2 before testing it
 *    (addu $v0,$s2,$zero at 0x801B62F0). An s32 is tested in place
 *    (133 words), a u8 or a u16 is masked (andi);
 *  - MIN(MAX()) and not two `if`s: the ROM evaluates `1.5 < speed` twice
 *    (0x801B6244, 0x801B6288), once for each expansion of MAX's argument;
 *  - the two early returns, where one nested `if` gives c.le.s/bc1f for the
 *    distance test instead of the ROM's c.lt.s/bc1t;
 *  - `buf` is never used: the same 0x68 untouched bytes of frame as
 *    func_801B52BC, here behind the two vectors (sp+0x40..0xA8);
 *  - the 0.6f is the last literal of the object's pool; the word after it is
 *    fill (see the pragma below). */
void func_801B614C(Vec3f *pos, Vec3f *vel, void *arg2, f32 y, f32 speed, Quat *q) {
    Vec3f pt;
    Vec3f dir;
    u8 buf[0x68];
    Ptcl *p;
    s8 slow = 0;

    if (D_802004E0 % 3 != 0) {
        return;
    }
    if (func_80148EBC(pos, &D_8028F8E0.unk34) > D_801EC7A0 + D_801EC7A0) {
        return;
    }
    if (speed < 0.5) {
        slow = 1;
    }
    p = func_8013FCDC(0x90, 1, "Footprint");
    p->unk0C = 0;
    func_80149374(&pt, pos, vel);
    pt.y = y;
    dir = *(Vec3f *)q;
    speed = MIN(MAX(speed, 1.5), 2.0);
    func_801A6844(p, &pt, &dir, speed, 15.0f, D_8029790C, 6, 0x400);
    p->unk38 = 0.6f;
    p->unk2F = slow ? 0x32 : 0x5A;
    p->unk2C = 0xC8;
    p->unk30 = 0;
    p->unk2D = 0xFF;
    p->unk2E = 0xFF;
    func_801A69F8(p);
}

/* Not a literal: the four bytes of linker fill (5A003F3F) between
 * func_801B614C's last pooled float at 0x8010BCB8 and code_801B6370's pair at
 * 0x8010BCC0. A unit of its own so that it outlives the function above it
 * (linker_scripts/symbol_addrs.txt has the cut). */
#pragma GLOBAL_ASM("asm/nonmatchings/code_801B4010/D_8010BCBC.s")
