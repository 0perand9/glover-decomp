/*
 * code_8018B310 -- vram 0x8018B310-0x8018E380, 20 functions, 12400 bytes.
 *
 * Object 2 of the fourteen carved out of the main1f blob, which was the
 * single largest uncarved region in the ROM (235 KB, 23% of the code budget).
 * The carve is derived in full in notes/MAIN1F_CARVE.md; the short form:
 *
 * RODATA.  This object owns rcsid run 38, ROM 0xA600..0xA7D0
 * (vram 0x80109600..0x801097D0).  notes/TU_MAP.md's stamp oracle says a
 * file's literals begin at its "$Revision:" pair + 0x24, and
 * 0x80109624 is referenced by func_8018B4C4 -- the first
 * rodata-referencing function of this text range.  Reference closure over the
 * fourteen runs is exact in BOTH directions: across all 437 labels in main1f
 * not one function references two runs, and the runs' function ranges are
 * strictly monotonic and non-overlapping.
 *
 * LOWER SEAM 0x8018B310.  FILL -- 0x5C8B0200 at 0x8018B30C, see code_8018A9D0.
  tools/find_boundaries.py does NOT report this boundary: its is_code()
  tests only the primary opcode, so a word with a legal opcode and an
  illegal reserved field reads as code and the fill is discarded. The
  measurement and the proposed fix are in notes/BOUNDARY_CANDIDATES.md.
  func_8018B310 and func_8018B358 are declared by hand in
  linker_scripts/symbol_addrs.txt: because the fill word ahead of them is
  not an instruction, spimdisasm gave up on the whole stretch and emitted
  0x8018B30C..0x8018B3B8 as one data blob.
 *
 * UPPER SEAM 0x8018E380.  FILL -- the 4 bytes at 0x8018E37C are the SN record "?str".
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
 * Nothing here is decompiled yet.  The point of the carve is that it can be:
 * a function in an uncarved blob cannot be worked at all, because its object's
 * rodata ownership and its neighbours are unknown.
 */

#include "common.h"
#include "structs.h"
#include "functions.h"
#include "variables.h"

void func_8018B650(void);
void func_8018BFA4(void);
void func_8018D39C(s32 arg0);
void func_8018E260(s32 points);
s32  func_80139CA0(u8 *name);
void func_80151FD0(struct ActSkel **dst, s32 handle, u8 *name, s32 arg3);

extern u8 *D_801EFD08[];
extern s16 D_801EFD60;
extern s16 D_801EFD62;
extern s16 D_801EFDB4;
extern s16 D_801EFDB6;
extern s16 D_801EFDB8;
extern f32 D_801EFDA4[];
/* The HUD sprite src/code_8014A5C0.c and src/code_8011C7F0.c call ObjB
 * D_80289320; func_8018B650 reads its position's x and y (0x8028932C, +0xC). */
extern Spr D_80289320;
int abs(int x);
void func_8014E8B4(s32 arg0, s32 arg1, s32 count, s32 arg3);
void func_8018DF4C(void);
void func_8018DFAC(Vec3f *pos, s16 arg1, s16 arg2);
void func_8018C700(s16 arg0, s32 arg1);
void func_801B7764(Vec3f *pos, s32 arg1, s32 arg2);

/* src/code_8011C7F0.c's layouts. D_801EAA44[D_801EAB24] is the current save
 * slot, unk11 its difficulty; D_801E7500[] is indexed by difficulty and unk02
 * is the score per extra life. */
typedef struct SaveSlot {
    /* 0x00 */ u8  unk00;
    /* 0x01 */ u8  unk01;
    /* 0x02 */ u8  unk02;
    /* 0x03 */ u8  pad03[1];
    /* 0x04 */ s32 unk04;
    /* 0x08 */ s32 unk08;
    /* 0x0C */ s32 unk0C;
    /* 0x10 */ u8  unk10;
    /* 0x11 */ u8  unk11;
    /* 0x12 */ u8  unk12;
    /* 0x13 */ u8  unk13;
    /* 0x14 */ s32 unk14;
    /* 0x18 */ s16 unk18;
    /* 0x1A */ s16 unk1A;
} SaveSlot; /* 0x1C */

typedef struct Difficulty {
    /* 0x00 */ u8  unk00;
    /* 0x01 */ u8  unk01;
    /* 0x02 */ s16 unk02;
} Difficulty; /* 0x04 */

/* The HUD meters of src/code_8014A5C0.c; [3] is the lives readout. */
typedef struct Meter {
    /* 0x00 */ s32 unk00;
    /* 0x04 */ s32 unk04;
    /* 0x08 */ s32 unk08;
    /* 0x0C */ s32 unk0C;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ struct Entry *unk14;
} Meter; /* 0x18 */

extern SaveSlot   D_801EAA44[];
extern Difficulty D_801E7500[];
extern Meter      D_80284DC0[];

