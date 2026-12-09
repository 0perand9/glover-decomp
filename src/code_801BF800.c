#include "common.h"

/* IDO-COMPILED AUDIO OBJECT 1 of 3: vram [0x801BF800, 0x801C2C08), 93
 * functions, followed by an 8-byte zero pad (asm/pad_801C2C08.s).
 *
 * Until 2026-12-09 these bytes were the tail of asm/main1f2.s and were counted
 * as RSP microcode. They are CPU code, and NOT the game's compiler's: see the
 * glover.yaml comment on this segment and notes/FUNCTION_REGIONS.md for the
 * counts (`or` moves, home-slot stores of unused arguments in leaf
 * functions, 0 `addu` moves where every SN-built object has them).
 *
 * What it is: a music sequencer. The first 43 functions are leaf event
 * handlers, each taking (state, stream pointer) and returning the advanced
 * stream pointer; their addresses are the table at 0x801F40C0 (in the
 * .data blob), which func_801C15B8 indexes and calls through `jalr`. The
 * stream is read a byte at a time with MIDI-style variable-length numbers
 * (the `andi 0x80` continuation test in func_801BF824). func_801C0300 is its
 * initialiser (alHeapInit, alHeapDBAlloc, alSynAllocVoice, alSynAddPlayer,
 * and the audio-manager constructor func_801C2C10 in the next object);
 * func_801C1338/func_801C15B8 drive the alSynSet* setters per voice. Its
 * pooled constants are .rodata 0x8010C170..0x8010C1F0 (2*pi twice, ln 2 and
 * an exp2 polynomial), its handler table and state are .data 0x801F3E00..,
 * its .bss is 0x802AB010.. -- none of which this file owns yet.
 *
 * Every function is GLOBAL_ASM. Decompiling them needs IDO in the build for
 * this file (the vendored tools/ido, tools/ido53); this project's cc1 cannot
 * produce `or` moves or the home-slot stores. Not attempted.
 */

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801BF800.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801BF824.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801BF85C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801BF880.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801BF88C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801BF9E4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801BFAB0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801BFAC4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801BFAF4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801BFB88.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801BFC20.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801BFC34.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801BFC78.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801BFC88.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801BFC98.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801BFCA8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801BFD0C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801BFD6C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801BFD7C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801BFD88.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801BFD98.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801BFDA4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801BFE90.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801BFF40.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801BFF60.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801BFF6C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801BFF7C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801BFF88.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801BFF9C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801BFFBC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801BFFC8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801BFFF0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801BFFFC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C0008.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C006C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C007C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C00CC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C011C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C016C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C017C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C025C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C02AC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C02BC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C0300.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C066C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C0694.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C0808.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C08E4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C0A2C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C0B00.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C0B70.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C0C1C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C0C70.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C0CD4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C0D40.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C0DAC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C0E3C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C0EC0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C0EE0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C0F28.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C0F70.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C0FD8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C102C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C1054.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C1080.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C10B4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C1100.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C1184.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C1228.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C12A0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C1338.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C15B8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C19FC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C1A90.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C1C1C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C1D48.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C1DB4.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C1FBC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C1FD8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C2088.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C20D8.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C2144.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C21FC.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C2314.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C249C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C2668.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C2768.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C28A0.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C2A18.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C2A4C.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C2A84.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C2B24.s")

#pragma GLOBAL_ASM("asm/nonmatchings/code_801BF800/func_801C2BB0.s")
