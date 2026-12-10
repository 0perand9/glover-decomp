# src/game/audioinit.c: what the ROM decided

Moved out of the source in refactor step 2 (2026-12-10).

vram 0x801326F0-0x80132940 (0x250 bytes, 2 functions), -O2.

Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which had
no translation unit at all before this. Method and oracles:
notes/MAIN_CARVE.md.

rodata run 13: 0x80101F70-0x80101F94, the 0x24-byte rcsid pair and nothing
else (the two `#ident` lines); the twelve bytes behind it, "ic_string<ch", are
linker debris and stay in glover.yaml's main_rdata1b_r13. Its .data is
gAudioHeapUsed and its .bss gAudioConfig, both defined here
(notes/code_801E7760_DATA.md has both neighbours' evidence). gAudioHeapUsed
(vram 0x801E7750) is referenced by audioInit alone; behind it are twelve bytes
of linker debris up to the next object. gAudioConfig is the object's whole
.bss, 0x801FA940..0x801FA988. Both became `static` in step 2 (byte-identical,
symcheck: same addresses).

LOWER boundary 0x801326F0 -- FILL, the 0x00000600 word described as
levelcode.c's upper seam.

UPPER boundary 0x80132940 -- FILL. jr $ra at 0x8013292C, delay slot
0x80132930, then three words at 0x80132934 -- 0x04000577 0x48050000
0x00001300. Corroborated by optimisation level: the object above is -O0 (see
savegame.c) and this one is -O2.

-O2 with the ASSEMBLER at -O1, which is not the project default for a -O2 TU
and was measured rather than assumed. romRead's epilogue is "addiu $sp / jr
$ra / nop" in the ROM -- the delay slot is left empty -- and gas -O2 fills it,
which drops the nop and scores 42/45. At gas -O1 the same C is 45/45. See the
Makefile.

## Two names for each of two addresses

`_B04D58A0SegmentRomEnd` and `_B04E3EE0SegmentRomStart` are second names for
0xB04DA9A0 and 0xB04E3EE0 (linker_scripts/hardcoded_syms.txt). cse merges a
repeated symbol in this branch-free function, and the ROM rebuilds 0xB04DA9A0
for the second call and 0xB04E3EE0 for the third, so each is a second symbol.
Landed by owner ruling 2026-12-01.

## osPiStartDma

romRead called it by its address alias func_801D1C50 until step 2; it now
spells the SDK name (the definition is src/libultra/io/pidma.c; the alias line
in hardcoded_syms.txt stays for objbank.c and texbank.c, which still use it).
Byte-identical: the call resolves to the same address.
