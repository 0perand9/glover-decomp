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
 *
 * THE STATIC. `tmpTask` is this object's only file-scope state and the reason
 * the file was blocked for several sessions: it is genuine .bss (cc1-sn0001
 * emits an explicitly zero-initialised static as .data, so an address this
 * high can only be an uninitialised one), and until glover.yaml declared a
 * .bss layout there was nothing to put it at 0x802AD630. Its address is read
 * straight out of the instruction stream -- osSpTaskLoad materialises
 * 0x802AD630 at 0x801CE500 and every field access is an offset off it -- and
 * ownership is closed: every reference to the range 0x802AD630..0x802AD670
 * anywhere in .text is from this function. See the .bss section of
 * glover.yaml.
 *
 * WHY THE LOCAL POINTER. `OSTask *tptr = &tmpTask;` is not a stylistic
 * choice, it is what the ROM's register allocation requires, and the
 * alternative was excluded by measurement rather than by score-chasing.
 * Spelled with `&tmpTask` at the call sites and `tmpTask.t.x` at the field
 * accesses, cc1 materialises the address afresh at each of the three calls
 * that take it (`la $a1`, `la $a0`, `la $a2`) and separately hoists
 * `&tmpTask + 8` into the last loop's preheader -- three instructions more
 * than the ROM, 17/131. The ROM instead builds the address ONCE into $s1
 * before the bcopy and thereafter copies it (`addu $a1, $s1, $zero`) and
 * indexes off it (`lw $a2, 0x8($s1)`), which is what a pointer pseudo live
 * across the whole body looks like; nothing later in the pass pipeline can
 * create such a pseudo ahead of the first call, so it was in the source.
 * With the pointer the function is 131/131. Note that the field accesses
 * still come out as absolute %hi/%lo pairs -- cse's table is reset at each of
 * the seven if-statements, so the pseudo is only available again in the
 * straight-line run at the end, which is exactly where the ROM's two
 * $s1-relative loads are.
 */
#include "common.h"
#include <PR/os_internal.h>

/* Every offset and width here is read off this function: the seven
 * osVirtualToPhysical fixups pin the pointer fields at 0x10/0x18/0x20/0x28/
 * 0x2C/0x30/0x38, the yielded path pins the size words that follow two of
 * them, the final DMA pins ucode_boot/ucode_boot_size at 0x08/0x0C, and the
 * 0x40-byte bcopy pins the total size. The NAMES are libultra's documented
 * OSTask_t members. */
typedef struct {
    /* 0x00 */ u32 type;
    /* 0x04 */ u32 flags;
    /* 0x08 */ u64 *ucode_boot;
    /* 0x0C */ u32 ucode_boot_size;
    /* 0x10 */ u64 *ucode;
    /* 0x14 */ u32 ucode_size;
    /* 0x18 */ u64 *ucode_data;
    /* 0x1C */ u32 ucode_data_size;
    /* 0x20 */ u64 *dram_stack;
    /* 0x24 */ u32 dram_stack_size;
    /* 0x28 */ u64 *output_buff;
    /* 0x2C */ u64 *output_buff_size;
    /* 0x30 */ u64 *data_ptr;
    /* 0x34 */ u32 data_size;
    /* 0x38 */ u64 *yield_data_ptr;
    /* 0x3C */ u32 yield_data_size;
} OSTask_t;

typedef union {
    OSTask_t t;
    long long int force_structure_alignment;
} OSTask;

/* Bit 0 is the one osSpTaskYielded sets and this function clears in the
 * caller's task; bit 2 is the one that decides whether the yielded ucode
 * pointer has to be read back out of the yield buffer. */
#define OS_TASK_YIELDED  0x0001
#define OS_TASK_LOADABLE 0x0004

/* The yield buffer's size. The ROM only shows the +0xBFC, i.e. the last word
 * of the buffer; 0xC00 is the size libultra publishes for it and the two
 * agree. */
#define OS_YIELD_DATA_SIZE 0xC00

#define SP_DMEM_START 0x04000000
#define SP_IMEM_START 0x04001000

