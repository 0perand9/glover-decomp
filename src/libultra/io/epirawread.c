/* io/epirawread -- carved, not yet decompiled.
 *
 * __osEPiRawReadIo, 0x801D1880-0x801D1A10. One function, which is the whole
 * object, and this is the ELEVENTH and last of the assert-named objects in the
 * ROM: it passes ("EX", "epirawread.c", ...) to the handler at 0x801CA030 and
 * its __FILE__ string is the rodata at 0x8010C714.
 *
 * The function is the INTERNAL one, not the public wrapper: 100 instructions
 * that program the four PI domain registers from an OSPiHandle before the
 * read, where the public osEPiRawReadIo is a three-line forwarder. The region
 * map's spelling without the leading underscores is corrected here. Its only
 * caller is __osDevMgrMain.
 *
 * Boundaries: 8-byte pad below at 0x801D1878. FLUSH above: __osEPiRawWriteIo starts on
 * the 16-byte boundary at 0x801D1A10 with no pad, and the two are certainly
 * different objects -- this one owns an assert pair and that one owns no
 * rodata at all.
 */
#include "common.h"

#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/epirawread/__osEPiRawReadIo.s")
