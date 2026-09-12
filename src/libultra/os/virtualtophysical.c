/* os/virtualtophysical.c -- osVirtualToPhysical, vram 0x801C7D90-0x801C7DE4.
 * One function, which is the whole object. The symbol was already named in
 * linker_scripts/symbol_addrs.txt from an earlier pass; this carve gives it a
 * file and a matching body.
 *
 * The two range tests are in the ROM as "vaddr - 0x80000000 <= 0x1FFFFFFF" and
 * "vaddr + 0x60000000 <= 0x1FFFFFFF", which is what gcc makes of the SDK's
 * IS_KSEG0/IS_KSEG1 pair of half-open interval tests; the shared 0x1FFFFFFF is
 * hoisted into $v1 once and used by both the comparisons and both the
 * conversions.
 *
 * Boundaries: 4-byte pad ending at 0x801C7D90 below (the object below is
 * __osSetCompare, three instructions of hand-written assembly), 12-byte pad at
 * 0x801C7DE4 above, before __osProbeTLB.
 */
#include "common.h"

#define K0BASE 0x80000000
#define K1BASE 0xA0000000
#define K2BASE 0xC0000000

#define IS_KSEG0(x)   ((u32)(x) >= K0BASE && (u32)(x) < K1BASE)
#define IS_KSEG1(x)   ((u32)(x) >= K1BASE && (u32)(x) < K2BASE)
#define K0_TO_PHYS(x) ((u32)(x) & 0x1FFFFFFF)
#define K1_TO_PHYS(x) ((u32)(x) & 0x1FFFFFFF)

extern u32 __osProbeTLB(void *);

u32 osVirtualToPhysical(void *vaddr) {
    if (IS_KSEG0(vaddr)) {
        return K0_TO_PHYS(vaddr);
    } else if (IS_KSEG1(vaddr)) {
        return K1_TO_PHYS(vaddr);
    } else {
        return __osProbeTLB(vaddr);
    }
}
