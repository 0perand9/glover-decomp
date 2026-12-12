# Translation-unit map from the rcsid stamps

> **Correction (owner ruling, 2026-12-09):** the 12 bytes this note calls a
> "build stamp" in front of each `$Revision:` pair are linker debris in the
> gap before a 16-aligned object, not part of the file's `.rodata`
> (`notes/LINKER_FILL.md`; HANDOFF.md, fifth ruling). A run is `[pair,
> next pair)` less that debris. The measurements below stand; the reading of
> those 12 bytes does not.


Every source file **of the game itself** emits the same pair of rcsid strings,
`$Revision: 1.17 $\0$Revision: 1.49 $\0` (0x24 bytes), into its own `.rodata`
run. Scanning `baserom.z64` for that pair finds **55** of them, every one
16-byte aligned, and each stamp bounds one file's rodata.

> **Scope limit — read this before using the table.** An earlier version of
> this file called 55 "a count of the source files". That is wrong. The stamp
> comes from a header the game's own sources include and the **N64 SDK
> libraries do not**, so the table covers `.text` only up to about
> `0x801BB9AC` and says nothing above it. The last stamp is #50 at ROM
> `0xCF40`; its first literal at `0x8010BF64` is referenced by
> `func_801BB9AC`, which is where that file begins. Everything above is
> library code emitting no stamp at all — and it is a large fraction of
> `.text`. Use the assert-name oracle below there instead.
>
> The SN object-record oracle is **sparse** in that region: no record anywhere
> between `0x801BB710` and `0x801D3B38`, 96 KB of `.text`. But note the
> endpoint — **`0x801D3B38` IS the first record's address**, not merely the end
> of the gap. Three exist, at `0x801D3B38`, `0x801D419C` and `0x801D41CC`, and
> two of `libc`'s seams are record-proved because of them. An earlier version
> of this file said the oracle was "dead" here, which is wrong: it is silent
> across the middle and available again at the top.

Generate this table with:

    python -c "import re;rom=open('baserom.z64','rb').read();
    print([hex(m.start()) for m in re.finditer(rb'\$Revision: 1\.17 \$\x00\$Revision: 1\.49 \$\x00',rom)])"

## The rule holds — confirmed, but state it in the right units

The table below lists the address of the **`$Revision:` pair**. The pair is not
the head of the run: every file's `.rodata` section begins with a 12-byte build
stamp, *then* the 0x24-byte pair, then its literals. So

    a file's .rodata section = [pair - 0xC, next_pair - 0xC)   <-- NOT A DEFAULT
    its first literal        = pair + 0x24
    a file with no literals  = exactly 0x30 bytes, which is why a 0x30 gap
                               between consecutive pairs means "stamp only"

> **Do not act on the first line without reading the next section.** It holds
> on the runs where it was checked and is **false on run 35**, where those
> twelve bytes are the *previous* object's pool literals. Cutting there makes
> a function unmatchable by construction. Cut at the pair unless you have
> checked.

Taking the run as `[pair, next_pair)` gives the right *size* but misattributes
the 12 bytes at each end. Checked on run 23 (`code_8014A5C0`): build stamp
`0x7434..0x7440`, pair `0x7440..0x7464`, first literal `D_80106464` at `0x7464`
used by `func_8014A5C0`, last literal `0x75F0`, then the next file's build
stamp at `0x75F4` and its pair at `0x7600`. Same shape on run 34
(pair `0x99D0`, first literal `0x99F4` = `D_801089F4`, referenced by
`func_80180A80`, the first function of that object).

### But `pair - 0xC` is NOT a safe place to cut, and run 35 disproves it

Corrected while executing the `code_80181A40` split. The 12 bytes before a
pair are a build stamp **on the runs where they were checked**, and that is
not all of them:

| run | `pair - 0xC .. pair` | what is actually there |
|---|---|---|
| 23 | `0x7434..0x7440` | build stamp |
| 34 | `0x99C4..0x99D0` | twelve zero bytes |
| 35 | `0x9B94..0x9BA0` | **`func_80181DC8`'s last two pool literals** (`255.0f` at `0x9B94`, `2147483648.0f` at `0x9B98`) plus one word of zero pad |

`0x80108B94` and `0x80108B98` are loaded by adjacent `%hi`/`%lo` pairs inside
`func_80181DC8`, which lives at `0x80181DC8` — in the object *below* run 35.
So for run 35 the section genuinely starts at the pair, and the "convention to
follow from here on" stated below (cut at `pair - 0xC`) would have moved two of
the lower object's own constants into the upper object. That is not a cosmetic
mis-cut: it makes the lower object's rodata non-contiguous and the lower
object's `func_80181DC8` unmatchable by construction.

**So: `pair - 0xC` is a hypothesis to be checked per run, never a default.**
Check it by asking whether any function *below* the boundary references the
twelve bytes; if any does, cut at the pair. The `.align 3` argument points the
same way — the pair is always 16-aligned and `pair - 0xC` is always 4 mod 8 —
so cutting at the pair is both safer and simpler, and `code_80188F90` and both
halves of the parser now do it. This also means the "0x30 bytes before the
first literal" arithmetic is a *size* claim about the pair plus a stamp, and
must not be turned into an *address* claim about where a section starts.

