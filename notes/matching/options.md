# src/game/options.c: matching notes

The measurements and history that used to stand in src/game/options.c's comments, moved here verbatim by the 2026-12-10 refactor (step 2). Each section is headed by the function or definition it was written at; names are as of the move.

## File header (the carve)

```text
vram 0x80117020-0x80118B70 (0x1B50 bytes, 4 functions), -O2.

Carved out of the `main` blob (vram 0x8010C920-0x80139D70, 185 KB), which
had no translation unit at all. Method and oracles: notes/MAIN_CARVE.md.

rodata run 6: 0x80100840-0x80100A70. First literal 0x80100864 (= pair +
0x24), last one referenced from this text range 0x80100A64. Nothing
outside 0x80117020-0x80118B70 references into the run, and no function in
this object references outside it. Claimed in glover.yaml as
[0x80100840, 0x80100A6C): the pair is the `#ident` lines below, and the
one word of non-zero debris at 0x80100A6C is an asm subsegment.

LOWER boundary 0x80117020 -- FILL, the "cspbrk._" words described as records.c's upper seam.

UPPER boundary 0x80118B70 -- FILL. jr $ra at 0x80118B60, delay slot 0x80118B64, then two words at
0x80118B68 reading "tcstok._" -- _tcstok.

Run 6 is referenced by 116 distinct literals from this text range and by
nothing outside it. Corroborating the seam from the rodata side: the 8 bytes
at 0x80100838, immediately before run 6's pair, read "char_tra" -- MSVC's
char_traits. The rodata inter-section padding is not zeroed any more than
the .text fill is; see notes/MAIN_CARVE.md for the same check on all 18
runs, and for why "pair - 0xC" must not be treated as a build stamp here.
/
```

## The #ident pair

```text
The head of this object's .rodata run: the unreferenced "$Revision:"
pair every source file in this ROM emits, as the two `#ident` lines it
came from (see src/game/menu.c). They have to stay ahead of
everything in this file that emits rodata.
```

## optionsUpdate

```text
The sound options screen's per-frame draw and input.

ASSEMBLER RULE: byte-exact only with tools/fixup_asm.py's pass 0c (the pad
behind an emptied `bc1fl` slot).  At the four selected-slider alphas cc1
writes `bc1fl / mul.s (annulled slot) / j / mul.s (slot)` and the ROM has
`mul / bc1fl / nop / nop / mul / j / nop`; without the rule the function is
one `nop` short at each of 0x80117A54, 0x80117C14, 0x80117DD8 and
0x801180C8 (1317 instructions for 1321).

What the ROM decided:
 - FADE is one expression written out at each use: 255 at full, and
   (110 - x) * 255 / 110 clamped at 0 once x is under 111 (the first test
   is against 111, the value against 110; both are the ROM's). Multiplied
   by the pulse it is `k * (c ? a : b)`, the product in each arm, which is
   where the four bc1fl sites come from.
 - the sliders' loop has a counter of its own (`j`, in $a2: no call in the
   loop); the actor loop's is `i` ($s0).
 - `sOptionsNote.unk0C` is set before `sOptionsHorn.unk0C`: the ROM anchors
   gFgSwingAmp's addresses on [2], the first one the block meets
   (la at 0x80117528, [1] and [0] at -4 and -8 off it in the loop).
 - the stick's step is narrowed to s16 before it is added (sll/sra 16 at
   0x80117458).
 - only slider 1 clicks (sndStartSound with a five-frame gap); case 0 has
   no such block in the ROM.
 - `state->cur >= 2` is a signed test (slti at 0x801184B4), as the
   switch in difficultyUpdate is.
 - no local buffer here: the frame's 8 bytes at 0x30($sp) are reload's
   (built without one the frame is the ROM's 0x70).
```