/* Three separate registries live in this object, all the same circular
 * doubly-linked shape code_80188F90 and code_8018A9D0 recovered byte-exact:
 * the List's own first two words are the sentinel's links, so (Node *)&list
 * is a usable node and the list is never empty-pointer-checked.
 *
 * The sentinel has to be declared as the whole Node rather than a two-word
 * stub, because `count` sits at the far end of it and the ROM reaches the
 * sentinel address by subtracting the count's offset from the count's own
 * address -- the "-0x100" at 0x8018B33C and the "-0xD8" at 0x8018B3E0. That
 * negative addiu only appears if the two are members of one object, so that
 * cse can treat the sentinel's address as a related value of the count's. */

/* --- registry B: node 0x100 bytes, count at +0x100 ----------------------- */
typedef struct NodeB {
    /* 0x000 */ struct NodeB *prev;
    /* 0x004 */ struct NodeB *next;
    /* 0x008 */ f32 unk08;
    /* 0x00C */ u8  unk0C;          /* index into D_801EFD08 */
    /* 0x00D */ u8  unk0D;
    /* 0x00E */ s16 unk0E;
    /* 0x010 */ s16 unk10;          /* collect/respawn timer, func_8018BFA4 */
    /* 0x012 */ s16 unk12;
    /* 0x014 */ Actor act;          /* func_801627AC is its destructor */
    /* 0x0F8 */ f32 unkF8;
    /* 0x0FC */ s16 unkFC;
    /* 0x0FE */ u8  padFE[2];
} NodeB; /* 0x100: the func_8013FCDC size, func_8018DD54 */

typedef struct ListB {
    /* 0x000 */ NodeB sentinel;
    /* 0x100 */ s32 count;
} ListB;

extern ListB D_80299290;

/* --- registry C: node 0xD8 bytes, count at +0xD8 ------------------------- */
/* The groups src/code_80182090.c (Group/Node2) and src/code_80165340.c
 * (ONode/INode) walk: each carries an inner list whose sentinel is the two
 * words at +8, and every inner element holds a sprite whose position is the
 * element's position (+0x24 = unk18.unk0C). */
typedef struct NodeCSub {
    /* 0x00 */ struct NodeCSub *prev;
    /* 0x04 */ struct NodeCSub *next;
    /* 0x08 */ f32 unk08;           /* fall speed: lwc1/swc1 0x8 throughout func_8018B650 */
    /* 0x0C */ u8  pad0C;
    /* 0x0D */ s8  unk0D;
    /* 0x0E */ u8  unk0E;
    /* 0x0F */ u8  unk0F;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ f32 unk14;
    /* 0x18 */ Spr unk18;
    /* 0x50 */ f32 unk50;
    /* 0x54 */ u8  unk54[0x54];
    /* 0xA8 */ f32 unkA8;           /* squared distance from the camera, swc1 at 0x8018B744 */
} NodeCSub;

typedef struct NodeC {
    /* 0x00 */ struct NodeC *prev;
    /* 0x04 */ struct NodeC *next;
    /* 0x08 */ NodeCSub *unk08;
    /* 0x0C */ NodeCSub *unk0C;
    /* 0x10 */ u8  pad10[0xB0];
    /* 0xC0 */ Vec3f unkC0;
    /* 0xCC */ f32 unkCC;
    /* 0xD0 */ u8  unkD0;
    /* 0xD1 */ u8  padD1;
    /* 0xD2 */ s16 unkD2;
    /* 0xD4 */ u8  padD4[4];
} NodeC;

typedef struct ListC {
    /* 0x00 */ NodeC sentinel;
    /* 0xD8 */ s32 count;
} ListC;

extern ListC D_802993A0;
extern WidgetDesc D_801EFD64[];
extern f32 func_8015B524(void *arg0, void *arg1, void *arg2, void *arg3);

/* --- registry D: node 0xB0 bytes, embedded in a bigger object at +8 ------ */
typedef struct NodeD {
    /* 0x00 */ struct NodeD *prev;
    /* 0x04 */ struct NodeD *next;
    /* 0x08 */ u8 unk08[0xA8];
} NodeD;

typedef struct ListD {
    /* 0x00 */ NodeD sentinel;
    /* 0xB0 */ s32 count;
} ListD;

typedef struct Owner {
    /* 0x00 */ u8 unk00[8];
    /* 0x08 */ ListD list;
} Owner;


/* Appends at the tail. These two are the functions spimdisasm could not find:
 * the four bytes of linker fill ahead of func_8018B310 are not an instruction,
 * so it gave up on the whole stretch and emitted 0x8018B30C..0x8018B3B8 as one
 * data blob. They are declared in linker_scripts/symbol_addrs.txt.
 * func_8018B310 is non-static __inline: func_8018DD54 ends with an open-coded
 * copy of its body (0x8018DED8..0x8018DF24). */
__inline void func_8018B310(NodeB *n) {
    if (n->prev == NULL) {
        D_80299290.count++;
        n->next = &D_80299290.sentinel;
        n->prev = D_80299290.sentinel.prev;
        D_80299290.sentinel.prev->next = n;
        D_80299290.sentinel.prev = n;
    }
}