### Carved `.rodata` subsegments need NOT be consistent about the head

`code_801425D0`'s declared range starts at its first literal (`0x6F74` =
pair + 0x24), `code_8014A5C0`'s starts at the build stamp (`0x7434` =
pair − 0xC), and `code_80188F90`'s starts at the pair itself (`0xA4F0`),
leaving its own build stamp at `0xA4E4` inside `code_80181A40`'s declared
range. All three verify, and that is not luck: the subsegment list is only a
partition of contiguous ROM bytes into named sections, so the ROM is identical
wherever the names are cut, provided the bytes stay in ascending order and no
`.align` inside a piece causes padding (see the `4 mod 8` rules in
`glover.yaml`).

Where the choice *does* matter is `migrate_rodata_to_functions`: splat migrates
a rodata symbol into the referencing function only when the symbol lies in a
`.rodata` subsegment of the same `c` segment. The build stamp and the pair are
referenced by nothing, so they can never be migrated and must be emitted by a
hand-placed pragma (see the trap below).

**Convention to follow from here on:** a `.rodata` subsegment that claims to
be an object's rodata should start **at the pair** and end at the next
object's pair. The earlier version of this line said `pair − 0xC` "because
that is genuinely where the object's section starts"; that is true only on the
runs where the twelve preceding bytes really are a build stamp, and run 35
shows they can instead be the *previous* object's literals — see the table
above. Cutting at the pair is also the only choice that keeps the piece
16-aligned, so `.align 3` resolves the same section-relative as absolute.
Do not "fix" `code_801425D0` or `code_80188F90` to match — the churn buys
nothing and every re-layout risks the ROM.

Confirmed by mapping all 50 runs in the first region to their referencing
functions: the function address space partitions across the runs almost
perfectly monotonically. Four independent stamp+0x24 confirmations were checked
by hand while carving `code_80188F90` (runs 18, 32, 33, 34), plus the original
`code_801425D0` case.

**The two apparent exceptions were not exceptions — both declarations are
simply partial.**

- `code_80139D70`'s declared `.rodata` starts at ROM `0x6C00`, but its run's
  real head is the stamp at `0x6BA0`, and `func_80139D94` references
  `D_80105BC4` = `0x6BC4` = stamp + 0x24. The literals from `0x6BC4` to
  `0x6C00` belong to the same object and are still sitting in `main_rdata`.
  It links because the pieces are adjacent.
- `code_80181A40`'s declared rodata starts at `0x9AA0`, mid-run; its run's head
  is the stamp at `0x99D0`.

## A second, independent seam oracle

SN's toolchain left fragments of its own object records in `.text` at object
boundaries. `code_80188F90`'s two seams carry `_imp_??_` at `0x80188F88` and
`@streamb` at `0x8018A9C8`. The same kind of record sits at `.idata`
`0x8013FBB8`, `_fin` `0x80180A7C`, `?str` `0x8018E37C`, `INK 4.20`
`0x8012ACB8` and a dozen more, and every one checked lands exactly where the
rodata rule independently predicts a boundary. Enumerate them with
`grep 'dlabel D_' asm/**/*.s` over the text `.s` files.

Two oracles that agree is what makes a boundary safe to act on. Reference
closure remains the confirmation of last resort.

## Third oracle, and the strongest: objects name themselves

The SDK libraries call the IRIX `assert()` macro, which has the historical bug
of quoting its parameter name instead of stringifying it:

    #define assert(EX) ((EX) ? (void)0 : __assert("EX", __FILE__, __LINE__))

So every object that asserts leaves `"EX\0\0<file>.c\0"` at the head of its
own rodata run, and `__FILE__` gives the **actual source file name**. That is
strictly more than either other oracle provides: not just where an object
begins, but what it is called. `func_801CD578` passes
`("EX", "sprite.c", 715)`, which is how `src/sprite.c` got its real name
instead of `src/code_801CC0D0.c`.

In rodata order the run of names reads `env.c`, `reverb.c`, `save.c`,
`synthesizer.c`, `sprite.c`, `sprawdma.c`, `sirawread.c`, `sirawwrite.c`,
`sirawdma.c`, `pirawread.c`, `epirawread.c` — the SDK audio and PI/SI
libraries. Grep the rodata for `\bEX\0` to enumerate them.

> **Do not carry the stamp rule's run arithmetic over to the names.** I wrote
> this section by analogy with the stamps and the analogy does not hold.
> `[name, next name)` is **not** a rodata run: an object that never calls
> `assert()` emits no name, so unnamed rodata sits between named runs.
> `env.c`'s name is at `0x8010C480` but its run *ends* at `0x8010C4F0`, well
> before `reverb.c`'s name at `0x8010C5B0` — the gap is two objects that never
> assert. Treating name-to-name as a run **over-claims rodata ownership**,
> which is exactly the error that makes a function's correct spelling
> unreachable. A name tells you an object *starts at or before* it and what it
> is called. It does not bound the run.

## Fifth oracle: the inter-section rodata padding is not zeroed

