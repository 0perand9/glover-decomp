# Stitch-free: one game file that defines its own globals

The question (project owner):

> once it's basically all C, we can piece together the original ordering of
> everything so that the compiler spits out a byte-for-byte copy (besides
> literal randomness)

The experiment: make that true for the globals of ONE complete file,
`src/code_80133E60.c`, prove that no address in it is held by hand, and
write down how. Before this, no game `.c` defined a variable.

## The answer

**Yes, but.** The file now defines every global it owns (20 in `.data`, 14 in
`.bss`), its neighbours' blobs are cut around it, the ROM is byte-identical
from a clean split, and when 16 bytes are pushed in at the head of its
`.data` and of its `.bss`, all 34 symbols move and all 667 references to
them follow, from C, from assembly functions and (there are none) from the
blobs. The "but" is four things, in order of weight:

1. **GNU ld cannot lay out an object's uninitialised globals the way the
   original link did.** The ROM has them as one list in the compiler's
   order; ld sorts commons by alignment and breaks ties by hash. The build
   reproduces the ROM by having the assembler allocate them (`.comm`
   rewritten to `.globl` + `.lcomm`, one Makefile line, per object). That is
   toolchain emulation of the same kind as `fixup_asm.py`, not a pin, but it
   is not "the compiler spits it out" either.
2. **The order of a file's `.bss` is the order its variables are first
   DECLARED, headers included.** A shared header that declares one of them
   `extern` ahead of the definitions moves it to the front (measured). So
   the original ordering is recoverable only together with a rule for the
   headers; see "What a header may and may not do".
3. **A definition does not unpin a name.** splat writes
   `D_801EC749 = 0x801EC749;` into a file the link reads for every reference
   to an address in `.data` that is not a multiple of four, and a linker
   script assignment silently overrides an object's definition. Two of this
   object's variables were still at fixed numbers after they were defined,
   with a green verify. Project-wide there are 136 such names in `.data`, and
   971 function labels the same way.
4. **Boundaries are inferred.** Which file a variable was defined in is not
   in the ROM. Three of this object's four boundaries rest on "who
   references it" plus alignment; one (the upper `.data` boundary) is not
   settled and the smaller claim was made.

Commits, each verified `OK  build matches baserom byte-for-byte` from a clean
split:

| commit | what |
|---|---|
| 7eeb229 | `notes/code_80133E60_GLOBALS.md`: the extents and their evidence |
| 85d1b22 | `.data` defined (43.42%) |
| 0ff93dd | `.bss` defined |
| 1d6f89c | the four generated pins removed; the shift test and its tools |
| 3c44bd6 | the `$Revision` pair as two `#ident` lines; no pragma left (43.48%) |
| 9dd5bee | this note, `census.py`, the map extract |

