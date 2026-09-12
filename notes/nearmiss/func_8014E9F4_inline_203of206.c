/* func_8014E9F4 -- 203/206 LCS (flat 59/206; the flat number is depressed by
 * one length error early in the function).  Previous best: 196/206.
 *
 * The list insert at the end of this function is an INLINED COPY of
 * func_8014AB20, not open-coded source.  With that, segments 3-5 of the
 * function (0x8014EC5C..0x8014ED00 -- the four-word head load, the walk, the
 * link stores and the symbolic counter update) are byte-exact, register for
 * register.  There is exactly ONE declaration of the list: `ListB D_8028D9C0`
 * with `count` at +0x74, the same one func_8014A9D8/AAB8/AB20/AD0C/B03C use.
 *
 * Why the ROM's addressing looked like a second declaration: expand_expr
 * force-regs a COMPONENT_REF's constant address, so `D_8028D9C0.count++`
 * written directly in a function is `la $r,SYM+116` + `0($r)`.
 * expand_inline_function does not go through that path, so the inlined copy
 * keeps `(mem/s (const (plus SYM 116)))` -- symbolic %hi/%lo addressing AND
 * MEM_IN_STRUCT_P, which is why the counter is both symbolically addressed
 * and pinned below the link stores.  The same applies to the head load: the
 * inlined copy emits lui/lw %lo for the value and a separate la for the
 * sentinel, four words, which is the shape the TU split was derived from.
 *
 * `static` on the inline below is a packaging artifact of this candidate file
 * only: try_match needs func_8014E9F4 to be the first thing in .text.  In the
 * real source func_8014AB20 is a non-static `__inline` in the same TU, which
 * also emits the out-of-line copy at 0x8014AB20 (verified byte-exact).
 *
 * VERIFIED IN THE REAL TU.  The 0x8014E760 split has been reverted, and this
 * body compiled inside src/code_8014A5C0.c -- against that file's own
 * non-static `__inline func_8014AB20` and its shared Slot / Src * / ListB
 * declarations, with 30 other functions ahead of it -- links at exactly the
 * same 203/206.  Nothing here depends on being alone in a file.  The TU also
 * carries the three declarations this body needs, all re-verified byte-exact:
 * the six texture banks as `Src *` (func_8014E760 passes their ADDRESSES to
 * func_8014FCF8), the fuller Slot layout, and `D_8028F958[]`.
 *
 * Remaining: 3 words, all in the kind==0||6 arm at 0x8014EAE0.
 *
 * CORRECTED DIAGNOSIS.  The branch there is a plain `bnez` (0x14A00002), not a
 * `beql`, so annulment has nothing to do with it.  The ROM is
 *
 *     sb $v0,0x8D($s1)      ; p->unk8D = 5
 *     bnez $a1, JOIN
 *     addiu $v0,$zero,0x15  ; delay -- from the TARGET thread, dead if we fall
 *     addiu $v0,$zero,7     ;          through, so no `j` is needed
 *   JOIN: sb $v0,0x8D($s1)
 *
 * and cc1 gives instead
 *
 *     bnez $a1, JOIN
 *     sb $v0,0x8D($s1)      ; delay -- from the OWN thread
 *     j JOIN
 *     addiu $v0,$zero,7
 *   JOIN-1: addiu $v0,$zero,0x15
 *   JOIN: sb $v0,0x8D($s1)
 *
 * i.e. one insn more, which is the entire residual (the third word is the
 * `beqz` offset at 0x8014EAAC shifting with it).  `fill_simple_delay_slots`
 * runs before `fill_eager_delay_slots` and takes the preceding store, and
 * having taken it the eager fill that would have collapsed the `j` never gets
 * the chance.  22 arm spellings have been tried, and so has the ternary
 * `p->unk8D = (kind == 0) ? 7 : 0x15;` -- cc1 canonicalises it to the same
 * thing.  What has NOT been excluded is a source shape in which
 * `p->unk8D = 5` is not the insn immediately above the branch in the same
 * basic block, which is what would deny the simple fill its candidate. */
#include "common.h"

typedef struct Src {
    /* 0x00 */ u8  pad00[0xC];
    /* 0x0C */ u16 unk0C;
    /* 0x0E */ u16 unk0E;
    /* 0x10 */ u8  pad10[8];
    /* 0x18 */ s16 unk18;
    /* 0x1A */ s16 unk1A;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 unk20;
} Src;

typedef struct Slot {
    /* 0x00 */ struct Slot *unk00;
    /* 0x04 */ struct Slot *unk04;
    /* 0x08 */ Src *unk08;
    /* 0x0C */ f32 unk0C;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ s16 unk14;
    /* 0x16 */ s16 unk16;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ u8  unk20[3];
    /* 0x23 */ u8  unk23;
    /* 0x24 */ u8  unk24[0x48];
    /* 0x6C */ s32 unk6C;
    /* 0x70 */ u8  pad70[4];
    /* 0x74 */ f32 unk74;
    /* 0x78 */ f32 unk78;
    /* 0x7C */ u8  pad7C[4];
    /* 0x80 */ s16 unk80;
    /* 0x82 */ s16 unk82;
    /* 0x84 */ s16 unk84;
    /* 0x86 */ s16 unk86;
    /* 0x88 */ s16 unk88;
    /* 0x8A */ s16 unk8A;
    /* 0x8C */ u8  unk8C;
    /* 0x8D */ u8  unk8D;
    /* 0x8E */ u8  unk8E;
    /* 0x8F */ u8  unk8F;
} Slot; /* 0x90 */

