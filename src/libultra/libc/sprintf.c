/* libc/sprintf.c -- sprintf and the output callback it hands to _Printf, vram
 * 0x801D2150-0x801D21DC (ROM 0xD3150-0xD31DC).
 *
 * Both seams are pad-proofs: the twelve nops at 0x801D2144 that end string.c
 * pad up to 0x801D2150, and the single nop at 0x801D21DC pads up to _Printf
 * at 0x801D21E0. No padding inside the run, so the two functions are one
 * object -- which is also the only grouping that makes sense, since sprintf
 * takes the address of the callback with lui/addiu %hi/%lo.
 *
 * The object emits no rodata: the next rodata run after epirawread.c's assert
 * pair is _Printf's " +-#0" at 0x8010C730.
 *
 * The callback's name is ours -- it is static and the ROM does not spell it.
 * Everything else is read out of the ROM: the argument order, the signed test
 * on _Printf's return before the terminator is stored, and the fact that the
 * callback returns s + n rather than memcpy's result (the ROM computes
 * "addu $v0, $s1, $s0" from the saved incoming pointer and length, not from
 * memcpy's $v0).
 */
#include <stdarg.h>
#include <stddef.h>
#include <string.h>
#include "xstdio.h"

static char *_Sprintf_out(char *s, const char *buf, size_t n);

int sprintf(char *s, const char *fmt, ...) {
    va_list ap;
    int ans;

    va_start(ap, fmt);
    ans = _Printf(&_Sprintf_out, s, fmt, ap);
    va_end(ap);

    if (ans >= 0) {
        s[ans] = '\0';
    }
    return ans;
}

static char *_Sprintf_out(char *s, const char *buf, size_t n) {
    memcpy(s, buf, n);
    return s + n;
}
