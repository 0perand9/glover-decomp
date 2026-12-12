/* io/pigetcmdq.c -- osPiGetCmdQueue, vram 0x801D0A90-0x801D0AB0. Eight
 * instructions, which is the whole object.
 *
 * It reads the PI device manager's active flag at 0x801F55C0 and, if the
 * manager is running, returns the WORD at 0x801F55C8. That the second access
 * is an "lw" and not an "addiu" is the whole content of the function: the
 * cmdQueue member is a POINTER, so this returns the queue the PI manager was
 * given rather than the address of a queue embedded in the record. The
 * earlier note in notes/history/IO_REST_NOTES.md that it "returns &__osPiDevMgr.cmdQueue"
 * is corrected by the opcode.
 *
 * The NULL result sits in the "addu $v0, $zero, $zero" filling the branch's
 * delay slot, which is why the function is eight instructions and not nine.
 *
 * Boundaries: 12-byte pad ending at 0x801D0A90 below. Above, the seam at
 * 0x801D0AB0 is FLUSH and NOT the PAD that a lone zero word suggests -- that
 * word is this function's own "jr $ra" delay slot, since the jr is at
 * 0x801D0AA8. See the one-word-pad warning in notes/history/IO_REST_NOTES.md.
 */
#include "common.h"
#include "piint.h"

OSMesgQueue *osPiGetCmdQueue(void) {
    if (!__osPiDevMgr.active) {
        return NULL;
    }
    return __osPiDevMgr.cmdQueue;
}
