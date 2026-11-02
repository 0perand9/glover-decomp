/* NEAR-MISS func_801ADDC4 -- 67/129 LCS (gas -O1, cc1 -O2 -G0).
 *
 * The control flow is fully decoded and believed correct; what does not match
 * is the -O2 register allocation of the i<2 loop reached when idx==0.
 *
 * REMAINING DIFF: the ROM uses exactly FOUR callee-saved registers
 *   s2 = the Obj parameter, s0 = the byte giv (stride 0x1C),
 *   s1 = the loop counter (0..1), s3 = the loop-invariant base &D_8029999C+0x14.
 * This candidate uses FIVE (s0..s4): cc1 keeps a second loop-invariant base
 * alive in a callee-saved register, so the whole frame shifts by one save slot
 * and every later register name cascades.  The common-update base and the
 * loop base are being shared/hoisted where the ROM lets the common-update base
 * (a caller-saved reg, $a1 in the ROM) die before the loop.
 *
 * THE KNOT: the loop addresses the SAME memory through TWO symbols --
 *   load:  *(s32*)&D_802999B0[row + i*0x1C]        (symbol 0x802999B0)
 *   call:  func_80178704((u8*)D_8029999C + 0x14 + row + i*0x1C)  (0x8029999C+0x14)
 * and 0x802999B0 == 0x8029999C + 0x14.  The ROM re-materialises %hi/%lo
 * (D_802999B0) every iteration rather than hoisting the symbol, while cc1 here
 * hoists it into a callee-saved register, which is the extra register.  This
 * is the two-symbol interior-alias case (MATCHING_GUIDE "%lo off by element
 * size"); it probably needs a hardcoded_syms.txt alias plus a spelling that
 * stops loop.c hoisting the D_802999B0 base.  RULED OUT: byte-addressing the
 * check array (fixes the earlier /4 junk, -2 insns) does not change the
 * register count.
 *
 * Everything above the loop (the unk018==0x1F guard, the common update
 * D_8029999C[ctl->unk02][idx] += delta, the idx switch, the D_801E7531==0x17
 * / unk018==0x28 float-copy paths and the D_8029999C[row][2]=0 tail) decodes
 * cleanly and should be reusable. */
#include "common.h"

typedef struct Vec3 { f32 x; f32 y; f32 z; } Vec3;
typedef struct Ctl { s8 unk00; u8 unk01; s8 unk02; } Ctl;
typedef struct Sub2 {
    u8 unk00[0x14]; s16 unk14; s16 unk16; u8 unk18[0xD]; u8 unk25;
    u8 unk26[2]; u16 unk28; u16 unk2A; s16 unk2C; s16 unk2E; s16 unk30; u8 unk32[6];
} Sub2;
typedef struct Body {
    u8 unk000[0x18]; s16 unk018; u8 unk01A[2]; s16 unk01C; u8 unk01E[2];
    u32 unk020; s16 unk024; u8 unk026[2]; u32 flags; u8 unk02C[4];
    f32 radius; Vec3 pos; Vec3 unk040; u8 unk04C[0xC]; Vec3 vel; u8 unk064[4];
    f32 unk068; u8 unk06C[0x5C]; u8 *unk0C8; Ctl *ctl; u8 *unk0D0; s8 *unk0D4;
    struct Owner *unk0D8; u8 unk0DC[2]; s16 unk0DE; u8 unk0E0[4]; Sub2 sub[2];
    s16 unk154; u8 unk156[3]; u8 kind; u8 unk15A[2]; void *unk15C;
    u8 unk160[4]; s32 unk164; u8 unk168[0x14];
} Body;
typedef struct Obj { struct Obj *prev; struct Obj *next; Body body; } Obj;

extern u16 D_8029999C[][0x180];
extern s8 D_801E7531;
extern s16 D_80299CA0;
extern s16 D_80299FA0;
extern u8 *D_802997B8;
extern u8 *D_802997C0;
extern s16 D_802999A0;
extern u8 D_802999B0[];

void func_80178704(u8 *arg0);

void func_801ADDC4(Obj *b, s16 idx, s16 delta) {
    s32 i;

    if (b->body.unk018 == 0x1F) {
        return;
    }
    D_8029999C[b->body.ctl->unk02][idx] += delta;
    if (idx == 1) {
        return;
    }
    if (idx < 2) {
        if (idx == 0) {
            for (i = 0; i < 2; i++) {
                s32 row = b->body.ctl->unk02 * 0x300;

                if (*(s32 *)&D_802999B0[row + i * 0x1C] != 0) {
                    func_80178704((u8 *)D_8029999C + 0x14 + row + i * 0x1C);
                }
            }
        }
        return;
    }
    if (idx != 2) {
        return;
    }
    if (D_801E7531 == 0x17) {
        if (b->body.unk018 == 0x28) {
            *(f32 *)(b->body.unk0D0 + 0x170) = *(f32 *)(b->body.unk0C8 + 0x48);
        } else {
            if (D_80299CA0 != 0 || D_80299FA0 != 0) {
                D_8029999C[b->body.ctl->unk02][idx] = 0x32;
                return;
            }
            *(f32 *)(D_802997C0 + 0x170) = *(f32 *)(D_802997B8 + 0x48);
            D_802999A0 = 0;
            return;
        }
    } else {
        if (b->body.unk018 == 0x21 || b->body.unk018 == 0x26) {
            *(f32 *)(b->body.unk0D0 + 0x74) = *(f32 *)(b->body.unk0C8 + 0x48);
        } else {
            return;
        }
    }
    D_8029999C[b->body.ctl->unk02][2] = 0;
}
