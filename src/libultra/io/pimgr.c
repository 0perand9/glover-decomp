/* io/pimgr -- osCreatePiManager, vram 0x801D0480-0x801D0610. One function,
 * which is the whole object, and the ROM settles both halves of its identity:
 *
 *  * it is osCreateViManager's twin -- osGetThreadPri, osSetThreadPri,
 *    osCreateMesgQueue, osSetEventMesg, osCreateThread, osStartThread, all
 *    under __osDisableInt -- and it is the only caller of
 *    __osPiCreateAccessQueue (0x801D1B60);
 *  * it fills the device-manager record at 0x801F55C0 with 0x801D0610
 *    (__osPiRawStartDma), 0x801D06E0 (__osEPiRawStartDma) and 0x801D13E0 as
 *    its dma, edma and thread entries.
 *
 * That third address is worth recording as a ROM fact: the thread entry this
 * object installs lives in ANOTHER object (devmgr.c, 0x801D13E0), where the
 * reference decompilation keeps a static ramromMain inside pimgr.c itself.
 * The ROM's pimgr.c has exactly one function. Observation, not a version
 * claim.
 *
 * Boundaries: 12-byte pad below at 0x801D0474. FLUSH above: __osPiRawStartDma
 * starts on the 16-byte boundary at 0x801D0610 with no pad. The bet is safe in
 * the sense that matters -- this object takes that address, so the two are
 * certainly different objects unless the SDK took the address of a static in
 * the same file, which it does not do anywhere else here.
 *
 * ---------------------------------------------------------------------------
 * THE STATE THIS OBJECT OWNS, established the same way io/vimgr.c documents
 * its own.
 *
 * .data, 0x801F55C0-0x801F55E8: __osPiDevMgr, the seven-word OSDevMgr record
 * (the shape piint.h fixes from pigetcmdq's two reads), then __osPiTable and
 * __osCurrentHandle -- see the note at the definitions. __osPiDevMgr is .data
 * and not .bss for the documented reason: it is explicitly zero-initialised.
 *
 * .bss, 0x802AE990-0x802AFB5C, four statics, contiguous and in declaration
 * order, each address read off an instruction:
 *
 *   0x802AE990  piThread       0x1B0, the OSThread osCreateThread is handed;
 *                              its lui/addiu pair is at 0x801D0544
 *   0x802AEB40  piThreadStack  0x1000; piThread + 0x1B0 lands exactly here
 *   0x802AFB40  piEventQueue   0x18, and piThreadStack + 0x1000 lands exactly
 *                              there: the same double role vimgr documents for
 *                              viEventQueue -- it is BOTH the stack top passed
 *                              to osCreateThread (the value stored at +0x10 of
 *                              the stack argument pair) and the queue the
 *                              second osCreateMesgQueue creates. This
 *                              thread/stack pair is what pins OSThread at 0x1B0
 *   0x802AFB58  piEventBuf     4, the single slot the literal 1 count names
 *
 * Four unreferenced bytes remain at 0x802AFB5C before cartrominit's handle at
 * 0x802AFB60, exactly the shape of the eight vimgr declares; one u32 closes
 * the block onto the 16-byte boundary the next object needs.
 *
 * The store order below is the ROM's: active, acsQueue, dma, edma, thread,
 * cmdQueue, evtQueue -- the three values already sitting in callee-saved
 * registers are stored LAST, after three lui/addiu/store triples (0x801D0560
 * through 0x801D05C0), which is not what an offset-ordered source listing
 * with gcc's emission order would produce.
 */
#include "common.h"
#include "piint.h"

extern void osCreateMesgQueue(OSMesgQueue *, OSMesg *, s32);
extern void osSetEventMesg(OSEvent, OSMesgQueue *, OSMesg);
extern OSPri osGetThreadPri(OSThread *);
extern void osSetThreadPri(OSThread *, OSPri);
extern void osCreateThread(OSThread *, OSId, void (*)(void *), void *, void *, OSPri);

