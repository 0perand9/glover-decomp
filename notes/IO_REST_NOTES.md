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
  has the same shape at `func_801CEDB0`, which was already known — expect one
  per non-returning function.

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
  `viMgrMain` in C will reproduce it.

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

## Still blocked, and on exactly what

Both are **byte-exact already**, measured with `SDK=1 AS_OPT=-O2`, and both are
held back only by `.bss` placement:

| function | score | static it needs |
|---|---|---|
| `osSpTaskLoad` (`io/sptask.c`) | **131/131** | `static OSTask tmpTask;` at 0x802AD630 |
| `viMgrMain` + `osCreateViManager` (`io/vimgr.c`) | not measured | seven statics, 0x802AD670–0x802AE890 |

The blocker is structural and is **not** this range's to fix. `glover.yaml` has
**no `bss` subsegments at all**, so `.main_bss` receives nothing and starts at
0x801F567D immediately after `.main`. A C object that declares a static lands
its `.bss` at that address, not at 0x802AD630, and the reference in the
instruction stream is then wrong. Placing one requires accounting for the
~0xB8000 bytes of `.bss` below it with filler `bss` subsegments — a change to
the whole ROM's bss layout, shared with every other subsystem.

Note the distinction that made `io/aisetnextbuf.c` and `io/vi.c` landable:
**cc1-sn0001 emits an explicitly zero-initialised static as `.data`/`.byte 0`,
not as `.bss`.** Those two objects' state is therefore loaded data, inside
`main_data`, and carves as an ordinary `.data` subsegment. `tmpTask` and the VI
manager's statics are uninitialised (`.lcomm`), live above `main_data`'s end,
and are genuinely `.bss`.

`io/vimgr.c` is worth a note of its own even unmatched: its seven statics are
**contiguous and in declaration order**, which is independent corroboration of
the TU grouping —

    0x802AD670  retrace (u16, viMgrMain's own static)
    0x802AD678  viThread          (0x1B0)
    0x802AD830  viThreadStack     (0x1000, and osCreateThread is passed
                                   0x802AE830 as the stack top, which is
                                   exactly where the next static begins)
    0x802AE830  viEventQueue      (0x18)
    0x802AE848  viEventBuf[5]     (0x14)
    0x802AE860  viRetraceMsg      (type 13 = OS_MESG_TYPE_VRETRACE)
    0x802AE878  viCounterMsg      (type 14 = OS_MESG_TYPE_COUNTER)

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
