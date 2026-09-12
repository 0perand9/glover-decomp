/* io/sptask.c -- the RSP task loader, vram 0x801CE4F0-0x801CE728. Two
 * functions, and no pad between them, so they are one object:
 *
 *   0x801CE4F0  osSpTaskLoad     131 instructions
 *   0x801CE6FC  osSpTaskStartGo   11 instructions
 *
 * osSpTaskLoad is identified by what it does with its argument: it reads the
 * OSTask fields at the offsets libultra's OSTask gives them, calls
 * osVirtualToPhysical on each of the ucode, ucode_data, data and yield
 * pointers, copies the task block into the static at 0x802AD630 with bcopy
 * (0x801D1D00), waits out __osSpDeviceBusy, drives __osSpRawStartDma for the
 * IMEM and DMEM transfers and finishes with __osSpSetPc.
 *
 * osSpTaskStartGo is identified outright by its constant: it spins on
 * __osSpDeviceBusy and then calls __osSpSetStatus(0x125), which is
 * CLR_HALT | CLR_BROKE | CLR_SSTEP | SET_INTR_BREAK -- the "go" word. Its
 * OSTask argument is never read, which is the SDK's own signature rather than
 * an artefact of the recovery.
 *
 * Boundaries: 12-byte pad ending at 0x801CE4F0 below, 8-byte pad at
 * 0x801CE728 above.
 */
#include "common.h"

/* Only the tag field is reached from this file; osSpTaskLoad, which reads the
 * rest, is still assembly and carries its own offsets. */
typedef struct {
    /* 0x00 */ u32 type;
} OSTask;

#define SP_CLR_HALT       0x00001
#define SP_CLR_BROKE      0x00004
#define SP_CLR_SSTEP      0x00020
#define SP_SET_INTR_BREAK 0x00100

extern s32 __osSpDeviceBusy(void);
extern void __osSpSetStatus(u32);

#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/sptask/osSpTaskLoad.s")

void osSpTaskStartGo(OSTask *tp) {
    while (__osSpDeviceBusy()) {
        ;
    }
    __osSpSetStatus(SP_CLR_HALT | SP_CLR_BROKE | SP_CLR_SSTEP | SP_SET_INTR_BREAK);
}
