/* _Printf, libc/xprintf.c at 0x801D21E0 -- 346 instructions against the ROM's
 * 348, 338/348 LCS. Derived from the ROM disassembly. Score it with
 *
 *     SDK=1 AS_OPT=-O2 SEGSCORE=1 bash tools/try_match.sh \
 *         notes/nearmiss/_Printf_346of348_338LCS.c _Printf_801D21E0 '-O2 -G0'
 *
 * PROVENANCE. The three earlier candidate files in this directory
 * (_Printf_346of348.c, _Printf_347len_ptrform.c, _Printf_gotoloop_FALSIFIED.c)
 * contain their header comments ONLY -- the C bodies were never written to
 * disk. This body was rebuilt from the ROM, not recovered from them. Their
 * recorded diagnoses were still worth their keep and two of them are confirmed
 * below; the third (BLOCKER 1) turned out to have a source cause after all.
 *
 * THE RESIDUAL IS EXACTLY TWO INSTRUCTIONS, AND THAT IS PROVED, not estimated.
 * Compile this file, insert by hand at each of the two '*' tests
 *
 *       lbu   $4,0($18)          (instead of lbu $3,0($18))
 *       li    $2,42
 *       andi  $3,$4,0x00ff       <-- the inserted word
 *       bne   $3,$2,<digits>
 *       addu  $2,$4,-48          (instead of addu $2,$3,-48)
 *
 * then run fixup_asm --sdk, assemble -march=mips2 -G 0 -O2, and the result is
 * 348/348 *** FULL MATCH ***. So every other instruction, register and delay
 * slot in the function is already the ROM's. That patch is a DIAGNOSTIC and is
 * not admissible as a result: it rewrites an opcode cc1 chose, which by
 * MATCHING_GUIDE.md's own test ("did cc1 leave this open, or did cc1 decide
 * it?") is a compiler difference and does not belong in fixup_asm -- the same
 * ground the lhu/sll/sra rule was rejected on.
 *
 * THE REMAINING MECHANISM, stated as narrowly as it is now known. At both
 * '*' tests (0x801D22C4 width, 0x801D23A4 precision) the ROM has ONE load and
 * TWO derived values live in the same basic block: the byte zero-extended into
 * a second register for the compare against '*', and the raw load result for
 * the `- '0'` digit test in the branch's delay slot. cc1-sn0001 will not
 * produce that pair. Measured, nine spellings:
 *
 *   *t in both places            -> one lbu, no andi   (this file, -2)
 *   char d = *t; d == '*'        -> combine folds the movqi into the
 *                                   zero_extend; one lbu, no andi
 *   ... with *t for the digits   -> same
 *   ... with d for the digits    -> same
 *   ... with a third use of d    -> same
 *   int n = *t - '0' first, then
 *     char d = *t for the compare-> same (cse does not hand the compare a
 *                                   subreg of the SImode value)
 *   d assigned in both arms of a
 *     preceding if               -> andi DOES appear, but in a different
 *                                   basic block: the andi overwrites the
 *                                   loaded register and the digit test gets
 *                                   its own second lbu. Wrong shape.
 *   d assigned by a ?:           -> same as above, label between load and andi
 *   *t++ in the digit test       -> one lbu, no andi
 *
 * So the andi survives exactly when the load and the zero-extend are in
 * DIFFERENT basic blocks, and in that case the raw value does not survive
 * into the block that needs it. The ROM needs both in one block, which is the
 * `added_sets_2` case in combine.c -- substitute into one consumer, keep the
 * masking insn for the other. cc1-sn0001 never takes it here.
 *
 * This is NOT a point-release difference in stock gcc: combine.c is
 * byte-identical between 2.7.2.2 and 2.7.2.3 (diff is empty), so it would have
 * to be an SN-local patch. cc1-sn0006 is much worse on this function (336
 * instructions, 216 LCS) and tools/gcc272, tools/gcc272kmc, tools/sn64gcc all
 * fail to compile it at all, so no available compiler produces the pair.
 * Same family as the `simplify_shift_const` gap recorded in MATCHING_GUIDE.md:
 * if the right cc1 ever turns up, this function falls with no other change.
 *
 * WHAT THIS SESSION SETTLED, each by a measurement.
 *
 *   BLOCKER 1 IS SOLVED AND ITS OLD DIAGNOSIS WAS WRONG. The old note said
 *   `&fbits` being hoisted out of the outer format loop (a 7th callee-saved
 *   register, $s6, plus a function-wide rename of the two scan quantities) was
 *   "a reference-count split pointing at loop.c's move_movables gate" and "not
 *   a source shape". It is a source shape: it is the PAD loop's shape. With
 *   the pad loop written as a bare `for (n = len; 0 < n; n -= m)` the hoist
 *   happens ($s6 taken, flat 55, LCS 299); with the loop guarded by
 *   `if (0 < len)` the lui/addiu lands in the flags loop's preheader at
 *   0x801D2280 exactly as the ROM has it, and $s6 is never allocated. Nothing
 *   about `fbits` itself was changed to achieve that. Do not go back to
 *   move_movables for this.
 *
 *   THE PAD LOOP NEEDS BOTH the `if (0 < len)` guard AND the `for` form, for
 *   two independent reasons, and either alone loses words:
 *
 *     - the guard, because the ROM tests the COUNT EXPRESSION and then copies
 *       it into the loop register: `lw $v0,0x20($sp)` / `blez $v0` / `nop` /
 *       `addu $s1,$v0,$zero`. Without the guard gcc loads straight into $s1
 *       and tests $s1, which is two words shorter at four of the five sites
 *       and one at the fifth (-8 overall).
 *
 *     - the `for`, because of reorg. With `for`, the five `if (0 < m)` skips
 *       come out as the ROM's annulled `blezl $s0` with the loop increment
 *       `subu $s1,$s1,$s0` stolen into the delay slot, and again into the
 *       `beqz $s3` slot after the call. Written as
 *       `do { ... } while (0 < (n -= m))` the same five become a plain `blez`
 *       whose slot is filled from the fall-through, and the `subu` stays put
 *       -- same length, 20 words wrong. The cause is reorg.c's
 *       `mostly_true_jump`: it predicts the branch TAKEN when the target label
 *       is a loop note position, which jump.c's `duplicate_loop_exit_test`
 *       creates for the rotated `for` and not for a `do`/`while`. Predicted
 *       taken, `fill_eager_delay_slots` takes the first insn of the target
 *       thread and annuls; predicted not-taken, it takes the fall-through and
 *       does not.
 *
 *   The `if (0 < m)` test inside the pad loop can never be false (m is
 *   min(n, 32) with n > 0) and is still REQUIRED: the ROM's `blezl $s0` is
 *   that test, and there is no other source of it. It is what a macro written
 *   to be safe for any count looks like, not a lever.
 *
 *   THE RUN LENGTH SHARES A VARIABLE WITH THE PAD CHUNK, not with the pad
 *   count. The ROM holds the literal-run length and the pad chunk both in
 *   $s0, and the scan character and the pad count both in $s1. Using one
 *   variable for the run length and the pad count (the obvious spelling) swaps
 *   the pair: $s0 gets the character and $s1 the run length, and costs 20
 *   words of flat score for nothing else. `m` for the run length reproduces
 *   the ROM. The four pseudos really are two non-conflicting pairs.
 *
 * WHAT THE OLD NOTE PINNED THAT STILL HOLDS, re-confirmed here:
 *
 *   The scan loop's condition has NO side effect in its left operand, so
 *   BRANCH_COST folds `c != 0 && c != '%'` into the ROM's `and` of two
 *   `sltu $zero` results. The character is therefore advanced by the
 *   for-increment `c = *++t`, which is where the ROM's annulled
 *   `bnel`/`addiu $s2,$s2,1`/`lbu` at the top comes from.
 *
 *   The two digit loops are `for` loops. The ROM ends each `if (x.width < 999)`
 *   with `beql` and `++t` in the annulled slot, which needs the increment to
 *   be the for-increment.
 *
 *   The pad chunk size is `sizeof(pad)`, hence the UNSIGNED `sltiu ,0x21` on a
 *   33-byte array and the `addiu $s0,$zero,0x20`.
 *
 *   The flags loop calls strchr ONCE and keeps the result.
 *
 * READ OFF THE ROM, for whoever integrates this:
 *
 *   The frame is 0x88. The _Pfd lives at sp+0x10 (passed as _Putfld's first
 *   argument) and the sign/prefix scratch buffer at sp+0x48, 32 bytes, ending
 *   exactly where $s0 is saved at 0x68. The va_list is addressed in its own
 *   incoming argument slot at sp+0x94 and `&ap` is what _Putfld gets, so it
 *   must be the parameter itself and not a copy.
 *
 *   The two pad arrays are the .data at 0x801F5600 (32 spaces) and 0x801F5624
 *   (32 zeros), 33 bytes each -- .data and not .rodata, so they were declared
 *   without const. They are currently emitted by main_data_c and nothing else
 *   references them; making this function C means carving a `.data,
 *   libultra/libc/xprintf` subsegment for them, and replacing the three
 *   GLOBAL_ASM rodata pragmas (D_8010C730 " +-#0", D_8010C738 the bit table,
 *   D_8010C750 "hlL") with the C definitions below. Note the four zero bytes
 *   at 0x8010C754 between "hlL" and _Putfld's jump table: they are real
 *   content that the current D_8010C750.s pragma supplies, and whatever emits
 *   them has to keep doing so.
 *
 *   All eight failure exits return x.nchar, not EOF.
 */
