#include "common.h"

/* Model/actor asset-loading cluster, vram 0x801425D0-0x80145674, -O2 -G0.
 * This object owns no .rodata, so every string, float and double it uses is
 * referenced as an extern symbol. */

typedef struct Actor {
    /* 0x00 */ u8  pad00[0x18];
    /* 0x18 */ f32 unk18;
    /* 0x1C */ u8  pad1C[0x14];
    /* 0x30 */ f32 unk30;
} Actor;

extern s16 D_801EC7DA;

/* Forward declarations for functions defined in this file,
 * generated from the definitions so they cannot drift. */
s32 func_80145258(Actor *a);

#pragma GLOBAL_ASM("asm/nonmatchings/code_801425D0/func_801425D0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801425D0/func_80142700.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801425D0/func_80142928.s")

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
