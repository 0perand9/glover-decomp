# Carving the `main` blob — vram 0x8010C920-0x80139D70

185 KB, 14.9% of the 1,005,248 B code budget, with no translation unit at all
until this pass. **Twelve objects are now carved** (`src/code_80110520.c`
through `src/code_80132940.c`); each `.c` header states its own boundary
evidence. This file is the method and the arithmetic behind all of them.

## The subsegment has exactly 17 objects, and you can count them

The single most useful fact: the rcsid-run oracle of `notes/TU_MAP.md`
**partitions this text range completely**. Mapping every `%hi`/`%lo` reference
in `.text` 0x8010C920–0x801BBA00 back to the run it lands in gives a
monotone map from run number to text address, and runs 1–17 land inside this
subsegment:

| run | rodata range | text addresses referencing it | carved as |
|---|---|---|---|
| 1 | 0x80100070-0x801000A0 | (pair only) | — |
| 2 | 0x801000A0-0x80100220 | 0x8010E1C4..0x801104B0 | — |
| 3 | 0x80100220-0x80100400 | 0x80110600..0x80112724 | `code_80110520` |
| 4 | 0x80100400-0x80100600 | 0x80112868..0x80114678 | `code_80112830` |
| 5 | 0x80100600-0x80100840 | 0x80114740..0x80116EC0 | `code_80114740` |
| 6 | 0x80100840-0x80100A70 | 0x80117130..0x80118A7C | `code_80117020` |
| 7 | 0x80100A70-0x80100C30 | 0x80118C08..0x8011AA5C | `code_80118B70` |
| 8 | 0x80100C30-0x80100DC0 | 0x8011ABAC..0x8011C658 | `code_8011AB30` |
| 9 | 0x80100DC0-0x80101890 | 0x8011C874..0x8012A6F4 | `code_8011C7F0` |
| 10 | 0x80101890-0x801019A0 | 0x8012B084..0x8012C268 | `code_8012ACC0` |
| 11 | 0x801019A0-0x801019D0 | (pair only) | `code_8012C2B0` |
| 12 | 0x801019D0-0x80101F70 | 0x8012C620..0x80132650 | `code_8012C5E0` |
| 13 | 0x80101F70-0x80101FA0 | (pair only) | `code_801326F0` |
| 14 | 0x80101FA0-0x80101FD0 | (pair only) | `code_80132940` |
| 15 | 0x80101FD0-0x80105910 | (see below) | — |
| 16 | 0x80105910-0x80105940 | 0x80133D98 | — |
| 17 | 0x80105940-0x80105BA0 | 0x80136478..0x80139C0C | — |

Run 18's first literal (0x80105BC4) is referenced by `func_80139D94`, the
second function of the already-carved `code_80139D70`, which closes the range
at the top. So **a boundary has to lie in the gap between one run's last
referencing instruction and the next run's first** — a window of between 0x40
and 0x3D0 bytes, before any fill is looked at. That is what makes the fill
oracle decisive instead of suggestive: there is exactly one 16-aligned
function start in each window that also carries fill.

Reproduce the table with `scratch`-style scans, or note the two mechanics that
make it work:

* **Parse the ROM, not `asm/main.s`.** spimdisasm bails to `.word` data at
  every fill blob and swallows the following code into the data symbol, so
  eight `%hi`/`%lo` pairs in `main.s` are unresolved text. Scanning `main.s`
  alone loses runs 6 entirely and truncates 5 and 7.
* **A `%hi`/`%lo` tracker produces artefacts.** Run 1 appeared to be
  referenced from 0x80120770, four objects away. It is not: the register the
  tracker was following had been reloaded. Sanity-check any reference that
  breaks monotonicity before believing it — this is the same class of artefact
  as `func_801C9D24`'s apparent reference into run 34.

## Jump tables come BEFORE the pair, not after

`notes/TU_MAP.md` says a run's first literal is `pair + 0x24`, and that holds
for every run here that has literals. But the object containing
`func_8010D170` owns a **switch jump table at 0x80100040**, which is *below*
stamp 1 at 0x80100070. Its nine entries (0x8010D268..0x8010D328) are all
branch targets inside `func_8010D170`, so it is certainly that function's
jump table and certainly in that object's `.rodata`.

