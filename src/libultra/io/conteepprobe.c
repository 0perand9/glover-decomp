/* io/conteepprobe -- carved, not yet decompiled.
 *
 * osEepromProbe, 0x801CFBD0-0x801CFC44. One function, which is the whole
 * object. It brackets a single __osEepStatus (0x801CFE9C, in conteepwrite.c)
 * with __osSiGetAccess/__osSiRelAccess and returns a type code -- it makes no
 * other call and touches no data of its own, which is exactly the probe.
 *
 * Boundaries: 4-byte pad below at 0x801CFBCC, 12-byte pad above at 0x801CFC44.
 */
#include "common.h"

#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/conteepprobe/osEepromProbe.s")
