# The three IDO-compiled audio objects

`src/code_801BF800.c` (sequencer), `src/code_801C2C10.c` (audio manager),
`src/code_801C3710.c` (synth/FX construction): vram [0x801BF800, 0x801C4030).
Why they are IDO's and not cc1's is in `notes/FUNCTION_REGIONS.md`
("main1f2"). The owner ruled on 2026-12-09 that IDO goes into the build for
these three files only.

## Compiler version and flags

**IDO 7.1, `-O2 -mips2 -G 0`**, plus the usual `-non_shared -Xcpluscomm
-Wab,-r4300_mul`. Measured by compiling small leaf functions of
`code_801BF800` with both vendored compilers and every candidate flag set
and comparing each word with the ROM (relocated words compared on opcode /
upper half only):

| flags | `func_801BF800` | `func_801BF824` | `func_801BF85C` | `func_801BFF40` | `func_801BFF9C` |
|---|---|---|---|---|---|
| ROM (words) | 9 | 14 | 9 | 8 | 8 |
| 7.1 -O2 -mips2 | **9/9** | **14/14** | **9/9** | **8/8** | **8/8** |
| 7.1 -O2 -mips1 | 9/9 | 14/14 | 5/10 | 4/9 | 8/8 |
| 7.1 -O1 -mips2 | 9/9 | 0/19 | 2/10 | 8/8 | 8/8 |
| 7.1 -O2 -g3 -mips2 | 1/10 | 9/15 | 2/10 | 6/9 | 6/9 |
| 7.1 -O3 -mips2 | 1/10 | 9/15 | 2/10 | 6/9 | 6/9 |
| 5.3 -O2 -mips2 | 9/9 | 5/15 | 9/9 | 8/8 | 8/8 |
| 5.3 -O2 -mips1 | 9/9 | 5/15 | 5/10 | 4/9 | 8/8 |

* **7.1 against 5.3** is decided by `func_801BF824` (a two-byte
  variable-length number). Two different spellings of it are both 14/14 under
  7.1 and 4/15 and 5/15 under 5.3: 5.3 gives the masked byte its own
  temporary and comes out a word longer. Nothing else measured separates
  them.
* **-mips2**: -mips1 puts a load-delay `nop` behind every load whose result
  is used by the next instruction; the ROM has none.
* **-O2**: -O1 does not schedule; -O3 and -g3 both lose the `jr $ra` slot
  fill. (asm-processor does not support -O3 anyway.)
* **-G 0**: every global is `lui`-addressed, as in the rest of the ROM.
* `-Wab,-r4300_mul` and `-Xcpluscomm` changed no byte of any test, including
  integer, float and 64-bit multiplies; they are kept as the usual N64
  settings.

## Assembler: IDO's own

IDO's `cc` runs cfe -> uopt -> ugen -> as1, and **as1** is the pass that
schedules and fills delay slots. So the compiler is run all the way to an
object and its bytes are used as they are; `cc -S` + GNU as would lose as1's
scheduling and `tools/fixup_asm.py` (which emulates the *game's* assembler
for cc1 output) has nothing to do here.

A `GLOBAL_ASM` pragma in an IDO file is handled the standard way, by
asm-processor (`tools/asm-processor/`, vendored from
github.com/simonlindholm/asm-processor at f3b2f85, public domain): it
compiles a dummy function of the same size in the pragma's place and
overwrites it with the `.s` assembled by GNU as (`-march=vr4300 -G 0`), with
`tools/asm-processor/prelude.inc` (noreorder, noat, splat's macros) in front.
Not the project's `tools/asm_processor.py`, which splices cc1 assembly.

Measured with every function still `GLOBAL_ASM`: the three IDO-built
objects' `.text` is byte-identical to what the cc1 rule produced, plus the
padding below, and `make objcheck` against a baseline made from the parent
commit differs in exactly these three objects (section set only: IDO writes
`.options`/`.mdebug` and no empty `.data`/`.bss`, all of which the linker
script discards or ignores).

## Section padding

**IDO pads `.text` to a multiple of 16 bytes.** The three objects' `.text`
came out 0x3410, 0xB00 and 0x920 bytes for 0x3408, 0xAF8 and 0x914 of
functions, and the 8, 8 and 12 zero bytes are exactly the runs the ROM has
after each object's last `jr $ra` slot (the "pad_801C2C08", "pad_801C3708",
"pad_801C4024" segments of the earlier carve). Those segments are gone from
`glover.yaml`: the padding is the compiler's and belongs to the objects.

The data-section rules (.rodata, .data, .bss placement and padding) are
measured in the data section of this note when the data lands.

## Build rule

`Makefile`, "IDO": `IDO_TUS` lists the three files, a static pattern rule
builds them with `tools/asm-processor/build.py`, `IDO_CC := tools/ido/cc`
(the recomp binaries ignore `-B` and find their passes beside themselves).
Header dependencies come from `cc -M`; asm-processor writes `.asmproc.d` for
the included `.s` files. Nothing else in the build changed.

## Data: .rodata, .data, .bss

All three objects now define their own data; each range was checked against
every reference in the ROM (the objects' own code, and nothing else, reaches
each one except `D_802AB070`, read by code_801C2C10 and defined by
code_801BF800).

