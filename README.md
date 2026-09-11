# Glover (USA) — matching decompilation

A byte-exact decompilation project for *Glover* (N64, USA rev 0).

The single invariant of this project: **the build must reproduce the original ROM
byte-for-byte.** Every change is validated against that invariant.

```
baserom.z64   sha1 270be17b3c8da9b88a7b99c2a545b0bce16837f4   8,388,608 bytes
              cart NGVE   entry 0x80100000   libultra 1444
```

## The ROM is not part of this repository

`baserom.z64` is deliberately in `.gitignore`, along with `asm/` and `assets/`,
because everything in those directories is derived from the copyrighted game
image. You supply your own dump. Nothing here redistributes the game.

## Layout discovered

| ROM range           | VRAM                    | Contents                           |
|---------------------|-------------------------|------------------------------------|
| `0x000000`–`0x000040` | —                     | cartridge header                   |
| `0x000040`–`0x001000` | `0xA4000040`          | IPL3 boot code                     |
| `0x001000`–`0x0F6680` | `0x80100000`          | main segment: `.text/.rodata/.data`|
| —                     | `0x801F5680`–`0x802B0D10` | `.bss` (0xBB690, zeroed at boot) |
| `0x0F6680`–`0x800000` | —                     | assets / data                      |

The `.bss` bounds are not guessed — they are read directly out of the entry stub
at ROM `0x1000`, which zeroes exactly that range before calling `main`:

```
lui   $t0, 0x801F ; addiu $t0, $t0, 0x5680     # bss start
lui   $t1, 0x802B ; addiu $t1, $t1, 0x0D10     # bss end
```

## Compiler

**SN Systems 2.7.2.SN32.3.7 Build 0001** (compiled 19 Feb 1997), run under Wine.

This was established empirically, not guessed. Across the 26 functions matched so
far:

| Compiler | Result |
|---|---|
| IDO 7.1 / 5.3 | ruled out -- never emits a frame pointer, and allocates `$t6`-`$t9` where this ROM uses `$v0`/`$v1` |
| stock GCC 2.7.2.2 / 2.7.2.3 (built from source) | 23/24 |
| gcc2.7.2kmc (decompals build) | 23/24 -- byte-identical to stock |
| gcc2.8.1pm (Paper Mario build) | far worse; breaks functions that otherwise match |
| SN64-gcc 2.7.2-970404 (Linux recreation) | 0/24 -- completely different codegen |
| **SN Systems 2.7.2 Build 0001** | **24/24** |

Glover came from a UK studio, and SN Systems (Bristol) was the toolchain European
console developers used, so this fits the history. Note **build 0006 is not
equivalent to 0001** and matches strictly worse.

Alternatives are kept under `tools/` for comparison: `gcc272/` (stock, built from
source -- see its README for the four fixes needed to build a 1997 compiler with
modern GCC), `gcc272kmc/`, `gcc281pm/`, `sn64gcc/`. `tools/try_match.sh` honours a
`CC1` environment variable so any of them can be swapped in for a single test.

### Running a 1997 Windows compiler under Wine

`cc1n64.exe` resolves its temp directory from `TMPDIR` only. Wine does not pass
`TMPDIR` through to Windows processes -- it sets `TEMP`/`TMP`, which this build
ignores. It therefore falls back to `\` and builds a path like `\/ctaNNNNN`,
which Wine cannot resolve (it handles `\name` but not `\/name`).

The consequence is nasty: **every `-O` level above `-O0` fails silently.** The
compiler exits 0 having written only a `.file` directive and no code, which then
shifts the whole ROM. `tools/sn272/cc1-sn0001` fixes this by setting `TMPDIR` in
the Windows *registry* once per prefix.

### Optimisation levels are per file

The game was not built with one global `-O` level, and the assembler's level must
match the compiler's:

    cc1 -O0  ->  as -O1    unoptimised code: delay slots are unfilled in the ROM,
                           so branches must NOT be swapped. -O1 additionally drops
                           the mult/mflo hazard nops GNU as inserts but the period
                           assembler did not.
    cc1 -O2  ->  as -O2    optimised code leaves delay slots for the assembler to
                           fill, so branches must be swapped.

Getting this wrong is silent -- it changes a function's length and shifts the ROM.
It also hides: editing the Makefile does not invalidate existing objects, so a
stale correctly-built `.o` can keep the ROM matching until the next clean build.
**Run a clean build before trusting a green result.**

See `tools/MATCHING_GUIDE.md` for the C-level idioms that decide whether an
individual function matches.

## Workflow

```sh
nix-shell            # drops you in a shell with mips binutils + make
make split           # disassemble baserom.z64 -> asm/ + assets/   (once)
make                 # assemble + link -> build/glover.z64
make verify          # prove build/glover.z64 == baserom.z64
make progress        # how much is decompiled to C
```

### How matching stays guaranteed

The project starts from a state where the ROM already matches, and never leaves
it. Regions are classified progressively:

```
raw blob (.bin)  ->  disassembled (.s)  ->  decompiled (.c)
     ^ links verbatim      ^ reassembles       ^ must compile to
       so it matches         to same bytes       the same bytes
