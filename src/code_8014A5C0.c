#include "common.h"

typedef struct Gfx {
    u32 w0;
    u32 w1;
} Gfx;

/* Three circular doubly-linked lists. In each case the ROM's apparently
 * standalone counter (D_80289310, D_8028DA34, D_8028F3C0) sits at
 * head + sizeof(element), i.e. it is a member of the same object as the list
 * head. That is not a cosmetic choice: a plain scalar counter is a non-struct
 * reference, which gcc 2.7 lets float above the neighbouring link stores, and
 * the decrement then lands on the wrong side of them. As a struct member it
 * stays pinned where the ROM has it. */

typedef struct ObjA {
    /* 0x00 */ struct ObjA *next;
    /* 0x04 */ struct ObjA *prev;
    /* 0x08 */ u8 pad08[0x14];
    /* 0x1C */ u8 unk1C;
    /* 0x1D */ u8 pad1D[4];
    /* 0x21 */ u8 unk21;
    /* 0x22 */ u8 pad22[7];
    /* 0x29 */ u8 unk29;
    /* 0x2A */ u8 pad2A[0xE];
} ObjA; /* size 0x38 */

typedef struct ListA {
    /* 0x00 */ ObjA head;
    /* 0x38 */ s32 count;
} ListA;

typedef struct ObjB {
    /* 0x00 */ struct ObjB *next;
    /* 0x04 */ struct ObjB *prev;
    /* 0x08 */ u8 pad08[0xC];
    /* 0x14 */ s16 unk14;
    /* 0x16 */ u8 pad16[0xE];
    /* 0x24 */ u8 unk24[4];
    /* 0x28 */ u8 pad28[0x44];
    /* 0x6C */ s32 unk6C;
    /* 0x70 */ u8 pad70[4];
} ObjB; /* size 0x74 */

typedef struct ListB {
    /* 0x00 */ ObjB head;
    /* 0x74 */ s32 count;
} ListB;

typedef struct ObjC {
    /* 0x00 */ struct ObjC *next;
    /* 0x04 */ struct ObjC *prev;
    /* 0x08 */ u8 pad08[0x40];
    /* 0x48 */ s32 unk48;
    /* 0x4C */ u8 pad4C[8];
    /* 0x54 */ s32 unk54;
    /* 0x58 */ u8 pad58[8];
    /* 0x60 */ s16 unk60;
    /* 0x62 */ u8 pad62[0xE];
} ObjC; /* size 0x70 */

typedef struct ListC {
    /* 0x00 */ ObjC head;
    /* 0x70 */ s32 count;
} ListC;

/* One 0x60-byte block of per-player state. unk0C/unk0E and unk5C/unk5E are
 * paired timers; func_8014D60C tests the first pair for zero by reading both
 * halfwords as a single word. */
typedef struct Sub {
    /* 0x00 */ s8  unk00;
    /* 0x01 */ s8  unk01;
    /* 0x02 */ u8  pad02[0xA];
    /* 0x0C */ s16 unk0C;
    /* 0x0E */ s16 unk0E;
    /* 0x10 */ u8  unk10;
    /* 0x11 */ u8  pad11[0x4B];
    /* 0x5C */ s16 unk5C;
    /* 0x5E */ s16 unk5E;
} Sub;

/* 40-entry sprite/HUD slot table. */
typedef struct EntC {
    /* 0x00 */ u8  pad00[0x88];
    /* 0x88 */ s16 unk88;
    /* 0x8A */ u8  pad8A[6];
} EntC; /* size 0x90 */

typedef struct WidgetSub {
    /* 0x00 */ s32 *unk00;
    /* 0x04 */ s16 unk04;
    /* 0x06 */ u8 pad06[2];
} WidgetSub;

typedef struct WidgetDesc {
    /* 0x00 */ WidgetSub *unk00;
    /* 0x04 */ u8  pad04[1];
    /* 0x05 */ u8  unk05;
    /* 0x06 */ u8  unk06;
    /* 0x07 */ u8  pad07[1];
    /* 0x08 */ u16 unk08;
    /* 0x0A */ u16 unk0A;
    /* 0x0C */ u16 unk0C;
    /* 0x0E */ s16 unk0E;
} WidgetDesc; /* size 0x10 */

