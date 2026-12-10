# Behaviour tests: the recorded demos replayed (2026-12-10)

`make verify` stays the authority for the matching build: the ROM is the
original byte for byte or it is not. `make demotest` is a second check, on a
different axis: the built ROM is run in a headless emulator through the
game's own recorded demos (and a few scripted runs), and every 4 VIs its
screen and its RAM are compared with references recorded from
`baserom.z64`. A byte-identical build passes trivially; what the harness is
for is any build that is *not* byte-identical -- a future "clean" build
target, an experiment, a refactor that moves code -- where it tells a
behaviour change from a harmless one and points at the first symbol whose
value went wrong.

```
make demotest-ref      # once (and after an emulator update): references from baserom.z64
make demotest          # all 46 scenarios against build/glover.z64   (~2 min 10 s, 32 cores)
make demotest-quick    # boot, demo-16, practice                     (~35 s)
python3 tools/demotest/demotest.py --help      # test --rom/--elf for any other build, trace, control, list
```

The references (`demotest_ref/`, about 12 MB of hashes) are derived from the
ROM and gitignored, like `assets_dump/`. Scratch output (run traces, the
screens of a failure) goes to `build/demotest/`. Nothing the tool writes is
committed; the tool is `tools/demotest/` and the Makefile's last block.

## The emulator: libretro mupen64plus-next, angrylion, driven from Python

| candidate (nixpkgs) | headless | frame-exact | RAM | framebuffer | input | verdict |
|---|---|---|---|---|---|---|
| **libretro.mupen64plus** (mupen64plus-next 2026-10-22) | yes, with the angrylion software RDP: no GL context at all | one `retro_run` = one VI (the core yields to the frontend from `new_vi()`) | `retro_get_memory_data(SYSTEM_RAM)` is the live 8 MB array | the VI output, software, every VI | the input callbacks | **used** |
| mupen64plus 2.6.0 (console) | its video plugins (rice, glide64mk2) need a GL window (the assets agent used Xvfb) | only through the debugger API | debugger API | screenshots through the plugin | an input plugin | more work for less |
| libretro.parallel-n64 | yes (angrylion) | yes | yes | yes | yes | older core; no reason to prefer it |
| ares-148 | a GUI application, no scripting interface | -- | -- | -- | -- | no |

`tools/demotest/retro.py` is a ~300-line libretro frontend over ctypes (no
third-party Python packages): it answers the core's environment calls, feeds
port 1 (ports 2-4 unplugged), and reads RDRAM in place (the core keeps it as
host-endian words; the harness byte-swaps a copy into console order). The
core comes from `nix-build '<nixpkgs>' -A libretro.mupen64plus` unless
`DEMOTEST_CORE` names one; it works under the venv's Python 3.13 and
nix-shell's 3.14 (the core's libco stack switch calls back into Python
safely on both).

Settings, forced and recorded with the references (`retro.OPTIONS`):

* **angrylion** RDP with **cxd4** (LLE) RSP: every pixel the game draws is
  computed in software and written to RDRAM as the console does, so the
  framebuffers in RAM are real; GLideN64 needs OpenGL and does not write
  them back exactly.
* angrylion's **"Unfiltered"** VI output and **1 thread**: the default VI
  filter's output depends on the thread count (RAM did not, the screen did:
  measured 1/2/4/8 threads, four different screen hashes); unfiltered is the
  same for every count and faster.
* the dynamic recompiler for the CPU (deterministic; ~150-300 VI/s per run).
* **the ROM database is replaced.** mupen64plus picks per-game settings by
  the ROM's MD5 from its built-in `mupen64plus.ini` ("Glover (U) [!]":
  Players=1, Eeprom 4KB; an unknown ROM gets Players=4, mempak, rumble), which
  is what the assets agent saw. The core copies that file into
  `<system dir>/Mupen64plus/` at `retro_init` and reads it back; the
  frontend writes a one-entry file there first, for the loaded ROM's MD5
  with the Glover (U) settings, and makes it read-only so the copy fails.
  The original and any rebuilt ROM therefore run under identical settings.
* no controller paks, EEPROM fresh every run (nothing is loaded from disk).

## Determinism

* Two runs of the same ROM: identical at every sample. The reference run and
  `make demotest` on the matching `build/glover.z64` are separate processes;
  over all 46 scenarios (233,043 VIs, 58,289 samples, each sample 9 RAM-class
  hashes, the screen and 24 record hashes) **not one hash differs, in any
  class, volatile ones included**. A third run, of a byte-identical rebuild
  in a scratch copy of the tree, is the same.
* Across thread counts: RAM identical, screen identical with the unfiltered
  VI (see above).
* Across ROM hashes: forced by the database file, and checked by the control
  ROM below.