extern u32 __osPiAccessQueueCreated;
extern OSMesgQueue __osPiAccessQueue;
extern void __osPiCreateAccessQueue(void);
extern void __osDevMgrMain(void *);
extern s32 __osPiRawStartDma(s32, u32, void *, u32);
extern s32 __osEPiRawStartDma(OSPiHandle *, s32, u32, void *, u32);

/* The event number osSetEventMesg is called with -- the addiu at 0x801D04F0,
 * in osCreatePiManager's own delay slot, which doubles as the argument the
 * guarded __osPiCreateAccessQueue call receives. */
#define OS_EVENT_PI 8

/* The stack is 0x1000 because piThread + 0x1B0 + 0x1000 is exactly where
 * piEventQueue sits, and the queue is 0x18 because piEventBuf follows it. */
#define PI_STACKSIZE  0x1000
#define PI_NUM_EVENTS 1

extern OSPiHandle CartRomHandle;
extern OSPiHandle LeoDiskHandle;

/* .data, vram 0x801F55C0-0x801F55E8, then eight zero bytes up to piacs.c's
 * flag on the 16-byte line (--pad-data16). __osPiTable is flush behind the
 * manager record and __osCurrentHandle flush behind it, holding the two
 * handles' addresses (0x802AFB60, 0x802AFBE0) as initialised words; the three
 * rom-init accessors push onto the first and the epiraw* objects index the
 * second by domain (notes/SDK_DATA.md). */
OSDevMgr __osPiDevMgr = { 0 };
OSPiHandle *__osPiTable = NULL;
OSPiHandle *__osCurrentHandle[2] = { &CartRomHandle, &LeoDiskHandle };

static OSThread piThread;
static u64 piThreadStack[PI_STACKSIZE / sizeof(u64)];
static OSMesgQueue piEventQueue;
static OSMesg piEventBuf[PI_NUM_EVENTS];
/* The four bytes at 0x802AFB5C -- see the header note. Unreferenced by
 * anything in the image; declared so the block closes at 0x802AFB60. */
static u32 unused_802AFB5C;

void osCreatePiManager(OSPri pri, OSMesgQueue *cmdQ, OSMesg *cmdBuf,
                       s32 numMsgs) {
    OSPri oldPri;
    OSPri entryPri;
    u32 savedMask;

    if (__osPiDevMgr.active != 0) {
        return;
    }

    osCreateMesgQueue(cmdQ, cmdBuf, numMsgs);
    osCreateMesgQueue(&piEventQueue, piEventBuf, PI_NUM_EVENTS);

    if (__osPiAccessQueueCreated == 0) {
        __osPiCreateAccessQueue();
    }

    /* 0x22222222 is the message content installed for the event -- the
     * lui/ori pair at 0x801D0504-0x801D0508 is the only evidence. */
    osSetEventMesg(OS_EVENT_PI, &piEventQueue, (OSMesg)0x22222222);

    /* Not at the top of the function -- same lesson vimgr's note 1 records. */
    oldPri = -1;

    entryPri = osGetThreadPri(NULL);
    if (entryPri < pri) {
        oldPri = entryPri;
        osSetThreadPri(NULL, pri);
    }

    savedMask = __osDisableInt();

    __osPiDevMgr.active = 1;
    __osPiDevMgr.acsQueue = &__osPiAccessQueue;
    __osPiDevMgr.dma = __osPiRawStartDma;
    __osPiDevMgr.edma = __osEPiRawStartDma;
    __osPiDevMgr.thread = &piThread;
    __osPiDevMgr.cmdQueue = cmdQ;
    __osPiDevMgr.evtQueue = &piEventQueue;

    osCreateThread(&piThread, 0, __osDevMgrMain, &__osPiDevMgr,
                   (void *)((u8 *)piThreadStack + PI_STACKSIZE), pri);
    osStartThread(&piThread);

    __osRestoreInt(savedMask);

    if (oldPri != -1) {
        osSetThreadPri(NULL, oldPri);
    }
}
