# `drawbitmap` (`src/sp/sprite.c`, 0x801CC118) — decode, no candidate yet

1194 instructions. **References no rodata at all**, so it raises none of the
ownership questions `spDraw` does. Everything below is read off
`asm/nonmatchings/sp/sprite/drawbitmap.s`; where a thing was *proved* by
compiling a probe rather than merely observed, it says so.

**Score anything for this function with the SDK assembler mode** or the numbers
are meaningless — this TU is `as -march=mips2 -G 0` plus `fixup_asm --sdk`:

    SEGSCORE=1 SDK=1 AS_OPT=-O2 bash tools/try_match.sh cand.c func_801CC118 '-O2 -G0'

(try_match.sh takes the vram out of the symbol name, so it has to be passed
the func_ spelling even though the function is now called drawbitmap.)

## Two corrections to the previous version of this note

1. **The middle is NOT "eight nearly-identical command runs".** There are
   nine runs, not eight, and they are not interchangeable. `bmsiz == 2` splits
   a *third* time, on `bm->LUToffset`, and the non-zero arm is a **loop**
   (back edge `beqz $v0, .L801CCA90` at 0x801CCBD8) that emits one
   SETTIMG/SETTILE/LOADSYNC/LOADBLOCK/LOADSYNC group per horizontal strip,
   walking a DRAM pointer and a TMEM address forward each pass. Any plan that
   budgets "write one run and replicate" will be wrong by that loop, which is
   ~90 instructions and the single hardest part of the function.
2. **The `div` at 0x801CC504 is not only the assembler's macro.** The macro
   expansion (the explicit divide-by-zero and overflow checks) is indeed
   fixup_asm's and must not be spelled — but the *divide itself* is real and
   is `CALC_DXT`: see "The dxt divide" below.

## Signature — confirmed from both ends

    static void drawbitmap(Gfx **glistp, Sprite *sp, Bitmap *bm,
                           s32 ulx, s32 uly, s32 lrx, s32 lry,
                           s32 s, s32 t, s32 dsdx, s32 dtdy);

Eleven arguments: the display-list pointer, the sprite, the bitmap, the
upper-left and lower-right screen corners, the texture coordinates at the
upper-left corner, and the s/t per-pixel steps. `$a0`-`$a3` carry
`glistp, sp, bm, ulx`; the rest arrive at `0x88/0x8C/0x90/0x94/0x98/0x9C/0xA0
($sp)` off a 0x78 frame, i.e. the caller's `0x10..0x28`, which is exactly what
`spDraw` stores there. `static` because `spDraw` is its only caller anywhere
in the ROM and it is the one function in the object outside the `sp*`
interface.

Parameter homes: `$t5 = sp`, `$t8 = bm`, `$t0 = *glistp` (the working
display-list pointer, **not** address-taken here — contrast `spDraw`, where it
is — so every `dl++` is register arithmetic and only the final
`sw $t0, 0x0($s2)` at 0x801CD390 writes it back). Two values are hoisted to
registers for the whole body: `$t2 = bm->width_img` (`lh 0x2`) and
`$t6 = sp->bmHreal` (`lh 0x2E`).

## The 16-byte scratch local is a bit-field struct, and this is its layout

`$s0 = $sp` (`addu $s0, $sp, $zero` at 0x801CC17C) and every reference to the
first sixteen bytes of the frame goes through `$s0`. It is not four scalars —
it is one struct whose first eight bytes are bit-fields. **Proved**, not
inferred: compile

```c
typedef struct {
    u32 cmd:8;   u32 xh:12;  u32 yh:12;     /* w0 */
    u32 pad:5;   u32 tile:3; u32 xl:12; u32 yl:12;   /* w1 */
    u16 s, t;    u16 dsdx, dtdy;            /* +0x08 .. +0x0F */
} <rect>;
```

and assign `cmd = 0xE4; s; t; tile = 0; xl; xh; yl; yh` in that order with
`cc1-sn0001 -O2 -G0`. The output is the ROM's 0x801CD21C-0x801CD2B0
instruction for instruction, including all four of the awkward details:

| ROM | what it is |
|---|---|
| `sb 0xE4, 0x0($s0)` | an 8-bit field on a byte boundary becomes a `sb`, not a read-modify-write |
| `lw 0x4 / and 0xF8FFFFFF / and 0xFF000FFF / or (xl<<12) / sw 0x4` | **two** consecutive bit-field writes (`tile = 0` then `xl = ...`) that gcc merges into ONE read-modify-write with two ands |
| `and 0xFF000FFF` then `and 0xFFFFF000` on alternating words | each field write is its own RMW, so w1 and w0 are reloaded after each store — which is why the four coordinate writes interleave 1,0,1,0 instead of grouping |
| `and $2, 0x00FFF000` in the emit | reading `xh` back and shifting it left 12 folds to a single mask |

The field order `tile, xl, xh, yl, yh` — x pair then y pair — is what produces
the ROM's interleaving, and it is the only order tried that does.

The four `u16`s at +0x08 are written with `sh` and read back with `lhu` for the
two RDPHALF payloads.

## The emit tail, 0x801CD21C-0x801CD390