Rodata section starts in the library region are 16-aligned, and the padding
between sections holds **stale linker-buffer text** rather than zeros —
`"lein"` after `save.c`'s name at `0x8010C61C`, `"_p__winminor"` after
`sirawwrite.c`'s at `0x8010C6C4`, `"therr\0___thr +-#0"` after
`epirawread.c`'s at `0x8010C724`. This is the rodata analogue of the SN
`.text` records, and it is positive evidence of a section end.

Combined with 16-alignment it settles boundaries the other oracles cannot: a
function whose constants are 8- but not 16-aligned cannot begin a section, so
the function belongs to the object before it. That is what fixed `env.c`'s
upper boundary.

## The padding oracle's blind spot, quantified

A `.text` pad exists only when the previous object's last function does **not**
end on a 16-byte boundary. When it happens to end aligned there is no pad, and
the next object's start is indistinguishable from an interior function. Call
that a *flush boundary*.

Counting all 74 function starts in `0x801CE2F0`–`0x801D2000`: **43** preceded
by a real pad, **13** at non-16-aligned addresses (certainly interior), and
**18** 16-aligned but unpadded. If every padded start is a section start there
are about 57 sections, so roughly 14 of those 18 must also be section starts —
each flush boundary is about **78% likely** to be real, and about 4 of the 18
are interior.

So: a pad is proof, a flush boundary is a 78% bet. Seven of the nine SDK
carves rest on at least one flush boundary, and each is named in `glover.yaml`
as the weakest claim of its carve. **State which of your boundaries is a flush
boundary when you carve one** — a later contradiction should send someone
straight to it rather than to a re-derivation.



## Fourth oracle for the library region: alignment padding

Functions in the library region are only 4-aligned, so a run of `nop`s padding
*up to* a 16-byte boundary between two functions marks a section start.
Validated backwards, which is what makes it usable: **there is not one such
pad inside any of the eleven TUs carved so far**, and the pad at `0x80139D6C`
ends exactly on `code_80139D70`'s first function.

The two kinds of seam are complementary and distinguishable: in game-source
territory the seams are *non-zero* SN records (`0x801425C8`, `0x80145678`,
`0x8018A9C8`); in library territory they are zero padding.

## Correction on enumerating the SN records

`grep 'dlabel D_'` is **not** a correct enumeration — splat only emits a
`dlabel` for records it has already been told about. The records are non-zero,
non-code 8- or 12-byte blobs sitting after a `jr $ra` + `nop` and padding to a
16-byte boundary. Find them by scanning for that shape, not by grepping
labels.

## A fifth oracle: object starts are 16-byte aligned, without exception

Every one of the sixteen object boundaries in the game region that carries an
SN record lands on a 16-byte-aligned address:

    8013FBC0  801425D0  80145680  80147000  8014F400  80155B90  8015C350
    80162BE0  80165340  801779C0  801802E0  80180A80  80188F90  8018A9D0
    8018E380  8018E660

Sixteen for sixteen. So **an address that is not 16-byte aligned cannot be an
object start**, which rules out candidate boundaries for free and is the
cheapest check available. It condemned `code_8014FE88`'s lower boundary
(`0x8014FE88`, 8 mod 16) and `code_8015B524`'s (`0x8015B524`, 4 mod 16) as
object starts — both were partial carves, not TU heads. **Both are now
fixed**, to `0x80150110` and `0x80155B90`; see the `check_boundaries.py`
section below and `notes/REMAINDER_CARVE.md`.

Add to the list of record-confirmed 16-aligned starts, from the carves in
`notes/REMAINDER_CARVE.md`: `80139C40` (12-byte `.idata$4` record at
`0x80139C34`) and `80147000` (12-byte record at `0x80146FF4`). Eighteen for
eighteen.

### Scanning for the records

Do not grep for ASCII: only some records are text (`_fin`, `_imp_??_`,
`@streamb`, `.idata`, `INK 4.20`, `?str`). Others are arbitrary bytes
(`C4000301 60000601` at `0x801425C8`, `14000000 03000000 0A000000` at
`0x80155B84`, `00001700` at `0x8015C34C`). Scan for the *shape* instead:

    jr $ra at A, delay slot at A+4, then 4/8/12 bytes from A+8 up to the next
    16-byte boundary that no jal, branch or .data function pointer targets.

Written out, that is `scratch/seams2.py` in the `feat/tu-boundaries` history.
It has false positives — a leaf function reached only through a table looks
identical — so reject any candidate whose first word is a prologue
(`27BD FFxx`) or otherwise obviously decodes as code.

### The two oracles agree everywhere they both speak

Every genuine SN record in the game region lands on a run boundary, and **not
one lands inside a run's span of referencing functions**. Conversely a run
boundary need not carry a record: `0x8014A5C0` (run 23), `~0x80150110`
(run 25) and `0x80182090` (run 35) have none. So

* a record is *positive* evidence of a boundary — trust it;
* the absence of a record is **not** evidence against one — roughly a third of
  boundaries have none.

## ⚠ RESOLVED AGAINST THE CODEGEN ARGUMENT — `code_8014A5C0` is ONE object

**The split described below was executed and HAS BEEN REVERTED. Read this
first; the section after it is kept as the record of how the wrong answer was
reached, because the reasoning was careful and still wrong.**

