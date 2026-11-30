/* func_80198310 -- NMECONDITIONSMET, src/code_80197360.c.  466 of 466
 * instructions, and two words too long: the object has 468 where the ROM has
 * 466.  NOT LANDED; the function keeps its pragma.
 *
 * THE DIFF, all of it (ROM left, our build right):
 *
 *   8019887C  mfhi  $v1                      mfhi  $v1
 *                                            nop                <-- extra
 *                                            nop                <-- extra
 *   80198880  lui   $at,%hi(0.01)            lui   $at,%hi(0.01)
 *   80198884  lwc1  $f3,%lo(0.01)($at)       lwc1  $f3,...
 *   80198888  lwc1  $f2,%lo(0.01+4)($at)     lwc1  $f2,...
 *   8019888C  mtc1  $v1,$f4                  mtc1  $v1,$f4
 *
 * It is case 9 of the switch, `t = D_802004E0 % (s32)in->unk30; if (t < 0.01)`.
 * cc1 writes `rem` (expanded by fixup_asm, ending in `mfhi $3`) and then
 * `li.d $f2,0.01`: the same order the ROM has.
 *
 * DIAGNOSIS.  tools/fixup_asm.py pass 2 replaces the `li.d` with a pool entry
 * written where the macro stands:
 *
 *       mfhi   $3
 *       .rdata
 *       .align 2
 *   $FP0:
 *       .word  0x3F847AE1
 *       .word  0x47AE147B
 *       .text
 *       lui    $at,%hi($FP0)
 *       ...
 *
 * GNU as cannot see past a section switch, so at the `.rdata` it settles the
 * pending HI/LO hazard of the `mfhi` for the worst case (a mult or div next)
 * and emits two nops.  What follows is a `lui`, which needs none, and the ROM
 * has none.
 *
 * MEASURED: taking this file's own .fixed.s and moving that one
 * `.rdata ... .text` block from behind the `mfhi` to in front of it, and
 * nothing else, the project's `as` invocation gives 466/466 with every
 * relocation resolved against the ROM (notes/code_8010E0D0/rcmp.py).  The pool
 * bytes are the same either way: nothing between the two positions writes to
 * .rdata.
 *
 * So the C is not what is wrong.  Nothing in the source can change it: the
 * ROM's instruction order is cc1's order, and the nops are added after cc1.
 *
 * OTHER THINGS THE ROM DECIDED, for whoever lands it:
 *  - `a` is a variable of its own (addu $s6,$s1,$zero at 0x80198378): the
 *    position, unk78[0] and func_80160E00's first argument go through it
 *    ($s6), the kind, the AI members, unkDC and case 19's position through
 *    `o` ($s1).
 *  - &D_8029F978.unk34 and &D_802902D8.unk34 are written out at every use.
 *    $s4/$s5 are cse's, not variables: the second box test (0x80198514) forms
 *    the ball's address afresh, because it is the first use behind a label.
 *    `near` is the Actor, and cse writes it as $s5 - 0x34 / $s4 - 0x34.
 *  - `t` is one function-scope float shared by cases 9 and 22 ($f4 in both).
 *    With the conversions written into the comparisons they use $f0
 *    (458/466 LCS).
 *  - case 10 reads a->unk78[0] before in->unk30 (`a->unk78[0] > in->unk30`).
 *  - case 8 has no break: it falls into case 9 (0x8019883C -> 0x80198840).
 *  - the case blocks are in the ROM's order.  Case 20's `return 1` is merged
 *    into case 7's tail and case 21 into the final `return 0`, so their place
 *    in the source is not shown; they are put where their code is.
 *  - Instr.unk30 / unk3C are floats (lwc1; `lw $a2` where one is the third
 *    argument of func_80160E00, after two pointers).
 *
 * Declarations it needs beyond what src/code_80197360.c has at fea22d6 are in
 * the tree with the commit that follows this one (Box, AnimClip, the wider
 * views of the objects at 0x8029F468 and 0x8028FBD8, func_80148F10,
 * func_80160E00).
 */
