/* io/vimgr.c -- the VI manager, vram 0x801CEAA0-0x801CEDD0. Two functions and
 * no pad between them, so one object:
 *
 *   0x801CEAA0  osCreateViManager  102 instructions
 *   0x801CEC38  viMgrMain           94 instructions
 *   0x801CEDB0  (viMgrMain's epilogue, 8 instructions -- see below)
 *
 * osCreateViManager is identified by its call sequence, which is the VI
 * manager's setup and nothing else: __osTimerServicesInit, osCreateMesgQueue,
 * osSetEventMesg twice, osGetThreadPri, osSetThreadPri, __osDisableInt,
 * osCreateThread, __osViInit, osStartThread, __osRestoreInt -- and it takes
 * viMgrMain's address as the thread entry, which is what ties the two
 * functions into one object independently of the padding.
 *
 * viMgrMain is the thread body: it blocks on osRecvMesg, and on each retrace
 * calls __osViGetCurrentContext and __osViSwapContext and forwards the event
 * to the client queue.
 *
 * 0x801CEDB0 is NOT a third function, and it is not a defect either. viMgrMain
 * never returns, so its epilogue is unreachable; cc1 emits one anyway, and
 * compiling viMgrMain reproduces those eight words. The separate
 * `#pragma GLOBAL_ASM("...func_801CEDB0.s")` this file used to carry is
 * therefore gone -- which is the outcome io/devmgr.c's identical shape
 * predicted.
 *
 * Boundaries: 8-byte pad ending at 0x801CEAA0 below; the upper seam is FLUSH --
 * the epilogue ends exactly on the 16-byte boundary at 0x801CEDD0 with no pad,
 * and the object above is osGetThreadPri, which belongs to os/ rather than to
 * the VI manager.
 *
 * ---------------------------------------------------------------------------
 * THE STATE THIS OBJECT OWNS, and how each address was established.
 *
 * .bss, 0x802AD670-0x802AE890, eight statics, contiguous and in declaration
 * order. The layout is not inferred from the declaration order -- it is read
 * off the instruction stream, and the ROM corroborates it twice over:
 *
 *   0x802AD670  retrace         u16, the only thing viMgrMain's own body
 *                               loads and stores absolutely
 *   0x802AD678  viThread        0x1B0, the OSThread osCreateThread is handed
 *   0x802AD828  (8 bytes)       unreferenced, and not explicable as padding --
 *                               see the declaration below, which sets out why
 *                               an object has to be there
 *   0x802AD830  viThreadStack   0x1000
 *   0x802AE830  viEventQueue    0x18, and osCreateThread is passed 0x802AE830
 *                               as the stack TOP -- viThreadStack + 0x1000 is
 *                               exactly where the next static begins, which is
 *                               a second, independent derivation of both the
 *                               stack size and the grouping
 *   0x802AE848  viEventBuf[5]   0x14, osCreateMesgQueue's msg array, and its
 *                               count argument is the literal 5
 *   0x802AE860  viRetraceMsg    0x18, the message stamped with type 13
 *   0x802AE878  viCounterMsg    0x18, the message stamped with type 14
 *
 * The block's lower end is closed too: io/sptask.c's tmpTask ends at exactly
 * 0x802AD670. See the .bss section of glover.yaml.
 *
 * .data, 0x801F4770-0x801F478C: __osViDevMgr, and reference closure proves it
 * belongs here -- every reference to those seven words anywhere in the ROM is
 * one of osCreateViManager's own. It is .data rather than .bss because it is
 * explicitly zero-initialised, which cc1-sn0001 emits as .data; that is the
 * same rule that put io/aisetnextbuf.c's flag and io/vi.c's contexts in .data.
 * The field offsets are not guessed: osPiGetCmdQueue reads __osPiDevMgr.active
 * at +0x00 and returns &__osPiDevMgr.cmdQueue at +0x08, which fixes the first
 * three words of the same structure from a different object.
 *
 * ---------------------------------------------------------------------------
 * TWO THINGS THE ROM FIXES THAT ARE EASY TO GET WRONG.
 *
 * 1. `oldPri = -1;` sits immediately before the osGetThreadPri call, not at
 *    the top of the function. Written at the top -- the obvious place, and
 *    where a reader would expect it -- everything still compiles to the same
 *    102 instructions, but $s2 and $s3 swap roles throughout: the ROM gives
 *    $s2 to oldPri and $s3 to &viEventQueue, and the early spelling gives the
 *    address $s2. That is a global-allocator priority decision
 *    (floor_log2(refs) * refs / live_length) and the two candidates are only
 *    9% apart, so the live range of oldPri is the thing the ROM is recording.
 *    Sinking the initialiser to its use site shortens that range and the
 *    assignment flips; the `li -1` still ends up in __osTimerServicesInit's
 *    delay slot, which is why the two spellings are indistinguishable by eye.
 *    11 words differ with it at the top, 0 with it here.
 *
 * 2. `saveCount` is ONE variable, reused by the first-time branch and by the
 *    accumulation below it, and the difference is assigned back to it rather
 *    than being an expression argument. Written as two separate temporaries,
 *    or as `__osCurrentTime += (OSTime)(__osBaseCounter - saveCount)`, the
 *    value never reaches the callee-saved register the ROM keeps it in and the
 *    function comes out one instruction short.
 *
 * A NOTE ON `first`. It is initialised to 0 and the only other assignment to
 * it is also 0, so the branch it guards cannot execute -- that is what the ROM
 * says (`addu $s1, $zero, $zero` before the loop, and again inside the branch)
 * and the eleven instructions are really in the image. cc1 does not fold it
 * away because the initialisation and the test are in different extended basic
 * blocks, so cse never sees them together. The block is transcribed as found;
 * nothing here is doing the work of making it look reachable.
 */
