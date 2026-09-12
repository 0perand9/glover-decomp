/* libc/xlitob.c -- the integer conversion behind printf's %d/%i/%o/%u/%x/%X,
 * vram 0x801D2C10-0x801D2E54 (ROM 0xD3C10-0xD3E54). One function, which is the
 * whole object.
 *
 * What the carve rests on:
 *
 *   Boundaries. Both seams are pad-proofs, not flush bets -- the single nop at
 *   0x801D2C0C that ends xprintf.c below, and the twelve nops at 0x801D2E54
 *   that pad up to ldiv.c above. Nothing pads inside, and there is nothing
 *   inside to pad: the run holds exactly one function.
 *
 *   Identity. _Putfld reaches it with a direct jal from two of the arms its
 *   84-entry conversion jump table dispatches to, and nothing else in the ROM
 *   calls it. The body picks a radix off the conversion character it is passed
 *   in $a1, selects the upper-case digit string when that character is 'X',
 *   then peels digits off a 64-bit value with __umoddi3, __udivdi3 and lldiv
 *   and memcpy's them into the caller's buffer.
 *
 *   The file NAME is the reference decompilations' and is not spelled by this
 *   ROM: the object does not assert and emits no rodata of its own.
 *
 * The .data this object owns, ROM 0xF6650-0xF6680 / vram
 * 0x801F5650-0x801F5680, is the two digit strings. They are in .data and not
 * .rodata, which is what says the original declared them WITHOUT const --
 * every const object in this region is in .rodata. Each is seventeen bytes
 * rounded to twenty, because gcc's DATA_ALIGNMENT bumps an array to a word;
 * the eleven bytes above the second one are the object's alignment padding up
 * to the 16-byte boundary, emitted by fixup_asm's --pad-data16.
 *
 * Codegen facts this function pins, each by exclusion rather than by score:
 *
 *   The radix arms are laid out 10, 16, 8 with the 'o' test reaching its arm
 *   by a forward `beq`, so the 'o' arm is the ELSE of the outer test and not
 *   the first arm of an if/else-if chain -- cc1 always emits a then-arm first,
 *   and spelling it "if (code == 'o') base = 8; else ..." scores 135/145 with
 *   the arm in the wrong place. The inner test is `and` of two `sltu $zero`,
 *   i.e. `code != 'x' && code != 'X'` with radix 10 on its true side; the
 *   equality spelling `code == 'x' || code == 'X'` folds to `or` of two
 *   `sltiu ,1` and is a further five words wrong.
 *
 *   `px->v.li < 0` is one `lw` of the high word plus `bgez`: combine narrows
 *   the DImode load to an SImode one, which is also why it does not share the
 *   register pair the unsigned copy of the value was just loaded into.
 */
#include <stdlib.h>
#include <string.h>
#include "xstdio.h"

static char ldigits[] = "0123456789abcdef";
static char udigits[] = "0123456789ABCDEF";

void _Litob(_Pfd *px, char code) {
    char ac[24];
    char *digs;
    int base;
    int i;
    unsigned long long ull;

    digs = ldigits;
    if (code == 'X') {
        digs = udigits;
    }

    if (code != 'o') {
        if (code != 'x' && code != 'X') {
            base = 10;
        } else {
            base = 16;
        }
    } else {
        base = 8;
    }

    ull = px->v.uli;
    i = sizeof(ac);
    if ((code == 'd' || code == 'i') && px->v.li < 0) {
        ull = -ull;
    }

    if (ull != 0 || px->prec != 0) {
        ac[--i] = digs[ull % base];
    }
    px->v.uli = ull / base;

    while (0 < px->v.li && 0 < i) {
        lldiv_t qr = lldiv(px->v.li, base);

        px->v.li = qr.quot;
        ac[--i] = digs[qr.rem];
    }

    px->n1 = sizeof(ac) - i;
    memcpy(px->s, &ac[i], px->n1);

    if (px->n1 < px->prec) {
        px->nz0 = px->prec - px->n1;
    }
    if (px->prec < 0 && (px->flags & (_FMI | _FZE)) == _FZE) {
        i = px->width - px->n0 - px->nz0 - px->n1;
        if (0 < i) {
            px->nz0 += i;
        }
    }
}
