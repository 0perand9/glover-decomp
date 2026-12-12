# HANDOFF.md history: the chronology split out on 2026-12-12

HANDOFF.md is the current contract and workflow. This file is what it used
to carry besides: what each round did, plans that were executed or
superseded, the "do these next" lists, the closed questions, the notes on
unmerged branches. Every count and "still open" here is from the round it
was written in and is stale; notes paths have been updated to where the
files are now (notes/history/ holds most of them). The complete file as it
stood before the split is `git show 7bb11114:HANDOFF.md`.

Sections, in the order they stood in HANDOFF.md:

1. Where it stood (2026-12-07 .. 2026-12-10), and the last function
2. The SDK libraries: how they were done
3. The boundary audit (2026-12-07 and earlier)
4. Carving traps of the splat era (pragmas, splat's link; SUBALIGN padding)
5. The `main` blob carve
6. "Do these next", as of 2026-12-07, and the earlier list
7. Closed questions: the entries, kept for their measurements
8. Unmerged branches (2026-12-07)

---

## 1. Where it stood

```
ROM      sha1 270be17b3c8da9b88a7b99c2a545b0bce16837f4   IDENTICAL
coverage 80.52% of the code segment is built from C (809,368 of 1,005,228 B)
pragmas  0 in the game's GCC code: func_80191284 landed 2026-12-10. No data pragmas.
TUs      171 source files, 170 with no assembly in them
bounds   151 pad-proved, 42 flush bets, 0 unaligned (tools/check_boundaries.py, 2026-12-10)
```

On 2026-12-07 one session took the tree from 62 function pragmas and 86 data
pragmas to this. What is NOT C yet, from the linker map:

| bytes | what |
|---|---|
| 152,264 | data blobs under `asm/data/`: the game's initialised `.data` (~135 KB) and the `.rodata` no C file owns yet, chiefly run 15's 14.7 KB string table. **This is the work that is left.** |
| 31,012 | RSP microcode (`main1f2`). Not decompilation work. (2026-12-09: 12,528 of it was, and is now built from armips source in `src/rsp/`, `notes/MICROCODE.md`; the rest was IDO code.) |
| 6,064 | SN's host-comms and exception code (`asm/main.s`). Assembly in the original. (2026-12-09: 3,904 of it was C, `libsn.c`; the 2,160 that is assembly is now `src/sn/exception.s`.) |
| 4,448 | libultra's hand-written `.s` objects. Assembly in the original. |
| 1,012 | linker fill and seam records. (2026-12-10: an ALIGN(16) rule in the link plus `src/sn/linker_debris.s`; `tools/progress.py` counts them as "linker output (fill and debris)", out of the second figure. notes/LINKER_FILL.md.) |
| 536 | `func_80191284`. (Landed 2026-12-10: now C.) |

The tree is split between **Glover's own code** and **prebuilt N64 SDK library
objects**, which were not the same job:

| | |
|---|---|
| `src/game/`, `lib/audiodrv/` | the game (lib/audiodrv/: its three IDO-compiled audio objects). Reverse-engineered from the ROM; no reference exists. |
| `lib/libultra/` (with `src/libaudio/`, `src/sp/`), `lib/libgcc/` | SDK and compiler-runtime objects. Public decompilations exist and were used as a fact-checking oracle -- see `notes/SDK_REFERENCES.md`. |

### The game's own code

**`func_80191284` landed 2026-12-10** (134/134, `src/game/nme.c`), the
last of the game's GCC functions. Five rounds had assumed func_80191120 copies
into a `dst` local; the original reused its parameter (`src = node; node =
alloc; *node = *src; ... return node;`), which is byte-identical out of line and,
inlined, takes the parameter's pseudo out of cse's equivalence class at the
allocation. `notes/history/nearmiss/func_80191284_124of134_LCS.c` has the dump trace at
its head and the five rounds below it. Another entry for "Closed questions":
the compiler analysis was right and the assumed source was wrong.

## 2. The SDK libraries: how they were done

**Every SDK and libgcc object is C.** What follows is how they were done; keep
it for the references and the assembler facts, which still govern any edit to
those files.

Read `notes/SDK_REFERENCES.md` before touching any of it. The essentials:

- **`decompals/ultralib`** covers libultra, libaudio and the sprite library at
  SDK 2.0I–2.0L. **`n64decomp/libreultra`** covers libultra; its `src/io/`
  filenames match this ROM's exactly.
- **Glover linked a DEBUG build** (`libultra_d.a`). Our objects call
  `assert()`; both references ship NDEBUG sources. Our asserts are real.
- **Glover's SDK version is NOT established.** I previously claimed it predates
  2.0I on three signals; two of those were wrong and are retracted in
  `notes/SDK_REFERENCES.md`. One structural signal stands (`spSetAttribute` is
  inside our `sprite.c`, split out in the reference) and one counter-indication
  exists (our `$Revision:` ident pair matches the reference's). **Do not let a
  version assumption drive a decompilation decision** — use the ROM.
- So the references are a guide to **structure and names, not source to copy**.
  Where one disagrees with this ROM, **the ROM wins** and the disagreement is a
  fact about Glover's SDK version worth recording.
- Only **11** objects assert and all 11 are found, so the assert-name oracle is
  exhausted. Everything further must be identified by behaviour against the
  references.

**These objects were assembled by a different assembler** — see the traps
section. `FIXUPFLAGS := --sdk` per TU, and score with `SDK=1 AS_OPT=-O2`.
Without it a score is *noise, not a lower bound*: one function reads 32/813
without and 652/813 with.

`lib/libultra/src/io/sirawread.c` is the template for a finished library object.

## 3. The boundary audit

The single biggest change to how this project works. Every source file emits a
12-byte build stamp plus a 0x24-byte `$Revision:` pair at the head of its own
`.rodata` run, and there are exactly **55** in the ROM — a direct count of the
game's source files. A run is `[stamp, next stamp)`. Independently, SN's
toolchain left fragments of its own object records in `.text` at every object
boundary (`_imp_??_`, `@streamb`, `_fin`, `?str`, `.idata`, `INK 4.20`, …),
and every one checked lands exactly where the stamp rule predicts.

Two agreeing oracles is what makes a boundary safe to act on; reference
closure remains the confirmation of last resort. `light.c` was carved
this way in about one session with 12 of its 17 functions matching, which is
the intended use. Roughly 40 source files are still untouched and this table
gives each one's rodata run up front.

**Applying the oracles backwards found errors in boundaries carved before they
existed.** A wrong boundary is expensive in a particular way: it makes the
correct source spelling *impossible*, so the next agent grinds against a
contradiction rather than a codegen problem. An audit has now been done. State
of play:

- **`code_8015B524` was two objects — fixed.** Six matched functions moved to
  `src/game/actor.c`. The seam is a 4-byte SN record at `0x8015C34C`, which
  is the thing this project had been carrying as "`func_8015C34C` is 4-byte
  filler — permanent". One of the two permanent pragmas is therefore resolved
  rather than tolerated; only `func_801802D8` (ASCII data) remains permanent.
- **`screen.c` is two source files, splitting at `0x8014E760`** — settled
  by compilation, not by score, and **this is the one place two oracles
  genuinely disagree.** Read the section in `notes/TU_MAP.md` before acting on
  it. Codegen and reference closure say two objects; the stamp oracle and the
  shared-literal oracle both say one. The verdict went to codegen because those
  are positive reproducible results while the others are negative inferences
  from unverified completeness premises — but **the price is that the upper
  object emits no `$Revision:` pair, the first such case in the ROM.** If
  anyone finds a member spelling that yields the ROM's four-word head load, the
  verdict flips. Run that experiment before relying on it. **The split is
  planned but NOT executed**; see `notes/history/TU_BOUNDARY_PLANS.md`.
- **`code_80181A40` was two source files — fixed.** Split at `0x80182090`
  into `src/game/debug.c` (7 functions, owns rcsid run 34) and
  `src/game/landload.c` (owns run 35); `func_80180A80` and `func_80180B78`
  came out of `asm/main1e.s` into the lower object, whose seam is the `_fin`
  record at `0x80180A7C`. `func_801C9D24`'s apparent reference into run 34 was
  verified to be a `%hi`/`%lo` tracker artefact. All 18 previously byte-exact
  functions survived the move byte-exact. **Two findings from the execution
  generalise** and are written up in `notes/history/TU_BOUNDARY_PLANS.md`:
  splat writes a standalone `D_*.s` for an unreferenced symbol only if the
  `.c` **already names it in a pragma**, so for any pre-existing `.c` the
  pragma must be hand-written *before* the split that generates it and
  splat reports nothing at all if it is missing; and `pair − 0xC` is **not** a
  safe section start — run 35's twelve preceding bytes are
  `func_80181DC8`'s own pool literals, not a build stamp
  (`notes/TU_MAP.md` now says so).
- **Run 25 was never an error.** The earlier note claimed `code_8014FE88` is
  carved through `0x80156B84`; that figure was the ROM offset `0x056B84`
  written with a vram prefix. `ROM 0x056B84` is `vram 0x80155B84`, exactly the
  SN record padding that object up to its start. My note, my misreading.
- **A third error exists and is deliberately not fixed.** Runs 24 and 25 cover
  two objects but three TUs are carved over the same text: `0x8014F510` is
  spurious (`func_8014F400` and `func_8014F510` are one object), and run 25's
  object starts at `0x80150110`, not `0x8014FE88`. Fixing it means merging two
  fully matched ~26 KB `-O0` files for no byte and no unblocked function. Left
  alone on purpose.

## 4. Carving traps of the splat era

These applied while functions and data were pulled in through `GLOBAL_ASM`
and splat wrote the link; since 2026-12-10 the link is `linker_scripts/rom.ld`
and no pragma is left.

- splat **drops the unreferenced rcsid pair** wherever its own ordering falls,
  and since nothing references it, rodata migration cannot place it. **Move
  the `D_<stamp>.s` pragma to the top of the generated `.c` by hand** or every
  literal in the run lands 0x24 bytes early. Cost 59 bytes across five
  functions.
- splat silently **drops a trailing data symbol** at the end of a `c` segment,
  because it emits one `.s` per function and data blobs are not functions.
  Seam records must live in an `asm` segment.
- ~~`SUBALIGN(1)` means `.text` alignment padding rides inside a pragma'd
  function's `.s` and stops being emitted once that function becomes C,
  shifting the ROM by 4. Extend the neighbouring `asm` segment over the
  padding word (see `main1b2` at `0x046674`).~~ **Superseded 2026-12-10
  (notes/LINKER_FILL.md).** The link applies the original linker's rule
  itself: the layout, `linker_scripts/rom.ld`, has `. = ALIGN(16);` in front
  of every input statement of `.main`'s loaded sections and places the
  non-zero gap contents from `src/linker_debris.s`, so no gap needs a
  subsegment and no padding rides in anything. When you carve or move a
  boundary: a gap needs nothing in the yaml unless the subsegment in front of
  it is an `asm`/`data` blob (then end it with `- [0x...]`); if the gap holds
  non-zero bytes, give them a piece in that file, named for its address,
  starting where the object in front ends, and a line in the layout behind
  that object. `link_fill.py --check` fails the link if a piece is not in the
  layout or does not land at its address. SUBALIGN(1) itself stays
  (linker_debris pieces start off the line, and `.main_bss`'s statics are
  8/4/2-aligned).
- **A separate `rodata` subsegment cannot supply filler bytes.** spimdisasm
  works in whole words: a section starting at a non-4-aligned address
  silently came out three bytes short, which shifted `.text` and produced
  ~200 "jump to a non-instruction-aligned address" errors in *unrelated*
  files. When an object's pool ends short of the next 16-byte boundary the
  filler must come from the `.align` spimdisasm writes ahead of the first
  symbol *past* the pool — keep that symbol in the owning subsegment as
  `force_not_migration` and pull it in with a `GLOBAL_ASM` pragma. Document
  in place that the blob does not belong to the object carrying it.
- **Two adjacent objects can be mutually exclusive about rodata ownership.**
  `sirawdma.c`'s pool is 15 bytes and its one padding byte can only come from
  an `.align` belonging to `pirawread.c`'s own string, so exactly one of the
  two may own its run. `func_801CF710` is byte-exact at 46/46 and held back
  for that reason alone; the swap steps are in `notes/history/nearmiss/`.
- **splat's linker-script `.rodata` order** is the text-segment order, with
  each standalone `rodata` subsegment flushed immediately before the next
  `.rodata`-owning `c` segment. Not visible from the yaml.
- A rodata block starting 4 mod 8 must carry no `.align 3`; type its 8-byte
  constants as `f32` pairs in `symbol_addrs.txt`.

## 5. The `main` blob carve

`main` (vram 0x8010C920-0x80139D70, 185 KB, 14.9% of the code budget) had no
translation unit at all. **Twelve are now carved**, each closing exactly one
rcsid rodata run, all twelve boundaries proof-class under
`check_boundaries.py` (11 FILL, 1 PAD — no FLUSH bets). Three of them are
worked: `lzss.c` COMPLETE (3/3, an LZSS decompressor),
`savegame.c` COMPLETE (28/28, the EEPROM save layer), `audioinit.c` 1/2.

The method generalises to `main1d` and `main1f` and is written up in
`notes/MAIN_CARVE.md`. Three things from it belong here:

- **The rcsid runs partition the text, so you can count the objects.** Mapping
  every `%hi`/`%lo` in `.text` 0x8010C920-0x801BBA00 back to its run gives a
  monotone map; runs 1-17 land inside `main`, so `main` is 17 objects, and each
  boundary is pinned to a 0x40-0x3D0 byte window *before* any fill is looked
  at. That is what makes the fill oracle decisive rather than suggestive.
  **Parse the ROM, not `asm/*.s`** — spimdisasm bails to `.word` at every fill
  blob and swallows the next function, which silently loses whole runs.
- **`func_8010D170`'s switch table is at 0x80100040, below stamp 1 at
  0x80100070** -- but that is because the table is a DIFFERENT object's
  (libsn.c, SN's library code, which emits no pair), not because jump
  tables precede pairs: cc1 writes `#ident` at the head of `.rdata`, ahead of
  any table (corrected 2026-12-09, notes/data/messages.md's sibling
  work; glover.yaml's libsn.c .rodata entry). So the run's head is
  still not reliably `pair - 0xC`. Dumping
  `pair - 0xC` for all 18 runs in the first region: zeros twice, PE debris five
  times, and otherwise the *lower* object's own float literals. **Cut at the
  pair.**
- **`find_boundaries.py` has two false positives, one cause:** its instruction
  validator rejects COP0 register moves, so 0x8010D9C0 (`mfc0 $v0,$12` + `jr
  $ra` + `nop`, a leaf `func_8010C920` calls) and 0x8011C780 (`mtc0 $t0,$4` +
  `break 0`, inside the RSP boot microcode) both read as fill. A measured patch
  is proposed in the notes and deliberately not applied. It also *misses*
  0x80112830, whose one-word fill is a syntactically valid `j` to an address
  outside the ROM.

## 6. "Do these next"

### As of 2026-12-07

1. **The data.** 152 KB of the image still comes from `asm/data/*.s`: the
   game's `.data` and the `.rodata` runs no C file owns. `src/game/input.c`
   defines all 34 of its globals in C and `src/game/landload.c` /
   `src/game/nme.c` define their model-name tables; `notes/STITCH_FREE.md`
   has the recipe and its four limits. This is now the bulk of what stands
   between the tree and "all source".
2. ~~**`func_80191284`**, the last function~~ -- landed 2026-12-10 (above).
3. **Revisit what was landed on the blanket instruction.** README.md, "Landed on
   a blanket instruction", lists thirteen items that were byte-exact and held
   for the owner, and were merged on "its okay if some results are weird. those
   will be fixed later". Each has its measured alternatives in a comment at the
   site. The ones most worth a second look: the unproved run 15/16 seam
   (`src/game/anim.c`), the label rule in `tools/fixup_asm.py` (two sites,
   both in the function it lands), and `pl = &D_802902D8;` in `func_801A7B8C`.
4. **`-O2` + `inline` versus `-O3`.** `src/game/maths.c` is proved `-O3`.
   Every other object checked (the eleven of 0x8018xxxx, the five of
   0x801A6820..0x801BB710, `actor.c`, `screen.c`, `draw.c`,
   `camera.c`, `player.c`, `slotsel.c`) is byte-identical both
   ways. If the project takes `-O3`, the `inline` keywords can go;
   `tools/o3check.py` and `tools/intra_object_calls.py`
   are the checks.
5. **Declarations left inconsistent by the merge**, each harmless to the bytes:
   `D_801EC878` is `s16` in `draw.c` and `u16` in `main.c`;
   `D_801EAE70` (`namescr.c`) is `D_801EADF8[10]`; `State.cur` is tested
   signed in the menu screens and is `u32` in `menu.c`; `func_8014D61C`
   takes `s16` where the ROM cannot tell `s16` from `s32`; four of
   `anim.c`'s functions are still declared locally by their callers.
   (Done on feat/shared-types, 2026-12-09: notes/reconcile/STATUS.md.)
6. **Seven variables placed as `.objdata` pieces** of `src/linker_debris.s`
   (notes/LINKER_FILL.md): each can now be defined in its `.c` (a gap piece
   may start on any byte, which the old word-aligned fillers could not), and
   its piece deleted. (The 64-byte ROM header is source now,
   `src/header.s`.) The same goes for the 303 `.bss` variables of
   `src/bss_unowned.s`: each can be defined in its object's `.c`.
7. **`tools/MATCHING_GUIDE.md`** has a new closing section with the mechanisms
   found this round; the per-agent notes (`notes/history/ALLC_MID_NOTES.md`,
   `notes/history/ALLC_MID2_NOTES.md`, `notes/history/allc-8018_NOTES.md`,
   `notes/history/ALLC_LOW_REPORT.md`) have the detail and have not been folded in.

### Earlier list (historical; every count in it is stale)

Four agents are in flight as of this update: the parser near-miss
(`func_801835F4` + rebuilding `func_801857D4`), the libaudio tail (~22
functions in `drvrnew.c`, `load.c`, `cents2ratio.c`, `resample.c`,
`synallocvoice.c`, `synaddplayer.c`, `synallocfx.c`, `__assert`), the bss
layout, and `func_80180B78`.

**1. The bss layout — DONE, including COMMON.** `glover.yaml` now has a
filler → object → filler `.bss` chain and seven objects own a slot in it
(`io/sptask.c`, `io/vimgr.c`, `io/siacs.c`, `io/piacs.c`, `io/cartrominit.c`,
`io/leodiskinit.c`, `io/driverominit.c`). Ordinary `static`s worked from the
first round; a **global** tentative definition needs three more things, all in
tracked build files and no tool change:

- `bss_contains_common: True` on the `main` segment, which makes splat emit
  `<obj>(.bss COMMON .scommon)` instead of `<obj>(.bss)`. Without a statement
  naming COMMON, ld drops every common in the image into one orphan section
  after `.main_bss`; a bare `*(COMMON)` at the end of `.main_bss` does the same
  and is not a substitute.
- `-G 0` on the link. ld's default `-G 8` shoves any common of 8 bytes or under
  into a synthetic `.scommon` section laid out *ahead* of the object's COMMON
  block.
- `--sort-common=ascending`. ld's default is **no sort at all** — link-hash
  order — which got `io/siacs.c` right and `io/piacs.c`, identically declared,
  reversed. This is not a claim that the original linker sorted: it allocated
  in order of appearance, and ascending-by-alignment coincides with that only
  where an object's commons are declared smallest-alignment-first.

Two emission-order rules decide whether a chain is expressible, and neither is
visible from the yaml: a `.bss`/`.data` **sibling is emitted at its `c`
subsegment's TEXT position**, and a standalone filler is **hoisted to just
before the next sibling**. So the objects' required addresses must ascend in
the same order as their text. Full derivation in `notes/history/IO_REST_NOTES.md`.

**2. The remaining boundary questions.** ~~Three declared object starts are
UNALIGNED~~ — **ALL THREE ARE NOW FIXED and `tools/check_boundaries.py`
reports 0 unaligned** (138 pad-proved, 40 flush bets). `sched.c` became
`0x8017F200` during the `main1d` carve; `code_8015B524` became `0x80155B90`
and `code_8014FE88` became `0x80150110`, both derived in
`notes/REMAINDER_CARVE.md`. Run `tools/check_boundaries.py` after any segment
change anyway. Note its verdicts changed a while back: a lone zero word is
reported as SLOT (a `jr $ra` delay slot) rather than PAD, and twelve
boundaries moved from proof to bet — **a one-word pad is not a proof**.

**Every CPU blob in the ROM is now carved**, and `tools/find_boundaries.py`
proposes no candidate anywhere in game code — the nine that remain are RSP
microcode (`main1f2`, not decompilation work) or library. The open boundary
questions are down to exactly one, and it is DECLINED with the measurement
that declines it: the run 15/16 seam inside the 1376 bytes left as `main2z`,
where two FLUSH candidates (`0x80133B90`, `0x80133BD0`) cannot be separated
because all four oracles are *measured* silent — no `%hi`/`%lo` anywhere
references run 15, both sides are `-O2`, and no global straddles either
candidate. See `notes/REMAINDER_CARVE.md`.

**Two corrections that landed with those carves and that change how the
oracles should be read:**

* **`TU_MAP`'s stamp-table rows 51–55 are not rodata.** They sit inside the
  `assets` segment (the asset region, now built from `assets_dump/`); vram `0x801F5680` is `main_bss`, and the
  `ROM + 0x800FF000` arithmetic that produced their vram column does not apply
  above `0xF6680`. The count of game-source rcsid runs is **50**. This
  produces a convincing false positive if you do not bound the last run of
  each cluster — it made SN's host-comms layer appear to reference "run 51"
  seven times.
* **The premise "every game object emits a `$Revision:` pair" is FALSE.**
  `src/game/crc.c` is a three-function, 304-byte object that references
  no rcsid run at all, and its boundaries are proved four ways without any
  codegen argument (FILL below, PAD above, and an optimisation-level change at
  each end — it is `-O2` between two `-O0` objects). This does not reopen
  `screen.c`, whose reversal rested on `__inline`, but the premise must
  not be used again as if established.

`screen.c`'s split is Plan B in `notes/history/TU_BOUNDARY_PLANS.md` but the
verdict FLIPPED, so the split must NOT be executed; the plan is superseded.

**3. The documented near-misses**, all preserved in `notes/history/nearmiss/` with
their diagnoses and scores — do not rebuild them from scratch:
`func_80186420` 1027/1033, `func_8014D66C` 992/1085, `func_8018A050` 598/606
LCS (exact length, and the note says what NOT to retry), `func_8014C6B0`
512/570, `func_8014ED9C` 341/380, `func_8014E9F4` 97/206, `func_80143AFC`
125/1023 but fully decoded, `func_80181DC8` 103/127, `func_80189E78` 104/118,
`func_80189908` 85 vs 84, `alFxPull` 235/236, `synsetpitch` 35/36,
`gu/rotate.c` 100/181, `gu/lookathil.c` fully decoded but unattempted.
  `func_80181DC8` has had the `func_801877C0` rodata-ownership hypothesis
  tested against it and **falsified** — its object owns run 34 outright and the
  residual is the same 24 FP-register words. Do not retry it that way.

**4. What is left in raw assembly.** Roughly 255 real (non-microcode) library
functions, plus the game's own. About 42 of the "uncarved functions" in the
library region are RSP microcode, not CPU code, and are not decompilation work.

## 7. Closed questions

**READ THIS FIRST (2026-12-07).** This section used to be a list of functions
proved unreachable from C. Every one that was re-examined has landed
byte-exact: `func_8014308C`, `func_801857D4`, `func_8014B8F8`, `func_80143AFC`,
`func_801835F4`, and before them `func_80142A10`, `func_80186420` and
`func_801877C0`. In each case the compiler analysis in the old entry was
largely right and the conclusion was wrong, because it assumed the wrong
SOURCE: a block written once that the original wrote in both arms, a body
written out that the original called, an early `return` that the original had
as an `if` block, a `&&` that was a `?:`. **A verdict here is a hypothesis about
the source, not a fact about the compiler.** The entries are kept for their
measurements. `tools/MATCHING_GUIDE.md`, "What closed the 'unreachable'
functions", has the mechanisms.

- **`func_8014308C`** — REOPENED AND LANDED (2026-12-07, 72/72). This entry
  said "71/72, one bit: ROM has `beql`, cc1 emits `beqz`. Proven unreachable
  from C". It was a fact about the source: the else arm leaves with
  `continue` and the matrix work stands behind the if/else. The comment at
  the function and `notes/history/ALLC_MID2_NOTES.md` have the mechanism (reorg's
  liveness scan is overruled only by an unconditional jump on the path).
- **`func_801877C0`** was closed at 818/825 *until* rodata ownership landed,
  then matched 825/825. Its constants were its own compiler pool. This is the
  pattern: if the remaining diff is register *names* around FP constants,
  suspect pool ownership rather than grinding on source shape.
- **`func_801857D4`** — LANDED 787/787 (2026-12-07). This entry said "754/787.
  The C cannot reach both the hoisted load and the unfilled delay slot". The
  "hoisted load" was two clamps written as `MIN()` macros inside their
  expressions; the "unfilled delay slot" was an `if` block with `return 0`
  behind it where the candidate had an early return.
- **`func_80142A10`** — 412/415. The three pooled constants are in the *right*
  registers; only the emission order of their three `lwc1`s differs, and that
  is sched1 ranking a load by the length of its dependency path to the end of
  the block. The 607C load feeds three stores and so outranks two loads whose
  values are only used after the following calls. Statement order cannot
  override it: the pre-sched RTL does flip, and sched1 puts it back. All four
  const/non-const combinations and eight statement placements were tried.
- **`func_80186420`** — 1027/1033, measured by a *linked* verify reporting one
  24-byte differing range, not a harness score. Four instructions, same
  multiset and same registers, different order. cc1's scheduler needs two
  memory dependencies that gcc 2.7 creates only when both MEMs carry
  `MEM_IN_STRUCT_P`, and no admissible declaration provides them.
- **Delay-slot diffs where the ROM fills a slot you cannot.** MIPS's
  `define_delay` requires only `dslot == no && length == 1`, so a store before
  a branch is unconditionally eligible and `reorg`'s backward scan always takes
  it. Established from gcc 2.7.2.3's `reorg.c` and `mips.md` plus a survey of
  all 26 instances of the idiom in the ROM. `volatile` would change it and is
  not admissible as a codegen device.
- **`func_8014B8F8`** (HUD, `screen.c`) — LANDED (2026-12-07). The two
  bytes were not a cc1 decision at all: the period assembler leaves a
  branch-target label in front of its HI/LO hazard nop and GNU as moves it
  behind, which `tools/fixup_asm.py` rule 10 now reproduces. What follows is the
  old entry; its warning about `try_match.sh` stands. A `try_match.sh` **FULL
  MATCH is a trap here**. The candidate in the 05:xx scratchpad
  (`func_8014B8F8_final.c`, -O2) assembles to 166/166 modulo relocs, and its C
  is clean, plausible source — a `WidgetAnim` at Widget+0x24 plus two
  `step8`/`step16` inlines. Integrated into the TU (adopting `WidgetAnim`,
  which only touches sibling `func_8014B7F0` via same-offset field renames and
  keeps it byte-exact), a full `make verify` is **2 bytes off**: two internal
  `j` in the shared divide-by-`(frames-1)` block target the `nop` at
  `0x8014B998` in the ROM but the `div` one instruction later at `0x8014B99C`
  in our build. Every one of the 166 instructions is byte-identical; only the
  26-bit target field of those two jumps differs, which `try_match` cannot see
  because it treats jump targets as relocations. This is a cc1 jump-optimiser
  cross-jump-extent / delay-slot decision (does the merge label sit before or
  after the scheduling nop), same intractable class as `func_801857D4`. Do not
  re-attempt from a standalone full-match without a linked `make verify`.

## 8. Unmerged branches (2026-12-07)

**None that hold work.** Everything from the 2026-12-07 session is on `main`.
Its branches (`feat/allc-*`, `integ/allc`, `held/allc-staged`) and their
worktrees under `.claude/worktrees/` are fully merged and can be deleted; so
can `feat/tu-801B4010`, which has no commit of its own. `feat/reconcile` is
BEHIND `main` with nothing ahead.

Near-misses live in `notes/history/nearmiss/` on `main`. Most of what is there now is
historical: a file for a function that has landed is kept only where its
measurements say something the site comment does not.