#include "common.h"
#include "viint.h"
#include "../os/osint.h"

/* The message header the event messages carry. type at +0x00 and pri at +0x02
 * are the two fields osCreateViManager stores (sh then sb), retQueue at +0x04
 * is the word it clears, and viMgrMain dispatches on the halfword at +0x00 of
 * whatever osRecvMesg hands back. */
typedef struct {
    /* 0x00 */ u16 type;
    /* 0x02 */ u8  pri;
    /* 0x03 */ u8  status;
    /* 0x04 */ OSMesgQueue *retQueue;
} OSMesgHdr;

/* 0x18 bytes -- the spacing between viRetraceMsg and viCounterMsg, and again
 * between viCounterMsg and the end of this object's .bss. Only the header is
 * reached from here; the remaining four words are the SDK's own shape. */
typedef struct {
    /* 0x00 */ OSMesgHdr hdr;
    /* 0x08 */ void *dramAddr;
    /* 0x0C */ u32 devAddr;
    /* 0x10 */ u32 size;
    /* 0x14 */ void *piHandle;
} OSIoMesg;

/* See the .data note above: +0x00 and +0x08 come from osPiGetCmdQueue, +0x04
 * and +0x0C..+0x18 from the six stores osCreateViManager makes here. */
typedef struct {
    /* 0x00 */ s32 active;
    /* 0x04 */ OSThread *thread;
    /* 0x08 */ OSMesgQueue *cmdQueue;
    /* 0x0C */ OSMesgQueue *evtQueue;
    /* 0x10 */ OSMesgQueue *acsQueue;
    /* 0x14 */ s32 (*dma)(s32, u32, void *, u32);
    /* 0x18 */ s32 (*edma)(void *, s32, u32, void *, u32);
} OSDevMgr;

#define OS_MESG_PRI_NORMAL 0

/* The two event slots, as the first arguments of the two osSetEventMesg calls
 * give them: 7 for the retrace and 3 for the counter. */
#define OS_EVENT_COUNTER 3
#define OS_EVENT_VI      7

/* The two message types, as the halfwords stamped into the two messages give
 * them, and as viMgrMain's dispatch compares against. */
#define OS_MESG_TYPE_VRETRACE 13
#define OS_MESG_TYPE_COUNTER  14

/* The stack is 0x1000 because osCreateThread is handed 0x802AE830 and the
 * array starts at 0x802AD830. The queue holds 5 because that is the literal
 * osCreateMesgQueue is called with. */
#define VIM_STACKSIZE  0x1000
#define VIM_NUM_EVENTS 5

static OSDevMgr __osViDevMgr = { 0 };

extern void osCreateMesgQueue(OSMesgQueue *, OSMesg *, s32);
extern s32  osRecvMesg(OSMesgQueue *, OSMesg *, s32);
extern void osSetEventMesg(OSEvent, OSMesgQueue *, OSMesg);
extern OSPri osGetThreadPri(OSThread *);
extern void osSetThreadPri(OSThread *, OSPri);
extern void osCreateThread(OSThread *, OSId, void (*)(void *), void *, void *, OSPri);
extern void __osTimerServicesInit(void);
extern void __osTimerInterrupt(void);
extern void __osViInit(void);
extern void __osViSwapContext(void);
extern __OSViContext *__osViGetCurrentContext(void);

static void viMgrMain(void *);