#include <stddef.h>
#include <string.h>
#include "src/libultra/libc/xstdio.h"

static const char fchars[] = " +-#0";
static const unsigned int fbits[] = { _FSP, _FPL, _FMI, _FNO, _FZE, 0 };

static char spaces[] = "                                ";
static char zeroes[] = "00000000000000000000000000000000";

/* Write one run of text through the caller's output function, giving up if it
 * refuses. Used for the literal run between conversions and for the three
 * pieces of a converted field. */
#define PUT(str, len)                                       \
    if (0 < (len)) {                                        \
        if ((arg = (*pfn)(arg, str, len)) == NULL)          \
            goto done;                                      \
        x.nchar += (len);                                   \
    }

/* Write len padding characters, a chunk at a time out of a fixed array. The
 * chunk is min(len, sizeof(pad) - 1), so the array's size is the chunk size
 * and the ROM's comparison is the unsigned one against sizeof. */
#define PAD(pad, len)                                       \
    if (0 < (len))                                          \
        for (n = (len); 0 < n; n -= m) {                    \
            m = n < sizeof(pad) ? n : sizeof(pad) - 1;      \
            if (0 < m) {                                    \
                if ((arg = (*pfn)(arg, pad, m)) == NULL)    \
                    goto done;                              \
                x.nchar += m;                               \
            }                                               \
        }

