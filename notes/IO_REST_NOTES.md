# The rest of `io`, 0x801CF410–0x801D1C50

What was carved, what was matched, what is still blocked and on what. Written
from the ROM; where a reference decompilation was consulted it was to confirm a
file name or a function grouping, and every disagreement is recorded as an
observation rather than as evidence for a version.

## Codegen facts proved here

Three, all of them properties of the **assembler the SDK library objects went
through**, which is not the one the game's own code went through. Each is a
clean split over the whole ROM with the counts to back it, and each is now
implemented in `tools/fixup_asm.py`.

### 1. `li.s` is inlined, `li.d` is pooled

`fixup_asm --sdk` already knew that this assembler builds a single-precision
constant in `$at` and moves it across instead of putting it in `.rodata`.
`io/aisetfreq.c` shows the other half of the rule and shows both halves inside
one function: its only `.rodata` is the 8-byte `0x41F0000000000000` (2^32) that
cc1's unsigned-int-to-float conversion asks for as `li.d`, loaded at
0x801CE324 by a real `ldc1` off `%hi`/`%lo`, while the `0.5f` and 2^31
**singles** four instructions later are the inline `lui`/`mtc1` form.

### 2. The FP-compare-to-branch gap is two instructions, not one — when the compiler filled the delay slot

Every site in the ROM where an FP compare is followed by a `bc1`, classified by
whether the branch's delay slot is filled:

|                                    | empty slot | filled slot |
|---|---|---|
| game code, 0x80100000–0x801BB6A0   | 914 × 1 nop | 1087 × 1 nop |
| SDK library, 0x801C4030–0x801D4200 | 18 × 1 nop  | **25 × 2 nop** |

2001 game sites at one nop with no exception; 43 SDK sites splitting perfectly
on the delay slot with no exception. cc1 fills a delay slot only by wrapping
the branch in its own `.set noreorder`, so "filled slot" and "inside a
noreorder block" are the same test, and that is the one `fixup_asm` makes.

### 3. A coprocessor move before a branch with a filled delay slot gets a nop

Same shape, same discriminator. Every coprocessor move directly followed by a
branch that does not itself read the move's destination:

|                                    | empty slot | filled slot |
|---|---|---|
| game code, 0x80100000–0x801BB6A0   | 88 × no nop | 258 no nop, 1 nop |
| SDK library, 0x801C4030–0x801D4200 | 13 × no nop | **10 × NOP** |

23 SDK sites with no exception, against 346 of 347 game sites carrying nothing.

**This rule was first written with the wrong discriminator** — "the delay slot
reads the move's destination" — which is true of 4 of the 10 sites. It matched
`io/aisetfreq.c` and left `io/viswapcontext.c` one word short at 0x801CF1B8,
where the slot is `sll $v0, $s2, 2` and the register is not read for another
three instructions. Read with rule 2, the SDK's assembler wants one more
instruction of separation than GNU `as` whenever it was the **compiler** and
not the assembler that placed the delay slot.

## The mechanism that unblocked three objects: an .align is content

The standing blocker for several objects was that the original linker gave
every C object's `.rodata` (and some `.data`) 16-byte alignment, wrote the
difference out as padding, and splat's generated script carries `SUBALIGN(1)`
on the output section — which overrides every input section's alignment and
drops that padding. An object whose pool is not a multiple of 16 therefore
could not be carved: everything above it shifted down by the missing bytes.

The way out needs no splat change at all:

> **`SUBALIGN` overrides a section's alignment ATTRIBUTE. It cannot touch fill
> bytes gas has already laid into the section.** A trailing `.align` is
> content, so it survives.

Measured under `-no-pad-sections`: a `.data` of one byte plus `.align 4`
assembles to a 16-byte section; a `.rodata` of fifteen bytes plus `.align 4` to
a 16-byte section. That is `fixup_asm`'s `--pad-rodata16` / `--pad-data16`,
opt-in per TU because whether the padding belongs to an object depends on what
follows it — `io/vi.c`'s own `.data` ends at 0x801F4768 with a neighbour right
there, so it must **not** pad.

It landed three things:

* `io/sirawdma.c` — byte-exact at 46/46 and held back by one padding byte at
  0x8010C6DF. It and `pirawread.c` are no longer mutually exclusive; both own
  their runs and `pirawread.c` did not change.
