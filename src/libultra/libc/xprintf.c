/* libc/xprintf.c -- the printf engine, vram 0x801D21E0-0x801D2C0C (ROM
 * 0xD31E0-0xD3C0C). Two functions; _Putfld is written, _Printf is still a
 * GLOBAL_ASM pragma (346/348, see notes/nearmiss/).
 *
 * What the carve rests on:
 *
 *   Boundaries. Both seams are pad-proofs, not flush bets: the single nop at
 *   0x801D21DC that ends sprintf.c below, and the single nop at 0x801D2C0C
 *   that pads up to xlitob.c at 0x801D2C10 above. Nothing pads between the two
 *   functions, so they are one object.
 *
 *   Identity, and this one the ROM spells rather than implies. _Printf owns
 *   three pieces of .rodata and uses each in a way only printf's format parser
 *   does: it hands " +-#0" at 0x8010C730 to strchr for every character it sees
 *   after a '%', turns the returned offset into an index into the
 *   {1, 2, 4, 8, 0x10} table at 0x8010C738 and ors that bit into its flag
 *   word; it compares the next character against '*' (0x2A) and, when it
 *   matches, pulls an int off the va_list -- twice, once for the width and
 *   once again after a '.' (0x2E) for the precision, with the same
 *   round-up-to-4 pointer step both times; and it hands "hlL" at 0x8010C750 to
 *   strchr for the length modifier, with the special case that a second 'l'
 *   is folded into 'L'. _Putfld's switch on the conversion character is the
 *   84-entry jump table at 0x8010C758, whose entries all target addresses
 *   inside _Putfld and whose span (0x54 entries from '%' at 0x25 through 'x'
 *   at 0x78) is exactly the printable range a conversion character can take.
 *
 *   The two work as a pair: _Printf calls _Putfld once per conversion with the
 *   field descriptor it has just filled in on its own stack, then adds up the
 *   six length fields _Putfld wrote back and works out how much padding the
 *   field still needs.
 *
 * Rodata. This object owns the run 0x8010C730-0x8010C8A8 and it is now carved
 * as its own subsegment. Three of the four pieces still come from _Printf.s,
 * because splat migrates the rodata a pragma'd function references into that
 * function's .s; the fourth, the jump table, is emitted by the C below, which
 * is the only source for those 336 bytes once _Putfld stops being assembly.
 * The eight bytes at 0x8010C8A8 are the linker's inter-section padding up to
 * xldtob.c's 16-byte boundary and hold stale buffer text ("\0__alloc") rather
 * than zeros -- the same oracle sirawwrite.c documents -- so they cannot come
 * from an .align and are carved as their own `rodata` subsegment.
 *
 * The .data at 0x801F5600-0x801F5650 is this object's too: thirty-two spaces
 * and thirty-two zeros, the chunks _Printf writes a field's width and zero
 * padding from. They are in .data and not .rodata, which says the original
 * declared them without const, and _Printf's chunk size is read off them
 * rather than chosen -- it emits min(n, sizeof(pad) - 1) per call, which is
 * why the comparison in the ROM is the UNSIGNED `sltiu ,0x21` of
 * `n < sizeof(pad)` and not a signed compare against 32. They stay in
 * main_data_c while _Printf is assembly, since nothing else references them.
 */
#include <stddef.h>
#include <string.h>
#include "xstdio.h"

/* _Printf and the first three pieces of the run. splat migrates only the
 * first rodata symbol a pragma'd function references into that function's .s
 * -- D_8010C730, the " +-#0" string -- so the bit table and "hlL" need units
 * of their own, named here in ascending rodata address so they land between
 * the string and _Putfld's jump table. */
#pragma GLOBAL_ASM("asm/nonmatchings/libultra/libc/xprintf/_Printf.s")
#pragma GLOBAL_ASM("asm/nonmatchings/libultra/libc/xprintf/D_8010C738.s")
#pragma GLOBAL_ASM("asm/nonmatchings/libultra/libc/xprintf/D_8010C750.s")