The two-object verdict rested on one fact: `func_8014E9F4` loads `D_8028D9C0`
in **four** words where any struct-member declaration gives **three**. That was
tested hard — 34 member spellings and 20 flag settings, all giving three — and
the verdict was accepted with its price stated: the upper object would emit no
`$Revision:` pair, the first such case in the ROM.

**The missing premise was `__inline`.** `expand_inline_function` copies the
callee's saved RTL and never reaches `memory_address` →
`break_out_memory_refs` → `force_reg`, so an **inlined** member reference keeps
both the constant address (symbolic `lui`/`%lo`, four words) *and*
`MEM_IN_STRUCT_P`. `func_8014E9F4` and `func_8014ED9C` contain open-coded
copies of `func_8014AB20` and `func_8014AAB8`. One declaration —
`ListB D_8028D9C0` with `count` at `+0x74` — produces both shapes, and with it
the whole inlined region is byte-exact.

So all three oracles now agree on **one object**:

1. the codegen, once inlining is admitted;
2. the rcsid stamp rule — the upper object has no build stamp, which was the
   stated price and is now simply evidence;
3. the shared literal `D_8010646C`, referenced from both sides. The original
   "one string, one copy, one object" inference in `glover.yaml` was right.

> **AND THE STAMP ORACLE'S COMPLETENESS PREMISE HAS SINCE BEEN FALSIFIED.**
> Point 2 above, and the "no demonstrated stampless game object anywhere" line
> in the history below, are no longer true. `src/code_80139C40.c` is a
> three-function, 304-byte object that references **no rcsid run at all**, and
> its boundaries are proved four ways without any codegen argument: FILL
> (`.idata$4`, twelve non-zero bytes at `0x80139C34`) and PAD (two zero words
> at `0x80139D68`) at the two ends, plus an optimisation-level change at each
> — it is `-O2` between two `-O0` objects. See
> `notes/REMAINDER_CARVE.md`.
>
> This does **not** reopen `code_8014A5C0`: that verdict was reversed on the
> `__inline` mechanism, which is independent of the stamp count, and point 1
> still stands on its own. What it does mean is that "the upper object would
> emit no pair" was never the decisive price it was taken for, and **the
> premise must not be used again as if it were established**. A stampless
> object is unusual, not impossible — `code_80139C40` loads the CRC-32
> polynomial `0x04C11DB7`, so a utility rather than one of the game's own
> source files, which is the same reason `MAIN_CARVE` gives for the SN
> host-comms layer emitting none.

**The lesson is not "trust the stamp oracle".** It is that an exhaustive search
over *spellings* cannot exclude a mechanism that operates on a *different
axis* — here, one function's body being emitted inside another. 62 experiments
were run and none could have found it. When a codegen argument contradicts two
structural oracles, the missing premise is more likely than the oracles being
wrong, and the way to find it is to ask what else could produce the observed
RTL, not to try more spellings.

## HISTORY -- the superseded argument: `code_8014A5C0`

*Everything below this heading is the reasoning that produced the wrong
boundary. It is kept verbatim, not corrected in place, because the way it
fails is the lesson. Read the section above for the answer.*

This is the most important entry in this file. Two oracles say
`code_8014A5C0` is one object; two say it is two. **It is two**, with the
boundary at `0x8014E760`, and the reasoning for preferring one pair of oracles
over the other is given below because the same shape will recur.

### The contradiction, established by compilation rather than by score

`D_8028D9C0` is the sprite/HUD list head and `D_8028DA34` its counter at
`+0x74`. Probed directly with `cc1-sn0001 -O2 -G0`, the period compiler's rule
is:

| declaration | references per extended basic block | emitted |
|---|---|---|
| struct member (any offset, incl. 0) | one | `lw $2,SYM+off` (macro → `lui`/`%lo`) |
| struct member (any offset, incl. 0) | two or more | `la $3,SYM+off` then `0($3)` |
| bare scalar | any number | `lw $2,SYM` / `sw $2,SYM` at every reference |

The ROM uses **both forms for the same two addresses**, and the split is
contiguous:

    member form   func_8014A9D8  func_8014AAB8  func_8014AB20
                  func_8014AD0C  func_8014B03C   (+ func_8014B110 on +0x78)
    scalar form   func_8014E9F4  func_8014ED9C

The cleanest single pair: `func_8014AAB8` and `func_8014ED9C` contain the
*character-identical* unlink
(`node->prev->next = node->next; node->next->prev = node->prev;
node->next = NULL; count--;`) and the counter comes out
`la $3,D_8028D9C0+116` / `0($3)` in the first and `lui`/`%lo` twice in the
second.

Both fits are forced, not merely higher-scoring:

* the five member-form functions are **already byte-exact in the linked
  build** with `extern ListB D_8028D9C0;`, and `func_8014AD0C` even shares one
  base — `la $a1,D_8028D9C0+116` then `-116($a1)` for the head — which only a
  direct member reference on a static produces;