* `io/sprawdma.c` — stops carrying a neighbour's 16 bytes as an unreferenced
  `GLOBAL_ASM` blob, which it only did so that spimdisasm's `.align 3` ahead of
  the blob would emit sprawdma's own padding byte.
* `io/aisetnextbuf.c` — owns the full sixteen bytes to `io/vi.c`'s data.

## Two splat traps that cost real time

* **A `data` subsegment starting at a non-4-aligned address has its LENGTH
  rounded down to whole words.** The fifteen bytes from 0xF56F1 came out as
  twelve and shifted everything above them down by three, silently. `type:u8`
  on the symbol does not help — the truncation is at the subsegment level, not
  the symbol level. (Starting a subsegment 1 mod 4 is fine; it is the length
  that must be a multiple of four.)
* **An unreachable function epilogue is dropped with no warning.**
  `__osDevMgrMain` ends in `j 0x801D1410`, an infinite loop, so its 36-byte
  register-restore tail at 0x801D1774 is never entered, nothing references it,
  spimdisasm labels nothing, and the object came out 0x24 short. Declaring
  `func_801D1774 = 0x801D1774; // type:func size:0x24` fixes it. `viMgrMain`
  has the same shape at `func_801CEDB0` — expect one per non-returning
  function. Note the trap is specific to carving the object as **asm**: once
  `viMgrMain` became C the epilogue came back on its own and no
  `symbol_addrs.txt` entry was needed, so `__osDevMgrMain` will shed its entry
  the day `devmgr.c` is decompiled.

## Where the ROM disagrees with the reference decompilations

Observations. Not evidence for a version.

1. **`pimgr.c` holds one function.** It installs 0x801D13E0 — in `devmgr.c` —
   as the PI manager's thread entry, where the reference keeps a static
   `ramromMain` inside `pimgr.c` itself. The ROM's object is
   0x801D0480–0x801D0610 with a single `jr $ra`.
2. **`AI_STATUS_FIFO_FULL` is spelled as a shift, not as a hex constant.** The
   two reference decompilations differ from each other on exactly this header
   line — one writes `(1 << 31)`, the other `0x80000000` — and the ROM picks
   the shift. See the `__osAiDeviceBusy` entry below; this is not a style
   question, it decides an instruction.
3. **0x801D1880 is the internal `__osEPiRawReadIo`, not the public wrapper.**
   100 instructions programming the four PI domain registers from an
   `OSPiHandle`; the public entry point is a three-line forwarder. The region
   map's spelling without the leading underscores is corrected.

## Corrections to the region map

* The "lone 30.0f" at 0x8010C670 and the one at 0x8010C690 are **not floats**.
  Both runs are `0x41F0000000000000` = 2^32 as a **double** — 0x41F00000 read
  as a single is 30.0f, but it is the high word. They belong to
  `io/aisetfreq.c` and `io/viswapcontext.c` respectively, and the reason both
  objects have one is the same: each converts a `u32` to a float, and that is
  the bias constant. This makes the rodata-ordering assignment stronger than it
  was, not weaker — it is now a functional argument rather than a positional
  one.
* `devmgr.c`'s "(+1)" was right, for the reason in the trap above.
* `0x801CEDB0` "is not a function" is right, and it is not a defect either:
  cc1 emits the epilogue of a function that never returns, and matching
  `viMgrMain` in C reproduces it. **Confirmed** — `io/vimgr.c` is now C and the
  pragma is gone.

## Boundaries

26 objects carved, 0x801CF4A0–0x801D1C48. 18 seams are real alignment pads (4,
8 or 12 bytes of nops up to a 16-byte boundary, in a region where functions are
only 4-aligned). The 8 **flush bets** are:

| start | object | why the bet is taken |
|---|---|---|
| 0x801CF4A0 | `io/si.c` | its SP twin `__osSpDeviceBusy` has pads on both sides, so this library gives the predicate its own object |
| 0x801D0030 | `io/conteepread.c` | reference closure, and `conteepread.c` calls INTO `conteepwrite.c` for `__osEepStatus`, not the other way round |
| 0x801D0280 | `io/conteeplongwrite.c` | same split, and the long-write loop calls `osEepromWrite` |
| 0x801D0610 | `io/pirawdma.c` | `pimgr.c` stores this address as a different field of the device-manager record from the next object's |
| 0x801D06E0 | `io/epirawdma.c` | same |
| 0x801D0AB0 | `io/cartrominit.c` | one accessor per object; see the note below |
| 0x801D1320 | `io/driverominit.c` | subsystem — the 64DD interrupt handler and a rom-init accessor are different files in every layout, and the call graph does not cross |
| 0x801D1830 | `os/yieldthread.c` | one accessor per object |
| 0x801D1A10 | `io/epirawwrite.c` | certainly a different object from `epirawread.c`: that one owns an assert pair, this one owns no rodata at all |