static u16 retrace;
static OSThread viThread;
/* Eight bytes, 8-aligned, that the ROM reserves between viThread and
 * viThreadStack and that NOTHING in the image references -- so its name, type
 * and purpose are not recoverable and are not being invented here. It is
 * declared because the two alternative explanations for the hole are both
 * excluded by measurement, which makes an eight-byte object the only thing
 * left:
 *
 *  - "our OSThread is eight bytes too small" is excluded by io/pimgr.c, where
 *    osCreatePiManager's thread is at 0x802AE990 and the stack top it passes
 *    osCreateThread is 0x802AFB40; at the same 0x1000 stack size that puts the
 *    stack base at 0x802AEB40, exactly 0x1B0 above the thread, with no gap.
 *  - "the assembler 16-aligns a large .lcomm" is excluded by viThread itself:
 *    its size 0x1B0 is a multiple of 16, so any size-threshold rule that
 *    16-aligned the 0x1000 stack would also have 16-aligned viThread, and the
 *    ROM puts viThread at offset 8.
 *
 * cc1 emits an unreferenced file-scope static, which is what makes this
 * expressible at all. If a later carve finds a reference into 0x802AD828,
 * replace this with the real declaration. */
static u64 unused_802AD828;
static u64 viThreadStack[VIM_STACKSIZE / sizeof(u64)];
static OSMesgQueue viEventQueue;
static OSMesg viEventBuf[VIM_NUM_EVENTS];
static OSIoMesg viRetraceMsg;
static OSIoMesg viCounterMsg;

void osCreateViManager(OSPri pri) {
    OSPri oldPri;
    OSPri entryPri;
    u32 savedMask;

    if (__osViDevMgr.active != 0) {
        return;
    }

    __osTimerServicesInit();

    osCreateMesgQueue(&viEventQueue, viEventBuf, VIM_NUM_EVENTS);

    viRetraceMsg.hdr.type = OS_MESG_TYPE_VRETRACE;
    viRetraceMsg.hdr.pri = OS_MESG_PRI_NORMAL;
    viRetraceMsg.hdr.retQueue = NULL;

    viCounterMsg.hdr.type = OS_MESG_TYPE_COUNTER;
    viCounterMsg.hdr.pri = OS_MESG_PRI_NORMAL;
    viCounterMsg.hdr.retQueue = NULL;

    osSetEventMesg(OS_EVENT_VI, &viEventQueue, &viRetraceMsg);
    osSetEventMesg(OS_EVENT_COUNTER, &viEventQueue, &viCounterMsg);

    /* Not at the top of the function -- see note 1 in the header comment. */
    oldPri = -1;

    entryPri = osGetThreadPri(NULL);
    if (entryPri < pri) {
        oldPri = entryPri;
        osSetThreadPri(NULL, pri);
    }

    savedMask = __osDisableInt();

    __osViDevMgr.active = 1;
    __osViDevMgr.thread = &viThread;
    __osViDevMgr.cmdQueue = &viEventQueue;
    __osViDevMgr.evtQueue = &viEventQueue;
    __osViDevMgr.acsQueue = NULL;
    __osViDevMgr.dma = NULL;
    __osViDevMgr.edma = NULL;

    osCreateThread(&viThread, 0, viMgrMain, &__osViDevMgr,
                   (void *)((u8 *)viThreadStack + VIM_STACKSIZE), pri);
    __osViInit();
    osStartThread(&viThread);

    __osRestoreInt(savedMask);

    if (oldPri != -1) {
        osSetThreadPri(NULL, oldPri);
    }
}

static void viMgrMain(void *arg) {
    OSMesg msg;
    __OSViContext *vc;
    OSDevMgr *dm;
    u32 first;
    u32 saveCount;

    msg = NULL;

    vc = __osViGetCurrentContext();
    retrace = vc->retraceCount;
    if (retrace == 0) {
        retrace = 1;
    }

    first = 0;
    dm = (OSDevMgr *)arg;

    while (1) {
        osRecvMesg(dm->evtQueue, &msg, OS_MESG_BLOCK);

        switch (((OSMesgHdr *)msg)->type) {
            case OS_MESG_TYPE_VRETRACE:
                __osViSwapContext();
                retrace--;
                if (retrace == 0) {
                    vc = __osViGetCurrentContext();
                    if (vc->msgq != NULL) {
                        osSendMesg(vc->msgq, vc->msg, OS_MESG_NOBLOCK);
                    }
                    retrace = vc->retraceCount;
                }

                __osViIntrCount++;

                if (first) {
                    first = 0;
                    saveCount = osGetCount();
                    __osCurrentTime = (OSTime)saveCount;
                }

                /* One variable, and the difference assigned back into it --
                 * see note 2 in the header comment. */
                saveCount = __osBaseCounter;
                __osBaseCounter = osGetCount();
                saveCount = __osBaseCounter - saveCount;
                __osCurrentTime = __osCurrentTime + (OSTime)saveCount;
                break;

            case OS_MESG_TYPE_COUNTER:
                __osTimerInterrupt();
                break;
        }
    }
}
