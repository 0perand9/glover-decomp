/*
 * func_801A7B8C (src/code_801A6820.c) -- the shadow pass.
 *
 * STATUS: BYTE-EXACT THROUGH THE LINK, HELD FOR A RULING. 615/615 under
 * try_match at -O2 -G0 and at -O3 -G0, and with the body in the tree
 * `make verify` -> "OK  build matches baserom byte-for-byte" (sha1
 * 270be17b3c8da9b88a7b99c2a545b0bce16837f4, coverage 72.47% -> 72.72%;
 * objcheck: 1 of 170 objects differs, this one). 2026-12-07, round 3.
 * The pragma stays. To land it: git apply
 * notes/nearmiss/func_801A7B8C_integration.patch (the body below in place of
 * the pragma, and four members added to this file's Node2: unk10, unk20,
 * unk5C, unk5D).
 *
 * WHAT NEEDS THE RULING: one local, `Actor *pl`, and the statement
 *
 *     pl = &D_802902D8;
 *
 * written first in the body of the bullet loop, where nothing reads it, and
 * first in the body of the actor loop, where `a == pl` reads it twice. It is
 * the only construct in the function that is not plain. Rounds 1 and 2 had
 * the function at 605/615 with an inline `isPl(a)` (not admissible) and one
 * loop.c decision open; one variable closes both.
 *
 * ---------------------------------------------------------------------------
 * 1. WHAT THE ROM REQUIRES IN THE ACTOR LOOP: a compare against a register
 *    cse1 knows nothing about.
 *
 *      0x801A80C0  bne $s0,$s3        a against &D_802902D8 ($s3: la at
 *                                     0x801A7F94, behind the loop's entry test)
 *      0x801A80D4  lw  $a0,D_802903A4 D_802902D8.unkCC, absolute
 *      0x801A80E8  lw  $v0,0xCC($s0)  a->unkCC, off the loop pointer
 *      0x801A8100  lw  $a3,0x30($s0)  a->unk30, off the loop pointer
 *
 *    `if (a == &D_802902D8 && ...)`: cse.c's record_jump_cond merges `a`
 *    into the class of the register just loaded with the symbol, and
 *    find_best_addr then folds EVERY a->member of the block to an absolute
 *    address. Measured (LCS of 615 / built):
 *        a == &D_802902D8 && plane != NULL           589 / 620
 *        plane != NULL && a == &D_802902D8           588 / 620  (and the
 *                                                    ROM tests `a` first)
 *        &D_802902D8 == a && ...                     589 / 620
 *        the same, every member of the call a->      589 / 620
 *    The equal path's loads off $s0 therefore mean the jump recorded an
 *    equality with a register whose value cse did not have in that block.
 *    Two spellings give it, byte-identical over the whole actor loop:
 *      (a) an inline `isPl(a)` returning the comparison (xor / sltiu at
 *          cse1, turned back into bne by combine). No trace of it in the
 *          ROM; rounds 1 and 2.
 *      (b) a variable holding the address, assigned in an earlier block.
 *          Where: IN the loop's body. The ROM's `la $s3` stands behind the
 *          loop's entry test (0x801A7F8C), which is where loop.c puts what
 *          it moves out; assigned ahead of the loop it would stand in front
 *          of that test (measured in the for's first clause: 599 / 620).
 *    The first test's `beq $s0,$s3` (0x801A7FD8) is the same register either
 *    way: with the literal there, cse1 knows what `pl` holds in the body's
 *    first block and uses it. Written `a == pl`, the pair must be
 *    parenthesised, `far || (a == pl || a == &D_8029F978)`: unparenthesised
 *    the right operand of the first `||` is a comparison of two simple
 *    operands and fold-const makes the OR unconditional (606 / 618). Both
 *    are 615/615; the body below reads `pl` at both tests.
 *
 * 2. WHAT THE ROM REQUIRES IN THE BULLET LOOP: something loop.c moved out
 *    and flow deleted.
 *
 *    The ROM rebuilds all four of that loop's constants on every pass:
 *    360000.0f (0x801A7EA0), -1.0f (0x801A7F1C), &D_801ED3E0 (0x801A7F44)
 *    and the list head (0x801A7F70). gcc-2.7.2.3/loop.c, move_movables:
 *        moved  iff  threshold * savings * lifetime >= insn_count   (:1631)
 *        threshold = (loop_has_call ? 1 : 2) * (1 + n_non_fixed_regs) = 61
 *        threshold -= 3 after every register moved                  (:1719)
 *    A constant used once has savings 1 and lifetime 1. Calibrated on this
 *    loop by padding it with `global = 0;` statements (round 1): 60 insns
 *    moved, 61 moved, 62 "not desirable".
 *    The plain loop is 59 insns after cse1, so its first movable, the
 *    360000.0f, is moved to $f20 and the frame grows 8 bytes (605 / 618);
 *    the next sees 58 < 59 and stays. For the ROM's code the 360000.0f must
 *    have been refused, and there are exactly two ways:
 *      (i)  insn_count >= 62: three or more insns that are there when
 *           loop.c runs and leave no instruction. Rounds 1 and 2 looked for
 *           these and found none that keeps the code (table below).
 *      (ii) threshold already down to 58: ONE movable ahead of the
 *           360000.0f that IS moved, and whose moved insn leaves nothing.
 *           It leaves nothing only if it is dead, and it survives cse1's
 *           dead-insn sweep (delete_dead_from_cse counts uses over the whole
 *           function) only if its register is read somewhere else: a
 *           variable of the function, assigned an invariant here and read
 *           in another place. flow then deletes the moved insn.
 *    (ii) is the first statement of the bullet loop's body below. The .loop
 *    dump: "Loop from 440 to 636: 60 real insns. Insn 452: regno 79 (life
 *    236), global move-insn savings 1 halved since already moved  moved",
 *    then "not desirable" for all four constants. Where: unconditionally at
 *    the top. Inside the `if` loop.c does not move a user variable's set
 *    and the 360000.0f goes out again (605 / 618).
 *    That the ROM's source could hold an assignment nothing reads is not
 *    an assumption: this function has one that could not vanish, `up`
 *    (stored at 0x801A8240..4C, read by nothing).
 *
 * 3. WHY ONE VARIABLE. (1) needs a variable holding &D_802902D8, assigned
 *    in the actor loop's body. (2) needs a variable of the function assigned
 *    an invariant at the top of the bullet loop's body and not read there.
 *    The body below uses the same one for both. What the ROM does not say:
 *    that it was the same variable, or which invariant (2)'s was. Measured
 *    with (1) left to the inline isPl and (2) done by `a = &D_802902D8;`
 *    in the bullet loop (`a` being the actor loop's variable): 615 / 615 as
 *    well. So the ruling is on the kind, as with `i += nv;` in
 *    func_801BA84C: an assignment the ROM requires and flow deleted.
 *
 * MEASURED, bullet loop (insns after cse1 / what loop.c did / LCS of 615):
 *    plain, as the body below without the first statement   59  360000.0f moved   605
 *    + `pl = &D_802902D8;` first in the body                60  pl moved, rest stay 615
 *    + the same, inside the `if`                            60  360000.0f moved   605
 *    + the same, in the for's first clause                  59  360000.0f moved   599
 *    + `a = &D_802902D8;` first in the body (isPl inline)   60  a moved, rest stay  615
 *    `Actor *a = &b->act;` and a-> spellings                60  360000.0f moved   596
 *        (`a` stays live behind the first label: addiu $s0,$s1,8)
 *    the exit test as an inline predicate                   62  nothing moved     599
 *        (jump.c does not duplicate an exit test holding a block note:
 *        the loop is entered at the top and closed with a `j`)
 *    the flag test as an inline returning the masked word   59  360000.0f moved   605
 *    the same returning `!= 0`                              60  360000.0f moved   603
 *    `& 0xFF` on the alpha argument                         59  360000.0f moved   605
 *  and from rounds 1 and 2: the fade as an inline taking the ActShad (one
 *  pointer pseudo, both constants moved); inline predicates for either float
 *  test (62, but the 0/1 is materialised: bc1t / li 1 / move 0 / beqz); the
 *  height read into a local first (59, 599); the list walked with a saved
 *  link (60, 575); a static wrapper for the draw at -O3 (59, 597).
 *
 * What is settled about the rest is in the comment on the function.
 *
 * TO SCORE IT WITHOUT INTEGRATING: prepend src/code_801A6820.c's head
 * (everything above func_801A6820) with Node2 given `f32 unk10` at 0x10,
 * `Src *unk20` at 0x20 and `u8 unk5C, unk5D` at 0x5C, and a prototype for
 * func_801A77D8; then tools/try_match.sh <file> func_801A7B8C '-O2 -G0'.
 */

