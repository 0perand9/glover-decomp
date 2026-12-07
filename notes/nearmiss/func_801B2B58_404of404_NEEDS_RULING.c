/*
 * func_801B2B58 (src/code_801AE510.c) -- 404/404, BYTE-EXACT THROUGH THE
 * LINK, NEEDS RULING. Not landed; the tree has the pragma.
 *
 * What it is: the ball's spin from its motion (dx, dz). A rolling ball
 * (flag 0x4000) touching a surface turns about the axis plane x direction,
 * by distance / radius, where the distance is its movement relative to the
 * platform it stands on, with the component along the surface normal taken
 * out and scaled down on slippery surface kinds; the new rotation is blended
 * into the old on those. In the air it spins about the horizontal axis
 * across its path. Without the flag it turns its heading instead.
 *
 * The body below went into src/code_801AE510.c in place of the pragma as it
 * stands (the types it needs -- Plane.n, ActCol.unk054 and unk178[4], and
 * func_801B33A0 over Actor/Plane -- ARE landed, byte-neutral) and
 * `make verify` reported "OK  build matches baserom byte-for-byte", pool
 * included (1.0f, 3.0f, 1.0f, 3.0f, 0.999, 0.1, 4.712388981). It was then
 * taken out again.
 *
 * ---------------------------------------------------------------------------
 * THE CONSTRUCT: the second `if (k >= 0.0f)`, marked below. It is dead as
 * compiled: the test directly above it has just succeeded.
 *
 * WHAT THE ROM SHOWS (0x801B2C20..0x801B2C38):
 *
 *     801B2C20  c.le.s $f26,$f2        0.0f <= k
 *     801B2C28  bc1f   0x801B2C38      not so: go on
 *     801B2C30  bc1t   0x801B3168      so: return
 *     801B2C38  ...
 *
 * Two conditional branches on ONE compare, the first to the instruction
 * behind the second. This is the only place in the whole ROM with that shape
 * (scanned: bc1f/bc1t +3, nop, the opposite branch, nop -- one hit).
 *
 * WHY THAT IS TWO TESTS IN THE SOURCE. A single `if (k >= 0.0f) return;`
 * expands to "if (!c) goto L; goto RET; L:", which jump.c inverts into one
 * `bc1t RET` -- measured: that body is 402 instructions, and every one of
 * them is the ROM's; the only difference is the missing `bc1f` and its nop.
 * For the first branch to survive, something conditional has to stand
 * between it and the `goto RET` when jump.c looks, and by the end it has to
 * be a branch on the same condition code with no compare of its own: a
 * second test of the same comparison, whose compare cse deletes as a no-op
 * (the fcc already holds it) but whose jump it cannot fold (on the
 * fall-through of an FP branch cse records nothing about the fcc).
 * Measured, all else equal:
 *
 *   one test, `if (A) { k = dot; if (k >= 0) return; }`          402 insns, 2 short
 *   one test, `if (A && dot >= 0) return;` (no variable)          402, and the dot in $f0 for $f2
 *   the nested pair below                                         404/404
 *   `if (A && dot >= 0 && dot >= 0) return;` (no variable)        404 insns, 402/404 (dot in $f6)
 *   the result through a flag, `ok = A && B; if (ok) return;`     404 insns, 386: `bc1tl / li 1 / bnez`
 *   an inline predicate returning 1 or 0                          the same as the flag
 *   `while (A && B) return;`                                      387 LCS
 *
 * So the ROM requires a repeated test; what it cannot show is why the
 * source had one. It reads like a leftover (a second condition that was
 * once different, or a statement between the two that is gone), not like
 * something written on purpose. Same class as func_801BB8D4's fourth button
 * (ruled in 2026-12-01), with less of a story: there the dead test completed
 * an enumeration, here it repeats its neighbour.
 *
 * ---------------------------------------------------------------------------
 * WHAT ELSE THE ROM DECIDED (none of it needs a ruling):
 *
 *  - the two slowdowns are `m = 1.0f; m /= MAX(1.0f, x);`. The ROM sets m
 *    to 1.0f ahead of the compare and divides M by x in the not-less arm
 *    (`mov.s $f20,$f8` / `c.lt.s` / `bc1fl` / `div.s $f20,$f20,$f2`): fold
 *    distributes the division over the MAX's two arms and drops the
 *    division by 1.0f. `m = 1.0f / MAX(1.0f, x)` and the if/else forms put
 *    the constant in the divide (a word long, and dx in $f22 for $f20).
 *    The first takes its x through `k`, the second has the expression in
 *    the macro: with `k` there too the product and its copy swap $f0/$f2.
 *  - `plane` is assigned NULL first (sw $zero,0x60($sp) in the entry block),
 *    and is the first scalar on the frame;
 *  - the zeroed rotation is one chain, w = x = y = z (stores z, y, x, w);
 *  - sqrtf's argument is MAX(0.0f, ...): the clamp's zero lives in $f20
 *    across the NaN call;
 *  - `dx == 0.0f && dz == 0.0f` and `unk04 == 0x14 && len != 0.0f` are the
 *    ROM's two-flags-and-an-`and` (fold makes simple operands
 *    non-short-circuit);
 *  - the multiply in the `beql`'s slot at 0x801B2BBC is hoisted by
 *    fixup_asm's pass 0b (the rule that is in the tool).
 */