Coverage moved 43.41% -> 43.42% with the `.data` (96 bytes) and -> 43.48%
with the pragma: `tools/progress.py` had been charging the whole 0x25C-byte
rodata run to that one pragma (it sizes a pragma'd symbol by the distance to
the next symbol in the map, and a C object's pool has none).

## The recipe, for the next complete file

Tools are in `notes/stitchfree/`. Everything runs inside the project's
nix-shell, from the checkout.

**0. A verified build, then the reference table.**

    python3 notes/stitchfree/xref.py dump /scratch/xref.tsv
    python3 notes/stitchfree/xref.py into 0x801EC740 0x801EC7A0 /scratch/xref.tsv

`xref.py` resolves every relocation of every object (C objects, which
include the functions still in assembly, and the blobs) to its final
address, with the function it sits in. `asmranges.py` + `kinds.py` say
whether a site is in C, in a pragma'd `.s` or in a blob.

**1. The extents.** List the addresses only your object references; they
form a run in `.data` and one in `.bss`, in link order between the runs of
the objects below and above. For each end decide: is the next address
another object's by the same test, is the gap exactly the distance to a
multiple of 16 with nothing referencing it (the original link started each
object's section on a 16-byte boundary: three of six boundaries here show
that pad), and does the block's interior fit the layout rule below with no
slack. Write it down before changing anything
(`notes/code_80133E60_GLOBALS.md` is the form). Claim only what you define;
leave the pad bytes in the fillers. Check the ROM for raw words holding an
address in the range (every byte offset): they are references no relocation
shows.

Three things that will be in the range and are easy to miss:
- a word nothing references (`D_801EC790`; splat gives it no label, it rides
  behind its neighbour);
- a variable only OTHER files use (`D_801FAA18`);
- names for the inside of an array or struct (46 of them inside
  `D_801FAA90`).

**2. `.data` first.** It is the safer move: the compare checks every byte.
- In the `.c`, replace each `extern` with a definition and its initialiser,
  IN ADDRESS ORDER, in one block. Zero needs an explicit `= 0` (see the
  rules). An address is written as an address. Do not define what you
  cannot place: stop at the last variable that is yours.
- In `glover.yaml`, cut the blob: `[0xROM, .data, <object>]` and a `data`
  filler for the rest. The sibling is emitted at the object's text position
  and the filler is hoisted in front of the next sibling, so this works only
  if every object with text between the two blobs has an empty `.data`
  (today that is every game object, since none defines anything; it stops
  being free when two files that are not adjacent have both been done and
  one between them has not).
- Clean split, verify.

**3. `.bss`.**
- Definitions with no initialiser, in address order, in one block, each
  with its real size. Bytes nothing references but that lie inside the
  block are defined as bytes and marked unknown: the next variable's
  address depends on them.
- `glover.yaml`: `{ start: 0xF6680, type: .bss, vram: V, name: <object> }`
  and a `bss` filler behind it whose `vram` is the address the link will
  really give it.
- `Makefile`, for the object: `-G 0` in `ASFLAGS_C` and `COMM_IN_ORDER := 1`
  (both explained there and below).
- Every name other code uses for the INSIDE of one of your objects loses
  its definition (it was a label in the blob):
  - assembly functions: give the object its size in `symbol_addrs.txt`
    (`D_801FAA90 = 0x801FAA90; // size:0x7D0`) and splat writes
    `D_801FAA90 + 0x36` instead of `D_801FAAC6`;
  - C files that declare a member as a global of its own: you may not edit
    them, so `hardcoded_syms.txt` gets `D_801FAAC7 = D_801FAA90 + 0x037;`,
    an OFFSET from your definition, never a number. Each line is a debt of
    that file's and goes when the file spells the member access.
- Clean split, verify. The link's "undefined reference" list is the list of
  names you missed.

**4. Unpin.** `grep` your address range in `undefined_syms_auto.txt`,
`undefined_funcs_auto.txt`, `hardcoded_syms.txt` and `glover.ld` after the
split. Anything there of the form `NAME = 0x...;` overrides your definition.
For a name of your own, add `NAME = 0x...; // defined:True` to
`symbol_addrs.txt`; for the inside of an array, give the array its `size:`.
Split again and check the lines are gone.

**5. The shift test.**

    bash notes/stitchfree/shift_test.sh /scratch/shift

(edit the two anchors and the four extents at its top and in
`shiftcheck.py` for another file). It relinks with a 16-byte pad at the head
of each of the object's two sections and reports every symbol and every
reference that did not move as it should. Run it BEFORE step 4 as well, to
see the pins.

**6. The `$Revision` pair** (optional, independent): replace the pragma with
the two `#ident` lines and delete the `force_not_migration` entry.

## The rules (step 2 of the brief), measured

Probe files and their output are described here; the compiler is
`cc1-sn0001` at `-O0 -G0` (the lines it writes for data are identical at
`-O2`, measured on the same probe), then `tools/fixup_asm.py`, then GNU as
and ld as the Makefile runs them.

### What cc1 writes

| source | cc1 writes | where in its output |
|---|---|---|
| `int g = 1;` | `.globl g` / `.data` / `.align 2` / `g:` / `.word 1` | where the definition stands |
| `static int s = 2;` | the same without `.globl` | where it stands, between its neighbours |
| `int z = 0;`, `static int z = 0;`, `u8 b = 0;` | `.data`, `.word 0` / `.byte 0` | where it stands. **An explicit zero is `.data`, not `.bss`** |
| `const int c = 5;`, `static const` | `.rdata`, as above | where it stands |
| `char *p = "x";` | the string in `.rdata` (`$LC0`), `.word $LC0` in `.data` | where it stands |
| `int *q = &g;` | `.word g` | where it stands |
| `int u;` | `.comm u,4` | **at the end of the file**, in order of FIRST DECLARATION |
| `static int v;` | `.lcomm v,4` | at the end of the file, in the same list, same order |
| `static` inside a function, initialised | `.data` | just above the function |
| `static` inside a function, not initialised | `.lcomm` | just above the function, so AHEAD of every file-scope one |
| unused `static`, either kind | still emitted | |
| `#ident "..."` | `.rdata` / `.ascii "...\000"`, no label, no alignment | at the head |

Alignment in `.data` is cc1's own directive: `.align 1` for a 16-bit scalar,
`.align 2` for a 32-bit scalar, a float and ANY array (one of three bytes
included; a struct was not probed), `.align 3` for a double, none for a
byte. So the padding inside a
`.data` run is produced by the definitions and needs nothing from the
build.

"First declaration" is literal. With

    extern int e3; extern Q18 e1; extern u8 e2;
    Q18 e1; int n1; u8 e2; int e3;

the `.comm` lines come out `e3`, `e1`, `e2`, `n1` (this agrees with what
`notes/IO_REST_NOTES.md` measured on the SDK).

### What fixup_asm.py does with them

Nothing. On the probe every `.data`, `.rdata`, `.comm`, `.lcomm`, `.word`,
`.half`, `.byte`, `.align` and `.globl` line of the data comes through
unchanged. (Its `--pad-data16` appends a trailing `.align 4`; this object
does not need it, its run is a whole 0x60 and the pads on either side are
left in the fillers.)

### What GNU as and ld do with them

- `.data`: in order, as written. With the output section's `SUBALIGN(1)`
  the object's `.data` starts wherever the previous input ended.
- `.lcomm name,size`: allocated in the object's `.bss` in the order of the
  lines, aligned by size: 8 for 8 bytes or more, 4 for 4 or more, 2 for 2 or
  more. **Only with `-G 0` on the assembler**: at gas's default `-G 8` every
  `.lcomm` of 8 bytes or less goes to a separate `.sbss` and the list is no
  longer one list (measured: thirteen `.lcomm`s, two layouts).
- `.comm name,size`: not allocated by the assembler. The symbol is COMMON
  with alignment "power of two at or above the size, up to 16"; ld places
  the object's commons after its `.bss`, sorted by alignment
  (`--sort-common=ascending`), hash order inside one alignment.
- **gas with a `.comm` in the file and no `-G 0` assembles accesses to that
  symbol `$gp`-relative** if it is 8 bytes or less: one instruction for two.
  cc1 `-G0` only writes `lw $2,sym`; the addressing is the assembler's
  choice, and it was invisible while every global was an `extern` of
  unknown size. This object came out 0xC bytes short and the link said
  `relocation truncated to fit: R_MIPS_GPREL16 against D_801FAA1C`. Every
  game object that defines a small global will need `-G 0` in `ASFLAGS_C`.

### What the ROM does, in this object

**`.data`: definition order, static or not, with cc1's alignment.** The
0x60 bytes are reproduced by twenty definitions in address order and the
two internal pads are cc1's (`.align 2` before the mask array at
0x801EC74C and before the float at 0x801EC778). The compare checks every
byte.