typedef struct ObjB {
    /* 0x00 */ struct ObjB *next;
    /* 0x04 */ struct ObjB *prev;
    /* 0x08 */ u8  pad08[0xC];
    /* 0x14 */ s16 unk14;
    /* 0x16 */ u8  pad16[0x5E];
} ObjB; /* 0x74 */

typedef struct ListB {
    /* 0x00 */ ObjB head;
    /* 0x74 */ s32 count;
} ListB;

extern Slot  D_8028DCD0[];
extern ListB D_8028D9C0;
extern Src  *D_8028D8CC;
extern Src  *D_80289394;
extern Src  *D_8028D7D8;
extern Src  *D_8028D8D0;
extern Src  *D_8028D8D4;
extern Src  *D_8028F3C8;
extern u8    D_8025D578[];
extern char  D_8010646C[];

extern s32  func_80147000(s16 arg0);
extern void func_80139D70(s32 arg0);
extern void func_80139D94(char *arg0);
extern s32  func_801D2150(void *buf, void *fmt, ...);
extern void func_8014A5C0(ObjB *arg0);


/* The list insert, shared with the out-of-line copy at 0x8014AB20. Declared
 * __inline, so this TU gets both an open-coded copy here and the standalone
 * function -- see MATCHING_GUIDE "Non-static __inline gives you both copies".
 * static here only because this candidate file must contain func_8014E9F4
 * alone for try_match to align. */
static __inline void func_8014AB20(ObjB *node) {
    ObjB *p;

    if (node->next != NULL) {
        return;
    }
    p = D_8028D9C0.head.next;
    while (p != &D_8028D9C0.head) {
        if (p == NULL) {
            func_80139D70(func_801D2150(D_8025D578, D_8010646C));
        }
        if (p->unk14 < node->unk14) {
            break;
        }
        p = p->next;
    }
    node->next = p;
    node->prev = p->prev;
    p->prev->next = node;
    p->prev = node;
    D_8028D9C0.count++;
}

Slot *func_8014E9F4(s32 x, s32 y, f32 arg2, f32 arg3, s32 kind, s32 force) {
    Slot *p;
    s32 i;

    for (i = 0; i < 40; i++) {
        if (D_8028DCD0[i].unk88 == 0) {
            break;
        }
    }
    if (i == 39) {
        if (force == 0) {
            return NULL;
        }
        i = kind;
    }
    p = &D_8028DCD0[i];
    p->unk18 = p->unk1C = 0x400;
    if (kind == 0 || kind == 6) {
        p->unk84 = 0x400;
        p->unk86 = 0x2000;
        p->unk80 = 0xFF;
        p->unk8E = 0xF;
        p->unk8A = 0x14;
        p->unk82 = 0;
        p->unk8D = 5;
        if (kind == 0) {
            p->unk8D = 7;
        } else {
            p->unk8D = 0x15;
        }
        p->unk08 = D_8028D8CC;
    } else if (kind == 1) {
        p->unk8E = 0xF;
        p->unk8D = 7;
        p->unk84 = 0x400;
        p->unk86 = 0xBB8;
        p->unk80 = 0xFF;
        p->unk82 = 0;
        p->unk8A = 0x3C;
        p->unk08 = D_80289394;
    } else if (kind == 2) {
        p->unk8E = 0xF;
        p->unk8D = 0;
        p->unk84 = 0x400;
        p->unk86 = 0x400;
        p->unk80 = 0x64;
        p->unk82 = 0x64;
        p->unk8A = 0x3C;
        p->unk08 = D_8028D7D8;
    } else if (kind == 3) {
        p->unk8E = 0xF;
        p->unk8D = 0;
        p->unk84 = 0x400;
        p->unk86 = 0x400;
        p->unk80 = 0x64;
        p->unk82 = 0x64;
        p->unk8A = 0x3C;
        p->unk08 = D_8028D8D0;
    } else if (kind == 4 || kind == 5) {
        p->unk8E = 0;
        p->unk8D = 8;
        p->unk84 = 0x400;
        p->unk86 = 0x400;
        p->unk80 = 0xFF;
        p->unk82 = 0xFF;
        p->unk8A = 2;
        p->unk08 = D_8028D8D4;
        if (kind == 5) {
            p->unk08 = D_8028F3C8;
        }
    } else {
        func_80139D94("SCREEN DEBRIS");
    }
    func_8014A5C0((ObjB *)p);
    p->unk88 = 1;
    p->unk0C = x;
    p->unk10 = y;
    p->unk14 = 0;
    p->unk74 = arg2;
    p->unk78 = arg3;
    p->unk8C = 0;
    p->unk8F = func_80147000(50);
    func_8014AB20((ObjB *)p);
    p->unk6C = 0;
    return p;
}
