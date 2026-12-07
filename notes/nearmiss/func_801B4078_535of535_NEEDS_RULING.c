/* func_801B4078 -- src/code_801B4010.c -- 535/535, NEEDS RULING.
 *
 * What a surface does to an actor inside its box (func_801B5F74 calls it every
 * frame, func_801B4D90 for the kind-0xD records, func_8017D0FC in
 * src/code_80179810.c): classifies it (stats unk09 = 1 above, 2 afloat, 3
 * under, 4 for an actor with flag 0x200000), adds the current, damps it,
 * splashes, lifts a floater and, on the way out, bleeds off the vertical
 * speed. Every literal of its pool comes out of this source in the ROM's
 * order (25 entries, 0x8010BAE4..0x8010BB78).
 *
 * To score either body: put it in src/code_801B4010.c in place of the
 * pragma (the types and prototypes it needs are already in that file) and
 *     bash notes/code_8010E0D0/cc.sh src/code_801B4010.c o.o
 *     python notes/code_8010E0D0/rcmp.py o.o func_801B4078
 * BODY A below is byte-exact that way (535/535, every relocation resolved)
 * AND through the link: swapped in for the pragma, `make verify` reported
 * "OK  build matches baserom byte-for-byte" (34.20%), pool included. It was
 * then taken out again; the tree has the pragma. BODY B, the same function
 * without the construct, is 531/535 and the right length.
 *
 * (rcmp.py and try_match.sh both stop at the first `jr $ra`. The 537 words
 * spimdisasm used to give this function included the empty function behind
 * it, func_801B48D4, which is C in the source file now and declared in
 * linker_scripts/symbol_addrs.txt. The first linked try of BODY A, before
 * that was noticed, was two words short and moved the whole image.)
 *
 * ---------------------------------------------------------------------------
 * THE CONSTRUCT
 *
 * One statement: a block-local pointer to the player's actor, assigned at the
 * head of the "ball or type 4" block and read ONCE (the second read of the
 * same member, two lines down, has to be the plain global). A single-use
 * local holding an address literal is on the contract's forbidden list.
 *
 * WHAT THE ROM SHOWS (0x801B47D0..0x801B47F0)
 *
 *     801B47D0  lui/addiu $a1, D_8029F978
 *     801B47D8  beq   $s0,$a1, 0x801B47F4     a == ball: straight to the mode test
 *     801B47E0  lh    $v1,0x20($s0)
 *     801B47E4  bnel  $v1,$v0, 0x801B486C     not type 4 either: the else arm
 *     801B47EC  bne   $s0,$a1, 0x801B4820     a == ball AGAIN, same register
 *     801B47F4  ...mode test...
 *
 * Three facts: (1) the ball's address is in one register across both
 * compares; (2) the second compare is there at all, although on the only path
 * that reaches it the first one has just failed; (3) the first branch goes
 * past the second compare.
 *
 * WHY THAT NEEDS A STATEMENT IN FRONT OF THE SECOND COMPARE
 *
 * Read from the -da dumps (`.jump`, `.cse`) of both bodies:
 *
 *  - toplev runs thread_jumps() before cse1. With `if (A || B) { if (A &&
 *    ...` and nothing between the block's label and the second `A`, it walks
 *    back from both branches, finds `tmp = &D_8029F978` on each side, reaches
 *    the label and redirects the first branch past the second compare. The
 *    label then has no user and is deleted, the second compare is reached by
 *    fall-through only, cse1 knows `a != ball` there (record_jump_equiv) and
 *    folds it into a jump. That is BODY B: `j` where the ROM has `bne`, and
 *    the address dead after the first compare, so it sits in $v0 (4 words).
 *  - with ONE real insn between the label and the second compare's operand,
 *    the backward walk meets that insn on one side and the previous jump on
 *    the other and gives up (jump.c, thread_jumps: "if either of these is not
 *    a normal insn ... we fail"). The label stays. cse1 carries its table
 *    over the skipped `|| B` test (-fcse-skip-blocks, the AROUND case), so
 *    the second `&D_8029F978` becomes the first one's register -- fact (1) --
 *    but nothing is known about `a` at a label, so the compare stays -- fact
 *    (2). The second thread_jumps(), after cse2, then finds identical
 *    operands and redirects the first branch -- fact (3).
 *
 * So the ROM's source had a statement there that compiled to an insn at
 * expand and to nothing by the end. A statement whose result is never used
 * is not emitted at all (measured: `st = a->unkD4;` unused gives BODY B's
 * bytes), so it assigned a variable that is read afterwards, and every read
 * folded away. What it was the ROM cannot say. Scored:
 *
 *   BODY B, nothing there                                         531/535
 *   `Actor *ball = &D_8029F978;` read by BOTH compares            531/535
 *        (same register on both sides: thread_jumps succeeds at once)
 *   `ball` read by the first compare, the literal in the second   535/535
 *   the literal in the first, `ball` in the second                535/535
 *   `Actor *g = &D_802902D8;` read by the first mode test only    535/535  (BODY A)
 *   `g` read by both mode tests                                   533/535, 536 words
 *        (the second is behind a label; `g` survives in $a2)
 *   `Stats **gs = &D_802902D8.unkD4;` read by both                531/535
 *   `Stats *st = a->unkD4;` read by the store in the 0.8 arm      533/535
 *        (the compare is right; `st` then holds $a0 across the reload at
 *        0x801B481C, which the ROM makes into $a0: lw $v0 / lbu 9($v0))
 *   `st` read by the unk09 test as well                           534 words, no reload
 *   the three tests restructured (nested, negated, one `&&`)      522..531/535
 *   `Actor *ball = &D_8029F978;` declared INSIDE the block and
 *        read by the second compare                               535/535
 *   an inline `isBall(a)` (return a == &D_8029F978) at BOTH       531/535
 *   the same inline at the first compare only, or the second only 535/535
 *   an inline `floats(a)` for the whole `a == ball || type 4`     523..525/535, 542+ words
 *
 * Every byte-exact row is the same thing: the two tests of `a == ball` do
 * NOT expand to the same insns, so the first thread_jumps() cannot pair
 * them, and whatever made them differ folds away in cse. Written the same
 * way twice (literal twice, variable twice, inline twice) they always pair
 * and the second compare is lost. So the original spelled the two tests
 * differently, or had a statement between them; which, the ROM cannot say.
 * The `st` row is the only one that reads like ordinary code and it is two
 * words off. Nothing in the ROM shows an out-of-line `isBall`.
 *
 * ---------------------------------------------------------------------------
 * RE-MEASURED 2026-12-07 (feat/allc-high), independently of the table above.
 * Each row is the whole function under tools/try_match.sh (SN cc1 build 0001,
 * -G0, the flags given), scored LCS against the ROM's 535 words; the body is
 * BODY B with only the two tests of the "ball or type 4" block respelled.
 *
 *   spelling of the two tests                                   flags   LCS
 *   ----------------------------------------------------------  -----  -------
 *   BODY B: `a == &D_8029F978` twice (the plain spelling)        -O2    531/535
 *   the same                                                     -O3    531/535
 *   second test with the operands swapped (`&D_8029F978 == a`)   -O2    531/535
 *   one flag local, `isBall = (a == &D_8029F978)`, read twice    -O2    531/535
 *   a static `isBall(a)` called at both, no `inline` keyword     -O2    518/535  (two jals)
 *   the same, expanded by -O3's -finline-functions               -O3    531/535
 *   the second test repeated, `a == ball && a == ball && mode`   -O2    531/535
 *      (what func_801B2B58 in src/code_801AE510.c needs for ITS
 *      doubled branch; it is not the mechanism here)
 *   the second test by type, `a->unk20 != 4 && mode == 0xE`      -O2    523/535
 *   the outer test the other way round, type first               -O2    522/535
 *   the inner if/else negated (`a != ball || mode != 0xE`)       -O2    524/535
 *   the inner block nested on `a == ball`, its else arm twice    -O2    513/535
 *   BODY A: `Actor *g = &D_802902D8`, read by the first mode
 *      test only                                                 -O2    535/535
 *   block-local `Actor *ball = &D_8029F978`, read by the second
 *      compare only (the first compare keeps the literal)        -O2    535/535
 *
 * RESULT. No plain spelling is byte-exact, at -O2 or at -O3 (this object is
 * byte-identical at -O3 with its `inline` keywords deleted, so -O3 is a real
 * candidate for its flags; it changes nothing in this function, because the
 * object has no earlier function this one could have had expanded into it:
 * only func_801B4010 and func_801B4030 stand above it). Every plain row is
 * the same four words: `j` for the ROM's `bne $s0,$a1` at 0x801B47EC, and
 * the ball's address in $v0 for $a1 at 0x801B47D0..D8.
 * WHAT THE ROM REQUIRES, AND WHAT IT DOES NOT. Required, by the exclusion in
 * the section above and by these rows: the two tests of `a == ball` did not
 * expand to the same insn sequence. Not required: any particular statement.
 * The two byte-exact rows put a different single-use address local in a
 * different place and give the same bytes, and neither local leaves an
 * instruction, a register or a frame slot behind that the ROM could show.
 * So the ROM demonstrates a difference in kind between the two tests and
 * cannot identify the construct -- the same situation as `i += nv;` in
 * func_801BA84C, without that statement's resemblance to a neighbour.
 *
 * WHAT ELSE THE ROM DECIDED (both bodies)
 *
 *  - `t` for the lift is not `lo`: reusing `lo` moves the sum into $f20 and
 *    swaps lo and hi over the whole function (514/535);
 *  - the classification is an if / else-if chain storing in every arm. As
 *    one conditional expression the pointer is copied and the branches are
 *    the other way round (524/535); through an `s32 st` local the store
 *    reloads unkD4 (522/535);
 *  - inside `if (a == &D_8029F978)` the ROM addresses the ball absolutely
 *    (0x8029F9A8, 0x8029F9D0, ...): that is cse folding `a->` once it knows
 *    what `a` is, not a second spelling. Behind the labels at 0x801B46BC and
 *    0x801B481C it is back to 0x58($s0);
 *  - func_801B52BC's fourth argument is `(s32)(a->unk30 / 8.0f + 1.0f)`
 *    converted back (trunc.w.s / cvt.s.w at 0x801B439C);
 *  - func_801B33A0 (src/code_801AE510.c: the plane of the four in unkD8 with
 *    the largest second float) hands back a pointer that goes straight to
 *    func_80148D0C as a vector: the planes open with their normal;
 *  - the offset `a->unk30 / a->unkD0->unk2C` is written out in both
 *    subtractions; through a temporary the two results swap registers
 *    (525/535);
 *  - `up` is three stores (x and z as `sw $zero`); the chain
 *    `up.x = up.z = 0.0f` builds the zero in an FP register (536 words).
 *    x, z, y and x, y, z are the same bytes;
 *  - func_80147000 is called once, with the integer 10.
 */

