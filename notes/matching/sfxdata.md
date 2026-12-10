# src/game/sfxdata.c: what the ROM decided

Moved out of the source in refactor step 2 (2026-12-10). The streams were
`D_<address>` until step 2 and are now `sSfxStreamNNN`, NNN the index in
gSfxStreams that points at them (notes/names/audio.tsv); they are `static`
(only the table uses them; byte-identical, symcheck finds each at its
address). They are still defined in address order.

```
/* A TEXT-LESS OBJECT: the sound effects' byte streams and the two tables
 * audioInit hands the audio library, .data vram 0x801E7760..0x801EA9D4
 * (ROM 0xE8760..0xEB9D4, 0x3274 bytes). It has no code, no .rodata and no
 * .bss. notes/code_801E7760_DATA.md has the evidence; in short:
 *
 * WHY IT IS AN OBJECT OF ITS OWN. Both ends are 16-byte boundaries with
 * linker debris in front of them -- twelve bytes ("har_traits@G") behind
 * audioinit.c's one .data word gAudioHeapUsed below, and twelve
 * ("V?$allocator") behind the last table word above, where savegame.c's
 * .data begins -- and debris only ever lies BETWEEN objects. Nothing in it is
 * referenced by an instruction except the two tables, by audioinit.c.
 * It emits no "$Revision:" pair (runs 13, 14 and 15 are audioinit.c's,
 * savegame.c's and messages.c's), so, like libsn.c and
 * crc.c, it did not include the game's common header: a generated
 * file is the likely reading, not a proved one. The name is its .data
 * address, as for messages.c.
 *
 * WHY EACH STREAM IS A DEFINITION. The last non-zero byte of every one of
 * the 420 streams is 0x80, and behind it are zero to three zero bytes,
 * exactly up to the next word: cc1 aligns every array to a word, so that is what 420 separate
 * `u8[]` definitions, each as long as its bytes through the 0x80, produce.
 * No stream is pointed at twice and every pointer is a stream's first byte.
 * They are in address order, which is definition order; the table lists
 * them in another order, the effects' numbering. What the bytes inside a
 * stream mean is not decoded here; 0x80 also occurs inside streams, so it
 * is read as an end only because every stream ends with it. Each size is
 * therefore "through the last 0x80": a stream that really ended in zero
 * bytes would compile the same.
 */
```

Since that was written the stream bytes have been read off the sequencer
(notes/subsystems/audio.md, "Event bytes"): 0x80 is sndOpEnd.
