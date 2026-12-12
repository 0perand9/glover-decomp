# libaudio: what the four objects say, and what is still blocking three

`src/libaudio/{env,reverb,save,synthesizer}.c` are the N64 SDK's own audio
library. All four carry the SDK's names, signatures and struct layouts.

21 of their 24 functions are byte-exact **in the tree**. Three more --
`_frexpf`, `_doModFunc` and `alFxParamHdl` -- are byte-exact but cannot be
committed here, because each needs a change to `tools/fixup_asm.py` and
`tools/` is outside this work's commit scope. Both halves ship as patches
instead:

```
git apply notes/fixup_asm-sdk-hazards.patch      # the driver change
git apply notes/libaudio-three-functions.patch   # the C, replacing 3 pragmas
make verify                                      # 270be17b3c8da9b88a7b99c2a545b0bce16837f4
```

That pair has been run end to end. The C on its own does not verify -- three
missing nops shift 83% of the ROM -- so the two patches are one change.

The twenty-fourth function, `alFxPull`, is now **in the tree at 236/236**, so
`reverb.c` is a complete source file. It was a codegen question and not an
assembler one, and the diagnosis recorded here had the right site and the wrong
field width; see "The near-miss that was not an assembler problem" below.

## Where each object stands

| file | functions | in tree | with both patches | still open |
|---|---|---|---|---|
| `env.c` | 4 | 3 | 4 | -- |
| `reverb.c` | 8 | **6** | 8 | -- |
| `save.c` | 2 | 2 | 2 | -- |
| `synthesizer.c` | 10 | 10 | 10 | -- |

Each of the four objects owns its own `.rodata` run, so every assert string,
jump table and floating constant in `0x8010C480..0x8010C660` comes from the
sources rather than from a data splat. With the patches applied, `_frexpf`'s
1.0/0.5/0.5 pool and `_doModFunc`'s 2.0/4.0/1.0 pool are cc1's own rather than
a pragma's.

## Three amendments fixup_asm needs

`notes/fixup_asm-sdk-hazards.patch` is the exact change, against the
`tools/fixup_asm.py` that carries the first two `--sdk` hazard rules. With it
applied, `make verify` is byte-for-byte identical
(sha1 `270be17b3c8da9b88a7b99c2a545b0bce16837f4`) with all three functions as C
-- so the amendments regress nothing anywhere else in the ROM, including the
other three libaudio objects, `sprite.c`, the SDK libc, io, os and libgcc TUs.

Isolation matrix, LCS-aligned, `SDK=1 AS_OPT=-O2`:

| | as committed | +(a) | +(a)+(b) | +(a)+(b)+(c) |
|---|---|---|---|---|
| `_frexpf` | 49/56 | 49/56 | 53/56 | **56/56** |
| `_doModFunc` | 34/35 | 34/35 | **35/35** | 35/35 |
| `alFxParamHdl` | 122/124 | **124/124** | 124/124 | 124/124 |

### (a) The label regexes never matched cc1's labels, so rule 2 was dead code

`BR_LBL`'s target group and `LABEL` were both `[.\w]+`, which does not include
`$`. Every local label cc1 emits is `$L12:`, and every branch to one reads
`bgez $3,$L12`. So `labels` was always empty for compiler output, every
`labels.get(...)` returned `None`, and the divide-across-a-branch rule could
never fire. It was evidently written against the `.L801CA9DC` spelling in
spimdisasm's output rather than against cc1's.

Two characters each -- `([$.\w]+)` -- and `alFxParamHdl` goes 122/124 to a full
124/124 with nothing else changed. The rule's *logic* was right for that site.

### (b) Rule 1 must count the instructions cc1 already put in the gap

The rule as written only looks at the instruction immediately after the
compare, so it fires only when cc1 emitted the branch adjacent to the compare.
That misses the case where cc1 already scheduled a real instruction into the
gap. Four of the nine sites in the original table are that case:

```
ROM 0x801C9C8C   c.le.d $f0,$f2      cc1   c.le.d $f0,$f2
    0x801C9C90   addiu  $v0,$v0,1          addu   $2,$2,1
    0x801C9C94   nop                       .set   noreorder
    0x801C9C98   bc1t   .L801C9C80         bc1t   $L7
    0x801C9C9C    sw    $v0,0x0($a2)       sw     $2,0($6)
```