```

Anything not yet understood stays a raw blob that links in verbatim, so the ROM
matches from day one. Each promotion of a region to `.s` or `.c` is only accepted
if `make verify` still passes. There is never a "broken" period.

### What `make verify` does

`tools/verify.py` compares the built ROM to the base ROM and, on mismatch,
attributes every differing byte range back to the object and section that
produced it via the linker `.map`:

```
MISMATCH  build does not match baserom
    built sha1 a1b2...  base sha1 270b...

    2 differing range(s), 48 bytes total (0.0006% of ROM)

    [  0] rom 0x03ADE8-0x03AE18 (   48 B)  seg main+0x39DE8 vram 0x80139DE8  <- build/src/boot.c.o(.text)+0x0
          base  27 bd ff 98 af bf 00 64 ...
          built 27 bd ff 98 af bf 00 60 ...

    bytes wrong per object:
          48  build/src/boot.c.o
```

Exit status is 0 on match and 1 on mismatch, so it drops straight into CI or a
pre-commit hook.

## Matching constraints (do not break these)

Four settings are load-bearing. Each was found by `make verify` reporting a
mismatch, and changing any of them silently breaks the byte-exact build:

1. **`section_order: [".data", ".text", ".rodata"]`** — the main segment is
   physically data, then code, then data. splat's default script emits `.text`
   first, which reorders the ROM.

2. **`ld_align_section_vram_end: False` / `ld_align_segment_vram_end: False`** —
   splat otherwise emits `. = ALIGN(., 16)` at each section end. `.text` ends at
   `0x801D41CC`, so that pads 4 bytes and shifts everything after it.

3. **`as -no-pad-sections`** — without it the assembler rounds each section's
   *size* up to its alignment, adding 4 bytes to both `.text` and `.rodata`.

4. **`subalign: 1` plus the rodata split at `0xD51D0`** — the subtlest one.
   GNU `as` resolves `.align` **relative to the section start**, not the absolute
   address. `.rodata` begins at `0x801D41CC` (= 4 mod 8), so an `.align 3` before
   a `double` that is 8-aligned in the ROM lands 4 bytes off and `as` inserts
   padding. Splitting the first 4 bytes into their own section makes the main
   rodata section start at `0x801D41D0` (16-aligned), so section-relative and
   absolute alignment agree and those `.align` directives become no-ops.

## Status

Run `make progress` for live numbers. As of the last session:

```
decompiled (C)    45,268 B   0.54%   ~60 functions
disassembled     959,980 B  11.44%
raw assets     7,383,360 B  88.02%   (textures/audio/levels; stays binary in any decomp)
```

The asset region is not decompilation work -- it is data that links verbatim in
any matching decomp. The real target is the ~818 KB of `.text`, so C coverage
against *code* is several times the headline figure.

Fully decompiled: `code_80145680` (the font/text subsystem, 24/24 functions).
In progress: `code_80139D70` (boot chain, main loop, per-frame tick) and
`code_8014F400` (level/model loading and mesh rendering).

### Known blockers

Five functions match byte-for-byte but cannot be integrated yet. Each contains a
`switch` whose jump table gcc emits into `.rodata`, and the ROM interleaves those
tables with the string constants from the same functions -- one translation
unit's read-only data in source order. Since an object's `.rodata` is a single
contiguous block, placing the tables means emitting the strings inline too.

That part is solved and proven: with the strings inlined and `-G0` set, the C
emits the block byte-exact (verified 51/51 words, including both tables and the
interleaved literals). What remains is that splat orders `.rodata` entries by
subsegment declaration, and the trailing asm data lands after the C object's
contribution instead of immediately following it -- which shifts the ROM.

The fix is a linker-script ordering change, not a compiler-output change. The
script is a build input, so correcting it (by configuration, or by maintaining
the file directly) does not add to the post-processing layer.