/* Unlinks, destroys the payload and frees the node. Non-static __inline:
 * func_8018BFA4 has an open-coded copy of the body (0x8018C0DC..0x8018C120).
 * func_80141720 takes the
 * ADDRESS of the caller's pointer -- which is why the parameter is spilled to
 * 0x18($sp) in the branch's delay slot at 0x8018B368 -- and is the same
 * free-and-clear helper code_80188F90 calls the same way. */
__inline void func_8018B358(NodeB *n) {
    if (n->prev != NULL) {
        D_80299290.count--;
        n->prev->next = n->next;
        n->next->prev = n->prev;
        func_801627AC(&n->act);
        func_80141720(&n);
    }
}

void func_8018B3B8(void) {
    D_80299290.count = 0;
    D_80299290.sentinel.next = &D_80299290.sentinel;
    D_80299290.sentinel.prev = &D_80299290.sentinel;
}

/* The chained assignment is REQUIRED by the ROM, not chosen for score. The
 * store to the member at offset 0 is "sw $v1, -0xD8($v0)", i.e. addressed off
 * the count's base, while the store to the member at offset 4 is a separate
 * lui/%lo macro -- and because a macro is two instructions that gas at -O1
 * will not split, it cannot fill the jr's delay slot, which is why the ROM's
 * delay slot here is empty and the function is nine words rather than seven.
 * All three plain two-statement orders were measured and all three give the
 * second store as "-0xD4($v0)", one instruction, which gas then moves into
 * the delay slot: count/prev/next 5/9, count/next/prev 4/9, prev/next/count
 * 5/9. In "a = b = v" the outer assignment consumes the inner one's result, so
 * the address of `a` is materialised outside the sequence cse relates to $v0.
 * (The alternative that also reaches 9/9 -- declaring the +4 word as a
 * free-standing "extern NodeC *D_802993A4" while +0 stays a member -- is
 * rejected: func_8018B3FC is byte-exact with it as a member, and two
 * declarations of one object in one TU is the move that got other candidates
 * thrown out.) */
void func_8018B3D8(void) {
    D_802993A0.count = 0;
    D_802993A0.sentinel.next = D_802993A0.sentinel.prev = &D_802993A0.sentinel;
}

/* Registry C inserts at the HEAD, where B appends at the tail. */
void func_8018B3FC(NodeC *n) {
    if (n->next == NULL) {
        D_802993A0.count++;
        n->prev = &D_802993A0.sentinel;
        n->next = D_802993A0.sentinel.next;
        D_802993A0.sentinel.next->prev = n;
        D_802993A0.sentinel.next = n;
    }
}

void func_8018B44C(NodeC *n) {
    n->prev->next = n->next;
    n->next->prev = n->prev;
    D_802993A0.count--;
}

void func_8018B47C(ListD *l) {
    l->count = 0;
    l->sentinel.prev = &l->sentinel;
    l->sentinel.next = &l->sentinel;
}

/* The list alias `l` is read at five sites, and the ROM requires it: the
 * address &o->list is computed BEFORE the test (it is what fills the branch's
 * delay slot at 0x8018B494), which only happens if the expression is evaluated
 * outside the if. Spelled with every access as o->list.* the addiu lands after
 * the count increment and the delay slot stays empty, 4/14. */
void func_8018B48C(Owner *o, NodeD *n) {
    ListD *l = &o->list;

    if (n->next == NULL) {
        l->count++;
        n->prev = &l->sentinel;
        n->next = l->sentinel.next;
        l->sentinel.next->prev = n;
        l->sentinel.next = n;
    }
}

/* THIS OBJECT NOW OWNS ITS .rodata RUN -- rcsid run 38, ROM 0xA600..0xA7D0,
 * declared as a ".rodata, code_8018B310" subsegment in glover.yaml.  So a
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
 * Until this was done the pair was a GLOBAL_ASM pragma for D_80109600.  The
 * function pragmas that remain carry their own literals, and inside an owned
 * block the order of the units in this .c is the order of the bytes. */
#ident "$Revision: 1.17 $"
#ident "$Revision: 1.49 $"

void func_8018B4C4(s16 id, f32 height) {
    NodeC *n;
    NodeCSub *s;
    void *plat;

    for (n = D_802993A0.sentinel.next; n != &D_802993A0.sentinel; n = n->next) {
        if (n->unkD2 == id && (height != 0.0f || n->unkD0 == 1)) {
            if (height != 0.0f) {
                n->unkC0.y = height;
            }
            n->unkD0 = 0;
            for (s = n->unk0C; s != (NodeCSub *)&n->unk08; s = s->next) {
                if (s->unk0D == 0) {
                    s->unk10 = 1.0f;
                    s->unk14 = 1.0f;
                    s->unk08 = 0;
                    func_8014B7F0(&s->unk18, &D_801EFD64[s->unk0E], 0);
                    func_8014AC1C(&s->unk18, NULL);
                    if (height != 0.0f) {
                        s->unk18.unk0C.y = height;
                    }
                    s->unk0D = 1;
                    if (s->unk0F == 0) {
                        s->unk50 = func_8015B524(&s->unk18.unk0C, s->unk54, &plat, 0);
                    }
                }
            }
        }
    }
}