There is no `#nop` comment in cc1's output here at all -- cc1 considered the
hazard already covered by the `addu`. The ROM still has a nop, and the total
separation is 2, exactly as it is at the sites where the two nops are adjacent
to the compare.

So the invariant is about the *total* number of slots between compare and
branch, not about how many nops fixup emits: **2 when cc1 filled the delay
slot, 1 when it did not**, counting whatever cc1 already put there. Insert
`need - already_there` nops immediately before the branch. With
`already_there == 0` that is bit-for-bit the old behaviour, which is why the
five sites the rule already handled are unaffected.

Sites this adds: `_frexpf` 0x801C9C8C and 0x801C9CC0 (an `addiu` in the gap),
`_doModFunc` 0x801CB01C (a `mov.s` in the gap). All three are "filled delay
slot" sites, all three land on 2 total slots.

### (c) A nop before a `mul.d` whose producer is across a block boundary

This is the rule the old rule 2 was a special case of, and the old rule's
trigger -- "an FP divide in the delay slot" -- was coincidence. At 0x801CA9DC
the divide does arrive through the delay slot, but the dependence the nop
protects is the *fall-through* one:

```
0x801CA9C8  bgez  $v1, .L801CA9DC
0x801CA9CC   div.d $f2, $f0, $f2      taken path: writes $f2
0x801CA9D0  lui   $at, %hi(...)
0x801CA9D4  ldc1  $f0, %lo(...)($at)
0x801CA9D8  add.d $f4, $f4, $f0       fall-through path: writes $f4
.L801CA9DC:
0x801CA9DC  nop
0x801CA9E0  mul.d $f0, $f2, $f4       reads both
```

The measurement. Over the SDK library region 0x801BB700-0x801D3B60, take every
`mul.d` that reads a register written by the instruction immediately ahead of
it in the linear stream:

| | producer in the same straight-line run | producer across a boundary |
|---|---|---|
| adjacent, no nop | 40 | 0 |
| separated by one nop | 0 | 6 |

Zero exceptions in either direction. "Across a boundary" means the `mul.d` is
at a branch-target label (5 sites: 0x801C7F20, 0x801C8368, 0x801C9C84,
0x801C9E58, 0x801CA9E0) or the producer is a branch delay slot (1 site:
0x801C6028). Four further separated pairs are `mul.d` after `mul.d`, which the
existing unconditional multiply->multiply rule already covers.

It is `mul.d` only, and that is measured too: 0x801C1C90 and 0x801C1F90 are
both a `mul.s` at a branch target reading a register the immediately preceding
`add.s` wrote, with no nop between them. Widening (c) to any FP consumer is
wrong by 21 counterexamples in the same region -- `cvt.d.s`, `neg.s`, `div.s`,
`div.d`, `c.lt.s`, `trunc.w.d`, `mov.s` and `mul.s` all sit adjacent to a
dependent producer at a label with nothing between them. The guide's existing
`_loadOutputBuffer` counterexample (`cvt.s.d` then `mul.s`, 134/134) is one of
those 21.

The first formulation tried and rejected was a coprocessor-load rule --
`lwc1`/`ldc1` followed by a use. In this region that is 103 adjacent against 2
separated, and the 2 separated are 0x801C9C7C and 0x801C9E50, i.e. the two
`ldc1 $f4` / `mul.d` pairs above. Discriminating on "the use is at a label"
splits it 103/0 against 0/2, which is what pointed at (c).

### Why the period assembler would do this

Both (b) and (c) are the same shape: the assembler was conservative exactly
where it could not see, or could not move, the neighbouring instruction. (b)
flushes the FP-condition hazard to two slots whenever cc1 handed it a branch
inside `.set noreorder` -- the one case where it cannot schedule anything
itself. (c) inserts the multiply's operand-hazard nop only when the producer is
on the far side of a label or inside a delay slot -- again the two cases where
it cannot reorder. Where it had freedom, it emitted nothing, which is why the
40 and the 103 are adjacent. This is a model, not a measurement; the counts
above are the measurement.

## The near-miss that was not an assembler problem: CLOSED, 236/236