typedef struct Widget {
    /* 0x00 */ u8  pad00[8];
    /* 0x08 */ s32 unk08;
    /* 0x0C */ u8  pad0C[0xC];
    /* 0x18 */ s16 unk18;
    /* 0x1A */ s16 unk1A;
    /* 0x1C */ u8  pad1C[4];
    /* 0x20 */ u8  unk20;
    /* 0x21 */ u8  unk21;
    /* 0x22 */ u8  pad22[2];
    /* 0x24 */ WidgetDesc unk24;
    /* 0x34 */ s16 unk34;
    /* 0x36 */ u8  unk36;
    /* 0x37 */ u8  unk37;
} Widget;

extern ListA D_802892D8;
extern ListB D_8028D9C0;
extern ListC D_8028F350;
extern Sub   D_801E7530[];
extern EntC  D_8028DCD0[];

extern Gfx *D_80202240;
extern u8   D_801ED4A8[];
extern u8   D_801ED430[];
extern u8   D_801EC7D9;
extern u8   D_8025D578[];
extern u8   D_8010646C[];
/* D_8028DCF8 is D_8028DCD0 + 0x28; kept under its own name because that is the
 * relocation the ROM uses here. */
extern u8   D_8028DCF8[];

extern void func_80141720(void *arg0);
extern void func_8012A738(s32 arg0, s32 arg1, s32 arg2);
extern void func_80139D70(s32 arg0);
extern s32  func_801D2150(void *buf, void *fmt, ...);
extern s32  func_80147000(s16 arg0);

void func_8014B110(ObjB *arg0);
void func_8014ED9C(EntC *arg0);

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014A5C0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014A760.s")

void func_8014A9D8(void) {
    D_8028D9C0.head.next = D_8028D9C0.head.prev = &D_8028D9C0.head;
    D_8028D9C0.count = 0;
}

void func_8014A9FC(void) {
    D_8028F350.head.next = D_8028F350.head.prev = &D_8028F350.head;
    D_8028F350.count = 0;
}

void func_8014AA20(ObjC *node) {
    ObjC *p;

    if (node->next == NULL) {
        for (p = D_8028F350.head.next; p != &D_8028F350.head; p = p->next) {
            if (p->unk54 < node->unk54) {
                break;
            }
            if (p->unk48 == node->unk48 && p->unk54 == node->unk54) {
                break;
            }
        }
        node->next = p;
        node->prev = p->prev;
        p->prev->next = node;
        p->prev = node;
        D_8028F350.count++;
        node->unk60 = 1;
    }
}

void func_8014AAB8(ObjB *node) {
    if (node->next != NULL) {
        func_80141720(node->unk24);
        node->prev->next = node->next;
        node->next->prev = node->prev;
        node->next = NULL;
        D_8028D9C0.count--;
    }
}