**`.bss`: ONE list, in order, on the 2/4/8 ladder; not the rule measured for
the SDK.**

    4, 2, (2), 4, (4), 0x18, 0x10, 4, 4, 0x70, 0x7D0, 4, 4, 0x18, 0x18

- Every address is where the next variable lands after the one before with
  the ladder's alignment; there is no other slack anywhere in 0x8B8 bytes.
- It is not an alignment sort (the sizes are not monotone) and not the
  SDK's "power of two up to 16": the 0x18-byte queue `D_801FB268`, which
  three files use and which therefore cannot be `static`, sits at 8 mod 16.
  (`code_80132940`'s `D_801FA9B8`, which that file hands to the EEPROM
  calls as a 0x20-byte buffer, is at 8 mod 16 as well; not carved.)
- **It does not separate `static` from non-static.** The five variables that
  must be global because other files use them (`D_801FAA18`, `D_801FAA90`,
  `D_801FB260`, `D_801FB268`, `D_801FB280`) are interleaved with the nine
  only this file uses. So whatever assembled and linked the game's objects
  allocated `.comm` and `.lcomm` alike, in the order cc1 wrote them. No
  `static` can be recovered from the layout of this object. (With GNU tools
  the two kinds would be two runs, statics first.)
- The answer to "declaration order, the reverse, or the alignment sort":
  declaration order is the only one of the three the ROM allows, in the
  sense above; that the order of the ROM is the order of the SOURCE is cc1's
  behaviour, not something the ROM can confirm.
