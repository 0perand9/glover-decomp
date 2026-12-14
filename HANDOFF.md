# Handoff — Glover (USA) matching decompilation

The current contract for anyone working on this tree: the rules, every owner
ruling, the workflow, the traps, and where things stand. State as of
2026-12-12. The chronology (what each round did, superseded plans, the old
"do these next" lists, closed questions) is in
`notes/history/HANDOFF_HISTORY.md`; `notes/README.md` says what every note
is. Notes written before 2026-12-10 name the game's files `code_XXXXXXXX`;
`notes/FILES.md` is the key.

## Where it stands

```
ROM       sha1 270be17b3c8da9b88a7b99c2a545b0bce16837f4   IDENTICAL (make verify)
coverage  97.17% of the code segment is C (976,812 of 1,005,248 B); 100.00% of
          what is not original assembly or linker output (make progress)
pragmas   0 GLOBAL_ASM, for functions or data, anywhere
objects   185 source files (59 game, 126 libraries), all complete; objcheck 185/185
bounds    151 pad-proved, 42 flush bets, 0 unaligned (tools/check_boundaries.py)
```

The rest of the code segment is not work: original assembly (24,528 B: the
RSP microcode, libultra's `.s` objects, SN's exception code, crt0, the
cartridge header) and linker output (3,908 B: alignment zeros and
`src/linker_debris.s`). `tools/progress.py` shows both on their own lines.

What is open:

1. **The naming pass** (notes/NAMING.md, notes/CALL_TREE.md): naming agents
   add rows to `notes/names/*.tsv` and apply them with `tools/rename.py`.
