/* func_8015739C (src/code_80155B90.c) -- near-miss, 20/219 flat, 101/219 LCS.
 * cc1 -O2 -G0, gas -O1. Scored with tools/try_match.sh on this file's
 * function appended to code_80155B90.c's private types/externs.
 *
 * WHAT IS RIGHT (structure is fully recovered, every instruction class lines up):
 *  - n is an int in the callee: the ROM stores $a0 as a word (0x1C) and compares
 *    it with sltu, no sll/sra. Prototype must become (s32, Poly *, s32); both
 *    callers (func_801570AC here, func_8017D558 in code_80179810.c) are
 *    unaffected -- func_801570AC was re-checked 188/188 with the s32 prototype.
 *  - the 0.001 tolerance is loaded before the first call and reused by all
 *    three edge tests: only a local reproduces that (owner precedent: local
 *    holding a literal read at several sites).
 *  - the q loop must be written as polys[j] (no q pointer); only then is biv j
 *    eliminated into "t1 < polys + n*120" recomputed each iteration, and polys/n
 *    spill to 0x24/0x1C as in the ROM.
 *  - the 0.01 tolerance and the -1.0f are plain hoisted loop invariants.
 *
 * BLOCKER 1 (codegen): p = &polys[i] must get $fp. Here loop.c's move_movables
 *  hoists the srl of (k+1)/3 (insn 511 in -da numbering) out of the l loop,
 *  that pseudo takes $fp and p is left caller-saved and spilled. In the ROM the
 *  l loop moves k+1 and the multu but NOT the srl, and moves p+k*4 (spilled at
 *  0x3C) instead -- its threshold (decremented by 3 per move, loop.c:1719) runs
 *  out at a different point. Declaration order is irrelevant (25 permutations
 *  identical); chained-assignment store order and dropping p both score worse.
 *
 * BLOCKER 2 (layout, independent of 1): `u8 edge[3] = {0, 2, 1}` makes cc1 emit
 *  an anonymous .rodata initializer. Its ROM copy is D_80106F30 (bytes
 *  00 02 01 00), inside main_rdata2c because run 26 is NOT claimed by this
 *  object, so even a byte-exact body would shift the image. Matching needs
 *  run 26 claimed as code_80155B90's .rodata (yaml change), or reading the
 *  table through an extern struct copy (an invented aggregate -- forbidden).
 *  The 0.001 double is at 0x80106F34 (4 mod 8; ROM spells it
 *  "D_80106F30 + 0x4"/"D_80106F38"), which would also need a
 *  hardcoded_syms.txt entry D_80106F34 as for D_801061F4.
 */
extern const f64 D_80106F34;
extern const f32 D_80106F3C;
extern const f64 D_80106F40;
extern const f32 D_80106F48;

void func_8015739C(s32 n, Poly *polys, s32 i) {
    u8 edge[3] = { 0, 2, 1 };
    Poly *p;
    Poly *q;
    u32 j;
    u32 k;
    u32 l;
    u32 m;
    s32 far;
    f32 d;
    f64 tol;

    p = &polys[i];
    tol = D_80106F34;
    if (func_80148E48((Vec3f *)&p->unk10[0], (Vec3f *)&p->unk10[3]) < tol ||
        func_80148E48((Vec3f *)&p->unk10[0], (Vec3f *)&p->unk10[6]) < tol ||
        func_80148E48((Vec3f *)&p->unk10[6], (Vec3f *)&p->unk10[3]) < tol) {
        p->unk10[18] = p->unk10[19] = p->unk10[20] = D_80106F3C;
        return;
    }
    for (j = i + 1; j < n; j++) {
    
        far = 0;
        for (k = 0; k < 3; k++) {
            d = polys[j].unk10[k * 3] * p->unk00 + polys[j].unk10[k * 3 + 1] * p->unk04 + polys[j].unk10[k * 3 + 2] * p->unk08 + p->unk0C;
            if (ABS(d) > D_80106F40) {
                far = 1;
            }
        }
        if (far == 1) {
            continue;
        }
        for (k = 0; k < 3; k++) {
            for (l = 0; l < 3; l++) {
                if (func_80148E48((Vec3f *)&p->unk10[k * 3], (Vec3f *)&polys[j].unk10[l * 3]) < D_80106F40) {
                    for (m = 0; m < 3; m++) {
                        if (func_80148E48((Vec3f *)&p->unk10[(k + 1) % 3 * 3], (Vec3f *)&polys[j].unk10[m * 3]) < D_80106F40) {
                            p->unk10[18 + k] = D_80106F48;
                            polys[j].unk10[18 + edge[l + m - 1]] = D_80106F48;
                        }
                    }
                }
            }
        }
    }
}
