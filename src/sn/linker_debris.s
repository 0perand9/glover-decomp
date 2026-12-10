/*
 * What the original linker left between objects, where it is not zeros.
 *
 * SN's linker started every object's .text, .rodata and .data on a 16-byte
 * boundary. The bytes in each gap were whatever its own output buffer held
 * there: usually zeros, otherwise fragments of the linker's memory -- MSVC
 * C++ names from its runtime ("?uflow@?$basic_streambuf", "V?$allocator"),
 * PE import-table pieces ("__imp_", ".idata$4", "D.dll/"), its version
 * banner ("INK 4.20"), and record-like binary words. No input object
 * contains them and no compiler or assembler option produces them, so the
 * only way to reproduce them is to copy them, which is what this file is.
 * They are not decompilation work: notes/LINKER_FILL.md has the rule and the
 * measurements, and tools/progress.py counts them as "linker output".
 *
 * How it is built. tools/link_fill.py rewrites splat's linker script into
 * build/glover.ld: ". = ALIGN(16);" in front of every input statement of the
 * main segment's .rodata/.text/.data (that is the zeros), and each section of
 * this file placed directly behind the object it follows (that is the rest).
 * A piece runs from the end of that object to the last non-zero byte of the
 * gap; the ALIGN supplies any zeros after it. The object a piece follows is
 * the glover.yaml subsegment it lies in; gaps have no subsegments.
 * `link_fill.py --check` (run after every link) fails the build if a piece
 * does not land at the address in its name.
 *
 * Sections are named .<kind>.<vram>:
 *   .debris.*   the linker's buffer contents described above. 114 pieces.
 *   .objdata.*  NOT debris: a variable of the object in front, which its .c
 *               still declares extern (the piece defines the symbol). These were stranded in the old word-
 *               aligned fillers; a piece may start on any byte, so each can
 *               now be defined in its .c (and its piece deleted). Counted as
 *               remaining work, not as linker output.
 *   .unowned.*  NOT shown to be debris, and not shown to be anyone's: the
 *               documented unowned items (owner rulings of 2026-12-09).
 *
 * No .debris or .unowned piece defines a symbol, and the link succeeds
 * without one, so no code or data refers to those bytes by name. Each
 * .objdata piece defines the name its object's .c uses for the variable.
 */

/* 0x801003FC, 3 bytes, behind code_80110520 .rodata, before code_80112830
 * .rodata. Binary: 0C 04 01 ("..."). */
.section .debris.801003FC, "a"
    .byte 0x0C, 0x04, 0x01

/* 0x801005F8, 8 bytes, behind code_80112830 .rodata, before code_80114740
 * .rodata. Text "9..get_d". */
.section .debris.801005F8, "a"
    .byte 0x39, 0x19, 0x08, 0x67, 0x65, 0x74, 0x5F, 0x64

/* 0x80100838, 8 bytes, behind code_80114740 .rodata, before code_80117020
 * .rodata. Text "char_tra": std::char_traits. */
.section .debris.80100838, "a"
    .byte 0x63, 0x68, 0x61, 0x72, 0x5F, 0x74, 0x72, 0x61

/* 0x80100A6C, 3 bytes, behind code_80117020 .rodata, before code_80118B70
 * .rodata. Binary: 07 17 0C ("..."). */
.section .debris.80100A6C, "a"
    .byte 0x07, 0x17, 0x0C

/* 0x80100C24, 9 bytes, behind code_80118B70 .rodata, before code_8011AB30
 * .rodata. Binary: 96 00 04 02 06 04 74 00 03 (".\0....t\0."). */
.section .debris.80100C24, "a"
    .byte 0x96, 0x00, 0x04, 0x02, 0x06, 0x04, 0x74, 0x00
    .byte 0x03

/* 0x80101998, 8 bytes, behind code_8012ACC0 .rodata, before code_8012C2B0
 * .rodata. Binary: 00 00 00 00 0A 00 01 02 ("\0\0\0\0.\0.."). */
.section .debris.80101998, "a"
    .byte 0x00, 0x00, 0x00, 0x00, 0x0A, 0x00, 0x01, 0x02

/* 0x801019C4, 12 bytes, behind code_8012C2B0 .rodata, before code_8012C5E0
 * .rodata. Binary: 75 00 F2 F1 12 00 09 00 61 10 53 10 ("u\0...\0.\0a.S."). */
.section .debris.801019C4, "a"
    .byte 0x75, 0x00, 0xF2, 0xF1, 0x12, 0x00, 0x09, 0x00
    .byte 0x61, 0x10, 0x53, 0x10

/* 0x80101F63, 9 bytes, behind code_8012C5E0 .rodata, before code_801326F0
 * .rodata. Binary: 10 60 10 0B 00 00 00 0E 10 (".`..\0\0\0.."). */
.section .debris.80101F63, "a"
    .byte 0x10, 0x60, 0x10, 0x0B, 0x00, 0x00, 0x00, 0x0E
    .byte 0x10

/* 0x80101F94, 12 bytes, behind code_801326F0 .rodata, before code_80132940
 * .rodata. Text "ic_string<ch": std::basic_string. */
.section .debris.80101F94, "a"
    .byte 0x69, 0x63, 0x5F, 0x73, 0x74, 0x72, 0x69, 0x6E
    .byte 0x67, 0x3C, 0x63, 0x68

/* 0x80101FC9, 7 bytes, behind code_80132940 .rodata, before code_801EAB30
 * .rodata. Text "unnamed". */
.section .debris.80101FC9, "a"
    .byte 0x75, 0x6E, 0x6E, 0x61, 0x6D, 0x65, 0x64

/* 0x80105902, 13 bytes, behind code_801EAB30 .rodata, before code_80133900
 * .rodata. Binary: 71 10 03 00 73 10 03 00 75 10 12 00 09
 * ("q..\0s..\0u..\0."). */
.section .debris.80105902, "a"
    .byte 0x71, 0x10, 0x03, 0x00, 0x73, 0x10, 0x03, 0x00
    .byte 0x75, 0x10, 0x12, 0x00, 0x09