void func_8014AB20(ObjB *node) {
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

void func_8014ABEC(void) {
    D_802892D8.head.next = D_802892D8.head.prev = &D_802892D8.head;
    D_802892D8.count = 0;
    D_802892D8.head.unk21 = 1;
}

void func_8014AC1C(ObjA *node, ObjA *after) {
    if (node->next != NULL) {
        return;
    }
    if (after == NULL) {
        after = &D_802892D8.head;
        while (after != D_802892D8.head.prev) {
            if (!(node->unk21 & 1) && (after->next->unk21 & 1)) {
                break;
            }
            after = after->next;
        }
    }
    node->prev = after;
    node->next = after->next;
    after->next->prev = node;
    after->next = node;
    D_802892D8.count++;
    node->unk1C = 0;
}

void func_8014ACB4(ObjA *node) {
    if (node->next != NULL) {
        node->unk29 = 0;
        node->prev->next = node->next;
        node->next->prev = node->prev;
        if (node->unk1C == 0) {
            node->next->unk1C = 0;
        }
        node->next = NULL;
        D_802892D8.count--;
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014AD0C.s")

void func_8014B03C(void) {
    Gfx *gfx;
    ObjB *p;

    gfx = D_80202240++;
    gfx->w0 = 0xE7000000;
    gfx->w1 = 0;
    gfx = D_80202240++;
    gfx->w0 = 0x06000000;
    gfx->w1 = (u32)D_801ED4A8;
    gfx = D_80202240++;
    gfx->w0 = 0x06000000;
    gfx->w1 = (u32)D_801ED430;

    if (D_8028D9C0.count != 0 && D_801EC7D9 != 0) {
        p = D_8028D9C0.head.next;
        while (p != &D_8028D9C0.head) {
            if (p->unk6C == 0) {
                func_8014B110(p);
            }
            p = p->next;
        }
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014B110.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014B360.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014B4A4.s")

void func_8014B7F0(Widget *self, WidgetDesc *desc, s16 arg2) {
    self->unk24 = *desc;
    self->unk21 = self->unk24.unk0C;
    self->unk37 = 0;
    self->unk20 = self->unk24.unk06;
    if (self->unk24.unk05 == 6) {
        self->unk36 = self->unk24.unk00->unk04 - 1;
        self->unk18 = self->unk1A = self->unk24.unk0A;
        self->unk21 |= 0x10;
    } else {
        self->unk36 = 0;
        self->unk18 = self->unk1A = self->unk24.unk08;
        self->unk21 &= 0xEF;
    }
    self->unk34 = self->unk24.unk0E = arg2;
    if (self->unk24.unk05 == 4) {
        self->unk36 = func_80147000(self->unk24.unk00->unk04);
        self->unk24.unk05 = 1;
    }
    self->unk08 = desc->unk00->unk00[self->unk36];
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014B8F8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014BB90.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014BE1C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014C054.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014C6B0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014CF98.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014D3AC.s")

void func_8014D4D0(void) {
    func_8012A738(0, 0, 0);
    D_801E7530[0].unk0C = 0;
    D_801E7530[0].unk0E = 300;
    D_801E7530[0].unk5C = 0;
    if (D_801E7530[0].unk00 == 4 || D_801E7530[0].unk00 == 1) {
        D_801E7530[0].unk5E = 600;
    } else {
        D_801E7530[0].unk5E = 0;
    }
}

void func_8014D548(void) {
    func_8012A738(0, 0, 0);
    D_801E7530[0].unk0C = 300;
    D_801E7530[0].unk0E = 0;
    D_801E7530[0].unk5E = 0;
    if (D_801E7530[0].unk00 == 4 || D_801E7530[0].unk00 == 1 || D_801E7530[0].unk00 == 9 || D_801E7530[0].unk00 == 7) {
        D_801E7530[0].unk5C = 600;
    } else {
        D_801E7530[0].unk5C = 0;
    }
}

s32 func_8014D5E0(void) {
    if (D_801E7530[0].unk0C >= 0x114 && D_801E7530[0].unk0E >= 0x114) {
        return 1;
    }
    return 0;
}

s32 func_8014D60C(void) {
    return *(s32 *)&D_801E7530[0].unk0C == 0;
}

void func_8014D61C(u8 arg0, u8 arg1, u8 arg2, s16 arg3, u16 arg4) {
    func_8012A738(arg0, arg1, arg2);
    D_801E7530[0].unk0C = arg3;
    D_801E7530[0].unk10 = arg4;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014D66C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014E760.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014E8B4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014E9F4.s")

void func_8014ED2C(void) {
    s32 i;

    for (i = 0; i < 40; i++) {
        if (D_8028DCD0[i].unk88 != 0) {
            func_8014ED9C(&D_8028DCD0[i]);
        }
    }
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014ED9C.s")

void func_8014F38C(void) {
    s32 i;
    u8 *base;
    u8 *p;
    u8 *q;

    i = 0;
    base = D_8028DCF8;
    q = base - 4;
    p = base;
    while (i < 40) {
        func_80141720(p + 0x34);
        func_80141720(q);
        q += 0x90;
        p += 0x90;
        i++;
    }
}
