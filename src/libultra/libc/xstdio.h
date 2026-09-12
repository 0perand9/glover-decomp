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