/* dst = a - b. A static inline, and not the three statements written out at
 * its two uses in func_8018B650: there the ROM reads each component of the
 * ball's and the player's position by its own address (lui/lwc1 %lo, nine
 * loads from 0x8018BA58 on) and has no register holding the object's address,
 * which is what an inlined pointer parameter bound to a constant gives
 * (integrate substitutes the constant into every MEM). Written out as
 * D_8029F978.unk34.x and so on, cse shares one base register for the
 * object's members, loop.c hoists it and the function runs out of registers
 * (485/597 by LCS, `who` spilled to the stack); through a pointer variable
 * the x component stays on a register (564/597). Whether the inline also
 * returned the squared length the ROM does not say: that form is
 * byte-identical. It has no out-of-line copy in this object. */
static __inline void vecSub(Vec3f *d, Vec3f *a, Vec3f *b) {
    d->x = a->x - b->x;
    d->y = a->y - b->y;
    d->z = a->z - b->z;
}

/* The garibs' frame update, per group (registry C) and per garib in it.
 *
 * D_801EFDB4 is the combo timer and D_801EFDB6 the combo count: the count is
 * dropped when the timer runs out.
 *
 * 1. Every live garib (unk0D != 0; values above 1 count down to 1) records
 *    its squared distance from the camera, falls and bounces while its group
 *    is loose (unkD0 == 0) until the bounce is under half a unit, when it
 *    comes to rest (unk0D = -1), eases its size, and, for kind 2, sheds a
 *    circling particle a frame. The first garib of a group that is still
 *    falling carries the group's centre (unkC0.y) with it.
 * 2. Unless both the player and the ball are further from the group's centre
 *    than unkCC, every garib at 1 or -1 is tested against the nearer of the
 *    ball (radius * 1.5, worth double with D_8029F468.unk1F == 6) and the
 *    player, and collected within radius + 15: the combo count goes up by
 *    one for the player and two for the ball, the score and the particle
 *    depend on the count (10, 20, 50, 100, then 500, times the multiplier),
 *    and a garib of kind 1 or 2 scores 500 and counts towards D_80290188[3].
 *
 * What the ROM fixes that is not obvious:
 *  - `r` is one variable: the rest height looked up in the first pass
 *    (D_801EFDA4[kind]) and the collecting radius in the second are both in
 *    $f22, and with two variables the second lands elsewhere (588/597).
 *  - the fall speed is clamped in an expression and then stored: the ROM
 *    has the -15.0 twice, as a double for the test and as a float for the
 *    value (0x8018B784, 0x8018B798), which is fold moving the conversion
 *    into the arms of `a > -15.0 ? a : -15.0`, and one store behind the
 *    merge (0x8018B7B0), which needs the temporary `vel`; assigned straight
 *    to the member there is a store in each arm.
 *  - `q`, the first pass's particle, is not `p`: the ROM uses the call's
 *    result where it is ($v0, 0x8018B99C) while `p` lives in $s1 across the
 *    second pass's calls; one variable for both is copied into $s1 here too.
 *  - `rPlayer` is read ahead of the comparison: 0x8018BB50 loads the
 *    player's radius between the compare and its branch and the taken path
 *    only copies it (0x8018BB60). Read inside the if it is one instruction
 *    short (586/597).
 *  - `best` is computed first and copied to `dBall` (add.s into $f20 at
 *    0x8018BACC, mov.s $f28,$f20 in the slot at 0x8018BADC).
 *  - READS OF UNASSIGNED LOCALS, each one the ROM's own. With
 *    D_8029F468.unk00 set the ball block (0x8018BA58..0x8018BAE0) is skipped
 *    and `dPlayer < dBall` at 0x8018BB48 reads $f28 as an earlier garib left
 *    it; with the player in state 3 as well (branch at 0x8018BAF4) the
 *    radius test at 0x8018BB7C reads `r` ($f22) as the first pass left it,
 *    and `who` and `mult` ($s6, $s3) at 0x8018BBC0 and 0x8018BC6C likewise;
 *    and the fifth-garib test `best == dPlayer` at 0x8018BE0C reads $f24
 *    when the player block was skipped. */