So an object's `.rodata` is `[jump tables][rcsid pair][literals]`, and for any
object with a `switch`, `pair - 0xC` is not merely unsafe (which run 35
already showed) — the run's real head is further back still, by the size of
its jump tables. None of the twelve objects carved here has this problem:
their runs were verified by reference closure from both sides.

## The rodata padding is not zeroed here either

`TU_MAP`'s fifth oracle — stale linker-buffer text in the inter-section rodata
padding — is live in this region. The twelve bytes immediately before a pair,
the slot `TU_MAP` calls the "build stamp", were dumped for all 18 runs:

| before pair | bytes | reading |
|---|---|---|
| run 4 (0x801003F4) | `73656C64 6F6E6500 0C040100` | `seldone\0` + 4 |
| run 5 (0x801005F4) | `801146D4 39190867 65745F64` | a text pointer, then `get_d` |
| run 6 (0x80100834) | `42540000 63686172 5F747261` | 53.0f, then `char_tra` (MSVC `char_traits`) |
| run 14 (0x80101F94) | `69635F73 7472696E 673C6368` | `ic_string<ch` |
| run 15 (0x80101FC4) | `47565238 00756E6E 616D6564` | `GVR8\0unnamed` |

and the rest are either zeros (runs 1, 2) or plainly the **previous** run's own
float literals — run 9's is `41880000 40800000 3E99999A`, i.e. 17.0f, 4.0f,
0.3f. So the run-35 finding generalises: `pair - 0xC` is *never* reliably a
build stamp in this region. It is sometimes zero, sometimes PE debris, and
sometimes the lower object's constants. **Cut at the pair.**

The debris rows are still useful as a third oracle: the padding is not zeroed,
it is the same PE-image material as the `.text` fill, and it appears exactly
where the rodata partition says a section ends.

## What is NOT carved, and why

