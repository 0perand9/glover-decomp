/* io/cartrominit -- carved, not yet decompiled.
 *
 * osCartRomInit, 0x801D0AB0-0x801D0B84. One function. It bzeroes an OSPiHandle
 * (0x802AFB60), reads the cartridge header through __osPiRawReadIo
 * (0x801D03E0) at 0xB0000000, unpacks the four domain timing fields into
 * +0x05..+0x09 of the handle, and links it onto the handle list at
 * 0x801F55DC. The 0xB0000000 address is what names it: osLeoDiskInit and
 * osDriveRomInit are the same function over 0xA5000000 and 0xA6000000.
 *
 * Boundaries: FLUSH below at 0x801D0AB0 (see pigetcmdq.c), 12-byte pad above at
 * 0x801D0B84.
 */
#include "common.h"

#pragma GLOBAL_ASM("asm/nonmatchings/libultra/io/cartrominit/osCartRomInit.s")