* `func_8014E9F4`'s head load is **four words** in the ROM
  (`lui $s0 / lw $s0,%lo / lui $v0 / addiu $v0`) where the member declaration
  gives **three** (`la $v0 / lw $s0,0($v0)`). That is an instruction-count
  difference, not a register-name one. Nine source spellings (`.head.next`
  vs `((ObjB *)&L)->next` vs a cast on the struct vs a local head alias vs
  `for(;;)` with the test in the body …) and seven flag settings (`-O1`,
  `-O2`, `-O3`, `-fno-strength-reduce`, `-fno-expensive-optimizations`,
  `-fno-cse-follow-jumps`, `-fno-force-mem`) all give `la`. The bare-scalar
  declaration reproduces the ROM exactly, register for register.

One C translation unit cannot hold two declarations of one address. So the
declarations differ, so the objects differ.

### Where the boundary is: `0x8014E760`

Reference closure over every `.data`/`.bss`/rodata global, evaluated at each
16-byte-aligned function start inside the TU, has one sharp interior minimum:

    0x8014B110   12 globals straddle       0x8014C6B0   15
    0x8014B360   12                        0x8014D4D0   10
    0x8014B7F0   11                        0x8014D5E0   11
    0x8014BB90   11                        0x8014E760    4   <-- minimum

and the four that straddle `0x8014E760` are exactly the error-report plumbing
plus the contested list: `D_8010646C` ("oo la la\n"), `D_8025D578` (the
message buffer, a genuine cross-file global), `D_8028D9C0`, `D_8028DA34`.
Nothing else crosses.

So the upper object is `[0x8014E760, 0x8014F3F4)` — `func_8014E760`,
`func_8014E8B4`, `func_8014E9F4`, `func_8014ED2C`, `func_8014ED9C`,
`func_8014F38C` — with rodata `0x80106548..0x801065F4`, and its upper seam is
the 12-byte record at `0x8014F3F4`.

### What the other two oracles say, and why they lose

**The stamp oracle says one object** and it is not weakly stated: run 23 has
exactly one `$Revision:` pair, all thirteen referencing functions' pool
entries advance monotonically in first-use order across the whole range, and
ROM-wide every record-delimited text range contains at least one stamp run —
there is no demonstrated stampless game object anywhere. The 50 stamps also
imply ~14 KB per object, which matches the measured sizes of every carved TU.

**The shared-literal oracle says one object**: `"oo la la\n"` occurs exactly
once in the ROM, at `0x8010646C`, sitting precisely where `func_8014AB20`'s
pool entry belongs — and a second reference from `func_8014E9F4` is textbook
`output_constant_def` deduplication *within one compilation unit*. A strict
adjacent-`%hi`/`%lo` scan of the whole ROM finds 23 literals referenced by
functions more than `0x400` apart and **every one stays inside a single run**,
including inside `code_80181A40`, where none of them crosses its known split.

Both of those are **negative inferences resting on an unverified completeness
premise** — "every game object stamps", "this is a compiler literal and not a
named const". The codegen and closure oracles are **positive and mechanically
reproducible**. An impossibility beats an improbability, so:

* accept two objects;
* accept that the upper object emits no `$Revision:` pair, i.e. does not
  include the header that carries it. This is the first such case in the ROM
  and is the price of the verdict — say so out loud rather than hiding it;
* accept that `0x8010646C` is a **named, externally visible const string**
  defined in the lower object and declared `extern` in the upper, not an
  anonymous literal. The build already spells it that way
  (`extern char D_8010646C[];` plus a `D_8010646C.s` data pragma), so nothing
  has to change mechanically. `D_8025D578` crossing the same seam is
  corroboration: the error path is shared plumbing, and a shared message
  string is the kind of thing that sits next to it.

If someone later finds a member spelling that yields the four-word head load,
this verdict flips and the stamp oracle wins. That is the one experiment worth
running before acting on it.

### Not executed

`src/code_8014A5C0.c` is under active work (the HUD remainder, and the
`func_8014B110` / FP-pool question from the sprite TU). The split is written
out ready to run in `notes/history/TU_BOUNDARY_PLANS.md`; it does not touch
`func_8014B110`, which stays in the lower object.

## Boundaries are now machine-checked: `tools/check_boundaries.py`

Every object start declared in `glover.yaml` is a hand-entered claim, and a
wrong one does not fail the build — it makes a function's correct spelling
impossible. The checker turns each claim into a verdict against the ROM:

    PAD        zero words immediately before a 16-aligned start -- proof
    FLUSH      16-aligned but preceded by code -- about a 78% bet
    UNALIGNED  not 16-aligned, so it cannot be an object start at all

Current state: **138 pad-proved, 40 flush bets, 0 unaligned.** Run it after
any segment change. **All three UNALIGNED starts are now fixed** — see the
section below and `notes/REMAINDER_CARVE.md`.

It deliberately does **not** check rodata heads (decided by the stamp and
ordering oracles, not by code padding) or `main*` continuation segments, which
legitimately resume mid-line where a carved object ended. Flagging those made
it report 22 false positives, and a check people learn to ignore is worse than
no check.

### The three it condemned — ALL THREE ARE NOW FIXED