- Three variables at the head (0x801FA9E0, 0x801FA9E4, 0x801FA9E8) are each
  used by a single function, in function order. That is where
  function-local statics of func_8013407C and func_80135568 would land, and
  where three file-scope variables declared first would. Not decided; they
  are file-scope here.

**CORRECTION (2026-12-09, feat/data-low): the ladder is NOT gas's.** The
rule every placement measured since fits is "the largest power of two that
DIVIDES the size, at most 8". code_8012C5E0's `.bss` has separate 12-byte
Vec3fs at 4 mod 8 (0x801FA6B4, 0x801FA6CC), which gas's `.lcomm` cannot
produce: it 8-aligns anything of 8 bytes or more, so a 12-byte object goes
on 8. This object's sizes (4, 2, 0x18, 0x10, 0x20, 0x50, 0x7D0) are all
multiples of their alignment either way, so it could not tell the two rules
apart. The Makefile's COMM_IN_ORDER now writes each allocation out as
`.section .bss` / `.align k` / label / `.space` / `.previous`, with k from
the divisibility rule. All seven objects that used the old rewrite stay
byte-identical. The paragraph below is kept as it was written.

**The ladder is the assembler's `.lcomm` ladder**, which is why
`COMM_IN_ORDER` works: rewriting `.comm name,size` as `.globl name` +
`.lcomm name,size` gives the same global symbol, allocated in line order
with the ROM's alignment. With real commons the same fourteen definitions
came out as 0x8D0 bytes, `D_801FA9E4` first, the queues at 0 mod 16, and
6454 differing ranges (`notes/stitchfree/bss_as_ld_commons_FAILS.patch`).
The rewrite must stay off for the SDK's objects, whose commons follow the
other rule; the two sets of objects did not go through the same assembler,
which the Makefile already records for instructions.

### What a header may and may not do

Because the list is in first-declaration order, **an `extern` of one of a
file's uninitialised globals that the file sees before its definitions moves
that variable to the front of the file's `.bss`.** Measured on this file:
with `extern Pad190 D_801FAA90[]; extern u8 D_801FB268[];` placed where
`variables.h` is included, the list becomes `D_801FAA90`, `D_801FB268`,
`D_801FA9E0`, ... and nothing matches.

When this was measured `include/variables.h` declared none of this object's
fourteen, so it verified; it would not have if `D_801FAA90`, `D_801FAA18`,
`D_801FB260`, `D_801FB268` or `D_801FB280` had been added there on its own.
The header's owner has since chosen the first of the three ways out below
("all of a defining file's uninitialised globals, or none"; the rule is at
the top of `variables.h`, and `notes/reconcile/var.py check` and
`make objcheck` enforce it), and the header now declares all fourteen as one
run in address order. The three ways out were:
- the header declares ALL of a defining file's uninitialised globals, in
  address order (it is kept in address order already), private ones too;