/* SP_STATUS write bits. The four in the 0x2B00 this function writes, plus the
 * four osSpTaskStartGo's 0x125 writes -- the two constants are consistent
 * with one bit assignment, which is what makes the decode more than a guess. */
#define SP_CLR_HALT       0x00001
#define SP_CLR_BROKE      0x00004
#define SP_CLR_SSTEP      0x00020
#define SP_SET_INTR_BREAK 0x00100
#define SP_CLR_SIG0       0x00200
#define SP_CLR_SIG1       0x00800
#define SP_CLR_SIG2       0x02000

extern void bcopy(const void *, void *, int);
extern void osWritebackDCache(void *, s32);
extern void __osSpSetStatus(u32);
extern s32 __osSpSetPc(void *);
extern s32 __osSpRawStartDma(s32, u32, void *, u32);

static OSTask tmpTask;

void osSpTaskLoad(OSTask *tp) {
    OSTask *tptr = &tmpTask;

    bcopy(tp, tptr, sizeof(OSTask));

    if (tptr->t.ucode != NULL) {
        tptr->t.ucode = (u64 *)osVirtualToPhysical(tptr->t.ucode);
    }
    if (tptr->t.ucode_data != NULL) {
        tptr->t.ucode_data = (u64 *)osVirtualToPhysical(tptr->t.ucode_data);
    }
    if (tptr->t.dram_stack != NULL) {
        tptr->t.dram_stack = (u64 *)osVirtualToPhysical(tptr->t.dram_stack);
    }
    if (tptr->t.output_buff != NULL) {
        tptr->t.output_buff = (u64 *)osVirtualToPhysical(tptr->t.output_buff);
    }
    if (tptr->t.output_buff_size != NULL) {
        tptr->t.output_buff_size = (u64 *)osVirtualToPhysical(tptr->t.output_buff_size);
    }
    if (tptr->t.data_ptr != NULL) {
        tptr->t.data_ptr = (u64 *)osVirtualToPhysical(tptr->t.data_ptr);
    }
    if (tptr->t.yield_data_ptr != NULL) {
        tptr->t.yield_data_ptr = (u64 *)osVirtualToPhysical(tptr->t.yield_data_ptr);
    }

    if (tptr->t.flags & OS_TASK_YIELDED) {
        tptr->t.ucode_data = tptr->t.yield_data_ptr;
        tptr->t.ucode_data_size = tptr->t.yield_data_size;
        tp->t.flags &= ~OS_TASK_YIELDED;

        if (tptr->t.flags & OS_TASK_LOADABLE) {
            /* The ROM reads this through the CALLER's yield pointer, not the
             * copy's -- the copy's has already been run through
             * osVirtualToPhysical above, and IO_READ wants an address it can
             * or 0xA0000000 into. */
            tptr->t.ucode = (u64 *)IO_READ((u32)tp->t.yield_data_ptr + OS_YIELD_DATA_SIZE - 4);
        }
    }

    osWritebackDCache(tptr, sizeof(OSTask));

    __osSpSetStatus(SP_SET_INTR_BREAK | SP_CLR_SIG0 | SP_CLR_SIG1 | SP_CLR_SIG2);

    while (__osSpSetPc((void *)SP_IMEM_START) == -1) {
        ;
    }
    while (__osSpRawStartDma(OS_WRITE, SP_DMEM_START + 0xFC0, tptr, sizeof(OSTask)) == -1) {
        ;
    }
    while (__osSpDeviceBusy()) {
        ;
    }
    while (__osSpRawStartDma(OS_WRITE, SP_IMEM_START, tptr->t.ucode_boot,
                            tptr->t.ucode_boot_size) == -1) {
        ;
    }
}

void osSpTaskStartGo(OSTask *tp) {
    while (__osSpDeviceBusy()) {
        ;
    }
    __osSpSetStatus(SP_CLR_HALT | SP_CLR_BROKE | SP_CLR_SSTEP | SP_SET_INTR_BREAK);
}
