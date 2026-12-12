/* HEADER ONLY -- NO C BODY. This file was preserved with its diagnosis but
 * without the code it describes, so the candidate itself was lost. It is
 * superseded by _Printf_346of348_338LCS.c, which was rebuilt from the ROM and
 * carries both a body and a corrected diagnosis (BLOCKER 1 below is wrong:
 * the &fbits hoist has a source cause, not a move_movables one).
 */
/* _Printf, libc/xprintf.c at 0x801D21E0 -- 50/348 flat, 310/348 LCS, TWO
 * instructions short of the ROM's 348. Derived from the ROM disassembly; score
 * it with
 *
 *     SDK=1 AS_OPT=-O2 SEGSCORE=1 bash tools/try_match.sh \
 *         notes/history/nearmiss/_Printf_346of348.c _Printf_801D21E0 '-O2 -G0'
 *
 * Everything structural is settled and matches; what is left is two named
 * problems.
 *
 * BLOCKER 1, and it is the expensive one -- the address of the flag-bit table
 * is hoisted one loop too far. The ROM materialises `&fbits` with
 * lui/addiu into $s0 in the flags loop's PREHEADER, inside the outer format
 * loop, once per conversion (0x801D2280). This candidate hoists it out of the
 * outer loop as well, into a seventh callee-saved register ($s6), which costs
 * an extra save/restore pair and -- because $s6 is taken -- renames the two
 * scan quantities: `c` lands in $s0 and the run length in $s1 where the ROM
 * has them the other way round. That rename is what holds the flat score at
 * 50 while the LCS is 310; the instruction sequence is otherwise right.
 *
 *   `&fchars` IS hoisted all the way out in the ROM (it sits in $s5 from the
 *   prologue) and it is the one with TWO references in the flags loop -- the
 *   strchr argument and the `q - fchars` subtraction -- against `&fbits`'s
 *   one. So the ROM's split is one-reference-stays, two-references-move, which
 *   points at loop.c's savings/threshold gate in move_movables rather than at
 *   anything in the source. No spelling tried changes it:
 *   `fbits[q - fchars]`, `*(fbits + (q - fchars))` (that one is 347 long, kept
 *   as _Printf_347len_ptrform.c), hoisting `q` to function scope, and swapping
 *   the `++t` and the `|=` all leave the hoist in place.
 *
 *   FALSIFIED, and worth recording so nobody repeats it: the outer format loop
 *   is a real front-end loop, not a goto. Writing it as `nextspec: ... goto
 *   nextspec;` removes the loop notes and therefore all hoisting out of it --
 *   which kills the `&fbits` hoist as intended, but ALSO kills the `&fchars`
 *   hoist the ROM has, dropping to 342 instructions and 248 LCS. Kept as
 *   _Printf_gotoloop_FALSIFIED.c.
 *
 * BLOCKER 2, two instructions: the ROM zero-extends the conversion-spec
 * character with a separate `andi $v1, $a0, 0xFF` before comparing it against
 * '*', at both the width site (0x801D22C4) and the precision site
 * (0x801D23A4), while using the UNMASKED register for the `- '0'` digit test
 * in the same delay slot. So one consumer of the byte kept its zero-extend and
 * the other had it folded away. Reading `*t` straight into the compare folds
 * both (this candidate); assigning it to a `char` variable first folds both
 * too. The asymmetry is a combine decision, not obviously a source one.
 *
 * What IS pinned by measurement, in case any of it gets doubted later:
 *
 *   The scan loop condition must have NO side effect in its left operand.
 *   `c != 0 && c != '%'` folds to a bitwise `and` of two `sltu $zero` results
 *   (BRANCH_COST >= 2 and neither side has side effects), which is what the
 *   ROM has; writing it as `(c = *t) != 0 && c != '%'` puts an assignment in
 *   the left operand, blocks the fold and gives two short-circuit branches
 *   instead.
 *
 *   The two digit loops are `for` loops, not `while` loops. The ROM ends each
 *   `if (x.width < 999)` with `beql` and the `++t` in the annulled slot, which
 *   needs the increment to be the for-increment at a label reorg can copy
 *   from; the `while` form with `++t` as the last body statement gives a plain
 *   `beq` and is two instructions shorter.
 *
 *   The pad chunk size is `sizeof(pad)`, not 32. The ROM compares with the
 *   UNSIGNED `sltiu $v0, $s1, 0x21`, so the constant came through a sizeof
 *   (unsigned) on a 33-byte array, and `m = n < sizeof(pad) ? n : sizeof(pad)
 *   - 1` reproduces both that and the `addiu $s0, $zero, 0x20`.
 *
 *   The flags loop calls strchr ONCE and keeps the result. Two calls is an
 *   extra jal and a fifth segment.
 */