- **`code_8014FE88`** (8 mod 16) — **FIXED. The head is `0x80150110`**, and
  the spurious `0x8014F510` seam is gone with it: three TUs had been carved
  over two objects, and they are now `code_8014F400` =
  `[0x8014F400, 0x80150110)` (4 functions) and `code_80150110` =
  `[0x80150110, 0x80155B84)` (15 functions). The audit below had the answer
  right; what it lacked was a mechanism, and there are three. (1) The rcsid
  partition puts the 24/25 seam in `(0x8014FE4C, 0x80150A64]`. (2) That
  window holds exactly four function starts — `0x8014FE88` (8 mod 16),
  `0x80150110` (0), `0x80150168` (8), `0x8015092C` (12) — so 16-alignment
  admits one. (3) Reference closure puts `func_8014FE88` in the LOWER object:
  `D_8028F780` and `D_8028F814` are referenced by `func_8014F400`,
  `func_8014F510` and `func_8014FE88` and by nothing at or above
  `0x80150110`, and the straddle count over every global referenced in
  `[0x8014F400, 0x80155B90)` is 5 at `0x8014FE88` against 3 at `0x80150110`.
  **Note for anyone re-deriving it: TWO oracles are silent on this seam.**
  Optimisation level cannot help, because *both* objects are `-O0` (4 frames
  below, 15 above) — the first seam in this project where that oracle was
  tried and came back empty. And no fill was emitted, so
  `check_boundaries.py` reports SLOT for `code_80150110` and will keep doing
  so.
- **`code_8015B524`** (4 mod 16) — **FIXED. The head is `0x80155B90`**, which
  is also the `main1c` carve: the 22944 bytes below the old head were
  `asm/main1c` and are now the same object's own pragmas, as
  `src/code_80155B90.c`. Three proofs: FILL (the 12-byte record
  `14000000 03000000 0A000000` at `0x80155B84`, non-zero and above a spent
  delay slot), OPTIMISATION LEVEL (`addu $fp,$sp,$zero` 15 times in
  `[0x80150110, 0x80155B90)` and not once in `[0x80155B90, 0x8015C350)`), and
  the rcsid partition (the 25/26 seam lies in `(0x80155B14, 0x80155C3C]` and
  `0x80155B90` is the only function start in it).
  **And a fourth error the old declaration was hiding: `func_80155B94` was
  never a function start.** With `main1c` beginning at `0x80155B84` splat
  emitted a SIXTEEN-byte data label and opened the first function at
  `0x80155B94`, swallowing `0x80155B90` — which is `addiu $sp,$sp,-0x48`, an
  ordinary prologue. Giving the record its own 12-byte `asm` segment splits
  them and splat names `func_80155B90` itself.
- **`code_8017F25C`** (12 mod 16) — **FIXED. The head is `0x8017F200`.**
  Corrected while carving `main1d`; the checker now reports **2 unaligned**.
  The mechanism is the optimisation level, measured for the region rather than
  inferred: `addu $fp,$sp,$zero` (`0x03A0F021`) occurs 12 times in
  `[0x8017F200, 0x801802E0)` and **not once** in `0x8015C350`–`0x8017F200`.
  `func_8017F200` builds an `-O0` frame and spills its arguments to it; the
  function ending at `0x8017F1F8` holds `$s0`–`$s3` and `$f20`/`$f21` across
  calls with no frame pointer, i.e. `-O2`. A different optimisation level
  cannot be the same translation unit, so `func_8017F200` is that object's
  first function and not the last of the object below. The rcsid partition
  agrees independently — run 31's last reference is at `0x8017F1A0` and run
  32's first at `0x8017F29C`, and `0x8017F200` is the only 16-aligned function
  start in the window. Note the seam emits **no fill**, so
  `check_boundaries.py` reports SLOT for it and will keep doing so: the fill
  oracle is silent here and the opt-level argument is what makes it a proof.
  Full derivation in `notes/MAIN1D_CARVE.md`.

All three are fixed and each cost nothing in bytes — a mis-declared head
partitions the same bytes in the same order, which is exactly why a passing
build never caught any of them. What they cost was correctness of the
*declarations* the next matcher reads, and that is the bill that came due
here: `code_8014FE88`'s head was wrong for several sessions, and fixing it
turned out to also delete a spurious seam and merge two of the three files it
had split.

**The pattern across all three fixes is worth stating once.** In every case
the alignment oracle said which address was impossible, the rcsid partition
said which window the answer was in, and a *third*, different mechanism
picked the address inside that window — optimisation level for
`code_8017F25C` and `code_8015B524`, reference closure for `code_8014FE88`.
The alignment rule alone narrows; it does not decide. Expect to need a third
mechanism, and expect it to be a different one each time.


## Known carving errors, found by applying the rules backwards

### `code_80181A40` spans two source files — FIXED

Executed. `src/code_80180A80.c` is the lower object and `src/code_80182090.c`
the upper; the ROM is byte-for-byte identical and all 18 previously byte-exact
functions of the old file are still C and still byte-exact. The derivation
below stood up unchanged; what the *mechanics* got wrong is written up in
`notes/history/TU_BOUNDARY_PLANS.md` under "What the plan got wrong", and one of its
four items (splat only writes a standalone `D_*.s` for an unreferenced symbol
if the `.c` already names it) applies to every future carve.


The split is at **`0x80182090`**, and it is the only candidate: it is the sole
16-byte-aligned function start between `func_80181DC8` (the last function to
reference run 34) and `func_80182090` (the first to reference run 35). The
function starts in that window are `func_80181DC8` (8 mod 16),
`func_80181FC4` (4), `func_80182018` (8), `func_80182090` (0).

