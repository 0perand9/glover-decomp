#ifndef _STDLIB_H_
#define _STDLIB_H_

/* The two division-result structures the SDK's libc/ldiv.c returns. Both are
 * read straight off the ROM: ldiv at 0x801D2E60 stores quotient then
 * remainder as two words through the hidden return pointer in $a0, and lldiv
 * at 0x801D2EE4 stores the same pair as four words, so quot precedes rem in
 * each and lldiv_t is sixteen bytes. */
typedef struct {
    long quot;
    long rem;
} ldiv_t;

typedef struct {
    long long quot;
    long long rem;
} lldiv_t;

extern ldiv_t ldiv(long, long);
extern lldiv_t lldiv(long long, long long);

#endif /* _STDLIB_H_ */
