/* func_80175EC0 -- src/code_80165340.c, 378 instructions.  TOOL-BLOCKED.
 *
 * The body below is the ROM's, instruction for instruction, through cc1.  It
 * is one word short and two words out of place after tools/fixup_asm.py, at
 * one site, and byte-exact (378/378, relocations resolved) with the three-
 * line change to that tool proposed in notes/fixup_asm-likely-hoist.patch.
 * Nothing in the C is in question.  Scores with the tree's tool: built 377
 * for 378, LCS (opcode + registers) 376/378.
 *
 * THE SITE, 0x801762DC..0x801762F8.  cc1 writes
 *
 *         li.s    $f0,21.0
 *         .set    noreorder
 *         beql    $2,$0,$L953
 *         mul.s   $f0,$f20,$f0            <- annulled slot
 *         .set    reorder
 *         li.s    $f0,4.0
 *         mul.s   $f0,$f20,$f0
 *     $L953:
 *
 * and the ROM has
 *
 *     801762DC  lui   $at / lwc1 $f0 (21.0)
 *     801762E4  mul.s $f0,$f20,$f0        <- in front of the branch
 *     801762E8  beql  $v0,$zero,0x801762FC
 *     801762EC  nop                       <- the emptied slot
 *     801762F0  lui   $at / lwc1 $f0 (4.0)
 *     801762F8  mul.s $f0,$f20,$f0
 *
 * The period assembler never left an FP multiply in a delay slot (pass 0 of
 * the tool; 0 of 2889 in the game's .text), and it took this one out of a
 * LIKELY branch's slot too.  Pass 0 skips likely branches by design; the
 * tool's own comment and tools/MATCHING_GUIDE.md ("The hoisted multiply")
 * already record eleven other sites, all bc1tl/bc1fl in functions still in
 * assembly, where the ROM shows the same thing, and say the rule was left
 * out "because nothing in the tree could exercise it".  This is the first
 * site that does, and the only one behind an INTEGER likely branch, so it
 * needs the hoist alone (no compare pad, and the instruction behind the slot
 * is a load, so no mul->mul pad).  The multiply then also runs on the
 * fall-through path, where its result is overwritten by the next load.
 *
 * WHAT THE ROM DECIDED IN THE C (each measured against the alternatives):
 *  - the three tracks are searched as func_80145298 (src/code_801425D0.c)
 *    searches its two, and the idiom is that function's character for
 *    character: `d = b - a; frac = (f32)abs(d); frac = (time - a) / frac;`.
 *    i0 and i1 are s32 here (no sll/sra at their uses; as s16, 401 words);
 *  - the rotation track is first narrowed by a binary search whose bounds
 *    are s16 (sll/sra 16 at every use, 0x80176130..0x801761C0) and whose
 *    midpoint is the linear search's own counter `k` ($a0 for both; with a
 *    variable of its own the three registers rotate, 18 words);
 *  - the height is an if/else with the whole statement in each arm.  jump2
 *    merges the two tails and leaves the load of 21.0 ahead of the test; as
 *    `sy * (c ? 4.0f : 21.0f) + py * 0.05`, or with the product in a local,
 *    the y store sinks into the call's slot and the product leaves $f0
 *    (LCS 368/378, four spellings; all six orders of the three stores to
 *    sp10 were built for the conditional-expression form, 367..368);
 *  - VADD / VSUB / VSCALE with addresses.  The else arm is VSCALE(&sp20,
 *    1.0f): the ROM stores the three unscaled values to sp20 a second time
 *    there (0x8017640C..0x80176414), which is `x = x * 1.0f` after fold;
 *  - the frame (0x70) comes out right with these three aggregates and no
 *    unused local.
 *
 * FOR THE OWNER'S RULING WHEN IT CAN LAND: sp30 is read unassigned on one
 * path.  With fewer than two keys on the rotation track the ROM branches
 * from 0x8017611C to 0x801762B0, past the only call that writes sp30
 * (func_80147704, 0x801762A8), and then passes &sp30 to func_801499A0
 * (0x80176330).  func_80145298 has an else arm there (it uses the first
 * key); this function has none, and nothing can be put there without adding
 * instructions.  It is the kind the contract's rule 3 says to land with the
 * evidence at the site.
 *
 * Declarations the body needs beyond what src/code_80165340.c has (the
 * types MdlKey and Mdl are already there):
 *     void func_80147704(MdlKey *a, MdlKey *b, f32 t, Quat *out);
 *     extern int abs(int x);   -- or as src/code_801425D0.c declares it
 */