void func_8018B650(void) {
    NodeC *n;
    NodeCSub *s;
    Vec3f v;
    Pcl *p;
    Pcl *q;
    s32 first;
    s32 who;
    s32 mult;
    s32 pitch;
    f32 r;
    f32 best;
    f32 dBall;
    f32 dPlayer;
    f32 rPlayer;
    f32 vel;

    if (D_801EFDB4 == 0 || --D_801EFDB4 == 0) {
        D_801EFDB6 = 0;
    }
    for (n = D_802993A0.sentinel.next; n != &D_802993A0.sentinel; n = n->next) {
        first = 1;
        for (s = n->unk0C; s != (NodeCSub *)&n->unk08; s = s->next) {
            if (s->unk0D != 0) {
                if (s->unk0D >= 2) {
                    s->unk0D--;
                }
                s->unkA8 = func_80148EBC(&s->unk18.unk0C, &D_8028F8E0.unk34);
                r = D_801EFDA4[s->unk0E];
                if (n->unkD0 == 0 && s->unk0D != -1) {
                    vel = (s->unk08 - D_801ED680 > -15.0) ? s->unk08 - D_801ED680 : -15.0;
                    s->unk08 = vel;
                    s->unk18.unk0C.y += s->unk08;
                    if (first) {
                        n->unkC0.y += s->unk08;
                    }
                    if (s->unk0F == 0) {
                        s->unk50 += s->unk08;
                    }
                    if (s->unk50 < r && s->unk08 <= 0.0f) {
                        s->unk08 = -s->unk08 * 0.7;
                        s->unk18.unk0C.y += s->unk08;
                        if (first) {
                            n->unkC0.y += s->unk08;
                        }
                        if (s->unk0F == 0) {
                            s->unk50 += s->unk08;
                        }
                        if (((s->unk08 > 0.0f) ? s->unk08 : -s->unk08) < 0.5) {
                            s->unk0D = -1;
                        }
                    }
                    first = 0;
                }
                s->unk10 = s->unk10 - (s->unk10 - s->unk14) / 2.0f;
                s->unk18.unk1A = s->unk18.unk18 = s->unk10 * 64.0f;
                if (s->unk0E == 2) {
                    v.x = 0.0f;
                    v.y = func_80149724(5.0f, 0.0f, D_802004E0) * 5.0f;
                    v.z = 10.0f;
                    func_801490AC(&v, &v, (f32)D_802004E0 / 3.0);
                    v.x += s->unk18.unk0C.x;
                    v.y += s->unk18.unk0C.y;
                    v.z += s->unk18.unk0C.z;
                    q = func_801B66D4(D_801EFD60, &v, &D_801ED3C4, 0, 0);
                    if (q != NULL) {
                        q->act.unk24 = q->unkE6 = q->unkE8.unk24.desc.unk0E = q->unkE8.unk24.unk10 = 10;
                    }
                }
            }
        }
        if (func_80148E48(&n->unkC0, &D_802902D8.unk34) > n->unkCC &&
            func_80148E48(&n->unkC0, &D_8029F978.unk34) > n->unkCC) {
            continue;
        }
        for (s = n->unk0C; s != (NodeCSub *)&n->unk08; s = s->next) {
            if (abs(s->unk0D) == 1) {
                best = 100000.0f;
                if (D_8029F468.unk00 == 0) {
                    r = D_8029F978.unk30 * 1.5;
                    vecSub(&v, &D_8029F978.unk34, &s->unk18.unk0C);
                    best = v.x * v.x + v.y * v.y + v.z * v.z;
                    dBall = best;
                    who = 2;
                    mult = 1;
                    if (D_8029F468.unk1F == 6) {
                        mult = 2;
                    }
                }
                if (D_802902D8.unkD4->unk04 != 3) {
                    vecSub(&v, &D_802902D8.unk34, &s->unk18.unk0C);
                    dPlayer = v.x * v.x + v.y * v.y + v.z * v.z;
                    rPlayer = D_802902D8.unk30;
                    if (dPlayer < dBall) {
                        r = rPlayer;
                        best = dPlayer;
                        who = 1;
                        mult = 1;
                    }
                }
                if (best < (r + 15.0) * (r + 15.0)) {
                    s->unk0D = 0;
                    func_8014ACB4(&s->unk18);
                    func_801B66D4(5, &s->unk18.unk0C, &D_801ED3C4, 0, 0);
                    if (who == 1) {
                        if (D_801EFDB6 < 5) {
                            D_801EFDB6++;
                        }
                    } else {
                        if (D_801EFDB6 < 6) {
                            D_801EFDB6 += 2;
                        }
                    }
                    D_801EFDB4 = 20;
                    if (s->unk0E != 0) {
                        if (D_80290188[3] < 3) {
                            D_80290188[3]++;
                            D_80284DC0[2].unk00 = 0x800;
                        }
                        p = func_801B66D4(0x1B, &s->unk18.unk0C, &D_801ED3C4, 0, 0);
                        func_8018E260(mult * 500);
                        D_80284DC0[0].unk00 = 0x800;
                        func_8014E8B4(D_80289320.unk0C.x, D_80289320.unk0C.y, 6, 0);
                        if (s->unk0E == 2) {
                            func_8018DF4C();
                        } else {
                            func_8018DFAC(&s->unk18.unk0C, 0x80, 0x8C);
                        }
                    } else {
                        func_8014E8B4(D_80289320.unk0C.x, D_80289320.unk0C.y, 6, 0);
                        pitch = (D_801EFDB6 - 1) * D_801EFDB8 + 0x80;
                        switch (D_801EFDB6) {
                        case 1:
                            p = func_801B66D4(0x17, &s->unk18.unk0C, &D_801ED3C4, 0, 0);
                            func_8018E260(mult * 10);
                            break;
                        case 2:
                            p = func_801B66D4(0x18, &s->unk18.unk0C, &D_801ED3C4, 0, 0);
                            func_8018E260(mult * 20);
                            break;
                        case 3:
                            p = func_801B66D4(0x19, &s->unk18.unk0C, &D_801ED3C4, 0, 0);
                            func_8018E260(mult * 50);
                            break;
                        case 4:
                            p = func_801B66D4(0x1A, &s->unk18.unk0C, &D_801ED3C4, 0, 0);
                            func_8018E260(mult * 100);
                            break;
                        default:
                            if (best == dPlayer) {
                                pitch -= D_801EFDB8;
                                p = func_801B66D4(0x1A, &s->unk18.unk0C, &D_801ED3C4, 0, 0);
                                func_8018E260(mult * 100);
                            } else {
                                p = func_801B66D4(0x1B, &s->unk18.unk0C, &D_801ED3C4, 0, 0);
                                func_8018E260(mult * 500);
                            }
                            break;
                        }
                        if (mult == 1) {
                            func_8018DFAC(&s->unk18.unk0C, pitch, 0x8C);
                        } else {
                            func_8018DFAC(&s->unk18.unk0C, pitch, D_801EFD62);
                        }
                    }
                    if (p != NULL) {
                        p->act.unk34.y += 6.0f;
                    }
                    if (mult == 2) {
                        p = func_801B66D4(0x1C, &s->unk18.unk0C, &D_801ED3C4, 0, 0);
                        if (p != NULL) {
                            p->act.unk34.y -= 2.0f;
                        }
                    }
                }
            }
        }
    }
}