s32 func_80198310(Unk300 *o, Instr *in) {
    Actor *a = &o->actor;
    Actor *near;
    f32 dBall;
    f32 dPlayer;
    f32 dNear;
    f32 hBall;
    f32 hPlayer;
    f32 hNear;
    f32 t;

    if (o->actor.unk20 == 0x12 && in->unk00 == 0xF &&
        (D_8029F468.unk1F == 6 || D_8029F468.unk104 != 0)) {
        return 0;
    }
    if (in->unk00 == 0xA && D_8029F468.unk04 == o && (in->unk28 & 0x80)) {
        return 0;
    }
    if (in->unk00 == 0xA && D_8028FBD8.unk4F0 == &o->actor && (in->unk28 & 0x40)) {
        return 0;
    }
    if (in->unk00 == 0xF && o->ai.unk164 > 0) {
        return 0;
    }
    dBall = func_80148E48(&D_8029F978.unk34, &a->unk34);
    dPlayer = func_80148E48(&D_802902D8.unk34, &a->unk34);
    near = (dBall < dPlayer) ? &D_8029F978 : &D_802902D8;
    dNear = MIN(dBall, dPlayer);
    hBall = func_80148DB0(&D_8029F978.unk34, &a->unk34);
    hPlayer = func_80148DB0(&D_802902D8.unk34, &a->unk34);
    hNear = MIN(hBall, hPlayer);
    if (in->unk00 == 9 && o->ai.unk1AC.size.x > 0.0f) {
        if ((in->unk28 & 0x40) && !func_80148F10(&o->ai.unk1AC, &D_802902D8.unk34)) {
            return 0;
        }
        if ((in->unk28 & 0x80) && !func_80148F10(&o->ai.unk1AC, &D_8029F978.unk34)) {
            return 0;
        }
        if ((in->unk28 & 0x100) && !func_80148F10(&o->ai.unk1AC, &near->unk34)) {
            return 0;
        }
    }
    if (in->unk28 & 0x10000) {
        if (o->actor.unkDC->unk48[o->actor.unkDC->unk02].unk00 + o->actor.unkDC->unk0C * 2 <
            o->actor.unkDC->unk4C) {
            return 0;
        }
    }
    switch (in->unk2C) {
    case 2:
        if (D_8028FBD8.unk4F0 == NULL && D_8028FBD8.unk1E == 0 && in->unk30 <= dPlayer && dPlayer < in->unk3C) {
            return 1;
        }
        break;
    case 3:
        if (D_8028FBD8.unk4F0 == NULL && D_8028FBD8.unk1E == 0 && in->unk30 <= hPlayer && hPlayer < in->unk3C) {
            return 1;
        }
        break;
    case 0:
        if (D_8029F468.unk04 == NULL && D_8029F468.unk00 == 0 && in->unk30 <= dBall && dBall < in->unk3C) {
            return 1;
        }
        break;
    case 1:
        if (D_8029F468.unk04 == NULL && D_8029F468.unk00 == 0 && in->unk30 <= hBall && hBall < in->unk3C) {
            return 1;
        }
        break;
    case 4:
        if ((near == &D_802902D8 && D_8028FBD8.unk4F0 != &o->actor && D_8028FBD8.unk1E == 0) ||
            (near == &D_8029F978 && D_8029F468.unk04 != o && D_8029F468.unk00 == 0)) {
            if (in->unk30 <= dNear && dNear < in->unk3C) {
                return 1;
            }
        }
        break;
    case 5:
        if ((near == &D_802902D8 && D_8028FBD8.unk4F0 != &o->actor && D_8028FBD8.unk1E == 0) ||
            (near == &D_8029F978 && D_8029F468.unk04 != o && D_8029F468.unk00 == 0)) {
            if (in->unk30 <= hNear && hNear < in->unk3C) {
                return 1;
            }
        }
        break;
    case 6:
        if (func_80160E00(a, &D_8029F978, in->unk30) == 1) {
            return 1;
        }
        break;
    case 7:
        if (func_80160E00(a, &D_802902D8, in->unk30) == 1) {
            return 1;
        }
        break;
    case 20:
        return 1;
    case 8:
        if (func_80160E00(a, near, in->unk30) == 1) {
            return 0;
        }
    case 9:
        t = D_802004E0 % (s32)in->unk30;
        if (t < 0.01) {
            return 1;
        }
        break;
    case 10:
        if (a->unk78[0] > in->unk30 && a->unk78[0] < in->unk3C) {
            if (D_802004E0 % in->unk04 == 0) {
                return 1;
            }
        }
        break;
    case 11:
        return func_8015C4C8();
    case 12:
        return func_8015C4C8() == 0;
    case 13:
        return &o->actor == D_8029F978.unk2C;
    case 14:
        return &o->actor != D_8029F978.unk2C;
    case 15:
        return &o->actor == D_802902D8.unk2C;
    case 16:
        return &o->actor != D_802902D8.unk2C;
    case 17:
        if (dBall == 0.0f) {
            return 1;
        }
        break;
    case 18:
        if (dPlayer == 0.0f) {
            return 1;
        }
        break;
    case 19:
        if (!func_80148F10(&o->ai.unk1AC, &o->actor.unk34)) {
            return 1;
        }
        break;
    case 22:
        t = func_80147000(1000);
        if (t <= in->unk30) {
            return 1;
        }
        break;
    default:
        func_80139D94((s32)"NMECONDITIONSMET");
    case 21:
        break;
    }
    return 0;
}

