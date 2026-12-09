/* os/kdebugserver.c -- __osThreadSave, an object with no text in this ROM.
 *
 * Its whole contribution is .bss: one OSThread, 0x1B0 bytes at 0x802AD3B0,
 * closing exactly where seteventmesg.c's table begins at 0x802AD560. The
 * exception handler (os/exceptasm.s, the lui/addiu pair at 0x801C6630) is its
 * only user: the handler stores $at, the status register and $t0-$t2 into it
 * at OSThread's own offsets (0x20, 0x118, 0x58..0x68) before it has loaded
 * __osRunningThread, then copies them across. It is not exceptasm.s's own .bss --
 * that object's text precedes os/initialize.c's, and this block lies above
 * initialize.c's __osFinalrom -- and no object with text has a claim on it,
 * so it is a text-less object of its own. The file name is the references',
 * which keep __osThreadSave in kdebugserver.c even in builds where the debug
 * server's code is left out; the 0x802AD3A4..0x802AD3B0 gap below it is a
 * 0x1B0 common's 16-byte alignment (notes/SDK_DATA.md).
 */
#include "osint.h"

OSThread __osThreadSave;
