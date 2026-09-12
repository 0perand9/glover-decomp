/* io/vi.c -- __osViInit, vram 0x801CE950-0x801CEA54, plus the object's own
 * .data at 0x801F4700-0x801F4768.
 *
 * The file is vi.c rather than viinit.c because the object owns the state as
 * well as the function, and the ROM says so outright: the words at 0x801F4760
 * and 0x801F4764 hold 0x801F4700 and 0x801F4730, which is the compiler writing
 * out "&vi[0]" and "&vi[1]" for two pointers initialised at compile time. The
 * 96 zero bytes they point into are the two 0x30-byte context records, and
 * they are .data and not .bss because cc1-sn0001 puts an explicitly
 * zero-initialised static there. So the array, the two pointers and the
 * function are one object, in declaration order, with no gaps.
 *
 * What the function does, all of it read off the ROM:
 *   - bzero(vi, 0x60), the "addiu $a1, $zero, 0x60" in the call's delay slot;
 *   - point __osViCurr and __osViNext at the two records;
 *   - set both records' retraceCount to 1 and both framep to 0x80000000. The
 *     ROM stores the NEXT record's field before the CURR record's in both
 *     pairs, which is the order two separate statements written next-first
 *     produce;
 *   - pick a mode table on osTvType: 0 takes 0x801F5520, 2 takes 0x801F5570,
 *     anything else falls through to 0x801F54D0, which is what names the three
 *     as PAL, MPAL and NTSC;
 *   - set the next context's state to 0x20 (VI_STATE_BLACK) and copy the
 *     mode's control word into it;
 *   - spin on VI_CURRENT_REG until the half-line count is 10 or less ("sltiu
 *     $v0, $v0, 0xB", so the compare is unsigned), blank the display by
 *     writing 0 to VI_CONTROL_REG, and hand over to __osViSwapContext.
 *
 * Boundaries: 12-byte pad ending at 0x801CE950 below, 12-byte pad at
 * 0x801CEA54 above.
 */
#include <PR/os_internal.h>
#include <PR/rcp.h>
#include "viint.h"

extern void bzero(void *, s32);
extern void __osViSwapContext(void);

static __OSViContext vi[2] = { 0 };

__OSViContext *__osViCurr = &vi[0];
__OSViContext *__osViNext = &vi[1];

void __osViInit(void) {
    bzero(vi, sizeof(vi));

    __osViCurr = &vi[0];
    __osViNext = &vi[1];

    __osViNext->retraceCount = 1;
    __osViCurr->retraceCount = 1;
    __osViNext->framep = (void *)0x80000000;
    __osViCurr->framep = (void *)0x80000000;

    if (osTvType == OS_TV_TYPE_PAL) {
        __osViNext->modep = &osViModePalLan1;
    } else if (osTvType == OS_TV_TYPE_MPAL) {
        __osViNext->modep = &osViModeMpalLan1;
    } else {
        __osViNext->modep = &osViModeNtscLan1;
    }

    __osViNext->state = VI_STATE_BLACK;
    __osViNext->control = __osViNext->modep->comRegs.ctrl;

    while (IO_READ(VI_CURRENT_REG) > 10) {
        ;
    }

    IO_WRITE(VI_CONTROL_REG, 0);
    __osViSwapContext();
}