void func_801B33A0(Actor *o, Plane **best, s32 *bestIdx);
void func_80147704(Quat *from, Quat *to, f32 t, Quat *res);
void func_801489F0(Quat *dst, Quat *src);
f32 func_80147460(f32 x, f32 z);
f32 sqrtf(f32 x);

void func_801B2B58(Actor *a, f32 dx, f32 dz) {
    Vec3f d;
    Vec3f t;
    Quat q;
    Quat qa;
    Quat qb;
    Plane *plane;
    s32 idx;
    Plat *plat;
    f32 len;
    f32 k;
    f32 m;

    plane = NULL;
    if (a->unk30 == 0.0f) {
        return;
    }
    if (a->unk28 & 0x4000) {
        if (a->unkD8->unk000[0] != NULL) {
            func_801B33A0(a, &plane, &idx);
            if (plane->n.y <= 0.0f) {
                k = a->unk58.x * plane->n.x + a->unk58.y * plane->n.y + a->unk58.z * plane->n.z;
                if (k >= 0.0f) {
                    if (k >= 0.0f) {       /* THE CONSTRUCT TO RULE ON; see the header */
                        return;
                    }
                }
            }
            if (a->unkD8->unk054[idx] == 0) {
                plat = a->unkD8->unk178[2];
            } else {
                plat = a->unkD8->unk178[0];
            }
            if (dx == 0.0f && dz == 0.0f) {
                if (a->unkD8 != NULL && a->unkD8->unk178[1] != NULL && (a->unkD8->unk178[1]->unk14 & 0x200)) {
                    d.x = a->unk34.x - a->unk4C.x;
                    d.y = a->unk34.y - a->unk4C.y;
                    d.z = a->unk34.z - a->unk4C.z;
                } else {
                    d.x = a->unk34.x - a->unk40.x;
                    d.y = a->unk34.y - a->unk40.y;
                    d.z = a->unk34.z - a->unk40.z;
                }
            } else {
                d.x = dx;
                d.y = 0.0f;
                d.z = dz;
            }
            if (plat != NULL && (plat->unk14 & 0x200) && plat->unk68 == 0.0f) {
                if (plat->unk2C != NULL) {
                    func_801499A0(&t, &plat->unk5C, &plat->act.unk9C);
                    d.x -= t.x;
                    d.y -= t.y;
                    d.z -= t.z;
                } else {
                    d.x -= plat->unk5C.x;
                    d.y -= plat->unk5C.y;
                    d.z -= plat->unk5C.z;
                }
            }
            k = d.x * plane->n.x + d.y * plane->n.y + d.z * plane->n.z;
            len = sqrtf(MAX(0.0f, d.x * d.x + d.y * d.y + d.z * d.z - k * k));
            if (len != 0.0f) {
                d.x *= 1.0f / len;
                d.y *= 1.0f / len;
                d.z *= 1.0f / len;
                k = D_801ED74C[plane->unk74].unk00 / 3.0f;
                m = 1.0f;
                m /= MAX(1.0f, k);
                len *= m;
                func_80147094(&q.xyz, &plane->n, &d);
                q.w = len / a->unk30;
            } else {
                q.w = q.xyz.x = q.xyz.y = q.xyz.z = 0.0f;
            }
            m = 1.0f;
            m /= MAX(1.0f, (D_801ED74C[plane->unk74].unk00 - 1.0f) * 3.0f);
            if (m == 1.0f) {
                a->unkAC = q;
                return;
            }
            func_80148C3C(&qb, &q);
            func_80148C3C(&qa, &a->unkAC);
            func_80147704(&qa, &qb, m, &q);
            if (len == 0.0f && q.w >= 0.999) {
                q = D_801ED3D0;
            }
            func_801489F0(&a->unkAC, &q);
        } else {
            len = sqrtf(dx * dx + dz * dz);
            a->unkAC.w = len / a->unk30;
            if (len != 0.0f) {
                a->unkAC.xyz.x = dz / len;
                a->unkAC.xyz.y = 0.0f;
                a->unkAC.xyz.z = -dx / len;
            }
        }
    } else {
        len = sqrtf(dx * dx + dz * dz);
        a->unk78.x = func_801496C8(a->unk78.x + len / a->unk30);
        if (len > 0.1 || (a == &D_8029F978 && D_802902D8.unkD4->unk04 == 0x14 && len != 0.0f)) {
            a->unk84.y = func_801496C8(func_80147460(dz, -dx) + 4.712388981);
        }
    }
}