/* A water surface, src/code_801B4010.c's NodeJ as far as this file reads it:
 * the actor it moves with. func_801B5458 finds one by id. */
typedef struct Pool {
    /* 0x00 */ struct Pool *prev;
    /* 0x04 */ struct Pool *next;
    /* 0x08 */ Actor *unk08;
} Pool;
Pool *func_801B5458(s32 id);

/* A record of the list at D_802AA918 (src/code_80182090.c's Decal, whose
 * shadows these are): a position, a height, the normal it lies on and an
 * opacity. */
typedef struct Tip {
    /* 0x00 */ struct Tip *prev;
    /* 0x04 */ struct Tip *next;
    /* 0x08 */ Vec3f unk08;
    /* 0x14 */ u8    pad14[0xC];
    /* 0x20 */ f32   unk20;
    /* 0x24 */ Vec3f *unk24;
    /* 0x28 */ u8    pad28[4];
    /* 0x2C */ u8    unk2C;         /* lbu at 0x801A84D8 */
} Tip;
extern Tip D_802AA918;

/* The shadow pass: binds the shadow picture (D_80297908, an IA16 block
 * load) and draws a shadow quad with func_801A77D8 under every bullet, every
 * actor, the player's water-level shadow and the platforms above the water
 * in level 0x18, every blob node, the actor at D_8028FBD8.unk518 and every
 * record of D_802AA918. A shadow's opacity (unk0C) moves towards its target
 * (unk0D) by unk0E a frame, the nodes' by 10; actors of kinds 3..0x3A and
 * the nodes lose their shadow beyond 570 units (324900 is 570 squared) and
 * nothing further than 600 is drawn, the player and the ball excepted. The
 * player's own shadow lies on the plane D_8028FBD8.unk4E4 when there is one,
 * and an actor whose shadow names a hit sphere (unk50) has it under that.
 *
 * What the ROM fixes that is not obvious:
 *  - The fade, three times:
 *        if (cur > target)      cur = MAX(target, cur - step);
 *        else if (cur < target) cur = (cur + step < target) ? (u8)(cur + step) : target;
 *    The first arm is a MAX_EXPR with the TARGET first (move res,target /
 *    slt / bnel / move res,diff); MAX(cur - step, target) is the mirror
 *    image. The second is NOT a MIN_EXPR: the ROM compares the int sum and
 *    then picks between the BYTE sum of the raw loaded bytes and the raw
 *    target (addu $v0,$t0,$a1 / addu $v0,$a3,$zero), a conditional whose arm
 *    is not the compared operand -- the (u8) cast. MIN(cur + step, target)
 *    loses the two `andi 0xFF`; an if/else of two assignments is two stores.
 *  - func_801A77D8's register arguments are expanded before the stack ones,
 *    which is why the shadow pointer is reloaded once, for the vertices.
 *  - `up` is assigned and never read; the ROM stores it (0x801A8240..4C).
 *    The zero goes through an FP register, so x and z are one chain.
 *  - The picture is bound with the SDK's gDPLoadTextureBlock, spelled like
 *    src/code_80150110.c's (MIN and MAX in the LoadBlock word).
 *  - Hit.pad0C is a sphere's second vector (the actor loop passes it).
 *  - `pl`. Two things in the ROM, one variable:
 *    (1) the actor loop. At 0x801A80C0 the actor is compared with a
 *        register holding &D_802902D8 ($s3, loaded ahead of the loop at
 *        0x801A7F94) and on the equal path its members are still read off
 *        the loop pointer (lw 0xCC($s0), lw 0x30($s0), addiu $a0,$s0,0x34).
 *        Compared with the address itself, cse records a == &D_802902D8 at
 *        the jump and folds every a->member behind it into an absolute
 *        address (589 of the 615 instructions). So what `a` is compared with
 *        was a register whose value cse did not know there: a variable, set
 *        in an earlier block. It is set in the loop's body and not ahead of
 *        the loop, since the load stands behind the loop's entry test, where
 *        loop.c puts what it moves (set in the for's first clause: 599).
 *        Unparenthesised in the first test, `a == pl` is two simple operands
 *        and fold makes the OR unconditional (606).
 *    (2) the bullet loop. It rebuilds all four of its constants every pass
 *        (360000.0f at 0x801A7EA0, -1.0f at 0x801A7F1C, &D_801ED3E0 at
 *        0x801A7F44, the list's head at 0x801A7F70). loop.c moves a constant
 *        out of a loop that calls while 61 - 3 * (already moved) >= the
 *        loop's instruction count, and this loop has 59 without the
 *        assignment: the 360000.0f is then moved to $f20 (605 of 615, a
 *        frame 8 bytes larger). With `pl` assigned first in the body the
 *        assignment is what loop.c moves (60 instructions; then 58 < 60 for
 *        the rest), and flow deletes it, nothing in or behind the loop
 *        reading it before the actor loop assigns it again. Assigned inside
 *        the `if` it is not moved and the constant is (605). */
void func_801A7B8C(void) {
    Vec3f up;
    Bullet *b;
    Actor *a;
    Pool *e;
    Plat *p;
    Group *g;
    Node2 *n;
    Tip *t;
    Actor *pl;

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
        pl = &D_802902D8;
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
        pl = &D_802902D8;
        if ((a->unk28 & 0x100) && (a->unk18 < 360000.0f || (a == pl || a == &D_8029F978))) {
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
                if (a == pl && D_8028FBD8.unk4E4 != NULL) {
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
