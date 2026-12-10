/* os/createmesgqueue.c -- osCreateMesgQueue, vram 0x801C6520-0x801C6544.
 * One function, which is the whole object. Nine instructions, and every one of
 * them is a store the source below accounts for:
 *
 *   lui/addiu $v0, &__osThreadTail (0x801F43F0)
 *   sw $v0, 0x00($a0)   mtqueue    = &__osThreadTail
 *   sw $v0, 0x04($a0)   fullqueue  = &__osThreadTail
 *   sw $zero, 0x08($a0) validCount = 0
 *   sw $zero, 0x0C($a0) first      = 0
 *   sw $a2, 0x10($a0)   msgCount   = the third argument
 *   sw $a1, 0x14($a0)   msg        = the second argument, in the delay slot
 *
 * The argument registers are what fix the field order: msgCount takes $a2 and
 * msg takes $a1, so the count is declared last in the parameter list but
 * stored first.
 *
 * Glover linked a non-_DEBUG build of this object: the SDK guards a
 * "msgCount <= 0" error call at the top of the function under _DEBUG, and
 * there is no trace of it here -- the function body begins with the first
 * store and never branches.
 *
 * Boundaries: 8-byte pad ending at 0x801C6520 below, 12-byte pad at 0x801C6544
 * above. Both ends pad-proved.
 */
#include "osint.h"

void osCreateMesgQueue(OSMesgQueue *mq, OSMesg *msg, s32 msgCount) {
    mq->mtqueue = (OSThread *)&__osThreadTail;
    mq->fullqueue = (OSThread *)&__osThreadTail;
    mq->validCount = 0;
    mq->first = 0;
    mq->msgCount = msgCount;
    mq->msg = msg;
}