Once the rectangle is assembled, five things happen and nothing else:

```
rect.cmd = 0xE4; rect.s = (u16)s; rect.t = (u16)t;
rect.tile = 0; rect.xl = ulx4; rect.xh = lrx4; rect.yl = uly4; rect.yh = lry4;
rect.dsdx = ((sp->attr & 0x20) && sp->bmfmt != 1) ? (u16)(dsdx << 2) : (u16)dsdx;
rect.dtdy = (u16)dtdy;
SPCMD(dl++, 0xE4000000 | (rect.xh << 12) | rect.yh,
            (rect.tile << 24) | (rect.xl << 12) | rect.yl);
SPCMD(dl++, 0xB4000000, (rect.s << 16) | rect.t);       /* RDPHALF_1 */
SPCMD(dl++, 0xB3000000, (rect.dsdx << 16) | rect.dtdy); /* RDPHALF_2 */
SPCMD(dl++, 0xE7000000, 0);                             /* pipe sync */
*glistp = dl;
```

Two things to note. The `dsdx` choice reads the argument **narrowed**:
`lhu 0x9E($sp)` is the low halfword of the `s32` at `0x9C`, so the else arm is
`(u16)dsdx` and not a 32-bit value; same for `dtdy` at `0xA2`. And the
`0xE4000000 | ...` re-derives w0 from the struct's own fields rather than
reusing the word, which is why the emit has the `and 0x00FFF000` / `andi 0xFFF`
/ `or` triple instead of a plain `lw`/`sw`.

## Frame

No outgoing-argument area — this function calls nothing — so locals start at
`0x00($sp)`.

| offset | what |
|---|---|
| `0x00-0x0F` | the rect struct above, addressed through `$s0` |
| `0x14` | saved `glistp` |
| `0x1C`, `0x24` | the clamp-adjusted `s` and `t`, read back narrowed as `lhu 0x1E` / `lhu 0x26` — 32-bit locals, **not** `u16` (the same idiom as the audio libraries) |
| `0x2C`, `0x34`, `0x3C`, `0x44` | `ulx4`, `uly4`, `lrx4`, `lry4`: each screen coordinate scaled by 4 and clipped |
| `0x4C` | one spill, written at 0x801CCA80 and read at 0x801CCB14 — inside the strip loop, and it is a whole SETTILE w1 held across the loop |
| `0x50-0x70` | `$s0-$s7`, `$fp` |

## Control flow, complete

```
0x801CC118  prologue; $t2 = bm->width_img, $t6 = sp->bmHreal
0x801CC164  clip reject, four tests, each straight to the bare epilogue:
              ulx < scissor_xmax && uly < scissor_ymax
              && lrx >= scissor_xmin && lry >= scissor_ymin
0x801CC1BC  left clamp   -> merge func_801CC204, stores s at 0x1C, ulx4 at 0x2C
0x801CC208  top clamp    -> merge func_801CC25C, stores t at 0x24, uly4 at 0x34
0x801CC260  right clamp  -> merge func_801CC284, stores lrx4 at 0x3C
0x801CC284  bottom clamp -> merge func_801CC2A8, stores lry4 at 0x44
0x801CC2A8  $fp = 2; $s4 = $s5 = $s6 = $s7 = 0   (see "four dead zeroes")
0x801CC2B4  if (bm->buf == prev_bmbuf) goto .L801CD21C   -- skip the whole load
0x801CC2CC  switch (sp->bmsiz)  -- a comparison tree, NOT a jump table, so no
            rodata: beq 1 / slti 2 / beq $fp(=2) / beq 3, default to
            func_801CD210
  case 0  .L801CC30C   if (attr & 0x200) ... -> func_801CD1F8
                       else               ... -> func_801CD1D0
  case 1  .L801CC5A4   same two arms
  case 2  .L801CC834   if (sp->bmfmt == 1) {
                         if (attr & 0x200)      ... -> func_801CD024
                         else if (bm->LUToffset) THE STRIP LOOP -> func_801CD1D0
                         else                   ... -> func_801CD1D0
                       } else .L801CCD7C { two arms }
  case 3  .L801CCF38   ... func_801CCF98 / func_801CD024 / func_801CD078 /
                       func_801CD174
0x801CD174  shared tail: pipe sync, then the render SETTILE for siz 3
0x801CD1D0  shared tail: finish the render SETTILE w0 with (bmfmt & 7) << 21
0x801CD1F8  shared tail: SETTILESIZE, w1 = ((width_img-1)*4 & 0xFFF) << 12
                                          | ((bmHreal-1)*4 & 0xFFF)
0x801CD210  prev_bmbuf = bm->buf
0x801CD21C  assemble the rect (above)
0x801CD2E8  emit the four commands and write *glistp back
0x801CD394  bare epilogue -- the clip-reject target, restores and returns
```

## Four dead zeroes, and two registers holding the constant 2

This is the most distinctive thing in the function and the best lever on it.

