/* io/cartrominit.c -- osCartRomInit, vram 0x801D0AB0-0x801D0B84. One
 * function, 53 instructions, which is the whole object.
 *
 * It fills in the OSPiHandle for the cartridge (CartRomHandle, 0x802AFB60),
 * reads the ROM header's timing word through osPiRawReadIo, unpacks it into
 * the handle's four domain-timing bytes, and links the handle onto the head of
 * __osPiTable (0x801F55DC). osLeoDiskInit and osDriveRomInit are the same
 * function over the 0xA5000000 and 0xA6000000 blocks; the 0xB0000000 base is
 * what names this one.
 *
 * Two things the ROM decides here:
 *
 *  * The "already initialised" guard is an EARLY RETURN, not an if-wrapped
 *    body. Nine spellings of the if-wrapped form were measured on the
 *    identically shaped osDriveRomInit and every one came out two words short
 *    with the same instruction content. With the body inside an `if`, the
 *    merge block keeps the struct's base register (&handle + 0xC, which cc1
 *    builds for the word accesses) live to the return, so &handle is derived
 *    from it as a single "addu $v0, $s0, -0xC" and one callee-saved register
 *    suffices; with an early return the base dies inside the body and the tail
 *    re-materialises the address as a fresh lui/addiu pair, which is the ROM's
 *    $s0/$s1 pair and its extra sw/lw.
 *  * The unpacking is four separate shift-and-mask expressions off one local
 *    holding the header word, and latency is the untruncated low byte -- the
 *    ROM stores $v1 itself with "sb", so no "andi $v1, 0xFF" appears.
 *
 * CartRomHandle is a global tentative definition, so cc1 emits it as `.comm`
 * and the linker places it. That is why the .main_bss input statements name
 * COMMON (glover.yaml's `bss_contains_common`); the address is not a free
 * choice, it is baked into this function's own lui/addiu pair. It cannot be
 * `static`: 0x801F55E0 in another object is initialised to
 * {&CartRomHandle, &LeoDiskHandle}, so both are external.
 *
 * Boundaries: FLUSH below at 0x801D0AB0 (see pigetcmdq.c), 12-byte pad above
 * at 0x801D0B84.
 */
#include <PR/os_internal.h>
#include "piint.h"

extern void bzero(void *, s32);
extern s32 osPiRawReadIo(u32 devAddr, u32 *data);

OSPiHandle CartRomHandle;

OSPiHandle *osCartRomInit(void) {
    u32 saveMask;
    u32 status = 0;

    if (CartRomHandle.baseAddress == 0xB0000000) {
        return &CartRomHandle;
    }

    CartRomHandle.type = DEVICE_TYPE_CART;
    CartRomHandle.baseAddress = 0xB0000000;

    osPiRawReadIo(0x0, &status);

    CartRomHandle.latency = status & 0xFF;
    CartRomHandle.pulse = (status >> 8) & 0xFF;
    CartRomHandle.pageSize = (status >> 16) & 0x0F;
    CartRomHandle.relDuration = (status >> 20) & 0x0F;
    CartRomHandle.domain = PI_DOMAIN1;
    CartRomHandle.speed = 0;

    bzero(&CartRomHandle.transferInfo, 0x60);

    saveMask = __osDisableInt();
    CartRomHandle.next = __osPiTable;
    __osPiTable = &CartRomHandle;
    __osRestoreInt(saveMask);

    return &CartRomHandle;
}
