# Refactor step 1: file names and per-module headers (plan, and how it went)

Owner's instruction: "start a refactor of the code so it looks more like
production code in the files and everything". Step 1 is structural: every
game source file gets a real name, and the three catch-all headers
(include/structs.h, functions.h, variables.h) become one header per module.
Every commit keeps the ROM byte-identical, and objcheck proves it per object.

## Executed (2026-12-10, part B)

Seven commits on feat/refactor-structure, each from a clean build (a clean
split where the yaml changed) with: make verify byte-identical, objcheck
185/185 (object paths re-keyed in step 2, every digest unchanged), symcheck
against the previous step's ELF 0 moved / 0 missing / 0 new, layout-check
same order in all four lists, var.py check (28 files "all", 12 "none"; main
had moved three files to "all" since part A's count of 25/15).

1. tools read the game's files from files.tsv (tools/refactor/files.py); var.py
   check rewritten. 2. the 59 renames. 3. comments and documents. 4. module
   headers + umbrellas. 5. per-file includes. 6. umbrellas deleted, reconcile
   tools routed (tools/refactor/headers.py), include/README.md. 7. HANDOFF.md,
   README.md, and `make verify` runs `make layout-check` (owner's addition).

Where the execution differs from the plan below, and why:

- **include/types.h with forward typedefs.** The plan had pointer-only
  references written `struct Tag *`. But a prototype names `Plat *`, not
  `struct Plat *`, so actor.h would need platform.h while platform.h embeds
  Actor: a cycle. Every record's typedef is in types.h and its definition is
  now `struct Tag { ... };`. Byte-neutral on every object (a first typedef of
  a fresh struct type sets its name the same way in either spelling; the
  float/f32 case differs because `float` already had a name).
- **A file includes the headers of every record reachable through pointers**
  from the records it names, not just the headers whose names it uses:
  anim.c's `actor->model->anim` needs draw.h though it never says ActSkel.
  Files include 14 to 48 headers. Narrowing that needs to know which members
  a file dereferences; not attempted.
- **game.c includes its own header below its .bss block too** (eight
  statics; its globals are in no header, but the header holds its
  prototypes, which used to come in at the old functions.h line).
- **var.py check's order test compares with the file's DEFINITION order**,
  read from the preprocessed text. The first version compared with the built
  object's order, which follows whatever the build just declared first, so a
  swapped header passed: caught by the negative test (two of camera.c's
  externs swapped), fixed, and both halves of the check fire on it now.
- The transitional umbrellas brought levplat.c's and levelcode.c's externs in
  ahead of their .bss blocks (the order check reported both), so those two
  files got their per-file includes in step 4 already; sched.c needed the
  SDK headers structs.h used to bring in, so the umbrella kept them.
- 14 unprototyped calls before and after (cc1 -Wimplicit over every .i): the
  same 14.

## Part A

Part A (this note) changes no source. Everything below marked MEASURED was
measured on a scratch copy of the tree at 2920284 (/tmp, not committed).
Helpers committed with this note: `tools/refactor/files.tsv` (the rename
table, with the evidence for each name) and `tools/refactor/hparse.py` (splits
a header into items, each declaration with its comment block attached; the
items concatenate back to the header byte for byte).

## 0. Corrections to the brief, found by measurement

- **"save.c" is not a game file.** The string at ROM 0xD614 is
  libaudio's: `src/libaudio/save.c` (alSavePull) passes ("EX", "save.c", 34) to
  `__assert`, and that file is already in the tree under that name. No game
  object references it. The EEPROM layer (code_80132940) is therefore named
  from its functions, `savegame.c`, not `save.c`: a second `save.c` would make
  the map, objcheck, callgraph and progress output ambiguous by basename.
- **The ROM names no game source file.** Searched: every string in the main
  segment (5,370), the `.data` region, the SN debris (`_imp_??_`, `INK 4.20`,
  STL fragments such as `char_traits`, `allocator`), `%s.c`-style patterns,
  profiler labels ("CONTROL", "GRAPHICS", "MUSIC", "RSP", "RDP", "NEAR",
  "Main") and stopDrawing labels ("main", "domenu", "loadlevel", ...). The
  eleven file-name strings are all SDK objects that assert (env.c, reverb.c,
  save.c, synthesizer.c, sprite.c, sprawdma.c, sirawread.c, sirawwrite.c,
  sirawdma.c, pirawread.c, epirawread.c). The labels name FUNCTIONS. So every
  game name below is ours, chosen from what the file does; files.tsv records
  the evidence per file, and none of them claims to be original.
- **`src/copy.c` is libaudio's `copy.c`.** Its one function is the SDK's
  `alCopy(void *src, void *dest, s32 len)` (byte loop with post-increment
  pointers and a separate counter, the reference's exact shape), and it sits
  inside libaudio's run between heapalloc.c and synthesizer.c. It moves to
  `src/libaudio/copy.c`. (Renaming func_801CB2D0 to alCopy is a naming
  commit for the core+audio owner, not part of this step.)
- **func_8011A6EC's unprototyped call no longer exists** (resolved
  2026-12-09). MEASURED instead: the game's C makes 14 calls to functions with
  no prototype in scope (cc1 -Wimplicit over every game .i):
  game.c: levelDoneAnySlot, levelIsStage, pclBurst, pclInit, sfxApplyVolume;
  collide.c: sprintf; actor.c: platCarry; nmetype.c: func_801A28AC, pclBurst;
  shadow.c: nmeRingPush, texLoad; bullet.c: bulletFlash; ball.c:
  func_801B760C; water.c: waterTestActor. Giving each its definition's
  prototype, one file at a time: **only one is load-bearing, platCarry in
  code_8015C350 (actor.c)**: func_8015D020 (actorUpdate) changes. platCarry's
  seventh parameter is `u8`; without a prototype the caller passes the int
  unnarrowed. platCarry is defined later in the same file, so **actor.h must
  not declare platCarry** (actor.c includes actor.h at the top), and no header
  actor.c includes may. Its other callers keep a local declaration. The rest
  are neutral, but this step adds no prototype anywhere (pclBurst's callers
  disagree on its third parameter's type; settling that is a naming-pass job).
- **`var.py check` no longer checks most of what it guards.** It finds a
  file's `.bss` globals with a regex that only accepts names starting `D_`
  (var.py, bss_definitions). After the naming pass that is 118 of the 291
  `.bss` globals of the 40 COMM_IN_ORDER objects (measured with nm). The rule
  itself still holds today (MEASURED: every defining object is all-or-none in
  variables.h, in object order), but only objcheck catches a violation. Part B
  fixes the check first (section 2.4).
- **`float` vs `f32`.** The only `float`-spelled global is `D_801EC7F8`,
  defined in code_80139D70 (main.c) and declared nowhere else. The split moves
  declaration TEXT verbatim, so a spelling cannot change. MEASURED: 30 globals
  and 6 prototypes are declared both in a header and again locally in a game
  file; all agree with the header except six array bounds (`gPads[]` against
  `gPads[5]` and similar, compatible). Their relative order (header, then the
  local one) is preserved because each new header is included where the old
  one was.

## 1. File names

### 1.1 The table

One original source file each; contents and boundaries do not change. Names
are lowercase and short, after the SDK's style. Evidence per row in
`tools/refactor/files.tsv`.

| old | new | | old | new |
|---|---|---|---|---|
| code_8010C920 | src/sn/libsn.c | | code_8015C350 | src/game/actor.c |
| code_8010E0D0 | src/game/menu.c | | code_80162BE0 | src/game/camera.c |
| code_80110520 | src/game/slotsel.c | | code_80165340 | src/game/player.c |
| code_80112830 | src/game/title.c | | code_801779C0 | src/game/sound.c |
| code_80114740 | src/game/records.c | | code_80179810 | src/game/platform.c |
| code_80117020 | src/game/options.c | | code_8017F25C | src/game/sched.c |
| code_80118B70 | src/game/namescr.c | | code_801802E0 | src/game/prof.c |
| code_8011AB30 | src/game/levplat.c | | code_80180A80 | src/game/debug.c |
| code_8011C7F0 | src/game/game.c | | code_80182090 | src/game/landload.c |
| code_8012ACC0 | src/game/cameo.c | | code_80188F90 | src/game/light.c |
| code_8012C2B0 | src/game/lzss.c | | code_8018A9D0 | src/game/wind.c |
| code_8012C5E0 | src/game/levelcode.c | | code_8018B310 | src/game/collect.c |
| code_801326F0 | src/game/audioinit.c | | code_8018E380 | src/game/spike.c |
| code_80132940 | src/game/savegame.c | | code_8018E660 | src/game/puzzle.c |
| code_80133900 | src/game/anim.c | | code_80191120 | src/game/nme.c |
| code_80133E60 | src/game/input.c | | code_80197360 | src/game/nmeai.c |
| code_80139C40 | src/game/crc.c | | code_8019A990 | src/game/nmetype.c |
| code_80139D70 | src/game/main.c | | code_801A6820 | src/game/shadow.c |
| code_8013FBC0 | src/game/jalloc.c | | code_801A8E30 | src/game/bullet.c |
| code_801425D0 | src/game/draw.c | | code_801AE510 | src/game/ball.c |
| code_80145680 | src/game/text.c | | code_801B4010 | src/game/water.c |
| code_80147000 | src/game/maths.c | | code_801B6370 | src/game/particle.c |
| code_8014A5C0 | src/game/screen.c | | code_801B7B40 | src/game/worldobj.c |
| code_8014F400 | src/game/texbank.c | | code_801BB710 | src/game/cheat.c |
| code_80150110 | src/game/objbank.c | | code_801BF800 | src/audio/sequencer.c |
| code_80155B90 | src/game/collide.c | | code_801C2C10 | src/audio/audiomgr.c |
| | | | code_801C3710 | src/audio/synth.c |
| code_801D41D0 | src/game/acostab.c | | code_801E7760 | src/game/sfxdata.c |
| code_801DDE20 | src/game/atantab.c | | code_801EAB30 | src/game/messages.c |
| code_801E5840 | src/game/memmap.c | | copy | src/libaudio/copy.c |

No basename repeats anywhere in src/ (checked).

### 1.2 Directory layout, and why not flat

```
src/game/       the game's own code (cc1, SN's assembler): 54 .c, data objects included
src/audio/      the three IDO-compiled audio objects
src/sn/         SN Systems: libsn.c (the PC file-server client), exception.s, linker_debris.s
src/libultra/ src/libaudio/ src/sp/ src/libgcc/ src/rsp/     unchanged (+ libaudio/copy.c)
src/header.s src/entry.s src/bss_unowned.s                    unchanged
```

Directories by origin, which is how src/ is already organised (libultra,
libaudio, sp, libgcc, rsp and sn are each "who wrote it, with what"):

- **src/game/** replaces the `code_*` pattern. Today tools find the game's
  files by globbing `src/code_*.c` (owners.py, rename.py, inventory.py,
  classes.py, unify.py, proto.py); once the names are words, a directory is
  the only thing that can say "this is game code". Flat src/ would leave the
  game's 54 files mixed with header.s/entry.s/bss_unowned.s and the
  directories, and every tool would need the full list.
- **src/audio/** for the IDO trio: a different compiler means a separately
  built body of code (HANDOFF ruling of 2026-12-09); the directory states
  that and nothing more. include/audiomgr.h already names the manager.
- **src/sn/libsn.c**: the file is SN Systems' library code (its own comment
  says so), compiled with cc1 like the game. It builds by the generic C rule
  to build/src/sn/libsn.c.o (so progress.py still counts it as C); the
  Makefile's `build/sn/%.o: src/sn/%.s` rule only matches `.s`.
- Data-only objects stay in src/game/: they are game objects with places in
  the game's link (memmap.c carries run 1's `$Revision` pair).

### 1.3 Every place a file name appears

Counted with `git ls-files | xargs grep -E 'code_[0-9A-F]{8}|copy\.c'`: 7,688
occurrences in 279 tracked files.

Build (must change, or the build breaks):

| file | what | how |
|---|---|---|
| linker_scripts/rom.ld | 224: `build/src/code_X.c.o(...)` in four lists, plus comments | path rewrite |
| Makefile | 269: per-TU `CC1FLAGS`, `ASFLAGS_C`, `COMM_IN_ORDER`, `FIXUPFLAGS` lines, `IDO_TUS`, comments | path rewrite; plus **`-Isrc` in `IDO_CFLAGS`** (below) |
| glover.yaml | 410: `c` / `.rodata` / `.data` segment names (155), `.bss` dict `name:`, comments | `code_X` -> `game/x`, `copy` -> `libaudio/copy`; asm/nonmatchings dirs follow (there are no game pragmas left, so none exist today) |
| notes/reconcile/objcheck.baseline | 59 object keys | re-key; values must not change (2.3) |

MEASURED on five trial renames covering every kind (crc.c and spike.c in
src/game/, one COMM_IN_ORDER; libsn.c in src/sn/; copy.c in src/libaudio/;
synth.c in src/audio/ via IDO): clean split exit 0, `make layout-check` same
order in all four lists, `make verify` byte-identical, `make symcheck` 3,396
names at the same address, 0 moved, 0 missing, 0 new (no symbol carries a
file name), and each moved object's objcheck digest equal to its old key's.
Two things the trial found:

- **IDO include path.** The three IDO files include
  `"libaudio/synthInternals.h"`, which resolved only because the source sat in
  src/. From src/audio/ the IDO build fails (`Error 55`). Adding `-Isrc` to
  `IDO_CFLAGS` fixes it, byte-identical (the flag only adds a search path).
  The alternative, `"../libaudio/synthInternals.h"` in the source, is uglier.
- **Stale objects.** objcheck globs build/src/**; the old objects stay there
  and hide a `MISSING`. Every step runs from `rm -rf build`.

Tools that parse file names:

| tool | assumption | change |
|---|---|---|
| tools/owners.py | FILE map keyed by `code_X`; regex `(code_[0-9A-F]{8}\|copy)\.c$`; globs `src/code_*.c` | read files.tsv (new path -> subsystem); glob src/game, src/audio, src/sn/libsn.c |
| tools/rename.py | globs `src/code_*.c` (l.430); `static` rows carry `src/code_X.c` scopes (5 rows in notes/names/*.tsv) | glob as above; rewrite the 5 scopes; map an old scope through files.tsv so a branch's table still applies with `--merge` |
| tools/callgraph.py | object -> source path (l.130) | generic already; check `file NAME` lookups accept new names |
| tools/romview.py | comments only (paths derived from the map) | none |
| notes/reconcile/proto.py | `re.match(r"code_[0-9A-F]{8}\.c$")` (game-file test), CROSSREF comment regex | game-file test from files.tsv; CROSSREF accepts new names |
| notes/reconcile/classes.py, unify.py, inventory.py, blockers.py | list game files by the `code_` regex; short names by stripping `src/code_` | same helper |
| notes/reconcile/var.py, objcheck.py | `build/(src/\S+\.c)\.o: COMM_IN_ORDER` (generic) | none for names; var.py check rewritten (2.4) |
| tools/progress.py, verify.py, layout_check.py, symcheck.py, link_fill.py | generic | none (verified by the trial) |
| tools/fixup_asm.py, tools/gloverassets | comments only | comment rewrite |

One shared helper, `tools/refactor/files.py` (reads files.tsv: old stem,
new path, subsystem), replaces the per-tool regexes and `owners.py`'s map.

Comments and documentation. A mechanical rewrite of `code_X` tokens is safe
because no token outside the table is touched (old names that no longer exist,
code_8015B524, code_80181A40, code_8014FE88, code_8014F510, stay as written).
Rules, in this order: `build/src/code_X.c.o` -> `build/src/game/x.c.o`;
`src/code_X.c` -> `src/game/x.c`; `code_X.c` -> `x.c`; bare `code_X` -> `x.c`
in prose and `game/x` in glover.yaml segment names. Never inside a
`notes/...` path (notes/code_8010E0D0_DATA.md and the per-file notes
directories keep their names: they are history, and source comments cite
them).

- Rewritten: src/**, include/**, Makefile, rom.ld, glover.yaml,
  linker_scripts/*.txt comments, src/sn/linker_debris.s and src/bss_unowned.s
  comments ("behind code_X.c"; link_fill.py reads only the section names,
  which are addresses), tools/*.py comments, and the live documents:
  README.md, HANDOFF.md's current sections, notes/CALL_TREE.md,
  notes/NAMING.md, notes/subsystems/*.md, notes/reconcile/README.md,
  notes/names/*.tsv (comments and scopes); notes/names/OWNERS.md is
  regenerated by owners.py.
- Left as history: every other note (DATA notes, carve notes, near-misses,
  logs; 250-odd files), ws/, the patch files. A generated
  **notes/FILES.md** (old name, new name, subsystem; from files.tsv) is the
  key, linked from README.md and HANDOFF.md.

## 2. Per-module headers

### 2.1 What constrains them (measured)

| constraint | measurement | consequence |
|---|---|---|
| order of declarations of DIFFERENT symbols | All 387 prototypes in functions.h and the 222 non-.bss-rule externs in variables.h put in REVERSE order (items moved with their comments): all 180 objects identical | modules may be split and included in any order, for everything except the .bss rule |
| declarations a file does not use | Each game file compiled against copies of functions.h/variables.h pruned to the names its own text uses (2,969 kept of 45,543 file-declarations): all objects identical | a file can include only the modules it needs; dropping unused declarations is neutral |
| unprototyped calls | 14 sites; one load-bearing (platCarry in actor.c) | platCarry stays out of every header actor.c includes (section 0) |
| `.bss` first-declaration order | the 40 COMM_IN_ORDER objects: 291 globals + 14 statics; 25 files "all" in variables.h, 15 "none"; all in object order | a file's run moves as one block, in order, to its own module header; see 2.4 |
| statics interleaved in a defining file's block | levplat.c (2 statics), levelcode.c (3), both "all", both define the block ABOVE `#include "variables.h"`; game.c (8, "none"), nmetype.c (1, "none") | levplat.c and levelcode.c include their own header at the old variables.h line, after the block; nothing they include above the block may include it (2.3) |
| `float`/`f32` and other spellings | text moved verbatim; header-then-local order preserved | nothing to do beyond "verbatim" and "same include position" |
| inline definitions, alignment-bearing types | no header has an inline function; alignment comes from the type definitions (LevelBest, HiScore, DmaWord), which move whole | nothing to do |
| a typedef cannot be repeated (this cc1) | — | each type is defined in exactly one header; pointer-only references across headers use `struct Tag *` (135 of 144 typedefs are tagged; the code already writes `struct ActSkel *` etc.) |

### 2.2 The headers

One header per game source file that exports anything, same stem:
`include/<stem>.h` (include/actor.h for src/game/actor.c, include/main.h,
include/sched.h, ...). Flat include/, not beside the sources: every file
reaches them through `-Iinclude`, and a header next to src/game/x.c would be
reachable only from src/game/. No name collides with include/'s libc and SDK
headers. Each header holds, in this order: its includes; the types its module
owns; the module's prototypes (functions.h's section for that file, verbatim);
the module's globals (variables.h's entries whose definition is in that
object, verbatim, in the existing address order, so a defining file's `.bss`
run stays one run in object order).

Additionally:

- **include/common.h**: unchanged (scalars; the SDK sources include it too).
- **include/maths.h**: the value types every module uses (Vec3f, Quat, MtxF,
  Box, MtxStack, Axes4), the vector macros (VSUB, VADD, VDOT, VSCALE,
  VEC_LEN...), maths.c's prototypes and globals (the zero vector, the
  identity quaternions). The bottom layer of the game's headers.
- **include/assets.h**: the 62 `D_B0xxxxxx` asset-pack symbols variables.h
  declares today (the pack defines them; no object owns them).
- Globals no object defines yet (27 in src/bss_unowned.s, 12 from
  hardcoded_syms.txt such as D_80000300 and the heap base D_802B0D10, 1
  linker_debris `.objdata` piece) go to the header of the module that uses
  them most (OWNERS.md's owner); their position in bss_unowned.s says where
  they lie, not who owns them.
- The SDK headers structs.h includes today (PR/os_cont.h, os_thread.h,
  os_message.h, os_time.h, os_vi.h, sp.h) are included by the module headers
  that need them (input.h: os_cont.h; sched.h: os_message.h, os_thread.h;
  screen.h: sp.h; ...), no longer by everything.

Types go to their owner's header. The owner is NOT the file that mentions a
type most: that rule (computed) puts Vec3f in collide.h, MtxF in shadow.h and
Pad in game.h. It is curated in `tools/refactor/types.tsv`, seeded from
OWNERS.md's subsystem and the allocation tag (the file that `jalloc`s
"Platform" owns Plat), then checked for cycles by the generator. The main
records:

| header | types |
|---|---|
| maths.h | Vec3f Quat MtxF Box MtxStack Axes4 |
| actor.h | Actor ActorList ActBeh ActStats StatsTrig |
| collide.h | ObjPlane SurfType |
| draw.h | MdlNode MdlKey MdlMesh MdlSpr ActSkel ActCol ActShad ShadQuad Hit Uv |
| anim.h | ActAnim AnimSeg |
| sound.h | SfxSlot Song NodeP PtrBank ListR |
| texbank.h | Texture TexBank |
| screen.h | Spr SprList WidgetAnim WidgetSub WidgetDesc ScreenSpr Backdrop Prim Meter ScreenDebris |
| text.h | TextEntry |
| input.h | Pad |
| camera.h | Camera Cam |
| player.h | Player |
| ball.h | BallState |
| platform.h | Plat PlatList and the Plat* blocks (PlatOrbit ... PlatRest) Chain ObjRest |
| nme.h / nmeai.h | Nme NmeType / NmeAi Instr |
| bullet.h | Bullet BulletKind BulletList |
| particle.h | Pcl |
| light.h | Lights LightNode Ribbon |
| shadow.h | Footprint FootprintList |
| water.h | Water |
| wind.h / spike.h | Wind WindList PlatFan / SpikeList Spike |
| collect.h / landload.h | Collect CollectList Garib GaribGp GaribList GaribRing / Blur CamAction Tele |
| puzzle.h | Puzzle PuzzleList Condition CondList Action ActionList DLink |
| worldobj.h | Tip TipLine TipList VentNode VentList BuzzerNode BuzzerList BlurTrail BlurList Quake Weather |
| cameo.h | Seq SeqList SeqStep CameoInst CameoList |
| game.h | GameState Level Difficulty |
| menu.h | State MenuInput Fog |
| savegame.h / records.h | SaveSlot / HiScore LevelBest |
| objbank.h | ObjBank ObjBankEntry DmaWord Tri |

The include graph this gives, by-value embedding only (MEASURED from
structs.h: a pointer member never needs the other header):

```
common.h, PR/*.h
  maths.h
    sound.h  texbank.h  collide.h  water.h  light.h  shadow.h  nmeai.h  cameo.h ...
    actor.h                      (Actor: Vec3f, Quat)
    screen.h -> texbank.h        (Spr: WidgetAnim; Texture by pointer)
      platform.h -> actor.h sound.h          (Plat embeds Actor, SfxSlot)
      nme.h      -> actor.h sound.h nmeai.h
      bullet.h   -> actor.h sound.h screen.h
      particle.h -> actor.h screen.h
      player.h, ball.h -> actor.h sound.h
      camera.h, collect.h -> actor.h
      worldobj.h, landload.h -> screen.h (Tip, Garib embed Spr)
      puzzle.h (ActionList, CondList: its own)
```

No cycle once ownership is curated (the naive assignment had two, both from
mis-owned types). Each .c includes common.h and the headers whose
declarations it uses; the generator computes that set from the identifiers in
the file (the pruning measurement above is the same computation).

**What stays file-local, and why:**

- declarations of `platCarry`: the one load-bearing unprototyped call;
- the `.bss` of the "none" files (game.c, collide.c, sched.c, prof.c,
  landload.c, nmeai.c, nmetype.c, lzss.c, audioinit.c, slotsel.c, options.c,
  namescr.c): they stay "none" (their users keep local externs) until each is
  moved to "all" by `var.py bss` as today; not this step;
- the 30 duplicate local declarations (same text or a compatible array
  bound): left as they are, removing them is a cleanup with its own objcheck;
- types private to one file, as today;
- `ObjPlane`'s local corner variants (owner ruling; EXCEPTIONS.md);
- the IDO files keep their own includes (synthInternals.h, audiomgr.h) and
  libsn.c includes only what it uses (it includes structs.h today; measure,
  probably nothing).

### 2.3 Procedure: generated, then checked per object

1. `tools/refactor/split_headers.py` (to be written in Part B; built on
   hparse.py) reads the three headers, files.tsv, types.tsv and the symbol ->
   defining-object map from build/glover.map, and writes include/<module>.h.
   Item text is copied verbatim (comment blocks attached). It refuses: a type
   whose by-value dependency is in a header not included; an include cycle; a
   symbol in two headers; a defining file's `.bss` run split across headers or
   out of object order; platCarry in any header.
2. **Transitional umbrellas.** structs.h, functions.h and variables.h become
   lists of `#include`s of every module header. The .c files are untouched.
   Since the order of distinct declarations is measured neutral and every
   `.bss` run is contiguous and in order, this is expected to be identical;
   `make objcheck` + `make verify` + `make symcheck` + `var.py check` prove it.
   Commit.
3. **Per file**, the generator replaces `#include "structs.h"` /
   `"functions.h"` with the module headers the file uses, at that line, and
   `#include "variables.h"` with the remaining ones at ITS line (which keeps
   levplat.c's and levelcode.c's own header below their `.bss` blocks, and
   every local declaration after the header it used to follow). Batches by
   subsystem; objcheck names any object that moved. Commit per batch.
4. Delete the umbrellas once nothing includes them. Commit.

Each commit: `rm -rf build`, `make verify` (byte-identical), `make objcheck`,
`make symcheck REF=<previous ELF>` (0 moved, 0 missing), `var.py check`.

### 2.4 The .bss rule, carried over

The rule becomes: **a defining file's uninitialised globals are declared in
its own module header, all or none, as one run in definition order, and in no
other header; and the file sees that run no earlier than its block when the
block holds statics.** `var.py check` is rewritten to test what actually
matters, independent of which header: for each COMM_IN_ORDER object, read its
`.bss` list from the object (nm, address order), find the first declaration
of each name in the preprocessed `build/src/.../x.i`, and require the same
order. That catches a renamed global (today's check cannot), a header
included too early, and a run split across headers. `var.py bss FILE` writes
to FILE's module header. objcheck's "LIKELY CAUSE" message names the module
header instead of variables.h.

The other reconcile tools that write a fixed header (proto.py and protobatch.py
into functions.h; var.py into variables.h; retype.py, member.py, classes.py,
unify.py into structs.h; inventory.py, sdkproto.py, blockers.py reading them)
route by the defining file / owner via files.tsv and types.tsv. That change
lands with step 2.4 (umbrellas deleted), not before.

## 3. Order of execution

Part B, on feat/refactor-structure after merging main with core+audio, each
a separate verified commit:

1. **Tools first, names unchanged**: `tools/refactor/files.py`; owners.py,
   rename.py, proto/classes/unify/inventory/blockers use it; var.py check
   rewritten on nm + preprocessed order (it must pass on the current tree:
   25 all, 15 none). make verify, objcheck.
2. **Renames** in one commit: `git mv` all 59 files (content untouched, so
   git's rename detection is 100%), rewrite Makefile/rom.ld/glover.yaml build
   paths, `-Isrc` for IDO, re-key objcheck.baseline with a check that every
   value is unchanged (a script compares the moved object's fresh digest with
   the old key's value, then rewrites the key; no `save`). Clean split
   (`rm -rf asm assets build linker_scripts/glover.ld
   linker_scripts/undefined_*_auto.txt && make split && make verify`, existing
   assets_dump kept), layout-check, objcheck, symcheck against the pre-rename
   ELF (expected: 0 moved, 0 missing, 0 new, as in the trial), var.py check.
3. **Comment and document rewrite** (separate commit, so the rename commit is
   pure): the token rules of 1.3; notes/FILES.md generated; OWNERS.md and
   CALL_TREE.md regenerated/updated. objcheck (comments only, must be
   identical).
4. **Headers 2.3.1-2**: module headers + umbrellas.
5. **Headers 2.3.3**: per-file includes, by subsystem batches.
6. **Headers 2.3.4**: umbrellas deleted; reconcile tools routed (2.4).
7. HANDOFF.md / README.md: the new layout, the new .bss rule, the platCarry
   constraint, the IDO `-Isrc`.

**Merges with the per-subsystem agents that follow.** They start from main
after this lands and use the new names. For anything forked earlier:

- a branch editing a renamed `.c`: git follows `git mv` when content is
  identical, so a plain merge applies their edits to the new path; check
  with `git diff --stat -M`. Keep the comment rewrite (step 3) in its own
  commit so content similarity stays 100% at the rename.
- a branch adding a declaration to functions.h/variables.h/structs.h after
  step 4: the conflict is "file deleted vs modified". Resolution is
  mechanical: `split_headers.py --route NAME` names the module header from
  files.tsv/types.tsv, and the declaration goes there (`.bss` rule applies).
- a rename table (notes/names/*.tsv) from an old branch: rename.py maps a
  `src/code_X.c` scope through files.tsv, so `--merge` still applies.
- **No subsystem agent should be dispatched between step 2 and step 6**; the
  driver merges this branch in one go after step 7.

## 4. Risks

- A type moved to a header that a file no longer includes, where the file
  only used it through another header's prototype: a compile error, not a
  silent change (the generator includes by-value and prototype-parameter
  dependencies; objcheck is the backstop).
- Implicit declarations: a new header must never bring a prototype into a
  file that relied on an implicit one. 13 of 14 are measured neutral today,
  but this step keeps all 14 exactly as they are.
- `-Isrc` for IDO only. Not added to the cc1 CPPFLAGS: nothing needs it, and
  it would let an include resolve in src/ silently.
- var.py's old check passes on violations involving renamed globals; until
  step 1 lands, objcheck is the only guard.