void func_80175EC0(void) {
    Vec3f sp10;
    Vec3f sp20;
    Quat sp30;
    Mdl *o;
    f32 time;
    f32 frac;
    f32 py;
    f32 sy;
    s32 d;
    s32 i0, i1;
    s16 lo, hi;
    s32 k;

    o = D_802902D8.unk2C->unkC8->unk0C;
    i1 = -1;
    i0 = -1;
    time = D_802902D8.unk2C->unkDC->unk4C + D_802902D8.unk2C->unkDC->unk0C;
    if (o->unk10 >= 2) {
        for (k = 0; k < o->unk10; k++) {
            if (time < (f32)o->unk20[k].t) {
                i0 = k;
                i1 = k - 1;
                break;
            }
        }
        if (i1 != -1) {
            d = o->unk20[i0].t - o->unk20[i1].t;
            frac = (f32)abs(d);
            frac = (time - (f32)o->unk20[i1].t) / frac;
        } else {
            i0 = o->unk10 - 1;
            i1 = i0;
            frac = 1.0f;
        }
        py = o->unk20[i1].v[1] + (o->unk20[i0].v[1] - o->unk20[i1].v[1]) * frac;
    } else {
        py = o->unk20[0].v[1];
    }
    if (o->unk0E >= 2) {
        i0 = -1;
        i1 = -1;
        for (k = 0; k < o->unk0E; k++) {
            if (time < (f32)o->unk1C[k].t) {
                i0 = k;
                i1 = k - 1;
                break;
            }
        }
        if (i1 != -1) {
            d = o->unk1C[i0].t - o->unk1C[i1].t;
            frac = (f32)abs(d);
            frac = (time - (f32)o->unk1C[i1].t) / frac;
        } else {
            i0 = o->unk0E - 1;
            i1 = i0;
            frac = 1.0f;
        }
        sy = o->unk1C[i1].v[1] + (o->unk1C[i0].v[1] - o->unk1C[i1].v[1]) * frac;
    } else {
        sy = o->unk1C[0].v[1];
    }
    if (o->unk12 >= 2) {
        i0 = -1;
        i1 = -1;
        hi = o->unk12 - 1;
        lo = 0;
        while (lo <= hi) {
            k = (lo + hi) >> 1;
            if ((f32)o->unk24[k].t == time) {
                break;
            }
            if (time < (f32)o->unk24[k].t) {
                hi = k - 1;
            } else {
                lo = k + 1;
            }
        }
        if (lo > 0) {
            lo--;
        }
        for (k = lo; k < o->unk12; k++) {
            if (time < (f32)o->unk24[k].t) {
                i0 = k;
                i1 = k - 1;
                break;
            }
        }
        if (i1 != -1) {
            d = o->unk24[i0].t - o->unk24[i1].t;
            frac = (f32)abs(d);
            frac = (time - (f32)o->unk24[i1].t) / frac;
        } else {
            i0 = o->unk12 - 1;
            i1 = i0;
            frac = 1.0f;
        }
        func_80147704(&o->unk24[i1], &o->unk24[i0], frac, &sp30);
    }
    if (D_802996E8[D_802902D8.unk2C->unkD4->unk02].unk27C & 0x10) {
        sp10.y = sy * 4.0f + py * 0.05;
    } else {
        sp10.y = sy * 21.0f + py * 0.05;
    }
    sp10.x = 0.0f;
    sp10.z = -5.0f;
    func_801499A0(&sp10, &sp10, &sp30);
    func_801490AC(&sp10, &sp10, D_802902D8.unk78.y);
    VADD(&sp10, &sp10, &D_802902D8.unk2C->unk34);
    VSUB(&sp20, &sp10, &D_802902D8.unk34);
    if (D_8028FBD8.unk12 < 5) {
        VSCALE(&sp20, 0.5);
    } else {
        VSCALE(&sp20, 1.0f);
    }
    VADD(&D_802902D8.unk34, &D_802902D8.unk34, &sp20);
    D_802902D8.unk58 = D_802902D8.unk2C->unk58;
}
