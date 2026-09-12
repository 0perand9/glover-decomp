/* io/pidma -- carved, not yet decompiled.
 *
 * osPiStartDma, 0x801D08B0-0x801D0944. One function. It reads the command
 * queue through osPiGetCmdQueue (0x801D0A90) and posts the request with
 * osJamMesg (0x801D0950) or osSendMesg depending on the priority argument,
 * which is the whole of the public DMA entry point.
 *
 * Boundaries: 4-byte pad below at 0x801D08AC, 12-byte pad above at 0x801D0944.
 */
#include "common.h"

#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/pidma/osPiStartDma.s")
