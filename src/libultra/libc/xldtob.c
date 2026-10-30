/* libc/xldtob.c -- the floating-point conversion behind printf's
 * %e/%E/%f/%g/%G, vram 0x801D3020-0x801D3A98 (ROM 0xD4020-0xD4A98). Three
 * functions, all three now written, and the object has no assembly left.
 *
 * What the carve rests on:
 *
 *   Boundaries. Both seams are pad-proofs: the eight nops at 0x801D3018 that
 *   end ldiv.c below, and the eight at 0x801D3A98 that pad up to libgcc's
 *   __divdi3 at 0x801D3AA0 above. Nothing pads between the three functions, so
 *   they are one object.
 *
 *   Identity. The object owns the .rodata run at 0x8010C8B0: nine doubles
 *   10, 100, 1e4, 1e8, 1e16, 1e32, 1e64, 1e128, 1e256 -- a binary ladder, each
 *   the square of the one before, which is how a double gets scaled into
 *   decimal range in log2(exponent) steps and not by repeated division. The
 *   three bytes at 0x8010C8F8 are "NaN" and the three at 0x8010C8FC are "Inf",
 *   which is what the conversion substitutes for the reserved exponent; 1.0 at
 *   0x8010C900 and 1e8 at 0x8010C908 are scaling constants; and "0" at
 *   0x8010C910 is the pad the digit generator emits. Nothing outside this run
 *   of text refers to any of it.
 *
 *   The split into three. _Ldtob is the entry point _Putfld calls, and it is
 *   the only caller anywhere in the ROM of either of the other two: 0x801D3460
 *   takes a double apart into mantissa and binary exponent (hence
 *   _Ldunscale), and 0x801D34F8 turns the scaled value into digits and owns
 *   the "0" pad and the divide-by-ten constants (hence _Genld).
 *
 *   The three function names and the file name are the reference
 *   decompilations' and are not spelled by this ROM -- the object does not
 *   assert. The grouping, the order and the call structure are the ROM's.
 *
 * _Ldtob LANDED 2026-10-30, 272/272. It now owns the .rodata run at
 * 0x8010C8B0-0x8010C910 through a ".rodata, libultra/libc/xldtob" subsegment
 * (the xprintf.c precedent): the nine-double ladder and the "NaN"/"Inf"
 * strings are file-scope statics, emitted at parse time, so they come first
 * and in declaration order (ladder at C8B0, "NaN\0" at C8F8, "Inf\0" at
 * C8FC), and 1.0 and 1e8 are cc1's pooled literals, landing 8-aligned right
 * after at C900/C908. _Genld's "0" pad at 0x8010C910 and the run's tail
 * padding still live in main_rdata2c2e, which is re-cut at 0xD910.
 *
 * HOW THE LAST SIX WORDS CLOSED, because it retracts two claims of the
 * preserved candidate (notes/nearmiss/_Ldtob_266of272.c kept for its other
 * facts). The residual was one idiom at two sites: the ROM computes
 * `lh $v1,xexp / addiu $v0,$a0,K / addu $s2,$v0,$v1` -- (prec + K) + xexp --
 * where the reconstruction emitted `lh $v0 / addiu $v0,$v0,K / addu
 * $s2,$a0,$v0` -- prec + (xexp + K). The candidate's header attributed that
 * to fold-const canonicalising the operand tree, and its eleven spellings
 * were all rewrites INSIDE one statement structure, so they all folded the
 * same way. What fixed both sites was the STATEMENT structure: writing each
 * site as a single expression that reads px->prec directly as the left
 * operand of one plus whose right operand is the whole ternary --
 *
 *     nsig = px->prec + ((code == 'f') ? 10 + xexp : 6);
 *     n = px->prec + ((code == 'f') ? 1 + xexp : (code == 'e' || code == 'E'));
 *
 * retiring both the default/override pair at the first site and the
 * block-scope `int prec` local at the second. One PLUS_EXPR (mem, cond)
 * expands to load-prec, evaluate-arm(lh, addiu), addu; the split/hoisted
 * forms fed fold a chain of PLUSes it canonicalised to the other grouping.
 * Everything else the candidate pinned held: the block-scope ldiv_t, the
 * single px->s read before the Inf/NaN select, the table-indexed scaling
 * loops, the `0 < nsig && 0.0 < x` condition order, the rounding block
 * `c = '0'; if (n < nsig) c = '5' <= p[n] ? '9' : '0';`, and the
 * `nsig = p - &ac[1]` spelling.
 */
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include "xstdio.h"

/* Forward declarations. _Genld's definition lives below _Ldunscale because the
 * ROM lays the three texts out in that order (entry point first), but _Ldtob
 * calls it; D_8010C910 is the "0" pad itself -- the object references the
 * blob byte by name, the same mechanism the guide documents for D_80108CAC
 * (only the resolved address matters; %lo(D_8010C910) assembles identically
 * to a literal's section-symbol reference). */
extern void _Genld(_Pfd *px, char code, char *p, short nsig, short xexp);
extern char D_8010C910[];

static const double powers[] = {
    1e1, 1e2, 1e4, 1e8, 1e16, 1e32, 1e64, 1e128, 1e256,
};
static const char nan[] = "NaN";
static const char inf[] = "Inf";

