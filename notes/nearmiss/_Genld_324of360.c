/* _Genld, libc/xldtob.c at 0x801D34F8 -- 324/360, EXACT LENGTH. First attempt
 * at this function; it was recorded as "not attempted" before. Derived from the
 * ROM disassembly. Score it with
 *
 *     SDK=1 AS_OPT=-O2 SEGSCORE=1 bash tools/try_match.sh \
 *         notes/nearmiss/_Genld_324of360.c _Genld_801D34F8 '-O2 -G0'
 *
 * THE RESIDUAL IS 36 WORDS AND ALL BUT THREE OF THEM ARE ONE REGISTER CHOICE.
 * Classified mechanically against the ROM:
 *
 *   33 words  `nsig` and `xexp` are in the opposite callee-saved registers.
 *             The ROM has nsig in $s5 and xexp in $s4; we get nsig in $s4 and
 *             xexp in $s5. Every one of those 33 words is byte-identical after
 *             swapping the two register numbers -- same opcode, same other
 *             operands, same position. It also accounts for the two prologue
 *             `sw` slots (0x24 and 0x20) being exchanged.
 *
 *    3 words  the memcpy setup at 0x801D3688. The ROM emits
 *             `lw px->s ; lw px->n1 ; sll $s0,nsig,16`; we emit the `sll`
 *             first. Pure sched1 ordering inside one block.
 *
 * So the control flow, the statement order, the struct member assignments and
 * every other register are already the ROM's.
 *
 * WHY THE REGISTER SWAP IS NOT OBVIOUSLY A SOURCE PROBLEM. The two parameters
 * are declared in the order the ABI fixes -- nsig is the fourth argument in
 * $a3, xexp the fifth at sp+0x40 -- so their pseudo numbers are fixed too, and
 * global.c's `allocno_compare` breaks a priority tie by allocno number, which
 * would give nsig (the lower one) the earlier register. That is what we get.
 * For the ROM to give xexp $s4, xexp's priority
 * `floor_log2(refs) * refs / live_length` must be strictly the higher, and
 * with an instruction stream that is otherwise identical the reference counts
 * are identical too, so it has to come from a live-length difference of a very
 * few insns. Four nudges were measured and none moves it:
 *
 *   swapping `nsig = 1;` and `p = "0";`            322 (worse)
 *   `xexp = xexp + 1;` for `++xexp;`               324 (identical output)
 *   `if (0 < nsig) ; else {...}`                   324 (identical output)
 *   testing `xexp < px->prec` before `-4 <= xexp`  149, and 8 insn short
 *
 * The last one is a real finding in its own right: the two range tests are
 * NOT interchangeable. The ROM tests `-4 <= xexp` first and `xexp < px->prec`
 * second, and the reverse order costs eight instructions because px->prec has
 * to be loaded before the cheap constant test.
 *
 * WHAT THE ROM PINNED, each by exclusion:
 *
 *   The %g/%G range test is nested inside the first condition, not sequenced
 *   after it: `code == 'f' || ((code == 'g' || code == 'G') && -4 <= xexp &&
 *   xexp < px->prec)`. The `beq code,'f'` at 0x801D354C jumps straight into
 *   the fixed-point body and the g/G tests fall through to it.
 *
 *   The e/E body is the `else` of that, and it RE-TESTS g/G at its head
 *   (0x801D37E4) to do the %g demotion. The ROM reaches that test only when it
 *   is true; jump.c threaded the plain-e/E path straight past it to
 *   0x801D3834. So the demotion is the first statement of the else block, not
 *   a separate arm.
 *
 *   THE EXPONENT DIGITS ARE A NESTED CHAIN, and this is worth 14 words. The
 *   ROM tests `xexp < 100` FIRST and only then `xexp < 1000`:
 *
 *       if (100 <= xexp) {
 *           if (1000 <= xexp) { *p++ = '0' + xexp / 1000; xexp %= 1000; }
 *           *p++ = '0' + xexp / 100;  xexp %= 100;
 *       }
 *
 *   Two sequential `if`s test 1000 first and put the whole block in the wrong
 *   order.
 *
 *   THE SIGN BRANCH TESTS THE POSITIVE CASE. The ROM has `bltz` into the '-'
 *   arm with '+' on the fall-through, so the source is
 *   `if (0 <= xexp) *p++ = '+'; else { *p++ = '-'; xexp = -xexp; }`.
 *   Written the other way round cc1 emits `bgez` into the '+' arm.
 *
 *   `px->n1 += nsig;` comes BEFORE `px->nz1 = xexp - nsig;` in the
 *   `nsig < xexp` arm. The reverse order is one instruction SHORT (359) and 18
 *   words worse, because cc1 then forwards the stored px->n1 into the '.'
 *   write instead of reloading it the way the ROM does at 0x801D370C.
 *
 *   `p = "0"` is a string LITERAL, not a static. It is the "0" at 0x8010C910,
 *   which xldtob.c's own notes place after _Genld's body -- exactly where a
 *   literal lands, and it is also why `p` can stay a plain `char *` when the
 *   e/E path writes through it.
 *
 *   The tail's zero-pad total is n0 + n1 + nz1 + n2 + nz2 and deliberately
 *   does NOT include nz0, which is the member it is about to write.
 *   The guard is `(px->flags & (_FMI | _FZE)) == _FZE`, one `andi 0x14`
 *   against 0x10.
 *
 *   The '.' is charged to a different counter in each arm: `++px->n2` in the
 *   `nsig < xexp` arm (where n1 is not advanced) and `px->n1++` everywhere
 *   else. That asymmetry is the ROM's, not a slip.
 *
 * The frame is 0x30 and no local needs a stack slot: $s0 holds the
 * sign-extended nsig that the memcpy calls and the arithmetic after them
 * share, which is cse's pseudo rather than a source variable.
 */