> **BOTH DECLINATIONS IN THIS SECTION HAVE SINCE BEEN OVERTURNED**, and the
> reasoning below is kept because it is the record of what was missing rather
> than of what was wrong. Read `notes/REMAINDER_CARVE.md` for the derivations.
>
> * **`0x8010C920-0x80110518`** — run 2's object is
>   `[0x8010E0D0, 0x80110518)`, exactly the seam this section names as "the
>   best available" and calls a bet. What upgraded it is **LANGUAGE**, the
>   mechanism this file already uses for `main_asmblob_8011C720`: counting
>   whole-word decodings, `[0x8010C920, 0x8010E0D0)` holds 51 COP0 moves, 2
>   `cache`, 1 `break`, 121 `ld`/`sd` and 217 genuine `$k0`/`$k1` operands,
>   and `[0x8010E0D0, 0x80110518)` holds **zero** of all five. The function
>   just below the seam ends `ld $t0,0x208($k0)` / `sd $t0,0x110($k0)`. With
>   `0x8010E1C8` (run 2's first reference) bounding it above, no function
>   boundary at all between `0x8010DFD4` and `0x8010E0D0`, and 16-alignment
>   excluding `0x8010E0D8` and `0x8010E174`, the address is unique. What is
>   left as `asm/main` is `[0x8010C920, 0x8010E0D0)`, and this section's
>   description of its contents is exactly right.
>
> * **`0x80133900-0x80139D70` (`main2z`)** — two of its three seams are
>   declared, by **OPTIMISATION LEVEL**, which did not exist as an oracle when
>   this was written. `addu $fp,$sp,$zero` occurs 0 times in
>   `[0x80133900, 0x80133E60)`, 9 times in `[0x80133E60, 0x80139C34)`, 0 times
>   in `[0x80139C40, 0x80139D70)` and 26 times in `code_80139D70` — so the
>   region is `-O2 / -O0 / -O2 / -O0` and both of the FLUSH seams this section
>   calls ~78% bets fall on an opt-level change. `0x80133E60` is exactly the
>   candidate named below.
>
> * **The 14th proposal at `0x80139C40`** is also declared. This section is
>   right that "the object it starts owns no run in the table" — it references
>   no rodata at all — and that turned out to be the answer rather than the
>   obstacle: it is a genuinely **stampless** three-function object, proved
>   four ways (FILL below, PAD above, and an opt-level change at each end).
>   It loads the CRC-32 polynomial `0x04C11DB7`, so it is a utility rather
>   than one of the game's own source files, which is the same reason this
>   file gives for the SN host-comms layer emitting no rcsid.
>
> * **The run 15/16 seam is still open** and this section's reasoning for why
>   still holds. Two further oracles were tried and both are *measured*
>   silent: all six functions in `[0x80133900, 0x80133E60)` are `-O2`, and
>   **no global straddles either candidate**, because none of the six reaches
>   a global through a `%hi`/`%lo` pair at all.

**0x8010C920-0x80110518 (runs 1 and 2).** This is not ordinary game C. It
contains:

* hand-written exception vectors at 0x8010D860 and 0x8010D898 (`mtc0 $k0,$30`,
  then a `jr $k0` to 0x8010D9CC, then six `nop`s of vector padding);
* a vector-installer at 0x8010D8D0 that copies those stubs over 0x80000180 and
  0x80000000 word by word;
* cache loops at 0x8010D97C (`cache 0x01`, i.e. invalidate ICache over
  0x80000000..0x80001FF0) and 0x8010D998 (`cache 0x00` over 0x80003FE0);
* `mfc0 $v0,$12` / `mtc0 $a0,$12` leaves at 0x8010D9B4 and 0x8010D9C0 —
  `__osGetSR` / `__osSetSR` in shape;
* `strlen` at 0x8010D470, and a family of identically-shaped wrappers at
  0x8010D490/D4DC/D56C/D5FC/D664/D728/D7F0 that bracket everything in
  `__osDisableInt`/`__osRestoreInt` (0x8010C920/0x8010C958) and issue command
  codes 0x101, 0x202, 0x303, 0x404, 0x505, 0x606, 0x707 to a mailbox at
  0xB1FF0000 — the SN Systems development board. This is SN's host-comms
  library, which is why it emits no rcsid.

Objects here are many, small, and separated by FLUSH boundaries only. The best
available seam for run 2's object is **0x8010E0D0**, a two-instruction empty
function (`jr $ra; nop`) that ends the hand-written block flush on the 16-byte
line; run 2's first reference is 0x8010E1C4, so the seam is in
(0x8010D9C0, 0x8010E1C4]. That is a bet, so it is not declared. Note also
that 0x8010E0D8 and 0x8010E174 are genuine function starts whose first
instruction pair is a hoisted `lui`/`lw` *above* the `addiu $sp` — do not
mistake either for fill.

**0x80133900-0x80139D70 (runs 15, 16, 17), left as `main2z`.** Three objects,
and the two internal seams have **no fill at all**:

* run 15/16 seam is in (0x80133900, 0x80133D98]; the only 16-aligned function
  starts there are 0x80133B90 and 0x80133BD0, both FLUSH;
* run 16/17 seam is in (0x80133D9C, 0x80136478]; the only candidate is
  0x80133E60, FLUSH (and a prologue).

Each is a ~78% bet on its own. Run 15 is also the odd one out: 0x3940 bytes of
localised UI strings (`PRESS START`, `APPUIE SUR START`, `DRÜCKE START`,
`CONTROLLER IS NOT CONNECTED`, …) that **no** `%hi`/`%lo` in the ROM
references, because they are reached through a pointer array. Reference
closure therefore cannot help here, which is exactly why the seams are still
open. Run 16 holds one literal, `-1.0f` at 0x80105934, referenced once from
0x80133D9C.

There is also a 14th proposed boundary at **0x80139C40** (fill
`30C02E69 64617461 24340000`, ".idata$4") which is real fill and 16-aligned,
but it sits above run 17's last reference (0x80139C0C) and below
`code_80139D70`, so the object it starts owns no run in the table. Either it
is an object that emits no rcsid — like the SN library below and like
`code_8014A5C0`'s upper object — or one of the run 15/16/17 assignments is off
by one. Not resolved; not declared.

## Two false positives in `tools/find_boundaries.py`, one cause

The tool's calibration reports zero false positives against 186 known object
starts. In this region it has **two**, and they share a single cause: **its
instruction validator rejects coprocessor-0 register moves**, so real code
containing `mfc0`/`mtc0` is scored as "a word that cannot be an instruction".

| reported start | "fill" | what it really is |
|---|---|---|
| 0x8010D9C0 | `40026000 03E00008 00000000` | `mfc0 $v0,$12` + `jr $ra` + `nop` — the whole three-instruction `__osGetSR`-shaped leaf at 0x8010D9B4, which `func_8010C920` calls by `jal` |
| 0x8011C780 | `34085200 40882000 0000000D` | `ori $t0,$zero,0x5200` / `mtc0 $t0,$4` / `break 0` — the middle of the RSP boot microcode |

`0x40026000` and `0x40882000` are both COP0 moves; `0x0000000D` is `break`,
which its validator also rejects. Note that 0x8010D9C0 may still *be* an
object start (`getsr.c`/`setsr.c` are separate files in libultra, and its
predecessor ends flush) — the point is only that the fill evidence offered for
it is not fill. 0x8011C780 is unambiguously interior.

**Proposed patch, measured, not applied** (`tools/` is off-limits by rule):
in whatever decodes a word to decide "cannot be an instruction", accept
primary opcode 0x10 (COP0) with `rs` in {0, 4} — `mfc0`/`mtc0` — and SPECIAL
`funct` 0x0D (`break`). Dry-run effect over the whole ROM: the two rows above
disappear from the candidate list and no other candidate in any region
changes, because no other reported fill contains a COP0 move or a `break`.
Recall is unaffected; precision returns to 100%.

Separately, the tool **misses** 0x80112830, whose one-word fill
`0x0A00CCA8` is a syntactically valid `j`. Its target is 0x800332A0, outside
the ROM's address space, so it cannot be an instruction that executes. Adding
"a `j`/`jal` whose target is outside the loaded segments counts as
not-an-instruction" would find it; the same test fires nowhere else in the
`main` blob, so it costs no precision there. It was not measured across the
library region and should be before it is adopted.

## Optimisation level, measured per object

Verified, never inferred from a neighbour. `addu $fp, $sp, $zero`
(`0x03A0F021`) is the `-O0` frame-pointer setup; `sra $fp, $v0, 1` and friends
are ordinary callee-saved uses and were excluded.

| object | opt | evidence |
|---|---|---|
| `code_80110520` … `code_8012ACC0` | -O2 | no `addu $fp,$sp,$zero` anywhere in 0x80110520-0x8012C2B0 |
| **`code_8012C2B0`** | **-O0** | 3 of 9 functions build an `$fp` frame and spill arguments to it |
| `code_8012C5E0` | -O2 | none in 0x8012C5E0-0x801326F0 |
| `code_801326F0` | -O2 | none in its two functions |
| **`code_80132940`** | **-O0** | 28 of 43 functions build an `$fp` frame |

The two `-O0` objects are bracketed by `-O2` objects on both sides, which is
an **independent proof of four of the twelve boundaries**: a different
optimisation level cannot be the same translation unit. This is the strongest
tiebreaker `HANDOFF.md` lists and it happens to land on the two objects whose
runs carry no literals, i.e. the two cheapest places to start matching.

## splat mis-splits every -O0 function that contains a loop

At `-O0` gcc gives each loop its own epilogue block and reaches it with an
unconditional `j`, so the last instruction before the epilogue is a `j` plus
its delay slot rather than `jr $ra`. spimdisasm reads that as the end of a
function and opens a new one. In `code_80132940` that turned 28 functions into
43 symbols and in `code_8012C2B0` 3 into 9. **A pragma for an epilogue block
cannot be decompiled**, so this has to be fixed before the file is workable:
declare the real extent as `func_ADDR = 0xADDR; // type:func size:0xNN` in
`symbol_addrs.txt` and delete the fragment's pragma from the `.c` by hand
(splat will not rewrite an existing `.c`, so a stale pragma becomes a missing
`.s` and a build failure).

Three tests identify a fragment, and all three should agree:

* its address is not the target of any `jal` anywhere in the ROM;
* it is not the value of any word that could be a function pointer;
* the two words before it are a `j` and its delay slot, never `jr $ra`.

Sixteen of the twenty-one merged here begin with `addu $sp, $fp, $zero`, which
restores `$sp` from the frame pointer and cannot be anything but an epilogue.
**"Not called" alone is not enough**: six addresses the same heuristic flagged
(0x80116F4C, 0x80118FA4, 0x8011DF60, 0x8011FD64, 0x801282BC, 0x8012D3D4) are
each preceded by `jr $ra` + delay slot, so they are real functions that simply
have no reaching `jal`.

## What has been decompiled, and the codegen facts it cost

| object | state |
|---|---|
| `code_8012C2B0` | **COMPLETE**, 3/3 |
| `code_80132940` | **COMPLETE**, 28/28 |
| `code_801326F0` | 1/2 (`func_80132880`) |
| the other nine | boundary only |

Four facts worth carrying to the rest of the blob, each with the measurement
that establishes it:

1. **`x * 2^n` and `x << n` are different code when `x` is a short.**
   `func_8012C3BC`'s window offset is `0x1000 - ((len & 0xF0) * 16 + *src++)`
   and is 135/135; written `<< 4` it is 133/135, and so is
   `(s16)(len & 0xF0) << 4`. The two words are the `sll 16` / `sra 16` pair
   that widens the AND result from s16 to int. gcc 2.7's `build_binary_op`
   handles `LSHIFT_EXPR` with `result_type = type0` and `converted = 1`, so a
   shift stays in HImode and needs no extension, while `MULT_EXPR` takes the
   usual arithmetic conversions and emits one. **So: a sign-extension sitting
   between a halfword mask and its scale means the source multiplied.**

2. **An assignment used as a value does not reload.** `if ((len = *src++) == 0)`
   emits `addu` / `sh` / `sll` / `sra` — the stored value sign-extended in
   place. Two statements emit `sh` then `lh`. Worth 6 words in
   `func_8012C3BC`.

3. **Comparison signedness follows the variable's own type.** `s16 i; i < 5`
   gives `lh` + `slti`; `u8 i; i < 6` gives `lbu` + `sltiu`. The load width
   already fixes the variable to a halfword or a byte, so the `slti`/`sltiu`
   split reads straight off the declaration. These two cases do **not**
   discriminate between unsigned-preserving promotion in this cc1 and a range
   deduction, and no claim is made about which it is.

4. **`cc1 -O2` does not imply `as -O2`.** `code_801326F0` is `-O2` and needs
   the assembler at `-O1`: `func_80132880`'s epilogue is
   `addiu $sp / jr $ra / nop` in the ROM, the delay slot deliberately empty,
   and gas `-O2` fills it — 42/45. The same C at gas `-O1` is 45/45. Check the
   epilogue's slot before assuming the pair.

## Where to start matching next

1. **`code_801326F0`**'s remaining `func_801326F0` (0x190) — a long run of
   global initialisations, `-O2`, no rodata. Tedious but mechanical.
2. **`code_8012ACC0`** (10 functions, 0x15F0) and **`code_80110520`**
   (5 functions, 0x2310) are the smallest of the nine untouched objects.
3. **`code_8011C7F0`** is the big one: 48 functions, 0xE4D0.

Everything except `code_8012C2B0`, `code_801326F0` and `code_80132940` needs
its rodata run claimed before a function that uses a literal can match — those
three own runs with no literals at all, which is why they went first. The runs
are all 16-aligned at the pair, so cutting `main_rdata` at the pair (the
convention `TU_MAP` settles on) is safe for every one of them; remember that
the unreferenced pair needs a hand-written `D_<pair>` pragma at the top of the
`.c` *before* the split that generates it, or every literal in the run lands
0x24 bytes early.
