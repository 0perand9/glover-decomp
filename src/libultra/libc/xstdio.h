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

#endif /* _XSTDIO_H_ */