**A one-word "pad" is worth checking against the previous function's tail.**
`tools/check_boundaries.py` calls 0x801D0AB0 a PAD on the strength of one zero
word before it. That word is `pigetcmdq.c`'s own `jr $ra` **delay slot** — its
`jr` is at 0x801D0AA8 — so the seam is flush and the conservative call is the
right one.

The reference-closure oracle agrees with the padding oracle on all 26 at once:
every multi-function run holds exactly the set of functions one reference file
groups (three each for `contreaddata.c`, `siacs.c`, `controller.c`,
`conteepwrite.c`, `leointerrupt.c`, `piacs.c`; two for `conteepread.c`), with
no run left over and no file split across a pad.

## `.bss` now exists, and both objects that were blocked on it have landed

This section used to say that `osSpTaskLoad` and `io/vimgr.c` were byte-exact
and unlandable because `glover.yaml` had **no `bss` subsegments at all**, so
`.main_bss` received nothing and the first static to appear anywhere would have
landed at `main_BSS_START` instead of ~0xB8000 higher. That is fixed. Both
objects are in, `make verify` is byte-for-byte identical, and `func_801CEDB0`
is gone as a pragma — it was viMgrMain's unreachable epilogue all along and
compiling viMgrMain emits it, exactly as the `devmgr.c` shape predicted.

### What is declared

Four subsegments, all at the END of `main`'s list, in ascending vram. Two are
objects, two are opaque filler that claims nothing about what lives inside:

| vram | kind | size | evidence for the address |
|---|---|---|---|
| 0x801F5680 | `bss` filler `main_bss` | 0xB7FB0 | `main_BSS_START`, i.e. where ld lands `.main_bss` after `.main_data` |
| 0x802AD630 | `.bss` `libultra/io/sptask` | 0x40 | `tmpTask`: `osSpTaskLoad` materialises 0x802AD630 at 0x801CE500 and bcopies 0x40 bytes into it. The object below it corroborates the seam — the audio object at 0x801CC0D0-0x801CE2E4 owns D_802AD620/624/628/62C, ending at exactly 0x802AD630 |
| 0x802AD670 | `.bss` `libultra/io/vimgr` | 0x1220 | tmpTask + 0x40. The VI manager's statics run contiguously to 0x802AE890 |
| 0x802AE890 | `bss` filler `main_bss_hi` | 0x2480 | viCounterMsg (an OSIoMesg) + 0x18, up to the `bss_size` declared on the segment |

`io/vimgr.c` also owns `.data` at 0x801F4770-0x801F478C (`__osViDevMgr`), with
ownership closed by reference: every reference to those seven words anywhere in
the image is one of `osCreateViManager`'s own. The eight bytes below it,
0x801F4768-0x801F4770, are the original linker's alignment padding between
`io/vi.c`'s data and this, and are left in a `data` subsegment.

### The two splat constraints that force this shape

Both cost a cycle to find, and neither is visible from the yaml.

1. **A `bss` subsegment cannot be written inline next to the object that owns
   it.** splat validates that every subsegment in a group is in ascending
   *vram* order, and a bss address is ~0xB8000 above the text it belongs to, so
   the split exits nonzero with *"contains subsegments which are out of
   ascending vram order"*. All bss must sit after the last `data` subsegment.
2. **But `.bss` inputs are emitted in subsegment order, with no address
   forcing**, so an object's `.bss` lands at `main_BSS_START` plus the sum of
   everything ahead of it in that list — and splat AUTO-GENERATES a `.bss`
   sibling for every text subsegment that lacks an explicit one, placing it in
   text order *ahead* of anything declared at the end. Declaring an explicit
   `.bss` sibling **by the owning `c` subsegment's name** is therefore the only
   way to move an object's `.bss` out of that default position; the auto
   siblings for later text subsegments then flow in after it, still in text
   order, which is what makes a filler → object → filler chain work at all.

### To carve another object's `.bss`

Split the filler either side of it and insert a `.bss` sibling, keeping the
total across the chain unchanged. Nothing needs renumbering: the two fillers
are deliberately opaque, and their generated `.s` files are just `.space` runs
labelled at whatever addresses the rest of the ROM happens to reference.

