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

## Three splat traps that cost real time

* **An SDK object's `.rodata` run is not the distance to the next literal, and
  guessing it three bytes long shifts the ENTIRE image.** `cc1` writes its
  `.align` BEFORE each constant and not after the last one, so a pool of
  `"EX\0"` plus a 12-character file name is **seventeen** bytes, not twenty:
  3 rounded to 4, then 13, with no trailing pad. Declaring the subsegment
  0x8010C710..0x8010C724 for `epirawread.c` therefore reserved 20 bytes for an
  object that contributes 17, `.text` landed three bytes low, and every `jal`
  in the image became misaligned — **8844 "jump to a non-instruction-aligned
  address" errors across about a hundred unrelated files**, from `entry.s` to
  `__umoddi3`. The diagnostic names the file whose jump could not be resolved
  and never the object that shifted, so it reads as a problem anywhere but the
  cause. When it appears, check the pool length of whatever `.rodata` you last
  declared before anything else. The fix is `io/sirawwrite.c`'s shape: run the
  subsegment to the next 16-byte boundary and carry the trailing bytes as an
  unreferenced `GLOBAL_ASM` blob whose `align:4` gives spimdisasm the `.align
  2` that supplies the pad.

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
  the day `devmgr.c` is decompiled. **Confirmed a second time**: `io/devmgr.c`
  landed as C on 2026-10-30 and the 36-byte tail at 0x801D1774 came back from
  the C on its own — the `func_801D1774` entry is gone from `symbol_addrs.txt`
  and the object is one C function with no pragma.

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
* `devmgr.c`'s "(+1)" was right, for the reason in the trap above — and the
  landed C object confirms the whole of it: `__osDevMgrMain` is one function
  0x801D13E0–0x801D1798 inclusive, dead tail and all.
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

## `.bss` now exists, and all seven objects that were blocked on it have landed

Two in the first round (`io/sptask.c`, `io/vimgr.c`, ordinary `static`s) and
five in the second (`io/siacs.c`, `io/piacs.c`, `io/cartrominit.c`,
`io/leodiskinit.c`, `io/driverominit.c`, whose globals are COMMON symbols and
need the three link settings in correction 2).

This section used to say that `osSpTaskLoad` and `io/vimgr.c` were byte-exact
and unlandable because `glover.yaml` had **no `bss` subsegments at all**, so
`.main_bss` received nothing and the first static to appear anywhere would have
landed at `main_BSS_START` instead of ~0xB8000 higher. That is fixed. Both
objects are in, `make verify` is byte-for-byte identical, and `func_801CEDB0`
is gone as a pragma — it was viMgrMain's unreachable epilogue all along and
compiling viMgrMain emits it, exactly as the `devmgr.c` shape predicted.

### What is declared

Fourteen subsegments, all at the END of `main`'s list, in ascending vram.
Eight are objects; the other six are opaque filler that claims nothing about
what lives inside:

