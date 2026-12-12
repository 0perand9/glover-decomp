# Handoff — Glover (USA) matching decompilation

State as of 2026-12-10 (the structural refactor: "The tree after the structural refactor" below; the libraries as separate builds: "The libraries, each its own build"). Written for whoever picks this up next.

**Read "Where it stands" and "Do these next" first: both were rewritten on
2026-12-07.** The rest of this file is the accumulated method and its traps,
and stays true, but any COUNT further down (functions left, pragmas, coverage)
is from the round it was written in and is stale.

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
     act as a cse barrier. Preserved on `feat/parser-nearmiss` (`3701637`) if
     that judgement is ever reversed.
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
   - **`func_8014D3AC` is the vindication case.** Its 73/73 was rejected for
     the scalar-as-array trick; it was later matched 73/73 with the plain
     scalar. Holding the line cost one function's delay and bought a correct
     one.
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

## The tree after the structural refactor (2026-12-10, feat/refactor-structure)

The owner asked for the code to "look more like production code in the
files and everything". Step 1 of that is done, every commit byte-identical
(verify, objcheck under re-keyed object paths, symcheck 0 moved/0 missing,
layout-check, var.py check). `notes/REFACTOR_PLAN.md` has the plan and the
measurements; what changed:

- **File names.** Every game file is named after what it does:
  `src/game/actor.c`, `camera.c`, `platform.c`, ... (54 files, the
  text-less data objects included); the three IDO-compiled audio objects are
  `src/audio/` (sequencer.c, audiomgr.c, synth.c); SN's PC file-server client
  is `src/sn/libsn.c`; `src/copy.c` was libaudio's `copy.c` (alCopy) and is
  `src/libaudio/copy.c`. The ROM names no game source file (searched: only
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
  below the block. **`var.py check` now reads each object's .bss and checks
  the preprocessed first-declaration order**; before, it only saw `D_` names
  (118 of 291 globals after the naming pass).
- **platCarry is in no header**, deliberately: its call in actor.c, above its
  definition in the same file, is byte-exact only unprototyped (u8 argument).
  Of the 14 unprototyped calls in the game's C, that is the only one the ROM
  needs (each measured with a prototype).
- **`make verify` runs `make layout-check`** (owner, 2026-12-10). See "The
  layout" below.

## The libraries, each its own build (2026-12-10, feat/libsplit)

The owner: "separate libultra into a new build that then gets imported by the
main glover project. do for all projects like this so it builds more like
real software." Done, every commit byte-identical (verify with layout-check,
objcheck under re-keyed paths, symcheck 0 moved/0 missing, var.py check,
demotest). **Read `notes/LIBRARIES.md`**: the evidence for the grouping, the
layout, how the link names members, and the owner's rulings on what the first
pass left (all done: memmap.c is libsn's, parameters.s defines the boot
globals, the five #line switch-backs and the old comment paths follow).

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

## Names (2026-12-10, feat/names-core)

The understanding pass has started. Read **notes/CALL_TREE.md** (the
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

## Behaviour tests (2026-12-10, feat/demo-harness)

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

## Where it stands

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

### The SDK libraries — complete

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

## The boundary oracles — read `notes/TU_MAP.md` before carving anything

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

**Two more oracles, one of them free:**

- **Object starts are 16-byte aligned** — 16 for 16 across every
  record-confirmed boundary. An unaligned address cannot be an object start,
  which condemns `0x8014FE88` and `0x8015B524` as TU heads for nothing.
- **A record's presence is positive evidence; its absence is not evidence
  against.** About a third of boundaries have no record, including
  `screen.c`'s own lower seam. Also: records are **not** all ASCII
  (`C4000301`, `14000000 03000000 0A000000`, `00001700`) — scan for the shape,
  and reject candidates whose first word is a prologue (`27BD FFxx`), which is
  the dominant false positive.

**The run-head rule, corrected.** The stamp table lists the `$Revision:` pair,
which is *not* the head — every file's `.rodata` opens with a 12-byte build
stamp, then the 0x24-byte pair, then literals:

```
section = [pair - 0xC, next_pair - 0xC)        first literal = pair + 0x24
```

`[pair, next_pair)` gives the right size but misattributes 12 bytes at each
end. Carved subsegments do **not** need to be consistent about this and the
three conventions in the tree all verify; where it bites is
`migrate_rodata_to_functions`, which can never place the unreferenced
stamp/pair, and `.align 3` resolution — `pair − 0xC` and `pair + 0x24` are
always 4 mod 8 while the pair itself is always 16-aligned. Do not re-cut the
existing files; the churn buys nothing.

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
   then `make verify` and `make symcheck`.

A file the layout does not name is not linked and its sections are discarded
(`/DISCARD/`), exactly as with splat's script; the debris and bss checks catch
a piece left behind, `verify` the rest.

## Carving a TU: the traps, all already paid for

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
  whatever `.rodata` you last declared **first**. Fix: run the subsegment to
  the next 16-byte boundary and carry the trailing bytes as an unreferenced
  `GLOBAL_ASM` blob with `align:4 force_not_migration:True`, as
  `io/sirawwrite.c` and `io/epirawread.c` both do.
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
- **Verify the optimisation level for the TU itself.** This ROM contains both
  `-O0` and `-O2` files in adjacent objects and inferring from a neighbour has
  been wrong twice. Beware false positives: `sra $fp,$v0,1` is an ordinary
  callee-saved use, not an `$fp` frame.

## Read the compiler dumps instead of guessing

`cc1 -da` writes a dump per pass. `.lreg`/`.greg` give every pseudo as
`used R times across L insns`, the exact input to the allocator's
`floor_log2(R) * R * size / L` priority. `.loop` is loop.c's whole biv/giv
decision trace. `.rtl`/`.flow`/`.sched` give generation order either side of
scheduling. **Five functions were closed this way after blind spelling
searches had failed, one of them after 38 attempts.** This is the most
valuable section of `tools/MATCHING_GUIDE.md`; read it before writing C.

## The `main` blob is carved — read `notes/MAIN_CARVE.md`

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

## Do these next, in this order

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

## Closed questions — do not re-litigate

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
  reused stale artifacts; the history below is from then.) It cuts the other way too: `main`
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
- **Agents that read `asm/` must generate their own split** inside their
  worktree (`ln -s` `baserom.z64` and `tools/sn272`, then `make split`).
  Sharing the primary `asm/` means one agent re-splitting destroys it under
  the others. The build itself needs no split. The Makefile's `PYTHON`
  default is the venv beside the checkout (`../.venv/bin/python`, else
  `python3`), which resolves wrongly in a worktree — pass it absolutely.
- **Making a function C can cost its object a few bytes of `.rodata`, which
  shifts the whole ROM.** A run's trailing alignment pad may be bytes that
  `cc1` + `fixup_asm.py` do not reproduce — run 34's is `4F000000 00000000` in
  the ROM and only the first word is emitted. Because these segments are laid
  out data → text → data, a 4-byte rodata deficit moves `.text` too and every
  later symbol with it.
- **splat accepts a wrong-but-plausible segment address silently, and drops a
  function's `.s`.** A `c` segment written as `0x04D760` instead of `0x04F760`
  (vram `0x8014C760`, i.e. inside another function) produced no error and no
  warning — it simply emitted no `.s` for one function, which then failed to
  build. After any segment change, check that every `GLOBAL_ASM` pragma has
  its file:

  ```
  for f in $(grep -ho 'nonmatchings/[^"]*' src/*.c | sort -u); do
      [ -f "asm/$f" ] || echo "MISSING asm/$f"
  done
  ```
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
2. **`$Revision:` rcsid pairs.** Every source file emits an unreferenced
   12-byte build stamp plus two `$Revision:` strings at the head of its own
   `.rodata` run, always 16-byte aligned, `0x30` bytes before the next file's
   first literal.
3. **A string referenced at the same address by two functions.** One literal
   means one copy per object, so both functions are in one TU.

`tools/MATCHING_GUIDE.md` has the codegen idioms. Read it before writing any C.

## Unmerged branches

**None that hold work.** Everything from the 2026-12-07 session is on `main`.
Its branches (`feat/allc-*`, `integ/allc`, `held/allc-staged`) and their
worktrees under `.claude/worktrees/` are fully merged and can be deleted; so
can `feat/tu-801B4010`, which has no commit of its own. `feat/reconcile` is
BEHIND `main` with nothing ahead.

Near-misses live in `notes/history/nearmiss/` on `main`. Most of what is there now is
historical: a file for a function that has landed is kept only where its
measurements say something the site comment does not.

---

# The workflow

Work is done by subagents that each own a git branch in an isolated worktree.
The driving session dispatches, relays between them, merges, and verifies. This
is what the `feat/*` branches and `.claude/worktrees/` are.

## Repo layout

Tracked: `lib/` (the libraries, each its own build: notes/LIBRARIES.md), `src/` (C and assembly source: `src/game/`, the ROM's own `.s`,
README.md, "The source tree"), `include/`, `tools/` (the
Python and shell tooling only), `Makefile`, `glover.yaml`, `linker_scripts/rom.ld`
(the layout: the link), `linker_scripts/hardcoded_syms.txt`,
`linker_scripts/symbol_addrs.txt`, `shell.nix`.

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
   ln -sfn "$PRIMARY/tools/sn272"  tools/sn272
   ln -sfn "$PRIMARY/tools/ido"    tools/ido      # the three IDO audio objects
   ls -l baserom.z64 tools/sn272 tools/ido   # ALL must resolve -- see below
   nix-shell "$PRIMARY/shell.nix" --run \
       'make PYTHON=/path/to/venv/bin/python verify'
   # only for agents that read the disassembly (asm/, rename.py, diff_func):
   nix-shell "$PRIMARY/shell.nix" --run \
       'make PYTHON=/path/to/venv/bin/python split'
   ```

   The first `make` extracts the worktree's own `assets_dump/` and
   `boot_dump/`. **Tell the agent to verify the symlinks.** `make split`
   succeeds without `tools/sn272`, so a missing toolchain link does not
   surface until the first `try_match`, by which point the agent is debugging
   the wrong thing. This has happened.

   with `PRIMARY=/path/to/glover`. `shell.nix` is tracked —
   leave it alone. **Every agent generates its own split.** Symlinking the
   shared `asm/` means the first agent to re-split destroys it under all the
   others; generating locally also caught a reproducibility bug that a shared
   stale tree had been hiding.

2. **The absolute `PYTHON`.** The Makefile default is the venv beside the
   checkout (`../.venv/bin/python`), which resolves to the wrong place inside
   a worktree. Pass it explicitly.

3. **`git add` prohibitions.** Commits contain only `src/**` source,
   `glover.yaml`, `Makefile`, `linker_scripts/rom.ld`,
   `linker_scripts/hardcoded_syms.txt`, `linker_scripts/symbol_addrs.txt`.
   Never `assets_dump/`, `boot_dump/`, `asm/`, `build/`.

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
  that. Say so in the dispatch. `PYTHON=../.venv/bin/python` in the Makefile
  is relative to the PRIMARY checkout and must be overridden in a worktree.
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
merged — currently `feat/parser-nearmiss`, for the rejected `func_80184FC0`.
