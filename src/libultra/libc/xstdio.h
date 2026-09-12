#ifndef _XSTDIO_H_
#define _XSTDIO_H_

/* The private header the SDK's libc keeps beside its own sources: the surface
 * sprintf.c, xprintf.c, xlitob.c and xldtob.c share and that nothing outside
 * libc calls. It is reachable because the build passes -I$(dir $<), so a
 * quoted include resolves against the original source directory.
 *
 * Everything here is read out of the ROM's call sites, not assumed:
 *
 *   _Printf's four arguments are the ones sprintf at 0x801D2150 sets up --
 *   $a0 the address of the output callback at 0x801D21A8, $a1 the caller's
 *   buffer, $a2 the format string, $a3 the va_list. It returns the character
 *   count in $v0, and sprintf tests it with bltz before storing the
 *   terminator, so the count is signed.
 *
 *   The callback's own three arguments are the ones it forwards untouched to
 *   memcpy (destination, source, length), and it returns destination + length,
 *   which is what makes _Printf's repeated calls append.
 */
#include <stdarg.h>
#include <stddef.h>

typedef char *(*_Pft)(char *, const char *, size_t);

extern int _Printf(_Pft pfn, char *arg, const char *fmt, va_list ap);

/* The field descriptor _Printf builds on its own stack and hands to _Putfld,
 * which hands the same pointer on to _Litob and _Ldtob. Every offset below is
 * one the ROM addresses, and the grouping is forced by how the three functions
 * use them rather than assumed:
 *
 *   _Printf's frame puts the structure at sp+0x10 and passes that address as
 *   _Putfld's first argument, so sp+0x10+K is member K. After the call it adds
 *   up sp+0x1C through sp+0x30 -- members +0x0C through +0x20 -- and subtracts
 *   the total from sp+0x38, which is the width member at +0x28. Those six are
 *   therefore the field's own length counters, alternating text and zero-pad:
 *   _Printf emits n0 characters from the prefix buffer, nz0 zeros, n1 from
 *   px->s, nz1 zeros, n2 from px->s + n1, nz2 zeros, which is exactly a
 *   sign/prefix, a zero pad, the digits, and (for %f) a fraction and its pad.
 *
 *   +0x2C is the running character count: _Printf zeroes it before the format
 *   loop, adds every chunk length it writes into it, returns it, and _Putfld
 *   stores it through the pointer %n was given.
 *
 *   +0x30 is the flag word, built by or-ing the {1,2,4,8,0x10} table at
 *   0x8010C738 indexed by the offset strchr returns into " +-#0" -- so bit 1
 *   is ' ', 2 is '+', 4 is '-', 8 is '#', 0x10 is '0'. _Printf tests bit 4 to
 *   decide whether the width pad goes before or after the field, which is what
 *   identifies it as the left-adjust flag.
 *
 *   +0x34 is the length modifier as a single character, stored with `sb` and
 *   read back with `lbu`/`andi 0xFF`: 'h', 'l' or 'L', or zero when the format
 *   had none. _Printf folds a second 'l' into 'L' before storing it.
 *
 * The value at +0x00 is eight bytes reached three ways -- a signed 64-bit
 * compare, an unsigned 64-bit divide, and an `sdc1`/`ldc1` pair for %e/%f --
 * so it is a union of the three, not three fields. */
typedef struct {
    union {
        long long li;
        unsigned long long uli;
        double ld;
    } v;                    /* +0x00 */
    char *s;                /* +0x08 */
    int n0;                 /* +0x0C */
    int nz0;                /* +0x10 */
    int n1;                 /* +0x14 */
    int nz1;                /* +0x18 */
    int n2;                 /* +0x1C */
    int nz2;                /* +0x20 */
    int prec;               /* +0x24 */
    int width;              /* +0x28 */
    unsigned int nchar;     /* +0x2C */
    unsigned int flags;     /* +0x30 */
    char qual;              /* +0x34 */
} _Pfd;

/* The flag bits, read off the {1,2,4,8,0x10} table at 0x8010C738 against the
 * " +-#0" it is indexed by. The sixth word of that table is zero and is real
 * content, not padding: strchr returns the address of the terminating nul when
 * the character after the '%' is itself nul, which is offset 5. */
#define _FSP 0x01
#define _FPL 0x02
#define _FMI 0x04
#define _FNO 0x08
#define _FZE 0x10

extern void _Putfld(_Pfd *px, va_list *pap, char code, char *p);
extern void _Litob(_Pfd *px, char code);
extern void _Ldtob(_Pfd *px, char code);

/* The IEEE-754 double layout xldtob.c takes apart, all read off _Ldunscale at
 * 0x801D3460 rather than assumed. It addresses the double as four unsigned
 * shorts, big-endian, so the sign and exponent are in the first: it masks the
 * first half-word with 0x7FF0 and shifts right by 4 to get the exponent, so
 * _DMASK is 0x7FF0 and _DOFF is 4; it compares that against 0x7FF for the
 * reserved exponent, so _DMAX is 0x07FF; it tests the remaining 0x000F of the
 * first half-word plus the other three for a non-zero fraction, so _DFRAC is
 * 0x000F; and it reports the exponent as "xchar - 0x3FE" after forcing the
 * field to 0x3FF, so _DBIAS is 0x03FE and the mantissa it leaves behind is in
 * [1, 2) for a value of m/2 * 2^pex.
 *
 * The three classification codes are the constants the function returns: -1
 * for a finite value, 1 for an infinity (reserved exponent, zero fraction),
 * 2 for a NaN (reserved exponent, non-zero fraction), 0 for a zero. */
#define _DFRAC 0x000F
#define _DMASK 0x7FF0
#define _DMAX  0x07FF
#define _DOFF  4
#define _DBIAS 0x03FE

#define _FINITE (-1)
#define _INF    1
#define _NAN    2

extern short _Ldunscale(short *pex, double *px);

#endif /* _XSTDIO_H_ */