| vram | kind | size | evidence for the address |
|---|---|---|---|
| 0x801F5680 | `bss` filler `main_bss` | 0xB7FB0 | `main_BSS_START`, i.e. where ld lands `.main_bss` after `.main_data` |
| 0x802AD630 | `.bss` `libultra/io/sptask` | 0x40 | `tmpTask`: `osSpTaskLoad` materialises 0x802AD630 at 0x801CE500 and bcopies 0x40 bytes into it. The object below it corroborates the seam — the audio object at 0x801CC0D0-0x801CE2E4 owns D_802AD620/624/628/62C, ending at exactly 0x802AD630 |
| 0x802AD670 | `.bss` `libultra/io/vimgr` | 0x1220 | tmpTask + 0x40. The VI manager's statics run contiguously to 0x802AE890 |
| 0x802AE890 | `.bss` `libultra/io/siacs` | 0x28 | `__osSiCreateAccessQueue`'s two lui/addiu pairs: buffer 0x802AE890, queue 0x802AE8A0. Both COMMON |
| 0x802AE8B8 | `bss` filler `main_bss_hi` | 0x12A8 | up to cartrominit's handle |
| 0x802AFB60 | `.bss` `libultra/io/cartrominit` | 0x74 | `CartRomHandle`, the lui/addiu pair at 0x801D0B68, corroborated by the `{&CartRomHandle, &LeoDiskHandle}` initialiser at 0x801F55E0 |
| 0x802AFBD4 | `bss` filler `main_bss_hi2` | 0xC | the original linker aligning the next 0x74 common to 16 |
| 0x802AFBE0 | `.bss` `libultra/io/leodiskinit` | 0x74 | `LeoDiskHandle`, from `$s1` = handle + 4 at 0x801D0BB8 |
| 0x802AFC54 | `bss` filler `main_bss_hi2b` | 0xC | `__osDiskHandle`, which leodiskinit.c and leointerrupt.c both declare extern — ownership unsettled, see correction 5 — plus the eight bytes aligning the next common to 16 |
| 0x802AFC60 | `.bss` `libultra/io/leointerrupt` | 0x1000 | `leoDiskStack`: `os/exceptasm.s` loads 0x802AFC60 into `$sp` at 0x801C68BC and adds 0xFF0. COMMON; see correction 6 |
| 0x802B0C60 | `.bss` `libultra/io/driverominit` | 0x74 | `DriveRomHandle`, the lui/addiu pair at 0x801D13C0 |
| 0x802B0CD4 | `bss` filler `main_bss_hi3` | 0xC | alignment up to the PI queue |
| 0x802B0CE0 | `.bss` `libultra/io/piacs` | 0x28 | `__osPiCreateAccessQueue`'s two pairs, plus osCreatePiManager's own reference to the queue at 0x801D0564 |
| 0x802B0D08 | `bss` filler `main_bss_hi4` | 0x8 | up to the `bss_size` declared on the segment |

The five COMMON-owning objects need the three link settings described in
correction 2 below; the two from the first round (`sptask`, `vimgr`) hold
ordinary `static`s and need none of them.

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

**Measured more precisely when the five COMMON-owning objects were chained
in.** Constraint 2 above is right about the effect but vague about the rule,
and the rule matters because it decides which chains are expressible:

* a `.bss` **sibling is emitted at its `c` subsegment's TEXT position** in the
  generated script, not at the position the bss list gives it in the yaml;
* a standalone `bss` **filler is hoisted to sit immediately before the next
  `.bss` sibling** in the chain, and the last filler goes last.

So a filler → object → filler chain works **only when the objects' required
`.bss` addresses ascend in the same order as their text addresses**. For the
io objects they do, which is itself a corroboration of the layout:
text 0x801CF7D0 < 0x801D0AB0 < 0x801D0B90 < 0x801D1320 < 0x801D1B60 against
.bss 0x802AE890 < 0x802AFB60 < 0x802AFBE0 < 0x802B0C60 < 0x802B0CE0.

**The same two rules govern `.data` siblings**, which is what let `siacs.c`'s
and `piacs.c`'s created-once flags be carved out of the middle of
`main_data_c`.