`alFxPull` was recorded here at 235/236 with one differing word at 0x801CA7E0,
`sll`/`srl` in the ROM against `sll`/`sra` built. It is now in the tree as C
and `reverb.c` is a complete source file. The 235/236 candidate itself was
never preserved, so this was a fresh derivation; the note below is kept because
the diagnosis recorded here was half right and half wrong, and the wrong half
is the instructive part.

Right: the word is `_SHIFTL(output, 0, N)` in the final `aDMEMMove` and
`output` is an `s16` local holding `AL_AUX_R_OUT`.

Wrong: `N` is not 16. **aDMEMMove's source field is 24 bits**, which
`alResamplePull` shows in plain sight (a `lui 0xFF` / `ori 0xFFFF` mask at
0x801CA22C) and which this site had been read as evidence *against*. With the
24-bit mask, combine drops the sign half of the extension and leaves a bare
zero-extension -- `sll 16` / `srl 16`, the ROM's word. With a 16-bit mask it
keeps the sign extension and gives `sra`, which is exactly the one word that
was stuck. The same variable still folds to a plain `ori 0x800` in the gain
`aMix` one block earlier, because *that* macro's field really is 16 bits: one
variable, two field widths, two different lowerings, and the ROM has both.

That also explains why the five recorded attempts all moved it the wrong way.
Every one of them was made against the 16-bit macro, where `u16` makes the
mask a no-op and gcc folds the whole word away.

The second thing needed was three instructions, not one: the tap coefficients
go to `aMix` through a `(u16)` cast. Each of the three blocks carries a spare
register-to-register move between the `lh` of the `s16` field and the `andi
0xFFFF` that masks it -- 0x801CA648, 0x801CA6A8, 0x801CA744 -- with the branch
testing the loaded value and the mask reading the copy. That copy is the HImode
conversion; without the cast the mask happens in place.

One thing the ROM says that reads like a slip in the original, recorded because
it is in the ROM twice over: the loop-carried `prev_out_ptr` is set from a
POSITIVE index, `&r->input[d->output]` (`addu $fp` at 0x801CA780), while
`out_ptr` two lines above is built from the negative one (`subu $a0` at
0x801CA5E0) out of the same two values.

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

`_getRate` corroborates this from a second direction now. Its `0x801C9E50`
site is the exact instruction sequence as `_frexpf`'s `0x801C9C7C` site, down
to the register numbers (`ldc1 $f4` / nop / `mul.d $f2,$f2,$f4` at a loop
head), which is what the two functions sharing a `for (; x >= 1.0; x *= 0.5)`
loop looks like. Whatever object `_getRate` ends up in, its `_frexpf` is the
same source.

**`ALSynConfig::fxType` is a `u8`.** `alSynNew` tests it with `lbu 0x1C`, and on
a big-endian target byte 0 of a word is the top byte; gcc picks byte 3 when it
narrows a 32-bit field, so this is a real one-byte field.

