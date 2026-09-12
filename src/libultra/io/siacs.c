/* io/siacs.c -- the SI access mutex, vram 0x801CF7D0-0x801CF8B8. Three
 * functions, 58 instructions, no pad between them:
 *
 *   0x801CF7D0  __osSiCreateAccessQueue
 *   0x801CF824  __osSiGetAccess
 *   0x801CF890  __osSiRelAccess
 *
 * They share one one-slot message queue: the buffer at 0x802AE890 and the
 * OSMesgQueue at 0x802AE8A0, plus the created-once flag at 0x801F54B0.
 * Instruction for instruction the same object as io/piacs.c at 0x801D1B60.
 *
 * Three things the ROM decides here.
 *
 *  * __osSiCreateAccessQueue is non-static `__inline`, and both halves of
 *    that are forced. It cannot be static: osContInit calls the out-of-line
 *    body at 0x801CFA10, from io/controller.c. It cannot be an ordinary
 *    function either: __osSiGetAccess does NOT call it, it open-codes the
 *    flag store, the osCreateMesgQueue and the osSendMesg at
 *    0x801CF838-0x801CF86C. `__inline` without `static` emits both forms, and
 *    they differ exactly as the ROM has them: the standalone copy keeps the
 *    queue address in $s0 across its two calls (the value is live across a
 *    call, so it earns a callee-saved register), the inlined copy
 *    re-materialises it with a fresh lui/addiu at each use because each range
 *    dies inside the caller's own block. Same idiom as func_80189040 in
 *    tools/MATCHING_GUIDE.md.
 *  * The wait is OS_MESG_BLOCK and the post is OS_MESG_NOBLOCK, read off the
 *    "addiu $a2, $zero, 0x1" in osRecvMesg's delay slot against the
 *    "addu $a2, $zero, $zero" in both osSendMesg's.
 *  * The buffer and the queue are ordinary global commons, NOT a buffer plus
 *    an invented filler static. The 12-byte gap between them is COMMON
 *    alignment: the original linker aligned each common to the power of two
 *    at or above its size, capped at 16, so a 4-byte buffer sits at offset 0
 *    and a 0x18-byte queue at 0x10. GNU as records exactly that alignment on
 *    a bare `.comm` (measured: 4 -> 4, 0x18 -> 16, 0x74 -> 16, 0x1000 -> 16),
 *    and --sort-common=ascending walks the object's commons lowest alignment
 *    first, which puts them in this order. That flag is load-bearing and is
 *    not ld's default -- the default is no sort at all, i.e. link-hash-table
 *    order, under which this object comes out right and io/piacs.c's
 *    identically declared pair comes out reversed.
 *
 * The created-once flag is explicitly zero-initialised, so cc1-sn0001 puts it
 * in .data rather than .bss -- the same quirk that placed io/aisetnextbuf.c's
 * flag and io/vimgr.c's device-manager record. It is `static` here and NOT in
 * io/piacs.c, and that asymmetry is the ROM's: nothing outside this object
 * touches 0x801F54B0, while osCreatePiManager reads the PI twin at 0x801F55F0
 * directly at 0x801D04E4.
 *
 * Boundaries: 8-byte pads on both sides, at 0x801CF7C8 and 0x801CF8B8.
 */
#include "../os/osint.h"

extern void osCreateMesgQueue(OSMesgQueue *mq, OSMesg *msg, s32 msgCount);
extern s32 osRecvMesg(OSMesgQueue *mq, OSMesg *msg, s32 flag);

#define NUM_SI_MESSAGES 1

static u32 __osSiAccessQueueCreated = 0;

OSMesg __osSiAccessBuf[NUM_SI_MESSAGES];
OSMesgQueue __osSiAccessQueue;

__inline void __osSiCreateAccessQueue(void) {
    __osSiAccessQueueCreated = 1;
    osCreateMesgQueue(&__osSiAccessQueue, __osSiAccessBuf, NUM_SI_MESSAGES);
    osSendMesg(&__osSiAccessQueue, NULL, OS_MESG_NOBLOCK);
}

void __osSiGetAccess(void) {
    OSMesg dummy;

    if (!__osSiAccessQueueCreated) {
        __osSiCreateAccessQueue();
    }
    osRecvMesg(&__osSiAccessQueue, &dummy, OS_MESG_BLOCK);
}

void __osSiRelAccess(void) {
    osSendMesg(&__osSiAccessQueue, NULL, OS_MESG_NOBLOCK);
}
