/* os/seteventmesg.c -- osSetEventMesg, vram 0x801C7690-0x801C76EC. One
 * function, which is the whole object.
 *
 * It registers the queue and message the exception handler should post when a
 * given event fires. The table it writes is __osEventStateTab at 0x802AD560,
 * which is the same table exceptasm.s's send_mesg reads -- that shared address
 * is what ties this object to the handler.
 *
 *   sll   $s0, $s0, 3            event * 8
 *   addiu $v1, &__osEventStateTab (0x802AD560)
 *   addu  $s0, $s0, $v1          &__osEventStateTab[event]
 *   sw    $s1, 0x0($s0)          es->messageQueue = mq
 *   sw    $s2, 0x4($s0)          es->message = msg
 *
 * The shift by three is what fixes the entry at eight bytes, and the two
 * stores fix the field order within it.
 *
 * All three arguments are moved into saved registers before the
 * __osDisableInt call and read back after it, which is why the function needs
 * a frame at all: the write of the two words has to happen with interrupts
 * off, so the arguments must survive the call.
 *
 * Two SDK variants are absent from this build. There is no _DEBUG range check
 * on the event number -- the body has no branch at all -- and there is no
 * pre-NMI special case, which in later SDKs adds a compare of the event
 * against OS_EVENT_PRENMI and a conditional osSendMesg between the two stores
 * and the restore. Recorded as an observation about this object only.
 *
 * Boundaries: 12-byte pad ending at 0x801C7690 below (osSendMesg is under it),
 * 4-byte pad at 0x801C76EC above. Both ends pad-proved.
 *
 * .bss: the table itself, 0x802AD560, the object's one common. Its length is
 * the references' OS_NUM_EVENTS, fifteen entries: the ROM bounds it at
 * sixteen (timerintr.c's block starts at 0x802AD5E0) and cannot tell fifteen
 * plus the original linker's eight bytes of alignment from sixteen, since
 * .bss has no bytes in the image. The highest index the ROM itself uses is 8
 * (leointerrupt.c's PI slot at 0x802AD5A0).
 */
#include "osint.h"

#define OS_NUM_EVENTS 15

__OSEventState __osEventStateTab[OS_NUM_EVENTS];

void osSetEventMesg(OSEvent event, OSMesgQueue *mq, OSMesg msg) {
    register u32 saveMask;
    __OSEventState *es;

    saveMask = __osDisableInt();

    es = &__osEventStateTab[event];
    es->messageQueue = mq;
    es->message = msg;

    __osRestoreInt(saveMask);
}
