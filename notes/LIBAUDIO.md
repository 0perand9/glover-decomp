# libaudio: what the four objects say, and what is still blocking four functions

`src/libaudio/{env,reverb,save,synthesizer}.c` are the N64 SDK's own audio
library. All four now carry the SDK's names, signatures and struct layouts.
20 of their 24 functions are byte-exact; the four that are not are all blocked
on the **assembler** layer, not on the C, and this file says exactly how.

## Where each object stands

| file | functions | matched | not matched |
|---|---|---|---|
| `env.c` | 4 | 3 | `_frexpf` |
| `reverb.c` | 8 | 5 | `alFxPull`, `alFxParamHdl`, `_doModFunc` |
| `save.c` | 2 | 2 | -- |
| `synthesizer.c` | 10 | 10 | -- |

Each of the four objects now owns its own `.rodata` run, so every assert
string, jump table and floating constant in `0x8010C480..0x8010C660` comes
from the sources rather than from a data splat.

## Two assembler-layer rules this work found

Both were established the same way: the C is byte-identical to the ROM except
for a nop that `tools/fixup_asm.py` does not emit, and no spelling of the C can
produce it. Per `tools/MATCHING_GUIDE.md` these are reported rather than fixed
here, because `tools/` is outside this work's commit scope.

### 1. An FP compare feeding a branch inside cc1's `.set noreorder` needs TWO nops

`fixup_asm` pass 1 inserts one nop before a branch that reads an FP compare's
result. That is right when cc1 leaves the branch in reorder mode, and one short
when cc1 filled the delay slot and wrapped the branch in `.set noreorder`.

The correlation is exact across every FP branch in these objects:

| site | delay slot | slots between compare and branch |
|---|---|---|
| `_frexpf` 0x801C9C2C | filled (`sw`) | 2 |
| `_frexpf` 0x801C9C48 | filled (`mov.d`) | 2 |
| `_frexpf` 0x801C9C68 | empty (`nop`) | 1 |
| `_frexpf` 0x801C9C8C | filled (`sw`) | 2 |
| `_frexpf` 0x801C9CA8 | empty (`nop`) | 1 |
| `_frexpf` 0x801C9CC0 | filled (`sw`) | 2 |
| `_frexpf` 0x801C9CE0 | filled (`mov.d`) | 2 |
| `_doModFunc` 0x801CAFF0 | filled (`swc1`) | 2 |
| `_doModFunc` 0x801CB01C | filled (`swc1`) | 2 |

cc1 emits `c.lt.d`, a `#nop` **comment**, then `.set noreorder` / `bc1f` /
delay slot. GNU `as` inserts nothing inside `.set noreorder`, so fixup's single
nop is all there is. The period assembler evidently flushed the hazard
conservatively at the `.set noreorder` boundary and emitted two.

Rule to add, gated on `--sdk`: when an FP compare is followed (modulo
`#`-comments and `.set` directives) by a `.set noreorder` whose branch reads
the condition, insert **two** nops rather than one.

Blocks: `_frexpf` (7 sites), `_doModFunc` (2 sites).

### 2. An FP divide in a branch delay slot needs a nop before an FP op at the target

`alFxParamHdl` is 122/124 LCS-aligned. The one missing word is a nop at
0x801CA9DC, between `add.d` and `mul.d` at a label whose other predecessor is a
`bgez` with `div.d` in its delay slot:

```
801CA9C8  bgez  $v1, .L801CA9DC
801CA9CC    div.d $f2, $f0, $f2     <- delay slot
801CA9D0  lui   $at, %hi(...)
801CA9D4  ldc1  $f0, %lo(...)($at)
801CA9D8  add.d $f4, $f4, $f0
.L801CA9DC:
801CA9DC  nop                       <- fixup_asm does not emit this
801CA9E0  mul.d $f0, $f2, $f4
```

`fixup_asm`'s rule 7 covers `mul`->`mul` only, and this is `div`->`mul` across
a branch. It is **not** a general "FP arith then FP mul" rule: `_loadOutputBuffer`
has `cvt.s.d $f20` immediately followed by `mul.s $f2,$f20,$f2` reading that
same register with no nop, and that function is a full 134/134 match.

The `div.d` reaching the label through the delay slot is the only thing that
distinguishes the two sites.

Blocks: `alFxParamHdl` (1 word).

## One near-miss that is not an assembler problem

`alFxPull` is **235/236**. The single differing word is at 0x801CA7E0:

```
ROM    sll $v1, $t3, 16 ; srl $v1, $v1, 16     (zero-extend)
built  sll $v1, $t3, 16 ; sra $v1, $v1, 16     (sign-extend)
```

This is `_SHIFTL(output, 0, 16)` in the final `aDMEMMove`, where `output` is an
`s16` local holding `AL_AUX_R_OUT`. Both forms are two instructions and both
give the same value, so combine is choosing between equivalent lowerings of
`(and (sign_extend x) 0xffff)`. Everything tried moves it the wrong way:

* declaring `output` as `u16` -> gcc constant-folds the whole `w0` (loses 3 words)
* casting `(u16)output` at the call site -> same fold
* swapping the macro's `|` operand order -> no change
* dropping the inner `(u32)` from `_SHIFTL` -> no change
* passing the local `input` as the destination instead of the constant ->
  much worse, shifts the whole command-building block

The structure is otherwise confirmed correct by 235 exact words including the
buffer swap, all eight conditional command arms and the ring-buffer wrap.

## Things the ROM says that the reference does not

**`_timeToSamples` does not call `_timeToSamplesNoRound` here.** It repeats the
conversion inline and then masks, which is why synthesizer.c's rodata run
carries the 1e6/0.5 pair twice. gcc 2.7 does not inline between two ordinary
out-of-line functions at -O2, so this is a difference in the source.

**`alSynDelete` is inside `synthesizer.c`**, as a tenth function after
`__nextSampleTime`. 2.0I has it in its own `syndelete.c`.

**`_getRate` and `_getVol` are not in `env.c`.** They are separate objects at
0x801C9D24 and 0x801C9FA4, and both of env.c's pullers call across the object
boundary to reach them. 2.0I has both as statics inside env.c. The boundary is
fixed by rodata alignment, not by guesswork: `_getRate`'s log2 table starts at
the 16-aligned 0x8010C4F0, and every rodata section start in this region is
16-aligned, while env.c's own pool at 0x8010C4D8 is only 8-aligned and so
cannot begin a section. This is also why `_frexpf` survives in env.c with no
caller anywhere in the ROM -- the only functions that would have used it live
elsewhere.

**`ALSynConfig::fxType` is a `u8`.** `alSynNew` tests it with `lbu 0x1C`, and on
a big-endian target byte 0 of a word is the top byte; gcc picks byte 3 when it
narrows a 32-bit field, so this is a real one-byte field.