/* 0x80105938, 8 bytes, behind code_80133900 .rodata, before code_80133E60
 * .rodata. Binary: 00 00 00 00 06 00 01 02 ("\0\0\0\0.\0.."). */
.section .debris.80105938, "a"
    .byte 0x00, 0x00, 0x00, 0x00, 0x06, 0x00, 0x01, 0x02

/* 0x80105B9C, 4 bytes, behind code_80133E60 .rodata, before code_80139D70
 * .rodata. Binary: 04 00 70 04 (".\0p."). */
.section .debris.80105B9C, "a"
    .byte 0x04, 0x00, 0x70, 0x04

/* 0x80105D54, 12 bytes, behind code_80139D70 .rodata, before code_8013FBC0
 * .rodata. Binary: 00 00 00 00 12 00 09 00 66 10 53 10
 * ("\0\0\0\0.\0.\0f.S."). Twelve bytes in front of the next object's
 * 16-aligned "$Revision:" pair, once read as that object's build stamp. The
 * twelve bytes in front of a pair differ at every seam (zeros, import-table
 * text, runs of numbers) and nothing references them, so they are read as
 * the gap's content: an object cannot start 4 mod 16. */
.section .debris.80105D54, "a"
    .byte 0x00, 0x00, 0x00, 0x00, 0x12, 0x00, 0x09, 0x00
    .byte 0x66, 0x10, 0x53, 0x10

/* 0x80105F44, 12 bytes, behind code_8013FBC0 .rodata, before code_801425D0
 * .rodata. Binary: 03 00 CB 10 03 00 CC 10 03 00 CD 10 (".\0...\0...\0..").
 * Twelve bytes in front of the next object's 16-aligned "$Revision:" pair,
 * once read as that object's build stamp. The twelve bytes in front of a
 * pair differ at every seam (zeros, import-table text, runs of numbers) and
 * nothing references them, so they are read as the gap's content: an object
 * cannot start 4 mod 16. */
.section .debris.80105F44, "a"
    .byte 0x03, 0x00, 0xCB, 0x10, 0x03, 0x00, 0xCC, 0x10
    .byte 0x03, 0x00, 0xCD, 0x10

/* 0x801060E4, 12 bytes, behind code_801425D0 .rodata, before code_80145680
 * .rodata. Binary: 56 04 A0 01 6F 0D D8 0F A0 0F B1 0E ("V...o.......").
 * Twelve bytes in front of the next object's 16-aligned "$Revision:" pair,
 * once read as that object's build stamp. The twelve bytes in front of a
 * pair differ at every seam (zeros, import-table text, runs of numbers) and
 * nothing references them, so they are read as the gap's content: an object
 * cannot start 4 mod 16. */
.section .debris.801060E4, "a"
    .byte 0x56, 0x04, 0xA0, 0x01, 0x6F, 0x0D, 0xD8, 0x0F
    .byte 0xA0, 0x0F, 0xB1, 0x0E

/* 0x80106151, 15 bytes, behind code_80145680 .rodata, before code_80147000
 * .rodata. Binary: 0A 43 07 E7 0A 51 0B B6 0B 74 05 08 0D 03 09
 * (".C...Q...t....."). */
.section .debris.80106151, "a"
    .byte 0x0A, 0x43, 0x07, 0xE7, 0x0A, 0x51, 0x0B, 0xB6
    .byte 0x0B, 0x74, 0x05, 0x08, 0x0D, 0x03, 0x09

/* 0x80106434, 12 bytes, behind code_80147000 .rodata, before code_8014A5C0
 * .rodata. Binary: CC 06 63 0D D8 05 B8 09 93 0F 76 05 ("..c.......v."). */
.section .debris.80106434, "a"
    .byte 0xCC, 0x06, 0x63, 0x0D, 0xD8, 0x05, 0xB8, 0x09
    .byte 0x93, 0x0F, 0x76, 0x05

/* 0x801065F4, 11 bytes, behind code_8014A5C0 .rodata, before code_8014F400
 * .rodata. Binary: 06 00 02 00 0A 04 4F 10 06 00 02 (".\0.\0..O..\0.").
 * Twelve bytes in front of the next object's 16-aligned "$Revision:" pair,
 * once read as that object's build stamp. The twelve bytes in front of a
 * pair differ at every seam (zeros, import-table text, runs of numbers) and
 * nothing references them, so they are read as the gap's content: an object
 * cannot start 4 mod 16. */
.section .debris.801065F4, "a"
    .byte 0x06, 0x00, 0x02, 0x00, 0x0A, 0x04, 0x4F, 0x10
    .byte 0x06, 0x00, 0x02

/* 0x80106E9B, 1 byte, behind code_80150110 .rodata, before code_80155B90
 * .rodata. Binary: 10 ("."). */
.section .debris.80106E9B, "a"
    .byte 0x10

/* 0x801071B4, 12 bytes, behind code_80155B90 .rodata, before code_8015C350
 * .rodata. Binary: 0C 04 03 00 1A 10 17 6F 70 65 72 61 ("...\0...opera"). */
.section .debris.801071B4, "a"
    .byte 0x0C, 0x04, 0x03, 0x00, 0x1A, 0x10, 0x17, 0x6F
    .byte 0x70, 0x65, 0x72, 0x61

/* 0x80107498, 8 bytes, behind code_8015C350 .rodata, before code_80162BE0
 * .rodata. Binary: 74 6F 72 2B 3D F3 F2 F1 ("tor+=..."). */
.section .debris.80107498, "a"
    .byte 0x74, 0x6F, 0x72, 0x2B, 0x3D, 0xF3, 0xF2, 0xF1

/* 0x8010770C, 3 bytes, behind code_80162BE0 .rodata, before code_80165340
 * .rodata. Binary: 01 00 74 (".\0t"). */
.section .debris.8010770C, "a"
    .byte 0x01, 0x00, 0x74

/* 0x8010A47C, 4 bytes, behind code_80191120 .rodata, before code_80197360
 * .rodata. Binary: 00 07 84 04 ("\0..."). */
.section .debris.8010A47C, "a"
    .byte 0x00, 0x07, 0x84, 0x04

/* 0x8010A82C, 4 bytes, behind code_80197360 .rodata, before code_8019A990
 * .rodata. Binary: 00 08 3C 44 ("\0.<D"). */