**`ALLowPass` really has `fc` and `fgain` as two adjacent halfwords.**
`tools/MATCHING_GUIDE.md` records `_filterBuffer`'s `lhu 0x2(lp)` as a narrowed
masked load of the 32-bit field at +0x00. It is not: +0x00 is `fc` and +0x02 is
`fgain`, and the gain is what `aPoleFilter` wants. The two spellings are
indistinguishable in the emitted code because `_SHIFTL` masks to 16 bits either
way, so the match does not discriminate -- but the struct does.
`alFxParamHdl`'s `FX_LPFILT` arm now settles it independently: it writes the
halfword at +0x00 of the `ALLowPass` and then calls `_init_lpfilter`, so +0x00
is the field a caller sets and +0x02 is the one the filter builder derives.
(The guide's companion claim about `lbu 0x2F` **is** right: `first` is a 32-bit
field at +0x2C and the byte load is `aPoleFilter`'s 8-bit mask.)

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

Nothing in the three functions added here moves that question either way.
`alFxParamHdl` and `_doModFunc` hold no asserts, and `_frexpf` holds no line
numbers of any kind.

## Codegen facts these three proved

* **gcc 2.7 lowers a double multiply by 2.0 to `add.d x,x,x`.** `alFxParamHdl`'s
  chorus-rate arm is `(v/1000) * 2.0 / rate` and the ROM has `add.d $f0,$f0,$f0`
  where a pooled 2.0 and a `mul.d` would fit in the same space. It is not an
  artefact of 2.0 being unpoolable: `_doModFunc`, later in the same file,
  pools a real 2.0 for a comparison.
* **A double-width intermediate has to be spelled back down to `f32`.**
  `_doModFunc` ends `val -= RANGE/2; return d->rsgain * val;` with `val` an
  `f32`, which is `cvt.s.d` then `mul.s`. Writing the same arithmetic as one
  expression -- `return (val - RANGE/2) * d->rsgain` -- keeps everything in
  double and costs four words, a `mul.d` and a trailing `cvt.s.d` instead of a
  `cvt.s.d` and a `mul.s`.
* **A store the source performs once can appear twice in the ROM.**
  `_doModFunc`'s `d->rsval = (cond) ? a : b` emits one `swc1` per arm, and cc1
  puts each in a different branch's delay slot: 0x801CB000 (the else value, in
  the wrap test's slot) and 0x801CB02C (the then value, sunk into the *next*
  branch's slot). Reading the pair as two source statements invites a spurious
  second assignment.
* **Two 0.5 pool entries are one source constant used twice.** `_frexpf`'s pool
  at 0x8010C4D8 is 1.0, 0.5, 0.5 because cc1 pools per `li.d` and the function
  writes `*= 0.5` and `< 0.5` in separate loops. Nothing in the source is
  duplicated.

## Build mechanics these objects need

* **`FIXUPFLAGS := --sdk`** and `-march=mips2 -G 0` on the assembler, as for
  `libsprite/sprite.c`.
* **`--no-construct-floats`** on the assembler, which is new and specific to
  these four. cc1 emits every `f64` constant as a `li.d`, and GNU `as` builds
  one inline from two `mtc1`s whenever the low word is zero -- true of 0.5, so
  `_timeToSamples`'s 0.5 came out as `lui`/`mtc1`/`mtc1` where the ROM has a
  pooled `ldc1`. The flag makes `as` pool every `li.d`. It does not affect
  `li.s`: `fixup_asm --sdk` has already expanded those inline, so `as` never
  sees one. `_frexpf` is the loudest case, and instructive about scores:
  without the flag each of its three pooled `ldc1`s becomes a `lui`/`mtc1`/`mtc1`
  triple, +1 word each, which exactly cancels the three nops the function was
  missing. The length comes out right -- 56 words, no length error reported --
  and the LCS score is 43/56 instead of 49/56. A function that is the correct
  length is not therefore correctly shaped.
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
Candidate kept at `notes/history/nearmiss/synsetpitch_35of36.c`.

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

## Third session: the tail of the range, and a hazard rule that was half written

Seven objects carved out of what was left, plus one assembler-layer finding
that closes `alSynSetPitch` and is worth more than the function.

### A fourth assembler-layer gap, MEASURED and then proved ROM-wide

`notes/history/LIBAUDIO.md` already proposed a rule for `alSynSetPitch`'s missing nop
at 0x801CBD20: "emit a nop after any `mtc1`/`dmtc1` whose destination is an FP
register, regardless of what the next instruction reads." **That rule is wrong,
and the ROM says so 147 times.**

Over the SDK library region 0x801BB700-0x801D4200, every `mtc1`, classified by
whether anything reads the destination -- counting the double-register pair, so
`mtc1 $zero,$f1` followed by `c.le.d $f0,$f4` counts as a read of `$f0/$f1`:

| | next insn reads the destination | nothing reads it |
|---|---|---|
| adjacent, no nop | 18 | **147** |
| separated by one nop | 180 | 3 |

The 18 in the top-left are an artefact of the classifier, not exceptions: they
are the second half of a `li.d` pair (`mtc1 $at,$f0` then `mtc1 $at,$f1`),
where the "reader" is itself the other `mtc1`. So the plain hazard -- next
instruction reads the destination -- is honoured 180 times out of 180, which is
the rule `as -march=mips2` already implements. And an `mtc1` nothing reads is
*not* flushed: 147 against 3.

The three exceptions are the whole of the finding:

```
801C95C0  mtc1 $v0,$f12 / nop / jal _getVol      ($f12 is the FP arg register)
801CBD1C  mtc1 $a2,$f20 / nop / beqz             (alSynSetPitch)
801CF168  mtc1 $v0,$f4  / nop / bgez
```

All three are an `mtc1` followed by a **branch or jump whose delay slot the
compiler filled** -- which is exactly the condition pass 1c already tests. The
bug was never in the model. `COPMOVE` reads

```
COPMOVE = re.compile(r'^\s*(mfc1|dmfc1|cfc1|mfc0|cfc0)\s+(\$\w+)\s*,')
```

i.e. moves *out of* a coprocessor only. Pass 1c has therefore never seen an
`mtc1` in its life, which is why 0x801C95C0 gets its nop (env.c's site is an
`mfc1`... no: it is an `mtc1`, and env.c is byte-exact *because that site's nop
comes from somewhere else*, see below) and 0x801CBD1C does not. Adding
`mtc1|dmtc1|ctc1|mtc0|ctc0` to the alternation is the entire change.

**The evidence is a full linked verify, not a harness score.** With the regex
extended and `alSynSetPitch` compiled as C, `make verify` is byte-for-byte
identical at sha1 `270be17b3c8da9b88a7b99c2a545b0bce16837f4`. That exercises
every TU in the tree -- the 15 other libaudio objects, `sprite.c`, the libc,
io, os, gu and libgcc objects and all of the game's own code -- so the widened
rule regresses nothing anywhere, and `alSynSetPitch` goes 35/36 to **36/36**.

Shipped as a patch pair, because `tools/` is outside this work's commit scope
and the C does not verify without the driver change:

```
git apply notes/fixup_asm-mtc1-hazard.patch     # the one-line regex widening
git apply notes/libaudio-synsetpitch.patch      # the C, replacing the pragma
make verify                                     # 270be17b...
```

Both `git apply --check` clean against this commit.

The model this supports is the one pass 1c already states: the period assembler
demanded one more instruction of separation than GNU `as` whenever it was the
*compiler* and not the assembler that placed the delay slot -- because that is
the one case where it could not schedule anything itself. Direction of the
coprocessor move never mattered.

### `__assert` is now C, and both its seams are proof

The two-word stub at 0x801CA030 is `src/libultra/debug/assert.c`, 2/2. Pad-
proved both sides: two zero words below (0x801CA028, 0x801CA02C) and two above
(0x801CA038), and in each case the word above the pad is the previous object's
own *filled* `jr $ra` delay slot, so neither is the lone-zero-word case
`check_boundaries` now reports as SLOT. Which archive owned the object is still
not settled by the ROM; it sits between two libaudio objects, and the reference
decompilations keep `__assert` in a `debug/` directory of its own, which is
where the file is placed. Nothing in the build depends on the choice.

### env.c is ONE object of seven functions, and my rodata-alignment argument was wrong

The section above, "Things the ROM says that the reference does not", claims
`_getRate` and `_getVol` are separate objects outside `env.c`, and rests that
on a rodata-alignment argument. **Retracted.** The argument does not survive
the arithmetic it is made of, and the correct reading has now been proved by a
full linked verify.

The claim was: `env.c`'s own pool at `0x8010C4D8` is 8-aligned but not
16-aligned, so it cannot begin a section; `_getRate`'s log2 table at the
16-aligned `0x8010C4F0` therefore starts a new object. The error is that the
second half does not follow from the first. `env.c`'s pool is three doubles --
1.0, 0.5, 0.5 -- which is 0x18 bytes, and

```
0x8010C4D8 + 0x18 = 0x8010C4F0
```

exactly. The log2 table lands on a 16-byte line because the run in front of it
happens to end on one, not because a section starts there. Every "every rodata
section start in this region is 16-aligned" observation is still true and still
useless here: it is a necessary condition, not a sufficient one, and this is
the case that shows the difference.

**What is actually there.** One translation unit, `0x801C9300-0x801CA028`,
seven functions in this order:

```
alEnvmixerPull  alEnvmixerParam  _pullSubFrame  _frexpf  _ldexpf
_getRate  _getVol
```

owning the whole `.rodata` run `0x8010C480-0x8010C580`.

**The evidence is a full `make verify`.** Built as one file, with the yaml's
`c` segment extended to `0xCB028` and its `.rodata` subsegment to `0xD580`, the
ROM comes out byte-for-byte identical at sha1
`270be17b3c8da9b88a7b99c2a545b0bce16837f4` -- 842 words of `.text` and 0x100
bytes of `.rodata`, all of it from the source. Shipped as a patch pair, because
it needs one `tools/` amendment and `tools/` is outside this work's scope:

```
git apply notes/history/patches/fixup_asm-mulmul-label.patch   # the driver change
git apply notes/libaudio-env-onefile.patch     # env.c + glover.yaml
make verify                                    # 270be17b...
```

Measured precisely: the env.c change needs **only** that patch. It was verified
a second time with `notes/fixup_asm-mtc1-hazard.patch` reverted and came back
identical, so the two amendments are independent and can land separately.

**The mechanism, which is the part no split reading explains.** `_frexpf` and
`_ldexpf` are `__inline__` and *not* `static`. gcc 2.7 emits an out-of-line
copy of a non-static inline in source position **and** inlines every call. That
is exactly what the ROM holds: two function bodies that no `jal` anywhere
reaches, while `_getRate`'s `_frexpf` call is open-coded -- with `ex` forced to
memory at `0x40($sp)` because the inlined call took its address -- and its
three `_ldexpf` calls are constant-folded into the pooled 2^30, 16.0 and 2^30.

Both halves of that are measured, not assumed: cc1-sn0001 at `-O2` does **not**
inline an ordinary static (a static helper called once still gets a `jal`), and
`static __inline__` inlines but emits no out-of-line body, which loses
`_ldexpf`'s nine words at `0x801C9D00` outright.

This also disposes of the oddity the previous session recorded and could not
explain -- "`_frexpf` survives in `env.c` with no caller anywhere in the ROM".
It has a caller. The caller is `_getRate`, in the same file, and the call is
inlined.

**The old reading is not refuted by byte counts, and that is worth saying
plainly.** The three-function carve also assembles byte-exact (202/202 words,
0x90/0x90 of rodata); a candidate is kept at
`notes/history/nearmiss/cents2ratio_202of202_REJECTED_BOUNDARY.c`. Both readings
reproduce the bytes. What separates them is that the one-file reading explains
two uncalled function bodies and the split reading has to leave them as an
accident, and that the one-file reading needs no boundary the padding oracle
cannot see.

**So `audio/cents2ratio.c` is not an object in this ROM** and
`notes/SDK_REGION_MAP.md`'s row for `0x801C9D00-0x801CA028` is wrong. Do not
carve it.

### A fifth assembler-layer gap: the multiply nop must cross a label

`_getRate` ends its square-and-multiply loop with the multiply in the back
edge's delay slot and opens the next block with another multiply:

```
801C9F38  bnez  $a0, .L801C9F28
801C9F3C   mul.d $f0,$f0,$f0      producer, in the delay slot
801C9F40  nop                     fixup_asm does not emit this
801C9F44  mul.d $f2,$f2,$f2       consumer, AT the branch target
```

Pass 1b walks forward from the producer over `SKIPPABLE` lines and stops dead
on the `$L44:` label; pass 1b2 walks backward from the consumer and stops on
the same label. Neither fires, the object comes out one word short, and
`_getRate` reads 159/160.

The measurement, over the whole ROM's `.text`: take every FP multiply followed
by another within one slot, and split on whether the pair crosses a basic-block
boundary.

| | straight-line | across a boundary |
|---|---|---|
| adjacent, no nop | 0 | 0 |
| separated by one nop | 45 + 67 | 2 |

114 pairs, every one of them separated, **none adjacent**, in the SDK region
and in the game's own code alike. So letting the walk cross a label can never
over-insert: the ROM contains no back-to-back multiply pair for it to insert
one wrongly into. Confirmed inert a second way -- every `.c` in `src/` compiled
with cc1-sn0001 and run through both the committed and the patched driver
produces byte-identical `.s`.

### Struct and codegen facts from the tail objects

* **`AL_ADPCM` is 0, not 2.** `alLoadNew` sets `$a3` with
  `addu $a3, $zero, $zero` at `0x801C84D0`, three instructions before the
  `jal`, filling the delay slot with a spill. The earlier note here recorded
  this as 2 "taken from the gap rather than from an immediate"; it is spelled
  out in the ROM, and it is zero. The id nothing ever passes is 2.
* **Three `abi.h` command fields are 24 bits, not 16** -- `aDMEMMove`'s source,
  `aClearBuffer`'s DMEM address and `aLoadADPCM`'s count. `reverb.c`,
  `auxbus.c` and `mainbus.c` could not see it because every one of their uses
  passes a constant, which folds identically at either width; `load.c` and
  `resample.c` pass computed values and the `lui 0xFF`/`ori 0xFFFF` mask is in
  the ROM in plain sight.
* **A new lead on `alFxPull`'s 235/236.** Its one bad word at `0x801CA7E0` is
  the `sll`/`srl` of an `aDMEMMove` source. A 24-bit mask COLLAPSES to a bare
  zero-extension when gcc already knows the operand has no bits above 15 -- so
  the pair (24-bit field, *unsigned* 16-bit `output`) may be what the ROM
  wants. The earlier `u16` attempt was made against the 16-bit macro, where it
  folded the whole word away instead. Untested; recorded, not acted on.
* **`ALLoadFilter` is 0x48 bytes and the recovered layout hits it exactly.**
  Its `loop` member must be `ALRawLoop` and not `ALADPCMloop`: an embedded
  ADPCM loop would put the struct at 0x68, and 0x48 is pinned by `alSynNew`.
* **`ALVoice`'s total size is still not pinned.** Nothing in
  `0x801CBA00-0x801CBBDC` allocates one or indexes an array of them. Settling
  it needs evidence from outside this range.

### The four outstanding patches compose

All four apply clean against this commit and were run together end to end: with
`fixup_asm-mulmul-label`, `fixup_asm-mtc1-hazard`, `libaudio-env-onefile` and
`libaudio-synsetpitch` all applied, `make verify` is byte-for-byte identical at
sha1 `270be17b3c8da9b88a7b99c2a545b0bce16837f4`.

```
git apply notes/history/patches/fixup_asm-mulmul-label.patch
git apply notes/fixup_asm-mtc1-hazard.patch
git apply notes/libaudio-env-onefile.patch
git apply notes/libaudio-synsetpitch.patch
make verify                                 # 270be17b...
```

The two pairs are also independent of each other -- each was verified with the
other pair reverted -- so whoever lands them can take either pair first. Between
them they turn four more functions into C: `_ldexpf`, `_getRate` and `_getVol`
(as part of the one-file `env.c`) and `alSynSetPitch`.

### drvrnew.c: six of eight, and a fifth gap that is NOT an assembler gap

> **SUPERSEDED 2026-12-07: all eight are C and the object is 523/523 under
> `cc1-sn0001`. There is no compiler gap here.** The section below diagnosed
> the one word as `lp->fc >> 1` meeting a `simplify_shift_const` that differs
> between this cc1 and the SDK's. The premise that was wrong is the *source
> expression*, which had been read back off the ROM's `lh` / `sra 1` as a
> shift by one. The cutoff is scaled by the Q14 one and taken back down as a
> Q15 product, `(lp->fc * SCALE) >> 15` with `SCALE` 16384 -- the same
> constant the next two statements use. Written that way combine cancels the
> left shift against the right one while the operand is still the
> sign-extended load and emits exactly `lh` / `sra 1`; written `>> 1` the
> narrowing into the `s16` is folded into the shift and gives the three
> instructions every compiler in `tools/` gave. One edit, measured on the
> whole object: 525 words before, 523/523 after, no other word moved.
> `notes/history/patches/REJECTED-fixup_asm-sdk-narrow-shift.patch` is therefore moot (the
> rule it proposed would have hidden a wrong source line), and the statement
> in `tools/MATCHING_GUIDE.md` that "`cc1-sn0001` is not exactly the compiler
> that built those objects" has lost its only evidence. The yaml surgery the
> section calls trap-rich (a `.rodata` run at 0xD440 with `--pad-rodata16`,
> a `.data` run at 0xF5420 cut out of `main_data_a`) was done and verified
> from a clean split. What follows is kept as the record of the dead end.

`src/libaudio/drvrnew.c` is carved, which completes the libaudio tail -- every
object in 0x801C7EB0-0x801CBF70 is now a source file. Six constructors are
byte-exact in the tree: `alEnvmixerNew` 46/46, `alLoadNew` 44/44,
`alResampleNew` 35/35, `alAuxBusNew` 23/23, `alMainBusNew` 23/23, `alSaveNew`
17/17.

`_init_lpfilter` (39/41) and `alFxNew` (289/294) keep their pragmas for **one
word each, and it is the same word twice**: `lp->fc >> 1`, a signed 16-bit
field shifted right by one. The ROM has `lh` then `sra r,r,1`; cc1 emits `lhu`
then `sll 16` / `sra 17` -- combine's `simplify_shift_const` folding the sign
extension into the shift, which is not cost-checked and comes out one word
*longer*. The built object is 525 words against the ROM's 523.

Ruled out as a spelling question: six source forms (plain, `(s16)` cast,
`(s32)` cast, `s32` temp, `>>=`, `volatile` read) all give the merged form, and
so do all six compilers under `tools/`. The only C that yields the ROM's two
instructions is a *variable* shift count, which no plausible source here has.

**Read this before landing
`notes/fixup_asm-sdk-narrow-shift.patch`.** The pass works and I proved it
safe -- with it applied and the tree otherwise untouched, `make verify` is
byte-for-byte identical, so it moves nothing in any of the 22 `--sdk` TUs
currently compiled. But it is a **different category** from fixup_asm's four
hazard rules. Those model an assembler: they insert nops, they can only
lengthen, and the mechanism is a documented pipeline hazard. This one rewrites
instructions and deletes a word, and what it compensates for is a **compiler**
difference. Putting that in an assembler-layer tool is papering over a cc1
version difference at the wrong layer.

The honest reading: these objects were built by a gcc 2.7.2 very close to but
not identical with `cc1-sn0001` -- the other six functions in the same object
are byte-exact under it, interleaved parameter-save prologue and all, so it is
nearly right, and none of the six compilers we have is the one. The clean fix
is to find that compiler. The pass is a safe stopgap; label it as one, and
delete it if the right cc1 turns up.

The all-C candidate is at `notes/history/nearmiss/drvrnew_allC_523of523.c`, whose
header lists the two glover.yaml subsegments still needed -- a `.rodata` run at
0xD440 (with a `force_not_migration` tail pad, as `save.c` needs) and a `.data`
run at 0xF5420 that requires cutting the large `main_data` segment in three.
That integration was deliberately not attempted, because the tool patch cannot
land from this scope and the yaml surgery would have had to be reverted.

Two more facts worth keeping from this object:

* **`_init_lpfilter` is `inline` in gcc's C89 sense** -- body emitted
  out-of-line *and* expanded into `alFxNew`. Excluded the alternative: in
  `alFxNew` the pointer is loaded from `d->lp` exactly once, at 0x801C8300, and
  all fourteen accesses go through that register; writing the block against
  `d->lp` as source text reloads it at every statement because the stores kill
  the load. Plain `inline` also puts the standalone copy FIRST, which is the
  ROM's order; `static inline` suppresses it. This is the third independent
  sighting of the non-static-inline mechanism in libaudio, after `_frexpf` and
  `_ldexpf` in `env.c`.
* **`alEnvmixerNew` initialises `lratm`/`lratl` twice and `rratm`/`rratl`
  never** -- 0x801C8468-0x801C8474 is `sh 0x26` / `sh 0x24` repeated verbatim,
  and +0x2A/+0x2C are never written. The SDK's own copy-paste slip. All four
  stores are required by the ROM, so the duplicate pair stays in the C.

### sizeof(ALVoice) is 0x1C, pinned from outside the syn* block

Two sessions left this open because nothing in 0x801CB9B0-0x801CBF70 allocates
an `ALVoice` or indexes an array of them. The sequence layer settles it: the
only caller of `alSynAllocVoice` in the ROM, at 0x801C0608, builds the call's
second argument as `addu $a1, $s2, $t2` at 0x801C060C over a base reloaded each
pass, so `$s2` is the byte offset into the voice array -- and `$s2` advances by
`addiu $s2, $s2, 0x1C` at 0x801C0624, in the back edge's delay slot. 0x1C is
exactly the recovered layout with no tail padding.

**The trap here**: `addiu $s0, $s0, 0x134` two instructions earlier, in the
same loop, is a *different* array -- the caller's own per-voice record, reached
through a base in `$s5` and written with `sb $zero, 0xC5`. Reading 0x134 as
`ALVoice`'s size is the obvious mistake and it is wrong.

That same caller corroborates `ALVoiceConfig` from a second site, outside the
object it was recovered from: `sh 0x90` (priority), `sh 0x92`, `sb 0x94` --
same three offsets, same three widths.