/* Convert one field. px is the descriptor _Printf built, pap the caller's
 * va_list (by address, so the conversion can consume arguments), code the
 * conversion character, and p a scratch buffer the sign and any "0x" prefix
 * are written into.
 *
 * Facts the ROM pins here, each shown by excluding the alternative:
 *
 *   The six length counters are cleared by ONE chained assignment. The stores
 *   come out in nz2, n2, nz1, n1, nz0, n0 order -- descending -- which is what
 *   a chain emits; six separate statements emit them ascending.
 *
 *   The argument fetch is an if/else CHAIN with a store in every arm, not a
 *   conditional expression. Both spell the same three cases, and cross-jumping
 *   merges the two four-byte arms either way, but the ROM RELOADS px->v.li for
 *   the 'h' truncation immediately after storing it. That reload only exists
 *   because the value reaching the truncation is the merge of three separate
 *   stores, so cse has no single value to forward; the conditional-expression
 *   form keeps the result in a register pair, skips the reload and comes out
 *   five instructions short at 52/303.
 *
 *   The tail that sets px->s and calls _Litob is written in both integer arms.
 *   cc1's cross-jumping produces the ROM's shared label at 0x801D29CC by
 *   itself; writing the call once after the switch does not.
 */
void _Putfld(_Pfd *px, va_list *pap, char code, char *p) {
    px->n0 = px->nz0 = px->n1 = px->nz1 = px->n2 = px->nz2 = 0;

    switch (code) {
    case 'c':
        p[px->n0++] = va_arg(*pap, int);
        break;

    case 'd':
    case 'i':
        if (px->qual == 'l') {
            px->v.li = va_arg(*pap, long);
        } else if (px->qual == 'L') {
            px->v.li = va_arg(*pap, long long);
        } else {
            px->v.li = va_arg(*pap, int);
        }
        if (px->qual == 'h') {
            px->v.li = (short)px->v.li;
        }
        if (px->v.li < 0) {
            p[px->n0++] = '-';
        } else if (px->flags & _FPL) {
            p[px->n0++] = '+';
        } else if (px->flags & _FSP) {
            p[px->n0++] = ' ';
        }
        px->s = &p[px->n0];
        _Litob(px, code);
        break;

    case 'o':
    case 'u':
    case 'x':
    case 'X':
        if (px->qual == 'l') {
            px->v.li = va_arg(*pap, long);
        } else if (px->qual == 'L') {
            px->v.li = va_arg(*pap, long long);
        } else {
            px->v.li = va_arg(*pap, int);
        }
        if (px->qual == 'h') {
            px->v.uli = (unsigned short)px->v.uli;
        } else if (px->qual == '\0') {
            px->v.uli = (unsigned int)px->v.uli;
        }
        if (px->flags & _FNO) {
            p[px->n0++] = '0';
            if (code == 'x' || code == 'X') {
                p[px->n0++] = code;
            }
        }
        px->s = &p[px->n0];
        _Litob(px, code);
        break;

    case 'e':
    case 'E':
    case 'f':
    case 'g':
    case 'G':
        px->v.ld = va_arg(*pap, double);
        /* The sign comes off the top half-word of the double rather than an
         * FP compare: the ROM reads it with lhu and masks 0x8000, which is
         * the same way _Ldunscale gets at the exponent field. */
        if (*(unsigned short *)&px->v.ld & 0x8000) {
            p[px->n0++] = '-';
        } else if (px->flags & _FPL) {
            p[px->n0++] = '+';
        } else if (px->flags & _FSP) {
            p[px->n0++] = ' ';
        }
        px->s = &p[px->n0];
        _Ldtob(px, code);
        break;

    case 'n':
        /* The 'L' arm stores a zero high word rather than a sign extension,
         * which is what makes px->nchar unsigned: an int would have given
         * `sra $v0, $v1, 31` at 0x801D2B04 instead of `addu $v0, $zero, $zero`.
         * The 'l' arm is identical to the default one and cross-jumping merges
         * them, which is why the ROM's `beq $v1, 'l'` reaches the last arm. */
        if (px->qual == 'h') {
            *va_arg(*pap, short *) = px->nchar;
        } else if (px->qual == 'l') {
            *va_arg(*pap, long *) = px->nchar;
        } else if (px->qual == 'L') {
            *va_arg(*pap, long long *) = px->nchar;
        } else {
            *va_arg(*pap, int *) = px->nchar;
        }
        break;

    case 'p':
        px->v.li = (long)va_arg(*pap, void *);
        px->s = &p[px->n0];
        _Litob(px, 'x');
        break;

    case 's':
        px->s = va_arg(*pap, char *);
        px->n1 = strlen(px->s);
        if (0 <= px->prec && px->prec < px->n1) {
            px->n1 = px->prec;
        }
        break;

    case '%':
        p[px->n0++] = '%';
        break;

    default:
        p[px->n0++] = code;
        break;
    }
}

/* The eight bytes of inter-section padding at the top of this object's rodata
 * run. No C in this file emits them, and they are not zeros, so they need a
 * unit of their own; see the header comment. */
#pragma GLOBAL_ASM("asm/nonmatchings/libultra/libc/xprintf/D_8010C8A8.s")
