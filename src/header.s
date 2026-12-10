/*
 * The cartridge header, ROM 0x0-0x40.
 *
 * The first 64 bytes of the ROM. The PIF reads the first word to configure
 * the cartridge bus before anything runs, the IPL3 behind this header (ROM
 * 0x40-0x1000, linker_scripts/rom.ld) reads the entry point, and the two CRC
 * words are what IPL3 checks the first megabyte of code against.
 *
 * The CRC words are zero here and computed after the link, over what was
 * actually linked: `gloverassets checksum` (Makefile, the $(TARGET) rule).
 * For an unedited build they come out as the original's, 0x8E6E01FF and
 * 0xCCB4F948.
 */

.section .data

    /* PI BSD domain 1 configuration, the cartridge bus timing used for the
     * boot (latency 0x40, pulse width 0x12, page size 7, release 3; the top
     * byte 0x80 marks the byte order). The standard value. */
    .word   0x80371240

    /* Clock rate: 0xF, the standard value. */
    .word   0x0000000F

    /* Entry point: where IPL3 copies the first megabyte after the boot code
     * (ROM 0x1000 up) and jumps. That is the entry segment, crt0. */
    .word   entry_VRAM

    /* Release field. 0x1444 is commonly read as libultra 2.0D ("20" and
     * 'D'); it comes from the header the SDK's ROM tool writes, not from the
     * linked libraries (notes/SDK_REFERENCES.md: a signal, not proof). */
    .word   0x00001444

    /* CRC1, CRC2 over ROM 0x1000-0x101000: filled in after the link. */
    .word   0
    .word   0

    /* Reserved. */
    .word   0
    .word   0

    /* Internal name: 20 bytes, space padded. */
    .ascii  "Glover              "

    /* Reserved. */
    .space  7

    /* Media format: 'N', a cartridge. */
    .byte   'N'

    /* Game code: "GV" + region 'E' (North America) = NGVE. */
    .ascii  "GV"
    .ascii  "E"

    /* ROM version: 0 (the first release). */
    .byte   0