**`ALLowPass` really has `fc` and `fgain` as two adjacent halfwords.**
`tools/MATCHING_GUIDE.md` records `_filterBuffer`'s `lhu 0x2(lp)` as a narrowed
masked load of the 32-bit field at +0x00. It is not: +0x00 is `fc` and +0x02 is
`fgain`, and the gain is what `aPoleFilter` wants. The two spellings are
indistinguishable in the emitted code because `_SHIFTL` masks to 16 bits either
way, so the match does not discriminate -- but the struct does. (The guide's
companion claim about `lbu 0x2F` **is** right: `first` is a 32-bit field at
+0x2C and the byte load is `aPoleFilter`'s 8-bit mask.)

## Dating: five asserts agree on pre-2.0J numbering

This is the strongest version evidence in the four objects, and only an
assert-enabled build can see it. ultralib carries explicit `#line` directives
guarded by `BUILD_VERSION < VERSION_J` whose only purpose is to put certain
asserts on particular lines for older builds. Every one of ours agrees:

| assert | our line | ultralib's pre-J line |
|---|---|---|
| `alFxPull` source check | 75 | 75 (`#line 74`) |
| `alEnvmixerPull` samples >= 0 | 104 | 104 (`#line 103`) |
| `alEnvmixerPull` samples <= 160 | 105 | 105 |
| `_pullSubFrame` source check | 367 | 367 (`#line 366`) |
| `__nextSampleTime` head check | 307 | 307 (`#line 306`) |

Five asserts across three files, all landing exactly where the reference's
pre-J numbering puts them. That says these files are line-for-line the same
source as ultralib's at or before 2.0I, and it is a much narrower and stronger
claim than any filename argument.

Note this does **not** by itself place Glover *before* 2.0I -- the guarded
`#line`s exist precisely because 2.0I and earlier share that numbering. The
`alSynDelete`/`_getRate`/`_getVol` file splits are the signals that point
earlier, and `_timeToSamples` not calling its own helper points the same way.

## Build mechanics these objects need

* **`FIXUPFLAGS := --sdk`** and `-march=mips2 -G 0` on the assembler, as for
  `libsprite/sprite.c`.
* **`--no-construct-floats`** on the assembler, which is new and specific to
  these four. cc1 emits every `f64` constant as a `li.d`, and GNU `as` builds
  one inline from two `mtc1`s whenever the low word is zero -- true of 0.5, so
  `_timeToSamples`'s 0.5 came out as `lui`/`mtc1`/`mtc1` where the ROM has a
  pooled `ldc1`. The flag makes `as` pool every `li.d`. It does not affect
  `li.s`: `fixup_asm --sdk` has already expanded those inline, so `as` never
  sees one.
* **A `#line` that names the real file must be switched back** before the next
  function's `.ent`, or cc1 re-announces a second file name into the
  assembler's already-occupied slot 1. `sirawread.c` never hit this because its
  asserting function is the only one in the file.
* **`asm_processor` decides each function's position in the object** from the
  first top-level line that looks like its declarator, and recognises a
  prototype only by a semicolon at the end of *that* line. A wrapped forward
  declaration is taken for the definition. `env.c`'s `_pullSubFrame` prototype
  is deliberately on one long line for this reason.
* **A one-byte `.rodata` shortfall misaligns every `.text` address after it.**
  save.c's cc1 pool is 11 bytes where the original object contributed 12; the
  missing byte produced 8740 "jump to a non-instruction-aligned address" link
  errors. The pad has to come from a `force_not_migration` symbol carried
  *inside* the owning file's own subsegment, because an `.align` in a
  subsegment of its own resolves against that object's section start and emits
  nothing. spimdisasm also drops the remainder of a data symbol that does not
  start 4-aligned, which is why synthesizer.c's tail symbol is at 0x8010C654
  and not at 0x8010C652 where its pool actually ends.

## Second session: twelve more objects, 0x801C7EB0-0x801CBF70

Twelve TUs carved, sixteen functions, fifteen of them byte-exact:

| file | vram | functions | matched |
|---|---|---|---|
| `filter.c` | 0x801CA040-0x801CA05C | `alFilterNew` | 7/7 |
| `auxbus.c` | 0x801C91F0-0x801C92FC | `alAuxBusPull`, `alAuxBusParam` | both |
| `mainbus.c` | 0x801CA060-0x801CA1D0 | `alMainBusPull`, `alMainBusParam` | both |
| `sl.c` | 0x801CB190-0x801CB23C | `alInit`, `alClose`, `alLink`, `alUnlink` | all four |
| `heapinit.c` | 0x801CB240-0x801CB274 | `alHeapInit` | yes |
| `heapalloc.c` | 0x801CB280-0x801CB2C8 | `alHeapDBAlloc` | yes |
| `synstopvoice.c` | 0x801CBBE0-0x801CBC5C | `alSynStopVoice` | 31/31 |
| `synstartvoice.c` | 0x801CBC60-0x801CBCF4 | `alSynStartVoice` | 37/37 |
| `synsetpitch.c` | 0x801CBD00-0x801CBD90 | `alSynSetPitch` | **35/36** |
| `synsetvol.c` | 0x801CBD90-0x801CBE48 | `alSynSetVol` | 46/46 |
| `synsetfxmix.c` | 0x801CBE50-0x801CBEE0 | `alSynSetFXMix` | 36/36 |
| `synsetpan.c` | 0x801CBEE0-0x801CBF70 | `alSynSetPan` | 36/36 |

Nine of the twelve are pad-proved on both seams. The flush bets are
`mainbus.c`'s upper seam and the lower seams of `synstopvoice.c`,
`synsetvol.c` and `synsetpan.c`.

### A codegen fact: the delta assignment has to come first

All six `syn*` setters fill a parameter message with the same four or five
field stores. Writing them in the obvious order -- type, payload, next, delta
-- builds one instruction SHORT of the target and scores 10/36; moving the
`delta` line to the top of the block alone takes it to 36/36.

The mechanism is saved-register assignment. `drvr` and the payload argument
have one use each, so the tie is broken by order of first use, and the delta
expression is the only thing that mentions `drvr`. With delta last the payload
wins `$s1` and `drvr` gets `$s2`; with delta first it is the other way round,
which is what the ROM has. The same one-line move took all five matching
siblings from short-and-wrong to byte-exact, so this is a property of the
shape rather than a coincidence in one function.

### A third assembler-layer gap: mtc1 into an FP register wants a nop

`alSynSetPitch` is 35/36 with every word in the right order. The one missing
word is a nop at 0x801CBD20, right after the `mtc1` that moves the incoming
`f32` into `$f20`:

```
801CBD1C  mtc1  $a2, $f20
801CBD20  nop                      <- fixup_asm/as do not emit this
801CBD24  beqz  $v0, .L801CBD78
```

This is **not** the coprocessor-hazard rule `--sdk` already implements. That
one fires when the instruction after a coprocessor move reads the move's
destination; here the next instruction is a branch on an integer register and
`$f20` is not read until the `swc1` twenty words later, so GNU `as` sees no
hazard and inserts nothing. The period assembler evidently flushed an `mtc1`
into an FP register unconditionally.

Proposed rule, gated on `--sdk`: emit a nop after any `mtc1`/`dmtc1` whose
destination is an FP register, regardless of what the next instruction reads.

The diagnosis is safe because the five sibling setters are byte-exact with the
identical body; the only structural difference is the `f32` parameter.
Candidate kept at `notes/nearmiss/synsetpitch_35of36.c`.

### `__assert` is a stub

The object at 0x801CA030 is two words -- `jr $ra` and its delay nop -- and is
pad-proved with 8 bytes on each side. So every assert in libaudio really does
call a handler, and the handler returns without doing anything. Asserts here
cost two instructions and a call and have no effect. That is consistent with
`alHeapDBAlloc` showing `_DEBUG` off while `NDEBUG` is also off: three
independent switches, all read off the ROM rather than assumed.

### Where the ROM disagrees with the reference

**`alHeapCheck` is not at 0x801CB240.** That object is `alHeapInit`, and the
12-byte pad above it puts `alHeapDBAlloc` in its own object. The region map
had `heapcheck.c` at this address.

**`sl.c` does not contain the heap.** The map grouped `alInit`, `alClose`,
`alHeapInit` and the `alHeapAlloc` family as one object. The pads say
otherwise: `sl.c` is `alInit`/`alClose`/`alLink`/`alUnlink` and stops at
0x801CB23C.

**The whole `syn*` setter block was assigned in transposed pairs.** Corrected
in `notes/SDK_REGION_MAP.md` from the message-type immediates, which the ROM
spells outright.

**0x801CB9B0 is `alSynAddPlayer`,** not `alSynGetPriority`/`alSynFreeVoice`.
It is also *not* a caller of anything in `synthesizer.c` -- its only call is
`osSetIntMask`, twice.

**`ALAuxBus` carries its `ALFx` by value.** Its 0x4C bytes are the 0x20-byte
bus header plus exactly one 0x2C-byte `ALFx`, which corroborates the
reference's `ALFx fx[1]` rather than a pointer.

### Struct layout recovered this session

`ALMainBus` and `ALAuxBus` both carry `sourceCount` at +0x14, `maxSources` at
+0x18 and `sources` at +0x1C after the filter header -- read off both
constructors and both pull handlers. `ALFilter`'s tail is pinned by
`alFilterNew`: `inp`/`outp` are the halfwords at +0x0C/+0x0E and `type` the
word at +0x10. `ALLink` is pinned by `alLink`: +0x00 next, +0x04 prev.
`ALVoice` has `node` at +0x00, `pvoice` at +0x08, `priority` at +0x16 and
`unity` at +0x1A; its total size is **not** pinned, because nothing in this
range allocates one or indexes an array of them.

`AL_CACHE_ALIGN` is 15, read off both heap halves. The filter type ids are
read off the `alFilterNew` calls in `drvrnew.c`: resample 1, save 3, envmix 4,
fx 5, aux bus 6, main bus 7, with load's 2 the only one taken from the gap.

### `drvrnew.c` confirms as recorded

The unpadded run is 0x801C7EB0-0x801C86DC: `_init_lpfilter`, `alFxNew`,
`alEnvmixerNew`, `alLoadNew`, `alResampleNew`, `alAuxBusNew`, `alMainBusNew`,
`alSaveNew`, eight functions with no pad anywhere between them, and the
reference file holds exactly those eight in exactly that order. Nothing
contradicts it.

### Still uncarved in this range

`drvrnew.c` (8), `load.c` (4), `cents2ratio.c` (3), `resample.c` (2),
`synallocvoice.c` (2), `synaddplayer.c` (1), `synallocfx.c` (1) and the
`__assert` stub. `alSynAllocFX` at 0x801CBF70 is worth noting for whoever
takes it: it calls `alMainBusParam`, not `alAuxBusParam`.