/* ---- BODY A: 535/535, with the construct -------------------------------- */
#if 0
void func_801B4078(NodeJ *n, Actor *a, s32 arg2) {
    Vec3f up;
    Vec3f *plane;
    s32 idx;
    f32 lo;
    f32 hi;
    f32 t;

    if (a->unkD0 != NULL) {
        lo = a->unk34.y - a->unk30 / a->unkD0->unk2C;
        hi = a->unk40.y - a->unk30 / a->unkD0->unk2C;
    } else {
        lo = a->unk34.y;
        hi = a->unk40.y;
    }
    if (lo < n->unk30) {
        if (a->unkCC != NULL && a->unkCC->unk00 == -1.0f) {
            return;
        }
        if (a->unkD4 != NULL) {
            if (a->unk28 & 0x200000) {
                a->unkD4->unk09 = 4;
            } else if (n->unk30 < a->unk34.y) {
                a->unkD4->unk09 = 1;
            } else if (a->unk34.y + a->unk30 / 2.0f < n->unk30) {
                a->unkD4->unk09 = 3;
            } else {
                a->unkD4->unk09 = 2;
            }
        }
        if (a->unkD4 != NULL && a->unkD4->unk09 == 3 && a == &D_802902D8 && D_802004E0 % 10 == 0) {
            if (func_80147000(10) < 5) {
                up.x = 0.0f;
                up.z = 0.0f;
                up.y = 1.0f;
                func_801B66D4(0x14, &a->unk34, &up, 0, 0);
            }
        }
        if (arg2) {
            a->unk58.x += n->unk24.x;
            a->unk58.y += n->unk24.y;
            a->unk58.z += n->unk24.z;
        }
        if (!(a->unk28 & 0x200000)) {
            if (a->unk34.y < n->unk30) {
                a->unk58.x *= 0.8;
                a->unk58.z *= 0.8;
            }
            a->unk58.y *= 0.85;
            if ((a->unk28 & 0x4000) && a->unkD8->unk000[0] == NULL) {
                a->unkAC.w *= 0.9;
            }
            return;
        }
        if (a->unkD8 != NULL) {
            if (a->unkD8->unk188 == 0 || a->unkD8->unk000[0] == NULL) {
                if (n->unk30 - 2.0f < hi && lo <= n->unk30 - 2.0f) {
                    func_801B52BC(a->unk34.x, n->unk30, a->unk34.z, (s32)(a->unk30 / 8.0f + 1.0f), 2, NULL, D_80297BF0, 0x400);
                    if (a == &D_8029F978) {
                        func_80178134(3, &a->unk34, 0x28, 0x80);
                    }
                }
            } else if (a->unk58.y < 0.0f && a->unk34.y < n->unk30) {
                func_801B33A0(a, &plane, &idx);
                func_80148D0C(&a->unk58, plane, -D_801ED680 / 2.0f);
            }
        }
        if (n->unk30 <= hi) {
            if (a->unk28 & 0x80) {
                a->unk24 = 1;
                return;
            }
            if (a->unkD4 != NULL) {
                a->unkD4->unk0A = 1;
            }
            if (a == &D_8029F978) {
                if (D_802902D8.unkD4->unk04 == 0xE) {
                    if (a->unk34.y + a->unk30 / 2.0f < n->unk30) {
                        a->unk58.x *= 0.4;
                        a->unk58.y *= 0.4;
                        a->unk58.z *= 0.4;
                    } else {
                        a->unk58.x *= 0.8;
                        a->unk58.y *= 0.8;
                        a->unk58.z *= 0.8;
                    }
                    return;
                }
                if (D_802902D8.unkD4->unk04 != 0x14 && D_802902D8.unkD4->unk04 != 3) {
                    if (-a->unk58.y * 1.3 < a->unk74 && sqrtf(a->unk58.x * a->unk58.x + a->unk58.z * a->unk58.z) > 5.0f) {
                        func_801B52BC(a->unk34.x, n->unk30, a->unk34.z, 2.0f, 1, NULL, D_80297BF0, 0x400);
                        a->unk58.x *= 0.8;
                        a->unk58.z *= 0.8;
                        a->unk58.y = -a->unk58.y * 0.6;
                        return;
                    }
                }
            }
            a->unk58.x *= 0.7;
            a->unk58.y *= 0.5;
            a->unk58.z *= 0.7;
        } else {
            a->unk58.x *= 0.9;
            a->unk58.z *= 0.9;
            t = (n->unk30 - lo) / 5.0f + D_801ED680 / 3.0f;
            a->unk58.y = a->unk58.y + MIN(t, D_801F1B00);
        }
    } else if ((a->unk28 & 0x200000) && hi < n->unk30 && a->unkD4 != NULL && a->unkD4->unk0A != 0) {
        if (a == &D_8029F978 || a->unk20 == 4) {
            Actor *g = &D_802902D8;     /* THE CONSTRUCT TO RULE ON; see the header */

            if (a == &D_8029F978 && g->unkD4->unk04 == 0xE) {
                func_80167604(0xF);
            } else if (a->unkD4->unk09 != 0) {
                if (a->unk20 == 4 || D_802902D8.unkD4->unk04 != 0xE) {
                    a->unkD4->unk0A = 0;
                    a->unk58.y *= 0.8;
                }
            }
        } else {
            a->unkD4->unk0A = 0;
            a->unk58.y *= 0.6;
        }
        if (a->unk58.y > 3.0f) {
            a->unk58.y = 3.0f;
        }
    }
}
#endif

