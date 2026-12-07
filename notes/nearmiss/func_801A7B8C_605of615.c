/*
 * func_801A7B8C (src/code_801A6820.c) -- the shadow pass: loads the shadow
 * texture and draws a shadow quad (func_801A77D8) under every bullet, actor,
 * blob node, the actor at D_8028FBD8.unk518 and every hint-giver, plus the
 * water-level shadows of level 0x18.
 *
 * SCORE: 605/615 LCS under try_match (-O2 -G0); built 618 insn for 615.
 * Every instruction of the function is reproduced except ONE decision, and
 * the body below also contains ONE construct that needs a ruling before it
 * could land even if that decision were closed. Both are diagnosed.
 *
 * To score it: prepend src/code_801A6820.c's head (everything above
 * func_801A6820, with Node2 extended as in the comment below) and a
 * prototype for func_801A77D8, then tools/try_match.sh.
 *
 * ---------------------------------------------------------------------------
 * 1. THE REMAINING DIFF (10 words, all one cause): the 360000.0f of the
 *    BULLET loop.
 *
 *      ROM   0x801A7E9C  lwc1 $f2,0x20($s0) / lui $at / lwc1 $f0,D_8010B164
 *                        / c.lt.s $f2,$f0          -- loaded in the loop
 *      here  li.s $f20,360000 in the loop's preheader, c.lt.s $f0,$f20 in
 *            the loop, and $f20/$f21 saved and restored in the frame (0x50
 *            for 0x48).
 *
 *    This is loop.c's move_movables, and it is arithmetic (measured, not
 *    guessed -- gcc-2.7.2.3/loop.c:1631 and :1719):
 *        moved  iff  threshold * savings * lifetime >= insn_count
 *        threshold = (loop_has_call ? 1 : 2) * (1 + n_non_fixed_regs) = 61
 *        and `threshold -= 3` after every reg that is moved.
 *    A pooled constant used once has savings 1 and lifetime 1, so the FIRST
 *    such constant of a loop that calls is hoisted iff the loop has at most
 *    61 real insns after cse1, the second iff at most 58, and so on.
 *    Calibrated on this very function: padding the bullet loop with one, two
 *    and three `global = 0;` statements gives 60 (moved), 61 (moved) and 62
 *    (not desirable).
 *    The body below gives the bullet loop 59 real insns, so its first
 *    movable, the 360000.0f, is hoisted and nothing else is (58 < 59). The
 *    ROM hoists none of the three constants of that loop (360000.0f, -1.0f,
 *    &D_801ED3E0 are all rebuilt inside it), so THE ORIGINAL'S BULLET LOOP
 *    HAD AT LEAST 62 REAL INSNS AFTER cse1: three or more than this
 *    spelling's, which leave no instruction behind. The other five loops
 *    agree with the ROM as they stand (17 and 24 insns: everything hoisted;
 *    69, 75 and 131: nothing with life 1), so only this loop sits near the
 *    bar.
 *    What was tried for the missing three, each measured:
 *      - an `Actor *a = &b->act;` at the top of the body with a-> spellings:
 *        60 insns (cse folds every (a + k) back onto b, the set of `a` is
 *        dead only at flow), and it moves `b` to $s1;
 *      - the fade as an inline function taking the ActShad: one pointer
 *        pseudo, the ROM's `addu $a2,$a1,$zero` in the second arm is gone,
 *        and BOTH constants are hoisted;
 *      - inline predicates for the flag test: 60;
 *      - inline predicates for either float test: 62 and the constant stays
 *        in the loop -- but the materialised 0/1 survives into the output
 *        (`bc1t / li 1 / move 0 / beqz`), so that is not it either;
 *      - `(s + c < t) ? c + s : t` for the fade's second arm: 59.
 *    The count is read off the `.loop` dump ("Loop from 440 to 633: 59 real
 *    insns."); it is count_loop_regs_set's, i.e. every INSN, JUMP_INSN and
 *    CALL_INSN between the loop notes at the time loop.c runs (after cse1,
 *    its dead-insn sweep and jump).
 *
 *    SECOND ROUND (2026-12-07), each measured the same way:
 *      - the height read into a local first (`h = sh->unk00; if (h != -1)`
 *        and `h` passed on): still 59, and six words worse (599 LCS);
 *      - the list walked with a saved link (`nb = b->prev` at the top,
 *        `b = nb`): 60, and the link moves to the loop top (575 LCS);
 *      - both: 60 (570).
 *    THE OTHER WAY loop.c LEAVES A CONSTANT IN A LOOP IS EXCLUDED: a movable
 *    whose register is also used outside the loop is not moved when its set
 *    is conditional (scan_loop, the `maybe_never` test). That would explain
 *    the 360000.0f alone, but it does not decrement the threshold, so the
 *    next movable, the -1.0f, would then be hoisted at 61 >= 59 -- and the
 *    ROM rebuilds the -1.0f and &D_801ED3E0 inside the loop as well
 *    (0x801A7F1C, 0x801A7F44). All three staying in means the count itself
 *    was at least 62.
 *    WHAT KIND OF INSN IS MISSING. It must be live when loop.c runs and
 *    leave no instruction: a copy that combine or local-alloc's tying
 *    removes (a source temporary, or the parameter and return copies of an
 *    inlined function), not dead code (cse's sweep has already run) and not
 *    a statement (the 615 words are accounted for). Three such copies in a
 *    17-statement loop is what an inlined accessor would leave; nothing in
 *    the ROM names one, and none was found that keeps the three reloads of
 *    the shadow pointer the ROM makes (0x801A7EB8, 0x801A7F18, 0x801A7F40).
 *    -O3 (2026-12-07). src/code_801A6820.c is byte-identical at -O3 with its
 *    `inline` keywords deleted, so a small static function defined earlier
 *    and expanded here by -finline-functions is a real possibility, and it
 *    would leave exactly such copies. Measured at -O3: this body unchanged
 *    scores the same; a static wrapper for the draw taking (actor, position,
 *    offset), used in the bullet loop alone or in the actor loop's two plain
 *    arms as well, still gives 59 insns in the bullet loop and is eight words
 *    worse (597 LCS). No earlier function of the file (func_801A6820 ..
 *    func_801A7AC4) has a body that appears in this one.
 *    The inline `isPl(a)` of section 2 has no independent trace either (no
 *    out-of-line copy, no second open-coded copy), so by the owner's test it
 *    is not admissible and the plain spelling is the one that is 9 words
 *    off there.
 *
 * 2. THE CONSTRUCT THAT NEEDS A RULING: `isPl(a)`.
 *
 *    In the actor loop the player's own shadow is drawn on the plane
 *    D_8028FBD8.unk4E4 when there is one (0x801A80C0..0x801A8108):
 *        bne $s0,$s3            a != &D_802902D8
 *        lw  $a0,D_802903A4     D_802902D8.unkCC, absolute, for size and alpha
 *        lw  $v0,0xCC($s0)      a->unkCC, off the loop pointer, for the vertices
 *        lw  $a3,0x30($s0)      a->unk30, off the loop pointer
 *    Written `if (a == &D_802902D8 && ...)`, cse1 records the jump's
 *    equivalence a == &D_802902D8 on the fall-through and find_best_addr
 *    then folds EVERY a->member of the block into the absolute address
 *    (measured: `lw $a3,%lo(D_802902D8+0x30)` and `lw $v0,%lo(D_802902D8+0xCC)`,
 *    9 more words wrong). The ROM's two loads off $s0 therefore say cse1 did
 *    NOT have that equivalence, while the compare is still against the
 *    hoisted `la $s3,D_802902D8`. Two spellings give that, both measured
 *    byte-identical over the whole actor loop:
 *      (a) the comparison made by an inline function returning its value
 *          (below): cse1 sees `xor / sltiu / branch on the flag`, records
 *          nothing about `a`, and combine turns it back into `bne $s0,$s3`.
 *          Used in the `||` chain of the loop's first test as well, it still
 *          gives the ROM's `beq $s0,$s3` there.
 *      (b) a block-local `Actor *pl = &D_802902D8;` at the top of the loop
 *          body and `a == pl` at this one test (the `||` chain must keep the
 *          literal: with `a == pl` fold makes it a non-short-circuit OR,
 *          `xor / sltiu / or`).
 *    The ROM shows the mechanism (no jump equivalence) and not which of the
 *    two it was; neither helper has any other trace in the ROM.
 *
 * ---------------------------------------------------------------------------
 * WHAT IS SETTLED (each by exclusion, and all of it is in the body below):
 *
 *  - The fade of an alpha towards its target, three times (bullets, actors,
 *    blob nodes with a step of 10):
 *        if (cur > target)      cur = MAX(target, cur - step);
 *        else if (cur < target) cur = (cur + step < target) ? (u8)(cur + step) : target;
 *    The first arm is a MAX_EXPR with the TARGET first (`move res,target /
 *    slt / bnel / move res,diff`); MAX(cur - step, target) gives the mirror
 *    image. The second arm is NOT a MIN_EXPR: the ROM compares the int sum
 *    and then picks between the BYTE sum of the raw loaded bytes and the raw
 *    target (`addu $v0,$t0,$a1` / `addu $v0,$a3,$zero`), which is a
 *    conditional expression whose arm is not the compared operand -- the
 *    (u8) cast. MIN(cur + step, target) compiles to the MIN_EXPR shape and
 *    loses the two `andi 0xFF` (the QI loads then have one use each and
 *    combine folds them into `lbu`). An if/else of two assignments gives two
 *    stores. With a variable step, `(step + cur < target) ? cur + step :
 *    target` also defeats the MIN (operand_equal_p is order-sensitive), but
 *    the nodes' constant 10 cannot be reordered, so the cast it is.
 *  - func_801A77D8's register arguments are expanded BEFORE the stack ones
 *    (calls.c precomputes them), which is why the shadow pointer is reloaded
 *    once, for the vertex argument only.
 *  - `up` is assigned and never read; the ROM stores it (0x801A8240..4C).
 *    The zero goes through an FP register, so x and z are one chained
 *    assignment.
 *  - The texture load is the SDK's gDPLoadTextureBlock for an IA16 picture,
 *    spelled like src/code_80150110.c's (MIN/MAX in the LoadBlock word).
 *  - Hit.pad0C is a second Vec3f of a collision sphere (the actor loop
 *    passes &unk058[i - 1] + 0xC).
 *
 * Node2 as this function needs it (src/code_801A6820.c's plus four members):
 *     0x10 f32 unk10;  0x20 Src *unk20;  0x5C u8 unk5C;  0x5D u8 unk5D;
 */