.section .debris.8010A82C, "a"
    .byte 0x00, 0x08, 0x3C, 0x44

/* 0x8010B0DC, 4 bytes, behind code_8019A990 .rodata, before code_801A6820
 * .rodata. Binary: 00 02 17 8A ("\0..."). */
.section .debris.8010B0DC, "a"
    .byte 0x00, 0x02, 0x17, 0x8A

/* 0x8010B1F4, 12 bytes, behind code_801A6820 .rodata, before code_801A8E30
 * .rodata. Binary: 00 01 40 3A 00 01 3D 22 00 01 3A 10 ("\0.@:\0.="\0.:."). */
.section .debris.8010B1F4, "a"
    .byte 0x00, 0x01, 0x40, 0x3A, 0x00, 0x01, 0x3D, 0x22
    .byte 0x00, 0x01, 0x3A, 0x10

/* 0x8010B568, 8 bytes, behind code_801A8E30 .rodata, before code_801AE510
 * .rodata. Binary: 00 0A 92 B6 00 0A 8F B0 ("\0...\0..."). */
.section .debris.8010B568, "a"
    .byte 0x00, 0x0A, 0x92, 0xB6, 0x00, 0x0A, 0x8F, 0xB0

/* 0x8010BAB4, 12 bytes, behind code_801AE510 .rodata, before code_801B4010
 * .rodata. Text "??0__non_rtt": MSVC C++ name mangling. */
.section .debris.8010BAB4, "a"
    .byte 0x3F, 0x3F, 0x30, 0x5F, 0x5F, 0x6E, 0x6F, 0x6E
    .byte 0x5F, 0x72, 0x74, 0x74

/* 0x8010BCBC, 4 bytes, behind code_801B4010 .rodata, before code_801B6370
 * .rodata. Text "Z\0??": MSVC C++ name mangling. */
.section .debris.8010BCBC, "a"
    .byte 0x5A, 0x00, 0x3F, 0x3F

/* 0x8010BDA8, 8 bytes, behind code_801B6370 .rodata, before code_801B7B40
 * .rodata. Text "PAXI@Z\0?": MSVC C++ name mangling. */
.section .debris.8010BDA8, "a"
    .byte 0x50, 0x41, 0x58, 0x49, 0x40, 0x5A, 0x00, 0x3F

/* 0x8010C064, 11 bytes, behind code_801BB710 .rodata, before
 * libgcc/udivmoddi4 .rodata. Text "XXZP6AXXZ@Z": MSVC C++ name mangling. */
.section .debris.8010C064, "a"
    .byte 0x58, 0x58, 0x5A, 0x50, 0x36, 0x41, 0x58, 0x58
    .byte 0x5A, 0x40, 0x5A

/* 0x8010C61B, 5 bytes, behind libaudio/save .rodata, before
 * libaudio/synthesizer .rodata. Text "\0lein". */
.section .debris.8010C61B, "a"
    .byte 0x00, 0x6C, 0x65, 0x69, 0x6E

/* 0x8010C6C1, 15 bytes, behind libultra/io/sirawwrite .rodata, before
 * libultra/io/sirawdma .rodata. Text "\0\0\0_p__winminor": "__p__winminor",
 * a C runtime import. */
.section .debris.8010C6C1, "a"
    .byte 0x00, 0x00, 0x00, 0x5F, 0x70, 0x5F, 0x5F, 0x77
    .byte 0x69, 0x6E, 0x6D, 0x69, 0x6E, 0x6F, 0x72

/* 0x8010C721, 15 bytes, behind libultra/io/epirawread .rodata, before
 * libultra/libc/xprintf .rodata. Text "\0\0\0therr\0___thr". */
.section .debris.8010C721, "a"
    .byte 0x00, 0x00, 0x00, 0x74, 0x68, 0x65, 0x72, 0x72
    .byte 0x00, 0x5F, 0x5F, 0x5F, 0x74, 0x68, 0x72

/* 0x8010C8A8, 8 bytes, behind libultra/libc/xprintf .rodata, before
 * libultra/libc/xldtob .rodata. Text "\0__alloc": an allocator name. */
.section .debris.8010C8A8, "a"
    .byte 0x00, 0x5F, 0x5F, 0x61, 0x6C, 0x6C, 0x6F, 0x63

/* 0x80110518, 8 bytes, behind code_8010E0D0 .text, before code_80110520
 * .text. Text "len\0__im": "__imp_", the prefix of a PE import-thunk symbol. */
.section .debris.80110518, "a"
    .byte 0x6C, 0x65, 0x6E, 0x00, 0x5F, 0x5F, 0x69, 0x6D

/* 0x8011282C, 4 bytes, behind code_80110520 .text, before code_80112830
 * .text. Binary: 0A 00 CC A8 (".\0.."). The word decodes as `j 0x800332A0`,
 * outside the ROM's address space, so it is not code; run 3's last reference
 * (0x80112724) and run 4's first (0x80112868) bracket it. */
.section .debris.8011282C, "a"
    .byte 0x0A, 0x00, 0xCC, 0xA8

/* 0x80114738, 8 bytes, behind code_80112830 .text, before code_80114740
 * .text. Text "ength\0__": wcslen/_tcslen. */
.section .debris.80114738, "a"
    .byte 0x65, 0x6E, 0x67, 0x74, 0x68, 0x00, 0x5F, 0x5F

/* 0x80117018, 8 bytes, behind code_80114740 .text, before code_80117020
 * .text. Text "cspbrk\0_": _tcspbrk. */
.section .debris.80117018, "a"
    .byte 0x63, 0x73, 0x70, 0x62, 0x72, 0x6B, 0x00, 0x5F

/* 0x80118B68, 8 bytes, behind code_80117020 .text, before code_80118B70
 * .text. Text "tcstok\0_": _tcstok. */
.section .debris.80118B68, "a"
    .byte 0x74, 0x63, 0x73, 0x74, 0x6F, 0x6B, 0x00, 0x5F