The lower object is `[0x80180A80, 0x80182090)` — seven functions,
`func_80180A80  func_80180B78  func_80181A40  func_80181B4C  func_80181DC8
func_80181FC4  func_80182018` — and owns run 34, carved as ROM
`0x99D0..0x9BA0` (pair to next pair; the twelve zero bytes at `0x99C4` stay in
`main_rdata2c`, and the twelve bytes at `0x9B94` are *not* run 35's build
stamp but `func_80181DC8`'s last two pool literals plus a word of pad -- see
the corrected head rule above). Its lower seam is the `_fin` record at
`0x80180A7C`, and `code_801802E0`'s empty run 33 independently confirms the
object below it ends there.

The upper object is `[0x80182090, 0x80188F90)` and owns run 35, carved as ROM
`0x9BA0..0xA4F0` (the last 12 bytes are `code_80188F90`'s build stamp, which
`code_80181A40` carried before the split and the upper object carries now). Its upper seam is the `_imp_??_` record at `0x80188F88`.

Reference closure holds in both directions once false positives are removed.
Run 34's literals `0x801089F4..0x80108B98` are referenced only by
`func_80180A80`, `func_80180B78`, `func_80181B4C` and `func_80181DC8`; run
35's only by functions at or above `0x80182090`. The apparent outside
references from `func_801C9D24` (into run 34) and `func_801D3020` /
`func_801D34F8` (into run 35) are artefacts of a flow-insensitive `%hi`/`%lo`
tracker and do not survive a strict adjacent-pair match.

The `func_801C9D24` artefact was verified rather than assumed: that
function's only rodata references are eight adjacent `%hi`/`%lo` pairs into
`D_8010C530..D_8010C578`, and reference closure over run 34 now holds in both
directions over exactly the seven functions of the lower object.

### run 25 — NOT an error. The note that said it was misread a ROM offset.

The previous version of this file said "run 25's functions stop at
`0x80155AE4` while `code_8014FE88` is carved through `0x80156B84`". That
`0x80156B84` is the **ROM offset `0x056B84`** written with a vram prefix.
`ROM 0x056B84` is `vram 0x80155B84`, and `0x80155B84` is exactly the 12-byte
SN record `14000000 03000000 0A000000` that pads run 25's object up to the
object start at `0x80155B90`. So `code_8014FE88`'s upper boundary is right,
and the record already sits at the head of `asm/main1c.s` where it belongs.
The functions between `func_80155AE4` and the record simply reference no
rodata.

### Third error, newly found and NOT fixed: the F400 / F510 / FE88 split

Runs 24 and 25 cover two objects, but three TUs are carved over the same text.
`0x8014F400` is a record-confirmed object start. Run 24's literals are
referenced by `func_8014F510` and `func_8014FCF8` only, so **`func_8014F400`
and `func_8014F510` are the same object** and the boundary at `0x8014F510` is
spurious. Run 25's object then begins at the only 16-byte-aligned function
start between `func_8014FCF8` and run 25's first referencing function
`func_8015092C`, which is **`0x80150110`** — not `0x8014FE88` (8 mod 16, and
therefore impossible).

Left alone deliberately: correcting it means merging two fully matched ~26 KB
`-O0` files and moving a third boundary, for no byte and no unblocked
function. Evidence level: 16-alignment plus rodata closure, no record.

## The trap when you own a rodata run

splat drops the unreferenced rcsid pair wherever its own ordering happens to
fall — nothing references it, so rodata migration cannot place it. In
`code_80188F90` it landed between two functions in the middle of the file.
**The `D_<stamp>.s` pragma must be moved to the top of the generated `.c` by
hand**, or every literal in the run is emitted 0x24 bytes early. This cost 59
bytes across five functions before it was spotted, and every future TU that
owns a rodata run will hit it.

A gap of exactly 0x30 between consecutive stamps means the file in between
emitted no literals at all, only its stamp.

## The stamps