Two things to be careful of, both learned the hard way here:

* A filler's declared `vram` must equal its **actual link address**, because
  splat writes its symbols as labels at absolute addresses inside a `.space`
  run. Shrink an object's `.bss` below its declared extent and the next filler
  slides down under it, taking every symbol in it — that presents as dozens of
  small diffs spread over unrelated objects, each one an address off by the
  amount of the slide.
* The declared extent of a `.bss` sibling is what splat uses to decide which
  symbols it must NOT generate. Declare a range for an object whose C does not
  actually define those symbols and the link fails with undefined references
  rather than silently mislaying anything, which is the good failure mode.

### What a complete `.bss` layout would still need

The 0xB7FB0 filler below 0x802AD630 is the whole game's `.bss` plus most of
libultra's, and **none of it is attributed**. Splitting it is per-object work
of exactly the kind done here, and each split needs the same two things:

* **An address.** Read it off the instruction stream, not off a declaration
  order — the `%hi`/`%lo` pair that materialises the static is the evidence.
* **Ownership.** Reference closure over the range is the strong form: if every
  reference to a range comes from one object's functions, that object owns it.
  This is cheap to run over the split tree (`grep -rhoE 'D_802A…' asm/`) and it
  is what settled both cases here — 0x802AD630-0x802AD670 is referenced only
  from `osSpTaskLoad`, and 0x802AD670-0x802AE890 only from `vimgr.c`'s two
  functions.

The known landmarks inside the filler, all from objects already carved or
named, are the kernel's clock block — `__osBaseCounter` 0x802AD5E0,
`__osViIntrCount` 0x802AD5E4, `__osCurrentTime` 0x802AD5E8 (8 bytes, so
0x802AD5EC is its low word) — and the audio object's four scissor words at
0x802AD620-0x802AD630. Above the VI manager, `osCreatePiManager` names
`piThread` at 0x802AE990 with its 0x1000 stack at 0x802AEB40-0x802AFB40 and the
PI command queue at 0x802AFB40; that object is the obvious next carve, and its
thread/stack pair is what pins `OSThread` at 0x1B0 (see below).

### The one judgement call in the VI manager's `.bss`

**Eight unreferenced bytes at 0x802AD828**, between `viThread` and
`viThreadStack`. They are declared as a static in `io/vimgr.c` and the file
documents why; the short version is that both alternative explanations are
excluded by measurement, which leaves an object as the only thing that can be
there:

* *"our `OSThread` is eight bytes too small"* is excluded by `io/pimgr.c`.
  `osCreatePiManager`'s thread is at 0x802AE990 and the stack top it hands
  `osCreateThread` is 0x802AFB40; at the same 0x1000 stack size that puts the
  stack base at 0x802AEB40, exactly 0x1B0 above the thread, **with no gap**.
* *"the assembler 16-aligns a large `.lcomm`"* is excluded by `viThread`
  itself. cc1 emits bare `.lcomm name,size` with no alignment directive, so all
  the alignment is the assembler's, and GNU as uses a size-threshold ladder
  capped at 8. Any ladder extended one step to 16-align the 0x1000 stack would
  also 16-align `viThread`, whose size 0x1B0 is a multiple of 16 — and the ROM
  puts `viThread` at offset 8, not 0x10.

If that reasoning is ever rejected, the alternative is a `fixup_asm.py` rule
that gives a `.lcomm` 16-byte alignment under some condition narrow enough to
spare `viThread`, and no such condition has been found. Nothing was found that
references 0x802AD828, so its name and type stay unrecoverable.

## `__osAiDeviceBusy`'s fifth word

It fell. The ROM ends the function `slti $v0, $v0, 0` where every spelling of a
sign-bit test tried before made cc1 emit `srl $v0, $v0, 31`. The difference is
not the shape of the test, it is the **signedness of the mask**:

`AI_STATUS_FIFO_FULL` spelled `(1 << 31)` has type `int`, i.e. `INT_MIN`, and
`status` is `s32`, so the usual arithmetic conversions leave the mask a
**negative** constant. gcc's `integer_pow2p` looks at the constant's high word,
which sign-extends to -1 for a negative `int`, and answers "not a power of
two", so `do_store_flag`'s test-one-bit-with-a-shift shortcut never fires.
Expand emits the `and` plus a compare against zero, and combine's
`simplify_comparison` rewrites `(ne (and x signbit) 0)` into `(lt x 0)`, which
matches the `slt` pattern with an immediate operand. The `and` dies with the
comparison, so five instructions remain.

