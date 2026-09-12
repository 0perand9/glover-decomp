/* libc/xprintf.c -- the printf engine, vram 0x801D21E0-0x801D2C0C (ROM
 * 0xD31E0-0xD3C0C). Two functions, both still GLOBAL_ASM pragmas.
 *
 * What the carve rests on:
 *
 *   Boundaries. Both seams are pad-proofs, not flush bets: the single nop at
 *   0x801D21DC that ends sprintf.c below, and the single nop at 0x801D2C0C
 *   that pads up to xlitob.c at 0x801D2C10 above. Nothing pads between the two
 *   functions, so they are one object.
 *
 *   Identity, and this one the ROM spells rather than implies. _Printf owns
 *   three pieces of .rodata and uses each in a way only printf's format parser
 *   does: it hands " +-#0" at 0x8010C730 to strchr for every character it sees
 *   after a '%', turns the returned offset into an index into the
 *   {1, 2, 4, 8, 0x10} table at 0x8010C738 and ors that bit into its flag
 *   word; it compares the next character against '*' (0x2A) and, when it
 *   matches, pulls an int off the va_list -- twice, once for the width and
 *   once again after a '.' (0x2E) for the precision, with the same
 *   round-up-to-4 pointer step both times; and it hands "hlL" at 0x8010C750 to
 *   strchr for the length modifier, with the special case that a second 'l'
 *   is folded into 'L'. _Putfld's switch on the conversion character is the
 *   84-entry jump table at 0x8010C758, whose entries all target addresses
 *   inside _Putfld and whose span (0x84 entries from the low letters) is
 *   exactly the printable range a conversion character can take.
 *
 *   The two work as a pair: _Printf calls _Putfld once per conversion with the
 *   field descriptor it has just filled in on its own stack, then adds up the
 *   six length fields _Putfld wrote back (at +0x1C through +0x30 of that
 *   frame) to work out how much padding the field still needs.
 *
 * Rodata: the run 0x8010C730-0x8010C8A8 is this object's, and the eight bytes
 * at 0x8010C8A8 after it are the linker's inter-section padding, holding stale
 * buffer text ("\0__alloc") rather than zeros -- the same oracle sirawwrite.c
 * documents. It all stays in main_rdata2c2d until the C is written, at which
 * point it moves into a ".rodata, libultra/libc/xprintf" subsegment and those
 * eight bytes need a pragma of their own, because no C in this file emits
 * them.
 */
#pragma GLOBAL_ASM("asm/nonmatchings/libultra/libc/xprintf/_Printf.s")
#pragma GLOBAL_ASM("asm/nonmatchings/libultra/libc/xprintf/_Putfld.s")
