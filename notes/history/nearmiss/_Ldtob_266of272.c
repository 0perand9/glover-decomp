/* _Ldtob, libc/xldtob.c at 0x801D3020 -- 266/272, EXACT LENGTH, six words
 * short of byte-exact. Derived from the ROM disassembly.
 *
 * PROVENANCE. The earlier _Ldtob_246of272.c in this directory contains its
 * header comment ONLY -- the C body was never written to disk. This body was
 * rebuilt from the ROM. Its recorded facts were still worth their keep: the
 * block-scope ldiv_t, the inlined three-byte memcpy, reading px->s before the
 * string select, indexing the powers table, and the digit-loop condition order
 * are all confirmed below and all were needed.
 *
 * HOW TO MEASURE IT, and this matters because the two routes disagree on the
 * LENGTH. Under the standard harness it is 273 instructions, one long, 266
 * LCS:
 *
 *     SDK=1 AS_OPT=-O2 SEGSCORE=1 bash tools/try_match.sh \
 *         notes/history/nearmiss/_Ldtob_266of272.c _Ldtob_801D3020 '-O2 -G0'
 *
 * Through the OTHER double-pooling route it is 272 instructions, exactly the
 * ROM's length, and 266/272 flat:
 *
 *     cc1-sn0001 -O2 -G0
 *     fixup_asm.py --sdk --no-pool-doubles
 *     as -EB -march=mips2 -G 0 -mabi=32 -no-pad-sections -O2 --no-construct-floats
 *
 * A CODEGEN FACT THIS PROVES, and it corrects MATCHING_GUIDE.md. The guide's
 * "li.s and li.d take different routes" section says of the two ways to get a
 * double pooled: "Both emit the same two instructions, so `.text` is
 * unaffected; they differ in how `.rdata` is laid out." **That is wrong, and
 * this function is the counterexample.** When `fixup_asm` pools the double it
 * writes the pool inline -- `.rdata / .align 3 / $FP1: .word / .text` -- in the
 * middle of the instruction stream, and GNU `as` then emits a hazard `nop`
 * across that section switch. Here `li.d $f22,1e8` follows two
 * `mtc1 $0,$f24/$f25`, and the inline-pool route produces
 *
 *     mtc1 $0,$f24 ; mtc1 $0,$f25 ; nop ; lui $at ; ldc1 $f22
 *
 * against the ROM's
 *
 *     mtc1 $0,$f24 ; mtc1 $0,$f25 ; lui $at ; ldc1 $f22
 *
 * The `--no-construct-floats` route has no section switch and no nop. So the
 * routes differ in `.text` by one word whenever a pooled double follows a
 * coprocessor move, and **xldtob.c must take the `--no-construct-floats`
 * route**: `FIXUPFLAGS := --sdk --no-pool-doubles` plus `--no-construct-floats`
 * in ASFLAGS_C, the way the gu objects are already built. Nothing in the TU
 * verifies today that would contradict it -- _Ldunscale is byte-exact and has
 * no FP constants -- so the choice was genuinely open and is now settled by
 * measurement.
 *
 * THE RESIDUAL IS SIX WORDS, ALL ONE IDIOM AT TWO SITES. Both are
 * `px->prec + K + xexp` with xexp a short in memory:
 *
 *   ROM  0x801D3208  lh $v1,xexp / addiu $v0,$a0,0xA / addu $s2,$v0,$v1
 *   ours             lh $v0,xexp / addiu $v0,$v0,0xA / addu $s2,$a0,$v0
 *
 *   ROM  0x801D3340  lh $v1,xexp / addiu $v0,$a1,0x1 / addu $a3,$v0,$v1
 *   ours             lhu $v0,xexp / addiu $v0,$v0,0x1 / addu $a3,$a1,$v0
 *
 * Same three opcodes, same count; the ROM groups `(prec + K) + xexp` and cc1
 * groups `prec + (xexp + K)`. Because ours attaches the constant to xexp the
 * low half-word suffices and cc1 picks `lhu` at the second site; the ROM's
 * grouping needs the sign extension and gets `lh`.
 *
 * ELEVEN spellings were measured and every one that parses gives the same 266:
 *
 *   prec + 10 + xexp              266   (this file)
 *   xexp + (prec + 10)            266
 *   (prec + 10) + xexp            266
 *   xexp + prec + 10              266
 *   prec + 10 + (int)xexp         266
 *   nsig = prec + 10; nsig += xexp;            265
 *   nsig = prec + 10; nsig = nsig + xexp;      265
 *   i = prec + 10; nsig = i + xexp;            120, and 271 long
 *   i = xexp; nsig = prec + 10 + i;            264
 *   the same four at the second site           266 each
 *
 * fold-const.c normalises the chain before expand sees it, so the grouping is
 * not a source choice under this cc1. This is the same class of residual as
 * _Printf's two `andi`s: an instruction multiset and register set that are
 * already the ROM's, with one canonicalisation between them.
 *
 * WHAT THIS SESSION SETTLED, each by exclusion.
 *
 *   THE FUNCTION USES `default; if (cond) override;` IN THREE PLACES, and this
 *   is what took it from 244 to 266. An if/else costs words at each:
 *
 *     `nsig = px->prec + 6; if (code == 'f') nsig = px->prec + 10 + xexp;`
 *     The ROM loads px->prec ONCE, before the `code` test, and reorg puts the
 *     `+ 6` in the branch's delay slot. Written as if/else, cc1 reloads
 *     px->prec inside each arm, leaves the slot empty and needs a `j`: +4
 *     instructions. A block-scope `int prec = px->prec;` also fixes the reload
 *     but keeps the `j`; the default/override form is one word better and
 *     needs no local.
 *
 *     `c = '0'; if (n < nsig) c = '5' <= p[n] ? '9' : '0';`
 *     The ROM's `addiu $v1,$zero,0x30` sits in the `beqz`'s delay slot with no
 *     `j` anywhere. The if/else form puts the else arm after the then arm with
 *     a `j` to the merge.
 *
 *   The second `code == 'f'` test (the one that computes what _Genld is passed)
 *   is NOT a default/override -- the ROM's else arm genuinely sits at a label
 *   past the 'f' arm, with only its first instruction stolen into the delay
 *   slot. It needs the block-scope `int prec = px->prec;` instead, because the
 *   ROM loads px->prec before the branch there too. Two separate block-scope
 *   locals, not one function-scope one: the ROM holds the two in $a0 and $a1,
 *   which one pseudo cannot do.
 *
 *   `nsig = p - &ac[1]` and not `p - 1 - ac`. fold turns the latter into
 *   `p - (ac + 1)`, which is one instruction SHORT (271) and 174/272. Also
 *   excluded: `(p - ac) - 1` (263), `p - ac; --nsig;` (263), `--p; p - ac;`
 *   (264). A two-statement temp `q = p - 1; nsig = q - ac;` also reaches 266
 *   with the identical instruction stream, but it is a one-use local added for
 *   score and `p - &ac[1]` makes it unnecessary, so it is not used.
 *
 *   EACH SCALING LOOP NEEDS ITS OWN COUNTER, confirmed. Sharing the digit
 *   loop's `i` stretches a live range across the `ldiv` call and forces a
 *   callee-saved register where the ROM has the call-clobbered $v1. Rebuilding
 *   with one shared counter scored 214; splitting them scored 244.
 *
 * READ OFF THE ROM, all of it needed:
 *
 *   The frame is 0x80. `ac` is the only function-scope BLK local and gets
 *   0x18; the address-taken `xexp` gets 0x38 in the scalar phase; the
 *   `ldiv_t` lands at 0x40, ABOVE the scalar, which a function-scope BLK local
 *   cannot be -- so it is declared inside the inner digit loop.
 *
 *   `x = px->v.ld` is read BEFORE the _Ldunscale call (`ldc1 $f20,0($s3)` at
 *   0x801D3058). _Ldunscale rewrites that double's exponent field as a side
 *   effect and this function never reads it again, so the value the algorithm
 *   scales is the original one and the load cannot move after the call.
 *
 *   px->s is read into a local before the Inf/NaN string is selected
 *   (`lw $a3,0x8($s3)` ahead of the `bne`), and the three-byte copy is an
 *   inlined memcpy -- `lb`/`lb`/`lb` then `sb`/`sb`/`sb`, with px->s loaded
 *   once. Three `px->s[i] = q[i]` statements reload px->s before every store.
 *
 *   The exponent conversion is `xexp * 30103 / 100000 - 4` in int arithmetic:
 *   0x7597 is 30103 and the magic 0x14F8B589 with `mfhi >> 13` is the signed
 *   divide by 100000, i.e. multiplication by log10(2).
 *
 *   The two scaling loops INDEX the powers table (`x *= powers[k]`); loop.c
 *   strength-reduces that to the walking pointer the ROM has, and puts the
 *   `la` in the preheader after the entry guard, which is where the ROM has
 *   it. Walking a pointer in the source puts the `la` before the guard.
 *
 *   The multiply branch's counter is a plain int (`(-xexp + 3) & ~3`, no
 *   truncation) and the divide branch's is a copy of the short xexp
 *   (`xexp &= ~3;` then the loop reads it back), which is why only the divide
 *   branch sign-extends a register.
 *
 *   The digit-loop condition is `0 < nsig && 0.0 < x` in that order: the ROM's
 *   `and $v0,$v0,$v1` takes the integer test as its first operand.
 *
 *   `p += 8` happens TWICE per group -- once to the end of the group before
 *   the digits are written backwards into it, once to step past it.
 *
 *   _Genld's signature is the one its only caller sets up:
 *   (px, code, p, nsig, xexp), the fifth word at sp+0x10, the last two
 *   sign-extended shorts.
 *
 * The nine doubles are a binary ladder, each the square of the one before,
 * which is how a value gets scaled into decimal range in log2 steps. When this
 * lands, xldtob.c's rodata run 0x8010C8B0-0x8010C918 has to come out of
 * main_rdata2c2e into its own subsegment: the ladder and the two strings are
 * file-scope statics and come first in declaration order, then _Ldtob's pooled
 * 1.0 and 1e8, then _Genld's "0".
 */
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "src/libultra/libc/xstdio.h"

