# `drawbitmap` (`src/sp/sprite.c`) — decoded skeleton, no candidate yet

1194 instructions, vram 0x801CC118-0x801CD3BC. **References no rodata at all**,
so it raises none of the ownership questions `spDraw` does. What follows
is read off `asm/nonmatchings/sp/sprite/drawbitmap.s`; nothing here is guessed.

**Score anything for this function with the SDK assembler mode** or the numbers
are meaningless — this TU is `as -march=mips2 -G 0` plus `fixup_asm --sdk`:

    SEGSCORE=1 SDK=1 AS_OPT=-O2 bash tools/try_match.sh cand.c func_801CC118 '-O2 -G0'

(try_match.sh takes the vram out of the symbol name, so it has to be passed
the func_ spelling even though the function is now called drawbitmap.)

## Signature — confirmed from both ends

    static void drawbitmap(Gfx **glp, Sprite *s, Bitmap *b,
                           s32 x, s32 y, s32 xx, s32 yy,
                           s32 fs, s32 ft, s32 sx, s32 sy);

(the argument roles read off the ROM are: the display-list pointer, the
sprite, the bitmap, the upper-left and lower-right screen corners, the
texture coordinates at the upper-left corner, and the s/t per-pixel steps.
`static` because spDraw is its only caller anywhere in the ROM and it is the
one function in the object outside the sp* interface.)

Eleven arguments. `$a0`-`$a3` are `glistp, sp, bm, ulx`; the rest arrive at
`0x88/0x8C/0x90/0x94/0x98/0x9C/0xA0($sp)` with a 0x78 frame, i.e. the caller's
`0x10..0x28`, which is exactly what `spDraw` stores there. The parameter
copies at the top are `$t5 = sp` and `$t8 = bm`; `$t0 = *glistp` is the working
display-list pointer and is **not** address-taken here (contrast
`spDraw`, where it is), so every `dl++` is register arithmetic and only
the final `sw $t0,0x0($s2)` at 0x801CD390 writes it back.

## Frame

No outgoing-argument area — this function calls nothing — so locals start at
`0x00($sp)`.

| offset | what |
|---|---|
| `0x00-0x0F` | a 16-byte BLK local: the texture-rectangle command assembled in place. `$s0` holds its address (`addu $s0,$sp,$zero` at 0x801CC17C) and every reference goes through `$s0`. Words 0/4 are the `0xE4` command, halfwords 8/A and C/E become the `0xB4` and `0xB3` (RDPHALF) payloads at 0x801CD340-0x801CD378. |
| `0x14` | saved `glistp` |
| `0x1C`, `0x24` | the adjusted `s` and `t`, read back narrowed as `lhu 0x1E`/`lhu 0x26` — 32-bit locals, **not** `u16` (same idiom as the audio libraries) |
| `0x2C`, `0x34`, `0x3C`, `0x44` | `ulx`, `uly`, `lrx`, `lry` scaled by 4 and clipped |
| `0x4C` | one more scalar, read once at 0x801CCB14 |
| `0x50-0x70` | `$s0-$s7`, `$fp` |

## Control flow

1. **Clip reject.** Four `slt` against `D_802AD620/624/628/62C` (right, bottom,
   left, top, the same four scalars `func_801CD3C0` resets), each branching to
   the bare epilogue at `.L801CD394`. Polarity, read off the ROM:
   `ulx < right && uly < bottom && !(lrx < left) && !(lry < top)`.
2. **Left/top clamp with texture-coordinate compensation.** If `ulx < left`,
   `s` is advanced by `(left - ulx) * dsdx >> 5` and `ulx` becomes `left`;
   same for `uly`/`top`/`dtdy`. Both arms share a tail via `j` — cross-jumping,
   not something the source spells. The `*4` of each coordinate is stored to
   `0x2C`/`0x34` inside the arms.
3. **Right/bottom clamp**, `bnel`-guarded, into `0x3C`/`0x44`.
4. **`if (bm->buf == D_801F46E0) goto <emit>;`** at 0x801CC2C4 — `D_801F46E0`
   caches the last bitmap loaded into TMEM, so a repeat skips the whole load.
   `spDraw` clears it on entry, which is why the file header describes
   it that way.
5. **`switch (sp->bmsiz)`** (field `0x31`) with cases 0, 1, 2, 3 — the
   `G_IM_SIZ_4b/8b/16b/32b` values. cc1 built it as a comparison tree, not a
   jump table (`beq 1` / `slti 2` / `beq $fp(=2)` / `beq 3`), so **no jump
   table lands in .rodata** and the switch does not force rodata ownership.
   Default falls to the emit block at `func_801CD210`.
6. Each case splits again on **`sp->attr & 0x200`** and emits one of two fixed
   command runs: `gDPSetTextureImage` (`0xFD..`), `gDPSetTile` (`0xF5..`),
   `gDPLoadSync` (`0xE6`), `gDPLoadBlock`/`gDPLoadTile` (`0xF3`/`0xF4`),
   `gDPPipeSync` (`0xE7`), a second `gDPSetTile`, `gDPSetTileSize` (`0xF2`).
   The `0x200` arm is the "load the whole image" path (it uses `bm->buf` and
   `bm->width_img`); the other is the per-tile path.
   Every one of these takes `sp->bmfmt` as `(fmt & 7) << 21`.
7. **Emit.** The 16-byte local is masked and OR'd into the `0xE4` texture
   rectangle, then `0xB4` and `0xB3` carry the four halfwords, then `0xE7`
   pipe sync, then `*glistp = dl`.

## Things already established that carry over from `spDraw`

* `Sprite` and `Bitmap` layouts are in `notes/nearmiss/spDraw_652of813.c`
  and were confirmed field by field against this function too
  (`bm->width` 0x00, `width_img` 0x02, `s` 0x04, `t` 0x06, `buf` 0x08,
  `actualHeight` 0x0C).
* `sp->attr` bit `0x20` and `sp->bmfmt == 1` gate the `dsdx << 2` versus
  `dtdy`-from-stack choice at 0x801CD2B4, the same pair that appears five times
  in `spDraw`.
* The `div` at 0x801CC504 is the assembler's macro expansion (explicit
  divide-by-zero and overflow checks), which `fixup_asm` already reproduces —
  do not try to spell it.

## Where the work is

The clip/clamp prologue (0x801CC118-0x801CC2C8, ~110 instructions) and the
emit tail (0x801CD210-0x801CD390, ~100 instructions) are ordinary and should
go quickly. The middle ~980 instructions are eight nearly-identical command
runs; they differ only in constants and in which of `bm`'s fields feed the
tile parameters, so the leverage is in writing **one** run correctly, checking
it against the ROM, and then replicating.