/* ---- BODY B: 531/535, without it (admissible) --------------------------- */
void func_801B4078(NodeJ *n, Actor *a, s32 arg2) {
    Vec3f up;
    Vec3f *plane;
    s32 idx;
    f32 lo;
    f32 hi;
    f32 t;

    if (a->unkD0 != NULL) {
        lo = a->unk34.y - a->unk30 / a->unkD0->unk2C;
        hi = a->unk40.y - a->unk30 / a->unkD0->unk2C;
    } else {
        lo = a->unk34.y;
        hi = a->unk40.y;
    }
    if (lo < n->unk30) {
        if (a->unkCC != NULL && a->unkCC->unk00 == -1.0f) {
            return;
        }
        if (a->unkD4 != NULL) {
            if (a->unk28 & 0x200000) {
                a->unkD4->unk09 = 4;
            } else if (n->unk30 < a->unk34.y) {
                a->unkD4->unk09 = 1;
            } else if (a->unk34.y + a->unk30 / 2.0f < n->unk30) {
                a->unkD4->unk09 = 3;
            } else {
                a->unkD4->unk09 = 2;
            }
        }
        if (a->unkD4 != NULL && a->unkD4->unk09 == 3 && a == &D_802902D8 && D_802004E0 % 10 == 0) {
            if (func_80147000(10) < 5) {
                up.x = 0.0f;
                up.z = 0.0f;
                up.y = 1.0f;
                func_801B66D4(0x14, &a->unk34, &up, 0, 0);
            }
        }
        if (arg2) {
            a->unk58.x += n->unk24.x;
            a->unk58.y += n->unk24.y;
            a->unk58.z += n->unk24.z;
        }
        if (!(a->unk28 & 0x200000)) {
            if (a->unk34.y < n->unk30) {
                a->unk58.x *= 0.8;
                a->unk58.z *= 0.8;
            }
            a->unk58.y *= 0.85;
            if ((a->unk28 & 0x4000) && a->unkD8->unk000[0] == NULL) {
                a->unkAC.w *= 0.9;
            }
            return;
        }
        if (a->unkD8 != NULL) {
            if (a->unkD8->unk188 == 0 || a->unkD8->unk000[0] == NULL) {
                if (n->unk30 - 2.0f < hi && lo <= n->unk30 - 2.0f) {
                    func_801B52BC(a->unk34.x, n->unk30, a->unk34.z, (s32)(a->unk30 / 8.0f + 1.0f), 2, NULL, D_80297BF0, 0x400);
                    if (a == &D_8029F978) {
                        func_80178134(3, &a->unk34, 0x28, 0x80);
                    }
                }
            } else if (a->unk58.y < 0.0f && a->unk34.y < n->unk30) {
                func_801B33A0(a, &plane, &idx);
                func_80148D0C(&a->unk58, plane, -D_801ED680 / 2.0f);
            }
        }
        if (n->unk30 <= hi) {
            if (a->unk28 & 0x80) {
                a->unk24 = 1;
                return;
            }
            if (a->unkD4 != NULL) {
                a->unkD4->unk0A = 1;
            }
            if (a == &D_8029F978) {
                if (D_802902D8.unkD4->unk04 == 0xE) {
                    if (a->unk34.y + a->unk30 / 2.0f < n->unk30) {
                        a->unk58.x *= 0.4;
                        a->unk58.y *= 0.4;
                        a->unk58.z *= 0.4;
                    } else {
                        a->unk58.x *= 0.8;
                        a->unk58.y *= 0.8;
                        a->unk58.z *= 0.8;
                    }
                    return;
                }
                if (D_802902D8.unkD4->unk04 != 0x14 && D_802902D8.unkD4->unk04 != 3) {
                    if (-a->unk58.y * 1.3 < a->unk74 && sqrtf(a->unk58.x * a->unk58.x + a->unk58.z * a->unk58.z) > 5.0f) {
                        func_801B52BC(a->unk34.x, n->unk30, a->unk34.z, 2.0f, 1, NULL, D_80297BF0, 0x400);
                        a->unk58.x *= 0.8;
                        a->unk58.z *= 0.8;
                        a->unk58.y = -a->unk58.y * 0.6;
                        return;
                    }
                }
            }
            a->unk58.x *= 0.7;
            a->unk58.y *= 0.5;
            a->unk58.z *= 0.7;
        } else {
            a->unk58.x *= 0.9;
            a->unk58.z *= 0.9;
            t = (n->unk30 - lo) / 5.0f + D_801ED680 / 3.0f;
            a->unk58.y = a->unk58.y + MIN(t, D_801F1B00);
        }
    } else if ((a->unk28 & 0x200000) && hi < n->unk30 && a->unkD4 != NULL && a->unkD4->unk0A != 0) {
        if (a == &D_8029F978 || a->unk20 == 4) {
            if (a == &D_8029F978 && D_802902D8.unkD4->unk04 == 0xE) {
                func_80167604(0xF);
            } else if (a->unkD4->unk09 != 0) {
                if (a->unk20 == 4 || D_802902D8.unkD4->unk04 != 0xE) {
                    a->unkD4->unk0A = 0;
                    a->unk58.y *= 0.8;
                }
            }
        } else {
            a->unkD4->unk0A = 0;
            a->unk58.y *= 0.6;
        }
        if (a->unk58.y > 3.0f) {
            a->unk58.y = 3.0f;
        }
    }
}