- or the defining file puts its definitions above `#include "variables.h"`;
- or neither, and the header never declares a `.bss` global of a file that
  defines its own.

Initialised globals are not affected: `.data` follows the definition, and
`extern s32 D_801EC740;` in the header changes nothing.

## The shift test

`notes/stitchfree/shift_test.sh`; results in
`notes/stitchfree/shift_result_0ff93dd_pinned.txt` (after the two moves)
and `shift_result_unpinned.txt` (after step 4; run again on the tree at
9dd5bee, same numbers). The script leaves the shifted link in `build/`:
run `make verify` afterwards.

| | after defining (0ff93dd) | after unpinning (1d6f89c) |
|---|---|---|
| this object's 34 definitions that the link took from the object | 32, all moved (+16 `.data`, +32 `.bss`) | 34, all moved |
| this object's names given as an offset from its array (25) | all moved | all moved |
| this object's names given as a NUMBER | **4**: `D_801EC749` and `D_801EC772` (two of the 34, overridden), `D_801EC74E` and `D_801EC752` (elements 1 and 3 of the mask array, which no object names) | none |
| references to its globals | 667 | 667 |
| ... that followed | 655 | **667** |
| ... that did not | **12**: 7 to `D_801EC749` (in C: func_80133E60 x2, func_80135568, func_801320E8; in assembly: 0x80128C64 in code_8011C7F0, func_8012BEE0, func_8012C124), 5 to `D_801EC772` (func_80135568) | none |
| words of the image that changed and are not relocations | 0 | 0 |

**The list of references that did not follow, at the end: empty for this
object.** What was looked for and how:

- *Pins.* Found, four, as above. They came from
  `undefined_syms_auto.txt`: splat disassembles every function from the ROM,
  C or not, and its scan of a `.data` range makes symbols only on word
  boundaries, so a reference to 0x801EC749 is to it a symbol nobody
  defines. The two that were this object's own variables were being
  OVERRIDDEN: the object defined them at the right address and the script
  set them to the same number. Nothing warns.
- *A raw address word in a blob or in the assets.* None. The ROM was
  scanned at every byte offset for a value in either extent: 373 hits, of
  which 368 are the low half of a relocated `lui` running into the next
  opcode, one is word-aligned (ROM 0x5FABF4 = 0x801FB06F) and four are not
  (0x121F43, 0x45D48F, 0x53A12E, 0x56908F), all five inside the asset pack
  and none a multiple of anything this object has. Coincidences in texture
  and sound data.
- *An address formed by offset from some other symbol.* None: of the 667
  references, every one is formed from a symbol inside the extents, and no
  reference formed from one of this object's symbols lands outside them.
- *The 25 names in `hardcoded_syms.txt`* are offsets from `D_801FAA90` and
  moved with it. They are not pins, but they are stitching: each is another
  file's spelling of a member, kept linkable.

The same run shows what is pinned AROUND the object: 87 names above it in
`.data`/`.bss` are numbers, 81 of them used by relocations (75 from
`undefined_syms_auto.txt`, 6 from `hardcoded_syms.txt`), and the 538
references to those did not follow. They are other files' and were left
alone.

Where each of the 34 addresses comes from: `notes/stitchfree/map_extract.txt`
is the two blocks of `build/glover.map`, the object's `.data` and `.bss`
input sections with each symbol under them. No `NAME = number;` for any of
them is in `glover.ld`, `undefined_syms_auto.txt`,
`undefined_funcs_auto.txt` or `hardcoded_syms.txt`.
`linker_scripts/symbol_addrs.txt` is not an input of the link.