int _Printf_801D21E0(_Pft pfn, char *arg, const char *fmt, va_list ap) {
    _Pfd x;
    char ac[32];
    const char *s;
    const char *t;
    const char *q;
    char c;
    int n, m;

    x.nchar = 0;
    for (s = fmt; ; s = t + 1) {
        /* The literal run up to the next '%' or the end of the format. */
        for (t = s, c = *t; c != '\0' && c != '%'; c = *++t)
            ;
        if (0 < (m = t - s)) {
            if ((arg = (*pfn)(arg, s, m)) == NULL)
                goto done;
            x.nchar += m;
        }
        if (c == '\0')
            goto done;
        ++t;

        /* Flags: every character that appears in fchars contributes its bit. */
        for (x.flags = 0; (q = strchr(fchars, *t)) != NULL; ++t)
            x.flags |= fbits[q - fchars];

        /* Field width, either from the argument list or from digits. A
         * negative '*' width means left-adjust. */
        if (*t == '*') {
            x.width = va_arg(ap, int);
            if (x.width < 0) {
                x.width = -x.width;
                x.flags |= _FMI;
            }
            ++t;
        } else
            for (x.width = 0; (unsigned int)(*t - '0') < 10; ++t)
                if (x.width < 999)
                    x.width = 10 * x.width + *t - '0';

        /* Precision. No '.' at all is not the same as an empty one: the
         * former is -1, the latter 0. */
        if (*t != '.')
            x.prec = -1;
        else if (*++t == '*') {
            x.prec = va_arg(ap, int);
            ++t;
        } else
            for (x.prec = 0; (unsigned int)(*t - '0') < 10; ++t)
                if (x.prec < 999)
                    x.prec = 10 * x.prec + *t - '0';

        /* Length modifier. A second 'l' folds into 'L'. */
        x.qual = strchr("hlL", *t) != NULL ? *t++ : '\0';
        if (x.qual == 'l' && *t == 'l') {
            x.qual = 'L';
            ++t;
        }

        _Putfld(&x, &ap, *t, ac);

        /* _Putfld has filled in the six length counters; whatever the width
         * asked for beyond their sum is padding, before or after the field
         * depending on the left-adjust flag. */
        x.width -= x.n0 + x.nz0 + x.n1 + x.nz1 + x.n2 + x.nz2;
        if (!(x.flags & _FMI))
            PAD(spaces, x.width)
        PUT(ac, x.n0)
        PAD(zeroes, x.nz0)
        PUT(x.s, x.n1)
        PAD(zeroes, x.nz1)
        PUT(x.s + x.n1, x.n2)
        PAD(zeroes, x.nz2)
        if (x.flags & _FMI)
            PAD(spaces, x.width)
    }
done:
    return x.nchar;
}