/* The pickups' frame update, three passes.
 *
 * 1. Every pickup spins. unk10 is its timer: positive while it is being
 *    collected (it shrinks over ten frames, bursts, scores 300 and is freed,
 *    or, with a respawn time in unk12, starts counting up from -unk12), and
 *    negative while it is away (it grows back over the last ten frames and
 *    becomes collectable at zero; a pickup with no target size holds one
 *    frame short of that). A collectable one eases its size towards unkF8 and
 *    act.unk26 towards unkFC, by half the difference and at most 15 a frame,
 *    and sheds a particle a frame circling it.
 * 2. Every collectable pickup within its radius of the player is taken:
 *    func_8018C700 applies it at once when one of six conditions holds,
 *    otherwise the player goes to state 0x20 with the pickup's unk0E parked
 *    in D_8028FBD8.unk556.
 * 3. The fifteen power-up timers at D_80290188[5..19] run down, and
 *    func_8018D39C ends an effect when its timer reaches 1.
 *
 * What the ROM fixes that is not obvious:
 *  - func_8018B358 is open-coded at 0x8018C0DC..0x8018C120, its parameter
 *    spilled to 0x28($sp) for func_80141720 as in the out-of-line copy, so it
 *    is `__inline` (not static) above, like func_8018B310.
 *  - `f` is one float scratch for all three size computations and the
 *    brightness step. It is a single pseudo, so it gets the one register free
 *    at all its sites: the eased size is built in it from a load
 *    (0x8018C1C4, $f2, with the quotient in $f0), and that is why the two
 *    timer-driven sizes convert into $f2 as well (cvt.s.d $f2,$f0 at
 *    0x8018C0A4 and 0x8018C18C). With the eased size written as one
 *    expression of n->act.unkBC.x, or chained into the three members, the
 *    timer sizes convert into $f0 (354/366 and 358/366).
 *  - the act.unk26 step is converted to float in a statement of its own:
 *    0x8018C214 converts the step before 0x8018C21C converts act.unk26, and
 *    in one expression (`unk26 = (f32)unk26 - (f32)d`, or `-= (f32)d`) the
 *    left operand goes first (353/366 against 358). Which float it was held
 *    in the ROM does not say; reusing `f` and a variable of its own are
 *    byte-identical.
 *  - in the second pass the player's position is read through a pointer set
 *    at the top of the loop body. The ROM holds &D_802902D8.unk34 in $s3,
 *    loaded ahead of the loop (0x8018C358), reads x through it (0x8018C398)
 *    and reads y and z by their own addresses (0x8018C3A4, 0x8018C3BC): that
 *    is cse folding `reg + 4` and `reg + 8` back to symbols while it knows
 *    what the register holds, which it can only do for a pointer set in the
 *    same block, and loop.c then moves the set out, which it only does for
 *    one outside the if. Spelled D_802902D8.unk34.x/.y/.z all three go
 *    through the register (335/366); with the pointer set inside the if the
 *    set stays in the loop (328/366).
 *  - the three position components are stored to `v` although nothing reads
 *    them back (0x8018C3AC, C4, DC): the body of func_80148EBC, written out. */