| # | ROM | vram | gap to previous | carved as |
|---|---|---|---|---|
| 1 | 0x001070 | 0x80100070 |  |  |
| 2 | 0x0010A0 | 0x801000A0 |  |  |
| 3 | 0x001220 | 0x80100220 |  |  |
| 4 | 0x001400 | 0x80100400 |  |  |
| 5 | 0x001600 | 0x80100600 |  |  |
| 6 | 0x001840 | 0x80100840 |  |  |
| 7 | 0x001A70 | 0x80100A70 |  |  |
| 8 | 0x001C30 | 0x80100C30 |  |  |
| 9 | 0x001DC0 | 0x80100DC0 |  |  |
| 10 | 0x002890 | 0x80101890 |  |  |
| 11 | 0x0029A0 | 0x801019A0 |  |  |
| 12 | 0x0029D0 | 0x801019D0 |  |  |
| 13 | 0x002F70 | 0x80101F70 |  |  |
| 14 | 0x002FA0 | 0x80101FA0 |  |  |
| 15 | 0x002FD0 | 0x80101FD0 |  |  |
| 16 | 0x006910 | 0x80105910 |  |  |
| 17 | 0x006940 | 0x80105940 |  |  |
| 18 | 0x006BA0 | 0x80105BA0 |  | (contains code_80139D70 rodata) |
| 19 | 0x006D60 | 0x80105D60 |  |  |
| 20 | 0x006F50 | 0x80105F50 |  | code_801425D0 |
| 21 | 0x0070F0 | 0x801060F0 |  |  |
| 22 | 0x007160 | 0x80106160 |  |  |
| 23 | 0x007440 | 0x80106440 |  |  |
| 24 | 0x007600 | 0x80106600 |  | (contains code_8014F510 rodata) |
| 25 | 0x007890 | 0x80106890 |  | (contains code_8014FE88 rodata) |
| 26 | 0x007EA0 | 0x80106EA0 |  |  |
| 27 | 0x0081C0 | 0x801071C0 |  | code_8015C350 (whole object, main1d carve) |
| 28 | 0x0084A0 | 0x801074A0 |  | code_80162BE0 (main1d carve) |
| 29 | 0x008710 | 0x80107710 |  | code_80165340 (main1d carve) |
| 30 | 0x009570 | 0x80108570 |  | code_801779C0 (main1d carve) |
| 31 | 0x009780 | 0x80108780 |  | code_80179810 (main1d carve) |
| 32 | 0x009960 | 0x80108960 |  | code_8017F25C (head fixed to 0x8017F200) |
| 33 | 0x0099A0 | 0x801089A0 |  |  |
| 34 | 0x0099D0 | 0x801089D0 |  | (contains code_80181A40 rodata) |
| 35 | 0x009BA0 | 0x80108BA0 |  |  |
| 36 | 0x00A4F0 | 0x801094F0 |  |  |
| 37 | 0x00A590 | 0x80109590 |  |  |
| 38 | 0x00A600 | 0x80109600 |  |  |
| 39 | 0x00A7D0 | 0x801097D0 |  |  |
| 40 | 0x00A810 | 0x80109810 |  |  |
| 41 | 0x00AA50 | 0x80109A50 |  |  |
| 42 | 0x00B480 | 0x8010A480 |  |  |
| 43 | 0x00B830 | 0x8010A830 |  |  |
| 44 | 0x00C0E0 | 0x8010B0E0 |  |  |
| 45 | 0x00C200 | 0x8010B200 |  |  |
| 46 | 0x00C570 | 0x8010B570 |  |  |
| 47 | 0x00CAC0 | 0x8010BAC0 |  |  |
| 48 | 0x00CCC0 | 0x8010BCC0 |  |  |
| 49 | 0x00CDB0 | 0x8010BDB0 |  |  |
| 50 | 0x00CF40 | 0x8010BF40 |  |  |
| ~~51~~ | 0x0F6680 | — | **NOT RODATA — see below** |
| ~~52~~ | 0x0F66B0 | — | **NOT RODATA** |
| ~~53~~ | 0x0F66E0 | — | **NOT RODATA** |
| ~~54~~ | 0x0F6710 | — | **NOT RODATA** |
| ~~55~~ | 0x0F6740 | — | **NOT RODATA** |

### Rows 51–55 are inside the ASSET blob, not in any rodata run — CORRECTED

The vram column for those five rows was computed as `ROM + 0x800FF000`, and
**that arithmetic does not apply to that part of the ROM**. `glover.yaml`
declares `{ start: 0xF6680, type: bss, vram: 0x801F5680, name: main_bss }`:
`0xF6680` is where the `assets` bin segment begins — the loaded data ends
there — and `0x801F5680` is BSS, which has no ROM backing at all. So those
five byte patterns sit inside the asset blob and belong to no rodata run.
**The real count of game-source rcsid runs is 50**, which is what the scope
note at the top of this file already says; only these five table rows
disagreed.

This is worth keeping as a trap rather than a footnote, because it produces a
convincing false positive. A `%hi`/`%lo` scan of the `main` remnant appeared
to show **seven references into "run 51"** from SN's host-comms layer, which
would have meant that library stamped itself. They are ordinary BSS accesses:
`lui $at,0x801F` / `sw $zero,0x5680($at)` at `0x8010C9FC`/`0x8010CA00` and
five more of the same shape, plus `lui $k0,0x801F` / `addiu $k0,0x5690` at
`0x8010D9CC`. **A stamp-run mapper must bound the last run of each cluster**,
or it absorbs every `.data` and `.bss` address above it. The game's rodata
region ends at the first library rodata, `env.c`'s assert name at
`0x8010C480`.

## What this means for scheduling work

Ten translation units are carved. The first rodata region holds **50** stamps,
so roughly 40 source files in the main segment are still entirely untouched —
and this table gives each one's rodata run up front instead of costing a
discovery pass per cluster. `code_80188F90` was carved from this table plus the
seam records in about one session, 12 of its 17 functions matching, which is
the intended use.

Pick the next TU the same way: a run whose referencing functions form a
contiguous block, with an SN object record at each end, preferably adjacent to
carved territory. Verify the optimisation level for the TU itself — this ROM
contains both `-O0` and `-O2` files *in adjacent objects*, and inferring it
from a neighbour has been wrong twice.

