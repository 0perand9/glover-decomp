/* libc/xlitob.c -- the integer conversion behind printf's %d/%i/%o/%u/%x/%X,
 * vram 0x801D2C10-0x801D2E54 (ROM 0xD3C10-0xD3E54). One function, which is the
 * whole object.
 *
 * Carved but not yet written as C: the body is still a GLOBAL_ASM pragma.
 * What the carve rests on:
 *
 *   Boundaries. Both seams are pad-proofs, not flush bets -- the single nop at
 *   0x801D2C0C that ends xprintf.c below, and the twelve nops at 0x801D2E54
 *   that pad up to ldiv.c at 0x801D2E60 above. Nothing pads inside, and there
 *   is nothing inside to pad: the run holds exactly one function.
 *
 *   Identity. _Putfld reaches it with a direct jal from two of the arms its
 *   84-entry conversion jump table dispatches to, and nothing else in the ROM
 *   calls it. The body picks a radix off the conversion character it is passed
 *   in $a1 -- 'o' gives 8, 'x' or 'X' gives 16, anything else 10 -- selects the
 *   upper-case digit string at 0x801F5664 when the character is 'X' and the
 *   lower-case one at 0x801F5650 otherwise, then peels digits off a 64-bit
 *   value with __umoddi3, __udivdi3 and lldiv and memcpy's them into the
 *   caller's buffer. It shares _Putfld's field-descriptor structure: it reads
 *   the value at +0x00, the buffer pointer at +0x08, the precision at +0x24
 *   and the flag word at +0x30, and writes the three length fields at +0x10,
 *   +0x14 and, for the '#'-flag octal case, +0x10 again.
 *
 *   The file NAME is the reference decompilations' and is not spelled by this
 *   ROM: the object does not assert and emits no rodata of its own. The two
 *   digit strings live in .data at 0x801F5650 and 0x801F5664 and will have to
 *   move into this object's own .data subsegment when the C is written.
 */
#pragma GLOBAL_ASM("asm/nonmatchings/libultra/libc/xlitob/_Litob.s")