**SUBALIGN(1) reaches the COMMON pseudo-section too.** An object's COMMON
block gets alignment 1, so its BASE is wherever the previous input left `.`;
only the offsets of symbols *within* the block are aligned. Every 16-byte gap
between two objects' commons therefore has to come from a declared filler, not
from the section's own alignment.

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
PI command queue at 0x802AFB40; **that object has since LANDED as C** — its
thread/stack pair is what pins `OSThread` at 0x1B0 (see below). The block ends
with the queue's single-slot buffer at 0x802AFB58, closing at 0x802AFB5C; the
four bytes to cartrominit's handle are carried by `pimgr.c`'s own statics.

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
   functions are byte-exact -- **both objects have since LANDED**, along with
   the three rom-init accessors and the three `epiraw*` objects. The rule
   leaves this file's `vimgr.c` reasoning intact, because vimgr's statics are
   `static`, hence `.lcomm`, hence on the 8-byte ladder -- which is exactly why
   `viThread` (0x1B0) sits at offset 8 and not 0x10.

   **Confirmed independently, and the same rule holds for GNU as.** A bare
   `.comm name,size` records exactly `pow2 >= size` capped at 16: measured
   4 -> 4, 0x18 -> 16, 0x74 -> 16, 0x1B0 -> 16, 0x1000 -> 16. So the original
   linker's rule and gas's agree and no per-symbol alignment had to be
   invented.

   **What it took to place them, all in tracked build files and no tool
   change:** `bss_contains_common: True` on the `main` segment (splat emits
   `<obj>(.bss COMMON .scommon)`), `-G 0` on the link (ld's default -G 8 pushes
   any common of 8 bytes or under into a synthetic `.scommon` section laid out
   AHEAD of the object's COMMON block, which would put `siacs.c`'s queue 4
   bytes past its buffer instead of 16), and `--sort-common=ascending` (ld's
   default is *no sort*: link-hash-table order, under which `siacs.c` comes out
   right and `piacs.c`'s identically declared pair comes out reversed).
   `--sort-common` is not a claim that the original linker sorted -- it
   allocated in order of appearance, and ascending coincides with that only for
   objects declared smallest-alignment-first.

   One asymmetry the link forced, and it is the ROM's: `piacs.c`'s
   created-once flag is NOT static, because `osCreatePiManager` reads
   0x801F55F0 directly at 0x801D04E4. `siacs.c`'s twin at 0x801F54B0 is
   private.

3. **0x801D08B0 is `osEPiStartDma`, not `osPiStartDma`.** Three arguments (its
   one caller at 0x801C358C passes three and `$a3` is untouched), it plants an
   `OSPiHandle` into the message at +0x14, and it stamps message type 15 or 16
   rather than the plain 11 or 12. Renamed in `symbol_addrs.txt`. The FILE was
   left as `pidma.c` at the time, as "a guess either way"; **it has since been
   renamed to `src/libultra/io/epidma.c`**, when the plain seven-argument
   `osPiStartDma` at 0x801D1C50 (types 11/12, zero at +0x14) was carved and
   needed the name `pidma.c` for itself. Neither file name is spelled by the
   ROM -- neither object emits rodata -- so both follow the reference
   decompilations' layout, which keeps each entry point in the file named
   after it.

   **One refinement to what `epidma.c`'s header says the ROM decides.** The
   header records that the priority test must be spelled `!= OS_MESG_PRI_HIGH`
   and that `==` gives `beq`. That is true of the direct-return forms it
   tried. The references' own text -- `register s32 ret; if (pri ==
   OS_MESG_PRI_HIGH) ret = osJamMesg(...); else ret = osSendMesg(...); return
   ret;` -- was not among them, and it reproduces BOTH objects: a full linked
   verify with `epidma.c` and `pidma.c` both respelled that way is
   byte-identical. With a result local it is `!=` that comes out `beq`. So the
   ROM selects one of two (polarity, result-local) pairs and cannot separate
   them. Both files are landed in the direct-return spelling so the two agree;
   respell both or neither.

4. **`fixup_asm`'s SYMBASE rewrite is wrong for GPR loads under `--sdk`.**
   The rewrite forces `$at` where the ROM uses the load's own destination as
   the address scratch, which was the whole remaining diff on `epirawdma.c`,
   `epirawread.c` and `epirawwrite.c`. The rule is in `tools/fixup_asm.py`
   and all three objects are now byte-exact with it. **The counts originally
   written here were wrong** ("5 of 5 above 0x801BF918") and the corrected
   basis is in the tool and in `notes/history/nearmiss/README.md`: measured over the
   real library region, 0x801C4030 and up, it is 4 on `dest` and 14 on `$at`,
   and the reason the rule is still safe is that the 14 are in hand-written
   `.s` objects fixup never processes or in objects where cc1 emitted the
   already-expanded form.

5. **`0x802AD5A0`/`0x802AD5A4` are not `leointerrupt.c`'s own `.bss`.** They are
   `__osEventStateTab[8]` -- 0x802AD5A0 minus the table base 0x802AD560 is
   0x40, i.e. eight 8-byte entries in. Event 8 sits between the two
   independently derived neighbours `OS_EVENT_COUNTER` 3 and `OS_EVENT_VI` 7 in
   the same table.

   **The claim this entry used to add -- that 0x802AFC54 is "`leodiskinit.c`'s
   global `__osDiskHandle`" -- is RETRACTED as an ownership claim.** The
   address and the name are right; which object DEFINES it is not settled.
   0x802AFC54 is flush against `LeoDiskHandle + 0x74` with no alignment gap,
   which is equally consistent with being `leodiskinit.c`'s second common and
   with being the first common of whichever object the linker placed next
   (`io/leointerrupt.c`; see correction 6, which also retracts the claim made
   here that 0x802AFC58..0x802B0C60 "is referenced from nowhere").
   `src/libultra/io/leodiskinit.c` declares it `extern`, which is the weaker
   claim, and the four bytes stay inside the unattributed `.bss` filler.

   This is not only caution. The other reading is **not expressible** in this
   build: the original linker allocated an object's commons in order of
   appearance, GNU ld can only sort them by alignment, and
   `--sort-common=ascending` -- which `siacs.c` and `piacs.c` require -- puts a
   four-byte pointer BELOW a 0x74 handle declared before it. So if the two are
   one object, `leodiskinit.c` is one declaration from correct and the blocker
   is ld.

6. **0x802AFC60..0x802B0C60 is `leointerrupt.c`'s `leoDiskStack`, and it IS
   referenced.** Correction 5 said the range above `__osDiskHandle` "is
   referenced from nowhere in the whole image". That is wrong by one
   reference, and the one reference is what identifies the block:
   `os/exceptasm.s`, in the cartridge-interrupt arm of the exception handler,
   does `lui $sp, 0x802B` / `addiu $sp, $sp, -0x3A0` / `addiu $sp, $sp, 0xFF0`
   at 0x801C68BC-0x801C68C4 and then calls through slot 1 of the
   hardware-interrupt table at 0x801F43B0. So 0x802AFC60 is a stack base and
   0x1000 is its size (0xFF0 = 0x1000 less one 16-byte frame), closing at
   0x802B0C60 exactly where `DriveRomHandle` begins. splat had been labelling
   it `D_802AFC60` inside the filler all along.

   Measured with a register-tracking scan of every instruction and every
   aligned word in the `main` segment image (ROM 0x1000-0xF6680), the complete
   list of references into [0x802AFC54, 0x802B0C64) is: `__osDiskHandle`
   0x802AFC54 six times (one store in `osLeoDiskInit`, five loads in
   `leointerrupt.c`); 0x802AFC60 once, the `$sp` load above; and
   `DriveRomHandle` 0x802B0C60. Nothing forms an address in
   0x802AFC58-0x802AFC60, which is alignment: a 0x1000 common takes 16 under
   the rule in correction 2. The scan follows `lui` + `addiu`/`ori`/load/store
   through register moves in straight-line code; it cannot see an address
   built any other way, and it does not cover the assets.

   Ownership is `leointerrupt.c`'s on two grounds. Position: the block sits
   between `leodiskinit.c`'s and `driverominit.c`'s `.bss`, i.e. at
   `leointerrupt.c`'s text position, not at `exceptasm.s`'s. And linkage:
   nothing in the image takes `__osLeoInterrupt`'s address -- no `jal`/`j` to
   0x801D0C90, no `lui`/`addiu` pair forming it, no data word holding it, and
   the table slot is zero in `.data` -- so the handler is dead code in Glover,
   and an archive member none of whose functions is referenced gets linked
   only if it defines a symbol that is.

   Landed as a global `u8 leoDiskStack[0x1000]` in `leointerrupt.c` with a
   `.bss` sibling at 0x802AFC60, `main_bss_hi2b` shrunk from 0x100C to 0xC, and
   `leoDiskStack = 0x802AFC60` in `symbol_addrs.txt` so `exceptasm.s`'s
   disassembly resolves against the C definition. Verified byte-identical from
   a clean split. No link flag changed.

   **Update, feat/data-sdk (2026-12-09):** `__osDiskHandle` is now defined in
   `leodiskinit.c`, the references' file, with `SDK_COMM_IN_ORDER` laying it
   out after `LeoDiskHandle` as the ROM has it. The ROM still cannot separate
   the two readings below; what changed is that the references' reading is
   now expressible.

   It does **not** settle `__osDiskHandle`. The four bytes at 0x802AFC54 are
   still consistent with both readings, and now for a sharper reason: a 4-byte
   common followed by a 16-aligned one lands at 0x802AFC54 / 0x802AFC60
   whether the pointer is `leodiskinit.c`'s last common or `leointerrupt.c`'s
   first. The second reading happens to be expressible under
   `--sort-common=ascending` (alignment 4 sorts ahead of 16) where the first
   is not; that is a property of GNU ld and no evidence about the source, and
   both reference layouts put the definition in `leodiskinit.c`. It stays
   `extern` in both files and inside the filler.

7. **`io/controller.c` and `io/contreaddata.c` are C, and controller.c's six
   commons are a second case of correction 5's blocker -- this time one that
   does not depend on where the object's block ends.** All six functions are
   byte-exact (34, 39, 46 and
   103, 45, 47 instructions) and controller.c owns its `.data` flag at
   0x801F54C0. Its `.bss` stays in `main_bss_hi`:

   | vram | symbol | size | alignment |
   |---|---|---|---|
   | 0x802AE8C0 | `__osEepromTimer` | 0x20 | 16 |
   | 0x802AE8E0 | `__osEepromTimerQ` | 0x18 | 16 |
   | 0x802AE8F8 | `__osEepromTimerMsg` | 4 | 4 |
   | 0x802AE8FC | `__osMaxControllers` | 1 | 1 |
   | 0x802AE900 | `__osContPifRam` | 0x40 | 16 |
   | 0x802AE940 | `__osContLastCmd` | 1 | 1 |

   Six more cases for correction 2's alignment rule, no exception: every gap
   in the block is that rule's (three bytes ahead of the PIF image and nothing
   else), and the block starts on the first 16-byte boundary above siacs.c's
   queue. But the ORDER is 16, 16, 4, 1, 16, 1, which no sort by alignment
   produces. Measured: with the six defined in controller.c in the ROM's order
   and the filler split at 0x802AE8C0, `--sort-common=ascending` gives
   `__osContLastCmd` 0x802AE8C0, `__osMaxControllers` 0x802AE8C1,
   `__osEepromTimerMsg` 0x802AE8C4, `__osContPifRam` 0x802AE8D0,
   `__osEepromTimer` 0x802AE910, `__osEepromTimerQ` 0x802AE930 -- 0x88 bytes
   against the ROM's 0x81, so everything above slides by 7. The experiment was
   reverted; the globals are `extern` in `controller.h`.

   Ownership of the block rests on both references defining all six in
   `controller.c` and on position: commons follow text order here, siacs.c's
   block closes at 0x802AE8B8 below and `__osEepPifRam` (conteepwrite.c)
   opens at 0x802AE950 above. The ROM alone cannot prove where one object's
   commons stop and the next one's start, so the top of the block is the
   references' word. The blocker does not need it: `__osEepromTimerQ` and its
   one-slot buffer `__osEepromTimerMsg` are created together by `osContInit`,
   and the 0x18 queue sits BELOW the 4-byte buffer -- the reverse of siacs.c
   and piacs.c, where the buffer is below the queue. No sort by alignment
   gives both. correction 2 said the original linker did not sort; the objects
   it had (at most two commons each, already ascending) could not show it,
   and this one does.

   **A cc1 fact that bears on what "order of appearance" means.** cc1-sn0001
   writes an object's `.comm` lines at the end of the file, in the order of
   each symbol's FIRST declaration, not of its definition:

       extern T32 T; extern T24 Q; extern void *M;
       extern u8 mc; extern T64 P; extern u8 lc;
       T64 P; u8 lc; u8 mc; T32 T; T24 Q; void *M;

   emits `.comm T`, `Q`, `M`, `mc`, `P`, `lc`; drop the externs and it emits
   `P`, `lc`, `mc`, `T`, `Q`, `M`. So if the original linker allocated in
   `.comm` order, the ROM's order is the order a header declared these six,
   and the definitions in the `.c` say nothing. (GNU as's symbol table is in
   neither order: it records first MENTION in the assembly, so the symbols the
   code references come ahead of the ones only a `.comm` names.) Neither
   reference helps: both define them PIF image, last command, controller
   count, timer, queue, message, and the one that ships a controller header
   declares them last command, timer, message, queue, PIF image, controller
   count.

   **Resolved on feat/data-sdk (2026-12-09).** The six are now defined in
   `controller.c` with the Makefile's `SDK_COMM_IN_ORDER`, which allocates an
   SDK object's commons in `.comm` line order with the pow2-capped-16
   alignment, and the header's declaration order gives exactly the ROM's
   layout. `__osEepPifRam` (0x802AE950) is defined in `conteepread.c`, the
   references' file; see `notes/SDK_DATA.md`.

   Where the ROM and the references differ otherwise: nowhere in the six
   bodies. The two spellings the references disagree with each other on
   (`&__osContPifRam` against `.ramarray`, `0xFFFF` against `-1` for the
   button halfword) compile identically here.