/* 0x8011AB24, 12 bytes, behind code_80118B70 .text, before code_8011AB30
 * .text. Binary: 24 35 00 00 00 00 04 00 00 00 03 01
 * ("$5\0\0\0\0.\0\0\0.."). Read as the tail of ".idata$5", a PE/COFF import-
 * table section name, and two record words. */
.section .debris.8011AB24, "a"
    .byte 0x24, 0x35, 0x00, 0x00, 0x00, 0x00, 0x04, 0x00
    .byte 0x00, 0x00, 0x03, 0x01

/* 0x8012ACB8, 8 bytes, behind code_8011C7F0 .text, before code_8012ACC0
 * .text. Text "INK 4.20": the tail of "LINK 4.20", the version banner of
 * Microsoft's linker. Read as the tail of "LINK 4.20". */
.section .debris.8012ACB8, "a"
    .byte 0x49, 0x4E, 0x4B, 0x20, 0x34, 0x2E, 0x32, 0x30

/* 0x8012C2A8, 8 bytes, behind code_8012ACC0 .text, before code_8012C2B0
 * .text. Binary: 01 00 00 00 03 00 2E 74 (".\0\0\0.\0.t"). */
.section .debris.8012C2A8, "a"
    .byte 0x01, 0x00, 0x00, 0x00, 0x03, 0x00, 0x2E, 0x74

/* 0x8012C5D8, 8 bytes, behind code_8012C2B0 .text, before code_8012C5E0
 * .text. Binary: 00 00 00 00 00 00 01 77 ("\0\0\0\0\0\0.w"). */
.section .debris.8012C5D8, "a"
    .byte 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x01, 0x77

/* 0x801326E4, 11 bytes, behind code_8012C5E0 .text, before code_801326F0
 * .text. Binary: 00 00 00 00 00 00 00 00 00 00 06 ("\0\0\0\0\0\0\0\0\0\0."). */
.section .debris.801326E4, "a"
    .byte 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
    .byte 0x00, 0x00, 0x06

/* 0x80132934, 11 bytes, behind code_801326F0 .text, before code_80132940
 * .text. Binary: 04 00 05 77 48 05 00 00 00 00 13 (".\0.wH.\0\0\0\0.").
 * Record-like words, like the seam records at 0x801425C8 and 0x80155B84. */
.section .debris.80132934, "a"
    .byte 0x04, 0x00, 0x05, 0x77, 0x48, 0x05, 0x00, 0x00
    .byte 0x00, 0x00, 0x13

/* 0x801338F8, 8 bytes, behind code_80132940 .text, before code_80133900
 * .text. Text "D.dll.  ": a DLL file name. */
.section .debris.801338F8, "a"
    .byte 0x44, 0x2E, 0x64, 0x6C, 0x6C, 0x2F, 0x20, 0x20

/* 0x80139C34, 10 bytes, behind code_80133E60 .text, before code_80139C40
 * .text. Text "0..idata$4": ".idata$4", a PE/COFF import-table section name;
 * ".idata", the PE/COFF import-table section; MSVC C++ name mangling. Behind
 * actorCapSpeedXZ's jr $ra and delay slot (0x80139C2C/30). */
.section .debris.80139C34, "a"
    .byte 0x30, 0xC0, 0x2E, 0x69, 0x64, 0x61, 0x74, 0x61
    .byte 0x24, 0x34

/* 0x8013FBB8, 8 bytes, behind code_80139D70 .text, before code_8013FBC0
 * .text. Text ".\0.idata": ".idata", the PE/COFF import-table section. */
.section .debris.8013FBB8, "a"
    .byte 0x02, 0x00, 0x2E, 0x69, 0x64, 0x61, 0x74, 0x61

/* 0x801425C8, 8 bytes, behind code_8013FBC0 .text, before code_801425D0
 * .text. Binary: C4 00 03 01 60 00 06 01 (".\0..`\0.."). */
.section .debris.801425C8, "a"
    .byte 0xC4, 0x00, 0x03, 0x01, 0x60, 0x00, 0x06, 0x01

/* 0x80145674, 12 bytes, behind code_801425D0 .text, before code_80145680
 * .text. Binary: 00 00 00 00 00 00 06 00 00 00 3E 01
 * ("\0\0\0\0\0\0.\0\0\0>."). */
.section .debris.80145674, "a"
    .byte 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x06, 0x00
    .byte 0x00, 0x00, 0x3E, 0x01

/* 0x80146FF4, 7 bytes, behind code_80145680 .text, before code_80147000
 * .text. Binary: 03 01 26 00 00 00 02 ("..&\0\0\0."). */
.section .debris.80146FF4, "a"
    .byte 0x03, 0x01, 0x26, 0x00, 0x00, 0x00, 0x02

/* 0x8014F3F4, 9 bytes, behind code_8014A5C0 .text, before code_8014F400
 * .text. Binary: 00 00 03 01 04 00 00 00 01 ("\0\0...\0\0\0."). */
.section .debris.8014F3F4, "a"
    .byte 0x00, 0x00, 0x03, 0x01, 0x04, 0x00, 0x00, 0x00
    .byte 0x01

/* 0x80155B84, 9 bytes, behind code_80150110 .text, before code_80155B90
 * .text. Binary: 14 00 00 00 03 00 00 00 0A (".\0\0\0.\0\0\0."). */
.section .debris.80155B84, "a"
    .byte 0x14, 0x00, 0x00, 0x00, 0x03, 0x00, 0x00, 0x00
    .byte 0x0A

/* 0x8015C34C, 3 bytes, behind code_80155B90 .text, before code_8015C350
 * .text. Binary: 00 00 17 ("\0\0."). */
.section .debris.8015C34C, "a"
    .byte 0x00, 0x00, 0x17

/* 0x80162BD4, 12 bytes, behind code_8015C350 .text, before code_80162BE0
 * .text. Binary: 00 00 00 00 00 00 04 00 00 00 96 01
 * ("\0\0\0\0\0\0.\0\0\0.."). */
.section .debris.80162BD4, "a"
    .byte 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04, 0x00
    .byte 0x00, 0x00, 0x96, 0x01

/* 0x80165338, 8 bytes, behind code_80162BE0 .text, before code_80165340
 * .text. Binary: 20 20 20 20 20 20 30 20 ("      0 "). */