void func_8018BFA4(void) {
    NodeB *n;
    NodeB *next;
    Vec3f v;
    Pcl *p;
    f32 f;
    s32 d;
    s32 i;

    for (n = D_80299290.sentinel.prev; n != &D_80299290.sentinel; n = next) {
        next = n->prev;
        n->act.unk78.y = func_801496C8(n->act.unk78.y - 0.2);
        func_8015C350(&n->act.unk9C, &n->act.unk78.x);
        if (n->unk10 > 0) {
            n->act.unkCC->unk0D = 0;
            n->unk10--;
            f = (f32)n->unk10 * 0.7 / 10.0;
            n->act.unkBC.x = f;
            n->act.unkBC.y = f;
            n->act.unkBC.z = f;
            if (n->unk10 == 0) {
                func_801B7764(&n->act.unk34, 6, 0x13);
                func_8018E260(300);
                if (n->unk12 == 0) {
                    func_8018B358(n);
                } else {
                    n->unk10 = -n->unk12;
                }
            }
        } else if (n->unk10 < 0) {
            n->unk10++;
            if (-n->unk10 < 10) {
                if (n->unkF8 == 0.0f) {
                    n->unk10--;
                } else {
                    f = (f32)(n->unk10 + 10) * 0.7 / 10.0;
                    n->act.unkBC.x = f;
                    n->act.unkBC.y = f;
                    n->act.unkBC.z = f;
                }
            }
            if (n->unk10 == 0) {
                n->unk0D = 1;
                n->act.unkCC->unk0D = 0xFF;
            }
        }
        if (n->unk0D != 0) {
            f = n->act.unkBC.x;
            f -= (f - n->unkF8) / 2.0f;
            n->act.unkBC.x = f;
            n->act.unkBC.y = f;
            n->act.unkBC.z = f;
            d = (n->act.unk26 - n->unkFC) / 2;
            if (d < -15) {
                d = -15;
            }
            if (d > 15) {
                d = 15;
            }
            f = d;
            n->act.unk26 -= f;
            if (n->unkFC > 0) {
                v.x = 0.0f;
                v.y = func_80149724(5.0f, 0.0f, D_802004E0) * 5.0f + func_80147000(5) - 2.0f;
                v.z = 14.0f;
                func_801490AC(&v, &v, (f32)D_802004E0 / 3.0);
                v.x += n->act.unk34.x;
                v.y += n->act.unk34.y;
                v.z += n->act.unk34.z;
                p = func_801B66D4(D_801EFD60, &v, &D_801ED3C4, 0, 0);
                if (p != NULL) {
                    p->act.unk24 = p->unkE6 = p->unkE8.unk24.desc.unk0E = p->unkE8.unk24.unk10 = 10;
                }
            }
        }
    }
    for (n = D_80299290.sentinel.prev; n != &D_80299290.sentinel; n = n->prev) {
        Vec3f *pos = &D_802902D8.unk34;

        if (n->unk0D == 1 && n->unkF8 != 0.0f && n->unkFC > 0) {
            v.x = pos->x - n->act.unk34.x;
            v.y = pos->y - n->act.unk34.y;
            v.z = pos->z - n->act.unk34.z;
            if (v.x * v.x + v.y * v.y + v.z * v.z < n->unk08) {
                n->unk0D = 0;
                n->unk10 = 10;
                n->act.unkCC->unk0D = 0;
                func_80178134(0x93, &n->act.unk34, 100, 0x80);
                D_80290188[23] = n->unk0C;
                D_80290188[24] = n->unk0C;
                if (D_8028FBD8.unk546 != 0 || D_802902D8.unkD4->unk04 == 0x21 || D_8029F978.unk2C == &D_802902D8 ||
                    D_801E7530[0].unk01 == 0x29 || n->unk0C == 1 || n->unk0C == 2 || n->unk0C == 0) {
                    func_8018C700(n->unk0C, n->unk0E);
                } else {
                    func_80167604(0x20);
                    D_8028FBD8.unk556 = n->unk0E;
                }
            }
        }
    }
    for (i = 0; i < 15; i++) {
        if (D_80290188[5 + i] > 0) {
            if (D_80290188[5 + i] >= 2) {
                D_80290188[5 + i]--;
            } else {
                func_8018D39C(i);
            }
        }
    }
}

void func_8018C55C(void) {
    func_8018B650();
    func_8018BFA4();
}

/* Shape of func_80142928 (code_801425D0.c). The second actor tested is
 * D_8029F468.unk020, which mirrors the player's D_8028FBD8.unk1F8: the one
 * loaded second is turned to face away from the other. The three unkBC
 * stores are separate statements: the ROM stores BC, C0, C4, and the chained
 * form gives C4, C0, BC. */