`$s4`, `$s5`, `$s6` and `$s7` are each written **once**, with zero, at
0x801CC2AC-0x801CC2C8, and **never read anywhere in the 1194 instructions**.
Four callee-saved registers, saved and restored in the prologue and epilogue,
carrying a value nothing consumes. Verified by grepping each register over the
whole listing: three references each, the prologue `sw`, the `addu $x, $zero,
$zero`, and the epilogue `lw`.

At the same time `$fp` is loaded with the constant 2 at 0x801CC2A8 and is read
at **six** sites, always as `sll $v1, $fp, 8`, and a second register is loaded
with 2 immediately before each of those and read as `sll $v0, $s2, 18`. Those
two shifts build `0x00080200`, which is `cmt = 2` and `cms = 2` — clamp on both
axes — in a SETTILE w1. The *same* constant `0x00080200` is built by a plain
`lui`/`ori` pair at 0x801CC3C4, and the neighbouring `0x07080200` folds
completely. So the ROM folds this field set at some call sites and not at
others.

### The obvious spelling is RULED OUT, by probe

The natural reading is that the original passes the tile parameters as plain
`s32` locals — `masks`, `maskt`, `shifts`, `shiftt` initialised to 0 and
`cms`, `cmt` initialised to 2 — so that `_SHIFTL(0, n, w)` folds to nothing at
every site and leaves four initialisations with no consumer. **That was
compiled and it does not do it.** Six `s32` locals threaded through a
three-armed `_SHIFTL`-built SETTILE under `cc1-sn0001 -O2 -G0` give:

- **no** dead zero initialisations at all — cse propagates the zeros into
  every arm, the `or` terms vanish, and the four sets are deleted;
- `cms`/`cmt` folded into `li 0x00080000 / ori 0x0200` in each arm, i.e.
  exactly the `lui`/`ori` form the ROM uses at 0x801CC3C4 and **not** the
  `addiu 2` / `sll 18` / `sll 8` / `or` form it uses at the other six sites.

So plain `s32` locals are the wrong spelling in both halves. Something about
the original blocks the fold at six of the seven sites while still letting gcc
materialise the value 2 into a register.

The live hypothesis, and it has a precedent in this tree: a **narrow-typed**
local. `alFxPull` in `src/libaudio/reverb.c` has the identical signature at
0x801CA7D8 — `addiu $t3, $zero, 0x800` followed by a shift pair, for a value
gcc demonstrably knows — and there the cause was an `s16` local whose width
conversion combine had already rewritten into shifts, after which nothing
re-folded the constant. `Sprite.bmfmt` and `Sprite.bmsiz` are both `u8`, so
narrow tile parameters would be in keeping with the rest of the struct.

Settle this before writing any command run: it decides four callee-saved
registers and therefore the whole allocation, and no amount of work on the
runs will recover those four instructions.

## The dxt divide

Every LOADBLOCK arm computes, with the same shape every time:

```
words = <bytes per line> >> 3;            /* 64-bit words of one texel row */
dxt   = words > 0 ? (2047 + words) / words : 2048;
dxt  &= 0xFFF;
```

`(2047 + words) / words` is `ceil(2048 / words)`, i.e. the SDK's `CALC_DXT`.
The `words <= 0` arm yields `2048 & 0xFFF == 0x800`. The divide is a real
divide in the source; only the surrounding divide-by-zero and overflow checks
are the assembler's macro, and `fixup_asm` already reproduces those.

The per-case shift of `width_img` before the `>> 3` is the texel size, and it
differs per arm:

| arm | bytes per line | LOADBLOCK texel count |
|---|---|---|
| `bmsiz == 0` (4b) | `width_img >> 1` | `((width_img*bmHreal + 3) >> 2) - 1` |
| `bmsiz == 1` (8b) | `width_img` | `((width_img*bmHreal + 1) >> 1) - 1` |
| `bmsiz == 2`, `bmfmt == 1` | `width_img` | `(width_img*bmHreal) - 1` |
| render SETTILE at 0x801CD1B8 | `width_img << 1` | — |

Every count is clamped with `slti 0x800` / `addiu 0x7FF`, i.e.
`if (n >= 0x800) n = 0x7FF`, and then masked to 12 bits by the macro.

## Where the work is

- The clip/clamp prologue (0x801CC118-0x801CC2A8, ~100 instructions) and the
  emit tail (0x801CD21C-0x801CD390, ~95 instructions) are both fully decoded
  above and should go straight in. Together they are a sixth of the function
  and they are the parts every path shares.
- The four dead zeroes decide the register allocation. Settle them before
  writing any command run.
- The eight straight-line command runs are mechanical once one is right; they
  differ only in the texel-size shifts in the table above and in which of
  `bm`'s fields feed the tile parameters.
- The strip loop in `bmsiz == 2` / `bmfmt == 1` / `LUToffset != 0`
  (0x801CCA64-0x801CCBDC) is the one genuinely hard region. It carries a
  DRAM pointer in `$s3`, a TMEM address, a strip counter in `$t3`, a second
  counter in `$t4` stepping by 2, and a whole precomputed SETTILE w1 spilled
  at `0x4C($sp)`; its bound is `(bmHreal - (bmHreal >> 31)) >> 1`, i.e.
  `bmHreal / 2` written as a signed divide by two.