.section .debris.80165338, "a"
    .byte 0x20, 0x20, 0x20, 0x20, 0x20, 0x20, 0x30, 0x20

/* 0x801779BC, 3 bytes, behind code_80165340 .text, before code_801779C0
 * .text. Binary: 00 00 03 ("\0\0."). Behind playerToIdle's jr $ra
 * (0x801779B4) and its delay slot; cc1's nop is always zero, so a non-zero
 * word here is fill. */
.section .debris.801779BC, "a"
    .byte 0x00, 0x00, 0x03

/* 0x80179808, 2 bytes, behind code_801779C0 .text, before code_80179810
 * .text. Binary: 24 36 ("$6"). 0x24360000 decodes as `addiu $s6,$at,0`,
 * which cc1 never emits ($at is the assembler's); unreachable, no jr $ra. */
.section .debris.80179808, "a"
    .byte 0x24, 0x36

/* 0x801802D8, 8 bytes, behind code_8017F25C .text, before code_801802E0
 * .text. Binary: 20 20 20 20 37 32 39 20 ("    729 "). Behind
 * func_801802xx's jr $ra and delay slot; once taken for a hand-written
 * function (a permanent GLOBAL_ASM), it is the text "    729 ". */
.section .debris.801802D8, "a"
    .byte 0x20, 0x20, 0x20, 0x20, 0x37, 0x32, 0x39, 0x20

/* 0x80180A7C, 4 bytes, behind code_801802E0 .text, before code_80180A80
 * .text. Text "_fin". */
.section .debris.80180A7C, "a"
    .byte 0x5F, 0x66, 0x69, 0x6E

/* 0x80188F88, 8 bytes, behind code_80182090 .text, before code_80188F90
 * .text. Text "_imp_??_": "__imp_", the prefix of a PE import-thunk symbol;
 * MSVC C++ name mangling. */
.section .debris.80188F88, "a"
    .byte 0x5F, 0x69, 0x6D, 0x70, 0x5F, 0x3F, 0x3F, 0x5F

/* 0x8018A9C8, 8 bytes, behind code_80188F90 .text, before code_8018A9D0
 * .text. Text "@streamb": std::basic_streambuf; MSVC C++ name mangling. */
.section .debris.8018A9C8, "a"
    .byte 0x40, 0x73, 0x74, 0x72, 0x65, 0x61, 0x6D, 0x62

/* 0x8018B30C, 3 bytes, behind code_8018A9D0 .text, before code_8018B310
 * .text. Binary: 5C 8B 02 ("\.."). Opcode 0x17 (BGTZL) with rt != 0: not an
 * instruction. */
.section .debris.8018B30C, "a"
    .byte 0x5C, 0x8B, 0x02

/* 0x8018E37C, 4 bytes, behind code_8018B310 .text, before code_8018E380
 * .text. Text "?str": MSVC C++ name mangling. */
.section .debris.8018E37C, "a"
    .byte 0x3F, 0x73, 0x74, 0x72

/* 0x8018E658, 8 bytes, behind code_8018E380 .text, before code_8018E660
 * .text. Text "@QAEAAV1": MSVC C++ name mangling. */
.section .debris.8018E658, "a"
    .byte 0x40, 0x51, 0x41, 0x45, 0x41, 0x41, 0x56, 0x31

/* 0x80191114, 12 bytes, behind code_8018E660 .text, before code_80191120
 * .text. Text "ackfail@stdi": "std"; MSVC C++ name mangling. */
.section .debris.80191114, "a"
    .byte 0x61, 0x63, 0x6B, 0x66, 0x61, 0x69, 0x6C, 0x40
    .byte 0x73, 0x74, 0x64, 0x69

/* 0x8019A988, 3 bytes, behind code_80197360 .text, before code_8019A990
 * .text. Binary: 00 00 C8 ("\0\0."). `sll $t9,$zero,0` and a zero word, no
 * jr $ra. */
.section .debris.8019A988, "a"
    .byte 0x00, 0x00, 0xC8

/* 0x801A6814, 12 bytes, behind code_8019A990 .text, before code_801A6820
 * .text. Binary: 20 20 60 0A 4C 01 04 00 19 33 C2 31 ("  `.L..\0.3.1"). */
.section .debris.801A6814, "a"
    .byte 0x20, 0x20, 0x60, 0x0A, 0x4C, 0x01, 0x04, 0x00
    .byte 0x19, 0x33, 0xC2, 0x31

/* 0x801A8E28, 8 bytes, behind code_801A6820 .text, before code_801A8E30
 * .text. Text " . `.ida". */
.section .debris.801A8E28, "a"
    .byte 0x20, 0x10, 0x20, 0x60, 0x2E, 0x69, 0x64, 0x61

/* 0x801AE508, 7 bytes, behind code_801A8E30 .text, before code_801AE510
 * .text. Binary: 00 00 08 00 00 00 07 ("\0\0.\0\0\0."). `sll $zero,$zero,28`
 * writes $zero with a shift, which cc1 does not emit. */
.section .debris.801AE508, "a"
    .byte 0x00, 0x00, 0x08, 0x00, 0x00, 0x00, 0x07

/* 0x801B6364, 9 bytes, behind code_801B4010 .text, before code_801B6370
 * .text. Binary: 9E 00 00 00 00 00 00 00 01 (".\0\0\0\0\0\0\0."). */
.section .debris.801B6364, "a"
    .byte 0x9E, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
    .byte 0x01

/* 0x801B7B34, 9 bytes, behind code_801B6370 .text, before code_801B7B40
 * .text. Text "ta$5\0\0\0\0.": ".idata$5", a PE/COFF import-table section
 * name; MSVC C++ name mangling. */
.section .debris.801B7B34, "a"
    .byte 0x74, 0x61, 0x24, 0x35, 0x00, 0x00, 0x00, 0x00
    .byte 0x01

/* 0x801BB704, 12 bytes, behind code_801B7B40 .text, before code_801BB710
 * .text. Binary: 00 00 08 00 00 00 07 00 8C 00 3F 3F
 * ("\0\0.\0\0\0.\0.\0??"). The third word is `lw $zero,0x3F3F($zero)`. */
