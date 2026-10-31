/* NEAR-MISS func_801AB140 -- 102/108 (gas -O1, cc1 -O2 -G0).
 *
 * Logic fully recovered and the body (the D_802004E0&1 guard, the spawn via
 * func_801AA5BC(6), the Vec3 position copy, the inlined func_801A8E54 append,
 * sub[0]/sub[1].unk2C *= 7, the vel init, and the func_80178134 call) is
 * BYTE-EXACT.  unk2C must be u16 (ROM reads lhu; sibling func_801AAD50 proves
 * u16 field * N -> lhu).
 *
 * REMAINING DIFF: exactly 6 words, all in the return tail.  The ROM is:
 *     lh   $v1,0x15C($s1)          # unk154 in $v1
 *     slti $v1,$v1,0x15 ; bnez $v1,END ; (delay) addu $v0,$0,$0   # ret=0 in $v0
 *     lw   $a0,0xE0($s1)
 *     lbu  $v1,0x188($a0)          # unk188 in $v1
 *     beqz $v1,END ; nop           # $v0 (the 0) preserved
 *     lbu  $v0,0x189($a0) ; sltiu $v0,$v0,1
 * i.e. the return value lives in $v0 (set to 0, preserved across the unk188
 * test) and the two tests use $v1.
 *
 * This candidate (early-return form) gets the return value into $v0 and the
 * delay-slot ret=0, but allocates the two TESTS to $v0 as well, so the unk188
 * load clobbers the 0 and cc1 restores it with a `beql ... ; addu $v0,$0,$0`
 * (annulled slot) instead of the ROM's plain `beqz ... ; nop`.  Net: same
 * length (108/108) but 6 register-name/branch words differ.
 *
 * RULED OUT (all re-measured):
 *   - explicit `s32 ret=0; ...; return ret;`  -> ret allocated to $v1 with two
 *     extra `addu $v0,$v1,$0` moves (94/108, 109 insns).  local-alloc priority
 *     (floor_log2(R)*R*size/L) ranks the long-lived return value LOW so it is
 *     allocated after the short-lived tests, which take $v0.
 *   - single boolean `return A && B && C;`     -> identical to the ret form (94).
 *   - `if (A && B) return C; return 0;` and nested ifs -> identical to this (102).
 * The knot is forcing the return-value pseudo into $v0 AND keeping the tests
 * off $v0; global-alloc is not giving the return value its $v0 copy-preference
 * here.  Reading x.i.greg is the next step (quantity 90 is the live-across
 * global allocno). */
#include "common.h"

typedef struct Vec3 { f32 x; f32 y; f32 z; } Vec3;
typedef struct Ctl { s8 unk00; u8 unk01; s8 unk02; } Ctl;
typedef struct Sub2 {
    u8 unk00[0x14]; s16 unk14; s16 unk16; u8 unk18[0xD]; u8 unk25;
    u8 unk26[2]; u16 unk28; u16 unk2A; u16 unk2C; s16 unk2E; s16 unk30; u8 unk32[6];
} Sub2;
typedef struct Owner { u8 unk000[0x188]; u8 unk188; u8 unk189; } Owner;
typedef struct Body {
    u8 unk000[0x18]; s16 unk018; u8 unk01A[2]; s16 unk01C; u8 unk01E[2];
    u32 unk020; s16 unk024; u8 unk026[2]; u32 flags; u8 unk02C[4];
    f32 radius; Vec3 pos; Vec3 unk040; u8 unk04C[0xC]; Vec3 vel; u8 unk064[4];
    f32 unk068; u8 unk06C[0x60]; Ctl *ctl; u8 unk0D0[4]; s8 *unk0D4;
    Owner *unk0D8; u8 unk0DC[2]; s16 unk0DE; u8 unk0E0[4]; Sub2 sub[2];
    s16 unk154; u8 unk156[3]; u8 kind; u8 unk15A[2]; void *unk15C;
    u8 unk160[4]; s32 unk164; u8 unk168[0x14];
} Body;
typedef struct Obj { struct Obj *prev; struct Obj *next; Body body; } Obj;
typedef struct ListM { Obj sentinel; s32 count; } ListM;

extern ListM D_8029F210;
extern s32 D_801F19B8;
extern s32 D_801F19BC;
extern u32 D_802004E0;

Obj *func_801AA5BC(s32 arg0);
void func_801A96A8(Obj *arg0, s32 arg1, s32 arg2);
s32 func_80147000(s32 arg0);
void func_80178134(s32 arg0, Vec3 *arg1, s32 arg2, s32 arg3);

static __inline void func_801A8E54(Obj *n) {
    Obj *tail = D_8029F210.sentinel.prev;

    n->next = tail;
    n->prev = tail->prev;
    tail->prev->next = n;
    tail->prev = n;
    D_8029F210.count++;
    if (n->body.kind == 0xB || n->body.kind == 0x19) {
        D_801F19B8++;
    } else if (n->body.kind == 0xC || n->body.kind == 0x1C) {
        D_801F19BC++;
    }
}

s32 func_801AB140(Obj *o) {
    if (!(D_802004E0 & 1)) {
        Obj *n = func_801AA5BC(6);
        s32 r;

        n->body.pos = o->body.pos;
        func_801A96A8(n, 0, 0);
        func_801A8E54(n);
        r = func_80147000(0xA);
        n->body.sub[0].unk2C = n->body.sub[0].unk2C * 7;
        n->body.vel.z = 0.0f;
        n->body.vel.y = -1.0f;
        n->body.sub[1].unk2C = n->body.sub[1].unk2C * 7;
        n->body.vel.x = (f32) r - 5.0f;
    }
    if (o->body.unk0D8->unk188 != 0) {
        if (o->body.unk0D8->unk189 == 0) {
            func_80178134(0xC6, &o->body.pos, 0x64, 0x80);
        }
    }
    if (o->body.unk154 < 21) {
        return 0;
    }
    if (o->body.unk0D8->unk188 == 0) {
        return 0;
    }
    return o->body.unk0D8->unk189 == 0;
}
