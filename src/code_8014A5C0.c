#include "common.h"

/* Head of a circular doubly-linked free/active list. The head is a bare node:
 * an empty list has both links pointing back at itself. */
typedef struct ListHead {
    /* 0x00 */ struct ListHead *next;
    /* 0x04 */ struct ListHead *prev;
} ListHead;

extern ListHead D_8028D9C0;
extern s32 D_8028DA34;

extern ListHead D_8028F350;
extern s32 D_8028F3C0;

extern ListHead D_802892D8;
extern u8 D_802892F9;
extern s32 D_80289310;

/* Two adjacent s16 counters. func_8014D60C tests both at once by reading the
 * pair as a single word. */
extern s16 D_801E753C;
extern s16 D_801E753E;
extern u8 D_801E7540;

void func_8012A738(u8 arg0, u8 arg1, u8 arg2);

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014A5C0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014A760.s")

void func_8014A9D8(void) {
    D_8028D9C0.next = D_8028D9C0.prev = &D_8028D9C0;
    D_8028DA34 = 0;
}

void func_8014A9FC(void) {
    D_8028F350.next = D_8028F350.prev = &D_8028F350;
    D_8028F3C0 = 0;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014AA20.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014AAB8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014AB20.s")

void func_8014ABEC(void) {
    D_802892D8.next = D_802892D8.prev = &D_802892D8;
    D_80289310 = 0;
    D_802892F9 = 1;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014AC1C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014ACB4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014AD0C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014B03C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014B110.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014B360.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014B4A4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014B7F0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014B8F8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014BB90.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014BE1C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014C054.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014C6B0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014CF98.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014D3AC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014D4D0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014D548.s")

s32 func_8014D5E0(void) {
    if (D_801E753C >= 0x114 && D_801E753E >= 0x114) {
        return 1;
    }
    return 0;
}

s32 func_8014D60C(void) {
    return *(s32 *)&D_801E753C == 0;
}

void func_8014D61C(u8 arg0, u8 arg1, u8 arg2, s16 arg3, u16 arg4) {
    func_8012A738(arg0, arg1, arg2);
    D_801E753C = arg3;
    D_801E7540 = arg4;
}

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014D66C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014E760.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014E8B4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014E9F4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014ED2C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014ED9C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_8014A5C0/func_8014F38C.s")