## Scenarios (`tools/demotest/scenarios.py`)

Every scenario starts at power-on and runs the game's own code; the few RAM
writes are listed. A scenario is a list of steps (`wait`, `until <expr>`,
`press <buttons>`, `poke`, `play <input file>`); expressions read symbols
through the build's ELF and notes/names/*.tsv (as symcheck does), so any name
of a rename chain, older or newer than the build's, finds the symbol; the
tracked records, the VOLATILE names and the references' timing symbols
resolve the same way, and record hashes are compared under the newest name.

| scenario | what runs | writes |
|---|---|---|
| `boot` | logos, the presentation (level 0x2B, which plays **recorded demo 43** through `padReadDemo`), the title level 0x2C, "PRESS START" | none |
| `attract` | Start, the title menu left alone for its 600 idle ticks, the attract cycle starting demo 0 | none |
| `demo-10` `demo-16` `demo-20` `demo-25` `demo-30` | the five **attract demos**, each played to its end and back to the title: `titleDemoStart` -> `stNewLevel(level)` -> `loadRecord(level)` -> `padReadDemo` | `sDemoIndex` (which demo) and `sTitleIdleTimer` = 30 (instead of waiting 600 ticks) |
| `flythru` | the sixth attract entry, the fly-through | the same two |
| `rec-NN` (37 of them: every level 0..41 the attract cycle does not play) | **recorded demo NN in level NN**, by the developers' own route: the title's hidden level-select item, the level select (mode 2), `gDemoMode` 2 (what the title's debug button toggles), so `stNewLevel` loads the level's record | `gCheatsOn` bit 23 (shows the item), `sLevelSelectCursor`, `gDemoMode` = 2 |
| `practice` | PRACTICE from the title (level 9), then **a scripted input stream**, `inputs/practice.txt`: the analogue stick, jumps, the double jump, crouch, B, a pound, R -- what the demos (buttons only) do not exercise | none |

What the 44 records are (`assets_dump/rom_files/reckeys/NN.bin`, NN = the
level; the game reads them as (gModeFrames, buttons) pairs ending at -1):
10, 16, 20, 25, 30 are the attract demos; 43 the presentation; 15, 35, 39,
41 are real recordings the game never plays by itself; 31 levels share one
172-byte placeholder (frames 44..333); 42 = 43 = 41's length but not
reachable from the level select (it lists 0..41). 00 and 24 begin with the
end mark and never end (padReadDemo only ends on reaching it), and in level
26 `gModeFrames` steps over the placeholder's frame 229 between two reads,
so that record stalls; those three run 1500 VIs. Level 39's record ends in
level 40 (the ending sequence) -- the scenario follows it.

`QUICK` (`make demotest-quick`) is `boot` (record 43), `demo-16` and
`practice`.

**Custom input streams.** `inputs/*.txt`: one line per change,
`<VIs> <buttons> [<stick x> <stick y>]` (buttons `A+B`, `-` for none, or a
hex `OSContPad.button`; stick -80..80, up positive), replayed by a `("play",
"file.txt")` step. That is how new regression inputs get added: write (or
generate) a stream, add a scenario, `make demotest-ref <name>` --
`demotest.py ref NAME` records just that one.

## What is compared

At every 4th VI, in each run:

* **screen**: a hash of the VI output (what the TV shows);
* RAM, split into **classes** by the build's own `glover.map` and ELF
  (`layout.py`), each hashed:

  | class | what | |
  |---|---|---|
  | `game` | .data/.bss of the game (its objects, the unowned .bss, the variables placed as linker debris) | **behaviour** |
  | `heap` | Jalloc's heap, from `gJalloc.base/size` at run time | **behaviour** |
  | `os` | .data/.bss of libultra, libaudio, libgcc, SN, the RSP objects | volatile |
  | `timing` | clock readings and thread state: the profiler (`gProfCur/Last`), `gFrameStartCount`, every OSThread on libultra's active queue (walked at run time), message queues and their buffers (`g*Mesg*`), and what the timing scan finds (below) | volatile |
  | `stack` | the named thread stacks | volatile |
  | `gfx` | display-list frames, vertex buffers, RDP FIFO, task records, yield buffer | volatile |
  | `audio` | the audio heap, bank data, DMA buffers, and the .data/.bss of the objects that run on the audio thread's side (the sound player and its queue, the audio manager, the synthesizer globals, the effects; found through `gSndPlayer`, `gAudioMgr`, `gAudioGlobals`, ... so file renames do not matter) | volatile |
  | `fb` | the two colour buffers and the depth buffer in RDRAM (the screen is compared on its own) | volatile |
  | `other` | low memory, gaps, the unused top 4 MB | volatile |

  Code, rodata and linker debris are not sampled (`make verify`'s job).
* **24 tracked records**, hashed on their own and named in reports:
  `gGameState`, `gModeFrames`, `gMenuState`, `gDemoMode`, `sDemoIndex`,
  `gDemoCursor`, `gPads`, `gContPads`, `gRandSeed`, `gPlayer`,
  `gPlayerActor`, `gPlayerStats`, `gBall`, `gCamera`, `gCamEye`, `gNmes`,
  `gBullets`, `gPcls`, `gActors`, `gPlatList`, `gCollectList`, `gSprs`,
  `gScreenSprs`, `gJalloc` (sizes from include/structs.h; arrays are
  reported by element, `gNmes[1]+0x278`).

A scenario **fails** when the screen differs at a sample, or the behaviour
classes or a tracked record differ at a sample where both runs are
**settled**, or the runs end differently. Differences in volatile classes
alone are printed ("volatile only, from VI n") and pass.

*Settled* means the game thread (`gMainThread`) is blocked on
`gGameMesgQ`, waiting for its next frame: the RAM then holds a whole
frame's state. While it is busy -- a level loading, a frame running past the
VI -- what RAM holds at the VI depends on how far it has got, which is CPU
timing, not behaviour. About 55-60% of samples are settled (in a level the
game thread is mid-frame at the other VIs); the screen is compared at all of
them.

## Volatile regions, found by trying

A ROM with **one byte of unreferenced linker debris** in the first megabyte
flipped (and the header CRCs fixed) runs the same game -- but the IPL3 boot
code's checksum loop takes a data-dependent time, so the game boots a few
CPU cycles later and every clock reading after that differs. `demotest.py
control` builds that ROM (`build/demotest/control.z64`, from the first
`.debris` section in the map) and tests it; it must pass. The same effect
is why any change to the first megabyte (every code change) shifts timing.

What the first attempts showed, and what the classes now hold because of it:

1. Comparing all of .data/.bss at fixed VIs, the control differed from VI 4:
   libultra's timer (`timerintr.c` .bss), the profiler, thread contexts,
   message queues, `gFrameStartCount`, the stacks next to them.
2. With those volatile, the regression ROMs (a bigger timing shift) still
   differed early: a texture bank half-decompressed at the sampled VI
   (`heap block 'TexBank'`, `gLzss*`) and the audio manager's counters.
   That is the game thread mid-load -- hence the *settled* rule.
3. With the settled rule, the control still differed late in three level
   records: `D_80200168` (two of the scheduler's OSThreads, a `u8[]` in the
   unowned .bss), `gAudioGlobals`, `gPiMgrMesgQ` -- hence the OSThread walk,
   the audio objects and the message queues.

`make demotest-ref` repeats the search mechanically before recording: the
original and the control run in **lockstep** (two processes stopping together
every second VI, RDRAM through shared memory) through `boot`, `demo-10`,
`practice` and `rec-15`, and every `game` symbol with a differing word at a
settled VI becomes `timing` (`demotest_ref/volatile.json`). Today it finds
one more, `D_80201C40`: an OSMesgQueue (code_80139D70.c creates it) that
the `g*Mesg*` rule misses for want of a name. With all that, the control
passes all 46 scenarios (132 s).

## Reports

When a scenario fails, the harness re-runs the original and the test ROM in
lockstep from the last matching sample, stopping at **every VI**, and stops
at the first VI where a behaviour class or the screen differs (the exact VI,
not the sample). It prints the game's context, the first differing symbol,
every differing symbol by each build's ELF (heap words by their Jalloc block
name, arrays by element), which tracked records are among them, the volatile
regions that differ too, and writes both screens to
`build/demotest/diff-*/<scenario>/`. Matching layouts are diffed word by
word; for builds whose layouts differ, the tracked records are compared by
name (and the screen).

## Proof: three behaviour changes in C, a rebuild and the control

Made in scratch copies of the tree (`git archive` of this branch under
/tmp, built with `make build/glover.z64`; none of it in the repository), each
a one-constant change of the same size, so the layout stays the original's
and only the bytes of the constant (and the header CRCs) differ:

| change | source | ROM bytes | result |
|---|---|---|---|
| gravity 1.2 -> 1.3 | `stNewLevel`: `gGravity = 1.3f` (code_8011C7F0.c) | 3 + CRC | **46 of 46 fail.** First difference VI 786, the presentation level (0x2B, gModeFrames 6): `gGravity`, then `gPlayerActor+0x5C` (vel.y) and `gBall+0x5C` |
| jump 7.0 -> 7.5 | `playerSetState(PLAYER_STATE_AIR)`: `vel.y = gPlayerSizeScale * 7.5 / 0.05` (code_80165340.c) | 1 + CRC | **46 of 46 fail.** First difference VI 1589, in the presentation where Glover jumps (gModeFrames 274): `gPlayerActor+0x5C` (vel.y) |
| enemy pause 30 -> 31 frames | `nmeCheckBlocked`: `o->ai.pause = 0x1F` (code_80191120.c; an enemy that walks into a wall turns and pauses) | 2 + CRC | **4 of 46 fail**: demo-10 (VI 5609, level 10), rec-15 (VI 3861), rec-26 (VI 3945), rec-27 (VI 4272); each time `gNmes[i]+0x278` = `ai.pause` |
| (inert) enemy jump step 11 -> 12 frames | op 23 in `nmeExecInstruction`: `stepTime >= 0xC` (code_80197360.c) | 1 + CRC | 46 of 46 pass. Op 23 does run (the lionfish, kind 12, in demo-10: 190 of the 10-VI probes found one in it), but starting its landing test a frame later changes no state the demos reach. Kept as the honest negative: the harness flags behaviour, not edits |
| byte-identical rebuild | the scratch tree unchanged | 0 | 46 of 46 pass, nothing differs in any class |
| control ROM (timing only) | one debris byte | 1 + CRC | 46 of 46 pass; volatile classes differ, as they should |

The gravity report, as printed:

```
boot       DIFFERS by sample VI 788 (game mode 4, level 43, menu state 0, demo mode 2, gModeFrames 7)
  sampled hashes that differ there: class game, class os, class timing, gPlayerActor, gBall
  first difference at VI 786 (game mode 4, level 43, gModeFrames 6)
  FIRST DIFFERING SYMBOL: gGravity+0x0 (game)  in src/code_80155B90.c.o
  behaviour (game state, heap) that differs:
    game   801ED680  gGravity+0x0  4 bytes  (src/code_80155B90.c.o)
    game   80290334  gPlayerActor+0x5C..+0x77  8 bytes  (src/code_80165340.c.o)
    game   8029F9D4  gBall+0x5C..+0x77  12 bytes  (src/code_801AE510.c.o)
  tracked records among them: gPlayerActor, gBall
  volatile regions differing too (not a failure): gPiMgrMesgQ (timing), gControllerThread (timing), ...
  screens: build/demotest/diff-749408e0/boot/{ref,test}_786.png
```

(`gGravity` is defined in code_80155B90.c; the store that changed is in
stNewLevel, code_8011C7F0.c -- the report names where the value lives.)

## Run times (32 cores, 16 runs at a time)

| | |
|---|---|
| `make demotest` (46 scenarios, 233k VIs) | 128-130 s |
| `make demotest-quick` (3) | 31-35 s |
| `make demotest-ref` (timing scan ~2 min, then the 46) | ~4 min 50 s |
| a failing scenario's lockstep re-run | + the scenario's length again, about |

## Limits, and questions for the owner

* **The emulator is nixpkgs' current mupen64plus-next**, not pinned. An
  update of the channel changes the core; the tool records the core's sha1
  with the references and warns, and `make demotest-ref` re-records. Pinning
  (a fixed nixpkgs revision in a `tools/demotest/core.nix`) would make
  references portable between machines -- owner's call.
* **Scenario writes.** The attract demos are selected by writing
  `sDemoIndex` and shortening `sTitleIdleTimer`; the level records by
  `gCheatsOn` bit 23, `sLevelSelectCursor` and `gDemoMode`. Everything after
  those writes is the game's code path (`titleDemoStart`/`levelSelect` ->
  `stNewLevel` -> `loadRecord` -> `padReadDemo`). The alternative for the
  attract demos, letting the cycle run, costs ~20,000 VIs before demo 30.
* **Volatile is not checked.** An audio-only regression (the sound player,
  the synthesizer) or a change only in what is drawn into the display lists
  without changing a pixel would pass. The audio thread runs on its own
  clock, so its state at a VI is timing; comparing audio would need the
  audio output stream hashed instead (the core hands it to the frontend; not
  done).
* **For a non-matching ("clean") build,** samples are aligned by VI. The
  settled rule removes in-flight state, but if a rebuilt function makes a
  frame slower so that the game drops a frame where the original did not,
  the runs drift by a frame and the harness reports it -- correctly, as a
  timing difference that changes what is on screen, but it will look like a
  behaviour failure. Aligning samples by game frame (`gModeFrames` +
  mode) instead of VI is the next step if that happens; nothing needs it
  for the matching build.
* The layouts of builds that move data are compared by tracked record name
  only (plus the screen); the per-word diff needs matching addresses. The
  heap moves when .bss grows (Jalloc's base is the end of the image), so a
  clean build that changes .bss size would want heap comparison by block
  name -- not written.