.section .debris.801BB704, "a"
    .byte 0x00, 0x00, 0x08, 0x00, 0x00, 0x00, 0x07, 0x00
    .byte 0x8C, 0x00, 0x3F, 0x3F

/* 0x801D3B38, 8 bytes, behind libgcc/divdi3 .text, before libgcc/udivdi3
 * .text. Text "tor@DU?$": MSVC C++ name mangling. */
.section .debris.801D3B38, "a"
    .byte 0x74, 0x6F, 0x72, 0x40, 0x44, 0x55, 0x3F, 0x24

/* 0x801D419C, 4 bytes, behind libgcc/udivmoddi4 .text, before libgcc/umoddi3
 * .text. Text "$bas": MSVC C++ name mangling. */
.section .debris.801D419C, "a"
    .byte 0x24, 0x62, 0x61, 0x73

/* 0x801D41CC, 4 bytes, behind libgcc/umoddi3 .text, before code_801D41D0
 * .data. Text "V?$b": MSVC C++ name mangling. */
.section .debris.801D41CC, "a"
    .byte 0x56, 0x3F, 0x24, 0x62

/* 0x801E659C, 3 bytes, behind code_8010E0D0 .data, before code_80110520
 * .data. Binary: 40 40 38 ("@@8"). */
.section .debris.801E659C, "a"
    .byte 0x40, 0x40, 0x38

/* 0x801E65BC, 4 bytes, behind code_80110520 .data, before code_80112830
 * .data. UNOWNED, not shown to be debris: the word 0x0000003C behind
 * code_80110520's .data: an unreferenced variable of that object or debris.
 * Owner ruling 2026-12-09: it stays unowned, the evidence does not decide. */
.section .unowned.801E65BC, "a"
    .byte 0x00, 0x00, 0x00, 0x3C

/* 0x801E662D, 3 bytes, behind code_80112830 .data, before code_80114740
 * .data. Text "amb". */
.section .debris.801E662D, "a"
    .byte 0x61, 0x6D, 0x62

/* 0x801E66A4, 12 bytes, behind code_80114740 .data, before code_80117020
 * .data. Text "ey_get@G$0A@": MSVC C++ name mangling. */
.section .debris.801E66A4, "a"
    .byte 0x65, 0x79, 0x5F, 0x67, 0x65, 0x74, 0x40, 0x47
    .byte 0x24, 0x30, 0x41, 0x40

/* 0x801E66BC, 4 bytes, behind code_80117020 .data, before code_80118B70
 * .data. Text "f_it". */
.section .debris.801E66BC, "a"
    .byte 0x66, 0x5F, 0x69, 0x74

/* 0x801E6784, 12 bytes, behind code_8011AB30 .data, before code_8011C7F0
 * .data. Text "streambuf_it": std::basic_streambuf. */
.section .debris.801E6784, "a"
    .byte 0x73, 0x74, 0x72, 0x65, 0x61, 0x6D, 0x62, 0x75
    .byte 0x66, 0x5F, 0x69, 0x74

/* 0x801E76A6, 10 bytes, behind code_8011C7F0 .data, before code_8012ACC0
 * .data. Text "@AAEXW4eve": MSVC C++ name mangling. */
.section .debris.801E76A6, "a"
    .byte 0x40, 0x41, 0x41, 0x45, 0x58, 0x57, 0x34, 0x65
    .byte 0x76, 0x65

/* 0x801E76B4, 12 bytes, behind code_8012ACC0 .data, before code_8012C2B0
 * .data. Text "@@Z\0?_Clocpt": std::_Locinfo/_Clocpt; MSVC C++ name
 * mangling. */
.section .debris.801E76B4, "a"
    .byte 0x40, 0x40, 0x5A, 0x00, 0x3F, 0x5F, 0x43, 0x6C
    .byte 0x6F, 0x63, 0x70, 0x74

/* 0x801E76C8, 8 bytes, behind code_8012C2B0 .data, before code_8012C5E0
 * .data. Text "p@locale": std::locale; MSVC C++ name mangling. */
.section .debris.801E76C8, "a"
    .byte 0x70, 0x40, 0x6C, 0x6F, 0x63, 0x61, 0x6C, 0x65

/* 0x801E774C, 4 bytes, behind code_8012C5E0 .data, before code_801326F0
 * .data. Text "ng@G": MSVC C++ name mangling. */
.section .debris.801E774C, "a"
    .byte 0x6E, 0x67, 0x40, 0x47

/* 0x801E7754, 12 bytes, behind code_801326F0 .data, before code_801E7760
 * .data. Text "har_traits@G": std::char_traits; MSVC C++ name mangling. */
.section .debris.801E7754, "a"
    .byte 0x68, 0x61, 0x72, 0x5F, 0x74, 0x72, 0x61, 0x69
    .byte 0x74, 0x73, 0x40, 0x47

/* 0x801EA9D4, 12 bytes, behind code_801E7760 .data, before code_80132940
 * .data. Text "V?$allocator": std::allocator; MSVC C++ name mangling. */
.section .debris.801EA9D4, "a"
    .byte 0x56, 0x3F, 0x24, 0x61, 0x6C, 0x6C, 0x6F, 0x63
    .byte 0x61, 0x74, 0x6F, 0x72

/* 0x801EC7FC, 20 bytes, behind code_80139D70 .data, before code_801425D0
 * .data. Text "aits\0\0\0\0\0\0\0\0llocator": std::allocator. */
.section .debris.801EC7FC, "a"
    .byte 0x61, 0x69, 0x74, 0x73, 0x00, 0x00, 0x00, 0x00
    .byte 0x00, 0x00, 0x00, 0x00, 0x6C, 0x6C, 0x6F, 0x63
    .byte 0x61, 0x74, 0x6F, 0x72

/* 0x801EC8F4, 12 bytes, behind code_801425D0 .data, before code_80145680
 * .data. Text "00V?$ostream": std::basic_ostream; MSVC C++ name mangling. */
.section .debris.801EC8F4, "a"
    .byte 0x30, 0x30, 0x56, 0x3F, 0x24, 0x6F, 0x73, 0x74
    .byte 0x72, 0x65, 0x61, 0x6D