**What the ROM compare does not check.** `.bss` occupies no ROM bytes; an
address there is checked only through an instruction that encodes it. Of the
fourteen, **one has no reference at all: `D_801FAA40`** (0x50 bytes). The
compare checks that `D_801FAA20` and it are 0x70 together (the next
symbol's address depends on it); where one ends and the other begins,
nothing checks. The block's total, 0x8B8, is checked by every address
above it.

## What is still stitched for this file

| what | where | needed by | goes away when |
|---|---|---|---|
| the compiler and assembler flags, `COMM_IN_ORDER` | `Makefile` | the build | never; it is the build. `COMM_IN_ORDER` and gas `-G 0` are emulation of the original assembler and linker |
| `c`, `.rodata`, `.data`, `.bss` entries with ROM offsets | `glover.yaml` | splat, to cut the neighbouring blobs and to order the link. The generated script holds ORDER only, no address | the neighbours are C too; then only the order is information |
| nine `func_... // type:func size:` | `symbol_addrs.txt` | **nothing in the build.** Removed as a test: clean split and verify are byte-identical and `asm/` is file-for-file the same. The only effect is thirteen more unused names in `undefined_funcs_auto.txt` (the fragments splat mis-splits). Kept because `tools/diff_func.py` and the `rcmp.py`/`cmp0.py` scorers read extents from this file, and for the day a function is returned to a pragma | they can go now |
| `D_801FAA90 ... size:0x7D0` | `symbol_addrs.txt` | splat's disassembly of 122 references in assembly functions of twelve objects (and thereby the link) | those functions are C |
| `D_801EC749`, `D_801EC772` `defined:True`; `D_801EC74C size:0x1C` | `symbol_addrs.txt` | keeping splat from generating four pins | `undefined_syms_auto.txt` is no longer generated and linked. Not when other files become C |
| 25 `D_... = D_801FAA90 + off;` | `hardcoded_syms.txt` | the link: `src/code_8011C7F0.c`, `src/code_8019A990.c` and `src/code_80180A80.c` declare members as globals | each file spells the member |
| `.L80133F14 = 0x80133F14;` | `hardcoded_syms.txt` | **the link** (removed as a test: `undefined reference to .L80133F14` from `asm/main_seam_80132934.s`). It is a NUMBER inside this object's text, and the word it feeds is debris that should never change | the seam is carried as data (owner's ruling stands: keep the line) |
| the rodata run's entry and the fill word behind it | `glover.yaml` (`[0x6940, .rodata, ...]`, `main_rdata1b_r17z`) | the link's order; the four fill bytes `04007004` are not in any source | the entry: as for `.data`. The fill: never |
| the `$Revision` pair | was a pragma + `force_not_migration` | nothing now: two `#ident` lines in the `.c` | done. They belong in two headers; which is not known |

This file has no rodata entry left in `symbol_addrs.txt` and no
`GLOBAL_ASM`.

## What stays outside any source, with every file done

- **Fill and debris between objects.** The original link left its own
  garbage in the gaps: the twelve-byte seams between objects' text
  (`.idata$4` and the like), the non-zero word behind this object's pool,
  zero padding to 16 after `.data` and `.bss` blocks. Not in any source and
  not derivable.
- **The assembler and linker emulation.** `fixup_asm.py` (the `move`
  encoding, the constant pool, hazards), per-object flags, and now the
  commons rule. All of it is a description of two tools nobody has.
- **The asset pack**, 7.38 MB linked verbatim, and whatever in the game's
  `.data` points into it.
- **Raw address words in `.data`.** `notes/stitchfree/census.py`: of the
  1,899 words in `.data` whose value is an address inside the image, 540
  are relocations and **1,359 are raw numbers** (1,284 into `.rodata`,
  mostly string tables such as the three in front of this object; 65 into
  `.text`, function pointers; 6 into `.data`; 4 into `.bss`). Each must
  become `&symbol` in an initialiser before the thing it points at can
  move. In `.rodata` it is 3 raw of 1,225.
