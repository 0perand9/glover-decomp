/* libc/string.c -- the three string routines the N64 SDK's libc keeps in one
 * object, vram 0x801D20C0-0x801D2144 (ROM 0xD30C0-0xD3144).
 *
 * The object is bounded on both sides by alignment padding, so neither seam is
 * a bet: bzero's last instruction ends flush at 0x801D20C0 below, and the
 * twelve nops at 0x801D2144 above pad up to sprintf.c's start at 0x801D2150.
 * Inside the run there is no padding at all, which is what says the three
 * functions are one object rather than three.
 *
 * The three are named, not guessed. strchr is the function _Printf calls on
 * the flag string " +-#0" at 0x8010C730; strlen is what _Putfld calls on a
 * converted field; memcpy is called by _Litob and by sprintf.c's output
 * callback. The grouping and the file name agree with libultra's own
 * libc/string.c, which holds exactly these three in this order.
 *
 * Codegen fact proved here, not assumed: this compiler's plain `char` is
 * UNSIGNED. Every character load in the object is `lbu` with no sign
 * extension, and `char ch = c;` at the head of strchr is what emits the
 * `andi $a1, $a1, 0xFF` at 0x801D20C4 -- a signed char would have produced
 * sll/sra there instead. Writing the comparison against the int parameter
 * directly drops that andi and the function no longer matches.
 */
#include <string.h>

char *strchr(const char *s, int c) {
    char ch = c;

    while (*s != ch) {
        if (*s == '\0') {
            return NULL;
        }
        s++;
    }
    return (char *)s;
}

size_t strlen(const char *s) {
    const char *p = s;

    while (*p != '\0') {
        p++;
    }
    return p - s;
}

void *memcpy(void *s1, const void *s2, size_t n) {
    char *p = (char *)s1;
    const char *q = (const char *)s2;

    while (n > 0) {
        *p++ = *q++;
        n--;
    }
    return s1;
}