typedef struct Pool {
    /* 0x00 */ struct Pool *prev;
    /* 0x04 */ struct Pool *next;
    /* 0x08 */ Actor *unk08;
} Pool;
Pool *func_801B5458(s32 id);

typedef struct Tip {
    /* 0x00 */ struct Tip *prev;
    /* 0x04 */ struct Tip *next;
    /* 0x08 */ Vec3f unk08;
    /* 0x14 */ u8    pad14[0xC];
    /* 0x20 */ f32   unk20;
    /* 0x24 */ Vec3f *unk24;
    /* 0x28 */ u8    pad28[4];
    /* 0x2C */ u8    unk2C;
} Tip;
extern Tip D_802AA918;

static inline s32 isPl(Actor *a) {
    return a == &D_802902D8;
}

void func_801A7B8C(void) {
    Vec3f up;
    Bullet *b;
    Actor *a;
    Pool *e;
    Plat *p;
    Group *g;
    Node2 *n;
    Tip *t;

    if (D_801ED400.enable) {
        gDPSetRenderMode(D_80202240++, 0xC8104B50);
        gDPSetCombine(D_80202240++, 0x1197FF, 0xFFFFFE38);
    } else {
        gDPSetRenderMode(D_80202240++, 0x00504B50);
        gDPSetCombine(D_80202240++, 0x119623, 0xFF2FFFFF);
    }
    {
        Gfx *_g = D_80202240++;
        _g->w0 = 0xBA000E02;
        _g->w1 = 0;
    }
    {
        Gfx *_g = D_80202240++;
        _g->w0 = 0xFD700000;
        _g->w1 = ((Src *)D_80297908)->unk1C;
    }
    {
        Gfx *_g = D_80202240++;
        _g->w0 = 0xF5700000;
        _g->w1 = 0x07000000 | 0 | (2 << 18) | ((((Src *)D_80297908)->unk12 & 0xF) << 14) | 0 | (2 << 8) |
                 ((((Src *)D_80297908)->unk10 & 0xF) << 4) | 0;
    }
    {
        Gfx *_g = D_80202240++;
        _g->w0 = 0xE6000000;
        _g->w1 = 0;
    }
    {
        Gfx *_g = D_80202240++;
        _g->w0 = 0xF3000000;
        _g->w1 = 0x07000000 | ((MIN(((Src *)D_80297908)->unk0C * ((Src *)D_80297908)->unk0E - 1, 0x7FF)) & 0xFFF) << 12 |
                 (((0x800 + MAX(1, ((Src *)D_80297908)->unk0C * 2 / 8) - 1) / MAX(1, ((Src *)D_80297908)->unk0C * 2 / 8)) & 0xFFF);
    }
    {
        Gfx *_g = D_80202240++;
        _g->w0 = 0xE7000000;
        _g->w1 = 0;
    }
    {
        Gfx *_g = D_80202240++;
        _g->w0 = 0xF5700000 | (((((Src *)D_80297908)->unk0C * 2 + 7) >> 3) & 0x1FF) << 9 | 0;
        _g->w1 = 0 | 0 | (2 << 18) | ((((Src *)D_80297908)->unk12 & 0xF) << 14) | 0 | (2 << 8) |
                 ((((Src *)D_80297908)->unk10 & 0xF) << 4) | 0;
    }
    {
        Gfx *_g = D_80202240++;
        _g->w0 = 0xF2000000;
        _g->w1 = 0 | (((((Src *)D_80297908)->unk0C - 1) << 2) & 0xFFF) << 12 | (((((Src *)D_80297908)->unk0E - 1) << 2) & 0xFFF);
    }
    for (b = D_8029F210.sentinel.prev; b != &D_8029F210.sentinel; b = b->prev) {
        if ((b->act.unk28 & 0x100) && b->act.unk18 < 360000.0f) {
            if (b->act.unkCC->unk0C > b->act.unkCC->unk0D) {
                b->act.unkCC->unk0C = MAX(b->act.unkCC->unk0D, b->act.unkCC->unk0C - b->act.unkCC->unk0E);
            } else if (b->act.unkCC->unk0C < b->act.unkCC->unk0D) {
                b->act.unkCC->unk0C = (b->act.unkCC->unk0C + b->act.unkCC->unk0E < b->act.unkCC->unk0D) ? (u8)(b->act.unkCC->unk0C + b->act.unkCC->unk0E) : b->act.unkCC->unk0D;
            }
            if (b->act.unkCC->unk00 != -1.0f) {
                func_801A77D8(&b->act.unk34, &b->act.unkCC->unk04->n, b->act.unkCC->unk08, b->act.unkCC->unk00,
                              b->act.unkCC->unk0C, (Vtx *)&b->act.unkCC->unk10, &D_801ED3E0.xyz);
            }
        }
    }
    for (a = D_8026A148.sentinel.unk00; a != &D_8026A148.sentinel; a = a->unk00) {
        if ((a->unk28 & 0x100) && (a->unk18 < 360000.0f || isPl(a) || a == &D_8029F978)) {
            if (a->unk20 >= 3 && a->unk20 <= 0x3A) {
                if (a->unk18 > 324900.0f) {
                    a->unkCC->unk0D = 0;
                } else {
                    a->unkCC->unk0D = 0xFF;
                }
            }
            if (a->unkCC->unk0C > a->unkCC->unk0D) {
                a->unkCC->unk0C = MAX(a->unkCC->unk0D, a->unkCC->unk0C - a->unkCC->unk0E);
            } else if (a->unkCC->unk0C < a->unkCC->unk0D) {
                a->unkCC->unk0C = (a->unkCC->unk0C + a->unkCC->unk0E < a->unkCC->unk0D) ? (u8)(a->unkCC->unk0C + a->unkCC->unk0E) : a->unkCC->unk0D;
            }
            if (a->unkCC->unk00 != -1.0f && a->unkCC->unk0C != 0) {
                if (isPl(a) && D_8028FBD8.unk4E4 != NULL) {
                    func_801A77D8(&a->unk34, &D_8028FBD8.unk4E4->n, D_802902D8.unkCC->unk08, a->unk30,
                                  D_802902D8.unkCC->unk0C, (Vtx *)&a->unkCC->unk10, &D_8028FBD8.unk4E4->n);
                } else if (a->unkCC->unk50 == 0) {
                    func_801A77D8(&a->unk34, &a->unkCC->unk04->n, a->unkCC->unk08, a->unkCC->unk00, a->unkCC->unk0C,
                                  (Vtx *)&a->unkCC->unk10, &D_801ED3E0.xyz);
                } else {
                    func_801A77D8((Vec3f *)a->unkD8->unk058[a->unkCC->unk50 - 1].pad0C, &a->unkCC->unk04->n,
                                  a->unkCC->unk08, a->unkCC->unk00, a->unkCC->unk0C, (Vtx *)&a->unkCC->unk10,
                                  &D_801ED3E0.xyz);
                }
            }
        }
    }
    if (D_801E7530[0].unk01 == 0x18) {
        e = func_801B5458(0x9F);
        func_801A77D8(&D_802902D8.unk34, &D_802902D8.unkCC->unk04->n, D_802902D8.unkCC->unk08,
                      D_802902D8.unk34.y - e->unk08->unk34.y, D_802902D8.unkCC->unk0C,
                      (Vtx *)&D_802902D8.unkCC->unk10, &D_801ED3E0.xyz);
        if (D_802004E0 > 0) {
            up.x = up.z = 0.0f;
            up.y = 1.0f;
            for (p = D_802904D0.sentinel.unk00; p != &D_802904D0.sentinel; p = p->unk00) {
                if (p->act.unk34.y > e->unk08->unk34.y) {
                    func_801A77D8(&p->act.unk34, &p->act.unkCC->unk04->n, 30.0f, p->act.unk34.y - e->unk08->unk34.y, 200,
                                  (Vtx *)&p->act.unkCC->unk10, &D_801ED3E0.xyz);
                }
            }
        }
    }
    for (g = D_802993A0.next; g != &D_802993A0; g = g->next) {
        for (n = g->unk0C; n != (Node2 *)&g->unk08; n = n->next) {
            if (!(n->unkA8 > 360000.0f)) {
                if (n->unk5C > n->unk5D) {
                    n->unk5C = MAX(n->unk5D, n->unk5C - 10);
                } else if (n->unk5C < n->unk5D) {
                    n->unk5C = (n->unk5C + 10 < n->unk5D) ? (u8)(n->unk5C + 10) : n->unk5D;
                }
                if (n->unk0D != 0 && n->unk50 != -1.0f) {
                    if (n->unkA8 > 324900.0f) {
                        n->unk5D = 0;
                    } else {
                        n->unk5D = 0xFF;
                    }
                    func_801A77D8(&n->unk24, &n->unk54->n, n->unk10 * n->unk20->unk0C * 0.25, n->unk50, n->unk5C,
                                  (Vtx *)&D_801F0238, &D_801ED3E0.xyz);
                }
            }
        }
    }
    if (D_8028FBD8.unk518 != NULL) {
        if (D_8028FBD8.unk518->act.unkCC->unk00 != -1.0f) {
            func_801A77D8(&D_8028FBD8.unk518->act.unk34, &D_8028FBD8.unk518->act.unkCC->unk04->n, D_8029F978.unk30 * 0.85,
                          D_8028FBD8.unk518->act.unkCC->unk00, 0xFF, (Vtx *)&D_801F0238, &D_801ED3E0.xyz);
        }
    }
    for (t = D_802AA918.prev; t != &D_802AA918; t = t->prev) {
        func_801A77D8(&t->unk08, t->unk24, 10.0f, t->unk20, t->unk2C, (Vtx *)&D_801F0238, &D_801ED3E0.xyz);
    }
}