extern void _Genld(_Pfd *px, char code, char *p, short nsig, short xexp);

static const double powers[] = {
    1e1, 1e2, 1e4, 1e8, 1e16, 1e32, 1e64, 1e128, 1e256,
};
static const char nan[] = "NaN";
static const char inf[] = "Inf";

void _Ldtob_801D3020(_Pfd *px, char code) {
    char ac[32];
    char *p = ac;
    double x = px->v.ld;
    short xexp;
    short n;
    int nsig;
    int i, j, k, m;
    int cls;

    if (px->prec < 0)
        px->prec = 6;
    else if (px->prec == 0 && (code == 'g' || code == 'G'))
        px->prec = 1;

    cls = _Ldunscale(&xexp, &px->v.ld);
    if (0 < cls) {
        char *s = px->s;
        const char *q = cls == _NAN ? nan : inf;

        px->n1 = 3;
        memcpy(s, q, 3);
        return;
    }
    if (cls == 0) {
        xexp = 0;
        n = 0;
    } else {
        double factor;

        if (x < 0.0)
            x = -x;

        /* The decimal exponent, rounded down to a multiple of four, and the
         * value scaled into range by the binary ladder. */
        xexp = xexp * 30103 / 100000 - 4;
        if (xexp < 0) {
            j = (-xexp + 3) & ~3;
            xexp = -j;
            for (k = 0; 0 < j; j >>= 1, ++k)
                if (j & 1)
                    x *= powers[k];
        } else if (0 < xexp) {
            factor = 1.0;
            xexp &= ~3;
            for (j = xexp, k = 0; 0 < j; j >>= 1, ++k)
                if (j & 1)
                    factor *= powers[k];
            x /= factor;
        }

        /* How many significant digits are worth generating. */
        nsig = px->prec + 6;
        if (code == 'f')
            nsig = px->prec + 10 + xexp;
        if (20 <= nsig)
            nsig = 19;

        /* Generate the digits eight at a time: take the integer part, write
         * its eight decimal digits backwards into the group, then scale the
         * fraction back up by 1e8. */
        *p++ = '0';
        while (0 < nsig && 0.0 < x) {
            long lo;

            nsig -= 8;
            lo = (long)x;
            p += 8;
            if (0 < nsig)
                x = (x - (double)lo) * 1e8;
            i = 8;
            while (0 < lo) {
                ldiv_t qr;

                if (--i < 0)
                    break;
                qr = ldiv(lo, 10);
                *--p = qr.rem + '0';
                lo = qr.quot;
            }
            while (0 <= --i)
                *--p = '0';
            p += 8;
        }

        /* Drop the leading zeros, charging each one to the exponent. */
        nsig = p - &ac[1];
        xexp += 7;
        for (p = &ac[1]; *p == '0'; ++p) {
            --xexp;
            --nsig;
        }

        /* Where the digits get cut, and the rounding that goes with it. */
        {
            int prec = px->prec;

            if (code == 'f')
                n = prec + 1 + xexp;
            else
                n = prec + (code == 'e' || code == 'E');
        }
        if (nsig < n)
            n = nsig;
        if (0 < n) {
            char c;

            /* Round half up: walk back over the run of digits that would
             * carry, then step the one before it. */
            c = '0';
            if (n < nsig)
                c = '5' <= p[n] ? '9' : '0';
            for (m = n - 1; p[m] == c; --m)
                --n;
            if (c == '9')
                ++p[m];
            if (m < 0) {
                --p;
                ++n;
                ++xexp;
            }
        }
    }
    _Genld(px, code, p, n, xexp);
}