Write the mask `0x80000000` (unsigned in C89), or make `status` unsigned, and
the shortcut fires again and the `srl` comes back.

## Oracles

* The SN object-record oracle does **not** reach this range. The three records
  are at 0x801D3B38, 0x801D419C and 0x801D41CC, all above 0x801D1C50. (The
  claim in `TU_MAP.md` that there is "no record between 0x801BB710 and
  0x801D3B38" is true but misleading: that endpoint *is* the first record.)
* assert `__FILE__` names: the eleventh and last, `epirawread.c` at
  0x8010C714, is now carved. No twelfth exists.
* Alignment padding did 18 of the 26 seams on its own.
* `.rodata` **ordering** did the other two rodata-owning objects, and the 2^32
  correction above turns that from a positional argument into a functional one.

## Corrections and additions from the io-pragmas round

Five, each measured. The first two supersede claims above.

1. **`osPiGetCmdQueue` returns the WORD at `__osPiDevMgr+0x08`, not its
   address.** The entry above says it "returns `&__osPiDevMgr.cmdQueue`"; the
   instruction at 0x801D0AA4 is an `lw`, so `cmdQueue` is a pointer member and
   the function hands back the queue the PI manager was given. Corrected by the
   opcode, and the object is now C at 8/8.

2. **The 12-byte gap between `siacs.c`'s message buffer and its queue is
   COMMON alignment, not an unrecoverable static.** The original linker aligned
   each COMMON symbol to the power of two at or above its size, capped at 16.
   Eight cases agree with no exception: the four-byte buffers at 0x802AE890 and
   0x802B0CE0 take alignment 4, the 0x18 queues at 0x802AE8A0 and 0x802B0CF0
   take 16, the three 0x74 `OSPiHandle`s at 0x802AFB60, 0x802AFBE0 and
   0x802B0C60 take 16, and the four-byte `__osDiskHandle` at 0x802AFC54 takes
   4. GNU as's `.lcomm` ladder caps at 8 and puts the queue at offset 8 --
   measured directly, not inferred. So `siacs.c` and `piacs.c` are an ordinary
   one-entry buffer plus one queue declared as globals, and all six of their
   functions are byte-exact; see `notes/nearmiss/`. The rule leaves this file's
   `vimgr.c` reasoning intact, because vimgr's statics are `static`, hence
   `.lcomm`, hence on the 8-byte ladder -- which is exactly why `viThread`
   (0x1B0) sits at offset 8 and not 0x10.

3. **0x801D08B0 is `osEPiStartDma`, not `osPiStartDma`.** Three arguments (its
   one caller at 0x801C358C passes three and `$a3` is untouched), it plants an
   `OSPiHandle` into the message at +0x14, and it stamps message type 15 or 16
   rather than the plain 11 or 12. Renamed in `symbol_addrs.txt`. The FILE name
   `pidma.c` is left alone and is a guess either way: the object emits no
   rodata, so nothing in the ROM spells it, and the SDK's own layout would put
   the extended entry point in `epidma.c`.

4. **`fixup_asm`'s SYMBASE rewrite is wrong for GPR loads under `--sdk`.**
   Above 0x801BF918 every symbol-plus-base GPR load in the image uses its own
   destination as the address scratch (5 of 5) and every store uses `$at` (3 of
   3), which is GNU as's own unaided behaviour; below that boundary 633 loads
   and 281 stores all use `$at`. The rewrite forces `$at` for both, which is
   the whole remaining diff on `epirawdma.c`, `epirawread.c` and
   `epirawwrite.c`. Patch and counts in
   `notes/fixup_asm_sdk_symbase_load.patch`.

5. **`0x802AD5A0`/`0x802AD5A4` are not `leointerrupt.c`'s own `.bss`.** They are
   `__osEventStateTab[8]` -- 0x802AD5A0 minus the table base 0x802AD560 is
   0x40, i.e. eight 8-byte entries in. So that object owns no `.bss` at all,
   and its only other state reference, 0x802AFC54, is `leodiskinit.c`'s global
   `__osDiskHandle`. Event 8 sits between the two independently derived
   neighbours `OS_EVENT_COUNTER` 3 and `OS_EVENT_VI` 7 in the same table.