/* 0x801ED3F4, 12 bytes, behind code_80147000 .data, before code_8014A5C0
 * .data. Binary: FF FF FF FF 44 44 40 5A 00 3F 64 6F ("....DD@Z\0?do"). */
.section .debris.801ED3F4, "a"
    .byte 0xFF, 0xFF, 0xFF, 0xFF, 0x44, 0x44, 0x40, 0x5A
    .byte 0x00, 0x3F, 0x64, 0x6F

/* 0x801ED66C, 4 bytes, behind code_8014A5C0 .data, before code_80150110
 * .data. Text "@?$c": MSVC C++ name mangling. */
.section .debris.801ED66C, "a"
    .byte 0x40, 0x3F, 0x24, 0x63

/* 0x801ED674, 11 bytes, behind code_80150110 .data, before code_80155B90
 * .data. Text "@D@@MBEDD@Z": MSVC C++ name mangling. */
.section .debris.801ED674, "a"
    .byte 0x40, 0x44, 0x40, 0x40, 0x4D, 0x42, 0x45, 0x44
    .byte 0x44, 0x40, 0x5A

/* 0x801ED8E4, 12 bytes, behind code_80155B90 .data, before code_8015C350
 * .data. Text "ABV1@@Z\0?equ": MSVC C++ name mangling. */
.section .debris.801ED8E4, "a"
    .byte 0x41, 0x42, 0x56, 0x31, 0x40, 0x40, 0x5A, 0x00
    .byte 0x3F, 0x65, 0x71, 0x75

/* 0x801EEB6C, 4 bytes, behind code_8015C350 .data, before code_80162BE0
 * .data. Text "char". */
.section .debris.801EEB6C, "a"
    .byte 0x63, 0x68, 0x61, 0x72

/* 0x801EEBC8, 2 bytes, behind code_80162BE0 .data, before code_80165340
 * .data. OBJECT DATA, not debris: code_80162BE0's two u8 at
 * 0x801EEBC8/0x801EEBC9 (0, 0: camSwing's hold-off counters), which the
 * .c declares extern. It can be defined there now (a gap piece may start on
 * any byte); until then it is placed here. */
.section .objdata.801EEBC8, "a"
.globl D_801EEBC8
D_801EEBC8:
    .byte 0x00, 0x00

/* 0x801EEBCA, 6 bytes, behind code_80162BE0 .data, before code_80165340
 * .data. Text "?is_bo": MSVC C++ name mangling. */
.section .debris.801EEBCA, "a"
    .byte 0x3F, 0x69, 0x73, 0x5F, 0x62, 0x6F

/* 0x801EF47C, 4 bytes, behind code_80165340 .data, before code_801779C0
 * .data. Text "ic_f". */
.section .debris.801EF47C, "a"
    .byte 0x69, 0x63, 0x5F, 0x66

/* 0x801EFC74, 12 bytes, behind code_801779C0 .data, before code_80179810
 * .data. Text "nip@H@@H@Z\0?": MSVC C++ name mangling. */
.section .debris.801EFC74, "a"
    .byte 0x6E, 0x69, 0x70, 0x40, 0x48, 0x40, 0x40, 0x48
    .byte 0x40, 0x5A, 0x00, 0x3F

/* 0x801EFC88, 8 bytes, behind code_80179810 .data, before code_8017F25C
 * .data. Text "$basic_f": a std::basic_* template name; MSVC C++ name
 * mangling. */
.section .debris.801EFC88, "a"
    .byte 0x24, 0x62, 0x61, 0x73, 0x69, 0x63, 0x5F, 0x66

/* 0x801EFCA0, 1 byte, behind code_8017F25C .data, before code_80180A80
 * .data. OBJECT DATA, not debris: code_801802E0's u8 at 0x801EFCA0 (value
 * 0), the debug flag profDraw tests and that object's whole .data, which the
 * .c declares extern. It can be defined there now (a gap piece may start on
 * any byte); until then it is placed here. */
.section .objdata.801EFCA0, "a"
.globl D_801EFCA0
D_801EFCA0:
    .byte 0x00

/* 0x801EFCA1, 15 bytes, behind code_8017F25C .data, before code_80180A80
 * .data. Text "raits@D@@@@MAEP": std::char_traits; MSVC C++ name mangling. */
.section .debris.801EFCA1, "a"
    .byte 0x72, 0x61, 0x69, 0x74, 0x73, 0x40, 0x44, 0x40
    .byte 0x40, 0x40, 0x40, 0x4D, 0x41, 0x45, 0x50

/* 0x801EFD44, 2 bytes, behind code_80182090 .data, before code_80188F90
 * .data. OBJECT DATA, not debris: code_80182090's s16 at 0x801EFD44 (value
 * 0), which the .c declares extern. It can be defined there now (a gap piece
 * may start on any byte); until then it is placed here. */
.section .objdata.801EFD44, "a"
.globl D_801EFD44
D_801EFD44:
    .byte 0x00, 0x00

/* 0x801EFD46, 10 bytes, behind code_80182090 .data, before code_80188F90
 * .data. Text "uf@?$basic": a std::basic_* template name; MSVC C++ name
 * mangling. */
.section .debris.801EFD46, "a"
    .byte 0x75, 0x66, 0x40, 0x3F, 0x24, 0x62, 0x61, 0x73
    .byte 0x69, 0x63

/* 0x801EFD54, 12 bytes, behind code_80188F90 .data, before code_8018B310
 * .data. Text "eambuf@DU?$c": MSVC C++ name mangling. */
.section .debris.801EFD54, "a"
    .byte 0x65, 0x61, 0x6D, 0x62, 0x75, 0x66, 0x40, 0x44
    .byte 0x55, 0x3F, 0x24, 0x63

/* 0x801EFDB8, 2 bytes, behind code_8018B310 .data, before code_8018E380
 * .data. OBJECT DATA, not debris: code_8018B310's s16 at 0x801EFDB8 (value
 * 8), which the .c declares extern. It can be defined there now (a gap piece
 * may start on any byte); until then it is placed here. */
.section .objdata.801EFDB8, "a"
.globl D_801EFDB8
D_801EFDB8:
    .byte 0x00, 0x08