- **Names the link takes from numbers.** `undefined_syms_auto.txt`: 333
  numbers, 151 inside the image, 140 referenced (136 in `.data`; 885
  relocations in all). `undefined_funcs_auto.txt`: 2,150 numbers, of which
  **971 are function labels that an object also defines** (921 inside
  pragma'd `.s` files, 50 in the blobs) and that 2,634 relocations use
  (1,549 of them `jal`s): those calls go to a number, not to the function.
  Nothing defines the other 1,179, and all but five of them (addresses
  outside the image) are unused. `hardcoded_syms.txt`: 54
  numbers, 44 referenced by 321 relocations. None of this shows in a
  verify. The function pins disappear as functions become C; the `.data`
  ones do not, see step 4.
- **Unreferenced things.** A variable or a pad nothing touches has no
  evidence of type, size or owner (`D_801EC790`, `D_801FAA40`, the pads at
  0x801FA9D8 and 0x801FB298).

## Project-wide estimate

`census.py` over the verified build (58,599 relocations: 27,839 in C,
29,436 in assembly functions, 1,324 in blobs):

| | `.data` | `.bss` |
|---|---|---|
| labels splat gives the blobs | 1,333 | 1,405 |
| addresses anything references | 1,391 | 1,546 |
| ... by one object only | 652 | 958 |
| objects those belong to | 39 | 47 |
| runs they form, in address order | 124 | 192 |
| steps back to a lower object | 49 | 78 |
| objects whose own addresses are one run with nobody else's inside | 12 | 15 |
| first addresses ascending with text order | 28 of 38 steps | 29 of 46 |
| referenced only from assembly or blobs | 882 | 556 |

Read with care:
- It counts ADDRESSES, so the inside of a shared array counts against its
  owner: this object shows as ten runs in `.bss` because other files
  reference members of `D_801FAA90` it does not. The "one run" counts are a
  floor.
- A step back is what a variable defined in one file and used only by
  another looks like (`D_801FAA18` here), and also what a wrong object
  boundary in TEXT looks like. The proxy cannot tell them apart.
- 882 of the `.data` addresses and 556 of the `.bss` ones are referenced
  only by code that is not C yet, so their types are unknown today.

What this object cost and what generalises:
- 0x60 of about 0x201D0 bytes of game `.data` and 0x8B8 of about 0xB7FA0
  bytes of game `.bss`: under 0.1% and 0.3%. Most of the work went into
  three surprises (the commons rule, the `$gp` addressing, the generated
  pins), which are now known.
- Per file from here: the reference table and the extents (mechanical),
  the definitions (as good as the types), the members other files spell as
  globals (25 here; this is the part that scales with how shared the file's
  data is), the pins (mechanical).
- **Order of attack matters.** A `.data` or `.bss` sibling can only be
  chained in when the objects between it and its neighbours in the chain
  contribute nothing, and a file's globals can only be defined when its
  types are settled. The seven complete files are the candidates; files
  with assembly left can still be done (definitions do not need the
  functions in C) but their extents rest on less.
- 48 game `.c` files; 55 `$Revision` pairs in the ROM, so 55 objects went
  into the link, some with no text (one sits right below this object and
  owns three string tables). Objects with no text will have to be invented
  as files to hold their data.

## Not verified

- That the order of the ROM's `.bss` is the order of the original SOURCE.
  It is the order cc1 emits for these definitions and the ROM is that
  order; an original linker that reordered would look the same if it
  happened to produce this.
- The upper `.data` boundary (`D_801EC7A0`): not claimed.
- Whether the pads beside the object's blocks are linker alignment or
  unused variables.
- `static` for any of the 34.
- That `D_801FAA90` was one array of five in the source and not four plus
  one.
- The ladder's 8-byte step rests here on one site (the queue at 0x801FA9F0
  behind a 4-byte variable at 0x801FA9E8, which would be at 0x801FA9EC on a
  4-byte ladder) unless that variable is larger than its one use shows.
- `#ident` as the origin of the pair is measured for this cc1's output
  (byte-identical); that the original headers used `#ident` and not some
  other construct with the same output is not.
- No test moved `.text` or `.rodata`. The object's nine functions are not in
  `undefined_funcs_auto.txt`, and its pool has no symbols, so nothing of
  its own is pinned there; `.L80133F14` is, as listed.
- The game was not run. A matching ROM is the same ROM.