2. **Revisit what landed on the blanket instruction** (README.md, "Landed on
   a blanket instruction"; measurements in notes/BLANKET_REVISIT.md). Still
   open: `func_801B4078`'s single-use local, `pl = &D_802902D8;` in
   `func_801A7B8C`, the unproved run 15/16 seam (`src/game/anim.c`), the
   three `tools/fixup_asm.py` rules taken under it.
3. **`-O2` + `inline` versus `-O3`.** `src/game/maths.c` is proved `-O3`; the
   other objects checked built the same bytes both ways when measured
   (2026-12-07). `tools/o3check.py game/<file>` and
   `tools/intra_object_calls.py` are the checks. Re-measure before relying on
   it: on 2026-12-12 `o3check.py game/landload` reports DIFFERS (12 inline
   keywords deleted, .text 28408 vs 28320 B).
4. **The 303 `.bss` variables of `src/bss_unowned.s`**: each can be defined
   in its object's `.c` (and taken out of that file; its header says how).
5. **The PC port is parked** (owner ruling below).
6. **The history rewrite before publication**: `notes/history/PURGE.md` has
   the paths to purge; the driver runs it after all branches merge.

## The contract

The build must reproduce `baserom.z64` exactly. `make verify` is the only
authority. Two rules govern what may land:

1. **Nothing is committed unless `make verify` reports byte-for-byte
   identical.** A function that scores 246/247 keeps its `#pragma GLOBAL_ASM`
   and is reported as a near-miss. This is not negotiable and has been applied
   consistently — several complete, plausible functions are sitting unmerged
   because of it.

2. **Byte-exactness is necessary but not sufficient. The C must be plausible
   recovered source.** Four byte-exact functions have been *rejected* for
   reaching their match by means the original author would not have written:
   - `func_80184FC0` — 203/203 only by branching on an uninitialised local to
     act as a cse barrier. Preserved as
     `notes/history/nearmiss/func_80184FC0_from_abandoned_branch.c` if that
     judgement is ever reversed.
   - `func_8014D3AC` and others — 73/73 only by declaring a scalar as
     `extern u8 x[]` and reading `[0]`, purely to flip gcc 2.7's
     `MEM_IN_STRUCT_P` aliasing bit. Decisive evidence it was wrong: the
     neighbouring `func_8014BE1C` matches 142/142 with the *plain scalar* and
     only 107/142 with the array form. **`func_8014D3AC` has since been
     matched 73/73 with the plain scalar**, which vindicates the rejection
     outright — the honest declaration was reachable, and holding the line for
     it cost one function's delay and bought a correct one. `func_80186420`
     now has a byte-exact candidate rejected for the same move, kept as
     `notes/history/nearmiss/func_80186420_1033of1033_INADMISSIBLE.c`.

   Forbidden: uninitialised reads, dead branches, no-op constructs to steer the
   register allocator or defeat cse, scalar-as-array to flip aliasing,
   pre-reading constants into locals to move a load.

   **Rulings on cases that came close to the line.** The list above is not
   self-applying; these are the precedents.

   - **A named local holding a literal, read at more than one site, is
     allowed.** `u8 alpha = 0xFF; tip->unk2C = alpha; ... = alpha;` in
     `func_801835F4` is ordinary source: the variable is read, twice, and
     `0xFF` is an immediate so there is no load being relocated. It was also
     *required* by the ROM — a four-shape micro test showed
     `-fcse-skip-blocks` cannot carry the constant across the merge label
     because a conditional jump sits in the skipped block, so the ROM's single
     shared register can only come from one pseudo, i.e. a variable in the
     original. That is a recovery, not a lever.
   - **The test that separates the two.** Ask whether the ROM's codegen
     *requires* the construct, demonstrated by excluding the alternative
     mechanism — not whether adding it improves the score. The same local
     holding a literal used at **one** site only, added because it scored
     better, would be inadmissible: there the ROM gives no evidence a variable
     existed and the construct is indistinguishable from a lever.
   - **A spelling contradicted by already-matching code is wrong regardless of
     its score.** This has now settled six questions: `func_8014BE1C`,
     `func_8014D3AC`, `func_80186420`, `func_80143AFC`'s `u32 *` display list
     (twice), and `func_80202240`'s declaration. Check any scoring candidate
     against the byte-exact siblings before reporting it.
   - **`#line N "file.c"` is allowed; filler lines to reach a line number are
     not.** The SDK libraries call the IRIX `assert()` macro, so their asserting
     function bakes in `__FILE__` and `__LINE__`. Our build preprocesses
     `build/src/X.stripped.c`, so `__FILE__` cannot come out right by itself,
     and the line number implies ~50 lines of preamble whose content is
     unrecoverable. A single `#line 51 "sirawread.c"` supplies both — verified
     through this pipeline: `__FILE__` becomes the string and `__LINE__`
     becomes `li $6,0x33`. That is admissible because it **records two
     recovered facts and fabricates nothing**, in the same family as a
     `#pragma GLOBAL_ASM`. Writing 50 lines of invented declarations to push
     the assert down to line 51 is **not** admissible: it manufactures content
     that reads as recovered source, which is the same category error as a
     dead branch. Comment the directive to say what it records.
   - **A dead store the ROM requires in kind but not in letter:
     `func_801BA84C` (owner ruling, 2026-11-26).** The function is byte-exact
     only with `i += nv;` in the last arm of its batch loop, where nothing
     reads `i` afterwards. What the ROM shows, by exclusion: the index is
     assigned a second time inside that loop (loop.c leaves an induction
     variable unreduced in three cases, and the other two were built and do
     not match). What it cannot show is which statement did it, because flow
     deletes the store. The owner looked at the code and ruled: "i += nv; does
     seem like it would be added by a developer" -- it mirrors the `i += 28;`
     in the sibling arm. So it landed, with the evidence at the site. This is
     NOT licence for dead statements in general: it took a demonstrated
     requirement in the ROM, a statement that reads as ordinary bookkeeping,
     and the owner's eye on the code. A dead statement that is only a lever
     is still rejected.
   - **Owner rulings of 2026-12-01, each scoped to what the ROM had to show.**
     All six were byte-exact candidates held as pragmas. The owner approved
     them, and each landed with its evidence at the site.
     - *A literal held in a local before a loop* (`func_801B70F8`,
       `func_801B7344`, `func_801B7494`, `func_801B7764`): the ROM loads the
       4.0f **before** the duplicated loop-entry `blez`. loop.c hoists a
       literal only to after that test, as the same functions' genuine
       in-loop literals show. Not admissible when the load sits where a
       hoisted literal would.
     - *Two linker symbols at one ROM address* (`func_801326F0`): back-to-back
       ROM files, with end of A and start of B at the same address, and the
       ROM rebuilds each address in a branch-free function where cse would
       merge one symbol. The second names are neutral placeholders in
       `hardcoded_syms.txt` (`_B04D58A0SegmentRomEnd`,
       `_B04E3EE0SegmentRomStart`). Not a licence to alias other addresses.
     - *An unprototyped declaration* (`func_8011A6EC`'s
       `s32 func_8010E0D8();`): the ROM passes two arguments to a function
       whose matched definition takes none. **Resolved 2026-12-09
       (feat/data-low):** func_8010E0D8 is a state handler in the front end's
       state table, and its definition is byte-identical taking the two
       arguments, so the call now has a prototype.
     - *A list head and count as one record* (`SeqList`, `func_8012ACE4`):
       the count sits directly after the 0x60-byte head in .bss, and the ROM
       keeps its load/store behind a node store that a scalar's would be
       scheduled above (12/19 against 19/19). It is declared once in
       `include/cameo.h`, and every matched user is respelled to it,
       byte-neutral by objcheck. It is not LinkJ: that one's count is at +0x3C.
       Not a licence to invent an aggregate where the ROM shows neither the
       layout nor member codegen.
     - *The fourth button test* (`func_801BB8D4`): dead as compiled, but it is
       the fourth arm of a four-button mapping whose other three arms are in
       the ROM. The ROM's tail (`bnez / li $v0,1 / move $v0,$zero`) needs
       `return 0` to be reached from two places. Same treatment as `i += nv;`
       above: a dead test that is only a lever is still rejected.
     - *fixup_asm hoists an FP multiply out of `bc1tl`/`bc1fl`* (pass 0b, part
       1 only). Measured: 0 of 168 objects changed, and `func_801A77D8` is 187
       of 187 words with the rule and 185 without. The second nop behind the
       slot (nine sites) has since been measured and is in the tool as pass 0c
       (2026-12-07; see "Landed on a blanket instruction" in README.md).
   - **Owner rulings of 2026-12-09** ("yes to all", on the measurements in
     `notes/BLANKET_REVISIT.md`, `notes/FUNCTION_REGIONS.md` and
     `notes/SDK_DATA.md`). Each is scoped to what the ROM showed.
     - *Four blanket-instruction items are now rulings*: the red-channel
       variable in `func_801ABD38` (the `alpha` argument: one pseudo across a
       merge), `goto done` in `func_80157708` (the control flow itself; the
       goto-free flag form is ten instructions long), `D_8028FBB0[2]` /
       `D_802902D0[2]` (an aggregate is required and no larger one is shown),
       `D_801F1AD8[3]` (an aggregate is required; read by index). Two more get
       the `i += nv;` treatment, required in kind but not in letter:
       `Plane *p = NULL;` in `func_80162FF8` and the repeated
       `if (k >= 0.0f)` in `func_801B2B58`. `func_801B4078` and
       `func_801A7B8C` stay open.
     - *Inline assembly for an instruction C cannot express*
       (`__asm__("break 1")` in `func_8010D39C`): the trap is in the ROM in
       the middle of compiled code. Admissible because it records the
       instruction and steers nothing, as `#line` records two facts. Not a
       licence to write any other instruction as inline assembly when C can
       produce it.
     - *IDO in the build* for the three audio objects at 0x801BF800..0x801C4030,
       which the ROM shows were compiled by IDO (`or` moves, argument spills in
       leaves). That compiler for those three files only.
     - *`SDK_COMM_IN_ORDER`* (Makefile): the SDK counterpart of
       `COMM_IN_ORDER`, per object, linker emulation of the same kind.
     - *A text-less object is named after its `.data` address*
       (`src/game/messages.c`).
     - *The SDK owns `.data` 0x801F43A0..0x801F46D0*; the IDO objects' `.data`
       is 0x801F3E00..0x801F43A0 only (0x801F0000..0x801F008C, also first listed
       as theirs, is nme.c's enemy-type records). Every reference
       above 0x801F41F8 is the SDK's.
     - *`D_801F0238` may be retyped from `MtxF` to the vertex data its bytes
       are*, kept only if `draw.c`'s whole-object copy stays
       byte-identical.
   - **Owner rulings of 2026-12-09, second set** ("do your recommendations").
     - *`.bss` alignment differs for globals and statics*
       (`notes/BSS_ALIGNMENT.md`): globals on gas's 8/4/2 ladder by size,
       statics on the largest power of two dividing the size, at most 8.
       `COMM_IN_ORDER` writes an explicit `.align` per allocation. A
       variable may be made `static` on this evidence (as
       `levelcode.c`'s three Vec3fs are), with the measurement at the
       site. The rule rests on two objects; revise it if a third breaks it.
     - *An object may own a variable by position alone* when it lies inside
       that object's run between seam records (`Joint *D_801E76B0` in
       `cameo.c`). Say so in a comment at the definition.
     - *`Src.unk1C` / `Src.unk20` become `u8 *` / `u16 *`* if the users can
       be written as ordinary pointer code, byte-identical. Forty `(s32)`
       casts are not that; then they stay `s32`.
     - *`Blur` (0x580) and `NodeQ` (0x578) stay separate types*, unless code
       shows one containing the other.
     - *Locals declared and never used, where a reference shows the original
       declared them* (`func_801C3758`, the game's copy of `alSynNew`, whose
       two unused pointer locals the SDK's own `alSynNew` declares; without
       them the frame is 8 bytes short). Admissible because the reference
       shows the source, not because the frame needs padding: a padding
       local with no such evidence is still a lever. Cite the reference as
       fact only; no text from it.
     - *Two statements on one line where the ROM requires it* (IDO only:
       as1 reorders within a source line and not across lines;
       `func_801C0B00`, `func_801C0C70`, `func_801C0CD4`). It records the
       original's layout, as `#line` records a file name. Only where the
       two-line form is measured not to match, with that measurement at the
       site.
     - *`ObjPlane`'s corners are not forced into one definition*: three files
       walk them as `Vec3f[3]`, two index the floats flat, and one
       definition needs a cast chosen for codegen on one side. The local
       definitions stay; recorded in `notes/reconcile/EXCEPTIONS.md`.
   - **Owner rulings of 2026-12-09, third set** ("as recommended").
     - *Run 1's `$Revision` pair* (0x80100070) belongs to the text-less
       memory-map object `src/game/memmap.c`, by inference: cc1 writes
       `#ident` ahead of any jump table, so `libsn.c` (whose table is
       below the pair) cannot have emitted it, and the only other candidate
       is SN's hand-written code. The file says it is an inference. (Since
       2026-12-10 the file is `lib/libsn/src/memmap.c`, a member of
       libsn.a by the owner's ruling, and the inference moved with it.)
     - *`notes/reconcile/objcheck.py` reads microcode symbols from the linked
       ELF*, for names `build/rsp/*.o` define and only those (a broader
       version changed `sched.c`'s result).
     - *`libsn.c` calls SN's routines by their `sn_*` names*; the
       address-named aliases in `src/sn/exception.s` go.
     - *The 0x7C0 zero bytes at 0x801F3640*, between `gspSprite2D`'s data and
       `aspMain`'s, stay a named unowned filler: nothing reaches them.
     - *Coverage reports original assembly separately*: RSP microcode,
       libultra's hand-written `.s`, SN's exception code. `tools/progress.py`
       shows the strict figure as before and a second one with that category
       out of the denominator; neither hides the other.
   - **Owner rulings of 2026-12-09, fourth set** ("as recommended").
     - *0x801ED3C0..0x801ED3E0 is `maths.c`'s by position and subject*
       (the zero vector, identity quaternions; nothing in the ROM separates
       it from `text.c` below). Weaker than ownership between seam
       records; the comment at the definition says exactly what it rests on.
     - *`D_801F6030` and the word at 0x801E65BC stay unowned*: the evidence
       does not decide between the candidates.
     - *An offset line in `hardcoded_syms.txt` is the faithful spelling where
       the member or whole-word form changes the code* (`D_801ED403`,
       `D_801F652B`): the original most likely declared a separate extern.
       Unlike other offset lines, these are not debts to retire.
     - *A float comparison the ROM performs may be written as one*
       (`func_801C15B8`: `(cmd & 0x80) != 0.0f`; the ROM has `cvt.s.w` and
       `c.eq.s`, the integer test is 6 words short and an if/else 10 long).
       The comparison is the ROM's; the spelling is ours, and the comment says
       so. Not a licence for a float conversion the ROM does not perform.
   - **Owner ruling of 2026-12-09, fifth** (accepted from `feat/linker-fill`,
     `notes/LINKER_FILL.md`). *The 12 bytes in front of each `$Revision:` pair
     are linker debris, not a per-file build stamp.* Their contents differ at
     every seam, and they start 12 bytes below a 16-byte boundary, where no
     object can start (every object section starts 16-aligned). So a file's
     `.rodata` begins at its pair; the debris sits in the gap in front and
     comes from `src/sn/linker_debris.s`. Where this file or
     `notes/TU_MAP.md` says "build stamp", read "linker debris in the gap".
   - **Owner rulings of 2026-12-11** (on `notes/PORT.md`'s inventory).
     - *Apply PORT.md's measured (a) items 1-4 to the matching tree*: literal
       record sizes as `sizeof`, the nine pointer retypes, the SDK's public
       `OS_K0_TO_PHYSICAL` (subtraction form) added to `PR/os.h` for the KSEG0
       sites, and the SDK's names for the address-named SDK symbols.
     - *`gSP*`/`gDP*` macros go in `PR/gbi.h`, in the SDK's names and
       shapes*, and the hand-built command words are respelled with them
       where the bytes stay identical. The original was written against the
       SDK's gbi.h, so this is the plausible spelling, not a project header.
       It supersedes "gbi.h is minimal on purpose". Raw opcodes become `G_`
       constants where no macro fits.
     - *The PC port is parked* (owner, 2026-12-11: no separate build that
       does not work the way the owner wants). What was decided before it
       was parked, kept for if it is taken up again:
       libultraship (MIT) for the renderer, window, input and
       audio output, plus our own layer for the scheduler, loaders and audio
       pipeline; no recompiled ROM. Assets are read from the user's ROM at
       startup and parsed into native records. The port always reproduces
       the ROM's behaviour, including the unassigned reads and the
       `gMsgTimeUp` read (values measured by the harness); there is no fix
       option.
   - **`func_8016A058` landed with known oddities, by an owner ruling of
     2026-11-26. This is an exception for one function, not a relaxation of
     rule 2.** The ruling, verbatim: "for a function this large, its okay for
     now to have some oddities in my opinion. i would say start an agent and
     start including that in the build please". Scope: `func_8016A058` in
     `src/game/player.c` (7,731 instructions, the largest function in the
     ROM), and "for now" -- the oddities are to be resolved in follow-up
     commits, each keeping `make verify` byte-for-byte. What it permits there:
     constructs that are byte-exact but not shown to be original source (a
     placeholder aggregate `Gbl D_80290000` with a placeholder line in
     `symbol_addrs.txt`, struct members declared as their own externs, a
     pointer lever `fp`, frame-padding locals, an unassigned read of `pick`
     that the ROM itself performs, a single-use flag, gotos, raw-offset
     casts). The price was that none of them may pass for recovered source:
     every one is tagged `ODDITY:` at its site and listed under "KNOWN
     ODDITIES" in the function's header comment, with what would resolve it.
     Follow-up commits the same day resolved fourteen of the twenty
     entries at no cost in bytes (the placeholder aggregate, the member
     externs, the lever, every goto and raw-offset cast among them); the six
     that remain each state in the header what the ROM shows and what it does
     not. Two of the six are what the ruling was really needed for: the
     unassigned read of `pick`, which the ROM itself performs, and the
     single-use flag `chg`.
     **Do not cite this for any other function.** Everywhere else the list
     above stands exactly as written: a byte-exact candidate that needs an
     uninitialised read, a lever or an invented aggregate is still reported
     as a near-miss and keeps its pragma. And do not copy a declaration out
     of that function's block into another file without reading the comment
     above it: each says what the ROM shows about the object and, where
     something is inferred (the first word of `Unk164`), says that too.

**Standing decisions recorded in README.md ("The contract")** and not
repeated above; they bind the same way:

- **A read of an unassigned local is recovered source when the ROM itself
  performs it** — the register is read on a path where nothing wrote it, so
  the original had the same latent bug. Each such site carries the path and
  addresses in a comment. An uninitialised read added to *steer* code
  generation, rather than one the ROM performs, is still rejected.
- **An unused aggregate the stack frame requires is declared**, with the frame
  evidence at the site.
- **A declaration without a prototype** is also admissible when the ROM passes
  an argument as the type it was read with where the prototype would convert
  it (`func_8015D020` calling `func_8015F910`: `lb` in the ROM, `lbu` with the
  `u8` prototype in scope).
- **An assembler rule enters `tools/fixup_asm.py` only when it is measured**:
  a ROM count justifies it, no other object of a from-scratch build changes,
  and the function it lands is exact with it and short without.
- **The blanket instruction (2026-12-07)**: thirteen held byte-exact
  candidates were merged on "its okay if some results are weird. those will be
  fixed later". They are in the tree without having passed the test one by
  one, and none is a precedent; README.md lists them, and the ones ruled on
  since are in the 2026-12-09 rulings above.
- Where the test cannot settle a case, the candidate is held with a
  `_NEEDS_RULING.c` body in `notes/nearmiss/` and the owner decides. A rejected
  candidate is preserved with its diagnosis, never deleted
  (`tools/check_candidates.py` checks each carries a body); the matching era's
  are in `notes/history/nearmiss/`, among them `func_80184FC0`'s 203/203 with
  the uninitialised cse barrier (`func_80184FC0_from_abandoned_branch.c`; the
  branch `feat/parser-nearmiss` that held it is gone).

## The tree: file names and headers (refactor step 1, 2026-12-10)

The owner asked for the code to "look more like production code in the
files and everything". `notes/REFACTOR_PLAN.md` has the plan and the
measurements. What holds:

- **File names.** Every game file is named after what it does:
  `src/game/actor.c`, `camera.c`, `platform.c`, ... (the text-less data
  objects included); the three IDO-compiled audio objects are
  `lib/audiodrv/src/` (sequencer.c, audiomgr.c, synth.c); SN's PC
  file-server client is `lib/libsn/src/libsn.c`; libaudio's `copy.c`
  (alCopy) is `lib/libultra/src/libaudio/copy.c`. The ROM names no game source file (searched: only
  the eleven asserting SDK objects name theirs, and "save.c" is libaudio's),
  so the names are ours, each with its evidence in
  **`tools/refactor/files.tsv`, the single table of names**. Renaming a file
  again: change its row, `python tools/refactor/apply_renames.py build`
  (git mv, Makefile, rom.ld, glover.yaml, objcheck baseline keys), then
  `apply_renames.py text` over the documents. Notes written before 2026-12-10
  use `code_XXXXXXXX`; **`notes/FILES.md` is the key**. Tools find the game's
  files through `tools/refactor/files.py`, never by a name pattern.
- **Headers.** `include/structs.h`, `functions.h` and `variables.h` are gone:
  one header per module (`include/actor.h` for `src/game/actor.c`, ...), plus
  `include/types.h` (a typedef for every record, so headers name records by
  pointer without including each other) and `include/assets.h`. Each game file
  includes the module headers it uses. **Read `include/README.md`** for what
  goes where and the rules. Record owners: `tools/refactor/types.tsv`.
  `notes/reconcile/proto.py` and `var.py` write the right module header
  (`tools/refactor/headers.py`); `split_headers.py route NAME` says where a
  declaration from an old branch belongs.
- **The .bss rule** carries over: a defining file's uninitialised globals in
  its own header, all or none, in definition order; where its block holds
  statics (levplat.c, levelcode.c; game.c too) it includes its own header
  below the block. **`notes/reconcile/var.py check` reads each object's
  .bss and checks the preprocessed first-declaration order.**
- **platCarry is in no header**, deliberately: its call in actor.c, above its
  definition in the same file, is byte-exact only unprototyped (u8 argument).
  Of the 14 unprototyped calls in the game's C, that is the only one the ROM
  needs (each measured with a prototype).
- **`make verify` runs `make layout-check`** (owner, 2026-12-10). See "The
  layout" below.

## The libraries, each its own build (2026-12-10)

The owner: "separate libultra into a new build that then gets imported by the
main glover project. do for all projects like this so it builds more like
real software." **Read `notes/LIBRARIES.md`**: the evidence for the
grouping, the layout, how the link names members, and the owner's rulings
(memmap.c is libsn's, parameters.s defines the boot globals).

- **`lib/<name>/`** per library: `Makefile` (its sources in ROM order, its
  include path, its per-object flags, its archive), `src/` (sources and
  private headers), `include/` (public headers). `lib/libultra` ->
  `build/lib/libultra_d.a` (os, io, gu, libc, debug, **and** libaudio and
  sp: the SDK shipped them in libultra, and the ROM interleaves them as one
  archive's members); `lib/libgcc` -> `libgcc.a`; `lib/libsn` -> `libsn.a`;
  `lib/audiodrv` -> `libaudiodrv.a` (the IDO driver; the name is ours);
  `lib/ucode` -> `build/lib/ucode/*.o` (microcode as objects, like the SDK's).
- **The game** stays `src/game/`, compiled against `include/` (its headers
  only now) and the libraries' public `include/`s. The ROM's own `.s` --
  header, crt0, `src/linker_debris.s` (moved from `src/sn/`: it is the SN
  *linker's* output), `src/bss_unowned.s` -- stay in `src/`.
- **Building**: `make` as before; `make -C lib/libultra` or `make libultra`
  builds one library alone; `make libs` every archive. The top-level
  Makefile includes each `lib/<name>/Makefile` (one make graph); the shared
  pieces (toolchain, the cc1 -> fixup -> gas pipeline, `ARCHIVE`) are there.
- **The link**: `rom.ld` names a library object as an archive member,
  `build/lib/libultra_d.a:vimgr.o(.text)`, same order, same gap rule; the
  archives go to ld after the scripts, members load by reference. Member
  names are the source's stem plus `.o`; the archive recipe fails on a
  collision. `tools/components.py` maps member <-> object <-> source for the
  tools (progress, layout_check, callgraph, files.py, demotest, ...).
- **glover.yaml** names every segment by repository path (`src_path: .`):
  `src/game/actor`, `lib/libultra/src/io/vimgr`, `lib/ucode/aspMain`.
- **`macro.inc`** is splat's generated macro file and the toolchain's, not a
  game header: `tools/asm/macro.inc` (`generated_asm_macros_directory`),
  every gas run gets `-Itools/asm`.
- **Carving or renaming a library object** now means: its line in the
  library's `Makefile` source list (and flags), its `archive:member`
  statements in `rom.ld` (the member name is the stem), the yaml.

## Names

The naming pass is under way. Read **notes/CALL_TREE.md** (the
program from boot down: threads, game loop, game modes, frame order,
subsystems, a proposed phase-2 split) and **notes/NAMING.md** (the
convention: evidence for every name, recorded in the table row). Tools:
`tools/callgraph.py` (call graph off the linked build), `tools/rename.py`
(applies notes/names/*.tsv across src/, include/ and linker_scripts/;
refuses collisions; `--merge` re-applies after a conflict), `tools/owners.py`
(writes notes/names/OWNERS.md: one owner subsystem per file, shared type and
global). objcheck.py maps renamed symbols back through the tables, so its
baseline stays valid across renames. Phase 1 named the core (about 200
functions and globals, notes/names/core.tsv, core_modes.tsv).

## Behaviour tests

`make demotest` (notes/DEMOTEST.md, `tools/demotest/`) is a second check
beside `make verify`, never instead of it: the ROM runs headless in libretro
mupen64plus-next (angrylion RDP, cxd4 RSP) through the recorded demos (5
attract demos, the presentation's record 43, records 0..41 in their levels
via the level select) and one scripted input stream, and every 4 VIs the
screen, 9 RAM classes and 24 named records are compared with references
from baserom.z64 (`make demotest-ref`, into gitignored `demotest_ref/`).

* Behaviour = the screen, the game's .data/.bss, the heap, compared when the
  game thread is idle ("settled"). Volatile = libultra, thread records,
  message queues, stacks, display lists, audio-thread state, framebuffers
  in RAM: printed, never a failure. Which is which was found by a control ROM
  that only boots a few cycles later (`demotest.py control`, must pass).
* A failure re-runs both ROMs in lockstep and names the exact first VI and
  symbol. Three one-constant C changes (gravity, jump, an enemy pause) were
  each caught at the symbol they change; a byte-identical rebuild and the
  control pass.
* Matching build: 46/46, ~2 min (`make demotest-quick`: ~35 s). Re-record
  the references after a nixpkgs update changes the core (the tool warns).
* Scenario symbols are read through build/glover.elf, so renames are
  followed; a scenario that names a symbol the build lost fails loudly
  (`KeyError: symbol ... is not in build/glover.elf`) -- update
  `tools/demotest/scenarios.py` / `layout.py` with the rename.
* The Makefile block is the file's last, self-contained.

## The SDK library objects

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

## Object boundaries

`notes/TU_MAP.md` (the `$Revision:` runs) and the four carve notes
(`notes/MAIN_CARVE.md`, `MAIN1D_CARVE.md`, `MAIN1F_CARVE.md`,
`REMAINDER_CARVE.md`) are the evidence for every boundary; the audit of the
boundaries carved before the oracles existed is in
`notes/history/HANDOFF_HISTORY.md`. Two agreeing oracles is what makes a
boundary safe to act on; reference closure remains the confirmation of last
resort. **A wrong boundary makes the correct source spelling impossible**, so
the next agent grinds against a contradiction rather than a codegen problem.
`screen.c` stays one object (the split once planned flipped and must NOT be
executed), and runs 24/25's spurious third TU at `0x8014F510` is left alone on
purpose (fixing it merges two matched `-O0` files for no byte).

**The oracles besides the rcsid runs, alignment fill, optimisation level and
reference closure** (README.md, "Finding translation-unit boundaries"):

- **Object starts are 16-byte aligned** — 16 for 16 across every
  record-confirmed boundary. An unaligned address cannot be an object start,
  which condemns `0x8014FE88` and `0x8015B524` as TU heads for nothing.
- **A record's presence is positive evidence; its absence is not evidence
  against.** About a third of boundaries have no record, including
  `screen.c`'s own lower seam. Also: records are **not** all ASCII
  (`C4000301`, `14000000 03000000 0A000000`, `00001700`) — scan for the shape,
  and reject candidates whose first word is a prologue (`27BD FFxx`), which is
  the dominant false positive.

**The run head.** A file's `.rodata` begins at its `$Revision:` pair, which
is 16-aligned, and its first literal is at pair + 0x24; the 12 bytes in front
of the pair are linker debris in the gap, not the file's (owner's fifth
ruling of 2026-12-09; read "build stamp" in older notes, TU_MAP.md included,
that way). `pair + 0x24` is always 4 mod 8, which is where an `.align 3`
bites. A dump of `pair - 0xC` over the first 18 runs gave zeros twice, PE
debris five times and otherwise the *lower* object's own float literals (run
35's are `func_80181DC8`'s pool): cut at the pair.

**Two premises that are false:**

- *"Every game object emits a `$Revision:` pair."* `src/game/crc.c` is a
  three-function, 304-byte object that references no rcsid run at all, its
  boundaries proved four ways without any codegen argument.
- *TU_MAP's stamp-table rows 51-55 are rodata.* They sit inside the asset
  region; the count of game-source rcsid runs is **50**. Not bounding the
  last run of each cluster produces a convincing false positive (SN's
  host-comms layer appeared to reference "run 51" seven times).

- **Parse the ROM, not `asm/*.s`**, for the rcsid partition — spimdisasm
  bails to `.word` at every fill blob and swallows the next function, which
  silently loses whole runs.
- **`find_boundaries.py` has two false positives, one cause:** its instruction
  validator rejects COP0 register moves, so 0x8010D9C0 (`mfc0 $v0,$12` + `jr
  $ra` + `nop`) and 0x8011C780 (`mtc0 $t0,$4` + `break 0`, inside the RSP boot
  microcode) both read as fill. A measured patch
  (`notes/history/patches/find_boundaries_strict_is_code.py`) is deliberately
  not applied. It also *misses* 0x80112830, whose one-word fill is a
  syntactically valid `j` to an address outside the ROM.

## The layout: `linker_scripts/rom.ld` (2026-12-10)

`make` links **one hand-kept file**, `linker_scripts/rom.ld`: the whole
cartridge in ROM order (header, IPL3, crt0, the main segment's `.rodata`,
`.text`, `.data` and `.bss` object by object, the assets), with the original
linker's rules written out and commented at its top. It is also the input
list: ld opens each file it names and the Makefile builds exactly those
(`O_FILES` is read from it). splat no longer writes the link: `make split`
puts splat's own script in `build/splat/glover.ld`, for comparison only, and
its `undefined_*_auto.txt` are not read by the link at all.

What the build uses, and nothing else (README.md, "Building"):

- tracked source: `src/game/*.c` and `lib/*/src/**` (the libraries, each
  built into its archive by its `lib/<name>/Makefile`); the hand-written
  assembly `src/header.s` (the cartridge header, CRCs filled by
  `gloverassets checksum`), `src/entry.s` (crt0), `lib/libultra/src/**/*.s`
  (libultra's assembly objects, each with its own `.data`/`.rodata`,
  generated once from the disassembly and maintained by hand),
  `lib/libsn/src/exception.s`, `lib/ucode/src/*.s`, `src/linker_debris.s`
  and `src/bss_unowned.s`; the layout; `linker_scripts/hardcoded_syms.txt`;
- extracted once from `baserom.z64` on the first `make`, gitignored, never
  overwritten: `assets_dump/` (the asset files) and `boot_dump/ipl3_6102.bin`
  (Nintendo's CIC-6102 boot code; it cannot be source).

**`src/bss_unowned.s`** holds the `.bss` ranges whose variables the C does
not define yet (still `extern` there): one section per range, named for its
start address, defining the variables by name, placed in the layout behind
the object it follows and checked by `link_fill.py --check` like the debris.
When a variable becomes a definition in its `.c`, delete it there (rename the
section if it was the first of its range; drop the section and its layout
line if it was the whole range).

**Every symbol an object references is defined by an object**, by the asset
pack (`build/assets_syms.ld`), or by a commented line in `hardcoded_syms.txt`
(addresses outside every object: the boot area, the RAM below 0x80100000 the
game lays out by address, the heap above `.bss` as offsets from
`main_BSS_END`; and second names for things objects define). A link error
for an undefined symbol now means exactly that; it is no longer papered over
by splat's assignments.

**`make symcheck REF=<trusted glover.elf>`**: `make verify` compares ROM
bytes and cannot see `.bss`; this compares symbol tables (every name at the
same address). Run it for any layout or `.bss` change.

### Carving or moving a boundary now

**`linker_scripts/rom.ld` is the authority for the link** (owner,
2026-12-10). `glover.yaml` is splat's input for the development disassembly
(`asm/`) and must be kept in step with it: both describe the same objects in
the same order, kept by hand, and `make layout-check` (which `make verify`
now runs, re-splitting when the yaml has changed) fails on any drift. A carve
changes both:

1. `glover.yaml`, as before, so `make split` disassembles by the new
   boundaries (for the agents' `asm/`).
2. `rom.ld`: the new object's statements in each list it has sections in
   (`. = ALIGN(16); build/src/<x>.c.o(.rodata);` / `(.text)` / `(.data)`,
   and `build/src/<x>.c.o(.bss COMMON .scommon);` in `.main_bss`; for a
   library object the archive member, `build/lib/libultra_d.a:<stem>.o`),
   at its place in the ROM order; move any debris piece of
   `src/linker_debris.s` to behind the object it now follows; shrink
   `src/bss_unowned.s` for `.bss` the new object defines.
3. The per-file flags: the top-level Makefile for a game file, the
   library's `lib/<name>/Makefile` (and its source list) for a library one.
4. `make split && make layout-check` (the object order of the two agrees),
   then `make verify` and `make symcheck`, and `tools/check_boundaries.py`
   (a one-word zero pad is a bet, not a proof).

A file the layout does not name is not linked and its sections are discarded
(`/DISCARD/`), exactly as with splat's script; the debris and bss checks catch
a piece left behind, `verify` the rest.

## Carving a TU: the traps, all already paid for

- **The SDK library objects were assembled by a DIFFERENT assembler, and
  nothing in them can match without `--sdk`.** Measured across `.text`, with a
  clean split at `0x801BB69C`/`0x801BF918` and no mixing: a coprocessor move
  followed by an instruction reading its destination is separated by a `nop`
  170 times out of 174 in the libraries and **never once (0/1118)** in the
  game's code; the libraries use real `sdc1`/`ldc1` where the game's code uses
  a `swc1` pair; and `li.s` expands inline as `lui`/`ori`/`mtc1` rather than
  being pooled into `.rodata`. They were assembled for an ISA without
  coprocessor interlocks, the game's code for the vr4300 which has them.
  `as -march=mips2 -G 0` reproduces all three.

  Use `FIXUPFLAGS := --sdk` per TU in the `Makefile`, and score with
  `SDK=1 AS_OPT=-O2 bash tools/try_match.sh …`. Without it a function in
  `sprite.c` reads 32/813 where it is really 652/813 — so an SDK-library score
  measured without `SDK=1` is not a lower bound, it is noise.
- **An SDK object's `.rodata` pool is NOT the distance to the next literal, and
  reserving three bytes too many shifts the whole image.** `cc1` writes its
  `.align` *before* each constant and not after the last one, so `"EX\0"` plus
  a 12-character file name is **17** bytes (3→4, then 13), not 20. Declaring a
  20-byte run for `io/epirawread.c` put `.text` three bytes low and produced
  **8844** `jump to a non-instruction-aligned address` errors across ~100
  unrelated files, from `entry.s` to `__umoddi3`. The diagnostic names the file
  whose jump failed, never the object that shifted, so it reads as a problem
  everywhere except at the cause. When you see it, check the pool length of
  whatever `.rodata` you last declared **first**. (The fix in splat's
disassembly, while these were pragmas: run the subsegment to
  the next 16-byte boundary and carry the trailing bytes as an unreferenced
  `GLOBAL_ASM` blob with `align:4 force_not_migration:True`, as
  `io/sirawwrite.c` and `io/epirawread.c` did.)
- **Verify the optimisation level for the TU itself.** This ROM contains both
  `-O0` and `-O2` files in adjacent objects and inferring from a neighbour has
  been wrong twice. Beware false positives: `sra $fp,$v0,1` is an ordinary
  callee-saved use, not an `$fp` frame.

The splat-era traps that applied only while functions and data were still
pulled in through `GLOBAL_ASM` (placing the rcsid pragma by hand, splat
dropping a trailing data symbol, rodata subsegments that cannot supply
filler, pool ownership between `sirawdma.c` and `pirawread.c`, splat's
`.rodata` order, 8-byte constants in a 4-mod-8 block) are in
`notes/history/HANDOFF_HISTORY.md`, section 4.

## Read the compiler dumps instead of guessing

`cc1 -da` writes a dump per pass. `.lreg`/`.greg` give every pseudo as
`used R times across L insns`, the exact input to the allocator's
`floor_log2(R) * R * size / L` priority. `.loop` is loop.c's whole biv/giv
decision trace. `.rtl`/`.flow`/`.sched` give generation order either side of
scheduling. **Five functions were closed this way after blind spelling
searches had failed, one of them after 38 attempts.** This is the most
valuable section of `tools/MATCHING_GUIDE.md`; read it before writing C.

**A verdict that a function is out of reach of C is a hypothesis about the
source, not a fact about the compiler.** Every function this project once
recorded as unreachable landed byte-exact; in each case the compiler analysis
was largely right and the assumed SOURCE was wrong (a block written once that
the original wrote in both arms, a body written out that the original called,
an early `return` that the original had as an `if` block, a `&&` that was a
`?:`). `tools/MATCHING_GUIDE.md`, "What closed the 'unreachable' functions",
has the mechanisms; the old entries are in the history file. Two compiler
facts from them stand:

- **Delay-slot diffs where the ROM fills a slot you cannot.** MIPS's
  `define_delay` requires only `dslot == no && length == 1`, so a store before
  a branch is unconditionally eligible and `reorg`'s backward scan always takes
  it (gcc 2.7.2.3's `reorg.c` and `mips.md`, and all 26 instances of the idiom
  in the ROM). `volatile` would change it and is not admissible as a codegen
  device.
- **A `try_match.sh` FULL MATCH is not a linked match.** It treats jump
  targets as relocations, so a candidate can be 166/166 there and 2 bytes off
  in `make verify` (two `j` targeting the `nop` before a merge label in one
  build and the instruction after it in the other: `func_8014B8F8`, which
  needed `fixup_asm.py` rule 10). Do not land from a standalone full match
  without a linked `make verify`.

## Things that will bite you

- **Old branches, old names.** A branch forked before 2026-12-10 edits
  `src/code_*.c` and the three old headers. git follows the renames (the
  rename commit is content-identical: merge, then check `git diff -M
  --stat`); a declaration it added to an old header goes where
  `python tools/refactor/split_headers.py route NAME` says; its rename
  table's static scopes are mapped through files.tsv by rename.py.
- **The IDO objects need `-Ilib/libultra/src`** (lib/audiodrv/Makefile):
  they include `"libaudio/synthInternals.h"`, libultra's private header.
- **Branches forked before feat/libsplit** edit `src/libultra/`,
  `src/libaudio/`, `src/sp/`, `src/sn/`, `src/audio/`, `src/rsp/`,
  `src/libgcc/` and `include/PR/`; git follows the moves (all `git mv`). A
  per-file flag they add to the top-level Makefile for a library object
  belongs in that library's `lib/<name>/Makefile` now, under the new path;
  a layout line names the archive member (notes/LIBRARIES.md).
- **A `#line` that switches the file name back names the stripped copy's
  build path** (env.c, reverb.c, save.c, synthesizer.c, sprite.c:
  `#line 63 "build/lib/libultra/src/libaudio/env.stripped.c"`): gas's file
  slot 1 must keep one name. Moving such a file means respelling it.
- **`make verify` does not read `asm/` any more** (2026-12-10): the link is
  `linker_scripts/rom.ld` over tracked source. A `glover.yaml` change only
  changes what `make split` disassembles; mirror it in the layout and run
  `make split && make layout-check`. (Before that change: a failed
  `make split` could still produce a green `make verify`, because verify
  reused stale artifacts; what follows is from then.) It cuts the other way too: `main`
  at `d441829` was found with an `asm/` missing
  `code_8014A5C0/func_8014B8F8.s`, so `make verify` failed on a commit that is
  in fact byte-exact. **Before believing a red verify, re-split from scratch.**
  The commit verified clean immediately afterwards.
- **`git` does not always name every file it left conflict markers in.** After
  a merge, grep every tracked file for markers rather than trusting
  `git status`.
- **`try_match.sh` assembles but never links.** It now reports undefined
  symbols, but a construct can still relocate to the right address for the
  wrong reason — the successful link is the evidence, not the harness score.
- **Agents that read `asm/` generate their own split, and pass `PYTHON`
  absolutely** ("Dispatching an agent", "Do not re-split the shared tree").
- **Making a function C can cost its object a few bytes of `.rodata`, which
  shifts the whole ROM.** A run's trailing alignment pad may be bytes that
  `cc1` + `fixup_asm.py` do not reproduce — run 34's is `4F000000 00000000` in
  the ROM and only the first word is emitted. Because the main segment is laid
  out `.rodata` → `.text` → `.data`, a 4-byte rodata deficit moves `.text`
  too and every later symbol with it.
- **splat accepts a wrong-but-plausible segment address silently, and drops a
  function's `.s`.** A `c` segment written as `0x04D760` instead of `0x04F760`
  (vram `0x8014C760`, i.e. inside another function) produced no error and no
  warning — it simply emitted no `.s` for one function, which then failed to
  build. With no pragma left this bites only the development disassembly
  (`asm/`), but `make layout-check` will not catch it: after any segment
  change, check that `asm/` has the `.s` of every function you need.
- **When the ROM has shifted, `tools/diff_func.py` reports nonsense.** It
  showed 127/127 words differing for a function that is actually 103/127,
  because every address moved. Diagnose a shift with `cmp` against the
  baserom first, then go back to `diff_func`.
- **A 4-byte-aligned double means the *assembler* pooled a literal**, because
  cc1 always 8-aligns its own. Three mislabelled constants have been found this
  way (`D_801060DC`, `D_8010659C`, `D_801065CC`/`D_801065D4`). Expect more.

## Method that works

To find a translation unit: map the rodata symbols each function references,
then grow the function set until nothing outside it references anything inside
its rodata range. This converges in one or two rounds.

It does **not** always settle the boundary — twice it was underdetermined. The
tiebreakers, in order of reliability:
1. **Optimisation level.** An `$fp` frame with args spilled to stack is `-O0`;
   values held in `$s0-$s7`/`$f20+` across calls with no `$fp` is `-O2`. A
   different optimisation level cannot be the same object. This ROM genuinely
   contains both, in adjacent files — verify, never infer from a neighbour.
2. **`$Revision:` rcsid pairs.** Almost every source file has two
   unreferenced `$Revision:` strings (a 0x24-byte pair, 16-aligned) at the
   head of its own `.rodata` run; the 12 bytes in front are linker debris
   (fifth ruling). Not every object has one (`crc.c`; "Object boundaries").
3. **A string referenced at the same address by two functions.** One literal
   means one copy per object, so both functions are in one TU.

`tools/MATCHING_GUIDE.md` has the codegen idioms. Read it before writing any C.

---

# The workflow

Work is done by subagents that each own a git branch in an isolated worktree.
The driving session dispatches, relays between them, merges, and verifies. This
is what the `feat/*` branches and `.claude/worktrees/` are.

## Repo layout

Tracked: `lib/` (the libraries, each its own build: notes/LIBRARIES.md),
`src/` (C and assembly source: `src/game/`, the ROM's own `.s`; README.md,
"The source tree"), `include/`, `tools/` (the Python and shell tooling
only), `Makefile`, `glover.yaml`, `linker_scripts/rom.ld` (the layout: the
link), `linker_scripts/hardcoded_syms.txt`, `linker_scripts/symbol_addrs.txt`,
`shell.nix`, and the documents: `README.md`, this file, `docs/`, `notes/`
(`notes/README.md` says what belongs there).

Gitignored, and must stay that way: `baserom.z64` (the user's own dumped
cartridge), `asm/` `assets/` `linker_scripts/undefined_*_auto.txt` (all
generated by `make split`, none read by the build; splat's linker script goes
to `build/splat/`), `assets_dump/` (the extracted asset files the asset
region is built from; copyrighted content, NEVER commit any of it),
`boot_dump/` (the extracted CIC-6102 IPL3; Nintendo's, NEVER commit it),
`build/`, the vendored period toolchains under `tools/` (~62 MB of
binaries), and `.claude/` (agent worktrees — they are checkouts of this same
repo, not content belonging to it).

### The asset region (ROM 0xF6680 to the end)

Built from files since 2026-12-10, not cut from the ROM (README.md, "The asset
region is built from files"). The layout's last segment, `.assets`, places
`build/assets.o` (in `glover.yaml` it is an `o` segment, for which splat
writes nothing). The Makefile extracts `assets_dump/` with
`tools/gloverassets` when its `manifest.json` is missing (the first `make` of
a clean tree, or `make split`), packs it on every make
into `build/assets.bin` + `build/assets_syms.ld`, and runs
`gloverassets checksum` on the ROM after objcopy. Things to know:

- **Every `D_B0xxxxxx` comes from the pack.** `tools/asset_syms.py` fails
  the link if `hardcoded_syms.txt` or the layout assigns one of the pack's
  names or a number inside the region. So a new asset address
  must be a name the pack defines (a file start, or a records block's end),
  or an alias of one in `hardcoded_syms.txt` (as `_B04D58A0SegmentRomEnd =
  D_B04DA9A0;`), never a number.
- **The region must start at ROM 0xF6680** (`catalog.REGION_START`); an
  `ASSERT` in `build/assets_check.ld` stops the link otherwise. Code
  that grows the main segment hits this, by design.
- **A worktree extracts its own `assets_dump/`** (about 15 s, 40 s with the
  views); do not symlink the primary's. `make distclean` leaves it alone,
  because it may hold edits. For the from-scratch check, `rm -rf assets_dump`
  too.
- `notes/assets_build/shift_test.sh` is the shift test: 282 of 282 references
  follow their files, and no reference to the region exists as a raw number
  (results beside it).

## Dispatching an agent

Use the Agent tool with `isolation: "worktree"`. Each agent gets its own
checkout and cannot disturb the others. The brief must contain:

1. **Setup.** The worktree is missing everything gitignored, so:

   ```
   ln -sfn "$PRIMARY/baserom.z64" baserom.z64
   ln -sfn "$PRIMARY/tools/sn272/n64_sn272_0001" tools/sn272/n64_sn272_0001
   ln -sfn "$PRIMARY/tools/ido"    tools/ido      # the three IDO audio objects
   ln -sfn "$PRIMARY/tools/bin"    tools/bin      # wibo (else the wrapper uses Wine)
   ls -lL baserom.z64 tools/sn272/n64_sn272_0001/cc1n64.exe tools/ido/cc tools/bin/wibo   # ALL must resolve -- see below
   nix-shell "$PRIMARY/shell.nix" --run \
       "make PYTHON=$VENV/bin/python verify"
   # only for agents that read the disassembly (asm/, rename.py, diff_func):
   nix-shell "$PRIMARY/shell.nix" --run \
       "make PYTHON=$VENV/bin/python split"
   ```

   The first `make` extracts the worktree's own `assets_dump/` and
   `boot_dump/`. **Tell the agent to verify the symlinks.** `make split`
   succeeds without the SN compiler, so a missing toolchain link does not
   surface until the first `try_match`, by which point the agent is debugging
   the wrong thing. This has happened.

   with `PRIMARY` set to the primary checkout and `VENV` to the venv it
   builds with (its `.venv/`, or the one beside it). `shell.nix` is tracked —
   leave it alone. **Every agent generates its own split.** Symlinking the
   shared `asm/` means the first agent to re-split destroys it under all the
   others; generating locally also caught a reproducibility bug that a shared
   stale tree had been hiding.

2. **The absolute `PYTHON`.** The Makefile default is a venv in the checkout
   (`.venv/`) or beside it (`../.venv/bin/python`), and inside a worktree
   neither is the shared one. Pass it explicitly.

3. **`git add` prohibitions.** Commits contain only the tracked kinds of
   file under "Repo layout" below. Never `assets_dump/`, `boot_dump/`,
   `asm/`, `assets/`, `build/`, `demotest_ref/`, a ROM image, or a note that
   is ROM disassembly, decompiler output or extracted bytes (short excerpts
   quoted in a discussion are fine): those had to be purged from the history
   before publication (`notes/history/PURGE.md`). No scratch files at the top
   of the tree either; scratch goes to `/tmp`.

4. **Both rules from the contract above**, stated in full. Agents have reached
   byte-exact output by disallowed means more than once; they stop when told
   plainly that such a result will be rejected at merge and the work wasted.

5. **Everything already known about their targets** — prior best scores, what
   was ruled out, which obstacle each is blocked on. Four separate agents
   independently rediscovered the same codegen facts before those went into
   `MATCHING_GUIDE.md`; that was expensive.

6. **"Commit whatever is byte-exact before you stop."** Agents killed mid-run
   lose everything uncommitted. Two near-complete functions were lost this way.

Agents may spawn their own subagents; that works well, one per function.

## Do not re-split the shared tree while agents are live

The driver's own merge routine -- `rm -rf asm build`, re-split, `make verify`
-- regenerates `asm/` in the primary checkout. An agent worktree that
SYMLINKS the primary's `asm/` instead of carrying its own then has the rug
pulled out mid-run, and the failure does not look like a shared-state
problem: it presents as a duplicate-symbol link error, a pragma whose `.s` has
vanished, or an unaccountable byte mismatch. One agent lost time this way and
saw `pad_801802D8.s.o` start colliding with `sched.c.o`, purely
because the regenerated `asm/` came from a yaml newer than its worktree held.

So:

- **Each agent makes its own split inside its own worktree** and verifies from
  that. Say so in the dispatch. The Makefile's default `PYTHON` (`.venv/` or `../.venv/`)
  is relative to the checkout and must be overridden in a worktree.
- **An agent that edits `glover.yaml` must keep its splits local**, because its
  re-splits break the others the same way.
- The driver should batch merges rather than re-splitting once per branch, and
  when several branches are queued, merge them all and verify once.

This cost real agent time and was entirely self-inflicted.

## Merging

Never fast-forward blindly. The procedure, in order:

```
git merge --no-commit --no-ff <branch>
git status --short | grep -E '^(UU|AA)'          # git's own report
git ls-files | xargs grep -l '^<<<<<<< \|^>>>>>>> '   # and verify it
```

The second check is not redundant: git has left conflict markers in a file it
did not name in its summary, which then broke a `make split` while `make
verify` still reported OK from stale artifacts.

Then resolve, and verify:

```
rm -rf build
nix-shell shell.nix --run 'make verify && make objcheck'
nix-shell shell.nix --run 'make symcheck REF=<the glover.elf of the last verified main>'
# anything touching glover.yaml or the layout, additionally:
../.venv/bin/python -c "import yaml; yaml.safe_load(open('glover.yaml'))"
rm -rf asm assets linker_scripts/undefined_*_auto.txt
nix-shell shell.nix --run 'make split'          # CHECK THE EXIT STATUS
nix-shell shell.nix --run 'make layout-check'
```

(`make verify` extracts `assets_dump/` and `boot_dump/` first if they are
missing; add them to the `rm -rf` for a fully fresh check. The fully fresh
check is a clone: `git clone`, link `baserom.z64` and the two toolchains,
`make verify` -- no split. README.md, "Building".)

## Conflicts, in practice

Nearly every conflict has been **additive**: two branches appending extern
declarations or typedefs at the same anchor. Keep both sides and drop
duplicate declarations (check they agree first — twice they differed only in a
parameter name, which is compatible).

Two that are not additive and need judgement:

- **A branch that forked before a function landed will re-pragma it.** If HEAD
  defines a function the branch still has as `#pragma GLOBAL_ASM`, HEAD wins.
- **Two branches fixing the same bug differently.** Take one, drop the other
  entirely — do not keep both. This happened with the 8-byte `_imp_??_` blob
  (one added a segment, one moved the next segment's start) and with the
  FP-multiply hazard rule.

After a type rename during integration, check that sibling typedefs were
updated too: `integrate.py` renames a colliding type but a struct captured
earlier can still point at the original, which compiles fine when the two
happen to share the fields in use and silently picks the wrong layout when
they do not.

## Branch hygiene

After merging, release the worktree and delete the branch:

```
git worktree remove --force .claude/worktrees/agent-<id>
git worktree prune
git branch -d feat/<name>            # -D for a branch with no commits
```

The `worktree-agent-*` branches are artifacts of the isolation mechanism and
can be deleted freely. Keep a branch only if it holds work deliberately not
merged. None does at present (2026-12-12).