#include <stddef.h>
#include <string.h>
#include "src/libultra/libc/xstdio.h"

/* Lay a converted value out in px->s: the digits from p, a decimal point, the
 * zero padding either side of it, and for %e/%E the exponent. px->prec, the
 * six length counters and the flag word are all read and written. */
void _Genld_801D34F8(_Pfd *px, char code, char *p, short nsig, short xexp) {
    if (nsig <= 0) {
        nsig = 1;
        p = "0";
    }
    if (code == 'f' || ((code == 'g' || code == 'G') && -4 <= xexp && xexp < px->prec)) {
        /* Fixed-point layout. */
        ++xexp;
        if (code != 'f') {
            if (!(px->flags & _FNO) && nsig < px->prec)
                px->prec = nsig;
            if ((px->prec -= xexp) < 0)
                px->prec = 0;
        }
        if (xexp <= 0) {
            /* Nothing before the point: 0.000ddd */
            px->s[px->n1++] = '0';
            if (0 < px->prec || (px->flags & _FNO))
                px->s[px->n1++] = '.';
            if (px->prec < -xexp)
                xexp = -px->prec;
            px->nz1 = -xexp;
            if ((px->prec += xexp) < nsig)
                nsig = px->prec;
            px->n2 = nsig;
            memcpy(px->s + px->n1, p, nsig);
            px->nz2 = px->prec - nsig;
        } else if (nsig < xexp) {
            /* The digits run out before the point: ddd000. */
            memcpy(px->s + px->n1, p, nsig);
            px->n1 += nsig;
            px->nz1 = xexp - nsig;
            if (0 < px->prec || (px->flags & _FNO)) {
                px->s[px->n1] = '.';
                ++px->n2;
            }
            px->nz2 = px->prec;
        } else {
            /* The point falls inside the digits: ddd.ddd */
            memcpy(px->s + px->n1, p, xexp);
            nsig -= xexp;
            px->n1 += xexp;
            if (0 < px->prec || (px->flags & _FNO))
                px->s[px->n1++] = '.';
            if (px->prec < nsig)
                nsig = px->prec;
            memcpy(px->s + px->n1, p + xexp, nsig);
            px->n1 += nsig;
            px->nz1 = px->prec - nsig;
        }
    } else {
        /* Scientific layout. %g and %G that got here are out of fixed-point
         * range, so they become %e and %E with one fewer digit of precision. */
        if (code == 'g' || code == 'G') {
            if (nsig < px->prec)
                px->prec = nsig;
            if (--px->prec < 0)
                px->prec = 0;
            code = code == 'g' ? 'e' : 'E';
        }
        px->s[px->n1++] = *p++;
        if (0 < px->prec || (px->flags & _FNO))
            px->s[px->n1++] = '.';
        if (0 < px->prec) {
            --nsig;
            if (px->prec < nsig)
                nsig = px->prec;
            memcpy(px->s + px->n1, p, nsig);
            px->n1 += nsig;
            px->nz1 = px->prec - nsig;
        }

        /* The exponent, always signed and at least two digits. */
        p = px->s + px->n1;
        *p++ = code;
        if (0 <= xexp)
            *p++ = '+';
        else {
            *p++ = '-';
            xexp = -xexp;
        }
        if (100 <= xexp) {
            if (1000 <= xexp) {
                *p++ = '0' + xexp / 1000;
                xexp %= 1000;
            }
            *p++ = '0' + xexp / 100;
            xexp %= 100;
        }
        *p++ = '0' + xexp / 10;
        *p++ = '0' + xexp % 10;
        px->n2 = p - (px->s + px->n1);
    }

    /* Zero-fill to the field width, unless the field is left-adjusted. */
    if ((px->flags & (_FMI | _FZE)) == _FZE) {
        int n = px->n0 + px->n1 + px->nz1 + px->n2 + px->nz2;

        if (n < px->width)
            px->nz0 = px->width - n;
    }
}