void _Ldtob(_Pfd *px, char code) {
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
        nsig = px->prec + ((code == 'f') ? 10 + xexp : 6);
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
        n = px->prec + ((code == 'f') ? 1 + xexp : (code == 'e' || code == 'E'));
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


/* Split a double into a mantissa in [1, 2) left in place and a binary exponent
 * written through pex, and classify it. Two details are the ROM's and not a
 * choice made here:
 *
 *   the exponent field is forced to 0x3FF (_DBIAS + 1) while the exponent
 *   reported is xchar - _DBIAS, so the caller reads the result as m/2 * 2^pex
 *   with m in [1, 2);
 *
 *   the final arm tests "xchar < 0" and returns _NAN. That arm is unreachable
 *   -- xchar comes out of a mask-and-shift and cannot be negative -- but the
 *   ROM contains it: 0x801D34DC is a bltz on the same register the blez above
 *   it already proved non-positive, with the zero case falling through to
 *   "*pex = 0; return 0". Spelling the last two arms the other way round
 *   (testing "0 == xchar" first) compiles to a bnez and reorders the tail;
 *   that is the difference between 26/38 and 38/38.
 */
short _Ldunscale(short *pex, double *px) {
    unsigned short *ps = (unsigned short *)px;
    short xchar = (*ps & _DMASK) >> _DOFF;

    if (xchar == _DMAX) {
        *pex = 0;
        return (*ps & _DFRAC) != 0 || ps[1] != 0 || ps[2] != 0 || ps[3] != 0 ? _NAN : _INF;
    } else if (0 < xchar) {
        *ps = (*ps & ~_DMASK) | ((_DBIAS + 1) << _DOFF);
        *pex = xchar - _DBIAS;
        return _FINITE;
    } else if (xchar < 0) {
        return _NAN;
    } else {
        *pex = 0;
        return 0;
    }
}

void _Genld(_Pfd *px, char code, char *p, short nsig, short xexp)
{
    const char point = '.';
    if (nsig <= 0)
    {
        nsig = 1,

        p = D_8010C910;   /* the pad lands at 0x8010C910, in main_rdata2c2e */
    }

    if (code == 'f' || ((code == 'g' || code == 'G') && (-4 <= xexp) && (xexp < px->prec)))
    {         /* 'f' format */
        ++xexp; /* change to leading digit count */
        if (code != 'f')
        { /* fixup for 'g' */
            if (!(px->flags & _FNO) && nsig < px->prec)
            {
                px->prec = nsig;
            }
            if ((px->prec -= xexp) < 0)
            {
                px->prec = 0;
            }
        }
        if (xexp <= 0)
        { /* digits only to right of point */
            px->s[px->n1++] = '0';
            if (0 < px->prec || px->flags & _FNO)
            {
                px->s[px->n1++] = point;
            }
            if (px->prec < -xexp)
            {
                xexp = -px->prec;
            }
            px->nz1 = -xexp;
            px->prec += xexp;
            if (px->prec < nsig)
            {
                nsig = px->prec;
            }
            memcpy(&px->s[px->n1], p, px->n2 = nsig);
            px->nz2 = px->prec - nsig;
        }
        else if (nsig < xexp)
        { /* zeros before point */
            memcpy(&px->s[px->n1], p, nsig);
            px->n1 += nsig;
            px->nz1 = xexp - nsig;
            if (0 < px->prec || px->flags & _FNO)
            {
                px->s[px->n1] = point, ++px->n2;
            }
            px->nz2 = px->prec;
        }
        else
        { /* enough digits before point */
            memcpy(&px->s[px->n1], p, xexp);
            px->n1 += xexp;
            nsig -= xexp;
            if (0 < px->prec || px->flags & _FNO)
            {
                px->s[px->n1++] = point;
            }
            if (px->prec < nsig)
            {
                nsig = px->prec;
            }
            memcpy(&px->s[px->n1], p + xexp, nsig);
            px->n1 += nsig;
            px->nz1 = px->prec - nsig;
        }
    }
    else
    { /* 'e' format */
        if (code == 'g' || code == 'G')
        { /* fixup for 'g' */
            if (nsig < px->prec)
            {
                px->prec = nsig;
            }
            if (--px->prec < 0)
            {
                px->prec = 0;
            }
            code = code == 'g' ? 'e' : 'E';
        }
        px->s[px->n1++] = *p++;
        if (0 < px->prec || px->flags & _FNO)
        {
            px->s[px->n1++] = point;
        }
        if (0 < px->prec)
        { /* put fraction digits */
            if (px->prec < --nsig)
            {
                nsig = px->prec;
            }
            memcpy(&px->s[px->n1], p, nsig);
            px->n1 += nsig;
            px->nz1 = px->prec - nsig;
        }
        p = (char *)&px->s[px->n1]; /* put exponent */
        *p++ = code;
        if (0 <= xexp)
        {
            *p++ = '+';
        }
        else
        { /* negative exponent */
            *p++ = '-';
            xexp = -xexp;
        }
        if (100 <= xexp)
        { /* put oversize exponent */
            if (1000 <= xexp)
            {
                *p++ = xexp / 1000 + '0', xexp %= 1000;
            }
            *p++ = xexp / 100 + '0', xexp %= 100;
        }
        *p++ = xexp / 10 + '0', xexp %= 10;
        *p++ = xexp + '0';
        px->n2 = p - (char *)&px->s[px->n1];
    }
    if ((px->flags & (_FZE | _FMI)) == _FZE)
    { /* pad with leading zeros */
        int n =
            px->n0 + px->n1 + px->nz1 + px->n2 + px->nz2;

        if (n < px->width)
        {
            px->nz0 = px->width - n;
        }
    }
}