/* 0x801EFDBA, 6 bytes, behind code_8018B310 .data, before code_8018E380
 * .data. Text "@Z\0?se": MSVC C++ name mangling. */
.section .debris.801EFDBA, "a"
    .byte 0x40, 0x5A, 0x00, 0x3F, 0x73, 0x65

/* 0x801EFDC4, 12 bytes, behind code_8018E380 .data, before code_80191120
 * .data. Text "flags@@YA?AU": ios_base::flags; MSVC C++ name mangling. */
.section .debris.801EFDC4, "a"
    .byte 0x66, 0x6C, 0x61, 0x67, 0x73, 0x40, 0x40, 0x59
    .byte 0x41, 0x3F, 0x41, 0x55

/* 0x801F01A4, 12 bytes, behind code_80191120 .data, before code_8019A990
 * .data. Text "XZ\0?uflow@?$": basic_streambuf::uflow; MSVC C++ name
 * mangling. */
.section .debris.801F01A4, "a"
    .byte 0x58, 0x5A, 0x00, 0x3F, 0x75, 0x66, 0x6C, 0x6F
    .byte 0x77, 0x40, 0x3F, 0x24

/* 0x801F0228, 6 bytes, behind code_8019A990 .data, before code_801A6820
 * .data. OBJECT DATA, not debris: code_8019A990's s16[3] at 0x801F0228 = {1,
 * 5, 15}, which the .c declares extern. It can be defined there now (a gap
 * piece may start on any byte); until then it is placed here. */
.section .objdata.801F0228, "a"
.globl D_801F0228
D_801F0228:
    .byte 0x00, 0x01, 0x00, 0x05, 0x00, 0x0F

/* 0x801F022E, 2 bytes, behind code_8019A990 .data, before code_801A6820
 * .data. Text "ar". */
.section .debris.801F022E, "a"
    .byte 0x61, 0x72

/* 0x801F0278, 2 bytes, behind code_801A6820 .data, before code_801A8E30
 * .data. OBJECT DATA, not debris: code_801A6820's two u8 at
 * 0x801F0278/0x801F0279 (0x78, 0x50), which the .c declares extern. It can
 * be defined there now (a gap piece may start on any byte); until then it is
 * placed here. */
.section .objdata.801F0278, "a"
.globl gFootprintAlpha
gFootprintAlpha:
    .byte 0x78, 0x50

/* 0x801F027A, 6 bytes, behind code_801A6820 .data, before code_801A8E30
 * .data. Text "DU?$ch": MSVC C++ name mangling. */
.section .debris.801F027A, "a"
    .byte 0x44, 0x55, 0x3F, 0x24, 0x63, 0x68

/* 0x801F1A88, 4 bytes, behind code_801A8E30 .data, before code_801AE510
 * .data. UNOWNED, not shown to be debris: 0x3C03126F, the float 0.008f,
 * unreferenced, behind code_801A8E30's .data: probably that object's last
 * variable (notes/DATA_HIGH_EXTENTS.md), not claimed. */
.section .unowned.801F1A88, "a"
    .byte 0x3C, 0x03, 0x12, 0x6F

/* 0x801F1A8C, 4 bytes, behind code_801A8E30 .data, before code_801AE510
 * .data. Binary: 20 20 20 20 ("    "). */
.section .debris.801F1A8C, "a"
    .byte 0x20, 0x20, 0x20, 0x20

/* 0x801F1AF8, 8 bytes, behind code_801AE510 .data, before code_801B4010
 * .data. Binary: 00 00 00 00 40 00 30 C0 ("\0\0\0\0@\00."). */
.section .debris.801F1AF8, "a"
    .byte 0x00, 0x00, 0x00, 0x00, 0x40, 0x00, 0x30, 0xC0

/* 0x801F1B18, 8 bytes, behind code_801B4010 .data, before code_801B6370
 * .data. Binary: 02 00 1D 00 00 00 7F 4D (".\0.\0\0\0.M"). */
.section .debris.801F1B18, "a"
    .byte 0x02, 0x00, 0x1D, 0x00, 0x00, 0x00, 0x7F, 0x4D

/* 0x801F20E4, 12 bytes, behind code_801B6370 .data, before code_801B7B40
 * .data. Binary: 00 00 00 00 00 00 00 00 00 00 40 10
 * ("\0\0\0\0\0\0\0\0\0\0@."). */
.section .debris.801F20E4, "a"
    .byte 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
    .byte 0x00, 0x00, 0x40, 0x10

/* 0x801F2180, 1 byte, behind code_801B7B40 .data, before code_801BB710
 * .data. OBJECT DATA, not debris: code_801B7B40's u8 at 0x801F2180 (value
 * 0), which the .c declares extern. It can be defined there now (a gap piece
 * may start on any byte); until then it is placed here. */
.section .objdata.801F2180, "a"
.globl D_801F2180
D_801F2180:
    .byte 0x00

/* 0x801F2181, 15 bytes, behind code_801B7B40 .data, before code_801BB710
 * .data. Binary: 00 00 00 00 00 00 00 00 00 00 00 00 00 40 10
 * ("\0\0\0\0\0\0\0\0\0\0\0\0\0@."). */
.section .debris.801F2181, "a"
    .byte 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00
    .byte 0x00, 0x00, 0x00, 0x00, 0x00, 0x40, 0x10

/* 0x801F263C, 4 bytes, behind code_801BB710 .data, before rsp/gspF3DEX_fifo
 * .data. Binary: 00 00 48 10 ("\0\0H."). */
.section .debris.801F263C, "a"
    .byte 0x00, 0x00, 0x48, 0x10

/* 0x801F3640, 1984 bytes, behind rsp/gspSprite2D .data, before rsp/aspMain
 * .data. UNOWNED, not debris and not alignment (1984 bytes; 16-byte
 * alignment leaves at most 15): 0x7C0 zero bytes between gspSprite2D's DMEM
 * data image and aspMain's. Nothing references them, and the evidence does
 * not place them in either microcode's data image; notes/LINKER_FILL.md has
 * the measurements. Owner ruling 2026-12-09: a named unowned filler. */
.section .unowned.801F3640, "a"
    .fill 0x7C0, 1, 0