| object | .rodata | .data | .bss |
|---|---|---|---|
| code_801BF800 | 0x8010C170..0x8010C1F4, padded to 0x8010C200 | 0x801F40C0..0x801F416C (the 43 handlers), padded to 0x801F4170 | 0x802AB010..0x802AB084, padded to 0x802AB090 |
| code_801C2C10 | none | 0x801F4170..0x801F4188, padded to 0x801F4190 | 0x802AB090..0x802AD370 |
| code_801C3710 | 0x8010C200..0x8010C208, padded to 0x8010C210 | 0x801F4190..0x801F43A0 | 0x802AD370..0x802AD398, padded to 0x802AD3A0 |

Corrections to the ranges first written in `notes/FUNCTION_REGIONS.md`:
0x801F3E00..0x801F40C0 is **not** these objects' .data -- it is the audio
microcode's data segment (code_801C2C10 hands 0x801F3E00 to the RSP task as
`ucode_data`, next to the microcode text at 0x801BE9E0). 0x801F0000..
0x801F008C is not theirs either (it is code_80191120's table; corrected on
`main`). Nothing in these objects references 0x802B0000 and up.

IDO's placement rules, measured on test files with the build's flags and
then confirmed by the link (every variable is referenced from `.text`, so a
misplaced one changes code bytes):

* **Every section is padded to a multiple of 16** (.text, .rodata, .data,
  .bss alike). That accounts for every gap between the objects and between
  the last of them and the SDK's sections.
* **.rodata**: the literals IDO pools (doubles, and floats it cannot build
  with `lui`), in function order, one copy per use -- 2*pi appears twice,
  the exp2 coefficients twice (two branches of func_801C2314). No strings.
* **.data** in definition order; a function-local static comes after the
  file-scope definitions (func_801C3364's flag at 0x801F4184).
* **.bss** (with -G 0, no COMMON at all: IDO allocates uninitialised
  globals itself): declaration order, statics and globals interleaved, and
  **every struct or array aligned to 8**. The two holes, 0x802AB024 (before
  an ALHeap) and 0x802AD334 (before an OSMesgQueue), are that rule.

Not the game's rules (`notes/STITCH_FREE.md`): cc1's objects put commons in
.comm and need COMM_IN_ORDER; none of that applies here.

## Status (2026-12-10)

| object | functions in C | still GLOBAL_ASM |
|---|---|---|
| code_801BF800 | 93 of 93 | -- |
| code_801C2C10 | 7 of 7 | -- |
| code_801C3710 | 9 of 9 | -- (func_801C3758 landed on the owner's ruling) |

Near-misses and their diagnoses: `notes/history/nearmiss/ido_audio/`.

Things found on the way that the C relies on:

* IDO keeps statement order for stores only loosely: as1 schedules a store
  into a load's delay slot, and assignments written in reverse appear in
  forward order (func_801BF800's six clears are written last-first). Where a
  chain `a = b = x` stores b first, the ROM's store order picks the chain.
* The type of a local decides IDO's register reuse: `u32 done` (not s32) in
  func_801C3040 because an s32 1 is shared with OS_MESG_BLOCK's; `u32 i` in
  func_801C2C10 because the loop test is `beqz` on numBuffers - 1; `u8 v`
  in the variable-length readers.
* Unsigned u8 -> float conversions carry IDO's 2^32 fix-up (`bgez` +
  0x4F800000); a conversion without it was an int expression in the source.
* **`if (x != 0)` and `if (x)` are not the same code.** Both compile to the
  same `beq`, but uopt colours differently: in func_801C1C1C the explicit
  form moves t->unk0A6 from $v1 to $a1 and changes nothing else (75/75
  against 71/75; `> 0` gives 74/75). Reproduced on a five-line test
  (`if (t->b) { if (t->b >= t->h) ... }`: the cse of t->h is $v1 with the
  bare test, $a1 with `!= 0`). A spurious $v1/$a1 swap is worth this try.

* **IDO's as1 schedules only within a source line.** Two instructions from
  different lines keep their order; from one line, as1 may move a load ahead
  of an independent `move`. Measured: one function compiled twice, differing
  only in a line break between `i = 0;` and `tr = D_802AB040;`, swaps the two
  instructions. func_801C0B00, func_801C0C70 and func_801C0CD4 need the two
  on one line, and that is what the ROM records of the source's layout.
* **Two separate statements and a chained assignment are not the same
  code.** `a = b = x;` gives ugen a temporary in a $t register; two
  statements reading the same global give uopt a common subexpression in
  $v0. func_801C0300's `syn.maxVVoices`/`syn.maxPVoices` need the latter.
* **ugen's temporaries come from a queue, and their numbering records the
  order things were generated.** In func_801C15B8 the same instructions came
  out with every $t register after 0x23C renamed; the `cc -S` output (the
  ugen layer, before as1 schedules) showed the first five registers the ROM
  spends at the transpose (t6..t0) all belong to the base-pitch store, so
  that store was generated first, though as1 then interleaves the two. Two
  more such rotations were a value computed into a variable before the call
  that takes it (the FX mix) and the order of four stores. Read the `-S`
  output's register sequence against the ROM's before trying spellings.