void func_8018C584(Actor *a, s32 idx, f32 scale) {
    if (a->unkC8 == NULL) {
        func_80151FD0(&a->unkC8, func_80139CA0(D_801EFD08[idx]), D_801EFD08[idx], 1);
        func_80142700(a, 0);
        a->unk28 = 0x10004;
        a->unk20 = idx + 1000;
        a->unk9C = D_801ED3D0;
        a->unkBC.x = scale;
        a->unkBC.y = scale;
        a->unkBC.z = scale;
        if (a == &D_8028FBD8.unk1F8 && D_8029F468.unk020.unkC8 != NULL) {
            D_8028FBD8.unk1F8.unk78.y = func_801496C8(D_8029F468.unk020.unk78.y + 3.141592654);
        } else if (a == &D_8029F468.unk020 && D_8028FBD8.unk1F8.unkC8 != NULL) {
            D_8029F468.unk020.unk78.y = func_801496C8(D_8028FBD8.unk1F8.unk78.y + 3.141592654);
        }
        func_8015C840(a);
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018B310/func_8018C700.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8018B310/func_8018D39C.s")

void func_8018DD18(void) {
    s32 i;

    for (i = 0; i < 15; i++) {
        func_8018D39C(i);
    }
}

NodeB *func_8018DD54(s16 type, Vec3f *pos, s16 arg2, s16 arg3) {
    NodeB *n;
    void *plat;

    n = func_8013FCDC(0x100, 1, "Collect");
    n->unk0C = type;
    n->act.unk34 = *pos;
    n->unk12 = arg2;
    n->unk0E = arg3;
    func_80151FD0(&n->act.unkC8, func_80139CA0(D_801EFD08[n->unk0C]), NULL, 1);
    func_80142700(&n->act, 0xC);
    func_80133998(&n->act, 0, 1, 0, 0.0f);
    n->unkF8 = 0.4f;
    n->act.unkBC.x = n->unkF8;
    n->act.unkBC.y = n->unkF8;
    n->act.unkBC.z = n->unkF8;
    n->unkFC = 0x65;
    n->act.unk20 = 0x3D;
    n->act.unk9C = D_801ED3D0;
    n->unk08 = 400.0f;
    n->unk0D = 1;
    n->act.unk28 = 0x10104;
    n->act.unkCC->unk00 = func_8015B524(&n->act.unk34, &n->act.unkCC->unk04, &plat, 0);
    n->act.unkCC->unk08 = 10.0f;
    n->act.unkCC->unk0D = 0xFF;
    n->act.unkCC->unk0E = 0x1E;
    func_8015C840(&n->act);
    func_8018B310(n);
    return n;
}

/* Extra life: lives up, flash the lives meter, two jingles. Non-static
 * __inline: func_8018E260 open-codes it (with the lives address as a plain
 * %hi/%lo rather than the base register used here), and func_8016A058 calls
 * this copy. */
__inline void func_8018DF4C(void) {
    D_80290188[2]++;
    D_80284DC0[3].unk00 = 0x800;
    func_801793DC(0x8F, 100, 0x80, 0x80);
    func_801793DC(0x10D, 100, 0x80, 0x80);
}

void func_8018DFAC(Vec3f *pos, s16 arg1, s16 arg2) {
    func_80178134(arg2, pos, 100, arg1);
    if (++D_80290188[1] % 10 == 0 && D_80290188[3] < 3) {
        D_80290188[3]++;
        D_80284DC0[2].unk00 = 0x800;
    }
    if (D_80290188[1] % D_801E7500[D_801EAA44[D_801EAB24].unk11].unk01 == 0) {
        func_8018DF4C();
    }
    D_80284DC0[0].unk00 = 0x800;
    if (D_80290188[1] == D_80299398) {
        func_8018E260(5000);
        func_80178134(0x110, &D_802902D8.unk34, 100, 0x80);
        if (D_8028FBD8.unk546 == 0 && D_801E7530[0].unk01 != 0x13
            && D_802902D8.unkD4->unk04 != 0x14 && D_802902D8.unkD4->unk04 != 0x21
            && func_8015C4C8() == 0 && D_802902D8.unk2C == NULL) {
            func_80133998(&D_802902D8, 0xD, 0, 0, 0.0f);
            D_802902D8.unk84.y = D_8028F8E0.unk78.y;
            D_802902D8.unkD4->unk04 = 0x29;
            D_8028FBD8.unk00 = 0x3F5;
            func_80173CE8(0x14);
            D_802902D8.unk58.x *= 0.5;
            D_802902D8.unk58.y *= 0.5;
            D_802902D8.unk58.z *= 0.5;
        }
    }
}

/* Adds to the score and awards a life each time it crosses a multiple of the
 * difficulty's interval. */
void func_8018E260(s32 points) {
    s32 interval;
    s32 score;

    interval = D_801E7500[D_801EAA44[D_801EAB24].unk11].unk02;
    score = D_80290188[0] + points;
    if (score / interval > D_80290188[0] / interval) {
        func_8018DF4C();
    }
    D_80290188[0] = score;
}
