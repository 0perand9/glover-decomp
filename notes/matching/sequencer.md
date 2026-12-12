# src/audio/sequencer.c: what the ROM decided

Moved out of the source in refactor step 2 (2026-12-10). The source keeps a
one-line pointer where a construct needs one.

## The object

IDO-compiled audio object 1 of 3: vram [0x801BF800, 0x801C2C10), 93
functions in [0x801BF800, 0x801C2C08) and then IDO's own padding of .text to
a multiple of 16 bytes. .rodata 0x8010C170..0x8010C200, .data
0x801F40C0..0x801F4170 (the handler table) and .bss 0x802AB010..0x802AB090
are this object's own.

Until 2026-12-09 these bytes were the tail of asm/main1f2.s and were counted
as RSP microcode. They are CPU code, and NOT the game's compiler's: see the
glover.yaml comment on this segment and notes/FUNCTION_REGIONS.md for the
counts (`or` moves, home-slot stores of unused arguments in leaf functions, 0
`addu` moves where every SN-built object has them). Built by IDO 7.1 -O2
-mips2 (Makefile, IDO_TUS; notes/IDO_AUDIO.md). Every function is C; the
near-miss history is in notes/history/nearmiss/ido_audio/.

The first 43 functions are the leaf event handlers, each taking (track,
stream pointer) and returning the advanced stream pointer; their addresses
are the table at 0x801F40C0 (the end of the file), which sndStepTrack indexes
and calls through `jalr`. The stream is read a byte at a time with MIDI-style
variable-length numbers (the `andi 0x80` continuation test in
sndOpInstrument).

## Refactor step 2: what could not change

- **No `static`.** Every function and variable used only here was made
  `static` and measured: the ROM is byte-identical, but IDO (through
  asm-processor's object) writes no symbol for a static at all, so the 96
  names vanish from the linked ELF and symcheck reports them missing. They
  stay global. (The same holds for audiomgr.c and synth.c.)
- Including include/sequencer.h, synth.h and audiomgr.h above the .bss
  definitions is byte-identical and moves nothing (symcheck): IDO does not
  place .bss by first declaration the way cc1 does.

## The count loops

The count loops over the track array are spelt `while (i < n) { i++; ...`
where the ROM requires it: that is the form whose counter is live in $v0 from
before the bounds load (sndIsPlaying 21/21, 14/21 as a `for`).

## Two statements on one line (owner ruling 2026-12-09)

In sndCountPlaying, sndSetVolume and sndSetPan `i = 0; tr = gSndTracks;`
share a line, and that is what the ROM records: IDO's as1 does not move an
instruction across a source-line boundary (the .loc it carries), and only
with both on one line does it schedule the track-base load ahead of the
counter's `move $v0,$zero`, as the ROM has. Measured: the same function with
that one line break and nothing else changed swaps the two instructions
(26/28 against 28/28).

## sndStepTrack

- The transpose is tested as a float in the ROM (cvt.s.w of cmd & 0x80,
  c.eq.s against 0.0): an integer test builds six words short (267 of 273),
  an if/else ten long, and `(f32)(cmd & 0x80) ? ...` is the same bytes. Owner
  ruling 2026-12-09 (fourth set): the comparison is the ROM's, the spelling
  ours.
- The base pitch is stored before the transpose is computed: the other order
  gives the same instructions with ugen's temporaries rotated from there on
  (241 of 273).
- `t->fxSend != t->lastFxSend` with fxSend first: the other way round swaps
  the beq's operands.
- One register for the dry level and the sum ($a2), hence `mix` assigned
  twice: as one expression the level is loaded into $v0 (266 of 273).
- The four release stores in the rest arm are in the only order that does not
  rotate ugen's temporaries (the other 23 do).

## sndUpdatePitch

- `if (t->portaTime != 0)` is what the ROM records: written
  `if (t->portaTime)` the same function homes t->noteAge in $v1 where the ROM
  has $a1 (71/75 against 75/75, nothing else changed; `> 0` is 74/75).
- `delta` in two statements: the ROM divides and multiplies into the one
  register ($f0) and keeps t->portaFrom in $f12. As one expression, or with
  the multiply in the sum below, both land elsewhere (52/75 and 56/75).

## sndBankInit

- `b`, a second pointer to the bank read only for the loop bound: the ROM
  keeps it apart from `bank` in its own register and stack slot ($t3 at 0x20
  against $a3 at the argument's home); with `bank` in the bound the frame is
  0x20 and the copies merge (6/115).
- `tune`: the tune entry is addressed once and used three times; the ROM
  keeps the address in one register across the store and the reload (43/115
  indexing bank->tunes[i] each time).
- The tune and key bytes are signed, converted as ints: the ROM has no
  unsigned fix-up here (40/115 with `f = v`).
- `addr`: one value for the test and the sum; the ROM adds into the register
  it tested (93/115 spelled as `->base +=`).

## sndRelocate

The tables are of different pointer types (tracks, waves, the bank's own
pointers), hence the void * parameter; indexing it through the local `t` is
also what keeps `base` in $a1 (indexing a u32 * parameter directly moves it
out: 0/40, 41 words).
